#pragma once
#include "RoadSim.h"
#include "Mesh.h"

// The body and wheel meshes are shared by all instances. Build their normals
// in local space, before adding world positions up to 50 kilometres away.
namespace TrafficDetail {
struct Point { float x,y,z; };
constexpr uint32_t body=0x1000000, sill=0x1000001;
constexpr uint32_t stop=0x1000002,tailLight=0x1000003;
constexpr uint32_t trim=0x111621,glass=0x152940;
inline std::vector<ND::V> shape(int style,int lod=0){
 const bool hatch=style==1,van=style==5,wagon=style==2||van,coupe=style==3,taxi=style==4;
 const float length=coupe?2.19f:hatch?1.99f:wagon?2.29f:2.21f;
 const float roof=van?2.13f:wagon?1.65f:hatch?1.51f:coupe?1.29f:1.43f;
 const float belt=van?1.137f:wagon?1.03f:coupe?.89f:.965f;
 const float wide=wagon?1.03f:hatch?.948f:.997f;
 const float rear=(hatch||wagon)?-length+.13f:-length+.61f;
 const float top=van?rear+.09f:(hatch||wagon)?rear+.24f:rear+.69f;
 const float wind=van?.66f:coupe?.26f:.44f;
 std::vector<ND::V> mesh;
 mesh.reserve(lod==2?195:lod==1?630:2400);
 auto tri=[&](Point a,Point b,Point c,uint32_t rgb,int material,bool reverse=false){
  if(reverse)std::swap(b,c);
  Point u{b.x-a.x,b.y-a.y,b.z-a.z},v{c.x-a.x,c.y-a.y,c.z-a.z};
  float x=u.y*v.z-u.z*v.y,y=u.z*v.x-u.x*v.z,z=u.x*v.y-u.y*v.x;
  float inv=1.f/std::sqrt(x*x+y*y+z*z);
  for(auto p:{a,b,c})mesh.push_back({p.x,p.y,p.z,rgb,x*inv,y*inv,z*inv,uint32_t(material)});
 };
 auto quad=[&](Point a,Point b,Point c,Point d,uint32_t rgb,int material,bool reverse=false){
  tri(a,b,c,rgb,material,reverse);tri(c,d,a,rgb,material,reverse);
 };
 // The high-mounted stop lamp and taxi placard remain legible in long queues.
 float lampY=belt-.027f;
 quad({-.28f,lampY-.051f,-length-.024f},{-.28f,lampY,-length-.024f},
      {.28f,lampY,-length-.024f},{.28f,lampY-.051f,-length-.024f},stop,3);
 if(taxi){
  for(float s:{-1.f,1.f}){
   float z=-.14f+s*.176f;
   quad({-.377f,roof,z},{.377f,roof,z},{.307f,roof+.235f,z},{-.307f,roof+.235f,z},0xffd751,3,s<0);
   if(lod!=2){
    quad({s*.377f,roof,-.316f},{s*.307f,roof+.235f,-.316f},
         {s*.307f,roof+.235f,.036f},{s*.377f,roof,.036f},trim,4,s<0);
    quad({-.226f,roof+.083f,z+s*.01f},{.226f,roof+.083f,z+s*.01f},
         {.226f,roof+.16f,z+s*.01f},{-.226f,roof+.16f,z+s*.01f},trim,6,s<0);
   }
  }
  if(lod!=2)quad({-.307f,roof+.235f,-.316f},{-.307f,roof+.235f,.036f},
                  {.307f,roof+.235f,.036f},{.307f,roof+.235f,-.316f},trim,4);
 }
 auto stripe=[&](float s){
  if(!taxi&&!van)return;
  float x=s*.995f*wide;
  float y=belt-.28f;
  quad({x,y,-1.f},{x,y+.135f,-1.f},{x,y+.135f,.99f},{x,y,.99f},taxi?trim:0x40bfd8,4,s<0);
  if(!lod&&taxi)for(int i=0;i<6;i++){
   float z=-.94f+i*.32f;
   quad({x+s*.008f,y,z},{x+s*.008f,y+.136f,z},{x+s*.008f,y+.136f,z+.16f},
        {x+s*.008f,y,z+.16f},0xffefbc,4,s<0);
  }
  if(!lod&&van){
   float u=s*.918f*wide;
   quad({u,belt+.25f,top},{u,belt+.57f,top+.28f},{u,belt+.57f,-.25f},
        {u,belt+.25f,-.53f},0x2164ab,4,s<0);
  }
 };
 struct Section { float z,width,waist,crown,taper; };
 const Section profile[]={
  {-length,.931f,belt-.09f,belt-.025f,.824f},
  {rear,1.f,belt,belt+.042f,.816f},
  {top,.987f,belt,roof-.036f,van?.885f:.728f},
  {-.15f,.974f,belt-.015f,roof,van?.879f:.735f},
  {wind,.979f,belt-.037f,roof-.031f,van?.862f:.72f},
  {1.196f,1.f,belt-.084f,belt-.046f,.792f},
  {length-.31f,.994f,belt-.166f,belt-.142f,.776f},
  {length,.864f,belt-.285f,belt-.231f,.752f}
 };
 quad({-wide,.034f,-length},{-wide,.034f,length},{wide,.034f,length},{wide,.034f,-length},0x121727,6);
 if(lod){
  // Five slices retain the wheelbase, glass and roof landmarks. In the
  // distance each vehicle becomes a 60-triangle silhouette with lamps.
  constexpr int section[]={0,2,4,5,7};
  auto pt=[&](int j,float s,int level){
   auto p=profile[section[j]];
   if(level==0)return Point{s*p.width*wide*.94f,lod==2?.065f:.164f,p.z};
   if(level==1)return Point{s*p.width*wide*.971f,p.waist,p.z};
   return Point{s*wide*p.taper,p.crown,p.z};
  };
  for(int j=0;j<4;j++){
   bool screen=j==0||j==2;
   quad(pt(j,-1,2),pt(j+1,-1,2),pt(j+1,1,2),pt(j,1,2),screen?glass:body,screen?5:4);
   for(float s:{-1.f,1.f}){
    quad(pt(j,s,0),pt(j,s,1),pt(j+1,s,1),pt(j+1,s,0),sill,4,s<0);
    bool window=j<3&&!(van&&j<2);
    quad(pt(j,s,1),pt(j,s,2),pt(j+1,s,2),pt(j+1,s,1),window?glass:body,window?5:4,s<0);
   }
  }
  for(int j:{0,4})for(int k:{0,1})
   quad(pt(j,-1,k),pt(j,1,k),pt(j,1,k+1),pt(j,-1,k+1),k?body:sill,4,!j);
  for(float s:{-1.f,1.f}){
   float y=belt-.27f,z=-length-.016f;
   quad({s*.24f,y,z},{s*.836f,y+.029f,z},{s*.833f,y+.16f,z},
        {s*.26f,y+.074f,z},tailLight,3,s>0);
   float f=length+.016f;
   quad({s*.22f,y-.118f,f},{s*.747f,y-.09f,f},{s*.733f,y+.012f,f},
        {s*.27f,y-.047f,f},wagon?0xffe5a7:0xc1faff,3,s<0);
   if(lod==2)continue;
   stripe(s);
   quad({0,.383f,z},{s*.226f,.383f,z},{s*.226f,.52f,z},{0,.52f,z},0xf1debc,4,s>0);
   quad({0,.234f,z},{s*.78f,.23f,z},{s*.78f,.32f,z},{0,.329f,z},trim,6,s>0);
   quad({0,.212f,f},{s*.71f,.216f,f},{s*.57f,.393f,f},{0,.42f,f},trim,8,s<0);
   float r=wagon?.388f:hatch?.333f:.36f;
   for(float hub:{-length+.73f,length-.714f}){
    auto tire=[&](float x,int j){
     float t=j*(ND::RoadPi/4.f);
     return Point{s*x*wide,r*(1+std::cos(t)),hub+r*std::sin(t)};
    };
    for(int j=0;j<8;j++){
     Point a=tire(1.032f,j),b=tire(1.032f,j+1);
     quad(a,tire(.81f,j),tire(.81f,j+1),b,0x0a1014,6,s<0);
     tri(a,b,{s*wide*1.037f,r,hub},j%2?0x343848:0x101820,4,s<0);
    }
   }
  }
  ND::roundOff(mesh,0,mesh.size());
  return mesh;
 }
 for(float s:{1.f,-1.f}){
  stripe(s);
  auto at=[&](int section,int k){
   auto p=profile[section];
   const float side=s*p.width*wide,roofed=p.crown-p.waist>.2f?1.f:0.f;
   switch(k){
    case 0:return Point{0,.164f,p.z};
    case 1:return Point{side*.93f,.164f,p.z};
    case 2:return Point{side*.985f,.33f,p.z};
    case 3:return Point{side,p.waist-.20f,p.z};
    case 4:return Point{side*.985f,p.waist-.055f,p.z};
    case 5:return Point{side*.930f,p.waist,p.z};
    case 6:return Point{s*wide*(p.taper+.012f),p.crown-.050f*roofed,p.z};
    case 7:return Point{s*wide*(p.taper-.085f),p.crown+.006f,p.z};
    default:return Point{0,p.crown+.034f,p.z};
   }
  };
  constexpr int rows=8;
  for(int j=0;j<7;j++)for(int k=0;k<rows;k++){
   bool window=(k==5&&j>=(van?3:1)&&j<=4)||(k>=6&&(j==1||j==4));
   quad(at(j,k),at(j,k+1),at(j+1,k+1),at(j+1,k),
        window?glass:k==0?trim:k==1?sill:body,window?5:k==0?6:7,s<0);
  }
  // Pillars between the side windows and a dark cap line under the roof.
  for(int j:{2,3,4}){
   if(van&&j<4)continue;
   Point a=at(j,5),b=at(j,6);a.x+=s*.006f;b.x+=s*.006f;
   Point c=b,d=a;c.z+=.075f;d.z+=.075f;
   quad(a,b,c,d,trim,4,s<0);
  }
  for(int j:{0,7})for(int k=0;k<rows;k++)
   tri({0,.458f,profile[j].z},at(j,k),at(j,k+1),j?sill:trim,4,(j==0)!=(s<0));

  // Rear fascia, segmented running lights, lower valance and plates.
  auto tail=[&](float x,float y,float depth=.013f){
   return Point{s*x*wide,y,-length-depth};
  };
  auto nose=[&](float x,float y,float depth=.013f){
   return Point{s*x*wide,y,length+depth};
  };
  float y=belt-.258f;
  quad(tail(0,y+.045f),tail(.867f,y+.066f),tail(.85f,y+.15f),tail(0,y+.215f),body,4,s>0);
  quad(tail(coupe?0:.28f,y,.022f),tail(.89f,y+.033f,.022f),tail(.87f,y+.096f,.022f),tail(coupe?0:.28f,y+.036f,.022f),tailLight,3,s>0);
  if(hatch||wagon)
   quad(tail(.68f,y),tail(.87f,y),tail(.843f,y-.14f),tail(.73f,y-.14f),0xe91429,3,s<0);
  else
   quad(tail(.53f,y-.071f),tail(.85f,y-.044f),tail(.87f,y-.007f),tail(.5f,y-.04f),0xff5132,3,s>0);
  quad(tail(.21f,.392f),tail(0,.392f),tail(0,.52f),tail(.21f,.52f),0xf6ddb5,4,s<0);
  quad(tail(0,.248f),tail(.84f,.212f),tail(.9f,.34f),tail(0,.303f),body,4,s>0);
  quad(tail(.55f,.245f,.026f),tail(.793f,.245f,.026f),tail(.793f,.318f,.026f),tail(.55f,.318f,.026f),0x738da0,4,s>0);
  quad(tail(.58f,.26f,.036f),tail(.772f,.26f,.036f),tail(.772f,.303f,.036f),tail(.58f,.303f,.036f),trim,6,s>0);

  float lamp=belt-.369f;
  quad(nose(.29f,lamp-.038f),nose(.796f,lamp),nose(.805f,lamp+.096f),nose(.33f,lamp+.032f),wagon?0xffe5a7:0xc1faff,3,s<0);
  quad(nose(.717f,lamp-.092f),nose(.795f,lamp-.092f),nose(.795f,lamp),nose(.773f,lamp),0xffb436,3,s<0);
  quad(nose(0,.21f),nose(.73f,.21f),nose(.53f,.408f),nose(0,.434f),trim,8,s<0);
  quad(nose(0,.315f,.024f),nose(.44f,.31f,.024f),nose(.45f,.342f,.024f),nose(0,.353f,.024f),0x7993b6,4,s<0);
  quad(nose(.58f,.292f),nose(.789f,.292f),nose(.783f,.33f),nose(.636f,.33f),0xd1ffff,3,s<0);

  if(!lod){
   // Door gaps and handles follow the flank between the body sections.
   auto flank=[&](float z,float y){
    int k=0;while(k<5&&profile[k+1].z<z)k++;
    const auto &a=profile[k],&b=profile[k+1];
    const float t=(z-a.z)/(b.z-a.z),w=(a.width+(b.width-a.width)*t)*wide,crest=a.waist+(b.waist-a.waist)*t;
    const float in=y<crest-.20f?.985f+.015f*(y-.33f)/(crest-.53f):y<crest-.055f?1.f-.015f*(y-crest+.20f)/.145f:.985f-.055f*(y-crest+.055f)/.055f;
    return Point{s*(w*in+.013f),y,z};
   };
   auto patch=[&](float z0,float z1,float y0,float y1,uint32_t rgb,int mat){
    quad(flank(z0,y0),flank(z0,y1),flank(z1,y1),flank(z1,y0),rgb,mat,s<0);
   };
   const float low=.36f,crest=belt-.075f,front=wind+.30f,middle=-.16f,back=std::max(rear+.42f,-1.12f);
   for(float z:{front,middle,back}){
    patch(z-.008f,z+.008f,low,belt-.22f,0x05070a,6);
    patch(z-.008f,z+.008f,belt-.22f,crest,0x05070a,6);
   }
   for(float z:{middle,back})patch(z+.07f,z+.25f,belt-.165f,belt-.135f,0x1a2028,4);
  }

  // Window divider, rocker trim and swept wing mirror.
  quad({s*wide*.937f,belt-.014f,-.2f},{s*wide*.748f,roof,-.2f},
       {s*wide*.75f,roof,-.112f},{s*wide*.937f,belt-.014f,-.112f},trim,4,s<0);
  quad({s*wide*.932f,.166f,-.99f},{s*wide*.95f,.26f,-.99f},
       {s*wide*.95f,.26f,.99f},{s*wide*.932f,.166f,.99f},trim,4,s<0);
  Point inner{s*wide*.84f,belt,.58f},tip{s*wide*1.115f,belt+.07f,.62f};
  Point back{s*wide*1.092f,belt+.137f,.57f},front{s*wide*1.038f,belt+.095f,.784f};
  tri(inner,tip,back,glass,5,s>0);tri(inner,back,front,body,4,s<0);
  tri(inner,front,tip,sill,4,s<0);tri(front,back,tip,body,4,s>0);

  // Twelve-sided tread, inset sidewall and turbine-style alloy spokes.
  float radius=wagon?.388f:hatch?.333f:.36f;
  for(float z:{-length+.73f,length-.714f}){
   // The arch reads as an opening because it is darker than the body.
   const int bends=lod?10:16;
   for(int j=0;j<bends;j++){
    auto rim=[&](int i){float t=-.30f+i*(ND::RoadPi+.60f)/bends;
     return Point{s*wide*1.004f,radius+(radius+.062f)*std::sin(t),z+(radius+.062f)*std::cos(t)};};
    tri(rim(j),rim(j+1),{s*wide*1.004f,radius,z},0x07090d,6,s>0);
   }
   auto spoke=[&](int j,float r,float x){
    float t=j*(ND::RoadPi/6.f);
    return Point{s*x*wide,radius*(1+r*std::cos(t)),z+radius*r*std::sin(t)};
   };
   for(int j=0;j<12;j++){
    Point a=spoke(j,1,1.034f),b=spoke(j+1,1,1.034f);
    Point c=spoke(j,.686f,1.046f),d=spoke(j+1,.686f,1.046f);
    quad(a,spoke(j,1,.78f),spoke(j+1,1,.78f),b,0x0b0d16,6,s<0);
    quad(a,b,d,c,0x151923,6,s<0);
    if(lod){tri(c,d,{s*1.06f*wide,radius,z},j%2?0x333a4b:style==3?0xb89669:0xafbdc8,4,s<0);continue;}
    // Near cars: dark dish behind a polished lip and five tapered spokes.
    const uint32_t alloy=style==3?0xb89669:0xb4bfc8;
    tri(c,d,{s*1.030f*wide,radius,z},0x14171c,6,s<0);
    quad(c,d,spoke(j+1,.60f,1.052f),spoke(j,.60f,1.052f),alloy,4,s<0);
   }
   if(!lod)for(int j=0;j<5;j++){
    const uint32_t alloy=style==3?0xb89669:0xb4bfc8;
    auto at=[&](float turn,float r,float x){
     const float t=(j+turn)*ND::RoadPi*.4f;
     return Point{s*x*wide,radius*(1+r*std::cos(t)),z+radius*r*std::sin(t)};
    };
    quad(at(-.16f,.14f,1.062f),at(-.085f,.63f,1.050f),at(.085f,.63f,1.050f),at(.16f,.14f,1.062f),alloy,4,s<0);
    tri(at(-.5f,.17f,1.066f),at(.5f,.17f,1.066f),{s*1.07f*wide,radius,z},0x3a4048,4,s<0);
   }
  }
 }
 ND::roundOff(mesh,0,mesh.size());
 return mesh;
}
// Take the solid boost cones off the end of a car mesh and return soft light
// instead. As geometry they threw black shadows and mirrored as spikes.
inline void flames(std::vector<ND::V>& car,size_t first,const float* eye,std::vector<ND::V>& glow,float length=1.f,uint32_t tint=0x3fbfff){
 size_t cut=car.size();
 while(cut>=first+3&&car[cut-1].kind==3&&car[cut-1].rgb==ND::ice)cut-=3;
 for(size_t i=cut;i<car.size();){
  // Triangles of one jet share the apex, their third vertex.
  const Point tip{car[i+2].x,car[i+2].y,car[i+2].z};
  Point mid{0,0,0};size_t j=i;float count=0;
  for(;j<car.size()&&car[j+2].x==tip.x&&car[j+2].y==tip.y&&car[j+2].z==tip.z;j+=3)
   for(int k:{0,1}){mid.x+=car[j+k].x;mid.y+=car[j+k].y;mid.z+=car[j+k].z;count++;}
  mid={mid.x/count,mid.y/count,mid.z/count};
  const float r=1.5f*std::sqrt((car[i].x-mid.x)*(car[i].x-mid.x)+(car[i].y-mid.y)*(car[i].y-mid.y)+(car[i].z-mid.z)*(car[i].z-mid.z));
  const Point axis{tip.x-mid.x,tip.y-mid.y,tip.z-mid.z},look{eye[0]-mid.x,eye[1]-mid.y,eye[2]-mid.z};
  auto cross=[](Point a,Point b){return Point{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};};
  auto unit=[](Point a){const float l=1.f/std::max(1e-5f,std::sqrt(a.x*a.x+a.y*a.y+a.z*a.z));return Point{a.x*l,a.y*l,a.z*l};};
  const Point w=unit(cross(axis,look)),face=unit(look),up=cross(face,w);
  auto card=[&](Point centre,Point u,Point v,float v0,uint32_t kind,float power=1.f){
   auto at=[&](float a,float b){glow.push_back({centre.x+u.x*a+v.x*b,centre.y+u.y*a+v.y*b,centre.z+u.z*a+v.z*b,tint,a,b,power,kind});};
   at(-1,v0);at(1,v0);at(1,1);at(1,1);at(-1,1);at(-1,v0);
  };
  card(mid,{w.x*r,w.y*r,w.z*r},{axis.x*1.15f*length,axis.y*1.15f*length,axis.z*1.15f*length},0,94);
  const float R=r*3.4f;const Point out{mid.x+face.x*.08f,mid.y+face.y*.08f,mid.z+face.z*.08f};
  card(out,{w.x*R,w.y*R,w.z*R},{up.x*R,up.y*R,up.z*R},-1,95);
  // The light it throws on the road behind the car.
  card({mid.x+axis.x*.7f,.032f,mid.z+axis.z*.7f},{1.05f,0,0},{0,0,1.05f},-1,95,.26f);
  i=j;
 }
 car.resize(cut);
}
inline float bearing(const ND::Entity& car){
 float side=(car.target-car.lane)*(car.speed<0?-1.f:1.f);
 // The nose swings out and back over a four metre lane change.
 float yaw=car.turnLeft>0?0.f:std::copysign(std::sin(ND::sat(std::abs(side)*.25f,0.f,1.f)*ND::RoadPi)*.15f,side);
 return car.dir+(car.speed<0.f?ND::RoadPi:0.f)+yaw;
}
inline int styleFor(unsigned index){
 constexpr int types[]={0,2,4,3,1,5,0,1,3,2,0,1,4,3,5,2};
 return types[(index+(index>>4)*5u)&15u];
}
}
static void trafficCar(const ND::Entity& car,int index,std::vector<ND::V>& out,float time=0,int lod=0){
 if(car.type!=0)return;
 static const auto models=[](){
  std::array<std::vector<ND::V>,18> templates;
  for(int k=0;k<18;k++)templates[k]=TrafficDetail::shape(k%6,k/6);
  return templates;
 }();
 constexpr uint32_t colors[]={0x367fd6,0xb82743,0xd4dfef,0x483a79,0x159b83,0xeb9652,
                              0x253b58,0xaeb7c2,0xb8b25e,0x317680,0xd0c3bc,0x902d65,
                              0x30406d,0x39554f,0xc59c78,0xbc3d2e,0x999dac};
 const int style=TrafficDetail::styleFor(unsigned(index));
 const auto& model=models[std::clamp(lod,0,2)*6+style];
 const uint32_t paint=style==4?0xffbd16:style==5?(index&4?0xdce2e8:0x4078a1):colors[unsigned(index)%17u];
 const uint32_t shade=paint-((paint>>2)&0x3f3f3fu);
 const float side=car.turnLeft>0?1.f:(car.target-car.lane)*(car.speed<0?-1.f:1.f);
 const bool blink=std::abs(side)>.025f&&std::fmod(time+index*.123f,.72f)<.37f;
 const float a=TrafficDetail::bearing(car),sn=std::sin(a),cs=std::cos(a);
 const uint32_t lamps=car.braking?0xff3319:0x910f18;
 const uint32_t centre=car.braking?0xff3126:0x340714;
 for(const auto& p:model){
  uint32_t color=p.rgb==TrafficDetail::body?paint:p.rgb==TrafficDetail::sill?shade:
                 p.rgb==TrafficDetail::tailLight?lamps:p.rgb==TrafficDetail::stop?centre:p.rgb;
  if(p.kind==3&&blink&&p.x*side>0&&std::abs(p.x)>.46f&&std::abs(p.z)>1.9f)color=0xffa408;
  out.push_back({car.x+p.x*cs+p.z*sn,p.y,car.z+p.z*cs-p.x*sn,color,
                 p.nx*cs+p.nz*sn,p.ny,p.nz*cs-p.nx*sn,p.kind});
 }
}
// Projected contact and light falloff for cars on the road.
// A single low-cost blended draw handles the entire traffic group.
static void trafficGlow(const ND::Entity& car,float strength,std::vector<ND::V>& decals,uint32_t reflectedLight=0){
 if(car.type!=0||strength<=0)return;
 float a=TrafficDetail::bearing(car),sn=std::sin(a),cs=std::cos(a);
 uint32_t tint=reflectedLight?reflectedLight:car.braking?0xff3119:0x961d11;
 for(int i:{0,1,2,2,1,3}){
  float x=i&1?3.7f:-3.7f,z=i&2?14.f:-6.f;
  decals.push_back({car.x+x*cs+z*sn,.034f,car.z+z*cs-x*sn,tint,x,z,strength,19});
 }
}
