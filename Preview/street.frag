#version 460
#extension GL_GOOGLE_include_directive : require
layout(early_fragment_tests) in;
#ifdef RAYS
#extension GL_EXT_ray_query : require
layout(set=0,binding=0) uniform accelerationStructureEXT city;
struct Vertex {vec3 p; uint color; vec3 n; uint kind;};
layout(std430,set=0,binding=1) readonly buffer StaticWorld {Vertex verts[];};
layout(set=0,binding=6) uniform sampler2D visibleSky;
#endif
layout(push_constant) uniform View {vec4 eye; vec4 lens; vec4 action;vec4 params;vec4 base;vec4 climate;vec4 sunlight;vec4 cycle;} pc;
layout(location=0) in vec3 pos;
layout(location=1) in vec3 n;
layout(location=2) flat in vec3 col;
layout(location=3) flat in uint mat;
layout(location=0) out vec4 frag;
vec3 sunDir;
float dusk,day,light,rain,overcast,evening,keyPower;
const vec3 salmon=vec3(1.,.239,.128),blue=vec3(.13,.86,1.);
float noise(vec2 p){
 vec3 p3=fract(vec3(p.xyx)*vec3(.1031,.1030,.0973));
 p3+=dot(p3,p3.yzx+33.33);
 return fract((p3.x+p3.y)*p3.z);
}
float fb(vec2 p){
 vec2 u=fract(p);u=u*u*(3.-2.*u);p=floor(p);
 return mix(mix(noise(p),noise(p+vec2(1,0)),u.x),mix(noise(p+vec2(0,1)),noise(p+1.),u.x),u.y);
}
vec3 haze(float toward){
 vec3 twilight=mix(vec3(.648,.451,.438),vec3(.392,.276,.464),evening);
 vec3 air=mix(vec3(.034,.075,.157),twilight,dusk);
 air=mix(air,vec3(.64,.795,.92),day);
 air+=mix(vec3(.19,.24,.36),vec3(.59,.168,.022),dusk)*toward;
 return mix(air,vec3(.115,.188,.292)+vec3(.45,.455,.452)*light,overcast*.58);
}
#include "Clouds.glsl"
// LED artwork is tied to each display surface, so the camera can orbit it.
// The simulation clock freezes with the shutter and the photo composition.
vec3 displayArt(vec2 uv,uint screen){
 vec2 p=uv*vec2(1.84,1.);
 float t=pc.lens.z*.43;
 vec3 violet=vec3(.09,.018,.24),peach=vec3(1.26,.48,.13);
 vec3 c=mix(violet,vec3(.41,.045,.22),.5-p.y);
 if(screen==28u){
  // A setting sun, layered jagged foothills and reflection lines.
  p.x+=.24;
  float r=length(p-vec2(0,.05));
  float band=smoothstep(.18,.25,fract((p.y+.003)*21.));
  float sun=(1.-smoothstep(.306,.31,r))*max(band,smoothstep(-.08,.15,p.y));
  c+=mix(vec3(1.21,.018,.15),vec3(1.11,.92,.34),smoothstep(-.23,.37,p.y))*sun;
  c+=vec3(.43,.03,.09)*exp(-r*3.);
  float hill=.17*abs(p.x)+.12*fb(vec2(p.x*6.,6.))+abs(fract(p.x*4.)-.5)*.06-.245;
  c=mix(vec3(.084,.021,.203),c,smoothstep(hill,hill+.008,p.y));
  if(p.y<-.145){
   float line=fract((.12+.025*sin(t))/(abs(p.y+.113)+.03)+p.y*12.-t);
   c+=vec3(.96,.036,.42)*step(.78,line)*exp(-4.*abs(p.x));
  }
 }else if(screen==29u){
  // Orbital ribbons and a comet on an ink-blue field.
  p.x-=.12;
  float r=length(p);
  vec2 q=mat2(.94,.342,-.342,.94)*p;
  float ring=length(q*vec2(.87,3.7));
  c=vec3(.015,.04,.157)+.19*blue*exp(-r*2.);
  c+=mix(vec3(.124,.08,.67),blue,smoothstep(-.3,.31,p.y))*(1.-smoothstep(.29,.3,r));
  c+=vec3(.39,.46,1.)*exp(-abs(.309-r)*74.);
  c+=vec3(.88,.36,.58)*(1.-smoothstep(.0,.021,abs(ring-.62)))*step(.28,max(r,.28-q.y));
  c+=vec3(.73,.94,1.)*exp(-length(q-vec2(.713*cos(t),.168*sin(t)))*36.);
  c+=vec3(.12,.17,.47)*(1.-smoothstep(.0015,.015,abs(ring-.46)));
 }else{
  // Three swept blades form a moving chevron.
  float x=p.x+abs(p.y)*.74-.055*sin(t);
  float n=floor((x+.19)*4.);
  float stripe=abs(fract((x+.19)*4.)-.5);
  float mask=(1.-smoothstep(.284,.307,stripe))*step(abs(n-1.),1.)*(1.-smoothstep(.359,.368,abs(p.y)));
  c=mix(vec3(.033,.022,.12),vec3(.22,.028,.29),.5-p.y);
  c+=mix(vec3(.94,.03,.43),peach,clamp(n*.57,0.,1.))*mask;
  c+=.23*peach*exp(-abs(x-.61)*18.);
 }
 return c*(1.-.091*(.5+.5*cos(uv.y*340.)));
}

