#pragma once
namespace ND {
struct SceneTimer {
 unsigned phase=0;
 // Called after split(). Alternate the two controls so no frame pays for both.
 bool reflectionTurn()const{return phase%12==7;}
 bool split(bool measured){
  // One matched pair every six measured samples. No diagnostic work
  // during ordinary unpaired play or in menus.
  return measured && phase++%6==0;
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
