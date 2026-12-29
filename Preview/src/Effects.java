package tw.neondrive;

import android.media.AudioAttributes;
import android.media.AudioFormat;
import android.media.AudioTrack;
import android.util.Log;
import java.util.Random;

/** Short generated sounds for the overtaking chain. UI thread only. */
final class Effects {
 private static final int RATE=24000;
 private final AudioTrack rush,bank,crash,beep,shot,boom;
 Effects(){
  float[] a=new float[RATE*36/100],b=new float[RATE*42/100],c=new float[RATE*38/100];
  Random random=new Random(7);
  // Air rushing past: noise through a band that falls as the car goes by.
  float low=0,band=0;
  for(int i=0;i<a.length;i++){
   float t=i/(float)a.length,envelope=(float)Math.pow(Math.sin(Math.PI*Math.pow(t,.6)),2);
   float f=.34f-.24f*t,high=(random.nextFloat()*2-1)-low-.55f*band;
   band+=f*high;low+=f*band;
   a[i]=band*envelope*.75f;
  }
  for(int i=0;i<b.length;i++){
   float s=i/(float)RATE;
   b[i]=tone(s,988)*.24f+(s>.09f?tone(s-.09f,1319)*.3f:0);
  }
  low=0;
  for(int i=0;i<c.length;i++){
   float s=i/(float)RATE;
   low+=.16f*((random.nextFloat()*2-1)-low);
   c[i]=(float)(Math.exp(-s*13)*(low*1.5+.5*Math.sin(2*Math.PI*(62-40*s)*s)));
  }
  // The start lights: three low notes and a high one.
  float[] d=new float[RATE*30/100];
  for(int i=0;i<d.length;i++){
   float s=i/(float)RATE;
   d[i]=(float)((Math.sin(2*Math.PI*587*s)*.42+Math.sin(2*Math.PI*1174*s)*.12)*Math.min(1,s*300)*Math.exp(-Math.max(0,s-.10)*22));
  }
  // One round of the gun, and an explosion that rolls away.
  float[] g=new float[RATE*11/100],h=new float[RATE*150/100];low=0;
  for(int i=0;i<g.length;i++){float s=i/(float)RATE;low+=.55f*((random.nextFloat()*2-1)-low);
   g[i]=(float)(Math.exp(-s*62)*low*.85+Math.exp(-s*38)*.42*Math.sin(2*Math.PI*(150-600*s)*s));}
  low=0;float deep=0;
  for(int i=0;i<h.length;i++){float s=i/(float)RATE,n=random.nextFloat()*2-1;low+=(.30f/(1+5*s))*(n-low);deep+=.030f*(n-deep);
   h[i]=(float)Math.tanh((Math.exp(-s*7)*low*2.6+Math.exp(-s*2.6)*deep*5.2+Math.exp(-s*6)*.7*Math.sin(2*Math.PI*(58-16*s)*s))*Math.min(1,s*900))*(float)Math.min(1,(1.5-s)*5);}
  shot=load(g);boom=load(h);
  rush=load(a);bank=load(b);crash=load(c);beep=load(d);
 }
 private static float tone(float s,float hz){
  return (float)(Math.sin(2*Math.PI*hz*s)*Math.exp(-s*11)*Math.min(1,s*400));
 }
 private static AudioTrack load(float[] wave){
  try{
   short[] pcm=new short[wave.length];
   for(int i=0;i<pcm.length;i++)pcm[i]=(short)(Math.max(-1,Math.min(1,wave[i]))*32000);
   AudioTrack track=new AudioTrack.Builder()
    .setAudioAttributes(new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME)
      .setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION).build())
    .setAudioFormat(new AudioFormat.Builder().setEncoding(AudioFormat.ENCODING_PCM_16BIT)
      .setSampleRate(RATE).setChannelMask(AudioFormat.CHANNEL_OUT_MONO).build())
    .setTransferMode(AudioTrack.MODE_STATIC).setBufferSizeInBytes(pcm.length*2).build();
   track.write(pcm,0,pcm.length);
   return track;
  }catch(RuntimeException e){Log.w("NeonDrive","Effect unavailable",e);return null;}
 }
 private static void play(AudioTrack track,float volume,float pitch){
  if(track==null)return;
  try{
   if(track.getPlayState()!=AudioTrack.PLAYSTATE_STOPPED)track.stop();
   track.reloadStaticData();
   track.setVolume(volume);track.setPlaybackRate((int)(RATE*pitch));
   track.play();
  }catch(IllegalStateException ignored){/* The next event tries again. */}
 }
 void pass(int grade,int multiplier){play(rush,.35f+.2f*grade,.85f+.1f*grade+.02f*multiplier);}
 void bank(){play(bank,.6f,1);}
 private int turn;
 void shot(){play(shot,.42f,.94f+.04f*(turn++%4));}
 void boom(){play(boom,1,.92f+.05f*(turn++%4));}
 void crash(){play(crash,.9f,1);}
 void light(boolean go){play(beep,go?.85f:.6f,go?1.5f:1);}
 void release(){for(AudioTrack t:new AudioTrack[]{rush,bank,crash,beep,shot,boom})if(t!=null)t.release();}
}
