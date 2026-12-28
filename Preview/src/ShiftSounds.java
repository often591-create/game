package tw.neondrive;

import java.io.*;
import java.util.Random;

/** Generated gear change sounds, laid over the recorded engine loops. No Android classes, so tests can listen in. */
final class ShiftSounds {
 static final int RATE=44100,CRACK=0,BURBLE=3,VALVE=6,CLUNK=8,COUNT=9;
 private ShiftSounds(){}

 static float[] make(int id){
  Random random=new Random(41+id*17);
  float[] out=id<BURBLE?crack(random,id):id<VALVE?burble(random):id<CLUNK?valve(random,id-VALVE):clunk(random);
  float peak=.001f;
  for(float v:out)peak=Math.max(peak,Math.abs(v));
  int fade=Math.min(out.length,RATE/100);
  for(int i=0;i<out.length;i++)out[i]*=.92f/peak*Math.min(1,(out.length-i)/(float)fade);
  return out;
 }
 // One charge going off in the exhaust. Most of a bang lies between 200 Hz
 // and 4 kHz, which is also what a phone speaker can play: noise with a sharp
 // front through four broad pipe resonances. Pops are never identical.
 private static final double[] PIPE={1,2.7,6.4,13.5},LOUD={1,.95,.80,.50},DIE={1,1.5,2.3,3.6};
 private static void pop(float[] out,int at,float level,float hz,float decay,Random random){
  for(int k=0;k<4;k++){
   double f=2*Math.sin(Math.PI*Math.min(8000,hz*PIPE[k]*(.94+.12*random.nextDouble()))/RATE),low=0,band=0;
   double gain=level*LOUD[k]*(.8+.4*random.nextDouble());
   for(int i=0;i+at<out.length&&i<RATE/5;i++){
    double t=i/(double)RATE,front=i<14?i/14.:1;
    double blast=((random.nextDouble()*2-1)+(i<40?1.2-i*.03:0))*front*Math.exp(-t*decay*DIE[k]);
    double high=blast-low-.55*band;
    band+=f*high;low+=f*band;
    out[at+i]+=(float)(gain*band);
   }
  }
 }
 // Full throttle upshift: the last firing pulses with the spark cut, then a bang.
 private static float[] crack(Random random,int k){
  float[] out=new float[RATE*34/100];
  float gap=RATE/(168f+22*k);
  for(int i=0;i<5;i++)pop(out,(int)(i*gap*(1+.16f*i)),.30f+.09f*i,236+18*k,95,random);
  pop(out,(int)(5*gap*1.75f),1.20f,205+14*k,34,random);
  pop(out,(int)(5*gap*1.75f+RATE*.052f),.42f,262,60,random);
  return drive(out,1.9f);
 }
 // Overrun and downshifts: unburnt fuel crackling at random.
 private static float[] burble(Random random){
  float[] out=new float[RATE*62/100];
  float at=.004f*RATE;
  for(int i=0;at<out.length-RATE*.12f;i++){
   float left=1-at/out.length;
   pop(out,(int)at,(float)Math.pow(left,1.25)*(.30f+.75f*random.nextFloat()*random.nextFloat()),210+130*random.nextFloat(),70+60*random.nextFloat(),random);
   at+=RATE*(.018f+.052f*random.nextFloat())*(1.35f-.5f*left);
  }
  return drive(out,1.7f);
 }
 // Turbo dump valve: a falling rush of air with a flutter on the second one.
 private static float[] valve(Random random,int flutter){
  float[] out=new float[RATE*48/100];
  double low=0,band=0;
  for(int i=0;i<out.length;i++){
   double t=i/(double)RATE,hz=2600*Math.exp(-t*3.2)+900,f=2*Math.sin(Math.PI*hz/RATE);
   double high=(random.nextDouble()*2-1)-low-.62*band;
   band+=f*high;low+=f*band;
   double level=Math.min(1,t*170)*Math.exp(-t*7.5);
   if(flutter>0)level*=.55+.45*Math.sin(2*Math.PI*(31-22*t)*t);
   out[i]=(float)((band*.9+high*.05)*level);
  }
  return out;
 }
 // Gear lever and synchro of a manual box.
 private static float[] clunk(Random random){
  float[] out=new float[RATE*20/100];
  for(int hit=0;hit<2;hit++){
   int at=(int)(RATE*(.002+.074*hit));
   for(int i=at;i<out.length;i++){
    double t=(i-at)/(double)RATE;
    out[i]+=(float)((hit==0?.6:1)*(.7*Math.sin(2*Math.PI*232*t)*Math.exp(-t*62)+.5*Math.sin(2*Math.PI*910*t)*Math.exp(-t*110)+.3*Math.sin(2*Math.PI*2150*t)*Math.exp(-t*170)
      +.30*(random.nextDouble()*2-1)*Math.exp(-t*210)));
   }
  }
  return out;
 }
 private static float[] drive(float[] wave,float amount){
  float peak=.001f;
  for(float v:wave)peak=Math.max(peak,Math.abs(v));
  for(int i=0;i<wave.length;i++)wave[i]=(float)Math.tanh(wave[i]/peak*amount);
  return wave;
 }
 static void write(File file,float[] wave)throws IOException{
  byte[] data=new byte[44+wave.length*2];
  java.nio.ByteBuffer b=java.nio.ByteBuffer.wrap(data).order(java.nio.ByteOrder.LITTLE_ENDIAN);
  b.put("RIFF".getBytes("US-ASCII")).putInt(36+wave.length*2).put("WAVEfmt ".getBytes("US-ASCII"));
  b.putInt(16).putShort((short)1).putShort((short)1).putInt(RATE).putInt(RATE*2).putShort((short)2).putShort((short)16);
  b.put("data".getBytes("US-ASCII")).putInt(wave.length*2);
  for(float v:wave)b.putShort((short)(Math.max(-1,Math.min(1,v))*32000));
  try(FileOutputStream out=new FileOutputStream(file)){out.write(data);}
 }
}
