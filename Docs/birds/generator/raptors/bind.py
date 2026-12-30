"""Bind pose of the game's birds: bind(name) -> names, parent list, 4x4 world matrices (game axes: x right, y up, z forward)"""
import sys,struct,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from skel import raw
import numpy as np
def rot(q):
    x,y,z,w=q; return np.array([[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],[2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],[2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)]])
def parse(names,d):
    N=len(names); L=[]; sib=[]; ch=[]
    for k in range(N):
        o=4+36*k; m=np.eye(4); m[:3,3]=struct.unpack('<3f',d[o+8:o+20]); m[:3,:3]=rot(struct.unpack('<4f',d[o+20:o+36])); L.append(m)
        s,c=struct.unpack('<2H',d[o+36:o+40]); sib.append(s); ch.append(c)
    par=[-1]*N
    ch[0]=1
    for k in range(N):
        c=ch[k]
        while c!=65535 and c<N: par[c]=k; c=sib[c]
    W=[None]*N
    def w(k,d=0):
        if W[k] is None: W[k]=L[k] if par[k]<0 or d>N else w(par[k],d+1)@L[k]
        return W[k]
    for k in range(N): w(k)
    return par,W
def bind(n):
    names,d=raw(n); names=[x for x in names if x!='pigeon']; p,W=parse(names,d); return names,p,W
if __name__=='__main__':
    for n in ('Larus_argentatus','Columba_livia_domestica'):
        a,p,W=bind(n); print(n)
        for k in range(len(a)):
            if a[k] in 'Pelvis Head Jaw L_arm L_elb L_wrist L_wrist_5a L_wrist_5b L_wrist_2a L_wrist_2b L_wrist_3b L_elb_3a L_arm_2a R_wrist_5b LLeg1 LLeg2 LLeg3 LLegAnkle LLegDigit21 Tail_1 Tail_3 Tail_3_L'.split(): print('  %-12s <- %-10s'%(a[k],a[p[k]]),W[k][:3,3].round(3),'x axis',W[k][:3,0].round(2))
