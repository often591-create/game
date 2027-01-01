package tw.neondrive;
import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileNotFoundException;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.util.Arrays;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.atomic.AtomicInteger;
import javax.net.ssl.HttpsURLConnection;
import org.json.JSONObject;

// Fetches the map tiles the world is made of, and keeps them on the phone.
// Which ones are wanted comes from the native side (WorldStream.h); how they
// become streets and houses is in WorldBuild.h.
final class World {
 static final int TOWN=1000; // The town number of the world.
 static final String CREDIT="OpenFreeMap · © OpenMapTiles · © OpenStreetMap 貢獻者 · 地形 Terrain Tiles（Mapzen／AWS；SRTM、GMTED、ETOPO1）";
 static final String AGENT="NeonDrive/1.0 (Android game; https://github.com/often591-create/game)";
 private static final String TILEJSON="https://tiles.openfreemap.org/planet";
 private static final String TERRAIN="https://elevation-tiles-prod.s3.amazonaws.com/terrarium/";
 private static final long KEEP=1500L<<20;
 private static final int AT_ONCE=12;

 // The hand-made cities of Tests/Tools/cities.py: town number, longitude and
 // latitude of the middle, then west, east, south, north in metres.
 // More come with the list of cities, see Towns.java.
 private static final double[][] FIRST={
  {0,106.5772,29.5575,-9000,7000,-6500,6500},{1,121.5180,25.0478,-4000,6500,-4500,5000},{2,139.7671,35.6812,-6500,4500,-5500,3750},
  {3,126.9780,37.5663,-5500,5500,-8500,2000},{4,121.4998,31.2397,-6000,5500,-5500,4500},{5,114.1694,22.2900,-6000,5000,-4500,4500},
  {6,126.6170,45.7740,-5000,5500,-5500,4500},{7,81.2300,44.5300,-4875,10500,-6500,8500},{8,90.2130,42.8500,-7000,7000,-7500,5500},
  {9,119.7400,49.2150,-7000,7000,-6500,6500},{10,138.7560,35.5000,-6500,5500,-16750,3000}};
 static volatile double[][] HAND=FIRST;
 static void known(java.util.List<double[]> more){
  java.util.TreeMap<Integer,double[]> all=new java.util.TreeMap<>();for(double[] h:FIRST)all.put((int)h[0],h);for(double[] h:more)all.put((int)h[0],h);
  HAND=all.values().toArray(new double[0][]);
 }
 // Metres of a hand-made city, as in its file, for a spot on the globe.
 static float[] local(double[] h,double lon,double lat){return new float[]{(float)((lon-h[1])*111320*Math.cos(Math.toRadians(h[2]))),(float)((lat-h[2])*110860)};}
 static double[] globe(double[] h,double x,double z){return new double[]{h[1]+x/(111320*Math.cos(Math.toRadians(h[2]))),h[2]+z/110860};}
 // The hand-made city in whose range a spot lies, at least `margin` metres inside it.
 static double[] hand(double lon,double lat,double margin){
  for(double[] h:HAND){float[] q=local(h,lon,lat);if(q[0]>h[3]+margin&&q[0]<h[4]-margin&&q[1]>h[5]+margin&&q[1]<h[6]-margin)return h;}
  return null;
 }
 static double[] handOf(int id){for(double[] h:HAND)if((int)h[0]==id)return h;return null;}

 private final File folder,pictures;
 private final ExecutorService pool=Executors.newFixedThreadPool(AT_ONCE,r->{Thread t=new Thread(r,"tiles");t.setPriority(Thread.NORM_PRIORITY-1);return t;});
 private final ConcurrentHashMap<Long,Boolean> busy=new ConcurrentHashMap<>();
 private final ConcurrentHashMap<Long,Long> refused=new ConcurrentHashMap<>(); // When a key may be tried again.
 private final AtomicInteger flying=new AtomicInteger();
 private volatile String base="";private volatile long baseAsked;
 volatile String trouble="";

