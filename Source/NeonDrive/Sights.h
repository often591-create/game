#pragma once
// The landmarks of the whole country, each where it really stands. One list for
// the hand-made cities (City::load) and for the world made from tiles (WorldBuild.h):
// who makes a piece of land asks here what stands in it. Shapes: Preview/Landmarks.h.
// Everything here is in true metres; City::finish() stretches it with the rest.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>
namespace ND { namespace Sights {
// halfW across, halfD deep; turn: degrees clockwise from north that its front looks
// to; clear: how far around it ordinary houses give way.
struct Sight {double lon,lat;int16_t kind;float halfW,halfD,height,turn,clear;const char* name;};
inline constexpr Sight List[]={
#include "SightsChina.inc"
#include "SightsAsia.inc"
 {0,0,0,0,0,0,0,0,""}}; // The end: never placed.
inline constexpr size_t Count=sizeof(List)/sizeof(List[0])-1;
inline constexpr int Newest=120; // The highest kind there is a shape for.

// One of them in the metres of a map: x east, z north.
struct Spot {int n;float x,z,w,d,height,turn,clear;
 const Sight& sight()const{return List[n];}
 // u across, v to the front.
 std::array<float,2> put(float u,float v)const{const float s=std::sin(turn),k=std::cos(turn);return {x+u*k+v*s,z-u*s+v*k};}
 // The outline, clockwise from above; its first side runs towards the front, as Landmarks.h wants it.
 std::array<float,2> corner(int i)const{return put(i<2?-w:w,i==1||i==2?d:-d);}
 // How far a point is from the outline, 0 inside.
 float away(float X,float Z)const{const float s=std::sin(turn),k=std::cos(turn),a=X-x,b=Z-z,u=std::max(0.f,std::abs(a*k-b*s)-w),v=std::max(0.f,std::abs(a*s+b*k)-d);return std::hypot(u,v);}
 // Whether a line comes nearer to it than room.
 bool meets(float ax,float az,float bx,float bz,float room)const{
  const float s=std::sin(turn),k=std::cos(turn),u0=(ax-x)*k-(az-z)*s,v0=(ax-x)*s+(az-z)*k,du=(bx-ax)*k-(bz-az)*s,dv=(bx-ax)*s+(bz-az)*k;float a=0,b=1;
  for(const auto& q:{std::array<float,3>{u0,du,w+room},std::array<float,3>{v0,dv,d+room}}){
   if(std::abs(q[1])<1e-6f){if(std::abs(q[0])>=q[2])return false;continue;}
   float t0=(-q[2]-q[0])/q[1],t1=(q[2]-q[0])/q[1];if(t0>t1)std::swap(t0,t1);a=std::max(a,t0);b=std::min(b,t1);if(a>=b)return false;}
  return true;
 }
 // Whether an ordinary house with this outline gives way: its middle is near, or the two overlap.
 template<class At> bool clears(int n,At&& at)const{
  float mx=0,mz=0;for(int i=0;i<n;i++){const auto p=at(i);mx+=p[0]/n;mz+=p[1]/n;if(away(p[0],p[1])<.5f)return true;}
  if(std::hypot(mx-x,mz-z)<clear)return true;if(std::hypot(mx-x,mz-z)>clear+900.f)return false;
  bool in=false;for(int i=0,j=n-1;i<n;j=i++){const auto p=at(i),q=at(j);if(meets(p[0],p[1],q[0],q[1],0))return true;
   if((p[1]>z)!=(q[1]>z)&&x<(q[0]-p[0])*(z-p[1])/(q[1]-p[1])+p[0])in=!in;}
  return in;
 }
};
struct Street {float ax,az,bx,bz,half;};
constexpr float Shift=25.f; // How far one may be moved off a carriageway.
// The map draws streets by their class and not by their kerbs, so one may touch a
// landmark that in truth stands clear of it. Then it makes room: a few metres aside, or
// somewhat smaller. False if there is no way: it would stand in the street.
inline bool settle(Spot& s,const std::vector<Street>& all){
 std::vector<Street> near_;const float R=std::hypot(s.w,s.d)+Shift;for(const auto& q:all){const Spot wide{s.n,s.x,s.z,R,R,0,0,0};if(wide.meets(q.ax,q.az,q.bx,q.bz,q.half))near_.push_back(q);}
 auto free_=[&](const Spot& t){for(const auto& q:near_)if(t.meets(q.ax,q.az,q.bx,q.bz,q.half+.6f))return false;return true;};
 for(float size:{1.f,.88f,.75f,.62f})for(float r=0;r<=Shift+.1f;r+=5.f)for(int i=0;i<(r>0?16:1);i++){
  Spot t=s;t.w*=size;t.d*=size;t.height*=.5f+.5f*size;t.x+=r*std::sin(i*.3926991f);t.z+=r*std::cos(i*.3926991f);if(free_(t)){s=t;return true;}}
 return false;
}
// All whose outline lies inside a map around lon,lat (metres as Atlas::Frame counts them).
inline std::vector<Spot> within(double lon,double lat,float x0,float z0,float x1,float z1,float margin){
 const double kx=111320.0*std::cos(lat*3.14159265358979323846/180.0),kz=110860.0;std::vector<Spot> out;
 for(size_t i=0;i<Count;i++){const auto& q=List[i];const double X=(q.lon-lon)*kx,Z=(q.lat-lat)*kz;const float r=std::hypot(q.halfW,q.halfD)+margin;
  if(X-r<x0||X+r>x1||Z-r<z0||Z+r>z1)continue;out.push_back({int(i),float(X),float(Z),q.halfW,q.halfD,q.height,q.turn*.0174532925f,q.clear});}
 return out;
}

// Where the hand-made cities lie; their files do not say. The number is that of
// index5.txt, the box west, east, south, north as in Tests/Tools/cities.py.
struct Town {int id;double lon,lat;float box[4];};
inline constexpr Town Towns[]={
#include "SightsTowns.inc"
};
inline const Town* town(int id,float x0,float x1,float z0,float z1){
 const Town* only=nullptr;int n=0;
 for(const auto& t:Towns)if(std::abs(t.box[0]-x0)<30&&std::abs(t.box[1]-x1)<30&&std::abs(t.box[2]-z0)<30&&std::abs(t.box[3]-z1)<30){if(t.id==id)return &t;only=&t;n++;}
 return n==1?only:nullptr; // A tool that does not know the number.
}
// How high it stands: on the mean of the ground, but never so that its foot, which goes
// on seven metres below, would hang over the lowest corner.
template<class Ground> void stand(const Spot& s,Ground&& ground,float& base,float& front){
 float lo=1e9f,sum=0;int n=0;for(int i=0;i<4;i++)for(int k=0;k<6;k++){const auto p=s.corner(i),q=s.corner((i+1)&3);const float t=k/6.f,y=ground(p[0]+t*(q[0]-p[0]),p[1]+t*(q[1]-p[1]));lo=std::min(lo,y);sum+=y;n++;}
 front=std::clamp(sum/n,lo,lo+5.5f);base=lo-1.f;
}
// A Real::Building at the end of a city's list.
template<class City> void add(City& c,const Spot& s,float base,float front){
 typename std::remove_reference<decltype(c.buildings[0])>::type b{};b.corner=int(c.corners.size());b.corners=4;b.base=base;b.front=front;b.top=front+s.height;b.seed=b.mark(s.sight().kind);
 for(int i=0;i<4;i++)c.corners.push_back(s.corner(i));c.buildings.push_back(b);
}
// Into a hand-made city as it came from its file, before anything is stretched.
template<class City> void place(City& c){
 const float X1=c.x0+(c.nx-1)*c.cell,Z1=c.z0+(c.nz-1)*c.cell;const Town* t=town(c.id,c.x0,X1,c.z0,Z1);if(!t)return;
 auto all=within(t->lon,t->lat,c.x0,c.z0,X1,Z1,Shift+10.f);if(all.empty())return;
 auto at=[&](const auto& e,int k){return c.points[c.ids[e.first+k]];};
 // The file has some of them already, and keeps those.
 const size_t own=c.buildings.size();
 for(size_t i=0;i<own;i++){const auto& b=c.buildings[i];const int kind=b.style();if(!kind)continue;float x=0,z=0;for(int k=0;k<b.corners;k++){x+=c.corners[b.corner+k][0]/b.corners;z+=c.corners[b.corner+k][1]/b.corners;}
  all.erase(std::remove_if(all.begin(),all.end(),[&](const Spot& s){const float d=std::hypot(s.x-x,s.z-z);return d<60.f||(c.id&&s.sight().kind==kind&&d<250.f);}),all.end());}
 // A yard or a footpath across one of them goes; a street stays where it is.
 auto crosses=[&](const auto& e,const Spot& s,float room){for(int k=0;k+1<e.count;k++){const auto a=at(e,k),b=at(e,k+1);if(s.meets(a.x,a.z,b.x,b.z,room))return true;}return false;};
 std::vector<Street> streets;for(const auto& e:c.edges)if(e.kind<5&&!e.tunnel())for(int k=0;k+1<e.count;k++){const auto a=at(e,k),b=at(e,k+1);streets.push_back({a.x,a.z,b.x,b.z,e.width*.5f});}
 all.erase(std::remove_if(all.begin(),all.end(),[&](Spot& s){return !settle(s,streets);}),all.end());if(all.empty())return;
 c.edges.erase(std::remove_if(c.edges.begin(),c.edges.end(),[&](const auto& e){if(e.kind<5||e.tunnel())return false;for(const auto& s:all)if(crosses(e,s,e.width*.5f+.5f))return true;return false;}),c.edges.end());
 c.buildings.erase(std::remove_if(c.buildings.begin(),c.buildings.end(),[&](const auto& b){if(b.style())return false;
  for(const auto& s:all)if(std::abs(c.corners[b.corner][0]-s.x)<1000.f&&std::abs(c.corners[b.corner][1]-s.z)<1000.f&&s.clears(b.corners,[&](int i){return c.corners[b.corner+i];}))return true;return false;}),c.buildings.end());
 for(const auto& s:all){
  const float r=std::hypot(s.w,s.d)+12.f;const int i0=std::max(0,int((s.x-r-c.x0)/c.cell)),i1=std::min(c.nx-1,int((s.x+r-c.x0)/c.cell)+1),j0=std::max(0,int((s.z-r-c.z0)/c.cell)),j1=std::min(c.nz-1,int((s.z+r-c.z0)/c.cell)+1);
  // One that really stands in the water gets dry ground under its feet.
  for(int j=j0;j<=j1;j++)for(int i=i0;i<=i1;i++){const float d=s.away(c.x0+i*c.cell,c.z0+j*c.cell);auto& h=c.heights[size_t(j)*c.nx+i];auto& k=c.cover[size_t(j)*c.nx+i];if(d<c.cell&&h*c.scale<1.f){h=int16_t(std::lround(1.2f/c.scale));if(k==2)k=0;}}
  float base,front;stand(s,[&](float x,float z){const float u=std::clamp((x-c.x0)/c.cell,0.f,c.nx-1.001f),v=std::clamp((z-c.z0)/c.cell,0.f,c.nz-1.001f);const int i=int(u),j=int(v);const float f=u-i,g=v-j;const int16_t* p=&c.heights[size_t(j)*c.nx+i];
   return ((p[0]*(1-f)+p[1]*f)*(1-g)+(p[c.nx]*(1-f)+p[c.nx+1]*f)*g)*c.scale;},base,front);
  add(c,s,base,front);
 }
}
}}
