#pragma once
#include "Mesh.h"
#include "../Source/NeonDrive/RoadSim.h"
#include <algorithm>
#include <cmath>
#include <vector>

// Rubber left on the road and smoke from sliding tyres. Positions are those
// of the drawn scene. Everything is blended, so nothing here is ray traced.
struct TyreTrails {
 struct Mark {float x0,z0,x1,z1,nx,nz,a0,a1,age;};
 struct Puff {float x,y,z,vx,vy,vz,age,life,size,dense;};
 static constexpr int marks=360,puffs=52;
 static constexpr float lasts=16.f;
 Mark mark[marks]{};Puff puff[puffs]{};
 int nextMark=0,nextPuff=0;
 // The pieces laid in the last tick, for the road's long memory.
 Mark fresh[2]{};bool laid[2]{};
 float lastX[2]{},lastZ[2]{},lastA[2]{},due=0;
 bool rolling[2]{};
 int64_t rx=0,rz=0;
 ND::Rng rng{9187};

 void clear(){*this=TyreTrails{};}
 // g: the drive. view: the same car placed in the drawn scene.
 void tick(const ND::Game& g,const ND::Game& view,float dt){
  if(g.regionX!=rx||g.regionZ!=rz){clear();rx=g.regionX;rz=g.regionZ;}
  for(auto& m:mark)if(m.a0+m.a1>0){m.age+=dt;if(m.age>lasts)m.a0=m.a1=0;}
  for(auto& p:puff)if(p.age<p.life){
   p.age+=dt;p.x+=p.vx*dt;p.y+=p.vy*dt;p.z+=p.vz*dt;
   const float slow=std::exp(-1.25f*dt);p.vx*=slow;p.vz*=slow;p.size+=dt*(2.3f-1.2f*p.age/p.life);
  }
  const auto& b=g.body;
  float bite=0;laid[0]=laid[1]=false;
  if(g.loose&&g.rolling&&!g.airborne){
   bite=ND::sat((b.slipRear-1.15f)*.75f,0.f,1.f)*ND::sat((b.pace()-4.f)/7.f,0.f,1.f);
   if(b.u<13.f)bite=std::max(bite,b.spinning*ND::sat((13.f-b.u)/8.f,0.f,1.f)*.8f*(b.u>.3f));
  }
  const float s=std::sin(view.angle),c=std::cos(view.angle);
  for(int k=0;k<2;k++){
   const float side=k?.80f:-.80f,x=view.x+side*c-1.32f*s,z=view.z-side*s-1.32f*c;
   const float dx=x-lastX[k],dz=z-lastZ[k],d=std::hypot(dx,dz);
   if(d>6.f){rolling[k]=false;lastX[k]=x;lastZ[k]=z;lastA[k]=0;}
   else if(d>.38f){
    if(bite>.05f||lastA[k]>.05f){
     auto& m=mark[nextMark++%marks];
     m={lastX[k],lastZ[k],x,z,-dz/d,dx/d,rolling[k]?lastA[k]:0.f,bite,0};
     nextMark%=marks;fresh[k]=m;laid[k]=true;
    }
    rolling[k]=true;lastX[k]=x;lastZ[k]=z;lastA[k]=bite;
   }
  }
  due+=bite*dt*34.f;
  while(due>=1.f){
   due-=1.f;
   const int k=rng.next()<.5f;
   const float side=(k?.80f:-.80f)+.3f*(rng.next()-.5f),spread=1.5f;
   const float vX=b.u*s+b.w*c,vZ=b.u*c-b.w*s;
   puff[nextPuff++%puffs]={view.x+side*c-1.45f*s,.24f,view.z-side*s-1.45f*c,
    vX*.66f+(rng.next()-.5f)*spread,.55f+.6f*rng.next(),vZ*.66f+(rng.next()-.5f)*spread,
    0,1.0f+.8f*rng.next(),.46f+.28f*rng.next(),bite*(.55f+.45f*rng.next())};
   nextPuff%=puffs;
  }
 }
 // Hot metal: short streaks along the flight path, added to the picture.
 static void sparks(std::vector<ND::V>& out,const ND::Game& view,float eyeX,float eyeY,float eyeZ){
  for(const auto& p:view.sparks){
   if(p.life<=0||p.y<=0)continue;
   const float X=p.x-eyeX,Y=p.y-eyeY,Z=p.z-eyeZ;
   const float v=std::max(.5f,std::sqrt(p.vx*p.vx+p.vy*p.vy+p.vz*p.vz)),half=std::min(.34f,.012f*v+.03f);
   const float ax=p.vx/v,ay=p.vy/v,az=p.vz/v;
   float bx=ay*Z-az*Y,by=az*X-ax*Z,bz=ax*Y-ay*X;
   const float b=std::max(.01f,std::sqrt(bx*bx+by*by+bz*bz)),wide=.030f/b;bx*=wide;by*=wide;bz*=wide;
   const float hot=9.f*std::min(1.f,p.life*4.f);
   auto at=[&](float i,float j){out.push_back({p.x+ax*half*i+bx*j,std::max(.03f,p.y+ay*half*i+by*j),p.z+az*half*i+bz*j,p.tint,i,j,hot,95});};
   at(-1,-1);at(1,-1);at(1,1);at(1,1);at(-1,1);at(-1,-1);
  }
 }
 void draw(std::vector<ND::V>& out,float eyeX,float eyeY,float eyeZ)const{
  for(const auto& m:mark){
   if(m.a0+m.a1<=0)continue;
   const float X=m.x1-eyeX,Z=m.z1-eyeZ;
   if(X*X+Z*Z>140.f*140.f)continue;
   const float fade=std::min(1.f,(lasts-m.age)/5.f),w=.125f;
   auto at=[&](int end,float e){
    const float x=end?m.x1:m.x0,z=end?m.z1:m.z0,a=(end?m.a1:m.a0)*fade;
    out.push_back({x+m.nx*w*e,.026f,z+m.nz*w*e,0,e,0,a,93});
   };
   at(0,-1);at(0,1);at(1,1);at(1,1);at(1,-1);at(0,-1);
  }
  for(const auto& p:puff){
   if(p.age>=p.life)continue;
   const float X=p.x-eyeX,Y=p.y-eyeY,Z=p.z-eyeZ,flat=std::max(.1f,std::hypot(X,Z));
   if(flat<1.6f)continue;
   const float t=p.age/p.life,a=p.dense*.92f*std::min(1.f,t*22.f)*std::pow(1.f-t,1.25f)*ND::sat((flat-1.6f)*.5f,0.f,1.f);
   const float rx=Z/flat,rz=-X/flat,d=std::sqrt(flat*flat+Y*Y),ux=-X*Y/(flat*d),uy=flat/d,uz=-Z*Y/(flat*d);
   auto at=[&](float i,float j){
    out.push_back({p.x+(rx*i+ux*j)*p.size,std::max(.03f,p.y+uy*j*p.size),p.z+(rz*i+uz*j)*p.size,0,i,j,a,92});
   };
   at(-1,-1);at(1,-1);at(1,1);at(1,1);at(-1,1);at(-1,-1);
  }
 }
};
