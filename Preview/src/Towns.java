package tw.neondrive;
import android.content.Context;
import android.os.Handler;
import android.os.Looper;
import java.io.BufferedReader;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.util.ArrayList;
import java.util.List;
import java.util.zip.ZipEntry;
import java.util.zip.ZipFile;
import javax.net.ssl.HttpsURLConnection;

// Cities that do not come with the game. The list and the files lie in the
// branch "maps" of the project; a city is fetched once, when it is chosen, and
// works without a network from then on. index.txt is for 0.76, which does not
// know the towers of Landmarks.h; index2.txt is for 0.77 to 0.79, which know no
// land but green hills.
final class Towns {
 static final String FROM="https://raw.githubusercontent.com/often591-create/game/refs/heads/maps/";
 private static final long LARGEST=96L<<20;
 static final class Town {
  int id;String name="",note="",file="",sha="";long size;
  volatile int percent=-1;volatile String trouble=""; // percent: -1 idle, else how much has arrived.
 }
 interface Done { void ready(Town t); }
 private final Handler main=new Handler(Looper.getMainLooper());
 private final Context app;volatile List<Town> list=new ArrayList<>();private volatile boolean asking;
 volatile Runnable redraw=()->{};
 Towns(Context c){app=c.getApplicationContext();list=read(app.getSharedPreferences("drive",0).getString("towns5",""));}

 // One city per line: number, name, note, file, size, SHA-256, and where it lies: longitude
 // and latitude of the middle, then west, east, south, north in metres, with commas.
 private List<Town> read(String text){
  List<Town> all=new ArrayList<>();List<double[]> where=new ArrayList<>();
  for(String line:text.split("\n")){
   String[] v=line.trim().split("\t");if(v.length<6)continue;
   try{
    Town t=new Town();t.id=Integer.parseInt(v[0]);t.name=v[1];t.note=v[2];t.file=v[3];t.size=Long.parseLong(v[4]);t.sha=v[5].toLowerCase(java.util.Locale.ROOT);
    if(t.id>0&&t.size>0&&t.size<=LARGEST&&t.file.matches("[a-z0-9-]+\\.zip")&&t.sha.matches("[0-9a-f]{64}")){
     for(Town old:list)if(old.id==t.id&&old.percent>=0)t=old;
     if(v.length>6){
      String[] q=v[6].split(",");if(q.length!=6)continue;double[] h=new double[7];h[0]=t.id;for(int i=0;i<6;i++)h[i+1]=Double.parseDouble(q[i]);
      if(!(Math.abs(h[1])<=180&&Math.abs(h[2])<85&&h[3]<h[4]&&h[5]<h[6]&&h[4]-h[3]<40000&&h[6]-h[5]<40000))continue;
      where.add(h);
     }
     all.add(t);
    }
   }catch(NumberFormatException ignored){}
  }
  World.known(where);
  return all;
 }
 private File folder(){File f=new File(app.getFilesDir(),"towns");f.mkdirs();return f;}
 // The name holds the start of the checksum, so a new edition is a new file.
 File file(Town t){return new File(folder(),t.id+"-"+t.sha.substring(0,12)+".zip");}
 boolean here(Town t){return file(t).length()==t.size;}
 Town get(int id){for(Town t:list)if(t.id==id)return t;return null;}
 void refresh(){
  if(asking)return;asking=true;
  new Thread(()->{
   HttpsURLConnection h=null;
   try{
    h=open("index5.txt");ByteArrayOutputStream all=new ByteArrayOutputStream();
    try(InputStream in=h.getInputStream()){byte[] b=new byte[8192];for(int n;(n=in.read(b))>0;){all.write(b,0,n);if(all.size()>65536)throw new IOException("list");}}
    String text=new String(all.toByteArray(),StandardCharsets.UTF_8);List<Town> found=read(text);
    if(!found.isEmpty())main.post(()->{list=found;app.getSharedPreferences("drive",0).edit().putString("towns5",text).apply();redraw.run();});
   }catch(IOException ignored){} // Without a network the last list stays.
   finally{if(h!=null)h.disconnect();asking=false;}
  },"towns").start();
 }
 private static HttpsURLConnection open(String name)throws IOException{
  HttpsURLConnection h=(HttpsURLConnection)new URL(FROM+name).openConnection();h.setConnectTimeout(12000);h.setReadTimeout(20000);
  if(h.getResponseCode()!=200){h.disconnect();throw new IOException("HTTP");}
  return h;
 }
 void fetch(Town t,Done done){
  if(t.percent>=0)return;
  if(here(t)){done.ready(t);return;}
  t.percent=0;t.trouble="";
  new Thread(()->{
   File part=new File(folder(),t.id+".part");HttpsURLConnection h=null;String trouble="";
   try{
    if(folder().getUsableSpace()<t.size+(32L<<20))throw new IllegalStateException("手機空間不足");
    MessageDigest sum=MessageDigest.getInstance("SHA-256");h=open(t.file);long got=0;
    try(InputStream in=h.getInputStream();FileOutputStream out=new FileOutputStream(part)){
     byte[] b=new byte[65536];
     for(int n;(n=in.read(b))>0;){
      got+=n;if(got>t.size)throw new IOException("size");sum.update(b,0,n);out.write(b,0,n);
      int now=(int)(got*100/t.size);if(now!=t.percent){t.percent=now;main.post(redraw);}
     }
    }
    StringBuilder hex=new StringBuilder();for(byte x:sum.digest())hex.append(String.format(java.util.Locale.ROOT,"%02x",x));
    if(got!=t.size||!hex.toString().equals(t.sha))throw new IllegalStateException("檔案不完整，請再試一次");
    // An older edition is no longer needed.
    File[] old=folder().listFiles((d,n)->n.startsWith(t.id+"-"));if(old!=null)for(File f:old)f.delete();
    if(!part.renameTo(file(t)))throw new IOException("rename");
   }catch(IllegalStateException e){trouble=e.getMessage();}
   catch(Exception e){trouble="下載中斷，請檢查網路";}
   finally{if(h!=null)h.disconnect();}
   if(!trouble.isEmpty())part.delete();
   final String said=trouble;
   main.post(()->{t.percent=-1;t.trouble=said;redraw.run();if(said.isEmpty())done.ready(t);});
  },"town").start();
 }
 void remove(Town t){file(t).delete();redraw.run();}

