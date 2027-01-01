# Presses every button of the country map page with stand-ins for Android's classes.
set -e; cd "$(dirname "$0")/../../.."; T=/tmp/touch; rm -rf $T; mkdir -p $T/out $T/cache; cp -r Tests/Tools/dev/touch/. $T/
for f in Board Gazetteer Outline WorldPicker; do cp Preview/src/$f.java $T/tw/neondrive/; done
cd $T; javac -nowarn -encoding UTF-8 -d out $(find . -name '*.java') 2>&1 | grep -A2 error || true
java -Djava.awt.headless=true -Dcache=$T/cache -cp out tw.neondrive.N
