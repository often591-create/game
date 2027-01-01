# Looks up on openstreetmap.org where the landmarks of a list stand and how large they are.
#   python3 sights_find.py sights_cn.txt /tmp/sights        asks (one request in 1.6 s; answers are kept) and
#   writes /tmp/sights/table.inc and /tmp/sights/log.txt: every row, with what is not sure and what is left out.
# A line of the list: see its head. The size of the outline is taken from the map where it is
# near the one in the list: often the map has only the whole temple, or only a point.
import sys,os,json,time,math,hashlib,urllib.request,urllib.parse
src,out=sys.argv[1],sys.argv[2];os.makedirs(out+'/answers',exist_ok=True);ONLY=set(sys.argv[3:])
last=[0.]
def ask(words):
    p=f"{out}/answers/{hashlib.md5(words.encode()).hexdigest()[:16]}.json"
    if os.path.exists(p):return json.load(open(p,encoding='utf-8'))
    u='https://nominatim.openstreetmap.org/search?'+urllib.parse.urlencode({'format':'jsonv2','limit':8,'q':words,'countrycodes':'cn,hk,mo,tw,jp,kr','polygon_geojson':1,'extratags':1,'accept-language':'zh'})
    for go in range(5):
        time.sleep(max(0,last[0]+1.6-time.time()));last[0]=time.time()
        try:a=json.load(urllib.request.urlopen(urllib.request.Request(u,headers={'User-Agent':'landmark-lookup/1.0'}),timeout=40));break
        except (OSError,ValueError) as e:print('again',words,e,file=sys.stderr);time.sleep(10*(go+1))
    else:return []
    json.dump(a,open(p,'w',encoding='utf-8'),ensure_ascii=False);return a
def rings(g):
    return [g['coordinates'][0]] if g['type']=='Polygon' else [q[0] for q in g['coordinates']] if g['type']=='MultiPolygon' else []
# The smallest rectangle around an outline: middle, half sizes, and how its first side lies (degrees from north).
def box(ring):
    lat=sum(p[1] for p in ring)/len(ring);kx=111320*math.cos(math.radians(lat));X=[((p[0]-ring[0][0])*kx,(p[1]-ring[0][1])*110860) for p in ring];best=None
    for i in range(len(X)-1):
        dx,dz=X[i+1][0]-X[i][0],X[i+1][1]-X[i][1];l=math.hypot(dx,dz)
        if l<.5:continue
        ux,uz=dx/l,dz/l;A=[x*ux+z*uz for x,z in X];B=[-x*uz+z*ux for x,z in X];a,b=(max(A)-min(A))/2,(max(B)-min(B))/2
        if not best or a*b<best[0]-.01:
            m,n=(max(A)+min(A))/2,(max(B)+min(B))/2;best=(a*b,ring[0][0]+(m*ux-n*uz)/kx,ring[0][1]+(m*uz+n*ux)/110860,a,b,math.degrees(math.atan2(ux,uz)))
    return best
def area(ring):
    return abs(sum(a[0]*b[1]-b[0]*a[1] for a,b in zip(ring,ring[1:])))
GOOD=('building','historic','tourism','man_made','amenity','leisure','office','place_of_worship','shop','railway','barrier')
BAD=('highway','bus_stop','station','subway_entrance','platform','stop','administrative','parking','halt','tram_stop','stop_position','train_station')
def number(s):
    try:return float(str(s).split()[0].rstrip('m').split(';')[0])
    except (ValueError,IndexError):return 0
