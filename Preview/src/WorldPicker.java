package tw.neondrive;
import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Canvas;
import android.graphics.RectF;
import android.graphics.Rect;
import android.os.Handler;
import android.os.Looper;
import java.io.File;
import java.net.URLEncoder;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import org.json.JSONArray;
import org.json.JSONObject;

// The national map: China, Taiwan, Japan and Korea. Pictures are the standard
// tiles of openstreetmap.org, fetched only as they are looked at and kept a
// while, over a plain outline of the land that is always there (Outline);
// search is the built-in list and, for anything else, Nominatim.
final class WorldPicker extends Board {
 static final int NOTHING=-2,BACK=-1,GO=0,SEARCH=1,CITY=2,GUIDE=8,END=9; // None of them may meet the numbers below.
 // The way the navigation has found, as longitude and latitude in turn, and where it leads.
 volatile double[] way={};boolean guiding;double goalLat,goalLon;
 private static final int IN=3,OUT=4,ALL=5,CAR=6,MAP=7,LIST=10; // What else a finger can be on.
 private static final String HERE="目前位置";
 private static final float TILE=192;private static final int LOW=4,HIGH=16,ROWS=7;
 boolean open;volatile String said="";private volatile boolean lost; // No tiles are coming.
 double lat=25.047,lon=121.517;String picked="台北"; // The spot chosen.
 private double cx,cy;private int zoom;private float grow,least=1; // The step of the tiles, and how much larger than that they are drawn: 1 to 2, on the lowest step from `least`, where everything fits.
 // The car, when the page was opened in a drive.
 private boolean driving;private double carLat,carLon;private float carTurn;
 private final File folder;private final Handler main=new Handler(Looper.getMainLooper());
 private final ExecutorService pool=Executors.newFixedThreadPool(2);
 private final java.util.Set<String> busy=java.util.Collections.synchronizedSet(new java.util.HashSet<>());
 private final Map<String,Bitmap> held=new LinkedHashMap<String,Bitmap>(64,.75f,true){protected boolean removeEldestEntry(Map.Entry<String,Bitmap> e){return size()>80;}};
 private List<Gazetteer.Spot> found=new ArrayList<>();
 volatile Runnable redraw=()->{};
 WorldPicker(Context c){folder=new File(c.getCacheDir(),"atlas");folder.mkdirs();whole();suggest();}

