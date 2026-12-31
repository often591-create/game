# orb.sh name put scene yaw lift zoom skip script
rm -f /tmp/sq_*; C=$(( (1<<24|8192) | ${CB} )); PITCH=$5 YAW=$4 ZOOM=$6 TICK=16666667 PLACE=1 KEYS=$C SCRIPT="$8" PUT=$2 SEQ=1 EVERY=1 SKIP=$7 /tmp/rn/host /tmp/rn/assets /tmp/sq 1000 460 1 $C $3 >/tmp/sq.log 2>&1; python3 /tmp/png.py /tmp/v_$1.png 1000 460 1 $(ls /tmp/sq_*.final* | sort)
