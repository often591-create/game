# Rails of the real city: monorail and metro where they run in the open, and
# the cable car over the Yangtze. Reads the city made by real_city.py.
#   python3 real_rail.py <osm folder> <yuzhong.bin> <out.bin>
import sys,struct,numpy as np,pyarrow.parquet as pq,shapely,scipy.sparse as sp,scipy.sparse.linalg as sl
from shapely import STRtree
from cities import CITIES
src,city,out=sys.argv[1:4];LON,LAT=CITIES[sys.argv[4] if len(sys.argv)>4 else 'chongqing']['at'];KX,KZ=111320*np.cos(np.radians(LAT)),110860
d=open(city,'rb').read();h=struct.unpack('<4s11i4f',d[:64]);_,_,nx,nz,N,ne,ni,nb,nc,nt,nn,nt2=h[:12];X0,Z0,CELL,_=h[12:];o=64
H=np.frombuffer(d,'<i2',nx*nz,o).reshape(nz,nx)*{1:.02,2:.1,3:.15}[h[1]];o+=nx*nz*3
P=np.frombuffer(d,'<f4',N*3,o).reshape(-1,3);o+=N*12
E=[struct.unpack_from('<iHBBfh2x',d,o+16*i) for i in range(ne)];o+=16*ne;ids=np.frombuffer(d,'<i4',ni,o)
seg=[];lines=[]
for e in E:
    q=ids[e[0]:e[0]+e[1]]
    for a,b in zip(q,q[1:]):seg.append((a,b,e[4],e[3]));lines.append([P[a][[0,2]],P[b][[0,2]]])
L=shapely.linestrings(np.array(lines));tree=STRtree(L)
def ground(x,z):
    i=np.clip((np.asarray(x)-X0)/CELL,0,nx-1.001);j=np.clip((np.asarray(z)-Z0)/CELL,0,nz-1.001);a=i.astype(int);b=j.astype(int);u=i-a;v=j-b
    return (H[b,a]*(1-u)+H[b,a+1]*u)*(1-v)+(H[b+1,a]*(1-u)+H[b+1,a+1]*u)*v
box=shapely.box(X0+20,Z0+20,X0+(nx-1)*CELL-20,Z0+(nz-1)*CELL-20);rails=[]
for r in pq.read_table(f'{src}/segment.parquet').to_pylist():
    if r['subtype']!='rail' or r['class'] not in('monorail','subway'):continue
    g=shapely.from_wkb(r['geometry']);c=np.array(g.coords)[:,:2];g=shapely.linestrings(np.stack([(c[:,0]-LON)*KX,(c[:,1]-LAT)*KZ],1))
    if g.length<900:continue # Sidings and depots.
    for f in r['rail_flags'] or []:
        if 'is_bridge' not in f['values'] or 'is_under_construction' in f['values']:continue
        a,b=f['between'] or (0,1)
        t=np.arange(max(0,a*g.length-14),min(g.length,b*g.length+14)+.1,10.);q=shapely.get_coordinates(shapely.line_interpolate_point(g,t));m=shapely.contains_xy(box,q[:,0],q[:,1])
        k=0
        while k<len(q):
            if not m[k]:k+=1;continue
            e=k
            while e<len(q) and m[e]:e+=1
            if e-k>8:rails.append((r['class'],(r['names'] or {}).get('primary'),q[k:e]))
            k=e
done=[]
for kind,name,q in rails:
    n=len(q);g=ground(q[:,0],q[:,1]);low=np.where(g<-1,16.,g+(7.5 if kind=='monorail' else 6.5));fix=np.full(n,np.nan)
    for i in range(n):
        for j in tree.query(shapely.Point(q[i]).buffer(13)):
            a,b,w,fl=seg[j];D=shapely.distance(L[j],shapely.Point(q[i]));y=(P[a][1]+P[b][1])/2
            if fl&4:continue
            if D<w/2+2.2:
                v=P[b][[0,2]]-P[a][[0,2]];u=q[min(n-1,i+1)]-q[max(0,i-1)];par=abs(v@u)/(np.hypot(*v)*np.hypot(*u)+1e-6)
                # On the double deck bridges the trains run under the cars.
                if name!='2号线' and fl&2 and par>.96 and y-g[i]>13.:fix[i]=y-7.4
                elif np.isnan(fix[i]):low[i]=max(low[i],y+6.6)
    ends=[g[0]+(1 if g[0]>0 else 14),g[-1]+(1 if g[-1]>0 else 14)];need={}
    for it in range(40):
        I=[];J=[];V=[];B=[];r=0
        def eq(cs,b,w):
            for j,v in cs:I.append(len(B));J.append(j);V.append(v*w)
            B.append(b*w)
        for i in range(1,n-1):eq([(i-1,1),(i,-2),(i+1,1)],0,30)
        for i in range(n-1):eq([(i,1),(i+1,-1)],0,2)
        for i in range(n):
            if not np.isnan(fix[i]):eq([(i,1)],fix[i],1)
            else:eq([(i,1)],low[i],.02)
            if i in need:eq([(i,1)],low[i]+.2,need[i])
        M=sp.csr_matrix((V,(I,J)),shape=(len(B),n));y=sl.spsolve((M.T@M).tocsc(),M.T@np.array(B));bad=0
        for i in range(n):
            if np.isnan(fix[i]) and y[i]<low[i]-.3 and 2<i<n-3:need[i]=min(20,need.get(i,.2)*1.6);bad+=1
        if not bad:break
    # A train that climbs out through the road beside it ends its trip below.
    bad_=[]
    for i in range(n):
        for j in tree.query(shapely.Point(q[i]).buffer(9)):
            a,b,w,fl=seg[j]
            if fl&4:continue
            if shapely.distance(L[j],shapely.Point(q[i]))<w/2+.6 and abs(y[i]-(P[a][1]+P[b][1])/2)<4.2:bad_.append(i)
    lo=max([i+1 for i in bad_ if i<n*.2],default=0);hi=min([i for i in bad_ if i>n*.8],default=n)
    q,y,g=q[lo:hi],y[lo:hi],g[lo:hi]
    s=np.abs(np.diff(y))/10;print(kind,name,n*10,'m','height',y.min().round(1),y.max().round(1),'over ground',np.min(y-g).round(1),'slope max',s.max().round(3),'too low',bad,'at',q[0].round(),q[-1].round())
    done.append(({'2号线':2,'3号线':3,'6号线':6,'10号线':10}.get(name,0),np.stack([q[:,0],y,q[:,1]],1)))
with open(out,'wb') as f:
    f.write(struct.pack('<4si',b'NDRL',len(done)))
    for k,q in done:f.write(struct.pack('<ii',k,len(q))+q.astype('<f4').tobytes())
