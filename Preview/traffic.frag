#version 450
layout(push_constant) uniform View {vec4 eye;vec4 lens;vec4 action;vec4 params;vec4 base;vec4 climate;} pc;
layout(location=0) in vec3 pos;
layout(location=1) in vec3 n;
layout(location=2) flat in vec3 col;
layout(location=3) flat in uint mat;
layout(location=0) out vec4 frag;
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
 if(mat==94u||mat==95u){
  // Boost flame: a white core inside a blue sheath, added to the picture.
  float a;vec3 c;
  if(mat==94u){
   float v=n.y,w=(1.-.80*v)*(1.-.18*sin(v*19.-pc.lens.z*61.));
   float side=abs(n.x)/max(.05,w);
   float sheath=pow(max(0.,1.-side*side),1.6)*pow(1.-v,1.1);
   float core=pow(max(0.,1.-side*side*5.),2.)*(1.-smoothstep(.05,.62,v));
   c=col*sheath*.85+vec3(.95,.97,1.)*core;
  }else c=col*pow(max(0.,1.-dot(n.xy,n.xy)),2.)*.42;
  frag=vec4(c*n.z,0.);
  return;
 }
 float night=1.-smoothstep(.14,.87,pc.climate.x);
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
  a*=.72+.28*sin(n.x*5.+pos.x*2.3)*sin(n.y*4.3+pos.z*2.1);
  vec3 c=mix(vec3(.80,.83,.87),vec3(.36,.33,.41),night)*(.80+.24*n.y);
  frag=vec4(c*a,a);
  return;
 }
 vec2 p=n.xy;
 float strength=n.z*(.21+.74*night+.22*pc.climate.y);
 float contact=(1.-smoothstep(.69,1.15,length(p*vec2(.82,.38))))*.84;
 float tail=exp(-abs(p.y+2.28)*1.19-abs(abs(p.x)-.69)*2.82);
 float t=max(.01,p.y-1.72);
 float beam=(1.-smoothstep(.22,1.,abs(abs(p.x)-.77)/(.35+t*.193)))*
  smoothstep(1.71,2.43,p.y)*(1.-smoothstep(2.32,14.,p.y));
 vec3 c=col*.72*tail+vec3(.30,.31,.30)*beam*(.25+.75*night);
 frag=vec4(c*strength,contact*n.z);
}

