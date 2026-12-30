"""stand.py <bird> : standing bird from <bird>stand_{side,front,above}. Outline of the side picture = the two flanks, pictures from the front and above give the width.
Writes free/<bird>_stand/{mesh.npz,Color.png,Normal.png,Rough.png}. Needs uv from stand_uv.py (Blender) in a second pass: stand.py <bird> geo | tex"""
import sys,os,glob,numpy as np
from PIL import Image,ImageDraw
from scipy import ndimage as N
from scipy.spatial import Delaunay
import scipy.sparse as sp; from scipy.sparse.linalg import spsolve; from scipy.sparse.csgraph import connected_components
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from stand_cfg import CFG
import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
b,step=sys.argv[1:3]; C=CFG[b]; D=f'free/{b}_stand'; os.makedirs(D,exist_ok=True); AT=2048
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1)); X2=lambda a,b:a[...,0]*b[...,1]-a[...,1]*b[...,0]
def pic(k):
    a=np.asarray(Image.open(glob.glob(f'refs/{b}stand_{k}.*')[0]).convert('RGB'),float)/255; bg=np.median(np.r_[a[0],a[-1]],0); s=np.minimum(a[...,0],a[...,2])-a[...,1]; key=np.where(a[...,0]>=.72*a[...,2],s/(a.max(2)+.06),0); K=np.median(np.r_[key[0],key[-1]])
    m=(key<.5*K)|(a.max(2)<C.get('dark',.12)); m=N.binary_opening(m,iterations=1); l,c=N.label(m); m=N.binary_fill_holes(l==1+np.argmax(N.sum(m,l,range(1,c+1))))
    f=np.clip(s/(min(bg[0],bg[2])-bg[1]),0,.9); warm=np.clip((a[...,0]/(a[...,2]+1e-6)-.7)/.2,0,1); f=f*warm*(1 if not C.get('blue') else ss(8,2,N.distance_transform_edt(m)))      # blue and violet birds: only the edge
    a=np.clip((a-f[...,None]*bg)/(1-f[...,None]),0,1)
    if C.get('despill',1): lim=a[...,1]*1.0+.02; e=ss(26,8,N.distance_transform_edt(m)); over=np.clip(np.minimum(a[...,0]-a[...,1]*1.35-.03,a[...,2]-lim),0,1); a[...,2]-=over*e; a[...,0]-=over*e*.8
    return a,m
S,MS=pic('side'); Fp,MF=pic('front'); Ap,MA=pic('above'); H,W=MS.shape
def poly(ps):
    q=Image.new('L',(W,H)); d=ImageDraw.Draw(q); [d.polygon([tuple(p) for p in r],fill=1) for r in ps]; return np.asarray(q)>0
BM=MS&~poly(C['cut']); 
if 'add' in C: BM|=poly(C['add'])
l,c=N.label(BM); BM=N.binary_fill_holes(l==1+np.argmax(N.sum(BM,l,range(1,c+1)))); sm=N.gaussian_filter(BM.astype(float),2.2); BM=sm>.5
xx=np.flatnonzero(BM.any(0)); x0,x1=C.get('tailx',xx[0]),xx[-1]; sole=C['sole']; top=np.flatnonzero(MS.any(1))[0]
# widths of the other pictures, brought to the pixels of the side picture
wf=lambda M,ax:np.where(M.any(ax),(M.argmax(ax)*-1.+0),0)
def halfw(M,closed):      # half width per row, and the middle column
    M=N.binary_closing(np.pad(M,60),iterations=50)[60:-60,60:-60] if closed else M; r=np.flatnonzero(M.any(1)); lo=np.array([np.flatnonzero(M[k])[0] for k in r],float); hi=np.array([np.flatnonzero(M[k])[-1] for k in r],float); return r,(hi-lo)/2,np.median((hi+lo)/2)
