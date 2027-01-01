package tw.neondrive;

import android.app.Activity;
import android.app.PendingIntent;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.content.pm.PackageInstaller;
import android.net.ConnectivityManager;
import android.net.Uri;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import javax.net.ssl.HttpsURLConnection;
import org.json.JSONArray;
import org.json.JSONObject;

// A newer version of the game, from the same place as the releases: looked for once at
// the start, fetched ahead on a network that costs nothing, and put in place by Android
// itself when the player says so. Android only takes it with the same signature, and the
// file has to match the checksum of the release. Drafts are not seen: only what was published.
final class Update {
 static final String FROM="https://api.github.com/repos/often591-create/game/releases?per_page=12",FILES="https://github.com/often591-create/game/releases/download/";
 static final int NONE=0,FOUND=1,LOADING=2,READY=3,PUTTING=4;
 private final Activity app;private final Runnable redraw;private final Handler main=new Handler(Looper.getMainLooper());
 volatile int state=NONE,percent;volatile String version="",trouble="";
 private volatile String apk="",sums="";private volatile long size;private boolean asked,waiting;private BroadcastReceiver ear;
 Update(Activity a,Runnable r){app=a;redraw=r;}

 // 1.8 comes after 1.72, and 1.10 is 1.1: the numbers of this game are decimals.
 static double number(String v){try{return Double.parseDouble(v.startsWith("v")?v.substring(1):v);}catch(NumberFormatException e){return 0;}}
 // The newest published one of the list that is newer than `own`: version, file, checksum file, size. Null: none.
 static String[] newest(String json,String own)throws org.json.JSONException{
  JSONArray all=new JSONArray(json);String[] best=null;double most=number(own);
  for(int i=0;i<all.length();i++){
   JSONObject r=all.getJSONObject(i);if(r.optBoolean("draft"))continue;double n=number(r.optString("tag_name"));if(n<=most)continue;
   String file="",sum="";long bytes=0;JSONArray parts=r.optJSONArray("assets");
   for(int k=0;parts!=null&&k<parts.length();k++){JSONObject a=parts.getJSONObject(k);String name=a.optString("name"),url=a.optString("browser_download_url");if(!url.startsWith(FILES))continue;
    if(name.endsWith(".apk")){file=url;bytes=a.optLong("size");}else if(name.equals("SHA256SUMS.txt"))sum=url;}
   if(file.isEmpty()||sum.isEmpty()||bytes<1||bytes>400L<<20)continue;
   most=n;best=new String[]{r.optString("tag_name").substring(1),file,sum,String.valueOf(bytes)};
  }
  return best;
 }
 private String own(){try{return app.getPackageManager().getPackageInfo(app.getPackageName(),0).versionName;}catch(Exception e){return "9999";}}
 private File file(){return new File(app.getCacheDir(),"update-"+version+".apk");}
 private static HttpsURLConnection open(String url)throws IOException{
  HttpsURLConnection h=(HttpsURLConnection)new URL(url).openConnection();h.setConnectTimeout(12000);h.setReadTimeout(25000);h.setRequestProperty("User-Agent","NeonDrive");
  if(h.getResponseCode()!=200){h.disconnect();throw new IOException("HTTP");}
  return h;
 }
 private static String text(String url,int most)throws IOException{
  HttpsURLConnection h=open(url);ByteArrayOutputStream all=new ByteArrayOutputStream();
  try(InputStream in=h.getInputStream()){byte[] b=new byte[8192];for(int n;(n=in.read(b))>0;){all.write(b,0,n);if(all.size()>most)throw new IOException("long");}}finally{h.disconnect();}
  return new String(all.toByteArray(),StandardCharsets.UTF_8);
 }
 void look(){
  if(asked)return;asked=true;
  new Thread(()->{
   try{
    String[] q=newest(text(FROM,1<<20),own());
    File[] old=app.getCacheDir().listFiles((d,n)->n.startsWith("update-"));if(old!=null)for(File f:old)if(q==null||!f.getName().equals("update-"+q[0]+".apk"))f.delete();
    if(q==null)return;
    version=q[0];apk=q[1];sums=q[2];size=Long.parseLong(q[3]);state=file().length()==size?READY:FOUND;main.post(redraw);
    ConnectivityManager net=(ConnectivityManager)app.getSystemService(Context.CONNECTIVITY_SERVICE);
    if(state==FOUND&&net!=null&&!net.isActiveNetworkMetered())main.post(()->fetch(false));
   }catch(Exception ignored){asked=false;} // Without a network: at the next start.
  },"update").start();
 }
 // What the button says.
 String line(){return !trouble.isEmpty()?trouble:state==FOUND?"更新到 "+version+"  ·  "+Math.max(1,size>>20)+" MB":state==LOADING?"下載 "+version+"  ·  "+percent+"%":state==READY?"安裝 "+version:state==PUTTING?"安裝中…":"";}
 void press(){
  trouble="";
  if(state==FOUND)fetch(true);else if(state==LOADING)waiting=true;else if(state==READY)put();
  redraw.run();
 }
 private void fetch(boolean then){
  if(state!=FOUND)return;state=LOADING;percent=0;waiting=then;final File to=file(),part=new File(app.getCacheDir(),"update-part");
  new Thread(()->{
   String said="";HttpsURLConnection h=null;
   try{
    if(app.getCacheDir().getUsableSpace()<size*2+(64L<<20))throw new IllegalStateException("手機空間不足");
    String want=text(sums,4096).trim().split("\\s+")[0];MessageDigest sum=MessageDigest.getInstance("SHA-256");h=open(apk);long got=0;
    try(InputStream in=h.getInputStream();FileOutputStream out=new FileOutputStream(part)){
     byte[] b=new byte[65536];for(int n;(n=in.read(b))>0;){got+=n;if(got>size)throw new IOException("size");sum.update(b,0,n);out.write(b,0,n);int now=(int)(got*100/size);if(now!=percent){percent=now;main.post(redraw);}}
    }
    StringBuilder hex=new StringBuilder();for(byte x:sum.digest())hex.append(String.format(java.util.Locale.ROOT,"%02x",x));
    if(got!=size||!hex.toString().equalsIgnoreCase(want))throw new IllegalStateException("檔案不完整，再按一次");
    if(!part.renameTo(to))throw new IOException("rename");
   }catch(IllegalStateException e){said=e.getMessage();}catch(Exception e){said="下載中斷，再按一次";}finally{if(h!=null)h.disconnect();}
   if(!said.isEmpty())part.delete();final String word=said;
   main.post(()->{state=word.isEmpty()?READY:FOUND;if(waiting){trouble=word;if(word.isEmpty())put();}redraw.run();});
  },"update").start();
 }
 private void put(){
  if(!app.getPackageManager().canRequestPackageInstalls()){ // Once: the player lets the game do this.
   trouble="請允許安裝，再按一次";
   try{app.startActivity(new Intent(android.provider.Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES,Uri.parse("package:"+app.getPackageName())));}catch(Exception e){trouble="這支手機不讓遊戲安裝更新";}
   return;
  }
  state=PUTTING;
  final String action=app.getPackageName()+".UPDATED";
  if(ear==null){
   ear=new BroadcastReceiver(){@Override public void onReceive(Context c,Intent i){
    int how=i.getIntExtra(PackageInstaller.EXTRA_STATUS,PackageInstaller.STATUS_FAILURE);
    if(how==PackageInstaller.STATUS_PENDING_USER_ACTION){
     Intent ask=i.getParcelableExtra(Intent.EXTRA_INTENT);
     try{app.startActivity(ask);state=READY;}catch(Exception e){state=READY;trouble="打不開安裝畫面";}
    }else if(how!=PackageInstaller.STATUS_SUCCESS){state=READY;trouble=how==PackageInstaller.STATUS_FAILURE_ABORTED?"":how==PackageInstaller.STATUS_FAILURE_CONFLICT||how==PackageInstaller.STATUS_FAILURE_INCOMPATIBLE?"簽章不同，裝不上去":"安裝沒有成功，再按一次";}
    redraw.run();
   }};
   if(Build.VERSION.SDK_INT>=33)app.registerReceiver(ear,new IntentFilter(action),Context.RECEIVER_NOT_EXPORTED);else app.registerReceiver(ear,new IntentFilter(action));
  }
  final File from=file();
  new Thread(()->{
   try{
    PackageInstaller box=app.getPackageManager().getPackageInstaller();PackageInstaller.SessionParams how=new PackageInstaller.SessionParams(PackageInstaller.SessionParams.MODE_FULL_INSTALL);
    how.setAppPackageName(app.getPackageName());how.setSize(from.length());if(Build.VERSION.SDK_INT>=31)how.setRequireUserAction(PackageInstaller.SessionParams.USER_ACTION_NOT_REQUIRED);
    int id=box.createSession(how);
    try(PackageInstaller.Session s=box.openSession(id)){
     try(InputStream in=new FileInputStream(from);OutputStream out=s.openWrite("game",0,from.length())){byte[] b=new byte[65536];for(int n;(n=in.read(b))>0;)out.write(b,0,n);s.fsync(out);}
     s.commit(PendingIntent.getBroadcast(app,id,new Intent(action).setPackage(app.getPackageName()),PendingIntent.FLAG_UPDATE_CURRENT|(Build.VERSION.SDK_INT>=31?PendingIntent.FLAG_MUTABLE:0)).getIntentSender());
    }
   }catch(Exception e){main.post(()->{state=READY;trouble="安裝沒有成功，再按一次";redraw.run();});}
  },"update").start();
 }
 void close(){if(ear!=null)try{app.unregisterReceiver(ear);}catch(IllegalArgumentException ignored){}ear=null;}
}
