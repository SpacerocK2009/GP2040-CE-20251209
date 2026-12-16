#include "SplashScreen.h"

#include <string.h>

#include "pico/stdlib.h"
#include "drivermanager.h"

void SplashScreen::init() {
    getRenderer()->clearScreen();
    splashStartTime = getMillis();
    configMode = DriverManager::getInstance().isConfigMode();

    // Uploaded from the web configurator first, then the built-in one.
    animation = nullptr;
    if (getDisplayOptions().splashMode != static_cast<SplashMode>(SPLASH_MODE_NONE) &&
        loadBootAnimationForInputMode(DriverManager::getInstance().getInputMode(), loadedAnimation)) {
        animation = loadedAnimation.get();
    }
    if (animation != nullptr && !startAnimation()) {
        animation = nullptr;
    }
}

void SplashScreen::shutdown() {
    clearElements();
    animation = nullptr;
    loadedAnimation.reset();
}

bool SplashScreen::startAnimation() {
    memset(frameImage, 0, sizeof(frameImage));
    frameIndex = 0;
    if (!applyBootAnimationFrame(animation->frames[0], frameImage)) {
        return false;
    }
    frameEndMs = animation->frames[0].delayMs;
    return true;
}

// Steps the animation forward to the frame that should be on screen after
// `elapsed` ms. Frames are XOR deltas, so every frame is applied in order even
// when the display runs slower than the animation (e.g. P5General safe mode).
void SplashScreen::advanceAnimation(uint32_t elapsed) {
    // An always-on splash (duration 0) and the config-mode preview repeat the
    // animation; otherwise it plays once and holds its last frame.
    const bool loop = configMode || getDisplayOptions().splashDuration == 0;

    while (animation != nullptr && elapsed >= frameEndMs) {
        if (frameIndex + 1 < animation->frameCount) {
            frameIndex++;
            if (!applyBootAnimationFrame(animation->frames[frameIndex], frameImage)) {
                animation = nullptr; // malformed data: fall back to the static image
                return;
            }
            frameEndMs += animation->frames[frameIndex].delayMs;
        } else if (loop && animation->totalMs > 0) {
            uint32_t loopStart = frameEndMs;
            if (!startAnimation()) {
                animation = nullptr;
                return;
            }
            frameEndMs += loopStart;
        } else {
            return; // finished: keep showing the last frame
        }
    }
}

void SplashScreen::drawScreen() {
	if (getDisplayOptions().splashMode == static_cast<SplashMode>(SPLASH_MODE_NONE)) {
		getRenderer()->drawText(0, 4, " Splash NOT enabled.");
    } else if (animation != nullptr) {
        getRenderer()->drawSprite(frameImage, BOOT_ANIMATION_WIDTH, BOOT_ANIMATION_HEIGHT, 16, 0, 0, 1);
    } else {
            // Default, display static or custom image
            getRenderer()->drawSprite((uint8_t*) getDisplayOptions().splashImage.bytes, 128, 64, 16, 0, 0, 1);
	}
}

int8_t SplashScreen::update() {
    uint32_t elapsedDuration = getMillis() - splashStartTime;
    uint32_t splashDuration = getDisplayOptions().splashDuration;

    if (animation != nullptr) {
        advanceAnimation(elapsedDuration);
    }

    if (!configMode) {
        // A boot animation always plays to the end, even when the splash
        // duration setting is shorter than the animation.
        if (splashDuration != 0 && animation != nullptr && animation->totalMs > splashDuration) {
            splashDuration = animation->totalMs;
        }
        // still running
        if (splashDuration != 0 && (elapsedDuration >= splashDuration)) {
            return DisplayMode::BUTTONS;
        }
    } else {
        uint16_t buttonState = getGamepad()->state.buttons;
        if (prevButtonState && !buttonState) {
            if (prevButtonState == GAMEPAD_MASK_B2) {
                prevButtonState = 0;
                return DisplayMode::CONFIG_INSTRUCTION;
            }
        }
        prevButtonState = buttonState;
    }
    return -1; // -1 means no change in screen state
}
