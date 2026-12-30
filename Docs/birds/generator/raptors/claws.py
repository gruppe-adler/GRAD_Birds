"""claws.py: three own joints for every toe (LLegToe1a..c = inner, 2 middle, 3 outer, 4 hind), children of the foot. Positions: the bird as it stands, x right, y forward, z up"""
import numpy as np
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
DIG={1:'LegDigit11',2:'LegDigit21',3:'LegDigit31',4:'LegDigit32'}; J1,J2,DW=.44,.73,.07      # joints: share of the way from the ankle to the tip of the claw
class Claws:
    def __init__(s,names,par,BB,K4,P,masks,ankle):      # masks: (side, toe) -> points of the toe; ankle: side -> (x,y) of the middle of the foot
        s.n0=len(names); s.names=list(names); s.par=list(par); s.BB=[np.array(b,float) for b in BB]; s.K=[np.array(k,float) for k in K4]; ix={k:i for i,k in enumerate(names)}; s.toe={}
        for (sd,t),m in masks.items():
            q=P[m]; o=np.array(ankle[sd]); v=q[:,:2]-o; r=np.hypot(*v.T); far=r>np.quantile(r,.85); d=v[far].mean(0); d/=np.hypot(*d); r=v@d; L=np.quantile(r,.995); own=sd+DIG[t]; like=ix[sd+'LegDigit21']; pa=ix[sd+'LegAnkle']; Ks=s.K[like][:3,:3]@s.BB[like][:3,:3]; Ks=Ks/np.linalg.norm(Ks,axis=0); x0=Ks[:,np.argmax(abs(Ks[0]))]; side=np.array([d[1],-d[0],0.]); side*=np.sign(side@x0) or 1
            # the frame of the toe bone, turned about the vertical until its axis across the foot is square to this toe
            a=np.arctan2(side[1],side[0])-np.arctan2(x0[1],x0[0]); c,sn=np.cos(a),np.sin(a); R=np.array([[c,-sn,0],[sn,c,0],[0,0,1]])@Ks; new=[]
            def mid(f): k=abs(r-f*L)<.09*L; k=k if k.sum()>2 else abs(r-f*L)<.2*L; z=(q[k,2].min()+q[k,2].max())/2; return np.r_[o+d*f*L,z]
            for tag,f in (('a',.16),('b',J1),('c',J2)):
                M=np.eye(4); M[:3,:3]=np.linalg.inv(s.K[pa][:3,:3])@R; M[:3,:3]/=np.linalg.norm(M[:3,:3],axis=0); M[:3,3]=(np.linalg.inv(s.K[pa])@np.r_[mid(f),1])[:3]
                s.names.append(f'{sd}LegToe{t}{tag}'); s.par.append(pa); s.BB.append(M); s.K.append(s.K[pa].copy()); pa=len(s.names)-1; new.append(pa)
            s.toe[sd,t]=dict(o=o,d=d,L=L,own=ix.get(own),new=new,ank=ix[sd+'LegAnkle']); print('toe',sd,t,'length %.4f'%L,'direction %.0f'%np.degrees(np.arctan2(d[0],d[1])),'points',int(m.sum()))
    def split(s,W,P,masks):      # hands the weight of the toes on to the new joints
        W=np.c_[W,np.zeros((len(W),len(s.names)-s.n0))]
        for k,m in masks.items():
            t=s.toe[k]; r=(P[m][:,:2]-t['o'])@t['d']/t['L']; c=ss(J2-DW,J2+DW,r); b=ss(J1-DW,J1+DW,r)-c; w=W[m]; src=t['ank']; tot=w[:,src].copy(); new=t['new']
            if t['own'] is not None: tot+=w[:,t['own']]; w[:,t['own']]=0
            h=ss(.06,.26,r); h=np.maximum(h,b+c); w[:,src]=tot*(1-h); w[:,new[0]]=tot*(h-b-c); w[:,new[1]]=tot*b; w[:,new[2]]=tot*c
            W[m]=w
        return W/W.sum(1,keepdims=True)
