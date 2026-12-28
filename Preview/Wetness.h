#pragma once
#include "../Source/NeonDrive/TrafficClock.h"
#include "Weather.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace ND {
// Water on the road. The day passes 24 times faster than a real one, so a
// street that takes half an hour to dry in the sun takes over a minute here.
// soak: the thin film that darkens the asphalt. fill: how high the water
// stands in the dips. The film goes first, the puddles shrink for longer.
struct Wetness {
 float soak=0,fill=0;
 bool ready=false;
 static float rainfall(int weather,float seconds){
  const float cloud=Weather::coverage(weather,seconds);
  return weather==3?1.f:weather?0.f:TrafficClock::smooth((cloud-.7f)*3.8f);
 }
 void tick(float dt,float rain,float cloud,float daylight){
  const float sun=daylight*(1.f-std::clamp(cloud,0.f,1.f));
  if(rain>.02f){
   soak+=(1.f-soak)*(1.f-std::exp(-dt*rain/9.f));
   const float level=.45f+.55f*rain;
   if(level>fill)fill+=(level-fill)*(1.f-std::exp(-dt*rain/15.f));
  }else{
   soak-=dt*(.0014f+.0022f*daylight+.0088f*sun);
   fill-=dt*(.0004f+.0008f*daylight+.0040f*sun);
   // A film is kept wet around standing water, not everywhere.
  }
  soak=std::clamp(soak,0.f,1.f);fill=std::clamp(fill,0.f,1.f);
 }
 // The state the road would be in after ten minutes of this weather.
 void settle(int weather,float seconds,float daylight){
  soak=fill=0;ready=true;
  for(int i=600;i>0;i--){
   const float at=seconds-float(i);
   tick(1.f,rainfall(weather,at),Weather::coverage(weather,at),daylight);
  }
 }
 // Three bytes in one float, which holds 24 bits exactly.
 static float pack(float rain,float soak,float fill){
  auto byte=[](float v){return uint32_t(std::clamp(v,0.f,1.f)*255.f+.5f);};
  return float(byte(rain)+256u*byte(soak)+65536u*byte(fill));
 }
 // The same relief as in street.frag, so wheels meet the puddles you see.
 static float noise(float x,float y){
  auto f=[](float v){return v-std::floor(v);};
  float a=f(x*.1031f),b=f(y*.1030f),c=f(x*.0973f);
  const float d=a*(b+33.33f)+b*(c+33.33f)+c*(a+33.33f);
  a+=d;b+=d;c+=d;
  return f((a+b)*c);
 }
 static float field(float x,float y){
  const float px=std::floor(x),py=std::floor(y);
  float u=x-px,v=y-py;u=u*u*(3.f-2.f*u);v=v*v*(3.f-2.f*v);
  const float a=noise(px,py),b=noise(px+1,py),c=noise(px,py+1),d=noise(px+1,py+1);
  const float p=a+(b-a)*u,q=c+(d-c)*u;
  return p+(q-p)*v;
 }
 static float ramp(float a,float b,float v){v=std::clamp((v-a)/(b-a),0.f,1.f);return v*v*(3.f-2.f*v);}
 // across: metres from the centre line, or 0 inside a crossing.
 static float relief(float x,float z,float across){
  auto wrap=[](float v){v+=50000.f;return v-100000.f*std::floor(v/100000.f)-50000.f;};
  x=wrap(x);z=wrap(z);across=std::abs(across);
  const float lane=std::abs(std::fmod(across,4.5f)-2.25f),rut=1.f-ramp(.16f,.52f,std::abs(lane-.80f));
  return .62f*field(x*.137f,z*.137f)+.38f*field(x*.83f,z*.61f)+.17f*ramp(7.6f,9.8f,across)+(across>0?.035f*rut:0.f);
 }
 float shore()const{return 1.10f-.86f*fill;}
 // 0 on open asphalt, 1 in the deepest puddles, about five centimetres. The
 // camber drains the rest, however much it shines, so only dips throw water.
 float depth(float x,float z,float across)const{
  return std::clamp((relief(x,z,across)-std::max(shore()+.03f,.585f))/.21f,0.f,1.f);
 }
};
}
