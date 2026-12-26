#pragma once
namespace ND {
struct SceneTimer {
 bool merged=false;
 unsigned phase=0;
 bool split(bool measured){
  // Try once to detect coalescing, then at most once per four samples.
  // Restore automatic detection whenever the renderer is recreated.
  return measured && (phase++%4==0) && merged;
 }
};
// Values in milliseconds. Tile renderers may account for the entire pass
// at one boundary, then return distinct but meaningless sub-microsecond
// marks for the remaining draws. Do not publish these as per-effect costs.
inline bool reliableDrawTimes(float scene,float dynamic,float world,float sky){
 if(!(scene>0 && dynamic>0 && world>0 && sky>0))return false;
 float draws=dynamic+world+sky;
 if(draws<.01f || draws<scene*.005f)return false;
 return dynamic+world>=.003f && dynamic+sky>=.003f && world+sky>=.003f;
}
}
