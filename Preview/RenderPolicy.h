#pragma once
#include <cmath>
#include <cstdint>
namespace ND {
// Frame reporting has no access to rendering settings.
struct FrameTiming {
 float fps=0,slow=0;
 double seconds=0;
 uint32_t frames=0,late=0;
 void reset(){*this={};}
 void sample(float elapsed){
  if(!std::isfinite(elapsed)||elapsed<=0)return;
  seconds+=elapsed;
  ++frames;
  late+=elapsed>.0172f;
  if(seconds+1.e-6<1.)return;
  fps=float(frames/seconds);slow=late*100.f/frames;
  seconds=0;frames=late=0;
 }
};
// Drive both render paths on the same 120 Hz timeline. Uneven presentation
// intervals must not change the order or number of RNG and traffic updates.
struct CombatClock {
 int ticks=0;
 template<class Game> void advance(Game& game,float duration){
  if(!(duration>0.f))return;
  const int target=duration>=60.f?7200:int(duration*120.f);
  while(ticks<target){
   game.autoDrive(1.f/120.f);
   if(game.over)game.reset(false);
   ++ticks;
  }
 }
};
// Nonindexed opaque triangles with a fixed layout can be refit when the
// primitive count matches. Rebuild periodically to avoid stale spatial splits.
struct Refit {
 uint32_t count=0,age=0;
 bool use(uint32_t next,bool discontinuity=false){
  const bool update=next&&next==count&&age<31&&!discontinuity;
  count=next;age=update?age+1:0;
  return update;
 }
};
struct SkyHistory {
 float x=0,z=0,yaw=0,focal=0,shift=0,cloud=0,hour=0;
 bool valid=false;
 bool accepts(const SkyHistory& prev,bool cut,float elapsed)const{
  return valid&&prev.valid&&!cut&&elapsed>0&&elapsed<.12f&&
   std::abs(hour-prev.hour)<.01f&&std::abs(cloud-prev.cloud)<.02f&&
   std::abs(shift-prev.shift)<.03f&&std::abs(focal-prev.focal)<.09f&&
   std::abs(yaw-prev.yaw)<.14f&&std::abs(x-prev.x)<16&&std::abs(z-prev.z)<16;
 }
};
}
