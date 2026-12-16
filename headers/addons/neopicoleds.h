/*
* SPDX-License-Identifier: MIT
* SPDX-FileCopyrightText: Copyright (c) 2021 Jason Skuby (mytechtoybox.com)
*/

#ifndef _NEOPICOLEDS_H_
#define _NEOPICOLEDS_H_

// Pico Includes
#include <string>
#include <vector>
#include <map>

// GP2040 Includes
#include "helper.h"
#include "gamepad.h"
#include "gpaddon.h"
#include "storagemanager.h"

// MPGS
#include "BoardConfig.h"
#include "animationstation.h"
#include "NeoPico.h"

#include "enums.pb.h"

#ifndef BOARD_LEDS_PIN
#define BOARD_LEDS_PIN -1
#endif

#ifndef BUTTON_LAYOUT
#define BUTTON_LAYOUT BUTTON_LAYOUT_ARCADE
#endif

#ifndef LED_FORMAT
#define LED_FORMAT LED_FORMAT_GRB
#endif

#ifndef LEDS_PER_PIXEL
#define LEDS_PER_PIXEL 1
#endif

#ifndef LEDS_BRIGHTNESS
#define LEDS_BRIGHTNESS 75
#endif

#ifndef LEDS_BASE_ANIMATION_INDEX
#define LEDS_BASE_ANIMATION_INDEX 2//1
#endif

#ifndef LEDS_STATIC_COLOR_INDEX
#define LEDS_STATIC_COLOR_INDEX 2
#endif

#ifndef LEDS_BUTTON_COLOR_INDEX
#define LEDS_BUTTON_COLOR_INDEX 1
#endif

#ifndef LEDS_THEME_INDEX
#define LEDS_THEME_INDEX 0
#endif

#ifndef GRID_GRADIENT_COLOR_A
#define GRID_GRADIENT_COLOR_A 0x0000FF
#endif

#ifndef GRID_GRADIENT_COLOR_B
#define GRID_GRADIENT_COLOR_B 0xFF00FF
#endif

#ifndef GRID_GRADIENT_COLOR_C
#define GRID_GRADIENT_COLOR_C 0x00FFFF
#endif

#ifndef GRID_GRADIENT_COLOR_D
#define GRID_GRADIENT_COLOR_D 0xFFFF00
#endif

#ifndef GRID_GRADIENT_PRESS_COLOR
#define GRID_GRADIENT_PRESS_COLOR 0xFFFFFF
#endif

#ifndef GRID_GRADIENT_SPEED
#define GRID_GRADIENT_SPEED 2
#endif

#ifndef GRID_GRADIENT_PRESET
#define GRID_GRADIENT_PRESET 0
#endif

#ifndef GRID_GRADIENT_LEVER_NORMAL
#define GRID_GRADIENT_LEVER_NORMAL 0x202020
#endif

#ifndef GRID_GRADIENT_LEVER_PRESS
#define GRID_GRADIENT_LEVER_PRESS 0x00FFFF
#endif

#ifndef GRID_GRADIENT_CASE_NORMAL
#define GRID_GRADIENT_CASE_NORMAL 0x000000
#endif

#ifndef GRID_GRADIENT_CASE_PRESS
#define GRID_GRADIENT_CASE_PRESS 0xFF8000
#endif

#ifndef LEDS_RAINBOW_CYCLE_TIME
#define LEDS_RAINBOW_CYCLE_TIME 40
#endif

#ifndef LEDS_CHASE_CYCLE_TIME
#define LEDS_CHASE_CYCLE_TIME 85
#endif

#ifndef LEDS_PRESS_COLOR_COOLDOWN_TIME
#define LEDS_PRESS_COLOR_COOLDOWN_TIME 0
#endif

#ifndef LED_BRIGHTNESS_MAXIMUM
#define LED_BRIGHTNESS_MAXIMUM 128
#endif

#ifndef LED_BRIGHTNESS_STEPS
#define LED_BRIGHTNESS_STEPS 5
#endif

#ifndef LEDS_DPAD_LEFT
#define LEDS_DPAD_LEFT  -1
#endif

#ifndef LEDS_DPAD_DOWN
#define LEDS_DPAD_DOWN  -1
#endif

#ifndef LEDS_DPAD_RIGHT
#define LEDS_DPAD_RIGHT -1
#endif

#ifndef LEDS_DPAD_UP
#define LEDS_DPAD_UP    -1
#endif

#ifndef LEDS_BUTTON_B1
#define LEDS_BUTTON_B1  -1
#endif

