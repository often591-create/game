#pragma once
#include "RoadSim.h"

namespace ND {
// How the car body, front wheels and chase camera follow the drive. This only
// changes what is drawn. The simulation, its records and collisions never
// read these values.
struct CarMotion {
 float yaw=0,yawRate=0,view=0,viewRate=0;
 float lean=0,leanRate=0,dive=0,diveRate=0,wheels=0;
 float track=0,speed=0,vx=0,x=0,z=0;
 float alt=0,lift=0,liftRate=0,rock=0,rockRate=0,nod=0,nodRate=0;
 bool ready=false,wasArc=false,free=false;
 int seen=0;

 // Uneven ground, fixed to the place, so it can be felt more at speed.
 static float shake(const Game& g,int k){
  if(g.dirt<.02f)return 0;
  const float at=float(std::fmod(g.trip,5000.))+(k<2?1.32f:-1.32f),side=k&1?2.1f:0.f;
  return g.dirt*sat(g.body.pace()/9.f)*(.030f*std::sin(at*1.9f+side)+.022f*std::sin(at*4.3f+side*1.7f)+.012f*std::sin(at*9.1f+side*3.f));
 }
 // Free steering: the body goes where the physics put it. The camera looks
 // between the nose and the direction of travel, so a drift shows the flank.
 void freely(Game& g,float dt){
  const float dx=g.x-x,dz=g.z-z;
  const int shifts=g.gearbox.ups+g.gearbox.downs;
  if(!free||dt<=0||dx*dx+dz*dz>900.f){*this=CarMotion{};free=true;track=g.heading;seen=shifts;}
  if(shifts!=seen)diveRate-=.17f*g.gearbox.kick;
  seen=shifts;
  const float turned=dt>0?rad(g.heading-track):0.f;
  const auto& b=g.body;
  const float aim=.60f*sat(b.angle(),-.85f,.85f);
  const float roll=sat(b.ay*.0034f,-.078f,.078f),pitch=sat(-b.ax*.0024f,-.026f,.040f);
  const int steps=std::clamp(int(std::ceil(dt/.004f)),1,40);
  const float h=dt/steps,rate=dt>0?turned/dt:0.f;
  for(int i=0;i<steps;i++){
   viewRate+=h*(-64.f*(view-aim)-13.5f*viewRate);view+=h*(viewRate-rate);
   leanRate+=h*(-95.f*(lean-roll)-10.5f*leanRate);lean+=h*leanRate;
   diveRate+=h*(-80.f*(dive-pitch)-11.f*diveRate);dive+=h*diveRate;
  }
  view=sat(view,-.85f,.85f);
  track=g.heading;x=g.x;z=g.z;speed=g.speed;
  // Each wheel stands on what is under it. The springs take the edge off.
  float h4[4];const float fs=std::sin(g.angle),fc=std::cos(g.angle);
  for(int k=0;k<4;k++){const float i=k<2?1.32f:-1.32f,j=k&1?.80f:-.80f;h4[k]=g.height(g.x+fs*i+fc*j,g.z+fc*i-fs*j)+shake(g,k);}
  const float up=.25f*(h4[0]+h4[1]+h4[2]+h4[3]),right=(h4[1]+h4[3]-h4[0]-h4[2])/3.2f,front=(h4[0]+h4[1]-h4[2]-h4[3])/5.28f;
  // On a hill the springs follow the slope, not every millimetre of it.
  const float climb=dt>0&&g.real()?sat((g.alt-alt)/dt,-28.f,28.f):0.f;alt=g.alt;
  if(std::abs(lift-up)>2.5f){lift=up;liftRate=0;}
  if(g.airborne){lift+=g.alt+h4[0]*0.f-lift;liftRate=g.fall;}
  for(int i=0;i<steps&&!g.airborne;i++){
   liftRate+=h*(-420.f*(lift-up)-24.f*(liftRate-climb));lift+=h*liftRate;
   rockRate+=h*(-380.f*(rock-right)-22.f*rockRate);rock+=h*rockRate;
   nodRate+=h*(-380.f*(nod-front)-22.f*nodRate);nod+=h*nodRate;
  }
  // Springs give a hand's breadth on landing and then the stops hold.
  if(!g.airborne&&lift<up-.11f){lift=up-.11f;liftRate=std::max(liftRate,climb);}
  g.lift=lift;
  g.slip=0;g.look=view;g.lean=(lean+rock)*(1.f-g.fold());g.dive=(dive-nod)*(1.f-g.fold());g.wheels=b.lock*(1.f-g.fold());
 }
 void tick(Game& g,float dt,float steer){
  if(g.loose&&g.rolling){freely(g,dt);return;}
  if(free){*this=CarMotion{};}
  const float turned=rad(g.track-track);
  const float dx=g.x-x,dz=g.z-z;
  // A jump on the map starts from rest. A region change moves by 100 km.
  // Every gear change nudges the body: back on the way up, forward on the way down.
  const int shifts=g.gearbox.ups+g.gearbox.downs;
  if(shifts!=seen&&ready)diveRate-=.17f*g.gearbox.kick;
  seen=shifts;
  if(!ready||dt<=0||std::abs(turned)>.6f||dx*dx+dz*dz>900.f){
   *this=CarMotion{};ready=true;seen=shifts;
  }else{
   const bool arc=g.radius>0;
   const float rate=turned/dt,forward=g.speed<0?-1.f:1.f;
   // vx is a marker, not a real side speed, while the car follows an arc.
   const float side=arc||wasArc?0.f:sat((g.vx-vx)/dt,-30.f,30.f);
   const float pull=g.speed*rate+side*.45f,push=sat((g.speed-speed)/dt,-24.f,24.f);
   const float nose=arc?g.turn*.075f:forward*std::atan2(g.vx,std::max(9.f,std::abs(g.speed)));
   const float roll=sat(pull*.0032f,-.068f,.068f),pitch=sat(-push*.0022f,-.022f,.036f);
   float lock=steer*.30f/(1.f+std::abs(g.speed)/24.f)+forward*rate*3.4f/std::max(7.f,std::abs(g.speed));
   if(arc)lock=g.turn*.38f;
   else if(g.turn&&g.junction>0&&g.junction<24.f)lock=g.turn*.12f;
   lock=sat(lock,-.42f,.42f);
   const int steps=std::clamp(int(std::ceil(dt/.004f)),1,40);
   const float h=dt/steps;
   for(int i=0;i<steps;i++){
    // The nose eases into the turn, then holds the line of the road.
    yawRate+=h*(-150.f*(yaw-nose)-19.f*(yawRate-rate));yaw+=h*(yawRate-rate);
    // The camera is damped against the world, so it trails a steady turn.
    viewRate+=h*(-46.f*(view-.28f*yaw)-13.6f*viewRate);view+=h*(viewRate-rate);
    leanRate+=h*(-95.f*(lean-roll)-10.5f*leanRate);lean+=h*leanRate;
    diveRate+=h*(-80.f*(dive-pitch)-11.f*diveRate);dive+=h*diveRate;
    wheels+=(lock-wheels)*std::min(1.f,h*11.f);
   }
   yaw=sat(yaw,-.45f,.45f);view=sat(view,-.46f,.46f);
  }
  track=g.track;speed=g.speed;vx=g.vx;x=g.x;z=g.z;wasArc=g.radius>0;
  g.slip=rad(g.track+yaw-g.angle);g.look=rad(g.track+view-g.angle);
  g.lean=lean;g.dive=dive;g.wheels=wheels;g.lift=0;
 }
};
}
