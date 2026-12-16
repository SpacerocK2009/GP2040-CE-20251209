#ifndef _NEO_PICO_H_
#define _NEO_PICO_H_

#include "ws2812.pio.h"
#include <vector>

// Maximum number of WS2812 pixels a single NeoPico chain can drive.
// The logical animation frame stays at 100 entries; a longer physical strip is
// produced by the physical LED remap in NeoPicoLEDAddon.
#ifndef NEOPICO_MAX_PIXELS
#define NEOPICO_MAX_PIXELS 256
#endif

typedef enum
{
  LED_FORMAT_GRB = 0,
  LED_FORMAT_RGB = 1,
  LED_FORMAT_GRBW = 2,
  LED_FORMAT_RGBW = 3,
} LEDFormat;

class NeoPico
{
public:
  NeoPico();
  void Setup(int ledPin, int inNumPixels, LEDFormat inFormat, PIO inPio, int inState);
  void Show();
  void Clear();
  void Off();
  LEDFormat GetFormat();
  // Copies up to `count` pixels (clamped to the configured pixel count);
  // pixels beyond `count` are turned off.
  void SetFrame(const uint32_t * newFrame, int count);
  int GetPixelCount() const { return numPixels; }
  // Changes how many pixels Show()/Off() drive (clamped to NEOPICO_MAX_PIXELS).
  void SetPixelCount(int count);
private:
  void PutPixel(uint32_t pixel_grb);
  LEDFormat format;
  PIO pio = pio1;
  int stateMachine = 0;
  int numPixels = 0;
  uint32_t frame[NEOPICO_MAX_PIXELS];
};

#endif
