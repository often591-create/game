#undef NDEBUG
#include "../Source/NeonDrive/RoadSim.h"
#include <cassert>
#include <cstdio>
using namespace ND;
static Game start(int car,bool manual){
 Game g;g.model=car;g.reset();g.setTraffic(0);g.teleport(2,1500,0);
 g.speed=0;g.parked=true;g.gearbox.manual=manual;g.gearbox.tick(car,0,0,false);return g;
}
static void step(Game& g,bool gas,bool brake=false){
 g.inv=1;g.step(1/120.f,0,gas,brake,false);g.gearbox.tick(g.model,1/120.f,g.speed,gas);
}
int main(){
 std::setvbuf(stdout,nullptr,_IONBF,0);
 for(int car=0;car<16;car++){
  // Automatic: climbs through the gears, never hunts, never changes the pace.
  Game a=start(car,false),plain=start(car,false);
  int last=1;float hundred=0;
  for(int i=0;i<120*60;i++){
   step(a,true);
   plain.inv=1;plain.step(1/120.f,0,true,false,false);
   assert(a.speed==plain.speed);
   assert(a.gearbox.gear>=last||car<12);last=a.gearbox.gear;
   assert(a.gearbox.rev>=0&&a.gearbox.rev<=1.05f&&a.gearbox.gear>=1&&a.gearbox.gear<=a.gearbox.count());
   if(!hundred&&a.speed>=100/3.6f)hundred=(i+1)/120.f;
  }
  const int gears=a.gearbox.ups;assert(gears>=3&&gears<=a.gearbox.count());
  // Manual: first gear stops at its red line until the driver shifts.
  Game m=start(car,true);
  for(int i=0;i<120*25;i++)step(m,true);
  const float first=m.gearbox.limit(1);
  assert(m.gearbox.gear==1&&m.gearbox.limiter&&std::abs(m.speed-first)<.05f);
  assert(!m.gearbox.request(-1,m.speed)&&m.gearbox.refused==1);
  // Shift at the red line all the way up.
  m=start(car,true);float hand=0;
  for(int i=0;i<120*60;i++){
   if(m.speed>m.gearbox.limit(m.gearbox.gear)*.97f&&m.gearbox.gear<m.gearbox.count()&&m.gearbox.since>.3f)assert(m.gearbox.request(1,m.speed));
   step(m,true);
   if(!hand&&m.speed>=100/3.6f)hand=(i+1)/120.f;
  }
  assert(m.speed>a.speed*.97f);assert(hand>=hundred&&hand<hundred+1.2f);
  // A downshift that would over-rev is refused, a sane one slows the car.
  const int high=m.gearbox.gear;
  while(m.speed>m.gearbox.limit(2)*.9f)step(m,false,true);
  assert(m.gearbox.gear==high);
  while(m.gearbox.gear>2){for(int i=0;i<40;i++)m.gearbox.tick(car,1/120.f,m.speed,false);assert(m.gearbox.request(-1,m.speed));}
  for(int i=0;i<40;i++)m.gearbox.tick(car,1/120.f,m.speed,false);
  assert(!m.gearbox.request(-1,m.speed)&&m.gearbox.gear==2);
  while(m.speed>0)step(m,false,true);
  step(m,false,true);assert(m.gearbox.gear==1);
  std::printf("car %2d  auto %d shifts, 0-100 %.2f s, by hand %.2f s, first gear to %.0f km/h, top %.0f km/h\n",car,gears,hundred,hand,first*3.6f,m.gearbox.limit(m.gearbox.count())*3.6f);
 }
 std::puts("Gearbox passed.");
}
