// g++ -std=c++17 -O2 -ISource/NeonDrive Tests/HeadlightTests.cpp -o HeadlightTests
#include "Headlights.h"
#include "DrivePose.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <type_traits>

using namespace ND;
static_assert(std::is_trivially_copyable<Headlights>::value&&sizeof(Headlights)<=16);

namespace {
void weather(){
 Game g;Headlights h;
 h.tick(g,2,TrafficClock::daylight(13),0,0);assert(!h.raised&&!h.high);
 h.tick(g,2,TrafficClock::daylight(22),0,0);assert(h.raised&&h.high==1);
 h.tick(g,1,.32f,0,0);assert(h.raised);
 h.tick(g,.08f,.42f,0,0);assert(!h.raised&&h.high>.49f&&h.high<.51f);
 h.tick(g,1,.30f,0,0);assert(!h.raised&&!h.high);
 h.tick(g,1,.18f,0,0);assert(h.raised&&h.high==1);
 h.tick(g,1,0,.52f,0);assert(h.raised);
 h.tick(g,.16f,0,.7f,0);assert(!h.raised&&!h.high);
 h.tick(g,1,0,.52f,0);assert(!h.raised);
 h.tick(g,.58f,0,.31f,0);assert(!h.raised);
 h.tick(g,.10f,0,.31f,0);assert(h.raised&&h.high>0&&h.high<.3f);
 h.tick(g,.30f,0,.31f,0);assert(h.high==1);
 h.tick(g,std::numeric_limits<float>::quiet_NaN(),1,1,1);
 assert(h.raised&&h.high==1);
}
void traffic(float yaw){
 Game g;Headlights h;
 g.x=28750;g.z=-43620;g.angle=yaw;
 g.slots=Game::Count;
 auto& car=g.cars[g.slots-1];
 auto place=[&](float forward,float across,float speed){
  car.type=0;
  car.x=g.x+forward*std::sin(yaw)+across*std::cos(yaw);
  car.z=g.z+forward*std::cos(yaw)-across*std::sin(yaw);
  car.speed=speed;car.dir=yaw;
 };
 auto check=[&](bool raised){
  h.tick(g,1.f,0,0,0);
  assert(h.raised==raised&&h.high==(raised?1.f:0.f));
 };
 place(-10,2,-20);check(true);   // behind
 place(41,28,-20);check(true);   // neighbouring street
 place(25,1,-20);car.type=1;check(true);
 car.type=2;check(true);
 place(115,0,19);check(true);
 place(91,1,0);check(false);    // stopped lead car
 place(100,1,19);check(false);  // within release margin
 place(113,1,19);check(true);
 place(145,-7,-.01f);check(false);
 place(159,-7,-24);check(false);
 place(180,-7,-24);check(true);
 place(141,-4,30);car.dir+=RoadPi;check(false);
 h.tick(g,1,1,1,2);assert(h.raised&&h.high==1); // manual overrides
 h.tick(g,1,0,0,0);assert(!h.raised&&!h.high);
 g.slots=0;h.tick(g,1,0,0,1);assert(!h.raised&&!h.high);
 check(true);
}
void timing(int hz){
 Game g;Headlights h;
 float dt=1.f/hz;
 for(int i=0;i<hz;i++){
  float old=h.high;
  h.tick(g,dt,0,0,0);
  assert(h.raised&&h.high>=old&&h.high-old<.16f);
 }
 assert(h.high==1);
 g.slots=1;
 g.cars[0].type=0;g.cars[0].z=g.z+24;
 for(int i=0;i<hz/3;i++){
  float old=h.high;
  h.tick(g,dt,0,0,0);
  assert(!h.raised&&h.high<=old&&old-h.high<.32f);
 }
 assert(!h.high);
 // Brief gaps within a line of oncoming cars must not cause flashing.
 for(int i=0;i<3*hz;i++){
  g.slots=i%(hz/2)==0;
  h.tick(g,dt,0,0,0);assert(!h.raised&&!h.high);
 }
 g.slots=0;
 for(int i=0;i<hz;i++)h.tick(g,dt,0,0,0);
 assert(h.raised&&h.high==1);
}
}
int main(){
 weather();
 for(float yaw:{0.f,Quarter,-Quarter,RoadPi,.67f,-2.64f})traffic(yaw);
 for(int hz:{30,60,90,120})timing(hz);
 Game g;Headlights h;
 g.teleport(2,330,0,1,1);
 g.slots=1;g.cars[0].type=0;g.cars[0].x=-3;g.cars[0].z=380;g.cars[0].speed=-20;
 h.tick(scenePose(g),1,0,0,0);assert(!h.raised);
 g.slots=0;h.tick(scenePose(g),1,0,0,0);assert(h.raised);
 std::puts("Headlight modes, weather, traffic, bends and hysteresis passed at 30/60/90/120 Hz.");
}
