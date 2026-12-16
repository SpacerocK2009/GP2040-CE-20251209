/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: Copyright (c) 2021 Jason Skuby (mytechtoybox.com)
 */

#include "animationstation.h"
#include "animationstorage.h"
#include "storagemanager.h"
#include "NeoPico.h"
#include "pixel.h"
#include "playerleds.h"
#include "gp2040.h"
#include "addons/neopicoleds.h"
#include "addons/pleds.h"
#include "usbdriver.h"
#include "enums.h"
#include "helper.h"

#include "hardware/sync.h"

#define FRAME_MAX 100
#define AL_ROW	5
#define AL_COL	8
#define AL_STATIC_COLOR_COUNT	14
#define AL_EFFECT_MODE_MAX 5
#define CHASE_LIGHTS_TURN_ON 4

const RGB alCustomStaticTheme[AL_ROW][AL_COL] = 
									  {{ColorRed, ColorOrange, ColorYellow, ColorGreen, ColorBlue, ColorIndigo, ColorViolet, ColorWhite},
									   {ColorOrange, ColorRed, ColorGreen, ColorYellow, ColorIndigo, ColorBlue, ColorWhite, ColorViolet},
									   {ColorYellow, ColorOrange, ColorRed, ColorIndigo, ColorBlue, ColorGreen, ColorViolet, ColorWhite},
									   {ColorGreen, ColorOrange, ColorYellow, ColorRed, ColorWhite, ColorIndigo, ColorViolet, ColorBlue},
									   {ColorWhite, ColorIndigo, ColorViolet, ColorOrange, ColorBlue, ColorGreen, ColorYellow, ColorRed},};

const RGB alCustomStaticColors[AL_STATIC_COLOR_COUNT] {
    ColorBlack,     ColorWhite,  ColorRed,     ColorOrange, ColorYellow,
    ColorLimeGreen, ColorGreen,  ColorSeafoam, ColorAqua,   ColorSkyBlue,
    ColorBlue,      ColorPurple, ColorPink,    ColorMagenta };

const std::string BUTTON_LABEL_UP = "Up";
const std::string BUTTON_LABEL_DOWN = "Down";
const std::string BUTTON_LABEL_LEFT = "Left";
const std::string BUTTON_LABEL_RIGHT = "Right";
const std::string BUTTON_LABEL_B1 = "B1";
const std::string BUTTON_LABEL_B2 = "B2";
const std::string BUTTON_LABEL_B3 = "B3";
const std::string BUTTON_LABEL_B4 = "B4";
const std::string BUTTON_LABEL_L1 = "L1";
const std::string BUTTON_LABEL_R1 = "R1";
const std::string BUTTON_LABEL_L2 = "L2";
const std::string BUTTON_LABEL_R2 = "R2";
const std::string BUTTON_LABEL_S1 = "S1";
const std::string BUTTON_LABEL_S2 = "S2";
const std::string BUTTON_LABEL_L3 = "L3";
const std::string BUTTON_LABEL_R3 = "R3";
const std::string BUTTON_LABEL_A1 = "A1";
const std::string BUTTON_LABEL_A2 = "A2";

static std::vector<uint8_t> EMPTY_VECTOR;

uint32_t rgbPLEDValues[4];

namespace {
constexpr uint32_t SHARED_S1_A2_MASK = GAMEPAD_MASK_S1 | GAMEPAD_MASK_A2;

uint32_t withSharedS1A2Presses(uint32_t buttonState) {
    if ((buttonState & SHARED_S1_A2_MASK) != 0) {
        buttonState |= SHARED_S1_A2_MASK;
    }

    return buttonState;
}
} // namespace

// Move to Proto Enums
typedef enum
{
    XINPUT_PLED_OFF       = 0x00, // All off
    XINPUT_PLED_BLINKALL  = 0x01, // All blinking
    XINPUT_PLED_FLASH1    = 0x02, // 1 flashes, then on
    XINPUT_PLED_FLASH2    = 0x03, // 2 flashes, then on
    XINPUT_PLED_FLASH3    = 0x04, // 3 flashes, then on
    XINPUT_PLED_FLASH4    = 0x05, // 4 flashes, then on
    XINPUT_PLED_ON1       = 0x06, // 1 on
    XINPUT_PLED_ON2       = 0x07, // 2 on
    XINPUT_PLED_ON3       = 0x08, // 3 on
    XINPUT_PLED_ON4       = 0x09, // 4 on
    XINPUT_PLED_ROTATE    = 0x0A, // Rotating (e.g. 1-2-4-3)
    XINPUT_PLED_BLINK     = 0x0B, // Blinking*
    XINPUT_PLED_SLOWBLINK = 0x0C, // Slow blinking*
    XINPUT_PLED_ALTERNATE = 0x0D, // Alternating (e.g. 1+4-2+3), then back to previous*
} XInputPLEDPattern;

// TODO: Make this a helper function
// Animation Helper for Player LEDs
PLEDAnimationState getXInputAnimationNEOPICO(uint16_t ledState)
{
    PLEDAnimationState animationState =
    {
        .state = 0,
        .animation = PLED_ANIM_NONE,
        .speed = PLED_SPEED_OFF,
    };

    switch (ledState)
    {
        case XINPUT_PLED_BLINKALL:
        case XINPUT_PLED_ROTATE:
        case XINPUT_PLED_BLINK:
        case XINPUT_PLED_SLOWBLINK:
        case XINPUT_PLED_ALTERNATE:
            animationState.state = (PLED_STATE_LED1 | PLED_STATE_LED2 | PLED_STATE_LED3 | PLED_STATE_LED4);
            animationState.animation = PLED_ANIM_BLINK;
            animationState.speed = PLED_SPEED_FAST;
            break;

        case XINPUT_PLED_FLASH1:
        case XINPUT_PLED_ON1:
            animationState.state = PLED_STATE_LED1;
            animationState.animation = PLED_ANIM_SOLID;
            animationState.speed = PLED_SPEED_OFF;
            break;

        case XINPUT_PLED_FLASH2:
        case XINPUT_PLED_ON2:
            animationState.state = PLED_STATE_LED2;
            animationState.animation = PLED_ANIM_SOLID;
            animationState.speed = PLED_SPEED_OFF;
            break;

        case XINPUT_PLED_FLASH3:
        case XINPUT_PLED_ON3:
            animationState.state = PLED_STATE_LED3;
            animationState.animation = PLED_ANIM_SOLID;
            animationState.speed = PLED_SPEED_OFF;
            break;

        case XINPUT_PLED_FLASH4:
        case XINPUT_PLED_ON4:
            animationState.state = PLED_STATE_LED4;
            animationState.animation = PLED_ANIM_SOLID;
            animationState.speed = PLED_SPEED_OFF;
            break;

        default:
            break;
    }

    return animationState;
}

PLEDAnimationState getXBoneAnimationNEOPICO(Gamepad * gamepad)
{
    PLEDAnimationState animationState =
    {
        .state = (PLED_STATE_LED1 | PLED_STATE_LED2 | PLED_STATE_LED3 | PLED_STATE_LED4),
        .animation = PLED_ANIM_OFF
    };

    if ( gamepad->auxState.playerID.ledValue == 1 ) { 
        animationState.animation = PLED_ANIM_SOLID;
    }

    return animationState;
}

PLEDAnimationState getPS3AnimationNEOPICO(uint16_t ledState)
{
    const uint8_t ps3LEDs[10][4] = {
        { 0x01, 0x00, 0x00, 0x00 },
        { 0x00, 0x01, 0x00, 0x00 },
        { 0x00, 0x00, 0x01, 0x00 },
        { 0x00, 0x00, 0x00, 0x01 },
        { 0x01, 0x00, 0x00, 0x01 },
        { 0x00, 0x01, 0x00, 0x01 },
        { 0x00, 0x00, 0x01, 0x01 },
        { 0x01, 0x00, 0x01, 0x01 },
        { 0x00, 0x01, 0x01, 0x01 },
        { 0x01, 0x01, 0x01, 0x01 }
    };

    PLEDAnimationState animationState =
    {
        .state = 0,
        .animation = PLED_ANIM_NONE,
        .speed = PLED_SPEED_OFF,
    };

    if (ledState != 0) {
        uint8_t ledNumber = ledState & 0x0F;
        if (ps3LEDs[ledNumber-1][0] == 0x01) animationState.state |= PLED_STATE_LED1;
        if (ps3LEDs[ledNumber-1][1] == 0x01) animationState.state |= PLED_STATE_LED2;
        if (ps3LEDs[ledNumber-1][2] == 0x01) animationState.state |= PLED_STATE_LED3;
        if (ps3LEDs[ledNumber-1][3] == 0x01) animationState.state |= PLED_STATE_LED4;
    }

    if (animationState.state != 0) {
        animationState.animation = PLED_ANIM_SOLID;
        animationState.speed = PLED_SPEED_OFF;
    } else {
        animationState.state = 0;
        animationState.animation = PLED_ANIM_OFF;
        animationState.speed = PLED_SPEED_OFF;
    }

    return animationState;
}

