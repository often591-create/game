# host put scene way: median ms per frame from time stamps of the later frames
SUNMAPS=$4 ALT=1 PITCH=2.2 TICK=${TK:-1000000} PLACE=1 KEYS=$((1<<24|8192)) SCRIPT="900:0:$((1<<24|8193))" PUT=$2 SEQ=1 EVERY=1 SKIP=${FR:-90} timeout 200 stdbuf -oL $1/host $1/assets /tmp/tq 1980 900 1 $((1<<24|8192)) $3 2>/dev/null | grep --line-buffered '^i ' | while read l;do echo "$(date +%s%N) $l";done | python3 -c "
import sys
t=[int(l.split()[0])/1e6 for l in sys.stdin];d=sorted((b-a)/10 for a,b in zip(t[3:],t[4:]))
print('$1 $2 way$4','median %.0f ms  min %.0f'%(d[len(d)//2],d[0]) if d else t)"
