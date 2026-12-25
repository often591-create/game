package tw.neondrive;
import android.content.Context;
import android.content.res.AssetFileDescriptor;
import android.media.*;
import android.os.SystemClock;
import android.util.Log;

// The eight recordings are looped with a crossfade baked at the seam.
// Only the Vulkan thread updates the gearbox. Pause/release share its lock.
final class Motor {
 private final AudioManager audio;
 private final SoundPool pool;
 private final AudioFocusRequest focus;
 private final int[] clips=new int[8];
 private final boolean[] ready=new boolean[8];
 private static final float[] PITCH={1.02f,.87f,.81f,.97f,1.06f,.90f,.95f,1.05f,.91f,.79f,1.07f,.96f,.88f,1.18f,.93f,.91f};
 private static final int[] REDLINE={9200,6650,7300,7850,8200,6800,7000,6900,6200,5400,9000,8800,7500,7000,9000,8500};
 private static final float[] RATIOS={.18f,.29f,.43f,.59f,.76f,1.0f};
 // Normalized upshift points tuned to game speeds. The 8AT includes an overdrive.
 private static final float[][] BOX={
  {.256f,.449f,.651f,.805f,.94f,1.12f},
  {.248f,.392f,.61f,.754f,.919f,1.04f,1.28f,1.62f},
  {.268f,.451f,.564f,.694f,.819f,.93f,1.018f},
  {.278f,.41f,.541f,.685f,.817f,.936f,1.027f}
 };
 private boolean requested,closed,preview;
 private volatile boolean allowed=true;
 private long previous,shift,rev;
 private int active=-1,stream;
 volatile int gear=1,rpm=850;
 private float rate=.55f,gain;
 Motor(Context c){
  AudioAttributes attrs=new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME)
   .setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION).build();
  audio=(AudioManager)c.getSystemService(Context.AUDIO_SERVICE);
  pool=new SoundPool.Builder().setAudioAttributes(attrs).setMaxStreams(2).build();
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
 }
 private void stopStream(){if(stream!=0){pool.stop(stream);stream=0;}gain=0;}
 synchronized void quiet(){
  if(closed)return;
  stopStream();previous=0;preview=false;
  if(requested){audio.abandonAudioFocusRequest(focus);requested=false;allowed=true;}
 }
 synchronized void release(){if(!closed){quiet();closed=true;pool.release();}}
 synchronized void tick(int car,float kmh,boolean throttle,boolean brake,boolean showing,boolean play){
  if(closed)return;
  long now=SystemClock.elapsedRealtime();
  float dt=previous==0?.02f:Math.min(.10f,(now-previous)*.001f);
  previous=now;
  float speed=Math.abs(kmh)/Garage.TOP[car];
  float[] ratios=car<12?RATIOS:BOX[car-12];
  boolean change=active!=car||showing!=preview;
  if(change){
   stopStream();rev=now;gear=1;shift=0;active=car;preview=showing;
   while(gear<ratios.length&&speed>ratios[gear-1])gear++;
  }
  int next=gear;
  if(!showing&&now-shift>285){
   if(gear<ratios.length&&speed>ratios[gear-1]*(throttle?.965f:.78f))next++;
   else if(gear>1&&speed<ratios[gear-2]*(throttle?.76f:.62f))next--;
   if(next!=gear){gear=next;shift=now;}
  }
  float load=showing?Math.min(1,(now-rev)/320f)*Math.max(0,1-(now-rev-320)/1100f):
    Math.min(1,speed/ratios[gear-1]+(throttle?.04f:0));
  float fraction=Math.min(1,Math.max(0,load));
  rpm=(int)(850+(REDLINE[car]-850)*fraction);
  if(!play){if(stream!=0||requested)quiet();return;}
  int bank=Garage.SOUND[car];
  if(!ready[bank])return;
  if(!requested){
   requested=true;allowed=audio.requestAudioFocus(focus)==AudioManager.AUDIOFOCUS_REQUEST_GRANTED;
  }
  if(!allowed)return;
  float desired=Math.max(.5f,Math.min(2,(.55f+1.30f*fraction)*PITCH[car]));
  float volume=showing?.15f+load*.38f:.13f+load*.21f+(throttle?.24f:0);
  if(brake&&!showing)volume*=.66f;
  if(now-shift<110)volume*=.54f;
  rate+=(desired-rate)*Math.min(1,dt*12);
  gain+=(volume-gain)*Math.min(1,dt*14);
  if(stream==0){
   stream=pool.play(clips[bank],gain,gain,1,-1,rate);
   Log.i("NeonDrive","Motor car="+car+" bank="+bank+" stream="+stream+" rpm="+rpm);
  }else{pool.setRate(stream,rate);pool.setVolume(stream,gain,gain);}
 }
}
