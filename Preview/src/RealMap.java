package tw.neondrive;
import android.content.res.AssetManager;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.RectF;
import android.graphics.Rect;
import java.io.BufferedInputStream;
import java.io.DataInputStream;
import java.nio.charset.StandardCharsets;

// The real Chongqing as a paper map: streets, rivers and the places to start.
final class RealMap extends Board {
 static final long REGION=7000000;
 static final String CREDIT="© OpenStreetMap contributors · Overture · Copernicus DEM";
 // Same order as Real::Places in RealDrive.h.
 static final String[] PLACE={"洪崖洞","千廝門大橋","解放碑","朝天門","東水門大橋","重慶大劇院","人民大禮堂","長江濱江路","黃花園大橋","解放碑地下環道","菜園壩大橋下層","輕軌高架","長江索道"};
 static final String[] NOTE={"懸崖上的十二層燈火","開上橋，回頭看洪崖洞","鐘樓就在前面的廣場","兩條江在這裡會合","從南岸看渝中半島","江北嘴，對岸是朝天門","三層圓頂的老禮堂","沿著長江的夜路","嘉陵江上的老橋","地底下還有一圈路","輕軌 3 號線就在旁邊跑","2 號線從頭頂開過去","抬頭看紅色纜車過江"};
 static final float[][] AT={{-237,810},{-171,1110},{-372,288},{700,1250},{1000,347},{31,1688},{-2617,761},{763,742},{-1363,1427},{-854,114},{-2895,-940},{-2073,1230},{700,63}};
 // The drive is stretched, see Wide and Tall in RealCity.h.
 static final float WIDE=2,TALL=1.3f;
 private static final float M=2.5f; // Metres in one pixel of the drawn map.
 private Bitmap sheet;private String[] names={};float level,x0,x1,z0,z1;
 boolean open;int picked;

