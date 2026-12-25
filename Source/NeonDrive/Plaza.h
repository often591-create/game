#pragma once
// Four blocks share one suspended ring over the junction.  Mirrored
// coordinates keep the centreline, portal and screens aligned in every city.
template<class G> bool plaza(G& g,float cx,float cz){
 const float dx=g.X+125-cx,dz=g.Z+125-cz;
 if(std::abs(dx)>125||std::abs(dz)>125)return false;
 const float sx=dx>0?1.f:-1.f,sz=dz>0?1.f:-1.f;
 const uint32_t trim=sx>0?0x5cefff:0xff428d;
 constexpr uint32_t metal=0x435470,ink=0x121e30,pearl=0xffce97;
 auto add=[&](float x,float h,float z,float w,float tall,float d,uint32_t color,uint32_t mat=0,float yaw=0){
  g.put(cx+sx*x,h,cz+sz*z,w,tall,d,color,mat,yaw);
 };
 add(125,.02f,125,227,.21f,227,0x35415b);
 const float beacon=116+float(g.seed%105);
 // Street-level atrium and two setbacks framed by a pair of fins.
 add(53,15,71,58,30,108,0x1e374a,1);
 add(54,30+beacon*.5f,71,49,beacon,78,0x2a385e,1);
 add(54,beacon+43,71,38,26,61,0x294760,1);
 add(54,beacon+56,71,39,.82f,62,trim,3);
 add(151,53,58,94,106,77,0x362f58,1);
 add(198,72,173,53,144,72,0x1b3550,1);
 add(116,33,167,52,66,88,0x243551,1);
 add(43,28,176,48,56,81,0x203e57,1);
 // Keep the pedestrian ring continuous when it straddles a LOD boundary.
 add(19,9,19,3.2f,18,3.2f,metal);
 const int segments=g.lod==2?4:8;
 for(int i=0;i<segments;i++){
  float a=(i+.5f)*halfPi/segments,angle=halfPi/(2*segments);
  float radius=27.f*std::cos(angle),len=58.6f*std::sin(angle);
  float x=radius*std::cos(a),z=radius*std::sin(a),yaw=-sx*sz*a;
  add(x,16,z,4.1f,3.3f,len,metal,0,yaw);
  add(x,14.28f,z,4.25f,.18f,len+.07f,trim,3,yaw);
  if(g.lod<2)add(x,16,z,4.24f,2.31f,len+.02f,0x27446f,1,yaw);
  if(!g.lod){
   add(x,17.76f,z,4.29f,.19f,len+.14f,pearl,3,yaw);
   add(x,16,z,4.39f,2.8f,.21f,ink,0,yaw);
  }
 }
 if(g.lod==2)return true;
 add(19,9,17.34f,.48f,18,.14f,trim,3);
 add(24,16,19,8,3.4f,6,ink);
 add(24,17.6f,19,8,.19f,6.2f,trim,3);
 // Coloured fascia, projecting screens, shop windows and warm canopies.
 for(int s:{-1,1}){
  const float z=71+36*s;
  add(29,beacon*.5f+28,z,2.5f,beacon+11,3.2f,metal);
  add(27.6f,beacon*.5f+28,z,.43f,beacon+11,1.18f,trim,3);
 }
 for(int i=0;i<3;i++){
  const float z=37.f+i*35;
  add(23.6f,14.6f,z,2.1f,18.8f,34,ink);
  add(22.46f,14.6f,z,.25f,18,33.1f,i==1?pearl:trim,28+(i+int(sx*sz>0))%3);
 }
 add(22,5.2f,71,6,.63f,108,metal);
 add(18.9f,5.14f,71,.35f,.31f,108,trim,3);
 add(23.72f,26.7f,71,.75f,1.24f,108,trim,3);
 add(43,15,135,49,18,1,ink);
 add(43,15,134.42f,47,16,.21f,trim,3);
 if(g.lod)return true;
 for(int i=0;i<16;i++){
  float z=21+6.68f*i;
  add(23.71f,2.5f,z,.81f,5,.33f,metal);
  add(23.87f,2,z+3.3f,.44f,3.7f,5.96f,0x273e58,1);
  add(21.1f,4.83f,z,4.42f,.12f,.16f,pearl,3);
 }
 for(int j=0;j<8;j++){
  add(29.21f,36+j*6.5f,71,1.1f,.27f,69,trim,3);
  add(151,27+j*9.4f,58,94.7f,.28f,77.8f,0xc778ff,3);
 }
 // Slender vertical blade signs along the second stretch of pavement.
 for(int j=0;j<6;j++){
  float z=146+12*j;
  add(16,12,z,7,19,.8f,ink);
  for(int side:{-1,1})for(int k=0;k<5;k++)
   add(16,5.6f+3.19f*k,z+side*.47f,4.9f,.84f,.2f,j%2?pearl:trim,3,0);
 }
 return true;
}
