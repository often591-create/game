// The autopilot of the real city, part of Game like RealDrive.h. On the road it
// follows the streets, to a chosen place or just on and on; in the air it keeps
// its height over hills and towers and circles above the place. The wheel or
// the brake gives the car back at once.
struct Step {float x,y,z,along,half,pace;int edge;bool back;};
bool automatic=false;int goal=-1,arrivals=0,refusals=0,bumps=0;float goalX=0,goalZ=0,toGoal=-1;
// Kept apart from the car, whose state is saved as plain data. After a restart
// the way is simply worked out again.
static inline std::vector<Step> path;size_t at=0;
float progress=0,pilotLane=.99f,pilotSide=0,laneWait=0,behind=0,lost=0,waited=0,pushOn=0,shy=0,letPass=0,spotX=0,spotZ=0,rooted=0,stale=0,record=1e9f,keepSpeed=0,floorAhead=-1e9f;int farEdge=-1,farPoint=0;bool wasFlying=false,circling=false,openEnd=false;
void pilotStart(int spot){
 path.clear();at=0;automatic=true;bumps=impacts;shy=letPass=0;goal=-1;toGoal=-1;pilotLane=.99f;pilotSide=0;laneWait=behind=lost=waited=pushOn=0;floorAhead=-1e9f;circling=false;farEdge=-1;rooted=stale=0;record=1e9f;wasFlying=gliding;keepSpeed=std::max(60.f,body.pace());
 const auto& all=Real::city().places;if(spot>=0&&size_t(spot)<all.size()){goal=spot;goalX=all[size_t(spot)][0];goalZ=all[size_t(spot)][1];}
}
void pilotEnd(){automatic=false;goal=-1;toGoal=-1;path.clear();at=0;climb=0;}
void pave(int e,bool back,int from,int to){ // Points of one edge, in the order they are driven.
 const auto& c=Real::city();const auto& r=c.edges[e];
 for(int i=from;i<=to;i++){const auto p=c.at(r,back?r.count-1-i:i);float s=0;if(!path.empty()){const auto& q=path.back();s=std::hypot(p.x-q.x,p.z-q.z);if(s<.3f&&i<to)continue;s+=q.along;}
  path.push_back({p.x,p.y,p.z,s,r.width*.5f,std::min(33.f,realPace(r)*1.4f),e,back});}
}
// The street point closest to a spot, however far that is.
bool roadNear(float X,float Z,int& e,int& k)const{
 const auto& c=Real::city();float best=1e18f;for(size_t i=0;i<c.edges.size();i++){const auto& r=c.edges[i];if(r.tunnel())continue;for(int j=0;j<r.count;j++){const auto& p=c.at(r,j);const float d=(p.x-X)*(p.x-X)+(p.z-Z)*(p.z-Z);if(d<best){best=d;e=int(i);k=std::min(j,r.count-2);}}}return best<1e17f;
}
// A place away from any street: the last stretch goes over open ground.
void across(){
 const auto& c=Real::city();if(goal<0||path.size()<2)return;const auto from=path.back();const float D=std::hypot(goalX-from.x,goalZ-from.z);if(D<25.f||D>3000.f)return;
 const int n=int(D/8.f)+1;float was=from.y;for(int i=1;i<=n;i++){const float t=float(i)/n,y=c.terrain(from.x+t*(goalX-from.x),from.z+t*(goalZ-from.z));if(y<1.f||(i>2&&std::abs(y-was)>D/n*.36f))return;was=y;}
 for(int i=1;i<=n;i++){const float t=float(i)/n,X=from.x+t*(goalX-from.x),Z=from.z+t*(goalZ-from.z);path.push_back({X,c.terrain(X,Z),Z,path.back().along+D/n,2.f,14.f,from.edge,from.back});}
}
// The shortest way over the streets, as A* finds it. Turning round costs extra.
bool chart(bool wrong=false){ // wrong: also against a one-way street, when nothing else leads out.
 const auto& c=Real::city();path.clear();at=0;openEnd=false;
 int e=-1,k=0;float t=0;if(!c.nearest(x,alt,z,e,k,t,90.f,.4f))return false;
 const auto& r=c.edges[e];const bool against=std::cos(c.heading(e,k)-heading)<0;
 if(goal<0){const bool back=against&&(wrong||!r.oneway());pave(e,back,back?r.count-2-k:k,r.count-1);openEnd=true;return path.size()>1;}
 int g=-1,gk=0;float gt=0;{const float y=c.terrain(goalX,goalZ)+.2f;if(!c.nearest(goalX,y,goalZ,g,gk,gt,220.f,.02f)&&!roadNear(goalX,goalZ,g,gk))return false;}
 const auto& G=c.edges[g];
 if(g==e&&(gk>k||(gk==k&&gt>t))&&!against){pave(e,false,k,std::min(gk+1,r.count-1));return path.size()>1;}
 if(g==e&&(gk<k||(gk==k&&gt<t))&&against&&!r.oneway()){pave(e,true,r.count-2-k,std::min(r.count-1-gk,r.count-1));return path.size()>1;}
 const int gA=c.ids[G.first],gB=c.ids[G.first+G.count-1];
 static thread_local std::vector<float> best;static thread_local std::vector<int> came;best.assign(c.points.size(),1e18f);came.assign(c.points.size(),-1);
 using Item=std::pair<float,int>;std::priority_queue<Item,std::vector<Item>,std::greater<Item>> open;
 auto rest=[&](int n){return std::hypot(c.points[n].x-goalX,c.points[n].z-goalZ);};
 auto span=[&](int from,int to,const Real::Edge& q){float l=0;for(int i=from;i<to;i++)l+=std::hypot(c.at(q,i+1).x-c.at(q,i).x,c.at(q,i+1).z-c.at(q,i).z);return l;};
 {const int n=c.ids[r.first+r.count-1];best[n]=span(k,r.count-1,r)+(against?260.f:0.f);came[n]=2*e;open.push({best[n]+rest(n),n});}
 if(wrong||!r.oneway()){const int n=c.ids[r.first];const float d=span(0,k+1,r)+(against?0.f:260.f);if(d<best[n]){best[n]=d;came[n]=2*e+1;open.push({d+rest(n),n});}}
 int end=-1;
 while(!open.empty()){
  const auto [f,n]=open.top();open.pop();if(f>best[n]+rest(n)+1.f)continue;
  if(n==gA||(n==gB&&(wrong||!G.oneway()))){end=n;break;}
  for(const auto& a:c.arms[n]){const auto& q=c.edges[a.edge];if(!a.out&&q.oneway()&&!wrong)continue;if(came[n]>>1==a.edge&&!wrong)continue;
   const int m=c.ids[a.out?q.first+q.count-1:q.first];const float d=best[n]+realLength(a.edge)*(1.f+.10f*q.kind)*(!a.out&&q.oneway()?9.f:1.f)+(came[n]>>1==a.edge?300.f:4.f);
   if(d<best[m]){best[m]=d;came[m]=2*a.edge+(a.out?0:1);open.push({d+rest(m),m});}}
 }
 if(end<0)return false;
 std::vector<int> legs;for(int n=end;;){const int w=came[n];legs.push_back(w);if(w>>1==e)break;const auto& q=c.edges[w>>1];n=c.ids[w&1?q.first+q.count-1:q.first];if(legs.size()>60000)return false;}
 std::reverse(legs.begin(),legs.end());
 for(size_t i=0;i<legs.size();i++){const int w=legs[i];const auto& q=c.edges[w>>1];const bool b=w&1;pave(w>>1,b,i?0:b?r.count-2-k:k,q.count-1);}
 const bool b=end!=gA;pave(g,b,0,std::min(G.count-1,b?G.count-1-gk:gk+1));return path.size()>1;
}
// Without a place to go it drives on: straight, on the larger street, and not
// into a dead end while there is another way.
bool prolong(){
 const auto& c=Real::city();
 for(int guard=0;guard<200&&path.back().along-path[at].along<420.f;guard++){
  const auto last=path.back();const auto& r=c.edges[last.edge];const int n=c.ids[last.back?r.first:r.first+r.count-1];
  const auto& prev=path[path.size()-2];const float way=std::atan2(last.x-prev.x,last.z-prev.z);Real::Arm pick{-1,true};float best=1e9f;
  for(const auto& a:c.arms[n]){const auto& q=c.edges[a.edge];if(!a.out&&q.oneway()&&a.edge!=last.edge)continue;const bool same=a.edge==last.edge;
   const auto u=c.at(q,a.out?0:q.count-1),v=c.at(q,a.out?1:q.count-2);const float turn=std::abs(rad(std::atan2(v.x-u.x,v.z-u.z)-way));const int m=c.ids[a.out?q.first+q.count-1:q.first];
   float cost=turn+.22f*std::max(0,q.kind-r.kind)+(q.kind==5?1.f:0.f)+(same?9.f:0.f);if(c.arms[m].size()<2)cost+=5.f;if(turn>2.4f)cost+=3.f;
   if(cost<best){best=cost;pick=a;}}
  if(pick.edge<0)return false;pave(pick.edge,!pick.out,0,c.edges[pick.edge].count-1);
  if(at>400){path.erase(path.begin(),path.begin()+at-2);at=2;}
 }
 return true;
}
void pilot(float dt,bool rise,bool sink){
 const auto& c=Real::city();if(!real()||!c.ready){pilotEnd();step(dt,0,false,false,false);return;}
 auto towards=[&](float w,float k){return sat(rad(w-heading)*k,-1.f,1.f);};
 if(gliding){
  wasFlying=true;path.clear();const float v=std::max(20.f,body.pace()),f=std::sin(heading),g=std::cos(heading);
  // The highest thing on the next stretch: hill, or tower to either side.
  if(frame%6==0||floorAhead<-1e8f){float top=-1e9f;for(float d=0;d<std::max(500.f,v*4.5f);d+=16.f)for(float s:{-9.f,0.f,9.f}){const float X=x+f*d+g*s,Z=z+g*d-f*s;top=std::max(top,c.terrain(X,Z)+28.f);for(int b:c.roofs[c.bucket(X,Z)]){const auto& h=c.buildings[b];if(h.top+14.f>top&&c.inside(h,X,Z))top=h.top+14.f;}}floorAhead=top;}
  float want=keepSpeed,w=heading,k=1.4f;const float room=alt-floorAhead;
  if(goal>=0){
   const float dx=goalX-x,dz=goalZ-z,D=std::hypot(dx,dz);toGoal=D;want=std::min(soar(),62.f+std::sqrt(2.f*8.f*std::max(0.f,D-520.f)));
   if(!circling&&D<420.f){circling=true;arrivals++;}if(circling&&D>2500.f)circling=false;
   w=std::atan2(dx,dz);if(circling)w+=1.571f-sat((D-300.f)/260.f,-.9f,.9f);
  }
  if(room<0)want=std::min(want,75.f);
  climb=rise?1:sink?-1:room<0||(goal>=0&&!circling&&alt<c.terrain(x,z)+170.f)?1:0;
  step(dt,towards(w,k),v<want,v>want+25.f&&!rise,false);if(over)pilotEnd();return;
 }
 climb=0;
 // Rooted to one spot, whatever the reason: the driver has to help.
 if(std::hypot(x-spotX,z-spotZ)>8.f){spotX=x;spotZ=z;rooted=0;}else if((rooted+=dt)>32.f){refusals++;pilotEnd();step(dt,0,false,true,false);return;}
 if(airborne){step(dt,0,true,false,false);return;}
 if(wasFlying){wasFlying=false;path.clear();}
 // Far from any street: straight to the closest one, with an eye on the slope.
 if(path.empty()&&!boat()){int e,k;float t;if(!c.nearest(x,alt,z,e,k,t,85.f,.4f)){lost-=dt;if(lost<=0||farEdge<0){lost=2.f;farEdge=-1;if(roadNear(x,z,e,k)){farEdge=e;farPoint=k;}}{const auto& q=c.at(c.edges[std::max(0,farEdge)],farEdge<0?0:farPoint);const float D=std::hypot(q.x-x,q.z-z);stale+=dt;if(D<record-6.f){record=D;stale=0;}}if(farEdge<0||stale>14.f){refusals++;pilotEnd();}else{const auto& p=c.at(c.edges[farEdge],farPoint);step(dt,towards(std::atan2(p.x-x,p.z-z),1.8f),body.pace()<13.f,body.pace()>17.f,false);return;}}}
 // Afloat there are no streets: straight for the place, or on.
 if(boat()&&path.empty()){int e,q;float t;if(!c.nearest(x,alt,z,e,q,t,60.f,1.f)){step(dt,goal>=0?towards(std::atan2(goalX-x,goalZ-z),1.6f):0.f,true,false,false);return;}}
 if(path.empty()){lost-=dt;if(lost<=0){lost=1.5f;if(!chart()&&!chart(true)){path.clear();refusals++;pilotEnd();}else{across();stale=0;progress=0;if(goal>=0&&std::hypot(goalX-path.back().x,goalZ-path.back().z)>400.f){refusals++;pilotEnd();}}}if(path.empty()){step(dt,0,false,body.pace()>1.f,false);return;}}
 if(at+1>=path.size()){path.clear();at=0;step(dt,0,false,false,false);return;}
 // Where it is along the way.
 float off=1e9f;{size_t hit=at;for(size_t i=at;i+1<path.size()&&i<at+14;i++){const auto &a=path[i],&b=path[i+1];const float vx=b.x-a.x,vz=b.z-a.z,t=sat(((x-a.x)*vx+(z-a.z)*vz)/std::max(1e-3f,vx*vx+vz*vz)),d=std::hypot(x-a.x-t*vx,z-a.z-t*vz)+std::abs(a.y-alt)*.5f+.02f*(i-at);if(d<off){off=d;hit=i;}}at=hit;}
 if(off>path[at].half+14.f){lost+=dt;if(lost>14.f||off>130.f||(lost>1.f&&std::abs(path[at].y-alt)>4.f)){path.clear();lost=0;step(dt,0,false,true,false);return;}}else lost=0;
 if(openEnd&&path.back().along-path[at].along<260.f)prolong();
 const auto &a=path[at],&b=path[at+1];const float len=std::max(.1f,b.along-a.along),here=a.along+sat(((x-a.x)*(b.x-a.x)+(z-a.z)*(b.z-a.z))/(len*len))*len,left=path.back().along-here,v=std::max(0.f,body.u);
 // No way forward for most of a minute: that is for the driver to solve.
 if(here>progress+5.f||here<progress-60.f){progress=here;stale=0;}else stale+=dt;if(stale>45.f){refusals++;pilotEnd();step(dt,0,false,true,false);return;}
 toGoal=goal>=0?left:-1.f;
 // Not faster than the bends ahead allow.
 float limit=lost>0?std::min(a.pace,12.f):a.pace;const float reachOut=30.f+v*v/8.f;
 for(size_t i=at+1;i+1<path.size()&&path[i].along-here<reachOut;i++){
  size_t p=i,q=i;while(p>0&&path[i].along-path[p].along<7.f)p--;while(q+1<path.size()&&path[q].along-path[i].along<7.f)q++;if(p==i||q==i)continue;
  const float h0=std::atan2(path[i].x-path[p].x,path[i].z-path[p].z),h1=std::atan2(path[q].x-path[i].x,path[q].z-path[i].z),turn=std::abs(rad(h1-h0)),arc=.5f*(path[q].along-path[p].along);
  const float bend=std::max(4.2f,turn<.02f?99.f:std::sqrt(4.6f*arc/turn)),dist=std::max(0.f,path[i].along-here-5.f);limit=std::min(limit,std::sqrt(std::min(path[i].pace,bend)*std::min(path[i].pace,bend)+2.f*3.6f*dist));
 }
 if(!openEnd||path.back().along-path[at].along<100.f)limit=std::min(limit,std::sqrt(2.f*3.2f*std::max(0.f,left-4.f)));
 // A point ahead on its own lane.
 const float look=5.5f+.55f*v;size_t i=at;while(i+2<path.size()&&path[i+1].along<here+look)i++;
 const auto &p=path[i],&q=path[i+1];const float L=std::max(.1f,q.along-p.along),t=sat((here+look-p.along)/L),ux=(q.x-p.x)/L,uz=(q.z-p.z)/L;
 const auto& road=c.edges[p.edge];float lane=realLane(road,road.oneway()?pilotLane>.9f?.5f:pilotLane:pilotLane);lane=sat(lane,-p.half+1.3f,p.half-1.3f);
 if(impacts!=bumps){bool car=false;for(const auto& o:cars)car|=!o.type&&std::hypot(o.x-x,o.z-z)<6.f&&std::abs(o.y-alt)<3.f;if(car)letPass=letPass>-2.f?1.6f:.9f;else shy=7.f;bumps=impacts;}letPass-=dt;shy-=dt;if(shy>0)lane*=.35f; // It touched something: nearer to the middle for a while.
 pilotSide+=sat(lane-pilotSide,-2.6f*dt,2.6f*dt);
 const float ax=p.x+ux*L*t+uz*pilotSide,az=p.z+uz*L*t-ux*pilotSide,w=std::atan2(ax-x,az-z);
 // Cars ahead on this line.
 float free_=limit;const float cx=std::sin(w),cz=std::cos(w);pushOn-=dt;
 if(ghost==0&&pushOn<=0)for(const auto& o:cars)if(!o.type){const float rx=o.x-x,rz=o.z-z,on=rx*cx+rz*cz,side=std::abs(rx*cz-rz*cx);if(on<1.f||on>30.f+1.4f*v||std::abs(o.y-alt)>3.f||side>2.05f+on*.012f)continue;
  const float with=o.speed*std::cos(o.dir-heading);if(with<-2.f&&side>1.2f)continue;free_=std::min(free_,std::max(0.f,with)+std::max(0.f,on-8.f)*.5f);}
 // And those that will cross it in the next two seconds.
 if(ghost==0&&pushOn<=0)for(const auto& o:cars)if(!o.type&&std::abs(o.y-alt)<3.f&&std::abs(rad(o.dir-heading))>.35f&&o.speed>1.f){const float rx=o.x-x,rz=o.z-z;if(rx*rx+rz*rz>75.f*75.f)continue;const float os=std::sin(o.dir)*o.speed,oc=std::cos(o.dir)*o.speed;
  for(float t:{.3f,.7f,1.1f,1.6f,2.2f}){const float V=std::max(v,4.f),X=rx+os*t-cx*V*t,Z=rz+oc*t-cz*V*t;if(X*X+Z*Z<3.4f*3.4f){free_=std::min(free_,t<1.3f?0.f:v*.45f);break;}}}
 if(letPass>0)free_=0; // Touched by a car: it goes first.
 behind=free_<limit*.72f?behind+dt:std::max(0.f,behind-2.f*dt);laneWait-=dt;
 // Held up behind somebody: the other lane, if there is one.
 const int lanes=std::max(1,int((road.oneway()?2.f:1.f)*p.half/Real::LaneWidth+.35f));
 if(behind>2.2f&&laneWait<=0&&lanes>1){
  const float to=pilotLane>.5f?0.f:.99f,go=realLane(road,to)-pilotSide;bool clear=true;
  if(ghost==0)for(const auto& o:cars)if(!o.type&&std::abs(o.y-alt)<3.f){const float rx=o.x-x,rz=o.z-z,on=rx*ux+rz*uz,side=rx*uz-rz*ux,with=o.speed*std::cos(o.dir-heading);if(std::abs(side-go)<2.6f&&on>-11.f-2.2f*std::max(0.f,with-v)&&on<13.f+2.2f*std::max(0.f,v-with))clear=false;}
  if(clear){pilotLane=to;laneWait=6.f;behind=0;}else laneWait=.6f;}
 waited=v<.8f&&left>8.f?waited+dt:0.f;if(waited>9.f){pushOn=2.5f;waited=0;}
 if(goal>=0&&left<7.f&&v<1.5f){arrivals++;pilotEnd();step(dt,0,false,true,false);return;}
 const float turnTo=rad(w-heading);if(std::abs(turnTo)>1.f)free_=std::min(free_,5.f);
 step(dt,sat(turnTo*(2.3f-.9f*sat(v/30.f)),-1.f,1.f),v<free_-.4f,v>free_+1.6f&&v>.4f,false);
}
