import math,time,urllib3,concurrent.futures as F
h=urllib3.PoolManager(maxsize=16,headers={'User-Agent':'NeonDrive-dev','Accept-Encoding':'gzip'})
def g(u):
    t=time.time();r=h.request('GET',u,preload_content=False,decode_content=False,timeout=25);n=len(r.read());r.release_conn();return n,time.time()-t,r.status
def xy(la,lo,z):return int((lo+180)/360*2**z),int((1-math.asinh(math.tan(math.radians(la)))/math.pi)/2*2**z)
for n,la,lo in(('上海',31.22,121.44),('東京',35.69,139.72),('台中',24.15,120.67),('西安',34.26,108.94),('四川山區',30.05,101.96)):
    x,y=xy(la,lo,14);V=[f'https://tiles.openfreemap.org/planet/20261227_080001_pt/14/{x+i}/{y+j}.pbf' for i in range(-3,4) for j in range(-3,4)]
    X,Y=xy(la,lo,13);T=[f'https://elevation-tiles-prod.s3.amazonaws.com/terrarium/13/{X+i}/{Y+j}.png' for i in range(-2,3) for j in range(-2,3)]
    km=40075*math.cos(math.radians(la))/2**14
    with F.ThreadPoolExecutor(12) as p:
        t=time.time();a=list(p.map(g,V));t1=time.time()-t;t=time.time();b=list(p.map(g,T));t2=time.time()-t
    row=sorted((sum(a[i*7+j][0] for j in range(7)) for i in range(7)))
    print(f'{n}: 49格 {7*km:.0f}x{7*km:.0f}km 路房 {sum(q[0] for q in a)/1e6:.1f}MB {t1:.1f}s 最慢一格 {max(q[1] for q in a):.2f}s | 地形 {sum(q[0] for q in b)/1e6:.1f}MB {t2:.1f}s | 往前一排 {row[3]/1e6:.2f}MB, 每 {km*2/.278:.0f}s 一排 @1000 | bad {sum(q[2] not in(200,204) for q in a+b)}')
