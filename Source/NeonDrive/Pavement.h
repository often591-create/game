// City pavements a car can climb onto, and what stands on them. Included by
// World.h inside WorldDetail, so that drawing and driving share one rule.

// Room between the kerb and the planters along the shops.
constexpr float Apron=2.95f,KerbTop=.165f,Lamps=31.25f;

inline uint32_t tileSeed(int ix,int iz,int64_t rx=0,int64_t rz=0){
 const uint64_t key=province(rx,rz);
 const uint32_t area=key?uint32_t(key>>32)|1u:0u;
 const uint32_t sector=key?hash((ix+200)/10,(iz+200)/10,area)|1u:0u;
 return hash(ix,iz,uint32_t(key)^sector);
}
// The squares in the middle of a town. They have floors of their own height.
inline bool landmark(float x,float z,int64_t rx=0,int64_t rz=0){
 resolve(x,rx);resolve(z,rz);
 const float X=std::floor(x/Tile)*Tile+125,Z=std::floor(z/Tile)*Tile+125;
 const Plan& plan=planFor(rx,rz);const int i=plan.cityAt(X,Z);
 if(i<0||X>31000||X< -49000||std::abs(Z)>49000)return false;
 const float wide=i%4==0?250.f:500.f;
 return std::abs(X-plan.cities[i].x)<=wide&&std::abs(Z-plan.cities[i].z)<=wide;
}
// Whether the pavement around the block at this point can be driven on: in
// every town, the squares included.
inline bool walkable(float x,float z,int64_t rx=0,int64_t rz=0){
 resolve(x,rx);resolve(z,rz);
 const float X=std::floor(x/Tile)*Tile+125,Z=std::floor(z/Tile)*Tile+125;
 return planFor(rx,rz).cityAt(X,Z)>=0&&X<=31000&&X>=-49000&&std::abs(Z)<=49000;
}
// Height of the paving here. The road itself is zero.
inline float paving(float x,float z,int64_t rx=0,int64_t rz=0){
 const float a=std::abs(std::remainder(x,Tile)),b=std::abs(std::remainder(z,Tile));
 if(a<10.05f||b<10.05f||!walkable(x,z,rx,rz))return 0;
 return a<11.5f||b<11.5f?KerbTop:.123f;
}
// One post of a street: tile, axis (1 along x), side, and place along it.
struct PostRef {int ix=0,iz=0;int64_t rx=0,rz=0;int axis=0,side=1;float u=0,radius=.14f;bool signal=false,solid=false;
 bool same(const PostRef& o)const{return ix==o.ix&&iz==o.iz&&rx==o.rx&&rz==o.rz&&axis==o.axis&&side==o.side&&u==o.u;}
};
// Posts within reach of a car at this point: visit(dx,dz,post).
template<class F> void posts(float x,float z,int64_t rx,int64_t rz,F&& visit){
 resolve(x,rx);resolve(z,rz);
 for(int axis=0;axis<2;axis++){
  const float across=axis?z:x,along=axis?x:z;
  const float line=std::round(across/Tile)*Tile,lateral=across-line;
  if(std::abs(lateral)<7.f||std::abs(lateral)>15.f)continue;
  const float start=std::floor(along/Tile)*Tile,u=along-start;const int side=lateral<0?-1:1;
  if(district(axis?start+125:line,axis?line:start+125,rx,rz)<0)continue;
  const int ix=int(std::floor((axis?start:line)/Tile+.5f)),iz=int(std::floor((axis?line:start)/Tile+.5f));
  auto post=[&](float at,float out,float r,bool signal,bool solid){
   const float du=at-u,dl=side*out-lateral;
   if(std::abs(du)<4.f)visit(axis?du:dl,axis?dl:du,PostRef{ix,iz,rx,rz,axis,side,at,r,signal,solid});
  };
  post((sat(std::floor(u/Lamps),0.f,7.f)+.5f)*Lamps,10.84f,.14f,false,false);
  post(12.8f,11.8f,.14f,true,false);
  if(u>160.f&&u<176.f&&(tileSeed(ix,iz,rx,rz)>>(axis?3:0)&3)!=0)post(168.f,10.78f,.28f,false,true);
 }
}
