"""Eagle and vulture: generated model -> rest pose and skeleton of the game's gull, LODs, FBX.  blender -b --factory-startup -P soar.py -- <eagle|vulture>
Axes here: x right, y forward, z up (game: x, z, y)."""
import bpy,bmesh,sys,os
import numpy as np
H=os.path.dirname(os.path.abspath(__file__)); sys.path[:0]=[H,H+'/../tools']; os.chdir(H+'/..')
import bind as BD
from mathutils import Matrix
name=sys.argv[sys.argv.index('--')+1]; NAME='GZ_Bird_'+name.capitalize()
CFG=dict(eagle=dict(tail=(-.05,-.055),x0=.055,lead=.105,long=.84,neck=(.15,.21,30)),vulture=dict(tail=(-.08,-.035),x0=.06,lead=.105,long=1,neck=(.115,.16,28)))[name]
z=np.load(f'{H}/dl_{name}/{name}.npz'); F=z['F']; U=z['U']; V=np.load(f'{H}/dl_{name}/sym.npy')
p=np.radians(-18); V=V@np.array([[1,0,0],[0,np.cos(p),-np.sin(p)],[0,np.sin(p),np.cos(p)]]).T
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
tail=(V[:,1]<CFG['tail'][0]+.01)&(V[:,2]<CFG['tail'][1]+(V[:,1]+.1)*.35)&(abs(V[:,0])<.22)
# the head looks ahead instead of down
n0,n1,deg=CFG['neck']; q=np.radians(deg)*ss(n0-.03,n1,V[:,1])*(abs(V[:,0])<.07); m=(abs(V[:,1]-n0)<.02)&(abs(V[:,0])<.05); pz=(V[m,2].max()+V[m,2].min())/2; dy,dz=V[:,1]-n0,V[:,2]-pz
V=np.c_[V[:,0],np.where(q>0,n0+np.cos(q)*dy-np.sin(q)*dz,V[:,1]),np.where(q>0,pz+np.sin(q)*dy+np.cos(q)*dz,V[:,2])]; V[:,1]*=CFG['long']
S=1.478/(V[:,0].max()-V[:,0].min()); W0=V.copy()
def unroll(S):
    V=W0*S; x0=CFG['x0']*S; out=V.copy(); wing=(~tail)
    for sd in (-1,1):
        m=wing&(V[:,0]*sd>x0*.8); a=V[m,0]*sd; h=V[m,2]; g=np.linspace(x0,a.max(),26); c=np.array([np.median(h[abs(a-q)<.035*1.5]) for q in g]); c=np.convolve(np.r_[[c[0]]*3,c,[c[-1]]*3],np.ones(7)/7,'valid')
        th=np.arctan(np.gradient(c,g)); arc=x0+np.r_[0,np.cumsum(np.hypot(np.diff(g),np.diff(c)))]
        q=wing&(V[:,0]*sd>x0); a=V[q,0]*sd; b=ss(x0,x0+.10,a); dz=V[q,2]-np.interp(a,g,c); t=np.interp(a,g,th)
        out[q,0]=sd*(np.interp(a,g,arc)-np.sin(t)*dz*b); out[q,2]=(np.cos(t)*b+1-b)*dz+c[0]
        base=c[0] if sd<0 else (base+c[0])/2
    out[:,2]+=.253-base; return out
for _ in range(4):
    P=unroll(S); S*=1.478/(P[:,0].max()-P[:,0].min())
P=unroll(S); a=abs(P[:,0]); m=(a>.27)&(a<.33)&~tail; P[:,1]+=CFG['lead']-np.percentile(P[m,1],99.5)
print('FIT scale %.3f'%S,'box',P.min(0).round(3),P.max(0).round(3),'chord',np.ptp(P[m,1]).round(3))
# skeleton
names,par,BW=BD.bind('Larus_argentatus'); SW=np.eye(4)[[0,2,1,3]]; BB=[SW@w@SW for w in BW]; J={n:BB[k][:3,3] for k,n in enumerate(names)}; AX={n:BB[k][:3,0]/np.linalg.norm(BB[k][:3,0]) for k,n in enumerate(names)}
seg=[]
for s in 'LR':
    for a_,b_ in (('arm','elb'),('elb','wrist'),('wrist','wrist_5a')): seg.append((f'{s}_{a_}',J[f'{s}_{a_}'],J[f'{s}_{b_}'],1.35))
    for a_,b_ in (('wrist_5a','wrist_5b'),('wrist_2a','wrist_2b'),('wrist_3a','wrist_3b')): seg.append((f'{s}_{a_}',J[f'{s}_{a_}'],J[f'{s}_{b_}'],1)); q=J[f'{s}_{b_}']; seg.append((f'{s}_{b_}',q,q+AX[f'{s}_{b_}']*.2,1))
    for b_ in ('elb_3a','elb_2a','wrist_1a','elb_1a','arm_2a'): q=J[f'{s}_{b_}']; seg.append((f'{s}_{b_}',q+AX[f'{s}_{b_}']*.05,q+AX[f'{s}_{b_}']*.24,1))
