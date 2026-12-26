import numpy as np,sys,glob,os
from PIL import Image
a,b,w,h=sys.argv[1],sys.argv[2],int(sys.argv[3]),int(sys.argv[4]);t=[]
for f in sorted(glob.glob(a+'_*.final')):
    k=f[len(a)+1:-6]
    for e in ('scene','final'):
        x=np.fromfile(f'{a}_{k}.{e}',np.uint8).reshape(h,w,4).astype(int);y=np.fromfile(f'{b}_{k}.{e}',np.uint8).reshape(h,w,4).astype(int)
        d=np.abs(x-y)[:,:,:3].max(2);m=((x-y)[:,:,:3]**2).mean();sky=x[:,:,3]==246 if e=='scene' else sky
        print(f"{k:10s} {e} PSNR {99 if m==0 else 10*np.log10(65025/m):5.1f}  max {d.max():3d}  >2:{100*(d>2).mean():6.3f}% >8:{100*(d>8).mean():6.3f}% | sky max {d[sky].max() if sky.any() else 0} mean {d[sky].mean() if sky.any() else 0:.3f} rest max {d[~sky].max()} mean {d[~sky].mean():.3f} bias {(y-x)[~sky][:,:3].mean():+.4f}")
