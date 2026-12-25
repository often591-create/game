#include "../Preview/Tour.h"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace ND;
namespace {
constexpr float reference=100.f/3.6f;
constexpr float seconds[]={6.5f,4.3f,3.2f,3.f};
constexpr float maximum[]={219,250,296,310};
constexpr const char* models[]={"MX-5 ND 2.0","GR Supra 3.0","992 GT3 RS","Huracan STO"};

struct Run {double zero100=0;float peak=0,stopDistance=0;};

Run launch(int i,int hz,Tour* route=nullptr){
 Game g;
 float dt=1.f/hz;
 g.model=i+12;
 g.setTime(8,false);
 g.setTraffic(3);
 g.standstill();
 assert(g.launchTest&&g.activeCount()==0&&g.targetCars()==0);
 assert(g.hour==8&&!g.autoTime&&g.model==i+12&&g.trafficLevel==3);
 assert(g.profile().production()&&g.profile().zero100==seconds[i]);
 assert(g.speed==0&&g.meters==0&&g.parked&&g.cruise);
 for(int j=0;j<2*hz;++j)g.step(dt,0,false,j<hz,false);
 assert(g.speed==0&&g.meters==0&&g.parked);
 if(route){
  g.setTraffic(0);g.setTime(2.f,false);
  route->start(g);
  assert(!g.launchTest&&g.model==i+12);
  for(int j=0;j<4*hz&&g.speed>0;++j)route->tick(g,dt,0,false,true);
  assert(g.parked&&g.speed==0);
 }
 Run r;
 g.boost=51;
 for(int j=0;j<90*hz;j++){
  float old=g.speed;
  if(route)route->tick(g,dt,0,true,false);
  else g.step(dt,0,true,false,false);
  assert(!g.boosting&&g.boost==51&&g.speed>=0&&g.speed*3.6f<=maximum[i]+.001f);
  if(!route)assert(g.launchTest&&!g.activeCount()&&g.z> -48);
  if(!r.zero100&&g.speed>=reference){
   r.zero100=(j+(reference-old)/(g.speed-old))/hz;
   assert(std::abs(r.zero100-seconds[i])<.005);
  }
  r.peak=std::max(r.peak,g.speed*3.6f);
  if(r.peak>=maximum[i]-.001f)break;
 }
 if(r.peak<maximum[i]-.001f)std::printf("i=%d route=%d t=%.4f v=%.3f d=%.2f\n",i,!!route,r.zero100,r.peak,g.meters);
 assert(r.zero100>0&&std::abs(r.peak-maximum[i])<.001f);
 g.speed=reference;
 float begin=g.meters;
 for(int j=0;j<6*hz&&g.speed>0;j++){
  if(route)route->tick(g,dt,0,false,true);
  else g.step(dt,0,false,true,false);
 }
 r.stopDistance=g.meters-begin;
 float expected=reference*reference/(2*g.profile().braking);
 assert(g.speed==0&&g.parked&&std::abs(r.stopDistance-expected)<.6f);
 return r;
}
}
int main(){
 std::setbuf(stdout,nullptr);
 Tour tour;
 assert(tour.load({0,0,0,12000}));
 std::puts("Car            Hz  City / route 0-100 s    Peak km/h    100-0 game metres");
 for(int i=0;i<4;++i){
  for(int hz:{30,60,120}){
   auto city=launch(i,hz),route=launch(i,hz,&tour);
   std::printf("%-13s %3d       %.3f / %.3f      %.1f / %.1f    %.1f / %.1f\n",
    models[i],hz,city.zero100,route.zero100,city.peak,route.peak,city.stopDistance,route.stopDistance);
  }
  Game straight,turn;
  turn.model=straight.model=i+12;
  straight.standstill();turn.standstill();
  for(int j=0;j<30;j++){
   straight.step(1.f/60,0,true,false,false);turn.step(1.f/60,.7f,true,false,false);
  }
  assert(turn.speed<straight.speed&&turn.x>straight.x);
  straight.setTraffic(3);straight.setTime(17,true);
  assert(straight.activeCount()==0);
  straight.endLaunch();assert(!straight.launchTest&&straight.activeCount()>0);
  straight.standstill();straight.teleport(2,-100,0);
  assert(!straight.launchTest&&straight.activeCount()>0&&straight.model==i+12);
  straight.standstill();straight.reset(false);
  assert(!straight.launchTest&&!straight.cruise&&straight.activeCount()>0&&straight.model==i+12);
 }
 std::puts("All road-car launch, speed, grip and braking checks passed.");
}
