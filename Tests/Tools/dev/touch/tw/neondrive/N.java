package tw.neondrive;
public class N {
 static java.awt.Graphics2D G=new java.awt.image.BufferedImage(1584,720,1).createGraphics();static WorldPicker p;static final float W=792,H=360;
 static int press(float x,float y){p.touch(0,x,y,W,H);return p.touch(1,x,y,W,H);}
 static void need(boolean ok,String what){System.out.println((ok?"ok    ":"WRONG ")+what);if(!ok)bad++;}static int bad=0;
 public static void main(String[] a){
  p=new WorldPicker(new android.content.Context());p.drive(25.047,121.517,0);
  p.page(new android.graphics.Canvas(G),W,H);
  float wide=W-236,r=12+wide+12,w=W-r-10;
  need(press(r+30,H-22)==WorldPicker.NOTHING,"nothing chosen yet: the button does nothing");
  press(12+wide*.55f,12+150);p.page(new android.graphics.Canvas(G),W,H);
  System.out.println("chosen "+p.picked+" "+p.lat+" "+p.lon);
  need(press(r+30,H-22)==WorldPicker.GUIDE,"chosen on the map, 導航 -> GUIDE");
  need(press(r+w-12,H-22)==WorldPicker.GO,"傳送 -> GO");
  need(press(r+30,100)==WorldPicker.NOTHING,"a place of the list");
  need(press(r+30,H-22)==WorldPicker.GUIDE,"chosen in the list, 導航 -> GUIDE");
  p.guiding=true;p.goalLat=p.lat;p.goalLon=p.lon;need(press(r+30,H-22)==WorldPicker.END,"same goal: 結束導航 -> END");
  need(press(r+30,60)==WorldPicker.SEARCH,"SEARCH");need(press(r+w-20,20)==WorldPicker.BACK,"BACK");need(press(12+100,H-30-20)==WorldPicker.CITY,"附近街道 -> CITY");
  // From the home screen: no drive is on.
  p.guiding=false;p.show(0,0,null);p.page(new android.graphics.Canvas(G),W,H);
  need(press(12+35,H-30-20)==WorldPicker.CITY,"home: 精緻城市 -> CITY");need(press(r+30,H-22)==WorldPicker.GO,"home: 從這裡出發 -> GO");need(press(r+w-12,H-22)==WorldPicker.GO,"home: right end of 從這裡出發 -> GO");
  need(press(r+30,60)==WorldPicker.SEARCH,"home: SEARCH");need(press(r+w-20,20)==WorldPicker.BACK,"home: BACK");need(press(12+wide*.5f,140)==WorldPicker.NOTHING,"home: a tap on the map");
  int[] all={WorldPicker.NOTHING,WorldPicker.BACK,WorldPicker.GO,WorldPicker.SEARCH,WorldPicker.CITY,WorldPicker.GUIDE,WorldPicker.END};
  System.exit(bad);
 }}
