"""lift.py <Kind> <L|R>: turn, way and size of the arm (and small turns of the joints behind it) that lay the wing of the gull's clip onto the closed wing (plate) of the standing model -> fold/lift_<Kind>_<side>.json"""
from lib2 import *; import json; from scipy.optimize import least_squares; from scipy.ndimage import distance_transform_edt,map_coordinates,gaussian_filter; from scipy.spatial import cKDTree
k,side=sys.argv[1:3]; m_=-1. if side=='R' else 1.; z=get(f'GZ_Bird_{k}_Land'); s=get(f'GZ_Bird_{k}_Sit'); P=base(z,k); B=z['B']
pl=s['w'][:,[s['B'].index(side+'Plate'),s['B'].index(side+'PlateB')]].sum(1)>.1; S=skin(s,s['P'])*[m_,1,1]; T=s['T'][pl[s['T']].all(1)]; q=S[pl]; u_=np.ptp(q[:,2])/.5; L=.6*u_; G=500./u_; c0,c1=q[:,1].min()-.15*u_,q[:,2].min()-.15*u_; H,W=int((np.ptp(q[:,1])+.3*u_)*G),int((np.ptp(q[:,2])+.3*u_)*G); mask=np.zeros((H,W),np.uint8); dep=np.zeros((H,W),np.float32)
for t in T[np.argsort(-S[T][...,0].mean(1))]: c=np.c_[(S[t,2]-c1)*G,(S[t,1]-c0)*G].round().astype(np.int32); cv2.fillConvexPoly(mask,c,1); cv2.fillConvexPoly(dep,c,float(-S[t,0].mean()))
o,ix=distance_transform_edt(mask==0,return_indices=True); sd=(o-distance_transform_edt(mask))/G; dep=gaussian_filter(dep[ix[0],ix[1]],4); at=lambda M,p:map_coordinates(M,[(p[:,1]-c0)*G,(p[:,2]-c1)*G],order=1,mode='nearest')
wi=[i for i,b in enumerate(B) if b.startswith(side+'_')]; wt=z['w'][:,wi].sum(1); rng=np.random.default_rng(1); v=np.where(wt>.7)[0]; v=rng.choice(v,min(900,len(v)),replace=False); inv=np.linalg.inv(z['bind']); act=np.where(z['w'][v].sum(0)>0)[0]; pre=np.einsum('vb,bij,vj->vbi',z['w'][v][:,act],inv[act],np.c_[z['V'][v],np.ones(len(v))])
yy,xx=np.nonzero(mask); g=rng.choice(len(yy),260,replace=False); cover=np.c_[yy[g]/G+c0,xx[g]/G+c1]
J=['elb','wrist','wrist_5a','wrist_5b','wrist_2a','wrist_3a','elb_2a','elb_3a']; J=[j for j in J if side+'_'+j in B]; ia=B.index(side+'_arm'); na=7
def pose2(x,f=1.):
    Q=np.zeros_like(P); E={side+'_'+j:rot(*(x[na+3*i:na+3*i+3]*f)) for i,j in enumerate(J)}
    for i,p in enumerate(z['par']):
        e=np.eye(4)
        if i==ia: e[:3,:3]=rot(*(x[:3]*f))*(1+(x[6]-1)*f)
        elif B[i] in E: e[:3,:3]=E[B[i]]
        Q[i]=(P[i] if p<0 else Q[p]@np.linalg.inv(P[p])@P[i])@e
        if i==ia: Q[i][:3,3]+=x[3:6]*f/20*u_      # way in the space of the model
    return Q
def place(x): return np.einsum('bij,vbj->vi',pose2(x)[act],pre)[:,:3]*[m_,1,1]
def res(x):
    p=place(x); r1=np.maximum(at(sd,p)+.004*u_,0)/L*9; r2=(-p[:,0]-at(dep,p)-.002*u_)/L*4; r2=np.where(r2>0,r2,r2*1.6); d=cKDTree(p[:,1:]).query(cover)[0]; r3=np.maximum(d-.012*u_,0)/L*14
    return np.r_[r1,r2,r3,x[:3]/90*.3,(x[6]-.95)*2.0,x[na:]/45*.45]
n=na+3*len(J); lo=np.r_[[-100]*3,[-4]*3,.68,[-38]*(n-na)]; hi=np.r_[[100]*3,[4]*3,1.05,[38]*(n-na)]; best=None
gull='LLegDigit32' not in B; starts=[]
if side=='R':      # the mirrored left wing
    d=json.load(open(R+f'fold/lift_{k}_L.json')); g_=-1 if gull else 1; x0=np.r_[np.array(d['arm'])*g_,np.array(d['way'])*[-1,1,1]*20/u_,d['size'],np.concatenate([np.array(d['joints'][j])*g_ for j in J])]; starts=[np.clip(x0,lo+1e-3,hi-1e-3)]
else:
    for a in ([0,0,0],[25,0,0],[-25,0,0],[0,0,25],[0,0,-25]): x0=np.zeros(n); x0[:3]=a; x0[6]=.85; x0[4]=1.4; starts.append(x0)
for x0 in starts:
    r=least_squares(res,x0,bounds=(lo,hi),x_scale=np.r_[[20]*3,[1]*3,.1,[12]*(n-na)],diff_step=1e-2,max_nfev=14)
    if best is None or r.cost<best.cost: best=r
r=least_squares(res,best.x,bounds=(lo,hi),x_scale=np.r_[[20]*3,[1]*3,.1,[12]*(n-na)],diff_step=2e-3,max_nfev=25); x=r.x
print(k,side,'cost %.2f'%r.cost,'length %.2f'%np.ptp(q[:,2]),'turn',x[:3].round(1),'way mm',(x[3:6]*50*u_).round(0),'size %.2f'%x[6],'joints largest %.0f'%abs(x[na:]).max(),flush=True)
json.dump(dict(arm=x[:3].tolist(),way=(x[3:6]/20*u_).tolist(),size=float(x[6]),long=float(np.ptp(q[:,2])),joints={j:x[na+3*i:na+3*i+3].tolist() for i,j in enumerate(J)}),open(R+f'fold/lift_{k}_{side}.json','w'))
