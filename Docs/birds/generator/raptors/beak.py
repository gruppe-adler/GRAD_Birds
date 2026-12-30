"""beak.py: a bill that opens. The bill is cut along the painted line of the mouth (beak_lines.py), the lower half hangs on a bone of our own,
'Beak', a child of the head with the hinge in the corner of the mouth. Palate, throat, floor and tongue show a small painted patch of the texture (mouthspot.json, mouthpaint.py).
All in the pose the bird was built in: x right, y forward, z up. Up to LOD2; further away the bill stays in one piece."""
import json,os,numpy as np
from beak_lines import L as LINES
H=os.path.dirname(os.path.abspath(__file__)); ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1)); FRAME={}; SRC=None; NAMEB='Beak'
def frame(NAME,P,eyes):      # eyes: the measured ones of eyes.py. -> origin (middle of the eyes), length eye - tip
    n=NAME.replace('GZ_Bird_',''); e=(eyes[0][0]+eyes[1][0])/2; far=.30 if 'Vult' in n or 'Eagle' in n else .12; q=P[np.linalg.norm(P-e,axis=1)<far]; FRAME[NAME]=(e,q[:,1].max()-e[1]); return FRAME[NAME]
def line(NAME):
    e,l=FRAME[NAME]; a=np.array(LINES[NAME.replace('GZ_Bird_','')])*.1*l; return a+e[1:]
def bone(NAME,names,par,BB,K):      # call it once, after frame() and before the armature is made. BB: rest pose, K: build pose = K @ rest pose
    h=names.index('Head'); c=np.r_[FRAME[NAME][0][0],line(NAME)[0],1]; M=np.array(BB[h],float).copy(); M[:3,3]=np.linalg.solve(np.array(K[h],float),c)[:3]; names.append(NAMEB); par.append(h); return M
def split(P,F,U,W,src,f,near,eps):
    """cuts all triangles where f changes its sign; points nearer than eps count as lying on the cut"""
    s=np.where(abs(f)<eps,0,np.sign(f)).astype(int); new={}; aP=[];aW=[];nF=[];nU=[];nS=[]; keep=np.ones(len(F),bool); n0=len(P); t=s[F]; hit=np.flatnonzero((t.min(1)<0)&(t.max(1)>0)&near[F].all(1))
    def mid(a,b):
        k=(min(a,b),max(a,b))
        if k not in new: i,j=k; u=f[i]/(f[i]-f[j]); new[k]=n0+len(aP); aP.append(P[i]+(P[j]-P[i])*u); aW.append(W[i]+(W[j]-W[i])*u)
        return new[k]
    for i in hit:
        keep[i]=False; a,b,c=F[i]; ua,ub,uc=U[i]; q=s[[a,b,c]]
        def put(*r): nF.append([x[0] for x in r]); nU.append([x[1] for x in r]); nS.append(src[i])
        if (q==0).any():      # through one corner
            while s[a]!=0: a,b,c=b,c,a; ua,ub,uc=ub,uc,ua
            m=mid(b,c); u=f[b]/(f[b]-f[c]); um=ub+(uc-ub)*u; put((a,ua),(b,ub),(m,um)); put((a,ua),(m,um),(c,uc))
        else:
            while s[b]!=s[c]: a,b,c=b,c,a; ua,ub,uc=ub,uc,ua      # a alone on its side
            m1=mid(a,b); m2=mid(a,c); u1=ua+(ub-ua)*(f[a]/(f[a]-f[b])); u2=ua+(uc-ua)*(f[a]/(f[a]-f[c])); put((a,ua),(m1,u1),(m2,u2)); put((m1,u1),(b,ub),(c,uc)); put((m1,u1),(c,uc),(m2,u2))
    if not nF: return P,F,U,W,src
    return np.r_[P,aP] if aP else P,np.r_[F[keep],nF],np.r_[U[keep],nU],np.r_[W,aW] if aW else W,np.r_[src[keep],nS]
def zip2(a,b,ta,tb):      # triangles between two chains of points, sorted along the bill
    i=j=0; o=[]
    while i<len(a)-1 or j<len(b)-1:
        if j==len(b)-1 or (i<len(a)-1 and ta[i+1]<=tb[j+1]): o.append((a[i],a[i+1],b[j])); i+=1
        else: o.append((a[i],b[j+1],b[j])); j+=1
    return [t for t in o if len(set(t))==3]
