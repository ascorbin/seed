import sys, numpy as np
from PIL import Image
a=np.fromfile(sys.argv[1],'>u2').reshape(-1,240,240)
r=(a>>11&31)*255//31; g=(a>>5&63)*255//63; b=(a&31)*255//31
im=np.stack([r,g,b],-1).astype('u1'); c=int(sys.argv[3]) if len(sys.argv)>3 else 5; n=len(im); R=-(-n//c)
z=int(sys.argv[4]) if len(sys.argv)>4 else 2
o=Image.new('RGB',(c*250*z//1,R*250*z),(40,40,40))
for i,x in enumerate(im): o.paste(Image.fromarray(x).resize((240*z,240*z),0),((i%c)*250*z,(i//c)*250*z))
o.save(sys.argv[2])
