// g++ -std=c++17 -O2 -ISource/NeonDrive -IPreview Tests/WildTests.cpp -o wild
// Leaving the road: pavements, posts that fall, open country and the way back.
#include "../Preview/Felled.h"
#include "../Source/NeonDrive/CarMotion.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace ND;
#define CHECK(x) do{if(!(x)){std::printf("FAILED line %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
static constexpr float H=1/60.f;
int main(){
 (void)&generateMesh;
 // Every post the car can meet is drawn exactly there, and can be taken out
 // of the street and laid down without losing a triangle.
 int posts=0,signals=0;std::vector<V> mesh;
 for(auto cell:{std::array<int,4>{0,-6,0,0},{4,-3,0,0},{0,120,0,0},{20,20,1,0}}){
  Stream::TileRef t{cell[0],cell[1],0};t.rx=cell[2];t.rz=cell[3];generateMesh(t,mesh);
  for(int axis=0;axis<2;axis++)for(int side:{-1,1})for(int k=0;k<9;k++){
   const float u=k<8?(k+.5f)*31.25f:12.8f,out=(k<8?10.84f:11.8f)*side;
   const float X=t.x*250.f+(axis?u:out),Z=t.z*250.f+(axis?out:u);
   WorldDetail::PostRef found;bool any=false;
   WorldDetail::posts(X,Z,t.rx,t.rz,[&](float dx,float dz,const WorldDetail::PostRef& p){if(std::hypot(dx,dz)<.05f&&!p.solid){found=p;any=true;}});
   if(!any||found.ix!=t.x||found.iz!=t.z)continue;
   Game::Fallen f;static_cast<WorldDetail::PostRef&>(f)=found;f.dx=axis?1.f:0.f;f.dz=axis?0.f:1.f;f.sx=axis?0.f:float(side);f.sz=axis?float(side):0.f;f.slide=.8f;
   auto copy=mesh;CHECK(Felled::lay(f,copy.data(),copy.size()));
   size_t moved=0;float high=0;for(size_t i=0;i<mesh.size();i++)if(copy[i].y!=mesh[i].y||copy[i].x!=mesh[i].x||copy[i].z!=mesh[i].z){moved++;high=std::max(high,copy[i].y);CHECK(std::isfinite(copy[i].x+copy[i].y+copy[i].z)&&copy[i].y>=0);}
   CHECK(moved>=36*(found.signal?4:3)-6&&moved<900);CHECK(high<2.2f);
   Felled fall;auto rest=mesh;fall.take(0,f,rest.data(),rest.size());CHECK(fall.falling.size()==1&&fall.falling[0].mesh.size()>=moved);
   posts++;signals+=found.signal;
  }
 }
 std::printf("%d posts, %d of them signals\n",posts,signals);CHECK(posts>40&&signals>4);
 // Mad driving all over the map. Always finite, never inside anything, never
 // in the sea, and the throttle always gets the car away again.
 const float from[][3]={{2,-1280,0},{1002,-566,0},{2,5308,0},{2,6590,0},{-2860,6252,-Quarter},{2,-20000,RoadPi},{12000,1252,Quarter},{-24998,-7000,0},{49000,2,Quarter},{28752,300,0}};
 double off=0,on=0;int starts=0,stuck=0,felled=0,hits=0;float fastest=0;
 for(auto& p:from)for(int seed=0;seed<12;seed++){
  auto g=std::make_unique<Game>();g->reset();g->cruise=true;g->trafficLevel=seed%4;g->teleport(p[0],p[1],p[2]);g->gearbox.car=g->model=seed%16;g->loose=true;
  Rng r{uint32_t(seed*991+17)};CarMotion m;float s=0;bool gas=true,brake=false,hand=false;
  auto step=[&](float st,bool a,bool b,bool h){
   const float x=g->x,z=g->z;const int64_t rx=g->regionX,rz=g->regionZ;
   g->step(H,st,a,b,h);m.tick(*g,H,st);
   CHECK(std::isfinite(g->x+g->z+g->heading+g->body.u+g->body.w+g->body.r)&&std::isfinite(g->lift+g->lean+g->dive));
   CHECK(std::abs(g->lift)<.7f&&std::abs(g->lean)<.5f&&std::abs(g->dive)<.35f);
   float o,a0,h0;roadAt(g->x,g->z,o,a0,h0,g->regionX,g->regionZ);
   const bool wild=Wild::open(g->x,g->z,g->regionX,g->regionZ);
   if(!wild)CHECK(std::abs(o)<15.5f);
   if(rx==g->regionX&&rz==g->regionZ){const double d=std::hypot(g->x-x,g->z-z);(std::abs(o)>11?off:on)+=d;}
   if(std::abs(o)>12)fastest=std::max(fastest,g->body.pace());
  };
  for(int k=0;k<6;k++){
   for(int i=0;i<60*15;i++){
    if(i%28==0){s=r.next()*2-1;if(r.next()<.6f)s*=.12f;gas=r.next()<.9f;brake=r.next()<.07f;hand=r.next()<.08f;}
    step(s,gas,brake,hand);
   }
   for(int i=0;i<120;i++)step(0,false,g->body.u>.5f,false);
   const float held=r.next()<.5f?0.f:r.next()*2-1;float went=0;
   for(int i=0;i<60*8;i++){step(held,true,false,false);went+=g->body.pace()*H;}
   starts++;stuck+=went<9;
  }
  felled+=g->felled;hits+=g->impacts;
 }
 std::printf("%.0f km on the road, %.0f km beside it, up to %.0f km/h; %d things knocked down, %d hits, %d of %d starts stuck\n",on/1000,off/1000,fastest*3.6f,felled,hits,stuck,starts);
 CHECK(off>100000&&fastest<115.f&&felled>100&&stuck<=starts/150);
 std::printf("Wild checks passed.\n");
}
