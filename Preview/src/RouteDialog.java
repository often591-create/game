package tw.neondrive;

import android.app.Activity;
import android.app.Dialog;
import android.content.Intent;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.ColorDrawable;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.RippleDrawable;
import android.content.res.ColorStateList;
import android.net.Uri;
import android.os.SystemClock;
import android.text.InputFilter;
import android.text.InputType;
import android.text.TextWatcher;
import android.text.Editable;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.View;
import android.view.Window;
import android.view.WindowManager;
import android.view.inputmethod.EditorInfo;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import org.json.JSONArray;
import org.json.JSONObject;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.net.SocketTimeoutException;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.util.Arrays;
import java.util.Locale;
import javax.net.ssl.HttpsURLConnection;

/** Endpoint entry is entirely local. Only explicit actions contact a route provider. */
public final class RouteDialog {
 public interface Start { void drive(float[] xz,String label,int theme); }
 public static void show(Activity host,Start callback){
  if(!host.isFinishing()&&!host.isDestroyed())new RouteDialog(host,callback).open();
 }
 private static final int BG=0xff0a1526,SLATE=0xff1e324a,WHITE=0xfff4f9ff,
   CYAN=0xff74ffe2,MUTED=0xffb4c8dc,GOLD=0xffffc67b;
 private static final int LIMIT=2*1024*1024;
 private static final String[] LOCAL={"taipei.json","coast.json","lake.json"};
 private static final String[] NAMES={"台北 101 → 松山機場","南雅奇石 → 福隆","日月潭向山 → 文武廟"};
 private static final String[][] POINTS={
  {"25.0330, 121.5645","25.0635, 121.5520"},
  {"25.121805, 121.88689","25.017177, 121.94255"},
  {"23.851592, 120.90170","23.869967, 120.92755"}
 };
 private static long nextRequest;
 private static synchronized boolean acquire(){
  long now=SystemClock.elapsedRealtime();
  if(now<nextRequest)return false;
  nextRequest=now+2000;return true;
 }
 private final Activity host;
 private final Start callback;
 private final Dialog dialog;
 private final TextView[] tabs=new TextView[3];
 private final EditText[] fields=new EditText[2];
 private TextView status,online,offline,maps;
 private int selected;
 private boolean selecting,busy;
 private volatile boolean closed;
 private volatile HttpsURLConnection connection;
 private Thread worker;

