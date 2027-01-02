#version 460
// 給接手的 AI：先到 https://github.com/often591-create/game 的 work/next 分支讀 CLAUDE.md 和 HANDOFF.md，
// 每個檔案在做什麼看 docs/FILES.md。做完一版要更新這兩份。
#extension GL_GOOGLE_include_directive : require
layout(early_fragment_tests) in;
#ifdef RAYS
#extension GL_EXT_ray_query : require
layout(set=0,binding=0) uniform accelerationStructureEXT city;
struct Vertex {vec3 p; uint color; vec3 n; uint kind;};
layout(std430,set=0,binding=1) readonly buffer StaticWorld {Vertex verts[];};
layout(set=0,binding=6) uniform sampler2D visibleSky;
// The town as the sun sees it, around the car and as far as one looks.
layout(constant_id=3) const bool SUNMAP=false;
// Fewer mirror rays, to learn what they cost. See Choice.h.
layout(constant_id=4) const bool THRIFT=false;
layout(set=0,binding=11) uniform sampler2DArrayShadow sunMaps;
layout(set=0,binding=12,std140) uniform SunView {vec4 right[3],up[3],dir[3],centre[3];} sunView;
#endif
layout(push_constant) uniform View {vec4 eye; vec4 lens; vec4 action;vec4 params;vec4 base;vec4 climate;vec4 sunlight;vec4 cycle;} pc;
layout(location=0) in vec3 pos;
layout(location=1) in vec3 n;
layout(location=2) flat in vec3 col;
layout(location=3) flat in uint material;
uint mat;
// A shader for one kind of surface of the real city, a fraction of the whole: LAND_ONLY
// the ground and the hills (36 and 40), WALL_ONLY the walls of houses (35), and
// TOWN_ONLY those farther off than 700 m, where no window is wider than a pixel.
#ifdef TOWN_ONLY
#define WALL_ONLY
const bool TOWN=true;
#else
const bool TOWN=false;
#endif
#if defined(LAND_ONLY) || defined(WALL_ONLY)
#define CITY_ONLY
#endif
#ifdef LAND_ONLY
const bool LAND=true;
#else
const bool LAND=false;
#endif
#ifdef WALL_ONLY
#define material 35u
#endif
layout(location=0) out vec4 frag;
vec3 sunDir;
// Rain now, damp film on the ground and height of the standing water.
float soak,fill;
float dusk,day,light,rain,overcast,evening,keyPower;
#ifndef REAL_CITY
#define REAL_CITY
#ifdef CITY_ONLY
const bool REAL=true;
#else
layout(constant_id=2) const bool REAL=false;
#endif
#endif
// To learn what each kind of surface costs: the frame is drawn once more with one of
// them left blank (GpuParts.h). params.x says which. Off: none of this is compiled.
layout(constant_id=5) const bool PARTS=false;
bool leftOut(int part,float d){
 uint m=material;
 if(part==1)return m==36u||m==40u;
 if(part==2)return m==0u||m==1u||m==3u||m==8u||m==35u||m>=37u&&m<=39u;
 if(part==3)return m==9u||m>=13u&&m<=19u;
 if(part==4)return m==2u||m==10u||m==11u||m==31u;
 if(part==5)return m==12u;
 return part==8&&d>1000.;
}
const vec3 salmon=vec3(1.,.239,.128),blue=vec3(.13,.86,1.);
float noise(vec2 p){
 vec3 p3=fract(vec3(p.xyx)*vec3(.1031,.1030,.0973));
 p3+=dot(p3,p3.yzx+33.33);
 return fract((p3.x+p3.y)*p3.z);
}
float fb(vec2 p){
 vec2 u=fract(p);u=u*u*(3.-2.*u);p=floor(p);
 return mix(mix(noise(p),noise(p+vec2(1,0)),u.x),mix(noise(p+vec2(0,1)),noise(p+1.),u.x),u.y);
}
// The same where a pixel covers `cells` of its lattice: finer than that there is only
// the average, which neither flickers nor has to be worked out.
float fbAt(vec2 p,float cells){return cells>6.?.5:mix(fb(p),.5,smoothstep(3.,6.,cells));}
// Slope of value noise, for waves.
vec2 slope(vec2 p){
 vec2 f=fract(p),u=f*f*(3.-2.*f),du=6.*f*(1.-f);p=floor(p);
 float a=noise(p),b=noise(p+vec2(1,0)),c=noise(p+vec2(0,1)),e=noise(p+1.);
 return du*vec2(b-a+(a-b-c+e)*u.y,c-a+(a-b-c+e)*u.x);
}
// Relief of bare rock: gullies that run down the face, broken by smaller and
// smaller cracks. xy is its slope along the face and upwards, z the height.
vec3 crag(vec2 p,float fine){
 p+=vec2(9.,7.)*(vec2(fb(p*.13),fb(p*.11+5.))-.5)+vec2(2.6,2.)*(vec2(fb(p*.47+2.),fb(p*.43+9.))-.5);
 vec2 a=p*vec2(.071,.030),b=p*vec2(.21,.12)+7.,c=p*vec2(.74,.58)+3.;
 float ha=fb(a),hb=fb(b),hc=fine>0.?fb(c):.5,ra=1.-abs(2.*ha-1.),rb=1.-abs(2.*hb-1.);
 vec2 g=-sign(2.*ha-1.)*2.*slope(a)*vec2(1.,.42)*.40-sign(2.*hb-1.)*2.*slope(b)*vec2(1.,.57)*.40;
 if(fine>0.)g+=slope(c)*.30*fine;
 return vec3(g,.40*ra+.36*rb+.24*hc);
}
// Bare land by its kind, see City::Lands: sand, steppe, winter fields, alpine
// meadow, mountain woods. The fraction of the code is the cover of snow; what is
// steep is rock and keeps none.
vec3 natural(float code,float up,vec2 p){
 float kind=floor(code),snow=(code-kind-.02)/.93;
 vec3 g;
 if(kind>7.5)return mix(vec3(.170,.175,.185),vec3(.195,.200,.207),smoothstep(8.2,8.4,code))*(.94+.12*fb(p*.13+5.)); // Darker than the town around it, or it is lost there and seems to end.
 if(kind>6.5)return mix(vec3(.235,.345,.365),vec3(.175,.285,.280),smoothstep(300.,1600.,pc.eye.y));
 if(kind>5.5){
  // Land from many miles off: fields and woods, and where a town lies (the
  // fraction says how much of one) roofs, yards and what grows between them.
  float town=clamp((code-6.01)/.9,0.,1.);
  vec2 q=floor(p/26.);float r=noise(q),t=noise(q.yx*1.7+3.);
  // From very high a roof is smaller than a pixel and would only flicker.
  r=mix(r,.5,.6*smoothstep(2500.,9000.,pc.eye.y));vec3 roof=mix(mix(vec3(.36,.365,.37),vec3(.42,.395,.36),t),vec3(.33,.29,.265),step(.8,t));
  vec3 built=mix(roof*(.70+.45*r),vec3(.205,.255,.150),smoothstep(.42,.78,.60*fb(p*.006)+.40*r));
  if(town>=1.)return built;
  // Fields in long strips, each village's turned its own way.
  vec2 s=p+90.*vec2(fb(p*.004),fb(p*.004+7.));float turn=noise(floor(s/900.))*1.6;
  vec2 f=floor(mat2(cos(turn),sin(turn),-sin(turn),cos(turn))*s/vec2(150.,90.));float crop=noise(f),ripe=noise(f.yx+11.);
  vec3 field=mix(vec3(.185,.250,.135),vec3(.300,.330,.165),crop);field=mix(field,vec3(.415,.360,.225),step(.72,ripe));
  field=mix(field,vec3(.130,.190,.120),smoothstep(.52,.70,fb(p*.0017+2.)));
  field=mix(field,roof*(.8+.3*r),step(.93,noise(floor(p/130.)+5.))*.8*step(6.007,code)); // A village; where one drives (6.005) they are real.
  return mix(field,built,smoothstep(.25,.75,town+.9*(fb(p*.0031)-.5)*(1.-town)));
 }
 float a=fb(p*.021),b_=fb(p*.13+5.),steep=1.-smoothstep(.72,.90,up+.10*(b_-.5));
 if(kind<1.5)g=mix(vec3(.70,.560,.380),vec3(.60,.455,.295),.6*a+.4*b_);
 else if(kind<2.5)g=mix(vec3(.430,.405,.225),vec3(.310,.355,.175),smoothstep(.25,.75,.65*a+.35*b_));
 else if(kind<3.5)g=mix(vec3(.62,.655,.71),vec3(.44,.40,.32),smoothstep(.66,.80,.55*b_+.45*fb(p*.6)));
 else if(kind<4.5)g=mix(vec3(.270,.330,.165),vec3(.375,.370,.205),smoothstep(.3,.8,.6*a+.4*b_));
 else g=mix(vec3(.185,.250,.135),vec3(.270,.300,.165),a);
 vec3 rock=mix(vec3(.43,.40,.37),vec3(.31,.295,.285),b_);
 if(kind>3.5)g=mix(g,rock,steep);else if(kind<1.5)g=mix(g,vec3(.60,.42,.29),.6*steep);
 float cover=smoothstep(.36,.60,snow+.55*(.6*fb(p*.0045+3.)+.4*a-.5))*(1.-.78*steep);
 return mix(g,vec3(.68,.715,.775),kind>3.5?cover:0.);
}
// Which spots dry first: crests and wheel tracks early, the gutter last.
float dampness(vec2 p,float track,float gutter){
 if(soak*1.36-.17<=.20*track-.30*gutter-.03)return 0.; // Dry everywhere.
 float order=.12+.52*fb(p*.23+4.)+.24*fb(p*1.7)+.20*track-.30*gutter;
 return smoothstep(order-.15,order+.15,soak*1.36-.17);
}
// Rings of raindrops on standing water: the slope of the surface, and in z the
// light the crests catch. A drop sinks in without a white spot; what one sees
// is the ring that runs outwards, two or three crests wide, and dies away.
vec3 rings(vec2 p,float t,vec2 to){
 vec3 sum=vec3(0.);
 for(int k=0;k<3;k++){
  // Cells of 62, 45 and 33 cm: a few large rings between many small ones.
  float size=k==0?1.6:k==1?2.2:3.;
  vec2 q=p*size+vec2(17.3,41.7)*float(k),cell=floor(q);
  float id=noise(cell),beat=t*(.82+.34*id+.16*float(k))+id*13.;
  float turn=floor(beat),age=fract(beat);
  vec3 h=fract(vec3((cell+turn*1.7).xyx)*vec3(.1031,.1030,.0973));
  h+=dot(h,h.yxz+33.33);h=fract((h.xxy+h.yzz)*h.zyx);
  if(h.z>.25+rain*.70)continue;
  // Fast at first, slower as it widens. It fades before it meets the edge.
  vec2 e=fract(q)-.5-.16*(h.xy-.5);float r2=dot(e,e),front=.44*(1.-(1.-age)*(1.-age));
  if(r2>(front+.06)*(front+.06))continue;
  float r=sqrt(r2),behind=front-r;
  float wave=sin(behind*43.+.5)*exp(-max(behind,0.)*8.5)*smoothstep(-.05,.01,behind);
  float life=(1.-age)*(1.-age)*smoothstep(.0,.05,age)*(1.-smoothstep(.40,.5,max(abs(e.x),abs(e.y))));
  wave*=life*2.1;
  sum.xy+=e/max(r,.015)*wave;
  // Only the side of a crest that leans towards the sky ahead shines.
  sum.z+=max(0.,wave)*max(0.,wave)*(.22+.78*smoothstep(-.35,.9,dot(e,to)/max(r,.015)));
 }
 return sum;
}
// Colours of the air, taken from the atmosphere in Clouds.glsl at nine heights
// of the sun: the horizon away from it, what is added towards it, the whole
// dome, and direct sunlight. Tests/Tools/sky_table.py prints them.
const vec3 airSide[9]=vec3[9](vec3(0.,0.,0.),vec3(.312,.286,.319),vec3(.417,.381,.430),vec3(.603,.448,.463),vec3(.757,.657,.569),vec3(.731,.727,.704),vec3(.722,.775,.798),vec3(.714,.795,.833),vec3(.679,.781,.838));
const vec3 airWarm[9]=vec3[9](vec3(.045,.026,.010),vec3(.064,.026,.006),vec3(.178,.067,.021),vec3(.359,.221,.054),vec3(.242,.320,.227),vec3(.268,.263,.235),vec3(.267,.204,.154),vec3(.171,.118,.083),vec3(.041,.034,.026));
const vec3 airDome[9]=vec3[9](vec3(0.,0.,0.),vec3(.117,.147,.210),vec3(.204,.229,.308),vec3(.345,.318,.411),vec3(.394,.405,.514),vec3(.380,.441,.565),vec3(.382,.473,.614),vec3(.371,.480,.630),vec3(.389,.511,.671));
const vec3 airBeam[9]=vec3[9](vec3(1.000,.036,0.),vec3(1.000,.036,0.),vec3(1.000,.036,0.),vec3(1.000,.072,0.),vec3(1.000,.389,.127),vec3(1.000,.599,.365),vec3(1.000,.744,.564),vec3(1.000,.842,.716),vec3(1.000,.916,.842));
const float airAt[9]=float[9](-.20,-.13,-.07,-.01,.05,.13,.25,.45,.90);
// The sun's real height, also below the horizon when the moon is the light.
float sunY,night;vec3 trueSun;
int airStep;float airMix;vec3 now_airSide,now_airWarm,now_airDome,now_airBeam;
layout(constant_id=1) const bool CLOUD_DOME=false;
layout(set=0,binding=10,std140) uniform CloudView{vec4 origin[2];vec4 info;vec4 aboveFrom;vec4 aboveLens;vec4 aboveTurn;vec4 air[9];uvec4 glyph[396];} cloudView;
#define AIR_THERE (CLOUD_DOME&&REAL)
#define AIR_AT(i) cloudView.air[i].rgb
// The shaders of the real city without rays read all of it: the same for every pixel, see Air.h.
#if !defined(RAYS) && !defined(SKY_ONLY) && !defined(EFFECT_PROBE)
#define AIR_READ
#endif
void readAir(){
 float turn=(pc.cycle.x-6.)*.26179939,a=sin(turn);
 trueSun=normalize(vec3(cos(turn),a*.86+.132,-.49*abs(a)));
 sunY=trueSun.y;night=1.-smoothstep(-.17,-.03,sunY);
 airStep=0;for(int i=1;i<8;i++)if(sunY>airAt[i])airStep=i;
 airMix=clamp((sunY-airAt[airStep])/(airAt[airStep+1]-airAt[airStep]),0.,1.);
 now_airSide=mix(airSide[airStep],airSide[airStep+1],airMix);now_airWarm=mix(airWarm[airStep],airWarm[airStep+1],airMix);
 now_airDome=mix(airDome[airStep],airDome[airStep+1],airMix);now_airBeam=mix(airBeam[airStep],airBeam[airStep+1],airMix);
}
#define AIR(t) now_##t
vec3 haze(float toward){
#ifdef AIR_READ
 if(AIR_THERE)return AIR_AT(5)+AIR_AT(6)*toward;
#endif
 vec3 air=AIR(airSide)*(1.-.35*night)+vec3(.034,.075,.157)*night;
 // Millions of lamps in the river mist.
 if(REAL)air+=vec3(.105,.066,.030)*night;
 air+=(AIR(airWarm)*1.15+vec3(.19,.24,.36)*night)*toward;
 return mix(air,vec3(.115,.188,.292)+vec3(.45,.455,.452)*light,overcast*.58);
}
#include "Clouds.glsl"
// Surfaces are lit in linear light and mapped to the display once at the end.
// Albedo, sky and reflection colours are display values, so square them first.
vec3 sunLight(){
#ifdef AIR_READ
 if(AIR_THERE)return AIR_AT(7);
#endif
 vec3 c=mix(AIR(airBeam),vec3(1.),.10)*mix(2.6,3.05,day)*dusk;
 if(pc.sunlight.w<0.)c=vec3(.052,.082,.155);
 return c*keyPower*(1.-.9*overcast);
}
vec3 skyLight(){
#ifdef AIR_READ
 if(AIR_THERE)return AIR_AT(8);
#endif
 vec3 dome=AIR(airDome);
 vec3 c=dome*mix(.66,1.34,day)*smoothstep(-.20,.02,sunY)+vec3(.029,.044,.088)*night;
 return mix(c,vec3(dot(c,vec3(.3,.5,.2)))*vec3(1.07,1.11,1.16),overcast*.75);
}
// Light arriving at a surface from the sky above and the ground below.
vec3 ambientLight(vec3 N,vec3 up,vec3 sunE){
 vec3 ground=(up*.55+sunE*max(sunDir.y,0.)*.34)*vec3(.34,.32,.29);
 return mix(ground,up,.5+.5*N.y);
}
// Filmic curve on luminance-like range, returned as a display value.
vec3 develop(vec3 x){
 x*=.72;
 return sqrt(clamp(x*(2.35*x+.05)/(x*(2.28*x+.62)+.13),0.,1.));
}
// LED artwork is tied to each display surface, so the camera can orbit it.
// The simulation clock freezes with the shutter and the photo composition.
vec3 displayArt(vec2 uv,uint screen){
 vec2 p=uv*vec2(1.84,1.);
 float t=pc.lens.z*.43;
 vec3 violet=vec3(.09,.018,.24),peach=vec3(1.26,.48,.13);
 vec3 c=mix(violet,vec3(.41,.045,.22),.5-p.y);
 if(screen==28u){
  // A setting sun, layered jagged foothills and reflection lines.
  p.x+=.24;
  float r=length(p-vec2(0,.05));
  float band=smoothstep(.18,.25,fract((p.y+.003)*21.));
  float sun=(1.-smoothstep(.306,.31,r))*max(band,smoothstep(-.08,.15,p.y));
  c+=mix(vec3(1.21,.018,.15),vec3(1.11,.92,.34),smoothstep(-.23,.37,p.y))*sun;
  c+=vec3(.43,.03,.09)*exp(-r*3.);
  float hill=.17*abs(p.x)+.12*fb(vec2(p.x*6.,6.))+abs(fract(p.x*4.)-.5)*.06-.245;
  c=mix(vec3(.084,.021,.203),c,smoothstep(hill,hill+.008,p.y));
  if(p.y<-.145){
   float line=fract((.12+.025*sin(t))/(abs(p.y+.113)+.03)+p.y*12.-t);
   c+=vec3(.96,.036,.42)*step(.78,line)*exp(-4.*abs(p.x));
  }
 }else if(screen==29u){
  // Orbital ribbons and a comet on an ink-blue field.
  p.x-=.12;
  float r=length(p);
  vec2 q=mat2(.94,.342,-.342,.94)*p;
  float ring=length(q*vec2(.87,3.7));
  c=vec3(.015,.04,.157)+.19*blue*exp(-r*2.);
  c+=mix(vec3(.124,.08,.67),blue,smoothstep(-.3,.31,p.y))*(1.-smoothstep(.29,.3,r));
  c+=vec3(.39,.46,1.)*exp(-abs(.309-r)*74.);
  c+=vec3(.88,.36,.58)*(1.-smoothstep(.0,.021,abs(ring-.62)))*step(.28,max(r,.28-q.y));
  c+=vec3(.73,.94,1.)*exp(-length(q-vec2(.713*cos(t),.168*sin(t)))*36.);
  c+=vec3(.12,.17,.47)*(1.-smoothstep(.0015,.015,abs(ring-.46)));
 }else{
  // Three swept blades form a moving chevron.
  float x=p.x+abs(p.y)*.74-.055*sin(t);
  float n=floor((x+.19)*4.);
  float stripe=abs(fract((x+.19)*4.)-.5);
  float mask=(1.-smoothstep(.284,.307,stripe))*step(abs(n-1.),1.)*(1.-smoothstep(.359,.368,abs(p.y)));
  c=mix(vec3(.033,.022,.12),vec3(.22,.028,.29),.5-p.y);
  c+=mix(vec3(.94,.03,.43),peach,clamp(n*.57,0.,1.))*mask;
  c+=.23*peach*exp(-abs(x-.61)*18.);
 }
 return c*(1.-.091*(.5+.5*cos(uv.y*340.)));
}

