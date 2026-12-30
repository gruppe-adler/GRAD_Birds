"""Rest-pose mesh of the game's birds from the unpacked .xob data: birds()[name] = list of sections (P, I, UV, N, ids)"""
import numpy as np, struct
S=__import__('os').environ['GZ_BIRDS']
SEC={'pigeon':('Columba_livia_domestica',8,[(0,38856,2556,(0,.9887,.00759,1.)),(192056,251744,3038,(.011,.8967,.0158,.8617))]),
     'gull':('Larus_argentatus',4,[(0,52848,2849,(.00927,.99323,.00965,.96199)),(181656,188256,562,None)])}
def load(name):
    n,st,secs=SEC[name]; b=open(f'{S}/tex/{n}_lod0.bin','rb').read(); h=open(f'{S}/tex/{n}_head.bin','rb').read(); out=[]
    for i0,ps,V,rg in secs:
        a=np.frombuffer(b[i0:ps],'<u2'); I=a[:len(a)//2].reshape(-1,3).astype(int)
        r=np.frombuffer(b[ps:ps+16*V],'<u4').reshape(-1,4); P=r[:,:3].copy().view('<f4').astype(float); e=ps+16*V+4*V
        raw=np.frombuffer(b[e:e+st*V],'u1').reshape(V,st)[:,:4].copy().view('<i2').astype(float)/32767
        if rg is None: rg=RG2
        u=(raw[:,0]+1)/2*(rg[1]-rg[0])+rg[0]; v=(raw[:,1]+1)/2*(rg[3]-rg[2])+rg[2]
        fn=np.cross(P[I[:,1]]-P[I[:,0]],P[I[:,2]]-P[I[:,0]]); N=np.zeros_like(P)
        for k in range(3): np.add.at(N,I[:,k],fn)
        N/=np.maximum(np.linalg.norm(N,axis=1,keepdims=True),1e-12)
        out.append((P,I,np.stack([u,v],1),N))
    return out
def find2():
    h=open(f'{S}/tex/Larus_argentatus_head.bin','rb').read(); i=h.index(b'LZO4'); seg=h[i:]
    for i in range(120,900):
        g=struct.unpack('<4f',seg[i:i+16])
        if all(1e-4<abs(x)<=1.1 for x in g) and .1<g[1]-g[0] and .02<g[3]-g[2] and min(g)>0:
            w=struct.unpack('<4f',seg[i+16:i+32]); print(i,[round(x,4) for x in g],[float('%.3g'%x) for x in w])
RG2=(.009,.9871,.0397,.9931)
if __name__=='__main__': find2()
