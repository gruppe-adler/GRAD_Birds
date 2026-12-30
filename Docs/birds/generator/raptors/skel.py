import re,struct,sys
import numpy as np
def raw(n):
    b=open(f'tex/{n}_head.bin','rb').read(); i=b.index(b'Scene_Root'); 
    s=b[i:]; names=[]; p=0
    while True:
        e=s.index(b'\0',p); t=s[p:e]
        if not re.fullmatch(rb'[A-Za-z][A-Za-z0-9_]*',t): break
        names.append(t.decode()); p=e+1
    return names,s[p:]
if __name__=='__main__':
    for n in ('Larus_argentatus','Columba_livia_domestica'):
        names,d=raw(n); print(n,len(names),names); q=[]
        for o in range(0,2600):
            v=struct.unpack('<4f',d[o:o+16])
            if all(abs(x)<=1.0001 for x in v) and abs(sum(x*x for x in v)-1)<2e-5: q.append(o)
        print(q[:80]); print(d[:90].hex(' '))
