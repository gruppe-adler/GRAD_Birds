"""cmpbones.py <xob> [game model]: bones of a built .xob against the game's skeleton"""
import sys,re,struct,os; sys.path.insert(0,'tools')
import numpy as np, bind as B
b=open(sys.argv[1],'rb').read(); g=sys.argv[2] if len(sys.argv)>2 else 'Larus_argentatus'
print(b[:4],[ (m.start()) for m in re.finditer(b'Scene_Root',b)][:4], 'HEAD' ,b.find(b'HEAD'))
def raw(b):
    i=b.index(b'Scene_Root'); s=b[i:]; names=[]; p=0
    while True:
        e=s.index(b'\0',p); t=s[p:e]
        if not re.fullmatch(rb'[A-Za-z][A-Za-z0-9_]*',t): break
        names.append(t.decode()); p=e+1
    return names,s[p:]
names,d=raw(b); print(len(names),names)
G,gp,GW=B.bind(g); print(len(G),'missing',[x for x in G if x not in names],'extra',[x for x in names if x not in G])
o=next(o for o in range(0,16) if struct.unpack("<4f",d[o+20:o+36])==(0,0,0,1)); p,W=B.parse(names,b"\0"*(4-o)+d if o<=4 else d[o-4:])
for k,n in enumerate(names):
    if n in G:
        j=G.index(n); e=abs(W[k]-GW[j]); par=names[p[k]] if p[k]>=0 else None; q=G[gp[j]] if gp[j]>=0 else None
        if k<6 or e.max()>1e-3 or par!=q: print(f'{n:14} pos {e[:3,3].max():.4f} rot {e[:3,:3].max():.4f} parent {par} / {q}')
