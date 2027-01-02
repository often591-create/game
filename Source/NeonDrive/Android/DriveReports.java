package tw.neondrive;

import android.app.*;
import android.content.*;
import android.os.*;
import android.widget.*;
import android.text.InputType;
import org.json.JSONObject;
import java.io.*;
import java.net.*;
import java.nio.file.*;
import java.nio.charset.StandardCharsets;
import java.security.*;
import java.security.cert.CertificateFactory;
import java.util.*;
import java.util.concurrent.*;
import javax.net.ssl.*;

/** Explicitly paired LAN receiver. The launcher and UE run in separate processes. */
public final class DriveReports {
    private static final int PORT=41972, LIMIT=48;
    private static final String[] METRICS={"fenceMs","acquireMs","recordMs","presentMs",
        "gpuPrepMs","gpuSceneMs","gpuPostMs","cpuPct","gpuPct","powerW","batteryC",
        "gpuAsMs","gpuCullMs","gpuDepthMs","gpuDynamicMs","gpuWorldMs","gpuSkyMs",
        "probeCloudMs","probeShaftMs","probeReflectionMs","probeShadowMs","gpuGlowEndMs",
        "cloudCover","rain","gameHour","visibleCars","gpuSkyBaseMs","gpuOpaqueMs",
        "gpuNoReflectionMs","gpuWithReflectionMs"};
    // Only in the log on the phone, the computer does not know them. See GpuParts.h:
    // what each kind of surface costs, by leaving it out; partNoneMs is the error of that.
    private static final String[] EXTRA={"partNoneMs","partGroundMs","partHousesMs","partPlantsMs","partRoadsMs","partWaterMs","partCarsMs","partCloudsMs","partDistantMs",
        "nearKVerts","farKVerts","failedStarts","sharedShading"};
    /** Where EXTRA begins in what frame() is given. */
    int extra=-1;
    /** What this start has to do without, and why. */
    volatile String without="";
    private static DriveReports instance;
    private final Context app;
    private final File dir,config;
    private final boolean ue;
    // Kept on the phone and shared by hand: no computer, no account.
    private final DriveReportLog log;
    private volatile boolean keeping;private volatile int kept;
    private final ExecutorService disk=Executors.newSingleThreadExecutor(), network=Executors.newSingleThreadExecutor();
    private volatile JSONObject peer;
    private volatile String status="尚無新報告";
    private volatile Socket active;
    private final java.util.concurrent.atomic.AtomicBoolean busy=new java.util.concurrent.atomic.AtomicBoolean();
    private volatile long retry;
    private long last,wall,cpu;
    private DriveReportStats stats=new DriveReportStats();

