"""eyes.py: two raised eyes for a bird, and a head that does not stretch around them.
Both work in the pose the bird was built in, before the mesh goes back to the pose of the skeleton. Where the eyes are: eyes.json (work/eyepick.py)."""
import json,os,numpy as np
H=os.path.dirname(os.path.abspath(__file__)); RING=14; ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1)); KEEP={}; DARK=('Crow_Sit','Chough_Sit','Magpie_Sit')      # scans: the eye is cut up in the texture, they get a plain dark one
def find(P,F,U,uv,s):
    """the place on the surface that shows a point of the texture, on the side s of the bird"""
    a,b,c=U[:,0],U[:,1],U[:,2]; d=(b[:,0]-a[:,0])*(c[:,1]-a[:,1])-(b[:,1]-a[:,1])*(c[:,0]-a[:,0]); no=abs(d)<1e-12; d=np.where(no,1,d); q=np.asarray(uv)-a
    v=(q[:,0]*(c[:,1]-a[:,1])-q[:,1]*(c[:,0]-a[:,0]))/d; w=((b[:,0]-a[:,0])*q[:,1]-(b[:,1]-a[:,1])*q[:,0])/d; u=1-v-w; X=P[F].mean(1)[:,0]*s; bad=np.maximum(0,-np.minimum(np.minimum(u,v),w))*10+((X<0)|no)*100; i=bad.argmin(); assert bad[i]<.5,(uv,s,bad[i])
    k=np.clip([u[i],v[i],w[i]],0,1); k/=k.sum(); return k@P[F[i]],i
def normals(P,F): v=P[F]; n=np.cross(v[:,1]-v[:,0],v[:,2]-v[:,0]); return n
def measure(NAME,P,F,U):
    E=json.load(open(H+'/eyes.json'))[NAME.replace('GZ_Bird_','')]; out=[]; fn=normals(P,F); mid=P[F].mean(1)
    for k,s in (('L',-1),('R',1)):
        try: pts=[find(P,F,U,q,s)[0] for q in E[k]]
        except AssertionError: pts=[find(P,F,U,q,s)[0] for q in E['L' if k=='R' else 'R']]
        c=pts[0]; r=float(np.median([np.linalg.norm(p-c) for p in pts[1:]]))/.92; near=(np.linalg.norm(mid-c,axis=1)<1.6*r)&(mid[:,0]*s>0); n=fn[near].sum(0); n/=np.linalg.norm(n); assert n[0]*s>.3,(NAME,k,n)
        t=np.cross((0,0,1),n); t/=np.linalg.norm(t); b=np.cross(n,t); A=np.array([[(p-c)@t,(p-c)@b,1] for p in pts]); M=np.linalg.lstsq(A,np.array(E[k]),rcond=None)[0]; out.append((c,r,n,t,b,M,E[k][0] if NAME[8:] in DARK else None))
    return out
def dome(c,r,n,t,b,M,dark=None):
    rings=[(0,1.,0)]; pr=[(1.0,-.14),(.88,.07),(.55,.19)]; V=[];uv=[]; F=[]
    for rr,h in pr:
        for j in range(RING): a=2*np.pi*j/RING; x,y=rr*r*np.cos(a),rr*r*np.sin(a); V.append(c+t*x+b*y+n*h*r); uv.append(np.array([x*.93,y*.93,1])@M)
    V.append(c+n*.24*r); uv.append(np.array([0,0,1])@M)
    for k in range(2):
        for j in range(RING): p,q=k*RING+j,k*RING+(j+1)%RING; F+=[(p,q,q+RING),(p,q+RING,p+RING)]
    F+=[(2*RING+j,2*RING+(j+1)%RING,3*RING) for j in range(RING)]; F=np.array(F); uv=np.array(uv)
    if dark is not None: uv=np.asarray(dark)+(np.array([[*(q-c)@np.c_[t,b]] for q in V])/r)*.0012
    return np.array(V),F,uv[F]
