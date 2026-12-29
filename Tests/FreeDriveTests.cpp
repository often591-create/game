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
  // A quarter second on the lever gives a real slide that lasts a while.
  Chassis t;t.car=car;t.u=21;float deep=0,held=0;
  for(int i=0;i<150;i++){t.tick(H,i<15?1.f:std::abs(t.angle())>.5f?.25f:.7f,i<15?0:4.f,0,i<15);deep=std::max(deep,std::abs(t.angle()));held+=std::abs(t.angle())>.2f?H:0;}
  CHECK(deep>.42f&&deep<.95f);CHECK(held>.6f);
  // Left and right are mirror images.
  Chassis l,r;l.car=r.car=car;l.u=r.u=22;
  for(int i=0;i<90;i++){l.tick(H,-.7f,3,0,i>30&&i<60);r.tick(H,.7f,3,0,i>30&&i<60);}
  CHECK(std::abs(l.w+r.w)<1e-3f&&std::abs(l.r+r.r)<1e-3f&&std::abs(l.u-r.u)<1e-3f);
 }
 // Any input at all for five minutes: finite, and never past the kerb.
 double metres=0;int hits=0,rescues=0;float drift=0;
 for(int seed=1;seed<=10;seed++){
  Game g;g.reset();g.cruise=true;g.gearbox.car=g.model=seed%16;Rng r{uint32_t(seed*7919)};CarMotion m;
  float steer=0;bool gas=true,brake=false,hand=false;
  for(int i=0;i<60*300;i++){
   if(i%25==0){steer=r.next()*2-1;if(r.next()<.45f)steer*=.15f;gas=r.next()<.8f;brake=r.next()<.12f;hand=r.next()<.15f;}
   g.loose=true;
   const float x=g.x,z=g.z;const int64_t rx=g.regionX,rz=g.regionZ;const int rescued=g.rescued;
   g.step(H,steer,gas,brake,hand);m.tick(g,H,steer);
   CHECK(sane(g)&&std::isfinite(g.look)&&std::abs(g.look)<=.86f&&std::abs(g.lean)<.3f);
   if(rx==g.regionX&&rz==g.regionZ){const float d=std::hypot(g.x-x,g.z-z);// A car wedged for good is put back on the road, and on nothing else.
    if(g.rescued!=rescued){CHECK(std::abs(g.offset)<4.f);rescues++;}else{CHECK(d<4.f);metres+=d;}}
   float nx,nz;const float over=g.confined(g.x,g.z)?g.overKerb(g.x,g.z,g.angle,nx,nz,true):0.f;
   CHECK(over<.35f);
   drift=std::max(drift,g.driftScore);
  }
  hits+=g.impacts;
 }
 std::printf("%.0f km of random driving, %d knocks, best drift %.0f\n",metres/1000,hits,drift);
 CHECK(metres>12000&&hits>0&&drift>0);
 // From any standstill, however the car got there, the throttle drives off.
 int starts=0;
 for(int seed=0;seed<96;seed++){
  Game g;g.reset();g.cruise=true;g.trafficLevel=seed%4;g.teleport(2,-1280,0);
  g.gearbox.car=g.model=seed%16;g.gearbox.manual=seed%3==0;g.loose=true;Rng r{uint32_t(seed*977+5)};
  auto step=[&](float s,bool gas,bool brake,bool hand){g.step(H,s,gas,brake,hand);g.gearbox.tick(g.model,H,g.speed,gas);CHECK(sane(g));};
  for(int k=0;k<10;k++){
   float s=0;bool gas=true,brake=false,hand=false;
   for(int i=0;i<60*12;i++){
    if(i%22==0){s=r.next()*2-1;if(r.next()<.5f)s*=.15f;gas=r.next()<.85f;brake=r.next()<.1f;hand=r.next()<.1f;}
    step(s,gas,brake,hand);
   }
   for(int i=0;i<120;i++)step(0,false,g.body.u>.5f,false);
   // Sometimes back up first, for any length of time.
   if(k%2)for(int i=int(r.next()*150);i>0;i--)step(0,false,true,false);
   const float held=r.next()<.4f?0.f:r.next()*2-1;float went=0;
   // Nose against a wall beside the road, the car first has to back out.
   bool beside=std::abs(g.offset)>10.f;
   for(int i=0;i<60*(beside?14:5)&&(went<9||i<300);i++){beside|=std::abs(g.offset)>10.f;const float x=g.x,z=g.z;step(held,true,false,false);const float d=std::hypot(g.x-x,g.z-z);if(d<4)went+=d;}
   if(went<9)std::printf("stuck: seed %d.%d went %.1f u %.2f steer %.2f\n",seed,k,went,g.body.u,held);
   CHECK(went>=9);starts++;
  }
 }
 std::printf("%d starts, none stuck\n",starts);
 // The kerb stops the car where it is drawn. Sample the outline of the car
 // around a crossing: touching the block and being held must be the same.
 {
  Game g;g.reset();g.cruise=true;g.teleport(2,-1280,0);Rng r{77};int air=0,through=0;
  for(int k=0;k<200000;k++){
   const float X=(r.next()-.5f)*25.9f,Z=(r.next()-.5f)*25.9f,a=r.next()*6.2832f;
   float nx,nz;const float over=g.overKerb(X,-1250+Z,a,nx,nz);
   float worst=-9;
   for(int i=-20;i<=20;i++)for(int j=-10;j<=10;j++){
    if(std::abs(i)<20&&std::abs(j)<10)continue;
    const float f=i*.104f,s=j*.097f,px=std::abs(X+std::sin(a)*f+std::cos(a)*s),pz=std::abs(Z+std::cos(a)*f-std::sin(a)*s);
    worst=std::max(worst,std::min(px,pz)-10.2f);
   }
   if(over>.12f&&worst<-.02f)air++;
   if(over<-.02f&&worst>.12f)through++;
  }
  std::printf("kerb corner: %d invisible walls, %d gaps\n",air,through);
  CHECK(air==0&&through==0);
 }
 // A crash takes speed. It does not throw the car sideways or round.
 int crashes=0;
 for(int k=0;k<60;k++){
  Game g;g.reset();g.cruise=true;g.trafficLevel=0;g.teleport(2,-1280,0);g.model=k%16;g.loose=true;g.step(H,0,true,false,false);
  for(auto& e:g.cars){e.type=3;e.hp=-999;}
  auto& e=g.cars[0];e=Entity{};e.type=0;e.dir=0;e.lane=e.target=2;e.x=g.x+(k%5-2)*.5f;e.z=g.z+22;e.desired=e.pace=8;e.speed=k%2?8.f:-14.f;
  g.body=Chassis{};g.body.car=g.model;g.body.u=g.speed=30;
  const float before=g.heading,x=g.x;const int was=g.impacts;float worst=0,turn=0,slow=99,at=0;
  for(int i=0;i<150;i++){
   if(g.impacts==was)at=g.body.u;
   g.step(H,0,k%3==0,false,false);
   if(g.impacts>was){worst=std::max(worst,std::abs(g.body.w));turn=std::max(turn,std::abs(rad(g.heading-before)));slow=std::min(slow,g.body.u);}
  }
  // Traffic may swerve out of the way in time.
  if(g.impacts==was)continue;
  crashes++;
  CHECK(slow<at-4.f);CHECK(slow>=-.01f);CHECK(worst<1.f);CHECK(turn<.10f);CHECK(std::abs(g.x-x)<1.f);
 }
 CHECK(crashes>=25);
 // Being hit costs nothing: the open chain and its points stay.
 for(int k=0;k<24;k++){
  Game g;g.reset();g.cruise=true;g.trafficLevel=0;g.teleport(2,-1280,0);g.model=k%16;g.loose=true;g.step(H,0,true,false,false);
  for(auto& e:g.cars){e.type=3;e.hp=-999;}
  const bool rear=k%2;const float back=rear?-1.f:1.f;
  g.body=Chassis{};g.body.car=g.model;g.body.u=g.speed=rear?4.f:32.f;
  g.nearMiss.pass(2.f,20.f,30.f,false);const float held=g.nearMiss.pending;CHECK(held>0);
  auto& e=g.cars[0];e=Entity{};e.type=0;e.x=g.x+(k%3-1)*.4f;e.z=g.z+back*5.2f;e.speed=rear?30.f:3.f;e.lane=e.target=2;e.wreck=1;e.kz=e.speed;
  const int was=g.impacts,own=g.faults;
  for(int i=0;i<40;i++)g.step(H,0,false,false,false);
  CHECK(g.impacts>was);
  if(rear){CHECK(g.faults==own);CHECK(g.nearMiss.pending>=held);}
  else{CHECK(g.faults>own);CHECK(g.nearMiss.pending>=held);}
 }
 // Without the handbrake no car slides, whatever the steering and throttle.
 bool sound=true;
 for(int car=0;car<16;car++)for(float v:{20.f,30.f,45.f,60.f})for(int gas=0;gas<2;gas++){
  Chassis b;b.car=car;b.u=v;float most=0;
  for(int i=0;i<240;i++){b.tick(H,(i/40)%2?1.f:-1.f,gas?7.f:0.f,0,false);most=std::max(most,std::abs(b.angle()));}
  if(most>(v<25.f?.30f:.15f))std::printf("car %d at %.0f slid %.2f\n",car,v,most);
  sound=sound&&most<=(v<25.f?.30f:.15f);
 }
 CHECK(sound);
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
