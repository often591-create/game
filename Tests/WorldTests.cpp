// g++ -std=c++17 -O2 -ISource/NeonDrive Tests/WorldTests.cpp -o WorldTests
#include "World.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <limits>
using namespace ND;

namespace {
// Include the four real neighbouring edge tiles on each side of home;
// their topology may be different from the opposite edge of the map.
std::vector<Batch> roads(408*408);
int checked=0;
int idx(int ix,int iz){return (ix+204)*408+iz+204;}
bool onDeck(float x,float z){
 int tx=int(std::floor(x/Tile)),tz=int(std::floor(z/Tile));
 for(int ix=tx-1;ix<=tx+1;ix++)
  for(int iz=tz-1;iz<=tz+1;iz++){
   for(const auto& b:roads[idx(ix,iz)]){
    float c=std::cos(b.rot),s=std::sin(b.rot);
    float dx=x-b.x,dz=z-b.z;
    float u=dx*c-dz*s,v=dx*s+dz*c;
    if(std::abs(u)<=b.w*.5f+.004f&&std::abs(v)<=b.d*.5f+.004f)return true;
   }
  }
 return false;
}
void verify(float x,float z){
 if(!drivable(x,z)||!onDeck(x,z)){
  std::fprintf(stderr,"Unavailable driving strip at %.3f, %.3f (drivable %d, road %d)\n",x,z,int(drivable(x,z)),int(onDeck(x,z)));
  std::abort();
 }
 checked++;
}
void geometry(){
 int total[3]={},maxCount[3]={},region[9]={};
 Batch b;
 for(int i=-200;i<200;i++)for(int j=-200;j<200;j++){
  region[int(WorldDetail::region(Tile*i+125,Tile*j+125))]++;
  for(int lod=0;lod<3;lod++){
   generateTile(b,i,j,lod);
   assert(!b.empty()&&int(b.size())<=(lod==2?28:lod==1?130:430));
   total[lod]+=int(b.size());
   maxCount[lod]=std::max(maxCount[lod],int(b.size()));
   int n=0;
   for(const auto& obj:b){
    assert(obj.w>0&&obj.h>0&&obj.d>0&&std::isfinite(obj.x+obj.y+obj.z+obj.w+obj.h+obj.d+obj.rot+obj.slope));
    if(obj.kind==2||obj.kind==10||obj.kind==11){
     assert(std::abs(obj.y+.5f*obj.h)<.002f);
     auto& list=roads[idx(i,j)];
     if(!lod)list.push_back(obj);
     else{
      assert(n<int(list.size()));
      const auto& other=list[n];
      assert(obj.kind==other.kind&&obj.x==other.x&&obj.z==other.z&&obj.w==other.w&&obj.d==other.d&&obj.rot==other.rot);
     }
     ++n;
    }
   }
   assert(n==int(roads[idx(i,j)].size()));
  }
 }
 for(auto value:region)assert(value>0);
 for(int i=-204;i<204;i++)for(int j=-204;j<204;j++){
  int rx=i< -200?-1:i>=200?1:0,rz=j< -200?-1:j>=200?1:0;
  if(!rx&&!rz)continue;
  generateTile(b,i-rx*400,j-rz*400,2,rx,rz);
  for(auto obj:b)if(obj.kind==2||obj.kind==10||obj.kind==11){
   obj.x+=rx*100000;obj.z+=rz*100000;
   roads[idx(i,j)].push_back(obj);
  }
 }
 for(int lod=0;lod<3;lod++)std::printf("LOD %d across 160000 cells: mean %.2f, max %d primitives\n",lod,total[lod]/160000.f,maxCount[lod]);
 generateTile(b,200,0,0);assert(b.empty());
 generateTile(b,-201,0,0);assert(b.empty());
}
void networks(){
 for(int n=-50000;n<=50000;n+=1250)for(int u=-50000;u<=50000;u+=37){
  verify(float(n),float(u));verify(float(u),float(n));
 }
 for(int s:{-1,1})for(int u=-43750;u<=43750;u++){
  verify(43750.f*s+s*9,u);verify(u,43750.f*s+s*9);
 }
 for(const auto& city:WorldDetail::cities)
  for(float d=-city.r;d<=city.r;d+=250)
   for(float e=-city.r;e<=city.r;e+=19){
    verify(city.x+d,city.z+e);verify(city.x+e,city.z+d);
   }
 int routes=0;
 for(int x=-50000;x<=-20000;x+=5000)for(int z=-50000;z<50000;z+=5000){
  if(x==-25000&&z==20000)continue;
  routes++;
  for(int k=0;k<4;k++)for(int side:{-1,0,1}){
   for(int u=(k==0||k==3?0:250);u<=1000;u+=5)verify(x+u,z+(k+1)*250+side*9.f);
   if(k==3)continue;
   for(int i=0;i<=512;i++){
    float a=3.14159265f*i/512,rad=125.f+side*8.99f;
    float xx=x+(k==1?250.f:1000.f)+(k==1?-1:1)*rad*std::sin(a),zz=z+375+250*k-rad*std::cos(a);
    verify(xx,zz);
    float offset,angle,w;
    roadAt(xx,zz,offset,angle,w);
    float expected=(k==1?-1:1)*(WorldDetail::halfPi-a);
    assert(std::abs(angle-expected)<.001f&&std::abs(offset-side*(k==1?-8.99f:8.99f))<.01f);
   }
  }
 }
 assert(routes==139);
 Rng r{707u};
 for(int i=0;i<500000;i++){
  float x=100000*r.next()-50000,z=100000*r.next()-50000,d,angle,w;
  roadAt(x,z,d,angle,w);
  assert(w==10&&std::abs(d)<=625);
  verify(x-d*std::cos(angle),z+d*std::sin(angle));
 }
 assert(drivable(50001,0)&&drivable(0,-50001)&&!drivable(11,121));
 for(int s:{-1,1})for(int d=-500;d<=500;d++){
  for(int n=-50000;n<=50000;n+=1250){
   verify(n+8.99f,s*50000+d);verify(s*50000+d,n-8.99f);
  }
  verify(s*50000+8.99f,d);verify(d,s*50000-8.99f);
 }
 // Eastbound across the western seam, the home passes begin immediately.
 // In the opposite direction the neighbouring province has no border pass.
 assert(drivable(50500,250,-1,0)&&drivable(50500,-49750,-1,0));
 assert(!drivable(50500,250)&&!drivable(50500,-49750)&&!drivable(-49500,50250));
 assert(!onDeck(50500,250)&&!onDeck(50500,-49750)&&!onDeck(-49500,50250));
 verify(-49500,250);verify(-49500,-49750);
 assert(WorldDetail::switchback(50000,0,-1,0)&&!WorldDetail::switchback(50000,0,0,0));
 std::printf("%d checks of physics and rendered-road alignment across 139 switchback routes, four cities, highways and outer loop passed.\n",checked);
}
bool equal(const Box& a,const Box& b){
 return a.x==b.x&&a.y==b.y&&a.z==b.z&&a.w==b.w&&a.h==b.h&&a.d==b.d&&
        a.rgb==b.rgb&&a.kind==b.kind&&a.rot==b.rot&&a.slope==b.slope;
}
bool same(const Batch& a,const Batch& b){
 return a.size()==b.size()&&std::equal(a.begin(),a.end(),b.begin(),equal);
}
void validatePlan(int64_t x,int64_t z){
 using namespace WorldDetail;
 const Plan plan(x,z);
 assert(plan.cityCount==8);
 assert(plan.hasPass(plan.passX,plan.passZ));
 assert(plan.cityAt(35000,0)<0&&plan.cityAt(0,-22500)<0&&plan.cityAt(43750,-43750)<0);
 for(int i=0;i<8;i++){
  auto city=plan.cities[i];
  assert(std::fmod(city.x,pitch)==0&&std::fmod(city.z,pitch)==0&&std::fmod(city.r,pitch)==0);
  assert(city.r>=pitch&&std::abs(city.x)+city.r<50000-pitch&&std::abs(city.z)+city.r<50000-pitch);
  assert(i<4||city.r==pitch);
  assert(district(city.x,city.z,x,z)==i&&region(city.x,city.z,x,z)==Region(i%4));
  for(int j=0;j<i;j++){
   auto p=plan.cities[j];
   assert(std::abs(p.x-city.x)>p.r+city.r||std::abs(p.z-city.z)>p.r+city.r);
  }
  for(int s:{-1,1}){
   assert(drivable(city.x+250,city.z+city.r*s*.5f,x,z));
   assert(drivable(city.x+city.r*s*.5f,city.z-250,x,z));
  }
 }
 for(int i=-50000;i<=-20000;i+=5000)for(int j=-50000;j<50000;j+=5000){
  bool pass=plan.hasPass(i,j);
  assert(switchback(i,j,x,z)==pass);
  if(pass){
   assert(i>=-45000&&j>=-45000&&plan.cityAt(i+625,j+625)<0);
   assert(drivable(i+1125,j+375,x,z)&&drivable(i+125,j+625,x,z));
   assert(drivable(i+500,j+250,x,z)&&drivable(i+500,j+1000,x,z));
  }else if(plan.cityAt(i+625,j+625)<0)assert(!drivable(i+500,j+250,x,z));
 }
}
void provinceDecks(int64_t x,int64_t z){
 // Exercise the rendered orientation and intersections in every new town.
 const WorldDetail::Plan plan(x,z);
 Batch b;
 for(auto& city:plan.cities){
  for(int i=int((city.x-city.r)/Tile);i<int((city.x+city.r)/Tile);i++)
   for(int j=int((city.z-city.r)/Tile);j<int((city.z+city.r)/Tile);j++){
    generateTile(b,i,j,2,x,z);
    assert(b[1].kind==2&&b[2].kind==10&&b[3].kind==11);
    assert(drivable(b[1].x,b[1].z,x,z)&&drivable(b[2].x,b[2].z,x,z));
   }
 }
 int corners=0;
 for(int i=-45000;i<=-20000;i+=5000)for(int j=-45000;j<50000;j+=5000){
  if(!plan.hasPass(i,j))continue;
  for(int k=0;k<3;k++){
   generateTile(b,i/250+(k==1?0:4),j/250+k+1,2,x,z);
   int arcs=0;
   for(auto& p:b)if(p.kind==2&&p.rot!=0){
    assert(drivable(p.x,p.z,x,z));
    arcs++;
   }
   assert(arcs==16);
   corners++;
  }
 }
 assert(corners>0);
}
void provinces(){
 constexpr int64_t large=INT64_C(1)<<47;
 const int64_t addresses[][2]={{0,1},{0,-1},{1,0},{-1,0},{0,1+large},{-large,0},
  {large,-large},{8937,65547},{std::numeric_limits<int64_t>::min(),std::numeric_limits<int64_t>::max()}};
 Batch first,other,revisited;
 std::vector<Batch> seen;
 std::vector<WorldDetail::Plan> plans;
 for(auto& region:addresses){
  int64_t x=region[0],z=region[1];
  validatePlan(x,z);provinceDecks(x,z);
  WorldDetail::Plan plan(x,z);
  for(auto& prev:plans){
   bool moved=false,changed=false;
   for(int i=0;i<8;i++)moved|=prev.cities[i].x!=plan.cities[i].x||prev.cities[i].z!=plan.cities[i].z;
   for(int i=0;i<7;i++)changed|=prev.passRows[i]!=plan.passRows[i];
   assert(moved&&changed);
  }
  plans.push_back(plan);
  generateTile(first,0,0,0,x,z);
  for(auto& prev:seen)assert(!same(first,prev));
  seen.push_back(first);
  int changed=0;
  for(int j=-200;j<200;j++)for(int i:{-200,-199,-80,-1,0,115,162,199})for(int lod=0;lod<3;lod++){
   generateTile(first,i,j,lod,x,z);
   generateTile(other,i,j,lod);
   generateTile(revisited,i,j,lod,x,z);
   assert(!first.empty()&&int(first.size())<=(lod==2?28:lod==1?130:430));
   assert(same(first,revisited));
   if(i==0&&lod==0&&!same(first,other))++changed;
   for(auto& obj:first){
    assert(obj.w>0&&obj.h>0&&obj.d>0&&std::isfinite(obj.x+obj.y+obj.z+obj.rot+obj.slope));
    if(obj.kind==2||obj.kind==10||obj.kind==11){
     assert(drivable(obj.x,obj.z,x,z));
    }
   }
  }
  assert(changed==400);
 }
 for(int i=1;i<=4096;i++)validatePlan(-371LL*i,127LL*i);
 std::printf("4105 province plans checked, 9 sampled layouts with distinct towns and mountain routes, 86400 deterministic tile/LOD revisits.\n");
}
}
int main(){
 geometry();networks();provinces();
}

