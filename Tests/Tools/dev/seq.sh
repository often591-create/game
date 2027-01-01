# name put n skip
K=$((1<<24|8193)); o=/tmp/probe/q_$1; rm -rf $o; mkdir -p $o
TOWN=/tmp/pack/d TICK=16666667 PLACE=0 SCRIPT="2000:0:$K" TRACE=1 CRUISE=${V:-24} PUT=$2 SEQ=$3 EVERY=1 SKIP=$4 /tmp/rn/host /tmp/rn/assets $o/f 360 164 1 $K ${SC:-6:14:0} > $o/log 2>&1
