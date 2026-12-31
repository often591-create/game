import sys
from PIL import Image
ims=[Image.open(f) for f in sys.argv[3:]];n=int(sys.argv[2]);w,h=ims[0].size
o=Image.new('RGB',(w*n,h*((len(ims)+n-1)//n)))
for i,m in enumerate(ims):o.paste(m,(i%n*w,i//n*h))
o.save(sys.argv[1])
