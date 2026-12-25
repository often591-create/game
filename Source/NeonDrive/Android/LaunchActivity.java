package tw.neondrive.unreal;

import android.app.Activity;
import android.app.ActivityManager;
import android.app.AlertDialog;
import android.app.ApplicationExitInfo;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Intent;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.os.Build;
import android.os.Bundle;
import android.view.Gravity;
import android.view.View;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import java.io.BufferedReader;
import java.io.InputStreamReader;
import java.util.LinkedHashSet;
import java.util.Locale;
import java.util.concurrent.TimeUnit;

/** Development build only. No UE libraries or additional permissions required. */
public final class LaunchActivity extends Activity {
    private static final String BASE = "-ForceDPCVars=r.Vulkan.UseChunkedPSOCache=0,r.Vulkan.PipelineCacheLoad=0";
    private static final String MOBILE = ",r.Android.DisableVulkanSM5Support=1";
    private static final int MINT = 0xff79efd6, INK = 0xff09121e, MUTED = 0xffbacce0;
    private boolean launching;
    private String report;

    private int dp(int v) { return Math.round(v * getResources().getDisplayMetrics().density); }

    private TextView label(LinearLayout parent, String text, int size, int color, boolean bold) {
        TextView v = new TextView(this);
        v.setText(text);
        v.setTextColor(color);
        v.setTextSize(size);
        if (bold) v.setTypeface(Typeface.DEFAULT_BOLD);
        v.setPadding(0,dp(3),0,dp(3));
        parent.addView(v);
        return v;
    }

