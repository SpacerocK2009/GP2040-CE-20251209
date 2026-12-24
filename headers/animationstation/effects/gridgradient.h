#ifndef _GRIDGRADIENT_H_
#define _GRIDGRADIENT_H_

#include <vector>
#include "../animation.h"
#include "../animationstation.h"

// Case light colour slots that follow the lever while GridGradientOptions.caseLeverLinked is on.
// The other slots carry the gradient, in slot order.
#define GRID_GRADIENT_CASE_SLOT_UP    0
#define GRID_GRADIENT_CASE_SLOT_DOWN  1
#define GRID_GRADIENT_CASE_SLOT_LEFT  2
#define GRID_GRADIENT_CASE_SLOT_RIGHT 3
#define GRID_GRADIENT_CASE_SLOT_FIRST 4

typedef enum
{
  GRID_GRADIENT_PRESET_COLUMNS = 0, // four button columns, the lever keeps its own colours
  GRID_GRADIENT_PRESET_WIDE    = 1, // one gradient over the lever and the buttons (7 columns)
} GridGradientPreset;

typedef enum
{
  GRID_GRADIENT_CASE_STATIC  = 0, // the case colours of the profile
  GRID_GRADIENT_CASE_FORWARD = 1,
  GRID_GRADIENT_CASE_REVERSE = 2,
} GridGradientCaseMode;

// Four colours flowing left to right over the buttons, and around the case.
// It also draws the presses of a profile whose pressed effect is a static colour, because it follows
// the logical buttons (macros, S1 and A2 as one button) and not only the pins.
class GridGradient : public Animation {
public:
  GridGradient(Lights& InRGBLights, EButtonCaseEffectType InButtonCaseEffectType);
  ~GridGradient() {};

  virtual void Animate(RGB (&frame)[FRAME_MAX]) override;
  virtual void CycleParameterChange() override;
  virtual bool HandlesStaticPresses() override { return ButtonCaseEffectType != EButtonCaseEffectType::BUTTONCASELIGHTTYPE_CASE_ONLY; }

protected:
  struct LightInfo
  {
    uint32_t mask = 0;       // logical button, or the lever direction a case light follows
    bool isLever = false;
    float columnPhase = -1;  // GRID_GRADIENT_PRESET_COLUMNS, below 0 when not in the grid
    float widePhase = -1;    // GRID_GRADIENT_PRESET_WIDE
    int32_t casePosition = -1; // place of the light's first LED in the case gradient, -1 when it has none
  };

  void SetupCaseLights();
  bool IsPressed(uint32_t lightIndex, uint32_t buttonState) const;
  RGB GradientColor(float phase, const GridGradientOptions& options) const;

  std::vector<LightInfo> lightInfos;
  int32_t caseLength = 0;    // steps in one turn of the case gradient
  bool casePerLed = false;   // every LED is a step, as the lights share one slot
  float globalPhase = 0.0f;
  bool hasStarted = false;
  uint32_t columnDurationMs = 2800;
};

#endif
