#include "GPPicture.h"

// 7 x 5 dots
static const uint16_t GLYPHS[][5] = {
    {0b0011000, 0b0010100, 0b0011000, 0b0010000, 0b0010000}, // PS
    {0b0011100, 0b0010000, 0b0011000, 0b0010000, 0b0010000}, // Fn
    {0b0001100, 0b0010000, 0b0001000, 0b0000100, 0b0011000}, // Share
    {0b1111111, 0b1000001, 0b1000001, 0b1000001, 0b1111111}, // touchpad
    {0b0111110, 0b0100010, 0b0100010, 0b0100010, 0b0111110}, // square
    {0b0001000, 0b0010100, 0b0010100, 0b0100010, 0b0111110}, // triangle
    {0b0100010, 0b0010100, 0b0001000, 0b0010100, 0b0100010}, // cross
    {0b0011100, 0b0100010, 0b0100010, 0b0100010, 0b0011100}, // circle
    {0b1100010, 0b1010110, 0b1100010, 0b1010010, 0b1010111}, // R1
    {0b1000010, 0b1000110, 0b1000010, 0b1000010, 0b1110111}, // L1
    {0b1100110, 0b1010001, 0b1100010, 0b1010100, 0b1010111}, // R2
    {0b1000110, 0b1000001, 0b1000010, 0b1000100, 0b1110111}, // L2
    {0b1000110, 0b1000001, 0b1000010, 0b1000001, 0b1110110}, // L3
    {0b1100110, 0b1010001, 0b1100010, 0b1010001, 0b1010110}, // R3
    {0b0000000, 0b0001000, 0b0011100, 0b0111110, 0b0000000}, // up
    {0b0000000, 0b0111110, 0b0011100, 0b0001000, 0b0000000}, // down
    {0b0000100, 0b0001100, 0b0011100, 0b0001100, 0b0000100}, // left
    {0b0010000, 0b0011000, 0b0011100, 0b0011000, 0b0010000}, // right
    {0b0000000, 0b0110110, 0b0101010, 0b0101010, 0b0000000}, // macro
    {0b0001000, 0b0011100, 0b0111110, 0b0010100, 0b0010100}, // home
    {0b0001000, 0b0011000, 0b0111100, 0b0011000, 0b0001000}, // back
    {0b0010000, 0b0011000, 0b0011100, 0b0011000, 0b0010000}, // start
};

void GPPicture::drawDisc(int x, int y, int diameter, bool color) {
    const int r = diameter / 2;
    const int limit = diameter * diameter + 1; // compared with (2r)^2, for a round shape at small sizes
    for (int dy = -r; dy <= r; dy++)
        for (int dx = -r; dx <= r; dx++)
            if (4 * (dx * dx + dy * dy) < limit && x + dx >= 0 && y + dy >= 0)
                getRenderer()->drawPixel(x + dx, y + dy, color);
}

void GPPicture::drawRing(int x, int y, int diameter) {
    drawDisc(x, y, diameter, 1);
    drawDisc(x, y, diameter - 2, 0);
}

void GPPicture::drawBits(int x, int y, const uint16_t* rows, int width, int height, bool color) {
    for (int row = 0; row < height; row++)
        for (int column = 0; column < width; column++)
            if ((rows[row] >> (width - 1 - column)) & 1)
                getRenderer()->drawPixel(x + column, y + row, color);
}

void GPPicture::drawGlyph(int x, int y, uint8_t glyph, bool color) {
    drawBits(x - 3, y - 2, GLYPHS[glyph], 7, 5, color);
}
