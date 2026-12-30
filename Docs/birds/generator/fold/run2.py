"""run2.py: the same sum as GZ_BirdPose.LayWings, read from GZ_BirdFolds.c -> work/lay_<Kind>.jpg"""
import os
from lib2 import *; import re; from scipy.spatial.transform import Rotation as Ro
A=os.environ['GZ_ADDON']+'/Scripts/Game/Birds/GZ_BirdFolds.c'; t=open(A).read(); BO=re.findall(r'"(\w+)"',re.search(r'BONES = \{(.*?)\}',t)[1]); n3=lambda M:(lambda t:t[0]@t[2])(np.linalg.svd(M[:3,:3])); RV=lambda v:Ro.from_rotvec(v,degrees=True).as_matrix()
def fold(k):
    b=re.search(r'Add\("GZ_Bird_%s", ([\d.]+),(.*?)\{(.*?)\},\s*\{(.*?)\}\)'%k,t,re.S); V=lambda s:[np.array([float(x) for x in q.split()]) for q in re.findall(r'"([^"]+)"',s)]; return float(b[1]),V(b[2]),V(b[3]),V(b[4])
def lay(s,P,F,close,spread,stroke=0,twist=0,hand=1):
    size,h,T,O=F; Q=np.zeros_like(P); B=s['B']
    for i,p in enumerate(s['par']):
        b=B[i]; e=np.eye(4)
        if 'Plate' in b: e[:3,:3]*=1e-3
        if b[2:] in BO and b[:2] in('L_','R_'):
            j=BO.index(b[2:]); d=b[0]=='R'; n=2*j+d; e[:3,:3]=rot(*(T[n]*close))@RV(O[n]*spread*(hand if b[2:7]=='wrist' else 1))
            if j==0: g=1 if d else -1; e[:3,:3]=e[:3,:3]@RV(h[2+d]*stroke*spread*g)@RV(-h[4+d]*twist*spread)*(1+(size-1)*close); e[:3,3]=h[d]*min(1,close+spread)
        Q[i]=(P[i] if p<0 else Q[p]@np.linalg.inv(P[p])@P[i])@e
    return Q
def motion(ph): c=np.cos(2*np.pi*ph); up=max(0,-np.sin(2*np.pi*ph)); return dict(stroke=12+42*c,twist=14+38*up,hand=1-.42*up)
if __name__=='__main__':
    for k in sys.argv[1:]:
        s=get(f'GZ_Bird_{k}_Sit'); P=base(s,k); F=fold(k); S_=skin(s,lay(s,P,F,0,1,**motion(0))); ce=tuple((S_.min(0)+S_.max(0))/2); H=120/np.ptp(S_,axis=0).max()
        cv2.imwrite(R+f'work/lay_{k}.jpg',np.vstack([show(s,Q,250,H,ce) for Q in [lay(s,P,F,1-x,x) for x in (0,.3,.6,.85)]+[lay(s,P,F,.65,.35,35),lay(s,P,F,.65,.35,-30)]+[lay(s,P,F,0,1,**motion(f)) for f in (0,.3,.55,.75)]])[...,::-1])
