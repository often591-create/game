#pragma once
#include "Production.h"
#include <cstring>
#include <string_view>
#include <unordered_map>

namespace ND {
// Transform unique vertices once, then restore the original triangle order.
class CarCache {
 // Index after smoothSurface. Identical positions with different colours,
 // materials or normals stay distinct. Split the rotating and fixed parts.
 struct Indexed {
  std::vector<V> mesh;
  std::array<ProductionDetail::Wheel,4> wheels;
  std::array<ProductionDetail::Pipe,2> pipes;
  std::vector<uint32_t> order;

  explicit Indexed(int id){
   // The Android path only retains the indexed representation.
   const ProductionDetail::Model src(id);
   std::copy(std::begin(src.pipes),std::end(src.pipes),pipes.begin());
   mesh.reserve(src.mesh.size()*3/5);
   order.reserve(src.mesh.size());
   std::unordered_map<std::string_view,uint32_t> seen;
   auto part=[&](size_t end){
    seen.clear();
    while(order.size()<end){
     const V& v=src.mesh[order.size()];
     std::string_view key(reinterpret_cast<const char*>(&v),sizeof v);
     auto found=seen.try_emplace(key,uint32_t(mesh.size()));
     if(found.second)mesh.push_back(v);
     order.push_back(found.first->second);
    }
    return mesh.size();
   };
   for(size_t i=0;i<wheels.size();++i){
    const auto& w=src.wheels[i];
    wheels[i]={part(w.first),part(w.last),w.z,w.r};
   }
  }
 };
 static const Indexed& indexed(int id){
  switch(id){
   case 12:{static const Indexed car(12);return car;}
   case 13:{static const Indexed car(13);return car;}
   case 14:{static const Indexed car(14);return car;}
   default:{static const Indexed car(15);return car;}
  }
 }
 std::array<float,10> last{};
 int lastId=-1;
 bool lastBoost=false;
 std::vector<V> posed;
 // Let vector::insert allocate the entire span once, without first zeroing
 // it or checking capacity for every vertex of the triangle list.
 struct Ordered {
  using value_type=V;
  using reference=const V&;
  using pointer=const V*;
  using difference_type=std::ptrdiff_t;
  using iterator_category=std::forward_iterator_tag;
  pointer data=nullptr;
  const uint32_t* index=nullptr;
  reference operator*()const{return data[*index];}
  pointer operator->()const{return data+*index;}
  Ordered& operator++(){++index;return *this;}
  Ordered operator++(int){auto old=*this;++index;return old;}
  bool operator==(const Ordered& other)const{return index==other.index;}
  bool operator!=(const Ordered& other)const{return !(*this==other);}
 };

public:
 void append(const Game& g,int id,std::vector<V>& out){
  if(id<12||id>15)return;
  const auto& car=indexed(id);
  const std::array<float,10> key{g.x,g.z,g.angle,g.slip,g.lean,g.dive,g.wheels,g.meters,g.boosting?g.clock:0.f,g.fold()};
  if(id!=lastId||lastBoost!=g.boosting||std::memcmp(last.data(),key.data(),key.size()*sizeof(float))){
   last=key;
   lastId=id;
   lastBoost=g.boosting;
   posed.resize(ProductionDetail::poseSize(g,car));
   auto next=posed.begin();
   ProductionDetail::pose(g,car,[&](V v){*next++=v;});
  }
  auto first=car.order.data();
  out.insert(out.end(),Ordered{posed.data(),first},Ordered{posed.data(),first+car.order.size()});
  if(g.boosting)out.insert(out.end(),posed.begin()+car.mesh.size(),posed.end());
 }
};
}
