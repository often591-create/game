#pragma once
#include "RoadSim.h"

namespace ND {
// Place rigid actors in the physical road frame. Keep their AI lane and
// intersection coordinates unchanged so heading changes never accumulate.
inline Game scenePose(const Game& g){
 Game view=g;
 auto project=[&](float& x,float& z){
  float a=0;Bends::pose(x,z,a,g.regionX,g.regionZ);
 };
 Bends::pose(view.x,view.z,view.angle,g.regionX,g.regionZ);
 for(auto& car:view.cars)if(car.type!=3)
  Bends::pose(car.x,car.z,car.dir,g.regionX,g.regionZ);
 for(auto& p:view.sparks)if(p.life>0)project(p.x,p.z);
 if(view.laser>0)project(view.aimX,view.aimZ);
 if(view.warning>0){project(view.enemyX,view.enemyZ);project(view.impactX,view.impactZ);}
 return view;
}
}
