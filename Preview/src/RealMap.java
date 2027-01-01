package tw.neondrive;
import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.RectF;
import android.graphics.Rect;
import java.io.BufferedInputStream;
import java.io.ByteArrayInputStream;
import java.io.DataInputStream;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;

// The real cities as paper maps: streets, rivers and the places to start.
final class RealMap extends Board {
 static final long REGION=7000000;static final int DRIVE=1000; // Added to a choice that is to be driven to.
 private boolean onIt;
 static final String CREDIT="© OpenStreetMap contributors · Overture · Copernicus DEM";
 // Same order as Real::Places in RealCity.h.
 static final String[] PLACE={"洪崖洞","千廝門大橋","解放碑","朝天門","東水門大橋","重慶大劇院","人民大禮堂","長江濱江路","黃花園大橋","解放碑地下環道","菜園壩大橋下層","輕軌高架","長江索道",
  "觀音橋","朝天門大橋","菜園壩長江大橋","鵝公岩大橋","南濱路","南坪","李子壩","楊家坪","鴻恩寺","南山","紅岩村大橋","螺旋匝道"};
 static final String[] NOTE={"懸崖上的十二層燈火","開上橋，回頭看洪崖洞","鐘樓就在前面的廣場","兩條江在這裡會合","從南岸看渝中半島","江北嘴，對岸是朝天門","三層圓頂的老禮堂","沿著長江的夜路","嘉陵江上的老橋","地底下還有一圈路","輕軌 3 號線就在旁邊跑","2 號線從頭頂開過去","抬頭看紅色纜車過江",
  "江北最熱鬧的商圈","長江上的大拱橋","紅色拱橋，橋下跑輕軌","通往南岸的懸索橋","沿著南岸江邊一路開","南岸的高樓群","貼著嘉陵江的山路","西南邊的老商圈","江北的山坡路","盤山公路，起飛的好地方","嘉陵江上游的新橋","一圈一圈繞下山，接南濱路"};
 private static final float[][] AT={{-237,810},{-171,1110},{-372,288},{700,1250},{1000,347},{31,1688},{-2617,761},{763,742},{-1363,1427},{-854,114},{-2895,-940},{-2073,1230},{700,63},
  {-4704,2126},{165,3447},{-2887,-757},{-4870,-3820},{-4354,-2763},{-1286,-2882},{-5778,-686},{-5945,-5763},{-6526,2108},{5452,401},{-8450,276},{814,-1123}};
 // The drive is stretched, see Wide and Tall in RealCity.h.
 static final float WIDE=2,TALL=1.3f;
 private static final float M=4; // Metres in one pixel of the drawn map.
 private static final int PAGE=12;
 // One city on paper.
 static final class Sheet {
  int id;String name="重慶";String[] place=PLACE,note=NOTE;float[][] at=AT;
  Bitmap paper;String[] names={};float level,x0,x1=1,z0,z1=1;
 }
 private final Context app;final Towns towns;
 volatile Sheet drive,show;private volatile int asked=-1; // The city one is in, and the one on the page.
 volatile Runnable redraw=()->{};
 boolean open;int picked;private int first;private boolean whole;
 RealMap(Context c){app=c;towns=new Towns(c);}

