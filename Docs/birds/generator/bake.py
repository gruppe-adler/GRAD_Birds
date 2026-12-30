import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import birdmesh as B, numpy as np
def bake(name,R):
    pos=np.full((R,R,3),np.nan); nor=np.zeros((R,R,3)); isl=np.full((R,R),-1); k0=0
    for si,(P,I,U,N) in enumerate(B.load(name)):
        # islands: connected parts of the mesh by index
        par=np.arange(len(P))
        def f(a):
            while par[a]!=a: par[a]=par[par[a]]; a=par[a]
            return a
        for a,b,c in I: par[f(a)]=f(b); par[f(b)]=f(c)
        lab=np.array([f(i) for i in range(len(P))]); ul={v:i for i,v in enumerate(sorted(set(lab)))}
        X=U*R-.5
        for t in I:
            p=X[t]; x0,y0=np.maximum(np.floor(p.min(0)).astype(int),0); x1,y1=np.minimum(np.ceil(p.max(0)).astype(int),R-1)
            if x1<x0 or y1<y0: continue
            gx,gy=np.meshgrid(np.arange(x0,x1+1),np.arange(y0,y1+1)); d=(p[1,1]-p[2,1])*(p[0,0]-p[2,0])+(p[2,0]-p[1,0])*(p[0,1]-p[2,1])
            if abs(d)<1e-9: continue
            a=((p[1,1]-p[2,1])*(gx-p[2,0])+(p[2,0]-p[1,0])*(gy-p[2,1]))/d; b=((p[2,1]-p[0,1])*(gx-p[2,0])+(p[0,0]-p[2,0])*(gy-p[2,1]))/d; c=1-a-b
            m=(a>-.02)&(b>-.02)&(c>-.02); w=np.stack([a,b,c],-1)[m]
            pos[gy[m],gx[m]]=w@P[t]; nor[gy[m],gx[m]]=w@N[t]; isl[gy[m],gx[m]]=k0+ul[lab[t[0]]]
        k0+=len(ul)
    return pos,nor,isl
if __name__=='__main__':
    for n,R in (('pigeon',1024),('gull',1024)):
        p,q,i=bake(n,R); np.savez_compressed(f'{B.S}/tex/{n}_bake.npz',pos=p,nor=q,isl=i); print(n,np.isfinite(p[...,0]).mean(),i.max()+1)
        for k in range(i.max()+1):
            m=i==k
            if m.sum()<300: continue
            ys,xs=np.nonzero(m); P=p[m]; print(k,m.sum(),'uv',xs.min(),ys.min(),xs.max(),ys.max(),'x %.3f..%.3f y %.3f..%.3f z %.3f..%.3f'%(P[:,0].min(),P[:,0].max(),P[:,1].min(),P[:,1].max(),P[:,2].min(),P[:,2].max()),'ny %.2f'%q[m][:,1].mean())
