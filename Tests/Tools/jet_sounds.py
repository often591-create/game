# Makes Preview/assets/jetroar.wav and jetwhine.wav: a jet engine in two layers,
# the roar of the exhaust and the song of the turbine. Both are built in the
# frequency domain over exactly one period, so they loop without a seam.
#   python3 Tests/Tools/jet_sounds.py
import os,numpy as np
from scipy.io import wavfile
R=32000;S=6;N=R*S;f=np.fft.rfftfreq(N,1/R);rng=np.random.default_rng(12)
def noise(shape):
    x=np.fft.irfft(shape*(rng.normal(size=len(f))+1j*rng.normal(size=len(f))),N);return x/x.std()
def bell(c,octaves):return np.exp(-.5*(np.log2(np.maximum(f,1)/c)/octaves)**2)
def slow(lo,hi):return noise(((f>=lo)&(f<=hi)).astype(float)) # A wander that also closes on itself.
def save(name,x,peak):
    x=np.tanh(x/np.abs(x).max()*1.25);x=x/np.abs(x).max()*peak
    wavfile.write(os.path.join(os.path.dirname(__file__),'../../Preview/assets',name),R,(x*32767).astype(np.int16))
# Exhaust: a broad hump of low noise, a hiss above, each breathing on its own.
low=noise(bell(95,1.0)*(f>28))*(1+.16*slow(.4,3)+.10*slow(4,14))
mid=noise(bell(420,1.15))*(1+.20*slow(.6,5)+.12*slow(8,30))
hiss=noise(bell(2600,1.0))*(1+.14*slow(.5,4))
roar=.62*low+.50*mid+.17*hiss
# The crackle of a hard burning jet: pressure peaks lean one way.
roar=roar+.10*(np.maximum(roar,0)**2-.5*np.mean(roar**2))
save('jetroar.wav',roar-roar.mean(),.86)
# Turbine: a few tones, each a narrow band and not a pure note, over blade hiss.
def tone(c,wide,gain):return gain*noise(np.exp(-.5*((f-c)/wide)**2))
whine=tone(1480,2.2,.55)+tone(1493,3.5,.25)+tone(2960,5,.20)+tone(2215,4,.30)+tone(3690,8,.10)+tone(740,2.5,.22)
whine*=1+.08*slow(.3,2)
whine+=.42*noise(bell(3400,.55))+sum(tone(74*k,1.2,.16/k**.5) for k in range(2,9))
save('jetwhine.wav',whine,.80)
