// Volumes use kilometres. Wrap the 10 km noise domain exactly at region edges.
// R: cumulus structure, G: cellular erosion, B: coverage, A: fine turbulence.
layout(set=0,binding=2) uniform sampler3D atmosphere;
layout(set=0,binding=3) uniform sampler2DArray beamLayers;
// The three volumes store XZY. Apply wind, offsets and noise in world
// coordinates before swizzling. The 2D beam slices already have XZ rows.
layout(set=0,binding=4) uniform sampler3D erosion;
layout(set=0,binding=5) uniform sampler3D lightField;
const float floorKm=1.04, thickness=1.79;
vec3 eyeKm(){
 return (pc.eye.xyz+vec3(pc.base.z,0,pc.base.w))*.001;
}
vec3 cloudUV(vec3 p){
 float wind=pc.action.z/720.;
 return p*.1+vec3(.75-wind,0.,.5625+wind);
}
float profile(float y){
 return smoothstep(0.,.136,y)*(1.-smoothstep(.43,1.,y));
}
float envelope(vec4 s,float layer){
 return .76*s.r+.24*s.b+.29*overcast-.595-.37*(1.-layer);
}
float field(vec3 uv,float h){
 if(h<=0.||h>=1.)return 0.;
 vec2 rb=textureLod(lightField,uv.xzy,0.).rg;
 return clamp(4.*(envelope(vec4(rb.x,0.,rb.y,0.),profile(h))-.052),0.,1.);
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
 float erode=partial+.072*(.55-fine);
 return smoothstep(0.,.255,shape-erode+.051)*layer;
}
// Project an oblique shadow through the same volume as the visible cloud base.
// Used both by visible surfaces and along the view ray in the air below it.
// The cloud shadow is an affine projection onto a common base plane.
vec3 projectShadow(vec3 p,vec3 upward){
 return cloudUV(p+upward*(floorKm-p.y));
}
float beamVisibility(vec3 uv,vec3 span){
 // Four full-resolution slices. The fallback also covers low-angle sunlight
 // where the clamped projection no longer has a constant Y.
 if(sunDir.y>=.085 && textureSize(beamLayers,0).x==128){
  vec4 s=vec4(textureLod(beamLayers,vec3(uv.xz+.16*span.xz,0.),0.).r,
              textureLod(beamLayers,vec3(uv.xz+.31*span.xz,1.),0.).r,
              textureLod(beamLayers,vec3(uv.xz+.49*span.xz,2.),0.).r,
              textureLod(beamLayers,vec3(uv.xz+.69*span.xz,3.),0.).r);
  vec4 layer=vec4(profile(.16),profile(.31),profile(.49),profile(.69));
  vec4 depths=clamp(4.*(s+.29*overcast-.595-.37*(1.-layer)-.052),0.,1.);
  return exp(-dot(depths,vec4(3.26)));
 }
 float optical=field(uv+.16*span,.16)+field(uv+.31*span,.31)+
               field(uv+.49*span,.49)+field(uv+.69*span,.69);
 return exp(-optical*3.26);
}
float throughClouds(vec3 p){
 vec3 upward=sunDir/max(.085,sunDir.y);
 return beamVisibility(projectShadow(p,upward),upward*(thickness*.1));
}
float cloudLight(vec3 uv,float h){
 vec3 d=sunDir*.1;
 float y=sunDir.y/thickness;
 float depth=.14*field(uv+d*.086,h+y*.086)+.31*field(uv+d*.286,h+y*.286)
           +.46*field(uv+d*.66,h+y*.66)+.73*field(uv+d*1.26,h+y*1.26);
 // A softer second lobe approximates light scattered back into the cloud.
 return .78*exp(-depth*5.8)+.22*exp(-depth*1.36);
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
  float a=beamVisibility(uv,span),b=beamVisibility(next,span);
  sum+=reach*a;reach*=delta;
  sum+=reach*b;reach*=delta;
  uv=next+deltaUV;
 }
 return sum*(1.-delta);
}
// Optical depths approximate an exponential 8 km molecular atmosphere
// and a shorter aerosol layer. RGB Rayleigh coefficients are per km.
vec3 airScatter(float h,float mu,vec3 source){
 vec3 molecular=vec3(.0058,.0135,.0331);
 float hazeDepth=.004+.009*overcast;
 float mass=1./sqrt(h*h+.0019);
 vec3 rayleigh=molecular*8.;
 float mie=hazeDepth*1.25;
 vec3 loss=rayleigh+mie;
 vec3 visibility=exp(-loss*mass);
 float g=.76;
 float phase=(1.-g*g)/pow(max(.012,1.+g*g-2.*g*mu),1.5);
 float angular=.75*(1.+mu*mu);
 vec3 column=(rayleigh*angular+mie*phase)/loss;
 vec3 sun=exp(-loss/max(.045,sunDir.y));
 return (1.-visibility)*column*(sun*source+.12);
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
  ridge=.013+.07*fb(bearing)+.029*fb(bearing*4.);
  if(h<ridge-.002)return farAir*.82;
 }
 vec3 top=mix(vec3(.006,.011,.056),mix(vec3(.088,.206,.393),vec3(.138,.069,.247),evening),dusk);
 top=mix(top,vec3(.035,.246,.548),day);
 vec3 rim=mix(vec3(.055,.115,.229),mix(vec3(1.,.69,.334),vec3(1.,.307,.155),evening),dusk);
 rim=mix(rim,vec3(.72,.887,1.),day);
 vec3 c=mix(rim,top,smoothstep(-.045,.54,h));
 if(dusk<1.&&h>.06){
  vec2 stars=v.xz*390./(h+.4);
  float star=step(.9977,noise(floor(stars)))*(1.-smoothstep(.06,.48,length(fract(stars)-.5)));
  c+=vec3(.56,.796,1.)*star*(1.-dusk)*smoothstep(.06,.21,h);
 }
 vec3 sunlight=mix(vec3(.37,.68,.97),vec3(1.,.555,.21),dusk);
 sunlight=mix(sunlight,vec3(1.,.93,.79),day);
 float moon=step(pc.sunlight.w,-.001);
 float halo=mix(1.,.31,moon)*keyPower;
 c+=sunlight*(.44*exp(-r*7.)+1.42*exp(-r*27.))*halo;
 vec3 inscatter=airScatter(h,clamp(dot(v,sunDir),-1.,1.),sunlight);
 c+=halo*(.087+.084*day)*inscatter/(1.+.65*inscatter);
 if(r<.029){
  float disc=1.-smoothstep(.026,.029,r);
  vec3 body=vec3(1.,.975,.827);
  if(moon>0.)body=vec3(.74,.83,1.)*(.79+.21*fb(v.xy*154.));
  c=mix(c,body,disc*keyPower);
 }
 // Stretch the spatial domain before wind advection. Over 100 km each
 // horizontal axis spans an integer count of the repeating texture.
 vec3 high=cloudUV((eye+v*(6.4/max(.05,h)))*vec3(.4,.3,1.8));
 vec4 cirrus=textureLod(atmosphere,high.xzy,0.);
 float veil=smoothstep(.57,.89,.56*cirrus.a+.44*cirrus.b);
 c=mix(c,rim,.29*veil);
 c=mix(c,farAir,overcast*.54);
 float nearKm=(floorKm-eye.y)/max(h,.01),farKm=min(30.,nearKm+thickness/max(h,.01));
 float jitter=fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715)))+pc.base.x);
 float forward=exp(-r*3.52);
 vec3 ambient=mix(vec3(.039,.066,.143),mix(vec3(.316,.266,.349),vec3(.301,.213,.309),evening),dusk);
 ambient=mix(ambient,vec3(.392,.514,.656),day);
 ambient*=1.-.44*overcast;
