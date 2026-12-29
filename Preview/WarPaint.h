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
 Bend q{x,y,z,0};float wave=9,fine=0;
 for(int k=0;k<n;k++){
  const auto& e=d[k];if(e.deep<.006f)continue;
  const float in=(q.x-e.x)*e.nx+(q.z-e.z)*e.nz,side=(q.x-e.x)*e.nz-(q.z-e.z)*e.nx,zone=.42f+e.deep*2.1f;if(in>zone)continue;
  // As broad as the thing itself, and the metal round it is dragged along.
  const float edge=.16f+e.deep*.55f;float across=1.f-sat((std::abs(side)-e.wide)/edge);if(across<=0)continue;across*=across*(3-2*across);
  float level=1.f-sat((std::abs(q.y-e.y)-e.tall*.5f)/(.14f+e.deep*.4f));if(level<=0)continue;across*=level*level*(3-2*level);
  const float tall=q.y<.95f?1.f:1.f-.80f*sat((q.y-.95f)/.35f),low=.72f+.28f*sat(q.y/.35f),u=sat(1.f-in/zone);
  const float w=across*tall*low;
  if(wave>8){wave=folds(x*5.3f+11,y*6.1f+7,z*5.3f+3)-.5f;fine=folds(x*13.f+1,y*12.f+5,z*13.f+9)-.5f;}
  const float back=e.deep*w*std::pow(u,1.25f)*(1.f+.55f*wave)+e.deep*w*u*.16f*fine;
  const float buckle=e.deep*w*std::sin(3.14159f*std::min(1.f,u*1.05f));
  q.x+=e.nx*back+e.nz*(side<0?-1.f:1.f)*buckle*.20f;q.z+=e.nz*back-e.nx*(side<0?-1.f:1.f)*buckle*.20f;
  q.y+=(q.y>.52f?.33f*(1.f+1.1f*wave):-.10f)*buckle*(q.y>1.f?.35f:1.f);
  q.y=std::max(q.y,.06f);
  q.mark=std::max(q.mark,w*u*std::min(1.f,e.deep*5.f));
 }
 return q;
}
// The result of one crash, kept until the next. Every vertex is remembered as
// a place on the panel it was cut from plus how far it was pushed, so wheels
// still turn and the body still leans.
struct Pressed {
 struct Point {float a,b,x,y,z,nx,ny,nz;uint32_t rgb,kind;};
 struct Panel {uint32_t first,count;};      // No points: as it was.
 uint64_t key=0,pierced=0;std::vector<V> rims;std::vector<Panel> panels;std::vector<Point> points;
};
inline uint64_t keyOf(const Dent* d,int n,size_t size,float grain){
 uint64_t h=1469598103934665603ull;auto add=[&](const void* p,size_t c){for(size_t i=0;i<c;i++){h^=static_cast<const unsigned char*>(p)[i];h*=1099511628211ull;}};
 add(d,sizeof(Dent)*n);add(&size,sizeof size);add(&grain,sizeof grain);return h|1;
}
// Reshapes the body that was appended last. Big panels are cut up first, or
// they would stay flat between their corners.
inline void crush(std::vector<V>& v,size_t from,float X0,float Y0,float Z0,float angle,const Dent* d,int n,float grain,size_t extra,Pressed& kept){
 float deepest=0;for(int k=0;k<n;k++)deepest=std::max(deepest,d[k].deep);if(deepest<.006f||from>=v.size())return;
 const float s=std::sin(angle),c=std::cos(angle);const size_t most=v.size()-from+extra; // Never more than was set aside for it.
 static thread_local std::vector<V> out;out.clear();
 auto local=[&](V p){const float X=p.x-X0,Z=p.z-Z0,nx=p.nx,nz=p.nz;p.x=X*c-Z*s;p.z=X*s+Z*c;p.y-=Y0;p.nx=nx*c-nz*s;p.nz=nx*s+nz*c;return p;};
 const uint64_t key=keyOf(d,n,v.size()-from,grain);
 if(kept.key==key){
  out.reserve(v.size()-from+extra);
  for(size_t i=from,k=0;i+2<v.size();i+=3,k++){
   const auto& e=kept.panels[k];if(!e.count){out.push_back(v[i]);out.push_back(v[i+1]);out.push_back(v[i+2]);continue;}
   const V p=v[i],q=v[i+1],w=v[i+2];
   for(uint32_t m=e.first;m<e.first+e.count;m++){const auto& o=kept.points[m];const float g=1-o.a-o.b;
    out.push_back({p.x*o.a+q.x*o.b+w.x*g+o.x*c+o.z*s,p.y*o.a+q.y*o.b+w.y*g+o.y,p.z*o.a+q.z*o.b+w.z*g+o.z*c-o.x*s,o.rgb,o.nx*c+o.nz*s,o.ny,o.nz*c-o.nx*s,o.kind});}
  }
  v.resize(from);v.insert(v.end(),out.begin(),out.end());return;
 }
 kept.key=key;kept.panels.clear();kept.points.clear();
 struct T {V a[3];float b[3][2];int level;};static thread_local std::vector<T> todo;
 auto near_=[&](const V& p){for(int k=0;k<n;k++){const auto& e=d[k];const float in=(p.x-e.x)*e.nx+(p.z-e.z)*e.nz,side=(p.x-e.x)*e.nz-(p.z-e.z)*e.nx;if(in<.5f+e.deep*2.1f&&std::abs(side)<e.wide+.24f+e.deep*.55f)return true;}return false;};
 for(size_t i=from;i+2<v.size();i+=3){
  T t;t.level=0;for(int k=0;k<3;k++){t.a[k]=local(v[i+k]);t.b[k][0]=k==0;t.b[k][1]=k==1;}
  kept.panels.push_back({uint32_t(kept.points.size()),0});
  const V mid{(t.a[0].x+t.a[1].x+t.a[2].x)/3,0,(t.a[0].z+t.a[1].z+t.a[2].z)/3,0,0,0,0,0};
  if(!near_(t.a[0])&&!near_(t.a[1])&&!near_(t.a[2])&&!near_(mid)){out.insert(out.end(),v.begin()+i,v.begin()+i+3);continue;}
  todo.clear();todo.push_back(t);
  while(!todo.empty()){
   T q=todo.back();todo.pop_back();
   float best=0;int e=0;for(int k=0;k<3;k++){const V& a=q.a[k];const V& b=q.a[(k+1)%3];const float l=(a.x-b.x)*(a.x-b.x)+(a.y-b.y)*(a.y-b.y)+(a.z-b.z)*(a.z-b.z);if(l>best){best=l;e=k;}}
   if(best>grain*grain&&q.level<8&&out.size()+todo.size()*3+(v.size()-i)<most){
    const V& a=q.a[e];const V& b=q.a[(e+1)%3];V m=a;m.x=(a.x+b.x)*.5f;m.y=(a.y+b.y)*.5f;m.z=(a.z+b.z)*.5f;m.nx=(a.nx+b.nx)*.5f;m.ny=(a.ny+b.ny)*.5f;m.nz=(a.nz+b.nz)*.5f;
    T l=q,r=q;l.level=r.level=q.level+1;l.a[(e+1)%3]=m;r.a[e]=m;for(int h=0;h<2;h++)l.b[(e+1)%3][h]=r.b[e][h]=(q.b[e][h]+q.b[(e+1)%3][h])*.5f;todo.push_back(r);todo.push_back(l);continue;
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
   for(int k=0;k<3;k++){const V& p=w[k];kept.points.push_back({q.b[k][0],q.b[k][1],p.x-q.a[k].x,p.y-q.a[k].y,p.z-q.a[k].z,p.nx,p.ny,p.nz,p.rgb,p.kind});kept.panels.back().count++;}
   for(auto& p:w){const float X=p.x,Z=p.z,nx=p.nx,nz=p.nz;p.x=X0+X*c+Z*s;p.z=Z0+Z*c-X*s;p.y+=Y0;p.nx=nx*c+nz*s;p.nz=nz*c-nx*s;out.push_back(p);}
  }
 }
 v.resize(from);v.insert(v.end(),out.begin(),out.end());
}
// --- the weapons themselves
// Where they sit on this car: on the bonnet beside the middle, and on the roof
// or, on an open car, behind the seats. Measured once on the undamaged body.
static constexpr float Ahead=.17f; // Clear of the windscreen.
struct Mount {
 int model=-1;float hood=.9f,top=1.35f,back=-.2f;
 float feet[2][2]{};   // The bonnet under the legs of each gun: outer, inner by front, rear.
 float rack[2]{};      // The roof or deck under the front and rear legs of the launcher.
};
// Height of the bodywork straight above a spot, measured on its own panels.
inline float skin(const std::vector<std::array<float,9>>& t,float r,float f,float most,float miss){
 float best=-1;
 for(const auto& q:t){
  const float den=(q[4]-q[7])*(q[0]-q[6])+(q[6]-q[3])*(q[1]-q[7]);if(std::abs(den)<1e-7f)continue;
  const float a=((q[4]-q[7])*(r-q[6])+(q[6]-q[3])*(f-q[7]))/den,b=((q[7]-q[1])*(r-q[6])+(q[0]-q[6])*(f-q[7]))/den;if(a<0||b<0||a+b>1)continue;
  const float y=a*q[2]+b*q[5]+(1-a-b)*q[8];if(y<most)best=std::max(best,y);
 }
 return best<0?miss:best;
}
inline void measure(Mount& m,const Game& g,const std::vector<V>& v,size_t from,float lift){
 if(m.model==g.model)return;
 m.model=g.model;const float a=g.angle+g.slip,s=std::sin(a),c=std::cos(a);
 std::vector<std::array<float,9>> t;t.reserve((v.size()-from)/3);
 for(size_t i=from;i+2<v.size();i+=3){std::array<float,9> q;for(int k=0;k<3;k++){const float X=v[i+k].x-g.x,Z=v[i+k].z-g.z;q[k*3]=X*c-Z*s;q[k*3+1]=X*s+Z*c;q[k*3+2]=v[i+k].y-lift;}t.push_back(q);}
 float hood=0;for(float f:{1.02f,1.2f,1.4f,1.6f,1.85f})for(float r:{.44f,.56f})hood=std::max(hood,skin(t,r,f,1.5f,.8f));
 m.hood=sat(hood,.62f,1.30f);
 for(int k=0;k<2;k++)for(int e=0;e<2;e++)m.feet[k][e]=skin(t,k?.40f:.60f,(e?1.02f:1.36f)+Ahead,m.hood+.02f,m.hood-.05f);
 const bool open=g.model==12||g.model==3;m.back=open?-1.42f:-.30f;
 for(int e=0;e<2;e++)m.rack[e]=skin(t,.33f,m.back+(e?-.24f:.24f),2.4f,open?.95f:1.3f);
 m.top=std::max(m.rack[0],m.rack[1]);
}
// A ring of points swept from one radius to another along the car.
struct Frame3 {float x,y,z,s,c;};
inline void tube(std::vector<V>& out,const Frame3& o,float r,float y,float f0,float f1,float a0,float a1,uint32_t rgb,int sides=10,float roll=0,uint32_t kind=0){
 auto put=[&](float ax,float ay,float f,float nx,float ny,float nf){const float R=r+ax;out.push_back({o.x+R*o.c+f*o.s,o.y+y+ay,o.z+f*o.c-R*o.s,rgb,nx*o.c+nf*o.s,ny,nf*o.c-nx*o.s,kind});};
 for(int i=0;i<sides;i++){const float u=roll+6.2831853f*i/sides,w=roll+6.2831853f*(i+1)/sides,cu=std::cos(u),su=std::sin(u),cw=std::cos(w),sw=std::sin(w);
  if(std::abs(f1-f0)<1e-4f){put(cu*a0,su*a0,f0,0,0,1);put(cw*a0,sw*a0,f0,0,0,1);put(cw*a1,sw*a1,f0,0,0,1);put(cu*a0,su*a0,f0,0,0,1);put(cw*a1,sw*a1,f0,0,0,1);put(cu*a1,su*a1,f0,0,0,1);continue;}
  const float t=(a0-a1)/std::hypot(f1-f0,a0-a1);
  put(cu*a0,su*a0,f0,cu,su,t);put(cu*a1,su*a1,f1,cu,su,t);put(cw*a1,sw*a1,f1,cw,sw,t);put(cu*a0,su*a0,f0,cu,su,t);put(cw*a1,sw*a1,f1,cw,sw,t);put(cw*a0,sw*a0,f0,cw,sw,t);}
}
inline void block(std::vector<V>& out,const Frame3& o,float r,float y,float f,float w,float h,float l,uint32_t rgb,uint32_t kind=0){
 static constexpr float n[6][3]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};static constexpr float q[6][2]={{-1,-1},{1,-1},{1,1},{-1,-1},{1,1},{-1,1}};
 for(auto& a:n)for(auto& e:q){const float ux=a[1]+a[2],uy=a[0],vy=std::abs(a[2]),vz=std::abs(a[0])+std::abs(a[1]);const float R=r+.5f*w*(a[0]+std::abs(ux)*e[0]),Y=y+.5f*h*(a[1]+uy*0.f+(a[0]!=0?e[0]:0)+vy*e[1]),F=f+.5f*l*(a[2]+vz*e[1]);
  out.push_back({o.x+R*o.c+F*o.s,o.y+Y,o.z+F*o.c-R*o.s,rgb,a[0]*o.c+a[2]*o.s,a[1],a[2]*o.c-a[0]*o.s,kind});}
}
struct Spot {float x,y,z;};
// A round bar between two points in the frame of the car: a leg, a brace.
inline void strut(std::vector<V>& out,const Frame3& o,Spot a,Spot b,float w,uint32_t rgb,int sides=6){
 float dx=b.x-a.x,dy=b.y-a.y,dz=b.z-a.z;const float l=1.f/std::max(1e-5f,std::sqrt(dx*dx+dy*dy+dz*dz));dx*=l;dy*=l;dz*=l;
 float ux=dz,uy=0,uz=-dx;float n=std::hypot(ux,uz);if(n<.05f){ux=1;uz=0;n=1;}ux/=n;uz/=n;const float vx=dy*uz-dz*uy,vy=dz*ux-dx*uz,vz=dx*uy-dy*ux;
 auto put=[&](const Spot& p,float cu,float su){const float nx=ux*cu+vx*su,ny=uy*cu+vy*su,nz=uz*cu+vz*su,R=p.x+nx*w,F=p.z+nz*w;out.push_back({o.x+R*o.c+F*o.s,o.y+p.y+ny*w,o.z+F*o.c-R*o.s,rgb,nx*o.c+nz*o.s,ny,nz*o.c-nx*o.s,0});};
 for(int i=0;i<sides;i++){const float u=6.2831853f*i/sides,q=6.2831853f*(i+1)/sides,cu=std::cos(u),su=std::sin(u),cq=std::cos(q),sq=std::sin(q);put(a,cu,su);put(b,cu,su);put(b,cq,sq);put(a,cu,su);put(b,cq,sq);put(a,cq,sq);}
}
// A foot bolted to the panel: a plate and four bolt heads.
inline void foot(std::vector<V>& out,const Frame3& o,float r,float y,float f,float w){
 block(out,o,r,y+.004f,f,w,.018f,w,0x24282d);for(int i=0;i<4;i++)block(out,o,r+(i&1?.34f:-.34f)*w,y+.018f,f+(i&2?.34f:-.34f)*w,.016f,.012f,.016f,0x9aa1a8);
}
// A gun stands on the bonnet, so it goes where a crash pushes the bonnet.
inline Frame3 seat(const Game& g,const Mount& m,float side,const Frame3& car){
 Frame3 o=car;o.x+=Ahead*car.s;o.z+=Ahead*car.c;if(!g.dented)return o;
 const int n=std::min<int>(g.dented,g.dents.size());const Bend b=bend(side,m.hood,1.19f+Ahead,g.dents.data(),n),q=bend(side,m.hood,1.55f+Ahead,g.dents.data(),n);
 const float dr=b.x-side,df=b.z-1.19f-Ahead,turn=std::atan2((q.x-side)-dr,.36f)*.8f;
 o.x+=dr*car.c+df*car.s;o.z+=df*car.c-dr*car.s;o.y+=b.y-m.hood;
 // Turned about its own foot.
 const float st=std::sin(turn),ct=std::cos(turn),px=side*car.c+1.19f*car.s,pz=1.19f*car.c-side*car.s;o.s=car.s*ct+car.c*st;o.c=car.c*ct-car.s*st;
 o.x+=px-(side*o.c+1.19f*o.s);o.z+=pz-(1.19f*o.c-side*o.s);return o;
}
inline void arms(const Game& g,const Mount& m,std::vector<V>& out,float lift,float spin){
 const float a=g.angle+g.slip;const Frame3 car{g.x,lift,g.z,std::sin(a),std::cos(a)};constexpr uint32_t steel=0x2c3036,dark=0x15171a,bright=0x7d848c,brass=0xb08a45;
 for(float side:{-.50f,.50f}){
  const float y=m.hood+.10f;
  const Frame3 o=seat(g,m,side,car);
  // A cradle on the bonnet, the housing with its feed, and six turning barrels.
  {// Four legs stand on the bonnet itself, crossed by braces, and carry a rail.
   const float in=side<0?.10f:-.10f,rail=y-.075f;block(out,o,side,rail,1.17f,.085f,.028f,.58f,dark);
   for(int k=0;k<2;k++)for(int e=0;e<2;e++){const float r=side+(k?in:-in),f=e?1.02f:1.36f,low=m.feet[k][e];foot(out,o,r,low,f,.085f);
    strut(out,o,{r,low+.01f,f},{side+(k?in:-in)*.30f,rail,f+(e?.02f:-.02f)},.0145f,bright);}
   strut(out,o,{side-in,m.feet[0][0]+.02f,1.36f},{side-in*.3f,rail,1.06f},.0085f,steel);strut(out,o,{side+in,m.feet[1][0]+.02f,1.36f},{side+in*.3f,rail,1.06f},.0085f,steel);
   // The clamp around the barrels' housing.
   block(out,o,side,y-.045f,1.17f,.06f,.05f,.09f,steel);block(out,o,side,y-.05f,.98f,.07f,.05f,.07f,steel);}
  block(out,o,side,y+.01f,.90f,.15f,.15f,.42f,steel);
  tube(out,o,side,y+.01f,1.10f,1.24f,.085f,.075f,steel,12);tube(out,o,side,y+.01f,.69f,.69f,.0f,.07f,dark,8);
  for(int k=0;k<6;k++){const float u=spin+k*1.0471976f;tube(out,o,side+.043f*std::cos(u),y+.01f+.043f*std::sin(u),1.22f,1.86f,.0135f,.0135f,bright,6);}
  for(float f:{1.44f,1.70f})tube(out,o,side,y+.01f,f,f+.035f,.066f,.066f,dark,12);
  tube(out,o,side,y+.01f,1.862f,1.862f,.012f,.060f,dark,12);
  // The belt runs into the bonnet.
  for(int k=0;k<5;k++)block(out,o,side+(side<0?.095f:-.095f)+(side<0?.012f:-.012f)*k,y+.03f-.022f*k,.88f,.028f,.022f,.085f,brass);
 }
 // Two banks of tubes on a turntable, blast shields behind.
 const Frame3& o=car;const float y=m.top+.27f,b=m.back,bar=m.top+.085f;
 {// A frame on four bolted feet, two rails across, and a pedestal in between.
  for(int e=0;e<2;e++){const float f=b+(e?-.24f:.24f);
   for(float r:{-.33f,.33f}){foot(out,o,r,m.rack[e],f,.11f);strut(out,o,{r,m.rack[e]+.01f,f},{r*.93f,bar,f},.020f,bright,8);}
   strut(out,o,{-.36f,bar,f},{.36f,bar,f},.019f,steel,8);}
  for(float r:{-.30f,.30f})strut(out,o,{r,bar,b-.27f},{r,bar,b+.27f},.017f,steel,8);
  strut(out,o,{-.31f,m.rack[0]+.02f,b+.24f},{-.10f,bar+.02f,b+.02f},.011f,bright);strut(out,o,{.31f,m.rack[0]+.02f,b+.24f},{.10f,bar+.02f,b+.02f},.011f,bright);
  block(out,o,0,bar+.012f,b,.30f,.022f,.44f,dark);block(out,o,0,bar+.075f,b,.10f,.12f,.16f,steel);
  // The arms that hold the two banks.
  block(out,o,0,y,b+.12f,.30f,.045f,.05f,dark);block(out,o,0,y,b-.12f,.30f,.045f,.05f,dark);block(out,o,0,y-.02f,b,.11f,.10f,.30f,steel);}
 for(float side:{-.27f,.27f}){
  block(out,o,side,y,b,.30f,.17f,.74f,steel);block(out,o,side,y+.09f,b,.26f,.015f,.62f,0x3b4148);
  for(int k=0;k<2;k++){const float r=side+(k?.072f:-.072f);const bool loaded=g.tube<=0||(k==1)!=(side>0);
   tube(out,o,r,y,b+.30f,b+.40f,.062f,.062f,dark,12);tube(out,o,r,y,b+.401f,b+.401f,.050f,.062f,bright,12);tube(out,o,r,y,b+.372f,b+.372f,0,.050f,0x050607,12);
   tube(out,o,r,y,b+(loaded?.375f:.30f),b+(loaded?.47f:.31f),loaded?.040f:.001f,.001f,0xb23a2a,10);tube(out,o,r,y,b-.372f,b-.372f,0,.045f,0x08090a,10);}
 }
}
// A rocket in flight: body, warhead, four fins.
inline void missile(const Game::Rocket& r,std::vector<V>& out,float clock){
 const Frame3 o{r.x,r.y,r.z,r.dx,r.dz};const float roll=clock*9.f;
 tube(out,o,0,0,-.52f,.30f,.060f,.060f,0xd4d8dc,12);tube(out,o,0,0,.30f,.58f,.060f,.008f,0xb23a2a,12);tube(out,o,0,0,-.60f,-.52f,.040f,.060f,0x25282c,12);
 for(int k=0;k<4;k++){const float u=roll+k*1.5707963f;for(int j=0;j<4;j++){const float R=.06f+.035f*j;tube(out,o,R*std::cos(u),R*std::sin(u),-.52f,-.30f+.02f*j-.05f*(j>2),.018f,.008f,0x3a4047,4,u);}}
}
// Bullet holes. Each round is followed to the first panel in its way.
inline void holes(std::vector<V>& v,size_t from,float X0,float Y0,float Z0,float angle,const Entity& e,Pressed& kept){
 const int n=std::min<int>(e.pierced,e.holes.size());if(!n)return;
 const float s=std::sin(angle),c=std::cos(angle);const uint64_t key=(uint64_t(e.pierced)<<40)^(kept.key*31)^(v.size()-from);
 if(kept.pierced!=key){
  kept.pierced=key;kept.rims.clear();
  for(int k=0;k<n;k++){
   const auto& h=e.holes[k];float best=1e9f;V hit{};
   for(size_t i=from;i+2<v.size();i+=3){
    float p[3][3];for(int m=0;m<3;m++){const float X=v[i+m].x-X0,Z=v[i+m].z-Z0;p[m][0]=X*c-Z*s;p[m][1]=v[i+m].y-Y0;p[m][2]=X*s+Z*c;}
    const float ax=p[1][0]-p[0][0],ay=p[1][1]-p[0][1],az=p[1][2]-p[0][2],bx=p[2][0]-p[0][0],by=p[2][1]-p[0][1],bz=p[2][2]-p[0][2];
    const float hx=h.dy*bz-h.dz*by,hy=h.dz*bx-h.dx*bz,hz=h.dx*by-h.dy*bx,det=ax*hx+ay*hy+az*hz;if(std::abs(det)<1e-9f)continue;
    const float ox=h.x-p[0][0],oy=h.y-p[0][1],oz=h.z-p[0][2],u=(ox*hx+oy*hy+oz*hz)/det;if(u<0||u>1)continue;
    const float qx=oy*az-oz*ay,qy=oz*ax-ox*az,qz=ox*ay-oy*ax,w=(h.dx*qx+h.dy*qy+h.dz*qz)/det;if(w<0||u+w>1)continue;
    const float t=(bx*qx+by*qy+bz*qz)/det;if(t<=0||t>=best)continue;
    float nx=ay*bz-az*by,ny=az*bx-ax*bz,nz=ax*by-ay*bx;const float l=(nx*h.dx+ny*h.dy+nz*h.dz>0?-1.f:1.f)/std::max(1e-9f,std::sqrt(nx*nx+ny*ny+nz*nz));
    best=t;hit={h.x+h.dx*t,h.y+h.dy*t,h.z+h.dz*t,0,nx*l,ny*l,nz*l,v[i].kind};
   }
   if(best>1e8f)continue;
   // A ring of torn, bare metal round a black hole. Glass stars instead.
   float ux=hit.nz,uz=-hit.nx,l=std::hypot(ux,uz);if(l<.05f){ux=1;uz=0;l=1;}ux/=l;uz/=l;const float vx=hit.ny*uz,vy=hit.nz*ux-hit.nx*uz,vz=-hit.ny*ux;const bool glass=hit.kind==5;
   auto put=[&](float a,float R,float up,uint32_t rgb){R*=1.75f;const float C=std::cos(a)*R,S=std::sin(a)*R;kept.rims.push_back({hit.x+ux*C+vx*S+hit.nx*up,hit.y+vy*S+hit.ny*up,hit.z+uz*C+vz*S+hit.nz*up,rgb,hit.nx,hit.ny,hit.nz,0});};
   constexpr int sides=7;for(int i=0;i<sides;i++){const float a=6.2831853f*i/sides+k,b=6.2831853f*(i+1)/sides+k,m=(a+b)*.5f,j=cell(k,i,7);
    put(a,.0f,.007f,0x050506);put(a,.026f,.007f,0x050506);put(b,.026f,.007f,0x050506);
    if(glass){const float R=.10f+.15f*j;put(a+.35f,.024f,.006f,0xdfe8ec);put(m,R,.005f,0xc9d6dc);put(b-.35f,.024f,.006f,0xdfe8ec);}
    else{const float R=.040f+.024f*j;put(a,.025f,.012f,0xc9ced4);put(m,R,.004f,0x8d9298);put(b,.025f,.012f,0xc9ced4);put(a,.025f,.012f,0xb4b9bf);put(a,R*.9f,.004f,0x55595e);put(m,R,.004f,0x6b7076);}
   }
  }
 }
 for(V p:kept.rims){const float X=p.x,Z=p.z,nx=p.nx,nz=p.nz;p.x=X0+X*c+Z*s;p.z=Z0+Z*c-X*s;p.y+=Y0;p.nx=nx*c+nz*s;p.nz=nz*c-nx*s;v.push_back(p);}
}
// A car in the air, or on its roof.
inline void tossed(std::vector<V>& v,size_t from,const Entity& e){
 if(e.air<=0&&e.flip==0)return;
 const float a=e.dir+(e.speed<0?RoadPi:0.f),s=std::sin(a),c=std::cos(a),u=std::sin(e.flip),w=std::cos(e.flip);
 // About the middle of the body, which itself comes down to rest on what is lowest.
 const float mid=.68f,high=e.air+mid+.02f+.24f*std::abs(u);
 for(size_t i=from;i<v.size();i++){auto& q=v[i];const float X=q.x-e.x,Z=q.z-e.z,r=X*c-Z*s,f=X*s+Z*c,y=q.y-mid,R=r*w-y*u,Y=r*u+y*w;q.x=e.x+R*c+f*s;q.z=e.z+f*c-R*s;q.y=high+Y;
  const float nr=q.nx*c-q.nz*s,nf=q.nx*s+q.nz*c,mr=nr*w-q.ny*u,my=nr*u+q.ny*w;q.nx=mr*c+nf*s;q.nz=nf*c-mr*s;q.ny=my;}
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
// Broken walls. One sheet on the face of the wall; the shader looks through the
// hole into the room behind it. The dust hangs for a while.
inline void wounds(const Game& g,std::vector<V>& out,const float* eye){
 for(const auto& b:g.breaches){
  if(b.age>1e3f||b.w<=0)continue;const float X=eye[0]-b.x,Z=eye[2]-b.z,on=X*b.nx+Z*b.nz;if(on<.1f||X*X+Z*Z>160.f*160.f)continue;
  const float grow=std::min(1.f,.35f+b.age*7.f),W=b.w*.80f,H=b.h*.80f,far=std::sqrt(X*X+Z*Z),off=.05f+far*.0012f;
  const uint32_t rgb=uint32_t(std::min(255.f,b.w*20.f))<<16|uint32_t(std::min(255.f,b.h*20.f))<<8|(b.seed&255u);
  auto at=[&](float i,float j){out.push_back({b.x+b.nz*i*W+b.nx*off,std::max(b.floor+.02f,b.y+j*H),b.z-b.nx*i*W+b.nz*off,rgb,i,(std::max(b.floor+.02f,b.y+j*H)-b.y)/H,grow,91});};
  at(-1,-1);at(1,1);at(1,-1);at(1,1);at(-1,-1);at(-1,1);
  if(b.age<2.6f)for(int i=0;i<5;i++){const float t=b.age,h=cell(i,int(b.seed&1023),5),k=cell(i,int(b.seed&1023),9),r=(.5f+1.5f*std::sqrt(t))*(.6f+.16f*b.w);
   disc(out,eye,b.x+b.nz*(h-.5f)*b.w+b.nx*(.4f+(1.f+2.f*k)*(1-std::exp(-2.f*t))),std::max(b.floor+r*.6f,b.y+(k-.5f)*b.h*.6f+.3f*t),b.z-b.nx*(h-.5f)*b.w+b.nz*(.4f+(1.f+2.f*k)*(1-std::exp(-2.f*t))),r,0x00c000,.50f*sat((2.6f-t)*.55f)*sat(t*9.f),92);}
 }
}
inline void fire(const Game& g,std::vector<V>& out,const float* eye,float lift,const Mount& m){
 const float fs=std::sin(g.angle+g.slip),fc=std::cos(g.angle+g.slip);
 // Muzzle flashes, and the flame and the trail of a rocket.
 if(g.armed&&g.laser>.012f){const float side=g.shots&1?.50f:-.50f,j=.8f+.4f*cell(g.shots,3,1);
  const Frame3 car{g.x,lift,g.z,fs,fc};for(float e:{side,-side}){const float k=e==side?1.f:.45f;const Frame3 o=seat(g,m,e,car);const float x=o.x+e*o.c+1.98f*o.s,z=o.z+1.98f*o.c-e*o.s,y=o.y+m.hood+.11f;disc(out,eye,x,y,z,.20f*j*k+.05f,0xfff2c8,2.2f*k,95);disc(out,eye,x+.16f*o.s,y+.01f,z+.16f*o.c,.46f*j*k,0xff9a3c,.9f*k,95);}}
 for(const auto& r:g.rockets)if(r.life>0){disc(out,eye,r.x-r.dx*.8f,r.y,r.z-r.dz*.8f,.34f,0xfff0d0,2.3f,95);disc(out,eye,r.x-r.dx*1.3f,r.y,r.z-r.dz*1.3f,.75f,0xff8a30,1.1f,95);
  const float flown=(2.1f-r.life)*r.pace;for(int i=0;i<16;i++){const float d=1.6f+i*1.25f+std::fmod(flown,1.25f);if(d>flown)break;const float t=d/21.f;disc(out,eye,r.x-r.dx*d+.12f*std::sin(d*3.f),r.y+.35f*t,r.z-r.dz*d+.12f*std::cos(d*2.3f),.16f+.75f*t,0x00c800,.55f*(1-t),92);}}
 // Every layer costs a pass over its pixels, so a frame has a budget of them,
 // counted in screens. The nearest and newest explosions are served first.
 float left=1.7f;auto disc=[&](std::vector<V>& to,const float* e,float x,float y,float z,float size,uint32_t rgb,float a,uint32_t kind){
  const float X=x-e[0],Y=y-e[1],Z=z-e[2],d2=std::max(1.f,X*X+Y*Y+Z*Z),area=std::min(1.f,size*size*1.05f/d2);if(area>left||a<.012f)return;left-=area;WarPaint::disc(to,e,x,y,z,size,rgb,a,kind);};
 // Scorched ground.
 for(const auto& q:g.scars)if(q.age<26.f&&std::hypot(q.x-g.x,q.z-g.z)<150.f){const float a=1.25f*sat((26.f-q.age)*.2f);
  for(int i=0;i<12;i++){const int k=(i+1)%12;const float u=i*.5235988f,w=k*.5235988f,r=q.size*(.72f+.28f*cell(i,int(q.x),3)),t=q.size*(.72f+.28f*cell(k,int(q.x),3));
   out.push_back({q.x,q.y[12]+.045f,q.z,0,0,0,a,93});out.push_back({q.x+std::sin(u)*r,q.y[i]+.045f,q.z+std::cos(u)*r,0,1,0,a,93});out.push_back({q.x+std::sin(w)*t,q.y[k]+.045f,q.z+std::cos(w)*t,0,1,0,a,93});}}
 for(int turn=0;turn<int(g.fires.size());turn++){
  const auto& f=g.fires[(g.lit-1-turn+64*int(g.fires.size()))%g.fires.size()];const bool big=f.size>2.4f;
  if(f.age>(big?3.6f:2.4f))continue;const float t=f.age,y=f.y,k=f.size,life=big?3.6f:2.4f;
  // Discs that reach into the road would end in a straight line. Keep them above it.
  auto up_=[&](float Y,float size){return std::max(Y,y-.9f+size*.80f);};
  if(t<.20f)disc(out,eye,f.x,up_(y+.4f,(2.f+11.f*t)*k),f.z,(2.f+11.f*t)*k,0xffe6b8,1.9f*(1-t/.20f),95);
  if(big&&t<.9f){ // The blast wave drives dust along the ground.
   const float r=20.f*(1.f-std::exp(-3.6f*t)),s_=1.1f+3.4f*t;for(int i=0;i<12;i++){const float a=i*.5235988f+f.x;disc(out,eye,f.x+std::cos(a)*r,y-.7f+s_*.8f,f.z+std::sin(a)*r,s_,0x00b400,.42f*(1-t/.9f),92);}}
  const int balls=big?6:4;
  for(int i=0;i<balls;i++){const float h=crumple(i*1.3f+f.x,i*2.1f,f.z),q=crumple(i*2.7f,f.z,i*.9f),a=i*1.05f+h*5,o=(.5f+2.6f*std::min(1.f,t*3.2f)+.6f*t)*k*(.35f+.65f*q),size=(1.1f+2.0f*std::sqrt(t))*k;
   disc(out,eye,f.x+std::cos(a)*o*.8f,up_(y+.3f+o*.45f*h+t*(1.5f+1.5f*h)*k,size),f.z+std::sin(a)*o*.8f,size,0x001400,.62f*sat((t-.10f)*1.7f)*sat((life-t)*.6f),92);}
  if(t<(big?1.5f:.85f)){const float fade=sat(1.f-t/(big?1.5f:.85f));for(int i=0;i<balls;i++){const float h=crumple(i*1.3f+f.x,i*2.1f,f.z),q=crumple(i*2.7f,f.z,i*.9f),a=i*1.05f+h*5,o=(.4f+2.2f*std::min(1.f,t*3.2f))*k*(.35f+.65f*q),size=(.85f+1.5f*std::sqrt(t))*k;
   disc(out,eye,f.x+std::cos(a)*o*.8f,up_(y+.3f+o*.5f*h+t*(1.6f+1.6f*h)*k,size),f.z+std::sin(a)*o*.8f,size,i&1?0xff5a12:0xff9a30,1.9f*fade*(.55f+.45f*fade),95);}}
 }
 // Burning wrecks, and the player's bonnet when the engine suffers.
 auto plume=[&](float x,float y,float z,float strength,float seed,float vx=0,float vz=0){
  for(int i=0;i<8;i++){const uint32_t tone=strength>.75f?0x003000:0x009000;const float t=std::fmod(g.clock*.55f+i/8.f+seed,1.f),w=std::sin(seed*40+i*2.4f),h=std::cos(seed*23+i*1.7f);
   disc(out,eye,x+w*(.16f+.5f*t)+.5f*t-vx*t*.55f,y+.1f+3.4f*t*(1-.3f*t),z+h*(.16f+.5f*t)-vz*t*.55f,.22f+1.35f*t,tone,strength*1.15f*sat(t*9.f)*(1-t),92);}
  if(strength>.55f)for(int i=0;i<3;i++){const float t=std::fmod(g.clock*1.9f+i/3.f+seed,1.f);disc(out,eye,x+.3f*std::sin(i*9+seed*30),y+.1f+1.1f*t,z+.3f*std::cos(i*7+seed*20),.55f*(1.1f-t),i&1?0xff6a1c:0xffb040,1.5f*(1-t),95);}
 };
 for(int i=0;i<g.slots;i++){const auto& e=g.cars[i];if(e.type||e.harm<50||std::hypot(e.x-g.x,e.z-g.z)>120.f)continue;plume(e.x+std::sin(e.dir)*1.1f,(g.real()?e.y:0.f)+.95f+e.air,e.z+std::cos(e.dir)*1.1f,.75f*sat(e.wreck),i*.137f);}
 if(g.fragile&&(g.health<62||g.stall>0))plume(g.x+std::sin(g.angle)*1.45f,lift+.85f,g.z+std::cos(g.angle)*1.45f,g.stall>0?.9f:.80f*sat((66-g.health)/48.f)*(g.health<25?1.f:.68f),.31f,std::sin(g.heading)*std::max(0.f,g.speed)*.6f,std::cos(g.heading)*std::max(0.f,g.speed)*.6f);
}
}}
