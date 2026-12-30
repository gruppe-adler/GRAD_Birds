"""voicepack.py: every recording of a voice gets a sound event of its own (SOUND_CALL_1, SOUND_CALL_2 ...) and a curve of how far the bill is open, 25 steps a second, digits 0-9.
The curves go into the prefabs of the flocks (m_aVoices "event:digits"). The old events stay. Can be run again."""
import re,glob,os,sys,numpy as np,soundfile as sf
B=os.environ['GZ_BIRDS']+'/'; A=os.environ['GZ_ADDON']+'/'; RATE=25
def wav(path):
    for r in (A,B+'work/vwav/data_data008/',B+'work/vwav/data_data007/'):
        if os.path.exists(r+path): return r+path
    raise SystemExit('missing '+path)
def curve(path):
    x,sr=sf.read(wav(path)); x=x.mean(1) if x.ndim>1 else x; n=sr//RATE; h=max(sr//400,1); x=np.r_[x,np.zeros(n)]
    X=np.diff(x,prepend=x[:1])      # rumble does not count
    k=len(X)//h; r=np.sqrt((X[:k*h].reshape(k,h)**2).mean(1)); r=np.convolve(r,np.ones(5)/5,'same'); per=n/h; m=int(len(r)/per); v=np.array([r[int(i*per):int((i+1)*per)].max(initial=0) for i in range(m)]); top=np.percentile(v[v>v.max()*.08],90) if v.max()>0 else 1; v=np.clip(v/top,0,1); v=np.where(v<.13,0,((v-.13)/.87)**.6)
    d=''.join(str(int(round(q*9))) for q in v).rstrip('0')+'0'; return d
def section(t,name): i=t.index(f'\n {name} {{')+1; return i,t.index('\n }\n',i)
def node(t,sec,ident):
    a,b=section(t,sec); i=t.index(f'   id {ident}\n',a); assert i<b; s=t.rindex('\n  ',0,t.rindex('\n',0,i))
    s=t.rfind('\n  ',a,i); 
    while t[s+3]==' ' : s=t.rfind('\n  ',a,s)
    e=t.index('\n  }\n',i)+5; return s+1,e
only=sys.argv[1:]
for f in sorted(glob.glob(A+'Sounds/Animals/Birds/*.acp')):
    n=os.path.basename(f)[8:-4]
    if only and n not in only: continue
    t=open(B+f'backup_beak/snd/{os.path.basename(f)}.bak').read(); et=A+f'Prefabs/Animals/Birds/GZ_BirdFlock_{n}.et'; E=open(et).read(); used=[m for m in re.findall(r' m_s(?:Call|Song) "(SOUND_\w+)"',E)]; out=[]; k=40
    for ev in used:
        i=t.index(f'name "{ev}"\n'); snd=int(re.findall(r'   id (\d+)\n',t[:i])[-1]); a,b=node(t,'sounds',snd); S=t[a:b]; sh=int(re.search(r'id (\d+)\n\s*port 65',S)[1]); a,b=node(t,'shaders',sh); H=t[a:b]; bk=[int(q) for q in re.findall(r'id (\d+)\n\s*port 65',H) if f'\n   id {q}\n' in t[slice(*section(t,'banks_local'))]]; assert len(bk)==1,(n,ev,bk); bk=bk[0]; a,b=node(t,'banks_local',bk); K=t[a:b]; files=re.findall(r'Filename "(\{\w+\}[^"]+)"',K)
        for q,w in enumerate(files):
            k+=1; ids=(k*1024+9,k*1024+18,k*1024+4); assert ids[1]<65536 and not any(f' id {z}\n' in t for z in ids); y=1600+k*190; rep=lambda s:re.sub(r'tl (\S+) \S+',lambda m:f'tl {m[1]} {y}',s,count=1)
            s1=rep(S.replace(f'   id {snd}\n',f'   id {ids[0]}\n',1).replace(f'"{ev}"',f'"{ev}_{q+1}"').replace(f'id {sh}\n',f'id {ids[1]}\n')); h1=rep(H.replace(f'   id {sh}\n',f'   id {ids[1]}\n',1).replace(f'id {bk}\n',f'id {ids[2]}\n')); h1=re.sub(r'name "([^"]+)"',lambda m:f'name "{m[1]} {q+1}"',h1,count=1)
            i=K.index('   Samples {\n'); k1=rep(K.replace(f'   id {bk}\n',f'   id {ids[2]}\n',1)); i=k1.index('   Samples {\n'); k1=k1[:i]+f'   Samples {{\n    AudioBankSampleClass Sample {{\n     Filename "{w}"\n    }}\n   }}\n  }}\n'; k1=re.sub(r'name "([^"]+)"',lambda m:f'name "{m[1]} {q+1}"',k1,count=1)
            for sec,x in (('sounds',s1),('shaders',h1),('banks_local',k1)): a,b=section(t,sec); t=t[:b+1]+x+t[b+1:]
            for port in (65,5):
                l=f'      ConnectionClass connection {{\n       id {snd}\n       port {port}\n      }}\n'; assert t.count(l)==1,(n,ev,port,t.count(l)); t=t.replace(l,l+l.replace(str(snd),str(ids[0])))
            out.append(f'{ev}_{q+1}:'+curve(w.split('}',1)[1]))
    assert t.count('{')==t.count('}'); open(f,'w',newline='\n').write(t)
    E=re.sub(r' m_aVoices \{\n(  "[^"]*"\n)* \}\n','',E); i=E.rindex('}'); E=E[:i]+' m_aVoices {\n'+''.join(f'  "{x}"\n' for x in out)+' }\n}\n'; open(et,'w',newline='\n').write(E)
    print(n,len(out),'voices, seconds',' '.join('%.1f'%((len(x.split(':')[1]))/RATE) for x in out),out[0][:90] if out else '')
