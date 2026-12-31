#pragma once
// Reads Mapbox vector tiles (protobuf, already unzipped), as far as the world
// map needs them. A damaged tile gives what could be read, never a fault.
#include <cstdint>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace ND { namespace Mvt {
struct Pb {
 const uint8_t* p;const uint8_t* end;bool bad=false;
 bool more()const{return !bad&&p<end;}
 uint64_t varint(){uint64_t v=0;for(int s=0;s<64&&p<end;s+=7){const uint8_t b=*p++;v|=uint64_t(b&127)<<s;if(!(b&128))return v;}bad=true;return 0;}
 Pb bytes(){const uint64_t n=varint();if(n>uint64_t(end-p)){bad=true;return {end,end,true};}Pb q{p,p+n};p+=n;return q;}
 void skip(int wire){if(wire==0)varint();else if(wire==2)bytes();else if(wire==1&&end-p>=8)p+=8;else if(wire==5&&end-p>=4)p+=4;else bad=true;}
 std::string text(){Pb q=bytes();return std::string(reinterpret_cast<const char*>(q.p),size_t(q.end-q.p));}
};
struct Value {std::string s;double n=0;};
struct Point {int x,y;};
using Path=std::vector<Point>;
struct Feature {
 int type=0; // 1 points, 2 lines, 3 polygons.
 std::vector<std::pair<uint32_t,uint32_t>> tags;std::vector<Path> paths;
};
struct Layer {
 std::string name;int extent=4096;std::vector<std::string> keys;std::vector<Value> values;std::vector<Feature> features;
 const Value* get(const Feature& f,const char* key)const{
  for(const auto& t:f.tags)if(t.first<keys.size()&&t.second<values.size()&&keys[t.first]==key)return &values[t.second];
  return nullptr;
 }
 std::string str(const Feature& f,const char* key)const{const Value* v=get(f,key);return v?v->s:std::string();}
 double num(const Feature& f,const char* key,double other=0)const{const Value* v=get(f,key);return v?v->n:other;}
};
inline Value value(Pb q){
 Value v;
 while(q.more()){
  const uint64_t k=q.varint();const int field=int(k>>3),wire=int(k&7);
  if(field==1&&wire==2)v.s=q.text();
  else if(field==2&&wire==5&&q.end-q.p>=4){float f;std::memcpy(&f,q.p,4);q.p+=4;v.n=f;}
  else if(field==3&&wire==1&&q.end-q.p>=8){std::memcpy(&v.n,q.p,8);q.p+=8;}
  else if((field==4||field==5)&&wire==0)v.n=double(int64_t(q.varint()));
  else if(field==6&&wire==0){const uint64_t z=q.varint();v.n=double(int64_t(z>>1)^-int64_t(z&1));}
  else if(field==7&&wire==0)v.n=double(q.varint());
  else q.skip(wire);
 }
 return v;
}
inline void geometry(Pb q,std::vector<Path>& out){
 int x=0,y=0;Path* path=nullptr;size_t budget=200000;
 while(q.more()){
  const uint32_t c=uint32_t(q.varint()),id=c&7;uint32_t n=c>>3;
  if(id==7)continue; // Close: the ring ends where it began.
  if(id!=1&&id!=2)return;
  for(;n&&q.more()&&budget;n--,budget--){
   const uint32_t a=uint32_t(q.varint()),b=uint32_t(q.varint());
   x+=int(a>>1)^-int(a&1);y+=int(b>>1)^-int(b&1);
   if(x<-100000||x>100000||y<-100000||y>100000)return;
   if(id==1){out.emplace_back();path=&out.back();}
   if(path)path->push_back({x,y});
  }
 }
}
// Only the layers for which want(name) is true are unpacked.
template<class Want> inline std::vector<Layer> read(const uint8_t* data,size_t size,Want&& want){
 std::vector<Layer> out;Pb tile{data,data+size};
 while(tile.more()){
  const uint64_t k=tile.varint();if((k>>3)!=3||(k&7)!=2){tile.skip(int(k&7));continue;}
  Pb body=tile.bytes();
  Layer l;std::vector<Pb> features;Pb scan=body;
  while(scan.more()){
   const uint64_t t=scan.varint();const int field=int(t>>3),wire=int(t&7);
   if(field==1&&wire==2){l.name=scan.text();if(!want(l.name))break;}
   else if(field==2&&wire==2)features.push_back(scan.bytes());
   else if(field==3&&wire==2)l.keys.push_back(scan.text());
   else if(field==4&&wire==2)l.values.push_back(value(scan.bytes()));
   else if(field==5&&wire==0)l.extent=int(scan.varint());
   else scan.skip(wire);
  }
  if(!want(l.name)||l.extent<1)continue;
  for(Pb q:features){
   Feature f;
   while(q.more()){
    const uint64_t t=q.varint();const int field=int(t>>3),wire=int(t&7);
    if(field==2&&wire==2){Pb tags=q.bytes();while(tags.more()){const uint32_t a=uint32_t(tags.varint()),b=uint32_t(tags.varint());f.tags.push_back({a,b});}}
    else if(field==3&&wire==0)f.type=int(q.varint());
    else if(field==4&&wire==2)geometry(q.bytes(),f.paths);
    else q.skip(wire);
   }
   l.features.push_back(std::move(f));
  }
  out.push_back(std::move(l));
 }
 return out;
}
}}
