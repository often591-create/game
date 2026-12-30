# Packs a finished city for the branch "maps", from which the game fetches it.
#   python3 pack_town.py <city.bin> <city-map.bin> <rail.bin> <places.txt> <out.zip>
import hashlib,sys,zipfile,os
city,paper,rail,places,out=sys.argv[1:6]
with zipfile.ZipFile(out,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
    for name,path in(('city.bin',city),('map.bin',paper),('rail.bin',rail),('places.txt',places)):
        i=zipfile.ZipInfo(name,(2026,1,1,0,0,0));i.compress_type=zipfile.ZIP_DEFLATED
        z.writestr(i,open(path,'rb').read(),compresslevel=9)
print(os.path.getsize(out),hashlib.sha256(open(out,'rb').read()).hexdigest(),sep='\t')
