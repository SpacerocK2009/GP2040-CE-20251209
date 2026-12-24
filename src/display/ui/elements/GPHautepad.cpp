#include "GPHautepad.h"

#include <algorithm>
#include <cmath>

#include "drivermanager.h"

#define NAME_FALL_MS 60 // the name goes dark one column at a time

struct GPHautepad::ButtonSpot {
    uint8_t x, y; // middle
    uint8_t diameter;
    uint8_t glyph;
    GpioAction action;
};

// Measured from photos of the controller. The left plate is turned 22 degrees clockwise.
// By the role of the pressed pins, so that it also works on a controller that is wired differently.
// The big button is wired as S1 and BACK as A2: switchTpShareForDs4 swaps the two only in what PS4/PS5 receive
const GPHautepad::ButtonSpot GPHautepad::BUTTONS[BUTTON_COUNT] = {
    {5, 13, 9, GLYPH_F, GpioAction::BUTTON_PRESS_FN},
    {15, 13, 9, GLYPH_M, GpioAction::BUTTON_PRESS_MACRO},
    {101, 5, 9, GLYPH_HOME, GpioAction::BUTTON_PRESS_A1},
    {112, 5, 9, GLYPH_BACK, GpioAction::BUTTON_PRESS_A2},
    {123, 5, 9, GLYPH_START, GpioAction::BUTTON_PRESS_S2},
    {30, 23, 11, GLYPH_UP, GpioAction::BUTTON_PRESS_UP},
    {12, 33, 11, GLYPH_LEFT, GpioAction::BUTTON_PRESS_LEFT},
    {25, 35, 11, GLYPH_DOWN, GpioAction::BUTTON_PRESS_DOWN},
    {36, 43, 11, GLYPH_RIGHT, GpioAction::BUTTON_PRESS_RIGHT},
    {70, 15, 11, GLYPH_PAD, GpioAction::BUTTON_PRESS_S1},
    {68, 28, 11, GLYPH_SQUARE, GpioAction::BUTTON_PRESS_B3},
    {82, 23, 11, GLYPH_TRIANGLE, GpioAction::BUTTON_PRESS_B4},
    {97, 21, 11, GLYPH_R1, GpioAction::BUTTON_PRESS_R1},
    {112, 22, 11, GLYPH_L1, GpioAction::BUTTON_PRESS_L1},
    {65, 41, 11, GLYPH_CROSS, GpioAction::BUTTON_PRESS_B1},
    {80, 36, 11, GLYPH_CIRCLE, GpioAction::BUTTON_PRESS_B2},
    {95, 34, 11, GLYPH_R2, GpioAction::BUTTON_PRESS_R2},
    {110, 35, 11, GLYPH_L2, GpioAction::BUTTON_PRESS_L2},
};
#define FIRST_LARGE_BUTTON 5 // these light up the name

// The two slots that the left plate turns on, each with its screw
#define SLOT_WIDTH 11
#define SLOT_HEIGHT 15
static const struct { uint8_t x, y; uint16_t rows[SLOT_HEIGHT]; } SLOTS[2] = {
    {38, 16, {
        0b01110000000,
        0b10001000000,
        0b10000100000,
        0b10000010000,
        0b01000011000,
        0b00100001000,
        0b00010000100,
        0b00001011100,
        0b00001011110,
        0b00000111110,
        0b00000100001,
        0b00000010001,
        0b00000010001,
        0b00000011011,
        0b00000000100,
    }},
    {2, 38, {
        0b00100000000,
        0b11011000000,
        0b10001000000,
        0b10001000000,
        0b10000100000,
        0b01111100000,
        0b01111010000,
        0b00111010000,
        0b00100001000,
        0b00010000100,
        0b00011000010,
        0b00001000001,
        0b00000100001,
        0b00000010001,
        0b00000001110,
    }},
};

#define LEFT_STICK_X 47
#define RIGHT_STICK_X 74
#define STICK_Y 55
#define STICK_RADIUS 8
#define STICK_TRAVEL 4

// Heavy letters like the ones on the case, 7 x 7 dots
static const uint16_t NAME[2][5][7] = {
    {
        {0b1100011, 0b1100011, 0b1100011, 0b1111111, 0b1100011, 0b1100011, 0b1100011}, // H
        {0b0111110, 0b1100011, 0b1100011, 0b1111111, 0b1100011, 0b1100011, 0b1100011}, // A
        {0b1100011, 0b1100011, 0b1100011, 0b1100011, 0b1100011, 0b1100011, 0b0111110}, // U
        {0b1111111, 0b1111111, 0b0011100, 0b0011100, 0b0011100, 0b0011100, 0b0011100}, // T
        {0b1111111, 0b1100000, 0b1100000, 0b1111110, 0b1100000, 0b1100000, 0b1111111}, // E
    },
    {
        {0b1111110, 0b1100011, 0b1100011, 0b1111110, 0b1100000, 0b1100000, 0b1100000}, // P
        {0b0111110, 0b1100011, 0b1100011, 0b1111111, 0b1100011, 0b1100011, 0b1100011}, // A
        {0b1111110, 0b1100011, 0b1100011, 0b1100011, 0b1100011, 0b1100011, 0b1111110}, // D
        {},
        {0b1100011, 0b1110111, 0b0111110, 0b0011100, 0b0111110, 0b1110111, 0b1100011}, // X
    },
};
#define NAME_X 88
#define NAME_Y 47
#define NAME_PITCH_X 8
#define NAME_PITCH_Y 9

