import numpy as np,cv2,os
os.chdir(os.environ['GZ_BIRDS'])
A=os.environ['GZ_ADDON']+'/Assets/Animals/Birds/Data/'
KINDS='Sparrow Swallow Dove Roller Kestrel KestrelMale Magpie Chough Crow Chukar Eagle Vulture BeardedVulture'.split()
def rot(up,roll,side):
    a,b,c=np.radians([up,roll,side]); s,k=np.sin,np.cos
    return np.array([[k(a),0,s(a)],[0,1,0],[-s(a),0,k(a)]])@np.array([[1,0,0],[0,k(b),s(b)],[0,-s(b),k(b)]])@np.array([[k(c),s(c),0],[-s(c),k(c),0],[0,0,1]])
def unrot(M): return np.degrees([np.arctan2(M[0,2],M[2,2]),np.arcsin(np.clip(M[1,2],-1,1)),np.arctan2(-M[1,0],M[1,1])])
def load(k):
    z=dict(np.load(f'joints/GZ_Bird_{k}.npz')); z['B']=[str(b) for b in z['B']]; z.update({a:b for a,b in np.load(f'fold/GZ_Bird_{k}.npz').items()}); assert [str(b) for b in z['names']]==z['B']; return z
def tint(z,k):
    t=cv2.imread(A+f'GZ_Bird_{k}_Body_BCR.tif',cv2.IMREAD_UNCHANGED)
    from PIL import Image
    t=np.asarray(Image.open(A+f'GZ_Bird_{k}_Body_BCR.tif').convert('RGBA').resize((1024,1024)))[...,:3]; u=z['U'].mean(1); return t[(np.clip(1-u[:,1],0,.999)*1024).astype(int),(np.clip(u[:,0],0,.999)*1024).astype(int)].astype(float)
LOGS=dict(Sparrow='xcspa',Swallow='xcspa',Dove='xcdov',Roller='xcrol',Kestrel='fkes',KestrelMale='mkes',Magpie='xcmag',Chough='xccho',Crow='xccro',Chukar='xcchu',Eagle='xcvul',Vulture='xcvul',BeardedVulture='xcbea')
def bones(k):
    import re; D={}; w='GZ_Bird_'+{'Swallow':'Sparrow','Eagle':'Vulture'}.get(k,k)
    for l in open(f'fold/log2/{LOGS[k]}.txt',errors='ignore'):
        m=re.search(r'\[BONE\] C (\w+) (\w+) <(.*?)> <(.*?)> <(.*?)> <(.*?)>',l)
        if m and m[1]==w: M=np.eye(4); M[:3,:]=np.array([[float(x) for x in m[i].split(',')] for i in (3,4,5,6)]).T; M[:3,:3]/=np.linalg.norm(M[:3,:3],axis=0); D[m[2]]=M
    return D
def idle(z,s,k):
    """bones at the end of the landing, measured in the engine (fold/log), the legs as they stand"""
    P=z['P'].copy(); B=z['B']; D=bones(k)
    for i,b in enumerate(B):
        if b in D: P[i]=D[b]
        elif b in s['B']: P[i]=s['P'][s['B'].index(b)]
    return P
def pose(z,P,E):
    Q=np.zeros_like(P)
    for i,p in enumerate(z['par']):
        e=np.eye(4)
        if z['B'][i] in E: e[:3,:3]=E[z['B'][i]]
        Q[i]=(P[i] if p<0 else Q[p]@np.linalg.inv(P[p])@P[i])@e
    return Q
def skin(z,Q,ids=slice(None)):
    K=Q@np.linalg.inv(z['bind']); V=np.c_[z['V'][ids],np.ones(len(z['V'][ids]))]; return np.einsum('vb,bij,vj->vi',z['w'][ids],K,V)[:,:3]
def draw(V,T,C,size=420,scale=1,center=(0,.1,0),view='side',bg=(200,185,170)):
    o=np.full((size,size,3),bg,np.uint8); P=V[T]; n=np.cross(P[:,1]-P[:,0],P[:,2]-P[:,0]); n/=np.linalg.norm(n,axis=1)[:,None]+1e-9
    d={'side':(2,1,0,1,-1,1),'front':(0,1,2,1,-1,-1),'top':(2,0,1,1,1,-1)}[view]   # seen from the left, from the front, from above
    # left is -x: nearer = smaller x
    x=size/2-(P[...,d[0]]-center[d[0]])*scale; y=size/2-(P[...,d[1]]-center[d[1]])*scale; q=P[...,d[2]].mean(1); order=np.argsort(-q if d[5]==1 else q)
    L=np.array([-.5,.75,.35]); L/=np.linalg.norm(L); sh=.55+.45*np.abs(n@L)
    for i in order: cv2.fillConvexPoly(o,np.c_[x[i],y[i]].round().astype(np.int32),tuple(float(c) for c in C[i]*sh[i]),lineType=cv2.LINE_8)
    return o