MA2=MA.copy(); r,h,cxA=halfw(MA,0); 
for q0,q1,lim in C.get('above_feet',[]): MA2[q0:q1,:int(cxA-lim)]=0; MA2[q0:q1,int(cxA+lim):]=0      # feet that stick out at the sides
rA,hA,cxA=halfw(MA2,1); aT,aE=rA[0],rA[-1]; kA=(x1-x0)/(aE-aT); toA=lambda x:np.interp(x,*C['mapA']) if 'mapA' in C else aT+(x1-x)/kA
MF2=MF.copy(); MF2[C['front_feet']:]=0; rF,hF,cxF=halfw(MF2,1); fT=rF[0]; fS=np.flatnonzero(MF.any(1))[-1]; kF=(sole-top)/(fS-fT); toF=lambda y:np.interp(y,*C['mapF']) if 'mapF' in C else fT+(y-top)/kF
print('scale above %.3f front %.3f'%(kA,kF),'body',x0,x1,'top',top,'middle',cxA,cxF)
Wa=N.gaussian_filter1d(np.interp(toA(np.arange(W)),rA,hA*kA),4); Wf=N.gaussian_filter1d(np.interp(toF(np.arange(H)),rF,hF*kF),4)
# thickness: a membrane blown up inside the outline, scaled to the widths
q=4; sb=BM[::q,::q]; idx=np.full(sb.shape,-1); idx[sb]=np.arange(sb.sum()); yy,xq=np.nonzero(sb); n=len(yy); rows=[np.arange(n)]; cols=[np.arange(n)]; val=[np.full(n,4.)]
for dy,dx in ((0,1),(0,-1),(1,0),(-1,0)): j=idx[np.clip(yy+dy,0,sb.shape[0]-1),np.clip(xq+dx,0,sb.shape[1]-1)]; k=j>=0; rows.append(np.arange(n)[k]); cols.append(j[k]); val.append(np.full(k.sum(),-1.))
u=spsolve(sp.csc_matrix((np.concatenate(val),(np.concatenate(rows),np.concatenate(cols)))),np.full(n,float(q*q))); I=np.zeros(sb.shape); I[sb]=np.sqrt(np.maximum(2*u,0))
mx=np.maximum(I.max(0),1); sx=np.arange(sb.shape[1])*q; ka=N.gaussian_filter1d(np.interp(sx,np.arange(W),Wa)/mx,5); T=np.minimum(mx[None]*ka[None]*(I/mx[None])**C.get('round',.8),np.interp(sx,np.arange(W),Wa)[None])
for _ in range(2): my=np.maximum(T.max(1),1); sy=np.arange(sb.shape[0])*q; T=T*np.minimum(N.gaussian_filter1d(np.minimum(np.interp(sy,np.arange(H),Wf)/my,1),3),1)[:,None]
T=np.where(sb,N.gaussian_filter(T,1.2),0); PR=[(int(y*q),int(T[y].max()),int(np.interp(y*q,np.arange(H),Wf))) for y in range(0,sb.shape[0],12)]; print('rows',PR) if 'dbg' in sys.argv else 0; print('widest',T.max().round(),'above',Wa.max().round(),'front',Wf.max().round())
thick=lambda x,y:N.map_coordinates(T,[y/q,x/q],order=1,mode='nearest')
sc=C['length']/(x1-x0)      # m per pixel at scale 1
def contour(m_):
    cs=plt.figure().gca().contour(np.arange(W),np.arange(H),m_,[.5]); g=max(cs.allsegs[0],key=len); plt.close('all'); return g[:-1]