#ifndef SKY_REFERENCE
 if(h>.038&&nearKm<farKm){
  const int samples=56;
  float ds=(farKm-nearKm)/float(samples);
  float t=nearKm+ds*jitter;
  vec3 first=cloudUV(eye+v*t);
  vec3 direction=v*(ds*.1);
  float transmit=1.;
  vec3 scatter=vec3(0.);
  for(int i=0;i<samples;i++,t+=ds){
   vec3 uv=first+float(i)*direction;
   float y=(eye.y+v.y*t-floorKm)/thickness;
   float rho=density(uv,y);
   if(rho<=0.)continue;
   float direct=cloudLight(uv,y);
   direct*=.82+.34*textureLod(erosion,(uv*4.+sunDir*.04).xzy,0.).r;
   float edge=(1.-rho)*forward;
   vec3 lit=ambient*(.69+.7*y+.2*direct);
   lit+=sunlight*halo*(.56+.26*forward+1.28*edge)*direct*(1.-.54*overcast);
   lit=mix(lit,farAir,1.-exp(-t*.043));
   float absorb=1.-exp(-ds*rho*6.6);
   scatter+=transmit*absorb*lit;
   transmit*=1.-absorb;
   if(transmit<.001)break;
  }
  c=mix(c,scatter+c*transmit,smoothstep(.038,.105,h));
 }
#endif
#ifndef CLOUD_PROBE
 if(halo>.01&&r<1.65){
  float air=shafts(eye,v,min(nearKm,10.),jitter);
  float strength=(.17+1.52*forward)*halo*(1.-.74*overcast)*(1.-smoothstep(1.1,1.65,r));
  c*=1.-.27*strength*(1.-air);
  c+=sunlight*air*strength*(1.-.65*c);
 }
#endif
 c=mix(c,farAir,(1.-smoothstep(-.015,.073,h))*.86);
 return mix(c,farAir*.82,1.-smoothstep(ridge-.002,ridge+.002,h));
}
