#pragma once

// The winter quarter spans four blocks in each direction. Local coordinates
// (u,v) run away from the waterfront and along it. Rotate the northern pair
// so the driving approach and the side-on photo both frame a palace facade.
template<class G> bool northern(G& g,float cx,float cz){
 const float dx=g.X-cx,dz=g.Z-cz;
 if(dx< -500||dx>=500||dz< -500||dz>=500)return false;
 const bool court=dx>=-250&&dx<250&&dz>=-250&&dz<250;
 const bool turn=dz>=0;
 const float sx=dx<0?-1.f:1.f,sz=dz<0?-1.f:1.f;
 const float ox=g.X+(sx<0?250:0),oz=g.Z+(sz<0?250:0);
 auto place=[&](float u,float y,float v,float w,float h,float d,uint32_t tint,
                uint32_t mat=0,float tilt=0.f){
  g.put(ox+sx*(turn?v:u),y,oz+sz*(turn?u:v),w,h,d,tint,mat,
        turn?halfPi:0.f,tilt*(turn?sx:sz));
 };
 constexpr uint32_t snow=0xe4f5ff,shadow=0x90b6cf,slate=0x214468;
 constexpr uint32_t gold=0xffbb62,glacier=0x8aeaff,pine=0x16464a;
 const int lod=g.lod;
 place(125,.03f,125,227.5f,.30f,227.5f,snow);
 auto fir=[&](float u,float v,float h){
  if(lod==2){place(u,h*.5f,v,h*.48f,h,h*.48f,pine,13);return;}
  if(!lod)place(u,h*.16f,v,.44f,h*.32f,.44f,0x654b40);
  const int tiers=lod?1:3;
  for(int k=0;k<tiers;k++){
   const float y=h*(.13f+.21f*k),w=h*(.50f-.082f*k);
   const float length=h*(lod?.87f:.57f-.06f*k);
   place(u,y+length*.5f,v,w,length,w,pine,13);
   place(u,y+length*.61f,v,w*.89f,length*.80f,w*.89f,snow,13);
  }
 };
 // A closed gable with deep snowy eaves, timber floor band and lit windows.
 auto cottage=[&](float u,float v,int index){
  constexpr uint32_t paint[]={0x9d393c,0xc6783d,0x295874,0x51716d};
  const uint32_t wall=paint[(g.seed+index)%4];
  const float h=7.f+float((g.seed>>index)&3);
  place(u,h*.5f,v,19,h,18,wall);
  if(lod==2)return;
  place(u,h+1.7f,v,19,3.4f,10,wall);
  for(float s:{-1.f,1.f})
   place(u,h+2.55f,v+5.1f*s,22,1.16f,13.3f,snow,0,-s*.62f);
  place(u+5,h+5,v+3,1.8f,6,1.8f,0x733e3a);
  place(u-9.58f,h+.85f,v,.26f,2.1f,2.1f,gold,3);
  if(lod)return;
  place(u,h*.49f,v,19.6f,.45f,18.5f,0x472e35);
  place(u,1.65f,v,19.36f,3.3f,2.35f,0x482e32);
  for(float s:{-1.f,1.f}){
   place(u,h*.5f,v+8.6f*s,19.4f,h,.55f,0xfbead2);
   for(float k:{.26f,.74f}){
    place(u,h*k,v+5*s,19.18f,1.85f,2.65f,gold,3);
    if(court)place(u,h*k,v+5*s,19.27f,2,.15f,slate);
    place(u+5*s,h*k,v,2.5f,1.85f,18.1f,gold,3);
   }
  }
 };
 if(!court){
  // A serrated backdrop to the lake beyond the village, kept off the streets.
  const float peak=128.f+float(g.seed%58);
  place(125,peak*.5f,120,142,peak,147,0x7189a3,13);
  place(104,42,178,95,84,81,0x94a7b9,13);
  place(166,49,69,64,98,87,0x75889d,13);
  for(int i=0;i<4;i++){
   cottage(33,35+59.f*i,i);
   cottage(216,40+57.f*i,4+i);
   fir(20,65+45.f*i,10+float((g.seed>>i)&3));
   fir(231,60+43.f*i,13+float((g.seed>>(i+4))&3));
  }
  if(lod<2)for(int i=0;i<2;i++){
   fir(65+76.f*i,24,16+i);
   fir(90+74.f*i,227,17-i);
  }
  return true;
 }

 // The palace sits on the far shore. Keep the interval 34..62 clear on
 // the viewing side of the frozen pool to frame the gate from street level.
 const float lift=float((g.seed>>10)%6);
 place(98,6,55,48,12,66,shadow);
 auto tower=[&](float u,float v,float w,float h,float spire){
  const float r=w*.5f;
  place(u,h*.5f,v,w,h,w,0xbad6e6);
  place(u,h+spire*.5f,v,w*1.53f,spire,w*1.53f,slate,13);
  if(lod==2)return;
  place(u,h+spire*.66f,v,w*1.12f,spire*.72f,w*1.12f,snow,13);
  place(u,h-.45f,v,w+1.36f,1.1f,w+1.36f,snow);
  place(u,h-1.13f,v,w+.8f,.26f,w+.8f,glacier,3);
  place(u,h+spire+.66f,v,.32f,2.65f,.32f,gold,3);
  for(float s:{-1.f,1.f}){
   place(u-r,h-4.4f,v+s*w*.21f,.23f,4.15f,1.15f,gold,3);
   if(!lod){
    place(u-r,h*.45f,v+s*(r-.22f),.8f,h*.90f,.79f,snow);
    place(u,h-4.4f,v+s*r,1.8f,4.25f,.24f,gold,3);
   }
  }
  if(lod)return;
  place(u,h-7.2f,v,w+.79f,.56f,w+.79f,slate);
  place(u-r,5.7f,v,.2f,6.1f,1.6f,slate);
  place(u-r-.08f,5.9f,v,.16f,5.65f,.88f,glacier,3);
  place(u,h+spire+1.37f,v+1.48f,.17f,1.35f,3,0xc62c4a);
 };
 tower(121,55,16,31+lift,21);
 tower(111,23,12,22,15);
 tower(111,87,12,22,15);
 tower(74,29,11,15,12);
 tower(74,81,11,15,12);
 cottage(38,127,1);
 cottage(36,195,3);
 fir(20,32,10);
 fir(20,66,11);
 fir(25,90,10);
 fir(22,159,13);
 fir(20,223,16);
 const float ridge=78+lift*5;
 place(175,ridge*.5f,166,112,ridge,120,0x788fab,13);
 if(lod==2)return true;
 place(44,.18f,55,40,.16f,66,0x65adcf,5);
 place(47,.33f,55,52,.36f,5.5f,0x7093ac);
 place(98,12,55,50,1.16f,68,snow);
 place(92,9,55,42,18,17,0xc6e2ef);
 for(float s:{-1.f,1.f}){
  place(91,21,55+s*5.4f,44,1.09f,14.2f,slate,0,-s*.67f);
  if(!lod)place(91,21.68f,55+s*5.4f,44,.48f,14.2f,snow,0,-s*.67f);
 }
 place(71,5,55,.32f,10,8,slate);
 place(70.8f,5.2f,55,.22f,9.8f,6,gold,3);
 for(float s:{-1.f,1.f}){
  place(70.6f,12,55+s*2,.4f,.44f,6,glacier,3,-s*.8f);
  for(int k=0;k<3;k++){
   float v=55+s*(11.f+k*5.1f);
   place(74,6,v,.22f,6.6f,1.65f,gold,3);
   if(!lod)place(74,5.8f,v+2.2f*s,1.56f,11.6f,.82f,snow);
  }
 }
 if(!lod){
  place(70.53f,5,55,.22f,10,.39f,slate);
  place(70.8f,15.5f,55,.51f,2.7f,2.7f,gold,3);
  for(float s:{-1.f,1.f}){
   place(47,.79f,55+2.63f*s,52,.13f,.2f,glacier,3);
   for(int i=0;i<4;i++){
    float u=21+14.f*i;
    place(u,1.03f,55+3*s,.29f,1.86f,.29f,slate);
    place(u,2.15f,55+3*s,.54f,.72f,.54f,gold,3);
    place(u,2.63f,55+3*s,.92f,.43f,.92f,snow,14);
   }
  }
 }
 fir(47,101,12);
 fir(60,19,14);
 fir(65,117,16);
 fir(206,27,16);
 return true;
}
