#pragma once
// Trains above the streets of the real city: the monorail along the Jialing,
// the metro under the decks of the river bridges, and the cable car over the
// Yangtze. Where a train is follows from the clock alone.
#include "../Source/NeonDrive/RealCity.h"
#include "Stream.h"
#include <vector>
namespace ND { namespace Real {
struct Track {int line=0;std::vector<P3> points;std::vector<float> run;bool mono()const{return line==2||line==3;}float length()const{return run.back();}
 P3 at(float s,int* piece=nullptr)const{
  int a=0,b=int(run.size())-2;s=std::clamp(s,0.f,length());while(a<b){const int m=(a+b+1)/2;if(run[m]<=s)a=m;else b=m-1;}
  if(piece)*piece=a;const float t=(s-run[a])/std::max(.01f,run[a+1]-run[a]);const P3& p=points[a];const P3& q=points[a+1];return {p.x+t*(q.x-p.x),p.y+t*(q.y-p.y),p.z+t*(q.z-p.z)};
 }
};
struct Rails {
 std::vector<Track> tracks;
 bool load(const uint8_t* p,size_t size){
  tracks.clear();int count=0;auto take=[&](void* to,size_t n){if(size<n)return false;std::memcpy(to,p,n);p+=n;size-=n;return true;};
  char magic[4];if(!take(magic,4)||std::memcmp(magic,"NDRL",4)||!take(&count,4)||count<0||count>200)return false;
  for(int i=0;i<count;i++){int h[2];if(!take(h,8)||h[1]<2||h[1]>4000)return false;Track t;t.line=h[0];t.points.resize(size_t(h[1]));if(!take(t.points.data(),t.points.size()*12))return false;
   for(auto& q:t.points){q.x*=Wide;q.z*=Wide;q.y*=Tall;}
   t.run.push_back(0);for(size_t k=1;k<t.points.size();k++)t.run.push_back(t.run.back()+std::hypot(t.points[k].x-t.points[k-1].x,t.points[k].z-t.points[k-1].z));tracks.push_back(std::move(t));}
  return size==0;
 }
};
inline Rails& rails(){static Rails r;return r;}
// The cable car: both ropes, from the station by Xinhua Road to Shangxin Street.
struct Ropeway {
 static constexpr float ax=188*Wide,az=345*Wide,bx=1218*Wide,bz=-218*Wide,Apart=4.6f,Span=1174.f*Wide;
 static P3 at(const City& c,float t,float side){
  const float a=c.terrain(ax,az)+19.f,b=c.terrain(bx,bz)+17.f,dx=bx-ax,dz=bz-az,l=std::hypot(dx,dz);
  return {ax+dx*t+dz/l*side*Apart,a+(b-a)*t-4.f*24.f*t*(1-t),az+dz*t-dx/l*side*Apart};
 }
 // Four minutes there and back, slow at both ends. The cars pass midway.
 static float place(double clock){const float u=float(std::fmod(clock/300.,1.)),w=u<.5f?u*2:2-u*2,t=sat((w-.06f)/.88f);return t*t*(3-2*t);}
};
template<class Painter> void railway(Painter& p,const City& c,int ix,int iz,int lod){
 const auto mine=[&](float x,float z){return Stream::grid(x)==ix&&Stream::grid(z)==iz;};
 for(const auto& t:rails().tracks)for(size_t k=0;k+1<t.points.size();k++){
  const P3& a=t.points[k];const P3& b=t.points[k+1];if(!mine(.5f*(a.x+b.x),.5f*(a.z+b.z)))continue;
  const float l=std::max(.01f,std::hypot(b.x-a.x,b.z-a.z)),rx=(b.z-a.z)/l,rz=-(b.x-a.x)/l,earth=c.terrain(a.x,a.z);
  if(t.mono())p.bar(a,b,.43f,-1.5f,0,0xa9a8a2);
  else{p.bar(a,b,2.1f,-.75f,-.18f,0x8d8e8c);if(!lod)for(int s:{-1,1})p.bar({a.x+rx*.72f*s,a.y,a.z+rz*.72f*s},{b.x+rx*.72f*s,b.y,b.z+rz*.72f*s},.04f,-.18f,0,0x74706a);}
  // What is above and below this point decides how it is held up.
  float deck=1e9f;bool street=false;
  for(const auto& s:c.segs[c.bucket(a.x,a.z)]){const auto& e=c.edges[s.edge];const P3& u=c.at(e,s.k);const P3& v=c.at(e,s.k+1);const float vx=v.x-u.x,vz=v.z-u.z,q=sat(((a.x-u.x)*vx+(a.z-u.z)*vz)/std::max(1e-4f,vx*vx+vz*vz)),d=std::hypot(a.x-u.x-q*vx,a.z-u.z-q*vz)-e.width*.5f,y=u.y+q*(v.y-u.y);
   if(d<3.f&&y>a.y+3.f)deck=std::min(deck,y);if(d<1.3f&&y<a.y-2.f&&!e.tunnel())street=true;if(d<1.6f&&std::abs(y-a.y)<2.5f)street=true;}
  if(deck<a.y+15.f){ // Steel frame under the road deck.
   if(lod>1){p.bar(a,b,3.f,-1.f,-.4f,0xa43a2c);if(k%2==0)p.bar({a.x-.3f,a.y,a.z},{a.x+.3f,a.y,a.z},2.6f,-.8f,deck-a.y-1.1f,0xa43a2c);continue;}
   for(int s:{-1,1}){const P3 o{a.x+rx*3.f*s,a.y,a.z+rz*3.f*s},o2{b.x+rx*3.f*s,b.y,b.z+rz*3.f*s};
    p.bar({o.x-.18f,o.y,o.z},{o.x+.18f,o.y,o.z},.18f,-.8f,deck-a.y-1.1f,0xa43a2c);p.bar(o,o2,.2f,-1.f,-.5f,0xa43a2c);
    if(!lod){const P3 hi{o2.x,o2.y+deck-a.y-1.4f,o2.z};p.quad({o.x,o.y-.6f,o.z},{o.x,o.y-.2f,o.z},{hi.x,hi.y,hi.z},{hi.x,hi.y-.4f,hi.z},0xa43a2c);}}
   continue;
  }
  if(street||(lod>1&&k%2)||a.y-earth<2.5f||(earth<-1&&k%4))continue;
  const float r=earth<-1?1.4f:.85f;p.bar({a.x-r,earth-2,a.z},{a.x+r,earth-2,a.z},r,0,a.y-(t.mono()?1.5f:.75f)-earth+2,0x9a9993,0,true);
  p.bar({a.x-rx*1.3f,a.y,a.z-rz*1.3f},{a.x+rx*1.3f,a.y,a.z+rz*1.3f},.7f,t.mono()?-2.4f:-1.6f,t.mono()?-1.45f:-.7f,0xa09f99,0,true);
 }
 // Ropes in short straight pieces, a hall and a gantry at each end.
 if(c.id)return; // The cable car is Chongqing's.
 for(int side:{-1,1})for(int k=0;k<96;k+=1+(lod>1)){const P3 a=Ropeway::at(c,k/96.f,float(side)),b=Ropeway::at(c,(k+1+(lod>1))/96.f,float(side));if(!mine(.5f*(a.x+b.x),.5f*(a.z+b.z)))continue;
  const float w=lod>1?.3f:lod?.17f:.055f;for(float o:{-.45f,.45f})if(!lod||o<0)p.bar({a.x+o*.48f,a.y,a.z+o*.88f},{b.x+o*.48f,b.y,b.z+o*.88f},w,-w,w,0x2e3136);}
 for(int end:{0,1}){const P3 q=Ropeway::at(c,float(end),0);if(!mine(q.x,q.z))continue;const float g=c.terrain(q.x,q.z);
  const float dx=(Ropeway::bx-Ropeway::ax)/Ropeway::Span,dz=(Ropeway::bz-Ropeway::az)/Ropeway::Span,out=end?1.f:-1.f;const P3 back{q.x+dx*out*13.f,q.y,q.z+dz*out*13.f};
  p.bar({q.x,g,q.z},{back.x,g,back.z},8.5f,-1,q.y-g+3.f,0xb9b2a4,0,true);p.bar({q.x-dx*out*.2f,q.y,q.z-dz*out*.2f},{back.x,q.y,back.z},8.8f,3.f,3.7f,0x7e2f28,0,true);
  p.bar({q.x-dz*8.6f,q.y+2.5f,q.z+dx*8.6f},{q.x+dz*8.6f,q.y+2.5f,q.z-dx*8.6f},.3f,-.2f,.2f,0xffc36b,3,true);}
}
// Moving parts go with the traffic, in the city's own metres.
struct Trains {
 static uint32_t paint(int line){return line==2?0x2f9d5a:line==3?0x2b62b4:line==6?0xd4568e:line==10?0x6a4fa0:0xe0a92e;}
 static constexpr size_t Most=9000;
 static void car(std::vector<V>& out,P3 a,P3 b,uint32_t stripe,bool dark,bool nose,bool tail,bool mono,int detail){
  const float l=std::max(.1f,std::hypot(b.x-a.x,b.z-a.z)),fx=(b.x-a.x)/l,fz=(b.z-a.z)/l,rx=fz,rz=-fx,rise=(b.y-a.y)/l;
  auto at=[&](float s,float w,float h){return P3{a.x+fx*s+rx*w,a.y+rise*s+h,a.z+fz*s+rz*w};};
  auto quad=[&](P3 q0,P3 q1,P3 q2,P3 q3,uint32_t rgb,uint32_t kind){const float ux=q1.x-q0.x,uy=q1.y-q0.y,uz=q1.z-q0.z,vx=q2.x-q0.x,vy=q2.y-q0.y,vz=q2.z-q0.z;float x=uy*vz-uz*vy,y=uz*vx-ux*vz,z=ux*vy-uy*vx;const float n=1.f/std::max(1e-6f,std::sqrt(x*x+y*y+z*z));x*=n;y*=n;z*=n;
   for(const P3& p:{q0,q1,q2,q0,q2,q3})out.push_back({p.x,p.y,p.z,rgb,x,y,z,kind});};
  const float low=mono?-1.15f:.35f,floor_=mono?.55f:1.15f,s0=.35f,s1=l-.35f,W=1.45f;
  // Height, half width and colour of each band from the skirt to the roof.
  const struct {float h,w;uint32_t rgb;} band[]={{low,1.36f,0},{floor_-.55f,W,0x9da3a8},{floor_-.30f,W,0xe9ecee},{floor_+.02f,W,stripe},{floor_+.55f,W,0xe9ecee},{floor_+1.55f,W-.03f,0x15191f},{floor_+2.05f,W-.14f,0xe9ecee},{floor_+2.42f,.95f,0xc9ced2}};
  for(int side:{-1,1})for(int i=1;i<8;i++){const auto& u=band[i-1];const auto& v=band[i];const P3 q0=at(s0,u.w*side,u.h),q1=at(s0,v.w*side,v.h),q2=at(s1,v.w*side,v.h),q3=at(s1,u.w*side,u.h);
   if(i!=5||detail==0){if(side>0)quad(q0,q1,q2,q3,v.rgb,i==5?4:0);else quad(q3,q2,q1,q0,v.rgb,i==5?4:0);}else if(side>0)quad(q0,q1,q2,q3,dark?0xffe2b4:v.rgb,dark?3:4);else quad(q3,q2,q1,q0,dark?0xffe2b4:v.rgb,dark?3:4);}
  if(detail==0){ // Single windows and doors with the light of the saloon.
   const int n=6;for(int side:{-1,1})for(int i=0;i<n;i++){const bool door=i==1||i==4;const float w0=s0+.5f+(s1-s0-1.f)*(i+.08f)/n,w1=s0+.5f+(s1-s0-1.f)*(i+.92f)/n,h0=floor_+(door?-.25f:.60f),h1=floor_+1.50f,o=(W+.012f)*side;
    const P3 q0=at(w0,o,h0),q1=at(w0,o,h1),q2=at(w1,o,h1),q3=at(w1,o,h0);const uint32_t rgb=dark?door?0xe9c79a:0xffe6bd:0x2a3a48;if(side>0)quad(q0,q1,q2,q3,rgb,dark?3:5);else quad(q3,q2,q1,q0,rgb,dark?3:5);}
  }
  quad(at(s0,-.95f,band[7].h),at(s1,-.95f,band[7].h),at(s1,.95f,band[7].h),at(s0,.95f,band[7].h),0xb9bec2,0);
  for(int e:{0,1}){const bool end=e?nose:tail;const float s=e?s1:s0,o=end?(e?.55f:-.55f):0.f;
   auto face=[&](float h0,float h1,float w0,float w1,float o0,float o1,uint32_t rgb,uint32_t kind){const P3 q0=at(s+o0,-w0,h0),q1=at(s+o1,-w1,h1),q2=at(s+o1,w1,h1),q3=at(s+o0,w0,h0);if(e)quad(q0,q3,q2,q1,rgb,kind);else quad(q0,q1,q2,q3,rgb,kind);};
   face(low,floor_+.45f,1.36f,W,o*.7f,o,end?stripe:0x4b5055,0);face(floor_+.45f,floor_+1.75f,W,1.36f,o,o*.55f,end?0x11151a:0x4b5055,end?4:0);face(floor_+1.75f,band[7].h,1.36f,.95f,o*.55f,0,0xe9ecee,0);
   if(end)for(int k:{-1,1}){const P3 q=at(s+o+(e?.03f:-.03f),k*.95f,floor_+.05f);const float w=.2f;const P3 q0{q.x-rx*w,q.y-.09f,q.z-rz*w},q1{q.x-rx*w,q.y+.09f,q.z-rz*w},q2{q.x+rx*w,q.y+.09f,q.z+rz*w},q3{q.x+rx*w,q.y-.09f,q.z+rz*w};if(e)quad(q0,q3,q2,q1,0xfff6e0,3);else quad(q0,q1,q2,q3,0xff2a1c,3);}
  }
 }
 // eye: where the camera looks from; sa, ca its direction.
 static void draw(const City& c,double clock,bool dark,float x,float z,float sa,float ca,std::vector<V>& out,size_t room){
  if(!c.ready)return;const size_t limit=out.size()+std::min(room,Most);
  auto seen=[&](const P3& q,float far){const float dx=q.x-x,dz=q.z-z,d=dx*sa+dz*ca;return dx*dx+dz*dz<far*far&&d>-25.f&&std::abs(dx*ca-dz*sa)<(d+45.f)*1.5f;};
  int n=0;for(const auto& t:rails().tracks){n++;
   const int cars=t.mono()?6:6;const float each=t.mono()?14.6f:19.6f,whole=cars*each,loop=t.length()+whole+260.f+70.f*(n%4);
   const float head=float(std::fmod(clock*(t.mono()?21.:23.)+n*431.,loop));
   for(int k=0;k<cars;k++){const float s1=head-k*each,s0=s1-each+.5f;if(s0<0||s1>t.length())continue;
    const P3 a=t.at(s0),b=t.at(s1);if(!seen(a,1100.f)&&!seen(b,1100.f))continue;if(out.size()+900>limit)return;
    const float d=std::hypot(a.x-x,a.z-z);car(out,a,b,paint(t.line),dark,k==0,k==cars-1,t.mono(),d<150.f?0:1);}
  }
  if(c.id)return;
  const float t=Ropeway::place(clock);
  for(int side:{-1,1}){const P3 q=Ropeway::at(c,side<0?t:1-t,float(side));if(!seen(q,1500.f)||out.size()+700>limit)continue;
   const float dx=(Ropeway::bx-Ropeway::ax)/Ropeway::Span,dz=(Ropeway::bz-Ropeway::az)/Ropeway::Span;const P3 a{q.x-dx*2.6f,q.y-5.1f,q.z-dz*2.6f},b{q.x+dx*2.6f,q.y-5.1f,q.z+dz*2.6f};
   car(out,a,b,0xc8372d,dark,false,false,false,0);
   auto post=[&](P3 lo,P3 hi,float w){const P3 e[4]={{lo.x-w,lo.y,lo.z},{lo.x+w,lo.y,lo.z},{hi.x+w,hi.y,hi.z},{hi.x-w,hi.y,hi.z}},f[4]={{lo.x,lo.y,lo.z-w},{lo.x,lo.y,lo.z+w},{hi.x,hi.y,hi.z+w},{hi.x,hi.y,hi.z-w}};for(auto* s:{e,f})for(int i:{0,1,2,0,2,3})out.push_back({s[i].x,s[i].y,s[i].z,0x3a3f45,0,0,1,0});};
   post({q.x,q.y-1.6f,q.z},{q.x,q.y+.1f,q.z},.16f);post({q.x-dx*1.6f,q.y,q.z-dz*1.6f},{q.x+dx*1.6f,q.y+.02f,q.z+dz*1.6f},.14f);}
 }
};
}}
