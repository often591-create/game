# Turns open map data into Preview/assets/yuzhong.bin, the real city.
#   python3 real_city.py <folder with Overture parquet files and dem.tif> <out.bin> [city]
# Roads, buildings, water: Overture Maps, (c) OpenStreetMap contributors, ODbL.
# Terrain: Copernicus DEM GLO-30, (c) DLR/Airbus, provided by the EU and ESA.
import sys,struct,hashlib,collections,numpy as np,shapely,tifffile,mapbox_earcut as earcut
import pyarrow.parquet as pq,scipy.ndimage as nd,scipy.sparse as sp,scipy.sparse.linalg as sl
from shapely import STRtree,affinity
import shapely.ops
src,out=sys.argv[1],sys.argv[2]
from cities import CITIES
C=C_=CITIES[sys.argv[3] if len(sys.argv)>3 else 'chongqing'];LON,LAT=C['at'];X0,X1,Z0,Z1=C['box'];LOW=C.get('low',False);TOWERS=C.get('towers',[]);BARE=C.get('bare');DUNES=C.get('dunes',0)
KX,KZ=111320*np.cos(np.radians(LAT)),110860;WEST,NORTH=int(np.floor(LON)),int(np.floor(LAT))+1 # The square degree of dem.tif.
CELL=5
def P(n): # Row by row, and only what is asked for: a big city has a million rows.
    f=pq.ParquetFile(f'{src}/{n}.parquet');keep=[c for c in COLUMNS[n] if c in f.schema_arrow.names]
    for b in f.iter_batches(4096,columns=keep):yield from b.to_pylist()
COLUMNS={'segment':['id','geometry','subtype','class','access_restrictions','road_flags','level_rules','connectors','names'],'water':['geometry','subtype','class'],'land_use':['geometry','subtype','class'],
 'land_cover':['geometry','subtype'],'building':['id','geometry','names','height','num_floors','min_height','has_parts','is_underground'],'building_part':['id','geometry','names','height','num_floors','min_height']}
def local(g):return shapely.transform(shapely.from_wkb(g),lambda c:np.stack([(c[:,0]-LON)*KX,(c[:,1]-LAT)*KZ],1))
box=shapely.box(X0,Z0,X1,Z1)
def rnd(k):return int(hashlib.md5(str(k).encode()).hexdigest()[:8],16)/2**32
# --- ground: the satellite saw roofs, so take what lies between them
d=tifffile.TiffFile(f'{src}/dem.tif').pages[0].asarray()
nx,nz=int((X1-X0)/CELL)+1,int((Z1-Z0)/CELL)+1
gx,gz=X0+np.arange(nx)*CELL,Z0+np.arange(nz)*CELL
pad=12;r1=int((NORTH-(LAT+Z1/KZ))*3600)-pad;r2=int((NORTH-(LAT+Z0/KZ))*3600)+pad;c1=int((LON+X0/KX-WEST)*3600)-pad;c2=int((LON+X1/KX-WEST)*3600)+pad
raw=d[r1:r2,c1:c2].astype(float)
low=nd.grey_opening(nd.median_filter(raw,3),size=(6,6));low=nd.gaussian_filter(low,1.1)
if BARE:low=nd.gaussian_filter(nd.median_filter(raw,3),.7) # Ridges and dunes are not roofs.
R,C=(NORTH-(LAT+gz/KZ))*3600-r1-.5,(LON+gx/KX-WEST)*3600-c1-.5
H=nd.map_coordinates(low,np.meshgrid(R,C,indexing='ij'),order=3 if BARE else 1)
water=shapely.union_all([shapely.make_valid(local(w['geometry'])) for w in P('water') if w['subtype'] in('river','lake','water','reservoir','ocean','canal') or w['class'] in('river','lake')])
water=shapely.intersection(shapely.union_all([g for g in getattr(water,'geoms',[water]) if g.geom_type=='Polygon' and g.area>20000]),box)
def raster(poly):
    import cv2
    m=np.zeros((nz,nx),np.uint8)
    for g in getattr(poly,'geoms',[poly]):
        if g.geom_type!='Polygon':continue
        f=lambda r:np.round((np.array(r.coords)[:,:2]-[X0,Z0])/CELL*16).astype(np.int32)
        cv2.fillPoly(m,[f(g.exterior)]+[f(r) for r in g.interiors],1,shift=4)
    return m.astype(bool)
wet=raster(water)
if BARE=='dry':wet[:]=False # No water in sight, or ponds only.
LEVEL=float(np.percentile(H[wet],30)) if wet.any() else float(H.min())-6;print('water level',LEVEL,'highest',H.max()-LEVEL)
wet&=H<LEVEL+30 # A pond on a hill is not the river.
H-=LEVEL;H*=C_.get('tall',1);dist=nd.distance_transform_edt(~wet)*CELL if wet.any() else np.full(H.shape,1e4)
H=np.where(wet,-4.,np.maximum(H,np.minimum(1.2+dist*.16,7)))
H=nd.gaussian_filter(H,1.2)
def ground(x,z):return nd.map_coordinates(H,[(np.asarray(z)-Z0)/CELL,(np.asarray(x)-X0)/CELL],order=1,mode='nearest')
# --- roads: cut at connectors and wherever a flag changes, points every 8 m
KIND={'motorway':0,'trunk':0,'primary':1,'secondary':2,'tertiary':3,'unclassified':4,'residential':4,'living_street':4,'service':5}
nodes={};pts=[];edges=[]
def node(k,xy):
    if k not in nodes:nodes[k]=len(pts);pts.append(xy)
    return nodes[k]
