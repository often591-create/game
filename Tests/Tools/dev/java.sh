# Compiles all of the app's Java without the Android SDK of the build machine: /tmp/aa.jar lacks WorkDuration, so that is stubbed.
# bash Tests/Tools/dev/java.sh   (from the repository; prints errors, or how many classes came out)
rm -rf /tmp/jchk; mkdir -p /tmp/jchk/src /tmp/jchk/out /tmp/jchk/stub/android/os
cp Preview/src/*.java /tmp/jchk/src/; find Source -name '*.java' -exec cp {} /tmp/jchk/src/ \;
echo 'package android.os;public class WorkDuration{public void setActualTotalDurationNanos(long a){}public void setActualCpuDurationNanos(long a){}public void setActualGpuDurationNanos(long a){}public void setWorkPeriodStartTimestampNanos(long a){}}' > /tmp/jchk/stub/android/os/WorkDuration.java
sed -i 's/session.setPreferPowerEfficiency(false);//; s/.*reportActualWorkDuration(w).*/;/' /tmp/jchk/src/Boost.java
javac -nowarn -encoding UTF-8 -cp /tmp/aa.jar -d /tmp/jchk/out /tmp/jchk/src/*.java /tmp/jchk/stub/android/os/WorkDuration.java 2>&1 | grep -A2 error; find /tmp/jchk/out -name '*.class' | wc -l