    public static synchronized DriveReports open(Activity host) {
        if (instance==null) instance=new DriveReports(host.getApplicationContext());
        DriveReports r=instance;
        r.disk.execute(r::resume);
        return r;
    }
    private DriveReports(Context c) {
        app=c; ue=c.getPackageName().endsWith(".unreal");
        dir=new File(c.getNoBackupFilesDir(),"reports");
        config=new File(dir,"peer");
        log=new DriveReportLog(new File(dir,"log.txt"),columns());keeping=!ue;
    }
    // Names in the log on the phone. The computer keeps the old ones: its
    // receiver turns away a report with a field it does not know.
    private static final String[][] RENAMED={{"probeShaftMs","way0Ms"},{"probeShadowMs","way1Ms"},{"probeCloudMs","way2Ms"},{"probeReflectionMs","way3Ms"},{"gpuGlowEndMs","way"}};
    private static String[] columns(){
        String[] names=METRICS.clone();
        for(int i=0;i<names.length;i++)for(String[] r:RENAMED)if(names[i].equals(r[0]))names[i]=r[1];
        String[] all=Arrays.copyOf(names,names.length+EXTRA.length);System.arraycopy(EXTRA,0,all,names.length,EXTRA.length);
        return all;
    }
    private String zone="";private float zoneX,zoneZ,zoneUp;
    /** Where the car is. Another district starts another line of the log. */
    public synchronized void place(String name,boolean apart,float x,float z,float up){
        if(apart&&!name.equals(zone)&&stats.count>0)flush();
        zone=name;zoneX=x;zoneZ=z;zoneUp=up;
    }
    public boolean enabled(){return peer!=null||keeping;}
    int kept(){return kept;}
    boolean keeping(){return keeping;}
    private static String read(File f)throws IOException {
        return new String(Files.readAllBytes(f.toPath()),StandardCharsets.UTF_8);
    }
    private static void save(File file,JSONObject data)throws Exception {
        File tmp=new File(file.getPath()+".tmp");
        Files.write(tmp.toPath(),data.toString().getBytes(StandardCharsets.UTF_8));
        Files.move(tmp.toPath(),file.toPath(),StandardCopyOption.ATOMIC_MOVE,StandardCopyOption.REPLACE_EXISTING);
    }
    private void resume(){
        try {
            dir.mkdirs();
            keeping=!ue&&!new File(dir,"nolog").exists();kept=keeping?log.count():0;
            if(!config.isFile()){peer=null;if(keeping)exits();return;}
            JSONObject p=new JSONObject(read(config));
            if(peer==null||!peer.optString("token").equals(p.getString("token")))peer=p;
            if(!ue||Application.getProcessName().endsWith(":launcher"))exits();
            sendPending();
        }catch(Exception ignored){status="無法讀取本機設定";}
    }
    private JSONObject event(String type)throws Exception {
        String model=Build.MODEL.replaceAll("[^A-Za-z0-9 ._+-]","_");
        return new JSONObject().put("id",UUID.randomUUID().toString()).put("kind",type)
          .put("app",ue?"ue":"vulkan").put("version",app.getPackageManager().getPackageInfo(app.getPackageName(),0).versionName)
          .put("sdk",Build.VERSION.SDK_INT).put("model",model.substring(0,Math.min(48,model.length())))
          .put("at",System.currentTimeMillis());
    }
    private void exits() {
        try {
            File watermark=new File(dir,"exit");
            JSONObject p=peer;long since=p==null?0:p.getLong("since");
            if(watermark.exists())since=Math.max(since,new JSONObject(read(watermark)).getLong("at"));
            List<ApplicationExitInfo> items=app.getSystemService(ActivityManager.class)
                .getHistoricalProcessExitReasons(app.getPackageName(),0,20);
            for(int i=items.size()-1;i>=0;i--){
                ApplicationExitInfo x=items.get(i);
                if(x.getTimestamp()<=since||!app.getPackageName().equals(x.getProcessName()))continue;
                switch(x.getReason()){
                case ApplicationExitInfo.REASON_CRASH: case ApplicationExitInfo.REASON_CRASH_NATIVE:
                case ApplicationExitInfo.REASON_ANR: case ApplicationExitInfo.REASON_LOW_MEMORY:
                case ApplicationExitInfo.REASON_SIGNALED:
                    JSONObject e=event("exit").put("at",x.getTimestamp()).put("reason",x.getReason())
                        .put("status",x.getStatus()).put("pssKB",x.getPss());
                    keep(e,x.getDescription(),"",0,0,0);if(p!=null)enqueue(e);
                    save(watermark,new JSONObject().put("at",x.getTimestamp()));
                }
            }
        }catch(Exception ignored){/* The OS may not retain any exit information. */}
    }