 World(Context c){
  folder=new File(c.getFilesDir(),"world");folder.mkdirs();pictures=new File(c.getCacheDir(),"atlas");pictures.mkdirs();
  Thread t=new Thread(this::trim,"trim");t.setPriority(Thread.MIN_PRIORITY);t.start();
 }
 String path(){return folder.getPath();}
 File pictures(){return pictures;}
 private File file(long key){
  int z=(int)(key>>>56),x=(int)(key>>>28&0xfffffff),y=(int)(key&0xfffffff);
  return new File(folder,z==14?"v14_"+x+"_"+y+".pbf":"t"+z+"_"+x+"_"+y+".hgt");
 }
 private static long key(int z,int x,int y){return (long)z<<56|(long)x<<28|y;}
 // Everything a start at this spot reads: the same list as the native side makes.
 static long[] around(double lon,double lat,int radius){
  int n=1<<14;double s=Math.toRadians(lat),t=Math.tan(s);
  int x=(int)((lon+180)/360*n),y=(int)((1-Math.log(t+Math.sqrt(t*t+1))/Math.PI)/2*n);
  java.util.LinkedHashSet<Long> all=new java.util.LinkedHashSet<>();
  all.add(key(14,x,y));all.add(key(12,x>>2,y>>2));
  for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++)all.add(key(9,(x>>5)+i,(y>>5)+j));
  for(int r=0;r<=radius;r++)for(int i=-r;i<=r;i++)for(int j=-r;j<=r;j++)if(Math.max(Math.abs(i),Math.abs(j))==r){all.add(key(14,x+i,y+j));all.add(key(12,x+i>>2,y+j>>2));}
  long[] out=new long[all.size()];int i=0;for(long k:all)out[i++]=k;return out;
 }
 boolean has(long[] keys){for(long k:keys)if(!file(k).exists())return false;return true;}
 // One turn: start on whatever is wanted and missing, the nearest first.
 // Returns how many of them are not yet here.
 synchronized int pump(long[] wanted){
  int missing=0;long now=System.currentTimeMillis();
  for(long key:wanted){
   if(file(key).exists())continue;missing++;
   if(flying.get()>=AT_ONCE||busy.containsKey(key))continue;
   Long later=refused.get(key);if(later!=null&&later>now)continue;
   busy.put(key,true);flying.incrementAndGet();
   pool.execute(()->{
    try{fetch(key);trouble="";refused.remove(key);}
    catch(Exception e){trouble="地圖下載失敗，請檢查網路（"+e.getClass().getSimpleName()+"）";refused.put(key,System.currentTimeMillis()+4000);}
    finally{busy.remove(key);flying.decrementAndGet();}
   });
  }
  return missing;
 }
 static byte[] get(String url,int most)throws IOException{
  HttpsURLConnection h=(HttpsURLConnection)new URL(url).openConnection();
  h.setConnectTimeout(10000);h.setReadTimeout(20000);h.setRequestProperty("User-Agent",AGENT);
  try{
   int code=h.getResponseCode();
   if(code==204||code==404)return new byte[0];
   if(code!=200)throw new IOException("HTTP "+code);
   ByteArrayOutputStream all=new ByteArrayOutputStream(65536);
   try(InputStream in=h.getInputStream()){byte[] b=new byte[65536];for(int n;(n=in.read(b))>0;){all.write(b,0,n);if(all.size()>most)throw new IOException("size");}}
   return all.toByteArray();
  }finally{h.disconnect();}
 }
 // Where today's tiles are; the address holds the date of the edition.
 private synchronized String base()throws IOException{
  if(!base.isEmpty()&&System.currentTimeMillis()-baseAsked<6*3600*1000L)return base;
  try{
   String url=new JSONObject(new String(get(TILEJSON,4<<20),StandardCharsets.UTF_8)).getJSONArray("tiles").getString(0);
   if(!url.startsWith("https://tiles.openfreemap.org/"))throw new IOException("address");
   base=url;baseAsked=System.currentTimeMillis();
  }catch(org.json.JSONException e){throw new IOException(e);}
  return base;
 }
 private void fetch(long key)throws IOException{
  int z=(int)(key>>>56),x=(int)(key>>>28&0xfffffff),y=(int)(key&0xfffffff);byte[] data;
  if(z==14)data=get(base().replace("{z}","14").replace("{x}",""+x).replace("{y}",""+y),16<<20);
  else{
   data=get(TERRAIN+z+"/"+x+"/"+y+".png",4<<20);
   if(data.length>0)data=heights(data);
  }
  save(file(key),data);
 }
 static void save(File to,byte[] data)throws IOException{
  File part=new File(to.getPath()+".part");
  try(FileOutputStream out=new FileOutputStream(part)){out.write(data);}
  if(!part.renameTo(to))throw new IOException("rename");
 }
 // Terrarium PNG to 256x256 little-endian metres.
 private static byte[] heights(byte[] png)throws IOException{
  BitmapFactory.Options o=new BitmapFactory.Options();o.inPreferredConfig=Bitmap.Config.ARGB_8888;o.inScaled=false;
  Bitmap b=BitmapFactory.decodeByteArray(png,0,png.length,o);
  if(b==null||b.getWidth()!=256||b.getHeight()!=256)throw new IOException("terrain");
  int[] p=new int[65536];b.getPixels(p,0,256,0,0,256,256);b.recycle();byte[] out=new byte[131072];
  for(int i=0;i<65536;i++){int m=(p[i]>>16&255)*256+(p[i]>>8&255)-32768+((p[i]&255)>127?1:0);out[2*i]=(byte)m;out[2*i+1]=(byte)(m>>8);}
  return out;
 }
 // The oldest go when the store grows too large.
 private void trim(){
  File[] all=folder.listFiles();if(all==null)return;long total=0;
  for(File f:all){if(f.getName().endsWith(".part"))f.delete();else total+=f.length();}
  if(total<=KEEP)return;
  long[] when=new long[all.length];for(int i=0;i<all.length;i++)when[i]=all[i].lastModified();long[] sorted=when.clone();Arrays.sort(sorted);
  long cut=sorted[sorted.length/3];
  for(int i=0;i<all.length;i++)if(when[i]<=cut)all[i].delete();
 }
}