vec3 worldAt(vec3 p){
 p.xz=mod(p.xz+pc.base.zw+50000.,100000.)-50000.;
 return p;
}
// ---- Shops. Behind the glass is a room 10.2 m wide, 4.3 m high and 5 m deep.
// The view ray is followed to its walls, then past two rows of furniture.
float disc(vec2 p,float r,float w){return 1.-smoothstep(r-w,r+w,length(p));}
float slab2(vec2 p,vec2 half_,float w){vec2 a=abs(p)-half_;return 1.-smoothstep(-w,w,max(a.x,a.y));}
float person(vec2 p,float w){
 float body=slab2(p-vec2(0.,.72),vec2(.20-.05*smoothstep(.9,1.4,p.y),.72),w);
 return max(body,disc(p-vec2(0.,1.60),.125,w));
}
// Neon in the window: one tube drawing per trade.
float neon(vec2 p,int trade,float w){
 float e=.017+w*.8,a;
 if(trade==0){ // A cup and its steam.
  a=abs(max(abs(p.x)-.20+.10*(.0-p.y),abs(p.y+.05)-.15));
  a=min(a,abs(length(p-vec2(.25,-.03))-.075));
  if(p.y>.14&&p.y<.36)a=min(a,abs(abs(p.x)-.08-.03*sin(p.y*28.)));
 }else if(trade==1){ // An open book.
  a=abs(max(abs(p.x)-.32,abs(p.y-.05*sin(min(abs(p.x)*9.5,3.1)))-.17));
  if(abs(p.y)<.17)a=min(a,abs(p.x));
 }else if(trade==2){ // A round-the-clock ring with three bars.
  a=abs(length(p)-.29);
  if(abs(p.x)<.16)a=min(a,min(abs(p.y),abs(abs(p.y)-.11)));
 }else if(trade==3){ // A flower.
  float g=atan(p.y,p.x);a=min(abs(length(p)-.21-.07*cos(g*5.)),abs(length(p)-.06));
 }else if(trade==4){ // A bowl with chopsticks.
  a=p.y<.0?abs(length(p)-.29):abs(p.y)+max(0.,abs(p.x)-.29);
  if(p.y>.0&&p.y<.33)a=min(a,min(abs(p.x-.05-p.y*.55),abs(p.x+.05-p.y*.55)));
 }else{ // A hanger.
  a=p.y<.06?abs(p.y+.20-.26*(1.-min(1.,abs(p.x)/.36))):9.;
  a=min(a,abs(p.y+.20)+max(0.,abs(p.x)-.36));
  if(p.y>.04)a=min(a,abs(length(p-vec2(0.,.13))-.065));
 }
 return 1.-smoothstep(e*.5,e*1.5,a);
}
vec3 store(vec2 wall,vec3 ray,float seed,float width,out float open){
 const vec3 size=vec3(10.2,4.3,5.);
 float unit=floor(wall.x/size.x),x=wall.x-unit*size.x;
 float id=noise(vec2(unit*1.7+seed,seed*3.1+5.)),id2=noise(vec2(seed+2.3,unit*2.9));
 int trade=int(fract(id*17.3+id2*5.1)*5.999);
 float hour=pc.cycle.x;
 open=trade==2?1.:smoothstep(7.,9.,hour+id)*(1.-smoothstep(22.3,23.3,hour+id));
 float sharp=TOWN?0.:1.-smoothstep(.03,.10,width),near=TOWN?0.:1.-smoothstep(.10,.42,width),w=.012+width*.7;
 // Walls, floor or ceiling, whichever the ray meets first.
 vec3 at=vec3(x,clamp(wall.y,.02,size.y-.02),0.),inv=1./max(abs(ray),vec3(1e-4));
 vec3 span=vec3(ray.x>0.?size.x-at.x:at.x,ray.y>0.?size.y-at.y:at.y,size.z)*inv;
 float t=min(span.x,min(span.y,span.z));
 vec3 q=at+ray*t;
 vec3 tone=trade==2?vec3(.86,.95,1.):trade==5?vec3(1.,.90,.80):trade==1?vec3(1.,.78,.50):vec3(1.,.66,.36);
 vec3 paint=trade==0?vec3(.30,.19,.12):trade==1?vec3(.24,.17,.13):trade==2?vec3(.72,.76,.78):trade==3?vec3(.34,.40,.33):trade==4?vec3(.36,.12,.08):vec3(.66,.62,.58);
 vec3 c;
 if(t==span.y){
  if(ray.y>0.){ // Ceiling with its lamps.
   float row=trade==2||trade==5?slab2(vec2(mod(q.x,2.55)-1.27,mod(q.z,1.7)-.85),vec2(1.0,.10),w):disc(vec2(mod(q.x,1.7)-.85,mod(q.z,1.7)-.85),.13,w);
   c=paint*.42+tone*2.1*mix(.12,row,near);
  }else{
   float board=noise(vec2(floor(q.x*5.),floor(q.z*.9+floor(q.x*5.)*.37)));
   c=(trade==2||trade==5?vec3(.42):vec3(.27,.17,.10)*(.8+.4*board*sharp))*(.55+.3*q.z/size.z);
  }
 }else{
  // Side walls continue the shelving of the back wall round the corner.
  vec2 m=vec2(t==span.z?q.x:q.z+3.,q.y);
  c=paint*(.42+.50*smoothstep(0.,3.6,q.y));
  if(trade==1||trade==2){
   // Books stand upright and lean on each other; groceries are boxes and bottles.
   float rows=trade==1?2.6:2.2,cols=trade==1?13.:5.;
   vec2 cell=vec2(m.x*cols,m.y*rows),n=floor(cell),k=fract(cell);
   float h=noise(n*1.31+unit),h2=noise(n.yx*2.17+seed);
   vec3 goods=mix(mix(vec3(.62,.18,.13),vec3(.14,.30,.44),step(.5,h2)),mix(vec3(.80,.62,.26),vec3(.20,.42,.27),step(.45,h)),step(.52,fract(h*7.+h2)));
   float item=step(k.y,.55+.33*h)*smoothstep(.0,.10,k.x)*(1.-smoothstep(.90,1.,k.x));
   vec3 shelf=mix(paint*.30,goods*(.55+.45*k.y),item);
   shelf=mix(shelf,paint*.9,step(.93,k.y));
   shelf=mix(paint*.25+vec3(.17,.15,.12),shelf,sharp);
   if(trade==2&&t==span.z)shelf=shelf*1.2+vec3(.10,.20,.25)*(1.-smoothstep(.02,.05,abs(fract(m.x/1.275)-.5)-.44))*.8;
   c=mix(c,shelf,step(m.y,3.1)*step(.18,m.y));
  }else if(trade==0||trade==4){
   // A chalk menu, and bottles on a lit shelf.
   vec2 b=vec2(mod(m.x,5.1)-2.55,m.y-2.72);
   float board=slab2(b,vec2(1.35,.52),w);
   float line=step(.45,fract(b.y*7.))*step(noise(vec2(floor(b.x*9.),floor(b.y*7.)+unit)),.62)*step(abs(b.x),1.15)*step(abs(b.y),.42);
   c=mix(c,trade==0?vec3(.035,.05,.045)+.5*line*sharp:vec3(.75,.55,.30)-.5*line*sharp,board*near);
   float jar=step(abs(m.y-1.72),.16)*step(.35,fract(m.x*4.))*near;
   c=mix(c,mix(vec3(.55,.30,.12),vec3(.20,.35,.25),noise(vec2(floor(m.x*4.),unit)))*1.3,jar*(1.-board));
  }else if(trade==3){
   float leaf=noise(m*3.1+unit)+.5*noise(m*8.3);
   c=mix(c,mix(vec3(.05,.17,.06),vec3(.20,.42,.13),fract(leaf*2.3)),smoothstep(.66,.80,leaf)*near);
  }else{
   vec2 b=vec2(mod(m.x,3.4)-1.7,m.y);
   float rail=slab2(b-vec2(0.,1.15),vec2(1.25,.55),w);
   float cloth=floor(b.x*7.);
   vec3 dye=mix(vec3(.12,.14,.20),mix(vec3(.62,.30,.24),vec3(.70,.66,.54),noise(vec2(cloth,unit))),noise(vec2(unit,cloth*1.7)));
   c=mix(c,mix(vec3(.34,.30,.29),dye*(.6+.4*fract(b.x*7.)),sharp),rail*near);
  }
 }
 // Light reaches deep corners less, and the ceiling line brightens the top.
 c*=tone*(.62+.38*smoothstep(size.z*1.15,.6,q.z));
 // Two rows of things stand in the room. Each is a flat cut-out at its depth.
 if(!TOWN)for(int row=1;row>=0;row--){
  float depth=row==0?.95:2.7,k=depth*inv.z;
  if(k>t)continue;
  vec2 m=at.xy+ray.xy*k;
  float cell=trade==5?1.7:row==0?2.55:3.4,n=floor(m.x/cell),r=noise(vec2(n*3.7+unit*5.3,seed+float(row)*9.)),r2=fract(r*13.7);
  vec2 l=vec2(m.x-(n+.5)*cell-(r-.5)*.5,m.y);
  float mask=0.;vec3 col=vec3(.10);
  if(trade==0||trade==4){
   if(row==1){ // The counter, and whoever stands behind it.
    float who=person(l-vec2(.3,.0),w)*step(.35,r);
    col=mix(vec3(.33,.22,.15),vec3(.08,.09,.11),step(m.y,1.45));mask=who;
    float bar=step(m.y,1.08);col=mix(col,trade==0?vec3(.26,.15,.08):vec3(.30,.09,.05),bar);col+=tone*.30*bar*step(1.02,m.y);mask=max(mask,bar);
   }else{ // Tables with guests.
    float guest=person(vec2(abs(l.x)-.62,l.y+.42),w)*step(.40,fract(r*7.+step(0.,l.x)*.43));
    col=mix(vec3(.12,.15,.20),mix(vec3(.38,.20,.14),vec3(.34,.33,.28),r2),step(.0,l.x));
    col=mix(col,vec3(.50,.33,.24),step(1.05,l.y));mask=guest;
    float table=max(slab2(l-vec2(0.,.74),vec2(.42,.025),w),slab2(l-vec2(0.,.36),vec2(.03,.36),w));
    col=mix(col,vec3(.36,.22,.12),table);mask=max(mask,table);
   }
   // Pendant lamps, or paper lanterns in the noodle shop.
   vec2 lamp=vec2(l.x,m.y-3.02);
   float shade=trade==4?disc(lamp*vec2(1.,.8),.21,w):slab2(lamp,vec2(.17-.42*(lamp.y+.02),.10),w);
   float glow=exp(-dot(lamp,lamp)*7.);
   col=mix(col,trade==4?vec3(1.5,.24,.10)*(1.-.18*step(.5,fract(lamp.y*17.))*sharp):vec3(1.7,1.15,.62),shade);
   mask=max(mask,max(shade,slab2(m-vec2(m.x-l.x,3.70),vec2(.008,.58),w)*.8*sharp));
   c+=(trade==4?vec3(.32,.05,.02):tone*.22)*glow;
  }else if(trade==1||trade==2){
   // Low gondolas with goods, and somebody browsing.
   float top=row==0?1.02:1.42;
   float who=person(l,w)*step(.55,r);
   mask=who;col=mix(mix(vec3(.16,.20,.30),vec3(.45,.22,.18),r2),vec3(.42,.28,.21),step(1.46,l.y));
   vec2 g=vec2(m.x*(trade==1?9.:5.),m.y*3.4),gn=floor(g);
   float h=noise(gn*1.7+unit+float(row)*4.);
   vec3 goods=mix(mix(vec3(.70,.22,.14),vec3(.86,.66,.20),step(.4,h)),mix(vec3(.16,.42,.55),vec3(.78,.76,.70),step(.75,h)),step(.58,fract(h*5.)));
   float rack=step(m.y,top)*slab2(vec2(mod(m.x,5.1)-2.55,0.),vec2(2.0,9.),w);
   col=mix(col,mix(vec3(.30),goods*mix(1.,step(.14,fract(g.y))*step(.08,fract(g.x)),sharp),near),rack);mask=max(mask,rack);
  }else if(trade==3){
   // Buckets and stems, taller towards the back.
   float high=(row==0?.75:1.35)*(.75+.5*r);
   vec2 g=vec2(m.x*3.2,0.);float b=noise(vec2(floor(g.x),unit+float(row)*3.));
   float bunch=disc(vec2((fract(g.x)-.5)/3.2,(m.y-high-.12*b)*.8),.19+.05*b,w*1.5);
   vec3 petal=mix(mix(vec3(.88,.20,.32),vec3(.96,.74,.22),step(.42,b)),mix(vec3(.80,.52,.86),vec3(.94,.90,.86),step(.7,b)),step(.55,fract(b*6.)));
   col=petal*(.65+.5*noise(m*24.)*sharp);
   float stem=step(m.y,high)*slab2(vec2((fract(g.x)-.5)/3.2,0.),vec2(.085,9.),w);
   col=mix(col,m.y<high*.45?vec3(.34,.36,.37):vec3(.09,.24,.08),stem*(1.-bunch));mask=max(bunch,stem);
  }else{
   // Dressed figures on low plinths.
   float figure=person(l-vec2(0.,.28),w)*step(.25,r);
   float base=slab2(l-vec2(0.,.14),vec2(.42,.14),w)*step(.25,r);
   vec3 dye=mix(mix(vec3(.62,.16,.14),vec3(.10,.13,.22),step(.4,r2)),mix(vec3(.74,.62,.36),vec3(.22,.36,.30),step(.8,r2)),step(.6,r2));
   col=l.y>1.02?dye:l.y>.30?dye.zyx*.45+.04:vec3(.70);
   if(l.y>1.70)col=vec3(.72,.66,.60);
   mask=max(figure,base);
  }
  float fall=row==0?1.:.82;
  if(max(col.r,col.g)<1.05)col*=tone*(.50+.42*smoothstep(0.,2.6,m.y))*fall*1.25;
  c=mix(c,col,mask*mix(.55,1.,near)*near);
 }
 c*=.10+.95*open;
 // The sign hangs just behind the glass of one bay.
 float bay=3.4*(floor(id2*2.999)+.5);
 vec3 tube=trade==0?vec3(1.,.52,.16):trade==1?vec3(.98,.80,.30):trade==2?vec3(.12,.90,.62):trade==3?vec3(1.,.26,.62):trade==4?vec3(1.,.16,.10):vec3(.45,.72,1.);
 vec2 sign_=vec2(x-bay,wall.y-3.05);
 float dark=1.-.72*day;
 c+=tube*(1.9*neon(sign_,trade,width*.6)*near+.20*exp(-dot(sign_,sign_)*5.))*open*dark;
 return c;
}
// Curtain walls and punched windows. Floors are 3.3 m high. Everything finer
// than a pixel fades to its average, so distant towers stay calm in motion.
// Returns a display colour; lit is the light reaching the facade.
// What nearby glass really faces, traced by main() for surfaces in view.
vec4 facedBy=vec4(0.);
// Panes never hang perfectly true. Each mirrors a slightly different spot.
// The real city turns its walls every way. Then this is the direction along
// the wall, and heights count from the street in front of it.
vec2 wallDir=vec2(0.);
vec3 paneTilt(vec3 p,vec3 normal,vec3 c,out bool glass){
 bool alongZ=abs(normal.x)>.5;
 vec2 wall=vec2(wallDir!=vec2(0.)?dot(p.xz,wallDir):alongZ?p.z:p.x,p.y);
 const bool shop=p.y<4.4,narrow=noise(floor(p.xz*.0125)+c.rg*7.)>.42;
 vec2 uv=wall/(shop?vec2(3.4,4.4):vec2(narrow?1.62:2.7,3.3)),tile=floor(uv),edge=min(uv-tile,1.-uv+tile);
 // Frames, slabs and walls between the panes mirror nothing.
 glass=shop?edge.y>.09:narrow?edge.y>.155&&edge.x>.03:edge.x>.16&&edge.y>.21;
 vec2 lean=vec2(noise(tile+3.7),noise(tile.yx*1.9+8.1))-.5;
 return normalize(normal+.011*(alongZ?vec3(0.,lean.y,lean.x):vec3(lean.x,lean.y,0.)));
}
vec3 pane(vec3 p,vec3 normal,vec3 c,vec3 v,vec3 lit,float d){
 bool alongZ=abs(normal.x)>.5,turned=wallDir!=vec2(0.);
 vec2 wall=vec2(turned?dot(p.xz,wallDir):alongZ?p.z:p.x,p.y);
 float block=noise(floor(p.xz*.0125)+c.rg*7.);
 bool curtain=block>.42;
 if(REAL&&c.b>.80&&c.r<.68)curtain=true; // Towers of glass.
 // Street level is one tall glazed bay. Above it the floors repeat.
 bool shop=p.y<4.4&&p.y>-.2;
 if(shop)curtain=true;
 vec2 uv=shop?wall/vec2(3.4,4.4):wall/vec2(curtain?1.62:2.7,3.3);
 vec2 tile=floor(uv),q=fract(uv);
 float width=d*.0016/max(.12,abs(dot(v,normal)));
 float fine=TOWN?0.:1.-smoothstep(.26,1.05,width);
 vec2 frame=shop?vec2(.022,.10):curtain?vec2(.045,.17):vec2(.2,.25);
 vec2 soft=vec2(.012)+width*vec2(.62,.31);
 vec2 open=smoothstep(frame-soft,frame+soft,q)*(1.-smoothstep(1.-frame-soft,1.-frame+soft,q));
 float glass=mix((1.-2.*frame.x)*(1.-2.*frame.y),open.x*open.y,fine);
 float id=noise(tile+floor(p.xz*.015)*79.),id2=noise(tile.yx*1.7+3.1);
 // Wall between the panes: spandrel, slab line and a little weathering.
 vec3 skin=c*c*mix(.95,.72,id2*fine);
 if(!curtain)skin=mix(skin,vec3(.36,.33,.29),.38);
 float slab=(1.-smoothstep(.02,.05+soft.y,abs(q.y-.5)-.44))*fine;
 if(REAL&&!curtain&&!shop){
  // Old Chongqing flats: small wall tiles, rain streaks under the sills, and
  // an air conditioner beside most windows.
  float near_=1.-smoothstep(.010,.05,width);
  vec2 small_=abs(fract(wall/vec2(.24,.075))-.5);
  skin*=1.-.16*near_*max(smoothstep(.44,.49,small_.x),smoothstep(.38,.47,small_.y));
  skin*=.94+.12*noise(floor(wall/vec2(.24,.075)))*near_;
  float streak=noise(vec2(floor(wall.x*5.),tile.y*3.+block*50.));
  skin*=1.-.34*smoothstep(.45,.95,streak)*(1.-smoothstep(.1,.95,q.y))*fine;
  skin*=1.-.22*(1.-smoothstep(3.,14.,p.y))*fb(wall*vec2(.7,.3));
  vec2 m=vec2((q.x-.34-.32*step(.5,id2))*2.7,(q.y-.105)*3.3);
  float unit=step(.30,id)*(1.-smoothstep(.41,.43+soft.x*2.7,abs(m.x)))*(1.-smoothstep(.27,.29+soft.y*3.3,abs(m.y)));
  float drop=step(.30,id)*(1.-smoothstep(.40,.47,abs(m.x-.10)))*(1.-smoothstep(.27,.42,abs(m.y+.09)));
  skin*=1.-.45*drop*fine;
  float r=length((m-vec2(-.11,0.))*vec2(1.,1.04)),fan=1.-smoothstep(.225,.245,r);
  vec3 box_=mix(vec3(.56,.55,.51),vec3(.44,.43,.40),noise(tile*1.3+9.))*(.86+.24*smoothstep(-.27,.27,m.y));
  box_=mix(box_,vec3(.10,.105,.11)+.10*step(.5,fract(r*22.))*near_,fan);
  skin=mix(skin,box_*box_*1.15,unit*fine);
 }
 vec3 wallColor=skin*lit*(1.-.32*slab);
 // Glass: the sky it faces, darkened at steep angles, over a dim interior.
 vec3 r=reflect(v,normal);
 float f=.09+.91*pow(1.-min(1.,abs(dot(v,normal))),4.);
 float up=clamp(r.y*1.6+.16+.10*(id-.5)*fine,0.,1.);
 vec3 air=mix(vec3(.05,.075,.15),mix(vec3(.62,.42,.36),vec3(.66,.80,.93),day),dusk);
 vec3 zenith=mix(vec3(.012,.02,.07),mix(vec3(.17,.14,.30),vec3(.13,.33,.62),day),dusk);
 air=mix(air,vec3(.58,.62,.67)*(.25+.75*light),overcast*.7);
 zenith=mix(zenith,vec3(.44,.48,.54)*(.2+.8*light),overcast*.7);
 vec3 mirror=mix(air,zenith,up);mirror*=mirror;
 // Opposite buildings block the lower part of the reflected sky.
 mirror*=mix(.34,1.,smoothstep(-.02,.24,r.y+p.y*.004));
 mirror+=sunLight()*pow(max(dot(r,sunDir),0.),260.)*3.;
 mirror=mix(mirror,facedBy.rgb*facedBy.rgb,facedBy.a);
 float shade=step(.55,id2)*smoothstep(.62-.4*id,.66-.4*id,q.y);
 vec3 room=vec3(.014,.018,.024)+shade*.10*lit*fine;
 float hours=smoothstep(4.,8.,pc.cycle.x)*(1.-smoothstep(21.,24.,pc.cycle.x));
 float on=smoothstep(.80-.24*hours,.84-.24*hours,id);
 // Hongyadong keeps every window lit.
 bool golden=c.r>.58&&c.b<.19;if(REAL&&golden)on=.55+.45*id;
 vec3 lampTone=mix(vec3(1.,.56,.24),vec3(.72,.86,1.),step(.66,noise(vec2(tile.y,floor(wall.x/21.)))));
 if(golden)lampTone=vec3(1.,.60,.22);
 // Windows finer than a pixel would sparkle. Groups of them, always just
 // coarse enough to see, take over: lit storeys, dark corners, single flats.
 float lit_=on,shine_=.34+.42*id;
 if(REAL&&fine<1.){
  float level=max(0.,log2(width*1.7)),near_=floor(level),share=level-near_;
  vec3 group=vec3(0.);
  for(int k=0;k<2;k++){
   vec2 cell=floor(uv/exp2(near_+float(k)))+vec2(17.,5.)*(near_+float(k))+floor(p.xz*.004);
   float a=noise(cell*1.13+3.),b=noise(cell.yx*1.37+11.);
   group+=vec3(smoothstep(.55,.68,a),b,noise(cell+29.))*(k==0?1.-share:share);
  }
  float far_=1.-fine;
  lit_=mix(on,.13+1.20*group.x,far_);shine_=mix(shine_,.42+.50*group.y,far_);
  if(!golden)lampTone=mix(lampTone,mix(vec3(1.,.60,.29),vec3(.80,.88,1.),smoothstep(.62,.74,group.z)),far_);
  else lit_=max(lit_,.75);
 }
 // Ceiling light falls off towards the sill, furniture breaks the lower half.
 float inside=mix(.62,(.35+.85*q.y)*(1.-.55*step(q.y,.42)*step(.5,noise(floor(uv*vec2(5.,1.)))))*(1.-.6*shade),fine);
 room+=(REAL?lit_:mix(.33,on,fine))*lampTone*inside*(REAL?shine_*(1.+.8*smoothstep(150.,700.,d)):.34+.42*id)*(1.-.9*day*(1.-.5*overcast));
 if(shop){
  float open;
  vec3 inward=vec3(turned?dot(v.xz,wallDir):alongZ?v.z:v.x,v.y,max(.05,abs(dot(v,normal))));
  vec3 inside_=store(wall,inward,floor(noise(floor(p.xz*.004))*64.)+(alongZ?17.:0.),width,open);
  room=vec3(.012)+mix(inside_*inside_*1.35,inside_*.62,.45)*(.95-.60*day*(1.-.5*overcast));
 }
 if(shop&&fine>0.){
  // Every third bay is the entrance: a solid lower panel and a push bar.
  float door=step(mod(tile.x+floor(id2*3.),3.),.5);
  glass*=mix(1.,step(abs(q.x-.5),.30)*step(q.y,.62)*smoothstep(.010,.020,abs(q.x-.5))*step(.14,q.y),door*fine);
 }
 vec3 window=room*(1.-f)+mirror*mix(.22,1.,f)*(curtain?1.:.7);
 if(REAL&&!curtain&&!shop&&fract(id*7.3+block*3.)>.52){
  // Bars in front of the glass, thrown out a little so they shade it.
  float bars=max(1.-smoothstep(.10,.16+width*3.,abs(fract(wall.x/.13)-.5)*.5),step(abs(q.y-.50),.012)+step(abs(q.y-.26),.014))*step(q.y,.51);
  window=mix(window,vec3(.20,.21,.22)*lit*.55,bars*fine*(1.-smoothstep(.03,.12,width)));
 }
 return mix(wallColor,window,glass);
}
// ---- The real city from close by and from the air. Flats have recessed
// balconies, rooms with a depth, a stair core and a slot for the machines;
// offices are glass from floor to floor. Every opening is a small box that the
// line of sight enters, so walls keep their relief from any angle.
// Metres along the wall, up, and into it.
float boxed(vec2 at,vec2 size,float deep,vec3 w,out vec3 hit,out int side){
 vec3 t=vec3(((w.x>0.?size.x:0.)-at.x)/(abs(w.x)<1e-4?1e-4:w.x),((w.y>0.?size.y:0.)-at.y)/(abs(w.y)<1e-4?1e-4:w.y),deep/w.z);
 float s=min(t.x,min(t.y,t.z));side=s==t.z?0:s==t.x?1:w.y>0.?2:3; // Back, flank, ceiling, floor.
 hit=vec3(at,0.)+w*s;return s;
}
float within(float x,float lo,float hi,float soft){return clamp((x-lo)/soft+.5,0.,1.)*clamp((hi-x)/soft+.5,0.,1.);}
vec3 lampColour(float r){return r<.62?mix(vec3(1.,.60,.31),vec3(1.,.76,.50),r*1.6):mix(vec3(.86,.93,1.),vec3(1.,.95,.86),(r-.62)*2.6);}
float hourly(float t,float from,float to){return smoothstep(from-1.,from+1.,t)*(1.-smoothstep(to-1.,to+1.,t));}
// Everything one building has in common.
void kindOf(vec3 c,out float id,out bool office,out float share){
 vec3 k=floor(c*255.+.5);id=noise(vec2(k.r*1.37+k.b*3.1,k.g*2.11+k.b*.7)+4.);
 office=(c.b>.80&&c.r<.68)||mod(k.b,8.)>5.5; // As offices() in RealMesh.h.
 float t=pc.cycle.x;
 share=office?.10+.30*hourly(t,7.5,20.5):.05+.40*hourly(t,18.6,22.8)+.10*hourly(t,6.,8.);
}
// A wall between two balconies, seen edge on: plain.
bool flank_=false;
float bayOf(vec3 c){return mod(floor(c.b*255.+.5),2.)>.5?12.:9.6;}
vec3 plaster(vec3 c,float id){
 // Tiles and render bleached by the sun: cream, grey, brick pink, pale green.
 vec3 warm=id<.2?vec3(.56,.50,.41):id<.38?vec3(.47,.46,.44):id<.52?vec3(.50,.38,.31):id<.64?vec3(.42,.45,.41):vec3(.60,.57,.52);
 return mix(c*c,warm,.62);
}
// Windows from far off. They stay in their rows and columns; what is finer than
// a pixel is averaged over blocks of windows, and evens out with their number.
vec3 rows_(vec2 wall,vec2 px,float share,float salt,vec2 cell){
 float level=max(0.,log2(max(px.x/cell.x,px.y/cell.y)*3.2)),near_=floor(level),mix_=level-near_;vec3 sum=vec3(0.);
 for(int k=0;k<2;k++){
  float n=near_+float(k);vec2 size=cell*exp2(n),q=wall/size,i=floor(q);
  float a=noise(i+vec2(31.,7.)*n+salt),b=noise(i.yx*1.31+5.+salt);
  // One window is on or off; a block of many is nearly the average.
  float even=1.-exp2(-n*.95),on=mix(step(1.-share,a)*(.45+1.1*fract(a*37.)),share*(.45+1.1*a),even);
  // The panes themselves, as sharp as the pixels allow.
  vec2 w=fract(wall/cell)*cell,soft=px*.9+.02;
  float pane_=clamp((w.x-cell.x*.24)/soft.x+.5,0.,1.)*clamp((cell.x*.76-w.x)/soft.x+.5,0.,1.)*clamp((w.y-.95)/soft.y+.5,0.,1.)*clamp((2.45-w.y)/soft.y+.5,0.,1.);
  float whole=.26,seen=1.-smoothstep(.45,1.05,max(px.x/cell.x,px.y/cell.y));
  sum+=on*mix(whole,pane_,seen)*lampColour(mix(b,.10+.42*b,even))*(k==0?1.-mix_:mix_);
 }
 return sum;
}
// What the glass shows of the sky.
vec3 skyGlass(vec3 v,vec3 normal,vec3 p,float tilt,out float f){
 vec3 r=reflect(v,normal);
 f=.07+.93*pow(1.-min(1.,abs(dot(v,normal))),4.);
 float up=clamp(r.y*1.6+.16+tilt,0.,1.);
 vec3 air=mix(vec3(.05,.075,.15),mix(vec3(.62,.42,.36),vec3(.66,.80,.93),day),dusk);
 vec3 zenith=mix(vec3(.012,.02,.07),mix(vec3(.17,.14,.30),vec3(.13,.33,.62),day),dusk);
 air=mix(air,vec3(.58,.62,.67)*(.25+.75*light),overcast*.7);zenith=mix(zenith,vec3(.44,.48,.54)*(.2+.8*light),overcast*.7);
 vec3 m=mix(air,zenith,up);m*=m;m*=mix(.34,1.,smoothstep(-.02,.24,r.y+p.y*.004));
 return m+sunLight()*pow(max(dot(r,sunDir),0.),260.)*3.;
}
// Seen in a mirror, on the water or from far off.
// points 0: broken up by waves, so only the glow of whole patches is left.
vec3 glimpse(vec3 p,vec3 normal,vec3 c,vec3 v,vec3 lit,vec2 px,float points){
 float id,share;bool office;kindOf(c,id,office,share);
 vec2 wall=vec2(dot(p.xz,wallDir),p.y);
 float storey=office?3.9:3.05,line=1.-smoothstep(.35,1.6,px.y),bay=office?9.:bayOf(c);
 float col=fract(wall.x/bay),column=1.-smoothstep(1.2,5.,px.x);
 float f;vec3 m=skyGlass(v,normal,p,0.,f);
 vec3 skin=office?c*c*.5:plaster(c,id);
 if(flank_)return skin*lit*(.72+.10*line*within(fract((wall.y-4.4)/storey),.9,1.1,.1));
 if(!office){
  // Piers, the darker field behind the balconies and the lines of the slabs.
  vec3 second=mix(skin*.62,id<.3?vec3(.30,.15,.11):id<.55?vec3(.26,.27,.29):vec3(.42,.32,.22),.6);
  skin=mix(skin,second,column*.65*within(col,.34,.74,.04+px.x/bay));
  skin*=1.+.22*line*(within(fract((wall.y-4.4)/storey),.90,1.1,.08+px.y/storey)-.12);
 }
 float glass=office?.74:.34+.22*column*(within(col,.36,.70,.05)-.34);
 glass*=1.+line*.45*(within(fract(wall.y/storey),.28,.84,.2)-.6);
 float night_=1.-.9*day*(1.-.5*overcast);
 // The stairs of a block of flats burn all night: a thin line up the wall.
 vec3 stairs=office?vec3(0.):vec3(.80,.95,.84)*.10*within(col,.79,.84,.03+px.x/bay)*(1.-smoothstep(1.5,5.,px.x))*(.5+.5*within(fract((wall.y-4.4)/3.05),.35,.75,.2+px.y));
 vec3 glow=share*vec3(1.,.74,.49)*(office?.10:.085)+vec3(.011,.0095,.009);
 return mix(skin*lit*(office?1.:.90-.20*column*within(col,.36,.70,.05)),m*mix(.20,1.,f)+vec3(.010,.012,.015),glass)+(points>0.?rows_(vec2(wall.x,wall.y-4.4),px,share,id*61.,office?vec2(3.,3.9):vec2(bay/3.,3.05))*(office?1.05:1.35)+stairs*1.5:glow*(2.0+4.6*fb(wall*vec2(.17,.21)+id*30.)))*night_;
}
vec3 tower(vec3 p,vec3 normal,vec3 c,vec3 v,vec3 lit,float d){
 float turn=max(.10,abs(dot(v,normal)));vec2 px=vec2(d*.00125/turn,d*.00125);
 if(TOWN)return glimpse(p,normal,c,v,lit,px,1.);
 float fine=1.-smoothstep(.46,1.05,px.x*.8+px.y*.5);
 vec3 far_=fine<1.?glimpse(p,normal,c,v,lit,px,1.):vec3(0.);
 if(fine<=0.)return far_;
 float id,share;bool office;kindOf(c,id,office,share);
 float along=dot(p.xz,wallDir),high=p.y-4.4;
 vec3 w=vec3(dot(v.xz,wallDir),v.y,turn);
 float night_=1.-.9*day*(1.-.5*overcast),near_=1.-smoothstep(.012,.05,px.x);
 vec3 result;
 if(flank_){
  float y=high-floor(high/3.05)*3.05;vec3 skin=plaster(c,id);skin*=1.-.20*fb(vec2(p.x+p.z,high*.12)*.7);
  skin=mix(skin,skin*1.25,within(y,2.86,3.05,.03+px.y));
  // The side of the parapet, open above it.
  skin*=mix(1.,.46,within(y,1.02,2.86,.04+px.y));
  return mix(far_,skin*lit,fine);
 }
 if(office){
  float storey=3.9,fl=floor(high/storey),y=high-fl*storey,pane_=1.5,i=floor(along/pane_),x=along-i*pane_;
  float zone=noise(vec2(floor(along/9.)*1.7+id*40.,fl*1.3)),r=noise(vec2(i,fl)+id*90.);
  float f;vec3 m=skyGlass(v,normalize(normal+.007*(vec3(wallDir.x,0.,wallDir.y)*(r-.5)+vec3(0.,noise(vec2(fl,i))-.5,0.))),p,.05*(r-.5),f);
  if(facedBy.a>0.)m=mix(m,facedBy.rgb*facedBy.rgb,facedBy.a);
  // Down to the floor, 8 m deep, rows of light under the ceiling.
  vec3 hit;int side;float x9=along-floor(along/9.)*9.;boxed(vec2(x9,y),vec2(9.,3.05),8.,w,hit,side);
  float on=step(1.-share,zone)*(.55+.45*step(.12,r));vec3 tone=lampColour(.55+.45*noise(vec2(id*77.,floor(fl/3.))));
  float rows=within(fract(hit.z/2.4),.35,.60,.05+px.x*.5)*step(.10,fract(hit.x/1.5));
  vec3 inside=side==2?vec3(.16+1.25*rows):side==3?vec3(.13):vec3(.30)*(.55+.45*hit.y/3.05);
  inside*=tone*on*1.0*night_/(1.+.05*hit.z*hit.z*.3);
  // Desks and people break the lower half.
  if(side==0||side==1)inside*=1.-.55*step(hit.y,.55+.9*noise(floor(vec2(hit.x*1.3,fl*7.+id*9.))));
  float blind=step(.62,noise(vec2(i*.5,fl*3.)+id*13.))*step(3.05*(.45+.5*r),y);
  inside=mix(inside+vec3(.012,.015,.018),tone*on*.10*night_+lit*.16,blind);
  vec3 glass=inside*(1.-f)*.85+m*mix(.26,1.,f)*vec3(.86,.96,1.);
  float bar=max(1.-within(x,.03,pane_-.03,.012+px.x),1.-within(y,-.2,3.05,.02+px.y));
  float band=1.-within(y,-.2,3.05,.02+px.y);
  vec3 metal=mix(vec3(.24,.25,.27),c*c,.5)*lit*(.75+.35*smoothstep(3.05,3.9,y))+m*.10;
  result=mix(glass,metal,max(band,bar*mix(.45,1.,near_)));
 }else{
  float storey=3.05,fl=floor(high/storey),y=high-fl*storey,bay=bayOf(c),i=floor(along/bay),x=along-i*bay;
  float odd=mod(i,2.);if(odd>.5)x=bay-x;vec3 to=vec3(odd>.5?-w.x:w.x,w.yz);
  vec3 skin=plaster(c,id),second=mix(skin*.62,id<.3?vec3(.30,.15,.11):id<.55?vec3(.26,.27,.29):vec3(.42,.32,.22),.6);
  // Which opening of the bay this is.
  vec2 lo,hi;int what; // 0 window, 1 balcony, 2 slot, 3 stairs.
  if(x<3.1){what=0;lo=vec2(1.05,.92);hi=vec2(2.75,2.48);}
  else if(x<7.2){what=1;lo=vec2(3.45,.0);hi=vec2(6.95,2.78);}
  else if(x<bay-1.25){what=bay>11.?0:3;lo=vec2(7.55,.92);hi=vec2(min(bay-1.6,9.7),2.48);if(what==3){lo=vec2(7.6,1.0);hi=vec2(8.05,2.2);}}
  else{what=2;lo=vec2(bay-1.15,-.3);hi=vec2(bay-.12,3.2);}
  vec2 unit=vec2(i*4.+float(what)+floor(x/7.2)*2.,fl);
  float r=noise(unit*1.13+id*50.),r2=noise(unit.yx*1.7+id*31.+3.),r3=noise(unit+id*71.+9.);
  // Rain leaves streaks below sills and slabs, the base is grimy.
  float fall_=noise(vec2(floor(along*4.),fl*.5+id*9.));
  vec3 face_=x>3.2&&x<7.2?second:skin;
  face_*=1.-.26*smoothstep(.35,.95,fall_)*(1.-smoothstep(.0,1.2,y))-.18*fb(vec2(along*.16,high*.09)+id*20.);
  face_*=1.-.20*(1.-smoothstep(3.,16.,p.y))*fb(vec2(along,p.y)*vec2(.8,.35));
  if(near_>0.){vec2 t=abs(fract(vec2(along,high)/vec2(.20,.066))-.5);face_*=1.-.13*near_*max(smoothstep(.44,.49,t.x),smoothstep(.38,.47,t.y));}
  // The edge of every slab stands out: light on top, its shade below.
  float slab=within(y,2.86,3.05,.03+px.y);face_=mix(face_,skin*1.10,slab*.8);
  face_*=1.-.36*within(y,2.55,2.86,.10+px.y)*smoothstep(.0,.6,sunDir.y+.35)*(1.-slab);
  vec3 wallLit=face_*lit;
  float open=within(x,lo.x,hi.x,.012+px.x)*within(y,lo.y,hi.y,.012+px.y);
  vec3 tone=lampColour(r2);float lamp_=step(1.-share,r)*night_*(.70+.95*r3);
  vec3 inside=vec3(0.);
  if(open>0.){
   vec2 at=vec2(x,y)-lo,size=hi-lo;vec3 hit;int side;
   if(what==1){
    bool closed=r3>.56; // Many are glazed in by their owners.
    float rail=1.02;vec2 low=vec2(x,y);
    boxed(at,size,1.35,to,hit,side);
    float dim_=.62*exp(-hit.z*.55);
    vec3 in_=(side==2?skin*.80:side==3?vec3(.24):skin*.82)*lit*dim_;
    if(side==0){
     // The door to the living room: glass, curtain, light.
     float door=within(hit.x,.45,2.75,.03+px.x)*step(hit.y,2.35);float drawn=smoothstep(.02,.06,abs(hit.x-1.6)-(1.15*r2));
     vec3 room=mix(vec3(.020,.022,.026)+tone*lamp_*(.42+.30*hit.y/2.4),(tone*lamp_*.30+lit*.16*dim_)*mix(vec3(.9,.8,.66),vec3(.62,.70,.78),r3),drawn);
     in_=mix(in_,room,door);
    }
    in_+=skin*tone*lamp_*.16*(side==2?1.6:1.); // What spills out.
    // Washing on the line.
    if(r2>.38&&near_>0.){float k=floor(x/.42),s=noise(vec2(k,fl)+id*17.);float cloth=step(.42,s)*within(fract(x/.42),.10,.90,.05)*within(y,2.32-.55-.5*s,2.32,.03);
     in_=mix(in_,mix(vec3(.55,.55,.58),vec3(.18+.5*s,.20+.3*fract(s*7.),.28+.4*fract(s*13.)),.7)*lit*.62,cloth*near_);}
    if(closed){
     float f;vec3 m=skyGlass(v,normal,p,.10*(r-.5),f);
     float grid=max(1.-within(fract((x-3.45)/.875),.035,.965,.02+px.x),within(y,1.95,2.01,.02+px.y));
     in_=mix(in_*.8*(1.-f)+m*mix(.20,1.,f),vec3(.34,.35,.36)*lit,grid*mix(.5,1.,near_));
    }
    // Parapet: rendered, or bars one can see through.
    float front=within(y,-1.,rail,.02+px.y);
    if(id>.44&&!closed){
     float bars=mix(.30,max(1.-smoothstep(.018,.026+px.x,abs(fract(x/.13)-.5)*.13),within(y,rail-.06,rail,.01)),near_);
     in_=mix(in_,vec3(.16,.17,.18)*lit,front*bars);in_=mix(in_,wallLit,within(y,-.3,.12,.02+px.y));
    }else in_=mix(in_,skin*(1.02-.10*r3)*lit,front);
    inside=in_;
   }else if(what==2){
    // The slot: pipes down the wall, condensers on their shelves.
    vec3 in_=skin*lit*.40*(.6+.4*smoothstep(0.,1.,y/3.));
    float pipe=within(x-lo.x,.10,.20,.02+px.x)+within(x-lo.x,.27,.33,.02+px.x);in_=mix(in_,vec3(.42,.42,.40)*lit*.7,min(1.,pipe));
    vec2 q=vec2(x-lo.x-.66,y-.62);float box_=step(.25,r)*within(q.x,-.33,.33,.015+px.x)*within(q.y,-.29,.29,.015+px.y);
    float fan=1.-smoothstep(.215,.235,length(q+vec2(.06,0.)));
    vec3 shell=mix(vec3(.55,.54,.50),vec3(.10,.105,.11)+.07*near_*step(.5,fract(length(q+vec2(.06,0.))*24.)),fan)*mix(.8,1.,r2);
    in_=mix(in_,shell*lit*.85,box_);in_=mix(in_,skin*lit*.9,within(y,.22,.32,.02+px.y));
    inside=in_;
   }else{
    // A room behind glass. The wall is 18 cm thick before the pane.
    vec3 reveal;int edge_;boxed(at,size,.16,to,reveal,edge_);
    if(edge_!=0)inside=skin*lit*(edge_==3?.95:edge_==2?.38:.60);
    else{
     float f;vec3 m=skyGlass(v,normal,p,.10*(r-.5),f);
     if(what==3){lamp_=.55*night_;tone=vec3(.80,1.,.86);}
     vec2 g=reveal.xy;boxed(g+vec2(.6,.9),size+vec2(1.2,1.2),3.4,to,hit,side);
     vec3 room=side==2?vec3(1.05):side==3?vec3(.34,.26,.19):mix(vec3(.62,.58,.52),vec3(.44,.52,.56),r3)*(.62+.24*hit.y);
     if(side==0)room*=1.-.45*step(hit.y,1.1+.8*r)*step(abs(hit.x-size.x*.8*r2-.6),.75); // A wardrobe.
     room=room*tone*lamp_*.62+vec3(.010,.012,.015);
     float drawn=step(abs(g.x/size.x-.5),.5)*smoothstep(.0,.02,abs(g.x/size.x-.5)-.5+.62*r2);
     vec3 cloth=mix(vec3(.80,.72,.58),mix(vec3(.62,.36,.30),vec3(.42,.52,.62),step(.5,r3)),step(.55,fract(r3*5.)))*(.86+.14*sin(g.x*46.)*near_);
     room=mix(room,cloth*(tone*lamp_*.36+lit*.15),drawn);
     inside=room*(1.-f)*.9+m*mix(.18,1.,f);
     float frame=max(1.-within(g.x,.05,size.x-.05,.012+px.x),1.-within(g.y,.05,size.y-.05,.012+px.y));
     if(what==0)frame=max(frame,within(g.x,size.x*.5-.03,size.x*.5+.03,.01+px.x));
     inside=mix(inside,mix(vec3(.58,.58,.57),vec3(.20,.17,.15),step(.5,id))*lit*.8,frame*mix(.55,1.,near_));
     if(what==0&&fract(r3*9.)>.58){ // A cage of bars against burglars.
      float bars=mix(.22,max(1.-smoothstep(.010,.018+px.x,abs(fract(g.x/.12)-.5)*.12),1.-smoothstep(.012,.02+px.y,abs(fract(g.y/.52)-.5)*.52)),near_);
      inside=mix(inside,vec3(.30,.30,.29)*lit*.8,bars);
     }
    }
   }
  }else if(what==0){
   // Sill, and now and then a condenser under it.
   wallLit=mix(wallLit,skin*1.18*lit,within(x,lo.x-.08,hi.x+.08,.02+px.x)*within(y,.84,.92,.012+px.y));
   vec2 q=vec2(x-lo.x-.55,y-.42);float box_=step(.52,r2)*within(q.x,-.40,.40,.015+px.x)*within(q.y,-.28,.28,.015+px.y);
   float shade_=step(.52,r2)*within(q.x,-.32,.50,.10+px.x)*within(q.y,-.52,.10,.12+px.y);wallLit*=1.-.42*shade_*(1.-box_);
   float ring=length(q-vec2(-.10,0.)),fan=1.-smoothstep(.215,.235,ring);
   wallLit=mix(wallLit,mix(vec3(.60,.59,.55),vec3(.10,.105,.11)+.07*near_*step(.5,fract(ring*24.)),fan)*mix(.78,1.,r)*lit,box_);
  }
  result=mix(wallLit,inside,open);
 }
 return mix(far_,result,fine);
}
// Inside a tunnel neither sun nor sky counts, only its own strips of light.
bool vault_=false;
vec3 vaultLight(){return vec3(1.,.88,.72)*.62;}
#ifdef RAYS
bool bounce(vec3 start,vec3 dir,uint layer,float near,float far,out vec3 result){
 rayQueryEXT rq;
 rayQueryInitializeEXT(rq,city,gl_RayFlagsOpaqueEXT,layer,start,near,dir,far);
 while(rayQueryProceedEXT(rq)){}
 if(rayQueryGetIntersectionTypeEXT(rq,true)==gl_RayQueryCommittedIntersectionNoneEXT)return false;
 uint index=rayQueryGetIntersectionInstanceCustomIndexEXT(rq,true)+rayQueryGetIntersectionPrimitiveIndexEXT(rq,true)*3u;
 Vertex v=verts[index];float t=rayQueryGetIntersectionTEXT(rq,true);
 vec3 c=vec3(v.color>>16,(v.color>>8)&255u,v.color&255u)/255.;
 float street_=0.;
 if(REAL&&v.kind==36u&&(v.n.x>.5||v.n.z>=3.&&v.n.z<4.))c=v.n.z>=1.?natural(v.n.z,.9,worldAt(start+t*dir).xz):vec3(.185,.250,.135);
 if(REAL&&v.kind==40u)c=natural(v.n.z,inversesqrt(1.+dot(v.n.xy,v.n.xy)),worldAt(start+t*dir).xz);
 if(v.kind==31u||v.kind==36u||v.kind==40u)v.n=vec3(0.,1.,0.);
 if(REAL&&v.kind==35u){street_=v.n.y*1024.-64.;v.n.y=0.;}
 vec3 hitN=v.kind==28u||v.kind==29u||v.kind==30u?vec3(0.):faceforward(v.n,dir,v.n);
 vec3 sunE=sunLight(),lit=vault_?vaultLight():ambientLight(hitN,skyLight(),sunE)+sunE*max(dot(hitN,sunDir),0.);
 if(v.kind==1u||v.kind==35u){
  vec2 kept=wallDir;vec3 at=worldAt(start+t*dir);at.y-=street_;
  bool was=flank_;flank_=v.kind==35u&&length(v.n)<.75;hitN=normalize(hitN);
  wallDir=v.kind==35u?normalize(vec2(v.n.z,-v.n.x)):vec2(0.);
  if(REAL&&v.kind==35u&&at.y>4.4&&!(c.r>.58&&c.b<.19))c=develop(tower(at,hitN,c,dir,lit,t+30.));
  else c=develop(pane(at,hitN,c,dir,lit,t+60.));
  wallDir=kept;flank_=was;
 }
 else if(REAL&&v.kind==37u)c*=.12+.55*(1.-day);
 else if(v.kind==3u||v.kind==26u||(v.kind>=28u&&v.kind<=30u))c*=(vault_&&v.kind==3u?.55:1.)*(v.kind==3u||v.kind==26u?(1.12+.62*(1.-day))/(1.+.009*max(0.,t-20.)):.95+.35*(1.-day));
 else if(v.kind>=20u&&v.kind<=25u){
  float aspect=v.kind>=23u?pc.cycle.w:pc.cycle.z;
  c=sqrt(c*(abs(float((v.kind-20u)%3u)-aspect)<.25?1.30:.05));
 }else if(v.kind==7u||v.kind==5u||v.kind==4u)
  c=develop(c*c*lit+vec3(.03,.045,.065)*(.15+light)*pow(1.-min(abs(dot(dir,hitN)),1.),3.));
 else c=develop(c*c*lit);
 result=mix(c,haze(.2),1.-exp(-(layer==2u?.0004:.004)*t));
 return true;
}
// What the river sees.
bool mirrored(vec3 start,vec3 dir,float far,out vec3 result){
 rayQueryEXT rq;
 rayQueryInitializeEXT(rq,city,gl_RayFlagsOpaqueEXT,REAL?3u:1u,start,.09,dir,far);
 while(rayQueryProceedEXT(rq)){}
 if(rayQueryGetIntersectionTypeEXT(rq,true)==gl_RayQueryCommittedIntersectionNoneEXT)return false;
 Vertex v=verts[rayQueryGetIntersectionInstanceCustomIndexEXT(rq,true)+rayQueryGetIntersectionPrimitiveIndexEXT(rq,true)*3u];
 float t=rayQueryGetIntersectionTEXT(rq,true),base=0.;
 vec3 c=vec3(v.color>>16,(v.color>>8)&255u,v.color&255u)/255.;
 bool lamp=v.kind==3u||v.kind==26u||v.kind==37u||(v.kind>=20u&&v.kind<=30u);
 if(REAL&&v.kind==36u&&(v.n.x>.5||v.n.z>=3.&&v.n.z<4.))c=v.n.z>=1.?natural(v.n.z,.9,worldAt(start+t*dir).xz):vec3(.185,.250,.135);
 if(REAL&&v.kind==40u)c=natural(v.n.z,inversesqrt(1.+dot(v.n.xy,v.n.xy)),worldAt(start+t*dir).xz);
 if(v.kind==31u||v.kind==36u||v.kind==40u)v.n=vec3(0.,1.,0.);
 if(REAL&&v.kind==35u){base=v.n.y*1024.-64.;v.n.y=0.;}
 if(lamp)c*=(.55+.60*(1.-day))/(1.+.004*t);
 else{
  vec3 h=normalize(faceforward(v.n,dir,v.n)),sunE=sunLight(),lit=ambientLight(h,skyLight(),sunE)+sunE*max(dot(h,sunDir),0.);
  if(v.kind==1u||v.kind==35u){
   vec3 at=worldAt(start+t*dir);at.y-=base;flank_=v.kind==35u&&length(v.n)<.75;h=normalize(h);wallDir=v.kind==35u?normalize(vec2(v.n.z,-v.n.x)):abs(h.x)>.5?vec2(0.,1.):vec2(1.,0.);
   if(c.r>.58&&c.b<.19)c=c*c*lit*.5+vec3(1.,.60,.22)*.42*(1.-.9*day)*(.55+.45*step(.4,fract(at.y/3.3)));
   else c=glimpse(at,h,c,dir,lit,vec2(1.,.8)*(.45+t*.0030),0.);
   wallDir=vec2(0.);c=develop(c);
  }else c=develop(c*c*lit);
 }
 result=mix(c,haze(.2),1.-exp(-.0006*t));
 return true;
}
// The sun is a disc, so an edge blurs with its distance from the ground. One
// ray per pixel towards a point of the disc, another every frame.
float shadow(vec3 origin,vec2 disc,float far){
 rayQueryEXT rq;
 vec3 side=normalize(vec3(sunDir.z,0.,-sunDir.x)+vec3(1e-4,0.,0.));
 vec3 to=normalize(sunDir+side*disc.x+cross(sunDir,side)*disc.y);
 rayQueryInitializeEXT(rq,city,gl_RayFlagsTerminateOnFirstHitEXT|gl_RayFlagsOpaqueEXT,1u,origin,.05,to,far);
 while(rayQueryProceedEXT(rq)){}
 return rayQueryGetIntersectionTypeEXT(rq,true)==gl_RayQueryCommittedIntersectionNoneEXT?1.:0.;
}
// The same question answered by the pictures. Four filtered taps, a little more
// than a texel apart, give an edge about as soft as that of the sun itself.
// beyond: only what stands at least so many metres towards the sun counts.
float pictured(vec3 p,vec3 out_,float beyond){
 for(int k=0;k<2;k++){
  if(sunView.centre[k].w<.5)continue;
  float texel=sunView.right[k].w;vec3 q=p+out_*texel*1.6+sunDir*beyond-sunView.centre[k].xyz;
  vec2 at=vec2(dot(q,sunView.right[k].xyz),dot(q,sunView.up[k].xyz));
  if(max(abs(at.x),abs(at.y))>(k==0?.97:.985))continue;
  float z=.5+dot(q,sunView.dir[k].xyz);at=at*.5+.5;float e=.62/float(textureSize(sunMaps,0).x);
  float s=0.;
  for(int i=0;i<4;i++){s+=textureGrad(sunMaps,vec4(at+e*vec2((i&1)==0?-1.:1.,i<2?-1.:1.),sunView.up[k].w,z),vec2(0.),vec2(0.));}
  return s*.25;
 }
 return 1.;
}
// The same for cars and people, from their own small picture.
float movers(vec3 p,vec3 out_){
 if(sunView.centre[2].w<.5)return 1.;
 float texel=sunView.right[2].w;vec3 q=p+out_*texel*1.4-sunView.centre[2].xyz;
 vec2 at=vec2(dot(q,sunView.right[2].xyz),dot(q,sunView.up[2].xyz));
 if(max(abs(at.x),abs(at.y))>.98)return 1.;
 float z=.5+dot(q,sunView.dir[2].xyz);at=at*.25+.25;float e=.6/float(textureSize(sunMaps,0).x),s=0.;
 for(int i=0;i<4;i++)s+=textureGrad(sunMaps,vec4(at+e*vec2((i&1)==0?-1.:1.,i<2?-1.:1.),sunView.up[2].w,z),vec2(0.),vec2(0.));
 return s*.25;
}
// The sky is a function of direction alone. A ray that leaves the traced scene
// often points at sky already integrated for this frame at native resolution.
// Accept it only when all four texels are sky and none is clipped. Otherwise
// the caller evaluates the full integral.
bool skyOnScreen(vec3 ray,out vec3 color){
 color=vec3(0.);
 if(pc.base.y<.95)return false;
 float s=sin(pc.eye.w),c=cos(pc.eye.w);
 float forward=dot(ray.xz,vec2(s,c));
 if(forward<.05)return false;
 vec2 q=vec2(dot(ray.xz,vec2(c,-s))/pc.lens.y,-ray.y)*(pc.lens.x/forward);
 q.y-=.154+pc.lens.w;
 vec2 at=.5+.5*q,edge=1./vec2(textureSize(visibleSky,0));
 if(any(lessThan(at,edge))||any(greaterThan(at,1.-edge)))return false;
 vec4 tap=textureLod(visibleSky,at,0.);
 color=tap.rgb;
 return tap.a>.9642&&max(tap.r,max(tap.g,tap.b))<.998;
}
#endif
// A glazed turntable under banks of diffused strip lights. The mirrored
// duplicate is drawn with reflected normals in the same pass as the car.
vec3 panelLight(vec3 r){
 float up=smoothstep(-.35,.75,r.y);
 vec3 base=mix(vec3(.027,.038,.058),vec3(.22,.29,.39),up);
 vec3 w=abs(r);
 float strip=1.-smoothstep(.03,.063,abs(w.y-.37));
 float window=1.-smoothstep(.185,.255,abs(w.z-.52));
 float top=1.-smoothstep(.078,.108,abs(w.x-.42));
 base+=vec3(.83,.94,1.)*(strip*.94+window*.51)*smoothstep(-.03,.23,r.y);
 base+=vec3(.9,.92,1.)*top*smoothstep(.46,.69,r.y)*1.46;
 base+=vec3(.23,.60,.77)*pow(max(0.,dot(r,normalize(vec3(.44,.13,.81)))),25.);
 base+=vec3(1.,.73,.48)*pow(max(0.,dot(r,normalize(vec3(-.92,.25,-.17)))),25.);
 return base;
}
vec3 galleryFloor(vec3 p){
 float r=length(p.xz);
 vec3 c=mix(vec3(.227,.273,.314),vec3(.051,.069,.11),smoothstep(2.5,10.,r));
 c+=vec3(.13,.18,.21)*exp(-abs(r-3.61)*2.);
 c+=vec3(.423,.685,.727)*(1.-smoothstep(.01,.027+.001*r,abs(r-3.67)));
 c*=1.-.63*exp(-abs(r-3.57)*72.);
 c*=1.-.18*exp(-abs(r-4.51)*37.);
 vec2 foot=max(abs(p.xz)-vec2(.74,1.88),0.);
 c*=1.-.83*exp(-dot(foot,foot)*3.8);
 c+=.010*noise(floor(p.xz*226.));
 return c;
}
// Preserve body creases on white paint before the 8-bit target and bloom.
vec3 paintHighlight(vec3 rgb){
 float peak=max(rgb.r,max(rgb.g,rgb.b));
 float excess=max(peak-.58,0.);
 return peak<=.58?rgb:rgb*((.58+excess/(1.+3.12*excess))/peak);
}
vec3 studio(vec3 v,vec3 h,vec3 tint,vec3 at,uint kind){
 vec3 N=faceforward(normalize(h),v,normalize(h));
 vec3 r=reflect(v,N);
 float f=pow(1.-max(0.,dot(-v,N)),3.);
 vec3 key=normalize(vec3(-.52,1.,-.54));
 float diffuse=.54+.41*max(.0,N.y)+.19*max(.0,dot(key,N));
 vec3 env=panelLight(r);
 vec3 coat=tint*diffuse;
 if(kind==7u){
  coat=tint*(.47+.56*max(.0,N.y)+.24*max(.0,dot(key,N)));
  coat+=env*(.09+.40*f)+.13*tint*env;
  coat+=vec3(.21,.4,.54)*smoothstep(.68,1.,f);
  coat+=vec3(.69,.76,.93)*pow(max(0.,dot(key,r)),70.);
 }else if(kind==5u){
  coat=tint*.5+env*(.28+.49*f);
 }else if(kind==3u){
  return tint*1.32;
 }else if(kind==8u){
  vec2 q=abs(fract(vec2(at.x+at.z,at.y)*36.)-.5);
  coat*=.48+.7*step(.34,max(q.x,q.y));
 }else if(kind==4u){
  coat+=env*(.035+.14*f)*smoothstep(.04,.52,tint.g);
 }
 coat*=.69+.31*smoothstep(.025,.34,at.y);
 return kind==7u?paintHighlight(coat):coat/(1.+.24*max(vec3(0.),coat-.76));
}
void main(){
 mat=material;
#ifdef WATER_ONLY
 mat=12u;
#endif
#ifdef WALL_ONLY
 mat=35u;
#endif
 light=pc.climate.x;
 rain=mod(pc.climate.y,256.)/255.;soak=mod(floor(pc.climate.y/256.),256.)/255.;fill=floor(pc.climate.y/65536.)/255.;
 dusk=smoothstep(0.,.36,light);day=smoothstep(.39,.91,light);
 sunDir=pc.sunlight.xyz;
 keyPower=abs(pc.sunlight.w);
 overcast=pc.cycle.y;
 evening=smoothstep(10.,16.,pc.cycle.x);
#ifdef AIR_READ
 if(AIR_THERE){trueSun=cloudView.air[0].xyz;sunY=trueSun.y;night=cloudView.air[0].w;now_airSide=AIR_AT(1);now_airWarm=AIR_AT(2);now_airDome=AIR_AT(3);now_airBeam=AIR_AT(4);}else
#endif
 readAir();
#ifdef EFFECT_PROBE
 {
 // Separate 64x64 diagnostic target. Never sample or modify the displayed image.
 vec2 uv=gl_FragCoord.xy/64.;
 vec3 heading=vec3(sin(pc.eye.w),0.,cos(pc.eye.w));
 vec3 side=vec3(heading.z,0.,-heading.x);
 vec3 dir=normalize(heading+side*(uv.x-.5)*1.4+vec3(0.,.08+.52*uv.y,0.));
 int effect=int(pc.params.w);
 if(effect==0)frag=vec4(sky(dir),1.);
 else if(effect==1)frag=vec4(vec3(shafts(eyeKm(),dir,min(10.,(floorKm-eyeKm().y)/dir.y),.5)),1.);
#ifdef RAYS
 else{
  vec3 origin=vec3(pc.eye.x,.03,pc.eye.z)+heading*(5.+uv.y*64.)+side*((uv.x-.5)*20.);
  vec3 hit;
  if(effect==2){
   bool found=bounce(origin,dir,1u,.045,280.,hit);
   frag=vec4(found?hit:vec3(0.),1.);
  }else frag=vec4(vec3(shadow(origin,vec2(0.),186.)),1.);
 }
#endif
 return;
 }
#endif
#ifdef CLOUD_MARCH
 {
  skyPixel=gl_FragCoord.xy;
  vec2 at=skyPixel/vec2(3072.,768.); // CloudPass::width, height
  float azimuth=(at.x-.5)*6.2831853,y=domeFloor+at.y*at.y*(1.-domeFloor);
  float flat_=sqrt(max(0.,1.-y*y));
  sky(vec3(sin(azimuth)*flat_,y,cos(azimuth)*flat_));
  frag=marched;return;
 }
#endif
 vec3 v=pos-pc.eye.xyz;float d=length(v);v=normalize(v);
 const int part=PARTS?int(-pc.params.x+.5):0;
 if(PARTS&&leftOut(part,d)){frag=vec4(.2,.2,.2,1.);return;}
 // The real city reaches to the horizon; the river valley keeps some mist.
 const bool wide=REAL;
#ifndef RAYS
 // Garage and the full-screen sky draw always use the non-ray pipeline.
#ifndef CITY_ONLY
#ifdef SKY_ONLY
 {
#else
 if(mat==99u){
#endif
  vec2 q=pos.xy;
  vec3 dir=normalize(vec3(q.x*pc.lens.y/pc.lens.x,-(q.y+.154+pc.lens.w)/pc.lens.x,1.));
  float a=pc.eye.w;dir.xz=mat2(cos(a),-sin(a),sin(a),cos(a))*dir.xz;
#ifdef CLOUD_ABOVE
  frag=cloudVeil(dir,1e4,14.,.3);return;
#endif
#ifndef SKY_ONLY
  if(pc.cycle.y<0.){
   float t=-pc.eye.y/min(-.00001,dir.y);
   vec3 floorP=pc.eye.xyz+dir*t;
   vec3 wall=mix(vec3(.137,.211,.273),vec3(.024,.04,.071),smoothstep(-.04,.32,dir.y));
   wall+=vec3(.061,.097,.127)*exp(-abs(dir.y)*12.);
   wall+=vec3(.07,.24,.26)*exp(-abs(dir.y+.012)*240.);
   frag=vec4(mix(galleryFloor(floorP),wall,smoothstep(10.,27.,t)),1.);return;
  }
#endif
  frag=vec4(skySeen(dir),246./255.);return;
 }
 if(pc.cycle.y<0.){
  if(mat>=100u){
   vec3 p=pc.eye.xyz+v*(-pc.eye.y/min(v.y,-.0001));
   vec3 c=studio(v,n,col,vec3(pos.x,abs(pos.y),pos.z),mat-100u);
   frag=vec4(mix(galleryFloor(p),c,.25*exp(pos.y*1.78)),1.);
  }else frag=vec4(studio(v,n,col,pos,mat),1.);
  return;
 }
#endif
#endif
 vec3 world=worldAt(pos);
 vec2 dir=vec2(sin(pc.climate.z),cos(pc.climate.z));
 vec2 rel=pos.xz-pc.action.xy;
 vec2 car=vec2(dot(rel,vec2(dir.y,-dir.x)),dot(rel,dir)),under_=car;
 // Another level of the real city: nothing of the car reaches it.
 bool real=REAL&&(LAND||mat==31u||mat==35u||mat==36u||mat==40u);
 const bool ridge=REAL&&mat==40u;const float code=REAL&&(LAND||mat==36u||ridge)?n.z:0.;
 float base_=0.;
 if(REAL&&mat==35u){base_=n.y*1024.-64.;flank_=length(n.xz)<.75;wallDir=normalize(vec2(n.z,-n.x));world.y-=base_;}
 if(mat==36u||ridge)world.y=.1;if(ridge)mat=0u;
 if(real&&abs(pos.y-pc.climate.w)>4.+.06*length(rel))car=vec2(900.);
 float fog=1.-exp(-(mix(.0024,.00125,day)+.0011*overcast+.0026*rain)*(wide?.22:1.)*d);
 float sun=pow(max(dot(v,sunDir),0.),24.)*(1.-overcast*.8)*keyPower;
#if defined(ROAD_ONLY)
 const bool road=true;
#elif defined(SOLID_ONLY) || defined(WATER_ONLY) || defined(CITY_ONLY)
 const bool road=false;
#else
 bool road=mat==2u||mat==10u||mat==11u||mat==31u;
#endif
 if(mat==35u)mat=1u;
 if(mat==38u)mat=0u; // On a roof.
 // Metres of ground under one pixel. A pattern finer than that is only its average: not worked out.
 const float cover_=d*.0011/max(.12,-v.y);const bool coarse=cover_>3.,rougher=cover_>1.;
 vec3 tint_=col,sand_=col;float shore_=0.; // The bank of a river, 0 to 1.
 if(REAL&&mat==36u){
  // Turf, gravel at the water's edge, and stone where people walk.
  mat=0u;float rough_=coarse?.5:fb(world.xz*.42+pos.y*vec2(.37,.29)),fine_=rougher?.5:fb(world.xz*2.3+pos.y*1.9),edge=n.x+.55*(rough_-.5)+.22*(fine_-.5);
  tint_=mix(col*(.92+.16*fb(world.xz*.09)),vec3(.185,.250,.135)*(.72+.6*fb(world.xz*.035)),smoothstep(.36,.52,edge));
  if(n.y>.01){
   // The bank: sand and stones between the grass, dark and wet at the waterline.
   float bank=n.y+.30*(rough_-.5)+.16*(fine_-.5);
   shore_=smoothstep(.34,.60,bank);
   sand_=mix(vec3(.31,.29,.24),vec3(.45,.42,.36),fine_)*(.78+.34*rough_)*mix(1.,.52,smoothstep(.66,.90,bank));
   tint_=mix(tint_,sand_,shore_);
  }
  // From high up the ground is the same patchwork as the land around it.
  float high=smoothstep(300.,1600.,pc.eye.y-pos.y);
  if(high>0.&&code<1.)tint_=mix(tint_,natural(6.01+.9*(1.-smoothstep(.36,.52,edge)),1.,world.xz),high);
 }
 // Beyond the end of the fog ramp the entire material term has zero
 // weight. Keep the original reflection mask and every in-range ray.
 // In the real city the eye may be 300 m up; what counts is its height over the street.
 float aux=.36+.56*min(1.,(REAL?3.2:pc.eye.y)*pc.lens.x*gl_FragCoord.w);
 // How high the eye stands above what it looks at. From up there one looks
 // across the haze, which lies on the ground, instead of along it.
 float lift=REAL?smoothstep(300.,1600.,pc.eye.y-pos.y):0.;
 if(d>=(wide?6200.:862.)&&d>=pc.params.y&&code<1.&&lift<=0.){
  vec3 air=haze(sun*.81)*(1.-.13*day)+vec3(.26,.104,.051)*sun*(1.-exp(-d*.025))*dusk;
  float over=part==7?0.:aloftShare();if(over>0.)air=mix(air,cloudsOver(air,v,d*.001,14.),over);
  frag=vec4(air,road?1.:aux);
  return;
 }
 vec3 N=road||mat==12u?vec3(0,1,0):REAL&&mat==37u?normalize(cross(dFdx(pos),dFdy(pos))):normalize(real&&mat==1u?vec3(n.x,0.,n.z):n);
 const bool soil=REAL&&(LAND||material==36u||ridge);
 if(soil){N=normalize(cross(dFdx(pos),dFdy(pos)));N*=N.y<0.?-1.:1.;}
 // Streets that climb: the true slope of the asphalt.
 const bool sloped=road&&real;vault_=sloped&&n.z>900.;const float laid=n.z-(vault_?1000.:0.);
 if(sloped){N=normalize(cross(dFdx(pos),dFdy(pos)));N*=N.y<0.?-1.:1.;}
 // Open country, up to the edge of what people have paved.
 float open_=0.;
 if(code>=1.){
  if(ridge)N=code>=7.?vec3(0.,1.,0.):normalize(vec3(-n.x,1.,-n.y));
  float edge=n.x,kind=floor(code);if(!coarse&&!ridge)edge+=.55*(fb(world.xz*.42)-.5);if(!rougher&&!ridge)edge+=.22*(fb(world.xz*2.3)-.5);
  open_=ridge?1.:smoothstep(.36,.52,edge);if(!ridge)open_*=1.-shore_;
  tint_=mix(tint_,natural(code,N.y,world.xz),open_);
  if(kind==3.){float lies=smoothstep(.34,.60,.5*fb(world.xz*.19)+.5*fb(world.xz*.9)+.12);tint_=mix(tint_,vec3(.62,.655,.71),lies*(1.-open_));open_=max(open_,lies);
   // Where the river is frozen: blue ice, swept bare in long streaks.
   if(!ridge&&n.y>.5){float bare=smoothstep(.38,.60,fb(world.xz*vec2(.021,.043))*.6+fb(world.xz*.17)*.4);tint_=mix(vec3(.62,.655,.71),mix(vec3(.30,.41,.49),vec3(.42,.52,.58),fb(world.xz*.9)),bare);open_=1.;}}
  float near_=1.-smoothstep(25.,110.,d);
  if(kind<1.5&&near_>0.){
   // Ripples across the wind, bent by the shape of the dune.
   vec2 q=world.xz+3.*vec2(fb(world.xz*.11),fb(world.xz*.13+4.));float s=sin(dot(q,vec2(5.1,1.7)))*.5+sin(dot(q,vec2(9.3,4.1)))*.22;
   N=normalize(N+near_*open_*.16*s*vec3(.95,0.,.31));
  }else if(!ridge&&near_>0.&&kind!=1.){vec2 g=slope(world.xz*1.7)*.10+slope(world.xz*6.1)*.05;N=normalize(N+near_*open_*vec3(-g.x,0.,-g.y));}
 }
#ifdef LAND_ONLY
 mat=0u; // From here on the compiler knows, and leaves out the rest.
#endif
 const float lies_=d*.0011/max(.12,abs(dot(v,N))); // As cover_, on a slope too.
 vec3 c=tint_,ray=reflect(v,N);
 float highlight=max(dot(sunDir,N),0.);
#if !defined(ROAD_ONLY)
 // Bodywork is lit with smoothed normals but traced as flat faces. Fade the
 // sun out before the face itself turns away, or it shades itself in specks.
 vec3 face=normalize(cross(dFdx(pos),dFdy(pos)));face=faceforward(face,v,face);
 if(mat==7u||mat==4u||mat==5u)highlight*=smoothstep(.02,.17,dot(face,sunDir));
#else
 const vec3 face=vec3(0.,1.,0.);
#endif
 float cloudSun=1.;
 float roadVisibility=1.;
 const bool sunlit=dusk>.01&&keyPower>.01&&mat!=3u&&mat<20u;
 // Ground already under cloud gets no direct light, so a building shadow there
 // changes nothing. Look the cloud up first and trace only what can show.
 if(CACHED_LIGHT&&sunlit){
  cloudSun=throughClouds(world*.001);
 }
#ifdef RAYS
 // Finish the shadow query before the reflection query. Keep road visibility
 // separate: it affects only the road key, not the common dusk multiplier.
 // Street lamps drown the moon, so its shadows are neither seen nor traced in
 // town. Outside they are traced nearby and fade out with distance.
 float moonlit=1.;
 if(pc.sunlight.w<0.){
  moonlit=(1.-fract(pc.base.y)/.9)*(1.-smoothstep(60.,95.,d));
  if(road)roadVisibility=1.-fract(pc.base.y)/.9;else highlight*=1.-fract(pc.base.y)/.9;
 }
 // Under a closed cloud deck a tenth of the sun is left, without an edge that
 // anyone could see. Nearby shadows fade out with it and are not traced.
 const float edged=1.-smoothstep(.90,.985,overcast);
 bool mapped=SUNMAP&&sunView.centre[1].w>.5;
 if(edged>0.&&moonlit>.01&&pc.params.x>.5&&d<(mapped?760.:pc.params.y)&&cloudSun>.003&&(road||(highlight>.0&&mat<20u&&mat!=3u))){
  // Interleaved noise over the disc. Two opposite samples close by, where the
  // eye would catch the grain.
  vec3 from=pos+(mat==7u||mat==4u?face*.06:N*(road?.03:.034));
  float seed=fract(52.982919*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))+.3819*mod(floor(pc.lens.z*60.),8.)));
  float turn=6.2831853*seed,wide=.0026*sqrt(fract(seed*7.31+.21));
  vec2 disc_=wide*vec2(cos(turn),sin(turn));
  // With the pictures: around the car a ray looks for what is close and the
  // picture for the towers behind it. Further away the pictures answer alone.
  bool close_=!mapped||d<17.+6.*seed;float direct=1.;
  if(close_){
   float far=mapped?62.:186.;
   direct=shadow(from,disc_,far);
   if(d<11.)direct=.5*(direct+shadow(from,-disc_.yx*vec2(1.,-1.),far));
  }
  if(mapped){
   direct=min(direct,mix(pictured(pos,N,close_?60.:0.),1.,smoothstep(600.,750.,d)));
   if(!close_&&d<150.)direct=min(direct,movers(pos,N));
  }
  direct=mix(1.,direct,edged*(pc.sunlight.w<0.?min(1.,moonlit*1.2):1.));
  if(road)roadVisibility*=direct;
  else{highlight*=direct;cloudSun*=direct;}
 }
