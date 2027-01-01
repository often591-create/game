# towns.sh city...: starting places, a picture of the first three, and the pack for the branch maps in /tmp/maps_new
cd /home/claude/repo; mkdir -p /tmp/maps_new /tmp/shots; K=$((1<<24|8193))
for c in "$@"; do
 /tmp/places /tmp/t_$c/city.bin /tmp/$c.tsv > Tests/Tools/towns/$c.txt 2>/tmp/$c.spots; cp Tests/Tools/towns/$c.txt /tmp/t_$c/places.txt
 for i in 2 3 4; do L=$(sed -n ${i}p Tests/Tools/towns/$c.txt); P=$(echo "$L" | awk -F'\t' '{print $3","$4","$5}'); H=$(echo "$L" | awk -F'\t' '{printf "%d",$6}')
  TOWN=/tmp/t_$c TICK=16666667 PLACE=0 PUT=$P,8 SEQ=1 EVERY=1 SKIP=16 CRUISE=8 timeout 120 /tmp/rn/host /tmp/rn/assets /tmp/shots/${c}_$i 480 218 1 $K 6:$H:0 2>&1 | grep -iE "stop|fail" ; done
 echo "$c $(/tmp/auditc /tmp/t_$c/city.bin 2>&1 | tail -2 | tr '\n' ' ' | cut -c1-240)"; python3 Tests/Tools/pack_town.py /tmp/t_$c/city.bin /tmp/$c/city-map.bin /tmp/t_$c/rail.bin /tmp/t_$c/places.txt /tmp/maps_new/$c.zip | sed "s/^/$c\t/" | tee /tmp/maps_new/$c.sum
done
python3 - "$@" <<'P'
import sys
from PIL import Image
o=Image.new('RGB',(1440,218*len(sys.argv[1:])))
for y,c in enumerate(sys.argv[1:]):
    for x,i in enumerate((2,3,4)):
        try:o.paste(Image.frombytes('RGBA',(480,218),open(f'/tmp/shots/{c}_{i}_000.final','rb').read()).convert('RGB'),(480*x,218*y))
        except Exception as e:print(c,i,e)
o.save('/tmp/shots/sheet_'+sys.argv[1]+'.png')
P
