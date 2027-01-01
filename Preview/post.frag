#version 450
layout(set=0,binding=0) uniform sampler2D scene;
layout(set=0,binding=1) uniform sampler2D previousScene;
#ifdef LOW_GLOW
// Written by the GLOW_ONLY variant at half the scene size: glow, shaft sum.
layout(set=0,binding=2) uniform sampler2D glowScene;
#endif
layout(location=0) in vec2 uv;
layout(location=0) out vec4 frag;
layout(push_constant) uniform View {vec4 eye;vec4 lens;vec4 action;vec4 params;vec4 base;vec4 climate;vec4 sunlight;vec4 cycle;} pc;
vec4 sceneAt(vec2 v){return textureLod(scene,clamp(v,vec2(0.),vec2(.998))*pc.params.w,0.);}
vec3 sampleAt(vec2 v){return sceneAt(v).rgb;}
// Edge-directed upscale of a lower resolution scene, used when pc.params.x is
// set. Ported from Snapdragon Game Super Resolution 1 (sgsr1_shader_mobile).
// Copyright (c) 2025, Qualcomm Innovation Center, Inc. All rights reserved.
// SPDX-License-Identifier: BSD-3-Clause
vec2 weightY(float dx,float dy,float c,float std){
 float x=(dx*dx+dy*dy)*.55+clamp(abs(c)*std,0.,1.);
 float wA=x-4.,wB=x*wA-wA;
 float w=wB*wA*wA;
 return vec2(w,w*c);
}
vec3 upscaled(vec2 at,vec3 color){
 vec2 full=vec2(textureSize(scene,0)),texel=1./full;
 vec2 img=at*full+vec2(-.5,.5),pixel=floor(img),coord=pixel*texel,pl=img-pixel;
 vec4 left=textureGather(scene,coord,1);
 if(abs(left.z-left.y)+abs(color.g-left.y)+abs(color.g-left.z)<=8./255.)return color;
 coord.x+=texel.x;
 vec4 right=textureGather(scene,coord+vec2(texel.x,0.),1);
 vec4 upDown;
 upDown.xy=textureGather(scene,coord+vec2(0.,-texel.y),1).wz;
 upDown.zw=textureGather(scene,coord+vec2(0.,texel.y),1).yx;
 float mean=(left.y+left.z+right.x+right.w)*.25;
 left-=mean;right-=mean;upDown-=mean;
 float centre=color.g-mean;
 float sum=dot(abs(left),vec4(1.))+dot(abs(right),vec4(1.))+dot(abs(upDown),vec4(1.));
 float std=2.181818/sum;
 vec2 a=weightY(pl.x,pl.y+1.,upDown.x,std);
 a+=weightY(pl.x-1.,pl.y+1.,upDown.y,std);
 a+=weightY(pl.x-1.,pl.y-2.,upDown.z,std);
 a+=weightY(pl.x,pl.y-2.,upDown.w,std);
 a+=weightY(pl.x+1.,pl.y-1.,left.x,std);
 a+=weightY(pl.x,pl.y-1.,left.y,std);
 a+=weightY(pl.x,pl.y,left.z,std);
 a+=weightY(pl.x+1.,pl.y,left.w,std);
 a+=weightY(pl.x-1.,pl.y-1.,right.x,std);
 a+=weightY(pl.x-2.,pl.y-1.,right.y,std);
 a+=weightY(pl.x-2.,pl.y,right.z,std);
 a+=weightY(pl.x-1.,pl.y,right.w,std);
 float high=max(max(left.y,left.z),max(right.x,right.w));
 float low=min(min(left.y,left.z),min(right.x,right.w));
 float delta=clamp(2.*a.y/a.x,low,high)-centre;
 delta=clamp(delta,-23./255.,23./255.);
 return clamp(color+delta,0.,1.);
}
// Reflect the visible image on y=0. At constant screen x the mirror
// sample moves down by eye height times focal length / view-space z.
// Use a second depth estimate to reject silhouettes and foreground cars.
vec3 wetRoad(vec3 c,float mask){
 if(mask>=.28||mask<.002)return c;
 float horizon=.5-.5*(.154+pc.lens.w);
 float delta=uv.y-horizon;
 if(delta<.016)return c;
 float mirrored=horizon-delta;
 float ripple=fract(52.982*fract(dot(floor(uv*vec2(400.,880.)),vec2(.067,.00584))))-.5;
 float x=uv.x+ripple*.00165;
 vec4 probe=sceneAt(vec2(x,mirrored+min(.162,delta*.75)));
 float corr=(probe.a-.36)/.56;
 float y=mirrored+corr+.005*ripple;
 if(y<0.||y>uv.y||corr<0.||corr>=1.)return c;
 vec4 hit=sceneAt(vec2(x,y));
 float residual=abs(hit.a-probe.a);
 float confidence=(1.-smoothstep(.005,.035,residual))*smoothstep(.0,.05,y)*smoothstep(.01,.09,uv.y-y);
 return c+confidence*mask*1.96*(hit.rgb-.43*c);
}
// Four filtered taps per ring. Diagonal and axial pairs interleave at
// full resolution. Keep the centre taps for the edge pass below.
vec3 bloom(vec2 a,vec2 b,float cut){
 return max(sampleAt(uv-a)-cut,0.)+max(sampleAt(uv+a)-cut,0.)+
        max(sampleAt(uv-b)-cut,0.)+max(sampleAt(uv+b)-cut,0.);
}
// Extend the volumetric shafts across silhouettes. Only bright exposed
// sky above the horizon contributes, never signs, headlamps or asphalt.
// Returns the mean glow towards the sun; veil is zero where it cannot show.
float solarShafts(out float veil){
 veil=0.;
 if(pc.cycle.y<0.||pc.sunlight.w<=0.||pc.sunlight.y<.04)return 0.;
 vec2 forward=vec2(sin(pc.eye.w),cos(pc.eye.w));
 float depth=dot(pc.sunlight.xz,forward);
 if(depth<=.2)return 0.;
 float horizon=.5-.5*(.154+pc.lens.w);
 vec2 offset=vec2(dot(pc.sunlight.xz,vec2(forward.y,-forward.x))/pc.lens.y,-pc.sunlight.y);
 vec2 sun=vec2(.5,horizon)+offset*(pc.lens.x*.5/depth);
 vec2 radial=sun-uv;
 float distanceToSun=length(radial*vec2(pc.lens.y,1.));
 if(distanceToSun>.96||uv.y>horizon+.16)return 0.;
 veil=pc.sunlight.w*(1.-smoothstep(.16,.96,distanceToSun))*(1.-smoothstep(horizon,horizon+.16,uv.y));
#ifdef LOW_GLOW
 return textureLod(glowScene,uv,0.).a*1.25;
#else
 float sum=0.;
 float start=fract(dot(gl_FragCoord.xy,vec2(.754878,.569841)));
 for(int i=0;i<36;i++){
  float t=(float(i)+start)*(.93/36.);
  vec2 at=uv+t*radial;
  if(at.y<0.||at.x<0.||at.x>1.)break;
  if(at.y>horizon)continue;
  vec4 tap=sceneAt(at);
  float glow=dot(tap.rgb,vec3(.57,.32,.11));
  sum+=smoothstep(.74,.99,glow)*smoothstep(.928,.962,tap.a)*(.25+t);
 }
 return sum/36.;
#endif
}
vec3 solarScatter(vec3 rgb){
 float veil,amount=solarShafts(veil);
 vec3 gold=mix(vec3(1.,.626,.23),vec3(1.,.92,.73),smoothstep(.39,.81,pc.climate.x));
 return rgb+gold*(1.-rgb*.84)*veil*amount*.46;
}
// Only the sky writes 246 to the auxiliary UNORM channel. Reject buildings,
// moving cars and silhouettes both here and in the previous view.
vec3 stableSky(vec4 current,vec3 lo,vec3 hi){
 if(pc.cycle.z<=0.||abs(current.a-246./255.)>.0019)return current.rgb;
 vec2 ray=(2.*uv-1.)*vec2(pc.lens.y,-1.)/pc.lens.x;
 ray.y-=(.154+pc.lens.w)/pc.lens.x;
 if(ray.y<=.04)return current.rgb;
 // Yaw delta, then first-order parallax at a 1.7 km cloud altitude.
 vec2 horizontal=vec2(pc.action.y*ray.x+pc.action.x,pc.action.y-pc.action.x*ray.x);
 horizontal+=pc.base.zw*ray.y;
 if(horizontal.y<.1)return current.rgb;
 vec2 old=vec2(.5,.5-.5*(.154+pc.cycle.w))+
          vec2(horizontal.x/pc.lens.y,-ray.y)*(.5*pc.cycle.z/horizontal.y);
 if(any(lessThan(old,vec2(.002)))||any(greaterThan(old,vec2(.998))))return current.rgb;
 vec4 history=textureLod(previousScene,old,0.);
 if(abs(history.a-246./255.)>.0019)return current.rgb;
 vec3 delta=abs(history.rgb-current.rgb);
 float blend=.42*(1.-smoothstep(.027,.096,max(delta.r,max(delta.g,delta.b))));
 return mix(current.rgb,clamp(history.rgb,min(lo,current.rgb),max(hi,current.rgb)),blend);
}
// What a pixel has to spare, in its own colour. Taken channel by channel, a
// pale blue sky would only spill blue and turn violet.
vec3 over(vec3 c){
 float m=max(c.r,max(c.g,c.b));
 return c*(max(m-.69,0.)/max(m,.001));
}
// Light spilling from bright pixels, before it is added to the image.
vec3 spill(vec2 d,vec3 l,vec3 r,vec3 t,vec3 b){
 vec2 dx=vec2(d.x,0.),dy=vec2(0.,d.y),a=vec2(d.x,-d.y);
 vec3 glow=(over(l)+over(r)+over(t)+over(b))*1.52;
 glow+=bloom(d*2.54,a*2.54,.73)*.92+bloom(dx*8.,dy*8.,.72)*.56;
 glow+=bloom(dx*2.,dy*2.,.71)*.27+bloom(d*5.65,a*5.65,.72)*.25;
 return glow*(.85*.155);
}
// How far a pixel is, from what the scene left in alpha; the road by its row.
float farness(vec2 at,float a){
 float horizon=.5-.5*(.154+pc.lens.w),z=1e4;
 if(a>.99||a<.355)z=at.y>horizon+.004?3.2*pc.lens.x/(2.*(at.y-horizon)):1e4;
 else if(a<.95)z=3.2*pc.lens.x*.56/max(a-.36,.0004);
 return smoothstep(16.,130.,z);
}
// A lens wide open, for photographs: the car stays sharp, lights far behind it
// open into discs. Nothing near is smeared into the distance.
vec3 lens(vec3 c,float a){
 float f=farness(uv,a);if(f<.02)return c;
 vec2 r=f*.0062*vec2(1./pc.lens.y,1.);vec3 sum=c*c*c;float w=1.;float turn=6.2832*fract(52.9829*fract(dot(gl_FragCoord.xy,vec2(.06711,.00584))));
 for(int i=0;i<28;i++){
  float t=turn+float(i)*2.39996,q=sqrt((float(i)+.5)/28.);vec2 at=uv+r*q*vec2(cos(t),sin(t));if(at.y<0.||at.y>1.)continue;
  vec4 s=sceneAt(at);float g=smoothstep(.15,.6,farness(at,s.a)/max(f,.05));sum+=s.rgb*s.rgb*s.rgb*g;w+=g;
 }
 return pow(sum/w,vec3(1./3.));
}
// The home panel as a pane of thick glass: what is behind it is frosted, and
// bent where the pane curves at its rim. params.y holds its left edge and its
// height, as parts of the screen; it stands in the middle of the height.
vec3 glassPane(vec3 c){
 float left=floor(pc.params.y)/4095.,tall=fract(pc.params.y)*1.0;
 vec2 aspect=vec2(pc.lens.y,1.),size=vec2(tall*298./338./pc.lens.y,tall);
 vec2 half_=.5*size*aspect,p=(uv-vec2(left,.5-.5*tall))*aspect-half_;
 float round_=tall*17./338.;
 vec2 q=abs(p)-half_+round_;
 float d=length(max(q,0.))+min(max(q.x,q.y),0.)-round_; // Negative inside.
 if(d>0.)return c;
 vec2 out_=max(q.x,q.y)>0.?normalize(max(q,0.)+1e-5):q.x>q.y?vec2(1.,0.):vec2(0.,1.);
 out_*=sign(p);
 float rim=1.-smoothstep(0.,tall*.085,-d);
 // The curved rim draws in what lies beyond it.
 vec2 at=uv+out_*rim*rim*tall*.11/aspect;
 vec3 sum=vec3(0.);
 for(int i=0;i<20;i++){
  float t=float(i)*2.39996,r=sqrt((float(i)+.5)/20.)*tall*(.040-.028*rim);
  sum+=sampleAt(at+r*vec2(cos(t),sin(t))/aspect);
 }
 vec3 g=sum/20.;
 g=mix(vec3(dot(g,vec3(.30,.59,.11))),g,1.35)*.82+vec3(.025,.035,.05);
 // Light catches the top left and bottom right of the rim.
 float edge=1.-smoothstep(0.,tall*.012,-d),facing=abs(dot(out_,vec2(-.707,-.707)));
 g+=vec3(1.)*edge*(.12+.45*facing*facing)+vec3(.06,.08,.10)*rim*rim;
 return g;
}
#ifdef GLOW_ONLY
void main(){
 vec2 d=1./(vec2(textureSize(scene,0))*pc.params.w);
 vec2 dx=vec2(d.x,0.),dy=vec2(0.,d.y);
 float veil,shaft=solarShafts(veil);
 frag=vec4(spill(d,sampleAt(uv-dx),sampleAt(uv+dx),sampleAt(uv-dy),sampleAt(uv+dy)),shaft*.8);
}
#else
void main(){
 vec2 d=1./(vec2(textureSize(scene,0))*pc.params.w),q=uv-.5;
 vec4 scenePixel=sceneAt(uv);
 if(pc.params.x>.5)scenePixel.rgb=upscaled(uv,scenePixel.rgb);
 vec3 base=scenePixel.rgb;
 vec2 dx=vec2(d.x,0.),dy=vec2(0.,d.y);
 vec3 l=sampleAt(uv-dx),r=sampleAt(uv+dx),t=sampleAt(uv-dy),b=sampleAt(uv+dy);
 base=stableSky(scenePixel,min(min(l,r),min(t,b)),max(max(l,r),max(t,b)));
 vec3 mean=(l+r+t+b)*.25;
#ifdef LOW_GLOW
 vec3 glow=textureLod(glowScene,uv,0.).rgb;
#else
 vec3 glow=spill(d,l,r,t,b);
#endif
 vec3 c=base+(base-mean)*.11+glow;
 vec3 gradient=mean-base;
 if(dot(gradient,gradient)>.006){
  vec2 dir=vec2(dot(t-b,vec3(.3,.6,.1)),dot(r-l,vec3(.3,.6,.1)));
  dir*=d/(max(abs(dir.x),abs(dir.y))+.025);
  c+=.72*(.5*(sampleAt(uv+dir*.73)+sampleAt(uv-dir*.73))-base);
 }
 if(fract(pc.base.x)>.1)c=lens(c,scenePixel.a);
 c=solarScatter(wetRoad(c,scenePixel.a));
 float rain=mod(pc.climate.y,256.)/255.;
 if(rain>.015){
  vec2 streak=uv+q*pc.climate.w*.001;
  float x=streak.x*340.+streak.y*31.;
  float seed=fract(sin(floor(x)*73.48)*812.51);
  float y=fract(streak.y*8.+seed*51.-pc.lens.z*(4.+seed*3.));
  float drops=(1.-smoothstep(.04,.28,abs(fract(x)-.5)))*(1.-smoothstep(.024,.33,y))*step(.61,seed);
  c+=vec3(.11,.149,.166)*rain*drops;
 }
 // Lightning lights the clouds first, and everything below them for a moment.
 float bolt=pc.climate.z;
 if(bolt>.004){
  float above=step(.957,scenePixel.a)*(1.-uv.y);
  c=c*(1.+1.15*bolt)+vec3(.085,.105,.155)*bolt+vec3(.44,.50,.66)*bolt*above;
 }
 if(pc.params.y>0.)c=glassPane(c);
 if(pc.action.z>0.){
  c+=sampleAt(uv-q*.022)*dot(q,q)*.28*pc.action.z;
  c+=vec3(.04,.28,.48)*pow(length(q)*1.31,4.)*pc.action.z;
 }
 c=(c-.30)*1.05+.30;c*=1.-.34*dot(q,q);
 // As film is timed: shadows a little towards teal, lights towards amber, and
 // a shoulder that lets bright skies and snow keep their drawing.
 {float l=dot(c,vec3(.30,.59,.11)),lo=1.-smoothstep(.0,.42,l),hi=smoothstep(.38,.92,l);
  c=mix(vec3(l),c,1.07)+lo*vec3(-.006,.004,.012)+hi*vec3(.016,.005,-.014);
  vec3 above=max(c-.80,0.);c=min(c,.80)+above/(1.+1.9*above);}
 c+=vec3(1.,.05,.02)*pc.action.w*dot(q,q)*3.;
 // Photo modes use exposure stops in approximate linear light.
 if(pc.base.y!=0.)c*=exp2(pc.base.y/2.2);
 if(pc.base.x>.5){
  float l=dot(c,vec3(.2126,.7152,.0722));
  if(pc.base.x<1.5){
   // Warm film with gently raised teal shadows.
   c=mix(vec3(l),c,.86)*vec3(1.10,.98,.83)+vec3(.018,.024,.046)*(1.-l);
  }else if(pc.base.x<2.5){
   // Cool shadows and saturated neon highlights.
   c=mix(vec3(l),c,1.24);
   c=c*vec3(.98,.99,1.05)+mix(vec3(.006,.02,.07),vec3(.07,-.01,.036),smoothstep(.08,.85,l));
  }else{
   float silver=clamp((l-.42)*1.17+.42,0.,1.);
   c=vec3(silver);
  }
 }
 if(pc.params.z>.5)c=pow(max(c,0.),vec3(2.2));
 frag=vec4(c,1.);
}
#endif