from mathutils.kdtree import KDTree
KT=KDTree(len(P)); [KT.insert(q,i) for i,q in enumerate(P.tolist())]; KT.balance()
def weights(X):
    n=len(X); W=np.zeros((n,len(names))); ix={k:i for i,k in enumerate(names)}; x,y=X[:,0],X[:,1]
    tm=np.array([tail[KT.find(q)[1]] for q in X.tolist()]); x0=CFG['x0']*S
    w=ss(x0*.75,x0*1.45,abs(x))*~tm
    D=[]
    for k,(b,p0,p1,f) in enumerate(seg):
        d=p1-p0; t=np.clip(((X-p0)@d)/(d@d),0,1); q=X-p0-t[:,None]*d; D.append(np.hypot(np.hypot(q[:,0],q[:,1]),q[:,2]*.5)*f+(9 if (b[0]=='L') else 0)*(x>0)+(9 if b[0]=='R' else 0)*(x<0))
    D=1/(np.array(D).T+.012)**4; D/=D.sum(1,keepdims=True)
    for k,(b,*_) in enumerate(seg): W[:,ix[b]]+=D[:,k]*w
    r=(1-w)*~tm; c=ss(-.09,.02,y); W[:,ix['Pelvis']]+=r*(1-c); W[:,ix['Chest']]+=r*c
    if tm.any():
        k=ss(-.10,-.16,y)*0+ss(.09,.17,-y); sd=np.clip(abs(x)/.06,0,1)*k; T=tm*1.; W[:,ix['Tail_1']]+=T*(1-k); far=ss(.2,.3,-y)
        for s,q in (('L',x<0),('R',x>=0)): W[:,ix['Tail_2_'+s]]+=T*k*sd*(1-far)*q; W[:,ix['Tail_3_'+s]]+=T*k*sd*far*q
        W[:,ix['Tail_2']]+=T*k*(1-sd)*(1-far)*(k>0); W[:,ix['Tail_3']]+=T*k*(1-sd)*far
    o=np.sort(W,1)[:,-4:-3]; W=np.where(W<np.maximum(o,.01),0,W); return W/W.sum(1,keepdims=True)
bpy.ops.wm.read_factory_settings(use_empty=True); link=bpy.context.scene.collection.objects.link
def mesh(n,P,F,U):
    me=bpy.data.meshes.new(n); me.from_pydata(P.tolist(),[],F.tolist()); me.uv_layers.new(name='UVMap').data.foreach_set('uv',U.astype('f4').ravel()); me.polygons.foreach_set('use_smooth',np.ones(len(F),bool)); me.update(); return me
hp=bpy.data.objects.new('hp',mesh('hp',P,F,U)); link(hp); mat=bpy.data.materials.new(NAME)
A=bpy.data.armatures.new('Armature'); arm=bpy.data.objects.new('Armature',A); link(arm); bpy.context.view_layer.objects.active=arm; bpy.ops.object.mode_set(mode='EDIT')
for k,n in enumerate(names):
    if n=='Scene_Root': continue      # the importer adds this one itself
    e=A.edit_bones.new(n); e.head=(0,0,0); e.tail=(0,.03,0); M=BB[k].copy(); M[:3,:3]/=np.linalg.norm(M[:3,:3],axis=0); e.matrix=Matrix(M.tolist())
    if par[k]>0: e.parent=A.edit_bones[names[par[k]]]
bpy.ops.object.mode_set(mode='OBJECT'); err=max(np.abs(np.array(A.bones[n].matrix_local)-BB[k]).max() for k,n in enumerate(names) if n!='Scene_Root'); print('ARMATURE error',err)
obs=[arm]; stat=[]
for i,t in enumerate((12000,5000,2000,800,300)):
    o=bpy.data.objects.new('t',hp.data.copy()); link(o); d=o.modifiers.new('d','DECIMATE'); d.ratio=t/len(F); d.use_collapse_triangulate=True
    me=bpy.data.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get())); bpy.data.objects.remove(o); me.name=f'{NAME}_LOD{i}'; me.materials.clear(); me.materials.append(mat)
    o=bpy.data.objects.new(f'{NAME}_LOD{i}',me); link(o); X=np.empty(len(me.vertices)*3); me.vertices.foreach_get('co',X); W=weights(X.reshape(-1,3))
    for k,n in enumerate(names):
        q=np.flatnonzero(W[:,k]>0)
        if len(q)==0 and i>0: continue
        g=o.vertex_groups.new(name=n); [g.add([int(v)],float(W[v,k]),'REPLACE') for v in q]
    o.parent=arm; o.modifiers.new('Armature','ARMATURE').object=arm; obs.append(o); stat.append(len(me.polygons))
print('LODS',stat); os.makedirs(H+'/out',exist_ok=True); bpy.ops.object.select_all(action='DESELECT'); [o.select_set(True) for o in obs]
bpy.ops.export_scene.fbx(filepath=f'{H}/out/{NAME}.fbx',use_selection=True,object_types={'MESH','ARMATURE'},use_mesh_modifiers=False,mesh_smooth_type='FACE',use_tspace=False,add_leaf_bones=False,bake_anim=False,path_mode='STRIP',primary_bone_axis='Y',secondary_bone_axis='X')
bpy.data.objects.remove(hp); bpy.ops.wm.save_as_mainfile(filepath=f'{H}/out/{NAME}.blend')