PLEDAnimationState getPS4AnimationNEOPICO(uint32_t flashOn, uint32_t flashOff)
{
    PLEDAnimationState animationState =
    {
        .state = (PLED_STATE_LED1 | PLED_STATE_LED2 | PLED_STATE_LED3 | PLED_STATE_LED4),
        .animation = PLED_ANIM_SOLID,
        .speed = PLED_SPEED_OFF,
    };

    if (flashOn > 0 || flashOff > 0) {
        animationState.animation = PLED_ANIM_BLINK_CUSTOM;
        animationState.speedOn = flashOn;
        animationState.speedOff = flashOff;
    }

    return animationState;
}

PLEDAnimationState getSwitchProAnimationNEOPICO(uint16_t ledState)
{
    PLEDAnimationState animationState =
    {
        .state = 0,
        .animation = PLED_ANIM_NONE,
        .speed = PLED_SPEED_OFF,
    };

    if (ledState != 0) {
        uint8_t ledNumber = ledState & 0x0F;
        if (ledNumber & 0x01) animationState.state |= PLED_STATE_LED1;
        if (ledNumber & 0x02) animationState.state |= PLED_STATE_LED2;
        if (ledNumber & 0x04) animationState.state |= PLED_STATE_LED3;
        if (ledNumber & 0x08) animationState.state |= PLED_STATE_LED4;
    }

    if (animationState.state != 0) {
        animationState.animation = PLED_ANIM_SOLID;
        animationState.speed = PLED_SPEED_OFF;
    } else {
        animationState.state = 0;
        animationState.animation = PLED_ANIM_OFF;
        animationState.speed = PLED_SPEED_OFF;
    }

    return animationState;
}

// ---------------------------------------------------------------------------
// LED test channel (Core0 web server -> Core1 LED addon).
// Single writer; a sequence counter (odd while writing) lets the reader detect
// and skip torn copies without locking.
// ---------------------------------------------------------------------------
namespace {
struct LedTestShared {
    volatile uint32_t seq;
    LedTestCommand command;
};
LedTestShared ledTestShared = {};

inline uint32_t ledTestColor(uint32_t rgb, LEDFormat format, float brightness) {
    RGB color(static_cast<uint8_t>((rgb >> 16) & 0xFF), static_cast<uint8_t>((rgb >> 8) & 0xFF), static_cast<uint8_t>(rgb & 0xFF));
    return color.value(format, brightness);
}
} // namespace

void ledTestSubmit(const LedTestCommand& command) {
    const uint32_t seq = ledTestShared.seq;
    ledTestShared.seq = seq + 1;
    __dmb();
    memcpy(&ledTestShared.command, &command, sizeof(LedTestCommand));
    __dmb();
    ledTestShared.seq = seq + 2;
}

bool NeoPicoLEDAddon::available() {
    const LEDOptions& ledOptions = Storage::getInstance().getLedOptions();
    return isValidPin(ledOptions.dataPin);
}

void NeoPicoLEDAddon::setup() {
    // Set Default LED Options
    const LEDOptions& ledOptions = Storage::getInstance().getLedOptions();

	// Setup our aux state player ID sensors
    Gamepad * gamepad = Storage::getInstance().GetProcessedGamepad();
    gamepad->auxState.playerID.enabled = true;
    gamepad->auxState.sensors.statusLight.enabled = true;

    if ( ledOptions.pledType == PLED_TYPE_RGB ) {
        neoPLEDs = new NeoPicoPlayerLEDs();
    }

	// Setup our LED matrix
    // ledsPerButton is clamped so a corrupt value can neither produce empty pixels
    // (button press handling reads positions[0]) nor exceed the logical frame.
    const uint8_t ledsPerButton = static_cast<uint8_t>(std::clamp<uint32_t>(ledOptions.ledsPerButton, 1, LOGICAL_LED_MAX));
    uint8_t buttonSlotCount = setupButtonPositions();
    vector<vector<Pixel>> pixels = createLEDLayout(static_cast<ButtonLayout>(ledOptions.ledLayout), ledsPerButton, buttonSlotCount);
    matrix.setup(pixels, ledsPerButton);
    ledCount = matrix.getLedCount();
	buttonLedCount = ledCount; // used in linkage

	// Add Player LEDs to LED count
    if (ledOptions.pledType == PLED_TYPE_RGB && PLED_COUNT > 0)
        ledCount += PLED_COUNT;

	// Add Turbo LED to LED Count
    const TurboOptions& turboOptions = Storage::getInstance().getAddonOptions().turboOptions;
	if (turboOptions.turboLedType == PLED_TYPE_RGB)
        ledCount += 1;

	// Add Case RGB LEDs to LED Count
    if (ledOptions.caseRGBType != CASE_RGB_TYPE_NONE ) {
        ledCount += (int)ledOptions.caseRGBCount;
    }

	// Every effect renders into a LOGICAL_LED_MAX sized frame; anything beyond it
	// was never rendered (and used to be read out of bounds by NeoPico::Show).
	if (ledCount > LOGICAL_LED_MAX)
		ledCount = LOGICAL_LED_MAX;
	if (ledCount < 0)
		ledCount = 0;

	memset(frame, 0, sizeof(frame));
	setupPhysicalMap(ledOptions);

	// Setup NeoPico ws2812 PIO
	const int outputLedCount = physicalMapActive ? physicalLedCount : ledCount;
	neopico.Setup(ledOptions.dataPin, outputLedCount, static_cast<LEDFormat>(ledOptions.ledFormat), pio0, 0);
	neopico.Off(); // turn off everything

	// Rewrite this
    Animation::format = static_cast<LEDFormat>(ledOptions.ledFormat);
    
	// Configure Animation Station
    const AnimationOptions & animationOptions = Storage::getInstance().getAnimationOptions();
    as.ConfigureBrightness(ledOptions.brightnessMaximum, ledOptions.brightnessSteps);
	as.SetMatrix(matrix);
    as.SetMode(animationOptions.baseAnimationIndex);
	as.SetBrightness(animationOptions.brightness);

	// Next Run
    nextRunTime = make_timeout_time_ms(0); // Reset timeout

	// Last Hot-key Action
	lastAmbientAction = HOTKEY_LEDS_NONE;

	// Ambient lights
	alBrightnessBreathX = 1.00f;
	breathLedEffectCycle = 0;
	alReverse = false;
	alCurrentFrame = 0;
	alFrameToRGB = 0;
	alFrameSpeed = 2;
	ambientLight.r = 0x00;
	ambientLight.g = 0x00;
	ambientLight.b = 0x00;
	nextRunTimeAmbientLight = make_timeout_time_ms(0);

	// Start of chase light index is case rgb index
	chaseLightIndex = ledOptions.caseRGBIndex;
	chaseLightMaxIndexPos = ledCount;

	// Linkage copies button LEDs onto the case LEDs; keep it inside the logical frame
	// and avoid a division by zero when no button LED is mapped.
	uint32_t linkageCount = 0;
	if (ledOptions.caseRGBIndex >= 0 && ledOptions.caseRGBIndex < LOGICAL_LED_MAX) {
		linkageCount = std::min<uint32_t>(ledOptions.caseRGBCount, LOGICAL_LED_MAX - ledOptions.caseRGBIndex);
	}
	if (buttonLedCount > 0) {
		multipleOfButtonLedsCount = linkageCount / buttonLedCount;
		remainderOfButtonLedsCount = linkageCount % buttonLedCount;
	} else {
		multipleOfButtonLedsCount = 0;
		remainderOfButtonLedsCount = 0;
	}

    alLinkageStartIndex = ledOptions.caseRGBIndex;
}

