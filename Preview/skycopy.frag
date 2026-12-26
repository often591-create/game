#version 450
// Place the sky integrated before the opaque pass. No filtering or resampling.
layout(set=0,binding=6) uniform sampler2D visibleSky;
layout(location=0) out vec4 frag;
void main(){frag=texelFetch(visibleSky,ivec2(gl_FragCoord.xy),0);}
