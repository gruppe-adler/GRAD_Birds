"""eyegloss.py <model...>: eyes are smooth and wet: low roughness and no relief where they lie in the texture"""
import json,sys,os,numpy as np
from PIL import Image,ImageDraw
from eyes import DARK
H=os.path.dirname(os.path.abspath(__file__)); os.chdir(H+'/..'); E=json.load(open(H+'/eyes.json')); AD=os.environ['GZ_ADDON']+'/Assets/Animals/Birds/Data/'
for n in sys.argv[1:] or E:
    for m in ('BCR','NMO'):
        g=f'GZ_Bird_{n}_Body_{m}.tif'
        if n.endswith('_Sit'):
            p=f'backup_feedback/flytex/{g}'
            if not os.path.exists(p): os.makedirs('backup_feedback/flytex',exist_ok=True); Image.open(AD+g).save(p,compression='tiff_lzw')
        else: p=f'raptor/out/{g}'
        I=Image.open(p).convert('RGBA'); R=I.size[0]; k=Image.new('L',(R,R)); d=ImageDraw.Draw(k)
        for q in E[n].values():
            q=np.array(q)
            if n in DARK: x,y=q[0][0]*R,(1-q[0][1])*R; e=R*.004; d.ellipse((x-e,y-e,x+e,y+e),fill=255); continue
            a,b=(q[2]-q[1])/2/.92,(q[4]-q[3])/2/.92; c=(q[0]+q[1:].mean(0))/2; d.polygon([tuple(float(v) for v in ((c+a*np.cos(t)+b*np.sin(t))*(1,-1)+(0,1))*R) for t in np.linspace(0,2*np.pi,40)],fill=255)
        ch=list(I.split()); flat=lambda i,v:ch.__setitem__(i,Image.composite(Image.new('L',(R,R),v),ch[i],k))
        if m=='BCR':
            flat(3,64)
            if n in DARK: flat(0,12); flat(1,9); flat(2,8)
        else: flat(0,128); flat(1,128); flat(3,70)
        Image.merge('RGBA',ch).save(f'raptor/out/{g}',compression='tiff_lzw')
    print('gloss',n,int((np.asarray(k)>0).sum()),'px')
