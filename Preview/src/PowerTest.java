package tw.neondrive;

import android.content.SharedPreferences;
import java.util.Locale;

/**
 * Mean battery power over one hands-free drive of a fixed road. The warm-up is
 * left out, so loading and the clock ramp of the previous screen do not count.
 */
final class PowerTest {
 static final int WARMUP=20,LENGTH=300;
 volatile boolean active;
 volatile String[] result;
 private float elapsed,measured;
 private int frames,samples,first,last;
 private double watts;
 private long stamp;
 private boolean plugged;

 synchronized void begin(){
  elapsed=measured=0;frames=samples=0;watts=0;stamp=0;plugged=false;
  first=last=BenchPower.UNKNOWN;result=null;active=true;
 }
 synchronized void cancel(){active=false;}
 synchronized int seconds(){return (int)Math.max(0,elapsed-WARMUP);}
 synchronized boolean warming(){return elapsed<WARMUP;}
 synchronized double mean(){return samples==0?Double.NaN:watts/samples;}

 /** Render thread, once per frame. Returns true when the drive is over. */
 synchronized boolean frame(float ms){
  if(!active||!(ms>0)||ms>2000)return false;
  elapsed+=ms*.001f;
  if(elapsed>=WARMUP){measured+=ms*.001f;frames++;}
  return measured>=LENGTH;
 }
 /** Sensor thread, about once per second. */
 synchronized void reading(BenchPower b){
  if(!active||elapsed<WARMUP||b.stamp<=stamp)return;
  stamp=b.stamp;
  plugged|=b.connected();
  if(b.tenths!=BenchPower.UNKNOWN){if(first==BenchPower.UNKNOWN)first=b.tenths;last=b.tenths;}
  if(Double.isFinite(b.power)){watts+=b.power;samples++;}
 }
 synchronized void finish(SharedPreferences store,String setup){
  active=false;
  final float fps=measured>0?frames/measured:0;
  if(plugged||samples<LENGTH/2){
   result=new String[]{"—",String.format(Locale.US,"%.1f",fps),plugged?"測試中接了電源，功耗不能算":"電池讀值不足，功耗不能算",setup,""};
   return;
  }
  final double mean=watts/samples;
  String before=store.getString("powerLast","");
  String temperature=first==BenchPower.UNKNOWN?"":String.format(Locale.US,"   ·   電池 %.1f → %.1f°C",first*.1,last*.1);
  result=new String[]{String.format(Locale.US,"%.2f",mean),String.format(Locale.US,"%.1f",fps),
   String.format(Locale.US,"每幀 %.1f mJ%s",fps>0?mean*1000/fps:0,temperature),setup,
   before.isEmpty()?"這是第一次測試，之後會和這次比較":"上次  "+before};
  store.edit().putString("powerLast",String.format(Locale.US,"%.2f W  ·  %.1f FPS  ·  %s",mean,fps,setup)).apply();
 }
}
