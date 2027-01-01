#include "../Preview/Tour.h"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace ND;
static void near(float a,float b,float limit=.02f){assert(std::abs(a-b)<limit);}

static void testDrive(Tour& t,Game& g,bool gas){
 float maxSpeed=0,minGap=10000;
 int frames=0;
 for(;!t.finished&&frames<60*7200;frames++){
  float before=t.at;
  t.tick(g,1.f/60,0,gas,false);
  assert(t.at>=before&&t.at<=t.length&&g.meters==t.at&&g.speed>=0&&g.speed<=166.7f);
  assert(std::isfinite(g.angle+g.x+g.z+g.speed)&&std::abs(t.side)<8);
  assert(!g.over&&g.cruise&&g.regionX==0&&g.regionZ==0);
  assert(g.slots<=24&&g.slots>=0);
  for(int i=0;i<g.slots;++i){
   const auto& a=g.cars[i];
   assert(a.type==0&&std::isfinite(a.x+a.z+a.dir));
   float x,z,dir;t.pose(t.at+a.previous,a.lane,x,z,dir);
   near(x,a.x,.045f);near(z,a.z,.045f);
   for(int j=0;j<i;j++){
    const auto& b=g.cars[j];
    if(std::abs(a.lane-b.lane)<2.4f)
     minGap=std::min(minGap,std::abs(a.previous-b.previous));
   }
  }
  maxSpeed=std::max(maxSpeed,g.speed);
 }
 std::printf("%.2f km   %.1f s   %.1f km/h peak   %d passes   %.1f m nearest lane gap\n",
    t.length*.001f,frames/60.f,maxSpeed*3.6f,g.passCount,minGap);
 if(!t.finished)printf("Stall at %.5f v%.4f of %.5f slots%d\n",t.at,g.speed,t.length,g.slots);
 assert(t.finished&&t.at==t.length&&g.parked&&g.speed==0&&minGap>=5.95f);
 float endX=g.x,endZ=g.z;t.tick(g,.1f,1,true,false);
 assert(g.speed==0&&endX==g.x&&endZ==g.z);
}

int main(){
 std::setbuf(stdout,nullptr);
 Tour t;Game g;
 assert(!t.load({})&&!t.load({0,0,0,280,1})&&!t.load({0,0,2,3}));
 assert(!t.load({0,0,0,500,0,std::numeric_limits<float>::infinity()}));
 assert(!t.load({0,0,std::numeric_limits<float>::quiet_NaN(),300}));
 assert(!t.load({0,0,0,121501})&&!t.load(std::vector<float>(120002,0)));
 assert(t.load({0,0,0,121500})&&t.length==121500);
 assert(t.load({-125000,0,-124810,0})&&t.length==190);
 assert(!t.load({-125001,0,-124810,0})&&!t.load({0,0,0,189}));
 assert(t.load({-100,50,-100,50,100,50}));
 float x,z,a;t.pose(90,3,x,z,a);near(x,-10);near(z,47);near(a,Quarter);
 t.pose(300,0,x,z,a);near(x,100);
 assert(!t.load({-2,3})&&t.length==200);
 g.setTraffic(3);g.setTime(8,false);t.start(g);assert(g.slots==24);testDrive(t,g,true);
 assert(t.load({0,0,0,500,500,500,500,-500,900,-500}));
 assert(t.length>1800&&t.length<2400&&t.stepLength()<=3.01f);
 t.pose(-10,0,x,z,a);near(x,0);near(z,0);near(a,0);
 t.pose(t.length,0,x,z,a);near(x,900);near(z,-500);near(a,Quarter);
 g.setTraffic(1);g.setTime(23.99f,true);t.start(g);
 for(int i=0;i<120;i++)t.tick(g,1.f/60,1,false,true);
 assert(g.parked&&g.speed==0&&t.side<=7.8f&&g.hour<.1f);
 float mark=t.at;t.tick(g,.2f,0,false,false);near(mark,t.at);
 for(int i=0;i<120;i++)t.tick(g,1.f/60,-1,true,false);
 assert(t.side<=-7.f&&t.at>mark);
 testDrive(t,g,true);
 t.start(g);assert(t.at==0&&!t.finished);testDrive(t,g,false);
 assert(t.load({0,-60000,0,60000}));
 g.setTime(8,false);g.setTraffic(0);t.start(g);
 assert(g.slots==5&&g.hour==8&&!g.autoTime);g.trafficLevel=3;t.sync(g);assert(g.slots==24);
 g.trafficLevel=1;t.sync(g);assert(g.slots==10);
 testDrive(t,g,true);assert(g.passCount>0&&g.z>=59999);
 std::vector<float> dense;
 for(int i=0;i<60000;i++){dense.push_back(std::sin(i*.002f)*80.f);dense.push_back(i-30000.f);}
 assert(t.load(dense));t.start(g);testDrive(t,g,true);
 std::puts("Tour simulation checks passed.");
}