vec3 worldAt(vec3 p){
 p.xz=mod(p.xz+pc.base.zw+50000.,100000.)-50000.;
 return p;
}
vec3 pane(vec3 p,vec3 normal,vec3 c){
 vec2 uv=vec2(abs(normal.x)>.5?p.z:p.x,p.y)*vec2(.71,.325);
 vec2 tile=floor(uv),q=abs(fract(uv)-.5);
 float id=noise(tile+floor(p.xz*.015)*79.);
 float glass=1.-smoothstep(.385,.455,max(q.x,q.y));
 float activeHours=smoothstep(4.,8.,pc.cycle.x)*(1.-smoothstep(21.,24.,pc.cycle.x));
 float bright=smoothstep(.83-.15*activeHours,.89-.15*activeHours,id);
 vec3 sunny=mix(vec3(.999,.481,.151),vec3(.18,.735,1.),step(.59,noise(vec2(tile.y,floor(p.z/24.)))));
 float blinds=step(.53,fract(uv.y*10.))*.084;
 float furniture=.39*smoothstep(.05,.38,q.y)*step(.52,noise(floor(uv*vec2(3.,2.))));
 float stripe=smoothstep(.37,.42,q.y)*.22;
 vec3 lit=vec3(.072,.106,.184)+vec3(.29,.145,.13)*smoothstep(5.,64.,p.y)+.085*noise(tile*.17);
 vec3 trim=mix(c*.45,c*.92,smoothstep(.446,.48,q.y));
 lit+=vec3(.176,.116,.071)*exp(-abs(p.y-10.)*.08);
 float section=step(.83,noise(floor(tile*vec2(.032,.16))));
 glass*=1.-.4*section;
 float inner=step(.034,q.x)*step(.048,q.y);
 vec3 window=lit*.48+bright*sunny*(.58+.32*id)*(1.-stripe-blinds-furniture)*(.46+.54*inner);
 window+=vec3(.195,.086,.078)*exp(-abs(.26-fract(uv.y))*27.)*bright;
 window=mix(window,vec3(.135,.278,.389)+(.22+.085*id)*smoothstep(6.,43.,p.y)+.18*c,day*.76);
 return mix(trim*(1.+day*.39),window,glass);
}
#ifdef RAYS
bool bounce(vec3 start,vec3 dir,out vec3 result){
 rayQueryEXT rq;
 rayQueryInitializeEXT(rq,city,gl_RayFlagsOpaqueEXT,255u,start,.045,dir,280.);
 while(rayQueryProceedEXT(rq)){}
 if(rayQueryGetIntersectionTypeEXT(rq,true)==gl_RayQueryCommittedIntersectionNoneEXT)return false;
 uint index=rayQueryGetIntersectionInstanceCustomIndexEXT(rq,true)+rayQueryGetIntersectionPrimitiveIndexEXT(rq,true)*3u;
 Vertex v=verts[index];float t=rayQueryGetIntersectionTEXT(rq,true);
 vec3 c=vec3(v.color>>16,(v.color>>8)&255u,v.color&255u)/255.;
 if(v.kind==1u)c=pane(worldAt(start+t*dir),v.n,c);
 else if(v.kind==3u||(v.kind>=28u&&v.kind<=30u))c*=1.66;
 else if(v.kind==7u||v.kind==5u||v.kind==4u){
  float coat=.5+.34*max(v.n.y,0.)+.35*max(dot(v.n,sunDir),0.)*light;
  c=c*coat+vec3(.082,.133,.197)*pow(1.-min(abs(dot(dir,v.n)),1.),3.);
 }else c*=.58;
 result=mix(c,haze(.2),1.-exp(-.004*t));
 return true;
}
float shadow(vec3 origin){
 rayQueryEXT rq;
 rayQueryInitializeEXT(rq,city,gl_RayFlagsTerminateOnFirstHitEXT|gl_RayFlagsOpaqueEXT,255u,origin,.05,sunDir,186.);
 while(rayQueryProceedEXT(rq)){}
 return rayQueryGetIntersectionTypeEXT(rq,true)==gl_RayQueryCommittedIntersectionNoneEXT?1.:0.;
}
// The sky is a function of direction alone. A ray that leaves the traced scene
// often points at sky already integrated for this frame at native resolution.
// Accept it only when all four texels are sky and none is clipped. Otherwise
// the caller evaluates the full integral.
bool skyOnScreen(vec3 ray,out vec3 color){
 color=vec3(0.);
 if(pc.base.y<.5)return false;
 float s=sin(pc.eye.w),c=cos(pc.eye.w);
 float forward=dot(ray.xz,vec2(s,c));
 if(forward<.05)return false;
 vec2 q=vec2(dot(ray.xz,vec2(c,-s))/pc.lens.y,-ray.y)*(pc.lens.x/forward);
 q.y-=.154+pc.lens.w;
 vec2 at=.5+.5*q,edge=1./vec2(textureSize(visibleSky,0));
 if(any(lessThan(at,edge))||any(greaterThan(at,1.-edge)))return false;
 vec4 tap=textureLod(visibleSky,at,0.);
 color=tap.rgb;
 return tap.a>.9642&&max(tap.r,max(tap.g,tap.b))<.998;
}
#endif
// A glazed turntable under banks of diffused strip lights. The mirrored
// duplicate is drawn with reflected normals in the same pass as the car.
vec3 panelLight(vec3 r){
 float up=smoothstep(-.35,.75,r.y);
 vec3 base=mix(vec3(.027,.038,.058),vec3(.22,.29,.39),up);
 vec3 w=abs(r);
 float strip=1.-smoothstep(.03,.063,abs(w.y-.37));
 float window=1.-smoothstep(.185,.255,abs(w.z-.52));
 float top=1.-smoothstep(.078,.108,abs(w.x-.42));
 base+=vec3(.83,.94,1.)*(strip*.94+window*.51)*smoothstep(-.03,.23,r.y);
 base+=vec3(.9,.92,1.)*top*smoothstep(.46,.69,r.y)*1.46;
 base+=vec3(.23,.60,.77)*pow(max(0.,dot(r,normalize(vec3(.44,.13,.81)))),25.);
 base+=vec3(1.,.73,.48)*pow(max(0.,dot(r,normalize(vec3(-.92,.25,-.17)))),25.);
 return base;
}
vec3 galleryFloor(vec3 p){
 float r=length(p.xz);
 vec3 c=mix(vec3(.227,.273,.314),vec3(.051,.069,.11),smoothstep(2.5,10.,r));
 c+=vec3(.13,.18,.21)*exp(-abs(r-3.61)*2.);
 c+=vec3(.423,.685,.727)*(1.-smoothstep(.01,.027+.001*r,abs(r-3.67)));
 c*=1.-.63*exp(-abs(r-3.57)*72.);
 c*=1.-.18*exp(-abs(r-4.51)*37.);
 vec2 foot=max(abs(p.xz)-vec2(.74,1.88),0.);
 c*=1.-.83*exp(-dot(foot,foot)*3.8);
 c+=.010*noise(floor(p.xz*226.));
 return c;
}
// Preserve body creases on white paint before the 8-bit target and bloom.
vec3 paintHighlight(vec3 rgb){
 float peak=max(rgb.r,max(rgb.g,rgb.b));
 float excess=max(peak-.58,0.);
 return peak<=.58?rgb:rgb*((.58+excess/(1.+3.12*excess))/peak);
}
vec3 studio(vec3 v,vec3 h,vec3 tint,vec3 at,uint kind){
 vec3 N=faceforward(normalize(h),v,normalize(h));
 vec3 r=reflect(v,N);
 float f=pow(1.-max(0.,dot(-v,N)),3.);
 vec3 key=normalize(vec3(-.52,1.,-.54));
 float diffuse=.54+.41*max(.0,N.y)+.19*max(.0,dot(key,N));
 vec3 env=panelLight(r);
 vec3 coat=tint*diffuse;
 if(kind==7u){
  coat=tint*(.47+.56*max(.0,N.y)+.24*max(.0,dot(key,N)));
  coat+=env*(.09+.40*f)+.13*tint*env;
  coat+=vec3(.21,.4,.54)*smoothstep(.68,1.,f);
  coat+=vec3(.69,.76,.93)*pow(max(0.,dot(key,r)),70.);
 }else if(kind==5u){
  coat=tint*.5+env*(.28+.49*f);
 }else if(kind==3u){
  return tint*1.32;
 }else if(kind==8u){
  vec2 q=abs(fract(vec2(at.x+at.z,at.y)*36.)-.5);
  coat*=.48+.7*step(.34,max(q.x,q.y));
 }else if(kind==4u){
  coat+=env*(.035+.14*f)*smoothstep(.04,.52,tint.g);
 }
 coat*=.69+.31*smoothstep(.025,.34,at.y);
 return kind==7u?paintHighlight(coat):coat/(1.+.24*max(vec3(0.),coat-.76));
}
void main(){
 light=pc.climate.x;rain=pc.climate.y;
 dusk=smoothstep(0.,.36,light);day=smoothstep(.39,.91,light);
 sunDir=pc.sunlight.xyz;
 keyPower=abs(pc.sunlight.w);
 overcast=pc.cycle.y;
 evening=smoothstep(10.,16.,pc.cycle.x);
#ifdef EFFECT_PROBE
 {
 // Separate 64x64 diagnostic target. Never sample or modify the displayed image.
 vec2 uv=gl_FragCoord.xy/64.;
 vec3 heading=vec3(sin(pc.eye.w),0.,cos(pc.eye.w));
 vec3 side=vec3(heading.z,0.,-heading.x);
 vec3 dir=normalize(heading+side*(uv.x-.5)*1.4+vec3(0.,.08+.52*uv.y,0.));
 int effect=int(pc.params.w);
 if(effect==0)frag=vec4(sky(dir),1.);
 else if(effect==1)frag=vec4(vec3(shafts(eyeKm(),dir,min(10.,(floorKm-eyeKm().y)/dir.y),.5)),1.);
#ifdef RAYS
 else{
  vec3 origin=vec3(pc.eye.x,.03,pc.eye.z)+heading*(5.+uv.y*64.)+side*((uv.x-.5)*20.);
  vec3 hit;
  if(effect==2){
   bool found=bounce(origin,dir,hit);
   frag=vec4(found?hit:vec3(0.),1.);
  }else frag=vec4(vec3(shadow(origin)),1.);
 }
#endif
 return;
 }
#endif
#ifdef CLOUD_MARCH
 {
  skyPixel=gl_FragCoord.xy;
  vec2 at=skyPixel/vec2(3072.,768.); // CloudPass::width, height
  float azimuth=(at.x-.5)*6.2831853,y=domeFloor+at.y*at.y*(1.-domeFloor);
  float flat_=sqrt(max(0.,1.-y*y));
  sky(vec3(sin(azimuth)*flat_,y,cos(azimuth)*flat_));
  frag=marched;return;
 }
#endif
 vec3 v=pos-pc.eye.xyz;float d=length(v);v=normalize(v);
#ifndef RAYS
 // Garage and the full-screen sky draw always use the non-ray pipeline.
#ifdef SKY_ONLY
 {
#else
 if(mat==99u){
#endif
  vec2 q=pos.xy;
  vec3 dir=normalize(vec3(q.x*pc.lens.y/pc.lens.x,-(q.y+.154+pc.lens.w)/pc.lens.x,1.));
  float a=pc.eye.w;dir.xz=mat2(cos(a),-sin(a),sin(a),cos(a))*dir.xz;
#ifndef SKY_ONLY
  if(pc.cycle.y<0.){
   float t=-pc.eye.y/min(-.00001,dir.y);
   vec3 floorP=pc.eye.xyz+dir*t;
   vec3 wall=mix(vec3(.137,.211,.273),vec3(.024,.04,.071),smoothstep(-.04,.32,dir.y));
   wall+=vec3(.061,.097,.127)*exp(-abs(dir.y)*12.);
   wall+=vec3(.07,.24,.26)*exp(-abs(dir.y+.012)*240.);
   frag=vec4(mix(galleryFloor(floorP),wall,smoothstep(10.,27.,t)),1.);return;
  }
#endif
  frag=vec4(sky(dir),246./255.);return;
 }
 if(pc.cycle.y<0.){
  if(mat>=100u){
   vec3 p=pc.eye.xyz+v*(-pc.eye.y/min(v.y,-.0001));
   vec3 c=studio(v,n,col,vec3(pos.x,abs(pos.y),pos.z),mat-100u);
   frag=vec4(mix(galleryFloor(p),c,.25*exp(pos.y*1.78)),1.);
  }else frag=vec4(studio(v,n,col,pos,mat),1.);
  return;
 }
#endif
 vec3 world=worldAt(pos);
 vec2 dir=vec2(sin(pc.climate.z),cos(pc.climate.z));
 vec2 rel=pos.xz-pc.action.xy;
 vec2 car=vec2(dot(rel,vec2(dir.y,-dir.x)),dot(rel,dir));
 float fog=1.-exp(-(.00296+.0028*rain)*d);
 float sun=pow(max(dot(v,sunDir),0.),24.)*(1.-overcast*.8)*keyPower;
#if defined(ROAD_ONLY)
 const bool road=true;
#elif defined(SOLID_ONLY)
 const bool road=false;
#else
 bool road=mat==2u||mat==10u||mat==11u;
#endif
 // Beyond the end of the fog ramp the entire material term has zero
 // weight. Keep the original reflection mask and every in-range ray.
 float aux=.36+.56*min(1.,pc.eye.y*pc.lens.x*gl_FragCoord.w);
 if(d>=862.&&d>=pc.params.y){
  vec3 air=haze(sun*.81)+vec3(.26,.104,.051)*sun*(1.-exp(-d*.025))*dusk;
  frag=vec4(air,road?1.:aux);
  return;
 }
 vec3 N=road?vec3(0,1,0):normalize(n);
 vec3 c=col,ray=reflect(v,N);
 float highlight=max(dot(sunDir,N),0.)*keyPower*(.34+.66*dusk)*(1.-.64*overcast);
 float cloudSun=1.;
 float roadVisibility=1.;
 const bool sunlit=dusk>.01&&keyPower>.01&&mat!=3u&&mat<20u;
 // Ground already under cloud gets no direct light, so a building shadow there
 // changes nothing. Look the cloud up first and trace only what can show.
 if(CACHED_LIGHT&&sunlit){
  cloudSun=throughClouds(world*.001);
 }
#ifdef RAYS
 // Finish the shadow query before the reflection query. Keep road visibility
 // separate: it affects only the road key, not the common dusk multiplier.
 if(pc.params.x>.5&&d<pc.params.y&&cloudSun>.003&&(road||(highlight>.0&&mat<20u&&mat!=3u))){
  float direct=shadow(pos+N*(road?.03:.034));
  if(road)roadVisibility=direct;
  else{highlight*=direct;cloudSun*=direct;}
 }
#endif
 if(CACHED_LIGHT){
  if(sunlit)highlight*=cloudSun;
 }else if(cloudSun>0.&&sunlit){
  cloudSun=throughClouds(world*.001);
  highlight*=cloudSun;
 }
 float lamps=1.-.82*day*(1.-.53*overcast);
 // The offscreen attachment is opaque. Pack a projected height term in
 // alpha for the reflection pass. 1 is reserved for sky and exclusions.
 // Resolve each reflection once. Share one inlined ray traversal and one sky
 // integrator across road, bodywork and water. Keep every material's origin bias.
#if defined(ROAD_ONLY) || defined(SOLID_ONLY)
 const bool paint=false,water=false;
#else
 bool paint=mat==4u||mat==5u||mat==7u;
 bool water=mat==12u;
#endif
 float wet=0.,grain=0.,chop=0.;
 if(road){
  wet=fb(world.xz*vec2(1.5,.245));
  grain=noise(floor(world.xz*86.));
  ray.x+=.014*(wet-.47)+.011*(grain-.5);
  ray.y+=.018*(fb(world.xz*vec2(1.6,5.))-.5);
  ray=normalize(ray);
 }else if(paint){
  N=faceforward(N,v,N);
 }else if(water){
  vec2 uv=world.xz*vec2(.53,1.63);
  chop=fb(uv+pc.lens.z*.59)+.58*fb(uv*2.87-pc.lens.z*.89)-.79;
  ray=normalize(ray+vec3(chop*.1,chop*.21,chop*.077));
 }
 vec3 reflected=vec3(0.);
 bool traced=false;
#ifdef REFLECTION_CONTROL
 // Diagnostic replay only. Keep the direct shadow query and the normal
 // material work, including road microstructure and the reflected mask.
 traced=(road||paint||water)&&pc.params.x>.5&&d<pc.params.y;
#else
 bool needSky=water||(paint&&d<18.);
#ifdef RAYS
 if((road||paint||water)&&pc.params.x>.5&&d<pc.params.y){
  traced=true;
  needSky=!bounce(pos+N*(road?.029:paint?.041:.08),ray,reflected);
 }
#endif
#ifdef RAYS
 if(needSky&&skyOnScreen(ray,reflected))needSky=false;
#endif
 if(needSky)reflected=sky(ray);
#endif
 if(road){
  float x=n.x,z=n.y;
  float mask=(mat==11u?0.:1.)*(1.-smoothstep(105.,235.,d));
  float blur=.024+.00055*d;
  float dash=(1.-smoothstep(.064,.074+blur,abs(abs(x)-4.5)))*(1.-step(4.,mod(z+1.,9.)));
  float border=1.-smoothstep(.085,.12+blur,abs(abs(x)-9.45));
  float center=1.-smoothstep(.035,.05+blur,abs(abs(x)-.147));
  float track=1.-smoothstep(.04,.42,abs(abs(mod(x,4.5)-2.25)-.82));
  c=vec3(.067,.082,.123)+vec3(.044,.037,.045)*wet+(.047*grain)+.115*day-.029*track;
  vec3 spec=traced?reflected:haze(.05)*(.49+.16*wet);
  float key=cloudSun*roadVisibility;
  bool urban=mat==11u?col.r>.138:n.z<0.;
  float gloss=clamp(.17+.46*rain+.36*(1.-day)*wet+.23*pow(1.-abs(v.y),3.),.07,.84);
  c=mix(c,spec,gloss*(.61+.39*wet));
  c+=mix(vec3(.23,.31,.58),vec3(1.,.51,.24),dusk)*exp(-length(ray-sunDir)*17.)*(.64+.48*wet)*key*keyPower*(1.-overcast*.95);
  c*=.76+.24*key;
  if(urban){
   float aspect=mat==10u?pc.cycle.w:pc.cycle.z;
   vec3 tint=aspect<.5?vec3(1.,.044,.043):aspect>1.5?vec3(.105,.92,.62):vec3(.95,.54,.071);
   float approach=abs(mod((mat==10u?world.x:world.z)+125.,250.)-125.);
   c+=tint*exp(-abs(approach-18.)*.16-abs(abs(x)-5.3)*.68)*(.27+wet*.32)*lamps*mask;
   float roadShade=.8+.2*smoothstep(.1,.75,fb(world.xz*.021));
   c*=roadShade;
  }
  c+=(vec3(.56,.58,.64)*(dash+border)+vec3(.87,.56,.214)*center)*mask;
  float line=abs(x)-8.15+wet*.85;
  if(urban||world.x>31250.){
   c+=mix(blue,vec3(1.,.061,.251),step(.0,x))*exp(-abs(line)*.74)*(.2+.3*wet)*mask*lamps;
   c+=vec3(1.,.66,.41)*exp(-abs(mod(z,31.25)-15.625)*.24-abs(abs(x)-7.)*.91)*.65*mask*lamps;
  }
  c+=vec3(.99,.021,.048)*exp(-abs(car.y+2.6)*.67-abs(abs(car.x)-.8)*3.);
  c*=1.-.79*exp(-dot(car*vec2(.71,.35),car*vec2(.71,.35)));
  float reflectivity=gloss*(.44+.56*wet)*(1.-.79*max(center,max(dash,border))*mask);
  reflectivity*=smoothstep(.4,2.,length(car*vec2(.98,.54)));
  aux=traced||d>127.?1.:.28*reflectivity;
 }else if(mat==1u){
  vec3 farWindows=col*.89+vec3(.133,.132,.173)*(.29+light);
  c=d<385.?mix(pane(world,N,col),farWindows,smoothstep(170.,385.,d)):farWindows;
  c+=vec3(.16,.068,.042)*highlight;
  c+=vec3(.039,.06,.121)*pow(max(0.,1.-abs(dot(v,N))),3.);
 }else if(mat>=20u&&mat<=25u){
  float aspect=mat>=23u?pc.cycle.w:pc.cycle.z;
  float power=abs(float((mat-20u)%3u)-aspect)<.25?1.:0.;
  c=mix(col*.082+vec3(.035),col*1.94,power);
  fog*=.39;
 }else if(mat>=28u&&mat<=30u){
  c=displayArt(n.xy,mat)*(.92+.29*lamps);
  fog*=.71;
 }else if(mat==26u){
  c=col*(.35+1.4*lamps);
 }else if(mat==3u){c=col*(1.08+.64*lamps);fog*=.66;}
 else if(paint){
  if(!traced&&d>=18.)reflected=haze(.13);
  float fres=pow(max(0.,1.-abs(dot(N,v))),2.1);
  c*=.47+.55*max(N.y,0.)+.53*max(dot(sunDir,N),0.)*light*keyPower*cloudSun;
  if(mat==7u){
   c+=vec3(.52,.22,.094)*pow(max(dot(ray,sunDir),0.),14.)*light*keyPower*cloudSun;
   c+=vec3(.105,.065,.039)*smoothstep(.1,.88,N.y);
   float coat=pow(1.-clamp(abs(dot(v,N)),0.,1.),3.);
   float streak=exp(-abs(ray.y-.13)*33.)*smoothstep(.28,1.,abs(ray.x));
   c+=streak*mix(vec3(.13,.34,.49),vec3(.25,.28,.34),day);
   c+=.33*coat*mix(vec3(.13,.25,.49),vec3(.62,.78,.95),day);
   c+=vec3(.47,.37,.21)*pow(max(dot(ray,sunDir),0.),110.)*keyPower*(1.-overcast)*cloudSun;
  }
  c+=reflected*(mat==5u?.54:.097+.31*fres);
  c+=mix(blue,salmon,step(0.,N.x))*(.06+.26*fres);
  if(mat==7u)c=paintHighlight(c);
 }else if(mat==8u){
  vec2 grid=fract(vec2(car.x,pos.y)*vec2(37.,56.));
  c*=.58+.44*step(.67,max(grid.x,grid.y));
 }else if(water){
  c=mix(col*(.4+.54*light),reflected,.58+.23*chop);
  c+=vec3(1.,.76,.56)*exp(-length(ray-sunDir)*12.)*max(.01,chop+.19)*keyPower*light;
 }else if(mat>=13u&&mat<=18u){
  vec2 uv=world.xz+pos.y*vec2(.6,.31);
  float rock=fb(uv*.22)*.36+fb(uv*1.76)*.22;
  float grain=noise(floor(uv*28.))*.12;
  c*=.28+rock+grain+.72*highlight+.31*max(N.y,0.);
  if(mat==18u){
   float snow=smoothstep(84.,118.,pos.y+rock*51.+N.y*23.-12.*fb(uv*.1));
   c=mix(c*(.67+.41*rock)+vec3(.11,.076,.051)*max(0.,N.y),vec3(.69,.779,.86)*(.68+.43*N.y+.22*rock),snow);
  }else if(mat==15u||mat==13u){
   float leaf=fb(uv*5.7)*.38+.88;
   leaf+=.38*(fb(uv*1.32)-.45)+.21*(fb(uv*12.)-.4);
   c*=leaf*(.68+.29*N.y+.48*rock);
   c+=vec3(.19,.24,.059)*highlight*leaf*light;
  }
  c*=vec3(.41,.49,.7)+light*vec3(.82,.66,.49);
 }else if(mat!=6u){
  c*=.46+.71*highlight+.35*max(N.y,0.);
  float excess=max(0.,max(c.r,max(c.g,c.b))-.74);
  c*=1.-.76*excess/(1.+1.76*excess);
 }
 if((mat==0u||mat==14u)&&d<165.){
  // Tile ridges, plaster and crop rows stay locked to their world positions.
  float detail=1.-smoothstep(65.,165.,d);
  vec2 facade=vec2(abs(N.x)>.5?world.z:world.x,world.y);
  if(N.y>.58&&N.y<.99&&world.y>2.){
   vec2 roof=vec2(abs(N.x)>abs(N.z)?world.z:world.x,world.y)*vec2(3.1,5.6);
   float course=fract(roof.y);
   c*=1.+detail*(.076*cos(roof.x*6.283)-.22*(1.-smoothstep(.0,.13,course))+.16*(noise(floor(roof))-.5));
  }else if(abs(N.y)<.1&&world.y<27.){
   float stucco=fb(facade*2.)*.12+noise(floor(facade*36.))*.10;
   c*=1.+detail*(stucco-.11-.29*exp(-max(0.,world.y)*.8));
   if(distance(col,vec3(.204,.282,.333))<.047){
    c+=detail*(vec3(.089,.13,.164)*smoothstep(1.5,2.9,world.y)+.157*step(.78,fract(world.y*6.)));
   }
  }else if(world.y<1.8&&col.r>.32&&col.g>.42&&col.b<.37){
   float blade=fb(world.xz*vec2(6.,21.)+.52*sin(pc.action.z*(6.283185307*151./720.)+world.z));
   c*=1.+detail*(.48*blade-.24+.16*cos(world.x*13.));
  }
 }
 if(mat!=3u&&mat<20u){
  c*=1.-.21*(1.-cloudSun)*dusk;
  c*=mix(vec3(.7,.78,.97),vec3(1.),light);
  c+=mix(vec3(.129,.063,.022),vec3(.149,.037,.026),evening)*dusk*(1.-day)*(.16+highlight);
 }
 // Paired projectors. The low beam has a horizontal cutoff with a raised
 // right shoulder. High beam adds a narrow central lobe beyond the cutoff.
 float range=car.y-pc.action.w;
 if(range>0.&&range<142.&&abs(car.x)<18.&&pos.y<7.&&mat!=3u){
  float high=pc.params.z,spacing=pc.params.w;
  float fall=pos.y-pc.climate.w;
  float width=.27+range*.196;
  vec2 lateral=(car.x+vec2(spacing,-spacing))/width;
  vec2 pair=1.-smoothstep(vec2(.21),vec2(1.13),abs(lateral));
  float cutoff=1.-smoothstep(-.06,.08+.004*range,fall+range*.016-.12*smoothstep(.6,3.8,car.x));
  float low=(pair.x+pair.y)*cutoff*smoothstep(.68,5.5,range)*.51;
  vec2 centre=vec2(car.x,fall*2.65)/(.52+.108*range);
  float spot=(1.-smoothstep(.17,1.08,dot(centre,centre)))*high;
  float reflectance=road?.64+.64*max(c.r,c.g):.29+.73*abs(dot(N,vec3(dir.x,0.,dir.y)));
  float cone=low/(1.+.00175*range*range)+spot/(1.+.00038*range*range);
  float mist=(.05+.14*rain)*smoothstep(3.,13.,range);
  vec3 led=mix(vec3(.56,.68,.81),vec3(.85,.88,.91),min(1.,range*.03));
  c+=led*(reflectance+mist)*cone*lamps*(1.-smoothstep(114.,142.,range));
 }
 fog=max(fog,smoothstep(640.,862.,d));
 c=mix(c,haze(sun*.81),fog)+vec3(.26,.104,.051)*sun*(1.-exp(-d*.025))*dusk;
 frag=vec4(c,aux);
}
