// Part of Game: driving and traffic in the real city (RealCity.h). Included
// inside the struct, because it works on the same car as the rest of the game.

 float alt=0,fall=0,gradeNow=0,tiltNow=0,sinking=0;bool airborne=false;int roadEdge=-1;
 // The car changes by itself: floats and a water jet on the river, wings over
 // a drop. hull and wing go from 0, stowed, to 1, out. The wheels lie flat
 // under the floor for both.
 float surge=0,keyAge=9; // How fast the climbing changes, and how long the same key has been held.
 float sweep=0; // How far the wings of the three-way car are swept back: 0 wide, 1 a delta.
 int keyWas=0; float bubble=0; /* The cavity around the hull, 0 to 1. */ float dry=9; // Seconds since the last wheel was in the water.
 float hull=0,wing=0,airTime=0,clear=0,high=0,bank=0,nose=0;bool gliding=false,throttle=false;int flights=0,climb=0;bool outOfTown=false,roofed=false; // climb: 1 up, -1 down, asked for by the player.
 float fold()const{const float a=std::max(hull,wing);return a*a*(3.f-2.f*a);}
 // A wheel on its way under the floor: point and normal, from its place on
 // the car. hub: across the car, r: the height of the axle.
 static void tuck(float fold,float hub,float r,float& px,float& py,float& nx,float& ny){
  if(fold<=0)return;
  const float s=hub<0?-1.f:1.f,a=fold*1.5f,c=std::cos(a),t=s*std::sin(a),x=px-hub,y=py-r,m=nx;
  px=hub-s*.25f*fold+x*c+y*t;py=r+(.15f-r)*fold+y*c-x*t;nx=m*c+ny*t;ny=ny*c-m*t;
 }
 // How fast in its bubble: 300 km/h for the slowest car, 400 for the fastest.
 float cavityTop()const{return (308.f+92.f*sat((profile().boostedTop-58.f)/(154.f-58.f)))/3.6f;}
 bool boat()const{return real()&&hull>.35f&&soaked&&!airborne;}
 void stow(){sweep=bubble=surge=hull=wing=airTime=clear=bank=nose=0;gliding=false;}
 float settled=9; // Seconds since the wheels came down from a flight.
 float hurdle=0,hurdles[3]={};
 // Times the speed of sound, which falls with height as the air gets colder; 0 on the ground.
 // Main.mach() shows the same figure.
 float mach()const{return gliding?std::abs(body.u)/(20.05f*std::sqrt(288.15f-.0065f*std::clamp(high,0.f,11000.f))):0.f;}
 // The three-way car: 1000 km/h low down, and from 2500 m up more and more, to 2100 at 7000 m, where the air is thin.
 float soar()const{const auto c=profile();if(model==0)return 278.f+305.f*sat((high-2500.f)/4500.f)*std::min(1.05f,parts.reach());return sat(1.75f*parts.reach()*std::max(c.top,c.boostedTop),236.f,278.f);}
 static constexpr float BackHold=.22f,BackTop=13.3f; // Reverse: seconds on the brake before it engages, and its top, just under 50 km/h.
 // Without tyres on the ground the nose turns first and the path follows.
 void craft(float dt,float steer,float thrust,float stop,bool hand,bool gas,bool brake){
  auto& b=body;const bool air=airborne;b.sliding=false;b.side=b.depth=b.swing=b.held=b.calm=0;
  b.input+=sat(steer-b.input,-4.5f*dt,4.5f*dt);
  const float v=std::abs(b.u),was=b.u;
  float rate;
  if(air){
   rate=.80f-.28f*sat((v-20.f)/40.f);
   // The engine pulls towards a cruising speed. Going down gains some of it.
   // In the air every car is faster than any is on the road: 800 to 1000 km/h.
   const float top=soar(),q=v/top;
   if(brake)b.u-=(v>15.f?7.f+.0009f*v*v:0.f)*dt;
   else if(gas)b.u+=(q<1.f?(model==0?30.f+20.f*sat((v-240.f)/60.f):30.f)*(1.f-q*q*q):(top-v)*.5f)*dt;
   else b.u+=(v>45.f?-std::min((v-45.f)*.5f,2.5f+.0005f*v*v):std::min(5.f,(45.f-v)*.3f))*dt; // Left alone the engines keep it going.
   // On the way down it slows by itself, so that it can be set on a street.
   if(climb<0){const float calm=26.f+1.9f*std::max(0.f,clear);if(v>calm)b.u-=std::min((v-calm)*1.4f,48.f)*dt;}
   if(fall<0)b.u-=fall*.16f*dt;
  }else{
   rate=(hand?1.35f:1.f)*sat(v/6.f)*(1.f-.38f*sat((v-8.f)/22.f))*(b.u<-.3f?-1.f:1.f);
   b.u+=sat(thrust,-6.f,8.5f)*dt;
   if(stop>0)b.u-=std::copysign(std::min(v,std::min(stop,5.f)*dt),b.u);
  }
  b.r+=(b.input*rate-b.r)*std::min(1.f,(air?3.2f:2.5f)*dt);
  const float h=b.r*dt,c=std::cos(h),s=std::sin(h),u=b.u*c+b.w*s,w=b.w*c-b.u*s;
  const float kept=w*std::exp(-(air?2.8f:.6f)*dt);
  b.w=kept;b.u=air?std::copysign(std::sqrt(u*u+.92f*(w*w-kept*kept)),u):u;
  b.ax=(b.u-was)/std::max(dt,1e-4f);b.ay=b.r*b.u;b.lock=b.input*.34f;b.slipFront=b.slipRear=b.spinning=0;
 }

 void realPlace(float X,float Z,float face){
  const auto& c=Real::city();
  sx=X;sz=Z;x=X;z=Z;alt=c.ready?c.terrain(X,Z)+.2f:0.f;loose=true;rolling=false;
  int e=-1,k=0;float t=0;
  if(c.ready&&c.nearest(X,alt,Z,e,k,t,220.f,.02f)){
   const auto p=c.along(e,k,t);float a=c.heading(e,k);
   if(!c.edges[e].oneway()&&std::cos(a-face)<0)a=rad(a+RoadPi);
   const float side=realLane(c.edges[e],c.edges[e].oneway()?.5f:.99f);
   sx=p.x+std::cos(a)*side;sz=p.z-std::sin(a)*side;x=float(sx);z=float(sz);alt=p.y+.1f;track=angle=heading=a;offset=side;roadEdge=e;
  }
  alt=std::max(alt,-.38f);fall=0;airborne=false;sinking=0;stow();speed=0;junction=-1;distanceToCrossing=-1;
  density(true,true);
 }
 // Exactly here, on whatever ground there is.
 void realStand(float X,float Z,float face){sx=X;sz=Z;x=X;z=Z;heading=angle=track=face;alt=std::max(-.38f,Real::city().terrain(X,Z)+.1f);density(true,true);}
 float helpX=1e9f,helpZ=0,helpAt=-99;
 void realRescue(){
  const auto& c=Real::city();int e=-1,k=0;float t=0;
  // Stuck at the same spot again: a proper street this time.
  const bool again=std::hypot(x-helpX,z-helpZ)<25.f&&clock-helpAt<40.f;
  if(again){
   float best=400.f;
   for(size_t i=0;i<c.edges.size();i++)if(c.edges[i].kind<=4&&!c.edges[i].tunnel()&&c.edges[i].count>4){
    const int m=c.edges[i].count/2;const auto& p=c.at(c.edges[i],m);const float d=std::hypot(p.x-x,p.z-z);if(d>12.f&&d<best){best=d;e=int(i);k=m-1;t=.5f;}}
  }
  helpX=x;helpZ=z;helpAt=clock;
  if(e<0&&!c.nearest(x,alt,z,e,k,t,400.f))return;
  const auto p=c.along(e,k,t);float a=c.heading(e,k);if(!c.edges[e].oneway()&&std::cos(a-heading)<0)a=rad(a+RoadPi);
  const float side=realLane(c.edges[e],c.edges[e].oneway()?.5f:.99f);
  sx=p.x+std::cos(a)*side;sz=p.z-std::sin(a)*side;x=float(sx);z=float(sz);alt=p.y+.1f;heading=angle=track=a;
  body.u=1.5f;body.w=body.r=0;fall=0;airborne=false;sinking=0;stow();backing=retry=pinned=0;attempts=0;rescued++;
 }
 // A new piece of the world has taken the place of the old one. The frame may
 // have moved: everything that stands somewhere moves by (dx,dy,dz), and what
 // pointed at a street looks for it again.
 void realMoved(float dx,float dy,float dz){
  const auto& c=Real::city();
  if(dx!=0||dy!=0||dz!=0){
   sx+=dx;sz+=dz;x=float(sx);z=float(sz);alt+=dy;helpX+=dx;helpZ+=dz;
   for(auto& e:cars)if(e.type>=0){e.x+=dx;e.y+=dy;e.z+=dz;}
   for(auto& b:breaches)b.age=1e4f;broke=0;felled=0;
  }
  int e=-1,k=0;float t=0;roadEdge=c.nearest(x,alt,z,e,k,t,60.f)?e:-1;
  alt=std::max(alt,c.terrain(x,z)-.3f);
  for(int i=0;i<slots;i++){
   auto& q=cars[i];if(q.type!=0)continue;
   int edge=-1;if(!c.nearest(q.x,q.y,q.z,edge,k,t,8.f)){realSpawn(q,150.f,270.f);continue;}
   const auto& r=c.edges[edge];const float a=c.heading(edge,k);q.edge=edge;q.back=!r.oneway()&&std::cos(a-q.dir)<0;
   float run=0;for(int j=0;j<k;j++)run+=std::hypot(c.at(r,j+1).x-c.at(r,j).x,c.at(r,j+1).z-c.at(r,j).z);
   run+=t*std::hypot(c.at(r,k+1).x-c.at(r,k).x,c.at(r,k+1).z-c.at(r,k).z);q.along=q.back?realLength(edge)-run:run;
  }
  if(automatic){ // The same errand on the new map, at the height that was chosen.
   const int to=goal;const float X=goalX+dx,Z=goalZ+dz,high_=cruiseHigh;const bool round=circling;pilotStart(to);if(to==Guided)pilotTo(X,Z);cruiseHigh=high_;circling=round&&goal>=0;}
  aroundWait=0;
 }
 // What the display tells about this spot.
