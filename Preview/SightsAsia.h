#pragma once
// Landmarks of Taiwan, Japan and Korea, kinds 61 to 100. Included by Landmarks.h
// after its Sculptor; the places are in Source/NeonDrive/SightsAsia.inc.
// One kind is a family: its members are told apart by their true proportions (Cut below),
// so a row's sizes decide the number of storeys, the colour and the crown. The places
// where that happens say which building is meant.
#ifdef __GNUC__
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmisleading-indentation"
#endif
namespace ND { namespace Real { namespace SightsAsia {
enum {Temple=61,Memorial,Palace,GrandHotel,BrickHall,RedPagoda,WhiteKeep,BlackKeep,RedTorii,PlainTorii,Gate,KoreanHall,WoodHall,Dome,Stadium,Wheel,
 GlassTower,TwinTower,Skyway,Lighthouse,Seated,Standing,Church,Lattice,WoodPagoda,Hourglass,PodTower,Terminus,AtomicDome,Sun,Parliament,RedHall,Curved,Museum,
 Mirror,Footbridge,GoldPavilion,Archway,StoneTower,Wedge};
static_assert(Wedge==100);
constexpr uint32_t Dark=0x23272b,Warm=0xffc070,White=0xe9e6dd,Stone=0xa9a399,Grey=0x565c62,Gold=0xe8b43c;
struct Cut:Sculptor {
 float d,low,hw,hd,hh; // Half depth here; the true half width, half depth and height.
 Cut(const Sculptor& s,float d_):Sculptor(s),d(d_),low(-9.f/s.H),hw(s.w*.5f),hd(d_*.5f),hh(s.H/1.3f){}
 bool far_()const{return lod>1;}
 float m(float metres)const{return metres/H;}
 // As in Sculptor; the top takes the colour of the walls unless one is given.
 void block(float u,float v,float a,float b,float a1,float b1,float t0,float t1,uint32_t rgb,uint32_t kind=0,uint32_t roof=0){Sculptor::block(u,v,a,b,a1,b1,t0,t1,rgb,kind,roof?roof:kind==35?0x6b7a84:shade(rgb,.86f));}
 // As in Sculptor, but the two halves of a roof meet without a slit.
 void hip(float u,float v,float a,float b,float ra,float rb,float t0,float t1,float lift,uint32_t rgb){
  constexpr float q[5][2]={{-1,1},{1,1},{1,-1},{-1,-1},{-1,1}};const float ma=ra+(a-ra)*.45f,mb=rb+(b-rb)*.45f,tm=t0+(t1-t0)*.36f;const P3 in=put(u,v,t0);
  for(int i=0;i<4;i++){const float*c=q[i],*e=q[i+1];const float cx=.5f*(c[0]+e[0]),cz=.5f*(c[1]+e[1]);
   const P3 a0=put(u+c[0]*a*1.02f,v+c[1]*b*1.02f,t0+lift),b0=put(u+e[0]*a*1.02f,v+e[1]*b*1.02f,t0+lift),c0=put(u+cx*a,v+cz*b,t0),a1=put(u+c[0]*ma,v+c[1]*mb,tm),b1=put(u+e[0]*ma,v+e[1]*mb,tm),c1=put(u+cx*ma,v+cz*mb,tm);
   face(a0,c0,c1,a1,rgb,39);face(c0,b0,b1,c1,rgb,39);face(a1,b1,put(u+e[0]*ra,v+e[1]*rb,t1),put(u+c[0]*ra,v+c[1]*rb,t1),rgb,39);p.tri(in,c0,a0,shade(rgb,.5f),0,0,-1,0);p.tri(in,b0,c0,shade(rgb,.5f),0,0,-1,0);}
  if(rb>0)face(put(u-ra,v+rb,t1),put(u+ra,v+rb,t1),put(u+ra,v-rb,t1),put(u-ra,v-rb,t1),rgb,39);
 }
 void eave(int n,float e,float a,float t0,float t1,float lift,uint32_t rgb){
  const float o=3.1415927f/n,k=1.f/std::cos(o),r=a+(e-a)*.45f,tm=t0+(t1-t0)*.36f;const P3 in=at(0,0,t0);
  for(int i=0;i<n;i++){const float u=2*o*i+o,v=u+2*o,c=u+o;const P3 a0=at(e*k*1.02f,u,t0+lift),b0=at(e*k*1.02f,v,t0+lift),c0=at(e,c,t0),a1=at(r*k,u,tm),b1=at(r*k,v,tm),c1=at(r,c,tm);
   face(a0,c0,c1,a1,rgb,39);face(c0,b0,b1,c1,rgb,39);face(a1,b1,at(a*k,v,t1),at(a*k,u,t1),rgb,39);p.tri(in,c0,a0,shade(rgb,.5f),0,0,-1,0);p.tri(in,b0,c0,shade(rgb,.5f),0,0,-1,0);}
 }
 // Upright panels on the walls of a box: n across front and back, k along the sides.
 void panes(float u,float v,float a,float b,int n,int k,float t0,float t1,float share,uint32_t rgb,uint32_t kind=0){
  if(far_()){n=n?1:0;k=k?1:0;share=.9f;const float mid=.5f*(t0+t1),half=(t1-t0)*.28f;t0=mid-half;t1=mid+half;}
  const float e=.12f;
  for(int side=0;side<4;side++){const int c=side&1?k:n;const float l=side&1?b:a,o=(side&1?a:b)+e;
   for(int i=0;i<c;i++){const float q=l*((2*i+1.f)/c-1),h=l/c*share;
    auto P=[&](float s,float t){return side==0?put(u+s,v+o,t):side==1?put(u+o,v-s,t):side==2?put(u-s,v-o,t):put(u-o,v+s,t);};
    face(P(q-h,t0),P(q+h,t0),P(q+h,t1),P(q-h,t1),rgb,kind);}}
 }
 // Columns around a box, n across and k deep, ends included.
 void columns(float u,float v,float a,float b,int n,int k,float t0,float t1,float half,uint32_t rgb){
  if(far_())return;
  for(int i=0;i<n;i++)for(float s:{-1.f,1.f}){const float q=n>1?a*(2.f*i/(n-1)-1):0;rod(put(u+q,v+s*b,t0),put(u+q,v+s*b,t1),half,rgb,39);}
  for(int i=1;i+1<k;i++)for(float s:{-1.f,1.f}){const float q=b*(2.f*i/(k-1)-1);rod(put(u+s*a,v+q,t0),put(u+s*a,v+q,t1),half,rgb,39);}
 }
 // The roof of a great hall: hipped below, gabled above.
 void irimoya(float u,float v,float a,float b,float t0,float t1,float lift,uint32_t rgb,uint32_t wall){
  const float t=t0+(t1-t0)*.48f;hip(u,v,a,b,a*.66f,b*.42f,t0,t,lift,rgb);gable(u,v,a*.68f,b*.46f,t-.002f,t1,rgb,wall);
  rod(put(u-a*.68f,v,t1),put(u+a*.68f,v,t1),std::min(b*.035f+.25f,H*.012f),shade(rgb,.72f),39);
 }
 // A hall with its roof: walls a by b from t0, eaves at t1, ridge at t2, overhang over.
 void hall(float u,float v,float a,float b,float t0,float t1,float t2,float over,float lift,uint32_t wall,uint32_t post,uint32_t roof,int bays){
  block(u,v,a,b,a,b,t0,t1,wall,39);panes(u,v,a,b,bays,std::max(2,int(bays*b/a+.5f)),t0+(t1-t0)*.10f,t0+(t1-t0)*.72f,.36f,Dark);
  panes(u,v,a,b,1,1,t0+(t1-t0)*.80f,t0+(t1-t0)*.88f,.96f,Warm,3);
  columns(u,v,a+over*.45f,b+over*.45f,bays+1,0,t0,t1+.004f,std::max(.25f,a/bays*.10f),post);irimoya(u,v,a+over,b+over,t1,t2,lift,roof,wall);
 }
 // Ridge ends like a swallow's tail.
 void swallow(float u,float v,float a,float t,float up,float thick,uint32_t rgb){
  for(float s:{-1.f,1.f}){const P3 k=put(u+s*a*.55f,v,t),e=put(u+s*a*1.02f,v,t+up*.55f),f=put(u+s*a*1.10f,v,t+up);rod(put(u,v,t),k,thick,rgb,39);rod(k,e,thick,rgb,39);if(!far_())rod(e,f,thick*.6f,rgb,39);}
 }
 void steps(float a,float b,int n,float t,uint32_t rgb){for(int i=0;i<n;i++){const float k=1-.06f*i;block(0,0,a*k,b*k,a*k,b*k,i?t*i/n:low,t*(i+1)/n,shade(rgb,1-.05f*(i&1)),0,shade(rgb,.92f));}}
 // An ellipse-shaped wall, closed above or not. a across, b deep.
 void oval(int n,float u,float v,float a0,float b0,float a1,float b1,float t0,float t1,uint32_t rgb,uint32_t kind=39){
  for(int i=0;i<n;i++){const float p0=6.2831853f*i/n,p1=6.2831853f*(i+1)/n;
   face(put(u+std::sin(p0)*a0,v+std::cos(p0)*b0,t0),put(u+std::sin(p1)*a0,v+std::cos(p1)*b0,t0),put(u+std::sin(p1)*a1,v+std::cos(p1)*b1,t1),put(u+std::sin(p0)*a1,v+std::cos(p0)*b1,t1),rgb,kind);}
 }
 void plate(int n,float u,float v,float a,float b,float t,uint32_t rgb,bool under=false){
  const P3 c=put(u,v,t);for(int i=0;i<n;i++){const float p0=6.2831853f*i/n,p1=6.2831853f*(i+1)/n;const P3 q=put(u+std::sin(p0)*a,v+std::cos(p0)*b,t),r=put(u+std::sin(p1)*a,v+std::cos(p1)*b,t);if(under)p.tri(c,r,q,rgb,0,0,-1,0);else p.tri(c,q,r,rgb,0,0,1,0);}
 }
 // An egg with its own three half axes, in metres; for the bodies of statues.
 void egg(float u,float v,float y,float a,float b,float c,uint32_t rgb,int n=10){
  if(far_())n=6;const int k=std::max(3,n/2);const float s=std::sin(turn),q=std::cos(turn);
  for(int j=0;j<k;j++)for(int i=0;i<n;i++){
   P3 P[4],N{0,0,0};for(int e=0;e<4;e++){const float f=6.2831853f*(i+(e==1||e==2))/n,g=3.1415927f*(j+(e>1))/k-1.5707963f;const float x_=std::cos(g)*std::sin(f),y_=std::sin(g),z_=std::cos(g)*std::cos(f);
    P[e]=put(u+x_*a,v+z_*b,0);P[e].y=y0+y+y_*c;const float nx=x_/a,ny=y_/c,nz=z_/b;N.x+=nx*q+nz*s;N.y+=ny;N.z+=-nx*s+nz*q;}
   const float l=1/std::max(1e-6f,std::sqrt(N.x*N.x+N.y*N.y+N.z*N.z));
   if(j)p.tri(P[0],P[1],P[2],shade(rgb,tone),39,N.x*l,N.y*l,N.z*l);if(j+1<k||!j)p.tri(P[0],P[2],P[3],shade(rgb,tone),39,N.x*l,N.y*l,N.z*l);}
 }
 void arch(float u,float v,float a,float t0,float t1,float half,uint32_t rgb){ // A dark opening with a round head, front and back.
  const int n=far_()?3:7;const float y=t1-a/H;for(float s:{1.f,-1.f}){const float o=v+s*half;
   auto f=[&](float x0,float y_0,float x1,float y_1,float x2,float y_2,float x3,float y_3){if(s>0)face(put(u+x0,o,y_0),put(u+x1,o,y_1),put(u+x2,o,y_2),put(u+x3,o,y_3),rgb);else face(put(u-x0,o,y_0),put(u-x1,o,y_1),put(u-x2,o,y_2),put(u-x3,o,y_3),rgb);};
   f(-a,t0,a,t0,a,y,-a,y);for(int i=0;i<n;i++){const float q=3.1415927f*i/n,r=3.1415927f*(i+1)/n;f(0,y,std::cos(q)*a,y+std::sin(q)*a/H,std::cos(r)*a,y+std::sin(r)*a/H,0,y-.0001f);}}
 }
};
inline void temple(Cut& s){ // Hokkien temples; one hall alone if it is not much deeper than wide.
 const float w=s.w,d=s.d;constexpr uint32_t roof=0xc9622c,wall=0x9c3b2c,post=0x8a8478;const bool one=s.hd<s.hw*1.15f;
 s.block(0,0,w,d,w,d,s.low,.06f,0xb4a996,0,0xa79c8a);
 auto tiers=[&](float v,float b,float a,float top_,int n){float t=.06f;const float h=(top_-t)/n;
  for(int i=0;i<n;i++){const float k=1-.22f*i,wallTop=t+h*(i?.40f:.55f);s.hall(0,v,a*k*.84f,b*k*.78f,t,wallTop,t+h*1.04f,a*k*.12f,.018f,wall,post,roof,i?3:5);
   s.swallow(0,v,a*k*.66f,t+h*1.04f,.055f,w*.014f+.12f,0xd9b24a);t+=h*.92f;}
  if(!s.far_())for(float u:{-.35f,0.f,.35f})s.egg(u*a,v,(t+h*.14f)*s.H,w*.03f+.2f,w*.03f+.2f,w*.035f+.3f,u==0?0xd8a030:0x3f8a7a,6);};
 if(one){tiers(0,d,w,.94f,2);return;}
 tiers(d*.72f,d*.26f,w,.70f,1);tiers(-d*.12f,d*.34f,w*.80f,.95f,2);tiers(-d*.76f,d*.22f,w*.92f,.80f,1);
 for(float u:{-1.f,1.f}){s.block(u*w*.90f,-d*.05f,w*.09f,d*.60f,w*.09f,d*.60f,.06f,.36f,wall,39);s.gable(u*w*.90f,-d*.05f,w*.11f,d*.60f,.36f,.50f,roof,wall);}
}
inline void memorial(Cut& s){
 const float w=s.w,d=s.d,k=s.hh/s.hw;
 if(k>2.4f){ // Chung Tai Chan: wings that step up to a glass crown and a gold lotus.
  constexpr uint32_t stone=0xc9b690;s.block(0,0,w,d,w*.96f,d*.94f,s.low,.12f,stone,39);s.panes(0,0,w*.98f,d*.97f,13,9,.02f,.09f,.3f,Dark);
  s.block(0,0,w*.80f,d*.78f,w*.72f,d*.70f,.12f,.34f,stone,39);s.panes(0,0,w*.76f,d*.74f,11,7,.15f,.30f,.25f,0x4a5560);
  s.block(0,0,w*.50f,d*.60f,w*.40f,d*.52f,.34f,.60f,stone,39);s.panes(0,0,w*.46f,d*.56f,5,5,.37f,.56f,.28f,0x4a5560);
  s.hip(0,0,w*.50f,d*.62f,w*.34f,d*.40f,.60f,.67f,.01f,0xc8973c);
  s.block(0,0,w*.30f,d*.36f,w*.26f,d*.32f,.67f,.76f,0x86a9b8,39);s.hip(0,0,w*.36f,d*.42f,w*.14f,d*.16f,.76f,.83f,.01f,0xc8973c);
  s.lid(12,w*.16f,.83f,Gold);s.pillar(0,0,12,w*.12f,w*.17f,.83f,.87f,Gold);s.dome(0,0,12,w*.16f,.87f,s.H*.085f,Gold);s.rod(s.at(0,0,.94f),s.at(0,0,1),w*.02f,Gold,39);
  for(float u:{-1.f,1.f}){s.block(u*w*.78f,d*.5f,w*.16f,d*.34f,w*.12f,d*.28f,.12f,.24f,stone,39);s.hip(u*w*.78f,d*.5f,w*.17f,d*.34f,w*.02f,d*.02f,.24f,.31f,.01f,0xc8973c);}
  return;}
 if(k<1.45f){ // Budokan and the sumo hall: a broad roof of eight sides over white walls.
  const bool sumo=k<1.0f;const uint32_t roof=sumo?0x5f8f7e:0x5a8a78;const int n=sumo?4:8;const float e=w*.86f;
  s.walls(n,w*.98f,w*.95f,s.low,.10f,Stone);s.top(n,w*.95f,.10f,0x8f8a80);s.walls(n,w*.80f,w*.80f,.10f,.40f,White);
  for(int i=0;i<n;i++){const float a=6.2831853f*i/n;Sculptor q=s.beside(0,0,a);if(!s.far_())for(int j=-2;j<=2;j++)q.face(q.put(j*w*.11f-w*.035f,w*.805f,.14f),q.put(j*w*.11f+w*.035f,w*.805f,.14f),q.put(j*w*.11f+w*.035f,w*.805f,.34f),q.put(j*w*.11f-w*.035f,w*.805f,.34f),0x3c4650);}
  s.walls(n,w*.805f,w*.805f,.355f,.38f,Warm,3);s.eave(n,e,w*.34f,.40f,.66f,.03f,roof);s.eave(n,w*.36f,w*.05f,.66f,.88f,0,roof);
  if(sumo){s.walls(4,w*.20f,w*.20f,.66f,.80f,White);s.eave(4,w*.30f,w*.03f,.80f,.97f,.01f,roof);}else{s.ball(10,w*.055f,.91f,Gold);s.rod(s.at(0,0,.9f),s.at(0,0,1),w*.012f,Gold,39);}
  return;}
 // Chiang Kai-shek Memorial Hall: white steps and walls, a blue roof of eight sides in two tiers.
 constexpr uint32_t blue=0x2d55b0,marble=0xeeebe4;
 for(int i=0;i<3;i++){const float a=w*(1-.10f*i);s.walls(4,a,a*.98f,i?.085f*i:s.low,.085f*(i+1),marble);s.top(4,a*.98f,.085f*(i+1),0xc9c5bb);}
 s.block(0,w*.86f,w*.17f,w*.13f,w*.17f,w*.02f,s.low,.255f,0xd9d5cb,39);
 s.walls(4,w*.62f,w*.60f,.255f,.60f,marble);for(int i=0;i<4;i++){Sculptor q=s.beside(0,0,i*1.5707963f);q.face(q.put(-w*.14f,w*.625f,.255f),q.put(w*.14f,w*.625f,.255f),q.put(w*.14f,w*.615f,.50f),q.put(-w*.14f,w*.615f,.50f),0x3a3d45);}
 s.top(4,w*.60f,.60f,0xc9c5bb);s.walls(8,w*.50f,w*.50f,.60f,.645f,0xb04a34);s.walls(8,w*.505f,w*.505f,.61f,.625f,Warm,3);s.eave(8,w*.68f,w*.42f,.645f,.75f,.035f,blue);
 s.walls(8,w*.42f,w*.42f,.75f,.785f,0xb04a34);s.eave(8,w*.54f,w*.04f,.785f,.955f,.035f,blue);s.finial(w*.045f,.945f,Gold);
}
inline void palace(Cut& s){
 const float w=s.w,d=s.d;
 if(s.hh<24){ // Shuri Castle: vermilion and red tiles, a curved gable over the door.
  constexpr uint32_t red=0xa83428,tile=0xb0503a;s.steps(w,d,2,.12f,0xb9b2a4);s.hall(0,0,w*.84f,d*.70f,.12f,.34f,.52f,w*.08f,.012f,red,0xc04030,tile,9);
  s.hall(0,0,w*.76f,d*.60f,.44f,.62f,.94f,w*.09f,.014f,red,0xc04030,tile,7);s.hall(0,d*.74f,w*.24f,d*.16f,.12f,.44f,.62f,w*.05f,.02f,0xc24a34,0xd8a040,tile,3);
  for(float u:{-.55f,.55f})s.rod(s.put(u*w,0,.93f),s.put(u*w*1.1f,0,1),w*.02f,Gold,39);return;}
 if(s.hw>s.hd*1.9f){ // The Palace Museum: sand walls, jade roofs, a pavilion on either wing.
  constexpr uint32_t jade=0x3f8f7a,wall=0xd9c79c;s.block(0,0,w,d,w*.98f,d*.96f,s.low,.16f,0xcfc2a4,39);s.panes(0,0,w*.99f,d*.98f,15,5,.03f,.12f,.22f,0x5a5040);
  s.block(0,0,w*.86f,d*.66f,w*.86f,d*.66f,.16f,.44f,wall,39);s.panes(0,0,w*.86f,d*.66f,13,4,.22f,.40f,.30f,0x54605c);s.hip(0,0,w*.93f,d*.78f,w*.74f,d*.40f,.44f,.54f,.012f,jade);
  s.hall(0,0,w*.34f,d*.44f,.50f,.68f,.97f,w*.07f,.02f,wall,0xa84a34,jade,5);
  for(float u:{-1.f,1.f})s.hall(u*w*.74f,0,w*.13f,d*.34f,.48f,.60f,.80f,w*.05f,.02f,wall,0xa84a34,jade,3);
  s.block(0,d*.82f,w*.14f,d*.16f,w*.14f,d*.02f,s.low,.16f,0xbfb294,39);return;}
 if(s.hw>s.hd*1.18f){ // Taipei Main Station: a brown block under one huge hipped roof.
  constexpr uint32_t brown=0xa8705a;s.block(0,0,w*.96f,d*.94f,w*.96f,d*.94f,s.low,.60f,brown,39);s.panes(0,0,w*.96f,d*.94f,11,7,.04f,.22f,.34f,Dark);
  for(float t:{.28f,.38f,.48f})s.panes(0,0,w*.96f,d*.94f,15,10,t,t+.055f,.36f,0x3f4a52);s.panes(0,0,w*.96f,d*.94f,1,1,.235f,.25f,.95f,Warm,3);
  s.hip(0,0,w,d,w*.42f,d*.34f,.60f,.86f,.01f,0xa85a3c);s.block(0,0,w*.36f,d*.28f,w*.36f,d*.28f,.86f,.90f,0x7aa0b0,39);s.hip(0,0,w*.40f,d*.32f,w*.20f,0,.90f,1,0,0xa85a3c);return;}
 const bool sun=s.hh<36; // Sun Yat-sen's hall: its yellow roof is swept up over the door like a coat.
 constexpr uint32_t yellow=0xe0a02e;const uint32_t post=sun?0xb9b4a8:0xb23a28,wall=sun?0xcfc9ba:White;
 s.steps(w,d,3,.13f,0xd2cdc2);s.block(0,0,w*.74f,d*.72f,w*.74f,d*.72f,.13f,sun?.52f:.58f,wall,39);s.panes(0,0,w*.74f,d*.72f,7,7,.17f,sun?.44f:.50f,.30f,0x3a4048);
 s.columns(0,0,w*.84f,d*.82f,sun?9:8,sun?9:7,.13f,sun?.54f:.60f,w*.022f,post);s.panes(0,0,w*.745f,d*.725f,1,1,.455f,.475f,.95f,Warm,3);
 if(sun){s.hip(0,0,w*.95f,d*.95f,w*.52f,d*.50f,.54f,.80f,.05f,yellow);s.hip(0,0,w*.56f,d*.54f,w*.36f,0,.78f,.98f,.02f,yellow);
  s.face(s.put(-w*.20f,d*.97f,.55f),s.put(w*.20f,d*.97f,.55f),s.put(w*.30f,d*.99f,.70f),s.put(-w*.30f,d*.99f,.70f),yellow,39);s.face(s.put(-w*.30f,d*.99f,.70f),s.put(w*.30f,d*.99f,.70f),s.put(w*.34f,d*.62f,.72f),s.put(-w*.34f,d*.62f,.72f),yellow,39);}
 else{s.hip(0,0,w*.97f,d*.97f,w*.66f,d*.62f,.60f,.69f,.025f,yellow);s.block(0,0,w*.64f,d*.60f,w*.64f,d*.60f,.68f,.735f,post,39);s.irimoya(0,0,w*.84f,d*.82f,.735f,.985f,.025f,yellow,0xb23a28);}
}
inline void grandHotel(Cut& s){
 const float w=s.w,d=s.d;constexpr uint32_t red=0xb8392a,roof=0xd8952c,cream=0xe3cfa8;
 s.block(0,0,w,d,w,d,s.low,.08f,0xc4b8a0,39);s.panes(0,0,w,d,11,5,.015f,.06f,.36f,Dark);s.block(0,0,w*.82f,d*.72f,w*.82f,d*.72f,.08f,.70f,cream,39);
 const int n=s.far_()?5:10;for(int i=0;i<n;i++){const float t=.10f+.59f*i/n;s.panes(0,0,w*.82f,d*.72f,13,5,t,t+.35f/n,.42f,i%3==1?0xffc878:0x6b3a2c,i%3==1?3:0);if(!s.far_())s.block(0,0,w*.88f,d*.84f,w*.88f,d*.84f,t+.46f/n,t+.53f/n,red,39);}
 s.columns(0,0,w*.88f,d*.84f,12,5,.08f,.72f,w*.013f,red);
 s.hip(0,0,w*.97f,d*1.02f,w*.80f,d*.66f,.70f,.765f,.02f,roof);s.block(0,0,w*.76f,d*.62f,w*.76f,d*.62f,.76f,.805f,red,39);s.irimoya(0,0,w*.90f,d*.88f,.805f,.985f,.025f,roof,red);
 s.hall(0,d*.90f,w*.24f,d*.10f,.0f,.12f,.20f,w*.05f,.012f,red,red,roof,3);
}
inline void brickHall(Cut& s){
 const float w=s.w,d=s.d,r=s.hh/s.hw;constexpr uint32_t brick=0xa9503a,band=0xe2ddd2,slate=0x54606a;
 if(r>1.6f){ // The Hayashi department store: five floors, a corner cut off, a shrine on the roof.
  s.block(0,0,w*.97f,d*.97f,w*.97f,d*.97f,s.low,.86f,0xb59a78,39);for(int i=0;i<5;i++)s.panes(0,0,w*.97f,d*.97f,5,5,.05f+.16f*i,.15f+.16f*i,.34f,i?0x3c4a52:0xffc878,i?0:3);
  s.block(0,0,w,d,w,d,.84f,.88f,0xc9b394,39);s.block(w*.3f,-d*.3f,w*.3f,d*.3f,w*.3f,d*.3f,.88f,1,0xb59a78,39);return;}
 const bool tower=s.hh>19.5f||(s.hh>13.5f&&s.hd>s.hw*1.5f),high=r>.84f&&s.hw>50,small=!tower&&s.hw>s.hd*3.5f;
 const float body=small?.66f:high?.34f:tower?.50f:.66f,roof=body+(small?.30f:high?.10f:tower?.17f:.30f);const int n=std::clamp(int(s.hw/3),3,17),k=std::clamp(int(s.hd/3),2,11);
 if(small){ // Warehouses of brick: a long gabled roof, iron doors.
  s.block(0,0,w,d,w,d,s.low,body,brick,39);for(int i=0;i<3;i++)s.panes(0,0,w,d,n,3,.05f+.21f*i,.17f+.21f*i,.34f,i?0x3a4248:0x3f5a50);s.panes(0,0,w,d,1,1,.215f,.235f,1,band);
  s.gable(0,0,w*1.01f,d*1.08f,body,.98f,slate,brick);for(int i=-1;i<2;i++)s.block(i*w*.55f,d*.45f,w*.025f,w*.025f,w*.025f,w*.025f,.7f,1,brick,39);return;}
 s.block(0,0,w*.98f,d*.96f,w*.98f,d*.96f,s.low,body,brick,39);const int f=high?3:2;
 for(int i=0;i<f;i++){const float a=body*(i+.18f)/f,b=body*(i+.80f)/f;s.panes(0,0,w*.98f,d*.96f,n,k,a,b,.30f,0x39424a);if(!s.far_())s.panes(0,0,w*.98f,d*.96f,1,1,b+.008f,b+.024f,1,band);}
 s.block(0,0,w,d,w,d,body-.02f,body,band,39);s.hip(0,0,w,d*.98f,w*.80f,d*.30f,body,roof,0,slate);
 for(float u:{-1.f,1.f}){s.block(u*w*.88f,0,w*.11f,d*1.0f,w*.11f,d*1.0f,s.low,body*1.06f,brick,39);s.panes(u*w*.88f,0,w*.11f,d,1,0,body*.12f,body*.9f,.34f,0x39424a);s.hip(u*w*.88f,0,w*.12f,d*1.02f,w*.02f,d*.72f,body*1.06f,roof*1.08f,0,slate);}
 s.block(0,d*.95f,w*.16f,d*.06f,w*.16f,d*.06f,s.low,body*1.05f,band,39);s.arch(0,d*1.01f,w*.07f,0,body*.45f,.15f,Dark);
 if(!tower)return;
 const float a=high?w*.085f:std::min(w*.15f,d*.5f),v=high?d*.72f:d*.25f,g=std::min(a*.66f/s.H,.055f);
 if(r>1.0f&&r<1.15f){ // Sapporo's old red office: an eight-sided dome.
  s.pillar(0,v,8,a*1.5f,a*1.5f,body,.72f,brick);s.pillar(0,v,8,a*1.6f,a*1.6f,.72f,.75f,band);s.dome(0,v,8,a*1.5f,.75f,s.H*.17f,0x5d7f74);s.pillar(0,v,8,a*.3f,a*.2f,.90f,1,band);return;}
 const float top=high?.93f:.84f;s.block(0,v,a,a,a*.96f,a*.96f,s.low,top,brick,39);for(int i=0;i<(high?5:2);i++){const float t=body+(top-body)*(i+.15f)/(high?5:2);s.panes(0,v,a,a,2,2,t,t+(top-body)*.11f*(high?1:3),.28f,0x39424a);s.block(0,v,a*1.05f,a*1.05f,a*1.05f,a*1.05f,t-.02f,t-.008f,band,39);}
 s.block(0,v,a*1.12f,a*1.12f,a*1.12f,a*1.12f,top,top+.02f,band,39);
 if(high){s.block(0,v,a*.8f,a*.8f,a*.8f,a*.8f,top+.02f,.965f,brick,39);s.hip(0,v,a*.95f,a*.95f,a*.1f,a*.1f,.965f,1,0,slate);}
 else{Sculptor q=s.beside(0,v);for(int i=0;i<4;i++){Sculptor c=s.beside(0,v,i*1.5707963f);c.face(c.put(-g*s.H*.5f,a*1.02f,top-g*1.25f),c.put(g*s.H*.5f,a*1.02f,top-g*1.25f),c.put(g*s.H*.5f,a*1.02f,top-g*.25f),c.put(-g*s.H*.5f,a*1.02f,top-g*.25f),0xfff2d0,3);}q.eave(4,a*1.15f,a*.05f,top+.02f,1,0,slate);}
}
// Storeys from how slender it is. Red for the town temples, bare wood for the old ones.
inline void pagoda(Cut& s,bool wood){
 const float r=s.hh/s.hw;const int n=r<4.3f||r>8.6f?5:r<6?9:3;const float w=s.w;const bool tall9=n==9;
 const uint32_t wall=wood?0x7c6048:tall9?0xa67a5a:0xb8402c,roof=wood?0x5a5650:tall9?0x44484c:0x565a5e,plaster=wood?0xd8cfba:0xe6ddcc;
 s.walls(4,w*.80f,w*.76f,s.low,.035f,Stone);s.top(4,w*.76f,.035f,0x98938a);
 const float spire=n==9?.14f:.21f,all=1-spire-.035f;float t=.035f;
 for(int i=0;i<n;i++){const float k=1-(n==9?.055f:.085f)*i,a=w*.54f*k,e=w*.98f*k,h=all/n;
  s.walls(4,a,a,t,t+h*.56f,i&1?plaster:wall);if(!s.far_()){s.columns(0,0,a*1.02f,a*1.02f,4,4,t,t+h*.56f,w*.018f,wall);s.panes(0,0,a,a,3,3,t+h*.08f,t+h*.42f,.22f,i&1?wall:Dark);s.walls(4,a*1.16f,a*1.16f,t,t+h*.10f,wall);}
  s.walls(4,a*1.02f,a*1.02f,t+h*.47f,t+h*.53f,Warm,3);s.eave(4,e,i+1<n?a*.98f:a*.10f,t+h*.56f,t+h*(i+1<n?1.02f:1.35f),.006f+w*.02f/s.H,roof);t+=h;}
 s.rod(s.at(0,0,t),s.at(0,0,1),w*.018f,0x8f7a4a,39);const int rings=s.far_()?2:7;for(int i=0;i<rings;i++){const float q=t+.05f+(.95f-t-.05f)*i/rings;s.drum(6,w*.065f*(1-.05f*i),w*.065f*(1-.05f*i),q,q+.008f,0x9a8450,39);}
}
inline void keep(Cut& s,bool black){
 const float w=s.w,d=s.d;const uint32_t wall=black?0x2c2b2c:0xeeebe3,roof=black?0x4c5054:0x6c757c,trim=0xece8de;const float r=s.hh/s.hw;const int n=s.hh<15.5f?3:r>2.9f||s.hh>28?5:4;
 const float foot=s.hh<15?.16f:.22f;s.block(0,0,w,d,w*.84f,d*.84f,s.low,foot,0x8f8a80,39,0x807b72);
 float t=foot;const float all=.97f-foot,h=all/(n+.45f);
 for(int i=0;i<n;i++){const bool last=i+1==n;const float k=.80f-.44f*i/(n-1),kn=last?0:.80f-.44f*(i+1)/(n-1),a=w*k,b=d*k,over=std::min(w,d)*.13f,e=t+h*.60f;
  s.block(0,0,a,b,a,b,t,e,wall,39);if(black)s.panes(0,0,a,b,1,1,t+h*.40f,t+h*.58f,1,trim,39);
  s.panes(0,0,a,b,std::max(2,6-i),std::max(2,5-i),t+h*.16f,t+h*(last?.42f:.36f),last?.40f:.22f,black?0xcfc8b8:0x3a3c40);if(last)s.panes(0,0,a,b,1,1,t+h*.06f,t+h*.11f,1,0x8a6a40,39);
  if(!last){s.hip(0,0,a+over,b+over,w*kn,d*kn,e,t+h*1.03f,.008f,roof);
   if(i%2==0||s.hh>40)for(int j=0;j<4;j++){Sculptor q=s.beside(0,0,1.5707963f*j);const float f=(j&1?a:b)+over*.92f,g=(j&1?b:a)*(i?.32f:.42f),in=(j&1?w:d)*kn*.95f,y=e+h*.06f,y1=y+std::min(h*.92f,g*.72f/s.H);
    const P3 L=q.put(-g,f,y),R=q.put(g,f,y),T=q.put(0,f,y1),B=q.put(0,in,y1);s.p.tri(L,R,T,shade(black?trim:wall,s.tone),39,std::sin(q.turn),0,std::cos(q.turn));q.face(R,q.put(g,in,y),B,T,roof,39);q.face(q.put(-g,in,y),L,T,B,roof,39);}
  }else{s.irimoya(0,0,a+over*1.05f,b+over*1.05f,e,t+h*1.45f,.010f,roof,black?trim:wall);for(float u:{-1.f,1.f})s.rod(s.put(u*a*.72f,0,t+h*1.42f),s.put(u*a*.80f,0,1),w*.022f,Gold,39);}
  t+=h;}
 // A smaller tower at its shoulder, as most of them have.
 if(s.hh>26){const float a=w*.20f,b=d*.24f;s.block(w*.76f,d*.66f,a*1.1f,b*1.1f,a,b,s.low,foot*1.05f,0x8f8a80,39);s.hall(w*.76f,d*.66f,a*.86f,b*.86f,foot*1.05f,foot+.14f,foot+.26f,a*.18f,.006f,wall,wall,roof,2);}
}
inline void torii(Cut& s,bool red){
 const float w=s.w,d=s.d;
 if(!red&&s.hd>s.hw*.3f){ // The drum gate of Kanazawa station: two twisted pillars under a wooden net.
  constexpr uint32_t wood=0xa8683a;for(float u:{-1.f,1.f}){const int n=s.far_()?4:10;for(int i=0;i<n;i++)for(float q:{2.2f,-2.2f}){const float a=6.2831853f*i/n,r=d*.42f;Sculptor c=s.beside(u*w*.66f,0);const P3 lo=c.at(r,a,0),mid=c.at(r*.72f,a+q*.5f,.38f),hi=c.at(r,a+q,.74f);s.rod(lo,mid,w*.016f,wood,39);s.rod(mid,hi,w*.016f,wood,39);}s.pillar(u*w*.66f,0,8,d*.45f,d*.45f,s.low,.03f,Stone);}
  const int n=s.far_()?4:10;for(int i=0;i<n;i++){const float a=2.f*i/n-1,b=2.f*(i+1)/n-1;auto y=[](float q){return .80f+.13f*std::abs(q)*std::abs(q);};s.face(s.put(a*w,d*.9f,y(a)),s.put(b*w,d*.9f,y(b)),s.put(b*w,-d*.9f,y(b)+.02f),s.put(a*w,-d*.9f,y(a)+.02f),0xb8824e,39);
   s.face(s.put(a*w,-d*.9f,y(a)-.05f),s.put(b*w,-d*.9f,y(b)-.05f),s.put(b*w,d*.9f,y(b)-.07f),s.put(a*w,d*.9f,y(a)-.07f),0x7c5230);for(float v:{1.f,-1.f})s.rod(s.put(a*w,v*d*.9f,y(a)-.03f),s.put(b*w,v*d*.9f,y(b)-.03f),w*.022f,wood,39);}
  return;}
 const uint32_t c=red?0xd8452c:s.hh>20?0x5a5450:0x86694c,cap=red?0x2f3236:shade(c,.85f);const float r=std::max(.35f,w*(s.hh>20?.075f:.065f)),a=w*.66f;const bool legs=red&&s.hd>s.hw*.3f;
 for(float u:{-1.f,1.f}){s.rod(s.put(u*a*1.06f,0,s.low),s.put(u*a*.94f,0,.88f),r,c,39);s.pillar(u*a*1.055f,0,8,r*1.5f,r*1.4f,s.low,.05f,red?0x3a3c40:Stone);
  if(legs)for(float v:{-1.f,1.f}){s.rod(s.put(u*a*1.05f,v*d*.82f,s.low),s.put(u*a*1.03f,v*d*.76f,.50f),r*.62f,c,39);for(float t:{.18f,.40f})s.rod(s.put(u*a*1.04f,0,t),s.put(u*a*1.04f,v*d*.84f,t),r*.34f,c,39);s.block(u*a*1.03f,v*d*.76f,r*1.3f,r*1.3f,r*.2f,r*.2f,.50f,.55f,cap,39);}}
 const float b=std::min(d,r*1.35f);s.block(0,0,a*1.22f,b*.55f,a*1.22f,b*.55f,.66f,.73f,c,39);s.block(0,0,r*.8f,b*.5f,r*.8f,b*.5f,.73f,.88f,c,39);
 const int n=s.far_()?4:10;for(int i=0;i<n;i++){const float q=2.f*i/n-1,q1=2.f*(i+1)/n-1,lift=red||s.hh>28?.045f:0.f;auto y=[&](float e){return .87f+lift*e*e;};
  auto bar=[&](float lo,float hi,float half,uint32_t rgb){s.face(s.put(q*w,half,y(q)+lo),s.put(q1*w,half,y(q1)+lo),s.put(q1*w,half,y(q1)+hi),s.put(q*w,half,y(q)+hi),rgb,39);s.face(s.put(q1*w,-half,y(q1)+lo),s.put(q*w,-half,y(q)+lo),s.put(q*w,-half,y(q)+hi),s.put(q1*w,-half,y(q1)+hi),rgb,39);
   s.face(s.put(q*w,half,y(q)+hi),s.put(q1*w,half,y(q1)+hi),s.put(q1*w,-half,y(q1)+hi),s.put(q*w,-half,y(q)+hi),rgb,39);s.face(s.put(q*w,-half,y(q)+lo),s.put(q1*w,-half,y(q1)+lo),s.put(q1*w,half,y(q1)+lo),s.put(q*w,half,y(q)+lo),shade(rgb,.6f));};
  bar(0,.055f,b*.80f,c);bar(.055f,.085f,b,cap);}
 for(float u:{-1.f,1.f})s.face(s.put(u*w,u*b,.915f),s.put(u*w,-u*b,.915f),s.put(u*w,-u*b,1),s.put(u*w,u*b,1),c,39);
}
inline void gate(Cut& s){
 const float w=s.w,d=s.d;
 if(s.hh>s.hw*2){ // Independence Gate: one arch in a block of granite.
  constexpr uint32_t granite=0xb9b2a6;s.block(0,0,w,d,w*.94f,d*.92f,s.low,.88f,granite,39);s.block(0,0,w*.99f,d,w*.99f,d,.88f,.92f,shade(granite,1.1f),39);s.block(0,0,w*.90f,d*.88f,w*.88f,d*.86f,.92f,1,granite,39);s.arch(0,0,w*.36f,0,.66f,d*1.005f,0x2c2c2e);if(!s.far_())for(float t:{.70f,.78f})s.block(0,0,w*.97f,d*.97f,w*.97f,d*.97f,t,t+.012f,shade(granite,.9f),39);return;}
 constexpr uint32_t green=0x3f7462,red=0x8f3a2c,roof=0x4f555a;const float b=.40f;
 s.block(0,0,w,d,w*.96f,d*.94f,s.low,b,0xa8a092,39,0x9a9488);if(!s.far_())for(float t:{.10f,.20f,.30f})s.block(0,0,w*(1.004f-.04f*t/b),d*(1.004f-.06f*t/b),w*(1.003f-.04f*t/b),d*(1.003f-.06f*t/b),t,t+.006f,0x7f786c);
 s.arch(0,0,std::min(w*.16f,s.H*.13f),0,.28f,d*1.006f,0x1e1e20);s.block(0,0,w*.97f,d*.96f,w*.97f,d*.96f,b,b+.045f,0xb4ad9f,39);
 const bool two=s.hh>13.5f;auto floor_=[&](float a,float c,float t0,float t1,float t2,float over){s.block(0,0,a,c,a,c,t0,t1,red,39);s.panes(0,0,a,c,5,2,t0+(t1-t0)*.1f,t0+(t1-t0)*.66f,.34f,Dark);s.panes(0,0,a,c,1,1,t0+(t1-t0)*.72f,t1,1,green,39);s.panes(0,0,a*1.003f,c*1.003f,1,1,t0+(t1-t0)*.84f,t0+(t1-t0)*.90f,1,Warm,3);s.columns(0,0,a*1.04f,c*1.06f,6,3,t0,t1,w*.014f,0xa8452f);(void)t2;(void)over;};
 const float o=std::min(w,d)*.24f;
 if(two){floor_(w*.72f,d*.58f,b,.58f,0,0);s.hip(0,0,w*.72f+o,d*.58f+o,w*.66f,d*.50f,.58f,.685f,.022f,roof);floor_(w*.66f,d*.50f,.68f,.76f,0,0);s.irimoya(0,0,w*.66f+o,d*.50f+o,.76f,1-.01f,.024f,roof,green);}
 else{floor_(w*.72f,d*.58f,b,.66f,0,0);s.irimoya(0,0,w*.72f+o,d*.58f+o,.66f,.99f,.03f,0x9a4a34,red);}
}
inline void koreanHall(Cut& s){
 const float w=s.w,d=s.d;const bool blue=s.hw>25&&s.hw<40,great=s.hw>=40,two=s.hh>18&&!blue&&!great;const uint32_t roof=blue?0x3f7fa8:0x50565b,wall=blue||great?0xddd6c6:0x93402f;
 const float t0=two?.17f:.12f;
 for(int i=0;i<2;i++){const float k=1-.09f*i;s.block(0,0,w*k,d*k,w*k,d*k,i?t0*.5f:s.low,t0*(i+1)*.5f,0xc2bbac,39,0xaaa496);if(!s.far_())s.columns(0,0,w*k*.985f,d*k*.985f,11,8,t0*(i+1)*.5f,t0*(i+1)*.5f+.035f,w*.008f,0xd2ccbf);}
 s.block(0,d*.97f,w*.12f,d*.08f,w*.12f,d*.01f,s.low,t0,0xb5ae9f,39);
 auto hall=[&](float a,float b,float t,float e,float over){s.block(0,0,a,b,a,b,t,e,wall,39);s.panes(0,0,a,b,5,4,t+(e-t)*.08f,t+(e-t)*.62f,.40f,blue||great?0x4a5560:0x2f5a4c);s.panes(0,0,a,b,1,1,t+(e-t)*.72f,e,1,great?wall:0x3a7a68,39);s.panes(0,0,a*1.003f,b*1.003f,1,1,t+(e-t)*.66f,t+(e-t)*.71f,1,Warm,3);s.columns(0,0,a+over*.35f,b+over*.35f,6,5,t,e+.01f,w*.016f,blue||great?0xe3ddd0:0xa8452f);};
 const float o=std::min(w,d)*.17f;
 if(two){hall(w*.66f,d*.62f,t0,.45f,o);s.hip(0,0,w*.66f+o,d*.62f+o,w*.52f,d*.46f,.45f,.585f,.025f,roof);hall(w*.52f,d*.46f,.58f,.68f,0);s.irimoya(0,0,w*.52f+o,d*.46f+o,.68f,.985f,.028f,roof,0x3a7a68);}
 else{hall(w*.74f,d*.68f,t0,.50f,o);s.irimoya(0,0,w*.74f+o*1.1f,d*.68f+o*1.1f,.50f,.98f,.035f,roof,wall);
  if(blue)for(float u:{-1.f,1.f}){s.block(u*w*.84f,-d*.1f,w*.13f,d*.42f,w*.13f,d*.42f,s.low,.34f,wall,39);s.irimoya(u*w*.84f,-d*.1f,w*.155f,d*.50f,.34f,.62f,.02f,roof,wall);}}
}
inline void woodHall(Cut& s,bool red){
 const float w=s.w,d=s.d,r=s.hh/s.hw;const uint32_t post=red?0xc8402a:0x6a5038,wall=red?0xece6d8:0x8f7a60,roof=red?0x4f7d68:0x5b5e60;
 if(red&&s.hw<7.5f&&s.hd<s.hw*.62f&&s.hh<12.5f){ // The Thunder Gate with its lantern.
  constexpr uint32_t tile=0x62666a;for(float u:{-1.f,1.f}){s.block(u*w*.58f,0,w*.24f,d*.62f,w*.24f,d*.62f,s.low,.56f,0x8f3024,39);s.panes(u*w*.58f,0,w*.24f,d*.62f,1,1,.10f,.46f,.34f,0x2f5a48);for(float q:{-1.f,1.f})for(float v:{-1.f,1.f})s.rod(s.put(u*w*.58f+q*w*.24f,v*d*.64f,s.low),s.put(u*w*.58f+q*w*.24f,v*d*.64f,.60f),w*.035f,0xd83c28,39);}
  s.block(0,0,w*.84f,d*.66f,w*.84f,d*.66f,.54f,.64f,0xd83c28,39);s.irimoya(0,0,w*1.02f,d*1.02f,.64f,.99f,.03f,tile,0xd83c28);
  for(int i=0;i<3;i++){constexpr float q[4][2]={{.60f,.18f},{1,.24f},{1,.45f},{.60f,.51f}};s.pillar(0,0,10,w*.19f*q[i][0],w*.19f*q[i+1][0],q[i][1],q[i+1][1],i==1?0xe03420:0x2a2422);}s.rod(s.put(0,0,.5f),s.put(0,0,.56f),w*.02f,Dark);return;}
 if(!red&&s.hw>s.hd*3){ // The Phoenix Hall: a middle with wings that end in little towers.
  constexpr uint32_t tile=0x5c6166,c=0xa84a34;s.steps(w,d,1,.08f,Stone);s.hall(0,0,w*.24f,d*.70f,.08f,.40f,.55f,w*.05f,.02f,0xe2d8c4,c,tile,3);s.hall(0,0,w*.19f,d*.56f,.50f,.62f,.95f,w*.06f,.03f,0xe2d8c4,c,tile,3);
  for(float u:{-1.f,1.f}){s.block(u*w*.58f,0,w*.34f,d*.22f,w*.34f,d*.22f,.34f,.46f,0xe2d8c4,39);s.columns(u*w*.58f,0,w*.34f,d*.22f,7,0,.08f,.46f,w*.008f,c);s.irimoya(u*w*.58f,0,w*.36f,d*.34f,.46f,.62f,.015f,tile,c);s.block(u*w*.88f,0,w*.06f,d*.26f,w*.06f,d*.26f,.58f,.68f,0xe2d8c4,39);s.hip(u*w*.88f,0,w*.11f,d*.42f,w*.01f,d*.01f,.68f,.86f,.02f,tile);}
  for(float u:{-.5f,.5f})s.rod(s.put(u*w*.2f,0,.94f),s.put(u*w*.2f,0,1),w*.01f,Gold,39);return;}
 const int bays=std::clamp(int(s.hw*.55f),3,11);s.steps(w,d,2,.07f,0xa8a296);const float o=std::min(w,d)*.18f;
 if(r>1.15f){ // Two storeys, or a great hall with a second eave: Todaiji, the temple gates.
  const float a=w*.80f,b=d*.78f;s.hall(0,0,a-o*.2f,b-o*.2f,.07f,.34f,.50f,o,.014f,wall,post,roof,bays);
  s.block(0,0,a*.88f,b*.86f,a*.88f,b*.86f,.42f,.60f,red?wall:0xd9d0bc,39);s.panes(0,0,a*.88f,b*.86f,bays,4,.49f,.58f,.20f,post);s.irimoya(0,0,a*.88f+o,b*.86f+o,.60f,.975f,.018f,roof,red?wall:0xd9d0bc);
  for(float u:{-1.f,1.f})s.rod(s.put(u*a*.60f,0,.97f),s.put(u*a*.64f,0,1),w*.018f,s.hh>40?Gold:0x50545a,39);return;}
 const float e=s.hh>20?.38f:.42f;s.hall(0,0,w*.82f-o*.1f,d*.80f-o*.1f,.07f,e,.97f,o,.016f,wall,post,roof,bays);
 if(s.hw<24){s.hip(0,d*.80f,w*.30f,d*.20f,w*.24f,d*.02f,e-.06f,e+.14f,.02f,roof);for(float u:{-1.f,1.f})s.rod(s.put(u*w*.25f,d*.93f,0),s.put(u*w*.25f,d*.93f,e-.05f),w*.018f,post,39);} // The porch.
 if(s.hw<7)for(float u:{-1.f,1.f})for(float v:{-1.f,1.f})s.rod(s.put(u*w*.52f,v*d*.10f,.93f),s.put(u*w*.60f,-v*d*.12f,1),w*.012f,0x8a7a58,39); // Crossed finials of a shrine.
}
inline void goldPavilion(Cut& s){
 const float w=s.w,d=s.d;constexpr uint32_t gold=0xf0b838,bark=0x6e5a48;s.steps(w*.98f,d*.98f,1,.05f,0x8f8a80);
 s.block(0,0,w*.68f,d*.68f,w*.68f,d*.68f,.05f,.26f,0xe6dfd0,39);s.panes(0,0,w*.68f,d*.68f,5,4,.07f,.22f,.38f,0x5a4634);s.columns(0,0,w*.80f,d*.80f,5,5,.05f,.30f,w*.022f,0x6a4f38);
 s.block(0,0,w*.88f,d*.88f,w*.88f,d*.88f,.285f,.30f,gold,39);s.block(0,0,w*.66f,d*.66f,w*.66f,d*.66f,.30f,.49f,gold,39);s.panes(0,0,w*.66f,d*.66f,4,4,.33f,.45f,.36f,0xa8741c);s.columns(0,0,w*.84f,d*.84f,9,9,.30f,.345f,w*.008f,gold);s.columns(0,0,w*.80f,d*.80f,5,5,.30f,.50f,w*.018f,gold);
 s.hip(0,0,w,d,w*.50f,d*.50f,.50f,.63f,.02f,bark);s.block(0,0,w*.46f,d*.46f,w*.46f,d*.46f,.62f,.77f,gold,39);s.panes(0,0,w*.46f,d*.46f,3,3,.65f,.74f,.30f,0x8a5c18);s.columns(0,0,w*.54f,d*.54f,7,7,.62f,.655f,w*.007f,gold);
 s.hip(0,0,w*.70f,d*.70f,w*.03f,d*.03f,.77f,.93f,.02f,bark);s.rod(s.at(0,0,.92f),s.at(0,0,1),w*.018f,Gold,39);s.egg(0,0,s.H*.965f,w*.025f,w*.05f,w*.03f,Gold,6);
}
inline void domeHall(Cut& s){
 const float w=s.w,d=s.d,r=s.hh/s.hw;const int n=s.far_()?14:28;
 if(r>1.5f){ // Nagoya's science museum: a great ball held between two blocks.
  for(float u:{-1.f,1.f}){s.block(u*w*.80f,0,w*.20f,d*.80f,w*.20f,d*.80f,s.low,u<0?.90f:.98f,0x9fb4bf,35);s.block(u*w*.80f,0,w*.202f,d*.81f,w*.202f,d*.81f,u<0?.88f:.96f,u<0?.90f:.98f,White,39);}
  s.block(0,0,w*.60f,d*.55f,w*.60f,d*.55f,s.low,.22f,0xb9bfc2,39);s.ball(s.far_()?10:20,std::min({w*.72f,d*.95f,s.H*.36f}),.60f,0xd5dadd);return;}
 if(r<.3f){ // Kanazawa's round glass museum.
  s.oval(n,0,0,w*.97f,d*.97f,w*.97f,d*.97f,s.low,.42f,0x86aab8);s.plate(n,0,0,w*.97f,d*.97f,.42f,0xd8dcdc);s.oval(n,0,0,w,d,w,d,.40f,.46f,White,39);
  constexpr float q[5][4]={{-.3f,.2f,.22f,1},{.25f,.35f,.18f,.8f},{.1f,-.3f,.28f,.9f},{-.45f,-.3f,.15f,.7f},{.55f,-.1f,.13f,.75f}};for(const auto& b:q)s.block(b[0]*w,b[1]*d,b[2]*w,b[2]*d*.8f,b[2]*w,b[2]*d*.8f,.42f,b[3],White,39,0xc9ccca);return;}
 const float e=.36f;constexpr uint32_t skin=0xe8eaea;s.oval(n,0,0,w*.97f,d*.97f,w*.97f,d*.97f,s.low,e*.5f,0xb9b4aa);s.oval(n,0,0,w*.94f,d*.94f,w*.94f,d*.94f,e*.5f,e*.72f,0x4e6672);s.oval(n,0,0,w*.945f,d*.945f,w*.945f,d*.945f,e*.55f,e*.62f,Warm,3);s.oval(n,0,0,w*.97f,d*.97f,w,d,e*.72f,e,0xcfd2d2);
 if(!s.far_())for(int i=0;i<n;i++){const float a=6.2831853f*i/n;s.rod(s.put(std::sin(a)*w*.98f,std::cos(a)*d*.98f,0),s.put(std::sin(a)*w*.98f,std::cos(a)*d*.98f,e),w*.010f,0xd8d6d0,39);}
 const int m=s.far_()?3:6;for(int j=0;j<m;j++){const float a=1.5707963f*j/m,b=1.5707963f*(j+1)/m;s.oval(n,0,0,w*std::cos(a),d*std::cos(a),j+1<m?w*std::cos(b):.02f,j+1<m?d*std::cos(b):.02f,e+(1-e)*std::sin(a),e+(1-e)*std::sin(b),shade(skin,(j&1?.93f:1.f)),39);}
 for(int i=0;i<(s.far_()?0:10);i++){const float a=6.2831853f*i/10;P3 was{};for(int j=0;j<=5;j++){const float b=1.5f*j/5,c=std::cos(b)*1.004f;const P3 q=s.put(std::sin(a)*w*c,std::cos(a)*d*c,e+(1-e)*std::sin(b)*1.0f);if(j)s.rod(was,q,w*.006f,0xaab2b6,39);was=q;}}
}
inline void stadium(Cut& s){
 const float w=s.w,d=s.d;const int n=s.far_()?14:32;
 s.oval(n,0,0,w*.90f,d*.90f,w*.97f,d*.97f,s.low,.62f,0xc9c6bd);
 s.plate(n,0,0,w*.50f,d*.50f,.02f,0x4f8a3c);s.oval(n,0,0,-w*.52f,d*.52f,-w*.92f,d*.92f,.03f,.64f,0x6f8a9a);s.oval(n,0,0,-w*.50f,d*.50f,-w*.56f,d*.56f,.015f,.10f,0xb4664a); // Seats, seen from within.
 s.oval(n,0,0,w*.935f,d*.935f,w*.94f,d*.94f,.30f,.36f,Warm,3);for(float t:{.16f,.46f})s.oval(n,0,0,w*(.915f+.07f*t),d*(.915f+.07f*t),w*(.92f+.07f*t),d*(.92f+.07f*t),t,t+.05f,0x58646c);
 // The roof: a ring that rises to its outer edge in waves.
 for(int i=0;i<n;i++){const float a=6.2831853f*i/n,b=6.2831853f*(i+1)/n;auto q=[&](float g,float k,float t){return s.put(std::sin(g)*w*k,std::cos(g)*d*k,t);};auto y=[&](float g){return .90f+.09f*std::cos(2*g+3.1415927f);};
  s.face(q(a,1,y(a)),q(b,1,y(b)),q(b,.60f,y(b)-.06f),q(a,.60f,y(a)-.06f),i&1?0xe4e6e4:0xd2d6d6,39);s.face(q(b,1,y(b)-.02f),q(a,1,y(a)-.02f),q(a,.60f,y(a)-.07f),q(b,.60f,y(b)-.07f),0x7d868a);
  if(!s.far_()||i%2==0)s.rod(q(a,.97f,.0f),q(a,1.0f,y(a)),w*.010f,0xe2e4e2,39);}
}
// A ring of light and spokes, round as seen; on the roof of a shopping centre if its footprint is deep.
inline void wheel(Cut& s){
 if(s.hd>10){
  constexpr float roof=.42f;s.block(0,0,s.w,s.d,s.w,s.d,s.low,roof,0xb9b4ac,39);for(int i=0;i<4;i++)s.panes(0,0,s.w,s.d,15,9,.03f+.10f*i,.075f+.10f*i,.7f,i?0x55636c:0xffdca0,i?0:3);
  P3 c=s.put(0,0,0);Sculptor up{s.p,c.x,c.z,s.y0+s.H*roof,s.H*(1-roof),s.w*.96f,s.turn,s.lod,s.tone};Cut q(up,std::min(s.d,18.f));q.hd=5;q.low=-.01f;wheel(q);return;}
 const float R=std::min(s.w*.96f,s.H*.455f),c=1-R/s.H-.01f,D=std::min(s.d*.5f,R*.12f);const int n=s.far_()?12:30;constexpr uint32_t steel=0xe8ecee;
 auto q=[&](float a,float r,float v){return s.put(std::sin(a)*r,v,c+std::cos(a)*r/s.H);};
 for(float v:{-1.f,1.f}){for(float u:{-1.f,1.f})s.rod(s.put(u*R*.42f,v*std::min(s.d*.9f,R*.3f),s.low),s.put(0,v*D*1.1f,c),R*.030f,steel,39);}
 s.block(0,0,std::min(s.w,R*.6f),std::min(s.d,R*.34f),std::min(s.w,R*.6f),std::min(s.d,R*.34f),s.low,.05f,0xb4b6b4,39);
 for(int i=0;i<n;i++){const float a=6.2831853f*i/n,b=6.2831853f*(i+1)/n;for(float v:{-1.f,1.f}){s.rod(q(a,R*.93f,v*D),q(b,R*.93f,v*D),R*.012f,steel,39);if(!s.far_()&&i%2==0)s.rod(q(0,0,v*D),q(a,R*.93f,v*D),R*.007f,0xc6ccd0,39);}
  s.rod(q(a,R*.90f,0),q(b,R*.90f,0),R*.010f,i%3==0?0xff7ab0:i%3==1?0x8fd0ff:0xffe08a,3);
  if(i%(s.far_()?1:2)==0){const P3 k=q(a,R*.965f,0);constexpr uint32_t paint[4]={0xd8503a,0x3f86c4,0xe8b83a,0x58a868};const float h=R*.034f;s.rod({k.x,k.y-h*1.1f,k.z},{k.x,k.y+h*.9f,k.z},h,paint[i/2%4],39);}}
 s.rod(q(0,0,-D*1.3f),q(0,0,D*1.3f),R*.05f,0xd0d4d8,39);
}
inline void glassTower(Cut& s){
 const float w=s.w,d=s.d,r=s.hh/std::max(s.hw,s.hd);
 if(s.hh<20){ // The Peace Museum: a long white box on pillars.
  s.columns(0,0,w*.90f,d*.70f,9,3,s.low,.42f,d*.06f,White);s.block(0,0,w*.12f,d*.5f,w*.12f,d*.5f,s.low,.42f,0x6f8894,39);s.block(0,0,w,d,w,d,.40f,1,White,39,0xb9b8b2);s.panes(0,0,w,d,24,3,.52f,.90f,.62f,0x4a5c66);s.face(s.put(-w,-d,.40f),s.put(w,-d,.40f),s.put(w,d,.40f),s.put(-w,d,.40f),0x77756f);return;}
 constexpr uint32_t glass=0x8fb0c6,fin=0xc9cdcd;const float base=.035f,top=r>7?.90f:.94f,k=r>7?.86f:.95f;
 s.block(0,0,w,d,w*.99f,d*.99f,s.low,base,0xb9b4aa,39);
 const float a0=w*.95f,b0=d*.95f,a1=a0*k,b1=b0*k;const float mid=.55f,am=a0*(k+1)*.5f,bm=b0*(k+1)*.5f;
 s.block(0,0,a0,b0,am,bm,base,mid,glass,35);s.block(0,0,am,bm,a1,b1,mid,top,glass,35);
 for(float u:{-1.f,1.f})for(float v:{-1.f,1.f}){const float f=std::min(w,d)*.085f;s.rod(s.put(u*a0,v*b0,s.low),s.put(u*am,v*bm,mid),f,fin,39);s.rod(s.put(u*am,v*bm,mid),s.put(u*a1,v*b1,top+.012f),f,fin,39);}
 for(float t:{mid,top-.004f}){const float q=t==mid?1.01f:1.02f;s.block(0,0,(t==mid?am:a1)*q,(t==mid?bm:b1)*q,(t==mid?am:a1)*q,(t==mid?bm:b1)*q,t,t+.006f,0xdff0ff,3);}
 if(r>7){s.block(0,0,a1*.80f,b1*.80f,a1*.72f,b1*.72f,top,.955f,glass,35);s.block(0,0,a1*.60f,b1*.60f,a1*.16f,b1*.16f,.955f,.985f,0xaeb8bc,39);s.rod(s.at(0,0,.98f),s.at(0,0,1),w*.03f,0xe6e3dc,39);}
 else{for(float u:{-1.f,1.f})s.block(u*a1*.52f,0,a1*.34f,b1*.82f,a1*.32f,b1*.78f,top,u<0?1.f:.975f,glass,35);}
}
inline void twinTower(Cut& s){
 const float w=s.w,d=s.d;
 if(s.hw>s.hd*3.4f){ // The television house at Odaiba: two blocks, a lattice of decks, a ball.
  constexpr uint32_t glass=0x93a9b6,frame=0xc4ccd0;s.block(0,0,w,d,w,d,s.low,.16f,0xa9b2b6,39);s.panes(0,0,w,d,16,3,.03f,.13f,.5f,0x3f4f5a);
  s.block(-w*.66f,0,w*.32f,d*.9f,w*.32f,d*.9f,.16f,.98f,glass,35);s.block(w*.80f,0,w*.19f,d*.9f,w*.19f,d*.9f,.16f,.92f,glass,35);
  for(float t:{.34f,.52f,.70f,.88f})s.block(w*.13f,0,w*.50f,d*.34f,w*.50f,d*.34f,t,t+.045f,frame,39);for(float u:{-.18f,.02f,.22f,.42f,.58f})for(float v:{-.3f,.3f})s.rod(s.put(u*w,v*d,.16f),s.put(u*w,v*d,.92f),w*.010f,frame,39);
  const P3 c=s.put(w*.20f,0,0);Sculptor b{s.p,c.x,c.z,s.y0,s.H,s.w,s.turn,s.lod,s.tone};b.ball(s.far_()?8:18,std::min(d*.95f,s.H*.16f),.72f,0xd5dbde);return;}
 constexpr uint32_t stone=0xa9b0b4,glass=0x92a6b2;const bool tall=s.hh>200;const float e=tall?.62f:.80f,g=std::min(w*.34f,d*.84f);
 s.block(0,0,w,d,w,d,s.low,.07f,0xb5b3ac,39);s.block(0,0,w*.94f,d*.90f,w*.94f,d*.90f,.07f,e,glass,35);
 for(float u:{-1.f,-.34f,.34f,1.f})for(float v:{-1.f,1.f})s.block(u*w*.92f,v*d*.90f,w*.035f,d*.05f,w*.035f,d*.05f,s.low,e,stone,39);
 for(float u:{-1.f,1.f}){const float c=u*w*.58f;
  if(tall){Sculptor q=s.beside(c,0,0);q.block(0,0,g,g,g,g,e,.80f,glass,35);Sculptor k=s.beside(c,0,.7853982f);k.block(0,0,g*.80f,g*.80f,g*.80f,g*.80f,.80f,.93f,glass,35);k.block(0,0,g*.84f,g*.84f,g*.84f,g*.84f,.925f,.935f,0xdff0ff,3);q.block(0,0,g*.5f,g*.5f,g*.5f,g*.5f,.93f,.965f,stone,39);q.drum(8,g*.34f,g*.34f,.965f,.985f,0xd8dcdc,39);q.rod(q.at(0,0,.96f),q.at(0,0,1),w*.012f,White,39);}
  else{s.block(c,0,w*.34f,d*.84f,w*.34f,d*.84f,e,u<0?1.f:.94f,glass,35);s.block(c,0,w*.35f,d*.86f,w*.35f,d*.86f,e-.004f,e+.006f,0xdff0ff,3);}}
 if(!tall)s.block(0,0,w*.26f,d*.40f,w*.26f,d*.40f,e+.05f,e+.10f,stone,39);
}
inline void skyway(Cut& s){ // Umeda: two towers, and a garden between their heads with a round hole.
 const bool deep=s.d>=s.w;Sculptor q=s.beside(0,0,deep?-1.5707963f:0);const float a=deep?s.d:s.w,b=deep?s.w:s.d;constexpr uint32_t glass=0x86aabf,steel=0xc6cccf;const float g=a*.30f;
 for(float u:{-1.f,1.f}){q.block(u*a*.69f,0,g,b*.90f,g,b*.90f,s.low,.86f,glass,35);for(float k:{-1.f,1.f})for(float v:{-1.f,1.f})q.block(u*a*.69f+k*g,v*b*.90f,a*.03f,b*.05f,a*.03f,b*.05f,s.low,.87f,steel,39);}
 const int n=s.far_()?12:24;const float r=std::min(a*.30f,b*.72f);
 // The deck around the hole: from a circle out to a rectangle.
 auto edge=[&](float f,float t){const float x=std::sin(f),z=std::cos(f),k=1/std::max(std::abs(x)/(a*.99f),std::abs(z)/(b*.97f));return q.put(x*k,z*k,t);};auto in=[&](float f,float t){return q.put(std::sin(f)*r,std::cos(f)*r,t);};
 for(int i=0;i<n;i++){const float f=6.2831853f*(i+.5f)/n,h=6.2831853f*(i+1.5f)/n;q.face(edge(f,.96f),edge(h,.96f),in(h,.96f),in(f,.96f),0xaeb6b8,0);q.face(edge(h,.86f),edge(f,.86f),in(f,.86f),in(h,.86f),0x6c767c,0);q.face(edge(f,.86f),edge(h,.86f),edge(h,.96f),edge(f,.96f),glass,39);q.face(in(h,.86f),in(f,.86f),in(f,.96f),in(h,.96f),steel,39);q.face(in(h,.955f),in(f,.955f),in(f,.975f),in(h,.975f),0xbfe2ff,3);}
 for(float u:{-1.f,1.f}){q.block(u*a*.69f,0,g*.8f,b*.5f,g*.8f,b*.5f,.96f,1,steel,39);q.rod(q.put(u*a*.38f,b*.3f,.50f),q.put(-u*a*.10f,b*.3f,.86f),a*.014f,steel,39);}
 q.block(0,0,a*.40f,b*.10f,a*.40f,b*.10f,.52f,.545f,steel,39);
}
inline void lighthouse(Cut& s){
 const float w=s.w,d=s.d;
 if(s.hw>s.hd*3&&s.hh>40){ // A wind turbine.
  const float R=std::min(w*.98f,s.H*.36f),c=.985f-R/s.H;s.pillar(0,0,s.far_()?6:12,R*.050f,R*.030f,s.low,c,0xf0f2f2);const float v=std::min(d*.9f,R*.08f);s.rod(s.put(0,-v,c),s.put(0,v,c),R*.045f,White,39);
  for(int i=0;i<3;i++){const float a=.5f+2.0943951f*i,x=std::sin(a),y=std::cos(a),px=y*R*.045f,py=-x*R*.045f;auto q=[&](float r,float k){return s.put(x*r+px*k,v,c+(y*r+py*k)/s.H);};auto back=[&](P3 g){const P3 a=s.put(0,0,0),b=s.put(0,-.35f,0);g.x+=b.x-a.x;g.z+=b.z-a.z;return g;};
   auto two=[&](const P3& e,const P3& f,const P3& g,const P3& h){s.face(e,f,g,h,0xf0f2f2,39);s.face(back(h),back(g),back(f),back(e),0xd8dcdc,39);};two(q(R*.02f,-.5f),q(R*.02f,.5f),q(R*.22f,1.f),q(R*.22f,-.5f));two(q(R*.22f,-.5f),q(R*.22f,1.f),q(R,.12f),q(R,-.12f));}
  return;}
 const int n=s.far_()?8:16;const float r=std::min(w*.56f,s.H*.16f);constexpr uint32_t white=0xf0efe9;
 s.block(0,-d*.46f,w*.80f,d*.50f,w*.80f,d*.50f,s.low,std::min(.22f,s.m(7)),white,39);s.pillar(0,0,n,w*.80f,w*.80f,s.low,.03f,Stone);
 s.pillar(0,0,n,r,r*.72f,.03f,.74f,white);s.pillar(0,0,n,r*1.05f,r*1.10f,.74f,.77f,white);s.pillar(0,0,n,r*.50f,r*.50f,.77f,.89f,0xffe6a8,3);if(!s.far_())for(int i=0;i<8;i++){const float a=i*.7853982f;s.rod(s.at(r*.52f,a,.77f),s.at(r*.52f,a,.89f),r*.03f,Dark);s.rod(s.at(r*1.04f,a,.77f),s.at(r*1.04f,a,.81f),r*.025f,white,39);}
 s.drum(n,r*.62f,r*.10f,.89f,.97f,0x3a4248);s.rod(s.at(0,0,.96f),s.at(0,0,1),r*.05f,0x3a4248);if(!s.far_())for(float t:{.28f,.52f})s.panes(0,0,r*.86f,r*.86f,1,0,t,t+.06f,.22f,Dark);
}
// Buddhas and other figures: heights in metres of the model, widths from the height, so that the plan's stretch does not make them fat.
inline void seated(Cut& s){
 const float h0=s.hh>60?.38f:.14f;const float B=s.H*(1-h0),r=std::min({s.w*.82f,s.d*.95f,B*.46f}),y=s.H*h0;const uint32_t c=s.hh<8?0x9a958a:s.hh<15?0x6f8f80:s.hh>60?0xb98a4a:0x6e6450,dark=shade(c,.8f);
 const int n=s.far_()?6:14;
 if(s.hh>60){s.block(0,0,s.w*.98f,s.d*.98f,s.w*.90f,s.d*.90f,s.low,.20f,0xc9b088,39);s.panes(0,0,s.w*.93f,s.d*.93f,7,7,.03f,.15f,.3f,0x5a4a38);s.block(0,0,s.w*.72f,s.d*.72f,s.w*.66f,s.d*.66f,.20f,.33f,0xc9b088,39);}
 else s.block(0,0,std::min(s.w,r*1.18f),std::min(s.d,r*1.12f),std::min(s.w,r*1.12f),std::min(s.d,r*1.06f),s.low,h0*.55f,0xa39d92,39);
 s.pillar(0,0,n,r*.92f,r*1.05f,h0*(s.hh>60?.86f:.5f),h0+.01f,dark); // The lotus.
 s.egg(0,r*.10f,y+B*.11f,r,r*.78f,B*.13f,c,n);for(float u:{-1.f,1.f})s.egg(u*r*.55f,r*.30f,y+B*.13f,r*.46f,r*.40f,B*.11f,c,n);
 s.egg(0,-r*.08f,y+B*.38f,r*.58f,r*.44f,B*.30f,c,n);s.egg(0,-r*.10f,y+B*.55f,r*.66f,r*.40f,B*.12f,c,n);
 for(float u:{-1.f,1.f}){s.egg(u*r*.66f,0,y+B*.40f,r*.18f,r*.24f,B*.20f,c,n);s.egg(u*r*.38f,r*.42f,y+B*.235f,r*.36f,r*.17f,B*.055f,c,n);s.egg(u*r*.30f,-r*.04f,y+B*.78f,r*.07f,r*.10f,B*.075f,c,6);}
 s.egg(0,-r*.06f,y+B*.66f,r*.20f,r*.20f,B*.08f,c,n);s.egg(0,0,y+B*.79f,r*.30f,r*.32f,B*.125f,c,n);s.egg(0,-r*.06f,y+B*.855f,r*.315f,r*.32f,B*.085f,dark,n);
 if(s.hh<8)s.block(0,0,r*.62f,r*.62f,r*.60f,r*.60f,.965f,1,0x8d887e,39);else s.egg(0,-r*.06f,y+B*.94f,r*.15f,r*.16f,B*.058f,dark,n);
 if(!s.far_())for(int i=0;i<3;i++){for(float u:{-1.f,1.f}){const float t=y+B*(.56f-.09f*i);s.rod({s.put(u*r*.46f,r*(.24f+.02f*i),0).x,s.y0+t+B*.05f,s.put(u*r*.46f,r*(.24f+.02f*i),0).z},{s.put(0,r*(.36f+.02f*i),0).x,s.y0+t-B*.05f,s.put(0,r*(.36f+.02f*i),0).z},r*.022f,dark,39);}}
}
inline void standing(Cut& s){
 const float w=std::min(s.w,s.d);const bool bronze=s.hh>=110,gold=s.hh>30&&s.hh<37,arm=s.hh<14,bust=!arm&&s.hh>24&&s.hh<28;const uint32_t c=bronze?0x7f9488:gold?0xe0b040:arm?0x8fb0b8:0xf0eee8,dark=shade(c,.82f);const int n=s.far_()?7:16;
 if(arm){ // The Peace Statue: seated, one hand to the sky, one stretched out.
  const float y=s.H*.30f,r=std::min(w*.6f,s.H*.16f);s.block(0,0,w*.9f,w*.9f,w*.86f,w*.86f,s.low,.30f,0xa9a59c,39);s.egg(0,r*.5f,y+r*.35f,r*1.05f,r*1.1f,r*.42f,c,n);s.egg(0,-r*.1f,y+r*1.25f,r*.70f,r*.48f,r*1.05f,c,n);s.egg(0,-r*.1f,y+r*1.95f,r*.92f,r*.42f,r*.42f,c,n);s.egg(0,0,y+r*2.85f,r*.34f,r*.38f,r*.48f,c,n);
  s.egg(0,-r*.06f,y+r*3.0f,r*.36f,r*.38f,r*.36f,dark,n);auto q=[&](float u,float v,float t){P3 k=s.put(u,v,0);k.y=s.y0+t;return k;};s.rod(q(-r*.85f,0,y+r*2.0f),q(-r*1.0f,0,s.H*.99f),r*.16f,c,39);s.rod(q(r*.8f,0,y+r*2.0f),q(r*1.9f,0,y+r*2.05f),r*.16f,c,39);s.rod(q(0,r*.9f,y+r*.3f),q(r*.2f,r*1.1f,s.H*.22f),r*.26f,c,39);return;}
 const float h0=bust?.02f:.10f,B=s.H*(1-h0),r=bust?std::min(w*.9f,B*.42f):std::min(w*.80f,B*.125f);auto Y=[&](float t){return h0+(1-h0)*t;};
 if(!bust){s.pillar(0,0,8,std::min(w*.97f,r*1.5f),std::min(w*.97f,r*1.45f),s.low,h0*.5f,Stone);s.pillar(0,0,n,r*1.0f,r*1.25f,h0*.5f,h0,dark);}
 if(bust){ // Ofuna: she is seen from the breast up.
  const float q[6][2]={{r*.92f,s.low},{r*.96f,.18f},{r*.86f,.36f},{r*.52f,.50f},{r*.26f,.56f},{r*.24f,.62f}};s.lathe(0,0,n,q,6,c);s.egg(0,r*.24f,s.H*.74f,r*.33f,r*.34f,s.H*.16f,c,n);const float veil[5][2]={{r*.62f,.44f},{r*.50f,.66f},{r*.46f,.82f},{r*.30f,.93f},{r*.05f,1}};s.lathe(0,-r*.05f,n,veil,5,dark);return;}
 const float q[9][2]={{r,Y(0)},{r*.86f,Y(.06f)},{r*.80f,Y(.30f)},{r*.88f,Y(.48f)},{r*.84f,Y(.62f)},{r*.90f,Y(.74f)},{r*.70f,Y(.80f)},{r*.30f,Y(.835f)},{r*.26f,Y(.86f)}};s.lathe(0,0,n,q,9,c);
 const float y=s.H*Y(.905f);s.egg(0,r*.05f,y,r*.34f,r*.38f,B*.055f,c,n);s.egg(0,-r*.04f,y+B*.022f,r*.37f,r*.38f,B*.050f,dark,n);s.egg(0,-r*.04f,y+B*.070f,r*.17f,r*.18f,B*.024f,dark,8);
 // Sleeves, hands, the hem of the robe.
 for(float u:{-1.f,1.f}){s.egg(u*r*.80f,r*.10f,s.H*Y(.60f),r*.24f,r*.34f,B*.17f,c,n);s.egg(u*r*.46f,r*.72f,s.H*Y(u<0?.66f:.58f),r*.34f,r*.24f,B*.030f,c,8);}
 s.egg(0,r*.94f,s.H*Y(.67f),r*.13f,r*.13f,B*.030f,dark,6);
 if(!s.far_())for(int i=0;i<5;i++){const float t=.66f-.11f*i;for(float u:{-1.f,1.f})s.rod(s.put(u*r*.52f,r*.70f,Y(t+.05f)),s.put(0,r*.90f,Y(t-.02f)),r*.03f,dark,39);}
 if(bronze){const int k=s.far_()?8:20;for(int i=0;i<k;i++){const float a=6.2831853f*i/k,b=6.2831853f*(i+1)/k;s.rod(s.put(std::sin(a)*r*.62f,-r*.42f,(y+B*.012f+std::cos(a)*r*.62f)/s.H),s.put(std::sin(b)*r*.62f,-r*.42f,(y+B*.012f+std::cos(b)*r*.62f)/s.H),r*.045f,Gold,39);}}
}
inline void church(Cut& s){
 const float w=s.w,d=s.d,r=s.hh/s.hw;const bool brick=s.hh>24.2f;const uint32_t wall=brick?0xa85a42:0xe8e4da,trim=brick?0xc9b8a4:0xc9cfd0,roof=brick?0x54606a:0x8a3f38;
 if(r>12){ // The belfry of Utrecht, in Kyushu.
  float t=s.low;constexpr float q[3][2]={{.86f,.40f},{.72f,.72f},{.46f,.90f}};for(int i=0;i<3;i++){const float a=w*q[i][0];if(i<2){s.block(0,0,a,a,a,a,t,q[i][1],0xa8795a,39);for(int k=0;k<(i?2:3);k++){const float b=std::max(0.f,t)+(q[i][1]-std::max(0.f,t))*(k+.1f)/(i?2:3);s.panes(0,0,a,a,2,2,b,b+.10f,.24f,Dark);}s.block(0,0,a*1.06f,a*1.06f,a*1.06f,a*1.06f,q[i][1]-.012f,q[i][1],0xd0c0a4,39);for(float u:{-1.f,1.f})for(float v:{-1.f,1.f})s.rod(s.put(u*a,v*a,q[i][1]),s.put(u*a,v*a,q[i][1]+.04f),w*.05f,0xd0c0a4,39);}
   else{s.pillar(0,0,8,a,a,t,q[i][1],0xd2c6ae);s.pillar(0,0,8,a*1.02f,a*1.02f,t+.05f,t+.13f,0x4a5058);}t=q[i][1];}
  s.drum(8,w*.46f,w*.06f,.90f,.975f,0x54606a);s.rod(s.at(0,0,.97f),s.at(0,0,1),w*.03f,Gold,39);return;}
 const float a=w*.86f,t=std::min(w*.34f,d*.22f),body=r>2.6f?.34f:.46f,ridge=body+(r>2.6f?.16f:.22f);const int n=std::clamp(int(s.hd/3),3,9);
 s.block(0,-d*.06f,a*.96f,d*.92f,a*.96f,d*.92f,s.low,body,wall,39);s.panes(0,-d*.06f,a*.96f,d*.92f,0,n,body*.22f,body*.84f,.30f,0x3f4a58);if(!s.far_())for(int i=0;i<=n;i++)for(float u:{-1.f,1.f})s.block(u*a,-d*.06f+d*.92f*(2.f*i/n-1)*.98f,w*.05f,w*.05f,w*.03f,w*.04f,s.low,body*.94f,trim,39);
 {Sculptor q=s.beside(0,-d*.06f,1.5707963f);q.gable(0,0,d*.93f,a*1.02f,body,ridge,roof,wall);}
 if(r>1.5f)for(float u:{-1.f,1.f}){s.block(u*a*.5f,-d*.30f,w*.48f,t*.9f,w*.48f,t*.9f,s.low,body,wall,39);} // The crossing.
 const float v=d-t*1.02f,h=.66f;s.block(0,v,t,t,t*.97f,t*.97f,s.low,h,wall,39);s.arch(0,v,t*.42f,0,body*.55f,t*1.01f,Dark);for(float q:{body*.70f,body*1.02f,h-.11f})s.panes(0,v,t,t,1,1,q,q+.085f,.34f,q>body?0x3a3f48:0xffd48a,q>body?0:3);
 s.block(0,v,t*1.08f,t*1.08f,t*1.08f,t*1.08f,h-.012f,h+.008f,trim,39);for(float u:{-1.f,1.f})for(float k:{-1.f,1.f})s.rod(s.put(u*t,v+k*t,h),s.put(u*t,v+k*t,h+.05f),t*.09f,trim,39);
 {Sculptor q=s.beside(0,v);q.drum(8,t*.96f,t*.05f,h+.005f,.95f,roof,39,.3926991f);q.rod(q.at(0,0,.94f),q.at(0,0,1),t*.05f,trim,39);q.rod(q.put(-t*.18f,0,.98f),q.put(t*.18f,0,.98f),t*.045f,trim,39);}
 if(r<2.6f&&s.hw>10)for(float u:{-1.f,1.f}){s.block(u*w*.72f,v,t*.72f,t*.72f,t*.70f,t*.70f,s.low,.52f,wall,39);s.panes(u*w*.72f,v,t*.72f,t*.72f,1,1,.30f,.42f,.34f,0x3a3f48);Sculptor q=s.beside(u*w*.72f,v);q.drum(8,t*.70f,t*.05f,.52f,.70f,roof,39,.3926991f);}
}
inline void lattice(Cut& s){ // Steel masts with a deck: silver if high (Nagoya), red and green with a clock if not (Sapporo).
 const float w=s.w,q=.7853982f,diag=1.41421f;const bool silver=s.hh>=170;const uint32_t steel=silver?0xc9d0d4:0xd0452c;const float deck=silver?.48f:.60f;
 auto r=[&](float t){return w*diag*(.90f*std::pow(std::max(0.f,1-t/.80f),1.9f)+.10f);};
 s.frame(4,s.far_()?4:9,0,.78f,w*.060f,q,r,[&](int){return steel;});
 s.deck(4,r(deck)*1.05f,r(deck)*1.55f,deck-.02f,deck+.045f,silver?0xdfe3e4:0x4f8a6c,0xffe0a0,q);if(silver)s.deck(4,r(deck)*1.0f,r(deck)*1.2f,deck+.045f,deck+.08f,0xdfe3e4,0xbfe2ff,q);
 else for(int i=0;i<4;i++){Sculptor c=s.beside(0,0,i*1.5707963f);const float a=r(deck-.07f)*.62f,o=r(deck-.07f)*.76f;c.face(c.put(-a,o,deck-.10f),c.put(a,o,deck-.10f),c.put(a,o,deck-.035f),c.put(-a,o,deck-.035f),0xffd070,3);}
 s.block(0,0,w*.40f,w*.40f,w*.40f,w*.40f,.10f,.15f,silver?0xb9c0c4:0x4f8a6c,39);s.rod(s.at(0,0,.0f),s.at(0,0,deck),w*.07f,0xa9b0b4,39);
 s.rod(s.at(0,0,.78f),s.at(0,0,1),w*.035f,silver?0xe6e8ea:0xe6e3dc,39);for(float t:{.80f,.90f})s.drum(6,w*.09f,w*.09f,t,t+.008f,0xff5a48,3);
}
inline void hourglass(Cut& s){ // Kobe: red pipes in a waist.
 const float w=s.w;const int n=s.far_()?10:20;constexpr uint32_t red=0xd83a2c;auto r=[&](float t){const float k=(t-.52f)/.52f;return w*(.40f+.44f*k*k);};
 constexpr float T=.86f,Turn=1.9f;s.pillar(0,0,12,w*.98f,w*.94f,s.low,.05f,0xd6d8d6);s.drum(10,w*.24f,w*.24f,0,T,0xb9c0c4,39);
 for(int i=0;i<n;i++)for(float k:{1.f,-1.f}){const float a=6.2831853f*i/n;P3 was=s.at(r(0),a,s.low);const int m=s.far_()?2:5;for(int j=1;j<=m;j++){const float t=T*j/m;const P3 q=s.at(r(t),a+k*Turn*j/m,t);s.rod(was,q,w*.018f,red,39);was=q;}}
 for(float t:{.20f,.36f,.52f,.68f}){s.drum(n,r(t)*1.02f,r(t)*1.02f,t,t+.008f,red,39);}
 s.deck(s.far_()?10:20,r(.84f)*.98f,r(.90f)*1.12f,.80f,.93f,0xd8dcdc,0xffe0a0);s.pillar(0,0,12,w*.42f,w*.40f,.93f,.955f,White);s.rod(s.at(0,0,.95f),s.at(0,0,1),w*.03f,White,39);
}
inline void podTower(Cut& s){
 const float w=s.w,d=s.d;const int n=s.far_()?8:20;
 if(s.hh<30){ // Anping Fort: terraces of red brick and a white lookout.
  constexpr uint32_t brick=0xa8553e;s.block(0,0,w,d,w,d,s.low,.16f,brick,39);s.block(0,0,w*.74f,d*.74f,w*.74f,d*.74f,.16f,.30f,brick,39);s.panes(0,0,w*.74f,d*.74f,4,4,.18f,.26f,.2f,Dark);s.pillar(-w*.3f,0,4,w*.30f,w*.28f,.30f,.80f,White);s.pillar(-w*.3f,0,4,w*.36f,w*.36f,.72f,.76f,White);Sculptor q=s.beside(-w*.3f,0);q.drum(4,w*.38f,w*.03f,.80f,1,0xb8402c,39);
  s.block(w*.36f,0,w*.30f,d*.44f,w*.30f,d*.44f,.30f,.48f,0xe6ddcc,39);s.hip(w*.36f,0,w*.36f,d*.52f,w*.2f,0,.48f,.60f,0,0xa85a42);return;}
 if(s.hd<s.hw*.62f){ // Kyoto Tower: a white candle on a hotel.
  s.block(0,0,w,d,w,d,s.low,.235f,0xc9c6be,39);for(int i=0;i<8;i++)s.panes(0,0,w,d,16,8,.02f+.026f*i,.035f+.026f*i,.66f,i==2?0xffd48a:0x52606a,i==2?3:0);
  const float r=d*.42f,q[7][2]={{r*1.15f,.235f},{r*.72f,.32f},{r*.56f,.45f},{r*.52f,.60f},{r*.60f,.70f},{r*.96f,.755f},{r*1.02f,.765f}};s.lathe(0,0,n,q,7,0xf2f2ee);s.pillar(0,0,n,r*1.00f,r*1.00f,.765f,.79f,0xffe6b0,3);
  const float k[6][2]={{r*1.08f,.79f},{r*1.02f,.805f},{r*.60f,.825f},{r*.40f,.84f},{r*.34f,.875f},{r*.06f,.90f}};s.lathe(0,0,n,k,6,0xd8502c);s.rod(s.at(0,0,.89f),s.at(0,0,1),r*.09f,0xd8502c,39);return;}
 const bool stone=s.hh<66,ball=s.hh>140&&s.hh<160,white=s.hh>160&&s.hh<190&&s.hw<17;const float r=std::min(w*.50f,s.H*.085f);const uint32_t c=stone?0xb9793f:0xd6d7d4;const int m=s.hh>100&&s.hh<110&&s.hw>7?5:n;
 if(white){ // A tower shaped by hand, all white swellings.
  const float q[9][2]={{w*.95f,s.low},{w*.80f,.06f},{w*.52f,.22f},{w*.44f,.36f},{w*.50f,.44f},{w*.34f,.58f},{w*.26f,.74f},{w*.14f,.88f},{w*.02f,1}};s.lathe(0,0,n,q,9,0xe2dfd4);for(int i=0;i<5;i++)for(int k=0;k<4;k++){const float a=k*1.5707963f+.5f*i,t=.12f+.14f*i,e=w*(.62f-.09f*i);Sculptor b=s.beside(std::sin(a)*e*.72f,std::cos(a)*e*.72f);b.drum(6,e*.30f,e*.10f,t,t+.10f,0xe2dfd4,39);}return;}
 s.pillar(0,0,m,w*.96f,w*.90f,s.low,.05f,0xb4b0a6);s.pillar(0,0,m,w*.70f,w*.66f,.05f,.085f,0x7f99a6);
 s.drum(m,r*1.02f,r*.60f,.08f,.80f,c,39);if(!s.far_())for(int i=0;i<(m==5?5:8);i++){const float a=6.2831853f*i/(m==5?5:8);s.rod(s.at(r*1.08f,a,.08f),s.at(r*.66f,a,.80f),r*.09f,shade(c,.9f),39);}
 const float p=std::min(w*.98f,r*(m==5?1.9f:1.75f));
 if(ball){const P3 o=s.at(0,0,0);Sculptor b{s.p,o.x,o.z,s.y0,s.H,s.w,s.turn,s.lod,s.tone};b.ball(s.far_()?8:18,std::min(p,s.H*.085f),.91f,0xa9cbd8);s.drum(n,p*.99f,p*.99f,.905f,.915f,0xdff0ff,3);s.deck(n,r*.64f,p*.86f,.78f,.84f,0xd8dcdc,0xbfe2ff);s.rod(s.at(0,0,.985f),s.at(0,0,1),r*.06f,White,39);return;}
 s.deck(m,r*.62f,p,.77f,.845f,0xdcdedb,0xbfe2ff);s.deck(m,p*.96f,p*.86f,.845f,.89f,0xdcdedb,0xffd9a0);s.drum(m,p*.70f,r*.16f,.89f,.925f,stone?0x6a5a4a:0xa9b0b4,39);s.rod(s.at(0,0,.92f),s.at(0,0,1),r*.10f,0xe6e3dc,39);
}
inline void terminus(Cut& s){ // Red brick with white bands. Long: Tokyo's with its two domes; short: one dome in the middle.
 const float w=s.w,d=s.d;constexpr uint32_t brick=0xa84e38,band=0xe6dfd2,slate=0x4c565e;const bool longer=s.hw>s.hd*5;const float e=longer?.42f:.52f,r=e+.13f;
 auto wing=[&](float u,float a,float b,float e_,int k){s.block(u,0,a,b,a,b,s.low,e_,brick,39);for(int i=0;i<3;i++){const float t=e_*(i+.20f)/3;if(!s.far_()||i==1)s.panes(u,0,a,b,k,3,t,t+e_*.20f,.36f,0x3a434a);if(!s.far_())s.panes(u,0,a,b,1,1,t+e_*.235f,t+e_*.265f,1,band);}s.panes(u,0,a*1.002f,b*1.01f,1,1,e_-.018f,e_,1,band);};
 wing(0,w*.97f,d*.80f,e,longer?34:11);s.hip(0,0,w*.98f,d*.86f,w*.95f,d*.34f,e,r,0,slate);
 if(longer){
  wing(0,w*.085f,d*.96f,e*1.12f,5);s.hip(0,0,w*.09f,d*1.0f,w*.03f,d*.3f,e*1.12f,r*1.22f,0,slate);for(float u:{-1.f,1.f}){s.pillar(u*w*.085f,d*.80f,8,w*.014f,w*.014f,s.low,e*1.3f,brick);Sculptor q=s.beside(u*w*.085f,d*.80f);q.drum(8,w*.017f,.05f,e*1.3f,e*1.55f,slate,39);}
  for(float u:{-1.f,1.f}){const float c=u*w*.62f,a=d*.92f;wing(c,a*1.15f,d*.97f,e*1.05f,7);Sculptor q=s.beside(c,0);q.walls(8,a*.86f,a*.84f,e*1.05f,.66f,brick);q.walls(8,a*.88f,a*.88f,.64f,.665f,band);q.walls(8,a*.865f,a*.86f,.54f,.60f,0x3a434a,0);
   q.dome(0,0,8,a*.90f,.665f,s.H*.24f,slate);q.drum(8,a*.20f,a*.16f,.89f,.945f,band,39);q.drum(8,a*.20f,.05f,.945f,1,slate,39);if(!s.far_())for(float x:{-1.f,1.f})for(float z:{-1.f,1.f}){s.pillar(c+x*a*1.05f,z*d*.88f,8,a*.14f,a*.14f,s.low,.58f,brick);Sculptor k=s.beside(c+x*a*1.05f,z*d*.88f);k.drum(8,a*.17f,.05f,.58f,.70f,slate,39);}}
  return;}
 wing(0,std::min(w*.34f,d*.9f),d*.98f,e*1.12f,3);const float a=std::min(w*.30f,d*.62f);s.arch(0,0,a*.62f,0,e*.80f,d*.985f,0x3c4a54);Sculptor q=s.beside(0,0);q.walls(8,a,a*.98f,e*1.1f,.70f,band);q.walls(8,a*.995f,a*.99f,.62f,.68f,0x3a434a,0);q.dome(0,0,12,a*1.06f,.70f,s.H*.20f,0x5c7a72);q.drum(8,a*.18f,a*.14f,.885f,.95f,band,39);q.drum(8,a*.2f,.05f,.95f,1,slate,39);
 for(float u:{-1.f,1.f})for(float v:{-1.f,1.f}){s.pillar(u*w*.90f,v*d*.72f,8,a*.24f,a*.24f,s.low,e*1.15f,brick);Sculptor k=s.beside(u*w*.90f,v*d*.72f);k.drum(8,a*.28f,.05f,e*1.15f,e*1.15f+.11f,0x5c7a72,39);}
}
inline void atomicDome(Cut& s){
 const float w=s.w,d=s.d;constexpr uint32_t wall=0xb3a594,iron=0x5c4a40;const float a=std::min(w,d)*.42f;const int n=s.far_()?8:16;
 auto ruin=[&](float u,float v,float x,float y,float t0,float t1){s.block(u,v,x,y,x,y,s.low,std::min(t0,t1),wall,39);s.face(s.put(u-x,v+y,std::min(t0,t1)),s.put(u+x,v+y,std::min(t0,t1)),s.put(u+x,v+y,t1),s.put(u-x,v+y,t0),wall,39);s.face(s.put(u+x,v-y,std::min(t0,t1)),s.put(u-x,v-y,std::min(t0,t1)),s.put(u-x,v-y,t0),s.put(u+x,v-y,t1),wall,39);};
 const float k=w*.035f;ruin(-w*.66f,d*.55f,w*.32f,k,.38f,.56f);ruin(w*.66f,d*.55f,w*.32f,k,.50f,.30f);ruin(-w*.66f,-d*.60f,w*.32f,k,.26f,.46f);ruin(w*.66f,-d*.60f,w*.32f,k,.44f,.22f);for(float u:{-1.f,1.f})s.block(u*w*.96f,0,k,d*.58f,k,d*.58f,s.low,.30f,wall,39);ruin(-w*.40f,0,k,d*.56f,.5f,.5f);ruin(w*.40f,0,k,d*.56f,.46f,.46f);
 for(float u:{-.82f,-.50f,.50f,.82f})for(float t:{.07f,.24f})s.face(s.put(u*w-w*.06f,d*.55f+k*1.1f,t),s.put(u*w+w*.06f,d*.55f+k*1.1f,t),s.put(u*w+w*.06f,d*.55f+k*1.1f,t+.10f),s.put(u*w-w*.06f,d*.55f+k*1.1f,t+.10f),Dark);
 s.drum(n,a,a,s.low,.66f,wall,39);s.drum(n,a*.9f,a*.9f,.60f,.66f,shade(wall,.6f));s.lid(n,a*.9f,.60f,0x6a6258);for(int i=0;i<8;i++){Sculptor q=s.beside(0,0,i*.7853982f);for(float t:{.08f,.28f,.46f})q.face(q.put(-a*.15f,a*1.01f,t),q.put(a*.15f,a*1.01f,t),q.put(a*.15f,a*1.01f,t+.13f),q.put(-a*.15f,a*1.01f,t+.13f),Dark);}
 const float e=.66f,h=.33f;const int m=s.far_()?3:6;for(int i=0;i<(s.far_()?6:12);i++){const float f=6.2831853f*i/(s.far_()?6:12);P3 was=s.at(a,f,e);for(int j=1;j<=m;j++){const float b=1.5f*j/m;const P3 q=s.at(a*std::cos(b),f,e+h*std::sin(b));s.rod(was,q,a*.022f,iron,39);was=q;}}
 for(int j=1;j<4;j++){const float b=.38f*j;const int c=s.far_()?8:16;for(int i=0;i<c;i++)s.rod(s.at(a*std::cos(b),6.2831853f*i/c,e+h*std::sin(b)),s.at(a*std::cos(b),6.2831853f*(i+1)/c,e+h*std::sin(b)),a*.018f,iron,39);}
}
inline void sun(Cut& s){
 const float w=s.w,d=s.d;
 if(s.hh<s.hw*4){ // The Luce chapel: four curved sheets like hands that meet.
  constexpr uint32_t tile=0xc98f3c;const int m=s.far_()?4:9;s.block(0,0,w*.98f,d*.98f,w*.98f,d*.98f,s.low,.025f,0xa9a59a,39);
  auto a=[](float t){return .07f+.88f*std::pow(1-t,1.7f);};
  for(int i=0;i<m;i++){const float t=.02f+.96f*i/m,t1=.02f+.96f*(i+1)/m;for(float u:{-1.f,1.f})for(float v:{-1.f,1.f}){auto q=[&](float x,float y,float z){return s.put(u*w*x,v*d*y,z);};const uint32_t c=(i&1)?tile:shade(tile,1.10f);const P3 A=q(a(t),.05f,t),B=q(a(t)*.80f,.95f-.10f*t,t),C=q(a(t1)*.80f,.95f-.10f*t1,t1),D=q(a(t1),.05f,t1);if(u*v>0)s.face(B,A,D,C,c,39);else s.face(A,B,C,D,c,39);}
   for(float v:{-1.f,1.f}){const float b=.93f-.10f*t,b1=.93f-.10f*t1;const P3 A=s.put(-v*w*a(t)*.78f,v*d*b,t),B=s.put(v*w*a(t)*.78f,v*d*b,t),C=s.put(v*w*a(t1)*.78f,v*d*b1,t1),D=s.put(-v*w*a(t1)*.78f,v*d*b1,t1);s.face(A,B,C,D,i%2?0x4a5a62:0x5f7078);}}
  s.rod(s.at(0,0,.97f),s.at(0,0,1),w*.03f,Gold,39);return;}
 // The Tower of the Sun: a white body that leans up into a point, two arms, a gold disc for its head.
 const int n=s.far_()?10:20;constexpr uint32_t white=0xf0efe9;const float R=std::min(w*.92f,s.H*.16f);
 const float q[8][2]={{R,s.low},{R*.96f,.10f},{R*.84f,.26f},{R*.66f,.44f},{R*.50f,.62f},{R*.36f,.76f},{R*.24f,.86f},{R*.16f,.90f}};s.lathe(0,0,n,q,8,white);s.lid(n,R*.16f,.90f,white);
 for(float u:{-1.f,1.f}){const P3 a=s.put(u*R*.45f,0,.50f),b=s.put(u*R*1.05f,0,.60f),c=s.put(u*std::min(w*1.05f,R*1.75f),0,.68f);s.rod(a,b,R*.20f,white,39);s.rod(b,c,R*.13f,white,39);}
 Sculptor k=s.beside(0,R*.34f);const float y=.915f,r=s.H*.075f;for(int i=0;i<n;i++){const float a=6.2831853f*i/n,b=6.2831853f*(i+1)/n;auto g=[&](float f,float v){return k.put(std::sin(f)*r,v,y+std::cos(f)*r/s.H);};k.face(k.put(0,R*.10f,y),g(b,0),g(a,0),k.put(0,R*.10f,y),Gold,39);k.face(k.put(0,-R*.10f,y),g(a,0),g(b,0),k.put(0,-R*.10f,y),shade(Gold,.8f),39);}
 // The pale disc on its breast, with red lightning on both sides.
 for(int i=0;i<12;i++){const float a=.5235988f*i,b=a+.5235988f;const float c=R*.34f,v=R*.79f;auto g=[&](float f){return s.put(std::sin(f)*c,v-R*.10f*std::cos(f),.46f+std::cos(f)*c/s.H);};s.face(s.put(0,v+R*.06f,.46f),g(b),g(a),s.put(0,v+R*.06f,.46f),0xd9d6cc,39);}
 if(!s.far_())for(float u:{-1.f,1.f}){const float v=R*.86f;s.rod(s.put(u*R*.42f,v*.86f,.36f),s.put(u*R*.30f,v*.99f,.25f),R*.05f,0xc83a2c,39);s.rod(s.put(u*R*.30f,v*.99f,.25f),s.put(u*R*.46f,v*.97f,.22f),R*.05f,0xc83a2c,39);s.rod(s.put(u*R*.46f,v*.97f,.22f),s.put(u*R*.38f,v*1.06f,.08f),R*.05f,0xc83a2c,39);}
}
inline void parliament(Cut& s){
 const float w=s.w,d=s.d;
 if(s.hw>s.hd*2.4f){ // Tokyo's Diet: two long wings, a middle that climbs in steps to a pyramid.
  constexpr uint32_t stone=0xcfc3ae;const float e=.33f;s.block(0,0,w*.97f,d*.74f,w*.97f,d*.74f,s.low,e,stone,39,0x8c8a82);for(int i=0;i<3;i++)s.panes(0,0,w*.97f,d*.74f,25,5,.03f+.10f*i,.10f+.10f*i,.40f,0x434a4e);
  for(float u:{-1.f,1.f}){s.block(u*w*.90f,0,w*.10f,d*.92f,w*.10f,d*.92f,s.low,e*1.08f,stone,39);s.panes(u*w*.90f,0,w*.10f,d*.92f,4,5,.05f,.30f,.36f,0x434a4e);s.block(u*w*.46f,0,w*.12f,d*.56f,w*.12f,d*.56f,e,e*1.28f,stone,39);}
  s.block(0,d*.1f,w*.17f,d*.88f,w*.17f,d*.88f,s.low,e*1.16f,stone,39);s.columns(0,d*.99f,w*.10f,d*.01f,6,0,0,e*.95f,w*.010f,shade(stone,1.1f));const float a=std::min(w*.13f,d*.55f);
  s.block(0,0,a,a,a*.97f,a*.97f,e*1.1f,.60f,stone,39);s.panes(0,0,a,a,5,5,e*1.25f,.57f,.40f,0x434a4e);s.block(0,0,a*.80f,a*.80f,a*.78f,a*.78f,.60f,.69f,stone,39);s.panes(0,0,a*.80f,a*.80f,5,5,.615f,.675f,.5f,0x434a4e);
  for(int i=0;i<6;i++){const float k=a*(.78f-.11f*i);s.block(0,0,k,k,k*.95f,k*.95f,.69f+.042f*i,.69f+.042f*(i+1),shade(stone,i&1?.94f:1.04f),39);}s.block(0,0,a*.16f,a*.16f,a*.13f,a*.13f,.94f,1,stone,39);return;}
 // Yeouido: eight-sided pillars all round and a blue-green dome.
 constexpr uint32_t stone=0xd6d2c6;s.steps(w,d,2,.08f,0xb9b5a9);s.block(0,0,w*.80f,d*.76f,w*.80f,d*.76f,.08f,.50f,0xb9b9b2,39);for(int i=0;i<4;i++)s.panes(0,0,w*.80f,d*.76f,13,9,.10f+.10f*i,.17f+.10f*i,.5f,0x46535b);
 s.columns(0,0,w*.90f,d*.88f,8,6,.08f,.54f,w*.022f,stone);s.block(0,0,w*.95f,d*.94f,w*.95f,d*.94f,.52f,.60f,stone,39,0xa9a8a0);const float a=std::min(w,d)*.50f;s.pillar(0,0,s.far_()?12:24,a,a,.60f,.67f,stone);s.dome(0,0,s.far_()?12:24,a*.98f,.67f,s.H*.31f,0x6f9a94);s.rod(s.at(0,0,.97f),s.at(0,0,1),w*.008f,White,39);
}
inline void curved(Cut& s){
 const float w=s.w,d=s.d,r=s.hh/s.hw,deep=s.hd/s.hw;const int n=s.far_()?14:36;
 if(s.hh<11){ // The roundhouse: a fan of sheds around a turntable.
  const int k=s.far_()?8:14;const float R=w*.97f,R1=w*.46f;for(int i=0;i<k;i++){const float a=-2.1f+4.2f*i/k+3.1415927f,b=-2.1f+4.2f*(i+1)/k+3.1415927f;auto q=[&](float g,float e,float t){return s.put(std::sin(g)*e,std::cos(g)*e*std::min(1.f,d/w),t);};
   s.face(q(a,R,s.low),q(b,R,s.low),q(b,R,.62f),q(a,R,.62f),0xb5ab98,39);s.face(q(b,R1,.0f),q(a,R1,.0f),q(a,R1,.80f),q(b,R1,.80f),0x6a5a4c,39);if(!s.far_()){const float m=.5f*(a+b),h=(b-a)*.34f;s.face(q(m+h,R1*.985f,0),q(m-h,R1*.985f,0),q(m-h,R1*.985f,.60f),q(m+h,R1*.985f,.60f),0x1e2022);}
   s.face(q(a,R,.62f),q(b,R,.62f),q(b,R1,.80f),q(a,R1,.80f),i&1?0x7c8084:0x6e7276,39);if(i%3==0)s.rod(q(.5f*(a+b),w*.7f,.7f),q(.5f*(a+b),w*.7f,1),w*.012f,0x4a4e50);
   if(!i||i+1==k){const float g=i?b:a;if(i)s.face(q(g,R,s.low),q(g,R1,s.low),q(g,R1,.80f),q(g,R,.62f),0xb5ab98,39);else s.face(q(g,R1,s.low),q(g,R,s.low),q(g,R,.62f),q(g,R1,.80f),0xb5ab98,39);}}
  s.pillar(0,0,16,w*.28f,w*.28f,s.low,.03f,0x8a8276);return;}
 if(deep<.25f){ // Kyoto station: a long wall of glass with a hall cut out of its middle.
  constexpr uint32_t glass=0x8a9ca8;for(float u:{-1.f,1.f}){s.block(u*w*.60f,0,w*.39f,d*.95f,w*.39f,d*.95f,s.low,u<0?.98f:.86f,glass,35);s.block(u*w*.60f,0,w*.395f,d,w*.395f,d,u<0?.95f:.83f,u<0?1.f:.87f,0xb9bec0,39);}s.block(0,-d*.3f,w*.22f,d*.6f,w*.22f,d*.6f,s.low,.42f,0xb4b0a6,39);
  const int k=s.far_()?4:10;for(int i=0;i<k;i++){const float a=3.1415927f*i/k,b=3.1415927f*(i+1)/k;s.face(s.put(-std::cos(a)*w*.22f,d*.9f,.62f+.16f*std::sin(a)),s.put(-std::cos(b)*w*.22f,d*.9f,.62f+.16f*std::sin(b)),s.put(-std::cos(b)*w*.22f,-d*.9f,.62f+.16f*std::sin(b)),s.put(-std::cos(a)*w*.22f,-d*.9f,.62f+.16f*std::sin(a)),0xa9c0c8,39);s.face(s.put(-std::cos(a)*w*.22f,d*.7f,.30f),s.put(-std::cos(b)*w*.22f,d*.7f,.30f),s.put(-std::cos(b)*w*.22f,d*.7f,.62f+.16f*std::sin(b)),s.put(-std::cos(a)*w*.22f,d*.7f,.62f+.16f*std::sin(a)),0x7c97a4,39);}return;}
 if(r>1.15f&&deep>.7f){ // Taipei's theatre: a cube of ribbed glass with a ball stuck in it.
  constexpr uint32_t glass=0xa9bcc2;s.block(0,0,w*.62f,d*.66f,w*.62f,d*.66f,.22f,.97f,glass,39);for(int i=0;i<(s.far_()?0:7);i++)s.panes(0,0,w*.62f,d*.66f,14,14,.25f+.10f*i,.335f+.10f*i,.66f,0x86a2ac);s.block(0,0,w*.5f,d*.5f,w*.5f,d*.5f,s.low,.22f,0x5c686e,39);
  Sculptor b=s.beside(0,d*.58f);b.ball(s.far_()?8:18,std::min(d*.50f,s.H*.30f),.52f,0xc9ced0);for(float u:{-1.f,1.f}){s.block(u*w*.78f,-d*.1f,w*.20f,d*.44f,w*.20f,d*.44f,.38f,.78f,0x8f989c,39);}s.block(0,-d*.80f,w*.40f,d*.19f,w*.40f,d*.19f,.34f,.80f,0x8f989c,39);return;}
 if(r>.8f&&deep>.72f){ // Osaka's aquarium: coloured blocks around a glass prism.
  constexpr uint32_t blue=0x2f5f9a,redd=0xc84a3a;s.block(0,0,w*.98f,d*.96f,w*.98f,d*.96f,s.low,.34f,blue,39);s.block(-w*.52f,0,w*.44f,d*.86f,w*.44f,d*.86f,.34f,.66f,redd,39);s.block(w*.52f,0,w*.44f,d*.86f,w*.44f,d*.86f,.34f,.58f,blue,39);for(float v:{-.4f,.4f})s.panes(-w*.52f,v*.01f,w*.44f,d*.86f,1,1,.46f,.50f,.9f,0xe6e3dc,39);
  s.block(0,0,w*.30f,d*.72f,w*.30f,d*.72f,.34f,.64f,0x7fa9be,39);for(float u:{-1.f,1.f}){s.face(s.put(-u*w*.30f,u*d*.72f,.64f),s.put(u*w*.30f,u*d*.72f,.64f),s.put(0,0,1),s.put(-u*w*.30f,u*d*.72f,.64f),0x8fbdd0,39);s.face(s.put(u*w*.30f,u*d*.72f,.64f),s.put(u*w*.30f,-u*d*.72f,.64f),s.put(0,0,1),s.put(u*w*.30f,u*d*.72f,.64f),0x7fa9be,39);}return;}
 if(r>.9f&&deep<.6f){ // Seoul's city hall: a wave of glass that leans over its own foot.
  const int k=s.far_()?5:12;for(int i=0;i<n/2;i++)for(int j=0;j<k;j++){auto q=[&](int a,int b){const float u=2.f*a/(n/2)-1,t=float(b)/k,top=.80f+.18f*std::sin(u*2.2f+.9f);const float v=-.15f+1.05f*std::pow(t,2.2f)*.95f-.25f*std::sin(3.1415927f*t);return s.put(u*w*.98f,d*v,std::max(s.low,t*top));};s.face(q(i,j),q(i+1,j),q(i+1,j+1),q(i,j+1),(i+j)&1?0x86a8ba:0x9cbccb,39);}
  for(int i=0;i<n/2;i++){const float u=2.f*i/(n/2)-1,u1=2.f*(i+1)/(n/2)-1,t=.80f+.18f*std::sin(u*2.2f+.9f),t1=.80f+.18f*std::sin(u1*2.2f+.9f);s.face(s.put(u*w*.98f,d*.85f,t),s.put(u1*w*.98f,d*.85f,t1),s.put(u1*w*.98f,-d*.9f,t1*.9f),s.put(u*w*.98f,-d*.9f,t*.9f),0xaeb8bc,39);s.face(s.put(u1*w*.98f,-d*.9f,s.low),s.put(u*w*.98f,-d*.9f,s.low),s.put(u*w*.98f,-d*.9f,t*.9f),s.put(u1*w*.98f,-d*.9f,t1*.9f),0x8fa9b6,39);}
  for(float u:{-1.f,1.f}){const float t=.80f+.18f*std::sin(u*2.2f+.9f);for(float q:{-1.f,1.f}){const float o=u*w*(u*q<0?.975f:.965f);const P3 a=s.put(o,-d*.9f,s.low),b=s.put(o,d*.0f,s.low),c=s.put(o,d*.85f,t),e=s.put(o,-d*.9f,t*.9f);if(q<0)s.face(a,b,c,e,0x8fa9b6,39);else s.face(b,a,e,c,0x8fa9b6,39);}}return;}
 // Everything that flows: an outline like a pebble, a roof in waves. Silver in Seoul, white elsewhere.
 const bool silver=s.hw>120;const uint32_t skin=silver?0xb4babf:0xdcddd8;const int m=s.far_()?3:7;
 auto q=[&](int i,int j){const float a=6.2831853f*i/n,x=std::sin(a),z=std::cos(a),f=float(j)/m;const float k=j==0?.90f:j==1?1.f:std::cos((f-1.f/m)/(1-1.f/m)*1.5707963f);const float top=.80f+.18f*std::sin(x*2.3f+z*1.4f+.4f);const float t=j==0?s.low:j==1?top*.30f:top*(.30f+.70f*std::sqrt(std::max(0.f,1-k*k)));
  const float sq=1/std::pow(std::pow(std::abs(x),3.f)+std::pow(std::abs(z),3.f),1/3.f);return s.put(x*sq*w*.98f*k,z*sq*d*.98f*k,t);};
 for(int j=0;j<m;j++)for(int i=0;i<n;i++){const P3 a=q(i,j),b=q(i+1,j),c=q(i+1,j+1),e=q(i,j+1);if(j+1<m)s.face(a,b,c,e,j==0?0x54646e:shade(skin,(i/2+j)&1?.96f:1.04f),j==0?0:39);else s.face(a,b,s.put(0,0,.80f+.18f*std::sin(.4f)),s.put(0,0,.80f+.18f*std::sin(.4f)),skin,39);}
 s.oval(n,0,0,w*.90f,d*.90f,w*.91f,d*.91f,.08f,.10f,Warm,3);
}
inline void museum(Cut& s){
 const float w=s.w,d=s.d,r=s.hh/s.hw;constexpr uint32_t stone=0xd9d1be;const bool domed=s.hh>21||r>1.1f;const float e=domed?.46f:.66f;const int n=std::clamp(int(s.hw/3),4,15),k=std::clamp(int(s.hd/3),3,9);
 s.steps(w,d,2,.06f,0xb9b3a4);s.block(0,-d*.04f,w*.95f,d*.86f,w*.95f,d*.86f,.06f,e,stone,39);const int f=s.hh>18?2:2;for(int i=0;i<f;i++)s.panes(0,-d*.04f,w*.95f,d*.86f,n,k,.06f+(e-.06f)*(i+.16f)/f,.06f+(e-.06f)*(i+.76f)/f,.32f,0x46525a);
 s.block(0,-d*.04f,w*.975f,d*.89f,w*.975f,d*.89f,e-.02f,e+.015f,shade(stone,1.08f),39);s.hip(0,-d*.04f,w*.95f,d*.86f,w*.80f,d*.20f,e+.015f,e+(domed?.07f:.22f),0,0x6f8a86);
 const float a=w*.26f;s.block(0,d*.72f,a,d*.22f,a,d*.22f,s.low,.07f,0xc9c2b2,39);if(!s.far_())for(int i=0;i<6;i++){const float u=a*.92f*(2.f*i/5-1);s.pillar(u,d*.90f,8,a*.060f,a*.050f,.07f,e*.96f,shade(stone,1.12f));}
 s.block(0,d*.72f,a*1.06f,d*.23f,a*1.06f,d*.23f,e*.96f,e+.03f,stone,39);{Sculptor q=s.beside(0,d*.72f,1.5707963f);q.gable(0,0,d*.235f,a*1.08f,e+.03f,e+.03f+std::min(.16f,a*.42f/s.H),0x6f8a86,stone);}
 if(domed){const float R=std::min(a*.80f,d*.42f);const int c=s.far_()?10:20;s.pillar(0,0,c,R,R,e+.02f,.66f,stone);if(!s.far_())for(int i=0;i<12;i++)s.rod(s.at(R*1.05f,i*.5235988f,e+.04f),s.at(R*1.05f,i*.5235988f,.64f),R*.05f,shade(stone,1.1f),39);s.pillar(0,0,c,R*1.10f,R*1.10f,.64f,.67f,shade(stone,1.1f));s.dome(0,0,c,R*.98f,.67f,std::min(s.H*.25f,R*1.15f),0x7c9a92);s.rod(s.at(0,0,.67f+std::min(.25f,R*1.15f/s.H)-.01f),s.at(0,0,1),R*.06f,Gold,39);}
}
inline void mirror(Cut& s){
 const float w=s.w,d=s.d,r=s.hh/s.hw;
 if(r<3){ // Aomori's glass triangle.
  constexpr uint32_t glass=0xa9bfc8;for(int i=0;i<(s.far_()?4:10);i++){const int k=s.far_()?4:10;const float t=.02f+.98f*i/k,t1=.02f+.98f*(i+1)/k,a=w*(.98f-.90f*i/k),a1=w*(.98f-.90f*(i+1)/k);s.block(0,0,a,d*.95f,a1+(a-a1)*.15f,d*.95f,i?t:s.low,t1-.25f/k,glass,35);s.block(0,0,a,d*.97f,a1,d*.97f,t1-.25f/k,t1,0xe4e6e4,39);}for(float u:{-1.f,1.f})for(float v:{-1.f,1.f})s.rod(s.put(u*w*.98f,v*d*.95f,0),s.put(u*w*.07f,v*d*.95f,1),w*.02f,White,39);return;}
 if(s.hw>20){ // The gold-glass tower of Yeouido, or a sail of a hotel: it widens softly to its foot.
  const uint32_t glass=s.hh>200?0xc49a4a:0xc9d6da;const int m=s.far_()?5:12;auto a=[&](float t){return .74f+.25f*std::pow(1-t,2.2f);};
  for(int i=0;i<m;i++){const float t=float(i)/m*.985f,t1=float(i+1)/m*.985f;s.block(0,0,w*a(t),d*a(t),w*a(t1),d*a(t1),i?t:s.low,t1,glass,39);}const int f=s.far_()?8:30;for(int i=0;i<f;i++){const float t=.03f+.94f*i/f,k=a(t)*1.004f;s.panes(0,0,w*k,d*k,1,1,t,t+.45f/f,.94f,i%7==3?0xffdf9a:shade(glass,.62f),i%7==3?3:0);}s.block(0,0,w*.70f,d*.70f,w*.68f,d*.68f,.985f,1,0x8a7a58,39);return;}
 // Fukuoka Tower: a three-sided prism of mirrors with a mast.
 constexpr uint32_t glass=0x9fc0d2;const float R=std::min(w,d)*1.05f,T=.64f;const int m=s.far_()?4:16;
 s.drum(3,R*1.05f,R*1.05f,s.low,.05f,0xb9bcb8,39);for(int i=0;i<m;i++){const float t=.05f+(T-.05f)*i/m,t1=.05f+(T-.05f)*(i+1)/m;s.drum(3,R*.90f,R*.90f,t,t1,i&1?glass:shade(glass,.86f),39);if(!s.far_())s.drum(3,R*.905f,R*.905f,t,t+.004f,0xe2eaee,39);}
 s.drum(3,R*.93f,R*.93f,T-.10f,T-.07f,0xffe0a0,3);s.lid(3,R*.90f,T,0xb9c4c8);for(int i=0;i<3;i++)s.rod(s.at(R*.90f,2.0943951f*i,0),s.at(R*.90f,2.0943951f*i,T+.01f),R*.045f,0xe2e6e8,39);
 s.frame(3,s.far_()?3:7,T,.90f,R*.07f,0,[&](float t){return R*(.34f-.26f*(t-T)/(.90f-T));},[](int i){return i&1?0xe8e6e0u:0xd8502cu;});s.rod(s.at(0,0,.90f),s.at(0,0,1),R*.03f,0xe8e6e0,39);
}
inline void footbridge(Cut& s){ // Arches over the water: one leaning sail of white steel, or a row of them.
 const float w=s.w,d=s.d;const bool many=s.hw>s.hh*5;const int spans=many?std::clamp(int(s.hw*2/36),3,8):1,n=s.far_()?8:many?14:20;const bool wood=many&&s.hd<2.8f;const uint32_t c=wood?0x8a6a4a:0xeceeee,deck=wood?0x9a7a58:0xb5b2aa;
 const float base=many?.16f:.14f;const float L=w/spans;
 for(int k=0;k<spans;k++){const float m=w*((2*k+1.f)/spans-1);for(int i=0;i<(many?(s.far_()?3:n/2):n);i++){const int N=many?(s.far_()?3:n/2):n;const float a=2.f*i/N-1,b=2.f*(i+1)/N-1;auto y=[&](float q){return many?base+.72f*(1-q*q)*(wood?1.f:.95f):base+.06f*(1-q*q);};
   s.face(s.put(m+a*L,d*.8f,y(a)),s.put(m+b*L,d*.8f,y(b)),s.put(m+b*L,-d*.8f,y(b)),s.put(m+a*L,-d*.8f,y(a)),deck,39);s.face(s.put(m+a*L,-d*.8f,y(a)-.04f),s.put(m+b*L,-d*.8f,y(b)-.04f),s.put(m+b*L,d*.8f,y(b)-.04f),s.put(m+a*L,d*.8f,y(a)-.04f),shade(deck,.6f));
   for(float v:{-1.f,1.f}){s.rod(s.put(m+a*L,v*d*.8f,y(a)),s.put(m+b*L,v*d*.8f,y(b)),std::max(.3f,d*.05f),c,39);if(!s.far_()||!many)s.rod(s.put(m+a*L,v*d*.8f,y(a)+s.m(2.2f)),s.put(m+b*L,v*d*.8f,y(b)+s.m(2.2f)),.15f,c,39);}
   if(!many)for(float v:{-1.f,1.f}){auto h=[&](float q){return base+.84f*(1-q*q);};s.rod(s.put(a*L,v*d*.6f*(.2f+.8f*std::abs(a)),h(a)),s.put(b*L,v*d*.6f*(.2f+.8f*std::abs(b)),h(b)),std::max(.5f,w*.010f),c,39);if(i%2==0&&!s.far_())s.rod(s.put(a*L,v*d*.6f*(.2f+.8f*std::abs(a)),h(a)),s.put(a*L,v*d*.75f,y(a)),.14f,0xd8dcde,39);}}
  for(float q:{-1.f,1.f})if(q<0||k+1==spans)s.block(m+q*L*.97f,0,std::min(L*.05f,w*.03f),d*.85f,std::min(L*.05f,w*.03f),d*.75f,s.low,base,0xa09c92,39);}
}
inline void archway(Cut& s){
 const float w=s.w,d=s.d;
 if(s.hd>s.hw*.5f&&s.hw>20){ // The Peace Gate at Seoul's Olympic park: wings on four feet.
  constexpr uint32_t stone=0xd2cec2;for(float u:{-1.f,1.f}){s.block(u*w*.34f,0,w*.10f,d*.50f,w*.08f,d*.42f,s.low,.62f,stone,39);s.block(u*w*.62f,0,w*.07f,d*.70f,w*.09f,d*.80f,s.low,.55f,stone,39);
   auto q=[&](float x,float y,float t){return s.put(u*w*x,y*d,t);};const P3 a=q(0,.9f,.70f),b=q(1,.98f,1),c=q(1,-.98f,1),e=q(0,-.9f,.70f);if(u>0)s.face(a,b,c,e,stone,39);else s.face(b,a,e,c,stone,39);const P3 a1=q(0,.7f,.58f),b1=q(1,.9f,.95f),c1=q(1,-.9f,.95f),e1=q(0,-.7f,.58f);constexpr uint32_t paint=0x3f7fa0;if(u>0)s.face(e1,c1,b1,a1,paint,39);else s.face(c1,e1,a1,b1,paint,39);
   if(u>0){s.face(a1,b1,b,a,0xc8503a,39);s.face(c1,e1,e,c,0xc8503a,39);s.face(b1,c1,c,b,stone,39);}else{s.face(b1,a1,a,b,0xc8503a,39);s.face(e1,c1,c,e,0xc8503a,39);s.face(c1,b1,b,c,stone,39);}}return;}
 const bool big=s.hw>30,small=s.hw<5;const uint32_t post=big?0xeeebe4:small?0xa83428:0xb5402e,roof=big?0x2d55b0:small?0xa85040:0xd08a30;const int k=big?6:small?4:4;const float l=w*.90f,p=w*(big?.030f:.045f);
 // Posts, then a roof over every span, highest in the middle.
 for(int i=0;i<k;i++){const float u=l*(2.f*i/(k-1)-1),mid=1-std::abs(float(i)-.5f*(k-1))/(.5f*(k-1));const float h=.46f+.22f*mid;s.block(u,0,p,d*.42f,p,d*.42f,s.low,h+(small?.16f:.07f),post,39);s.block(u,0,p*1.5f,d*.80f,p*1.3f,d*.66f,s.low,.10f,big?0xd9d5cb:0xa9a39a,39);}
 for(int i=0;i+1<k;i++){const float u=l*(2.f*(i+.5f)/(k-1)-1),g=l/(k-1),mid=1-std::abs(i+.5f-.5f*(k-1))/(.5f*(k-1));const float h=(small?.52f:.44f)+.26f*mid,rise=(small?.16f:.13f);
  s.block(u,0,g,d*.34f,g,d*.34f,h,h+.05f,post,39);s.block(u,0,g,d*.34f,g,d*.34f,h+.08f,h+.13f,big?0xeeebe4:0x3f6fa0,39);if(mid>.7f)s.panes(u,0,g*.5f,d*.36f,1,0,h+.055f,h+.125f,.9f,big?0x2d55b0:Gold);s.hip(u,0,g*1.14f,d*.96f,g*.72f,0,h+.14f,h+.14f+rise,.015f,roof);}
 if(small)s.hip(0,0,w*.50f,d*.9f,w*.34f,0,.84f,1,.02f,roof);else for(float u:{-1.f,1.f})s.rod(s.put(u*l,0,.56f),s.put(u*l,0,.62f),p*1.2f,post,39);
}
inline void stoneTower(Cut& s){
 const float w=s.w,d=s.d,r=s.hh/s.hw;const int n=s.far_()?10:20;constexpr uint32_t stone=0xb5ab9a;const uint32_t dark=shade(stone,.85f);
 if(s.hh<3.6f){for(float u:{-1.f,1.f})s.block(u*w*.55f,0,w*.14f,d*.80f,w*.12f,d*.76f,s.low,.62f,0x8f897e,39);s.block(0,0,w*.96f,d*.92f,w,d,.62f,.86f,0x9a9388,39);s.block(0,0,w,d,w*.80f,d*.76f,.86f,1,0x9a9388,39);return;} // A dolmen.
 if(s.hh<5){ // The cenotaph: an arch like a saddle over a stone.
  const int k=s.far_()?5:12;for(int i=0;i<k;i++){const float a=3.1415927f*i/k,b=3.1415927f*(i+1)/k;auto q=[&](float g,float v,float in){return s.put(-std::cos(g)*w*.9f*in,v*d*(.75f+.2f*std::abs(std::cos(g))),.06f+.92f*in*std::sin(g));};s.face(q(a,1,1),q(b,1,1),q(b,-1,1),q(a,-1,1),0xbdb8ac,39);s.face(q(a,-1,.86f),q(b,-1,.86f),q(b,1,.86f),q(a,1,.86f),0x8a857a);for(float v:{1.f,-1.f}){if(v>0)s.face(q(a,v,.86f),q(b,v,.86f),q(b,v,1),q(a,v,1),stone,39);else s.face(q(b,v,.86f),q(a,v,.86f),q(a,v,1),q(b,v,1),stone,39);}}
  s.block(0,0,w*.98f,d*.98f,w*.98f,d*.98f,s.low,.06f,0xa09a8e,39);s.block(0,0,w*.34f,d*.30f,w*.30f,d*.24f,.06f,.26f,0x54524e,39);return;}
 if(r>5){ // The Queen's Head of Yehliu.
  constexpr uint32_t sand=0xb58e5c;const float R=std::min(w,s.H*.22f),q[7][2]={{R*.95f,s.low},{R*.70f,.12f},{R*.34f,.30f},{R*.24f,.46f},{R*.30f,.58f},{R*.52f,.66f},{R*.50f,.74f}};s.lathe(0,0,n,q,7,sand);s.egg(R*.12f,-R*.10f,s.H*.80f,R*.72f,R*.60f,s.H*.15f,sand,n);s.egg(-R*.44f,R*.20f,s.H*.76f,R*.30f,R*.28f,s.H*.07f,sand,8);s.egg(R*.46f,-R*.16f,s.H*.90f,R*.40f,R*.40f,s.H*.09f,shade(sand,.9f),8);return;}
 if(r>3.05f&&r<3.4f&&s.hh<10){ // The star tower of Gyeongju: round like a bottle, a square window, a square crown.
  s.block(0,0,w*.96f,w*.96f,w*.96f,w*.96f,s.low,.05f,dark,39);constexpr float q[9][2]={{.88f,.05f},{.86f,.16f},{.81f,.28f},{.74f,.40f},{.66f,.52f},{.59f,.64f},{.54f,.76f},{.52f,.84f},{.52f,.90f}};for(int i=0;i<8;i++){s.drum(n,w*q[i][0],w*q[i+1][0],q[i][1],q[i+1][1],i&1?stone:shade(stone,.92f),39);if(!s.far_())s.drum(n,w*q[i][0]*1.006f,w*q[i][0]*1.004f,q[i][1],q[i][1]+.008f,0x7f776a);}
  s.face(s.put(-w*.13f,w*.72f,.44f),s.put(w*.13f,w*.72f,.44f),s.put(w*.13f,w*.66f,.55f),s.put(-w*.13f,w*.66f,.55f),Dark);s.lid(n,w*.50f,.90f,Dark);for(float t:{.90f,.95f})for(float k:{-1.f,1.f}){s.block(0,k*w*.48f,w*.56f,w*.08f,w*.56f,w*.08f,t,t+.05f,stone,39);s.block(k*w*.48f,0,w*.08f,w*.40f,w*.08f,w*.40f,t,t+.05f,stone,39);}return;}
 if(r>2.6f&&r<3.05f&&s.hh<12){ // Dabotap: stairs, four pillars, an eight-sided upper part.
  s.block(0,0,w*.80f,w*.80f,w*.76f,w*.76f,s.low,.14f,stone,39);for(int i=0;i<4;i++){Sculptor q=s.beside(0,0,i*1.5707963f);q.face(q.put(-w*.24f,w*.99f,0),q.put(w*.24f,w*.99f,0),q.put(w*.24f,w*.74f,.145f),q.put(-w*.24f,w*.74f,.145f),dark,39);for(float u:{-1.f,1.f})q.rod(q.put(u*w*.26f,w*.97f,.0f),q.put(u*w*.26f,w*.74f,.17f),w*.045f,stone,39);q.block(w*.46f,w*.46f,w*.09f,w*.09f,w*.09f,w*.09f,.14f,.36f,stone,39);}
  s.block(0,0,w*.12f,w*.12f,w*.12f,w*.12f,.14f,.36f,stone,39);s.block(0,0,w*.60f,w*.60f,w*.60f,w*.60f,.34f,.38f,stone,39);s.hip(0,0,w*.82f,w*.82f,w*.42f,w*.42f,.38f,.45f,.01f,stone);s.block(0,0,w*.44f,w*.44f,w*.44f,w*.44f,.44f,.49f,dark,39);
  s.walls(8,w*.26f,w*.26f,.49f,.68f,stone);if(!s.far_())for(int i=0;i<8;i++)s.rod(s.at(w*.38f,i*.7853982f,.49f),s.at(w*.34f,i*.7853982f,.68f),w*.028f,stone,39);s.walls(8,w*.46f,w*.46f,.57f,.59f,stone);s.top(8,w*.46f,.59f,dark);s.eave(8,w*.56f,w*.14f,.68f,.76f,.01f,stone);for(int i=0;i<4;i++){const float t=.76f+.05f*i;s.drum(8,w*(.10f+.05f*(i&1)),w*(.14f-.02f*i),t,t+.05f,stone,39);}s.rod(s.at(0,0,.9f),s.at(0,0,1),w*.03f,dark,39);return;}
 const int k=r>3.9f&&s.hh<12?(s.hh<9?5:3):r<2.8f?3:6;const bool brick=r<2.8f;const uint32_t c=brick?0x7d746c:stone; // Stone pagodas of some storeys; Bunhwangsa's is dark.
 s.block(0,0,w,d,w*.96f,d*.96f,s.low,.07f,dark,39);s.block(0,0,w*.70f,d*.70f,w*.68f,d*.68f,.07f,brick?.10f:.20f,c,39);float t=brick?.10f:.20f;const float all=(brick?.90f:.86f)-t;for(int i=0;i<k;i++){const float f=1-.52f*i/k,h=i?all*.74f/(k-1):all*.26f,a=w*(brick?.74f:.50f)*f;if(k==1)break;s.block(0,0,a,a,a*.98f,a*.98f,t,t+h*.56f,c,39);if(!i||brick)s.gates(4,a*1.01f,a*.20f,t,t+h*.40f,Dark);s.block(0,0,a*1.06f,a*1.06f,a*1.30f,a*1.30f,t+h*.56f,t+h*.70f,dark,39);s.hip(0,0,a*1.34f,a*1.34f,a*.85f,a*.85f,t+h*.70f,t+h,.008f,c);t+=h;}
 s.block(0,0,w*.12f,w*.12f,w*.16f,w*.16f,t,t+.03f,c,39);s.rod(s.at(0,0,t),s.at(0,0,1),w*.025f,dark,39);
}
inline void wedge(Cut& s){
 const float w=s.w,d=s.d,r=s.hh/s.hw;
 if(r>1.05f){ // Tokyo Big Sight: four pyramids that stand on their heads.
  constexpr uint32_t skin=0xa9b6bd;for(float u:{-1.f,1.f})for(float v:{-1.f,1.f}){s.block(u*w*.50f,v*d*.50f,w*.13f,d*.13f,w*.13f,d*.13f,s.low,.42f,0x8a979e,39);const float x=u*w*.50f,y=v*d*.50f;s.block(x,y,w*.10f,d*.10f,w*.475f,d*.475f,.40f,.90f,skin,39);s.block(x,y,w*.475f,d*.475f,w*.475f,d*.475f,.90f,.985f,shade(skin,1.1f),39);if(!s.far_())for(int i=1;i<5;i++){const float t=.40f+.10f*i,k=.10f+.075f*i;s.panes(x,y,w*k,d*k,1,1,t,t+.012f,1,0x6f7d86);}}
  s.block(0,0,w*.12f,d*.12f,w*.12f,d*.12f,.62f,1,0x8fa0aa,39);return;}
 if(s.hw>s.hd*3){ // Korea's national museum: two long walls and an open hall between them.
  constexpr uint32_t stone=0xbfb5a2;s.block(-w*.58f,0,w*.42f,d*.92f,w*.42f,d*.92f,s.low,.86f,stone,39);s.block(w*.64f,0,w*.35f,d*.92f,w*.35f,d*.92f,s.low,.86f,stone,39);s.block(0,-d*.5f,w*.2f,d*.1f,w*.2f,d*.1f,s.low,.20f,stone,39);s.block(0,0,w,d,w,d,.86f,1,shade(stone,.9f),39);for(float u:{-.58f,.64f}){s.panes(u*w,0,w*(u<0?.42f:.35f),d*.92f,9,2,.20f,.30f,.8f,0x4a565c);s.panes(u*w,0,w*(u<0?.42f:.35f),d*.92f,1,1,.60f,.62f,1,0x8f8674);}s.face(s.put(-w*.16f,-d,.86f),s.put(w*.29f,-d,.86f),s.put(w*.29f,d,.86f),s.put(-w*.16f,d,.86f),0x6a655a);return;}
 if(s.hh>=30&&s.hw>=60){ // Busan Cinema Center: a roof held by a single cone, lights beneath.
  constexpr uint32_t steel=0xc4cacd;const int n=s.far_()?8:20;s.block(-w*.58f,-d*.1f,w*.40f,d*.70f,w*.36f,d*.66f,s.low,.62f,0x8f9ca3,39);s.pillar(w*.34f,0,n,w*.05f,w*.14f,s.low,.72f,0x9aa6ac);
  for(int i=0;i<n;i++){const float a=2.f*i/n-1,b=2.f*(i+1)/n-1;auto y=[](float q){return .84f+.07f*std::sin(q*3.f+.6f);};s.face(s.put(a*w,d,y(a)+.08f),s.put(b*w,d,y(b)+.08f),s.put(b*w,-d*.9f,y(b)+.06f),s.put(a*w,-d*.9f,y(a)+.06f),steel,39);constexpr uint32_t glow[3]={0x8f6aff,0x4ab4ff,0xff78c0};s.face(s.put(a*w,-d*.9f,y(a)-.03f),s.put(b*w,-d*.9f,y(b)-.03f),s.put(b*w,d,y(b)-.03f),s.put(a*w,d,y(a)-.03f),glow[i%3],3);s.face(s.put(a*w,d,y(a)-.03f),s.put(b*w,d,y(b)-.03f),s.put(b*w,d,y(b)+.08f),s.put(a*w,d,y(a)+.08f),0xdfe3e4,39);s.face(s.put(b*w,-d*.9f,y(b)-.03f),s.put(a*w,-d*.9f,y(a)-.03f),s.put(a*w,-d*.9f,y(a)+.06f),s.put(b*w,-d*.9f,y(b)+.06f),0xdfe3e4,39);}
  for(float u:{-1.f,1.f}){const float t=.84f+.07f*std::sin(u*3.f+.6f);if(u>0)s.face(s.put(w,d,t-.03f),s.put(w,-d*.9f,t-.03f),s.put(w,-d*.9f,t+.06f),s.put(w,d,t+.08f),steel,39);else s.face(s.put(-w,-d*.9f,t-.03f),s.put(-w,d,t-.03f),s.put(-w,d,t+.08f),s.put(-w,-d*.9f,t+.06f),steel,39);}return;}
 if(s.hh>=26&&s.hw<60){ // Lanyang: a ridge of stone that comes up slantwise out of the ground.
  constexpr uint32_t stone=0x8f8a80,glass=0x5f7c88;auto q=[&](float u,float v,float t){return s.put(u*w,v*d,t);};const P3 a=q(-.99f,.95f,s.low),b=q(.99f,.95f,s.low),c=q(.80f,.60f,1),e=q(-.99f,.95f,.02f),f=q(.99f,-.95f,s.low),g=q(-.99f,-.95f,s.low),h=q(-.99f,-.95f,.02f),k=q(.88f,-.70f,.80f);
  s.face(a,b,c,e,stone,39);s.face(b,f,k,c,glass,39);s.face(f,g,h,k,stone,39);s.face(e,c,k,h,0xa39d90,39);if(!s.far_())for(int i=1;i<9;i++){const float x=i/9.f;auto mix=[&](const P3& A,const P3& B){return P3{A.x+(B.x-A.x)*x,A.y+(B.y-A.y)*x,A.z+(B.z-A.z)*x};};s.rod(mix(e,c),mix(h,k),w*.008f,i&1?0xb9b3a6:0x6e6a62,39);}
  s.block(w*.1f,d*.86f,w*.30f,d*.10f,w*.28f,d*.02f,s.low,.30f,glass,39);return;}
 // A low museum of boxes, its upper floor wider than the lower.
 constexpr uint32_t stone=0xc4bfb2;s.block(0,0,w*.80f,d*.78f,w*.80f,d*.78f,s.low,.40f,0x5c6e78,39);s.columns(0,0,w*.92f,d*.90f,8,6,s.low,.42f,std::max(.5f,w*.012f),stone);s.block(0,0,w*.98f,d*.97f,w*.98f,d*.97f,.40f,.82f,stone,39,0xa9a59a);s.panes(0,0,w*.98f,d*.97f,1,1,.58f,.62f,.9f,0x4a565c);s.face(s.put(-w*.98f,-d*.97f,.40f),s.put(w*.98f,-d*.97f,.40f),s.put(w*.98f,d*.97f,.40f),s.put(-w*.98f,d*.97f,.40f),0x77736a);
 s.block(-w*.3f,0,w*.40f,d*.34f,w*.40f,d*.34f,.82f,1,0x86a2ae,39);s.block(w*.45f,-d*.3f,w*.26f,d*.4f,w*.26f,d*.4f,.82f,.94f,stone,39);
}
inline bool shape(int kind,Painter& p,float x,float z,float turn,float w,float d,float y0,float top,int lod){
 if(kind<Temple||kind>Wedge)return false;
 const size_t from=p.out.size();Sculptor base{p,x,z,y0,top-y0,w,turn,lod};base.tone=.60f;Cut s(base,d);
 switch(kind){
 case Temple:temple(s);break;case Memorial:memorial(s);break;case Palace:palace(s);break;case GrandHotel:grandHotel(s);break;case BrickHall:brickHall(s);break;
 case RedPagoda:pagoda(s,false);break;case WoodPagoda:pagoda(s,true);break;case WhiteKeep:keep(s,false);break;case BlackKeep:keep(s,true);break;case RedTorii:torii(s,true);break;case PlainTorii:torii(s,false);break;
 case Gate:gate(s);break;case KoreanHall:koreanHall(s);break;case WoodHall:woodHall(s,false);break;case RedHall:woodHall(s,true);break;case GoldPavilion:goldPavilion(s);break;
 case Dome:domeHall(s);break;case Stadium:stadium(s);break;case Wheel:wheel(s);break;case GlassTower:glassTower(s);break;case TwinTower:twinTower(s);break;case Skyway:skyway(s);break;
 case Lighthouse:lighthouse(s);break;case Seated:seated(s);break;case Standing:standing(s);break;case Church:church(s);break;case Lattice:lattice(s);break;case Hourglass:hourglass(s);break;case PodTower:podTower(s);break;
 case Terminus:terminus(s);break;case AtomicDome:atomicDome(s);break;case Sun:sun(s);break;case Parliament:parliament(s);break;case Curved:curved(s);break;case Museum:museum(s);break;case Mirror:mirror(s);break;
 case Footbridge:footbridge(s);break;case Archway:archway(s);break;case StoneTower:stoneTower(s);break;case Wedge:wedge(s);break;}
 // The plain surfaces, lids and windows, have to be as dark as the floodlit ones beside them.
 for(size_t i=from;i<p.out.size();i++){auto& q=p.out[i];if(!q.kind)q.rgb=shade(q.rgb,.68f);q.y=std::min(q.y,top);} // And no ridge goes above the stated height.
 return true;
}
}}}
#ifdef __GNUC__
#pragma GCC diagnostic pop
#endif
