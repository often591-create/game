# v.sh name put scene skip [script]  -> single 1000x460
W=1000 H=460 SC="${SC:-900:0:$((1<<24|8193))}" bash /tmp/city.sh /tmp/rn /tmp/v_$1.png $2 $3 ${5:-14}
