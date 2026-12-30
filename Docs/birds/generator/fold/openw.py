"""openw.py <Kind>: turns from the folded wing of the clip to the spread wing of the rest pose, as axis*angle in the space of the bone -> fold/open_<Kind>.json, picture work/open_<Kind>.jpg"""
from lib2 import *; import json; from scipy.spatial.transform import Rotation as Ro
B14=['arm','elb','wrist','wrist_5a','wrist_5b','wrist_2a','wrist_2b','wrist_3a','wrist_3b','elb_2a','elb_3a','elb_1a','arm_2a','wrist_1a']
def n3(M): u,_,v=np.linalg.svd(M[:3,:3]); return u@v
if True:
  pass
for k in sys.argv[1:]:
    s=get(f'GZ_Bird_{k}_Sit'); P=base(s,k); B=s['B']; bi=s['bind']; out={}; w=[bi[B.index(q)][:3,3] for q in ('L_arm','L_elb','L_wrist','L_wrist_5b')]; print(k,'rest pose of the left wing',[x.round(2).tolist() for x in w],'chest',bi[B.index('Chest')][:3,3].round(2))
    # the arm: the rest pose seen from the chest, carried over to the chest that stands (the wing spreads sideways, level)
    for sd in 'LR':
        for b in B14:
            n=sd+'_'+b
            if n not in B: continue
            i=B.index(n); p=s['par'][i]; Li=n3(P[p]).T@n3(P[i])
            if b=='arm': want=n3(bi[i]); Lo=n3(P[p]).T@want      # as in the space of the model
            else: Lo=n3(bi[p]).T@n3(bi[i])
            out[n]=Ro.from_matrix(Li.T@Lo).as_rotvec(degrees=True).round(2).tolist()
    out['axis']={sd:(n3(bi[B.index(sd+'_arm')]).T@np.array([0,0,1.])).round(4).tolist() for sd in 'LR'}; json.dump(out,open(R+f'fold/open_{k}.json','w')); print('  arm',out['L_arm'],out['R_arm'],'wrist',out['L_wrist'],out['R_wrist'])
    lift={sd:json.load(open(R+f'fold/lift_{k}_{sd}.json')) for sd in 'LR'}
    def go(f,beat):
        Q=np.zeros_like(P)
        for i,p in enumerate(s['par']):
            b=B[i]; e=np.eye(4)
            if 'Plate' in b: e[:3,:3]*=1e-3
            if b in out: e[:3,:3]=Ro.from_rotvec(np.array(out[b])*f,degrees=True).as_matrix()
            if b in('L_arm','R_arm'): g=1 if b[0]=='R' else -1; e[:3,:3]=e[:3,:3]@Ro.from_rotvec(np.array(out['axis'][b[0]])*beat*g,degrees=True).as_matrix(); e[:3,3]=n3(P[i]).T@np.array(lift[b[0]]['way'])
            Q[i]=(P[i] if p<0 else Q[p]@np.linalg.inv(P[p])@P[i])@e
        return Q
    S_=skin(s,go(0,0)); ce=tuple((S_.min(0)+S_.max(0))/2); h=150/np.ptp(S_,axis=0).max(); cv2.imwrite(R+f'work/open_{k}.jpg',np.vstack([show(s,go(f,bt),300,h,ce) for f,bt in ((0,0),(.35,0),(.7,0),(1,40),(1,-30))])[...,::-1])
