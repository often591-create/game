#include "DrivePose.h"
#include <cstdio>
#include <cassert>
using namespace ND;
int main(){
 int segments=0,points=0;
 float peak=0;
 for(int r=1;r<=12;r++)for(int dir=0;dir<2;dir++){
  int64_t rx=r-3,rz=9-r*77;
  bool east=dir!=0;
  for(int p=0;p<78;p+=3){
   int x=(east?p-40:0)*1250,z=(east?0:p-40)*1250;
   auto amp=Bends::amplitude(x,z,east,rx,rz);
   if(!amp)continue;
   ++segments;
   Batch deck;
   for(int t=0;t<5;t++){
    Batch b;
    generateTile(b,x/250+(east?t:0),z/250+(east?0:t),0,rx,rz);
    Bends::roads(b,rx,rz,0);
    for(auto& obj:b)if(obj.kind==2||obj.kind==10||obj.kind==11)deck.push_back(obj);
   }
   // Check body centre and shoulders on each side of a bend by projecting
   // the same lane coordinates used for both player and traffic.
   for(int i=11;i<=1239;i++)for(int side:{-8,0,8}){
    float X=x+(east?i:side),Z=z+(east?side:i),a=east?Quarter:0;
    Bends::pose(X,Z,a,rx,rz);
    assert(std::isfinite(a));
    if(i==625)assert(std::abs((east?Z-z:X-x)-side-amp)<.012f);
    peak=std::max(peak,std::abs(a-(east?Quarter:0)));
    bool hit=false;
    for(auto& obj:deck){
     float dx=X-obj.x,dz=Z-obj.z;
     float s=std::sin(obj.rot),c=std::cos(obj.rot);
     if(std::abs(c*dx-s*dz)<=obj.w*.5f+.005f&&std::abs(s*dx+c*dz)<=obj.d*.5f+.005f){hit=true;break;}
    }
    if(!hit){std::fprintf(stderr,"miss: r%d %d,%d along %d lane %d\n",r,x,z,i,side);return 1;}
    points++;
   }
  }
 }
 assert(segments>200&&peak>.22f);
 std::printf("%d bends and %d vehicle-on-road checks passed. Peak turn angle %.1f degrees.\n",segments,points,peak*180.f/RoadPi);
}
