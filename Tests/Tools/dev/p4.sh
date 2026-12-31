# town "put scene" x4
export TOWN=/tmp/t_$1 W=1000 H=460 SC="900:0:$((1<<24|8193))"; unset SWITCH; shift; n=0; f=""
[ -x /tmp/rn/host ] || exit 1
for q in "$@";do set -- $q; o=/tmp/v_$n.png; PT=$1 bash /tmp/townp.sh /tmp/rn $o - $2 40 2>/dev/null; f="$f $o"; n=$((n+1)); done; python3 /tmp/grid.py /tmp/g.png 2 $f
