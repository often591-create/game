#pragma once
#include "Stream.h"
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace ND {
// Both paths consume this list in the stream's original order. A 9x9 grid
// needs only two signed four-bit coordinates per draw, no per-tile descriptors.
class DrawPlan {
public:
 static constexpr uint32_t capacity=81;
 struct Command {uint32_t vertexCount,instanceCount,firstVertex,firstInstance;};
 struct Camera {
  float x,z,sa,ca,tanFov;
  bool operator==(const Camera& b)const{
   return x==b.x&&z==b.z&&sa==b.sa&&ca==b.ca&&tanFov==b.tanFov;
  }
  static inline float reach=180.f; // Larger where houses overhang their tile.
  float margin()const{return reach*std::sqrt(1.f+tanFov*tanFov);}
 };
 struct Push {Camera camera;float margin;uint32_t first,count;};
 static_assert(sizeof(Push)==32&&offsetof(Push,first)==24);

 void reset(const Stream::Set& live){
  static_assert(Stream::width==250.f,"Change street.vert with the tile width");
  if(live.chunks.size()>capacity)throw std::runtime_error("City draw capacity");
  size=0;
  for(const auto& t:live.chunks){
   float x=live.dx(t),z=live.dz(t);
   int i=int(x/Stream::width),j=int(z/Stream::width);
   if(std::abs(i)>4||std::abs(j)>4)throw std::runtime_error("City draw coordinates");
   uint32_t packed=(uint32_t(i)&255u)|((uint32_t(j)&255u)<<8);
   source[size]={t.count,1,t.offset(),packed};
   tiles[size++]={x+125.f,z+125.f,false};
  }
  // A stream commit can change vertex slots without moving the camera.
  invalid=true;
  ++revision;
 }

 // Each flight owns one part of the same storage/indirect buffer. The
 // compute shader only changes instanceCount. Refresh data on stream commits,
 // including commits while the player is looking at the car in the garage.
 bool prepareGpu(unsigned slot,Camera c,void* mapped,Push& push){
  if(!size)return false;
  const auto first=slot*capacity;
  auto& prior=flights[slot];
  if(prior.revision!=revision){
   std::memcpy(static_cast<char*>(mapped)+first*sizeof(Command),source.data(),size*sizeof(Command));
  }else if(c==prior.camera)return false;
  prior={revision,c};
  push={c,c.margin(),first,size};
  return true;
 }
 uint32_t total()const{return size;}

 void prepare(Camera c){
#if defined(__clang__)
#pragma clang fp contract(off)
#endif
  if(!invalid&&c==last)return;
  bool changed=invalid;
  invalid=false;
  last=c;
  const float margin=c.margin();
  // city.comp repeats this rule and the unpacking of the tile numbers.
  const float behind=Camera::reach>300.f?-531.f:-231.f,far=Camera::reach>300.f?2400.f:1160.f;
  for(uint32_t i=0;i<size;i++){
   auto& t=tiles[i];
   float dx=t.x-c.x,dz=t.z-c.z;
   float ahead=dx*c.sa+dz*c.ca,side=dx*c.ca-dz*c.sa;
   const bool visible=!(ahead<behind||std::abs(side)>ahead*c.tanFov+margin+52||dx*dx+dz*dz>far*far);
   changed|=t.visible!=visible;
   t.visible=visible;
  }
  if(!changed)return;
  used=0;
  for(uint32_t i=0;i<size;i++)if(tiles[i].visible){indices[used]=i;commands[used++]=source[i];}
  ++version;
 }

 uint32_t tileIndex(uint32_t i)const{return indices[i];}
 const Command* data()const{return commands.data();}
 uint32_t count()const{return used;}
 uint64_t generation()const{return version;}
private:
 struct Tile {float x,z;bool visible;};
 struct Flight {uint64_t revision;Camera camera;};
 std::array<Tile,capacity> tiles{};
 std::array<uint32_t,capacity> indices{};
 std::array<Command,capacity> source{},commands{};
 std::array<Flight,2> flights{};
 uint32_t size=0,used=0;
 uint64_t version=0,revision=0;
 Camera last{};
 bool invalid=true;
};
}
