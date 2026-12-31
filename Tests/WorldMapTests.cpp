// Builds a piece of the world from real downloaded tiles and checks it.
//   python3 Tests/Tools/dev/fetch_world.py <dir> <lon> <lat> 2
//   g++ -std=c++17 -O2 Tests/WorldMapTests.cpp -ISource/NeonDrive -o t && ./t <dir> <lon> <lat>
// Without arguments only the parts that need no download are checked.
#include "WorldBuild.h"
#include <chrono>
#include <cstdlib>
using namespace ND;
static int failed=0;
#define CHECK(x) do{if(!(x)){std::printf("FAILED line %d: %s\n",__LINE__,#x);failed++;}}while(0)
int main(int argc,char** argv){
 // A tile made by hand: one layer, one line with one tag.
 {
  const uint8_t tile[]={0x1a,0x2d, 0x78,2, 0x0a,14,'t','r','a','n','s','p','o','r','t','a','t','i','o','n',
   0x12,12, 0x12,2,0,0, 0x18,2, 0x22,4,9,2,2,0x0a,
   0x1a,5,'c','l','a','s','s', 0x22,7,0x0a,5,'m','i','n','o','r', 0x28,0x80,0x20};
  auto layers=Mvt::read(tile,sizeof tile,[](const std::string&){return true;});
  CHECK(layers.size()<=1);
  // Cut off anywhere, it must not fault.
  for(size_t n=0;n<sizeof tile;n++)Mvt::read(tile,n,[](const std::string&){return true;});
 }
 {
  std::vector<Atlas::P2> l={{0,0},{0,10},{4,10},{4,4},{10,4},{10,0}};std::vector<uint16_t> t;Atlas::earcut(l,t);
  float area=0;for(size_t i=0;i+2<t.size();i+=3){const auto a=l[t[i]],b=l[t[i+1]],c=l[t[i+2]];const float s=.5f*((b.x-a.x)*(c.z-a.z)-(b.z-a.z)*(c.x-a.x));CHECK(s>0);area+=s;}
  CHECK(t.size()==12);CHECK(std::abs(area-64)<.01f);
 }
 {
  Mvt::Path in={{-100,50},{100,50},{100,5000},{200,50}};std::vector<Mvt::Path> out;Atlas::clip(in,out);
  CHECK(out.size()==2);CHECK(out[0].front().x==0&&out[0].back().y==4096);
 }
 CHECK(std::abs(Atlas::latOf(Atlas::tileY(35.6))-35.6)<1e-9);CHECK(std::abs(Atlas::lonOf(Atlas::tileX(139.7))-139.7)<1e-9);
 if(argc>3){
  Atlas::Request r;r.dir=argv[1];r.lon=r.atLon=atof(argv[2]);r.lat=r.atLat=atof(argv[3]);r.radius=argc>4?atoi(argv[4]):2;
  Atlas::Cache cache;
  auto t0=std::chrono::steady_clock::now();auto made=Atlas::build(r,cache);auto t1=std::chrono::steady_clock::now();
  CHECK(made&&made->city);if(!made||!made->city)return 1;
  auto again=Atlas::build(r,cache);auto t2=std::chrono::steady_clock::now();
  const auto& c=*made->city;
  CHECK(c.ready);CHECK(c.nx>2&&c.nz>2);CHECK(c.points.size()==again->city->points.size());CHECK(c.buildings.size()==again->city->buildings.size());CHECK(c.heights==again->city->heights);
  for(size_t i=0;i<c.points.size();i++){const auto& a=c.points[i];const auto& b=again->city->points[i];CHECK(std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(a.z));if(a.x!=b.x||a.y!=b.y){CHECK(false);break;}}
  CHECK(std::fmod(std::abs(c.x0),250.f)<.01f);CHECK(std::fmod(std::abs(c.X1()),250.f)<.01f);
  for(const auto& e:c.edges){CHECK(e.count>=2);CHECK(size_t(e.first)+e.count<=c.ids.size());CHECK(e.name>=0&&size_t(e.name)<c.names.size());if(failed>20)break;}
  // How well the streets hang together, and how steep they are.
  std::vector<int> par(c.points.size());for(size_t i=0;i<par.size();i++)par[i]=int(i);
  auto find=[&](int i){while(par[i]!=i)i=par[i]=par[par[i]];return i;};
  std::vector<float> slope;size_t length=0;
  for(const auto& e:c.edges)for(int k=0;k+1<e.count;k++){par[find(c.ids[e.first+k])]=find(c.ids[e.first+k+1]);const auto& a=c.at(e,k);const auto& b=c.at(e,k+1);const float l=std::hypot(b.x-a.x,b.z-a.z);length+=size_t(l);if(l>1)slope.push_back(std::abs(b.y-a.y)/l);}
  std::map<int,int> size;for(const auto& e:c.edges)size[find(c.ids[e.first])]+=e.count;int best=0,all=0;for(auto& q:size){best=std::max(best,q.second);all+=q.second;}
  std::sort(slope.begin(),slope.end());
  int tri=0;for(const auto& b:c.buildings)tri+=b.tris==(b.corners-2)*3;
  // A car put on the longest street stands on it.
  int e=-1,k=0;float t=0;const auto p=c.places[0];
  const bool road=c.nearest(p[0],c.terrain(p[0],p[1]),p[1],e,k,t,2000.f);
  if(road&&!c.edges[e].tunnel()){const auto q=c.along(e,k,t);const auto g=c.ground(q.x,q.z,q.y+.3f);CHECK(g.edge>=0);CHECK(std::abs(g.y-q.y)<1.5f);}
  std::printf("tiles %d missing %d | points %zu edges %zu names %zu buildings %zu (invented %d, ears whole %d) | street km %zu, largest net %d%% | slope 50/99 %.1f/%.1f%% | grid %dx%d base %.0f peak %.0f land %d | build %.2f s, again %.2f s\n",
   made->tiles,made->missing,c.points.size(),c.edges.size(),c.names.size(),c.buildings.size(),made->invented,tri,length/1000,all?best*100/all:0,
   slope.empty()?0:slope[slope.size()/2]*100,slope.empty()?0:slope[slope.size()*99/100]*100,c.nx,c.nz,made->base,c.peak,c.land,
   std::chrono::duration<double>(t1-t0).count(),std::chrono::duration<double>(t2-t1).count());
 }
 if(failed){std::printf("%d failures\n",failed);return 1;}
 std::puts("World map tests passed");return 0;
}
