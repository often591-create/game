#pragma once
// One land use per 1.25 km road parcel. Parcels are independent of camera
// direction, stream order and detail level, so a route can be driven back.
enum LandUse {Meadow,Hamlet,Paddies,Orchard,Homestead};
inline LandUse landUse(int ix,int iz,uint32_t area){
 int x=(ix+200)/5-40,z=(iz+200)/5-40;
 if(!area){
  // A route north of the central city, then west at the crossroads.
  if(x==-1||x==0){
   if(z==4)return Hamlet;
   if(z==5)return Paddies;
   if(z==6)return Orchard;
  }
  if(x==-3&&(z==4||z==5))return Homestead;
 }
 constexpr LandUse fields[]={Meadow,Meadow,Hamlet,Paddies,Orchard,Homestead};
 return fields[hash(x,z,area^0xb8175u)%6];
}

template<class F> void gable(const F& f,float u,float v,float eaves,float w,float d,
                            uint32_t wall,uint32_t tile){
 float rise=d*.31f;
 if(f.g.lod==2){
  f.add(u,eaves+.48f*rise,v,(w+2)*1.415f,rise,(d+2)*1.415f,tile,14,0,halfPi*.5f);
  return;
 }
 // The two planes meet beneath a ridge cap. The end wall fills the gable
 // right up to them: a band of wall lies along the underside of each.
 float depth=d*.5f+1,run=depth*.5f;
 float slope=std::atan2(rise,depth);
 for(int s:{-1,1})
  f.add(u,eaves+rise*.46f,v+s*run,w+2,.51f,std::hypot(depth,rise)+.22f,tile,0,-s*slope);
 f.add(u,eaves+rise*.2f,v,w,rise*.46f,d*.60f,wall);
 if(!f.g.lod){
  const float thick=.44f*rise,sn=std::sin(slope),cs=std::cos(slope);
  const float under=rise*.46f+(run-.25f*d)*sn/cs-.24f/cs-.5f*thick*cs;
  for(int s:{-1,1})
   f.add(u,eaves+under,v+s*(.25f*d-.5f*thick*sn),w,thick,.5f*d/cs,wall,0,-s*slope);
  f.add(u,eaves+rise*.96f,v,w+2.4f,.52f,.66f,0x78382c);
 }
}

