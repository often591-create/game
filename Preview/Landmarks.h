#pragma once
// Towers a city is known by. Real::house and the skyline both draw them, so
// they are the same from afar. Included by RealMesh.h after its Painter.
namespace ND {
namespace Real {
enum Mark {MarkSteel=1,MarkNeedle,MarkTiers,MarkHilltop};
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
