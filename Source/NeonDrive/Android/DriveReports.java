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
    private static DriveReports instance;
    private final Context app;
    private final File dir,config;
    private final boolean ue;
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
    }
    public boolean enabled(){return peer!=null;}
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
            if(!config.isFile()){peer=null;return;}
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
            long since=peer.getLong("since");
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
                    enqueue(e);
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
        JSONObject p=peer;
        if(a.count==0||ue&&p==null||a.ms<1000)return;
        disk.execute(()->{
            try{
                JSONObject e=event("frames").put("mode",a.mode).put("width",a.width).put("height",a.height)
                  .put(ue?"rtSupport":"rt",a.rt).put("frames",a.count).put("ms",Math.round(a.ms))
                  .put("fps",round(a.fps())).put("low1",round(a.low())).put("worstMs",round(a.frames[a.count-1])).put("over100",a.stalls);
                if(!ue)e.put("cap",a.cap).put("traffic",a.traffic)
                    .put("below45",a.below45).put("below60",a.below60).put("gpuSamples",a.valid[5]);
                for(int i=0;i<METRICS.length;i++)if(a.valid[i]>0)e.put(METRICS[i],Math.round(10000.*a.sums[i]/a.valid[i])/10000.);
                if(!ue&&a.valid[26]>0)e.put("skyPairs",a.valid[26]);
                if(!ue&&a.valid[28]>0)e.put("reflectionPairs",a.valid[28]);
                // The phone keeps its own copy for sharing, paired or not.
                if(!ue)remember(e);
                if(p==null||peer!=p||!config.isFile()||!p.getString("token").equals(new JSONObject(read(config)).getString("token")))return;
                enqueue(e);sendPending();
            }catch(Exception ignored){status="無法暫存報告";}
        });
    }
    private static final int KEPT=120;
    private static final String[] SHARED={"version","mode","width","height","rt","cap","traffic","fps","low1",
        "worstMs","over100","below45","below60","powerW","batteryC","cpuPct","gpuPct","fenceMs","acquireMs",
        "recordMs","presentMs","gpuPrepMs","gpuSceneMs","gpuPostMs","gpuOpaqueMs","gpuNoReflectionMs",
        "gpuWithReflectionMs","visibleCars"};
    private File history(){return new File(dir,"history.log");}
    private List<String> kept()throws IOException {
        return history().isFile()?new ArrayList<>(Files.readAllLines(history().toPath(),StandardCharsets.UTF_8)):new ArrayList<>();
    }
    private void remember(JSONObject e)throws Exception {
        dir.mkdirs();
        List<String> lines=kept();lines.add(e.toString());
        File tmp=new File(history().getPath()+".tmp");
        Files.write(tmp.toPath(),lines.subList(Math.max(0,lines.size()-KEPT),lines.size()),StandardCharsets.UTF_8);
        Files.move(tmp.toPath(),history().toPath(),StandardCopyOption.ATOMIC_MOVE,StandardCopyOption.REPLACE_EXISTING);
    }
    /** The latest records as a small table, handed to whichever app the player picks. */
    public void share(Activity a){
        flush();
        disk.execute(()->{
            try{
                StringBuilder b=new StringBuilder();
                java.text.SimpleDateFormat time=new java.text.SimpleDateFormat("MM-dd HH:mm:ss",Locale.US);
                int rows=0;
                for(String line:kept()){
                    JSONObject e;
                    try{e=new JSONObject(line);}catch(Exception broken){continue;}
                    b.append(time.format(new Date(e.optLong("at"))));
                    for(String key:SHARED)b.append(',').append(e.optString(key,""));
                    b.append('\n');rows++;
                }
                if(rows==0){toast(a,"還沒有紀錄，先開車十幾秒");return;}
                String text="NeonDrive 效能紀錄  "+Build.MODEL+"  Android "+Build.VERSION.RELEASE+"  共 "+rows+" 筆（每筆約 10 秒）\ntime,"
                    +String.join(",",SHARED)+"\n"+b;
                Intent send=new Intent(Intent.ACTION_SEND).setType("text/plain").putExtra(Intent.EXTRA_TEXT,text);
                a.runOnUiThread(()->{
                    if(!a.isDestroyed()&&!a.isFinishing())a.startActivity(Intent.createChooser(send,"分享記錄"));
                });
            }catch(Exception e){toast(a,"無法讀取紀錄");}
        });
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
