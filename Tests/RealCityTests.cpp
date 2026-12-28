// The real Chongqing: data, levels, budgets of the drawn tiles, and driving.
#include "../Preview/Mesh.h"
#include "../Preview/Skyline.h"
#include "../Source/NeonDrive/CarMotion.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <memory>
using namespace ND;
#define CHECK(x) do{if(!(x)){std::printf("FAILED line %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
static constexpr float H=1/60.f;
int main(){
 (void)&generateMesh;
 std::ifstream f("Preview/assets/yuzhong.bin",std::ios::binary);std::vector<uint8_t> d((std::istreambuf_iterator<char>(f)),{});
 auto& c=Real::city();CHECK(!c.load(d.data(),d.size()/2)&&!c.ready);CHECK(c.load(d.data(),d.size())&&c.ready);
 CHECK(c.edges.size()>2000&&c.buildings.size()>8000);
 // Wherever a road runs, a wheel at its height stands on it, however many
 // other roads cross above and below.
 int points=0,wrong=0,stacked=0;
 for(size_t i=0;i<c.edges.size();i++)for(int k=0;k+1<c.edges[i].count;k++){
  const auto p=c.along(int(i),k,.5f);const auto g=c.ground(p.x,p.z,p.y+.1f);points++;wrong+=std::abs(g.y-p.y)>.6f;
  int levels=0;for(const auto& s:c.segs[c.bucket(p.x,p.z)]){const auto& e=c.edges[s.edge];const auto q=c.along(s.edge,s.k,.5f);if(std::hypot(q.x-p.x,q.z-p.z)<e.width&&std::abs(q.y-p.y)>4)levels++;}
  stacked+=levels>0;
 }
 std::printf("%d road points, %d not at their height, %d with another road above or below\n",points,wrong,stacked);
 CHECK(wrong<points/200&&stacked>800);
 // Every start has ground, a car that can move off, and stays out of walls.
 for(const auto& q:Real::Places){
  auto g=std::make_unique<Game>();g->reset();g->cruise=true;g->loose=true;g->teleport(q[0],q[1],q[2],Real::Region,0);if(q[4]>0)g->realStand(q[0],q[1],q[2]);
  CHECK(g->real()&&std::hypot(g->x-q[0],g->z-q[1])<30);const float x=g->x,z=g->z;
  float s=0;for(int i=0;i<60*8;i++){
   int e,k;float t;if(!q[4]&&c.nearest(g->x+std::sin(g->heading)*(6+g->speed*.5f),g->alt,g->z+std::cos(g->heading)*(6+g->speed*.5f),e,k,t)){const auto p=c.along(e,k,t);s=sat(rad(std::atan2(p.x-g->x,p.z-g->z)-g->heading)*2.2f,-1.f,1.f);}
   g->step(H,s,g->speed<10,false,false);}
  std::printf("start %.0f %.0f moved %.0f m, height %.0f, rescued %d\n",q[0],q[1],std::hypot(g->x-x,g->z-z),g->alt,g->rescued);
  CHECK(std::hypot(g->x-x,g->z-z)>12&&g->rescued==0&&g->alt>2);
 }
 // Tiles fit, and the landmarks are never what is left out.
 size_t most[3]{};std::vector<V> mesh;
 for(int lod=0;lod<3;lod++)for(int z=-9;z<10;z++)for(int x=-15;x<11;x++){
  Stream::TileRef t{x,z,lod};t.rx=Real::Region;generateMesh(t,mesh);CHECK(!mesh.empty()&&mesh.size()%3==0&&mesh.size()<=size_t(Stream::tileVerts(lod)));most[lod]=std::max(most[lod],mesh.size());
  for(const auto& v:mesh)if(!std::isfinite(v.x+v.y+v.z+v.nx+v.ny+v.nz)||std::abs(v.x)>420||std::abs(v.z)>420||v.y<-30||v.y>560){std::printf("vertex %.1f %.1f %.1f kind %u tile %d %d\n",v.x,v.y,v.z,v.kind,x,z);CHECK(false);}
 }
 Stream::TileRef cliff{-1,3,0};cliff.rx=Real::Region;generateMesh(cliff,mesh);int gold=0;for(const auto& v:mesh)gold+=v.kind==3&&v.rgb==0xffb648;CHECK(gold>300);
 auto& far=Real::skyline();far.build(c,130000);CHECK(far.verts.size()<331200&&far.water>100000&&far.water<far.verts.size());
 uint32_t next=0;for(const auto& q:far.cells){CHECK(q.first==next);next+=q.count;}CHECK(next==far.water);
 std::printf("largest tiles %zu %zu %zu, skyline %zu\n",most[0],most[1],most[2],far.verts.size());
 // Two minutes each with drivers who keep to the road and some who do not.
 double metres=0;int help=0,careful=0;
 for(int seed=0;seed<12;seed++){
  auto g=std::make_unique<Game>();g->reset();g->cruise=true;g->loose=true;g->trafficLevel=1+seed%3;g->model=seed%16;Rng r{uint32_t(seed*771+5)};g->teleport(-2600+r.next()*4600,-1400+r.next()*3000,r.next()*6.28f,Real::Region,0);
  CarMotion m;float s=0;const bool road=seed%3!=0;
  for(int i=0;i<60*90;i++){
   bool gas=true,br=false;
   if(road){int e,k;float t;if(c.nearest(g->x+std::sin(g->heading)*(6+g->speed*.5f),g->alt,g->z+std::cos(g->heading)*(6+g->speed*.5f),e,k,t)){const auto p=c.along(e,k,t);const float w=rad(std::atan2(p.x-g->x,p.z-g->z)-g->heading),lim=std::abs(w)>.25f?7.f:std::abs(w)>.1f?13.f:20.f;s=sat(w*2.2f,-1.f,1.f);gas=g->speed<lim;br=g->speed>lim+3;}}
   else if(i%26==0)s=(r.next()*2-1)*(r.next()<.6f?.2f:1);
   const float x=g->x,z=g->z,y=g->alt;const int was=g->rescued;g->step(H,s,gas,br,false);m.tick(*g,H,s);
   CHECK(std::isfinite(g->x+g->z+g->alt+g->body.u+g->lift+g->lean+g->dive));CHECK(g->real());
   if(g->rescued==was){const float q=std::hypot(g->x-x,g->z-z);metres+=q;CHECK(q<4&&std::abs(g->alt-y)<4);}
  }
  (road?careful:help)+=g->rescued;
 }
 std::printf("%.1f km driven, helped %d times on the road, %d times elsewhere\n",metres/1000,careful,help);
 CHECK(metres>9000&&careful<=8);
 std::puts("real city ok");
}