#endif
 if(CACHED_LIGHT){
  if(sunlit)highlight*=cloudSun;
 }else if(cloudSun>0.&&sunlit){
  cloudSun=throughClouds(world*.001);
  highlight*=cloudSun;
 }
 float lamps=1.-.82*day*(1.-.53*overcast);
 // The offscreen attachment is opaque. Pack a projected height term in
 // alpha for the reflection pass. 1 is reserved for sky and exclusions.
 // Resolve each reflection once. Share one inlined ray traversal and one sky
 // integrator across road, bodywork and water. Keep every material's origin bias.
#if defined(ROAD_ONLY) || defined(SOLID_ONLY) || defined(CITY_ONLY)
 const bool paint=false,water=false,sea=false;
#elif defined(WATER_ONLY)
 const bool paint=false,water=true;bool sea=wide||pos.y<-.0245;
#else
 bool paint=mat==4u||mat==5u||mat==7u;
 bool water=mat==12u;
 // Open water has waves. Paddies and canals between the streets lie still.
 bool sea=water&&(wide||pos.y<-.0245);
#endif
 float wet=0.,grain=0.,chop=0.,pool=0.,bend=0.,damp=0.;vec3 drip=vec3(0.);
 if(road){
  // Standing water collects in broad shallow dips. Rain joins them up.
  // The level sinks as it dries: puddles shrink into the deepest dips and
  // along the kerb. Wetness.h has the same relief for the wheels.
  float across=mat==11u?0.:sloped?max(0.,abs(n.x)-mod(n.z,100.)+10.):abs(n.x),row=abs(mod(across,4.5)-2.25);
  float rut=mat==11u?0.:1.-smoothstep(.16,.52,abs(row-.80));
  float gutter=smoothstep(7.6,9.8,across);
  wet=.62*fb(world.xz*.137)+.38*fb(world.xz*vec2(.83,.61));
  float night=1.-day,shore=1.10-.86*fill,relief=wet+.17*gutter+.035*rut;
  pool=smoothstep(shore,shore+.12,relief);
  // The film dries from the crests. A dark rim stays around every puddle.
  damp=max(dampness(world.xz,rut,gutter),smoothstep(shore-.10,shore+.01,relief+.05*(fb(world.xz*2.6)-.5))*smoothstep(0.,.06,fill));
  if(vault_){pool=0.;damp=.55;}
  float close=1.-smoothstep(26.,90.,d);
  grain=close>0.?mix(.5,noise(floor(world.xz*58.)),close):.5;
  // Coarse aggregate scatters the mirror image, a water film settles it.
  float rough=vault_?.004:mix(mix(.024,.013,damp),.0035+.004*rain,pool);
  // In the dark they cannot be made out beyond a few car lengths.
  float seen=mix(19.,34.,day);
  if(rain>.01&&d<seen&&damp>.2&&!vault_){
   drip=rings(world.xz,pc.lens.z,normalize(v.xz))*(1.-smoothstep(seen*.5,seen,d));
   // Tilt the water surface itself. Near the horizon this moves the mirror
   // image up and down much more than sideways, as on a real street.
   ray=reflect(v,normalize(vec3(-.15*max(pool,.45*damp)*drip.x,1.,-.15*max(pool,.45*damp)*drip.y)));
   ray.y=max(ray.y,.004);
  }
  ray.xz+=rough*(vec2(grain,noise(floor(world.zx*58.)+7.))-.5)*close;
  ray.y+=.9*rough*(fb(world.xz*vec2(2.1,5.3))-.5);
  ray.y=max(ray.y,.004);
  if(sloped){
   // Everything above was written for level ground. Tilt it with the street.
   vec3 level=reflect(v,vec3(0.,1.,0.));
   ray=reflect(v,N)+(ray-level);ray+=N*max(0.,.006-dot(ray,N));
  }
  ray=normalize(ray);
  // Dry asphalt seen from above mirrors under 3% in daylight. Fade that part
  // to the average sky and save its ray for the wet and glancing road.
  bend=(1.-smoothstep(.0,.02,pool))*(1.-smoothstep(.02,.30,damp))*day*smoothstep(.0,.05,abs(dot(v,N))-.12);
 }else if(paint){
  N=faceforward(N,v,N);
  // Smoothed normals can aim the mirror ray into the flat face behind them.
  ray=reflect(v,N);ray=normalize(ray+face*max(0.,.06-dot(ray,face)));
  bend=smoothstep(.010,.055,length(fwidth(ray)));
 }else if(water){
  vec2 uv=world.xz*vec2(.53,1.63);
  if(sea){
   // Swell, wind waves and ripples, each fading once it is finer than a pixel.
   float px=d*.0011/max(.05,-v.y),t=pc.lens.z;vec2 q=world.xz,g=vec2(0.);
   // The slope of value noise is nought along the lines of its lattice, which
   // showed as squares on the water. Bent lines turned every which way do not,
   // and the swell is a few plain waves, which have no lattice at all.
   vec2 w=q+2.3*sin(q.yx*vec2(.171,.143)+t*vec2(.13,-.11))+.55*sin(q.yx*vec2(.83,.97)+vec2(1.3,4.1));
   vec3 s=cos(vec3(dot(w,vec2(.47,.21)),dot(w,vec2(-.19,.63)),dot(w,vec2(.58,-.44)))+t*vec3(.83,.97,1.07));
   g+=(vec2(.9,.4)*s.x+vec2(-.3,.95)*s.y+vec2(.8,-.6)*s.z)*.019*exp(-px*.05);
   if(px<30.)g+=.075*slope(mat2(.8,-.6,.6,.8)*w/4.1+vec2(-t*.23,t*.29))*exp(-px*.17);
   if(px<9.)g+=.095*slope(mat2(.36,.93,-.93,.36)*w/1.37+vec2(t*.61,t*.45))*exp(-px*.6);
   if(px<2.7)g+=.090*slope(mat2(.91,.41,-.41,.91)*w/.41+vec2(-t*1.2,t*.9))*exp(-px*2.);
   // Gusts roughen some patches and leave others calm.
   g*=.45+.9*fb(mat2(.77,.64,-.64,.77)*(w+5.*s.xy)/47.+t*.02);
   N=normalize(vec3(-g.x,1.,-g.y));chop=(g.x+g.y)*2.2;
   ray=reflect(v,N);ray.y=abs(ray.y)+.012;ray=normalize(ray);
  }else{
   chop=(fb(uv+pc.lens.z*.59)+.58*fb(uv*2.87-pc.lens.z*.89)-.79)*exp(-d*.012);
   ray=normalize(ray+vec3(chop*.1,chop*.21,chop*.077));
  }
 }
