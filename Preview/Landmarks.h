#pragma once
// Towers a city is known by. Real::house and the skyline both draw them, so
// they are the same from afar. Included by RealMesh.h after its Painter.
namespace ND {
namespace Real {
// From the eighth on the kind is kept beside the three bits of the style: see Building
// in RealCity.h, whose NewestMark must follow.
enum Mark {MarkSteel=1,MarkNeedle,MarkTiers,MarkHilltop,MarkPearl,MarkTwist,MarkBlade,
 MarkWaist,MarkGap,MarkVase,MarkSpire,MarkBrick,MarkEaves,MarkGate,MarkCrane,MarkKeep,MarkAltar,MarkSlab,MarkShell,MarkShaft};
static_assert(MarkShaft==Building::NewestMark,"kinds the city file may name");
struct Sculptor {
 Painter& p;float x,z,y0,H,w,turn;int lod;
 float tone=1; // How bright what stands in floodlight is: 39 glows a little by day too, and white burns out.
 P3 at(float r,float a,float t)const{return {x+std::sin(a+turn)*r,y0+H*t,z+std::cos(a+turn)*r};}
 // A square rod between two points.
 void rod(const P3& a,const P3& b,float half,uint32_t rgb,uint32_t kind=0){
  if(kind==39&&tone<1)rgb=shade(rgb,tone);
  const float dx=b.x-a.x,dy=b.y-a.y,dz=b.z-a.z,l=std::max(1e-3f,std::sqrt(dx*dx+dy*dy+dz*dz)),h=std::hypot(dx,dz);
  float ux=1,uz=0;if(h>1e-3f){ux=dz/h;uz=-dx/h;}
  const float vx=(dy*uz)/l,vy=(dz*ux-dx*uz)/l,vz=(-dy*ux)/l;
  auto q=[&](const P3& c,float u,float v){return P3{c.x+(ux*u+vx*v)*half,c.y+vy*v*half,c.z+(uz*u+vz*v)*half};};
  constexpr float s[5][2]={{-1,-1},{1,-1},{1,1},{-1,1},{-1,-1}};
  for(int i=0;i<4;i++){
   P3 k[4]={q(a,s[i][0],s[i][1]),q(a,s[i+1][0],s[i+1][1]),q(b,s[i+1][0],s[i+1][1]),q(b,s[i][0],s[i][1])};
   // Outwards, whichever way the rod runs.
   const float mx=(k[0].x+k[1].x)*.5f-a.x,my=(k[0].y+k[1].y)*.5f-a.y,mz=(k[0].z+k[1].z)*.5f-a.z,m=1.f/std::max(1e-5f,std::sqrt(mx*mx+my*my+mz*mz));
   const float ex=k[1].x-k[0].x,ey=k[1].y-k[0].y,ez=k[1].z-k[0].z;const bool flip=((ey*dz-ez*dy)*mx+(ez*dx-ex*dz)*my+(ex*dy-ey*dx)*mz)<0;
   if(flip)std::swap(k[1],k[3]);
   p.tri(k[0],k[1],k[2],rgb,kind,mx*m,my*m,mz*m);p.tri(k[0],k[2],k[3],rgb,kind,mx*m,my*m,mz*m);
  }
 }
 // A ring of walls from one radius to another; n sides.
 void drum(int n,float r0,float r1,float t0,float t1,uint32_t rgb,uint32_t kind=0,float off=0){
  if(kind==39&&tone<1)rgb=shade(rgb,tone);
  for(int i=0;i<n;i++){
   const float a=6.2831853f*i/n+off,b=6.2831853f*(i+1)/n+off,m=(a+b)*.5f+turn;const P3 q0=at(r0,a,t0),q1=at(r0,b,t0),q2=at(r1,b,t1),q3=at(r1,a,t1);
   const float ny=kind==35?(y0+64.f)/1024.f:0.f; // As the facades have it.
   p.tri(q0,q1,q2,rgb,kind,std::sin(m),ny,std::cos(m));p.tri(q0,q2,q3,rgb,kind,std::sin(m),ny,std::cos(m));
  }
 }
 void lid(int n,float r,float t,uint32_t rgb,float off=0,bool under=false){
  const P3 c=at(0,0,t);for(int i=0;i<n;i++){const P3 a=at(r,6.2831853f*i/n+off,t),b=at(r,6.2831853f*(i+1)/n+off,t);if(under)p.tri(c,b,a,rgb,0,0,-1,0);else p.tri(c,a,b,rgb,0,0,1,0);}
 }
 void deck(int n,float r0,float r1,float t0,float t1,uint32_t rgb,uint32_t light,float off=0){
  const float m=t0+(t1-t0)*.45f,k=t0+(t1-t0)*.72f,rm=r0+(r1-r0)*.45f,rk=r0+(r1-r0)*.72f;
  lid(n,r0,t0,shade(rgb,.6f),off,true);drum(n,r0,rm,t0,m,rgb,0,off);drum(n,rm,rk,m,k,light,3,off);drum(n,rk,r1,k,t1,rgb,0,off);lid(n,r1,t1,shade(rgb,.8f),off);
 }
 void ball(int n,float r,float t,uint32_t rgb,uint32_t kind=39){ // t: the height of its middle.
  const int m=n/2;const float cy=y0+H*t;
  for(int j=0;j<m;j++)for(int i=0;i<n;i++){
   auto q=[&](int a,int b){const float u=6.2831853f*a/n,v=3.1415927f*b/m-1.5707963f;return P3{x+std::cos(v)*std::sin(u)*r,cy+std::sin(v)*r,z+std::cos(v)*std::cos(u)*r};};
   const P3 a=q(i,j),b=q(i+1,j),c=q(i+1,j+1),d=q(i,j+1);const float ex=.25f*(a.x+b.x+c.x+d.x)-x,ey=.25f*(a.y+b.y+c.y+d.y)-cy,ez=.25f*(a.z+b.z+c.z+d.z)-z,l=1.f/std::max(1e-3f,std::sqrt(ex*ex+ey*ey+ez*ez));
   const uint32_t tone=(i+j)&1?shade(rgb,1.12f):shade(rgb,.90f);
   if(j)p.tri(a,b,c,tone,kind,ex*l,ey*l,ez*l);if(j+1<m||!j)p.tri(a,c,d,tone,kind,ex*l,ey*l,ez*l);
  }
 }
 // Legs, rings and crossed braces between two heights.
 template<class R,class C> void frame(int legs,int levels,float t0,float t1,float thick,float off,R&& radius,C&& colour){
  for(int j=0;j<levels;j++){
   const float a=t0+(t1-t0)*j/levels,b=t0+(t1-t0)*(j+1)/levels,ra=radius(a),rb=radius(b),k=thick*(.35f+.65f*(1-a));const uint32_t rgb=colour(j);
   for(int i=0;i<legs;i++){
    const float u=6.2831853f*i/legs+off,v=6.2831853f*(i+1)/legs+off;const P3 p0=at(ra,u,a),p1=at(rb,u,b),q0=at(ra,v,a),q1=at(rb,v,b);
    rod(p0,p1,k,rgb,39);rod(p1,q1,k*.55f,rgb,39);
    if(lod<2){rod(p0,q1,k*.45f,rgb,39);rod(q0,p1,k*.45f,rgb,39);}else rod(j&1?p0:q0,j&1?q1:p1,k*.5f,rgb,39);
   }
  }
 }
 // u across, v along the way it faces.
 P3 put(float u,float v,float t)const{const float s=std::sin(turn),k=std::cos(turn);return {x+u*k+v*s,y0+H*t,z-u*s+v*k};}
 // Corners in the order of drum(); the light follows the slope.
 void face(const P3& a,const P3& b,const P3& c,const P3& d,uint32_t rgb,uint32_t kind=0){
  if(kind==39&&tone<1)rgb=shade(rgb,tone);
  const float ux=c.x-a.x,uy=c.y-a.y,uz=c.z-a.z,vx=d.x-b.x,vy=d.y-b.y,vz=d.z-b.z;float nx=uy*vz-uz*vy,ny=uz*vx-ux*vz,nz=ux*vy-uy*vx;
  const float l=1.f/std::max(1e-5f,std::sqrt(nx*nx+ny*ny+nz*nz));nx*=l;ny*=l;nz*=l;
  if(kind==35){const float h=1.f/std::max(1e-5f,std::hypot(nx,nz));nx*=h;nz*=h;ny=(y0+64.f)/1024.f;} // As the facades have it.
  p.tri(a,b,c,rgb,kind,nx,ny,nz);p.tri(a,c,d,rgb,kind,nx,ny,nz);
 }
 // A box around u,v that may narrow: half sizes below and above.
 void block(float u,float v,float a,float b,float a1,float b1,float t0,float t1,uint32_t rgb,uint32_t kind=0,uint32_t roof=0x6b7a84){
  constexpr float s[5][2]={{-1,1},{1,1},{1,-1},{-1,-1},{-1,1}};
  for(int i=0;i<4;i++)face(put(u+s[i][0]*a,v+s[i][1]*b,t0),put(u+s[i+1][0]*a,v+s[i+1][1]*b,t0),put(u+s[i+1][0]*a1,v+s[i+1][1]*b1,t1),put(u+s[i][0]*a1,v+s[i][1]*b1,t1),rgb,kind);
  face(put(u-a1,v+b1,t1),put(u+a1,v+b1,t1),put(u+a1,v-b1,t1),put(u-a1,v-b1,t1),roof);
 }
 // Walls of n sides, by half their width and not by their corners.
 void walls(int n,float a0,float a1,float t0,float t1,uint32_t rgb,uint32_t kind=39){const float o=3.1415927f/n,k=1.f/std::cos(o);drum(n,a0*k,a1*k,t0,t1,rgb,kind,o);}
 void top(int n,float a,float t,uint32_t rgb){const float o=3.1415927f/n;lid(n,a/std::cos(o),t,rgb,o);}
 // A tiled roof from its eaves, half width e, up to a; hollow, its corners swept up.
 void eave(int n,float e,float a,float t0,float t1,float lift,uint32_t rgb){
  const float o=3.1415927f/n,k=1.f/std::cos(o),m=a+(e-a)*.45f,tm=t0+(t1-t0)*.36f;
  for(int i=0;i<n;i++){
   const float u=2*o*i+o,v=u+2*o,w_=u+o;const P3 a0=at(e*k*1.04f,u,t0+lift),b0=at(e*k*1.04f,v,t0+lift),c0=at(e,w_,t0),a1=at(m*k,u,tm+lift*.25f),b1=at(m*k,v,tm+lift*.25f),c1=at(m,w_,tm);
   face(a0,c0,c1,a1,rgb,39);face(c0,b0,b1,c1,rgb,39);face(a1,b1,at(a*k,v,t1),at(a*k,u,t1),rgb,39);
   const P3 in=at(0,0,t0);p.tri(in,c0,a0,shade(rgb,.5f),0,0,-1,0);p.tri(in,b0,c0,shade(rgb,.5f),0,0,-1,0);
  }
 }
 // One floor of a pagoda: wall, lamps under the eaves, roof.
 void floor(int n,float a,float e,float up,float t0,float t1,float t2,float lift,uint32_t wall,uint32_t roof){
  walls(n,a,a,t0,t1,wall);walls(n,a*1.015f,a*1.015f,t1-(t1-t0)*.22f,t1-(t1-t0)*.08f,0xffc070,3);eave(n,e,up,t1,t2,lift,roof);
 }
 // The same opening in every side, at half width a.
 void gates(int n,float a,float half,float t0,float t1,uint32_t rgb,uint32_t kind=0){
  const float was=turn;for(int i=0;i<n;i++){turn=was+6.2831853f*i/n;face(put(-half,a,t0),put(half,a,t0),put(half,a,t1),put(-half,a,t1),rgb,kind);}turn=was;
 }
 void finial(float r,float t,uint32_t rgb){ball(lod<2?8:6,r,t+r/H,rgb);rod(at(0,0,t),at(0,0,1),r*.28f,rgb,39);}
 // The same tools away from the middle: everything from here on is given by its own
 // u,v, half sizes a (across) and b (deep) in metres, and heights as shares of H.
 // Hands out a sculptor whose middle is there, turned by more radians, as high as this one.
 Sculptor beside(float u,float v,float more=0)const{const P3 c=put(u,v,0);return {p,c.x,c.z,y0,H,w,turn+more,lod,tone};}
 // A tiled roof over a rectangle: eaves a by b at t0, up to ra by rb at t1 (rb 0: a ridge),
 // hollow, its corners swept up by lift; with an underside.
 void hip(float u,float v,float a,float b,float ra,float rb,float t0,float t1,float lift,uint32_t rgb){
  constexpr float s[5][2]={{-1,1},{1,1},{1,-1},{-1,-1},{-1,1}};const float ma=ra+(a-ra)*.45f,mb=rb+(b-rb)*.45f,tm=t0+(t1-t0)*.36f;
  const P3 in=put(u,v,t0);
  for(int i=0;i<4;i++){
   const float*c=s[i],*d=s[i+1];const float cx=.5f*(c[0]+d[0]),cz=.5f*(c[1]+d[1]);
   const P3 a0=put(u+c[0]*a*1.02f,v+c[1]*b*1.02f,t0+lift),b0=put(u+d[0]*a*1.02f,v+d[1]*b*1.02f,t0+lift),c0=put(u+cx*a,v+cz*b,t0);
   const P3 a1=put(u+c[0]*ma,v+c[1]*mb,tm+lift*.25f),b1=put(u+d[0]*ma,v+d[1]*mb,tm+lift*.25f),c1=put(u+cx*ma,v+cz*mb,tm);
   face(a0,c0,c1,a1,rgb,39);face(c0,b0,b1,c1,rgb,39);face(a1,b1,put(u+d[0]*ra,v+d[1]*rb,t1),put(u+c[0]*ra,v+c[1]*rb,t1),rgb,39);
   p.tri(in,c0,a0,shade(rgb,.5f),0,0,-1,0);p.tri(in,b0,c0,shade(rgb,.5f),0,0,-1,0);
  }
  if(rb>0)face(put(u-ra,v+rb,t1),put(u+ra,v+rb,t1),put(u+ra,v-rb,t1),put(u-ra,v-rb,t1),rgb,39);
 }
 // A gabled roof, its ridge across (along u), with walls in the two ends.
 void gable(float u,float v,float a,float b,float t0,float t1,uint32_t rgb,uint32_t wall){
  const P3 l=put(u-a,v,t1),r=put(u+a,v,t1),fl=put(u-a,v+b,t0),fr=put(u+a,v+b,t0),bl=put(u-a,v-b,t0),br=put(u+a,v-b,t0);
  face(fl,fr,r,l,rgb,39);face(br,bl,l,r,rgb,39);const float s_=std::sin(turn),k=std::cos(turn);
  p.tri(fr,br,r,wall,39,k,0,-s_);p.tri(bl,fl,l,wall,39,-k,0,s_);
 }
 // A round or n-sided body away from the middle, closed above.
 void pillar(float u,float v,int n,float r0,float r1,float t0,float t1,uint32_t rgb,uint32_t kind=39){Sculptor k=beside(u,v);k.drum(n,r0,r1,t0,t1,rgb,kind);if(r1>.05f)k.lid(n,r1,t1,shade(rgb,.85f));}
 // Turned on a lathe: pairs of radius (metres) and height, n sides; the ends stay open.
 void lathe(float u,float v,int n,const float (*q)[2],int count,uint32_t rgb,uint32_t kind=39){Sculptor k=beside(u,v);for(int i=0;i+1<count;i++)k.drum(n,q[i][0],q[i+1][0],q[i][1],q[i+1][1],rgb,kind);}
 // Half a ball (or an egg: high in metres) standing on t.
 void dome(float u,float v,int n,float r,float t,float high,uint32_t rgb,uint32_t kind=39){Sculptor k=beside(u,v);const int m=std::max(3,n/3);
  for(int j=0;j<m;j++){const float a=1.5707963f*j/m,b=1.5707963f*(j+1)/m;k.drum(n,r*std::cos(a),j+1<m?r*std::cos(b):.02f,t+high/H*std::sin(a),t+high/H*std::sin(b),shade(rgb,1+.12f*std::sin(a)),kind);}}
};
}}
// The landmarks of the country-wide list, Source/NeonDrive/Sights.h.
#include "SightsChina.h"
#include "SightsAsia.h"
namespace ND {
namespace Real {
inline void monument(Painter& p,int mark,float x,float z,float turn,float w,float y0,float top,int lod){
 Sculptor s{p,x,z,y0,top-y0,w,turn,lod};const float q=.7853982f,diag=1.41421f;
 constexpr float low_=-1;const float low=-9.f/s.H;if(mark>MarkBlade)s.tone=.52f;else if(mark==MarkNeedle||mark==MarkHilltop)s.tone=.62f; // Feet go on into the ground, which falls away on a hill.
 if(mark==MarkSteel){
  // Orange and white, wide feet that sweep up into a slim mast.
  auto r=[&](float t){return w*diag*(.93f*std::pow(1.f-t,2.35f)+.07f*(1-t)+.012f);};
  auto c=[&](int j){return j<4||j%2?0xd8431fu:0xe9e6dfu;};
  s.frame(4,lod<2?13:7,0,.76f,w*.075f,q,r,c);
  s.frame(4,lod<2?5:3,.76f,.93f,w*.06f,q,r,[&](int j){return j%2?0xe9e6dfu:0xd8431fu;});
  s.deck(4,r(.44f)*1.05f,r(.44f)*1.35f,.435f,.475f,0xe4e2dc,0xffd9a0,q);
  s.deck(8,r(.75f)*1.2f,r(.75f)*1.9f,.745f,.77f,0xe4e2dc,0xffd9a0);
  s.rod(s.at(0,0,.93f),s.at(0,0,1),w*.02f,0xd8431f);
  // The lamps that wash the steel at night.
  for(int i=0;i<4;i++)for(float t:{.10f,.24f,.36f,.56f,.68f}){const P3 a=s.at(r(t)*.98f,q+i*1.5707963f,t);s.rod(a,{a.x,a.y+1.2f,a.z},.5f,0xffa04a,3);}
 }else if(mark==MarkNeedle){
  auto r=[&](float t){return w*(.30f+.95f*std::pow(std::max(0.f,1.f-t/.62f),1.5f));};
  s.drum(8,w*.17f,w*.15f,0,.74f,0xb9c8d8,39);
  s.frame(6,lod<2?16:8,0,.54f,w*.06f,0,r,[](int){return 0xe3e9edu;});
  s.frame(6,lod<2?4:2,.565f,.70f,w*.05f,0,[&](float){return w*.27f;},[](int){return 0xe3e9edu;});
  s.deck(12,w*.36f,w*.60f,.535f,.575f,0xd5dde2,0xbfe2ff);s.deck(12,w*.30f,w*.46f,.692f,.722f,0xd5dde2,0xbfe2ff);
  s.drum(8,w*.13f,w*.11f,.72f,.86f,0xdfe5e9,39);s.drum(8,w*.075f,w*.05f,.86f,1,0xdfe5e9,39);
  for(float t:{.80f,.86f,.93f})s.drum(8,w*.15f,w*.15f,t,t+.006f,0xcfeaff,3);
 }else if(mark==MarkTiers){
  constexpr uint32_t glass=0x86b8ce;auto block=[&](float r0,float r1,float t0,float t1){s.drum(4,r0*diag,r1*diag,t0,t1,glass,35,q);s.lid(4,r1*diag,t1,0x6d8580,q);};
  // A tapering foot, eight blocks that each widen upwards, a stepped crown.
  block(w*1.12f,w*.80f,0,.215f);s.lid(4,w*.98f*diag,.215f,0x6d8580,q,true);
  for(int i=0;i<8;i++){
   const float a=.215f+.0675f*i,b=a+.0675f;s.lid(4,w*.80f*diag,a,0x51635f,q,true);block(w*.76f,w*.96f,a,b);
   s.drum(4,w*.985f*diag,w*.985f*diag,b-.004f,b,0xffe0a0,3,q);
   if(lod<2)for(int k=0;k<4;k++){const float g=turn+k*1.5707963f,X=x+std::sin(g)*w*.93f,Z=z+std::cos(g)*w*.93f,y=y0+(top-y0)*(b-.018f);
    p.bar({X-std::cos(g)*w*.12f,y,Z+std::sin(g)*w*.12f},{X+std::cos(g)*w*.12f,y,Z-std::sin(g)*w*.12f},w*.05f,-w*.12f,w*.12f,0xc9b27a,0,true);}
  }
  block(w*.62f,w*.58f,.755f,.80f);block(w*.42f,w*.38f,.80f,.85f);block(w*.22f,w*.18f,.85f,.885f);
  s.drum(8,w*.09f,w*.035f,.885f,1,0xc8d2d6);s.drum(8,w*.10f,w*.10f,.93f,.936f,0xffe0a0,3);
 }else if(mark==MarkPearl){
  // Three columns between two great spheres, slanted legs, a mast with a pearl.
  constexpr uint32_t grey=0x98958f,rose=0x9a3a5a;const int n=lod<2?16:10;
  s.drum(16,w*2.3f,w*2.3f,0,.018f,grey);s.lid(16,w*2.3f,.018f,0x8f8d88);
  for(int i=0;i<3;i++){const float a=i*2.0943951f;s.rod(s.at(w*.40f,a,0),s.at(w*.40f,a,.56f),w*.19f,grey,39);s.rod(s.at(w*2.1f,a+1.0471976f,0),s.at(w*.7f,a+1.0471976f,.185f),w*.15f,grey,39);s.ball(8,w*.32f,.30f+.05f*i,rose);}
  s.ball(n,w*1.12f,.200f,rose);s.ball(n,w*1.0f,.575f,rose);s.drum(8,w*.34f,w*.26f,.60f,.72f,grey,39);s.ball(lod<2?12:8,w*.38f,.735f,rose);
  s.drum(16,w*1.14f,w*1.14f,.198f,.203f,0xffd9f0,3);s.drum(16,w*1.02f,w*1.02f,.573f,.578f,0xffd9f0,3);
  s.drum(6,w*.15f,w*.10f,.75f,.86f,grey,39);s.drum(6,w*.06f,w*.03f,.86f,1,0xe6e3dc,39);
 }else if(mark==MarkTwist){
  // A rounded triangle that turns a third of the way round as it climbs.
  constexpr uint32_t glass=0x8fb4c8;const int steps=lod<2?36:18;
  for(int i=0;i<steps;i++){const float a=float(i)/steps,b=float(i+1)/steps,ra=w*(1.12f-.52f*a),rb=w*(1.12f-.52f*b),turn_=2.1f*a;
   for(int k=0;k<9;k++){
    auto R=[&](int j){return j%3==0?1.f:.80f;};auto pt=[&](int j,float r,float t){return s.at(r*R(j%9),6.2831853f*j/9+turn_,t*.985f);};
    const P3 q0=pt(k,ra,a),q1=pt(k+1,ra,a),q2=pt(k+1,rb,b),q3=pt(k,rb,b);const float dx=q1.x-q0.x,dz=q1.z-q0.z,l=1.f/std::max(1e-3f,std::hypot(dx,dz)),ny=(y0+64.f)/1024.f;
    p.tri(q0,q1,q2,glass,35,dz*l,ny,-dx*l);p.tri(q0,q2,q3,glass,35,dz*l,ny,-dx*l);
    p.tri(s.at(0,0,b*.985f),q3,q2,0x6d7d86,0,0,1,0);}
   if(i%6==5)for(int k=0;k<9;k++){const float r=rb*1.01f;const float f=k%3==0?1.f:.8f,g=(k+1)%3==0?1.f:.8f;const P3 u=s.at(r*f,6.2831853f*k/9+turn_,b*.985f),v=s.at(r*g,6.2831853f*(k+1)/9+turn_,b*.985f);p.quad(u,{u.x,u.y+1.2f,u.z},{v.x,v.y+1.2f,v.z},v,0xfff0d0,3);}
  }
  s.drum(9,w*.52f,w*.46f,.985f,1,0xb9d2de,39,2.1f);
 }else if(mark==MarkBlade){
  // A square foot that narrows to an edge, with a great opening under the top.
  constexpr uint32_t glass=0x7fa6c4;const float ux=std::sin(turn),uz=std::cos(turn),ny=(y0+64.f)/1024.f;
  auto at=[&](float u,float v,float t){return P3{x+ux*u-uz*v,y0+(top-y0)*t,z+uz*u+ux*v};};
  auto slab=[&](float u0,float u1,float U0,float U1,float d0,float d1,float t0,float t1){ // Along u from u0 to u1 below, U0 to U1 above; half depth d.
   const P3 a[4]={at(u0,-d0,t0),at(u1,-d0,t0),at(u1,d0,t0),at(u0,d0,t0)},b[4]={at(U0,-d1,t1),at(U1,-d1,t1),at(U1,d1,t1),at(U0,d1,t1)};const float mx=.25f*(a[0].x+a[1].x+a[2].x+a[3].x),mz=.25f*(a[0].z+a[1].z+a[2].z+a[3].z);
   for(int i=0;i<4;i++){const int j=(i+1)&3;float nx=a[j].z-a[i].z,nz=-(a[j].x-a[i].x);const float l=1.f/std::max(1e-3f,std::hypot(nx,nz));nx*=l;nz*=l;const bool out=nx*(.5f*(a[i].x+a[j].x)-mx)+nz*(.5f*(a[i].z+a[j].z)-mz)>0;if(!out){nx=-nx;nz=-nz;}
    if(out){p.tri(a[i],b[i],b[j],glass,35,nx,ny,nz);p.tri(a[i],b[j],a[j],glass,35,nx,ny,nz);}else{p.tri(a[i],b[j],b[i],glass,35,nx,ny,nz);p.tri(a[i],a[j],b[j],glass,35,nx,ny,nz);}}
   p.tri(b[0],b[1],b[2],0x6b7a84,0,0,1,0);p.tri(b[0],b[2],b[3],0x6b7a84,0,0,1,0);p.tri(b[0],b[2],b[1],0x6b7a84,0,0,1,0);p.tri(b[0],b[3],b[2],0x6b7a84,0,0,1,0);};
  slab(-w,w,-w*.98f,w*.98f,w,w*.42f,0,.84f);slab(-w*.98f,-w*.50f,-w*.98f,-w*.62f,w*.42f,w*.24f,.84f,.955f);slab(w*.50f,w*.98f,w*.62f,w*.98f,w*.42f,w*.24f,.84f,.955f);slab(-w*.98f,w*.98f,-w*.98f,w*.98f,w*.24f,w*.18f,.955f,1);
  for(float t:{.842f,.957f}){const P3 a=at(-w*.6f,0,t),b=at(w*.6f,0,t);s.rod(a,b,w*.02f,0xbfe2ff,3);}
 }else if(mark==MarkWaist){
  // Straight columns between two rings turned against each other leave a waist.
  const int n=lod<2?24:12,m=lod<2?24:12;constexpr float T=.757f,Turn=1.92f,R0=1.25f,R1=.86f;
  // How far out the columns are at a height, and where the first of them stands.
  auto ring=[&](float f){const float a=w*R0*(1-f),b=w*R1*f;return P3{a+b*std::cos(Turn),0,b*std::sin(Turn)};};
  auto r=[&](float t){const P3 q=ring(t/T);return std::hypot(q.x,q.z);};
  for(int i=0;i<n;i++){const float a=6.2831853f*i/n;s.rod(s.at(w*R0,a,low),s.at(w*R1,a+Turn,T),w*.030f,0xb4bec8,39);}
  // The rings carry the coloured lights.
  for(int j=1;j<=m;j++){const float f=float(j)/m,t=T*f,k=r(t)*1.02f;const uint32_t rgb=uint32_t(255-95*f)<<16|uint32_t(150+70*f)<<8|uint32_t(190+65*f);s.drum(n,k,k,t-.0032f,t+.0032f,rgb,3);}
  s.drum(10,w*.24f,w*.24f,0,T,0x9fb0bd,39);
  constexpr float pods[][2]={{0,.045f},{.17f,.24f},{.335f,.37f},{.515f,.56f},{.655f,.745f}};
  for(const auto& q:pods){s.drum(n,r(q[0])*.86f,r(q[1])*.86f,q[0],q[1],0x6f93a8,39);s.lid(n,r(q[1])*.86f,q[1],0x77838c);s.lid(n,r(q[0])*.86f,q[0],0x4a545c,0,true);}
  s.lid(n,w*R1,T,0x8a949b);s.lid(n,w*R1,T-.003f,0x5a646b,0,true);
  s.frame(4,lod<2?6:3,T,.88f,w*.07f,q,[&](float t){return w*(.17f-.07f*(t-T)/.123f);},[](int){return 0xe3e9edu;});
  s.drum(6,w*.07f,w*.03f,.88f,1,0xe3e9ed,39);for(float t:{.88f,.94f})s.drum(6,w*.10f,w*.10f,t,t+.005f,0xff6a58,3);
 }else if(mark==MarkGap){
  // Two wings, and between them a tower that only begins high above the street.
  constexpr uint32_t glass=0x8fb0c6,stone=0xa9a29a;
  for(float v:{-1.f,1.f}){s.block(0,v*w*.72f,w*.86f,w*.28f,w*.86f,w*.28f,low,.50f,glass,35);s.block(0,v*w*.72f,w*.70f,w*.28f,w*.50f,w*.12f,.50f,.545f,stone,39);
   for(float u:{-1.f,1.f})s.block(u*w*.86f,v*w*.72f,w*.05f,w*.30f,w*.05f,w*.30f,0,.515f,stone,39);}
  // Its foot, seen from the street through the gap.
  s.block(0,0,w*.30f,w*.46f,w*.62f,w*.46f,.235f,.275f,stone,39);s.face(s.put(-w*.30f,-w*.46f,.235f),s.put(w*.30f,-w*.46f,.235f),s.put(w*.30f,w*.46f,.235f),s.put(-w*.30f,w*.46f,.235f),0x50565c);
  s.block(0,0,w*.62f,w*.46f,w*.62f,w*.46f,.275f,.84f,glass,35);
  for(float u:{-1.f,1.f})for(float v:{-1.f,1.f})s.block(u*w*.58f,v*w*.42f,w*.09f,w*.09f,w*.09f,w*.09f,.50f,.865f,stone,39);
  s.block(0,0,w*.48f,w*.38f,w*.44f,w*.34f,.84f,.895f,glass,35);s.block(0,0,w*.36f,w*.28f,w*.06f,w*.06f,.895f,.945f,0x7a98a8,39);
  s.walls(4,w*.50f,w*.50f,.892f,.897f,0xffe0a0,3);s.rod(s.at(0,0,.945f),s.at(0,0,1),w*.03f,0xe6e3dc,39);
 }else if(mark==MarkVase||mark==MarkSpire){
  // A square with its corners cut, as wide at each height as the list says.
  const bool vase=mark==MarkVase;constexpr uint32_t glass=0x86a9c2;
  constexpr float shape[2][8][2]={{{0,1},{.14f,.90f},{.30f,.79f},{.48f,.71f},{.62f,.69f},{.76f,.72f},{.89f,.80f},{1,.90f}},{{0,1.06f},{.10f,.98f},{.30f,.93f},{.52f,.87f},{.72f,.78f},{.84f,.66f},{.925f,.42f},{.985f,.10f}}};
  const auto& k=shape[vase?0:1];const float cut=vase?.72f:.60f;
  auto pt=[&](int i,float a,float t){constexpr float e[8][2]={{-1,2},{1,2},{2,1},{2,-1},{1,-2},{-1,-2},{-2,-1},{-2,1}};const auto& c=e[i&7];auto f=[&](float v){return std::abs(v)>1.5f?(v>0?a:-a):v*a*cut;};return s.put(f(c[0]),f(c[1]),t);};
  for(int j=0;j<7;j++)for(int i=0;i<8;i++){
   const float a=w*k[j][1],b=w*k[j+1][1],t=j?k[j][0]:low,t1=k[j+1][0];const P3 p0=pt(i,a,t),p1=pt(i,b,t1);const bool steel=!vase&&(i&1||j>4);
   s.face(p0,pt(i+1,a,t),pt(i+1,b,t1),p1,steel?0xb4bdc4:glass,steel?39:35);
   if(!vase||lod<2)s.rod(p0,p1,w*(vase?.018f:.040f),0xd2d9de,39); // The ribs at the corners.
  }
  const float a=w*k[7][1];const float t=k[7][0];
  s.face(pt(0,a,t),pt(1,a,t),pt(4,a,t),pt(5,a,t),0x6b7a84);s.face(pt(1,a,t),pt(2,a,t),pt(3,a,t),pt(4,a,t),0x6b7a84);s.face(pt(5,a,t),pt(6,a,t),pt(7,a,t),pt(0,a,t),0x6b7a84);
  auto band=[&](float a_,float t0,float t1,uint32_t rgb){for(int i=0;i<8;i++)s.face(pt(i,a_,t0),pt(i+1,a_,t0),pt(i+1,a_,t1),pt(i,a_,t1),rgb,3);};
  if(vase){band(w*.91f,.985f,.994f,0xfff0d0);band(w*.845f,.935f,.941f,0xfff0d0);}
  else{for(float t_:{.30f,.52f,.72f})band(w*((t_<.4f?.93f:t_<.6f?.87f:.78f)+.012f),t_,t_+.005f,0xcfeaff);s.rod(s.at(0,0,.985f),s.at(0,0,1),w*.03f,0xe6edf0,39);}
 }else if(mark==MarkBrick){
  // Seven floors of brick, each smaller, an arch in every side.
  constexpr uint32_t brick=0xb08a68,edge=0x8d6a46;s.walls(4,w,w,low,.055f,0x9c958a);s.top(4,w,.055f,0x8c867c);
  float t=.055f,a=w*.70f;for(int i=0;i<7;i++){const float h=.150f-.010f*i,b=a*.935f;s.walls(4,a,b,t,t+h*.90f,brick);s.walls(4,b*1.07f,b*1.07f,t+h*.90f,t+h,edge);s.top(4,b*1.07f,t+h,edge);s.gates(4,a*1.006f,a*.13f,t+h*.12f,t+h*.60f,0x4a3222);t+=h;a=b*.955f;}
  s.eave(4,a*1.12f,a*.10f,t,t+.05f,0,edge);s.finial(w*.055f,t+.045f,0xc9a24a);
 }else if(mark==MarkEaves){
  // An eight-sided pagoda on a broad stone foot.
  constexpr uint32_t wall=0x93502e,roof=0x66604c;s.walls(8,w,w*.97f,low,.055f,0xa7a196);s.top(8,w*.97f,.055f,0x969086);s.walls(8,w*.84f,w*.82f,.055f,.13f,0xb3ada2);s.top(8,w*.82f,.13f,0x969086);
  float t=.13f;for(int i=0;i<5;i++){const float a=w*(.60f-.045f*i),h=.138f-.006f*i;s.floor(8,a,a+w*.20f,a*.95f,t,t+h*.62f,t+h,.010f,wall,roof);t+=h;}
  s.eave(8,w*.56f,w*.05f,t,t+.10f,.010f,roof);s.finial(w*.06f,t+.09f,0xe0b040);
 }else if(mark==MarkGate){
  // A wooden hall with green roofs upon a block of brick with four gates.
  constexpr uint32_t red=0x9a3526,roof=0x3f6b55;s.walls(4,w,w*.96f,low,.235f,0x8a7d70);s.top(4,w*.96f,.235f,0x9a9186);s.walls(4,w*.985f,w*.985f,.235f,.265f,0xa59b8e);s.gates(4,w*1.002f,w*.13f,0,.16f,0x241f1c);
  s.walls(4,w*1.01f,w*1.01f,.222f,.232f,0xffc070,3);
  s.floor(4,w*.62f,w*.84f,w*.64f,.235f,.40f,.475f,.014f,red,roof);s.floor(4,w*.60f,w*.78f,w*.55f,.475f,.535f,.60f,.014f,red,roof);s.floor(4,w*.50f,w*.72f,w*.42f,.60f,.70f,.775f,.016f,red,roof);
  s.eave(4,w*.46f,w*.03f,.77f,.94f,.0f,roof);s.finial(w*.055f,.925f,0xf0c040);
 }else if(mark==MarkCrane){
  // Five floors of sweeping yellow eaves over red columns.
  constexpr uint32_t wall=0xa8402c,roof=0xd89a34;s.walls(4,w,w*.98f,low,.05f,0xb5afa4);s.top(4,w*.98f,.05f,0xa09a90);
  float t=.05f;for(int i=0;i<5;i++){const float a=w*(.70f-.05f*i),h=.158f-.006f*i;s.floor(8,a,a+w*.24f,a*.92f,t,t+h*.60f,t+h,.030f,wall,roof);
   if(lod<2)for(int k=0;k<8;k++)s.rod(s.at(a*1.10f,k*.7853982f+.3926991f,t),s.at(a*1.10f,k*.7853982f+.3926991f,t+h*.62f),w*.018f,0xc8503a,39);t+=h;}
  s.eave(4,w*.50f,w*.04f,t-.02f,t+.13f,.030f,roof);s.finial(w*.06f,t+.115f,0xf0c040);
 }else if(mark==MarkKeep){
  // A castle: sloping stone, white walls, green roofs with gables, a dark top floor.
  constexpr uint32_t white=0xe9e6dd,roof=0x5b8f7c;s.walls(4,w,w*.84f,low,.22f,0x8e8a80);s.top(4,w*.84f,.22f,0x8e8a80);
  constexpr float a[]={.76f,.66f,.54f,.43f,.34f};float t=.22f;
  for(int i=0;i<5;i++){const float h=i==4?.13f:.135f,up=i<4?a[i+1]:.10f;s.floor(4,w*a[i],w*(a[i]+.11f),w*up,t,t+h*.62f,t+h*(i<4?1.05f:1.25f),.008f,i==4?0x2e2a28:white,roof);
   if(i==4)s.walls(4,w*a[i]*1.02f,w*a[i]*1.02f,t+h*.10f,t+h*.26f,0xe0b040,39);
   if(i==0||i==2){const float was=s.turn,e=w*(a[i]+.09f),b=w*up*.9f,g=w*(i?.20f:.28f),y=t+h*.66f,k=y+h*.80f; // A gable on every side.
    for(int j=0;j<4;j++){s.turn=was+1.5707963f*j;const P3 f=s.put(0,e,k),r_=s.put(0,b,k);const P3 l=s.put(-g,e,y),m=s.put(g,e,y);p.tri(l,m,f,white,39,std::sin(s.turn),0,std::cos(s.turn));
     s.face(m,s.put(g,b,y),r_,f,roof,39);s.face(s.put(-g,b,y),l,f,r_,roof,39);}s.turn=was;}
   t+=h;}
  for(float v:{-1.f,1.f})s.rod(s.put(0,v*w*.12f,t+.02f),s.put(0,v*w*.16f,1),w*.03f,0xf0c040,39);s.rod(s.put(0,-w*.14f,t+.03f),s.put(0,w*.14f,t+.03f),w*.035f,roof,39);
 }else if(mark==MarkAltar){
  // A round hall under three blue roofs, on three rings of marble.
  const int n=lod<2?20:12;constexpr uint32_t marble=0xe2ded4,blue=0x24467e;
  for(int i=0;i<3;i++){const float r=w*(1-.15f*i),t=.048f*i;s.drum(n,r,r,i?t:low,t+.048f,marble,39);s.lid(n,r,t+.048f,0xb9b4a9);s.drum(n,r*.985f,r*.985f,t+.048f,t+.066f,0xf0ede4,39);}
  s.floor(n,w*.50f,w*.60f,w*.43f,.144f,.34f,.44f,0,0xa23a2a,blue);s.floor(n,w*.43f,w*.52f,w*.35f,.44f,.52f,.62f,0,0x2f6a5c,blue);s.floor(n,w*.35f,w*.43f,w*.03f,.62f,.70f,.93f,0,0x2f6a5c,blue);s.finial(w*.055f,.915f,0xf0c040);
 }else if(mark==MarkSlab){
  // Glass in three steps, the highest at the back.
  constexpr uint32_t glass=0xa4c0cf;constexpr float k[][3]={{1,low_,.27f},{.55f,.27f,.60f},{.16f,.60f,1}};
  for(const auto& q_:k){const float b=w*.5f*(q_[0]+1),v=b-w;s.block(0,v,w*.86f,b,w*.86f,b,std::max(q_[1],low),q_[2],glass,35);
   s.block(0,v,w*.875f,b+w*.015f,w*.875f,b+w*.015f,q_[2]-.006f,q_[2]-.002f,0xdff0ff,3);s.block(0,v,w*.87f,b+w*.01f,w*.87f,b+w*.01f,q_[2]-.030f,q_[2]-.008f,0xc4d0d6,39);
   if(lod<2)for(float u:{-.87f,.87f})for(int j=0;j<5;j++){const float a0=q_[1]<0?0:q_[1],h=(q_[2]-.03f-a0)/5;s.rod(s.put(u*w,-w*.92f,a0+h*(j+(j&1))),s.put(u*w,-w*.50f,a0+h*(j+1-(j&1))),w*.016f,0xd6dfe4,39);}} // Braces.
 }else if(mark==MarkShell){
  // An opera house: walls like a row of bottles before the glass. It is .6 as deep as long.
  const float d=w*.6f;constexpr uint32_t white=0xc4c1ba;s.block(0,0,d*.95f,w*.97f,d*.95f,w*.97f,low,.90f,0x86b8ce,35);s.block(0,0,d,w,d,w,.90f,1,white,39,0xb5b2aa);s.block(0,0,d,w,d,w,low,.02f,white,39);
  const int m=lod<2?12:6; // Parts to a column, so that it swells in curves.
  for(int side=0;side<4;side++){const float was=s.turn,len=side&1?w:d,out=(side&1?d:w)*.995f;const int n=side&1?9:5;s.turn=was+1.5707963f*side;
   for(int i=0;i<n;i++)for(int j=0;j<m;j++){const float c=len*(2*i+1-n)/n,g=len/n;
    // Wide at both ends; every other one is widest at half its height.
    auto f=[&](int k){const float t=float(k)/m,end=std::pow(std::abs(2*t-1),5.f),v=i&1?.56f-.26f*std::cos(6.2831853f*t):.56f+.26f*std::cos(12.566371f*t)*(.6f+.4f*t);return g*std::min(1.f,v+(1-v)*end);};
    const float t0=.02f+.88f*j/m,t1=.02f+.88f*(j+1)/m;s.face(s.put(c-f(j),out,t0),s.put(c+f(j),out,t0),s.put(c+f(j+1),out,t1),s.put(c-f(j+1),out,t1),white,39);}
   s.turn=was;}
  for(int i=0;i<4;i++){const P3 c=s.put(d*(i&1?.35f:-.30f),w*(-.66f+.44f*i),1);Sculptor k{p,c.x,c.z,y0,s.H,w,turn,lod,s.tone};k.drum(8,w*.10f,w*.06f,.99f,1.10f,white,39);k.lid(8,w*.06f,1.10f,0x9a9890);}
 }else if(mark==MarkShaft){
  // A plain white shaft; its head opens like a lantern.
  constexpr uint32_t white=0xc2c5c6;s.walls(8,w*.98f,w*.94f,low,.055f,0xb9b5ab);s.top(8,w*.94f,.055f,0x9a968c);s.walls(8,w*.50f,w*.40f,.055f,.80f,white);
  for(int i=0;i<8;i++)s.rod(s.at(w*.54f,i*.7853982f+.3926991f,.055f),s.at(w*.44f,i*.7853982f+.3926991f,.80f),w*.035f,0xd2d4d4,39);
  const float o=.3926991f;s.deck(8,w*.46f,w*.86f,.78f,.875f,white,0xbfe2ff,o);s.deck(8,w*.66f,w*.78f,.875f,.93f,white,0xffd9a0,o);s.eave(8,w*.84f,w*.06f,.93f,.975f,0,0x8fa3a8);s.rod(s.at(0,0,.97f),s.at(0,0,1),w*.05f,white,39);
 }else{
  s.drum(12,w*.95f,w*.90f,low,.05f,0xa9a59c);s.lid(12,w*.90f,.05f,0x8a877f);
  s.drum(12,w*.30f,w*.26f,.05f,.52f,0xd6d3cb,39);s.deck(12,w*.46f,w*.74f,.44f,.50f,0xc9ccce,0xbfe2ff);s.deck(12,w*.62f,w*.50f,.50f,.565f,0xc9ccce,0xbfe2ff);
  s.frame(4,lod<2?8:4,.565f,.90f,w*.05f,q,[&](float t){return w*(.24f-.16f*(t-.565f)/.335f);},[](int j){return j%2?0xe6e3dcu:0xcf4030u;});
  s.rod(s.at(0,0,.90f),s.at(0,0,1),w*.03f,0xe6e3dc);
  for(float t:{.70f,.84f}){const P3 a=s.at(0,0,t);s.rod(a,{a.x,a.y+1.5f,a.z},w*.09f,0xff4838,3);}
 }
}
// Any of them. w: half its width, d: half its depth; the first twenty ask only for the depth.
inline void landmark(Painter& p,int mark,float x,float z,float turn,float w,float d,float y0,float top,int lod){
 if(mark<=MarkShaft)monument(p,mark,x,z,turn,d,y0,top,lod);
 else if(!SightsChina::shape(mark,p,x,z,turn,w,d,y0,top,lod))SightsAsia::shape(mark,p,x,z,turn,w,d,y0,top,lod);
}
}
}
