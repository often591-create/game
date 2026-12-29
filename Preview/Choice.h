#pragma once
#include <algorithm>
#include <vector>
namespace ND {
// Ways to draw the same frame: 0 every shadow traced, 1 rays only close to the
// car and the rest looked up in pictures, 2 as 1 with fewer mirror rays. Which
// is faster depends on the graphics chip, and nothing but a clock on that chip
// can tell. So they take turns for a few seconds, once per kind of place, in
// short blocks that share the scene and the clock rate. Way 1 has to win
// clearly; without a measurement it is not used. If it does not, it gets two
// more chances later: the first place may have been an odd one. Way 2 then has to
// beat way 1. It leaves out mirror rays whose picture nobody could tell apart:
// far along a dry road by day, and on the paint of distant cars.
class Choice {
public:
 static constexpr int ways=3,warm=240,block=24,rounds=12,skip=6,again=1800;
 // Called once per drawn frame: the way to draw this one.
 // able: all ways can be drawn. moving: driving, not a menu or a photo.
 int turn(bool able,bool moving){
  if(!able)return 0;
  if(done){
   if(best||fixed||tries>=3||!moving||++since<again)return best;
   done=false;at=warm-90;since=0;for(auto& t:times)t.clear();
  }
  if(moving)at++;
  if(at<=warm)return 0;
  const int k=at-warm-1;
  if(k>=block*rounds){finish();return best;}
  return (k/block)%ways;
 }
 // The pictures have to be there before they are timed.
 bool wanted()const{return done?best>0:at>warm-90;}
 // Whether the frame just begun counts: not the first few after a change.
 bool counts()const{const int k=at-warm-1;return !done&&k>=0&&k<block*rounds&&k%block>=skip;}
 void add(int way,float ms){if(!done&&way>=0&&way<ways&&ms>0&&ms<200)times[way].push_back(ms);}
 // Tests and pictures: no measurement, this one.
 void force(int way){done=fixed=true;best=way;}
 bool settled()const{return tries>0||fixed;}
 float cost(int way)const{return result[way];}
private:
 void finish(){
  done=true;tries++;
  for(int i=0;i<ways;i++){auto& t=times[i];if(t.size()<size_t(block))continue;std::nth_element(t.begin(),t.begin()+t.size()/2,t.end());result[i]=t[t.size()/2];}
  best=result[0]>0&&result[1]>0&&result[1]<result[0]*.96f?1:0;
  if(best&&result[2]>0&&result[2]<result[1]*.97f)best=2;
 }
 int at=0,best=0,tries=0,since=0;bool done=false,fixed=false;float result[ways]{-1,-1,-1};std::vector<float> times[ways];
};
}
