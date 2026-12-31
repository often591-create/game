import math,urllib.request,gzip,collections,sys,mapbox_vector_tile as m
U='https://tiles.openfreemap.org/planet/20261227_080001_pt/%d/%d/%d.pbf'
P={'重慶解放碑':(29.557,106.577),'重慶郊區合川':(29.97,106.28),'上海外灘':(31.24,121.49),'北京':(39.908,116.397),'成都':(30.657,104.066),'蘭州':(36.06,103.83),'烏魯木齊':(43.825,87.61),'喀什':(39.47,75.99),'拉薩':(29.653,91.117),'呼和浩特':(40.84,111.75),'哈爾濱':(45.77,126.62),'河南農村':(33.9,114.6),'內蒙草原':(44.5,118.5),'青藏公路':(34.2,92.5),'台北101':(25.034,121.565),'台灣花蓮':(23.98,121.6),'台東鄉間':(22.9,121.1),'首爾':(37.566,126.978),'韓國鄉間':(36.3,128.3),'平壤':(39.02,125.75),'東京':(35.68,139.76),'北海道':(43.3,142.4),'沖繩':(26.21,127.68)}
for n,(la,lo) in P.items():
    z=14;x=int((lo+180)/360*2**z);y=int((1-math.asinh(math.tan(math.radians(la)))/math.pi)/2*2**z)
    try:
        r=urllib.request.Request(U%(z,x,y),headers={'User-Agent':'NeonDrive-dev','Accept-Encoding':'gzip'});b=urllib.request.urlopen(r,timeout=25).read();s=len(b)
        if b[:2]==b'\x1f\x8b':b=gzip.decompress(b)
        t=m.decode(b) if b else {}
        c={k:len(v['features']) for k,v in t.items()}
        cl=collections.Counter(f['properties'].get('class') for f in t.get('transportation',{}).get('features',[]))
        print(n,s//1024,'KB 房',c.get('building',0),'路',c.get('transportation',0),'水',c.get('water',0),'地',c.get('landcover',0),c.get('landuse',0),dict(cl.most_common(5)))
        if n=='重慶解放碑':
            for k in('transportation','building','transportation_name'):print('   ',k,t[k]['extent'],[f['properties'] for f in t[k]['features'] if f['properties'].get('brunnel') or k!='transportation'][:3])
    except Exception as e:print(n,'ERR',e)
