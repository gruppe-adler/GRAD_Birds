"""solve.py <kinds>: turns of the wing bones that lay the wings of the flying model into the outline of the sitting one, on top of the last pose of the landing -> fold/<kind>.json, picture work/bk/fold_<kind>.jpg"""
import sys,json; sys.path.insert(0,'fold'); from lib import *
from scipy.optimize import least_squares
from scipy.ndimage import distance_transform_edt,map_coordinates,gaussian_filter
BONES=['arm','elb','wrist','wrist_5a','wrist_5b','wrist_2a','wrist_2b','wrist_3a','wrist_3b','elb_2a','elb_3a','elb_1a','arm_2a','wrist_1a']
def solve(k,side='L'):
    M_=-1. if side=='R' else 1.   # the right wing is looked at in a mirror, it has weights of its own
    z=load(k); s=load(k+'_Sit'); P=idle(z,s,k); gullk='LLegDigit32' not in z['B']
    if False:   # before the landing model:     # stands much more upright than it lands: its own body is the measure
        wg=z['w'][:,[i for i,b in enumerate(z['B']) if b[:2] in ('L_','R_')]].sum(1)<.15; q=skin(z,P); s=dict(S=q*[1.0 if gullk else 1.06,1,1],w=z['w'],B=z['B'],T=z['T'][wg[z['T']].all(1)],P=P)
    B=z['B']; use=[b for b in BONES if side+'_'+b in B]; S=s['S']; L=np.ptp(S[:,2]); G=400/L; c0=S[:,1].min()-.1*L; c1=S[:,2].min()-.1*L; H=int(1.2*L*G)
    if True:   # place of the sitting body seen from the left: outline and how far out its side is
        W=s['w']; nm=s['B']; head=[nm.index(b) for b in ('Neck_2','Neck_3','Head','Jaw','Beak') if b in nm]; leg=[i for i,b in enumerate(nm) if 'Leg' in b]; bad=W[:,head+leg].sum(1)>.4
        T=s['T'][~bad[s['T']].any(1)]; mask=np.zeros((H,H),np.uint8); depth=np.zeros((H,H),np.float32); T=T[np.argsort(-S[T][...,0].mean(1))]
        for t in T:
            q=np.c_[(S[t,2]-c1)*G,(S[t,1]-c0)*G].round().astype(np.int32); cv2.fillConvexPoly(mask,q,1)
            if S[t,0].mean()<0: cv2.fillConvexPoly(depth,q,float(-S[t,0].mean()))
        inn=distance_transform_edt(mask)/G; out,idx=distance_transform_edt(mask==0,return_indices=True); out=out/G; sd=out-inn; depth=gaussian_filter(depth[idx[0],idx[1]],3)
    def at(M,p): return map_coordinates(M,[(p[:,1]-c0)*G,(p[:,2]-c1)*G],order=1,mode='nearest')
    wing=[i for i,b in enumerate(B) if b.startswith(side+'_')]; wt=z['w'][:,wing].sum(1); rng=np.random.default_rng(1)
    v=np.where(wt>.6)[0]; pick=np.sort(rng.choice(v,min(500,len(v)),replace=False)); E=np.vstack([z['T'][:,[0,1]],z['T'][:,[1,2]],z['T'][:,[2,0]]]); E=E[(wt[E]>.3).all(1)]; e0=np.linalg.norm(z['V'][E[:,0]]-z['V'][E[:,1]],axis=1); E=E[e0>1e-5]; e0=e0[e0>1e-5]
    dom=z['w'].argmax(1); cross=np.where(dom[E[:,0]]!=dom[E[:,1]])[0]; ce=rng.choice(cross,min(350,len(cross)),replace=False); E=E[ce]; e0=e0[ce]
    TW=z['T'][(wt[z['T']]>.8).all(1)]; TW=TW[rng.choice(len(TW),min(260,len(TW)),replace=False)]; ref=np.argmin(np.abs(z['P'][B.index('L_wrist')][1,:3]-1)) if False else None
    n0=np.cross(z['V'][TW[:,1]]-z['V'][TW[:,0]],z['V'][TW[:,2]]-z['V'][TW[:,0]]); top=np.sign(n0[:,1])*M_; top[top==0]=1
    span=np.abs(z['V'][v,0]); far=v[np.argsort(-span)[:12]]                      # the longest feathers
    tl=nm.index('Tail_1'); tail=s['P'][tl][:3,3]; body=~bad&((s['w'][:,[i for i,b in enumerate(nm) if b[:2] in ('L_','R_')]].sum(1)<.15) if False else True); zr=S[body,2].min(); dorsal=lambda zz: S[body&(np.abs(S[:,2]-zz)<.03*L),1].max()
    zt=zr+.30*(tail[2]-zr)+.02*L; goal=np.array([0,dorsal(zt)-.035*L,zt]); 
    ids=np.unique(np.r_[pick,E.ravel(),TW.ravel(),far]); loc=np.full(len(z['S']),-1); loc[ids]=np.arange(len(ids)); n=len(use)
    inv=np.linalg.inv(z['bind']); Vh=np.c_[z['V'][ids],np.ones(len(ids))]; act=np.where(z['w'][ids].sum(0)>0)[0]; pre=np.einsum('vb,bij,vj->vbi',z['w'][ids][:,act],inv[act],Vh)
    def place(x): e={side+'_'+b:rot(*x[3*i:3*i+3]) for i,b in enumerate(use)}; Q=pose(z,P,e); return np.einsum('bij,vbj->vi',Q[act],pre)[:,:3]*[M_,1,1]
    p0=place(np.zeros(3*n)); far0=np.maximum(at(sd,p0[loc[pick]]),0)
    def res(x):
        p=place(x)
        a=p[loc[pick]]; r1=np.maximum(at(sd,a)+.012*L,0)/L*9; hw=at(depth,a); r2=(-a[:,0]-hw-.012*L)/L*5; r2=np.where(r2>0,r2*1.0,r2*1.6)
        ed=np.linalg.norm(p[loc[E[:,0]]]-p[loc[E[:,1]]],axis=1)/e0-1; r3=np.where(ed>0,ed*.10,ed*.02); r3=np.clip(r3,-1,1.5)
        t=p[loc[TW]]; m=np.cross(t[:,1]-t[:,0],t[:,2]-t[:,0]); m/=np.linalg.norm(m,axis=1)[:,None]+1e-12; r4=(1-(-m[:,0]*top))*.12
        f=p[loc[far]]; r5=((f[:,1:]-goal[1:])/L*3.0).ravel()
        h=place(x*.5)[loc[pick]]; r6=np.maximum(at(sd,h)-far0*.6,0)/L*4                    # half closed: not further out than on a straight way
        return np.concatenate([r1,r2,r3,r4,r5,x/60*.24,r6])
    best=None; import glob; gull='LLegDigit32' not in B; starts=[np.zeros(3*n)]
    for f in glob.glob(f'fold/*_{side}.json'):          # what was found for the relatives is a good start
        if (os.path.basename(f).split('_')[0] in ('Eagle','Vulture','BeardedVulture'))==gull: t=json.load(open(f)); starts.append(np.array([t.get(side+'_'+b,[0,0,0]) for b in use]).ravel())
    starts=[starts[0]]+sorted(starts[1:],key=lambda x:np.sum(res(x)**2))[:3]
    if gull: starts.append(np.array([json.load(open(f'fold/Eagle_{side}.json')).get(side+'_'+b,[0,0,0]) for b in use]).ravel())
    lim=np.tile([105,85,105],n)
    if gull: lim=np.full(3*n,62.)                    # else the long fingers go up over the back
    for x0 in starts:
        r=least_squares(res,np.clip(x0,-lim*.98,lim*.98),method='trf',max_nfev=35,bounds=(-lim,lim),x_scale=20,diff_step=1e-3)
        if best is None or r.cost<best.cost: best=r
    c=[np.sum(q**2) for q in np.split(res(best.x),np.cumsum([len(pick),len(pick),len(E),len(TW),2*len(far),3*n]))]
    print(k,side,'cost %.2f'%best.cost,'outline/side/edges/normals/tips/size/half',np.round(c,2),'largest %.0f'%np.abs(best.x).max(),flush=True)
    return {side+'_'+b:best.x[3*i:3*i+3].round(1).tolist() for i,b in enumerate(use)}
def show(k,turns):
    z=load(k); s=load(k+'_Sit'); P=idle(z,s,k); S=s['S']; L=np.ptp(S[:,2]); C,D=tint(z,k),tint(s,k+'_Sit'); sc=340/L; ce=(0,S[:,1].mean(),S[:,2].mean()); V0=skin(z,P); V=skin(z,pose(z,P,{b:rot(*v) for b,v in turns.items()}))
    o=np.hstack([draw(V0,z['T'],C,420,sc,ce),draw(V,z['T'],C,420,sc,ce),draw(S,s['T'],D,420,sc,ce),draw(V,z['T'],C,420,sc,ce,'front'),draw(V,z['T'],C,420,sc,ce,'top')]); cv2.imwrite(f'work/bk/fold_{k}.jpg',o[...,::-1])
if __name__=='__main__':
    for a in sys.argv[1:]:
        k,side=a.split(':'); json.dump(solve(k,side),open(f'fold/{k}_{side}.json','w'))