for s in P('segment'):
    if s['subtype']!='road' or s['class'] not in KIND:continue
    if LOW and s['class']=='service' and not (s['names'] or {}).get('primary'):continue # Yards and drives: too many to keep.
    g=local(s['geometry'])
    if not g.intersects(box):continue
    L=g.length
    if L<2:continue
    acc=s['access_restrictions'] or []
    oneway=any(a['access_type']=='denied' and (a['when'] or {}).get('heading')=='backward' for a in acc)
    flags=s['road_flags'] or [];kind=KIND[s['class']];link=any('is_link' in f['values'] for f in flags)
    if any('is_under_construction' in f['values'] or 'is_indoor' in f['values'] for f in flags):continue
    has=lambda n,t:any(n in f['values'] and (not f['between'] or f['between'][0]<=t<=f['between'][1]) for f in flags)
    lev=lambda t:next((v['value'] for v in s['level_rules'] or [] if not v['between'] or v['between'][0]<=t<=v['between'][1]),0)
    cuts={0.,1.};names={}
    for c in s['connectors']:cuts.add(round(c['at'],6));names[round(c['at'],6)]=c['connector_id']
    for f in flags+(s['level_rules'] or []):
        for v in f['between'] or []:cuts.add(round(v,6))
    if BARE and L>900:cuts|={round(float(u/L),6) for u in np.arange(500,L-200,500)} # So that the edge of the map takes only the end of a long road.
    cuts=sorted(cuts);w=[14,13,11,8.6,7,5.2][kind]
    if oneway:w=[11,10.4,7.6,6.4,5.2,4.4][kind]
    if link:w=6.2 if oneway else 8
    name=(s['names'] or {}).get('primary') or ''
    for a,b in zip(cuts,cuts[1:]):
        if (b-a)*L<.6:
            # Too short to be a road: weld its two ends.
            pa=np.array(g.interpolate(a*L).coords[0]);ka,kb=names.get(a,(s['id'],a)),names.get(b,(s['id'],b))
            if ka in nodes and kb not in nodes:nodes[kb]=nodes[ka]
            elif kb in nodes and ka not in nodes:nodes[ka]=nodes[kb]
            elif ka not in nodes:nodes[ka]=nodes[kb]=node(ka,pa)
            continue
        t=(a+b)/2;br,tu=has('is_bridge',t),has('is_tunnel',t)
        part=shapely.ops.substring(g,a*L,b*L) if hasattr(shapely,'ops') else None
        c=np.array(part.coords);seg=np.hypot(*np.diff(c,axis=0).T);u=np.r_[0,np.cumsum(seg)]
        n=max(1,int(np.ceil(u[-1]/8)));q=np.linspace(0,u[-1],n+1);c=np.stack([np.interp(q,u,c[:,0]),np.interp(q,u,c[:,1])],1)
        i0,i1=node(names.get(a,(s['id'],a)),c[0]),node(names.get(b,(s['id'],b)),c[-1])
        mid=[]
        for m in c[1:-1]:mid.append(len(pts));pts.append(m)
        edges.append(dict(ids=[i0]+mid+[i1],w=w,kind=kind,one=oneway,br=br,tu=tu,lev=lev(t),name=name,link=link))
pts=np.array(pts);print('edges',len(edges),'points',len(pts))
inside=(pts[:,0]>X0+40)&(pts[:,0]<X1-40)&(pts[:,1]>Z0+40)&(pts[:,1]<Z1-40)
edges=[e for e in edges if inside[e['ids']].all()]
# Keep the largest connected net, so every road leads somewhere.
par=list(range(len(pts)))
def find(i):
    while par[i]!=i:par[i]=par[par[i]];i=par[i]
    return i
for e in edges:
    for a,b in zip(e['ids'],e['ids'][1:]):par[find(a)]=find(b)
size=collections.Counter()
for e in edges:size[find(e['ids'][0])]+=len(e['ids'])
print('nets',size.most_common(4));best=size.most_common(1)[0][0];edges=[e for e in edges if find(e['ids'][0])==best or BARE and size[find(e['ids'][0])]>90]
use=sorted({i for e in edges for i in e['ids']});re={v:k for k,v in enumerate(use)};pts=pts[use]
for e in edges:e['ids']=[re[i] for i in e['ids']]
N=len(pts);G=ground(pts[:,0],pts[:,1])
# --- heights: follow the ground, keep slopes smooth, pass over what is below
free=np.ones(N,bool);wide=np.zeros(N);lv=np.full(N,-99);deg=collections.Counter()
for e in edges:
    deg[e['ids'][0]]+=1;deg[e['ids'][-1]]+=1
    for i in e['ids']:
        wide[i]=max(wide[i],e['w'])
    if not(e['br'] or e['tu']):
        for i in e['ids']:free[i]=False
I=[];J=[];V=[];B=[];rows=0
def eq(cs,b,w):
    global rows
    for j,v in cs:I.append(rows);J.append(j);V.append(v*w)
    B.append(b*w);rows+=1
