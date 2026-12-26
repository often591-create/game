#pragma once
#include <cstddef>
#include <cstdint>

namespace ND {
// Preserve UNORM8 samples and their XYZ order. The two additional textures
// use the same normalized coordinates, filtering and wrap as the RGBA source.
inline void splitCloudChannels(const uint8_t* rgba,size_t count,uint8_t* erosion,uint8_t* light){
 for(size_t i=0;i<count;i++){
  erosion[i]=rgba[4*i+1];
  light[2*i]=rgba[4*i];
  light[2*i+1]=rgba[4*i+2];
 }
}
}
