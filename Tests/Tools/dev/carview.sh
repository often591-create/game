# out wing sweep hull bubble [speed]  -> /tmp/kp/out.png
mkdir -p /tmp/kp; cd "$(dirname "$0")/../../.."
g++ -std=c++17 -O2 -ISource/NeonDrive -IPreview Tests/Tools/dev/carview.cpp -o /tmp/kp/cv 2>/tmp/kp/err || { grep -E "error" -A3 /tmp/kp/err | head -30; exit 1; }
n=$1; shift; /tmp/kp/cv /tmp/kp/$n.ppm "$@" && python3 -c "from PIL import Image;Image.open('/tmp/kp/$n.ppm').save('/tmp/kp/$n.png')"
