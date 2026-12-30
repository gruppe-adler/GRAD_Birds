"""stand_fit.py -- <bird>: standing bird on the skeleton of the game's gull or pigeon, all levels, FBX"""
import bpy,sys,os,json,numpy as np
H=os.path.dirname(os.path.abspath(__file__)); sys.path[:0]=[H,H+'/../tools']; os.chdir(H+'/..')
import bind as BD
from mathutils import Matrix
from stand_cfg import CFG
b=sys.argv[sys.argv.index('--')+1]; C=CFG[b]; G=C['skel']=='gull'; NAME='GZ_Bird_'+C['name']+'_Sit'; z=dict(np.load(f'free/{b}_stand/mesh.npz',allow_pickle=True)); import shell; PL={}
if b in shell.SHELL: z,PL=shell.shells(z,b)      # the closed wings as plates of their own
part=[str(n) for n in z['names']]
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1)); names,par,BW=BD.bind('Larus_argentatus' if G else 'Columba_livia_domestica'); SW=np.eye(4)[[0,2,1,3]]; BB=[SW@m@SW for m in BW]; ix={k:i for i,k in enumerate(names)}
po=json.load(open('work/gullpose.json')) if G else json.load(open(H+'/pose.json'))['Kestrel:9']
if G:      # the middle of the body exactly straight, whatever the bird was looking at
    for n in ('Pelvis','Spine','Chest','Neck_1','Neck_2','Neck_3','Head'): M=np.array(po[n][:9]).reshape(3,3); a=np.arctan2(-M[0,1],M[0,2]); s,c=np.sin(a),np.cos(a); po[n]=[0,-s,c,-1,0,0,0,-c,-s,0.,*po[n][10:]]
IDLE={n:np.array(v[9:])[[0,2,1]] for n,v in po.items()}
SPINE=('Pelvis','Spine','Chest','Neck_1','Neck_2','Neck_3','Head'); SU=(0,.18,.38,.535,.71,.845,1); J=C['joints']; sc=float(z['sc']); T=lambda p:np.array([(p[0]-C['leg']['ankle'][0])*sc+C['foot'],(C['sole']-p[1])*sc])
print(b,'joints wanted',{k:T(v).round(3).tolist() for k,v in J.items()},'game',{n:IDLE[n].round(3).tolist() for n in ('Pelvis','Neck_1','Head','LLeg1','LLeg3','LLegAnkle','LLegDigit21')})
def weigh(P,K):
    W=np.zeros((len(P),len(names))); q=P[:,1:]; a,m,c=T(J['pelvis']),T(J['neck']),T(J['head']); best=np.full(len(P),9.); u=np.zeros(len(P))
    for p,r,u0,u1 in ((a,m,0,.535),(m,c,.535,1.)):
        v=r-p; t=np.clip(((q-p)@v)/(v@v),0,1 if u1<1 else 1.4); e=np.linalg.norm(q-p-t[:,None]*v,axis=1); k=e<best; best=np.where(k,e,best); u=np.where(k,u0+t*(u1-u0),u)
    up=np.array([ss(k-w,k+w,u) for k,w in zip(SU,(.09,.09,.09,.09,.11,.13,.16))]); up[0]=1
    for i,n in enumerate(SPINE): W[:,ix[n]]=up[i]-(up[i+1] if i<6 else 0)
    t0,t1=[(x-C['leg']['ankle'][0])*sc+C['foot'] for x in J['tail']]; k=ss(t0,t1,P[:,1]); W*=(1-k)[:,None]; W[:,ix['Tail_1']]+=k; Wb=W.copy(); L=np.array(C['leg']['side']); zt,zk,zh,zf=[(C['sole']-y)*sc for y in J['leg']]      # hidden top, knee, heel, foot
    for i,n in enumerate(part[1:],1):
        m=K==i; s,n=n.split(':'); w=np.zeros((m.sum(),len(names))); h=P[m,2]
        if n=='leg': a=ss(zk,zt,h); f=ss(zf*1.5,zf*.8,h); t=ss(zh*1.28,zh*.72,h); w+=Wb[m]*a[:,None]; w[:,ix[s+'Leg1']]+=(1-a)*(1-t); w[:,ix[s+'Leg3']]+=(1-a)*t*(1-f); w[:,ix[s+'LegAnkle']]+=(1-a)*t*f
        elif n=='wing': w+=Wb[m]
        elif n=='streamer': w[:,ix['Tail_1']]=1
        else:
            o=IDLE[s+'LegAnkle']; r=np.hypot(P[m,0]-np.sign(P[m,0])*abs(np.median(P[(K==part.index(s+':leg'))&(P[:,2]<zf),0])),P[m,1]-C['foot']); k=ss(.10,.32,r/(C['toe']['r']*sc*9)); bn=s+n if s+n in ix else s+'LegAnkle'; w[:,ix[s+'LegAnkle']]+=1-k; w[:,ix[bn]]+=k
        W[m]=w
    o=np.sort(W,1)[:,-4:-3]; W=np.where(W<np.maximum(o,.01),0,W); return W/W.sum(1,keepdims=True)
K4=np.zeros((len(names),4,4)); K4[:]=np.eye(4)
for n,v in po.items():
    if n in ix: M=np.eye(4); M[:3,:3]=np.array(v[:9]).reshape(3,3).T; M[:3,3]=v[9:]; R=M@np.linalg.inv(BW[ix[n]]); u,_,vt=np.linalg.svd(R[:3,:3]); R[:3,:3]=u@vt; K4[ix[n]]=SW@R@SW
