#pragma once
// Keeps the loaded piece of the world around the player: says which tiles are
// wanted (World.java fetches them), builds the next city on a thread of its own,
// and hands it over when the renderer can swap. See WorldBuild.h.
#include "../Source/NeonDrive/WorldBuild.h"
#include "RealMesh.h"
#include <atomic>
#include <chrono>
#include <future>
#include <mutex>
#include <thread>
#include <sys/stat.h>
#ifdef __ANDROID__
#include <sys/resource.h>
#endif

namespace ND {
struct WorldStream {
 static constexpr int Radius=2;       // 5 x 5 tiles, about 10 km of real ground.
 static constexpr float Far=40000.f;  // Metres of real ground from the middle of the frame before it moves.
 std::mutex lock; // Guards what the display thread reads or writes.
 std::string dir;double atLon=121.5,atLat=25.04,aheadLon=121.5,aheadLat=25.04;bool active=false;
 std::vector<uint8_t> paper;int paperVersion=0;float inventedShare=0;int missing=0;

 struct Ready {std::unique_ptr<Atlas::Result> made;std::unique_ptr<Real::Share> share;std::vector<uint8_t> map;};
 std::future<Ready> work;std::unique_ptr<Ready> ready;
 // Only the worker touches this, one at a time.
 Atlas::Cache cache;
 // What the city in use was made from.
 Atlas::Request shown;Atlas::Tile middle{-1,-1};int shownMissing=0;std::chrono::steady_clock::time_point asked{};

