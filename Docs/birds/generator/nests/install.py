# install.py : nests into the addon. Textures and metas first, then emat/xob metas, FBX last (Workbench builds them with tools/rebuild.py)
import os,shutil,json,random,subprocess
A=os.environ['GZ_ADDON']+'/'; W=os.environ['GZ_BIRDS']+'/nest/'; G=W+'guids.json'
D='Assets/Animals/Birds/Nests/'; P='Prefabs/Animals/Birds/'; os.makedirs(A+D,exist_ok=True)
g=json.load(open(G)) if os.path.exists(G) else {}
r=random.SystemRandom()
def gid(k):
    if k not in g: g[k]='6B1E%012X'%r.getrandbits(48); json.dump(g,open(G,'w'),indent=1)
    return g[k]
T=lambda p:open(A+p,encoding='utf-8').read()
def meta(src,old,oldid,new): 
    t=T(src); assert oldid in t and old in t,(src,oldid); w(new+'.meta',t.replace(oldid,gid(new)).replace(old,new))
def w(p,t): open(A+p,'w',encoding='utf-8',newline='\n').write(t)
S='Assets/Animals/Birds/Data/GZ_Bird_Dove_Sit_Body'
xm=T('Assets/Props/Bamiyan/Bamiyan_Food_Prop_ClayCup.xob.meta')
for v in 'AB':
    n=f'GZ_SwallowNest_{v}'
    for k,i in (('BCR','6B63F75CB8ED0EA4'),('NMO','6B98374979883420')):
        meta(f'{S}_{k}.edds.meta',f'{S}_{k}.edds',i,f'{D}{n}_{k}.edds'); shutil.copyfile(f'{W}out/{n}_{k}.tif',f'{A}{D}{n}_{k}.tif')
    meta(S+'.emat.meta',S+'.emat','6BFFCCD7A11A3903',f'{D}{n}.emat')
    w(f'{D}{n}.emat','MatPBRBasic {\n Color 1 1 1 1\n Cull none\n MetalnessScale 0\n RoughnessScale 1\n BCRMap "{%s}%s%s_BCR.edds"\n NMOMap "{%s}%s%s_NMO.edds"\n}\n'%(gid(f'{D}{n}_BCR.edds'),D,n,gid(f'{D}{n}_NMO.edds'),D,n))
    x=xm.replace('5CBAAE7429ACE71F',gid(f'{D}{n}.xob')).replace('Assets/Props/Bamiyan/Bamiyan_Food_Prop_ClayCup.xob',f'{D}{n}.xob').replace('"Bamiyan_Food_Prop_ClayCup_Baked"',f'"{n}"').replace('{B64AB71DB686D05A}Assets/Props/Bamiyan/Data/Bamiyan_Food_Prop_ClayCup_Baked.emat','{%s}%s%s.emat'%(gid(f'{D}{n}.emat'),D,n))
    a=x.index('   MeshParams {'); b=x.index('   Common TXOCommonClass'); x=x[:a]+x[b:]; assert 'ClayCup' not in x; w(f'{D}{n}.xob.meta',x)
    meta(P+'GZ_Bird_Dove.et.meta',P+'GZ_Bird_Dove.et','6A034AFFAAB56D4C',f'{P}{n}.et')
    w(f'{P}{n}.et','GenericEntity {\n ID "%s"\n components {\n  MeshObject "{%s}" {\n   Object "{%s}%s%s.xob"\n  }\n }\n}\n'%(gid(n+'ID'),gid(n+'MO'),gid(f'{D}{n}.xob'),D,n))
    shutil.copyfile(f'{W}out/{n}.fbx',f'{A}{D}{n}.fbx')
ids=[v for v in g.values()]; assert len(set(ids))==len(ids)
print(json.dumps(g,indent=0))
