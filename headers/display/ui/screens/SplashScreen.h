#ifndef _SPLASHSCREEN_H_
#define _SPLASHSCREEN_H_

#include "GPGFX_UI_widgets.h"
#include "BootAnimation.h"
#include "BootAnimationStore.h"

class SplashScreen : public GPScreen {
    public:
        SplashScreen() {}
        SplashScreen(GPGFX* renderer) { setRenderer(renderer); }
        virtual ~SplashScreen(){}
        virtual int8_t update();
        virtual void init();
        virtual void shutdown();
    protected:
        virtual void drawScreen();
        bool startAnimation();
        void advanceAnimation(uint32_t elapsed);
        uint16_t prevButtonState = 0;
        uint32_t splashStartTime = 0;
        bool configMode;

        // Boot animation for the current input mode (nullptr = static image)
        const BootAnimation* animation = nullptr;
        LoadedBootAnimation loadedAnimation;
        uint16_t frameIndex = 0;
        uint32_t frameEndMs = 0;   // elapsed ms at which the current frame ends
        uint8_t frameImage[BOOT_ANIMATION_FRAME_BYTES];
};

#endif
