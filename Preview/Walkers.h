#pragma once
#include "Mesh.h"
#include "../Source/NeonDrive/RoadSim.h"
#include <cmath>
#include <vector>
#include <array>
#include <algorithm>

// People on the pavements. Nobody is simulated: where somebody is follows
// from the clock and a number for each stretch of pavement, so the same
// people are met again on the way back, and an empty street costs nothing.
struct Walkers {
 static constexpr int most=40;
 static constexpr float Block=250.f,From=19.f,Reach=212.f,Far=92.f;
 struct Person {float x,z,dir,range,step;uint32_t key;bool walking,phone,umbrella;float y=0;};
 // How busy the pavements are at this hour, 0 to 1.
 static float crowd(float hour,float rain){
  auto hump=[&](float at,float wide){float d=std::remainder(hour-at,24.f);return std::exp(-d*d/(wide*wide));};
  const float base=.12f+.46f*hump(8.3f,1.6f)+.42f*hump(12.5f,2.2f)+.70f*hump(18.8f,2.6f)+.34f*hump(21.8f,2.4f)+.26f*hump(15.f,4.f);
  return std::min(1.f,base)*(1.f-.42f*rain);
 }
 // The same in the real city: up and down the footways of every street here.
 static int downtown(const ND::Game& g,const ND::Game& view,double clock,float rain,float light,float sa,float ca,Person* out,int room){
  const auto& c=ND::Real::city();if(!c.ready||room<=0)return 0;
  const float busy=std::min(1.f,1.25f*crowd(g.hour,rain));int n=0;static std::vector<int> streets;streets.clear();
  constexpr float B=ND::Real::City::Bucket;const int r=int(Far/B)+1;
  for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++)for(const auto& s:c.segs[c.bucket(g.x+i*B,g.z+j*B)])streets.push_back(s.edge);
  std::sort(streets.begin(),streets.end());streets.erase(std::unique(streets.begin(),streets.end()),streets.end());
  for(int id:streets){
   const auto& e=c.edges[id];if(e.tunnel()||e.link()||e.bridge())continue;if((c.land||c.open)&&!c.settled(c.at(e,e.count/2).x,c.at(e,e.count/2).z))continue;
   float length=0;for(int k=0;k+1<e.count;k++)length+=std::hypot(c.at(e,k+1).x-c.at(e,k).x,c.at(e,k+1).z-c.at(e,k).z);
   if(length<16.f)continue;
   // Fewer people by the fast riverside roads, more where one walks anyway.
   const float want=e.fast()?0.f:busy*(e.kind<=1?.35f:e.kind==5?1.25f:1.f);const int slots=std::min(40,int(length/6.5f));
   for(int side:{-1,1})for(int q=0;q<slots;q++){
    const uint32_t key=ND::WorldDetail::hash(id*2+(side>0),q,977u);if(float(key%1000)*.001f>want)continue;
    const float pace=1.05f+.55f*float(key>>10&63)/63.f,phase=float(key>>16&1023)/1024.f,reach=length-5.f;const bool still=(key>>26)%6==0;
    const double t=still?phase:std::fmod(phase+clock*pace/(2*reach),1.0);const bool back=t>.5;float u=2.5f+reach*float(back?2-2*t:2*t);
    int k=0;float seg=0;for(;k+1<e.count;k++){seg=std::hypot(c.at(e,k+1).x-c.at(e,k).x,c.at(e,k+1).z-c.at(e,k).z);if(u<=seg||k+2==e.count)break;u-=seg;}
    const auto& a=c.at(e,k);const auto& b=c.at(e,k+1);const float w=std::min(1.f,u/std::max(.01f,seg)),fx=(b.x-a.x)/std::max(.01f,seg),fz=(b.z-a.z)/std::max(.01f,seg);
    float lane=e.width*.5f+(e.kind==5?-1.4f:.75f)+1.5f*float(key>>4&15)/15.f;
    float x=a.x+w*(b.x-a.x)+fz*lane*side,z=a.z+w*(b.z-a.z)-fx*lane*side;const float y=a.y+w*(b.y-a.y);
    if(std::abs(y-g.alt)>9.f&&std::hypot(x-g.x,z-g.z)<40.f)continue;
    // Out of the way of a car that comes close, always away from it.
    const float cx=x-g.x,cz=z-g.z,cd=std::hypot(cx,cz);
    if(cd<9.f&&std::abs(y-g.alt)<3.f){const float f=std::sin(g.angle),h=std::cos(g.angle),across=cx*h-cz*f,push=std::max(0.f,1.9f-std::abs(across))*ND::sat((9.f-cd)/4.f)*(across<0?-1.f:1.f);x+=h*push;z-=f*push;}
    const float X=x-view.x,Z=z-view.z,range=std::hypot(X,Z),depth=X*sa+Z*ca,lateral=X*ca-Z*sa;
    if(range>Far||depth<-9.f||std::abs(lateral)>(depth+14.f)*1.5f)continue;
    const auto under=c.ground(x,z,y+.4f);if(std::abs(under.y-y)>.7f||c.opens(id,x,y,z,.1f))continue;
    bool wall=false;for(const auto& s:c.walls[c.bucket(x,z)]){const float ux=s.x1-s.x0,uz=s.z1-s.z0,v=ND::sat(((x-s.x0)*ux+(z-s.z0)*uz)/std::max(1e-4f,ux*ux+uz*uz));if(s.high>y+1&&s.low<y+1&&std::hypot(x-s.x0-v*ux,z-s.z0-v*uz)<.45f){wall=true;break;}}
    if(wall)continue;
    float dir=std::atan2(fx,fz)+(back?ND::RoadPi:0.f);if(still)dir=std::atan2(-fz*side,fx*side);
    Person p{x,z,dir,range,still?0.f:float(std::fmod(clock*pace*1.32+phase*9,1.0)),key,!still,(key>>20)%(light<.35f?3:6)==0,rain>.12f&&(key>>23)%8!=0,under.y-.125f};
    if(n<room)out[n++]=p;
    else{int far=0;for(int o=1;o<n;o++)if(out[o].range>out[far].range)far=o;if(p.range<out[far].range)out[far]=p;}
   }
  }
  return n;
 }
 // g: the drive, in straight road coordinates. sa, ca: where the camera looks.
 static int gather(const ND::Game& g,const ND::Game& view,double clock,float rain,float light,float sa,float ca,Person* out,int room){
  if(g.real())return downtown(g,view,clock,rain,light,sa,ca,out,room);
  if(ND::WorldDetail::district(g.x,g.z,g.regionX,g.regionZ)<0||room<=0)return 0;
  const float busy=crowd(g.hour,rain);int n=0;
  constexpr int slots=30;
  const int ci=int(std::round(g.x/Block)),cj=int(std::round(g.z/Block));
  for(int axis=0;axis<2;axis++)for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++)for(int side:{-1,1}){
   // A stretch of pavement: along z for axis 0, along x for axis 1.
   const int line=(axis?cj:ci)+i,tile=int(std::floor((axis?g.x:g.z)/Block))+j;
   const float across=line*Block-(axis?g.z:g.x);
   if(std::abs(across)>Far+14)continue;
   const float mx=axis?tile*Block+125.f:line*Block,mz=axis?line*Block:tile*Block+125.f;
   if(ND::WorldDetail::district(mx,mz,g.regionX,g.regionZ)<0||!ND::drivable(mx,mz,g.regionX,g.regionZ))continue;
   for(int k=0;k<slots;k++){
    const uint32_t key=ND::WorldDetail::hash(line*2+axis,tile*2+(side>0),uint32_t(k)+811u+uint32_t(g.regionX*31+g.regionZ*17));
    if(float(key%1000)*.001f>busy)continue;
    const float pace=1.05f+.55f*float(key>>10&63)/63.f,phase=float(key>>16&1023)/1024.f;
    const bool still=(key>>26)%6==0;
    // There and back again, turning at the corners.
    double t=still?phase:std::fmod(phase+clock*pace/(2*Reach),1.0);
    const bool back=t>.5;const float u=From+Reach*float(back?2-2*t:2*t);
    const bool inner=(key>>27)%3==0;   // Along the shop windows.
    float lane=(inner?16.2f:11.95f)+.95f*float(key>>4&15)/15.f;
    // A car on the pavement: step aside towards the shops, sooner than it comes.
    const float wide=std::abs((axis?g.z:g.x)-line*Block),ahead=std::abs((axis?g.x:g.z)-(tile*Block+u));
    if(wide<21.f&&ahead<26.f&&((axis?g.z:g.x)-line*Block)*side>0){
     const float d=g.angle-(axis?ND::Quarter:0.f),half=.97f*std::abs(std::cos(d))+2.08f*std::abs(std::sin(d)),edge=wide+half;
     const float near=ND::sat((26.f-ahead)/18.f),soon=near*near*(3-2*near),safe=std::min(edge+.75f,17.3f);
     // Whoever is on the shop side of the car stays there; others go to the kerb.
     if(wide>lane&&edge>13.f)lane-=std::max(0.f,lane-std::max(10.5f,wide-half-.75f))*soon;
     else if(edge>10.f&&lane<safe)lane+=(safe-lane)*soon*ND::sat((edge-10.f)/.6f);
    }
    float x=axis?tile*Block+u:line*Block+side*lane,z=axis?line*Block+side*lane:tile*Block+u;
    float dir=(axis?ND::Quarter:0.f)+(back?ND::RoadPi:0.f);
    if(still)dir=axis?(side>0?ND::RoadPi:0.f):(side>0?-ND::Quarter:ND::Quarter);   // Looks at the street.
    if(std::abs(x-g.x)>Far||std::abs(z-g.z)>Far)continue;
    ND::Bends::pose(x,z,dir,g.regionX,g.regionZ);
    const float X=x-view.x,Z=z-view.z,range=std::hypot(X,Z),depth=X*sa+Z*ca,lateral=X*ca-Z*sa;
    if(range>Far||depth<-9.f||std::abs(lateral)>(depth+14.f)*1.5f)continue;
    Person p{x,z,dir,range,still?0.f:float(std::fmod(clock*pace*1.32+phase*9,1.0)),key,!still,(key>>20)%(light<.35f?3:6)==0,rain>.12f&&(key>>23)%8!=0};
    // Keep the nearest when there are too many.
    if(n<room)out[n++]=p;
    else{int far=0;for(int q=1;q<n;q++)if(out[q].range>out[far].range)far=q;if(p.range<out[far].range)out[far]=p;}
   }
  }
  return n;
 }
 static constexpr size_t cost(float range){return range<14.f?3400:range<38.f?1600:200;}
 static void draw(const Person& p,std::vector<ND::V>& out){
  static constexpr uint32_t coat[]={0x2b3a52,0x7a2e35,0x3f5b46,0xc9b38c,0x1f2328,0xb8562f,0x5a4a78,0xd8d5cc,0x31697a,0xc98f2b};
  static constexpr uint32_t legs[]={0x232a38,0x3b4a63,0x2a2522,0x54534f,0x1b1d22};
  static constexpr uint32_t hair[]={0x1a1412,0x3a241a,0x0f0f12,0x6b4a2c,0x8a8580};
  static constexpr uint32_t skin[]={0xe0b392,0xc8936c,0x9a6a48,0xf0c8a8};
  static constexpr uint32_t dome[]={0xd7373f,0x2f6fd0,0xf2c230,0x20252e,0x3aa77a,0xe67fae,0xe8ecef,0x7a4fc4};
  const uint32_t k=p.key;const float tall=.93f+.15f*float(k>>7&15)/15.f;
  const float s=std::sin(p.dir),c=std::cos(p.dir),ground=p.y+.125f;
  const int lod=p.range<14.f?0:p.range<38.f?1:2;
  // One box in the walker's own frame, tilted around the side axis.
  auto part=[&](float x,float y,float z,float w,float h,float d,uint32_t col,uint32_t mat=0,float tilt=0){
   const float ct=std::cos(tilt),st=std::sin(tilt);
   auto put=[&](float a,float b,float e,float nx,float ny,float nz){
    const float Y=b*ct-e*st,E=b*st+e*ct,lx=x+a,ly=(y+Y)*tall,lz=z+E;
    const float ny2=ny*ct-nz*st,nz2=ny*st+nz*ct;
    out.push_back({p.x+lx*c+lz*s,ground+ly,p.z+lz*c-lx*s,col,nx*c+nz2*s,ny2,nz2*c-nx*s,mat});
   };
   const float a=w*.5f,b=h*.5f,e=d*.5f;
   auto quad=[&](float nx,float ny,float nz,float ux,float uy,float uz,float vx,float vy,float vz){
    static constexpr float q[6][2]={{-1,-1},{1,-1},{1,1},{1,1},{-1,1},{-1,-1}};
    for(auto& i:q)put((nx+ux*i[0]+vx*i[1])*a,(ny+uy*i[0]+vy*i[1])*b,(nz+uz*i[0]+vz*i[1])*e,nx,ny,nz);
   };
   quad(1,0,0, 0,0,1, 0,1,0);quad(-1,0,0, 0,0,-1, 0,1,0);quad(0,0,1, -1,0,0, 0,1,0);quad(0,0,-1, 1,0,0, 0,1,0);quad(0,1,0, 1,0,0, 0,0,-1);
  };
  const uint32_t top=coat[k%10],low=legs[(k>>3)%5],head=hair[(k>>5)%5],face=skin[(k>>9)%4];
  const float swing=p.walking?.46f*std::sin(p.step*6.2831853f):0.f,bob=p.walking?.018f*std::abs(std::cos(p.step*6.2831853f)):0.f;
  const bool skirt=(k>>12)%5==0;
  // Rounded bodies: rings of points between two joints, with smooth normals.
  using P=std::array<float,3>;const int sides=lod==0?8:5;
  auto place=[&](P q,P n,uint32_t col){const float l=1.f/std::max(1e-5f,std::sqrt(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]));
   out.push_back({p.x+q[0]*c+q[2]*s,ground+q[1]*tall,p.z+q[2]*c-q[0]*s,col,(n[0]*c+n[2]*s)*l,n[1]*l,(n[2]*c-n[0]*s)*l,0});};
  auto limb=[&](P a,P b,float ax,float az,float bx,float bz,uint32_t col){
   for(int i=0;i<sides;i++){const float u=i*6.2831853f/sides,v=(i+1)*6.2831853f/sides;const P U{std::cos(u),0,std::sin(u)},V{std::cos(v),0,std::sin(v)};
    const P q[4]={{a[0]+U[0]*ax,a[1],a[2]+U[2]*az},{b[0]+U[0]*bx,b[1],b[2]+U[2]*bz},{b[0]+V[0]*bx,b[1],b[2]+V[2]*bz},{a[0]+V[0]*ax,a[1],a[2]+V[2]*az}};
    const float m=std::abs(b[1]-a[1])<.02f?1.f:0.f;const P nu{U[0]*(1-m),m,U[2]*(1-m)},nv{V[0]*(1-m),m,V[2]*(1-m)};
    place(q[0],nu,col);place(q[1],nu,col);place(q[2],nv,col);place(q[0],nu,col);place(q[2],nv,col);place(q[3],nv,col);}};
  auto ball=[&](P m,float rx,float ry,float rz,uint32_t col,float from=-1.f){
   const int rows=lod==0?5:3;for(int j=0;j<rows;j++)for(int i=0;i<sides;i++){
    auto at=[&](int J,int I){const float h=from+(1-from)*J/rows,r=std::sqrt(std::max(0.f,1-h*h)),u=I*6.2831853f/sides;return P{r*std::cos(u),h,r*std::sin(u)};};
    const P n[4]={at(j,i),at(j+1,i),at(j+1,i+1),at(j,i+1)};for(int k2:{0,1,2,0,2,3})place({m[0]+n[k2][0]*rx,m[1]+n[k2][1]*ry,m[2]+n[k2][2]*rz},n[k2],col);}};
  if(lod==2){
   part(0,.42f,0,.26f,.84f,.20f,low);part(0,1.12f,0,.38f,.58f,.22f,top);part(0,1.58f,0,.18f,.24f,.20f,head);
  }else{
   const float lean=p.walking?.03f:0.f,hip=.90f+bob,sh=1.40f+bob;
   for(int side:{-1,1}){
    // The knee bends while the foot comes forward, the heel lifts behind.
    const float a=swing*side*.92f,phase=p.step*6.2831853f+(side>0?0:3.1415927f),bend=p.walking?.12f+.62f*std::max(0.f,std::cos(phase)):.03f;
    const float kx=side*.088f,ky=hip-.43f*std::cos(a),kz=.43f*std::sin(a),fa=a-bend,fy=std::max(.07f,ky-.42f*std::cos(fa)),fz=kz+.42f*std::sin(fa);
    limb({side*.085f,hip,0},{kx,ky,kz},.082f,.090f,.058f,.064f,skirt?face:low);limb({kx,ky,kz},{kx,fy,fz},.058f,.062f,.040f,.044f,skirt?face:low);
    ball({kx,fy-.035f,fz+.055f},.046f,.045f,.125f,(k>>21&1)?0xe8e6e0:0x17181c);
    // Arms swing against the legs with a soft elbow.
    const bool holds=side>0&&(p.umbrella||p.phone);const float b=holds?.25f:-swing*side*.75f,eb=holds?1.75f:.28f+.25f*std::abs(swing);
    const float ex=side*.225f,ey=sh-.045f-.27f*std::cos(b),ez=.27f*std::sin(b)+lean,hx=side*(holds?.15f:.215f),hy=ey-.25f*std::cos(b+eb),hz=ez+.25f*std::sin(b+eb);
    limb({side*.185f,sh-.03f,lean},{ex,ey,ez},.056f,.060f,.045f,.048f,top);limb({ex,ey,ez},{hx,hy,hz},.045f,.048f,.032f,.034f,(k>>22)%3?top:face);ball({hx,hy-.03f,hz},.036f,.055f,.040f,face);
    ball({side*.170f,sh-.035f,lean},.070f,.066f,.078f,top);
   }
   if(skirt)limb({0,.56f+bob,0},{0,.98f+bob,0},.215f,.175f,.140f,.110f,low);else limb({0,.84f+bob,0},{0,1.0f+bob,0},.150f,.115f,.148f,.110f,low);
   const bool coatLong=(k>>24&3)==0;
   limb({0,(coatLong?.70f:.93f)+bob,0},{0,1.12f+bob,lean*.4f},coatLong?.185f:.160f,coatLong?.140f:.118f,.150f,.108f,top);
   limb({0,1.12f+bob,lean*.4f},{0,1.32f+bob,lean},.150f,.108f,.185f,.120f,top);limb({0,1.32f+bob,lean},{0,sh+.03f,lean},.185f,.120f,.075f,.070f,top);
   limb({0,sh,lean},{0,1.50f+bob,lean+.01f},.050f,.052f,.047f,.050f,face);
   const float nod=p.phone?.035f:0.f;
   ball({0,1.590f+bob,lean+.015f+nod},.077f,.112f,.094f,face);
   ball({0,1.612f+bob,lean-.008f+nod*.6f},.087f,.108f,.100f,head,.05f);ball({0,1.600f+bob,lean-.035f+nod*.4f},.084f,.105f,.080f,head,-.55f);
   if((k>>25&3)==0)limb({0,1.40f+bob,lean-.075f},{0,1.62f+bob,lean-.055f},.065f,.030f,.080f,.050f,head); // Long hair.
   if((k>>14)%4==0){limb({0,1.0f+bob,-.155f+lean},{0,1.36f+bob,-.150f+lean},.135f,.065f,.120f,.055f,coat[(k>>17)%10]);ball({0,1.36f+bob,-.150f+lean},.120f,.045f,.055f,coat[(k>>17)%10],0.f);}
   if(p.phone&&!p.umbrella)part(.15f,1.30f+bob,.34f,.075f,.14f,.012f,0xbfe6ff,3,-.35f);
  }
  if(p.umbrella){
   const float x0=.17f,z0=.12f,y0=1.98f+bob,r=.60f;const uint32_t shade=dome[(k>>13)%8];
   if(lod<2)part(x0,1.62f+bob,z0,.022f,.82f,.022f,0x30343a);
   const int ribs=lod?6:8;
   auto rim=[&](int i,float h,float R,float& X,float& Y,float& Z){const float a=i*6.2831853f/ribs;const float lx=x0+R*std::cos(a),lz=z0+R*std::sin(a);X=p.x+lx*c+lz*s;Y=ground+h*tall;Z=p.z+lz*c-lx*s;};
   for(int i=0;i<ribs;i++){
    float A[3],B[3],C[3];rim(0,y0+.24f,0,A[0],A[1],A[2]);rim(i,y0,r,B[0],B[1],B[2]);rim(i+1,y0,r,C[0],C[1],C[2]);
    const float a=(i+.5f)*6.2831853f/ribs,lx=std::cos(a)*.37f,lz=std::sin(a)*.37f,nx=lx*c+lz*s,nz=lz*c-lx*s;
    const uint32_t tone=(i&1)&&(k>>19)%3==0?0xf1f3f4:shade;
    for(auto* q:{A,C,B})out.push_back({q[0],q[1],q[2],tone,nx,.93f,nz,14});
    for(auto* q:{A,B,C})out.push_back({q[0],q[1]-.004f,q[2],tone,-nx,-.93f,-nz,14});
   }
  }
 }
};
