#include "SplashScreen.h"

#include <algorithm>
#include <cstring>

#include "pico/stdlib.h"
#include "drivermanager.h"

void SplashScreen::init() {
    getRenderer()->clearScreen();
    splashStartTime = getMillis();
    configMode = DriverManager::getInstance().isConfigMode();

    const DisplayOptions& options = getDisplayOptions();
    showingText = options.splashTextEnabled
        && (options.splashMode == static_cast<SplashMode>(SPLASH_MODE_NONE) || options.splashTextFirst);
    onSecondStage = false;

    // Uploaded from the web configurator first, then the built-in one
    animation = nullptr;
    if (options.splashMode != static_cast<SplashMode>(SPLASH_MODE_NONE) &&
        loadBootAnimationForInputMode(DriverManager::getInstance().getInputMode(), loadedAnimation)) {
        animation = loadedAnimation.get();
        if (!startAnimation()) {
            animation = nullptr;
        }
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
// when the display runs slower than the animation.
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
    if (showingText) {
        drawSplashText();
    } else if (getDisplayOptions().splashMode == static_cast<SplashMode>(SPLASH_MODE_NONE)) {
        getRenderer()->drawText(0, 4, " Splash NOT enabled.");
    } else if (animation != nullptr) {
        getRenderer()->drawSprite(frameImage, BOOT_ANIMATION_WIDTH, BOOT_ANIMATION_HEIGHT, 16, 0, 0, 1);
    } else {
        // Default, display static or custom image
        getRenderer()->drawSprite((uint8_t*) getDisplayOptions().splashImage.bytes, 128, 64, 16, 0, 0, 1);
    }
}

void SplashScreen::drawSplashText() {
    const DisplayOptions& options = getDisplayOptions();
    const char* lines[] = { options.splashTextLine1, options.splashTextLine2, options.splashTextLine3 };
    uint8_t lineCount = std::min(std::max(options.splashTextLineCount, (uint32_t)1), (uint32_t)3);

    uint16_t blockHeight = (lineCount * SPLASH_TEXT_LINE_HEIGHT) + ((lineCount - 1) * SPLASH_TEXT_LINE_GAP);
    uint16_t y = (SPLASH_SCREEN_HEIGHT - blockHeight) / 2;
    for (uint8_t i = 0; i < lineCount; i++) {
        size_t length = strlen(lines[i]);
        if (length > 0) {
            uint16_t textWidth = (length * SPLASH_TEXT_CHAR_WIDTH) - 1;
            uint16_t x = (textWidth < SPLASH_SCREEN_WIDTH) ? (SPLASH_SCREEN_WIDTH - textWidth) / 2 : 0;
            getRenderer()->drawTextAt(x, y, lines[i]);
        }
        y += SPLASH_TEXT_LINE_HEIGHT + SPLASH_TEXT_LINE_GAP;
    }
}

bool SplashScreen::hasSecondStage() {
    const DisplayOptions& options = getDisplayOptions();
    return options.splashTextEnabled && options.splashMode != static_cast<SplashMode>(SPLASH_MODE_NONE);
}

void SplashScreen::showSecondStage() {
    onSecondStage = true;
    showingText = !showingText;
    splashStartTime = getMillis();
    getRenderer()->clearScreen();
    if (!showingText && animation != nullptr && !startAnimation()) {
        animation = nullptr;
    }
}

int8_t SplashScreen::update() {
    const DisplayOptions& options = getDisplayOptions();
    uint32_t elapsedDuration = getMillis() - splashStartTime;
    if (!showingText && animation != nullptr) {
        advanceAnimation(elapsedDuration);
    }
    if (!configMode) {
        uint32_t duration = showingText ? options.splashTextDuration : options.splashDuration;
        // A boot animation always plays to the end, even when the setting is shorter
        if (!showingText && duration != 0 && animation != nullptr && animation->totalMs > duration) {
            duration = animation->totalMs;
        }
        // still running
        if (duration != 0 && (elapsedDuration >= duration)) {
            if (!onSecondStage && hasSecondStage()) {
                showSecondStage();
            } else {
                return DisplayMode::BUTTONS;
            }
        }
    } else {
        uint16_t buttonState = getGamepad()->state.buttons;
        if (prevButtonState && !buttonState) {
            if (prevButtonState == GAMEPAD_MASK_B2) {
                prevButtonState = 0;
                if (!onSecondStage && hasSecondStage()) {
                    showSecondStage();
                } else {
                    return DisplayMode::CONFIG_INSTRUCTION;
                }
            }
        }
        prevButtonState = buttonState;
    }
    return -1; // -1 means no change in screen state
}
