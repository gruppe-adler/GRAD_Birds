"""shell.py [bird...]: the closed wings of a standing bird as plates of their own over a slimmer body. Before this the bird was one round balloon with the wings only painted on.
shells(z,b) -> the same mesh with the new parts 'L:wing', 'R:wing' (LOD0-2) and the hinges of the two plates. Called by stand_fit.py. On its own: writes mesh_shell.npz for the preview"""
import os,sys,numpy as np; H=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,H)
from stand_cfg import CFG; from land_cfg import WING; import beak
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1)); lerp=lambda a,b,t:a+(b-a)*t
# A: edge towards the back, E: tips, lower edge, shoulder. rear: x of the tips, x where the full width begins. body: half width of the body behind and in front (share of the width over the wings)
SHELL=dict(
 vulture=dict(A=WING['vulture'][0][:-1]+[(640,890),(480,1050)],E=[(478,1100),(600,1112),(750,1108)]+WING['vulture'][1][2:],rear=(650,1250),body=(.50,.76)),
 eagle=dict(A=WING['eagle'][0][:-1]+[(560,800),(440,850)],E=[(440,935)]+WING['eagle'][1][1:],rear=(620,1300),body=(.52,.78)),
 bearded=dict(A=WING['bearded'][0][:-1]+[(560,870),(370,900)],E=[(370,1000),(430,1044)]+WING['bearded'][1][1:],rear=(620,1300),body=(.50,.76)))
for b_,body in dict(dove=(.62,.80),chukar=(.62,.80),sparrow=(.62,.80),roller=(.60,.80),swallow=(.55,.78),kestrelmale=(.56,.78),kestrel=(.56,.78)).items():
    A,E=WING[b_]; tip=E[0][0]; far=max(p[0] for p in A+E); SHELL[b_]=dict(A=A,E=E,rear=(tip+.12*(far-tip),tip+.60*(far-tip)),body=body)
SHELL['chukar'].update(A=[(1440,525),(1300,518),(1150,540),(1000,592),(850,725),(770,850)])      # stays off the ridge of the back
# the scanned birds: outline in metres (forward, height), worked on as pictures of 0.16 mm per pixel
SCAN=dict(foot=0.,sole=2000,leg=dict(ankle=(1000,0))); SCM=.00016; m2p=lambda L:[(y/SCM+1000,2000-z/SCM) for y,z in L]
crow_=dict(A=m2p([(.100,.158),(.070,.157),(.030,.143),(-.020,.121),(-.060,.099),(-.100,.077),(-.143,.057)]),E=m2p([(-.143,.050),(-.100,.060),(-.050,.067),(0,.070),(.040,.074),(.080,.089),(.105,.110),(.119,.133),(.116,.150)]),rear=(1000-.120/SCM,1000-.005/SCM),body=(.62,.80))
SHELL.update(crow=crow_,chough=crow_,magpie=dict(A=m2p([(.095,.150),(.070,.145),(.040,.132),(0,.122),(-.030,.107),(-.060,.090),(-.096,.074)]),E=m2p([(-.098,.069),(-.050,.083),(-.020,.087),(0,.090),(.040,.099),(.070,.111),(.100,.128),(.107,.142)]),rear=(1000-.080/SCM,1000+.010/SCM),body=(.64,.82)))
def dist(q,A,E):
    """distance to the outline of the wing, inside positive; 1 where the nearest edge is the one towards the back"""
    P=np.array(A+E,float); N=np.roll(P,-1,0); d=np.full(len(q),1e9); up=np.zeros(len(q)); c=np.zeros(len(q),bool)
    for i,(u,v) in enumerate(zip(P,N)):
        e=v-u; t=np.clip(((q-u)@e)/(e@e),0,1); g=np.linalg.norm(q-u-t[:,None]*e,axis=1); k=g<d; d=np.where(k,g,d); up=np.where(k,float(i<len(A)-1),up); y=(u[1]>q[:,1])!=(v[1]>q[:,1]); c^=y&(q[:,0]<(v[0]-u[0])*(q[:,1]-u[1])/((v[1]-u[1]) or 1e-9)+u[0])
    return np.where(c,d,-d),up
