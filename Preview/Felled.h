#pragma once
#include "Mesh.h"
#include "../Source/NeonDrive/RoadSim.h"
#include <cmath>
#include <vector>

// Lamp posts and signals that were driven down. The very triangles of the
// street are taken out, fall as a rigid body for a second, and are then
// written back lying down. A tile that is loaded again gets them lying too.
struct Felled {
 using Post=ND::Game::Fallen;
 struct Falling {int id;float age,angle,rate,slide;std::vector<ND::V> mesh;float bx,bz;};
 static constexpr float Rest=1.545f;
 std::vector<Falling> falling;
 int seen=0;

 static bool holds(const Post& p,const Stream::TileRef& t){return t.lod==0&&t.x==p.ix&&t.z==p.iz&&t.rx==p.rx&&t.rz==p.rz;}
 // Is this triangle a part of the post? In the tile's own coordinates.
 static bool part(const Post& p,const ND::V* v,float bend){
  if(p.axis==2){
   for(int k=0;k<3;k++){
    const float X=v[k].x-p.u,Z=v[k].z-p.v,a=X*p.c-Z*p.s,b=X*p.s+Z*p.c;
    if(std::abs(a)>std::max(.20f,p.wide+.06f)||std::abs(b)>std::max(.20f,p.deep+.06f)||v[k].y>2.1f||v[k].y<-.4f)return false;
   }
   return v[0].kind!=16&&v[0].kind!=14&&v[0].kind!=9&&v[0].kind!=2&&v[0].kind!=10;
  }
  for(int k=0;k<3;k++){
   const float u=p.axis?v[k].x:v[k].z,out=(p.axis?v[k].z:v[k].x)*p.side-bend;
   if(std::abs(u-p.u)>(p.signal?.36f:.26f))return false;
   if(p.signal?out<4.6f||out>12.1f||(v[k].y<4.f&&out<11.5f):out<7.9f||out>11.1f||(v[k].y<7.f&&out<10.6f))return false;
  }
  return true;
 }
 // How far the street is bent sideways where the post stands.
 static float bend(const Post& p){
  if(p.axis==2)return 0;
  float x=p.ix*250.f+(p.axis?p.u:0.f),z=p.iz*250.f+(p.axis?0.f:p.u),a=0;const float x0=x,z0=z;
  ND::Bends::pose(x,z,a,p.rx,p.rz);
  return ((p.axis?z-z0:x-x0))*p.side;
 }
 static ND::V turned(ND::V v,const Post& p,float bx,float bz,float angle,float slide,bool dark){
  const float s=std::sin(angle),c=std::cos(angle),X=v.x-bx,Z=v.z-bz,along=X*p.dx+Z*p.dz;
  const float next=along*c+v.y*s,up=v.y*c-along*s;
  // Swings towards the shops while it falls, so the arm clears the road.
  const float ox=p.axis?0.f:float(p.side),oz=p.axis?float(p.side):0.f,full=p.axis==2?0.f:p.signal?1.05f:.20f,low=p.axis==2?-.07f:.128f;
  const float yaw=full*angle/Rest*((p.dx*oz-p.dz*ox)>0?1.f:-1.f),cy=std::cos(yaw),sy=std::sin(yaw);
  const float rx=X+p.dx*(next-along),rz=Z+p.dz*(next-along);
  v.x=bx+rx*cy-rz*sy+p.sx*slide;v.z=bz+rx*sy+rz*cy+p.sz*slide;v.y=std::max(low,up+(p.axis==2?.02f:.12f)*s);
  const float n=v.nx*p.dx+v.nz*p.dz,n2=n*c+v.ny*s;
  v.ny=v.ny*c-n*s;
  const float nx=v.nx+p.dx*(n2-n),nz=v.nz+p.dz*(n2-n);v.nx=nx*cy-nz*sy;v.nz=nx*sy+nz*cy;
  if(dark&&(v.kind==26||v.kind==3||(v.kind>=20&&v.kind<=25))){v.kind=0;v.rgb=0x3a3d42;}
  return v;
 }
 // Puts a post down for good in freshly made triangles.
 static bool lay(const Post& p,ND::V* v,size_t count){
  const float b=bend(p);float bx,bz;base(p,b,bx,bz);bool any=false;
  for(size_t i=0;i+2<count;i+=3)if(part(p,v+i,b)){any=true;for(int k=0;k<3;k++)v[i+k]=turned(v[i+k],p,bx,bz,Rest,p.slide,true);}
  return any;
 }
 static void base(const Post& p,float b,float& bx,float& bz){
  if(p.axis==2){bx=p.u;bz=p.v;return;}
  const float out=((p.signal?11.8f:10.84f)+b)*p.side;
  bx=p.axis?p.u:out;bz=p.axis?out:p.u;
 }
 // Takes the triangles out of the tile. They become a falling body.
 void take(int id,const Post& p,ND::V* v,size_t count){
  Falling f{id,0,.03f,.35f+.05f*std::min(16.f,p.pace),0,{},0,0};
  const float b=bend(p);base(p,b,f.bx,f.bz);
  for(size_t i=0;i+2<count;i+=3)if(part(p,v+i,b)){
   f.mesh.insert(f.mesh.end(),v+i,v+i+3);
   v[i+1]=v[i+2]=v[i];
  }
  if(!f.mesh.empty())falling.push_back(std::move(f));
 }
 // True for bodies that have come to rest since the last call.
 bool tick(float dt,ND::Game& g){
  bool done=false;
  for(auto& f:falling){
   auto& p=g.fallen[f.id%ND::Game::Posts];
   if(p.axis==2&&f.angle<1.25f){
    // Rails and boards go down at once, and until they are flat the bumper
    // carries them along: the car never drives through them.
    f.rate=std::max(f.rate,5.f);
    const auto o=ND::Bends::sample(g.x,g.z,g.regionX,g.regionZ);
    const float X=g.x+o.x-ND::TileSpace::local(p.ix,p.rx,g.regionX)*250.f-f.bx,Z=g.z+o.z-ND::TileSpace::local(p.iz,p.rz,g.regionZ)*250.f-f.bz;
    const float square=p.dx*p.sx+p.dz*p.sz,across=std::abs(p.dx*p.sz-p.dz*p.sx);
    const float front=(X*p.dx+Z*p.dz+2.45f*square+.95f*across)/std::max(.3f,square);
    if(front>f.slide&&front<16.f){f.slide=front;p.slide=std::max(p.slide,front);}
   }
   f.age+=dt;f.rate+=dt*(.35f+3.1f*std::sin(f.angle));f.angle+=f.rate*dt;
   f.slide+=(p.slide-f.slide)*std::min(1.f,dt*5.f);
   if(f.angle>=Rest){f.angle=Rest;f.rate*=-.16f;if(std::abs(f.rate)<.22f||f.age>4.f){f.rate=0;done=true;}}
  }
  return done;
 }
 bool resting(const Falling& f)const{return f.rate==0;}
 // ox, oz: from the tile to the frame the vertices are drawn in.
 static void draw(const Falling& f,const Post& p,float ox,float oz,std::vector<ND::V>& out){
  // The lamp flickers out on the way down.
  const bool dark=f.age>.55f||std::fmod(f.age*17.f,1.f)>.55f;
  for(const auto& v:f.mesh){auto q=turned(v,p,f.bx,f.bz,f.angle,f.slide,dark);q.x+=ox;q.z+=oz;out.push_back(q);}
 }
};
