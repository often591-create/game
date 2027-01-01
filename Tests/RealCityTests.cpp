// The real Chongqing: data, levels, budgets of the drawn tiles, and driving.
#include "../Preview/Mesh.h"
#include "../Preview/Skyline.h"
#include "../Preview/Visibility.h"
#include "../Source/NeonDrive/CarMotion.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <memory>
#include <map>
#include <array>
using namespace ND;
#define CHECK(x) do{if(!(x)){std::printf("FAILED line %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
static constexpr float H=1/60.f;
int main(){
 (void)&generateMesh;
 std::ifstream f("Preview/assets/yuzhong.bin",std::ios::binary);std::vector<uint8_t> d((std::istreambuf_iterator<char>(f)),{});
 auto& c=Real::city();CHECK(!c.load(d.data(),d.size()/2)&&!c.ready);
 {auto worse=d;worse.insert(worse.begin()+4000000,{1,2,3});CHECK(!c.load(worse.data(),worse.size())&&!c.ready);worse=d;worse.back()=65;CHECK(!c.load(worse.data(),worse.size())&&!c.ready);}
 CHECK(c.load(d.data(),d.size())&&c.ready);
 CHECK(c.edges.size()>2000&&c.buildings.size()>8000);
 // Wherever a road runs, a wheel at its height stands on it, however many
 // other roads cross above and below.
 int points=0,wrong=0,stacked=0;
 for(size_t i=0;i<c.edges.size();i++)for(int k=0;k+1<c.edges[i].count;k++){
  const auto p=c.along(int(i),k,.5f);const auto g=c.ground(p.x,p.z,p.y+.1f);points++;wrong+=std::abs(g.y-p.y)>.6f;
  int levels=0;for(const auto& s:c.segs[c.bucket(p.x,p.z)]){const auto& e=c.edges[s.edge];const auto q=c.along(s.edge,s.k,.5f);if(std::hypot(q.x-p.x,q.z-p.z)<e.width&&std::abs(q.y-p.y)>4)levels++;}
  stacked+=levels>0;
 }
 std::printf("%d road points, %d not at their height, %d with another road above or below\n",points,wrong,stacked);
 CHECK(wrong<points/200&&stacked>800);
 // Trains keep to rails that hang together and clear the streets they cross.
 // A landmark of a newer kind: seen whole here, as one of the old styles by apps that read three bits.
 {Real::Building b{};b.corners=4;b.seed=Real::Building::Own<<9|8u<<4|2u<<1|1u;CHECK(b.style()==8&&(b.seed>>1&7)==2);b.seed=Real::Building::Own<<9|31u<<4|3u<<1;CHECK(b.style()==3);b.corners=5;b.seed=Real::Building::Own<<9|8u<<4;CHECK(b.style()==0);
  for(int k=1;k<=Real::Building::NewestMark;k++)for(int lod:{0,2}){std::vector<V> v;Real::Painter p{v,0,0};Real::monument(p,k,0,0,.3f,40,0,300,lod);CHECK(v.size()>100&&v.size()<13000);for(const auto& q:v)CHECK(std::isfinite(q.x+q.y+q.z+q.nx+q.ny+q.nz)&&q.y<331.f);}}
 {std::ifstream q("Preview/assets/yuzhong-rail.bin",std::ios::binary);std::vector<uint8_t> r((std::istreambuf_iterator<char>(q)),{});auto& t=Real::rails();CHECK(!t.load(r.data(),r.size()/2));CHECK(t.load(r.data(),r.size())&&t.tracks.size()>10);
  int low=0,all=0;for(const auto& k:t.tracks){for(size_t i=0;i+1<k.points.size();i++){const auto& a=k.points[i];const auto& b=k.points[i+1];CHECK(std::hypot(a.x-b.x,a.z-b.z)<24&&std::abs(a.y-b.y)<4.6f);
    if(i>4&&i+6<k.points.size())for(const auto& s:c.segs[c.bucket(a.x,a.z)]){const auto& e=c.edges[s.edge];if(e.tunnel())continue;const auto& u=c.at(e,s.k);const auto& v=c.at(e,s.k+1);const float vx=v.x-u.x,vz=v.z-u.z,w=sat(((a.x-u.x)*vx+(a.z-u.z)*vz)/std::max(1e-4f,vx*vx+vz*vz)),gap=a.y-u.y-w*(v.y-u.y);
     if(std::hypot(a.x-u.x-w*vx,a.z-u.z-w*vz)<e.width*.5f){all++;low+=gap>-4.4f&&gap<5.5f;}}}}
  std::printf("%zu tracks, %d of %d crossings too close\n",t.tracks.size(),low,all);CHECK(low*25<all);
  size_t most=0;std::vector<V> cars;for(double k=0;k<900;k+=1.3){cars.clear();Real::Trains::draw(c,k,true,-4150,2460,-1,0,cars,18000);most=std::max(most,cars.size());for(const auto& v:cars)CHECK(std::isfinite(v.x+v.y+v.z+v.nx));}
  CHECK(most>900&&most<=Real::Trains::Most);const auto a=Real::Ropeway::at(c,0,1),b=Real::Ropeway::at(c,1,1);CHECK(a.y>c.terrain(a.x,a.z)+10&&b.y>c.terrain(b.x,b.z)+10);for(int i=1;i<40;i++){const auto q=Real::Ropeway::at(c,i/40.f,1);CHECK(q.y-7>c.terrain(q.x,q.z)&&q.y>25);}}
 // Every start has ground, a car that can move off, and stays out of walls.
 for(const auto& q:Real::Places){
  auto g=std::make_unique<Game>();g->reset();g->cruise=true;g->loose=true;g->teleport(q[0],q[1],q[2],Real::Region,0);if(q[4]>0)g->realStand(q[0],q[1],q[2]);
  CHECK(g->real()&&std::hypot(g->x-q[0],g->z-q[1])<30);const float x=g->x,z=g->z;
  float s=0;for(int i=0;i<60*8;i++){
   int e,k;float t;if(!q[4]&&c.nearest(g->x+std::sin(g->heading)*(6+g->speed*.5f),g->alt,g->z+std::cos(g->heading)*(6+g->speed*.5f),e,k,t)){const auto p=c.along(e,k,t);s=sat(rad(std::atan2(p.x-g->x,p.z-g->z)-g->heading)*2.2f,-1.f,1.f);}
   g->step(H,s,g->speed<10,false,false);}
  std::printf("start %.0f %.0f moved %.0f m, height %.0f, rescued %d\n",q[0],q[1],std::hypot(g->x-x,g->z-z),g->alt,g->rescued);
  CHECK(std::hypot(g->x-x,g->z-z)>12&&g->rescued==0&&g->alt>2);
 }
 // Holding the brake at a standstill reverses, also up and down the steepest
 // streets, and the steering answers while going backwards.
 {int tried=0,slow=0;auto back=[&](float x,float z,float a,bool strict){auto g=std::make_unique<Game>();g->reset();g->cruise=true;g->loose=true;g->trafficLevel=0;g->teleport(x,z,a,Real::Region,0);for(int i=0;i<g->slots;i++)g->cars[i]=Entity{};g->slots=0;
   const float X=g->x,Z=g->z,turn=g->heading;for(int i=0;i<60*4;i++)g->step(H,i>150?.6f:0,false,true,false);const float way=(g->x-X)*std::sin(turn)+(g->z-Z)*std::cos(turn);tried++;slow+=way>-3;if(strict){if(way>-5)std::printf("no reverse at %.0f %.0f: %.1f m, %.1f m/s\n",x,z,way,g->speed);CHECK(way<-5);}};
  for(const auto& q:Real::Places)if(!q[4])back(q[0],q[1],q[2],true);
  for(size_t i=0;i<c.edges.size();i++){const auto& e=c.edges[i];if(e.kind>4||e.count<12)continue;const int k=e.count/2;const auto& a=c.at(e,k);const auto& b=c.at(e,k+1);if(std::abs(b.y-a.y)/std::max(1.f,std::hypot(b.x-a.x,b.z-a.z))<.16f)continue;back(a.x,a.z,c.heading(int(i),k),false);back(a.x,a.z,c.heading(int(i),k)+RoadPi,false);}
  std::printf("reverse: %d tried, %d slow\n",tried,slow);CHECK(tried>40&&slow*12<tried);}
 // Tiles fit, and the landmarks are never what is left out.
 size_t most[3]{};std::vector<V> mesh;
 for(int lod=0;lod<3;lod++)for(int z=-17;z<19;z++)for(int x=-29;x<21;x++){
  Stream::TileRef t{x,z,lod};t.rx=Real::Region;generateMesh(t,mesh);CHECK(!mesh.empty()&&mesh.size()%3==0&&mesh.size()<=size_t(Stream::tileVerts(lod)));most[lod]=std::max(most[lod],mesh.size());
  for(const auto& v:mesh)if(!std::isfinite(v.x+v.y+v.z+v.nx+v.ny+v.nz)||std::abs(v.x-125)>480||std::abs(v.z-125)>480||v.y<-30||v.y>700){std::printf("vertex %.1f %.1f %.1f kind %u tile %d %d\n",v.x,v.y,v.z,v.kind,x,z);CHECK(false);}
 }
 Stream::TileRef cliff{-2,6,0};cliff.rx=Real::Region;generateMesh(cliff,mesh);int gold=0;for(const auto& v:mesh)gold+=v.kind==3&&v.rgb==0xffb648;CHECK(gold>300);
 auto& far=Real::skyline();far.build(c,130000,0,0);CHECK(far.verts.size()<Stream::maxRoad&&far.water>100000&&far.water<far.verts.size());
 uint32_t next=0;for(const auto& q:far.cells){CHECK(q.first==next);next+=q.count;}CHECK(next==far.water);
 std::printf("largest tiles %zu %zu %zu, skyline %zu\n",most[0],most[1],most[2],far.verts.size());
 // What is left out behind walls really is behind a wall: follow the line of
 // sight to every corner of it. Trees show exactly one level at any distance.
 {
  size_t hidden=0,shown=0,lines=0,trees=0,thin=0;auto fine=std::make_unique<Visibility>();
  for(int n=0;n<26;n++){
   const auto& q=Real::Places[n%13];const float x=q[0]+(n>12?37.f:0.f),z=q[1]-(n>12?21.f:0.f),y=c.ground(x,z,q[3]+40.f).y+3.2f,yaw=q[2]+(n>12?1.9f:0.f);
   const int cx=Stream::grid(x),cz=Stream::grid(z);const Visibility::View view{x-cx*250.f,y,z-cz*250.f,yaw,1.69f,2.22f,0};fine->begin();
   std::vector<Visibility::Mesh> all;std::vector<std::vector<V>> raw;std::vector<std::array<float,2>> at;
   for(int j=-3;j<=3;j++)for(int i=-3;i<=3;i++){const int r=std::max(std::abs(i),std::abs(j));std::vector<V> v;Real::mesh({cx+i,cz+j,r<2?0:r<3?1:2},v);all.emplace_back();all.back().build(v);CHECK(all.back().size==Stream::shared(v,0));raw.push_back(std::move(v));at.push_back({i*250.f,j*250.f});}
   for(size_t t=0;t<all.size();t++)fine->screens(view,all[t],at[t][0],at[t][1]);
   for(size_t t=0;t<all.size();t++){
    unsigned first=0;std::map<std::array<float,2>,std::array<int,3>> seen;
    for(const auto& b:all[t].blocks){
     const unsigned from=first;first+=b.vertices;
     if(b.far>0){auto& k=seen[{b.x,b.z}];const float probe[3]={20.f,90.f,300.f};for(int w=0;w<3;w++)if(probe[w]>=b.near&&probe[w]<b.far&&!w==!(b.near==0&&b.far<100))k[w]=1;else if(probe[w]>=b.near&&probe[w]<b.far)k[w]=1;}
     const auto seenAs=fine->classify(view,b.bounds,at[t][0],at[t][1]);if(seenAs!=Visibility::Hidden){shown+=b.vertices;continue;}
     hidden+=b.vertices;
     for(unsigned k=from;k<first;k+=17){
      const V& v=raw[t][k];if(v.kind&Visibility::Level::Foot)continue; // An empty triangle.
      const float ax=view.x,az=view.z,bx=v.x+at[t][0],bz=v.z+at[t][1],dx=bx-ax,dz=bz-az;
      const float depth=dx*view.sa+dz*view.ca,side=dx*view.ca-dz*view.sa;if(depth<=0||std::abs(side)>depth*view.horizontal||v.y-y>depth*view.up||v.y-y<-depth*view.down)continue;
      bool wall=false;for(size_t u=0;u<all.size()&&!wall;u++)for(const auto& w:all[u].panels){
       const float px=w.x0+at[u][0]-ax,pz=w.z0+at[u][1]-az,ex=w.x1-w.x0,ez=w.z1-w.z0,den=dx*ez-dz*ex;if(std::abs(den)<1e-6f)continue;
       const float s_=(px*ez-pz*ex)/den,o=(px*dz-pz*dx)/den;if(s_<=0||s_>1.001f||o<-.002f||o>1.002f)continue;
       const float h=y+(v.y-y)*s_;if(h>=w.low-.05f&&h<=w.high+.05f){wall=true;break;}}
      lines++;CHECK(wall);
     }
    }
    for(const auto& k:seen){trees++;CHECK(k.second[0]&&k.second[1]);thin+=!k.second[2];}
   }
  }
  std::printf("behind walls: %zu vertices left out, %zu kept, %zu lines of sight, %zu trees\n",hidden,shown,lines,trees);CHECK(thin<trees&&hidden>300000&&lines>10000&&trees>2000);
 }
 // Overtaking, and knocking a car away, count here too.
 {
  auto g=std::make_unique<Game>();g->reset();g->cruise=g->loose=true;g->trafficLevel=0;g->teleport(Real::Places[7][0],Real::Places[7][1],Real::Places[7][2],Real::Region,0);
  for(int i=0;i<30;i++)g->step(H,0,true,false,false);for(auto& e:g->cars){e.type=3;e.hp=-999;}
  int e_,k_;float t_;CHECK(c.nearest(g->x,g->alt,g->z,e_,k_,t_));const auto& r=c.edges[e_];const auto p=c.along(e_,k_,t_);(void)p;
  float run=0;for(int q=0;q<k_;q++)run+=std::hypot(c.at(r,q+1).x-c.at(r,q).x,c.at(r,q+1).z-c.at(r,q).z);
  auto& e=g->cars[0];const bool back=std::cos(c.heading(e_,k_)-g->heading)<0;
  auto put=[&](float side){e=Entity{};e.type=0;e.edge=e_;e.back=back;e.pace=1;e.along=(back?g->realLength(e_)-run:run)+16.f;const auto w=g->realLane(r,2.f);e.lane=e.target=w;g->realPut(e);
   g->x=e.x-std::sin(e.dir)*14.f+std::cos(e.dir)*side;g->z=e.z-std::cos(e.dir)*14.f-std::sin(e.dir)*side;g->sx=g->x;g->sz=g->z;g->alt=e.y;g->heading=g->angle=g->track=e.dir;g->body=Chassis{};g->body.car=g->model;g->body.u=g->speed=24.f;};
  put(3.1f);const int before=g->nearMiss.passes;for(int i=0;i<60;i++)g->step(H,0,false,false,false);CHECK(g->nearMiss.passes>before&&g->nearMiss.pending>0);
  put(0.f);const float held=g->nearMiss.pending;for(int i=0;i<60;i++)g->step(H,0,true,false,false);std::printf("smash %.0f to %.0f, grade %d\n",held,g->nearMiss.pending,g->nearMiss.grade);CHECK(g->nearMiss.grade==NearMiss::Smash&&g->nearMiss.pending>held);
 }
 // Out in the world a river may lie well above the base level: a boat there too.
 {
  auto kept=c.heights;const auto cover=c.cover;const bool was=c.open;
  int16_t top=0;for(auto h:c.heights)top=std::max(top,h);
  c.open=true;std::fill(c.heights.begin(),c.heights.end(),int16_t(top/4+1));std::fill(c.cover.begin(),c.cover.end(),uint8_t(2));
  const float surface=c.terrain(-1400,-1700);CHECK(surface>1.f);
  auto g=std::make_unique<Game>();g->reset();g->cruise=g->loose=true;g->trafficLevel=0;g->regionX=Real::Region;g->regionZ=0;g->realStand(-1400,-1700,.6f);g->alt=surface;g->body.u=4;
  for(int i=0;i<150;i++)g->step(H,0,true,false,false);
  CHECK(g->boat()&&g->hull>.99f&&std::abs(g->alt-surface)<.3f);
  c.heights=kept;c.cover=cover;c.open=was;
 }
 // Supercavitation: 300 to 400 km/h straight on, none of it in a hard turn, and no wall
 // when the throttle is let go. On a sea as wide as it takes.
 {
  auto kept=c.heights;const auto cover=c.cover;std::fill(c.heights.begin(),c.heights.end(),int16_t(-60));std::fill(c.cover.begin(),c.cover.end(),uint8_t(2));
  for(int m:{0,7,12}){auto g=std::make_unique<Game>();g->model=m;g->reset();g->cruise=g->loose=true;g->trafficLevel=0;g->regionX=Real::Region;g->regionZ=0;g->realStand(-6000,-9000,1.57f);g->body.car=m;
   for(int i=0;i<60*15;i++)g->step(H,0,true,false,false);const float top=g->body.u*3.6f;CHECK(top>295&&top<405&&g->bubble>.99f&&g->boat());
   float worst=0,was=g->body.u;for(int i=0;i<120;i++){g->step(H,0,false,false,false);worst=std::max(worst,(was-g->body.u)/H);was=g->body.u;}CHECK(worst<40.f);
   g->body.u=90;g->bubble=1;for(int i=0;i<60;i++)g->step(H,1,true,false,false);CHECK(g->bubble<.05f);}
  c.heights=kept;c.cover=cover;
 }
 // Ashore over whatever bank there is: no crash, no red flash, no leap in one frame.
 {
  int tried=0,ashore=0,red=0;float leap=0;uint32_t q=7;auto U=[&](float l,float h){q=q*1664525u+1013904223u;return l+(h-l)*float(q>>8)/16777216.f;};
  for(int k=0;k<400000&&tried<120;k++){
   const float x=U(c.x0+300,c.X1()-300),z=U(c.z0+300,c.Z1()-300),h=U(0,6.283f),s=std::sin(h),e=std::cos(h);if(!c.ground(x,z,0).wet)continue;
   float to=-1;for(float d=40;d<100;d+=5)if(!c.ground(x+s*d,z+e*d,0).wet){to=d;break;}if(to<0)continue;
   auto g=std::make_unique<Game>();g->reset();g->cruise=g->loose=true;g->trafficLevel=0;g->regionX=Real::Region;g->regionZ=0;g->realStand(x,z,h);g->body.u=18;tried++;
   float was=g->alt,rate=0;bool sailed=false,hit=false,up=false;int since=99;
   for(int i=0;i<600;i++){
    g->step(H,0,g->body.u<20,false,false);sailed|=g->boat();since=g->soaked?0:since+1;up|=sailed&&!g->soaked&&!g->airborne;
    if(sailed&&since<60&&i>10&&g->rescued==0){leap=std::max(leap,std::abs(g->alt-was-rate));hit|=g->flash>.2f;}rate=g->alt-was;was=g->alt;}
   ashore+=up;red+=hit;}
  std::printf("ashore %d of %d, crashes %d, largest leap %.2f m\n",ashore,tried,red,leap);CHECK(tried==120&&ashore>tried*8/10&&red<=tried/20);
 }
 // On the river the car becomes a boat, over a drop a glider, and on a roof a car again.
 {
  auto fresh=[&](float X,float Z,float a,float u){auto g=std::make_unique<Game>();g->reset();g->cruise=g->loose=true;g->trafficLevel=0;g->regionX=Real::Region;g->regionZ=0;g->realStand(X,Z,a);g->body.u=u;return g;};
  auto g=fresh(-1400,-1700,.6f,4);CHECK(c.terrain(-1400,-1700)<-1.5f);
  for(int i=0;i<150;i++)g->step(H,0,true,false,false);
  CHECK(g->boat()&&g->hull>.99f&&g->fold()>.99f&&g->alt>-.3f&&g->alt<.1f&&g->body.pace()>8);
  // From the middle again: it is fast enough by now to cross the river before it has turned.
  g->realStand(-1400,-1700,.6f);g->body.u=14;for(int i=0;i<60;i++)g->step(H,0,false,false,false);g->body.u=14;
  const float way=g->heading;for(int i=0;i<90;i++)g->step(H,1,true,false,false);CHECK(rad(g->heading-way)>.5f&&g->bank>.02f&&g->boat());
  float top=0;bool ashore=false;for(int i=0;i<60*60&&!ashore;i++){const float d=rad(.6f-g->heading);g->step(H,sat(d*2,-1.f,1.f),true,false,false);top=std::max(top,g->body.pace());ashore=!g->soaked&&g->alt>.5f;}
  CHECK(ashore&&top<40);for(int i=0;i<90&&!g->airborne;i++)g->step(H,0,false,g->body.u>1,false); /* not back into the water */CHECK(g->airborne||g->hull==0);
  // Off a height: wings, keys for up and down, and its height without them.
  g=fresh(-1240,3224,-2.99f,30);g->alt+=25;g->airborne=true;const float from=g->alt;
  for(int i=0;i<40;i++)g->step(H,0,true,false,false);CHECK(g->gliding&&g->wing>.8f&&g->flights==1&&from-g->alt<6);
  g->climb=1;for(int i=0;i<30;i++)g->step(H,.6f,true,false,false);CHECK(g->bank>.08f&&g->gliding&&g->fall>4);
  const float low=g->alt;for(int i=0;i<60*4;i++)g->step(H,0,true,false,false);CHECK(!g->gliding||g->alt>low+18);
  // Without a key it holds its height, with the throttle and without.
  if(g->gliding){g->climb=0;for(int i=0;i<60;i++)g->step(H,0,true,false,false);const float hold=g->alt;for(int i=0;i<180;i++)g->step(H,0,i<90,false,false);CHECK(!g->gliding||(std::abs(g->alt-hold)<4&&g->body.pace()>20));}
  g->climb=-1;
  float worst=0;const int hits=g->impacts;int n=0;for(;n<60*40&&g->airborne;n++){worst=std::min(worst,g->fall);g->step(H,0,false,false,false);}
  // High up it comes down fast, near the ground gently.
  CHECK(n<60*40&&worst>-170&&g->impacts-hits<3);for(int i=0;i<90;i++)g->step(H,0,false,true,false);CHECK(g->airborne||(g->wing==0&&(g->soaked||g->fold()==0)));
  // There is no ceiling, and from up there it still lands in one piece.
  {auto h=fresh(-1240,3224,-2.99f,40);h->alt+=60;h->airborne=true;h->climb=1;float deep=0,last=0;for(int i=0;i<60*70;i++){h->step(H,.25f,true,false,false);h->climb=1;}CHECK(h->gliding&&h->high>1000);
   const float peak=h->high;const int was=h->impacts;int k=0;for(;k<60*150&&h->airborne;k++){h->climb=-1;h->step(H,.15f,k%2==0,false,false);deep=std::min(deep,h->fall);last=h->airborne?h->fall:last;}
   std::printf("from %.0f m down in %.0f s, fastest %.0f, at the ground %.1f, hits %d\n",peak,k*H,deep,last,h->impacts-was);CHECK(k<60*150&&last>-18&& /* down a slope it sinks with the slope */h->impacts-was<3);}
  // Down stays down: after the touch nothing but the key for up lifts it again.
  {int landed=0,again=0;for(int s=0;s<40;s++){Rng r{uint32_t(s*7919+13)};auto h=fresh(c.x0+(c.X1()-c.x0)*(.2f+.6f*r.next()),c.z0+(c.Z1()-c.z0)*(.2f+.6f*r.next()),r.next()*6.28f,90);h->alt+=90;h->airborne=true;for(int i=0;i<60*30&&(i<30||h->airborne);i++){h->climb=i<30?0:-1;h->step(H,0,false,false,false);}
    if(h->airborne)continue;landed++;bool up=false;for(int i=0;i<60*4;i++){h->climb=0;h->step(H,0,false,false,false);up|=h->gliding;}again+=up;}
   std::printf("landed %d of 40, took off by itself %d\n",landed,again);CHECK(landed>30&&again<=2);}
  static_assert(std::is_trivially_copyable<Game>::value,"The session on disk is plain data");
  // The autopilot finds its way between places, and lets go when it is there.
  // The three-way car: 600 km/h on the road, slower by itself in a sharp bend, 1000 km/h
 // low down with its wings half back, 1800 to 2200 high up with a delta, 300 to 400 on the water.
 {auto car=[&](float X,float Z,float a,float u,float y){auto g=std::make_unique<Game>();g->model=0;g->reset();g->cruise=g->loose=true;g->trafficLevel=0;g->regionX=Real::Region;g->regionZ=0;g->realStand(X,Z,a);g->body.u=u;if(y>0){g->alt=y;g->airborne=true;}return g;};
  auto g=car(-1400,-1700,.6f,60,0);CHECK(std::abs(g->profile().boostedTop*3.6f-600)<.5f);
  g=car(-1400,-1700,.6f,160,600);float low=0,back=0,high=0;for(int i=0;i<60*30;i++){g->x=float(g->sx=-1400);g->z=float(g->sz=-1700);g->alt=600;g->step(H,0,true,false,false);low=std::max(low,g->body.u);back=g->sweep;}
  CHECK(low*3.6f>960&&low*3.6f<1040&&back>.3f&&back<.9f&&g->wing>.99f);CHECK(g->mach()<.9f);
  for(int i=0;i<60*50;i++){g->x=float(g->sx=-1400);g->z=float(g->sz=-1700);g->alt=9000;g->step(H,0,true,false,false);high=std::max(high,g->body.u);}
  std::printf("three ways: %.0f km/h low, %.0f km/h high, swept %.2f and %.2f\n",low*3.6f,high*3.6f,back,g->sweep);CHECK(high*3.6f>1800&&high*3.6f<2200&&g->sweep>.99f);CHECK(g->mach()>1.6f&&g->mach()<2.1f);}
 {int there=0,hits=0;for(int s=0;s<5;s++){const auto& a=c.places[s*4];auto h=std::make_unique<Game>();h->reset();h->cruise=h->loose=true;h->trafficLevel=0;h->regionX=Real::Region;h->regionZ=0;h->realPlace(a[0],a[1],a[2]);h->pilotStart((s*4+7)%int(c.places.size()));
    for(int i=0;i<60*60*30&&h->automatic;i++)h->pilot(H,false,false);there+=h->arrivals;hits+=h->impacts;}
   std::printf("autopilot: %d of 5 there, %d touches\n",there,hits);CHECK(there==5&&hits<20);}
  // A small hop leaves the wheels where they are.
  float px=0,pz=0;for(int i=0;i<40000&&px==0;i++){const float X=-5000.f+i%200*45.f,Z=-2500.f+i/200*28.f;bool flat=c.terrain(X,Z)>1;for(int k=0;k<9&&flat;k++)flat=std::abs(c.ground(X,Z+k*4.f,c.terrain(X,Z)+1).y-c.terrain(X,Z))<.25f;if(flat){px=X;pz=Z;}}
  CHECK(px!=0);g=fresh(px,pz,0,15);g->alt+=.6f;g->airborne=true;for(int i=0;i<60&&g->airborne;i++)g->step(H,0,true,false,false);CHECK(g->flights==0&&g->wing==0);
  // Roofs carry it.
  int on=0,held=0;for(size_t i=0;i<c.buildings.size()&&on<60;i+=97){const auto& b=c.buildings[i];if(b.corners!=4)continue;float X=0,Z=0;for(int k=0;k<4;k++){X+=c.corners[b.corner+k][0]*.25f;Z+=c.corners[b.corner+k][1]*.25f;}
   if(c.roof(X,Z,b.top+.1f)!=b.top)continue;const auto q=c.ground(X,Z,b.top+.1f);if(q.edge>=0)continue;on++;held+=q.y==b.top;CHECK(c.ground(X,Z,b.top-3).y<b.top-1);}
  int boxes=0,sound=0;for(size_t i=0;i<c.buildings.size();i+=211)c.attic(c.buildings[i],[&](const Real::City::Box& q){boxes++;const auto& b=c.buildings[i];sound+=c.inside(b,q.x+q.ux*q.l,q.z+q.uz*q.l)&&c.inside(b,q.x-q.ux*q.l,q.z-q.uz*q.l)&&q.h>1;});CHECK(boxes>30&&sound==boxes);
  std::printf("roofs: %d of %d carry, flight ended after %.1f s\n",held,on,n*H);CHECK(on>20&&held==on);
 }
 // The map ends without a wall, and the wheel stays the player's: across the
 // edge the car goes on, and it turns the way it is steered on both sides.
 {
  int crossed=0,ground=0,wrong=0,asked=0,stuck=0,helped=0;float worst=0;
  for(int n=0;n<96;n++){
   auto g=std::make_unique<Game>();g->reset();g->cruise=g->loose=true;g->trafficLevel=0;g->regionX=Real::Region;g->regionZ=0;
   const int side=n%4;const bool fly=n>=48;const float u=.06f+.88f*float(n%48/4)/11.f,in=fly?500.f:-40.f,X=side==0?c.x0+in:side==1?c.X1()-in:c.x0+u*(c.X1()-c.x0),Z=side==2?c.z0+in:side==3?c.Z1()-in:c.z0+u*(c.Z1()-c.z0);
   const float out=(side==0?-RoadPi/2:side==1?RoadPi/2:side==2?RoadPi:0.f)+(n/4%3-1)*.5f;
   g->realStand(X,Z,out);if(fly){g->alt=c.terrain(X,Z)+150;g->airborne=true;g->body.u=40;}
   int still=0;for(int i=0;i<60*24;i++){g->step(H,0,true,false,false);still=g->body.pace()<1?still+1:0;if(still>240)stuck++,still=0;}
   crossed+=g->outOfTown;ground+=!fly&&g->outOfTown;helped+=g->rescued;
   // Now steer, both ways.
   for(int way:{-1,1}){
    for(int i=0;i<40;i++)g->step(H,0,true,false,false);if(g->body.pace()<9)continue;
    float turn=0,h=g->heading;for(int i=0;i<60;i++){g->step(H,float(way),true,false,false);turn+=rad(g->heading-h);h=g->heading;}
    asked++;if(turn*way<.12f)wrong++;
   }
  }
  // Physics and picture have the same land, and it has no cliffs.
  float steep=0;for(int i=0;i<4000;i++){const float a=i*.7f,X=c.x0-3000+std::fmod(i*797.f,c.X1()-c.x0+6000),Z=i&1?c.z0-20-std::fmod(a*37,2500.f):c.Z1()+20+std::fmod(a*37,2500.f);float gx,gz;c.terrain(X,Z,&gx,&gz);const float q=std::hypot(gx,gz);steep=std::max(steep,q);worst+=q>.6f;}
  std::printf("edge: %d of 96 crossed (%d on wheels), steered %d times, %d ignored, %d stuck, steepest %.2f, %.0f of 4000 over .6\n",crossed,ground,asked,wrong,stuck,steep,worst);
  size_t largest=0;for(float z=c.z0;z<=c.Z1();z+=3000)for(float x=c.x0;x<=c.X1();x+=3000){Real::skyline(1).build(c,130000,Stream::grid(x),Stream::grid(z));largest=std::max(largest,Real::skyline(1).verts.size());}
  std::printf("largest horizon %zu\n",largest);CHECK(largest<Stream::maxRoad);
 }
 // Two minutes each with drivers who keep to the road and some who do not.
 double metres=0;int help=0,careful=0,jolts=0;
 for(int seed=0;seed<12;seed++){
  auto g=std::make_unique<Game>();g->reset();g->cruise=true;g->loose=true;g->trafficLevel=1+seed%3;g->model=seed%16;Rng r{uint32_t(seed*771+5)};g->teleport(-5200+r.next()*9200,-2800+r.next()*6000,r.next()*6.28f,Real::Region,0);
  CarMotion m;float s=0,rise=0;const bool road=seed%3!=0;
  for(int i=0;i<60*90;i++){
   bool gas=true,br=false;
   if(road){int e,k;float t;if(c.nearest(g->x+std::sin(g->heading)*(6+g->speed*.5f),g->alt,g->z+std::cos(g->heading)*(6+g->speed*.5f),e,k,t)){const auto p=c.along(e,k,t);const float w=rad(std::atan2(p.x-g->x,p.z-g->z)-g->heading),lim=std::abs(w)>.25f?7.f:std::abs(w)>.1f?13.f:20.f;s=sat(w*2.2f,-1.f,1.f);gas=g->speed<lim;br=g->speed>lim+3;}}
   else if(i%26==0)s=(r.next()*2-1)*(r.next()<.6f?.2f:1);
   const float x=g->x,z=g->z,y=g->alt;const int was=g->rescued;const float body=g->lift;g->step(H,s,gas,br,false);m.tick(*g,H,s);
   {const float v=(g->lift-body)/H;if(road&&i>30&&g->rescued==was)jolts+=std::abs(v-rise)>.9f;rise=v;}
   CHECK(std::isfinite(g->x+g->z+g->alt+g->body.u+g->lift+g->lean+g->dive));CHECK(g->real());
   if(g->rescued==was){const float q=std::hypot(g->x-x,g->z-z);metres+=q;CHECK(q<5*g->stretch+.01f&&std::abs(g->alt-y)<5);}
  }
  (road?careful:help)+=g->rescued;
 }
 std::printf("%.1f km driven, helped %d times on the road, %d times elsewhere\n",metres/1000,careful,help);
 std::printf("%.2f jolts of the body per km\n",jolts/(metres/1000));CHECK(jolts<metres/1000*6);
 CHECK(metres>9000&&careful<=8);
 std::puts("real city ok");
}