template<class F> void cottage(const F& f,float u,float v,uint32_t key){
 constexpr uint32_t plaster[]={0xe3c49c,0xe7d8bd,0xffdcaf,0xce9b76,0xebc08e};
 constexpr uint32_t roofs[]={0xa5412b,0xd26539,0x983427,0xb94628,0x465870,0x616974};
 uint32_t wall=plaster[(key>>8)%5],tile=roofs[(key>>13)%6];
 int floors=(key&7)<3?1:(key&7)<6?2:3;
 float h=1.f+3.12f*floors+.23f*((key>>19)%6),w=12+(key>>5)%10,d=11+(key>>10)%5;
 float side=key&1024?1.f:-1.f;
 size_t first=f.g.b.size();
 f.add(u,h*.5f-.1f,v,w,h+.2f,d,wall);
 if(key%3==0){
  float span=1.415f*(std::max(w,d)+2);
  f.add(u,h+2.31f,v,span,4.9f,span,tile,14,0,halfPi*.5f);
 }else gable(f,u,v,h,w,d,wall,tile);
 if(f.g.lod<2){
  float front=v-d*.5f;
  f.add(u+w*.29f,h+2.8f,v+1,1.4f,6.48f,1.42f,0x88503e);
  f.add(u,1.35f,front-.08f,2.11f,2.9f,.23f,0x58372c);
  for(int s:{-1,1})f.add(u+s*.29f*w,1.91f,front-.15f,2.84f,1.98f,.31f,0x344855);
  if(!f.g.lod&&v<50){
   f.add(u+w*.29f,h+6.01f,v+1,1.94f,.32f,1.9f,0x613b30);
   bool balcony=floors>1&&(key&32);
   // The porch ends at the side wing, where there is one.
   const float porch=balcony?u:u-side*(.21f*w+.125f),broad=balcony?w+.5f:.58f*w+.25f;
   f.add(porch,3.29f,front-1.35f,broad,.35f,3.15f,balcony?0xe8cb9d:tile,0,balcony?0:.22f);
   f.add(porch,.09f,front-1.72f,broad+(balcony?.32f:0.f),.34f,3.62f,0xa0816c);
   f.add(u+1.67f,2.42f,front-.29f,.35f,.66f,.42f,0xffbf68,26);
   for(int s:{-1,1}){
    float window=u+s*.29f*w;
    f.add(window,1.91f,front-.33f,.16f,2.1f,.18f,0xe1c398);
    f.add(window,1.01f,front-.43f,3.32f,.19f,.78f,0xefcea2);
    f.add(u+.44f*w*s,1.47f,front-2.66f,.25f,2.82f,.26f,0x76503d);
    for(int k=1;k<floors;k++)
{
     // Reveal, pane and glazing bars. Lit panes stay dark until dusk.
     const float y=2.05f+3.11f*k;
     f.add(window,y,front-.07f,2.92f,2.24f,.20f,0xe9dcc4);
     f.add(window,y,front-.11f,2.55f,1.89f,.18f,key&4?0xd99a55:0x304959,key&4?26:5);
     if(!f.g.lod){
      f.add(window,y,front-.17f,.09f,1.89f,.12f,0xe9dcc4);
      f.add(window,y+.28f,front-.17f,2.55f,.08f,.12f,0xe9dcc4);
      f.add(window,y-1.13f,front-.24f,3.05f,.12f,.44f,0xd8c6a6);
     }
    }
    // Side windows are often the first visible face from the road.
    f.add(u+s*(w*.5f+.08f),2.2f,v,.29f,1.68f,d*.48f,0x344855,5);
    if(floors>1)f.add(u+s*(w*.5f+.12f),h-1.92f,v,.32f,1.84f,d*.65f,0x3b5361,5);
   }
   if(balcony){
    f.add(u,4.14f,front-2.73f,w,.22f,.26f,0x6b3d30);
    f.add(u,3.73f,front-2.73f,w,.52f,.22f,0xa6754b);
    for(int s:{-1,1})f.add(u+s*.49f*w,3.85f,front-1.49f,.22f,1.04f,2.78f,0x734432);
   }else{
    // A projecting side wing makes an L plan and a second roofline.
    float bay=u+side*w*.28f;
    f.add(bay,2.04f,front-1.93f,w*.46f,4.28f,4.69f,wall);
    f.add(bay,4.69f,front-2.02f,w*.51f,.46f,5.21f,tile,0,.26f);
    f.add(bay,2.27f,front-4.37f,w*.31f,1.62f,.23f,0x355066,5);
   }
  }
 }
 f.bind(first);
}

template<class F> void poplar(const F& f,float u,float v,float h,uint32_t colour){
 size_t first=f.g.b.size();
 bool broad=hash(int(u*7),int(v),f.g.seed)%3==0;
 float w=h*(broad?.65f:.32f);
 f.add(u,h*.28f-.11f,v,h*.047f,h*.57f,h*.047f,0x654333);
 f.add(u,h*.62f,v,w,h*(broad?.68f:.96f),w,colour,9,0,.13f*u);
 if(!f.g.lod&&broad)f.add(u+h*.16f,h*.71f,v+1,w*.84f,h*.55f,w*.81f,0x73924d,9);
 f.bind(first);
}

