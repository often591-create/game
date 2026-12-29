#include <fstream>
#include <iterator>
#include <string>
// g++ -std=c++17 -O2 -pthread -ISource/NeonDrive Tests/DrawPlanTests.cpp -o Preview/build/DrawPlanTests
#include "../Preview/DrawPlan.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <limits>
#include <random>

using Plan=ND::DrawPlan;
using Camera=Plan::Camera;
using Command=Plan::Command;

namespace {

// Mirror GLSL bitfieldExtract on a signed 32-bit InstanceIndex.
float translate(uint32_t code){
 const int n=int(code&255u);
 return float(n>=128?n-256:n)*250.f;
}
void compare(const Stream::Set& live,const Camera& c,const std::vector<Command>& output){
 // Original camera-space culling and stream-order direct draws.
 size_t emitted=0;
 float margin=180.f*sqrtf(1.f+c.tanFov*c.tanFov);
 for(const auto& t:live.chunks){
  float dx=live.dx(t)+125-c.x,dz=live.dz(t)+125-c.z;
  float ahead=dx*c.sa+dz*c.ca,side=dx*c.ca-dz*c.sa;
  if(ahead< -231||std::abs(side)>ahead*c.tanFov+margin+52||dx*dx+dz*dz>1160.f*1160.f)continue;
  assert(emitted<output.size());
  auto cmd=output[emitted++];
  assert(cmd.vertexCount==t.count&&cmd.instanceCount==1&&cmd.firstVertex==t.offset());
  assert(cmd.firstVertex+cmd.vertexCount<=Stream::allVertices);
  assert(translate(cmd.firstInstance)==live.dx(t));
  assert(translate(cmd.firstInstance>>8)==live.dz(t));
 }
 assert(output.size()==emitted);
}
}

int main(){
 // Three places unpack the tile numbers. When the compute shader lagged behind,
 // whole blocks vanished from busy views.
 for(const char* name:{"Preview/city.comp","Preview/street.vert"}){std::ifstream in(name);std::string text((std::istreambuf_iterator<char>(in)),{});
  assert(text.find(",0,8)")!=std::string::npos&&text.find(",8,8)")!=std::string::npos&&text.find(",4,4)")==std::string::npos);}
 {std::ifstream in("Preview/city.comp");std::string text((std::istreambuf_iterator<char>(in)),{});
  assert(text.find("wide?-531.:-231.")!=std::string::npos&&text.find("wide?2400.*2400.:1160.*1160.")!=std::string::npos);}
 {ND::DrawPlan::Camera c{0,0,0,1,1.3f};auto wide=[&]{return c.margin()*c.margin()>90000.f*(1.f+c.tanFov*c.tanFov);};assert(!wide());ND::DrawPlan::Camera::reach=480.f;assert(wide());ND::DrawPlan::Camera::reach=180.f;}

 Plan plan;
 std::array<Command,2*Plan::capacity> mapped{};
 Stream::Set live;
 std::mt19937 random(1024);
 int frames=0;
 uint64_t calls=0,submissions=0,dispatches=0;
 auto check=[&](Camera c){
  const unsigned slot=frames%2;
  const auto before=mapped;
  Plan::Push push{};
  if(plan.prepareGpu(slot,c,mapped.data(),push)){
   ++dispatches;
   assert(push.count==live.chunks.size()&&push.first==slot*Plan::capacity);
   // Model the exact per-command writes performed by city.comp.
   for(uint32_t i=0;i<push.count;i++){
    auto& cmd=mapped[push.first+i];
    const float dx=translate(cmd.firstInstance)+125.f-push.camera.x;
    const float dz=translate(cmd.firstInstance>>8)+125.f-push.camera.z;
    const float ahead=dx*push.camera.sa+dz*push.camera.ca;
    const float side=dx*push.camera.ca-dz*push.camera.sa;
    const float limit=ahead*push.camera.tanFov+push.margin+52.f;
    cmd.instanceCount=(ahead< -231.f||std::abs(side)>limit||dx*dx+dz*dz>1160.f*1160.f)?0u:1u;
   }
  }
  const auto other=(1-slot)*Plan::capacity;
  assert(!std::memcmp(before.data()+other,mapped.data()+other,Plan::capacity*sizeof(Command)));
  std::vector<Command> visible;
  for(uint32_t i=0;i<plan.total();++i){
   const auto& cmd=mapped[slot*Plan::capacity+i];
   assert(cmd.firstVertex==live.chunks[i].offset()&&cmd.vertexCount==live.chunks[i].count);
   if(cmd.instanceCount)visible.push_back(cmd);
  }
  compare(live,c,visible);
  plan.prepare(c);
  compare(live,c,{plan.data(),plan.data()+plan.count()});
  calls+=plan.count();
  submissions+=plan.total()>0;
  ++frames;
 };
 check({0,0,0,1,1});
 for(int64_t region:{int64_t(0),int64_t(9007199254741073LL),
                     std::numeric_limits<int64_t>::max(),std::numeric_limits<int64_t>::min()}){
  for(int x:{-200,-199,0,198,199,200})for(int z:{-201,-200,0,199,200}){
   live=Stream::layout(x,z,live,region,region);
   for(auto& t:live.chunks)t.count=3*(1+random()%(Stream::tileVerts(t.lod)/3));
   plan.reset(live);
   // Identical cameras across commits still have to see the new offsets and counts.
   Camera still{125,125,0,1,1.3f};
   check(still);
   const auto gen=plan.generation();
   check(still);
   const auto cached=dispatches;
   check(still);
   check(still);
   assert(dispatches==cached);
   still.x+=.001f;
   check(still);
   assert(plan.generation()==gen&&dispatches==cached+1);
   // Frustum and distance cutoffs use strict comparisons.
   check({125,125+231,0,1,1});
   check({125,125-1160,0,1,1});
   check({125,125-1160.01f,0,1,1});
   check({125-180.f*sqrtf(2.f)-52.f,125,0,1,1});
   check({20000,20000,1,0,2});
   for(int k=0;k<80;k++){
    const float angle=(random()%62832)*.0001f;
    check({float(random()%640)-195.f,float(random()%640)-195.f,
           std::sin(angle),std::cos(angle),.14f+(random()%380)*.01f});
   }
   check({125,125,0,1,1.3f});
  }
 }
 assert(calls>submissions*10&&dispatches<submissions);
 std::printf("%d views match original draw order, vertex ranges and translations. "
             "%llu direct calls / %llu multi-draw calls, %llu dispatches (CPU model).\n",
             frames,(unsigned long long)calls,(unsigned long long)submissions,(unsigned long long)dispatches);
}
