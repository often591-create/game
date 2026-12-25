#pragma once

// Included inside ND::WorldDetail. Four basins around the arrival junction
// and eight outer quays leave the street grid and all approaches intact.
template<class G> bool harbour(G& g,float cx,float cz){
 int i=int((g.X-cx)/250.f),j=int((g.Z-cz)/250.f);
 if(i< -2||i>1||j< -2||j>1)return false;
 bool side=i==-2||i==1,end=j==-2||j==1;
 if(side&&end)return false;
 const bool nearView=g.lod==0,farView=g.lod==2;
 const float sx=i<0?-1.f:1.f,sz=j<0?-1.f:1.f;
 const float pi=3.14159265f;
 constexpr uint32_t ivory=0xf7edd7,navy=0x142944,red=0xea4535,iron=0x415369,
   apricot=0xff8d41,aqua=0x48dedf,lit=0xffd28b,jetty=0x656a74,brass=0xdab376;
 // Positive u and v point outwards from the junction, including when
 // the tile is reflected. Reflect the incline as well for inclined beams.
 auto put=[&](float u,float y,float v,float w,float h,float d,uint32_t c,
              uint32_t m=0,float a=0.f,float incline=0.f){
  g.put(g.X+(sx<0?250-u:u),y,g.Z+(sz<0?250-v:v),w,h,d,c,m,sx*sz*a,sz*incline);
 };
 auto beam=[&](float u,float y,float v,float x,float h,float z,float w,
               uint32_t c,uint32_t m=0){
  float a=x-u,b=h-y,d=z-v,r=std::hypot(a,d);
  put((x+u)*.5f,(y+h)*.5f,(z+v)*.5f,w,w,std::hypot(r,b),c,m,
      std::atan2(a,d),std::atan2(b,r));
 };
 // Surface lies between the existing land plane (-.10) and asphalt (0).
 put(125,-.112f,125,227,.16f,227,0x126981,12);
 auto yacht=[&](float u,float v,float boatScale,uint32_t stripe,float angle){
  auto hull=[&](float z,float y,float w,float h,float d,uint32_t c,
                uint32_t m=0,float tilt=0.f){
   put(u+boatScale*z*std::sin(angle),boatScale*y,v+boatScale*z*std::cos(angle),
       boatScale*w,boatScale*h,boatScale*d,c,m,angle,tilt);
  };
  hull(0,.64f,5,1.76f,16,ivory);
  hull(0,11,.23f,22,.23f,navy);
  hull(-3,11.9f,.22f,18.4f,12.2f,ivory,14,-.302f);
  if(farView)return;
  hull(3.55f,10.4f,.2f,15.7f,9.8f,stripe,14,.31f);
  hull(0,1.24f,5.08f,.36f,16.15f,stripe);
  hull(7.99f,.72f,3.77f,1.59f,2.2f,ivory,0,.13f);
  hull(.5f,1.97f,3.96f,.91f,6.2f,navy,5);
  hull(.5f,2.54f,4.13f,.25f,6.5f,ivory);
  hull(0,22,.33f,.52f,.33f,lit,3);
  if(!nearView)return;
  hull(-1,21.51f,.098f,.67f,1.98f,stripe);
  hull(-3.04f,3.18f,.19f,.2f,7.56f,iron);
  hull(-6.41f,1.84f,4.43f,.59f,.34f,brass);
  for(int n=-2;n<=2;n++)hull(n*1.14f,1.97f,4.01f,.86f,.11f,ivory);
  beam(u,20.6f*boatScale,v,u+boatScale*8.8f*std::sin(angle),boatScale*1.47f,
       v+boatScale*8.8f*std::cos(angle),.046f,brass);
 };
 auto marina=[&](float x,float z,bool compact=false){
  put(x,.25f,z,6,.69f,92,0x916854);
  if(!farView)for(int k=-1;k<=1;k++){
   put(x,.31f,z+28*k,45,.78f,2.4f,0xc99370);
   if(!compact)for(int d:{-1,1}){
    put(x+21*d,1,z+28*k,.81f,2.34f,.81f,navy);
    put(x+21*d,2.25f,z+28*k,.87f,.27f,.87f,lit,26);
   }
  }
  yacht(x-11,z-14,.96f,red,.14f);
  yacht(x+11,z+14,1.17f,aqua,-.11f);
  if(nearView&&!compact){
   yacht(x+12,z-14,.72f,apricot,-.18f);
   yacht(x-13,z+14,1.05f,0x479af4,.09f);
  }
 };
 // Raised lantern gallery on a tapered, ten-sided striped tower.
 auto lighthouse=[&](float x,float z){
  put(x,.8f,z,28,1.84f,27,jetty);
  put(x,3,z,16,2.8f,15,navy);
  for(int k=0;k<5;k++){
   float r=6.05f-.64f*k,y=7.4f+k*6;
   uint32_t c=k%2?ivory:red;
   if(farView)put(x,y,z,r*2,6,r*2,c);
   else{
    int count=nearView?10:8;
    for(int n=0;n<count;n++){
     float a=n*2*pi/count;
     put(x+r*std::sin(a),y,z+r*std::cos(a),2*(r+.32f)*std::tan(pi/count),
         6.036f,.49f,c,0,a,.1063f);
    }
    if(nearView)for(float a:{pi,1.5f*pi}){
     float d=r+.27f;
     put(x+d*std::sin(a),y,z+d*std::cos(a),1.15f,2.25f,.1f,navy,0,a,.1063f);
     put(x+(d+.055f)*std::sin(a),y,z+(d+.055f)*std::cos(a),
         .76f,1.81f,.1f,lit,26,a,.1063f);
    }
   }
  }
  put(x,34.94f,z,11,1.14f,11,navy);
  put(x,37.86f,z,6.5f,4.7f,6.5f,0xffdf86,3);
  put(x,40.41f,z,8.2f,.5f,8.2f,iron);
  put(x,42.37f,z,11.8f,3.5f,11.8f,red,13);
  put(x,45,z,.41f,4,.41f,ivory);
  put(x,47.2f,z,.64f,.73f,.64f,red,3);
  if(farView)return;
  put(x,35.39f,z,11.16f,.22f,11.16f,lit,26);
  put(x,37.93f,z,6.64f,.19f,6.64f,brass);
  for(int d:{-1,1}){
   for(int b:{-1,1})put(x+d*3.26f,37.9f,z+b*3.26f,.42f,4.81f,.42f,navy);
   put(x+d*5.28f,36.54f,z,.11f,.14f,10.66f,iron);
   put(x,36.54f,z+d*5.28f,10.66f,.14f,.11f,iron);
   if(nearView)for(int n=-2;n<=2;n++){
    put(x+d*5.28f,36,z+2.64f*n,.095f,1.06f,.095f,iron);
    if(std::abs(n)<2)put(x+2.64f*n,36,z+d*5.28f,.095f,1.06f,.095f,iron);
   }
  }
  if(nearView){
   for(int k=0;k<22;k++){
    float a=k*2*pi/22.f;
    put(x+14*std::sin(a),.12f,z+13*std::cos(a),5.4f,3.36f+(k%3),5.2f,0x726375,15,a);
   }
   put(x-8,2.9f,z,1.2f,2.4f,2.82f,ivory);
   put(x-8.7f,2.86f,z,.32f,2.34f,1.38f,red);
  }
 };
 // A pair of illuminated rims frames the western marina.
 auto wheel=[&](){
  const float x=74,z=107,hub=46;
  auto U=[&](float r){return x+.62f*r;};
  auto V=[&](float r){return z-.7846f*r;};
  put(x,1,z,68,2.42f,68,jetty);
  for(int d:{-1,1}){
   beam(x+21*d,2,z, x,hub,z,2.67f,ivory);
   if(!farView)beam(x,2,z+22*d,x,hub,z,2.67f,ivory);
  }
  put(x,hub,z,6.76f,6.76f,7.5f,lit,3,.902f);
  int count=farView?12:nearView?32:24;
  for(int k=0;k<count;k++){
   float a=k*2*pi/count,b=(k+1)*2*pi/count;
   float r=40*std::cos(a),s=40*std::cos(b),y=hub+40*std::sin(a),h=hub+40*std::sin(b);
   beam(U(r),y,V(r),U(s),h,V(s),.89f,aqua,3);
   if(farView)continue;
   if(k%2==0){
    beam(x,hub,z,U(r),y,V(r),.31f,ivory);
    put(U(r),y-1.6f,V(r),3.3f,2.8f,4.18f,k%4?red:apricot,0,.902f);
    put(U(r),y-1.19f,V(r),3.36f,1.3f,4.24f,lit,26,.902f);
   }
   if(nearView){
    float p=.915f*r,q=.915f*s;
    beam(U(p),hub+.915f*(y-hub),V(p),U(q),hub+.915f*(h-hub),V(q),.42f,lit,3);
    if(k%2)beam(U(p),hub+.915f*(y-hub),V(p),U(r),y,V(r),.4f,iron);
   }
  }
 };
 // Low bow, stepped observation decks, lifeboats and a pair of funnels.
 auto ferry=[&](){
  put(79,.82f,49,108,2.18f,22,red);
  put(79,4.16f,49,110,4.55f,23,navy);
  put(79,6.67f,49,110.5f,.58f,23.5f,ivory);
  for(int k=0;k<3;k++){
   put(80+2*k,8.73f+k*3.6f,49,91-12*k,3.61f,21-2*k,ivory);
   put(80+2*k,9.24f+k*3.6f,49,91.3f-12*k,1.73f,21.31f-2*k,navy,5);
  }
  put(63,19.19f,49,20,3,21,navy,5);
  put(63,20.84f,49,21,.55f,22,ivory);
  for(int k:{0,1}){
   put(91+14*k,21.5f,49,8,8.2f,8,red);
   put(91+14*k,25.81f,49,8.1f,.87f,8.1f,navy);
  }
  put(92,1,69,153,2.32f,10,jetty);
  if(farView)return;
  for(int k=0;k<3;k++){
   put(22-k*3,4.2f+.28f*k,49,4,4.47f-.37f*k,19-6*k,navy);
   put(22-k*3,6.75f+.1f*k,49,4,.52f,20-6*k,ivory);
   put(80+k*2,10.4f+k*3.6f,49,93-12*k,.39f,22-2*k,ivory);
   put(80+k*2,10.19f+k*3.6f,49,93.07f-12*k,.19f,22.11f-2*k,lit,26);
   if(nearView)for(int n=-8+k;n<=8-k;n++){
    put(80+k*2+n*5.2f,9.21f+k*3.6f,49,.42f,1.81f,21.5f-2*k,ivory);
    if((n+k)%3)put(81.5f+k*2+n*5.2f,9.21f+k*3.6f,49,1.78f,1.06f,21.41f-2*k,lit,26);
   }
  }
  put(74,22,49,.54f,10.3f,.54f,iron);
  put(74,27.43f,49,.73f,.57f,.73f,red,3);
  put(74,24,49,.43f,.34f,8.5f,ivory);
  for(int k=0;k<6;k++){
   put(55+11*k,7.24f,37,7.63f,1.63f,2.91f,apricot);
   put(55+11*k,8.16f,37,6.21f,.44f,2.66f,ivory);
   put(31+20*k,1.72f,63.4f,2.3f,2.2f,1.59f,navy);
  }
  for(int k:{29,128})beam(k,6.26f,60,k-8,2.3f,65,.24f,brass);
 };
 // Container crane with twin lattice girders and an overhead spreader.
 auto cargo=[&](float z){
  put(153,1,123,135,2.36f,202,jetty);
  put(54,1.17f,z+29,26,3.1f,114,red);
  put(54,5.76f,z+29,27,6.12f,116,navy);
  put(54,16,z+72,23,14.4f,17,ivory);
  put(54,23,z+72,26,3,19,navy,5);
  for(int d:{-1,1}){
   beam(112+d*20,2,z-9,112+d*11,48,z-9,3.5f,apricot);
   beam(112+d*20,2,z+9,112+d*11,48,z+9,3.5f,apricot);
  }
  put(96,49,z,129,3,22,0xe75627);
  put(112,63,z,4,26,17,apricot);
  beam(33,51,z,112,76,z,1,ivory);
  beam(112,76,z,159,51,z,1,ivory);
  put(112,76.5f,z,4.3f,.81f,18,red,3);
  if(farView){
   put(54,14.74f,z+19,22,11.87f,83,0xa95031);
   return;
  }
  constexpr uint32_t units[]={0x087f99,0xcb4e39,0xe19f42,ivory,0x44918c,0xb83e34};
  for(int d:{-1,1}){
   put(96,54,z+d*10,129,.91f,1.18f,apricot);
   put(96,48,z+d*11.1f,129,.43f,.32f,lit,26);
   beam(94,14,z+d*9,130,14,z+d*9,2.15f,apricot);
   beam(102,49,z+d*9,112,76,z+d*9,1.7f,apricot);
   beam(35,54,z+d*10,112,76,z+d*8,1.f,iron);
   put(54,37.76f,z+5*d,.25f,19.51f,.25f,navy);
   if(nearView)for(int n=0;n<24;n++)
    beam(32+n*5.33f,n%2?54:50,z+d*10,32+(n+1)*5.33f,n%2?50:54,z+d*10,.51f,apricot);
  }
  put(54,28,z,6,.9f,13,brass);
  put(54,26.12f,z,5.4f,2.9f,12,0x2987b1);
  put(71,44,z,7.7f,7.1f,8,apricot);
  put(71,43,z,7.89f,2.86f,8.1f,navy,5);
  put(54,24.84f,z+72,27,.71f,20,ivory);
  put(54,29,z+72,.47f,8,.47f,ivory);
  put(54,33,z+72,.88f,.81f,.88f,red,3);
  for(int r=0;r<6;r++)for(int k=0;k<4;k++){
   float t=z-15.5f+r*13.73f;
   uint32_t c=units[(3*r+k+2*(k%2))%6];
   put(45.18f+5.87f*k,14.84f,t,5.69f,12.06f,13.44f,c);
   if(nearView&&k==0)for(int n=1;n<4;n++)
    put(42.29f,8.92f+n*2.98f,t,.15f,.16f,13.5f,iron);
  }
  if(nearView)for(int k=0;k<16;k++)
   put(153+k%4*15,7.16f,44+k/4*8,14.61f,10,7.68f,units[k%6]);
 };
 if(!side&&!end){
  if(j<0&&i>=0){
   lighthouse(42,31);
   yacht(23,61,1.05f,0x298ac8,.28f);
   if(!farView)marina(149,144,true);
  }else if(j<0){
   wheel();
   yacht(25,46,1.14f,apricot,-.34f);
   if(!farView)yacht(39,28,.84f,aqua,.37f);
  }else if(i<0){
   ferry();
   if(!farView){
    marina(175,154,true);
    // Port-hand beacon at the mouth of the ferry basin.
    put(22,.43f,19,7.8f,1.2f,7.8f,iron);
    put(22,4.18f,19,2.6f,6.4f,2.6f,red);
    put(22,5.41f,19,2.71f,1.29f,2.71f,ivory);
    put(22,7.64f,19,4.37f,.54f,4.37f,navy);
    put(22,8.96f,19,1.66f,2.12f,1.66f,0xff381e,3);
    put(22,10.26f,19,2.34f,.6f,2.34f,red);
   }
  }else{
   cargo(103);
   if(!farView)yacht(26,24,.93f,0x2899cc,-.87f);
  }
 }else if(side&&(i<0)==(j<0))cargo(111);
 else if(end&&(i<0)==(j<0))ferry();
 else{
  marina(67,89);
  if(!farView)marina(165,148);
 }
 // A public timber walk sits just outside the road's existing barrier.
 if(!farView){
  put(13.2f,.13f,125,3.44f,.49f,227,0xc08c65);
  put(14.88f,.43f,125,.21f,.23f,227,brass);
  if(nearView)for(int k=0;k<18;k++){
   float z=18+k*12.5f;
   put(14.36f,.83f,z,.7f,1.2f,.7f,navy);
   put(14.36f,1.51f,z,.73f,.21f,.73f,lit,26);
  }
 }
 return true;
}
