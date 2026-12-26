#pragma once
#include "World.h"

// Game hours in local solar time.
// Values below are a game balance curve, not measurements of public roads.
namespace ND { namespace TrafficClock {
// The signal clock runs one in-game hour in 30 real seconds. The automatic day
// is slower, so a whole day and night takes one real hour.
constexpr float secondsPerHour=30.f,daySecondsPerHour=150.f;
constexpr int caps[]={12,22,32,96};
inline float wrap(float h){return h-24.f*std::floor(h/24.f);}
inline int period(float h){
 h=wrap(h);
 return h<5?0:h<7?1:h<10?2:h<12?3:h<16?4:h<18?5:h<20?6:7;
}
inline float smooth(float v){v=sat(v);return v*v*(3.f-2.f*v);}
inline float daylight(float h){
 h=wrap(h);
 float nearNoon=12.f-std::abs(h-12.f);
 if(nearNoon<=6)return .36f*smooth((nearNoon-4.8f)/1.2f);
 return .36f+.64f*smooth((nearNoon-6.f)/3.f);
}
// Offset the initial phase to give a red northbound light at morning rush.
// The two axes both stop during clearance. A fixed sun can still use a
// running signal clock, supplied by Game::signalHour().
inline float phase(float hour){
 float t=wrap(hour)*secondsPerHour+1.75f;
 return t-20.f*std::floor(t/20.f);
}
inline bool green(float hour,bool east){
 float t=phase(hour);
 return east?t<8.75f:(t>=10.f&&t<18.75f);
}
inline int aspect(float h,bool east){
 if(green(h,east))return 2;
 float t=phase(h)-(east?0.f:10.f);
 return t>=8.75f&&t<9.55f?1:0;
}
// Distinct 24-hour profiles. Harbour shifts start earlier than offices;
// tourist areas peak after lunch, rural roads have a smaller commuter wave.
enum Profile {Centre,Port,Urban,Leisure,Country,Barren,Motorway};
constexpr int loads[7][24]={
 {43,35,30,26,25,33,54,84,100,90,69,65,72,67,64,71,86,100,98,81,74,67,60,51},
 {31,27,25,24,29,48,80,95,91,73,64,61,63,65,70,79,96,92,70,55,47,41,38,35},
 {31,26,19,17,19,27,47,75,87,71,59,54,62,58,55,65,79,91,83,72,59,53,46,38},
 {26,21,15,13,11,16,21,27,38,51,60,69,74,77,81,78,72,67,59,54,44,41,36,30},
 {16,14,11,10,12,18,27,38,43,36,30,30,34,32,33,37,39,45,41,35,29,23,20,18},
 {11,10,8,7,7,9,15,22,26,23,21,19,21,22,23,25,27,32,30,26,21,17,14,12},
 {35,31,24,21,20,26,38,61,73,68,61,58,59,55,56,64,71,82,78,73,61,51,45,39}
};
inline float flow(int profile,float hour){
 float h=wrap(hour);
 int k=int(h)%24;
 float a=float(loads[profile][k]),b=float(loads[profile][(k+1)%24]);
 return (a+(b-a)*smooth(h-std::floor(h)))*.01f;
}
inline int demand(int level,float hour,float x,float z,int64_t rx,int64_t rz){
 level=level<0?0:level>3?3:level;
 WorldDetail::resolve(x,rx);WorldDetail::resolve(z,rz);
 int district=WorldDetail::planFor(rx,rz).cityAt(x,z);
 int profile=Country;
 if(district>=0)profile=district==0?Centre:district==1?Port:Urban;
 else if(std::abs(std::abs(x)-43750.f)<18||std::abs(std::abs(z)-43750.f)<18||x>=31250.f)profile=Motorway;
 else if(x>25000.f)profile=Leisure;
 else if(x< -15000.f||z< -15000.f)profile=Barren;
 int limit=caps[level];
 int count=int(std::round(flow(profile,hour)*limit));
 return count<6?6:count>limit?limit:count;
}
}}
