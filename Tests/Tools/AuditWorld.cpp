// AuditCity.cpp for a piece of the streamed world: ./auditw <tiles> <lon> <lat> (tiles from dev/fetch_world.py).
// Made from AuditCity.cpp; only what is loaded differs.
#include "../../Preview/Mesh.h"
#include "WorldBuild.h"
// Goes over every street of a city and counts what must not be: houses that
// stand in a carriageway, ground above the asphalt, streets that cut through one
// another, and places near tunnels where nothing at all is drawn.
//   g++ -O2 -std=c++17 -I. -IPreview -ISource/NeonDrive Tests/Tools/AuditCity.cpp -o audit; ./audit <city.bin>... [-v]
#include "../../Preview/Mesh.h"
#include "../../Preview/RealMesh.h"
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace ND;
struct Tally {const char* what;size_t of=0,bad=0;std::vector<std::array<float,3>> where;void put(bool wrong,float x,float y,float z){of++;if(wrong){bad++;where.push_back({x,y,z});}}};
int main(int n,char** v){
 const bool loud=n>2&&std::string(v[n-1])=="-v";
 for(int a=1;a<2;a++){auto& c=Real::city();Atlas::Request r0;r0.dir=v[1];r0.lon=r0.atLon=atof(v[2]);r0.lat=r0.atLat=atof(v[3]);r0.radius=2;Atlas::Cache k0;auto m0=Atlas::build(r0,k0);if(!m0||!m0->city)return 1;c=std::move(*m0->city);
  Tally house{"house in the carriageway"},earth{"ground above the asphalt"},cut{"streets through one another"},hole{"nothing drawn"};
  for(size_t i=0;i<c.edges.size();i++){const auto& e=c.edges[i];
   for(int k=0;k+1<e.count;k++){
    const auto q=c.at(e,k),r=c.at(e,k+1);float rx,rz;c.across(e,k,rx,rz);
    for(float s:{-.85f,0.f,.85f}){
     const float x=.5f*(q.x+r.x)+rx*s*e.width*.5f,z=.5f*(q.z+r.z)+rz*s*e.width*.5f,y=.5f*(q.y+r.y);if(c.outside(x,z))continue;
     bool in=false;for(int b:c.roofs[c.bucket(x,z)]){const auto& h=c.buildings[b];if(h.base<y+3.5f&&h.top>y+.4f&&c.inside(h,x,z)){in=true;break;}}house.put(in,x,y,z);
     const float t=c.terrain(x,z);if(!e.tunnel())earth.put(t>y+.12f,x,y,z);
     bool hit=false;if(s==0)for(const auto& o:c.segs[c.bucket(x,z)]){if(o.edge==int(i))continue;const auto& g=c.edges[o.edge];const auto u=c.at(g,o.k),w=c.at(g,o.k+1);
      const float X=w.x-u.x,Z=w.z-u.z,m=((x-u.x)*X+(z-u.z)*Z)/std::max(1e-3f,X*X+Z*Z);if(m<0||m>1||std::hypot(x-u.x-m*X,z-u.z-m*Z)>g.width*.5f)continue;const float dy=std::abs(u.y+m*(w.y-u.y)-y);if(dy>.9f&&dy<3.6f)hit=true;}
     if(s==0)cut.put(hit,x,y,z);
    }}}
  std::map<std::pair<int,int>,std::vector<std::array<float,2>>> want;uint32_t seed=7;auto rnd=[&]{seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return float(seed>>8)/16777216.f;};
  for(const auto& e:c.edges)if(e.tunnel())for(int k=0;k<e.count;k++){const auto q=c.at(e,k);if(c.terrain(q.x,q.z)>q.y+12)continue;for(int i=0;i<6;i++){const float x=q.x+(rnd()-.5f)*(e.width+24),z=q.z+(rnd()-.5f)*(e.width+24);if(!c.outside(x,z)&&c.terrain(x,z)>1)want[{int(std::floor(x/250)),int(std::floor(z/250))}].push_back({x,z});}}
  // Trains: through no house and no carriageway.
  Tally trainHouse{"railway through a house"},trainRoad{"railway through a carriageway"};
  {std::string path=v[a];const size_t cutAt=path.rfind('/')+1;path=path.substr(0,cutAt)+(path.find("yuzhong")!=std::string::npos?"yuzhong-rail.bin":"rail.bin");std::ifstream g(path,std::ios::binary);std::vector<uint8_t> r((std::istreambuf_iterator<char>(g)),{});Real::rails().load(r.data(),r.size());
   for(const auto& t:Real::rails().tracks)for(size_t k=0;k+1<t.points.size();k++){const auto& A=t.points[k];const auto& B=t.points[k+1];const float l=std::max(.01f,std::hypot(B.x-A.x,B.z-A.z)),rx=(B.z-A.z)/l,rz=-(B.x-A.x)/l;
    bool in=false,on=false;for(float s:{-1.6f,0.f,1.6f}){const float x=A.x+rx*s,z=A.z+rz*s;
     for(int b:c.roofs[c.bucket(x,z)]){const auto& h=c.buildings[b];if(h.base<A.y+3.f&&h.top>A.y-.5f&&c.inside(h,x,z))in=true;}
     for(const auto& o:c.segs[c.bucket(x,z)]){const auto& e=c.edges[o.edge];if(e.tunnel())continue;const auto u=c.at(e,o.k),w=c.at(e,o.k+1);const float X=w.x-u.x,Z=w.z-u.z,m=std::clamp(((x-u.x)*X+(z-u.z)*Z)/std::max(1e-3f,X*X+Z*Z),0.f,1.f),h=u.y+m*(w.y-u.y);if(std::hypot(x-u.x-m*X,z-u.z-m*Z)<e.width*.5f&&h<A.y+4.5f&&h>A.y-4.5f)on=true;}}
    trainHouse.put(in,A.x,A.y,A.z);trainRoad.put(on,A.x,A.y,A.z);}
  }
  // What stands beside the streets and in the parks: every tree and every lamp.
  Tally inHouse{"tree or lamp inside a house"},onRoad{"tree or lamp in a carriageway"},loose{"tree or lamp off the ground"},crown{"leaves deep in a wall"};
  auto wall=[&](float x,float z){float best=99;for(const auto& w:c.walls[c.bucket(x,z)]){if(w.high-w.low<2.5f)continue;const float vx=w.x1-w.x0,vz=w.z1-w.z0,t=std::clamp(((x-w.x0)*vx+(z-w.z0)*vz)/std::max(1e-4f,vx*vx+vz*vz),0.f,1.f);best=std::min(best,std::hypot(x-w.x0-t*vx,z-w.z0-t*vz));}return best;};
  auto stands=[&](float x,float y,float z,float high,bool ground,float leaves){
   if(c.outside(x,z))return;bool in=false;for(int b:c.roofs[c.bucket(x,z)]){const auto& h=c.buildings[b];if(h.base<y+high&&h.top>y+.6f&&c.inside(h,x,z)){in=true;break;}}inHouse.put(in,x,y,z);
   bool on=false;for(const auto& o:c.segs[c.bucket(x,z)]){const auto& g=c.edges[o.edge];const auto u=c.at(g,o.k),w=c.at(g,o.k+1);const float X=w.x-u.x,Z=w.z-u.z,m=std::clamp(((x-u.x)*X+(z-u.z)*Z)/std::max(1e-3f,X*X+Z*Z),0.f,1.f),h=u.y+m*(w.y-u.y);if(h>y-1.5f&&h<y+high&&std::hypot(x-u.x-m*X,z-u.z-m*Z)<g.width*.5f)on=true;}onRoad.put(on,x,y,z);
   if(ground){// The footway beside a street carries what stands on it, whatever the hill does.
    float foot=99;for(const auto& o:c.segs[c.bucket(x,z)]){const auto& g=c.edges[o.edge];const auto u=c.at(g,o.k),w=c.at(g,o.k+1);const float X=w.x-u.x,Z=w.z-u.z,m=std::clamp(((x-u.x)*X+(z-u.z)*Z)/std::max(1e-3f,X*X+Z*Z),0.f,1.f);if(std::hypot(x-u.x-m*X,z-u.z-m*Z)<g.width*.5f+Real::City::verge(g)+.05f)foot=std::min(foot,std::abs(u.y+m*(w.y-u.y)-y));}
    loose.put(std::min(foot,std::abs(c.terrain(x,z)-y))>1.2f,x,y,z);}
   if(leaves>0)crown.put(wall(x,z)<leaves*.5f,x,y,z);};
  {std::vector<V> lamps;std::vector<Real::Tree> trees;Real::Painter q{lamps,0,0};
   for(size_t i=0;i<c.edges.size();i++)for(int k=0;k+1<c.edges[i].count;k++){lamps.clear();Real::furnish(q,c,{int(i),k},nullptr);for(size_t j=0;j+2<lamps.size();j+=3)if(lamps[j].kind==Real::Level::Foot)stands(lamps[j].x,lamps[j].y,lamps[j].z,7.5f,!c.edges[i].bridge(),0);Real::furnish(q,c,{int(i),k},&trees);}
   for(int z=int(std::floor(c.z0/250));z<c.Z1()/250;z++)for(int x=int(std::floor(c.x0/250));x<c.X1()/250;x++){Stream::TileRef ref{};ref.x=x;ref.z=z;ref.lod=0;const float mx=x*250.f+125,mz=z*250.f+125;if(mx<c.x0||mz<c.z0||mx>c.X1()||mz>c.Z1())continue;Real::woods(c,ref,trees);}
   for(const auto& t:trees)stands(t.at.x,t.at.y,t.at.z,t.size*.8f,true,t.size*.4f);}
  // A street may be drawn by the tile next door, so a miss is looked up there too.
  std::map<std::pair<int,int>,std::vector<V>> tiles;auto drawn=[&](int X,int Z,float px,float pz){
   auto& out=tiles[{X,Z}];if(out.empty()){Stream::TileRef ref{};ref.x=X;ref.z=Z;ref.lod=0;Real::mesh(ref,out);}
   const float x=px-X*250.f,z=pz-Z*250.f;
   for(size_t i=0;i+2<out.size();i+=3){const auto &A=out[i],&B=out[i+1],&C=out[i+2];if(std::min({A.x,B.x,C.x})>x||std::max({A.x,B.x,C.x})<x||std::min({A.z,B.z,C.z})>z||std::max({A.z,B.z,C.z})<z)continue;
    const float s=(B.x-A.x)*(z-A.z)-(B.z-A.z)*(x-A.x),t=(C.x-B.x)*(z-B.z)-(C.z-B.z)*(x-B.x),u=(A.x-C.x)*(z-C.z)-(A.z-C.z)*(x-C.x);if((s>=-.001f&&t>=-.001f&&u>=-.001f)||(s<=.001f&&t<=.001f&&u<=.001f))return true;}
   return false;};
  for(const auto& w:want){
   for(const auto& q:w.second){bool hit=drawn(w.first.first,w.first.second,q[0],q[1]);
    for(int o=0;o<9&&!hit;o++)if(o!=4)hit=drawn(w.first.first+o%3-1,w.first.second+o/3-1,q[0],q[1]);
    hole.put(!hit,q[0],c.terrain(q[0],q[1]),q[1]);}
   if(tiles.size()>60)tiles.clear();}
  printf("%s\n",v[a]);
  for(auto* t:{&house,&earth,&cut,&hole,&inHouse,&onRoad,&loose,&crown,&trainHouse,&trainRoad}){printf("  %-30s %6zu of %8zu  %.3f%%\n",t->what,t->bad,t->of,100.*t->bad/std::max<size_t>(1,t->of));if(loud&&t->bad<9)for(auto& q:t->where)printf("      %.2f,%.2f,%.2f\n",q[0],q[1],q[2]);else if(loud){std::map<std::pair<int,int>,int> m;for(auto& q:t->where)m[{int(q[0]/60),int(q[2]/60)}]++;std::vector<std::pair<int,std::pair<int,int>>> o;for(auto& q:m)o.push_back({q.second,q.first});std::sort(o.rbegin(),o.rend());for(size_t i=0;i<6&&i<o.size();i++)printf("      %d near %d,%d\n",o[i].first,o[i].second.first*60,o[i].second.second*60);}}
 }
}
