import wave,numpy as np
R=44100
def rd(n):
    w=wave.open(n+'.wav');return np.frombuffer(w.readframes(1<<28),np.int16).astype(np.float64)/32768
def band(a,lo,hi,soft=.35):
    # smooth zero-phase band filter
    n=len(a);f=np.fft.rfftfreq(n,1/R);g=1/(1+(lo/np.maximum(f,1))**4)/(1+(f/hi)**4);return np.fft.irfft(np.fft.rfft(a)*g,n)
def env(a,t):
    k=max(1,int(R*t));w=np.hanning(k);w/=w.sum();n=len(a)+k;m=1<<int(np.ceil(np.log2(n)))
    return np.sqrt(np.maximum(1e-12,np.fft.irfft(np.fft.rfft(a*a,m)*np.fft.rfft(w,m),m)[k//2:k//2+len(a)]))
def loop(a,x):
    x=int(x*R);t=np.linspace(0,np.pi/2,x);o=a[:-x].copy();o[:x]=a[:x]*np.sin(t)+a[-x:]*np.cos(t);return o
def soft(a,l):return np.tanh(a/l)*l
def save(n,a):
    w=wave.open(n,'wb');w.setnchannels(1);w.setsampwidth(2);w.setframerate(R);w.writeframes((np.clip(a,-1,1)*32767).astype('<i2').tobytes());w.close()
def steady(a,sec,t=.25):
    # the stretch whose loudness wanders least
    e=env(a,t)[::R//20];k=int(sec*20);best=min(range(20,len(e)-k-20,5),key=lambda i:e[i:i+k].std()/e[i:i+k].mean());return a[best*(R//20):best*(R//20)+int(sec*R)]
rain,stream,boat,waves=[rd(n) for n in('rain','stream','boat','waves')]
# Rain: the calmest nine seconds, rumble removed, the hardest ticks rounded.
a=band(steady(rain,9.8),140,9000);a/=np.sqrt((a*a).mean());a=soft(a,4.5);save('rainfall.wav',loop(a,.8)*.115)
# Tyres on a wet road: surf wash with its swell taken out, so only texture stays.
w=band(waves,260,5200);w=w/env(w,.30);w=w[int(5*R):];w=steady(w,7.0);r=band(steady(rain,7.0),900,7500);r/=np.sqrt((r*r).mean())
a=w/np.sqrt((w*w).mean())+.30*soft(r,3);a/=np.sqrt((a*a).mean());a=soft(a,3.2);save('wetroad.wav',loop(a,.7)*.13)
# Puddles. Body: breaking surf squeezed into one burst. Front: hull slaps.
def onsets(a,count,gap,t=.03):
    e=env(a,t);rise=np.maximum(0,e[int(.05*R):]-e[:-int(.05*R)]);out=[]
    r=rise.copy();r[:R]=0;r[-3*R:]=0
    while len(out)<count:
        i=int(r.argmax());out.append(i);r[max(0,i-int(gap*R)):i+int(gap*R)]=0
    return out
slaps=onsets(band(boat,120,6000),8,1.0);crests=onsets(band(waves,150,6000),8,5.0,.15)
texture=band(waves,170,6500);texture/=env(texture,.09)
rng=np.random.default_rng(3)
for k in range(4):
    n=int(R*(1.05+.12*k));t=np.arange(n)/R
    c=crests[k]+int(.1*R);body=texture[c:c+n]
    low=band(texture[c+R:c+R+2*n],90,520)[:n];low/=np.sqrt((low*low).mean())
    hi=band(texture[c+2*R:c+2*R+2*n],1500,8000)[:n];hi/=np.sqrt((hi*hi).mean())
    # The wheel shoves the water (low, first), the sheet tears (middle), the
    # spray rains back down (high, last and longest).
    att=1-np.exp(-t/.014)
    y=1.05*low*att*np.exp(-t/.075)+body/np.sqrt((body*body).mean())*(1-np.exp(-t/.030))*np.exp(-(t/(.21+.02*k))**1.15)+.42*hi*(1-np.exp(-t/.09))*np.exp(-t/.27)
    s=band(boat,150,7000)[slaps[k]-int(.01*R):][:n];s=s/abs(s).max();y+=1.6*s*np.exp(-t/.25)
    d=band(stream,500,7000)[(9+5*k)*R:][:n];d/=np.sqrt((d*d).mean());y+=.16*d*np.clip((t-.15)/.2,0,1)*np.exp(-t/.40)
    y*=np.clip((n-np.arange(n))/(.12*R),0,1);y=soft(y,2.6);y*=.86/abs(y).max();save(f'splash{k}.wav',y)
