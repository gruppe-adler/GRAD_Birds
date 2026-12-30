"""wingless.py: the closed wing in a side picture replaced by the feathers of the flank below it (image quilting: patches of the same picture, joined along the line where they differ least)"""
import numpy as np
from PIL import Image,ImageDraw
from scipy import ndimage as N
from land_cfg import WING
SRC=dict(vulture=(1130,1600,1090),eagle=(1250,1990,1000),bearded=(1220,1840,1060),dove=(1300,1980,1120),sparrow=(1000,1880,1090),roller=(1120,1860,1120),swallow=(1360,2020,1060),kestrelmale=(1230,1800,1060),kestrel=(1350,2060,960),chukar=(1540,1790,900))
B,O=72,26
def cut(e):      # least cost path from top to bottom -> mask of the new side
    c=e.copy()
    for i in range(1,len(c)): c[i]+=np.minimum(np.minimum(np.r_[1e9,c[i-1,:-1]],c[i-1]),np.r_[c[i-1,1:],1e9])
    m=np.zeros(e.shape); j=int(c[-1].argmin())
    for i in range(len(c)-1,-1,-1):
        if i<len(c)-1: a=max(j-1,0); j=a+int(c[i,a:j+2].argmin())
        m[i,j:]=1
    return m
def real(S,M,R,b):      # the flank from the picture with raised wings, laid over the side picture; -> picture, how far it holds
    import glob,open_cfg; from scipy.interpolate import RBFInterpolator; H,W=M.shape; O=np.asarray(Image.open(f'refs/{b}stand_open.png').convert('RGB'),float)/255; bg=np.median(O[:40].reshape(-1,3),0); G=N.binary_opening(np.abs(O-bg).max(2)>.16,iterations=2); l,c=N.label(G); G=N.binary_fill_holes(l==1+np.argmax(N.sum(G,l,range(1,c+1))))
    e=np.array(open_cfg.EDGE[b],float); x=np.arange(W); y0=np.interp(x,e[:,0],e[:,1]); ok=G&(np.arange(H)[:,None]>y0+6)&(x<e[-1,0]); ok=N.binary_erosion(ok,iterations=7); near=N.distance_transform_edt(~ok,return_indices=True)[1]; O=O[near[0],near[1]]
    p=np.array(open_cfg.P[b],float); st=8; gy,gx=np.mgrid[0:H+st:st,0:W+st:st]; f=RBFInterpolator(p[:,:2]/1000,p[:,2:]-p[:,:2],kernel='thin_plate_spline',smoothing=2e-3)(np.c_[gx.ravel(),gy.ravel()]/1000).reshape(gx.shape+(2,)); r=np.nonzero(R); Y0,Y1,X0,X1=max(r[0].min()-90,0),min(r[0].max()+90,H),max(r[1].min()-90,0),min(r[1].max()+90,W); yy,xx=np.mgrid[Y0:Y1,X0:X1].astype(float); d=[N.map_coordinates(f[...,i],[yy/st,xx/st],order=1) for i in (0,1)]; q=[yy+d[1],xx+d[0]]
    w=np.zeros_like(S); w[Y0:Y1,X0:X1]=np.dstack([N.map_coordinates(O[...,c],q,order=1,mode='nearest') for c in range(3)]); v=np.zeros((H,W)); v[Y0:Y1,X0:X1]=N.map_coordinates(ok.astype(float),q,order=1,mode='constant'); v=v>.5
    both=v&N.binary_erosion(M,iterations=8)&~N.binary_dilation(R,iterations=30); m0=[np.median(I[both],0) for I in (S,w)]; gain=np.clip(m0[0]/m0[1],.85,1.18); print('real',b,'covers %.0f%% of the wing'%(100*(v&R&M).sum()/(R&M).sum()),'gain',gain.round(2),'overlap',int(both.sum())); return np.clip(w*gain,0,1),v
def spread(I,known,todo):      # broad colours carried smoothly from the known places into the others (coarse grid)
    q=8; H,W=known.shape; h,w=H//q,W//q; k=known[:h*q,:w*q].reshape(h,q,w,q).astype(np.float32); n=k.sum((1,3)); J=(I[:h*q,:w*q].reshape(h,q,w,q,3)*k[...,None]).sum((1,3))/np.maximum(n,1)[...,None]; fix=n>q*q*.4; r=N.distance_transform_edt(~fix,return_indices=True)[1]; J=J[r[0],r[1]].astype(np.float32); K=J.copy()
    for _ in range(1200): P=np.pad(K,((1,1),(1,1),(0,0)),mode='edge'); K=np.where(fix[...,None],J,(P[:-2,1:-1]+P[2:,1:-1]+P[1:-1,:-2]+P[1:-1,2:])/4)
    K=np.dstack([N.gaussian_filter(K[...,c],3) for c in range(3)]); return np.dstack([N.zoom(K[...,c],(H/h,W/w),order=1)[:H,:W] for c in range(3)])
