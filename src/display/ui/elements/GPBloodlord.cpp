#include "GPBloodlord.h"

#include <algorithm>
#include <cmath>

#define NAME_FALL_MS 70 // the name goes dark one character at a time

struct GPBloodlord::ButtonSpot {
    uint8_t x, y; // middle
    uint8_t diameter;
    uint8_t glyph;
    uint32_t mask; // 0 = Fn
};

// Measured from a photo of the stick, at the same scale both ways.
// The touchpad button is wired as S1 and Share as A2: the stick is used with switchTpShareForDs4 on,
// which swaps the two only in what PS4/PS5 receive, so the state here is still as wired.
const GPBloodlord::ButtonSpot GPBloodlord::BUTTONS[BUTTON_COUNT] = {
    {5, 12, 9, GLYPH_P, GAMEPAD_MASK_A1},
    {15, 12, 9, GLYPH_F, 0},
    {25, 12, 9, GLYPH_S, GAMEPAD_MASK_A2},
    {77, 19, 11, GLYPH_PAD, GAMEPAD_MASK_S1},
    {76, 32, 11, GLYPH_SQUARE, GAMEPAD_MASK_B3},
    {89, 26, 11, GLYPH_TRIANGLE, GAMEPAD_MASK_B4},
    {103, 26, 11, GLYPH_R1, GAMEPAD_MASK_R1},
    {117, 26, 11, GLYPH_L1, GAMEPAD_MASK_L1},
    {74, 45, 11, GLYPH_CROSS, GAMEPAD_MASK_B1},
    {87, 39, 11, GLYPH_CIRCLE, GAMEPAD_MASK_B2},
    {101, 39, 11, GLYPH_R2, GAMEPAD_MASK_R2},
    {115, 39, 11, GLYPH_L2, GAMEPAD_MASK_L2},
    {72, 58, 11, GLYPH_L3, GAMEPAD_MASK_L3},
    {85, 52, 11, GLYPH_R3, GAMEPAD_MASK_R3},
};
#define FIRST_RIGHT_BUTTON 3 // the ones that light up the name

// 鬼紅闘匣, 11 x 11 dots each
static const uint16_t NAME[4][11] = {
    {0b00000100000, 0b01111111110, 0b01000100010, 0b01111111110, 0b01000100010, 0b01111111110,
     0b00010100000, 0b00010101000, 0b00100101110, 0b01000100001, 0b10000111111},
    {0b00100000000, 0b01001111111, 0b10100001000, 0b01000001000, 0b11111001000, 0b00100001000,
     0b10101001000, 0b10101001000, 0b10101001000, 0b00100001000, 0b00100111111},
    {0b11111011111, 0b10001010001, 0b11111011111, 0b10001010001, 0b11111011111, 0b10000000001,
     0b10111001001, 0b10101011101, 0b10111001001, 0b10010101001, 0b10111101011},
    {0b11111111111, 0b10000000000, 0b10111111100, 0b10100100100, 0b10111111100, 0b10100100100,
     0b10111111100, 0b10000100000, 0b10000100000, 0b10000000000, 0b11111111111},
};
#define NAME_X 50
#define NAME_Y 9
#define NAME_CELL 13
#define NAME_PITCH 14

// START is on the left side of the case, level with the lever. Its letters are 3 x 5 dots, one above the other
static const uint16_t START_LETTERS[5][5] = {
    {0b011, 0b100, 0b010, 0b001, 0b110},
    {0b111, 0b010, 0b010, 0b010, 0b010},
    {0b010, 0b101, 0b111, 0b101, 0b101},
    {0b110, 0b101, 0b110, 0b101, 0b101},
    {0b111, 0b010, 0b010, 0b010, 0b010},
};
#define START_LEFT 1
#define START_TOP 23
#define START_RIGHT 7
#define START_BOTTOM 57

#define LEVER_X 28
#define LEVER_Y 40
#define LEVER_OUTER 19 // radius of the ring
#define LEVER_INNER 15
#define LEVER_TRAVEL 6
#define BALL_DIAMETER 15

// Filled, with the corners cut off
void GPBloodlord::drawPlate(int left, int top, int right, int bottom, bool color) {
    for (int y = std::max(top, 0); y <= bottom; y++)
        for (int x = std::max(left, 0); x <= right; x++)
            if (std::min(x - left, right - x) + std::min(y - top, bottom - y) >= 2)
                getRenderer()->drawPixel(x, y, color);
}

void GPBloodlord::drawStart(bool pressed, uint32_t now) {
    if (pressed && !startWasPressed) {
        startPressedAt = now;
        startRippling = true;
    }
    startWasPressed = pressed;
    if (startRippling) {
        const uint32_t age = now - startPressedAt;
        if (age >= RIPPLE_MS) {
            startRippling = false;
        } else {
            const int grow = 2 + age * 4 / RIPPLE_MS;
            drawPlate(START_LEFT - grow, START_TOP - grow, START_RIGHT + grow, START_BOTTOM + grow, 1);
            drawPlate(START_LEFT - grow + 1, START_TOP - grow + 1, START_RIGHT + grow - 1, START_BOTTOM + grow - 1, 0);
        }
    }

    drawPlate(START_LEFT, START_TOP, START_RIGHT, START_BOTTOM, 1);
    if (!pressed) drawPlate(START_LEFT + 1, START_TOP + 1, START_RIGHT - 1, START_BOTTOM - 1, 0);
    for (int i = 0; i < 5; i++) drawBits(START_LEFT + 2, START_TOP + 3 + i * 6, START_LETTERS[i], 3, 5, !pressed);
}

