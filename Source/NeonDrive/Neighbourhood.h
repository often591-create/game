#pragma once
// Included by World.h inside ND::WorldDetail. The same elevations face
// all four roads. u runs along the kerb, v increases into the block.
template<class G> struct Frontage {
 G& g;
 bool vertical,reverse;
 void add(float u,float y,float v,float w,float h,float d,uint32_t colour,
          uint32_t material=0,float pitchAngle=0,float turn=0)const{
  float r=reverse?Tile-v:v;
  g.put(g.X+(vertical?r:u),y,g.Z+(vertical?u:r),w,h,d,colour,material,
        (vertical?halfPi:0)+turn,reverse?-pitchAngle:pitchAngle);
 }
 void bind(size_t first)const{
  if(first<g.b.size())g.b[first].rigidParts=uint32_t(g.b.size()-first);
 }
};

enum Architecture {Arcades,Terraces,SplitTowers,Lofts,Towers};
inline Architecture architecture(float x,float z,uint32_t area){
 int col=int((x+size)/Tile),row=int((z+size)/Tile);
 if(!area){
  if((col==199||col==200)&&row>=194&&row<=196)return Arcades;
  if((col==203||col==204)&&row>=197&&row<=199)return Terraces;
 }
 return Architecture(hash(col/2,row/2,area^0xe445u)%5);
}

