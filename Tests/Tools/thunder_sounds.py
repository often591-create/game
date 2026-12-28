import numpy as np
exec(open("water_sounds.py").read().split("rain,stream")[0])
a=rd('storm');l=band(a,25,900);e=env(l,.12);pk=[];r=e.copy()
for _ in range(3):
    i=int(r.argmax());pk.append(i);r[max(0,i-6*R):i+6*R]=0
print([round(p/R,1) for p in pk],[round(float(e[p]),3) for p in pk])
for k,p in enumerate([pk[0],pk[2]]):
    s=max(0,p-int(.35*R));y=band(a,28,2600)[s:s+int(6.2*R)];n=len(y);t=np.arange(n)/R
    y=y*np.minimum(1,t/.05)*np.clip((n-np.arange(n))/(2.2*R),0,1);y=np.tanh(y/abs(y).max()*2.2);save(f'thunder{k}.wav',y*.92)
