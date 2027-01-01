#pragma once
#include <array>
#include "WarPaint.h"

// What the car carries for water and air: floats with a jet at the stern,
// wings with fins and two engines. All of it slides out of the body and is
// sized to the car it is fitted to. r: right, y: up, f: forward, in metres.
namespace CraftGear {
namespace WarPaint=ND::WarPaint;using ND::V;using WarPaint::Frame3;using WarPaint::block;using WarPaint::strut;using WarPaint::tube;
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

// A speedboat's hull closes under the car: a sharp raked bow, sides that flare
// out over the chine, a white bottom, and a deck all around the body.
struct Section {float f,keel,chine,low,wide,rail,inner;}; // Along, height of the keel, half width and height of the chine and of the rail, where the deck meets the car.
inline void floats(std::vector<V>& out,const Frame3& o,const Fit& fit,float t,uint32_t paint,float steer){
 const float e=ease(t*1.15f),h=fit.half,N=fit.nose,T=fit.tail,in=h-.14f;
 const Section key[]={{T-.42f,.03f,h-.12f,.15f,h-.05f,.33f,in-.10f},{T+.55f,-.16f,h+.12f,.06f,h+.22f,.43f,in},{.35f,-.20f,h+.17f,.05f,h+.31f,.49f,in},{N-.75f,-.16f,h+.13f,.09f,h+.30f,.54f,in-.04f},{N+.25f,.0f,h*.86f,.20f,h*1.08f,.61f,.0f},{N+1.05f,.20f,h*.42f,.37f,h*.63f,.68f,.0f},{N+1.75f,.60f,.012f,.655f,.03f,.735f,.0f}};
 constexpr int K=7,sub=4,n=(K-1)*sub+1;Section s[n];
 for(int i=0;i<n;i++){
  const int k=std::min(i/sub,K-2);const float u=float(i-k*sub)/sub;const Section &a=key[std::max(0,k-1)],&p=key[k],&q=key[k+1],&d=key[std::min(K-1,k+2)];
  auto mix=[&](float A,float P_,float Q,float D){return P_+.5f*u*(Q-A+u*(2*A-5*P_+4*Q-D+u*(3*(P_-Q)+D-A)));};
  s[i]={mix(a.f,p.f,q.f,d.f),mix(a.keel,p.keel,q.keel,d.keel),std::max(.01f,mix(a.chine,p.chine,q.chine,d.chine)),mix(a.low,p.low,q.low,d.low),std::max(.02f,mix(a.wide,p.wide,q.wide,d.wide)),mix(a.rail,p.rail,q.rail,d.rail),std::max(0.f,p.inner+u*(q.inner-p.inner))};
  // It grows out of the sills and slides forward from under the nose.
  const float out_=.72f+.28f*e;s[i].chine*=out_;s[i].wide*=out_;s[i].f=s[i].f>N-.75f?N-.75f+(s[i].f-N+.75f)*(.25f+.75f*e):s[i].f;s[i].inner=std::min(s[i].inner,s[i].wide-.02f);
 }
 // One side, from the keel up; the flare is hollow at the bow and full aft.
 constexpr int across=7;
 auto at=[&](const Section& q,int j){
  if(j<=2){const float u=j*.5f;return P{q.chine*u,q.keel+(q.low-q.keel)*(u*.92f+.08f*u*u),q.f};}
  const float u=(j-2)*.25f,flare=q.f>.9f?u*u*.55f+u*.45f:u;return P{q.chine+.03f+(q.wide-q.chine-.03f)*flare,q.low+(q.rail-q.low)*u,q.f};};
 auto normal=[&](int i,int j){const P a=at(s[std::max(0,i-1)],j),b=at(s[std::min(n-1,i+1)],j),c=at(s[i],std::max(j<3?0:3,j-1)),d=at(s[i],std::min(j<3?2:across-1,j+1));
  const float ur=b.r-a.r,uy=b.y-a.y,uf=b.f-a.f,vr=d.r-c.r,vy=d.y-c.y,vf=d.f-c.f;P m{uy*vf-uf*vy,uf*vr-ur*vf,ur*vy-uy*vr};float l=1.f/std::max(1e-6f,std::sqrt(m.r*m.r+m.y*m.y+m.f*m.f));if(m.r<0)l=-l;return P{m.r*l,m.y*l,m.f*l};};
 for(float side:{-1.f,1.f}){
  auto put=[&](int i,int j,uint32_t rgb,uint32_t kind){const P p=at(s[i],j),m=normal(i,j);const float r=p.r*side,nr=m.r*side;out.push_back({o.x+r*o.c+p.f*o.s,o.y+p.y,o.z+p.f*o.c-r*o.s,rgb,nr*o.c+m.f*o.s,m.y,m.f*o.c-nr*o.s,kind});};
  for(int i=0;i+1<n;i++)for(int j=0;j+1<across;j++){
   if(j==2){quad(out,o,at(s[i],2),at(s[i],3),at(s[i+1],3),at(s[i+1],2),White,4,side);continue;} // The step of the chine.
   const uint32_t rgb=j<2?White:j==3?Carbon:paint,kind=j<2||j==3?4u:7u;
   const int A[6][2]={{i,j},{i,j+1},{i+1,j+1},{i,j},{i+1,j+1},{i+1,j}};
   for(int k=0;k<6;k++){const auto& q=A[side>0?k:5-k];put(q[0],q[1],rgb,kind);}
  }
  for(int i=0;i+1<n;i++){
   const Section &a=s[i],&b=s[i+1];const float c0=.012f,c1=.012f;
   // Deck, dark and not slippery, inside a painted margin; the rail along its edge.
   const float ma=std::max(a.inner,a.wide-.09f),mb=std::max(b.inner,b.wide-.09f);
   quad(out,o,{ma,a.rail+c0,a.f},{mb,b.rail+c1,b.f},{b.wide,b.rail,b.f},{a.wide,a.rail,a.f},paint,7,side);
   quad(out,o,{a.inner,a.rail+c0+.01f,a.f},{b.inner,b.rail+c1+.01f,b.f},{mb,b.rail+c1,b.f},{ma,a.rail+c0,a.f},0x2c3138,4,side);
   strut(out,o,{side*(a.wide+.012f),a.rail-.022f,a.f},{side*(b.wide+.012f),b.rail-.022f,b.f},.017f,Metal,6);
  }
  // The transom.
  const Section& q=s[0];quad(out,o,at(q,0),{0,q.rail,q.f},{q.wide,q.rail,q.f},at(q,3),paint,7,side);quad(out,o,at(q,0),at(q,3),at(q,2),at(q,1),White,4,side);
  // A low rail on the foredeck, cleats, and the lights: port red, starboard green.
  if(e>.6f){
   P last{};for(int i=3*sub+1;i<n-1;i+=3){const Section& w=s[i];const P foot{side*(w.wide-.05f),w.rail,w.f},head{side*(w.wide-.07f),w.rail+.17f*e,w.f};strut(out,o,{foot.r,foot.y,foot.f},{head.r,head.y,head.f},.010f,Metal,5);if(i>3*sub+1)strut(out,o,{last.r,last.y,last.f},{head.r,head.y,head.f},.012f,Metal,6);last=head;}
   block(out,o,side*(s[2].wide-.05f),s[2].rail+.02f,s[2].f,.03f,.03f,.12f,Metal,4);
   const Section& w=s[4*sub];block(out,o,side*(w.wide-.10f),w.rail+.035f,w.f,.04f,.04f,.08f,side<0?0xff2a1e:0x27ff6a,3);
  }
 }
 // The platform to step onto at the stern.
 block(out,o,0,.20f,s[0].f-.13f*e,h*.86f,.025f,.16f*e+.01f,Carbon,4);
 // The jet: one big housing in the middle, and a nozzle that swings with the wheel.
 const float z=fit.tail+.16f,q=.50f*e,Y=.27f;
 tube(out,o,0,Y,z,z-q*.50f,.24f,.285f,Metal,20,0,4);tube(out,o,0,Y,z-q*.50f,z-q*.62f,.285f,.270f,paint,20,0,7);tube(out,o,0,Y,z-q*.62f,z-q*.62f,.270f,.17f,Carbon,20,0,4);
 Frame3 swing=o;{const float a=-steer*.7f,c=std::cos(a),sn=std::sin(a),bf=z-q*.55f;swing.x+=bf*o.s;swing.z+=bf*o.c;swing.s=o.s*c+o.c*sn;swing.c=o.c*c-o.s*sn;}
 tube(out,swing,0,Y,0,-q*.72f,.225f,.180f,Carbon,20,0,4);tube(out,swing,0,Y,-q*.72f,-q*.72f,.180f,.155f,Metal,20,0,4);tube(out,swing,0,Y,-q*.72f,-q*.30f,.155f,.12f,0x0a0d11,20,0,4);tube(out,swing,0,Y,-q*.32f,-q*.32f,.13f,.0f,0x05070a,20,0,4);
 tube(out,swing,0,Y,-q*.10f,-q*.18f,.236f,.233f,paint,20,0,7);
 for(float s:{-1.f,1.f})strut(out,o,{s*.34f,.40f,z+.10f},{s*.20f,Y+.10f,z-q*.35f},.030f,Metal,6);
}

// Where an engine hangs: half way out under the inner panel. y and r of its
// middle, and how far back its nozzle ends.
inline P engineAt(const Fit& fit,float t){const float e1=ease(t*1.7f);return P{fit.half-.20f+.24f+.60f*e1,.54f+.035f*e1-.255f*e1,-.98f+.10f*e1};}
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
  // An engine on a pylon under each wing, level with its front edge.
  {const P m=engineAt(fit,t);const float er=m.r,ey=m.y,z=m.f,R=.215f*(.45f+.55f*e1);
   tube(out,o,s*er,ey,z+1.62f,z+1.50f,R*.80f,R*.98f,White,22,0,4);tube(out,o,s*er,ey,z+1.62f,z+1.30f,R*.80f,R*.62f,Carbon,22,0,4);tube(out,o,s*er,ey,z+1.32f,z+1.32f,R*.66f,0,0x15181d,22,0,4);
   tube(out,o,s*er,ey,z+1.66f,z+1.34f,.0f,R*.24f,Metal,14,0,4);
   for(int k=0;k<10;k++){const float a=.628319f*k+clock*(3.f+16.f*burn),ca=std::cos(a),sa=std::sin(a);strut(out,o,{s*er+ca*R*.2f,ey+sa*R*.2f,z+1.36f},{s*er+std::cos(a+.35f)*R*.60f,ey+std::sin(a+.35f)*R*.60f,z+1.33f},.012f,Metal,4);}
   tube(out,o,s*er,ey,z+1.50f,z+.95f,R*.98f,R,paint,22,0,7);tube(out,o,s*er,ey,z+.95f,z+.42f,R,R*.86f,paint,22,0,7);tube(out,o,s*er,ey,z+.90f,z+.86f,R*1.015f,R*1.012f,Carbon,22,0,4);
   tube(out,o,s*er,ey,z+.42f,z,R*.86f,R*.62f,Metal,22,0,4);tube(out,o,s*er,ey,z,z,R*.62f,R*.54f,Metal,22,0,4);tube(out,o,s*er,ey,z,z+.20f,R*.54f,R*.42f,0x120c0a,22,0,4);
   tube(out,o,s*er,ey,z+.16f,z+.16f,R*.50f,0,burn>.05f?0xffa860:0x2a1610,22,0,burn>.05f?3:4);
   const float top=y0+.02f*e1;quad(out,o,{er+.028f,ey+R*.8f,z+1.25f},{er+.028f,top,z+1.12f},{er+.028f,top,z+.30f},{er+.028f,ey+R*.7f,z+.45f},paint,7,s);quad(out,o,{er-.028f,ey+R*.7f,z+.45f},{er-.028f,top,z+.30f},{er-.028f,top,z+1.12f},{er-.028f,ey+R*.8f,z+1.25f},paint,7,s);
   quad(out,o,{er-.028f,ey+R*.8f,z+1.25f},{er-.028f,top,z+1.12f},{er+.028f,top,z+1.12f},{er+.028f,ey+R*.8f,z+1.25f},White,4,s);}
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
inline void burners(std::vector<V>& glow,const Frame3& o,const Fit& fit,float t,float burn,float clock,float bank,float nose,const float* eye,const P* only=nullptr){ // only: one big engine, there.
 if(burn<=.03f||t<=.2f)return;
 const float cb=std::cos(bank),sb=std::sin(bank),cn=std::cos(nose),sn=std::sin(nose);
 auto place=[&](float r,float y,float f){y-=.42f;const float R=r*cb+y*sb,Y=y*cb-r*sb,F=f*cn-Y*sn,Z=Y*cn+f*sn;return P{o.x+R*o.c+F*o.s,o.y+.42f+Z,o.z+F*o.c-R*o.s};}; // Here r, y, f are world x, y, z.
 for(float s:{-1.f,1.f}){
  if(only&&s<0)continue;const P jet=only?*only:engineAt(fit,t);const float big=only?1.55f:1.f;const float z=jet.f,flick=1.f+.05f*std::sin(clock*61.f+s*2.f)+.04f*std::sin(clock*97.f+s),L=(.50f+1.70f*burn)*flick*big;constexpr int n=15;
  for(int i=0;i<n;i++){
   const float u=float(i)/(n-1),shock=.62f+.38f*std::cos(u*21.f*(.6f+.4f*burn)-1.2f),fade=(1.f-u)*(1.f-u),size=(.135f+.13f*u*burn)*big*(1.f+.10f*std::sin(clock*47.f+i*1.7f));
   const P m=place(s*jet.r,jet.y,z-L*u);
   float lx=eye[0]-m.r,ly=eye[1]-m.y,lz=eye[2]-m.f;const float l=1.f/std::max(1e-4f,std::sqrt(lx*lx+ly*ly+lz*lz));lx*=l;ly*=l;lz*=l;
   const float h=1.f/std::max(1e-4f,std::hypot(lx,lz)),ax=lz*h,az=-lx*h,vx=ly*az,vy=lz*ax-lx*az,vz=-ly*ax; // Across, and up across the line of sight.
   const float k=1.f-u;const uint32_t rgb=uint32_t(70+150*k*k)<<16|uint32_t(120+110*k)<<8|255u;
   auto at=[&](float a,float b){glow.push_back({m.r+(ax*a+vx*b)*size,m.y+vy*b*size,m.f+(az*a+vz*b)*size,rgb,a,b,burn*fade*shock*.62f,112});};
   at(-1,-1);at(1,-1);at(1,1);at(1,1);at(-1,1);at(-1,-1);
  }
  // The glow around the nozzle.
  const P m=place(s*jet.r,jet.y,z);float lx=eye[0]-m.r,lz=eye[2]-m.f;const float h=1.f/std::max(1e-4f,std::hypot(lx,lz)),ax=lz*h,az=-lx*h,R=.62f*big*(.5f+.5f*burn);
  auto at=[&](float a,float b){glow.push_back({m.r+ax*a*R-lx*h*-.10f,m.y+b*R,m.f+az*a*R+lz*h*.10f,0x3f8fff,a,b,.30f*burn,112});};
  at(-1,-1);at(1,-1);at(1,1);at(1,1);at(-1,1);at(-1,-1);
 }
}
// Faster than sound the flame turns into shock diamonds: one long see-through
// plume, and standing in its middle a row of solid bright spots, each where the
// gas is squeezed and burns again. Dark from the nozzle to the first; each one
// weaker than the last; higher up, in thinner air, larger and fewer. on: 0 to 1.
inline void diamonds(std::vector<V>& glow,const Frame3& o,const P& jet,float on,float burn,float high,float clock,float bank,float nose,const float* eye){
 on*=.45f+.55f*burn;if(on<=.01f)return;
 const float cb=std::cos(bank),sb=std::sin(bank),cn=std::cos(nose),sn=std::sin(nose);
 auto place=[&](float r,float y,float f){y-=.42f;const float R=r*cb+y*sb,Y=y*cb-r*sb,F=f*cn-Y*sn,Z=Y*cn+f*sn;return P{o.x+R*o.c+F*o.s,o.y+.42f+Z,o.z+F*o.c-R*o.s};};
 const float thin=ND::sat((high-1500.f)/6000.f),gap=.72f+.42f*thin,wide=.235f+.075f*thin,count=7.f-2.f*thin,first=.62f*gap,length=first+gap*(count+.6f);
 // The jet's own axis, and across it as seen from the eye.
 const P a=place(jet.r,jet.y,jet.f),b=place(jet.r,jet.y,jet.f-1.f);const float ax=b.r-a.r,ay=b.y-a.y,az=b.f-a.f;
 auto across=[&](const P& m,float* s,float* v){
  float lx=eye[0]-m.r,ly=eye[1]-m.y,lz=eye[2]-m.f;const float l=1.f/std::max(1e-4f,std::sqrt(lx*lx+ly*ly+lz*lz));v[0]=lx*l;v[1]=ly*l;v[2]=lz*l;
  s[0]=ay*v[2]-az*v[1];s[1]=az*v[0]-ax*v[2];s[2]=ax*v[1]-ay*v[0];const float k=std::sqrt(s[0]*s[0]+s[1]*s[1]+s[2]*s[2]);for(int i=0;i<3;i++)s[i]/=std::max(1e-3f,k);return k;}; // 1 from the side, 0 from straight behind.
 auto at=[&](float d){return P{a.r+ax*d,a.y+ay*d,a.f+az*d};};
 auto put=[&](const P& m,const float* u,float U,const float* w,float W,float x,float y,uint32_t rgb,float force){glow.push_back({m.r+u[0]*U+w[0]*W,m.y+u[1]*U+w[1]*W,m.f+u[2]*U+w[2]*W,rgb,x,y,force,112});};
 const float axis[3]={ax,ay,az},flick=1.f+.035f*std::sin(clock*71.f)+.025f*std::sin(clock*113.f);
 // The plume: soft puffs so close that they run together, drawn in at every diamond.
 {const int n=46;for(int i=0;i<n;i++){
  const float u=(i+.5f)/n,d=length*u,cell=(d-first)/gap,pinch=.5f+.5f*std::cos(6.2831853f*cell),R=wide*(1.18f-.20f*pinch+.30f*u)*flick;const P m=at(d);
  float s[3],v[3];across(m,s,v);const float t[3]={s[1]*v[2]-s[2]*v[1],s[2]*v[0]-s[0]*v[2],s[0]*v[1]-s[1]*v[0]};
  const float near=ND::sat(d/(first*.9f)),force=on*.25f*(.35f+.65f*near)*std::pow(1.f-u,.8f);const uint32_t rgb=u<.3f?0x6a86ff:0x5a78f0;
  for(const auto& q:{std::array<float,2>{-1,-1},{1,-1},{1,1},{1,1},{-1,1},{-1,-1}})put(m,s,q[0]*R,t,q[1]*R,q[0],q[1],rgb,force);}}
 // The diamonds.
 for(int k=0;k<7;k++){
  const float here=ND::sat(count-k);if(here<=.01f)break;
  const float d=first+gap*k,fade=std::pow(.80f,float(k)),beat=1.f+.06f*std::sin(clock*59.f+k*2.3f),R=wide*(.86f-.045f*k)*beat,force=on*here*fade*beat;const P m=at(d);
  const uint32_t rgb=k<2?0xffc88c:k<4?0xffb4a8:0xc4b4ff;float s[3],v[3];const float side=across(m,s,v);
  // Its outline from the side: blunt towards the nozzle, drawn out behind.
  const float head=-.20f*gap,tail=.40f*gap,tip[4][2]={{head,0},{0,R},{tail,0},{0,-R}},uv[4][2]={{-1,0},{0,1},{1,0},{0,-1}};
  for(float grow:{1.f,1.9f}){const float f=(grow>1?.36f:.92f)*force*(.35f+.65f*side);const uint32_t c=grow>1?0x7f8cff:rgb;
   for(int i=0;i<4;i++){const int j=(i+1)&3;put(m,axis,0,s,0,0,0,c,f);put(m,axis,tip[i][0]*grow,s,tip[i][1]*grow,uv[i][0]*.96f,uv[i][1]*.96f,c,f);put(m,axis,tip[j][0]*grow,s,tip[j][1]*grow,uv[j][0]*.96f,uv[j][1]*.96f,c,f);}}
  // The shock itself, a full disc across the jet: what one sees from behind.
  const P c=place(jet.r+R*.8f,jet.y,jet.f-d),e=place(jet.r,jet.y+R*.8f,jet.f-d);const float p[3]={c.r-m.r,c.y-m.y,c.f-m.f},w[3]={e.r-m.r,e.y-m.y,e.f-m.f};
  for(const auto& q:{std::array<float,2>{-1,-1},{1,-1},{1,1},{1,1},{-1,1},{-1,-1}})put(m,p,q[0],w,q[1],q[0],q[1],rgb,force*.55f*(1.f-.5f*side));
 }
}
// Two lamps under the floor that look down and ahead when it comes in to land.
inline void belly(std::vector<V>& out,const Frame3& o,const Fit& fit,float on){
 for(float s:{-1.f,1.f}){
  const float r=s*fit.half*.42f;
  tube(out,o,r,.10f,.62f,.40f,.115f,.105f,Carbon,14,0,4);tube(out,o,r,.10f,.62f,.62f,.115f,.092f,Metal,14,0,4);
  tube(out,o,r,.10f,.625f,.625f,.092f,0,on>.05f?0xfff6e2:0x59616a,14,0,on>.05f?3:4);
  block(out,o,r,.035f,.50f,.085f,.012f,.09f,on>.05f?0xfff6e2:0x59616a,on>.05f?3:4);
 }
}
// When the spoilers move, as on an airliner: both sides up to slow or to go
// down, one side up a little to roll into a turn, every one snapped wide open
// at touchdown, and stowed while it gathers speed. Picture only.
struct Spoilers {
 float left=0,right=0; // How far each side stands up, 0 to 1. Right is +r.
 float wings=0; // The wings as drawn: they stay out over the landing run, with the wheels already down.
 bool stowed=false; // Taking off again: they stay shut until the next landing.
 struct State {bool gliding,airborne,soaked,boat,gas,brake;int climb;float wing,settled,speed,slowing,steer;};
 void tick(float dt,const State& s){
  const bool ground=!s.gliding&&!s.airborne&&!s.soaked&&s.settled<8.f;
  if(!ground)stowed=false;else if(s.gas||s.climb>0)stowed=true;
  const bool landed=ground&&!stowed&&s.speed>8.f;
  // Just before the wheels touch, the game folds the wings; a real wing stays.
  if((s.gliding&&!s.soaked)||landed)wings=std::max(wings,s.wing);
  else wings=std::max(s.wing,wings-dt/.55f);
  float both=0,roll=0;
  if(landed)both=1.f;
  else if(s.gliding){
   const bool gathering=s.gas&&s.slowing<-1.5f;
   if(!gathering&&(s.brake||s.climb<0||(s.slowing>4.5f&&s.speed>6.f)))both=.65f;
   if(std::abs(s.steer)>.08f)roll=.35f*std::min(1.f,std::abs(s.steer));
  }else if(!s.boat&&!ground){
   if(s.speed>19.f&&(s.slowing>4.5f||(std::max(left,right)>.2f&&s.slowing>1.5f)))both=1.f;
  }else if(!s.boat&&s.brake&&s.speed>8.f)both=1.f;
  auto move=[&](float& v,float want){v+=(want-v)*std::min(1.f,dt*(landed?16.f:want>v?9.f:4.f));if(v<.004f)v=0;};
  move(right,std::max(both,s.steer>0?roll:0.f));move(left,std::max(both,s.steer<0?roll:0.f));
 }
 bool any()const{return left>0||right>0||wings>0;}
};
// Plates that stand up against the wind: along each wing in the air and on the
// landing run, and one across the rear deck on the road.
inline void brakes(std::vector<V>& out,const Frame3& o,const Fit& fit,float t,float left,float right){
 if(std::max(left,right)<.01f)return;
 auto plate=[&](float r0,float r1,float y0,float y1,float f0,float f1,float deep,float side,float open){
  if(open<.01f)return;const float a=1.05f*ease(open),up=std::sin(a),back=std::cos(a);
  // Hinged at the front edge; holes let the air through.
  auto at=[&](float u,float v,float off){const float r=r0+(r1-r0)*u,y=y0+(y1-y0)*u,f=f0+(f1-f0)*u;return P{r,y+up*deep*v+back*off,f-back*deep*v+up*off};};
  quad(out,o,at(0,0,.008f),at(1,0,.008f),at(1,1,.008f),at(0,1,.008f),0xd8262a,4,side);quad(out,o,at(0,1,-.008f),at(1,1,-.008f),at(1,0,-.008f),at(0,0,-.008f),Carbon,4,side);
  quad(out,o,at(0,.80f,.011f),at(1,.80f,.011f),at(1,1,.011f),at(0,1,.011f),White,4,side);
  const int holes=std::max(2,int((r1-r0)/.16f));for(int k=0;k<holes;k++){const float m=(k+.5f)/holes,w=.28f/holes;quad(out,o,at(m-w,.28f,.012f),at(m+w,.28f,.012f),at(m+w,.60f,.012f),at(m-w,.60f,.012f),0x101318,4,side);}
  for(float u:{.2f,.8f}){const P head=at(u,.6f,-.01f);P foot=at(u,0,0);foot.f-=deep*.75f;strut(out,o,{head.r*side,head.y,head.f},{foot.r*side,foot.y-.01f,foot.f},.012f,Metal,5);}
 };
 if(t>.5f){const float e1=ease(t*1.7f),e2=ease(t*1.9f-.9f),root=fit.half-.20f,in=root+.24f+1.02f*e1,end=in+.98f*e2;
  for(float s:{-1.f,1.f}){const float open=s>0?right:left;plate(root+.16f,in-.05f,.615f,.655f,-.28f,-.52f,.30f,s,open);if(e2>.8f)plate(in+.04f,end-.22f,.655f,.70f,-.52f,-.80f,.20f,s,open);}
 }else plate(-.62f,.62f,fit.deck+.005f,fit.deck+.005f,fit.tail+.62f,fit.tail+.62f,.34f,1.f,std::max(left,right));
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