void NeoPicoLEDAddon::setupPhysicalMap(const LEDOptions& ledOptions) {
	// Normalise the stored map so that process() never has to range-check
	// anything other than the logical index it reads.
	physicalLedCount = static_cast<uint16_t>(std::min<uint32_t>(ledOptions.physicalLedCount, NEOPICO_MAX_PIXELS));
	physicalMapActive = ledOptions.physicalMapEnabled && physicalLedCount > 0;

	memset(physicalMap, PHYSICAL_MAP_OFF, sizeof(physicalMap));
	memset(physicalFrame, 0, sizeof(physicalFrame));

	if (!physicalMapActive)
		return;

	const uint16_t storedCount = std::min<uint16_t>(ledOptions.physicalMap.size, physicalLedCount);
	for (uint16_t p = 0; p < storedCount; p++) {
		const uint8_t logical = ledOptions.physicalMap.bytes[p];
		physicalMap[p] = (logical < LOGICAL_LED_MAX) ? logical : PHYSICAL_MAP_OFF;
	}

	// Light only every other case LED. The stored map stays complete, so the
	// setting can be switched back without editing the map.
	if (ledOptions.caseLedInterval == 2 && ledOptions.caseRGBIndex >= 0 && ledOptions.caseRGBIndex < LOGICAL_LED_MAX) {
		const uint32_t caseStart = ledOptions.caseRGBIndex;
		const uint32_t caseEnd = caseStart + std::min<uint32_t>(ledOptions.caseRGBCount, LOGICAL_LED_MAX - caseStart);
		bool light = true;
		for (uint16_t p = 0; p < physicalLedCount; p++) {
			if (physicalMap[p] < caseStart || physicalMap[p] >= caseEnd) // includes PHYSICAL_MAP_OFF
				continue;
			if (!light)
				physicalMap[p] = PHYSICAL_MAP_OFF;
			light = !light;
		}
	}
}

// Dims only the case LEDs. Runs on the finished logical frame, which is fully
// rewritten every tick, so the scaling never accumulates.
void NeoPicoLEDAddon::applyCaseBrightness(const LEDOptions& ledOptions) {
	static const struct { uint8_t num; uint8_t den; } scales[] = {
		{1, 1}, {3, 4}, {1, 2}, {1, 4}, {1, 6}, {1, 8}, {1, 10}, {1, 12}
	};

	const uint32_t level = static_cast<uint32_t>(ledOptions.caseRGBBrightness);
	if (level == 0 || level >= sizeof(scales) / sizeof(scales[0]))
		return; // full brightness, or an invalid stored value

	const int32_t start = ledOptions.caseRGBIndex;
	if (start < 0 || start >= LOGICAL_LED_MAX)
		return;

	const uint32_t num = scales[level].num;
	const uint32_t den = scales[level].den;
	const uint32_t end = start + std::min<uint32_t>(ledOptions.caseRGBCount, LOGICAL_LED_MAX - start);
	for (uint32_t i = start; i < end; i++) {
		const uint32_t color = frame[i];
		uint32_t scaled = 0;
		// Per channel (any LED format). Round up so a lit channel never turns off.
		for (uint32_t shift = 0; shift < 32; shift += 8) {
			const uint32_t channel = (color >> shift) & 0xFF;
			scaled |= ((channel * num + den - 1) / den) << shift;
		}
		frame[i] = scaled;
	}
}

void NeoPicoLEDAddon::outputFrame() {
	if (physicalMapActive) {
		for (uint16_t p = 0; p < physicalLedCount; p++) {
			const uint8_t logical = physicalMap[p];
			physicalFrame[p] = (logical == PHYSICAL_MAP_OFF) ? 0 : frame[logical];
		}
		neopico.SetFrame(physicalFrame, physicalLedCount);
	} else {
		neopico.SetFrame(frame, ledCount);
	}
	neopico.Show();
}

bool NeoPicoLEDAddon::pollLedTest() {
	const uint32_t seq = ledTestShared.seq;
	if ((seq & 1u) == 0 && seq != ledTestSeqSeen) {
		__dmb();
		memcpy(&ledTestIncoming, &ledTestShared.command, sizeof(LedTestCommand));
		__dmb();
		if (ledTestShared.seq == seq) {
			ledTestSeqSeen = seq;
			if (ledTestIncoming.mode == LED_TEST_OFF ||
				ledTestIncoming.mode > LED_TEST_PREVIEW) {
				if (ledTestActive)
					endLedTest();
			} else {
				ledTest = ledTestIncoming;
				ledTest.count = std::clamp<uint16_t>(ledTest.count, 1, NEOPICO_MAX_PIXELS);
				ledTest.timeoutMs = std::clamp<uint32_t>(ledTest.timeoutMs, 1000, LED_TEST_TIMEOUT_MS_MAX);
				for (uint16_t p = 0; p < NEOPICO_MAX_PIXELS; p++) {
					if (ledTest.map[p] >= LOGICAL_LED_MAX)
						ledTest.map[p] = PHYSICAL_MAP_OFF;
				}
				ledTestActive = true;
				ledTestExpiry = make_timeout_time_ms(ledTest.timeoutMs);
			}
		}
	}

	if (ledTestActive && time_reached(ledTestExpiry))
		endLedTest();

	return ledTestActive;
}

void NeoPicoLEDAddon::renderLedTest() {
	const uint16_t count = ledTest.count;
	if (neopico.GetPixelCount() != count)
		neopico.SetPixelCount(count);
	ledTestDrivenCount = std::max(ledTestDrivenCount, count);

	const LEDFormat format = neopico.GetFormat();
	const uint32_t testColor = ledTestColor(ledTest.color, format, LED_TEST_BRIGHTNESS);
	const uint32_t rulerTen = ledTestColor(0xFF0000, format, LED_TEST_BRIGHTNESS);
	const uint32_t rulerFive = ledTestColor(0x00FF00, format, LED_TEST_BRIGHTNESS);
	const uint32_t rulerOther = ledTestColor(0xFFFFFF, format, 0.03f);

	for (uint16_t p = 0; p < count; p++) {
		const bool inRange = ledTest.start >= 0 && p >= ledTest.start && p <= ledTest.end;
		uint32_t value = 0;
		switch (ledTest.mode) {
			case LED_TEST_RANGE:
				value = inRange ? testColor : 0;
				break;
			case LED_TEST_RULER:
				value = (p % 10 == 0) ? rulerTen : ((p % 5 == 0) ? rulerFive : rulerOther);
				break;
			case LED_TEST_PREVIEW:
				if (inRange) {
					value = testColor;
				} else {
					const uint8_t logical = ledTest.map[p];
					value = (logical == PHYSICAL_MAP_OFF) ? 0 : frame[logical];
				}
				break;
			default:
				break;
		}
		physicalFrame[p] = value;
	}

	neopico.SetFrame(physicalFrame, count);
	neopico.Show();
}

void NeoPicoLEDAddon::endLedTest() {
	ledTestActive = false;
	const int normalCount = physicalMapActive ? physicalLedCount : ledCount;
	// WS2812 LEDs latch their last colour: blank everything the test touched
	// before going back to the normal (possibly shorter) chain length.
	neopico.SetPixelCount(std::max<int>(ledTestDrivenCount, normalCount));
	neopico.Off();
	neopico.SetPixelCount(normalCount);
	ledTestDrivenCount = 0;
}

