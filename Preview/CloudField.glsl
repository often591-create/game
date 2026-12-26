// Shared by the sky shaders and the per-frame light cache. Keep one copy of the
// density field, so cached and direct evaluation cannot drift apart.
// Volumes use kilometres. Wrap the 10 km noise domain exactly at region edges.
// R: cumulus structure, G: cellular erosion, B: coverage, A: fine turbulence.
layout(set=0,binding=2) uniform sampler3D atmosphere;
layout(set=0,binding=3) uniform sampler2DArray beamLayers;
// The three volumes store XZY. Apply wind, offsets and noise in world
// coordinates before swizzling. The 2D beam slices already have XZ rows.
layout(set=0,binding=4) uniform sampler3D erosion;
layout(set=0,binding=5) uniform sampler3D lightField;
const float floorKm=1.04, thickness=1.79;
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
// Optical depth from a point in the cloud towards the light. uv.y and h
// describe the same height, so this depends on X, Z, h and the light only.
float lightDepth(vec3 uv,float h){
 vec3 d=sunDir*.1;
 float y=sunDir.y/thickness;
 return .14*field(uv+d*.086,h+y*.086)+.31*field(uv+d*.286,h+y*.286)
       +.46*field(uv+d*.66,h+y*.66)+.73*field(uv+d*1.26,h+y*1.26);
}