 bool on(){std::lock_guard<std::mutex> hold(lock);return active;}
 // Where the next visit starts; nothing is built until first() takes it.
 double startLon=121.5,startLat=25.04;std::atomic<bool> starting{false};
 void begin(const std::string& folder,double lon,double lat){
  std::lock_guard<std::mutex> hold(lock);dir=folder;startLon=atLon=aheadLon=lon;startLat=atLat=aheadLat=lat;active=true;starting=true;
 }
 void end(){
  if(work.valid())work.get();ready.reset();cache.tiles.clear();middle={-1,-1};
  std::lock_guard<std::mutex> hold(lock);active=false;paper.clear();paperVersion++;
 }
 // Called by the display thread. Vector tiles as 14, terrain as 12 or 9, each
 // packed z<<56 | x<<28 | y; the nearest first.
 std::vector<int64_t> wanted(){
  double a,b,c,d;{std::lock_guard<std::mutex> hold(lock);if(!active)return {};a=atLon;b=atLat;c=aheadLon;d=aheadLat;}
  std::vector<int64_t> out;auto add=[&](int z,int x,int y){const int64_t k=int64_t(z)<<56|int64_t(x)<<28|y;if(std::find(out.begin(),out.end(),k)==out.end())out.push_back(k);};
  const Atlas::Tile here{int(Atlas::tileX(a)),int(Atlas::tileY(b))},next{int(Atlas::tileX(c)),int(Atlas::tileY(d))};
  // The ground under the wheels first: its tile and its terrain.
  add(14,here.x,here.y);add(12,here.x>>2,here.y>>2);
  for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++)add(9,(here.x>>5)+i,(here.y>>5)+j);
  for(const auto& m:{here,next})for(const auto& t:Atlas::square(m,Radius)){add(14,t.x,t.y);for(int i=-1;i<=1;i+=2)for(int j=-1;j<=1;j+=2)add(12,(t.x+i)>>2,(t.y+j)>>2);add(12,t.x>>2,t.y>>2);}
  for(const auto& t:Atlas::square(next,Radius+1))add(14,t.x,t.y);
  return out;
 }
 bool have(int z,int x,int y)const{
  struct stat s;const std::string name=z==14?Atlas::vectorName({x,y}):Atlas::demName(z,x,y);return stat((dir+"/"+name).c_str(),&s)==0;
 }
 // Everything a city around this spot reads.
 bool arrived(double lon,double lat,int radius)const{
  const Atlas::Tile m{int(Atlas::tileX(lon)),int(Atlas::tileY(lat))};
  for(const auto& t:Atlas::square(m,radius)){if(!have(14,t.x,t.y)||!have(12,t.x>>2,t.y>>2))return false;}
  return have(9,m.x>>5,m.y>>5);
 }
 // The map of the display, in the format of yuzhong-map.bin, in true metres
 // counted from the middle of the loaded square.
 static std::vector<uint8_t> draft(const Real::City& c,float& ox,float& oz){
  std::vector<uint8_t> o;auto u8=[&](int v){o.push_back(uint8_t(v));};auto u16=[&](int v){u8(v>>8);u8(v);};
  const float x0=c.x0/Real::Wide,x1=c.X1()/Real::Wide,z0=c.z0/Real::Wide,z1=c.Z1()/Real::Wide;ox=std::floor((x0+x1)*.5f);oz=std::floor((z0+z1)*.5f);
  const size_t names=std::min<size_t>(c.names.size(),65535);u16(int(names));
  {const float v=float(c.level);uint32_t b;std::memcpy(&b,&v,4);u16(int(b>>16));u16(int(b&65535));}
  u16(int(x0-ox));u16(int(x1-ox));u16(int(z0-oz));u16(int(z1-oz));
  for(size_t i=0;i<names;i++){const auto& n=c.names[i];const size_t l=std::min<size_t>(n.size(),65535);u16(int(l));o.insert(o.end(),n.begin(),n.begin()+l);}
  auto point=[&](float x,float z){u16(int(std::clamp((x/Real::Wide-ox)*3,-32000.f,32000.f)));u16(int(std::clamp((z/Real::Wide-oz)*3,-32000.f,32000.f)));};
  // Water as the runs of the grid, coarse; parks are left out.
  std::vector<std::array<float,4>> wet;const int step=8;
  for(int j=0;j<c.nz&&wet.size()<60000;j+=step){int from=-1;for(int i=0;;i+=step){const bool w=i<c.nx&&c.cover[size_t(j)*c.nx+i]==2;if(w&&from<0)from=i;if(!w&&from>=0){wet.push_back({c.x0+from*c.cell,c.z0+j*c.cell,c.x0+i*c.cell,c.z0+(j+step)*c.cell});from=-1;}if(i>=c.nx)break;}}
  u16(int(wet.size()));for(const auto& q:wet){u16(4);point(q[0],q[1]);point(q[2],q[1]);point(q[2],q[3]);point(q[0],q[3]);}
  u16(0);
  std::vector<int> list;for(size_t i=0;i<c.edges.size();i++)if(c.edges[i].kind<5&&c.edges[i].count>1)list.push_back(int(i));
  if(list.size()>65535)list.resize(65535);u16(int(list.size()));
  for(int i:list){const auto& e=c.edges[i];u8(e.kind);u8(e.flags);const int step_=4,n=(e.count-2)/step_+2;u16(n);for(int k=0;k<n;k++){const auto& p=c.at(e,std::min(k*step_,e.count-1));point(p.x,p.z);}}
  return o;
 }
 static Ready make(Atlas::Request r,Atlas::Cache* cache,bool quiet){
#ifdef __ANDROID__
  if(quiet)setpriority(PRIO_PROCESS,0,5);
#endif
  Ready out;try{out.made=Atlas::build(r,*cache);if(out.made&&out.made->city){out.share=std::make_unique<Real::Share>(*out.made->city);out.map=packed(*out.made->city);}}catch(const std::exception&){out.made.reset();}
  return out;
 }
 // The paper map with the offset of its middle first, two floats, big endian.
 static std::vector<uint8_t> packed(const Real::City& c){
  float ox,oz;const std::vector<uint8_t> map=draft(c,ox,oz);
  std::vector<uint8_t> all;for(float v:{ox,oz}){uint32_t b;std::memcpy(&b,&v,4);for(int s=24;s>=0;s-=8)all.push_back(uint8_t(b>>s));}
  all.insert(all.end(),map.begin(),map.end());return all;
 }
 // Built ahead, while the car still is in a hand-made city and nears its edge,
 // so that going over costs no wait. An empty folder drops what was built.
 std::mutex primeLock;std::future<Ready> primed;std::shared_ptr<Atlas::Cache> primeCache;
 // False while an earlier one is still at work.
 bool prime(const std::string& folder,double lon,double lat){
  std::lock_guard<std::mutex> hold(primeLock);
  if(primed.valid()&&primed.wait_for(std::chrono::seconds(0))!=std::future_status::ready){
   if(!folder.empty())return false;
   std::thread([old=std::move(primed)]()mutable{old.wait();}).detach(); // Nobody waits for it.
  }
  primed={};primeCache.reset();if(folder.empty())return true;
  Atlas::Request r;r.dir=folder;r.lon=r.atLon=lon;r.lat=r.atLat=lat;r.radius=Radius;primeCache=std::make_shared<Atlas::Cache>();
  primed=std::async(std::launch::async,[r,c=primeCache]{return make(r,c.get(),true);});return true;
 }
 // What was built ahead, if the start lies in its middle or next to it.
 std::unique_ptr<Ready> ahead(double lon,double lat){
  std::lock_guard<std::mutex> hold(primeLock);if(!primed.valid())return nullptr;
  auto q=std::make_unique<Ready>(primed.get());const auto kept=std::move(primeCache);
  if(!q->made||!q->made->city)return nullptr;
  const Atlas::Tile m=q->made->middle;if(std::abs(m.x-int(Atlas::tileX(lon)))>1||std::abs(m.y-int(Atlas::tileY(lat)))>1)return nullptr;
  cache=std::move(*kept);return q;
 }
 // The first city, right now: the caller has waited for the tiles.
 std::unique_ptr<Ready> first(){
  if(work.valid())work.get();ready.reset();
  Atlas::Request r;{std::lock_guard<std::mutex> hold(lock);r.dir=dir;r.lon=r.atLon=atLon=aheadLon=startLon;r.lat=r.atLat=atLat=aheadLat=startLat;}
  starting=false;
  r.radius=Radius;auto q=ahead(r.lon,r.lat);if(!q)q=std::make_unique<Ready>(make(r,&cache,false));
  if(!q->made||!q->made->city)return nullptr;
  took(*q);return q;
 }
 // Bookkeeping for a city that is now in use.
 void took(Ready& q){
  shown=q.made->request;shown.base=q.made->base;middle=q.made->middle;shownMissing=q.made->missing;
  std::lock_guard<std::mutex> hold(lock);paper.swap(q.map);paperVersion++;missing=q.made->missing;inventedShare=q.made->city->buildings.empty()?0.f:float(q.made->invented)/float(q.made->city->buildings.size());
 }
 // Each frame, from the render thread. x, z and the velocity in game metres of
 // the city in use. True when a new city waits in `ready`.
 bool tick(const Real::City& city,float x,float z,float vx,float vz){
  if(starting)return false;
  const Atlas::Frame frame{city.originLon,city.originLat};
  const double lon=frame.lonAt(x/Real::Wide),lat=frame.latAt(z/Real::Wide);
  // Eight seconds ahead, never more than a tile and a half.
  float lx=vx*8/Real::Wide,lz=vz*8/Real::Wide;const float l=std::hypot(lx,lz);if(l>3000){lx*=3000/l;lz*=3000/l;}
  {std::lock_guard<std::mutex> hold(lock);atLon=lon;atLat=lat;aheadLon=frame.lonAt(x/Real::Wide+lx);aheadLat=frame.latAt(z/Real::Wide+lz);}
  if(work.valid()){
   if(work.wait_for(std::chrono::seconds(0))!=std::future_status::ready)return ready!=nullptr;
   Ready q=work.get();if(q.made&&q.made->city)ready=std::make_unique<Ready>(std::move(q));
  }
  if(ready)return true;
  const auto now=std::chrono::steady_clock::now();if(now-asked<std::chrono::milliseconds(700))return false;
  asked=now;
  Atlas::Request r;r.dir=shown.dir;r.lon=shown.lon;r.lat=shown.lat;r.base=shown.base;r.radius=Radius;
  double ahead_lon,ahead_lat;{std::lock_guard<std::mutex> hold(lock);ahead_lon=aheadLon;ahead_lat=aheadLat;}
  // Lead by where one will be, as long as here is well inside what that loads.
  r.atLon=ahead_lon;r.atLat=ahead_lat;
  const Atlas::Tile at{int(Atlas::tileX(lon)),int(Atlas::tileY(lat))};Atlas::Tile want{int(Atlas::tileX(ahead_lon)),int(Atlas::tileY(ahead_lat))};
  if(std::abs(want.x-at.x)>1||std::abs(want.y-at.y)>1||!arrived(ahead_lon,ahead_lat,Radius-1)){want=at;r.atLon=lon;r.atLat=lat;}
  // At several times the speed of sound every second tile will do: making one costs most of the power there.
  const int apart=std::hypot(vx,vz)>1500.f?1:0;
  const bool moved=std::abs(want.x-middle.x)>apart||std::abs(want.y-middle.y)>apart;
  // Far from the middle of the frame, or out of the height a city can hold.
  const float away=std::hypot(x,z)/Real::Wide;const bool recentre=away>Far;
  const bool filled=!moved&&shownMissing>0&&arrived(Atlas::lonOf(middle.x+.5),Atlas::latOf(middle.y+.5),Radius);
  if(!moved&&!recentre&&!filled)return false;
  // Not before the inner nine tiles are there.
  if(!arrived(r.atLon,r.atLat,1))return false;
  if(recentre){r.lon=lon;r.lat=lat;r.base=-1e9f;}
  if(filled){r.atLon=Atlas::lonOf(middle.x+.5);r.atLat=Atlas::latOf(middle.y+.5);}
  work=std::async(std::launch::async,&WorldStream::make,r,&cache,true);
  return false;
 }
};
inline WorldStream& world(){static WorldStream w;return w;}
}