 private static Path shape(DataInputStream in,boolean close)throws java.io.IOException{
  int n=in.readUnsignedShort();Path q=new Path();
  for(int i=0;i<n;i++){float x=in.readShort()/3f,z=in.readShort()/3f;if(i==0)q.moveTo(x,-z);else q.lineTo(x,-z);}
  if(close)q.close();return q;
 }
 // Drawing a whole city takes a moment, so never on the thread of the display.
 // For the world made from map tiles the map comes ready from the native side
 // (Main.worldPaper): a header, the offset of its middle, then the same format.
 float invented;double atLat,atLon;int worldHave=-1;
 void worldSheet(byte[] data){
  try{
   DataInputStream head=new DataInputStream(new ByteArrayInputStream(data));
   int version=head.readInt();float a=head.readFloat(),o=head.readFloat(),made=head.readFloat();head.readFloat();float ox=head.readFloat(),oz=head.readFloat();
   Sheet s=new Sheet();s.id=World.TOWN;s.name=Gazetteer.near(a,o).name+"一帶";s.place=new String[]{"目前位置"};s.note=new String[]{"地圖資料生成的地區"};s.at=new float[][]{{ox,oz}};
   if(paint(s,head,ox,oz)==null)return;
   worldHave=version;atLat=a;atLon=o;invented=made;drive=s;if(show==null||show.id==World.TOWN)show=s;redraw.run();
  }catch(java.io.IOException ignored){}
 }
 private Sheet draw(int id){
  Sheet s=new Sheet();s.id=id;InputStream from;
  if(id==World.TOWN)return null;
  try{
   if(id==0)from=app.getAssets().open("yuzhong-map.bin");
   else{
    Towns.Town t=towns.get(id);Towns.Pack q=t==null?null:towns.load(t);if(q==null)return null;
    from=new ByteArrayInputStream(q.map);s.name=t.name;s.place=q.names.toArray(new String[0]);s.note=q.notes.toArray(new String[0]);
    s.at=new float[s.place.length][];for(int i=0;i<s.at.length;i++)s.at[i]=new float[]{q.places[5+i*5]/WIDE,q.places[6+i*5]/WIDE};
   }
   return paint(s,new DataInputStream(new BufferedInputStream(from,65536)),0,0);
  }catch(java.io.IOException|RuntimeException|OutOfMemoryError e){return null;}
 }
 private Sheet paint(Sheet s,DataInputStream source,float ox,float oz){
  try{
   Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);
   try(DataInputStream in=source){
    String[] list=new String[in.readUnsignedShort()];s.level=in.readFloat();s.x0=in.readShort()+ox;s.x1=in.readShort()+ox;s.z0=in.readShort()+oz;s.z1=in.readShort()+oz;
    for(int i=0;i<list.length;i++){byte[] b=new byte[in.readUnsignedShort()];in.readFully(b);list[i]=new String(b,StandardCharsets.UTF_8);}
    Bitmap b=Bitmap.createBitmap((int)((s.x1-s.x0)/M),(int)((s.z1-s.z0)/M),Bitmap.Config.RGB_565);Canvas c=new Canvas(b);
    c.drawColor(0xff101a29);c.scale(1/M,1/M);c.translate(ox-s.x0,s.z1-oz);p.setStrokeJoin(Paint.Join.ROUND);p.setStrokeCap(Paint.Cap.ROUND);
    for(int layer=0;layer<2;layer++){
     p.setStyle(Paint.Style.FILL);p.setColor(layer==0?0xff1d4d63:0xff1c3a30);
     for(int i=in.readUnsignedShort();i>0;i--)c.drawPath(shape(in,true),p);
    }
    p.setStyle(Paint.Style.STROKE);
    for(int i=in.readUnsignedShort();i>0;i--){
     int kind=in.readUnsignedByte(),flags=in.readUnsignedByte();Path q=shape(in,false);
     float wide=kind<=1?17:kind<=2?13:kind==5?4.5f:8.5f;
     if((flags&2)!=0){p.setColor(0xff0a111d);p.setStrokeWidth(wide+9);c.drawPath(q,p);}
     p.setStrokeWidth(wide);p.setColor((flags&4)!=0?0xff3e5570:kind<=1?0xffe9b469:kind<=2?0xffb9cbe0:kind==5?0xff33475c:0xff66809c);c.drawPath(q,p);
    }
    s.names=list;s.paper=b;return s;
   }
  }catch(java.io.IOException|RuntimeException|OutOfMemoryError e){return null;}
 }
 // Brings a city onto the page, and into the corner of the drive if one is in it.
 void load(int id,boolean driven){
  if(id==World.TOWN){if(!driven&&drive!=null&&drive.id==id&&show!=drive){show=drive;picked=first=0;}return;}
  Sheet have=drive!=null&&drive.id==id?drive:show!=null&&show.id==id?show:null;
  if(have!=null){if(driven)drive=have;else if(show!=have){show=have;picked=first=0;}return;}
  if(asked==id)return;asked=id;
  new Thread(()->{
   Sheet s=draw(id);
   if(s!=null){if(driven)drive=s;if(!driven||show==null){show=s;picked=first=0;}}
   asked=-1;redraw.run();
  },"paper map").start();
 }
 float level(){Sheet s=drive;return s==null?0:s.level;}
 String town(){Sheet s=drive;return s==null?"重慶":s.name;}
 // The data writes simplified characters; the display reads the same names.
 String street(int i){Sheet s=drive;return s!=null&&i>=0&&i<s.names.length?s.names[i]:"";}
 void draw(Canvas c,RectF to,float x,float z,float scale){draw(c,drive,to,x,z,scale);}
 private void draw(Canvas c,Sheet s,RectF to,float x,float z,float scale){
  if(s==null||s.paper==null)return;
  x/=WIDE;z/=WIDE;scale*=WIDE;
  // scale: display units per metre. The part of the sheet that shows there.
  float w=to.width()/scale/M,h=to.height()/scale/M,u=(x-s.x0)/M-w/2,v=(s.z1-z)/M-h/2;
  Rect from=new Rect((int)Math.floor(u),(int)Math.floor(v),(int)Math.ceil(u+w),(int)Math.ceil(v+h));
  c.save();c.clipRect(to);c.drawColor(0xff101a29);
  // Only what is on the sheet: a source outside of it would be stretched.
  if(from.intersect(0,0,s.paper.getWidth(),s.paper.getHeight())){
   RectF on=new RectF(to.left+(from.left-u)*M*scale,to.top+(from.top-v)*M*scale,to.left+(from.right-u)*M*scale,to.top+(from.bottom-v)*M*scale);
   p.setFilterBitmap(true);c.drawBitmap(s.paper,from,on,p);
  }
  c.restore();
 }
 private float left,top,wide,high,midX,midZ,unit;
 // Where a finger has dragged the view (NaN: it follows the chosen place) and
 // how far two have zoomed it.
 private float viewX=Float.NaN,viewZ,zoom=1,downX,downY,lastX,lastY,span;private boolean held,moved;private Sheet viewed;
 void recentre(){viewX=Float.NaN;zoom=1;held=false;}
 // The part of the city that shows: all of it, or some kilometres around the choice.
 private void place(float W,float H){
  Sheet s=show;wide=W-224;left=12;per=Math.max(1,(int)(wide/TAB));if(tabs.isEmpty()||!held&&!tapping)choose();top=12+26*((tabs.size()+1+per)/per);high=H-28-top;tall=H-28-side;if(s==null)return;
  if(viewed!=s){viewed=s;recentre();}
  float all=Math.min(wide/(s.x1-s.x0),high/(s.z1-s.z0));unit=whole?all:Math.max(all,wide/7000f);
  unit=Math.max(all,Math.min(Math.max(all,wide/500f),unit*zoom));
  int i=Math.min(picked,s.at.length-1);float hx=wide/unit/2,hz=high/unit/2;
  float atX=Float.isNaN(viewX)?s.at[i][0]:viewX,atZ=Float.isNaN(viewX)?s.at[i][1]:viewZ;
  midX=2*hx>=s.x1-s.x0?(s.x0+s.x1)/2:Math.max(s.x0+hx,Math.min(s.x1-hx,atX));
  midZ=2*hz>=s.z1-s.z0?(s.z0+s.z1)/2:Math.max(s.z0+hz,Math.min(s.z1-hz,atZ));
 }
 private float px(float x){return left+wide/2+(x-midX)*unit;}
 private float pz(float z){return top+high/2-(z-midZ)*unit;}
 // The cities stand in rows of tabs, as many to a row as fit.
 private static final float TAB=62;private int per=1;
 private static final float side=42;private float tall; // The list of places keeps the full height.
 // Two rows of them at most: the one on show and those on the phone first. All
 // the others are gold on the national map, and in its list.
 private java.util.List<Towns.Town> tabs=new java.util.ArrayList<>();
 private void choose(){
  java.util.List<Towns.Town> out=new java.util.ArrayList<>(),rest=new java.util.ArrayList<>();Sheet s=show;
  for(Towns.Town t:towns.list)(t.percent>=0||!t.trouble.isEmpty()||s!=null&&s.id==t.id||towns.here(t)?out:rest).add(t);
  for(Towns.Town t:rest)if(out.size()<2*per-2)out.add(t);
  while(out.size()>3*per-2)out.remove(out.size()-1);
  tabs=out;
 }
 private float tabX(int i){return left+i%per*TAB;}
 private float tabY(int i){return 8+i/per*26;}
 private String tab(Towns.Town t){return t.percent>=0?t.name+" "+t.percent+"%":towns.here(t)?t.name:t.name+" ↓";}
 void page(Canvas c,float W,float H,boolean here,float x,float z,float turn){
  c.drawColor(0xee060d19);place(W,H);Sheet s=show;onIt=here&&drive!=null&&s!=null&&drive.id==s.id;
  {int k=tabs.size()+1;box(c,tabX(k),tabY(k),TAB-5,23,MINT,9);word(c,"全國地圖",tabX(k)+(TAB-5)/2,tabY(k)+16,10.5f,DARK,true,M_);}
  int n=0;boolean home=s==null||s.id==0;button(c,"重慶",tabX(0),tabY(0),TAB-5,23,home?PICK:CARD,home?GOLD:WHITE);
  for(Towns.Town t:tabs){n++;boolean on=s!=null&&s.id==t.id;float a=tabX(n),b=tabY(n);
   box(c,a,b,TAB-5,23,on?PICK:CARD,9);if(t.percent>=0)box(c,a,b+20,(TAB-5)*t.percent/100f,4,MINT,2);
   word(c,tab(t),a+(TAB-5)/2,b+16,tab(t).length()>6?8.5f:10.5f,on?GOLD:t.trouble.isEmpty()?WHITE:ROSE,true,M_);}
  float r=left+wide+12;
  if(s==null){word(c,"正在讀地圖",left+wide/2,top+high/2,14,MUTED,false,M_);button(c,"返回",r+130,side-34,54,28,CARD,WHITE);return;}
  RectF area=new RectF(left,top,left+wide,top+high);draw(c,s,area,midX*WIDE,midZ*WIDE,unit/WIDE);
  c.save();c.clipRect(area);
  for(int i=0;i<s.at.length;i++)if(i!=picked)pin(c,s,i);
  pin(c,s,picked);
  if(here&&drive!=null&&drive.id==s.id){float a=px(x/WIDE),b=pz(z/WIDE);c.save();c.translate(a,b);c.rotate((float)Math.toDegrees(turn));path.rewind();path.moveTo(0,-8);path.lineTo(5.5f,6);path.lineTo(0,3);path.lineTo(-5.5f,6);path.close();
   p.setStyle(Paint.Style.FILL);p.setColor(MINT);c.drawPath(path,p);c.restore();}
  c.restore();frame(c,left,top,wide,high,LINE,4,1);
  button(c,whole?"放大":"全圖",left+6,top+high-32,54,26,GLASS,WHITE);
  if(removable())button(c,"刪除下載",left+66,top+high-32,80,26,GLASS,ROSE);
  String said="";for(Towns.Town t:towns.list)if(!t.trouble.isEmpty())said=t.name+"："+t.trouble;
  word(c,said.isEmpty()?s.id==World.TOWN?World.CREDIT:CREDIT:said,left+4,top+high+13,said.isEmpty()?8.5f:11,said.isEmpty()?MUTED:ROSE,false,L);
  word(c,"真實"+s.name,r,side-14,18,WHITE,true,L);button(c,"返回",r+130,side-34,54,28,CARD,WHITE);
  int last=Math.min(s.place.length,first+PAGE);
  for(int i=first;i<last;i++){float y=side+(i-first)*row();boolean on=i==picked;box(c,r,y,184,row()-3,on?PICK:CARD,6);
   word(c,(i+1)+"  "+s.place[i],r+9,y+row()/2+3,11.5f,on?GOLD:WHITE,true,L);}
  if(s.place.length>PAGE)button(c,"更多地點  "+(first/PAGE+1)+" / "+((s.place.length+PAGE-1)/PAGE),r,side+PAGE*row(),184,22,LINE,WHITE);
  word(c,s.note[picked],r,side+tall-38,10.5f,MUTED,false,L);
  if(onIt){button(c,"自動開過去",r,side+tall-30,90,32,PICK,GOLD);button(c,"從這裡出發",r+94,side+tall-30,90,32,MINT,DARK);}
  else button(c,"從這裡出發",r,side+tall-30,184,32,MINT,DARK);
 }
 private void pin(Canvas c,Sheet s,int i){
  float a=px(s.at[i][0]),b=pz(s.at[i][1]);boolean on=i==picked;float h=on?8:whole?5:7;
  box(c,a-h,b-h,2*h,2*h,on?GOLD:whole?MINT:0xee10263a,h);if(on||!whole)word(c,String.valueOf(i+1),a,b+3.6f,9.5f,on?DARK:WHITE,true,M_);
 }
 private boolean removable(){Sheet s=show;return s!=null&&s.id!=0&&s.id!=World.TOWN&&(drive==null||drive.id!=s.id);}
 private static final Paint.Align M_=Paint.Align.CENTER;
 private float row(){return Math.min(24,(tall-82)/PAGE);}
 // -3 the national map, -2 nothing, -1 back, otherwise the place to start from.
 private boolean tapping; // What is tapped is what was drawn.
 int touch(float tx,float ty,float W,float H){
  tapping=true;place(W,H);tapping=false;Sheet s=show;float r=left+wide+12;
  if(in(tx,ty,r+120,side-40,80,38))return -1;
  if(tx>=left&&tx<left+per*TAB&&ty>=4&&ty<top-2){
   int i=(int)((ty-6)/26)*per+(int)((tx-left)/TAB);if(i==0){load(0,false);return -2;}
   if(i==tabs.size()+1)return -3;
   if(i>0&&i<=tabs.size()){Towns.Town t=tabs.get(i-1);towns.fetch(t,q->{if(open)load(q.id,false);});redraw.run();}
   return -2;
  }
  if(s==null)return -2;
  if(in(tx,ty,r,side+tall-34,184,40))return onIt&&tx<r+92?DRIVE+picked:picked;
  if(in(tx,ty,left,top+high-38,63,38)){whole=!whole;recentre();return -2;}
  if(removable()&&in(tx,ty,left+63,top+high-38,90,38)){Towns.Town t=towns.get(s.id);if(t!=null)towns.remove(t);show=null;load(0,false);return -2;}
  if(s.place.length>PAGE&&in(tx,ty,r,side+PAGE*row(),184,24)){first=first+PAGE>=s.place.length?0:first+PAGE;return -2;}
  if(tx>=r&&tx<=r+190&&ty>=side&&ty<side+row()*PAGE){int i=first+(int)((ty-side)/row());if(i<s.place.length){picked=i;viewX=Float.NaN;}}
  return -2;
 }
 // A finger on the map itself, not on its buttons: it drags, pinches or taps.
 boolean grab(float tx,float ty,float W,float H){
  held=false;Sheet s=show;if(s==null)return false;place(W,H);
  if(!in(tx,ty,left,top,wide,high)||in(tx,ty,left,top+high-38,removable()?153:63,38))return false;
  held=true;moved=false;span=0;downX=lastX=tx;downY=lastY=ty;return true;
 }
 void drag(float tx,float ty,float W,float H){
  Sheet s=show;if(!held||s==null)return;span=0;
  if(!moved&&Math.hypot(tx-downX,ty-downY)<6)return;
  moved=true;place(W,H);viewX=midX-(tx-lastX)/unit;viewZ=midZ+(ty-lastY)/unit;lastX=tx;lastY=ty;
 }
 // Two fingers: what lies between them stays between them.
 void pinch(float ax,float ay,float bx,float by,float W,float H){
  Sheet s=show;if(!held||s==null)return;moved=true;
  float d=(float)Math.hypot(bx-ax,by-ay),mx=(ax+bx)/2,my=(ay+by)/2;
  if(span>1&&d>1){
   place(W,H);float wx=midX+(lastX-left-wide/2)/unit,wz=midZ-(lastY-top-high/2)/unit,was=unit;
   zoom*=d/span;place(W,H);zoom*=unit/(was*d/span); // No further than the view can go.
   place(W,H);viewX=wx-(mx-left-wide/2)/unit;viewZ=wz+(my-top-high/2)/unit;
  }
  span=d;lastX=mx;lastY=my;
 }
 // Another finger came down: whatever follows, it is no tap.
 void grip(){span=0;moved=true;}
 // One of two fingers came off: go on from the one that stays.
 void rest(float tx,float ty){span=0;lastX=tx;lastY=ty;}
 void lift(float tx,float ty,float W,float H){
  Sheet s=show;if(!held||s==null)return;held=false;if(moved)return;
  place(W,H);float best=900;int hit=-1;for(int i=0;i<s.at.length;i++){float a=px(s.at[i][0])-tx,b=pz(s.at[i][1])-ty;if(a*a+b*b<best){best=a*a+b*b;hit=i;}}
  if(hit>=0){viewX=midX;viewZ=midZ;picked=hit;first=hit/PAGE*PAGE;}
 }
}
