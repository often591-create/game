package tw.neondrive;

import android.content.ContentResolver;
import android.content.ContentValues;
import android.content.Intent;
import android.content.IntentFilter;
import android.net.Uri;
import android.os.BatteryManager;
import android.os.Build;
import android.os.Environment;
import android.os.SystemClock;
import android.provider.MediaStore;
import android.util.Log;
import java.io.BufferedWriter;
import java.io.IOException;
import java.io.OutputStream;
import java.io.OutputStreamWriter;
import java.nio.charset.StandardCharsets;
import java.util.concurrent.RejectedExecutionException;

/** One local benchmark report. Only an explicit export creates a file. */
final class BenchLog {
 private static final String EXPORT="匯出 CSV";
 private static final String HEADER="frame,elapsed_s,frame_ms,width_px,height_px,rt_mode,rt_supported,traffic,adaptive,cpu_load,gpu_load,power,battery"+
   ",battery_current_ua,battery_voltage_mv,battery_temp_c,battery_state,sample_age_ms,frame_mj"+
   ",fps_cap,traffic_mode,weather,car,camera,lamps,audio,auto_clock,game_hour,distance_m,rain,workload,version,device,emulator,referenceTest\r\n";
 private static final boolean EMULATOR=Build.HARDWARE.contains("goldfish")||Build.HARDWARE.contains("ranchu")||
   Build.FINGERPRINT.startsWith("generic")||Build.PRODUCT.startsWith("sdk_")||Build.MODEL.contains("Emulator");
 volatile String label=EXPORT;
 volatile String current="—",frameEnergy="—",summary="—";
 private volatile BenchPower latest=BenchPower.EMPTY;
 BenchPower reading(){return latest;}
 private Report recording,ready;

 void clearBattery(Main host){
  latest=BenchPower.EMPTY;
  host.watts=host.battery=current=frameEnergy="—";
 }
 // Only the existing scheduled sensor thread performs Android IPC.
 void pollBattery(Main host){
  int absent=BenchPower.UNKNOWN;
  int mv=0,ua=absent,temp=absent,percent=-1;
  String state="unknown";
  try{
   Intent t=host.registerReceiver(null,new IntentFilter(Intent.ACTION_BATTERY_CHANGED));
   if(t!=null&&t.getBooleanExtra(BatteryManager.EXTRA_PRESENT,true)){
    int plugged=t.getIntExtra(BatteryManager.EXTRA_PLUGGED,-1);
    int status=t.getIntExtra(BatteryManager.EXTRA_STATUS,BatteryManager.BATTERY_STATUS_UNKNOWN);
    if(status==BatteryManager.BATTERY_STATUS_CHARGING)state="charging";
    else if(plugged>0)state="plugged";
    else if(plugged==0&&status==BatteryManager.BATTERY_STATUS_DISCHARGING)state="discharging";
    int level=t.getIntExtra(BatteryManager.EXTRA_LEVEL,-1),scale=t.getIntExtra(BatteryManager.EXTRA_SCALE,0);
    if(level>=0&&level<=scale&&scale>0)percent=(int)(100L*level/scale);
    mv=t.getIntExtra(BatteryManager.EXTRA_VOLTAGE,0);
    temp=t.getIntExtra(BatteryManager.EXTRA_TEMPERATURE,absent);
    BatteryManager manager=host.getSystemService(BatteryManager.class);
    if(manager!=null)ua=manager.getIntProperty(BatteryManager.BATTERY_PROPERTY_CURRENT_NOW);
   }
  }catch(RuntimeException ignored){/* Keep unavailable fields blank. */}
  BenchPower reading=new BenchPower(SystemClock.elapsedRealtime(),ua,mv,temp,percent,state,EMULATOR);
  latest=reading;
  host.battery=reading.battery;host.watts=reading.watts;current=reading.current;
  float fps;
  synchronized(host.values){fps=host.values[0];}
  frameEnergy=Double.isFinite(reading.power)&&fps>0&&!host.paused?
     Main.f("%.1f mJ/幀",reading.power*1000/fps):"無讀值";
 }