 // What lies in the file of a city.
 static final class Pack {
  byte[] city,map,rail;final List<String> names=new ArrayList<>(),notes=new ArrayList<>();
  float[] places; // Middle and radius of the paved heart, two spare; then x, z, heading, hour, off the road.
 }
 Pack load(Town t){
  try(ZipFile z=new ZipFile(file(t))){
   Pack q=new Pack();q.city=bytes(z,"city.bin");q.map=bytes(z,"map.bin");q.rail=bytes(z,"rail.bin");List<Float> at=new ArrayList<>();
   try(BufferedReader in=new BufferedReader(new InputStreamReader(z.getInputStream(z.getEntry("places.txt")),StandardCharsets.UTF_8))){
    for(String line;(line=in.readLine())!=null;){
     String[] v=line.split("\t");if(v.length<7)continue;
     if(!at.isEmpty()){q.names.add(v[0]);q.notes.add(v[1]);}
     for(int i=2;i<7;i++)at.add(Float.parseFloat(v[i]));
    }
   }
   if(at.size()<10||q.names.size()>100)return null;
   q.places=new float[at.size()];for(int i=0;i<q.places.length;i++)q.places[i]=at.get(i);
   return q;
  }catch(IOException|RuntimeException e){return null;}
 }
 private static byte[] bytes(ZipFile z,String name)throws IOException{
  ZipEntry e=z.getEntry(name);if(e==null||e.getSize()<=0||e.getSize()>200L<<20)throw new IOException(name);
  byte[] b=new byte[(int)e.getSize()];try(InputStream in=z.getInputStream(e)){int n=0;for(int r;n<b.length&&(r=in.read(b,n,b.length-n))>0;)n+=r;if(n<b.length)throw new IOException(name);}
  return b;
 }
}