overwater=wet[np.clip(np.round((pts[:,1]-Z0)/CELL).astype(int),0,nz-1),np.clip(np.round((pts[:,0]-X0)/CELL).astype(int),0,nx-1)]
for i in range(N):
    if not free[i]:eq([(i,1)],max(G[i],3.),.55)
    else:eq([(i,1)],G[i],.35 if deg[i]==1 else .004)
for e in edges:
    q=e['ids']
    for a,b in zip(q,q[1:]):
        l=max(1.,np.hypot(*(pts[a]-pts[b])));eq([(a,1),(b,-1)],0,2.2/l**.5*(.62 if not e['br'] else .8))
    for a,b,c in zip(q,q[1:],q[2:]):eq([(a,1),(b,-2),(c,1)],0,5)
# Smooth through junctions too, for the pair that runs straightest on.
ends=collections.defaultdict(list)
for e in edges:
    q=e['ids'];ends[q[0]].append(q[1]);ends[q[-1]].append(q[-2])
for n,o in ends.items():
    for a in range(len(o)):
        for b in range(a):
            u,v=pts[o[a]]-pts[n],pts[o[b]]-pts[n];lu,lvv=np.hypot(*u)+.1,np.hypot(*v)+.1
            if u@v/(lu*lvv)<-.8:eq([(o[a],1/lu),(n,-1/lu-1/lvv),(o[b],1/lvv)],0,22)
# Where roads of different level lie over each other.
seg=[(e,a,b) for e in edges for a,b in zip(e['ids'],e['ids'][1:])]
lines=shapely.linestrings(np.array([[pts[a],pts[b]] for _,a,b in seg]))
tree=STRtree(lines);wd=np.array([e['w'] for e,_,_ in seg])
A,Bb=tree.query(shapely.buffer(lines,wd/2+1.0,cap_style='flat'),predicate='intersects')
over={}
def twins(ea,eb): # The two halves of one bridge, whatever level the map gives them.
    a,b=ea[0],eb[0]
    if not(a['br'] and b['br'] and a['name'] and a['name']==b['name']):return False
    v=pts[ea[2]]-pts[ea[1]];w=pts[eb[2]]-pts[eb[1]];return abs(v@w)>.96*np.hypot(*v)*np.hypot(*w)
# How far it is by road from one stretch to another. Two that part at a fork are
# one surface until they are clear of each other; two that lie over each other
# with no way between them nearby are two decks.
net=collections.defaultdict(list)
for _,p_,q_ in seg:
    l=float(np.hypot(*(pts[p_]-pts[q_])));net[p_].append((q_,l));net[q_].append((p_,l))
reach_={}
def reach(i,most=130.):
    if i not in reach_:
        import heapq as hq
        o={i:(0.,i)};h=[(0.,i)]
        while h:
            d,k=hq.heappop(h)
            if d>o[k][0]:continue
            for j,l in net[k]:
                if d+l<most and d+l<o.get(j,(1e9,0))[0]:o[j]=(d+l,k);hq.heappush(h,(d+l,j))
        reach_[i]=o
    return reach_[i]
def apart(ea,eb):
    best=1e9
    for i in ea[1:]:
        o=reach(i)
        for k in eb[1:]:
            if k not in o or o[k][0]>=best:continue
            best=far=o[k][0];n=k;back=far<30
            # From one arm of a fork to the other the way turns round on the spot.
            # A ramp that winds up over itself never does: that is two decks.
            while n!=i and not back:
                m=o[n][1]
                if m!=i:
                    u=pts[m]-pts[n];v=pts[o[m][1]]-pts[m];back=u@v<-.4*np.hypot(*u)*np.hypot(*v)
                n=m
            if not back:best=1e8
    return best
def upon(a,b): # Where the middle of a comes to lie on b: along it, and beside it in half widths.
    m=(pts[seg[a][1]]+pts[seg[a][2]])/2;p=pts[seg[b][1]];v=pts[seg[b][2]]-p;t=(m-p)@v/max(1e-3,v@v)
    return t,np.hypot(*(m-p-t*v))/max(1e-3,wd[b]/2)
def stacked(a,b):return seg[a][0]['lev']!=seg[b][0]['lev'] and min(upon(a,b)[1] if -.2<upon(a,b)[0]<1.2 else 9,upon(b,a)[1] if -.2<upon(b,a)[0]<1.2 else 9)<.8
rank=lambda e:e['lev'] if e['lev'] else (1 if e['br'] else -1 if e['tu'] else 0)
for a,b in zip(A,Bb):
    ea,eb=seg[a],seg[b]
    if a==b or {ea[1],ea[2]}&{eb[1],eb[2]}:continue
    ra,rb=rank(ea[0]),rank(eb[0])
    if ra<=rb or twins(ea,eb) and not stacked(a,b):continue
    # Neighbours a few metres from their fork are still one road.
    if shapely.distance(lines[a],lines[b])>(wd[a]+wd[b])/2-.6:continue
    if apart(ea,eb)<120:continue
    over[(a,b)]=1
