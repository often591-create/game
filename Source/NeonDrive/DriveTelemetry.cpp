#include "DriveTelemetry.h"

#if PLATFORM_ANDROID
#include "Async/Async.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"
#include "Misc/ScopeExit.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#if USE_ANDROID_JNI
#include "Android/AndroidJavaEnv.h"
#endif

namespace ND::TelemetryDetail
{
    static FString GpuLoad()
    {
        // Device-wide busy counters. KGSL gpubusy is a busy/total pair.
        struct FCounter { const char* Path; bool bPair; };
        constexpr FCounter Counters[] = {
            {"/sys/class/kgsl/kgsl-3d0/gpu_busy_percentage",false},
            {"/sys/class/kgsl/kgsl-3d0/gpubusy",true},
            {"/sys/kernel/ged/hal/gpu_utilization",false},
            {"/sys/class/misc/mali0/device/utilization",false}
        };
        for (const auto& Counter : Counters)
        {
            FILE* File = fopen(Counter.Path, "r");
            if (!File) continue;
            char Line[96];
            const bool bRead = fgets(Line, sizeof(Line), File) != nullptr;
            fclose(File);
            if (!bRead) continue;
            char* End = nullptr;
            const long Busy = strtol(Line, &End, 10);
            if (End == Line || Busy < 0) continue;
            const long Total = Counter.bPair ? strtol(End, nullptr, 10) : 100;
            if (Total > 0 && Busy <= Total)
                return FString::Printf(TEXT("%.0f%%"), 100.0 * Busy / Total);
        }
        return TEXT("N/A");
    }

#if USE_ANDROID_JNI
    static void Battery(FString& Watts, FString& Temp)
    {
        if (FPlatformMisc::GetDeviceModel().Contains(TEXT("Emulator")) ||
            FPlatformMisc::GetProductName().StartsWith(TEXT("sdk_"))) return;
        JNIEnv* Env = AndroidJavaEnv::GetJavaEnv();
        jobject Activity = AndroidJavaEnv::GetGameActivityThis();
        if (!Env || !Activity || Env->ExceptionCheck()) return;
        if (Env->PushLocalFrame(24) < 0) { Env->ExceptionClear(); return; }
        ON_SCOPE_EXIT
        {
            if (Env->ExceptionCheck()) Env->ExceptionClear();
            Env->PopLocalFrame(nullptr);
        };

        // Query the sticky intent only. A null receiver registers no listener.
        jclass Context = Env->GetObjectClass(Activity);
        if (!Context) return;
        jmethodID Receive = Env->GetMethodID(Context, "registerReceiver",
            "(Landroid/content/BroadcastReceiver;Landroid/content/IntentFilter;)Landroid/content/Intent;");
        if (!Receive) return;
        jclass FilterClass = Env->FindClass("android/content/IntentFilter");
        if (!FilterClass) return;
        jmethodID Init = Env->GetMethodID(FilterClass, "<init>", "(Ljava/lang/String;)V");
        if (!Init) return;
        jstring Action = Env->NewStringUTF("android.intent.action.BATTERY_CHANGED");
        if (!Action) return;
        jobject Filter = Env->NewObject(FilterClass, Init, Action);
        if (!Filter || Env->ExceptionCheck()) return;
        jobject Intent = Env->CallObjectMethod(Activity, Receive, static_cast<jobject>(nullptr), Filter);
        if (!Intent || Env->ExceptionCheck()) return;
        jclass IntentClass = Env->GetObjectClass(Intent);
        if (!IntentClass) return;
        jmethodID Extra = Env->GetMethodID(IntentClass, "getIntExtra", "(Ljava/lang/String;I)I");
        if (!Extra) return;
        auto Read = [&](const char* Name) -> jint
        {
            jstring Key = Env->NewStringUTF(Name);
            if (!Key) { Env->ExceptionClear(); return MIN_int32; }
            const jint Value = Env->CallIntMethod(Intent, Extra, Key, jint(MIN_int32));
            if (Env->ExceptionCheck()) { Env->ExceptionClear(); return MIN_int32; }
            return Value;
        };
        const jint Tenths = Read("temperature");
        if (Tenths != MIN_int32) Temp = FString::Printf(TEXT("%.1fC"), Tenths * .1);
        const jint Millivolts = Read("voltage");
        constexpr jint Discharging = 3, CurrentNow = 2; // android.os.BatteryManager
        if (Read("plugged") != 0 || Read("status") != Discharging || Millivolts <= 0) return;
        jclass ManagerClass = Env->FindClass("android/os/BatteryManager");
        if (!ManagerClass) return;
        jmethodID Service = Env->GetMethodID(Context, "getSystemService", "(Ljava/lang/Class;)Ljava/lang/Object;");
        if (!Service) return;
        jobject Manager = Env->CallObjectMethod(Activity, Service, ManagerClass);
        if (!Manager || Env->ExceptionCheck()) return;
        jmethodID Property = Env->GetMethodID(ManagerClass, "getIntProperty", "(I)I");
        if (!Property) return;
        const jint Microamps = Env->CallIntMethod(Manager, Property, CurrentNow);
        if (!Env->ExceptionCheck() && Microamps < 0 && Microamps != MIN_int32)
            Watts = FString::Printf(TEXT("%.2fW"), -double(Microamps) * Millivolts / 1.e9);
    }
#endif

