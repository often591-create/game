#pragma once
#include <cmath>
#include <cstdint>
#include <vector>
#include <algorithm>

namespace ND {
inline float sat(float x,float a=0.f,float b=1.f){return x<a?a:(x>b?b:x);}
struct Rng {
 uint32_t s;
 float next(){s=s*1664525u+1013904223u;return float(s>>8)/16777216.f;}
};
struct Box {
 float x,y,z,w,h,d,rot;
 uint32_t rgb,kind;
 float slope=0;
 uint32_t rigidParts=0; // First part of a contiguous rigid group, including itself.
};
using Batch=std::vector<Box>;
inline void box(Batch& b,float x,float y,float z,float w,float h,float d,uint32_t c,uint32_t m=0,float a=0,float tilt=0){
 b.push_back({x,y,z,w,h,d,a,c,m,tilt});
}
constexpr uint32_t ice=0x59f8ff, rose=0xff3665, sun=0xffb24c;
}
