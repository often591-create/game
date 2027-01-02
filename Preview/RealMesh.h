#pragma once
#include <array>
#include <memory>
#include <mutex>
// Draws a tile of the real city. Kinds 31 road, 35 facade, 36 ground: the
// shader turns them into road, glass and paving that may lie at any height and
// point in any direction. For a facade, ny carries the height of its street.
#include "../Source/NeonDrive/RealCity.h"
#include "Stream.h"
#include "SignGlyphs.h"
#include "RealRail.h"
#include <vector>
#include <map>
#include <array>
namespace ND {
static void foliage(const Box& b,std::vector<V>& out,int detail);
namespace Real {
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
}}
#include "Landmarks.h"
namespace ND {
namespace Real {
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
// A tiled roof with upturned eaves over a hall with n sides.
inline void pagoda(Painter& p,float x,float z,float turn,float w,float l,float y,float wall,float rise,uint32_t tile,int lod,int sides=4){
 const float s=std::sin(turn),k=std::cos(turn);
 auto at=[&](int i,float grow,float h){float a,b;
  if(sides==4){a=(i%4==0||i%4==3?-1:1)*(w+grow);b=(i%4<2?-1:1)*(l+grow);}
  else{const float t=6.2831853f*i/sides;a=std::sin(t)*(w+grow);b=-std::cos(t)*(l+grow);}
  return P3{x+a*k+b*s,y+h,z-a*s+b*k};};
 const float ridge=sides==4?std::max(-w,-l*.62f):-w*.55f;
 for(int i=0;i<sides;i++){
  const P3 a=at(i,0,0),b=at(i+1,0,0),c=at(i+1,0,wall),d=at(i,0,wall);p.quad(a,d,c,b,0x9c3f22);
  const float dx=b.x-a.x,dz=b.z-a.z,q=.06f/std::max(1e-4f,std::hypot(dx,dz));
  p.quad({a.x+dz*q,a.y+wall*.18f,a.z-dx*q},{a.x+dz*q,a.y+wall*.8f,a.z-dx*q},{b.x+dz*q,b.y+wall*.8f,b.z-dx*q},{b.x+dz*q,b.y+wall*.18f,b.z-dx*q},0xffc06a,3);
  const P3 e=at(i,2.2f,wall-.1f),f=at(i+1,2.2f,wall-.1f),g=at(i,.5f,wall+rise*.28f),h=at(i+1,.5f,wall+rise*.28f);
  p.quad(e,g,h,f,tile);
  P3 m,n;if(sides==4){const float r=std::min(w,l);m=at(i,-r,wall+rise);n=at(i+1,-r,wall+rise);}else{m=at(i,ridge,wall+rise);n=at(i+1,ridge,wall+rise);}
  p.quad(g,m,n,h,tile);
  p.quad({e.x,e.y-.2f,e.z},e,f,{f.x,f.y-.2f,f.z},0xffb648,3);if(!lod)p.quad(d,e,f,c,0x6a3a22);
 }
}
constexpr uint32_t facades[]={0x6d7580,0x8b8175,0x54606d,0x9a8f84,0x3d5062,0x77706a,0x8f9aa3,0x6a5a52,0x46586b,0xa39a8c};
inline float roadside(const City& c,float x,float z,float y);
inline bool tallShop(const City&,const Building& b){return b.top-b.front>9.f&&b.corners>=3;}
// The same question as kindOf() in street.frag: a tower of glass?
inline bool offices(uint32_t rgb){
 const float r=float(rgb>>16&255),g=float(rgb>>8&255),b=float(rgb&255);
 return (b>204.f&&r<173.4f)||(rgb&6u)==6u;
}
inline void house(Painter& p,const City& c,const Building& b,int lod){
 constexpr uint32_t dressed[8]={0,0x9a5a2c,0x8d4a34,0x8a2f24,0x8fa3b0,0xb9b0a2,0xa0c4d8,0xa0c4d8};
 if(const int mark=c.landmark(b)){
  // Elsewhere the styles are the towers of Landmarks.h; the first side of the footprint runs to the front.
  const auto& q0=c.corners[b.corner];const auto& q1=c.corners[b.corner+1];const auto& q2=c.corners[b.corner+2];
  const float dx=q1[0]-q0[0],dz=q1[1]-q0[1];landmark(p,mark,.5f*(q0[0]+q2[0]),.5f*(q0[1]+q2[1]),std::atan2(dx,dz),.5f*std::hypot(q2[0]-q1[0],q2[1]-q1[1]),.5f*std::hypot(dx,dz),b.front-.5f,b.top,lod);return;
 }
 const int style=b.style()&7;const uint32_t rgb=style?dressed[style]:facades[(b.seed>>9)%10]^((b.seed>>12&7)<<16|(b.seed>>17&7)<<8|(b.seed>>25&7));
 const bool flats=!style&&!offices(rgb);const float wide=rgb&1?12.f:9.6f; // As in street.frag.
 const float ny=(b.front+64.f)/1024.f;
 auto at=[&](int k,float y){const auto& q=c.corners[b.corner+k%b.corners];return P3{q[0],y,q[1]};};
 if(style==5){
  // The Liberation Monument: an octagonal shaft with four clocks.
  float x=0,z=0;for(int i=0;i<b.corners;i++){x+=at(i,0).x/b.corners;z+=at(i,0).z/b.corners;}
  auto ring=[&](float r0,float y0,float r1,float y1,uint32_t rgb,uint32_t kind=0){for(int i=0;i<8;i++){const float u=.7853982f*(i+.5f),v=u+.7853982f;
   p.quad({x+std::sin(u)*r0,y0,z-std::cos(u)*r0},{x+std::sin(u)*r1,y1,z-std::cos(u)*r1},{x+std::sin(v)*r1,y1,z-std::cos(v)*r1},{x+std::sin(v)*r0,y0,z-std::cos(v)*r0},rgb,kind);}};
  const float g=b.front;for(int i=0;i<4;i++){const float r=8.6f-i*1.1f;ring(r,g-(i?1.f:6.f),r,g+.35f*(i+1),0x9a9a96);ring(r,g+.35f*(i+1),r-1.1f,g+.35f*(i+1),0xa8a8a2);}
  ring(3.6f,g+1.4f,3.4f,g+4.2f,0xb9b5aa);ring(2.75f,g+4.2f,2.45f,g+21.5f,0xc9c4b6);ring(3.4f,g+4.2f,2.75f,g+4.2f,0xb0aca0);
  ring(2.45f,g+21.5f,3.3f,g+22.4f,0xb9b5aa);ring(3.3f,g+22.4f,3.3f,g+23.2f,0xffc878,3);ring(3.3f,g+23.2f,2.2f,g+23.2f,0xb9b5aa);ring(2.2f,g+23.2f,2.0f,g+26.f,0xc9c4b6);ring(2.0f,g+26.f,.1f,g+27.5f,0x9a968a);
  for(int i=0;i<4;i++){const float u=1.5707963f*i,sx=std::sin(u),sz=-std::cos(u),r=2.52f,h=1.05f;const P3 c0{x+sx*r,g+19.8f,z+sz*r};
   for(int j=0;j<12;j++){const float m=.5235988f*j,n=m+.5235988f;auto q=[&](float a,float s_,float o){return P3{c0.x+sz*-std::sin(a)*s_+sx*o,c0.y+std::cos(a)*s_,c0.z+sx*std::sin(a)*s_+sz*o};};
    p.face(q(0,0,0),q(m,h,0),q(n,h,0),0xfff1d6,3);}
   auto hand=[&](float a,float l,float w){const float s_=std::sin(a),k_=std::cos(a);auto q=[&](float t,float o){return P3{c0.x-sz*(s_*t+k_*o)+sx*.05f,c0.y+k_*t-s_*o,c0.z+sx*(s_*t+k_*o)+sz*.05f};};p.quad(q(-.1f,-w),q(l,-w),q(l,w),q(-.1f,w),0x1a1a1a);};
   hand(5.27f,.62f,.06f);hand(1.05f,.9f,.04f);}
  return;
 }
 if(style==7){
  // Eight towers like sails before the wind, curved towards the meeting of
  // the rivers, with a bright edge along the mast and a glazed crown.
  float x=0,z=0;for(int i=0;i<b.corners;i++){x+=at(i,0).x/b.corners;z+=at(i,0).z/b.corners;}
  const float tall=b.top-b.front;const int slices=lod?5:12;
  auto skin=[&](int k,float t){const P3 q=at(k,0);const float g=1.02f+.16f*std::sin(t*2.6f)-.34f*t*t*t,s=tall*(.085f*std::sin(t*3.14159f*.86f)-.03f*t);return P3{x+(q.x-x)*g+s*.42f,b.front+tall*t,z+(q.z-z)*g+s*.91f};};
  for(int k=0;k<b.corners;k++){
   const P3 a=at(k,0),d=at(k+1,0);const float dx=d.x-a.x,dz=d.z-a.z,l=1.f/std::max(1e-4f,std::hypot(dx,dz)),nx=-dz*l,nz=dx*l;if(1.f/l<(lod?5.f:1.f))continue;
   {const P3 u=skin(k,0),v=skin(k+1,0);p.tri({u.x,b.base,u.z},u,v,rgb,35,nx,ny,nz);p.tri({u.x,b.base,u.z},v,{v.x,b.base,v.z},rgb,35,nx,ny,nz);}
   for(int j=0;j<slices;j++){const float t0=float(j)/slices,t1=float(j+1)/slices;const P3 q0=skin(k,t0),q1=skin(k,t1),q2=skin(k+1,t1),q3=skin(k+1,t0);
    p.tri(q0,q1,q2,rgb,35,nx,ny,nz);p.tri(q0,q2,q3,rgb,35,nx,ny,nz);
    // Light runs up two opposite edges.
    if(k%std::max(1,b.corners/2)==0){const float w=lod?.9f:.45f;p.quad({q0.x+nx*.15f,q0.y,q0.z+nz*.15f},{q1.x+nx*.15f,q1.y,q1.z+nz*.15f},{q1.x+nx*.15f+dx*l*w,q1.y,q1.z+nz*.15f+dz*l*w},{q0.x+nx*.15f+dx*l*w,q0.y,q0.z+nz*.15f+dz*l*w},0xfff0d8,3);}}
   const P3 u=skin(k,1),v=skin(k+1,1);p.quad({u.x+nx*.2f,u.y-3.f,u.z+nz*.2f},{u.x+nx*.2f,u.y-.4f,u.z+nz*.2f},{v.x+nx*.2f,v.y-.4f,v.z+nz*.2f},{v.x+nx*.2f,v.y-3.f,v.z+nz*.2f},0xffe2b0,3);
  }
  for(int k=0;k<b.tris;k+=3)p.tri(skin(c.tris[b.tri+k],1),skin(c.tris[b.tri+k+1],1),skin(c.tris[b.tri+k+2],1),0x6a7078,0,0,1,0);
  return;
 }
 if(style==6){
  // The crystal bridge on top of four towers: seen from below it glows.
  for(int k=0;k<b.tris;k+=3){const auto i=[&](int j){return at(c.tris[b.tri+k+j],b.base);};p.tri(i(0),i(2),i(1),0x8fa6b4,0,0,-1,0);}
  for(int k=0;k<b.corners;k++){const P3 a=at(k,b.base),d=at(k+1,b.base);const float dx=d.x-a.x,dz=d.z-a.z,l=1.f/std::max(1e-4f,std::hypot(dx,dz)),nx=-dz*l*.25f,nz=dx*l*.25f;
   for(float h:{.6f,b.top-b.base-1.6f})p.quad({a.x+nx,a.y+h,a.z+nz},{a.x+nx,a.y+h+1.1f,a.z+nz},{d.x+nx,d.y+h+1.1f,d.z+nz},{d.x+nx,d.y+h,d.z+nz},0xffe9c8,3);}
 }
 for(int k=0;k<b.corners;k++){
  const P3 a=at(k,b.base),d=at(k+1,b.base),e=at(k+1,b.top),f=at(k,b.top);
  // Corners run clockwise seen from above, so the outside is to the left.
  const float dx=d.x-a.x,dz=d.z-a.z,l=1.f/std::max(1e-4f,std::hypot(dx,dz)),nx=-dz*l,nz=dx*l;
  if(lod&&dx*dx+dz*dz<(lod==1?1.f:9.f))continue;
  p.tri(a,f,e,rgb,35,nx,ny,nz);p.tri(a,e,d,rgb,35,nx,ny,nz);
  // The balconies stand out from the wall, one above the other, where the
  // shader puts them: a wall seen along its length has relief.
  if(flats&&lod<2&&b.top-b.front>13.f&&l<1.f/11.f){
   const float ux=nz,uz=-nx,s0=a.x*ux+a.z*uz,s1=d.x*ux+d.z*uz,lo=std::min(s0,s1)+.9f,hi=std::max(s0,s1)-.9f;
   const float out=1.15f,low=b.front+4.4f,top=low+3.05f*std::floor((b.top-low)/3.05f);const float half=.5f;
   for(float i=std::floor(lo/wide);i*wide<hi;i++){
    const bool odd=std::fmod(std::abs(i),2.f)>.5f;const float u0=i*wide+(odd?wide-7.15f:3.25f),u1=u0+3.9f;if(u0<lo||u1>hi)continue;
    auto at_=[&](float u,float y,float o){return P3{a.x+(u-s0)*ux+nx*o,y,a.z+(u-s0)*uz+nz*o};};
    const P3 A=at_(u0,low,out),B=at_(u0,top,out),C=at_(u1,top,out),D=at_(u1,low,out);
    p.tri(A,B,C,rgb,35,nx,ny,nz);p.tri(A,C,D,rgb,35,nx,ny,nz);
    // Flanks: half as long a normal says plain wall.
    const P3 a0=at_(u0,low,0),b0=at_(u0,top,0),c1=at_(u1,top,0),d1=at_(u1,low,0);
    p.tri(a0,b0,B,rgb,35,-ux*half,ny,-uz*half);p.tri(a0,B,A,rgb,35,-ux*half,ny,-uz*half);
    p.tri(D,C,c1,rgb,35,ux*half,ny,uz*half);p.tri(D,c1,d1,rgb,35,ux*half,ny,uz*half);
    if(lod==0){const uint32_t slab=shade(rgb,.9f);p.tri(B,b0,c1,slab,38,0,1,0);p.tri(B,c1,C,slab,38,0,1,0);p.tri(A,D,d1,slab,38,0,-1,0);p.tri(A,d1,a0,slab,38,0,-1,0);}
   }
  }
 }
 if(style==1||style==2){
  // Hongyadong: stilt houses stacked up the cliff, every floor edged with
  // golden light under a dark tiled eave. The Great Hall wears the same roof.
  const float rise=style==1?5.6f:13.f;
  for(float y=b.base+rise+1.f;y<=b.top+.1f;y+=rise)for(int k=0;k<b.corners;k++){
   const P3 a=at(k,y),d=at(k+1,y);const float dx=d.x-a.x,dz=d.z-a.z,l=1.f/std::max(1e-4f,std::hypot(dx,dz)),nx=-dz*l,nz=dx*l;
   if(dx*dx+dz*dz<(lod?25.f:3.f))continue;
   const float out=lod?.8f:1.5f;const P3 e0{a.x+nx*out,y-.7f,a.z+nz*out},e1{d.x+nx*out,y-.7f,d.z+nz*out};
   p.quad(a,e0,e1,d,style==1?0x3a3f45:0x2f6b4c);
   p.quad({e0.x,e0.y-.16f,e0.z},e0,e1,{e1.x,e1.y-.16f,e1.z},0xffb648,3);
   if(lod==0){p.quad({a.x+nx*.05f,y-1.5f,a.z+nz*.05f},{a.x+nx*.05f,y-1.25f,a.z+nz*.05f},{d.x+nx*.05f,y-1.25f,d.z+nz*.05f},{d.x+nx*.05f,y-1.5f,d.z+nz*.05f},0xffd27a,3);
    // Lanterns under the eaves.
    const float len=1.f/l;for(float u=2.5f;u<len-1.f;u+=5.f){const float X=a.x+dx*l*u+nx*1.1f,Z=a.z+dz*l*u+nz*1.1f;const float w=.24f*l;p.quad({X-dx*w,y-1.75f,Z-dz*w},{X-dx*w,y-1.1f,Z-dz*w},{X+dx*w,y-1.1f,Z+dz*w},{X+dx*w,y-1.75f,Z+dz*w},0xff3a1e,3);}}
  }
 }
 if(style&&lod<2){
  // The box around the longest wall, for what stands on the roof.
  float best=0,s=0,k=1;for(int i=0;i<b.corners;i++){const P3 q=at(i,0),r=at(i+1,0);const float l=std::hypot(r.x-q.x,r.z-q.z);if(l>best){best=l;k=(r.x-q.x)/l;s=-(r.z-q.z)/l;}}
  float a0=1e9f,a1=-1e9f,b0=1e9f,b1=-1e9f;for(int i=0;i<b.corners;i++){const P3 q=at(i,0);const float u=q.x*k-q.z*s,v=q.x*s+q.z*k;a0=std::min(a0,u);a1=std::max(a1,u);b0=std::min(b0,v);b1=std::max(b1,v);}
  const float turn=std::atan2(s,k),len=a1-a0,deep=b1-b0;
  auto spot=[&](float u,float v){return P3{u*k+v*s,b.top,-u*s+v*k};};
  if(style==1)for(int i=0,n=std::max(1,int(len/24.f));i<n;i++){
   // Halls of different height, the way the roofs step along the cliff.
   const P3 q=spot(a0+len*(i+.5f)/n,.5f*(b0+b1)+(i%2?-2.f:2.f));const float w=len/n*(i%2?.34f:.42f),l=std::min(deep*.3f,11.f);const bool high=i%3!=1;
   pagoda(p,q.x,q.z,turn,w,l,b.top,high?6.f:3.6f,5.5f,0x34393e,lod);if(high)pagoda(p,q.x,q.z,turn,w*.55f,l*.55f,b.top+10.f,3.4f,4.2f,0x34393e,lod);
  }
  if(style==2&&b.top-b.front>40.f){
   const P3 q=spot(.5f*(a0+a1),.5f*(b0+b1));float r=.46f*std::min(len,deep),y=b.top;
   for(int i=0;i<3;i++){pagoda(p,q.x,q.z,0,r,r,y,4.2f,r*.36f,0x2f6b4c,lod,12);y+=4.2f+r*.30f;r*=.66f;}
   p.bar({q.x-.3f,y,q.z},{q.x+.3f,y,q.z},.3f,0,7.f,0xe0b050,3,true);
  }
  if(style==3)for(int i=0;i<b.corners;i++){
   // Black and red beams laid across each other like chopsticks.
   const P3 q=at(i,0),r=at(i+1,0);const float dx=r.x-q.x,dz=r.z-q.z,l=std::hypot(dx,dz);if(l<6.f)continue;
   for(float y=b.front+5.f,o=0;y<b.top+3.f;y+=2.6f,o+=1.7f)for(float u=1.5f+std::fmod(o,4.f);u<l-1.f;u+=5.2f){
    const P3 m{q.x+dx*u/l,y,q.z+dz*u/l};const float nx=-dz/l,nz=dx/l,far=2.f+2.6f*float(int(u*7+y*3)%5)/4.f;
    p.bar({m.x-nx*1.f,y,m.z-nz*1.f},{m.x+nx*far,y,m.z+nz*far},.42f,0,.85f,int(u+y)%3?0xa32018:0x1d1c1e,0,true);
   }
  }
 }
 // Shop signs: a board over the windows, and upright boxes that stick out
 // over the pavement, the way every street here is lit.
 if(!style&&lod==0&&tallShop(c,b)){
  constexpr uint32_t ink[]={0xffe9c0,0xffd23c,0xffffff,0xff5a3c,0x6fe0ff,0x9dff8a,0xffb0d0,0xffc060};
  uint32_t r=b.seed|1u;auto rnd=[&]{r^=r<<13;r^=r>>17;r^=r<<5;return float(r>>8)/16777216.f;};for(int i=0;i<4;i++)rnd();
  auto board=[&](P3 a,float ux,float uz,float w,float h,int word,uint32_t col,bool upright,float nx,float nz){
   // a: lower corner, (ux,uz) along it. The letters run up to the far edge.
   const auto& t=Signs::Word[word];const float n=float(t.length);
   auto put=[&](float s,float v,float U,float V){p.out.push_back({a.x+ux*w*s+nx-p.ox,a.y+h*v,a.z+uz*w*s+nz-p.oz,col,U,V,float(t.first)+(upright?0.f:100.f)+n*200.f,37});};
   const float q[6][2]={{0,0},{0,1},{1,1},{0,0},{1,1},{1,0}};
   for(auto& i:q)put(i[0],i[1],upright?i[0]:i[0]*n,upright?(1-i[1])*n:1-i[1]);
  };
  for(int k=0;k<b.corners;k++){
   const P3 a=at(k,b.front),d=at(k+1,b.front);const float dx=d.x-a.x,dz=d.z-a.z,len=std::hypot(dx,dz);if(len<7.f)continue;
   const float fx=dx/len,fz=dz/len,nx=-fz,nz=fx,mx=.5f*(a.x+d.x)+nx*3.f,mz=.5f*(a.z+d.z)+nz*3.f;
   const float ground=c.terrain(mx,mz);if(roadside(c,mx,mz,ground)>27.f||std::abs(ground-b.front)>7.f)continue;
   const float base=std::max(ground,b.front)+4.45f;if(base+6.f>b.top)continue;
   for(float u=1.2f+2.f*rnd();u<len-2.5f;u+=2.4f+4.6f*rnd()){
    const int word=int(rnd()*Signs::Words)%Signs::Words,n=Signs::Word[word].length;const uint32_t col=ink[int(rnd()*8)&7];
    if(rnd()<.55f){ // Upright, seen from both ways along the street.
     const float w=.95f,h=n*1.02f+.1f,y=base+.4f+2.6f*rnd();if(y+h>b.top-.5f)continue;
     const P3 o{a.x+fx*u+nx*.3f,y,a.z+fz*u+nz*.3f},far{o.x+nx*w,y,o.z+nz*w};
     board(o,nx,nz,w,h,word,col,true,fx*.13f,fz*.13f);board(far,-nx,-nz,w,h,word,col,true,-fx*.13f,-fz*.13f);
     p.quad({far.x-fx*.13f,y,far.z-fz*.13f},{far.x-fx*.13f,y+h,far.z-fz*.13f},{far.x+fx*.13f,y+h,far.z+fz*.13f},{far.x+fx*.13f,y,far.z+fz*.13f},0x23262c);
    }else{
     const float h=1.15f,w=std::min(n*1.25f,len-u-1.f);if(w<n*.9f)continue;
     const P3 o{a.x+fx*(u+w),base,a.z+fz*(u+w)};
     board(o,-fx,-fz,w,h,word,col,false,nx*.22f,nz*.22f);
     p.quad({o.x,base+h,o.z},{o.x+nx*.22f,base+h,o.z+nz*.22f},{o.x-fx*w+nx*.22f,base+h,o.z-fz*w+nz*.22f},{o.x-fx*w,base+h,o.z-fz*w},0x23262c);
     u+=w;
    }
   }
  }
 }
 // Lights along the crown of a tower, and up the corners of some.
 const float tall=b.top-b.front;constexpr uint32_t glow[]={0xffc36b,0xffe2b0,0xfff0d8,0xffb35a,0x6f9bff,0xff5a4a,0xc9f0ff};
 if(!style&&tall>42.f&&(b.seed>>5&3)!=0){
  const uint32_t tint=glow[(b.seed>>15)%7];const float band=lod==0?.35f:lod==1?.6f:1.3f;
  for(int k=0;k<b.corners;k++){
   const P3 a=at(k,b.top),d=at(k+1,b.top);const float dx=d.x-a.x,dz=d.z-a.z,l=1.f/std::max(1e-4f,std::hypot(dx,dz)),nx=-dz*l*.06f,nz=dx*l*.06f;
   if(dx*dx+dz*dz<(lod?16.f:2.f))continue;
   p.quad({a.x+nx,b.top-band-.2f,a.z+nz},{a.x+nx,b.top-.2f,a.z+nz},{d.x+nx,b.top-.2f,d.z+nz},{d.x+nx,b.top-band-.2f,d.z+nz},tint,3);
   if(tall>80.f&&(b.seed>>8&1)&&lod<2){
    const float w=lod?.5f:.28f,ex=dx*l*w,ez=dz*l*w,low=b.front+12.f;
    p.quad({a.x+nx,low,a.z+nz},{a.x+nx,b.top-.5f,a.z+nz},{a.x+nx+ex,b.top-.5f,a.z+nz+ez},{a.x+nx+ex,low,a.z+nz+ez},tint,3);
   }
  }
 }
 const uint32_t roof=shade(c.land==City::Winter?0xbfc6cfu:0x5d6064u,.75f+.5f*float(b.seed>>22&15)/15.f);
 for(int k=0;k<b.tris;k+=3){
  const auto i=[&](int j){return at(c.tris[b.tri+k+j],b.top);};p.tri(i(0),i(1),i(2),roof,38,0,1,0);
 }
 if(lod>1||style==1||style==2||style==7)return;
 // The edge of the roof, and what stands on it.
 const uint32_t edge=shade(rgb,1.12f);constexpr float up=.42f,in=.28f;
 for(int k=0;k<b.corners;k++){
  const P3 a=at(k,b.top),d=at(k+1,b.top);const float dx=d.x-a.x,dz=d.z-a.z,len=std::hypot(dx,dz);if(len<(lod?6.f:2.f))continue;
  const float nx=-dz/len,nz=dx/len;const P3 A{a.x+nx*.06f,b.top-.25f,a.z+nz*.06f},D{d.x+nx*.06f,b.top-.25f,d.z+nz*.06f};
  auto hi=[&](const P3& q,float o){return P3{q.x-nx*o,b.top+up,q.z-nz*o};};
  p.quad(A,hi(A,0),hi(D,0),D,edge,38);p.quad(hi(A,0),hi(A,in),hi(D,in),hi(D,0),edge,38);
  if(!lod)p.quad({D.x-nx*in,b.top,D.z-nz*in},hi(D,in),hi(A,in),{A.x-nx*in,b.top,A.z-nz*in},edge,38);
 }
 c.attic(b,[&](const City::Box& q){
  const P3 m{q.x,b.top,q.z};
  if(q.kind==1){ // A steel tank on legs.
   if(lod)return;const uint32_t steel=0x9aa1a6;constexpr int n=10;
   for(int i=0;i<n;i++){const float u=6.2831853f*i/n,v=6.2831853f*(i+1)/n;const P3 a{m.x+std::cos(u)*q.w,m.y+.7f,m.z+std::sin(u)*q.w},d{m.x+std::cos(v)*q.w,m.y+.7f,m.z+std::sin(v)*q.w};
    const P3 A{a.x,m.y+q.h,a.z},D{d.x,m.y+q.h,d.z};p.tri(a,A,D,steel,38,std::cos(.5f*(u+v)),0,std::sin(.5f*(u+v)));p.tri(a,D,d,steel,38,std::cos(.5f*(u+v)),0,std::sin(.5f*(u+v)));p.tri(A,{m.x,m.y+q.h+.25f,m.z},D,steel,38,0,1,0);}
   for(float s:{-1.f,1.f})for(float t:{-1.f,1.f})p.bar({m.x+s*q.w*.6f-.06f,m.y,m.z+t*q.w*.6f},{m.x+s*q.w*.6f+.06f,m.y,m.z+t*q.w*.6f},.06f,0,.75f,0x5b6066,38,true);
   return;
  }
  const P3 a{m.x-q.ux*q.l,m.y,m.z-q.uz*q.l},d{m.x+q.ux*q.l,m.y,m.z+q.uz*q.l};
  p.bar(a,d,q.w,0,q.h,q.kind==2?0x8a9095:q.kind==4?shade(rgb,.8f):edge,38,true);
  if(q.kind==4){for(float y=.8f;y<q.h-.8f;y+=.62f)p.bar({a.x-q.ux*.05f,a.y,a.z-q.uz*.05f},{d.x+q.ux*.05f,d.y,d.z+q.uz*.05f},q.w+.05f,y,y+.24f,0x4b5157,38,true);
   p.bar({a.x-q.ux*.12f,a.y,a.z-q.uz*.12f},{d.x+q.ux*.12f,d.y,d.z+q.uz*.12f},q.w+.12f,q.h-.32f,q.h+.05f,0xb7b2a6,38,true);}
  if(q.kind==2&&!lod)for(float s=-q.l+.45f;s<q.l-.3f;s+=.95f){ // Fans on top.
   const P3 m_{m.x+q.ux*s,m.y+q.h+.02f,m.z+q.uz*s};for(int k=0;k<8;k++){const float u=.7853982f*k,v=u+.7853982f;p.tri(m_,{m_.x+std::cos(v)*.36f,m_.y,m_.z+std::sin(v)*.36f},{m_.x+std::cos(u)*.36f,m_.y,m_.z+std::sin(u)*.36f},0x2a2e33,38,0,1,0);}}
  if(q.kind==0){p.bar({a.x-q.ux*.2f,a.y,a.z-q.uz*.2f},{d.x+q.ux*.2f,d.y,d.z+q.uz*.2f},q.w+.2f,q.h,q.h+.18f,0x6f7377,38,true);
   if(!lod){const float X=m.x-q.uz*(q.w+.03f),Z=m.z+q.ux*(q.w+.03f);p.quad({X-q.ux*.45f,m.y,Z-q.uz*.45f},{X-q.ux*.45f,m.y+2.05f,Z-q.uz*.45f},{X+q.ux*.45f,m.y+2.05f,Z+q.uz*.45f},{X+q.ux*.45f,m.y,Z+q.uz*.45f},0x4a5258,38);
    p.quad({X-q.ux*.2f,m.y+2.25f,Z-q.uz*.2f},{X-q.ux*.2f,m.y+2.4f,Z-q.uz*.2f},{X+q.ux*.2f,m.y+2.4f,Z+q.uz*.2f},{X+q.ux*.2f,m.y+2.25f,Z+q.uz*.2f},0xfff0d0,3);}}
 });
 if(tall>70.f&&lod<2){float x=0,z=0;for(int k=0;k<b.corners;k++){x+=at(k,0).x/b.corners;z+=at(k,0).z/b.corners;} // A mast with its red light.
  if(c.roof(x,z,b.top+.1f)==b.top){p.bar({x-.09f,b.top,z},{x+.09f,b.top,z},.09f,0,9.f,0x8a8f94,38,true);p.bar({x-.16f,b.top+9.f,z},{x+.16f,b.top+9.f,z},.16f,0,.32f,0xff2a1c,3,true);}}
}
// Lamps stand every 31.25 m on both sides, where the shader puts their light.
// Trees fill the gaps between them.
constexpr float LampStep=31.25f;
inline void lamp(Painter& p,P3 q,float rx,float rz,float side,bool bridge){
 // rx, rz point to the right of the road, side is where the post stands.
 const float ix=-rx*side,iz=-rz*side;const uint32_t metal=0x4a4f56;
 auto post=[&](P3 a,P3 b,float w){ // A square bar between any two points.
  const float ux=b.x-a.x,uy=b.y-a.y,uz=b.z-a.z,l=1.f/std::max(1e-4f,std::sqrt(ux*ux+uy*uy+uz*uz));
  const P3 s=std::abs(uy*l)>.7f?P3{w,0,0}:P3{uz*l*w,0,-ux*l*w},t=std::abs(uy*l)>.7f?P3{0,0,w}:P3{0,w,0};
  auto at=[&](const P3& o,int i,int j){return P3{o.x+s.x*i+t.x*j,o.y+s.y*i+t.y*j,o.z+s.z*i+t.z*j};};
  p.quad(at(a,1,-1),at(b,1,-1),at(b,1,1),at(a,1,1),metal);p.quad(at(a,-1,1),at(b,-1,1),at(b,-1,-1),at(a,-1,-1),metal);
  p.quad(at(a,1,1),at(b,1,1),at(b,-1,1),at(a,-1,1),metal);p.quad(at(a,-1,-1),at(b,-1,-1),at(b,1,-1),at(a,1,-1),metal);
 };
 const float high=bridge?8.2f:7.6f;const P3 top{q.x,q.y+high,q.z},tip{q.x+ix*2.3f,q.y+high+.45f,q.z+iz*2.3f};
 post({q.x,q.y-.3f,q.z},top,.075f);post(top,tip,.05f);
 p.bar({tip.x-ix*.55f,tip.y-.12f,tip.z-iz*.55f},{tip.x+ix*.45f,tip.y-.10f,tip.z+iz*.45f},.13f,0,.09f,0x3a3f46);
 p.quad({tip.x-ix*.5f-rx*0.f+rz*.11f,tip.y-.125f,tip.z-iz*.5f-rx*.11f},{tip.x+ix*.4f+rz*.11f,tip.y-.105f,tip.z+iz*.4f-rx*.11f},{tip.x+ix*.4f-rz*.11f,tip.y-.105f,tip.z+iz*.4f+rx*.11f},{tip.x-ix*.5f-rz*.11f,tip.y-.125f,tip.z-iz*.5f+rx*.11f},0xffe3b8,26);
}
// Camphor and banyan: a forked trunk under several clumps of leaf sprays.
// Normals point away from the middle of a clump, so light wraps around it.
// The clumps come from the seed alone, so every level of detail of a tree has
// the same outline and only the number of sprays differs.
// Spruce and fir: skirts of hanging boughs around a straight trunk, with snow on
// them where it is winter.
inline void conifer(Painter& p,P3 q,float size,uint32_t seed,int detail,bool snow){
 constexpr uint32_t leaf[]={0x24402f,0x2b4a33,0x1f3a2c,0x31503a};
 uint32_t r=seed*2654435761u|1u;auto rnd=[&]{r^=r<<13;r^=r>>17;r^=r<<5;return float(r>>8)/16777216.f;};for(int i=0;i<3;i++)rnd();
 const float h=size*(1.25f+.5f*rnd()),wide=h*(.17f+.05f*rnd()),turn=rnd()*6.28f;const uint32_t tone=leaf[(seed>>7)&3];
 const int tiers=detail>2?9:detail?6:4,sides=detail>2?11:detail?7:5;
 for(int i=0;i<3;i++){const float u=2.0944f*i,v=u+2.0944f,w=.022f*h;const P3 a{q.x+std::cos(u)*w,q.y-.5f,q.z+std::sin(u)*w},b{q.x+std::cos(v)*w,q.y-.5f,q.z+std::sin(v)*w},c{q.x,q.y+h*.5f,q.z};p.tri(a,c,b,0x43362c,0,std::cos(u),0,std::sin(u));}
 for(int k=0;k<tiers;k++){
  const float t=float(k)/tiers,low=q.y+h*(.11f+.89f*t),top=low+h*(1.55f/tiers)*(1.f-.25f*t),R=wide*(1.06f-t)*(.92f+.16f*rnd());
  for(int i=0;i<sides;i++){
   const float a=turn+k*.7f+6.2831853f*i/sides,b=a+6.2831853f/sides,m=.5f*(a+b),d=R*(.80f+.40f*rnd()),drop=h*.030f*rnd();
   const P3 tip{q.x+std::cos(m)*d,low-drop,q.z+std::sin(m)*d},A{q.x+std::cos(a)*R*.62f,low+h*.022f,q.z+std::sin(a)*R*.62f},B{q.x+std::cos(b)*R*.62f,low+h*.022f,q.z+std::sin(b)*R*.62f},T{q.x,std::min(top,q.y+h),q.z};
   const float light=.74f+.34f*t+.22f*rnd();const uint32_t dark=shade(tone,light),pale=snow&&rnd()<.72f?shade(0xe4eaf1,.86f+.14f*t):dark;
   auto put=[&](const P3& e,uint32_t rgb,float up){const float x=e.x-q.x,z=e.z-q.z,l=std::sqrt(x*x+z*z)+1e-3f,g=1.f/std::sqrt(1+up*up);p.out.push_back({e.x-p.ox,e.y,e.z-p.oz,rgb,x/l*g,up*g,z/l*g,9});};
   const float mx=std::cos(m)*.01f,mz=std::sin(m)*.01f;(void)mx;(void)mz;
   put(A,pale,.55f);put(T,pale,.9f);put(B,pale,.55f);put(A,dark,.2f);put(B,dark,.2f);put(tip,pale,.35f);
  }
 }
}
// A tree without its leaves: the trunk forks and forks again.
inline void barren(Painter& p,P3 q,float size,uint32_t seed,int detail){
 uint32_t r=seed*2654435761u|1u;auto rnd=[&]{r^=r<<13;r^=r>>17;r^=r<<5;return float(r>>8)/16777216.f;};for(int i=0;i<3;i++)rnd();
 const float h=size*(.95f+.3f*rnd());const uint32_t bark=(seed>>9&3)?0x4a4038:0xb9b4aa;const int deep=detail>1?4:detail?3:2;
 auto limb=[&](const P3& a,const P3& b,float wa,float wb){for(int i=0;i<3;i++){const float u=2.0944f*i,v=u+2.0944f;const P3 A{a.x+std::cos(u)*wa,a.y,a.z+std::sin(u)*wa},B{a.x+std::cos(v)*wa,a.y,a.z+std::sin(v)*wa},C{b.x+std::cos(v)*wb,b.y,b.z+std::sin(v)*wb},D{b.x+std::cos(u)*wb,b.y,b.z+std::sin(u)*wb};
   p.tri(A,D,C,bark,0,std::cos(u),.2f,std::sin(u));p.tri(A,C,B,bark,0,std::cos(v),.2f,std::sin(v));}};
 struct Twig {P3 at;float dx,dy,dz,l,w;int level;};Twig stack[40];int n=0;stack[n++]={{q.x,q.y-.4f,q.z},(rnd()-.5f)*.15f,1,(rnd()-.5f)*.15f,h*.36f,h*.026f,0};int drawn=0;
 while(n&&drawn<38){const Twig t=stack[--n];const P3 e{t.at.x+t.dx*t.l,t.at.y+t.dy*t.l,t.at.z+t.dz*t.l};limb(t.at,e,t.w,t.w*.62f);drawn++;if(t.level+1>=deep)continue;
  const int forks=t.level?2:4;const float a0=rnd()*6.28f;for(int i=0;i<forks&&n<40;i++){const float a=a0+6.2831853f*i/forks+rnd()*.7f,out=.42f+.35f*rnd();float dx=t.dx*.6f+std::cos(a)*out,dy=t.dy*.75f+.32f,dz=t.dz*.6f+std::sin(a)*out;const float l=1.f/std::sqrt(dx*dx+dy*dy+dz*dz);stack[n++]={e,dx*l,dy*l,dz*l,t.l*(.62f+.16f*rnd()),t.w*.58f,t.level+1};}}
}
// What stands beside the road here; the sort follows the land and the seed.
inline bool native(Painter& p,const P3& q,float size,uint32_t seed,int detail){
 const auto& c=city();
 if(c.land==City::Winter){if(seed>>11&3)barren(p,q,size,seed,detail);else conifer(p,q,size,seed,detail,true);return true;}
 if(c.land==City::Alpine||(c.land==City::Mountain&&(q.y>90.f||(seed>>11&3)==0))){conifer(p,q,size,seed,detail,q.y>c.snowline*.9f);return true;}
 return false;
}
inline void tree(Painter& p,P3 q,float size,uint32_t seed,int detail,bool trunk=false){ // trunk: also without detail.
 if(native(p,q,size,seed,detail))return;
 constexpr uint32_t lush[]={0x35582f,0x416430,0x2f4f31,0x4b6a35,0x3b5a2a},gold[]={0xc79a2e,0xb98a28,0xd3a93c,0x9c8a34,0xc08f2a},pale[]={0x5f7a35,0x6c8238,0x54702f,0x7a8a3c,0x66803a};
 const int land_=city().land;const uint32_t* leaf=land_==City::Desert?gold:land_==City::Steppe?pale:lush;
 uint32_t r=seed*2654435761u|1u;auto rnd=[&]{r^=r<<13;r^=r>>17;r^=r<<5;return float(r>>8)/16777216.f;};for(int i=0;i<3;i++)rnd();
 const float h=size*(.85f+.3f*rnd()),spread=h*(.30f+.10f*rnd()),bare=h*.34f;const uint32_t bark=land_==City::Steppe?0xb5b1a6:0x4d4237,tone=leaf[(seed>>7)%5];
 auto limb=[&](P3 a,P3 b,float wa,float wb,int sides){
  for(int i=0;i<sides;i++){const float u=6.2831853f*i/sides,v=6.2831853f*(i+1)/sides;const float cu=std::cos(u),su=std::sin(u),cv=std::cos(v),sv=std::sin(v);
   const P3 A{a.x+cu*wa,a.y,a.z+su*wa},B{a.x+cv*wa,a.y,a.z+sv*wa},C{b.x+cv*wb,b.y,b.z+sv*wb},D{b.x+cu*wb,b.y,b.z+su*wb};
   p.tri(A,D,C,bark,0,cu,0,su);p.tri(A,C,B,bark,0,cv,0,sv);}
 };
 const float lean=(rnd()-.5f)*.5f,lead=(rnd()-.5f)*.5f;const P3 fork{q.x+lean,q.y+bare,q.z+lead};
 if(detail||trunk)limb({q.x,q.y-.5f,q.z},fork,.035f*h,.024f*h,detail>1?6:3);
 // Big trees get more leaves, not bigger ones.
 const int clumps=detail?7:4,sprays=detail>2?std::clamp(int(26.f*h*h/30.f),26,64):detail>1?17:detail?10:5;
 const float card=(detail>2?.37f*std::sqrt(32.f/sprays):detail>1?.55f:detail?.74f:1.22f)*h/7.f;
 const float turn=rnd()*6.28f;
 for(int k=0;k<clumps;k++){
  const float a=turn+k*2.399963f,o=k?spread*(.42f+.30f*rnd()):0.f,R=spread*(k?.52f+.16f*rnd():.68f);
  const P3 m{fork.x+std::cos(a)*o,q.y+(k?h*(.52f+.22f*rnd()):h*.80f),fork.z+std::sin(a)*o};
  if(detail>1){
   // A limb that leaves the trunk steeply and bends outwards into its crown.
   const P3 knee{fork.x+std::cos(a)*o*.38f,fork.y+(m.y-R*.2f-fork.y)*.62f,fork.z+std::sin(a)*o*.38f};
   limb(fork,knee,.018f*h,.012f*h,3);
   auto twig=[&](const P3& u,const P3& v,float w){const float dx=v.x-u.x,dz=v.z-u.z,l=1.f/std::max(1e-3f,std::hypot(dx,dz)),nx=dz*l*w,nz=-dx*l*w;const P3 A{u.x+nx,u.y,u.z+nz},B{u.x-nx,u.y,u.z-nz};p.tri(A,v,B,bark,0,nx/w,.3f,nz/w);p.tri(B,v,A,bark,0,-nx/w,.3f,-nz/w);};
   twig(knee,{m.x,m.y,m.z},.011f*h);const float side=a+1.1f;twig(knee,{m.x+std::cos(side)*R*.55f,m.y-R*.1f,m.z+std::sin(side)*R*.55f},.008f*h);twig(knee,{m.x+std::cos(a-1.1f)*R*.55f,m.y+R*.05f,m.z+std::sin(a-1.1f)*R*.55f},.008f*h);
  }
  const float light=.80f+.40f*rnd();const uint32_t kept=r;
  for(int i=0;i<sprays;i++){
   // Even over the sphere, a few inside it.
   const float y=1.f-2.f*(i+.5f)/sprays,f=std::sqrt(std::max(0.f,1.f-y*y)),t=i*2.399963f+k,deep=.72f+.34f*rnd();
   const float nx=f*std::cos(t),nz=f*std::sin(t);const P3 c{m.x+nx*R*deep,m.y+y*R*.78f*deep,m.z+nz*R*deep};
   // Each spray hangs a little and is turned at random.
   const float w=card*(.7f+.6f*rnd()),g=rnd()*6.28f,tilt=.5f+.7f*rnd();
   float ux=std::cos(g),uz=std::sin(g),vx=-uz*(1-tilt*.5f)+nx*.3f,vz=ux*(1-tilt*.5f)+nz*.3f,vy=-tilt*.75f;
   const uint32_t rgb=shade(tone,light*(.74f+.30f*(y*.5f+.5f)+.22f*rnd()));
   const float N=1.f/std::max(1e-4f,std::sqrt(nx*nx+(y+.45f)*(y+.45f)+nz*nz));
   auto at=[&](float s,float e){return V{c.x+ux*w*s+vx*w*e-p.ox,c.y+vy*w*e+.12f*w*std::abs(s),c.z+uz*w*s+vz*w*e-p.oz,rgb,nx*N,(y+.45f)*N,nz*N,9};};
   // Two leaves from one stem, of unlike length and green, not one sheet.
   const float la=.85f+.35f*rnd(),lb=.85f+.35f*rnd();const uint32_t rgb2=shade(rgb,.82f+.34f*rnd());
   V a0=at(0,-.92f),a1=at(-.92f*la,.30f*la),a2=at(-.24f,1.12f*la),b0=a0,b1=at(.24f,1.12f*lb),b2=at(.92f*lb,.30f*lb);b0.rgb=b1.rgb=b2.rgb=rgb2;
   p.out.push_back(a2);p.out.push_back(a1);p.out.push_back(a0);p.out.push_back(b1);p.out.push_back(b0);p.out.push_back(b2);
  }
  r=kept;rnd();
 }
}
// Levels of one tree: which vertices belong to which is written above the
// material and taken off again before upload. An empty triangle at its foot
// comes first, so all of a tree changes over at one distance.
struct Level {static constexpr uint32_t Near=0x100,Mid=0x200,Far=0x400,Foot=0x800,Thin=0x1000;};
inline void levelled(Painter& p,P3 q,float size,uint32_t seed,int detail,uint32_t level,bool trunk=false){
 for(int i=0;i<3;i++)p.out.push_back({q.x-p.ox,q.y,q.z-p.oz,seed,size,float(detail),1,9|level|Level::Foot});
 const size_t from=p.out.size();tree(p,q,size,seed,detail,trunk);
 for(size_t i=from;i<p.out.size();i++)p.out[i].kind|=level;
}
// Distance from a point to the edge of the nearest road on the ground there.
inline float roadside(const City& c,float x,float z,float y){
 float best=99;
 for(const auto& s:c.segs[c.bucket(x,z)]){
  const auto& e=c.edges[s.edge];const P3& a=c.at(e,s.k);const P3& b=c.at(e,s.k+1);const float vx=b.x-a.x,vz=b.z-a.z,t=sat(((x-a.x)*vx+(z-a.z)*vz)/std::max(1e-4f,vx*vx+vz*vz));
  const float h=a.y+t*(b.y-a.y);if(h<y-3.f||h>y+14.f)continue;
  best=std::min(best,std::hypot(x-a.x-t*vx,z-a.z-t*vz)-e.width*.5f);
 }
 return best;
}
inline float houseAt(const City& c,float x,float z){
 // Distance to the nearest wall, and minus one inside a building.
 float best=99;
 for(const auto& w:c.walls[c.bucket(x,z)]){
  if(w.high-w.low<2.5f)continue; // A parapet.
  const float vx=w.x1-w.x0,vz=w.z1-w.z0,t=sat(((x-w.x0)*vx+(z-w.z0)*vz)/std::max(1e-4f,vx*vx+vz*vz));best=std::min(best,std::hypot(x-w.x0-t*vx,z-w.z0-t*vz));
 }
 if(best>.3f)for(int b:c.roofs[c.bucket(x,z)])if(c.inside(c.buildings[b],x,z))return -1; // Also in the middle of a big hall, far from any wall.
 return best;
}
// Vertices of a tree with light leaves, and at most with all of them.
constexpr int LightCost=3+36+7*(36+17*6);
inline size_t fineCost(float size){const float h=size*1.15f;return size_t(3+36+7*(36+6*std::clamp(int(26.f*h*h/30.f),26,64)));}
struct Tree {P3 at;float size;uint32_t seed;int fine;float road=0;};
constexpr float Deep=30.f;
inline void furnish(Painter& p,const City& c,const Seg& s,std::vector<Tree>* trees){
 const auto& e=c.edges[s.edge];if(e.tunnel()||e.kind==5)return;const bool lived=c.settled(c.at(e,s.k).x,c.at(e,s.k).z);
 const P3 a=c.at(e,s.k),b=c.at(e,s.k+1);float run=0;for(int k=0;k<s.k;k++)run+=std::hypot(c.at(e,k+1).x-c.at(e,k).x,c.at(e,k+1).z-c.at(e,k).z);
 const float len=std::hypot(b.x-a.x,b.z-a.z),half=e.width*.5f,step=LampStep*.5f;float rx,rz;c.across(e,s.k,rx,rz);
 for(int n=int(std::ceil((run-step*.5f)/step));;n++){
  const float at=n*step+step*.5f;if(at<run)continue;if(at>=run+len)break;
  const bool light=(n&1)==0;if(light==(trees!=nullptr))continue;if(light&&!lived)continue;if(!light&&(e.bridge()||e.link()))continue;
  const float t=(at-run)/len;const P3 m{a.x+t*(b.x-a.x),a.y+t*(b.y-a.y),a.z+t*(b.z-a.z)};
  if(!light&&!lived&&(uint32_t(n*7919+s.edge*131)*2654435761u>>28)>3)continue;
  for(int side:{-1,1}){
   if(light&&e.width<8.f&&side!=((n&2)?1:-1))continue;
   const float out=half+(light?e.bridge()?.62f:.5f:1.25f);const P3 q{m.x+rx*out*side,m.y+.1f,m.z+rz*out*side};
   if(c.blocks(q.x,q.y,q.z,light?9.f:7.f,light?.2f:.6f)||(light&&c.blocks(q.x-rx*2.6f*side,q.y+7.f,q.z-rz*2.6f*side,2.4f,.2f))||houseAt(c,q.x,q.z)<(light?.5f:1.9f))continue;
   if(!e.bridge()&&std::abs(c.terrain(q.x,q.z)-m.y)>1.6f&&!light)continue;
   // An empty triangle at the foot tells the renderer what stands here.
   if(light){for(int i=0;i<3;i++)p.out.push_back({q.x-p.ox,q.y,q.z-p.oz,uint32_t(e.bridge()),rx,rz,2.f*side,Level::Foot});lamp(p,q,rx,rz,float(side),e.bridge());}
   else trees->push_back({q,5.4f,uint32_t(n*7919+side*131+s.edge*2713)*2654435761u>>8,3});
  }
 }
}
inline void woods(const City& c,const Stream::TileRef& ref,std::vector<Tree>& trees){
 const float ox=ref.x*Stream::width,oz=ref.z*Stream::width;
 // Woods on the slopes and in the parks.
 const int every=ref.lod==0?1:ref.lod==1?2:4;
 if(ref.lod<2)for(int j=0;j<28;j+=every)for(int i=0;i<28;i+=every){
  const uint32_t seed=uint32_t((ref.x*28+i)*73856093)^uint32_t((ref.z*28+j)*19349663);const uint32_t h=seed*2654435761u>>5;
  const float x=ox+(i+.2f+.6f*float(h&255)/255.f)*Stream::width/28,z=oz+(j+.2f+.6f*float(h>>8&255)/255.f)*Stream::width/28,y=c.terrain(x,z);
  if(y<2.f||c.covered(x,z)==2)continue;
  const uint8_t cov=c.covered(x,z);const bool park=cov==1;if(!park&&((h>>16&3)==0||cov==4||(cov==3&&(h>>24&15)!=0)))continue;
  // Where the land is not green by itself: a few trees in the open, spruce on
  // the shaded slopes below the snow, none among the dunes.
  if(c.land&&c.land!=City::Winter&&!park){
   if(y>.80f*c.snowline)continue;
   float ax=0,az=0;c.terrain(x,z,&ax,&az);const float grove=rough(int(std::floor(x/90)),int(std::floor(z/90)));
   if(c.land==City::Desert)continue;
   if(c.land==City::Steppe&&(h>>13&63)>1)continue;
   if(c.land==City::Alpine&&(std::hypot(ax,az)<.10f||az>.05f||grove<.40f))continue;
   if(c.land==City::Mountain&&grove<.22f)continue;
  }
  if(!park){float gx=0,gz=0;c.terrain(x,z,&gx,&gz);if(std::hypot(gx,gz)<.16f&&(h>>22&7)!=0)continue;}
  if(c.blocks(x,y,z,11.f,2.5f)||roadside(c,x,z,y)<(park?3.5f:7.f)||houseAt(c,x,z)<3.6f)continue;
  const float size=6.f+4.5f*float(h>>18&15)/15.f;
  if(ref.lod)trees.push_back({{x,y,z},size,h,0,0});
  else{
   // A square or a lawn can be driven on, however far the street is: only
   // slopes are left to the woods. Trees on the flat come after those at a street.
   float gx=0,gz=0;c.terrain(x,z,&gx,&gz);const float road=roadside(c,x,z,y);
   trees.push_back({{x,y,z},size,h,3,std::hypot(gx,gz)<.22f?std::min(road,9.f):road});
  }
 }
}
inline void road(Painter& p,const City& c,const Seg& s,int lod){
 const auto& e=c.edges[s.edge];const P3 a=c.at(e,s.k),b=c.at(e,s.k+1);
 float ax,az,bx,bz;c.across(e,s.k,ax,az);c.across(e,s.k+1,bx,bz);
 const float half=e.width*.5f,up=.014f*(6-e.kind)+.0021f*(s.edge%6)+(lod?.10f*lod:0.f);
 auto L=[&](float w,float h){return P3{a.x+ax*w,a.y+h,a.z+az*w};};auto R=[&](float w,float h){return P3{b.x+bx*w,b.y+h,b.z+bz*w};};
 // Markings stop short of a junction.
 const bool plain=(s.k<3&&c.arms[c.ids[e.first]].size()>2)||(s.k+4>=e.count&&c.arms[c.ids[e.first+e.count-1]].size()>2)||e.kind==5;
 float run=0;for(int k=0;k<s.k;k++)run+=std::hypot(c.at(e,k+1).x-c.at(e,k).x,c.at(e,k+1).z-c.at(e,k).z);
 const float len=std::hypot(b.x-a.x,b.z-a.z);
 // Half width, plus 100 for one way, plus 200 without markings.
 // And 1000 under the ceiling of a tunnel.
 const bool vault=e.tunnel()&&c.terrain(.5f*(a.x+b.x),.5f*(a.z+b.z))>.5f*(a.y+b.y)+5.f;
 const float form=half+(e.oneway()?100.f:0.f)+(plain?200.f:0.f)+(vault?1000.f:0.f);const uint32_t asphalt=e.bridge()?0x33363b:0x2c2f34;
 auto lay=[&](const P3& q,float x,float z){p.out.push_back({q.x-p.ox,q.y,q.z-p.oz,asphalt,x,z,form,31});};
 lay(L(-half,up),-half,run);lay(R(-half,up),-half,run+len);lay(R(half,up),half,run+len);
 lay(L(-half,up),-half,run);lay(R(half,up),half,run+len);lay(L(half,up),half,run);
 if(lod>1){
  // Half a kilometre away a bridge is still a deck with an edge and piers.
  const float mx=.5f*(a.x+b.x),mz=.5f*(a.z+b.z),my=.5f*(a.y+b.y),earth=c.terrain(mx,mz);
  if(e.bridge()&&earth<my-1.6f){
   p.bar({a.x,a.y,a.z},{b.x,b.y,b.z},half+City::verge(e),-DeckDepth,up-.05f,0x8b8d8c);
   for(int side:{-1,1}){const float w=side*(half+City::verge(e));p.bar(L(w,0),R(w,0),.15f,0,.8f,0x9b9d9c);}
   if(my-earth>4.5f&&s.k%12==4)p.bar({mx-1.2f,earth-2.f,mz},{mx+1.2f,earth-2.f,mz},1.3f,0,my-DeckDepth-earth+2.f,0x8a8c8b,0,true);
  }
  return;
 }
 const float verge=City::verge(e);const bool lifted=e.kind<5&&!e.link()&&!e.tunnel()&&!e.fast();
 const float mx=.5f*(a.x+b.x),my=.5f*(a.y+b.y),mz=.5f*(a.z+b.z);const float earth=c.terrain(mx,mz);
 for(int side:{-1,1}){
  const float w0=side*half,w1=side*(half+verge),h=lifted?KerbRise:.02f;
  // Footways end where another road comes in.
  const float px=mx+.5f*(ax+bx)*side*(half+.3f),pz=mz+.5f*(az+bz)*side*(half+.3f);
  const float ex=mx+.5f*(ax+bx)*w1,ez=mz+.5f*(az+bz)*w1;const bool shut=!c.opens(s.edge,px,my,pz,.05f)&&!c.opens(s.edge,ex,my,ez,-.15f)&&!c.opens(s.edge,L(w1,0).x,a.y,L(w1,0).z,-.3f)&&!c.opens(s.edge,R(w1,0).x,b.y,R(w1,0).z,-.3f);
  if(!shut&&lod==0&&e.tunnel()){ // The ground is cut away here too, so where tunnels fork the floor goes on.
   const float far=side*(half+verge+.15f);const P3 i0=L(w0,-.03f),i1=R(w0,-.03f),o0=L(far,-.03f),o1=R(far,-.03f);
   for(const P3& q:side>0?std::array<P3,6>{i0,i1,o1,i0,o1,o0}:std::array<P3,6>{o0,o1,i1,o0,i1,i0})p.out.push_back({q.x-p.ox,q.y,q.z-p.oz,0x3c3e41,0,0,0,36});
  }
  if(shut&&(lod==0||e.bridge())){
   const float rim=e.tunnel()?side*(half+verge+.15f):w1; // As wide as the ground was cut, also where no wall stands.
   const P3 i0=L(w0,h),i1=R(w0,h),o0=L(rim,h),o1=R(rim,h);
   for(const P3& q:side>0?std::array<P3,6>{i0,i1,o1,i0,o1,o0}:std::array<P3,6>{o0,o1,i1,o0,i1,i0})p.out.push_back({q.x-p.ox,q.y,q.z-p.oz,e.fast()?0x3a3c3fu:0x565759u,0,0,0,36});
   if(lod==0&&lifted){if(side>0)p.quad(L(w0,0),R(w0,0),i1,i0,0x8c8e90);else p.quad(i0,i1,R(w0,0),L(w0,0),0x8c8e90);}
   if(lod==0&&!e.bridge()&&!e.tunnel()){// Where the slope falls away, or a lower street was cut into it, a
    // retaining wall reaches down to the ground.
    const float dx=(b.x-a.x)/std::max(.01f,len),dz=(b.z-a.z)/std::max(.01f,len);const P3 u=L(w1,0),v=R(w1,0);
    float f0=c.skirt(s.edge,u.x,u.y,u.z,dx,dz),f1=c.skirt(s.edge,v.x,v.y,v.z,dx,dz);
    for(int i=1,n=int(len/3.f)+1;i<n;i++){const float t=float(i)/n,lim=c.skirt(s.edge,u.x+t*(v.x-u.x),u.y+t*(v.y-u.y),u.z+t*(v.z-u.z),dx,dz),here=f0+t*(f1-f0);if(lim<here-.6f){f0=std::min(f0,lim);f1=std::min(f1,lim);}}
    const P3 d0=L(w1,-f0),d1=R(w1,-f1);if(side>0)p.quad(o0,o1,d1,d0,0x77797a);else p.quad(d0,d1,o1,o0,0x77797a);}
  }
  if(e.fast()&&!lod)c.fence(s.edge,s.k,side,[&](const P3& r0,const P3& r1){ // A steel rail on short posts.
   p.bar(r0,r1,.05f,.45f,.80f,0xb9bec2);p.bar({r0.x-.07f,r0.y,r0.z},{r0.x+.07f,r0.y,r0.z},.07f,-.3f,.62f,0x8b9094);});
  if(e.bridge()||e.tunnel())c.fence(s.edge,s.k,side,[&](const P3& r0,const P3& r1){
   if(e.tunnel()){
    // Tiled wall with a strip of light under the ceiling.
    const float high=c.bank(r0,r1);p.bar(r0,r1,.15f,-.3f,high,0xb9b7ae);if(high>4.6f)p.bar({r0.x-ax*side*.25f,r0.y,r0.z-az*side*.25f},{r1.x-bx*side*.25f,r1.y,r1.z-bz*side*.25f},.06f,4.3f,4.42f,0xffe2b0,3);
   }else{
    p.bar(r0,r1,.12f,-DeckDepth,.42f,0x9b9d9c);if(lod==0){p.bar(r0,r1,.045f,.92f,1.0f,0xc9ccce);p.bar(r0,{r0.x+.12f*(r1.x-r0.x),r0.y+.12f*(r1.y-r0.y),r0.z+.12f*(r1.z-r0.z)},.05f,.42f,.95f,0xb4b7b9);
     // Only the great river bridges are dressed in light, a warm gold.
     if(c.names[e.name].find("\xe5\xa4\xa7\xe6\xa1\xa5")!=std::string::npos)p.bar(r0,r1,.135f,.30f,.36f,0xffc27a,3);}
   }
  });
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
 if(e.tunnel()&&earth>my+5.f){
  // Wider than the walls, so that the ceilings of a fork overlap.
  const float roof=full+1.1f;// Where two pieces meet at an angle each reaches a little past the bend.
  auto more=[&](int end)->float{const auto& arms=c.arms[c.ids[e.first+(end?e.count-1:0)]];if(s.k!=(end?e.count-2:0)||arms.size()<2)return 0.f;for(const auto& arm:arms)if(!c.edges[arm.edge].tunnel())return 0.f;return 4.f/std::max(1.f,len);};
  const float m0=more(0),m1=more(1);auto A=[&](float w){P3 q=L(w,5.1f);q.x-=(b.x-a.x)*m0;q.y-=(b.y-a.y)*m0-(m0>0?.03f:0.f);q.z-=(b.z-a.z)*m0;return q;};auto B=[&](float w){P3 q=R(w,5.1f);q.x+=(b.x-a.x)*m1;q.y+=(b.y-a.y)*m1+(m1>0?.03f:0.f);q.z+=(b.z-a.z)*m1;return q;};
  p.quad(A(roof),B(roof),B(-roof),A(-roof),0x7d7c78);
  // They need not lie at one height; the step between them is closed.
  if(!lod&&earth>my+7.6f)for(int side:{-1,1})if(c.opens(s.edge,mx+.5f*(ax+bx)*side*full,my,mz+.5f*(az+bz)*side*full,4.f))p.quad(L(side*roof,5.1f),R(side*roof,5.1f),R(side*roof,7.4f),L(side*roof,7.4f),0x7d7c78);
  // The portal: a concrete face where the hill begins.
  for(int end:{0,1}){
   const P3& q=end?b:a;const float rx=end?bx:ax,rz=end?bz:az;const int next=end?s.k+2:s.k-1;
   // Where two pieces of one tunnel meet far below the street is no portal.
   const bool last=next<0||next>=e.count;const auto& arms=c.arms[c.ids[e.first+(end?s.k+1:s.k)]];
   bool out=arms.size()<2;for(const auto& arm:arms)out|=last&&!c.edges[arm.edge].tunnel();
   const bool mouth=last?out&&c.terrain(q.x,q.z)<q.y+9.f:c.terrain(c.at(e,next).x,c.at(e,next).z)<c.at(e,next).y+5.f;
   if(!mouth||lod)continue;
   const float top=std::max(6.6f,c.terrain(q.x,q.z)-q.y+1.f);
   const float wl=c.blocks(q.x-rx*(full+1.6f),q.y+5.1f,q.z-rz*(full+1.6f),top-5.1f,1.4f)?full:full+3,wr=c.blocks(q.x+rx*(full+1.6f),q.y+5.1f,q.z+rz*(full+1.6f),top-5.1f,1.4f)?full:full+3;if(c.blocks(q.x,q.y+7.5f,q.z,std::max(.5f,top-7.f),0))continue;
   p.bar({q.x-rx*wl,q.y,q.z-rz*wl},{q.x+rx*wr,q.y,q.z+rz*wr},.4f,5.1f,top,0x9a9790,0,true);
   for(int side:{-1,1})if(!c.blocks(q.x+rx*side*(full+3),q.y,q.z+rz*side*(full+3),4.f,.6f)&&!c.opens(s.edge,q.x+rx*side*(full+1),q.y,q.z+rz*side*(full+1),.4f))p.bar({q.x+rx*side*full,q.y,q.z+rz*side*full},{q.x+rx*side*(full+3),q.y,q.z+rz*side*(full+3)},.4f,-1.f,5.1f,0x9a9790,0,true);
   p.bar({q.x-rx*full,q.y,q.z-rz*full},{q.x+rx*full,q.y,q.z+rz*full},.46f,5.1f,5.3f,0xffb24c,3);
  }
 }
}
// A square of ground, cut along the shore where wet passes one
// half: land on one side, water on the other, never both at one place. n.y of the
// land and n.x of the water say how near the waterline is, for bank and foam.
inline void shoreline(Painter& p,const V (&q)[4],const float (&wet)[4],const float (&near_)[4],bool made){
 // The water stays level up to its edge, at the height of the wet end of each side, so
 // that neighbours agree. Where the land comes down steeply it ends in a low wall; in a made city,
 // with its deep river beds, it goes down all the way.
 for(int t=0;t<2;t++){const int at[3]={0,t+1,t+2};
  for(int side=0;side<2;side++){
   V poly[4],cut[2];float level[2];int n=0,cuts=0;
   for(int i=0;i<3;i++){
    const int A=at[i],B=at[(i+1)%3];const V &a=q[A],&b=q[B];const float f=wet[A]-.5f,g=wet[B]-.5f;
    if((f>0)==(side==1)){V m=a;if(side){m.nx=near_[A];m.ny=1;m.nz=0;}else m.ny=near_[A];poly[n++]=m;}
    if((f>0)!=(g>0)){const float k=f/(f-g);V m=a;m.x+=k*(b.x-a.x);m.y+=k*(b.y-a.y);m.z+=k*(b.z-a.z);m.nx+=k*(b.nx-a.nx);m.nz+=k*(b.nz-a.nz);m.ny=1;
     const float low=f>0?a.y:b.y;if(side){m.nx=1;m.nz=0;m.y=low;}else if(made||m.y<low+.35f)m.y=low;
     level[cuts]=low;cut[cuts++]=m;poly[n++]=m;}
   }
   if(side)for(int i=0;i<n;i++){poly[i].rgb=0x3f6b62;poly[i].kind=12;}
   for(int i=1;i+1<n;i++)for(int k:{0,i,i+1})p.out.push_back(poly[k]);
   if(!side&&cuts==2&&(cut[0].y!=level[0]||cut[1].y!=level[1])){
    V a=cut[0],b=cut[1],d=b,e=a;d.y=level[1];e.y=level[0];
    // Seen from the water, whichever way round the land was cut.
    for(const V& v:{a,e,d,a,d,b})p.out.push_back(v);
   }
  }
 }
}
inline void earth(Painter& p,const City& c,int ix,int iz,int lod){
 const int step=lod?5:1,n=int(Stream::width/c.cell);
 const int i0=int(std::lround((ix*Stream::width-c.x0)/c.cell)),j0=int(std::lround((iz*Stream::width-c.z0)/c.cell));
 auto h=[&](int i,int j){
  if(!lod)return c.sample(i,j);
  // Seen from afar the ground stays below every road.
  float y=1e9f;for(int a=-step/2;a<=step/2;a+=lod)for(int b=-step/2;b<=step/2;b+=lod)y=std::min(y,c.sample(i+a,j+b));return y;
 };
 // How much water lies around each corner, 0 to 1, so that the
 // shore runs smoothly between the squares of the map. A corner that counts as
 // water stays water, so wheels and eyes agree to within half a square.
 static thread_local std::vector<std::array<float,2>> wets;const int row=n/step+1;bool shores=false;
 {
  auto is=[&](int i,int j){return c.open?c.cover[size_t(std::clamp(j,0,c.nz-1))*c.nx+std::clamp(i,0,c.nx-1)]==2:c.sample(i,j)<0;};
  for(int j=-2;j<=n+2&&!shores;j++)for(int i=-2;i<=n+2&&!shores;i++)shores=is(i0+i,j0+j);
  if(shores){wets.assign(size_t(row)*row,{0,0});constexpr float w[5]={.0625f,.25f,.375f,.25f,.0625f};
   for(int b=0;b<row;b++)for(int a=0;a<row;a++){
    float sum=0;const int u=i0+a*step,v=j0+b*step;for(int k=-2;k<=2;k++)for(int l=-2;l<=2;l++)if(is(u+l,v+k))sum+=lod?.04f:w[k+2]*w[l+2];
    const bool own=is(u,v);wets[size_t(b)*row+a]={lod?sum:own?std::max(.56f,sum):std::min(.44f,sum),sat(2*(own?1-sum:sum))};
   }}
 }
 for(int j=0;j<n;j+=step)for(int i=0;i<n;i+=step){
  const int u=i0+i,v=j0+j;const float x=c.x0+u*c.cell,z=c.z0+v*c.cell,w=step*c.cell;
  const P3 a{x,h(u,v),z},b{x+w,h(u+step,v),z},d{x,h(u,v+step),z+w},e{x+w,h(u+step,v+step),z+w};
  const uint8_t cover=c.covered(x+w*.5f,z+w*.5f);
  // Out in the world water lies on the ground, at whatever height that is.
  bool cut=false;float wet[4]={},near_[4]={};
  if(shores){const size_t k=size_t(j/step)*row+i/step;const auto *A=&wets[k],*D=A+row;int all=0;const std::array<float,2> at[4]={A[0],D[0],D[1],A[1]};for(int q=0;q<4;q++){wet[q]=at[q][0];near_[q]=at[q][1];all+=wet[q]>.5f;}
   cut=all>0&&all<4;
   if(all==4){const P3 q[4]={a,d,e,b};for(int o:{0,1,2,0,2,3})p.out.push_back({q[o].x-p.ox,c.open?q[o].y:0.f,q[o].z-p.oz,0x3f6b62,near_[o],1,0,12});continue;}}
  if(cover==2&&std::max({a.y,b.y,d.y,e.y})<-.5f){p.quad({a.x,0,a.z},{d.x,0,d.z},{e.x,0,e.z},{b.x,0,b.z},0x3f6b62,12);continue;}
  // Whatever is neither street nor yard is overgrown in this climate.
  // Fields and sand, as the land far off is drawn: one kind to a square, since a
  // shade between two kinds would be a third one. Not under snow.
  const float country=c.land==City::Winter?0.f:cover==3?6.005f:cover==4?1.02f:0.f;
  auto lay=[&](const P3& q){
   const float r=roadside(c,q.x,q.z,q.y),h=houseAt(c,q.x,q.z);const uint8_t cov=c.covered(q.x,q.z);const bool park=cov==1||cov==6;
   // The centre is paved from wall to wall; green clings to what is steep.
   float gx=0,gz=0;c.terrain(q.x,q.z,&gx,&gz);const float steep=sat((std::hypot(gx,gz)-.10f)/.22f),far=sat((std::hypot(q.x-c.heartX,q.z-c.heartZ)-c.paved)/1000.f);
   const float g=sat((std::min(r-(park?1.5f:cov==3?3.f:5.5f),(h-(park?1.f:3.f))*1.6f))/4.f)*(park?1.f:std::max(steep,cov==5?.22f+.36f*rough(int(std::floor(q.x/34)),int(std::floor(q.z/34))):c.land?far:.75f*far));
   p.out.push_back({q.x-p.ox,q.y,q.z-p.oz,0x525355,g,!c.open&&c.land==City::Winter&&q.y<2.5f?1.f:0.f,country?country:c.ground_(q.y),36});
  };
  // Where a tunnel comes to the surface the ground is cut along its very walls:
  // out goes only what lies between them, above the asphalt and below the
  // ceiling. Whole squares would leave gaps through which one sees the void.
  static thread_local std::vector<Seg> bores;bores.clear();
  if(lod==0)for(int o=0;o<4;o++)for(const auto& s:c.segs[c.bucket(o&1?x+w:x,o&2?z+w:z)]){
   const auto& r=c.edges[s.edge];if(!r.tunnel())continue;const P3& q=c.at(r,s.k);const P3& t=c.at(r,s.k+1);const float reach=r.width*.5f+City::verge(r)+.2f;
   if(std::max(q.x,t.x)+reach<x||std::min(q.x,t.x)-reach>x+w||std::max(q.z,t.z)+reach<z||std::min(q.z,t.z)-reach>z+w)continue;
   if(std::max(q.y,t.y)+5.2f<std::min({a.y,b.y,d.y,e.y})||std::min(q.y,t.y)-.3f>std::max({a.y,b.y,d.y,e.y}))continue;
   bool had=false;for(const auto& k:bores)had|=k.edge==s.edge&&k.k==s.k;if(!had)bores.push_back(s);
  }
  if(bores.empty()&&(cut||near_[0]+near_[1]+near_[2]+near_[3]>0)){
   const size_t k=p.out.size();for(const P3& q:{a,d,e,b})lay(q);V q[4];for(int o=0;o<4;o++)q[o]=p.out[k+o];p.out.resize(k);
   if(!c.open)for(int o=0;o<4;o++)q[o].y=wet[o]>.5f?0.f:std::max(q[o].y,.05f);
   for(int o=0;o<4;o++)near_[o]=std::max(near_[o],q[o].ny);
   if(cut)shoreline(p,q,wet,near_,!c.open);else for(int o:{0,1,2,0,2,3}){V m=q[o];m.ny=near_[o];p.out.push_back(m);}
  }else if(bores.empty())for(const P3& q:{a,d,e,a,e,b})lay(q);
  else{
   using Shape=std::vector<P3>;std::vector<Shape> left{{a,d,e},{a,e,b}},rest;
   for(const auto& s:bores){
    const auto& r=c.edges[s.edge];const P3 q=c.at(r,s.k),t=c.at(r,s.k+1);const float full=r.width*.5f+City::verge(r)+.1f;float ax,az,bx,bz;c.across(r,s.k,ax,az);c.across(r,s.k+1,bx,bz);
    const float vx=t.x-q.x,vz=t.z-q.z,l2=std::max(1e-4f,vx*vx+vz*vz);
    const float X[4]={q.x-ax*full,t.x-bx*full,t.x+bx*full,q.x+ax*full},Z[4]={q.z-az*full,t.z-bz*full,t.z+bz*full,q.z+az*full},mx=.5f*(q.x+t.x),mz=.5f*(q.z+t.z);
    // How far a point is inside each of the six faces of the bore.
    auto in=[&](int face,const P3& p){
     if(face<4){const int n=(face+1)%4;const float ex=X[n]-X[face],ez=Z[n]-Z[face],sign=(mx-X[face])*ez-(mz-Z[face])*ex<0?-1.f:1.f;return sign*((p.x-X[face])*ez-(p.z-Z[face])*ex)/std::max(.01f,std::hypot(ex,ez));}
     const float level=q.y+((p.x-q.x)*vx+(p.z-q.z)*vz)/l2*(t.y-q.y);return face==4?p.y-level+.05f:level+5.15f-p.y;
    };
    rest.clear();
    for(auto& whole:left){
     Shape now=whole;std::vector<Shape> kept;
     for(int face=0;face<6&&now.size()>2;face++){
      Shape inner,outer;
      for(size_t i=0;i<now.size();i++){
       const P3& u=now[i];const P3& v=now[(i+1)%now.size()];const float f=in(face,u),g=in(face,v);
       if(f>=0)inner.push_back(u);if(f<=0)outer.push_back(u);
       if(f*g<0){const float k=f/(f-g);const P3 m{u.x+k*(v.x-u.x),u.y+k*(v.y-u.y),u.z+k*(v.z-u.z)};inner.push_back(m);outer.push_back(m);}
      }
      if(outer.size()>2)kept.push_back(std::move(outer));now=std::move(inner);
     }
     if(now.size()>2)for(auto& k:kept)rest.push_back(std::move(k));else rest.push_back(std::move(whole));
    }
    left.swap(rest);
   }
   for(const auto& shape:left)for(size_t i=1;i+1<shape.size();i++){
    const P3 &p0=shape[0],&p1=shape[i],&p2=shape[i+1];if(std::abs((p1.x-p0.x)*(p2.z-p0.z)-(p1.z-p0.z)*(p2.x-p0.x))<.02f)continue;
    lay(p0);lay(p1);lay(p2);
   }
  }
  if(!c.open&&!bores.empty()&&(cover==2||a.y<1||e.y<1))p.quad({a.x,0,a.z},{d.x,0,d.z},{e.x,0,e.z},{b.x,0,b.z},0x3f6b62,12);
 }
}
// Made once, by whoever needs it first.
struct Shares {std::mutex lock;std::unique_ptr<Share> share;uint32_t of=0;};
inline Shares& shares(){static Shares s;return s;}
inline const Share& sharedOut(const City& c){
 auto& s=shares();std::lock_guard<std::mutex> hold(s.lock);
 if(!s.share||s.of!=c.version){s.share=std::make_unique<Share>(c);s.of=c.version;}return *s.share;
}
// One made beforehand, for a city that is about to take over.
inline void adopt(std::unique_ptr<Share> made,uint32_t version){auto& s=shares();std::lock_guard<std::mutex> hold(s.lock);s.share=std::move(made);s.of=version;}
// Tiles made before anybody asked, for the place where a visit is likely to
// begin. Each is handed out once.
struct Foreseen {std::mutex lock;std::map<std::array<int,3>,std::vector<V>> tiles;};
inline Foreseen& foreseen(){static Foreseen f;return f;}
inline void warm(const City& c){if(c.ready)sharedOut(c);}
inline void mesh(const Stream::TileRef& ref,std::vector<V>& out){
 {auto& f=foreseen();std::lock_guard<std::mutex> one(f.lock);auto hit=f.tiles.find({ref.x,ref.z,ref.lod});if(hit!=f.tiles.end()){out=std::move(hit->second);f.tiles.erase(hit);return;}}
 out.clear();const auto& c=city();Painter p{out,ref.x*Stream::width,ref.z*Stream::width};
 const size_t room=size_t(Stream::tileVerts(ref.lod)),shared=std::min(room,size_t(Stream::tracedVerts)); // Only the first part can be traced.
 const float x=p.ox+125,z=p.oz+125;
 if(!c.ready||x<c.x0||z<c.z0||x>c.X1()||z>c.Z1()){
  // Past the edge of the map its last metres go on and turn into hills.
  // The nearest have the very triangles the wheels stand on, see City::terrain.
  const int n=ref.lod==0?25:ref.lod==1?10:5;const float w=250.f/n;float low=1e9f;
  auto at=[&](int i,int j){const float X=p.ox+i*w,Z=p.oz+j*w;return P3{X,c.ready?c.terrain(X,Z):-1.f,Z};};
  for(int j=0;j<n;j++)for(int i=0;i<n;i++){
   const P3 q[4]={at(i,j),at(i,j+1),at(i+1,j+1),at(i+1,j)};for(const P3& k:q)low=std::min(low,k.y);
   if(std::max({q[0].y,q[1].y,q[2].y,q[3].y})<0)continue;
   for(int k:{0,1,2,0,2,3})p.out.push_back({q[k].x-p.ox,q[k].y,q[k].z-p.oz,0x5c5e60,1.f,0,c.ground_(q[k].y),36});
  }
  if(c.ready&&ref.lod<2&&c.land!=City::Desert&&c.land!=City::Steppe){
   const size_t most=std::min(room,shared)-6;std::vector<V> one;
   for(int j=0;j<28;j+=ref.lod+1)for(int i=0;i<28;i+=ref.lod+1){
    const uint32_t seed=uint32_t((ref.x*28+i)*73856093)^uint32_t((ref.z*28+j)*19349663),h=seed*2654435761u>>5;
    const float x=p.ox+(i+.2f+.6f*float(h&255)/255.f)*250.f/28,z=p.oz+(j+.2f+.6f*float(h>>8&255)/255.f)*250.f/28;
    // Groves with open grass between them, wide enough to drive through.
    if(rough(int(std::floor(x/70)),int(std::floor(z/70)))<.45f||(h>>16&7)>1)continue;
    const float y=c.terrain(x,z);if(y<3.f)continue;
    one.clear();Painter q{one,p.ox,p.oz};tree(q,{x,y,z},10.f+5.f*float(h>>18&15)/15.f,h,ref.lod?0:1); // High enough for the camera to pass below the leaves.
    if(out.size()+one.size()>most)break;out.insert(out.end(),one.begin(),one.end());
   }
  }
  if(low<1.f)p.quad({p.ox,0,p.oz},{p.ox,0,p.oz+250},{p.ox+250,0,p.oz+250},{p.ox+250,0,p.oz},0x3f6b62,12);
  auto family=[](uint32_t k){k&=0xffu;return k==36||k==40?0:k==35?1:k==31||k==2||k==10||k==11?4:k==4||k==5||k==7?3:k==12?5:2;}; // As in Visibility::material.
  std::vector<V> kept;kept.reserve(out.size());for(int f=0;f<6;f++)for(size_t i=0;i+2<out.size();i+=3)if(family(out[i].kind)==f)kept.insert(kept.end(),out.begin()+i,out.begin()+i+3);
  out.swap(kept);return;
 }
 const Share& share=sharedOut(c);
 earth(p,c,ref.x,ref.z,ref.lod);
 std::vector<V> kept=std::move(out),part;out.clear();
 size_t limit=shared;auto add=[&](auto&& draw){part.clear();Painter q{part,p.ox,p.oz};draw(q);if(kept.size()+part.size()>limit)return false;kept.insert(kept.end(),part.begin(),part.end());return true;};
// Order matters: when a tile runs full, trees are what is left out.
 const auto r=share.segs.find(Share::key(ref.x,ref.z));
 if(r!=share.segs.end())for(const auto& s:r->second){
  if(ref.lod==2&&c.edges[s.edge].kind>4&&!c.edges[s.edge].bridge())continue;
  if(!add([&](Painter& q){road(q,c,s,ref.lod);}))break;
 }
 add([&](Painter& q){railway(q,c,ref.x,ref.z,ref.lod);});
 const auto h=share.houses.find(Share::key(ref.x,ref.z));
 if(h!=share.houses.end()){
  auto order=h->second;
  std::sort(order.begin(),order.end(),[&](int a,int b){auto w=[&](int i){const auto& q=c.buildings[i];return q.top-q.front+(q.style()?900.f:0.f);};return w(a)>w(b);});
  for(int i:order)add([&](Painter& q){house(q,c,c.buildings[i],ref.lod);});
 }
std::vector<Tree> trees;
 if(ref.lod==0&&r!=share.segs.end()){
  for(const auto& s:r->second)add([&](Painter& q){furnish(q,c,s,nullptr);});
  for(const auto& s:r->second)furnish(p,c,s,&trees);
 }
 // Everything so far, sorted by the pipeline that draws it. A street mixes
 // asphalt, kerbs, lamps and water; drawn as they come, every few triangles
 // would switch the state of the GPU, which costs far more than they do.
 {
  auto family=[](uint32_t k){k&=0xffu;return k==36||k==40?0:k==35?1:k==31||k==2||k==10||k==11?4:k==4||k==5||k==7?3:k==12?5:2;}; // As in Visibility::material.
  out.clear();out.reserve(kept.size());
  for(int f=0;f<6;f++)for(size_t i=0;i+2<kept.size();i+=3)if(family(kept[i].kind)==f)out.insert(out.end(),kept.begin()+i,kept.begin()+i+3);
  kept.swap(out);out.clear();
 }
 std::vector<Tree> woods_;woods(c,ref,ref.lod?woods_:trees);
 for(const auto& t:woods_)if(!add([&](Painter& q){tree(q,t.at,t.size,t.seed,0);}))break;
 // Rays, and everything up to the first near tree, see the middle level. What
 // comes after it is only ever drawn, never traced.
 // Fine leaves go to the trees one drives past. Deep in the woods, where no
 // street comes near, the light version does at any distance.
 std::stable_sort(trees.begin(),trees.end(),[](const Tree& a,const Tree& b){return a.road<b.road;});
 size_t n=0;while(n<trees.size()&&trees[n].road<Deep)n++;
 {
  // A tree one passes closely must have its near leaves. Where a tile cannot
  // hold them for all, it holds fewer trees: first deep in the woods, then
  // between the row at the street and the woods.
  const size_t left=room-std::min(room,kept.size()),each=600+LightCost,rich=std::min<size_t>(n,44)*800;
  size_t deep=trees.size()-n;const size_t spare=left>n*each+rich?(left-n*each-rich)/141:0;
  const size_t few=std::min(deep,std::max<size_t>(spare,160));
  auto thin=[&](size_t from,size_t to,size_t keep){ // Evenly, not from one end.
   size_t w=from;const size_t all=to-from;for(size_t i=0;i<all;i++)if((i+1)*keep/std::max<size_t>(1,all)>i*keep/std::max<size_t>(1,all))trees[w++]=trees[from+i];
   trees.erase(trees.begin()+w,trees.begin()+to);return w-from;};
  if(few<deep)deep=thin(n,trees.size(),few);
  const size_t most=(left-std::min(left,deep*141+rich))/each;
  if(n>most){size_t row=0;while(row<n&&trees[row].road<3.f)row++;
   if(row<most)n=row+thin(row,n,most-row);else{thin(row,n,0);n=thin(0,row,most);}}
 }
 size_t cost=0;for(const auto& t:trees)cost+=t.road<Deep?600:141;while(n&&kept.size()+cost>shared){n--;cost-=459;} // A full tile gets fewer levels.
 for(size_t i=0;i<trees.size();i++){const auto& t=trees[i];if(!add([&](Painter& q){if(i<n)levelled(q,t.at,t.size,t.seed,1,Level::Mid);else if(i&1)levelled(q,t.at,t.size,t.seed,0,Level::Thin,true);else tree(q,t.at,t.size,t.seed,0,true);}))break;}
 limit=room;
 for(size_t i=0;i<n;i++)if(!add([&](Painter& q){const auto& t=trees[i];levelled(q,t.at,t.size,t.seed,0,Level::Far);}))break;
 // Every tree gets a near level. Those next to the road have all their leaves,
 // as many of them as still leave enough for a lighter crown on the others.
 size_t full=0;{
  const size_t left=room-std::min(room,kept.size());size_t used=0;
  while(full<n){const size_t more=fineCost(trees[full].size);if(used+more+(n-full-1)*size_t(LightCost)>left)break;used+=more;full++;}
 }
 for(size_t i=0;i<n;i++)if(!add([&](Painter& q){const auto& t=trees[i];levelled(q,t.at,t.size,t.seed,i<full?t.fine:2,Level::Near);}))break;
 out=std::move(kept);
}
inline void foresee(const Stream::TileRef& ref){std::vector<V> v;mesh(ref,v);auto& f=foreseen();std::lock_guard<std::mutex> one(f.lock);f.tiles[{ref.x,ref.z,ref.lod}]=std::move(v);}
}}
