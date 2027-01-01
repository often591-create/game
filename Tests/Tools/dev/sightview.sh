# name columns kind,halfW,halfD,height ...  -> /tmp/sights_cn/name.png   (BACK=1 shows faces seen from behind in green, TURN=radians)
mkdir -p /tmp/sights_cn; cd "$(dirname "$0")/../../.."
if [ ! -x /tmp/sights_cn/view ] || [ -n "$(find Preview Source/NeonDrive Tests/Tools/dev/sightview.cpp -newer /tmp/sights_cn/view -name '*.[hci]*' | head -1)" ]; then
 g++ -std=c++17 -O1 -w -ISource/NeonDrive -IPreview Tests/Tools/dev/sightview.cpp -o /tmp/sights_cn/view 2>/tmp/sights_cn/err || { grep -E error -A3 /tmp/sights_cn/err | head -40; exit 1; }
fi
n=$1; c=$2; shift 2; /tmp/sights_cn/view /tmp/sights_cn/$n.ppm $c "$@" && python3 -c "from PIL import Image;Image.open('/tmp/sights_cn/$n.ppm').save('/tmp/sights_cn/$n.png')"