void NeoPicoLEDAddon::ambientLightCustom() {
	const AnimationOptions& options = Storage::getInstance().getAnimationOptions();
	const LEDOptions& ledOptions = Storage::getInstance().getLedOptions();
	
	uint8_t alStartIndex = ledOptions.caseRGBIndex;
	uint8_t multipleOfCustomStaticThemeCount;
	uint8_t remainderOfCustomStaticThemeCount;
	int maxFrame = (int)ledOptions.caseRGBCount;
	if ( maxFrame > FRAME_MAX - alStartIndex )
		maxFrame = FRAME_MAX - alStartIndex; // make sure we don't go over 100 and overflow frame[]

	// Start-up Animations in Haute were here
	switch(options.ambientLightEffectsCountIndex) {
		case AL_CUSTOM_EFFECT_STATIC_COLOR: 
			for(int i = 0; i < maxFrame; i++) {
				frame[alStartIndex + i] = alCustomStaticColors[options.alCustomStaticColorIndex].value(Animation::format, options.alStaticColorBrightnessCustomX);
			}
			break;

		case AL_CUSTOM_EFFECT_GRADIENT: 
			alFrameToRGB = 255 - alCurrentFrame; // From 0 -> 255 to 255 -> 0
			if(alFrameToRGB < 85) { // Less than 85, transitions from red to yellow. The red component starts at 255 and gradually decreases, the green component always reaches 0, and the blue component starts at 0 and increases gradually.
				ambientLight.r = 255 - alFrameToRGB * 3;
				ambientLight.g = 0;
				ambientLight.b = alFrameToRGB * 3;
			} else if(alFrameToRGB < 170) { // Between 85 and 170, there is a transition from yellow to cyan. The red component is always 0, the green component starts at 0 and gradually increases, and the blue component starts at 255 and gradually decreases.
				alFrameToRGB -= 85;
				ambientLight.r = 0;
				ambientLight.g = alFrameToRGB * 3;
				ambientLight.b = 255 - alFrameToRGB * 3;
			} else { // When greater than or equal to 170, it transitions from cyan to blue. The red component is always 0, the green component starts at 255 and gradually decreases, and the blue component starts at 0 and gradually increases.
				alFrameToRGB -= 170;
				ambientLight.r = alFrameToRGB * 3;
				ambientLight.g = 255 - alFrameToRGB * 3; // Power-on animation chase
				ambientLight.b = 0;
			}
			// Reverse color cycle if we hit the end of our cycle change
			if (alReverse) {
				alCurrentFrame -= options.ambientLightGradientSpeed;
				if(alCurrentFrame < 0) {
					alCurrentFrame = 1;
					alReverse = false;
				}
			} else {
				alCurrentFrame += options.ambientLightGradientSpeed;
				if(alCurrentFrame > 255) {
					alCurrentFrame = 254;
					alReverse = true;
				}
			}
			// Fill Frame
			for(int i = 0; i < maxFrame; i++){
				frame[alStartIndex + i] = ambientLight.value(Animation::format, options.alGradientBrightnessCustomX);
			}
			break;
		case AL_CUSTOM_EFFECT_CHASE: 
			if(time_reached(nextRunTimeAmbientLight)){
				alFrameToRGB = 255 - alCurrentFrame; // 从 0 -> 255 变为 255 -> 0
				if(alFrameToRGB < 85) { // Less than 85, transitions from red to yellow. The red component starts at 255 and gradually decreases, the green component always reaches 0, and the blue component starts at 0 and increases gradually.
					ambientLight.r = 255 - alFrameToRGB * 3;
					ambientLight.g = 0;
					ambientLight.b = alFrameToRGB * 3;
				} else if (alFrameToRGB < 170) { // Between 85 and 170, there is a transition from yellow to cyan. The red component is always 0, the green component starts at 0 and gradually increases, and the blue component starts at 255 and gradually decreases.
					alFrameToRGB -= 85;
					ambientLight.r = 0;
					ambientLight.g = alFrameToRGB * 3;
					ambientLight.b = 255 - alFrameToRGB * 3;
				} else { // When greater than or equal to 170, it transitions from cyan to blue. The red component is always 0, the green component starts at 255 and gradually decreases, and the blue component starts at 0 and gradually increases.
					alFrameToRGB -= 170;
					ambientLight.r = alFrameToRGB * 3;
					ambientLight.g = 255 - alFrameToRGB * 3;
					ambientLight.b = 0;
				}
				if(alReverse) {
					alCurrentFrame -= alFrameSpeed;
					if(alCurrentFrame < 0) {
						alCurrentFrame = 1;
						alReverse = false;
					}
				} else {
					alCurrentFrame += alFrameSpeed;
					if(alCurrentFrame > 255) {
						alCurrentFrame = 254;
						alReverse = true;
					}
				}
				chaseLightIndex++;
				if(chaseLightIndex >= chaseLightMaxIndexPos) {
					chaseLightIndex = alStartIndex;
				}
				nextRunTimeAmbientLight = make_timeout_time_ms(options.ambientLightChaseSpeed);
			}
			// Blank out our caseRGBs
			for(int j = 0; j < maxFrame; j++){
				frame[alStartIndex + j] = 0x0;
			}
			// Fill up to four pixels forward
			for(int i = 0; i < CHASE_LIGHTS_TURN_ON && chaseLightIndex + i < chaseLightMaxIndexPos; i++) {
				frame[chaseLightIndex + i] = ambientLight.value(Animation::format, options.alChaseBrightnessCustomX);
			}
			// Fill up to 3 pixels in the beginning of our casergb (wrap-around)
			if ( chaseLightIndex + CHASE_LIGHTS_TURN_ON > chaseLightMaxIndexPos ) {
				for(int i = 0; i < (chaseLightIndex + CHASE_LIGHTS_TURN_ON) - chaseLightMaxIndexPos; i++) {
					frame[alStartIndex + i] = ambientLight.value(Animation::format, options.alChaseBrightnessCustomX);
				}
			}
			break;
		case AL_CUSTOM_EFFECT_BREATH:
			if(alReverse) {
				alBrightnessBreathX += options.ambientLightBreathSpeed;
				if(alBrightnessBreathX > 1.00f){
					alBrightnessBreathX = 1.00f;
					alReverse = false;
				}
			} else {
				alBrightnessBreathX -= options.ambientLightBreathSpeed;
				if(alBrightnessBreathX < 0.00f){
					alBrightnessBreathX = 0.00f;
					alReverse = true;
					breathLedEffectCycle++;
				}
			}
			
			if(breathLedEffectCycle <= 1) {
				ambientLight.r = 255;
				ambientLight.g = 0;
				ambientLight.b = 255;
			} else if ((breathLedEffectCycle > 1) && (breathLedEffectCycle <= 3)) {
				ambientLight.r = 255;
				ambientLight.g = 0;
				ambientLight.b = 0;
			} else if ((breathLedEffectCycle > 3) && (breathLedEffectCycle <= 5)) {
				ambientLight.r = 0;
				ambientLight.g = 255;
				ambientLight.b = 0;
			} else if ((breathLedEffectCycle > 5) && (breathLedEffectCycle <= 7)) {
				ambientLight.r= 0;
				ambientLight.g = 0;
				ambientLight.b = 255;
			}
			else {
				breathLedEffectCycle = 0;	
			}
			// Fill Frame
			for(int i = 0; i < maxFrame; i++) {
				frame[alStartIndex + i] = ambientLight.value(Animation::format, alBrightnessBreathX);
			}
			break;
		case AL_CUSTOM_EFFECT_STATIC_THEME:
			multipleOfCustomStaticThemeCount = maxFrame / AL_COL;
			remainderOfCustomStaticThemeCount = maxFrame % AL_COL;
			// Fill frame with extras on remainder
			for(int i = 0; i < multipleOfCustomStaticThemeCount; i++){
				for(int j = 0; j < AL_COL; j++){
					frame[alStartIndex + i*AL_COL + j] = alCustomStaticTheme[options.alCustomStaticThemeIndex][j].value(Animation::format, options.alStaticBrightnessCustomThemeX);
				}
			}
			if(remainderOfCustomStaticThemeCount != 0){
				for(int k = 0; k < remainderOfCustomStaticThemeCount; k++){
					frame[alStartIndex + multipleOfCustomStaticThemeCount * AL_COL + k] = alCustomStaticTheme[options.alCustomStaticThemeIndex][k].value(Animation::format, options.alStaticBrightnessCustomThemeX);
				}
			}
			break;
		default:
			break;
	}
}

void NeoPicoLEDAddon::ambientLightLinkage() {
	float preLinkageBrightnessX = as.GetLinkageModeOfBrightnessX();
	for(int i = 0; i < multipleOfButtonLedsCount; i++){ // Repeat buttons
		for(int j = 0; j < buttonLedCount; j++){
			frame[alLinkageStartIndex + i*buttonLedCount + j] = as.linkageFrame[j].value(Animation::format, preLinkageBrightnessX);
		}
	}
	
	if(remainderOfButtonLedsCount != 0){ // Remainder
		for(int k = 0; k < remainderOfButtonLedsCount; k++){
			frame[alLinkageStartIndex + multipleOfButtonLedsCount * buttonLedCount + k] = as.linkageFrame[k].value(Animation::format, preLinkageBrightnessX);
		}
	}
}