struct Around {int street=-1,under=0,over=0;};Around around;float aroundWait=0;
void realLook(){
 const auto& c=Real::city();around={};float best=1e9f;std::vector<float> levels;
 for(const auto& s:c.segs[c.bucket(x,z)]){
  const auto& e=c.edges[s.edge];const auto& a=c.at(e,s.k);const auto& b=c.at(e,s.k+1);const float vx=b.x-a.x,vz=b.z-a.z,t=sat(((x-a.x)*vx+(z-a.z)*vz)/std::max(1e-4f,vx*vx+vz*vz));
  const float d=std::hypot(x-a.x-t*vx,z-a.z-t*vz)-e.width*.5f,h=a.y+t*(b.y-a.y)-alt;
  if(std::abs(h)<2.5f&&d<9.f&&!c.names[e.name].empty()&&d<best){best=d;around.street=e.name;}
  if(d<6.f&&std::abs(h)>3.5f)levels.push_back(h);
 }
 std::sort(levels.begin(),levels.end());float last=-1e9f;for(float h:levels)if(h>last+3.f){last=h;(h<0?around.under:around.over)++;}
}
void realStep(float dt,float steer,float asked,bool gas,bool brake){
  const auto& c=Real::city();if(!c.ready)return;throttle=gas;
 if((aroundWait-=dt)<=0){aroundWait=.25f;realLook();}
  float f=std::sin(heading),g=std::cos(heading);
  // What the four wheels stand on.
  auto wheels=[&](double X,double Z,float& mean,float& grade,float& tilt){
   float h[4];bool onRoad=false;soaked=false;
   for(int k=0;k<4;k++){
    const float i=k<2?1.32f:-1.32f,j=k&1?.80f:-.80f;
    const auto q=c.ground(float(X)+f*i+g*j,float(Z)+g*i-f*j,alt+.25f);h[k]=q.edge<0?std::max(q.y,afloat(q.y)):q.y;onRoad|=q.edge>=0;soaked|=q.wet;
   }
   mean=.25f*(h[0]+h[1]+h[2]+h[3]);grade=(h[0]+h[1]-h[2]-h[3])/5.28f;tilt=(h[1]+h[3]-h[0]-h[2])/3.2f;return onRoad;
  };
  if(!airborne){
   // The hill pulls. A car standing on its brakes stays,
   const float pull=9.81f*gradeNow/std::sqrt(1.f+gradeNow*gradeNow);
   // unless the pedal is held long enough to have selected reverse.
   if(!(body.pace()<.5f&&!gas&&!(brake&&brakeTime>=BackHold)))body.u-=sat(pull,-4.5f,4.5f)*dt;
   else body.u=body.w=0;
   if(body.pace()>1.f)body.w-=sat(9.81f*tiltNow,-2.5f,2.5f)*dt;
  }
  const float vX=body.u*f+body.w*g,vZ=body.u*g-body.w*f;
  double X=sx+vX*dt,Z=sz+vZ*dt;scraping=false;bool touching=false;
  for(int round=0;round<2;round++){
   float mx=0,mz=0;
   for(int i=-1;i<=1;i++){
    const float px=float(X)+f*1.22f*i,pz=float(Z)+g*1.22f*i;
    for(const auto& w:c.walls[c.bucket(px,pz)]){
     if(w.low>alt+1.f||w.high<alt+.30f)continue;
     const float ux=w.x1-w.x0,uz=w.z1-w.z0,t=sat(((px+mx-w.x0)*ux+(pz+mz-w.z0)*uz)/std::max(1e-4f,ux*ux+uz*uz));
     float nx=px+mx-w.x0-t*ux,nz=pz+mz-w.z0-t*uz;const float d=std::hypot(nx,nz);
     if(d>=.98f)continue;
     if(d<1e-3f){nx=-f;nz=-g;}else{nx/=d;nz/=d;}
     mx+=nx*(.98f-d);mz+=nz*(.98f-d);touching=true;
     const float into=-((body.u*f+body.w*g)*nx+(body.u*g-body.w*f)*nz);
     if(into>0){
      const float ax=body.u*f+body.w*g+nx*into*1.06f,az=body.u*g-body.w*f+nz*into*1.06f,rub=1.f-.10f*std::min(1.f,into/8.f);
      body.u=(ax*f+az*g)*rub;body.w=(ax*g-az*f)*rub*.7f;
      const float side=nx*g-nz*f;body.r=body.r*.5f+sat(side*1.22f*i*into*.10f,-1.1f,1.1f);
      // Along a railing the nose is brought parallel, so one can drive on.
      if(std::abs(side)>.55f&&body.pace()>1.f)heading=rad(heading+sat(-(nx*f+nz*g)*side*-1.f*2.2f,-1.6f,1.6f)*dt);
      escape=side<0?-1.f:side>0?1.f:escape;
      if(into>6.5f&&w.high-alt>2.4f&&w.low<alt+.6f){const float L=std::max(.01f,std::hypot(ux,uz));Face q;q.any=true;q.x=w.x0+t*ux+.0f;q.z=w.z0+t*uz;q.nx=nx;q.nz=nz;q.low=w.low;q.high=w.high;const bool same=nz*ux-nx*uz>0;q.left=same?t*L:(1-t)*L;q.right=same?(1-t)*L:t*L;if(std::abs(nx*ux+nz*uz)<.03f*L)ram(q,into);}
      if(into>1.8f){touchX=px;touchZ=pz;knock(into,-nx,-nz,true,false,std::abs(side)>.55f?Corner:Thing{});}else if(body.pace()>4.f)scraping=true;
     }
    }
   }
   // The flank of a street that lies higher: as solid as a wall.
   for(int i=-1;i<=1;i++){
    float nx,nz,deep;if(!c.ledge(float(X)+mx+f*1.22f*i,float(Z)+mz+g*1.22f*i,alt,.98f,nx,nz,deep))continue;
    mx+=nx*deep;mz+=nz*deep;touching=true;
    const float into=-((body.u*f+body.w*g)*nx+(body.u*g-body.w*f)*nz);if(into<=0)continue;
    const float ax=body.u*f+body.w*g+nx*into*1.06f,az=body.u*g-body.w*f+nz*into*1.06f,rub=1.f-.10f*std::min(1.f,into/8.f),side=nx*g-nz*f;
    body.u=(ax*f+az*g)*rub;body.w=(ax*g-az*f)*rub*.7f;body.r=body.r*.5f+sat(side*1.22f*i*into*.10f,-1.1f,1.1f);
    if(std::abs(side)>.55f&&body.pace()>1.f)heading=rad(heading+sat((nx*f+nz*g)*side*2.2f,-1.6f,1.6f)*dt);
    escape=side<0?-1.f:side>0?1.f:escape;
    if(into>1.8f&&dry>1.5f)knock(into,-nx,-nz,true,false,std::abs(side)>.55f?Corner:Thing{});else if(body.pace()>4.f)scraping=true;
   }
   X+=mx;Z+=mz;if(mx==0&&mz==0)break;
  }
  f=std::sin(heading);g=std::cos(heading);
  // The map ends, the land does not: hills and water go on, see City::beyond.
  // Nothing ever takes the wheel out of the player's hands there.
  outOfTown=c.outside(float(X),float(Z));
  // Deep in a tunnel it neither rains nor stands water.
  {const auto q=c.ground(float(X),float(Z),alt+.25f);roofed=q.edge>=0&&c.edges[q.edge].tunnel()&&c.terrain(float(X),float(Z))>q.y+4.f;}
  constexpr float Land=18000.f; // So far that numbers stay exact.
  X=std::clamp(X,double(c.x0-Land),double(c.X1()+Land));Z=std::clamp(Z,double(c.z0-Land),double(c.Z1()+Land));
  float mean,grade,tilt;const bool onRoad=wheels(X,Z,mean,grade,tilt);
  // Skimming the water into its bank is a landing.
  if(gliding&&dry<1.5f&&mean-alt>.7f&&mean-alt<3.f){gliding=airborne=false;fall=surge=airTime=clear=0;settled=0;}
  if(gliding&&mean-alt>.7f){
   // Into a hillside: as solid as a house.
   if(body.pace()>3.f)knock(std::min(12.f,body.pace()*.5f),f,g);
   X=sx;Z=sz;body.u*=-.18f;body.w=0;fall=std::max(fall,0.f);touching=true;wheels(X,Z,mean,grade,tilt);
  }
  // Out of the water a bank is no wall and no crash: the car slows down and
  // climbs it, as steep as it may be, at a height per second the eye can follow.
  dry=soaked?0.f:std::min(9.f,dry+dt);
  const bool landing=!airborne&&!gliding&&dry<1.5f;
  if(landing&&mean-alt>6.5f*dt){
   const double wasX=X-sx,wasZ=Z-sz;float part=1;
   for(int k=0;k<5&&mean-alt>6.5f*dt;k++){part*=.55f;X=sx+wasX*part;Z=sz+wasZ*part;wheels(X,Z,mean,grade,tilt);}
   if(body.pace()>4.f){const float ease=std::max(part,1.f-9.f*dt);body.u*=ease;body.w*=ease;}
   if(mean-alt>.42f&&mean-alt<3.f)mean=alt+6.5f*dt; // A kerb or a quay: up it all the same.
   dry=std::min(dry,.5f);
  }
  if(!airborne&&mean-alt>.42f&&body.pace()*dt<.6f){
   // A bank too steep to climb is as good as a wall.
   if(body.pace()>3.f&&!landing)knock(body.pace()*.7f,f,g);
   X=sx;Z=sz;body.u*=landing?0.f:-.12f;body.w=0;touching=true;wheels(X,Z,mean,grade,tilt);
  }
  if(airborne){
   airTime+=dt;clear=alt-mean;
   // A hop is a hop. With room under the car and time to fall, it flies.
   if(!gliding&&airTime>.22f&&clear>(climb<0?6.f:settled<4.f&&climb<=0?4.f:1.5f)&&body.pace()>7.f){gliding=true;flights++;airTime=.22f;}
   if(gliding){
    const float v=std::abs(body.u),carry=sat((v-8.f)/12.f)*sat((airTime-.22f)/.45f);
    high=alt-std::max(c.terrain(float(X),float(Z)),-.38f);
    // It holds its height. Up and down have keys of their own.
    // There is no ceiling. The higher it is, the faster it climbs and comes down.
    const float swift=std::min(32.f*(1.f+1.2f*sat((high-120.f)/500.f)+.012f*std::max(0.f,v-55.f)),14.f+.72f*v)*(model==0?1.35f:1.f);
    // How steeply it has to rise to clear the ground on the way, by this much.
    auto rise=[&](float room){float most=0;for(float t:{.2f,.4f,.7f,1.1f,1.6f,2.2f}){if(v<70.f&&t>1.2f)break;const float over=c.terrain(float(X)+f*v*t,float(Z)+g*v*t)+room-alt;most=std::max(most,over*1.4f/std::max(.35f,t));}// Too fast to steer around a tower one sees late: it goes over instead.
     if(v>100.f){if(frame%4==0||hurdle<0){hurdle=0;const float side=float(frame/4%3-1)*3.f;for(float d=8;d<v*2.3f;d+=13.f){const float px=float(X)+f*d+g*side,pz=float(Z)+g*d-f*side;for(int b:c.roofs[c.bucket(px,pz)]){const auto& h=c.buildings[b];if(h.top>alt-3.f&&h.base<alt+8.f&&c.inside(h,px,pz))hurdle=std::max(hurdle,(h.top+5.f-alt)*1.35f/std::max(.3f,d/v-.25f));}}hurdles[frame/4%3]=hurdle;}most=std::max({most,hurdles[0],hurdles[1],hurdles[2]});}
     else hurdles[0]=hurdles[1]=hurdles[2]=0;
     return std::min(most,std::max(13.f,(v>100.f?.95f:.7f)*v));};
    float need=0;
    // Low down the key for up asks for less than high up.
    float want=climb>0?swift*((model==0?.62f:.45f)+(model==0?.38f:.55f)*sat((clear-10.f)/80.f))*sat((v-9.f)/9.f):climb<0?-swift:brake?-5.f:0.f;
    // Going down it flares: slower the nearer the ground, and never into a slope.
    if(climb<0){want=std::max(want,-2.6f-1.5f*std::max(0.f,clear));
     // Close to the ground it comes down along it, up hill and down, instead of
     // being pushed up by every rise ahead. Higher up it looks further.
     if(clear<30.f){
      const auto below=[&](float t){return std::max(-.38f,c.ground(float(X)+f*v*t,float(Z)+g*v*t,alt+.25f).y);};
      const float slope=sat((below(.30f)-below(.0f))/.30f,-.45f*v,.45f*v);want=slope-(1.6f+1.15f*std::max(0.f,clear));need=slope>0?slope:0.f;
     }else{need=rise(.8f);if(need>0)want=std::max(want,need);}}
    // Rising ground ahead: up in time, as long as the engine pulls.
    if(climb>=0){need=rise(5.f);if(need>0)want=std::max(want,need);}
    // A street overhead: it passes below.
    float lid=c.overhead(float(X),float(Z),alt);for(float t:{.15f,.35f,.6f})lid=std::min(lid,c.overhead(float(X)+f*v*t,float(Z)+g*v*t,alt));lid-=2.1f+alt;
    if(lid<8.f)want=std::min(want,lid*1.6f);if(lid<.3f&&fall>0)fall*=std::exp(-14.f*dt);
    if(!(climb<0&&clear<30.f))want=std::max(want,-(1.3f+clear*.85f)); // It rounds out above the ground.
    float pull=(want-fall)*(need>8.f?v>100.f?9.f:5.5f:climb?3.f:3.4f);
    // A key just pressed or let go eases in, so that there is no jump. After a
    // second or so the limit is gone. Ground in the way is answered at once.
    if(climb!=keyWas){keyWas=climb;keyAge=0;}keyAge+=dt;
    if(keyAge<1.2f&&need<=0&&lid>=8.f&&!(pull>0&&fall<0&&(climb<0||clear<-fall*2.5f))){
     const bool ease=pull*fall<0;const float more=400.f*sat((keyAge-.5f)/.7f);
     const float most=more+(ease?400.f:14.f+.2f*sat(clear,0.f,200.f)),jerk=(more*4.f+(ease?80.f+10.f*std::abs(fall):45.f))*dt;
     // Only building up is slowed down; easing off is followed at once.
     if(pull*surge<0)surge=0;
     const float ask=sat(pull,-most,most);surge=std::abs(ask)<std::abs(surge)?ask:surge+sat(ask-surge,-jerk,jerk);
    }else surge=pull;
    fall+=surge*carry*dt-9.81f*(1.f-carry)*dt;
   }else{fall-=9.81f*dt;surge=0;}
   alt+=fall*dt;
   if(alt<=mean){
    // What counts is how fast the car meets the road, not how fast it sinks:
    // down a hill the road sinks too, and the wheels go on along it.
    const float along=sat(grade*body.u,-24.f,24.f),meet=along-fall;
    if(meet>2.f){hops++;hop=std::min(1.f,meet/9.f);}
    if(soaked&&fall<-(gliding?6.f:2.f)){body.u*=.45f;}
    else if(meet>(gliding?17.f:9.f)&&(gliding||dry>1.5f))knock(std::min(12.f,meet*.6f),0,0);
    if(gliding)settled=0;
    alt=mean;airborne=gliding=false;airTime=clear=0;fall=along;
   }
  }else{
   airTime=clear=0;
   const float free_=alt+fall*dt-4.905f*dt*dt;settled+=dt;
   // Just landed, it stays down: the wheels keep to every crest and dip until
   // the speed is off, or the player asks for height.
   const bool stick=settled<4.f&&climb<=0&&alt-mean<1.1f&&alt-mean>-.6f;if(climb>0)settled=9;
   if(stick&&!gas)body.u-=std::copysign(std::min(std::abs(body.u),(brake?6.f:11.f)*sat((std::abs(body.u)-14.f)/8.f)*dt),body.u);
   if(stick){fall=sat((mean-alt)/dt,-24.f,24.f)*.25f+.75f*fall;alt=mean;}else
   // Over a crest the road can fall away faster than the car does.
   if(mean<free_-.012f&&body.pace()>7.f&&alt-mean>.004f&&fall>-20.f&&fall-(mean-alt)/dt>1.5f){airborne=true;fall-=9.81f*dt;alt+=fall*dt;}
   else if(alt-mean>.30f){airborne=true;fall=std::min(0.f,fall);}
   else{
    if(std::abs(mean-raised)>.05f&&std::abs((mean-alt)-gradeNow*body.u*dt)>.03f){hops++;hop=std::min(1.f,.2f+body.pace()/50.f);}
    fall=sat((mean-alt)/dt,-24.f,24.f)*.25f+.75f*fall;alt=mean;
   }
  }
  raised=mean;gradeNow=airborne?gradeNow:dry<1.5f?gradeNow+sat(grade-gradeNow,-5.f*dt,5.f*dt):grade;tiltNow=airborne?0.f:dry<1.5f?tiltNow+sat(tilt-tiltNow,-5.f*dt,5.f*dt):tilt;
  dirt+=((onRoad||airborne||c.covered(float(X),float(Z))!=1?0.f:1.f)-dirt)*std::min(1.f,dt*6.f);
  if(dirt>.01f)body.u-=std::copysign(std::min(std::abs(body.u),std::min(8.5f,.0021f*body.u*body.u)*dirt*dt),body.u);
  // Out in the world water lies at the height of the land.
  const bool wetted=soaked&&(c.open?!airborne:alt<.2f);
  if(wetted){// It floats and drives on like a boat, until the driver finds a way ashore.
   sinking+=dt;
   // On its floats it planes; without them it wallows.
   const float drag=.42f+(.11f-.42f)*hull,more=.018f+(.0105f-.018f)*hull;
   // Supercavitation: a disc at the bow and gas blown out behind it part the water, so that
   // the hull runs in a bubble and only the disc is still wet. It closes around the car from
   // some 75 km/h on with the throttle held, and then 300 to 400 km/h are left to the engine.
   const float v=std::abs(body.u),form=gas&&!brake&&hull>.9f&&body.u>14.f&&std::abs(steer)<.55f?1.f:0.f; // For going straight: a hard turn lets it fall in, and the hull grips again.
   bubble+=sat(form-bubble,-dt/(std::abs(steer)<.55f?2.2f:.45f),dt/2.4f);if(gas&&!brake&&body.u<25.f)body.u+=5.f*hull*(1.f-std::max(0.f,body.u)/25.f)*dt; // The pump jet alone: 80 to 100 km/h, and nimble.
   const float full=cavityTop();if(bubble>0&&gas&&!brake&&body.u<full)body.u+=26.f*bubble*bubble*(1.f-std::pow(body.u/full,9.f))*dt;
   // Held back by the water, less the drier it runs. When the bubble falls in, it is a hard
   // brake and not a wall.
   const float wet=(drag+more*v)*v,slow=wet+((body.u>full?30.f:.4f)-wet)*std::min(1.f,bubble*1.15f);
   body.u-=std::copysign(std::min(v,std::min(v>34.f?15.f+.35f*hull*(v-34.f)*(1.f-bubble):1e3f,std::max(.3f,slow))*dt),body.u);
   body.w*=std::exp(-(1.5f-.5f*hull+1.6f*bubble)*dt);}else{sinking=0;bubble=std::max(0.f,bubble-dt*2.f);}
  {// Both fold away in time for the wheels to stand on.
   const bool low=airborne&&clear<2.4f&&fall<0;
   const float swim=(wetted&&sinking>.12f)||(gliding&&soaked&&clear<4.f)?1.f:0.f,fly=gliding&&!low?1.f:0.f;
   hull=advance(hull,swim,dt/.6f);wing=advance(wing,fly,dt/(fly>0?.5f:.55f));sweep=advance(sweep,gliding?sat((std::abs(body.u)-205.f)/125.f):0.f,dt/1.2f);
   const float v=std::abs(body.u),turn=body.r*v;
   const float toBank=gliding?sat(turn*.034f,-.62f,.62f):hull>0?sat(turn*.012f,-.13f,.13f)*hull+.012f*hull*std::sin(clock*1.7f):0.f;
   const float toNose=gliding?sat(std::atan2(fall,std::max(8.f,v))*1.15f+.03f,-.38f,.36f):hull*(sat(v*.0062f,0.f,.085f)+.011f*std::sin(clock*2.3f+1.f));
   bank+=(toBank-bank)*std::min(1.f,dt*(airborne?4.f:7.f));nose+=(toNose-nose)*std::min(1.f,dt*(airborne?3.2f:6.f));
   if(!gliding&&hull<=0&&!airborne&&std::abs(bank)+std::abs(nose)<.002f)bank=nose=0;
  }
  // The map is drawn twice as wide as the land is, for the streets to be wide enough. Well
  // above the roofs the way is made up for that, so that the speed on show is true to it.
  {const float pace=std::max(1.f,body.pace()),free_=gliding?1.f+(Real::Wide-1.f)*sat((clear-250.f)/450.f):1.f;
   stretch+=sat(std::max(1.f,std::min(free_,ahead()/(2.5f*pace)))-stretch,-1.2f*dt,.35f*dt);
   if(stretch>1.f){X+=(X-sx)*(stretch-1.f);Z+=(Z-sz)*(stretch-1.f);}}
  sx=X;sz=Z;x=float(sx);z=float(sz);angle=heading;
  // Held against something with the throttle: back out, as elsewhere.
  if(gas&&!brake&&backing<=0){
   pinned=pushing>0?0.f:body.pace()<.8f?pinned+dt:std::max(0.f,pinned-dt*2.f);
   if(pinned>(armed?5.f:.65f)){
    const bool again=retry>0;
    if(again)escape=-escape;else if(std::abs(asked)>.25f)escape=std::copysign(1.f,asked);
    backing=again?1.7f:1.05f;retry=6.f;pinned=0;attempts=again?attempts+1:0;
    if(attempts>=3)realRescue();
   }
  }
  speed=body.u;(void)touching;(void)steer;
  if(frame%4==0||roadEdge<0){
   int e=-1,k=0;float t=0;
   if(c.nearest(x,alt,z,e,k,t)){
    const auto p=c.along(e,k,t);float a=c.heading(e,k);if(std::cos(a-heading)<0)a=rad(a+RoadPi);
    track=a;offset=(x-p.x)*std::cos(a)-(z-p.z)*std::sin(a);roadEdge=e;
   }
  }
  const float slip=std::abs(body.angle()),pace=body.pace();
  if(slip>.20f&&pace>9.f&&!scraping&&impact<=0&&!airborne&&hull<.2f){driftTime+=dt;driftGap=0;driftScore+=dt*pace*std::min(slip,.8f)*11.f;}
  else if(driftTime>0){driftGap+=dt;if(driftGap>.55f){if(driftTime>.55f&&cruise)nearMiss.slide(driftScore);driftTime=driftScore=driftGap=0;}}
  impact=std::max(0.f,impact-dt);
 }
 // --- traffic on the real streets
 static float realPace(const Real::Edge& e){constexpr float v[]={23.f,18.5f,16.f,13.f,10.f,6.5f};return v[std::min<int>(5,e.kind)]*(e.link()?.7f:1.f);}
 float realLane(const Real::Edge& e,float lane)const{
  // Metres right of the middle, looking the way the car goes. Where they keep to
  // the left it is the same, mirrored.
  const float half=e.width*.5f,hand=Real::city().left?-1.f:1.f;
  if(e.oneway()){const int n=std::max(1,int(e.width/Real::LaneWidth+.35f));const float w=e.width/n;return hand*(-half+w*(.5f+std::floor(sat(lane)*(n-.01f))));}
  const int n=std::max(1,int(half/Real::LaneWidth+.35f));const float w=half/n;return hand*w*(.5f+std::floor(sat(lane)*(n-.01f)));
 }
 void realPut(Entity& e){
  const auto& c=Real::city();const auto& r=c.edges[e.edge];
  float s=e.back?1e9f:0.f;(void)s;
  // Walk to the point along the road, in the car's own direction.
  float left=e.along;int k=e.back?r.count-2:0;Real::P3 a,b;float l=1;
  for(;;){a=c.at(r,e.back?k+1:k);b=c.at(r,e.back?k:k+1);l=std::max(.01f,std::hypot(b.x-a.x,b.z-a.z));
   if(left<=l||(e.back?k==0:k==r.count-2))break;left-=l;k+=e.back?-1:1;}
  const float t=sat(left/l),dir=std::atan2(b.x-a.x,b.z-a.z);
  e.home=e.wreck>0?e.home:dir;
  if(e.type!=0||e.hp==0){e.dir=dir;e.hp=1;}
  e.dir=rad(e.dir+sat(rad(dir-e.dir),-.09f,.09f));
  const float w=e.lane;
  e.x=a.x+t*(b.x-a.x)+std::cos(e.dir)*w;e.z=a.z+t*(b.z-a.z)-std::sin(e.dir)*w;
  e.y=a.y+t*(b.y-a.y);e.grade=(b.y-a.y)/l;
 }
 float realLength(int edge)const{const auto& c=Real::city();const auto& r=c.edges[edge];float l=0;for(int k=0;k+1<r.count;k++)l+=std::hypot(c.at(r,k+1).x-c.at(r,k).x,c.at(r,k+1).z-c.at(r,k).z);return l;}
 bool realSpawn(Entity& e,float near,float far){
  const auto& c=Real::city();
  for(int tries=0;tries<40;tries++){
   const float a=rng.next()*6.2831853f,d=near+(far-near)*rng.next();const float X=x+std::sin(a)*d,Z=z+std::cos(a)*d;
   if(X<c.x0+60||Z<c.z0+60||X>c.X1()-60||Z>c.Z1()-60)continue;
   const auto& bucket=c.segs[c.bucket(X,Z)];if(bucket.empty())continue;
   const auto s=bucket[size_t(rng.next()*bucket.size())%bucket.size()];const auto& r=c.edges[s.edge];
   if(r.kind==5&&rng.next()<.8f)continue;
   Entity n;n.type=0;n.edge=s.edge;n.back=!r.oneway()&&rng.next()<.5f;n.pace=.82f+.36f*rng.next();n.target=rng.next();
   const auto p=c.at(r,s.k);float run=0;for(int k=0;k<s.k;k++)run+=std::hypot(c.at(r,k+1).x-c.at(r,k).x,c.at(r,k+1).z-c.at(r,k).z);
   n.along=n.back?realLength(s.edge)-run:run;n.lane=realLane(r,n.target);n.lane=yieldLane(n);n.speed=realPace(r)*n.pace;(void)p;
   realPut(n);
   if(std::hypot(n.x-x,n.z-z)<near*.8f)continue;
   bool clear=true;for(int i=0;i<slots;i++)if(&cars[i]!=&e&&!cars[i].type&&std::abs(cars[i].y-n.y)<3&&std::hypot(cars[i].x-n.x,cars[i].z-n.z)<9)clear=false;
   if(!clear)continue;
   e=n;return true;
  }
  e=Entity{};return false;
 }
 void realDensity(int demand,bool rebuild){
  if(!Real::city().ready)return;
  if(rebuild){for(auto& e:cars)e=Entity{};slots=0;}
  while(slots<demand){auto& e=cars[slots++];realSpawn(e,rebuild?22.f:150.f,rebuild?230.f:270.f);if(!rebuild)break;}
  if(slots>demand){int cut=-1;float far=0;for(int i=0;i<slots;i++){const float d=cars[i].type?1e6f:std::hypot(cars[i].x-x,cars[i].z-z);if(d>far){far=d;cut=i;}}
   if(cut>=0&&far>120.f){--slots;cars[cut]=cars[slots];cars[slots]=Entity{};}}
 }
 float barren=0;
 void realTraffic(float dt){
  const auto& c=Real::city();if(!c.ready)return;
  if(gliding&&high>1200.f)return; // A car is a pixel from there: it need neither drive nor be looked for.
  // Where no street lies around, not every free place looks for one at every step.
  barren=std::max(0.f,barren-dt);
  auto spawn_=[&](Entity& e){if(barren>0)e=Entity{};else if(!realSpawn(e,150.f,270.f))barren=.4f;};
  if(frame%30==0)density(false);
  for(int i=0;i<slots;i++){
   auto& e=cars[i];
   const float dx=e.x-x,dz=e.z-z,far=dx*dx+dz*dz;
   if(e.type!=0||e.edge<0||far>84100.f){spawn_(e);continue;}
   if(cleared(e,dt)){spawn_(e);continue;}
   if(e.wreck>0){
    wrecked(e,dt);
    if(e.wreck<=0){
     // Back to its road, from where it came to rest.
     int k=0,edge=e.edge;float t=0;
     if(c.nearest(e.x,e.y,e.z,edge,k,t,30.f)){
      const auto& r=c.edges[edge];e.edge=edge;const float a=c.heading(edge,k);e.back=!r.oneway()&&std::cos(a-e.home)<0;
      float run=0;for(int q=0;q<k;q++)run+=std::hypot(c.at(r,q+1).x-c.at(r,q).x,c.at(r,q+1).z-c.at(r,q).z);
      run+=t*std::hypot(c.at(r,k+1).x-c.at(r,k).x,c.at(r,k+1).z-c.at(r,k).z);e.along=e.back?realLength(edge)-run:run;
      const auto p=c.along(edge,k,t);const float h=e.back?rad(a+RoadPi):a;e.lane=(e.x-p.x)*std::cos(h)-(e.z-p.z)*std::sin(h);
     }
    }
    if(far<30.f&&std::abs(e.y-alt)<2.f)collide(e);
    continue;
   }
   if((frame+i)%6==0){
    // Look ahead for whatever is in the way: cars, and the player.
    const float u=std::sin(e.dir),v=std::cos(e.dir);float limit=realPace(c.edges[e.edge])*e.pace;
    auto see=[&](float X,float Y,float Z,float sp,float dir,bool player){
     const float rx=X-e.x,rz=Z-e.z,on=rx*u+rz*v,side=std::abs(rx*v-rz*u);
     if(on<.5f||on>38.f||std::abs(Y-e.y)>3.f||side>(player?1.9f:1.7f)+on*.02f)return;
     const float with=sp*std::cos(dir-e.dir);if(with<-2.f&&side>1.3f)return;
     limit=std::min(limit,std::max(0.f,with)+std::max(0.f,on-7.2f)*.55f);
    };
    for(int j=0;j<slots;j++)if(j!=i&&!cars[j].type)see(cars[j].x,cars[j].y,cars[j].z,cars[j].speed,cars[j].dir,false);
    if(!ghost)see(x,alt,z,body.pace(),heading,true);
    // To the autopilot the others give way where the streets cross.
    if(!ghost&&automatic&&std::abs(alt-e.y)<3.f&&std::abs(std::cos(heading-e.dir))<.92f){const float rx=x-e.x,rz=z-e.z,on=rx*u+rz*v;if(on>1.f&&on<26.f+.2f*body.pace()&&std::abs(rx*v-rz*u)<4.f+1.8f*body.pace()&&!onOurs(e))limit=std::min(limit,std::max(0.f,on-8.5f)*.6f);}
    // Slow down for the bend that comes.
    Entity probe=e;probe.along+=4.f+e.speed*.9f;probe.hp=0;realPut(probe);
    limit=std::min(limit,16.f/(1.f+7.f*std::abs(rad(probe.dir-e.dir))));
    e.desired=limit;
   }
   const float before=e.speed;e.speed=advance(e.speed,e.desired,(e.desired<e.speed?6.5f:2.2f)*dt);e.braking=e.speed<before-.01f*dt||e.speed<.4f;
   e.along+=e.speed*dt;
   const float len=realLength(e.edge);
   if(e.along>len){
    const auto& r=c.edges[e.edge];const int node=c.ids[e.back?r.first:r.first+r.count-1];
    // Straight on most often, never back, never the wrong way.
    float best=-9;Real::Arm pick{-1,true};
    for(const auto& arm:c.arms[node]){
     const auto& o=c.edges[arm.edge];if(arm.edge==e.edge||(!arm.out&&o.oneway()))continue;
     const auto& p=c.at(o,arm.out?0:o.count-1);const auto& q=c.at(o,arm.out?1:o.count-2);
     const float turn=std::cos(std::atan2(q.x-p.x,q.z-p.z)-e.dir);if(turn<-.6f)continue;
     const float score=turn+1.5f*rng.next()-(o.kind==5?1.2f:0.f);if(score>best){best=score;pick=arm;}
    }
    if(pick.edge<0){if(far>3600.f)realSpawn(e,150.f,270.f);else{e.along=len;e.speed=0;e.home+=0;if(!r.oneway()){e.back=!e.back;e.along=0;}}continue;}
    e.along-=len;e.edge=pick.edge;e.back=!pick.out;
   }
   {const float to=yieldLane(e),own=realLane(c.edges[e.edge],e.target);e.lane=advance(e.lane,to,(to==own?1.6f:5.5f)*dt*std::min(1.f,(to==own?.2f:.5f)+e.speed*.2f));}
   realPut(e);
   {// Overtaking counts here as it does everywhere else.
    const float hx=std::sin(heading),hz=std::cos(heading),ex=e.x-x,ez=e.z-z,ahead=ex*hx+ez*hz,side=std::abs(ex*hz-ez*hx),along=std::cos(e.dir-heading);
    if(e.previous>0&&e.previous<12.f&&ahead<=0&&cruise&&!ghost&&std::abs(e.y-alt)<2.f&&std::abs(along)>.88f&&body.pace()>4.f){
     if(along>0&&side<15.f)passCount++;
     nearMiss.pass(side,body.pace()-e.speed*along,body.pace(),along<0);
    }
    e.previous=ahead;
   }
   if(far<30.f&&std::abs(e.y-alt)<2.f)collide(e);
  }
 }
