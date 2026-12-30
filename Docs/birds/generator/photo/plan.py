"""plan.py <bird>: two photos (exactly from above and from below) -> closed mesh with the photos projected on it. Everything is built for the right half and mirrored.
writes free/<bird>_photo/{mesh.npz,Color.png,Normal.png,Rough.png}; coordinates: x right, y forward (metres on the skeleton), z up"""
import sys,os,numpy as np
from PIL import Image
from scipy import ndimage as N
from scipy.spatial import Delaunay
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from birds_photo import CFG
KEY=lambda a:np.where(a[...,0]>=.8*a[...,2],(np.minimum(a[...,0],a[...,2])-a[...,1])/(a.max(2)+.06),0)
import glob; REF=lambda k:max(glob.glob(f'refs/{n}_{k}.jp*g')+[q for q in glob.glob(f'refs/{n}_{k}.png')],key=lambda q:Image.open(q).size[0])
def IM(k):      # small pictures are doubled, all measures are in pixels of the large size
    q=Image.open(REF(k)).convert('RGB'); return np.asarray(q.resize((q.size[0]*2,q.size[1]*2),Image.LANCZOS) if q.size[0]<1500 else q,float)/255
def UNMIX(a,bg,warm=0):      # take the light of the coloured background out of the edges; violet feathers (little red) stay
    bg=np.asarray(bg); s=np.minimum(a[...,0],a[...,2])-a[...,1]; f=np.clip(s/(min(bg[0],bg[2])-bg[1]),0,.9)*np.clip((a[...,0]/(a[...,2]+1e-6)-.7)/.2,0,1)
    return np.clip((a-f[...,None]*bg)/(1-f[...,None]),0,1)
n=sys.argv[1]; C=CFG[n]; AT=int(C.get('atlas',2048)); D=f'free/{n}_photo'; os.makedirs(D,exist_ok=True)
def load(k):
    a=IM(k); mk=KEY(a); e_=np.r_[mk[0],mk[-1]]
    if np.median(e_)>.12:
        m=(mk<C.get('key',.5)*np.median(e_))|(a.max(2)<C.get('dark',0)); m=N.binary_opening(m,iterations=1); l,c=N.label(m); m=l==(1+np.argmax(N.sum(m,l,range(1,c+1))))
        if C.get('despill')==1: a[...,2]=np.minimum(a[...,2],a[...,1]*1.02+.004)
        if C.get('despill',0)>1: a=UNMIX(a,np.median(np.r_[a[0],a[-1]],0),C['despill']==3)
        if C.get('despill')==3:      # birds without blue: the background shines through thin feathers; wings and tail back to grey-brown
            rr,gg,bb=np.moveaxis(a,2,0); Y_,X_1=np.ogrid[:a.shape[0],:a.shape[1]]; o=(abs(X_1-C['cx'])>C['body'])|(Y_>C['tail0']); p=np.clip((bb/(gg+.01)-.82)/.12,0,1)*np.clip((rr/(gg+.01)-1.04)/.1,0,1)*o; a=a*(1-p[...,None])+(a@[.3,.59,.11])[...,None]*np.array([1.1,.99,.86])*p[...,None]
        return a,N.binary_fill_holes(m)
    g=a.mean(2); sat=a.max(2)-a.min(2); hf=abs(g-N.gaussian_filter(g,6)); m=(g<.42)|(sat>.09)|(hf>.035); m=N.binary_closing(m,iterations=3); m=N.binary_fill_holes(m)
    X=abs(np.arange(a.shape[1])-C['cx'])[None]; y=np.arange(a.shape[0])[:,None]; d=N.distance_transform_edt(m); grey=(g>.50)&(sat<.10); m&=~(grey&((X>C['body'])|(d<10))); m=N.binary_opening(m,iterations=1); l,c=N.label(m); m=l==(1+np.argmax(N.sum(m,l,range(1,c+1)))); h=N.binary_fill_holes(m)
    return a,np.where(X>C['body'],m,h)
