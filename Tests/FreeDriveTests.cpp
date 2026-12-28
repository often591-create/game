// g++ -std=c++17 -O2 -ISource/NeonDrive Tests/FreeDriveTests.cpp -o freedrive
// Free steering: the tyre model, the kerb, crashes and long mixed drives.
#include "../Source/NeonDrive/RoadSim.h"
#include "../Source/NeonDrive/CarMotion.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
using namespace ND;
#define CHECK(x) do{if(!(x)){std::printf("FAILED line %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
static constexpr float H=1.f/60.f;
static bool sane(const Game& g){
 return std::isfinite(g.x)&&std::isfinite(g.z)&&std::isfinite(g.angle)&&std::isfinite(g.speed)&&
  std::isfinite(g.body.u)&&std::isfinite(g.body.w)&&std::isfinite(g.body.r)&&std::isfinite(g.heading);
}
int main(){
 for(int car=0;car<16;car++){
  // Straight ahead stays straight and reaches a real pace.
  Chassis b;b.car=car;b.u=20;
  for(int i=0;i<120;i++)b.tick(H,0,5,0,false);
  CHECK(std::abs(b.w)<.01f&&std::abs(b.r)<.01f&&b.u>24);
  // Full lock without the handbrake turns, holds, and settles again.
  for(int i=0;i<60;i++)b.tick(H,1,0,0,false);
  const float turning=std::abs(b.r);
  CHECK(turning>.25f&&std::abs(b.angle())<.45f);
  for(int i=0;i<120;i++)b.tick(H,0,0,0,false);
  CHECK(std::abs(b.angle())<.06f&&std::abs(b.r)<.08f);
  // The handbrake steps the tail out, and letting go brings it back.
  Chassis d;d.car=car;d.u=24;float most=0;
  for(int i=0;i<48;i++){d.tick(H,1,0,0,true);most=std::max(most,std::abs(d.angle()));}
  CHECK(most>.15f&&most<1.2f);
  for(int i=0;i<180;i++)d.tick(H,0,0,0,false);
  CHECK(std::abs(d.angle())<.12f&&std::abs(d.r)<.12f);
  // Left and right are mirror images.
  Chassis l,r;l.car=r.car=car;l.u=r.u=22;
  for(int i=0;i<90;i++){l.tick(H,-.7f,3,0,i>30&&i<60);r.tick(H,.7f,3,0,i>30&&i<60);}
  CHECK(std::abs(l.w+r.w)<1e-3f&&std::abs(l.r+r.r)<1e-3f&&std::abs(l.u-r.u)<1e-3f);
 }
 // Any input at all for five minutes: finite, and never past the kerb.
 double metres=0;int hits=0;float drift=0;
 for(int seed=1;seed<=10;seed++){
  Game g;g.reset();g.cruise=true;g.gearbox.car=g.model=seed%16;Rng r{uint32_t(seed*7919)};CarMotion m;
  float steer=0;bool gas=true,brake=false,hand=false;
  for(int i=0;i<60*300;i++){
   if(i%25==0){steer=r.next()*2-1;if(r.next()<.45f)steer*=.15f;gas=r.next()<.8f;brake=r.next()<.12f;hand=r.next()<.15f;}
   g.loose=true;
   const float x=g.x,z=g.z;const int64_t rx=g.regionX,rz=g.regionZ;
   g.step(H,steer,gas,brake,hand);m.tick(g,H,steer);
   CHECK(sane(g)&&std::isfinite(g.look)&&std::abs(g.look)<=.86f&&std::abs(g.lean)<.3f);
   if(rx==g.regionX&&rz==g.regionZ){const float d=std::hypot(g.x-x,g.z-z);CHECK(d<4.f);metres+=d;}
   float nx,nz;const float over=g.overKerb(g.x,g.z,g.angle,nx,nz);
   CHECK(over<.35f);
   drift=std::max(drift,g.driftScore);
  }
  hits+=g.impacts;
 }
 std::printf("%.0f km of random driving, %d knocks, best drift %.0f\n",metres/1000,hits,drift);
 CHECK(metres>12000&&hits>0&&drift>0);
 // Switching between both ways of steering at any time is harmless.
 {
  Game g;g.reset();g.cruise=true;CarMotion m;
  for(int i=0;i<60*120;i++){
   g.loose=(i/170)%2;
   g.step(H,i%400<60?.8f:0,true,false,false);m.tick(g,H,0);
   CHECK(sane(g));
   if(!g.loose&&i%170>60){float off,road,half;roadAt(g.x,g.z,off,road,half,g.regionX,g.regionZ);CHECK(std::abs(off)<half);}
  }
 }
 std::printf("Free driving checks passed.\n");
}
