#pragma once
#include "WorldTypes.h"
#include "Sights.h"
#include <array>
#include <cstring>
#include <memory>
#include <string>

// A real city, made by Tests/Tools/real_city.py from open map data. It is a
// region of its own: roads bend and cross over each other, and the ground has
// height. Everything asks this file where things are; nothing here draws.
namespace ND { namespace Real {
constexpr int64_t Region=7000000; // regionX of the city, regionZ is 0.
inline bool here(int64_t rx,int64_t rz){return rx==Region&&rz==0;}
constexpr float Kerb=2.6f,KerbRise=.14f,DeckDepth=1.3f,Clear=4.6f;

// The map is true to scale, the drive is not: twice as wide in every direction,
// so that streets have room for a fast car, and a third higher. The data file
// stays in real metres; load() stretches it.
constexpr float Wide=2.f,Tall=1.3f,LaneWidth=4.2f;
struct P3 {float x,y,z;};
struct Edge {int first;uint16_t count;uint8_t kind,flags;float width;int16_t name;int16_t pad;
 bool oneway()const{return flags&1;}bool bridge()const{return flags&2;}bool tunnel()const{return flags&4;}bool link()const{return flags&8;}
 bool fast()const{return (flags&22)==16;}}; // A motorway on the ground, only known in the streamed world: a guard rail, no footway.
struct Building {int corner,tri;uint16_t corners,tris;float base,top,front;uint32_t seed;bool known()const{return seed&1;}
 // Three bits hold a style, and apps up to 1.2 read no more than those. A landmark they
 // do not know keeps its kind above them, under a mark no other house has, with the
 // style they shall draw instead (0: a plain house) still in the three bits.
 static constexpr uint32_t Own=0x58524F;static constexpr int NewestMark=20;
 // Landmarks of the country-wide list (Sights.h) are only put in when a map is loaded.
 // They have no triangles of a roof, which every house of a file has, and room for more kinds.
 static constexpr uint32_t Placed=0x9D5A7;
 static uint32_t mark(int kind){return Placed<<12|uint32_t(kind)<<4|1u;}
 int placed()const{return !tris&&corners==4&&seed>>12==Placed?int(seed>>4&255):0;}
 int own()const{if(const int k=placed())return k;const int k=seed>>4&31;return seed>>9==Own&&corners==4&&k>7&&k<=NewestMark?k:0;}
 int style()const{const int k=own();return k?k:seed>>1&7;}};
static_assert(sizeof(Edge)==16&&sizeof(Building)==28,"file layout");
struct Seg {int edge,k;};          // Points k and k+1 of an edge.
struct Wall {float x0,z0,x1,z1,low,high;}; // Solid from low to high.
struct Arm {int edge;bool out;};   // An edge at a node, leaving along it or not.

inline float rough(int i,int j){uint32_t h=uint32_t(i)*73856093u^uint32_t(j)*19349663u;h*=2654435761u;h^=h>>15;return float(h>>8&0xffff)/65535.f;}
struct Ground {float y=0,nx=0,ny=1,nz=0;int edge=-1,k=0;float t=0,lateral=0;bool wet=false;};

// Where one can start: x, z, heading, hour, and whether it is off the road.
// Same order as RealMap.PLACE.
inline constexpr float Places[][5]={
 {-646,1668,1.36f,20.f},{-508,2648,2.77f,19.6f},{-770,524,.35f,19.2f,1},{1578,1920,0,18.2f},{2480,550,-1.28f,19.3f},
 {-178,3506,-2.58f,20.f},{-5268,1164,1.79f,10.f},{1526,1484,0,17.5f},{-2726,2854,.11f,16.f},{-1708,228,-2.66f,21.f},
 {-5790,-1880,.03f,17.f},{-4146,2460,1.82f,19.4f},{994,94,.62f,17.5f},
 {-9408,4252,2.52f,20.f},{330,6895,-1.65f,18.4f},{-5775,-1515,3.11f,19.5f},{-9741,-7640,1.57f,17.f},{-8709,-5526,-2.86f,20.f},{-2572,-5764,-.66f,18.f},
 {-11556,-1373,-1.49f,16.f},{-11890,-11527,-.75f,20.f},{-13053,4217,-2.64f,17.8f},{10905,803,3.05f,17.5f},{-16901,553,3.05f,8.f},{1629,-2246,3.1f,16.5f}
};
// What lies in every bucket, one list behind the other. A list of lists would
// take a hundred megabytes for a map of this size.
template<class T> struct Listed {const T* a;const T* b;const T* begin()const{return a;}const T* end()const{return b;}bool empty()const{return a==b;}size_t size()const{return size_t(b-a);}const T& operator[](size_t i)const{return a[i];}};
template<class T> struct Buckets {
 std::vector<uint32_t> start;std::vector<T> items;std::vector<std::pair<uint32_t,T>> loose;
 void open(size_t n){start.assign(n+1,0);items.clear();loose.clear();}
 void put(size_t at,const T& v){loose.push_back({uint32_t(at),v});}
 void close(){
  for(const auto& q:loose)start[q.first+1]++;
  for(size_t i=1;i<start.size();i++)start[i]+=start[i-1];
  items.resize(loose.size());auto next=start;for(const auto& q:loose)items[next[q.first]++]=q.second;
  loose=std::vector<std::pair<uint32_t,T>>();
 }
 Listed<T> operator[](size_t i)const{return {items.data()+start[i],items.data()+start[i+1]};}
};
// A wall reaches into several buckets but is kept once.
struct Walls {
 std::vector<Wall> all;Buckets<uint32_t> at;
 struct Step {const Wall* w;const uint32_t* i;const Wall& operator*()const{return w[*i];}Step& operator++(){++i;return *this;}bool operator!=(const Step& o)const{return i!=o.i;}};
 struct Row {const Wall* w;Listed<uint32_t> l;Step begin()const{return {w,l.a};}Step end()const{return {w,l.b};}bool empty()const{return l.empty();}size_t size()const{return l.size();}};
 Row operator[](size_t i)const{return {all.data(),at[i]};}
};
struct City {
 bool ready=false;
 // Made from map tiles while driving (WorldBuild.h): water lies on the ground
 // wherever cover says so, not at one level, and beyond the loaded tiles there
 // is a coarse terrain to the horizon.
 bool open=false;double originLon=0,originLat=0;
 int farN=0;float farX=0,farZ=0,farCell=500;std::vector<float> far_;
 bool watery(float x,float z)const{return outside(x,z)?farN>1&&farAt(x,z)<=-level*Tall+.7f:covered(x,z)==2;}
 float farAt(float x,float z)const{
  const float u=sat((x-farX)/farCell,0.f,farN-1.001f),v=sat((z-farZ)/farCell,0.f,farN-1.001f);const int i=int(u),j=int(v);const float s=u-i,t=v-j;
  const float* p=&far_[size_t(j)*farN+i];return (p[0]*(1-s)+p[1]*s)*(1-t)+(p[farN]*(1-s)+p[farN+1]*s)*t;
 }
 // Chongqing is 0 and comes with the game. Others are fetched, see Towns.java.
 int id=0;uint32_t version=0;std::vector<std::array<float,5>> places;
 float heartX=-600,heartZ=700,paved=1300; // Within this all ground is paved from wall to wall.
 bool left=false; // Cars keep to the left, as in Japan and Hong Kong.
 // What grows and lies beside the road, and from which height on there is snow.
 enum Lands {Lush,Desert,Steppe,Winter,Alpine,Mountain};int land=Lush;float snowline=1e9f,scale=.02f,peak=0;
 // Ground as the shader knows it: the kind of land, and in the fraction how much
 // snow lies there. 0 is the green hills of the south.
 float ground_(float y)const{return land?land+.02f+.93f*sat((y-snowline)/(.10f*snowline+60.f)+.5f):0.f;}
 // The first five numbers: middle and radius of the paved heart, 1 for traffic on
 // the left, land*100000 plus the snowline in metres above the water. Then the places.
 void settle(int which,const float* p,size_t n){
  id=which;open=false;farN=0;far_.clear();originLon=originLat=0;places.clear();heartX=-600;heartZ=700;paved=1300;left=false;land=Lush;snowline=1e9f;
  if(!which||n<10||n%5){id=0;for(const auto& q:Places)places.push_back({q[0],q[1],q[2],q[3],q[4]});return;}
  heartX=p[0];heartZ=p[1];paved=std::max(0.f,p[2]);left=p[3]>.5f;{const int k=int(p[4]+.5f);land=std::clamp(k/100000,0,5);if(land&&k%100000)snowline=float(k%100000)*Tall;}for(size_t i=5;i<n;i+=5)places.push_back({p[i],p[i+1],p[i+2],p[i+3],p[i+4]});
 }
 // What is a tower of Landmarks.h. In Chongqing the styles of the file mean other things.
 int landmark(const Building& b)const{return id?b.style():b.placed();}
 bool plain=false; // For tools that write the file back: only what it holds.
 int nx=0,nz=0;float x0=0,z0=0,cell=5,level=0;
 std::vector<int16_t> heights;std::vector<uint8_t> cover;
 std::vector<P3> points;std::vector<Edge> edges;std::vector<int> ids;
 std::vector<Building> buildings;std::vector<std::array<float,2>> corners;std::vector<uint16_t> tris;
 std::vector<std::string> names;
 std::vector<std::vector<Arm>> arms;   // By point; only junctions have any.
 // Buckets of 25 m for driving, tiles of 250 m for drawing.
 static constexpr float Bucket=25.f;int bx=0,bz=0;
 Buckets<Seg> segs;Walls walls;Buckets<int> roofs;

