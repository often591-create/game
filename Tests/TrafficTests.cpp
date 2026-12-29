#include "RoadSim.h"
#include <cassert>
#include <cstdio>
using namespace ND;

static int trafficCount(const Game& g){
 int active=0;
 for(const auto& car:g.cars)active+=car.type==0;
 return active;
}

int main(){
 constexpr float dt=1.f/120;
 Game g;
 g.reset();
 for(int level=0;level<3;level++){
  g.setTraffic(level);
  assert(g.x==2&&g.z==-48&&g.clock==0);
  assert(trafficCount(g)==12+10*level);
 }
 for(int level=0;level<3;level++){
  g.setTraffic(level);g.reset();
  assert(g.trafficLevel==level);
  int side=0,opposing=0;
  for(auto& e:g.cars)if(!e.type){side+=e.crossing;opposing+=e.speed<0;}
  assert(side>=2&&opposing>0&&g.cars[2].z<g.z);
  bool overtaken=false,turned=false,changed=false;
  float closest=100;
  for(int t=0;t<120*20;t++){
   g.step(dt,0,false,false,false);
   const auto& faster=g.cars[2];
   overtaken|=faster.z>g.z&&faster.z<g.z+3&&faster.speed>g.speed;
   const auto& cross=g.cars[4];
   turned|=!cross.crossing&&cross.speed<0&&std::abs(cross.x+2.f)<.3f;
   for(int i=0;i<g.activeCount();i++){
    auto& e=g.cars[i];if(e.type)continue;
    changed|=std::abs(e.target-e.lane)>.1f;
    for(int j=0;j<i;j++){
     auto& o=g.cars[j];if(o.type)continue;
     closest=std::min(std::hypot(e.x-o.x,e.z-o.z),closest);
    }
   }
  }
  std::printf("Density %d, %d crossing, %d oncoming, %d passes, min centre gap %.2f m\n",level,side,opposing,g.passCount,closest);
  assert(changed&&overtaken&&turned&&closest>2.4f&&g.passCount>0);
 }
 // Clock changes are immediate in the menu. A locked sun still leaves
 // signals running so a red light cannot trap the driver indefinitely.
 g.reset();g.setTraffic(3);g.setTime(2.f,false);
 assert(g.activeCount()==29&&trafficCount(g)==29);
 g.setTime(8.f,false);
 assert(g.activeCount()==96&&trafficCount(g)==96&&g.queuedCount()>=16);
 assert(!TrafficClock::green(g.signalHour(),false)&&g.cars[0].braking);
 float heldX=g.cars[16].x;
 float minHeadway=100.f;
 for(int i=0;i<120*16;i++){
  // The car only keeps its distance by itself while the throttle is up.
  float room=100.f;for(auto& car:g.cars)if(!car.type&&!car.crossing&&std::abs(car.x-g.x)<=2&&car.z>g.z)room=std::min(room,car.z-g.z);
  g.step(dt,0,room>9.f+g.speed*1.1f,false,false);
  for(auto& car:g.cars){
   if(car.type||car.crossing||std::abs(car.x-g.x)>2||car.z<g.z)continue;
   minHeadway=std::min(minHeadway,car.z-g.z);
  }
  if(i==120*6){
   assert(g.speed<.4f&&g.z< -38&&g.queuedCount()>14);
   assert(g.cars[16].x>heldX+10);
  }
 }
 assert(minHeadway>5.f&&g.z>0&&g.speed>5&&g.hour==8.f&&g.cars[0].z>25);
 std::printf("Peak 96, 02:00 29. Signal released in fixed-light mode, minimum headway %.2f m\n",minHeadway);
 g.reset();assert(!g.autoTime&&g.hour==8.f&&g.trafficLevel==3);
 g.teleport(2,-22500,0);assert(g.activeCount()==25&&g.hour==8.f);
 g.teleport(2,4910,0);int before=g.activeCount();
 for(int i=0;i<120*28;i++){
  g.step(dt,0,true,false,false);
  assert(std::abs(g.activeCount()-before)<=1);before=g.activeCount();
 }
 assert(g.z>5000&&g.activeCount()<96);
 for(int level=0;level<4;level++){
  g.reset();g.setTraffic(level);g.setTime(6.f,true);
  int start=g.activeCount();
  for(int t=0;t<120*300;t++)g.step(dt,0,false,true,false);
  assert(std::abs(g.hour-8.f)<.001f&&g.activeCount()>start);
 }
 g.setTime(23.9f,true);
 for(int i=0;i<120*30;i++)g.step(dt,0,false,false,false);
 assert(std::abs(g.hour-.1f)<.001f);
 g.setTime(8.f,true);
 // The origin moves across each 100 km seam. Reconstruct a double-precision
 // position to ensure the player advances continuously in both directions.
 g.setTraffic(0);
 for(int dir=0;dir<4;++dir){
  int dx=dir==1?1:dir==3?-1:0,dz=dir==0?1:dir==2?-1:0;
  g.reset();g.teleport(49980.f*dx,49980.f*dz,dir*Quarter,-17,23);
  double previous=49980.;
  for(int t=0;t<120*800;t++){
   g.step(dt,0,true,false,false);
   double distance=dx*(100000.*(g.regionX+17)+g.x)+dz*(100000.*(g.regionZ-23)+g.z);
   assert(drivable(g.x,g.z,g.regionX,g.regionZ));
   assert(inWorld(g.x,g.z)&&distance>previous&&distance<previous+1.31);
   previous=distance;
  }
  assert(g.regionX==-17+dx*2&&g.regionZ==23+dz*2&&g.passCount>0);
  std::printf("Heading %d degrees, two seams, %.2f km, %d passes\n",dir*90,g.meters/1000,g.passCount);
  g.reset(false);g.teleport(49985.f*dx,49985.f*dz,dir*Quarter,9,-1);
  for(int t=0;t<120*20&&!g.over;t++)g.step(dt,0,true,false,true);
  assert(g.won&&g.regionX==9+dx&&g.regionZ==-1+dz);
 }
 g.teleport(43752,-43748,0,8,-6);
 assert(g.onRing&&g.trafficLevel==0&&g.regionX==8&&g.regionZ==-6);
 std::puts("Endless coordinates and traffic checks passed.");
}
