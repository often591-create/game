// g++ -std=c++17 -O2 -ISource/NeonDrive -IPreview Tests/CarMeshTests.cpp -o CarMeshTests
#include "Traffic.h"
#include <cassert>
#include <cstdio>

using namespace ND;
int main(){
 std::vector<V> cars,decals;
 constexpr int cap[]={2900,630,195};
 int maximum[3]={},total=0;
 bool seen[6]{};
 for(int index=0;index<96;index++){
  int style=TrafficDetail::styleFor(index);seen[style]=true;
  Entity e{};
  e.x=49980;e.z=-49980;e.dir=index*.33f;e.type=0;
  for(int lod=0;lod<3;lod++)for(int dir:{-1,1})for(bool braking:{false,true}){
   e.speed=dir*(braking?.01f:35.f);e.braking=braking;
   e.target=index%3-1.f;
   cars.clear();
   trafficCar(e,index,cars,11.25f,lod);
   int n=int(cars.size());
   assert(n>0&&n%3==0&&n<=cap[lod]);
   maximum[lod]=std::max(n,maximum[lod]);
   bool lamp=false;
   for(const auto& p:cars){
    assert(std::isfinite(p.x+p.y+p.z+p.nx+p.ny+p.nz));
    assert(std::abs(p.nx*p.nx+p.ny*p.ny+p.nz*p.nz-1.f)<.0001f);
    assert(p.rgb<=0xffffff&&p.y>=0&&p.y<2.21f);
    assert(std::hypot(p.x-e.x,p.z-e.z)<2.7f);
    if(p.rgb==(braking?0xff3126u:0x340714u)){
     float forward=dir*((p.x-e.x)*std::sin(e.dir)+(p.z-e.z)*std::cos(e.dir));
     assert(forward< -1.8f);lamp=true;
    }
   }
   assert(lamp);
   decals.clear();trafficGlow(e,.91f,decals);
   assert(decals.size()==6);
   for(auto& v:decals)assert(v.rgb==(braking?0xff3119u:0x961d11u)&&v.kind==19&&v.nz==.91f);
   trafficGlow(e,.4f,decals,0x44ff8d);
   assert(decals.size()==12&&decals.back().rgb==0x44ff8d);
  }
 }
 for(bool ok:seen)assert(ok);
 cars.clear();decals.clear();
 for(int i=0;i<96;i++){
  Entity e{};e.type=0;e.braking=i%2;e.speed=2.f;e.dir=i*.21f;
  trafficCar(e,i,cars,2.25f,i<12?0:i<38?1:2);
  trafficGlow(e,.72f,decals);
 }
 assert(decals.size()==96*6);
 total=12*maximum[0]+26*maximum[1]+58*maximum[2];
 assert(total<=60000&&cars.size()<=size_t(total));
 std::printf("6 body styles. Max vertices by LOD %d/%d/%d. 96 cars: %zu, worst case %d, plus %zu for light decals.\n",
             maximum[0],maximum[1],maximum[2],cars.size(),total,decals.size());
}

