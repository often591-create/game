#pragma once
#include <algorithm>
#include <vector>
namespace ND {
// Two ways to draw the same shadows: every one traced, or those of the distant
// town looked up. Which is faster depends on the graphics chip, and nothing but
// a clock on that chip can tell. So both take turns for a few seconds, once per
// kind of place, in short blocks that share the scene and the clock rate. The
// second way has to win clearly; without a measurement it is not used.
class Choice {
public:
 static constexpr int warm=240,block=24,rounds=10,skip=6;
 // Called once per drawn frame. True: draw this one with the pictures.
 // able: both ways can be drawn. moving: driving, not a menu or a photo.
 bool turn(bool able,bool moving){
  if(!able)return false;
  if(done)return better;
  if(moving)at++;
  if(at<=warm)return false;
  const int k=at-warm-1;
  if(k>=block*rounds){finish();return better;}
  return (k/block)&1;
 }
 // The pictures have to be there before they are timed.
 bool wanted()const{return done?better:at>warm-90;}
 // Whether the frame just begun counts: not the first few after a change.
 bool counts()const{const int k=at-warm-1;return !done&&k>=0&&k<block*rounds&&k%block>=skip;}
 void add(bool second,float ms){if(!done&&ms>0&&ms<200)times[second].push_back(ms);}
 // Tests and pictures: no measurement, this one.
 void force(bool second){done=true;better=second;}
 bool settled()const{return done;}
 float cost(bool second)const{return result[second];}
private:
 void finish(){
  done=true;
  for(int i=0;i<2;i++){auto& t=times[i];if(t.size()<size_t(block)){better=false;continue;}std::nth_element(t.begin(),t.begin()+t.size()/2,t.end());result[i]=t[t.size()/2];}
  better=result[0]>0&&result[1]>0&&result[1]<result[0]*.96f;
 }
 int at=0;bool done=false,better=false;float result[2]{-1,-1};std::vector<float> times[2];
};
}