# Carriageways side by side on one level share their height where they touch.
tied=0;one=0;ties=[];lap=[]
mid=shapely.points(np.array([(pts[p_]+pts[q_])/2 for _,p_,q_ in seg]))
for a,b in zip(*tree.query(shapely.buffer(mid,8.),predicate='intersects')):
    ea,eb=seg[a],seg[b]
    if a==b or ea[0] is eb[0] or {ea[1],ea[2]}&{eb[1],eb[2]}:continue
    t,o_=upon(a,b)
    if not(-.05<=t<=1.05 and o_<=1.15):continue
    near_=apart(ea,eb)<120;lap.append((a,b,t,near_))
    if near_:eq([(ea[1],.5),(ea[2],.5),(eb[1],t-1),(eb[2],-t)],0,4);one+=1
print('one surface at forks',one)
A2,B2=tree.query(shapely.buffer(lines,wd/2+7.,cap_style='flat'),predicate='intersects')
for a,b in zip(A2,B2):
    ea,eb=seg[a],seg[b]
    if a==b or {ea[1],ea[2]}&{eb[1],eb[2]} or rank(ea[0])!=rank(eb[0]) and (not twins(ea,eb) or stacked(a,b)):continue
    m=(pts[eb[1]]+pts[eb[2]])/2;v=pts[ea[2]]-pts[ea[1]];t=(m-pts[ea[1]])@v/max(1e-3,v@v)
    if t<-.05 or t>1.05 or np.hypot(*(m-pts[ea[1]]-t*v))>(wd[a]+wd[b])/2+(3. if twins(ea,eb) else .3):continue
    t=min(1,max(0,t));ties.append((id(ea[0]),id(eb[0]),[(ea[1],1-t),(ea[2],t),(eb[1],-.5),(eb[2],-.5)]));tied+=1
print('tied',tied)
fork=set(n for n,k in deg.items() if k>=3)
def near_fork(i,r):return any(np.hypot(*(pts[i]-pts[f]))<r for f in list(fork)[:0])
# How far along the tunnel the way out is. Past the ramp there has to be earth
# enough above the ceiling, or the street up there would fall in.
import heapq
low_=np.zeros(N,bool);high_=np.zeros(N,bool);along=collections.defaultdict(list)
for e in edges:
    for i in e['ids']:(low_ if e['tu'] else high_)[i]=True
    if e['tu']:
        for a,b in zip(e['ids'],e['ids'][1:]):l=float(np.hypot(*(pts[a]-pts[b])));along[a].append((b,l));along[b].append((a,l))
mouths=[i for i in range(N) if low_[i] and (high_[i] or len(along[i])==1)];way=np.full(N,1e9);heap=[(0.,i) for i in mouths]
for i in mouths:way[i]=0
while heap:
    d_,i=heapq.heappop(heap)
    if d_>way[i]:continue
    for j,l in along[i]:
        if d_+l<way[j]:way[j]=d_+l;heapq.heappush(heap,(d_+l,j))
