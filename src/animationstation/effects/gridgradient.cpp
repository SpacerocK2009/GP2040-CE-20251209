#include "gridgradient.h"
#include "gamepad.h"
#include "storagemanager.h"

#include <algorithm>
#include <cmath>

namespace {
struct GridCell
{
  GpioAction action;
  uint32_t mask;
  bool isLever;
  int8_t column; // of 4, -1 when the preset gives it no gradient
  int8_t wideX;  // of 7
};

const GridCell GRID_CELLS[] = {
  { GpioAction::BUTTON_PRESS_UP,    GAMEPAD_MASK_DU, true,  -1, 1 },
  { GpioAction::BUTTON_PRESS_DOWN,  GAMEPAD_MASK_DD, true,  -1, 1 },
  { GpioAction::BUTTON_PRESS_LEFT,  GAMEPAD_MASK_DL, true,  -1, 0 },
  { GpioAction::BUTTON_PRESS_RIGHT, GAMEPAD_MASK_DR, true,  -1, 2 },
  // Share (S1) and the touchpad (A2) have one light between them. Set to A2 it shows both, set to S1 only S1
  { GpioAction::BUTTON_PRESS_A2,    GAMEPAD_MASK_A2 | GAMEPAD_MASK_S1, false, 0, 3 },
  { GpioAction::BUTTON_PRESS_S1,    GAMEPAD_MASK_S1, false,  0, 3 },
  { GpioAction::BUTTON_PRESS_B1,    GAMEPAD_MASK_B1, false,  0, 3 },
  { GpioAction::BUTTON_PRESS_B3,    GAMEPAD_MASK_B3, false,  0, 3 },
  { GpioAction::BUTTON_PRESS_L3,    GAMEPAD_MASK_L3, false,  0, 3 },
  { GpioAction::BUTTON_PRESS_B2,    GAMEPAD_MASK_B2, false,  1, 4 },
  { GpioAction::BUTTON_PRESS_B4,    GAMEPAD_MASK_B4, false,  1, 4 },
  { GpioAction::BUTTON_PRESS_R3,    GAMEPAD_MASK_R3, false,  1, 4 },
  { GpioAction::BUTTON_PRESS_R1,    GAMEPAD_MASK_R1, false,  2, 5 },
  { GpioAction::BUTTON_PRESS_R2,    GAMEPAD_MASK_R2, false,  2, 5 },
  { GpioAction::BUTTON_PRESS_L1,    GAMEPAD_MASK_L1, false,  3, 6 },
  { GpioAction::BUTTON_PRESS_L2,    GAMEPAD_MASK_L2, false,  3, 6 },
};

// Time one colour cycle takes, by the profile's speed step
constexpr uint32_t COLUMN_DURATION_MS[CYCLE_STEPS] = { 3200, 2800, 2400, 2100, 1900, 1800, 1400, 1000, 750, 500 };

constexpr uint32_t CASE_SLOT_MASKS[GRID_GRADIENT_CASE_SLOT_FIRST] = { GAMEPAD_MASK_DU, GAMEPAD_MASK_DD, GAMEPAD_MASK_DL, GAMEPAD_MASK_DR };
}

GridGradient::GridGradient(Lights& InRGBLights, EButtonCaseEffectType InButtonCaseEffectType) : Animation(InRGBLights, InButtonCaseEffectType)
{
  const GpioMappings& pinMappings = Storage::getInstance().getGpioMappings();

  lightInfos.resize(RGBLights->AllLights.size());
  for(unsigned int lightIndex = 0; lightIndex < RGBLights->AllLights.size(); ++lightIndex)
  {
    const Light& light = RGBLights->AllLights[lightIndex];
    if(light.Type != LightType::LightType_ActionButton || light.InputKey < 0 ||
        light.InputSource != LightInputSource::LightInputSource_GPIO || light.InputIndex >= pinMappings.pins_count)
      continue;

    for(const GridCell& cell : GRID_CELLS)
    {
      if(cell.action != pinMappings.pins[light.InputIndex].action)
        continue;
      LightInfo& info = lightInfos[lightIndex];
      info.mask = cell.mask;
      info.isLever = cell.isLever;
      if(cell.column >= 0)
        info.columnPhase = (float)cell.column / 4.0f;
      info.widePhase = (float)cell.wideX / 6.0f;
      break;
    }
  }

  SetupCaseLights();
  CycleParameterChange();
}

void GridGradient::SetupCaseLights()
{
  const bool leverLinked = AnimationStation::getInstance().GetGridGradientOptions().caseLeverLinked;
  int32_t firstSlot = INT32_MAX;
  int32_t lastSlot = -1;
  int32_t ledCount = 0;

  for(unsigned int lightIndex = 0; lightIndex < RGBLights->AllLights.size(); ++lightIndex)
  {
    const Light& light = RGBLights->AllLights[lightIndex];
    if(light.Type != LightType::LightType_Case)
      continue;
    if(leverLinked && light.NonButtonIndex >= 0 && light.NonButtonIndex < GRID_GRADIENT_CASE_SLOT_FIRST)
    {
      lightInfos[lightIndex].mask = CASE_SLOT_MASKS[light.NonButtonIndex];
      continue;
    }
    firstSlot = std::min(firstSlot, light.NonButtonIndex);
    lastSlot = std::max(lastSlot, light.NonButtonIndex);
    lightInfos[lightIndex].casePosition = ledCount;
    ledCount += light.LedsPerLight;
  }

  casePerLed = firstSlot >= lastSlot;
  if(casePerLed)
  {
    caseLength = ledCount;
    return;
  }

  caseLength = lastSlot - firstSlot + 1;
  for(unsigned int lightIndex = 0; lightIndex < RGBLights->AllLights.size(); ++lightIndex)
  {
    if(lightInfos[lightIndex].casePosition >= 0)
      lightInfos[lightIndex].casePosition = RGBLights->AllLights[lightIndex].NonButtonIndex - firstSlot;
  }
}