    public synchronized void frame(int mode,int w,int h,int rt,int traffic,int cap,float[] s,int offset) {
        long now=System.nanoTime();
        if(mode==0){ if(last!=0)flush(); return; }
        if(stats.mode!=mode||stats.rt!=rt||stats.cap!=cap||stats.width!=w||stats.height!=h)flush();
        if(last!=0){
            for(int i=0;i<7;i++) if(s[offset+i]>=0)stats.sensor(i,s[offset+i]);
            for(int i=11;i<METRICS.length;i++) {
                float value=s[offset+i-4];
                if(value>=0)stats.sensor(i,value);
            }
            if(extra>=0)for(int i=0;i<EXTRA.length;i++){
                float value=s[extra+i];
                if(i<9?value>-900:value>=0)stats.sensor(METRICS.length+i,value);
            }
            if(stats.add((now-last)*1e-6f))finish();
        }
        last=now;
        stats.mode=mode;stats.width=w;stats.height=h;stats.rt=rt;stats.traffic=traffic;stats.cap=cap;
    }
    public void batch(float[] ms,int mode,int w,int h,int rt) {
        if(!enabled())return;
        disk.execute(()->{
            if(!enabled())return;
            synchronized(this){
                if(stats.mode!=mode||stats.width!=w||stats.height!=h||stats.rt!=rt)flush();
            }
            sampleUE();
            synchronized(this){
                for(float interval:ms){
                    stats.mode=mode;stats.width=w;stats.height=h;stats.rt=rt;
                    if(stats.add(interval))finish();
                }
            }
        });
    }
    private static double pct(String s){
        try{return Double.parseDouble(s.replace("%",""));}catch(Exception ignored){return Double.NaN;}
    }
    synchronized void sensors(String cpuLoad,String gpuLoad,double power,int tenths) {
        stats.sensor(7,pct(cpuLoad));stats.sensor(8,pct(gpuLoad));stats.sensor(9,power);
        if(tenths!=Integer.MIN_VALUE)stats.sensor(10,tenths*.1);
    }
    private void sampleUE(){
        long now=SystemClock.elapsedRealtime(),used=android.os.Process.getElapsedCpuTime();
        String load=wall>0&&now>wall&&now-wall<3000?Double.toString(100.*(used-cpu)/(now-wall)):"";
        wall=now;cpu=used;
        double power=Double.NaN;int temp=Integer.MIN_VALUE;
        try{
            Intent t=app.registerReceiver(null,new IntentFilter(Intent.ACTION_BATTERY_CHANGED));
            temp=t.getIntExtra(BatteryManager.EXTRA_TEMPERATURE,temp);
            int mv=t.getIntExtra(BatteryManager.EXTRA_VOLTAGE,0);
            int ua=app.getSystemService(BatteryManager.class).getIntProperty(BatteryManager.BATTERY_PROPERTY_CURRENT_NOW);
            if(t.getIntExtra(BatteryManager.EXTRA_PLUGGED,-1)==0&&t.getIntExtra(BatteryManager.EXTRA_STATUS,0)==BatteryManager.BATTERY_STATUS_DISCHARGING
              && !Build.PRODUCT.startsWith("sdk_")&&mv>0&&ua<0&&ua!=Integer.MIN_VALUE)power=-(double)ua*mv/1e9;
        }catch(Exception ignored){}
        sensors(load,gpuLoad(),power,temp);
    }
    static String gpuLoad(){
        for(String path:new String[]{"/sys/class/kgsl/kgsl-3d0/gpu_busy_percentage","/sys/class/kgsl/kgsl-3d0/gpubusy","/sys/kernel/ged/hal/gpu_utilization","/sys/class/misc/mali0/device/utilization"}){
            try(BufferedReader file=new BufferedReader(new FileReader(path))){
                java.util.regex.Matcher m=java.util.regex.Pattern.compile("[0-9]+").matcher(file.readLine());
                if(!m.find())continue;
                double v=Double.parseDouble(m.group());
                if(path.endsWith("gpubusy")){if(!m.find())continue;v*=100./Double.parseDouble(m.group());}
                if(v>=0&&v<=100)return Math.round(v)+"%";
            }catch(Exception ignored){}
        }
        return "無讀值";
    }
    public synchronized void flush(){
        last=0;
        if(stats.count>0||stats.valid[7]>0)finish();
    }
    private void finish(){
        DriveReportStats a=stats;stats=new DriveReportStats();
        JSONObject p=peer;final String where=zone;final float atX=zoneX,atZ=zoneZ,up=zoneUp;
        if(a.count==0||(p==null&&!keeping)||a.ms<1000)return;
        disk.execute(()->{
            try{
                boolean send=p!=null;
                if(send&&(peer!=p||!config.isFile()||!p.getString("token").equals(new JSONObject(read(config)).getString("token"))))send=false;
                if(!send&&!keeping)return;
                JSONObject e=event("frames").put("mode",a.mode).put("width",a.width).put("height",a.height)
                  .put(ue?"rtSupport":"rt",a.rt).put("frames",a.count).put("ms",Math.round(a.ms))
                  .put("fps",round(a.fps())).put("low1",round(a.low())).put("worstMs",round(a.frames[a.count-1])).put("over100",a.stalls);
                if(!ue)e.put("cap",a.cap).put("traffic",a.traffic)
                    .put("below45",a.below45).put("below60",a.below60).put("gpuSamples",a.valid[5]);
                for(int i=0;i<METRICS.length;i++)if(a.valid[i]>0)e.put(METRICS[i],Math.round(10000.*a.sums[i]/a.valid[i])/10000.);
                if(!ue&&a.valid[26]>0)e.put("skyPairs",a.valid[26]);
                if(!ue&&a.valid[28]>0)e.put("reflectionPairs",a.valid[28]);
                JSONObject full=new JSONObject(e.toString());
                for(int i=0;i<EXTRA.length;i++){final int k=METRICS.length+i;if(a.valid[k]>0)full.put(EXTRA[i],Math.round(10000.*a.sums[k]/a.valid[k])/10000.);}
                if(!without.isEmpty())full.put("without",without);
                keep(full,null,where,atX,atZ,up);if(send){enqueue(e);sendPending();}
            }catch(Exception ignored){status="無法暫存報告";}
        });
    }
    private void keep(JSONObject e,String note,String where,float atX,float atZ,float up)throws Exception {
        if(!keeping)return;
        Map<String,Object> m=new HashMap<>();
        for(Iterator<String> i=e.keys();i.hasNext();){String k=i.next();m.put(k,e.get(k));}
        for(String[] r:RENAMED)if(m.containsKey(r[0]))m.put(r[1],m.remove(r[0]));
        if(!where.isEmpty()){m.put("zone",where);m.put("x",Math.round(atX));m.put("z",Math.round(atZ));m.put("above",Math.round(up));}
        m.put("time",new java.text.SimpleDateFormat("MM-dd HH:mm:ss",Locale.US).format(new Date(e.getLong("at"))));
        if("exit".equals(e.getString("kind")))m.put("kind","exit reason "+e.optInt("reason")+" status "+e.optInt("status")+" MB "+e.optLong("pssKB")/1024+(note==null?"":" "+note));
        log.add(log.line(m));kept=log.count();
    }
    private static double round(double value){return Math.round(value*100.)/100.;}
    private File[] queue(){
        File[] files=dir.listFiles((d,n)->n.endsWith(".json"));
        if(files==null)return new File[0];
        Arrays.sort(files);return files;
    }
    private void enqueue(JSONObject e)throws Exception{
        save(new File(dir,e.getLong("at")+"-"+e.getString("id")+".json"),e);
        File[] files=queue();
        for(int i=0;i<files.length-LIMIT;i++)files[i].delete();
    }