 private static Path shape(DataInputStream in,boolean close)throws java.io.IOException{
  int n=in.readShort();Path q=new Path();
  for(int i=0;i<n;i++){float x=in.readShort()*.25f,z=in.readShort()*.25f;if(i==0)q.moveTo(x,-z);else q.lineTo(x,-z);}
  if(close)q.close();return q;
 }
 boolean load(AssetManager files){
  if(sheet!=null)return true;
  try(DataInputStream in=new DataInputStream(new BufferedInputStream(files.open("yuzhong-map.bin"),65536))){
   String[] list=new String[in.readShort()];level=in.readFloat();x0=in.readShort();x1=in.readShort();z0=in.readShort();z1=in.readShort();
   for(int i=0;i<list.length;i++){byte[] b=new byte[in.readUnsignedShort()];in.readFully(b);list[i]=new String(b,StandardCharsets.UTF_8);}
   Bitmap b=Bitmap.createBitmap((int)((x1-x0)/M),(int)((z1-z0)/M),Bitmap.Config.RGB_565);Canvas c=new Canvas(b);
   c.drawColor(0xff101a29);c.scale(1/M,1/M);c.translate(-x0,z1);p.setStrokeJoin(Paint.Join.ROUND);p.setStrokeCap(Paint.Cap.ROUND);
   for(int layer=0;layer<2;layer++){
    p.setStyle(Paint.Style.FILL);p.setColor(layer==0?0xff1d4d63:0xff1c3a30);
    for(int i=in.readShort();i>0;i--)c.drawPath(shape(in,true),p);
   }
   p.setStyle(Paint.Style.STROKE);
   for(int i=in.readShort();i>0;i--){
    int kind=in.readUnsignedByte(),flags=in.readUnsignedByte();Path q=shape(in,false);
    float wide=kind<=1?15:kind<=2?11:kind==5?3.5f:7.5f;
    if((flags&2)!=0){p.setColor(0xff0a111d);p.setStrokeWidth(wide+9);c.drawPath(q,p);}
    p.setStrokeWidth(wide);p.setColor((flags&4)!=0?0xff3e5570:kind<=1?0xffe9b469:kind<=2?0xffb9cbe0:kind==5?0xff33475c:0xff66809c);c.drawPath(q,p);
   }
   names=list;sheet=b;return true;
  }catch(java.io.IOException e){return false;}
 }
 // The data writes simplified characters; the display reads the same names.
 String street(int i){return i>=0&&i<names.length?names[i]:"";}
 void draw(Canvas c,RectF to,float x,float z,float scale){
  if(sheet==null)return;
  x/=WIDE;z/=WIDE;scale*=WIDE;
  // scale: display units per metre. The part of the sheet that shows there.
  float w=to.width()/scale/M,h=to.height()/scale/M,u=(x-x0)/M-w/2,v=(z1-z)/M-h/2;
  Rect from=new Rect((int)Math.floor(u),(int)Math.floor(v),(int)Math.ceil(u+w),(int)Math.ceil(v+h));
  RectF on=new RectF(to.left+(from.left-u)*M*scale,to.top+(from.top-v)*M*scale,to.left+(from.right-u)*M*scale,to.top+(from.bottom-v)*M*scale);
  p.setFilterBitmap(true);c.save();c.clipRect(to);c.drawColor(0xff101a29);c.drawBitmap(sheet,from,on,p);c.restore();
 }
 private float left,top,wide,high;
 private void place(float W,float H){wide=Math.min(W-216,(H-46)*(x1-x0)/Math.max(1,z1-z0));high=wide*(z1-z0)/Math.max(1,x1-x0);left=(W-wide-196)/2;top=(H-high)/2-4;}
 void page(Canvas c,float W,float H,boolean here,float x,float z,float turn){
  c.drawColor(0xee060d19);place(W,H);float s=wide/(x1-x0);
  draw(c,new RectF(left,top,left+wide,top+high),(x0+x1)/2*WIDE,(z0+z1)/2*WIDE,s/WIDE);frame(c,left,top,wide,high,LINE,4,1);
  for(int i=0;i<AT.length;i++){float a=left+(AT[i][0]-x0)*s,b=top+(z1-AT[i][1])*s;
   box(c,a-7,b-7,14,14,i==picked?GOLD:0xee10263a,7);word(c,String.valueOf(i+1),a,b+3.6f,9.5f,i==picked?DARK:WHITE,true,M_);}
  if(here){x/=WIDE;z/=WIDE;float a=left+(x-x0)*s,b=top+(z1-z)*s;c.save();c.translate(a,b);c.rotate((float)Math.toDegrees(turn));path.rewind();path.moveTo(0,-8);path.lineTo(5.5f,6);path.lineTo(0,3);path.lineTo(-5.5f,6);path.close();
   p.setStyle(Paint.Style.FILL);p.setColor(MINT);c.drawPath(path,p);c.restore();}
  word(c,CREDIT,left+4,top+high+13,8.5f,MUTED,false,L);
  float r=left+wide+12;word(c,"真實重慶",r,top+16,18,WHITE,true,L);button(c,"返回",r+130,top-2,54,26,CARD,WHITE);
  for(int i=0;i<PLACE.length;i++){float y=top+30+i*row();boolean on=i==picked;box(c,r,y,184,row()-3,on?PICK:CARD,6);
   word(c,(i+1)+"  "+PLACE[i],r+9,y+row()/2+3,11.5f,on?GOLD:WHITE,true,L);}
  word(c,NOTE[picked],r,top+high-38,10.5f,MUTED,false,L);
  button(c,"從這裡出發",r,top+high-30,184,32,MINT,DARK);
 }
 private static final Paint.Align M_=Paint.Align.CENTER;
 private float row(){return Math.min(24,(high-80)/PLACE.length);}
 // -2 nothing, -1 back, otherwise the place to start from.
 int touch(float tx,float ty,float W,float H){
  place(W,H);float s=wide/(x1-x0),r=left+wide+12;
  if(in(tx,ty,r+120,top-10,76,38))return -1;
  if(in(tx,ty,r,top+high-34,184,40))return picked;
  if(tx>=r&&tx<=r+190&&ty>=top+30&&ty<top+30+row()*PLACE.length)picked=(int)((ty-top-30)/row());
  else if(in(tx,ty,left,top,wide,high)){float best=900;for(int i=0;i<AT.length;i++){float a=left+(AT[i][0]-x0)*s-tx,b=top+(z1-AT[i][1])*s-ty;if(a*a+b*b<best){best=a*a+b*b;picked=i;}}}
  return -2;
 }
}
