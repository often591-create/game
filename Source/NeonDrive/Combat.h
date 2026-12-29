// Included inside Game. Weapons for the free drive, on every map, and damage
// to the player's own car. Both are switches; with both off nothing changes.
bool armed=false,fragile=false,trigger=false,launch=false;
float muzzle=1.f,gun=0,tube=0,stall=0,smoulder=0;
int shots=0,blasts=0,stalls=0;
float bumpX=1e9f,bumpZ=1e9f;
struct Rocket {float x=0,y=0,z=0,dx=0,dz=1,pace=0,life=0;int aim=-1;};
struct Blast {float x=0,y=0,z=0,age=9,size=1;};
std::array<Rocket,4> rockets{};std::array<Blast,6> fires{};int lit=0;
std::array<Dent,10> dents{};int dented=0;
float calm=0; // Since the last damage; after a while the car mends itself.
float touchX=1e9f,touchZ=1e9f; // Where the next knock lands, if known.
uint32_t coat=0xb9bdc4;        // The player's paint, told by the renderer.
// Broken off: trim, glass and strips of bodywork that tumble along the road.
struct Shard {float x=0,y=0,z=0,vx=0,vy=0,vz=0,a=0,b=0,va=0,vb=0,w=0,h=0,d=0,life=0;uint32_t rgb=0;};
std::array<Shard,40> shards{};uint32_t broken=0;
// Lamps and trees by the streets of the real city, listed by the renderer.
// The game breaks them, the picture lets them fall.
struct Stand {float x=0,y=0,z=0,r=.1f,size=1;bool tree=false,gone=false;float wear=0,dx=0,dz=1,push=0,lean=0;};
std::vector<Stand>* stands=nullptr;
static constexpr float Tough=10.f; // Rounds a car takes.
// Walls that gave way. In the coordinates of the picture, on the face of the
// wall: where, which way it faces, how wide and high the hole is, and when.
struct Breach {float x=0,y=0,z=0,nx=0,nz=1,w=0,h=0,floor=0,age=99;uint32_t seed=0;};
std::array<Breach,12> breaches{};int broke=0;
// The side of a building that was met: a point on it, the way it faces, how far
// it goes on to either side of the point, and its height.
struct Face {float x=0,z=0,nx=0,nz=1,left=0,right=0,low=0,high=0;bool any=false;};
void breach(const Face& f,float y,float floor,float w,float h){
 if(!f.any||f.left+f.right<1.2f||f.high-floor<2.2f)return;
 // Behind the lining of a tunnel there is only rock.
 if(real()){const auto& c=Real::city();const auto g=c.ground(f.x+f.nx*1.5f,f.z+f.nz*1.5f,floor+1.f,2.f);if(g.edge>=0&&c.edges[g.edge].tunnel())return;
  // The landmarks have shapes of their own, which a flat hole would not fit.
  for(const auto& q:c.buildings)if(q.style())for(int k=0;k<q.corners;k++){const auto& p=c.corners[q.corner+k];if(std::abs(p[0]-f.x)<30.f&&std::abs(p[1]-f.z)<30.f)return;}}
 w=std::min(w,(f.left+f.right)*.9f);h=std::min(h,(f.high-floor)*.86f);y=sat(y,floor+h*.46f,std::max(floor+h*.46f,f.high-h*.6f));
 const float slide=sat(0.f,w*.55f-f.left,std::max(w*.55f-f.left,f.right-w*.55f));
 Breach b;b.x=f.x+f.nz*slide;b.z=f.z-f.nx*slide;b.y=y;b.nx=f.nx;b.nz=f.nz;b.w=w;b.h=h;b.floor=floor;b.age=0;b.seed=uint32_t(rng.next()*65535)|1u;
 for(auto& o:breaches)if(o.age<90&&o.nx*b.nx+o.nz*b.nz>.95f&&std::hypot(o.x-b.x,o.z-b.z)<.5f*(o.w+b.w)*.8f&&std::abs(o.y-b.y)<.5f*(o.h+b.h)){
  // The same place again: the hole grows a little.
  o.w=std::min(std::max({o.w,b.w,.85f*(o.w+.35f*b.w)}),(f.left+f.right)*.9f);o.h=std::max(o.h,b.h);o.y=std::max(o.y,floor+o.h*.46f);o.age=std::min(o.age,.25f);return;}
 breaches[broke++%breaches.size()]=b;
 const float up=y-(real()?alt:0.f);burst(b.x+b.nx*.5f,up,b.z+b.nz*.5f,0xb8b0a4,std::min(26,int(8+w*4)));
}
// The car against the side of a building.
void ram(const Face& f,float into){
 if(into<6.5f)return;const float floor=real()?alt:height(x,z);
 breach(f,floor+.8f,floor,sat(1.55f+into*.050f,1.8f,3.8f),sat(1.05f+into*.045f,1.3f,2.9f));
}
float floorAt(float X,float Z,float near)const{return real()?Real::city().ground(X,Z,near+1.f,2.f).y:0.f;}
void repair(){health=100;stall=0;dented=0;touchX=touchZ=1e9f;for(auto& d:dents)d=Dent{};}
// Adds a dent to a list. px, pz: a point inside the car it was hit from.
template<size_t N> static void press(std::array<Dent,N>& list,int& n,float X,float Z,float a,float px,float pz,float nx,float nz,float closing,const Thing& what){
 if(what.mass<=0)return;
 const float s=std::sin(a),c=std::cos(a),f=nx*s+nz*c,r=nx*c-nz*s;
 const float r0=sat((px-X)*c-(pz-Z)*s,-.7f,.7f),f0=sat((px-X)*s+(pz-Z)*c,-1.7f,1.7f);
 const float k=std::min((2.16f-f0*(f<0?-1.f:1.f))/std::max(.05f,std::abs(f)),(1.f-r0*(r<0?-1.f:1.f))/std::max(.05f,std::abs(r)));
 // The nose and the tail are long and made to fold. A door is soft, but behind
 // it is the cell that must not give.
 const float most=.30f+.40f*f*f,deep=crushDepth(crushWork(closing,what),what.wide,std::abs(f)<.6f);if(deep<.004f)return;
 Dent d{r0+r*k,f0+f*k,-r,-f,std::min(most,deep),what.wide,what.y,what.tall};
 for(int i=0;i<std::min<int>(n,N);i++){auto& o=list[i];if(std::hypot(o.x-d.x,o.z-d.z)<.3f+.3f*std::min(o.wide,d.wide)&&o.nx*d.nx+o.nz*d.nz>.8f&&std::abs(o.wide-d.wide)<.5f){
  o.deep=std::min(most+.08f,std::sqrt(o.deep*o.deep+d.deep*d.deep));o.wide=std::max(o.wide,d.wide);o.tall=std::max(o.tall,d.tall);return;}}
 if(n<int(N)){list[n++]=d;return;}
 // Full: the shallowest one gives way.
 auto low=std::min_element(list.begin(),list.end(),[](const Dent& a,const Dent& b){return a.deep<b.deep;});if(low->deep<d.deep)*low=d;
}
void dent(float nx,float nz,float closing,const Thing& what,float px,float pz){if(fragile)press(dents,dented,x,z,angle,px,pz,nx,nz,closing,what);}
void mark(Entity& e,float px,float pz,float nx,float nz,float closing,const Thing& what){press(e.marks,e.marked,e.x,e.z,e.dir+(e.speed<0?RoadPi:0.f),px,pz,nx,nz,closing,what);}
// A round from X, Y, Z goes in where it meets the skin; the picture finds out where.
void pierce(Entity& e,float X,float Y,float Z){
 const float a=e.dir+(e.speed<0?RoadPi:0.f),s=std::sin(a),c=std::cos(a),base=real()?e.y:0.f,tx=(rng.next()-.5f)*1.25f,ty=.42f+.62f*rng.next();
 float dx=e.x-X,dy=base+ty-Y,dz=e.z-Z;const float n=1.f/std::max(.1f,std::sqrt(dx*dx+dy*dy+dz*dz));dx*=n;dy*=n;dz*=n;
 const float r=dx*c-dz*s,f=dx*s+dz*c;e.holes[e.pierced++%e.holes.size()]={tx*f-r*4.f,ty-dy*4.f,-tx*r-f*4.f,r,dy,f};
}
void scatter(float X,float Z,float nx,float nz,float closing,uint32_t paint){
 if(!armed&&!fragile&&closing<9.f)return;
 const float base=real()?alt:0.f,go=body.pace()*.45f,s=std::sin(heading),c=std::cos(heading);
 for(int i=0,n=std::min(9,int(closing*.45f));i<n;i++){
  auto& q=shards[broken++%shards.size()];const float u=rng.next(),v=rng.next();const int kind=int(rng.next()*4);
  q={X+(u-.5f)*1.1f,base+.35f+.5f*v,Z+(rng.next()-.5f)*1.1f,s*go+(rng.next()-.5f)*6.f-nx*closing*.12f,1.8f+rng.next()*(2.2f+closing*.12f),c*go+(rng.next()-.5f)*6.f-nz*closing*.12f,
   rng.next()*6.28f,rng.next()*6.28f,(rng.next()-.5f)*22.f,(rng.next()-.5f)*18.f,
   kind==0?.07f+.06f*u:kind==1?.30f+.5f*u:.12f+.18f*u,kind==0?.012f:.03f,kind==0?.05f+.05f*v:.07f+.13f*v,5.f+3.f*u,
   kind==0?0xa9c0c8u:kind==1?0x16181cu:kind==2?0x8b9096u:paint};
 }
}
void tumble(float dt){
 for(auto& q:scars)q.age+=dt;
 for(auto& q:breaches)if(q.age<1e4f)q.age+=dt;
 for(auto& q:shards)if(q.life>0){
  q.life-=dt;q.vy-=9.81f*dt;q.x+=q.vx*dt;q.y+=q.vy*dt;q.z+=q.vz*dt;q.a+=q.va*dt;q.b+=q.vb*dt;
  const float low=floorAt(q.x,q.z,q.y)+q.h*.5f+.012f;
  if(q.y<low){q.y=low;q.vy=q.vy<-.8f?-.32f*q.vy:0.f;const float k=q.vy>0?.68f:std::exp(-5.f*dt);q.vx*=k;q.vz*=k;q.va*=k;q.vb*=k*.8f;
   if(q.vy==0)q.b+=(std::round(q.b/RoadPi)*RoadPi-q.b)*std::min(1.f,dt*12.f);}
 }
}
void hurt(float damage){
 if(!fragile||damage<=0||stall>0)return;
 calm=0;health=std::max(0.f,health-damage);
 if(health<=0){stall=3.4f;stalls++;blast(x+std::sin(angle)*1.2f,(real()?alt:0.f)+.9f,z+std::cos(angle)*1.2f,1.5f);}
}
void blast(float X,float Y,float Z,float size){
 fires[lit++%6]={X,Y,Z,0,size};blasts++;
 burst(X,Y-(real()?alt:0.f)+.3f,Z,0xffb13c,int(26*size));burst(X,Y-(real()?alt:0.f)+.3f,Z,0xff5a1e,int(14*size));
}
// A car that has had enough: it burns, rolls out and is replaced later.
// Whether a burnt-out car may be taken away: once it is out of sight, or has
// lain there for half a minute. Until then it stays where it came to rest.
bool cleared(Entity& e,float dt){
 if(e.harm<50)return false;
 e.harm+=dt;const float X=e.x-x,Z=e.z-z,d=X*X+Z*Z,on=X*std::sin(angle)+Z*std::cos(angle);
 if(e.wreck<=2.f)e.wreck=2.f;
 return e.harm>99.f+30.f||(e.harm>99.f+4.f&&(d>130.f*130.f||(on<-14.f&&d>400.f)));
}
void ruin(Entity& e,float dx,float dz,float push){
 if(e.harm>=50)return;
 if(e.wreck<=0){e.home=e.dir;e.kx=std::sin(e.dir)*e.speed;e.kz=std::cos(e.dir)*e.speed;e.spin=0;}
 e.harm=99;e.wreck=7.f;e.kx+=dx*push;e.kz+=dz*push;e.spin=sat(e.spin+(rng.next()-.5f)*3.4f,-1.9f,1.9f);
 mark(e,e.x,e.z,-dx,-dz,16.f,{900.f,.9f,.7f,1.1f});if(e.marked<3)mark(e,e.x,e.z,std::sin(e.dir),std::cos(e.dir),13.f,{900.f,1.f,.8f,.8f});scatter(e.x,e.z,-dx,-dz,16.f,0x26282b);
 kills++;if(cruise)nearMiss.boom(180.f);
 blast(e.x,(real()?e.y:0.f)+.9f,e.z,1.f);
}
// Nothing solid between two points of the real city, or how far one gets.
float reachTo(float X,float Y,float Z,float dx,float dz,float far,Face* face=nullptr)const{
 if(!real()){
  // Buildings as they are drawn. The road is straight here, the picture bent.
  const auto b=Bends::sample(X,Z,regionX,regionZ);const float gx=X+b.x,gz=Z+b.z;float best=far;
  for(float t=0;t<best+30.f;t+=60.f)Wild::around(gx+dx*t,gz+dz*t,34.f,regionX,regionZ,[&](const Wild::Land& l,float ox,float oz){
   for(const auto& q:l.things){
    if(q.shape!=Wild::Wall||q.top<std::max(2.2f,Y)||q.hw+q.hd<1.f)continue;
    const float px=gx-ox-q.x,pz=gz-oz-q.z,on=-(px*dx+pz*dz),R=q.hw+q.hd;if(on<-R||on>best+R)continue;
    const float a=px*q.c-pz*q.s,o=px*q.s+pz*q.c,u=dx*q.c-dz*q.s,v=dx*q.s+dz*q.c;
    float t0=0,t1=best;int side=-1;
    auto slab=[&](float at,float way,float half,int k){if(std::abs(way)<1e-6f){if(std::abs(at)>half)t1=-1;return;}float n=(-half-at)/way,m=(half-at)/way;if(n>m)std::swap(n,m);if(n>t0){t0=n;side=k;}t1=std::min(t1,m);};
    slab(a,u,q.hw,0);slab(o,v,q.hd,1);if(t0>=t1||side<0||t0>=best)continue;
    best=t0;if(!face)continue;
    const float A=a+u*t0,O=o+v*t0;face->any=true;face->x=gx+dx*t0;face->z=gz+dz*t0;face->low=0;face->high=q.top;
    const float sign=(side?v:u)>0?-1.f:1.f,na=side?0.f:sign,no=side?sign:0.f;face->nx=na*q.c+no*q.s;face->nz=no*q.c-na*q.s;
    // Along the face, to the right of its outward normal: (nz,-nx).
    const float along=side?A*sign:-O*sign,half=side?q.hw:q.hd;face->left=half+along;face->right=half-along;
   }
  });
  return best;
 }
 const auto& c=Real::city();float best=far;
 for(float t=0;t<far+12.f&&t<best+24.f;t+=11.f)for(const auto& w:c.walls[c.bucket(X+dx*t,Z+dz*t)]){
  if(w.high<Y||w.low>Y)continue;
  const float ex=w.x1-w.x0,ez=w.z1-w.z0,den=dx*ez-dz*ex;if(std::abs(den)<1e-5f)continue;
  const float px=w.x0-X,pz=w.z0-Z,on=(px*ez-pz*ex)/den,o=(px*dz-pz*dx)/den;
  if(on>0&&o>=0&&o<=1&&on<best){best=on;
   if(face){const float L=std::max(.01f,std::hypot(ex,ez));float nx=-ez/L,nz=ex/L;const bool flip=nx*dx+nz*dz>0;if(flip){nx=-nx;nz=-nz;}
    // (nz,-nx) runs along the wall from its first point if it was not turned.
    const bool same=(nz*ex-nx*ez)>0;face->any=true;face->x=X+dx*on;face->z=Z+dz*on;face->nx=nx;face->nz=nz;face->low=w.low;face->high=w.high;face->left=same?o*L:(1-o)*L;face->right=same?(1-o)*L:o*L;}}
 }
 return best;
}
int sightTarget(float far,float wide)const{
 const float s=std::sin(angle),c=std::cos(angle);int pick=-1;float best=1e9f;
 for(int i=0;i<Count;i++){
  const auto& e=cars[i];if((e.type!=0&&e.type!=1)||e.harm>=50||(real()&&e.edge<0))continue;
  const float X=e.x-x,Z=e.z-z,on=X*s+Z*c,side=std::abs(X*c-Z*s);
  if(on<2.5f||on>far||side>wide+on*.085f)continue;
  const float up=real()?e.y-alt:0.f;if(std::abs(up)>4.f+on*.12f)continue;
  const float score=on+side*5.f;if(score>=best)continue;
  const float d=std::hypot(X,Z);if(reachTo(x,(real()?alt:0.f)+1.2f,z,X/d,Z/d,d)<d-2.f)continue;
  best=score;pick=i;
 }
 return pick;
}
void topple(const WorldDetail::PostRef& post,float dx,float dz){
 if(post.solid||down(post))return;
 Fallen n;static_cast<WorldDetail::PostRef&>(n)=post;const float way=(post.axis?dx:dz)<0?-1.f:1.f;
 n.dx=post.axis?way:0.f;n.dz=post.axis?0.f:way;n.sx=dx;n.sz=dz;n.slide=.8f;n.pace=16.f;
 fallen[felled++%Posts]=n;if(cruise)nearMiss.bonus(NearMiss::Boom,40.f);
}
// Burnt ground where a rocket went off, following the surface.
struct Scar {float x=0,z=0,size=0,age=99;std::array<float,13> y{};};
std::array<Scar,8> scars{};int scarred=0;
void explode(float X,float Y,float Z){
 constexpr float Kill=12.f,Reach=20.f;
 blast(X,Y,Z,3.1f);burst(X,Y-(real()?alt:0.f)+.6f,Z,0xffe2a0,36);
 {Scar q;q.x=X;q.z=Z;q.size=4.6f;q.age=0;for(int i=0;i<13;i++){const float a=i*.5235988f,r=i<12?q.size:0.f;q.y[i]=floorAt(X+std::sin(a)*r,Z+std::cos(a)*r,Y);}if(Y-q.y[12]<4.f)scars[scarred++%8]=q;}
 for(int i=0;i<Count;i++){
  auto& e=cars[i];if((e.type!=0&&e.type!=1)||(real()&&(e.edge<0||std::abs(e.y-Y)>9.f)))continue;
  const float dx=e.x-X,dz=e.z-Z,d=std::hypot(dx,dz);if(d>Reach)continue;
  if(e.type==1){kills++;if(cruise)nearMiss.boom(250.f);blast(e.x,2.4f,e.z,1.f);e.type=3;e.hp=-4;continue;}
  const float n=1.f/std::max(.3f,d),k=1.f-d/Reach;
  if(d<Kill){
   ruin(e,dx*n,dz*n,8.f+14.f*k);
   // Off the ground it goes, turning over, the nearer the higher.
   e.rise=std::max(e.rise,3.5f+9.5f*k*k);e.air=std::max(e.air,.01f);e.turn=(rng.next()<.5f?-1.f:1.f)*(1.6f+4.6f*k*rng.next());e.spin=(rng.next()-.5f)*3.6f;e.wreck=9.f;
  }else{
   if(e.wreck<=0){e.home=e.dir;e.kx=std::sin(e.dir)*e.speed;e.kz=std::cos(e.dir)*e.speed;e.spin=0;}
   e.wreck=std::max(e.wreck,2.2f);e.kx+=dx*n*16.f*k;e.kz+=dz*n*16.f*k;e.spin=sat(e.spin+(rng.next()-.5f)*3.f,-1.9f,1.9f);
   e.harm+=2.f;mark(e,e.x,e.z,-dx*n,-dz*n,9.f+10.f*k,{900.f,1.1f,.8f,1.2f});if(e.harm>=Tough)ruin(e,dx*n,dz*n,4.f);
  }
 }
 if(!real())for(int i=-3;i<=3;i++)for(int j=-3;j<=3;j++)WorldDetail::posts(X+i*4.f,Z+j*4.f,regionX,regionZ,[&](float dx,float dz,const WorldDetail::PostRef& p){
  const float ax=dx+i*4.f,az=dz+j*4.f,l=std::hypot(ax,az);if(l<13.f)topple(p,ax/std::max(.1f,l),az/std::max(.1f,l));});
 if(real()&&stands)for(auto& t:*stands)if(!t.gone){const float ax=t.x-X,az=t.z-Z,l=std::hypot(ax,az);if(l<(t.tree?11.f:14.f)&&std::abs(t.y-Y)<8.f)snap(t,ax/std::max(.1f,l),az/std::max(.1f,l),18.f-l,t.tree?50.f:40.f);}
 // Too close is too close.
 const float px=x-X,pz=z-Z,d=std::hypot(px,pz);
 if(d<13.f&&std::abs((real()?alt:0.f)-Y)<5.f){
  const float n=1.f/std::max(.3f,d),s=std::sin(angle),c=std::cos(angle),k=(13.f-d)*.75f;
  body.u+=(px*n*s+pz*n*c)*k;body.w+=(px*n*c-pz*n*s)*k*.5f;impact=.35f;flash=.25f;
  dent(-px*n,-pz*n,18.f-d,{700.f,.8f,.65f,.9f},x,z);hurt(22.f*(1.f-d/13.f));
 }
}
void snap(Stand& t,float dx,float dz,float push,float points){
 t.gone=true;t.dx=dx;t.dz=dz;t.push=push;if(cruise)nearMiss.bonus(NearMiss::Boom,points);
 burst(t.x,t.y-alt+.4f,t.z,t.tree?0x6fa04a:sun,8);
}
// The car against what stands beside the street.
void standing(){
 if(!stands||!real())return;
 const float s=std::sin(heading),c=std::cos(heading);
 for(auto& t:*stands){
  if(t.gone)continue;const float X=t.x-x,Z=t.z-z;if(X*X+Z*Z>7.f||std::abs(t.y-alt)>1.8f)continue;
  const float f=X*s+Z*c,r=X*c-Z*s,L=2.14f+t.r,W=.98f+t.r;if(std::abs(f)>L||std::abs(r)>W)continue;
  const float vX=body.u*s+body.w*c,vZ=body.u*c-body.w*s;
  const bool end=L-std::abs(f)<W-std::abs(r);float nx=end?s*(f<0?-1.f:1.f):c*(r<0?-1.f:1.f),nz=end?c*(f<0?-1.f:1.f):-s*(r<0?-1.f:1.f);
  const float into=vX*nx+vZ*nz;if(into<=0&&!(end?L-std::abs(f)>.05f:W-std::abs(r)>.05f))continue;
  // A lamp post shears off its bolts. A trunk breaks if it is thin enough for the speed.
  const Thing what=t.tree?Thing{1e9f,std::max(.10f,t.r),.6f,1.7f}:LampPost;const float needs=t.tree?6.f+t.size*1.35f:3.2f;
  touchX=x+s*sat(f,-1.7f,1.7f)*.8f+c*sat(r,-.7f,.7f);touchZ=z+c*sat(f,-1.7f,1.7f)*.8f-s*sat(r,-.7f,.7f);
  if(into>needs){
   const float left=std::sqrt(std::max(.04f,1.f-(needs*needs*(t.tree?.9f:.6f))/(into*into)));
   snap(t,nx,nz,into,t.tree?60.f:40.f);knock(into*(t.tree?.8f:1.f),nx,nz,true,false,what);
   body.u*=left;body.w*=left;speed=body.u;hops++;hop=std::min(1.f,.4f+into/40.f);
  }else{
   const float back=end?L-std::abs(f):W-std::abs(r);sx-=nx*back;sz-=nz*back;x=float(sx);z=float(sz);
   if(into>1.5f)knock(into,nx,nz,true,false,what);touchX=touchZ=1e9f;
   // Leaning on it with the engine brings it down after half a second.
   if(end&&pressing&&(t.lean+=1.f/60)>.5f){snap(t,nx,nz,4.f,20.f);continue;}
   if(into>0){const float ax=vX-nx*into*1.08f,az=vZ-nz*into*1.08f;body.u=ax*s+az*c;body.w=(ax*c-az*s)*.6f;speed=body.u;if(!end)scraping=body.pace()>4.f;}
  }
 }
}
void fight(float dt){
 for(auto& f:fires)f.age+=dt;
 if((calm+=dt)>5.f&&fragile&&stall<=0)health=std::min(100.f,health+4.f*dt);
 if(stall>0){stall-=dt;if(stall<=0){repair();flash=.2f;}}
 // Wrecks burn, and so does the player's engine when little is left of it.
 if((smoulder-=dt)<=0){smoulder=.13f;
  for(int i=0;i<slots;i++)if(cars[i].harm>=50&&cars[i].type==0&&std::hypot(cars[i].x-x,cars[i].z-z)<90.f)burst(cars[i].x,(real()?cars[i].y-alt:0.f)+1.2f,cars[i].z,rng.next()<.5f?0xff7a28u:0xffc65au,1);
  if(stall>0)burst(x+std::sin(angle)*1.4f,1.f,z+std::cos(angle)*1.4f,0xff7a28,2);
 }
 if(armed){
  gun-=dt;tube-=dt;
  const float s=std::sin(angle),c=std::cos(angle),base=real()?alt:0.f;
  if(trigger&&gun<=0&&stall<=0){
   gun=.095f;laser=.06f;shots++;const int t=sightTarget(125.f,2.6f);
   if(t>=0){
    auto& e=cars[t];const float up=e.type==1?2.49f:.85f+(real()?e.y-alt:0.f);aimX=e.x;aimY=up;aimZ=e.z;
    burst(e.x-s*1.6f,up,e.z-c*1.6f,sun,3);
    if(e.type==1){if(--e.hp<=0){kills++;if(cruise)nearMiss.boom(250.f);blast(e.x,up,e.z,1.f);e.type=3;e.hp=-4;}}
    else{pierce(e,x+s*2.1f,base+muzzle,z+c*2.1f);if((e.harm+=1.f)>=Tough)ruin(e,s,c,5.f);}
   }else{
    float d=std::min(90.f,reachTo(x,base+1.1f,z,s,c,90.f));
    if(stands&&real()){Stand* hit=nullptr;for(auto& q:*stands){if(q.gone)continue;const float X=q.x-x,Z=q.z-z,on=X*s+Z*c;if(on<3||on>=d||std::abs(X*c-Z*s)>.45f+on*.012f||std::abs(q.y-base)>3.f+on*.1f)continue;d=on;hit=&q;}
     if(hit){burst(hit->x-s*.3f,hit->y-base+1.2f,hit->z-c*.3f,hit->tree?0xb8925au:sun,3);if((hit->wear+=1.f)>=(hit->tree?9.f:5.f))snap(*hit,s,c,6.f,40.f);}}aimX=x+s*d;aimZ=z+c*d;aimY=1.1f;
    if(d<89.f)burst(aimX-s*.3f,1.1f,aimZ-c*.3f,sun,3);
    else if(!real())for(int k=1;k<9;k++){bool hit=false;const float o=k*7.f;WorldDetail::posts(x+s*o,z+c*o,regionX,regionZ,[&](float dx,float dz,const WorldDetail::PostRef& p){
     if(hit||p.solid||down(p)||std::abs(dx*c-dz*s)>.55f)return;hit=true;burst(x+s*o+dx,1.2f,z+c*o+dz,sun,8);topple(p,s,c);});if(hit)break;}
   }
  }
  if(launch&&tube<=0&&stall<=0){
   tube=1.1f;for(auto& r:rockets)if(r.life<=0){r={x+s*2.6f,base+1.05f,z+c*2.6f,s,c,70.f+std::max(0.f,body.u),2.1f,sightTarget(150.f,5.f)};break;}
  }
 }
 for(auto& r:rockets)if(r.life>0){
  r.life-=dt;
  if(r.aim>=0){const auto& e=cars[r.aim];const float X=e.x-r.x,Z=e.z-r.z,d=std::hypot(X,Z);
   if((e.type!=0&&e.type!=1)||e.harm>=50||X*r.dx+Z*r.dz<0)r.aim=-1;
   else{const float turn=std::min(1.f,dt*6.f);r.dx+=(X/d-r.dx)*turn;r.dz+=(Z/d-r.dz)*turn;const float n=1.f/std::max(.01f,std::hypot(r.dx,r.dz));r.dx*=n;r.dz*=n;
    const float up=(e.type==1?2.4f:.9f)+(real()?e.y:0.f);r.y+=(up-r.y)*std::min(1.f,dt*r.pace/std::max(4.f,d));}}
  Face face;const float go=r.pace*dt,wall=reachTo(r.x,r.y,r.z,r.dx,r.dz,go+1.f,&face);bool end=wall<=go+.4f||r.life<=0;
  r.x+=r.dx*std::min(go,wall);r.z+=r.dz*std::min(go,wall);
  const float ground=floorAt(r.x,r.z,r.y);
  if(ground>r.y+1.2f)end=true;else if(r.aim<0)r.y+=(ground+1.f-r.y)*std::min(1.f,dt*9.f);else r.y=std::max(r.y,ground+.5f);
  for(int i=0;i<Count&&!end;i++){const auto& e=cars[i];if((e.type==0||e.type==1)&&e.harm<50&&!(real()&&e.edge<0)&&std::hypot(e.x-r.x,e.z-r.z)<2.4f&&std::abs((real()?e.y:0.f)-r.y)<3.6f)end=true;}
  burst(r.x-r.dx*.8f,r.y-(real()?alt:0.f),r.z-r.dz*.8f,0xffd9a0,1);
  if(end){r.life=0;if(face.any&&wall<=go+.4f)breach(face,r.y,real()?std::max(ground,face.low):height(r.x,r.z),5.6f,4.3f);explode(r.x,r.y,r.z);}
 }
}