template<class F> void hamlet(const F& f){
 auto& g=f.g;
 Rng r{g.seed};
 int homes=(g.seed%3==0)?5:6;
 float spacing=180.f/(homes-1);
 for(int i=0;i<homes;i++){
  float u=31+spacing*i+9*r.next(),v=28+17*r.next();
  cottage(f,u,v,hash(i,14,g.seed));
 }
 // A belfry near the village square can be seen over the eaves.
 if(g.seed%4!=2){
  float u=(g.seed&1?78.f:152.f)+float((g.seed>>12)%21);
  size_t first=g.b.size();
  f.add(u,10.8f,67,9,22,9,0xf0d4ab);
  f.add(u,22.3f,67,11,1.4f,11,0x9a4b30);
  f.add(u,26,67,7,6,7,0xe1b78e);
  f.add(u,33,67,14,9,14,0x9f3324,14,0,halfPi*.5f);
  if(g.lod<2){
   f.add(u,25.6f,67,4,4.3f,7.3f,0x463e36);
   f.add(u,25.6f,67,7.3f,4.3f,4,0x463e36);
   f.add(u,38.5f,67,.34f,3.6f,.36f,0xf3cb68);
   f.add(u,39.9f,67,.56f,.62f,.58f,0xffb657,26);
  }
  f.bind(first);
 }
 for(int i=0;i<(g.lod==2?1:3);i++)cottage(f,43.f+i*82,74,hash(i,86,g.seed));
 if(g.lod==2)return;
 for(int i=0;i<homes-1;i++){
  float p=36+(i+.5f)*spacing;
  auto key=hash(i,9,g.seed);
  constexpr uint32_t spring[]={0x4c733a,0x397258,0x668f42,0xc47a4f,0x87494b};
  float offset=(key&2)?18.f:24.f;
  poplar(f,p,offset,7+r.next()*10,spring[key%5]);
  if(g.lod)continue;
  // Each wall segment leaves a driveway between adjacent houses.
  size_t start=g.b.size();
  float length=13+float((key>>3)%14);
  float wall=.71f+.19f*((key>>8)%6);
  if(key&1){
   f.add(p,wall*.5f-.09f,16.2f,length,wall+.17f,.61f,0xb09a7b);
   f.add(p,wall+.08f,16.2f,length+.5f,.17f,.9f,0x9b4e3b);
  }else{
   f.add(p,.33f,16.2f,length,.77f,.88f,0x857567);
   f.add(p,1.02f,16.2f,length,1.05f,1.69f,0x3f7032);
  }
  for(int s:{-1,1})f.add(p+s*.5f*length, .72f,16.2f,.92f,1.66f,.93f,0xd4b281);
  f.bind(start);
  poplar(f,p+5,51,14+float((key>>15)%8),0x538449);
 }
}

template<class F> void barn(const F& f,float u,float v,uint32_t seed){
 auto& g=f.g;
 uint32_t wall=seed&1?0xa83d29:0x833b32;
 size_t first=g.b.size();
 f.add(u,5.4f,v,31,11.2f,20,wall);
 gable(f,u,v,11,31,20,wall,seed&4?0x405263:0x873425);
 if(g.lod<2){
  for(int k:{-1,1})f.add(u+k*4.33f,4.05f,v-10.18f,8.4f,8.2f,.38f,0x6e3129);
  f.add(u,8.61f,v-10.2f,30.8f,.63f,.69f,0xf0dfba);
  if(!g.lod){
   for(int k=-1;k<=1;k++)f.add(u+k*8.7f,4.09f,v-10.48f,.47f,8.4f,.44f,0xe5d7b3);
   for(int s:{-1,1}){
    f.add(u+s*12.3f,5.39f,v-10.25f,3.39f,2.46f,.61f,0x25374b);
    for(int a:{-1,1})f.add(u+s*4.39f,4.12f,v-10.59f,.33f,.41f,11.34f,0xf5dcb3,0,a*.73f,halfPi);
    f.add(u+s*15.6f,4.57f,v,.42f,9.39f,10.68f,0x60302a);
    for(int a:{-1,1}){
     f.add(u+s*15.85f,4.52f,v,.34f,.39f,13.36f,0xf0dfba,0,a*.7f);
     f.add(u+s*15.62f,5.5f,v+a*9.91f,.5f,11,.48f,0xf0dfba);
    }
   }
   if(seed&64){
    f.add(u,17.72f,v,4,4.61f,4,0xe9d5aa);
    f.add(u,19.12f,v,4.09f,.88f,4.09f,0x613f31);
    f.add(u,21.45f,v,8,3.55f,8,0x704536,14,0,halfPi*.5f);
   }
   f.add(u,10.3f,v-10.73f,4.14f,.42f,1.64f,0xffda96,26);
  }
 }
 f.bind(first);
 for(int i=0;i<2;i++){
  float x=u+(seed&2?1:-1)*(22+i*8.1f),h=20+float((seed>>(i*4))%9)-6*i;
  first=g.b.size();
  f.add(x,h*.5f-.1f,v,7.5f,h+.2f,7.5f,0xc1bfb1,17);
  f.add(x,h+1.68f,v,10.8f,3.72f,10.8f,0x8b4d3e,14,0,halfPi*.5f);
  if(!g.lod){
   for(int j=1;j<=5;j++)f.add(x,h*j*.19f,v,7.73f,.41f,7.73f,0x6e736d,17);
   f.add(x,h*.49f,v-3.86f,.58f,h,.39f,0x645548);
  }
  f.bind(first);
 }
}

