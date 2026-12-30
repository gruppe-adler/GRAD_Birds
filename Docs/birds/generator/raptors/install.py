"""install.py <name...>: textures and metas, materials, model; order: metas and textures first, FBX last (second call with 'fbx')"""
import sys,os,re,json,random,shutil
H=os.path.dirname(os.path.abspath(__file__)); A=os.environ['GZ_ADDON']; W=os.environ['GZ_BIRDS']
sys.path.insert(0,H); import dim      # how light the plumage is
reg=H+'/../guids.json'; G=json.load(open(reg))
def guid(k):
    if k not in G: G[k]='6B'+''.join(random.choice('0123456789ABCDEF') for _ in range(14)); json.dump(G,open(reg,'w'),indent=1)
    return G[k]
rd=lambda p:open(A+'/'+p).read()
def put(rel,text,meta=None):
    p=A+'/'+rel; os.makedirs(os.path.dirname(p),exist_ok=True)
    if meta: open(p+'.meta','w',newline='\n').write(re.sub(r'Name "[^"]*"',f'Name "{{{guid(rel)}}}{rel}"',meta,count=1))
    if text is not None: open(p,'w',newline='\n').write(text)
D='Assets/Animals/Birds/Data/'; M='Assets/Animals/Birds/Models/'; step=sys.argv[1]
CM=rd('Assets/Animals/Birds/Data/GZ_Bird_Eagle_Body_BCR.edds.meta'); NM=rd('Assets/Tunnels/TT/Support/Textures/TT_Sup_Wall_NMO.edds.meta'); EM=rd('Assets/Animals/Birds/Data/GZ_Bird_Eagle_Body.emat.meta'); XM=rd('Assets/Props/Bamiyan/Bamiyan_FuelCanopy_Blue_Cloth.xob.meta')
cap=lambda n:'GZ_Bird_'+'_'.join(w[0].upper()+w[1:] for w in n.split('_'))
for n in sys.argv[2:]:
    N=cap(n); mats=[N]+(['GZ_Bird_Kestrel'] if n=='kestrel_sit' else []); SRC={'GZ_Bird_Kestrel':'GZ_Bird_KestrelLegs'} if n=='kestrel_sit' else {}; t={k:D+f'{N}_Body_{k}' for k in ('BCR','NMO')}; e=lambda q:D+q+'_Body.emat'; x=M+N+'.xob'      # the sitting kestrel has the legs of the first flying one, whose texture lives on as KestrelLegs
    if step=='tex':
        for k,m in (('BCR',CM),('NMO',NM)): put(t[k]+'.edds',None,m); shutil.copy(f'{W}/raptor/out/{N}_Body_{k}.tif',A+'/'+t[k]+'.tif')
    if step=='mat':
        put(e(N),'MatPBRBasic {\n'+dim.line(n)+' Cull none\n MetalnessScale 0\n'+(' DielectricReflectance 0.015\n' if n.split('_')[0].lower() in ('crow','magpie','chough') else '')+f' BCRMap "{{{guid(t["BCR"]+".edds")}}}{t["BCR"]}.edds"\n NMOMap "{{{guid(t["NMO"]+".edds")}}}{t["NMO"]}.edds"\n}}\n',EM)
        rows=''.join(f'    MaterialAssignClass "{{{guid("xa"+n+(q if q!=N else ""))}}}" {{\n     SourceMaterial "{q}"\n     AssignedMaterial "{{{guid(e(SRC.get(q,q)))}}}{e(SRC.get(q,q))}"\n    }}\n' for q in mats)
        m=re.sub(r'MaterialAssigns \{.*?\n   \}\n',lambda _:'MaterialAssigns {\n'+rows+'   }\n',XM,count=1,flags=re.S).replace('MeshParam Bamiyan_FuelCanopy_Blue_Cloth',f'MeshParam {N}')
        for q in sorted(set(re.findall(r'Common TXOCommonClass "(\{\w+\})"',m))): m=m.replace(f'TXOCommonClass "{q}"',f'TXOCommonClass "{{{guid("tx"+n+q)}}}"')
        put(x,None,m)
    if step=='fbx': os.makedirs(A+'/'+M,exist_ok=True); shutil.copy(f'{W}/raptor/out/{N}.fbx',A+'/'+M+N+'.fbx')
print('ok',step,sys.argv[2:])
