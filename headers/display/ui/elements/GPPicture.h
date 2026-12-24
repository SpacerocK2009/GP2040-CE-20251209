#ifndef _GPPICTURE_H_
#define _GPPICTURE_H_

#include "GPWidget.h"

// Drawing shared by the whole screen pictures made for one controller (GPBloodlord, GPHautepad)
class GPPicture : public GPWidget {
    protected:
        enum Glyph : uint8_t {
            GLYPH_P, GLYPH_F, GLYPH_S, GLYPH_PAD, GLYPH_SQUARE, GLYPH_TRIANGLE, GLYPH_CROSS, GLYPH_CIRCLE,
            GLYPH_R1, GLYPH_L1, GLYPH_R2, GLYPH_L2, GLYPH_L3, GLYPH_R3,
            GLYPH_UP, GLYPH_DOWN, GLYPH_LEFT, GLYPH_RIGHT, GLYPH_M, GLYPH_HOME, GLYPH_BACK, GLYPH_START
        };
        static const uint32_t RIPPLE_MS = 160;

        void drawDisc(int x, int y, int diameter, bool color);
        void drawRing(int x, int y, int diameter);
        void drawBits(int x, int y, const uint16_t* rows, int width, int height, bool color);
        void drawGlyph(int x, int y, uint8_t glyph, bool color); // x, y is the middle
};

#endif
