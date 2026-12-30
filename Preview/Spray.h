#pragma once
#include "Mesh.h"
#include "../Source/NeonDrive/RoadSim.h"
#include "Wetness.h"
#include <algorithm>
#include <cmath>
#include <vector>

// Water thrown up by tyres. A wheel in a puddle pushes a sheet out to the
// side, which tears into drops and falls back in an arc. The tread carries a
// film upwards and flings it off behind as mist. All in drawn coordinates.
struct Spray {
 enum Kind:uint8_t{Sheet,Drop,Mist,Ring};
 struct Bit{float x,y,z,vx,vy,vz,age,life,size,dense;uint8_t kind,seed;};
 struct Print{float x0,z0,x1,z1,nx,nz,a0,a1,age,life;bool foam;};
 static constexpr int bits=1500,prints=420;
 Bit bit[bits]{};Print print[prints]{};
 int nextBit=0,nextPrint=0;
 struct Wheel{float x=0,z=0,run=0,mist=0,wet=0,print=0,px=0,pz=0,pa=0;bool on=false;};
 struct Track{Wheel wheel[4];float x=0,z=0;bool known=false;};
 Track own,others[ND::Game::Count];
 float camX=0,camZ=0;
 // For the sound: how much water the player's tyres are moving now.
 float force=0,hiss=0;
 int64_t rx=0,rz=0;
 ND::Rng rng{4421};
 static constexpr float Pull=9.81f;

 void clear(){*this=Spray{};}
 float roll(float a,float b){return a+(b-a)*rng.next();}
 void add(const Bit& b){bit[nextBit]=b;bit[nextBit].seed=uint8_t(rng.next()*255.f);nextBit=(nextBit+1)%bits;}
 void lay(const Print& p){print[nextPrint]=p;nextPrint=(nextPrint+1)%prints;}

