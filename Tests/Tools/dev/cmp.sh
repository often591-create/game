# cmp.sh name PUT hour:weather TOWN keys pitch : old and new, one above the other
n=$1; A=$((1<<24)); mkdir -p /tmp/cm
for v in ${V:-rnold rn}; do rm -f /tmp/cm/$n-${v}_*; env CAR=0 NORAYS=1 TICK=33333333 PLACE=0 ${2:+PUT=$2} SEQ=10 SKIP=${7:-40} ${4:+TOWN=$4} PITCH=${6:-0} timeout 900 /tmp/$v/host /tmp/$v/assets /tmp/cm/$n-$v 1188 540 0 $((A|${5:-1})) 6:$3 > /tmp/cm/$n-$v.log 2>&1; done
python3 - $n <<'P'
import sys,glob
from PIL import Image
n=sys.argv[1];out=[]
for v in('rnold','rn'):
    f=sorted(glob.glob(f'/tmp/cm/{n}-{v}_*.final'))[-1];b=open(f,'rb').read();W,H=1188,540
    off=len(b)-W*H*4;out.append(Image.frombytes('RGBA',(W,H),b[off:]).convert('RGB'))
i=Image.new('RGB',(W,H*2));i.paste(out[0],(0,0));i.paste(out[1],(0,H));i.save(f'/tmp/cm/{n}.png')
P
