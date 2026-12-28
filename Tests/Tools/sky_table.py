# Prints the air colour tables of Preview/street.frag from the same atmosphere
# as Preview/Clouds.glsl, with more steps. Needs numpy only.
import numpy as np
R=6360.;bR=np.array([5.8,13.5,33.1])*1e-3;bM=4.0e-3;bO=np.array([.65,1.881,.085])*1e-3
def chap(X,c):
    k=np.sqrt(X*np.pi/2);up=k/((k-1)*np.abs(c)+1)
    x0=np.sqrt(np.maximum(0,1-c*c))*X
    dn=2*np.sqrt(x0*np.pi/2)*np.exp(np.minimum(X-x0,60))-up
    return np.where(c>=0,up,dn)
def trans(h,c,haze):
    r=8*np.exp(-h/8)*chap((R+h)/8,c);m=1.2*np.exp(-h/1.2)*chap((R+h)/1.2,c)
    # ozone: a shell 15 km thick around 25 km
    s=np.sqrt(np.maximum(0,1-c*c))*(R+h)/(R+25);o=15./np.sqrt(np.maximum(.0025,1-s*s))*np.where(h<25,1,np.exp(-(h-25)/8))
    return np.exp(-np.minimum(80,r[...,None]*bR+(m*haze*1.1*bM)[...,None]+o[...,None]*bO))
def sky(v,s,haze=1.,N=14,ms=.10):
    y=np.maximum(v[...,1],0.);mu=(v*s).sum(-1);h0=.15
    b=(R+h0)*y;end=-b+np.sqrt(b*b+(R+70)**2-(R+h0)**2)
    pr=3/(16*np.pi)*(1+mu*mu);g=.78;pm=3/(8*np.pi)*((1-g*g)*(1+mu*mu))/((2+g*g)*np.maximum(1e-3,1+g*g-2*g*mu)**1.5)
    L=np.zeros(v.shape);od=np.zeros(v.shape);last=0*y
    for i in range(N):
        t1=end*((i+1)/N)**2.2;tm=.5*(last+t1);ds=t1-last;last=t1
        rr=np.sqrt((R+h0)**2+tm*tm+2*tm*b);h=rr-R;c=((R+h0)*s[1]+tm*mu)/rr
        dr=np.exp(-h/8);dm=np.exp(-h/1.2)*haze;do=np.maximum(0,1-np.abs(h-25)/15)
        ext=dr[...,None]*bR+(dm*1.1*bM)[...,None]+do[...,None]*bO
        T=np.exp(-od-.5*ext*ds[...,None]);od+=ext*ds[...,None]
        S=trans(h,c,haze)
        M=ms*trans(h+3,np.maximum(c+.12,.0)*0+np.clip(c+.13,-1,1),haze)*np.clip(.45+2.2*(s[1]+.16),0.02,1.)[...,None]
        L+=T*ds[...,None]*((dr*pr)[...,None]*bR*S+(dm*pm*bM)[...,None]*S+(dr[...,None]*bR+(dm*bM)[...,None])*M*.6)
    return L*20
def sun(hour):
    o=(hour-6)*np.pi/12;a=np.sin(o);v=np.array([np.cos(o),a*.86+.132,abs(a)*-.49]);return v/np.linalg.norm(v)
bO=bO*1.7
def hz(sy,ev): # haze: more dust while the sun is low, most in the evening
    low=np.clip((.42-sy)/.42,0,1);return 1.15+low*(2.3 if ev else 1.3)
def look(v,s,haze):
    L=sky(v,s,haze,ms=.0)
    # light scattered many times: blue, and it outlasts the sun
    y=np.maximum(v[...,1],0);w=np.clip((s[1]+.20)/.42,0,1)**1.7
    col=np.array([.055,.105,.235])*(1-.0) ; many=col*(.55+.9*np.exp(-y*5)[...,None])*w*.95
    warm=np.array([.10,.055,.02])*np.exp(-y*9)[...,None]*np.clip(1-abs(s[1]-.05)/.22,0,1)
    return L+many+warm
def E(sy):return 1.15*np.exp(np.interp(sy,[-.25,-.16,-.09,-.025,.04,.13,.3,.6,1],np.log([4.5,7.,4.6,2.7,1.5,1.0,.80,.76,.80])))
def disp(L,sy):L=L*E(sy);return np.sqrt(1-np.exp(-L*(1+.1*L)))
S=[-.20,-.13,-.07,-.01,.05,.13,.25,.45,.9]
out={k:[] for k in('side','warm','dome','beam')}
for sy in S:
    s=np.array([np.sqrt(1-sy*sy),sy,0]);haze=hz(sy,True)*.5+hz(sy,False)*.5
    def at(el,az):
        el=np.radians(el);az=np.radians(az);return np.array([[np.cos(az)*np.cos(el),np.sin(el),np.sin(az)*np.cos(el)]])
    side=np.mean([disp(look(at(e,a),s,haze),sy)[0] for e in(1.5,4) for a in (75,110,150,180)],0)
    to=np.mean([disp(look(at(e,a),s,haze),sy)[0] for e in(1.5,4) for a in (0,12)],0)
    dome=np.zeros(3);w=0
    for e in range(8,90,12):
        for a in range(20,360,40):
            c=np.sin(np.radians(e))*np.cos(np.radians(e));dome+=c*look(at(e,a),s,haze)[0]*E(sy);w+=c
    beam=trans(np.array([2.]),np.array([max(sy,-.02)]),haze)[0]
    out['side'].append(side);out['warm'].append(to-side);out['dome'].append(np.sqrt(1-np.exp(-dome/w)));out['beam'].append(beam/beam.max())
for k,v in out.items():print(k);[print('  %.2f'%s,np.round(a,3)) for s,a in zip(S,v)]
def g(n,v):return 'const vec3 %s[9]=vec3[9]('%n+','.join('vec3(%s)'%','.join(('%.3f'%max(0,x)).lstrip('0') if x>=.0005 else '0.' for x in a) for a in v)+');\n'
print(g('airSide',out['side'])+g('airWarm',out['warm'])+g('airDome',out['dome'])+g('airBeam',out['beam']))

