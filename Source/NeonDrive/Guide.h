#pragma once
#include "RealCity.h"
#include <queue>
// Navigation for a player who drives himself: the way over the streets to any
// spot, on this map or beyond its edge, and what to do at the next crossing.
// It only reads the city; who steers and how is not its business.
namespace ND { namespace Real {
struct Guide {
 struct Stop {float x,y,z,along;int edge;bool back;};
 struct Turn {float in=-1,angle=0;int name=-1;}; // Game metres from here; right is above 0.
 bool on=false,whole=false; // whole: the way ends at the goal, not at the edge of what is loaded.
 float goalX=0,goalZ=0,left=0,rest=0;Turn turn;std::vector<Stop> way;size_t at=0;
 uint32_t version=0;int town=-1;float wait=0,astray=0;
 void to(float X,float Z){ // Called over and over with the same goal; a new map has other metres for it.
  if(!on||std::hypot(X-goalX,Z-goalZ)>60.f){on=true;wait=0;way.clear();}
  goalX=X;goalZ=Z;
 }
 void stop(){on=false;way.clear();}
 static float length(const City& c,const Edge& e,int from,int to){float l=0;for(int k=from;k<to;k++)l+=std::hypot(c.at(e,k+1).x-c.at(e,k).x,c.at(e,k+1).z-c.at(e,k).z);return l;}
 void lay(const City& c,int edge,bool back,int from,int to){
  const auto& e=c.edges[edge];
  for(int i=from;i<=to;i++){const auto p=c.at(e,back?e.count-1-i:i);float s=0;if(!way.empty()){const auto& q=way.back();s=std::hypot(p.x-q.x,p.z-q.z);if(s<.3f&&i<to)continue;s+=q.along;}way.push_back({p.x,p.y,p.z,s,edge,back});}
 }
 // A* over the crossings. What cannot be reached, or lies off the map, is
 // approached as near as the streets go.
 bool plan(float x,float y,float z,float heading){
  const City& c=city();way.clear();at=0;whole=false;
  int e=-1,k=0;float t=0;if(!c.nearest(x,y,z,e,k,t,260.f,.4f))return false;
  const auto& r=c.edges[e];const bool against=std::cos(c.heading(e,k)-heading)<0;
  int g=-1,gk=0;float gt=0;const bool here=!c.outside(goalX,goalZ)&&c.nearest(goalX,c.terrain(goalX,goalZ)+.2f,goalZ,g,gk,gt,700.f,.05f);
  if(here&&g==e&&(against?(gk<k||(gk==k&&gt<t)):(gk>k||(gk==k&&gt>t)))&&(!against||!r.oneway())){
   if(against)lay(c,e,true,r.count-2-k,std::min(r.count-1-gk,r.count-1));else lay(c,e,false,k,std::min(gk+1,r.count-1));whole=true;return way.size()>1;
  }
  const int A=here?c.ids[c.edges[g].first]:-1,B=here?c.ids[c.edges[g].first+c.edges[g].count-1]:-1;
  std::vector<float> best(c.points.size(),1e18f);std::vector<int> came(c.points.size(),-1);
  using Item=std::pair<float,int>;std::priority_queue<Item,std::vector<Item>,std::greater<Item>> open;
  auto far=[&](int n){return std::hypot(c.points[n].x-goalX,c.points[n].z-goalZ);};
  {const int n=c.ids[r.first+r.count-1];best[n]=length(c,r,k,r.count-1)+(against?300.f:0.f);came[n]=2*e;open.push({best[n]+far(n),n});}
  if(!r.oneway()){const int n=c.ids[r.first];const float d=length(c,r,0,k+1)+(against?0.f:300.f);if(d<best[n]){best[n]=d;came[n]=2*e+1;open.push({d+far(n),n});}}
  int end=-1,close=-1;float closest=1e18f;
  while(!open.empty()){
   const auto [f,n]=open.top();open.pop();if(f>best[n]+far(n)+1.f)continue;
   if(here&&(n==A||(n==B&&!c.edges[g].oneway()))){end=n;break;}
   // Near counts for most, but not a long way round for the last few steps.
   {const float v=far(n)+.15f*best[n];if(v<closest){closest=v;close=n;}}
   for(const auto& a:c.arms[n]){const auto& q=c.edges[a.edge];if(!a.out&&q.oneway())continue;const bool same=came[n]>>1==a.edge;
    const int m=c.ids[a.out?q.first+q.count-1:q.first];const float d=best[n]+length(c,q,0,q.count-1)*(1.f+.10f*q.kind)+(same?400.f:4.f);
    if(d<best[m]){best[m]=d;came[m]=2*a.edge+(a.out?0:1);open.push({d+far(m),m});}}
  }
  whole=end>=0;const int last=whole?end:close;if(last<0)return false;
  std::vector<int> legs;for(int n=last;;){const int w=came[n];legs.push_back(w);if(w>>1==e||legs.size()>60000)break;const auto& q=c.edges[w>>1];n=c.ids[w&1?q.first+q.count-1:q.first];}
  std::reverse(legs.begin(),legs.end());
  for(size_t i=0;i<legs.size();i++){const int w=legs[i];const auto& q=c.edges[w>>1];const bool b=w&1;lay(c,w>>1,b,i?0:b?q.count-2-k:k,q.count-1);}
  if(whole){const auto& G=c.edges[g];const bool b=end!=A;lay(c,g,b,0,std::min(G.count-1,b?G.count-1-gk:gk+1));}
  return way.size()>1;
 }
 // Some five times a second. True while there is something to follow.
 bool tick(float x,float y,float z,float heading,bool flying,float dt){
  if(!on)return false;const City& c=city();if(!c.ready)return false;
  if(version!=c.version||town!=c.id){version=c.version;town=c.id;way.clear();wait=0;}
  rest=std::hypot(goalX-x,goalZ-z);wait-=dt;turn={};left=rest;
  if(flying){way.clear();astray=0;wait=0;return true;} // In the air it is the straight line.
  if(!way.empty()){
   float off=1e9f;size_t hit=at;const size_t from=at>3?at-3:0;
   for(size_t i=from;i+1<way.size()&&i<at+60;i++){const auto&a=way[i],&b=way[i+1];const float vx=b.x-a.x,vz=b.z-a.z,t=sat(((x-a.x)*vx+(z-a.z)*vz)/std::max(1e-3f,vx*vx+vz*vz)),d=std::hypot(x-a.x-t*vx,z-a.z-t*vz)+.5f*std::max(0.f,std::abs(a.y-y)-3.f);if(d<off){off=d;hit=i;}}
   at=hit;astray=off>45.f?astray+dt:0;
   // Off the way for a moment, or at the end of a way that went on beyond the map.
   if((astray>1.2f||(!whole&&way.back().along-way[at].along<900.f))&&wait<=0){way.clear();astray=0;}
  }
  if(way.empty()){if(wait>0)return true;wait=3.5f;if(!plan(x,y,z,heading)){way.clear();return true;}}
  const auto&a=way[at],&b=way[std::min(at+1,way.size()-1)];const float l=std::max(.1f,b.along-a.along),here=a.along+sat(((x-a.x)*(b.x-a.x)+(z-a.z)*(b.z-a.z))/(l*l))*l;
  const auto& tail=way.back();left=tail.along-here+std::hypot(goalX-tail.x,goalZ-tail.z);
  // The next crossing where the way does not simply go on.
  for(size_t i=at+1;i+1<way.size()&&way[i].along-here<6000.f;i++){
   if(way[i].edge==way[i+1].edge)continue;
   const auto& e=c.edges[way[i].edge];const int A=c.ids[e.first],B=c.ids[e.first+e.count-1];const auto& p=c.points[A];const int node=std::hypot(p.x-way[i].x,p.z-way[i].z)<1.f?A:B;
   if(size_t(node)<c.arms.size()&&c.arms[node].size()<3)continue;
   size_t u=i,v=i;while(u>0&&way[i].along-way[u].along<26.f)u--;while(v+1<way.size()&&way[v].along-way[i].along<26.f)v++;
   const float in=std::atan2(way[i].x-way[u].x,way[i].z-way[u].z),out=std::atan2(way[v].x-way[i].x,way[v].z-way[i].z),bend=std::remainder(out-in,6.2831853f);
   if(std::abs(bend)>.55f){turn={way[i].along-here,bend,c.edges[way[i+1].edge].name};break;}
  }
  return true;
 }
};
}}
