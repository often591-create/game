// The landmarks of the whole country: the list, every shape, and that each stands in
// its place, clear of the streets. The streamed world is in WorldMapTests.cpp.
//   SightsTests [number:city.bin ...]   also checks hand-made cities that were fetched (see index5.txt).
#include "../Preview/Mesh.h"
#include "../Preview/Skyline.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>
using namespace ND;
static int failed=0;
#define CHECK(x) do{if(!(x)){std::printf("FAILED line %d: %s\n",__LINE__,#x);failed++;}}while(0)
static void city(int id,const char* path,size_t least){
 std::ifstream f(path,std::ios::binary);std::vector<uint8_t> d((std::istreambuf_iterator<char>(f)),{});Real::City plain,c;plain.plain=true;float p[10]={0,0,3000};
 for(auto* q:{&plain,&c})if(id)q->settle(id,p,10);else q->settle(0,nullptr,0);
 CHECK(plain.load(d.data(),d.size()));const auto t=std::chrono::steady_clock::now();CHECK(c.load(d.data(),d.size()));const double took=std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count();if(!c.ready)return;
 size_t n=0,tilted=0;for(const auto& b:c.buildings)if(b.placed()){n++;
  float lo=1e9f;for(int i=0;i<4;i++){const auto& a=c.corners[b.corner+i];const auto& e=c.corners[b.corner+(i+1)%4];for(int k=0;k<8;k++){const float x=a[0]+(e[0]-a[0])*k/8,z=a[1]+(e[1]-a[1])*k/8;lo=std::min(lo,c.terrain(x,z));
    for(const auto& s:c.segs[c.bucket(x,z)]){const auto& q=c.edges[s.edge];if(q.tunnel())continue;const auto& u=c.at(q,s.k);const auto& v=c.at(q,s.k+1);const float vx=v.x-u.x,vz=v.z-u.z,w=sat(((x-u.x)*vx+(z-u.z)*vz)/std::max(1e-4f,vx*vx+vz*vz));if(std::hypot(x-u.x-w*vx,z-u.z-w*vz)<q.width*.5f)tilted++;}}}
  CHECK(b.front-.5f-9.f<lo);} // No gap under it.
 std::printf("city %d: %zu landmarks put in, %zu points in a street, read in %.2f s\n",id,n,tilted,took);CHECK(n>=least);CHECK(tilted==0);
}
int main(int argc,char** argv){
 using namespace Sights;CHECK(Count>=75);
 for(size_t i=0;i<Count;i++){const auto& q=List[i];const bool ok=q.lon>73&&q.lon<146.5&&q.lat>17.5&&q.lat<54&&q.kind>0&&q.kind<=Newest&&q.halfW>.5f&&q.halfW<260&&q.halfD>.5f&&q.halfD<260&&q.height>5&&q.height<700&&q.turn>=0&&q.turn<=360&&q.clear>0&&q.clear<400&&q.name&&*q.name;
  if(!ok)std::printf("row %zu %s\n",i,q.name);CHECK(ok);
  for(size_t k=0;k<i;k++){const auto& o=List[k];const double x=(q.lon-o.lon)*111320*std::cos(q.lat*.01745329),z=(q.lat-o.lat)*110860;const bool clash=std::hypot(x,z)<.8*(std::min(q.halfW,q.halfD)+std::min(o.halfW,o.halfD));if(clash)std::printf("%s and %s share a place\n",q.name,o.name);CHECK(!clash);}
  for(int lod:{0,1,2}){std::vector<V> v;Real::Painter p{v,0,0};const float w=q.halfW*2,d=q.halfD*2,h=q.height*1.3f;Real::landmark(p,q.kind,0,0,0,w,d,0,h,lod);const float all=std::max(w,d);
   bool fine=v.size()>=(lod==2?size_t(36):size_t(100))&&v.size()%3==0&&v.size()<(lod==2?size_t(5400):size_t(13000));size_t in=0;for(const auto& a:v){fine=fine&&std::isfinite(a.x+a.y+a.z+a.nx+a.ny+a.nz)&&a.y<h*1.06f+2;if(q.kind>20)in+=std::abs(a.x)>w*1.3f||std::abs(a.z)>d*1.3f+2;else in+=std::hypot(a.x,a.z)>all*3.5f;}
   if(!fine||in)std::printf("%s kind %d lod %d: %zu vertices, %zu too far out\n",q.name,q.kind,lod,v.size(),in);CHECK(fine&&!in);}}
 // A house of a file is never taken for one of these, whatever its seed.
 {Real::Building b{};b.corners=4;b.tris=6;b.seed=Real::Building::mark(45);CHECK(!b.placed());b.tris=0;CHECK(b.placed()==45&&b.style()==45);b.seed=Real::Building::mark(3);CHECK(b.style()==3);}
 // One in the middle of a street steps aside; one between two that leave no room is left out.
 {Spot s{0,0,0,12,12,40,0,20};std::vector<Street> q{{-300,2,300,2,6}};CHECK(settle(s,q)&&std::hypot(s.x,s.z)<=Shift+.1f&&!s.meets(-300,2,300,2,6));q.clear();for(int i=-9;i<=9;i++)q.push_back({-300,i*8.f,300,i*8.f,4});s=Spot{0,0,0,12,12,40,0,20};CHECK(!settle(s,q));}
 city(0,"Preview/assets/yuzhong.bin",0);for(int i=1;i<argc;i++){const std::string s=argv[i];const size_t k=s.find(':');if(k!=std::string::npos)city(atoi(s.c_str()),s.c_str()+k+1,0);}
 if(failed){std::printf("%d failures\n",failed);return 1;}std::printf("Landmark tests passed: %zu in the list\n",Count);return 0;
}
