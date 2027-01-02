#pragma once
namespace ND {
// What each kind of surface costs the graphics chip. Times taken between draws
// mean nothing on a phone: it paints the whole picture tile by tile at the end.
// So now and then, only while the log is kept, a frame is drawn twice, first with
// one kind left blank (PARTS in street.frag) and then as ever over it. The
// difference is what that kind costs. Without rays and in the real city only.
struct GpuParts {
 enum Part { None, Ground, Houses, Plants, Roads, Water, Cars, Clouds, Distant, Count };
 // None leaves out nothing: what is left of it is the error of the method.
 static constexpr float absent=-1000.f; // A difference may be below zero.
 unsigned seen=0,next=0;
 // Every third measured second. The frame takes twice as long, so not more often.
 int turn(bool able){if(!able||seen++%3!=1)return -1;return int(next++%Count);}
};
}