 static double x(double lon){return (lon+180)/360;}
 static double y(double lat){double s=Math.toRadians(lat),t=Math.tan(s);return (1-Math.log(t+Math.sqrt(t*t+1))/Math.PI)/2;}
 private static double lonOf(double x){return x*360-180;}
 private static double latOf(double y){return Math.toDegrees(Math.atan(Math.sinh(Math.PI*(1-2*y))));}
 // All of the four countries; place() makes the 0 as large as fits. A little
 // to the left, or the buttons would lie on Hokkaido.
 private void whole(){zoom=LOW;grow=0;cx=(x(73)+x(152))/2;cy=(y(54)+y(17.7))/2;}
 private static String called(double lat,double lon){Gazetteer.Spot s=Gazetteer.near(lat,lon);return Math.hypot(s.lat-lat,(s.lon-lon)*.8)<.08?s.name:s.name+"附近";}
 // Opens around a spot, or where it was left when there is none.
 void show(double atLat,double atLon,String name){open=true;driving=false;span=0;pressed=false;said="";lost=false;if(name!=null){lat=atLat;lon=atLon;picked=name;cx=x(atLon);cy=y(atLat);near(9);}else if(picked.equals(HERE))picked=called(lat,lon);suggest();}
 // Opened in a drive: the whole country, with the car marked.
 void drive(double atLat,double atLon,float turn){
  show(atLat,atLon,HERE);driving=true;carLat=atLat;carLon=atLon;carTurn=turn;whole();
 }
 private void suggest(){
  final double a=lat,o=lon;List<Gazetteer.Spot> all=new ArrayList<>(java.util.Arrays.asList(Gazetteer.ALL));
  all.sort((p,q)->Double.compare(Math.hypot(p.lat-a,(p.lon-o)*.8),Math.hypot(q.lat-a,(q.lon-o)*.8)));
  found=new ArrayList<>(all.subList(0,Math.min(ROWS,all.size())));
 }
 private void choose(Gazetteer.Spot s){lat=s.lat;lon=s.lon;picked=s.name;cx=x(lon);cy=y(lat);near(11);}
 // The list first; whatever it does not know is asked for online.
 void search(String words){
  final String want=words.trim().replace('臺','台');if(want.isEmpty())return;
  List<Gazetteer.Spot> hits=new ArrayList<>();for(Gazetteer.Spot s:Gazetteer.ALL)if(s.name.contains(want)&&hits.size()<ROWS)hits.add(s);
  found=hits;said="搜尋中…";redraw.run();
  final int turn=++asked; // Only the latest search may answer.
  // Not in the pool: there it would wait behind tiles that time out.
  new Thread(()->{
   List<Gazetteer.Spot> more=new ArrayList<>(hits);String trouble="";
   try{
    String url="https://nominatim.openstreetmap.org/search?format=jsonv2&limit="+ROWS+"&countrycodes=cn,tw,jp,kr,hk,mo&accept-language=zh-TW&q="+URLEncoder.encode(want,"UTF-8");
    JSONArray all=new JSONArray(new String(World.get(url,1<<20),StandardCharsets.UTF_8));
    for(int i=0;i<all.length()&&more.size()<ROWS;i++){
     JSONObject q=all.getJSONObject(i);String[] parts=q.optString("display_name").split(", ");
     String name=parts[0]+(parts.length>2?"·"+parts[parts.length>3?parts.length-3:parts.length-2]:"");
     more.add(new Gazetteer.Spot(name,q.getDouble("lat"),q.getDouble("lon")));
    }
   }catch(Exception e){trouble="線上搜尋失敗，只列出內建地點";}
   if(more.isEmpty()&&trouble.isEmpty())trouble="找不到「"+want+"」";
   final String t=trouble;main.post(()->{if(turn!=asked)return;found=more;said=t;if(!more.isEmpty())choose(more.get(0));redraw.run();});
  },"search").start();
 }
 private int asked;
 private Bitmap tile(int z,int tx,int ty){
  final String key=z+"_"+tx+"_"+ty;
  synchronized(held){Bitmap b=held.get(key);if(b!=null)return b;}
  if(busy.size()<8&&busy.add(key))pool.execute(()->{
   try{
    File f=new File(folder,key+".png");
    if(f.length()==0||System.currentTimeMillis()-f.lastModified()>14L*24*3600*1000){
     try{byte[] data=World.get("https://tile.openstreetmap.org/"+z+"/"+tx+"/"+ty+".png",1<<20);if(data.length>0){World.save(f,data);lost=false;}}
     catch(Exception e){if(f.length()==0)throw e;}
    }
    BitmapFactory.Options o=new BitmapFactory.Options();o.inPreferredConfig=Bitmap.Config.RGB_565;
    Bitmap b=BitmapFactory.decodeFile(f.getPath(),o);if(b==null){f.delete();throw new java.io.IOException("picture");} // Spoilt: fetched anew.
    synchronized(held){held.put(key,b);}busy.remove(key);main.post(()->redraw.run());
   }catch(Exception e){
    // Not asked again for a while.
    lost=true;main.post(()->redraw.run());main.postDelayed(()->{busy.remove(key);redraw.run();},5000);
   }
  });
  return null;
 }
 private float left=12,top=12,wide,high;
 private double unit(){return TILE*grow*(1<<zoom);}
 private float px(double lon){return (float)(left+wide/2+(x(lon)-cx)*unit());}
 private float py(double lat){return (float)(top+high/2+(y(lat)-cy)*unit());}
 private void place(float W,float H){
  wide=W-236;high=H-30-top;least=(float)Math.min(1,Math.min(wide/(x(146.5)-x(73)),high/(y(17.7)-y(54)))/TILE/(1<<LOW));
  grow=Math.max(zoom==LOW?least:1,grow);keep();
 }
 // The view stays on the part of the globe that the outline covers.
 private void keep(){double u=unit();cx=within(cx,x(60)+wide/2/u,x(165)-wide/2/u);cy=within(cy,y(62)+high/2/u,y(0)-high/2/u);}
 private static double within(double v,double a,double b){return a>b?(a+b)/2:Math.max(a,Math.min(b,v));}
 private double[] ring=new double[0],cut=ring;
 // Keeps what lies on one side of a line, and returns how many numbers that is.
 private int trim(int n,int axis,double edge,int side){
  int m=0;
  for(int i=0,j=n-2;i<n;j=i,i+=2){
   boolean was=(ring[j+axis]-edge)*side>=0,is=(ring[i+axis]-edge)*side>=0;
   if(was!=is){double f=(edge-ring[j+axis])/(ring[i+axis]-ring[j+axis]);cut[m++]=ring[j]+(ring[i]-ring[j])*f;cut[m++]=ring[j+1]+(ring[i+1]-ring[j+1])*f;}
   if(is){cut[m++]=ring[i];cut[m++]=ring[i+1];}
  }
  double[] o=ring;ring=cut;cut=o;return m;
 }
 // The land without tiles, in the colours of the tiles. Cut to the page first:
 // close up a shore would reach millions of units beyond it.
 private void land(Canvas c){
  double u=unit();path.rewind();
  for(double[] q:Outline.LAND){
   int n=q.length;if(ring.length<n*6){ring=new double[n*6];cut=new double[n*6];}
   for(int i=0;i<n;i+=2){ring[i]=left+wide/2+(q[i]-cx)*u;ring[i+1]=top+high/2+(q[i+1]-cy)*u;}
   n=trim(n,0,left-4,1);n=trim(n,0,left+wide+4,-1);n=trim(n,1,top-4,1);n=trim(n,1,top+high+4,-1);
   for(int i=0;i<n;i+=2)if(i==0)path.moveTo((float)ring[0],(float)ring[1]);else path.lineTo((float)ring[i],(float)ring[i+1]);
   if(n>0)path.close();
  }
  p.setStyle(android.graphics.Paint.Style.FILL);p.setColor(0xfff2efe9);c.drawPath(path,p);
  p.setStyle(android.graphics.Paint.Style.STROKE);p.setStrokeWidth(.8f);p.setColor(0xff7fa9ba);c.drawPath(path,p);
 }
 private static final class Label {Gazetteer.Spot s;float a,b,w;}
 private final List<Label> shown=new ArrayList<>();
 private static final float LETTER=10.5f;
 private boolean covered(Label n,double lon,double lat){return Math.abs(px(lon)-n.a)<12&&Math.abs(py(lat)-n.b)<12;}
 // As many names as fit, the largest first. Those beyond the edge count as
 // well, so that none comes or goes while the map is dragged.
 private void names(Canvas c){
  shown.clear();if(zoom>7)return;
  next:for(Gazetteer.Spot s:Gazetteer.BY_SIZE){
   Label n=new Label();n.s=s;n.a=px(s.lon);n.b=py(s.lat);n.w=s.name.length()*LETTER+7;
   for(Label o:shown)if(n.a<o.a+o.w+9&&o.a<n.a+n.w+9&&Math.abs(n.b-o.b)<17)continue next;
   shown.add(n);
  }
  p.setStrokeJoin(android.graphics.Paint.Join.ROUND);
  for(Label n:shown){
   if(n.a+n.w<left||n.a-4>left+wide||n.b<top-8||n.b>top+high+8)continue;
   box(c,n.a-3,n.b-3,6,6,0xffffffff,3);box(c,n.a-2,n.b-2,4,4,0xff33475c,2);
   float at=n.a+(covered(n,lon,lat)||driving&&covered(n,carLon,carLat)?13:7); // Beside the marker, not under it.
   // A white rim keeps them readable over any tile.
   p.setTypeface(heavy);p.setTextSize(LETTER);p.setTextAlign(L);p.setStyle(android.graphics.Paint.Style.STROKE);p.setStrokeWidth(2.8f);p.setColor(0xe6ffffff);
   c.drawText(n.s.name,at,n.b+3.8f,p);word(c,n.s.name,at,n.b+3.8f,LETTER,0xff16263a,true,L);
  }
 }
 void page(Canvas c,float W,float H){
  place(W,H);c.drawColor(0xff060d19);c.save();c.clipRect(left,top,left+wide,top+high);box(c,left,top,wide,high,0xffaad3df,0);land(c);
  final float side=TILE*grow;double u=unit();double x0=cx-wide/2/u,y0=cy-high/2/u;int n=1<<zoom;
  Rect from=new Rect();RectF to=new RectF();p.setFilterBitmap(true);
  for(int j=(int)Math.floor(y0*n);j<=(int)Math.floor((y0+high/u)*n);j++)for(int i=(int)Math.floor(x0*n);i<=(int)Math.floor((x0+wide/u)*n);i++){
   if(i<0||j<0||i>=n||j>=n)continue;
   float a=left+(float)(((double)i/n-x0)*u),b=top+(float)(((double)j/n-y0)*u);to.set(a,b,a+side+.5f,b+side+.5f);
   Bitmap t=tile(zoom,i,j);p.setColor(0xffffffff);p.setStyle(android.graphics.Paint.Style.FILL);
   if(t!=null){from.set(0,0,t.getWidth(),t.getHeight());c.drawBitmap(t,from,to,p);continue;}
   // Meanwhile the same ground from further out.
   for(int back=1;back<=3&&zoom-back>=LOW;back++){
    Bitmap o;synchronized(held){o=held.get((zoom-back)+"_"+(i>>back)+"_"+(j>>back));}
    if(o!=null){int s=o.getWidth()>>back,m=(1<<back)-1;from.set((i&m)*s,(j&m)*s,(i&m)*s+s,(j&m)*s+s);c.drawBitmap(o,from,to,p);break;}
   }
  }
  names(c);
  // The hand-made cities, in gold.
  for(double[] h:World.HAND){float a=px(h[1]),b=py(h[2]);box(c,a-6,b-6,12,12,0xff081423,6);box(c,a-4.5f,b-4.5f,9,9,GOLD,5);}
  if(zoom>=8){ // What the hand-made city reaches.
   for(double[] h:World.HAND){double[] a=World.globe(h,h[3],h[6]),b=World.globe(h,h[4],h[5]);frame(c,px(a[0]),py(a[1]),px(b[0])-px(a[0]),py(b[1])-py(a[1]),0xccc47a20,3,2);}
  }
  float a=px(lon),b=py(lat);box(c,a-9,b-9,18,18,0xff081423,9);box(c,a-6.5f,b-6.5f,13,13,ROSE,7);
  if(driving&&guiding){ // The way, and beyond what is loaded the straight line to the goal.
   final double[] w=way;android.graphics.Path line=new android.graphics.Path();float ex=px(carLon),ey=py(carLat);line.moveTo(ex,ey);
   for(int i=0;i+1<w.length;i+=2){ex=px(w[i]);ey=py(w[i+1]);line.lineTo(ex,ey);}
   p.setStyle(android.graphics.Paint.Style.STROKE);p.setStrokeJoin(android.graphics.Paint.Join.ROUND);p.setStrokeWidth(5);p.setColor(0xff0b2a5c);c.drawPath(line,p);p.setStrokeWidth(3);p.setColor(0xff3d8bff);c.drawPath(line,p);
   p.setStrokeWidth(1.6f);p.setColor(0xaa3d8bff);p.setPathEffect(new android.graphics.DashPathEffect(new float[]{7,6},0));c.drawLine(ex,ey,px(goalLon),py(goalLat),p);p.setPathEffect(null);p.setStyle(android.graphics.Paint.Style.FILL);
   box(c,px(goalLon)-8,py(goalLat)-8,16,16,0xff081423,8);box(c,px(goalLon)-5.5f,py(goalLat)-5.5f,11,11,0xff3d8bff,6);
  }
  if(driving){
   float q=px(carLon),v=py(carLat);box(c,q-11,v-11,22,22,0xee081423,11);
   c.save();c.translate(q,v);c.rotate((float)Math.toDegrees(carTurn));
   android.graphics.Path way=new android.graphics.Path();way.moveTo(0,-9);way.lineTo(6.5f,7);way.lineTo(0,3.5f);way.lineTo(-6.5f,7);way.close();
   p.setStyle(android.graphics.Paint.Style.FILL);p.setColor(MINT);c.drawPath(way,p);c.restore();
  }
  c.restore();frame(c,left,top,wide,high,LINE,4,1);
  if(driving){button(c,"我的車",left+6,top+high-34,58,28,GLASS,WHITE);button(c,"附近街道",left+70,top+high-34,70,28,GLASS,GOLD);}
  else button(c,"精緻城市",left+6,top+high-34,70,28,GLASS,GOLD);
  button(c,"＋",left+wide-46,top+8,38,34,GLASS,WHITE);button(c,"－",left+wide-46,top+48,38,34,GLASS,WHITE);
  button(c,"全國",left+wide-62,top+88,54,28,GLASS,WHITE);
  box(c,left+wide-194,top+high-15,194,15,0xccffffff,0);word(c,"© OpenStreetMap contributors · GeoNames",left+wide-5,top+high-4,9,0xff222222,false,R);
  String note=!said.isEmpty()?said:lost?"圖磚下載失敗，請檢查網路；先顯示內建的簡略地圖，仍可選點。":"";
  word(c,note.isEmpty()?"點地圖選地點；單指拖曳，雙指縮放。金色是精緻城市；其他地方依地圖資料生成。":note,left+2,H-12,10.5f,note.isEmpty()?MUTED:ROSE,false,L);
  float r=left+wide+12,w=W-r-10;
  word(c,"全國地圖",r,28,18,WHITE,true,L);button(c,"返回",r+w-56,8,56,28,CARD,WHITE);
  button(c,"搜尋城市／地點",r,44,w,32,PICK,GOLD);
  for(int i=0;i<found.size()&&i<ROWS;i++){Gazetteer.Spot s=found.get(i);float t=84+i*rows(H);boolean on=s.name.equals(picked)&&s.lat==lat;box(c,r,t,w,rows(H)-3,on?PICK:CARD,6);
   String name=s.name.length()>16?s.name.substring(0,15)+"…":s.name;word(c,name,r+9,t+rows(H)/2+3,11.5f,on?GOLD:WHITE,true,L);}
  double[] near=World.hand(lon,lat,0);
  word(c,picked.length()>15?picked.substring(0,14)+"…":picked,r,H-58,13,WHITE,true,L);
  word(c,near!=null?"精緻城市範圍內":"地圖資料生成的地區",r,H-44,10,near!=null?GOLD:MUTED,false,L);
  if(!driving)button(c,"從這裡出發",r,H-38,w,32,MINT,DARK);
  else{
   final boolean same=guiding&&Math.abs(goalLat-lat)+Math.abs(goalLon-lon)<1e-6||guiding&&picked.equals(HERE);
   button(c,same?"結束導航":"導航到這裡",r,H-38,w*.62f-4,32,same?PICK:MINT,same?GOLD:DARK);button(c,"傳送",r+w*.62f,H-38,w*.38f,32,CARD,WHITE);
  }
 }
 private float rows(float H){return Math.min(30,(H-84-74)/ROWS);}
 private float downX,downY,lastX,lastY;private boolean dragging,pressed;private int on; // What the finger went down on.
 private void zoomBy(int by){if(zoom+by<LOW)grow=0;zoom=Math.max(LOW,Math.min(HIGH,zoom+by));if(zoom==HIGH)grow=1;}
 private void near(int step){if(zoom<step){zoom=step;grow=1;}}
 // Two fingers: what lies between them stays between them.
 private float span;
 void pinch(float ax,float ay,float bx,float by,float W,float H){
  if(!pressed||on!=MAP)return;place(W,H);dragging=true;
  final float d=(float)Math.hypot(bx-ax,by-ay),mx=(ax+bx)/2,my=(ay+by)/2;
  if(span>1&&d>1){
   final double wx=cx+(lastX-left-wide/2)/unit(),wy=cy+(lastY-top-high/2)/unit();
   grow*=d/span;
   while(grow>=2&&zoom<HIGH){grow/=2;zoom++;}
   while(grow<1&&zoom>LOW){grow*=2;zoom--;}
   grow=Math.max(zoom==LOW?least:1,Math.min(zoom==HIGH?1:2,grow));
   cx=wx-(mx-left-wide/2)/unit();cy=wy-(my-top-high/2)/unit();keep();
  }
  span=d;lastX=mx;lastY=my;
 }
 // Another finger came down: whatever follows, it is no tap.
 void grip(){span=0;dragging=true;}
 // One of two fingers came off: go on from the one that stays.
 void rest(float tx,float ty){span=0;lastX=tx;lastY=ty;}
 private int hit(float tx,float ty,float W,float H){
  float r=left+wide+12,w=W-r-10;
  if(in(tx,ty,left,top,wide,high)){
   if(tx>left+wide-66&&ty<top+122)return ty<top+45?IN:ty<top+85?OUT:ALL;
   if(driving&&tx<left+146&&ty>top+high-40)return tx<left+67?CAR:CITY;
   if(!driving&&tx<left+80&&ty>top+high-40)return CITY;
   return MAP;
  }
  if(in(tx,ty,r+w-60,4,64,36))return BACK;
  if(in(tx,ty,r,44,w,34))return SEARCH;
  if(driving&&in(tx,ty,r,H-40,w*.62f-2,36))return guiding&&(picked.equals(HERE)||Math.abs(goalLat-lat)+Math.abs(goalLon-lon)<1e-6)?END:picked.equals(HERE)?NOTHING:GUIDE;
  if(in(tx,ty,r,H-40,w,36))return GO;
  if(tx>=r&&ty>=84&&ty<84+ROWS*rows(H))return LIST+(int)((ty-84)/rows(H));
  return NOTHING;
 }
 // A spot of the map; on a name it is that city, not the ground under its letters.
 private void tap(float tx,float ty){
  Gazetteer.Spot s=null;for(Label n:shown)if(in(tx,ty,n.a-7,n.b-9,n.w+10,18)){s=n.s;break;}
  if(s!=null){lat=s.lat;lon=s.lon;picked=s.name;}
  else{lon=lonOf(cx+(tx-left-wide/2)/unit());lat=latOf(cy+(ty-top-high/2)/unit());picked=called(lat,lon);}
  said="";if(zoom<9){cx=x(lon);cy=y(lat);zoomBy(3);}
 }
 // action: 0 down, 1 up, 2 move.
 int touch(int action,float tx,float ty,float W,float H){
  place(W,H);
  if(action==0){pressed=true;span=0;downX=lastX=tx;downY=lastY=ty;dragging=false;on=hit(tx,ty,W,H);return NOTHING;}
  if(!pressed)return NOTHING; // The touch that opened the page is not one on it.
  if(action==2){
   if(on==MAP&&(dragging||Math.hypot(tx-downX,ty-downY)>10)){dragging=true;cx-=(tx-lastX)/unit();cy-=(ty-lastY)/unit();keep();}
   lastX=tx;lastY=ty;return NOTHING;
  }
  if(action!=1)return NOTHING;
  pressed=false;
  if(dragging||hit(tx,ty,W,H)!=on)return NOTHING; // Slid off, or two fingers.
  if(on==MAP)tap(tx,ty);
  else if(on==IN)zoomBy(1);
  else if(on==OUT)zoomBy(-1);
  else if(on==ALL)whole();
  else if(on==CAR){cx=x(carLon);cy=y(carLat);near(12);}
  else if(on>=LIST){if(on-LIST<found.size()){choose(found.get(on-LIST));said="";}}
  else return on;
  return NOTHING;
 }
}