A,B=load('above'),load('below'); H,Wd=A[1].shape; cx=C['cx']; hw=min(cx,Wd-cx)-1
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
X2=lambda a,b:a[...,0]*b[...,1]-a[...,1]*b[...,0]
def half(a): r=a[:,cx:cx+hw]; l=a[:,cx-hw+1:cx+1][:,::-1]; return r,l
ms=sum(np.asarray(q,float) for k in (A,B) for q in half(k[1]))/4; ms=N.gaussian_filter(ms,1.2); hy=C['neck']; f=N.gaussian_filter(N.median_filter(ms[:hy+20],25),3); w=np.clip((hy+10-np.arange(hy+20))/20,0,1)[:,None]; ms[:hy+20]=ms[:hy+20]*(1-w)+f*w
M=N.binary_fill_holes(ms>.5); ms=np.where(M&(ms<=.5),.6,ms); l,c=N.label(M); M=l==(1+np.argmax(N.sum(M,l,range(1,c+1)))); ms=np.where(N.binary_dilation(M,iterations=3),ms,0)
# outline of the half, simplified
import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
def contour(ms):
    P=np.pad(ms,((0,0),(1,0)),mode='edge'); cs=plt.figure().gca().contour(np.arange(P.shape[1])-1,np.arange(H),P,[.5]); seg=max(cs.allsegs[0],key=len); seg=seg[seg[:,0]>=0]; j=np.argmax(np.linalg.norm(np.diff(seg,axis=0),axis=1)); 
    if np.linalg.norm(seg[0]-seg[-1])<5: seg=np.r_[seg[j+1:],seg[:j+1]]
    if seg[0,1]>seg[-1,1]: seg=seg[::-1]
    plt.close('all'); return seg
seg=contour(ms)
def dp(p,e,far=40):
    keep=np.zeros(len(p),bool); keep[[0,-1]]=1; st=[(0,len(p)-1)]
    while st:
        i,k=st.pop()
        if k-i<2: continue
        v=p[k]-p[i]; L=np.linalg.norm(v)+1e-9; d=abs(X2(v,p[i+1:k]-p[i]))/L if L>1e-6 else np.linalg.norm(p[i+1:k]-p[i],axis=1); q=np.argmax(d)
        if d[q]>e or k-i>far: q+=i+1; keep[q]=1; st+=[(i,q),(q,k)]
    return p[keep]
