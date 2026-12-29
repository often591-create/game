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
 for(int kind=0;kind<4;kind++){
  ND::Choice c;int seen=0;
  for(int i=0;i<2000;i++){const int way=c.turn(true,i%50!=7);if(!c.settled()){if(i%50!=7)seen+=way==1;if(kind<3&&c.counts())c.add(way,(way==2?kind==0?7.9f:5.f:way?kind==0?8.f:kind==1?14.f:9.9f:10.f)+(i%3)*.05f);}else CHECK(way==(kind==0));}
  CHECK(c.settled()&&seen==ND::Choice::block*ND::Choice::rounds/ND::Choice::ways);CHECK(c.wanted()==(kind==0));
 }
 {ND::Choice c;for(int i=0;i<900;i++){const int way=c.turn(true,true);if(c.counts())c.add(way,10.f-2*way);}CHECK(c.settled()&&c.turn(true,true)==2&&c.wanted());}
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
