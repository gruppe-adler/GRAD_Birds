"""tex.py [kinds..]: src/feather_<kind>.* (or the stand-in) -> out/GZ_Feather_<Kind>_{BCR,A}.tif, one feather per cell. raptor/venv python"""
import numpy as np,sys,glob,json
from PIL import Image
from scipy import ndimage as nd
from kinds import *
N=1024
# blue / green of each clean feather (left, middle, right): what is above it is background shining through. 1 = grey, white, black, blue
BG=dict(vulture=(.86,.8,.98),bearded=(.97,.62,.97),eagle=(.84,.5,.86),chukar=(.88,.76,1),chough=(1,1,.97),crow=(1,.97,.95),magpie=(1,.95,1),dove=(.84,1,.78),pigeon=(1,1,.95),roller=(1,.62,1),
 sparrow=(.82,.74,.9),swallow=(1,.97,.8),kestrel=(.82,.7,.8),kestrelmale=(.88,1,.7),down=(1,)*6)
def cut(p,k):
    """alpha, clean colour and the number of the feather for each pixel. Picture = a*feather + (1-a)*magenta"""
    I=np.asarray(Image.open(p).convert('RGB')).astype(np.float32); b=np.median(np.concatenate([I[:12].reshape(-1,3),I[-12:].reshape(-1,3)]),0); R,G,B=I[...,0],I[...,1],I[...,2]; n=len(BG[k])
    lo=np.minimum(R,B); key=np.clip(lo/255-G/255,0,1); a=1-np.clip((key-.10)/.78,0,1)
    shade=np.clip((1-G/np.maximum(lo,1)-.72)/.16,0,1)*np.clip((lo-60)/40,0,1); a*=1-shade                    # dark magenta is a shadow on the background
    q=nd.binary_erosion(a[::4,::4]>.9,iterations=4); l,c=nd.label(q); s=nd.sum(q,l,range(1,c+1)); big=np.argsort(s)[::-1][:n]+1; cen=nd.center_of_mass(q,l,big)
    order=sorted(range(n),key=lambda i:(cen[i][0]>q.shape[0]/2 if n==6 else 0,cen[i][1])); L=np.zeros(l.shape,int)
    for j,i in enumerate(order): L[l==big[i]]=j+1
    i=nd.distance_transform_edt(L==0,return_distances=False,return_indices=True); L=L[i[0],i[1]].astype(np.int8).repeat(4,0).repeat(4,1)                    # each pixel belongs to the nearest feather body
    r=np.array((1,)+tuple(BG[k]),np.float32)[L]; t=np.zeros_like(r)
    for j in range(1,n+1):
        ys=np.flatnonzero(((L==j)&(a>.5))[:,::4].any(1)); t=np.where(L==j,(np.arange(len(L),dtype=np.float32)[:,None]-ys[0])/(ys[-1]-ys[0]),t)
    t=np.clip((t-.5)/.22,0,1); t=t*t*(3-2*t); r=r+(np.maximum(r,.92)-r)*t; red=1.05+(1-r)*2.1; red=red+(1.09-red)*t                    # the fluff at the foot is nearly grey; red / green of the clean feather
    r=r+(np.maximum(r,.95)-r)*np.clip((G-165)/60,0,1)                    # light patches are neutral
    m=np.clip(np.minimum(R-G,B-r*G)/255,0,.75)[...,None]; c=np.clip((I-m*b)/(1-m),0,255); q=np.clip(m[...,0]/.05,0,1); c[...,0]-=q*np.maximum(c[...,0]-c[...,1]*red,0); c[...,2]-=q*(r<.995)*np.maximum(c[...,2]-c[...,1]*r,0)
    core=nd.binary_erosion(a>.8,iterations=2); i=nd.distance_transform_edt(~core[::2,::2],return_distances=False,return_indices=True); near=np.repeat(np.repeat(nd.gaussian_filter(c,(2,2,0))[::2,::2][i[0],i[1]],2,0),2,1)
    mix=np.clip((a-.45)/.4,0,1)[...,None]; return c*mix+near*(1-mix),a,L
def parts(a,L,n):
    out=[]
    for j in range(1,n+1):
        z=np.where(L==j,a,0); m=z>.2; l,c=nd.label(nd.binary_dilation(m[::4,::4],iterations=1)); s=np.bincount(l.ravel())[1:]; m&=(l==1+s.argmax()).repeat(4,0).repeat(4,1); ys,xs=np.where(m); out.append(((ys.min(),ys.max()+1,xs.min(),xs.max()+1),np.where(nd.binary_dilation(m,iterations=3),z,0)))
    return out
def fit(c,a,box,cw,ch,M=8):
    y0,y1,x0,x1=box; h,w=y1-y0,x1-x0; s=min((cw-2*M)/w,(ch-2*M)/h); q=np.dstack([c,a*255])[y0:y1,x0:x1]; size=(max(1,round(w*s)),max(1,round(h*s)))
    return np.dstack([np.asarray(Image.fromarray(q[...,k].astype(np.float32)).resize(size,Image.LANCZOS)) for k in range(4)]),s
def spread(rgb,al): i=nd.distance_transform_edt(al<.5,return_distances=False,return_indices=True); return rgb[i[0],i[1]]
def one(k):
    real=[p for p in glob.glob(f'src/feather_{k}.*')]; p=(real or [f'standin/feather_{k}.png'])[0]; print(k,'picture' if real else 'STAND-IN',Image.open(p).size); c,a,L=cut(p,k)
    if k=='down':
        T=np.zeros((512,768,4)); 
        for j,(b,z) in enumerate(parts(a,L,6)):
            f,_=fit(c,z,b,256,256,10); h,w=f.shape[:2]; y=j//3*256+(256-h)//2; x=j%3*256+(256-w)//2; T[y:y+h,x:x+w]=f
        al=np.clip(T[...,3]/255,0,1); O=np.dstack([spread(T[...,:3],al),al*255]).clip(0,255).astype(np.uint8); Image.fromarray(O,'RGBA').resize((1024,512),1).save('out/GZ_Feather_Down_BCA.png'); return k,None
    T=np.zeros((N,N,4)); sz=[]
    for j,(b,z) in enumerate(parts(a,L,3)):
        l,r,t,u=CELLS[j]; cw,ch=round((r-l)*N),round((u-t)*N); f,s=fit(c,z,b,cw,ch); h,w=f.shape[:2]; x=round(l*N)+(cw-w)//2; y=round(t*N)+(ch-h)//2; T[y:y+h,x:x+w]=f; sz.append(h/ch); print('   feather',j,'source px',b[1]-b[0],'in texture',h)
    al=np.clip(T[...,3]/255,0,1); al=np.clip(al*1.15,0,1); K=FLOCK[k]; rough=np.full((N,N),.55 if k in('crow','chough','magpie','swallow') else .72)
    Image.fromarray(np.dstack([spread(T[...,:3],al),rough*255]).clip(0,255).astype(np.uint8),'RGBA').save(f'out/GZ_Feather_{K}_BCR.tif'); Image.fromarray(np.repeat((al*255).astype(np.uint8)[...,None],3,2)).save(f'out/GZ_Feather_{K}_A.tif')
    return k,sz
if __name__=='__main__':
    from multiprocessing import Pool
    which=sys.argv[1:] or list(KINDS)+['down']; J=json.load(open('out/sizes.json')) if glob.glob('out/sizes.json') else {}
    with Pool(5) as p: J.update({k:s for k,s in p.map(one,which,1) if s})
    json.dump(J,open('out/sizes.json','w'))