O=dp(seg,C.get('tol',.9)); O[[0,-1],0]=0; py0,py1=O[0,1],O[:,1].max(); print('outline',len(seg),'->',len(O),'from',py0.round(),'to',py1.round(),'half span',O[:,0].max().round())
ed=N.distance_transform_edt(M); xs=np.arange(M.shape[1]); inside=lambda p,d=0:(ed[np.clip(p[:,1].round().astype(int),0,H-1),np.clip(p[:,0].round().astype(int),0,M.shape[1]-1)]>d)
# side photo: bill to the right; its outline gives the body's highest and lowest line, in the pixels of the other photos
Sd=IM('side'); mg=KEY(Sd); KT_=C.get('key',.5)*np.median(np.r_[mg[0],mg[-1]]); COL=np.median(np.r_[mg[0],mg[-1]])>.12; DK=Sd.max(2)<C.get('dark',0); SM=(mg<KT_)|DK; Sd[...,2]=np.minimum(Sd[...,2],Sd[...,1]*1.02+.004) if C.get('despill')==1 else Sd[...,2]; Sd=UNMIX(Sd,np.median(np.r_[Sd[0],Sd[-1]],0),C['despill']==3) if C.get('despill',0)>1 else Sd; l,c=N.label(N.binary_opening(SM,iterations=2)); SM=l==(1+np.argmax(N.sum(SM,l,range(1,c+1)))); SM=N.binary_fill_holes(SM); xx=np.flatnonzero(SM.any(0)); x1,x0=xx[-1],xx[0]; ks=(x1-x0)/(py1-py0); X_=lambda y:x1-(y-py0)*ks; print('side',x0,x1,'scale %.3f'%ks)
z0=lambda y:np.interp(X_(y),*zip(*C['line'])); yy=np.arange(H,dtype=float); cl=np.clip(X_(yy).round().astype(int),x0,x1); up_=np.array([np.flatnonzero(SM[:,q])[0] for q in cl],float); lo_=np.array([np.flatnonzero(SM[:,q])[-1] for q in cl],float)
for u0,u1 in C['skip']: q=(X_(yy)>u0)&(X_(yy)<u1); lo_[q]=np.interp(yy[q],yy[~q],lo_[~q])
flat=1-ss(C['flat'][0],C['flat'][1],yy); ZU=N.gaussian_filter1d((z0(yy)-up_)/ks,3)*flat+2.; ZL=N.gaussian_filter1d((z0(yy)-lo_)/ks,3)*flat-2.
pr=np.array(C['width'],float); wid=np.array([(np.flatnonzero(~r)[0] if (~r).any() else len(r)) if r[0] else 0 for r in M],float); f=ss(hy-60,hy+10,yy); widc=np.minimum(wid,pr[0,1]*1.12); bw=N.gaussian_filter1d(widc,2)*(1-f)+np.interp(yy,pr[:,0],pr[:,1])*f; bw=np.minimum(bw,np.maximum(wid,1)); BE=C['bodyend']
cols=[np.flatnonzero(M[:,k]) for k in range(M.shape[1])]; xs=np.arange(M.shape[1]); ld=np.array([q[0] if len(q) else np.nan for q in cols]); tr=np.array([q[-1] if len(q) else np.nan for q in cols]); b0=int(C['wing0']); ok=~np.isnan(ld); ld[~ok]=ld[ok][-1]; tr[~ok]=tr[ok][-1]; ld[:b0]=ld[b0]; tr[:b0]=tr[b0]; ld,tr=[N.gaussian_filter1d(q,25) for q in (ld,tr)]; xmax=O[:,0].max(); mn=C.get('sheet',3.)/2
def heights(x,y):
    xi=np.clip(x,0,len(ld)-1); L,R=np.interp(xi,xs,ld),np.interp(xi,xs,tr); ch=np.clip((y-L)/np.maximum(R-L,1),0,1); sp=x/xmax; th=C['thick']*(1-.75*ss(.25,.62,sp)); foil=np.where(ch<.18,np.sqrt(np.clip(1-((.18-ch)/.18)**2,0,1)),1-ss(.18,.62,ch)*.96); camber=C['camber']*np.sin(np.pi*np.clip(ch,0,1)**.8)*(1-.7*ss(.45,.95,sp))
    hw=np.interp(y,yy,bw); out_=ss(1.,1.35,x/np.maximum(hw,1)); on=np.maximum(ss(hy-30,hy+20,y),out_)*(1-ss(C['tail0']-30,C['tail0']+40,y)); mid=camber*on; wt=mid+mn+th*foil*on; wb=mid-mn-th*.45*foil*on
    t=np.clip(x/np.maximum(hw,1),0,1); zu,zl=np.interp(y,yy,ZU),np.interp(y,yy,ZL); hd=1-ss(hy-C.get('rise',140),hy-5,y); zc=(zu+zl)/2*hd+mid*(1-hd); el=np.sqrt(np.maximum(1-t**2.2,0)); foot=np.zeros_like(x)
    for r0,r1,c0,c1,dp_ in C.get('feet',[]): foot=foot+dp_*ss(r0,r0+25,y)*(1-ss(r1-25,r1,y))*np.sqrt(np.maximum(1-((x-(c0+c1)/2)/((c1-c0)/2))**2,0))
    bt=zc+(zu-zc)*el; bb=zc+(zl-zc)*el-foot; k=7.; inb=x<=hw; only=(y<hy-25)&inb
    top=np.where(only,bt,np.where(inb,k*np.logaddexp(wt/k,bt/k),wt)); bot=np.where(only,bb,np.where(inb,-k*np.logaddexp(-wb/k,-bb/k),wb)); thin=top-bot<2*mn; m=(top+bot)/2; top=np.where(thin,m+mn,top); bot=np.where(thin,m-mn,bot); return top,bot,np.where(y<hy+50,zc*(1-out_)+mid*out_,(top+bot)/2)
