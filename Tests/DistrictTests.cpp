#include "World.h"
#include "Mesh.h"
#include <cassert>
#include <cstdio>

using namespace ND;
using namespace ND::WorldDetail;
namespace {
constexpr int limits[]={520,130,28};
constexpr const char* names[]={"Plaza","Harbour","Highland","Northern"};
constexpr bool (*build[])(Generator&,float,float)={plaza,harbour,highland,northern};
constexpr int blocks[]={4,12,16,16};

struct Stats {
 int tiles=0,boxes=0,vertices=0;
 void measure(int lod,const Batch& b,const std::vector<V>& mesh){
  boxes=std::max(boxes,int(b.size()));
  vertices=std::max(vertices,int(mesh.size()));
  assert(boxes<=limits[lod]&&vertices<=Stream::tileVerts(lod));
 }
} stats[4][3];

// A lintel could cross the whole road with every vertex clear of it.
// Below eight metres the full triangle must remain inside a single block.
void clearance(const Generator& g,const std::vector<V>& mesh){
 auto clear=[](float a,float b,float c){
  float lo=std::min({a,b,c}),hi=std::max({a,b,c});
  return std::floor((lo-11.2f)/Tile)==std::floor((hi+11.2f)/Tile);
 };
 for(const auto& v:mesh){
  assert(std::isfinite(v.x+v.y+v.z+v.nx+v.ny+v.nz));
  if(g.type==NorthernCity||g.type==Harbour){
   assert(v.x>=g.X+11.2f&&v.x<=g.X+238.8f&&v.z>=g.Z+11.2f&&v.z<=g.Z+238.8f);
  }
 }
 for(size_t k=0;k<mesh.size();k+=3){
  auto a=mesh[k],b=mesh[k+1],c=mesh[k+2];
  if(std::min({a.y,b.y,c.y})>=8.f)continue;
  assert(clear(a.x,b.x,c.x)&&clear(a.z,b.z,c.z));
 }
}

void port(const Generator& g,int i,int j){
 int basins=0,lights=0;
 float highest=0;
 for(const auto& b:g.b){
  // Include the full volume of the tilted crane arms and boat hulls.
  float c=std::abs(std::cos(b.rot)),s=std::abs(std::sin(b.rot));
  float l=std::abs(std::cos(b.slope)),k=std::abs(std::sin(b.slope));
  float reach=l*b.d+k*b.h;
  float x=std::abs(b.x-g.X-125)+(c*b.w+s*reach)*.5f;
  float z=std::abs(b.z-g.Z-125)+(s*b.w+c*reach)*.5f;
  assert(125-std::max(x,z)>=11.2f);
  highest=std::max(highest,b.y+(l*b.h+k*b.d)*.5f);
  lights+=b.kind==3||b.kind==26;
  if(b.kind==12){
   ++basins;
   assert(b.w==227&&b.d==227&&b.y+b.h*.5f>-.1f&&b.y+b.h*.5f<0);
  }
 }
 assert(basins==1&&highest>=20);
 if(!g.lod)assert(lights>10);
 if(i==0&&j==-1)assert(highest>=47);
 if(i==-1&&j==-1)assert(highest>=85);
 if(i==0&&j==0)assert(highest>=76);
 if(i==-1&&j==0)assert(highest>=26);
}

void gallery(const Generator& g,const District& city,const std::vector<V>& mesh){
 const int segments=g.lod==2?4:8;
 int arcs=0,lights=0;
 const Box* panels[3]={};
 for(const auto& b:g.b){
  if(b.kind>=28&&b.kind<=30){
   assert(!panels[b.kind-28]);
   panels[b.kind-28]=&b;
  }
  bool beam=b.kind==0&&b.y==16&&b.h==3.3f;
  bool strip=b.kind==3&&b.y==14.28f;
  if(!beam&&!strip)continue;
  float dx=b.x-city.x,dz=b.z-city.z;
  float angle=std::atan2(std::abs(dz),std::abs(dx));
  int index=int(angle*segments/halfPi);
  assert(index>=0&&index<segments);
  assert(std::abs(angle-(index+.5f)*halfPi/segments)<.001f);
  assert(std::abs(std::hypot(dx,dz)-27*std::cos(halfPi/(2*segments)))<.01f);
  assert(std::abs(dx*std::sin(b.rot)+dz*std::cos(b.rot))<.01f);
  assert(b.d>=54*std::sin(halfPi/(2*segments)));
  (beam?arcs:lights)|=1<<index;
 }
 assert(arcs==(1<<segments)-1&&lights==arcs);
 // Each panel has two illuminated faces with opposite U orientation.
 // Compare UVs with the final tile-local GPU positions, including signs.
 int count[3][2]={},corners[3][2]={};
 for(const auto& v:mesh)if(v.kind>=28&&v.kind<=30){
  int n=int(v.kind)-28,side=v.nz>0;
  auto b=panels[n];
  assert(b&&std::abs(v.nz)==1&&std::abs(v.nx)==.5f&&std::abs(v.ny)==.5f);
  assert(std::abs(v.x-(b->x-g.X)-v.nz*b->w*.5f)<.005f);
  assert(std::abs(v.y-b->y-v.ny*b->h)<.005f);
  assert(std::abs(v.z-(b->z-g.Z)-v.nz*v.nx*b->d)<.005f);
  count[n][side]++;
  corners[n][side]|=1<<((v.nx>0)+2*(v.ny>0));
 }
 for(int n=0;n<3;n++)for(int side=0;side<2;side++){
  assert(bool(panels[n])==(g.lod<2));
  assert(count[n][side]==(g.lod<2?6:0));
  assert(corners[n][side]==(g.lod<2?15:0));
 }
}

void landmark(const Generator& g,const District& city,int i,int j,const std::vector<V>& mesh){
 int spires=0;
 for(auto& b:g.b){
  assert(std::isfinite(b.x+b.y+b.z+b.w+b.h+b.d+b.rot+b.slope));
  assert(b.w>0&&b.h>0&&b.d>0);
  if(g.type==NorthernCity)assert(b.kind!=1);
  spires+=b.kind==13&&b.rgb==0x214468;
 }
 if(g.type==Downtown)return gallery(g,city,mesh);
 if(g.type==Harbour)return port(g,i,j);
 int ridges=0,roofs=0,slate=0;
 for(const auto& v:mesh){
  assert(v.kind!=1);
  ridges+=v.kind==18;
  roofs+=v.kind==14;
  slate+=v.kind==13&&v.rgb==0x214468;
 }
 if(g.type==AlpineCity)assert(ridges>=450&&roofs>0);
 if(g.type==NorthernCity){
  bool central=i>=-1&&i<1&&j>=-1&&j<1;
  assert(spires==(central?5:0)&&slate==spires*21);
 }
}

bool same(const Box& a,const Box& b){
 return a.x==b.x&&a.y==b.y&&a.z==b.z&&a.w==b.w&&a.h==b.h&&a.d==b.d&&
        a.rot==b.rot&&a.slope==b.slope&&a.kind==b.kind&&a.rgb==b.rgb;
}

void inspect(int64_t rx,int64_t rz){
 auto plan=Plan(rx,rz);
 auto key=province(rx,rz);
 uint32_t area=key?uint32_t(key>>32)|1u:0u;
 Batch expected,actual;
 std::vector<V> mesh;
 for(int town=0;town<plan.cityCount;town++)for(int lod=0;lod<3;lod++){
  auto city=plan.cities[town];
  auto type=Region(town%4);
  auto& summary=stats[type][lod];
  int before=summary.tiles;
  for(int i=-3;i<=2;i++)for(int j=-3;j<=2;j++){
   int ix=int(city.x/Tile)+i,iz=int(city.z/Tile)+j;
   float x=ix*Tile,z=iz*Tile;
   uint32_t sector=key?hash((ix+200)/10,(iz+200)/10,area)|1u:0u;
   uint32_t seed=hash(ix,iz,uint32_t(key)^sector);
   expected.clear();
   Generator g{expected,x,z,lod,9999,type,seed,area,sector,rx,rz};
   bool active=build[type](g,city.x,city.z);
   bool coreX=i==-1||i==0,coreZ=j==-1||j==0;
   bool inside=i>=-2&&i<=1&&j>=-2&&j<=1;
   if(type==Downtown)inside=coreX&&coreZ;
   if(type==Harbour)inside=inside&&(coreX||coreZ);
   assert(active==inside);
   if(!active){assert(expected.empty());continue;}
   assert(!expected.empty()&&region(x+125,z+125,rx,rz)==type);
   ++summary.tiles;
   emit(expected,mesh);
   clearance(g,mesh);

   // Check that actual generation includes the complete, uncut landmark.
   generateTile(actual,ix,iz,lod,rx,rz);
   assert(expected.size()<=actual.size());
   assert(std::equal(expected.rbegin(),expected.rend(),actual.rbegin(),same));
   generateMesh({ix,iz,lod,-1,0,rx,rz},mesh);
   summary.measure(lod,actual,mesh);
   landmark(g,city,i,j,mesh);

   // Compare the complete uncapped tile, including the street fixtures.
   expected.clear();
   g.run(ix,iz);
   assert(std::equal(expected.begin(),expected.end(),actual.begin(),actual.end(),same));
   emit(expected,mesh);
   summary.measure(lod,expected,mesh);

   // Also exercise the original synthetic seeds with both gantries forced.
   // Only the isolated scenery is subject to street clearance checks.
   g.seed=hash(i,j,uint32_t(rx))|9u;
   expected.clear();
   build[type](g,city.x,city.z);
   emit(expected,mesh);
   clearance(g,mesh);
   expected.clear();
   g.run(ix,iz);
   emit(expected,mesh);
   summary.measure(lod,expected,mesh);
  }
  assert(summary.tiles-before==blocks[type]);
 }
}
}

int main(){
 for(int k=0;k<32;k++)inspect(k,-k);
 inspect(-1,4);inspect(2587345,-918273645);
 for(auto rx:{INT64_MIN,INT64_MAX})for(auto rz:{INT64_MIN,INT64_MAX})inspect(rx,rz);
 for(int type=0;type<4;type++)for(int lod=0;lod<3;lod++){
  auto s=stats[type][lod];
  std::printf("%-8s LOD %d: %d tiles, peak %d/%d objects, %d/%d vertices\n",
              names[type],lod,s.tiles,s.boxes,limits[lod],s.vertices,Stream::tileVerts(lod));
 }
}
