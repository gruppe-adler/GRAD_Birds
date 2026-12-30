"""mouthpaint.py: the inside of the mouth, painted into a free place of every bird texture in raptor/out (mouthspot.json). Dark in the throat, wet"""
import json,os,sys,numpy as np
from PIL import Image
H=os.path.dirname(os.path.abspath(__file__)); os.chdir(H+'/..'); S=json.load(open(H+'/mouthspot.json'))
C=dict(Swallow=(205,140,75),Sparrow=(172,104,90),Dove=(150,72,76),Chukar=(172,76,70),Roller=(190,120,96),Crow=(122,66,70),Chough=(140,60,58),Magpie=(126,70,72),Eagle=(178,104,104),Vulture=(150,88,86),BeardedVulture=(152,88,84),Kestrel=(172,98,98),KestrelMale=(172,98,98))
for n in sys.argv[1:] or S:
    u,v,r=S[n]; c=np.array(C[n.replace('_Sit','')],float)
    for m in ('BCR','NMO'):
        f=f'raptor/out/GZ_Bird_{n}_Body_{m}.tif'; a=np.asarray(Image.open(f).convert('RGBA')).copy(); R=a.shape[0]; y,x=np.mgrid[0:R,0:R]; dx=(x+.5)/R-u; dy=1-(y+.5)/R-v; k=np.hypot(dx,dy)<r*1.5; t=np.clip((dy[k]/r+.75)/1.35,0,1)
        if m=='BCR': q=c*(.16+.84*t[:,None]**1.2); q=np.where((dy[k]/r>.82)[:,None],np.clip(c*1.08+6,0,255),q); a[k,:3]=q; a[k,3]=95
        else: a[k]=(128,128,0,255)
        Image.fromarray(a,'RGBA').save(f,compression='tiff_lzw')
print('mouths painted')
