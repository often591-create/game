package tw.neondrive;

import java.io.*;
import java.util.Random;

/** Generated gear change sounds, laid over the recorded engine loops. No Android classes, so tests can listen in. */
final class ShiftSounds {
 static final int RATE=44100,CRACK=0,BURBLE=3,VALVE=6,CLUNK=8,SQUEAL=9,ROAD=10,SCRAPE=11,THUD=12,HISS=13,RAINFALL=14,SPLASH=15,COUNT=16;
 private ShiftSounds(){}

 static float[] make(int id){
  Random random=new Random(41+id*17);
  float[] out=id<BURBLE?crack(random,id):id<VALVE?burble(random):id<CLUNK?valve(random,id-VALVE):id==CLUNK?clunk(random):id==SQUEAL?squeal(random):id==ROAD?road(random):id==SCRAPE?scrape(random):id==THUD?thud(random):id==HISS?hiss(random):id==RAINFALL?rainfall(random):splash(random);
  float peak=.001f;
  for(float v:out)peak=Math.max(peak,Math.abs(v));
  boolean loop=id>=SQUEAL&&id<=SCRAPE||id==HISS||id==RAINFALL;
  int fade=loop?0:Math.min(out.length,RATE/100);
  for(int i=0;i<out.length;i++)out[i]*=.92f/peak*(fade==0?1:Math.min(1,(out.length-i)/(float)fade));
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
 // Endless sounds are made a little long. The surplus is blended over the
 // start, so the loop has no seam.
 private static float[] seamless(float[] wave,int surplus){
  float[] out=java.util.Arrays.copyOf(wave,wave.length-surplus);
  for(int i=0;i<surplus;i++){
   double t=i/(double)surplus*Math.PI/2;
   out[i]=(float)(wave[i]*Math.sin(t)+wave[out.length+i]*Math.cos(t));
  }
  return out;
 }
 // Sliding tyres: a few rough tones that waver against each other in noise.
 private static float[] squeal(Random random){
  int extra=RATE/5;float[] out=new float[RATE*2+extra];
  double[] hz={742,981,1318,1755},gain={.8,1,.62,.34},phase=new double[4],bend=new double[4];
  double low=0,band=0,level=1;
  for(int i=0;i<out.length;i++){
   double v=0;
   for(int k=0;k<4;k++){
    bend[k]+=((random.nextDouble()*2-1)*.9-bend[k]*.0016)*.02;
    phase[k]+=hz[k]*(1+.030*Math.sin(2*Math.PI*(3.1+k*1.7)*i/RATE)+.012*bend[k])/RATE;
    double p=phase[k]-Math.floor(phase[k]);
    v+=gain[k]*(Math.sin(2*Math.PI*p)+.42*Math.sin(4*Math.PI*p)+.2*Math.sin(6*Math.PI*p));
   }
   double f=2*Math.sin(Math.PI*1450/RATE),high=(random.nextDouble()*2-1)-low-.5*band;
   band+=f*high;low+=f*band;
   level+=((.62+.38*random.nextDouble())-level)*.004;
   out[i]=(float)((v*.30+band*1.1)*level);
  }
  return seamless(drive(out,1.3f),extra);
 }
 // Tyres rolling and air rushing past. Pitch and level follow the speed.
 private static float[] road(Random random){
  int extra=RATE/4;float[] out=new float[RATE*2+extra];
  double a=0,b=0,low=0,band=0;
  for(int i=0;i<out.length;i++){
   double n=random.nextDouble()*2-1,f=2*Math.sin(Math.PI*720/RATE),high=n-low-1.1*band;
   band+=f*high;low+=f*band;a+=.055*(n-a);b+=.35*(n-b);
   out[i]=(float)(a*1.5+band*.55+(b-a)*.12);
  }
  return seamless(out,extra);
 }
 // Paint and metal along a kerb.
 private static float[] scrape(Random random){
  int extra=RATE/5;float[] out=new float[RATE*3/2+extra];
  double[] hz={610,1480,2690,3940},low=new double[4],band=new double[4];
  double grit=0;
  for(int i=0;i<out.length;i++){
   grit+=((random.nextDouble()<.012?1.6:.35)-grit)*.02;
   double n=(random.nextDouble()*2-1)*grit,v=0;
   for(int k=0;k<4;k++){
    double f=2*Math.sin(Math.PI*hz[k]/RATE),high=n-low[k]-.16*band[k];
    band[k]+=f*high;low[k]+=f*band[k];v+=band[k]*(1-.17*k);
   }
   out[i]=(float)v;
  }
  return seamless(drive(out,1.6f),extra);
 }
 // Tread lifting a film of water: a bright, slightly fluttering rush.
 private static float[] hiss(Random random){
  int extra=RATE/4;float[] out=new float[RATE*2+extra];
  double low=0,band=0,low2=0,band2=0,level=1;
  for(int i=0;i<out.length;i++){
   double n=random.nextDouble()*2-1,f=2*Math.sin(Math.PI*1150/RATE),g=2*Math.sin(Math.PI*2700/RATE);
   double high=n-low-1.2*band;band+=f*high;low+=f*band;
   double high2=n-low2-1.3*band2;band2+=g*high2;low2+=g*band2;
   level+=((.70+.30*random.nextDouble())-level)*.006;
   out[i]=(float)((low*.55+band*.75+band2*.28)*level);
  }
  return seamless(out,extra);
 }
 // Rain on the roof and the street: a soft bed with single drops on top.
 private static float[] rainfall(Random random){
  int extra=RATE/4;float[] out=new float[RATE*3+extra];
  double low=0,band=0;
  for(int i=0;i<out.length;i++){
   double n=random.nextDouble()*2-1,f=2*Math.sin(Math.PI*2100/RATE),high=n-low-1.4*band;
   band+=f*high;low+=f*band;out[i]+=(float)(band*.26+low*.12);
  }
  for(int k=0;k<620;k++){
   int at=random.nextInt(out.length-1200);
   double hz=1100+2900*random.nextDouble(),amp=.05+.30*Math.pow(random.nextDouble(),4),fall=260+500*random.nextDouble();
   for(int i=0;i<1100;i++){double t=i/(double)RATE;out[at+i]+=(float)(amp*Math.sin(2*Math.PI*hz*t)*Math.exp(-t*fall));}
  }
  return seamless(out,extra);
 }
 // A wheel through a puddle: a low slap, then water flung and falling back.
 private static float[] splash(Random random){
  float[] out=new float[RATE*85/100];
  double low=0,band=0;
  for(int i=0;i<out.length;i++){
   double t=i/(double)RATE,hz=700+3300*Math.min(1,t*7)*Math.exp(-t*1.6),f=2*Math.sin(Math.PI*Math.min(hz,6000)/RATE);
   double n=random.nextDouble()*2-1,high=n-low-1.05*band;band+=f*high;low+=f*band;
   out[i]=(float)(band*Math.min(1,t*60)*(Math.exp(-t*5.2)+.30*Math.exp(-Math.pow((t-.42)*6,2)))
    +.55*Math.sin(2*Math.PI*(118-60*t)*t)*Math.exp(-t*26));
  }
  for(int k=0;k<70;k++){
   int at=(int)(RATE*(.16+.52*random.nextDouble()));
   double hz=900+2600*random.nextDouble(),amp=.10*random.nextDouble();
   for(int i=0;i<900&&at+i<out.length;i++){double t=i/(double)RATE;out[at+i]+=(float)(amp*Math.sin(2*Math.PI*hz*(1+t*4)*t)*Math.exp(-t*330));}
  }
  return drive(out,1.3f);
 }
 // A heavy knock with sheet metal in it.
 private static float[] thud(Random random){
  float[] out=new float[RATE*45/100];
  pop(out,0,1.1f,190,26,random);pop(out,(int)(RATE*.021),.7f,420,40,random);pop(out,(int)(RATE*.060),.35f,760,55,random);
  for(int i=0;i<out.length;i++){
   double t=i/(double)RATE;
   out[i]+=(float)(.9*Math.sin(2*Math.PI*(150-120*t)*t)*Math.exp(-t*19)+.10*Math.sin(2*Math.PI*1130*t)*Math.exp(-t*24));
  }
  return drive(out,1.8f);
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
