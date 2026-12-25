#pragma once
#include "RoadSim.h"

// The album is grouped by scenery and light, not by region. Crossing
// another province doesn't create unbounded progress data.
namespace ND { namespace Scenic {
constexpr int sites=8, periods=4, slots=sites*periods;
constexpr float radius=650.f;
constexpr int timeOfDay[periods]={6,12,18,22};
struct Point { float x,z; };
inline Point point(int i,int64_t rx,int64_t rz){
 const auto& p=WorldDetail::planFor(rx,rz);
 if(i>=0&&i<4)return {p.cities[i].x,p.cities[i].z};
 if(i==4)return {35000,0};
 if(i==5)return {float(p.passX),float(p.passZ+250)};
 if(i==6)return {0,-22500};
 return {WorldDetail::ring,-WorldDetail::ring};
}
inline int period(float hour){
 return hour<5||hour>=20?3:hour<8?0:hour<17?1:2;
}
inline int nextHour(float hour){
 return timeOfDay[(period(hour)+1)%periods];
}
inline int site(const Game& g){
 if(g.launchTest)return -1;
 float best=radius*radius;
 int id=-1;
 for(int i=0;i<sites;i++){
  auto p=point(i,g.regionX,g.regionZ);
  float dx=g.x-p.x,dz=g.z-p.z,d2=dx*dx+dz*dz;
  if(d2<=best){id=i;best=d2;}
 }
 return id;
}
inline int slot(const Game& g){
 int id=site(g);
 return id<0?-1:period(g.hour)*sites+id;
}
// Position the car on the approach so the camera has a clear sightline.
inline void arrive(Game& g,int id,int64_t rx,int64_t rz){
 if(id<0||id>=sites)return;
 auto p=point(id,rx,rz);
 float yaw=0;
 if(id==5){p.x+=52;p.z-=2;yaw=Quarter;}
 else if(id==4){p.z-=2;yaw=Quarter;}
 else if(id!=7){p.x+=2;p.z-=48;}
 g.teleport(p.x,p.z,yaw,rx,rz);
}
inline void visit(Game& g,int stamp){
 if(stamp<0||stamp>=slots)return;
 g.cruise=true;
 arrive(g,stamp%sites,g.regionX,g.regionZ);
 g.setTime(float(timeOfDay[stamp/sites]),false);
}
}}
