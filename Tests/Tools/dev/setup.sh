# The helpers expect the repository in /home/claude/repo and themselves in /tmp.
set -e; here=$(cd "$(dirname "$0")" && pwd); root=$(cd "$here/../../.." && pwd)
mkdir -p /home/claude /tmp/pk /tmp/world /tmp/tb /tmp/a; [ -e /home/claude/repo ] || ln -s "$root" /home/claude/repo
cp "$here"/*.sh "$here"/*.py "$here"/*.cpp /tmp/; cp "$here"/pk/* /tmp/pk/; cp "$here"/world/* /tmp/world/
cd "$root"; I="-std=c++17 -O2 -I. -ISource/NeonDrive -IPreview"
g++ $I Tests/Tools/AuditCity.cpp -o /tmp/auditc; g++ $I Tests/Tools/ClearStreets.cpp -o /tmp/clear; cp /tmp/clear /tmp/clear2
curl -sL -o /tmp/aa.jar https://repo1.maven.org/maven2/org/robolectric/android-all/14-robolectric-10818077/android-all-14-robolectric-10818077.jar
echo ready
