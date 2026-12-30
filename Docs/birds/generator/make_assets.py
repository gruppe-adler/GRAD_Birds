"""Materials, bird prefabs and flock prefabs of the Afghan birds.  make_assets.py <addon> <what: tex|rest> <dest>"""
import sys,os,re,json,random,glob,shutil
from PIL import Image
S=os.environ['GZ_BIRDS']
A,what,D=sys.argv[1:4]
reg=S+'/work/guids.json'; G=json.load(open(reg)) if os.path.exists(reg) else {}
def guid(k):
    if k not in G:
        G[k]='6A'+''.join(random.choice('0123456789ABCDEF') for _ in range(14)); json.dump(G,open(reg,'w'),indent=1)
    return G[k]
TEX=open(A+'/Assets/Tunnels/TT/Support/Textures/TT_Sup_Wall_BCR.edds.meta').read(); EM=open(A+'/Assets/Clutter/Rocks/Data/c_stones_sharp_01_red.emat.meta').read(); ET=open(A+'/Prefabs/Animals/Birds/GZ_BirdFlock_Pigeon.et.meta').read()
def put(rel,text,meta=None,g=None):
    p=D+'/'+rel; os.makedirs(os.path.dirname(p),exist_ok=True)
    if meta: open(p+'.meta','w',newline='\n').write(re.sub(r'Name "[^"]*"',f'Name "{{{g}}}{rel}"',meta,count=1))
    if text is not None: open(p,'w',newline='\n').write(text)
B='Assets/Animals/Birds/Data/'; P='Prefabs/Animals/Birds/'
V={'pigeon':dict(et='{93DE9B456D718A11}Prefabs/Animals/Birds/Columba_livia_domestica/Columba_livia_domestica.et',mesh='{5AA2C0C1ABC8E5DF}',mats=('Pigeon_Domestic','Pigeon_Domestic_A'),nmo='{8FDA217EF6C83411}Assets/Animals/Columba_livia_domestica/data/Pigeon_NMO.edds',op='{D606507853364367}Assets/Animals/Columba_livia_domestica/data/Pigeon_A.edds'),
   'gull':dict(et='{F28B593A67F8D1B9}Prefabs/Animals/Birds/Larus_argentatus/Larus_argentatus.et',mesh='{5A6EC774505C38BF}',mats=('Larus_argentatus','Larus_argentatus_alpha'),nmo='{096F8DBCCB5DABC4}Assets/Animals/Larus_argentatus/Data/Larus_argentatus_NMO.edds',op='{C087A01D8D70CE8E}Assets/Animals/Larus_argentatus/Data/Larus_argentatus_A.edds')}
exec(open(S+'/work/species.py').read())
if what=='tex':
    for n in SPECIES:
        if SPECIES[n][0][-1]=='+': continue      # own model, see raptors/
        im=Image.open(f'{S}/tex/out/GZ_Bird_{n}_BCR.png'); rel=B+f'GZ_Bird_{n}_BCR'
        put(rel+'.edds',None,TEX,guid(rel)); im.save(D+'/'+rel+'.tif',compression='tiff_lzw')
VOICE={'Crow':('MED_Crow2?_',-2),'Chough':('CU_EurasianJackdaw_',-2),'Magpie':('(CU|MED)_EurasianMagpie_',-4),'Sparrow':('MED_HouseSparrow_',-6),'Swallow':('DST_CommonSwift_',-6),'Eagle':('DST_CommonBuzzard2?_',-1)}
# own samples (ElevenLabs, work/sounds_clean): event -> (samples, volume dB). far: carries 230 m instead of 70 m
OWNVOICE={'Dove':dict(soft=-10,song=('Dove_Coo',-8)),'Sparrow':dict(soft=-11,call=('Sparrow_Chirp',-11),song=('Sparrow_Chatter',-12)),'Swallow':dict(soft=-14,call=('Swallow_Call',-11),song=('Swallow_Song',-12)),
 'Chough':dict(call=('Chough_Call',-12),far=1),'Roller':dict(soft=-14,call=('Roller_Call',-7)),'Kestrel':dict(soft=-14,call=('Kestrel_Call',-7)),'Chukar':dict(call=('Chukar_Rally',-13),off=('Chukar_Flush',-17),far=1),
 'Eagle':dict(call=('Eagle_Call',-9),off=('BigWings',-18),land=('BigWings',-22),far=1),'BeardedVulture':dict(call=('BeardedVulture_Call',-11),off=('BigWings',-18),land=('BigWings',-22),far=1),
 'Vulture':dict(feast=('Vulture_Feed',-8),off=('BigWings',-10),land=('BigWings',-14))}
WAVMETA=open(A+'/Sounds/Structures/WaterMill/Samples/GZ_MillClapper_01.wav.meta').read()
def bank(t,ident,names,vol):
    i=t.index(f'   id {ident}\n',t.index(' banks_local {')); j=t.index('   Volume ',i); k=t.index('\n   }\n',t.index('   Samples {',j))+6
    return t[:j]+f'   Volume {vol}\n   Samples {{\n'+''.join(f'    AudioBankSampleClass Sample {{\n     Filename "{x}"\n'+(f'     Index {q}\n' if q else '')+'    }\n' for q,x in enumerate(names))+'   }\n'+t[k:]
