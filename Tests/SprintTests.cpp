#include "../Preview/Sprint.h"
#include "../Preview/Mesh.h"
#include <cassert>
#include <cstdio>
#include <limits>

using namespace ND;

namespace {
size_t checkGeometry(const Sprint& s){
 Batch batch;
 box(batch,20,10,0,1,1,1,0xaaaaaa);
 s.track(batch);
 assert(batch.size()>1&&batch.front().x==20);
 batch.erase(batch.begin());
 int lamps=0;bool start=false,finish=false;int squares=0;
 for(auto& b:batch){
  assert(b.w>0&&b.h>0&&b.d>0);
  float low=b.y-.5f*(b.h*std::abs(std::cos(b.slope))+b.d*std::abs(std::sin(b.slope)));
  if(low<4.95f&&b.y>.1f)assert(std::abs(b.x)-b.w*.5f>8.f);
  if(b.w>18&&b.kind==3&&b.y>5){
   start|=std::abs(b.z+48)<1;
   finish|=std::abs(b.z-352)<1;
  }
  if(b.rgb==(s.started?0x24ff91u:0xff234au)&&b.z< -48&&b.h>.5f)++lamps;
  if(std::abs(b.z-352)<1&&b.y>5&&b.w==.5f&&b.h==.5f)++squares;
 }
 assert(start&&finish&&lamps==5&&squares==30);
 std::vector<V> vertices;
 emit(batch,vertices);
 assert(!vertices.empty()&&vertices.size()<=11000);
 for(auto& v:vertices)assert(std::isfinite(v.x+v.y+v.z+v.nx+v.ny+v.nz));
 return vertices.size();
}
Sprint launch(int model,int hz){
 Game g;g.model=model;g.setTraffic(3);g.standstill();
 Sprint s;
 float dt=1.f/hz;
 s.tick(g,.25f,false,false);
 assert(!s.started&&!s.elapsed&&!s.split&&!s.finish&&!s.trap);
 for(int i=0;i<40*hz&&!s.finish;i++){
  double before=g.trip;
  float v0=g.speed;
  s.tick(g,dt,true,false);
  assert(s.started&&g.launchTest&&g.activeCount()==0);
  assert(g.trip>before&&std::abs(g.meters-g.z-48.f)<.001f);
  assert(g.x==2.f&&g.angle==0.f);
  if(s.finish>0){
   assert(before<400&&g.trip>=400&&g.meters<=400+g.profile().top*dt+1);
   assert(s.finish>=i*dt-.0001f&&s.finish<=(i+1)*dt+.0001f);
   // The slowest model can exhaust boost before the timing strip.
   assert(std::abs(s.trap-v0*3.6f)<20.f*dt*3.6f+.02f);
  }else assert(g.trip<400&&std::abs(s.elapsed-(i+1)*dt)<.0001f);
 }
 assert(s.finish>0&&s.elapsed==s.finish&&s.split>0&&s.split<s.finish&&s.trap>100);
 if(model>=12)assert(std::abs(s.split-g.profile().zero100)<.002f);
 Sprint result=s;
 for(int j=0;j<hz*14;j++){
  float v=g.speed;
  s.tick(g,dt,true,false);
  assert(g.speed>=0&&g.speed<=v&&s.split==result.split&&s.trap==result.trap);
  assert(s.finish==result.finish&&s.elapsed==result.elapsed);
 }
 assert(g.parked&&g.speed==0&&s.started&&g.trip>400);
 return s;
}
}
int main(){
 std::setbuf(stdout,nullptr);
 // Mesh.h includes this static helper for the city renderer.
 (void)&generateMesh;
 Sprint s;
 const size_t verts=checkGeometry(s);
 std::printf("Sprint mesh %zu vertices. Times measured from trajectory.\n",verts);
 std::puts("Model    0-100 s      400 m s    Trap km/h");
 Sprint original;
 for(int model=0;model<16;model++){
  auto a=launch(model,30),b=launch(model,60),c=launch(model,120),d=launch(model,91);
  for(auto& other:{a,b,d}){
   assert(std::abs(c.finish-other.finish)<.003f);
   assert(std::abs(c.split-other.split)<.002f);
   assert(std::abs(c.trap-other.trap)<.1f);
  }
  std::printf("  %2d      %6.3f      %7.3f       %5.1f\n",model,c.split,c.finish,c.trap);
  if(model==12)original=c;
 }
 assert(checkGeometry(original)==verts);
 Game g;g.reset();g.model=12;
 auto saved=g.z;
 s.tick(g,1,true,false);assert(g.z==saved&&!s.started);
 g.standstill();
 s.tick(g,std::numeric_limits<float>::quiet_NaN(),true,false);
 assert(g.trip==0&&!s.started);
 s.tick(g,1,true,false);assert(s.started&&s.elapsed==1);
 assert(checkGeometry(s)==verts);
 float speed=g.speed;
 s.tick(g,1,false,false);assert(g.speed<speed&&s.elapsed==2);
 for(int i=0;i<2400&&!s.finish;i++)s.tick(g,1.f/60,true,false);
 assert(s.split>original.split+.8f&&s.finish>original.finish+.8f);
 s=Sprint{};g.standstill();s.tick(g,.9f,true,false);s.tick(g,1.f,false,true);
 assert(s.started&&g.speed==0&&g.trip>0);
 s.tick(g,.5f,true,false);assert(g.speed>0&&s.elapsed>2);
 s.tick(g,4.f,false,true);
 assert(!s.started&&!s.elapsed&&!s.finish&&!s.split&&!s.trap&&g.launchTest);
 assert(g.speed==0&&g.trip==0&&g.model==12&&g.z==-48&&g.parked);
 std::puts("All 16 profiles, automatic braking, coast, retry and track checks passed.");
}
