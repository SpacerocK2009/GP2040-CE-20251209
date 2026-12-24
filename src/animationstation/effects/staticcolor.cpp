#include "staticcolor.h"
#include "storagemanager.h"

StaticColor::StaticColor(Lights& InRGBLights, EButtonCaseEffectType InButtonCaseEffectType) : Animation(InRGBLights, InButtonCaseEffectType) 
{
}

StaticColor::StaticColor(Lights& InRGBLights, std::vector<int32_t> &InPressedPins) : Animation(InRGBLights, EButtonCaseEffectType::BUTTONCASELIGHTTYPE_BUTTON_ONLY) 
{
  isButtonAnimation = true;
  pressedPins = InPressedPins;
}

void StaticColor::Animate(RGB (&frame)[FRAME_MAX]) 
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
      if(LightTypeIsForAnimation(RGBLights->AllLights[lightIndex].Type))
      {
        if(!isButtonAnimation)
        {
          frame[ledIndex] = AdjustColor(ledIndex, GetNonPressedColorForLight(lightIndex), RGBLights->AllLights[lightIndex].Type);
        }
        else if (isButtonAnimation)
        {
          frame[ledIndex] = FadeColor(AdjustColor(ledIndex, GetPressedColorForLight(lightIndex), RGBLights->AllLights[lightIndex].Type),
                                          frame[ledIndex],
                                          fadeTimes[ledIndex]);    
        }
      }
    }
  }

  // Count down the timer
  DecrementFadeCounters();
}
