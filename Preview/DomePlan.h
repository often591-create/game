#pragma once
#include <algorithm>
#include <cmath>
namespace ND {
// What to do with the dome of clouds this frame. A dome that is finished always
// goes on show and one begun is always finished: until 1.82 a fast flight threw
// each of them away just before it was done and began again, twelve strips a frame.
struct DomePlan {
 bool commit=false,restart=false,hurry=false;unsigned strips=0;
 // gone: metres since the dome being made was begun. pace: metres in this frame.
 // shifted: other weather or another hour, other: so much so that it must be a jump. high: above the clouds, where only the
 // water still mirrors the dome.
 static DomePlan next(unsigned done,unsigned all,unsigned urgent,bool hurrying,bool filled,float gone,float pace,bool shifted,bool other,bool high){
  const float room=high?3000.f:600.f;DomePlan p;
  // Another place or sky: begin again, unless that is being caught up with already.
  if(other||gone>(high?9000.f:3000.f)||shifted&&!hurrying&&done<all){p.restart=p.hurry=true;done=0;}
  else if(done>=all){p.commit=true;done=0;p.hurry=shifted||gone>room;} // And the next one at once, if this is out of date already.
  if(!p.restart&&!p.commit)p.hurry=hurrying||!filled||gone>room;
  // Fast enough to be ready before the eye has gone too far for it.
  const float need=std::ceil(float(all)*pace/room);
  p.strips=std::min(p.hurry?urgent:unsigned(std::clamp(need,1.f,float(urgent))),all-done);
  return p;
 }
};
}