void NeoPicoLEDAddon::process() {
    const LEDOptions& ledOptions = Storage::getInstance().getLedOptions();
    if (!isValidPin(ledOptions.dataPin) || !time_reached(this->nextRunTime))
        return;

    AnimationOptions &animationOptions = Storage::getInstance().getAnimationOptions();

    // Get turbo options (turbo RGB led)
    const TurboOptions& turboOptions = Storage::getInstance().getAddonOptions().turboOptions;
    Gamepad * gamepad = Storage::getInstance().GetProcessedGamepad();
    GamepadHotkey action = animationHotkeys(gamepad);
    if (ledOptions.pledType == PLED_TYPE_RGB) {
        if (gamepad->auxState.playerID.enabled && gamepad->auxState.playerID.active) {
            switch (gamepad->getOptions().inputMode) {
                case INPUT_MODE_XINPUT:
                    animationState = getXInputAnimationNEOPICO(gamepad->auxState.playerID.ledValue);
                    break;
                case INPUT_MODE_PS3:
                    animationState = getPS3AnimationNEOPICO(gamepad->auxState.playerID.ledValue);
                    break;
                case INPUT_MODE_PS4:
                case INPUT_MODE_PS5:
                case INPUT_MODE_P5GENERAL:
                    animationState = getPS4AnimationNEOPICO(gamepad->auxState.playerID.ledBlinkOn, gamepad->auxState.playerID.ledBlinkOff);
                    break;
                case INPUT_MODE_XBONE:
                    animationState = getXBoneAnimationNEOPICO(gamepad);
                    break;
                case INPUT_MODE_SWITCH_PRO:
                    animationState = getSwitchProAnimationNEOPICO(gamepad->auxState.playerID.ledValue);
                    break;
                default:
                    break;
            }
        }

        if (neoPLEDs != nullptr && animationState.animation != PLED_ANIM_NONE) {
            neoPLEDs->animate(animationState);
        }
    }

    if ( action != HOTKEY_LEDS_NONE ) {
        as.HandleEvent(action);
    }

    uint32_t buttonState = withSharedS1A2Presses(gamepad->state.dpad << 16 | gamepad->state.buttons);
    vector<Pixel> pressed;
    for (auto row : matrix.pixels)
    {
        for (auto pixel : row)
        {
            if (buttonState & pixel.mask)
                pressed.push_back(pixel);
        }
    }
    if (pressed.size() > 0)
        as.HandlePressed(pressed);
    else
        as.ClearPressed();

	// Animation Station calls Effect
    as.Animate();

    if (ledOptions.turnOffWhenSuspended && get_usb_suspended()) {
        as.DimBrightnessTo0();
    } else {
        as.SetBrightness(as.GetBrightness());
    }

	// Copy Animation Station to NeoPico w/ Brightness Modification
    as.ApplyBrightness(&frame[0]);

    // Apply the player LEDs to our first 4 leds if we're in NEOPIXEL mode
    if (ledOptions.pledType == PLED_TYPE_RGB) {
        int32_t pledIndexes[] = { ledOptions.pledIndex1, ledOptions.pledIndex2, ledOptions.pledIndex3, ledOptions.pledIndex4 };
        for (int i = 0; i < PLED_COUNT; i++) {
            if (pledIndexes[i] < 0 || pledIndexes[i] > 99)
                continue;

            float level = (static_cast<float>(PLED_MAX_LEVEL - neoPLEDs->getLedLevels()[i]) / static_cast<float>(PLED_MAX_LEVEL));
            float brightness = as.GetBrightnessX() * level;
            if (gamepad->auxState.sensors.statusLight.enabled && gamepad->auxState.sensors.statusLight.active) {
                rgbPLEDValues[i] = (RGB(gamepad->auxState.sensors.statusLight.color.red, gamepad->auxState.sensors.statusLight.color.green, gamepad->auxState.sensors.statusLight.color.blue)).value(neopico.GetFormat(), brightness);
            } else {
                rgbPLEDValues[i] = ((RGB)ledOptions.pledColor).value(neopico.GetFormat(), brightness);
            }
            frame[pledIndexes[i]] = rgbPLEDValues[i];
        }
    }

    // Turbo LED is a separate RGB that is on if turbo is on, and off if its off
    if ( turboOptions.turboLedType == PLED_TYPE_RGB ) { // RGB or PWM?
        if ( gamepad->auxState.turbo.activity == 1) { // Turbo is on (active sensor)
            if (turboOptions.turboLedIndex >= 0 && turboOptions.turboLedIndex < 100) { // Double check index value
                float brightness = as.GetBrightnessX();
                frame[turboOptions.turboLedIndex] = ((RGB)turboOptions.turboLedColor).value(neopico.GetFormat(), brightness);
            }
        }
    }

    // Case RGB LEDs for a single static color go here
    if ( ledOptions.caseRGBIndex >= 0 &&
            ledOptions.caseRGBIndex < LOGICAL_LED_MAX &&
            ledOptions.caseRGBCount > 0 ) {
            if (static_cast<AnimationEffects>(animationOptions.baseAnimationIndex) != AnimationEffects::EFFECT_GRID_GRADIENT) {
                    ambientHotkeys(gamepad);
                    if ( ledOptions.caseRGBType == CASE_RGB_TYPE_AMBIENT ) {
                            this->ambientLightCustom();
                    } else if ( ledOptions.caseRGBType == CASE_RGB_TYPE_LINKED ) {
                            this->ambientLightLinkage(); //Custom mode
                    }
            }
    }

    applyCaseBrightness(ledOptions);

    if (pollLedTest())
        renderLedTest();
    else
        outputFrame();
    this->nextRunTime = make_timeout_time_ms(intervalMS);
}

std::vector<uint8_t> * NeoPicoLEDAddon::getLEDPositions(string button, std::vector<std::vector<uint8_t>> *positions)
{
    int buttonPosition = buttonPositions[button];
    if (buttonPosition < 0 || static_cast<size_t>(buttonPosition) >= positions->size())
        return &EMPTY_VECTOR;
    else
        return &positions->at(buttonPosition);
}

// Macro for Pixel() declarations
#define PIXEL(BUTTON, MASK) \
    Pixel(buttonPositions[BUTTON], MASK, *getLEDPositions(BUTTON, positions))

/**
 * @brief Create an LED layout using a 2x4 matrix.
 */
std::vector<std::vector<Pixel>> NeoPicoLEDAddon::generatedLEDButtons(std::vector<std::vector<uint8_t>> *positions)
{
    std::vector<std::vector<Pixel>> pixels =
    {
        {
            PIXEL(BUTTON_LABEL_B3, GAMEPAD_MASK_B3),
            PIXEL(BUTTON_LABEL_B1, GAMEPAD_MASK_B1),
        },
        {
            PIXEL(BUTTON_LABEL_B4, GAMEPAD_MASK_B4),
            PIXEL(BUTTON_LABEL_B2, GAMEPAD_MASK_B2),
        },
        {
            PIXEL(BUTTON_LABEL_R1, GAMEPAD_MASK_R1),
            PIXEL(BUTTON_LABEL_R2, GAMEPAD_MASK_R2),
        },
        {
            PIXEL(BUTTON_LABEL_L1, GAMEPAD_MASK_L1),
            PIXEL(BUTTON_LABEL_L2, GAMEPAD_MASK_L2),
        },
        {
            PIXEL(BUTTON_LABEL_LEFT, GAMEPAD_MASK_DL),
            PIXEL(BUTTON_LABEL_DOWN, GAMEPAD_MASK_DD),
            PIXEL(BUTTON_LABEL_RIGHT, GAMEPAD_MASK_DR),
            PIXEL(BUTTON_LABEL_UP, GAMEPAD_MASK_DU),
            PIXEL(BUTTON_LABEL_S1, GAMEPAD_MASK_S1),
            PIXEL(BUTTON_LABEL_S2, GAMEPAD_MASK_S2),
            PIXEL(BUTTON_LABEL_L3, GAMEPAD_MASK_L3),
            PIXEL(BUTTON_LABEL_R3, GAMEPAD_MASK_R3),
            PIXEL(BUTTON_LABEL_A1, GAMEPAD_MASK_A1),
            PIXEL(BUTTON_LABEL_A2, GAMEPAD_MASK_A2),
        },
    };

    return pixels;
}

/**
 * @brief Create an LED layout using a 3x8 matrix.
 */
