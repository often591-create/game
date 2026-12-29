#undef NDEBUG
#include "RoadSim.h"
#include <cassert>
#include <cstdio>
using namespace ND;
int main(){
 NearMiss n;
 assert(NearMiss::rate(2.3f)==NearMiss::Razor&&NearMiss::rate(3.f)==NearMiss::Close);
 assert(NearMiss::rate(4.f)==NearMiss::Pass&&NearMiss::rate(6.f)==NearMiss::None);
 // Too far, too slow or barely faster than the other car: nothing.
 n.pass(8,20,40,false);n.pass(3,20,10,false);n.pass(3,2,40,false);
 assert(n.passes==0&&n.chain==0&&n.pending==0);
 n.pass(4,20,120/3.6f,false);assert(n.gain==50&&n.multiplier()==1);
 n.pass(4,20,120/3.6f,false);assert(n.gain==100&&n.multiplier()==2&&n.pending==150);
 n.pass(4,60,120/3.6f,true);assert(n.gain>220&&n.gain<240);
 float total=n.pending;
 for(int i=0;i<590;i++)n.tick(1/120.f);
 assert(n.ends==0&&n.chain==3);
 for(int i=0;i<30;i++)n.tick(1/120.f);
 assert(n.ends==1&&n.settled==total&&n.pending==0&&n.chain==0&&n.multiplier()==1);
 for(int i=0;i<20;i++)n.pass(2.4f,30,60,false);
 assert(n.multiplier()==NearMiss::top);
 // A wall costs a third, a hard one half. The rest is still there to be banked.
 total=n.pending;n.crash(9);assert(n.ends==1&&n.grade==NearMiss::Bump&&n.gain<0&&n.pending>total*.69f&&n.pending<total*.71f&&n.multiplier()==4);
 total=n.pending;n.crash(25);assert(n.pending>total*.49f&&n.pending<total*.51f&&n.multiplier()==2);
 total=n.pending;n.smash(3);assert(n.pending==total);n.smash(20);assert(n.grade==NearMiss::Smash&&n.gain>0&&n.pending>total&&n.multiplier()==3);
 total=n.pending;for(int i=0;i<700;i++)n.tick(1/120.f);assert(n.ends==2&&n.settled==total&&n.pending==0);
 n.crash();assert(n.ends==2&&n.pending==0);

 // Lane keeping travels the power test route without leaving the road, and
 // passes traffic on the way. A full-throttle drive earns more.
 for(int level=0;level<4;level++)for(int fast=0;fast<2;fast++){
  Game g;g.reset();g.setTraffic(level);g.teleport(2,1500,0);g.setTime(8,false);
  g.parked=false;
  int hits=0;float best=0,last=g.nearMiss.ends;
  for(int i=0;i<120*300;i++){
   if(fast)g.step(1/120.f,g.laneKeeping(),true,false,false);else g.handsFree(1/120.f);
   assert(g.turn==0&&std::abs(g.offset)<8&&std::abs(g.x)<9);
   if(g.nearMiss.ends!=last){
    last=float(g.nearMiss.ends);
    if(g.nearMiss.settled<0)hits++;
    best=std::max(best,g.nearMiss.settled);
   }
  }
  std::printf("traffic %d %s: %.1f km, %d scoring passes, %d chains, %d lost, best %.0f\n",
   level,fast?"fast":"cruise",g.meters*.001f,g.nearMiss.passes,g.nearMiss.ends,hits,best);
  assert(g.meters>1500);
  if(level<2&&!fast)assert(g.meters>6000&&hits==0);
 }
 // No chain in combat.
 Game c;c.reset(false);
 for(int i=0;i<120*30;i++)c.autoDrive(1/120.f);
 assert(c.nearMiss.passes==0);
 std::puts("Near miss rules and hands-free route passed.");
}
