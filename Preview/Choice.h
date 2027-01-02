#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
namespace ND {
// Ways to draw the same frame: 0 every shadow traced, 1 rays only close to the
// car and the rest looked up in pictures, 2 as 1 with one shading result for two
// pixels side by side on the road, and without mirror rays whose picture nobody
// could tell apart, 3 as 2 on walls and pavements too. Which is faster depends
// on the graphics chip and on the place: in open fields under a clear sky the
// shadows cost most, in the rain the mirror images do. Nothing but a clock on
// that chip can tell. So they take turns for a few seconds in short blocks that
// share the scene and the clock rate. Afterwards the winner is watched: when
// its time drifts away from what was measured the place has changed, and they
// take turns again, as they do from time to time anyway.
class Choice {
public:
 static constexpr int ways=4,warm=240,block=16,rounds=12,skip=5,rest=3600,soon=420,drift=45;
 // Called once per drawn frame: the way to draw this one.
 // able: all ways can be drawn. moving: driving, not a menu or a photo.
 int turn(bool able,bool moving){
  if(!able)return 0;
  if(done){
   if(fixed||!moving)return best;
   since++;
   if(since<rest&&!(since>=pause&&odd>=drift))return best;
   done=false;at=warm-90;for(auto& t:times)t.clear();
  }
  if(moving)at++;
  if(at<=warm)return best;
  const int k=at-warm-1;
  if(k>=block*rounds){finish();return best;}
  return (k/block)%count;
 }
 // The pictures have to be there before they are timed.
 bool wanted()const{return best>0||!done&&at>warm-90;}
 // Whether the frame just begun counts: not the first few after a change.
 bool counts()const{const int k=at-warm-1;return !done&&k>=0&&k<block*rounds&&k%block>=skip;}
 // Between the turns every eighth frame is timed as well.
 bool watches()const{return done&&!fixed&&since%8==0;}
 void add(int way,float ms){
  if(way<0||way>=ways||!(ms>0)||ms>=200)return;
  if(!done){if(at>warm)times[way].push_back(ms);return;}
  if(way!=best||!(result[best]>0))return;
  seen=seen>0?seen+.12f*(ms-seen):ms;
  odd=std::abs(seen/result[best]-1.f)>.30f?odd+8:0;
 }
 // Tests and pictures: no measurement, this one.
 // Where pixels can be shaded in pairs, that is also the best first guess, so
 // the first seconds before the clock has spoken are not the slowest ones.
 void limit(int n){count=n;if(n>3&&!tries&&!fixed)best=3;}
 // What an earlier start found out: begin with that, and look again only when
 // the times drift away from it.
 void recall(int way,const float* cost){if(fixed||tries||!(cost[way]>0))return;best=way;for(int i=0;i<ways;i++)result[i]=cost[i];done=true;tries=1;since=odd=0;seen=0;pause=soon;}
 int gone()const{return done?1:at;}int whole()const{return done?1:warm+block*rounds;}
 // Three that are equally good to look at: no first guess but the plain one.
 static Choice flat(){Choice c;c.count=3;return c;}
 void force(int way){done=fixed=true;best=way;}
 bool settled()const{return tries>0||fixed;}
 float cost(int way)const{return result[way];}
 int now()const{return best;}
private:
 void finish(){
  const int before=best;done=true;tries++;since=odd=0;seen=0;
  for(int i=0;i<ways;i++){auto& t=times[i];result[i]=-1;if(t.size()<size_t(block))continue;std::nth_element(t.begin(),t.begin()+t.size()/2,t.end());result[i]=t[t.size()/2];}
  if(!(result[0]>0)){best=0;return;}
  // The simpler picture has to earn its place at every step. What was in use
  // stays unless another is clearly better, so that it does not flicker.
  const float needs[ways]={1.f,.96f,.97f,.96f};int pick=0;
  for(int i=1;i<ways;i++)if(result[i]>0&&result[i]<result[pick]*needs[i])pick=i;
  // On an empty road the ways cost the same, in traffic they do not: go back
  // to a dearer one only where it is clearly the faster.
  if(tries>1&&pick!=best&&result[best]>0&&result[pick]>result[best]*(pick<best?.90f:.98f))pick=best;
  best=pick;
  // Asked for nothing: wait longer before the next time.
  pause=best==before&&tries>1?std::min(pause*2,3600):soon;
 }
 int count=ways,at=0,best=0,tries=0,since=0,odd=0,pause=soon;bool done=false,fixed=false;float seen=0,result[ways]{-1,-1,-1,-1};std::vector<float> times[ways];
};
}
