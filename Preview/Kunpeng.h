#pragma once
#include "CraftGear.h"

// 鯤鵬 T1, car 0: one sealed body for the road, the air and the water. Named
// after the fish that turns into a bird. Everything that moves is a function of
// the game's own state, so menu, mirror and road show the same car.
// r: right, y: up, f: forward, in metres; the wheels stand on y = 0.
namespace Kunpeng {
namespace WarPaint=ND::WarPaint;using ND::V;using CraftGear::P;using CraftGear::quad;using CraftGear::face;using CraftGear::ease;
using WarPaint::Frame3;using WarPaint::tube;using WarPaint::strut;using WarPaint::block;
constexpr uint32_t Paint=0xe8501c,Accent=0x14171d,Carbon=0x15181d,Skin=0x262b33,Metal=0x98a2ab,Glass=0x0e1826,Lamp=0xd8f2ff,Red=0xff1f2c;
constexpr float Front=1.43f,Rear=-1.44f,Tyre=.398f,Hub=.90f,Arch=.452f;
constexpr Frame3 Own{0,0,0,0,1};

// The body: curves across it at stations along it, nose first. Broad haunches,
// a long bonnet, a low canopy set far back, and a tail that closes like a drop.
struct Station {float f,floor,sill,wide,belt,crestR,crest,valleyR,valley,roofR,roof,top;};
constexpr Station stations[]={
 { 2.60f,.250f,.52f,.680f,.395f,.56f,.478f,.36f,.500f,.20f,.508f,.512f},
 { 2.48f,.165f,.74f,.880f,.415f,.76f,.580f,.44f,.575f,.24f,.585f,.590f},
 { 2.12f,.125f,.86f,.990f,.470f,.88f,.760f,.52f,.655f,.28f,.672f,.680f},
 { 1.43f,.118f,.90f,1.050f,.540f,.90f,.925f,.56f,.745f,.30f,.768f,.782f},
 { .85f,.118f,.87f,.980f,.550f,.84f,.850f,.58f,.785f,.34f,.825f,.840f},
 { .42f,.118f,.86f,.940f,.555f,.81f,.800f,.62f,.825f,.46f,.915f,.945f},
 {-.05f,.118f,.86f,.935f,.565f,.82f,.800f,.64f,.865f,.45f,1.075f,1.120f},
 {-.45f,.118f,.87f,.955f,.575f,.84f,.835f,.64f,.885f,.43f,1.105f,1.155f},
 {-.95f,.118f,.89f,1.020f,.595f,.88f,.915f,.62f,.890f,.38f,1.045f,1.100f},
 {-1.44f,.118f,.91f,1.075f,.605f,.91f,.965f,.58f,.875f,.30f,.955f,1.000f},
 {-1.95f,.165f,.88f,1.050f,.620f,.88f,.940f,.52f,.840f,.24f,.885f,.905f},
 {-2.28f,.265f,.82f,.985f,.630f,.82f,.890f,.47f,.815f,.20f,.840f,.848f},
 {-2.40f,.330f,.78f,.935f,.630f,.78f,.855f,.44f,.795f,.20f,.815f,.822f}};
constexpr int Stations=sizeof(stations)/sizeof(*stations);
// One value of the table at f, smooth along the car.
inline float along(float f,float Station::*m){
 int k=0;while(k<Stations-2&&f<stations[k+1].f)k++;
 const Station &a=stations[k],&b=stations[k+1],&p=stations[std::max(0,k-1)],&q=stations[std::min(Stations-1,k+2)];
 const float h=b.f-a.f,u=std::clamp((f-a.f)/h,0.f,1.f),da=(b.*m-p.*m)/std::min(-.01f,b.f-p.f)*h,db=(q.*m-a.*m)/std::min(-.01f,q.f-a.f)*h,u2=u*u,u3=u2*u;
 return (2*u3-3*u2+1)*(a.*m)+(u3-2*u2+u)*da+(3*u2-2*u3)*(b.*m)+(u3-u2)*db;
}
// t across the body: 0 middle of the floor, 1 and 2 the sill, 3 the widest line,
// 4 the crest of the wing, 5 the valley beside the canopy, 6 its edge, 7 the top.
inline P surface(float f,float t){
 using S=Station;const float fl=along(f,&S::floor),si=along(f,&S::sill);
 const float r[8]={0,si*.84f,si,along(f,&S::wide),along(f,&S::crestR),along(f,&S::valleyR),along(f,&S::roofR),0},
  y[8]={fl,fl,fl+.075f,along(f,&S::belt),along(f,&S::crest),along(f,&S::valley),along(f,&S::roof),along(f,&S::top)};
 constexpr float round[8]={0,0,0,.62f,.80f,.55f,.85f,0};
 const int k=std::clamp(int(t),0,6);const float u=std::clamp(t-k,0.f,1.f),u2=u*u,u3=u2*u;
 auto mix=[&](const float* v,bool flat){const float a=v[k],b=v[k+1],ma=round[k]*.5f*(v[k+1]-v[std::max(0,k-1)]);
  float mb=round[k+1]*.5f*(v[std::min(7,k+2)]-v[k]);if(k==6)mb=flat?0.f:b-a; // The top runs level across the middle.
  return (2*u3-3*u2+1)*a+(u3-2*u2+u)*ma+(3*u2-2*u3)*b+(u3-u2)*mb;};
 // The glass is bowed forward in the middle, like a visor.
 const float bow=t>5?.20f*std::sin((t-5)*.7854f)*std::clamp((1.3f-std::abs(f+.1f))/.5f,0.f,1.f)*std::clamp(f*2.f,-.4f,1.f):0.f;
 return {mix(r,false),mix(y,true),f+bow};
}
inline P normalAt(float f,float t){
 const int k=std::clamp(int(t),0,6);const float a=std::max(float(k),t-.04f),b=std::min(k+1.f-1e-4f,t+.04f);
 const P p=surface(f,a),q=surface(f,b),x=surface(std::min(2.60f,f+.03f),t),z=surface(std::max(-2.40f,f-.03f),t);
 const float ur=q.r-p.r,uy=q.y-p.y,uf=q.f-p.f,vr=x.r-z.r,vy=x.y-z.y,vf=x.f-z.f;P n{uy*vf-uf*vy,uf*vr-ur*vf,ur*vy-uy*vr};
 float l=1.f/std::max(1e-7f,std::sqrt(n.r*n.r+n.y*n.y+n.f*n.f));const P c=surface(f,t);if(t>=4?n.y<0:n.r*c.r+n.y*(c.y-.45f)<0)l=-l;
 return {n.r*l,n.y*l,n.f*l};
}
struct Skinned {P p,n;};
inline Skinned skin(float f,float t,float off=0){const P p=surface(f,t),n=normalAt(f,t);return {{p.r+n.r*off,p.y+n.y*off,p.f+n.f*off},n};}
inline void smooth(std::vector<V>& o,const Skinned& a,const Skinned& b,const Skinned& c,uint32_t rgb,uint32_t kind,float side){
 const Skinned *p[3]={&a,side>0?&b:&c,side>0?&c:&b};
 for(auto q:p)o.push_back({q->p.r*side,q->p.y,q->p.f,rgb,q->n.r*side,q->n.y,q->n.f,kind});
}
// A piece laid on the body: a stripe, a lamp, a grille. off: how far it stands out.
inline void patch(std::vector<V>& o,float f0,float f1,float a0,float a1,float b0,float b1,uint32_t rgb,uint32_t kind,float side,float off=.006f,int n=6,int m=2){
 for(int i=0;i<n;i++)for(int j=0;j<m;j++){
  auto at=[&](int I,int J){const float u=float(I)/n,v=float(J)/m;return skin(f0+(f1-f0)*u,(a0+(b0-a0)*u)*(1-v)+(a1+(b1-a1)*u)*v,off);};
  const auto a=at(i,j),b=at(i,j+1),c=at(i+1,j+1),d=at(i+1,j);smooth(o,a,b,c,rgb,kind,side);smooth(o,a,c,d,rgb,kind,side);
 }
}
struct Well {uint32_t at;float deep;}; // A vertex of a wheel arch and how far it lies inside the skin.
struct Mesh {
 std::vector<V> body,wheel;std::vector<Well> wells;
 Mesh(){body.reserve(60000);shell();trim();makeWheel();}
 void shell(){
  // Rows along the car, close together where the glass begins and ends.
  std::vector<float> rows;for(float f=2.60f;f>-2.40f;f-=.065f)rows.push_back(f);rows.push_back(-2.40f);
  for(float cut:{.50f,-.40f,-.47f,-1.06f}){size_t best=0;for(size_t i=0;i<rows.size();i++)if(std::abs(rows[i]-cut)<std::abs(rows[best]-cut))best=i;rows[best]=cut;}
  constexpr int per[7]={2,1,7,5,4,3,4};std::vector<float> cols;for(int k=0;k<7;k++)for(int i=0;i<per[k];i++)cols.push_back(k+float(i)/per[k]);cols.push_back(7.f);
  const int R=int(rows.size()),C=int(cols.size());
  struct Node {Skinned s;float d;bool in;};std::vector<Node> grid(size_t(R)*C);
  for(int i=0;i<R;i++)for(int j=0;j<C;j++){
   auto& n=grid[size_t(i)*C+j];n.s=skin(rows[i],cols[j]);const float z=n.s.p.f>0?Front:Rear,df=n.s.p.f-z,dy=n.s.p.y-Tyre;n.d=std::hypot(df,dy);
   n.in=cols[j]>=1.f&&cols[j]<3.95f&&n.s.p.r>.6f&&n.d<Arch;
   // Points next to the edge of the arch are drawn onto it: the opening is round.
   if(cols[j]>=1.f&&cols[j]<3.95f&&n.s.p.r>.6f&&std::abs(n.d-Arch)<.030f){const float k=Arch/std::max(.01f,n.d);n.s.p.f=z+df*k;n.s.p.y=std::max(.05f,Tyre+dy*k);n.in=false;n.d=Arch;}
  }
  for(float side:{-1.f,1.f})for(int i=0;i+1<R;i++)for(int j=0;j+1<C;j++){
   const Node* q[4]={&grid[size_t(i)*C+j],&grid[size_t(i)*C+j+1],&grid[size_t(i+1)*C+j+1],&grid[size_t(i+1)*C+j]};
   const float t=.5f*(cols[j]+cols[j+1]),f=.5f*(rows[i]+rows[i+1]);
   const bool canopy=f<.50f&&f>-1.06f,hoop=f<-.40f&&f>-.47f,window=canopy&&!hoop&&t>5.15f;
   const uint32_t rgb=window?Glass:canopy&&t>5.15f?Carbon:t<2?Carbon:t<2.45f?Skin:Paint,kind=window?5u:t<1?6u:t<2.45f||(canopy&&t>5.15f)?4u:7u;
   for(int h:{0,1}){
    const Node *a=q[0],*b=q[h?2:1],*c=q[h?3:2];const size_t from=body.size();smooth(body,a->s,b->s,c->s,rgb,kind,side);
    const Node* in[3]={a,side>0?b:c,side>0?c:b};if(!(a->in||b->in||c->in))continue;
    for(int k=0;k<3;k++){const bool deep=in[k]->in;wells.push_back({uint32_t(from+k),deep?.34f:0.f});}
   }
  }
  // Closed at both ends.
  for(float side:{-1.f,1.f})for(int i:{0,R-1})for(int j=0;j+1<C;j++){
   const P a=grid[size_t(i)*C+j].s.p,b=grid[size_t(i)*C+j+1].s.p,c{0,.5f*(grid[size_t(i)*C].s.p.y+grid[size_t(i)*C+C-1].s.p.y),rows[i]};
   if((i==0)==(side>0))face(body,Own,{a.r*side,a.y,a.f},{b.r*side,b.y,b.f},c,Carbon,4);else face(body,Own,{b.r*side,b.y,b.f},{a.r*side,a.y,a.f},c,Carbon,4);
  }
 }
 void trim(){
  auto& o=body;
  for(float s:{-1.f,1.f}){
   // Twin stripes from nose to tail, over the glass's dark hoop only.
   patch(o,2.56f,.54f,6.34f,6.80f,6.30f,6.80f,Accent,7,s,.005f,26,2);patch(o,-1.08f,-2.36f,6.34f,6.80f,6.20f,6.80f,Accent,7,s,.005f,16,2);
   // Lamps: a thin blade that wraps the corner over a dark socket with three cells.
   patch(o,2.545f,2.30f,3.20f,4.25f,3.15f,3.95f,Carbon,4,s,.004f,5,5);patch(o,2.53f,2.19f,4.02f,4.20f,3.90f,4.02f,Lamp,3,s,.011f,8,1);
   for(int k=0;k<3;k++)patch(o,2.50f-.055f*k,2.462f-.055f*k,3.38f,3.80f,3.38f,3.78f,Lamp,3,s,.010f,1,2);
   // Bonnet vents, the gill behind the front wheel, the shut lines of door and bay.
   for(int k=0;k<4;k++)patch(o,1.42f-.11f*k,1.365f-.11f*k,5.12f,5.80f,5.10f,5.78f,Carbon,4,s,.006f,1,3);
   for(int k=0;k<3;k++)patch(o,.88f-.085f*k,.835f-.085f*k,2.62f,3.55f,2.62f,3.55f,Carbon,4,s,.006f,1,4);
   patch(o,.60f,.588f,2.5f,5.1f,2.5f,5.1f,Carbon,4,s,.003f,1,14);patch(o,-.66f,-.672f,3.0f,5.1f,3.0f,5.1f,Carbon,4,s,.003f,1,12);
   patch(o,.60f,-.66f,2.49f,2.53f,2.49f,2.53f,Carbon,4,s,.003f,14,1);
   patch(o,.20f,-.02f,3.55f,3.68f,3.55f,3.68f,Metal,4,s,.010f,3,1); // The handle.
   // The line at the waist, rising to the haunch.
   patch(o,1.00f,-.95f,2.94f,3.0f,3.06f,3.16f,Accent,4,s,.005f,18,1);
   // The sill: a blade that stands out, and the skirt that seals the fan's chamber.
   for(int k=0;k<12;k++){const float a=.92f-.155f*k,b=a-.155f;const P p=surface(a,2),q=surface(b,2);
    quad(o,Own,{p.r-.02f,p.y+.02f,a},{q.r-.02f,q.y+.02f,b},{q.r+.085f,q.y-.030f,b},{p.r+.085f,p.y-.030f,a},Carbon,4,s);quad(o,Own,{p.r+.085f,p.y-.045f,a},{q.r+.085f,q.y-.045f,b},{q.r-.02f,q.y-.09f,b},{p.r-.02f,p.y-.09f,a},Carbon,4,s);
    quad(o,Own,{p.r+.085f,p.y-.030f,a},{q.r+.085f,q.y-.030f,b},{q.r+.085f,q.y-.045f,b},{p.r+.085f,p.y-.045f,a},Paint,7,s);}
   // Splitter and the mouth: one wide slot with a bar, and a duct at each corner.
   quad(o,Own,{0,.150f,2.62f},{0,.170f,2.20f},{.90f,.170f,2.05f},{.76f,.150f,2.47f},Carbon,4,s);quad(o,Own,{.76f,.128f,2.47f},{.90f,.110f,2.05f},{0,.110f,2.20f},{0,.128f,2.62f},Carbon,4,s);quad(o,Own,{0,.128f,2.62f},{0,.150f,2.62f},{.76f,.150f,2.47f},{.76f,.128f,2.47f},Paint,7,s);
   quad(o,Own,{0,.285f,2.612f},{0,.430f,2.612f},{.50f,.415f,2.607f},{.46f,.290f,2.607f},0x07090c,6,s);
   for(int k=0;k<9;k++)block(o,Own,s*(.05f+.05f*k),.355f,2.612f,.008f,.13f,.02f,Skin,4);
   block(o,Own,s*.245f,.362f,2.625f,.49f,.012f,.014f,Lamp,3);
   patch(o,2.555f,2.36f,2.20f,2.95f,2.25f,2.90f,0x07090c,6,s,.006f,4,3);
   // Mirrors are two slim stalks with a camera.
   strut(o,Own,{s*.86f,.80f,.36f},{s*1.035f,.905f,.30f},.016f,Carbon,6);block(o,Own,s*1.055f,.912f,.29f,.055f,.042f,.15f,Paint,7);block(o,Own,s*1.055f,.912f,.212f,.040f,.030f,.008f,Glass,5);
   // The tail: one dark panel, a light that runs right across and folds down at
   // the corners, and the diffuser with its strakes.
   const float B=-2.405f;
   quad(o,Own,{0,.34f,B},{.76f,.35f,B},{.82f,.77f,B},{0,.785f,B},Carbon,4,s);
   quad(o,Own,{0,.742f,B-.012f},{.80f,.742f,B-.010f},{.80f,.768f,B-.010f},{0,.768f,B-.012f},Red,3,s);
   quad(o,Own,{.772f,.56f,B-.010f},{.802f,.56f,B-.010f},{.80f,.768f,B-.010f},{.770f,.768f,B-.010f},Red,3,s);
   for(int k=0;k<4;k++)quad(o,Own,{.50f+.062f*k,.60f,B-.009f},{.535f+.062f*k,.60f,B-.009f},{.545f+.062f*k,.71f,B-.009f},{.51f+.062f*k,.71f,B-.009f},k==3?0xffa23au:Red,3,s);
   quad(o,Own,{0,.10f,-1.70f},{.80f,.10f,-1.70f},{.80f,.335f,B-.03f},{0,.335f,B-.03f},Carbon,4,-s);quad(o,Own,{0,.11f,-1.70f},{.80f,.11f,-1.70f},{.80f,.350f,B-.03f},{0,.350f,B-.03f},Carbon,4,s);
   for(int k=0;k<4;k++)block(o,Own,s*(.20f+.17f*k),.235f,-2.25f,.014f,.14f,.34f,Skin,4);
   // The lip of the arch hides the seam and carries the muscle of the car.
   for(float z:{Front,Rear}){constexpr int n=26;const float a0=-.30f,a1=3.1416f+.30f;
    auto rim=[&](int i,float R,float up){const float a=a0+(a1-a0)*i/n;const float f=z+R*std::cos(a),y=std::max(.10f,Tyre+R*std::sin(a));
     float best=1e9f,r=1.f;for(float t=2.f;t<=3.96f;t+=.02f){const P p=surface(f,t);const float d=std::abs(p.y-y);if(d<best){best=d;r=p.r;}}return P{r+up,y,f};};
    for(int i=0;i<n;i++){const P a=rim(i,Arch-.012f,.016f),b=rim(i+1,Arch-.012f,.016f),c=rim(i+1,Arch+.036f,.004f),d=rim(i,Arch+.036f,.004f);P e=a,g=b;e.r-=.10f;g.r-=.10f;
     quad(lips,Own,a,d,c,b,Skin,4,s);quad(lips,Own,a,b,g,e,Carbon,4,s);}}
  }
  // Third brake light and the spine behind the canopy.
  block(o,Own,0,.838f,-2.385f,.30f,.014f,.03f,Red,3);
 }
 std::vector<V> lips; // Gone when the bays are shut.
 void makeWheel(){ // About its own axle, outer side towards +r.
  constexpr int n=32;auto at=[](float r,float R,float a){return P{r,R*std::cos(a),R*std::sin(a)};};
  auto ring=[&](float r0,float R0,float r1,float R1,uint32_t rgb,uint32_t kind){for(int i=0;i<n;i++){const float a=6.2831853f*i/n,b=6.2831853f*(i+1)/n;quad(wheel,Own,at(r0,R0,a),at(r1,R1,a),at(r1,R1,b),at(r0,R0,b),rgb,kind);}};
  ring(-.155f,Tyre-.02f,-.125f,Tyre,0x0d0f13,6);ring(-.125f,Tyre,.115f,Tyre,0x101318,6);ring(.115f,Tyre,.145f,Tyre-.028f,0x0d0f13,6);ring(.145f,Tyre-.028f,.138f,.302f,0x15181d,6);
  ring(.138f,.302f,.150f,.290f,Paint,4);ring(.150f,.290f,.120f,.272f,Metal,4);ring(.120f,.272f,-.05f,.262f,0x1a1e24,4);ring(-.05f,.262f,-.05f,0,0x0b0d11,4);
  ring(.02f,.205f,.02f,.07f,0x6d747c,4); // The disc.
  for(int k=0;k<10;k++){const float a=.62832f*k+(k&1?.11f:-.11f)*1.15f;auto sp=[&](float R,float w,float r){return P{r,R*std::cos(a)-w*std::sin(a),R*std::sin(a)+w*std::cos(a)};};
   quad(wheel,Own,sp(.05f,-.030f,.085f),sp(.283f,-.016f,.128f),sp(.283f,.016f,.128f),sp(.05f,.030f,.085f),Skin,4);
   quad(wheel,Own,sp(.05f,.030f,.085f),sp(.283f,.016f,.128f),sp(.283f,.022f,.085f),sp(.05f,.036f,.045f),Carbon,4);quad(wheel,Own,sp(.05f,-.036f,.045f),sp(.283f,-.022f,.085f),sp(.283f,-.016f,.128f),sp(.05f,-.030f,.085f),Carbon,4);}
  tube(wheel,Own,0,0,0,0,0,0,Carbon,3);wheel.resize(wheel.size()-18*0);
  for(int i=0;i<12;i++){const float a=.523599f*i,b=a+.523599f;face(wheel,Own,at(.100f,.058f,a),at(.100f,.058f,b),{.112f,0,0},Paint,4);quad(wheel,Own,at(.06f,.062f,a),at(.100f,.058f,a),at(.100f,.058f,b),at(.06f,.062f,b),Metal,4);}
 }
};
inline const Mesh& mesh(){static const Mesh m;return m;}

// How everything stands right now.
struct Pose {
 float wing=0,sweep=0,hull=0,bubble=0,tail=0,fan=0,fold=0,steer=0,thrust=0,clock=0,lift=0;
 explicit Pose(const ND::Game& g){
  wing=g.wing;sweep=g.sweep;hull=g.hull;bubble=g.bubble;fold=g.fold();steer=g.body.input;clock=g.clock;
  const float v=std::abs(g.speed);
  // The tail plane presses the car down on the road, stands up against the wind
  // to brake, lifts it into the air, and lies flat in the water.
  tail=-.10f-.16f*ND::sat(v/80.f);tail+=(.30f*(1.f-sweep)-.02f-tail)*ease(wing);tail*=1.f-ease(hull);
  fan=(1.f-wing)*(1.f-hull);thrust=g.throttle||g.boosting?1.f:.25f;
  lift=-hull*(.33f-.20f*bubble); // It swims as deep as its waterline, and rises in its bubble.
 }
};
inline P nozzleEnd(const Pose& p){const float a=p.steer*.22f*(p.wing),b=.16f*p.wing*(1.f-p.sweep);return {-.30f*std::sin(a),.57f-.30f*std::sin(b)*.5f,-2.72f};}
// The wing: a blade along the shoulder on the road, straight and wide to take
// off, a delta when it is fast.
inline void wings(std::vector<V>& o,const Pose& p){
 const float out=ease(p.wing),swept=p.sweep*out;
 for(float s:{-1.f,1.f}){
  // Along the span and along the chord, from folded to spread.
  const float A=1.5708f*(1.f-out)+(.10f+.92f*swept)*out,roll=1.5708f*(1.f-ease(std::min(1.f,p.wing*1.35f)));
  const float span=1.36f+.88f*out-.10f*swept,r0=.70f+.16f*out,y0=1.015f-.300f*out,f0=-.72f+(1.22f+.35f*swept)*out;
  const float root=.20f+(1.10f+1.05f*swept)*out,tip=.13f+(.42f-.16f*swept)*out,thick=.016f+.050f*out,flap=(-s*p.steer*.16f+.10f*(1.f-p.sweep)*(p.wing))*out;
  struct Rib {P at;float chord,thick;};constexpr int n=8;Rib rib[n+1];
  for(int i=0;i<=n;i++){const float u=float(i)/n,d=span*u;rib[i]={{r0+d*std::cos(A),y0+.07f*u*u*out-.10f*u*(1.f-out),f0-d*std::sin(A)},root+(tip-root)*(u<.25f&&swept>0?u*(1.f+.0f):u),thick*(1.f-.62f*u)};}
  constexpr float at[]={0,.08f,.34f,.74f,1.f},hi[]={0,.62f,1.f,.48f,.04f},lo[]={0,-.42f,-.50f,-.26f,-.04f};const float cr=std::cos(roll),sr=std::sin(roll);
  auto pt=[&](const Rib& q,int i,const float* h){const float c=q.chord*at[i],t=q.thick*h[i],dip=i==4?flap*q.chord:0.f;return P{q.at.r+t*sr,q.at.y-c*sr+t*cr-dip*cr,q.at.f-c*cr};};
  for(int k=0;k<n;k++)for(int i=0;i<4;i++){const Rib &a=rib[k],&b=rib[k+1];
   const uint32_t top=i==0?Metal:i==3?Carbon:k==n-2?Accent:Paint,under=i==0?Metal:Skin;
   quad(o,Own,pt(a,i,hi),pt(b,i,hi),pt(b,i+1,hi),pt(a,i+1,hi),top,i==3||top==Metal?4:7,s);quad(o,Own,pt(a,i+1,lo),pt(b,i+1,lo),pt(b,i,lo),pt(a,i,lo),under,4,s);}
  // The tip: closed, with a small fin and the light, port red and starboard green.
  const Rib& e=rib[n];for(int i=0;i<4;i++)quad(o,Own,pt(e,i,lo),pt(e,i+1,lo),pt(e,i+1,hi),pt(e,i,hi),Accent,4,s);
  if(out>.5f){const float h=.24f*(out*2-1);const P a=pt(e,1,hi),b=pt(e,4,hi);for(float w:{1.f,-1.f})if(w>0)quad(o,Own,a,b,{b.r+.07f,b.y+h,b.f-.10f},{a.r+.07f,a.y+h,b.f+.08f},Paint,7,s);else quad(o,Own,{a.r+.055f,a.y+h,b.f+.08f},{b.r+.055f,b.y+h,b.f-.10f},{b.r-.014f,b.y,b.f},{a.r-.014f,a.y,a.f},Paint,7,s);
   block(o,Own,s*(e.at.r+.01f),e.at.y+.015f,e.at.f-.03f,.05f,.035f,.09f,s<0?0xff2a1e:0x27ff6a,3);if(std::fmod(p.clock,1.1f)<.09f)block(o,Own,s*(b.r+.06f),b.y+h,b.f-.08f,.04f,.04f,.05f,0xffffff,3);}
 }
}
inline void rest(std::vector<V>& o,const Pose& p){
 const float in=ease(p.hull),out=ease(p.wing);
 for(float s:{-1.f,1.f}){
  // Fins that carry the tail plane; higher in the air, low in the water.
  const float h=(.27f+.16f*out)*(1.f-.80f*in),r=.70f,y=.86f,lean=.05f+.10f*out;
  auto fin=[&](float w){return std::array<P,4>{P{r+w,y,-1.72f},P{r+w*.7f+lean,y+h,-2.14f},P{r+w*.7f+lean,y+h,-2.46f},P{r+w,y-.02f,-2.30f}};};
  const auto a=fin(.020f),b=fin(-.020f);quad(o,Own,a[0],a[3],a[2],a[1],Paint,7,s);quad(o,Own,b[1],b[2],b[3],b[0],Paint,7,s);quad(o,Own,b[0],a[0],a[1],b[1],Metal,4,s);quad(o,Own,b[1],a[1],a[2],b[2],Carbon,4,s);quad(o,Own,b[2],a[2],a[3],b[3],Carbon,4,s);
  // Its plane, hinged between them.
  const float w=1.02f-.10f*out,c=std::cos(p.tail),n=std::sin(p.tail),Y=y+h+.012f,F=-2.29f;auto at=[&](float R,float d,float t){return P{R,Y+d*n+t*c+.04f*(R/w)*(R/w)*0.f,F+d*c-t*n};};
  constexpr float d[]={.19f,.10f,-.06f,-.19f},hi[]={0,.022f,.020f,.003f},lo[]={0,-.016f,-.014f,-.003f};
  for(int i=0;i<3;i++){quad(o,Own,at(0,d[i],hi[i]),at(w,d[i],hi[i]),at(w,d[i+1],hi[i+1]),at(0,d[i+1],hi[i+1]),i==0?Paint:Carbon,i==0?7:4,s);quad(o,Own,at(0,d[i+1],lo[i+1]),at(w,d[i+1],lo[i+1]),at(w,d[i],lo[i]),at(0,d[i],lo[i]),Carbon,4,s);}
  quad(o,Own,at(w,.20f,-.07f),at(w,-.21f,-.07f),at(w,-.21f,.055f),at(w,.20f,.040f),Paint,7,s);quad(o,Own,at(w-.016f,.20f,.040f),at(w-.016f,-.21f,.055f),at(w-.016f,-.21f,-.07f),at(w-.016f,.20f,-.07f),Carbon,4,s);
  // The fans that hold it down on the road: ducts in the rear deck.
  {const P q=surface(-1.76f,5.10f);const float R=.155f,Yf=q.y+.030f,r_=q.r-.01f,turn=p.clock*(6.f+30.f*p.fan)*s;auto c_=[&](float a,float k,float e){return P{r_+k*std::cos(a),Yf+e,-1.76f+k*std::sin(a)};};
   for(int i=0;i<20;i++){const float u=.314159f*i,v=u+.314159f;quad(o,Own,c_(u,R+.026f,-.06f),c_(u,R+.018f,.006f),c_(v,R+.018f,.006f),c_(v,R+.026f,-.06f),Skin,4,s);quad(o,Own,c_(u,R+.018f,.006f),c_(u,R,.004f),c_(v,R,.004f),c_(v,R+.018f,.006f),Metal,4,s);
    face(o,Own,{s*c_(u,R,.0f).r,Yf-.012f,c_(u,R,0).f},{s*c_(v,R,.0f).r,Yf-.012f,c_(v,R,0).f},{s*r_,Yf-.012f,-1.76f},0x05070a,6);
    face(o,Own,{s*c_(v,R,.0f).r,Yf-.012f,c_(v,R,0).f},{s*c_(u,R,.0f).r,Yf-.012f,c_(u,R,0).f},{s*r_,Yf-.012f,-1.76f},0x05070a,6);}
   if(p.fan>.05f)for(int k=0;k<9;k++){const float u=.69813f*k+turn;quad(o,Own,c_(u,.03f,-.002f),c_(u+.10f,R-.01f,-.008f),c_(u+.42f,R-.01f,.000f),c_(u+.55f,.03f,.000f),0x59626b,4,s);quad(o,Own,c_(u+.55f,.03f,.000f),c_(u+.42f,R-.01f,.000f),c_(u+.10f,R-.01f,-.008f),c_(u,.03f,-.002f),0x59626b,4,s);}
   // Lids slide over them for flight and water.
   const float shut=1.f-p.fan;if(shut>.02f){const float e=-R+2*R*shut;for(int i=0;i<12;i++){const float f0=-R+(e+R)*i/12,f1=-R+(e+R)*(i+1)/12,w0=std::sqrt(std::max(0.f,R*R-f0*f0)),w1=std::sqrt(std::max(0.f,R*R-f1*f1));quad(o,Own,{r_-w1,Yf+.010f,-1.76f+f1},{r_+w1,Yf+.010f,-1.76f+f1},{r_+w0,Yf+.010f,-1.76f+f0},{r_-w0,Yf+.010f,-1.76f+f0},Paint,7,s);}}
  }
  // The air intake in the haunch, and the shutter that seals it in the water.
  patch(o,-.70f,-.98f,3.22f,4.02f,3.32f,3.94f,0x05070a,6,s,.007f,5,4);for(int k=0;k<3;k++)patch(o,-.71f,-.97f,3.40f+.18f*k,3.44f+.18f*k,3.44f+.16f*k,3.48f+.16f*k,Metal,4,s,.014f,5,1);
  if(in>.02f)patch(o,-.69f,-.69f-.30f*in,3.20f,4.04f,3.20f+.11f*in,4.04f-.09f*in,Paint,7,s,.020f,6,4);
  // What is left of the wings in the water: two small foils that steer.
  if(in>.02f){const float L=in*(1.f-.45f*p.bubble),t=.30f*s*p.steer;const P a{.84f,.30f,.05f},b{.84f+.52f*L,.30f-.30f*L,-.28f};const float ca=.62f,cb=.26f;
   auto at=[&](P q,float c,float k,float th){return P{q.r,q.y+th+(k-.4f)*c*t,q.f-c*k};};
   for(int i=0;i<2;i++){const float u=i*.5f,v=u+.5f,hu=i?.030f:0.f,hv=i?0.f:.030f;quad(o,Own,at(a,ca,u,hu),at(b,cb,u,hu*.5f),at(b,cb,v,hv*.5f),at(a,ca,v,hv),i?Paint:Metal,i?7:4,s);quad(o,Own,at(a,ca,v,-hv),at(b,cb,v,-hv*.5f),at(b,cb,u,-hu*.5f),at(a,ca,u,-hu),Skin,4,s);}}
 }
 // The jet: petals around one big nozzle that swings with the wheel. In the
 // water it closes to a small ring, and the pump below it takes over.
 {const P e=nozzleEnd(p);const float open=1.f-.62f*in,hot=p.thrust*(1.f-in);constexpr int n=18;auto at=[&](float u,float a,float R){const float R_=R*(1.f);return P{e.r*u+R_*1.18f*std::cos(a),.57f+(e.y-.57f)*u+R_*std::sin(a)*.92f,-2.38f+(e.f+2.38f)*u};};
  for(int i=0;i<n;i++){const float a=6.2831853f*i/n,b=6.2831853f*(i+1)/n,g=.018f;
   auto both=[&](P q,P w,P c,P d,uint32_t rgb,uint32_t kind){quad(o,Own,q,w,c,d,rgb,kind);};
   both(at(0,b,.262f),at(0,a,.262f),at(.55f,a,.258f),at(.55f,b,.258f),Carbon,4);both(at(.55f,b-g,.256f),at(.55f,a+g,.256f),at(1,a+g,.205f*open),at(1,b-g,.205f*open),Metal,4);
   both(at(1,b,.205f*open),at(1,a,.205f*open),at(1,a,.185f*open),at(1,b,.185f*open),Skin,4);both(at(1,b,.185f*open),at(1,a,.185f*open),at(.35f,a,.17f*open),at(.35f,b,.17f*open),hot>.5f?0x5a2a18:0x15100e,4);
   const P m=at(.40f,0,0);face(o,Own,at(.40f,b,.17f*open),at(.40f,a,.17f*open),m,hot>.5f?0xffb070:hot>.05f?0x8a3a1c:0x0b0c0f,hot>.5f?3:6);}
  tube(o,Own,0,.245f,-2.30f,-2.30f-.22f*in-.02f,.115f,.095f,Metal,18,0,4);tube(o,Own,0,.245f,-2.32f-.22f*in,-2.32f-.22f*in,.095f,.070f,Skin,18,0,4);tube(o,Own,0,.245f,-2.31f-.22f*in,-2.31f-.22f*in,.072f,0,in>.3f?0x5fe4ff:0x0b0d10,18,0,in>.3f?3:4);}
 // The cavitator: a rod with a disc that comes out of the nose and parts the water.
 if(in>.02f){const float L=.10f+.62f*in*(.45f+.55f*p.bubble);tube(o,Own,0,.36f,2.58f,2.60f+L,.055f,.038f,Metal,14,0,4);tube(o,Own,0,.36f,2.60f+L,2.64f+L,.045f,.125f,Skin,20,0,4);tube(o,Own,0,.36f,2.64f+L,2.66f+L,.125f,.120f,Metal,20,0,4);tube(o,Own,0,.36f,2.66f+L,2.66f+L,.120f,.0f,p.bubble>.1f?0x9feaff:0x3a424b,20,0,p.bubble>.1f?3:4);}
}
inline void car(const ND::Game& g,std::vector<V>& out){
 const auto& m=mesh();const Pose p(g);std::vector<V> moving;moving.reserve(14000);wings(moving,p);rest(moving,p);
 const float a=g.angle+g.slip,sn=std::sin(a),cs=std::cos(a),ct=std::cos(g.lean),st=std::sin(g.lean);
 auto push=[&](V v,bool roll){
  if(roll){const float y=v.y-.52f,x=v.x,n=v.nx;v.x=ct*x-st*y;v.y=.52f+st*x+ct*y-g.dive*v.z;v.nx=ct*n-st*v.ny;v.ny=st*n+ct*v.ny;}
  v.y+=p.lift;out.push_back({g.x+cs*v.x+sn*v.z,v.y,g.z+cs*v.z-sn*v.x,v.rgb,cs*v.nx+sn*v.nz,v.ny,cs*v.nz-sn*v.nx,v.kind});
 };
 // Panels slide shut over the wheel bays once the wheels are in.
 const float shut=ease((p.fold-.55f)/.45f);size_t w=0;
 for(size_t i=0;i<m.body.size();i++){
  V v=m.body[i];
  if(w<m.wells.size()&&m.wells[w].at==i){
   const size_t tri=w-w%3;if(shut<.999f){const float k=m.wells[w].deep*(1.f-shut);v.x-=std::copysign(k,v.x);if(shut<.5f){v.rgb=0x08090c;v.kind=6;v.ny=std::abs(v.ny)*.3f;}}(void)tri;w++;
  }
  push(v,true);
 }
 if(shut<.5f)for(const V& v:m.lips)push(v,true);
 for(const V& v:moving)push(v,true);
 if(shut<.999f){const float phase=g.meters/Tyre,cw=std::cos(phase),sw=std::sin(phase);
  for(float s:{-1.f,1.f})for(float z:{Front,Rear}){const float lock=z>0?g.wheels:0.f,cl=std::cos(lock),sl=std::sin(lock);
   for(size_t i=0;i<m.wheel.size();i++){V v=m.wheel[s>0?i:i-i%3+2-i%3];v.x*=s;v.nx*=s;
    const float y=v.y*cw-v.z*sw,f=v.y*sw+v.z*cw,ny=v.ny*cw-v.nz*sw,nf=v.ny*sw+v.nz*cw,x=v.x,nx=v.nx;
    v.x=s*Hub+x*cl+f*sl;v.z=z+f*cl-x*sl;v.nx=nx*cl+nf*sl;v.nz=nf*cl-nx*sl;v.y=Tyre+y;v.ny=ny;
    ND::Game::tuck(p.fold,s*Hub,Tyre,v.x,v.y,v.nx,v.ny);push(v,false);}}
 }
 if(!g.boosting||p.hull>.3f||p.wing>.3f)return;
 const P e=nozzleEnd(p);const float len=1.05f+.20f*std::sin(g.clock*43.f);
 for(int i=0;i<8;i++){const float b=i*.785398f,n=b+.785398f;for(float k:{b,n})push({e.r+.13f*std::cos(k),e.y+.13f*std::sin(k),e.f+.03f,ND::ice,0,0,-1,3},true);push({e.r,e.y+.02f,e.f-len,ND::ice,0,0,-1,3},true);}
}
}
