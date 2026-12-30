"""breast.py <bird>...: smooths the steps that the feather tips of the side picture leave on breast and belly of a standing bird.
Works on free/<bird>_stand/mesh.npz (all levels), keeps mesh.raw.npz; texture coordinates, head, tail and legs stay."""
import sys,os,numpy as np; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from stand_cfg import CFG
from scipy.spatial import cKDTree
S1,S2=.075,.42      # reach along the body (share of its length) and around it (radian)
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
def steps(P,F,m):      # how much neighbouring faces tilt against each other along the middle of the breast, degrees
    T=P[F]; n=np.cross(T[:,1]-T[:,0],T[:,2]-T[:,0]); a=np.linalg.norm(n,axis=1); n/=a[:,None]+1e-15; e=np.sort(np.r_[F[:,:2],F[:,1:],F[:,[2,0]]],1); f=np.tile(np.arange(len(F)),3); o=np.lexsort(e.T); e,f=e[o],f[o]; k=np.flatnonzero((e[1:]==e[:-1]).all(1)); c=(n[f[k]]*n[f[k+1]]).sum(1).clip(-1,1); w=m[e[k]].min(1)>.8; return np.degrees(np.arccos(c[w]))
for b in sys.argv[1:]:
    d=f'free/{b}_stand/'; raw=d+'mesh.raw.npz'
    if not os.path.exists(raw): os.replace(d+'mesh.npz',raw) if not os.path.exists(d+'mesh.npz.keep') else 0
    z=dict(np.load(raw,allow_pickle=True)); C=CFG[b]; sc=float(z['sc']); T=lambda p:np.array([(p[0]-C['leg']['ankle'][0])*sc+C['foot'],(C['sole']-p[1])*sc]); J=C['joints']; nk,hd=T(J['neck']),T(J['head']); r=np.linalg.norm(hd-nk); t0=(J['tail'][0]-C['leg']['ankle'][0])*sc+C['foot']; pv=T(J['pelvis']); txt=[]
    for i in ('','1','2'):
        V,F,K=z['V'+i].astype(float),z['F'+i],z['K'+i]; body=K==0; W=V[body][:,0].ptp() if hasattr(V,'ptp') else np.ptp(V[body][:,0])
        m=body*(1-ss(hd[1]-.75*r,hd[1]-.35*r,V[:,2]))*ss(t0,t0+.6*(pv[0]-t0) if pv[0]>t0 else t0+.02,V[:,1])
        if 'breast_to' in CFG[b]: c_=CFG[b]; sc_=c_['length']/2163.; f_=lambda x:(x-c_['leg']['ankle'][0])*sc_+c_['foot']; m=m*(1-ss(f_(c_['breast_to'][0]),f_(c_['breast_to'][1]),V[:,1]))      # the bill keeps its hook
        ax=pv+(nk-pv)*np.clip(((V[:,1:]-pv)@(nk-pv))/((nk-pv)@(nk-pv)),0,1.3)[:,None]; q=V[:,1:]-ax; nrm=np.array([nk[1]-pv[1],-(nk[0]-pv[0])]); nrm/=np.linalg.norm(nrm); m*=ss(0,.12*W,q@nrm)          # only the side below and in front of the body axis
        rr=np.hypot(V[:,0],q@nrm); ph=np.arctan2(V[:,0],q@nrm); al=(V[:,1:]-pv)@(nk-pv)/np.linalg.norm(nk-pv); len_=np.linalg.norm(hd-pv)
        if i=='': g=np.flatnonzero(body&(np.abs(ph)<2.2)); ref=(al[g],ph[g],rr[g]); tree=cKDTree(np.c_[al[g]/(S1*len_),ph[g]/S2])
        Vo=V; Y=V.copy()
        e=np.unique(np.sort(np.r_[F[:,:2],F[:,1:],F[:,[2,0]]],1),axis=0); deg=np.maximum(np.bincount(e.ravel(),minlength=len(V)),1)[:,None]          # skin that was folded over a notch slides flat
        for t in range({'':20,'1':10,'2':3}[i]):
            g=np.zeros_like(Y); [np.add.at(g,e[:,j],Y[e[:,1-j]]) for j in (0,1)]; Y+=.5*(m*(deg[:,0]>1))[:,None]*(g/deg-Y)
        V=Y
        ax=pv+(nk-pv)*np.clip(((V[:,1:]-pv)@(nk-pv))/((nk-pv)@(nk-pv)),0,1.3)[:,None]; q=V[:,1:]-ax; rr=np.hypot(V[:,0],q@nrm); ph=np.arctan2(V[:,0],q@nrm); al=(V[:,1:]-pv)@(nk-pv)/np.linalg.norm(nk-pv)
        X=V.copy(); nr=rr.copy()
        for v in np.flatnonzero(m>.01):       # local curved surface through the finest level, robust against the tips
            h=np.array(tree.query_ball_point([al[v]/(S1*len_),ph[v]/S2],2.6)); da=(ref[0][h]-al[v])/(S1*len_); dp=(ref[1][h]-ph[v])/S2; w=np.exp(-(da**2+dp**2)/2); y=ref[2][h]; A=np.c_[np.ones(len(h)),da,dp,da*da,dp*dp,da*dp]
            if len(h)<20: continue
            u=w
            for _ in range(3): c,*_x=np.linalg.lstsq(A*u[:,None],y*u,rcond=None); e=np.abs(A@c-y); u=w/(1+(e/(np.median(e)*2+1e-6))**2)
            nr[v]=c[0]
        k=(m>.01)&(rr>1e-5); f=1+m[k]*(nr[k]/rr[k]-1); X[k,0]=V[k,0]*f; ax_=ax+np.outer(((V[:,1:]-ax)@((nk-pv)/np.linalg.norm(nk-pv))),(nk-pv)/np.linalg.norm(nk-pv)); X[k,1:]=ax_[k]+(V[k,1:]-ax_[k])*f[:,None]
        V=Vo; a0,a1=steps(V,F,m),steps(X,F,m)
        if i and len(a0) and np.percentile(a1,98)>np.percentile(a0,98): X=V; txt.append(i+': kept')
        if len(a0): txt.append('%s: tilt %.0f->%.0f deg, moved %.1f mm'%(i or 0,np.percentile(a0,98),np.percentile(a1,98),1000*np.linalg.norm(X-V,axis=1).max()))
        z['V'+i]=X.astype(z['V'+i].dtype)
    np.savez_compressed(d+'mesh.npz',**z); print(b,'; '.join(txt))