def add(NAME,lod,P,F,U,W,head):
    """-> P,F,U,W with a rigid head and, up to LOD2, two eyes"""
    if os.environ.get('BIRD_DUMP'): np.savez(f"{H}/../work/bk/{NAME.replace('GZ_Bird_','')}_{lod}.npz",P=P,F=F,U=U)
    if lod==0: KEEP[NAME]=measure(NAME,P,F,U); import beak; beak.frame(NAME,P,KEEP[NAME])
    e=KEEP[NAME]; a,b=e[0][0],e[1][0]; r=(e[0][1]+e[1][1])/2; t=np.clip(((P-a)@(b-a))/((b-a)@(b-a)),0,1); d=np.linalg.norm(P-a-t[:,None]*(b-a),axis=1); keep=1-ss(1.7*r,4.2*r,d); W=W*(1-keep)[:,None]; W[:,head]+=keep
    o=np.sort(W,1)[:,-4:-3]; W=np.where(W<np.maximum(o,.01),0,W); W/=W.sum(1,keepdims=True)
    if lod>2: return P,F,U,W
    for q in e: V,G,uv=dome(*q); w=np.zeros((len(V),W.shape[1])); w[:,head]=1; F=np.r_[F,G+len(P)]; P=np.r_[P,V]; U=np.r_[U,uv]; W=np.r_[W,w]
    if lod==0: print('EYES',NAME,'radius mm',[round(q[1]*1000,1) for q in e],'at',[q[0].round(3).tolist() for q in e])
    return P,F,U,W
TOE={'1':'Digit11','2':'Digit21','3':'Digit31','4':'Digit32'}
def legs(NAME,lod,Q,F,U,W,names):
    """flying models get the legs of the standing one (same skeleton, same rest pose). The game hides them in flight, see GZ_BirdLegs.Reach"""
    if lod>2: return Q,F,U,W
    z=np.load(f"{H}/../free/legs/{NAME.replace('GZ_Bird_','')}_fly.npz"); l=2 if lod==2 else 1; w=np.zeros((len(z[f'P{l}']),len(names)))
    for i,b in enumerate(z['bones']):
        b=str(b)
        if 'LegToe' in b: t=b[0]+'Leg'+TOE[b[7]]; b=t if t in names else b[0]+'LegAnkle'
        w[:,names.index(b)]+=z[f'W{l}'][:,i]
    o=np.sort(w,1)[:,-4:-3]; w=np.where(w<np.maximum(o,.01),0,w); w/=w.sum(1,keepdims=True)
    P2,F2,U2,w=thighs(NAME,lod,Q,F,W,z[f'P{l}'],z[f'F{l}'],z[f'U{l}'],w,names)
    if lod==0: print('LEGS',NAME,len(F2),'triangles')
    return np.r_[Q,P2],np.r_[F,F2+len(Q)],np.r_[U,U2],np.r_[W,w]
