#include "RoadSim.h"
#include <cassert>
#include <cstdio>
using namespace ND;

namespace {
struct Site {
 const char* name;
 float x,z;
 int profile;
};
constexpr Site sites[]={
 {"Downtown",2,-48,TrafficClock::Centre},
 {"Port",28752,-48,TrafficClock::Port},
 {"Coast",27502,12452,TrafficClock::Leisure},
 {"Rural",12502,12452,TrafficClock::Country}
};

int liveCars(const Game& g){
 int n=0;
 for(int i=0;i<g.activeCount();++i){
  const auto& car=g.cars[i];
  if(car.type!=0)continue;
  ++n;
  assert(drivable(car.x,car.z,g.regionX,g.regionZ));
 }
 return n;
}
int expected(int profile,int hour,int level){
 // The hourly profile is a percentage of the selected mode's maximum.
 int percent=TrafficClock::loads[profile][hour];
 return std::max(6,(percent*TrafficClock::caps[level]+50)/100);
}
}

int main(){
 std::setbuf(stdout,nullptr);
 int seeded[24][4]{},moving[24][4]{},slots[24][4]{};
 constexpr int hz=60,perHour=int(TrafficClock::daySecondsPerHour)*hz;
 for(int k=0;k<4;k++){
  const auto& p=sites[k];
  Game g;
  g.reset();
  for(int level=0;level<4;level++){
   g.setTraffic(level);
   for(int hour=0;hour<24;hour++){
    g.setTime(float(hour),false);
    g.teleport(p.x,p.z,0);
    assert(g.x==p.x&&g.z==p.z&&g.hour==hour&&!g.autoTime);
    int want=expected(p.profile,hour,level);
    assert(g.activeCount()==want&&g.targetCars()==want);
    assert(liveCars(g)==want);
    if(level==3)seeded[hour][k]=liveCars(g);
   }
  }
  // Hold the car still and let four independent days unfold. Real AI
  // keeps moving and slots can be between spawns when we take a sample.
  g.setTime(0,true);
  g.speed=0;g.parked=true;
  for(int h=0;h<24;h++){
   assert(std::abs(g.hour-h)<.001f);
   assert(g.targetCars()==seeded[h][k]);
   moving[h][k]=liveCars(g);slots[h][k]=g.activeCount();
   assert(std::abs(slots[h][k]-seeded[h][k])<=1);
   assert(moving[h][k]>0&&moving[h][k]<=slots[h][k]);
   for(int i=0;i<perHour;i++){
    int before=g.activeCount();
    g.step(1.f/hz,0,false,false,false);
    assert(g.x==p.x&&g.z==p.z&&g.parked);
    assert(std::abs(g.activeCount()-before)<=1);
    assert(!TrafficClock::green(g.signalHour(),false)||!TrafficClock::green(g.signalHour(),true));
   }
  }
  assert(std::abs(g.hour)<.001f&&g.targetCars()==seeded[0][k]);
 }
 assert(seeded[8][0]==96&&seeded[2][0]==29);
 assert(seeded[7][1]>seeded[8][1]&&seeded[14][2]>seeded[8][2]);
 std::puts("Rush traffic   Live AI / allocated slots   Automatic day cycle");
 std::puts("Local time   Daylight   Downtown      Port     Coast     Rural");
 for(int h=0;h<24;h++){
  std::printf("%02d:00          %3d%%",h,int(std::round(100*TrafficClock::daylight(float(h)))));
  for(int k=0;k<4;k++)std::printf("     %2d/%2d",moving[h][k],slots[h][k]);
  std::puts("");
 }
 std::puts("Actual nearby traffic can dip while vehicles recycle outside the view.");
 std::puts("Passed 384 fixed-hour checks across 4 modes and 4 automatic 24-hour runs.");
 std::puts("Each cycle took 3600 simulated seconds, including midnight rollover.");
}