cover_=np.where(low_&~high_,np.minimum(7.2,.085*np.minimum(way,1e6)),0)
la,lb=np.array([[seg[q[0]][1],seg[q[0]][2],seg[q[1]][1],seg[q[1]][2]] for q in lap]).reshape(-1,4),np.array([q[2] for q in lap]);split={};stick={}
base=(list(I),list(J),list(V),list(B),rows);y=None;active={}
for it in range(22):
    I,J,V,B,rows=list(base[0]),list(base[1]),list(base[2]),list(base[3]),base[4]
    for (a,b),(need,w) in active.items():
        eq([(seg[a][1],.5),(seg[a][2],.5),(seg[b][1],-.5),(seg[b][2],-.5)],need,w)
    for i,w in list(active_w.items()) if it else []:eq([(i,1)],i_need[i],w)
    for i,j,cs in ties:
        if (i,j) not in split and (j,i) not in split:eq(cs,0,5)
    for k_,w in stick.items():a,b,t,_=lap[k_];eq([(seg[a][1],.5),(seg[a][2],.5),(seg[b][1],t-1),(seg[b][2],-t)],0,w)
    for k_,(up,w) in list(push.items()) if it else []:a,b,t,_=lap[k_];eq([(seg[a][1],.5),(seg[a][2],.5),(seg[b][1],t-1),(seg[b][2],-t)],up*5.8,w)
    for k_,(b_,w) in list(gentle.items()) if it else []:eq([(pa[k_],1),(pb[k_],-1)],b_,w)
    M=sp.csr_matrix((V,(I,J)),shape=(rows,N));y=sl.spsolve((M.T@M).tocsc(),M.T@np.array(B))
    if not it:active_w={};i_need={}
    bad=0
    for (a,b) in over:
        gap=(y[seg[a][1]]+y[seg[a][2]]-y[seg[b][1]]-y[seg[b][2]])/2
        cross=shapely.intersects(lines[a],lines[b])
        need=6.2 if cross else 5.8
        if gap<need-.25:bad+=1;active[(a,b)]=(need+.3,min(6.,active.get((a,b),(0,.45))[1]*1.5))
    for e in edges:
        for i in e['ids']:
            if e['br'] and overwater[i] and y[i]<13:active_w[i]=min(3,active_w.get(i,.2)*1.5);i_need[i]=15
            if e['br'] and not overwater[i] and y[i]<G[i]-.4 and not e['lev']<0:active_w[i]=min(2,active_w.get(i,.2)*1.5);i_need[i]=G[i]+.8
            if e['tu'] and not high_[i] and y[i]>G[i]-cover_[i]+.3:active_w[i]=min(2,active_w.get(i,.1)*1.5);i_need[i]=G[i]-cover_[i]-.3
    # What still cuts through one another: one surface near a fork, two decks elsewhere.
    if not it:push={};gentle={};pa=np.array([q[1] for q in seg]);pb=np.array([q[2] for q in seg]);pl=np.maximum(1,np.hypot(*(pts[pa]-pts[pb]).T))
    # No street is a wall: past 38 in a hundred it gives way.
    if it>=3:
        rise=(y[pa]-y[pb])/pl
        for k_ in np.nonzero(abs(rise)>.38)[0]:gentle[k_]=(np.sign(rise[k_])*.33*pl[k_],min(12,gentle.get(k_,(0,.4))[1]*1.6))
    cutting=0
    if len(lap):
        dy=(y[la[:,0]]+y[la[:,1]])/2-(1-lb)*y[la[:,2]]-lb*y[la[:,3]];hit=np.nonzero((abs(dy)>.8)&(abs(dy)<4.4))[0];cutting=int(((abs(dy)>.9)&(abs(dy)<3.6)).sum())
        if it>=4:
            vote=collections.Counter()
            for k_ in hit:
                a,b,t,near_=lap[k_]
                if near_:stick[k_]=min(30,stick.get(k_,3)*1.6)
                else:
                    ea,eb=seg[a][0],seg[b][0];i,j=id(ea),id(eb);g=(min(i,j),max(i,j));o_=rank(ea)-rank(eb)
                    vote[g]+=(1 if i<j else -1)*(np.sign(o_)*100 if o_ else dy[k_])
            for g,v in vote.items():
                if g not in split:split[g]=1 if v>0 else -1
            for k_ in range(len(lap)):
                a,b,t,near_=lap[k_];i,j=id(seg[a][0]),id(seg[b][0]);g=(min(i,j),max(i,j))
                if near_ or g not in split:continue
                up=split[g]*(1 if i<j else -1)
                if up*dy[k_]<5.:push[k_]=(up,min(12.,push.get(k_,(0,.6))[1]*1.5))
    print('cutting',cutting,'pushed',len(push),'stuck',len(stick))
    print('pass',it,'too low',bad,'of',len(over))
    if bad<len(over)*.001 and cutting<12 and it>5:break
slope=np.array([abs(y[a]-y[b])/max(1,np.hypot(*(pts[a]-pts[b]))) for _,a,b in seg]);print('slope pct 50/95/99/max',np.round(100*np.percentile(slope,[50,95,99,100]),1))
gd=~free;print('ground road vs terrain: 50/95/max',np.round(np.percentile(abs(y-G)[gd],[50,95,100]),1))
# --- the ground meets the roads that run on it
# Open to the sky is only what hangs together with a mouth and is shallow.
open_=np.zeros(N,bool);todo=[i for i in mouths if G[i]-y[i]<5.5]
for i in todo:open_[i]=True
while todo:
    i=todo.pop()
    for j,_ in along[i]:
        if not open_[j] and G[j]-y[j]<5.5 and way[j]<160:open_[j]=True;todo.append(j)
print('tunnel points',(low_&~high_).sum(),'open',(open_&~high_).sum(),'closed but shallow',(low_&~high_&~open_&(G-y<5.5)).sum())
T=np.zeros_like(H);near=np.full(H.shape,1e9);street=None
for e,a,b in sorted(seg,key=lambda s:s[0]['tu']):
    if e['tu'] and street is None:street=near.copy()
    if True:
        if e['br'] and not(abs(y[a]-G[a])<1.2 and abs(y[b]-G[b])<1.2):continue
        if e['tu']:
            # Only the cutting before the portal is open to the sky.
            if not(open_[a] and open_[b]):continue
        p,q=pts[a],pts[b];r=e['w']/2+14
        i0,i1=max(0,int((min(p[0],q[0])-r-X0)/CELL)),min(nx,int((max(p[0],q[0])+r-X0)/CELL)+2)
        j0,j1=max(0,int((min(p[1],q[1])-r-Z0)/CELL)),min(nz,int((max(p[1],q[1])+r-Z0)/CELL)+2)
        xx,zz=np.meshgrid(gx[i0:i1],gz[j0:j1]);v=q-p;l=max(1e-3,v@v);t=np.clip(((xx-p[0])*v[0]+(zz-p[1])*v[1])/l,0,1)
        dd=np.hypot(xx-p[0]-t*v[0],zz-p[1]-t*v[1])-e['w']/2;h=y[a]+t*(y[b]-y[a])
        s=near[j0:j1,i0:i1];m=dd<s
        if e['tu']:m&=street[j0:j1,i0:i1]>1.5 # Where a street runs, the ground is the street's.
        s[m]=dd[m];T[j0:j1,i0:i1][m]=h[m]