    static FString Sample(double CpuPercent)
    {
        const FString Cpu = CpuPercent >= 0 ? FString::Printf(TEXT("%.0f%%"), CpuPercent) : FString(TEXT("N/A"));
        FString Watts(TEXT("N/A")), Temp(TEXT("N/A"));
#if USE_ANDROID_JNI
        Battery(Watts, Temp);
#endif
        return FString::Printf(TEXT("CPU %s | GPU %s | %s | %s"), *Cpu, *GpuLoad(), *Watts, *Temp);
    }
}
#endif

// Send one batch per second. Use wall time, never the clamped simulation step.
void ND::ReportFrames(double Now, int32 Mode, int32 Width, int32 Height, int32 RaySupport)
{
#if PLATFORM_ANDROID && USE_ANDROID_JNI
    static double Previous=0., Sent=0.;
    static float Buffer[512];
    static int32 Count=0, PreviousMode=0;
    static bool Enabled=false;
    if (!FApp::HasFocus()) Mode=0;
    if (Enabled && Mode && PreviousMode==Mode && Previous>0. && Now>Previous)
        Buffer[Count++]=float((Now-Previous)*1000.);
    Previous=Now;
    const bool Changed=PreviousMode!=Mode;
    const int32 BatchMode=PreviousMode;
    PreviousMode=Mode;
    if (Count<512 && !(Changed && Count) && Now-Sent<1.) return;
    Sent=Now;
    const int32 N=Count;
    Count=0;
    JNIEnv* Env=AndroidJavaEnv::GetJavaEnv();
    jobject Activity=AndroidJavaEnv::GetGameActivityThis();
    if (!Env || !Activity || Env->ExceptionCheck()) return;
    if (Env->PushLocalFrame(4)<0) { Env->ExceptionClear(); return; }
    ON_SCOPE_EXIT {
        if (Env->ExceptionCheck()) Env->ExceptionClear();
        Env->PopLocalFrame(nullptr);
    };
    jclass Class=Env->GetObjectClass(Activity);
    if (!Class) return;
    jmethodID Send=Env->GetMethodID(Class,"neonFrameBatch","([FIIII)Z");
    if (!Send) return;
    jfloatArray Data=N ? Env->NewFloatArray(N) : nullptr;
    if (N && !Data) return;
    if (Data) Env->SetFloatArrayRegion(Data,0,N,Buffer);
    if (!Env->ExceptionCheck())
        Enabled=Env->CallBooleanMethod(Activity,Send,Data,BatchMode,Width,Height,RaySupport)==JNI_TRUE;
#endif
}

const FString& ND::DriveTelemetry(bool bEnabled)
{
    static FString Text;
#if PLATFORM_ANDROID
    static TFuture<FString> Pending;
    static double Last = -1, PreviousCpu = -1;
    if (!bEnabled || !FApp::HasFocus())
    {
        Last = PreviousCpu = -1;
        Text.Reset();
        return Text;
    }
    const double Now = FPlatformTime::Seconds();
    const double Interval = Now - Last;
    if (Pending.IsReady())
    {
        FString Result = Pending.Consume();
        if (Last >= 0 && Interval < 2.5) Text = MoveTemp(Result);
    }
    if (Last < 0 || Interval >= 2.5) Text.Reset();
    if (!Pending.IsValid() && (Last < 0 || Interval >= 1.0))
    {
        // Process time includes every game thread. One saturated core is 100%.
        timespec Stamp{};
        const double Cpu = clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &Stamp) == 0
            ? double(Stamp.tv_sec) + Stamp.tv_nsec * 1.e-9 : -1;
        const double Percent = PreviousCpu >= 0 && Cpu >= PreviousCpu && Interval < 2.5
            ? 100.0 * (Cpu - PreviousCpu) / Interval : -1;
        Last = Now;
        PreviousCpu = Cpu;
        // Neither Binder calls nor vendor driver reads block the HUD.
        Pending = Async(EAsyncExecution::ThreadPool, [Percent] { return TelemetryDetail::Sample(Percent); });
    }
#else
    (void)bEnabled;
#endif
    return Text;
}