 const P3& at(const Edge& e,int k)const{return points[ids[e.first+k]];}
 float X1()const{return x0+(nx-1)*cell;}float Z1()const{return z0+(nz-1)*cell;}
 bool load(const uint8_t* p,size_t size){
  auto take=[&](void* to,size_t n){if(size<n)return false;std::memcpy(to,p,n);p+=n;size-=n;return true;};
  char magic[4];int h[11];float f[4];ready=false;version++;if(places.empty())settle(0,nullptr,0);
  if(!take(magic,4)||std::memcmp(magic,"NDRC",4)||!take(h,44)||!take(f,16)||h[0]<1||h[0]>3)return false;
  scale=h[0]==3?.15f:h[0]==2?.1f:.02f; // Mountains are stored in coarser steps.
  nx=h[1];nz=h[2];x0=f[0];z0=f[1];cell=f[2];level=f[3];
  auto fill=[&](auto& v,size_t n){v.resize(n);return take(v.data(),n*sizeof(v[0]));};
  std::vector<char> text;
  if(nx<2||nz<2||nx>4000||nz>4000||!fill(heights,size_t(nx)*nz)||!fill(cover,size_t(nx)*nz)||!fill(points,h[3])||!fill(edges,h[4])||!fill(ids,h[5])||
     !fill(buildings,h[6])||!fill(corners,h[7])||!fill(tris,h[8])||!fill(text,h[10]))return false;
  // Every number that points somewhere has to stay inside.
  const auto& P=points;const auto& Q=ids;if(size||text.empty()||text.back())return false;
  for(int i:Q)if(i<0||size_t(i)>=P.size())return false;
  for(const auto& e:edges)if(e.first<0||e.count<2||size_t(e.first)+e.count>Q.size()||e.name<0||e.name>=h[9])return false;
  for(const auto& b:buildings)if(b.corner<0||b.tri<0||b.corners<3||size_t(b.corner)+b.corners>corners.size()||size_t(b.tri)+b.tris>tris.size())return false;
  // What ClearStreets took away.
  buildings.erase(std::remove_if(buildings.begin(),buildings.end(),[](const Building& b){return b.top<=b.base;}),buildings.end());
  names.clear();for(size_t i=0;i<text.size();){names.emplace_back(&text[i]);i+=names.back().size()+1;}
  if(!plain)Sights::place(*this);
  finish();return ready;
 }
 // From true metres, however they came, to a city one can drive in.
 void finish(){
  peak=0;for(int16_t v:heights)peak=std::max(peak,float(v)*scale*Tall);
  stretch();
  arms.assign(points.size(),{});
  for(size_t i=0;i<edges.size();i++){const auto& e=edges[i];arms[ids[e.first]].push_back({int(i),true});arms[ids[e.first+e.count-1]].push_back({int(i),false});}
  index();
  ready=true;
 }
 void stretch(){
  x0*=Wide;z0*=Wide;cell*=Wide;for(auto& p:points){p.x*=Wide;p.z*=Wide;p.y*=Tall;}
  // Houses grow a little less than the streets between them.
  for(auto& b:buildings){
   float x=0,z=0;for(int k=0;k<b.corners;k++){x+=corners[b.corner+k][0]/b.corners;z+=corners[b.corner+k][1]/b.corners;}
   const float grow=b.style()?Wide:Wide*.92f;for(int k=0;k<b.corners;k++){auto& q=corners[b.corner+k];q={x*Wide+(q[0]-x)*grow,z*Wide+(q[1]-z)*grow};}
   b.base*=Tall;b.top*=Tall;b.front*=Tall;
  }
  // A point between every two, on a curve through its neighbours, so bends
  // stay as smooth as they were.
  std::vector<int> all;all.reserve(ids.size()*2);
  for(auto& e:edges){
   const int from=int(all.size()),n=e.count;auto p=[&](int k){return points[ids[e.first+std::clamp(k,0,n-1)]];};
   for(int k=0;k<n;k++){
    all.push_back(ids[e.first+k]);if(k+1==n)break;
    const P3 a=p(k-1),b=p(k),c=p(k+1),d=p(k+2);auto mid=[](float a,float b,float c,float d){return (9.f*(b+c)-a-d)/16.f;};
    all.push_back(int(points.size()));points.push_back({mid(a.x,b.x,c.x,d.x),mid(a.y,b.y,c.y,d.y),mid(a.z,b.z,c.z,d.z)});
   }
   e.first=from;e.count=uint16_t(all.size()-from);e.width*=Wide;
  }
  ids=std::move(all);
 }
 int bucket(float x,float z)const{
  const int i=std::clamp(int((x-x0)/Bucket),0,bx-1),j=std::clamp(int((z-z0)/Bucket),0,bz-1);return j*bx+i;
 }
 template<class T> void spread(Buckets<T>& to,const T& v,float ax,float az,float cx,float cz,float r){
  const int i0=std::clamp(int((std::min(ax,cx)-r-x0)/Bucket),0,bx-1),i1=std::clamp(int((std::max(ax,cx)+r-x0)/Bucket),0,bx-1);
  const int j0=std::clamp(int((std::min(az,cz)-r-z0)/Bucket),0,bz-1),j1=std::clamp(int((std::max(az,cz)+r-z0)/Bucket),0,bz-1);
  for(int j=j0;j<=j1;j++)for(int i=i0;i<=i1;i++)to.put(size_t(j)*bx+i,v);
 }
 // The verge or footway beside a road, up to the parapet of a bridge.
 static float verge(const Edge& e){return e.bridge()||e.tunnel()?.75f:e.kind==5||e.link()?.9f:Kerb;}
 // Whether another road leaves here, so that a parapet must stay open.
 bool opens(int edge,float x,float y,float z,float reach)const{
  for(const auto& s:segs[bucket(x,z)]){
   if(s.edge==edge)continue;
   const auto& e=edges[s.edge];const auto& a=at(e,s.k);const auto& b=at(e,s.k+1);
   const float vx=b.x-a.x,vz=b.z-a.z,t=sat(((x-a.x)*vx+(z-a.z)*vz)/std::max(1e-4f,vx*vx+vz*vz));
   if(std::abs(a.y+t*(b.y-a.y)-y)<2.5f&&std::hypot(x-a.x-t*vx,z-a.z-t*vz)<e.width*.5f+reach)return true;
  }
  return false;
 }
 // Whether anything from y up to y+high at this spot would stand in, or
 // stick through, the carriageway of any road.
 bool blocks(float x,float y,float z,float high,float reach)const{
  for(const auto& s:segs[bucket(x,z)]){
   const auto& e=edges[s.edge];const auto& a=at(e,s.k);const auto& b=at(e,s.k+1);
   const float vx=b.x-a.x,vz=b.z-a.z,t=sat(((x-a.x)*vx+(z-a.z)*vz)/std::max(1e-4f,vx*vx+vz*vz)),h=a.y+t*(b.y-a.y);
   if(h>y-2.5f&&h<y+high+.5f&&std::hypot(x-a.x-t*vx,z-a.z-t*vz)<e.width*.5f+reach)return true;
  }
  return false;
 }
 void index(){
  bx=int((X1()-x0)/Bucket)+1;bz=int((Z1()-z0)/Bucket)+1;
  const size_t n_=size_t(bx)*bz;segs.open(n_);walls.at.open(n_);walls.all.clear();roofs.open(n_);
  auto raise=[&](const Wall& w){walls.all.push_back(w);spread(walls.at,uint32_t(walls.all.size()-1),w.x0,w.z0,w.x1,w.z1,2.f);};
  // The Liberation Monument stands on steps 8.6 m around its middle. The outline
  // in the data is that of the whole place, and nothing visible is there.
  if(!id)for(const auto& b:buildings)if(b.style()==5&&!b.placed()&&b.corners>0){
   float x=0,z=0,r=0;for(int k=0;k<b.corners;k++){x+=corners[b.corner+k][0]/b.corners;z+=corners[b.corner+k][1]/b.corners;}
   for(int k=0;k<b.corners;k++)r=std::max(r,std::hypot(corners[b.corner+k][0]-x,corners[b.corner+k][1]-z));
   if(r>8.6f)for(int k=0;k<b.corners;k++){auto& q=corners[b.corner+k];q[0]=x+(q[0]-x)*8.6f/r;q[1]=z+(q[1]-z)*8.6f/r;}
  }
  for(size_t i=0;i<edges.size();i++)for(int k=0;k+1<edges[i].count;k++){
   const auto& a=at(edges[i],k);const auto& b=at(edges[i],k+1);
   spread(segs,Seg{int(i),k},a.x,a.z,b.x,b.z,edges[i].width*.5f+verge(edges[i])+1.f);
  }
  segs.close();
  for(size_t n=0;n<buildings.size();n++){
   const auto& b=buildings[n];if(b.corners<3)continue;float x=1e9f,z=1e9f,X=-1e9f,Z=-1e9f;
   for(int k=0;k<b.corners;k++){const auto& p=corners[b.corner+k];x=std::min(x,p[0]);X=std::max(X,p[0]);z=std::min(z,p[1]);Z=std::max(Z,p[1]);}
   const int i0=std::clamp(int((x-x0)/Bucket),0,bx-1),i1=std::clamp(int((X-x0)/Bucket),0,bx-1),j0=std::clamp(int((z-z0)/Bucket),0,bz-1),j1=std::clamp(int((Z-z0)/Bucket),0,bz-1);
   for(int j=j0;j<=j1;j++)for(int i=i0;i<=i1;i++)roofs.put(size_t(j)*bx+i,int(n));
  }
  roofs.close();
  for(const auto& b:buildings)for(int k=0;k<b.corners;k++){
   const auto& p=corners[b.corner+k];const auto& q=corners[b.corner+(k+1)%b.corners];
   raise(Wall{p[0],p[1],q[0],q[1],b.base,b.top});
  }
  for(const auto& b:buildings)attic(b,[&](const Box& q){
   // As solid as the house below them.
   const float w=q.w,l=q.kind==1?q.w:q.l;const float X[4]={-1,1,1,-1},Z[4]={-1,-1,1,1};
   for(int k=0;k<4;k++){const int n=(k+1)%4;const float ax=q.x+q.ux*l*X[k]-q.uz*w*Z[k],az=q.z+q.uz*l*X[k]+q.ux*w*Z[k],cx=q.x+q.ux*l*X[n]-q.uz*w*Z[n],cz=q.z+q.uz*l*X[n]+q.ux*w*Z[n];
    raise(Wall{ax,az,cx,cz,b.top-.2f,b.top+q.h});}
  });
  for(size_t i=0;i<edges.size();i++){
   const auto& e=edges[i];if(!e.bridge()&&!e.tunnel())continue; // The rail of a motorway is only drawn: nobody is to be locked in between two.
   for(int k=0;k+1<e.count;k++)for(int side:{-1,1}){
    fence(int(i),k,side,[&](const P3& a,const P3& b){
    const float up=e.tunnel()?bank(a,b)-.1f:1.1f;
    raise(Wall{a.x,a.z,b.x,b.z,std::min(a.y,b.y)-.6f,std::max(a.y,b.y)+up});});
   }
  }
  walls.at.close();walls.all.shrink_to_fit();
 }
 // Direction across an edge at one of its points, averaged over the bend.
 void across(const Edge& e,int k,float& rx,float& rz)const{
  const auto& a=at(e,std::max(0,k-1));const auto& b=at(e,std::min(e.count-1,k+1));
  const float dx=b.x-a.x,dz=b.z-a.z,l=1.f/std::max(1e-4f,std::hypot(dx,dz));rx=dz*l;rz=-dx*l;
 }
 // A piece of bridge railing or tunnel wall, unless a road joins there or the
 // deck has come down to the ground.
 bool parapet(int edge,int k,int side,P3& a,P3& b)const{
  const auto& e=edges[edge];const float w=side*(e.width*.5f+verge(e));float rx,rz;
  a=at(e,k);b=at(e,k+1);across(e,k,rx,rz);a.x+=rx*w;a.z+=rz*w;across(e,k+1,rx,rz);b.x+=rx*w;b.z+=rz*w;
  const float mx=.5f*(a.x+b.x),my=.5f*(a.y+b.y),mz=.5f*(a.z+b.z);
  if(opens(edge,mx,my,mz,.4f)||opens(edge,a.x,a.y,a.z,-.2f)||opens(edge,b.x,b.y,b.z,-.2f))return false;
  const float g=terrain(mx,mz);
  return e.fast()||(e.tunnel()?g>my+.25f:g<my-1.0f);
 }
 // The same for the whole piece. Where another tunnel branches off its wall
 // still runs up to the point of the fork, in short lengths.
 template<class F> void fence(int edge,int k,int side,F&& put)const{
  P3 a,b;if(parapet(edge,k,side,a,b)){put(a,b);return;}
  if(!edges[edge].tunnel())return;
  constexpr int parts=12;bool on=false;P3 from{},last{};
  for(int i=0;i<=parts;i++){
   const float t=float(i)/parts;const P3 p{a.x+t*(b.x-a.x),a.y+t*(b.y-a.y),a.z+t*(b.z-a.z)};
   const bool stands=terrain(p.x,p.z)>p.y+.25f&&!opens(edge,p.x,p.y,p.z,-.10f);
   if(stands&&!on){on=true;from=p;}else if(!stands&&on){on=false;if(from.x!=last.x||from.z!=last.z)put(from,last);}
   last=p;
  }
  if(on&&(from.x!=last.x||from.z!=last.z))put(from,last);
 }
 // The wall of a tunnel, or of the cutting before it: no higher than the bank.
 float bank(const P3& a,const P3& b)const{return sat(std::max(terrain(a.x,a.z)-a.y,terrain(b.x,b.z)-b.y)+.7f,.9f,5.1f);}
 float sample(int i,int j)const{return heights[size_t(std::clamp(j,0,nz-1))*nx+std::clamp(i,0,nx-1)]*(scale*Tall);}
 bool outside(float x,float z)const{return x<x0||z<z0||x>X1()||z>Z1();}
 // Beyond the edge of the map its last metres go on, then turn into hills.
 float beyond(float x,float z)const{
  const float ax=sat(x,x0+.02f,X1()-.02f),az=sat(z,z0+.02f,Z1()-.02f),out=std::hypot(x-ax,z-az);
  float y=terrain(ax,az);if(out<=.05f)return y;
  if(farN>1){const float t=sat(out/900.f);return y+(farAt(x,z)-y)*t*t*(3-2*t);}
  // Away from the edge only its broad shape counts, or every bump of the last
  // metre would become a ridge, and every river bank a cliff.
  float mean=0,river=0;for(float o:{-240.f,-140.f,-60.f,60.f,140.f,240.f})for(int k=0;k<2;k++){
   const float q=terrain(sat(x+(k?o:0.f),x0+.02f,X1()-.02f),sat(z+(k?0.f:o),z0+.02f,Z1()-.02f));mean+=q/12;river+=sat(-q*.5f)/12;}
  y+=(mean-y)*sat(out/160.f);
  const float a=x*.0013f,b=z*.0013f;const int i=int(std::floor(a)),j=int(std::floor(b));float u=a-i,v=b-j;u=u*u*(3-2*u);v=v*v*(3-2*v);
  const float hill=(rough(i,j)*(1-u)+rough(i+1,j)*u)*(1-v)+(rough(i,j+1)*(1-u)+rough(i+1,j+1)*u)*v;
  const float t=sat(out/(800.f+1800.f*river));
  return y+(22.f+210.f*hill*sat(out/2200.f)-y)*t*t*(3-2*t);
 }
 float terrain(float x,float z,float* gx=nullptr,float* gz=nullptr)const{
  if(outside(x,z)){
   const float u=(x-x0)/cell,v=(z-z0)/cell;const int i=int(std::floor(u)),j=int(std::floor(v));const float s=u-i,t=v-j,X=x0+i*cell,Z=z0+j*cell;
   const float a=beyond(X,Z),b=beyond(X+cell,Z),c=beyond(X,Z+cell),d=beyond(X+cell,Z+cell);float px,pz;
   if(s>=t){px=b-a;pz=d-b;}else{px=d-c;pz=c-a;}
   if(gx)*gx=px/cell;if(gz)*gz=pz/cell;return a+s*px+t*pz;
  }
  const float u=sat((x-x0)/cell,0.f,nx-1.001f),v=sat((z-z0)/cell,0.f,nz-1.001f);const int i=int(u),j=int(v);const float s=u-i,t=v-j;
  const float a=sample(i,j),b=sample(i+1,j),c=sample(i,j+1),d=sample(i+1,j+1);
  // The same two triangles that are drawn.
  float y,px,pz;
  if(s>=t){px=b-a;pz=d-b;y=a+s*px+t*pz;}else{px=d-c;pz=c-a;y=a+s*px+t*pz;}
  if(gx)*gx=px/cell;if(gz)*gz=pz/cell;
  return y;
 }
 // Grass beyond the edge, whatever its last field was.
 uint8_t covered(float x,float z)const{return outside(x,z)?uint8_t(1):cover[size_t(std::clamp(int((z-z0)/cell+.5f),0,nz-1))*nx+std::clamp(int((x-x0)/cell+.5f),0,nx-1)];}
 // Whether people live around here: out in the open there are no street lamps
 // and nobody walks.
 bool settled(float x,float z)const{
  if(!land&&!open)return true;const int i0=std::clamp(int((x-x0)/Bucket),0,bx-1),j0=std::clamp(int((z-z0)/Bucket),0,bz-1);
  for(int j=std::max(0,j0-5);j<=std::min(bz-1,j0+5);j++)for(int i=std::max(0,i0-5);i<=std::min(bx-1,i0+5);i++)if(!roofs[size_t(j)*bx+i].empty())return true;
  return false;
 }
 // How steep the broad shape of the land is, without its bumps.
 std::array<float,2> lie(float x,float z,float r)const{return {(beyond(x+r,z)-beyond(x-r,z))/(2*r),(beyond(x,z+r)-beyond(x,z-r))/(2*r)};}
 bool inside(const Building& b,float x,float z)const{
  bool in=false;for(int k=0,j=b.corners-1;k<b.corners;j=k++){const auto& p=corners[b.corner+k];const auto& q=corners[b.corner+j];
   if((p[1]>z)!=(q[1]>z)&&x<(q[0]-p[0])*(z-p[1])/(q[1]-p[1])+p[0])in=!in;}
  return in;
 }
 // What stands on a flat roof: the head of the stairs, a tank, machines. Half
 // sizes along (ux,uz) and across. The picture and the collisions both ask here.
 struct Box {float x,z,ux,uz,l,w,h;int kind;}; // 0 stairs, 1 round tank, 2 machine, 4 the storey of machines.
 template<class F> void attic(const Building& b,F&& put)const{
  if(b.style()||b.corners<4||b.top-b.front<7.f)return;
  float best=0,ux=1,uz=0;for(int i=0;i<b.corners;i++){const auto& p=corners[b.corner+i];const auto& q=corners[b.corner+(i+1)%b.corners];const float l=std::hypot(q[0]-p[0],q[1]-p[1]);if(l>best){best=l;ux=(q[0]-p[0])/l;uz=(q[1]-p[1])/l;}}
  float a0=1e9f,a1=-1e9f,b0=1e9f,b1=-1e9f;for(int i=0;i<b.corners;i++){const auto& p=corners[b.corner+i];const float u=p[0]*ux+p[1]*uz,v=-p[0]*uz+p[1]*ux;a0=std::min(a0,u);a1=std::max(a1,u);b0=std::min(b0,v);b1=std::max(b1,v);}
  const float len=a1-a0,deep=b1-b0;if(len<9.f||deep<8.f)return;
  uint32_t r=b.seed*2654435761u|1u;auto rnd=[&]{r^=r<<13;r^=r>>17;r^=r<<5;return float(r>>8)/16777216.f;};for(int i=0;i<3;i++)rnd();
  Box kept[24];int n=0;
  auto stand=[&](float u,float v,float l,float w,float h,int kind){
   const Box q{u*ux-v*uz,u*uz+v*ux,ux,uz,l,w,h,kind};const float L=l+1.f,W=w+1.f;
   for(float s:{-1.f,0.f,1.f})for(float t:{-1.f,0.f,1.f})if(!inside(b,q.x+ux*L*s-uz*W*t,q.z+uz*L*s+ux*W*t))return;
   for(int i=0;i<n;i++){const float du=(q.x-kept[i].x)*ux+(q.z-kept[i].z)*uz,dv=-(q.x-kept[i].x)*uz+(q.z-kept[i].z)*ux;if(std::abs(du)<l+kept[i].l+.5f&&std::abs(dv)<w+kept[i].w+.5f)return;}
   if(n<24){kept[n++]=q;put(q);}
  };
  // Towers end in a storey of machines, set back from the edge.
  const float tall=b.top-b.front;if(tall>42.f&&(b.seed>>3&3))stand(a0+len*.5f,b0+deep*.5f,std::min(15.f,len*.30f),std::min(9.f,deep*.27f),4.2f+3.6f*rnd(),4);
  const int heads=std::clamp(int(len/20.f),1,7);
  for(int i=0;i<heads;i++)stand(a0+len*(i+.35f+.3f*rnd())/heads,b0+deep*(.38f+.24f*rnd()),2.6f+.9f*rnd(),1.7f+.6f*rnd(),2.9f+(b.top-b.front>45.f?1.9f:0.f),0);
  for(int i=0,m=std::clamp(int(len*deep/75.f),4,20);i<m;i++){const float u=a0+len*(.06f+.88f*rnd()),v=b0+deep*(.12f+.76f*rnd()),k=rnd();if(k<.30f)stand(u,v,.95f,.95f,2.5f,1);else stand(u,v,.9f+1.1f*k,.7f,1.3f,2);}
 }
 // The highest roof under a wheel at height y, or far down if there is none.
 float roof(float x,float z,float y)const{
  float best=-1e9f;
  for(int n:roofs[bucket(x,z)]){
   const auto& b=buildings[n];if(b.top>y||b.top<=best)continue;
   bool in=false;for(int k=0,j=b.corners-1;k<b.corners;j=k++){const auto& p=corners[b.corner+k];const auto& q=corners[b.corner+j];
    if((p[1]>z)!=(q[1]>z)&&x<(q[0]-p[0])*(z-p[1])/(q[1]-p[1])+p[0])in=!in;}
   if(in)best=b.top;
  }
  return best;
 }
 // The underside of the lowest street over a point at height y.
 float overhead(float x,float z,float y)const{
  float low=1e9f;
  for(const auto& s:segs[bucket(x,z)]){
   const auto& e=edges[s.edge];const auto& a=at(e,s.k);const auto& b=at(e,s.k+1);const float vx=b.x-a.x,vz=b.z-a.z,t=sat(((x-a.x)*vx+(z-a.z)*vz)/std::max(1e-4f,vx*vx+vz*vz)),h=a.y+t*(b.y-a.y);
   if(h>y+.8f&&h<low&&std::hypot(x-a.x-t*vx,z-a.z-t*vz)<e.width*.5f+verge(e)+1.2f)low=h;
  }
  return low-DeckDepth;
 }
 // What a wheel at height y stands on: the highest surface that is not over
 // the car. That decides between a street and the bridge above it.
 Ground ground(float x,float z,float y,float climb=1.3f)const{
  Ground g;float gx,gz;const float earth=terrain(x,z,&gx,&gz);
  g.y=earth;g.wet=open?covered(x,z)==2:earth<-1.f; // Water is drawn over all of it.
  float inside=1e9f;bool road=false,under=false;
  // Along a road, height runs between the same slanted cross lines that the
  // drawn surface has. Pieces that meet or lie side by side on one level are
  // then blended by how deep inside each the point is, so a wheel never finds
  // a step where one takes over from the other.
  struct Piece {float h,w,out,gx,gz,t,lateral;int edge,k;} found[24];int n_=0;float top=-1e9f;
  for(const auto& s:segs[bucket(x,z)]){
   const auto& e=edges[s.edge];const auto& a=at(e,s.k);const auto& b=at(e,s.k+1);
   const float vx=b.x-a.x,vz=b.z-a.z,l2=std::max(1e-4f,vx*vx+vz*vz),raw=((x-a.x)*vx+(z-a.z)*vz)/l2,near_=sat(raw);
   const float d=std::hypot(x-a.x-near_*vx,z-a.z-near_*vz),out=d-e.width*.5f,room=verge(e)-out;
   if(room<=0)continue;
   float rx,rz;across(e,s.k,rx,rz);const float da=(x-a.x)*-rz+(z-a.z)*rx;across(e,s.k+1,rx,rz);const float db=(b.x-x)*-rz+(b.z-z)*rx;
   // Beyond a cross line a piece fades out within a few metres.
   const float over=std::max(0.f,std::max(-da,-db)),fade=1.f-over/3.5f;const bool last=(da<0&&s.k==0)||(db<0&&s.k+2==e.count);
   if(fade<=0&&!last)continue;
   const float t=da<0?0.f:db<0?1.f:da/std::max(1e-4f,da+db),h=a.y+t*(b.y-a.y);
   if(h>y+climb)continue;
   if(e.tunnel()&&h>y-3.f)under=true;
   if(e.tunnel()&&earth>h&&earth<=y+climb&&!(earth<h+5.f&&y<h+2.f))continue;
   if(n_==24)break;
   const float l=std::sqrt(l2),soft=std::max(fade,last?.02f:0.f);
   found[n_++]={h,room*room*soft*soft,out,vx/l*(b.y-a.y)/l,vz/l*(b.y-a.y)/l,t,((x-a.x)*vz-(z-a.z)*vx)/l,s.edge,s.k};
   // The level is that of the highest piece one is properly on.
   if(soft>.3f||last)top=std::max(top,h-std::max(0.f,1.2f-room)*1.5f);
  }
  if(n_&&top>-1e8f){
   float sum=0,h=0,sx=0,sz=0,best=-1;
   for(int i=0;i<n_;i++){auto& q=found[i];const float w=q.w*sat((2.6f-std::abs(q.h-top))/1.f);if(w<=0)continue;
    sum+=w;h+=w*q.h;sx+=w*q.gx;sz+=w*q.gz;inside=std::min(inside,q.out);if(w>best){best=w;g.edge=q.edge;g.k=q.k;g.t=q.t;g.lateral=q.lateral;}}
   if(sum>0){road=true;g.y=h/sum;gx=sx/sum;gz=sz/sum;}
  }
  if(road){
   g.wet=false;
   if(inside>0&&!edges[g.edge].link()&&edges[g.edge].kind<5&&!edges[g.edge].tunnel())g.y+=KerbRise;
   if(!under&&earth>g.y&&earth<=y+climb&&inside>.5f){g.y=earth;terrain(x,z,&gx,&gz);}
  }
  // The roof of a house carries a car that came from above.
  const float house=roof(x,z,y+.35f);
  if(house>g.y+(road?2.5f:.02f)){g.y=house;g.wet=false;g.edge=-1;gx=gz=0;}
  const float n=1.f/std::sqrt(1.f+gx*gx+gz*gz);g.nx=-gx*n;g.ny=n;g.nz=-gz*n;
  return g;
 }
 // How far a retaining wall below the edge of a street may reach down at this
 // point: not into a tunnel, and not across a street that passes beneath.
 float skirt(int self,float x,float y,float z,float dx,float dz)const{
  float deep=std::clamp(y-terrain(x,z)+.4f,.5f,14.f);
  for(const auto& s:segs[bucket(x,z)]){
   if(s.edge==self)continue;const auto& e=edges[s.edge];const auto& a=at(e,s.k);const auto& b=at(e,s.k+1);
   const float vx=b.x-a.x,vz=b.z-a.z,l=std::max(.01f,std::hypot(vx,vz)),t=sat(((x-a.x)*vx+(z-a.z)*vz)/(l*l)),h=a.y+t*(b.y-a.y);
   if(h>y-1.8f)continue;const float out=std::hypot(x-a.x-t*vx,z-a.z-t*vz)-e.width*.5f;
   if(e.tunnel()){if(out<verge(e)+3.5f)deep=std::min(deep,std::max(.5f,y-h-5.2f));}
   else if(out<verge(e)+.3f&&std::abs(vx*dx+vz*dz)<.85f*l)deep=.5f;
  }
  return deep;
 }
 // The flank of a street that lies higher than a car beside it: the way out and
 // how deep a disc of radius r is in it. Whoever fits below may pass, and so may
 // everything on a street that crosses underneath.
 bool ledge(float x,float z,float y,float r,float& nx,float& nz,float& deep)const{
  deep=0;struct Own {float dx,dz;};Own own[8];int n=0;bool inTunnel=false;float home=0;const auto& list=segs[bucket(x,z)];
  for(const auto& s:list){
   const auto& e=edges[s.edge];const auto& a=at(e,s.k);const auto& b=at(e,s.k+1);
   const float vx=b.x-a.x,vz=b.z-a.z,l=std::max(.01f,std::hypot(vx,vz)),t=sat(((x-a.x)*vx+(z-a.z)*vz)/(l*l)),h=a.y+t*(b.y-a.y);
   const float off=std::hypot(x-a.x-t*vx,z-a.z-t*vz);if(std::abs(h-y)>1.3f||off>e.width*.5f+verge(e)+.3f)continue;home=std::max(home,e.width*.5f-off);
   inTunnel|=e.tunnel();if(n<8)own[n++]={vx/l,vz/l};
  }
  if(inTunnel)return false;
  for(const auto& s:list){
   const auto& e=edges[s.edge];if(e.tunnel())continue;const auto& a=at(e,s.k);const auto& b=at(e,s.k+1);
   const float vx=b.x-a.x,vz=b.z-a.z,l=std::max(.01f,std::hypot(vx,vz)),t=((x-a.x)*vx+(z-a.z)*vz)/(l*l);if(t<0||t>1)continue;
   const float h=a.y+t*(b.y-a.y);if(h<y+1.3f||h>y+(e.bridge()?DeckDepth+1.4f:14.f))continue;
   const float lat=((x-a.x)*vz-(z-a.z)*vx)/l,in=r-(std::abs(lat)-e.width*.5f-verge(e));
   if(in<=deep||in>2.4f||in<home)continue; // Never off the middle of one's own street.
   bool below=false;if(h>y+2.2f)for(int i=0;i<n;i++)below|=std::abs(own[i].dx*vx+own[i].dz*vz)<.85f*l;
   if(below)continue;
   const float side=lat<0?-1.f:1.f;deep=in;nx=side*vz/l;nz=-side*vx/l;
  }
  return deep>0;
 }
 // The road nearest to a point, preferring the level it is on.
 bool nearest(float x,float y,float z,int& edge,int& k,float& t,float reach=60.f,float steep=2.2f)const{
  float best=1e9f;const int r=int(std::ceil(reach/Bucket));
  const int ci=int((x-x0)/Bucket),cj=int((z-z0)/Bucket);
  for(int j=std::max(0,cj-r);j<=std::min(bz-1,cj+r);j++)for(int i=std::max(0,ci-r);i<=std::min(bx-1,ci+r);i++)for(const auto& s:segs[j*bx+i]){
   const auto& a=at(edges[s.edge],s.k);const auto& b=at(edges[s.edge],s.k+1);
   const float vx=b.x-a.x,vz=b.z-a.z,u=sat(((x-a.x)*vx+(z-a.z)*vz)/std::max(1e-4f,vx*vx+vz*vz));
   const float d=std::hypot(x-a.x-u*vx,z-a.z-u*vz)+steep*std::abs(a.y+u*(b.y-a.y)-y);
   if(d<best){best=d;edge=s.edge;k=s.k;t=u;}
  }
  return best<1e8f;
 }
 // How much of the way from the car to the camera is free of walls.
 float sight(float ax,float az,float bx_,float bz_,float y)const{
  float best=1;const float dx=bx_-ax,dz=bz_-az;const int steps=4;
  for(int i=0;i<=steps;i++)for(const auto& w:walls[bucket(ax+dx*i/steps,az+dz*i/steps)]){
   if(w.low>y||w.high<y)continue;
   const float ux=w.x1-w.x0,uz=w.z1-w.z0,det=dx*uz-dz*ux;if(std::abs(det)<1e-5f)continue;
   const float px=w.x0-ax,pz=w.z0-az,t=(px*uz-pz*ux)/det,s=(px*dz-pz*dx)/det;
   if(t>0&&t<best&&s>=0&&s<=1)best=t;
  }
  return best;
 }
 P3 along(int edge,int k,float t)const{
  const auto& a=at(edges[edge],k);const auto& b=at(edges[edge],k+1);return {a.x+t*(b.x-a.x),a.y+t*(b.y-a.y),a.z+t*(b.z-a.z)};
 }
 float heading(int edge,int k)const{const auto& a=at(edges[edge],k);const auto& b=at(edges[edge],k+1);return std::atan2(b.x-a.x,b.z-a.z);}
};
inline City& city(){static City c;return c;}
}}