k=np.clip((near-4.5)/9,0,1);k=k*k*(3-2*k);H2=np.where(near<13.5,(T-(.12 if H.max()<630 else .28))*(1-k)+H*k,H);H2[wet&(near>4)]=-4
m=abs(H2-H);w_=np.unravel_index(m.argmax(),m.shape);print('most moved at',gx[w_[1]],gz[w_[0]],H[w_],H2[w_]);print('terrain moved by up to',np.round(m.max(),1),'pct 99.9',np.round(np.percentile(m,99.9),1));H=H2
# A closed tunnel keeps its lid, also where the slope of a street beside it dips.
if street is None:street=near.copy()
lid=np.full(H.shape,-1e9);lids=0
for e,a,b in seg:
    if not e['tu'] or open_[a] and open_[b]:continue
    p,q=pts[a],pts[b];r=e['w']/2+4.5
    i0,i1=max(0,int((min(p[0],q[0])-r-X0)/CELL)),min(nx,int((max(p[0],q[0])+r-X0)/CELL)+2)
    j0,j1=max(0,int((min(p[1],q[1])-r-Z0)/CELL)),min(nz,int((max(p[1],q[1])+r-Z0)/CELL)+2)
    xx,zz=np.meshgrid(gx[i0:i1],gz[j0:j1]);v=q-p;l=max(1e-3,v@v);t=np.clip(((xx-p[0])*v[0]+(zz-p[1])*v[1])/l,0,1)
    m=np.hypot(xx-p[0]-t*v[0],zz-p[1]-t*v[1])<r;s=lid[j0:j1,i0:i1];s[m]=np.maximum(s[m],(y[a]+t*(y[b]-y[a]))[m]+4.7)
m=(lid>H)&(street>2)&(near>2)&~wet;print('lids raised',m.sum(),'by up to',np.round((lid-H)[m].max() if m.any() else 0,1));H[m]=lid[m]
# Hongyadong hangs on the cliff: the hill starts behind its rear wall.
for x in P('building'):
    if (x['names'] or {}).get('primary')!='洪崖洞':continue
    q=shapely.buffer(local(x['geometry']),5);xx,zz=np.meshgrid(gx,gz);m=shapely.contains_xy(q,xx,zz)&(near>3)
    print('cliff cells',m.sum(),'from',H[m].min(),H[m].max());H[m]=np.minimum(H[m],H[m].min()+.5)
if DUNES:
    # The satellite sees hills of sand, not their crests. Barchans of 70 to 200 m, away from streets.
    bare_=[g for x in P('land_cover') if x['subtype']=='barren' for g in [shapely.intersection(shapely.make_valid(local(x['geometry'])),box)] if not g.is_empty]
    sand=raster(shapely.union_all(bare_)) if bare_ else ~wet
    rng=np.random.default_rng(4);xx,zz=np.meshgrid(gx,gz)
    def field(s):
        g=rng.random((int((Z1-Z0)/s)+4,int((X1-X0)/s)+4));return nd.map_coordinates(g,[(zz-Z0)/s+1,(xx-X0)/s+1],order=3)
    bend=field(420)*260;u=(xx*.82+zz*.57)+bend;out_=0
    for wl,am in((205,1.),(88,.42)):
        t=((u*(205/wl)+field(300)*140)/205)%1;ridge=np.where(t<.68,(t/.68)**1.35,((1-t)/.32)**1.1);out_=out_+am*(wl/205)*ridge*(.35+.9*field(520))
    far=np.clip((near-22)/70,0,1);far=far*far*(3-2*far);inland=nd.gaussian_filter(sand.astype(float),14)
    m1=nd.uniform_filter(H,41);rough_=np.sqrt(np.maximum(0,nd.uniform_filter(H*H,41)-m1*m1));inland*=np.clip((nd.gaussian_filter(rough_,12)-2.2)/2.5,0,1) # The plain with its fields stays flat.
    add_=DUNES*out_*far*inland;H=H+nd.gaussian_filter(add_,.8);print('dunes up to',add_.max())
# --- buildings
flats=[shapely.buffer(shapely.linestrings(pts[e['ids']]),e['w']/2+1.6,cap_style='flat',quad_segs=2) for e in edges if not e['br'] and not e['tu']]
ftree=STRtree(flats)
deck=[(shapely.buffer(shapely.linestrings(pts[[a,b]]),e['w']/2+1.2,cap_style='flat'),min(y[a],y[b]),e['br']) for e,a,b in seg if (e['br'] or e['tu'])]
dtree=STRtree([q[0] for q in deck]);bl=[];parts=collections.defaultdict(list)
rows_=P('building');bp=list(P('building_part'))
ptree=STRtree([local(p['geometry']) for p in bp])
# Landmarks: height above the lower street, and a style for the painter.
MARKS={'洪崖洞':(66,1),'重庆市人民大礼堂':(21,2),'人民大礼堂':(56,2),'重庆国泰艺术中心':(38,3),'重庆来福士广场':(34,4),'重庆大剧院':(58,4),'抗战胜利纪功碑暨人民解放纪念碑':(27.5,5),'水晶连廊':(276.5,6)}
def add(g,h,key,known,fl,style=0,foot=0):
    if g.is_empty:return
    for q in getattr(g,'geoms',[g]):
        if q.geom_type!='Polygon':continue
        q=shapely.simplify(q,.9);
        if q.geom_type!='Polygon' or q.area<22:continue
        q=shapely.Polygon(q.exterior)
        c=np.array(q.exterior.coords)[:-1];
        if len(c)<3:continue
        if shapely.is_ccw(q.exterior):c=c[::-1]
        gy=ground(c[:,0],c[:,1]);b=float(gy.min())-1.0;front=float(gy.max());hh=h
        for i in [] if style else dtree.query(q,predicate='intersects'):
            if q.intersection(deck[i][0]).area<3:continue
            yy=deck[i][1]
            if deck[i][2]:
                if yy>front+3.5:hh=min(hh,yy-1.6-float(gy.mean()))
                else:return
            elif yy+6>b:return
        if hh<2.6:continue
        top=float(gy.mean())+hh
        if style==1:top=b+1+h
        if foot:b=float(gy.mean())+foot
        bl.append((c,b,top,front,rnd(key),known,q.area,style))