template<class G> void neighbourhood(G& g,Architecture theme,const District& city,float centre){
 constexpr uint32_t stucco[]={0xdab991,0xeddbbb,0xc49074,0xc9c5b9,0xce8f75};
 constexpr uint32_t glazing[]={0x213653,0x24495a,0x393856,0x204462,0x263349};
 constexpr uint32_t marks[]={0xffcb83,0xe95c4f,0x71d1bd,0x60dfff,0xff8aae};
 constexpr uint32_t ivory=0xe8d7b0,slate=0x2c394d;
 Rng r{g.seed};
 g.put(g.X+125,.013f,g.Z+125,227,.22f,227,theme==Arcades?0x81776b:0x73716d);
 // The two inner property lines vary independently, while the outside
 // faces stay aligned with the pavements. No random draw depends on LOD.
 float xs[]={19,82+r.next()*17,151+r.next()*17,231};
 float zs[]={19,82+r.next()*17,151+r.next()*17,231};
 for(int i=0;i<9;i++){
  int a=i%3,b=i/3;
  float x=.5f*(xs[a]+xs[a+1]),z=.5f*(zs[b]+zs[b+1]);
  float w=xs[a+1]-xs[a]-6-r.next()*5,d=zs[b+1]-zs[b]-6-r.next()*5;
  uint32_t key=hash(i,12,g.seed);
  auto style=key%5==0?Architecture((key>>5)%4):theme;
  uint32_t face=key&32?city.base:glazing[(key>>8)%5];
  uint32_t stone=stucco[(key>>12)%5],light=key&128?city.sign:marks[(key>>16)%5];
  const float scale=.6f+.8f*r.next();
  float h=style==Arcades?10+3*((key>>10)%5):style==Lofts?15+4*((key>>8)%6):
          (style==Terraces?36+66*centre:52+121*centre)*scale;
  auto mass=[&](float dx,float dz,float base,float top,float width,float depth,uint32_t colour,uint32_t mat=1){
   g.put(g.X+x+dx,(base+top)*.5f,g.Z+z+dz,width,top-base,depth,colour,mat);
  };
  // Two primary volumes remain visible even in the outermost ring.
  if(style==Arcades){
   mass(0,0,0,h,w,d,stone);
   mass(0,0,h,h+1.1f,w+2,d+2,ivory,0);
   if(g.lod<2){
    mass(0,0,0,4.4f,w+.5f,d+.5f,slate);
    mass(.14f*w,0,h+1.1f,h+4.1f,.49f*w,.72f*d,stone,0);
    mass(0,0,h-1.7f,h-1.3f,w+1,d+1,ivory,0);
   }
  }else if(style==Terraces){
   mass(0,0,0,h*.42f,w,d,face);
   mass(.09f*w,.09f*d,h*.42f,h,w*.61f,d*.61f,face);
   if(g.lod<2){
    mass(.05f*w,.05f*d,h*.42f,h*.71f,w*.79f,d*.79f,face);
    for(int k=0;k<3;k++){
     float top=h*(.42f+.29f*k),s=k==0?1.f:k==1?.79f:.61f;
     float off=k==0?0.f:k==1?.05f:.09f;
     mass(off*w,off*d,top-.52f,top+.19f,w*s+1.6f,d*s+1.6f,k==2?light:ivory,k==2?3:0);
     if(!g.lod&&k<2){
      mass((off-s*.42f)*w,off*d,top+.19f,top+1.37f,2,d*s*.91f,0x406c51,0);
     }
    }
   }
  }else if(style==SplitTowers){
   for(int s:{-1,1}){
    float top=s<0?h:.71f*h;
    mass(s*w*.271f,0,0,top,w*.415f,d,face);
    if(g.lod<2){
     mass(s*w*.271f,0,top,top+.79f,w*.43f,d+1,light,3);
     mass(s*w*.476f,0,0,top+4,1.5f,d*.53f,stone,0);
    }
   }
   if(g.lod<2)mass(0,0,h*.53f,h*.53f+5,w*.17f,d*.42f,0x478298);
  }else{
   mass(0,0,0,h,w,d,stone);
   mass(-.09f*w,.06f*d,h,h+6,.65f*w,.76f*d,slate);
   if(g.lod<2){
    for(int s:{-1,1})mass(s*w*.424f,0,h,h+8,2.1f,d+1,0x9f6047,0);
    for(int k=0;k<3;k++)mass(0,0,h*(k+1)*.25f,h*(k+1)*.25f+.82f,w+2,d+2,0x70463c,0);
   }
  }
  if(g.lod)continue;
  auto shop=[&](Frontage<G> f,float u,float v,float width){
   if(style==SplitTowers){
    // A tall glass lobby, with paired illuminated fins projecting in front.
    f.add(u,4.99f,v-.48f,width*.58f,10,1.09f,0x274859,1);
    f.add(u,9.96f,v-2.98f,width*.65f,.43f,6.28f,0x546681);
    for(int k:{-1,1}){
     f.add(u+k*width*.26f,5.1f,v-3.62f,1.22f,10.43f,.81f,ivory,0,.32f);
     f.add(u+k*width*.26f,5.1f,v-4.04f,.36f,10.31f,.16f,light,3,.32f);
     f.add(u+k*width*.12f,3.1f,v-1.07f,.32f,6.2f,.24f,slate);
    }
    return;
   }
   if(style==Lofts){
    // Old warehouse bays with a sawtooth of projecting steel mullions.
    f.add(u,2.75f,v-.36f,width,5.5f,.94f,0x553b32);
    f.add(u,3.6f,v-.84f,width*.94f,2.39f,.19f,0x4a4540,1);
    f.add(u,5.48f,v-1.63f,width+1,.32f,3.61f,0x5d5153,0,.21f);
    for(int k=-2;k<=2;k++)f.add(u+k*.21f*width,2.71f,v-1.19f,.45f,5.42f,.75f,stone);
    f.add(u,5.16f,v-3.44f,width*.42f,.18f,.17f,0xffc689,26);
    return;
   }
   // Recessed glazing, fabric awnings, projecting blade signs and doors.
   f.add(u,2.3f,v-.43f,width,4.6f,1.05f,0x5b5a57,1);
   // Each frontage has its own canvas, and a painted fascia above it.
   constexpr uint32_t canvas[]={0x8c3b32,0x2f5d4d,0xd9c69c,0x34496b,0xb87a35,0x5b3f5e,0x3f7476};
   const uint32_t shopKey=hash(int(g.X+x+u),int(g.Z+z),17);
   f.add(u,4.6f,v-1.83f,width+1,.38f,4,canvas[shopKey%7],0,.14f);
   f.add(u,5.16f,v-.62f,width*.98f,.92f,.42f,canvas[(shopKey>>4)%7]);
   f.add(u+.12f*width,5.16f,v-.86f,width*(.16f+.04f*float((shopKey>>8)%5)),.46f,.10f,0xb08a58,26);
   f.add(u,4.31f,v-3.82f,width+1,.33f,.21f,light,3);
   f.add(u,2.04f,v-1,3.9f,4.08f,.25f,0x20354a);
   for(int k:{-1,1}){
    f.add(u+k*.45f*width,2.13f,v-3.4f,.51f,4.25f,.52f,ivory);
    f.add(u+k*.235f*width,2.37f,v-1,width*.33f,2.9f,.21f,0x59564f,1);
   }
   f.add(u-width*.32f,8.3f,v-1.7f,.72f,6.1f,3.7f,slate);
   f.add(u-width*.32f,8.3f,v-1.87f,.84f,5.42f,2.91f,light,28+(int(u)+int(style))%3);
  };
  if(a!=1)shop({g,true,a==2},z,(a==2?Tile-x:x)-.5f*w,d*.87f);
  if(b!=1)shop({g,false,b==2},x,(b==2?Tile-z:z)-.5f*d,w*.87f);
 }
 if(!g.lod)for(bool vertical:{true,false})for(bool reverse:{false,true}){
  Frontage<G> f{g,vertical,reverse};
  for(int j=0;j<3;j++){
   float u=34+j*73+float(hash(j,int(vertical)+2*int(reverse),g.seed)%34);
   f.add(u,.48f,14.6f,3.7f,.87f,2.7f,slate);
   f.add(u,2.86f,14.6f,.49f,4.1f,.49f,0x5c453d);
   f.add(u,5.68f,14.6f,5.2f,5.8f,4.9f,theme==Arcades?0x6b8a42:0x487a40,9);
  }
 }
}
