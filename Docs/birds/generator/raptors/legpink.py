"""legpink.py <bird...>: takes the pink of the picture's background out of the feathers of the leg (strip at the top left of the texture of a standing bird). stand.py calls clean() itself"""
import sys,os,numpy as np
from PIL import Image
from scipy import ndimage as N
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
def clean(c,C,rows,AT=2048):      # c: colours 0..1, C: entry of stand_cfg, rows: height of the strip
    L=C['leg']['side']; y0,y1=L[0][0],L[-1][0]; w=int(.305*AT); s=c[:rows,:w].copy(); y=y0+np.clip(((np.arange(w)+.5)/AT-.004)/.296,0,1)*(y1-y0); heel=C['joints']['leg'][2]; end=ss(heel+.35*(y1-heel),heel+.1*(y1-heel),y)[None]; v=(np.arange(rows)+.5)/rows; back=ss(.64,.56,v)[:,None]; q=C.get('pinklow',(.35,.1)); end=back*ss(heel+q[0]*(y1-heel),heel+q[1]*(y1-heel),y)[None]+(1-back)*ss(heel+.05*(y1-heel),heel-.1*(y1-heel),y)[None]      # the rows of the front half and of the back half of the leg
    r,g,b=s[...,0],s[...,1],s[...,2]; pink=ss(-.035,.01,b-g*.96)*ss(.0,.06,np.maximum(r,b*.98)-1.07*g)*end; good=(pink<.02)&(b<g*.92)&(r>g*1.05); assert good.sum()>2000
    tone=np.median((s/(g[...,None]+1e-3))[good],0); p=N.maximum_filter(pink,3); p=N.gaussian_filter(p,1.2)[...,None]; s=s*(1-p)+np.clip(g*1.08,0,1)[...,None]*tone*p; c=c.copy(); c[:rows,:w]=s; return c,float((pink>.3).mean())
if __name__=='__main__':
    H=os.path.dirname(os.path.abspath(__file__)); os.chdir(H+'/..'); sys.path.insert(0,H); from stand_cfg import CFG
    for b in sys.argv[1:]:
        z=np.load(f'free/{b}_stand/half_uv.npz'); c=np.asarray(Image.open(f'backup_leg_flaws/free/{b}_stand/Color.png').convert('RGB'),float)/255; c,k=clean(c,CFG[b],int((1-float(z['top']))*2048)); Image.fromarray((np.clip(c,0,1)*255+.5).astype('uint8')).save(f'free/{b}_stand/Color.png'); print(b,'pink part of the strip %.3f'%k)
