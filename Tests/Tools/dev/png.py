import numpy as np,sys
from PIL import Image
# out w h cols files...
o,w,h,cols=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),int(sys.argv[4])
ims=[Image.fromarray(np.fromfile(f,np.uint8)[:w*h*4].reshape(h,w,4)[:,:,[0,1,2]]) for f in sys.argv[5:]]
r=-(-len(ims)//cols);s=Image.new('RGB',(cols*(w+6),r*(h+6)))
for i,m in enumerate(ims):s.paste(m,((i%cols)*(w+6),(i//cols)*(h+6)))
s.save(o)
