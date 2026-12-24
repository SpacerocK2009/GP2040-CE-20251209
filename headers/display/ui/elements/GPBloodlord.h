#ifndef _GPBLOODLORD_H_
#define _GPBLOODLORD_H_

#include "GPPicture.h"

// Whole button screen of the BLOODLORD stick: its real button positions, a lever ring in
// four parts and its name (鬼紅闘匣), which lights up by the number of buttons held.
// The picture only changes after an input, so an idle screen is not sent again.
class GPBloodlord : public GPPicture {
    public:
        static const uint8_t BUTTON_COUNT = 14;
        void draw();
    private:
        struct ButtonSpot;
        static const ButtonSpot BUTTONS[BUTTON_COUNT];
        void drawPlate(int left, int top, int right, int bottom, bool color);
        void drawStart(bool pressed, uint32_t now);
        void drawLever(uint8_t dpad, uint32_t elapsed);
        void drawName(uint8_t held, uint32_t now);

        uint32_t lastDraw = 0;
        uint32_t pressedAt[BUTTON_COUNT] = {};
        uint16_t wasPressed = 0;
        uint16_t rippling = 0;
        uint32_t startPressedAt = 0;
        bool startWasPressed = false;
        bool startRippling = false;
        float ballX = 0; // offset from the middle of the ring
        float ballY = 0;
        uint8_t nameLevel = 0;
        uint32_t nameStepAt = 0;
};

#endif
