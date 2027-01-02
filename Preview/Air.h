#pragma once
#include <algorithm>
#include <cmath>
namespace ND {
// What the air is like this moment: the same for every pixel, and until 2.0 worked
// out again by each of them, a fifth of what the ground took. readAir(), haze(),
// sunLight() and skyLight() in street.frag, once a frame. Any change belongs in both.
struct Air {
 float sun[4],side[4],warm[4],dome[4],beam[4],haze0[4],haze1[4],sunE[4],skyE[4]; // sun: where it really is, and how much night.
 static Air of(float hour,float overcast,float light,float key,bool real){
  static constexpr float Side[9][3]={{0,0,0},{.312f,.286f,.319f},{.417f,.381f,.430f},{.603f,.448f,.463f},{.757f,.657f,.569f},{.731f,.727f,.704f},{.722f,.775f,.798f},{.714f,.795f,.833f},{.679f,.781f,.838f}};
  static constexpr float Warm[9][3]={{.045f,.026f,.010f},{.064f,.026f,.006f},{.178f,.067f,.021f},{.359f,.221f,.054f},{.242f,.320f,.227f},{.268f,.263f,.235f},{.267f,.204f,.154f},{.171f,.118f,.083f},{.041f,.034f,.026f}};
  static constexpr float Dome[9][3]={{0,0,0},{.117f,.147f,.210f},{.204f,.229f,.308f},{.345f,.318f,.411f},{.394f,.405f,.514f},{.380f,.441f,.565f},{.382f,.473f,.614f},{.371f,.480f,.630f},{.389f,.511f,.671f}};
  static constexpr float Beam[9][3]={{1,.036f,0},{1,.036f,0},{1,.036f,0},{1,.072f,0},{1,.389f,.127f},{1,.599f,.365f},{1,.744f,.564f},{1,.842f,.716f},{1,.916f,.842f}};
  static constexpr float At[9]={-.20f,-.13f,-.07f,-.01f,.05f,.13f,.25f,.45f,.90f};
  auto step=[](float a,float b,float x){x=std::clamp((x-a)/(b-a),0.f,1.f);return x*x*(3-2*x);};auto mix=[](float a,float b,float t){return a+(b-a)*t;};
  Air r{};const float turn=(hour-6.f)*.26179939f,a=std::sin(turn);float s[3]={std::cos(turn),a*.86f+.132f,-.49f*std::abs(a)};
  const float l=1.f/std::sqrt(s[0]*s[0]+s[1]*s[1]+s[2]*s[2]),y=s[1]*l,night=1.f-step(-.17f,-.03f,y),dusk=step(0.f,.36f,light),day=step(.39f,.91f,light);
  for(int k=0;k<3;k++)r.sun[k]=s[k]*l;r.sun[3]=night;
  int i=0;for(int k=1;k<8;k++)if(y>At[k])i=k;const float t=std::clamp((y-At[i])/(At[i+1]-At[i]),0.f,1.f),w=std::abs(key);
  static constexpr float fog[3]={.034f,.075f,.157f},lamps[3]={.105f,.066f,.030f},glow[3]={.19f,.24f,.36f},grey0[3]={.115f,.188f,.292f},grey1[3]={.45f,.455f,.452f},
   moon[3]={.052f,.082f,.155f},dark[3]={.029f,.044f,.088f},part[3]={.3f,.5f,.2f},cloudy[3]={1.07f,1.11f,1.16f};
  float sum=0;
  for(int k=0;k<3;k++){
   r.side[k]=mix(Side[i][k],Side[i+1][k],t);r.warm[k]=mix(Warm[i][k],Warm[i+1][k],t);r.dome[k]=mix(Dome[i][k],Dome[i+1][k],t);r.beam[k]=mix(Beam[i][k],Beam[i+1][k],t);
   const float air=r.side[k]*(1-.35f*night)+fog[k]*night+(real?lamps[k]*night:0.f),grey=grey0[k]+grey1[k]*light,m=overcast*.58f;
   r.haze0[k]=mix(air,grey,m);r.haze1[k]=(r.warm[k]*1.15f+glow[k]*night)*(1-m);
   r.sunE[k]=(key<0?moon[k]:mix(r.beam[k],1.f,.10f)*mix(2.6f,3.05f,day)*dusk)*w*(1-.9f*overcast);
   r.skyE[k]=r.dome[k]*mix(.66f,1.34f,day)*step(-.20f,.02f,y)+dark[k]*night;sum+=r.skyE[k]*part[k];
  }
  for(int k=0;k<3;k++)r.skyE[k]=mix(r.skyE[k],sum*cloudy[k],overcast*.75f);
  return r;
 }
};
}