O0=O
def geom(f_):      # f_: how coarse; upper and lower side always share their points, so that they never cross when the wing bends
    sf,Ef=seg,ed
    if f_>2.5: g_=N.gaussian_filter(np.concatenate([ms[:,:0:-1],ms],1),2.2*f_)[:,ms.shape[1]-1:]; sf=contour(g_); Ef=N.distance_transform_edt(g_>.5)
    inside=lambda p,d=0:(Ef[np.clip(p[:,1].round().astype(int),0,H-1),np.clip(p[:,0].round().astype(int),0,M.shape[1]-1)]>d)
    O=O0 if f_==1 else dp(sf,C.get('tol',.9)*f_**1.7,40*f_); O[[0,-1],0]=0; sy,gx_,gy_=C.get('sy',14)*f_,C.get('gx',38)*f_,C.get('gy',30)*f_
    Y=np.r_[np.arange(py0+2,hy,sy*.6),np.arange(hy,py1-2,sy)]; G=[]; TT=np.sin(np.radians([0,14,28,42,55,67,78,86] if f_==1 else np.linspace(0,86,max(3,int(round(8/f_**.8)))))); TT[-1]=1
    for t in TT: G.append(np.c_[np.interp(Y,yy,bw)*t,Y])
    G=[q[inside(q,2)] for q in G]; gx=np.arange(0,xmax,gx_); gy=np.arange(py0,py1,gy_); q=np.stack(np.meshgrid(gx,gy),-1).reshape(-1,2); q[:,0]+=(np.round((q[:,1]-py0)/gy_)%2)*gx_/2; q=q[q[:,0]>np.interp(q[:,1],yy,bw)+9*f_]; G.append(q[inside(q,2 if f_==1 else gy_*.3)])
    G=np.concatenate(G); V=np.r_[O,G]; _,i=np.unique((V/2.5).round(),axis=0,return_index=True); i=np.unique(np.r_[np.arange(len(O)),i]); V=V[i]; T=Delaunay(V).simplices; c=V[T].mean(1); T=T[inside(c,.5)]; a=X2(V[T[:,1]]-V[T[:,0]],V[T[:,2]]-V[T[:,0]]); T=T[abs(a)>.5]; a=a[abs(a)>.5]; T[a>0]=T[a>0][:,::-1]
    from scipy.sparse import coo_matrix; from scipy.sparse.csgraph import connected_components
    e=np.sort(np.r_[T[:,[0,1]],T[:,[1,2]],T[:,[2,0]]],1); ti=np.tile(np.arange(len(T)),3); o=np.lexsort((e[:,1],e[:,0])); e,ti=e[o],ti[o]; q=np.flatnonzero((e[1:]==e[:-1]).all(1)); lb=connected_components(coo_matrix((np.ones(len(q)),(ti[q],ti[q+1])),shape=(len(T),len(T))),directed=False)[1]; T=T[lb==np.bincount(lb).argmax()]
    e=np.sort(np.r_[T[:,[0,1]],T[:,[1,2]],T[:,[2,0]]],1); eu,ct=np.unique(e,axis=0,return_counts=True); be=eu[ct==1]; ax0=V[:,0]<1e-6; be=be[~ax0[be].all(1)]; rm=np.zeros(len(V),bool); rm[be]=1; q=np.flatnonzero(rm[T].all(1)); c=V[T[q]].mean(1); k=len(V)+np.arange(len(q)); V=np.r_[V,c]; a,b,d=T[q].T; T=np.r_[np.delete(T,q,0),np.c_[a,b,k],np.c_[b,d,k],np.c_[d,a,k]]
    u=np.unique(T); r=np.full(len(V),-1); r[u]=np.arange(len(u)); V=V[u]; T=r[T]; x,y=V.T
    e=np.sort(np.r_[T[:,[0,1]],T[:,[1,2]],T[:,[2,0]]],1); eu,ct=np.unique(e,axis=0,return_counts=True); rim=np.zeros(len(V),bool); axis=x<1e-6; be=eu[ct==1]; be=be[~axis[be].all(1)]; rim[np.unique(be)]=1
    top,bot,zr=heights(x,y); top=np.where(rim,zr,top); bot=np.where(rim,zr,bot)
    # both sides, mirrored: vertex table without doubles
    s=C['span']/2/xmax; nv=len(V); px=lambda z,sg:np.c_[sg*x*s,C['lead'][1]+(C['lead_py']-y)*s,C['z']+z*s]
    tab=[px(top,1),px(bot,1),px(top,-1),px(bot,-1)]; idx=np.zeros((4,nv),int); out=[]; cnt=0
    for g in range(4):
        for q in range(nv):
            if g in(1,3) and rim[q]: idx[g,q]=idx[g-1,q]
            elif g>=2 and axis[q]: idx[g,q]=idx[g-2,q]
            else: idx[g,q]=cnt; out.append(tab[g][q]); cnt+=1
    F=[];U=[]; hx=xmax+6; hy0,hy1=py0-6,py1+6; WV=.73; BU=lambda q:.004+(q-py0+4)/(BE-py0+8)*.80      # atlas: wings and tail below WV, unrolled body above it, beard in the corner
    uv=lambda side:np.c_[(y-hy0)/(hy1-hy0)*.5+(.5 if side else 0),x/hx*WV]
    hwv=np.interp(y,yy,bw); phi=np.arcsin(np.clip(x/np.maximum(hwv,1),0,1))/np.pi; phi=np.where(rim&(x>.8*hwv)&(y<hy),.5,phi); ub=lambda side:np.c_[BU(y),WV+.006+(phi if not side else 1-phi)*(1-WV-.012)]
    isb=((x<=hwv+1.5)&(y<=BE))[T].all(1)
    for g,side,flip in ((0,0,0),(1,1,1),(2,0,1),(3,1,0)): t_=T[:,::-1] if flip else T; b_=isb; F.append(idx[g][t_]); U.append(np.where(b_[:,None,None],ub(side)[t_],uv(side)[t_]))
    if 'beard' in C and f_<3:      # thin blade below the bill
        u0,u1,r1=C['beard']; q=np.linspace(u0,u1,9); yb=py0+(x1-q)/ks; sm=N.binary_opening(mg<.45); jl=np.interp(yb,yy,ZL); zt=jl+5; lowr=np.array([np.flatnonzero(sm[:r1,int(k):int(k)+3].any(1))[-1] for k in q],float); zb=(z0(yb)-lowr)/ks; zb=np.minimum(zb,zt-1); Bv=[];Bt=[]
        for k in range(9):
            for f_ in (0,.5,1): h=zt[k]+(zb[k]-zt[k])*f_; Bv.append((4.5*(1-f_)+.4,yb[k],h)); Bt.append((.83+.16*(q[k]-u0)/(u1-u0),(z0(yb[k])-h*ks)[()] if 0 else z0(yb[k])-h*ks))
        Bv=np.array(Bv); Bt=np.array(Bt); rr0,rr1=Bt[:,1].min()-3,Bt[:,1].max()+3; Bt[:,1]=1-.01-(Bt[:,1]-rr0)/(rr1-rr0)*(1-WV-.02); bf=[]
        for k in range(8):
            for j in range(2): a_,b_,c_,d_=k*3+j,k*3+j+1,k*3+j+4,k*3+j+3; bf+=[(a_,b_,c_),(a_,c_,d_)]
        bf=np.array(bf)
        for sg in (1,-1): f_=bf if sg<0 else bf[:,::-1]; F.append(f_+len(out)); U.append(Bt[f_]); out+=list(np.c_[sg*Bv[:,0]*s,C['lead'][1]+(C['lead_py']-Bv[:,1])*s,C['z']+Bv[:,2]*s])
    F=np.concatenate(F); U=np.concatenate(U); V3=np.array(out); return V3,F,U,locals()
