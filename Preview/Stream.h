#pragma once
// CPU planning is independent of Vulkan. All GPU slots of the visible generation
// are protected until a complete replacement is ready, including its RT geometry.
#include "World.h"
#include "TileSpace.h"
#include <array>
#include <future>
#include <chrono>
#include <memory>
#include <stdexcept>
#ifdef __ANDROID__
#include <sys/resource.h>
#endif
namespace Stream {
constexpr int base[]={0,18,50,162};
constexpr int boxes[]={4000,480,260};
// Rays meet at most this much of a tile. What is beyond it are levels of trees
// that are only drawn.
constexpr int tracedVerts=2800*36;
constexpr int tileVerts(int lod){return boxes[lod]*36;}
// What rays can meet comes first: the near tiles, what moves, the skyline. A
// shader may read no more than 128 MiB of one buffer on many phones, so the
// tiles further away, which are only drawn, lie behind that.
constexpr int mobileStart=base[1]*tileVerts(0);
constexpr int dynamicSlots=111360;
constexpr int maxVertices=mobileStart+2*dynamicSlots;
constexpr int maxRoad=564000; // The far view needs some 100000 for shores and the land out to 60 km.
constexpr int readable=maxVertices+maxRoad;
constexpr int first(int lod){return !lod?0:lod==1?readable:first(lod-1)+(base[lod]-base[lod-1])*tileVerts(lod-1);}
constexpr int tileEnd=first(3);
// A second place for the horizon, where a worker lays down the next one while this one is drawn.
constexpr int horizonStart=tileEnd;
constexpr int allVertices=tileEnd+maxRoad;
static_assert(int64_t(readable)*32<=134217728);
constexpr float width=250.f;
struct TileRef {
 int x,z,lod,slot=-1;
 uint32_t count=0;
 int64_t rx=0,rz=0;
 bool sameCell(const TileRef& t)const{return x==t.x&&z==t.z&&rx==t.rx&&rz==t.rz;}
 uint32_t offset()const{return uint32_t(first(lod)+(slot-base[lod])*tileVerts(lod));}
};
struct Set {
 int x=0,z=0;
 std::vector<TileRef> chunks;
 int64_t rx=0,rz=0;
 int localX(int64_t region)const{return ND::TileSpace::local(x,rx,region);}
 int localZ(int64_t region)const{return ND::TileSpace::local(z,rz,region);}
 float ox(int64_t region)const{return localX(region)*width;}
 float oz(int64_t region)const{return localZ(region)*width;}
 float dx(const TileRef& t)const{return (ND::TileSpace::local(t.x,t.rx,rx)-x)*width;}
 float dz(const TileRef& t)const{return (ND::TileSpace::local(t.z,t.rz,rz)-z)*width;}
};
inline Set layout(int x,int z,const Set& live,int64_t rx=0,int64_t rz=0){
 ND::TileSpace::normalize(x,rx);ND::TileSpace::normalize(z,rz);
 Set dst{x,z,{},rx,rz};dst.chunks.reserve(81);
 bool owned[base[3]]{};
 for(const auto& old:live.chunks)owned[old.slot]=true;
 for(int radius=0;radius<=4;radius++)for(int i=-radius;i<=radius;i++)for(int j=-radius;j<=radius;j++){
  if(std::max(std::abs(i),std::abs(j))!=radius)continue;
  int u=x+i,v=z+j;
  int64_t a=rx,b=rz;
  ND::TileSpace::normalize(u,a);ND::TileSpace::normalize(v,b);
  int lod=radius<=1?0:radius==2?1:2;
  TileRef item{u,v,lod,-1,0,a,b};
  for(auto& old:live.chunks)if(old.sameCell(item)&&old.lod==lod){item=old;break;}
  if(item.slot==-1){
   for(int k=base[lod];k<base[lod+1];k++)if(!owned[k]){owned[k]=true;item.slot=k;break;}
   if(item.slot<0)throw std::runtime_error("Tile slot budget");
  }
  dst.chunks.push_back(item);
 }
 return dst;
}
inline int grid(float p){return int(std::floor(p/width));}
inline int nextGrid(float p,int old){
 return (p>=old*width-9.f&&p<(old+1)*width+9.f)?old:grid(p);
}
// How much of a mesh is traced and drawn from anywhere. Levels of detail that
// are only drawn at their own distance come after it, marked above the kind.
template<typename Mesh> auto shared(const Mesh& v,int)->decltype(v[0].kind>>8,uint32_t()){
 for(size_t i=0;i<v.size();i+=3)if(v[i].kind&0x500u)return uint32_t(i);
 return uint32_t(v.size());
}
template<typename Mesh> uint32_t shared(const Mesh& v,long){return uint32_t(v.size());}
template<typename Vertex> struct Cache {
 using Mesh=std::vector<Vertex>;
 using Builder=void (*)(const TileRef&,Mesh&);
 struct Update{
  Set view;
  std::vector<std::pair<size_t,Mesh>> writes;
  size_t cursor=0;
 };
 Builder builder;
 Set live;
 std::future<Update> work;
 std::unique_ptr<Update> pending;
 explicit Cache(Builder callback):builder(callback){}
 // Forgets all tiles, after the worker has put down its own.
 void quiet(){if(work.valid())work.get();if(filling.valid())filling.get();filled.clear();pending.reset();live.chunks.clear();old=stray=false;}
 // What the tiles are made from has changed: all are made again, in their own
 // slots, on the worker, while the ones on show stay. Only between two jobs.
 bool old=false;
 bool idle()const{return !work.valid()&&!pending&&!filling.valid()&&filled.empty();}
 // Faster than tiles can be made, or so high that none is in sight, the set goes
 // along with the car and lacks those it has not got: count is zero, and the
 // horizon's own cells are drawn there. They are filled in behind the play. Until
 // 1.83 all were made at once while the picture stood still, at every such step.
 struct Filled {TileRef ref;Mesh mesh;};
 std::future<std::vector<Filled>> filling;std::vector<Filled> filled;
 bool stray=false; // What the worker is making belongs to a set that is no longer the one on show.
 bool holes()const{for(const auto& t:live.chunks)if(!t.count)return true;return false;}
 void keep(Update&& job){for(size_t i=job.cursor;i<job.writes.size();i++)filled.push_back({job.view.chunks[job.writes[i].first],std::move(job.writes[i].second)});}
 static std::vector<Filled> fillIn(std::vector<TileRef> list,Builder fill){
#ifdef __ANDROID__
  setpriority(PRIO_PROCESS,0,4);
#endif
  std::vector<Filled> out;
  for(const auto& ref:list){Mesh v;fill(ref,v);if(v.size()>size_t(tileVerts(ref.lod))||v.empty()||v.size()%3!=0)throw std::runtime_error("Invalid tile geometry");out.push_back({ref,std::move(v)});}
  return out;
 }
 // wanted: some tile would be seen. rest: start nothing, the map itself is about to change.
 template<typename Upload>
 bool follow(float x,float z,float speed,float yaw,Upload copy,int64_t rx,int64_t rz,bool wanted,bool rest){
  bool changed=false;
  if(work.valid()&&work.wait_for(std::chrono::seconds(0))==std::future_status::ready){keep(work.get());stray=false;}
  if(pending){keep(std::move(*pending));pending.reset();}
  if(filling.valid()&&filling.wait_for(std::chrono::seconds(0))==std::future_status::ready)for(auto& f:filling.get())filled.push_back(std::move(f));
  if(old&&!wanted){for(auto& t:live.chunks)t.count=0;filled.clear();old=false;changed=true;}
  const int tx=nextGrid(x,live.localX(rx)),tz=nextGrid(z,live.localZ(rz));
  if(tx!=live.localX(rx)||tz!=live.localZ(rz)){live=layout(tx,tz,live,rx,rz);stray=work.valid();changed=true;}
  size_t sent=0;int close=0;
  while(!filled.empty()){
   auto& f=filled.back();TileRef* at=nullptr;for(auto& t:live.chunks)if(!t.count&&t.lod==f.ref.lod&&t.sameCell(f.ref)){at=&t;break;}
   if(at){
    if(sent&&((at->lod==0&&close)||sent+f.mesh.size()>14500))break;
    at->count=shared(f.mesh,0);copy(*at,f.mesh);sent+=f.mesh.size();close+=at->lod==0;changed=true;
   }
   filled.pop_back();
  }
  if(wanted&&!rest&&!filling.valid()&&!work.valid()&&filled.empty()){
   // Those first that are soonest beside the car. Few at a time, so that the next choice is fresh.
   std::vector<std::pair<float,TileRef>> near_;const float lead=std::clamp(speed*.6f,-400.f,700.f),px=x+std::sin(yaw)*lead,pz=z+std::cos(yaw)*lead;
   for(const auto& t:live.chunks)if(!t.count){const float dx=(live.localX(rx)*width+live.dx(t)+125.f)-px,dz=(live.localZ(rz)*width+live.dz(t)+125.f)-pz;near_.push_back({dx*dx+dz*dz,t});}
   std::sort(near_.begin(),near_.end(),[](const auto& a,const auto& b){return a.first<b.first;});
   if(near_.size()>6)near_.resize(6);std::vector<TileRef> list;for(const auto& q:near_)list.push_back(q.second);
   if(!list.empty())filling=std::async(std::launch::async,&Cache::fillIn,std::move(list),builder);
  }
  return changed;
 }
 static Update prepare(Set old,int x,int z,Builder fill,int64_t rx,int64_t rz){
  Update job;
  job.view=layout(x,z,old,rx,rz);
  for(size_t i=0;i<job.view.chunks.size();i++){
   auto& ref=job.view.chunks[i];
   if(ref.count)continue;
   Mesh v;fill(ref,v);
   if(v.size()>size_t(tileVerts(ref.lod))||v.empty()||v.size()%3!=0)throw std::runtime_error("Invalid tile geometry");
   ref.count=shared(v,0);
   job.writes.emplace_back(i,std::move(v));
  }
  return job;
 }
 // The worker takes the urgency of the frame from the thread that starts it.
 // Tiles are made seconds ahead, so it steps behind the frame again.
 static Update ahead(Set old,int x,int z,Builder fill,int64_t rx,int64_t rz){
#ifdef __ANDROID__
  setpriority(PRIO_PROCESS,0,4);
#endif
  return prepare(std::move(old),x,z,fill,rx,rz);
 }
 // Initial spawn and map jumps use a cold set. During normal driving the next
 // generation is made in a worker, and the renderer uploads at most one new
 // close-range tile per frame before committing the new set.
 template<typename Upload>
 bool advance(float x,float z,float speed,float yaw,bool jump,Upload copy,int64_t rx=0,int64_t rz=0,bool open=false,bool wanted=true,bool rest=false){
  const int lx=live.localX(rx),lz=live.localZ(rz);
  bool cold=jump||live.chunks.empty()||std::abs(grid(x)-lx)>1||std::abs(grid(z)-lz)>1;
  // open: where tiles may be missing for a while.
  if(open&&!jump&&!live.chunks.empty()&&(cold||!wanted||stray||filling.valid()||!filled.empty()||holes()))return follow(x,z,speed,yaw,copy,rx,rz,wanted,rest);
  if(cold){
   old=false;if(work.valid())work.get();if(filling.valid())filling.get();filled.clear();stray=false;
   pending=std::make_unique<Update>(prepare(live,grid(x),grid(z),builder,rx,rz));
  }else{
   if(!pending&&!work.valid()&&!rest){
    const float lead=std::clamp(speed*.81f,-65.f,235.f);
    int tx=nextGrid(x+std::sin(yaw)*lead,lx),tz=nextGrid(z+std::cos(yaw)*lead,lz);
    if(old){Set again=live;for(auto& c:again.chunks)c.count=0;old=false;work=std::async(std::launch::async,&Cache::ahead,std::move(again),tx,tz,builder,rx,rz);}
    else if(tx!=lx||tz!=lz)work=std::async(std::launch::async,&Cache::ahead,live,tx,tz,builder,rx,rz);
   }
   if(work.valid()&&work.wait_for(std::chrono::seconds(0))==std::future_status::ready)
    pending=std::make_unique<Update>(work.get());
  }
  if(!pending)return false;
  auto& job=*pending;int close=0;size_t sent=0;bool inPlace=false;
  while(job.cursor<job.writes.size()){
   auto& entry=job.writes[job.cursor];auto& ref=job.view.chunks[entry.first];
   if(!cold&&((ref.lod==0&&close)||sent>=14500))return inPlace; // True: what is on show has changed.
   copy(ref,entry.second);
   // A tile made again in its own slot is on show at once.
   for(auto& shown:live.chunks)if(shown.slot==ref.slot){shown.count=ref.count;inPlace=true;}sent+=entry.second.size();close+=ref.lod==0;job.cursor++;
  }
  live=std::move(job.view);pending.reset();return true;
 }
};
}
