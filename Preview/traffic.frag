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
 vec2 p=n.xy;
 float night=1.-smoothstep(.14,.87,pc.climate.x);
 float strength=n.z*(.21+.74*night+.22*pc.climate.y);
 float contact=(1.-smoothstep(.69,1.15,length(p*vec2(.82,.38))))*.84;
 float tail=exp(-abs(p.y+2.28)*1.19-abs(abs(p.x)-.69)*2.82);
 float t=max(.01,p.y-1.72);
 float beam=(1.-smoothstep(.22,1.,abs(abs(p.x)-.77)/(.35+t*.193)))*
  smoothstep(1.71,2.43,p.y)*(1.-smoothstep(2.32,14.,p.y));
 vec3 c=col*1.32*tail+vec3(.145,.196,.262)*beam;
 frag=vec4(c*strength,contact*n.z);
}

