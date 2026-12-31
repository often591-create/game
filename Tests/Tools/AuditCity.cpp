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
 for(int a=1;a<n-(loud?1:0);a++){
  std::ifstream f(v[a],std::ios::binary);std::vector<uint8_t> d((std::istreambuf_iterator<char>(f)),{});auto& c=Real::city();
  float p[10]={0,0,3000,0,0,0,0,0,0,0};if(a>1||std::string(v[a]).find("yuzhong")==std::string::npos)c.settle(a,p,10);else c.settle(0,nullptr,0);
  if(!c.load(d.data(),d.size())){printf("%s does not load\n",v[a]);return 1;}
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
  std::vector<V> out;
  for(const auto& w:want){Stream::TileRef ref{};ref.x=w.first.first;ref.z=w.first.second;ref.lod=0;Real::mesh(ref,out);
   for(const auto& q:w.second){const float x=q[0]-ref.x*250.f,z=q[1]-ref.z*250.f;bool hit=false;
    for(size_t i=0;i+2<out.size()&&!hit;i+=3){const auto &A=out[i],&B=out[i+1],&C=out[i+2];if(std::min({A.x,B.x,C.x})>x||std::max({A.x,B.x,C.x})<x||std::min({A.z,B.z,C.z})>z||std::max({A.z,B.z,C.z})<z)continue;
     const float s=(B.x-A.x)*(z-A.z)-(B.z-A.z)*(x-A.x),t=(C.x-B.x)*(z-B.z)-(C.z-B.z)*(x-B.x),u=(A.x-C.x)*(z-C.z)-(A.z-C.z)*(x-C.x);hit=(s>=-.001f&&t>=-.001f&&u>=-.001f)||(s<=.001f&&t<=.001f&&u<=.001f);}
    hole.put(!hit,q[0],c.terrain(q[0],q[1]),q[1]);}}
  printf("%s\n",v[a]);
  for(auto* t:{&house,&earth,&cut,&hole}){printf("  %-30s %6zu of %8zu  %.3f%%\n",t->what,t->bad,t->of,100.*t->bad/std::max<size_t>(1,t->of));if(loud){std::map<std::pair<int,int>,int> m;for(auto& q:t->where)m[{int(q[0]/60),int(q[2]/60)}]++;std::vector<std::pair<int,std::pair<int,int>>> o;for(auto& q:m)o.push_back({q.second,q.first});std::sort(o.rbegin(),o.rend());for(size_t i=0;i<6&&i<o.size();i++)printf("      %d near %d,%d\n",o[i].first,o[i].second.first*60,o[i].second.second*60);}}
 }
}
