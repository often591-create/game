#include "Mesh.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>

using namespace ND;
using namespace ND::WorldDetail;
namespace {
constexpr int limit[]={430,130,28};
int peak[3]{},peakVertices[3]{},inspected[3]{};
int profiles[5]{},farms[5]{};
int rigidGroups=0;

// Test the street approaches used by the camera. Each side of a rural
// road has its own streamed tile and must contain the advertised objects.
void destinations(){
 Batch scene;
 auto check=[&](int x,int z,LandUse land){
  assert(landUse(x,z,0)==land);
  generateTile(scene,x,z,0);
  int signatures=0;
  for(auto& b:scene){
   if(land==Hamlet)signatures+=b.rgb==0x58372c;
   if(land==Paddies)signatures+=b.kind==12;
   if(land==Orchard)signatures+=b.kind==15&&(b.rgb==0xfba437||b.rgb==0xd83919);
   if(land==Homestead)signatures+=b.rgb==0xffcc62;
  }
  assert(signatures>4);
 };
 for(int x:{-1,0})for(int i=0;i<5;i++){
  check(x,20+i,Hamlet);
  check(x,25+i,Paddies);
  check(x,30+i,Orchard);
 }
 for(int x=-15;x< -10;x++)for(int z:{24,25})check(x,z,Homestead);
 for(int x:{-1,0})for(int z=-6;z<=-4;z++)assert(architecture(x*Tile,z*Tile,0)==Arcades);
 for(int x:{3,4})for(int z=-3;z<=-1;z++)assert(architecture(x*Tile,z*Tile,0)==Terraces);
}

// Generate the whole tile, including all lamps, gantries and both roads,
// with the generic truncation guard disabled. An omitted roof fails here.
void capacity(){
 Batch scene;
 std::vector<V> mesh;
 for(int x=-200;x<200;x++)for(int z=-200;z<200;z++){
  float X=x*Tile,Z=z*Tile;
  Region t=region(X+125,Z+125);
  if(t<=NorthernCity){
   auto theme=architecture(X,Z,0);
   profiles[theme]++;
   if(theme==Towers)continue;
  }else if(t==Fields){
   auto land=landUse(x,z,0);
   farms[land]++;
   if(land==Meadow||((x+200)%5==2&&(z+200)%5==2))continue;
  }else continue;
  for(int lod=0;lod<3;lod++){
   scene.clear();
   Generator g{scene,X,Z,lod,10000,t,hash(x,z),0,0,0,0};
   g.run(x,z);
   for(auto& b:scene)assert(b.w>0&&b.d>0&&b.h>0);
   emit(scene,mesh);
   int vertices=int(mesh.size());
   if(scene.size()>size_t(limit[lod])||vertices>Stream::tileVerts(lod)){
    std::fprintf(stderr,"Overflow at %d,%d level %d, %zu boxes and %d vertices\n",x,z,lod,scene.size(),vertices);
    std::abort();
   }
   inspected[lod]++;
   peak[lod]=std::max(peak[lod],int(scene.size()));
   peakVertices[lod]=std::max(peakVertices[lod],vertices);
  }
 }
 for(int k=0;k<5;k++)assert(profiles[k]>50&&farms[k]>500);
}

// Isolate the new construction from pre-existing terrain and road furniture.
// Inspect emitted triangles rather than a centre point so a roof, awning or
// fence cannot protrude into the carriageway unnoticed.
void clearance(){
 Batch scene;
 std::vector<V> mesh;
 Rng r{87321};
 for(int i=0;i<800;i++){
  uint32_t seed=uint32_t(r.next()*4294967296.f);
  for(int lod=0;lod<3;lod++){
   scene.clear();
   Generator g{scene,0,0,lod,10000,Downtown,seed,0,0,0,0};
   neighbourhood(g,Architecture(i%4),cities[0],r.next());
   emit(scene,mesh);
   for(const auto& p:mesh){
    assert(p.x>11.2f&&p.z>11.2f&&p.x<238.8f&&p.z<238.8f);
   }
   scene.clear();
   g.type=Fields;
   Frontage<Generator> f{g,bool(i&4),bool(i&8)};
   switch(i%4){
    case 0:hamlet(f);break;
    case 1:cropland(f,true);break;
    case 2:orchard(f);break;
    case 3:cropland(f,false);break;
   }
   emit(scene,mesh);
   for(const auto& p:mesh){
    if(p.x<=11.2f||p.z<=11.2f||p.x>=238.8f||p.z>=238.8f){
     std::fprintf(stderr,"Intrusion at seed %u layout %d LOD %d at %.2f,%.2f\n",seed,i%4,lod,p.x,p.z);
     std::abort();
    }
   }
  }
 }
}

void curved(){
 Batch scene,before;
 std::vector<V> vertices;
 for(int i=1;i<=120;i++){
  int64_t rx=-723463829123LL*i,rz=12192973LL*i;
  int z=28+(i%40);
  generateTile(scene,0,z,0,rx,rz);
  before=scene;
  Bends::roads(scene,rx,rz,0);
  for(size_t j=0;j<before.size();j++){
   auto& a=before[j];
   if(!a.rigidParts)continue;
   assert(j+a.rigidParts<=before.size());
   auto b=scene[j];
   if(b.rot!=a.rot)rigidGroups++;
   for(size_t p=j+1;p<j+a.rigidParts;p++){
    float turn=b.rot-a.rot,c=std::cos(turn),s=std::sin(turn);
    float dx=before[p].x-a.x,dz=before[p].z-a.z;
    assert(std::abs((scene[p].rot-before[p].rot)-turn)<.0001f);
    assert(std::abs(scene[p].x-(b.x+c*dx+s*dz))<.005f);
    assert(std::abs(scene[p].z-(b.z+c*dz-s*dx))<.005f);
   }
  }
 }
 assert(rigidGroups>100);
 // Check both sides of curved north/south and east/west roads, including
 // corner plots where both displacement functions are active.
 for(int i=1;i<=16;i++){
  int64_t rx=3897127LL*i,rz=9035753LL*i;
  auto key=province(rx,rz);
  uint32_t area=uint32_t(key>>32)|1u;
  for(int x=29;x<36;x++)for(int z=29;z<36;z++){
   float X=x*Tile,Z=z*Tile;
   if(region(X+125,Z+125,rx,rz)!=Fields)continue;
   scene.clear();
   Generator g{scene,X,Z,0,10000,Fields,hash(x,z,area),area,1,rx,rz};
   if(!countryside(g))continue;
   Bends::roads(scene,rx,rz,0);
   emit(scene,vertices);
   for(const auto& v:vertices){
    if(v.y>8.f)continue;
    float a=std::round(v.x/pitch)*pitch,b=std::round(v.z/pitch)*pitch;
    float dx=v.x-a-Bends::sample(a,v.z,rx,rz).x;
    float dz=v.z-b-Bends::sample(v.x,b,rx,rz).z;
    if(std::min(std::abs(dx),std::abs(dz))<10.7f){
     std::fprintf(stderr,"Curved shoulder %d tile %d,%d vertex %.3f,%.3f centreline deltas %.3f,%.3f\n",
                  i,x,z,v.x,v.z,dx,dz);
     std::abort();
    }
   }
  }
 }
}
}

int main(){
 destinations();
 clearance();
 curved();
 capacity();
 for(int l=0;l<3;l++)
  std::printf("LOD %d %d uncapped cells, peaks %d/%d parts and %d/%d vertices\n",
              l,inspected[l],peak[l],limit[l],peakVertices[l],Stream::tileVerts(l));
 std::printf("All four rural routes, five urban profiles, %d rigid groups on bends passed.\n",rigidGroups);
}