#ifdef RAYS
 if(THRIFT){
  float still=(1.-smoothstep(.0,.02,pool))*(1.-smoothstep(.02,.30,damp))*day;
  if(road)bend=max(bend,still*smoothstep(16.,30.,d));else if(paint)bend=max(bend,smoothstep(36.,60.,d));
 }
#endif
 vec3 reflected=vec3(0.);
 bool traced=false;
#ifdef REFLECTION_CONTROL
 // Diagnostic replay only. Keep the direct shadow query and the normal
 // material work, including road microstructure and the reflected mask.
 traced=(road||paint||water)&&pc.params.x>.5&&d<(water&&wide?3600.:pc.params.y);
#else
 bool needSky=water||(paint&&d<18.);
#ifdef RAYS
 if((road||paint||water)&&pc.params.x>.5&&d<(water&&wide?3600.:pc.params.y)){
  traced=true;
  if(bend>=1.)needSky=false;
  else {
   vec3 from=pos+N*(road?.029:paint?.041:.08);
#ifdef WATER_ONLY
   // The waves blur whatever stands on the banks. One ray through both layers,
   // and light instead of windows where it lands.
   needSky=ray.y>.85||!mirrored(from,ray,wide?3600.:280.,reflected);
   if(!needSky){
    // Ripples finer than a sample show the sky and the bank at once.
    float mixed=.62*smoothstep(.004,.14,d*.0011/max(.05,-v.y));
    vec3 open=haze(.16);reflected=mix(reflected,open*(.72+.28*day),mixed*mix(.55,1.,day));
   }
#else
   needSky=!bounce(from,ray,1u,.045,280.,reflected);
   // Across the river: the towers beyond the streets around the car.
   if(needSky&&wide&&!paint&&ray.y<.75&&(water||ray.y>.012))needSky=!bounce(from,ray,2u,water?260.:640.,6200.,reflected);
#endif
  }
 }
