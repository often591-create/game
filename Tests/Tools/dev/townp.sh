# city.sh host out x,z,h,v,y scene [skip]
rm -f /tmp/sq_*; F=$((1<<24|8193)); PITCH=2.2 TICK=16666667 PLACE=1 PUT=$PT KEYS=$((1<<24|8192)) SCRIPT="${SC:-900:0:$((1<<24|8192))}" SEQ=${N:-1} EVERY=${EV:-30} SKIP=${5:-14} $1/host $1/assets /tmp/sq ${W:-720} ${H:-324} 1 $((1<<24|8192)) $4 >/tmp/sq.log 2>&1; python3 /tmp/png.py $2 ${W:-720} ${H:-324} ${N:-1} $(ls /tmp/sq_*.final* | sort)
