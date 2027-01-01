#pragma once
// Landmarks of China, Hong Kong and Macau, kinds 21 to 60 and 101 to 120. Included by
// Landmarks.h after its Sculptor; the places are in Source/NeonDrive/SightsChina.inc.
// Most are families: how many storeys or eaves one has follows from its size.
namespace ND { namespace Real { namespace SightsChina {
enum Kind {Palace=21,Temple,CityGate,RedGate,Meridian,BrickPagoda,WoodPagoda,CloseEaves,Stupa,Pavilion,Nest,Stadium,Cube,Loop,Wheel,Mast,Steps,Jinmao,Bud,Round,Trousers,
 Prisms,Claws,Lotus,Ruin,Potala,Gothic,Onion,GreatWall,Statue,Hanging,Mausoleum,Mosque,Disc,Tulou,Egg,Shells,Paifang,Sail,Obelisk,
 Clock=101,Whirl,Wok,Bust,Hands,Crown,Vault,Columns,Bazaar,Cave,Seated,Yurts,Nine,Dangling,LastKind=Dangling};
using S=Sculptor;
constexpr uint32_t Yellow=0xd09a30,Red=0x9c3424,Grey=0x5b625f,Marble=0xd8d4ca,Brick=0x8a7d70,Glass=0x86a9c2,Steel=0xc3ccd2,Gold=0xd9a63a,Dark=0x2c2825,Lamp=0xffc878,White=0xd6d3cb;
// A triangle whose floodlight is as dim as that of Sculptor::face.
inline void T(const S& s,const P3& a,const P3& b,const P3& c,uint32_t rgb,uint32_t kind,float nx,float ny,float nz){s.p.tri(a,b,c,kind==39?shade(rgb,s.tone):rgb,kind,nx,ny,nz);}
inline P3 ell(const S& s,float a,float w,float d,float t){return s.put(std::sin(a)*w,std::cos(a)*d,t);}
inline void ering(S& s,int n,float w0,float d0,float w1,float d1,float t0,float t1,uint32_t rgb,uint32_t kind=39){
 for(int i=0;i<n;i++){const float a=6.2831853f*i/n,b=6.2831853f*(i+1)/n;s.face(ell(s,a,w0,d0,t0),ell(s,b,w0,d0,t0),ell(s,b,w1,d1,t1),ell(s,a,w1,d1,t1),rgb,kind);}}
inline void elid(S& s,int n,float w,float d,float t,uint32_t rgb){const P3 c=s.put(0,0,t);for(int i=0;i<n;i++)T(s,c,ell(s,6.2831853f*i/n,w,d,t),ell(s,6.2831853f*(i+1)/n,w,d,t),rgb,0,0,1,0);}
// Four corners below and four above, in the order of Sculptor::block.
inline void prism(S& s,const P3 (&b)[4],const P3 (&t)[4],uint32_t rgb,uint32_t kind,uint32_t roof=0x6b7a84,bool under=false){
 for(int i=0;i<4;i++){const int j=(i+1)&3;s.face(b[i],b[j],t[j],t[i],rgb,kind);}s.face(t[0],t[1],t[2],t[3],roof);if(under)s.face(b[3],b[2],b[1],b[0],shade(roof,.6f));}
// A doorway with a round head, on the front at v or, turned, on the back at -v.
inline void arch(S& s,float u,float v,float half,float t0,float t1,uint32_t rgb,uint32_t kind=0){
 const float r=half/s.H,ts=std::max(t0,t1-r),k=t1-ts;s.face(s.put(u-half,v,t0),s.put(u+half,v,t0),s.put(u+half,v,ts),s.put(u-half,v,ts),rgb,kind);
 const float nx=std::sin(s.turn),nz=std::cos(s.turn);const int n=s.lod<2?6:3;for(int i=0;i<n;i++){const float a=3.1415927f*i/n,b=3.1415927f*(i+1)/n;T(s,s.put(u,v,ts),s.put(u+half*std::cos(a),v,ts+k*std::sin(a)),s.put(u+half*std::cos(b),v,ts+k*std::sin(b)),rgb,kind,nx,0,nz);}}
template<class F> void bothWays(S& s,F&& f){f();s.turn+=3.1415927f;f();s.turn-=3.1415927f;}
inline void band(S& s,float u,float v,float a,float b,float t0,float t1,uint32_t rgb){for(int i=0;i<4;i++){constexpr float q[5][2]={{-1,1},{1,1},{1,-1},{-1,-1},{-1,1}};s.face(s.put(u+q[i][0]*a,v+q[i][1]*b,t0),s.put(u+q[i+1][0]*a,v+q[i+1][1]*b,t0),s.put(u+q[i+1][0]*a,v+q[i+1][1]*b,t1),s.put(u+q[i][0]*a,v+q[i][1]*b,t1),rgb,3);}}
// A wooden hall, a by b at its walls, under one or two tiled roofs.
inline void hall(S& s,float u,float v,float a,float b,float t0,float t1,int eaves,uint32_t wall,uint32_t roof){
 b=std::min(b,(t1-t0)*s.H*1.25f);a=std::min(a,(t1-t0)*s.H*4.f); // Upon a broad gate the hall keeps its proportions.
 const float h=t1-t0,o=std::min(a,b)*.24f,lift=.045f*h,k=eaves>1?.34f:.46f;s.block(u,v,a,b,a,b,t0,t0+k*h,wall,39);band(s,u,v,a*1.006f,b*1.01f,t0+k*h*.80f,t0+k*h*.92f,Lamp);
 if(s.lod<2){const int n=std::clamp(int(a/(b*.34f)),4,9);for(int i=0;i<=n;i++)for(float e:{-1.f,1.f})s.rod(s.put(u+a*(2.f*i/n-1),v+e*(b+o*.45f),t0),s.put(u+a*(2.f*i/n-1),v+e*(b+o*.45f),t0+k*h),std::min(a,b)*.035f,shade(wall,1.25f),39);
  bothWays(s,[&]{const float e=s.turn;(void)e;});s.face(s.put(u-a*.12f,v+b*1.012f,t0),s.put(u+a*.12f,v+b*1.012f,t0),s.put(u+a*.12f,v+b*1.012f,t0+k*h*.7f),s.put(u-a*.12f,v+b*1.012f,t0+k*h*.7f),Dark);}
 float A=a,B=b,t=t0+k*h;if(eaves>1){s.hip(u,v,a+o,b+o,a*.86f,b*.80f,t,t0+.52f*h,lift,roof);A=a*.86f;B=b*.80f;t=t0+.62f*h;s.block(u,v,A,B,A,B,t0+.50f*h,t,wall,39);band(s,u,v,A*1.006f,B*1.01f,t0+.55f*h,t0+.60f*h,Lamp);}
 const float ridge=std::max(A*.30f,A-B*.55f);s.hip(u,v,A+o,B+o,ridge,0,t,t1-.02f*h,lift,roof);const float r=std::min(a,b)*.05f;
 s.rod(s.put(u-ridge,v,t1-.03f*h),s.put(u+ridge,v,t1-.03f*h),r,shade(roof,1.2f),39);if(s.lod<2)for(float e:{-1.f,1.f})s.rod(s.put(u+e*ridge,v,t1-.05f*h),s.put(u+e*ridge*.97f,v,t1),r*1.5f,shade(roof,1.2f),39);
}
inline int odd(float v,int lo,int hi){const int k=int(v/2)*2+1;return std::clamp(k,lo,hi);}
// The standard tower of glass: rectangle a by b with its corners cut, as wide as `f` says.
template<class F> void glass(S& s,float a,float b,float cut,float t0,float t1,int levels,uint32_t rgb,F&& f,bool ribs=true){
 auto pt=[&](int i,float k,float t){constexpr float e[8][2]={{-1,2},{1,2},{2,1},{2,-1},{1,-2},{-1,-2},{-2,-1},{-2,1}};const auto& c=e[i&7];const float q=std::min(a,b)*cut;return s.put(k*(std::abs(c[0])>1.5f?(c[0]>0?a:-a):c[0]*(a-q)),k*(std::abs(c[1])>1.5f?(c[1]>0?b:-b):c[1]*(b-q)),t);};
 for(int j=0;j<levels;j++){const float u=t0+(t1-t0)*j/levels,v=t0+(t1-t0)*(j+1)/levels,k=f(std::max(0.f,u)),l=f(v);
  for(int i=0;i<8;i++){const P3 x=pt(i,k,u),y=pt(i,l,v);s.face(x,pt(i+1,k,u),pt(i+1,l,v),y,i&1?shade(rgb,.9f):rgb,35);if(ribs&&s.lod<2)s.rod(x,y,std::min(a,b)*.016f,0xcdd6dc,39);}}
 const float k=f(t1);for(int i=1;i<7;i++){const P3 x=pt(0,k,t1);s.face(x,pt(i,k,t1),pt(i+1,k,t1),x,0x6b7a84);}
}
inline void glow(S& s,float a,float b,float t,float thick,uint32_t rgb=0xfff0d0){band(s,0,0,a,b,t,t+thick,rgb);}
// A robed figure: pairs of half width and height, flattened from front to back.
inline void robe(S& s,const float (*q)[2],int n,float flat,float t0,float t1,uint32_t rgb,float u=0,float v=0){
 const int m=s.lod<2?14:8;S k=s.beside(u,v);for(int i=0;i+1<n;i++)ering(k,m,q[i][0],q[i][0]*flat,q[i+1][0],q[i+1][0]*flat,t0+(t1-t0)*q[i][1],t0+(t1-t0)*q[i+1][1],shade(rgb,i&1?1.05f:.95f));}
inline void egg(S& s,float u,float v,float r,float t,uint32_t rgb){S k=s.beside(u,v);k.ball(s.lod<2?12:8,r,t,shade(rgb,s.tone));}
// A small gilt ball with a point, high in metres.
inline void knob(S& s,float r,float t,float high){s.ball(s.lod<2?8:6,r,t+r/s.H,shade(Gold,.7f));s.rod(s.at(0,0,t),s.at(0,0,std::min(1.f,t+high/s.H)),r*.3f,Gold,39);}

inline bool shape(int kind,Painter& p,float x,float z,float turn,float w,float d,float y0,float top,int lod){
 if(!((kind>=Palace&&kind<=Obelisk)||(kind>=Clock&&kind<=LastKind)))return false;
 S s{p,x,z,y0,top-y0,w,turn,lod};s.tone=.52f;const float low=-9.f/s.H,H=s.H,tall=H/1.3f,m=std::min(w,d);const bool near_=lod<2; // tall: true metres.
 auto base=[&](float a,float b,float t,uint32_t rgb,float slope=1){s.block(0,0,a,b,a*slope,b*slope,low,t,rgb,39,shade(rgb,.9f));};
 switch(kind){
 case Palace:{ // Red walls and yellow roofs on terraces of marble.
  const int n=tall>30?3:1;const float t=n>1?.23f:.10f;for(int i=0;i<n;i++){const float k=1-.055f*i;s.block(0,0,w*k,d*k,w*k,d*k,i?t*i/n:low,t*(i+1)/n,Marble,39,0xb5b0a5);if(near_){band(s,0,0,w*k*1.002f,d*k*1.002f,t*(i+1)/n-.012f,t*(i+1)/n-.006f,0xf4ead0);}}
  for(float e:{-1.f,1.f})s.face(s.put(-w*.10f,e*d,0),s.put(w*.10f,e*d,0),s.put(w*.10f,e*d*.80f,t),s.put(-w*.10f,e*d*.80f,t),0xc8c3b8,39);
  hall(s,0,0,w*(n>1?.78f:.84f),d*(n>1?.66f:.72f),t,1,2,Red,Yellow);break;}
 case Temple:{const float t=.10f;base(w,d,t,0xa9a398);hall(s,0,0,w*.84f,d*.74f,t,1,tall>12?2:1,0x8f4a30,Grey);break;}
 case CityGate:case RedGate:{ // A hall upon a block of brick with a passage through it.
  const bool red=kind==RedGate;const uint32_t stone=red?0x9a4232:Brick;const float t=red?.36f:.42f;s.block(0,0,w,d,w*.965f,d*.93f,low,t,stone,39,0x8d857b);
  bothWays(s,[&]{const int n=red&&w>40?5:w>34?3:1;for(int i=0;i<n;i++){const float u=(i-(n-1)*.5f)*w*.27f,q=std::min(w*.095f,t*H*.42f)*(i==n/2?1.15f:1);arch(s,u,d*1.004f,q,0,t*(i==n/2?.74f:.64f),Dark);}});
  // The parapet.
  for(float e:{-1.f,1.f}){s.block(0,e*d*.91f,w*.965f,m*.02f,w*.965f,m*.02f,t,t+.030f,red?Marble:0x9b9084,39);s.block(e*w*.945f,0,m*.02f,d*.93f,m*.02f,d*.93f,t,t+.030f,red?Marble:0x9b9084,39);
   if(near_)for(int i=0;i<12;i++)s.block(w*.93f*(2*(i+.5f)/12-1),e*d*.91f,w*.045f,m*.022f,w*.045f,m*.022f,t+.030f,t+.052f,red?Marble:0x9b9084,39);}
  hall(s,0,0,w*.74f,d*.62f,t,1,2,red?0xa8382a:0x8a3a28,red?Yellow:0x56645c);break;}
 case Meridian:{ // A hall with two arms reaching forward, a pavilion at every corner.
  constexpr float t=.34f;const uint32_t stone=0x9a4232;s.block(0,-d*.66f,w,d*.34f,w*.985f,d*.33f,low,t,stone,39,0x8d857b);for(float e:{-1.f,1.f})s.block(e*w*.80f,d*.34f,w*.20f,d*.66f,w*.19f,d*.65f,low,t,stone,39,0x8d857b);
  {S k=s.beside(0,-d*.66f);for(int i:{-1,0,1})arch(k,i*w*.17f,d*.342f,w*.05f,0,t*.62f,Dark);}
  hall(s,0,-d*.66f,w*.48f,d*.22f,t,1,2,0xa8382a,Yellow);
  for(float e:{-1.f,1.f}){s.block(e*w*.80f,d*.10f,w*.09f,d*.60f,w*.09f,d*.60f,t,t+.20f,0xa8382a,39);S k=s.beside(e*w*.80f,d*.12f,1.5707963f);k.hip(0,0,d*.60f,w*.14f,d*.58f,0,t+.20f,t+.34f,.01f,Yellow);
   for(float v:{-.66f,.78f}){S q=s.beside(e*w*.80f,v*d);q.walls(4,w*.13f,w*.13f,t,t+.24f,0xa8382a);q.eave(4,w*.185f,w*.12f,t+.24f,t+.34f,.012f,Yellow);q.walls(4,w*.115f,w*.115f,t+.33f,t+.38f,0xa8382a);q.eave(4,w*.17f,w*.01f,t+.38f,t+.58f,.012f,Yellow);}}
  break;}
 case BrickPagoda:{ // Eight sides of brick or stone, every storey with a small cornice.
  const int n=tall<24?5:tall<52?7:tall<62?9:11;const uint32_t wall=tall<50&&tall>36?0xb39a80:0xa98c70,edge=shade(wall,.72f);s.walls(8,w,w*.97f,low,.035f,0xa09a90);s.top(8,w*.97f,.035f,0x8d877e);
  float t=.035f,a=w*.86f;for(int i=0;i<n;i++){const float h=(.84f/n)*(1.16f-.32f*i/(n-1)),b=a*(1-.42f/n);s.walls(8,a,b,t,t+h*.74f,wall);s.walls(8,b,b*1.13f,t+h*.74f,t+h*.86f,edge);s.walls(8,b*1.13f,b*.98f,t+h*.86f,t+h,edge);
   if(near_){S k=s;k.turn+=i&1?.7853982f:0;k.gates(4,a*1.004f-.0f,a*.15f,t+h*.16f,t+h*.56f,i?0x3a2c22:Dark);}t+=h;a=b*.985f;}
  s.eave(8,a*1.15f,a*.12f,t,t+.045f,0,edge);s.finial(a*.20f,t+.04f,0xa88a4a);break;}
 case WoodPagoda:{ // Broad eaves. A very low one is a single great roof, as the hall of Sun Yat-sen in Guangzhou.
  const float ratio=tall/w; // Half widths are twice as wide in the game.
  const uint32_t wall=0x8e4630;if(ratio<.9f){s.walls(8,w*.96f,w*.96f,low,.06f,0xb5afa4);s.top(8,w*.96f,.06f,0x9a948a);s.walls(8,w*.80f,w*.80f,.06f,.36f,0xc8b9a0);s.walls(8,w*.806f,w*.806f,.30f,.34f,Lamp,3);s.eave(8,w*.92f,w*.66f,.36f,.47f,.01f,0x2f5f94);s.walls(8,w*.64f,w*.64f,.47f,.58f,Red);s.eave(8,w*.76f,w*.05f,.58f,.94f,.012f,0x2f5f94);s.finial(w*.045f,.93f,Gold);
   for(int i=0;i<4;i++){S k=s;k.turn+=1.5707963f*i;k.block(0,w*.86f,w*.34f,w*.12f,w*.34f,w*.12f,low,.30f,Red,39);k.hip(0,w*.86f,w*.40f,w*.18f,w*.26f,0,.30f,.45f,.01f,0x2f5f94);}break;}
  const int n=std::clamp(int(1.5f*ratio+.5f),2,9);const uint32_t roof=n<5?0x4f6a52:0x4c4a44;s.walls(8,w,w*.98f,low,.045f,0xa9a398);s.top(8,w*.98f,.045f,0x96908a);
  float t=.045f;const float h=(n<4?.72f:.80f)/n;for(int i=0;i<n;i++){const float a=w*(.74f-.30f*i/n),hi=h*(1.08f-.16f*i/n);s.floor(8,a,a+w*.20f,a*.94f,t,t+hi*.62f,t+hi,.06f*hi,wall,roof);
   if(near_&&n<8)for(int k=0;k<8;k++)s.rod(s.at(a*1.17f,k*.7853982f+.3926991f,t),s.at(a*1.17f,k*.7853982f+.3926991f,t+hi*.64f),w*.018f,0xa65238,39);t+=hi;}
  const float a=w*.50f;s.eave(8,a+w*.10f,w*.04f,t-.3f*h,t+.35f*h,.012f,roof);s.finial(w*.055f,t+.3f*h,n<5?Gold:0x9a8048);break;}
 case CloseEaves:{ // A white shaft, and over its tall first storey eaves as close as scales.
  const uint32_t wall=0xcfc7b4,edge=0xb4aa94;s.walls(4,w,w,low,.03f,0xa19a8e);s.top(4,w,.03f,0x918a80);s.walls(4,w*.74f,w*.74f,.03f,.20f,wall);s.gates(4,w*.745f,w*.10f,.03f,.11f,0x3a3028);
  const int n=near_?(tall>50?16:13):8;float t=.20f;auto r=[&](float q){return w*.74f*(1.f+.10f*std::sin(q*2.4f)-.52f*q*q*q);};const float h=.66f/n;
  for(int i=0;i<n;i++){const float a=r(float(i)/n),b=r(float(i+1)/n);s.walls(4,a*.95f,b*.95f,t,t+h*.62f,wall);s.walls(4,b*.95f,b*1.13f,t+h*.62f,t+h*.82f,edge);s.walls(4,b*1.13f,b*.95f,t+h*.82f,t+h,edge);if(near_)s.gates(4,a*.957f,a*.07f,t+h*.12f,t+h*.52f,0x4a3c30);t+=h;}
  s.eave(4,r(1)*1.05f,w*.05f,t,t+.03f,0,edge);s.finial(w*.10f,t+.025f,0xb08c48);break;}
 case Stupa:{ // A white bell on a stepped foot, a ringed neck, a gilt top.
  for(int i=0;i<3;i++){s.walls(4,w*(1-.11f*i),w*(1-.11f*i),i?.07f*i:low,.07f*(i+1),White);s.top(4,w*(1-.11f*i),.07f*(i+1),0xb9b5ab);}
  const float q[][2]={{w*.70f,.21f},{w*.72f,.24f},{w*.56f,.27f},{w*.64f,.36f},{w*.68f,.46f},{w*.62f,.54f},{w*.42f,.60f},{w*.24f,.625f}};s.lathe(0,0,near_?20:10,q,8,0xe0ddd5);
  s.walls(4,w*.25f,w*.25f,.60f,.655f,White);const int n=near_?9:3;for(int i=0;i<n;i++){const float a=w*(.22f-.11f*i/n),t=.655f+.215f*i/n,h=.215f/n;s.drum(near_?14:8,a,a*.93f,t,t+h*.8f,0xc9b98e,39);s.lid(near_?14:8,a,t+h*.8f,0xb5a67e);}
  s.drum(near_?16:8,w*.30f,w*.26f,.87f,.885f,Gold,39);s.lid(near_?16:8,w*.26f,.885f,Gold);s.lid(near_?16:8,w*.30f,.87f,0x8a6a2a,0,true);s.finial(w*.07f,.885f,Gold);
  if(near_){const float was=s.turn;for(int i=0;i<4;i++){s.turn=was+1.5707963f*i;arch(s,0,w*.69f,w*.13f,.30f,.45f,0x7a2f22,39);}s.turn=was;}break;}
 case Pavilion:{ // A storeyed tower over water or wall, each floor under its own eaves.
  const int n=tall<14?2:tall<35?3:tall<62?4:5;const uint32_t roof=tall<17?Grey:tall<41?0xb98a34:0x3f7058,wall=0x9a3c28;const float foot=tall>35?.17f:.09f;s.block(0,0,w,d,w*.97f,d*.97f,low,foot,0xaaa498,39,0x979186);
  float t=foot;const float h=(.80f-foot)/n;float a=w*.76f,b=d*.74f;const float o=m*.20f;
  for(int i=0;i<n;i++){s.block(0,0,a,b,a,b,t,t+h*.62f,wall,39);band(s,0,0,a*1.008f,b*1.008f,t+h*.44f,t+h*.56f,Lamp);const float a1=a-m*.075f,b1=b-m*.075f;
   if(near_){const int c=std::clamp(int(a/(m*.20f)),3,8);for(int e=0;e<=c;e++)for(float f:{-1.f,1.f})s.rod(s.put(a*(2.f*e/c-1),f*(b+o*.5f),t),s.put(a*(2.f*e/c-1),f*(b+o*.5f),t+h*.62f),m*.020f,0xb8503a,39);band(s,0,0,a+o*.55f,b+o*.55f,t+h*.16f,t+h*.19f,0xc98a50);}
   if(i+1<n)s.hip(0,0,a+o,b+o,a1,b1,t+h*.62f,t+h,.10f*h,roof);else s.hip(0,0,a+o,b+o,std::max(a*.25f,a-b*.6f),0,t+h*.62f,.97f,.12f*h,roof);t+=h;a=a1;b=b1;}
  {const float r=std::max(w*.10f,(w-d)*.7f);s.rod(s.put(-r,0,.965f),s.put(r,0,.965f),m*.035f,shade(roof,1.25f),39);for(float e:{-1.f,1.f})s.rod(s.put(e*r,0,.95f),s.put(e*r,0,1),m*.04f,shade(roof,1.25f),39);}
  if(tall>50)for(float e:{-1.f,1.f}){s.block(e*w*.80f,0,w*.13f,d*.30f,w*.13f,d*.30f,foot,foot+h*.8f,wall,39);s.hip(e*w*.80f,0,w*.19f,d*.40f,w*.10f,0,foot+h*.8f,foot+h*1.5f,.02f,roof);}break;}
 case Nest:{ // Woven steel around a red bowl, its rim high at the sides and low at the ends.
  const int n=near_?32:12;auto rim=[&](float a){const float c=std::cos(a);return .74f+.25f*(1-c*c);};auto pt=[&](float a,int ring){constexpr float r[]={.84f,1.f,.95f,.60f};const float y=ring==0?0:ring==1?rim(a)*.80f:ring==2?rim(a):rim(a)*.93f;return ell(s,a,w*r[ring],d*r[ring],y);};
  ering(s,near_?28:14,w*.74f,d*.74f,w*.86f,d*.86f,low,.70f,0xa8301f);ering(s,near_?28:14,w*.745f,d*.745f,w*.80f,d*.80f,.20f,.26f,0xffb070,3);
  for(int i=0;i<n;i++){const float a=6.2831853f*i/n,b=6.2831853f*(i+1)/n,g=6.2831853f*2.4f/n,q=m*.011f;
   for(float e:{-g,g}){s.rod(pt(a,0),pt(a+e*.5f,1),q,0xb9c0c4,39);s.rod(pt(a+e*.5f,1),pt(a+e*.8f,2),q,0xb9c0c4,39);s.rod(pt(a+e*.8f,2),pt(a+e*2.2f,3),q,0xb9c0c4,39);}
   s.rod(pt(a,2),pt(b,2),q*1.2f,Steel,39);s.rod(pt(a,3),pt(b,3),q*1.2f,Steel,39);s.rod(pt(a,1),pt(b,1),q,0xb9c0c4,39);
   if(near_)s.rod(pt(a,0),pt(a+g*.15f,1),q*.8f,0xa9b0b4,39);
   // The skin of foil between the girders.
   s.face(pt(a,2),pt(b,2),pt(b,3),pt(a,3),0x9aa4aa,39);s.face(ell(s,a,w*.60f,d*.60f,rim(a)*.92f),ell(s,b,w*.60f,d*.60f,rim(b)*.92f),ell(s,b,w*.42f,d*.42f,.03f),ell(s,a,w*.42f,d*.42f,.03f),0xa33a2a,39);}
  elid(s,16,w*.43f,d*.43f,.03f,0x3f7a3a);break;}
 case Stadium:{const int n=near_?40:16;ering(s,n,w*.86f,d*.86f,w*.97f,d*.97f,low,.60f,0xa8b4bc);ering(s,n,w*.97f,d*.97f,w,d,.60f,.68f,0xe6ecef);ering(s,n,w*.866f,d*.866f,w*.90f,d*.90f,.16f,.22f,0xbfe2ff,3);
  for(int i=0;i<n;i++){const float a=6.2831853f*i/n,b=6.2831853f*(i+1)/n;auto r=[&](float q){return .74f+.26f*std::abs(std::sin(q));};auto in=[&](float q){return ell(s,q,w*.58f,d*.58f,r(q)-.06f);};auto mid=[&](float q){return ell(s,q,w*.82f,d*.82f,r(q));};
   s.face(ell(s,a,w,d,.68f),ell(s,b,w,d,.68f),mid(b),mid(a),i&1?0xdfe5e8:0xcfd7db,39);s.face(mid(a),mid(b),in(b),in(a),i&1?0xdfe5e8:0xcfd7db,39);
   s.face(ell(s,a,w*.86f,d*.86f,.56f),ell(s,b,w*.86f,d*.86f,.56f),ell(s,b,w*.46f,d*.46f,.03f),ell(s,a,w*.46f,d*.46f,.03f),i%4<2?0x3a6ea8:0x9aa6b0,39);
   if(near_&&i%2==0)s.rod(ell(s,a,w*.87f,d*.87f,0),ell(s,a,w*.99f,d*.99f,.64f),m*.010f,0xdfe5e8,39);}
  elid(s,16,w*.47f,d*.47f,.03f,0x3f7a3a);break;}
 case Cube:{ // Bubbles of foil: cells of many sizes and blues.
  base(w,d,1,0x5f9fc8);const int nu=near_?16:6,nt=near_?5:2;const float was=s.turn;for(int side=0;side<4;side++){s.turn=was+1.5707963f*side;const float a=side&1?d:w,b=side&1?w:d;
   for(int i=0;i<nu;i++)for(int j=0;j<nt;j++){const float r=rough(i*7+side*31,j*13),q=rough(i*5+j,side*17+3);const float u=a*(2*(i+.5f+.25f*(r-.5f))/nu-1),t=(j+.5f+.3f*(q-.5f))/nt,h=a/nu*(.80f+.35f*r),g=.5f/nt*(.80f+.35f*q);const uint32_t c=r<.33f?0x8fd0f0u:r<.66f?0x6ab4e4u:0xb4e2f6u;
    const int e=6;for(int k=0;k<e;k++){const float A=6.2831853f*k/e,B=6.2831853f*(k+1)/e;auto pt=[&](float o){return s.put(std::clamp(u+h*std::sin(o),-a,a),b*1.004f,std::clamp(t+g*std::cos(o),0.f,1.f));};T(s,s.put(u,b*1.012f,t),pt(B),pt(A),c,(i*3+j*5)%7==0?3:39,std::sin(s.turn),0,std::cos(s.turn));}}}
  s.turn=was;s.block(0,0,w*.985f,d*.985f,w*.985f,d*.985f,1,1.004f,0x8fc4e0,39,0x86b4cc);break;}
 case Loop:{ // The headquarters of the television: two towers leaning at each other, joined by an L below and another above.
  constexpr uint32_t g=0x6f8698;auto box=[&](float u0,float v0,float a0,float b0,float t0,float u1,float v1,float a1,float b1,float t1,bool under){constexpr float q[4][2]={{-1,1},{1,1},{1,-1},{-1,-1}};P3 B[4],T[4];for(int i=0;i<4;i++){B[i]=s.put(w*(u0+q[i][0]*a0),d*(v0+q[i][1]*b0),t0);T[i]=s.put(w*(u1+q[i][0]*a1),d*(v1+q[i][1]*b1),t1);}prism(s,B,T,g,35,0x59636b,under);
   for(int i=0;i<4;i++){s.rod(B[i],T[i],m*.012f,0x3c464e,39);if(near_){const int j=(i+1)&3;const int k=4;auto mix=[&](const P3& a,const P3& b,float f){return P3{a.x+(b.x-a.x)*f,a.y+(b.y-a.y)*f,a.z+(b.z-a.z)*f};};for(int e=0;e<k;e++){const P3 l0=mix(B[i],T[i],float(e)/k),l1=mix(B[i],T[i],float(e+1)/k),r0=mix(B[j],T[j],float(e)/k),r1=mix(B[j],T[j],float(e+1)/k);s.rod(l0,r1,m*.006f,0x3c464e,39);s.rod(r0,l1,m*.006f,0x3c464e,39);}}}};
  box(-.64f,.50f,.32f,.36f,low,-.38f,.36f,.26f,.30f,.80f,false);box(.50f,-.64f,.36f,.32f,low,.36f,-.38f,.30f,.26f,.80f,false); // The legs,
  box(-.10f,-.66f,.86f,.30f,low,-.10f,-.63f,.84f,.28f,.16f,false);box(-.66f,-.10f,.30f,.62f,low,-.63f,-.10f,.28f,.60f,.16f,false); // the foot,
  box(.02f,.36f,.66f,.30f,.79f,.05f,.33f,.64f,.29f,1,true);box(.36f,.00f,.30f,.64f,.79f,.33f,.02f,.29f,.64f,.985f,true); // and the knee in the air.
  break;}
 case Wheel:{const float R=std::min(w*1.02f,H*.46f),cy=1-R/H;const int n=near_?32:16;auto pt=[&](float a,float r,float v){return s.put(std::sin(a)*r,v,cy+std::cos(a)*r/H);};
  for(float v:{-d*.32f,d*.32f})for(int i=0;i<n;i++){const float a=6.2831853f*i/n,b=6.2831853f*(i+1)/n;s.rod(pt(a,R*.95f,v),pt(b,R*.95f,v),R*.018f,0xe4e9ec,39);if(near_)s.rod(pt(a,R*.86f,v),pt(b,R*.86f,v),R*.010f,0xe4e9ec,39);if(i%2==0)s.rod(pt(a,R*.04f,v*.4f),pt(a,R*.95f,v),R*.0045f,0xcfd6da,39);s.rod(pt(a,R*.965f,v*1.02f),pt(b,R*.965f,v*1.02f),R*.008f,i%4<2?0x7fd0ff:0xff8ad0,3);}
  for(int i=0;i<n;i++){const float a=6.2831853f*i/n;const P3 c=pt(a,R*.955f,0);if(near_||i%2==0)p.bar({c.x-R*.03f*std::cos(turn),c.y,c.z+R*.03f*std::sin(turn)},{c.x+R*.03f*std::cos(turn),c.y,c.z-R*.03f*std::sin(turn)},d*.24f,-R*.04f,R*.02f,0xbcd8ea,39,true);}
  s.rod(s.put(0,-d*.7f,cy),s.put(0,d*.7f,cy),R*.045f,White,39);
  for(float v:{-1.f,1.f})for(float u:{-1.f,1.f})s.rod(s.put(u*w*.46f,v*d*.96f,low),s.put(0,v*d*.55f,cy),R*.030f,White,39);
  s.block(0,0,w*.5f,d*.9f,w*.5f,d*.9f,low,.03f,0xa9aeb2,39);break;}
 case Mast:{ // A concrete shaft with a round house high up, and the mast upon it.
  const int n=near_?16:8;const float foot=std::max(.10f*w,w*.95f);const float q[][2]={{foot,low},{foot*.98f,.018f},{foot*.60f,.035f},{w*.36f,.06f},{w*.27f,.16f},{w*.20f,.36f},{w*.17f,.60f},{w*.15f,.66f}};s.lathe(0,0,n,q,8,0xbdbbb4);
  s.deck(n,w*.26f,w*.62f,.555f,.590f,0xd2d4d4,0xbfe2ff);s.deck(n,w*.66f,w*.54f,.590f,.625f,0xaebfca,0xffe0a8);s.drum(n,w*.50f,w*.20f,.625f,.650f,0xd2d4d4,39);
  s.deck(n,w*.20f,w*.30f,.700f,.716f,0xd2d4d4,0xbfe2ff);s.drum(n,w*.13f,w*.10f,.65f,.74f,0xc9c7c0,39);
  for(int i=0;i<5;i++)s.drum(6,w*(.075f-.012f*i),w*(.066f-.012f*i),.74f+.052f*i,.74f+.052f*(i+1),i&1?0xe9e6df:0xd8431f,39);for(float t:{.80f,.90f})s.drum(6,w*.10f,w*.10f,t,t+.005f,0xff6a58,3);break;}
 case Steps:{ // Glass that steps back three times, with a lantern at the top.
  constexpr float k[][3]={{1,-1,.50f},{.93f,.50f,.74f},{.82f,.74f,.90f},{.64f,.90f,.965f}};for(const auto& q:k){glass(s,w*q[0],d*q[0],.16f,std::max(low,q[1]),q[2],1,Glass,[](float){return 1.f;});glow(s,w*q[0]*1.006f,d*q[0]*1.006f,q[2]-.006f,.003f);}
  // Fins that run up over the steps.
  for(float e:{-1.f,1.f}){s.block(e*w*.30f,0,w*.030f,d*.97f,w*.030f,d*.84f,low,.92f,Steel,39);s.block(0,e*d*.30f,w*.97f,d*.030f,w*.84f,d*.030f,low,.92f,Steel,39);}
  s.block(0,0,w*.50f,d*.50f,w*.40f,d*.40f,.965f,.985f,0xe8eef2,3);s.rod(s.at(0,0,.98f),s.at(0,0,1),m*.03f,Steel,39);break;}
 case Jinmao:{ // A pagoda of steel: thirteen parts, each leaning outwards, shorter and narrower to the top.
  float t=low,a=1;constexpr int n=13;float whole=0;for(int i=0;i<n;i++)whole+=std::pow(.80f,float(i));float run=0;
  for(int i=0;i<n;i++){run+=.90f*std::pow(.80f,float(i))/whole;const float b=std::min(1.f,a*1.035f);
   if(near_||i<7||i%2){s.block(0,0,w*a*.97f,d*a*.70f,w*b*.97f,d*b*.70f,t,run,0x93aab8,35);s.block(0,0,w*a*.70f,d*a*.97f,w*b*.70f,d*b*.97f,t,run,0x93aab8,35);s.block(0,0,w*a*.86f,d*a*.86f,w*b*.86f,d*b*.86f,t,run,0x9fb4c0,35);}
   glow(s,w*b*.985f,d*b*.72f,run-.0045f,.0035f,0xffe2b0);glow(s,w*b*.72f,d*b*.985f,run-.0045f,.0035f,0xffe2b0);t=run;a*=i<2?.985f:i<6?.955f:.86f;}
  s.drum(4,w*.30f,w*.05f,.90f,.955f,0xcfd8dc,39,.7853982f);s.rod(s.at(0,0,.95f),s.at(0,0,1),w*.025f,Steel,39);if(near_)for(int i=0;i<4;i++)s.rod(s.at(w*.34f,1.5707963f*i,.88f),s.at(w*.10f,1.5707963f*i,.965f),w*.02f,Steel,39);break;}
 case Bud:{ // Round edges, a slight belly, closing towards the top.
  const int n=near_?20:12,l=near_?12:5;auto f=[&](float t){return .92f+.085f*std::sin(std::min(t,.6f)*2.9f)-.58f*std::pow(std::max(0.f,t-.34f)/.66f,2.4f);};auto R=[&](int i){const float a=6.2831853f*i/n;return 1.f/std::pow(std::pow(std::abs(std::sin(a)),3.2f)+std::pow(std::abs(std::cos(a)),3.2f),1/3.2f);};
  auto pt=[&](int i,float t,float o=1){const float k=std::min(1.f,f(std::max(0.f,t)))*R(i%n)*.97f*o,a=6.2831853f*i/n;return ell(s,a,w*k,d*k,t);};
  for(int j=0;j<l;j++){const float a=j?.96f*j/l:low,b=.96f*(j+1)/l;for(int i=0;i<n;i++){s.face(pt(i,a),pt(i+1,a),pt(i+1,b),pt(i,b),Glass,35);if(near_&&i%2==0)s.rod(pt(i,a,1.004f),pt(i,b,1.004f),m*.011f,0xd6e0e6,39);}}
  for(int i=0;i<n;i++){T(s,s.put(0,0,.965f),pt(i,.96f),pt(i+1,.96f),0x6b7a84,0,0,1,0);for(float t:{.945f,.70f})s.face(pt(i,t,1.012f),pt(i+1,t,1.012f),pt(i+1,t+.006f,1.012f),pt(i,t+.006f,1.012f),0xe8f2ff,3);}
  s.drum(8,m*.16f,m*.05f,.955f,1,Steel,39);break;}
 case Round:{const int n=near_?24:12;auto r=[&](float t){return w*(.97f-.05f*t);};const int l=near_?10:5;
  for(int j=0;j<l;j++){const float a=j?.93f*j/l:low,b=.93f*(j+1)/l;s.drum(n,r(std::max(0.f,a)),r(b),a,b,j&1?0x9db4bf:Glass,35);s.drum(n,r(b)*1.014f,r(b)*1.014f,b-.006f,b-.002f,0xffe7bc,3);}
  if(near_)for(int i=0;i<n;i+=2)s.rod(s.at(r(0)*1.01f,6.2831853f*i/n,0),s.at(r(.93f)*1.01f,6.2831853f*i/n,.93f),w*.014f,0xdde4e8,39);
  s.drum(n,r(1)*1.03f,r(1)*1.03f,.93f,.962f,0xdfe6ea,39);s.lid(n,r(1)*1.03f,.962f,0x77838c);s.drum(n,w*.55f,w*.45f,.962f,.978f,0x9fb0bd,39);s.lid(n,w*.45f,.978f,0x77838c);s.rod(s.at(0,0,.975f),s.at(0,0,1),w*.03f,Steel,39);break;}
 case Trousers:{ // The Gate of the Orient: two towers that lean together and meet near the top.
  const int n=near_?16:8;auto out=[&](float t){return w*(.985f-.10f*t*t*t);};auto in=[&](float t){return t>=.74f?0.f:w*.46f*std::sqrt(std::max(0.f,1-std::pow(t/.74f,2.f)))*(1-.10f*t);};auto deep=[&](float t){return d*(1-.34f*t*t);};
  for(int j=0;j<n;j++){const float a=j?float(j)/n:low,b=float(j+1)/n,A=std::max(0.f,a);for(float e:{-1.f,1.f}){const float i0=in(A),i1=in(b),o0=out(A),o1=out(b),q0=deep(A),q1=deep(b),L0=e>0?i0:-o0,R0=e>0?o0:-i0,L1=e>0?i1:-o1,R1=e>0?o1:-i1;
    s.face(s.put(L0,q0,a),s.put(R0,q0,a),s.put(R1,q1,b),s.put(L1,q1,b),0x8fb0c4,35);s.face(s.put(R0,-q0,a),s.put(L0,-q0,a),s.put(L1,-q1,b),s.put(R1,-q1,b),0x8fb0c4,35);
    if(e>0||i0>0)s.face(s.put(R0,q0,a),s.put(R0,-q0,a),s.put(R1,-q1,b),s.put(R1,q1,b),Glass,35);if(e<0||i0>0)s.face(s.put(L0,-q0,a),s.put(L0,q0,a),s.put(L1,q1,b),s.put(L1,-q1,b),Glass,35);
    for(float v:{-1.f,1.f}){s.rod(s.put(e*o0,v*q0,a),s.put(e*o1,v*q1,b),m*.03f,0xd8e0e5,39);if(i0>0)s.rod(s.put(e*i0,v*q0,a),s.put(e*i1,v*q1,b),m*.022f,0xffe2b4,3);}}}
  s.block(0,0,out(1),deep(1),out(1),deep(1),.985f,1,0xdfe6ea,39);break;}
 case Prisms:{ // The Bank of China: four three-cornered shafts, each ending at its own height with a slanting roof.
  constexpr float hi[4]={.84f,.38f,.66f,.53f};constexpr float c[4][2]={{-1,1},{1,1},{1,-1},{-1,-1}};constexpr uint32_t g=0x9ab4c6;
  for(int i=0;i<4;i++){const int j=(i+1)&3;const float t=hi[i],o=.055f;const P3 a=s.put(c[i][0]*w,c[i][1]*d,low),b=s.put(c[j][0]*w,c[j][1]*d,low),A=s.put(c[i][0]*w,c[i][1]*d,t-o),B=s.put(c[j][0]*w,c[j][1]*d,t-o),M=s.put(0,0,t+o),m0=s.put(0,0,low);
   s.face(a,b,B,A,g,35);s.face(b,m0,M,B,g,35);s.face(m0,a,A,M,g,35);s.face(A,B,M,A,0x7d97a8,39);
   s.rod(A,B,w*.022f,White,39);s.rod(A,M,w*.022f,White,39);s.rod(B,M,w*.022f,White,39);
   const int k=int(t/.13f);for(int e=0;e<k;e++){const float t0=(t-o)*e/k,t1=(t-o)*(e+1)/k;const P3 q0=s.put(c[i][0]*w*1.004f,c[i][1]*d*1.004f,t0),q1=s.put(c[j][0]*w*1.004f,c[j][1]*d*1.004f,t0),r0=s.put(c[i][0]*w*1.004f,c[i][1]*d*1.004f,t1),r1=s.put(c[j][0]*w*1.004f,c[j][1]*d*1.004f,t1);s.rod(q0,r1,w*.018f,White,39);s.rod(q1,r0,w*.018f,White,39);if(near_)s.rod(r0,r1,w*.014f,White,39);}
   s.rod(s.put(c[i][0]*w,c[i][1]*d,low),A,w*.022f,White,39);}
  for(float e:{-1.f,1.f})s.rod(s.put(e*w*.16f,d*.25f,.84f),s.put(e*w*.16f,d*.25f,1),w*.016f,White,39);break;}
 case Claws:{constexpr float k[][3]={{1,-1,.58f},{.94f,.58f,.76f},{.87f,.76f,.88f},{.78f,.88f,.945f}};for(const auto& q:k)glass(s,w*q[0],d*q[0],.26f,std::max(low,q[1]),q[2],1,0xa9bac4,[](float){return 1.f;});
  for(const auto& q:k)glow(s,w*q[0]*.99f,d*q[0]*.99f,q[2]-.006f,.003f);const int n=near_?7:3;const float was=s.turn;for(int i=0;i<4;i++){s.turn=was+1.5707963f*i;for(int j=0;j<n;j++){const float u=w*.64f*(2.f*(j+.5f)/n-1);s.rod(s.put(u,w*.86f,.86f),s.put(u,w*.80f,.955f),w*.028f,0xd5dde2,39);s.rod(s.put(u,w*.80f,.955f),s.put(u*.92f,w*.60f,1),w*.024f,0xd5dde2,39);}s.face(s.put(-w*.6f,w*.765f,.90f),s.put(w*.6f,w*.765f,.90f),s.put(w*.6f,w*.765f,.94f),s.put(-w*.6f,w*.765f,.94f),0xfff0d8,3);}s.turn=was;break;}
 case Lotus:{ // The Grand Lisboa: an egg of gold below, and a stalk that opens like a lotus.
  constexpr uint32_t gold=0xd0a040;const int n=near_?24:12;s.drum(n,w,w*.98f,low,.02f,0x8a6a30,39);{S k=s;k.dome(0,0,n,w*.98f,.02f,H*.15f,gold);}for(float t:{.05f,.09f,.13f})s.drum(n,w*.985f*std::sqrt(std::max(.02f,1-std::pow((t-.02f)/.15f,2.f)))+.3f,w*.985f*std::sqrt(std::max(.02f,1-std::pow((t-.02f)/.15f,2.f)))+.3f,t,t+.006f,0xffd880,3);
  const int l=near_?10:5;auto r=[&](float t){return w*(.30f+.06f*std::cos(t*6)+.50f*std::pow(std::max(0.f,t-.30f)/.70f,1.7f));};constexpr int petals=8;
  for(int j=0;j<l;j++){const float a=.13f+.75f*j/l,b=.13f+.75f*(j+1)/l;s.drum(petals*2,r(a),r(b),a,b,j&1?0xc8983cu:0x9aa8a0u,35);}
  for(int i=0;i<petals*2;i++){const float a=6.2831853f*i/(petals*2),q=6.2831853f/(petals*2),hi=i&1?.97f:1.f,R=r(.88f);
   s.face(s.at(R*.98f,a-q*.5f,.86f),s.at(R*.98f,a+q*.5f,.86f),s.at(R*1.12f,a+q*.08f,hi),s.at(R*1.12f,a-q*.08f,hi),gold,39);s.face(s.at(R*.97f,a+q*.5f,.86f),s.at(R*.97f,a-q*.5f,.86f),s.at(R*1.11f,a-q*.08f,hi),s.at(R*1.11f,a+q*.08f,hi),shade(gold,.8f),39);
   s.rod(s.at(r(.13f)*1.02f,a,.13f),s.at(r(.5f)*1.02f,a,.5f),w*.014f,0xffd070,39);s.rod(s.at(r(.5f)*1.02f,a,.5f),s.at(r(.88f)*1.02f,a,.88f),w*.014f,0xffd070,3);}
  s.lid(petals*2,r(.88f),.885f,0x8a7a50);break;}
 case Ruin:{ // The front of St Paul's: what the fire left, five storeys of stone with the sky behind.
  constexpr uint32_t stone=0xc9bda2;constexpr float q[][3]={{1,-1,.27f},{1,.27f,.50f},{.66f,.50f,.68f},{.50f,.68f,.82f}};s.block(0,0,w*1.06f,d*1.1f,w*1.06f,d*1.1f,low,.03f,0xa9a08c,39);
  for(const auto& k:q){const float t0=std::max(low,k[1]);s.block(0,0,w*k[0],d*.72f,w*k[0],d*.72f,t0,k[2],stone,39,0xb0a58c);s.block(0,0,w*k[0]*1.03f,d,w*k[0]*1.03f,d,k[2]-.022f,k[2],0xd8cdb4,39);
   const int n=k[0]>.9f?10:k[0]>.6f?6:4;const float a=std::max(0.f,t0);bothWays(s,[&]{for(int i=0;i<=n;i++)if(near_||i%2==0)s.rod(s.put(w*k[0]*.95f*(2.f*i/n-1),d*.86f,a),s.put(w*k[0]*.95f*(2.f*i/n-1),d*.86f,k[2]-.02f),w*.020f,0xdcd2ba,39);});}
  bothWays(s,[&]{arch(s,0,d*.76f,w*.10f,.03f,.20f,Dark);for(float e:{-1.f,1.f}){arch(s,e*w*.48f,d*.76f,w*.07f,.03f,.16f,Dark);arch(s,e*w*.48f,d*.76f,w*.055f,.31f,.44f,0x3a4650);}arch(s,0,d*.76f,w*.07f,.31f,.45f,0x3a4650);arch(s,0,d*.76f,w*.06f,.53f,.64f,0x5a4a3a);arch(s,0,d*.76f,w*.05f,.70f,.78f,0x5a4a3a);
   T(s,s.put(-w*.52f,d*.72f,.82f),s.put(w*.52f,d*.72f,.82f),s.put(0,d*.72f,.955f),stone,39,std::sin(s.turn),0,std::cos(s.turn));
   s.face(s.put(w*.52f,d*.72f,.82f),s.put(w*.52f,-d*.72f,.82f),s.put(0,-d*.72f,.955f),s.put(0,d*.72f,.955f),0xb8ac92,39);
   for(float e:{-1.f,1.f})T(s,s.put(e*w*.66f,d*.6f,.50f),s.put(e*w*(e>0?.98f:.66f)*(e>0?1:1),d*.6f,.50f),s.put(e*w*.66f,d*.6f,.64f),stone,39,std::sin(s.turn),0,std::cos(s.turn));});
  for(float e:{-1.f,1.f})s.rod(s.put(e*w*.94f,0,.50f),s.put(e*w*.94f,0,.60f),w*.03f,stone,39);s.rod(s.put(0,0,.94f),s.put(0,0,1),w*.014f,0x8a8478,39);s.rod(s.put(-w*.05f,0,.98f),s.put(w*.05f,0,.98f),w*.014f,0x8a8478,39);break;}
 case Potala:{ // White walls that lean inwards, a red palace in their midst, gilt roofs.
  constexpr uint32_t white=0xdcd7cb,red=0x7e2f26,win=0x2e2620;
  auto wall=[&](float u,float v,float a,float b,float t0,float t1,uint32_t rgb,int rows){const float k=.965f;s.block(u,v,a,b,a*k,b*k,t0,t1,rgb,39,0x9a8f80);s.block(u,v,a*k*1.012f,b*k*1.02f,a*k*1.012f,b*k*1.02f,t1-.030f,t1-.002f,rgb==red?0x5a221cu:0x8a3a2cu,39,0x9a8f80);
   if(!near_)rows=std::min(rows,2);const int n=std::clamp(int(a/(w*.030f)),3,14);const float T=std::max(0.f,t0);for(int j=0;j<rows;j++)for(int i=0;i<n;i+=near_?1:2){const float t=T+(t1-T)*(j+.45f)/rows*.90f,f=1-(1-k)*(t-T)/(t1-T),x_=u+a*.90f*(2*(i+.5f)/n-1),h=a*.20f/n,y=v+b*f*1.004f+.12f;s.face(s.put(x_-h,y,t),s.put(x_+h,y,t),s.put(x_+h*.85f,y,t+.022f),s.put(x_-h*.85f,y,t+.022f),(i*5+j*3)%7?win:0xffc070u,(i*5+j*3)%7?0:3);}};
  const bool great=tall>60;
  if(great){ // Ramps that climb the hill to and fro.
   for(int i=0;i<3;i++)s.block(0,d*(.90f-.16f*i),w*(.96f-.10f*i),d*.09f,w*(.94f-.10f*i),d*.07f,low,.07f+.09f*i,0xcbc5b8,39,0xb5aea0);
   wall(-w*.56f,d*.02f,w*.42f,d*.46f,low,.58f,white,5);wall(w*.52f,d*.02f,w*.45f,d*.46f,low,.60f,white,5);wall(-w*.84f,-d*.05f,w*.15f,d*.52f,low,.50f,white,4);wall(w*.86f,-d*.05f,w*.13f,d*.50f,low,.66f,0xd9c27a,4);
   wall(0,-d*.02f,w*.40f,d*.56f,low,.64f,white,5);wall(-w*.02f,-d*.05f,w*.28f,d*.52f,.60f,.90f,red,5);wall(w*.40f,-d*.12f,w*.16f,d*.40f,.60f,.80f,white,3);wall(-w*.42f,-d*.12f,w*.16f,d*.40f,.58f,.76f,0xa8442f,3);
   for(const auto& q:{std::array<float,4>{-.16f,0,.10f,.90f},{.04f,-.1f,.08f,.90f},{.18f,0,.07f,.90f},{-.05f,.25f,.06f,.895f},{.40f,-.1f,.07f,.80f},{-.42f,-.1f,.06f,.76f}}){s.block(w*q[0],d*q[1],w*q[2]*.7f,d*.13f,w*q[2]*.7f,d*.13f,q[3]-.01f,q[3]+.03f,0x8a2f24,39);s.hip(w*q[0],d*q[1],w*q[2],d*.20f,w*q[2]*.55f,0,q[3]+.03f,q[3]+.095f,.012f,Gold);}
  }else{wall(0,0,w*.96f,d*.94f,low,.52f,white,3);wall(0,-d*.10f,w*.62f,d*.66f,.50f,.72f,red,2);wall(-w*.74f,0,w*.20f,d*.70f,.48f,.60f,white,1);wall(w*.74f,0,w*.20f,d*.70f,.48f,.60f,white,1);
   for(const auto& q:{std::array<float,2>{-.30f,-.3f},{.30f,-.3f},{0,.25f},{0,-.45f}}){s.block(w*q[0],d*q[1],w*.13f,d*.11f,w*.13f,d*.11f,.70f,.80f,0x8a2f24,39);s.hip(w*q[0],d*q[1],w*.20f,d*.19f,w*.10f,0,.80f,.97f,.025f,Gold);}
   s.rod(s.put(0,d*.25f,.95f),s.put(0,d*.25f,1),m*.02f,Gold,39);}
  break;}
 case Gothic:{ // A nave between two towers with spires.
  const uint32_t stone=w>34?0xa9a49a:tall>50?0xb07a58:0xb9b2a4,roof=0x5c4a42;const float a=w*.28f;s.block(0,-d*.10f,w*.62f,d*.88f,w*.62f,d*.88f,low,.30f,stone,39);s.gable(0,-d*.10f,1,1,.30f,.30f,roof,stone);
  {S k=s.beside(0,-d*.10f,1.5707963f);k.gable(0,0,d*.88f,w*.66f,.30f,.50f,roof,stone);}for(float e:{-1.f,1.f})s.block(e*w*.80f,-d*.14f,w*.20f,d*.76f,w*.20f,d*.76f,low,.18f,stone,39,roof);s.block(0,-d*.42f,w*.98f,d*.16f,w*.98f,d*.16f,low,.30f,stone,39,roof); // Aisles and the crossing.
  for(float e:{-1.f,1.f}){const float u=e*(w*.98f-a),v=d-a;s.block(u,v,a,a,a*.95f,a*.95f,low,.62f,stone,39);s.block(u,v,a*1.04f,a*1.04f,a*1.04f,a*1.04f,.615f,.632f,shade(stone,1.15f),39);S k=s.beside(u,v);k.drum(8,a*.95f,a*.03f,.632f,.965f,roof==0?0:0x6a5048,39,.3926991f);k.rod(k.at(0,0,.955f),k.at(0,0,1),a*.06f,Gold,39);
   for(int i=0;i<4;i++){if(near_){S c=s.beside(u+(i&1?a:-a)*.86f,v+(i&2?a:-a)*.86f);c.drum(4,a*.15f,a*.02f,.63f,.72f,stone,39,.7853982f);}S g=s.beside(u,v,1.5707963f*i);arch(g,0,a*1.0f,a*.22f,.46f,.58f,Dark);if(near_){arch(g,0,a*1.01f,a*.18f,.28f,.38f,0x3a4650);g.face(g.put(-a,a*1.03f,.42f),g.put(a,a*1.03f,.42f),g.put(a,a*1.03f,.432f),g.put(-a,a*1.03f,.432f),shade(stone,1.2f),39);}}}
  s.block(0,d-a*.9f,w*.44f,a*.7f,w*.44f,a*.7f,low,.44f,stone,39);{const float v=d-a*.19f;arch(s,0,v,w*.11f,0,.16f,Dark);S c=s.beside(0,v);const int n=near_?12:6;for(int i=0;i<n;i++){const float q=6.2831853f*i/n,q1=6.2831853f*(i+1)/n,r=w*.15f;T(s,c.put(0,.05f,.31f),c.put(std::sin(q1)*r,.05f,.31f+std::cos(q1)*r/H),c.put(std::sin(q)*r,.05f,.31f+std::cos(q)*r/H),i&1?0x6a86c8:0xffc878,i&1?39:3,std::sin(turn),0,std::cos(turn));}
   T(s,s.put(-w*.44f,v,.44f),s.put(w*.44f,v,.44f),s.put(0,v,.56f),stone,39,std::sin(turn),0,std::cos(turn));}
  break;}
 case Onion:{ // Brick, a great dome over the middle, tents and small domes around.
  const uint32_t brick=0x9a5038,green=0x3f7d5c;const int n=near_?16:10;s.block(0,0,w*.96f,d*.52f,w*.96f,d*.52f,low,.36f,brick,39);s.block(0,0,w*.52f,d*.97f,w*.52f,d*.97f,low,.40f,brick,39);s.block(0,0,w*.985f,d*.54f,w*.985f,d*.54f,.33f,.355f,0xd8c8a8,39);s.block(0,0,w*.54f,d*.985f,w*.54f,d*.985f,.37f,.395f,0xd8c8a8,39);
  {const float was=s.turn;for(int i=0;i<4;i++){s.turn=was+1.5707963f*i;const float v=(i&1?w:d)*(i&1?.962f:.972f),q=m*.5f;arch(s,0,v,q*.30f,0,.20f,Dark);if(near_)for(float e:{-1.f,1.f})arch(s,e*q*.66f,v,q*.16f,.06f,.26f,0x3a4650);T(s,s.put(-q,v,.395f),s.put(q,v,.395f),s.put(0,v,.50f),brick,39,std::sin(s.turn),0,std::cos(s.turn));}s.turn=was;}
  const float R=m*.50f;s.walls(8,R*1.02f,R*1.02f,.38f,.44f,brick);s.top(8,R*1.02f,.44f,0x6a5a50);s.drum(n,R*.90f,R*.90f,.44f,.60f,brick,39);if(near_){S k=s;for(int i=0;i<8;i++){k.turn=turn+.7853982f*i;arch(k,0,R*.905f,R*.13f,.465f,.58f,0xffcf88,3);}}s.drum(n,R*.95f,R*.95f,.595f,.612f,0xd8c8a8,39);
  const float q[][2]={{R*.90f,.61f},{R*1.06f,.66f},{R*1.08f,.70f},{R*.98f,.755f},{R*.74f,.81f},{R*.42f,.86f},{R*.16f,.90f},{R*.05f,.93f}};s.lathe(0,0,n,q,8,green);s.finial(R*.08f,.925f,Gold);
  for(float a:{-1.f,1.f})for(float b:{-1.f,1.f}){S k=s.beside(a*w*.60f,b*d*.60f);k.walls(8,m*.17f,m*.17f,low,.46f,brick);k.drum(8,m*.22f,m*.03f,.46f,.66f,green,39);knob(k,m*.035f,.65f,m*.22f);}
  break;}
 case GreatWall:{ // A stretch of wall with its towers, battlements on both sides.
  constexpr uint32_t stone=0xa39a8b;const float b=d*.62f,t=.52f,q=std::min(w*.12f,d*1.2f);const int n=near_?30:8;s.block(0,0,w,b,w,b*.90f,low,t,stone,39,0x8f877a);
  for(float e:{-1.f,1.f}){s.block(0,e*b*.84f,w,b*.06f,w,b*.06f,t,t+.06f,0xada494,39);for(int i=0;i<n;i++)s.block(w*(2*(i+.5f)/n-1),e*b*.84f,w*.55f/n,b*.065f,w*.55f/n,b*.065f,t+.06f,t+.14f,0xada494,39);}
  for(float u:{-1.f,0.f,1.f}){const float c=u*(w-q),f=d*.98f,h=u==0?.92f:.82f;s.block(c,0,q,f,q*.95f,f*.95f,low,h,0x9d9485,39,0x8a8276);for(float e:{-1.f,1.f}){s.block(c,e*f*.90f,q*.95f,f*.05f,q*.95f,f*.05f,h,h+.03f,0xada494,39);s.block(c+e*q*.90f,0,q*.05f,f*.95f,q*.05f,f*.95f,h,h+.03f,0xada494,39);
    if(near_)for(int i=0;i<4;i++){s.block(c+q*.95f*(2*(i+.5f)/4-1),e*f*.90f,q*.13f,f*.052f,q*.13f,f*.052f,h+.03f,h+.08f,0xada494,39);}}
   S k=s.beside(c,0);bothWays(k,[&]{for(int i:{-1,0,1})arch(k,i*q*.52f,f*.985f,q*.13f,t+.08f,t+.22f,Dark);});if(near_&&u==0){k.block(0,0,q*.5f,f*.45f,q*.5f,f*.45f,h,h+.02f,stone,39);}}
  break;}
 case Statue:{ // A figure in a long robe upon a lotus.
  const bool gilt=tall>115,white=tall>=95&&tall<=115;const uint32_t rgb=white?0xdedbd2:gilt?0xc09a48:tall<20?0xb8b4a8:0x9a8a5c;const float a=w*.50f,t0=.20f;const int n=near_?18:10;
  s.drum(n,w,w*.96f,low,.05f,0xa9a398,39);s.lid(n,w*.96f,.05f,0x9a948a);s.drum(n,w*.78f,w*.74f,.05f,.13f,0xb5afa4,39);{const float q[][2]={{w*.52f,.13f},{w*.84f,.165f},{w*.80f,.20f},{w*.3f,.205f}};s.lathe(0,0,n,q,4,white?0xdedbd2:0xb89a58);}
  const float q[][2]={{a*.92f,0},{a*.84f,.10f},{a*.74f,.30f},{a*.78f,.48f},{a*.88f,.64f},{a*.92f,.74f},{a*.78f,.81f},{a*.34f,.845f},{a*.26f,.865f}};robe(s,q,9,.72f,t0,.97f,rgb);
  {const float k=.97f-t0;const float hy=t0+k*.915f;egg(s,0,a*.06f,std::min(a*.40f,k*H*.062f),hy,rgb);s.pillar(0,0,8,a*.20f,a*.10f,hy+k*.045f,1,rgb);
   // Arms: one raised before the chest, one hanging.
   s.rod(s.put(-a*.86f,0,t0+k*.76f),s.put(-a*.80f,a*.34f,t0+k*.55f),a*.17f,rgb,39);s.rod(s.put(-a*.80f,a*.34f,t0+k*.55f),s.put(-a*.34f,a*.84f,t0+k*.66f),a*.13f,rgb,39);s.rod(s.put(a*.86f,0,t0+k*.76f),s.put(a*.92f,a*.25f,t0+k*.44f),a*.17f,rgb,39);
   // Folds.
   if(near_)for(int i=-2;i<=2;i++)s.rod(s.put(i*a*.20f,a*(.66f-.05f*std::abs(i)),t0),s.put(i*a*.13f,a*(.62f-.05f*std::abs(i)),t0+k*.58f),a*.035f,shade(rgb,.82f),39);}
  break;}
 case Seated:{ // A Buddha upon his seat: the great ones of Leshan, Longmen and Lantau.
  const uint32_t rgb=tall>40?0x9c8468:tall>25?0x8f8462:0xb0a590;const float R=std::min(m*.95f,H*.50f),t0=.14f,k=1-t0;const int n=near_?18:10;
  s.drum(n,w,w*.95f,low,.06f,0xa39c90,39);s.lid(n,w*.95f,.06f,0x96908a);{const float q[][2]={{R*.74f,.06f},{R*.98f,.10f},{R*.95f,t0},{R*.2f,t0+.004f}};s.lathe(0,0,n,q,4,shade(rgb,1.12f));}
  // The crossed legs as a flat cushion, the body, shoulders, neck; then the arms and the hands in the lap.
  {const float q[][2]={{R*.84f,0},{R*.92f,.06f},{R*.86f,.13f},{R*.52f,.19f}};robe(s,q,4,.66f,t0,1,rgb,0,R*.20f);}
  {const float q[][2]={{R*.50f,.10f},{R*.44f,.24f},{R*.50f,.42f},{R*.54f,.50f},{R*.42f,.565f},{R*.17f,.60f},{R*.16f,.64f}};robe(s,q,7,.64f,t0,1,rgb,0,-R*.10f);}
  for(float e:{-1.f,1.f}){s.rod(s.put(e*R*.50f,-R*.08f,t0+.51f*k),s.put(e*R*.62f,R*.08f,t0+.27f*k),R*.12f,rgb,39);if(near_)for(int i=0;i<3;i++)s.rod(s.put(e*R*(.10f+.12f*i),R*(.28f-.05f*i),t0+.20f*k),s.put(-e*R*(.06f+.02f*i),R*(.22f-.03f*i),t0+(.44f+.03f*i)*k),R*.022f,shade(rgb,.8f),39);}
  s.rod(s.put(R*.62f,R*.06f,t0+.28f*k),s.put(R*.12f,R*.54f,t0+.19f*k),R*.095f,rgb,39);s.rod(s.put(-R*.62f,R*.06f,t0+.28f*k),s.put(-R*.46f,R*.44f,t0+.42f*k),R*.09f,rgb,39);s.rod(s.put(-R*.46f,R*.42f,t0+.40f*k),s.put(-R*.44f,R*.46f,t0+.54f*k),R*.07f,shade(rgb,1.1f),39);
  {const float r=k*H*.135f;S h=s.beside(0,-R*.06f);const float a=t0+.635f*k,q[][2]={{r*.46f,a},{r*.78f,a+.05f*k},{r*.86f,a+.13f*k},{r*.84f,a+.19f*k}};h.lathe(0,0,n,q,4,rgb);const float c[][2]={{r*.90f,a+.17f*k},{r*.88f,a+.24f*k},{r*.62f,a+.295f*k},{r*.40f,a+.31f*k},{r*.36f,a+.345f*k},{r*.03f,a+.365f*k}};h.lathe(0,0,n,c,6,shade(rgb,.72f));
   for(float e:{-1.f,1.f}){h.rod(h.put(e*r*.90f,0,a+.15f*k),h.put(e*r*.88f,r*.06f,a+.03f*k),r*.09f,rgb,39);if(near_)h.rod(h.put(e*r*.14f,r*.86f,a+.135f*k),h.put(e*r*.46f,r*.74f,a+.135f*k),r*.03f,shade(rgb,.5f),39);}if(near_){h.rod(h.put(0,r*.88f,a+.14f*k),h.put(0,r*.90f,a+.075f*k),r*.06f,rgb,39);h.rod(h.put(-r*.2f,r*.78f,a+.04f*k),h.put(r*.2f,r*.78f,a+.04f*k),r*.035f,shade(rgb,.6f),39);}}
  break;}
 case Bust:{ // A great head and shoulders of stone, looking out over the river.
  constexpr uint32_t stone=0xb98f78;const int n=near_?16:10;const float r=H*.27f;
  const float q[][4]={{1,1,-1,.10f},{.96f,.94f,.10f,.24f},{.80f,.80f,.24f,.34f},{.44f,.56f,.34f,.40f},{.18f,.34f,.40f,.42f}};for(int i=0;i<4;i++)ering(s,n,w*q[i][0],d*q[i][1],w*q[i+1][0],d*q[i+1][1],i?q[i][2]:low,q[i][3],shade(stone,i&1?1.05f:.95f));
  const float c[][2]={{r*.52f,.38f},{r*.54f,.48f},{r*.70f,.50f},{r*.88f,.60f},{r*.92f,.74f},{r*.90f,.84f}};s.lathe(0,0,n,c,6,stone);const float h[][2]={{r*.94f,.62f},{r*1.02f,.74f},{r*1.06f,.84f},{r*.96f,.92f},{r*.62f,.98f},{r*.05f,1}};{S k=s.beside(0,-r*.16f);k.lathe(0,0,n,h,6,shade(stone,.66f));}
  s.rod(s.put(0,r*.90f,.75f),s.put(0,r*1.04f,.65f),r*.11f,stone,39);s.rod(s.put(-r*.26f,r*.82f,.585f),s.put(r*.26f,r*.82f,.585f),r*.05f,shade(stone,.6f),39);for(float e:{-1.f,1.f}){s.rod(s.put(e*r*.20f,r*.90f,.755f),s.put(e*r*.58f,r*.72f,.76f),r*.06f,shade(stone,.5f),39);s.rod(s.put(e*w*.16f,d*.80f,.24f),s.put(e*w*.05f,r*.55f,.43f),w*.04f,shade(stone,1.1f),39);}break;}
 case Hanging:case Dangling:{ // Wooden halls on stilts against a wall of rock.
  constexpr uint32_t rock=0x8f7b62;const int n=near_?9:5;for(int i=0;i<n;i++){const float u=w*(2*(i+.5f)/n-1),r=rough(i*7,3),q=rough(i*3,11);s.block(u,-d*(.62f-.10f*r),w*1.12f/n,d*(.36f+.10f*r),w*.98f/n,d*(.26f+.10f*q),low,.80f+.20f*(i==n/2?1:q),shade(rock,.88f+.2f*r),39,0x6f7a50);}
  const bool tiers=kind==Dangling;const int m_=tiers?(near_?7:5):3;
  if(tiers){ // Hongyadong: storey upon storey of stilt houses, all lit.
   s.block(0,0,w*.985f,d*.55f,w*.985f,d*.50f,low,.80f,0x7a5436,39);for(int j=0;j<m_;j++){const float t=.02f+.86f*j/m_,h=.86f/m_;const int e=near_?8-(j&1):4;s.face(s.put(-w*.97f,d*.60f,t+h*.16f),s.put(w*.97f,d*.60f,t+h*.16f),s.put(w*.97f,d*.60f,t+h*.52f),s.put(-w*.97f,d*.60f,t+h*.52f),0xffb04a,3);for(int i=0;i<e;i++){const float u=w*.94f*(2*(i+.5f)/e-1),a=w*.86f/e;s.block(u,d*.50f,a*.86f,d*.22f,a*.86f,d*.22f,t,t+h*.20f,0x8a5a34,39);if((i+j)%2==0||!near_)s.block(u,d*.56f,a*.70f,d*.22f,a*.70f,d*.22f,t+h*.2f,t+h*.62f,0x6a4226,39);s.hip(u,d*.52f,a*1.02f,d*.44f,a*.72f,0,t+h*.62f,t+h*1.02f,.006f,0x4a4f4c);}}
   for(float u:{-.55f,.1f,.62f}){s.block(u*w,d*.1f,w*.12f,d*.4f,w*.12f,d*.4f,.86f,.92f,0x8a5a34,39);s.hip(u*w,d*.1f,w*.17f,d*.6f,w*.07f,0,.92f,.995f,.006f,0x4a4f4c);}}
  else for(float e:{-1.f,1.f}){const float u=e*w*.48f,f=.34f+.06f*e;s.block(u,d*.10f,w*.40f,d*.52f,w*.40f,d*.52f,f-.02f,f,0x6a4a34,39);for(int i=0;i<(near_?6:3);i++){const int c=near_?5:2;s.rod(s.put(u+w*.36f*(2.f*i/c-1),d*.56f,low),s.put(u+w*.36f*(2.f*i/c-1),d*.56f,f),w*.010f,0x7a4a34,39);}
   for(int j=0;j<m_;j++){const float t=f+.15f*j,a=w*(.36f-.05f*j),b=d*(.44f-.06f*j);s.block(u,0,a,b,a,b,t,t+.085f,Red,39);band(s,u,0,a*1.01f,b*1.01f,t+.055f,t+.075f,Lamp);s.hip(u,0,a*1.14f,b*1.30f,j+1<m_?a*.86f:a*.6f,j+1<m_?b*.8f:0.f,t+.085f,t+(j+1<m_?.15f:.20f),.010f,0x56604f);}}
  if(!tiers){s.block(0,d*.14f,w*.12f,d*.20f,w*.12f,d*.20f,.40f,.42f,0x6a4a34,39);}
  break;}
 case Nine:{ // A red tower of eaves leaning on a cliff: the nine storeys of Mogao, Shibaozhai.
  constexpr uint32_t rock=0x9c8462;for(int i=0;i<5;i++){const float r=rough(i*5,7);s.block(w*(2*(i+.5f)/5-1),-d*.55f,w*.24f,d*.42f,w*.20f,d*.34f,low,.62f+.30f*r,shade(rock,.9f+.2f*r),39,0x8a7a58);}
  const int n=near_?9:6;float t=low;const float h=.90f/n;for(int i=0;i<n;i++){const float a=w*(.74f-.44f*i/n),b=d*(.60f-.26f*i/n),t1=h*(i+1);s.block(0,d*.10f,a,b,a,b,t,t1-h*.38f,Red,39);band(s,0,d*.10f,a*1.01f,b*1.01f,t1-h*.62f,t1-h*.46f,Lamp);s.hip(0,d*.10f,a+w*.13f,b+w*.10f,a*.90f,i+1<n?b*.85f:0.f,t1-h*.38f,i+1<n?t1:.98f,.007f,0x6a6250);t=t1-.005f;}
  s.rod(s.put(0,d*.10f,.96f),s.put(0,d*.10f,1),w*.04f,Gold,39);break;}
 case Cave:{ // Niches and grottoes in a face of rock.
  constexpr uint32_t rock=0xa8906c;const int n=near_?11:6;for(int i=0;i<n;i++){const float r=rough(i*5,19),q=rough(i*11,2);s.block(w*(2*(i+.5f)/n-1),-d*.10f*r,w*1.10f/n,d*(.80f+.1f*r),w*1.05f/n,d*(.66f+.14f*q),low,.74f+.24f*(i==n/2?1:q),shade(rock,.9f+.18f*r),39,0x7a7a50);}
  const int c=near_?12:6;for(int j=0;j<(near_?3:2);j++)for(int i=0;i<c;i++){const float r=rough(i*3+j,j*7);if(r<.18f)continue;arch(s,w*.90f*(2*(i+.5f)/c-1),d*(.92f-.045f*j),w*.030f*(1+r),.08f+.21f*j,.18f+.21f*j+.06f*r,(i+j)%4?Dark:0x6a4a2a);}
  for(float u:{-.45f,.45f}){s.block(u*w,d*.84f,w*.13f,d*.14f,w*.13f,d*.14f,low,.50f,Red,39);for(float t:{.22f,.38f,.50f})s.hip(u*w,d*.84f,w*.17f,d*.155f,w*.11f,t>.45f?0:d*.12f,t,t+.08f,.01f,Grey);}
  {const P3 q=s.put(0,d*.55f,0);Sculptor k{p,q.x,q.z,y0,H*.66f,w*.2f,turn,lod,s.tone};const float R=std::min(w*.16f,d*.42f);k.drum(10,R,R*.8f,0,.14f,0xb8a07c,39);const float e[][2]={{R*.85f,.12f},{R*.70f,.35f},{R*.80f,.56f},{R*.55f,.66f},{R*.25f,.70f}};robe(k,e,5,.7f,0,1,0xc0a884);k.ball(8,std::min(R*.42f,H*.09f),.82f,0xc0a884);}break;}
 case Mausoleum:{ // White walls and blue tiles.
  constexpr uint32_t blue=0x2a5a94;base(w,d,.08f,0xc9c5bb);for(float a:{-1.f,1.f})for(float b:{-1.f,1.f})s.block(a*w*.74f,b*d*.70f,w*.16f,d*.16f,w*.15f,d*.15f,.08f,.50f,0xdedad0,39);s.block(0,0,w*.78f,d*.74f,w*.78f,d*.74f,.08f,.46f,0xdedad0,39);
  s.hip(0,0,w*.96f,d*.94f,w*.60f,d*.50f,.46f,.62f,.02f,blue);s.block(0,0,w*.60f,d*.50f,w*.60f,d*.50f,.60f,.70f,0xdedad0,39);band(s,0,0,w*.604f,d*.504f,.64f,.68f,Lamp);s.hip(0,0,w*.74f,d*.64f,w*.40f,0,.70f,.98f,.025f,blue);s.rod(s.put(-w*.4f,0,.975f),s.put(w*.4f,0,.975f),m*.035f,0x3a6aa4,39);for(int i:{-1,0,1})arch(s,i*w*.26f,d*.745f,w*.085f,.08f,.34f,Dark);break;}
 case Columns:{ // A flat-roofed hall behind a row of columns: the Great Hall of the People.
  const uint32_t stone=0xcfc5ae;base(w,d,.07f,0xb5ada0);s.block(0,0,w*.90f,d*.90f,w*.90f,d*.90f,.07f,.66f,0xb8ab92,39);band(s,0,0,w*.903f,d*.903f,.12f,.56f,0xe8b870);s.block(0,0,w*.97f,d*.97f,w*.97f,d*.97f,.66f,.72f,stone,39);s.block(0,0,w,d,w,d,.72f,.76f,Gold,39);s.block(0,0,w*.66f,d*.66f,w*.66f,d*.66f,.76f,.93f,stone,39);s.block(0,0,w*.70f,d*.70f,w*.70f,d*.70f,.93f,.965f,Gold,39);
  {const float was=s.turn;for(int i=0;i<4;i++){s.turn=was+1.5707963f*i;const float a=i&1?d:w,b=i&1?w:d;const int n=near_?12:6;for(int j=0;j<=n;j++)s.rod(s.put(a*.92f*(2.f*j/n-1),b*.94f,.07f),s.put(a*.92f*(2.f*j/n-1),b*.94f,.66f),m*.022f,0xded5c0,39);}s.turn=was;}
  s.rod(s.put(0,0,.96f),s.put(0,0,1),m*.01f,Steel,39);break;}
 case Mosque:{constexpr uint32_t wall=0xd2bd92,green=0x2f8a72;const int n=near_?16:8;s.block(0,0,w*.94f,d*.90f,w*.94f,d*.90f,low,.38f,wall,39);s.block(0,d*.80f,w*.34f,d*.18f,w*.34f,d*.18f,low,.56f,0xdcc9a2,39);arch(s,0,d*.985f,w*.20f,0,.46f,0x2a6a72,39);arch(s,0,d*.99f,w*.09f,0,.22f,Dark);if(near_)for(int i:{-3,-2,2,3})arch(s,i*w*.235f,d*.905f,w*.075f,.05f,.30f,0x4a6a68);
  s.drum(n,m*.46f,m*.46f,.38f,.50f,wall,39);s.drum(n,m*.465f,m*.465f,.42f,.47f,Lamp,3);s.dome(0,0,n,m*.50f,.50f,H*.30f,green);s.pillar(0,0,6,m*.03f,m*.01f,.79f,.90f,Gold);
  for(float a:{-1.f,1.f})for(float b:{-1.f,1.f}){const bool front=b>0;const float u=a*w*.90f,v=b*d*.86f,t=front?.84f:.50f,r=m*.10f;s.pillar(u,v,n/2,r,r*.72f,low,t,wall);s.pillar(u,v,n/2,r*1.15f,r*1.15f,t-.03f,t,0x2a6a72);if(front)s.pillar(u,v,6,r*.6f,r*.6f,t,t+.05f,Lamp,3);s.dome(u,v,8,r*.85f,t+(front?.05f:0),H*.07f,green);if(front)s.pillar(u,v,4,r*.12f,r*.03f,t+.11f,1,Gold);if(!front)continue;}
  for(float a:{-1.f,1.f})s.dome(a*w*.58f,-d*.2f,n/2,m*.22f,.38f,H*.15f,green);break;}
 case Bazaar:{ // The bazaar of Urumqi: a tower of patterned brick beside domed halls.
  constexpr uint32_t brick=0xb98a58;const int n=near_?16:8;const float r=m*.34f,u=-w*.45f;s.block(w*.34f,0,w*.62f,d*.94f,w*.62f,d*.94f,low,.22f,brick,39);s.block(-w*.45f,0,w*.50f,d*.70f,w*.50f,d*.70f,low,.12f,brick,39);for(int i=0;i<5;i++)arch(s,w*(-.14f+.24f*i),d*.945f,w*.085f,0,.17f,Dark);
  s.dome(w*.34f,0,n,m*.42f,.22f,H*.14f,0xd0a050);for(float a:{-1.f,1.f})for(float b:{-1.f,1.f})s.dome(w*.34f+a*w*.46f,b*d*.70f,8,m*.17f,.22f,H*.06f,0x3a8a8a);
  const int l=near_?8:4;for(int j=0;j<l;j++){const float a=j?.84f*j/l:low,b=.84f*(j+1)/l,k=r*(1-.26f*std::max(0.f,a)),q=r*(1-.26f*b);s.pillar(u,0,n,k,q,a,b,j&1?0xc89a66:brick);s.pillar(u,0,n,q*1.05f,q*1.05f,b-.012f,b,0x8a5a34);}
  s.pillar(u,0,n,r*.98f,r*.98f,.84f,.865f,0x8a5a34);s.pillar(u,0,8,r*.66f,r*.66f,.865f,.915f,Lamp,3);s.dome(u,0,n/2,r*.74f,.915f,H*.06f,0xd0a050);s.pillar(u,0,4,r*.06f,r*.02f,.97f,1,Gold);break;}
 case Yurts:{ // The mausoleum of Genghis Khan: three round halls under gilt and blue domes.
  const int n=near_?16:8;base(w,d,.08f,0xb5afa4);for(int i:{-1,0,1}){const float u=i*w*.62f,r=std::min(i?w*.21f:w*.27f,d*.86f),t=i?.34f:.44f;S k=s.beside(u,0);k.walls(8,r,r,.08f,t,0xe4dfd2);k.walls(8,r*1.01f,r*1.01f,t*.74f,t*.86f,Lamp,3);k.eave(8,r*1.16f,r*.86f,t,t+.07f,.01f,0x2f62a8);k.walls(8,r*.86f,r*.86f,t+.05f,t+.12f,0xe4dfd2);k.eave(8,r*1.02f,r*.74f,t+.12f,t+.18f,.01f,0x2f62a8);k.dome(0,0,n,r*.78f,t+.17f,H*(i?.24f:.28f),Gold);k.pillar(0,0,8,r*.10f,r*.04f,t+(i?.40f:.44f),t+(i?.48f:.56f),Gold);}
  for(float e:{-1.f,1.f}){s.block(e*w*.31f,0,w*.16f,d*.44f,w*.16f,d*.44f,.08f,.26f,0xe4dfd2,39);s.hip(e*w*.31f,0,w*.17f,d*.56f,w*.16f,0,.26f,.36f,.008f,0x2f62a8);}break;}
 case Disc:{ // A wheel of a building standing on its rim; the older one has the square hole of a coin.
  const bool coin=tall<110;const int n=near_?40:20;const float cy=.5f;auto pt=[&](float a,float r,float v){return s.put(std::sin(a)*w*r,v*d,std::max(low,cy+std::cos(a)*.5f*r));};const float hole=coin?.30f:.34f;
  auto in=[&](float a){if(!coin)return hole;const float c=std::max(std::abs(std::sin(a)),std::abs(std::cos(a)));return hole/c*.85f;};const uint32_t rgb=coin?0x9fb6bf:0xc8a660;
  for(int i=0;i<n;i++){const float a=6.2831853f*i/n,b=6.2831853f*(i+1)/n;s.face(pt(a,1,1),pt(b,1,1),pt(b,1,-1),pt(a,1,-1),shade(rgb,.9f),39);
   auto ring=[&](float ra,float rb,float Ra,float Rb,uint32_t c,uint32_t k){ // Front and back, inner radius first.
    s.face(pt(a,ra,1),pt(b,rb,1),pt(b,Rb,1),pt(a,Ra,1),c,k);s.face(pt(b,rb,-1),pt(a,ra,-1),pt(a,Ra,-1),pt(b,Rb,-1),c,k);};
   ring(in(a),in(b),.62f,.62f,rgb,39);ring(.62f,.62f,.66f,.66f,0xffd890,3);ring(.66f,.66f,1,1,i%2?rgb:shade(rgb,1.12f),39);
   s.face(pt(b,in(b),1),pt(a,in(a),1),pt(a,in(a),-1),pt(b,in(b),-1),shade(rgb,.6f),39);}
  s.block(0,0,w*.60f,d*.99f,w*.52f,d*.99f,low,.10f,shade(rgb,.8f),39);if(near_&&!coin)for(float q:{.48f,.80f,.92f})for(int i=0;i<n;i++)for(float v:{-1.015f,1.015f})s.rod(pt(6.2831853f*i/n,q,v),pt(6.2831853f*(i+1)/n,q,v),m*.035f,0x8a6a34,39);break;}
 case Tulou:{ // A round house of earth, open in the middle.
  const int n=near_?32:14;constexpr uint32_t earth=0xc2a276,tile=0x4a4844;s.drum(n,w*.93f,w*.90f,low,.72f,earth,39);s.drum(n,w*1.0f,w*.80f,.66f,.985f,tile,39);s.drum(n,w*.80f,w*.60f,.985f,.68f,tile,39);s.drum(n,w*.66f,w*.66f,low,.72f,0x6a4630,39);for(int i=0;i<n;i++){const float a=6.2831853f*i/n,b=6.2831853f*(i+1)/n;s.face(s.at(w*.655f,b,0),s.at(w*.655f,a,0),s.at(w*.655f,a,.70f),s.at(w*.655f,b,.70f),0x7a5236,39);T(s,s.at(0,0,.01f),s.at(w*.66f,a,.01f),s.at(w*.66f,b,.01f),0x9a9286,0,0,1,0);if(near_)for(float t:{.40f,.56f}){const float m_=.5f*(a+b),q=.12f*(b-a);s.face(s.at(w*.925f,m_-q,t),s.at(w*.925f,m_+q,t),s.at(w*.92f,m_+q,t+.06f),s.at(w*.92f,m_-q,t+.06f),(i*7)%5?Dark:Lamp,(i*7)%5?0:3);}}
  arch(s,0,w*.932f,w*.07f,0,.26f,Dark);for(float r:{.42f}){s.drum(n/2,w*r,w*r,0,.24f,0x8a5a3a,39);s.drum(n/2,w*(r+.05f),w*(r-.08f),.22f,.36f,tile,39);s.drum(n/2,w*(r-.08f),w*(r-.2f),.36f,.24f,tile,39);}s.block(0,0,w*.12f,w*.12f,w*.12f,w*.12f,0,.26f,0x9a4a30,39);s.hip(0,0,w*.19f,w*.17f,w*.08f,0,.26f,.44f,.01f,tile);break;}
 case Egg:{ // A shell of titanium, a curtain of glass drawn open along its middle.
  const int n=near_?36:16,l=near_?9:4;ering(s,n,w,d,w,d,low,.0f,0x8a9298);auto pt=[&](float a,float q){const float c=std::pow(std::cos(q),.80f);return ell(s,a,w*c,d*c,std::sin(q));};
  for(int j=0;j<l;j++)for(int i=0;i<n;i++){const float a=6.2831853f*i/n,b=6.2831853f*(i+1)/n,q0=1.5707963f*j/l,q1=1.5707963f*(j+1)/l;const float u=std::abs(std::sin(.5f*(a+b)))*std::cos(.5f*(q0+q1));const float open=.44f*(1-std::sin(.5f*(q0+q1)))+.06f;const bool glass_=u<open;const P3 A=pt(a,q0),B=pt(b,q0),C=j+1<l?pt(b,q1):s.put(0,0,1),D=j+1<l?pt(a,q1):s.put(0,0,1);
    s.face(A,B,C,D,glass_?0x7f9db0:(i+j)&1?0x9ca3a8:0x92999e,glass_&&(i+j)%2?3u:39u);}
  if(near_)for(float e:{-1.f,1.f})for(int j=0;j<l;j++){auto cut=[&](float q){const float o=.44f*(1-std::sin(q))+.06f,c=std::cos(q),f=std::pow(c,.80f);const float g=std::asin(std::min(1.f,o/std::max(.05f,c)));const P3 a=s.put(e*std::sin(g)*w*f,std::cos(g)*d*f,std::sin(q)+.004f);return a;};const float q0=1.45f*j/l,q1=1.45f*(j+1)/l;s.rod(cut(q0),cut(q1),m*.008f,0xe2e8ec,39);}
  break;}
 case Shells:{ // The opera of Zhuhai: a large and a small shell, upright, back to back.
  const int n=near_?18:9,l=near_?6:3;base(w*.96f,d*.94f,.10f,0xb9bdbf);for(int k=0;k<2;k++){const float R=k?.56f:.88f,u0=k?w*.40f:-w*.20f,v0=k?d*.34f:-d*.20f,cy=.10f+.43f*R,bow=d*(k?.34f:.48f);
   auto pt=[&](float a,float r,float o){const float c=1-r*r;return s.put(u0+std::sin(a)*w*.78f*R*r,v0+(k?-1:1)*0.f+bow*(c*.9f+o)*(k?1.f:1.f),std::max(.02f,cy+std::cos(a)*.52f*R*r));};
   for(int j=0;j<l;j++)for(int i=0;i<n;i++){const float a=6.2831853f*i/n,b=6.2831853f*(i+1)/n,r0=float(j)/l,r1=float(j+1)/l;s.face(pt(a,r0,0),pt(b,r0,0),pt(b,r1,0),pt(a,r1,0),i&1?0xe6e8e6:0xd2d8d8,39);s.face(pt(b,r0,-.12f),pt(a,r0,-.12f),pt(a,r1,-.12f),pt(b,r1,-.12f),i&1?0xb9c4c8:0xa9b6bc,39);if(j+1==l)s.face(pt(b,1,0),pt(a,1,0),pt(a,1,-.12f),pt(b,1,-.12f),0xfff0d8,3);}}
  break;}
 case Crown:{ // The China Pavilion: beams of red, each ring wider than the one below, upon four legs.
  constexpr uint32_t red=0xb02a20;base(w*.62f,d*.62f,.10f,0xb9b2a6);for(float a:{-1.f,1.f})for(float b:{-1.f,1.f})s.block(a*w*.34f,b*d*.34f,w*.12f,d*.12f,w*.12f,d*.12f,.0f,.48f,shade(red,.85f),39);s.block(0,0,w*.46f,d*.46f,w*.46f,d*.46f,.42f,.47f,shade(red,.7f),39);s.face(s.put(-w*.46f,-d*.46f,.42f),s.put(w*.46f,-d*.46f,.42f),s.put(w*.46f,d*.46f,.42f),s.put(-w*.46f,d*.46f,.42f),0x5a1a14);
  constexpr int n=6;for(int i=0;i<n;i++){const float k=.50f+.48f*(i+1)/n,t=.47f+.082f*i;s.block(0,0,w*(k-.06f),d*(k-.06f),w*(k-.05f),d*(k-.05f),t,t+.082f,shade(red,.75f),39,red);
   // Beams crossing at the corners and standing out.
   const int c=near_?i+3:2;for(int j=0;j<=c;j++){const float q=(k-.10f)*(2.f*j/c-1);for(float e:{-1.f,1.f}){s.block(q*w,e*(k-.06f)*d,w*.020f,d*.06f,w*.020f,d*.06f,t+.015f,t+.055f,red,39);s.block(e*(k-.06f)*w,q*d,w*.06f,d*.020f,w*.06f,d*.020f,t+.040f,t+.078f,red,39);}}for(float e:{-1.f,1.f}){s.block(0,e*(k-.03f)*d,w*k,d*.020f,w*k,d*.020f,t+.045f,t+.078f,red,39);s.block(e*(k-.03f)*w,0,w*.020f,d*k,w*.020f,d*k,t+.050f,t+.082f,red,39);}}
  s.block(0,0,w,d,w,d,.962f,1,red,39,0x8a3a30);break;}
 case Paifang:{ // A gate of honour: four posts, three bays, roofs that overlap.
  constexpr uint32_t post=0xa8382a,roof=0x3f7058;for(int i=0;i<4;i++){const float u=w*.90f*(2.f*i/3-1),t=i==1||i==2?.80f:.62f;s.block(u,0,w*.055f,d*.80f,w*.055f,d*.80f,low,.10f,0xc9c4b8,39);s.block(u,0,w*.035f,w*.035f,w*.035f,w*.035f,.10f,t,post,39);}
  auto bay=[&](float u,float a,float t0,float t1){s.block(u,0,a,d*.16f,a,d*.16f,t0,t0+.06f,0x2f62a8,39);s.block(u,0,a,d*.12f,a,d*.12f,t0+.06f,t1,0x2f7a5c,39);bothWays(s,[&]{const float e=s.turn==turn?u:-u;s.face(s.put(e-a*.45f,d*.17f,t0+.065f),s.put(e+a*.45f,d*.17f,t0+.065f),s.put(e+a*.45f,d*.17f,t1-.01f),s.put(e-a*.45f,d*.17f,t1-.01f),Gold,39);});s.hip(u,0,a*1.16f,d*.86f,a*.92f,0,t1,t1+.15f,.022f,roof);s.rod(s.put(u-a*.92f,0,t1+.145f),s.put(u+a*.92f,0,t1+.145f),d*.06f,0xd0a040,39);};
  bay(0,w*.33f,.68f,.84f);for(float e:{-1.f,1.f})bay(e*w*.60f,w*.29f,.50f,.64f);if(near_)for(int i=0;i<4;i++){const float u=w*.90f*(2.f*i/3-1);for(float e:{-1.f,1.f})s.rod(s.put(u,e*d*.75f,.10f),s.put(u,0,.36f),w*.012f,post,39);}break;}
 case Sail:{ // A tower like a sail before the wind: one edge upright, the other a bow.
  const int l=near_?16:7;auto right=[&](float t){return w*(.62f+.36f*std::sin(std::min(1.f,t*1.02f+.10f)*2.6f)-.55f*t*t*t);};auto left=[&](float t){return -w*(.92f-.10f*t);};auto deep=[&](float t){return d*(.94f-.30f*t*t);};
  for(int j=0;j<l;j++){const float a=j?float(j)/l:low,b=float(j+1)/l,A=std::max(0.f,a),l0=left(A),l1=left(b),r0=std::max(l0+w*.1f,right(A)),r1=std::max(l1+w*.1f,right(b)),q0=deep(A),q1=deep(b);
   s.face(s.put(l0,q0*.7f,a),s.put(r0,q0,a),s.put(r1,q1,b),s.put(l1,q1*.7f,b),0x8fb4cc,35);s.face(s.put(r0,-q0,a),s.put(l0,-q0*.7f,a),s.put(l1,-q1*.7f,b),s.put(r1,-q1,b),0x8fb4cc,35);s.face(s.put(l0,-q0*.7f,a),s.put(l0,q0*.7f,a),s.put(l1,q1*.7f,b),s.put(l1,-q1*.7f,b),0x9fc0d4,35);s.face(s.put(r0,q0,a),s.put(r0,-q0,a),s.put(r1,-q1,b),s.put(r1,q1,b),0x9fc0d4,35);
   for(float v:{-1.f,1.f}){s.rod(s.put(r0,v*q0,a),s.put(r1,v*q1,b),m*.035f,0xe6ecef,39);if(near_)s.rod(s.put(r0*1.01f,v*q0*.5f,a),s.put(r1*1.01f,v*q1*.5f,b),m*.018f,0xcfe8ff,3);s.rod(s.put(l0,v*q0*.7f,a),s.put(l1,v*q1*.7f,b),m*.035f,0xe6ecef,39);}}
  {const float l1=left(1),r1=std::max(l1+w*.1f,right(1)),q=deep(1);s.face(s.put(l1,q*.7f,1),s.put(r1,q,1),s.put(r1,-q,1),s.put(l1,-q*.7f,1),0x6b7a84);}break;}
 case Obelisk:{constexpr uint32_t stone=0xcfcabd;const int n=3;for(int i=0;i<n;i++){const float k=1-.20f*i;s.walls(4,w*k,w*k,i?.035f*i:low,.035f*(i+1),0xb9b4a8);s.top(4,w*k,.035f*(i+1),0xa9a498);}
  s.walls(4,w*.42f,w*.40f,.105f,.23f,stone);s.walls(4,w*.47f,w*.47f,.23f,.25f,0xded9cc);s.top(4,w*.47f,.25f,0xb9b4a8);s.walls(4,w*.27f,w*.22f,.25f,.88f,stone);s.face(s.put(-w*.05f,w*.262f,.40f),s.put(w*.05f,w*.262f,.40f),s.put(w*.045f,w*.238f,.80f),s.put(-w*.045f,w*.238f,.80f),Gold,39);
  s.walls(4,w*.30f,w*.30f,.88f,.90f,0xded9cc);s.top(4,w*.30f,.90f,0xb9b4a8);s.walls(4,w*.24f,w*.22f,.90f,.945f,stone);s.eave(4,w*.31f,w*.03f,.945f,1,0,0xded9cc);if(near_)for(int i=0;i<4;i++){S k=s;k.turn+=1.5707963f*i;k.face(k.put(-w*.34f,w*.425f,.125f),k.put(w*.34f,w*.425f,.125f),k.put(w*.33f,w*.415f,.20f),k.put(-w*.33f,w*.415f,.20f),0xe8e4da,39);k.face(k.put(-w*.2f,w*1.003f,-.0f),k.put(w*.2f,w*1.003f,0),k.put(w*.2f,w*.60f,.105f),k.put(-w*.2f,w*.60f,.105f),0xa9a498,39);}break;}
 case Clock:{ // A square tower with a clock on every side.
  const uint32_t stone=tall>60?0xb0a899:0xb07a5c,trim=0xded6c4;s.block(0,0,w,d,w,d,low,.34f,stone,39,0x8a847a);s.block(0,0,w*1.03f,d*1.03f,w*1.03f,d*1.03f,.325f,.345f,trim,39);
  const float a=m*.62f;s.walls(4,a,a*.97f,.34f,.74f,stone);s.walls(4,a*1.07f,a*1.07f,.735f,.755f,trim);s.top(4,a*1.07f,.755f,trim);s.walls(4,a*.74f,a*.70f,.755f,.86f,stone);s.walls(4,a*.80f,a*.80f,.855f,.87f,trim);s.top(4,a*.8f,.87f,trim);s.eave(4,a*.74f,a*.06f,.87f,.965f,0,0x4f7a68);s.rod(s.at(0,0,.955f),s.at(0,0,1),a*.05f,Gold,39);
  for(int i=0;i<4;i++){S k=s;k.turn+=1.5707963f*i;const float r=std::min(a*.55f,H*.065f),v=a*.99f+.1f;const int n=near_?16:8;for(int j=0;j<n;j++){const float q=6.2831853f*j/n,q1=6.2831853f*(j+1)/n;T(s,k.put(0,v,.66f),k.put(std::sin(q1)*r,v,.66f+std::cos(q1)*r/H),k.put(std::sin(q)*r,v,.66f+std::cos(q)*r/H),0xfff1d6,3,std::sin(k.turn),0,std::cos(k.turn));}
   k.rod(k.put(0,v+.1f,.66f),k.put(r*.45f,v+.1f,.66f+r*.25f/H),r*.045f,0x1a1a1a);k.rod(k.put(0,v+.1f,.66f),k.put(-r*.15f,v+.1f,.66f+r*.78f/H),r*.035f,0x1a1a1a);arch(k,0,a*.725f,a*.26f,.77f,.845f,Dark);if(near_)for(float e:{-.5f,0.f,.5f}){arch(k,e*a,a*.995f,a*.13f,.40f,.52f,0x3a4650);arch(k,e*a*1.3f,(i&1?w:d)*1.004f,a*.20f,.06f,.24f,i==0&&e==0?Dark:0x3a4650);}}
  break;}
 case Whirl:{ // May Wind: rings of red steel, turned against each other like a gust.
  const int n=near_?28:14;s.drum(20,w*.9f,w*.9f,low,.02f,0xb5b2aa,39);s.lid(20,w*.9f,.02f,0xa5a29a);constexpr float q[][3]={{.44f,.05f,.10f},{.62f,.14f,.20f},{.78f,.24f,.31f},{.92f,.35f,.43f},{1,.47f,.55f},{.96f,.59f,.67f},{.84f,.70f,.78f},{.64f,.81f,.88f},{.40f,.91f,.97f}};
  int k=0;for(const auto& o:q){const float tilt=.05f*((k&1)?1:-1),off=w*.10f*((k&1)?1:-1)*(1-o[0]*.8f);k++;for(int i=0;i<n;i++){const float a=6.2831853f*i/n,b=6.2831853f*(i+1)/n;auto pt=[&](float g,float t){return s.put(off+std::sin(g)*w*o[0]*.98f,std::cos(g)*w*o[0]*.98f,std::min(1.f,t+tilt*std::sin(g+.6f*k)*.5f+.02f));};s.face(pt(a,o[1]),pt(b,o[1]),pt(b,o[2]),pt(a,o[2]),i&1?0xd0281c:0xb82018,39);{const P3 c=s.put(off,0,0);auto in=[&](P3 g){g.x=c.x+(g.x-c.x)*.96f;g.z=c.z+(g.z-c.z)*.96f;return g;};s.face(in(pt(b,o[1])),in(pt(a,o[1])),in(pt(a,o[2])),in(pt(b,o[2])),0x9a1a14,39);}}}
  s.drum(8,w*.10f,w*.05f,0,.96f,0xb82018,39);break;}
 case Wok:{ // The tower on Victoria Peak: a bowl held up by two walls.
  for(float e:{-1.f,1.f})s.block(e*w*.42f,0,w*.12f,d*.86f,w*.12f,d*.80f,low,.60f,0xc2c7ca,39);s.block(0,0,w*.60f,d*.80f,w*.60f,d*.80f,low,.34f,0x8fa4b0,35);const int n=near_?16:8;auto y=[&](float k){return .98f-.40f*(1-k*k)*1.f-.0f;};
  for(int i=0;i<n;i++){const float a=2.f*i/n-1,b=2.f*(i+1)/n-1;const float y0_=y(a),y1=y(b);s.face(s.put(w*b,-d,y1-.02f),s.put(w*a,-d,y0_-.02f),s.put(w*a,d,y0_-.02f),s.put(w*b,d,y1-.02f),0xaeb6ba,39);for(float e:{-1.f,1.f}){const P3 q0=s.put(w*a,e*d,y0_-.02f),q1=s.put(w*b,e*d,y1-.02f),q2=s.put(w*b,e*d,.98f),q3=s.put(w*a,e*d,.98f);if(e>0)s.face(q0,q1,q2,q3,0xd3d8da,39);else s.face(q1,q0,q3,q2,0xd3d8da,39);}s.face(s.put(w*a,d,.98f),s.put(w*b,d,.98f),s.put(w*b,-d,.98f),s.put(w*a,-d,.98f),0x8a9298);}
  bothWays(s,[&]{s.face(s.put(-w*.74f,d*1.005f,.82f),s.put(w*.74f,d*1.005f,.82f),s.put(w*.86f,d*1.005f,.90f),s.put(-w*.86f,d*1.005f,.90f),0xffe2b0,3);});s.block(0,0,w*.5f,d*.1f,w*.5f,d*.1f,.98f,1,0xd3d8da,39);break;}
 case Hands:{ // Two palms laid together over a pagoda: the stupa of Famen.
  const int l=near_?10:6;constexpr uint32_t gold=0xc9a45a;base(w*.98f,d*.98f,.05f,0xb5afa4);auto out=[&](float t){return t<.46f?w*(.50f+.48f*t/.46f):w*(.98f-.80f*std::pow((t-.46f)/.54f,1.15f));};auto deep=[&](float t){return d*(.80f-.56f*t);};
  auto in=[&](float t){return std::max(w*.018f,t<.46f?w*(.24f+.38f*t/.46f):w*(.62f-.62f*std::pow((t-.46f)/.44f,1.1f)));};
  for(int j=0;j<l;j++){const float a=.05f+.95f*j/l,b=.05f+.95f*(j+1)/l;for(float e:{-1.f,1.f}){const float i0=std::min(in(a),out(a)-w*.05f),i1=std::min(in(b),out(b)-w*.05f),o0=out(a),o1=out(b),q0=deep(a),q1=deep(b),L0=e>0?i0:-o0,R0=e>0?o0:-i0,L1=e>0?i1:-o1,R1=e>0?o1:-i1;
    s.face(s.put(L0,q0,a),s.put(R0,q0,a),s.put(R1,q1,b),s.put(L1,q1,b),gold,39);s.face(s.put(R0,-q0,a),s.put(L0,-q0,a),s.put(L1,-q1,b),s.put(R1,-q1,b),gold,39);s.face(s.put(R0,q0,a),s.put(R0,-q0,a),s.put(R1,-q1,b),s.put(R1,q1,b),e>0?0xd8b870:0x9a7a3a,39);s.face(s.put(L0,-q0,a),s.put(L0,q0,a),s.put(L1,q1,b),s.put(L1,-q1,b),e>0?0x9a7a3a:0xd8b870,39);if(j+1==l)s.face(s.put(L1,q1,1),s.put(R1,q1,1),s.put(R1,-q1,1),s.put(L1,-q1,1),gold);for(float v:{-1.f,1.f})s.rod(s.put(e*i0,v*q0,a),s.put(e*i1,v*q1,b),m*.012f,0xffe2a0,3);}}
  {const P3 q=s.put(0,0,0);Sculptor k{p,q.x,q.z,y0,H*.66f,w*.26f,turn,lod,s.tone};k.walls(4,w*.26f,w*.26f,.07f,.16f,White);float t=.16f;for(int i=0;i<5;i++){const float a=w*(.16f-.022f*i);k.floor(4,a,a*1.35f,a*.86f,t,t+.09f,t+.14f,.01f,0xc9a45a,Gold);t+=.14f;}k.finial(w*.03f,t,Gold);}break;}
 case Vault:{ // The hall over the terracotta army: one great barrel.
  const int n=near_?14:7;constexpr float eave=.34f;base(w,d,eave,0xc8bda6);auto pt=[&](int i,float v){const float a=3.1415927f*i/n;return s.put(-std::cos(a)*w*.985f,v,eave+.62f*std::sin(a));};const int parts=near_?8:3;
  for(int j=0;j<parts;j++)for(int i=0;i<n;i++){const float v0=d*(1-2.f*j/parts)*.985f,v1=d*(1-2.f*(j+1)/parts)*.985f;s.face(pt(i,v0),pt(i+1,v0),pt(i+1,v1),pt(i,v1),(i+j)&1?0x9db0a4:0x93a69a,39);}
  bothWays(s,[&]{for(int i=0;i<n;i++)T(s,s.put(0,d*.985f,eave),pt(i+1,d*.985f),pt(i,d*.985f),0x9fb4c0,39,std::sin(s.turn),0,std::cos(s.turn));s.block(0,d*.95f,w*.52f,d*.045f,w*.52f,d*.045f,low,.62f,0xc8bda6,39);for(int i=-2;i<=2;i++)arch(s,i*w*.19f,d*.996f,w*.065f,0,.40f,0x3a342c);s.face(s.put(-w*.40f,d*.997f,.47f),s.put(w*.40f,d*.997f,.47f),s.put(w*.40f,d*.997f,.57f),s.put(-w*.40f,d*.997f,.57f),0x7a2a20,39);});
  s.rod(s.put(0,-d*.9f,.955f),s.put(0,d*.9f,.955f),w*.03f,0xb4c4ba,39);s.block(0,0,w*.03f,w*.03f,w*.03f,w*.03f,.96f,1,0xb4c4ba,39);break;}
 default:return false;
 }
 return true;
}
}}}
