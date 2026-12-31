#include "pk.h"
#include <memory>
// Landings all over the city: hold down, let go after the touch, see whether it stays down.
int main(int n,char**){loadCity();auto&c=Real::city();const float H=1/120.f;int tried=0,down=0,bounced=0,again=0,crash=0,water=0;double T=0,V=0,worst=0;
 for(int s=0;s<300;s++){Rng r{uint32_t(s*7919+13)};float X=c.x0+(c.X1()-c.x0)*(.15f+.7f*r.next()),Z=c.z0+(c.Z1()-c.z0)*(.15f+.7f*r.next());auto g=std::make_unique<Game>();g->reset();g->cruise=g->loose=true;g->trafficLevel=0;g->regionX=Real::Region;g->regionZ=0;g->realStand(X,Z,r.next()*6.28f);g->alt=std::max(0.f,c.terrain(X,Z))+60+120*r.next();g->airborne=true;g->body.u=60+140*r.next();const bool gas=s%3==0;
  for(int i=0;i<60;i++)g->step(H,0,true,false,false);if(!g->gliding)continue;tried++;int im=g->impacts,i=0;for(;i<120*40&&g->airborne;i++){g->climb=-1;g->step(H,0,gas,false,false);}if(g->airborne)continue;if(g->impacts>im+0){crash++;continue;}down++;T+=i*H;V+=g->body.pace()*3.6;worst=std::max(worst,double(i*H));if(g->soaked){water++;continue;}
  int hop=0;bool fly=false,was=false;for(int k=0;k<120*5;k++){g->climb=k<60?-1:0;g->step(H,0,gas,false,false);if(g->airborne&&!was)hop++;was=g->airborne;fly|=g->gliding;}bounced+=hop>0;again+=fly;}
 printf("%d landings: %d down, %d hit something on the way, %d on water; %.1f s and %.0f km/h on average, slowest %.1f s; left the ground again %d, flew again %d\n",tried,down,crash,water,T/down,V/down,worst,bounced,again);}