    private static InetAddress address(String host)throws Exception {
        if(!host.matches("[0-9]{1,3}(\\.[0-9]{1,3}){3}"))throw new IOException();
        InetAddress addr=InetAddress.getByName(host);
        if(!addr.isSiteLocalAddress()||!addr.getHostAddress().equals(host))throw new IOException();
        return addr;
    }
    private static Socket connect(String host)throws Exception {
        Socket s=new Socket(Proxy.NO_PROXY);
        try{
            s.connect(new InetSocketAddress(address(host),PORT),2500);
            s.setSoTimeout(3500);return s;
        }catch(Exception e){s.close();throw e;}
    }
    // Only the receiver's public certificate is sent before TLS. Never trust a
    // system CA, host redirect, or replacement certificate for a paired peer.
    private static byte[] certificate(Socket socket)throws Exception {
        DataInputStream in=new DataInputStream(socket.getInputStream());
        int size=in.readUnsignedShort();
        if(size<256||size>4096)throw new IOException();
        byte[] der=new byte[size];in.readFully(der);return der;
    }
    private static String pin(byte[] der)throws Exception {
        StringBuilder b=new StringBuilder();
        for(byte n:MessageDigest.getInstance("SHA-256").digest(der))b.append(String.format(Locale.US,"%02X",n));
        return b.toString();
    }
    private String exchange(String host,String hash,String credential,String data)throws Exception {
        try(Socket raw=connect(host)){
            active=raw;
            byte[] der=certificate(raw);
            if(!pin(der).equals(hash))throw new IOException();
            KeyStore ks=KeyStore.getInstance(KeyStore.getDefaultType());ks.load(null,null);
            ks.setCertificateEntry("receiver",CertificateFactory.getInstance("X.509").generateCertificate(new ByteArrayInputStream(der)));
            TrustManagerFactory tm=TrustManagerFactory.getInstance(TrustManagerFactory.getDefaultAlgorithm());tm.init(ks);
            SSLContext tls=SSLContext.getInstance("TLS");tls.init(null,tm.getTrustManagers(),null);
            try(SSLSocket s=(SSLSocket)tls.getSocketFactory().createSocket(raw,host,PORT,true)){
                s.setEnabledProtocols(new String[]{"TLSv1.3"});s.setSoTimeout(3500);s.startHandshake();
                if(!MessageDigest.isEqual(der,s.getSession().getPeerCertificates()[0].getEncoded()))throw new IOException();
                if(data!=null&&(peer==null||!config.isFile()||!credential.equals(new JSONObject(read(config)).getString("token"))))throw new IOException();
                String line=data==null?"PAIR "+credential:"REPORT "+credential+" "+data;
                s.getOutputStream().write((line+"\n").getBytes(StandardCharsets.UTF_8));
                DataInputStream in=new DataInputStream(s.getInputStream());
                byte[] answer=new byte[in.readUnsignedByte()];in.readFully(answer);
                return new String(answer,StandardCharsets.US_ASCII);
            }
        }finally{active=null;}
    }
    private void sendPending(){
        final JSONObject p=peer;
        if(p==null||SystemClock.elapsedRealtime()<retry||!busy.compareAndSet(false,true))return;
        network.execute(()->{
            try{
                for(File f:queue()){
                    if(p!=peer||!config.isFile())break;
                    String data=read(f);
                    String ack=exchange(p.getString("ip"),p.getString("pin"),p.getString("token"),data);
                    JSONObject report=new JSONObject(data);
                    // 0.16 receivers reject unknown fields with an empty ACK.
                    // Retry only on that explicit response, under the same
                    // pinned session credentials and immutable report ID.
                    if(ack.isEmpty()&&report.has("reflectionPairs")){
                        report.remove("gpuNoReflectionMs");report.remove("gpuWithReflectionMs");report.remove("reflectionPairs");
                        ack=exchange(p.getString("ip"),p.getString("pin"),p.getString("token"),report.toString());
                    }
                    if(ack.isEmpty()&&report.has("skyPairs")){
                        report.remove("gpuSkyBaseMs");report.remove("gpuOpaqueMs");report.remove("skyPairs");
                        ack=exchange(p.getString("ip"),p.getString("pin"),p.getString("token"),report.toString());
                    }
                    if(!ack.equals(report.getString("id")))throw new IOException();
                    f.delete();status="最近送達 "+android.text.format.DateFormat.format("HH:mm:ss",System.currentTimeMillis());
                }
            }catch(Exception ignored){
                retry=SystemClock.elapsedRealtime()+20000;
                status="尚未送達，遊戲中自動重試";
            }finally{busy.set(false);}
        });
    }
    private static void toast(Activity a,String text){
        a.runOnUiThread(()->Toast.makeText(a,text,Toast.LENGTH_LONG).show());
    }
    private static EditText input(Activity a,String hint,boolean ip){
        EditText field=new EditText(a);field.setSingleLine();field.setHint(hint);
        field.setInputType(ip?InputType.TYPE_CLASS_TEXT|InputType.TYPE_TEXT_VARIATION_URI:
            InputType.TYPE_CLASS_NUMBER|InputType.TYPE_NUMBER_VARIATION_PASSWORD);
        return field;
    }
    /** The menu behind the button: what is kept, and what to do with it. */
    void menu(Activity a){
        flush();
        String[] items={"分享給 Claude（傳送檔案）","複製文字（貼到聊天裡）",keeping?"暫停記錄":"開始記錄","清除手機裡的紀錄","改用電腦自動回傳…"};
        new AlertDialog.Builder(a).setTitle("效能紀錄  ·  "+(keeping?"已存 "+kept+" 筆":"未記錄"))
          .setItems(items,(d,i)->{
              if(i==4){settings(a);return;}
              disk.execute(()->{
                  try{
                      if(i==2){
                          File off=new File(dir,"nolog");
                          if(keeping)Files.write(off.toPath(),new byte[0]);else Files.deleteIfExists(off.toPath());
                          keeping=!keeping;kept=keeping?log.count():0;toast(a,keeping?"開始記錄":"已暫停記錄");return;
                      }
                      if(i==3){log.clear();kept=0;toast(a,"已清除");return;}
                      if(log.count()==0){toast(a,"還沒有紀錄，先開車十秒以上");return;}
                      if(i==1){
                          String text=log.text(120);
                          a.runOnUiThread(()->{
                              ((ClipboardManager)a.getSystemService(Context.CLIPBOARD_SERVICE)).setPrimaryClip(ClipData.newPlainText("NeonDrive",text));
                              Toast.makeText(a,"已複製最近 20 分鐘，到聊天長按貼上",Toast.LENGTH_LONG).show();
                          });return;
                      }
                      File out=DriveReportFile.file(app);out.getParentFile().mkdirs();
                      Files.write(out.toPath(),log.text(DriveReportLog.KEEP).getBytes(StandardCharsets.UTF_8));
                      a.runOnUiThread(()->{
                          android.net.Uri u=DriveReportFile.uri(app);
                          Intent send=new Intent(Intent.ACTION_SEND).setType("text/plain").putExtra(Intent.EXTRA_STREAM,u).addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
                          send.setClipData(ClipData.newRawUri(DriveReportFile.NAME,u));
                          try{a.startActivity(Intent.createChooser(send,"傳送效能紀錄"));}
                          catch(ActivityNotFoundException e){toast(a,"找不到可以接收檔案的 app，請改用複製文字");}
                      });
                  }catch(Exception e){toast(a,"沒有完成，請檢查手機儲存空間");}
              });
          }).setNegativeButton("返回",null).show();
    }
    public void settings(Activity a){
        JSONObject p=peer;
        if(p!=null){
            new AlertDialog.Builder(a).setTitle("自動回傳  ·  已配對")
              .setMessage(p.optString("ip")+"   /   "+status+"\n待傳 "+queue().length+" 筆。解除配對會清除手機待傳資料，已送達的報告留在電腦。")
              .setNegativeButton("返回",null).setNeutralButton("立即重試",(d,w)->{retry=0;sendPending();})
              .setPositiveButton("解除配對",(d,w)->{
                  peer=null;flush();
                  disk.execute(()->{
                      try{
                          Files.deleteIfExists(config.toPath());
                          Socket s=active;if(s!=null)s.close();
                          for(File f:queue())Files.deleteIfExists(f.toPath());
                          new File(dir,"exit").delete();
                          status="尚無新報告";toast(a,"已關閉回傳並清除待傳報告");
                      }catch(IOException e){toast(a,"停用未完成，請檢查手機儲存空間");}
                  });
              }).show();
            return;
        }
        EditText ip=input(a,"電腦的區域網路 IP",true);
        new AlertDialog.Builder(a).setTitle("自動回傳至自己的電腦")
          .setMessage("先在同一網路的電腦開啟接收器。配對後每約 10 秒傳送機型、版本、時間、畫面設定、遊戲模式、幀率與耗時、CPU、GPU、電池功耗及溫度。重開時補送異常退出代碼與記憶體用量。離線保留最近 48 筆。無照片、路線、帳號或完整日誌。")
          .setView(ip).setNegativeButton("取消",null).setPositiveButton("核對電腦",(d,w)->{
              final String host=ip.getText().toString().trim();
              network.execute(()->{
                  try(Socket s=connect(host)){
                      String hash=pin(certificate(s));
                      a.runOnUiThread(()->confirm(a,host,hash));
                  }catch(Exception e){toast(a,"連不到接收器，請確認同一區網、IP 和防火牆");}
              });
          }).show();
    }
    private void confirm(Activity a,String host,String hash){
        if(a.isDestroyed()||a.isFinishing())return;
        EditText code=input(a,"電腦上的 8 位配對碼",false);
        new AlertDialog.Builder(a).setTitle("確認接收器  ·  "+host)
          .setMessage("請核對電腦上的指紋，完全一致才輸入配對碼。\n"+hash.substring(0,16))
          .setView(code).setNegativeButton("取消",null).setPositiveButton("同意並開啟",(d,w)->{
              String password=code.getText().toString().trim();
              network.execute(()->{
                  try{
                      if(!password.matches("[0-9]{8}"))throw new IOException();
                      String token=exchange(host,hash,password,null);
                      if(!token.matches("[0-9a-f]{64}"))throw new IOException();
                      JSONObject p=new JSONObject().put("ip",host).put("pin",hash).put("token",token).put("since",System.currentTimeMillis());
                      disk.execute(()->{
                          try{
                              dir.mkdirs();
                              for(File f:queue())Files.deleteIfExists(f.toPath());
                              save(config,p);retry=0;peer=p;
                              toast(a,"已配對，開始遊玩後自動回傳");
                          }catch(Exception e){toast(a,"無法儲存配對");}
                      });
                  }catch(Exception e){toast(a,"配對失敗，請檢查最新配對碼及接收器");}
              });
          }).show();
    }
}
