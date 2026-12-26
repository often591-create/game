#version 450
// One full-screen triangle per cloud slot. The slot travels in `mat`.
layout(location=0) out vec3 pos;
layout(location=1) out vec3 n;
layout(location=2) flat out vec3 col;
layout(location=3) flat out uint mat;
void main(){
 vec2 q=vec2((gl_VertexIndex<<1)&2,gl_VertexIndex&2)*2.-1.;
 gl_Position=vec4(q,0.,1.);pos=vec3(q,0.);n=vec3(0.);col=vec3(0.);mat=uint(gl_InstanceIndex);
}