 // No per-frame allocation or formatting. Sensor values are immutable
 // strings shared between all frames until the next sensor poll.
 private static final int BLOCK=512,STRIDE=22;
 private static final class Block {
  final float[] numbers=new float[BLOCK*STRIDE];
  final String[] sensors=new String[BLOCK*2];
  final BenchPower[] battery=new BenchPower[BLOCK];
  Block next;
 }
 private static final class Report {
  final Block first=new Block();
  Block tail=first;
  int count;
  boolean writing,saved;
  final BenchPower.Total energy=new BenchPower.Total();

  void append(Main host,float[] s,BenchPower reading){
   int i=count%BLOCK;
   if(i==0&&count>0)tail=tail.next=new Block();
   int n=i*STRIDE,t=i*2;
   float[] a=tail.numbers;
   a[n]=s[15];a[n+1]=s[Main.BENCH_MS];
   a[n+2]=s[11];a[n+3]=s[12];a[n+4]=s[9];a[n+5]=s[10];
   a[n+6]=s[33];a[n+7]=s[13];
   a[n+8]=Main.CAPS[host.capIndex];a[n+9]=s[31];a[n+10]=s[25];
   a[n+11]=host.shownCar;a[n+12]=host.camera;a[n+13]=host.lampMode;
   a[n+14]=host.soundOn?1:0;a[n+15]=s[35];a[n+16]=s[34];
   a[n+17]=s[5];a[n+18]=s[27];a[n+19]=(s[40]==0&&s[7]==0)?1:0;
   int age=reading.stamp<0?-1:(int)Math.min(1000000L,SystemClock.elapsedRealtime()-reading.stamp);
   a[n+20]=age;
   a[n+21]=host.referenceTest?1:0;
   String[] b=tail.sensors;
   b[t]=host.cpuLoad;b[t+1]=host.gpuLoad;
   tail.battery[i]=reading;
   energy.add(reading,age,s[Main.BENCH_MS],s[15]);
   count++;
  }
 }

 // Called only by the renderer. Publish a completed report once, after
 // including the frame that crossed 60 s. Idle report frames add no rows.
 void sample(Main host,float[] s){
  int mode=(int)s[14];
  if(mode==0||mode==1&&s[15]==0){
   if(mode==0&&recording==null&&ready==null)return;
   recording=mode==1?new Report():null;
   synchronized(this){ready=null;label=EXPORT;summary="—";}
   if(mode==1){
    latest=BenchPower.EMPTY;
    try{host.sensors.execute(()->pollBattery(host));}catch(RejectedExecutionException ignored){}
   }
   return;
  }
  if(recording==null)return;
  recording.append(host,s,latest);
  if(mode==2){
   summary=recording.energy.summary(EMULATOR);
   synchronized(this){ready=recording;}
   recording=null;
  }
 }

 void export(Main host){
  final Report report;
  synchronized(this){
   report=ready;
   if(report==null||report.writing||report.saved)return;
   report.writing=true;
   label="寫入中";
  }
  try{
   host.sensors.execute(()->{
    boolean saved=false;
    try{
     String version="unknown";
     try{version=host.getPackageManager().getPackageInfo(host.getPackageName(),0).versionName;}
     catch(android.content.pm.PackageManager.NameNotFoundException ignored){}
     String file=save(host.getContentResolver(),report,version);
     saved=true;
     Log.i("NeonDrive","Bench CSV "+file+" frames="+report.count);
    }catch(IOException|RuntimeException e){
     Log.w("NeonDrive","Bench CSV failed: "+e.getClass().getSimpleName());
    }finally{complete(report,saved);}
   });
  }catch(RejectedExecutionException e){complete(report,false);}
 }
 private synchronized void complete(Report report,boolean saved){
  if(ready!=report)return; // The player may already have started another run.
  report.writing=false;report.saved=saved;
  label=saved?"已存至下載":"重試匯出";
 }

