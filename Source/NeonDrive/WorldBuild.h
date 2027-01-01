#pragma once
// Makes a Real::City out of downloaded map tiles (OpenFreeMap, OpenMapTiles
// schema, z14) and terrain (z12 near, z9 to the horizon). The same tiles always
// give the same streets and houses, so neighbouring loads meet. Nothing here
// draws or downloads; World.java fetches the files.
//
// The folder holds v14_X_Y.pbf (unzipped) and tZ_X_Y.hgt: 256x256 little-endian
// int16 metres above the sea, row by row from the north. An empty file means
// there is nothing there.
#include "RealCity.h"
#include "VectorTile.h"
#include "WorldTown.h"
#include <algorithm>
#include <unordered_map>
#include <cstdio>
#include <map>
#include <unordered_map>

namespace ND { namespace Atlas {
constexpr double Pi=3.14159265358979323846,MetresLon=111320.0,MetresLat=110860.0;
constexpr int Zoom=14,Side=1<<Zoom,Extent=4096;
struct Tile {int x=0,y=0;bool operator<(const Tile& o)const{return x!=o.x?x<o.x:y<o.y;}bool operator==(const Tile& o)const{return x==o.x&&y==o.y;}};
inline double tileX(double lon,int z=Zoom){return (lon+180.0)/360.0*double(1<<z);}
inline double tileY(double lat,int z=Zoom){const double s=lat*Pi/180.0;return (1.0-std::asinh(std::tan(s))/Pi)*.5*double(1<<z);}
inline double lonOf(double x,int z=Zoom){return x/double(1<<z)*360.0-180.0;}
inline double latOf(double y,int z=Zoom){return std::atan(std::sinh(Pi*(1.0-2.0*y/double(1<<z))))*180.0/Pi;}
// Metres east and north of a middle, the same frame as the hand-made cities.
struct Frame {
 double lon=121.0,lat=25.0;
 double kx()const{return MetresLon*std::cos(lat*Pi/180.0);}
 float x(double Lon)const{return float((Lon-lon)*kx());}
 float z(double Lat)const{return float((Lat-lat)*MetresLat);}
 double lonAt(double X)const{return lon+X/kx();}
 double latAt(double Z)const{return lat+Z/MetresLat;}
 Tile tile(double X,double Z)const{return {int(tileX(lonAt(X))),int(tileY(latAt(Z)))};}
};
inline bool slurp(const std::string& path,std::vector<uint8_t>& out){
 FILE* f=std::fopen(path.c_str(),"rb");if(!f)return false;out.clear();uint8_t b[65536];size_t n;
 while((n=std::fread(b,1,sizeof b,f))>0){out.insert(out.end(),b,b+n);if(out.size()>(32u<<20))break;}
 std::fclose(f);return true;
}
inline std::string vectorName(const Tile& t){return "v14_"+std::to_string(t.x)+"_"+std::to_string(t.y)+".pbf";}
inline std::string demName(int z,int x,int y){return "t"+std::to_string(z)+"_"+std::to_string(x)+"_"+std::to_string(y)+".hgt";}

// Terrain at one zoom. A missing tile counts as the sea.
struct Dem {
 std::string dir;int z=12;std::map<std::pair<int,int>,std::vector<int16_t>> tiles;std::pair<int,int> last{-1,-1};const std::vector<int16_t>* lastTile=nullptr;int missing=0;
 const std::vector<int16_t>& get(int x,int y){
  const std::pair<int,int> k{x,y};if(k==last&&lastTile)return *lastTile;
  auto it=tiles.find(k);
  if(it==tiles.end()){
   std::vector<int16_t> v;std::vector<uint8_t> raw;
   if(slurp(dir+"/"+demName(z,x,y),raw)&&raw.size()==131072){v.resize(65536);std::memcpy(v.data(),raw.data(),raw.size());}else missing++;
   it=tiles.emplace(k,std::move(v)).first;
  }
  last=k;lastTile=&it->second;return it->second;
 }
 float pixel(int64_t px,int64_t py){const auto& t=get(int(px>>8),int(py>>8));return t.empty()?0.f:float(t[size_t(py&255)*256+size_t(px&255)]);}
 // Global pixel coordinates at this zoom.
 float at(double px,double py){
  px-=.5;py-=.5;const int64_t i=int64_t(std::floor(px)),j=int64_t(std::floor(py));const float u=float(px-i),v=float(py-j);
  const float a=pixel(i,j),b=pixel(i+1,j),c=pixel(i,j+1),d=pixel(i+1,j+1);
  return std::max(0.f,(a+(b-a)*u)*(1-v)+(c+(d-c)*u)*v); // Sea floors are not wanted.
 }
 float height(double lon,double lat){return at(tileX(lon,z)*256.0,tileY(lat,z)*256.0);}
};

// What one vector tile holds, in metres of the frame it was read for: global
// integer coordinates (tile*4096+pixel), so that neighbours meet exactly.
constexpr uint8_t Fast=16; // A motorway: nothing stands along it. See Edge::fast().
struct Line {std::vector<std::pair<int64_t,int64_t>> p;uint8_t kind,flags;int8_t layer;float width;};
struct Area {std::vector<std::vector<std::pair<int64_t,int64_t>>> rings;uint8_t cover;}; // A Zone.
struct House {std::vector<std::pair<int64_t,int64_t>> ring;float height,min;};
struct Named {std::vector<std::pair<int64_t,int64_t>> p;std::string name;};
struct Spot {int64_t x,y;uint8_t rank;}; // 1 city, 2 town, 3 village, 4 hamlet, 5 a part of a city.
struct Data {std::vector<Line> lines;std::vector<Area> areas;std::vector<House> houses;std::vector<Named> names;std::vector<Spot> places;std::array<uint16_t,Blocks*Blocks> shops{};};

// The part of a line inside the square 0..Extent, as pieces.
inline void clip(const Mvt::Path& in,std::vector<Mvt::Path>& out){
 Mvt::Path piece;auto flush=[&]{if(piece.size()>1)out.push_back(piece);piece.clear();};
 for(size_t i=0;i+1<in.size();i++){
  const double x0=in[i].x,y0=in[i].y,dx=in[i+1].x-x0,dy=in[i+1].y-y0;double a=0,b=1;bool gone=false;
  auto edge=[&](double p,double q){if(p==0){if(q<0)gone=true;return;}const double r=q/p;if(p<0){if(r>b)gone=true;else a=std::max(a,r);}else{if(r<a)gone=true;else b=std::min(b,r);}};
  edge(-dx,x0);edge(dx,Extent-x0);edge(-dy,y0);edge(dy,Extent-y0);
  if(gone){flush();continue;}
  const Mvt::Point s{int(std::lround(x0+a*dx)),int(std::lround(y0+a*dy))},e{int(std::lround(x0+b*dx)),int(std::lround(y0+b*dy))};
  if(!piece.empty()&&(piece.back().x!=s.x||piece.back().y!=s.y))flush();
  if(piece.empty())piece.push_back(s);
  if(e.x!=s.x||e.y!=s.y)piece.push_back(e);
  if(b<1)flush();
 }
 flush();
}
inline int roadKind(const std::string& c){
 return c=="motorway"||c=="trunk"?0:c=="primary"?1:c=="secondary"?2:c=="tertiary"?3:c=="minor"?4:c=="service"||c=="track"?5:-1;
}
inline Data parse(const Tile& t,const std::vector<uint8_t>& raw){
 Data d;
 const auto layers=Mvt::read(raw.data(),raw.size(),[](const std::string& n){return n=="transportation"||n=="transportation_name"||n=="building"||n=="water"||n=="landcover"||n=="landuse"||n=="park"||n=="place"||n=="poi";});
 for(const auto& l:layers){
  const double s=double(Extent)/l.extent;const int64_t ox=int64_t(t.x)*Extent,oy=int64_t(t.y)*Extent;
  auto G=[&](const Mvt::Point& p){return std::pair<int64_t,int64_t>{ox+std::llround(p.x*s),oy+std::llround(p.y*s)};};
  auto scaled=[&](const Mvt::Path& p){Mvt::Path q=p;for(auto& v:q){v.x=int(std::lround(v.x*s));v.y=int(std::lround(v.y*s));}return q;};
  for(const auto& f:l.features){
   if(l.name=="poi"){
    if(f.type==1)for(const auto& path:f.paths)for(const auto& v:path){const double x=v.x*s,y=v.y*s;if(x>=0&&y>=0&&x<Extent&&y<Extent){auto& n=d.shops[size_t(y*Blocks/Extent)*Blocks+size_t(x*Blocks/Extent)];if(n<65535)n++;}}
    continue;
   }
   if(l.name=="place"){
    const std::string c=l.str(f,"class");const int rank=c=="city"?1:c=="town"?2:c=="village"?3:c=="hamlet"||c=="isolated_dwelling"?4:c=="suburb"||c=="quarter"||c=="neighbourhood"||c=="borough"?5:0;
    // The same point stands in the margin of the tiles around; its own one has it.
    if(rank&&f.type==1)for(const auto& path:f.paths)for(const auto& v:path)if(v.x>=0&&v.y>=0&&v.x<l.extent&&v.y<l.extent){const auto q=G(v);d.places.push_back({q.first,q.second,uint8_t(rank)});}
    continue;
   }
   if(l.name=="transportation"&&f.type==2){
    const std::string class_=l.str(f,"class");const int kind=roadKind(class_);if(kind<0)continue;
    const std::string br=l.str(f,"brunnel");if(br=="ford")continue;
    const bool link=l.num(f,"ramp")>0,bridge=br=="bridge",tunnel=br=="tunnel";const int one=int(l.num(f,"oneway"));
    // As in real_city.py, true metres.
    constexpr float two[]={14,13,11,8.6f,7,5.2f},single[]={11,10.4f,7.6f,6.4f,5.2f,4.4f};
    const float w=link?(one?6.2f:8.f):one?single[kind]:two[kind];
    for(const auto& path:f.paths){
     std::vector<Mvt::Path> pieces;clip(scaled(path),pieces);
     for(auto& q:pieces){
      Line line;line.kind=uint8_t(kind);line.flags=uint8_t((one?1:0)|(bridge?2:0)|(tunnel?4:0)|(link?8:0)|(class_=="motorway"?Fast:0));line.layer=int8_t(std::clamp(l.num(f,"layer"),-5.0,5.0));line.width=w;
      for(const auto& v:q)line.p.push_back({ox+v.x,oy+v.y});
      if(one<0)std::reverse(line.p.begin(),line.p.end());
      d.lines.push_back(std::move(line));
     }
    }
   }else if(l.name=="transportation_name"&&f.type==2){
    std::string name=l.str(f,"name");if(name.empty()||name.size()>90)continue;
    for(const auto& path:f.paths){Named n;n.name=name;for(const auto& v:path)n.p.push_back(G(v));d.names.push_back(std::move(n));}
   }else if(l.name=="building"&&f.type==3){
    if(l.num(f,"hide_3d")>0)continue;
    const float h=float(l.num(f,"render_height",0)),low=float(l.num(f,"render_min_height",0));
    for(const auto& path:f.paths){
     if(path.size()<3)continue;
     double area=0,cx=0,cy=0;for(size_t i=0;i<path.size();i++){const auto& a=path[i];const auto& b=path[(i+1)%path.size()];area+=double(a.x)*b.y-double(b.x)*a.y;cx+=a.x;cy+=a.y;}
     if(area<=0)continue; // A courtyard.
     cx=cx/path.size()*s;cy=cy/path.size()*s;
     if(cx<0||cy<0||cx>=Extent||cy>=Extent)continue; // The neighbour has it.
     House house;house.height=h;house.min=low;for(const auto& v:path)house.ring.push_back(G(v));d.houses.push_back(std::move(house));
    }
   }else if(f.type==3){
    uint8_t cover=0;const std::string c=l.str(f,"class");
    if(l.name=="water"){if(c!="swimming_pool"&&l.num(f,"intermittent")<=0&&l.str(f,"brunnel")!="tunnel")cover=Water;}
    else if(l.name=="park")cover=c=="protected_area"?0:Green; // Whole counties are protected, villages and all.
    else if(l.name=="landcover")cover=c=="wood"||c=="wetland"?Green:c=="grass"?(l.str(f,"subclass")=="park"||l.str(f,"subclass")=="scrub"?Green:Lawn):c=="farmland"?Field:c=="sand"?Sand:0;
    else if(l.name=="landuse")cover=c=="residential"?Homes:c=="commercial"||c=="retail"?Trade:c=="industrial"||c=="garages"?Works:c=="school"||c=="university"||c=="college"||c=="hospital"||c=="kindergarten"?Campus:c=="pitch"||c=="track"||c=="playground"||c=="stadium"||c=="cemetery"||c=="railway"||c=="quarry"||c=="zoo"||c=="theme_park"||c=="dam"||c=="military"?Bare:0;
    if(!cover)continue;
    Area area;area.cover=cover;for(const auto& path:f.paths){area.rings.emplace_back();for(const auto& v:path)area.rings.back().push_back(G(v));}
    d.areas.push_back(std::move(area));
   }
  }
 }
 return d;
}

struct Request {
 std::string dir;double lon=121.0,lat=25.0; // Middle of the frame: it stays while the player is near.
 double atLon=121.0,atLat=25.0;             // Where the player is.
 int radius=2;float base=-1e9f;             // Height of y=0 in metres above the sea; chosen if not given.
};
struct Result {
 std::unique_ptr<Real::City> city;Request request;Tile middle;
 int tiles=0,missing=0,houses=0,invented=0;float base=0;
};
// Tiles read before are kept, so that moving on only reads the new row.
struct Cache {
 std::map<Tile,std::shared_ptr<const Data>> tiles;
 std::shared_ptr<const Data> get(const std::string& dir,const Tile& t){
  auto it=tiles.find(t);if(it!=tiles.end())return it->second;
  std::vector<uint8_t> raw;if(!slurp(dir+"/"+vectorName(t),raw))return nullptr;
  auto d=std::make_shared<const Data>(parse(t,raw));tiles[t]=d;return d;
 }
 void keep(const Tile& middle,int radius){
  for(auto it=tiles.begin();it!=tiles.end();)if(std::abs(it->first.x-middle.x)>radius||std::abs(it->first.y-middle.y)>radius)it=tiles.erase(it);else ++it;
 }
};

struct P2 {float x,z;};
// Ears cut off one after the other. The outline runs clockwise, x to the right
// and z up, as in the city files; triangles come out the other way round.
inline void earcut(const std::vector<P2>& c,std::vector<uint16_t>& out){
 std::vector<int> v(c.size());for(size_t i=0;i<v.size();i++)v[i]=int(v.size()-1-i); // Counter-clockwise now.
 auto cross=[&](int a,int b,int d){return (c[b].x-c[a].x)*(c[d].z-c[a].z)-(c[b].z-c[a].z)*(c[d].x-c[a].x);};
 size_t guard=c.size()*c.size()+8;
 for(size_t i=0;v.size()>3&&guard;guard--){
  const size_t n=v.size();const int a=v[(i+n-1)%n],b=v[i%n],d=v[(i+1)%n];
  bool ear=cross(a,b,d)>1e-6f;
  if(ear)for(int q:v){if(q==a||q==b||q==d)continue;if(cross(a,b,q)>=0&&cross(b,d,q)>=0&&cross(d,a,q)>=0){ear=false;break;}}
  if(ear){out.insert(out.end(),{uint16_t(a),uint16_t(b),uint16_t(d)});v.erase(v.begin()+std::ptrdiff_t(i%n));}else i++;
  i%=v.size();
 }
 // What is left, or what no ear could be found in (a crossed outline).
 for(size_t i=1;i+1<v.size();i++)out.insert(out.end(),{uint16_t(v[0]),uint16_t(v[i]),uint16_t(v[i+1])});
}
// Drops points that do not change the outline by more than tol.
inline void simplify(std::vector<P2>& c,float tol){
 bool again=true;
 while(again&&c.size()>3){again=false;
  for(size_t i=0;i<c.size()&&c.size()>3;i++){
   const P2 a=c[(i+c.size()-1)%c.size()],b=c[i],d=c[(i+1)%c.size()];const float vx=d.x-a.x,vz=d.z-a.z,l=std::hypot(vx,vz);
   const float off=l<.01f?std::hypot(b.x-a.x,b.z-a.z):std::abs((b.x-a.x)*vz-(b.z-a.z)*vx)/l;
   if(off<tol){c.erase(c.begin()+std::ptrdiff_t(i));again=true;}
  }
 }
}
inline uint32_t hash(int64_t a,int64_t b){uint64_t h=uint64_t(a)*0x9E3779B97F4A7C15ull^uint64_t(b)*0xC2B2AE3D27D4EB4Full;h^=h>>29;h*=0xBF58476D1CE4E5B9ull;return uint32_t(h>>32);}

// Where the tiles of a request lie.
inline std::vector<Tile> square(const Tile& middle,int radius){
 std::vector<Tile> out;for(int ring=0;ring<=radius;ring++)for(int i=-ring;i<=ring;i++)for(int j=-ring;j<=ring;j++)if(std::max(std::abs(i),std::abs(j))==ring)out.push_back({middle.x+i,middle.y+j});
 return out;
}

// The landmarks (Sights.h) that stand on these tiles, out of the way of the streets.
// Each is settled in metres counted from itself and from what the tiles say, near or far:
// whoever comes from another side finds it at the same spot. Where a tile beside it is
// missing it waits.
template<class Tiles> std::vector<Sights::Spot> sights(const Tiles& data,const Frame& frame,float x0,float z0,float x1,float z1){
 std::vector<Sights::Spot> out;
 for(auto s:Sights::within(frame.lon,frame.lat,x0,z0,x1,z1,Sights::Shift+10.f)){
  const auto& q=s.sight();const Frame own{q.lon,q.lat};const float R=std::hypot(s.w,s.d)+Sights::Shift+10.f;
  const Tile a=own.tile(-R,R),b=own.tile(R,-R);std::vector<Sights::Street> streets;bool whole=true;
  for(int i=a.x;i<=b.x;i++)for(int j=a.y;j<=b.y;j++){
   const Data* d=nullptr;for(const auto& t:data)if(t.first.x==i&&t.first.y==j)d=t.second.get();if(!d){whole=false;continue;}
   for(const auto& l:d->lines){if(l.kind>4||(l.flags&4))continue;
    for(size_t k=0;k+1<l.p.size();k++){
     const float ax=own.x(lonOf(double(l.p[k].first)/Extent)),bx=own.x(lonOf(double(l.p[k+1].first)/Extent));if(std::min(ax,bx)>R||std::max(ax,bx)<-R)continue;
     const float az=own.z(latOf(double(l.p[k].second)/Extent)),bz=own.z(latOf(double(l.p[k+1].second)/Extent));if(std::min(az,bz)>R||std::max(az,bz)<-R)continue;
     streets.push_back({ax,az,bx,bz,l.width*.5f+1.f});}}
  }
  if(!whole)continue;
  const float X=s.x,Z=s.z;s.x=s.z=0;if(!Sights::settle(s,streets))continue;s.x+=X;s.z+=Z;out.push_back(s);
 }
 return out;
}

// Returns null if the middle tile has not arrived yet.
inline std::unique_ptr<Result> build(const Request& r,Cache& cache){
 using Real::City;using Real::P3;
 const Frame frame{r.lon,r.lat};const Tile middle{int(tileX(r.atLon)),int(tileY(r.atLat))};
 auto result=std::make_unique<Result>();result->request=r;result->middle=middle;
 std::vector<std::pair<Tile,std::shared_ptr<const Data>>> data;
 cache.keep(middle,r.radius+1);
 for(const Tile& t:square(middle,r.radius)){auto d=cache.get(r.dir,t);if(d)data.push_back({t,d});else{if(t==middle)return nullptr;result->missing++;}}
 result->tiles=int(data.size());
 // A fixed order, whatever the way here.
 std::sort(data.begin(),data.end(),[](const auto& a,const auto& b){return a.first<b.first;});
 auto made=std::make_unique<City>();City& c=*made;

 // --- the ground
 const float west=frame.x(lonOf(middle.x-r.radius)),east=frame.x(lonOf(middle.x+r.radius+1));
 const float north=frame.z(latOf(middle.y-r.radius)),south=frame.z(latOf(middle.y+r.radius+1));
 const float x0=std::floor(west/125.f)*125.f,z0=std::floor(south/125.f)*125.f,x1=std::ceil(east/125.f)*125.f,z1=std::ceil(north/125.f)*125.f;
 constexpr float Cell=5.f;const int nx=int(std::lround((x1-x0)/Cell))+1,nz=int(std::lround((z1-z0)/Cell))+1;
 Dem dem;dem.dir=r.dir;dem.z=12;
 std::vector<float> H(size_t(nx)*nz);std::vector<uint8_t> cover(H.size(),0);
 {
  std::vector<double> px(nx);for(int i=0;i<nx;i++)px[i]=tileX(frame.lonAt(x0+i*Cell),12)*256.0;
  for(int j=0;j<nz;j++){const double py=tileY(frame.latAt(z0+j*Cell),12)*256.0;for(int i=0;i<nx;i++)H[size_t(j)*nx+i]=dem.at(px[i],py);}
 }
 // The satellite saw roofs; take the edge off them.
 {
  std::vector<float> tmp(H.size());constexpr int R=3;
  for(int pass=0;pass<2;pass++){
   for(int j=0;j<nz;j++){const float* in=&H[size_t(j)*nx];float sum=0;for(int i=-R;i<=R;i++)sum+=in[std::clamp(i,0,nx-1)];
    for(int i=0;i<nx;i++){tmp[size_t(j)*nx+i]=sum/(2*R+1);sum+=in[std::min(i+R+1,nx-1)]-in[std::max(i-R,0)];}}
   std::vector<float> sum(nx,0);for(int j=-R;j<=R;j++)for(int i=0;i<nx;i++)sum[i]+=tmp[size_t(std::clamp(j,0,nz-1))*nx+i];
   for(int j=0;j<nz;j++)for(int i=0;i<nx;i++){H[size_t(j)*nx+i]=sum[i]/(2*R+1);sum[i]+=tmp[size_t(std::min(j+R+1,nz-1))*nx+i]-tmp[size_t(std::max(j-R,0))*nx+i];}
  }
 }
 float lowest=*std::min_element(H.begin(),H.end());
 const float base=r.base>-1e8f?r.base:std::floor(lowest)-30.f;result->base=base;
 for(float& h:H)h=std::max(2.f,h-base);

 // Global tile coordinates to metres. Longitude is linear, latitude per point.
 auto mx=[&](int64_t gx){return frame.x(lonOf(double(gx)/Extent));};
 auto mz=[&](int64_t gy){return frame.z(latOf(double(gy)/Extent));};

 // --- water, woods and parks, and where people live
 std::vector<uint8_t> lived(H.size(),0); // lived: a Zone.
 {
  std::vector<float> cross;
  for(int want:{Homes,Works,Trade,Campus,Field,Lawn,Sand,Green,Bare,Water})for(const auto& [t,d]:data)for(const auto& a:d->areas)if(a.cover==want){
   struct Side {float x0,z0,x1,z1;};std::vector<Side> sides;float lo=1e9f,hi=-1e9f;
   for(const auto& ring:a.rings){
    if(ring.size()<3)continue;std::vector<P2> q;q.reserve(ring.size());for(const auto& v:ring)q.push_back({mx(v.first),mz(v.second)});
    for(size_t i=0;i<q.size();i++){const P2& u=q[i];const P2& v=q[(i+1)%q.size()];sides.push_back({u.x,u.z,v.x,v.z});lo=std::min(lo,u.z);hi=std::max(hi,u.z);}
   }
   // Only inside its own tile: the buffer belongs to the neighbour.
   const float ax=mx(int64_t(t.x)*Extent),bx=mx(int64_t(t.x+1)*Extent),az=mz(int64_t(t.y+1)*Extent),bz=mz(int64_t(t.y)*Extent);
   const int j0=std::max(0,int(std::ceil((std::max(lo,az)-z0)/Cell))),j1=std::min(nz-1,int(std::floor((std::min(hi,bz)-z0)/Cell)));
   for(int j=j0;j<=j1;j++){
    const float z=z0+j*Cell+.001f;cross.clear();for(const auto& s:sides)if((s.z0>z)!=(s.z1>z))cross.push_back(s.x0+(z-s.z0)/(s.z1-s.z0)*(s.x1-s.x0));
    std::sort(cross.begin(),cross.end());
    for(size_t k=0;k+1<cross.size();k+=2){
     const int i0=std::max(0,int(std::ceil((std::max(cross[k],ax)-x0)/Cell))),i1=std::min(nx-1,int(std::floor((std::min(cross[k+1],bx)-x0)/Cell)));
     for(int i=i0;i<=i1;i++){const size_t at=size_t(j)*nx+i;if(want>=Homes&&want<=Bare)lived[at]=uint8_t(want);else{cover[at]=uint8_t(want==Field?Fields:want==Sand?Sands:want==Lawn?Lawns:want);if(want==Field||want==Green)lived[at]=Open;}}
    }
   }
  }
 }
 // --- the bed of rivers and lakes. The satellite saw their banks and bridges
 // too: water is levelled over some hundred metres and lies a little lower, and
 // the land comes down to it as a beach instead of ending at a knife edge.
 std::vector<uint8_t> away; // Half squares to the nearest water, where there is any.
 if(std::find(cover.begin(),cover.end(),uint8_t(2))!=cover.end()){
  constexpr int R=12;constexpr uint8_t Away=8;std::vector<float> sum(H.size(),0),part(H.size(),0),line;
  for(size_t i=0;i<H.size();i++)if(cover[i]==2){sum[i]=H[i];part[i]=1;}
  // The mean height of the water around, as sums that slide along rows and columns.
  for(auto* f:{&sum,&part}){
   line.resize(std::max(nx,nz));
   for(int j=0;j<nz;j++){float* q=f->data()+size_t(j)*nx;double s=0;for(int i=0;i<R;i++)s+=q[i];for(int i=0;i<nx;i++){if(i+R<nx)s+=q[i+R];line[i]=float(s);if(i>=R)s-=q[i-R];}std::copy(line.begin(),line.begin()+nx,q);}
   std::vector<double> s(nx,0);std::vector<float> old(size_t(R+1)*nx,0);auto* q=f->data();
   for(int j=0;j<R;j++)for(int i=0;i<nx;i++)s[i]+=q[size_t(j)*nx+i];
   for(int j=0;j<nz;j++){float* keep=&old[size_t(j%(R+1))*nx];const float* gone=&old[size_t((j+1)%(R+1))*nx];
    for(int i=0;i<nx;i++){if(j+R<nz)s[i]+=q[size_t(j+R)*nx+i];keep[i]=q[size_t(j)*nx+i];q[size_t(j)*nx+i]=float(s[i]);if(j>=R)s[i]-=gone[i];}}
  }
  // How many squares it is to the water, aslant counted as one and a half.
  away.assign(H.size(),Away*2);for(size_t i=0;i<H.size();i++)if(cover[i]==2)away[i]=0;
  auto from=[&](size_t at,int i,int j,int du,int dv){if(i+du>=0&&i+du<nx&&j+dv>=0&&j+dv<nz)away[at]=std::min<int>(away[at],away[at+std::ptrdiff_t(dv)*nx+du]+(du&&dv?3:2));};
  for(int j=0;j<nz;j++)for(int i=0;i<nx;i++){const size_t at=size_t(j)*nx+i;if(away[at]){from(at,i,j,-1,0);from(at,i,j,0,-1);from(at,i,j,-1,-1);from(at,i,j,1,-1);}}
  for(int j=nz-1;j>=0;j--)for(int i=nx-1;i>=0;i--){const size_t at=size_t(j)*nx+i;if(away[at]){from(at,i,j,1,0);from(at,i,j,0,1);from(at,i,j,1,1);from(at,i,j,-1,1);}}
  for(size_t i=0;i<H.size();i++){
   if(away[i]>=Away*2||part[i]<.5f)continue;const float level=std::max(1.f,sum[i]/part[i]-.6f),d=away[i]*.5f*Cell;
   // Flat at the water, then steeper: .3 m at 5 m, 1.5 at 10, 3.5 at 15, 10 at 25.
   H[i]=away[i]?std::clamp(H[i],level+std::min(.2f,.04f*d),level+.3f+std::max(0.f,d-5.f)*(.14f+.018f*d)):level;
  }
 }
 // --- landmarks: level ground under each, dry where it stands in the water, running
 // out over some metres; the streets then follow that ground
 const std::vector<Sights::Spot> marks_=sights(data,frame,x0,z0,x1,z1);
 {
  auto around=[&](const Sights::Spot& s,float more,auto&& f){const float R=std::hypot(s.w,s.d)+more;
   for(int j=std::max(0,int((s.z-R-z0)/Cell)),j1=std::min(nz-1,int((s.z+R-z0)/Cell)+1);j<=j1;j++)for(int i=std::max(0,int((s.x-R-x0)/Cell)),i1=std::min(nx-1,int((s.x+R-x0)/Cell)+1);i<=i1;i++){const float d=s.away(x0+i*Cell,z0+j*Cell);if(d<more)f(size_t(j)*nx+i,d);}};
  std::vector<float> level;
  for(const auto& s:marks_){float sum=0,wet=-1;int n=0;around(s,Cell,[&](size_t k,float){sum+=H[k];n++;if(cover[k]==Water)wet=std::max(wet,H[k]);});const float y=std::max(n?sum/n:2.f,wet+1.6f);level.push_back(y);
   around(s,24.f,[&](size_t k,float d){if(cover[k]==Water&&d>6)return;float t=sat((d-6.f)/18.f);t=t*t*(3-2*t);H[k]=y+(H[k]-y)*t;});}
  for(size_t n=0;n<marks_.size();n++)around(marks_[n],6.f,[&](size_t k,float){H[k]=level[n];cover[k]=0;}); // Where two are neighbours each keeps its own.
 }
 auto cellOf=[&](float x,float z){return size_t(std::clamp(int((z-z0)/Cell+.5f),0,nz-1))*nx+size_t(std::clamp(int((x-x0)/Cell+.5f),0,nx-1));};
 auto ground=[&](float x,float z){
  const float u=std::clamp((x-x0)/Cell,0.f,nx-1.001f),v=std::clamp((z-z0)/Cell,0.f,nz-1.001f);const int i=int(u),j=int(v);const float s=u-i,t=v-j;
  const float* p=&H[size_t(j)*nx+i];return (p[0]*(1-s)+p[1]*s)*(1-t)+(p[nx]*(1-s)+p[nx+1]*s)*t;
 };

 // --- roads: a net of nodes, joined where lines share a point
 std::vector<const Line*> lines;
 {
  size_t drives=0;for(const auto& [t,d]:data)for(const auto& l:d->lines)drives+=l.kind==5?l.p.size():0;
  // Drives and yards: only near, and in a great city only right around.
  const int reach=drives>25000?0:1;
  for(const auto& [t,d]:data){const bool far=std::max(std::abs(t.x-middle.x),std::abs(t.y-middle.y))>reach;for(const auto& l:d->lines){const bool edge=std::max(std::abs(t.x-middle.x),std::abs(t.y-middle.y))>1;
   // In a great city the outer ring has only the streets one sees from there.
   if(!(far&&l.kind==5&&!(l.flags&6))&&!(reach==0&&edge&&l.kind>=4&&!(l.flags&6)))lines.push_back(&l);}}
 }
 auto key=[](int64_t x,int64_t y){return uint64_t(x)<<32^uint64_t(y);};
 std::unordered_map<uint64_t,int> use;use.reserve(400000);
 for(const Line* l:lines)for(size_t i=0;i<l->p.size();i++)use[key(l->p[i].first,l->p[i].second)]+=(i==0||i+1==l->p.size())?1:2;
 struct Way {std::vector<P2> p;int a=0,b=0;uint8_t kind,flags;int8_t layer;float width;int name=0;bool gone=false;};
 std::vector<Way> ways;std::vector<P2> nodes;std::unordered_map<uint64_t,int> nodeOf;
 auto node=[&](int64_t gx,int64_t gy){auto it=nodeOf.find(key(gx,gy));if(it!=nodeOf.end())return it->second;const int n=int(nodes.size());nodes.push_back({mx(gx),mz(gy)});nodeOf.emplace(key(gx,gy),n);return n;};
 for(const Line* l:lines){
  size_t from=0;
  for(size_t i=1;i<l->p.size();i++){
   // Cut at ends and wherever another line passes through this very point.
   if(i+1<l->p.size()&&use[key(l->p[i].first,l->p[i].second)]<=2)continue;
   Way w;w.kind=l->kind;w.flags=l->flags;w.layer=l->layer;w.width=l->width;
   w.a=node(l->p[from].first,l->p[from].second);w.b=node(l->p[i].first,l->p[i].second);
   for(size_t k=from;k<=i;k++){const P2 q{mx(l->p[k].first),mz(l->p[k].second)};if(w.p.empty()||std::hypot(q.x-w.p.back().x,q.z-w.p.back().z)>.3f)w.p.push_back(q);}
   from=i;
   if(w.p.size()<2){if(w.a==w.b)continue;w.p={nodes[w.a],nodes[w.b]};}
   ways.push_back(std::move(w));
  }
 }
 // A yard or a footpath across a landmark goes.
 if(!marks_.empty())ways.erase(std::remove_if(ways.begin(),ways.end(),[&](const Way& w){if(w.kind<5||(w.flags&4))return false;
  for(const auto& s:marks_)for(size_t k=0;k+1<w.p.size();k++)if(s.meets(w.p[k].x,w.p[k].z,w.p[k+1].x,w.p[k+1].z,w.width*.5f+1.5f))return true;return false;}),ways.end());
 std::vector<std::vector<int>> at(nodes.size());for(size_t i=0;i<ways.size();i++){at[ways[i].a].push_back(int(i));at[ways[i].b].push_back(int(i));}
 // --- loose ends: a tile is simplified on its own, so what meets may miss by a
 // metre or two. Such an end is welded on, or cuts the street it runs into.
 {
  auto cellKey=[](float x,float z){return uint64_t(uint32_t(int(std::floor(x/30))))<<32|uint32_t(int(std::floor(z/30)));};
  std::unordered_map<uint64_t,std::vector<std::pair<int,int>>> grid;
  auto enter=[&](int w,int k){const P2 a=ways[w].p[k],b=ways[w].p[k+1];const int i0=int(std::floor((std::min(a.x,b.x)-3)/30)),i1=int(std::floor((std::max(a.x,b.x)+3)/30)),j0=int(std::floor((std::min(a.z,b.z)-3)/30)),j1=int(std::floor((std::max(a.z,b.z)+3)/30));
   if((i1-i0)*(j1-j0)<200)for(int i=i0;i<=i1;i++)for(int j=j0;j<=j1;j++)grid[uint64_t(uint32_t(i))<<32|uint32_t(j)].push_back({w,k});};
  for(size_t w=0;w<ways.size();w++)for(size_t k=0;k+1<ways[w].p.size();k++)enter(int(w),int(k));
  const size_t count=nodes.size();
  for(size_t n=0;n<count;n++){
   if(at[n].size()!=1)continue;const int own=at[n][0];const P2 q=nodes[n];
   const auto it=grid.find(cellKey(q.x,q.z));if(it==grid.end())continue;
   float best=2.5f,bt=0;int bw=-1,bk=0;
   for(const auto& [w,k]:it->second){
    if(w==own||size_t(k)+1>=ways[w].p.size())continue;
    // A deck or a bore joins only its like, or the ramp that leads to it.
    const Way& a=ways[own];const Way& b=ways[w];if(a.layer!=b.layer&&!(a.flags&8)&&!(b.flags&8)&&std::abs(a.layer-b.layer)>1)continue;
    const P2 u=b.p[k],v=b.p[k+1];const float vx=v.x-u.x,vz=v.z-u.z,t=sat(((q.x-u.x)*vx+(q.z-u.z)*vz)/std::max(1e-4f,vx*vx+vz*vz)),d=std::hypot(q.x-u.x-t*vx,q.z-u.z-t*vz);
    if(d<best){best=d;bw=w;bk=k;bt=t;}
   }
   if(bw<0)continue;
   const P2 u=ways[bw].p[bk],v=ways[bw].p[bk+1],hit{u.x+bt*(v.x-u.x),u.z+bt*(v.z-u.z)};
   int to=-1;
   if(std::hypot(nodes[ways[bw].a].x-hit.x,nodes[ways[bw].a].z-hit.z)<4.f)to=ways[bw].a;
   else if(std::hypot(nodes[ways[bw].b].x-hit.x,nodes[ways[bw].b].z-hit.z)<4.f)to=ways[bw].b;
   else{
    to=int(nodes.size());nodes.push_back(hit);at.push_back({});
    Way rest=ways[bw];Way& first=ways[bw];
    rest.p.assign(1,hit);rest.p.insert(rest.p.end(),first.p.begin()+bk+1,first.p.end());rest.a=to;
    first.p.resize(bk+1);first.p.push_back(hit);const int far=first.b;first.b=to;
    const int r=int(ways.size());for(int& k:at[far])if(k==bw){k=r;break;}
    at[to]={bw,r};ways.push_back(std::move(rest));
    for(size_t k=0;k+1<ways[r].p.size();k++)enter(r,int(k));
   }
   if(to==int(n))continue;
   Way& w=ways[own];if(w.a==int(n)){w.a=to;w.p.front()=nodes[to];}else{w.b=to;w.p.back()=nodes[to];}
   at[to].push_back(own);at[n].clear();
  }
 }
 // --- names: a way takes the name of a named line that runs along its middle
 std::vector<std::string> names{""};
 {
  std::unordered_map<std::string,int> index{{"",0}};
  struct Bit {P2 a,b;int name;};std::unordered_map<uint64_t,std::vector<Bit>> grid;
  auto cellKey=[&](int i,int j){return uint64_t(uint32_t(i))<<32|uint32_t(j);};
  for(const auto& [t,d]:data)for(const auto& n:d->names){
   auto it=index.find(n.name);if(it==index.end()){if(names.size()>30000)continue;it=index.emplace(n.name,int(names.size())).first;names.push_back(n.name);}
   for(size_t i=0;i+1<n.p.size();i++){
    const Bit bit{{mx(n.p[i].first),mz(n.p[i].second)},{mx(n.p[i+1].first),mz(n.p[i+1].second)},it->second};
    const int i0=int(std::floor((std::min(bit.a.x,bit.b.x)-4)/50)),i1=int(std::floor((std::max(bit.a.x,bit.b.x)+4)/50)),j0=int(std::floor((std::min(bit.a.z,bit.b.z)-4)/50)),j1=int(std::floor((std::max(bit.a.z,bit.b.z)+4)/50));
    if((i1-i0)*(j1-j0)<400)for(int u=i0;u<=i1;u++)for(int v=j0;v<=j1;v++)grid[cellKey(u,v)].push_back(bit);
   }
  }
  for(auto& w:ways){
   const size_t m=w.p.size()/2;const P2 a=w.p[m-1],b=w.p[m];const P2 q{(a.x+b.x)*.5f,(a.z+b.z)*.5f};
   const auto it=grid.find(cellKey(int(std::floor(q.x/50)),int(std::floor(q.z/50))));if(it==grid.end())continue;
   float best=4.f;for(const auto& s:it->second){const float vx=s.b.x-s.a.x,vz=s.b.z-s.a.z,t=sat(((q.x-s.a.x)*vx+(q.z-s.a.z)*vz)/std::max(1e-4f,vx*vx+vz*vz));const float d=std::hypot(q.x-s.a.x-t*vx,q.z-s.a.z-t*vz);if(d<best){best=d;w.name=s.name;}}
  }
 }
 // --- join what was only cut by a tile or by a change that does not matter
 {
  auto same=[&](const Way& a,const Way& b){return a.kind==b.kind&&a.flags==b.flags&&a.layer==b.layer&&a.name==b.name&&std::abs(a.width-b.width)<.1f;};
  auto length=[](const Way& w){float l=0;for(size_t i=0;i+1<w.p.size();i++)l+=std::hypot(w.p[i+1].x-w.p[i].x,w.p[i+1].z-w.p[i].z);return l;};
  std::vector<float> run(ways.size());for(size_t i=0;i<ways.size();i++)run[i]=length(ways[i]);
  for(size_t n=0;n<nodes.size();n++){
   if(at[n].size()!=2)continue;const int i=at[n][0],j=at[n][1];if(i==j)continue;
   Way& a=ways[i];Way& b=ways[j];if(!same(a,b)||run[i]+run[j]>600.f)continue;
   const bool one=a.flags&1;
   if(one){if(!((a.b==int(n)&&b.a==int(n))||(a.a==int(n)&&b.b==int(n))))continue;}
   Way* head=&a;Way* tail=&b;int hi=i,ti=j;
   if(one&&a.a==int(n)){std::swap(head,tail);std::swap(hi,ti);}
   else if(!one){
    if(head->b!=int(n)){std::reverse(head->p.begin(),head->p.end());std::swap(head->a,head->b);}
    if(tail->a!=int(n)){std::reverse(tail->p.begin(),tail->p.end());std::swap(tail->a,tail->b);}
   }
   if(head->a==tail->b)continue; // Would close into a ring.
   head->p.insert(head->p.end(),tail->p.begin()+1,tail->p.end());const int far=tail->b;head->b=far;tail->gone=true;tail->p.clear();run[hi]+=run[ti];
   for(int& k:at[far])if(k==ti)k=hi;
   at[n].clear();
  }
 }
 // --- points every 8 m
 struct Road {std::vector<int> ids;uint8_t kind,flags;int8_t layer;float width;int name;};
 std::vector<Road> roads;std::vector<P2> pts;std::vector<int> pointOf(nodes.size(),-1);
 auto end=[&](int n){if(pointOf[n]<0){pointOf[n]=int(pts.size());pts.push_back(nodes[n]);}return pointOf[n];};
 for(const auto& w:ways){
  if(w.gone)continue;
  std::vector<float> run{0};for(size_t i=1;i<w.p.size();i++)run.push_back(run.back()+std::hypot(w.p[i].x-w.p[i-1].x,w.p[i].z-w.p[i-1].z));
  const float L=run.back();if(L<.6f)continue;
  // A stub of a drive that leads nowhere is not worth a triangle.
  if(w.kind==5&&L<12.f&&(at[w.a].size()<2||at[w.b].size()<2))continue;
  const int steps=std::min(400,std::max(1,int(std::ceil(L/8.f))));
  Road road{{},w.kind,w.flags,w.layer,w.width,w.name};road.ids.reserve(steps+1);road.ids.push_back(end(w.a));
  size_t k=0;for(int s=1;s<steps;s++){const float d=L*s/steps;while(k+2<w.p.size()&&run[k+1]<d)k++;const float t=sat((d-run[k])/std::max(1e-4f,run[k+1]-run[k]));road.ids.push_back(int(pts.size()));pts.push_back({w.p[k].x+t*(w.p[k+1].x-w.p[k].x),w.p[k].z+t*(w.p[k+1].z-w.p[k].z)});}
  road.ids.push_back(end(w.b));roads.push_back(std::move(road));
 }
 // --- heights of the roads
 const size_t P=pts.size();std::vector<float> G(P),y(P),far_(P,1e9f),need(P,0),deep(P,0);std::vector<uint8_t> free_(P,1),deck(P,0),bore(P,0);
 std::vector<std::vector<std::pair<int,float>>> link(P);
 for(size_t i=0;i<P;i++)G[i]=ground(pts[i].x,pts[i].z);
 for(const auto& e:roads){
  const bool bridge=e.flags&2,tunnel=e.flags&4;
  for(size_t i=0;i<e.ids.size();i++){
   const int p=e.ids[i];
   if(!bridge&&!tunnel)free_[p]=0;
   if(bridge){deck[p]=1;need[p]=std::max(need[p],6.f*std::max(1,int(e.layer)));}
   if(tunnel){bore[p]=1;deep[p]=std::max(deep[p],6.f);}
   if(i){const int q=e.ids[i-1];const float l=std::hypot(pts[p].x-pts[q].x,pts[p].z-pts[q].z);link[p].push_back({q,l});link[q].push_back({p,l});}
  }
 }
 y=G;
 // Ground streets: take out the last bumps along them.
 {
  std::vector<float> next=y;
  for(int it=0;it<6;it++){for(size_t i=0;i<P;i++)if(!free_[i]&&link[i].size()==2)next[i]=.5f*y[i]+.25f*(y[link[i][0].first]+y[link[i][1].first]);y=next;}
 }
 // Decks and bores: straight between where they leave the ground.
 {
  std::vector<std::pair<float,int>> heap;auto more=[](const std::pair<float,int>& a,const std::pair<float,int>& b){return a.first>b.first;};
  for(size_t i=0;i<P;i++)if(!free_[i]){far_[i]=0;for(const auto& q:link[i])if(free_[q.first]){heap.push_back({0,int(i)});break;}}
  std::make_heap(heap.begin(),heap.end(),more);std::vector<int> order;std::vector<float> from(P,0);for(size_t i=0;i<P;i++)from[i]=y[i];
  while(!heap.empty()){
   std::pop_heap(heap.begin(),heap.end(),more);const auto [d,i]=heap.back();heap.pop_back();if(d>far_[i])continue;
   if(free_[i])order.push_back(i);
   for(const auto& q:link[i])if(free_[q.first]&&d+q.second<far_[q.first]){far_[q.first]=d+q.second;y[q.first]=y[i];heap.push_back({far_[q.first],q.first});std::push_heap(heap.begin(),heap.end(),more);}
  }
  for(int it=0;it<300;it++){
   float moved=0;
   for(int i:order){float sum=0,w=0;for(const auto& q:link[i]){const float k=1.f/std::max(1.f,q.second);sum+=y[q.first]*k;w+=k;}if(w>0){const float v=y[i]+1.6f*(sum/w-y[i]);moved=std::max(moved,std::abs(v-y[i]));y[i]=v;}}
   if(moved<.05f)break;
  }
  for(int i:order){
   // No way out to the ground in these tiles: the deck stays up.
   const float d=far_[i];
   if(deck[i]){const bool water=cover[cellOf(pts[i].x,pts[i].z)]==2;y[i]=std::max(y[i],G[i]+std::min(water?std::max(8.f,need[i]):need[i],d*.075f));}
   else if(bore[i])y[i]=std::max(2.f,std::min(y[i],G[i]-std::min(deep[i],d*.075f)));
  }
  // A deck that nothing reaches from the ground.
  for(size_t i=0;i<P;i++)if(free_[i]&&far_[i]>=1e9f)y[i]=G[i]+(deck[i]?need[i]:0);
 }
 // --- streets that lie over one another on the map: carriageways side by side and
 // ramps come to one height, decks clear what they cross, bores go under it
 {
  struct Near{int p,a,b;float t;};std::vector<Near> ties,over;
  struct Piece{int e,i;};std::unordered_map<int64_t,std::vector<Piece>> squares;constexpr float S=40.f;
  auto key=[](int u,int v){return int64_t(u)<<32^uint32_t(v);};
  for(size_t e=0;e<roads.size();e++)for(size_t i=0;i+1<roads[e].ids.size();i++){const P2 a=pts[roads[e].ids[i]],b=pts[roads[e].ids[i+1]];
   for(int u=int(std::floor((std::min(a.x,b.x)-16)/S));u<=int(std::floor((std::max(a.x,b.x)+16)/S));u++)for(int v=int(std::floor((std::min(a.z,b.z)-16)/S));v<=int(std::floor((std::max(a.z,b.z)+16)/S));v++)squares[key(u,v)].push_back({int(e),int(i)});}
  // All pairs, once: a point of one street over a piece of another.
  struct Pair{Near n;int e,f;bool across;};std::vector<Pair> pairs;
  for(size_t e=0;e<roads.size();e++)for(size_t i=0;i<roads[e].ids.size();i++){
   const int p=roads[e].ids[i];const P2 c=pts[p];const auto hit=squares.find(key(int(std::floor(c.x/S)),int(std::floor(c.z/S))));if(hit==squares.end())continue;
   const P2 u=pts[roads[e].ids[i?i-1:0]],w=pts[roads[e].ids[std::min(i+1,roads[e].ids.size()-1)]];
   for(const auto& q:hit->second){if(q.e==int(e))continue;const auto& f=roads[q.e];const int A=f.ids[q.i],B=f.ids[q.i+1];if(A==p||B==p)continue;
    const P2 a=pts[A],b=pts[B];const float vx=b.x-a.x,vz=b.z-a.z,l2=std::max(1e-3f,vx*vx+vz*vz);float t=((c.x-a.x)*vx+(c.z-a.z)*vz)/l2;if(t<-.35f||t>1.35f)continue;t=sat(t);
    const float d=std::hypot(c.x-a.x-t*vx,c.z-a.z-t*vz);if(d>(roads[e].width+f.width)*.5f+.5f)continue;
    const float dx=w.x-u.x,dz=w.z-u.z,turn=std::abs(dx*vz-dz*vx)/std::max(1e-3f,std::sqrt((dx*dx+dz*dz)*l2));pairs.push_back({{p,A,B,t},int(e),q.e,turn>.42f});}
  }
  auto level=[&](const Road& r){return r.flags&2?std::max(1,int(r.layer)):r.flags&4?std::min(-1,int(r.layer)):0;};
  constexpr float Room=4.6f,Rise=.085f;std::vector<std::pair<float,int>> heap;
  for(int round=0;round<6;round++){
   ties.clear();
   for(const auto& q:pairs){const float d=y[q.n.p]-(y[q.n.a]*(1-q.n.t)+y[q.n.b]*q.n.t);const int le=level(roads[q.e]),lf=level(roads[q.f]);
    if(le==lf?std::abs(d)<(le?4.2f:7.f):!q.across&&std::abs(d)<3.6f)ties.push_back(q.n);}
   for(int it=0;it<70;it++){
    for(const auto& q:ties){const float d=y[q.p]-(y[q.a]*(1-q.t)+y[q.b]*q.t);y[q.p]-=.3f*d;y[q.a]+=.3f*d*(1-q.t);y[q.b]+=.3f*d*q.t;}
    if(it%7==6&&it<50)for(const auto& q:ties)if(link[q.p].size()==2)y[q.p]=.6f*y[q.p]+.2f*(y[link[q.p][0].first]+y[link[q.p][1].first]);
   }
   // Up, or down, and the slope that leads there with it.
   if(round<5)for(int way:{1,-1}){ // The last round only evens out.
    heap.clear();
    for(const auto& q:pairs){const int le=level(roads[q.e]),lf=level(roads[q.f]);if(le==lf||(!q.across&&std::abs(y[q.n.p]-(y[q.n.a]*(1-q.n.t)+y[q.n.b]*q.n.t))<3.6f))continue;
     const float other=y[q.n.a]*(1-q.n.t)+y[q.n.b]*q.n.t;
     // The one that is off the ground gives way: a deck upwards, a bore downwards.
     if(way>0&&std::max(le,lf)>0){if(le>lf){if(y[q.n.p]<other+Room)heap.push_back({other+Room,q.n.p});}else if(other<y[q.n.p]+Room){heap.push_back({y[q.n.p]+Room,q.n.a});heap.push_back({y[q.n.p]+Room,q.n.b});}}
     if(way<0&&std::max(le,lf)<=0){if(le<lf){if(y[q.n.p]>other-Room)heap.push_back({other-Room,q.n.p});}else if(other>y[q.n.p]-Room){heap.push_back({y[q.n.p]-Room,q.n.a});heap.push_back({y[q.n.p]-Room,q.n.b});}}
    }
    for(size_t i=0;i<heap.size()&&i<4000000;i++){const auto [h,p]=heap[i];if(way>0?h<=y[p]+.01f:h>=y[p]-.01f)continue;y[p]=h;for(const auto& q:link[p]){const float g=h-way*Rise*q.second;if(way>0?g>y[q.first]+.01f:g<y[q.first]-.01f)heap.push_back({g,q.first});}}
   }
  }
  for(size_t i=0;i<P;i++)y[i]=std::max(y[i],1.5f);
 }
 // --- the ground meets the streets that run on it
 {
  std::vector<float> near_(H.size(),1e9f),T(H.size(),0);
  for(const auto& e:roads){
   if(e.flags&6)continue;const float reach=e.width*.5f+14.f;
   for(size_t i=0;i+1<e.ids.size();i++){
    const P2 a=pts[e.ids[i]],b=pts[e.ids[i+1]];const float ya=y[e.ids[i]],yb=y[e.ids[i+1]],vx=b.x-a.x,vz=b.z-a.z,l2=std::max(1e-3f,vx*vx+vz*vz);
    const int i0=std::max(0,int((std::min(a.x,b.x)-reach-x0)/Cell)),i1=std::min(nx-1,int((std::max(a.x,b.x)+reach-x0)/Cell)+1),j0=std::max(0,int((std::min(a.z,b.z)-reach-z0)/Cell)),j1=std::min(nz-1,int((std::max(a.z,b.z)+reach-z0)/Cell)+1);
    for(int v=j0;v<=j1;v++)for(int u=i0;u<=i1;u++){
     const float X=x0+u*Cell-a.x,Z=z0+v*Cell-a.z,t=sat((X*vx+Z*vz)/l2),ex=X-t*vx,ez=Z-t*vz,d2=ex*ex+ez*ez;const size_t at_=size_t(v)*nx+u;const float limit=near_[at_]+e.width*.5f;
     if(limit>0&&d2<limit*limit){near_[at_]=std::sqrt(d2)-e.width*.5f;T[at_]=ya+t*(yb-ya);}
    }
   }
  }
  for(size_t i=0;i<H.size();i++)if(near_[i]<13.5f){float k=cover[i]==2?sat(near_[i]/3.f):!away.empty()&&away[i]<=5?sat((near_[i]-2.f)/4.f):sat((near_[i]-4.5f)/9.f); // A street beside the water lifts neither it nor its bank.
   k=k*k*(3-2*k);H[i]=std::max(1.f,(T[i]-.12f)*(1-k)+H[i]*k);}
  // What lies between four of these heights is drawn flat, and where two streets
  // run side by side on a slope only the nearer one was asked. So every height
  // a street touches, and its neighbours, go below the lowest street there.
  for(const auto& e:roads){
   if(e.flags&4)continue;const float reach=e.width*.5f+Cell*1.45f,under=e.flags&2?.35f:.10f;
   for(size_t i=0;i+1<e.ids.size();i++){
    const P2 a=pts[e.ids[i]],b=pts[e.ids[i+1]];const float ya=y[e.ids[i]],yb=y[e.ids[i+1]],vx=b.x-a.x,vz=b.z-a.z,l2=std::max(1e-3f,vx*vx+vz*vz);
    const int i0=std::max(0,int((std::min(a.x,b.x)-reach-x0)/Cell)),i1=std::min(nx-1,int((std::max(a.x,b.x)+reach-x0)/Cell)+1),j0=std::max(0,int((std::min(a.z,b.z)-reach-z0)/Cell)),j1=std::min(nz-1,int((std::max(a.z,b.z)+reach-z0)/Cell)+1);
    for(int v=j0;v<=j1;v++)for(int u=i0;u<=i1;u++){
     const size_t at_=size_t(v)*nx+u;if(cover[at_]==2)continue;
     const float X=x0+u*Cell-a.x,Z=z0+v*Cell-a.z,t=sat((X*vx+Z*vz)/l2),ex=X-t*vx,ez=Z-t*vz;if(ex*ex+ez*ez>reach*reach)continue;
     // Beyond an end the street goes on in its own slope, so that corners agree.
     const float on=(X*vx+Z*vz)/l2,past=std::clamp(on,-.6f,1.6f);
     H[at_]=std::min(H[at_],std::max(1.f,std::min(ya+t*(yb-ya),ya+past*(yb-ya))-under));
    }
   }
  }
 }
 // --- how much of a town it is, block by block. From the tiles alone, so that
 // whoever comes the other way finds the same.
 const Country land=country(r.atLon,r.atLat);const int across_=(2*r.radius+1)*Blocks;
 const int64_t gx0=int64_t(middle.x-r.radius)*Extent,gy0=int64_t(middle.y-r.radius)*Extent;constexpr int64_t Part=Extent/Blocks;
 std::vector<Block> blocks(size_t(across_)*across_);const float side_=(east-west)/across_,km2=side_*side_*1e-6f;
 auto blockAt=[&](int64_t gx,int64_t gy){return size_t(std::clamp<int64_t>((gy-gy0)/Part,0,across_-1))*across_+size_t(std::clamp<int64_t>((gx-gx0)/Part,0,across_-1));};
 // From metres: north is up, and within so few tiles latitude runs evenly enough.
 auto blockOf=[&](float x,float z){return size_t(std::clamp(int((north-z)/(north-south)*across_),0,across_-1))*across_+size_t(std::clamp(int((x-west)/side_),0,across_-1));};
 {
  std::vector<Block> raw(blocks.size());const double unit=(east-west)/double((2*r.radius+1)*Extent);
  for(const auto& [t,d]:data){
   for(const auto& l:d->lines){
    if(l.kind>4||(l.flags&(8|Fast)))continue;
    for(size_t i=0;i+1<l.p.size();i++){const double dx=double(l.p[i+1].first-l.p[i].first),dy=double(l.p[i].second-l.p[i+1].second);const float len=float(std::hypot(dx,dy)*unit);if(len<.5f)continue;
     const int n=1+int(len/130.f);const float turn=4*float(std::atan2(dy,dx)),share=len/n*.001f/km2*(l.flags&1?.6f:1.f);
     for(int k=0;k<n;k++){auto& b=raw[blockAt(l.p[i].first+int64_t(dx*(k+.5)/n),l.p[i].second-int64_t(dy*(k+.5)/n))];b.streets+=share;b.c4+=share*std::cos(turn);b.s4+=share*std::sin(turn);}}
   }
   for(int j=0;j<Blocks;j++)for(int i=0;i<Blocks;i++)raw[blockAt(int64_t(t.x)*Extent+i*Part,int64_t(t.y)*Extent+j*Part)].shops+=d->shops[size_t(j)*Blocks+i]/km2;
   for(const auto& h:d->houses){
    auto& b=raw[blockAt(h.ring[0].first,h.ring[0].second)];double a=0;for(size_t i=0;i<h.ring.size();i++){const auto& u=h.ring[i];const auto& v=h.ring[(i+1)%h.ring.size()];a+=double(u.first-h.ring[0].first)*double(v.second-h.ring[0].second)-double(v.first-h.ring[0].first)*double(u.second-h.ring[0].second);}
    const float area_=float(std::abs(a)*.5*unit*unit);b.houses++;b.roofs+=area_;if(h.height>0&&std::abs(h.height-5.f)>.01f&&area_>150){b.high+=h.height;b.weight++;}
   }
   for(const auto& q:d->places)if(q.rank<=2||q.rank==5)raw[blockAt(q.x,q.y)].town+=q.rank==5?.5f:1.f;
  }
  for(int j=0;j<across_;j++)for(int i=0;i<across_;i++){
   Block& b=blocks[size_t(j)*across_+i];float all=0;
   for(int v=-1;v<=1;v++)for(int u=-1;u<=1;u++){if(i+u<0||j+v<0||i+u>=across_||j+v>=across_)continue;const auto& q=raw[size_t(j+v)*across_+i+u];const float w=(u?1.f:2.f)*(v?1.f:2.f);all+=w;
    b.streets+=w*q.streets;b.shops+=w*q.shops;b.c4+=w*q.c4;b.s4+=w*q.s4;b.houses+=w*q.houses;b.roofs+=w*q.roofs;b.high+=q.high;b.weight+=q.weight;b.town+=w*q.town;}
   b.streets/=all;b.shops/=all;b.houses/=all;b.roofs/=all;const float near_=std::min(1.f,b.town/all*2);
   b.town=sat(.62f*sat((b.streets-1.6f)/6.5f)+.55f*sat(b.shops/220.f)+.12f*near_+.25f*sat(b.roofs*1e-6f/km2/.22f));
   // The map knows the houses here: eight to a kilometre of street, or much of
   // the ground. In China and Korea a few large ones are often all there is;
   // what is made up then stands between them.
   const bool big=land==China||land==Korea;b.mapped=b.houses>std::max(1.5f,b.streets*km2*(big?40.f:8.f))||b.roofs*1e-6f>(big?.11f:.07f)*km2;
  }
 }
 // --- houses
 struct Made {std::vector<P2> ring;float base,top,front;uint32_t seed;};
 std::vector<Made> houses;
 // Segments of road by 40 m squares, so that no house stands in a street.
 std::unordered_map<uint64_t,std::vector<std::array<float,5>>> taken;
 // Points of road by the same squares, with their height, for houses that lie across one.
 std::unordered_map<uint64_t,std::vector<std::array<float,3>>> marks;
 auto square_=[](float x,float z){return uint64_t(uint32_t(int(std::floor(x/40))))<<32|uint32_t(int(std::floor(z/40)));};
 for(const auto& e:roads){
  if(e.flags&4)continue;const float half=e.width*.5f;
  for(int p:e.ids)marks[square_(pts[p].x,pts[p].z)].push_back({pts[p].x,pts[p].z,y[p]});
  for(size_t i=0;i+1<e.ids.size();i++){
   const P2 a=pts[e.ids[i]],b=pts[e.ids[i+1]];const float r_=half+3;
   for(int u=int(std::floor((std::min(a.x,b.x)-r_)/40));u<=int(std::floor((std::max(a.x,b.x)+r_)/40));u++)for(int v=int(std::floor((std::min(a.z,b.z)-r_)/40));v<=int(std::floor((std::max(a.z,b.z)+r_)/40));v++)
    taken[uint64_t(uint32_t(u))<<32|uint32_t(v)].push_back({a.x,a.z,b.x,b.z,half});
  }
 }
 auto onRoad=[&](float x,float z,float room){
  const auto it=taken.find(square_(x,z));if(it==taken.end())return false;
  for(const auto& s:it->second){const float vx=s[2]-s[0],vz=s[3]-s[1],t=sat(((x-s[0])*vx+(z-s[1])*vz)/std::max(1e-4f,vx*vx+vz*vz));if(std::hypot(x-s[0]-t*vx,z-s[1]-t*vz)<s[4]+room)return true;}
  return false;
 };
 auto area=[](const std::vector<P2>& q){float a=0;for(size_t i=0;i<q.size();i++){const P2& u=q[i];const P2& v=q[(i+1)%q.size()];a+=u.x*v.z-v.x*u.z;}return a*.5f;};
 auto add=[&](std::vector<P2>& q,float height,float low,uint32_t seed,bool known){
  float lo=1e9f,hi=-1e9f,sum=0;for(const P2& p:q){const float g=ground(p.x,p.z);lo=std::min(lo,g);hi=std::max(hi,g);sum+=g;}
  const float mean=sum/q.size();float b=lo-1.f,top=mean+height;if(low>0)b=mean+low;
  if(top-hi<2.f)top=hi+2.6f;
  houses.push_back({std::move(q),b,top,hi,(seed<<4)|uint32_t(known)});
 };
 // Whether a street runs through the inside of this outline below its roof.
 auto across=[&](const std::vector<P2>& q,float top){
  float ax=1e9f,az=1e9f,bx=-1e9f,bz=-1e9f;for(const P2& p:q){ax=std::min(ax,p.x);bx=std::max(bx,p.x);az=std::min(az,p.z);bz=std::max(bz,p.z);}
  if(bx-ax>600||bz-az>600)return true;
  for(int u=int(std::floor(ax/40));u<=int(std::floor(bx/40));u++)for(int v=int(std::floor(az/40));v<=int(std::floor(bz/40));v++){
   const auto it=marks.find(uint64_t(uint32_t(u))<<32|uint32_t(v));if(it==marks.end())continue;
   for(const auto& m:it->second){
    if(m[2]>top+1.f)continue;bool in=false;for(size_t k=0,j=q.size()-1;k<q.size();j=k++)if((q[k].z>m[1])!=(q[j].z>m[1])&&m[0]<(q[j].x-q[k].x)*(m[1]-q[k].z)/(q[j].z-q[k].z)+q[k].x)in=!in;
    if(in)return true;
   }
  }
  return false;
 };
 const Tile inner=middle;
 std::vector<int> count(data.size(),0);
 std::vector<uint8_t> built(H.size(),0); // Where a house stands already, for those that are made up.
 auto stamp=[&](const std::vector<P2>& q){
  float lo=1e9f,hi=-1e9f;for(const P2& p:q){lo=std::min(lo,p.z);hi=std::max(hi,p.z);const size_t at_=cellOf(p.x,p.z);built[at_]=1;}
  for(int j=std::max(0,int(std::ceil((lo-z0)/Cell))),j1=std::min(nz-1,int((hi-z0)/Cell));j<=j1;j++){
   const float z=z0+j*Cell+.001f;float cut[16];int n=0;for(size_t i=0;i<q.size()&&n<16;i++){const P2& u=q[i];const P2& v=q[(i+1)%q.size()];if((u.z>z)!=(v.z>z))cut[n++]=u.x+(z-u.z)/(v.z-u.z)*(v.x-u.x);}
   std::sort(cut,cut+n);for(int k=0;k+1<n;k+=2)for(int i=std::max(0,int(std::ceil((cut[k]-x0)/Cell-.3f))),i1=std::min(nx-1,int((cut[k+1]-x0)/Cell+.3f));i<=i1;i++)built[size_t(j)*nx+i]=1;
  }
 };
 for(size_t n=0;n<data.size();n++){
  const bool outer=std::max(std::abs(data[n].first.x-inner.x),std::abs(data[n].first.y-inner.y))>1;
  for(const auto& h:data[n].second->houses){
   std::vector<P2> q;q.reserve(h.ring.size());for(const auto& v:h.ring)q.push_back({mx(v.first),mz(v.second)});
   float a=area(q);if(std::abs(a)<22.f)continue;
   {bool way=false;for(const auto& s:marks_)way=way||(std::abs(q[0].x-s.x)<600&&std::abs(q[0].z-s.z)<600&&s.clears(int(q.size()),[&](int i){return std::array<float,2>{q[i].x,q[i].z};}));if(way)continue;} // A landmark stands here.
   if(outer&&std::abs(a)<150.f&&h.height<15.f)continue;
   count[n]++;
   if(a>0)std::reverse(q.begin(),q.end()); // Clockwise.
   simplify(q,.9f);if(q.size()<3||q.size()>200)continue;
   float cx=0,cz=0;for(const P2& p:q){cx+=p.x/q.size();cz+=p.z/q.size();}
   bool bad=onRoad(cx,cz,.3f);int in=0;for(const P2& p:q)in+=onRoad(p.x,p.z,0);if(bad&&h.min<4.f)continue;if(in*2>int(q.size())&&h.min<4.f)continue;
   // Pull corners that reach into a street back towards the middle.
   if(in&&h.min<4.f){for(P2& p:q)for(int k=0;k<6&&onRoad(p.x,p.z,0);k++){p.x+=(cx-p.x)*.2f;p.z+=(cz-p.z)*.2f;}a=area(q);if(std::abs(a)<22.f)continue;}
   const uint32_t seed=hash(h.ring[0].first,h.ring[0].second);
   float height=h.height;bool known=height>0&&std::abs(height-5.f)>.01f; // 5 is what the tiles say when nobody knows.
   if(!known){
    // Longest wall against what the area makes of it: a slab or a point block.
    float wall=1;for(size_t k=0;k<q.size();k++){const P2& u=q[k];const P2& v=q[(k+1)%q.size()];wall=std::max(wall,std::hypot(v.x-u.x,v.z-u.z));}
    const size_t own=blockOf(cx,cz);height=guess(land,blocks[own],lived[cellOf(cx,cz)],std::abs(a),wall*wall/std::abs(a),seed,hash(h.ring[0].first/Part,h.ring[0].second/Part));
   }
   if(h.min<4.f&&across(q,ground(cx,cz)+height))continue;
   stamp(q);add(q,height,h.min,seed>>8,known);
  }
 }
 result->houses=int(houses.size());
 for(const auto& s:marks_){const float R=std::max(s.clear,std::hypot(s.w,s.d)+10.f);
  for(int j=std::max(0,int((s.z-R-z0)/Cell)),j1=std::min(nz-1,int((s.z+R-z0)/Cell)+1);j<=j1;j++)for(int i=std::max(0,int((s.x-R-x0)/Cell)),i1=std::min(nx-1,int((s.x+R-x0)/Cell)+1);i<=i1;i++){const float X=x0+i*Cell,Z=z0+j*Cell;if(std::hypot(X-s.x,Z-s.z)<s.clear||s.away(X,Z)<10.f)built[size_t(j)*nx+i]=1;}}
 // Where the map knows the streets but not the houses, houses are made up as
 // WorldTown.h says. They are not real, and the display says so.
 {
  // Room for a house of this size with so much air around it?
  auto fits=[&](float x,float z,float ux,float uz,float len,float deep,float room){
   const float L=len*.5f+1.2f,D=deep*.5f+1.2f;const int na=std::max(1,int(std::ceil(2*L/6.f))),nb=std::max(1,int(std::ceil(2*D/6.f)));
   if(x-L-D<x0+5||x+L+D>x1-5||z-L-D<z0+5||z+L+D>z1-5)return false;
   for(int i=0;i<=na;i++)for(int j=0;j<=nb;j++){const float u=-L+2*L*i/na,v=-D+2*D*j/nb;const size_t k=cellOf(x+ux*u-uz*v,z+uz*u+ux*v);if(built[k]||lived[k]==Bare||(cover[k]&&cover[k]!=Lawns))return false;}
   float lo=1e9f,hi=-1e9f;for(int i:{-1,1})for(int j:{-1,1}){const float g=ground(x+ux*L*i-uz*D*j,z+uz*L*i+ux*D*j);lo=std::min(lo,g);hi=std::max(hi,g);}
   if(hi-lo>5.f+.1f*len)return false; // Too steep to build on.
   for(int i=0;i<=na;i++)for(int j=0;j<=nb;j++){const float u=-L+2*L*i/na,v=-D+2*D*j/nb;if(onRoad(x+ux*u-uz*v,z+uz*u+ux*v,room))return false;}
   return true;
  };
  const float inX0=mx(int64_t(middle.x-1)*Extent),inX1=mx(int64_t(middle.x+2)*Extent),inZ0=mz(int64_t(middle.y+2)*Extent),inZ1=mz(int64_t(middle.y-1)*Extent);
  auto raise=[&](float x,float z,float ux,float uz,float len,float deep,float height,uint32_t seed){
   const float a=len*.5f,d=deep*.5f;std::vector<P2> q;for(const auto& k:{std::array<float,2>{-a,-d},{-a,d},{a,d},{a,-d}})q.push_back({x+ux*k[0]-uz*k[1],z+uz*k[0]+ux*k[1]});
   stamp(q);
   // Two tiles away small ones are left out, as they are of the real ones above.
   if(len*deep<300&&height<17&&(x<inX0||x>inX1||z<inZ0||z>inZ1))return;
   add(q,height,0,seed,false);result->invented++;
  };
  // A seed for a place, in half metres of the globe rather than of this frame.
  const double gx_=tileX(frame.lon)*Extent,kx_=(tileX(frame.lonAt(1000))-tileX(frame.lon))*Extent/1000.,gy_=tileY(frame.lat)*Extent,ky_=(tileY(frame.latAt(1000))-tileY(frame.lat))*Extent/1000.;
  auto seedOf=[&](float x,float z,int more){return hash(std::llround((gx_+x*kx_)*.5)*8+more,std::llround((gy_+z*ky_)*.5));};
  // A tile with hardly any houses. Where the country is well mapped, an empty
  // block in a tile full of houses is empty.
  std::vector<uint8_t> bare(data.size(),1);std::map<Tile,size_t> tileNo;
  for(size_t n=0;n<data.size();n++){tileNo[data[n].first]=n;float km=0;for(const auto& l:data[n].second->lines)if(l.kind<=4)for(size_t i=0;i+1<l.p.size();i++)km+=float(std::hypot(double(l.p[i+1].first-l.p[i].first),double(l.p[i+1].second-l.p[i].second))*(east-west)/((2*r.radius+1)*Extent))*.001f;
   if((land==Japan||land==Taiwan)&&float(data[n].second->houses.size())>km*8.f)bare[n]=0;}
  auto empty=[&](float x,float z){const size_t k=blockOf(x,z);if(blocks[k].mapped)return false;const auto it=tileNo.find(Tile{middle.x-r.radius+int(k%across_)/Blocks,middle.y-r.radius+int(k/across_)/Blocks});return it!=tileNo.end()&&bare[it->second]!=0;};
  // Villages by 400 m squares, to know which street runs through one.
  std::vector<std::array<float,3>> villages;
  for(const auto& [t,d]:data)for(const auto& p:d->places)if(p.rank>=2&&p.rank<=4){
   const float x=mx(p.x),z=mz(p.y);if(!empty(x,z)||blocks[blockOf(x,z)].town>.42f)continue;villages.push_back({x,z,float(p.rank)});}
  auto nearVillage=[&](float x,float z){for(const auto& v:villages)if(std::abs(v[0]-x)<260&&std::abs(v[1]-z)<260)return true;return false;};
  // First what lines the streets, the great ones before the small.
  for(int kind=0;kind<=4;kind++)for(const auto& e:roads){
   if(e.kind!=kind||(e.flags&(2|4|8|Fast)))continue;
   float total=0;for(size_t k=0;k+1<e.ids.size();k++)total+=std::hypot(pts[e.ids[k+1]].x-pts[e.ids[k]].x,pts[e.ids[k+1]].z-pts[e.ids[k]].z);
   if(total<14)continue;{const P2 m=pts[e.ids[e.ids.size()/2]];if(!empty(m.x,m.z)&&!empty(pts[e.ids[0]].x,pts[e.ids[0]].z)&&!empty(pts[e.ids.back()].x,pts[e.ids.back()].z))continue;}
   const bool village_=!villages.empty()&&nearVillage(pts[e.ids[e.ids.size()/2]].x,pts[e.ids[e.ids.size()/2]].z);
   // The houses on both sides one after the other; k and run follow along.
   for(int side:{-1,1}){
    size_t k=0;float run=0;auto place=[&](float at_,float& X,float& Z,float& ux,float& uz){
     for(;;){const P2 a=pts[e.ids[k]],b=pts[e.ids[k+1]];const float l=std::max(.01f,std::hypot(b.x-a.x,b.z-a.z));if(at_<=run+l||k+2>=e.ids.size()){ux=(b.x-a.x)/l;uz=(b.z-a.z)/l;const float t=std::min(at_-run,l);X=a.x+ux*t;Z=a.z+uz*t;return;}run+=l;k++;}};
    for(float at_=5;at_<total-5;){
     float X,Z,ux,uz;place(at_,X,Z,ux,uz);const auto& b=blocks[blockOf(X,Z)];const uint32_t s=seedOf(X,Z,side+1);const Front f=front(land,b.town,b.tall(),e.kind,village_,s);
     // Out in the country only some stretches of a road have houses at all.
     if(b.town<=.16f&&!village_&&(seedOf(std::floor(X/230)*230,std::floor(Z/230)*230,5)&7)>1){at_+=40;continue;}
     if(!f.stands){at_+=f.len*.6f+f.gap;continue;}
     place(std::min(at_+f.len*.5f,total),X,Z,ux,uz);const float off=e.width*.5f+f.back+f.deep*.5f,x=X+uz*off*side,z=Z-ux*off*side;
     if(!empty(x,z)){at_+=25;continue;}
     // Rows wall to wall stand closer than the air the test wants.
     if(fits(x,z,ux,uz,f.gap<1?f.len-5:f.len,f.deep,std::min(f.back-1.5f,3.f)))raise(x,z,ux,uz,f.gap<1?f.len*1.085f:f.len,f.deep,f.height,dress(s>>4,f.glass)),at_+=f.len+f.gap;
     else at_+=std::max(7.f,f.len*.4f);
    }
   }
  }
  // Rows of an estate, from the middle of its square outwards.
  auto rows=[&](float mx_,float mz_,float turn,const Estate& q,float reach,bool round,uint32_t seed,auto&& mine){
   const float ux=std::cos(turn),uz=std::sin(turn);const int nr=int(reach/q.row),na=int(reach/(q.len+q.gap));
   for(int j=-nr;j<=nr;j++)for(int i=-na;i<=na;i++){
    const uint32_t s=hash(int64_t(seed)*4096+j*64+i,7);if(float(s>>8&1023)/1023.f>q.keep)continue;
    const float u=(i+(round?.3f*(float(s>>18&15)/15.f-.5f):0.f))*(q.len+q.gap),v=j*q.row;if(round&&u*u+v*v>reach*reach)continue;
    const float x=mx_+ux*u-uz*v,z=mz_+uz*u+ux*v;if(!mine(x,z)||!fits(x,z,ux,uz,q.len,q.deep,q.room))continue;
    raise(x,z,ux,uz,q.len,q.deep,q.height+q.wobble*(float(s>>22&15)/15.f-.5f)*2,dress(round?s>>4:seed>>4,q.glass)); // An estate is painted alike.
   }
  };
  for(const auto& v:villages){const uint32_t s=seedOf(v[0],v[1],3);const Village w=village(land,r.atLat,int(v[2]),s);const size_t b=blockOf(v[0],v[1]);
   rows(v[0],v[1],land==China?blocks[b].turn()*.5f:blocks[b].turn(),w.rows,w.reach,true,s,empty);}
  for(int j=0;j<across_;j++)for(int i=0;i<across_;i++){
   const size_t k=size_t(j)*across_+i;const auto& b=blocks[k];if(b.mapped)continue;
   const int64_t gx=gx0+i*Part,gy=gy0+j*Part;const float cx=mx(gx+Part/2),cz=mz(gy+Part/2);if(!empty(cx,cz))continue;
   // What most of it is for.
   int votes[11]={};for(int v=-2;v<=2;v++)for(int u=-2;u<=2;u++)votes[std::min<int>(10,lived[cellOf(cx+u*side_*.2f,cz+v*side_*.2f)])]++;
   uint8_t zone=Open;for(int q:{Homes,Trade,Works,Campus})if(votes[q]>7&&votes[q]>votes[zone])zone=uint8_t(q);
   const uint32_t s=hash(gx,gy);const Estate q=estate(land,b,zone,s);if(!q)continue;
   rows(cx,cz,b.turn(),q,side_*.72f,false,s,[&](float x,float z){return blockOf(x,z)==k;});
  }
 }
 // Whatever still reaches into a street, its full width and height, goes: also over
 // a shallow bore, and under a deck that comes down.
 {
  marks.clear();
  for(const auto& e:roads)for(size_t i=0;i+1<e.ids.size();i++){const P2 a=pts[e.ids[i]],b=pts[e.ids[i+1]];const float l=std::max(.01f,std::hypot(b.x-a.x,b.z-a.z)),rx=(b.z-a.z)/l,rz=-(b.x-a.x)/l;
   for(float t:{0.f,.5f})for(float o:{-.43f,0.f,.43f}){const float X=a.x+t*(b.x-a.x)+rx*o*e.width,Z=a.z+t*(b.z-a.z)+rz*o*e.width;marks[square_(X,Z)].push_back({X,Z,y[e.ids[i]]*(1-t)+y[e.ids[i+1]]*t});}}
  auto reaches=[&](const Made& h){
   float ax=1e9f,az=1e9f,bx=-1e9f,bz=-1e9f;for(const P2& p:h.ring){ax=std::min(ax,p.x);bx=std::max(bx,p.x);az=std::min(az,p.z);bz=std::max(bz,p.z);}
   for(int u=int(std::floor(ax/40));u<=int(std::floor(bx/40));u++)for(int v=int(std::floor(az/40));v<=int(std::floor(bz/40));v++){
    const auto it=marks.find(uint64_t(uint32_t(u))<<32|uint32_t(v));if(it==marks.end())continue;
    for(const auto& m:it->second){if(m[0]<ax||m[0]>bx||m[1]<az||m[1]>bz||h.base>m[2]+3.f||h.top<m[2]+.2f)continue;
     bool in=false;const auto& q=h.ring;for(size_t k=0,j=q.size()-1;k<q.size();j=k++)if((q[k].z>m[1])!=(q[j].z>m[1])&&m[0]<(q[j].x-q[k].x)*(m[1]-q[k].z)/(q[j].z-q[k].z)+q[k].x)in=!in;
     if(in)return true;}
   }
   return false;
  };
  houses.erase(std::remove_if(houses.begin(),houses.end(),reaches),houses.end());
 }
 // The largest first, as in the files; a phone holds so many and no more.
 const float cx_=frame.x(r.atLon),cz_=frame.z(r.atLat);
 const size_t Most=55000-marks_.size();
 if(houses.size()>Most){
  auto weight=[&](const Made& h){return (std::abs(area(h.ring))+40.f*(h.top-h.front))/(300.f+std::hypot(h.ring[0].x-cx_,h.ring[0].z-cz_));};
  std::vector<std::pair<float,int>> w;w.reserve(houses.size());for(size_t i=0;i<houses.size();i++)w.push_back({-weight(houses[i]),int(i)});
  std::nth_element(w.begin(),w.begin()+Most,w.end());w.resize(Most);std::sort(w.begin(),w.end(),[](const auto& a,const auto& b){return a.second<b.second;});
  std::vector<Made> kept;kept.reserve(Most);for(const auto& q:w)kept.push_back(std::move(houses[q.second]));houses.swap(kept);
 }

 // What nobody mapped is yards in a town and fields in the country, where it is flat enough.
 for(int j=0;j<nz;j++)for(int i=0;i<nx;i++){
  const size_t at_=size_t(j)*nx+i;if(cover[at_])continue;
  const float gx_=H[size_t(j)*nx+std::min(nx-1,i+2)]-H[size_t(j)*nx+std::max(0,i-2)],gz_=H[size_t(std::min(nz-1,j+2))*nx+i]-H[size_t(std::max(0,j-2))*nx+i];if(gx_*gx_+gz_*gz_>7.f)continue;
  const float town=blocks[blockOf(x0+i*Cell,z0+j*Cell)].town;const uint8_t zone=lived[at_];
  cover[at_]=(zone>=Homes&&zone<=Campus)||town>.36f?Yards:zone==Open&&town<.27f?Fields:0;
 }
 // --- into the city
 c.scale=.15f;c.nx=nx;c.nz=nz;c.x0=x0;c.z0=z0;c.cell=Cell;c.level=base;
 c.heights.resize(H.size());for(size_t i=0;i<H.size();i++)c.heights[i]=int16_t(std::clamp(std::lround(H[i]/c.scale),-32000l,32000l));
 c.cover=std::move(cover);
 c.points.resize(P);for(size_t i=0;i<P;i++)c.points[i]={pts[i].x,y[i],pts[i].z};
 c.names=std::move(names);
 for(const auto& e:roads){
  c.edges.push_back({int(c.ids.size()),uint16_t(e.ids.size()),e.kind,e.flags,e.width,int16_t(e.name),0});
  c.ids.insert(c.ids.end(),e.ids.begin(),e.ids.end());
 }
 for(const auto& h:houses){
  Real::Building b{};b.corner=int(c.corners.size());b.tri=int(c.tris.size());b.corners=uint16_t(h.ring.size());b.base=h.base;b.top=h.top;b.front=h.front;b.seed=h.seed&~14u;if(b.seed>>9==Real::Building::Own)b.seed^=1u<<9;
  for(const P2& p:h.ring)c.corners.push_back({p.x,p.z});
  earcut(h.ring,c.tris);b.tris=uint16_t(c.tris.size()-b.tri);
  c.buildings.push_back(b);
 }
 for(const auto& s:marks_){float low,front;Sights::stand(s,ground,low,front);Sights::add(c,s,low,front);}
 if(c.points.empty()){
  // No street at all: a patch of nothing, out of sight under the ground, so
  // that whoever looks for a road still finds a list to look in.
  c.points={{x0+1,-20,z0+1},{x0+9,-20,z0+1}};c.ids={0,1};c.edges={{0,2,5,4,4.f,0,0}};
 }

 // --- what kind of land, and how it looks to the horizon
 c.id=1000;c.open=true;c.originLon=r.lon;c.originLat=r.lat;
 c.heartX=1e9f;c.heartZ=1e9f;c.paved=0;
 // Japan keeps to the left, with its southern islands.
 c.left=(r.atLon>=129.5&&r.atLat<41.5)||(r.atLon>=139.&&r.atLat<46.)||(r.atLon>122.9&&r.atLat<31.);
 {
  const float above=ground(cx_,cz_)+base;const bool tibet=above>2800.f,dry=r.atLon<105.&&r.atLat>36.;
  c.land=tibet?City::Alpine:dry?(r.atLon<95.?City::Desert:City::Steppe):r.atLat>44.?City::Winter:City::Lush;
  if(c.land)c.snowline=std::max(50.f,(tibet?5200.f:c.land==City::Winter?3000.f:4200.f)-base)*Real::Tall;
 }
 // Far: every 500 m out to some 40 km, in game units already.
 {
  Dem wide;wide.dir=r.dir;wide.z=9;
  constexpr float Step=500.f;constexpr int Half=80;
  const float fx=std::floor(cx_*Real::Wide/Step)*Step-Half*Step,fz=std::floor(cz_*Real::Wide/Step)*Step-Half*Step;
  c.farX=fx;c.farZ=fz;c.farCell=Step;c.farN=2*Half+1;c.far_.resize(size_t(c.farN)*c.farN);
  for(int j=0;j<c.farN;j++)for(int i=0;i<c.farN;i++){
   const float m=wide.height(frame.lonAt((fx+i*Step)/Real::Wide),frame.latAt((fz+j*Step)/Real::Wide));
   c.far_[size_t(j)*c.farN+i]=std::max(-20.f,m-base)*Real::Tall;
  }
 }
 c.finish();
 // Where one starts: on the nearest proper street on the ground.
 {
  const float X=cx_*Real::Wide,Z=cz_*Real::Wide;float best=1e9f;std::array<float,5> place{X,Z,0,15.f,0};
  for(const auto& e:c.edges){
   if((e.flags&6)||e.kind>4||e.count<6)continue;
   const int k=e.count/2;const auto& a=c.at(e,k);const auto& b=c.at(e,k+1);const float d=std::hypot(a.x-X,a.z-Z)+(e.kind>3?40.f:0.f);
   if(d<best){best=d;place={a.x,a.z,std::atan2(b.x-a.x,b.z-a.z),15.f,0};}
  }
  c.places.push_back(place);
 }
 result->city=std::move(made);return result;
}
}}