 // One wheel that travelled from its last place to (x,z). s,c: the car's
 // heading. side: -1 left, 1 right. detail 1 for the player, less far away.
 void wheel(Wheel& w,const ND::Wetness& wet,float x,float z,float s,float c,float side,bool front,float across,float vX,float vZ,float dt,float detail,bool mine){
  const float dx=x-w.x,dz=z-w.z,far=std::hypot(dx,dz);
  if(!w.on||far>7.f||dt<=0){w={};w.x=w.px=x;w.z=w.pz=z;w.on=true;return;}
  const float v=std::hypot(vX,vZ);
  const float step=.24f/detail;
  w.run+=far;
  float here=0;
  const int most=mine?8:3;
  for(int k=0;k<most&&w.run>=step;k++){
   w.run-=step;
   const float t=far>.001f?std::clamp(1.f-w.run/far,0.f,1.f):1.f,X=w.x+dx*t,Z=w.z+dz*t;
   const float deep=wet.depth(X,Z,across);
   here=std::max(here,deep);
   if(deep<=.02f||v<1.2f)continue;
   // Rear tyres follow in water that the front ones have just cleared.
   const float push=std::sqrt(deep)*(front?1.f:.48f),fast=std::min(v,46.f);
   const float energy=push*ND::sat((v-1.2f)/13.f,0.f,1.f);
   // The sheet: low and wide at speed, a mere ripple at walking pace.
   if(energy>.10f&&rng.next()<.22f+.50f*energy){
    const float out=side*(.8f+fast*roll(.13f,.29f))*push,up=(.5f+fast*roll(.055f,.150f))*push,on=roll(.52f,.80f);
    add({X+side*c*.14f,.05f,Z-side*s*.14f,vX*on+out*c,up,vZ*on-out*s,0,roll(.42f,.78f),roll(.11f,.21f)+.12f*energy,energy*roll(.45f,.9f),Sheet,0});
   }
   // Drops tear off the rim of the sheet and fly further.
   const int drops=int(energy*(mine?4.4f:1.8f)+rng.next());
   for(int j=0;j<drops;j++){
    const float out=side*(.5f+fast*roll(.05f,.37f))*push,up=(.8f+fast*roll(.04f,.205f))*push,on=roll(.40f,.86f);
    add({X+side*c*.12f,.05f,Z-side*s*.12f,vX*on+out*c,up,vZ*on-out*s,0,2.f,roll(.006f,.017f),roll(.55f,1.f),Drop,0});
   }
  }
  // Mist from the tread, on any wet road. It grows steeply with speed.
  const float damp=std::max(wet.soak*wet.soak,here);
  const float plume=damp*ND::sat((v-8.f)/28.f,0.f,1.f);
  w.mist+=far*plume*(front?.45f:1.25f)*std::min(1.f,detail+.15f);
  for(int k=0;k<4&&w.mist>=1.f;k++){
   w.mist-=1.f;
   add({x-s*roll(.2f,.9f)+side*c*roll(-.1f,.2f),roll(.14f,.42f),z-c*roll(.2f,.9f)-side*s*roll(-.1f,.2f),
    vX*roll(.48f,.74f)+side*c*roll(.1f,1.5f),roll(.3f,1.7f),vZ*roll(.48f,.74f)-side*s*roll(.1f,1.5f),
    0,roll(.55f,1.15f),roll(.20f,.34f),plume*roll(.45f,1.f),Mist,0});
  }
  // What the tyre leaves on the ground: foam in water, a wet print after it.
  if(mine){
   if(here>.05f)w.wet=1.f;else w.wet*=std::exp(-far/11.f);
   if(std::hypot(x-w.px,z-w.pz)>.42f){
    const float a=here>.05f?std::min(1.f,.35f+here)*ND::sat(v/9.f,0.f,1.f):wet.soak<.75f?w.wet*(1.f-wet.soak):0.f;
    const float lx=x-w.px,lz=z-w.pz,l=std::hypot(lx,lz);
    if(!front&&l<7.f&&(a>.03f||w.pa>.03f))lay({w.px,w.pz,x,z,-lz/l,lx/l,w.pa,a,0,here>.05f?1.5f:14.f,here>.05f});
    w.px=x;w.pz=z;w.pa=a;
   }
   force=std::max(force,std::sqrt(here)*ND::sat((v-2.f)/16.f,0.f,1.f));
  }
  w.x=x;w.z=z;
 }
 void car(Track& t,const ND::Wetness& wet,float x,float z,float a,float across,float dt,float detail,bool mine){
  const float s=std::sin(a),c=std::cos(a);
  float vX=0,vZ=0;
  if(t.known&&dt>0&&std::hypot(x-t.x,z-t.z)<12.f){vX=(x-t.x)/dt;vZ=(z-t.z)/dt;}
  else t={};
  t.x=x;t.z=z;t.known=true;
  if(mine){camX=vX;camZ=vZ;}
  for(int k=0;k<4;k++){
   const float side=k&1?1.f:-1.f,along=k<2?1.32f:-1.30f;
   wheel(t.wheel[k],wet,x+side*.80f*c+along*s,z-side*.80f*s+along*c,s,c,side,k<2,across==0?0.f:across+side*.80f,vX,vZ,dt,detail,mine);
  }
 }
 // Afloat: the bows of the floats part the water, the jet throws it up behind,
 // and three strips of foam stay on the river.
 float wakeRun=0,wakeAt=0;struct Tail{float x=0,z=0,a=0;bool on=false;}tail[3];
 void wake(const ND::Game& g,float x,float z,float a,float dt,float vX,float vZ){
  const float s=std::sin(a),c=std::cos(a),v=std::hypot(vX,vZ),go=ND::sat((v-1.f)/14.f,0.f,1.f),jet=g.throttle?1.f:.25f;
  auto put=[&](float r,float f,float y,float out,float up,float on,float life,float size,float dense,Kind kind){add({x+r*c+f*s,y,z-r*s+f*c,vX*on+out*c,up,vZ*on-out*s,0,life,size,dense,kind,0});};
  wakeAt+=dt*(go*70.f+jet*18.f);
  for(int k=0;k<12&&wakeAt>=1.f;k++){
   wakeAt-=1.f;const float side=rng.next()<.5f?-1.f:1.f;
   if(rng.next()<.55f*go){
    const float out=side*(.6f+v*roll(.05f,.16f)),up=.4f+v*roll(.03f,.085f),f=roll(-.6f,1.5f);
    if(rng.next()<.45f)put(side*1.72f,f,.05f,out,up,roll(.45f,.75f),roll(.35f,.6f),roll(.09f,.17f),go*roll(.35f,.7f),Sheet);
    else put(side*1.70f,f,.05f,out,up*1.3f,roll(.4f,.8f),2.f,roll(.006f,.015f),roll(.5f,1.f),Drop);
   }else{
    // The rooster tail.
    const float r=roll(-.16f,.16f),up=(1.1f+v*roll(.05f,.13f))*jet,back=roll(-.12f,.30f);
    const float pick=rng.next();
    if(pick<.35f)put(r,-2.7f,.12f,roll(-.7f,.7f),up,back,roll(.45f,.8f),roll(.12f,.22f),(.25f+.6f*go)*jet,Sheet);
    else if(pick<.75f)put(r,-2.7f,.14f,roll(-1.1f,1.1f),up*1.25f,back,2.f,roll(.007f,.018f),roll(.5f,1.f)*jet,Drop);
    else put(r,-3.f,.3f,roll(-.5f,.5f),up*.6f,back,roll(.6f,1.2f),roll(.24f,.42f),go*jet*.55f,Mist);
   }
  }
  for(int k=0;k<3;k++){
   auto& t=tail[k];const float r=k==2?0.f:k?1.48f:-1.48f,f=k==2?-2.8f:-2.f,X=x+r*c+f*s,Z=z-r*s+f*c,l=std::hypot(X-t.x,Z-t.z);
   if(!t.on||l>7.f){t={X,Z,0,true};continue;}
   if(l<.5f)continue;
   const float now=(k==2?.45f+.55f*jet:.75f)*go;
   lay({t.x,t.z,X,Z,-(Z-t.z)/l,(X-t.x)/l,t.a,now,0,k==2?4.2f:3.2f,true});t={X,Z,now,true};
  }
 }
 // g: the drive, for places on the road. view: the same as drawn.
 void tick(const ND::Game& g,const ND::Game& view,const ND::Wetness& wet,float dt,bool touring){
  if(g.regionX!=rx||g.regionZ!=rz){clear();rx=g.regionX;rz=g.regionZ;}
  for(auto& b:bit)if(b.age<b.life){
   b.age+=dt;
   if(b.kind==Ring){b.size+=dt*.75f;continue;}
   const float drag=b.kind==Drop?.45f:b.kind==Sheet?1.5f:1.3f,slow=std::exp(-drag*dt);
   b.vx*=slow;b.vz*=slow;b.vy=b.kind==Mist?b.vy*slow-.35f*dt:b.vy-Pull*(b.kind==Sheet?.82f:1.f)*dt;
   b.x+=b.vx*dt;b.y+=b.vy*dt;b.z+=b.vz*dt;
   if(b.kind==Sheet)b.size+=dt*(.85f+.025f*std::hypot(b.vx-camX,b.vz-camZ));
   else if(b.kind==Mist)b.size+=dt*1.9f;
   if(b.y<.02f&&b.vy<0){
    if(b.kind==Drop){
     // Every fourth drop leaves a visible crown where it lands.
     if((b.seed&3)==0){b.kind=Ring;b.y=.03f;b.vx=b.vy=b.vz=0;b.age=0;b.life=.26f;b.size=.03f;}
     else b.age=b.life;
    }else{b.y=.02f;b.vy=0;b.vx*=.90f;b.vz*=.90f;}
   }
  }
  for(auto& p:print)if(p.a0+p.a1>0){
   // A print dries as the road does.
   p.age+=dt*(p.foam?1.f:1.f+2.f*(1.f-wet.soak));
   if(p.age>p.life)p.a0=p.a1=0;
  }
  force*=std::exp(-7.f*dt);
  const float grid=ND::WorldDetail::district(g.x,g.z,g.regionX,g.regionZ)>=0?250.f:1250.f;
  auto crossing=[&](float x,float z){return std::abs(std::remainder(x,grid))<11.f&&std::abs(std::remainder(z,grid))<11.f;};
  const bool afloat=g.boat()&&!touring,off=afloat||(g.airborne&&!touring);
  if(off){
   // No tyre touches anything.
   camX=camZ=0;if(own.known&&dt>0&&std::hypot(view.x-own.x,view.z-own.z)<12.f){camX=(view.x-own.x)/dt;camZ=(view.z-own.z)/dt;}
   for(auto& w:own.wheel)w.on=false;own.x=view.x;own.z=view.z;own.known=true;
   if(afloat)wake(g,view.x,view.z,view.angle,dt,camX,camZ);
  }else car(own,wet,view.x,view.z,view.angle,crossing(g.x,g.z)||touring?0.f:g.offset,dt,1.f,true);
  if(!afloat)for(auto& t:tail)t.on=false;
  hiss=afloat?ND::sat(std::hypot(camX,camZ)/16.f,0.f,1.f):off?0.f:wet.soak*ND::sat(std::hypot(camX,camZ)/30.f,0.f,1.4f);
  if(wet.soak<.02f&&wet.fill<.02f){for(auto& t:others)t.known=false;return;}
  const float dx=std::sin(g.track),dz=std::cos(g.track);
  for(int i=0;i<view.activeCount();i++){
   const auto& e=view.cars[i];
   const float X=e.x-view.x,Z=e.z-view.z,rr=X*X+Z*Z;
   if(e.type||rr>8100.f){others[i].known=false;continue;}
   const auto& flat=g.cars[i];
   const float across=touring||crossing(flat.x,flat.z)?0.f:(flat.x-g.x)*dz-(flat.z-g.z)*dx+g.offset;
   const float near=std::sqrt(rr);
   car(others[i],wet,e.x,e.z,e.speed<0?e.dir+ND::RoadPi:e.dir,std::abs(across)>11.f?0.f:across,dt,near<28.f?.60f:near<55.f?.38f:.20f,false);
  }
 }
 // room: vertices still free in this frame's buffer.
 void draw(std::vector<ND::V>& out,size_t room,float eyeX,float eyeY,float eyeZ)const{
  size_t left=room/6;
  auto colour=[](float age,uint8_t seed,float extra){
   return uint32_t(ND::sat(age,0.f,1.f)*255.f)<<16|uint32_t(seed)<<8|uint32_t(ND::sat(extra,0.f,1.f)*255.f);
  };
  for(const auto& m:print){
   if(m.a0+m.a1<=0||!left)continue;
   const float X=m.x1-eyeX,Z=m.z1-eyeZ;
   if(X*X+Z*Z>90.f*90.f)continue;
   const float fade=m.foam?1.f-m.age/m.life:std::min(1.f,(m.life-m.age)/(.7f*m.life)),w=m.foam?.13f+.16f*m.age:.105f;
   const uint32_t tint=colour(m.age/m.life,0,0);
   auto at=[&](int end,float e){
    out.push_back({(end?m.x1:m.x0)+m.nx*w*e,.027f,(end?m.z1:m.z0)+m.nz*w*e,tint,e,0,(end?m.a1:m.a0)*fade,m.foam?86u:85u});
   };
   at(0,-1);at(0,1);at(1,1);at(1,1);at(1,-1);at(0,-1);left--;
  }
  for(const auto& b:bit){
   if(b.age>=b.life||!left)continue;
   const float X=b.x-eyeX,Y=b.y-eyeY,Z=b.z-eyeZ,d=std::sqrt(X*X+Y*Y+Z*Z);
   const float open=ND::sat((d-1.3f)*.6f,0.f,1.f);
   if(open<=0)continue;
   const float t=b.age/b.life;
   const uint32_t tint=colour(t,b.seed,b.kind==Drop?1.f:b.y*.4f);
   if(b.kind==Ring){
    auto at=[&](float i,float j){out.push_back({b.x+i*b.size,.031f,b.z+j*b.size,tint,i,j,(1.f-t)*b.dense*open,87});};
    at(-1,-1);at(1,-1);at(1,1);at(1,1);at(-1,1);at(-1,-1);left--;continue;
   }
   // Lengthened along the movement seen from the camera, as in one exposure.
   float ax=b.vx-camX,ay=b.vy,az=b.vz-camZ;
   const float v=std::max(.3f,std::sqrt(ax*ax+ay*ay+az*az));ax/=v;ay/=v;az/=v;
   float bx=ay*Z-az*Y,by=az*X-ax*Z,bz=ax*Y-ay*X;
   const float n=std::max(.05f*d,std::sqrt(bx*bx+by*by+bz*bz));bx/=n;by/=n;bz/=n;
   float half,wide,dense=b.dense*open;uint32_t kind;
   if(b.kind==Drop){half=b.size+std::min(.17f,v*.0075f);wide=std::max(b.size,.0011f*d);kind=90;dense*=std::min(1.f,b.size/(.0009f*d));}
   else if(b.kind==Sheet){half=b.size*(1.10f+std::min(.55f,v*.028f));wide=b.size*.72f;kind=89;}
   else{half=b.size*1.12f;wide=b.size;kind=88;}
   auto at=[&](float i,float j){out.push_back({b.x+ax*half*i+bx*wide*j,std::max(.03f,b.y+ay*half*i+by*wide*j),b.z+az*half*i+bz*wide*j,tint,i,j,dense,kind});};
   at(-1,-1);at(1,-1);at(1,1);at(1,1);at(-1,1);at(-1,-1);left--;
  }
 }
};
