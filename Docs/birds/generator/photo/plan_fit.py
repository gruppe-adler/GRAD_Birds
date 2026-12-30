"""plan_fit.py <bird> <Name>: photo bird on the gull's skeleton (soaring birds), LODs and FBX"""
import bpy,sys,os,numpy as np
H=os.path.dirname(os.path.abspath(__file__)); sys.path[:0]=[H,H+'/../tools']; os.chdir(H+'/..')
import bind as BD
from mathutils import Matrix
from mathutils.kdtree import KDTree
from birds_photo import CFG
bird,NAME=sys.argv[sys.argv.index('--')+1:]; NAME='GZ_Bird_'+NAME; C=CFG[bird]; z=np.load(f'free/{bird}_photo/mesh.npz'); P,F,U=z['V'],z['F'],z['U']; sc=float(z['sc'])
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1)); Yp=lambda r:C['lead'][1]+(C['lead_py']-r)*sc
PG=C.get('skel')=='pigeon'; q_=.45 if PG else 1.; names,par,BW=BD.bind('Columba_livia_domestica' if PG else 'Larus_argentatus'); SW=np.eye(4)[[0,2,1,3]]; BB=[SW@w@SW for w in BW]; J={n:BB[k][:3,3] for k,n in enumerate(names)}; AX={n:BB[k][:3,0]/np.linalg.norm(BB[k][:3,0]) for k,n in enumerate(names)}; ix={k:i for i,k in enumerate(names)}
seg=[]
for s in 'LR':
    for a_,b_ in (('arm','elb'),('elb','wrist'),('wrist','wrist_5a')): seg.append((f'{s}_{a_}',J[f'{s}_{a_}'],J[f'{s}_{b_}'],1.35))
    for a_,b_ in (('wrist_5a','wrist_5b'),('wrist_2a','wrist_2b'),('wrist_3a','wrist_3b')): seg.append((f'{s}_{a_}',J[f'{s}_{a_}'],J[f'{s}_{b_}'],1)); q=J[f'{s}_{b_}']; seg.append((f'{s}_{b_}',q,q+AX[f'{s}_{b_}']*.2*q_,1))
    for b_ in ('elb_3a','elb_2a','wrist_1a','elb_1a','arm_2a'): q=J[f'{s}_{b_}']; seg.append((f'{s}_{b_}',q+AX[f'{s}_{b_}']*.05*q_,q+AX[f'{s}_{b_}']*.24*q_,1))
wr=np.array(C['width'],float)
def weigh(P):      # by the place in the wing plane only: upper and lower side move as one
    P=np.c_[P[:,:2],np.full(len(P),C['z'])]
    W=np.zeros((len(P),len(names))); x,y=P[:,0],P[:,1]; ax=abs(x); hw=np.interp(C['lead_py']-(y-C['lead'][1])/sc,wr[:,0],wr[:,1])*sc; t0=Yp(C['tail0']); rw_=C['lead_py']-(y-C['lead'][1])/sc; tm=(y<t0)&(ax<np.interp(rw_,[C['tail0'],C['tail0']+100],[np.interp(C['tail0'],wr[:,0],wr[:,1])*1.12,C.get('tailw',C['body']*1.05)])*sc)
    w=ss(hw*.80,hw*1.35,ax)*~tm*((y<Yp(C['neck']-110))|(ax>hw*1.7)); D=[]
    rs=.05*q_; DS=0; P0=P      # averaged over the surroundings: soft bends instead of creases
    for ox,oy in ((0,0),(1,0),(-1,0),(0,1),(0,-1),(.7,.7),(-.7,.7),(.7,-.7),(-.7,-.7)):
        P=P0+np.array([ox*rs,oy*rs,0]); D=[]
        for b,p0,p1,f in seg: p0=np.r_[p0[:2],C['z']]; p1=np.r_[p1[:2],C['z']]; d=p1-p0; t=np.clip(((P-p0)@d)/(d@d),0,1); q=P-p0-t[:,None]*d; D.append(np.hypot(q[:,0],q[:,1])*f+(9*(P0[:,0]>0) if b[0]=='L' else 9*(P0[:,0]<0)))
        D=1/(np.array(D).T+.012*q_)**4; DS=DS+D/D.sum(1,keepdims=True)
    P=P0; D=DS/DS.sum(1,keepdims=True)
    for k,(b,*_) in enumerate(seg): W[:,ix[b]]+=D[:,k]*w
    r=1-w; te=Yp(C['bodyend']); k=r*ss(t0,te,y)*tm; r=r-k; c=ss(-.09*q_,.02*q_,y); W[:,ix['Pelvis']]+=r*(1-c); ny=Yp(C['neck']); d=J['Head'][1]-ny; n1=ss(ny-.25*d,ny+.45*d,y); n2=ss(ny+.35*d,ny+1.05*d,y); W[:,ix['Chest']]+=r*c*(1-n1); W[:,ix['Neck_1']]+=r*c*n1*(1-n2); W[:,ix['Head']]+=r*c*n1*n2
    far=ss(te,te-.12*q_,y)*k; sd=np.clip(ax/(.06*q_),0,1); W[:,ix['Tail_1']]+=k-far
    for s,q in (('L',x<0),('R',x>=0)): W[:,ix['Tail_2_'+s]]+=far*sd*q
    W[:,ix['Tail_2']]+=far*(1-sd); o=np.sort(W,1)[:,-4:-3]; W=np.where(W<np.maximum(o,.01),0,W); W/=W.sum(1,keepdims=True); assert np.isfinite(W).all()
    return W
