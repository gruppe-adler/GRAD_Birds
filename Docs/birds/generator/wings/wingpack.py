"""wingpack.py: puts the single wing beats (cut.py) into the addon, writes GZ_Bird_Wings.acp with one event for small, middle and large birds, and enters event and reach into the flocks. Can be run again"""
import os,re,glob,json,random,shutil
os.chdir(os.path.dirname(os.path.abspath(__file__))+'/..'); A=os.environ['GZ_ADDON']+'/'; reg='work/guids.json'; G=json.load(open(reg))
def guid(k):
    if k not in G: G[k]='6B'+''.join(random.choice('0123456789ABCDEF') for _ in range(14)); json.dump(G,open(reg,'w'),indent=1)
    return G[k]
D='Sounds/Animals/Birds/'; META=lambda src,rel:re.sub(r'Name "[^"]*"',f'Name "{{{guid(rel)}}}{rel}"',open(A+src).read(),count=1)
# size: (volume dB, full loudness up to m, heard up to m)
SIZE={'Small':(-30,0.5,9,4),'Medium':(-25,0.8,12,4),'Large':(-17,1.5,32,5)}
KIND=dict(Sparrow='Small',Swallow='Small',Pigeon='Medium',Dove='Medium',Roller='Medium',Kestrel='Medium',Magpie='Medium',Chough='Medium',Crow='Medium',Chukar='Medium',Eagle='Large',Vulture='Large',BeardedVulture='Large')
src=open(A+D+'GZ_Bird_Vulture.acp').read(); sec=lambda n:src[src.index(f'\n {n} {{')+1:src.index('\n }\n',src.index(f'\n {n} {{'))+3]
con=lambda port,*l:f'    ConnectionsClass connections {{\n     id {port}\n     links {{\n'+''.join(f'      ConnectionClass connection {{\n       id {i}\n       port {p}\n      }}\n' for i,p in l)+'     }\n    }\n'
snd=sh=bk=am=''; ids=[]
for k,(n,(vol,near,far,slope)) in enumerate(SIZE.items()):
    a,b,c,d=8201+k*1024,20498+k*1024,30724+k*1024,40979+k*1024; ids.append(a); y=80+k*190
    files=[]
    for f in sorted(glob.glob(f'sounds_flight/out/GZ_Bird_Wing{n}_*.wav')): r=D+'Samples/'+os.path.basename(f); open(A+r+'.meta','w',newline='\n').write(META(D+'Samples/GZ_Bird_BigWings_01.wav.meta',r)); shutil.copyfile(f,A+r); files.append(f'{{{guid(r)}}}{r}')
    snd+=f'  SoundClass {{\n   id {a}\n   name "SOUND_WINGS_{n.upper()}"\n   version 5\n   tl -10.909 {y}\n   ins {{\n{con(64,(b,65))}   }}\n   outState 7179\n   outStatePort 181255\n  }}\n'
    sh+=f'  ShaderClass {{\n   id {b}\n   name "Shader Wings {n}"\n   version 5\n   tl -242.19 {y}\n   ins {{\n{con(0,(2076,65))}{con(1,(d,65))}{con(2,(21525,65))}{con(64,(c,65))}   }}\n   pi {{\n    7 0\n   }}\n  }}\n'
    bk+=f'  BankLocalClass {{\n   id {c}\n   name "Wings {n}"\n   version 7\n   tl -473.19 {y}\n   Volume {vol}\n   "Volume variance" 2\n   "Pitch variance" 2\n   Samples {{\n'+''.join(f'    AudioBankSampleClass Sample {{\n     Filename "{x}"\n'+(f'     Index {q}\n' if q else '')+'    }\n' for q,x in enumerate(files))+'   }\n  }\n'
    am+=f'  AmplitudeClass {{\n   id {d}\n   name "Amplitude Wings {n}"\n   version 5\n   tl -473.19 {y-70}\n   curve "1/r"\n   innerRange {near}\n   outerRange {far}\n   slopeFactor {slope}\n  }}\n'
sig=sec('signals'); i=sig.index('  SignalClass {\n   id 13325'); j=sig.index('\n  }\n',i)+5; sig=sig[:i]+sig[j:]
def links(t,port,p,use=None): i=t.index(f'     id {port}\n     links {{\n'); j=t.index('\n     }\n',i); return t[:i]+f'     id {port}\n     links {{\n'+''.join(f'      ConnectionClass connection {{\n       id {a}\n       port {p}\n      }}\n' for a in (use or ids)).rstrip('\n')+t[j:]
t='AudioClass {\n'+sig+f' sounds {{\n{snd} }}\n'+links(sec('mixers'),181255,65)+f' shaders {{\n{sh} }}\n amplitudes {{\n{am} }}\n'+sec('frequency')+f' banks_local {{\n{bk} }}\n'+sec('spatialities')+links(sec('auxOuts'),0,5,[10249])+' version 1\n sourcesLimit 10\n}\n'
assert t.count('{')==t.count('}'); w=D+'GZ_Bird_Wings.acp'; open(A+w+'.meta','w',newline='\n').write(META(D+'GZ_Bird_Vulture.acp.meta',w)); open(A+w,'w',newline='\n').write(t); line=f'    "{{{guid(w)}}}{w}"\n'
for n,s in KIND.items():
    p=A+f'Prefabs/Animals/Birds/GZ_BirdFlock_{n}.et'; e=open(p).read(); e=e.replace(line,''); e=re.sub(r' m_sWings "[^"]*"\n| m_fWingsReach \S+\n','',e); m=re.search(r'   Filenames \{\n(?:    "[^"]*"\n)+',e); e=e[:m.end()]+line+e[m.end():]; i=e.rindex('}'); e=e[:i]+f' m_sWings "SOUND_WINGS_{s.upper()}"\n m_fWingsReach {SIZE[s][2]}\n'+'}\n'; open(p,'w',newline='\n').write(e)
print('ok',w,[len(glob.glob(f'sounds_flight/out/GZ_Bird_Wing{n}_*.wav')) for n in SIZE])
