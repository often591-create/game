#include <algorithm>
#include "RenderPolicy.h"
#include "RoadSim.h"
#include <cassert>
#include <cstdio>
#include "Choice.h"
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do{if(!(x)){std::printf("FAILED line %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
int main(){
 // The measured choice: the faster way wins, a tie or no clock keeps the rays.
 // It is asked again when the place changes and once in a while anyway.
 {
  auto drive=[](ND::Choice& c,int frames,const float* cost){int at[4]{};for(int i=0;i<frames;i++){const bool moving=i%50!=7;const int way=c.turn(true,moving);at[way]++;if(c.counts()||c.watches())c.add(way,cost[way]+(i%3)*.05f);}return std::max({at[0],at[1],at[2],at[3]})>frames*8/10?int(std::max_element(at,at+4)-at):-1;};
  const float town[4]={20,20.5f,19.9f,19.8f},field[4]={30,17,16,15.8f},rain[4]={24,23.5f,17,14},odd[4]={-1,-1,-1,-1};
  ND::Choice c;drive(c,600,town);CHECK(c.settled()&&c.now()==0&&!c.wanted());
  CHECK(drive(c,500,town)==0);
  drive(c,900,field);CHECK(c.now()==2&&c.wanted());
  CHECK(drive(c,400,field)==2);
  drive(c,900,town);drive(c,4700,rain);CHECK(c.now()==3);
  const float empty[4]={11.3f,11.5f,11.4f,11.8f};drive(c,9000,empty);CHECK(c.now()==3);
  ND::Choice guess;guess.limit(4);CHECK(guess.turn(true,true)==3&&guess.wanted());drive(guess,600,town);CHECK(guess.now()==0);
  ND::Choice none;drive(none,4000,odd);CHECK(none.now()==0&&!(none.cost(0)>0));
  ND::Choice three;three.limit(3);drive(three,900,rain);CHECK(three.now()==2);
  ND::Choice fixed;fixed.force(1);CHECK(drive(fixed,500,field)==1&&fixed.settled());
 }
 {ND::Choice c;for(int i=0;i<5000;i++)CHECK(!c.turn(false,true)&&!c.settled());}

 for(int density=0;density<4;density++){
  ND::Game a,b;
  a.setTraffic(density);a.setTime(8.f,true);a.reset(false);b=a;
  ND::CombatClock fast,slow;
  for(int sec=0;sec<60;sec++){
   for(int i=1;i<=120;i++)fast.advance(a,sec+i/120.f);
   for(int i=1;i<=27;i++)slow.advance(b,sec+i/27.f);
   assert(fast.ticks==slow.ticks&&slow.ticks==(sec+1)*120);
   assert(a.x==b.x&&a.z==b.z&&a.meters==b.meters&&a.hour==b.hour&&a.kills==b.kills);
   for(size_t i=0;i<std::size(a.cars);++i){
    const auto& l=a.cars[i];const auto& r=b.cars[i];
    assert(l.x==r.x&&l.z==r.z&&l.type==r.type&&l.hp==r.hp&&l.speed==r.speed);
   }
  }
  slow.advance(b,60.3f);assert(slow.ticks==7200);
 }
 std::puts("PASS identical 60s combat, car positions and traffic at 27 and 120 FPS for all densities.");
 ND::Refit refit;
 assert(!refit.use(2000));
 for(int i=0;i<31;i++)assert(refit.use(2000));
 assert(!refit.use(2000));assert(refit.use(2000));assert(!refit.use(2001));
 assert(!refit.use(2001,true));assert(!refit.use(0));
 ND::SkyHistory a{0,0,.2f,1.78f,.12f,.51f,7.0f,true},b=a;
 assert(a.accepts(b,false,.016f));assert(!a.accepts({},false,.016f));
 assert(!a.accepts(b,true,.016f));assert(!a.accepts(b,false,.24f));
 b.yaw=.45f;assert(!a.accepts(b,false,.016f));
 b=a;b.hour=8;assert(!a.accepts(b,false,.016f));
 b=a;b.x=99999;assert(!a.accepts(b,false,.016f));
 b=a;b.cloud=.07f;assert(!a.accepts(b,false,.016f));
 ND::FrameTiming t;
 for(int i=0;i<20;i++)t.sample(.05f);
 assert(std::abs(t.fps-20)<.001f&&t.slow==100);
 t.reset();for(int i=0;i<120;i++)t.sample(1.f/120);
 assert(std::abs(t.fps-120)<.001f&&t.slow==0);
 std::puts("PASS AS topology, discontinuities, bounded refits, sky disocclusion rules and frame timing.");
}
