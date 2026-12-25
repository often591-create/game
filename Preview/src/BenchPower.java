package tw.neondrive;

import java.util.Locale;

/** Immutable battery sample shared by the sensor, render and export threads. */
final class BenchPower {
 static final int UNKNOWN=Integer.MIN_VALUE,MAX_AGE_MS=2000;
 static final BenchPower EMPTY=new BenchPower(-1,UNKNOWN,0,UNKNOWN,-1,"pending",false);
 final long stamp;
 final int microamps,millivolts,tenths;
 final String state,watts,battery,current;
 final double power;

 BenchPower(long now,int ua,int mv,int temperature,int percent,String status,boolean emulator){
  stamp=now;microamps=ua;millivolts=mv;tenths=temperature;state=status;
  // Android defines negative current as net discharge. Plugged devices
  // can still draw from the battery. That is not their full power draw.
  power=!emulator&&"discharging".equals(status)&&ua!=UNKNOWN&&ua<0&&mv>0?
    -(double)ua*mv/1e9:Double.NaN;
  watts="plugged".equals(status)?"已接電":connected()?"充電中":Double.isFinite(power)?fmt("%.2f W",power):"無讀值";
  current=emulator?"模擬器":ua==UNKNOWN||ua==0?"無讀值":fmt("%+.1f mA",ua*.001);
  String level=percent>=0&&percent<=100?percent+"%":"";
  String temp=temperature==UNKNOWN?"":fmt("%.1f°C",temperature*.1);
  String label=(level+"   "+temp).trim();
  battery=label.isEmpty()?"無讀值":label;
 }
 private static String fmt(String format,Object...args){return String.format(Locale.US,format,args);}
 boolean connected(){return "plugged".equals(state)||"charging".equals(state);}
 boolean fresh(int age){return age>=0&&age<=MAX_AGE_MS;}
 double frame(int age,float ms){return fresh(age)?power*ms:Double.NaN;}

 // Ignore the initial sensor startup without projecting a reading backward.
 // A single later gap, connection or invalid reading invalidates the mean.
 static final class Total {
  int frames,temperature=UNKNOWN;
  double millijoules,measuredMs;
  boolean connected,missing;
  void add(BenchPower sample,int age,float ms,float elapsed){
   connected|=sample.connected();
   if(sample.fresh(age)&&sample.tenths!=UNKNOWN)temperature=sample.tenths;
   double mj=sample.frame(age,ms);
   if(Double.isFinite(mj)){
    millijoules+=mj;measuredMs+=ms;frames++;
   }else if(frames!=0||elapsed>1||!"pending".equals(sample.state))missing=true;
  }
  String summary(boolean emulator){
   if(emulator)return "模擬器 · 能耗不可比較";
   if(connected)return "已接電 · 能耗不可比較";
   if(missing||frames==0||measuredMs<59000)return "放電讀值不足 · 能耗不可比較";
   return fmt("整機 %.2f W · %.1f mJ/幀",millijoules/measuredMs,millijoules/frames)+
     (temperature==UNKNOWN?"":fmt(" · %.1f°C",temperature*.1));
  }
 }
}
