import sys,glob,numpy as np
from PIL import Image
from scipy import ndimage as N
n=sys.argv[1]; m=[]
for k in('above','below'):
    f=max(glob.glob(f'refs/{n}_{k}.*'),key=lambda q:Image.open(q).size[0]); p=Image.open(f).convert('RGB'); print(f,p.size); a=np.asarray(p.resize((1344,756),Image.LANCZOS),float)/255; key=np.where(a[...,0]>=.8*a[...,2],(np.minimum(a[...,0],a[...,2])-a[...,1])/(a.max(2)+.06),0); q=(key<.5*np.median(key[0]))|(a.max(2)<.3); l,c=N.label(q); q=l==1+np.argmax(N.sum(q,l,range(1,c+1))); m.append(N.binary_fill_holes(q))
A,B=m; print('IoU %.3f'%((A&B).sum()/(A|B).sum())); Image.fromarray((np.dstack([A,B,A&B])*255).astype('uint8')).save('shots/overlap.png')
for q in m: y,x=np.nonzero(q); print(x.min(),x.max(),y.min(),y.max())
