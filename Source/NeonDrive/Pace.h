#pragma once
#include "Stage.h"

namespace ND {
// Last completed run per course and model. All three courses stay inside
// the home province. Record only render state, never a copy of traffic.
class Pace {
 struct Frame {
  float time,s,x,z,angle,speed,vx,meters,side;
  bool boost;
 };
 static constexpr int models=16,courses=3,capacity=2048;
 static constexpr float spacing=4.f;
 using Run=std::vector<Frame>;
 Run completed[courses*models],current;
 Frame raw{};
 int slot=-1;
 bool committed=false;

 static Frame blend(const Frame& a,const Frame& b,float t){
  auto mix=[t](float x,float y){return x+(y-x)*t;};
  return {mix(a.time,b.time),mix(a.s,b.s),mix(a.x,b.x),mix(a.z,b.z),
          rad(a.angle+rad(b.angle-a.angle)*t),mix(a.speed,b.speed),
          mix(a.vx,b.vx),mix(a.meters,b.meters),mix(a.side,b.side),
          t<.5f?a.boost:b.boost};
 }
 static Frame frame(const Stage& s,const Game& g){
  // Stage stops the car on the finish strip. Keep the trap speed for
  // interpolation up to that instant so it never appears to brake early.
  return {s.elapsed,s.progress,g.x,g.z,g.angle,s.finish>0?s.trap/3.6f:g.speed,
          g.vx,g.meters,g.offset,g.boosting};
 }
 void append(const Frame& f){
  if(!current.empty()&&f.time<=current.back().time){
   if(f.time==current.back().time)current.back()=f;
   return;
  }
  if(current.size()==capacity){
   // A normal mountain run uses about 1,150 samples. Even repeated
   // stop-start driving must not allocate unbounded memory.
   for(int i=1;i<capacity/2;i++)current[i]=current[2*i];
   current[capacity/2]=current.back();
   current.resize(capacity/2+1);
  }
  current.push_back(f);
 }
 const Run& previous()const{return committed?current:completed[slot];}

public:
 void clear(){
  slot=-1;committed=false;current.clear();
 }
 void begin(const Stage& s,const Game& g){
  clear();
  if(s.id<0||s.id>=courses||g.model<0||g.model>=models||s.elapsed!=0)return;
  slot=s.id*models+g.model;
  current.reserve(capacity);
  raw=frame(s,g);append(raw);
 }
 void sample(const Stage& s,const Game& g){
  if(slot<0||committed)return;
  if(s.id!=slot/models||g.model!=slot%models||s.elapsed<raw.time||
     s.progress<raw.s||!std::isfinite(s.elapsed+s.progress)){
   clear();return;
  }
  if(s.elapsed==raw.time)return;
  const Frame f=frame(s,g);
  // Preserve both ends of a stop and the instant a bend or lane edge
  // limits speed, rather than interpolating across a sudden change.
  bool abrupt=std::abs(f.speed-raw.speed)>6||std::abs(f.vx-raw.vx)>5;
  if(abrupt||(raw.speed==0&&f.speed>0))append(raw);
  if(f.s>raw.s){
   for(float mark=current.back().s+spacing;mark<=f.s;mark+=spacing)
    append(blend(raw,f,sat((mark-raw.s)/(f.s-raw.s))));
  }
  // At very low speeds add a time sample, especially during launch.
  if(abrupt||(raw.speed>0&&f.speed==0)||(f.speed>0&&f.time-current.back().time>=.12f))
   append(f);
  raw=f;
  if(s.finish>0){
   append(f);
   completed[slot].swap(current);
   committed=true; // The old opponent remains available on the result screen.
  }
 }
 float previousTime()const{
  return slot<0||previous().empty()?0.f:previous().back().time;
 }
 bool pose(float elapsed,Game& ghost,float& progress)const{
  if(slot<0||previous().empty()||!std::isfinite(elapsed))return false;
  const auto& run=previous();
  auto hi=std::lower_bound(run.begin(),run.end(),elapsed,
    [](const Frame& f,float t){return f.time<t;});
  Frame f;
  if(hi==run.begin())f=run.front();
  else if(hi==run.end())f=run.back();
  else{
   const Frame& a=*(hi-1);
   f=blend(a,*hi,(elapsed-a.time)/(hi->time-a.time));
  }
  bool finished=elapsed>=run.back().time;
  ghost.model=slot%models;ghost.regionX=ghost.regionZ=0;
  ghost.sx=ghost.x=f.x;ghost.sz=ghost.z=f.z;ghost.angle=f.angle;
  ghost.speed=finished?0:f.speed;ghost.vx=finished?0:f.vx;
  ghost.trip=ghost.meters=f.meters;ghost.offset=f.side;ghost.clock=f.time;
  ghost.parked=ghost.speed==0;ghost.boosting=!finished&&f.boost;
  progress=f.s;
  return true;
 }
};
}
