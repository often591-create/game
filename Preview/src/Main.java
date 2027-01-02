package tw.neondrive;
// 給接手的 AI：先到 https://github.com/often591-create/game 的 work/next 分支讀 CLAUDE.md 和 HANDOFF.md，
// 每個檔案在做什麼看 docs/FILES.md。做完一版要更新這兩份。

import android.app.Activity;
import android.os.*;
import android.graphics.*;
import android.view.*;
import android.content.*;
import android.content.res.AssetManager;
import android.widget.FrameLayout;
import java.io.*;
import java.util.*;
import java.util.concurrent.*;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.regex.*;

public class Main extends Activity implements SurfaceHolder.Callback {
 static {System.loadLibrary("drive");}
 static native long create(Surface surface,AssetManager assets,String pipelineStore,int renderHeight);
 // A new visit starts at the title drive. Surface changes keep the current one.
 static native void forget();
 // Why the picture stopped last; over: it runs again.
 static native String trouble(boolean over);
 // The city the next trip into a real one goes to; 0 is Chongqing, which is in the app.
 static native void town(int id,byte[] city,byte[] rail,float[] places);
 // As the native side has it: kept as long as the process.
 static volatile int townNow=-1;
 // The world made from map tiles, see World.java and WorldStream.h.
 static native void worldStart(String folder,double lon,double lat);
 static native boolean worldPrime(String folder,double lon,double lat);
 static native long[] worldWanted();
 static native byte[] worldPaper(int have);
 static native void worldAt(double[] latLon);
 static native void hop(float x,float z,boolean carry);
 static native void glass(float left,float tall);
 static native String model(long p);
/** The surface goes away: stop compiling after the piece in hand. The interface
 * waits for the render thread, and the system closes an app that waits 5 s. */
static native void leave(boolean on);
 // How much of the start is done, 0 to 1. From any thread.
 static native float loading();
 // Behind the opening: draw although nothing moves.
 static native void warm(boolean on);
 static native void size(long p,int height);
 static native float cost(long p);
 // Once in the life of the process: coming back needs no overture.
 static Opening opening=new Opening();boolean openingTap;private Film film;
 static native void plan(long rx,long rz,int[] layout);
 static native void bends(long rx,long rz,int[] amplitudes);
 static native boolean step(long p,float steer,int keys,int command,float[] stats,long targetRegionX,long targetRegionZ,long[] currentRegion,float yaw,float height,float zoom);
 static native void destroy(long p);

 // javac -h also exports this contract to the native renderer.
 static final int RUN=42,RUN_TIME=43,SPLIT=44,FINISH=45,TRAP=46,RIVAL=47,
  LIGHTS=48,REACTION=49,JUMP=50,RIVAL_TOTAL=51,RIVAL_METRES=52,
  SHOT_SLOT=53,SHOT_PERIOD=54,STAGE=55,ST_LENGTH=56,ST_PROGRESS=57,
  ST_TIME=58,ST_RESULT=59,ST_TRAP=60,ST_PASS=61,ST_MISS=62,ST_COUNT=63,
  ST_NEXT=64,ST_LANE=65,ST_OFFSET=66,ST_GHOST=67,BENCH_MS=68,BEAM=69,WAIT_MS=70,
  CHAIN=WAIT_MS+26,POWERING=CHAIN+8,
  GEAR=CHAIN+9,GEAR_REFUSED=GEAR+4,GEAR_LIMIT=GEAR+5,GEAR_MANUAL=GEAR+6,
  LOOSE=GEAR+7,TYRES=LOOSE+1,DRIFT_ANGLE=LOOSE+2,DRIFT_SCORE=LOOSE+3,IMPACTS=LOOSE+4,IMPACT=LOOSE+5,SCRAPING=LOOSE+6,SPLASH=LOOSE+7,WET_ROAD=LOOSE+8,SOAK=LOOSE+9,FILL=LOOSE+10,FAULTS=LOOSE+11,MARKS=LOOSE+12,STRIKES=LOOSE+13,STRIKE_FAR=LOOSE+14,HOPS=LOOSE+15,HOP=LOOSE+16,EVENT=LOOSE+17,STREET=EVENT+20,WAR=STREET+4,MODE=WAR+4,CLIMB=WAR+5,EDGE=WAR+6,AUTO=WAR+7,AUTO_LEFT=WAR+8,AUTO_DONE=WAR+9,AUTO_GOAL=WAR+10,AUTO_NO=WAR+11,RUSH=WAR+12,PARTS=WAR+13,METRICS=PARTS+13,DAYLIGHT=26,RAINING=27;
 // From GEAR: gear, rpm, upshifts, downshifts, refused requests, limiter, manual.
 // From CHAIN: pending score, multiplier, time left, passes, grade, gain, ended chains, settled score.
 static final int HIDE_GHOST=1<<17,LAMP_SHIFT=18,PANORAMA=1<<20,REFERENCE_TEST=1<<21;
 static final int REPORT_TIMES=1<<22,MANUAL=1<<23,FREE_DRIVE=1<<24,SHIFT_UP=55,SHIFT_DOWN=56;
 // Weapons share bits with the photo settings, which are never sent with them.
 static final int RISE=1<<25,SINK=1<<26;
 static final int GUN=1<<11,ROCKET=1<<12,ARMED=1<<13,FRAGILE=1<<14,GHOST_SHIFT=15;
 volatile int ghost; // Other cars: as in life, driven through, or none.
 static final String[] CARS={"車輛 正常","車輛 穿過","車輛 沒有"};
 volatile boolean armed,fragile;
 volatile boolean manualGears,freeDrive=true,calm=true;
 boolean coDriver=true;
 final CoDriver passenger=new CoDriver();final CityMemory city=new CityMemory();final Diary diary=new Diary();
 long lookedAt,savedAt,leftAt;final CoDriver.Sight sight=new CoDriver.Sight();
 volatile int lampMode;
 static final int NEXT_LIGHT=43,STAGE_START=44,DESTINATION=47,VISIT=64,CHONGQING=98,AUTO_DRIVE=500,FAST=700,PLAN_SITES=425,PLAN_SIZE=PLAN_SITES+16;
 static final int[] CAPS={0,60,45,40,30,90,120};
 volatile int capIndex;
 // Scene height before upscaling to the screen; 0 renders natively. The HUD is always native.
 static final int[] RENDER_HEIGHTS={0,1260,1080,900};
 // What "native" means depends on the screen.
 String quality(){
  int i=sceneSize(),h=hud==null?0:Math.min(hud.getWidth(),hud.getHeight());
  if(i==0||h>0&&h<=RENDER_HEIGHTS[i])return h>=1400?"畫質  ·  2K 原生":h>=1180?"畫質  ·  1.5K 原生":"畫質  ·  1080P 原生";
  return QUALITY[i];
 }
 static final String[] QUALITY={"畫質  ·  原生","畫質  ·  1.5K 超分","畫質  ·  1080P 超分","畫質  ·  900P 流暢"};
 volatile int qualityIndex=1;
 // How far the scene size was lowered for this drive because frames were slow.
 // Never stored, and off for the session once the player picks a size himself.
 volatile int eased=0;volatile boolean easing=true;int roomy=0,returned=0;
 // The size that suited last time is where the next drive starts.
 // A city of real houses is another matter than the open road: each keeps its own.
 private volatile boolean inTown;
 void keepSize(){getSharedPreferences("drive",0).edit().putInt(inTown?"easedTown":"eased",eased).apply();}
 void townSize(boolean town){
  if(town==inTown)return;inTown=town;roomy=returned=0;if(!easing)return;
  eased=Math.max(0,Math.min(3,getSharedPreferences("drive",0).getInt(town?"easedTown":"eased",getSharedPreferences("drive",0).getInt("eased",0)))); // Never been there: what the open road was good for, not a guess.
 }
 int sceneSize(){return Math.min(RENDER_HEIGHTS.length-1,qualityIndex+eased);}
 static final String[] STOPS={"都會商店街","階梯樓群","紅瓦小鎮","水田穀倉","山麓果園","夕照農場"};
 static final String[] STOP_TIME={"19:30","14:00","08:00","11:00","15:30","17:33"};
 static final int RUN_SOLO=36,RUN_BACK=RUN_SOLO+5,RUN_ARM=RUN_BACK+1,POWER_RUN=53,POWER_END=54;
 static native boolean race(long p,int kind,int number,int city,int tier,int hour,int sky);
 static native void dress(long p,int parts,int paint,int glow);
 static native int course(long p,float[] out);
 static native int guide(long p,float x,float z,boolean on,float[] out);
 // What the navigation said last, see guide() in renderer.cpp, in the metres of the map on show.
 volatile float[] guided={};
 // Where it leads: latitude, longitude. null: nowhere.
 volatile double[] goal;volatile String goalName="";
 final Wallet wallet=new Wallet();final Events events=new Events(wallet);final Tuning tuning=new Tuning(wallet);
 // Asked for by the display, carried out by the drawing thread.
 final java.util.concurrent.atomic.AtomicReference<int[]> eventAsked=new java.util.concurrent.atomic.AtomicReference<>();
 volatile float[] ahead={};
 void startEvent(Events.Event e){
  if(e==null)return;
  if(e.kind==Events.DRIFT&&!freeDrive){freeDrive=true;getSharedPreferences("drive",0).edit().putBoolean("steerFree",true).apply();}
  diary.finish();events.now=e;events.gain=0;hud.eventPage=false;hud.seenEvent=0;
  eventAsked.set(new int[]{e.kind,e.number,e.city,e.tier,e.hour,e.sky});
  hud.navigating=hud.intro=hud.fromDrive=showStats=false;hud.consumed=true;camera=camera==3?0:camera;
  buttons=0;steering=0;hud.noticeEnd=hud.hintEnd=0;paused=false;
 }
 void leaveEvent(){events.now=null;hud.eventPage=false;hud.seenEvent=0;eventAsked.set(new int[]{-1,0,0,0,0,0});}
 void keepWallet(){if(wallet.dirty)getSharedPreferences("drive",0).edit().putString("wallet",wallet.save()).apply();}
 static native boolean loadRoute(long p,float[] xz,int theme);
 float[] pendingRoute;
 int pendingTheme;
 String activeLabel="";
 final Path tripPath=new Path();
 void startTrip(float[] xy,String label,int theme){
  if(isFinishing()||isDestroyed())return;
  tripPath.rewind();tripPath.moveTo(xy[0],-xy[1]);
  for(int i=2;i+1<xy.length;i+=2)tripPath.lineTo(xy[i],-xy[i+1]);
  activeLabel=label;
  hud.intro=false;hud.navigating=false;hud.fromDrive=false;hud.consumed=true;
  hud.hintEnd=SystemClock.elapsedRealtime()+5000;hud.noticeEnd=0;
  buttons=0;steering=0;showStats=false;
  synchronized(command){pendingRoute=xy;pendingTheme=theme;command.set(0);}
 }
 volatile boolean running,visible,paused=true,showStats,hideGhost;
 volatile int buttons;
 volatile float steering;
 volatile String gpu="",error="",cpuLoad="—",gpuLoad="—",battery="—",watts="—";
 final AtomicInteger command=new AtomicInteger();
 // Publish location and command in the same transaction. Native snapshots
 // are read by the UI under the same lock as their matching positions.
 long targetRegionX,targetRegionZ,currentRegionX,currentRegionZ;
 final float[] values=new float[METRICS];
 final BenchLog benchLog=new BenchLog();
 final PowerTest powerTest=new PowerTest();
 Effects effects;
 DriveReports reports;
 volatile boolean measuring,referenceTest;
 final ScheduledExecutorService sensors=Executors.newSingleThreadScheduledExecutor();
 Thread renderThread;
 SurfaceView surface;
 Hud hud;
 Motor motor;
 volatile boolean garageOpen,soundOn=true;
 volatile int drivingCar,shownCar,camera;
 volatile boolean photoOpen;
 volatile float orbitYaw=.81f,orbitHeight=2.23f;
 // Looking around while driving: how far round the car, and how much higher.
 volatile float lookYaw,lookUp;
 PhotoMode photo;
 Postcards album;
 boolean albumOpen;
 final String[] viewName={"追車","遠景","車頭","賞景"};