#ifndef LEDS_BUTTON_B2
#define LEDS_BUTTON_B2  -1
#endif

#ifndef LEDS_BUTTON_B3
#define LEDS_BUTTON_B3  -1
#endif

#ifndef LEDS_BUTTON_B4
#define LEDS_BUTTON_B4  -1
#endif

#ifndef LEDS_BUTTON_R1
#define LEDS_BUTTON_R1  -1
#endif

#ifndef LEDS_BUTTON_L1
#define LEDS_BUTTON_L1  -1
#endif

#ifndef LEDS_BUTTON_L2
#define LEDS_BUTTON_L2  -1
#endif

#ifndef LEDS_BUTTON_R2
#define LEDS_BUTTON_R2  -1
#endif

#ifndef LEDS_BUTTON_S1
#define LEDS_BUTTON_S1  -1
#endif

#ifndef LEDS_BUTTON_S2
#define LEDS_BUTTON_S2  -1
#endif

#ifndef LEDS_BUTTON_L3
#define LEDS_BUTTON_L3  -1
#endif

#ifndef LEDS_BUTTON_R3
#define LEDS_BUTTON_R3  -1
#endif

#ifndef LEDS_BUTTON_A1
#define LEDS_BUTTON_A1  -1
#endif

#ifndef LEDS_BUTTON_A2
#define LEDS_BUTTON_A2  -1
#endif

#ifndef LEDS_TURN_OFF_WHEN_SUSPENDED
#define LEDS_TURN_OFF_WHEN_SUSPENDED 0
#endif

#ifndef CASE_RGB_TYPE
#define CASE_RGB_TYPE CASE_RGB_TYPE_NONE
#endif

#ifndef CASE_RGB_INDEX
#define CASE_RGB_INDEX -1
#endif

#ifndef CASE_RGB_COUNT
#define CASE_RGB_COUNT 0
#endif

#ifndef AMBIENT_LIGHT_EFFECT
#define AMBIENT_LIGHT_EFFECT AL_CUSTOM_EFFECT_STATIC_COLOR
#endif

#ifndef AMBIENT_STATIC_COLOR_BRIGHTNESS
#define AMBIENT_STATIC_COLOR_BRIGHTNESS 1.00f
#endif

#ifndef AMBIENT_GRADIENT_COLOR_BRIGHTNESS
#define AMBIENT_GRADIENT_COLOR_BRIGHTNESS 1.00f
#endif

#ifndef AMBIENT_CHASE_COLOR_BRIGHTNESS
#define AMBIENT_CHASE_COLOR_BRIGHTNESS 1.00f
#endif

#ifndef AMBIENT_CUSTOM_THEME_BRIGHTNESS
#define AMBIENT_CUSTOM_THEME_BRIGHTNESS 1.00f
#endif

#ifndef AMBIENT_GRADIENT_SPEED
#define AMBIENT_GRADIENT_SPEED 2
#endif

#ifndef AMBIENT_CHASE_SPEED
#define AMBIENT_CHASE_SPEED 100
#endif

#ifndef AMBIENT_BREATH_SPEED
#define AMBIENT_BREATH_SPEED 0.01f
#endif

#ifndef AMBIENT_CUSTOM_THEME
#define AMBIENT_CUSTOM_THEME 0
#endif

#ifndef AMBIENT_STATIC_COLOR
#define AMBIENT_STATIC_COLOR ANIMATION_COLOR_PURPLE
#endif

// Size of the logical LED frame every animation renders into.
#define LOGICAL_LED_MAX 100

// physicalMap value that keeps a physical LED dark.
#define PHYSICAL_MAP_OFF 0xFF

// ---------------------------------------------------------------------------
// LED test / identify mode (web configurator only, never persisted).
// The web server (Core0) posts a command, the LED addon (Core1) renders it
// instead of the normal output until it is cancelled or times out.
// ---------------------------------------------------------------------------
enum LedTestMode : uint8_t {
    LED_TEST_OFF = 0,
    LED_TEST_RANGE = 1,    // light physical [start, end] in `color`, everything else dark
    LED_TEST_RULER = 2,    // every 10th LED red, every 5th green, others dim white
    LED_TEST_PREVIEW = 3,  // normal animation through an unsaved physical map (+ optional highlight)
};

#define LED_TEST_TIMEOUT_MS_DEFAULT 15000
#define LED_TEST_TIMEOUT_MS_MAX 60000
// Test colours are scaled to this fraction of full intensity (USB power budget).
#define LED_TEST_BRIGHTNESS 0.15f

