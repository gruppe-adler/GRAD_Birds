"""tex.py <name>: colour + roughness and normal + shade in the engine's packing, 2048 px"""
import sys,numpy as np
from PIL import Image,ImageDraw,ImageFilter
n=sys.argv[1]; N='GZ_Bird_'+n.capitalize(); Image.MAX_IMAGE_PIXELS=None
o=lambda f:np.asarray(Image.open(f'dl_{n}/{f}.png').convert('RGB').resize((2048,2048),Image.LANCZOS),float)/255
c,nm,r=o('Color'),o('NormalGL'),o('ORM'); print('mean colour',c[c.sum(2)>.05].mean(0).round(3),'rough',r[...,1].mean().round(3),'metal',r[...,2].mean().round(3))
if n=='eagle':     # crown and nape: gold-brown instead of yellow
    z=np.load(f'dl_{n}/{n}.npz'); V=np.load(f'dl_{n}/sym.npy'); F=z['F']; f=(V[F][:,:,1].mean(1)>.13)&(abs(V[F][:,:,0]).max(1)<.09); m=Image.new('L',(2048,2048)); d=ImageDraw.Draw(m)
    for t in z['U'][f]: d.polygon([(u*2048,(1-v)*2048) for u,v in t],fill=255)
    m=np.asarray(m.filter(ImageFilter.MaxFilter(5)).filter(ImageFilter.GaussianBlur(2)),float)/255; g=c.mean(2,keepdims=True); yel=np.clip((c[...,0]-c[...,2])*2.2,0,1)*m; head=c.copy()
    blue=np.clip((c[...,2]-c[...,0]+.05)*7,0,1)*m; crown=g*np.array([1.06,.78,.50]); k=(.75*yel*(1-blue))[...,None]     # russet gold crown, slate beak
    body=g+(c-g)*.78; L=body.mean(2,keepdims=True); body=body*(.66-.16*np.clip((L-.45)/.35,0,1))     # dark brown plumage, pale wing panels held back
    feet=(np.clip((c[...,0]-c[...,2]-.42)*6,0,1)*np.clip((c[...,1]-.5)*6,0,1)*(1-m))[...,None]
    c=body*(1-m[...,None])+m[...,None]*(head*(1-k)+crown*k)*(.62-.14*np.clip((g-.5)/.3,0,1)); c=c*(1-blue[...,None])+blue[...,None]*(g*np.array([.40,.41,.44])); c=c*(1-feet)+feet*head*np.array([.82,.74,.6])
elif n=='vulture':
    g=c.mean(2,keepdims=True); c=(g+(c-g)*.80)*(.84-.08*np.clip((g-.5)/.3,0,1))
if n=='kestrel':   # female, like the scanned bird that sits: brown coverts, dark flight feathers, barred brown tail
    z=np.load('dl_kestrel/kestrel.npz'); q=np.load('dl_kestrel/zones.npz'); U=z['U']; s_=lambda a,b,x:np.clip((x-a)/(b-a),0,1); X,C=q['X'],q['C']; up=s_(-.15,.25,q['upper'])
    hand=s_(.17,.27,X+C*.35)*q['w']; cov=q['w']*(1-hand)*(1-s_(.12,.19,C)*.55); tl=q['tail']*s_(-.24,-.30,q['a'])
    def lay(v):
        m=Image.new('L',(2048,2048)); d=ImageDraw.Draw(m)
        for k in np.flatnonzero(v>.02): d.polygon([(u*2048,(1-w)*2048) for u,w in U[k]],fill=int(255*min(v[k],1)))
        return (np.asarray(m.filter(ImageFilter.MaxFilter(3)).filter(ImageFilter.GaussianBlur(2)),float)/255)[...,None]
    g=c.mean(2,keepdims=True)
    for v,col,am in ((cov*up,(.86,.62,.43),.85),(hand*up,(.50,.42,.37),.9),(tl*up,(.86,.66,.48),.85),(q['w']*(1-up),(.92,.86,.78),.5)): m=lay(v)*am; c=c*(1-m)+m*g*np.array(col)
    hd=lay(s_(.02,.06,q['a'])*(1-q['w'])); sat=(c.max(2)-c.min(2))[...,None]; gr=np.clip(1-(sat-.05)/.10,0,1)*np.clip((g-.18)/.12,0,1); c=c*(1-hd*gr)+hd*gr*g*np.array([1.12,.86,.62])      # crown
    bar=lay(tl*(np.sin(q['a']*2*np.pi/.052)>.35)*1.)*.55; c=c*(1-bar)+bar*g*np.array([.42,.33,.27])      # bars on the tail
    c=c*.80
put=lambda a,s:Image.fromarray((np.clip(a,0,1)*255+.5).astype('uint8'),'RGBA').save(f'out/{N}_{s}.tif',compression='tiff_lzw')
put(np.dstack([c,np.clip(r[...,1],.55,1)]),'BCR' if False else 'Body_BCR'); put(np.dstack([nm[...,0],1-nm[...,1],0*r[...,0],r[...,0]]),'Body_NMO')
Image.fromarray((np.clip(c,0,1)*255).astype('uint8')).save(f'dl_{n}/Color_tone.png')
