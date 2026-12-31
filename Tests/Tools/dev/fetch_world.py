# Downloads what World.java would for one spot, into the same cache layout:
#   v14_X_Y.pbf (vector tile, unzipped), t12_X_Y.hgt / t9_X_Y.hgt (int16 metres, 256x256)
# python3 fetch_world.py <dir> <lon> <lat> [radius in z14 tiles]
import sys,os,math,json,gzip,io,struct,urllib.request,concurrent.futures as cf
from PIL import Image
out,lon,lat=sys.argv[1],float(sys.argv[2]),float(sys.argv[3]);R=int(sys.argv[4]) if len(sys.argv)>4 else 2
os.makedirs(out,exist_ok=True)
def get(url):
    r=urllib.request.urlopen(urllib.request.Request(url,headers={'User-Agent':'NeonDrive-test','Accept-Encoding':'gzip'}),timeout=60)
    b=r.read();return gzip.decompress(b) if r.headers.get('Content-Encoding')=='gzip' else b
base=json.loads(get('https://tiles.openfreemap.org/planet'))['tiles'][0]
def tile(z,lon,lat):
    n=2**z;s=math.radians(lat);return int((lon+180)/360*n),int((1-math.asinh(math.tan(s))/math.pi)/2*n)
def vec(x,y):
    p=f'{out}/v14_{x}_{y}.pbf'
    if not os.path.exists(p):open(p,'wb').write(get(base.format(z=14,x=x,y=y)))
    return os.path.getsize(p)
def dem(z,x,y):
    p=f'{out}/t{z}_{x}_{y}.hgt'
    if not os.path.exists(p):
        im=Image.open(io.BytesIO(get(f'https://elevation-tiles-prod.s3.amazonaws.com/terrarium/{z}/{x}/{y}.png'))).convert('RGB')
        open(p,'wb').write(b''.join(struct.pack('<h',max(-32000,min(32000,r*256+g-32768+(b>127)))) for r,g,b in im.getdata()))
x,y=tile(14,lon,lat)
with cf.ThreadPoolExecutor(12) as ex:
    sizes=list(ex.map(lambda q:vec(*q),[(x+i,y+j) for i in range(-R,R+1) for j in range(-R,R+1)]))
    need={(12,(x+i)>>2,(y+j)>>2) for i in range(-R-1,R+2) for j in range(-R-1,R+2)}
    need|={(9,(x>>5)+i,(y>>5)+j) for i in (-1,0,1) for j in (-1,0,1)}
    list(ex.map(lambda q:dem(*q),need))
print(x,y,'vector MB',sum(sizes)/1e6)
