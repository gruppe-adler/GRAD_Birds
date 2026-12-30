"""xobmesh.py: drawn mesh of a static .xob, finest level: mesh(path) -> P (n,3), F (m,3), sections read, sections, section of each triangle.
The record of a level holds 104 bytes per section: box at 36, then at 76 as u16: triangles, V corners, V2 (corners with their own attributes).
A section is 3T u16 (corners), 3T u16 (for shadows), V positions of 12 bytes, V2 rows of attributes (28 or 32 bytes)"""
import sys,struct,os; H=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,H+'/../tools')
import numpy as np, poletop as PT
def mesh(path):
    h,r=PT.lods(path); b=r[0][0]; m=h.index(b'LZO4'); k=struct.unpack('<I',h[m+4:m+8])[0]; P=[];F=[];S=[];n=0; ends=[0]; got=0
    for i in range(k):
        u=m+104*i; lo,hi=np.array(struct.unpack('<6f',h[u+36:u+60])).reshape(2,3); T0,V,V2=struct.unpack('<3H',h[u+76:u+82]); hit=None
        def ok(o,T):
            q=o+12*T
            if o<0 or q+12*V>len(b): return False
            f=np.frombuffer(b[o:o+6*T],'<u2')
            if f.max(initial=0)>=V: return False
            v=np.frombuffer(b[q:q+12*V],'<f4').reshape(-1,3)
            with np.errstate(all='ignore'): return bool(np.isfinite(v).all() and abs(v.min(0)-lo).max()<.05 and abs(v.max(0)-hi).max()<.05)
        for T in (T0,T0+65536,T0+131072):
            for e in ends:
                for d in [0]+[s*j for j in range(2,66,2) for s in(1,-1)]:
                    if ok(e+d,T): hit=(e+d,T); break
                if hit: break
            if hit: break
        if not hit:      # anywhere after the last one
            for o in range(max(min(ends)-64,0)//2*2,len(b)-12*T0-12*V+1,2):
                if b[o+1]==0 and struct.unpack_from('<H',b,o)[0]<V and ok(o,T0): hit=(o,T0); break
        if not hit: ends=[e+12*T0+12*V+w*V2 for e in ends for w in (28,32)][:16]; continue
        o,T=hit; q=o+12*T; P.append(np.frombuffer(b[q:q+12*V],'<f4').reshape(-1,3).astype(float)); F.append(np.frombuffer(b[o:o+6*T],'<u2').reshape(-1,3).astype(int)+n); S.append(np.full(T,i)); n+=V; got+=1
        ends=[q+12*V+w*V2 for w in (28,32,24,20,36,40)]
    return (np.concatenate(P),np.concatenate(F),got,k,np.concatenate(S)) if P else (None,None,0,k,None)
if __name__=='__main__':
    import glob
    for f in sys.argv[1:] or sorted(glob.glob(H+'/xob/*.xob')):
        P,F,g,k,s=mesh(f); print(('' if g==k else '!!! ')+'%-34s %d of %d %s'%(os.path.basename(f),g,k,'' if P is None else '%6d corners %6d triangles, median edge %.2f'%(len(P),len(F),np.median(np.linalg.norm(P[F[:,0]]-P[F[:,1]],axis=1)))),flush=True)
