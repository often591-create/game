# Looks up where the starting places of a city are, on openstreetmap.org, for PlaceStarts.cpp.
#   python3 find_spots.py <city> > spots.tsv     (name, note, x, z in metres of the city file, hour)
import sys,json,time,math,urllib.request,urllib.parse,os
from cities import CITIES
here=os.path.dirname(os.path.abspath(__file__));city=sys.argv[1];q=CITIES[city];LON,LAT=q['at'];X0,X1,Z0,Z1=q['box'];KX=111320*math.cos(math.radians(LAT))
box=f'{LON+X0/KX},{LAT+Z1/110860},{LON+X1/KX},{LAT+Z0/110860}'
L=open(f'{here}/towns/spots/{city}.txt',encoding='utf-8').read().strip().split('\n');_,r,left=L[0].split('|');print('heart',r,left,sep='\t')
for s in L[1:]:
    name,note,ask,hour=s.split('|');a=[]
    for words in (ask,ask.split(' ')[0]):
        u='https://nominatim.openstreetmap.org/search?'+urllib.parse.urlencode(dict(format='jsonv2',limit=1,q=words,viewbox=box,bounded=1))
        for go in range(5):
            try:a=json.load(urllib.request.urlopen(urllib.request.Request(u,headers={'User-Agent':'NeonDrive-dev/1.0 (github.com/often591-create/game)'}),timeout=30));break
            except OSError:time.sleep(8)
        time.sleep(1.3)
        if a:break
    if not a:print('NOT FOUND',name,ask,file=sys.stderr);continue
    print(name,note,round((float(a[0]['lon'])-LON)*KX),round((float(a[0]['lat'])-LAT)*110860),hour,sep='\t');print(name,'=',a[0]['display_name'][:70],file=sys.stderr)