def thighs(NAME,lod,Q,F,W,P,G,V,w,names):
    """the leg ends in an open rim where it left the standing body: continue it into the flying one, so that nothing gapes when it swings"""
    e=np.sort(np.r_[G[:,[0,1]],G[:,[1,2]],G[:,[2,0]]],1); u,n=np.unique(e,axis=0,return_counts=True); rim={tuple(x) for x in u[n==1]}
    D=[(int(t[k]),int(t[(k+1)%3]),i,k) for i,t in enumerate(G) for k in range(3) if tuple(sorted((int(t[k]),int(t[(k+1)%3])))) in rim]; nx={}
    for a,b,i,k in D: nx.setdefault(a,[]).append((b,i,k))
    loops=[]; used=set()
    for a,b,i,k in D:
        if (a,i,k) in used: continue
        L=[(a,b,i,k)]; used.add((a,i,k)); c=b
        while c!=a:
            o=[q for q in nx.get(c,[]) if (c,q[1],q[2]) not in used]
            if not o: break
            q=o[0]; L.append((c,q[0],q[1],q[2])); used.add((c,q[1],q[2])); c=q[0]
        loops.append(L)
    aP,aF,aU,aW=[P],[G],[V],[w]; n0=len(P); mid=Q[F].mean(1); fn=normals(Q,F)
    if any(min(P[[q[0] for q in L]][:,0].max(),-P[[q[0] for q in L]][:,0].min())>.008 for L in loops):
        if lod==0: print('THIGH',NAME,'one rim around both legs: left as it is')
        return P,G,V,w
    for s in (-1,1):
        C=[L for L in loops if P[[q[0] for q in L]][:,0].mean()*s>0 and w[[q[0] for q in L]][:,names.index(('L' if (P[w[:,names.index('LLeg1')]>.5][:,0].mean()*s>0) else 'R')+'Leg1')].mean()>.4]
        if not C: print('THIGH',NAME,lod,s,'no rim'); continue
        L=max(C,key=lambda L:np.ptp(P[[q[0] for q in L]],0).sum()); I=[q[0] for q in L]; R=P[I]; c=R.mean(0)
        # the body straight above: from its lower skin a third of the way in
        a=Q[F[:,0]]; b=Q[F[:,1]]-a; d=Q[F[:,2]]-a; x=c[:2]-a[:,:2]; det=b[:,0]*d[:,1]-b[:,1]*d[:,0]; det=np.where(abs(det)<1e-14,1e9,det); g=(x[:,0]*d[:,1]-x[:,1]*d[:,0])/det; h=(b[:,0]*x[:,1]-b[:,1]*x[:,0])/det; hit=(g>=0)&(h>=0)&(g+h<=1)&(abs(det)<1e8); Z=(a[:,2]+g*b[:,2]+h*d[:,2])[hit]
        if len(Z)<2: j=np.linalg.norm(Q[:,:2]-c[:2],axis=1).argsort()[:40]; Z=Q[j,2]
        lo,hi=Z.min(),Z.max(); top=c.copy(); top[2]=max(lo+.45*(hi-lo),min(c[2]+.004,hi-.15*(hi-lo))); body=W[np.linalg.norm(Q-np.array([c[0],c[1],lo]),axis=1).argmin()]
        if lod==0: print('THIGH',NAME,'rim',c.round(3),'size',np.ptp(R,0).round(3),'body from',lo.round(3),'to',hi.round(3),'top',top[2].round(3))
        ST=[(.0,1.,0.),(.4,.97,.45),(.8,.8,.95),(1.,.5,1.)]; N=len(L); base=[]
        for t,k,m in ST[1:]:
            X=c+(R-c)*k*np.array([1,1,1-t])+(top-c)*t; base.append(n0); n0+=N; aP.append(X); aW.append(w[I]*(1-m)+body*m)
        for j,(a1,b1,i,k) in enumerate(L):
            ua,ub,uc=V[i][k],V[i][(k+1)%3],V[i][(k+2)%3]; rows=[(a1,b1)]+[(o+j,o+(j+1)%N) for o in base]; T=[(ua+(uc-ua)*f,ub+(uc-ub)*f) for f in (0,.45,.1,.4)]
            for q in range(3):
                (p0,p1),(r0,r1)=rows[q],rows[q+1]; (u0,u1),(v0,v1)=T[q],T[q+1]; aF.append(np.array([[p1,p0,r0],[p1,r0,r1]])); aU.append(np.array([[u1,u0,v0],[u1,v0,v1]]))
        aP.append(top[None]+[[0,0,.001]]); aW.append(body[None]); aF.append(np.array([[base[-1]+(j+1)%N,base[-1]+j,n0] for j in range(N)])); q=V[L[0][2]].mean(0); aU.append(np.repeat(q[None,None],3,1).repeat(N,0)); n0+=1
    return np.concatenate(aP),np.concatenate(aF),np.concatenate(aU),np.concatenate(aW)
