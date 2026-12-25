#pragma once
#include <cstdint>
#include <utility>

// Keep 64-bit region identifiers separate from local metre coordinates.
// Even at a very remote location the renderer only subtracts nearby cells.
namespace ND { namespace TileSpace {
constexpr int edge=200, span=2*edge;
constexpr float metres=100000.f;
inline int64_t step(int64_t value,int delta){
 // Define wrap for the representational limit without signed overflow.
 return int64_t(uint64_t(value)+uint64_t(delta));
}
inline void normalize(int& cell,int64_t& region){
 if(cell>=edge){cell-=span;region=step(region,1);}
 else if(cell< -edge){cell+=span;region=step(region,-1);}
}
// Local offset in tiles for any point in the active region or a neighbour.
// Deliberately saturate for distant teleports (no subtraction overflow).
inline int local(int cell,int64_t region,int64_t observer){
 if(region==observer)return cell;
 if(region==step(observer,1))return cell+span;
 if(region==step(observer,-1))return cell-span;
 return 4*span;
}
}}
