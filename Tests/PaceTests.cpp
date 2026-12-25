// g++ -std=c++17 -O2 -ISource/NeonDrive Tests/PaceTests.cpp -o PaceTests
#include "Pace.h"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace ND;
namespace {
float worstPath=0,worstDistance=0,worstYaw=0,worstTrip=0;
int compared=0;
struct Observation {
 float time,progress,x,z,yaw,trip,vx;
};

float race(Pace& pace,int id,int car,int hz){
 Game g,ghost;
 Stage s;
 g.model=car;s.start(g,id);pace.begin(s,g);
 float d=-1;
 assert(!pace.previousTime()&&!pace.pose(0,ghost,d)&&d==-1);
 s.tick(g,2,0,false,false);pace.sample(s,g);
 assert(!s.elapsed);
 std::vector<Observation> expected;
 for(int i=0;i<170*hz&&!s.finish;i++){
  // Include both steering reversals and deliberately missed gates.
  float steer=car%2?std::sin(i*2.3f/hz):0;
  s.tick(g,1.f/hz,steer,true,false);
  pace.sample(s,g);
  expected.push_back({s.elapsed,s.progress,g.x,g.z,g.angle,g.meters,g.vx});
 }
 assert(s.finish>0&&s.finish>=s.elapsed&&!pace.previousTime());
 if(car%2==0)assert(s.finish>s.elapsed);
 float actual=s.elapsed;
 pace.clear();s.start(g,id);pace.begin(s,g);
 assert(pace.previousTime()==actual);
 assert(pace.pose(-1,ghost,d)&&d==0&&ghost.x==g.x&&ghost.z==g.z&&!ghost.speed);
 float last=0;
 for(const auto& v:expected){
  assert(pace.pose(v.time,ghost,d));
  assert(ghost.model==car&&ghost.sx==ghost.x&&ghost.sz==ghost.z);
  assert(ghost.trip==ghost.meters&&ghost.speed>=0&&std::abs(ghost.vx)<=12.01f);
  assert(d>=last&&d<=s.length&&drivable(ghost.x,ghost.z));
  worstPath=std::max(worstPath,std::hypot(v.x-ghost.x,v.z-ghost.z));
  worstDistance=std::max(worstDistance,std::abs(v.progress-d));
  worstYaw=std::max(worstYaw,std::abs(rad(ghost.angle-v.yaw)));
  worstTrip=std::max(worstTrip,std::abs(ghost.meters-v.trip));
  assert(std::abs(rad(ghost.angle-v.yaw+(ghost.vx-v.vx)*.013f))<.14f);
  last=d;++compared;
 }
 assert(pace.pose(actual+100,ghost,d)&&d==s.length&&ghost.parked&&!ghost.speed);
 assert(ghost.meters==expected.back().trip);
 assert(!pace.pose(std::numeric_limits<float>::quiet_NaN(),ghost,d));
 // An abandoned attempt must not displace the saved run.
 s.tick(g,1,-1,true,false);pace.sample(s,g);pace.clear();
 assert(!pace.previousTime()&&!pace.pose(0,ghost,d));
 return actual;
}

void stopAndReplace(){
 Pace pace;Stage s;Game g,ghost;
 g.model=14;
 s.start(g,1);pace.begin(s,g);
 auto drive=[&](int ticks,bool gas){
  for(int i=0;i<ticks;i++){
   s.tick(g,1.f/60,0,gas,!gas);
   pace.sample(s,g);
   pace.sample(s,g); // render-only or paused snapshot
  }
 };
 drive(180,true);drive(240,false);
 assert(!g.speed&&g.parked&&s.progress>0);
 float stop=s.progress,at=g.x;
 drive(60*120,false);drive(60*60,true);
 assert(s.finish>0);
 float first=s.elapsed,d=0;
 s.start(g,1);pace.begin(s,g);
 for(float time:{7.f,55.f,126.97f,28.f}){
  assert(pace.pose(time,ghost,d)&&ghost.speed==0&&ghost.parked);
  assert(d==stop&&ghost.x==at);
 }
 assert(pace.pose(128,ghost,d)&&d>stop&&ghost.speed>0);
 drive(60*60,true);
 assert(s.finish>0&&s.elapsed<first);
 float second=s.elapsed;
 assert(pace.previousTime()==first&&pace.pose(28,ghost,d)&&d==stop);
 s.start(g,1);pace.begin(s,g);
 assert(pace.previousTime()==second&&pace.pose(28,ghost,d)&&d>stop);
 // The most recent finish wins, even if it is slower than the best.
 drive(100,true);drive(600,false);drive(60*60,true);
 assert(s.finish>0&&s.elapsed>second&&pace.previousTime()==second);
 float third=s.elapsed;
 s.start(g,1);pace.begin(s,g);
 assert(pace.previousTime()==third);
}

void edgeCases(){
 Pace pace;Stage s;Game g,ghost;
 float d=0;
 pace.begin(s,g);assert(!pace.pose(0,ghost,d));
 g.model=16;s.start(g,0);pace.begin(s,g);assert(!pace.pose(0,ghost,d));
 g.model=0;s.start(g,0);
 g.angle=RoadPi-.04f;pace.begin(s,g);
 s.progress=4;s.elapsed=1;g.angle=-RoadPi+.04f;g.speed=4;g.meters=4;
 pace.sample(s,g);
 s.progress=s.length;s.elapsed=s.finish=200;pace.sample(s,g);
 s.start(g,0);pace.begin(s,g);
 assert(pace.pose(.5f,ghost,d)&&d==2);
 assert(std::abs(std::abs(ghost.angle)-RoadPi)<.001f);
 // Many slow samples force compaction. Start and finish must survive.
 g.speed=.5f;
 for(int i=1;i<=8000;i++){
  s.elapsed=i*.2f;s.progress=i*.1f;g.z=-48+s.progress;g.meters=s.progress;
  if(i==8000)s.finish=s.elapsed;
  pace.sample(s,g);
 }
 s.start(g,0);pace.begin(s,g);
 assert(pace.previousTime()==1600);
 for(int t=0;t<=1600;t++){
  assert(pace.pose(float(t),ghost,d));
  assert(std::abs(d-.5f*t)<.001f);
 }
}
}
int main(){
 std::setbuf(stdout,nullptr);
 stopAndReplace();edgeCases();
 Pace pace;
 float saved[3][16];
 for(int id=0;id<3;id++)for(int car=0;car<16;car++)
  saved[id][car]=race(pace,id,car,30<<(car%3));
 for(int car=15;car>=0;car--)for(int id=2;id>=0;id--){
  Stage s;Game g;g.model=car;s.start(g,id);pace.begin(s,g);
  assert(pace.previousTime()==saved[id][car]);
 }
 std::printf("Pace: 48 course/model slots, %d poses at 30/60/120 Hz. Peak errors: %.3f m position, %.3f m progress, %.3f rad yaw, %.3f m wheel travel.\n",
             compared,worstPath,worstDistance,worstYaw,worstTrip);
 assert(worstPath<.25f&&worstDistance<.25f&&worstYaw<.1f&&worstTrip<.25f);
}