void GPBloodlord::drawLever(uint8_t dpad, uint32_t elapsed) {
    const int moveX = ((dpad & GAMEPAD_MASK_RIGHT) ? 1 : 0) - ((dpad & GAMEPAD_MASK_LEFT) ? 1 : 0);
    const int moveY = ((dpad & GAMEPAD_MASK_DOWN) ? 1 : 0) - ((dpad & GAMEPAD_MASK_UP) ? 1 : 0);

    // Four parts, with gaps on the diagonals. The parts the lever is pushed towards are filled in
    for (int dy = -LEVER_OUTER; dy <= LEVER_OUTER; dy++) {
        for (int dx = -LEVER_OUTER; dx <= LEVER_OUTER; dx++) {
            const int d = 4 * (dx * dx + dy * dy);
            if (d >= (2 * LEVER_OUTER + 1) * (2 * LEVER_OUTER + 1) || d < (2 * LEVER_INNER - 1) * (2 * LEVER_INNER - 1)) continue;
            if (abs(abs(dx) - abs(dy)) < 3) continue;
            const bool lit = abs(dx) > abs(dy) ? (dx > 0 ? moveX > 0 : moveX < 0) : (dy > 0 ? moveY > 0 : moveY < 0);
            const bool outerEdge = d >= (2 * LEVER_OUTER - 1) * (2 * LEVER_OUTER - 1);
            const bool innerEdge = d < (2 * LEVER_INNER + 1) * (2 * LEVER_INNER + 1);
            const bool end = abs(abs(dx) - abs(dy)) < 4;
            if (lit || outerEdge || innerEdge || end) getRenderer()->drawPixel(LEVER_X + dx, LEVER_Y + dy, 1);
        }
    }

    // The ball follows the lever within a few frames, however long a frame takes
    const float diagonal = (moveX != 0 && moveY != 0) ? 0.72f : 1.0f;
    const float targetX = moveX * LEVER_TRAVEL * diagonal;
    const float targetY = moveY * LEVER_TRAVEL * diagonal;
    const float follow = std::min(1.0f, elapsed / 30.0f);
    ballX += (targetX - ballX) * follow;
    ballY += (targetY - ballY) * follow;
    if (fabsf(targetX - ballX) < 0.4f) ballX = targetX;
    if (fabsf(targetY - ballY) < 0.4f) ballY = targetY;

    const int x = LEVER_X + (int)lroundf(ballX);
    const int y = LEVER_Y + (int)lroundf(ballY);
    drawDisc(x, y, BALL_DIAMETER, 1);
    // Shine on the ball
    static const int8_t shine[][2] = {{-4, -1}, {-4, -2}, {-3, -3}, {-2, -4}, {-1, -4}};
    for (const auto& dot : shine) getRenderer()->drawPixel(x + dot[0], y + dot[1], 0);
}

void GPBloodlord::drawName(uint8_t held, uint32_t now) {
    const uint8_t target = std::min<uint8_t>(held, 4);
    if (target >= nameLevel) {
        nameLevel = target;
        nameStepAt = now;
    } else if (now - nameStepAt >= NAME_FALL_MS) {
        nameLevel--;
        nameStepAt = now;
    }

    for (int i = 0; i < 4; i++) {
        const bool lit = i >= 4 - nameLevel; // from the bottom up
        const int top = NAME_Y + i * NAME_PITCH;
        for (int row = 0; row < NAME_CELL; row++) {
            for (int column = 0; column < NAME_CELL; column++) {
                const bool corner = (row == 0 || row == NAME_CELL - 1) && (column == 0 || column == NAME_CELL - 1);
                getRenderer()->drawPixel(NAME_X + column, top + row, lit && !corner);
            }
        }
        drawBits(NAME_X + 1, top + 1, NAME[i], 11, 11, !lit);
    }
}

void GPBloodlord::draw() {
    const uint32_t now = getMillis();
    const uint32_t elapsed = now - lastDraw;
    lastDraw = now;

    const uint32_t buttons = getProcessedGamepad()->state.buttons;
    const bool fn = (getGamepad()->state.aux & AUX_MASK_FUNCTION) != 0;
    uint16_t pressed = 0;
    uint8_t held = 0;
    for (int i = 0; i < BUTTON_COUNT; i++) {
        const uint16_t bit = 1u << i;
        if (BUTTONS[i].mask ? (buttons & BUTTONS[i].mask) != 0 : fn) {
            pressed |= bit;
            if (i >= FIRST_RIGHT_BUTTON) held++;
            if (!(wasPressed & bit)) {
                pressedAt[i] = now;
                rippling |= bit;
            }
        }
        // Ripples go under everything else
        if (rippling & bit) {
            const uint32_t age = now - pressedAt[i];
            if (age >= RIPPLE_MS) rippling &= ~bit;
            else drawRing(BUTTONS[i].x, BUTTONS[i].y, BUTTONS[i].diameter + 4 + 2 * (age * 4 / RIPPLE_MS));
        }
    }
    wasPressed = pressed;

    drawStart((buttons & GAMEPAD_MASK_S2) != 0, now);
    drawLever(getGamepad()->state.dpadOriginal, elapsed);
    drawName(held, now);

    for (int i = 0; i < BUTTON_COUNT; i++) {
        const ButtonSpot& spot = BUTTONS[i];
        const bool isPressed = (pressed >> i) & 1;
        if (isPressed) drawDisc(spot.x, spot.y, spot.diameter + (i >= FIRST_RIGHT_BUTTON ? 2 : 0), 1);
        else drawRing(spot.x, spot.y, spot.diameter);
        drawGlyph(spot.x, spot.y, spot.glyph, !isPressed);
    }
}
