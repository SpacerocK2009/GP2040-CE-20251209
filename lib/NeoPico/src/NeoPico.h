#ifndef _NEO_PICO_H_
#define _NEO_PICO_H_

#include "ws2812.pio.h"
#include <vector>

typedef enum
{
  LED_FORMAT_GRB = 0,
  LED_FORMAT_RGB = 1,
  LED_FORMAT_GRBW = 2,
  LED_FORMAT_RGBW = 3,
} LEDFormat;

// Addressable LEDs on the chain. A light stores its first LED in 8 bits, so 256 is the most
#define FRAME_MAX 256
// Light definitions the config saves (LEDOptions.lightClusterData max_count)
#define LIGHTS_MAX 100

class NeoPico
{
public:
  NeoPico();
  void Setup(int inLedPin, int inNumPixels, LEDFormat inFormat, PIO inPio, int inState);
  void Show();
  void Clear();
  void Off();
  LEDFormat GetFormat();
  void SetFrame(uint32_t * newFrame);
  void ChangeFormat(LEDFormat inFormat);
  void ChangeNumPixels(int inNumPixels) { numPixels = (inNumPixels <= FRAME_MAX) ? inNumPixels : FRAME_MAX;}
  int GetNumPixels() const { return numPixels; }
private:
  void PutPixel(uint32_t pixel_grb);
  LEDFormat format;
  PIO pio = pio1;
  int stateMachine = 0;
  int ledPin = -1;
  uint programOffset = 0;
  int numPixels = 0;
  uint32_t frame[FRAME_MAX];
};

#endif
