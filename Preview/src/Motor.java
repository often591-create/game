package tw.neondrive;
import android.content.Context;
import android.content.res.AssetFileDescriptor;
import android.media.*;
import android.os.SystemClock;
import android.util.Log;

// The eight recordings are looped with a crossfade baked at the seam.
// Gear and revs come from the native gearbox. Generated bangs, valve hiss and
// lever noise mark each change. Pause/release share the lock of the Vulkan thread.
final class Motor {
 private final AudioManager audio;
 private final SoundPool pool;
 private final AudioFocusRequest focus;
 private final int[] clips=new int[8];
 private final boolean[] ready=new boolean[8];
 private static final float[] PITCH={1.02f,.87f,.81f,.97f,1.06f,.90f,.95f,1.05f,.91f,.79f,1.07f,.96f,.88f,1.08f,.93f,.91f};
 private static final int[] REDLINE={9200,6650,7300,7850,8200,6800,7000,6900,6200,5400,9000,8800,7500,7000,9000,8500};
 // How a car changes gear: 0 naturally aspirated, 1 turbo, 2 lever and clutch.
 private static final int[] STYLE={0,1,1,0,1,0,1,0,0,2,0,0,2,1,0,0};
 private static final float[] BANG={1,.62f,.85f,.60f,.80f,.70f,.80f,1,.45f,.40f,1,.95f,.42f,.80f,1,1};
 private static final float[] TONE={1.08f,1.1f,1.02f,1.12f,1,.92f,1,.82f,.86f,.84f,1.12f,1.06f,1.16f,.94f,1.12f,1.08f};
 // Water is recorded, not generated. See docs/THIRD-PARTY.md.
 private static final String[] WATER={"wetroad","rainfall","splash0","splash1","splash2","splash3","thunder0","thunder1","jetroar","jetwhine"};
 private static final int WET=ShiftSounds.COUNT,RAIN=WET+1,SPLASH=WET+2,SPLASHES=4,THUNDER=WET+6,JET=WET+8,WHINE=WET+9;
 private boolean requested,closed,preview;
 private volatile boolean allowed=true;
 private long previous,shift,rev,lift;
 private final int[] shots=new int[ShiftSounds.COUNT+WATER.length];
 private volatile boolean shotsReady;
 private final java.util.Random random=new java.util.Random();
 private int seenUp=-1,seenDown,pull;
 private boolean wasThrottle;
 // Tyre squeal, road noise and scraping run all the time at their own level.
 private static final int[] BEDS={ShiftSounds.SQUEAL,ShiftSounds.ROAD,ShiftSounds.SCRAPE,WET,RAIN,JET,WHINE};
 private final int[] beds=new int[7];
 private final float[] bedGain=new float[7];
 private int seenHits=-1;
 // In the air: how much of the sound is the jet's, and how far its turbine has run up.
 private float jet,spool;
 private float splashAgo=9,deepest;
 private boolean in;
 private int seenHops=-1;
 private int strikes=-1;private float thunderIn=-1,thunderFar;
 private int lastSplash;
 private int gunClip,blastClip,gunStream,seenShots=-1,seenBlasts=-1;private float gunLeft;
 // One stream runs while the trigger is held, instead of a new one per round.
 private void weapons(float[] s,boolean showing,float dt){
  int shots=showing?seenShots:(int)s[Main.WAR],blasts=showing?seenBlasts:(int)s[Main.WAR+1];
  if(seenShots>=0&&shots>seenShots)gunLeft=.15f;
  gunLeft-=dt;
  if(gunLeft>0&&gunStream==0&&shotsReady)gunStream=pool.play(gunClip,.50f,.50f,1,-1,1);
  else if(gunLeft<=0&&gunStream!=0){pool.stop(gunStream);gunStream=0;}
  if(seenBlasts>=0&&blasts>seenBlasts&&shotsReady)pool.play(blastClip,1,1,2,0,.86f+.22f*random.nextFloat());
  seenShots=shots;seenBlasts=blasts;
 }
 // Seen from the driver's place. On the water and in the air the cabin hangs in the
 // hull on its own mounts, lined and with the noise cancelled: hardly a sound gets in.
 volatile boolean inside;private float hush=1;
 private void quieten(float[] s,boolean showing,float dt){
  final float m=s[Main.MODE],want=showing||!inside||m<1?1:m>=2?.34f:.55f-.37f*Math.min(1,(m-1)/.9f);hush+=(want-hush)*Math.min(1,dt*5);
 }
 private void bed(int k,float volume,float pitch,float dt){
  volume*=hush;
  bedGain[k]+=(volume-bedGain[k])*Math.min(1,dt*(volume>bedGain[k]?16:9));
  if(bedGain[k]<.006f&&volume<=0){if(beds[k]!=0){pool.stop(beds[k]);beds[k]=0;}return;}
  if(!shotsReady)return;
  if(beds[k]==0)beds[k]=pool.play(shots[BEDS[k]],bedGain[k],bedGain[k],2,-1,pitch);
  else{pool.setRate(beds[k],Math.max(.5f,Math.min(2,pitch)));pool.setVolume(beds[k],bedGain[k],bedGain[k]);}
 }
 private void surroundings(float[] s,boolean showing,boolean throttle,boolean brake,float dt){
  boolean loose=!showing&&s[Main.LOOSE]>0;
  float kmh=showing?0:Math.abs(s[2]),fast=Math.min(1.6f,kmh/150),squeal=loose?s[Main.TYRES]:0;
  boolean flying=!showing&&s[Main.MODE]>=2;
  jet+=((flying?1:0)-jet)*Math.min(1,dt*(flying?3.2f:4.5f));if(jet<.004f&&!flying)jet=0;
  // A turbine takes its time: up in a second or two, down more slowly.
  float push=flying?throttle?1:brake?.18f:.46f:0;spool+=(push-spool)*Math.min(1,dt*(push>spool?1.7f:.9f));
  float rush=Math.min(1,kmh/900),ground=1-jet;
  bed(5,jet*(.20f+.48f*spool+.16f*rush),.74f+.34f*spool+.16f*rush,dt);
  bed(6,jet*(.07f+.13f*spool),.66f+.52f*spool+.10f*rush,dt);
  bed(0,squeal*.52f,.88f+.20f*Math.min(1,kmh/130)+.10f*squeal,dt);
  bed(1,kmh<4?0:ground*(.05f*Math.min(1,kmh/40)+.15f*fast*fast),.62f+.62f*fast,dt);
  bed(2,loose?s[Main.SCRAPING]*.42f*Math.min(1,kmh/60):0,.85f+.3f*Math.min(1,kmh/120),dt);
  float film=showing?0:s[Main.WET_ROAD],water=showing?0:s[Main.SPLASH];
  // The tread on a wet road, a touch fuller while the wheels are in a puddle.
  bed(3,ground*film*.34f+water*.12f,.86f+.24f*Math.min(1,kmh/150),dt);
  bed(4,showing?0:s[Main.RAINING]*.42f,1,dt);
  // One puddle is one splash. The second axle and the next small dip belong
  // to it, unless the water there is clearly deeper.
  splashAgo+=dt;
  if(water<.12f)in=false;
  boolean fresh=!in&&splashAgo>.38f,deeper=in&&splashAgo>.30f&&water>deepest+.28f;
  if(water>.24f&&kmh>12&&(fresh||deeper)){
   int pick=(lastSplash+1+random.nextInt(SPLASHES-1))%SPLASHES;lastSplash=pick;
   float speed=Math.min(1,kmh/120),big=water*(.45f+.55f*speed);
   // Deep water sounds lower and heavier, a shallow film light and short.
   shot(SPLASH+pick,.10f+.72f*big,1.20f-.34f*big);
   in=true;splashAgo=0;deepest=water;
  }
  if(in)deepest=Math.max(deepest,water);
  int flashes=showing?strikes:(int)s[Main.STRIKES];
  if(strikes>=0&&flashes>strikes){thunderFar=s[Main.STRIKE_FAR];thunderIn=thunderFar/343;}
  strikes=flashes;
  if(thunderIn>=0&&(thunderIn-=dt)<0){
   // Near: loud and sharp. Far away only the low rumble arrives.
   float near=1-Math.min(1,thunderFar/3000);
   shot(THUNDER+random.nextInt(2),.28f+.62f*near,.74f+.30f*near);thunderIn=-1;
  }
  // Wheels over a kerb: two dull knocks, not a crash.
  int hops=loose?(int)s[Main.HOPS]:-1;
  if(seenHops>=0&&hops>seenHops)shot(ShiftSounds.THUD,.10f+.22f*s[Main.HOP],1.45f+.2f*random.nextFloat());
  seenHops=hops;
  int hits=loose?(int)s[Main.IMPACTS]:-1;
  if(seenHits>=0&&hits>seenHits){
   float hard=Math.min(1,s[Main.IMPACT]/16);
   shot(ShiftSounds.THUD,.25f+.75f*hard,1.25f-.45f*hard);
  }
  seenHits=hits;
 }
 private int active=-1,stream;
 volatile int gear=1,rpm=850;
 static int redline(int car){return REDLINE[car];}
 private float rate=.55f,gain;
 Motor(Context c){
  AudioAttributes attrs=new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME)
   .setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION).build();
  audio=(AudioManager)c.getSystemService(Context.AUDIO_SERVICE);
  pool=new SoundPool.Builder().setAudioAttributes(attrs).setMaxStreams(16).build();
  focus=new AudioFocusRequest.Builder(AudioManager.AUDIOFOCUS_GAIN_TRANSIENT_MAY_DUCK)
   .setAudioAttributes(attrs).setOnAudioFocusChangeListener(v->{
    synchronized(this){allowed=v>0;if(!allowed)stopStream();}
   }).build();
  pool.setOnLoadCompleteListener((p,id,status)->{
   synchronized(this){
    for(int k=0;k<clips.length;k++)if(clips[k]==id){ready[k]=status==0;
     Log.i("NeonDrive","Motor bank "+k+" loaded="+ready[k]);}
   }
  });
  for(int i=0;i<clips.length;i++)try(AssetFileDescriptor fd=c.getAssets().openFd("motor"+i+".wav")){
   clips[i]=pool.load(fd,1);
  }catch(Exception bad){Log.w("NeonDrive","Motor "+i+" unavailable",bad);}
  // About a tenth of a second of work, off the start-up path.
  new Thread(()->{
   try{
    for(int i=0;i<WATER.length;i++)try(AssetFileDescriptor fd=c.getAssets().openFd(WATER[i]+".wav")){
     synchronized(this){if(closed)return;shots[ShiftSounds.COUNT+i]=pool.load(fd,1);}
    }
    for(int i=0;i<ShiftSounds.COUNT;i++){
     java.io.File file=new java.io.File(c.getCacheDir(),"shift"+i+".wav");
     ShiftSounds.write(file,ShiftSounds.make(i));
     synchronized(this){if(closed)return;shots[i]=pool.load(file.getPath(),1);}
    }
    java.io.File guns=new java.io.File(c.getCacheDir(),"guns.wav"),bang=new java.io.File(c.getCacheDir(),"blast.wav");
    ShiftSounds.write(guns,ShiftSounds.gunfire());ShiftSounds.write(bang,ShiftSounds.blast());
    synchronized(this){if(closed)return;gunClip=pool.load(guns.getPath(),1);blastClip=pool.load(bang.getPath(),1);}
    shotsReady=true;
   }catch(java.io.IOException bad){Log.w("NeonDrive","Shift sounds unavailable",bad);}
  },"Neon.Shift").start();
 }
 private void shot(int id,float volume,float pitch){
  if(!shotsReady||volume<.02f)return;
  volume=Math.min(1,volume);
  pool.play(shots[id],volume,volume,1,0,Math.max(.5f,Math.min(2,pitch*(.96f+.08f*random.nextFloat()))));
 }
 private void changeUp(int car,float load,boolean throttle){
  float hard=load*load*(throttle?1:.35f);
  shot(ShiftSounds.CRACK+random.nextInt(3),BANG[car]*hard*.95f,TONE[car]);
  if(STYLE[car]==1&&throttle)shot(ShiftSounds.VALVE+random.nextInt(2),.20f+.32f*load,1);
  if(STYLE[car]==2)shot(ShiftSounds.CLUNK,.42f,1);
 }
 private void changeDown(int car,float load){
  if(load>.42f)shot(ShiftSounds.BURBLE+random.nextInt(3),BANG[car]*load*.80f,TONE[car]);
  if(STYLE[car]==2)shot(ShiftSounds.CLUNK,.46f,.92f);
 }
 private void stopStream(){
  if(stream!=0){pool.stop(stream);stream=0;}
  if(gunStream!=0){pool.stop(gunStream);gunStream=0;}gunLeft=0;
  gain=0;
  for(int k=0;k<beds.length;k++){if(beds[k]!=0)pool.stop(beds[k]);beds[k]=0;bedGain[k]=0;}
 }
 synchronized void quiet(){
  if(closed)return;
  stopStream();previous=0;preview=false;seenUp=-1;wasThrottle=false;
  if(requested){audio.abandonAudioFocusRequest(focus);requested=false;allowed=true;}
 }
 synchronized void release(){if(!closed){quiet();closed=true;pool.release();}}
 synchronized void tick(int car,float[] state,int at,boolean throttle,boolean brake,boolean showing,boolean play){
  if(closed)return;
  long now=SystemClock.elapsedRealtime();
  float dt=previous==0?.02f:Math.min(.10f,(now-previous)*.001f);
  previous=now;
  boolean fresh=active!=car||showing!=preview;
  if(fresh){stopStream();rev=now;active=car;preview=showing;seenUp=-1;}
  // In the garage the engine is revved once. On the road it follows the gearbox.
  float load;
  if(showing)load=Math.min(1,(now-rev)/320f)*Math.max(0,1-(now-rev-320)/1100f);
  else{
   gear=(int)state[at];
   load=Math.max(0,Math.min(1,(state[at+1]-850)/(REDLINE[car]-850)));
  }
  float fraction=load;
  rpm=(int)(850+(REDLINE[car]-850)*fraction);
  boolean up=false,down=false;
  if(!showing){
   int ups=(int)state[at+2],downs=(int)state[at+3];
   if(seenUp>=0){up=ups>seenUp;down=!up&&downs>seenDown;}
   seenUp=ups;seenDown=downs;
   if(up||down){shift=now;pull=up?1:-1;}
  }
  if(!play){if(stream!=0||requested)quiet();return;}
  int bank=Garage.SOUND[car];
  if(!ready[bank])return;
  if(!requested){
   requested=true;allowed=audio.requestAudioFocus(focus)==AudioManager.AUDIOFOCUS_REQUEST_GRANTED;
  }
  if(!allowed)return;
  quieten(state,showing,dt);surroundings(state,showing,throttle,brake,dt);weapons(state,showing,dt);
  float desired=Math.max(.5f,Math.min(2,(.55f+1.30f*fraction)*PITCH[car]));
  float volume=showing?.15f+load*.38f:.13f+load*.21f+(throttle?.24f:0);
  if(brake&&!showing)volume*=.66f;
  volume*=1-jet; // Off the ground the car's own engine falls silent, and so do its gears.
  if(jet>.3f){up=down=false;wasThrottle=false;}
  long after=now-shift;
  if(!showing&&up)changeUp(car,load,throttle);
  if(!showing&&down)changeDown(car,load);
  // Lifting off at high revs crackles, but not again and again.
  if(!showing&&wasThrottle&&!throttle&&jet==0&&load>.62f&&after>400&&now-lift>2500){
   lift=now;shot(ShiftSounds.BURBLE+random.nextInt(3),BANG[car]*load*.55f,TONE[car]);
   if(STYLE[car]==1)shot(ShiftSounds.VALVE,.22f+.25f*load,1);
  }
  wasThrottle=throttle;
  // The spark is cut going up. Going down the driver blips the throttle.
  int cut=STYLE[car]==2?170:STYLE[car]==1?110:80;
  boolean changing=!showing&&after<260;
  if(!showing&&pull>0&&after<cut)volume*=.22f;
  else if(!showing&&pull<0&&after<190)volume=Math.max(volume,(.20f+.30f*load)*(1-jet));
  if(!showing&&state[at+5]>0&&now/42%2==0)volume*=.35f;
  rate+=(desired-rate)*Math.min(1,dt*(showing?12:34));
  volume*=hush;
  gain+=(volume-gain)*Math.min(1,dt*(changing||!showing&&state[at+5]>0?55:14));
  if(stream==0){
   stream=pool.play(clips[bank],gain,gain,2,-1,rate);
   Log.i("NeonDrive","Motor car="+car+" bank="+bank+" stream="+stream+" rpm="+rpm);
  }else{pool.setRate(stream,rate);pool.setVolume(stream,gain,gain);}
 }
}
