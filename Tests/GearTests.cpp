#include "../Preview/Tour.h"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace ND;
namespace {
constexpr float dt=1.f/120;
constexpr float boostKmh[]={600.f,245,278,255,340,310,295,315,270,210,430,390};
constexpr float baseKmh[]={507.6f,220,250,230,304,282,266,286,241,188,386,356};
constexpr const char* name[]={"Supercar","Hatch","Rally sedan","Roadster","Turbo coupe","GT",
                              "Wagon","Muscle","SUV","Pickup","Hypercar","Endurance"};
void closeTo(float value,float expected){assert(std::abs(value-expected)<.02f);}
}
int main(){
 std::setbuf(stdout,nullptr);
 Game g;
 Tour t;
 assert(g.model==0&&t.load({0,0,0,12000}));
 g.setTraffic(0);
 float thrust[12],brake[12],steer[12];
 std::puts("ID   Car             Boost   Base   Tour boost   Thrust   Stop   Steering");
 for(int i=0;i<12;i++){
  g.model=i;g.reset(false);assert(g.model==i);
  g.reset();assert(g.model==i);
  g.teleport(2,0,0,72,-3);assert(g.model==i);
  float initial=g.speed;
  for(int j=0;j<12;j++)g.step(dt,1,true,false,false);
  thrust[i]=(g.speed-initial)*10;
  steer[i]=g.vx;
  initial=g.speed;
  for(int j=0;j<12;j++)g.step(dt,0,false,true,false);
  brake[i]=(initial-g.speed)*10;
  assert(thrust[i]>0&&steer[i]>0&&brake[i]>0);
  for(int j=0;j<i;j++){
   assert(std::abs(thrust[i]-thrust[j])>.05f);
   assert(std::abs(brake[i]-brake[j])>.05f);
   assert(std::abs(steer[i]-steer[j])>.02f);
  }
  // Straight launch from rest, then hold gas after the boost is spent.
  g.reset();g.speed=0;g.parked=true;
  float peak=0;
  for(int j=0;j<120*20;j++){
   g.inv=1; // Collisions are tested elsewhere. This measures the car.
   g.step(dt,0,true,false,false);
   peak=std::max(peak,g.speed*3.6f);
   assert(g.speed>=0&&g.speed*3.6f<=boostKmh[i]+.02f);
  }
  const float sustained=g.speed*3.6f;
  closeTo(peak,boostKmh[i]);closeTo(sustained,baseKmh[i]);
  assert(!g.boosting&&g.boost==0);
  t.start(g);assert(g.model==i&&g.cruise);
  initial=g.speed;
  for(int j=0;j<12;j++)t.tick(g,dt,-1,true,false);
  closeTo((g.speed-initial)*10,thrust[i]);
  closeTo(-g.vx,steer[i]*37/33);
  initial=g.speed;
  for(int j=0;j<12;j++)t.tick(g,dt,0,false,true);
  closeTo((initial-g.speed)*10,brake[i]*38/35);
  t.start(g);
  float routePeak=0;
  for(int j=0;j<120*14;j++){
   t.tick(g,dt,-1,true,false);
   routePeak=std::max(routePeak,g.speed*3.6f);
   assert(g.speed*3.6f<=boostKmh[i]+.02f);
  }
  std::printf("%2d   %-13s %6.1f %6.1f %10.1f %8.1f %7.1f %8.2f\n",
              i,name[i],peak,sustained,routePeak,thrust[i],brake[i],steer[i]);
  closeTo(routePeak,boostKmh[i]);
 }
 // Switching to a slower car in flight must take effect in both modes.
 g.model=9;t.tick(g,dt,0,true,false);assert(g.speed*3.6f<=210.01f);
 g.model=0;g.reset();g.speed=154;g.model=9;
 g.step(dt,0,true,false,false);assert(g.speed*3.6f<=210.01f);
 for(int invalid:{-1,16,4000}){
  g.model=invalid;
  closeTo(g.profile().boostedTop,600.f/3.6f);
 }
 std::puts("All 12 city and route handling profiles passed.");
}
