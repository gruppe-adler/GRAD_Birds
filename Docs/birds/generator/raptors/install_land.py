"""install_land.py tex|mat|fbx|prefab : the landing models. Settings are copied from the sitting model of the same bird"""
import sys,os,re,json,random,shutil,glob
H=os.path.dirname(os.path.abspath(__file__)); A=os.environ['GZ_ADDON']+'/'; reg=H+'/../guids.json'; G=json.load(open(reg)); step=sys.argv[1]
def guid(k):
    if k not in G: G[k]='6B'+''.join(random.choice('0123456789ABCDEF') for _ in range(14)); json.dump(G,open(reg,'w'),indent=1)
    return G[k]
rd=lambda p:open(A+p,encoding='utf8').read()
def wr(p,t): open(A+p,'w',encoding='utf8',newline='\n').write(t)
D='Assets/Animals/Birds/Data/'; M='Assets/Animals/Birds/Models/'; OWN='Vulture Eagle BeardedVulture Chukar Dove Sparrow Roller Swallow KestrelMale Kestrel'.split(); ALL=OWN+['Crow','Chough','Magpie']
name=lambda t,p:re.sub(r'Name "[^"]*"',f'Name "{{{guid(p)}}}{p}"',t,count=1)
def ref(p): r=re.search(r'Name "([^"]*)"',rd(p+'.meta'))[1]; assert r.endswith(p),(r,p); return r
if step=='tex':
    for k in OWN:
        for s in ('BCR','NMO'): p=D+f'GZ_Bird_{k}_Land_Body_{s}'; wr(p+'.edds.meta',name(rd(D+f'GZ_Bird_{k}_Sit_Body_{s}.edds.meta'),p+'.edds')); shutil.copy(f'{H}/out/GZ_Bird_{k}_Land_Body_{s}.tif',A+p+'.tif')
    for k in ALL:
        for s in ('BCR','NMO'): shutil.copy(f'{H}/out/GZ_Bird_{k}_Body_{s}.tif',A+D+f'GZ_Bird_{k}_Body_{s}.tif')
if step=='mat':
    for k in OWN:
        s,p=[D+f'GZ_Bird_{k}_{v}_Body.emat' for v in ('Sit','Land')]; t=rd(s)
        for x in ('BCR','NMO'): a,b=[D+f'GZ_Bird_{k}_{v}_Body_{x}.edds' for v in ('Sit','Land')]; assert t.count(ref(a))==1; t=t.replace(ref(a),ref(b))
        wr(p,t); wr(p+'.meta',name(rd(s+'.meta'),p))
    for k in ALL:
        s,p=[M+f'GZ_Bird_{k}_{v}.xob' for v in ('Sit','Land')]; slots=[f'GZ_Bird_{k}_'+('Land' if k in OWN else 'Sit'),f'GZ_Bird_{k}']; rows=''.join(f'    MaterialAssignClass "{{{guid("xaLand"+q)}}}" {{\n     SourceMaterial "{q}"\n     AssignedMaterial "{ref(D+q+"_Body.emat")}"\n    }}\n' for q in slots)
        t,n=re.subn(r'MaterialAssigns \{.*?\n   \}\n',lambda _:'MaterialAssigns {\n'+rows+'   }\n',rd(s+'.meta'),count=1,flags=re.S); assert n; t=t.replace(f'MeshParam GZ_Bird_{k}_Sit',f'MeshParam GZ_Bird_{k}_Land')
        for q in sorted(set(re.findall(r'Common TXOCommonClass "\{(\w+)\}"',t))): t=t.replace(q,guid('txLand'+k+q))
        wr(p+'.meta',name(t,p))
if step=='fbx':
    for k in ALL: [shutil.copy(f'{H}/out/GZ_Bird_{k}{v}.fbx',A+M) for v in ('','_Land')]
if step=='prefab':
    for f in glob.glob(A+'Prefabs/Animals/Birds/GZ_BirdFlock_*.et')+[g for L in ('lab','lab2') for g in glob.glob(f'{H}/../{L}/addons/BirdLab/Prefabs/Animals/Birds/GZ_BirdFlock_*.et')]:
        raw=open(f,encoding='utf8',newline='').read(); nl='\r\n' if '\r\n' in raw else '\n'; t=raw.replace('\r\n','\n')
        if 'LandModel' in t or 'SitModel' not in t: continue
        t=re.sub(r' (m_s(?:Other)?)SitModel "\{\w+\}(\S+)_Sit\.xob"\n',lambda m:f' {m[1]}LandModel "{ref(m[2]+"_Land.xob")}"\n'+m[0],t); open(f,'w',encoding='utf8',newline='').write(t.replace('\n',nl)); print(os.path.basename(f),t.count('LandModel'))
print('ok',step)
