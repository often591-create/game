# Draws landmarks from a list without Vulkan: sightview_asia.sh name 'grep words for the list' [lod] [azimuth] [elevation] [columns] [cell]  -> /tmp/sa/name.png
# LIST=file with rows "name|kind|..|..|halfW,halfD,height|.." (default: sights_asia.txt). BACK=1 paints faces seen from behind green.
mkdir -p /tmp/sa; cd "$(dirname "$0")/../../.."
[ /tmp/sa/view -nt Preview/SightsAsia.h -a /tmp/sa/view -nt Preview/Landmarks.h -a /tmp/sa/view -nt Tests/Tools/dev/sightview_asia.cpp ] || g++ -std=c++17 -O1 -ISource/NeonDrive -IPreview Tests/Tools/dev/sightview_asia.cpp -o /tmp/sa/view 2>/tmp/sa/err || { grep -E "error" -A3 /tmp/sa/err | head -40; exit 1; }
grep -E "$2" "${LIST:-Tests/Tools/sights_asia.txt}" | grep -v '^#' > /tmp/sa/$1.txt
awk -F'|' '{split($5,a,",");print $2,a[1],a[2],a[3]}' /tmp/sa/$1.txt | /tmp/sa/view /tmp/sa/$1.ppm ${6:-6} ${7:-260} ${3:-0} ${4:-.55} ${5:-.28} > /tmp/sa/$1.log && paste -d' ' /tmp/sa/$1.log <(cut -d'|' -f1 /tmp/sa/$1.txt) && python3 -c "from PIL import Image;Image.open('/tmp/sa/$1.ppm').save('/tmp/sa/$1.png')"