def shells(z,b):
    C=CFG.get(b,SCAN); S=SHELL[b]; sc=float(z['sc']); o=dict(z); names=[str(n) for n in z['names']]+['L:wing','R:wing']; o['names']=names; x0,x1=S['rear']; px=lambda V:np.c_[(V[:,1]-C['foot'])/sc+C['leg']['ankle'][0],C['sole']-V[:,2]/sc]; info=[]
    V0,K0=z['V'],z['K']; q0=px(V0); g=np.arange(0,2700,30.); half=np.array([abs(V0[(K0==0)&(abs(q0[:,0]-x)<45),0]).max(initial=0) for x in g])/sc; full=half.max(); wide=lambda x:np.interp(x,g,half)*sc
    top=S['A'][0]; hinge={}
    for i in range(3):
        s=str(i) if i else ''; V,F,U,K=[np.array(z[k+s]) for k in 'VFUK']; V=V.astype(float); n0=len(names); W=np.eye(n0)[K]; W=np.c_[W,z['W'+s]] if 'W' in z else W; src=np.zeros(len(F),int); d,_=dist(px(V),S['A'],S['E']); near=K==0
        V,F,U,W,src=beak.split(V,F,U,W,src,d,near,5.*(1+i)); K=W[:,:n0].argmax(1); q=px(V); d,up=dist(q,S['A'],S['E']); d[abs(d)<5.*(1+i)]=0; T=abs(V[:,0]); sg=np.sign(V[:,0]); w=wide(q[:,0]); f=ss(x0,x1,q[:,0])
        slim=1-lerp(1-S['body'][0],1-S['body'][1],f)*np.maximum(ss(-230,-10,d),ss(x1-150,x0+60,q[:,0]))*(K==0); B=T*slim; B=np.where((K==0)&(d>-60),np.minimum(B,lerp(np.interp(q[:,0],[x0-200,x0,x1],[.36,.44,1])*full*sc*S['body'][0]*1.15,B,f)),B)
        rest=np.interp(q[:,0],[x0-200,x0,x1],[.36,.44,1])*full*sc; body=rest*lerp(S['body'][0],S['body'][1],f); out=lerp(np.minimum(body+26*sc,rest)*(.80+.20*np.minimum(T/np.maximum(w,1e-9),1)),T*1.03,f); th=lerp(34*sc,.42*w,f); inn=np.maximum(B*.95,out-th); lift=np.where(up>0,lerp(.75,.12,f),lerp(.75,.50,f)); rim=lerp(np.maximum(inn,B*.97),out,lift); R=np.where(up>0,lerp(30,95,f),lerp(22,60,f)); r=np.clip(d/R,0,1); r=np.sqrt(1-(1-r)**2); outer=lerp(rim,out,r); inner=np.minimum(lerp(rim,inn,r),outer)
        mid=V[F].mean(1); wingf=(d[F]>=0).all(1)&(K[F]==0).all(1); nV=[np.c_[np.where(K==0,sg*B,V[:,0]),V[:,1:]]]; nF=[F]; nU=[U]; nK=[K]; nW=[W]; base=len(V)
        for side,n in ((-1,'L:wing'),(1,'R:wing')):
            G=F[wingf&(mid[:,0]*side>0)]; UG=U[wingf&(mid[:,0]*side>0)]; e=np.sort(np.r_[G[:,:2],G[:,1:],G[:,[2,0]]],1); eu,ct=np.unique(e,axis=0,return_counts=True); edge=np.zeros(len(V),bool); edge[np.unique(eu[ct==1])]=1
            u=np.unique(G); m=np.full(len(V),-1); m[u]=np.arange(len(u)); X=V[u].copy(); X[:,0]=side*np.where(edge[u],rim[u],outer[u]); Y=X.copy(); Y[:,0]=side*np.where(edge[u],rim[u],inner[u]); free=~edge[u]; m2=m.copy(); m2[u[free]]=len(u)+np.arange(free.sum()); P=np.r_[X,Y[free]]; G1=m[G]; G2=m2[G][:,::-1]
            nV.append(P); nF+=[G1+base,G2+base]; nU+=[UG,UG[:,::-1]]; nK.append(np.full(len(P),names.index(n))); nW.append(np.r_[W[u],W[u][free]]); base+=len(P)
            if i==0: hinge[n[0]]=np.array([side*.62*full*sc,(top[0]-40-C['leg']['ankle'][0])*sc+C['foot'],(C['sole']-top[1]-45)*sc])
        o['V'+s],o['F'+s],o['U'+s],o['K'+s]=np.concatenate(nV),np.concatenate(nF),np.concatenate(nU),np.concatenate(nK); o['W'+s]=np.concatenate(nW)[:,n0:]; info.append(len(o['F'+s]))
    print('SHELL',b,'triangles',info,'full half width mm',round(full*sc*1000),'hinge',hinge['R'].round(3)); return o,hinge
if __name__=='__main__':
    os.chdir(H+'/..')
    for b in sys.argv[1:]: z=dict(np.load(f'free/{b}_stand/mesh.npz',allow_pickle=True)); o,h=shells(z,b); np.savez(f'free/{b}_stand/mesh_shell.npz',**o)
