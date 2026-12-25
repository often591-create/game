#pragma once
#include "Sprint.h"

namespace ND {
struct Duel {
 Sprint player,rival;
 Game opponent;
 int opponentId=-1;
 float lights=-1,reaction=-1;
 bool jumped=false;
 static constexpr float rivalReaction=.23f;

 void track(Batch& out)const{
  Sprint lamps=player;
  if(opponentId>=0)lamps.started=(lights==0);
  lamps.track(out);
 }

 void reset(const Game& staged,int id){
  player=Sprint{};rival=Sprint{};
  opponentId=id>=12&&id<=15?id:-1;
  lights=reaction=-1;jumped=false;fromGreen=0;
  if(opponentId<0)return;
  opponent=staged;opponent.model=opponentId;
  // The integrator uses sx for movement. Keep its lane offset, public
  // position and upcoming junction in the same frame as the second car.
  opponent.x=staged.x-4.f;opponent.sx=opponent.x;
  opponent.offset=staged.offset-4.f;
  opponent.crossing();
 }
 void arm(float waitSeconds){
  if(opponentId<0||lights>=0||!std::isfinite(waitSeconds))return;
  lights=std::max(0.f,waitSeconds);
  fromGreen=-double(lights);
 }
 void tick(Game& sim,float dt,bool gas,bool brake){
  if(!sim.launchTest||!(dt>0)||!std::isfinite(dt))return;
  if(opponentId<0){
   player.tick(sim,dt,gas,brake);
   return;
  }
  dt=std::min(60.f,dt);
  if(lights<0){
   player.tick(sim,dt,false,false);
   rival.tick(opponent,dt,false,false);
   return;
  }
  if(lights>0&&gas)jumped=true;
  // Split the input interval at the exact release instant. The two
  // Sprint clocks record moving runs, separately from reaction time.
  auto advanceRun=[&](Sprint& run,Game& car,double release,bool throttle,bool stop){
   double hold=std::clamp(release-fromGreen,0.,double(dt));
   if(dt-hold<1.e-7)hold=dt;
   if(hold>0)run.tick(car,float(hold),false,false);
   if(dt>hold)run.tick(car,float(dt-hold),throttle,stop);
   return float(std::max(0.,fromGreen+hold));
  };
  advanceRun(rival,opponent,rivalReaction,true,false);
  float launch=advanceRun(player,sim,jumped?.8:0.,gas,brake);
  if(reaction<0&&player.started)reaction=launch;
  fromGreen+=dt;
  if(std::abs(fromGreen)<1.e-6)fromGreen=0;
  lights=float(std::max(0.,-fromGreen));
  // Sprint re-stages after a three-second stop mid-run. Also re-stage
  // both cars if the player never leaves the line after green.
  if(!player.started&&(reaction>=0||fromGreen>=3.-1.e-6)){
   if(reaction<0)sim.standstill();
   reset(sim,opponentId);
  }
 }

private:
 double fromGreen=0;
};
} // namespace ND
