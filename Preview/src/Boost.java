package tw.neondrive;
import android.content.Context;
import android.os.Build;
import android.os.PerformanceHintManager;
import android.os.WorkDuration;
// Tells Android how long a frame takes and how long it may take. Without it the
// system sees a thread that mostly waits and keeps the clocks low, which is the
// very thing that makes it wait. Everything here is a request; a phone without
// the service runs as before.
final class Boost {
 private PerformanceHintManager.Session session;
 private Object work;
 private long target,last;
 private float gpu;
 void begin(Context c){
  try{android.os.Process.setThreadPriority(android.os.Process.THREAD_PRIORITY_URGENT_DISPLAY);}
  catch(SecurityException|IllegalArgumentException ignored){}
  if(Build.VERSION.SDK_INT<31)return;
  try{
   PerformanceHintManager m=c.getSystemService(PerformanceHintManager.class);
   if(m==null)return;
   target=goal(0);
   session=m.createHintSession(new int[]{android.os.Process.myTid()},target);
   if(session!=null&&Build.VERSION.SDK_INT>=35){session.setPreferPowerEfficiency(false);work=new WorkDuration();}
  }catch(RuntimeException e){session=null;}
 }
 // Without a limit 75 frames a second are asked for: enough to stay clear of
 // 60, not so much that the phone heats up and slows down altogether.
 static long goal(int cap){return 1000000000L/(cap>0?cap:75);}
 // How long the GPU was busy is only known while the game waits for it. Then it
 // took the whole step; otherwise the estimate sinks until it matters again. On
 // phones most of that wait is spent handing over the picture, not at the fence.
 static float busy(float before,float step,float waited){
  return waited>1.2f?Math.min(100,step):Math.min(before*.97f,step);
 }
 // from: when the frame began. waited, acquired and shown in milliseconds.
 void frame(long from,int cap,float waited,float acquired,float shown){
  if(session==null)return;
  final long end=System.nanoTime(),since=last==0?end-from:end-last;last=end;
  // The first frame after a pause says nothing about the work.
  if(since>200000000L||since<=0){gpu=0;return;}
  try{
   final long want=goal(cap);
   if(want!=target){target=want;session.updateTargetWorkDuration(want);}
   gpu=busy(gpu,(end-from)*1e-6f,waited+acquired+shown);
   final long cpu=Math.max(100000L,end-from-(long)((waited+acquired+shown)*1e6f)),graphics=(long)(gpu*1e6f);
   if(Build.VERSION.SDK_INT>=35&&work!=null)detailed(end,cpu,graphics);
   else session.reportActualWorkDuration(Math.max(cpu,graphics));
  }catch(RuntimeException e){end();}
 }
 private void detailed(long end,long cpu,long graphics){
  final long total=Math.max(cpu,graphics);final WorkDuration w=(WorkDuration)work;
  w.setWorkPeriodStartTimestampNanos(Math.max(1,end-total));
  w.setActualTotalDurationNanos(total);w.setActualCpuDurationNanos(cpu);w.setActualGpuDurationNanos(graphics);
  session.reportActualWorkDuration(w);
 }
 void end(){
  final PerformanceHintManager.Session s=session;session=null;last=0;
  if(s!=null)try{s.close();}catch(RuntimeException ignored){}
 }
}