def samples(name):
    out=[]
    for f in sorted(glob.glob(S+f'/work/sounds_clean/GZ_Bird_{name}_*.wav')):
        r='Sounds/Animals/Birds/Samples/'+os.path.basename(f); put(r,None,WAVMETA,guid(r)); shutil.copyfile(f,D+'/'+r); out.append(f'{{{guid(r)}}}{r}')
    assert out,name; return out
def block(t,section,ident):
    i=t.index(f'   id {ident}\n',t.index(f'\n {section} {{')); i=t.rindex('\n  ',0,i-3)+1; i=t.rindex('\n',0,t.index(f'   id {ident}\n',i))+1
    s=t.rindex('\n',0,i-1)+1; e=t.index('\n  }\n',i)+5; return t[s:e],e
def ownvoice(n):
    o=OWNVOICE[n]; base=dict(VOICE); VOICE[n]=('MED_Crow2?_',-2); keep=OWNVOICE.pop(n); p=voice(n); OWNVOICE[n]=keep; VOICE.clear(); VOICE.update(base)
    t=open(D+'/'+p).read()
    # one more event of the same kind for every further voice: sound, shader and bank get numbers of their own
    k=0
    for ev in ('song','feast'):
        if ev not in o: continue
        a,b,c=30729+k*4096,31762+k*4096,32772+k*4096; k+=1; N={'song':'SOUND_SONG','feast':'SOUND_FEAST'}[ev]
        for sec,x,y in (('sounds',8201,a),('shaders',12306,b),('banks_local',1028,c)):
            s,e=block(t,sec,x); s=s.replace(f'id {x}\n',f'id {y}\n',1).replace('SOUND_CALL',N).replace('"Shader Call"',f'"Shader {ev}"').replace('"Call"',f'"{ev}"').replace('id 12306\n',f'id {b}\n').replace('id 1028\n',f'id {c}\n')
            s=re.sub(r'tl (\S+) (\S+)',lambda m:f'tl {m[1]} {float(m[2])+700+190*k:.3f}',s,count=1); t=t[:e]+s+t[e:]
        for port in (65,5):
            q=f'      ConnectionClass connection {{\n       id 8201\n       port {port}\n      }}\n'; assert t.count(q)==1,(ev,port,t.count(q)); t=t.replace(q,q+q.replace('8201',str(a)))
        t=bank(t,c,samples(o[ev][0]),o[ev][1])
    t=bank(t,1028,samples((o.get('call') or o.get('song') or o['feast'])[0]),(o.get('call') or o.get('song') or o['feast'])[1])
    if 'off' in o: t=bank(t,17412,samples(o['off'][0]),o['off'][1])
    if 'land' in o: t=bank(t,22532,samples(o['land'][0]),o['land'][1])
    for ident in (17412,22532):      # few or small birds: the flapping of the game's pigeons more quietly
        if o.get('soft'): i=t.index(f'   id {ident}\n',t.index(' banks_local {')); j=t.index('   Volume ',i); t=t[:j]+f'   Volume {o["soft"]}'+t[t.index('\n',j):]
    if o.get('far'): t=t.replace('{2D5607FF1ED3F5D3}Sounds/_SharedData/Configs/Amplitude/_SharedData/Amplitude_-35LUFS_to_-30LUFS.conf','{6AF012E167B3F145}Sounds/_SharedData/Configs/Amplitude/_SharedData/Amplitude_-25LUFS_to_-20LUFS.conf')
    assert t.count(' sourcesLimit 1\n')==1; t=t.replace(' sourcesLimit 1\n',' sourcesLimit 3\n')
    open(D+'/'+p,'w',newline='\n').write(t); return p
def voice(n):
    # the game's pigeon sound project with other calls: no trigger by the time of day and no repeat timer, the flock decides when somebody calls
    if n in OWNVOICE: return ownvoice(n)
    pat,vol=VOICE[n]; w=[l.strip() for l in open(S+'/lab/wavs.txt')]; w=[re.sub('}','}Sounds/Environment/Ambients3D/Samples/Animals/Birds/',l,count=1) for l in w if re.search('Environment_Birds_'+pat,l)]
    t=open(S+'/game/snd/data_data007/Sounds/Animals/Pigeon/Animals_Pigeon.acp').read()
    a='''    ConnectionsClass connections {
     id 0
     links {
      ConnectionClass connection {
       id 13325
       port 12
      }
     }
    }
'''; assert t.count(a)==1; t=t.replace(a,'')
    a='''   pi {
    1 0
   }
   priority 40'''; assert t.count(a)==1; t=t.replace(a,'   priority 40')
    a='''   type Timer
   time 60000
'''; assert t.count(a)==1; t=t.replace(a,'').replace('"SOUND_PIDGEON_COO"','"SOUND_CALL"').replace('"Coo"','"Call"').replace('"Shader Coo"','"Shader Call"')
    i=t.index('   Volume -7'); j=t.index('  BankLocalClass {',i)
    t=t[:i]+f'   Volume {vol}\n   Samples {{\n'+''.join(f'    AudioBankSampleClass Sample {{\n     Filename "{x}"\n'+(f'     Index {k}\n' if k else '')+'    }\n' for k,x in enumerate(w))+'   }\n  }\n'+t[j:]
    p=f'Sounds/Animals/Birds/GZ_Bird_{n}.acp'; put(p,t,open(A+'/Sounds/Structures/LatrineFlap/GZ_LatrineFlap.acp.meta').read(),guid(p)); return p
