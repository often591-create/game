// g++ -std=c++17 -O2 -ISource/NeonDrive -IPreview Tests/StageTests.cpp -o StageTests
#include "Stage.h"
#include "../Preview/Mesh.h"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace ND;
namespace {
constexpr float lengths[]={800.f,1600.f,4578.097245f};
constexpr float times[]={22,18,6};
constexpr int gates[]={6,8,16};
int windows=0,runs=0;
size_t peak=0;
void closeEnough(double a,double b,double error=.002){assert(std::abs(a-b)<error);}
void geometry(const Stage& race){
 Batch objects;
 box(objects,0,0,0,1,1,1,0xbeef);
 race.track(objects);
 assert(objects.front().rgb==0xbeef&&objects.size()<=181);
 objects.erase(objects.begin());
 assert(!objects.empty());
 peak=std::max(peak,objects.size());++windows;
 int strips=0;
 for(const Box& b:objects){
  assert(std::isfinite(b.x+b.y+b.z+b.w+b.h+b.d+b.rot+b.slope));
  assert(b.w>0&&b.h>0&&b.d>0);
  float lateral,heading,half;
  roadAt(b.x,b.z,lateral,heading,half);
  if(b.y<5&&b.y>.1f&&b.kind!=3){
   // At the city timing strip a side road is even closer to a gantry
   // post, so take its offset from the racing line instead.
   float side=race.id==0?b.x:race.id==1?-b.z:lateral;
   assert(std::abs(side)-b.w*.5f>=8.8f);
  }
  if(b.kind==3&&b.w==2*Stage::tolerance&&b.y<.05f){
   ++strips;
   closeEnough(std::abs(lateral),Stage::lane,.01);
   closeEnough(rad(b.rot-heading),0,.001);
   assert(drivable(b.x,b.z));
  }
 }
 if(race.nextLane()!=0)assert(strips>0);
 std::vector<V> mesh;
 emit(objects,mesh);
 assert(mesh.size()==36*objects.size());
 for(auto& v:mesh)assert(std::isfinite(v.x+v.y+v.z+v.nx+v.ny+v.nz));
}

enum Policy{Straight,Inside,Outside,Full,Release,Feather,Weave};
struct Result {float elapsed,finish,trap;double trip;};
Result run(int course,int model,Policy mode,int hz=60,bool inspect=false){
 ++runs;
 Stage race;
 Game g;
 g.model=model;
 g.teleport(2,0,0,19,37);g.setTraffic(3);g.over=true;g.cruise=false;
 race.start(g,course);
 assert(race.id==course&&race.count()==gates[course]);
 closeEnough(race.length,lengths[course]);
 assert(g.regionX==0&&g.regionZ==0&&g.model==model);
 assert(g.cruise&&g.launchTest&&g.parked&&!g.over&&!g.activeCount()&&!g.speed);
 assert(g.hour==times[course]&&!g.autoTime&&g.offset==2);
 assert(race.nextLane()==-Stage::lane);
 auto startX=g.sx,startZ=g.sz;
 race.tick(g,3.f,1,false,false);
 race.tick(g,2.f,1,true,true);
 race.tick(g,std::numeric_limits<float>::quiet_NaN(),0,true,false);
 assert(g.sx==startX&&g.sz==startZ&&!race.progress&&!race.elapsed&&!g.speed);
 if(inspect)geometry(race);
 int resolved=0;
 float dt=1.f/hz;
 for(int i=0;i<hz*180&&race.finish==0;i++){
  float before=race.progress;
  float remain=race.nextDistance();
  float dir=race.nextLane()<0?-1.f:race.nextLane()>0?1.f:0.f;
  float steer=0;
  if(mode==Inside)steer=-1;
  if(mode==Outside)steer=1;
  if(mode==Full)steer=dir;
  if(mode==Weave)steer=std::sin(i*dt*2.7f);
  if(mode==Release&&dir*g.offset<2.f)steer=dir;
  if(mode==Feather&&dir!=0)steer=sat((dir*2.f-g.offset)*.35f-g.vx*.08f,-1.f,1.f);
  race.tick(g,dt,steer,true,false);
  assert(!g.activeCount()&&g.launchTest&&!g.over&&!g.turn&&!g.radius);
  assert(g.speed>=0&&std::abs(g.offset)<7.71&&g.hour==times[course]);
  assert(drivable(g.x,g.z)&&race.progress>=before&&race.progress<=race.length);
  assert(race.nextDistance()>=0&&race.nextDistance()<=race.length-race.progress+.001f);
  int total=race.passed+race.missed;
  if(total!=resolved){
   assert(total==resolved+1);
   assert(race.progress+.001f>=before+remain);
   assert(race.nextLane()==(total==race.count()?0:-dir*Stage::lane));
   resolved=total;
   if(inspect)geometry(race);
  }
  if(inspect&&i%(hz/2)==0)geometry(race);
 }
 assert(race.finish>0&&race.progress==race.length&&resolved==race.count());
 assert(!race.nextDistance()&&!race.nextLane()&&g.parked&&!g.speed&&race.trap>100);
 closeEnough(race.finish,race.elapsed+2.*race.missed);
 if(mode==Straight||mode==Inside||mode==Outside)assert(race.passed*2==race.count());
 if(mode==Release||mode==Feather||(mode==Full&&model>=12))assert(race.passed==race.count());
 if(course==0)closeEnough(g.sz,752.);
 if(course==1)closeEnough(g.sx,36650.);
 if(course==2){
  closeEnough(g.sx,-29950.);
  closeEnough(g.sz,1000.+g.offset);
  if(mode==Inside)assert(g.trip<race.length-23.);
  if(mode==Outside)assert(g.trip>race.length+23.);
 }
 if(inspect)geometry(race);
 Result r{race.elapsed,race.finish,race.trap,g.trip};
 double x=g.sx,z=g.sz;
 race.tick(g,8.f,-1,true,false);
 assert(g.sx==x&&g.sz==z&&race.elapsed==r.elapsed&&race.trap==r.trap&&race.finish==r.finish);
 race.start(g,course);
 assert(!race.elapsed&&!race.finish&&!race.progress&&!race.trap&&!race.passed&&!race.missed);
 assert(g.sx==startX&&g.sz==startZ&&!g.speed&&g.model==model);
 return r;
}
void boundaries(){
 Stage s;Game g;
 Batch batch;
 s.track(batch);s.tick(g,1,1,true,false);
 assert(s.id==-1&&!s.count()&&!s.nextLane()&&!s.nextDistance()&&batch.empty());
 s.start(g,-1);s.start(g,3);assert(s.id==-1&&!g.launchTest);
 // Sample a leftward lane change twice, just before and after the inner
 // edge. The end of both integration steps is inside the gate.
 for(float approach:{.04f,.47f}){
  s.start(g,0);
  g.sx=g.x=g.offset=-1.222f;
  g.sz=g.z=52.f-approach;
  s.tick(g,1.e-5f,0,true,false);
  g.vx=-12;g.speed=120;
  s.tick(g,1.f/240,-1,true,false);
  assert(g.offset< -1.25f&&s.passed+ s.missed==1);
  assert(s.passed==(approach>.2f));
 }
 // A held brake never reverses or resets a running time trial.
 s.start(g,1);
 s.tick(g,2,0,true,false);s.tick(g,4,1,false,true);
 assert(!g.speed&&g.parked&&s.progress>0);
 float stopped=s.progress;
 s.tick(g,6,-1,false,true);
 closeEnough(s.elapsed,12);assert(!g.speed&&s.progress==stopped);
 s.tick(g,1,0,true,false);assert(s.progress>stopped&&g.speed>0);
}
}
int main(){
 (void)&generateMesh;
 std::setbuf(stdout,nullptr);
 boundaries();
 for(int course=0;course<3;course++){
  std::printf("Course %d, %.3f m, %d gates\n",course,lengths[course],gates[course]);
  for(int model=0;model<16;model++){
   auto clean=run(course,model,Release,60,model==15);
   auto straight=run(course,model,Straight);
   if(course==2){
    for(auto policy:{Inside,Outside,Weave})run(course,model,policy);
   }
   if(model<12)continue;
   for(int hz:{30,91,120}){
    auto b=run(course,model,Straight,hz);
    closeEnough(straight.finish,b.finish,.025);
    closeEnough(straight.trap,b.trap,.2);
   }
   auto held=run(course,model,Full);
   auto feather=run(course,model,Feather);
   std::printf("  ID %d clean runs, full %.3f / release %.3f / feather %.3f @ %.2f km/h\n",
               model,held.finish,clean.finish,feather.finish,feather.trap);
  }
 }
 std::printf("%d completed runs. %d gate mesh samples, peak %zu boxes.\n",runs,windows,peak);
}