def paint(S,M,b):
    import stand_cfg; A,E=WING[b]; H,W=M.shape; q=Image.new('L',(W,H)); ImageDraw.Draw(q).polygon(A+E,fill=1); R=np.asarray(q)>0; R=N.binary_dilation(R,iterations=12)
    q=Image.new('L',(W,H)); d=ImageDraw.Draw(q); [d.polygon([tuple(p) for p in r],fill=1) for r in stand_cfg.CFG[b]['cut']]; legs=np.asarray(q)>0; x0,x1,yb=SRC[b]
    good=N.binary_erosion(M&~legs,iterations=14)&~N.binary_dilation(R,iterations=6); good[:,:x0]=0; good[:,x1:]=0; good[yb:]=0
    upper=np.zeros_like(good); lo=np.array([np.flatnonzero(R[:,i])[-1] if R[:,i].any() else -1 for i in range(W)]); ex=np.array(E); front=ex[:,0].argmax()
    for i in range(W): upper[max(lo[i],0) if lo[i]>=0 else int(ex[front,1]):,i]=1
    good&=upper
    low=np.dstack([N.gaussian_filter(np.where(good,S[...,c],0),40)/np.maximum(N.gaussian_filter(good.astype(float),40),1e-4) for c in range(3)]); med=np.median(S[good],0); flat=np.clip(S*(1-.75)+.75*S*(med/np.maximum(low,.02)),0,1)      # even light over the source
    bl=B
    while True:
        ok=N.minimum_filter(good.astype(np.uint8),(bl,bl),origin=(-(bl//2),-(bl//2)))>0; ys,xs=np.nonzero(ok)
        if len(ys)>400 or bl<=32: break
        bl-=8
    o=max(12,int(bl*O/B)); rng=np.random.default_rng(3); r=np.nonzero(R); Y0,Y1,X0,X1=r[0].min(),r[0].max()+1,r[1].min(),r[1].max()+1; out=np.zeros((Y1-Y0+bl,X1-X0+bl,3)); last=[]
    for i,y in enumerate(range(0,Y1-Y0,bl-o)):
        for j,x in enumerate(range(0,X1-X0,bl-o)):
            if not R[Y0+y:Y0+y+bl,X0+x:X0+x+bl].any(): continue
            k=rng.integers(0,len(ys),70); best=None; T=out[y:y+bl,x:x+bl]
            for a in k:
                p=flat[ys[a]:ys[a]+bl,xs[a]:xs[a]+bl]; e=0
                if j: e+=((p[:,:o]-T[:,:o])**2).sum()
                if i: e+=((p[:o]-T[:o])**2).sum()
                e+=.15*sum(1/(1+((ys[a]-u)**2+(xs[a]-v)**2)/900) for u,v in last[-40:])*bl*o*.02
                if best is None or e<best[0]: best=(e,a)
            a=best[1]; last.append((ys[a],xs[a])); p=flat[ys[a]:ys[a]+bl,xs[a]:xs[a]+bl].copy(); m=np.ones((bl,bl))
            if j: m[:,:o]=np.minimum(m[:,:o],cut(((p[:,:o]-T[:,:o])**2).sum(2)))
            if i: m[:o]=np.minimum(m[:o],cut(((p[:o]-T[:o])**2).sum(2).T).T)
            m=N.gaussian_filter(m,1.2,mode='nearest')[...,None] if (i or j) else m[...,None]; out[y:y+bl,x:x+bl]=T*(1-m)+p*m
    F=S.copy(); F[Y0:Y1,X0:X1]=out[:Y1-Y0,:X1-X0]; near=np.dstack([N.gaussian_filter(np.where(good,S[...,c],0),110)/np.maximum(N.gaussian_filter(good.astype(float),110),1e-3) for c in range(3)]); 
    w,v=real(S,M,R,b); base=spread(np.where((v&R)[...,None],w,S),(N.binary_erosion(M,iterations=6)&~N.binary_dilation(R,iterations=10))|(v&R),R); rw=N.gaussian_filter(R.astype(float),30); fl=np.dstack([N.gaussian_filter(np.where(R,F[...,c],0),30)/np.maximum(rw,.02) for c in range(3)]); F=np.clip(base+(F-fl)*np.clip(base.mean(2)/np.maximum(fl.mean(2),.05),.4,1.3)[...,None],0,1)
    hv=np.clip(N.distance_transform_edt(v)/45,0,1); hv=(hv*hv*(3-2*hv))[...,None]; F=F*(1-hv)+w*hv; R=R|(N.binary_dilation(R,iterations=45)&N.binary_erosion(v,iterations=46)&M&~N.binary_dilation(legs,iterations=30)); m=N.gaussian_filter(R.astype(float),11)[...,None]; print('wingless',b,'patch',bl,'places',len(ys),'colour',med.round(2)); return S*(1-m)+F*m
if __name__=='__main__':
    import sys
    for b in sys.argv[1:]:
        import glob; a=np.asarray(Image.open(glob.glob(f'refs/{b}stand_side.*')[0]).convert('RGB'),float)/255; M=np.abs(a-np.median(a[:40].reshape(-1,3),0)).max(2)>.16; l,c=N.label(M); M=N.binary_fill_holes(l==1+np.argmax(N.sum(M,l,range(1,c+1)))); Image.fromarray((paint(a,M,b)*255).astype('uint8')).crop((300,300,2200,1250)).resize((950,475)).save(f'work/bk/wl_{b}.png')