for q in filter(None,os.environ.get('OWN','').split(',')): n,s=q.split(':'); x=SPECIES[n]; SPECIES[n]=(x[0].rstrip('+')+'+',float(s),{**x[2],'m_vWingShape':'1 1 1','m_vTailShape':'1 1 1','m_fHeadSize':1})      # lab: birds with their own model that are not live yet
OTHER={'Kestrel':'KestrelMale'}
if what=='rest':
    for n,(model,scale,flock) in SPECIES.items():
        own=model[-1]=='+'; model=model.rstrip('+')      # gull+ : own model on the gull's skeleton
        v=V[model]; t=B+f'GZ_Bird_{n}_BCR'; cut={'pigeon':.5,'gull':.552}[model]
        for i,sfx in enumerate(() if own else ('','_Feathers')):
            m=B+f'GZ_Bird_{n}{sfx}.emat'; al=f' Cull none\n AlphaTest {cut}\n' if i else (' Cull ccw\n' if model=='pigeon' else ' AlphaTest 0.5\n')
            opa=f' OpacityMap "{v["op"]}"\n' if i or model=='gull' else ''
            put(m,'MatPBRBasic {\n'+al+' MetalnessScale 0\n'+f' BCRMap "{{{guid(t)}}}{t}.edds"\n'+opa+f' NMOMap "{v["nmo"]}"\n}}\n',EM,guid(m))
        e=P+f'GZ_Bird_{n}.et'; a=[B+f'GZ_Bird_{n}{x}.emat' for x in ('','_Feathers')]
        pid={'pigeon':'5AA2C0C1ABC8E5D7','gull':'5A6EC7748EEC2FFE'}[model];
        if own: x=f'Assets/Animals/Birds/Models/GZ_Bird_{n}.xob'; put(e,f'GenericEntity : "{v["et"]}" {{\n ID "{pid}"\n components {{\n  MeshObject "{v["mesh"]}" {{\n   Object "{{{guid(x)}}}{x}"\n  }}\n }}\n scale {scale}\n}}\n',ET,guid(e))
        else: put(e,f'GenericEntity : "{v["et"]}" {{\n ID "{pid}"\n components {{\n  MeshObject "{v["mesh"]}" {{\n   Materials {{\n'+''.join(f'    MaterialAssignClass "{{{guid(f"ma{i}"+n)}}}" {{\n     SourceMaterial "{v["mats"][i]}"\n     AssignedMaterial "{{{guid(a[i])}}}{a[i]}"\n    }}\n' for i in (0,1))+f'   }}\n  }}\n }}\n scale {scale}\n}}\n',ET,guid(e))
        if flock is None: continue      # another form of a kind, it has no flock of its own
        f=P+f'GZ_BirdFlock_{n}.et'
        body=''.join(f' {k} {x}\n' for k,x in flock.items())
        sx=f'Assets/Animals/Birds/Models/GZ_Bird_{n}_Sit.xob'
        if own and os.path.exists(A+'/'+sx+'.meta'): body=f' m_sSitModel "{{{guid(sx)}}}{sx}"\n'+body
        if n in OTHER: o=OTHER[n]; oe=P+f'GZ_Bird_{o}.et'; ox=f'Assets/Animals/Birds/Models/GZ_Bird_{o}_Sit.xob'; body=f' m_sOtherBird "{{{guid(oe)}}}{oe}"\n m_sOtherSitModel "{{{guid(ox)}}}{ox}"\n'+body      # the other sex
        import json; fg=json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'feathers/guids.json')))      # feathers of hit birds, made by feathers/install.py
        for k,o in ((n,''),(OTHER.get(n),'Other')):
            for s in ('Burst','Trail'):
                q=f'Particles/Animals/Feathers/GZ_Feathers_{k}_{s}.ptc'; body+=f' m_s{o}{s}Feathers "{{{fg[q]}}}{q}"\n' if k and q in fg else ''
        if n in VOICE or n in OWNVOICE:
            q=voice(n); body=f' components {{\n  SoundComponent "{{6A67812536370921}}" {{\n   Filenames {{\n    "{{{guid(q)}}}{q}"\n   }}\n  }}\n }}\n'+('' if 'm_sCall' in flock else ' m_sCall "SOUND_CALL"\n')+body
        put(f,f'GZ_BirdFlock : "{{6AEAAB6C5779FADA}}Prefabs/Animals/Birds/GZ_BirdFlock_Pigeon.et" {{\n ID "6A95924F511D9861"\n m_sBird "{{{guid(e)}}}{e}"\n{body}}}\n',ET,guid(f))
