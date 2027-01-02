#version 450
layout(push_constant) uniform View {vec4 eye;vec4 lens;vec4 action;vec4 params;vec4 base;vec4 climate;vec4 sunlight;vec4 cycle;} pc;
layout(location=0) in vec3 pos;
layout(location=1) in vec3 n;
layout(location=2) flat in vec3 col;
layout(location=3) flat in uint mat;
layout(location=0) out vec4 frag;
float noise(vec2 p){
 vec3 p3=fract(vec3(p.xyx)*vec3(.1031,.1030,.0973));
 p3+=dot(p3,p3.yzx+33.33);
 return fract((p3.x+p3.y)*p3.z);
}
float fb(vec2 p){
 vec2 u=fract(p);u=u*u*(3.-2.*u);p=floor(p);
 return mix(mix(noise(p),noise(p+vec2(1,0)),u.x),mix(noise(p+vec2(0,1)),noise(p+1.),u.x),u.y);
}
// Light in airborne water: the sky, the sun behind it, street lamps, and at
// night the car's own lamps, red behind and white in front.
vec3 waterLight(float night){
 float dusk=smoothstep(0.,.36,pc.climate.x),overcast=clamp(pc.cycle.y,0.,1.);
 vec3 c=mix(vec3(.58,.555,.55)*(.35+.65*dusk),vec3(.68,.73,.78),1.-night);
 c=mix(vec3(.105,.115,.155),c,max(dusk,1.-night))*(1.-.16*overcast);
 vec3 v=normalize(pos-pc.eye.xyz);
 if(pc.sunlight.w>0.)c+=vec3(1.,.80,.56)*pow(max(0.,dot(v,pc.sunlight.xyz)),7.)*dusk*(1.-overcast)*.40;
 c+=vec3(.185,.165,.150)*fract(pc.base.y)/.9*night;
 vec2 dir=vec2(sin(pc.climate.z),cos(pc.climate.z)),rel=pos.xz-pc.action.xy;
 float along=dot(rel,dir),aside=dot(rel,vec2(dir.y,-dir.x));
 c+=vec3(.95,.035,.03)*exp(-max(0.,-along-2.)*.55-max(0.,abs(aside)-.7)*.9)*(1.-smoothstep(-2.2,-1.2,along))*(.06+.42*night);
 c+=vec3(.74,.82,.92)*exp(-max(0.,along-2.)*.10-max(0.,abs(aside)-1.-.2*along)*1.2)*smoothstep(1.6,2.6,along)*night*.75;
 return c;
}
void main(){
 if(mat==96u||mat==97u){
  // Transparent replay. Fade where both cars converge and at the draw limit.
  vec3 v=pos-pc.eye.xyz;
  float r=length(pos.xz-pc.action.xy);
  float fade=smoothstep(1.4,4.2,r)*(1.-smoothstep(148.,181.,r));
  float rim=1.-min(1.,abs(dot(n,normalize(v))));
  float paint=dot(col,vec3(.24,.64,.12));
  float a=(.13+rim*rim*.34)*fade;
  vec3 c=vec3(.06,.85,1.)*(.39+.45*paint+.44*rim);
  if(mat==97u){a=.74*fade;c=vec3(.5,.97,1.);}
  frag=vec4(c*a,a);
  return;
 }
 if(mat==112u){
  float r=dot(n.xy,n.xy);vec3 c=col*col*pow(max(0.,1.-r),2.)+vec3(.9,.95,1.)*pow(max(0.,1.-r*4.5),2.)*col.r*.55;
  frag=vec4(c*n.z,0.);return;
 }
 if(mat==94u||mat==95u){
  // Boost flame: a white core inside a blue sheath, added to the picture.
  float a;vec3 c;
  if(mat==94u){
   float v=n.y,w=(1.-.80*v)*(1.-.18*sin(v*19.-pc.lens.z*61.));
   float side=abs(n.x)/max(.05,w);
   float sheath=pow(max(0.,1.-side*side),1.6)*pow(1.-v,1.1);
   float core=pow(max(0.,1.-side*side*5.),2.)*(1.-smoothstep(.05,.62,v));
   c=col*sheath*.85+vec3(.95,.97,1.)*core;
  }else{
   c=col*pow(max(0.,1.-dot(n.xy,n.xy)),2.)*.42;
   // Fire is ragged: dark folds roll through it.
   if(col.b<.3)c*=.18+1.75*smoothstep(.22,.78,fb(n.xy*2.6+pos.xz*.23+vec2(0.,-pc.lens.z*1.3)));
  }
  frag=vec4(c*n.z,0.);
  return;
 }
 float night=1.-smoothstep(.14,.87,pc.climate.x);
 if(mat==91u){
  // A hole in a wall. The edge follows the courses of the bricks; behind it is
  // a room, found by following the eye ray to its back, floor and sides.
  vec2 half_=vec2(col.r,col.g)*255./40.,p=n.xy/.80*half_*.80;float seed=col.b*255.;
  p=n.xy*half_*1.6;                       // Metres from the middle.
  vec3 dx=dFdx(pos),dy=dFdy(pos);vec3 V=pos-pc.eye.xyz,N=cross(dx,dy);N.y=0.;
  float len=length(N);N=len>1e-9?N/len:normalize(vec3(-V.x,0.,-V.z)+vec3(1e-4,0.,0.));if(dot(N,V)>0.)N=-N;vec3 T=vec3(N.z,0.,-N.x);
  float course=.085,row=floor((p.y+20.)/course),wide=.24;
  vec2 brick=vec2(floor((p.x+20.)/wide+.5*mod(row,2.)),row);
  float grow=n.z,edge=noise(brick+seed*7.)*.20+fb(vec2(atan(p.y,p.x+1e-4)*2.2+seed,seed*3.))*.34-.24;
  // Straight below: the hole reaches the ground, wider there.
  vec2 e=p/(half_*vec2(1.,p.y>0.?1.:1.3));float d=pow(pow(abs(e.x),2.6)+pow(abs(e.y),2.6),1./2.6)/grow+edge;
  float px=length(fwidth(p));
  vec3 c;float a=1.;
  float sky=mix(1.,.085,night)*(1.-.35*clamp(pc.cycle.y,0.,1.));
  if(d<.86){
   vec3 r=vec3(dot(V,T),V.y,-dot(V,N));r=r/max(1e-3,length(r));r.z=max(r.z,.02);
   float back=1.3+half_.x*.9,floor_=-half_.y*1.02,top=max(1.9,half_.y*1.5),side=half_.x+1.2;
   float tz=back/r.z,ty=(r.y<0.?floor_-p.y:top-p.y)/(abs(r.y)<1e-3?1e-3*(r.y<0.?-1.:1.):r.y),tx=((r.x<0.?-side:side)-p.x)/(abs(r.x)<1e-3?1e-3*(r.x<0.?-1.:1.):r.x);
   float t=min(tz,min(max(ty,0.),max(tx,0.)));vec3 h=vec3(p,0.)+r*t;
   vec3 wall=vec3(.40,.37,.33);
   if(t==tz){wall*=.82+.3*fb(h.xy*3.+seed);if(fract(h.x*.9+seed*.13)<.34&&h.y>floor_+.05&&h.y<floor_+1.95)wall*=vec3(.42,.34,.27);}
   else if(t==tx)wall*=.70+.25*fb(h.zy*3.);
   else if(r.y<0.)wall=mix(vec3(.23,.21,.19),vec3(.44,.40,.36),step(.52,fb(h.xz*4.5+seed)));
   else wall*=.62;
   // Daylight falls in through the hole and fades towards the back.
   c=wall*sky*1.05*exp(-h.z*.42)+wall*vec3(.02,.017,.013)*night;
   c*=smoothstep(.0,.24,h.z+.02);
   // Bars of the broken concrete.
   float bar=min(abs(fract(p.x/.42+seed*.1)-.5)*.42,1.);if(bar<.012+px*.5&&d>.52+.25*noise(vec2(floor(p.x/.42+seed*.1),seed)))c=vec3(.10,.065,.045)*sky;
  }else{
   // The cut through the wall, then bare brick, then plaster with cracks.
   vec2 f=vec2(fract((p.x+20.)/wide+.5*mod(row,2.))*wide,fract((p.y+20.)/course)*course);
   float joint=step(.011,min(f.x,min(f.y,course-f.y)));
   vec3 clay=mix(vec3(.36,.155,.10),vec3(.47,.25,.17),noise(brick*1.7+seed));
   c=mix(vec3(.42,.40,.37),clay*(.8+.4*fb(p*19.)),joint);
   float cut=1.-smoothstep(.86,.98,d);c*=1.-.62*cut*step(-.1,p.y)-.25*cut; // Its own thickness, in shade from above.
   float bare=1.12+.30*fb(p*2.7+seed)-.12;
   float ang=atan(p.y,p.x+1e-4),ray=abs(fract(ang*1.75+1.1*fb(p*2.1+seed)+seed*.37)-.5);
   float reach=1.30+.55*noise(vec2(floor(ang*1.75+1.1*fb(p*2.1+seed)+seed*.37),seed));
   float crack=(1.-smoothstep(.006,.022+px*.4,ray*d*.5))*(1.-smoothstep(reach-.3,reach,d));
   a=1.-smoothstep(bare-.02,bare+.03,d);
   c*=sky*.72;
   if(a<.99){float k=max(crack*.75,.30*(1.-smoothstep(bare,bare+.55,d)));c=mix(vec3(.10,.095,.09)*sky*(crack>.3?.3:1.6),c,a);a=max(a,k);}
   a*=1.-smoothstep(.90,1.,max(abs(n.x),n.y));
  }
  // Lamps nearby and the car's own headlights reach the wall as well.
  float near_=length(pos.xz-pc.action.xy);c+=c/max(.03,sky)*.16*night*exp(-near_*.12);
  if(!(dot(c,c)<64.)||!(a>=0.)){c=vec3(0.);a=0.;}
  frag=vec4(c*a,a);
  return;
 }
 if(mat>=80u&&mat<=84u){
  vec2 p=n.xy;float a=0.;vec3 c=col;
  if(mat==80u){
   // Lights under the sills: brightest along the edge of the car.
   vec2 q=abs(p*vec2(2.6,4.1))-vec2(.72,1.95);
   float d=length(max(q,0.))+min(max(q.x,q.y),0.);
   a=exp(-max(d,0.)*2.1)*smoothstep(-.55,.10,d)*(1.-smoothstep(1.25,1.85,d))*(.10+.44*night);
  }else if(mat==81u){
   // A chevron that points the way.
   float w=abs(p.y),e=p.x-.42+w*.78;
   a=smoothstep(-.52,-.42,e)*(1.-smoothstep(-.06,.04,e))*(1.-smoothstep(.86,.95,w))*n.z*1.35;
  }else if(mat==84u){
   float edge=1.-abs(p.x);
   a=(edge*edge*.55+smoothstep(.62,.98,edge)*.75)*pow(1.-p.y,1.35)*n.z*(.55+.45*night);
   a*=.86+.14*sin(p.y*34.-pc.lens.z*5.);
  }else if(mat==83u){
   a=exp(-p.y*p.y*5.)*(.55+.45*step(.35,fract(p.x*4.-pc.lens.z*.0)))*n.z*.55*(1.-smoothstep(.93,1.,abs(p.x)));
  }else{
   // Finish: a chequered band.
   vec2 cell=floor(vec2(p.x*9.5,p.y*2.));
   a=(.25+.75*mod(cell.x+cell.y,2.))*(1.-smoothstep(.9,1.,abs(p.y)))*n.z*.8;
  }
  frag=vec4(c*c*a*1.6+c*a*.35,0.);return;
 }
 if(mat==118u){
  // The skin of the bubble a fast boat runs in: threads of water torn backwards.
  float run=(col.g*255.*256.+col.b*255.)/64.,s=n.y*.42+run*.9;
  float thread=fb(vec2(n.x*1.9+.3*sin(s*.7),s*.55)),fine_=fb(vec2(n.x*5.3,s*1.9));
  float a=n.z*(.42+1.10*smoothstep(.34,.80,thread)*(.55+.75*fine_));
  vec3 c=waterLight(night);c=mix(c,vec3(dot(c,vec3(.3,.5,.2))*vec3(.90,1.,1.10)),.75)*1.15+.012;
  a=min(a,.92);frag=vec4(c*a,a);return;
 }
 if(mat==110u||mat==111u){
  // White water: full of air, so it throws light back from everywhere.
  vec3 c=waterLight(night);c=mix(c,vec3(dot(c,vec3(.3,.5,.2))*vec3(.95,1.,1.06)),.82)*1.22+.014;
  float d=length(pos-pc.eye.xyz);
  if(mat==110u){
   float across=n.x,s=n.y-(col.r*255.*256.+col.g*255.)/256.,seed=col.b*255.;
   // Threads drawn out along the flow, torn into lumps and then into grains.
   float bend_=across+.22*(fb(vec2(s*.9,seed))-.5);
   float thread=fb(vec2(bend_*3.4+seed*3.1,s*.85)),lump=fb(vec2(bend_*7.5+seed*5.7,s*2.6)),grain=fb(vec2(bend_*21.+seed,s*9.));
   float fine=1.-smoothstep(7.,22.,d);
   float body=1.-across*across;
   float h=.42*thread+.34*lump+.24*mix(.5,grain,fine);
   float a=n.z*smoothstep(.66-.46*n.z*body,.98-.40*n.z*body,h+.12*body)*min(1.,body*3.);
   c*=.52+.95*lump*mix(1.,.55+.9*grain,fine);
   frag=vec4(c*a,a);return;
  }
  // Foam on the river: rafts of bubbles that open into lace and drift apart.
  vec2 w=pos.xz+pc.base.zw;float age=col.r;bool crest=col.b>0.;
  vec2 q=w+.55*(vec2(fb(w*.9),fb(w*.9+7.))-.5);
  float lace=1.-abs(2.*fb(q*2.3)-1.),mesh_=1.-abs(2.*fb(q*5.9+3.)-1.),bubble=fb(w*17.);
  float fine=1.-smoothstep(8.,30.,d);
  float h=.46*lace+.34*mesh_+.20*mix(.5,bubble,fine);
  float edge=1.-smoothstep(.30,1.,abs(n.x)+.30*(fb(w*1.7)-.5));
  float thin=mix(.70,1.06,crest?.30+.6*age:age);
  float a=min(1.,n.z*1.25)*edge*smoothstep(thin,thin+.20,h+.24*edge*(1.-age));
  // Between the bubbles the water is milky with air for a while.
  float milk=n.z*edge*edge*.20*(1.-age)*(1.-age);
  a=max(a*.86,milk);c*=mix(.62,1.,smoothstep(0.,.5,a));
  frag=vec4(c*a,a);return;
 }
 if(mat>=85u&&mat<=90u){
  float age=col.r,seed=col.g*255.;
  vec2 p=n.xy;
  if(mat==85u){
   // Tread print on drying asphalt.
   float bars=.70+.30*step(.5,fract((pos.x+pos.z+pc.base.z+pc.base.w)*9.));
   float a=n.z*.46*(1.-smoothstep(.62,1.,abs(p.x)))*bars;
   frag=vec4(vec3(.012,.013,.016)*a,a);return;
  }
  vec3 c=waterLight(night);
  if(mat==86u){
   // Churned water closing behind the tyre.
   vec2 w=pos.xz+pc.base.zw;
   float froth=.6*fb(w*7.)+.4*fb(w*19.);
   float a=n.z*(1.-smoothstep(.45,1.,abs(p.x)))*smoothstep(.30+.40*age,.72+.2*age,froth)*.62;
   frag=vec4(c*a,a);return;
  }
  float r=dot(p,p);
  if(mat==87u){
   float a=n.z*smoothstep(.42,.80,r)*(1.-smoothstep(.80,1.,r))*.55;
   frag=vec4(c*a,a);return;
  }
  if(mat==88u){
   float a=n.z*pow(max(0.,1.-r),1.6)*min(1.,age*9.)*pow(1.-age,1.3)*.30;
   a*=.55+.9*fb(p*1.7+seed*3.1+age);
   frag=vec4(c*.94*a,a);return;
  }
  if(mat==90u){
   // A drop is a tiny lens: bright core, clear rim.
   float a=n.z*(1.-smoothstep(.15,1.,abs(p.y)))*(1.-smoothstep(.45,1.,abs(p.x)))*.85;
   frag=vec4((c*1.12+.05)*a,a);return;
  }
  // The sheet: threads along the throw that thin out, tear and vanish.
  float thread=fb(vec2(p.x*1.6+seed*3.7-age*1.4,p.y*6.5+seed*7.1)),fine=fb(vec2(p.x*5.+seed*1.3,p.y*17.+seed*2.9));
  float body=max(0.,1.-r)*(.55+.45*min(1.,age*10.));
  float hold=.60*thread+.40*fine+.42*body-.30;
  float a=n.z*smoothstep(.13+.52*age,.40+.58*age,hold)*min(1.,body*2.6);
  c*=.80+.42*fine+.10*p.y;
  a*=.74;frag=vec4(c*a,a);return;
 }
 if(mat==98u){
  // Burnt ground: soot that thins outwards in tongues, grey ash in the middle.
  float r=n.x+.55*(fb(pos.xz*.9)-.5)+.28*(fb(pos.xz*3.1)-.5);
  float a=n.z*.62*(1.-smoothstep(.30,1.02,r))*(1.-smoothstep(.86,1.,n.x));
  a*=.72+.42*fb(pos.xz*7.3);
  vec3 c=mix(vec3(.075,.070,.066)*(1.-.8*night),vec3(.010,.009,.008),smoothstep(.02,.34,r));
  frag=vec4(c*a,a);
  return;
 }
 if(mat==93u){
  // Rubber on the asphalt, thinner towards the edges of the tread.
  float a=n.z*.58*(1.-smoothstep(.55,1.,abs(n.x)));
  a*=.82+.18*sin(pos.x*41.+pos.z*37.);
  frag=vec4(vec3(.006,.007,.009)*a,a);
  return;
 }
 if(mat==92u){
  // Tyre smoke: a soft ball, lit from above by the sky or by the city.
  float d=dot(n.xy,n.xy);
  float a=n.z*pow(max(0.,1.-d),1.5);
  if(col.g>0.)a*=.35+1.15*fb(n.xy*1.9+pos.xz*.21+vec2(0.,-pc.lens.z*.35)); // Billows.
  else a*=.72+.28*sin(n.x*5.+pos.x*2.3)*sin(n.y*4.3+pos.z*2.1);
  vec3 c=mix(vec3(.80,.83,.87),vec3(.36,.33,.41),night)*(.80+.24*n.y);
  if(col.g>0.)c*=.15+.95*col.g; // Burning oil, or steam from a radiator.
  frag=vec4(c*a,a);
  return;
 }
 vec2 p=n.xy;
 float strength=n.z*(.21+.74*night+.22*mod(pc.climate.y,256.)/255.);
 float contact=(1.-smoothstep(.69,1.15,length(p*vec2(.82,.38))))*.84;
 float tail=exp(-abs(p.y+2.28)*1.19-abs(abs(p.x)-.69)*2.82);
 float t=max(.01,p.y-1.72);
 float beam=(1.-smoothstep(.22,1.,abs(abs(p.x)-.77)/(.35+t*.193)))*
  smoothstep(1.71,2.43,p.y)*(1.-smoothstep(2.32,14.,p.y));
 vec3 c=col*.72*tail+vec3(.30,.31,.30)*beam*(.25+.75*night);
 frag=vec4(c*strength,contact*n.z);
}