template<class F> void cropland(const F& f,bool rice){
 auto& g=f.g;
 bool central=rice||g.seed%3!=0;
 int bay=f.reverse?1:int((g.seed>>7)%2)+1;
 if(central)barn(f,51+74*bay,34+float((g.seed>>4)%26),g.seed);
 // Low bunds catch the sun above the flooded plots. Every plot is a
 // rigid patch so the water, crops and borders move together on bends.
 for(int row=0;row<2;row++)for(int n=0;n<3;n++){
  if(!row&&n==bay&&central)continue;
  float u=51+74*n,v=49+63*row;
  size_t first=g.b.size();
  f.add(u,-.067f,v,66,.092f,55,rice?0x3d8278:0xcba44f,rice?12:16);
  if(g.lod<2){
   for(int s:{-1,1}){
    f.add(u+s*33.6f,.045f,v,1.3f,.25f,56.7f,0x808443);
    f.add(u,.045f,v+s*27.95f,66,.25f,1,0x94a253);
   }
   bool across=bool((g.seed>>(row*3+n))&1);
   int rows=g.lod?5:rice?17:22;
   for(int j=0;j<rows;j++){
    uint32_t tint=rice?(j%3==0?0x87b937:0x669c37):(j%2?0xe6bd55:0xd49834);
    float line=(j+.5f)/rows-.5f;
    float thickness=rice?.41f:1.45f;
    // Seedlings, and the stubble left by the harvest: no higher than the
    // wheels of a car that drives over them.
    f.add(u+(across?0:64*line),rice?.02f:.055f,v+(across?53*line:0),across?64:thickness,
          rice?.12f:.17f,across?thickness:53,tint);
   }
  }
  f.bind(first);
 }
 if(g.lod<2){
  Rng r{g.seed};
  for(int i=0;i<7;i++){
   float u=22+i*31+15*r.next(),v=152+50*r.next();
   poplar(f,u,v,12+float((g.seed>>(i*3))%16),i&1?0x345f47:0x65843a);
  }
  if(g.lod)return;
  for(int n=0;n<3;n++){
   float u=51+74*n;
   if(central&&n==bay)continue;
   for(int j=0;j<3;j++){
    float p=u+17*(j-1);
    size_t first=g.b.size();
    for(float y:{.59f,1.16f})f.add(p,y,15.2f,17.28f,.18f,.28f,0xb9a47f);
    for(int s:{-1,1})f.add(p+s*4.25f,.72f,15.2f,.23f,1.65f,.24f,0x876b48);
    f.bind(first);
   }
   if(!rice)for(int k=0;k<4;k++){
    float x=u+13*k-20,v=27+7*((g.seed>>k)%4);
    f.add(x,1.33f,v,3.7f,2.77f,3.2f,0xffcc62,17,halfPi);
   }
  }
 }else for(int i=0;i<4;i++)poplar(f,34+i*60,153,19,0x426a3e);
}

