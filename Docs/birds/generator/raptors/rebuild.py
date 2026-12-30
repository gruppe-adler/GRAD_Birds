"""rebuild.py <file or folder/pattern below the addon>...   asks the running Workbench to build resources (works while Windows is locked; the automatic import does not)"""
import sys,socket,struct,json,glob,os,time
A=os.environ['GZ_ADDON']+'/'
S=lambda t:struct.pack('<i',len(t.encode()))+t.encode()
def call(func,**p):
    p['APIFunc']=func; s=socket.create_connection(('127.0.0.1',5775),30); s.sendall(struct.pack('<i',1)+S('grad_birds')+S('JsonRPC')+S(json.dumps(p))); s.settimeout(60); d=b''
    try:
        while True:
            b=s.recv(65536)
            if not b: break
            d+=b
            if b'initiated' in d or b'"message"' in d: break
    except socket.timeout: pass
    s.close(); return d
if __name__=='__main__':
    t0=time.time(); n=bad=0
    for pat in sys.argv[1:]:
        for f in sorted(glob.glob(A+pat)):
            r=os.path.relpath(f,A).replace('\\','/'); d=call('EMCP_WB_Resources',action='rebuild',path=r,buildRuntime=True); n+=1
            if b'initiated' not in d: bad+=1; print(r,d[:200])
    print(n,'asked,',bad,'refused,',round(time.time()-t0),'s')
