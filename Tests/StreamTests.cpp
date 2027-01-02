// g++ -std=c++17 -O2 -pthread -ISource/NeonDrive Tests/StreamTests.cpp -o stream
#include "../Preview/Mesh.h"
#include <cassert>
#include <atomic>
#include <cstdio>
#include <thread>
#include <cstring>
using namespace Stream;
using namespace ND;
static void budgets(){
 std::vector<V> v;
 for(int l=0;l<3;l++){
  size_t peak=0;
  // Near tiles carry close-up trees now, so every sixth of them has to do.
  for(int x=-200;x<200;x+=l?1:3)for(int z=-200;z<200;z+=l?1:2){
   generateMesh({x,z,l},v);
   if(v.size()>size_t(tileVerts(l))){
    std::fprintf(stderr,"Exceeded slot %d %d lod %d with %zu vertices\n",x,z,l,v.size());
    std::abort();
   }
   assert(!v.empty()&&v.size()%3==0);
   peak=std::max(v.size(),peak);
   for(auto& p:v)assert(std::isfinite(p.x+p.y+p.z+p.nx+p.ny+p.nz));
  }
  std::printf("LOD %d peak %zu / %d vertices, 160000 cells\n",l,peak,tileVerts(l));fflush(stdout);
 }
}
// Faster than tiles can be made: nothing may be made while the picture waits, what is
// missing is filled in, and a fast car that stops has everything again.
static std::atomic<int> here{0};static std::thread::id drawing;
static void small(const TileRef& t,std::vector<V>& v){if(std::this_thread::get_id()==drawing)here++;v.assign(3,V{float(t.x),0,float(t.z),0,0,1,0,0});}
static void outrun(){
 drawing=std::this_thread::get_id();
 for(float step:{5.f,40.f,80.f,150.f,300.f,900.f})for(bool wanted:{true,false}){
  Cache<V> c{small};std::array<std::pair<int,int>,base[3]> laid{};std::array<int,base[3]> lod{};lod.fill(-1);
  auto tick=[&](float x,bool jump,bool seen){
   c.advance(x,0,step*60,1.5707963f,jump,[&](const TileRef& r,const std::vector<V>& v){laid[r.slot]={int(v[0].x),int(v[0].z)};lod[r.slot]=r.lod;},0,0,!jump,seen);
   int missing=0;bool used[base[3]]={};
   for(const auto& t:c.live.chunks){assert(!used[t.slot]);used[t.slot]=true;if(!t.count){missing++;continue;}assert(laid[t.slot]==std::make_pair(t.x,t.z)&&lod[t.slot]==t.lod);}
   assert(c.live.chunks.size()==81&&std::abs(c.live.localX(0)-grid(x))<=1);
   return missing;};
  float x=0;tick(x,true,true);assert(here==81);here=0;int most=0;
  for(int i=0;i<240;i++){x+=step;most=std::max(most,tick(x,false,wanted));std::this_thread::sleep_for(std::chrono::milliseconds(1));}
  assert(here==0);
  int rounds=0;const auto since=std::chrono::steady_clock::now(); // By the clock: some systems make nothing of a very short wait.
  while(tick(x,false,true)){rounds++;assert(std::chrono::steady_clock::now()-since<std::chrono::seconds(20));std::this_thread::sleep_for(std::chrono::milliseconds(1));}
  assert(here==0);std::printf("step %.0f seen %d: at most %d tiles missing, whole again after %d frames\n",step,wanted,most,rounds);
  if(step<10&&wanted)assert(most==0);
  c.quiet();here=0;
 }
}
int main(){
 outrun();
 static_assert(width==Tile);
 std::printf("vertex allocation %.2f MiB, including staging and dynamic vertices\n",size_t(allVertices)*sizeof(V)/1048576.);
 Cache<V> cache{generateMesh};
 int peak=0,commit=0,writes=0;
 TileRef stored[base[3]]{};
 auto tick=[&](float x,float z,float speed,float angle,bool jump,int64_t rx=0,int64_t rz=0){
  int detail=0;
  bool swapped=cache.advance(x,z,speed,angle,jump,[&](const TileRef& ref,const std::vector<V>& vertices){
   for(const auto& old:cache.live.chunks)assert(ref.slot!=old.slot);
   assert(ref.offset()+ref.count<=allVertices&&(ref.lod?ref.offset()>=uint32_t(readable):ref.offset()+ref.count<=mobileStart)&&ref.count==shared(vertices,0)&&ref.count<=uint32_t(ref.lod?tileVerts(ref.lod):tracedVerts)&&ref.offset()+vertices.size()<=size_t(ref.offset())+tileVerts(ref.lod));
   if(ref.lod==0)detail++;
   stored[ref.slot]=ref;writes++;
  },rx,rz);
  if(!jump)assert(detail<=1);
  if(swapped)commit++;
  int dx=std::abs(cache.live.localX(rx)-grid(x)),dz=std::abs(cache.live.localZ(rz)-grid(z));
  assert(dx<=1&&dz<=1);
  bool slots[base[3]]={},found=false;
  int n=0;
  for(auto t:cache.live.chunks){
   assert(!slots[t.slot]);slots[t.slot]=true;
   auto st=stored[t.slot];
   assert(st.sameCell(t)&&st.lod==t.lod&&st.count==t.count);
   assert(std::abs(cache.live.dx(t))<=1000&&std::abs(cache.live.dz(t))<=1000);
   assert(std::abs(cache.live.ox(rx)+cache.live.dx(t)-TileSpace::local(t.x,t.rx,rx)*250)<.01f);
   assert(std::abs(cache.live.oz(rz)+cache.live.dz(t)-TileSpace::local(t.z,t.rz,rz)*250)<.01f);
   if(!t.lod)n++;
   if(t.rx==rx&&t.rz==rz&&t.x==grid(x)&&t.z==grid(z)&&!t.lod)found=true;
  }
  peak=std::max(peak,int(cache.live.chunks.size()));
  assert(n==9&&cache.live.chunks.size()==81&&found);
  if(!jump&&cache.work.valid())cache.work.wait_for(std::chrono::milliseconds(2));
 };
 tick(0,-49998,0,0,true);
 for(float z=-49998;z<49998;z+=154.f/60)tick(0,z,154,0,false);
 assert(commit>=395);
 for(int i=0;i<20;i++){
  float u=i%2==1?49998:-49998,w=i%4<2?49998:-49998;
  tick(u,w,0,0,true);assert(cache.live.chunks.size()==81);
  tick(2,-48,0,0,true);tick(2,-47,154,0,false);
  tick(-29948,252,0,1.57f,true);
 }
 std::printf("100 km at simulated 554.4 km/h, corners and jumps: %d commits %d writes, peak %d active.\n",commit,writes,peak);
 fflush(stdout);
 // Repeatedly cross a corner in all four quadrants including very large
 // region coordinates. No cold loads, no missed close tiles, no mis-reuse.
 for(int sign:{-1,1})for(int dir:{-1,1}){
  constexpr int64_t R=9007199254741007LL;
  int64_t rx=R*sign,rz=-R*dir;
  tick(sign*48990.f,dir*48990.f,0,0,true,rx,rz);
  for(int i=0;i<1150;i++){
   float p=48990.f+1.8f*i;
   float x=p*sign,z=p*dir;
   auto a=rx,b=rz;
   if(x>=50000||x< -50000){x-=sign*100000.f;a+=sign;}
   if(z>=50000||z< -50000){z-=dir*100000.f;b+=dir;}
   tick(x,z,154,std::atan2(float(sign),float(dir)),false,a,b);
  }
 }
 std::puts("Cross-region driving at all four corners, including IDs over 2^53 passed.");
 std::vector<V> a,b,c;
 TileRef ref{4,0,0};generateMesh(ref,a);
 ref.rz=1LL<<42;generateMesh(ref,b);generateMesh(ref,c);
 assert(b.size()==c.size()&&!std::memcmp(b.data(),c.data(),c.size()*sizeof(V)));
 assert(a.size()!=b.size()||std::memcmp(a.data(),b.data(),b.size()*sizeof(V)));
 // Safe degradation must protect every slot independent of the scene seed.
 Rng random{61783};
 for(int sample=0;sample<10000;sample++){
  int x=int(random.next()*400)-200,z=int(random.next()*400)-200;
  int64_t rx=int64_t(random.s)*8000000+sample,rz=-rx*113;
  for(int lod=0;lod<3;lod++){
   generateMesh({x,z,lod,-1,0,rx,rz},b);
   assert(b.size()&&b.size()%3==0&&b.size()<=size_t(tileVerts(lod)));
  }
 }
 std::puts("10,000 distant seeds at 3 LODs fit slots. Same-cell repeatability passed.");
 budgets();
}
