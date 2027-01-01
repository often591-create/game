import sys,glob,numpy as np
fs=sorted(glob.glob(sys.argv[1]+'/*.final'));p=None;L=[]
for f in fs:
    a=np.frombuffer(open(f,'rb').read(),np.uint8).reshape(164,360,4)[:,:,:3].astype(float)
    d=0 if p is None else np.abs(a-p).mean();L.append((a.mean(),d,(a<3).all(2).mean(),(a>250).all(2).mean()));p=a
L=np.array(L);print(len(fs),'mean lum %.1f..%.1f'%(L[:,0].min(),L[:,0].max()))
med=np.median(L[1:,1]);
for i in range(1,len(L)):
    if L[i,1]>2.2*med or abs(L[i,0]-L[i-1,0])>4: print(i,'lum %.1f diff %.1f (median %.1f) black %.3f white %.3f'%(L[i,0],L[i,1],med,L[i,2],L[i,3]))
