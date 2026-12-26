#pragma once
#include <cstddef>
#include <cstdint>

namespace ND {
// The wind and adjacent camera rays mostly cross the horizontal XZ plane.
// Keep X consecutive and Z in the next row of the same image slice. Swap
// whole rows in place before deriving any narrow textures. No resampling.
inline void horizontalCloudSlices(uint8_t* rgba,size_t side){
 for(size_t y=0;y<side;y++)for(size_t z=0;z<y;z++){
  auto* a=rgba+4*side*(z*side+y);
  auto* b=rgba+4*side*(y*side+z);
  for(size_t x=0;x<4*side;x++){
   uint8_t tmp=a[x];a[x]=b[x];b[x]=tmp;
  }
 }
}
inline void splitCloudChannels(const uint8_t* rgba,size_t count,uint8_t* erosion,uint8_t* light){
 for(size_t i=0;i<count;i++){
  erosion[i]=rgba[4*i+1];
  light[2*i]=rgba[4*i];
  light[2*i+1]=rgba[4*i+2];
 }
}
}
