// g++ -std=c++17 -O2 -ISource/NeonDrive Tests/RaceTests.cpp -o race
// City events: every way can be driven, every event can end, medals make sense.
#include "../Source/NeonDrive/Race.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace ND;
#define CHECK(x) do{if(!(x)){std::printf("FAILED line %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
int main(){
 Rng dice{99};int routes=0;double metres=0;
 for(int k=0;k<1600;k++){
  auto q=std::make_unique<Race>();q->seed=k<60?k:uint32_t(1000+dice.next()*100000);
  CHECK(q->lay(k%4,3+k%16));routes++;metres+=q->length;
  CHECK(q->legs>=1&&q->legs<=Race::mostLegs&&q->gates>=1&&q->gates<Race::mostGates);
  for(int g=1;g<q->gates;g++)CHECK(q->gate[g].at>q->gate[g-1].at+20.f);
  CHECK(std::abs(q->gate[q->gates-1].at-q->length)<.5f);
  for(float side:{2.f,6.f}){
   auto p=q->pose(0,side);
   for(float a=.5f;a<=q->length;a+=.5f){
    const auto n=q->pose(a,side);const float d=std::hypot(n.x-p.x,n.z-p.z);
    CHECK(d>.15f&&d<.85f);CHECK(std::abs(rad(n.dir-p.dir))<.12f);
    if(int(a*2)%10==0)CHECK(drivable(n.x,n.z,0,0));
    p=n;
   }
  }
 }
 std::printf("%d ways, %.0f km, all on the road\n",routes,metres/1000);
 // Every kind ends by itself, whatever the player does or does not do.
 for(int kind=0;kind<5;kind++)for(int tier=0;tier<5;tier+=2)for(int idle=0;idle<2;idle++){
  auto g=std::make_unique<Game>();g->reset();auto q=std::make_unique<Race>();
  CHECK(q->begin(*g,kind,uint32_t(31+tier),tier%4,tier,(kind*3+tier)%16));CHECK(q->held());
  const float x=g->x,z=g->z;int f=0;Rng r{uint32_t(kind*7+tier)};float steer=0;
  for(;f<60*1500&&q->active();f++){
   g->loose=true;if(f%30==0)steer=(r.next()*2-1)*.3f;
   const bool held=q->held();
   g->step(1/60.f,held||idle?0:steer,!held&&!idle,false,false);q->tick(*g,1/60.f);
   if(held)CHECK(std::hypot(g->x-x,g->z-z)<.5f);
   for(int i=0;i<q->rivals;i++){const auto& v=q->rival[i];CHECK(std::isfinite(v.at)&&v.speed>=0&&v.speed<200&&v.side>0&&v.side<8.1f);}
  }
  CHECK(!q->active());CHECK(q->medal>=0&&q->medal<=3);
  if(idle&&kind!=Race::Delivery)CHECK(q->state==Race::Lost&&q->medal==0);
  if(kind==Race::Versus&&idle)for(int i=0;i<q->rivals;i++)CHECK(q->rival[i].done>0||q->rival[i].at>200.f);
 }
 // Better parts make a clearly faster car, whichever way it is steered.
 auto run=[](int level,bool loose){auto g=std::make_unique<Game>();g->reset();g->model=12;g->setTraffic(0);g->teleport(2,-1280,0);for(auto& e:g->cars)e=Entity{};
  g->parts={level,level,level,level};float d=0;for(int i=0;i<60*8;i++){g->loose=loose;for(auto& e:g->cars){e=Entity{};e.hp=-99;}g->step(1/60.f,0,true,false,false);d+=std::abs(g->speed)/60;}return d;};
 for(bool loose:{true,false}){CHECK(run(3,loose)>run(0,loose)*1.10f);CHECK(run(1,loose)>run(0,loose)*1.03f);}
 std::printf("8 s from rolling: %.0f m, level 1 %.0f m, level 3 %.0f m\n",run(0,true),run(1,true),run(3,true));
 std::printf("Race checks passed.\n");
}
