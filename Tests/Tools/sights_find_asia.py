# Where the landmarks of Taiwan, Japan and South Korea stand, from OpenStreetMap (Nominatim), into Source/NeonDrive/SightsAsia.inc.
#   python3 sights_find_asia.py look  [cache]   asks for what the cache lacks, a request a second (half an hour for all)
#   python3 sights_find_asia.py table [cache]   writes the table, and tells what was left out and why
# The list is sights_asia.txt; corrections found by looking at the answers are in PICK, by name.
import sys,json,time,math,hashlib,urllib.request,urllib.parse,os
here=os.path.dirname(os.path.abspath(__file__));cache=sys.argv[2] if len(sys.argv)>2 else '/tmp/sa/cache';os.makedirs(cache,exist_ok=True)
def rows():
    for l in open(f'{here}/sights_asia.txt',encoding='utf-8').read().split('\n'):
        if l.startswith('#') or '|' not in l:continue
        p=[x.strip() for x in l.rstrip('\n').split('|')];lon,lat=map(float,p[3].split(','));a,b,h=map(float,p[4].split(','))
        yield dict(name=p[0],kind=int(p[1]),ask=p[2].split('/'),at=(lon,lat),size=(a,b,h),front=float(p[5]),clear=None if p[6]=='-' else float(p[6]),fixed=len(p)>7 and p[7]=='F')
def ask(words,at,quiet=False):
    lon,lat=at;f=f'{cache}/{hashlib.md5(f"{words}|{lon}|{lat}".encode()).hexdigest()}.json'
    if os.path.exists(f):return json.load(open(f,encoding='utf-8'))
    if quiet:return []
    u='https://nominatim.openstreetmap.org/search?'+urllib.parse.urlencode(dict(format='jsonv2',limit=5,q=words,viewbox=f'{lon-.12},{lat+.1},{lon+.12},{lat-.1}',bounded=1,polygon_geojson=1,extratags=1))
    for go in range(6):
        try:a=json.load(urllib.request.urlopen(urllib.request.Request(u,headers={'User-Agent':'sight-lookup/1.0'}),timeout=40));break
        except OSError as e:print('again',words,e,file=sys.stderr);time.sleep(8+8*go)
    else:raise SystemExit('no answer')
    json.dump(a,open(f,'w',encoding='utf-8'),ensure_ascii=False);time.sleep(1.05);return a
if sys.argv[1]=='look':
    for r in rows():
        for w in r['ask']:
            if ask(w,r['at']):break

def outline(a):
    """Centre (lon,lat), halves and heading of the narrowest rectangle around an answer's outline, in metres."""
    g=a.get('geojson') or {};c=g.get('coordinates');lon0,lat0=float(a['lon']),float(a['lat'])
    if g.get('type')=='Polygon':ring=c[0]
    elif g.get('type')=='MultiPolygon':ring=max((p[0] for p in c),key=lambda r:abs(sum(r[i][0]*r[i+1][1]-r[i+1][0]*r[i][1] for i in range(len(r)-1))))
    elif g.get('type')=='LineString' and len(c)>1:ring=c
    else:return None
    k=111320*math.cos(math.radians(lat0));P=[((x-lon0)*k,(y-lat0)*110860) for x,y in ring];best=None
    for (x0,y0),(x1,y1) in zip(P,P[1:]):
        l=math.hypot(x1-x0,y1-y0)
        if l<.3:continue
        u,v=(x1-x0)/l,(y1-y0)/l;a_=[x*u+y*v for x,y in P];b_=[-x*v+y*u for x,y in P];A,B=max(a_)-min(a_),max(b_)-min(b_)
        if best is None or A*B<best[0]:
            p,q=(max(a_)+min(a_))/2,(max(b_)+min(b_))/2;best=(A*B,lon0+(p*u-q*v)/k,lat0+(p*v+q*u)/110860,A/2,B/2,math.degrees(math.atan2(u,v)))
    return best and best[1:]
def turn_of(o,size,front):
    """Which side of the outline is its front: the one that looks nearest to where it should and fits the proportions."""
    lon,lat,A,B,h=o;pick=None
    for i in range(4):
        W,D=(B,A) if i%2==0 else (A,B);t=(h+90*i)%360;off=abs((t-front+180)%360-180)
        cost=off/60+3*abs(math.log(max(.1,W)/max(.1,D)/(size[0]/size[1])));pick=min(pick or (9e9,),(cost,W,D,t))
    return pick[1:]
def fits(o,size):
    a,b=sorted(o[2:4]);c,d=sorted(size[:2]);return .6<a/c<1.65 and .6<b/d<1.65
def height_of(a,h):
    try:v=float(str((a.get('extratags') or {}).get('height','')).replace('m','').strip())
    except ValueError:return h,False
    return (v,True) if .7<v/h<1.4 else (h,False)
# What looking at the answers taught: the object to take (w123: way 123), or "-why" to leave the row out.
PICK={'新北市政府':'r4202253','東寺五重塔':'w187657226','N首爾塔':'n3863007895','韓國國會議事堂':'w270596342','熊本城':'n6189670471'}
if sys.argv[1]=='table':
    out=[];left=[];report=[]
    for r in rows():
        pick=PICK.get(r['name'],'')
        if pick[:1]=='-':left.append((r['name'],pick[1:]));continue
        all_=[a for w in r['ask'] for a in ask(w,r['at'],True)]
        if pick:all_=[a for a in all_ if a['osm_type'][0]+str(a['osm_id'])==pick]
        if not all_:left.append((r['name'],'not found'));continue
        fit=next((a for a in all_ if outline(a) and fits(outline(a),r['size'])),None);a=fit or all_[0]
        o=outline(a);W,D,H=r['size'];H,tall=height_of(a,H);turn=r['front'];lon,lat=float(a['lon']),float(a['lat'])
        if fit and not r['fixed']:W,D,turn=turn_of(o,r['size'],r['front']);lon,lat=o[0],o[1];note='outline'
        elif o and (fit or max(o[2:4])<3*max(W,D)+6):turn=turn_of(o,r['size'],r['front'])[2];lon,lat=o[0],o[1];note='placed'
        else:note='LARGE' if o else 'point'
        far=math.hypot((lon-r['at'][0])*100,(lat-r['at'][1])*111)
        out.append((r,lon,lat,W,D,H,turn%360,r['clear'] or round(math.hypot(W,D)+6)))
        report.append('|'.join([r['name'],a['osm_type'][0]+str(a['osm_id']),a['type'],(a['name'] or a['display_name'])[:16],'%gx%gx%g'%r['size'],'%.0fx%.0f'%(o[2],o[3]) if o else '-',note+('+h' if tall else '')+(' FAR %.1f km'%far if far>.8 else '')]))
    lines=['// Made by Tests/Tools/sights_find_asia.py from OpenStreetMap (ODbL); change sights_asia.txt instead.']
    for r,lon,lat,W,D,H,t,c in out:lines.append(' {%.6f,%.6f,%d,%.1ff,%.1ff,%.1ff,%.1ff,%.0f.f,"%s"},'%(lon,lat,r['kind'],W,D,H,t,c,r['name']))
    open(f'{here}/../../Source/NeonDrive/SightsAsia.inc','w',encoding='utf-8',newline='\n').write('\n'.join(lines)+'\n')
    print('\n'.join(report));print(len(out),'placed');[print('LEFT OUT',*x,sep=' | ') for x in left]