struct LedTestCommand {
    LedTestMode mode;
    uint16_t count;          // physical LEDs to drive (1..NEOPICO_MAX_PIXELS)
    int16_t start;           // RANGE: first physical LED / PREVIEW: highlight start (-1 = none)
    int16_t end;             // inclusive
    uint32_t color;          // 0xRRGGBB
    uint32_t timeoutMs;      // test ends automatically after this much time without a new command
    uint8_t map[NEOPICO_MAX_PIXELS]; // PREVIEW: logical index per physical LED, PHYSICAL_MAP_OFF = dark
};

// Called from the web server. Thread-safe with respect to the LED addon.
void ledTestSubmit(const LedTestCommand& command);

// Neo Pixel needs to tie into PlayerLEDS led Levels
class NeoPicoPlayerLEDs : public PlayerLEDs
{
public:
    virtual void setup(){}
    virtual void display(){}
    uint16_t * getLedLevels() { return ledLevels; }
};

#define NeoPicoLEDName "NeoPicoLED"

// NeoPico LED Addon
class NeoPicoLEDAddon : public GPAddon {
public:
    virtual bool available();
    virtual void setup();
    virtual void preprocess() {}
    virtual void process();
    virtual void postprocess(bool sent) {}
    virtual void reinit() {}
    virtual std::string name() { return NeoPicoLEDName; }    
	void ambientLightLinkage(); 
    
private:
    std::vector<uint8_t> * getLEDPositions(std::string button, std::vector<std::vector<uint8_t>> *positions);
    std::vector<std::vector<Pixel>> generatedLEDButtons(std::vector<std::vector<uint8_t>> *positions);
    std::vector<std::vector<Pixel>> generatedLEDStickless(std::vector<std::vector<uint8_t>> *positions);
    std::vector<std::vector<Pixel>> generatedLEDWasd(std::vector<std::vector<uint8_t>> *positions);
    std::vector<std::vector<Pixel>> generatedLEDWasdFBM(std::vector<std::vector<uint8_t>> *positions);
    std::vector<std::vector<Pixel>> createLEDLayout(ButtonLayout layout, uint8_t ledsPerPixel, uint8_t ledButtonCount);
    uint8_t setupButtonPositions();
    void setupPhysicalMap(const LEDOptions& ledOptions);
    void applyCaseBrightness(const LEDOptions& ledOptions);
    void outputFrame();
    bool pollLedTest();
    void renderLedTest();
    void endLedTest();

    // LED test state (Core1 copy of the last accepted command)
    LedTestCommand ledTest;
    LedTestCommand ledTestIncoming; // scratch copy (kept off the small Core1 stack)
    bool ledTestActive = false;
    uint32_t ledTestSeqSeen = 0;
    absolute_time_t ledTestExpiry;
    uint16_t ledTestDrivenCount = 0; // largest pixel count driven during the test
    GamepadHotkey animationHotkeys(Gamepad *gamepad);
    void ambientHotkeys(Gamepad *gamepad);
    void ambientLightCustom();
    const uint32_t intervalMS = 10;
    absolute_time_t nextRunTime;
    int ledCount;
    int buttonLedCount;
    PixelMatrix matrix;
    NeoPico neopico;
    PLEDAnimationState animationState; // NeoPico can control the player LEDs
    NeoPicoPlayerLEDs * neoPLEDs = nullptr;
    AnimationStation as;
    std::map<std::string, int> buttonPositions;
    PLEDType ledType;
    GamepadHotkey lastAmbientAction;
    uint32_t frame[LOGICAL_LED_MAX];      // logical frame (all effects render here)

    // Physical LED remap (see LEDOptions.physicalMap*)
    bool physicalMapActive = false;
    uint16_t physicalLedCount = 0;
    uint8_t physicalMap[NEOPICO_MAX_PIXELS];
    uint32_t physicalFrame[NEOPICO_MAX_PIXELS];

    // Ambient neopico leds
	float alBrightnessBreathX;
	uint8_t breathLedEffectCycle;
	bool alReverse;
	int alCurrentFrame;
	int alFrameToRGB;
	int alFrameSpeed;
    RGB ambientLight;
	absolute_time_t nextRunTimeAmbientLight;
    uint8_t chaseLightIndex;
    uint8_t chaseLightMaxIndexPos;

    uint8_t multipleOfButtonLedsCount;
    uint8_t remainderOfButtonLedsCount;

    uint8_t alLinkageStartIndex;
};

#endif
