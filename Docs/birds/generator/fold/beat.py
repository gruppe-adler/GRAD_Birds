"""beat.py <Kind>: one beat of a bird that flaps while it stands. Down = forward and down, back = up with the leading edge turned up and the hand bent"""
from lib2 import *; import json; from scipy.spatial.transform import Rotation as Ro
B14=['arm','elb','wrist','wrist_5a','wrist_5b','wrist_2a','wrist_2b','wrist_3a','wrist_3b','elb_2a','elb_3a','elb_1a','arm_2a','wrist_1a']; n3=lambda M:(lambda t:t[0]@t[2])(np.linalg.svd(M[:3,:3])); RV=lambda v:Ro.from_rotvec(v,degrees=True).as_matrix()
TILT=52.
def motion(ph):      # ph 0..1: 0 top, .5 bottom
    c=np.cos(2*np.pi*ph); up=max(0,-np.sin(2*np.pi*ph)); return dict(stroke=12+42*c,twist=14+38*up,hand=1-.42*up)
def go(s,P,k,m,spread=1.,lean=0):
    B=s['B']; w=json.load(open(R+f'fold/open_{k}.json')); lift={d:json.load(open(R+f'fold/lift_{k}_{d}.json')) for d in 'LR'}; Q=np.zeros_like(P); t=np.radians(TILT); A=np.array([0,np.sin(t),np.cos(t)])
    for i,p in enumerate(s['par']):
        b=B[i]; e=np.eye(4)
        if 'Plate' in b: e[:3,:3]*=1e-3
        if b in w: e[:3,:3]=RV(np.array(w[b])*spread*(m['hand'] if 'wrist' in b else 1))
        if b in ('L_arm','R_arm'): bi=n3(s['bind'][i]); g=1 if b[0]=='R' else -1; e[:3,:3]=e[:3,:3]@RV(bi.T@A*m['stroke']*g)@RV(bi.T@np.array([1.,0,0])*-m['twist']); e[:3,3]=n3(P[i]).T@np.array(lift[b[0]]['way'])
        Q[i]=(P[i] if p<0 else Q[p]@np.linalg.inv(P[p])@P[i])@e
    return Q
if __name__=='__main__':
    for k in sys.argv[1:]:
        s=get(f'GZ_Bird_{k}_Sit'); P=base(s,k); S_=skin(s,go(s,P,k,motion(0),0)); ce=tuple((S_.min(0)+S_.max(0))/2); h=135/np.ptp(S_,axis=0).max(); cv2.imwrite(R+f'work/beat_{k}.jpg',np.vstack([show(s,go(s,P,k,motion(f)),290,h,ce) for f in (0,.17,.33,.5,.67,.83)])[...,::-1])
