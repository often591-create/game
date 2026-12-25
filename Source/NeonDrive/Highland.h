#pragma once
// The inner four blocks form a temple precinct. Twelve surrounding blocks
// continue its ridgeline. Local u,v start at the corner nearest the square.
template<class G> bool highland(G& g,float cx,float cz){
 int i=int((g.X-cx)/Tile),j=int((g.Z-cz)/Tile);
 if(i< -2||i>1||j< -2||j>1)return false;
 float sx=i<0?-1.f:1.f,sz=j<0?-1.f:1.f;
 float x=g.X+(i<0?Tile:0.f),z=g.Z+(j<0?Tile:0.f);
 bool inner=(i==0||i==-1)&&(j==0||j==-1);
 bool tower=inner&&j==0&&i==0,gate=i==0&&j==-1;
 bool nearView=g.lod==0,midView=g.lod<2;
 constexpr uint32_t red=0xd7331c,wood=0x67251b,ink=0x202638,jade=0x235459,
  gold=0xffba4a,stone=0xa3998e,plaster=0xffebca,fire=0xff6c20;
 auto p=[&](float u,float y,float v,float w,float h,float d,uint32_t c,
            uint32_t kind=0,float yaw=0,float tilt=0){
  g.put(x+sx*u,y,z+sz*v,w,h,d,c,kind,yaw,tilt);
 };
 Rng r{hash(i,j,g.seed)};
 // Summits stay fixed across LOD boundaries, even above the distant canopy.
 auto peak=[&](float u,float v,float w,float h){
  float height=h*(.8f+.4f*r.next());
  p(u,height*.5f-2,v,w,height,w*.91f,0x45655f,13,r.next()*6.f);
 };
 peak(143,145,181,inner?108:190);
 peak(88,181,110,inner?76:142);
 peak(169,82,124,inner?67:147);
 peak(50,116,70,inner?40:88);
 if(midView){
  p(125,0,125,227,.21f,227,0x3a634d);
  p(66,.145f,53,47,.05f,69,0x287073,12);
  p(65,.39f,52,48,.53f,3.6f,wood);
  for(int s:{-1,1}){
   p(65,1.07f,52+s*1.7f,49,.89f,.23f,red);
   if(nearView&&!gate)for(int k=0;k<9;k++)
    p(42+k*5.8f,1.1f,52+s*1.7f,.32f,1.3f,.32f,wood);
  }
 }
 // A square hipped roof uses a four-sided cone rotated by 45 degrees.
 int floors=tower?5:inner&&j==0?3:inner?2:1+int(g.seed%3);
 float u=tower?35.f:inner&&j<0?54.f:34.f,v=j<0&&inner?85.f:33.f;
 if(!inner&&(g.seed&4)){u=43;v=183;}
 float pitchY=tower?6.45f:5.5f;
 p(u,1,v,26,2.5f,26,stone);
 for(int f=0;f<floors;f++){
  float a=2+pitchY*f,w=23-2.6f*f,b=w*.61f,h=a+pitchY;
  p(u,(a+h)*.5f,v,b,pitchY,b,red);
  p(u,h+2,v,w*1.4142f,4,w*1.4142f,jade,14,halfPi*.5f);
  if(!midView)continue;
  p(u,h-.23f,v,w,.53f,w,ink);
  p(u,h-.6f,v,w*.91f,.16f,w*.91f,gold,3);
  p(u,h-2.25f,v,b+.17f,1.65f,b+.17f,plaster);
  if(!nearView)continue;
  for(int du:{-1,1})for(int dv:{-1,1}){
   p(u+du*b*.5f,h-2.3f,v+dv*b*.5f,.55f,3.5f,.55f,wood);
   p(u+du*w*.48f,h+.52f,v+dv*w*.48f,.77f,1.54f,.77f,gold,13);
  }
  p(u,h-3.35f,v,b+1.9f,.32f,b+1.9f,wood);
 }
 float tip=2+pitchY*floors+4;
 p(u,tip+2.3f,v,.37f,5.2f,.37f,gold,3);
 if(midView){
  for(int k=0;k<3;k++)p(u,tip+.68f+k,v,2.5f-.52f*k,.8f,2.5f-.52f*k,gold,15);
  for(int k=0;k<5;k++)p(u,.22f+k*.22f,v-16.6f+k,11,.45f+k*.44f,1.2f,stone);
 }
 // A single tile owns both sides of the gate. The lowest suspended
 // detail leaves over eight metres clear above the avenue.
 if(gate){
  for(int s:{-1,1}){
   p(s*13.7f,6.14f,24,1.72f,12.6f,1.72f,red);
   if(!midView)continue;
   p(s*13.7f,1,24,2.7f,2,2.7f,ink);
   p(s*13.7f,2.15f,24,1.94f,.33f,1.94f,gold);
   p(s*13.7f,11.92f,24,3.8f,.7f,3.8f,wood);
   p(s*16.7f,13.54f,24,4,.74f,7.2f,ink,0,halfPi,.27f*s);
   p(s*16.7f,13.12f,24,4,.12f,7.2f,gold,3,halfPi,.27f*s);
   if(nearView)for(int l=0;l<3;l++){
    float t=s*(8.5f+1.6f*l);
    p(t,9.53f,24,.14f,1.5f,.14f,wood);
    p(t,8.97f,24,1.1f,1.33f,1.1f,fire,15);
    p(t,8.97f,24,1.05f,.27f,1.06f,gold,3);
   }
  }
  p(0,10.12f,24,32,.8f,1.05f,red);
  p(0,12.74f,24,29,.79f,3.95f,ink);
  if(midView){
   p(0,12.19f,24,30,.55f,2.58f,red);
   p(0,11.23f,24,3.33f,3.34f,1.7f,gold);
   p(0,11.23f,24,2.93f,3,1.79f,ink);
   p(0,11.23f,24,1.91f,1.9f,1.9f,gold,3,halfPi,.7854f);
  }
 }
 if(!midView)return true;
 // Lantern arcade along the south approach. Separate lintels, exposed
 // timber posts, sliding paper screens, and two pitched planes per roof.
 if(inner&&j<0){
  p(27,.46f,47,23,.76f,57,stone);
  p(29,3.4f,47,14,5.4f,54,wood);
  p(21.86f,3.14f,47,.32f,3.81f,53,plaster);
  if(nearView){
   for(int k=0;k<3;k++)p(21.65f,1.76f+1.37f*k,47,.18f,.1f,53,wood);
   p(21.63f,5.33f,47,.51f,.58f,54,red);
   p(16.77f,.96f,47,.36f,.26f,57,ink);
   for(int k=0;k<6;k++)p(13.88f,.34f,20.5f+k*9.5f,3.5f,1.4f,7.8f,
                           k%2?0x387950:0x47683f,15,.14f);
  }
  p(18,5.53f,47,.72f,.63f,56,red);
  p(18,5.13f,47,.75f,.14f,56,gold,3);
  for(int s:{-1,1}){
   p(26.4f+s*5.66f,7.04f,47,57,.72f,12,jade,0,halfPi,-s*sx*.224f);
   p(26.4f+s*11.47f,5.71f,47,.47f,.58f,58,ink);
  }
  p(26.4f,8.56f,47,.89f,.84f,58,ink);
  for(int k=0;k<=9;k++){
   float a=20+6*k;
   p(18,3,a,.7f,5.3f,.7f,red);
   if(!nearView)continue;
   p(18,.92f,a,1,1.21f,1,ink);
   p(18,4.93f,a,1.37f,.43f,1.37f,wood);
   p(21.51f,3,a,.51f,4.65f,.36f,wood);
   if(k==9)continue;
   p(21.6f,3,a+3,.27f,4.42f,.15f,wood);
   p(17.66f,4.8f,a+3,.16f,.75f,.15f,ink);
   p(17.66f,4.07f,a+3,1.26f,1.4f,1.26f,0xff4518,15);
   p(17.66f,4.07f,a+3,1.15f,.62f,1.16f,fire,3);
   p(17.66f,3.31f,a+3,.48f,.2f,.48f,gold);
  }
 }
 // Clustered blossom crowns, taller at the ends to frame the view.
 for(int k=0;k<7;k++){
  float a=k<3?16.5f:18.f,b=k==0?17.45f:k==1?34.f:k==2?57.f:84.f+(k-3)*40;
  bool porch=inner&&j<0&&k<3;
  if(porch)a=14.42f;
  float h=5.f+1.7f*r.next();
  p(a,h*.45f,b,.61f,h,.64f,wood);
  p(a,h,b,porch?5.6f:8.7f,4.28f,10.4f,0xf58198,15,porch?0.f:float(k));
  if(nearView){
   p(a-.23f,h+.93f,b+2.85f,5.69f,4.05f,6.8f,0xffc6cf,15,0);
   p(a+.94f,h+1.13f,b-2.75f,7,3.92f,6.83f,0xff9b9d,15,.21f*k);
   p(a,h+.03f,b,1.05f,.41f,5.52f,wood,0,0,.32f);
  }
 }
 int trees=nearView?(gate?6:inner&&j<0?14:40):9;
 for(int k=0;k<trees;k++){
  float a=26+r.next()*195,b=k%2?221-r.next()*8:21+r.next()*9;
  if(a<49||(inner&&j<0&&a<85))continue;
  float h=9+13*r.next();
  p(a,h*.48f,b,h*.54f,h,h*.54f,k%2?0x215449:0x307458,13);
  if(nearView)p(a,h*.3f,b,h*.66f,h*.63f,h*.66f,0x193c38,13);
 }
 return true;
}