 private boolean restored; // By the system, with the drive of the process before.
 @Override public void onCreate(Bundle state){
  super.onCreate(state);
  restored=state!=null;if(!restored)forget();
  reports=DriveReports.open(this);reports.extra=PARTS;
  SharedPreferences settings=getSharedPreferences("drive",0);
  drivingCar=shownCar=Math.min(15,Math.max(0,settings.getInt("car",12)));
  soundOn=settings.getBoolean("sound",true);
  manualGears=settings.getBoolean("manual",false);
  calm=settings.getBoolean("calm",true);
  freeDrive=settings.getBoolean("steerFree",true);
  coDriver=settings.getBoolean("coDriver",true);fragile=settings.getBoolean("fragile",false);ghost=Math.max(0,Math.min(2,settings.getInt("ghost",0)));
  wallet.load(settings.getString("wallet",null));
  city.load(settings.getString("city",null));passenger.city=city;
  diary.read(new java.io.File(getFilesDir(),"diary.txt"));
  lampMode=settings.getInt("lamps",0);
  capIndex=Math.max(0,Math.min(CAPS.length-1,settings.getInt("fpsCap",1)));
  qualityIndex=Math.max(0,Math.min(RENDER_HEIGHTS.length-1,settings.getInt("quality",1)));
  // 1.81 and 1.82 took the limit of the autopilot for a weak phone. Measure again.
  if(!settings.getBoolean("eased183",false))settings.edit().putBoolean("eased183",true).remove("eased").remove("easedTown").apply();
  eased=Math.max(0,Math.min(3,settings.getInt("eased",0)));easing=settings.getBoolean("easing",true);
  motor=new Motor(this);effects=new Effects();
  getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
  FrameLayout root=new FrameLayout(this);
  surface=new SurfaceView(this);album=new Postcards(this);
  photo=new PhotoMode(this,surface,album,()->command.set(NEXT_LIGHT));hud=new Hud();
  root.addView(surface,new FrameLayout.LayoutParams(-1,-1));
  if(opening!=null)film=new Film(this,root);
  root.addView(hud,new FrameLayout.LayoutParams(-1,-1));
  setContentView(root);surface.getHolder().addCallback(this);
  if(Build.VERSION.SDK_INT>=33)getOnBackInvokedDispatcher().registerOnBackInvokedCallback(0,this::back);
  sensors.scheduleWithFixedDelay(this::readSensors,400,1000,TimeUnit.MILLISECONDS);
 }
 // Everything the city knows about this driver, on the phone only.
 void remember(){
  keepWallet();
  if(city.dirty)getSharedPreferences("drive",0).edit().putString("city",city.save()).apply();
  if(diary.now!=null&&diary.now.worth())diary.write(new java.io.File(getFilesDir(),"diary.txt"));
  savedAt=SystemClock.elapsedRealtime();
 }
 void hold(){
  paused=true;buttons=0;steering=0;
 }
 void back(){
  if(hud.picker.open){hud.closeNation();hud.invalidate();return;}
  if(hud.paper.open){hud.closePaper();hud.invalidate();return;}
  if(hud.pickingStop){hud.pickingStop=false;hud.invalidate();return;}
  if(events.open){events.open=false;hud.invalidate();return;}
  if(garageOpen&&tuning.open){tuning.open=false;keepWallet();return;}
  if(hud.eventPage){leaveEvent();return;}
  if(diary.open){hud.closeDiary();return;}
  if(albumOpen){if(!album.back())hud.closeAlbum();return;}
  if(photoOpen){photoOpen=false;return;}
  if(hud.visitSlot>=0){hud.visitSlot=-1;return;}
  if(powerTest.result!=null){powerTest.result=null;hud.invalidate();return;}
  if(hud.arranging){hud.arranging=false;getSharedPreferences("drive",0).edit().putString("pads",hud.pads.save()).apply();hud.invalidate();return;}
  if(garageOpen){hud.endGarage(false);return;}
  if(hud.pendingStage>=0)return;
  if(hud.pickingStage){hud.pickingStage=false;hud.invalidate();return;}
  if(hud.racing()){
   if(paused||hud.s[FINISH]>0||hud.s[ST_RESULT]>0)hud.leaveRace();else hold();
   return;
  }
  if(hud.clockOpen){hud.closeClock();return;}
  if(hud.map){hud.closeMap(false);return;}
  if(hud.s[14]==2){hud.exitBenchmark();return;}
  if(showStats){showStats=false;return;}
  if(!paused){hold();return;}
  finish();
 }
 @Override public void onBackPressed(){back();}
 @Override public void onWindowFocusChanged(boolean focused){
  super.onWindowFocusChanged(focused);
  if(focused){
   WindowInsetsController c=getWindow().getInsetsController();
   if(c!=null){c.hide(WindowInsets.Type.systemBars());c.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);}
  }else if(!paused){hold();}
 }
 @Override protected void onPause(){visible=false;hold();remember();leftAt=SystemClock.elapsedRealtime();reports.flush();motor.quiet();if(film!=null)film.pause(true);if(hud!=null)hud.fromDrive=false;super.onPause();}
 Update update;
 @Override protected void onResume(){
  super.onResume();visible=true;if(update==null)update=new Update(this,()->{if(hud!=null)hud.postInvalidate();});update.look();if(film!=null)film.pause(false);
  // Back after a while: that was the end of one drive.
  if(leftAt>0&&SystemClock.elapsedRealtime()-leftAt>10*60000L)diary.finish();
 }
 @Override protected void onDestroy(){if(update!=null)update.close();motor.release();effects.release();album.release();sensors.shutdownNow();super.onDestroy();}
 @Override public void surfaceCreated(SurfaceHolder h){}
 @Override public void surfaceChanged(SurfaceHolder h,int fmt,int w,int height){
  stopRender();hold();hud.visitSlot=-1;running=true;error="";gpu="";command.set(0);
  synchronized(values){Arrays.fill(values,0);values[STAGE]=-1;}
  hud.pendingStage=-1;
  final Surface target=h.getSurface();
  float preferred=0;
  try{
   Display disp=getDisplay();
   Display.Mode active=disp.getMode();float refresh=active.getRefreshRate();
   for(Display.Mode candidate:disp.getSupportedModes()){
    if(candidate.getPhysicalWidth()==active.getPhysicalWidth()&&candidate.getPhysicalHeight()==active.getPhysicalHeight()&&candidate.getRefreshRate()<=120.1f)
     refresh=Math.max(refresh,candidate.getRefreshRate());
   }
   preferred=refresh;
  }catch(Exception ignored){}
  final float peakRefresh=preferred;
  getFilesDir().mkdirs();
  final String pipelineStore=new java.io.File(getCacheDir(),"pipelines.bin").getPath();
  renderThread=new Thread(()->{
   int requested=-1;
   // After the system ended the process, a drive in a fetched city needs its map.
   if(townNow<0){
    int id=restored?getSharedPreferences("drive",0).getInt("town",0):0;
    if(id>0){Towns shelf=new Towns(Main.this);Towns.Town t=shelf.get(id);Towns.Pack q=t==null?null:shelf.load(t);if(q!=null)town(id,q.city,q.rail,q.places);else{forget();id=0;}}
    townNow=id;
   }
   final Boost boost=new Boost();boost.begin(Main.this);
   long nextFrame=0,lastHud=0;
   float[] status=new float[METRICS];
   long[] region=new long[2];
   int failures=0;String told="";
   while(running&&target.isValid()){
    // Benchmark A is the native control whatever the setting is.
    final int built=referenceTest&&(status[14]>0||command.get()==5)?0:RENDER_HEIGHTS[sceneSize()];
    long p=create(target,getAssets(),pipelineStore,built);
    if(p==0&&!running)break;
    if(p==0){error="無法啟動 Vulkan，請確認裝置支持 Vulkan 1.1";hud.postInvalidate();break;}
    gpu=model(p);
    final String without=trouble(false); // This start had to do without something: say what, once.
    reports.without=without;
    if(without.startsWith("start: ")&&!without.equals(told)){told=without;hud.post(()->hud.message("光追沒有啟動，照常開  ·  "+without.substring(7)));}
    int lastControls=-1;long worn=-1,mapped=0;
    final float[] corners=new float[64],way_=new float[1600];long asked_=0;
    long lastChange=0;
    int good=0;
    int drawn=built;boolean warmed=opening==null,judged=warmed;warm(!warmed);
    long slowFrom=0,calmFrom=0;int slowFrames=0;boolean stood=true;
    try{
     while(running&&target.isValid()){
      if(!visible){SystemClock.sleep(30);continue;}
      // A new scene size rebuilds the renderer; the drive resumes from the session.
      int wanted=referenceTest&&(status[14]>0||command.get()==5)?0:RENDER_HEIGHTS[sceneSize()];
      if(drawn!=wanted){drawn=wanted;size(p,wanted);slowFrom=System.nanoTime();slowFrames=0;}
      final boolean behind=opening!=null;
      if(!warmed&&!behind){warmed=true;warm(false);}
      if(behind&&!judged){
       // On a phone that has never been here: too much for sixty frames shows
       // on the clock already, so the size is right before the curtain rises.
       float ms=cost(p);
       if(ms>0){judged=true;
        if(easing&&eased==0&&ms>15.5f&&sceneSize()<3&&!getSharedPreferences("drive",0).contains("eased")){do eased++;while(sceneSize()<3&&RENDER_HEIGHTS[sceneSize()]>=height);keepSize();}}
      }
      long now=System.nanoTime();
      int cap=CAPS[capIndex];
      if(cap!=requested){
       // At 60 the game keeps its own time, two refreshes to a frame. A phone that
       // is told 60 slows its GPU down to match, and then cannot reach 60 in town.
       try{target.setFrameRate(cap==0||cap==60&&peakRefresh>=119?peakRefresh:cap,Surface.FRAME_RATE_COMPATIBILITY_DEFAULT);}
       catch(IllegalArgumentException|IllegalStateException ignored){}
       requested=cap;
      }
      // While it drives by itself nobody feels the wheel: fewer pictures, much less heat.
      // Before anything below judges the phone by the number of frames.
      if(calm&&!behind&&status[14]!=1&&!powerTest.active&&status[AUTO]>0){int most=status[RUSH]>1.5f||status[MODE]>2?30:40;if(cap==0||cap>most)cap=most;}
      int cmd;long rx,rz;float[] trip;int theme;
      synchronized(command){cmd=command.getAndSet(0);rx=targetRegionX;rz=targetRegionZ;trip=pendingRoute;pendingRoute=null;theme=pendingTheme;}
      if(trip!=null){
       if(loadRoute(p,trip,theme))paused=false;
       else{hold();hud.post(()->hud.message("道路形狀無法載入，請改用其他路線"));}
      }
      int[] asked=eventAsked.getAndSet(null);
      if(asked!=null&&!race(p,asked[0],asked[1],asked[2],asked[3],asked[4],asked[5]))hud.post(()->{leaveEvent();hud.message("這裡現在不能開始賽事");});
      boolean preview=garageOpen;
      int chosen=shownCar,controls=buttons;
      // Parts, paint and lights follow the car that is shown.
      long look=wallet.packed(chosen)|(long)wallet.paint[chosen]<<8|(long)wallet.glow[chosen]<<16|(long)chosen<<24;
      if(look!=worn){worn=look;dress(p,wallet.packed(chosen),Wallet.PAINT[wallet.paint[chosen]],Wallet.GLOW[wallet.glow[chosen]]);}
      if(status[EVENT]>0&&status[EVENT]<3){
       if(now-mapped>200000000L){mapped=now;int n=course(p,corners);ahead=n>0?Arrays.copyOf(corners,n):new float[0];}
      }else if(ahead.length>0)ahead=new float[0];
      if(now-asked_>200000000L){asked_=now;
       final double[] to=goal;final float[] q=to==null||hud==null?null:hud.local(to[0],to[1],region[0]==RealMap.REGION);
       int n=guide(p,q==null?0:q[0],q==null?0:q[1],q!=null&&!paused,way_);if(q==null)guided=new float[0];else if(n>0)guided=Arrays.copyOf(way_,n);
      }
      boolean still=photoOpen;
      int viewpoint=camera;
      int lens=still?3:viewpoint==3?0:viewpoint;
      int packed=controls|(paused?8:0)|(preview?16:0)|(chosen<<5)|(lens<<9);
      if(!still&&!preview&&viewpoint==3)packed|=PANORAMA;
      if(hideGhost)packed|=HIDE_GHOST;
      if(referenceTest)packed|=REFERENCE_TEST;
      if(reports.enabled())packed|=REPORT_TIMES;
      if(manualGears)packed|=MANUAL;
      // Weapons need a car that goes where one points it: the assisted steering
      // would take every corner while a thumb rests on an arrow.
      if(freeDrive||armed)packed|=FREE_DRIVE;
      packed|=lampMode<<LAMP_SHIFT;
      if(!still){if(armed)packed|=ARMED;if(fragile)packed|=FRAGILE;packed|=ghost<<GHOST_SHIFT;}
      if(still)packed|=(photo.look<<11)|(photo.exposure<<13)|(photo.landscape?1<<16:0);
      // A paused, unchanged background stays on the Surface. Android draws
      // the menu separately. Keep rendering for camera tools and transitions.
      if(behind||!paused||preview||still||trip!=null||asked!=null||cmd!=0||packed!=lastControls)lastChange=now;
      lastControls=packed;
      if(now-lastChange>800000000L){
       hud.postInvalidateOnAnimation();
       SystemClock.sleep(32);
       continue;
      }
      if(!step(p,steering,packed,cmd,status,rx,rz,region,
          still?photo.yaw:preview?orbitYaw:lookYaw,still?photo.height:preview?orbitHeight:2.2f+lookUp,still?photo.zoom:1))break;
      townSize(region[0]==RealMap.REGION);
      boost.frame(now,cap,status[WAIT_MS],status[WAIT_MS+1],status[WAIT_MS+3]);
      // Only consecutive failures mean the device cannot continue.
      if(good%600==299)reports.without=trouble(false);
      if(++good==300){if(failures>0){final String why=trouble(true);hud.post(()->hud.message("已用簡化畫面繼續  ·  原因 "+why));}failures=0;}
      measuring=status[14]==1;
      // Several seconds of driving below 48 frames: a smaller scene. The last
      // step is only for when even that stays slow.
      // The first seconds after a start or a journey are not the rule.
      if(paused||preview||still||behind)stood=true;else if(stood||cmd!=0){stood=false;calmFrom=now+6000000000L;}
      if(stood||now<calmFrom||measuring||powerTest.active||!easing||status[14]!=0||cap>0&&cap<60||cmd!=0){slowFrom=now;slowFrames=0;}
      else if(++slowFrames>0&&now-slowFrom>=(armed?4000000000L:7000000000L)){
       float rate=slowFrames*1e9f/(now-slowFrom);slowFrom=now;slowFrames=0;
       // Fast again with plenty to spare: back up a step, twice at most, so that
       // the picture does not keep changing its mind.
       final int at=sceneSize();final float here=at==0?height:Math.min(height,RENDER_HEIGHTS[at]),above=at<2?height:Math.min(height,RENDER_HEIGHTS[at-1]);
       final boolean level=cap==60&&rate>59.3f; // At the limit the rate itself says no more.
       roomy=eased>0&&returned<(level?1:2)&&(level||rate*here*here/(above*above)>57)?roomy+1:0;
       if(roomy>=(level?8:armed?6:4)){roomy=0;returned++;eased--;keepSize();hud.post(()->hud.message("幀數充足，畫質調回上一級"));}
       else if(rate<(inTown?52:48)&&sceneSize()<2||rate<(inTown?52:44)&&sceneSize()<3){do eased++;while(sceneSize()<3&&RENDER_HEIGHTS[sceneSize()]>=height);keepSize();hud.post(()->hud.message("幀數偏低，這次先改用"+(sceneSize()==1?" 1.5K ":sceneSize()==2?" 1080P ":" 900P ")+"算圖（設定可改回）"));}
      }
      benchLog.sample(this,status);
      if(reports.enabled()){
       boolean active=visible&&!paused&&!still&&!preview&&status[8]==0&&status[FINISH]<=0&&status[ST_RESULT]<=0&&status[14]!=2;
       int mode=measuring?(referenceTest?4:5):status[STAGE]>=0?3:status[RUN]>0?6:status[7]>0?1:2;
       // The receiver only takes the fields it knows, so the place goes with the mode.
       if(active&&hud!=null)try{reports.place(hud.zone(),status[STREET]<0,status[21],status[22],Math.max(0,status[MODE]-2));}catch(RuntimeException ignored){/* The map is still loading. */}
       reports.frame(active?mode+(status[STREET]>=0?10:0)+(armed?20:0):0,(int)status[11],(int)status[12],(int)status[9],(int)status[33],cap,status,WAIT_MS);
      }
      motor.inside=camera==2&&!preview;
      motor.tick(chosen,status,GEAR,(controls&1)!=0||status[AUTO]>0||(status[14]==1),(controls&2)!=0,preview,
        visible&&soundOn&&(preview||!paused&&status[8]==0&&status[14]!=2&&status[FINISH]<=0&&status[ST_RESULT]<=0));
      synchronized(values){
       System.arraycopy(status,0,values,0,METRICS);
       currentRegionX=region[0];currentRegionZ=region[1];
      }
      if(powerTest.active&&status[POWERING]>0&&!paused&&powerTest.frame(status[BENCH_MS])){
       powerTest.finish(getSharedPreferences("drive",0),(int)status[11]+"×"+(int)status[12]+"  ·  "+
         (status[9]>0?"光追開":"光追關")+"  ·  "+(CAPS[capIndex]==0?"不限幀率":"上限 "+CAPS[capIndex]));
       hold();command.set(POWER_END);
      }
      // The display overlay covers the whole screen. Thirty updates a second
      // are enough for its numbers and halve that work at 60 frames.
      if(now-lastHud>=28000000L){lastHud=now;hud.postInvalidateOnAnimation();}
      if(!behind&&(paused||status[ST_RESULT]>0||status[14]==2||status[8]!=0))cap=30;
      if(cap>0){
       // Keep a steady schedule. Counting from each frame's own start would add
       // its scheduling delay every time and drift below the cap.
       long step=1000000000L/cap,remaining;
       if(nextFrame<now-step||nextFrame>now+step)nextFrame=now;
       nextFrame+=step;
       while(running&&(remaining=nextFrame-System.nanoTime())>0)
        java.util.concurrent.locks.LockSupport.parkNanos(remaining);
      }
     }
    }finally{measuring=false;destroy(p);}
    if(!running)break;
    // First again as it was, then twice without rays, then from the title, and
    // only then the end. Always with the reason, so that it can be mended.
    final String why=trouble(false);failures++;
    if(failures==4){
     forget();townNow=0;getSharedPreferences("drive",0).edit().putInt("town",0).apply();
     hud.post(()->{hold();hud.fromDrive=hud.navigating=false;hud.intro=true;hud.consumed=true;hud.message("這個地方畫不出來，先回主畫面  ·  原因 "+why);});
    }else if(failures>=6){error="畫面初始化失敗\n"+why;hud.postInvalidate();break;}
   }
   boost.end();
  },"Neon.Vulkan");renderThread.start();
 }
 void stopRender(){
  running=false;
  if(renderThread!=null){
   leave(true);
   try{renderThread.join();}catch(InterruptedException e){Thread.currentThread().interrupt();}
   leave(false);
  }
  renderThread=null;
 }
 @Override public void surfaceDestroyed(SurfaceHolder h){stopRender();}
 static String f(String format,Object... args){return String.format(Locale.US,format,args);}
 long cpu,wall;
 void readSensors(){
  if(!visible||(!showStats&&!measuring&&!powerTest.active&&!(reports.enabled()&&!paused))){
   if(wall!=0)cpuLoad=gpuLoad=battery=watts="—";
   benchLog.clearBattery(this);wall=0;return;
  }
  try{
   long now=SystemClock.elapsedRealtime(),used=android.os.Process.getElapsedCpuTime();
   if(wall!=0&&now>wall)cpuLoad=f("%.0f%%",100.*(used-cpu)/(now-wall));
   cpu=used;wall=now;
   benchLog.pollBattery(this);
   gpuLoad=DriveReports.gpuLoad();
   powerTest.reading(benchLog.reading());
   if(reports.enabled()&&!paused){
    BenchPower b=benchLog.reading();
    reports.sensors(cpuLoad,gpuLoad,b.power,b.tenths);
   }
  }catch(Exception ignored){}
 }
 static float clamp(float v,float min,float max){return Math.max(min,Math.min(v,max));}
 static float roundGrid(float x,float step){return Math.round(x/step)*step;}
 static float d2(float x,float y){return x*x+y*y;}
 static String distance(float d){return d<1000?Math.round(d)+" m":f("%.1f km",d*.001f);}
 static final int[] TRIP_LIMIT={5,10,16,24};
 static final String[] TRAFFIC={"稀疏","一般","密集","塞車"};
 static final int[] LIMIT={12,22,32,96};
 static final String[] PERIOD={"深夜","日出","早尖峰","上午","午後","晚尖峰","日落","夜晚"};
 static final String[] HIGHLIGHT={"","","深夜","","","","日出","","早尖峰","","","","正午","","","","","晚尖峰","日落","","","夜晚","",""};
 static final String[] ATLAS={"西","北","南","東","原點"};
 static String regionLabel(long x,long z){return x==RealMap.REGION?"真實城市":"分區  "+x+"  /  "+z;}
 static final String[] PERIODS_PHOTO={"晨曦","白晝","夕照","深夜"};
 static final String[] SITES={"霓虹中心","東岸碼頭","山城","北境城","跨海大橋","髮夾彎","赤沙公路","環線東南角"};
 static final String[] WEATHER={"自動","晴朗","陰天","降雨"};
 static final int[] CITY_COLOR={0xffcb759d,0xff53d8e4,0xffffb678,0xffcbebff};
 static final String[] DIRECTIONS={"北","東北","東","東南","南","西南","西","西北"};
 static final class RegionPlan {
  final long rx,rz;
  final int[] data=new int[PLAN_SIZE],cx=new int[8],cz=new int[8],radius=new int[8];
  final int[] amplitudes;
  final int[] siteX=new int[SITES.length],siteZ=new int[SITES.length];
  final int count;
  RegionPlan(long rx,long rz){
   this.rx=rx;this.rz=rz;plan(rx,rz,data);
   amplitudes=rx==0&&rz==0?null:new int[12800];
   if(amplitudes!=null)bends(rx,rz,amplitudes);
   count=data[0];
   for(int i=0;i<count;i++){
    cx[i]=data[1+3*i];cz[i]=data[2+3*i];radius[i]=data[3+3*i];
   }
   for(int i=0;i<SITES.length;i++){
    siteX[i]=data[PLAN_SITES+2*i];siteZ[i]=data[PLAN_SITES+2*i+1];
   }
  }
  int amplitude(boolean ns,float lane,float along){
   if(amplitudes==null||lane< -50000||lane>=50000||along< -50000||along>=50000||lane%1250!=0)return 0;
   int a=(int)((lane+50000)/1250),b=(int)((along+50000)/1250);
   if(a>=80||b>=80)return 0;
   return amplitudes[ns?a*80+b:6400+b*80+a];
  }
  int cityAt(float x,float z){
   for(int i=0;i<count;i++)
    if(Math.abs(x-cx[i])<=radius[i]&&Math.abs(z-cz[i])<=radius[i])return i;
   return -1;
  }
  String zone(float x,float z){
   int i=cityAt(x,z);
   if(i>=0)return i<4?SITES[i]:"衛星城鎮";
   return x>=31250?"跨海大橋":x>=25000?"東部海岸":x< -15000?"西部山地":z< -15000?"赤沙平原":"林間公路";
  }
 }
 class Hud extends View {
  final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);
  final Typeface face=Typeface.create("sans-serif-medium",Typeface.NORMAL);
  final Typeface bold=Typeface.create("sans-serif-black",Typeface.ITALIC);
  final Typeface strong=Typeface.create("sans-serif",Typeface.BOLD);
  final float[] s=new float[METRICS];
  final int ink=0xf10a1323,glass=0xc9081425,white=0xfff5f9ff,cyan=0xff72ffe1,red=0xffff665b,gray=0xffb0c5d8,
    dark=0xff0b1624,slate=0xff1e3046,gold=0xffffc465;
  final Path path=new Path(),clip=new Path();
  float W=800,H=360,k=1,offsetX,offsetY;
  final Garage garage=new Garage();
  final Stages stages=new Stages(Main.this);
  boolean pickingStage;
  int pendingStage=-1;
  float spinX,spinY,baseYaw,baseHeight;
  boolean spinning;
  // The renderer owns race state. Keep the UI concerned with input, display and saved records.
  float best400;
  boolean recorded,returnNavigation;
  void openGarage(){
   hold();garage.selected=shownCar=drivingCar;orbitYaw=.81f;orbitHeight=2.23f;
   spinning=false;garageOpen=consumed=true;
  }
  void openPhoto(){
   hold();photo.open(visitSlot<0?-1:visitSlot%SITES.length);
   visitSlot=-1;photoOpen=consumed=true;
  }
  int visitSlot=-1;
  long visitDeadline;
  void closeDiary(){diary.open=false;consumed=true;invalidate();}
  void closeAlbum(){album.close();albumOpen=false;consumed=true;}
  void albumTap(float x,float y){
   int action=album.tap(x,y,W,H);
   if(action==-2)return;
   closeAlbum();
   if(action>=0){
    hold();intro=navigating=showStats=false;
    selected=action%SITES.length;
    hintEnd=0;noticeEnd=0;
    visitSlot=action;visitDeadline=SystemClock.elapsedRealtime()+6000;command.set(VISIT+action);
   }
  }
  int rivalChoice(){return s[RIVAL]<12?0:(int)s[RIVAL]-11;}
  boolean racing(){return s[RUN]>0||s[STAGE]>=0;}
  void startRace(int action){
   if(!racing())returnNavigation=navigating;
   hold();navigating=intro=showStats=recorded=false;noticeEnd=hintEnd=0;
   command.set(action);paused=false;consumed=true;
  }
  void startSprint(int choice){
   best400=getSharedPreferences("drive",0).getFloat("best400_"+drivingCar,0);
   startRace(RUN_SOLO+choice);
  }
  void leaveRace(){
   hold();command.set(RUN_BACK);noticeEnd=0;consumed=true;
  }
  void lightButton(Canvas c,float y){
   boolean high=s[BEAM]>0;
   String name=lampMode==0?(high?"自動 · 遠燈":"自動 · 近燈"):lampMode==1?"近光燈":"遠光燈";
   key(c,name,W-108,y,92,33,glass,high?cyan:white);
  }
  void changeLights(){
   lampMode=(lampMode+1)%3;
   getSharedPreferences("drive",0).edit().putInt("lamps",lampMode).apply();
  }
  void stageTap(float x,float y){
   if(pendingStage>=0)return;
   int action=stages.tap(x,y,W,H,s,paused);
   if(action>=0){
    pendingStage=action;
    startRace(STAGE_START+action);
   }else switch(action){
    case Stages.DRIVE: consumed=false;break;
    case Stages.BACK: pickingStage=false;if(racing())leaveRace();break;
    case Stages.PICK: pickingStage=true;leaveRace();break;
    case Stages.PAUSE: hold();break;
    case Stages.RESUME: paused=false;break;
    case Stages.CAMERA: camera=(camera+1)%viewName.length;break;
    case Stages.GHOST: hideGhost=!hideGhost;break;
    case Stages.LIGHTS: changeLights();break;
   }
  }
  void updateRecord(){
   if(s[FINISH]<=0){recorded=false;return;}
   if(recorded)return;
   recorded=true;buttons=0;
   if(best400==0||s[FINISH]<best400)
    getSharedPreferences("drive",0).edit().putFloat("best400_"+drivingCar,s[FINISH]).apply();
  }
  void sprintResult(Canvas c){
   boolean result=s[FINISH]>0,duel=rivalChoice()!=0;
   float myTime=s[RUN_TIME]+Math.max(0,s[REACTION]);
   String title="已暫停";
   if(result){
    if(duel){
     int margin=Math.round((s[RIVAL_TOTAL]-myTime)*1000);
     title=s[RIVAL_TOTAL]==0||margin>0?"對決勝利":margin<0?"對手先到":"平手";
    }else title=best400==0||s[FINISH]<best400?"個人新紀錄":"衝線成績";
   }
   c.drawColor(0x54040b16);
   c.save();c.translate(W/2-177,H/2-126);
   rect(c,0,0,354,252,0xf30a1525,16);
   type(c,"400 M    /    "+title,19,29,14,cyan,strong,Paint.Align.LEFT);
   type(c,Garage.NAME[drivingCar],336,29,11,white,face,Paint.Align.RIGHT);
   String time=f("%.3f",myTime);
   text(c,time,20,83,time.length()>6?35:45,white,true,false);
   text(c,"秒",184,80,15,gray,true,false);
   text(c,duel?Garage.SHORT[rivalChoice()-1]:"上次最佳",224,56,11,gray,false,false);
   float score=duel?s[RIVAL_TOTAL]:best400;
   text(c,score>0?f("%.3f 秒",score):duel?"未衝線":"尚無紀錄",224,79,16,gold,true,false);
   stroke(c,19,99,335,99,1,slate);
   text(c,"0–100 km/h",20,119,12,gray,false,false);
   text(c,s[SPLIT]>0?f("%.3f 秒",s[SPLIT]):"—",20,145,18,white,true,false);
   text(c,"通過終點",188,119,12,gray,false,false);
   text(c,result?f("%.1f km/h",s[TRAP]):"—",188,145,18,white,true,false);
   String info=duel?(s[JUMP]>0?"搶跑  ·  ":"")+"總計含反應時間  "+(s[REACTION]<0?"—":f("%.3f s",s[REACTION]))+f("   /   行駛 %.3f s",s[RUN_TIME]):
    "從起步計時   ·   每款車分別記錄最佳成績";
   text(c,info,20,172,11,s[JUMP]>0?red:gray,false,false);
   key(c,"離開",19,191,83,42,slate,white);
   key(c,"重跑",110,191,83,42,result?cyan:slate,result?dark:white);
   key(c,result?"返回車庫":"繼續",201,191,133,42,result?slate:cyan,result?white:dark);c.restore();
  }
  boolean choosingRival(){return s[RUN_TIME]==0&&s[LIGHTS]<0;}
  static final int CHOICES_WIDTH=484,CHOICES_Y=86;
  void drawLaunch(Canvas c){
   int choice=rivalChoice();
   if(choosingRival()){
    float x=(W-CHOICES_WIDTH)/2,y=CHOICES_Y;
    rect(c,x,y,CHOICES_WIDTH,82,ink,12);
    String action=choice==0?"按住加速測速，或點選下方車款挑戰對手":"等綠燈再按加速  ·  搶跑延遲 0.8 秒";
    text(c,action,x+12,y+24,12,white,false,false);
    if(choice>0)key(c,"準備",x+374,y+5,98,30,cyan,dark);
    for(int i=0;i<=4;i++){
     key(c,i==0?"單人":Garage.SHORT[i-1],x+12+93*i,y+40,88,33,i==choice?gold:slate,i==choice?dark:white);
    }
    return;
   }
   if(choice==0)return;
   String line;
   int color=white;
   if(s[LIGHTS]>0){line="等待綠燈";color=red;}
   else if(s[REACTION]<0){line="起跑！";color=cyan;}
   else{
    float lead=Math.min(s[5],400)-Math.min(s[RIVAL_METRES],400);
    line=Garage.SHORT[choice-1]+f("   /   %s %.1f m",lead<0?"落後":"領先",Math.abs(lead));
    color=lead<0?gold:cyan;
   }
   if(s[JUMP]>0&&s[REACTION]<0){line="搶跑  ·  延遲 0.8 秒";color=red;}
   rect(c,W/2-110,86,220,36,ink,12);
   circle(c,W/2-93,104,6,color);
   text(c,line,W/2+7,109,14,color,true,true);
  }
  void sprintOverlay(Canvas c){
   if(s[FINISH]>0||paused){sprintResult(c);return;}
   float cx=W*.5f;
   rect(c,16,14,163,65,glass,12);
   text(c,Garage.NAME[drivingCar],26,32,11,cyan,true,false);
   text(c,Integer.toString(Math.round(s[2])),27,67,30,white,true,false);
   text(c,"km/h",92,65,11,white,false,false);
   text(c,"D"+motor.gear,150,64,13,gold,true,false);
   rect(c,cx-101,14,202,63,glass,11);
   type(c,"400 M",cx-87,34,12,cyan,bold,Paint.Align.LEFT);
   type(c,f("%.3f  s",s[RUN_TIME]),cx+85,36,18,white,strong,Paint.Align.RIGHT);
   text(c,s[SPLIT]>0?f("0–100  %.3f s",s[SPLIT]):"0–100  —",cx-87,57,11,gray,false,false);
   type(c,f("%d m",Math.round(Math.min(s[5],400))),cx+86,57,11,gold,strong,Paint.Align.RIGHT);
   rect(c,cx-87,65,174,3,slate,2);rect(c,cx-87,65,174*clamp(s[5]/400,0,1),3,cyan,2);
   key(c,viewName[camera],W-155,14,81,36,glass,white);
   key(c,"Ⅱ",W-65,14,48,36,glass,white);
   pad(c,"煞車",W-141,H-57,32,white,(buttons&2)!=0,0);
   pad(c,"加速",W-69,H-66,38,cyan,(buttons&1)!=0,0);
   drawLaunch(c);
  }
  void sprintTap(float x,float y){
   if(paused||s[FINISH]>0){
    float left=x-W/2+177,top=y-H/2+126;
    if(top>=188&&top<=236){
     if(left>=17&&left<=105)leaveRace();
     else if(left>=108&&left<=196)startSprint(rivalChoice());
     else if(left>=198&&left<=337){
      if(s[FINISH]<=0)paused=false;
      else{leaveRace();openGarage();}
     }
    }
   }else if(y<=56&&x>W-69)hold();
   else if(y<=56&&x>=W-158)camera=(camera+1)%viewName.length;
   else if(choosingRival()&&y>=CHOICES_Y&&y<CHOICES_Y+82){
    float local=x-(W-CHOICES_WIDTH)/2-12;
    if(y>=CHOICES_Y+38&&local>=0&&local<460)startSprint((int)(local/93));
    else if(rivalChoice()>0&&local>=358&&local<=466)command.set(RUN_ARM);
   }else consumed=false;
  }
  boolean intro=true,map,fromDrive,consumed,dragged,clockOpen;
  int lastMinute=-1;
  String clockValue="",period="";
  long hintEnd,noticeEnd;
  String notice="";
  float mx=0,mz=0,zoom=1,downX,downY,lastX,lastY,pinch;
  float selectX=0,selectZ=0,destX,destZ;
  long rx,rz,atlasX,atlasZ;
  final RegionPlan[] cache=new RegionPlan[12];
  int cacheHead;
  RegionPlan layoutFor(long x,long z){
   for(RegionPlan r:cache)if(r!=null&&r.rx==x&&r.rz==z)return r;
   RegionPlan found=new RegionPlan(x,z);
   cache[cacheHead]=found;cacheHead=(cacheHead+1)%cache.length;
   return found;
  }
  RegionPlan current=layoutFor(0,0),atlas=current;
  String district=regionLabel(0,0);
  final RealMap paper=new RealMap(Main.this);
  final WorldPicker picker=new WorldPicker(Main.this);
  World tiles;private Thread tileThread;private volatile int going; // Counts trips, so that a later one cancels an earlier.
  World tiles(){if(tiles==null)tiles=new World(Main.this);return tiles;}
  // While the world is on: fetch what is wanted, and take over its paper map.
  void watchTiles(){
   if(tileThread!=null)return;final World w=tiles();
   tileThread=new Thread(()->{
    while(!isDestroyed()){
     try{
      if(visible&&townNow==World.TOWN){
       w.pump(worldWanted());
       byte[] q=worldPaper(paper.worldHave);if(q!=null){paper.worldSheet(q);postInvalidate();}
      }
      Thread.sleep(300);
     }catch(InterruptedException e){return;}catch(RuntimeException|OutOfMemoryError ignored){}
    }
   },"world");
   tileThread.setDaemon(true);tileThread.start();
  }
  // Fetches the ground around a spot, then starts there. hopping: the car is
  // on its way and keeps moving.
  void goWorld(double lat,double lon,String said,boolean hopping){
   final int trip=++going;final World w=tiles();watchTiles();
   if(!hopping)message("正在下載 "+said+" 的地圖…");
   new Thread(()->{
    final long[] need=World.around(lon,lat,2),near=World.around(lon,lat,1);
    final long start=SystemClock.elapsedRealtime();boolean ready=false;
    while(trip==going&&!isDestroyed()){
     final int left=w.pump(need);final long waited=SystemClock.elapsedRealtime()-start;
     if(left==0||waited>20000&&w.has(near)){ready=true;break;}
     if(waited>60000)break;
     if(!hopping)post(()->message("正在下載地圖  "+(need.length-left)+" / "+need.length));
     try{Thread.sleep(250);}catch(InterruptedException e){return;}
    }
    final boolean ok=ready;
    post(()->{
     if(trip!=going)return;
     if(!ok){if(hopping){left=false;watched=SystemClock.elapsedRealtime()+10000;}message(w.trouble.isEmpty()?"地圖下載太慢，請檢查網路後再試":w.trouble);return;}
     double a=lat,o=lon;
     if(hopping){ // Where the car is by now.
      double[] h=World.handOf(townNow);if(h==null||!real())return;
      double[] g=World.globe(h,s[21]/RealMap.WIDE,s[22]/RealMap.WIDE);o=g[0];a=g[1];if(!w.has(World.around(o,a,1)))return;
     }
     if(!hopping)worldPrime(null,0,0);
     worldStart(w.path(),o,a);townNow=World.TOWN;if(hopping)hop(0,0,true);
     getSharedPreferences("drive",0).edit().putInt("town",World.TOWN).apply();
     command.set(CHONGQING);if(!hopping){paused=picker.open=paper.open=false;message(said);}
    });
   },"world start").start();
  }
  // From the national map, or the list of places.
  void travel(double lat,double lon,String said){
   picker.open=paper.open=false;consumed=true;pickingStop=intro=navigating=fromDrive=false;buttons=0;steering=0;hintEnd=0;camera=camera==3?0:camera;noticeEnd=0;
   if(!freeDrive){freeDrive=true;getSharedPreferences("drive",0).edit().putBoolean("steerFree",true).apply();}
   double[] h=World.hand(lon,lat,100);
   if(h==null){goWorld(lat,lon,said,false);return;}
   final float[] q=World.local(h,lon,lat);final int id=(int)h[0];
   Runnable into=()->{hop(q[0]*RealMap.WIDE,q[1]*RealMap.WIDE,false);enter(id,0,said);};
   if(id==0){into.run();return;}
   Towns.Town t=paper.towns.get(id);
   if(t==null){goWorld(lat,lon,said,false);return;}
   if(!paper.towns.here(t))message("正在下載精緻城市 "+t.name);
   paper.towns.fetch(t,x->into.run());
  }
  private long watched;private int handAsked=-1;
  // Once a second in a drive: into the range of a hand-made city, and out of it.
  void watchWorld(){
   final long now=SystemClock.elapsedRealtime();
   if(!real()||paused||paper.open||inEvent()||racing()||now-watched<1000)return;
   watched=now;watchTiles();
   if(townNow==World.TOWN){
    if(paper.drive!=null&&paper.drive.id==World.TOWN&&paper.invented>.3f&&!toldInvented){toldInvented=true;message("這一帶缺房屋資料：沿街的房子是自動生成的，不是真的");}
    double[] at=new double[2];worldAt(at);double[] h=World.hand(at[1],at[0],700);
    if(h==null){handAsked=-1;return;}
    final int id=(int)h[0];
    if(id!=0){
     Towns.Town t=paper.towns.get(id);
     if(t==null)return;
     if(!paper.towns.here(t)){if(handAsked!=id){handAsked=id;paper.towns.fetch(t,x->{});}return;}
    }
    watched=now+8000; // While that city is read.
    primedX=Double.NaN;
    // Where the car is once the city has been read, not where it was before.
    enter(id,0,"進入精緻城市",()->{double[] again=new double[2];worldAt(again);float[] q=World.local(h,again[1],again[0]);hop(q[0]*RealMap.WIDE,q[1]*RealMap.WIDE,true);});
   }else{
    double[] h=World.handOf(townNow);if(h==null)return;
    float x=s[21]/RealMap.WIDE,z=s[22]/RealMap.WIDE;
    final float in=(float)Math.min(Math.min(x-h[3],h[4]-x),Math.min(z-h[5],h[6]-z)); // Metres to the edge.
    if(in>-60){left=false;
     // Nearing the edge: fetch what lies beyond, and build it, before it is needed.
     final float pace=edgeX==edgeX?Math.min(600,(float)Math.hypot(x-edgeX,z-edgeZ)*1000/Math.max(300,now-edgeAt)):0;
     final float dx=edgeX==edgeX?x-edgeX:0,dz=edgeX==edgeX?z-edgeZ:0,l=Math.max(.01f,(float)Math.hypot(dx,dz));
     edgeX=x;edgeZ=z;edgeAt=now;
     if(in<Math.max(900,pace*25)){
      double[] g=World.globe(h,x+dx/l*Math.min(1500,Math.max(0,in)),z+dz/l*Math.min(1500,Math.max(0,in)));
      World w=tiles();long[] need=World.around(g[0],g[1],2);
      // Once per tile; not on a phone that turned round and drives on inside.
      if(w.pump(need)==0&&(in<Math.max(500,pace*12))&&!(Math.hypot((primedX-g[0])*.87,primedY-g[1])<.012))if(worldPrime(w.path(),g[0],g[1])){primedX=g[0];primedY=g[1];}
     }
     return;}
    edgeX=Float.NaN;
    if(left)return;left=true;
    double[] g=World.globe(h,x,z);goWorld(g[1],g[0],"城外",true);
   }
  }
  private boolean toldInvented,left;private float edgeX=Float.NaN,edgeZ;private long edgeAt;private double primedX=Double.NaN,primedY;
  void searchPlace(){
   final android.widget.EditText words=new android.widget.EditText(Main.this);words.setSingleLine(true);words.setHint("城市、車站、景點…");
   words.setImeOptions(android.view.inputmethod.EditorInfo.IME_ACTION_SEARCH|android.view.inputmethod.EditorInfo.IME_FLAG_NO_EXTRACT_UI);
   final android.app.AlertDialog box=new android.app.AlertDialog.Builder(Main.this).setTitle("搜尋地點").setView(words)
    .setPositiveButton("搜尋",(d,w)->picker.search(words.getText().toString())).setNegativeButton("取消",null).create();
   words.setOnEditorActionListener((v,a,e)->{picker.search(words.getText().toString());box.dismiss();return true;});
   box.show();
  }
  // In the real Chongqing the streets have their own names.
  boolean real(){return rx==RealMap.REGION;}
  String zone(){return real()?paper.street((int)s[STREET]).isEmpty()?paper.town():paper.street((int)s[STREET]):current.zone(s[21],s[22]);}
  // The car changes for water and air by itself: 1 afloat, from 2 on in the
  // air, with the height over the ground added.
  // In the air the second line is the altimeter: height, and how fast it changes.
  void flightLine(Canvas c){
   float climb=s[CLIMB];boolean up=climb>.7f,down=climb<-.7f;int tone=up?cyan:down?gold:gray;
   text(c,"離地",24,148,10,gray,false,false);
   type(c,Math.round(s[MODE]-2)+" m",48,150,16,white,bold,Paint.Align.LEFT);
   type(c,up?"▲ 上升 "+Math.round(climb)+" m/s":down?"▼ 下降 "+Math.round(-climb)+" m/s":"定高飛行",235,148,10,tone,strong,Paint.Align.RIGHT);
  }
  // Times the speed of sound at that height; RealDrive.h reckons the same.
  float mach(){return s[MODE]<2||!real()?0:(float)(Math.abs(s[2])/3.6/(20.05*Math.sqrt(288.15-.0065*clamp(s[MODE]-2,0,11000))));}
  private boolean supersonic;
  void watchMach(){
   float m=mach();if(paused){return;}
   if(!supersonic&&m>=1){supersonic=true;message("突破音障  ·  馬赫 1");if(soundOn)effects.boom();}
   else if(supersonic&&m<.95f)supersonic=false;
  }
  String layers(){
   if(s[MODE]>=2){float m=mach();return m<.8f?"":f("馬赫 %.2f",m)+(m>=1?"  ·  超音速":"  ·  接近音速");}
   if(s[MODE]>1.25f)return s[MODE]>1.85f?"超空泡  ·  水被推開，放開加速氣泡就收"+(camera==2?"  ·  靜音內艙":""):"超空泡  ·  氣泡成形中";
   if(s[MODE]>=1)return "水上模式  ·  按住加速進入超空泡";
   int under=(int)s[STREET+2],over=(int)s[STREET+3];
   return (townNow==World.TOWN&&paper.invented>.3f?"房屋為自動生成  ·  ":"")+"海拔 "+Math.round(paper.level()+s[STREET+1]/RealMap.TALL)+" m"+(under+over==0?"":"  ·  "+(under>0?"腳下還有 "+under+" 層路":"")+(under>0&&over>0?"，":"")+(over>0?"頭頂還有 "+over+" 層":""));
  }
  // A finger on the picture itself, on no button: it turns the view all the way
  // round the car. Left alone for a moment, the view swings back behind it.
  int lookFinger=-1;private float lookX,lookY,lookYaw0,lookUp0;private long lookAt_;
  boolean look(int id,float x,float y){
   if(camera==3||touring()||s[RUN]>0)return false;
   if(lookFinger<0){lookFinger=id;lookX=x;lookY=y;lookYaw0=lookYaw;lookUp0=lookUp;lookAt_=SystemClock.elapsedRealtime();return true;}
   if(id!=lookFinger)return false;
   float dx=x-lookX,dy=y-lookY;if(Math.abs(dx)+Math.abs(dy)<7&&lookYaw==lookYaw0&&lookUp==lookUp0)return true;
   lookYaw=(float)Math.IEEEremainder(lookYaw0+dx*.0125f,Math.PI*2);lookUp=camera==2?0:clamp(lookUp0+dy*.022f,-.9f,5.5f);lookAt_=SystemClock.elapsedRealtime();return true;
  }
  private long lookBack;
  void relook(){
   final long now=SystemClock.elapsedRealtime();final float dt=Math.min(.05f,(now-lookBack)*.001f);lookBack=now;
   if(lookYaw==0&&lookUp==0||paused)return;
   if(lookFinger>=0&&(buttons>=0)&&now-lookAt_<60000)return;
   if(now-lookAt_<1400)return;
   final float ease=(float)Math.exp(-2.6f*dt);lookYaw*=ease;lookUp*=ease;if(Math.abs(lookYaw)<.004f&&Math.abs(lookUp)<.01f)lookYaw=lookUp=0;
  }
  // A spot of the globe in the metres of the map on show, counted from the car, so that
  // it is exact where it matters. null outside the real cities.
  float[] local(double lat,double lon,boolean real){
   if(!real)return null;double[] at=new double[2];if(!carAt(at))return null;
   return new float[]{(float)(s[21]+(lon-at[1])*111320*Math.cos(Math.toRadians(at[0]))*RealMap.WIDE),(float)(s[22]+(lat-at[0])*110860*RealMap.WIDE)};
  }
  boolean carAt(double[] at){
   if(townNow==World.TOWN){worldAt(at);return at[0]!=0||at[1]!=0;}
   double[] h=World.handOf(Math.max(0,townNow));if(h==null)return false;
   double[] g=World.globe(h,s[21]/RealMap.WIDE,s[22]/RealMap.WIDE);at[0]=g[1];at[1]=g[0];return true;
  }
  boolean guiding(){return goal!=null&&real()&&!touring()&&!inEvent()&&!racing();}
  void guideTo(double lat,double lon,String name){
   goalName=name;goal=new double[]{lat,lon};guided=new float[0];picker.open=paper.open=false;consumed=true;paused=false;fromDrive=false;
   message("導航到 "+name+(s[AUTO]>0?"  ·  自動駕駛照路線開":"  ·  開自動駕駛就會照路線走"));
  }
  void endGuide(){goal=null;guided=new float[0];picker.guiding=false;}
  // "300 m 後右轉  ·  中山路", or what is left when it only goes on.
  String guideLine(){
   final float[] g=guided;
   if(g.length<5)return "正在規劃路線…";
   if(s[MODE]>=2)return "飛行中  ·  朝藍色方向";
   if(g[1]<0)return g.length<7?"附近沒有路，往藍色方向開":"沿著路直走";
   float a=Math.abs(g[2]);String how=a>2.6f?"迴轉":g[2]>0?a<.9f?"靠右":"右轉":a<.9f?"靠左":"左轉",street=paper.street((int)g[3]);
   float d=g[1]/RealMap.WIDE;
   return (d<25?"現在":distance(Math.round(d/10)*10)+" 後")+how+(street.isEmpty()?"":"  ·  "+street);
  }
  // In the corner map: the way in blue, and its direction where it leaves the picture.
  void guideOn(Canvas c,float k){
   final float[] g=guided;final double[] to=goal;if(!guiding()||to==null)return;
   clipWay.rewind();clipWay.moveTo(75,62);
   for(int i=5;i+1<g.length;i+=2){float a=75+(g[i]-s[21])*k,b=62-(g[i+1]-s[22])*k;clipWay.lineTo(a,b);if(Math.abs(a-75)>140||Math.abs(b-62)>140)break;}
   p.setStyle(Paint.Style.STROKE);p.setStrokeJoin(Paint.Join.ROUND);p.setStrokeCap(Paint.Cap.ROUND);p.setStrokeWidth(5);p.setColor(0xff0b2a5c);c.drawPath(clipWay,p);p.setStrokeWidth(3);p.setColor(0xff3d8bff);c.drawPath(clipWay,p);
   float[] q=local(to[0],to[1],true);if(q==null)return;float dx=q[0]-s[21],dz=q[1]-s[22],fit=Math.max(1,Math.max(Math.abs(dx)*k/51,Math.abs(dz)*k/38)),a=75+dx*k/fit,b=62-dz*k/fit;
   if(fit>1)arrow(c,a,b,(float)Math.toDegrees(Math.atan2(dx,dz)),5.5f);circle(c,a,b,3.4f,0xff081423);circle(c,a,b,2.4f,0xff3d8bff);
  }
  private final Path clipWay=new Path();
  // Once a frame: whether it is there yet.
  void watchGuide(){
   final double[] to=goal;if(to==null||!guiding())return;float[] q=local(to[0],to[1],true);if(q==null)return;
   final float[] g=guided;float d=(float)Math.hypot(q[0]-s[21],q[1]-s[22])/RealMap.WIDE;
   // The end of the way is as near as a street comes to the spot.
   if(d<45||g.length>=5&&g[4]>0&&s[MODE]<2&&g.length<=9&&d<380){message("已到達 "+goalName);endGuide();}
  }
  // The same from outside of it: pick a spot and start there.
  void openCountry(){hold();fromDrive=false;picker.redraw=this::postInvalidate;picker.show(0,0,null);consumed=true;}
  // The whole country, with the car on it. The streets around and the
  // autopilot's list are one button further.
  void openNation(){
   double[] at=new double[2];double[] h=World.handOf(Math.max(0,townNow));
   if(townNow==World.TOWN)worldAt(at);
   else if(h!=null){double[] g=World.globe(h,s[21]/RealMap.WIDE,s[22]/RealMap.WIDE);at[0]=g[1];at[1]=g[0];}
   if(at[0]==0&&at[1]==0){openPaper();return;} // Nowhere known.
   hold();picker.redraw=this::postInvalidate;picker.drive(at[0],at[1],s[23]);consumed=true;
   picker.guiding=goal!=null;final double[] to=goal;if(to!=null){picker.goalLat=to[0];picker.goalLon=to[1];}
   final float[] g=guided;double[] way=new double[Math.max(0,(g.length-5)/2*2)];double wide=111320*Math.cos(Math.toRadians(at[0]))*RealMap.WIDE;
   for(int i=0;i+1<way.length;i+=2){way[i]=at[1]+(g[i+5]-s[21])/wide;way[i+1]=at[0]+(g[i+6]-s[22])/(110860.*RealMap.WIDE);}
   picker.way=way;
  }
  void closeNation(){
   picker.open=false;consumed=true;
   if(!paper.open&&real()){if(fromDrive)paused=false;fromDrive=false;}
  }
  void closePaper(){paper.open=false;consumed=true;if(fromDrive)paused=false;fromDrive=false;}
  void openPaper(){
   hold();paper.redraw=this::postInvalidate;paper.towns.redraw=this::postInvalidate;paper.towns.refresh();
   paper.load(real()?Math.max(0,townNow):paper.show==null?0:paper.show.id,false);paper.recentre();paper.open=true;consumed=true;
  }
  // Into a real city. One that was fetched is read first, off this thread.
  void enter(int id,int pick,String said){enter(id,pick,said,null);}
  void enter(int id,int pick,String said,Runnable land){
   if(id==World.TOWN&&townNow!=id){goWorld(paper.atLat,paper.atLon,said,false);return;}
   ++going;toldInvented=false;
   Runnable go=()->{if(land!=null)land.run();if(paper.drive==null||paper.drive.id!=id)paper.load(id,true);getSharedPreferences("drive",0).edit().putInt("town",id).apply();command.set(CHONGQING+pick);paused=picker.open=paper.open=false;message(said);};
   if(townNow==id||id==0){if(townNow!=0&&id==0)town(0,null,null,null);townNow=id;go.run();return;}
   message("正在載入 "+said);
   new Thread(()->{
    Towns.Town t=paper.towns.get(id);Towns.Pack q=t==null?null:paper.towns.load(t);
    post(()->{if(q==null){message("這張地圖讀不出來，請刪除後重新下載");return;}town(id,q.city,q.rail,q.places);townNow=id;go.run();});
   },"enter town").start();
  }
  void paperTap(float x,float y){
   int pick=paper.touch(x,y,W,H);if(pick==-2)return;
   if(pick==-3){if(real()&&!pickingStop){paper.open=false;openNation();}else{picker.redraw=this::postInvalidate;picker.show(0,0,null);}consumed=true;return;}
   if(pick>=RealMap.DRIVE){paper.open=false;consumed=true;endGuide();fromDrive=pickingStop=false;buttons=0;steering=0;autoPressed=true;command.set(AUTO_DRIVE+1+pick-RealMap.DRIVE);paused=false;message("自動駕駛  ·  前往 "+paper.show.place[pick-RealMap.DRIVE]);return;}
   if(pick<0){closePaper();return;}
   paper.open=false;consumed=true;
   pickingStop=intro=navigating=fromDrive=false;buttons=0;steering=0;hintEnd=0;camera=camera==3?0:camera;noticeEnd=0;
   if(!freeDrive){freeDrive=true;getSharedPreferences("drive",0).edit().putBoolean("steerFree",true).apply();}
   RealMap.Sheet to=paper.show;enter(to.id,pick,to.place[pick]+"    ·    "+to.note[pick]);
  }
  boolean navigating,atEdge,autoPressed;int autoSeen,autoDone=-1,autoNo=-1;String autoPlace="";
  // What the autopilot has to say: that it arrived, or that the wheel is yours again.
  void watchAuto(){
   int now=(int)s[AUTO],done=(int)s[AUTO_DONE];RealMap.Sheet on=paper.drive;int g=(int)s[AUTO_GOAL];
   if(now>0&&g==9000)autoPlace=goalName;else if(now>0&&on!=null)autoPlace=g>=0&&g<on.place.length?on.place[g]:"";
   if(autoDone>=0&&done>autoDone)message(now==2?"到"+autoPlace+"上空了  ·  按下降就能降落":"到"+autoPlace+"了  ·  方向盤還給你");
   else if(autoNo>=0&&(int)s[AUTO_NO]>autoNo)message("從這裡沒有路可以開過去  ·  用飛的試試");
   else if(autoSeen>0&&now==0&&!autoPressed)message("自動駕駛關閉  ·  換你開");
   if(now>0||autoSeen==0)autoPressed=false;autoSeen=now;autoDone=done;autoNo=(int)s[AUTO_NO];
  }
  String autoLine(){float left=s[AUTO_LEFT];return "自動駕駛"+(left>=0&&!autoPlace.isEmpty()?"  ·  "+autoPlace+"  "+distance(left/RealMap.WIDE):s[AUTO]==2?"  ·  全速直飛":"  ·  沿路開");}
  int selected=0,pinned=-1;
  final float[] routeX=new float[24],routeZ=new float[24];
  boolean eventPage;int seenEvent,lastLight;
  boolean inEvent(){return s[EVENT]>0&&s[EVENT]<3;}
  // The result is taken once, when the native state changes to finished.
  void watchEvent(){
   int state=(int)s[EVENT];
   if(state>=3&&seenEvent<3&&seenEvent>0&&events.now!=null){
    events.finished(s,EVENT);eventPage=true;buttons=0;steering=0;keepWallet();
    if(soundOn){if(state==3)effects.bank();else effects.crash();}
    performHapticFeedback(state==3?HapticFeedbackConstants.CONFIRM:HapticFeedbackConstants.REJECT);
   }
   int light=state==1?(int)Math.ceil(s[EVENT+Events.COUNT]):0;
   if(light!=lastLight){
    if(soundOn&&!paused&&(light>0&&light<=3||light==0&&lastLight==1))effects.light(light==0);
    if(light<=3)performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP);
    lastLight=light;
   }
   if(state==0&&seenEvent>0&&!eventPage)events.now=null;
   seenEvent=state;
  }
  int routeCount;
  float routeMeters;
  int heading;
  float mapX,mapZ;
  float mapL,mapT,mapSize,sidebar,panelW;
  Hud(){super(Main.this);s[STAGE]=-1;setClickable(true);pads.load(getSharedPreferences("drive",0).getString("pads",null));}
  void rect(Canvas c,float x,float y,float w,float h,int color,float radius){
   p.setStyle(Paint.Style.FILL);p.setColor(color);c.drawRoundRect(x,y,x+w,y+h,radius,radius,p);
  }
  void type(Canvas c,String t,float x,float y,float size,int color,Typeface font,Paint.Align align){
   p.setTextAlign(align);p.setTextSize(size);p.setTypeface(font);p.setColor(color);p.setStyle(Paint.Style.FILL);c.drawText(t,x,y,p);
  }
  void text(Canvas c,String t,float x,float y,float size,int color,boolean heavy,boolean center){
   type(c,t,x,y,size,color,heavy?bold:face,center?Paint.Align.CENTER:Paint.Align.LEFT);
  }
  void stroke(Canvas c,float x1,float y1,float x2,float y2,float width,int color){
   p.setStyle(Paint.Style.STROKE);p.setColor(color);p.setStrokeWidth(width);c.drawLine(x1,y1,x2,y2,p);
  }
  void circle(Canvas c,float x,float y,float r,int color){
   p.setStyle(Paint.Style.FILL);p.setColor(color);c.drawCircle(x,y,r,p);
  }
  void ring(Canvas c,float x,float y,float r,int color,float width){
   p.setStyle(Paint.Style.STROKE);p.setColor(color);p.setStrokeWidth(width);c.drawCircle(x,y,r,p);
  }
  void key(Canvas c,String t,float x,float y,float w,float h,int fill,int color){
   rect(c,x,y,w,h,fill,8);type(c,t,x+w/2,y+h/2+4.8f,13.5f,color,strong,Paint.Align.CENTER);
  }
  final Pads pads=new Pads();boolean arranging;
  void driving(Canvas c,int id,int color,boolean active){pad(c,Pads.NAME[id],pads.x(id,W),pads.y(id,H),pads.r(id),color,active,0);}
  // Every button in its place, to be dragged. Nothing drives behind it.
  void arrange(Canvas c){
   c.drawColor(0xb8060d18);
   text(c,pads.crowded(W,H)?"有按鍵疊在一起了，拉開一點比較好按":pads.chosen<0?"按住按鍵拖到你要的位置":"已選  "+Pads.NAME[pads.chosen]+"  ·  "+Math.round(pads.size[pads.chosen]*100)+"%",W/2,64,13,pads.crowded(W,H)?gold:white,false,true);
   key(c,"恢復預設",W/2-190,14,92,34,slate,white);
   key(c,"縮小",W/2-90,14,62,34,slate,pads.chosen<0?gray:cyan);key(c,"放大",W/2-22,14,62,34,slate,pads.chosen<0?gray:cyan);
   key(c,"完成",W/2+98,14,92,34,cyan,dark);
   int[] tint={cyan,white,gold,red,gold,cyan,white,white,cyan,gold};
   for(int i=0;i<Pads.COUNT;i++){
    float x=pads.x(i,W),y=pads.y(i,H),r=pads.r(i);boolean on=i==pads.chosen;
    if(i==Pads.WHEEL){float w=r*42/36;pad(c,"",x-w,y,r,on?cyan:white,false,-1);pad(c,"",x+w,y,r,on?cyan:white,false,1);}
    else pad(c,Pads.NAME[i],x,y,r,tint[i],false,0);
    if(on)ring(c,x,y,i==Pads.WHEEL?r*2.25f:r+6,cyan,2.2f);
   }
  }
  void arrangeTap(int action,float x,float y){
   if(action==MotionEvent.ACTION_DOWN){
    if(y<=52){
     if(x>=W/2-194&&x<W/2-94)pads.reset();
     else if(x>=W/2-94&&x<W/2-25)pads.grow(-.1f);
     else if(x>=W/2-25&&x<W/2+44)pads.grow(.1f);
     else if(x>=W/2+94&&x<W/2+194){
      arranging=false;consumed=true;pads.chosen=-1;
      getSharedPreferences("drive",0).edit().putString("pads",pads.save()).apply();message("按鍵位置記住了");
     }
    }else pads.grab(x,y,W,H);
   }else if(action==MotionEvent.ACTION_MOVE)pads.drag(x,y,W,H);
   invalidate();
  }
  void pad(Canvas c,String label,float x,float y,float r,int color,boolean active,int dir){
   boolean fade=camera==3&&s[7]>0&&!active&&buttons==0&&steering==0;
   if(fade)color=(color&0xffffff)|0x9a000000;
   circle(c,x,y,r,active?color:fade?0x57101b29:glass);ring(c,x,y,r-2,color,1.35f);
   if(dir==0)type(c,label,x,y+5,15,active?ink:white,strong,Paint.Align.CENTER);
   else{
    stroke(c,x+dir*4,y,x-dir*6,y-11,3.4f,active?ink:white);
    stroke(c,x+dir*4,y,x-dir*6,y+11,3.4f,active?ink:white);
   }
  }
  void arrow(Canvas c,float x,float y,float angle,float size){
   c.save();c.translate(x,y);c.rotate(angle);
   path.rewind();path.moveTo(0,-size);path.lineTo(size*.72f,size*.78f);path.lineTo(0,size*.45f);path.lineTo(-size*.72f,size*.78f);path.close();
   p.setColor(dark);p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(2.1f);c.drawPath(path,p);
   p.setStyle(Paint.Style.FILL);p.setColor(cyan);c.drawPath(path,p);c.restore();
  }
  void message(String t){notice=t;noticeEnd=SystemClock.elapsedRealtime()+2300;}
  void stat(Canvas c,String a,String b,float y){
   text(c,a,14,y,10,gray,false,false);type(c,b,194,y,10,white,face,Paint.Align.RIGHT);
  }
  void metrics(Canvas c){
   key(c,s[0]==0?"FPS":Math.round(s[0])+" FPS",W-152,14,81,36,showStats?cyan:glass,showStats?ink:white);
   if(!showStats)return;
   c.save();c.translate(W-223,55);rect(c,0,0,208,254,ink,12);
   String name=gpu.length()>31?gpu.substring(0,30)+"…":gpu;
   text(c,name,14,19,10,cyan,true,false);
   stat(c,"渲染解析度",(int)s[11]+" × "+(int)s[12],36);
   stat(c,"光追",s[9]>1?"反射＋陰影":s[9]>0?"近距反射":"關閉",52);
   stat(c,"已載入區塊",Integer.toString((int)s[24]),68);
   stat(c,"幀間隔 > 17.2 ms",f("%.1f%%",s[1]),84);
   stat(c,"遊戲 CPU",cpuLoad,100);stat(c,"GPU 使用率",gpuLoad,116);
   stat(c,"全機功耗估算",watts,132);stat(c,"電池",battery,148);
   stat(c,"電池電流",benchLog.current,164);stat(c,"每幀耗能估算",benchLog.frameEnergy,180);
   boolean waiting=paused||s[8]!=0;
   text(c,waiting?"暫停時保留最後畫面":(capIndex==0?"浮動幀率":"上限 "+CAPS[capIndex]+" FPS")+"  ·  "+(int)s[11]+"×"+(int)s[12],14,197,10,waiting?gray:cyan,false,false);
   key(c,reports.keeping()?"效能紀錄 "+reports.kept()+" 筆  ·  分享":"效能紀錄  ·  設定",10,208,188,37,slate,cyan);c.restore();
  }
  // Both maps use world metres. X grows east, Z north, and headings turn clockwise.
  void point(float x,float z){
   if(routeCount>0){
    float dx=x-routeX[routeCount-1],dz=z-routeZ[routeCount-1];
    if(d2(dx,dz)<.01f)return;
    routeMeters+=(float)Math.sqrt(d2(dx,dz));
   }
   routeX[routeCount]=x;routeZ[routeCount]=z;routeCount++;
  }
  void roadPoint(boolean ns,float lane,float along){
   if(ns)point(lane,along);else point(along,lane);
  }
  void route(float tx,float tz){
   float x=s[21],z=s[22];
   routeCount=0;routeMeters=0;point(x,z);
   float step=current.cityAt(x,z)>=0?250:1250;
   float a=roundGrid(x,step),b=roundGrid(z,step);
   boolean onX=Math.abs(a-x)<18,onZ=Math.abs(b-z)<18;
   float u=tx,v=tz;
   // A minor road ends at the city's perimeter. Leave it via a through road.
   if(roundGrid(tx,1250)!=tx||roundGrid(tz,1250)!=tz){
    if(current.cityAt(x,z)!=current.cityAt(tx,tz)||current.cityAt(x,z)<0){
     u=roundGrid(tx,1250);v=roundGrid(tz,1250);
    }
   }
   if(!onX&&!onZ){
    point(roundGrid(x,1250),roundGrid(z,1250));
    a=roundGrid(x,1250);b=roundGrid(z,1250);x=a;z=b;onX=onZ=true;
   }
   boolean ns=onX&&(!onZ||Math.abs(Math.cos(s[23]))>.7);
   float lane=ns?a:b,along=ns?z:x,targetLane=ns?u:v,targetAlong=ns?v:u;
   float sign=(ns?Math.cos(s[23]):Math.sin(s[23]))<0?-1:1;
   int city=current.cityAt(x,z);
   boolean local=city>=0&&city==current.cityAt(u,v);
   float pitch=local?250:1250;
   // Missed turns are rerouted around the next block instead of asking
   // for a U-turn, which straight-road assistance won't perform.
   boolean behind=(targetAlong-along)*sign<0;
   boolean feeder=city>=0&&!local&&lane!=roundGrid(lane,1250);
   float intercept=targetAlong;
   if(behind||feeder){
    intercept=sign*(float)Math.ceil((sign*along+1)/pitch)*pitch;
    float center=local||feeder?(ns?current.cz[city]:current.cx[city]):0;
    float limit=local||feeder?current.radius[city]:50000;
    intercept=clamp(intercept,center-limit,center+limit);
   }
   roadPoint(ns,lane,intercept);
   float via=targetLane;
   if(behind&&lane==targetLane){
    float center=local?(ns?current.cx[city]:current.cz[city]):0;
    via=lane+(lane<center?pitch:-pitch);
   }
   roadPoint(ns,via,intercept);roadPoint(ns,via,targetAlong);point(u,v);
   point(tx,v);point(tx,tz);
  }
  String nextStep(){
   for(int i=1;i<routeCount;i++){
    float dx=routeX[i]-routeX[0],dz=routeZ[i]-routeZ[0];
    float d=(float)Math.sqrt(d2(dx,dz));
    if(d<10)continue;
    if(i+1<routeCount){
     float ax=routeX[i+1]-routeX[i],az=routeZ[i+1]-routeZ[i];
     if(Math.abs(ax*dz-az*dx)>0.6f*d*(float)Math.hypot(ax,az))
      return distance(d)+(ax*dz-az*dx<0?" 後左轉":" 後右轉");
    }
    int dir=(Math.round((float)Math.atan2(dx,dz)*4f/(float)Math.PI)+8)%8;
    return "向"+DIRECTIONS[dir]+"  "+distance(d);
   }
   return "即將到達";
  }
  void land(Canvas c,float x,float z,float scale,float cx,float cy,float minX,float maxX,float minZ,float maxZ,int tint){
   rect(c,cx+(minX-x)*scale,cy+(z-maxZ)*scale,(maxX-minX)*scale,(maxZ-minZ)*scale,tint,0);
  }
  void roads(Canvas c,float x,float z,float k,float cx,float cy,float span,float minX,float maxX,float minZ,float maxZ,int step,float width,int color){
   float r=span/k;
   float x1=Math.max(x-r,minX),x2=Math.min(x+r,maxX),z1=Math.max(z-r,minZ),z2=Math.min(z+r,maxZ);
   if(x1>x2||z1>z2)return;
   for(float a=(float)Math.ceil(x1/step)*step;a<=x2;a+=step){
    float lineX=cx+(a-x)*k;stroke(c,lineX,cy+(z-z1)*k,lineX,cy+(z-z2)*k,width,color);
   }
   for(float a=(float)Math.ceil(z1/step)*step;a<=z2;a+=step){
    float lineY=cy+(z-a)*k;stroke(c,cx+(x1-x)*k,lineY,cx+(x2-x)*k,lineY,width,color);
   }
  }
  float curveT(float along){
   return clamp((along-1250*(float)Math.floor(along/1250)-30)/1190,0,1);
  }
  float curveOffset(float amplitude,float t){
   float q=t*(1-t);
   return amplitude*16*q*q;
  }
  void projectPlayer(){
   mapX=s[21];mapZ=s[22];float yaw=s[23];
   boolean ns=Math.abs(Math.cos(yaw))>.707;
   float across=ns?mapX:mapZ,along=ns?mapZ:mapX,lane=roundGrid(across,1250);
   if(current.amplitudes!=null&&Math.abs(across-lane)<18){
    float amp=current.amplitude(ns,lane,along),t=curveT(along);
    if(ns)mapX+=curveOffset(amp,t);else mapZ+=curveOffset(amp,t);
    yaw+=(ns?1:-1)*(float)Math.atan(amp*32*t*(1-t)*(1-2*t)/1190);
   }
   heading=Math.round((float)Math.toDegrees(yaw));
  }
  void curvedRoads(Canvas c,RegionPlan region,float x,float z,float scale,float cx,float cy,float r,float width){
   path.rewind();
   int samples=scale>.085f?24:10;
   for(int axis=0;axis<2;axis++){
    boolean ns=axis==0;
    float across=ns?x:z,along=ns?z:x;
    int start=Math.max(-50000,1250*(int)Math.floor((along-r)/1250));
    int first=Math.max(-50000,1250*(int)Math.floor((across-r)/1250));
    for(int lane=first;lane<=50000&&lane<=across+r+1250;lane+=1250){
     path.moveTo(cx+((ns?lane:start)-x)*scale,cy+(z-(ns?start:lane))*scale);
     for(int base=start;base<50000&&base<along+r;base+=1250){
      int amp=region.amplitude(ns,lane,base);
      if(amp!=0)for(int j=0;j<=samples;j++){
       float t=(float)j/samples,a=base+30+1190*t,b=lane+curveOffset(amp,t);
       path.lineTo(cx+((ns?b:a)-x)*scale,cy+(z-(ns?a:b))*scale);
      }
      path.lineTo(cx+((ns?lane:base+1250)-x)*scale,cy+(z-(ns?base+1250:lane))*scale);
     }
    }
   }
   p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(width);p.setColor(0xff89acc4);c.drawPath(path,p);
  }
  void drawNetwork(Canvas c,RegionPlan region,float x,float z,float scale,float cx,float cy,float span,boolean large){
   // Limit the road work to the current map viewport.
   float r=span/scale;
   land(c,x,z,scale,cx,cy,-50000,50000,-50000,50000,0xff183639);
   land(c,x,z,scale,cx,cy,-15000,25000,-50000,-15000,0xff553c37);
   land(c,x,z,scale,cx,cy,-50000,-15000,-50000,50000,0xff41384a);
   land(c,x,z,scale,cx,cy,25000,31250,-50000,50000,0xff225450);
   land(c,x,z,scale,cx,cy,31250,50000,-50000,50000,0xff103459);
   if(large&&scale<.015f){
    text(c,"西嶺",cx+(-36500-x)*scale,cy+(z-36500)*scale,10,0x9affcbba,false,true);
    text(c,"赤沙",cx+(9500-x)*scale,cy+(z+34500)*scale,10,0xcaffbe8d,false,true);
    text(c,"東海",cx+(38750-x)*scale,cy+(z-28800)*scale,10,0xca83c3ff,false,true);
   }
   for(int i=0;i<region.count;i++){
    int a=region.cx[i],b=region.cz[i],h=region.radius[i];
    if(Math.abs(a-x)>r+h||Math.abs(b-z)>r+h)continue;
    land(c,x,z,scale,cx,cy,a-h,a+h,b-h,b+h,0xff202c46);
    if(scale>.02f)roads(c,x,z,scale,cx,cy,span,a-h,a+h,b-h,b+h,250,clamp(14*scale,.7f,3.1f),0xff617798);
    else land(c,x,z,scale,cx,cy,a-h,a+h,b-h,b+h,i<4?(CITY_COLOR[i]&0xffffff)|0x66000000:0xa25cce9c);
   }
   float wide=clamp(22*scale,1,4.8f);
   if(region.amplitudes!=null&&scale>.015f)curvedRoads(c,region,x,z,scale,cx,cy,r,wide);
   else{
    roads(c,x,z,scale,cx,cy,span,-50000,50000,-50000,50000,1250,scale>.015f?wide:.6f,scale>.015f?0xff89acc4:0x375ca1b9);
    if(scale<.03f)roads(c,x,z,scale,cx,cy,span,-50000,50000,-50000,50000,5000,.8f,0x865a9ba5);
   }
   // Ring expressway at 43.75 km in all four directions.
   for(int i=-1;i<=1;i+=2){
    float off=i*43750;
    stroke(c,cx+(off-x)*scale,cy+(z+43750)*scale,cx+(off-x)*scale,cy+(z-43750)*scale,wide+.3f,0xfff0a752);
    stroke(c,cx+(-43750-x)*scale,cy+(z-off)*scale,cx+(43750-x)*scale,cy+(z-off)*scale,wide+.3f,0xfff0a752);
   }
   if(scale>.016f){
    for(int X=-50000;X<=45000;X+=5000){
     if(X+1250<x-r||X>x+r)continue;
     for(int Z=-50000;Z<=45000;Z+=5000){
      if(Z+1250<z-r||Z>z+r||region.data[25+(X+50000)/5000*20+(Z+50000)/5000]==0)continue;
      float sx=cx+(X-x)*scale,sy=cy+(z-Z)*scale,h=125*scale;
      path.rewind();path.moveTo(sx,sy-2*h);path.lineTo(sx+8*h,sy-2*h);
      path.arcTo(sx+7*h,sy-4*h,sx+9*h,sy-2*h,90,-180,false);
      path.lineTo(sx+2*h,sy-4*h);path.arcTo(sx+h,sy-6*h,sx+3*h,sy-4*h,90,180,false);
      path.lineTo(sx+8*h,sy-6*h);path.arcTo(sx+7*h,sy-8*h,sx+9*h,sy-6*h,90,-180,false);
      path.lineTo(sx,sy-8*h);p.setColor(0xffc89e77);p.setStrokeWidth(wide);p.setStyle(Paint.Style.STROKE);c.drawPath(path,p);
     }
    }
   }
   if(routeCount>1&&region.rx==rx&&region.rz==rz){
    path.rewind();
    path.moveTo(cx+(mapX-x)*scale,cy+(z-mapZ)*scale);
    for(int j=1;j<routeCount;j++){
     if(region.amplitudes!=null&&scale>.015f){
      boolean ns=Math.abs(routeX[j]-routeX[j-1])<18;
      float lane=ns?routeX[j]:routeZ[j],start=ns?routeZ[j-1]:routeX[j-1],end=ns?routeZ[j]:routeX[j];
      float dir=start<end?1:-1,center=dir*(ns?z:x);
      float limit=Math.min(end*dir,center+r+85);
      for(float v=Math.max(start*dir+50,center-r-85);v<limit;v+=50){
       float a=v*dir,b=lane+curveOffset(region.amplitude(ns,lane,a),curveT(a));
       path.lineTo(cx+((ns?b:a)-x)*scale,cy+(z-(ns?a:b))*scale);
      }
     }
     path.lineTo(cx+(routeX[j]-x)*scale,cy+(z-routeZ[j])*scale);
    }
    p.setStyle(Paint.Style.STROKE);p.setStrokeJoin(Paint.Join.ROUND);p.setColor(0xc5091527);p.setStrokeWidth(large?4.3f:6.4f);c.drawPath(path,p);
    p.setColor(gold);p.setStrokeWidth(large?2.05f:3.35f);c.drawPath(path,p);
   }
  }
  boolean touring(){return s[40]>0;}
  int maxCars(){return (touring()?TRIP_LIMIT:LIMIT)[trafficMode()];}
  void tripMap(Canvas c){
   float cx=75,cy=58,scale=.158f;
   clip.rewind();clip.addRoundRect(16,14,134,110,11,11,Path.Direction.CW);
   c.save();c.clipPath(clip);c.drawColor(0xf30b1725);
   for(int i=-4;i<=4;i++){
    stroke(c,cx+i*18,14,cx+i*18,110,.65f,slate);
    stroke(c,16,cy+i*18,134,cy+i*18,.65f,slate);
   }
   c.save();c.translate(cx,cy);c.scale(scale,scale);c.translate(-s[21],s[22]);
   p.setStyle(Paint.Style.STROKE);p.setStrokeJoin(Paint.Join.ROUND);
   p.setColor(0xff224b61);p.setStrokeWidth(8/scale);c.drawPath(tripPath,p);
   p.setColor(gold);p.setStrokeWidth(2/scale);c.drawPath(tripPath,p);c.restore();
   arrow(c,cx,cy,(float)Math.toDegrees(s[23]),8);
   text(c,"N",122,29,10,white,true,true);
   rect(c,16,90,118,20,ink,0);
   text(c,"© OpenStreetMap contributors",75,103,7.4f,gray,false,true);
   c.restore();
  }
  // Past the edge of the city's sheet there is nothing to draw: a grid of 500 m
  // squares shows the movement, a gold mark and the distance show the way back.
  String beyond(Canvas c,float k){
   RealMap.Sheet on=paper.drive;if(on==null)return null;
   float x=s[21],z=s[22],wide=RealMap.WIDE;
   float dx=clamp(x,on.x0*wide,on.x1*wide)-x,dz=clamp(z,on.z0*wide,on.z1*wide)-z;
   if(dx==0&&dz==0)return null;
   float step=500*k;
   for(float a=75-(x%500+500)%500*k-2*step;a<134;a+=step)stroke(c,a,14,a,110,.6f,0x55607890);
   for(float b=62+(z%500+500)%500*k-2*step;b<110;b+=step)stroke(c,16,b,134,b,.6f,0x55607890);
   float fit=Math.max(Math.abs(dx)/44,Math.abs(dz)/26),mx=75+dx/fit,my=62-dz/fit;
   arrow(c,mx,my,(float)Math.toDegrees(Math.atan2(dx,dz)),5.5f);circle(c,mx,my,2,gold);
   return "回"+on.name+"  "+distance((float)Math.hypot(dx,dz)/wide);
  }
  void miniMap(Canvas c){
   if(touring()){tripMap(c);return;}
   if(real()){
    paper.load(Math.max(0,townNow),true);RectF on=new RectF(16,14,134,110);
    clip.rewind();clip.addRoundRect(on,11,11,Path.Direction.CW);c.save();c.clipPath(clip);
    float near=clamp(.12f-Math.abs(s[2])*.00035f,.06f,.12f);
    c.drawColor(0xff101a29);paper.draw(c,on,s[21],s[22],near);
    guideOn(c,near);String under=beyond(c,near);
    circle(c,75,62,12,0x64152732);arrow(c,75,62,(float)Math.toDegrees(s[23]),8.5f);
    circle(c,122,26,8,dark);text(c,"N",122,29,9,white,true,true);
    rect(c,16,93,118,17,0xc4071124,0);text(c,under==null?zone():under,22,105,9.5f,under==null?white:gold,false,false);text(c,"© OSM",105,105,7.5f,gray,false,false);
    c.restore();p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(.7f);p.setColor(0x88b9c9dc);c.drawPath(clip,p);return;
   }
   final float cx=75,cy=62;
   float scale=clamp(.13f-Math.abs(s[2])*.000145f,.057f,.125f);
   clip.rewind();clip.addRoundRect(16,14,134,110,11,11,Path.Direction.CW);
   c.save();c.clipPath(clip);c.drawColor(0xff0a1121);
   drawNetwork(c,current,mapX,mapZ,scale,cx,cy,65,false);
   // Use the adjoining region's roads on the far side of each seam.
   float rim=50000-65/scale;
   float dxMap=Math.abs(mapX)>rim?-Math.copySign(100000f,mapX):0;
   float dzMap=Math.abs(mapZ)>rim?-Math.copySign(100000f,mapZ):0;
   long nearX=rx+(dxMap<0?1:-1),nearZ=rz+(dzMap<0?1:-1);
   if(dxMap!=0)drawNetwork(c,layoutFor(nearX,rz),mapX+dxMap,mapZ,scale,cx,cy,65,false);
   if(dzMap!=0)drawNetwork(c,layoutFor(rx,nearZ),mapX,mapZ+dzMap,scale,cx,cy,65,false);
   if(dxMap*dzMap!=0)drawNetwork(c,layoutFor(nearX,nearZ),mapX+dxMap,mapZ+dzMap,scale,cx,cy,65,false);
   if(navigating){
    float dx=(destX-mapX)*scale,dy=(mapZ-destZ)*scale;
    float fit=Math.max(1,Math.max(Math.abs(dx)/51,Math.abs(dy)/40));
    circle(c,cx+dx/fit,cy+dy/fit,4,gold);ring(c,cx+dx/fit,cy+dy/fit,6.5f,gold,1.2f);
   }
   circle(c,cx,cy,12,0x64152732);arrow(c,cx,cy,heading,8.5f);
   circle(c,122,26,8,dark);text(c,"N",122,29,9,white,true,true);
   rect(c,16,91,118,19,0xc4071124,0);
   text(c,s[30]>0?"環線巡航":current.zone(mapX,mapZ),23,104,10,s[30]>0?gold:white,false,false);text(c,"地圖",104,104,10,cyan,false,false);
   c.restore();p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(.7f);p.setColor(0x88b9c9dc);c.drawPath(clip,p);
  }
  void openMap(){
   if(real()){fromDrive=!paused;openNation();return;}
   fromDrive=!paused;hold();map=true;showStats=false;consumed=true;
   mx=mz=0;zoom=1;downX=-1;
   atlasX=rx;atlasZ=rz;atlas=current;
   if(navigating){selectX=destX;selectZ=destZ;selected=pinned;}
   else{selectX=atlas.siteX[selected<0?0:selected];selectZ=atlas.siteZ[selected<0?0:selected];if(selected<0)selected=0;}
  }
  void closeMap(boolean resume){
   map=false;consumed=true;buttons=0;steering=0;
   if(resume||fromDrive){intro=false;paused=false;}
   fromDrive=false;
  }
  void chooseSite(int i){
   selectX=atlas.siteX[i];selectZ=atlas.siteZ[i];selected=i;
   if(zoom>1.05f){mx=selectX;mz=selectZ;boundMap();}
  }
  String place(int site){return site<0?"自選路口":SITES[site];}
  void boundMap(){
   float extent=50000*(1-1/zoom);
   mx=clamp(mx,-extent,extent);mz=clamp(mz,-extent,extent);
  }
  void mapZoom(float ratio,float x,float y){
   float before=zoom;zoom=clamp(zoom*ratio,1,128);
   float v=100000/mapSize*(1/before-1/zoom);
   mx+=(x-mapL-mapSize/2)*v;mz-=(y-mapT-mapSize/2)*v;boundMap();
  }
  void layoutMap(){
   mapSize=Math.min(H-68,Math.min(W-335,420));
   panelW=Math.min(W-mapSize-52,377);
   mapL=(W-panelW-mapSize-14)*.5f;mapT=(H-mapSize-38)*.5f;sidebar=mapL+mapSize+14;
  }
  boolean localRegion(){return atlasX==rx&&atlasZ==rz;}
  void browse(long x,long z){
   atlasX=x;atlasZ=z;zoom=1;mx=mz=0;atlas=localRegion()?current:layoutFor(x,z);
   chooseSite(selected<0?0:selected);
  }
  void travel(boolean border){
   // The switchback starts 52 m east of the crossing. Positive 50 km
   // belongs to the next region, so keep custom pins just inside the edge.
   float tx=border?2:Math.min(49996,selectX+(selected==5?52:0));
   float tz=border?49800:Math.min(49996,selectZ);
   int wx=Math.round((tx+50000)/4),wz=Math.round((tz+50000)/4);
   hold();map=false;fromDrive=false;intro=false;consumed=true;navigating=false;
   synchronized(command){
    targetRegionX=atlasX;targetRegionZ=atlasZ;
    command.set(0x40000000|(wx<<15)|wz);
    paused=!border;
   }
   if(border)message("北界試駕  ·  直行 200 m 進入下一區");
   else message(selected==7?"環線巡航已就緒，點繼續出發":"已傳送至"+place(selected)+"，點繼續出發");
  }
  void worldMap(Canvas c){
   layoutMap();boolean here=localRegion();
   if(here)route(selectX,selectZ);else routeCount=0;
   c.drawColor(0xeb060d19);
   float scale=mapSize*zoom/100000,cx=mapL+mapSize*.5f,cy=mapT+mapSize*.5f;
   clip.rewind();clip.addRoundRect(mapL,mapT,mapL+mapSize,mapT+mapSize,12,12,Path.Direction.CW);
   c.save();c.clipPath(clip);
   drawNetwork(c,atlas,mx,mz,scale,cx,cy,mapSize*.5f,true);
   for(int j=0;j<SITES.length;j++){
    float x=cx+(atlas.siteX[j]-mx)*scale,z=cy+(mz-atlas.siteZ[j])*scale;
    circle(c,x,z,8.5f,dark);ring(c,x,z,8,j==selected?gold:0xaacfe7ff,1.2f);
    text(c,Integer.toString(j+1),x,z+3.4f,10,j==selected?gold:white,true,true);
   }
   float dx=cx+(selectX-mx)*scale,dz=cy+(mz-selectZ)*scale;
   if(selected<0)circle(c,dx,dz,5,gold);
   ring(c,dx,dz,11.5f,gold,1.55f);
   float px=cx+(mapX-mx)*scale,pz=cy+(mz-mapZ)*scale;
   if(here){circle(c,px,pz,10,0xc20b182a);arrow(c,px,pz,heading,8);}
   c.restore();
   float cell=(mapSize+5)/5;
   for(int i=0;i<5;i++)key(c,ATLAS[i],mapL+i*cell,mapT+mapSize+6,cell-5,32,slate,i==4?gold:white);
   float x=sidebar,y=H*.5f-162,w=panelW,half=(w-8)*.5f;
   type(c,"無界圖冊",x,y+24,22,white,strong,Paint.Align.LEFT);
   text(c,regionLabel(atlasX,atlasZ),x+102,y+22,12,here?cyan:gold,false,false);
   key(c,"返回",x+w-62,y-1,62,32,slate,white);
   text(c,"每區 100 × 100 km  ·  地圖下方換區，點圖選路口",x,y+46,11,gray,false,false);
   for(int i=0;i<SITES.length;i++){
    boolean active=i==selected;
    float lx=x+(i%2)*(half+8),ly=y+58+(i/2)*34;
    rect(c,lx,ly,half,29,active?gold:slate,7);
    text(c,"0"+(i+1),lx+10,ly+19,11,active?ink:cyan,true,false);
    text(c,SITES[i],lx+35,ly+19,12,active?ink:white,false,false);
    for(int t=0;t<4;t++){
     float sx=lx+half-31+t*7;
     if(album.has(t*8+i))circle(c,sx,ly+14,2.6f,active?dark:cyan);
     else ring(c,sx,ly+14,2,active?0x60000000:0x60ffffff,.9f);
    }
   }
   float bar=y+196;
   type(c,place(selected),x,bar+15,14,gold,strong,Paint.Align.LEFT);
   text(c,here?"約 "+distance(routeMeters):"跨區傳送",x+88,bar+14,11,white,false,false);
   String coord=f("X %+.2f    Z %+.2f km",selectX/1000,selectZ/1000);
   text(c,selected==7?"快速傳送開啟 350 km 環線巡航":coord,x,bar+34,11,gray,false,false);
   key(c,"北界試駕",x+w-111,bar,111,37,0xff29425b,cyan);
   key(c,"–",x,y+240,36,33,slate,white);
   key(c,"＋",x+42,y+240,36,33,slate,white);
   float zoomW=(w-90)*.5f;
   key(c,"定位車輛",x+84,y+240,zoomW,33,slate,white);
   key(c,navigating?"結束導航":"全圖",x+90+zoomW,y+240,zoomW,33,slate,navigating?gold:white);
   key(c,here?"導航出發":"回所在區",x,y+281,half,41,here?cyan:slate,here?dark:white);
   key(c,here?"快速傳送":"跨區傳送",x+half+8,y+281,half,41,here?0xff30435e:cyan,here?white:dark);
  }
  void mapInput(MotionEvent ev,float x,float y){
   int action=ev.getActionMasked();
   if(action==MotionEvent.ACTION_DOWN){
    layoutMap();dragged=false;downX=-1;pinch=0;
    if(x>=mapL&&x<=mapL+mapSize&&y>=mapT&&y<=mapT+mapSize){
     lastX=downX=x;lastY=downY=y;return;
    }
    if(x>=mapL&&x<=mapL+mapSize&&y>=mapT+mapSize+4&&y<=mapT+mapSize+39){
     int direction=(int)((x-mapL)*5/(mapSize+5));
     if(direction==4)browse(0,0);
     else browse(atlasX+(direction==0?-1:direction==3?1:0),atlasZ+(direction==1?1:direction==2?-1:0));
     return;
    }
    float u=x-sidebar,v=y-H*.5f+162,w=panelW;
    if(u<0||u>w)return;
    if(v>=-1&&v<32&&u>=w-62)closeMap(false);
    else if(v>=58&&v<191)chooseSite((int)((v-58)/34)*2+(u>w/2?1:0));
    else if(v>=196&&v<=233&&u>=w-111)travel(true);
    else if(v>=240&&v<274){
     if(u<81)mapZoom(u<39?.5f:2,mapL+mapSize*.5f,mapT+mapSize*.5f);
     else if(u<87+(w-90)*.5f){browse(rx,rz);mx=mapX;mz=mapZ;zoom=64;boundMap();}
     else if(navigating)navigating=false;
     else{zoom=1;mx=mz=0;}
    }else if(v>=281&&v<323){
     if(u<w/2){
      if(!localRegion()){browse(rx,rz);return;}
      navigating=true;destX=selectX;destZ=selectZ;pinned=selected;
      closeMap(true);
     }else travel(false);
    }
    return;
   }
   if(downX<0)return;
   if(action==MotionEvent.ACTION_CANCEL){
    spinning=false;downX=-1;return;}
   if(action==MotionEvent.ACTION_POINTER_UP){
    int rem=ev.getActionIndex()==0?1:0;
    lastX=(ev.getX(rem)-offsetX)/k;lastY=(ev.getY(rem)-offsetY)/k;
    dragged=true;pinch=0;return;
   }
   float m=100000/zoom/mapSize;
   if(ev.getPointerCount()>1){
    float bx=(ev.getX(1)-offsetX)/k,by=(ev.getY(1)-offsetY)/k;
    float d=(float)Math.hypot(bx-x,by-y);
    if(pinch>1&&d>1)mapZoom(d/pinch,(x+bx)/2,(y+by)/2);
    dragged=true;pinch=d;return;
   }
   if(action==MotionEvent.ACTION_MOVE){
    if(!dragged&&d2(x-downX,y-downY)<16)return;
    dragged=true;mx-=(x-lastX)*m;mz+=(y-lastY)*m;lastX=x;lastY=y;boundMap();
   }else if(action==MotionEvent.ACTION_UP&&!dragged){
    float qx=mx+(x-mapL-mapSize*.5f)*m,qz=mz-(y-mapT-mapSize*.5f)*m;
    float best=144*m*m;int index=-1;
    for(int i=0;i<SITES.length;i++){
     float d=d2(qx-atlas.siteX[i],qz-atlas.siteZ[i]);
     if(d<best){best=d;index=i;}
    }
    if(index>=0)chooseSite(index);
    else{
     float grid=atlas.cityAt(qx,qz)<0?1250:250;
     selectX=clamp(roundGrid(qx,grid),-50000,50000);selectZ=clamp(roundGrid(qz,grid),-50000,50000);selected=-1;
    }
   }
  }
  int trafficMode(){return (int)clamp(s[31],0,3);}
  void endGarage(boolean accept){
   if(accept){
    drivingCar=garage.selected;
    getSharedPreferences("drive",0).edit().putInt("car",drivingCar).apply();
    if(s[8]!=0)command.set(1);
    else if(touring()&&s[41]>0)command.set(35);
    intro=false;paused=false;message(Garage.NAME[drivingCar]+"   ·   "+Garage.TOP[drivingCar]+" km/h");
   }
   shownCar=drivingCar;garageOpen=false;tuning.open=false;keepWallet();consumed=true;
  }
  void timeBadge(Canvas c,boolean waiting){
   int minute=(int)(Math.max(0,s[34])*60+.0001f)%1440;
   if(minute!=lastMinute){
    clockValue=f("%02d:%02d",minute/60,minute%60);lastMinute=minute;
   }
   period=PERIOD[(int)clamp(s[38],0,7)];
   float x=W-251;
   int tint=s[35]>0?cyan:gold;
   rect(c,x,14,91,36,glass,9);
   circle(c,x+13,26,3,tint);
   type(c,clockValue,x+47,30,15,white,strong,Paint.Align.CENTER);
   text(c,period+(s[35]>0?"  ·  自動":"  ·  固定"),x+45.5f,44,10,tint,false,true);
  }
  void openClock(){
   fromDrive=!paused&&s[8]==0;hold();clockOpen=true;consumed=true;
  }
  void closeClock(){
   clockOpen=false;consumed=true;
   if(fromDrive)paused=false;
   fromDrive=false;
  }
  void clockPicker(Canvas c){
   c.drawColor(0x85020a15);
   c.save();c.translate(W/2-260,H/2-158);
   rect(c,0,0,520,316,0xf9081526,16);
   type(c,"世界時間",18,33,21,white,strong,Paint.Align.LEFT);
   text(c,clockValue+"   /   "+period,123,32,13,cyan,false,false);
   key(c,"返回",428,11,74,32,slate,white);
   for(int i=0;i<24;i++){
    byte col=(byte)(i%6);int row=i/6;
    float x=18+col*81,y=54+row*46;
    boolean current=i==lastMinute/60;
    boolean special=!HIGHLIGHT[i].isEmpty();
    int accent=(i==8||i==17)?gold:(i==6||i==18)?0xffff9b70:cyan;
    rect(c,x,y,74,41,current?cyan:special?0xff243e54:slate,7);
    String hour=(i<10?"0":"")+i+":00";
    type(c,hour,x+37,y+(special?17:25),14,current?ink:white,strong,Paint.Align.CENTER);
    if(special)text(c,HIGHLIGHT[i],x+37,y+32,10,current?dark:accent,false,true);
   }
   text(c,"選擇整點會固定光線與車流時段，號誌仍會切換。",18,257,11,gray,false,false);
   key(c,s[35]>0?"自動循環中":"恢復自動循環",18,269,228,36,s[35]>0?cyan:slate,s[35]>0?dark:cyan);
   text(c,"自動模式每 1 小時過一天",263,292,12,white,false,false);
   c.restore();
  }
  void pickHour(float x,float y){
   x-=W/2-260;y-=H/2-158;
   if(x<0||x>520||y<0||y>316||(x>=420&&y<48)){closeClock();return;}
   if(x>=18&&x<=246&&y>=266&&y<=308){
    command.set(9);closeClock();message("自動時間  ·  1 小時循環一天");return;
   }
   if(x<18||x>=502||y<54||y>=233)return;
   int index=(int)((y-54)/46)*6+(int)((x-18)/81);
   command.set(10+index);closeClock();
   message("固定時間  ·  "+(index<10?"0":"")+index+":00");
  }
  boolean pickingStop;
  void destinations(Canvas c){
   c.drawColor(0x93040810);
   c.save();c.translate(W/2-223,H/2-150);
   rect(c,0,0,446,304,0xf3091423,16);
   text(c,"城鄉選景",21,36,21,white,true,false);
   key(c,"返回",356,12,72,35,slate,cyan);
   text(c,"選擇出發地，時間將自動流動。保留目前車款、天氣和車流設定。",21,60,11,gray,false,false);
   for(int i=0;i<STOPS.length;i++){
    float x=18+(i%2)*209,y=76+(i/2)*58;
    int accent=i<2?cyan:gold;
    rect(c,x,y,201,50,i<2?0xff103946:0xff393028,10);
    rect(c,x+9,y+11,3,28,accent,1.5f);
    text(c,STOPS[i],x+22,y+31,15,white,true,false);
    type(c,STOP_TIME[i],x+187,y+30,13,accent,bold,Paint.Align.RIGHT);
   }
   rect(c,18,250,410,42,0xff4a1f1a,10);rect(c,27,259,3,24,gold,1.5f);
   text(c,"全國地圖  ·  點哪裡就去哪裡",40,276,15,white,true,false);
   type(c,"打開  ›",416,275,11.5f,gold,face,Paint.Align.RIGHT);
   c.restore();
  }
  void pickStop(float x,float y){
   x-=W/2-223;y-=H/2-150;
   if(y<55||y>304||x<0||x>446){pickingStop=false;return;}
   if(y>=250){pickingStop=false;openCountry();return;}
   for(int i=0;i<STOPS.length;i++){
    float dx=x-18-(i%2)*209,dy=y-76-(i/2)*58;
    if(dx<0||dx>201||dy<0||dy>50)continue;
    pickingStop=intro=navigating=fromDrive=false;
    buttons=0;steering=0;hintEnd=0;camera=3;
    command.set(DESTINATION+i);paused=false;
    message(STOPS[i]+"    ·    "+STOP_TIME[i]+"    /    自由駕駛");
    return;
   }
  }
  // The start and pause screen: one large button, four pages of at most eight
  // tiles. Every tile names one thing and, on the right, how it stands.
  final String[] TAB={"玩法","車輛","設定","紀錄"};
  static final int T_EVENTS=0,T_WAR=1,T_PLACES=2,T_ROUTE=3,T_TIMED=4,T_SPRINT=5,T_ATLAS=6,T_PHOTO=7,T_GARAGE=8,T_TUNE=9,T_HARM=10,T_STEER=11,T_FLOW=12,T_GHOST=13,T_VOICE=14,T_ENGINE=15,
   T_SKY=16,T_HOUR=17,T_RATE=18,T_SHARP=19,T_RAYS=20,T_KEYS=21,T_DIARY=22,T_VIEWS=23,T_LOG=24,T_POWER=25,T_TEST_A=26,T_TEST_B=27,T_CALM=28;
  final int[][] PAGE={{T_EVENTS,T_WAR,T_PLACES,T_ROUTE,T_TIMED,T_SPRINT,T_ATLAS,T_PHOTO},{T_GARAGE,T_TUNE,T_HARM,T_STEER,T_FLOW,T_GHOST,T_ENGINE,T_VOICE},{T_SKY,T_HOUR,T_RATE,T_SHARP,T_RAYS,T_KEYS,T_CALM},{T_DIARY,T_VIEWS,T_LOG,T_POWER,T_TEST_A,T_TEST_B}};
  int tab=0;
  int openDailies(){int left=0;for(int i=0;i<3;i++)if(events.daily(i))left++;return left;}
  void tile(Canvas c,int id,float x,float y){
   String name="",now=null;int tint=cyan;
   switch(id){
    case T_EVENTS:name="賽事";if(openDailies()>0)now="今日 "+openDailies();tint=gold;break;
    case T_WAR:name="戰鬥模式";now=armed?"開":"關";tint=armed?0xffff8a7a:gray;break;
    case T_PLACES:name="去哪裡";break;
    case T_ROUTE:name=touring()?"更換路線":"線上路線";break;
    case T_TIMED:name="區間計時";break;
    case T_SPRINT:name="400 m 衝刺";break;
    case T_ATLAS:name=touring()?"從頭出發":"全國地圖";tint=gold;break;
    case T_PHOTO:name="拍照";break;
    case T_GARAGE:name="車庫";break;
    case T_TUNE:name="改裝";break;
    case T_HARM:name="車輛損傷";now=fragile?"開":"關";tint=fragile?cyan:gray;break;
    case T_STEER:name="轉向";now=freeDrive?"自由":"自動";break;
    case T_FLOW:{int m=trafficMode();name="車流";now=TRAFFIC[m]+" "+maxCars();tint=m==3?gold:cyan;break;}
    case T_GHOST:name="其他車";now=ghost==0?"撞得到":ghost==1?"可穿過":"不出現";tint=ghost>0?gold:cyan;break;
    case T_ENGINE:name="引擎聲";now=soundOn?"開":"關";tint=soundOn?cyan:gray;break;
    case T_VOICE:name="副駕說話";now=coDriver?"開":"關";tint=coDriver?cyan:gray;break;
    case T_SKY:name="天氣";now=WEATHER[(int)clamp(s[25],0,3)];break;
    case T_HOUR:name="時間";now=clockValue;tint=s[35]>0?cyan:gold;break;
    case T_RATE:name="幀率上限";now=capIndex==0?"不限":Integer.toString(CAPS[capIndex]);break;
    case T_CALM:name="自駕省電";now=calm?"開":"關";tint=calm?cyan:gray;break;
    case T_SHARP:{name="畫質";String q=quality();now=q.substring(q.indexOf('·')+1).trim();break;}
    case T_RAYS:name="光追";now=s[10]>0?s[9]>1?"全開":s[9]>0?"反射":"關":"不支援";tint=s[10]>0&&s[9]>0?cyan:gray;break;
    case T_KEYS:name="按鍵配置";now=pads.moved()?"自訂":null;break;
    case T_DIARY:name="行車日記";break;
    case T_VIEWS:name="風景";now=album.count()+"/32";break;
    case T_LOG:name="效能紀錄";now=reports.kept()+" 筆";break;
    case T_POWER:name="測功耗";now="5 分鐘";tint=gray;break;
    case T_TEST_A:name="效能基準";break;
    case T_TEST_B:name="實景測試";break;
   }
   pane(c,x,y,128,36);
   type(c,name,x+11,y+22.5f,13,white,strong,Paint.Align.LEFT);
   type(c,now==null?"›":now,x+118,y+22.5f,now==null?15:11.5f,now==null?gray:tint,now==null?face:strong,Paint.Align.RIGHT);
  }
  void menu(Canvas c){
   boolean end=s[8]!=0,two=touring()||inEvent()||s[7]<=0;
   glassShown=true;
   c.save();c.translate(26,H/2-169);
   rect(c,0,0,298,338,0x66091423,17); // Thin: the renderer frosts and bends what lies behind.
   String title=touring()?(s[41]>0?"已抵達終點":"道路巡遊"):end?(s[8]>0?"空域已肅清":"車輛受損"):intro?"夜弦飛馳":"已暫停";
   type(c,title,17,40,27,white,strong,Paint.Align.LEFT);
   type(c,Board.cash(wallet.money),281,38,15,gold,strong,Paint.Align.RIGHT);
   String sub=touring()?activeLabel+"   ·   "+distance(s[40]):end?"擊落 "+(int)s[6]+" / 10   ·   "+distance(s[5]):
     Garage.NAME[drivingCar]+(intro?bestChain>0?"   ·   最高連擊 "+score(bestChain):"":"   ·   "+(s[30]>0?"環線巡航":zone())+"   ·   "+distance(s[5]));
   text(c,sub,18,63,11.5f,gray,false,false);
   key(c,touring()&&s[41]>0?"再跑一次":end?"再次挑戰":intro?"出發":"繼續",17,76,two?128:264,42,cyan,dark);
   if(two)key(c,touring()?"返回無界":inEvent()?"放棄賽事":"自由兜風",153,76,128,42,slate,white);
   for(int i=0;i<4;i++){
    type(c,TAB[i],17+33+66*i,147,13.5f,i==tab?white:gray,i==tab?strong:face,Paint.Align.CENTER);
    if(i==tab)rect(c,17+18+66*i,155,30,2.5f,cyan,1.2f);
    if(i==0&&s[7]>0&&!inEvent()&&!touring()&&openDailies()>0)circle(c,17+52,136,3,red);
   }
   rect(c,17,157.5f,264,1,0x334f6a86,0);
   for(int i=0;i<PAGE[tab].length;i++)tile(c,PAGE[tab][i],17+136*(i&1),170+40*(i>>1));
   c.restore();
   if(update!=null&&update.state!=Update.NONE)key(c,update.line(),336,H/2-169,190,40,update.state==Update.READY?cyan:slate,update.state==Update.READY?dark:white);
  }
  // Tells the renderer where the pane is, only when that changes.
  boolean glassShown;float glassLeft,glassTall;
  void tellGlass(){
   float left=0,tall=0;
   if(glassShown&&getWidth()>0){left=(offsetX+26*k)/getWidth();tall=338*k/getHeight();}
   if(left!=glassLeft||tall!=glassTall){glassLeft=left;glassTall=tall;glass(left,tall);}
  }
  // A small pane on the big one: faint fill, bright upper rim.
  void pane(Canvas c,float x,float y,float w,float h){
   rect(c,x,y,w,h,0x24ffffff,11);
   p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(.8f);
   p.setShader(new android.graphics.LinearGradient(x,y,x,y+h,0x80ffffff,0x14ffffff,android.graphics.Shader.TileMode.CLAMP));
   p.setColor(0xffffffff);c.drawRoundRect(x+.4f,y+.4f,x+w-.4f,y+h-.4f,11,11,p);
   p.setShader(null);p.setStyle(Paint.Style.FILL);
  }
  long today(){return java.time.LocalDate.now().toEpochDay();}
  void keep(String name,boolean on){getSharedPreferences("drive",0).edit().putBoolean(name,on).apply();}
  void press(int id){
   switch(id){
    case T_EVENTS:
     if(touring())message("先返回無界");else if(inEvent())message("先結束這場賽事");
     else{if(s[7]<=0)command.set(2);hold();events.show(today());consumed=true;}return;
    case T_WAR:
     if(inEvent())message("先結束這場賽事");
     else{armed=!armed;if(s[7]<=0)command.set(2);message(armed?"武器上膛  ·  機槍連射，火箭會炸飛一片":"武器收起來了");}return;
    case T_PLACES:hold();pickingStop=true;return;
    case T_ROUTE:RouteDialog.show(Main.this,Main.this::startTrip);return;
    case T_TIMED:hold();pickingStage=true;return;
    case T_SPRINT:startSprint(0);return;
    case T_ATLAS:if(touring()){command.set(35);paused=false;}else if(s[8]==0){if(real())openMap();else openCountry();}return;
    case T_PHOTO:openPhoto();return;
    case T_GARAGE:openGarage();return;
    case T_TUNE:openGarage();tuning.open=true;return;
    case T_HARM:fragile=!fragile;keep("fragile",fragile);message(fragile?"會撞壞  ·  凹陷、冒煙、沒力，進車庫就修好":"怎麼撞都不會壞");return;
    case T_STEER:freeDrive=!freeDrive;keep("steerFree",freeDrive);
     message(freeDrive?"完全自己打方向，路口不會自動轉":"自動沿著路開  ·  路口前鬆開加速、按住方向半秒才會轉彎");return;
    case T_FLOW:command.set(8);message("點按切換  ·  稀疏 / 一般 / 密集 / 塞車");return;
    case T_GHOST:ghost=(ghost+1)%3;getSharedPreferences("drive",0).edit().putInt("ghost",ghost).apply();
     message(ghost==0?"路上的車撞得到":ghost==1?"直接從車子中間穿過去，不會撞、不減速":"整條路都是你的");return;
    case T_ENGINE:soundOn=!soundOn;keep("sound",soundOn);return;
    case T_VOICE:coDriver=!coDriver;keep("coDriver",coDriver);remarkEnd=0;message(coDriver?"副駕上車了，偶爾說一句":"副駕先不說話");return;
    case T_SKY:command.set(7);return;
    case T_HOUR:openClock();return;
    case T_CALM:calm=!calm;keep("calm",calm);message(calm?"自動駕駛時限 30～40 幀，比較不燙":"自動駕駛時不限幀率");return;
    case T_RATE:capIndex=(capIndex+1)%CAPS.length;getSharedPreferences("drive",0).edit().putInt("fpsCap",capIndex).apply();
     message(capIndex==0?"不限幀率，最耗電、最容易發熱":capIndex==1?"60 FPS，建議設定":"僅調整幀率上限，畫質與光追維持原設定");return;
    case T_SHARP:qualityIndex=(sceneSize()+1)%RENDER_HEIGHTS.length;eased=0;easing=false;keep("easing",false);keepSize();
     getSharedPreferences("drive",0).edit().putInt("quality",qualityIndex).apply();
     message(qualityIndex==0?"原生解析度，最清晰、最吃效能":qualityIndex==3?"最順、最省電，遠處會比較糊":"場景以較低解析度算圖再放大，介面維持原生");return;
    case T_RAYS:if(s[10]>0)command.set(4);else message("裝置或驅動程式未提供所需的 Vulkan 光追擴充功能");return;
    case T_KEYS:arranging=consumed=true;return;
    case T_DIARY:hold();remember();diary.show();consumed=true;return;
    case T_VIEWS:hold();album.open((int)s[SHOT_PERIOD]);albumOpen=consumed=true;return;
    case T_LOG:hold();reports.menu(Main.this);return;
    case T_POWER:startPowerTest();return;
    case T_TEST_A:case T_TEST_B:
     referenceTest=id==T_TEST_A;camera=0;buttons=0;steering=0;command.set(5);navigating=false;intro=false;paused=false;noticeEnd=0;
   }
  }
  void menuInput(float x,float y){
   if(update!=null&&update.state!=Update.NONE&&x>=334&&x<=528&&y>=H/2-171&&y<=H/2-127){update.press();return;}
   x-=26;y-=H/2-169;
   if(x<13||x>285||y<0||y>338)return;
   if(y>=74&&y<=120){
    if((touring()||inEvent()||s[7]<=0)&&x>=149){
     if(touring()){hold();command.set(34);return;}
     if(inEvent()){leaveEvent();message("已放棄賽事");}
     else{command.set(2);navigating=false;}
    }
    else if(touring()&&s[41]>0)command.set(35);
    else if(s[8]!=0)command.set(1);
    intro=false;paused=false;buttons=0;steering=0;noticeEnd=0;
    hintEnd=SystemClock.elapsedRealtime()+4700;
   }else if(y>=126&&y<=162){tab=(int)clamp((x-17)/66,0,3);invalidate();}
   else if(y>=168){
    int row=(int)((y-168)/40),i=row*2+(x<149?0:1);
    if(row<4&&i<PAGE[tab].length)press(PAGE[tab][i]);
   }
  }
  void startPowerTest(){
   android.content.Intent state=registerReceiver(null,new android.content.IntentFilter(android.content.Intent.ACTION_BATTERY_CHANGED));
   if(state!=null&&state.getIntExtra(android.os.BatteryManager.EXTRA_PLUGGED,0)!=0){
    message("請先拔掉充電線，再測功耗");return;
   }
   powerTest.begin();
   navigating=intro=showStats=false;camera=0;buttons=0;steering=0;noticeEnd=hintEnd=0;
   command.set(POWER_RUN);paused=false;consumed=true;
  }
  void powerResult(Canvas c,String[] r){
   c.drawColor(0x7604101d);c.save();c.translate(W/2-184,H/2-120);
   rect(c,0,0,368,240,ink,16);
   text(c,"自動功耗測試   /   5 分鐘",21,30,13,cyan,true,false);
   text(c,r[0],21,83,41,white,true,false);text(c,r[1],194,83,41,white,true,false);
   text(c,"平均功耗 W（整機）",23,103,12,gray,false,false);text(c,"平均 FPS",196,103,12,gray,false,false);
   stroke(c,22,119,346,119,1,slate);
   text(c,r[2],22,142,12.5f,white,false,false);
   text(c,r[3],22,162,12,gray,false,false);
   text(c,r[4],22,181,11,gold,false,false);
   key(c,"返回主選單",112,192,144,36,cyan,ink);c.restore();
  }
  // Overtaking chain. The renderer keeps the score, the display announces it.
  float bestChain=getSharedPreferences("drive",0).getFloat("bestChain",0);
  int seenPasses,seenEnds;
  long popUntil,settleUntil;
  String popText="",settleText="";
  int popColor,settleColor;
  String score(float v){return String.format(Locale.US,"%,d",Math.round(v));}
  // Angle and points while the car is sideways.
  void driftReadout(Canvas c){
   if(s[DRIFT_SCORE]<=0)return;
   float angle=Math.abs(s[DRIFT_ANGLE]),y=H-96;
   rect(c,W/2-82,y,164,36,glass,10);
   text(c,"甩尾",W/2-70,y+23,13,gold,true,false);
   type(c,Math.round(angle)+"°",W/2+8,y+24,15,white,strong,Paint.Align.CENTER);
   type(c,score(s[DRIFT_SCORE]),W/2+72,y+24,16,gold,strong,Paint.Align.RIGHT);
   rect(c,W/2-70,y+30,140*clamp(angle/50,0,1),2.5f,gold,1);
  }
  // The passenger's line, at the bottom where the hints appear.
  String remark="";long remarkEnd;
  void passenger(Canvas c,boolean driving){
   long now=SystemClock.elapsedRealtime();
   if(driving){
    sight.kmh=Math.abs(s[2]);sight.metres=s[5];sight.light=s[DAYLIGHT];sight.rain=s[RAINING];
    sight.soak=s[SOAK];sight.fill=s[FILL];sight.splash=s[SPLASH];sight.angle=s[DRIFT_ANGLE];
    sight.impacts=(int)s[FAULTS];sight.struck=(int)s[IMPACTS]-(int)s[FAULTS];sight.loose=s[LOOSE]>0;
    sight.x=s[21];sight.z=s[22];sight.rx=rx;sight.rz=rz;sight.hour=s[34];sight.impact=s[IMPACT];sight.passes=(int)s[32];
    sight.clock=System.currentTimeMillis();diary.marks=(int)s[MARKS];
    if(!touring()){
     if(diary.now==null)diary.now=new Trip();
     passenger.trip=diary.now;
     diary.now.sample(sight,sight.clock,lookedAt==0||now-lookedAt>500?0:(now-lookedAt)*.001f,zone());
     if(now-savedAt>120000)remember();
    }
    lookedAt=now;
    if(noticeEnd<now&&hintEnd<now){
     String line=passenger.look(sight,now);
     if(line!=null&&coDriver){remark=line;remarkEnd=now+CoDriver.SHOWN;}
    }
   }
   long left=remarkEnd-now;
   if(!driving||left<=0)return;
   // Slides in and out a little, so it is noticed without jumping.
   float in=clamp((CoDriver.SHOWN-left)/260f,0,1)*clamp(left/260f,0,1),y=H-35+10*(1-in);
   p.setTypeface(Typeface.DEFAULT);p.setTextSize(11.5f);
   float wide=Math.min(330,p.measureText(remark)+58);
   c.saveLayerAlpha(W/2-wide/2-4,y-4,W/2+wide/2+4,y+30,(int)(255*in));
   rect(c,W/2-wide/2,y,wide,25,glass,9);rect(c,W/2-wide/2,y+5,2.5f,15,gold,1);
   text(c,"副駕",W/2-wide/2+10,y+16.5f,10.5f,gold,true,false);
   text(c,remark,W/2-wide/2+40,y+17,11.5f,white,false,false);
   c.restore();
  }
  int seenImpacts=-1,seenHops=-1;
  // The guns are heard and felt; the renderer only counts.
  int seenShots=-1,seenBlasts=-1;boolean broken;
  void feelWar(){
   int shots=(int)s[WAR],blasts=(int)s[WAR+1];
   if(!paused){
    if(seenBlasts>=0&&blasts>seenBlasts)performHapticFeedback(HapticFeedbackConstants.LONG_PRESS);
    boolean down=s[WAR+3]>0;if(down&&!broken)message("車子報廢了  ·  3 秒後修好");broken=down;
   }
   seenShots=shots;seenBlasts=blasts;
  }
  boolean war(){return armed&&s[7]>0&&s[14]==0&&!inEvent()&&!touring()&&s[STAGE]<0&&s[RUN]<=0&&!powerTest.active;}
  void feelImpacts(){
   feelWar();
   int hops=(int)s[HOPS];
   if(seenHops>=0&&hops>seenHops&&!paused)performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP);
   seenHops=hops;
   int now=(int)s[IMPACTS];
   if(seenImpacts>=0&&now>seenImpacts&&!paused)
    performHapticFeedback(s[IMPACT]>7?HapticFeedbackConstants.LONG_PRESS:HapticFeedbackConstants.KEYBOARD_TAP);
   seenImpacts=now;
  }
  long upFlash,downFlash,shiftFlash;
  int seenShifts=-1,seenRefused=-1;
  boolean askedUp;
  boolean gearButtons(){return s[GEAR_MANUAL]>0&&s[7]>0&&s[14]==0&&!powerTest.active&&!showStats;}
  void gearReadout(Canvas c,boolean stopped){
   long now=SystemClock.elapsedRealtime();
   int shifts=(int)(s[GEAR+2]+s[GEAR+3]),refused=(int)s[GEAR_REFUSED];
   if(seenShifts>=0&&shifts!=seenShifts){
    shiftFlash=now+240;
    if(manualGears)performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP);
   }
   if(seenRefused>=0&&refused>seenRefused){
    message(askedUp?"已是最高檔":motor.gear>1?"轉速過高，降不下去":"已是最低檔");
    performHapticFeedback(HapticFeedbackConstants.REJECT);
   }
   seenShifts=shifts;seenRefused=refused;
   boolean manual=s[GEAR_MANUAL]>0,reverse=s[2]<0;
   boolean limit=s[GEAR_LIMIT]>0&&now/70%2==0;
   String name=reverse?"R":stopped&&!manual?"P":(manual?"M":"D")+(int)s[GEAR];
   float grow=clamp((shiftFlash-now)/240f,0,1);
   text(c,name,218,31+grow,14+6*grow,limit?red:grow>0?white:stopped||reverse?gold:cyan,true,true);
  }
  private int cornerPad; // Which of the two a resting finger took first.
  int shownPads(){return 1<<Pads.GAS|1<<Pads.BRAKE|(s[LOOSE]>0?s[MODE]>=2?1<<Pads.RISE|1<<Pads.SINK:1<<Pads.HAND:0)|(war()?1<<Pads.GUN|1<<Pads.ROCKET:0)|(gearButtons()?1<<Pads.UP|1<<Pads.DOWN:0);}
  // Shift buttons answer the touch itself, also while the throttle is held.
  boolean gearTap(float x,float y){
   if(paused||!gearButtons())return false;
   int hit=pads.at(x,y,W,H,1<<Pads.UP|1<<Pads.DOWN,9);if(hit<0||pads.at(x,y,W,H,shownPads(),9)!=hit)return false;
   boolean up=hit==Pads.UP;askedUp=up;
   long until=SystemClock.elapsedRealtime()+130;
   if(up)upFlash=until;else downFlash=until;
   command.compareAndSet(0,up?SHIFT_UP:SHIFT_DOWN);
   return true;
  }
  void watchChain(boolean show){
   int passes=(int)s[CHAIN+3],ends=(int)s[CHAIN+6];
   long now=SystemClock.elapsedRealtime();
   if(show&&passes>seenPasses){
    int grade=(int)clamp(s[CHAIN+4],1,7);
    if(grade==7){
     popText="擊毀   +"+score(s[CHAIN+5]);popColor=gold;popUntil=now+950;seenPasses=passes;grade=0;
    }
    if(grade>0){boolean smash=grade==5;
    if(grade==6){
     popText="撞擊   +"+score(s[CHAIN+5]);popColor=white;popUntil=now+950;
     if(soundOn)effects.crash();
     seenPasses=passes;seenEnds=ends;return;
    }
    if(smash)grade=2;
    boolean drift=grade==4;if(drift)grade=3;
    popText=(smash?"撞飛":drift?"甩尾":grade==3?"極限貼身":grade==2?"貼身超車":"超車")+"   +"+score(s[CHAIN+5]);
    popColor=grade==3?gold:grade==2?cyan:white;popUntil=now+950;
    if(soundOn)effects.pass(grade,(int)s[CHAIN+1]);
    if(grade>1)performHapticFeedback(grade==3?HapticFeedbackConstants.CONFIRM:HapticFeedbackConstants.KEYBOARD_TAP);
    }
   }
   if(show&&ends>seenEnds){
    float settled=s[CHAIN+7];settleUntil=now+1900;
    if(settled<0){
     settleText="撞車  ·  失去 "+score(-settled)+" 分";settleColor=red;popUntil=0;
     if(soundOn)effects.crash();
     performHapticFeedback(HapticFeedbackConstants.REJECT);
    }else{
     boolean record=settled>bestChain;
     // Overtakes and slides pay a little everywhere, not only in events.
     int pay=Math.round(settled*.12f/10)*10;if(!inEvent()&&pay>0){wallet.add(pay);keepWallet();}
     settleText=(record?"新紀錄  ":"入帳  ")+score(settled)+" 分"+(!inEvent()&&pay>0?"   +"+Board.cash(pay):"");settleColor=gold;
     if(soundOn)effects.bank();
     if(record){bestChain=settled;getSharedPreferences("drive",0).edit().putFloat("bestChain",settled).apply();}
    }
   }
   seenPasses=passes;seenEnds=ends;
  }
  void chain(Canvas c){
   long now=SystemClock.elapsedRealtime();
   float y=inEvent()?72:navigating?66:50;
   if(s[CHAIN]>0){
    int times=(int)s[CHAIN+1];
    rect(c,W/2-84,y,168,43,glass,10);
    type(c,"×"+times,W/2-72,y+29,25,times>=5?gold:cyan,bold,Paint.Align.LEFT);
    type(c,score(s[CHAIN]),W/2+74,y+20,17,white,strong,Paint.Align.RIGHT);
    type(c,"最高 "+score(bestChain),W/2+74,y+33,9,gray,face,Paint.Align.RIGHT);
    rect(c,W/2-74,y+37,148,3,slate,1);
    rect(c,W/2-74,y+37,148*clamp(s[CHAIN+2],0,1),3,s[CHAIN+2]<.3f?red:cyan,1);
   }else if(now<settleUntil){
    rect(c,W/2-100,y,200,30,glass,10);
    type(c,settleText,W/2,y+20,14,settleColor,strong,Paint.Align.CENTER);
   }
   if(now<popUntil&&s[CHAIN]>0)type(c,popText,W/2,y+62-6*(popUntil-now)/950f,15,popColor,strong,Paint.Align.CENTER);
  }
  void exitBenchmark(){
   hold();intro=true;navigating=false;showStats=false;command.set(6);
  }
  void report(Canvas c){
   c.drawColor(0x7604101d);c.save();c.translate(W/2-184,H/2-135);
   rect(c,0,0,368,270,ink,16);
   text(c,(referenceTest?"60 SEC   /   A  基準":"60 SEC   /   B  實測"),21,30,13,cyan,true,false);
   type(c,"實測結果",346,30,15,white,strong,Paint.Align.RIGHT);
   text(c,f("%.1f",s[16]),21,83,41,white,true,false);
   text(c,f("%.1f",s[20]),194,83,41,white,true,false);
   text(c,"平均 FPS",23,103,12,gray,false,false);text(c,"1% LOW FPS",196,103,12,gray,false,false);
   stroke(c,22,119,346,119,1,slate);
   text(c,f("P99   %.2f ms      最慢幀   %.2f ms",s[17],s[18]),22,144,13,white,false,false);
   text(c,s[18]>0?f("最低 %.1f FPS",1000f/s[18]):"最低 FPS —",22,167,13,gold,false,false);
   type(c,f("幀間隔 > 16.67 ms   %.1f%%",s[19]),346,167,12,gold,face,Paint.Align.RIGHT);
   text(c,(s[9]>1?"光追反射與陰影":"光追關閉")+"    /    "+(int)s[11]+"×"+(int)s[12]+"    /    "+(capIndex==0?"浮動":CAPS[capIndex]+" FPS"),22,191,12,gray,false,false);
   text(c,benchLog.summary,22,207,11,cyan,false,false);
   key(c,benchLog.label,20,215,159,42,slate,white);
   key(c,"返回主選單",189,215,159,42,cyan,ink);c.restore();
  }
  // The autopilot button stands left of the clock (W-251). A screen too narrow
  // for it beside the middle banner has it under the left panel instead.
  boolean autoShown(){return real()&&s[LOOSE]>0&&!inEvent();}
  float autoX(){float x=Math.min(W/2+88,W-305);return x>=420?x:16;}
  float autoY(){return autoX()>16?14:163;}
  void drive(Canvas c){
   boolean free=s[7]>0,bench=s[14]==1;
   boolean panorama=camera==3&&free&&!bench&&!navigating&&!touring();
   boolean scoring=free&&!bench&&!touring()&&!powerTest.active;
   if(navigating&&d2(s[21]-destX,s[22]-destZ)<1200){
    message("已到達"+place(pinned));navigating=false;
   }
   if(navigating)route(destX,destZ);else routeCount=0;
   float[] way=ahead;
   if(inEvent()&&way.length>=2){
    routeX[0]=s[21];routeZ[0]=s[22];routeCount=1;
    for(int i=0;i+1<way.length&&routeCount<routeX.length;i+=2){routeX[routeCount]=way[i];routeZ[routeCount++]=way[i+1];}
   }
   if(panorama){
    rect(c,16,14,115,32,0x73101b29,10);
    text(c,"地圖",28,35,11,cyan,false,false);
    type(c,Math.round(Math.abs(s[2]))+" km/h",119,35,12,white,bold,Paint.Align.RIGHT);
   }else{
   miniMap(c);
   rect(c,16,115,228,42,glass,8);
   text(c,touring()?"道路巡遊":real()?"真實"+paper.town():district,24,130,10,cyan,false,false);
   type(c,"附近 AI "+(int)s[33]+" 輛   ·   超車 "+(int)s[32],235,130,10,white,face,Paint.Align.RIGHT);
   if(real()&&s[MODE]>=2)flightLine(c);
   else if(real())text(c,layers(),24,148,10,gold,false,false);
   else text(c,TRAFFIC[trafficMode()]+"  ·  目標 "+(int)s[36]+" 輛    排隊 "+(int)s[37]+" 輛",24,148,10,s[37]>0?gold:gray,false,false);
   if(s[39]>=0){
    boolean green=s[39]>0;
    circle(c,198,144,3.6f,green?cyan:red);
    text(c,green?"綠燈":"紅燈",207,148,10,white,false,false);
   }
   boolean fight=war(),hurt=fragile&&free;rect(c,141,14,103,!free?96:hurt?95:fight?84:71,glass,11);
   // Four figures are narrowed to stop short of km/h and the gear letter.
   String speed=Integer.toString(Math.round(Math.abs(s[2])));
   p.setTypeface(bold);p.setTextSize(27);
   text(c,speed,150,44,Math.min(27,27*50/p.measureText(speed)),white,true,false);
   boolean stopped=Math.abs(s[2])<.36f;
   gearReadout(c,stopped);
   text(c,"km/h",218,44,10,gray,false,true);
   rect(c,151,52,83,4,slate,2);rect(c,151,52,83*clamp(drivingCar>=12?Math.abs(s[2])/Garage.TOP[drivingCar]:s[4]/100,0,1),4,cyan,2);
   text(c,distance(s[5]),151,72,10,white,false,false);
   type(c,Integer.toString(motor.rpm),235,72,9,gold,face,Paint.Align.RIGHT);
   float revs=clamp((motor.rpm-850f)/(Motor.redline(drivingCar)-850f),0,1);
   rect(c,151,76,83,3,slate,1.5f);rect(c,226,76,8,3,0x99ff5a5f,1.5f);
   rect(c,151,76,83*revs,3,revs>.93f?red:gold,1.5f);
   if(fight)text(c,"擊毀 "+(int)s[6],151,94,11,white,false,false);
   if(hurt){
    int tone=s[3]<35?red:s[3]<65?gold:cyan;
    if(!fight)text(c,"車況",151,94,11,gray,false,false);
    type(c,s[WAR+3]>0?"報廢":Math.round(s[3])+"%",235,94,11,tone,strong,Paint.Align.RIGHT);
    rect(c,151,100,83,4,slate,2);rect(c,151,100,83*clamp(s[3]/100,0,1),4,tone,2);
   }
   if(!free){
    rect(c,151,81,83,4,slate,2);rect(c,151,81,83*clamp(s[3]/100,0,1),4,red,2);
    text(c,"擊落  "+(int)s[6]+" / 10",151,100,11,white,false,false);
   }
   }
   boolean parked=Math.abs(s[2])<.36f;
   String junction=s[28]!=0?(s[28]<0?"左轉":"右轉"):"前方路口";
   String turn=parked?"已停車  ·  點加速起步":s[2]<0?"倒車  ·  點加速前進":
     s[30]>0?"環線  "+distance(s[5]%350000f)+" / 350 km":
     s[29]>=0?junction+"  "+distance(s[29]):zone();
   if(powerTest.active){
    int done=powerTest.seconds();double mean=powerTest.mean();
    rect(c,W/2-190,H-62,380,44,ink,10);
    text(c,powerTest.warming()?"功耗測試  ·  車子自己開，暖機中":"功耗測試  "+done+" / "+PowerTest.LENGTH+" 秒"+
      (Double.isFinite(mean)?f("    ·    平均 %.2f W",mean):"")+"    ·    暫停可取消",W/2,H-41,12,white,false,true);
    rect(c,W/2-110,H-33,220,3,slate,2);rect(c,W/2-110,H-33,220*clamp(done/(float)PowerTest.LENGTH,0,1),3,cyan,2);
   }else if(!bench){
    if(scoring)chain(c);
    float bx=W/2-84;
    if(touring()){
     rect(c,bx,14,168,49,glass,10);
     text(c,activeLabel,W/2,32,11,white,true,true);
     text(c,s[41]>0?"已抵達  ·  暫停可重跑":"剩餘  "+distance(Math.max(0,s[40]-s[5])),W/2,48,11,gold,true,true);
     rect(c,bx+12,55,144,2,slate,1);rect(c,bx+12,55,144*clamp(s[5]/s[40],0,1),2,cyan,1);
    }else if(inEvent())events.hud(c,W,H,s,EVENT,SystemClock.elapsedRealtime());
    else if(!panorama||s[28]!=0||parked||s[2]<0||s[AUTO]>0){
    float mid=autoShown()&&autoY()<60?Math.min(W/2,autoX()-88):W/2; // Makes way for the button and the clock.
    final boolean led=guiding();
    rect(c,mid-84,14,168,navigating||led?47:29,glass,10);
    String line=navigating?nextStep():led?(s[AUTO]>0?"自駕  ·  ":"")+guideLine():s[AUTO]>0?autoLine():turn;
    p.setTypeface(strong);p.setTextSize(12);
    type(c,line,mid,33,Math.min(12,12*160/p.measureText(line)),navigating||led?gold:s[AUTO]>0?cyan:white,strong,Paint.Align.CENTER);
    if(led){final float[] g=guided;text(c,goalName+"    剩 "+distance(g.length>0?g[0]/RealMap.WIDE:0),mid,51,11,white,false,true);}
    if(navigating)text(c,place(pinned)+"    "+distance(routeMeters),mid,51,11,white,false,true);
    }
    if(autoShown()){boolean on=s[AUTO]>0;float ax=autoX(),ay=autoY();rect(c,ax,ay,50,29,on?cyan:glass,10);type(c,"自動",ax+25,ay+19,12.5f,on?ink:white,strong,Paint.Align.CENTER);
     if(on){int q=Math.max(1,(int)s[RUSH]);rect(c,ax,ay+33,50,27,q>1?gold:glass,10);type(c,"▶ "+q+"×",ax+25,ay+51,12,q>1?ink:white,strong,Paint.Align.CENTER);}}
    float wx=free?pads.x(Pads.WHEEL,W):106,wy=free?pads.y(Pads.WHEEL,H):H-60,wr=free?pads.r(Pads.WHEEL):36,wide=wr*42/36;
    pad(c,"",wx-wide,wy,wr,white,steering<-.2f,-1);
    pad(c,"",wx+wide,wy,wr,white,steering>.2f,1);
    if(gearButtons()){
     long now=SystemClock.elapsedRealtime();
     driving(c,Pads.UP,cyan,now<upFlash);driving(c,Pads.DOWN,white,now<downFlash);
    }
    if(s[LOOSE]>0){
     if(s[MODE]>=2){driving(c,Pads.RISE,cyan,(buttons&RISE)!=0);driving(c,Pads.SINK,gold,(buttons&SINK)!=0);}
     else driving(c,Pads.HAND,gold,(buttons&4)!=0);
     float line=Math.min(H-14,wy+wr+10);rect(c,wx-58,line,116,3,slate,1.5f);circle(c,wx+58*steering,line+1.5f,4.5f,cyan);
     driftReadout(c);
    }
    if(free){driving(c,Pads.BRAKE,white,(buttons&2)!=0);driving(c,Pads.GAS,cyan,(buttons&1)!=0);}
    else{pad(c,"煞車",W-215,H-57,32,white,(buttons&2)!=0,0);pad(c,"加速",W-143,H-66,38,cyan,(buttons&1)!=0,0);}
    if(!free)pad(c,"開火",W-61,H-74,42,red,(buttons&4)!=0,0);
    if(war()){
     driving(c,Pads.GUN,red,(buttons&GUN)!=0);
     pad(c,s[WAR+2]>0?"裝填":"火箭",pads.x(Pads.ROCKET,W),pads.y(Pads.ROCKET,H),pads.r(Pads.ROCKET),gold,(buttons&ROCKET)!=0||s[WAR+2]>0,0);
    }
    if(SystemClock.elapsedRealtime()<hintEnd&&noticeEnd<SystemClock.elapsedRealtime()){
     rect(c,W/2-130,H-35,260,24,glass,9);
     text(c,touring()?"自動循線  ·  左右換道  ·  點小地圖更換路線":s[LOOSE]>0?"左側滑動打方向  ·  手煞＋方向就能甩尾":free?bestChain==0?"貼近別的車超過去就得分 · 5 秒內接著超車，倍率往上疊":"鬆開加速，路口前按住方向轉彎 · 長按煞車倒車":"按住開火鎖定無人機 · 收集青色補給恢復耐久",W/2,H-19,10.5f,white,false,true);
    }
   }else{
    rect(c,W/2-125,H-62,250,44,ink,10);
    text(c,(referenceTest?"基準 A   ":"實測 B   ")+(int)s[15]+" / 60 秒    ·    暫停可取消",W/2,H-41,12,white,false,true);
    rect(c,W/2-110,H-33,220,3,slate,2);rect(c,W/2-110,H-33,220*clamp(s[15]/60,0,1),3,cyan,2);
   }
   if(!bench&&!showStats&&!powerTest.active){
    key(c,viewName[camera],W-81,57,65,33,glass,white);
    int slot=(int)s[SHOT_SLOT];
    boolean fresh=slot>=0&&!album.has(slot);
    key(c,"拍照",W-81,96,65,33,fresh?0xe1104953:glass,fresh?cyan:white);
    lightButton(c,135);
    if(fresh)circle(c,W-25,104,2.8f,gold);
   }
   rect(c,W-63,14,47,36,glass,9);
   rect(c,W-46,25,4,14,white,1);rect(c,W-37,25,4,14,white,1);
  }
  @Override protected void onDraw(Canvas c){
   long oldX=rx,oldZ=rz;boolean wasRacing=racing();
   synchronized(values){
    System.arraycopy(values,0,s,0,METRICS);
    rx=currentRegionX;rz=currentRegionZ;
   }
   atEdge=real()&&s[EDGE]>0;relook();watchAuto();watchGuide();watchWorld();watchMach();
   if(oldX!=rx||oldZ!=rz){
    current=layoutFor(real()?0:rx,real()?0:rz);if(real())paper.load(Math.max(0,townNow),true);
    district=regionLabel(rx,rz);
    if(navigating){navigating=false;message("已跨區，原區導航結束");}
    else if(!paused&&noticeEnd<=SystemClock.elapsedRealtime())message("進入"+district);
   }
   if(visitSlot>=0&&s[SHOT_SLOT]==visitSlot&&s[5]==0&&s[35]==0&&s[11]>0){
    openPhoto();
   }else if(visitSlot>=0&&SystemClock.elapsedRealtime()>visitDeadline){
    visitSlot=-1;message("未能定位景點，請重新選擇");
   }
   if(pendingStage>=0&&s[STAGE]==pendingStage&&s[ST_TIME]==0){
    pendingStage=-1;pickingStage=false;stages.reset();
   }
   if(powerTest.active&&paused){
    powerTest.cancel();command.set(POWER_END);message("功耗測試已取消");
   }
   feelImpacts();watchEvent();
   passenger(c,!paused&&s[7]>0&&s[14]==0&&s[STAGE]<0&&s[RUN]<=0&&!powerTest.active&&!garageOpen&&!map&&!photoOpen&&!albumOpen&&!diary.open&&!eventPage&&!events.open);
   watchChain(!paused&&s[7]>0&&s[14]==0&&!touring()&&!racing()&&!powerTest.active&&s[POWERING]==0);
   if(wasRacing&&!racing()){navigating=returnNavigation;returnNavigation=false;}
   if(!touring()&&!racing())projectPlayer();
   updateRecord();
   WindowInsets in=getRootWindowInsets();DisplayCutout cut=in==null?null:in.getDisplayCutout();
   offsetX=cut==null?0:cut.getSafeInsetLeft();offsetY=cut==null?0:cut.getSafeInsetTop();
   float aw=getWidth()-offsetX-(cut==null?0:cut.getSafeInsetRight());
   float ah=getHeight()-offsetY-(cut==null?0:cut.getSafeInsetBottom());
   if(aw<=0||ah<=0)return;
   glassShown=false;
   k=Math.min(ah/360f,aw/680f);W=aw/k;H=ah/k;
   pads.aside=arranging||war()?68:0;
   final Opening show=opening;
   if(show!=null){
    show.tick(System.nanoTime(),loading(),s[11]>0,openingTap,!error.isEmpty());
    if(film!=null)film.fade(1-show.gone());
    if(show.over||!error.isEmpty()){opening=null;if(film!=null){film.close();film=null;}}
    else{
     // Under the cutout as well: the picture fills the whole glass.
     if(show.leaves()){c.save();c.translate(offsetX,offsetY);c.scale(k,k);if(paused||s[8]!=0)menu(c);c.restore();}
     float all=getHeight()/360f;c.save();c.scale(all,all);show.draw(c,getWidth()/all,360,bold,strong,film==null||film.failed?0:film.showing?2:1);c.restore();
     postInvalidateOnAnimation();return;
    }
   }
   c.save();c.translate(offsetX,offsetY);c.scale(k,k);
   if(!error.isEmpty()||s[11]<=0){
    c.drawColor(dark);type(c,"NEON  /  DRIVE",W/2,H/2-10,27,cyan,bold,Paint.Align.CENTER);
    if(error.isEmpty())text(c,"正在載入周圍街區",W/2,H/2+24,14,white,false,true);
    else{int line=0;for(String part:error.split("\n"))text(c,part,W/2,H/2+24+18*line++,line==1?14:10,white,false,true);}
   }else if(visitSlot>=0){
    c.drawColor(0xbd091526);text(c,"前往"+place(selected)+"  ·  "+PERIODS_PHOTO[visitSlot/8],W/2,H/2,18,cyan,true,true);
   }else if(events.open)events.draw(c,W,H);
   else if(diary.open)diary.draw(c,W,H);
   else if(albumOpen)album.draw(c,W,H);
   else if(photoOpen)photo.draw(c,W,H,(int)s[SHOT_SLOT],(int)s[SHOT_PERIOD]);
   else if(garageOpen){if(tuning.open)tuning.draw(c,W,H,garage.selected,SystemClock.elapsedRealtime());else garage.draw(c,W,H);}
   else if(eventPage)events.page(c,W,H,s,EVENT);
   else if(pickingStage||s[STAGE]>=0)stages.draw(c,W,H,s,drivingCar,paused);
   else if(s[RUN]>0)sprintOverlay(c);
   else if(picker.open)picker.page(c,W,H);
   else if(paper.open)paper.page(c,W,H,real(),s[21],s[22],s[23]);
   else if(map)worldMap(c);
   else if(s[14]==2)report(c);
   else if(powerTest.result!=null)powerResult(c,powerTest.result);
   else if(arranging)arrange(c);
   else if(clockOpen)clockPicker(c);
   else if(pickingStop)destinations(c);
   else{
    if(paused||s[8]!=0)menu(c);else drive(c);
    timeBadge(c,paused||s[8]!=0);
    metrics(c);
    if(SystemClock.elapsedRealtime()<noticeEnd){
     float x=paused?W*.5f+128:W/2,y=paused?H-37:H-43;
     rect(c,x-125,y,250,27,ink,9);text(c,notice,x,y+18,11,gold,false,true);
    }
   }
   c.restore();
   tellGlass();
  }
  final Wheel wheel=new Wheel();
  // The pads reach the screen edges. Without this the system takes a thumb
  // near the edge for a back gesture and the car stops answering.
  @Override protected void onLayout(boolean changed,int l,int t,int r,int b){
   super.onLayout(changed,l,t,r,b);
   if(Build.VERSION.SDK_INT<29)return;
   int side=Math.min(r-l,b-t)/5,top=Math.max(0,b-t-(b-t)/2);
   setSystemGestureExclusionRects(Arrays.asList(new Rect(0,top,side,b-t),new Rect(r-l-side,top,r-l,b-t)));
  }
  @Override public boolean onTouchEvent(MotionEvent ev){
   if(opening!=null){if(ev.getActionMasked()==MotionEvent.ACTION_DOWN)openingTap=true;return true;}
   if(visitSlot>=0)return true;
   if(events.open&&k>0){
    float ex=(ev.getX()-offsetX)/k,ey=(ev.getY()-offsetY)/k;
    switch(ev.getActionMasked()){
     case MotionEvent.ACTION_DOWN:events.down(ey);break;
     case MotionEvent.ACTION_MOVE:events.drag(ex,ey);break;
     case MotionEvent.ACTION_UP:if(events.up(ex,ey,W,H)==2)startEvent(events.picked());consumed=true;break;
    }
    invalidate();return true;
   }
   if(eventPage&&k>0&&!garageOpen&&!diary.open&&!albumOpen&&!photoOpen){
    if(ev.getActionMasked()==MotionEvent.ACTION_UP){
     int pick=events.pageTap((ev.getX()-offsetX)/k,(ev.getY()-offsetY)/k,W,H);Events.Event again=events.last;
     if(pick==1)startEvent(again);
     else if(pick==2){leaveEvent();hold();events.show(today());}
     else if(pick==3)leaveEvent();
     consumed=true;
    }
    invalidate();return true;
   }
   if(diary.open&&k>0){
    float dx=(ev.getX()-offsetX)/k,dy=(ev.getY()-offsetY)/k;
    switch(ev.getActionMasked()){
     case MotionEvent.ACTION_DOWN:if(diary.down(dx,dy,W,H))closeDiary();break;
     case MotionEvent.ACTION_MOVE:diary.drag(dy);break;
     case MotionEvent.ACTION_UP:diary.up(dx,dy,H);break;
    }
    invalidate();return true;
   }
   if(albumOpen&&k>0){
    if(ev.getActionMasked()==MotionEvent.ACTION_DOWN)
     albumTap((ev.getX()-offsetX)/k,(ev.getY()-offsetY)/k);
    invalidate();return true;
   }
   if(photoOpen&&k>0){
    if(photo.touch(ev,(ev.getX()-offsetX)/k,(ev.getY()-offsetY)/k,W,H))photoOpen=false;
    invalidate();return true;
   }

   int action=ev.getActionMasked();
   if(action==MotionEvent.ACTION_DOWN||action==MotionEvent.ACTION_CANCEL)wheel.reset();
   if(action==MotionEvent.ACTION_CANCEL){
    buttons=0;steering=0;consumed=true;spinning=false;downX=-1;return true;
   }
   if(k<=0||s[11]<=0||!error.isEmpty())return true;
   float x=(ev.getX()-offsetX)/k,y=(ev.getY()-offsetY)/k;
   if(arranging){arrangeTap(action,x,y);return true;}
   if(pickingStop){
    if(action==MotionEvent.ACTION_DOWN){consumed=true;pickStop(x,y);}
    invalidate();return true;
   }
   if(garageOpen){
    consumed=true;
    if(tuning.open&&action==MotionEvent.ACTION_DOWN&&(y<=52||x<=242||x>=W-222)){
     spinning=false;
     if(tuning.tap(x,y,W,H,garage.selected,SystemClock.elapsedRealtime())>0)keepWallet();
     invalidate();return true;
    }
    if(!tuning.open&&action==MotionEvent.ACTION_DOWN&&x>=W-116&&y>=80&&y<=122){tuning.open=true;spinning=false;invalidate();return true;}
    if(action==MotionEvent.ACTION_DOWN){
     spinning=tuning.open||x>=90&&x<=W-90&&y>=88&&y<H-87;
     if(spinning){spinX=x;spinY=y;baseYaw=orbitYaw;baseHeight=orbitHeight;}
     else{
      int actionCar=tuning.open?0:garage.tap(x,y,W,H);shownCar=garage.selected;
      if(actionCar!=0)endGarage(actionCar==1);
     }
    }else if(action==MotionEvent.ACTION_MOVE&&spinning){
     orbitYaw=(float)Math.IEEEremainder(baseYaw+(x-spinX)*.012,Math.PI*2);
     orbitHeight=clamp(baseHeight-(y-spinY)*.015f,1.25f,3.3f);
    }else if(action==MotionEvent.ACTION_UP)spinning=false;
    invalidate();return true;
   }
   if(picker.open){
    consumed=true;
    if(action==MotionEvent.ACTION_MOVE&&ev.getPointerCount()>1)picker.pinch(x,y,(ev.getX(1)-offsetX)/k,(ev.getY(1)-offsetY)/k,W,H);
    else if(action==MotionEvent.ACTION_POINTER_DOWN)picker.grip();
    else if(action==MotionEvent.ACTION_POINTER_UP){int rem=ev.getActionIndex()==0?1:0;picker.rest((ev.getX(rem)-offsetX)/k,(ev.getY(rem)-offsetY)/k);}
    else if(action==MotionEvent.ACTION_DOWN||action==MotionEvent.ACTION_UP||action==MotionEvent.ACTION_MOVE){
     int q=picker.touch(action==MotionEvent.ACTION_DOWN?0:action==MotionEvent.ACTION_UP?1:2,x,y,W,H);
     if(q==WorldPicker.BACK)closeNation();else if(q==WorldPicker.CITY){picker.open=false;openPaper();}else if(q==WorldPicker.SEARCH)searchPlace();else if(q==WorldPicker.GUIDE)guideTo(picker.lat,picker.lon,picker.picked);else if(q==WorldPicker.END){endGuide();closeNation();message("導航結束");}else if(q==WorldPicker.GO)travel(picker.lat,picker.lon,picker.picked);
    }
    invalidate();return true;
   }
   if(paper.open){
    if(action==MotionEvent.ACTION_DOWN){consumed=true;if(!paper.grab(x,y,W,H))paperTap(x,y);}
    else if(action==MotionEvent.ACTION_MOVE){
     if(ev.getPointerCount()>1)paper.pinch(x,y,(ev.getX(1)-offsetX)/k,(ev.getY(1)-offsetY)/k,W,H);else paper.drag(x,y,W,H);
    }else if(action==MotionEvent.ACTION_POINTER_DOWN)paper.grip();
    else if(action==MotionEvent.ACTION_POINTER_UP){int rem=ev.getActionIndex()==0?1:0;paper.rest((ev.getX(rem)-offsetX)/k,(ev.getY(rem)-offsetY)/k);}
    else if(action==MotionEvent.ACTION_UP)paper.lift(x,y,W,H);
    invalidate();return true;
   }
   if(map){mapInput(ev,x,y);invalidate();return true;}
   if(powerTest.result!=null||powerTest.active){
    if(action==MotionEvent.ACTION_DOWN){
     consumed=true;
     if(powerTest.result!=null)powerTest.result=null;
     else if(y<=55&&x>=W-67)hold();
    }
    invalidate();return true;
   }
   if(action==MotionEvent.ACTION_DOWN||action==MotionEvent.ACTION_POINTER_DOWN){
    int finger=ev.getActionIndex();
    if(gearTap((ev.getX(finger)-offsetX)/k,(ev.getY(finger)-offsetY)/k)){
     if(action==MotionEvent.ACTION_DOWN)consumed=false;
     return true;
    }
   }
   // Wherever the player put a button, it comes before what lies under it.
   boolean onPad=action==MotionEvent.ACTION_DOWN&&!paused&&!showStats&&s[7]>0&&s[8]==0&&s[14]==0&&s[STAGE]<0&&s[RUN]<=0&&!clockOpen&&!pickingStage&&pads.at(x,y,W,H,shownPads(),0)>=0;
   if(onPad)consumed=false;
   if(!onPad&&action==MotionEvent.ACTION_DOWN&&!paused&&!showStats&&s[7]>0&&s[8]==0&&s[14]==0&&s[STAGE]<0&&s[RUN]<=0
     &&!touring()&&x>=141&&x<=244&&y>=14&&y<=85){
    consumed=true;manualGears=!manualGears;
    getSharedPreferences("drive",0).edit().putBoolean("manual",manualGears).apply();
    message(manualGears?"手排  ·  右側按鍵升降檔":"自排");
    return true;
   }
   if(action==MotionEvent.ACTION_DOWN&&!onPad){
    consumed=true;
    if(pickingStage||s[STAGE]>=0){
     stageTap(x,y);
     if(consumed)return true;
    }else if(s[RUN]>0){
     sprintTap(x,y);
     if(consumed)return true;
    }else if(!paused&&!showStats&&s[8]==0&&s[14]==0&&x>=W-110&&y>=133&&y<171){
     changeLights();return true;
    }else if(!paused&&!showStats&&s[8]==0&&s[14]==0&&x>=W-84&&y>55&&y<132){
     if(y<93)camera=(camera+1)%viewName.length;
     else openPhoto();
     return true;
    }
    else if(s[14]==2){
     float local=x-W/2;
     if(y>=H/2+80&&y<=H/2+122){
      if(local>=-164&&local<=-5)benchLog.export(Main.this);
      else if(local>=5&&local<=164)exitBenchmark();
     }
     return true;
    }
    else if(clockOpen){pickHour(x,y);return true;}
    else if(!paused&&s[8]==0&&s[14]==0&&autoShown()&&s[AUTO]>0&&x>=autoX()-4&&x<=autoX()+54&&y>=autoY()+31&&y<=autoY()+68){
     int q=s[RUSH]<1.5f?2:s[RUSH]<3?4:s[RUSH]<6?8:1;command.set(FAST+q);message(q>1?"快轉 "+q+" 倍  ·  時間和距離一起變快":"恢復正常速度");return true;
    }
    else if(!paused&&s[8]==0&&s[14]==0&&autoShown()&&x>=autoX()-2&&x<=autoX()+52&&y>=autoY()-14&&y<=autoY()+41){
     boolean on=s[AUTO]>0;autoPressed=true;buttons=0;steering=0;command.set(AUTO_DRIVE);message(on?"自動駕駛關閉":guiding()?"自動駕駛開啟  ·  照路線去 "+goalName:"自動駕駛開啟  ·  打方向或踩煞車就換你開");return true;
    }
    else if(s[14]==0&&y<=55&&x>=W-254&&x<W-157){openClock();return true;}
    else if(y<=55&&x>=W-157&&x<W-67){showStats=!showStats;invalidate();return true;}
    else if(showStats&&x>=W-213&&x<=W-25&&y>=263&&y<=300){
     hold();reports.menu(Main.this);return true;
    }
    else if(paused||s[8]!=0){menuInput(x,y);return true;}
    else if(y<=55&&x>=W-67){
     if(s[14]==1)exitBenchmark();else hold();
     return true;
    }
    else if(x<=138&&y<=114&&s[14]==0){if(touring()){hold();RouteDialog.show(Main.this,Main.this::startTrip);}else openMap();return true;}
    consumed=false;
   }
   // A finger resting on a button of the display must not block the others.
   if(action==MotionEvent.ACTION_POINTER_DOWN&&!paused&&s[STAGE]<0&&s[RUN]<=0&&!pickingStage&&!clockOpen)consumed=false;
   if(consumed||paused||s[FINISH]>0||s[ST_RESULT]>0||s[8]!=0||s[14]!=0)return true;
   int keys=0,corner=0;boolean free=s[7]>0,looked=false;
   int ignore=action==MotionEvent.ACTION_POINTER_UP||action==MotionEvent.ACTION_UP?ev.getActionIndex():-1;
   do{
    wheel.begin();keys=0;corner=0;looked=false;
   for(int i=0;i<ev.getPointerCount();i++){
    if(i==ignore)continue;
    float px=(ev.getX(i)-offsetX)/k,py=(ev.getY(i)-offsetY)/k;
    if(free){
     // A finger that has the wheel keeps it. Otherwise a button wins.
     int id=ev.getPointerId(i),on=pads.at(px,py,W,H,shownPads(),0);float k2=pads.size[Pads.WHEEL];
     if((wheel.holds(id)||on<0)&&wheel.finger(id,Wheel.CENTRE+(px-pads.x(Pads.WHEEL,W))/k2,H-60+(py-pads.y(Pads.WHEEL,H))/k2,H,s[LOOSE]>0))continue;
     if(on<0&&id!=lookFinger)on=pads.at(px,py,W,H,shownPads(),28);
     if(on<0){if(look(id,px,py))looked=true;continue;}
     // Handbrake and down share a place: touching down must not pull the brake.
     if(on==Pads.HAND||on==Pads.SINK){corner=cornerPad>0?cornerPad:on;if(on!=corner)continue;}
     if(on==Pads.GAS)keys|=1;else if(on==Pads.BRAKE)keys|=2;else if(on==Pads.HAND)keys|=4;else if(on==Pads.GUN)keys|=GUN;else if(on==Pads.ROCKET)keys|=ROCKET;else if(on==Pads.RISE)keys|=RISE;else if(on==Pads.SINK)keys|=SINK;
     continue;
    }
    if(wheel.finger(ev.getPointerId(i),px,py,H,false))continue;
    if(py<H-131)continue;
    if(px<208)continue;
    if(!free&&px>=W-103)keys|=4;
    else if(s[LOOSE]>0&&px>=W-248&&px<W-183)keys|=4;
    else if(px>=W-179+(free?74:0))keys|=1;
    else if(px>=W-262+(free?74:0))keys|=2;
   }
   }while(wheel.end());
    // One thumb drives and shoots: sliding from the throttle to a weapon keeps
    // the throttle down until the thumb is lifted or finds the brake.
    if((keys&(GUN|ROCKET))!=0&&(keys&2)==0&&(buttons&1)!=0)keys|=1;
   if(!looked)lookFinger=-1;
   cornerPad=corner;steering=wheel.turn();buttons=keys;return true;
  }
 }
}
