// g++ -std=c++17 -O2 -ISource/NeonDrive -IPreview Tests/GarageTests.cpp -o GarageTests
#include "Garage.h"
#include <cassert>
#include <cstdio>

int main(){
 using namespace ND;
 Game g;
 std::vector<V> out;out.reserve(65536);
 garageCar(g,0,out);garageCar(g,12,out);assert(out.empty());
 for(int id=1;id<=11;id++){
  const auto& m=GarageDetail::model(id);
  assert(m.jetCount>=2&&m.jetCount<=4);
  size_t maxCount=0;
  for(bool boost:{false,true})for(float angle:{0.f,1.57f,-2.85f}){
   g.angle=angle;g.vx=angle*4;g.boosting=boost;g.meters=std::abs(angle)*2171;
   g.x=49800;g.z=-44000;g.clock=38.f;
   out.resize(1);out[0].rgb=0xabcdef;
   garageCar(g,id,out);
   assert(out.front().rgb==0xabcdef);
   size_t n=out.size()-1;maxCount=std::max(maxCount,n);
   assert(n>3000&&n<=6800&&n%3==0&&n==m.mesh.size()+(boost?m.jetCount*24:0));
   int glass=0,lights=0,paint=0;
   for(size_t i=1;i<out.size();i++){
    auto& v=out[i];
    assert(std::isfinite(v.x+v.y+v.z+v.nx+v.ny+v.nz));
    assert(std::abs(v.nx*v.nx+v.ny*v.ny+v.nz*v.nz-1)<.0001f);
    assert(std::hypot(v.x-g.x,v.z-g.z)<3.9f&&v.y>-.031f&&v.y<2.34f);
    glass+=v.kind==5;lights+=v.kind==3;paint+=v.rgb==m.b.paint;
   }
   assert(glass&&lights&&paint);
  }
  std::printf("ID %02d: %zu vertices with boost\n",id,maxCount);
 }
 std::puts("All eleven player meshes and boost overlays within budget.");
}

