// g++ -std=c++17 -O3 -ISource/NeonDrive -IPreview Tests/CarCacheTests.cpp -o Preview/build/CarCacheTests
#include "CarCache.h"
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstring>

using ND::Game;
using ND::V;
using Batch=std::vector<V>;

static void verify(){
 ND::CarCache cache;
 Game g;
 Batch expected,actual;
 size_t checked=0;
 const V prefix{2,-3,45,0x128f99,1,0,0,98};
 auto check=[&](int id){
  expected.assign(3,prefix);
  productionCar(g,id,expected);
  if(id>=12&&id<=15){
   assert(expected.size()==3+ProductionDetail::get(id).mesh.size()+(g.boosting?72:0));
  }else assert(expected.size()==3);
  // Check the changing pose, the first cached frame and repeat hits.
  for(int i=0;i<4;++i){
   actual.assign(3,prefix);
   cache.append(g,id,actual);
   assert(actual.size()==expected.size());
   assert(!std::memcmp(expected.data(),actual.data(),actual.size()*sizeof(V)));
   checked+=actual.size()-3;
   // The car preview and replay passes can mutate a completed batch.
   actual.back().kind+=100;
   actual[actual.size()/2].y*=-1;
  }
 };
 check(11);
 for(int id=12;id<=15;++id){
  g=Game{};
  check(id);
  g.clock=12;check(id);
  g.x=49121.32f;check(id);
  g.z=-47481.92f;check(id);
  g.angle=-2.99f;check(id);
  g.vx=7.317f;check(id);
  g.meters=3615.63f;check(id);
  g.boosting=true;check(id);
  g.clock+=.016f;check(id);
  g.boosting=false;check(id);
  g.x=-.001f;g.z=.001f;g.angle=.26f;g.vx=-5.6f;g.meters=788.56f;check(id);
  check(id==15?12:id+1);
 }
 check(16);
 std::printf("Pose equivalence: %zu car vertices bit identical (positions, normals, colours, materials).\n",checked);
}

// Informational microbenchmark only. Do not turn wall time into a test gate.
template<bool cached>
static double measure(bool parked){
 constexpr int frames=96;
 ND::CarCache cache;
 Game g;
 Batch batch;
 batch.reserve(65536);
 volatile float sink=0;
 const auto start=std::chrono::steady_clock::now();
 for(int id=12;id<=15;++id)for(int i=0;i<frames;++i){
  g.clock+=.016f;
  if(!parked){
   g.z+=.93f;
   g.meters+=.945f;
   g.vx=std::sin(.08f*i)*3.f;
   g.angle=g.vx*.2f;
   g.boosting=i%40<8;
  }
  batch.clear();
  if constexpr(cached)cache.append(g,id,batch);
  else productionCar(g,id,batch);
  sink+=batch[i*137].x;
 }
 (void)sink;
 return std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count()/(frames*4);
}

int main(){
 verify();
 for(bool parked:{false,true}){
  std::array<double,5> before{},after{};
  for(size_t i=0;i<before.size();++i){
   if(i%2){before[i]=measure<false>(parked);after[i]=measure<true>(parked);}
   else{after[i]=measure<true>(parked);before[i]=measure<false>(parked);}
  }
  std::sort(before.begin(),before.end());
  std::sort(after.begin(),after.end());
  std::printf("%s median us/mesh: original %.2f, cached %.2f, %.2fx\n",
              parked?"Stationary":"Moving",before[2],after[2],before[2]/after[2]);
 }
}
