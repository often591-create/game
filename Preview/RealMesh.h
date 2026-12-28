#pragma once
// Draws a tile of the real city. Kinds 31 road, 35 facade, 36 ground: the
// shader turns them into road, glass and paving that may lie at any height and
// point in any direction. For a facade, ny carries the height of its street.
#include "../Source/NeonDrive/RealCity.h"
#include "Stream.h"
#include <vector>
#include <map>
namespace ND { namespace Real {
struct Painter {
 std::vector<V>& out;float ox,oz;
 void tri(P3 a,P3 b,P3 c,uint32_t rgb,uint32_t kind,float nx,float ny,float nz){
  for(const P3& p:{a,b,c})out.push_back({p.x-ox,p.y,p.z-oz,rgb,nx,ny,nz,kind});
 }
 void face(P3 a,P3 b,P3 c,uint32_t rgb,uint32_t kind){
  const float ux=b.x-a.x,uy=b.y-a.y,uz=b.z-a.z,vx=c.x-a.x,vy=c.y-a.y,vz=c.z-a.z;
  float x=uy*vz-uz*vy,y=uz*vx-ux*vz,z=ux*vy-uy*vx;const float l=1.f/std::max(1e-7f,std::sqrt(x*x+y*y+z*z));
  tri(a,b,c,rgb,kind,x*l,y*l,z*l);
 }
 void quad(P3 a,P3 b,P3 c,P3 d,uint32_t rgb,uint32_t kind=0){face(a,b,c,rgb,kind);face(a,c,d,rgb,kind);}
 // An upright box along a line, the way walls and rails need it.
 void bar(P3 a,P3 b,float half,float low,float high,uint32_t rgb,uint32_t kind=0,bool ends=false){
  const float dx=b.x-a.x,dz=b.z-a.z,l=half/std::max(1e-4f,std::hypot(dx,dz)),rx=dz*l,rz=-dx*l;
  auto p=[&](const P3& q,float s,float h){return P3{q.x+rx*s,q.y+h,q.z+rz*s};};
  quad(p(a,1,low),p(a,1,high),p(b,1,high),p(b,1,low),rgb,kind);quad(p(b,-1,low),p(b,-1,high),p(a,-1,high),p(a,-1,low),rgb,kind);
  quad(p(a,-1,high),p(b,-1,high),p(b,1,high),p(a,1,high),rgb,kind);
  if(ends){quad(p(a,-1,low),p(a,-1,high),p(a,1,high),p(a,1,low),rgb,kind);quad(p(b,1,low),p(b,1,high),p(b,-1,high),p(b,-1,low),rgb,kind);}
 }
};
inline uint32_t shade(uint32_t c,float k){
 auto p=[&](int s){return uint32_t(std::clamp(float(c>>s&255)*k,0.f,255.f));};return p(16)<<16|p(8)<<8|p(0);
}
// Which roads and buildings belong to which tile, made once.
struct Share {std::map<int,std::vector<Seg>> segs;std::map<int,std::vector<int>> houses;
 static int key(int x,int z){return z*1000+x;}
 explicit Share(const City& c){
  for(size_t i=0;i<c.edges.size();i++)for(int k=0;k+1<c.edges[i].count;k++){
   const auto p=c.along(int(i),k,.5f);segs[key(Stream::grid(p.x),Stream::grid(p.z))].push_back({int(i),k});}
  for(size_t i=0;i<c.buildings.size();i++){
   float x=0,z=0;const auto& b=c.buildings[i];for(int k=0;k<b.corners;k++){x+=c.corners[b.corner+k][0];z+=c.corners[b.corner+k][1];}
   houses[key(Stream::grid(x/b.corners),Stream::grid(z/b.corners))].push_back(int(i));}
 }
};
constexpr uint32_t facades[]={0x6d7580,0x8b8175,0x54606d,0x9a8f84,0x3d5062,0x77706a,0x8f9aa3,0x6a5a52,0x46586b,0xa39a8c};
inline void house(Painter& p,const City& c,const Building& b,int lod){
 const uint32_t rgb=facades[(b.seed>>8)%10];const float ny=(b.front+64.f)/1024.f;
 auto at=[&](int k,float y){const auto& q=c.corners[b.corner+k%b.corners];return P3{q[0],y,q[1]};};
 for(int k=0;k<b.corners;k++){
  const P3 a=at(k,b.base),d=at(k+1,b.base),e=at(k+1,b.top),f=at(k,b.top);
  // Corners run clockwise seen from above, so the outside is to the left.
  const float dx=d.x-a.x,dz=d.z-a.z,l=1.f/std::max(1e-4f,std::hypot(dx,dz)),nx=-dz*l,nz=dx*l;
  if(lod&&dx*dx+dz*dz<(lod==1?1.f:9.f))continue;
  p.tri(a,f,e,rgb,35,nx,ny,nz);p.tri(a,e,d,rgb,35,nx,ny,nz);
 }
 const uint32_t roof=shade(0x5d6064,.75f+.5f*float(b.seed>>20&15)/15.f);
 for(int k=0;k<b.tris;k+=3){
  const auto i=[&](int j){return at(c.tris[b.tri+k+j],b.top);};p.tri(i(0),i(1),i(2),roof,0,0,1,0);
 }
}
inline void road(Painter& p,const City& c,const Seg& s,int lod){
 const auto& e=c.edges[s.edge];const P3 a=c.at(e,s.k),b=c.at(e,s.k+1);
 float ax,az,bx,bz;c.across(e,s.k,ax,az);c.across(e,s.k+1,bx,bz);
 const float half=e.width*.5f,up=.014f*(6-e.kind)+.0021f*(s.edge%6)+(lod?.10f*lod:0.f);
 auto L=[&](float w,float h){return P3{a.x+ax*w,a.y+h,a.z+az*w};};auto R=[&](float w,float h){return P3{b.x+bx*w,b.y+h,b.z+bz*w};};
 // Markings stop short of a junction.
 const bool plain=(s.k<2&&c.arms[c.ids[e.first]].size()>2)||(s.k+3>=e.count-0&&c.arms[c.ids[e.first+e.count-1]].size()>2)||e.kind==5;
 float run=0;for(int k=0;k<s.k;k++)run+=std::hypot(c.at(e,k+1).x-c.at(e,k).x,c.at(e,k+1).z-c.at(e,k).z);
 const float len=std::hypot(b.x-a.x,b.z-a.z);
 // Half width, plus 100 for one way, plus 200 without markings.
 const float form=half+(e.oneway()?100.f:0.f)+(plain?200.f:0.f);const uint32_t asphalt=e.bridge()?0x33363b:0x2c2f34;
 auto lay=[&](const P3& q,float x,float z){p.out.push_back({q.x-p.ox,q.y,q.z-p.oz,asphalt,x,z,form,31});};
 lay(L(-half,up),-half,run);lay(R(-half,up),-half,run+len);lay(R(half,up),half,run+len);
 lay(L(-half,up),-half,run);lay(R(half,up),half,run+len);lay(L(half,up),half,run);
 if(lod>1)return;
 const float verge=City::verge(e);const bool lifted=e.kind<5&&!e.link()&&!e.tunnel();
 const float mx=.5f*(a.x+b.x),my=.5f*(a.y+b.y),mz=.5f*(a.z+b.z);const float earth=c.terrain(mx,mz);
 for(int side:{-1,1}){
  const float w0=side*half,w1=side*(half+verge),h=lifted?KerbRise:.02f;
  // Footways end where another road comes in.
  const float px=mx+.5f*(ax+bx)*side*(half+.3f),pz=mz+.5f*(az+bz)*side*(half+.3f);
  const bool shut=!c.opens(s.edge,px,my,pz,.05f);
  if(shut&&(lod==0||e.bridge())){
   const P3 i0=L(w0,h),i1=R(w0,h),o0=L(w1,h),o1=R(w1,h);
   if(side>0)p.quad(i0,i1,o1,o0,0x8b8d8e,36);else p.quad(o0,o1,i1,i0,0x8b8d8e,36);
   if(lod==0&&lifted){if(side>0)p.quad(L(w0,0),R(w0,0),i1,i0,0xa4a6a5);else p.quad(i0,i1,R(w0,0),L(w0,0),0xa4a6a5);}
   if(lod==0&&!e.bridge()&&!e.tunnel()){const P3 d0=L(w1,-.5f),d1=R(w1,-.5f);if(side>0)p.quad(o0,o1,d1,d0,0x77797a);else p.quad(d0,d1,o1,o0,0x77797a);}
  }
  P3 r0,r1;
  if((e.bridge()||e.tunnel())&&c.parapet(s.edge,s.k,side,r0,r1)){
   if(e.tunnel()){
    // Tiled wall with a strip of light under the ceiling.
    p.bar(r0,r1,.15f,-.3f,5.1f,0xb9b7ae);p.bar({r0.x-ax*side*.25f,r0.y,r0.z-az*side*.25f},{r1.x-bx*side*.25f,r1.y,r1.z-bz*side*.25f},.06f,4.3f,4.42f,0xffe2b0,3);
   }else{
    p.bar(r0,r1,.12f,-DeckDepth,.42f,0x9b9d9c);if(lod==0){p.bar(r0,r1,.045f,.92f,1.0f,0xc9ccce);p.bar(r0,{r0.x+.12f*(r1.x-r0.x),r0.y+.12f*(r1.y-r0.y),r0.z+.12f*(r1.z-r0.z)},.05f,.42f,.95f,0xb4b7b9);
     p.bar({r0.x,r0.y+.0f,r0.z},r1,.13f,.36f,.42f,side<0?0x59f8ff:0xff3665,3);}
   }
  }
 }
 const float full=half+verge;
 if(e.bridge()&&earth<my-1.6f){
  p.quad(L(full,-DeckDepth),R(full,-DeckDepth),R(-full,-DeckDepth),L(-full,-DeckDepth),0x74777a);
  // Piers stand where the deck is high and no road runs below.
  const int gap=earth<-1.f?9:4;
  if(s.k%gap==gap/2&&my-earth>4.5f){
   bool clear=true;
   for(const auto& q:c.segs[c.bucket(mx,mz)]){
    if(q.edge==s.edge)continue;const auto& o=c.edges[q.edge];const P3& u=c.at(o,q.k);const P3& v=c.at(o,q.k+1);
    const float vx=v.x-u.x,vz=v.z-u.z,t=sat(((mx-u.x)*vx+(mz-u.z)*vz)/std::max(1e-4f,vx*vx+vz*vz));
    if(u.y+t*(v.y-u.y)<my-2.f&&std::hypot(mx-u.x-t*vx,mz-u.z-t*vz)<o.width*.5f+1.6f)clear=false;
   }
   if(clear){
    const float dx=(b.x-a.x)/len,dz=(b.z-a.z)/len,r=earth<-1.f?1.9f:.8f;
    p.bar({mx-dx*r,earth-2.f,mz-dz*r},{mx+dx*r,earth-2.f,mz+dz*r},r,0,my-DeckDepth-earth+2.f,0x8a8c8b,0,true);
    p.bar({mx-dx*r*1.1f,my-DeckDepth,mz-dz*r*1.1f},{mx+dx*r*1.1f,my-DeckDepth,mz+dz*r*1.1f},half*.72f,-1.1f,0,0x868887,0,true);
   }
  }
 }
 if(e.tunnel()&&earth>my+4.f){
  p.quad(L(full,5.1f),R(full,5.1f),R(-full,5.1f),L(-full,5.1f),0x7d7c78);
  // The portal: a concrete face where the hill begins.
  for(int end:{0,1}){
   const P3& q=end?b:a;const float rx=end?bx:ax,rz=end?bz:az;const int next=end?s.k+2:s.k-1;
   const bool mouth=next<0||next>=e.count?c.terrain(q.x,q.z)<q.y+9.f:c.terrain(c.at(e,next).x,c.at(e,next).z)<c.at(e,next).y+4.f;
   if(!mouth||lod)continue;
   const float top=std::max(6.6f,c.terrain(q.x,q.z)-q.y+1.f);
   p.bar({q.x-rx*(full+3),q.y,q.z-rz*(full+3)},{q.x+rx*(full+3),q.y,q.z+rz*(full+3)},.4f,5.1f,top,0x9a9790,0,true);
   for(int side:{-1,1})p.bar({q.x+rx*side*full,q.y,q.z+rz*side*full},{q.x+rx*side*(full+3),q.y,q.z+rz*side*(full+3)},.4f,-1.f,5.1f,0x9a9790,0,true);
   p.bar({q.x-rx*full,q.y,q.z-rz*full},{q.x+rx*full,q.y,q.z+rz*full},.46f,5.1f,5.3f,0xffb24c,3);
  }
 }
}
inline void earth(Painter& p,const City& c,int ix,int iz,int lod){
 const int step=lod==0?1:lod==1?5:10,n=int(Stream::width/c.cell);
 const int i0=int(std::lround((ix*Stream::width-c.x0)/c.cell)),j0=int(std::lround((iz*Stream::width-c.z0)/c.cell));
 auto h=[&](int i,int j){
  if(!lod)return c.sample(i,j);
  // Seen from afar the ground stays below every road.
  float y=1e9f;for(int a=-step/2;a<=step/2;a+=lod)for(int b=-step/2;b<=step/2;b+=lod)y=std::min(y,c.sample(i+a,j+b));return y;
 };
 for(int j=0;j<n;j+=step)for(int i=0;i<n;i+=step){
  const int u=i0+i,v=j0+j;const float x=c.x0+u*c.cell,z=c.z0+v*c.cell,w=step*c.cell;
  const P3 a{x,h(u,v),z},b{x+w,h(u+step,v),z},d{x,h(u,v+step),z+w},e{x+w,h(u+step,v+step),z+w};
  const uint8_t cover=c.covered(x+w*.5f,z+w*.5f);
  if(cover==2&&std::max({a.y,b.y,d.y,e.y})<-.5f){p.quad({a.x,0,a.z},{d.x,0,d.z},{e.x,0,e.z},{b.x,0,b.z},0x3f6b62,12);continue;}
  if(lod==0){
   bool hole=false;
   for(const auto& s:c.segs[c.bucket(x+w*.5f,z+w*.5f)]){
    const auto& r=c.edges[s.edge];if(!r.tunnel())continue;const P3& q=c.at(r,s.k);const P3& t=c.at(r,s.k+1);
    const float vx=t.x-q.x,vz=t.z-q.z,k=sat(((x+w*.5f-q.x)*vx+(z+w*.5f-q.z)*vz)/std::max(1e-4f,vx*vx+vz*vz)),y=q.y+k*(t.y-q.y),m=.25f*(a.y+b.y+d.y+e.y);
    if(std::hypot(x+w*.5f-q.x-k*vx,z+w*.5f-q.z-k*vz)<r.width*.5f+1.5f&&m>y-.2f&&m<y+5.6f)hole=true;
   }
   if(hole)continue;
  }
  const float slope=std::max({a.y,b.y,d.y,e.y})-std::min({a.y,b.y,d.y,e.y});
  const uint32_t noise=uint32_t(u*7349+v*9151)*2654435761u>>28;
  // Steep banks are green in this climate, or held by grey walls.
  uint32_t rgb=cover==1?0x4a6a3c:slope>w*.62f?0x6f716d:slope>w*.28f?0x55704a:0x858789;rgb=shade(rgb,.93f+.010f*noise);
  p.face(a,d,e,rgb,36);p.face(a,e,b,rgb,36);
  if(cover==2||a.y<1||e.y<1)p.quad({a.x,0,a.z},{d.x,0,d.z},{e.x,0,e.z},{b.x,0,b.z},0x3f6b62,12);
 }
}
inline void mesh(const Stream::TileRef& ref,std::vector<V>& out){
 out.clear();const auto& c=city();Painter p{out,ref.x*Stream::width,ref.z*Stream::width};
 const size_t room=size_t(Stream::tileVerts(ref.lod));
 const float x=p.ox+125,z=p.oz+125;
 if(!c.ready||x<c.x0||z<c.z0||x>c.X1()||z>c.Z1()){
  // Past the edge of the map the river goes on.
  p.quad({p.ox,-.2f,p.oz},{p.ox,-.2f,p.oz+250},{p.ox+250,-.2f,p.oz+250},{p.ox+250,-.2f,p.oz},0x3f6b62,12);return;
 }
 static const Share share(c);
 earth(p,c,ref.x,ref.z,ref.lod);
 std::vector<V> kept=std::move(out),part;out.clear();
 auto add=[&](auto&& draw){part.clear();Painter q{part,p.ox,p.oz};draw(q);if(kept.size()+part.size()>room)return false;kept.insert(kept.end(),part.begin(),part.end());return true;};
 const auto r=share.segs.find(Share::key(ref.x,ref.z));
 if(r!=share.segs.end())for(const auto& s:r->second){
  if(ref.lod==2&&c.edges[s.edge].kind>3)continue;
  if(!add([&](Painter& q){road(q,c,s,ref.lod);}))break;
 }
 const auto h=share.houses.find(Share::key(ref.x,ref.z));
 if(h!=share.houses.end()){
  auto order=h->second;
  std::sort(order.begin(),order.end(),[&](int a,int b){auto w=[&](int i){const auto& q=c.buildings[i];return (q.top-q.front)*(q.tris+4.f)*0.f+(q.top-q.front);};return w(a)>w(b);});
  for(int i:order)add([&](Painter& q){house(q,c,c.buildings[i],ref.lod);});
 }
 out=std::move(kept);
}
}}
