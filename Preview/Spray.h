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
 struct Print{float x0,z0,x1,z1,nx,nz,a0,a1,age,life;bool foam;float mx=0,mz=0,broad=0,grow=0,run=0,lag=0;};
 static constexpr int bits=1500,prints=900;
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
 // Afloat. The jet and the two curtains off the bows are whole bodies of water,
 // drawn as ribbons along the path the water takes; only what tears off them is
 // drops and mist. On the river stay a broad trail of foam and two crests that
 // run outwards.
 struct Boat{bool on=false;float x=0,z=0,a=0,v=0,go=0,jet=0,turn=0,flow=0,past=0,cave=0;}boat;
 float wakeAt=0;struct Tail{float x=0,z=0,a=0,nx=0,nz=0,lag=0;bool on=false;}tail[5];float fell=0;
 float leave()const{return (2.5f+.075f*boat.v)*(.7f+.3f*boat.jet);} // How fast the jet goes up.
 float bow()const{return .45f+.050f*boat.v;}   // And the curtains.
 void wake(const ND::Game& g,float x,float z,float a,float dt,float vX,float vZ){
  const float s=std::sin(a),c=std::cos(a),v=std::hypot(vX,vZ),go=ND::sat((v-1.f)/13.f,0.f,1.f)*g.hull,soft=std::min(1.f,5.f*dt);
  auto& b=boat;
  if(!b.on){
   // Into the river: a crown of water all around, the higher the harder it fell.
   b=Boat{};b.on=true;const float hard=std::min(1.f,.25f+fell*.12f+v*.02f);
   for(int i=0;i<260;i++){
    const float t=6.2831853f*rng.next(),r=1.25f*std::cos(t),f=2.3f*std::sin(t),out=roll(.6f,2.6f)*(.5f+hard),up=roll(1.2f,4.6f)*(.35f+.65f*hard);
    const bool sheet=i%6==0,mist=i%9==1;
    add({x+r*c+f*s,.06f,z-r*s+f*c,vX*.55f+(std::cos(t)*c+std::sin(t)*s)*out,mist?up*.5f:up,vZ*.55f+(std::sin(t)*c-std::cos(t)*s)*out,0,sheet?roll(.45f,.8f):mist?roll(.8f,1.5f):2.f,sheet?roll(.12f,.24f):mist?roll(.35f,.6f):roll(.003f,.011f),hard*roll(.45f,.95f),sheet?Sheet:mist?Mist:Drop,0});
   }
  }
  b.x=x;b.z=z;b.a=a;b.v+=(v-b.v)*soft;b.go+=(go-b.go)*soft;b.jet+=((g.throttle?g.boosting?1.45f:1.10f:.0f)-b.jet)*std::min(1.f,8.f*dt);b.turn+=(g.body.input-b.turn)*soft;b.cave+=(g.bubble-b.cave)*std::min(1.f,6.f*dt);
  b.flow=std::fmod(b.flow+dt*(9.f+.45f*v),256.f);b.past=std::fmod(b.past+dt*std::max(2.f,v),256.f);
  auto put=[&](float r,float f,float y,float out,float up,float on,float life,float size,float dense,Kind kind){add({x+r*c+f*s,y,z-r*s+f*c,vX*on+out*c,up,vZ*on-out*s,0,life,size,dense,kind,0});};
  wakeAt+=dt*(b.go*60.f+b.jet*150.f);
  // The bubble leaves a street of fine white behind it, and sheds drops along its rim.
  if(b.cave>.1f)for(int k=0;k<4;k++){const float side=rng.next()<.5f?-1.f:1.f,f=-roll(1.f,9.f);
   if(k<2)put(side*roll(.4f,1.9f),f-3.f,roll(.1f,.5f),side*roll(.4f,2.2f),roll(.3f,1.6f),roll(.25f,.6f),roll(.5f,1.1f),roll(.3f,.6f),.55f*b.cave,Mist);
   else put(side*(1.5f+.06f*-f),f,roll(.1f,.9f),side*roll(.5f,3.f),roll(.5f,3.5f),roll(.5f,.85f),1.1f,roll(.003f,.008f),.8f*b.cave,Drop);}
  for(int k=0;k<20&&wakeAt>=1.f;k++){
   wakeAt-=1.f;const float pick=rng.next();
   if(pick<.14f*b.go){
    // Torn from the upper edge of a curtain.
    const float side=rng.next()<.5f?-1.f:1.f,t=roll(.05f,.32f),out=.7f+.10f*v,up=bow();
    put(side*(1.24f+out*t),1.9f-v*t*.85f,.06f+up*t-4.9f*t*t,side*out*roll(.8f,1.5f),(up-9.81f*t)+roll(.1f,.9f),roll(.05f,.25f),1.4f,roll(.0025f,.0075f),roll(.35f,.8f)*b.go,Drop);
   }else if(pick<.80f){
    const float t=roll(0.f,.30f);
    put(roll(-.10f,.10f)+t*b.turn*1.8f,-2.45f-7.f*t,.30f+leave()*t,roll(-1.1f,1.1f),leave()-9.81f*t+roll(-.3f,1.f),v>.5f?1.f-(8.f+.2f*v)/std::max(8.f,v):0.f,1.6f,roll(.003f,.009f),roll(.35f,.85f)*b.jet,Drop);
   }else{
    // Mist where the jet comes down.
    const float t=leave()/4.9f;
    put(roll(-.6f,.6f)+t*b.turn*2.6f,-2.6f-t*(7.f+.35f*v),.12f,roll(-.6f,.6f),roll(.4f,1.1f),roll(.05f,.35f),roll(.6f,1.2f),roll(.25f,.45f),(.25f+.75f*b.go)*b.jet*roll(.3f,.6f),Mist);
   }
  }
  for(int k=0;k<5;k++){
   // Foam behind the jet, behind each float, and the crests off the bows.
   auto& t=tail[k];const float side=k&1?1.f:-1.f,r=k==4?0.f:side*(k<2?.95f:1.28f),f=k==4?-3.0f:k<2?-2.4f:1.2f,X=x+r*c+f*s,Z=z-r*s+f*c,l=std::hypot(X-t.x,Z-t.z);
   if(!t.on||l>7.f){t={X,Z,0,c,-s,0,true};continue;}
   t.lag+=dt;if(l<.6f)continue;
   const float now=(k==4?.35f+.65f*b.jet:k<2?.80f:.55f)*b.go,nx=-(Z-t.z)/l,nz=(X-t.x)/l,sign=nx*c-nz*s<0?-1.f:1.f;
   Print q{t.x,t.z,X,Z,nx*sign,nz*sign,t.a,now,0,k==4?7.5f:k<2?5.f:3.6f,true};
   q.mx=t.nx;q.mz=t.nz;q.broad=k==4?.55f:k<2?.24f:.10f;q.grow=k==4?.26f:k<2?.17f:.06f;q.lag=t.lag;q.run=k<2||k==4?0.f:side*(.9f+.045f*v);lay(q);
   t={X,Z,now,q.nx,q.nz,0,true};
  }
 }
 // The ribbons of the jet and the curtains, in the boat's own frame.
 void pour(std::vector<ND::V>& out,size_t& left,float eyeX,float eyeY,float eyeZ)const{
  if(!boat.on)return;
  const float s=std::sin(boat.a),c=std::cos(boat.a);
  struct P{float r,y,f;};
  auto ribbon=[&](P a,P b,P d,P e,float s0,float s1,float a0,float a1,float phase,uint32_t seed){ // a,b: across the start; d,e: across the end.
   if(!left)return;left--;
   const uint32_t ph=uint32_t(phase*256.f)&0xffffu,tint=ph<<8|seed;
   auto put=[&](const P& p,float across,float along,float dense){
    const float X=boat.x+p.r*c+p.f*s,Y=std::max(.03f,p.y),Z=boat.z-p.r*s+p.f*c,far=std::sqrt((X-eyeX)*(X-eyeX)+(Y-eyeY)*(Y-eyeY)+(Z-eyeZ)*(Z-eyeZ));
    out.push_back({X,Y,Z,tint,across,along,dense*ND::sat((far-.9f)*.8f,0.f,1.f),110});};
   put(a,-1,s0,a0);put(b,1,s0,a0);put(e,1,s1,a1);put(e,1,s1,a1);put(d,-1,s1,a1);put(a,-1,s0,a0);
  };
  if(boat.jet>.03f){
   // Out of the nozzle, up, and down into the wake.
   const float up=leave()*(.45f+.55f*boat.jet),T=(up+std::sqrt(up*up+19.62f*.30f))/9.81f,back=7.5f+3.f*boat.jet+.10f*boat.v;constexpr int n=13;
   auto at=[&](float t){return P{boat.turn*(1.6f*t+1.9f*t*t),.30f+up*t-4.905f*t*t,-2.40f-back*t-.30f*boat.v*t*t};};
   for(int layer=0;layer<3;layer++){
    const float tilt=layer*1.0471976f+.15f,cs=std::cos(tilt),sn=std::sin(tilt);
    for(int i=0;i<n;i++){
     const float t0=T*i/n,t1=T*(i+1)/n;const P p=at(t0),q=at(t1);
     auto wide=[&](float t){return (.15f+.62f*t+.95f*t*t)*(.75f+.25f*boat.jet);};auto thick=[&](float t){const float k=t/T;return boat.jet*(.88f-.50f*k)*(1.f-ND::sat((k-.82f)/.18f,0.f,1.f));};
     auto side=[&](const P& m,float t,float e){const float w=wide(t)*e;return P{m.r+w*cs,m.y+w*sn*.55f,m.f};};
     ribbon(side(p,t0,-1),side(p,t0,1),side(q,t1,-1),side(q,t1,1),-(p.f+2.4f),-(q.f+2.4f),thick(t0),thick(t1),boat.flow,uint32_t(layer*37+11));
    }
   }
  }
  // The bubble itself: a skin of glass and torn water from the disc at the bow over the
  // car, closing behind it. Clear where one looks straight through, white at its rim.
  if(boat.cave>.03f){
   constexpr int rings=16,parts=12;const float length=12.5f+.045f*boat.v;
   struct Q{float X,Y,Z,rim,along;};Q grid[rings+1][parts+1];
   for(int i=0;i<=rings;i++)for(int j=0;j<=parts;j++){
    const float t=float(i)/rings,a=3.1415927f*j/parts,f=3.5f-length*t,u=t<.30f?1.f-t/.30f:(t-.30f)/.70f,w=std::sqrt(std::max(0.f,1.f-u*u)),wave=1.f+.03f*std::sin(f*1.9f+boat.past*2.1f+a*3.f)+.02f*std::sin(a*5.f-boat.past*3.f);
    const float r=std::cos(a)*(.14f+2.05f*w)*wave+boat.turn*2.4f*t*t,y=std::sin(a)*(.10f+1.95f*w)*wave,X=boat.x+r*c+f*s,Y=std::max(.03f,y),Z=boat.z-r*s+f*c;
    float vx=eyeX-X,vy=eyeY-Y,vz=eyeZ-Z;const float l=std::max(.1f,std::sqrt(vx*vx+vy*vy+vz*vz)),tip=(t<.30f?.75f*u*u:-.45f*u*u);
    float nx=std::cos(a)*c+tip*s,ny=std::sin(a),nz=-std::cos(a)*s+tip*c;const float m=std::max(.1f,std::sqrt(nx*nx+ny*ny+nz*nz)),face=std::abs(nx*vx+ny*vy+nz*vz)/(l*m);
    grid[i][j]={X,Y,Z,boat.cave*(.20f+1.05f*std::pow(1.f-std::min(1.f,face),1.5f)+(t<.10f?.55f*(1.f-t*10.f):0.f))*(1.f-.75f*t*t)*ND::sat((l-.5f)*1.1f,0.f,1.f),f};
   }
   const uint32_t tint=uint32_t(boat.past*64.f)&0xffffu;
   for(int i=0;i<rings;i++)for(int j=0;j<parts&&left;j++,left--)for(int k:{0,1,3,3,2,0}){const auto& q=grid[i+(k>>1)][j+(k&1)];out.push_back({q.X,q.Y,q.Z,tint,float(j+(k&1)),q.along,q.rim,118});}
  }
  if(boat.go>.05f)for(float side:{-1.f,1.f})for(int layer=0;layer<2;layer++){
   const float up=bow()*(layer?.62f:1.f)*(.35f+.65f*boat.go),out_=(.7f+.10f*boat.v)*(layer?1.35f:1.f),T=2.f*up/9.81f+.05f;constexpr int n=8;
   for(int i=0;i<n;i++){
    const float t0=T*i/n,t1=T*(i+1)/n;
    auto foot=[&](float t){return P{side*(1.15f+.35f*t),.02f,1.95f-boat.v*.85f*t};};
    auto top=[&](float t){return P{side*(1.18f+out_*t),.05f+up*t-4.905f*t*t,1.95f-boat.v*.85f*t};};
    auto thick=[&](float t){const float k=t/T;return (1.f-.8f*boat.cave)*boat.go*(layer?.24f:.42f)*std::min(1.f,k*5.f+.25f)*(1.f-k*k);};
    ribbon(foot(t0),top(t0),foot(t1),top(t1),boat.v*.85f*t0,boat.v*.85f*t1,thick(t0),thick(t1),boat.past,uint32_t(130+layer*41+(side>0?17:0)));
   }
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
  if(g.airborne)fell=std::max(0.f,-g.fall);else if(!g.soaked)fell=0;
  const bool afloat=g.soaked&&!g.airborne&&(ND::Real::city().open||g.alt<.2f)&&g.real()&&!touring,off=afloat||(g.airborne&&!touring);
  if(off){
   // No tyre touches anything.
   camX=camZ=0;if(own.known&&dt>0&&std::hypot(view.x-own.x,view.z-own.z)<12.f){camX=(view.x-own.x)/dt;camZ=(view.z-own.z)/dt;}
   for(auto& w:own.wheel)w.on=false;own.x=view.x;own.z=view.z;own.known=true;
   if(afloat)wake(g,view.x,view.z,view.angle,dt,camX,camZ);
  }else car(own,wet,view.x,view.z,view.angle,crossing(g.x,g.z)||touring?0.f:g.offset,dt,1.f,true);
  if(!afloat){for(auto& t:tail)t.on=false;boat.on=false;}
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
  pour(out,left,eyeX,eyeY,eyeZ);
  for(const auto& m:print){
   if(m.a0+m.a1<=0||!left)continue;
   const float X=m.x1-eyeX,Z=m.z1-eyeZ;
   if(X*X+Z*Z>90.f*90.f)continue;
   const float fade=m.foam?1.f-m.age/m.life:std::min(1.f,(m.life-m.age)/(.7f*m.life)),w=m.broad>0?m.broad+m.grow*m.age:m.foam?.13f+.16f*m.age:.105f;
   const uint32_t tint=colour(m.age/m.life,0,0);
   if(m.broad>0){
    // A boat's: it widens, and the crests run outwards.
    
    auto lie=[&](int end,float e){const float old=m.age+(end?0.f:m.lag),w=m.broad+m.grow*old,away=m.run*old;const float nx=end?m.nx:m.mx,nz=end?m.nz:m.mz,o=away+w*e;out.push_back({(end?m.x1:m.x0)+nx*o,.024f,(end?m.z1:m.z0)+nz*o,tint|(m.run!=0?1u:0u),e,0,(end?m.a1:m.a0)*fade,111});};
    lie(0,-1);lie(0,1);lie(1,1);lie(1,1);lie(1,-1);lie(0,-1);left--;continue;
   }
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