std::vector<std::vector<Pixel>> NeoPicoLEDAddon::generatedLEDStickless(vector<vector<uint8_t>> *positions)
{
    std::vector<std::vector<Pixel>> pixels =
    {
        {
            PIXEL(BUTTON_LABEL_LEFT, GAMEPAD_MASK_DL),
            NO_PIXEL,
            NO_PIXEL,
        },
        {
            PIXEL(BUTTON_LABEL_DOWN, GAMEPAD_MASK_DD),
            NO_PIXEL,
            NO_PIXEL,
        },
        {
            PIXEL(BUTTON_LABEL_RIGHT, GAMEPAD_MASK_DR),
            NO_PIXEL,
            NO_PIXEL,
        },
        {
            PIXEL(BUTTON_LABEL_UP, GAMEPAD_MASK_DU),
            NO_PIXEL,
            NO_PIXEL,
        },
        {
            PIXEL(BUTTON_LABEL_B3, GAMEPAD_MASK_B3),
            PIXEL(BUTTON_LABEL_B1, GAMEPAD_MASK_B1),
            NO_PIXEL,
        },
        {
            PIXEL(BUTTON_LABEL_B4, GAMEPAD_MASK_B4),
            PIXEL(BUTTON_LABEL_B2, GAMEPAD_MASK_B2),
            NO_PIXEL,
        },
        {
            PIXEL(BUTTON_LABEL_R1, GAMEPAD_MASK_R1),
            PIXEL(BUTTON_LABEL_R2, GAMEPAD_MASK_R2),
            NO_PIXEL,
        },
        {
            PIXEL(BUTTON_LABEL_L1, GAMEPAD_MASK_L1),
            PIXEL(BUTTON_LABEL_L2, GAMEPAD_MASK_L2),
            NO_PIXEL,
        },
        {
            PIXEL(BUTTON_LABEL_S1, GAMEPAD_MASK_S1),
            PIXEL(BUTTON_LABEL_S2, GAMEPAD_MASK_S2),
            PIXEL(BUTTON_LABEL_L3, GAMEPAD_MASK_L3),
            PIXEL(BUTTON_LABEL_R3, GAMEPAD_MASK_R3),
            PIXEL(BUTTON_LABEL_A1, GAMEPAD_MASK_A1),
            PIXEL(BUTTON_LABEL_A2, GAMEPAD_MASK_A2),
        },
    };

    return pixels;
}

/**
 * @brief Create an LED layout using a 2x7 matrix.
 */
std::vector<std::vector<Pixel>> NeoPicoLEDAddon::generatedLEDWasd(std::vector<std::vector<uint8_t>> *positions)
{
    std::vector<std::vector<Pixel>> pixels =
    {
        {
            NO_PIXEL,
            PIXEL(BUTTON_LABEL_LEFT, GAMEPAD_MASK_DL),
        },
        {
            PIXEL(BUTTON_LABEL_UP, GAMEPAD_MASK_DU),
            PIXEL(BUTTON_LABEL_DOWN, GAMEPAD_MASK_DD),
        },
        {
            NO_PIXEL,
            PIXEL(BUTTON_LABEL_RIGHT, GAMEPAD_MASK_DR),
        },
        {
            PIXEL(BUTTON_LABEL_B3, GAMEPAD_MASK_B3),
            PIXEL(BUTTON_LABEL_B1, GAMEPAD_MASK_B1),
        },
        {
            PIXEL(BUTTON_LABEL_B4, GAMEPAD_MASK_B4),
            PIXEL(BUTTON_LABEL_B2, GAMEPAD_MASK_B2),
        },
        {
            PIXEL(BUTTON_LABEL_R1, GAMEPAD_MASK_R1),
            PIXEL(BUTTON_LABEL_R2, GAMEPAD_MASK_R2),
        },
        {
            PIXEL(BUTTON_LABEL_L1, GAMEPAD_MASK_L1),
            PIXEL(BUTTON_LABEL_L2, GAMEPAD_MASK_L2),
        },
        {
            PIXEL(BUTTON_LABEL_S1, GAMEPAD_MASK_S1),
            PIXEL(BUTTON_LABEL_S2, GAMEPAD_MASK_S2),
            PIXEL(BUTTON_LABEL_L3, GAMEPAD_MASK_L3),
            PIXEL(BUTTON_LABEL_R3, GAMEPAD_MASK_R3),
            PIXEL(BUTTON_LABEL_A1, GAMEPAD_MASK_A1),
            PIXEL(BUTTON_LABEL_A2, GAMEPAD_MASK_A2),
        },
    };

    return pixels;
}

/**
 * @brief Create an LED layout using a 2x7 matrix for the mirrored Fightboard.
 */
std::vector<std::vector<Pixel>> NeoPicoLEDAddon::generatedLEDWasdFBM(std::vector<std::vector<uint8_t>> *positions)
{
    std::vector<std::vector<Pixel>> pixels =
    {
        {
            PIXEL(BUTTON_LABEL_L1, GAMEPAD_MASK_L1),
            PIXEL(BUTTON_LABEL_L2, GAMEPAD_MASK_L2),
        },
        {
            PIXEL(BUTTON_LABEL_R1, GAMEPAD_MASK_R1),
            PIXEL(BUTTON_LABEL_R2, GAMEPAD_MASK_R2),
        },
        {
            PIXEL(BUTTON_LABEL_B4, GAMEPAD_MASK_B4),
            PIXEL(BUTTON_LABEL_B2, GAMEPAD_MASK_B2),
        },
        {
            PIXEL(BUTTON_LABEL_B3, GAMEPAD_MASK_B3),
            PIXEL(BUTTON_LABEL_B1, GAMEPAD_MASK_B1),
        },
        {
            NO_PIXEL,
            PIXEL(BUTTON_LABEL_LEFT, GAMEPAD_MASK_DL),
        },
        {
            PIXEL(BUTTON_LABEL_UP, GAMEPAD_MASK_DU),
            PIXEL(BUTTON_LABEL_DOWN, GAMEPAD_MASK_DD),
        },
        {
            NO_PIXEL,
            PIXEL(BUTTON_LABEL_RIGHT, GAMEPAD_MASK_DR),
        },
        {
            PIXEL(BUTTON_LABEL_S1, GAMEPAD_MASK_S1),
            PIXEL(BUTTON_LABEL_S2, GAMEPAD_MASK_S2),
            PIXEL(BUTTON_LABEL_L3, GAMEPAD_MASK_L3),
            PIXEL(BUTTON_LABEL_R3, GAMEPAD_MASK_R3),
            PIXEL(BUTTON_LABEL_A1, GAMEPAD_MASK_A1),
            PIXEL(BUTTON_LABEL_A2, GAMEPAD_MASK_A2),
        },
    };

    return pixels;
}

std::vector<std::vector<Pixel>> NeoPicoLEDAddon::createLEDLayout(ButtonLayout layout, uint8_t ledsPerPixel, uint8_t ledButtonCount)
{
    vector<vector<uint8_t>> positions(ledButtonCount);
    for (int i = 0; i != ledButtonCount; i++)
    {
        positions[i].resize(ledsPerPixel);
        for (int l = 0; l != ledsPerPixel; l++)
            positions[i][l] = (i * ledsPerPixel) + l;
    }

    switch (static_cast<ButtonLayout>(layout))
    {
        case BUTTON_LAYOUT_STICKLESS:
        case BUTTON_LAYOUT_OPENCORE0WASDA:
        case BUTTON_LAYOUT_STICKLESS_13:
        case BUTTON_LAYOUT_STICKLESS_14:
        case BUTTON_LAYOUT_STICKLESS_16:
        case BUTTON_LAYOUT_STICKLESS_R16:
        case BUTTON_LAYOUT_BOARD_DEFINED_A:
            return generatedLEDStickless(&positions);
        case BUTTON_LAYOUT_FIGHTBOARD_MIRRORED:
            return generatedLEDWasdFBM(&positions);
        case BUTTON_LAYOUT_BUTTONS_ANGLED:
        case BUTTON_LAYOUT_FIGHTBOARD_STICK:
            return generatedLEDWasd(&positions);
        case BUTTON_LAYOUT_BLANKA:
        case BUTTON_LAYOUT_BUTTONS_BASIC:
        case BUTTON_LAYOUT_KEYBOARD_ANGLED:
        case BUTTON_LAYOUT_KEYBOARDA:
        case BUTTON_LAYOUT_DANCEPADA:
        case BUTTON_LAYOUT_TWINSTICKA:
        case BUTTON_LAYOUT_ARCADE:
        case BUTTON_LAYOUT_VLXA:
        default:
            return generatedLEDButtons(&positions);
    }

    assert(false);
    return std::vector<std::vector<Pixel>>();
}

