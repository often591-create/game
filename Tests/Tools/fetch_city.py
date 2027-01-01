# Fetches the open map data real_city.py needs: Overture Maps and Copernicus DEM.
#   python3 fetch_city.py <city from cities.py> <folder>
import sys,os,io,time,urllib.request,numpy as np,tifffile
from concurrent.futures import ThreadPoolExecutor
import pyarrow as pa,pyarrow.dataset as ds,pyarrow.compute as pc,pyarrow.fs as fs,pyarrow.parquet as pq
from cities import CITIES
city,to=sys.argv[1:3];os.makedirs(to,exist_ok=True)
LON,LAT=CITIES[city]['at'];X0,X1,Z0,Z1=CITIES[city]['box'];KX,KZ=111320*np.cos(np.radians(LAT)),110860
W,E,S,N=LON+(X0-100)/KX,LON+(X1+100)/KX,LAT+(Z0-100)/KZ,LAT+(Z1+100)/KZ
f=fs.S3FileSystem(anonymous=True,region='us-west-2');RELEASE='2026-12-16.0'
# Ground: one square degree, or two side by side when the city lies on the seam.
assert np.floor(N)==np.floor(LAT) and np.floor(W)==np.floor(LON)
rows=[]
for lat in range(int(np.floor(N)),int(np.floor(S))-1,-1):
    parts=[]
    for e in range(int(np.floor(W)),int(np.floor(E))+1):
        n=f'Copernicus_DSM_COG_10_N{lat:02d}_00_E{e:03d}_00_DEM'
        parts.append(tifffile.TiffFile(io.BytesIO(urllib.request.urlopen(f'https://copernicus-dem-30m.s3.amazonaws.com/{n}/{n}.tif').read())).pages[0].asarray())
    rows.append(np.hstack(parts))
tifffile.imwrite(f'{to}/dem.tif',np.vstack(rows));print('dem',np.vstack(rows).shape,flush=True)
near=(pc.field('bbox','xmin')<E)&(pc.field('bbox','xmax')>W)&(pc.field('bbox','ymin')<N)&(pc.field('bbox','ymax')>S)
for th,ty in(('transportation','segment'),('transportation','connector'),('buildings','building'),('buildings','building_part'),('base','water'),('base','land_use'),('base','land_cover')):
    # One row group after another: a million-house city does not fit into memory at once, and the
    # scanner's own reading ahead took more than 4 GB.
    t=time.time();n=0;D=ds.dataset(f'overturemaps-us-west-2/release/{RELEASE}/theme={th}/type={ty}/',filesystem=f,format='parquet')
    with ThreadPoolExecutor(6) as pool:parts=[g for gs in pool.map(lambda q:q.split_by_row_group(near),D.get_fragments()) for g in gs]
    with pq.ParquetWriter(f'{to}/{ty}.parquet',D.schema) as w:
        for g in parts:
            for b in g.to_batches(schema=D.schema,filter=near,batch_size=8192,batch_readahead=0,use_threads=False):
                if b.num_rows:w.write_batch(b);n+=b.num_rows
            pa.default_memory_pool().release_unused()
    print(ty,n,round(time.time()-t),'s',flush=True)
