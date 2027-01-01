package tw.neondrive;final class World{static final int TOWN=1000; static final double[][] HAND={
  {0,106.5772,29.5575,-9000,7000,-6500,6500},{1,121.5180,25.0478,-4000,6500,-4500,5000},{2,139.7671,35.6812,-6500,4500,-5500,3750},
  {3,126.9780,37.5663,-5500,5500,-8500,2000},{4,121.4998,31.2397,-6000,5500,-5500,4500},{5,114.1694,22.2900,-6000,5000,-4500,4500},
  {6,126.6170,45.7740,-5000,5500,-5500,4500},{7,81.2300,44.5300,-4875,10500,-6500,8500},{8,90.2130,42.8500,-7000,7000,-7500,5500},
  {9,119.7400,49.2150,-7000,7000,-6500,6500},{10,138.7560,35.5000,-6500,5500,-16750,3000}};
 // Metres of a hand-made city, as in its file, for a spot on the globe.
 static float[] local(double[] h,double lon,double lat){return new float[]{(float)((lon-h[1])*111320*Math.cos(Math.toRadians(h[2]))),(float)((lat-h[2])*110860)};}
 static double[] globe(double[] h,double x,double z){return new double[]{h[1]+x/(111320*Math.cos(Math.toRadians(h[2]))),h[2]+z/110860};}
 // The hand-made city in whose range a spot lies, at least `margin` metres inside it.
 static double[] hand(double lon,double lat,double margin){
  for(double[] h:HAND){float[] q=local(h,lon,lat);if(q[0]>h[3]+margin&&q[0]<h[4]-margin&&q[1]>h[5]+margin&&q[1]<h[6]-margin)return h;}
  return null;
 }
 static double[] handOf(int id){for(double[] h:HAND)if((int)h[0]==id)return h;return null;}


static byte[] get(String u,int m)throws java.io.IOException{if(!Boolean.getBoolean("net"))throw new java.io.IOException();java.net.URLConnection c=new java.net.URL(u).openConnection();c.setRequestProperty("User-Agent","map-page-preview/1.0");try(java.io.InputStream i=c.getInputStream()){java.io.ByteArrayOutputStream o=new java.io.ByteArrayOutputStream();byte[] b=new byte[65536];for(int n;(n=i.read(b))>0;)o.write(b,0,n);return o.toByteArray();}}
static void save(java.io.File f,byte[] d)throws java.io.IOException{java.nio.file.Files.write(f.toPath(),d);}}