template<class F> void orchard(const F& f){
 auto& g=f.g;
 // A roadside fruit stall is visible through a gap in the first row.
 int gap=4+int((g.seed>>12)%5);
 float stall=28+16*gap;
 uint32_t canvas=f.reverse?0x347e71:0xd35231;
 size_t first=g.b.size();
 f.add(stall,.73f,27,17,1.66f,7,0xb77942);
 f.add(stall,4.11f,27,19,.48f,12,canvas,0,.14f);
 if(g.lod<2){
  for(int s:{-1,1})f.add(stall+8*s,2.08f,24,.48f,4.3f,.48f,0x734637);
  if(!g.lod)for(int i=-3;i<=3;i++){
   f.add(stall+i*2.56f,4.17f,27,1.19f,.5f,12.16f,0xf6e4ad,0,.14f);
   f.add(stall+i*2.56f,.59f,22,2.33f,1.31f,2.5f,0xb3854f);
   f.add(stall+i*2.56f,1.38f,22,2.13f,.43f,2.28f,i%2?0xfea333:0xbc3126,15);
  }
 }
 f.bind(first);
 for(int row=0;row<4;row++){
  if(g.lod==2&&row!=1)continue;
  for(int i=0;i<13;i++){
   if((g.lod==1&&(i&1))||(g.lod==2&&i%3)||(!row&&std::abs(i-gap)<=1))continue;
   uint32_t key=hash(row,i,g.seed);
   float u=26+16*i+row%2*3+float((key>>8)%5),v=20+24*row+float((key>>15)%8),h=5.8f+.24f*(key%18);
   float radius=8.7f+.36f*((key>>10)%10);
   bool blossom=f.reverse&&row%2==0;
   first=g.b.size();
   f.add(u,h*.24f-.08f,v,.71f,h*.5f,.69f,0x5c412c);
   f.add(u,h*.64f,v,radius,h*.79f,9.8f,blossom?0xa45969:key&8?0x51823d:0x386d36,9,0,.2f*(key%15));
   if(!g.lod){
    f.add(u+(key&4?1.66f:-1.66f),h*.84f,v+.91f,8.8f,h*.62f,8.5f,blossom?0xeaacb6:key&16?0x80aa43:0x5e9841,9);
    if(!blossom)for(int k=0;k<5;k++)f.add(u-3.1f+1.45f*k+.5f*float((key>>k)&1),h*(.50f+.055f*float((key>>(k*3))%5)),v-4.25f-.3f*float((key>>(k+7))&1),.30f,.30f,.30f,key&1?0xfba437:0xd83919,15);
   }
   f.bind(first);
  }
 }
 if(g.lod==1)for(int i=0;i<7;i++)poplar(f,28+i*32,132,17,0x2e5c36);
 if(!g.lod)for(int i=0;i<10;i++)poplar(f,26+i*22,132,15+float((g.seed>>i)%9),0x2e5c36);
}

template<class G> bool countryside(G& g){
 int x=int(g.X/Tile),z=int(g.Z/Tile);
 LandUse land=landUse(x,z,g.provinceSeed);
 if(land==Meadow)return false;
 int col=(x+200)%5,row=(z+200)%5;
 int dx=std::min(col,4-col),dz=std::min(row,4-row);
 // Concentrate homes and shops at the road. The parcel interior contains
 // the agricultural hinterland, rather than another copy of the street.
 bool vertical=dx<dz||(dx==dz&&(g.seed&1));
 if(!g.provinceSeed&&(x==-1||x==0)&&z>=20&&z<35)vertical=true;
 if(!g.provinceSeed&&x>=-15&&x< -10&&(z==24||z==25))vertical=false;
 Frontage<G> f{g,vertical,(vertical?col:row)>2};
 if(dx&&dz){
  if(land==Hamlet)land=Orchard;
  if(col==2&&row==2)return false;
 }
 switch(land){
  case Hamlet:hamlet(f);break;
  case Orchard:orchard(f);break;
  case Paddies:cropland(f,true);break;
  case Homestead:cropland(f,false);break;
  default:return false;
 }
 return true;
}
