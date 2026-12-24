#include "randomcolor.h"

RandomColor::RandomColor(Lights& InRGBLights, EButtonCaseEffectType InButtonCaseEffectType) : Animation(InRGBLights, InButtonCaseEffectType) 
{
}

RandomColor::RandomColor(Lights& InRGBLights, std::vector<int32_t> &InPressedPins) : Animation(InRGBLights, EButtonCaseEffectType::BUTTONCASELIGHTTYPE_BUTTON_ONLY) 
{
  isButtonAnimation = true;
  pressedPins = InPressedPins;

  savedPressedColor.clear();
  for(unsigned int lightIndex = 0; lightIndex < RGBLights->AllLights.size(); ++lightIndex)
  {
    savedPressedColor.emplace_back(0);
  }
}

void RandomColor::NewPressForPin(int lightIndex)
{
  //dont pick 0 as thats black
  savedPressedColor[lightIndex] = colors[(rand() % (colors.size()-1)) + 1];
}

void RandomColor::Animate(RGB (&frame)[FRAME_MAX]) 
{
  UpdateTime();
  UpdatePresses();

  for(unsigned int lightIndex = 0; lightIndex < RGBLights->AllLights.size(); ++lightIndex)
  {
    uint16_t firstLightIndex = RGBLights->AllLights[lightIndex].FirstLedIndex;
    uint16_t lastLightIndex = firstLightIndex + RGBLights->AllLights[lightIndex].LedsPerLight;

    for(uint16_t ledIndex = firstLightIndex; ledIndex < lastLightIndex; ++ledIndex)
    {
      //Non pressed simply sets the RGB color
      if (LightTypeIsForAnimation(RGBLights->AllLights[lightIndex].Type))
      {
        frame[ledIndex] = FadeColor(savedPressedColor[lightIndex],
                                        frame[ledIndex],
                                        fadeTimes[ledIndex]);    
      }
    }
  }

  // Count down the timer
  DecrementFadeCounters();
}