import sys; sys.path.insert(0,os.environ['GZ_BIRDS']+'/fold'); from lib import *
from PIL import Image
R=os.environ['GZ_BIRDS']+'/'
def get(n):
    z=dict(np.load(R+f'fold/d_{n}.npz')); z['B']=[str(b) for b in z['B']]; C=np.zeros((len(z['T']),3))
    for i,m in enumerate(z['N']): t=np.asarray(Image.open(R+f'raptor/out/{m}_Body_BCR.tif').convert('RGBA').resize((1024,1024)))[...,:3]; q=z['M']==i; u=z['U'][q].mean(1); C[q]=t[(np.clip(1-u[:,1],0,.999)*1024).astype(int),(np.clip(u[:,0],0,.999)*1024).astype(int)]
    z['C']=C; return z
def base(z,k,s=None):      # wings as the engine showed them at the end of the landing, everything else as built
    P=z['P'].copy(); D=bones(k)
    for i,b in enumerate(z['B']):
        if b[:2] in ('L_','R_') and b in D: P[i]=D[b]
    return P
def posed(z,P,E,S={}):      # E: turns (up,roll,side) as in GZ_BirdPose, S: size of a bone
    Q=np.zeros_like(P)
    for i,p in enumerate(z['par']):
        e=np.eye(4); b=z['B'][i]
        if b in E: e[:3,:3]=rot(*E[b])
        if b in S: e[:3,:3]=e[:3,:3]*np.array(S[b])[None]
        Q[i]=(P[i] if p<0 else Q[p]@np.linalg.inv(P[p])@P[i])@e
    return Q
def cam(V,az,el):      # turned so that 'side' draws it from any direction
    a,e=np.radians([az,el]); c,s=np.cos(a),np.sin(a); X=V@np.array([[c,0,-s],[0,1,0],[s,0,c]]).T; c,s=np.cos(e),np.sin(e); return X@np.array([[c,s,0],[-s,c,0],[0,0,1]]).T
VIEWS=((0,0),(50,10),(90,5),(140,20))
def show(z,Q,size=330,sc=520,ce=(0,.3,0.05)): V=skin(z,Q); return np.hstack([draw(cam(V-np.array(ce),*v),z['T'],z['C'],size,sc,(0,0,0),'side') for v in VIEWS])
