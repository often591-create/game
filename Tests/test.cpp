#include "RoadSim.h"
#include <cassert>
#include <cstdio>
using namespace ND;
static Game g;
static Batch buf;
constexpr float dt=1.f/120;
static void trace(const char* s){
 std::printf("%s: x %.2f z %.2f heading %.1f speed %.1f km/h odometer %.0f junction %.1f turn %d hp %.0f kills %d\n",s,g.x,g.z,g.angle*90/Quarter,g.speed*3.6f,g.meters,g.junction,g.turn,g.health,g.kills);
}
static void verify(){
 assert(drivable(g.x,g.z,g.regionX,g.regionZ)&&inWorld(g.x,g.z));
 assert(std::isfinite(g.angle)&&std::abs(g.vx)<=12.01f);
 assert(g.health>=0&&g.health<=100&&g.boost>=0&&g.boost<=100);
}
static void tick(int frames,float steering=0,bool gas=false,bool brake=false,bool firing=false){
 for(int i=0;i<frames&&!g.over;i++){
  if(g.cruise)g.inv=1; // Free drive collisions are covered by NearMissTests.
  g.step(dt,steering,gas,brake,firing);verify();
  if(i%120==0){
   g.dynamic(buf);assert(buf.size()>=40&&buf.size()*36+3<65536);
   for(auto b:buf)assert(std::isfinite(b.x+b.y+b.z+b.rot+b.slope));
  }
 }
}
int main(){
 std::setbuf(stdout,nullptr);
 g.reset();tick(120);trace("Cruise");assert(g.cruise&&std::abs(g.speed*3.6f-110)<.01f);
 tick(120*42,0,true);trace("Motorway");
 assert(g.meters>5200&&g.speed*3.6f>=500&&g.z>5100&&g.health==100&&!g.over);
 tick(120*360,0,true);trace("North seam");assert(g.speed>100&&g.regionZ==1&&g.z< -40000);
 g.reset();tick(120,0,false,true);trace("Park");assert(g.parked&&g.speed==0);
 tick(110,0,false,true);assert(g.speed<0);tick(120);assert(g.speed==0);
 tick(120,0,true);assert(g.speed>0);
 for(int s:{-1,1}){
  g.reset();tick(65,float(s));trace("Signal");assert(g.turn==s);
  tick(120*4);trace("Turn");assert(g.x*s>25&&std::abs(g.z)<9&&std::abs(g.angle-s*Quarter)<.01f);
  g.reset();tick(120,float(s),true);tick(120*3);assert(std::abs(g.x)<8.1f&&g.z>60);
 }
 g.teleport(250,4900,0);tick(120*8);trace("T junction");assert(g.x>300&&g.speed>20);
 for(int s:{-1,1}){
  g.teleport(-30000,s==1?250.f:1000.f,Quarter);
  tick(120*170);trace("Mountain pass");
  assert(std::abs(g.x+30000)<9&&g.speed>20&&g.meters>4800);
 }
 g.teleport(-30000,250,Quarter);tick(120*83,0,true);trace("Fast pass");
 assert(g.speed>20&&g.meters>4000);
 g.teleport(43752,-43748,Quarter);
 assert(g.onRing&&g.x==43752.25f&&g.z==-43750&&g.angle==0);
 int corners=0;
 for(int i=0;i<120*2700&&g.meters<350100;i++){
  bool inTurn=g.radius>0;
  g.inv=1;g.step(dt,g.junction<390?.7f:0.f,true,false,false);
  verify();assert(g.onRing&&g.speed>0&&g.turn<=0);
  if(inTurn&&g.radius==0){trace("Ring corner");corners++;}
 }
 trace("350 km lap");
 assert(corners==4&&g.meters>=350100&&std::abs(g.x-43750)<9&&std::abs(g.z+43750)<250&&g.angle==0);
 for(int i=0;i<120*60&&(g.junction>50||g.speed>35);i++)g.step(dt,0,false,false,false);
 tick(120,1);assert(!g.onRing);
 g.teleport(43752,-43748,Quarter);assert(g.onRing);
 g.teleport(-30000,250,Quarter);assert(!g.onRing);
 for(int j=0;j<4;j++)for(int s:{-1,0,1})for(int k:{-1,1}){
  float a=j*Quarter;
  g.teleport(49800*std::sin(a)+k*49997*std::cos(a),49800*std::cos(a)-k*49997*std::sin(a),a);
  tick(120*12,float(s),true);assert(g.speed>60);
 }
 g.teleport(247.5f,5012.6f,0);tick(120*5);assert(g.speed>20);
 Rng rng{15};for(int i=0;i<2000;i++){
  float x=rng.next()*104000-52000,z=rng.next()*104000-52000;
  g.teleport(x,z,Quarter*int(4*rng.next()));verify();tick(16);
 }
 // Driving at the same local coordinates can now mean a city street in
 // one region and empty countryside in another. Exercise both directions
 // on the main road, then let the assistant turn at a local T junction.
 g.reset();g.setTraffic(0);
 int cityChecks=0,distinctStreets=0,turnChecks=0;
 for(int index=1;index<=6;index++){
  const int64_t rx=(index==6?int64_t(1)<<35:0)+index,rz=-11*index;
  const WorldDetail::Plan plan(rx,rz);
  for(int i=0;i<plan.cityCount;i++){
   const auto& city=plan.cities[i];
   for(int side:{-1,1}){
    const float edge=city.z+side*city.r;
    g.teleport(city.x+2,edge-90,0,rx,rz);
    tick(120*7);
    assert(g.z>edge+100&&g.regionX==rx&&g.regionZ==rz);
    if(side<0)assert(WorldDetail::district(g.x,g.z,rx,rz)>=0);
   }
   cityChecks++;
   float X=city.x+250,Z=city.z+city.r;
   if(!drivable(X,Z-110,0,0))distinctStreets++;
   if(!drivable(X,Z+35,rx,rz)){
    g.teleport(X,Z-110,0,rx,rz);
    assert(std::abs(g.x-X)<.1f&&g.junction>109&&g.junction<111);
    tick(120*8);
    assert(g.x>X+45&&std::abs(g.z-Z)<9&&g.speed>20);
    turnChecks++;
   }
  }
  assert(plan.hasPass(plan.passX,plan.passZ));
  g.teleport(float(plan.passX),plan.passZ+250.f,Quarter,rx,rz);
  int bends=0;
  for(int i=0;i<120*170;i++){
   g.step(dt,0,false,false,false);verify();
   if(bends<3&&std::abs(g.z-(plan.passZ+500.f+250.f*bends))<8.f&&
      (bends==1?g.angle>1.45f:g.angle< -1.45f))bends++;
  }
  assert(bends==3&&g.speed>20&&std::abs(g.x-plan.passX)<9.f);
 }
 std::printf("Regional routes: %d cities, %d distinct local streets, %d T junctions and 18 hairpins\n",
             cityChecks,distinctStreets,turnChecks);
 assert(distinctStreets>0&&turnChecks>0);
 g.setTraffic(1);
 g.reset(false);tick(120*100,0,false,false,false);trace("Undefended");
 assert(g.over&&!g.won);
 g.reset(false);for(int i=0;i<120*60;i++){g.autoDrive(dt);verify();assert(!g.over&&!g.won);}
 trace("Benchmark");assert(g.meters>8000&&g.z>7900&&g.head>2000);
 g.reset(false);tick(120*80,0,true,false,true);trace("Fire and boost");assert(g.won);
 g.reset(false);tick(120*150,0,false,false,true);trace("Fire only");assert(g.won);
 std::puts("All simulation checks passed.");
}
