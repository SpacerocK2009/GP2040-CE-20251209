#ifndef _GPHAUTEPAD_H_
#define _GPHAUTEPAD_H_

#include "GPPicture.h"

// Whole button screen of the HautePad X with both analog modules: its real button positions with the
// left plate turned as it is mounted, two sticks that follow the real ones, and its name, which
// lights up by the number of buttons held.
// The picture only changes after an input, so an idle screen is not sent again.
class GPHautepad : public GPPicture {
    public:
        static const uint8_t BUTTON_COUNT = 18;
        void draw();
    private:
        struct ButtonSpot;
        static const ButtonSpot BUTTONS[BUTTON_COUNT];

        void drawStick(int x, int y, uint16_t rawX, uint16_t rawY, bool clicked);
        void drawName(uint8_t held, uint32_t now);

        uint32_t pressedAt[BUTTON_COUNT] = {};
        uint32_t wasPressed = 0;
        uint32_t rippling = 0;
        uint8_t nameLevel = 0;
        uint32_t nameStepAt = 0;
};

#endif
