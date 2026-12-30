#pragma once
#include "RoadSim.h"
#include "Mesh.h"

// Local-space coachwork is immutable. Only wheel rotation, suspension roll,
// steering and the exhaust plume change between frames.
namespace GarageDetail {
using ND::V;
struct P {float x,y,z;};
constexpr uint32_t carbon=0x121823,metal=0xa1b1c0,smoke=0x122238,red=0xff1c30;
struct Body {
 uint32_t paint,accent,rim;
 float width,back,front,belt,roof,nose;
 float rearGlass,rearPillar,frontPillar,cowl,canopy;
 float tyre,rearAxle,frontAxle;
 int spokes;
};
// Measurements in metres; glass and axle stations use signed +Z forward.
constexpr Body shapes[]={
 {0xd41c27,0x242937,0xa1b4c3,.915f,1.92f,1.96f,.964f,1.49f,.645f,-1.72f,-1.48f,.36f,1.12f,.78f,.336f,-1.21f,1.18f,6},
 {0x215bd5,0xffcf55,0xe2b951,.982f,2.17f,2.19f,1.018f,1.456f,.758f,-1.54f,-.91f,.38f,1.13f,.741f,.373f,-1.34f,1.35f,10},
 {0xf3f2e9,0x9c4530,0xbecbd6,.924f,1.91f,2.045f,.798f,1.19f,.524f,-1.25f,-.92f,.192f,.77f,.782f,.324f,-1.22f,1.23f,5},
 {0x8737c6,0x22243c,0xe4c99c,1.025f,2.201f,2.27f,.931f,1.296f,.62f,-1.641f,-.735f,.305f,1.12f,.717f,.365f,-1.396f,1.355f,6},
 {0xb0bed0,0x354a5f,0xd4e0ec,1.003f,2.355f,2.47f,.937f,1.326f,.672f,-1.973f,-.974f,.137f,.926f,.708f,.378f,-1.473f,1.452f,10},
 {0x0e865f,0x9dedcc,0xabb3c2,.99f,2.286f,2.24f,1.03f,1.446f,.73f,-2.113f,-1.765f,.411f,1.174f,.777f,.367f,-1.424f,1.37f,7},
 {0xffb717,0x181820,0x838d97,1.052f,2.298f,2.42f,.994f,1.332f,.786f,-1.769f,-.886f,.025f,.846f,.733f,.396f,-1.46f,1.471f,5},
 {0x222532,0xb5c0cc,0xdce2e8,1.084f,2.377f,2.43f,1.236f,1.885f,.925f,-2.19f,-1.87f,.432f,1.192f,.831f,.442f,-1.447f,1.472f,12},
 {0xb67247,0x262734,0x78604a,1.097f,2.58f,2.512f,1.307f,1.984f,1.026f,-.73f,-.652f,.498f,1.132f,.849f,.463f,-1.593f,1.57f,8},
 {0x18d8e7,0x142139,0xb2d8df,1.128f,2.287f,2.39f,.82f,1.118f,.405f,-1.624f,-.591f,.436f,1.431f,.615f,.383f,-1.398f,1.432f,5},
 {0xf3f5f7,0xeb3826,0x516090,1.136f,2.342f,2.421f,.874f,1.071f,.343f,-1.833f,-.7f,.527f,1.492f,.469f,.38f,-1.411f,1.388f,9}
};
struct Wheel {size_t start,end;float z;};
struct Jet {float x,y,z,r;};
struct Model {
 int id;
 Body b;
 std::vector<V> mesh;
 Wheel wheels[4]{};
 Jet jets[4]{};
 int jetCount=0;
 float floor;
 explicit Model(int n):id(n),b(shapes[n-1]),floor(n==9?.279f:n==8?.237f:n>=10?.086f:.136f){
  mesh.reserve(6700);
  shell();fascia();equipment();ND::roundOff(mesh,0,mesh.size());
  for(int k=0;k<4;k++)wheel(k);
 }
 void tri(P a,P b1,P c,uint32_t paint,uint32_t mat=7,bool reverse=false){
  if(reverse)std::swap(b1,c);
  P u{b1.x-a.x,b1.y-a.y,b1.z-a.z},v{c.x-a.x,c.y-a.y,c.z-a.z};
  float x=u.y*v.z-u.z*v.y,y=u.z*v.x-u.x*v.z,z=u.x*v.y-u.y*v.x;
  float area=x*x+y*y+z*z;
  if(area<1.e-13f)return;
  float inv=1.f/std::sqrt(area);
  for(auto pt:{a,b1,c})mesh.push_back({pt.x,pt.y,pt.z,paint,x*inv,y*inv,z*inv,mat});
 }
 void q(P a,P b1,P c,P d,uint32_t paint,uint32_t mat=7,bool reverse=false){
  tri(a,b1,c,paint,mat,reverse);tri(c,d,a,paint,mat,reverse);
 }
 void block(float x,float y,float z,float w,float h,float d,uint32_t color,uint32_t kind=4,float pitch=0){
  float c=std::cos(pitch),s=std::sin(pitch);
  auto p=[&](int k){
   float v=(k&2?.5f:-.5f)*h,u=(k&4?.5f:-.5f)*d;
   return P{x+(k&1?.5f:-.5f)*w,y+v*c+u*s,z+u*c-v*s};
  };
  for(int dim=0;dim<3;dim++){
   int a=1<<dim,u=1<<((dim+1)%3),v=1<<((dim+2)%3);
   q(p(0),p(v),p(v|u),p(u),color,kind);
   q(p(a),p(a|u),p(a|u|v),p(a|v),color,kind);
  }
 }
 void shell(){
  struct Slice {float z,w,h,c,t;};
  float h=b.belt,t=b.canopy,top=b.roof;
  float mid=.5f*(b.rearPillar+b.frontPillar);
  bool racer=id>=10;
  Slice spans[]={
   {-b.back,.936f,h-.026f,h+.023f,.836f},
   {-b.back+.122f,.989f,h+.035f,h+.059f,.851f},
   {b.rearGlass,1.f,h+.034f,h+.063f,.825f},
   {b.rearPillar,.998f,h-.007f,top-.036f,t+.023f},
   {mid,.968f,h-.037f,top,t},
   {b.frontPillar,.973f,h-.043f,top-.027f,t-.017f},
   {b.cowl,1.f,h-.071f,h-.035f,.784f},
   {b.front-.564f,.983f,(h+b.nose)*.5f,(h+b.nose)*.48f,.775f},
   {b.front-.205f,.957f,b.nose+.072f,b.nose+.093f,.755f},
   {b.front,.867f,b.nose-.018f,b.nose+.024f,.735f}
  };
  for(float s:{-1.f,1.f}){
   auto point=[&](int j,int k){
    Slice a=spans[j];
    float x=s*b.width;
    switch(k){
     case 0:return P{0,floor,a.z};
     case 1:return P{x*a.w*.894f,floor,a.z};
     case 2:return P{x*a.w*.981f,floor+.09f,a.z};
     case 3:return P{x*a.w,a.h-.112f,a.z};
     case 4:return P{x*a.w*.946f,a.h,a.z};
     case 5:return P{x*.873f,a.h+.012f,a.z};
     case 6:return P{x*a.t,a.c,a.z};
     case 7:return P{x*(a.t-.047f),a.c+.018f,a.z};
     default:return P{0,a.c+.039f,a.z};
    }
   };
   for(int j=0;j<9;j++)for(int k=0;k<8;k++){
    bool cabin=j>=2&&j<=5;
    bool window=(k==5&&cabin)||(k==7&&(j==2||j==5));
    bool bed=id==9&&j<2&&k>=6;
    if(id==3&&j>=2&&j<=4&&k>=5)continue;
    if(racer&&j==2)window=false;
    bool black=(id==1||id==8)&&j>=3&&j<=4&&k>=6;
    uint32_t color=window?smoke:bed||black||k<=1?carbon:b.paint;
    if(id==11&&k==5&&!cabin)color=0x284e8d;
    if(racer&&k==1)color=b.accent;
    q(point(j,k),point(j,k+1),point(j+1,k+1),point(j+1,k),color,
      window?5u:k==0?6u:bed?8u:7u,s<0);
   }
   for(int j:{0,9})for(int k=0;k<8;k++)
    tri({0,(floor+spans[j].h)*.5f,spans[j].z},point(j,k),point(j,k+1),
        k<=1?carbon:b.paint,7,(j==0)!=(s<0));
   if(id==7||id==11){
    for(int j=0;j<9;j++){
     if(j==5||(j==2&&id!=11))continue;
     auto strip=[&](int m,float x){
      auto a=spans[m];
      return P{s*x,a.c+.048f-.021f*x/((a.t-.047f)*b.width),a.z};
     };
     float l=id==7?.047f:.11f,r=id==7?.282f:.181f;
     q(strip(j,r),strip(j,l),strip(j+1,l),strip(j+1,r),b.accent,4,s<0);
    }
   }
   // Bright sill, B-pillar, side glass trim and a shaped door mirror.
   if(id==1||id==2||id==6||id==8||id==9){
    P low=point(4,5),high=point(4,6);
    low.x+=.014f*s;high.x+=.014f*s;
    auto back=low,cap=high;back.z-=.094f;cap.z-=.094f;
    q(back,cap,high,low,carbon,4,s<0);
   }
   float x=s*b.width,z=b.frontPillar+.18f;
   block(x*.963f,h+.047f,z,.292f,.089f,.093f,carbon);
   block(x*1.088f,h+.107f,z,.194f,.129f,.219f,id==8?metal:b.paint,7);
   block(x*1.088f,h+.104f,z-.113f,.16f,.093f,.018f,smoke,5);
   block(x*.94f,floor+.036f,0,.142f,.087f,b.frontAxle-b.rearAxle-.51f,id==8?metal:carbon);
   if(id==2||id==6||id==11)
    q({x*.998f,.277f,-.94f},{x*.999f,.338f,-.94f},{x, .482f,1.04f},{x,.33f,1.04f},b.accent,7,s<0);
  }
 }
 void exhaust(float x,float y,float radius){
  auto p=[&](int i,float r,float d){
   float a=i*(ND::RoadPi/6);
   return P{x+std::cos(a)*r,y+std::sin(a)*r,-b.back-d};
  };
  jets[jetCount++]={x,y,-b.back-.136f,radius*.84f};
  for(int j=0;j<12;j++){
   P a=p(j,radius,.101f),bb=p(j+1,radius,.101f);
   P c=p(j+1,radius*.81f,.135f),d=p(j,radius*.81f,.135f);
   q(a,bb,c,d,metal,4,true);
   tri(c,d,{x,y,-b.back-.082f},0x030710,6);
  }
 }
 void fascia(){
  float h=b.belt,w=b.width;
  float lamp=h-.154f;
  for(float s:{-1.f,1.f}){
   auto r=[&](float x,float y,float depth=.048f){return P{x*w*s,y,-b.back-depth};};
   auto f=[&](float x,float y,float depth=.04f){return P{x*w*s,y,b.front+depth};};
   auto line=[&](float x,float y,float u,float v,float thickness,uint32_t color=red,uint32_t mat=3){
    q(r(x,y),r(x,y+thickness),r(u,v+thickness),r(u,v),color,mat,s<0);
   };
   // Recessed rear valance, plate surround, splitter and diffuser vanes.
   q(r(0,floor,.03f),r(0,floor+.24f,.032f),r(.896f,floor+.26f,.029f),
     r(.864f,floor-.008f,.027f),0x101624,8,s<0);
   q(r(0,lamp-.12f,.014f),r(0,lamp+.113f,.014f),
     r(.915f,lamp+.103f,.013f),r(.91f,lamp-.12f,.013f),id==9?b.paint:carbon,8,s<0);
   line(0,floor+.016f,.86f,floor+.037f,.032f,id==5||id==8?metal:b.accent,4);
   int fins=id>=10?4:2;
   for(int k=0;k<fins;k++)block(s*(.102f+k*.123f),floor+.039f,-b.back-.017f,.033f,.135f,.238f,0x324055);
   if(id==3||id==4){
    // Circular LED bezels with recessed dark centres.
    for(int ring=0;ring<(id==4?2:1);ring++){
     float x=ring?.513f:.756f;
     float radius=ring?.086f:.103f;
     auto pt=[&](int j,float scale){
      float t=j*ND::RoadPi/8;
      return r(x+std::cos(t)*radius*scale,lamp+std::sin(t)*radius*scale,.057f);
     };
     for(int k=0;k<16;k++)q(pt(k,1),pt(k+1,1),pt(k+1,.56f),pt(k,.56f),red,3,s>0);
    }
    if(id==3)line(.32f,lamp-.038f,.66f,lamp,.045f);
   }else if(id==7){
    for(int k=0;k<3;k++){
     float x=.403f+k*.175f;
     line(x,lamp-.084f,x+.115f,lamp-.084f,.168f);
    }
   }else if(id==9||id==6){
    line(.754f,lamp-.265f,.89f,lamp-.265f,.37f);
    line(.49f,lamp+.023f,.754f,lamp+.023f,.076f);
    q(r(.77f,lamp-.159f,.059f),r(.77f,lamp-.106f,.059f),
      r(.89f,lamp-.106f,.059f),r(.89f,lamp-.159f,.059f),0xffb23a,3,s<0);
   }else if(id==10||id==2){
    for(int j=0;j<3;j++){
     float y=lamp+.062f-j*.073f;
     line(.392f+.076f*j,y-.035f,.897f,y+.016f,.032f,j==1?0xff5428:red);
    }
   }else if(id==11){
    line(.655f,lamp-.184f,.87f,lamp-.121f,.178f,0xfc2722);
    line(.606f,lamp+.017f,.897f,lamp+.058f,.034f,0xff6730);
   }else{
    line(0,lamp,.57f,lamp+.013f,id==8?.064f:.032f);
    line(.57f,lamp+.013f,.894f,lamp+.065f,.049f);
    line(.601f,lamp-.074f,.876f,lamp+.026f,.041f);
    if(id==1)line(.81f,lamp-.144f,.886f,lamp-.115f,.154f);
   }
   if(id==10)exhaust(s*.154f,h-.274f,.103f);
   else if(id==6)exhaust(s*.114f,floor+.147f,.098f);
   else if(id==2||id==4||id==5||id==7||id==8){
    exhaust(s*w*.586f,floor+.134f,.079f);
    exhaust(s*w*.771f,floor+.143f,.085f);
   }else exhaust(s*w*.704f,floor+.141f,id==9?.097f:.087f);
   float n=b.nose;
   q(f(0,floor+.055f),f(.687f,floor+.053f),f(.435f,n-.173f),f(0,n-.154f),0x0b0e17,8,s<0);
   q(f(.36f,n-.143f),f(.81f,n-.104f),f(.809f,n-.037f),f(.46f,n-.093f),id==9?0xffdea8:0xb6f9ff,3,s<0);
   q(f(0,floor),f(.882f,floor),f(.847f,floor+.05f),f(0,floor+.049f),carbon,4,s<0);
  }
  if(id!=10&&id!=11){
   float y=.5f*(lamp+floor+.046f);
   block(0,y,-b.back-.043f,.525f,.171f,.043f,carbon);
   block(0,y,-b.back-.071f,.486f,.14f,.026f,0xf3e6b4);
   // Small stamped number bars, unique to the model.
   for(int j=0;j<7;j++){
    float x=-.18f+j*.06f,height=(j+id)%3?.077f:.052f;
    q({x,y-.035f,-b.back-.089f},{x,y-.035f+height,-b.back-.089f},
      {x+.029f,y-.035f+height,-b.back-.089f},{x+.029f,y-.035f,-b.back-.089f},carbon,6);
   }
  }
  block(0,h-.037f,-b.back-.048f,.38f,.029f,.033f,0xff3133,3);
 }
 void wing(float height,float width,float z,float depth,uint32_t color){
  block(0,height,z,width,.069f,depth,color,7,.084f);
  for(float s:{-1.f,1.f}){
   block(s*width*.347f,.5f*(height+b.belt),z,.057f,height-b.belt,.127f,carbon,4,-.08f);
   block(s*width*.5f,height+.019f,z,.036f,.206f,depth+.069f,b.accent,7);
  }
 }
 void equipment(){
  float top=b.roof;
  switch(id){
   case 1:
    block(0,top-.024f,b.rearPillar-.116f,1.657f,.089f,.471f,carbon,4,.08f);
    block(0,top-.049f,b.rearPillar-.354f,.87f,.033f,.026f,red,3);
    break;
   case 2:
    wing(1.414f,1.943f,-1.974f,.285f,b.paint);
    block(0,top+.093f,.052f,.52f,.135f,.485f,b.paint,7,-.059f);
    block(0,top+.097f,.303f,.432f,.068f,.044f,carbon);
    for(int s:{-1,1})block(1.014f*s,.229f,-1.744f,.235f,.329f,.056f,0xcc2c24);
    break;
   case 3:
    // Low open cabin with twin headrests, padded rear bulkhead and chrome hoops.
    block(0,.566f,-.491f,1.58f,.277f,1.652f,carbon);
    block(0,.803f,-1.103f,1.63f,.149f,.318f,b.paint,7);
    block(0,.786f,.414f,1.61f,.169f,.718f,carbon);
    for(int s:{-1,1}){
     float x=.406f*s;
     block(x,.843f,-.646f,.563f,.483f,.192f,b.accent,4,.181f);
     block(x,1.13f,-.689f,.372f,.204f,.173f,b.accent);
     for(int j:{-1,1})block(x+j*.241f,1.012f,-.885f,.064f,.374f,.067f,metal);
     block(x,1.215f,-.885f,.534f,.067f,.069f,metal);
     block(.789f*s,.834f,-.49f,.082f,.132f,1.54f,b.paint,7);
    }
    block(0,top+.009f,b.frontPillar,1.427f,.058f,.069f,carbon);
    break;
   case 4:wing(1.361f,2.127f,-1.978f,.334f,carbon);break;
   case 5:
    block(0,b.belt+.063f,-b.back+.064f,1.776f,.057f,.119f,metal,4,.16f);
    break;
   case 6: case 8:
    for(int s:{-1,1}){
     block(s*.703f,top+.075f,-.662f,.062f,.07f,2.053f,id==6?carbon:metal);
     for(int j:{-1,1})block(s*.704f,top+.027f,-.662f+j*.826f,.074f,.091f,.13f,carbon);
    }
    block(0,top-.012f,b.rearPillar-.141f,1.721f,.094f,.438f,b.paint,7);
    block(0,top-.044f,b.rearPillar-.365f,.71f,.049f,.027f,red,3);
    break;
   case 7:
    block(0,b.belt+.076f,-b.back+.064f,1.895f,.096f,.198f,carbon,4,.113f);
    block(0,b.belt-.017f,1.295f,.634f,.174f,.721f,carbon,4,-.126f);
    break;
   case 9:
    // Ribbed tonneau, bed rails and expedition light rack.
    for(int s:{-1,1}){
     block(s*.964f,1.397f,-1.654f,.146f,.112f,1.824f,carbon);
     block(s*.817f,1.692f,-.911f,.102f,.658f,.115f,carbon);
     block(s*.814f,1.702f,-1.215f,.103f,.782f,.101f,metal,4,-.86f);
    }
    for(int j=0;j<8;j++)block(0,1.394f,-.847f-j*.211f,1.718f,.033f,.047f,0x38404e);
    block(0,2.017f,-.894f,1.831f,.145f,.149f,carbon);
    for(int k=-3;k<=3;k++)block(k*.218f,2.032f,-.983f,.166f,.081f,.038f,k%2?0xff8a2e:0xffffcd,3);
    break;
   case 10:
    wing(1.041f,2.157f,-2.067f,.209f,carbon);
    for(int i=0;i<7;i++)block(0,.929f+i*.037f,-1.512f+i*.124f,1.274f-i*.046f,.046f,.125f,carbon,4,.195f);
    break;
   case 11:
    wing(1.365f,2.226f,-2.114f,.332f,carbon);
    for(float s:{-1.f,1.f}){
     float x=.026f*s;
     q({x,.884f,-2.081f},{x,1.35f,-2.111f},{x,1.119f,.11f},{x,.941f,-.6f},b.paint,7,s<0);
     q({x,1.338f,-2.113f},{x,1.388f,-2.113f},{x,1.128f,.101f},{x,1.083f,.101f},b.accent,4,s<0);
     for(int j=0;j<4;j++)block(s*.856f,.953f,-1.95f+j*.114f,.304f,.029f,.058f,carbon);
    }
    break;
  }
 }
 void wheel(int k){
  float s=k<2?-1.f:1.f,r=b.tyre,z=k%2?b.frontAxle:b.rearAxle;
  float x=b.width+.042f,lip=id==9?.55f:id==8?.724f:id>=10?.819f:.757f;
  wheels[k]={mesh.size(),0,z};
  auto point=[&](float where,float radius,float a){
   return P{s*(x+where),r+r*radius*std::cos(a),z+r*radius*std::sin(a)};
  };
  constexpr int count=20;
  for(int i=0;i<count;i++){
   float a=i*ND::RoadPi*.1f,d=(i+1)*ND::RoadPi*.1f;
   auto u=point(0,1,a),v=point(0,1,d),c=point(.016f,lip,d),e=point(.016f,lip,a);
   q(u,point(-.27f,1,a),point(-.27f,1,d),v,id==9&&i%2?0x232939:0x0c0f16,6,s<0);
   q(u,v,c,e,0x181b23,6,s<0);
   q(e,c,point(.024f,lip-.053f,d),point(.024f,lip-.053f,a),b.rim,4,s<0);
   tri(point(.024f,lip-.053f,a),point(.024f,lip-.053f,d),{s*(x+.022f),r,z},0x283041,4,s<0);
  }
  for(int j=0;j<b.spokes;j++){
   float t=2.f*ND::RoadPi*j/b.spokes;
   q(point(.04f,.12f,t-.47f),point(.047f,lip-.037f,t+.02f),
     point(.047f,lip-.037f,t+.19f),point(.04f,.12f,t+.43f),b.rim,4,s<0);
   tri(point(.05f,.144f,t),point(.05f,.144f,t+2*ND::RoadPi/b.spokes),
       {s*(x+.055f),r,z},b.accent,7,s<0);
  }
  wheels[k].end=mesh.size();
 }
};
inline const Model& model(int id){
 // Generate a requested vehicle once; normal play performs no rebuilding.
 static const auto models=[](){
  std::vector<Model> cache;cache.reserve(11);
  for(int i=1;i<=11;i++)cache.emplace_back(i);
  return cache;
 }();
 return models[id-1];
}
}
inline void garageCar(const ND::Game& g,int id,std::vector<ND::V>& out){
 if(id<1||id>11)return;
 const auto& m=GarageDetail::model(id);
 const float a=g.angle+g.slip,sn=std::sin(a),cs=std::cos(a);
 const float tilt=g.lean,ct=std::cos(tilt),st=std::sin(tilt);
 auto push=[&](ND::V v,bool roll){
  if(roll){
   float y=v.y-.52f,x=v.x,n=v.nx;
   v.x=ct*x-st*y;v.y=.52f+st*x+ct*y-g.dive*v.z;
   v.nx=ct*n-st*v.ny;v.ny=st*n+ct*v.ny;
  }
  out.push_back({g.x+cs*v.x+sn*v.z,v.y,g.z+cs*v.z-sn*v.x,v.rgb,
                 cs*v.nx+sn*v.nz,v.ny,cs*v.nz-sn*v.nx,v.kind});
 };
 for(size_t i=0;i<m.wheels[0].start;i++)push(m.mesh[i],true);
 const float phase=g.meters/m.b.tyre;
 const float cw=std::cos(phase),sw=std::sin(phase),fold=g.fold();
 for(auto& w:m.wheels){
 const float lock=w.z>0?g.wheels:0.f,cl=std::cos(lock),sl=std::sin(lock);
 float hub=0;for(size_t i=w.start;i<w.end;i++)hub+=m.mesh[i].x;
 hub/=float(std::max<size_t>(1,w.end-w.start));
 for(size_t i=w.start;i<w.end;i++){
  auto p=m.mesh[i];
  float y=p.y-m.b.tyre,z=p.z-w.z,n=p.ny;
  p.y=m.b.tyre+cw*y-sw*z;p.z=w.z+sw*y+cw*z;
  p.ny=cw*n-sw*p.nz;p.nz=sw*n+cw*p.nz;
  const float a=p.x-hub,b=p.z-w.z,side=p.nx;
  p.x=hub+a*cl+b*sl;p.z=w.z+b*cl-a*sl;
  p.nx=side*cl+p.nz*sl;p.nz=p.nz*cl-side*sl;
  ND::Game::tuck(fold,hub,m.b.tyre,p.x,p.y,p.nx,p.ny);
  push(p,false);
 }}
 if(!g.boosting)return;
 for(int j=0;j<m.jetCount;j++){
  const auto& p=m.jets[j];
  float len=.83f+.17f*std::sin(g.clock*43.f+4.f*j);
  for(int i=0;i<8;i++){
   float angle=i*ND::RoadPi*.25f,next=angle+ND::RoadPi*.25f;
   push({p.x+p.r*std::cos(angle),p.y+p.r*std::sin(angle),p.z,ND::ice,0,0,-1,3},true);
   push({p.x+p.r*std::cos(next),p.y+p.r*std::sin(next),p.z,ND::ice,0,0,-1,3},true);
   push({p.x,p.y+.019f,p.z-len,ND::ice,0,0,-1,3},true);
  }
 }
}