    private Button button(LinearLayout parent, String text, int bg, int fg) {
        Button b = new Button(this);
        b.setText(text);
        b.setTextSize(16);
        b.setTextColor(fg);
        b.setAllCaps(false);
        b.setTypeface(Typeface.DEFAULT_BOLD);
        GradientDrawable shape = new GradientDrawable();
        shape.setCornerRadius(dp(11));
        shape.setColor(bg);
        b.setBackground(shape);
        b.setMinHeight(dp(48));
        b.setPadding(dp(8),dp(8),dp(8),dp(8));
        LinearLayout.LayoutParams box = new LinearLayout.LayoutParams(0,-2,1);
        box.setMargins(0,dp(12),dp(10),dp(8));
        parent.addView(b,box);
        return b;
    }

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        ScrollView scroll = new ScrollView(this);
        scroll.setFillViewport(true);
        scroll.setBackgroundColor(INK);
        scroll.setOnApplyWindowInsetsListener((v,insets) -> {
            android.graphics.Insets safe = insets.getInsets(android.view.WindowInsets.Type.systemBars()
                | android.view.WindowInsets.Type.displayCutout());
            v.setPadding(safe.left,safe.top,safe.right,safe.bottom);
            return insets;
        });
        LinearLayout page = new LinearLayout(this);
        page.setOrientation(LinearLayout.VERTICAL);
        page.setGravity(Gravity.CENTER_VERTICAL);
        page.setPadding(dp(28),dp(12),dp(18),dp(12));
        scroll.addView(page);
        label(page,"NEON  /  DRIVE     •     UE 5.8.4     /     0.15",13,MINT,true);
        label(page,"選擇啟動方式",25,0xffffffff,true);
        label(page,"先試原畫質。若啟動時閃退，重新開啟後可查看診斷或選擇相容模式。",14,MUTED,false);
        LinearLayout row = new LinearLayout(this);
        page.addView(row);
        Button normal = button(row,"原畫質啟動",MINT,INK);
        Button mobile = button(row,"相容模式",0xff243854,0xfff1f7ff);
        Button details = button(row,"啟動診斷",0xff243854,0xfff1f7ff);
        tw.neondrive.DriveReports reports = tw.neondrive.DriveReports.open(this);
        button(row,"自動回傳",0xff243854,0xfff1f7ff).setOnClickListener(v -> reports.settings(this));
        label(page,"原畫質保留裝置的光追設定。相容模式使用 Vulkan ES 3.1，關閉硬體光追與完整體積雲。",13,MUTED,false);
        TextView status = label(page,"正在檢查上一次的退出紀錄…",13,0xffffce87,false);
        normal.setOnClickListener(v -> startGame(false));
        mobile.setOnClickListener(v -> startGame(true));
        details.setEnabled(false);
        details.setOnClickListener(v -> showReport());
        setContentView(scroll);
        String last = getPreferences(0).getString("mode","尚無");
        new Thread(() -> {
            String result = previousExit(last);
            runOnUiThread(() -> {
                if (isFinishing() || isDestroyed()) return;
                report = result;
                status.setText(result.split("\n",2)[0]);
                details.setEnabled(true);
            });
        },"DriveExitInfo").start();
    }

    private void startGame(boolean mobile) {
        if (launching) return;
        launching = true;
        getPreferences(0).edit().putString("mode",mobile?"相容模式":"原畫質").apply();
        // Never forward extras from the public launcher intent.
        Intent i = new Intent().setClassName(this,"com.epicgames.unreal.SplashActivity");
        i.putExtra("cmdline", BASE + (mobile ? MOBILE : ""));
        startActivity(i);
        finish();
    }

    private String previousExit(String mode) {
        String hardware = Build.MANUFACTURER+" "+Build.MODEL+"  •  Android "+Build.VERSION.RELEASE
            +"\n"+Build.SOC_MODEL+"  •  Neon Drive 0.15  •  上次選擇 "+mode;
        try {
            ActivityManager manager = getSystemService(ActivityManager.class);
            for (ApplicationExitInfo x : manager.getHistoricalProcessExitReasons(getPackageName(),0,24)) {
                if (!getPackageName().equals(x.getProcessName())) continue;
                String reason;
                switch (x.getReason()) {
                    case ApplicationExitInfo.REASON_CRASH_NATIVE: reason="原生程式崩潰"; break;
                    case ApplicationExitInfo.REASON_CRASH: reason="Android 程式崩潰"; break;
                    case ApplicationExitInfo.REASON_LOW_MEMORY: reason="系統記憶體不足"; break;
                    case ApplicationExitInfo.REASON_ANR: reason="應用程式沒有回應"; break;
                    case ApplicationExitInfo.REASON_SIGNALED: reason="系統訊號終止"; break;
                    case ApplicationExitInfo.REASON_EXIT_SELF: reason="程式自行退出"; break;
                    case ApplicationExitInfo.REASON_USER_REQUESTED: reason="使用者或系統要求停止"; break;
                    default: reason="其他退出原因";
                }
                String when = android.text.format.DateFormat.format("MM-dd HH:mm:ss",x.getTimestamp()).toString();
                return "上次退出  ·  "+when+"  ·  "+reason+"\n"+hardware
                    +"\nreason="+x.getReason()+"   status="+x.getStatus()+"   PSS="+x.getPss()+" KB"
                    +logSummary(x.getPid());
            }
        } catch (RuntimeException ignored) {
            return "系統未提供退出資訊\n"+hardware;
        }
        return "尚無可讀取的遊戲退出紀錄\n"+hardware;
    }

    // Android limits unprivileged logcat to our own UID. Further narrow by
    // process, tag and a small allowlist. Do not collect or upload full logs.
    private String logSummary(int pid) {
        if (pid<=0) return "";
        java.lang.Process proc = null;
        LinkedHashSet<String> lines = new LinkedHashSet<>();
        try {
            proc = new ProcessBuilder("/system/bin/logcat","-d","--pid="+pid,"-t","1000","-v","raw",
                "UE:D","AndroidRuntime:E","libc:F","*:S").redirectErrorStream(true).start();
            final java.lang.Process reader = proc;
            Thread timeout = new Thread(() -> {
                try { if (!reader.waitFor(1800,TimeUnit.MILLISECONDS)) reader.destroyForcibly(); }
                catch (InterruptedException ignored) { reader.destroy(); }
            });
            timeout.start();
            try (BufferedReader r = new BufferedReader(new InputStreamReader(proc.getInputStream()))) {
                String line;
                while ((line=r.readLine())!=null) {
                    String low=line.toLowerCase(Locale.ROOT);
                    if (!(low.contains("assertion failed") || low.contains("fatal error") ||
                          low.contains("fatal signal") || low.contains("vk_error_") ||
                          low.contains("caused by:") || low.contains("unsatisfiedlinkerror") ||
                          low.contains("logvulkanrhi: error:") || low.contains("neon drive capabilities") ||
                          low.contains("vulkan rhi shaderplatform") || low.contains("out of memory"))) continue;
                    if (low.contains("token") || low.contains("http") || low.contains("password")) continue;
                    line=line.replaceAll("(?i)(?:[a-z]:)?/[^\\s]+","…").trim();
                    if (!line.isEmpty()) lines.add(line.substring(0,Math.min(200,line.length())));
                    if (lines.size()>7) lines.remove(lines.iterator().next());
                }
            }
        } catch (Exception ignored) {
            // HistoricalProcessExitReasons works without access to logcat.
        } finally { if (proc!=null) proc.destroy(); }
        return lines.isEmpty() ? "" : "\n"+String.join("\n",lines);
    }

    private void showReport() {
        new AlertDialog.Builder(this).setTitle("啟動診斷  ·  僅在本機顯示")
            .setMessage(report).setNegativeButton("返回",null)
            .setPositiveButton("複製診斷", (dialog,button) -> getSystemService(ClipboardManager.class)
                .setPrimaryClip(ClipData.newPlainText("Neon Drive",report))).show();
    }
}