def dp(p,e,far):
    p=np.r_[p,p[:1]]; keep=np.zeros(len(p),bool); keep[[0,len(p)//2,-1]]=1; st=[(0,len(p)//2),(len(p)//2,len(p)-1)]
    while st:
        i,k=st.pop()
        if k-i<2: continue
        v=p[k]-p[i]; L=np.linalg.norm(v)+1e-9; d=abs(X2(v,p[i+1:k]-p[i]))/L; j=np.argmax(d)
        if d[j]>e or k-i>far: j=j+i+1 if d[j]>e else (i+k)//2; keep[j]=1; st+=[(i,j),(j,k)]
    return p[keep][:-1]
def tube(P,Rw,Rh,n,up):      # P: centre line, Rw/Rh: half sizes sideways and across, rings of n points
    P=np.array(P,float); d=np.gradient(P,axis=0); d/=np.linalg.norm(d,axis=1)[:,None]; w=np.cross(d,np.array(up,float)); w/=np.linalg.norm(w,axis=1)[:,None]; v=np.cross(w,d); t=np.linspace(0,2*np.pi,n,endpoint=False); return P[:,None]+w[:,None]*(np.cos(t)[None,:,None]*np.array(Rw)[:,None,None])+v[:,None]*(np.sin(t)[None,:,None]*np.array(Rh)[:,None,None])
legs=C['leg']; toe=C['toe']
def geom(f):      # f: 1 = finest
    g=N.gaussian_filter(BM.astype(float),1.5*f); O=dp(contour(g),.8*f**1.5,30*f); E=N.distance_transform_edt(g>.5); st_min=6*f; st=C.get('grid',26)*f; gx=np.arange(x0,x1,st); gy=np.arange(0,H,st*.87); G=np.stack(np.meshgrid(gx,gy),-1).reshape(-1,2).astype(float); G[:,0]+=(np.round(G[:,1]/(st*.87))%2)*st/2; e_=E[np.clip(G[:,1].astype(int),0,H-1),np.clip(G[:,0].astype(int),0,W-1)]; G=G[e_>st*.45]
    # rows of points just inside the rim, where the surface turns
    c=O; nx=np.roll(c,-1,0)-np.roll(c,1,0); nx=np.c_[-nx[:,1],nx[:,0]]/np.linalg.norm(nx,axis=1)[:,None]; ex=[]
    for d in (3,9,19):
        for sg in (1,-1):
            p=c+nx*sg*d*max(1,f*.7); e_=E[np.clip(p[:,1].astype(int),0,H-1),np.clip(p[:,0].astype(int),0,W-1)]; ex.append(p[abs(e_-d*max(1,f*.7))<1.6])
        if f>3: break
    V=np.r_[c,np.concatenate(ex),G]; _,i=np.unique((V/(2*f)).round(),axis=0,return_index=True); i=np.unique(np.r_[np.arange(len(c)),i]); V=V[i]; Tq=Delaunay(V).simplices; m=V[Tq].mean(1); Tq=Tq[(g>.5)[np.clip(m[:,1].round().astype(int),0,H-1),np.clip(m[:,0].round().astype(int),0,W-1)]]; a=X2(V[Tq[:,1]]-V[Tq[:,0]],V[Tq[:,2]]-V[Tq[:,0]]); Tq=Tq[abs(a)>.4]; a=a[abs(a)>.4]; Tq[a>0]=Tq[a>0][:,::-1]
    for _ in range(4):
        e=np.sort(np.r_[Tq[:,[0,1]],Tq[:,[1,2]],Tq[:,[2,0]]],1); eu,iv,ct=np.unique(e,axis=0,return_inverse=True,return_counts=True); iv=iv.ravel(); nt=len(Tq); o=np.argsort(iv,kind='stable'); st=np.cumsum(np.r_[0,ct[:-1]])[ct==2]; g_=sp.coo_matrix((np.ones(len(st)),(o[st]%nt,o[st+1]%nt)),(nt,nt)); lb=connected_components(g_,False)[1]; Tq=Tq[lb==np.argmax(np.bincount(lb))]
        e=np.sort(np.r_[Tq[:,[0,1]],Tq[:,[1,2]],Tq[:,[2,0]]],1); eu,ct=np.unique(e,axis=0,return_counts=True); bc=np.bincount(eu[ct==1].ravel(),minlength=len(V)); pin=np.flatnonzero(bc>2)      # points where two parts only touch
        if len(pin)==0: break
        Tq=Tq[~(np.isin(Tq,pin).any(1)&(E[np.clip(V[Tq].mean(1)[:,1].astype(int),0,H-1),np.clip(V[Tq].mean(1)[:,0].astype(int),0,W-1)]<st_min))]
    e=np.sort(np.r_[Tq[:,[0,1]],Tq[:,[1,2]],Tq[:,[2,0]]],1); eu,ct=np.unique(e,axis=0,return_counts=True); rim=np.zeros(len(V),bool); rim[np.unique(eu[ct==1])]=1
    k=np.flatnonzero(rim[Tq].all(1)); m=V[Tq[k]].mean(1); j=len(V)+np.arange(len(k)); a_,b_,d_=Tq[k].T; V=np.r_[V,m]; rim=np.r_[rim,np.zeros(len(k),bool)]; Tq=np.r_[np.delete(Tq,k,0),np.c_[a_,b_,j],np.c_[b_,d_,j],np.c_[d_,a_,j]]
    u_=np.unique(Tq); r=np.full(len(V),-1); r[u_]=np.arange(len(u_)); V=V[u_]; rim=rim[u_]; Tq=r[Tq]; return V,Tq,rim,np.where(rim,0,np.maximum(thick(V[:,0],V[:,1]),1.))
def parts(f):      # legs and toes: list of (points grid ring x n x 3, uv grid, kind)
    nr=max(4,int(round(12/f**.7))); out=[]; L=np.array(legs['side'],float); FR=np.array(legs['front'],float); ys=np.linspace(L[0,0],L[-1,0],max(5,int(round(18/f)))) ; xa,xb=[np.interp(ys,L[:,0],L[:,k]) for k in (1,2)]; fy=toF(ys); fa,fb=[np.interp(fy,FR[:,0],FR[:,k]) for k in (1,2)]; cx_=(fa+fb)/2-cxF; off=abs(cx_)*kF; P=np.c_[off,(xa+xb)/2,ys]; out.append(('leg',tube(P,(fb-fa)/2*kF,(xb-xa)/2,nr,(0,1,0)),(ys-L[0,0])/(L[-1,0]-L[0,0])))
    ax,ay,ox=legs['ankle'][0],legs['ankle'][1],off[-1]
    for name,ang,ln in toe['toes']:
        R=toe['r']*(.85 if name=='LegDigit32' else 1); t=np.linspace(0,1,max(4,int(round(9/f**.7)))); s_=t*ln; an=np.radians(ang); cl=toe['claw']; r_=R*(1-.35*t)*np.where(t>1-cl,np.sqrt(np.maximum(1-np.maximum(t-1+cl,0)/cl,0))*.62+.04,1); lift=np.where(t<.18,np.maximum(1-t/.18,0)**1.5*(sole-ay-R),0)+np.where(t>1-cl,np.sin((t-1+cl)/cl*np.pi)*R*.5,0); z=sole-r_-lift; out.append((name,tube(np.c_[ox+np.sin(an)*s_,ax+np.cos(an)*s_,z],r_,r_,max(4,nr-3),(0,0,-1)),t))
    if 'streamer' in C: q_=np.array(C['streamer']['line'],float); t=np.linspace(0,1,max(4,int(round(9/f**.5)))); g=[np.interp(t,np.linspace(0,1,len(q_)),q_[:,k]) for k in range(4)]; out.append(('streamer',tube(np.c_[g[0],g[1],g[2]],g[3],g[3]*.25+1,max(4,nr-4),(0,0,1)),t))
    return out
def assemble(f):
    V,Tq,rim,th=geom(f); n=len(V); idx=np.arange(n); m2=np.where(rim,idx,0); k=np.flatnonzero(~rim); m2[k]=n+np.arange(len(k)); P=np.r_[np.c_[th,V],np.c_[-th[k],V[k]]]; F=np.r_[Tq,m2[Tq][:,::-1]]; own=[None]*len(P); PL=[('body',V,Tq)]; tri=[F]; UVs=[np.r_[V,V[k]]]; kind=[np.zeros(len(P),int)]; names=['body']; base=len(P)
    for sg in (1,-1):
        for name,G,t in parts(f):
            r,m,_=G.shape; Q=G.reshape(-1,3)*[sg,1,1]; c0,c1=[G[i].mean(0)*[sg,1,1] for i in (0,-1)]; Q=np.r_[Q,[c0,c1]]; a=np.arange(r-1)[:,None]*m+np.arange(m)[None]; b_=np.arange(r-1)[:,None]*m+(np.arange(m)[None]+1)%m; f1=np.stack([a,b_,b_+m],-1).reshape(-1,3); f2=np.stack([a,b_+m,a+m],-1).reshape(-1,3); j=np.arange(m); cap=np.r_[np.c_[np.full(m,r*m),(j+1)%m,j],np.c_[np.full(m,r*m+1),(r-1)*m+j,(r-1)*m+(j+1)%m]]; fa=np.r_[f1,f2,cap]; v0=Q[fa]; vol=np.einsum('ij,ij->i',v0[:,0]-Q.mean(0),np.cross(v0[:,1]-Q.mean(0),v0[:,2]-Q.mean(0))).sum(); fa=fa if vol<0 else fa[:,::-1]
            an=np.r_[np.tile(np.linspace(0,1,m,endpoint=False),r),[.5,.5]]; tt=np.r_[np.repeat(t,m),[0,1]]; names.append(('L' if sg<0 else 'R')+':'+name); P=np.r_[P,Q]; tri.append(fa+base); UVs.append(np.c_[an,tt]); kind.append(np.full(len(Q),len(names)-1)); base+=len(Q)
    F=np.concatenate(tri); return P,F,np.concatenate(UVs),np.concatenate(kind),names,V,Tq,rim,th
world=lambda P:np.c_[P[:,0]*sc,(P[:,1]-legs['ankle'][0])*sc+C['foot'],(sole-P[:,2])*sc]
if step=='geo':
    P,F,uv,kind,names,V,Tq,rim,th=assemble(1); Q=world(P); v=Q[F]; print('tris',len(F),'volume l %.3f'%(np.einsum('ij,ij->i',v[:,0],np.cross(v[:,1],v[:,2])).sum()/6*1000),Q.min(0).round(3),Q.max(0).round(3))
    Vh=np.c_[th,V]; np.savez(D+'/half.npz',V=world(Vh),F=Tq,P2=V)
if step=='tex':
    z=np.load(D+'/half_uv.npz'); V2,TH,UVH=z['P2'],z['F'],z['U']      # flank: uv per point, already packed into 0..1 x 0..FL
    FL=float(z['top']); from matplotlib.tri import Triangulation,LinearTriInterpolator
    # uv of any point of the flank: linear in the triangles of the finest version, beyond the edge the nearest point
    from scipy.spatial import cKDTree
    tr=Triangulation(V2[:,0],V2[:,1],TH); fi=tr.get_trifinder(); kd=cKDTree(V2)
    def uvb(p):
        t=fi(p[:,0],p[:,1]); r=np.empty((len(p),2)); ok=t>=0; a,b_,c_=[V2[TH[t[ok],i]] for i in range(3)]; d=X2(b_-a,c_-a); w1=X2(p[ok]-a,c_-a)/d; w2=X2(b_-a,p[ok]-a)/d; r[ok]=UVH[TH[t[ok],0]]*(1-w1-w2)[:,None]+UVH[TH[t[ok],1]]*w1[:,None]+UVH[TH[t[ok],2]]*w2[:,None]; i=kd.query(p[~ok])[1]; r[~ok]=UVH[i]; return r
    # charts of legs and toes in the strip above
    def build(f):
        P,F,uv,kind,names,V,Tq,rim,th=assemble(f); kf=kind[F[:,0]]; U=np.zeros((len(F),3,2)); q_=kf==0; U[q_]=uvb(uv[F[q_]].reshape(-1,2)).reshape(-1,3,2)
        for i,nm in enumerate(names[1:],1):
            q_=kf==i; w=uv[F[q_]].copy(); s_=w[...,0]; wide=(s_.max(1)-s_.min(1))>.5; s_[wide]=np.where(s_[wide]<.5,s_[wide]+1,s_[wide]); cp=F[q_]>=0; leg=nm.endswith(':leg')
            if nm.endswith('streamer'): U[q_]=uvb((np.array(C['streamer']['at'])+w.reshape(-1,2)*[8,60]).astype(float)).reshape(-1,3,2); continue
            a0,a1=(.004,.30) if leg else (.31,.56); y0,y1=FL+.008,.996; U[q_]=np.stack([a0+(a1-a0)*w[...,1],y0+(y1-y0)*np.clip(w[...,0],0,1)],-1)
        return world(P),F,U,kind,names
    out={}; Q,F,U,kind,names=build(1); out.update(V=Q,F=F,U=U,K=kind,names=names); print('LOD0',len(F))
    for k,want in enumerate((5000,2200,900,420),1):
        r_=(len(F)/want)**.5; lo,hi=max(1.02,.6*r_),2.6*r_; best=None
        for _ in range(6):
            m=(lo*hi)**.5; g=build(m)
            if len(g[1])>want: lo=m
            else: hi=m; best=g
        if best is None: best=build(hi)
        out.update({f'V{k}':best[0],f'F{k}':best[1],f'U{k}':best[2],f'K{k}':best[3]}); print('LOD',k,len(best[1]))
    np.savez(D+'/mesh.npz',sc=sc,**out)
    # colours of the flank: position and direction of every texel
    th=np.r_[thick(V2[:,0],V2[:,1])]; e=np.sort(np.r_[TH[:,[0,1]],TH[:,[1,2]],TH[:,[2,0]]],1); eu,ct=np.unique(e,axis=0,return_counts=True); th[np.unique(eu[ct==1])]=0; P3=np.c_[th,V2]; fn=np.cross(P3[TH[:,1]]-P3[TH[:,0]],P3[TH[:,2]]-P3[TH[:,0]]); fn*=np.sign(np.median(fn[:,0])); vn=np.zeros_like(P3); [np.add.at(vn,TH[:,i],fn) for i in range(3)]; vn/=np.linalg.norm(vn,axis=1)[:,None]+1e-9
    uvp=np.c_[UVH[:,0]*AT,(1-UVH[:,1])*AT]; T0=np.full((AT,AT),-1); W12=np.zeros((AT,AT,2)); ar=X2(uvp[TH[:,1]]-uvp[TH[:,0]],uvp[TH[:,2]]-uvp[TH[:,0]]); sg=np.sign(np.median(ar)); print('folded triangles',int((ar*sg<=0).sum()),'of',len(TH))
    for t_ in np.flatnonzero(ar*sg>1e-6):
        a,b_,c_=uvp[TH[t_]]; lo=np.maximum(np.floor(np.min([a,b_,c_],0)-.5).astype(int),0); hi=np.minimum(np.ceil(np.max([a,b_,c_],0)+.5).astype(int),AT); g=np.stack(np.meshgrid(np.arange(lo[0],hi[0])+.5,np.arange(lo[1],hi[1])+.5),-1); w1=X2(g-a,c_-a)/ar[t_]; w2=X2(b_-a,g-a)/ar[t_]; k=(w1>=-1e-6)&(w2>=-1e-6)&(w1+w2<=1+1e-6); v=slice(lo[1],hi[1]),slice(lo[0],hi[0]); T0[v]=np.where(k,t_,T0[v]); W12[v]=np.where(k[...,None],np.stack([w1,w2],-1),W12[v])
    ok=T0>=0; iy,ix_=np.nonzero(ok); t=T0[ok]; w1,w2=W12[ok].T; w0=1-w1-w2
    mix=lambda A:A[TH[t,0]]*w0[:,None]+A[TH[t,1]]*w1[:,None]+A[TH[t,2]]*w2[:,None]; p=mix(P3); nn=mix(vn); nn/=np.linalg.norm(nn,axis=1)[:,None]
    def fill(im,m,k): er=N.binary_erosion(m,iterations=k,border_value=1); i=N.distance_transform_edt(~er,return_distances=False,return_indices=True); return im[i[0],i[1]]
    smp=lambda im,r,c_:np.c_[tuple(N.map_coordinates(im[...,i],[r,c_],order=1,mode='nearest') for i in range(3))]
    def claw(a):      # the background mirrors in the shiny claws
        x=np.clip(a[:,2]-a[:,1]*1.12-.02,0,1); a=a.copy(); a[:,2]-=x; a[:,0]=np.maximum(a[:,0]-1.6*x,np.minimum(a[:,0],a[:,1])); return a
    e_=C.get('erode',5); cS=smp(fill(S,BM&MS,e_),p[:,2],p[:,1]); cF=smp(fill(Fp,MF,e_),toF(p[:,2]),cxF+p[:,0]/kF); cA=smp(fill(Ap,MA2,e_),(np.interp(np.maximum(p[:,1],x0+70),*C['mapC']) if 'mapC' in C else toA(np.maximum(p[:,1],x0+70))),cxA+p[:,0]/kA)
    def unpink(c,p):      # tail end: what is left of the background between the feather tips becomes feather brown
        w=(ss(.0,.03,np.minimum(c[:,0]-1.08*c[:,1],c[:,2]-.88*c[:,1]))*ss(x0+520,x0+300,p[:,1]))[:,None]; return c*(1-w)+c[:,1:2]*np.array([1.06,1,.86])*.72*w
    cS=unpink(cS,p); cA=unpink(cA,p)
    ws=ss(*C.get('turn',(.30,.62)),abs(nn[:,0])); fr=np.maximum(nn[:,1],0)**2; ab=np.maximum(-nn[:,2],0)**2
    for (px0,py0,px1,py1) in C.get('noside',[]): pass
    fmask=ss(C['front_from'][0],C['front_from'][1],p[:,1]); fr=fr*fmask; hid=ss(C['front_low'][0],C['front_low'][1],p[:,2]); fr=fr*(1-hid); tot=fr+ab+.12; wF=(1-ws)*fr/tot; wA=(1-ws)*ab/tot; wS=1-wF-wA
    # breast and belly: the front picture laid along the outline from the throat backwards at its true length
    bl=C['belly']; yn=C['joints']['neck'][1]; K_=contour(N.gaussian_filter(BM.astype(float),9)); i0=np.argmin(np.hypot(K_[:,1]-yn,K_[:,0]-np.flatnonzero(BM[yn])[-1])); K_=np.roll(K_,-i0,0); K_=K_ if K_[25,1]>K_[0,1] else np.roll(K_[::-1],1,0); e1=np.flatnonzero(K_[:,0]<bl[2]-150)[0]; K_=K_[:e1]; al=np.r_[0,np.cumsum(np.hypot(*np.diff(K_,axis=0).T))]
    al=al[cKDTree(K_).query(p[:,1:])[1]]; r_=toF(yn)+al/kF; hi_,am=bl[1][1],bl[1][1]-bl[1][0]; o_=np.maximum(r_-hi_,0)%(2*am); r_=np.where(r_<=hi_,r_,hi_-np.where(o_<am,o_,2*am-o_)); cB=smp(fill(Fp,MF,e_),r_,cxF+p[:,0]/kF); kt=ss(bl[2],bl[2]+90,p[:,1]); m_=ss(yn,yn+70,p[:,2])[:,None]*kt[:,None]; cF=cF*(1-m_)+cB*m_
    dn=np.maximum(nn[:,2],0)**2; hid=hid*(1-kt); fr=np.maximum(nn[:,1],0)**2*fmask*(1-hid); fr=np.maximum(fr,dn*kt); tot=fr+ab+.12+dn*(1-kt); wF=(1-ws)*fr/tot; wA=(1-ws)*ab/tot; dn=(1-ws)*dn*(1-kt)/tot; wS=1-wF-wA-dn
    for nm,g in (('F',cF),('A',cA)):      # same brightness as the side picture where both see the surface
        w=(wS>.2)&((wF if nm=='F' else wA)>.2)
        if w.sum()>500: k=np.clip(np.median(cS[w].mean(1))/max(np.median(g[w].mean(1)),.02),.8,1.25); g*=k; print('gain',nm,round(float(k),2))
    col=np.zeros((AT,AT,3)); has=np.zeros((AT,AT),bool); c_=cS*wS[:,None]+cF*wF[:,None]+cA*wA[:,None]; c_=c_+cA*.75*dn[:,None]; col[iy,ix_]=c_; has[iy,ix_]=1
    # leg: outer and inner half from the side picture, front from the front picture; toes: one strip of the side picture
    hb=int((1-FL)*AT); v=(1-(np.arange(hb)+.5)/AT-FL-.008)/(.996-FL-.008); L=np.array(legs['side'],float); FR=np.array(legs['front'],float); w_=int(.305*AT); ys=L[0,0]+np.clip(((np.arange(w_)+.5)/AT-.004)/.296,0,1)*(L[-1,0]-L[0,0]); an=np.clip(v,0,1)*2*np.pi; xa,xb=[np.interp(ys,L[:,0],L[:,i]) for i in (1,2)]; fy=toF(ys); fa,fb=[np.interp(fy,FR[:,0],FR[:,i]) for i in (1,2)]
    sx=((xa+xb)/2)[None]+((xb-xa)/2*.88)[None]*np.sin(an)[:,None]*legs.get('turn',1); fx=((fa+fb)/2)[None]-((fb-fa)/2*.88)[None]*np.cos(an)[:,None]*legs.get('turn',1); lm=MS&poly([[(a_,y_) for y_,a_,_ in L]+[(b_,y_) for y_,_,b_ in L[::-1]]])
    A1=smp(fill(S,lm,4),np.repeat(ys[None],hb,0).ravel(),sx.ravel()).reshape(hb,w_,3); A2=smp(fill(Fp,MF,4),np.repeat(fy[None],hb,0).ravel(),fx.ravel()).reshape(hb,w_,3); k=(ss(.45,.85,np.sin(an)*legs.get('turn',1)))[:,None,None]; col[:hb,:w_]=np.where(has[:hb,:w_,None],col[:hb,:w_],A1*(1-k)+A2*k); has[:hb,:w_]=1
    tx0,ty0,tx1,ty1,hf=toe['strip']; u=np.clip(((np.arange(int(.31*AT),int(.57*AT))+.5)/AT-.31)/.25,0,1); d_=np.array([tx1-tx0,ty1-ty0],float); nl=np.array([-d_[1],d_[0]])/np.linalg.norm(d_); an=np.clip(v,0,1)*2*np.pi; off=np.sin(an)*hf*.8; X=tx0+d_[0]*u[None]+nl[0]*off[:,None]; Y=ty0+d_[1]*u[None]+nl[1]*off[:,None]; tm=MS&poly([[(tx0-nl[0]*hf*1.6-9,ty0-nl[1]*hf*1.6),(tx1-nl[0]*hf*1.6,ty1-nl[1]*hf*1.6),(tx1+nl[0]*hf*2.2,ty1+nl[1]*hf*2.2),(tx0+nl[0]*hf*1.6-9,ty0+nl[1]*hf*1.6)]])
    col[:hb,int(.31*AT):int(.57*AT)]=claw(smp(fill(S,tm,3),Y.ravel(),X.ravel())).reshape(X.shape+(3,)); has[:hb,int(.31*AT):int(.57*AT)]=1
    i=N.distance_transform_edt(~has,return_distances=False,return_indices=True); col=col[i[0],i[1]]
    if C['skel']=='gull': import legpink; col=legpink.clean(col,C,hb)[0]
    Image.fromarray((np.clip(col,0,1)*255+.5).astype('uint8')).save(D+'/Color.png'); g=col.mean(2); h=N.gaussian_filter(g,1)-N.gaussian_filter(g,12); k_=C.get('relief',2.2); dx=-N.sobel(h,1)*k_; dy=N.sobel(h,0)*k_; nz=np.sqrt(1+dx*dx+dy*dy); Image.fromarray((np.dstack([dx/nz*.5+.5,dy/nz*.5+.5,1/nz*.5+.5])*255+.5).astype('uint8')).save(D+'/Normal.png')
    ro=np.clip(.72-(N.gaussian_filter(g,2)-.3)*.15,.5,.85); Image.fromarray((np.dstack([ro]*3)*255).astype('uint8')).save(D+'/Rough.png'); print('texture ok, px per m',round(float(np.sqrt(abs(ar).sum()/(np.linalg.norm(fn,axis=1).sum()*sc*sc)))))
