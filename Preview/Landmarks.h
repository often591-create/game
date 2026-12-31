#pragma once
// Towers a city is known by. Real::house and the skyline both draw them, so
// they are the same from afar. Included by RealMesh.h after its Painter.
namespace ND {
namespace Real {
enum Mark {MarkSteel=1,MarkNeedle,MarkTiers,MarkHilltop,MarkPearl,MarkTwist,MarkBlade};
struct Sculptor {
 Painter& p;float x,z,y0,H,w,turn;int lod;
 P3 at(float r,float a,float t)const{return {x+std::sin(a+turn)*r,y0+H*t,z+std::cos(a+turn)*r};}
 // A square rod between two points.
 void rod(const P3& a,const P3& b,float half,uint32_t rgb,uint32_t kind=0){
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
};
inline void monument(Painter& p,int mark,float x,float z,float turn,float w,float y0,float top,int lod){
 Sculptor s{p,x,z,y0,top-y0,w,turn,lod};const float q=.7853982f,diag=1.41421f;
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
 }else{
  s.drum(12,w*.95f,w*.90f,0,.05f,0xa9a59c);s.lid(12,w*.90f,.05f,0x8a877f);
  s.drum(12,w*.30f,w*.26f,.05f,.52f,0xd6d3cb,39);s.deck(12,w*.46f,w*.74f,.44f,.50f,0xc9ccce,0xbfe2ff);s.deck(12,w*.62f,w*.50f,.50f,.565f,0xc9ccce,0xbfe2ff);
  s.frame(4,lod<2?8:4,.565f,.90f,w*.05f,q,[&](float t){return w*(.24f-.16f*(t-.565f)/.335f);},[](int j){return j%2?0xe6e3dcu:0xcf4030u;});
  s.rod(s.at(0,0,.90f),s.at(0,0,1),w*.03f,0xe6e3dc);
  for(float t:{.70f,.84f}){const P3 a=s.at(0,0,t);s.rod(a,{a.x,a.y+1.5f,a.z},w*.09f,0xff4838,3);}
 }
}
}
}