def add(NAME,lod,P,F,U,W,names):
    """-> P,F,U,W; beak.SRC: the triangle each one came from, -1 = new"""
    global SRC
    nb=names.index(NAMEB); hd=names.index('Head'); W=np.c_[W,np.zeros((len(W),max(0,len(names)-W.shape[1])))]; SRC=np.arange(len(F))
    if lod>2: return P,F,U,W
    P=P.copy(); src=SRC; e,l=FRAME[NAME]; Q=line(NAME); C=Q[0]; B=Q[-1][0]-C[0]; near=np.linalg.norm(P[:,1:]-[C[0]+.5*B,C[1]],axis=1)<1.15*B; ks=range(len(Q)-1) if lod<2 else [0,len(Q)//2,len(Q)-2]
    N=lambda P:(np.linalg.norm(P[:,1:]-[C[0]+.5*B,C[1]],axis=1)<1.15*B)&(abs(P[:,0]-e[0])<.8*l)
    pts=Q if lod<2 else Q[[0,len(Q)//2,len(Q)-2,len(Q)-1]]
    for k in range(len(pts)): P,F,U,W,src=split(P,F,U,W,src,P[:,1]-pts[k][0],N(P),(.012 if k<len(pts)-2 else .002)*l)
    h=lambda P:P[:,2]-np.where(P[:,1]<C[0],C[1],np.where(P[:,1]>pts[-1][0],pts[-1][1]-9*(P[:,1]-pts[-1][0]),np.interp(P[:,1],pts[:,0],pts[:,1])))
    f=h(P); q=N(P)&(abs(f)<.012*l)&(P[:,1]>C[0]-.013*l)&(P[:,1]<pts[-2][0]-.013*l); P[q,2]-=f[q]      # points next to the line go onto it
    f=h(P); f[P[:,1]<C[0]-.013*l]=np.maximum(f[P[:,1]<C[0]-.013*l],1e-3)      # behind the corner nothing is cut
    f0=f.copy(); m=P[:,1]<C[0]-.013*l; f0[m]=1; P,F,U,W,src=split(P,F,U,W,src,f0,N(P),1e-6)
    f=h(P); c=P[F].mean(1); fc=np.where(c[:,1]>C[0],h(c),1); lo=(fc<0)&N(P)[F].all(1); on=(abs(f)<1e-5*1+.0005*l)&N(P)
    # only the piece of the bill itself: connected with the points below the line in front
    seg=[(u,v) for u,v in zip(pts[:-1],pts[1:])]; cum=np.r_[0,np.cumsum([np.linalg.norm(v-u) for u,v in seg])]
    def along(X):      # way along the line of the mouth, and the distance from it
        best=np.full(len(X),9.); t=np.zeros(len(X))
        for k,(u,v) in enumerate(seg): w=np.clip((X[:,1:]-u)@(v-u)/((v-u)@(v-u)),0,1); d=np.linalg.norm(X[:,1:]-u-w[:,None]*(v-u),axis=1); m=d<best; best=np.where(m,d,best); t=np.where(m,cum[k]+w*(cum[k+1]-cum[k]),t)
        return t,best
    low=np.unique(F[lo]); up=np.unique(F[~lo]); both=np.intersect1d(low,up); wy,dl=along(P[both]); cut=both[(dl<.02*l)&(P[both,1]>=C[0]-.013*l)]; corner=cut[P[cut,1]<=C[0]+.013*l]
    move=np.setdiff1d(cut,corner); mp=np.arange(len(P)); mp[move]=len(P)+np.arange(len(move)); F=F.copy(); F[lo]=mp[F[lo]]; P=np.r_[P,P[move]]; W=np.r_[W,W[move]]
    # weights: the lower half follows the hinge, softer around the corner of the mouth and down the throat
    lowv=np.zeros(len(P),bool); lowv[np.unique(F[lo])]=True; y=P[:,1]; below=lowv|((y<=C[0])&(P[:,2]<C[1])&N(P)); deep=np.interp(y,pts[:,0],pts[:,1])-P[:,2]; g=np.where(below,ss(C[0]-.22*B,C[0]+.30*B,y),0)*np.where(lowv&(y>C[0]+.02*B),1,ss(.0,.22*B,C[1]-P[:,2])); g*=1-ss(.38*B,.85*B,np.where(y>C[0]+.45*B,0,deep)); g[~lowv&(y>C[0]+.02*B)]=0; g[corner]=0; g[mp[move]]=np.maximum(g[mp[move]],0); W[cut]=0; W[cut,hd]=1; W*=(1-g)[:,None]; W[:,nb]+=g
    # the mouth: roof on the head, floor on the hinge, both sharing the throat
    way=along(P)[0]; end=way[cut].max(); x0=np.interp(way[cut],*(lambda b:(b[:,0],b[:,1]))(np.array([[y,(P[cut[abs(way[cut]-y)<.12*B],0].min()+P[cut[abs(way[cut]-y)<.12*B],0].max())/2] for y in np.linspace(0,end,9) if (abs(way[cut]-y)<.12*B).any()])))
    L_=cut[P[cut,0]<x0]; R_=cut[P[cut,0]>=x0]; order=lambda a:a[np.argsort(way[a])]; L_,R_=order(L_),order(R_); assert len(L_)>1 and len(R_)>1,(NAME,lod,len(L_),len(R_))
    spot=json.load(open(H+'/mouthspot.json'))[NAME.replace('GZ_Bird_','')]; ends=min(way[L_].max(),way[R_].max()); yy=np.linspace(0,ends,6 if lod<2 else 4)[:-1]; side_=lambda a,t:np.array([np.interp(t,way[a],P[a,i]) for i in range(3)]); wide=lambda t:max((side_(R_,t)-side_(L_,t))[0],0); mean=lambda t:(side_(R_,t)+side_(L_,t))/2
    uvof=lambda t,side:np.array([spot[0]+np.clip(side*.8,-.8,.8)*spot[2],spot[1]+(np.clip(t/end,-.3,1)*1.15-.35)*spot[2]]); add_P=[];add_W=[];add_F=[];uv=[]; n0=len(P)
    lp=P[np.unique(F[lo])]; hp=P[(P[:,1]>C[0])&N(P)&~lowv]; lowest=lambda X:lp[abs(lp[:,1]-X[1])<.12*B][:,2].min(initial=X[2]); highest=lambda X:hp[abs(hp[:,1]-X[1])<.12*B][:,2].max(initial=X[2])
    def put(X,w,side,t): add_P.append(X); r=np.zeros(W.shape[1]); r[hd]=1-w; r[nb]=w; add_W.append(r); uv.append(uvof(t,side)); return n0+len(add_P)-1
    def deepof(X,t,roof): return min(.30*wide(t),.45*((highest(X)-X[2]) if roof else (X[2]-lowest(X))))
    for roof in (True,False):
        gw=lambda i:0. if roof else W[mp[i],nb]*(i not in corner); w=0. if roof else 1.; a=[put(P[i],gw(i),-1,way[i]) for i in L_]; b=[put(P[i],gw(i),1,way[i]) for i in R_]; X=(P[L_[-1]]+P[R_[-1]])/2; tip=put(X,w,0,end); X=mean(0); X=X+[0,-.12*B,-.03*B]; back=put(X,.5,0,-.12*B); mid=[back]; ty=[-.12*B]
        for t in yy[1:]: X=mean(t); X=X+[0,0,deepof(X,t,roof)*(1 if roof else -1)]; mid.append(put(X,w,0,t)); ty.append(t)
        mid.append(tip); ty.append(end); ta=[way[i] for i in L_]; tb=[way[i] for i in R_]; T1=zip2(a,mid,ta,ty); T2=zip2(mid,b,ty,tb); allP=lambda i:P[i] if i<n0 else add_P[i-n0]
        # both strips run the same way round, so one look at each decides about its direction
        for T in (T1,T2):
            n=sum(np.cross(allP(t[1])-allP(t[0]),allP(t[2])-allP(t[0])) for t in T); flip=(n[2]>0) if roof else (n[2]<0); add_F+=[(t[0],t[2],t[1]) if flip else t for t in T]
    if lod<2:      # tongue: a low ridge on the floor
        T0,T1,T2=.04*end,.34*end,.62*end; wd=.23*wide(T1); hg=min(.14*wide(T1),.8*deepof(mean(T1),T1,False)+.02*wide(T1))
        def fl(t): X=mean(t); return X-[0,0,deepof(X,t,False)*.9]
        A0,A1,A2=fl(T0),fl(T1),fl(T2); sx=np.array([wd,0,0]); sz=np.array([0,0,hg]); t=[put(X,1,0,T) for X,T in ((A0-sx,T0),(A0+sx,T0),(A1-sx,T1),(A1+sx,T1),(A2+sz*.5,T2),(A0+sz,T0),(A1+sz,T1))]
        for i,q in zip(t,(-1,1,-1,1,0,0,0)): uv[i-n0]=np.array([spot[0]+q*.35*spot[2],spot[1]+spot[2]*.9])
        T=[(t[0],t[5],t[6]),(t[0],t[6],t[2]),(t[5],t[1],t[3]),(t[5],t[3],t[6]),(t[2],t[6],t[4]),(t[6],t[3],t[4])]; add_F+=[q if np.cross(add_P[q[1]-n0]-add_P[q[0]-n0],add_P[q[2]-n0]-add_P[q[0]-n0])[2]>0 else (q[0],q[2],q[1]) for q in T]
    add_F=np.array(add_F); uv=np.array(uv); SRC=np.r_[src,np.full(len(add_F),-1)]; P=np.r_[P,add_P]; W=np.r_[W,add_W]; U=np.r_[U,uv[add_F-n0]]; F=np.r_[F,add_F]
    o=np.sort(W,1)[:,-4:-3]; W=np.where(W<np.maximum(o,.01),0,W); W/=W.sum(1,keepdims=True)
    if lod<3: print('BEAK',NAME,lod,'mm: bill %.1f, cut points %d + %d, lower triangles %d, new %d, all %d'%(B*1000,len(L_),len(R_),lo.sum(),len(add_F),len(F)))
    return P,F,U,W
