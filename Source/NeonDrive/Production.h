#pragma once
#include "RoadSim.h"
#include "DriveVertex.h"
#include <array>
#include <iterator>

// Original game geometry. Body sections, glazing boundaries and trim are
// hand-shaped, with an independent set of dimensions for each variant.
// Coordinates in metres, local +Z forward, positive X passenger side.
namespace ProductionDetail {
using ND::V;
constexpr uint32_t black=0x0a0e15,carbon=0x181e2a,glass=0x102039;
constexpr uint32_t alloy=0xa6b3bf,red=0xff1221,led=0xd3faff,orange=0xff5817;
constexpr float pi=3.141592653589793f;
struct P {
 float x,y,z;
 P operator+(P v)const{return {x+v.x,y+v.y,z+v.z};}
 P operator-(P v)const{return {x-v.x,y-v.y,z-v.z};}
 P operator*(float k)const{return {x*k,y*k,z*k};}
};
inline P cross(P u,P v){return {u.y*v.z-u.z*v.y,u.z*v.x-u.x*v.z,u.x*v.y-u.y*v.x};}
inline P unit(P v){
 float l=v.x*v.x+v.y*v.y+v.z*v.z;return l<1.e-15f?P{0,0,0}:v*(1.f/std::sqrt(l));
}
inline P lerp(P a,P b,float t){return a+(b-a)*t;}
struct Dimensions {
 float length,width,height,wheelbase,rearAxle,rearRadius,frontRadius,tyreR,tyreF,clearance;
 uint32_t body,rim,accent;
};
// Physical envelopes without mirrors. Tyre radii include the sidewall.
constexpr Dimensions catalogue[]={
 {3.915f,1.735f,1.245f,2.310f,-1.151f,.30815f,.30815f,.205f,.205f,.136f,0xd2162d,0x5a6572,0xead5b0},
 {4.379f,1.854f,1.292f,2.470f,-1.257f,.33755f,.33055f,.275f,.255f,.118f,0xffc717,0xbec5cb,0x181b21},
 {4.572f,1.900f,1.322f,2.457f,-1.241f,.3672f,.35025f,.335f,.275f,.094f,0xf3f4f2,0xc8252c,0xe6242e},
 {4.549f,1.945f,1.220f,2.620f,-1.361f,.3455f,.3275f,.305f,.245f,.089f,0x1587dc,0x343e51,orange}
};
// z, body half-width ratio, shoulder height, crown, canopy half-width ratio.
struct Key {float z,w,h,c,t;};
struct Wheel {size_t first,last;float z,r;};
struct Pipe {float x,y,z,r;};
struct Model {
 int id;
 Dimensions spec;
 float half,w;
 uint32_t paint;
 std::vector<Key> keys;
 std::vector<V> mesh;
 Wheel wheels[4]{};
 Pipe pipes[2]{};
 int pipeCount=0;
 float rearPane,roofBack,roofFront,screenEnd;
 explicit Model(int n):id(n),spec(catalogue[n-12]),half(spec.length*.5f),w(spec.width*.5f),paint(spec.body){
  mesh.reserve(30000);
  profile();shell();ends();details();seams();
  if(id==12)cockpit();
  if(id==14||id==15)aero();
  for(int i=0;i<4;i++)wheel(i);
  smoothSurface();
 }
 // Join only matching surface finishes. Vertices coincident with a crease,
 // window edge or grille retain their own face normal. Weight by the corner
 // angle so a long diagonal through a quad cannot add a false highlight.
 void smoothSurface(){
  struct Index {size_t i;float angle;std::array<int,5> key;};
  std::vector<Index> order;order.reserve(mesh.size());
  for(size_t i=0;i<mesh.size();i++){
   auto& v=mesh[i];
   if(v.kind!=4&&v.kind!=5&&v.kind!=7)continue;
   size_t base=i-i%3;
   auto edge=[&](int k){auto& q=mesh[base+(i+k)%3];return unit({q.x-v.x,q.y-v.y,q.z-v.z});};
   P a=edge(1),b=edge(2);
   float t=std::acos(std::clamp(a.x*b.x+a.y*b.y+a.z*b.z,-1.f,1.f));
   order.push_back({i,t,{int(v.rgb),int(v.kind),int(std::round(v.x*20000)),int(std::round(v.y*20000)),int(std::round(v.z*20000))}});
  }
  std::sort(order.begin(),order.end(),[](const Index& a,const Index& b){return a.key<b.key;});
  std::vector<P> normals;
  for(size_t i=0;i<order.size();){
   size_t stop=i+1;
   while(stop<order.size()&&order[stop].key==order[i].key)++stop;
   normals.clear();
   for(size_t j=i;j<stop;j++){
    const auto& p=mesh[order[j].i];P n{};
    for(size_t k=i;k<stop;k++){
     const auto& q=mesh[order[k].i];
     if(p.nx*q.nx+p.ny*q.ny+p.nz*q.nz>.594f)n=n+P{q.nx,q.ny,q.nz}*order[k].angle;
    }
    normals.push_back(unit(n));
   }
   for(size_t j=i;j<stop;j++){
    auto& p=mesh[order[j].i];auto n=normals[j-i];
    if(n.x||n.y||n.z){p.nx=n.x;p.ny=n.y;p.nz=n.z;}
   }
   i=stop;
  }
 }
 void profile(){
  if(id==12){
   // Open tub, high wheel haunches, low scuttle and wraparound windshield.
   rearPane=-1.019f;roofBack=-.805f;roofFront=.116f;screenEnd=.654f;
   keys={
    {-half,.919f,.691f,.793f,.619f},{-1.735f,.963f,.774f,.815f,.651f},
    {-1.353f,.997f,.829f,.836f,.755f},{-1.15f,1,.837f,.829f,.762f},
    {rearPane,.985f,.812f,.819f,.759f},{-.56f,.96f,.759f,.769f,.761f},
    {-.085f,.957f,.733f,.75f,.785f},{roofFront,.96f,.747f,1.219f,.67f},
    {.245f,.964f,.757f,1.151f,.689f},{screenEnd,.98f,.78f,.785f,.803f},
    {1.13f,.991f,.791f,.711f,.719f},{1.483f,.972f,.742f,.651f,.638f},
    {1.788f,.934f,.589f,.579f,.621f},{half,.857f,.45f,.497f,.634f}};
  }else if(id==13){
   rearPane=-1.723f;roofBack=-.868f;roofFront=.093f;screenEnd=.871f;
   keys={
    {-half,.919f,.793f,.938f,.647f},{-2.118f,.941f,.847f,.972f,.669f},
    {-1.962f,.964f,.891f,.899f,.679f},{rearPane,.979f,.911f,.917f,.648f},
    {-1.303f,1,.957f,1.097f,.606f},{roofBack,.968f,.909f,1.246f,.587f},
    {-.456f,.951f,.855f,1.263f,.614f},{roofFront,.955f,.826f,1.216f,.648f},
    {.383f,.95f,.819f,1.093f,.708f},{screenEnd,.978f,.816f,.813f,.773f},
    {1.28f,.987f,.838f,.751f,.627f},{1.73f,.976f,.751f,.685f,.633f},
    {2.001f,.923f,.605f,.614f,.623f},{half,.833f,.451f,.51f,.593f}};
  }else if(id==14){
   rearPane=-1.438f;roofBack=-.633f;roofFront=.403f;screenEnd=1.029f;
   keys={
    {-half,.878f,.772f,.839f,.635f},{-2.098f,.952f,.858f,.911f,.717f},
    {-1.781f,.984f,.888f,.916f,.737f},{rearPane,.998f,.93f,.966f,.688f},
    {-1.215f,1,.934f,1.039f,.66f},{roofBack,.952f,.883f,1.234f,.63f},
    {-.23f,.928f,.871f,1.285f,.639f},{.133f,.921f,.839f,1.289f,.646f},
    {roofFront,.932f,.831f,1.251f,.667f},{screenEnd,.997f,.835f,.812f,.776f},
    {1.308f,.998f,.859f,.709f,.657f},{1.713f,.987f,.813f,.624f,.584f},
    {1.973f,.967f,.714f,.545f,.611f},{2.125f,.916f,.57f,.496f,.648f},
    {half,.817f,.393f,.438f,.619f}};
  }else{
   rearPane=-1.844f;roofBack=-.673f;roofFront=.361f;screenEnd=1.359f;
   keys={
    {-half,.948f,.752f,.798f,.706f},{-2.063f,.98f,.808f,.861f,.757f},
    {rearPane,.991f,.862f,.875f,.691f},{-1.357f,1,.915f,.953f,.661f},
    {-1.023f,.978f,.889f,1.046f,.608f},{roofBack,.942f,.857f,1.112f,.571f},
    {-.233f,.956f,.799f,1.138f,.586f},{roofFront,.951f,.764f,1.101f,.605f},
    {.792f,.962f,.744f,.954f,.665f},{screenEnd,.994f,.797f,.655f,.742f},
    {1.656f,.989f,.71f,.553f,.721f},{1.993f,.958f,.527f,.478f,.69f},
    {half,.869f,.331f,.393f,.586f}};
  }
 }
 Key section(float z)const{
  size_t i=0;while(i+2<keys.size()&&keys[i+1].z<z)++i;
  auto& a=keys[i];auto& b=keys[i+1];
  auto& p=keys[i?i-1:i];auto& n=keys[std::min(keys.size()-1,i+2)];
  float d=b.z-a.z,t=ND::sat((z-a.z)/d);
  // Bounded cubic Hermite interpolation retains the shoulder ridges.
  auto blend=[&](float Key::*f){
   float l=a.*f,r=b.*f;
   float m0=d*(r-p.*f)/(b.z-p.z),m1=d*(n.*f-l)/(n.z-a.z);
   float v=l+(r-l)*t*t*(3-2*t)+t*(1-t)*(m0*(1-t)-m1*t);
   return std::clamp(v,std::min(l,r),std::max(l,r));
  };
  return {z,blend(&Key::w),blend(&Key::h),blend(&Key::c),blend(&Key::t)};
 }
 float axle(bool front)const{return spec.rearAxle+(front?spec.wheelbase:0.f);}
 float radius(bool front)const{return front?spec.frontRadius:spec.rearRadius;}
 float roundEnd(float x,bool front)const{
  float t=std::abs(x)/w;
  return t*t*t*(id==15?.115f:front?.219f:.157f);
 }
 P face(float x,float y,float depth=0,bool front=false)const{
  return {x,y,(front?1.f:-1.f)*(half-roundEnd(x,front)+depth)};
 }
 using Ring=std::array<P,14>;
 Ring ring(float z,float sign)const{
  Key a=section(z);
  float waist=a.h,width=w*a.w,base=spec.clearance;
  bool front=z>0;
  float r=radius(front),d=z-axle(front),hole=r+.023f;
  bool arch=std::abs(d)<hole;
  if(arch)base=r+std::sqrt(std::max(0.f,hole*hole-d*d));
  float cap=std::max(waist-.026f,base+.069f);
  float fx=sign*width,t=a.t*w*sign;
  float ax=arch?.986f:.888f;
  Ring p{{
   {fx*(ax-.044f),base,z},{fx*ax,base+.018f,z},
   {fx*(arch?.998f:.953f),base+(cap-base)*.26f,z},
   {fx*.993f,base+(cap-base)*.754f,z},{fx,cap,z},
   {fx*.966f,waist+.005f,z},{fx*.91f,waist+.019f,z},
   {fx*.856f,waist+.023f,z},{t,a.c-.032f,z},
   {t*.947f,a.c-.013f,z},{t*.771f,a.c+.011f,z},
   {t*.514f,a.c+.023f,z},{t*.267f,a.c+.027f,z},{0,a.c+.028f,z}}};
  if(id==13&&z>=roofBack&&z<=roofFront){
   p[10].y=a.c+.023f;p[11].y=a.c+.029f;p[12].y=a.c+.012f;p[13].y=a.c-.014f;
  }
  if(id==15&&z>screenEnd-.16f){p[6].y-=.045f;p[7].y-=.068f;}
  // Bow both windscreen edges around the occupants, leaving the door rails
  // where they were. The backlight narrows as it rises toward the roof.
  float bow=.131f*ND::sat(1-std::abs(z-screenEnd)/.65f)
           +.054f*ND::sat(1-std::abs(z-roofFront)/.51f);
  if(id==13||id==14)
   bow-=.14f*ND::sat(1-std::abs(z-rearPane)/.63f)
       +.085f*ND::sat(1-std::abs(z-roofBack)/.47f);
  for(int i=8;i<14;i++){
   float k=p[i].x/t;
   p[i].z+=bow*(1.f-k*k);
  }
  float fall=ND::sat((std::abs(z)-half+.445f)/.445f);
  for(auto& q:p)q.z+=(front?-1.f:1.f)*fall*roundEnd(q.x,front);
  return p;
 }
 P upper(float x,float z,float up=.011f)const{
  auto p=ring(z,x<0?-1:1);
  for(int k=4;k<13;k++)if(std::abs(x)>=std::abs(p[k+1].x)){
   P q=lerp(p[k],p[k+1],ND::sat((x-p[k].x)/(p[k+1].x-p[k].x)));
   q.y+=up;return q;
  }
  return {x,p[13].y+up,z};
 }
 void tri(P a,P b,P c,uint32_t color,uint32_t kind=7,bool reverse=false){
  if(reverse)std::swap(b,c);
  auto n=unit(cross(b-a,c-a));
  if(n.x==0&&n.y==0&&n.z==0)return;
  for(auto p:{a,b,c})mesh.push_back({p.x,p.y,p.z,color,n.x,n.y,n.z,kind});
 }
 void quad(P a,P b,P c,P d,uint32_t color,uint32_t kind=7,bool reverse=false){
  tri(a,b,c,color,kind,reverse);tri(c,d,a,color,kind,reverse);
 }
 void panel(P a,P b,float radius,uint32_t color,uint32_t kind=4,int count=6){
  P axis=unit(b-a);
  P u=unit(cross(axis,std::abs(axis.y)<.8f?P{0,1,0}:P{0,0,1}))*radius,v=cross(axis,u);
  auto radial=[&](int i){float t=2*pi*i/count;return u*std::cos(t)+v*std::sin(t);};
  for(int i=0;i<count;i++){
   auto p=radial(i),q=radial(i+1);
   quad(a+p,a+q,b+q,b+p,color,kind);
  }
 }
 void box(P o,float width,float height,float depth,uint32_t color,uint32_t kind=4,float slope=0){
  float c=std::cos(slope),s=std::sin(slope);
  auto p=[&](int key){
   float x=width*((key&1)?.5f:-.5f),y=height*((key&2)?.5f:-.5f),z=depth*((key&4)?.5f:-.5f);
   return o+P{x,c*y+s*z,c*z-s*y};
  };
  for(int i=0;i<3;i++){
   int a=1<<i,b=1<<((i+1)%3),d=1<<((i+2)%3);
   quad(p(0),p(d),p(d|b),p(b),color,kind);
   quad(p(a),p(a|b),p(7),p(a|d),color,kind);
  }
 }
 template<class Fn>
 void oval(Fn map,float rx,float ry,float inside,uint32_t color,uint32_t kind,int n=24,bool reverse=false){
  auto point=[&](int j,float t){float a=j*2*pi/n;return map(rx*t*std::cos(a),ry*t*std::sin(a));};
  for(int j=0;j<n;j++){
   if(inside<=0)tri(map(0.f,0.f),point(j,1),point(j+1,1),color,kind,reverse);
   else quad(point(j,1),point(j+1,1),point(j+1,inside),point(j,inside),color,kind,reverse);
  }
 }
 void shell(){
  std::vector<float> cuts;
  for(size_t i=0;i+1<keys.size();i++){
   float a=keys[i].z,d=keys[i+1].z-a;
   int n=std::max(1,int(std::ceil(d/.175f)));
   for(int j=0;j<n;j++)cuts.push_back(a+d*j/n);
  }
  cuts.push_back(half);
  for(bool front:{false,true}){
   for(int j=0;j<=10;j++)cuts.push_back(axle(front)+(radius(front)+.022f)*std::cos(j*pi/10.f));
   cuts.push_back(axle(front)-radius(front)-.038f);
   cuts.push_back(axle(front)+radius(front)+.038f);
  }
  std::sort(cuts.begin(),cuts.end());
  cuts.erase(std::unique(cuts.begin(),cuts.end(),[](float a,float b){return std::abs(a-b)<.001f;}),cuts.end());
  for(float s:{-1.f,1.f}){
   auto p=ring(-half,s);
   for(size_t i=1;i<cuts.size();i++){
    auto q=ring(cuts[i],s);
    float z=(cuts[i]+cuts[i-1])*.5f;
    bool windshield=z>roofFront&&z<screenEnd;
    bool backWindow=z>rearPane&&z<roofBack;
    bool glazed=z>roofBack-.151f&&z<screenEnd-.101f;
    for(int k=0;k<13;k++){
     if(id==12&&k>=7&&z>=rearPane&&z<roofFront)continue;
     bool pane=(k==7&&glazed)||(k>=9&&(windshield||(backWindow&&id!=15)));
     bool darkRoof=(id==14||id==15)&&k>=9&&z>=roofBack&&z<=roofFront;
     uint32_t col=pane?glass:darkRoof||k==0?carbon:paint;
     if(k==8&&glazed)col=id==13?black:carbon;
     if(k==8&&id==12&&windshield)col=black;
     if(k>=9&&id==15&&backWindow)col=carbon;
     if(id!=12&&k==7&&z>roofBack-.32f&&z<=roofBack-.15f)col=black;
     quad(p[k],p[k+1],q[k+1],q[k],col,pane?5:k==0?6:7,s<0);
    }
    if(id!=12&&glazed){
     // A thin rubber seal marks the window lower edge.
     quad(p[7],lerp(p[7],p[8],.051f)+P{s*.006f,0,0},
          lerp(q[7],q[8],.051f)+P{s*.006f,0,0},q[7],black,6,s<0);
    }
    // Recessed wheel wells are open on their outside faces.
    P lowA{p[0].x*.68f,spec.clearance,p[0].z},lowB{q[0].x*.68f,spec.clearance,q[0].z};
    quad(lowA,p[0],q[0],lowB,black,6,s<0);
    p=q;
   }
   for(bool front:{false,true}){
    auto slice=ring(front?half:-half,s);
    auto facePt=[&](float x,float y){return face(x,y,0,front);};
    // The curved nose and tail share a surface with the fitted lamp lenses.
    bool flip=front?(s<0):(s>0);
    for(int j=0;j<4;j++)for(int i=0;i<6;i++){
     float a=i/6.f,b=(i+1)/6.f;
     auto l=slice[j],r=slice[j+1];
     quad(facePt(l.x*a,l.y),facePt(l.x*b,l.y),facePt(r.x*b,r.y),facePt(r.x*a,r.y),
          j==0?carbon:paint,j==0?4:7,flip);
    }
    for(int i=4;i<13;i++){
     auto l=slice[i],r=slice[i+1];
     quad(facePt(r.x,slice[4].y),facePt(l.x,slice[4].y),l,r,paint,7,flip);
    }
   }
   float handleZ=id==12?-.68f:id==15?-.294f:-.51f;
   auto side=[&](float z,float y){
    auto k=ring(z,s);
    int j=y<k[2].y?1:y<k[3].y?2:3;
    auto v=lerp(k[j],k[j+1],ND::sat((y-k[j].y)/(k[j+1].y-k[j].y)));
    return v+P{s*.012f,0,0};
   };
   float handleY=section(handleZ).h-.086f;
   panel(side(handleZ-.053f,handleY),side(handleZ+.092f,handleY),.014f,id==15?carbon:alloy);
   // Side sill and partial-depth door cut line.
   for(float z:{handleZ-.142f,screenEnd-.34f}){
    for(int j=0;j<3;j++){
     float y=.221f+(handleY-.216f)*j/3;
     auto a=side(z,y),b=side(z,y+(handleY-.216f)/3);
     quad(a,b,b+P{0,0,.008f},a+P{0,0,.008f},0x363640,6,s<0);
    }
   }
   float lo=spec.clearance+.051f;
   box({s*w*.92f,lo,(axle(false)+axle(true))*.5f},.139f,.083f,spec.wheelbase-.66f,
       id==15?orange:id==14?carbon:paint,7);
   if(id==14||id==15){
    for(int j=0;j<8;j++){
     float z=-.8f+j*.2f;
     float y=(id==14?.241f:.19f)+.02f*z;
     quad(side(z,y),side(z,y+.083f),side(z+.2f,y+.082f),side(z+.2f,y),spec.accent,4,s<0);
    }
   }
   float mount=screenEnd-.35f;
   P a=side(mount,section(mount).h-.033f);
   P end{a.x+s*.138f,a.y+.114f,a.z-.104f};
   panel(a,end,.026f,carbon);
   // Curved mirror shells and a separate reflective rear lens.
   auto mirror=[&](int i,float f){
    float t=i*pi/6;
    return end+P{.117f*std::cos(t)*f,.06f*std::sin(t)*f,0};
   };
   for(int j=0;j<12;j++){
    auto u=mirror(j,1),v=mirror(j+1,1);
    tri(end,u,v,glass,5,true);
    auto du=mirror(j,.93f)+P{0,.008f,.069f},dv=mirror(j+1,.93f)+P{0,.008f,.069f};
    quad(u,v,dv,du,carbon,4);
    tri(du,dv,end+P{0,0,.144f},id==15?orange:id==14?carbon:paint,7);
   }
  }
  quad({-.62f,spec.clearance,-half},{.62f,spec.clearance,-half},
       {.62f,spec.clearance,half},{-.62f,spec.clearance,half},black,6);
 }
 void band(bool front,P a,P b,float width,uint32_t color,uint32_t kind=3,int n=5){
  float dx=b.x-a.x,dy=b.y-a.y;
  float k=.5f*width/std::max(.0001f,std::hypot(dx,dy));
  auto at=[&](int i,float sign){
   P m=lerp(a,b,float(i)/n);
   return face(m.x-sign*dy*k,m.y+sign*dx*k,m.z,front);
  };
  for(int i=0;i<n;i++)quad(at(i,-1),at(i+1,-1),at(i+1,1),at(i,1),color,kind,!front);
 }
 void pipe(float x,float y,float r){
  pipes[pipeCount++]={x,y,-half+roundEnd(x,false)-.038f,r*.76f};
  auto p=[&](int i,float scale,float depth){
   float a=i*pi/10;
   return P{x+std::cos(a)*scale*r,y+std::sin(a)*scale*r,pipes[pipeCount-1].z+depth};
  };
  for(int j=0;j<20;j++){
   auto a=p(j,1,0),b=p(j+1,1,0),c=p(j+1,.84f,-.008f),d=p(j,.84f,-.008f);
   quad(a,b,c,d,id==15?0x778698:alloy,4,true);
   quad(a,p(j,1,.103f),p(j+1,1,.103f),b,0x3c454c,4,true);
   tri(d,c,p(0,0,.019f),0x030609,6,true);
  }
 }
 void ends(){
  // Two independently curved valances leave the upper body colour exposed.
  for(float s:{-1.f,1.f}){
   float base=spec.clearance;
   auto rear=[&](float x,float y,float z=.018f){return face(x*s,y,z,false);};
   auto front=[&](float x,float y,float z=.018f){return face(x*s,y,z,true);};
   auto tail=[&](float x,float y,float X,float Y,float h,uint32_t color=red,float offset=.036f){
    band(false,{x*s,y,offset},{X*s,Y,offset},h,color);
   };
   auto mouth=[&](float x,float y,float X,float Y,float h,uint32_t color=carbon,uint32_t mat=8){
    band(true,{x*s,y,.017f},{X*s,Y,.017f},h,color,mat);
   };
   float level=id==12?.244f:id==13?.253f:id==14?.232f:.275f;
   band(false,{0,level,.014f},{s*w*.846f,level+.036f,.014f},2*(level-base),carbon,8,8);
   band(false,{0,base+.024f,.028f},{s*w*.873f,base+.067f,.028f},.037f,id==15?orange:black,4);
   if(id!=12)for(int k=0;k<4;k++){
    float x=s*(.201f+k*.128f);
    box({x,base+.047f,-half+.052f+roundEnd(x,false)},.02f,.122f,.212f,0x263346,4,.12f);
   }
   if(id==12){
    // One ruby ring per side with an outer swept blade.
    auto circle=[&](float x,float y,float d){return rear(.493f+x,.645f+y,d);};
    oval([&](float x,float y){return circle(x,y,.02f);},.103f,.092f,0,0x270e1a,4,24,s>0);
    oval([&](float x,float y){return circle(x,y,.033f);},.083f,.075f,.65f,red,3,24,s>0);
    oval([&](float x,float y){return circle(x,y,.037f);},.03f,.028f,0,0xbc1b25,4,12,s>0);
    band(false,{.545f*s,.635f,.023f},{.796f*s,.706f,.023f},.086f,0x631220,4);
    tail(.556f,.63f,.785f,.704f,.029f);
    tail(.61f,.62f,.748f,.653f,.019f,0xffb440);
    tail(.61f,.345f,.737f,.387f,.023f,0xee2413);
    mouth(0,.302f,.433f,.316f,.205f);
    quad(front(.325f,.2f),front(.417f,.185f),front(.589f,.429f),front(.309f,.405f),black,8,s<0);
    mouth(.588f,.229f,.693f,.257f,.029f,led,3);
   }else if(id==13){
    // Recessed boomerangs and vertical vents in the rounded rear bumper.
    band(false,{s*.294f,.704f,.015f},{s*.79f,.782f,.015f},.137f,0x281927,4,8);
    tail(.329f,.729f,.615f,.743f,.026f);
    tail(.615f,.743f,.777f,.81f,.03f);
    tail(.767f,.807f,.679f,.71f,.029f);
    tail(.676f,.709f,.431f,.697f,.017f,0xff4642);
    band(false,{s*.717f,.674f,.02f},{s*.791f,.396f,.02f},.047f,black,8);
    tail(.671f,.363f,.761f,.382f,.022f);
    mouth(0,.291f,.334f,.263f,.222f);
    quad(front(.364f,.188f),front(.748f,.204f),front(.738f,.456f),front(.513f,.418f),black,8,s<0);
    mouth(.498f,.269f,.692f,.29f,.021f,0x576375,4);
   }else if(id==14){
    band(false,{0,.716f,.021f},{s*.746f,.717f,.021f},.108f,0x1b1520,4,8);
    tail(0,.743f,.602f,.742f,.024f);
    tail(.602f,.742f,.806f,.742f,.032f);
    tail(.803f,.742f,.726f,.676f,.029f);
    tail(.724f,.677f,.533f,.702f,.019f);
    band(false,{s*.46f,.516f,.031f},{s*.764f,.547f,.031f},.129f,black,8);
    for(int j=0;j<3;j++)band(false,{s*.47f,.477f+j*.036f,.042f},{s*.764f,.512f+j*.036f,.042f},.013f,carbon,4);
    tail(.551f,.367f,.734f,.375f,.023f);
    mouth(0,.238f,.438f,.249f,.174f);
    quad(front(.452f,.142f),front(.739f,.164f),front(.76f,.379f),front(.476f,.337f),black,8,s<0);
    mouth(.484f,.331f,.746f,.36f,.023f,led,3);
   }else{
    // Repeating two-pronged light guides above the elevated exhausts.
    band(false,{0,.676f,.018f},{s*.875f,.677f,.018f},.129f,black,6,9);
    band(false,{0,.514f,.018f},{s*.767f,.52f,.018f},.17f,carbon,8,8);
    for(int j=0;j<2;j++){
     float x=.242f+j*.306f;
     tail(x,.676f,x+.138f,.676f,.029f);
     tail(x+.131f,.676f,x+.271f,.724f,.027f);
     tail(x+.131f,.676f,x+.271f,.628f,.027f);
    }
    mouth(0,.197f,.748f,.22f,.171f);
    mouth(0,.106f,.826f,.112f,.041f,orange,7);
    mouth(.263f,.115f,.442f,.309f,.049f,paint,7);
    mouth(.633f,.116f,.766f,.302f,.041f,orange,7);
    tail(.621f,.304f,.749f,.306f,.021f);
   }
  }
  if(id==12){pipe(.439f,.257f,.049f);pipe(.554f,.257f,.049f);}
  else for(float s:{-1.f,1.f}){
   if(id==13)pipe(s*.532f,.257f,.081f);
   if(id==14)pipe(s*.092f,.231f,.078f);
   if(id==15)pipe(s*.308f,.505f,.084f);
  }
  if(id!=15){
   float y=id==12?.409f:id==13?.55f:.501f;
   box({0,y,-half-.016f},.458f,.145f,.027f,carbon);
   box({0,y,-half-.034f},.417f,.111f,.012f,0xd1d6d4,6);
   for(int j=0;j<8;j++)box({-.158f+j*.045f,y,-half-.044f},.012f+(j%3)*.0035f,.055f,.009f,0x2a313a,6);
  }
  if(id==13){
   for(int i=-2;i<=2;i++)for(int j=0;j<3;j++)
    box({.017f*i,.187f+.017f*j,-half-.026f},.013f,.013f,.012f,red,3);
  }
 }
 void details(){
  for(float s:{-1.f,1.f}){
   auto hood=[&](float x,float z,float y=.019f){return upper(s*x,z,y);};
   auto streak=[&](float x,float z,float xx,float zz,float width,uint32_t col,uint32_t kind){
    float scale=width*.5f/std::max(.0001f,std::hypot(xx-x,zz-z)),u=(zz-z)*scale,v=(x-xx)*scale;
    auto p=[&](float t,float sign){
     return hood(x+t*(xx-x)+u*sign,z+t*(zz-z)+v*sign,kind==3?.066f:.04f);
    };
    for(int i=0;i<5;i++){
     float a=.2f*i,b=a+.2f;
     quad(p(a,-1),p(b,-1),p(b,1),p(a,1),col,kind,s<0);
    }
   };
   if(id==14){
    // A rigid optical axis keeps each lens round across the steep shoulder.
    // Pitch the lamp up 34 degrees and toe it out five degrees. Only the
    // painted skirt follows the bonnet, tapering back over the wheel arch.
    const P origin{s*.672f,.713f,2.004f};
    const P across{s*.99619f,0,-.08716f},up{-s*.04874f,.82904f,-.55707f};
    const P normal{s*.07226f,.55919f,.82588f};
    auto lens=[&](float x,float y,float depth){
     return origin+across*x+up*y+normal*depth;
    };
    auto sectionAt=[&](int i){
     float t=(i%28)*2*pi/28,u=std::cos(t),v=std::sin(t);
     P foot=hood(.672f+u*(u>0?.218f:.187f),1.95f-v*(v>0?.456f:.262f),-.024f);
     P lip=lens(.154f*u,.172f*v,0);
     P curve=lens(.196f*u,.212f*v,-.021f);
     return std::array<P,8>{foot,lerp(lerp(foot,lip,.5f),curve,.65f),lip,
       lens(.142f*u,.159f*v,.007f),lens(.134f*u,.150f*v,.011f),
       lens(.125f*u,.140f*v,.013f),lens(.114f*u,.128f*v,.008f),
       lens(.081f*u,.091f*v,.017f)};
    };
    const uint32_t colors[]={paint,paint,black,0x607181,0x9cd7f2,carbon,glass};
    const uint32_t kinds[]={7,7,6,4,3,4,5};
    auto a=sectionAt(0);
    for(int k=1;k<=28;k++){
     auto b=sectionAt(k);
     for(int j=0;j<7;j++)quad(a[j],b[j],b[j+1],a[j+1],colors[j],kinds[j],s<0);
     tri(lens(0,0,.024f),a[7],b[7],glass,5,s<0);
     a=b;
    }
    // Four independent daylight modules around a central low-beam optic.
    for(float i:{-1.f,1.f})for(float j:{-1.f,1.f}){
     auto socket=[&](float x,float y){
      return lens(x+i*.056f,y+j*.062f,.033f-6.f*(x*x+y*y));
     };
     oval(socket,.033f,.037f,.68f,0x667886,4,12,s<0);
     oval(socket,.02244f,.02516f,0,led,3,12,s<0);
    }
    auto beam=[&](float x,float y){return lens(x,y,.045f-8.f*(x*x+y*y));};
    oval(beam,.041f,.046f,.81f,0x8097a5,4,16,s<0);
    oval(beam,.03321f,.03726f,0,0x1c3955,5,16,s<0);
    // Twin radiator exits with split vanes and fender louvers.
    for(int j=0;j<5;j++){
     float z=1.15f+j*.107f;
     quad(hood(.073f,z),hood(.42f,z),hood(.416f,z+.108f),hood(.096f,z+.108f),black,8,s>0);
    }
    streak(.183f,1.148f,.329f,1.679f,.04f,carbon,4);
    for(int j=0;j<5;j++)streak(.714f,1.089f+j*.063f,.887f,1.064f+j*.063f,.041f,black,6);
    for(int k=0;k<10;k++){
     float u=.033f+.045f*k;
     streak(u,-1.841f,u,-1.512f,.027f,carbon,4);
    }
    streak(.285f,-.563f,.323f,.363f,.027f,spec.accent,4);
   }else if(id==15){
    for(int j=0;j<6;j++){
     auto lens=[&](int i,float edge){
      float f=i/6.f;
      return hood(.47f+.302f*f+edge*(.156f-.098f*f),1.981f-.335f*f+edge*(.094f+.121f*f),.034f);
     };
     quad(lens(j,0),lens(j+1,0),lens(j+1,1),lens(j,1),black,5,s>0);
    }
    streak(.557f,1.986f,.681f,1.861f,.033f,led,3);
    streak(.681f,1.861f,.776f,1.699f,.03f,led,3);
    streak(.681f,1.861f,.804f,1.874f,.028f,led,3);
    for(int i=0;i<4;i++){
     float z=1.308f+i*.073f;
     streak(.753f,z,.918f,z-.035f,.049f,black,6);
    }
    quad(hood(.19f,1.46f),hood(.543f,1.499f),hood(.426f,1.86f),hood(.243f,1.739f),carbon,8,s>0);
    streak(.537f,1.489f,.425f,1.872f,.019f,orange,7);
    streak(.18f,1.41f,.108f,2.132f,.014f,orange,7);
    for(int j=0;j<8;j++){
     float z=-1.855f+j*.133f;
     P a=hood(.093f,z,.024f),b=hood(.629f,z,.053f);
     quad(a,b,b+P{0,.039f,.078f},a+P{0,.039f,.078f},0x344253,4,s>0);
    }
   }else{
    float z=half-.12f;
    quad(hood(.345f,z),hood(.687f,z-.269f),hood(.774f,z-.169f),hood(.481f,z+.078f),glass,5,s>0);
    streak(.372f,z,.569f,z-.014f,.022f,led,3);
    streak(.565f,z-.014f,.742f,z-.217f,.022f,led,3);
    if(id==12){
     oval([&](float x,float y){return hood(.507f+x,z-.091f+y,.057f);},.071f,.066f,.52f,led,3,16,s>0);
     streak(.611f,z-.122f,.729f,z-.22f,.019f,0xffbd62,3);
    }else{
     for(int j=0;j<5;j++){
      float x=.429f+j*.056f;
      streak(x,z-.089f-j*.023f,x+.023f,z-.033f-j*.023f,.033f,led,3);
     }
     // Ducktail: tall at centre, twisting down into the outer quarters.
     for(int i=0;i<10;i++){
      auto lip=[&](int k,float t){
       float x=.079f*k;
       return hood(x,-half+.048f+t,.026f+.013f*(1.f-k*.1f));
      };
      P a=lip(i,0),b=lip(i+1,0),c=lip(i+1,.095f),d=lip(i,.095f);
      quad(a,b,c,d,paint,7,s>0);
      quad(a,b,b-P{0,.048f,0},a-P{0,.048f,0},paint,7,s<0);
     }
     streak(.678f,1.242f,.698f,1.648f,.031f,carbon,6);
    }
   }
   if(id>=13){
    // Rear quarter air intake and lower sill return, fitted to each waist.
    auto flank=[&](float z,float t){
     auto a=ring(z,s);
     return lerp(a[2],a[3],t)+P{.013f*s,0,0};
    };
    float at=id==15?-.846f:id==14?-.818f:-.872f;
    P a=flank(at,id==14?.687f:.94f),b=flank(at+.08f,.061f),
      d=flank(at+(id==15?.585f:id==14?.14f:.216f),id==14?.504f:.76f);
    tri(a,b,d,black,8,s<0);
    quad(a,d,d+P{0,.043f,-.009f},a+P{0,.041f,0},id==14?carbon:paint,7,s>0);
    if(id==15){
     P t=flank(.006f,.017f);
     tri(t,d,b,carbon,4,s<0);
     panel(b,t,.017f,orange,7);
    }
    if(id==14){
     for(float z:{.656f,.729f}){
      P u=flank(z,.152f),v=flank(z,1);
      quad(u,v,v+P{s*.069f,.051f,-.038f},u+P{s*.069f,0,-.022f},carbon,4,s<0);
     }
    }
   }
  }
 }
 void seams(){
  for(float s:{-1.f,1.f}){
   // Painted return lip above each tyre and a dark recessed arch lining.
   for(bool front:{false,true}){
    float r=radius(front),z=axle(front);
    auto arch=[&](int i,float step,float dx){
     float angle=pi*i/18.f;
     float u=z+(r+.024f+step)*std::cos(angle);
     float y=r+(r+.024f+step)*std::sin(angle);
     return P{s*(w*section(u).w+dx),y,u};
    };
    for(int i=0;i<18;i++){
     quad(arch(i,.021f,-.003f),arch(i+1,.021f,-.003f),arch(i+1,0,.005f),arch(i,0,.005f),paint,7,s>0);
     quad(arch(i,0,.005f),arch(i+1,0,.005f),arch(i+1,-.005f,-.024f),arch(i,-.005f,-.024f),black,6,s>0);
    }
   }
   // Glass rubber follows both the camber and the fore-aft glass bow.
   auto seal=[&](float z,float direction){
    auto edge=ring(z,s),inner=ring(z+.024f*direction,s);
    for(int i=8;i<13;i++){
     P lift{0,.009f,.004f*direction};
     quad(edge[i]+lift,edge[i+1]+lift,inner[i+1]+lift,inner[i]+lift,black,6,(s*direction)<0);
    }
   };
   seal(screenEnd,-1);seal(roofFront,1);
   if(id==13||id==14){seal(rearPane,1);seal(roofBack,-1);}
   if(id!=12){
    // Aft edge of the side glass sweeps forward over the rear fender.
    auto p=ring(roofBack,s),q=ring(roofBack-.124f,s);
    P lift{s*.012f,0,0};
    auto foot=lerp(q[7],q[8],.027f)+lift;
    auto high=p[8]+lift;
    quad(foot,high,high+P{0,0,.041f},foot+P{0,0,.017f},black,6,s<0);
   }
   // A narrow parting line travels up the bonnet beside the fender.
   for(int k=0;k<11;k++){
    auto seam=[&](int i,float dx){
     float z=screenEnd+.014f+(half-screenEnd-.214f)*i/11.f;
     float u=i/11.f;
     float x=(id==15?.604f:.547f)+.058f*std::sin(u*pi)-u*.053f;
     return upper(s*(x+dx),z,.008f);
    };
    quad(seam(k,0),seam(k+1,0),seam(k+1,.006f),seam(k,.006f),0x293240,6,s<0);
   }
   // Reflectors and door sills, with a brushed edge on the larger coupes.
   float floor=spec.clearance;
   float sillX=w*(id==12?.965f:.98f)*s;
   box({sillX,floor+.077f,0},.017f,.016f,spec.wheelbase-.879f,id==14?spec.accent:carbon);
   auto lens=[&](float u,float h){return face(s*u,h,.024f,true);};
   quad(lens(.712f,.305f),lens(.799f,.318f),lens(.796f,.341f),lens(.71f,.322f),0xff8d19,3,s<0);
   if(id==12||id==13){
    float lightZ=half-.127f;
    auto cover=[&](float j,float t,float up){
     float a=j*.125f;
     return upper(s*(.339f+.347f*a+t*(.108f-.029f*a)),lightZ-.257f*a+.097f*t,up);
    };
    for(int j=0;j<8;j++){
     quad(cover(j,0,.036f),cover(j+1,0,.036f),cover(j+1,1,.036f),cover(j,1,.036f),glass,5,s>0);
     quad(cover(j,.87f,.061f),cover(j+1,.87f,.061f),cover(j+1,1,.061f),cover(j,1,.061f),led,3,s>0);
    }
    for(int j=0;j<(id==12?1:6);j++){
     P center=cover(id==12?3.f:j+1.f,.46f,.067f);
     oval([&](float x,float z){return center+P{x,.47f*(-z),z};},id==12?.047f:.018f,
          id==12?.066f:.038f,id==12?.77f:.12f,led,3,12,true);
    }
   }
   if(id==13){
    // Outer ducktail shoulders and vertical aerodynamic flicks.
    for(int k=0;k<5;k++){
     float x=.652f+.031f*k;
     P a=upper(s*x,-2.079f,.028f),b=upper(s*(x+.035f),-2.079f,.025f);
     quad(a,b,b+P{0,-.024f,.064f},a+P{0,-.024f,.064f},paint,7,s>0);
    }
    band(false,{s*.762f,.648f,.045f},{s*.801f,.441f,.043f},.016f,0xbfa656,4);
   }
   if(id==14){
    // Red lower strip broken into chevrons as it wraps the sill.
    for(int j=0;j<5;j++){
     float z=-.638f+.062f*j;
     auto point=[&](float shift,float h){
      float u=z+shift+.045f*h;
      auto p=ring(u,s);
      return lerp(p[2],p[3],.12f+.13f*h)+P{s*.021f,0,0};
     };
     quad(point(0,0),point(0,1),point(.035f,1),point(.035f,0),spec.accent,7,s<0);
    }
   }
  }
  // Third brake light buried into the boot lip.
  if(id!=15){
   float h=id==12?.777f:id==13?.877f:.802f;
   band(false,{-.177f,h,.021f},{.177f,h,.021f},.015f,0xca121b,3);
  }
 }
 void cockpit(){
  const uint32_t ivory=spec.accent;
  box({0,.414f,-.217f},1.498f,.224f,1.702f,black,6);
  box({0,.694f,-.998f},1.491f,.271f,.12f,carbon);
  box({0,.691f,.431f},1.462f,.209f,.442f,carbon);
  box({0,.598f,-.294f},.195f,.162f,.97f,0x2e3541);
  box({0,.812f,.212f},.271f,.144f,.038f,black);
  box({0,.812f,.188f},.209f,.097f,.015f,0x2f7088,6);
  panel({0,.64f,-.13f},{0,.766f,-.138f},.021f,alloy);
  box({0,.781f,-.14f},.064f,.051f,.057f,carbon);
  for(float side:{-1.f,1.f}){
   float x=.36f*side;
   // Contoured two-tone seat shells with separate head restraint bolsters.
   struct Seat {float y,z,width,depth;};
   Seat levels[]={{.512f,-.581f,.227f,.118f},{.712f,-.601f,.236f,.099f},
                  {.874f,-.662f,.222f,.082f},{.971f,-.692f,.179f,.073f},
                  {1.009f,-.711f,.127f,.068f},{1.127f,-.735f,.121f,.059f},
                  {1.158f,-.736f,.071f,.039f},{1.16f,-.736f,.002f,.001f}};
   auto chair=[&](int i,int j){
    auto l=levels[i];float t=j*pi/6;
    return P{x+l.width*std::cos(t),l.y,l.z+l.depth*std::sin(t)};
   };
   for(int i=0;i<7;i++)for(int j=0;j<12;j++)
    quad(chair(i,j),chair(i+1,j),chair(i+1,j+1),chair(i,j+1),
         i<4&&(j==0||j==5||j==6||j==11)?0x987964:ivory,6);
   box({x,.563f,-.335f},.454f,.126f,.534f,ivory,6,.034f);
   // Twin rollover hoops and windshield surround.
   for(int k=0;k<10;k++){
    auto hoop=[&](int i){return P{x+.193f*std::cos(i*pi/10),.944f+.178f*std::sin(i*pi/10),-.866f};};
    panel(hoop(k),hoop(k+1),.036f,0x404855,4,5);
   }
   for(float s:{-1.f,1.f})panel({x+.193f*s,.775f,-.866f},{x+.193f*s,.944f,-.866f},.036f,carbon,4,5);
   box({side*.727f,.689f,-.338f},.059f,.166f,1.367f,black);
   panel({side*.708f,.769f,-.97f},{side*.701f,.745f,.131f},.028f,carbon);
   panel(ring(roofFront,side)[8],ring(screenEnd,side)[7],.029f,carbon);
  }
  auto rim=[&](int j){return P{-.359f+.156f*std::cos(j*pi/9),.766f+.144f*std::sin(j*pi/9),.133f+.045f*std::sin(j*pi/9)};};
  for(int i=0;i<18;i++)panel(rim(i),rim(i+1),.015f,black,4,4);
  for(int i:{0,9,14})panel(rim(i),{-.359f,.765f,.126f},.022f,carbon);
  panel({-.571f,1.217f,roofFront},{.571f,1.217f,roofFront},.023f,black);
  box({0,1.168f,.151f},.226f,.059f,.054f,carbon);
 }
 void aero(){
  bool gt=id==14;
  float z=gt?-2.053f:-2.028f;
  float y=gt?1.261f:1.088f;
  float width=gt?.923f:.881f;
  // Curved two-element airfoil with separate endplates and swan-neck
  // supports. Its upper surface rises toward the trailing edge.
  for(int k=0;k<2;k++)for(int j=-10;j<10;j++){
   auto blade=[&](int i,float chord){
    float u=i*.1f;
    return P{width*u,y-.026f*u*u-.022f*chord-.076f*k,z+.096f*u*u+.216f*chord+.081f*k};
   };
   for(int m=0;m<3;m++){
    float a=m*.333333f-.5f,b=a+.333333f;
    P p=blade(j,a),q=blade(j+1,a),r=blade(j+1,b),t=blade(j,b);
    quad(p,t,r,q,carbon,4);
    if(m==0)quad(p,q,q-P{0,.02f,0},p-P{0,.02f,0},k?black:spec.accent,4);
   }
  }
  for(float s:{-1.f,1.f}){
   float x=width*s;
   quad({x,y-.155f,z-.092f},{x,y+.036f,z-.066f},{x,y+.007f,z+.216f},{x,y-.111f,z+.245f},carbon,4,s<0);
   quad({x+s*.004f,y-.105f,z-.082f},{x+s*.004f,y-.077f,z-.082f},
        {x+s*.004f,y-.03f,z+.189f},{x+s*.004f,y-.059f,z+.188f},spec.accent,7,s<0);
   float mount=s*(gt?.467f:.393f);
   P p=upper(mount,z+.184f),q{mount,y+.036f,z+.187f};
   quad(p,q,q-P{0,0,.084f},p-P{0,0,.193f},carbon,4,s<0);
   box({mount,y+.029f,z+.068f},.05f,.052f,.247f,carbon);
   box({mount,y-.009f,z-.04f},.057f,.074f,.072f,carbon);
   box({mount,p.y+.021f,p.z-.044f},.081f,.04f,.274f,0x3f4b52);
  }
  if(gt){
   box({0,.94f,-1.849f},1.438f,.054f,.077f,carbon);
   box({0,.95f,-1.89f},.456f,.026f,.023f,red,3);
  }else{
   for(float s:{-1.f,1.f}){
    float x=s*.017f;
    quad({x,.906f,-1.89f},{x,1.124f,-1.705f},{x,1.208f,-.416f},{x,1.075f,-.534f},paint,7,s<0);
    quad({x,1.114f,-1.714f},{x,1.138f,-1.706f},{x,1.213f,-.381f},{x,1.189f,-.381f},orange,7,s<0);
   }
   box({0,1.157f,-.401f},.246f,.113f,.579f,paint,7,.019f);
   box({0,1.176f,-.104f},.204f,.066f,.025f,black,8);
  }
 }
 void wheel(int index){
  float s=index<2?-1.f:1.f;
  bool front=(index%2)!=0;
  float z=axle(front),r=radius(front),width=front?spec.tyreF:spec.tyreR;
  float lip=id==12?.2159f:id==13?.2413f:id==14&&!front?.2667f:.254f;
  float x=w*(front?.982f:.99f);
  auto at=[&](float offset,float rad,float t){
   return P{s*(x+offset),r+rad*std::cos(t),z+rad*std::sin(t)};
  };
  constexpr int n=36;
  // Caliper fixed to the upright. The drilled brake rotor, split spokes
  // and tyre are driven by distance travelled with per-axle radii.
  box({s*(x-.038f),r,z-lip*.61f},.042f,.173f,.078f,id==14?0xffd11a:id==15?orange:red,4);
  wheels[index]={mesh.size(),0,z,r};
  for(int j=0;j<n;j++){
   float a=j*2*pi/n,b=(j+1)*2*pi/n;
   auto band=[&](float r0,float x0,float r1,float x1,uint32_t color,uint32_t material){
    quad(at(x0,r0,a),at(x0,r0,b),at(x1,r1,b),at(x1,r1,a),color,material,s<0);
   };
   band(r-.022f,-width,r,-width+.029f,0x14171f,6);
   band(r,-width+.029f,r,-.029f,0x0b0e15,6);
   band(r,-.029f,r-.016f,0,0x171820,6);
   band(r-.016f,0,lip+.004f,.009f,0x11141a,6);
   band(lip+.004f,.009f,lip-.013f,.011f,spec.rim,4);
   band(lip-.013f,.011f,lip-.013f,-.084f,carbon,4);
   band(lip*.815f,-.073f,lip*.32f,-.073f,0x818689,4);
   tri(at(-.091f,lip,a),at(-.091f,lip,b),at(-.091f,0,0),0x171a24,6,s<0);
   tri(at(.013f,.059f,a),at(.013f,.059f,b),at(.019f,0,0),id==14?black:alloy,4,s<0);
   if(j%2==0){
    float f=(j%4==0?.616f:.73f)*lip;
    quad(at(-.068f,f-.006f,a-.034f),at(-.068f,f+.006f,a-.034f),
         at(-.068f,f+.006f,a+.034f),at(-.068f,f-.006f,a+.034f),black,6,s<0);
   }
  }
  int spokes=id==12?8:5;
  for(int j=0;j<spokes;j++){
   float a=j*2*pi/spokes;
   auto spoke=[&](float ri,float ro,float ai,float ao,float i,float o,uint32_t color){
    quad(at(.008f,ri,ai-i),at(.007f,ro,ao-o),at(.007f,ro,ao+o),at(.008f,ri,ai+i),color,4,s<0);
    quad(at(.008f,ri,ai-i),at(-.016f,ri,ai-i),at(-.017f,ro,ao-o),at(.007f,ro,ao-o),carbon,4,s<0);
   };
   if(id==12)spoke(.051f,lip,a,a+.034f,.226f,.055f,spec.rim);
   else{
    float fork=id==13?.132f:.096f;
    spoke(.049f,fork,a,a,.331f,.161f,spec.rim);
    for(int dir:{-1,1})spoke(fork-.006f,lip-.003f,a+dir*.069f,a+dir*(id==14?.183f:.269f),
                             .09f,.045f,dir==1||id==14?spec.rim:0x7e8998);
   }
   float v=a+.14f;
   tri(at(.022f,.032f,v),at(.023f,.041f,v+.071f),at(.023f,.036f,v+.193f),0x11121b,6,s<0);
  }
  wheels[index].last=mesh.size();
 }
};
inline const Model& get(int id){
 // Lazy initialization avoids loading unused vehicles into mobile memory.
 switch(id){
  case 12:{static const Model m(12);return m;}
  case 13:{static const Model m(13);return m;}
  case 14:{static const Model m(14);return m;}
  default:{static const Model m(15);return m;}
 }
}
// Both the UE batch and the Android cache use exactly the same pose math.
constexpr int jetSegments=12;
template<class Geometry>
inline size_t poseSize(const ND::Game& g,const Geometry& car){
 return car.mesh.size()+(g.boosting?std::size(car.pipes)*jetSegments*3:0);
}
template<class Geometry,class Emit>
inline void pose(const ND::Game& g,const Geometry& car,Emit emit){
 float angle=g.angle+g.slip,c=std::cos(angle),s=std::sin(angle);
 float roll=g.lean,u=std::cos(roll),v=std::sin(roll);
 auto push=[&](ND::V p,bool lean){
  if(lean){
   float x=p.x,y=p.y-.43f,n=p.nx;
   p.x=u*x-v*y;p.y=.43f+v*x+u*y-g.dive*p.z;
   p.nx=u*n-v*p.ny;p.ny=v*n+u*p.ny;
  }
  emit(ND::V{g.x+p.x*c+p.z*s,p.y,g.z+p.z*c-p.x*s,p.rgb,p.nx*c+p.nz*s,p.ny,p.nz*c-p.nx*s,p.kind});
 };
 size_t cursor=0;
 for(auto& wheel:car.wheels){
  while(cursor<wheel.first)push(car.mesh[cursor++],true);
  float t=g.meters/wheel.r,ca=std::cos(t),sa=std::sin(t);
  // Front wheels also turn about their own upright axis.
  const float lock=wheel.z>0?g.wheels:0.f,cl=std::cos(lock),sl=std::sin(lock);
  float hub=0;const float fold=g.fold();
  if(lock!=0||fold>0){
   for(size_t i=wheel.first;i<wheel.last;i++)hub+=car.mesh[i].x;
   hub/=float(std::max<size_t>(1,wheel.last-wheel.first));
  }
  while(cursor<wheel.last){
   auto p=car.mesh[cursor++];
   float y=p.y-wheel.r,z=p.z-wheel.z,n=p.ny;
   p.y=wheel.r+ca*y-sa*z;p.z=wheel.z+sa*y+ca*z;
   p.ny=ca*n-sa*p.nz;p.nz=sa*n+ca*p.nz;
   if(lock!=0){
    const float a=p.x-hub,b=p.z-wheel.z,m=p.nx;
    p.x=hub+a*cl+b*sl;p.z=wheel.z+b*cl-a*sl;
    p.nx=m*cl+p.nz*sl;p.nz=p.nz*cl-m*sl;
   }
   ND::Game::tuck(fold,hub,wheel.r,p.x,p.y,p.nx,p.ny);
   push(p,false);
  }
 }
 if(g.boosting)for(auto jet:car.pipes){
  float reach=.69f+.113f*std::sin(g.clock*38.f+jet.x);
  for(int i=0;i<jetSegments;i++){
   for(int k:{i,i+1}){
    float t=k*ProductionDetail::pi/6;
    push({jet.x+jet.r*std::cos(t),jet.y+jet.r*std::sin(t),jet.z-.016f,ND::ice,0,0,-1,3},true);
   }
   push({jet.x,jet.y+.013f,jet.z-reach,ND::ice,0,0,-1,3},true);
  }
 }
}
}
inline void productionCar(const ND::Game& g,int id,std::vector<ND::V>& out){
 if(id<12||id>15)return;
 ProductionDetail::pose(g,ProductionDetail::get(id),[&](ND::V v){out.push_back(v);});
}