rows=[];log=[];left=[]
for line in open(src,encoding='utf-8'):
    line=line.rstrip('\n')
    if not line or line[0]=='#':continue
    name,asks,must,prov,kind,w,d,h,clear,front=line.split('|');keep='!' in h;h=h.rstrip('!');w,d,h,clear,front=map(float,(w,d,h,clear,front))
    if ONLY and name not in ONLY:continue
    found=None
    for n,words in enumerate(asks.split(';')):
        best=None
        for i,a in enumerate(ask(words)):
            if a.get('category') not in GOOD or a.get('type') in BAD or not all(q in a['display_name'] for q in must.split('+')):continue
            size=1e9
            r=rings(a['geojson'])
            if r:
                b=box(max(r,key=area))
                if b:size=max(b[3],b[4])/max(w,d)
            # An outline of about the right size first, then a point, then a whole compound.
            rank=(0 if .45<size<2.2 else 1 if not r else 2 if size<=.45 else 3 if size<6 else 4)+(0 if a['category'] in('building','historic','man_made','tourism') else .3)+i*.05
            if best is None or rank<best[0]:best=(rank,a,r)
        if best and (found is None or best[0]<found[0]-.9):found=best+(words,)
        if found and found[0]<1:break
    if not found:left.append((name,prov,'not found'));continue
    rank,a,r,words=found;note=[];lon,lat,turn=float(a['lon']),float(a['lat']),front;tags=a.get('extratags') or {}
    if r:
        b=box(max(r,key=area));bw,bd=b[3],b[4];side=b[5]
        if rank<1:
            lon,lat=b[1],b[2]
            # Four ways it may look: the one nearest to what the list says. Its width lies across that.
            best=min((abs((side+90*k-front+180)%360-180),k) for k in range(4));turn=(side+90*best[1])%360
            # Along its first side it measures bw: that is its depth if it looks that way.
            sw,sd=(bd,bw) if best[1]%2==0 else (bw,bd)
            if .6<sw/w<1.7 and .6<sd/d<1.7:w,d=sw,sd
            elif min(w,d)/max(w,d)>.9:w=d=min(max(w*.7,(bw+bd)/2),w*1.5);note.append(f'outline {sw:.0f}x{sd:.0f}, kept square')
            else:note.append(f'outline {sw:.0f}x{sd:.0f} does not fit the list')
        else:
            note.append(f'only a compound of {bw:.0f}x{bd:.0f}');
            if max(bw,bd)>max(60,2.5*clear):left.append((name,prov,f'only a compound of {2*bw:.0f} x {2*bd:.0f} m: {a["display_name"][:50]}'));continue
            lon,lat=b[1],b[2]
    else:note.append('a point')
    k=int(kind)
    if k<=20 and k!=19 or k in (26,27,28,29,36,40,44,50,55,60,102,111):w=d=(w+d)/2 # These are as deep as wide.
    t=number(tags.get('height'))
    if t and .6<t/h<1.6 and not keep:
        if abs(t/h-1)>.12:note.append(f'height {h:.0f} in the list, {t:.0f} on the map')
        h=t
    elif t:note.append(f'height {t} on the map not believed')
    rows.append((prov,name,lon,lat,k,w,d,h,turn,clear))
    log.append(f'{prov}\t{name}\t{lon:.6f},{lat:.6f}\t{k}\t{2*w:.0f}x{2*d:.0f}x{h:.0f}\t{turn:.0f}\t{a["category"]}/{a["type"]}\t{words}\t{a["display_name"][:60]}\t{"; ".join(note)}')
with open(out+'/table.inc','w',encoding='utf-8',newline='\n') as f:
    f.write('// Landmarks of China, Hong Kong and Macau: one Sight a row, see Sights.h.\n// Made by Tests/Tools/sights_find.py from sights_cn.txt. Places: (c) OpenStreetMap contributors, ODbL.\n');old=''
    for prov,name,lon,lat,k,w,d,h,turn,clear in rows:
        if prov!=old:f.write(f'// {prov}\n');old=prov
        f.write(f'{{{lon:.6f},{lat:.6f},{k},{w:.1f}f,{d:.1f}f,{h:.1f}f,{turn%360:.1f}f,{clear:.1f}f,"{name}"}},\n')
with open(out+'/log.txt','w',encoding='utf-8',newline='\n') as f:
    f.write('\n'.join(log)+'\n\nLEFT OUT\n'+'\n'.join('\t'.join(q) for q in left)+'\n')
print(len(rows),'placed,',len(left),'left out')
