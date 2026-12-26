#pragma once
#include <cmath>
#include <cstdint>

namespace ND::BeamLayers {
// The same four optical depths are evaluated along every shaft. With the sun
// above the grazing clamp, projection cancels p.y and leaves a constant Y.
// Filter just that axis once. X/Z, wind and sunlight are still per sample.
// R/B mixing is linear, so it commutes with both interpolation stages.
constexpr int side=128, count=4, texels=count*side*side;
constexpr float levels[count]={.16f,.31f,.49f,.69f};
inline float value(const uint8_t* data,int x,int y,int z){
 const auto* p=data+4*((z*side+y)*side+x);
 return (.76f*p[0]+.24f*p[2])/255.f;
}
inline void build(const uint8_t* volume,uint16_t* dest){
 for(float h:levels){
  float row=(1.04f*.1f+h*(1.79f*.1f))*side-.5f;
  int y=int(row);
  float f=row-y;
  for(int z=0;z<side;++z)for(int x=0;x<side;++x){
   float a=value(volume,x,y,z),b=value(volume,x,y+1,z);
   *dest++=uint16_t(std::lround((a+(b-a)*f)*65535.f));
  }
 }
}
}