void GPHautepad::drawStick(int x, int y, uint16_t rawX, uint16_t rawY, bool clicked) {
    GPDriver* driver = DriverManager::getInstance().getDriver();
    float middle = driver != nullptr ? driver->GetJoystickMidValue() : GAMEPAD_JOYSTICK_MID;
    if (middle < 1) middle = GAMEPAD_JOYSTICK_MID;
    float tiltX = (rawX - middle) / middle;
    float tiltY = (rawY - middle) / middle;
    const float tilt = sqrtf(tiltX * tiltX + tiltY * tiltY);
    if (tilt > 1.0f) {
        tiltX /= tilt;
        tiltY /= tilt;
    }

    drawRing(x, y, STICK_RADIUS * 2 + 1);
    // Pushed to the edge: the rim gets thicker on that side
    if (tilt > 0.9f) {
        for (int dy = -STICK_RADIUS; dy <= STICK_RADIUS; dy++) {
            for (int dx = -STICK_RADIUS; dx <= STICK_RADIUS; dx++) {
                const float d = sqrtf(dx * dx + dy * dy);
                if (d > STICK_RADIUS - 2.2f && d < STICK_RADIUS + 0.5f && dx * tiltX + dy * tiltY > d * 0.8f * std::min(tilt, 1.0f))
                    getRenderer()->drawPixel(x + dx, y + dy, 1);
            }
        }
    }

    const int capX = x + (int)lroundf(tiltX * STICK_TRAVEL);
    const int capY = y + (int)lroundf(tiltY * STICK_TRAVEL);
    if (clicked) drawDisc(x, y, STICK_RADIUS * 2 + 1, 1);
    drawDisc(capX, capY, 9, !clicked);
    drawRing(capX, capY, 5); // the dished top of the cap
    if (!clicked) {
        drawDisc(capX, capY, 5, 0);
        drawDisc(capX, capY, 3, 1);
    }
}

void GPHautepad::drawName(uint8_t held, uint32_t now) {
    const uint8_t target = std::min<uint8_t>(held, 5);
    if (target >= nameLevel) {
        nameLevel = target;
        nameStepAt = now;
    } else if (now - nameStepAt >= NAME_FALL_MS) {
        nameLevel--;
        nameStepAt = now;
    }

    // Lit columns are one block, joined together, with the letters cut out
    const int right = NAME_X + nameLevel * NAME_PITCH_X - 1;
    if (nameLevel > 0)
        for (int y = NAME_Y - 1; y < NAME_Y + 2 * NAME_PITCH_Y - 1; y++)
            for (int x = NAME_X - 1; x <= right; x++)
                getRenderer()->drawPixel(x, y, 1);
    for (int line = 0; line < 2; line++)
        for (int column = 0; column < 5; column++)
            drawBits(NAME_X + column * NAME_PITCH_X, NAME_Y + line * NAME_PITCH_Y, NAME[line][column], 7, 7, column >= nameLevel);
}

void GPHautepad::draw() {
    const uint32_t now = getMillis();
    const Mask_t pins = Storage::getInstance().getPressedGpios();
    const GpioMappingInfo* roles = Storage::getInstance().getProfilePinMappings();
    auto isHeld = [&](GpioAction action) {
        for (Pin_t pin = 0; pin < (Pin_t)NUM_BANK0_GPIOS; pin++)
            if (((pins >> pin) & 1) && roles[pin].action == action) return true;
        return false;
    };

    uint32_t pressed = 0;
    uint8_t held = 0;
    for (int i = 0; i < BUTTON_COUNT; i++) {
        const uint32_t bit = 1u << i;
        if (isHeld(BUTTONS[i].action)) {
            pressed |= bit;
            if (i >= FIRST_LARGE_BUTTON) held++;
            if (!(wasPressed & bit)) {
                pressedAt[i] = now;
                rippling |= bit;
            }
        }
    }
    wasPressed = pressed;

    for (const auto& slot : SLOTS) drawBits(slot.x, slot.y, slot.rows, SLOT_WIDTH, SLOT_HEIGHT, 1);
    // Ripples go under everything else
    for (int i = 0; i < BUTTON_COUNT; i++) {
        if (!((rippling >> i) & 1)) continue;
        const uint32_t age = now - pressedAt[i];
        if (age >= RIPPLE_MS) rippling &= ~(1u << i);
        else drawRing(BUTTONS[i].x, BUTTONS[i].y, BUTTONS[i].diameter + 4 + 2 * (age * 4 / RIPPLE_MS));
    }

    const GamepadState& state = getProcessedGamepad()->state;
    drawStick(LEFT_STICK_X, STICK_Y, state.lx, state.ly, isHeld(GpioAction::BUTTON_PRESS_L3));
    drawStick(RIGHT_STICK_X, STICK_Y, state.rx, state.ry, isHeld(GpioAction::BUTTON_PRESS_R3));
    drawName(held, now);

    for (int i = 0; i < BUTTON_COUNT; i++) {
        const ButtonSpot& spot = BUTTONS[i];
        const bool isPressed = (pressed >> i) & 1;
        if (isPressed) drawDisc(spot.x, spot.y, spot.diameter + (i >= FIRST_LARGE_BUTTON ? 2 : 0), 1);
        else drawRing(spot.x, spot.y, spot.diameter);
        drawGlyph(spot.x, spot.y, spot.glyph, !isPressed);
    }
}
