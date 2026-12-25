"""Optional offline cloud asset bake. Python 3 + NumPy, no runtime dependencies."""
from pathlib import Path
import numpy as np

N = 128
rng = np.random.default_rng(24931)

def noise(freq):
    # Periodic quintic value noise at voxel centres, in Z, Y, X storage order.
    p = (np.arange(N, dtype=np.float32)+0.5)*(freq/N)
    i = p.astype(np.int32)
    t = p-i.astype(np.float32)
    t = t*t*t*(t*(t*6-15)+10)
    val = rng.standard_normal((freq,)*3, dtype=np.float32)
    for axis in range(3):
        dims = [1,1,1]
        dims[axis] = N
        a = np.take(val,i,axis=axis)
        val = a+(np.take(val,(i+1)%freq,axis=axis)-a)*t.reshape(dims)
    return (val-val.mean())/val.std()

def cells(freq):
    # Inverted distance to the closest feature point, wrapped at volume edges.
    features = rng.uniform(.06,.94,(freq,freq,freq,3)).astype(np.float32)
    p = (np.arange(N,dtype=np.float32)+.5)*(freq/N)
    cell = p.astype(np.int32)
    f = p-cell.astype(np.float32)
    out = np.empty((N,N,N),np.float32)
    for z in range(N):
        d = np.full((N,N),4.,np.float32)
        for k,j,i in np.ndindex(3,3,3):
            v = features[(cell[z]+k-1)%freq,((cell+j-1)%freq)[:,None],(cell+i-1)%freq]
            dist = ((v[:,:,0]+k-1-f[z])**2+(v[:,:,1]+j-1-f[:,None])**2+
                    (v[:,:,2]+i-1-f[None,:])**2)
            np.minimum(d,dist,out=d)
        out[z] = 1-np.sqrt(d)
    return (out-out.mean())/out.std()

def encode(a):
    return np.clip(128+46*(a-a.mean())/a.std(),0,255).round().astype(np.uint8)

if __name__ == '__main__':
    coarse = cells(8)
    erosion = cells(18)
    body = noise(4)+.63*noise(7)+.45*coarse+.32*noise(15)+.16*erosion+.09*noise(38)
    detail = erosion+.47*cells(32)+.19*noise(54)
    weather = noise(3)+.58*noise(6)+.24*noise(15)
    curl = noise(11)+.52*noise(23)+.29*noise(45)
    voxels = np.stack([encode(a) for a in (body,detail,weather,curl)],axis=-1)
    voxels.tofile(Path(__file__).with_name('assets')/'clouds.bin')
    print(voxels.shape,voxels.nbytes,'bytes')