import json      # neck and head: built so that they look as in the pictures when the game's flight animation plays
fp=json.load(open(H+'/flypose.json'))['pigeon' if PG else 'gull']; FM={}
for n in ('Chest','Neck_1','Head'): M=np.eye(4); M[:3,:3]=np.array(fp[n][:9]).reshape(3,3).T; M[:3,3]=[0,*fp[n][10:]]; R=M@np.linalg.inv(BW[ix[n]]); u_,_,v_=np.linalg.svd(R[:3,:3]); R[:3,:3]=u_@v_; FM[n]=SW@R@SW
def unfly(P,W):
    K=np.zeros((len(names),4,4)); K[:]=np.eye(4)
    for n in ('Neck_1','Head'): K[ix[n]]=np.linalg.inv(FM['Chest'])@FM[n]
    if 'Beak' in names: K[names.index('Beak')]=K[ix['Head']]
    M=np.einsum('vb,bij->vij',W,K); assert np.linalg.det(M[:,:3,:3]).min()>.3; return np.linalg.solve(M,np.c_[P,np.ones(len(P))][:,:,None])[:,:3,0]
import eyes,beak; beak.frame(NAME,P,eyes.measure(NAME,P,F,U)); K_=np.array([np.eye(4)]*len(names)); K_[ix['Head']]=np.linalg.inv(FM['Chest'])@FM['Head']; BB.append(beak.bone(NAME,names,par,BB,K_))
W=weigh(P)
bpy.ops.wm.read_factory_settings(use_empty=True); link=bpy.context.scene.collection.objects.link; mat=bpy.data.materials.new(NAME)
def mesh(n,P,F,U):
    me=bpy.data.meshes.new(n); me.from_pydata(P.tolist(),[],F.tolist()); me.uv_layers.new(name='UVMap').data.foreach_set('uv',U.astype('f4').ravel()); me.polygons.foreach_set('use_smooth',np.ones(len(F),bool)); me.materials.append(mat); me.update(); return me
hp=bpy.data.objects.new('hp',mesh('hp',P,F,U)); link(hp); KT=KDTree(len(P)); [KT.insert(q,i) for i,q in enumerate(P.tolist())]; KT.balance()
A=bpy.data.armatures.new('Armature'); arm=bpy.data.objects.new('Armature',A); link(arm); bpy.context.view_layer.objects.active=arm; bpy.ops.object.mode_set(mode='EDIT')
for k,n in enumerate(names):
    if n=='Scene_Root': continue
    e=A.edit_bones.new(n); e.head=(0,0,0); e.tail=(0,.03,0); M=BB[k].copy(); M[:3,:3]/=np.linalg.norm(M[:3,:3],axis=0); e.matrix=Matrix(M.tolist())
    if par[k]>0: e.parent=A.edit_bones[names[par[k]]]
