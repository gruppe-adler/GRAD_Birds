import sys,re,struct
sys.path.insert(0,sys.argv[1]+'/Docs')
from xob_tris import _lz4
import numpy as np
d=open(sys.argv[2],'rb').read(); o=12
while o<len(d)-8:
    tag,n=d[o:o+4],struct.unpack('>I',d[o+4:o+8])[0]; print(tag,n)
    if tag==b'HEAD': head=d[o+8:o+8+n]
    o+=8+n
for k,m in enumerate(re.finditer(b'LZO4',head)):
    v=struct.unpack('<7I',head[m.end():m.end()+28]); print('LOD',k,v,'at',m.start())
    off,packed,raw=v[4:]
    src=d[off:off+packed]; p=0; out=bytearray()
    while p+4<=len(src) and len(out)<raw:
        ln=struct.unpack('<I',src[p:p+4])[0]&0x7fffffff; _lz4(src[p+4:p+4+ln],out); p+=4+ln
    open(sys.argv[3]+f'_lod{k}.bin','wb').write(out); print(len(out))
open(sys.argv[3]+'_head.bin','wb').write(head)
s=[(m.start(),m.group().decode()) for m in re.finditer(rb'[\x20-\x7e]{5,}',head)]; print(s[:70])
