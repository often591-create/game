#version 450
layout(push_constant) uniform View {vec4 eye; vec4 lens; vec4 action;vec4 params;vec4 base;vec4 climate;} pc;
layout(location=0) in vec3 p;
layout(location=1) in uint rgb;
layout(location=2) in vec3 normal;
layout(location=3) in uint kind;
layout(location=0) out vec3 pos;
layout(location=1) out vec3 n;
layout(location=2) flat out vec3 col;
layout(location=3) flat out uint mat;
void main(){
 // DrawPlan stores signed tile X/Z in two bytes. For cars, routes, the
 // sky and transparent passes firstInstance is zero, giving no translation.
 ivec2 cell=ivec2(bitfieldExtract(gl_InstanceIndex,0,8),bitfieldExtract(gl_InstanceIndex,8,8));
 pos=p+vec3(cell.x,0,cell.y)*250.;vec3 v=pos-pc.eye.xyz;
 float a=pc.eye.w;
 float x=dot(v,vec3(cos(a),0,-sin(a))),z=dot(v,vec3(sin(a),0,cos(a)));
 gl_Position=vec4(x*pc.lens.x/pc.lens.y,-v.y*pc.lens.x-z*(.154+pc.lens.w),z*1.0000014-.098,z);
 if(kind==99u)gl_Position=vec4(p.xy,1.,1.);
 n=normal;mat=kind;
 col=vec3(rgb>>16,(rgb>>8)&255u,rgb&255u)/255.;
}