 private static String save(ContentResolver resolver,Report report,String version)throws IOException{
  String name="NeonDrive_Bench_"+System.currentTimeMillis()+".csv";
  ContentValues values=new ContentValues();
  values.put(MediaStore.MediaColumns.DISPLAY_NAME,name);
  values.put(MediaStore.MediaColumns.MIME_TYPE,"text/csv");
  values.put(MediaStore.MediaColumns.RELATIVE_PATH,Environment.DIRECTORY_DOWNLOADS+"/NeonDrive/");
  values.put(MediaStore.MediaColumns.IS_PENDING,1);
  Uri downloads=MediaStore.Downloads.getContentUri(MediaStore.VOLUME_EXTERNAL_PRIMARY);
  Uri item=resolver.insert(downloads,values);
  if(item==null)throw new IOException("No download entry");
  boolean published=false;
  try{
   OutputStream stream=resolver.openOutputStream(item);
   if(stream==null)throw new IOException("No output stream");
   try(BufferedWriter out=new BufferedWriter(new OutputStreamWriter(stream,StandardCharsets.UTF_8))){
    csv(out,report,version);
   }
   values.clear();
   values.put(MediaStore.MediaColumns.IS_PENDING,0);
   if(resolver.update(item,values,null,null)!=1)throw new IOException("Unable to publish");
   published=true;
   return name;
  }finally{
   if(!published)resolver.delete(item,null,null);
  }
 }

 private static void csv(BufferedWriter out,Report report,String version)throws IOException{
  out.write(HEADER);
  // No serial number or persistent device identifier in exported files.
  String device="android"+Build.VERSION.SDK_INT+"_"+Build.MANUFACTURER+"_"+Build.MODEL+"_"+Build.DEVICE;
  String suffix=","+String.valueOf(version).replaceAll("[^a-zA-Z0-9_.]","_")+","+
     device.replaceAll("[^a-zA-Z0-9_.-]","_")+","+(EMULATOR?1:0)+",";
  Block block=report.first;
  StringBuilder row=new StringBuilder(160);
  for(int i=0;i<report.count;i++){
   int index=i%BLOCK,n=index*STRIDE,t=index*2;
   if(index==0&&i>0)block=block.next;
   row.setLength(0);
   row.append(i+1).append(',').append(block.numbers[n]).append(',').append(block.numbers[n+1]);
   for(int j=2;j<8;j++)row.append(',').append((int)block.numbers[n+j]);
   BenchPower reading=block.battery[index];
   int age=(int)block.numbers[n+20];
   boolean valid=reading.fresh(age);
   for(int j=0;j<4;j++){
    String text=j<2?block.sensors[t+j]:!valid?"—":j==2?reading.watts:reading.battery;
    row.append(",\"");
    if(text!=null)row.append(text.replace("\"","\"\""));
    row.append('"');
   }
   row.append(',');
   if(valid&&reading.microamps!=BenchPower.UNKNOWN)row.append(reading.microamps);
   row.append(',');
   if(valid&&reading.millivolts>0)row.append(reading.millivolts);
   row.append(',');
   if(valid&&reading.tenths!=BenchPower.UNKNOWN)row.append(reading.tenths/10f);
   row.append(',').append(age>BenchPower.MAX_AGE_MS?"stale":reading.state).append(',');
   if(age>=0)row.append(age);
   row.append(',');
   double mj=reading.frame(age,block.numbers[n+1]);
   if(Double.isFinite(mj))row.append(mj);
   for(int j=8;j<=15;j++)row.append(',').append((int)block.numbers[n+j]);
   for(int j=16;j<=18;j++)row.append(',').append(block.numbers[n+j]);
   row.append(block.numbers[n+19]==1?",combat60-v2":",other");
   out.write(row.append(suffix).append((int)block.numbers[n+21]).append("\r\n").toString());
  }
 }
}
