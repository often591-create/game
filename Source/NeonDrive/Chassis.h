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
 bool sliding=false;float calm=0;
 // The slide: to which side, how deep the player has asked for it, how fast
 // the angle is changing, and how long it has lasted.
 float side=0,depth=0,swing=0,held=0;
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

 // Largest angle of a slide, and the angle up to which it is steady.
 static constexpr float Deep=.76f,Steady=.56f;
 // A tap on the handbrake with the wheel turned starts a slide. From then on
 // the wheel sets its depth: held into the bend the tail comes out further,
 // let go the car straightens within a second or two, turned against it at once,
 // and with another tap it swings over to the other side. Nose and path are
 // guided separately, so an angle can be kept for as long as one likes.
 void drift(float h,float steer,float thrust,float brake,bool hand){
  const float into=input*side,v=pace(),A=grip()*1.1f*rubber;held+=h;
  const bool gas=thrust>.5f,against=into<-.18f;
  // What the player asks for. It builds up and fades in human time.
  const float ask=against?0.f:into>.12f?.36f+.34f*std::min(1.f,into)*std::min(1.f,held*1.1f)+(hand?.10f:0.f):0.f;
  depth+=limit(ask-depth,-(against?1.9f:.62f)*h,(held<.45f?2.1f:.75f)*h);
  const float want=-side*std::min(Deep,depth),beta=v>1.f?std::atan2(w,std::max(.1f,u)):0.f;
  // A soft spring from the present angle to the wanted one: no snap, no wobble.
  swing+=h*((want-beta)*34.f-swing*10.6f);swing=limit(swing,-2.6f,2.6f);
  // The path bends towards the inside, more the further the wheel is turned.
  // It straightens together with the car once the wheel is let go.
  const float hold=(.44f+.40f*limit(into,-.6f,1.f)+.22f*std::min(1.f,std::abs(beta)/.5f))*std::min(1.f,std::max(0.f,into)+std::abs(beta)/.45f);
  const float bendRate=side*limit(A*hold/std::max(v,9.f),0.f,1.15f);
  // Sliding costs speed, the engine gives most of it back.
  const float scrub=1.6f+7.5f*std::abs(beta)*std::abs(beta)+(hand?2.2f:0.f)+(gas?0.f:2.6f)+brake*.8f;
  const float next=std::max(0.f,v+h*(std::min(thrust,9.f)*(1.05f-.75f*std::abs(beta))-scrub));
  const float angle_=beta+h*swing;
  ax=(next-v)/h;ay=bendRate*v;u=next*std::cos(angle_);w=next*std::sin(angle_);
  r=limit(bendRate-swing,-3.2f,3.2f);
  // The front wheels point where the car is going, as an opposite lock.
  lock=limit(beta*.92f+input*.10f,-.62f,.62f);
  slipFront=.55f+.5f*std::abs(beta);slipRear=1.05f+2.3f*std::abs(beta)+(hand?.5f:0.f);spinning=gas||hand?1.f:.4f;
  const bool straight=std::abs(beta)<.085f&&depth<.16f;calm=straight||next<5.f?calm+h:0.f;
  if((calm>.10f&&held>.35f)||next<4.f){sliding=false;side=depth=swing=calm=0;}
 }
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
  if(hand&&u>7.f&&std::abs(input)>.12f){
   const float way=input<0?-1.f:1.f;
   if(!sliding){sliding=true;side=way;depth=std::abs(beta);swing=-r*.35f;held=calm=0;}
   else if(way!=side&&steer*side<0){side=way;held=0;depth=.12f;} // Over to the other side.
  }
  if(sliding){drift(h,steer,thrust,brake,hand);return;}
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
  const float gripR=A*loadR*(hand?.32f:1.f)*left(engine*share*(1.f-.65f*slide*(1.f-std::abs(input)))+brake*.36f,loadR)*1.045f*held;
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