bpy.ops.object.mode_set(mode='OBJECT'); assert max(np.abs(np.array(A.bones[n].matrix_local)-BB[k]).max() for k,n in enumerate(names) if n!='Scene_Root')<1e-4
obs=[arm]; stat=[]
import eyes
for i,t in enumerate((len(F),5000,2200,900,400)):
    P2,F2,U2=(P,F,U) if i==0 else (z[f'V{i}'],z[f'F{i}'],z[f'U{i}']); w2=weigh(P2); P2,F2,U2,w2=eyes.add(NAME,i,P2,F2,U2,w2,names.index('Head')); P2,F2,U2,w2=beak.add(NAME,i,P2,F2,U2,w2,names); Q2,F2,U2,w2=eyes.legs(NAME,i,unfly(P2,w2),F2,U2,w2,names); me=mesh(f'{NAME}_LOD{i}',Q2,F2,U2); o=bpy.data.objects.new(me.name,me); link(o)
    for k,n in enumerate(names):
        q=np.flatnonzero(w2[:,k]>0)
        if len(q)==0 and i>0: continue
        g=o.vertex_groups.new(name=n); [g.add([int(v)],float(w2[v,k]),'REPLACE') for v in q]
    o.parent=arm; o.modifiers.new('Armature','ARMATURE').object=arm; obs.append(o); stat.append(len(me.polygons))
print('LODS',stat,'bones',len(A.bones)); bpy.ops.object.select_all(action='DESELECT'); [o.select_set(True) for o in obs]
import direct; direct.fix(arm,[o for o in bpy.context.selected_objects if o.type=='MESH'],direct.pose(NAME))
bpy.ops.export_scene.fbx(filepath=f'{H}/out/{NAME}.fbx',use_selection=True,object_types={'MESH','ARMATURE'},use_mesh_modifiers=False,mesh_smooth_type='FACE',use_tspace=False,add_leaf_bones=False,bake_anim=False,path_mode='STRIP',primary_bone_axis='Y',secondary_bone_axis='X')
bpy.data.objects.remove(hp); bpy.ops.wm.save_as_mainfile(filepath=f'{H}/out/{NAME}.blend')
# bend test: wings up, wings down, tail turned
import math
from mathutils import Vector
S=bpy.context.scene; S.world=bpy.data.worlds.new('w'); S.world.use_nodes=True; S.world.node_tree.nodes['Background'].inputs[0].default_value=(.8,.85,.95,1); mat.use_nodes=True; t=mat.node_tree; b=next(q for q in t.nodes if q.type=='BSDF_PRINCIPLED'); i=t.nodes.new('ShaderNodeTexImage'); i.image=bpy.data.images.load(os.path.abspath(f'free/{bird}_photo/Color.png')); t.links.new(i.outputs[0],b.inputs['Base Color']); b.inputs['Roughness'].default_value=.7
for o in obs[2:]: o.hide_render=True
su=bpy.data.objects.new('s',bpy.data.lights.new('s','SUN')); su.data.energy=2.5; su.rotation_euler=(.6,.4,0); link(su); cam=bpy.data.objects.new('c',bpy.data.cameras.new('c')); link(cam); S.camera=cam; cam.data.type='ORTHO'; cam.data.ortho_scale=1.6 if not PG else .62; S.render.engine='CYCLES'; S.cycles.samples=4; S.cycles.use_denoising=True; S.render.resolution_x=900; S.render.resolution_y=600; S.view_settings.view_transform='Standard'
def turn(bone,axis,deg): p=arm.pose.bones[bone]; M=p.matrix.copy(); q=M.translation.copy(); p.matrix=Matrix.Translation(q)@Matrix.Rotation(math.radians(deg),4,axis)@Matrix.Translation(-q)@M; bpy.context.view_layer.update()
def shot(k,d): d=Vector(d).normalized(); cam.location=Vector((0,-.08,.25) if not PG else (0,-.02,.10))+d*4; cam.rotation_euler=(-d).to_track_quat('-Z','Y').to_euler(); S.render.filepath=os.path.abspath(f'shots/{bird}_pose{k}.png'); bpy.ops.render.render(write_still=True)
for s,k in (('L',1),('R',-1)): turn(s+'_arm','Y',30*k); turn(s+'_elb','Y',-12*k); turn(s+'_wrist','Y',-25*k)
shot(0,(.5,1,.35))
for s,k in (('L',1),('R',-1)): turn(s+'_arm','Y',-60*k); turn(s+'_wrist','Y',20*k)
turn('Tail_1','Y',20); shot(1,(.6,1,-.4))