uint8_t NeoPicoLEDAddon::setupButtonPositions()
{
    const LEDOptions& ledOptions = Storage::getInstance().getLedOptions();
    buttonPositions.clear();
    buttonPositions.emplace(BUTTON_LABEL_UP, ledOptions.indexUp);
    buttonPositions.emplace(BUTTON_LABEL_DOWN, ledOptions.indexDown);
    buttonPositions.emplace(BUTTON_LABEL_LEFT, ledOptions.indexLeft);
    buttonPositions.emplace(BUTTON_LABEL_RIGHT, ledOptions.indexRight);
    buttonPositions.emplace(BUTTON_LABEL_B1, ledOptions.indexB1);
    buttonPositions.emplace(BUTTON_LABEL_B2, ledOptions.indexB2);
    buttonPositions.emplace(BUTTON_LABEL_B3, ledOptions.indexB3);
    buttonPositions.emplace(BUTTON_LABEL_B4, ledOptions.indexB4);
    buttonPositions.emplace(BUTTON_LABEL_L1, ledOptions.indexL1);
    buttonPositions.emplace(BUTTON_LABEL_R1, ledOptions.indexR1);
    buttonPositions.emplace(BUTTON_LABEL_L2, ledOptions.indexL2);
    buttonPositions.emplace(BUTTON_LABEL_R2, ledOptions.indexR2);
    buttonPositions.emplace(BUTTON_LABEL_S1, ledOptions.indexS1);
    buttonPositions.emplace(BUTTON_LABEL_S2, ledOptions.indexS2);
    buttonPositions.emplace(BUTTON_LABEL_L3, ledOptions.indexL3);
    buttonPositions.emplace(BUTTON_LABEL_R3, ledOptions.indexR3);
    buttonPositions.emplace(BUTTON_LABEL_A1, ledOptions.indexA1);
    buttonPositions.emplace(BUTTON_LABEL_A2, ledOptions.indexA2);

    // Button slot k owns logical LEDs [k * ledsPerButton, (k + 1) * ledsPerButton).
    // Slots are sized by the highest configured index (not by the number of mapped
    // buttons) so that gaps in ledButtonMap cannot index past the position table.
    // Slots that would not fit into the logical frame are treated as unmapped.
    const uint32_t ledsPerButton = std::clamp<uint32_t>(ledOptions.ledsPerButton, 1, LOGICAL_LED_MAX);
    const int maxSlots = static_cast<int>(LOGICAL_LED_MAX / ledsPerButton);

    int slotCount = 0;
    for (auto& buttonPosition : buttonPositions)
    {
        if (buttonPosition.second < 0 || buttonPosition.second >= maxSlots)
        {
            buttonPosition.second = -1;
            continue;
        }
        slotCount = std::max(slotCount, buttonPosition.second + 1);
    }

    return static_cast<uint8_t>(slotCount);
}

GamepadHotkey NeoPicoLEDAddon::animationHotkeys(Gamepad *gamepad)
{
    GamepadHotkey action = HOTKEY_LEDS_NONE;
    if (gamepad->pressedS1() && gamepad->pressedS2())
    {
        if (gamepad->pressedB3())
        {
            action = HOTKEY_LEDS_ANIMATION_UP;
            gamepad->state.buttons &= ~(GAMEPAD_MASK_B3 | GAMEPAD_MASK_S1 | GAMEPAD_MASK_S2);
        }
        else if (gamepad->pressedB1())
        {
            action = HOTKEY_LEDS_ANIMATION_DOWN;
            gamepad->state.buttons &= ~(GAMEPAD_MASK_B1 | GAMEPAD_MASK_S1 | GAMEPAD_MASK_S2);
        }
        else if (gamepad->pressedB4())
        {
            action = HOTKEY_LEDS_BRIGHTNESS_UP;
            gamepad->state.buttons &= ~(GAMEPAD_MASK_B4 | GAMEPAD_MASK_S1 | GAMEPAD_MASK_S2);
        }
        else if (gamepad->pressedB2())
        {
            action = HOTKEY_LEDS_BRIGHTNESS_DOWN;
            gamepad->state.buttons &= ~(GAMEPAD_MASK_B2 | GAMEPAD_MASK_S1 | GAMEPAD_MASK_S2);
        }
        else if (gamepad->pressedR1())
        {
            action = HOTKEY_LEDS_PARAMETER_UP;
            gamepad->state.buttons &= ~(GAMEPAD_MASK_R1 | GAMEPAD_MASK_S1 | GAMEPAD_MASK_S2);
        }
        else if (gamepad->pressedR2())
        {
            action = HOTKEY_LEDS_PARAMETER_DOWN;
            gamepad->state.buttons &= ~(GAMEPAD_MASK_R2 | GAMEPAD_MASK_S1 | GAMEPAD_MASK_S2);
        }
        else if (gamepad->pressedL1())
        {
            action = HOTKEY_LEDS_PRESS_PARAMETER_UP;
            gamepad->state.buttons &= ~(GAMEPAD_MASK_L1 | GAMEPAD_MASK_S1 | GAMEPAD_MASK_S2);
        }
        else if (gamepad->pressedL2())
        {
            action = HOTKEY_LEDS_PRESS_PARAMETER_DOWN;
            gamepad->state.buttons &= ~(GAMEPAD_MASK_L2 | GAMEPAD_MASK_S1 | GAMEPAD_MASK_S2);
        }
        else if (gamepad->pressedL3())
        {
            action = HOTKEY_LEDS_FADETIME_DOWN;
            gamepad->state.buttons &= ~(GAMEPAD_MASK_L3 | GAMEPAD_MASK_S1 | GAMEPAD_MASK_S2);
        }
        else if (gamepad->pressedR3())
        {
            action = HOTKEY_LEDS_FADETIME_UP;
            gamepad->state.buttons &= ~(GAMEPAD_MASK_R3 | GAMEPAD_MASK_S1 | GAMEPAD_MASK_S2);
        }
    }
    return action;
}

