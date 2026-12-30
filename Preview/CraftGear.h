#pragma once
#include "WarPaint.h"

// What the car carries for water and air: floats with a jet at the stern,
// wings with fins and two engines. All of it slides out of the body and is
// sized to the car it is fitted to. r: right, y: up, f: forward, in metres.
namespace CraftGear {
using ND::V;using WarPaint::Frame3;using WarPaint::block;using WarPaint::strut;using WarPaint::tube;
constexpr uint32_t Carbon=0x1a1d23,Metal=0x8f979f,Rubber=0x23262b,White=0xe4e8ea;
struct Fit {int id=-1;float half=1,tail=-2.2f,nose=2.2f,deck=.9f;};

// Measured once a model: how wide the sills are, where it ends, how high the
// rear deck lies.
inline void measure(Fit& fit,int id,const std::vector<V>& v,size_t from,const Frame3& o){
 if(fit.id==id)return;fit=Fit{};fit.id=id;fit.half=.6f;fit.tail=-1;fit.nose=1;fit.deck=.5f;
 for(size_t i=from;i<v.size();i++){
  const float x=v[i].x-o.x,z=v[i].z-o.z,y=v[i].y-o.y,r=x*o.c-z*o.s,f=x*o.s+z*o.c;
  if(std::abs(f)<.80f&&y>.14f&&y<.80f)fit.half=std::max(fit.half,std::min(1.15f,std::abs(r)));
  if(y>.25f&&y<.75f&&std::abs(r)<.5f){fit.tail=std::min(fit.tail,std::max(f,-2.7f));fit.nose=std::max(fit.nose,std::min(f,2.8f));}
 }
 for(size_t i=from;i<v.size();i++){
  const float x=v[i].x-o.x,z=v[i].z-o.z,y=v[i].y-o.y,r=x*o.c-z*o.s,f=x*o.s+z*o.c;
  if(std::abs(r)<.95f&&f<fit.tail+.70f&&f>fit.tail-.05f&&y<1.04f)fit.deck=std::max(fit.deck,y);
 }
}
struct P {float r,y,f;};
inline void face(std::vector<V>& out,const Frame3& o,P a,P b,P c,uint32_t rgb,uint32_t kind){
 const float ur=b.r-a.r,uy=b.y-a.y,uf=b.f-a.f,vr=c.r-a.r,vy=c.y-a.y,vf=c.f-a.f;
 float nr=uy*vf-uf*vy,ny=uf*vr-ur*vf,nf=ur*vy-uy*vr;const float l=std::sqrt(nr*nr+ny*ny+nf*nf);if(l<1e-7f)return;nr/=l;ny/=l;nf/=l;
 for(const P& p:{a,b,c})out.push_back({o.x+p.r*o.c+p.f*o.s,o.y+p.y,o.z+p.f*o.c-p.r*o.s,rgb,nr*o.c+nf*o.s,ny,nf*o.c-nr*o.s,kind});
}
// Corners in order round the face. side<0 mirrors, so the outside stays out.
inline void quad(std::vector<V>& out,const Frame3& o,P a,P b,P c,P d,uint32_t rgb,uint32_t kind,float side=1){
 if(side<0){a.r=-a.r;b.r=-b.r;c.r=-c.r;d.r=-d.r;std::swap(b,d);}
 face(out,o,a,b,c,rgb,kind);face(out,o,a,c,d,rgb,kind);
}
// A smooth body of revolution with a bent centre line.
struct Ring {float f,y,a,b;}; // Along, height of the centre, half width, half height.
inline void loft(std::vector<V>& out,const Frame3& o,float r,const Ring* ring,int n,uint32_t above,uint32_t below,uint32_t band){
 constexpr int sides=14;
 auto put=[&](const Ring& q,const Ring& p,const Ring& e,int i,uint32_t rgb,uint32_t kind){
  const float t=6.2831853f*i/sides,c=std::cos(t),s=std::sin(t),run=std::max(.02f,e.f-p.f);
  float nr=c*q.b,ny=s*q.a,nf=-((e.a-p.a)*c*c+(e.b-p.b)*s*s+(e.y-p.y)*s)/run*std::max(q.a,q.b);const float l=1.f/std::max(1e-5f,std::sqrt(nr*nr+ny*ny+nf*nf));nr*=l;ny*=l;nf*=l;
  const float R=r+q.a*c,Y=q.y+q.b*s;out.push_back({o.x+R*o.c+q.f*o.s,o.y+Y,o.z+q.f*o.c-R*o.s,rgb,nr*o.c+nf*o.s,ny,nf*o.c-nr*o.s,kind});
 };
 for(int k=0;k+1<n;k++)for(int i=0;i<sides;i++){
  const float up=std::sin(6.2831853f*(i+.5f)/sides);const bool deck=up>.30f,stripe=!deck&&up>-.12f;
  const uint32_t rgb=deck?above:stripe?band:below,kind=deck?7u:4u;
  const Ring &a=ring[k],&b=ring[k+1],&p=ring[std::max(0,k-1)],&e=ring[std::min(n-1,k+2)];
  put(a,p,b,i,rgb,kind);put(b,a,e,i,rgb,kind);put(b,a,e,i+1,rgb,kind);
  put(a,p,b,i,rgb,kind);put(b,a,e,i+1,rgb,kind);put(a,p,b,i+1,rgb,kind);
 }
}
inline float ease(float t){t=std::clamp(t,0.f,1.f);return t*t*(3.f-2.f*t);}

inline void floats(std::vector<V>& out,const Frame3& o,const Fit& fit,float t,uint32_t paint,float steer){
 const float e=ease(t*1.15f),r=fit.half-.20f+.66f*e,y=.12f+.10f*e,thick=.35f+.65f*e;
 for(float s:{-1.f,1.f}){
  const float a=.27f*thick,b=.235f*thick;
  const Ring ring[]={{-2.02f,y+.05f,.02f,.02f},{-1.99f,y+.05f,a*.74f,b*.70f},{-1.70f,y+.02f,a*.94f,b*.92f},{-.9f,y,a,b},{.55f,y,a,b},{1.15f,y+.015f,a*.92f,b*.92f},{1.62f,y+.075f,a*.68f,b*.66f},{1.94f,y+.15f,a*.34f,b*.32f},{2.06f,y+.185f,.015f,.015f}};
  loft(out,o,s*r,ring,9,paint,Rubber,White);
  // Two arms carry each float, with a brace down to it.
  for(float f:{-.92f,.86f}){
   strut(out,o,{s*(fit.half-.22f),.36f,f},{s*r,y+b*.8f,f},.042f,Metal,8);
   strut(out,o,{s*(fit.half-.22f),.24f,f+.20f},{s*r,y+b*.8f,f+.05f},.024f,Carbon,6);
   block(out,o,s*r,y+b*.93f,f,.17f,.05f,.26f,Carbon,4);
  }
  block(out,o,s*r,y+b*1.0f,-1.55f,.05f,.13f,.24f,Carbon,4);
  block(out,o,s*(r+.0f),y+b*1.0f+.09f,-1.55f,.055f,.035f,.09f,s<0?0xff2a1e:0x27ff6a,3); // Port red, starboard green.
 }
 // The bow plate lifts spray off the bonnet.
 const float n=fit.nose,w=fit.half*.80f,p=.42f*e;
 quad(out,o,{-w,.17f,n-.12f},{w,.17f,n-.12f},{w*.82f,.27f,n-.12f+p},{-w*.82f,.27f,n-.12f+p},Carbon,4);
 quad(out,o,{-w,.13f,n-.12f},{-w*.82f,.25f,n-.12f+p},{w*.82f,.25f,n-.12f+p},{w,.13f,n-.12f},Carbon,4);
 // The jet: a housing, and a nozzle that swings with the wheel.
 const float z=fit.tail+.10f,q=.44f*e;
 tube(out,o,0,.21f,z,z-q*.62f,.19f,.165f,Metal,16,0,4);tube(out,o,0,.21f,z-q*.62f,z-q*.62f,.165f,.10f,Carbon,16,0,4);
 Frame3 swing=o;{const float a=-steer*.7f,c=std::cos(a),sn=std::sin(a),bf=z-q*.55f;swing.x+=bf*o.s;swing.z+=bf*o.c;swing.s=o.s*c+o.c*sn;swing.c=o.c*c-o.s*sn;}
 tube(out,swing,0,.21f,0,-q*.62f,.150f,.115f,Carbon,16,0,4);tube(out,swing,0,.21f,-q*.62f,-q*.62f,.115f,.0f,0x05070a,16,0,4);
 tube(out,swing,0,.21f,-q*.10f,-q*.17f,.158f,.156f,paint,16,0,7);
}

// One wing: root to tip in two panels, the outer one slides out of the inner.
inline void wings(std::vector<V>& out,const Frame3& o,const Fit& fit,float t,uint32_t paint,float steer,float burn,float clock){
 const float e1=ease(t*1.7f),e2=ease(t*1.9f-.9f),root=fit.half-.20f,y0=.54f;
 for(float s:{-1.f,1.f}){
  struct Rib {float r,y,front,rear,thick;};
  const float in=root+.24f+1.02f*e1,end=in+.98f*e2;
  const Rib rib[3]={{root,y0,.62f,-.98f,.075f},{in,y0+.055f*e1,.62f-.62f*e1,-.98f-.10f*e1,.055f},{end,y0+.055f*e1+.075f*e2,.62f-.62f*e1-.60f*e2,-.98f-.10f*e1-.13f*e2,.026f}};
  const float flap=(-s*steer*.42f+.05f)*e1;
  for(int k=0;k<2;k++){
   const Rib &a=rib[k],&b=rib[k+1];if(b.r-a.r<.02f)continue;
   // The section: leading edge, crest, hinge, trailing edge.
   constexpr float at[]={0,.10f,.34f,.76f,1.f},high[]={0,.72f,1.f,.46f,.06f},low[]={0,-.50f,-.55f,-.30f,-.05f};
   auto pt=[&](const Rib& q,int i,const float* h){const float f=q.front+(q.rear-q.front)*at[i];float y=q.y+q.thick*h[i];if(i==4)y-=flap*(q.front-q.rear)*.24f;return P{q.r,y,f};};
   for(int i=0;i<4;i++){
    const uint32_t top=i==0?White:i==3?Carbon:paint,under=i==0?White:Carbon;
    quad(out,o,pt(a,i,high),pt(b,i,high),pt(b,i+1,high),pt(a,i+1,high),top,i==3?4:7,s);
    quad(out,o,pt(a,i+1,low),pt(b,i+1,low),pt(b,i,low),pt(a,i,low),under,4,s);
   }
  }
  // The tip turns up, with its light.
  if(e2>.05f){const Rib& q=rib[2];const float h=.30f*e2;
   quad(out,o,{q.r,q.y,q.front},{q.r,q.y,q.rear},{q.r+.10f,q.y+h,q.rear-.13f},{q.r+.10f,q.y+h,q.rear+.17f},paint,7,s);
   quad(out,o,{q.r-.02f,q.y,q.front},{q.r+.08f,q.y+h,q.rear+.17f},{q.r+.08f,q.y+h,q.rear-.13f},{q.r-.02f,q.y,q.rear},paint,7,s);
   block(out,o,s*(q.r+.02f),q.y+.02f,q.front-.02f,.06f,.045f,.10f,s<0?0xff2a1e:0x27ff6a,3);
   if(std::fmod(clock,1.1f)<.09f)block(out,o,s*(q.r+.10f),q.y+h,q.rear-.13f,.05f,.05f,.06f,0xffffff,3);}
  // A strut to the sill below, as on a light aircraft.
  if(e1>.3f)strut(out,o,{s*(fit.half-.12f),.24f,-.12f},{s*(root+.75f*e1),y0+.02f,-.30f},.026f,Metal,8);
  // Fins rise from the rear deck.
  const float h=.46f*e1,f=fit.tail,r=.64f,y=fit.deck-.03f;
  quad(out,o,{r+.018f,y,f+.66f},{r+.018f,y,f+.10f},{r+.09f,y+h,f-.12f},{r+.09f,y+h,f+.16f},paint,7,s);
  quad(out,o,{r-.018f,y,f+.66f},{r+.06f,y+h,f+.16f},{r+.06f,y+h,f-.12f},{r-.018f,y,f+.10f},paint,7,s);
  quad(out,o,{r-.018f,y,f+.10f},{r+.06f,y+h,f-.12f},{r+.09f,y+h,f-.12f},{r+.018f,y,f+.10f},Carbon,4,s);
  quad(out,o,{r-.018f,y,f+.66f},{r+.018f,y,f+.66f},{r+.09f,y+h,f+.16f},{r+.06f,y+h,f+.16f},White,4,s);
  // The engines hang under the tail.
  const float z=f+.34f-.40f*e1,er=.46f,ey=.27f;
  tube(out,o,s*er,ey,z+.62f,z+.44f,.10f,.150f,Metal,18,0,4);tube(out,o,s*er,ey,z+.44f,z+.08f,.150f,.150f,paint,18,0,7);tube(out,o,s*er,ey,z+.08f,z-.13f,.150f,.112f,Metal,18,0,4);
  tube(out,o,s*er,ey,z-.13f,z-.13f,.112f,.094f,Metal,18,0,4);tube(out,o,s*er,ey,z-.13f,z+.06f,.094f,.07f,0x120c0a,18,0,4);
  tube(out,o,s*er,ey,z+.03f,z+.03f,.088f,0,burn>.05f?0xffa860:0x2a1610,18,0,burn>.05f?3:4);
  // Panel joints and the hinge of the flap, dark against the paint.
  for(int k=0;k<2;k++){const float r0=k?in:root,r1=k?end:in;if(r1-r0<.2f)continue;
   for(float u:{.34f,.68f}){const float r=r0+(r1-r0)*u,yy=y0+(k?.055f*e1+.075f*e2*u:.055f*e1*u)+(k?.055f+(.026f-.055f)*u:.075f+(.055f-.075f)*u)*.80f+.006f;
    const float front=(k?.62f-.62f*e1-.60f*e2*u:.62f-.62f*e1*u),rear=(k?-.98f-.10f*e1-.13f*e2*u:-.98f-.10f*e1*u),a=front+(rear-front)*.14f,z_=front+(rear-front)*.72f;
    quad(out,o,{r-.006f,yy,a},{r+.006f,yy,a},{r+.006f,yy-.018f,z_},{r-.006f,yy-.018f,z_},0x15171b,4,s);}
  }
 }
}
// The fire of both engines: soft balls of light strung along the jet, small
// and white at the nozzle, blue and wide behind, brighter where the shocks
// stand. Seen from behind as from the side. All of it is added to the picture.
inline void burners(std::vector<V>& glow,const Frame3& o,const Fit& fit,float t,float burn,float clock,float bank,float nose,const float* eye){
 if(burn<=.03f||t<=.2f)return;
 const float e1=ease(t*1.7f),cb=std::cos(bank),sb=std::sin(bank),cn=std::cos(nose),sn=std::sin(nose);
 auto place=[&](float r,float y,float f){y-=.42f;const float R=r*cb+y*sb,Y=y*cb-r*sb,F=f*cn-Y*sn,Z=Y*cn+f*sn;return P{o.x+R*o.c+F*o.s,o.y+.42f+Z,o.z+F*o.c-R*o.s};}; // Here r, y, f are world x, y, z.
 for(float s:{-1.f,1.f}){
  const float z=fit.tail+.34f-.40f*e1-.13f,flick=1.f+.05f*std::sin(clock*61.f+s*2.f)+.04f*std::sin(clock*97.f+s),L=(.45f+1.55f*burn)*flick;constexpr int n=15;
  for(int i=0;i<n;i++){
   const float u=float(i)/(n-1),shock=.62f+.38f*std::cos(u*21.f*(.6f+.4f*burn)-1.2f),fade=(1.f-u)*(1.f-u),size=(.105f+.10f*u*burn)*(1.f+.10f*std::sin(clock*47.f+i*1.7f));
   const P m=place(s*.46f,.27f,z-L*u);
   float lx=eye[0]-m.r,ly=eye[1]-m.y,lz=eye[2]-m.f;const float l=1.f/std::max(1e-4f,std::sqrt(lx*lx+ly*ly+lz*lz));lx*=l;ly*=l;lz*=l;
   const float h=1.f/std::max(1e-4f,std::hypot(lx,lz)),ax=lz*h,az=-lx*h,vx=ly*az,vy=lz*ax-lx*az,vz=-ly*ax; // Across, and up across the line of sight.
   const float k=1.f-u;const uint32_t rgb=uint32_t(70+150*k*k)<<16|uint32_t(120+110*k)<<8|255u;
   auto at=[&](float a,float b){glow.push_back({m.r+(ax*a+vx*b)*size,m.y+vy*b*size,m.f+(az*a+vz*b)*size,rgb,a,b,burn*fade*shock*.62f,112});};
   at(-1,-1);at(1,-1);at(1,1);at(1,1);at(-1,1);at(-1,-1);
  }
  // The glow around the nozzle.
  const P m=place(s*.46f,.27f,z);float lx=eye[0]-m.r,lz=eye[2]-m.f;const float h=1.f/std::max(1e-4f,std::hypot(lx,lz)),ax=lz*h,az=-lx*h,R=.62f*(.5f+.5f*burn);
  auto at=[&](float a,float b){glow.push_back({m.r+ax*a*R-lx*h*-.10f,m.y+b*R,m.f+az*a*R+lz*h*.10f,0x3f8fff,a,b,.30f*burn,112});};
  at(-1,-1);at(1,-1);at(1,1);at(1,1);at(-1,1);at(-1,-1);
 }
}
// Where the car would come down if it fell now: a ring on the ground, with
// four ticks, wide when it is far below.
inline void below(std::vector<V>& glow,float x,float y,float z,float clear,float strong,float clock){
 if(strong<=.01f)return;const float R=1.8f+.045f*clear;
 auto at=[&](float a,float b){glow.push_back({x+a*R,y+.12f,z+b*R,0x99ffe0,a,b,strong*(.80f+.20f*std::sin(clock*4.f)),113});};
 at(-1,-1);at(1,-1);at(1,1);at(1,1);at(-1,1);at(-1,-1);
}
// Wheels, body and gear lean as one. Turned about the middle of the car.
inline void lean(std::vector<V>& v,size_t from,const Frame3& o,float bank,float nose,bool solid=true){ // solid: with normals.
 if(std::abs(bank)+std::abs(nose)<1e-4f)return;
 const float cb=std::cos(bank),sb=std::sin(bank),cn=std::cos(nose),sn=std::sin(nose),mid=.42f;
 auto turn=[&](float& x,float& y,float& z){
  float r=x*o.c-z*o.s,f=x*o.s+z*o.c;
  const float R=r*cb+y*sb,Y=y*cb-r*sb,F=f*cn-Y*sn;y=Y*cn+f*sn;x=R*o.c+F*o.s;z=F*o.c-R*o.s;
 };
 for(size_t i=from;i<v.size();i++){auto& p=v[i];float x=p.x-o.x,y=p.y-o.y-mid,z=p.z-o.z;turn(x,y,z);p.x=o.x+x;p.y=o.y+mid+y;p.z=o.z+z;if(solid)turn(p.nx,p.ny,p.nz);}
}
}
