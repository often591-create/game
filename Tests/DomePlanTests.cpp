// The dome of clouds: finished ones go on show at any speed, nothing is thrown away.
#include "../Preview/DomePlan.h"
#include <cassert>
#include <cstdio>
using ND::DomePlan;
struct Run {int made=0,shown=0,restarts=0;float stale=0;};
static Run fly(float pace,bool high,int frames=480){
 Run r;unsigned strip=96;bool hurry=false;float gone=0;
 for(int i=0;i<frames;i++){
  gone+=pace;auto p=DomePlan::next(strip,96,12,hurry,true,gone,pace,false,false,high);
  if(p.restart){r.restarts++;strip=0;gone=0;}
  if(p.commit){r.shown++;r.stale=std::max(r.stale,gone);strip=0;gone=0;}
  hurry=p.hurry;assert(p.strips>=1&&p.strips<=12&&strip+p.strips<=96);strip+=p.strips;r.made+=p.strips;
 }
 return r;
}
int main(){
 for(bool high:{false,true})for(float v:{0.f,1.f,5.f,20.f,80.f,100.f,300.f}){
  const Run r=fly(v,high);printf("high %d pace %.0f: strips %d shown %d restarts %d gone %.0f\n",high,v,r.made,r.shown,r.restarts,r.stale);
  assert(r.restarts==0&&r.shown*96<=r.made+96&&r.shown>=480/97);
  assert(r.stale<=(high?3300.f:2700.f));
 }
 assert(fly(80,true).made<fly(80,false).made/2);assert(fly(1,false).made==480);
 // A first dome and other weather: at once. Another place too. While catching up, no second start.
 assert(DomePlan::next(0,96,12,false,false,0,0,true,true,false).restart);
 assert(DomePlan::next(50,96,12,false,true,0,0,true,false,false).restart);
 assert(!DomePlan::next(50,96,12,true,true,0,0,true,false,false).restart);
 assert(DomePlan::next(96,96,12,false,true,0,0,true,false,false).commit);
 assert(DomePlan::next(50,96,12,true,true,20000,20000,false,false,true).restart);
 assert(DomePlan::next(50,96,12,true,true,0,0,true,true,false).restart);
 assert(DomePlan::next(96,96,12,true,true,0,0,true,false,false).hurry);
 puts("Dome plan checks passed.");
}
