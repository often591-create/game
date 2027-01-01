#include "CloudField.glsl"
// Refreshed on the GPU every frame from the same wind-free fields, light and
// cloud cover. False selects the original direct evaluation.
layout(constant_id=0) const bool CACHED_LIGHT=false;
#ifndef REAL_CITY
#define REAL_CITY
// The real Chongqing has its own set of pipelines, so neither world pays for
// the other. See wearCity() in renderer.cpp.
layout(constant_id=2) const bool REAL=false;
#endif
layout(set=0,binding=7) uniform sampler3D lightCache;
layout(set=0,binding=8) uniform sampler2D shaftCache;
vec3 eyeKm(){
 // On a mountain the clouds stay above: they are only ever seen from below.
 return vec3(pc.eye.x+pc.base.z,min(pc.eye.y,700.),pc.eye.z+pc.base.w)*.001;
}
vec3 cloudUV(vec3 p){
 float wind=pc.action.z/720.;
 return p*.1+vec3(.75-wind,0.,.5625+wind);
}
float density(vec3 uv,float h){
 if(h<=0.||h>=1.)return 0.;
 float layer=profile(h);
 vec4 s=textureLod(atmosphere,uv.xzy,0.);
 float shape=envelope(s,layer);
 if(shape<=0.)return 0.;
 // The filtered UNORM channels stay in [0,1]. Remaining erosion is in
 // [-.0324,.1426] before ripple and [-.0324,.0396] after it. Round all
 // thresholds outwards so only saturated smoothstep results are reused.
 float coarse=.099*(1.-s.g);
 if(shape-coarse<-.084)return 0.;
 if(shape-coarse>.347)return layer;
 vec4 ripple=textureLod(atmosphere,(uv*4.+.14*s.a).xzy,0.);
 float partial=coarse+.066*(1.-ripple.g)+.037*(1.-ripple.a);
 if(shape-partial<-.084)return 0.;
 if(shape-partial>.244)return layer;
 float fine=textureLod(erosion,(uv*12.+.08*ripple.r).xzy,0.).r;
 float erode=partial+.040*(.55-fine);
 return smoothstep(0.,.255,shape-erode+.051)*layer;
}
// Project an oblique shadow through the same volume as the visible cloud base.
// Used both by visible surfaces and along the view ray in the air below it.
// The cloud shadow is an affine projection onto a common base plane.
vec3 projectShadow(vec3 p,vec3 upward){
 return cloudUV(p+upward*(floorKm-p.y));
}
float cloudLight(vec3 uv,float h){
 float depth=CACHED_LIGHT?textureLod(lightCache,vec3(uv.xz,h),0.).r:lightDepth(uv,h);
 // A softer second lobe approximates light scattered back into the cloud.
 return .78*exp(-depth*5.8)+.22*exp(-depth*1.36);
}
// With the sun above the grazing clamp every shaft sample lies on one plane.
float shaftVisibility(vec3 uv,vec3 span){
 if(CACHED_LIGHT&&sunDir.y>=.085)return textureLod(shaftCache,uv.xz,0.).r;
 return beamVisibility(uv,span);
}
float throughClouds(vec3 p){
 vec3 upward=sunDir/max(.085,sunDir.y);
 return shaftVisibility(projectShadow(p,upward),upward*(thickness*.1));
}
float shafts(vec3 eye,vec3 v,float endKm,float jitter){
 // Integrate lit air below the cloud base. A clear gap produces a column
 // parallel to the light, and an overcast sky extinguishes the direct beam.
 float stepKm=endKm/32.;
 vec3 upward=sunDir/max(.085,sunDir.y);
 vec3 uv=projectShadow(eye+v*(stepKm*jitter),upward);
 vec3 deltaUV=(v-upward*v.y)*(.1*stepKm);
 vec3 span=upward*(thickness*.1);
 float reach=1.,delta=exp(-stepKm*.19),sum=0.;
 // Expose independent 3D texture fetches from adjacent steps together.
 // Preserve all 32 samples, the incremental UVs and accumulation order.
 for(int i=0;i<16;i++){
  vec3 next=uv+deltaUV;
  float a=shaftVisibility(uv,span),b=shaftVisibility(next,span);
  sum+=reach*a;reach*=delta;
  sum+=reach*b;reach*=delta;
  uv=next+deltaUV;
 }
 return sum*(1.-delta);
}
// The atmosphere, as it is: air that thins out over 8 km, dust over 1.2 km and
// ozone around 25 km, on a round earth. Coefficients per kilometre.
const float earth=6360.;
const vec3 airR=vec3(.0058,.0135,.0331),ozone=vec3(.0011,.0032,.00015);
// Length of air towards the sun in units of its scale height (Chapman).
float column(float x,float c){
 float k=sqrt(x*1.5707963),up=k/((k-1.)*abs(c)+1.);
 if(c>=0.)return up;
 float x0=sqrt(max(0.,1.-c*c))*x;
 return 2.*sqrt(x0*1.5707963)*exp(min(x-x0,50.))-up;
}
vec3 sunThrough(float h,float c,float dust){
 float r=earth+h,air=8.*exp(-h*.125)*column(r*.125,c),mie=1.2*exp(-h/1.2)*column(r/1.2,c);
 float s=sqrt(max(0.,1.-c*c))*r/(earth+25.);
 float o3=15./sqrt(max(.0025,1.-s*s))*(h<25.?1.:exp((25.-h)*.125));
 return exp(-min(vec3(80.),air*airR+mie*dust*.0044+o3*ozone));
}
// Exposure follows the light the way eyes do, so dusk is dim but not black.
float adapted(){
 float y=sunY;
 float e=y<-.09?mix(1.95,1.53,clamp((y+.16)/.07,0.,1.)):
         y<-.025?mix(1.53,.99,(y+.09)/.065):y<.04?mix(.99,.41,(y+.025)/.065):
         y<.13?mix(.41,0.,(y-.04)/.09):mix(0.,-.25,clamp((y-.13)/.25,0.,1.));
 return 1.15*exp(e);
}
// Sunlight scattered into the view, as a display colour.
vec3 atmosphereSeen(vec3 v){
 float y=max(v.y,0.),mu=clamp(dot(v,trueSun),-1.,1.),low=clamp((.42-sunY)/.42,0.,1.);
 float dust=1.1+low*mix(1.3,2.4,evening)+3.*overcast;
 vec3 sum=vec3(0.);
 if(sunY>-.21){
  const float r0=earth+.15;float b=r0*y,end=sqrt(b*b+(earth+70.)*(earth+70.)-r0*r0)-b;
  float g=.80,rayleigh=.0596831*(1.+mu*mu);
  float mie=.1193662*(1.-g*g)*(1.+mu*mu)/((2.+g*g)*pow(max(.001,1.+g*g-2.*g*mu),1.5))*.0013;
  vec3 depth=vec3(0.);float last=0.;const int steps=8;
  for(int i=0;i<steps;i++){
   float t1=end*pow(float(i+1)/float(steps),2.2),t=.5*(last+t1),ds=t1-last;last=t1;
   float r=sqrt(r0*r0+t*t+2.*t*b),h=r-earth,air=exp(-h*.125),haze_=exp(-h/1.2)*dust;
   vec3 loss=(air*airR+haze_*.0044+max(0.,1.-abs(h-25.)/15.)*ozone)*ds;
   sum+=exp(-depth-.5*loss)*ds*(air*rayleigh*airR+haze_*mie)*sunThrough(h,(r0*trueSun.y+t*mu)/r,dust);
   depth+=loss;
  }
  sum*=20.;
 }
 // Light scattered many times is blue and outlasts the sun.
 float after=pow(clamp((sunY+.20)/.42,0.,1.),1.7);
 sum+=vec3(.052,.100,.223)*(.55+.9*exp(-y*5.))*after;
 sum+=vec3(.10,.055,.02)*exp(-y*9.)*max(0.,1.-abs(sunY-.05)/.22);
 sum*=adapted();
 return sqrt(1.-exp(-sum*(1.+.1*sum)));
}
// Matches CloudPass::View. origin: km and wind seconds of the older and newer
// dome. info: older layer, newer layer, blend, filled.
layout(constant_id=1) const bool CLOUD_DOME=false;
layout(set=0,binding=9) uniform sampler2DArray cloudDome;
layout(set=0,binding=10,std140) uniform CloudView{vec4 origin[2];vec4 info;vec4 aboveFrom;vec4 aboveLens;uvec4 glyph[396];} cloudView;
// Longitude across, elevation down with more texels near the horizon.
const float domeFloor=.038;
#ifdef CLOUD_MARCH
vec2 skyPixel;
vec4 marched=vec4(0.,0.,0.,1.);
#else
#define skyPixel gl_FragCoord.xy
#endif
vec4 domeTap(vec3 v,vec4 origin,float layer){
 // Re-project a point just above the cloud base to where and when the dome
 // was marched. The wind repeats every 720 seconds.
 float t=(floorKm+.35-eyeKm().y)/max(v.y,domeFloor);
 vec3 p=eyeKm()+v*t;
 float drift=(pc.action.z-origin.w)/720.;
 drift-=floor(drift+.5);
 p.xz-=vec2(10.,-10.)*drift;
 vec3 d=normalize(p-origin.xyz);
 float e=sqrt(clamp((d.y-domeFloor)/(1.-domeFloor),0.,1.));
 return textureLod(cloudDome,vec3(atan(d.x,d.z)/6.2831853+.5,clamp(e,.0007,.9993),layer),0.);
}
// Scattered light and transmittance along v.
vec4 cloudSeen(vec3 v){
 if(cloudView.info.w<.5)return vec4(0.,0.,0.,1.);
 vec4 newer=domeTap(v,cloudView.origin[1],cloudView.info.y);
 if(cloudView.info.z>=1.)return newer;
 return mix(domeTap(v,cloudView.origin[0],cloudView.info.x),newer,cloudView.info.z);
}
// The light on the clouds, for the dome and for the march from above alike.
vec3 cloudSunlight(){return mix(vec3(.37,.68,.97),mix(AIR(airBeam),vec3(1.),.18),dusk);}
float cloudHalo(){return mix(1.,.31,step(pc.sunlight.w,-.001))*keyPower;}
vec3 cloudAmbient(){
 vec3 a=mix(AIR(airDome),AIR(airSide),.30)*mix(.82,1.02,day)+(REAL?vec3(.125,.098,.098):vec3(.030,.052,.115))*night;
 return a*(1.-.44*overcast);
}
// One sample inside a cloud, at height y of the layer.
vec3 cloudLit(vec3 uv,float y,float rho,float forward,vec3 ambient,vec3 sunlight,float halo){
 float direct=cloudLight(uv,y);
 direct*=.88+.20*textureLod(erosion,(uv*4.+sunDir*.04).xzy,0.).r;
 float edge=(1.-rho)*forward*(1.-.6*day);
 vec3 lit=ambient*(.78+.55*y+.2*direct);
 lit+=sunlight*halo*(1.-.24*day)*(.62+.22*forward+.80*edge)*direct*(1.-.54*overcast);
 // Bright edges roll off instead of clipping to a white outline.
 return min(lit,.62)+.38*(1.-exp(-max(lit-.62,0.)/.38));
}
// The dome is seen from the street: eyeKm() stays below the clouds for it. As
// the eye climbs towards them this takes over, marching the layer along each
// ray from the true height: into it, through it and down on its top. It costs
// nothing below 600 m beyond one comparison.
float aloftShare(){return REAL?smoothstep(600.,850.,pc.eye.y):0.;}
float dropDome=0.;
// The clouds below the eye, worked out once in a small picture of the screen:
// rgb their light, a what passes through. They are soft, the ground is not, and
// it always lies behind all of them, so one sample does for many pixels.
// CloudPass::above draws it into the last layer of the dome's image.
const vec2 aboveSize=vec2(592.,268.);
// It was drawn over the last few frames, from where the eye was then: find what
// v meets in the middle of the clouds as it lay from there.
vec4 aboveTap(vec3 v){
 vec3 eye=vec3(pc.eye.x+pc.base.z,pc.eye.y,pc.eye.z+pc.base.w)*.001;
 float vy=abs(v.y)<.0001?.0001:v.y,t=clamp((floorKm+.55*thickness-eye.y)/vy,0.,40.);if(t<=0.)t=4.;
 float drift=(pc.action.z-cloudView.aboveFrom.w)/720.;drift-=floor(drift+.5);
 vec3 d=eye+v*max(t,.4)-cloudView.aboveFrom.xyz;d.xz-=vec2(10.,-10.)*drift;
 float a=cloudView.aboveLens.x,s=sin(a),c=cos(a);vec3 q=vec3(c*d.x-s*d.z,d.y,s*d.x+c*d.z);q.z=max(q.z,.01);
 vec2 at=vec2(q.x/q.z*cloudView.aboveLens.y/pc.lens.y,-q.y/q.z*cloudView.aboveLens.y-.154-cloudView.aboveLens.z)*.5+.5;
 return textureLod(cloudDome,vec3((clamp(at*aboveSize,vec2(.5),aboveSize-.5)+vec2(cloudView.aboveLens.w,0.))/vec2(3072.,768.),3.),0.);
}
vec4 cloudVeil(vec3 v,float endKm,float most,float loose){
 vec3 eye=vec3(pc.eye.x+pc.base.z,pc.eye.y,pc.eye.z+pc.base.w)*.001;
 float vy=abs(v.y)<.0001?.0001:v.y;
 float a=(floorKm-eye.y)/vy,b=(floorKm+thickness-eye.y)/vy;
 float t0=max(min(a,b),0.),t1=min(min(max(a,b),endKm),t0+9.);
 if(t1<=t0)return vec4(0.,0.,0.,1.);
 int count=int(clamp((t1-t0)/.11,4.,most));
 float jitter=fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715)))+pc.base.x);
 float forward=exp(-length(v-sunDir)*3.52),halo=cloudHalo();
 vec3 ambient=cloudAmbient(),sunlight=cloudSunlight(),farAir=haze(exp(-length(v-sunDir)*4.)*keyPower);
 float transmit=1.,last=t0;
 vec3 scatter=vec3(0.);
 for(int i=0;i<count;i++){
  // Finer near the eye.
  float u=float(i+1)/float(count),next=t0+(t1-t0)*u*(.4+.6*u),ds=next-last,t=last+ds*(.5+loose*(jitter-.5));last=next;
  vec3 p=eye+v*t,uv=cloudUV(p);
  float y=(p.y-floorKm)/thickness,rho=density(uv,y);
  if(rho<=0.)continue;
  // Thinner air up here, so the near tops stay clear. Far off they melt into
  // the haze before the repeat of the noise every 10 km shows as a grid.
  vec3 lit=mix(cloudLit(uv,y,rho,forward,ambient,sunlight,halo),farAir,1.-exp(-t*.025-max(t-6.,0.)*.18));
  float absorb=1.-exp(-ds*rho*6.6);
  scatter+=transmit*absorb*lit;
  transmit*=1.-absorb;
  if(transmit<.02){transmit=0.;break;}
 }
 return vec4(scatter,transmit);
}
// c is what lies behind, endKm how far away that is.
vec3 cloudsOver(vec3 c,vec3 v,float endKm,float most){
#ifndef CLOUD_ABOVE
 if(cloudView.info.w>1.5){
  float vy=abs(v.y)<.0001?.0001:v.y,a=(floorKm-pc.eye.y*.001)/vy,b=a+thickness/vy,near_=max(min(a,b),0.);
  if(endKm<=near_||max(a,b)<=near_)return c;
  // A mountain that stands in the clouds still has to be looked at by itself.
  if(endKm>=min(max(a,b),near_+9.)){vec4 w=aboveTap(v);return w.rgb+c*w.a;}
 }
#endif
 vec4 w=cloudVeil(v,endKm,most,.6);return w.rgb+c*w.a;
}
vec3 sky(vec3 v){
 vec3 eye=eyeKm();
 float h=max(v.y,0.),r=length(v-sunDir);
 vec3 farAir=haze(exp(-r*4.)*keyPower);
 // fb blends four values in [0,1]. The feathered ridge can only affect
 // the narrow interval [.011,.114], padded here for float rounding.
 if(h<.0105)return farAir*.82;
 float ridge=.013;
 if(h<.115){
  vec2 bearing=v.xz*6.+vec2(.86,1.14)*sin((pc.eye.xz+pc.base.zw)*.000062831853);
  ridge=.013+(.07*fb(bearing)+.029*fb(bearing*4.))*(REAL?1.-.85*smoothstep(120.,900.,pc.eye.y):1.); // They sink as one rises.
#ifndef CLOUD_MARCH
  if(h<ridge-.002)return farAir*.82;
#endif
 }
 vec3 rim=AIR(airSide)*(1.-.35*night)+vec3(.055,.115,.229)*night;
#ifdef CLOUD_MARCH
 vec3 c=rim;
#else
 vec3 c=atmosphereSeen(v)+mix(vec3(.055,.115,.229),vec3(.006,.011,.056),smoothstep(-.045,.54,h))*night;
#endif
 const bool lit_=REAL;
 if(lit_)c+=vec3(.150,.088,.034)*exp(-max(h,0.)*4.2)*night;
 if(dusk<1.&&h>.06){
  vec2 stars=v.xz*390./(h+.4);
  float star=step(.9977,noise(floor(stars)))*(1.-smoothstep(.06,.48,length(fract(stars)-.5)));
  c+=vec3(.56,.796,1.)*star*night*(lit_?.28:1.)*smoothstep(.06,.21,h);
 }
 vec3 sunlight=mix(vec3(.37,.68,.97),mix(AIR(airBeam),vec3(1.),.18),dusk);
 float moon=step(pc.sunlight.w,-.001);
 float halo=mix(1.,.31,moon)*keyPower;
 // The moon has its own soft ring. The sun's comes from the dust above.
 c+=sunlight*(.44*exp(-r*7.)+1.42*exp(-r*27.))*halo*mix(.10,1.,moon);
 if(r<.029){
  float disc=1.-smoothstep(.0265,.0285,r);
  vec3 body=mix(vec3(1.,.93,.66),vec3(1.,.98,.90),day);
  if(moon>0.)body=vec3(.74,.83,1.)*(.79+.21*fb(v.xy*154.));
  c=mix(c,body,disc*keyPower);
 }
 // Stretch the spatial domain before wind advection. Over 100 km each
 // horizontal axis spans an integer count of the repeating texture.
 vec3 high=cloudUV((eye+v*(6.4/max(.05,h)))*vec3(.4,.3,1.8));
 vec4 cirrus=textureLod(atmosphere,high.xzy,0.);
 float veil=smoothstep(.57,.89,.56*cirrus.a+.44*cirrus.b);
 c=mix(c,rim,.29*veil);
 // Above an overcast the sky is clear again.
 c=mix(c,farAir,overcast*.54*(REAL?1.-smoothstep(2000.,2900.,pc.eye.y):1.));
 float nearKm=(floorKm-eye.y)/max(h,.01),farKm=min(30.,nearKm+thickness/max(h,.01));
 float jitter=fract(52.982*fract(dot(skyPixel,vec2(.06711056,.00583715)))+pc.base.x);
 float forward=exp(-r*3.52);
 vec3 ambient=cloudAmbient();
#ifndef SKY_REFERENCE
 if(CLOUD_DOME){
  if(h>domeFloor){
   vec4 seen=cloudSeen(v);
   c=mix(c,seen.rgb+c*seen.a,smoothstep(.038,.105,h)*(1.-dropDome));
  }
 }else if(h>.038&&nearKm<farKm){
  const int samples=56;
  float ds=(farKm-nearKm)/float(samples);
  float t=nearKm+ds*(.5+.45*(jitter-.5));
  vec3 first=cloudUV(eye+v*t);
  vec3 direction=v*(ds*.1);
  float transmit=1.;
  vec3 scatter=vec3(0.);
  for(int i=0;i<samples;i++,t+=ds){
   vec3 uv=first+float(i)*direction;
   float y=(eye.y+v.y*t-floorKm)/thickness;
   float rho=density(uv,y);
   if(rho<=0.)continue;
   vec3 lit=mix(cloudLit(uv,y,rho,forward,ambient,sunlight,halo),farAir,1.-exp(-t*.043));
   float absorb=1.-exp(-ds*rho*6.6);
   scatter+=transmit*absorb*lit;
   transmit*=1.-absorb;
   if(transmit<.001)break;
  }
#ifdef CLOUD_MARCH
  marched=vec4(scatter,transmit);
#endif
  c=mix(c,scatter+c*transmit,smoothstep(.038,.105,h)*(1.-dropDome));
 }
#endif
#if !defined(CLOUD_PROBE) && !defined(CLOUD_MARCH)
 if(halo>.01&&r<1.65&&dropDome<1.){
  float air=shafts(eye,v,min(nearKm,10.),jitter);
  float strength=(.10+.42*forward)*halo*(1.-.74*overcast)*(1.-smoothstep(1.1,1.65,r))*(1.-dropDome);
  c*=1.-.27*strength*(1.-air);
  c+=sunlight*air*strength*max(vec3(0.),1.-c);
 }
#endif
 c=mix(c,farAir,(1.-smoothstep(-.015,.073,h))*.86);
 return mix(c,farAir*.82,1.-smoothstep(ridge-.002,ridge+.002,h));
}
// The sky as it is looked at. Reflections keep to sky().
vec3 skySeen(vec3 v){
 float up=aloftShare();
 dropDome=up;vec3 c=sky(v);dropDome=0.;
 // Far below the horizon the ground nearly always covers it: fewer steps.
 return up>0.?mix(c,cloudsOver(c,v,1e4,v.y<-.08?6.:20.),up):c;
}