#endif
#ifdef RAYS
 if(needSky&&skyOnScreen(ray,reflected))needSky=false;
#endif
 if(needSky)reflected=sky(ray);
#endif
 // Every branch fills reflectance, mirror-like light and own emission. The
 // common part below supplies the light once.
 const float night=1.-day,close=1.-smoothstep(40.,130.,d);
 vec3 alb=c*c,spec=vec3(0.),emit=vec3(0.),extra=vec3(0.);
 vec3 sunE=sunLight(),up=skyLight();
 float ao=1.,facing=road?max(dot(sunDir,N),0.)*cloudSun*roadVisibility:highlight;
 // Street lighting and the glow of the city, only noticeable after dark.
 const float cityGlow=(wide?.085:.022+.055*fract(pc.base.y)/.9)*lamps;
 extra+=(wide?vec3(1.,.80,.60)*(.62+.38*N.y):vec3(.92,.84,.90))*cityGlow;
 const float street=(wide?2.3:1.)*fract(pc.base.y)/.9*lamps*(1.-(wide?.72*smoothstep(420.,900.,d):smoothstep(160.,320.,d)));
 // Lamp light on whatever stands beside the road: from above, warm, fading
 // above the lantern. Cars pass one pool of light after another.
 // The flat roof of a house, far above the street lamps.
 bool loft=REAL&&!LAND&&material==38u,crown=loft&&N.y>.99;
 if(!road&&street>0.&&(mat<20u||mat>30u)&&mat!=3u){
  float along=soil||water?11.:abs(mod(world.z+world.x,31.25)-15.625);
  float below=wide&&!real?.9:1.-smoothstep(7.2,9.,world.y);
  extra+=(REAL?vec3(1.,.82,.63):vec3(1.,.71,.45))*street*((water||loft?0.:soil?1.1-.85*smoothstep(.1,.9,n.x):1.)*below*(.42+.58*max(N.y,0.))*(.24+.95/(1.+.028*along*along))+.05*exp(-max(0.,world.y-8.)*.07));
 }
 if(road){
  float x=n.x,z=n.y;
  float mask=(mat==11u?0.:1.)*(1.-smoothstep(150.,330.,d));
  float blur=.012+.00055*d;
  float dash=(1.-smoothstep(.060,.066+blur,abs(abs(x)-4.5)))*(1.-smoothstep(4.-blur,4.+blur,mod(z+1.,9.)));
  float border=1.-smoothstep(.075,.082+blur,abs(abs(x)-9.45));
  float center=1.-smoothstep(.042,.050+blur,abs(abs(x)-.147));
 bool urban=mat==11u?col.r>.138:n.z<0.;
  if(sloped){
   // Lanes of about 3.4 m over whatever width the street has.
   float form=laid,plain=step(200.,form);form-=200.*plain;float single=step(100.,form);form-=100.*single;
   float lanes=max(1.,floor(form*(1.+single)/4.2+.35)),wide=form*(1.+single)/lanes,at=single>.5?x+form:abs(x);
   float line=abs(mod(at+.5*wide,wide)-.5*wide),inner=step(.6*wide,at)*step(at,wide*lanes-.6*wide);
   dash=(1.-smoothstep(.060,.066+blur,line))*(1.-smoothstep(4.-blur,4.+blur,mod(z+1.,9.)))*inner*(1.-plain);
   border=(1.-smoothstep(.065,.072+blur,abs(abs(x)-form+.28)))*(1.-plain);
   center=single>.5?0.:(lanes>1.5?center:(1.-smoothstep(.060,.066+blur,abs(x)))*(1.-smoothstep(3.-blur,3.+blur,mod(z,7.))))*(1.-plain);
  }
  // Aggregate, the paler polished wheel paths and the oil line between them.
  float lane=abs(mod(abs(x),4.5)-2.25);
  float path=1.-smoothstep(.16,.52,abs(lane-.80));
  float oil=1.-smoothstep(.05,.55,lane);
  float broad=fb(world.xz*vec2(.21,.043)+9.);
  float tone=.232+.060*(broad-.5)+.018*path-.024*oil+.050*(grain-.5)*close;
  // Rectangular repairs with a bitumen seam, and hairline cracks.
  vec2 slab=vec2(x/4.5+3.,z/11.);vec2 cell=floor(slab),e=abs(fract(slab)-.5);
  float patched=step(.90,noise(cell+floor(world.xz*.008)*17.))*mask;
  float seam=patched*max(smoothstep(.478,.490,e.x),smoothstep(.489,.495,e.y));
  tone=mix(tone,tone*.83,patched*.75);
  // Only worked out where there can be any: three quarters of the road have none.
  float crack=d<34.?smoothstep(.62,.80,fb(world.xz*.083+31.))*(1.-smoothstep(10.,34.,d)):0.;
  if(crack>0.){
   vec2 bent=world.xz*vec2(.9,.34);
   crack*=1.-smoothstep(.0012,.0055+blur*.12,abs(fb(bent+1.7*fb(bent*2.7+5.)+.5*fb(bent*9.))-.5));
  }
  tone*=1.-max(.12*crack,.34*seam);
  vec3 stone=vec3(1.02,1.,.985)*tone;
  // Worn thermoplastic paint. It stays brighter than the road at night
  // because of the glass beads, handled with the headlamps below.
  float marking=max(center,max(dash,border))*mask;
  if(marking>0.)marking*=mix(.62,1.,smoothstep(.20,.52,fb(world.xz*vec2(3.1,2.3))+.30*(grain-.2)+.25*(1.-close)));
  vec3 paintTone=mix(vec3(.80,.80,.77),vec3(.86,.60,.13),center);
  stone=mix(stone,paintTone,marking);
  // Water fills the pores, so less light comes back out.
  stone*=1.-(.27*damp+.15*pool)*(1.-.55*marking);
  alb=stone*stone;
  // Fresnel mirror. A dry surface keeps a weak sheen near the horizon.
  float glance=1.-min(1.,abs(dot(v,N)));
  float f=.035+.965*pow(glance,5.);
  vec3 mirror=traced?reflected:haze(.05)*(.49+.16*wet);
  mirror=mix(mirror,haze(.05)*mix(.5,.8,day),bend);
  mirror*=mirror;
  float dull=.10*pow(glance,9.)+.012+.018*night*(1.-dusk*.4);
  float filmed=min(1.,.016+.62*pow(glance,4.5)+.055*night*(1.-dusk*.4));
  float sheen=mix(mix(dull,filmed,damp),min(1.,f*1.18+.045+.10*night),pool);
  sheen*=1.-.55*marking*(1.-pool);
  if(pc.sunlight.w<0.)mirror/=1.+1.6*max(mirror.b-.12,0.);
  spec=mirror*sheen*(1.+.5*night);
  alb*=1.-sheen;
  spec+=(skyLight()*(.12+.26*day)+lamps*vec3(.12,.106,.092))*drip.z*damp;
  float glint=max(dot(ray,sunDir),0.);
  spec+=sunE*cloudSun*roadVisibility*(pow(glint,520.)*(pc.sunlight.w<0.?1.2:6.)*pool+pow(glint,28.)*mix(.045,.15,damp));
  if(urban||(world.x>31250.&&!real)){
   // Lamps on both kerbs, 31.25 m apart, 8 m high.
   float along=abs(mod(z,31.25)-15.625),side=abs(abs(x)-7.);
   extra+=vec3(1.,.80,.62)*(.26+1.55/(1.+.030*along*along+.05*side*side))*lamps*mask;
   float line=abs(abs(x)-9.9);
   extra+=mix(vec3(.10,.62,.80),vec3(.85,.07,.26),step(0.,x))*(exp(-line*.95)*1.5+exp(-line*.30)*.42)*lamps*mask;
  }
  if(sloped&&!vault_){
   float form=mod(n.z,100.),along=abs(mod(z,31.25)-7.8125);along=min(along,31.25-along);
   float side=abs(abs(x)-form+1.8);
   extra+=vec3(1.,.80,.60)*(.34+3.6/(1.+.030*along*along+.05*side*side))*lamps*mask;
   // Further off the pools run together into a warm band with the lamps on it.
   float off=smoothstep(120.,330.,d);if(off>0.){float px=d*.0011/max(.12,-v.y);emit+=vec3(1.,.70,.36)*lamps*off*(.085+1.7*exp(-along*along/(5.+px*px*3.))*sqrt(5./(5.+px*px*3.))*smoothstep(3.6+px,.8,abs(side)));}
  }
  if(vault_)extra+=vaultLight()*.75;
  // The junction itself is lit by the lamps on its four corners.
  if(mat==11u&&urban)extra+=vec3(1.,.80,.62)*.95*lamps;
  if(urban){
   float aspect=mat==10u?pc.cycle.w:pc.cycle.z;
   vec3 tint=aspect<.5?vec3(1.,.044,.043):aspect>1.5?vec3(.105,.92,.62):vec3(.95,.54,.071);
   float approach=abs(mod((mat==10u?world.x:world.z)+125.,250.)-125.);
   extra+=tint*exp(-abs(approach-18.)*.16-abs(abs(x)-5.3)*.68)*1.1*lamps*mask;
  }
  // Damp asphalt smears lights into soft streaks, on top of the sharp mirror
  // image. This broad lobe does not depend on how dark the stone is.
  float film=lamps*mix(.30,.45+.55*pool,max(damp,pool))*(.80+.40*grain);
  if(urban){
   float kerb=max(0.,9.9-abs(x));
   spec+=mix(vec3(.05,.42,.56),vec3(.62,.05,.20),step(0.,x))*(exp(-kerb*.42)*.135+exp(-kerb*1.6)*.12)*film*mask;
  }
  spec+=vec3(.95,.020,.022)*exp(-max(0.,-car.y-2.2)*.62-abs(abs(car.x)-.62)*1.9)*smoothstep(1.4,2.9,-car.y)*.27*film;
  // Light of the tail lamps on the road behind the car, and its contact
  // shadow, which is what makes the tyres sit on the surface.
  extra+=vec3(1.,.03,.03)*exp(-abs(car.y+3.1)*.85-abs(abs(car.x)-.62)*2.1)*(.05+1.9*lamps);
  vec2 foot=max(abs(car)-vec2(.62,1.75),0.);
  float under=exp(-dot(foot,foot)*5.5);
  ao=1.-.90*under;facing*=1.-.85*under;spec*=1.-.75*under;
  float reflectivity=clamp(.17+.46*rain+.36*night*wet+.23*pow(glance,3.),.07,.84)*(.44+.56*wet)*(1.-.79*marking)*mix(.35,1.,max(damp,pool));
  reflectivity*=smoothstep(.4,2.,length(car*vec2(.98,.54)));
  aux=traced||d>127.?1.:.28*reflectivity;
 }else if(mat==1u){
  ao=mix(.62,1.,smoothstep(0.,5.,world.y));
  vec3 lit=ambientLight(N,up,sunE)*ao+sunE*facing+vec3(1.,.72,.46)*(.030+.17*exp(-max(world.y,0.)*.16))*lamps;
#if defined(RAYS) && !defined(REFLECTION_CONTROL)
  // The street, its cars and its neon in the glass across the pavement.
  // With few rays to spare the far panes keep only the sky.
  const float panes=THRIFT?44.:72.;
  if(pc.params.x>.5&&d<panes&&world.y<(REAL?4.4:17.)){
   vec3 seen;bool glass;
   vec3 tilted=paneTilt(world,N,col,glass);
   if(glass&&bounce(pos+N*.09,reflect(v,tilted),1u,.045,280.,seen))facedBy=vec4(seen,(1.-smoothstep(panes*.62,panes,d))*(1.-smoothstep(12.,17.,world.y)));
  }
#endif
  if(REAL&&material==35u&&world.y>4.4&&!(col.r>.58&&col.b<.19))spec=tower(world,N,col,v,lit,d);else spec=pane(world,N,col,v,lit,d);
  alb*=.12;
 }else if(mat>=20u&&mat<=25u){
  float aspect=mat>=23u?pc.cycle.w:pc.cycle.z;
  float power=abs(float((mat-20u)%3u)-aspect)<.25?1.:0.;
  alb*=.05;emit=col*mix(.05,1.30,power);
  fog*=.39;
 }else if(mat>=28u&&mat<=30u){
  alb=vec3(.01);emit=displayArt(n.xy,mat)*(.62+.50*lamps);
  fog*=.71;
 }else if(REAL&&mat==37u){
  // A light box with characters: 24 x 24 pixels of two bits each.
  float code=n.z+.5,len=floor(code/200.);code-=len*200.;bool flat_=code>=100.;if(flat_)code-=100.;
  vec2 uv=n.xy;float along=flat_?uv.x:uv.y;int which=int(clamp(floor(along),0.,len-1.));
  vec2 q=flat_?vec2(fract(uv.x),uv.y):vec2(uv.x,fract(uv.y));
  q=(q-.5)*1.12+.5;vec2 px=q*24.-.5,fr=fract(px);ivec2 at=ivec2(floor(px));float ink=0.;
  for(int k=0;k<4;k++){
   ivec2 c2=at+ivec2(k&1,k>>1);if(any(lessThan(c2,ivec2(0)))||any(greaterThan(c2,ivec2(23))))continue;
   int bit=c2.y*24+c2.x,word=bit>>4;uint bits=cloudView.glyph[(int(code)+which)*9+(word>>2)][word&3]>>uint((bit&15)*2)&3u;
   ink+=float(bits)*(((k&1)==1?fr.x:1.-fr.x)*((k>>1)==1?fr.y:1.-fr.y))/3.;
  }
  float px2=fwidth(uv.x)+fwidth(uv.y);
  ink=mix(smoothstep(.30,.70,ink),.34,smoothstep(.10,.45,px2));
  vec2 rim=flat_?vec2(min(uv.x,len-uv.x),min(uv.y,1.-uv.y)):vec2(min(uv.x,1.-uv.x),min(uv.y,len-uv.y));
  float edge=1.-smoothstep(.02,.05,min(rim.x,rim.y));
  // Some boxes glow all over with dark letters, most have lit letters.
  bool solid_=fract(code*.37+len*.21)>.62;vec3 back=solid_?col*.75:mix(vec3(.10,.012,.012),vec3(.012,.03,.07),step(col.r,col.b));
  vec3 face_=mix(back,solid_?vec3(.09,.01,.01):col*1.25,ink);face_=mix(face_,col*.9,edge*.7);
  alb=face_*face_*.5;emit=face_*(.18+1.25*lamps);fog*=.7;
 }else if(mat==26u){
  alb*=.5;emit=col*1.35*smoothstep(.62,.90,lamps);
 }else if(mat==39u){
  // Steel under floodlights: Landmarks.h.
  emit=col*vec3(1.,.90,.74)*.95*lamps;
 }else if(mat==3u){
  // Lamps and signs read as coloured plastic by day and as light at night.
  alb*=.62;emit=col*(.22+1.35*lamps);fog*=.66;
 }else if(paint){
  if(!traced&&d>=18.)reflected=haze(.13);
  float nv=min(1.,abs(dot(N,v)));
  float f=.04+.96*pow(1.-nv,5.);
  // Tight curves squeeze the whole street into a few pixels. One ray cannot
  // sample that, so fall back to the average surroundings there.
  reflected=mix(reflected,mix(haze(.05)*.62,vec3(dot(reflected,vec3(.3,.5,.2))),.25),bend);
  vec3 mirror=reflected*reflected;
  float gleam=max(dot(ray,sunDir),0.);
  ao=mix(.45,1.,smoothstep(.10,.75,pos.y));
  if(mat==7u){
   // Base coat with a soft flake lobe under a clear coat.
   vec3 pigment=alb;
   alb=pigment*.66;
   spec=mirror*(f*.95+.050)+pigment*mirror*.26;
   spec+=sunE*facing*(pow(gleam,420.)*9.+pigment*pow(gleam,14.)*.40+pow(gleam,60.)*.10);
  }else if(mat==5u){
   alb*=.35;
   spec=mirror*(.10+.90*f)+sunE*facing*pow(gleam,700.)*12.;
  }else{
   spec=mirror*(f*.35+.010)+sunE*facing*pow(gleam,38.)*.10;
  }
 }else if(mat==8u){
  vec2 grid=fract(vec2(car.x,pos.y)*vec2(37.,56.));
  alb*=.35+.65*step(.67,max(grid.x,grid.y));
 }else if(water){
  float f=.03+.97*pow(1.-min(1.,abs(v.y)),4.);
  alb=col*col*.55;
  spec=reflected*reflected*min(1.,f+.05)*(1.+.35*chop);
  if(sea&&!wide){
   // Deep blue looking down, the sky at a glance, and a little light that
   // comes back out of the crests.
   f=.02+.98*pow(1.-max(0.,-dot(v,N)),5.);
   alb=mix(col*col*.42,col*col*.16,clamp(-v.y*1.6,0.,1.))*(1.+.5*max(chop,0.));
   spec=reflected*reflected*f;
  }
  if(wide){
   // The Jialing is jade green, deeper where one looks straight down.
   f=.02+.98*pow(1.-max(0.,-dot(v,N)),5.);
   alb=mix(vec3(.050,.092,.074),vec3(.030,.060,.052),clamp(-v.y*1.4,0.,1.));
   spec=reflected*reflected*f;
#ifndef WATER_ONLY
   if(n.x>.01){
    // Near the bank the bed shines through, and a thin line of foam comes and goes.
    float bed=smoothstep(.15,1.,n.x),lap=n.x+.07*sin(pc.lens.z*1.1+dot(world.xz,vec2(.21,.17)))+.5*(fb(world.xz*1.9+pc.lens.z*.23)-.5);
    float foam=smoothstep(.80,1.12,lap)*smoothstep(.45,.85,n.x)*(1.-smoothstep(120.,320.,d));
    alb=mix(mix(alb,vec3(.105,.095,.064),.75*bed),vec3(.50,.52,.50),.62*foam);spec*=1.-.35*bed-.45*foam;
   }
#endif
  }
  spec+=sunE*pow(max(dot(ray,sunDir),0.),180.)*3.*max(.05,chop+.35);
 }else if(mat==9u||(mat>=13u&&mat<=18u)){
  vec2 uv=world.xz+pos.y*vec2(.6,.31);
  if(mat==18u||mat==13u||mat==15u){
   // Seen from both sides at once, so that nothing is drawn out into streaks.
   vec3 w4=N*N;w4*=w4;float east_=w4.x/(w4.x+w4.z+1e-4),size=mat==18u?1.:3.2;
   float fine_=1.-smoothstep(70.,260.,d*size);
   vec3 h=vec3(0.),turn_=vec3(0.);
   if(east_>.02){vec3 q=crag(vec2(world.z,world.y+.45*world.x)*size,fine_);h+=east_*q;turn_+=east_*vec3(0.,q.y,q.x);}
   if(east_<.98){vec3 q=crag(vec2(world.x,world.y+.45*world.z)*size,fine_);h+=(1.-east_)*q;turn_+=(1.-east_)*vec3(q.x,q.y,0.);}
   float before=dot(N,sunDir),far_=mix(1.,.45,smoothstep(150.,700.,d));
   N=normalize(N-turn_*far_*(mat==18u?.62:.40));
   facing*=clamp(1.+1.5*(dot(N,sunDir)-before)/max(.25,before),.12,1.9);
   // Beds of harder and softer stone, tilted a little, and dark cracks.
   float bed=fb(vec2(world.y*.23*size+.03*world.x*size+2.2*h.z,(world.x+world.z)*.012));
   alb*=mix(.50,1.32,smoothstep(.22,.92,h.z))*(.84+.34*bed);
   alb*=mix(vec3(1.),vec3(1.12,1.02,.88),smoothstep(.45,.75,bed));
   ao=mix(.52,1.,smoothstep(.15,.70,h.z));
   if(mat==18u){
    // Grass holds on where it is not too steep, snow where it can lie.
    float ledge=smoothstep(.34,.62,N.y+.25*(h.z-.5));
    if(c.g<c.r*1.4)alb=mix(alb,vec3(.060,.105,.048)*(.7+.6*bed),ledge*(1.-smoothstep(34.,66.,world.y+18.*bed))*.85);
    float snow=smoothstep(70.,112.,pos.y+h.z*30.+N.y*34.-14.*bed)*smoothstep(.10,.34,N.y+.30*(h.z-.4));
    alb=mix(alb,vec3(.72,.77,.84),snow);ao=mix(ao,1.,.6*snow);
   }
  }else if(mat==9u){
   // Leaves: clumps with dark gaps, light through the thin outer ones.
   vec3 cell=world*1.9;
   float clump=fb(cell.xz+cell.y*.73),leaf=fb(vec2(world.x+world.z*.62,world.y*1.17+world.z*.55)*5.9);
   float shade=.30+.95*clump*clump+.55*(leaf-.35)*close;
   alb*=max(.10,shade)*mix(vec3(1.),vec3(1.24,1.10,.62),smoothstep(.5,.95,clump)*.7);
   if(c.g>c.r*1.3)alb*=mix(vec3(1.),vec3(1.55,1.,.52),smoothstep(.62,.82,c.b/max(c.g,.01)));
   ao=.50+.50*smoothstep(-.7,.75,N.y);
   float blade=1.-smoothstep(9.,26.,d);
   if(blade>0.&&max(c.r,c.b)<c.g*.97){
    // Up close one card is a twig full of leaves: small ovals, each with its own
    // green and its own turn to the light, a rib, and dark air between them.
    vec3 plane=abs(cross(dFdx(pos),dFdy(pos)));
    vec2 q=(plane.y>max(plane.x,plane.z)?world.xz:plane.x>plane.z?world.zy:world.xy)*8.,cell_=floor(q),rib=vec2(0.);float best=9.,tone_=0.;
    for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){
     vec2 o=vec2(i,j)+cell_;float r1=noise(o),r2=noise(o+37.7),t=r1*6.283;vec2 e=q-o-.5-.36*(vec2(r1,r2)-.5)*2.,g=vec2(e.x*cos(t)+e.y*sin(t),(e.y*cos(t)-e.x*sin(t))*2.);
     float m=dot(g,g)+.12*r2;if(m<best){best=m;tone_=r2;rib=g;}
    }
    float body=1.-smoothstep(.34,.66,best),vein=1.-.22*(1.-smoothstep(.02,.10,abs(rib.y)));
    alb*=mix(1.,mix(.36,(.84+.62*tone_)*vein,body),blade);ao*=mix(1.,mix(.55,1.,body),blade);
   }
   float through=pow(max(dot(v,sunDir),0.),3.);
   facing=facing*.78+(.16+.55*through)*cloudSun*smoothstep(-.25,.35,dot(N,sunDir)+through);
  }else{
   float rock=fb(uv*.42)*.55+fb(uv*2.76)*.45;
   alb*=.62+.68*rock;
   if(mat==16u&&c.g>c.r*1.02&&c.g>c.b*1.1){
    // Turf: worn and lush areas, tufts nearby; olive in the mountains.
    float worn=fb(uv*.055)*.6+fb(uv*.31)*.4,nearby=1.-smoothstep(18.,75.,d),tuft=fbAt(uv*3.7,lies_*3.7),blade=nearby>0.?fb(uv*vec2(17.,13.)):.5;
    float teal=smoothstep(.62,.80,c.b/c.g);
    alb*=mix(vec3(1.22,1.10,.80),vec3(.80,.90,.84),worn)*mix(vec3(1.),vec3(1.75,1.0,.50),teal);
    alb*=1.+.42*(tuft-.5)+nearby*(.85*(blade-.5)+.25*(tuft-.5));
   }
  }
 }
 if(!real&&mat==17u&&c.r>.9&&c.b<.45){
  // A pressed bale: layers of straw, cut ends, and the twine that holds it.
  float side_=abs(N.x)>.5?world.z:world.x,up_=N.y>.5?world.z:world.y,nearby=1.-smoothstep(20.,90.,d);
  float layers=fb(vec2(side_*1.3,up_*13.)),strand=fb(vec2(side_*9.+up_*3.,up_*31.)),clump=fb(vec2(side_,up_)*2.1);
  alb=mix(vec3(.20,.135,.05),vec3(.47,.34,.14),clamp(.55+.8*(layers-.5)+.5*(clump-.5)+nearby*.9*(strand-.5),0.,1.));
  float twine=abs(fract(side_/1.25)-.5);alb*=1.-.5*nearby*(1.-smoothstep(.012,.035,twine));
  ao=mix(.55,1.,smoothstep(-.05,.7,world.y));
 }else if(!real&&(mat==0u||mat==16u)&&world.y<.4&&c.r>.72&&c.g>.55&&c.g<.82&&c.b<.36){
  // A field after the harvest: cut stalks standing in rows, straw lying about,
  // and the soil showing through between them.
  float nearby=1.-smoothstep(14.,64.,d),low=mat==16u?1.:0.;
  float patchy=fb(world.xz*.047)*.6+fb(world.xz*.29)*.4,lying=fb(world.xz*vec2(3.3,2.1)+low*17.);
  float strand=fb(vec2(world.x*1.9+world.z*11.,world.z*1.6-world.x*8.)),stalk=noise(floor(world.xz*26.)+floor(world.y*9.));
  float straw=clamp(.62-.42*low+.9*(lying-.5)+.5*(patchy-.5)+nearby*(.8*(strand-.5)+.45*(stalk-.5)),0.,1.);
  alb=mix(vec3(.105,.068,.038),mix(vec3(.37,.235,.075),vec3(.44,.315,.125),strand),straw);
  if(N.y<.5)alb*=.55+.5*stalk;
  ao=.72+.28*straw;
  float wetted=dampness(world.xz*1.1+7.,0.,0.);alb*=1.-.45*wetted;
 }else if(mat==0u||mat==14u){
  // Tile ridges, plaster, paving and crop rows stay locked to the world.
  vec2 facade=vec2(abs(N.x)>.5?world.z:world.x,world.y);
  bool plant=c.g>c.r*1.02&&c.g>c.b*1.16&&code<1.;
  if(!real&&N.y>.58&&N.y<.99&&world.y>2.){
   vec2 roof=vec2(abs(N.x)>abs(N.z)?world.z:world.x,world.y)*vec2(3.1,5.6);
   float course=fract(roof.y),detail=1.-smoothstep(30.,95.,d);
   alb*=1.+detail*(.10*cos(roof.x*6.283)-.40*(1.-smoothstep(.0,.16,course))+.30*(noise(floor(roof))-.5));
  }else if(abs(N.y)<.1){
   float stain=fb(facade*vec2(.55,.12)+3.);
   alb*=1.+.34*(stain-.5)+(close>0.?close*(.16*(fb(facade*2.3)-.5)+.10*(noise(floor(facade*31.))-.5)):0.);
   ao=mix(.50,1.,smoothstep(-.05,2.4,world.y));
   if(distance(col,vec3(.204,.282,.333))<.047)alb*=1.+.35*step(.78,fract(world.y*6.))*close;
  }else if(open_>.5){
   // At night every street is a string of lamps, and the town between them glows.
   if(ridge&&code>=8.){
    float main_=1.-smoothstep(8.2,8.45,code),dot_=abs(fract(n.x/31.25)-.5)*31.25,px=d*.0011/max(.12,-v.y);
    float bulb=exp(-dot_*dot_/(6.+px*px*3.))*sqrt(6./(6.+px*px*3.))*(.5+.5*abs(n.y));
    emit+=vec3(1.,.70,.36)*lamps*(.10+.12*main_+(.9+.9*main_)*bulb);
    float line=abs(fract(n.x*.021+pc.lens.z*(n.y>0.?.32:-.32)+noise(vec2(floor(n.y),7.)))-.5);
    emit+=(n.y>0.?vec3(1.,.95,.85):vec3(1.,.10,.06))*lamps*(.25+.55*main_)*(1.-smoothstep(.02,.05+px*.01,line))*smoothstep(.15,.4,abs(n.y))*(1.-smoothstep(.6,.9,abs(n.y)));
   }else if(ridge&&code>=6.&&code<7.){
    vec2 q=world.xz/34.;float r=noise(floor(q)),f=length(fract(q)-.5),px=d*.0011/max(.12,-v.y)/34.;
    emit+=mix(vec3(1.,.72,.40),vec3(.85,.92,1.),step(.72,r))*lamps*clamp((code-6.01)/.9,0.,1.)*step(.52,r)*exp(-f*f/(.014+px*px*.5))*.014/(.014+px*px*.35)*2.4+vec3(1.,.64,.34)*lamps*clamp((code-6.01)/.9,0.,1.)*(.022+.26*smoothstep(.25,.8,fb(world.xz*.0085))*fb(world.xz*.031));alb*=1.-.7*lamps;
   }else if(ridge&&code>=7.&&code<8.){
    vec3 h=haze(.05);emit+=h*h*(.42+.40*pow(1.-min(1.,abs(v.y)),4.));alb*=.35;
   }
   // Sand glitters and snow sparkles; stalks and stones break up the rest.
   float close_=1.-smoothstep(14.,60.,d),grit=noise(floor(world.xz*37.));bool white=code<6.&&min(c.r,min(c.g,c.b))>.55;
   if(close_>0.)alb*=1.+close_*((white?.06:.34)*(grit-.5)+(white?.05:.30)*(fb(world.xz*4.1)-.5));
   if(code>=4.&&code<6.&&N.y<.90&&!white&&lies_<24.){vec3 k=crag(vec2(dot(world.xz,normalize(vec2(-N.z,N.x)+1e-4)),pos.y),1.-smoothstep(40.,160.,d));alb*=mix(1.,.45+1.05*k.z,1.-smoothstep(.76,.90,N.y));}
   if(white)emit+=close_*step(.985,noise(floor(world.xz*61.)+floor(v.xz*9.)))*.35*sunE*facing;
  }else if(crown&&min(col.r,min(col.g,col.b))<.70){
   // A flat roof: sheets of bitumen with lapped seams, worn, patched and
   // stained where the rain stands.
   float seen=1.-smoothstep(16.,70.,d),far_=1.-smoothstep(120.,320.,d);
   vec2 sheet=world.xz/vec2(1.05,7.3);sheet.y+=.37*floor(sheet.x);
   vec2 j=abs(fract(sheet)-.5);float w=.02+d*.0016;
   float seam=max(smoothstep(.485-w,.495,j.x),smoothstep(.496-w*.14,.499,j.y)*.8)*seen;
   float pool=fb(world.xz*.21)*.65+fb(world.xz*.83)*.35,grit=fb(world.xz*21.);
   alb*=mix(1.,.62+.66*pool,.35+.65*far_)*(1.+seen*(.22*(noise(floor(sheet)+9.)-.5)+.38*(grit-.5)))*(1.-.38*seam);
   alb*=mix(vec3(1.),vec3(1.10,1.03,.90),smoothstep(.52,.72,pool)*far_);
   // Expansion joints every ten metres, a painted walkway, light of the city.
   vec2 g=abs(fract(world.xz/10.4)-.5)*10.4;float jw=.05+d*.0014;
   alb*=1.-.42*far_*max(smoothstep(5.2-jw*1.6,5.2-jw*.5,g.x),smoothstep(5.2-jw*1.6,5.2-jw*.5,g.y));
   extra+=alb*vec3(1.,.82,.66)*.11*lamps*(.6+.8*fb(world.xz*.05));
  }else if(N.y>.9&&world.y<1.8||real&&N.y>.55){
   float patchy=fbAt(world.xz*.055,lies_*.055)*.6+fbAt(world.xz*.31,lies_*.31)*.4;
   if(plant){
    // Turf: worn and lush areas, then tufts that lean with the wind.
    float sway=.35*sin(pc.action.z*(6.283185307*151./720.)+world.z*.35+world.x*.21);
    float nearby=1.-smoothstep(18.,75.,d);
    float tuft=fbAt(world.xz*3.7+sway*.2,lies_*3.7),blade=nearby>0.?fb(world.xz*vec2(17.,13.)+sway):.5;
    alb*=mix(vec3(1.34,1.16,.72),vec3(.72,.86,.80),patchy);
    alb*=.88+.42*(tuft-.5)+nearby*(.95*(blade-.5)+.25*(tuft-.5));
    alb*=.92; // Mountain turf is olive, not teal.
    float teal=smoothstep(.62,.80,c.b/max(c.g,.01));alb*=mix(vec3(1.),vec3(1.75,1.06,.50),teal);
   }else{
    // Paving slabs with darker joints; dirt gathers in the joints.
    vec2 pave=world.xz/(wide?vec2(.6,.3):vec2(.9,.6));
    // Banks too steep to walk on are faced with courses of dressed stone.
    bool faced=soil&&N.y<.88;
    if(faced)pave=vec2(dot(world.xz,normalize(vec2(-N.z,N.x)+1e-4))/1.05,pos.y/.36);pave.x+=.5*mod(floor(pave.y),2.);
    vec2 j=abs(fract(pave)-.5);
    float w=(wide?.012:.02)+d*(wide?.0024:.0016);
    float joint=max(smoothstep(.485-w,.49,j.x),smoothstep(.475-w,.485,j.y))*(1.-smoothstep(14.,42.,d));
    if(mat==14u||min(col.r,min(col.g,col.b))>.70)joint=0.;
    if(mat==14u)alb*=.62+.76*mix(.5,noise(floor(world.xz*21.)),1.-smoothstep(8.,38.,d));
    alb*=(.84+.38*patchy+.13*(noise(floor(pave))-.5)*close)*(1.-(wide&&!faced?.24:.38)*joint);
    // Paving gets wet and dries too; the joints hold the water longest.
    float wetted=dampness(world.xz*1.1+7.,-.55*joint,0.);
    float low=1.-min(1.,abs(v.y));
    alb*=1.-(mat==14u?.42:.50)*wetted;
    vec3 above=haze(.05);
    spec+=above*above*(.020+.55*pow(low,5.))*wetted*(mat==14u?.4:1.);
    float seen=mix(12.,22.,day);
    if(rain>.01&&d<seen&&wetted>.25&&N.y>.9)spec+=(skyLight()*(.08+.18*day)+lamps*vec3(.08,.07,.06))*rings(world.xz,pc.lens.z,normalize(v.xz)).z*wetted*(1.-smoothstep(seen*.45,seen,d));
   }
  }
 }
 // Paired projectors. The low beam has a horizontal cutoff with a raised
 // right shoulder. High beam adds a narrow central lobe beyond the cutoff.
 float range=car.y-pc.action.w;
 vec3 mist=vec3(0.);
 if(range>0.&&range<142.&&abs(car.x)<30.&&(real?pos.y-pc.climate.w<6.2:pos.y<7.)&&mat!=3u&&!(REAL&&water)){
  float high=fract(pc.params.z),spacing=fract(pc.params.w);
  float fall=pos.y-pc.climate.w;
  float width=.27+range*.196;
  vec2 lateral=(car.x+vec2(spacing,-spacing))/width;
  vec2 pair=1.-smoothstep(vec2(.21),vec2(1.13),abs(lateral));
  float cutoff=1.-smoothstep(-.06,.08+.004*range,fall+range*.016-.12*smoothstep(.6,3.8,car.x));
  float low=(pair.x+pair.y)*cutoff*smoothstep(.68,5.5,range)*.51;
  vec2 centre=vec2(car.x,fall*2.65)/(.52+.108*range);
  float spot=(1.-smoothstep(.17,1.08,dot(centre,centre)))*high;
  // Outside the hot spot a low beam still spreads over some forty degrees to
  // each side and shows the verge, the kerb and the fence.
  float flood=(1.-smoothstep(.30,1.,abs(car.x)/(1.7+.66*range)))*cutoff*smoothstep(.9,6.5,range)*.62;
  float cone=low/(1.+.00062*range*range)+flood/(1.+.0021*range*range)+spot/(1.+.00038*range*range);
  // Under a grey sky they are seen, but do not outshine the day.
  cone*=lamps*(1.-.62*day)*(1.-smoothstep(114.,142.,range));
  vec3 led=mix(vec3(.80,.90,1.),vec3(1.,.97,.92),min(1.,range*.03));
  extra+=led*cone*(road?4.6+1.8*wet:mix(2.3*(.25+.75*abs(dot(N,vec3(dir.x,0.,dir.y)))),4.4,smoothstep(.6,.95,N.y)));
  mist=led*(cone-flood*.8/(1.+.0021*range*range)*lamps)*(.012+.11*rain)*smoothstep(3.,13.,range);
 }
 // In the air the main beam is a searchlight: narrow, and it reaches half a mile.
 float flying=REAL?floor(pc.params.z)/31.:0.;
 if(flying>0.&&mat!=3u&&under_.y>2.&&!(ridge&&code>=8.)){
  vec3 beam=vec3(under_.x,pos.y-pc.climate.w,under_.y-2.);float far_=length(beam),along=dot(beam/max(far_,.01),vec3(0.,-.17,.985));
  float core=smoothstep(.962,.995,along),halo_=smoothstep(.86,.985,along);
  float reach=(core*30.+halo_*7.)*flying*(1.-.72*day)/(1.+far_*far_*.000022)*(1.-smoothstep(900.,1300.,far_));
  extra+=vec3(.93,.97,1.)*reach*(water?.10:.35+.65*max(0.,dot(N,-beam/max(far_,.01))));spec+=vec3(.93,.97,1.)*reach*(water?.012:.002);
 }
 // The landing lights: down from the belly and a little ahead, a pool that
 // tightens and brightens as the ground comes up.
 float down=REAL?floor(pc.params.w)/63.:0.;
 if(down>0.&&mat!=3u&&pos.y<pc.climate.w+.3){
  vec3 beam=vec3(under_.x,pos.y-pc.climate.w-.15,under_.y-.6);float far_=length(beam);
  float inside=smoothstep(.58,.94,dot(beam/max(far_,.01),vec3(0.,-.70,.714)));
  vec3 pool_=vec3(1.,.965,.89)*down*inside*(1.-.45*day)*(.25+.75*max(N.y,0.))/(1.+.0014*far_*far_);
  extra+=pool_*(water?2.:17.);spec+=pool_*(water?.16:.03+.10*damp);
 }
 // Sun on a wet road after rain: a thin vapour drifts low over the asphalt.
 float vapour=0.;
 if(road&&day>.05&&rain<.3&&soak>.03&&damp>0.&&overcast<1.){
  float drift=fb(world.xz*vec2(.11,.17)+vec2(pc.lens.z*.21,-pc.lens.z*.13))*.6+fb(world.xz*.47-pc.lens.z*.34)*.4;
  vapour=day*(1.-overcast)*(1.-rain/.3)*smoothstep(.03,.30,soak)*damp*smoothstep(.42,.80,drift)*(1.-exp(-d*.035))*exp(-d*.010)*.26;
 }
 // From the air a lit town shines back from its yards and pavements.
 if(soil&&!ridge&&d>220.)emit+=vec3(1.,.68,.38)*lamps*smoothstep(220.,700.,d)*(1.-smoothstep(.0,.8,n.x))*.034*(.35+1.3*fb(world.xz*.045));
 vec3 E=ambientLight(N,up,sunE)*ao+sunE*facing+extra;
 c=develop(alb*E+spec+mist)+emit;
 c=mix(c,haze(.10),vapour);
 if(code>=1.){
  // Great mountains stand out of the haze: the air grows thinner with height.
  float clear=1.-exp(-d*(1.-.45*smoothstep(90.,900.,pc.eye.y-pos.y))*(.000030+.00016*overcast+.0004*rain)*(1.-.45*smoothstep(200.,1800.,pos.y)));
  fog=mix(min(fog,clear*1.6),clear,smoothstep(1500.,5000.,d));
  // The land around a city comes out of the haze only as one rises.
  if(ridge&&(code>=8.||col.b>.3785))fog=max(fog,smoothstep(3000.,6200.,d)*(1.-smoothstep(25.,220.,pc.eye.y-pos.y)));
 }else{
  // From high up one looks through less of the haze that lies on the ground.
  float aloft=REAL?smoothstep(90.,700.,pc.eye.y-pos.y):0.;fog*=1.-.62*aloft;
  float end=wide?smoothstep(4400.,6200.,d):smoothstep(640.,862.,d);if(material==36u||water)end*=1.-aloft;
  fog=max(fog,end);
 }
 if(lift>0.){
  float thin=1.-exp(-max(0.,d-2500.)*(.000021+.00007*overcast+.0002*rain));
  fog=mix(fog,max(thin,smoothstep(42000.,66000.,d)),lift);
 }
 c=mix(c,haze(sun*.81)*(1.-.13*day*smoothstep(200.,700.,d)*(road?0.:1.)),fog)+vec3(.26,.104,.051)*sun*(1.-exp(-d*.025))*dusk;
 // Seen from high up, the clouds pass between the eye and the ground.
 float over=part==7?0.:aloftShare();if(over>0.)c=mix(c,cloudsOver(c,v,d*.001,14.),over);
 frag=vec4(c,aux);
}