 private RouteDialog(Activity host,Start callback){
  this.host=host;this.callback=callback;
  dialog=new Dialog(host,android.R.style.Theme_Material_Dialog_NoActionBar);
 }
 private int dp(float n){return Math.round(n*host.getResources().getDisplayMetrics().density);}
 private GradientDrawable panel(int color,int radius){
  GradientDrawable g=new GradientDrawable();g.setColor(color);g.setCornerRadius(dp(radius));return g;
 }
 private void style(TextView v,int fill,int text){
  v.setTextColor(text);v.setBackground(new RippleDrawable(ColorStateList.valueOf(0x3affffff),panel(fill,9),null));
 }
 private LinearLayout row(LinearLayout parent,int margin){
  LinearLayout bar=new LinearLayout(host);bar.setGravity(Gravity.CENTER_VERTICAL);
  LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(-1,-2);lp.topMargin=dp(margin);
  parent.addView(bar,lp);return bar;
 }
 private void cell(LinearLayout parent,View v,int height,float weight){
  LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(0,-2,weight);
  if(parent.getChildCount()>0)lp.leftMargin=dp(8);
  v.setMinimumHeight(dp(height));parent.addView(v,lp);
 }
 private TextView text(String caption,int size,int tint){
  TextView v=new TextView(host);v.setText(caption);v.setTextSize(TypedValue.COMPLEX_UNIT_SP,size);
  v.setTextColor(tint);v.setGravity(Gravity.CENTER_VERTICAL);v.setIncludeFontPadding(false);return v;
 }
 private TextView button(LinearLayout bar,String label,int height,float weight,View.OnClickListener action){
  TextView v=text(label,13,WHITE);v.setGravity(Gravity.CENTER);v.setTypeface(Typeface.DEFAULT_BOLD);
  v.setPadding(dp(4),dp(5),dp(4),dp(5));v.setFocusable(true);
  style(v,SLATE,WHITE);v.setOnClickListener(action);cell(bar,v,height,weight);return v;
 }
 private void open(){
  Window win=dialog.getWindow();
  win.setBackgroundDrawable(new ColorDrawable(Color.TRANSPARENT));win.setDimAmount(.70f);
  win.setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_STATE_ALWAYS_HIDDEN|
     WindowManager.LayoutParams.SOFT_INPUT_ADJUST_RESIZE);
  LinearLayout body=new LinearLayout(host);body.setOrientation(LinearLayout.VERTICAL);
  body.setBackground(panel(BG,18));body.setPadding(dp(17),dp(10),dp(17),dp(7));
  LinearLayout head=row(body,0);
  TextView title=text("線上路線",20,WHITE);title.setTypeface(Typeface.DEFAULT_BOLD);cell(head,title,40,1.6f);
  cell(head,text("OSRM    /    0.2 – 120 km",12,CYAN),36,2.2f);
  button(head,"取消",38,.7f,v->dialog.dismiss());
  ScrollView scroll=new ScrollView(host);
  body.addView(scroll,new LinearLayout.LayoutParams(-1,0,1));
  LinearLayout content=new LinearLayout(host);content.setOrientation(LinearLayout.VERTICAL);
  scroll.addView(content,new ScrollView.LayoutParams(-1,-2));
  LinearLayout choices=row(content,8);
  for(int i=0;i<3;i++){
   final int num=i;tabs[i]=button(choices,NAMES[i],42,1,v->choose(num));
  }
  LinearLayout labels=row(content,7),inputs=row(content,2);
  for(int i=0;i<2;i++){
   String name=(i==0?"起點":"終點")+"   ·   緯度，經度";
   cell(labels,text(name,12,MUTED),20,1);
   EditText f=fields[i]=new EditText(host);
   f.setContentDescription(name);f.setSingleLine(true);f.setTextColor(WHITE);f.setTextSize(15);
   f.setInputType(InputType.TYPE_CLASS_TEXT|InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS);
   f.setImeOptions(EditorInfo.IME_FLAG_NO_EXTRACT_UI|(i==0?EditorInfo.IME_ACTION_NEXT:EditorInfo.IME_ACTION_DONE));
   f.setFilters(new InputFilter[]{new InputFilter.LengthFilter(54)});
   f.setBackground(panel(0xff14253b,8));f.setPadding(dp(10),dp(4),dp(10),dp(4));
   f.setImportantForAutofill(View.IMPORTANT_FOR_AUTOFILL_NO);cell(inputs,f,42,1);
   f.addTextChangedListener(new TextWatcher(){
    public void beforeTextChanged(CharSequence s,int start,int count,int after){}
    public void onTextChanged(CharSequence s,int start,int before,int count){}
    public void afterTextChanged(Editable s){if(!selecting)choose(-1);}
   });
  }
  status=text("",12,GOLD);status.setMinHeight(dp(28));status.setAccessibilityLiveRegion(View.ACCESSIBILITY_LIVE_REGION_POLITE);
  content.addView(status);
  TextView privacy=text("按「線上規劃並出發」才會將兩點座標送往 FOSSGIS。按「Google 地圖」會將座標交給 Google，僅在外部查看。兩項服務都可能記錄查詢。",12,MUTED);
  privacy.setLineSpacing(dp(2),1);content.addView(privacy);
  LinearLayout actions=row(content,9);
  online=button(actions,"線上規劃並出發",45,1.25f,v->start(false));style(online,CYAN,BG);
  offline=button(actions,"內建路線出發",45,1,v->start(true));style(offline,SLATE,GOLD);
  maps=button(actions,"Google 地圖 ↗",45,1,v->google());
  LinearLayout credits=row(content,5);
  TextView copyright=button(credits,"© OpenStreetMap contributors · ODbL",38,3,
    v->external(Uri.parse("https://www.openstreetmap.org/copyright")));
  TextView fix=button(credits,"回報圖資錯誤",38,1.1f,
    v->external(Uri.parse("https://www.openstreetmap.org/fixthemap")));
  for(TextView v:new TextView[]{copyright,fix}){style(v,BG,CYAN);v.setTextSize(11);}
  TextView source=text("OSRM 路線規劃  ·  FOSSGIS     /     路線依圖資生成，沿途景物由遊戲繪製",11,MUTED);
  source.setGravity(Gravity.CENTER);source.setMinHeight(dp(24));content.addView(source);
  choose(0);dialog.setContentView(body);dialog.setOnDismissListener(d->cancel());
  dialog.show();
  android.graphics.Rect screen=host.getWindowManager().getCurrentWindowMetrics().getBounds();
  win.setLayout(Math.min(dp(700),Math.round(screen.width()*.94f)),Math.min(dp(398),Math.round(screen.height()*.94f)));
 }
 private void choose(int index){
  selected=index;
  for(int i=0;i<3;i++)style(tabs[i],i==index?0xff245754:SLATE,i==index?CYAN:WHITE);
  if(index>=0){
   selecting=true;for(int i=0;i<2;i++)fields[i].setText(POINTS[index][i]);selecting=false;
  }
  offline.setEnabled(index>=0);offline.setAlpha(index>=0?1f:.5f);
  status.setText(index<0?"自訂路線  ·  使用十進位座標，輸入後再選服務":"可編輯起終點。三條預設路線也能離線玩，選用內建路線不會上傳座標。");
 }
 private void external(Uri uri){
  try{host.startActivity(new Intent(Intent.ACTION_VIEW,uri));}
  catch(RuntimeException e){status.setText("找不到可開啟連結的應用程式");}
 }
 private static boolean valid(double lat,double lon){
  return Math.abs(lat)<=90&&Math.abs(lon)<=180;
 }
 private double[] input(){
  double[] result=new double[4];
  for(int i=0;i<2;i++){
   try{
    String[] pair=fields[i].getText().toString().trim().replace('，',',').split(",",-1);
    if(pair.length!=2)throw new NumberFormatException();
    double lat=Double.parseDouble(pair[0].trim()),lon=Double.parseDouble(pair[1].trim());
    if(!valid(lat,lon))throw new NumberFormatException();
    result[2*i]=lat;result[2*i+1]=lon;
   }catch(NumberFormatException error){
    status.setText((i==0?"起點":"終點")+"請填入緯度（±90）、經度（±180），中間用逗號分隔");return null;
   }
  }
  return result;
 }
 private static String pair(double a,double b){return String.format(Locale.US,"%.7f,%.7f",a,b);}
 private void google(){
  double[] p=input();if(p==null)return;
  external(Uri.parse("https://www.google.com/maps/dir/?api=1").buildUpon()
   .appendQueryParameter("origin",pair(p[0],p[1])).appendQueryParameter("destination",pair(p[2],p[3]))
   .appendQueryParameter("travelmode","driving").build());
 }
 private void setBusy(boolean loading){
  busy=loading;
  for(View v:new View[]{online,offline,maps,fields[0],fields[1],tabs[0],tabs[1],tabs[2]}){
   boolean blocked=loading||v==offline&&selected<0;v.setEnabled(!blocked);v.setAlpha(blocked?.55f:1f);
  }
 }
 private void cancel(){
  closed=true;
  if(worker!=null)worker.interrupt();
  HttpsURLConnection h=connection;
  if(h!=null)new Thread(h::disconnect,"Neon.CancelRoute").start();
 }
 private void start(boolean local){
  if(busy||closed||local&&selected<0)return;
  final double[] p=local?null:input();if(!local&&p==null)return;
  final String label=selected<0?"自訂路線":NAMES[selected];
  final int theme=selected<0?3:selected;
  setBusy(true);status.setText(local?"正在讀取內建路線…":"正在規劃行車路線…");
  worker=new Thread(()->{
   try{
    String json;
    if(local){try(InputStream in=host.getAssets().open(LOCAL[theme])){json=read(in);}}
    else json=download(p);
    if(closed)return;
    float[] xz=parse(json);
    host.runOnUiThread(()->{
     if(!active())return;
     dialog.dismiss();callback.drive(xz,label,theme);
    });
   }catch(Exception e){
    String msg=e instanceof Problem?e.getMessage():e instanceof SocketTimeoutException?"連線逾時，請稍後再試":
      local?"內建路線讀取失敗":"路線服務暫時無法使用，可先玩內建路線";
    host.runOnUiThread(()->{if(active()){status.setText(msg);setBusy(false);}});
   }finally{connection=null;}
  },"Neon.Route");worker.start();
 }
 private boolean active(){return !closed&&dialog.isShowing()&&!host.isFinishing()&&!host.isDestroyed();}
 private static final class Problem extends IOException {Problem(String msg){super(msg);}}
 private String download(double[] p)throws Exception{
  String url="https://routing.openstreetmap.de/routed-car/route/v1/driving/"+
    pair(p[1],p[0])+";"+pair(p[3],p[2])+"?overview=full&geometries=geojson";
  HttpsURLConnection h=(HttpsURLConnection)new URL(url).openConnection();connection=h;
  try{
   h.setConnectTimeout(6500);h.setReadTimeout(8500);h.setUseCaches(false);h.setInstanceFollowRedirects(false);
   h.setRequestProperty("User-Agent","NeonDrive/0.5 Android game test");
   h.setRequestProperty("Accept","application/json");
   if(closed||!acquire())throw new Problem("請間隔兩秒再查詢路線");
   int code=h.getResponseCode();
   if(code==400)throw new Problem("找不到可行駛的道路，請調整座標");
   if(code==429)throw new Problem("規劃服務忙碌，請稍後再試");
   if(code!=200)throw new IOException();
   if(h.getContentLengthLong()>LIMIT)throw new Problem("路線資料過大，請縮短行程");
   try(InputStream in=h.getInputStream()){return read(in);}
  }finally{h.disconnect();}
 }
 private static String read(InputStream in)throws IOException{
  long start=SystemClock.elapsedRealtime();byte[] buf=new byte[8192];
  ByteArrayOutputStream out=new ByteArrayOutputStream();
  for(int n;(n=in.read(buf))!=-1;){
   if(Thread.currentThread().isInterrupted()||SystemClock.elapsedRealtime()-start>15000)throw new SocketTimeoutException();
   if(out.size()+n>LIMIT)throw new Problem("路線資料過大，請縮短行程");
   out.write(buf,0,n);
  }
  return new String(out.toByteArray(),StandardCharsets.UTF_8);
 }
 // OSRM GeoJSON pairs are longitude first. Unwrap the date line for short crossings.
 static float[] parse(String json)throws Exception{
  JSONObject root=new JSONObject(json);
  if(!"Ok".equals(root.optString("code"))||root.getJSONArray("routes").length()==0)
   throw new Problem("找不到可行駛路線，請調整起終點");
  JSONObject route=root.getJSONArray("routes").getJSONObject(0),line=route.getJSONObject("geometry");
  double meters=route.getDouble("distance");
  if(!(meters>=200&&meters<=120000))throw new Problem("請選擇行車距離 0.2 至 120 公里的路線");
  JSONArray coords=line.getJSONArray("coordinates");
  if(!"LineString".equals(line.getString("type"))||coords.length()<2||coords.length()>30000)
   throw new Problem("路線格式或節點數不符，請調整起終點");
  float[] out=new float[coords.length()*2];
  double originLat=0,originLon=0,length=0,scale=6371008.8*Math.PI/180;
  int n=0;
  for(int i=0;i<coords.length();i++){
   JSONArray pt=coords.getJSONArray(i);
   double lon=pt.getDouble(0),lat=pt.getDouble(1);
   if(!valid(lat,lon))throw new Problem("路線包含無效座標");
   if(i==0){originLat=lat;originLon=lon;}
   float x=(float)(Math.IEEEremainder(lon-originLon,360)*scale*Math.cos(Math.toRadians((originLat+lat)/2)));
   float z=(float)((lat-originLat)*scale);
   if(n>0){
    double segment=Math.hypot(x-out[n-2],z-out[n-1]);
    if(segment<.05)continue;
    length+=segment;
   }
   out[n++]=x;out[n++]=z;
  }
  if(n<4||length<190||length>121500||Math.abs(length-meters)>Math.max(80,meters*.12))
   throw new Problem("路線實際長度異常，請改用其他起終點");
  return n==out.length?out:Arrays.copyOf(out,n);
 }
}