V3,F,U,loc=geom(1); x,y,top,bot,rim,hwv,hx,hy0,hy1,WV,BU,s=[loc[k] for k in ('x','y','top','bot','rim','hwv','hx','hy0','hy1','WV','BU','s')]
if 'beard' in C: rr0,rr1,u0,u1=[loc[k] for k in ('rr0','rr1','u0','u1')]
LO={}
for k_,want in enumerate((5000,2200,900,400),1):
    a_,b_=1.02,14.
    for _ in range(11):
        m_=(a_*b_)**.5; g_=geom(m_)
        if len(g_[1])>want: a_=m_
        else: b_=m_; best=g_
    LO.update({f'V{k_}':best[0],f'F{k_}':best[1],f'U{k_}':best[2]}); print('LOD',k_,len(best[1]),'coarse %.2f'%b_)
np.savez(D+'/mesh.npz',V=V3,F=F,U=U,piece=np.zeros(len(V3),int),sc=s,**LO)
vol=np.einsum('ij,ij->i',V3[F[:,0]],np.cross(V3[F[:,1]],V3[F[:,2]])).sum()/6; print('mesh',len(V3),'tris',len(F),'volume l %.3f (must be positive)'%(vol*1000),V3.min(0).round(3),V3.max(0).round(3))
OKP=[]
for k in (A,B): q=half(k[0])[0]; g_=q.mean(2); OKP.append(~((g_>.55)&(q.max(2)-q.min(2)<.10)&(np.arange(M.shape[1])[None]>bw[:,None]+2)&(not COL))&((KEY(q)<.12)|(q.max(2)<C.get('dark',0))|(COL&(ed>25))))
# atlas: left half the upper side, right half the lower side; along the bird to the right, along the wing upwards
def atlas(img,w_i):
    r,l=half(img); w=C.get('side','r'); q=r if w=='r' else l; er=N.binary_erosion(M&OKP[w_i],iterations=C.get('erode',4),border_value=1); i=N.distance_transform_edt(~er,return_distances=False,return_indices=True); q=q[i[0],i[1]]
    v,u_=np.meshgrid((AT-1-np.arange(AT)+.5)/AT/WV*hx,hy0+(np.arange(AT//2)+.5)/(AT//2)*(hy1-hy0),indexing='ij'); return np.dstack([N.map_coordinates(q[...,c],[u_,v],order=1,mode='nearest') for c in range(q.shape[2])])
def fill(img,m,k): er=N.binary_erosion(m,iterations=k,border_value=1); i=N.distance_transform_edt(~er,return_distances=False,return_indices=True); return img[i[0],i[1]]
def smp(img,r,c): return np.dstack([N.map_coordinates(img[...,q],[r,c],order=1,mode='nearest') for q in range(3)])
col=np.concatenate([atlas(A[0],0),atlas(B[0],1)],1)
hb=int(AT*(1-WV)); w_=int(AT*.815); v,u_=np.meshgrid(1-(np.arange(hb)+.5)/AT,(np.arange(w_)+.5)/AT,indexing='ij'); yt=np.clip((u_-.004)/.80*(BE-py0+8)+py0-4,py0,BE); ph=np.clip((v-WV-.006)/(1-WV-.012),0,1); lowside=ph>.5; an=np.where(lowside,1-ph,ph)*np.pi; hwt=np.interp(yt,yy,bw); xt=np.sin(an)*hwt; tp,bo,_=heights(xt.ravel(),yt.ravel()); zt=np.where(lowside,bo.reshape(xt.shape),tp.reshape(xt.shape))
FA,FB=[fill(half(k[0])[0],M&OKP[j],C.get('erode',4)) for j,k in enumerate((A,B))]; FS=fill(Sd,SM&((mg<min(.05,KT_)) if not COL else (mg<KT_*.75)|DK|(N.distance_transform_edt(SM)>25)),5); TP=[np.flatnonzero(half(k[1])[0][:,:6].any(1))[0] for k in (A,B)]; print('bill tips',TP,py0.round()); ya,yb_=[np.where(yt<hy,hy-(hy-yt)*(hy-q)/(hy-py0),yt) for q in TP]; ctop,cbot=smp(FA,ya,xt),smp(FB,yb_,xt); csd=smp(FS,z0(yt)-zt*ks,X_(yt))
hd=1-ss(C['blend'][0],C['blend'][1],yt); sw=np.where(lowside,ss(C['turn'][0],C['turn'][1],np.degrees(an)),ss(C.get('crown',(22,36))[0],C.get('crown',(22,36))[1],np.degrees(an))); under=lowside*ss(-22,-40,zt)*ss(C['turn'][0]+4,C['turn'][1]+6,np.degrees(an))*(1-ss(BE-200,BE-90,yt)); w=(hd*sw+(1-hd)*under)[...,None]; base=np.where(lowside[...,None],cbot,ctop); gain=np.array(C.get('gain',(1,1,1))); col[:hb,:w_]=base*(1-w)+csd*gain*w
if 'beard' in C:
    q0,q1=int(AT*.825),AT; v,u_=np.meshgrid(1-(np.arange(hb-8)+.5)/AT,(np.arange(q0,q1)+.5)/AT,indexing='ij'); rw=rr0+(1-.01-v)/(1-WV-.02)*(rr1-rr0); cc=u0+(u_-.83)/.16*(u1-u0); col[:hb-8,q0:q1]=smp(fill(Sd,(mg<.02)&SM,1),rw,cc)
Image.fromarray((np.clip(col,0,1)*255+.5).astype('uint8')).save(D+'/Color.png')
g=col.mean(2); h=N.gaussian_filter(g,1)-N.gaussian_filter(g,12); k_=C.get('relief',2.2); dx=-N.sobel(h,1)*k_; dy=N.sobel(h,0)*k_; nz=np.sqrt(1+dx*dx+dy*dy); Image.fromarray((np.dstack([dx/nz*.5+.5,dy/nz*.5+.5,1/nz*.5+.5])*255+.5).astype('uint8')).save(D+'/Normal.png')
ro=np.clip(.72-(N.gaussian_filter(g,2)-.3)*.15,.5,.85); Image.fromarray((np.dstack([ro]*3)*255).astype('uint8')).save(D+'/Rough.png'); print('ok')
q=(x>250)&((bot<-15)|(top>45)); print('odd wing heights',[(int(a),int(b),round(float(c)),round(float(d))) for a,b,c,d in zip(x[q],y[q],top[q],bot[q])][:12])
