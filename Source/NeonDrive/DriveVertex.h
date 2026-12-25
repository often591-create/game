#pragma once
#include <cstdint>
namespace ND {
struct V {float x,y,z;uint32_t rgb;float nx,ny,nz;uint32_t kind;};
static_assert(sizeof(V)==32);
}
