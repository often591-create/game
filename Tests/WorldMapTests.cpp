// Builds a piece of the world from real downloaded tiles and checks it.
//   python3 Tests/Tools/dev/fetch_world.py <dir> <lon> <lat> 2
//   g++ -std=c++17 -O2 Tests/WorldMapTests.cpp -ISource/NeonDrive -IPreview -o t && ./t <dir> <lon> <lat>
// Without arguments only the parts that need no download are checked.
#include "WorldBuild.h"
#include "../Preview/Mesh.h"
#include "../Preview/Skyline.h"
#include <chrono>
#include <filesystem>
#include <cstdlib>
using namespace ND;
static int failed=0;
#define CHECK(x) do{if(!(x)){std::printf("FAILED line %d: %s\n",__LINE__,#x);failed++;}}while(0)
// What the phone has room for: a tile or a skyline over it stops the game.
static void limits(const Real::City& made,size_t& most,size_t& sky){
 auto& c=Real::city();c=made;c.version=made.version+1000+uint32_t(most);const int px=Stream::grid(c.places[0][0]),pz=Stream::grid(c.places[0][1]);std::vector<V> out;most=sky=0;
 for(int lod=0;lod<3;lod++)for(int z=-6;z<=6;z+=1+lod)for(int x=-6;x<=6;x+=1+lod){Stream::TileRef t{};t.x=px+x;t.z=pz+z;t.lod=lod;out.clear();Real::mesh(t,out);CHECK(out.size()<=size_t(Stream::tileVerts(lod)));if(!lod)most=std::max(most,out.size());}
 auto s=std::make_unique<Real::Skyline>();s->build(c,Stream::maxRoad-3200,px,pz);sky=s->verts.size();CHECK(sky<=size_t(Stream::maxRoad));
 CHECK(c.buildings.size()<=55000);
}
// A lake seen from afar is a lake in any kind of country. Until 1.83 deserts, steppes and high plains drew land over it.
static void lakes(const Real::City& made){
 double first=0;auto c=std::make_unique<Real::City>(made);const int px=Stream::grid(c->places[0][0]),pz=Stream::grid(c->places[0][1]);auto s=std::make_unique<Real::Skyline>();
 for(int land:{0,int(Real::City::Desert),int(Real::City::Steppe),int(Real::City::Winter),int(Real::City::Alpine)}){
  c->land=decltype(c->land)(land);c->version=made.version+5000+uint32_t(land);const auto t0=std::chrono::steady_clock::now();s->build(*c,Stream::maxRoad-3200,px,pz);const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();
  double area=0;for(size_t i=0;i+2<s->verts.size();i+=3){const V* v=&s->verts[i];const bool near_=std::abs(v->x-125)<6500&&std::abs(v->z-125)<6500;if((v->kind&255)==12&&near_)area+=.5*std::abs((v[1].x-v[0].x)*(v[2].z-v[0].z)-(v[1].z-v[0].z)*(v[2].x-v[0].x));}
  std::printf("land %d: %.2f km2 of water nearby, skyline %zu in %.0f ms\n",land,area*1e-6,s->verts.size(),ms);
  CHECK(s->verts.size()<=size_t(Stream::maxRoad));
  if(!land)first=area;else CHECK(std::abs(area-first)<=.15*first);
 }
}
// Each landmark is within 30 m (true) of where the list has it, and no street touches it.
static int landmarks(const Real::City& c){
 int n=0;const Atlas::Frame f{c.originLon,c.originLat};
 for(const auto& b:c.buildings)if(b.placed()){n++;float x=0,z=0,best=1e9f;for(int k=0;k<4;k++){x+=c.corners[b.corner+k][0]*.25f;z+=c.corners[b.corner+k][1]*.25f;}
  for(size_t i=0;i<Sights::Count;i++){const auto& q=Sights::List[i];if(q.kind==b.placed())best=std::min(best,std::hypot(f.x(q.lon)-x*.5f,f.z(q.lat)-z*.5f));}CHECK(best<30.f);
  float lo=1e9f;int in=0;for(int i=0;i<4;i++){const auto& a=c.corners[b.corner+i];const auto& e=c.corners[b.corner+(i+1)%4];for(int k=0;k<12;k++){const float X=a[0]+(e[0]-a[0])*k/12,Z=a[1]+(e[1]-a[1])*k/12;lo=std::min(lo,c.terrain(X,Z));
    for(const auto& s:c.segs[c.bucket(X,Z)]){const auto& q=c.edges[s.edge];if(q.tunnel())continue;const auto& u=c.at(q,s.k);const auto& v=c.at(q,s.k+1);const float vx=v.x-u.x,vz=v.z-u.z,t=sat(((X-u.x)*vx+(Z-u.z)*vz)/std::max(1e-4f,vx*vx+vz*vz));in+=std::hypot(X-u.x-t*vx,Z-u.z-t*vz)<q.width*.5f;}}}
  CHECK(in==0);CHECK(b.front-9.5f<lo);CHECK(!c.watery(x,z));
  int others=0;for(const auto& h:c.buildings)if(!h.placed()&&h.corners>2){const auto& q=c.corners[h.corner];others+=c.inside(b,q[0],q[1]);}CHECK(others==0);}
 return n;
}
// A tile as a map server would send it, for the towns below.
struct Maker {
 std::string layers;
 static void num(std::string& o,uint64_t v){while(v>127){o+=char(v|128);v>>=7;}o+=char(v);}
 static void put(std::string& o,int field,const std::string& v){num(o,uint64_t(field)<<3|2);num(o,v.size());o+=v;}
 static uint32_t zig(int v){return uint32_t(v)<<1^uint32_t(v>>31);}
 // Each: its class, its type, and its points.
 struct Thing {std::string kind;int type;std::vector<std::array<int,2>> p;};
 void layer(const std::string& name,const std::vector<Thing>& things){
  std::string l;put(l,1,name);std::vector<std::string> kinds;
  for(const auto& t:things){size_t k=std::find(kinds.begin(),kinds.end(),t.kind)-kinds.begin();if(k==kinds.size())kinds.push_back(t.kind);
   std::string f,tags,g;num(tags,0);num(tags,k);put(f,2,tags);num(f,3<<3);num(f,t.type);int x=0,y=0;
   for(size_t i=0;i<t.p.size();i++){if(i==0)num(g,1<<3|1);if(i==1)num(g,(t.p.size()-1)<<3|2);num(g,zig(t.p[i][0]-x));num(g,zig(t.p[i][1]-y));x=t.p[i][0];y=t.p[i][1];}
   if(t.type==3)num(g,1<<3|7);put(f,4,g);put(l,2,f);}
  put(l,3,"class");for(const auto& k:kinds){std::string v;put(v,1,k);put(l,4,v);}
  num(l,5<<3);num(l,4096);put(layers,3,l);
 }
};
// 5 by 5 tiles of streets every `step` units, without a single house.
static std::string makeTown(double lon,double lat,int step,int shops){
 static int made=0;const std::string dir=(std::filesystem::temp_directory_path()/("worldtown"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+"_"+std::to_string(made++))).string();
 std::error_code bad;if(!std::filesystem::create_directories(dir,bad))return {};
 std::vector<Maker::Thing> roads,points,places;
 for(int i=step/2,n=0;i<4096;i+=step,n++){const char* kind=n%4==0?"primary":n%2?"minor":"tertiary";std::vector<std::array<int,2>> a,b;for(int k=0;k<=4096;k+=step/2){a.push_back({i,k});b.push_back({k,i});}roads.push_back({kind,2,a});roads.push_back({kind,2,b});}
 roads.push_back({"motorway",2,{{100,0},{160,4096}}});
 for(int i=0;i<shops;i++)points.push_back({"shop",1,{{(i*997)%4096,(i*619)%4096}}});
 places.push_back({shops?"city":"village",1,{{2000,2000}}});
 Maker m;m.layer("transportation",roads);m.layer("poi",points);m.layer("place",places);m.layer("landuse",{{"industrial",3,{{0,0},{900,0},{900,900},{0,900}}},{"pitch",3,{{1500,1500},{1900,1500},{1900,1900},{1500,1900}}}});
 const Atlas::Tile mid{int(Atlas::tileX(lon)),int(Atlas::tileY(lat))};
 for(const auto& t:Atlas::square(mid,3)){FILE* f=std::fopen((dir+"/"+Atlas::vectorName(t)).c_str(),"wb");std::fwrite(m.layers.data(),1,m.layers.size(),f);std::fclose(f);}
 return dir;
}
int main(int argc,char** argv){
 // The seed of a made-up house gives what its outline was meant for.
 for(uint32_t i=0;i<4000;i++)for(bool glass:{false,true}){const uint32_t b=Atlas::dress(i*2654435761u>>4,glass)<<4;
  const uint32_t rgb=Real::facades[(b>>9)%10]^((b>>12&7)<<16|(b>>17&7)<<8|(b>>25&7));CHECK(Real::offices(rgb)==glass);if(failed>5)break;}
 // Towns whose streets are all the map has, in every country and as dense as can be.
 {
  struct Case {const char* name;double lon,lat;int step,shops;float tall;Atlas::Country land;};
  for(const Case& q:{Case{"China",113.66,34.77,420,1500,45,Atlas::China},{"Korea",127.39,36.35,420,1500,36,Atlas::Korea},{"Taiwan",120.45,23.48,150,1500,16,Atlas::Taiwan},{"Japan",138.38,34.97,150,1500,12,Atlas::Japan},{"Taiwan, looser",120.45,23.48,330,1500,16,Atlas::Taiwan},{"Japan, looser",138.38,34.97,330,1500,12,Atlas::Japan},{"a village",113.66,34.77,2048,0,0,Atlas::China}}){
   CHECK(Atlas::country(q.lon,q.lat)==q.land);
   const std::string dir=makeTown(q.lon,q.lat,q.step,q.shops);CHECK(!dir.empty());if(dir.empty())break;
   Atlas::Request r;r.dir=dir;r.lon=r.atLon=q.lon;r.lat=r.atLat=q.lat;Atlas::Cache cache;auto a=Atlas::build(r,cache);CHECK(a&&a->city);if(!a||!a->city)break;
   const auto& c=*a->city;CHECK(a->houses==0);CHECK(a->invented>300);
   std::vector<float> h;for(const auto& b:c.buildings)h.push_back((b.top-b.front)/Real::Tall);std::sort(h.begin(),h.end());CHECK(!h.empty()&&h[h.size()*19/20]>q.tall);if(!q.shops)CHECK(h[h.size()*19/20]<14);
   // Never in a street. And a visitor one tile further on finds the same houses here.
   int in=0;for(const auto& b:c.buildings){float x=0,z=0;for(int k=0;k<b.corners;k++){x+=c.corners[b.corner+k][0]/b.corners;z+=c.corners[b.corner+k][1]/b.corners;}in+=c.blocks(x,b.front,z,3,.5f);}CHECK(in==0);
   const Atlas::Tile mid=a->middle;r.base=a->base;r.atLon=Atlas::lonOf(mid.x+1.5);auto next=Atlas::build(r,cache);CHECK(next&&next->city);
   if(next&&next->city){
    // Houses in the middle of the old tile, as sums over where they stand and how high.
    const Atlas::Frame f{q.lon,q.lat};const float x0=f.x(Atlas::lonOf(mid.x+.1))*2,x1=f.x(Atlas::lonOf(mid.x+.9))*2,z0=f.z(Atlas::latOf(mid.y+.9))*2,z1=f.z(Atlas::latOf(mid.y+.1))*2;
    auto sum=[&](const Real::City& c){std::array<double,3> s{};for(const auto& b:c.buildings){const auto& p=c.corners[b.corner];if(p[0]>x0&&p[0]<x1&&p[1]>z0&&p[1]<z1){s[0]++;s[1]+=b.top-b.front;s[2]+=p[0];}}return s;};
    const auto s=sum(c),t=sum(*next->city);std::printf("%s: %.0f houses here, from next door %.0f\n",q.name,s[0],t[0]);
    // Past what a phone holds the farthest are dropped, and which those are depends on the visitor.
    if(a->invented<=55000&&next->invented<=55000)CHECK(std::abs(s[0]-t[0])<=.01*s[0]);if(a->invented<=55000&&next->invented<=55000)CHECK(std::abs(s[1]-t[1])<=.02*s[1]+1);
   }
   size_t most=0,sky=0;limits(c,most,sky);std::printf("%s: %d houses made up, tile at most %zu, skyline %zu\n",q.name,a->invented,most,sky);
   for(const auto& t:Atlas::square(mid,3))std::remove((dir+"/"+Atlas::vectorName(t)).c_str());std::remove(dir.c_str());
  }
 }
 // Landmarks in the middle of such towns: put up, clear of the streets, and at the same spot for who comes from next door.
 if(Sights::Count){size_t at[]={0,Sights::Count/5,Sights::Count*2/5,Sights::Count*3/5,Sights::Count*4/5,Sights::Count-1};int seen=0;
  for(size_t i:at){const auto& q=Sights::List[i];const std::string dir=makeTown(q.lon,q.lat,520,900);CHECK(!dir.empty());if(dir.empty())break;
   Atlas::Request r;r.dir=dir;r.lon=r.atLon=q.lon;r.lat=r.atLat=q.lat;Atlas::Cache cache;auto a=Atlas::build(r,cache);r.base=a?a->base:0;r.atLon=Atlas::lonOf(int(Atlas::tileX(q.lon))+1.5);auto b=Atlas::build(r,cache);CHECK(a&&b);
   if(a&&b){const int n=landmarks(*a->city);landmarks(*b->city);seen+=n>0;
    auto find=[&](const Real::City& c){std::array<float,3> s{1e9f,0,0};for(const auto& h:c.buildings)if(h.placed()==q.kind){const auto& p=c.corners[h.corner];if(std::hypot(p[0],p[1])<std::hypot(s[0],s[1]))s={p[0],p[1],h.front};}return s;};
    const auto u=find(*a->city),v=find(*b->city);CHECK(std::abs(u[0]-v[0])<.5f&&std::abs(u[1]-v[1])<.5f&&std::abs(u[2]-v[2])<1.f);std::printf("%s: %d landmarks\n",q.name,n);}
   for(const auto& t:Atlas::square({int(Atlas::tileX(q.lon)),int(Atlas::tileY(q.lat))},3))std::remove((dir+"/"+Atlas::vectorName(t)).c_str());std::remove(dir.c_str());}
  CHECK(seen>=4);}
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
  std::printf("landmarks %d\n",landmarks(c));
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
  lakes(c);
  size_t most=0,sky=0;limits(c,most,sky);std::printf("tile at most %zu of %d, skyline %zu of %d\n",most,Stream::tileVerts(0),sky,Stream::maxRoad);
  std::printf("tiles %d missing %d | points %zu edges %zu names %zu buildings %zu (invented %d, ears whole %d) | street km %zu, largest net %d%% | slope 50/99 %.1f/%.1f%% | grid %dx%d base %.0f peak %.0f land %d | build %.2f s, again %.2f s\n",
   made->tiles,made->missing,c.points.size(),c.edges.size(),c.names.size(),c.buildings.size(),made->invented,tri,length/1000,all?best*100/all:0,
   slope.empty()?0:slope[slope.size()/2]*100,slope.empty()?0:slope[slope.size()*99/100]*100,c.nx,c.nz,made->base,c.peak,c.land,
   std::chrono::duration<double>(t1-t0).count(),std::chrono::duration<double>(t2-t1).count());
 }
 if(failed){std::printf("%d failures\n",failed);return 1;}
 std::puts("World map tests passed");return 0;
}
