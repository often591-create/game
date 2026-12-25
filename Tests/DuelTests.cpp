#include "Duel.h"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace ND;
namespace {
void near(float a,float b,float eps=.0001f){assert(std::abs(a-b)<eps);}

void positions(const Game& car,const Duel& d){
 const Game& other=d.opponent;
 assert(car.launchTest&&other.launchTest&&car.activeCount()==0&&other.activeCount()==0);
 assert(car.x==2.f&&car.sx==2.&&other.x==-2.f&&other.sx==-2.);
 near(car.offset,2.f);near(other.offset,-2.f);
 near(car.z-Sprint::startZ,car.meters,.001f);
 near(other.z-Sprint::startZ,other.meters,.001f);
 assert(car.angle==0&&other.angle==0&&other.model==d.opponentId);
}
void lamps(const Duel& d,bool green){
 Batch b;d.track(b);
 int count=0;
 for(auto& part:b)if(part.z< -48&&part.h>.5f&&part.rgb==(green?0x24ff91u:0xff234au))count++;
 assert(count==5);
}
void staged(const Game& car,const Duel& d){
 lamps(d,false);
 positions(car,d);
 assert(d.lights==-1&&d.reaction==-1&&!d.jumped);
 assert(!d.player.started&&!d.rival.started&&car.parked&&d.opponent.parked);
 assert(car.speed==0&&d.opponent.speed==0&&car.trip==0&&d.opponent.trip==0);
}

Duel race(int model,int hz,bool early){
 float dt=1.f/hz;
 Game car;car.model=model;car.setTraffic(3);car.standstill();
 Duel d;d.reset(car,model);
 for(int j=0;j<6*hz;j++)d.tick(car,dt,true,j%2==0);
 staged(car,d);
 d.arm(1);d.arm(4);near(d.lights,1);
 for(int j=0;j<hz;j++){
  d.tick(car,dt,early,false);
  assert(!d.player.started&&!d.rival.started&&d.reaction<0);
  positions(car,d);
 }
 near(d.lights,0);assert(d.jumped==early);lamps(d,true);
 for(int j=0;j<25*hz;j++){
  d.tick(car,dt,early||j>=hz/10,false);
  positions(car,d);
  float since=float(j+1)/hz;
  near(d.rival.elapsed,std::min(d.rival.finish?d.rival.finish:100.f,std::max(0.f,since-.23f)));
  near(d.player.elapsed,std::min(d.player.finish?d.player.finish:100.f,std::max(0.f,since-(early?.8f:.1f))));
 }
 assert(d.player.finish>0&&d.rival.finish>0&&d.player.trap>100&&d.rival.trap>100);
 assert(car.speed==0&&d.opponent.speed==0&&car.parked&&d.opponent.parked);
 near(d.reaction,early?.8f:.1f);
 near(d.player.split,d.rival.split,.002f);
 near(d.player.finish,d.rival.finish,.002f);
 near(d.player.trap,d.rival.trap,.1f);
 assert((d.player.finish+d.reaction>d.rival.finish+Duel::rivalReaction)==early);
 return d;
}
}
int main(){
 std::puts("Model   Hz   400m drive   Player total    Rival total   False-start total");
 for(int model=12;model<=15;model++){
  for(int hz:{30,60,120}){
   auto clean=race(model,hz,false),early=race(model,hz,true);
   near(clean.player.split,early.player.split,.002f);
   near(clean.player.finish,early.player.finish,.002f);
   std::printf("%3d    %3d    %7.3f s      %7.3f s      %7.3f s       %7.3f s\n",
     model,hz,clean.player.finish,clean.player.finish+clean.reaction,
     clean.rival.finish+Duel::rivalReaction,early.player.finish+early.reaction);
  }
 }
 Game car;car.model=12;car.standstill();
 Duel d;d.reset(car,15);
 d.arm(std::numeric_limits<float>::infinity());staged(car,d);
 d.arm(.217f);lamps(d,false);
 d.tick(car,1.f,true,false);
 assert(d.jumped&&d.reaction<0&&!d.player.started&&d.rival.started);
 near(d.rival.elapsed,.553f);positions(car,d);
 d.tick(car,.032f,true,false);near(d.reaction,.8f);near(d.player.elapsed,.015f);
 d.tick(car,1.f,false,true);assert(d.player.started&&car.speed==0);
 d.tick(car,2.1f,false,true);staged(car,d);
 d.arm(.1f);d.tick(car,3.f,false,false);
 assert(d.rival.started&&!d.player.started&&d.reaction<0);
 d.tick(car,.1f,false,false);staged(car,d);
 d.arm(0);d.tick(car,.3f,false,false);d.tick(car,.5f,true,true);
 assert(d.reaction<0&&!d.jumped);
 d.tick(car,.4f,true,false);near(d.reaction,.8f);
 d.tick(car,.2f,false,false);d.tick(car,.25f,true,false);near(d.reaction,.8f);
 d.tick(car,30.f,true,false);
 assert(d.rival.finish+.23f<d.player.finish+d.reaction);
 // Solo bypasses the countdown and retains the original Sprint timing.
 car.standstill();d.reset(car,-1);d.arm(2);lamps(d,false);
 Game baseline=car;Sprint solo;
 for(int i=0;i<1200;i++){
  d.tick(car,1.f/60,true,false);solo.tick(baseline,1.f/60,true,false);
  assert(d.player.elapsed==solo.elapsed&&car.trip==baseline.trip);
 }
 assert(d.player.finish==solo.finish&&d.player.finish>0&&d.reaction<0&&!d.rival.started);
 lamps(d,true);car.endLaunch();double last=car.trip;d.tick(car,1,true,false);assert(car.trip==last);
 std::puts("Duel staging, lane alignment, reactions, false starts, stops and solo checks passed.");
}
