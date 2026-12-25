// g++ -std=c++17 -O2 -ISource/NeonDrive -IPreview Tests/ProductionTests.cpp -o ProductionTests
#include "Production.h"
#include <cassert>
#include <cstdio>
int main(){
 ND::Game g;
 std::vector<ND::V> batch;
 productionCar(g,11,batch);productionCar(g,16,batch);
 assert(batch.empty());
 const float bases[]={2.31f,2.47f,2.457f,2.62f};
 for(int id=12;id<=15;id++){
  const auto& m=ProductionDetail::get(id);
  assert(m.pipeCount==2);
  for(int i=0;i<4;i+=2){
   assert(std::abs(m.wheels[i+1].z-m.wheels[i].z-bases[id-12])<1.e-5f);
   assert(m.wheels[i].first<m.wheels[i].last);
  }
  size_t worst=0;
  float height=0,lo=0,hi=0;
  int interpolated=0;
  for(size_t k=0;k<m.mesh.size();k+=3){
   auto a=m.mesh[k],b=m.mesh[k+1];
   height=std::max(height,a.y);lo=std::min(lo,a.z);hi=std::max(hi,a.z);
   interpolated+=(a.kind==7&&std::abs(a.nx-b.nx)+std::abs(a.ny-b.ny)>.003f);
  }
  assert(interpolated>200);
  assert(std::abs(m.spec.length-(hi-lo))<.16f&&std::abs(m.spec.height-height)<.069f);
  for(float a:{0.f,-2.88f,1.39f})for(bool boost:{false,true}){
   g.angle=a;g.vx=a*4;g.x=49700;g.z=-48251;g.meters=std::abs(a*14056);g.boosting=boost;
   batch.resize(1);batch[0].rgb=0x123456;
   productionCar(g,id,batch);
   size_t n=batch.size()-1;
   assert(n%3==0&&n>=12000&&n<=30000&&n==m.mesh.size()+(boost?72:0));
   assert(batch.front().rgb==0x123456);
   worst=std::max(worst,n);
   int paint=0,glass=0,lamps=0;
   for(size_t i=1;i<batch.size();i++){
    auto p=batch[i];
    assert(std::isfinite(p.x+p.y+p.z+p.nx+p.ny+p.nz));
    assert(std::abs(1-(p.nx*p.nx+p.ny*p.ny+p.nz*p.nz))<.0001f);
    assert(std::hypot(p.x-g.x,p.z-g.z)<3.6f&&p.y>-.025f&&p.y<1.53f);
    paint+=p.rgb==m.spec.body;glass+=p.kind==5;lamps+=p.kind==3;
   }
   assert(paint>1000&&glass>70&&lamps>100);
  }
  std::printf("ID %d: %zu vertices with boost, %d smooth paint triangles, height %.3f m, wheelbase %.3f m\n",id,worst,interpolated,height,m.spec.wheelbase);
 }
}

