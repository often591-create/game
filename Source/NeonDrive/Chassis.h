#pragma once
#include <algorithm>
#include <cmath>

namespace ND {
// A car as two axles with tyres that let go. Speeds are in the car's own
// frame: u forwards, w to the right, r the yaw rate, clockwise positive.
// Forces are per unit of mass, so grip and braking are both m/s².
struct Chassis {
 static constexpr float base=2.6f,front=1.24f,rear=1.36f,inertia=1.75f,hold=.38f;
 // Share of the engine that drives the rear wheels.
 static constexpr float drive[16]={.85f,0,.60f,1,.70f,1,.65f,1,.60f,1,.70f,1,1,1,1,1};
 static constexpr float grips[16]={23.f,20.5f,21.5f,20.5f,22.f,19.f,20.f,18.f,16.f,15.f,23.f,25.f,18.f,19.5f,23.5f,22.5f};
 int car=12;
 // Fitted parts: grip of the tyres, and how quickly the car answers.
 float rubber=1,keen=1;
 float u=0,w=0,r=0;
 float input=0,lock=0;
 // For the sound, smoke and display: how far each axle is past its grip.
 bool sliding=false;float calm=0,push=0;
 float slipFront=0,slipRear=0,ax=0,ay=0,spinning=0;

 float pace()const{return std::hypot(u,w);}
 float angle()const{return pace()<2.5f||u<0?0.f:std::atan2(w,u);}
 float grip()const{return grips[std::clamp(car,0,15)];}
 // Side force over slip: rises, peaks, then falls to a sliding level.
 static float tyre(float s){
  const float a=std::abs(s);
  const float f=a<1.f?a*(1.5f-.5f*a*a):std::max(.80f,1.f-.075f*(a-1.f));
  return std::copysign(f,s);
 }
 static float limit(float v,float lo,float hi){return v<lo?lo:v>hi?hi:v;}
 // Largest useful steering angle: what the grip can turn at this speed plus
 // the slip at which the front tyres peak. More would only scrub.
 float travel()const{return std::min(.56f,.115f+base*1.1f*rubber*grip()/std::max(1.f,u*u));}

 // thrust: engine acceleration at the wheels. brake: demanded deceleration.
 void tick(float dt,float steer,float thrust,float brake,bool hand){
  const int steps=std::clamp(int(std::ceil(dt/.0022f)),1,24);
  const float h=dt/steps;
  for(int i=0;i<steps;i++)advance(h,steer,thrust,brake,hand);
 }
private:
 void advance(float h,float steer,float thrust,float brake,bool hand){
  const float A=grip()*1.1f*rubber,v=std::abs(u);
  // Hands take a moment to turn the wheel, more so at speed.
  const bool easing=std::abs(steer)<std::abs(input)||steer*input<0;
  const float hands=(easing?9.f:6.2f)-2.2f*std::min(1.f,v/70.f);
  input+=limit(steer-input,-hands*keen*h,hands*keen*h);
  const float beta=angle();
  // In a slide the front wheels are let go towards the direction of travel,
  // as a driver would. The input then sets how deep the slide is.
  const float slide=sliding?limit((std::abs(beta)-.05f)/.12f,0.f,1.f):0.f;
  lock=limit(input*travel()*(1.f-.25f*slide)+beta*.86f*slide,-.62f,.62f);
  // Only the handbrake starts a slide. Without it the rear tyres hold.
  // A short pull is enough: the first third of a second carries the tail out
  // even when the lever is let go again.
  if(hand&&u>6.f&&std::abs(input)>.12f){if(!sliding)push=.34f;sliding=true;calm=0;}
  else if(sliding){
   calm=std::abs(beta)<.07f||u<4.f?calm+h:0.f;
   if(calm>.2f&&push<=0)sliding=false;
  }
  const float share=drive[std::clamp(car,0,15)];
  const float moving=limit(u*5.f,-1.f,1.f);
  float along=thrust-moving*(brake+(hand?5.5f:0.f));
  const float shift=limit(ax*.0065f,-.13f,.13f);
  const float loadF=.50f-shift,loadR=.50f+shift;
  // Pulling and braking take their share out of the cornering grip.
  auto left=[&](float used,float load){
   const float q=std::min(.80f,std::abs(used)/(A*load*1.28f));
   return std::sqrt(1.f-q*q);
  };
  const float engine=hand?0.f:thrust;
  // Wheels already spinning in a slide keep spinning while the throttle is
  // open, so a drift is held with the pedal and ended by lifting off.
  const float held=!sliding?1.32f:1.f-hold*std::max(.42f,share)*slide*(engine>.5f?std::abs(input):0.f);
  const float gripF=A*loadF*left(engine*(1.f-share)+brake*.60f,loadF);
  const float gripR=A*loadR*(hand||push>0?.32f:1.f)*left(engine*share*(1.f-.65f*slide*(1.f-std::abs(input)))+brake*.36f,loadR)*1.045f*held;
  const float forward=std::max(v,3.f);
  const float alphaF=std::atan2(w+front*r,forward)-(u<0?-lock:lock);
  const float alphaR=std::atan2(w-rear*r,forward);
  slipFront=std::abs(alphaF)/.120f;slipRear=std::abs(alphaR)/.112f;
  const float F=-gripF*tyre(alphaF/.120f),R=-gripR*tyre(alphaR/.112f);
  const float cl=std::cos(lock),sl=std::sin(lock);
  ax=along-F*sl;ay=F*cl+R;
  float turn=(front*F*cl-rear*R)/inertia;
  // Damping. It grows with the slide, and a wall of it stops a full spin.
  turn-=r*(sliding?.9f+1.5f*slide:1.8f);
  if(std::abs(beta)>.68f)turn+=(std::abs(beta)-.68f)*std::copysign(32.f,beta);
  if(push>0){push-=h;if(std::abs(beta)<.52f)turn+=std::copysign(8.5f*std::min(1.f,v/15.f),input);}
  if(!sliding&&std::abs(beta)>.11f&&v>8.f)turn+=(std::abs(beta)-.11f)*std::copysign(60.f,beta);
  const float before=u;
  u+=h*(ax+w*r);w+=h*(ay-before*r);r+=h*turn;
  if(!thrust&&before*u<0&&(brake>0||hand))u=0;
  // Walking pace: no slip, the car simply follows its front wheels.
  const float roll=limit((std::abs(u)-1.5f)/3.5f,0.f,1.f);
  if(roll<1.f&&std::abs(w)<3.f){
   const float k=std::min(1.f,h*14.f*(1.f-roll));
   r+=(u*std::tan(lock)/base-r)*k;w+=(rear*r-w)*k*.6f;
  }
  if(u<-.1f&&std::abs(w)<4.f){
   const float k=std::min(1.f,h*16.f);
   r+=(u*std::tan(lock)/base-r)*k;w-=w*k;
  }
  r=limit(r,-3.4f,3.4f);
  spinning=hand?1.f:limit((engine*share/(A*loadR*1.28f)-.45f)*2.f,0.f,1.f);
 }
};
}
