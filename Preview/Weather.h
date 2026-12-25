#pragma once
#include <algorithm>
#include <cmath>

namespace ND {
struct Weather {
 static constexpr float period=720.f;
 // Negative coverage belongs exclusively to the indoor showroom.
 static float coverage(int setting,float seconds){
  if(setting==1)return .04f;
  if(setting==2)return .9f;
  if(setting==3)return 1.f;
  const float phase=seconds*3.14159265358979323846f/90.f;
  return std::clamp(.46f+.41f*std::sin(phase-.85f)+.11f*std::sin(2.5f*phase),0.f,1.f);
 }
};
}
