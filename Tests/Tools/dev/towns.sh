# towns.sh city...: starting places, a picture of the first three, and the pack for the branch maps in /tmp/maps_new
# LANDS: what the last number of the heart line must be (RealCity.h, settle()): land kind*100000 + snow line in metres.
LANDS='sapporo 300000
lhasa 401550'
cd /home/claude/wt-towns; mkdir -p /tmp/maps_new /tmp/shots; K=$((1<<24|8193)); HOST=${HOST:-/tmp/rn/host}
room(){ for n in $(seq 60);do [ $(awk '/MemAvailable/{print int($2/1024)}' /proc/meminfo) -gt 2600 ] && return; sleep 5; done; } # A picture takes 1.6 GB; a fetch beside it 4.
for c in "$@"; do
 /tmp/places /tmp/t_$c/city.bin /tmp/$c.tsv > Tests/Tools/towns/$c.txt 2>/tmp/$c.spots
 K5=$(awk '$1=="'$c'"{print $2}' <<<"$LANDS"); [ -n "$K5" ] && sed -i "1s/[^\t]*\$/$K5/" Tests/Tools/towns/$c.txt; cp Tests/Tools/towns/$c.txt /tmp/t_$c/places.txt
 for i in ${PICS:-2 3 4}; do L=$(sed -n ${i}p Tests/Tools/towns/$c.txt); P=$(echo "$L" | awk -F'\t' '{print $3","$4","$5}'); H=$(echo "$L" | awk -F'\t' '{printf "%d",$6}')
  rm -f /tmp/shots/${c}_${i}_000.final; for t in 1 2 3 4; do room; TOWN=/tmp/t_$c TICK=16666667 PLACE=0 PUT=$P,8 SEQ=1 EVERY=1 SKIP=16 CRUISE=8 timeout 400 choom -n 900 -- $HOST /tmp/rn/assets /tmp/shots/${c}_$i 480 218 1 $K 6:$H:0 2>&1 | grep -iE "stop|fail"; [ ${PIPESTATUS[0]} = 137 ] || break; done; done
 echo "$c $(/tmp/auditc /tmp/t_$c/city.bin 2>&1 | awk 'NF>4&&$(NF-3)+0||/another/' | tr -s ' \n' ' ' | cut -c1-240)"; python3 Tests/Tools/pack_town.py /tmp/t_$c/city.bin /tmp/$c/city-map.bin /tmp/t_$c/rail.bin /tmp/t_$c/places.txt /tmp/maps_new/$c.zip | sed "s/^/$c\t/" | tee /tmp/$c.sum # Looked at? Then: mv /tmp/$c.sum /tmp/maps_new/ - what is there gets published.
done
python3 - "$@" <<'P'
import sys,os
from PIL import Image
L=[(c,i) for c in sys.argv[1:] for i in os.environ.get('PICS','2 3 4').split()]
o=Image.new('RGB',(1440,218*((len(L)+2)//3)))
for n,(c,i) in enumerate(L):
    try:o.paste(Image.frombytes('RGBA',(480,218),open(f'/tmp/shots/{c}_{i}_000.final','rb').read()).convert('RGB'),(480*(n%3),218*(n//3)))
    except Exception as e:print(c,i,e)
o.save('/tmp/shots/sheet_'+sys.argv[1]+'.png')
P