# Towers of their own make take the place of what the map has there.
def under(g,h):return any(np.hypot(g.centroid.x-t[0],g.centroid.y-t[1])<t[2] and (t[6] is None or (h or 0)>t[6]) for t in TOWERS)
for x_,z_,r_,half,high,mark,_,*turn in TOWERS: # half: one number, or east and north; turn: degrees against the clock.
    hx,hz=half if isinstance(half,tuple) else (half,half);q=shapely.box(x_-hx,z_-hz,x_+hx,z_+hz)
    add(affinity.rotate(q,turn[0],origin=(x_,z_)) if turn else q,high,mark,True,0,mark)
small=collections.defaultdict(list) # Where low houses stand wall to wall, those of one plot are drawn as one.
for x in rows_:
    g=shapely.make_valid(local(x['geometry']))
    if not g.intersects(box) or not box.contains(g.centroid) or x['is_underground']:continue
    if x['has_parts'] and (x['names'] or {}).get('primary') not in MARKS and len(ptree.query(g,predicate='intersects')):continue
    near_=ftree.query(g,predicate='intersects')
    if len(near_) and '纪功碑' not in ((x['names'] or {}).get('primary') or ''):g=g.difference(shapely.union_all([flats[i] for i in near_]))
    if g.is_empty or g.intersects(water) and g.intersection(water).area>.5*g.area:continue
    a=g.area;c=g.centroid;k=x['id'];h=x['height'];known=h is not None
    if under(g,h):continue
    nm=(x['names'] or {}).get('primary') or '';style=0
    if nm in MARKS:h,style=MARKS[nm];known=True
    elif h and nm[:1]=='T' and nm.endswith('塔楼'):style=7 # The sails of Raffles City.
    if h is None and x['num_floors']:h=x['num_floors']*3.15+1.5;known=True
    if LOW and not style and g.area<LOW and (h or 0)<13:small[int(c.x//24),int(c.y//24)].append((g,h,k));continue
    if h is None:
        core=np.hypot(c.x,c.y);u=rnd(k+'h');mbr=shapely.minimum_rotated_rectangle(g).area;fat=a/max(1,mbr)
        if a<130:h=6+u*13
        elif a<260:h=12+u*22+(22 if u>.82 else 0)
        elif a<1500:h=(24+70*u**1.3) if core<1300 else (18+62*u**1.6)
        elif a<5000:h=16+34*u if core<1300 else 10+20*u
        else:h=9+12*u
        if C_.get('village'):h=5.5+3.2*int(u*2.2)+(6 if a>900 else 0)
    add(g,h,k,known,x['num_floors'],style,(x['min_height'] or (250 if style==6 else 0)))
for plot in small.values():
    # Neighbours within a step of each other; the wall of the joint house is simple.
    j=shapely.buffer(shapely.union_all([shapely.buffer(g,.9,join_style='mitre') for g,_,_ in plot]),-.9,join_style='mitre')
    for q in getattr(j,'geoms',[j]):
        if q.geom_type!='Polygon' or q.area<30:continue
        inside_=[(h,k) for g,h,k in plot if q.contains(g.centroid)];hs=sorted(h for h,_ in inside_ if h);k=inside_[0][1] if inside_ else plot[0][2]
        add(shapely.simplify(q,1.4),hs[len(hs)//2] if hs else 5.8+3.1*int(rnd(k+'h')*2.4),k,bool(hs),0)
small.clear()
for x in bp:
    g=shapely.make_valid(local(x['geometry']))
    nm=(x['names'] or {}).get('primary') or '';m=MARKS.get(nm,(0,0))
    if box.contains(g.centroid) and not under(g,x['height']):add(g,m[0] or x['height'] or (x['num_floors'] or 6)*3.2,x['id'],True,0,m[1])
# A street through a building gets its passage.
def cut(b):
    q=shapely.Polygon(b[0]);hit=[]
    for i in tree.query(q,predicate='intersects'):
        e,p,r=seg[i];yy=(y[p]+y[r])/2
        if b[1]<yy+4.4 and b[2]>yy+.3:hit.append(shapely.buffer(lines[i],e['w']/2+1.2,cap_style='square'))
    if not hit:return [b]
    g=q.difference(shapely.union_all(hit));o=[]
    for k in getattr(g,'geoms',[g]):
        if k.geom_type!='Polygon' or k.area<22:continue
        c=np.array(shapely.simplify(k,.5).exterior.coords)[:-1]
        if shapely.is_ccw(shapely.Polygon(c).exterior):c=c[::-1]
        if len(c)>=3:o.append((c,)+b[1:6]+(k.area,)+b[7:])
    return o
shapely.prepare(water);before=len(bl);bl=[k for b in bl for k in ([b] if TOWERS and b[7] else cut(b))];print('passages cut',len(bl)-before)
bl.sort(key=lambda b:-b[6]);print('buildings',len(bl),'known height',sum(b[5] for b in bl),'corners',sum(len(b[0]) for b in bl))
# --- parks
green=[]
for x in P('land_use'):
    if x['class'] in('park','grass','forest','garden','wood','recreation_ground','village_green') or x['subtype'] in('park',):
        g=shapely.intersection(shapely.make_valid(local(x['geometry'])),box)
        if not g.is_empty:green.append(g)
if C_.get('woods',TOWERS): # Woods that nobody mapped as a park, seen by satellite.
    for x in P('land_cover'):
        if x['subtype']=='forest':
            g=shapely.intersection(shapely.make_valid(local(x['geometry'])),box)
            if not g.is_empty:green.append(g)
veg=raster(shapely.union_all(green)) if green else wet*0
if C_.get('ice'):H=np.where(wet|(H<1.2),1.2,H);wet=wet*False # A frozen river carries a car.
# --- write
f=open(out,'wb');names=[];ni={}
for e in edges:
    if e['name'] not in ni:ni[e['name']]=len(names);names.append(e['name'].encode())
ne=sum(len(e['ids']) for e in edges);nc=sum(len(b[0]) for b in bl);tri=[]
for b in bl:tri.append(earcut.triangulate_float32(b[0].astype(np.float32),np.array([len(b[0])],np.uint32)).astype(np.uint16))
nt=sum(len(t) for t in tri)
STEPS,FORM=(50,1) if H.max()<630 else (10,2) if H.max()<3200 else (20/3,3) # High mountains in steps of ten or fifteen centimetres.
f.write(struct.pack('<4s11i4f',b'NDRC',FORM,nx,nz,N,len(edges),ne,len(bl),nc,nt,len(names),sum(len(n)+1 for n in names),X0,Z0,CELL,LEVEL))
f.write(np.clip(np.round(H*STEPS),-32000,32000).astype('<i2').tobytes())
surf=np.where(wet,2,np.where(veg,1,0)).astype(np.uint8);f.write(surf.tobytes())
f.write(np.stack([pts[:,0],y,pts[:,1]],1).astype('<f4').tobytes())
first=0
for e in edges:
    f.write(struct.pack('<iHBBfh2x',first,len(e['ids']),e['kind'],e['one']|e['br']<<1|e['tu']<<2|e['link']<<3,e['w'],ni[e['name']]));first+=len(e['ids'])
f.write(np.concatenate([e['ids'] for e in edges]).astype('<i4').tobytes())
fc=ft=0
# Kinds above 7 do not fit the three bits that apps up to 1.2 read: see Building in RealCity.h.
# What those draw in their place: a plain house, or the older tower most like it.
OWN=0x58524F;INSTEAD={8:2,9:3,10:6,11:6,12:3,13:3,15:3,20:2}
def seed(b):
    s=(int(b[4]*2**27)<<4|b[7]<<1|b[5])&0xffffffff
    if b[7]>7:return OWN<<9|b[7]<<4|INSTEAD.get(b[7],0)<<1|b[5]
    return s^512 if s>>9==OWN else s
for b,t in zip(bl,tri):
    f.write(struct.pack('<iiHH3fI',fc,ft,len(b[0]),len(t),b[1],b[2],b[3],seed(b)));fc+=len(b[0]);ft+=len(t)
if bl:f.write(np.concatenate([b[0] for b in bl]).astype('<f4').tobytes());f.write(np.concatenate(tri).tobytes())
f.write(b''.join(n+b'\0' for n in names));f.close()
import os;print('bytes',os.path.getsize(out))
# --- the paper map for the display: names, streets, water, parks
def ring(g):
    c=np.array(shapely.simplify(g,2.5).exterior.coords)[:-1];return np.clip(np.round(c*3),-32000,32000).astype('>i2').tobytes(),len(c)
with open(out.replace('.bin','-map.bin'),'wb') as f:
    f.write(struct.pack('>Hf4h',len(names),LEVEL,X0,X1,Z0,Z1))
    for n in names:f.write(struct.pack('>H',len(n))+n)
    for poly in(water,shapely.union_all(green) if green else shapely.Polygon()):
        gs=[g for g in getattr(poly,'geoms',[poly]) if g.geom_type=='Polygon' and g.area>400];f.write(struct.pack('>H',len(gs)))
        for g in gs:b,n=ring(g);f.write(struct.pack('>H',n)+b)
    f.write(struct.pack('>H',len(edges)))
    for e in sorted(edges,key=lambda e:(-e['kind'],e['br'])):
        c=np.array(shapely.simplify(shapely.linestrings(pts[e['ids']]),1.2).coords);f.write(struct.pack('>BBH',e['kind'],e['br']<<1|e['tu']<<2,len(c))+np.clip(np.round(c*3),-32000,32000).astype('>i2').tobytes())
print('map bytes',os.path.getsize(out.replace('.bin','-map.bin')))