RGB GridGradient::GradientColor(float phase, const GridGradientOptions& options) const
{
  const RGB colors[] = { RGB(options.colorA), RGB(options.colorB), RGB(options.colorC), RGB(options.colorD) };
  const float position = (phase - std::floor(phase)) * 4.0f;
  const int index = std::min((int)position, 3);
  const float blend = position - (float)index;
  const RGB& from = colors[index];
  const RGB& to = colors[(index + 1) % 4];

  return RGB((uint8_t)(from.r + (to.r - from.r) * blend),
             (uint8_t)(from.g + (to.g - from.g) * blend),
             (uint8_t)(from.b + (to.b - from.b) * blend));
}

bool GridGradient::IsPressed(uint32_t lightIndex, uint32_t buttonState) const
{
  if((lightInfos[lightIndex].mask & buttonState) != 0)
    return true;

  const Light& light = RGBLights->AllLights[lightIndex];
  return light.InputKey >= 0 && std::find(pressedPins.begin(), pressedPins.end(), light.InputKey) != pressedPins.end();
}

void GridGradient::Animate(RGB (&frame)[FRAME_MAX])
{
  UpdateTime();
  if(!hasStarted)
  {
    // The first difference is the time since boot
    hasStarted = true;
    updateTimeInMs = 0;
  }
  globalPhase = std::fmod(globalPhase + (float)updateTimeInMs / (float)columnDurationMs, 1.0f);

  const GridGradientOptions& options = AnimationStation::getInstance().GetGridGradientOptions();
  const AnimationOptions& animationOptions = Storage::getInstance().getAnimationOptions();
  const bool drawPresses =
    animationOptions.profiles[animationOptions.baseProfileIndex].basePressedEffect == AnimationPressedEffects::AnimationPressedEffects_PRESSEDEFFECT_STATIC_COLOR;

  // Raw and processed, so a press shows with SOCD cleaning or turbo, and macros show too
  uint32_t buttonState = 0;
  for(const Gamepad* gamepad : { Storage::getInstance().GetGamepad(), Storage::getInstance().GetProcessedGamepad() })
  {
    if(gamepad != nullptr)
      buttonState |= ((uint32_t)gamepad->state.dpad << 16) | gamepad->state.buttons;
  }

  for(unsigned int lightIndex = 0; lightIndex < RGBLights->AllLights.size(); ++lightIndex)
  {
    const Light& light = RGBLights->AllLights[lightIndex];
    if(!LightTypeIsForAnimation(light.Type))
      continue;

    const LightInfo& info = lightInfos[lightIndex];
    const bool isCase = light.Type == LightType::LightType_Case;
    const bool gradientCase = isCase && info.casePosition >= 0 && options.caseMode != GRID_GRADIENT_CASE_STATIC;
    const bool pressed = (isCase || drawPresses) && IsPressed(lightIndex, buttonState);
    const RGB pressedColor = isCase ? RGB(options.caseLeverPressColor) : GetPressedColorForLight(lightIndex);

    RGB baseColor = ColorBlack;
    if(isCase)
      baseColor = GetNonPressedColorForLight(lightIndex);
    else if(options.preset == GRID_GRADIENT_PRESET_WIDE)
    {
      if(info.widePhase >= 0)
        baseColor = GradientColor(globalPhase + info.widePhase, options);
    }
    else if(info.isLever)
      baseColor = GetNonPressedColorForLight(lightIndex);
    else if(info.columnPhase >= 0)
      baseColor = GradientColor(globalPhase + info.columnPhase, options);

    for(uint32_t offset = 0; offset < light.LedsPerLight; ++offset)
    {
      const uint32_t ledIndex = light.FirstLedIndex + offset;
      if(gradientCase)
      {
        int32_t position = info.casePosition + (casePerLed ? (int32_t)offset : 0);
        if(options.caseMode == GRID_GRADIENT_CASE_REVERSE)
          position = caseLength - 1 - position;
        baseColor = GradientColor(globalPhase + (float)position / (float)caseLength, options);
      }

      if(pressed)
        fadeTimes[ledIndex] = GetFadeTime();
      else
        fadeTimes[ledIndex] = (int32_t)std::max<int64_t>((int64_t)fadeTimes[ledIndex] - updateTimeInMs, 0);
      frame[ledIndex] = FadeColor(pressedColor, baseColor, fadeTimes[ledIndex]);
    }
  }
}

void GridGradient::CycleParameterChange()
{
  const AnimationOptions& options = Storage::getInstance().getAnimationOptions();
  const AnimationProfile& profile = options.profiles[options.baseProfileIndex];
  const int32_t cycleStep = ButtonCaseEffectType == EButtonCaseEffectType::BUTTONCASELIGHTTYPE_CASE_ONLY ? profile.baseCaseCycleTime : profile.baseCycleTime;

  columnDurationMs = COLUMN_DURATION_MS[std::clamp<int32_t>(cycleStep, 0, CYCLE_STEPS - 1)];
}
