#pragma once
// The landmarks of the whole country, each where it really stands. One list for
// the hand-made cities and for the world made from tiles: who loads a piece of
// land asks here what stands in it. The shapes are in Preview/Landmarks.h.
#include <cstddef>
#include <cstdint>
namespace ND { namespace Sights {
// True metres; halfW across, halfD deep; turn: degrees clockwise from north that its
// front looks to; clear: how far around it ordinary houses give way.
struct Sight {double lon,lat;int16_t kind;float halfW,halfD,height,turn,clear;const char* name;};
inline constexpr Sight List[]={
#include "SightsChina.inc"
#include "SightsAsia.inc"
 {0,0,0,0,0,0,0,0,""}}; // The end: never placed.
inline constexpr size_t Count=sizeof(List)/sizeof(List[0])-1;
}}
