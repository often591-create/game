#pragma once
#include "Mesh.h"
#include "../Source/NeonDrive/RoadSim.h"
// What fights and crashes leave to be seen: dents, burnt paint, fire, smoke.
namespace ND { namespace WarPaint {
inline uint32_t dim(uint32_t c,float k){return uint32_t((c>>16&255)*k)<<16|uint32_t((c>>8&255)*k)<<8|uint32_t((c&255)*k);}
inline uint32_t blend(uint32_t a,uint32_t b,float t){auto m=[&](int s){return uint32_t((a>>s&255)*(1-t)+(b>>s&255)*t)<<s;};return m(16)|m(8)|m(0);}
inline float cell(int a,int b,int c){uint32_t h=uint32_t(a)*73856093u^uint32_t(b)*19349663u^uint32_t(c)*83492791u;h*=2654435761u;h^=h>>15;return float(h>>8&0xffff)/65535.f;}
inline float crumple(float a,float b,float c){return cell(int(std::floor(a*9)),int(std::floor(b*9)),int(std::floor(c*9)));}
// Smooth noise, so panels that share an edge keep sharing it.
inline float folds(float x,float y,float z){
 const int i=int(std::floor(x)),j=int(std::floor(y)),k=int(std::floor(z));float u=x-i,v=y-j,w=z-k;u=u*u*(3-2*u);v=v*v*(3-2*v);w=w*w*(3-2*w);
 auto e=[&](int a,int b){return cell(i,j+a,k+b)*(1-u)+cell(i+1,j+a,k+b)*u;};
 return (e(0,0)*(1-v)+e(1,0)*v)*(1-w)+(e(0,1)*(1-v)+e(1,1)*v)*w;
}
// How sheet metal gives: whatever stood beyond the thing that was hit is
// pushed back to it, what is behind that folds up, most at the front of the
// crumple zone. Bonnets buckle upwards, the sides are squeezed outwards, and
// the roof and the floor, which are stiffer, move least.
struct Bend {float x,y,z,mark;};
inline Bend bend(float x,float y,float z,const Dent* d,int n){
 Bend q{x,y,z,0};
 for(int k=0;k<n;k++){
  const auto& e=d[k];if(e.deep<.006f)continue;
  const float in=(q.x-e.x)*e.nx+(q.z-e.z)*e.nz,side=(q.x-e.x)*e.nz-(q.z-e.z)*e.nx,zone=.42f+e.deep*2.1f;if(in>zone)continue;
  float across=std::abs(side)/(e.wide*1.35f);if(across>=1)continue;across=1-across*across;across*=across*(3-2*across)*.55f+.45f;
  const float tall=q.y<.95f?1.f:1.f-.80f*sat((q.y-.95f)/.35f),low=.72f+.28f*sat(q.y/.35f),u=sat(1.f-in/zone);
  const float w=across*tall*low,wave=folds(q.x*5.3f+11,q.y*6.1f+7,q.z*5.3f+3)-.5f,fine=folds(q.x*13.f+1,q.y*12.f+5,q.z*13.f+9)-.5f;
  const float back=e.deep*w*std::pow(u,1.25f)*(1.f+.55f*wave)+e.deep*w*u*.16f*fine;
  const float buckle=e.deep*w*std::sin(3.14159f*std::min(1.f,u*1.05f));
  q.x+=e.nx*back+e.nz*(side<0?-1.f:1.f)*buckle*.20f;q.z+=e.nz*back-e.nx*(side<0?-1.f:1.f)*buckle*.20f;
  q.y+=(q.y>.52f?.33f*(1.f+1.1f*wave):-.10f)*buckle*(q.y>1.f?.35f:1.f);
  q.y=std::max(q.y,.06f);
  q.mark=std::max(q.mark,w*u*std::min(1.f,e.deep*5.f));
 }
 return q;
}
// Reshapes the body that was appended last. Big panels are cut up first, or
// they would stay flat between their corners.
inline void crush(std::vector<V>& v,size_t from,float X0,float Y0,float Z0,float angle,const Dent* d,int n,float grain){
 float deepest=0;for(int k=0;k<n;k++)deepest=std::max(deepest,d[k].deep);if(deepest<.006f||from>=v.size())return;
 const float s=std::sin(angle),c=std::cos(angle);
 struct T {V a[3];int level;};static thread_local std::vector<V> out;static thread_local std::vector<T> todo;out.clear();
 auto near_=[&](const V& p){for(int k=0;k<n;k++){const auto& e=d[k];const float in=(p.x-e.x)*e.nx+(p.z-e.z)*e.nz,side=(p.x-e.x)*e.nz-(p.z-e.z)*e.nx;if(in<.5f+e.deep*2.1f&&std::abs(side)<e.wide*1.35f+.05f)return true;}return false;};
 for(size_t i=from;i+2<v.size();i+=3){
  T t;t.level=0;for(int k=0;k<3;k++){V p=v[i+k];const float X=p.x-X0,Z=p.z-Z0;p.x=X*c-Z*s;p.z=X*s+Z*c;p.y-=Y0;const float nx=p.nx*c-p.nz*s,nz=p.nx*s+p.nz*c;p.nx=nx;p.nz=nz;t.a[k]=p;}
  const V mid{(t.a[0].x+t.a[1].x+t.a[2].x)/3,0,(t.a[0].z+t.a[1].z+t.a[2].z)/3,0,0,0,0,0};
  if(!near_(t.a[0])&&!near_(t.a[1])&&!near_(t.a[2])&&!near_(mid)){out.insert(out.end(),v.begin()+i,v.begin()+i+3);continue;}
  todo.clear();todo.push_back(t);
  while(!todo.empty()){
   T q=todo.back();todo.pop_back();
   float best=0;int e=0;for(int k=0;k<3;k++){const V& a=q.a[k];const V& b=q.a[(k+1)%3];const float l=(a.x-b.x)*(a.x-b.x)+(a.y-b.y)*(a.y-b.y)+(a.z-b.z)*(a.z-b.z);if(l>best){best=l;e=k;}}
   if(best>grain*grain&&q.level<8){
    const V& a=q.a[e];const V& b=q.a[(e+1)%3];V m=a;m.x=(a.x+b.x)*.5f;m.y=(a.y+b.y)*.5f;m.z=(a.z+b.z)*.5f;m.nx=(a.nx+b.nx)*.5f;m.ny=(a.ny+b.ny)*.5f;m.nz=(a.nz+b.nz)*.5f;
    T l=q,r=q;l.level=r.level=q.level+1;l.a[(e+1)%3]=m;r.a[e]=m;todo.push_back(r);todo.push_back(l);continue;
   }
   float mark=0,moved=0;V w[3];
   for(int k=0;k<3;k++){const V& p=q.a[k];const Bend b=bend(p.x,p.y,p.z,d,n);w[k]=p;w[k].x=b.x;w[k].y=b.y;w[k].z=b.z;mark+=b.mark/3;moved+=std::abs(b.x-p.x)+std::abs(b.y-p.y)+std::abs(b.z-p.z);}
   if(moved>.02f){
    const float ax=w[1].x-w[0].x,ay=w[1].y-w[0].y,az=w[1].z-w[0].z,bx=w[2].x-w[0].x,by=w[2].y-w[0].y,bz=w[2].z-w[0].z;
    float nx=ay*bz-az*by,ny=az*bx-ax*bz,nz=ax*by-ay*bx;const float l=std::sqrt(nx*nx+ny*ny+nz*nz);
    if(l>1e-7f){const float ex=q.a[0].nx+q.a[1].nx+q.a[2].nx,ey=q.a[0].ny+q.a[1].ny+q.a[2].ny,ez=q.a[0].nz+q.a[1].nz+q.a[2].nz;
     const float ux=q.a[1].x-q.a[0].x,uy=q.a[1].y-q.a[0].y,uz=q.a[1].z-q.a[0].z,vx=q.a[2].x-q.a[0].x,vy=q.a[2].y-q.a[0].y,vz=q.a[2].z-q.a[0].z;
     const float sign=((uy*vz-uz*vy)*ex+(uz*vx-ux*vz)*ey+(ux*vy-uy*vx)*ez<0?-1.f:1.f)/l,t=sat(moved*4.f);
     for(auto& p:w){p.nx+=(nx*sign-p.nx)*t;p.ny+=(ny*sign-p.ny)*t;p.nz+=(nz*sign-p.nz)*t;const float m=1.f/std::max(1e-4f,std::sqrt(p.nx*p.nx+p.ny*p.ny+p.nz*p.nz));p.nx*=m;p.ny*=m;p.nz*=m;}}
   }
   if(mark>.03f){
    const V& p=q.a[0];const float mx=(q.a[0].x+q.a[1].x+q.a[2].x)/3,my=(q.a[0].y+q.a[1].y+q.a[2].y)/3,mz=(q.a[0].z+q.a[1].z+q.a[2].z)/3;
    const float worn=folds(mx*4.1f,my*15.f,mz*4.1f)*.6f+folds(mx*17.f+3,my*21.f,mz*17.f)*.4f,wear=mark*.62f+worn-1.02f;uint32_t rgb=p.rgb,kind=p.kind;
    if(kind==3||(kind>=20&&kind<=30)){if(mark>.22f){kind=0;rgb=worn>.55f?0xaab4b8:0x15171a;}} // A smashed lamp.
    else if(kind==5){if(mark>.10f){kind=0;rgb=worn>.50f?blend(0x24303a,0xd5e0e4,sat(worn*1.5f-.35f)):0x0d1114;}} // Crazed glass.
    else{const bool painted=(rgb>>16&255)+(rgb>>8&255)+(rgb&255)>150;
     if(wear>.16f)rgb=painted?blend(rgb,wear>.26f?0x8e9297:0x3d3f42,sat((wear-.16f)*9.f)*.85f):dim(rgb,.8f);else rgb=dim(rgb,1.f-.30f*mark);}
    for(auto& r:w){r.rgb=rgb;r.kind=kind;}
   }
   for(auto& p:w){const float X=p.x,Z=p.z,nx=p.nx,nz=p.nz;p.x=X0+X*c+Z*s;p.z=Z0+Z*c-X*s;p.y+=Y0;p.nx=nx*c+nz*s;p.nz=nz*c-nx*s;out.push_back(p);}
  }
 }
 v.resize(from);v.insert(v.end(),out.begin(),out.end());
}
inline void burnt(std::vector<V>& v,size_t from){
 for(size_t i=from;i<v.size();i++){auto& q=v[i];if(q.kind==3||(q.kind>=20&&q.kind<=30))q.kind=0;q.rgb=dim(q.rgb,.10f)+0x0c0a09;}
}
// A soft disc that faces the camera. Kind 95 adds light, kind 92 is smoke.
inline void disc(std::vector<V>& out,const float* eye,float x,float y,float z,float size,uint32_t rgb,float a,uint32_t kind){
 const float X=x-eye[0],Y=y-eye[1],Z=z-eye[2],flat=std::max(.1f,std::hypot(X,Z)),d=std::sqrt(flat*flat+Y*Y);if(flat<1.4f||a<=.004f)return;
 a*=sat((flat-1.4f)*.4f)*sat(flat/(size*1.6f+.1f)); const float rx=Z/flat,rz=-X/flat,ux=-X*Y/(flat*d),uy=flat/d,uz=-Z*Y/(flat*d);
 auto at=[&](float i,float j){out.push_back({x+(rx*i+ux*j)*size,y+uy*j*size,z+(rz*i+uz*j)*size,rgb,i,j,a,kind});};
 at(-1,-1);at(1,-1);at(1,1);at(1,1);at(-1,1);at(-1,-1);
}
inline void fire(const Game& g,std::vector<V>& out,const float* eye,float lift){
 for(const auto& f:g.fires){
  if(f.age>2.6f)continue;const float t=f.age,y=f.y,k=f.size;
  // Discs that reach into the road would end in a straight line. Keep them above it.
  auto up_=[&](float Y,float size){return std::max(Y,y-.9f+size*.80f);};
  // A flash, then a ball of fire that tears up into smoke.
  if(t<.16f)disc(out,eye,f.x,up_(y+.4f,(2.f+11.f*t)*k),f.z,(2.f+11.f*t)*k,0xffe6b8,1.7f*(1-t/.16f),95);
  for(int i=0;i<7;i++){const float h=crumple(i*1.3f+f.x,i*2.1f,f.z),q=crumple(i*2.7f,f.z,i*.9f),a=i*.9f+h*5,o=(.5f+3.3f*std::min(1.f,t*3.2f)+.8f*t)*k*(.35f+.65f*q),up=t*(2.1f+2.f*h)*k;
   const float x=f.x+std::cos(a)*o*.8f,z=f.z+std::sin(a)*o*.8f,Y=y+.3f+o*.45f*h+up;
   disc(out,eye,x,up_(Y,(1.1f+2.6f*std::sqrt(t))*k),z,(1.1f+2.6f*std::sqrt(t))*k,0x010101,.50f*sat(t*5.f)*sat((2.6f-t)*.5f),92);
   if(t<.75f)disc(out,eye,x,up_(Y,(.8f+1.7f*std::sqrt(t))*k),z,(.8f+1.7f*std::sqrt(t))*k,i&1?0xff6a1a:0xffa63c,1.05f*sat(1.f-t/.75f),95);}
 }
 // Burning wrecks, and the player's bonnet when the engine suffers.
 auto plume=[&](float x,float y,float z,float strength,float seed,float vx=0,float vz=0){
  for(int i=0;i<11;i++){const uint32_t tone=strength>.75f?0x003000:0x009000;const float t=std::fmod(g.clock*.55f+i/11.f+seed,1.f),w=std::sin(seed*40+i*2.4f),h=std::cos(seed*23+i*1.7f);
   disc(out,eye,x+w*(.16f+.5f*t)+.5f*t-vx*t*.55f,y+.1f+3.4f*t*(1-.3f*t),z+h*(.16f+.5f*t)-vz*t*.55f,.22f+1.35f*t,tone,strength*1.15f*sat(t*9.f)*(1-t),92);}
  if(strength>.55f)for(int i=0;i<3;i++){const float t=std::fmod(g.clock*1.9f+i/3.f+seed,1.f);disc(out,eye,x+.3f*std::sin(i*9+seed*30),y+.1f+1.1f*t,z+.3f*std::cos(i*7+seed*20),.55f*(1.1f-t),i&1?0xff6a1c:0xffb040,1.5f*(1-t),95);}
 };
 for(int i=0;i<g.slots;i++){const auto& e=g.cars[i];if(e.type||e.harm<50||std::hypot(e.x-g.x,e.z-g.z)>120.f)continue;plume(e.x+std::sin(e.dir)*1.1f,(g.real()?e.y:0.f)+.95f,e.z+std::cos(e.dir)*1.1f,.75f*sat(e.wreck),i*.137f);}
 if(g.fragile&&(g.health<62||g.stall>0))plume(g.x+std::sin(g.angle)*1.45f,lift+.85f,g.z+std::cos(g.angle)*1.45f,g.stall>0?.9f:.80f*sat((66-g.health)/48.f)*(g.health<25?1.f:.68f),.31f,std::sin(g.heading)*std::max(0.f,g.speed)*.6f,std::cos(g.heading)*std::max(0.f,g.speed)*.6f);
}
}}
