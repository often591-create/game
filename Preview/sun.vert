#version 450
// The town from the direction of the sun. See SunMap.h.
layout(push_constant) uniform Sun {vec4 right,up,dir,centre;} pc;
layout(location=0) in vec3 p;
void main(){
 ivec2 cell=ivec2(bitfieldExtract(gl_InstanceIndex,0,8),bitfieldExtract(gl_InstanceIndex,8,8));
 vec3 q=p+vec3(cell.x,0,cell.y)*250.-pc.centre.xyz;
 // What stands before the first plane still casts its shadow.
 gl_Position=vec4(dot(q,pc.right.xyz),dot(q,pc.up.xyz),max(.0005,.5+dot(q,pc.dir.xyz)),1.);
}