from claws import Claws; import eyes
def masks(P,K): return {(s,t):K==part.index(f'{s}:{n}') for s in 'LR' for t,n in ((1,'LegDigit11'),(2,'LegDigit21'),(3,'LegDigit31'),(4,'LegDigit32'))}
P0,Kd=z['V'],z['K']; zf=(C['sole']-J['leg'][3])*sc; CL=Claws(names,par,BB,K4,P0,masks(P0,Kd),{s:(np.median(P0[(Kd==part.index(s+':leg'))&(P0[:,2]<zf),0]),C['foot']) for s in 'LR'}); nb=len(names); weigh0=weigh; names,par,BB,K4=CL.names,CL.par,CL.BB,np.array(CL.K); names0=names[:nb]
def weigh(P,K): global names; full=names; names=names0; W=weigh0(P,K); names=full; return CL.split(W,P,masks(P,K))
def unpose(P,W): bad=[names[i] for i in np.flatnonzero(W.sum(0)) if names[i] not in po and i<nb]; assert not bad,bad; M=np.einsum('vb,bij->vij',W,K4); d=np.linalg.det(M[:,:3,:3]); assert d.min()>.05,d.min(); return np.linalg.solve(M,np.c_[P,np.ones(len(P))][:,:,None])[:,:3,0]
import beak; beak.frame(NAME,P0,eyes.measure(NAME,P0,z['F'],z['U'])); BB.append(beak.bone(NAME,names,par,BB,K4)); K4=np.concatenate([K4,K4[names.index('Head')][None]])
for s in PL:      # hinge at the shoulder, axes of the model: up, right, forward. Two bones in one place: the plate bends with the back
    for tag,parent in (('Plate','Spine'),('PlateB','Pelvis')): q=names.index(parent); M=np.linalg.inv(K4[q]); M[:3,3]=(M@np.r_[PL[s],1])[:3]; names.append(s+tag); par.append(q); BB.append(M); K4=np.concatenate([K4,K4[q][None]])
bpy.ops.wm.read_factory_settings(use_empty=True); link=bpy.context.scene.collection.objects.link; mat=bpy.data.materials.new(NAME); A=bpy.data.armatures.new('Armature'); arm=bpy.data.objects.new('Armature',A); link(arm); bpy.context.view_layer.objects.active=arm; bpy.ops.object.mode_set(mode='EDIT')
for k,n in enumerate(names):
    if n=='Scene_Root': continue
    e=A.edit_bones.new(n); e.head=(0,0,0); e.tail=(0,.03,0); M=BB[k].copy(); M[:3,:3]/=np.linalg.norm(M[:3,:3],axis=0); e.matrix=Matrix(M.tolist())
    if par[k]>0: e.parent=A.edit_bones[names[par[k]]]
bpy.ops.object.mode_set(mode='OBJECT'); assert max(np.abs(np.array(A.bones[n].matrix_local)-BB[k]).max() for k,n in enumerate(names) if n!='Scene_Root')<1e-4
def plates(W,K,i):
    W=np.c_[W,np.zeros((len(W),max(0,len(names)-W.shape[1])))]
    for s in PL:
        if i<3: m=np.flatnonzero(K==part.index(s+':wing')); back=W[m][:,[names.index('Pelvis'),names.index('Tail_1')]].sum(1); W[m]=0; W[m,names.index(s+'PlateB')]=back; W[m,names.index(s+'Plate')]=1-back
    return W
obs=[arm]; stat=[]
for i in range(5):
    P,F,U,K=[z[k+(str(i) if i else '')] for k in 'VFUK']; W=weigh(P,K); P,F,U,W=eyes.add(NAME,i,P,F,U,W,names.index('Head')); P,F,U,W=beak.add(NAME,i,P,F,U,W,names); W=plates(W,K,i); Q=unpose(P,W); me=bpy.data.meshes.new(f'{NAME}_LOD{i}'); me.from_pydata(Q.tolist(),[],F.tolist()); me.uv_layers.new(name='UVMap').data.foreach_set('uv',U.astype('f4').ravel()); me.materials.append(mat); me.update()
    v=P[F]; fn=np.cross(v[:,1]-v[:,0],v[:,2]-v[:,0]); vn=np.zeros_like(P); [np.add.at(vn,F[:,j],fn) for j in range(3)]; me.polygons.foreach_set('use_smooth',np.ones(len(F),bool)); vn/=np.linalg.norm(vn,axis=1)[:,None]+1e-15; nb_=np.linalg.solve(np.einsum('vb,bij->vij',W,K4)[:,:3,:3],vn[:,:,None])[:,:,0]; nb_/=np.linalg.norm(nb_,axis=1)[:,None]+1e-15; me.normals_split_custom_set_from_vertices(nb_.tolist())      # directions as seen in the game's pose: the rest pose folds the skin of the neck
    o=bpy.data.objects.new(me.name,me); link(o)
    for k,n in enumerate(names):
        q=np.flatnonzero(W[:,k]>0)
        if len(q)==0 and i>0: continue
        g=o.vertex_groups.new(name=n); [g.add([int(j)],float(W[j,k]),'REPLACE') for j in q]
    o.parent=arm; o.modifiers.new('Armature','ARMATURE').object=arm; obs.append(o); stat.append(len(F))
    if i==0: print('weights',{names[k]:int((W[:,k]>.5).sum()) for k in np.flatnonzero(W.sum(0))})
print('LODS',NAME,stat); bpy.ops.object.select_all(action='DESELECT'); [o.select_set(True) for o in obs]
bpy.ops.export_scene.fbx(filepath=f'{H}/out/'+('base/' if PL else '')+f'{NAME}.fbx',use_selection=True,object_types={'MESH','ARMATURE'},use_mesh_modifiers=False,mesh_smooth_type='FACE',use_tspace=False,add_leaf_bones=False,bake_anim=False,path_mode='STRIP',primary_bone_axis='Y',secondary_bone_axis='X')