void NeoPicoLEDAddon::ambientHotkeys(Gamepad *gamepad)
{
	bool reqSave = false;
    GamepadHotkey action = HOTKEY_LEDS_NONE;
	AnimationOptions & animationOptions = Storage::getInstance().getAnimationOptions();
	LEDOptions & ledOptions = Storage::getInstance().getLedOptions();

	// Only allow Start + Key Ambient Changes if Case RGB is enabled
    if(gamepad->pressedS2() && (gamepad->pressedS1() == false)) // start (not start+back) 
	{ 
		if(gamepad->pressedL1()) { // LB
			action = HOTKEY_AMBIENT_LIGHT_EFFECTS_CHANGE;
			gamepad->state.buttons &= ~(GAMEPAD_MASK_L1 | GAMEPAD_MASK_S2);
			if (lastAmbientAction != action ) {
				// Ambient changes are all done inside of neopico instead of animation station?
				animationOptions.ambientLightEffectsCountIndex++;
				if(animationOptions.ambientLightEffectsCountIndex > AL_EFFECT_MODE_MAX - 1){
					animationOptions.ambientLightEffectsCountIndex = 0;
				}
				// Reset our ambient light RGB
				ambientLight.r = 0x00;
				ambientLight.g = 0x00;
				ambientLight.b = 0x00;
				alCurrentFrame = 0;
				alFrameToRGB = 0;
				alReverse = false;
				chaseLightIndex = ledOptions.caseRGBIndex;
				alBrightnessBreathX = 1.00f;
				breathLedEffectCycle = 0;
				reqSave = true;
			}
		} else if (gamepad->pressedL2()) { // LT (Different from COSMOX, we just cycle instead of temporary disable)
			action = HOTKEY_AMBIENT_LIGHT_EFFECTS_ON_OFF;
			if (lastAmbientAction != action ) {
				// Move the other way
				if(animationOptions.ambientLightEffectsCountIndex == 0 )
					animationOptions.ambientLightEffectsCountIndex = AL_EFFECT_MODE_MAX - 1;
				else
					animationOptions.ambientLightEffectsCountIndex--;
				// Reset our ambient light RGB
				ambientLight.r = 0x00;
				ambientLight.g = 0x00;
				ambientLight.b = 0x00;
				alCurrentFrame = 0;
				alFrameToRGB = 0;
				alReverse = false;
				chaseLightIndex = ledOptions.caseRGBIndex;
				alBrightnessBreathX = 1.00f;
				breathLedEffectCycle = 0;
				reqSave = true;
			}
			// turn off brightness for ambient lights
			gamepad->state.buttons &= ~(GAMEPAD_MASK_L2 | GAMEPAD_MASK_S2);
		} else if (gamepad->pressedB4() && (gamepad->pressedB3() == false)) { // Y  not X+Y
			action = HOTKEY_AMBIENT_LIGHT_EFFECTS_BRIGHTNESS_UP;
			if ( lastAmbientAction != action ) {
				float customBrightnessStep = 1.0f / as.GetBrightnessSteps();
				if ( animationOptions.ambientLightEffectsCountIndex == AL_CUSTOM_EFFECT_CHASE ) {
					animationOptions.alChaseBrightnessCustomX = min(animationOptions.alChaseBrightnessCustomX+customBrightnessStep, 1.00f);
				} else if ( animationOptions.ambientLightEffectsCountIndex == AL_CUSTOM_EFFECT_GRADIENT ) {
					animationOptions.alGradientBrightnessCustomX = min(animationOptions.alGradientBrightnessCustomX+customBrightnessStep, 1.00f);
				} else if ( animationOptions.ambientLightEffectsCountIndex == AL_CUSTOM_EFFECT_STATIC_COLOR ) {
					animationOptions.alStaticColorBrightnessCustomX = min(animationOptions.alStaticColorBrightnessCustomX+customBrightnessStep, 1.00f);
				} else if ( animationOptions.ambientLightEffectsCountIndex == AL_CUSTOM_EFFECT_STATIC_THEME ) {
					animationOptions.alStaticBrightnessCustomThemeX = min(animationOptions.alStaticBrightnessCustomThemeX+customBrightnessStep, 1.00f);
				} // do nothing for breath

				reqSave = true;
			}
			gamepad->state.buttons &= ~(GAMEPAD_MASK_B4 | GAMEPAD_MASK_S2);
		} else if (gamepad->pressedB2()) { // B
			action = HOTKEY_AMBIENT_LIGHT_EFFECTS_BRIGHTNESS_DOWN;
			if ( lastAmbientAction != action ) {
				float customBrightnessStep = 1.0f / as.GetBrightnessSteps();
				if ( animationOptions.ambientLightEffectsCountIndex == AL_CUSTOM_EFFECT_CHASE ) {
					animationOptions.alChaseBrightnessCustomX = max(animationOptions.alChaseBrightnessCustomX-customBrightnessStep, 0.00f);
				} else if ( animationOptions.ambientLightEffectsCountIndex == AL_CUSTOM_EFFECT_GRADIENT ) {
					animationOptions.alGradientBrightnessCustomX = max(animationOptions.alGradientBrightnessCustomX-customBrightnessStep, 0.00f);
				} else if ( animationOptions.ambientLightEffectsCountIndex == AL_CUSTOM_EFFECT_STATIC_COLOR ) {
					animationOptions.alStaticColorBrightnessCustomX = max(animationOptions.alStaticColorBrightnessCustomX-customBrightnessStep, 0.00f);
				} else if ( animationOptions.ambientLightEffectsCountIndex == AL_CUSTOM_EFFECT_STATIC_THEME ) {
					animationOptions.alStaticBrightnessCustomThemeX = max(animationOptions.alStaticBrightnessCustomThemeX-customBrightnessStep, 0.00f);
				} // do nothing for breath
				reqSave = true;
			}
			gamepad->state.buttons &= ~(GAMEPAD_MASK_B2 | GAMEPAD_MASK_S2);
		} else if (gamepad->pressedR1()) { // RB
			action = HOTKEY_AMBIENT_LIGHT_EFFECTS_PARAMETER_UP;
			if ( lastAmbientAction != action ) {
				if ( animationOptions.ambientLightEffectsCountIndex == AL_CUSTOM_EFFECT_STATIC_COLOR ) {
					animationOptions.alCustomStaticColorIndex++;
					if (animationOptions.alCustomStaticColorIndex > AL_STATIC_COLOR_COUNT - 1){
						animationOptions.alCustomStaticColorIndex = 0; // loop
					}
				} else if ( animationOptions.ambientLightEffectsCountIndex == AL_CUSTOM_EFFECT_STATIC_THEME ) {
					animationOptions.alCustomStaticThemeIndex++;
					if (animationOptions.alCustomStaticThemeIndex > AL_ROW - 1){
						animationOptions.alCustomStaticThemeIndex = 0; // loop
					}
				}
				reqSave = true;
			}
			gamepad->state.buttons &= ~(GAMEPAD_MASK_R1 | GAMEPAD_MASK_S2);
		} else if (gamepad->pressedR2()) { // RT
			action = HOTKEY_AMBIENT_LIGHT_EFFECTS_PARAMETER_DOWN;
			if ( lastAmbientAction != action ) {
				if ( animationOptions.ambientLightEffectsCountIndex == AL_CUSTOM_EFFECT_STATIC_COLOR ) {
					if (animationOptions.alCustomStaticColorIndex == 0 ) {
						animationOptions.alCustomStaticColorIndex = AL_STATIC_COLOR_COUNT - 1;
					} else {
						animationOptions.alCustomStaticColorIndex--;
					}
				} else if ( animationOptions.ambientLightEffectsCountIndex == AL_CUSTOM_EFFECT_STATIC_THEME ) {
					if (animationOptions.alCustomStaticThemeIndex == 0 ) {
						animationOptions.alCustomStaticThemeIndex = AL_ROW - 1;
					} else {
						animationOptions.alCustomStaticThemeIndex--;
					}
				}
				reqSave = true;
			}
			gamepad->state.buttons &= ~(GAMEPAD_MASK_R2 | GAMEPAD_MASK_S2);
		} else if (gamepad->pressedL3()) { // LS
			action = HOTKEY_AMBIENT_LIGHT_EFFECTS_FRAME_SPEED_UP;
			if ( lastAmbientAction != action ) {
				if ( animationOptions.ambientLightEffectsCountIndex == AL_CUSTOM_EFFECT_GRADIENT ) {
					animationOptions.ambientLightGradientSpeed = min(animationOptions.ambientLightGradientSpeed+1,(uint32_t)6);
				} else if ( animationOptions.ambientLightEffectsCountIndex == AL_CUSTOM_EFFECT_CHASE ) {
					animationOptions.ambientLightChaseSpeed = max(animationOptions.ambientLightChaseSpeed-20,(int32_t)0);
				} else if ( animationOptions.ambientLightEffectsCountIndex == AL_CUSTOM_EFFECT_BREATH ) {
					animationOptions.ambientLightBreathSpeed = min(animationOptions.ambientLightBreathSpeed+0.01f,0.05f);
				}
				reqSave = true;
			}
			gamepad->state.buttons &= ~(GAMEPAD_MASK_L3 | GAMEPAD_MASK_S2);
		} else if (gamepad->pressedR3()) { // RS
			action = HOTKEY_AMBIENT_LIGHT_EFFECTS_FRAME_SPEED_DOWN;
			if ( lastAmbientAction != action ) {
				if ( animationOptions.ambientLightEffectsCountIndex == AL_CUSTOM_EFFECT_GRADIENT ) {
					animationOptions.ambientLightGradientSpeed = max(animationOptions.ambientLightGradientSpeed-1,(uint32_t)1);
				} else if ( animationOptions.ambientLightEffectsCountIndex == AL_CUSTOM_EFFECT_CHASE ) {
					animationOptions.ambientLightChaseSpeed = min(animationOptions.ambientLightChaseSpeed+20,(int32_t)100);
				} else if ( animationOptions.ambientLightEffectsCountIndex == AL_CUSTOM_EFFECT_BREATH ) {
					animationOptions.ambientLightBreathSpeed = max(animationOptions.ambientLightBreathSpeed-0.01f,0.01f);
				}
				reqSave = true;
			}
			gamepad->state.buttons &= ~(GAMEPAD_MASK_R3 | GAMEPAD_MASK_S2);
		} else if (gamepad->pressedB1() && gamepad->pressedB3()) { // A + X
			// Cycle through off, ambient, and linked
			action = HOTKEY_AMBIENT_LIGHT_EFFECTS_CUSTOM_LINKAGE;
			if ( lastAmbientAction != action ) {
			    if ( ledOptions.caseRGBType == CASE_RGB_TYPE_AMBIENT ) {
					ledOptions.caseRGBType = CASE_RGB_TYPE_LINKED;
				} else if ( ledOptions.caseRGBType == CASE_RGB_TYPE_LINKED ) {
					ledOptions.caseRGBType = CASE_RGB_TYPE_NONE;
				} else if ( ledOptions.caseRGBType == CASE_RGB_TYPE_NONE ) {
					ledOptions.caseRGBType = CASE_RGB_TYPE_AMBIENT;
				}
				reqSave = true;
			}
			gamepad->state.buttons &= ~(GAMEPAD_MASK_B1 | GAMEPAD_MASK_B3 | GAMEPAD_MASK_S2);
		}
	}

	if (reqSave) {
		EventManager::getInstance().triggerEvent(new GPStorageSaveEvent(false));
	}

	lastAmbientAction = action;
}
