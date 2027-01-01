# Fetches the open map data real_city.py needs: Overture Maps and Copernicus DEM.
#   python3 fetch_city.py <city from cities.py> <folder>
import os;os.environ.update(ARROW_DEFAULT_MEMORY_POOL='system',MALLOC_ARENA_MAX='1',MALLOC_TRIM_THRESHOLD_='8000000',MALLOC_MMAP_THRESHOLD_='1000000') # What is done with goes back at once.
import sys,os,io,time,urllib.request,numpy as np,tifffile
from concurrent.futures import ThreadPoolExecutor
import pyarrow as pa,pyarrow.dataset as ds,pyarrow.compute as pc,pyarrow.fs as fs,pyarrow.parquet as pq
from cities import CITIES
COLUMNS={'segment':['id','geometry','subtype','class','access_restrictions','road_flags','level_rules','connectors','names'],'water':['geometry','subtype','class'],'land_use':['geometry','subtype','class'],
 'land_cover':['geometry','subtype'],'building':['id','geometry','names','height','num_floors','min_height','has_parts','is_underground'],'building_part':['id','geometry','names','height','num_floors','min_height']} # As in real_city.py.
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
    # Only what real_city.py reads, and everything about streets and tracks for real_rail.py: sources
    # and names in all languages are most of a house's record.
    keep=[c for c in D.schema.names if c in COLUMNS.get(ty,['id','geometry']) or ty=='segment' and c in('rail_flags','width_rules')];some=pa.schema([D.schema.field(c) for c in keep])
    with pq.ParquetWriter(f'{to}/{ty}.parquet',some) as w:
        # Page by page, as a stream: one row group of seas is some gigabytes once it is unpacked.
        for g in parts:
            q=pq.ParquetFile(f.open_input_file(g.path),pre_buffer=False,buffer_size=1<<20)
            for b in q.iter_batches(batch_size=16 if ty=='water' else 256 if th=='base' else 1024,row_groups=[r.id for r in g.row_groups],columns=list(dict.fromkeys(keep+['bbox'])),use_threads=False):
                b=pa.Table.from_batches([b]).filter(near)
                if b.num_rows:w.write_table(b.select(keep).cast(some));n+=b.num_rows
            pa.default_memory_pool().release_unused()
    print(ty,n,round(time.time()-t),'s',flush=True)
