"""Shared steps for fitting a bird mesh to the skeleton of the game's pigeon. Axes: x right, y forward, z up."""
import bpy,sys,os,json
import numpy as np
H=os.path.dirname(os.path.abspath(__file__)); sys.path[:0]=[H,H+'/../tools']; os.chdir(H+'/..')
import bind as BD
from mathutils import Matrix,Vector
from mathutils.kdtree import KDTree
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
names,par,BW=BD.bind('Columba_livia_domestica'); SW=np.eye(4)[[0,2,1,3]]; BB=[SW@m@SW for m in BW]; ix={k:i for i,k in enumerate(names)}; JP={n:BB[k][:3,3] for n,k in ix.items()}; AX={n:BB[k][:3,0]/np.linalg.norm(BB[k][:3,0]) for n,k in ix.items()}
po=json.load(open(H+'/pose.json'))['Kestrel:9']; IDLE={n:np.array(v[9:])[[0,2,1]] for n,v in po.items()}       # the pigeon as it sits in the game
def load(d,yaw):
    z=np.load(f'{H}/../free/{d}/mesh.npz'); V=z['V']; t=np.radians(yaw); V=V@np.array([[np.cos(t),-np.sin(t),0],[np.sin(t),np.cos(t),0],[0,0,1]]).T; return V/np.ptp(V,axis=0).max(),z['F'],z['U']
def bend(a,d,deg,a0,a1,dc):      # turns the front part of a body upwards without folds: a along the body, d towards the belly
    k=np.radians(deg)/(a1-a0); s=np.clip(a-a0,0,a1-a0); t=k*s; ca=np.where(a>a0,a0,a); R=1/k; A2=ca+np.sin(t)*R+np.maximum(a-a1,0)*np.cos(t); D2=dc-(1-np.cos(t))*R-np.maximum(a-a1,0)*np.sin(t); o=d-dc
    return A2+np.sin(t)*o,D2+np.cos(t)*o
def clean(W):
    o=np.sort(W,1)[:,-4:-3]; W=np.where(W<np.maximum(o,.01),0,W); return W/W.sum(1,keepdims=True)
def unpose(P,W):      # a shape built as it stands in the game: takes the pose out of it
    K=np.zeros((len(names),4,4)); K[:]=np.eye(4)
    for n,v in po.items():
        if n in ix: M=np.eye(4); M[:3,:3]=np.array(v[:9]).reshape(3,3).T; M[:3,3]=v[9:]; R=M@np.linalg.inv(BW[ix[n]]); u,_,vt=np.linalg.svd(R[:3,:3]); R[:3,:3]=u@vt; K[ix[n]]=SW@R@SW
    bad=[names[i] for i in np.flatnonzero(W.sum(0)) if names[i] not in po and 'LegToe' not in names[i]]; assert not bad,bad
    for i,n in enumerate(names):
        if 'LegToe' in n: K[i]=K[par[i]]
    M=np.einsum('vb,bij->vij',W,K); return np.linalg.solve(M,np.c_[P,np.ones(len(P))][:,:,None])[:,:3,0]
def claws(P,W,FEET):      # two more joints for every toe
    from claws import Claws
    K=np.zeros((len(names),4,4)); K[:]=np.eye(4)
    for n,v in po.items():
        if n in ix: M=np.eye(4); M[:3,:3]=np.array(v[:9]).reshape(3,3).T; M[:3,3]=v[9:]; R=M@np.linalg.inv(BW[ix[n]]); u,_,vt=np.linalg.svd(R[:3,:3]); R[:3,:3]=u@vt; K[ix[n]]=SW@R@SW
    mk={}; an={}; feet=[ix[s+n] for s in 'LR' for n in ('LegAnkle','LegDigit11','LegDigit21','LegDigit31','LegDigit32')]; f=W[:,feet].sum(1)
    for s,(o,tips) in FEET.items():      # every point of a foot belongs to the toe whose line it is nearest to
        o=np.array(o); an[s]=o; q=(f>.5)&((P[:,0]<0)==(s=='L')); D=[]
        for e in tips: v=np.array(e)-o; u=np.clip(((P[:,:2]-o)@v)/(v@v),0,1); D.append(np.hypot(*(P[:,:2]-o-u[:,None]*v).T))
        near=np.argmin(D,0); W[q,ix[s+'LegAnkle']]+=W[q][:,[k for k in feet if k!=ix[s+'LegAnkle']]].sum(1); W[np.ix_(q,[k for k in feet if k!=ix[s+'LegAnkle']])]=0
        for t in range(4): mk[s,t+1]=q&(near==t)&(np.hypot(*(P[:,:2]-o).T)>.002)
    C=Claws(names,par,BB,K,P,mk,an); W=C.split(W,P,mk); names[:]=C.names; par[:]=C.par; BB[:]=C.BB; ix.update({k:i for i,k in enumerate(names)}); return W
SPINE=('Pelvis','Spine','Chest','Neck_1','Neck_2','Neck_3','Head'); SU=(0,.18,.38,.535,.71,.845,1)
def spread(P,F,leg,belly_h,far=.03,rounds=1500):      # how much the skin follows each leg: 1 on the leg, 0 on the body, evenly less in between
    _,rep=np.unique(np.round(P,5),axis=0,return_inverse=True); rep=rep.ravel(); n=rep.max()+1; Q=np.zeros((n,3)); Q[rep]=P; lg=np.zeros(n,bool); lg[rep]=leg      # points that lie on each other belong together
    E=np.unique(np.sort(rep[np.r_[F[:,[0,1]],F[:,[1,2]],F[:,[2,0]]]],1),axis=0); E=E[E[:,0]!=E[:,1]]; out=[]
    for sd in (-1,1):
        solid=lg&(Q[:,2]<belly_h*.88)&(Q[:,0]*sd>0); S=Q[solid][::3]; d=np.full(n,9.)
        for i in range(0,n,4000): d[i:i+4000]=np.sqrt(((Q[i:i+4000,None]-S[None])**2).sum(2).min(1))
        free=~solid&(d<far); q=E[free[E].any(1)]; w=1/(np.linalg.norm(Q[q[:,0]]-Q[q[:,1]],axis=1)+1e-4); k=np.where(solid,1.,np.where(free,ss(far,0,d),0)); den=np.bincount(q[:,0],w,n)+np.bincount(q[:,1],w,n)+1e-12
        for _ in range(rounds): a=(np.bincount(q[:,0],w*k[q[:,1]],n)+np.bincount(q[:,1],w*k[q[:,0]],n))/den; k=np.where(free,a,k)
        out.append(k[rep]); print('SPREAD',sd,'leg',int(solid.sum()),'between',int(free.sum()))
    t=np.maximum(out[0]+out[1],1); return out[0]/t,out[1]/t
def sit_weights(P,pelvis,neck,head,leg,foot_h,heel_h,belly_h,tail,F=None):      # pelvis, neck, head: (forward, height) of the own joints; leg: mask; tail: (start, end) forward
    W=np.zeros((len(P),len(names))); q=P[:,1:]; a,b,c=map(np.array,(pelvis,neck,head)); best=np.full(len(P),9.); u=np.zeros(len(P))
    for p,r,u0,u1 in ((a,b,0,.535),(b,c,.535,1.)):
        v=r-p; t=((q-p)@v)/(v@v); t=np.clip(t,0,1 if u1<1 else 1.4); e=np.linalg.norm(q-p-t[:,None]*v,axis=1); m=e<best; best=np.where(m,e,best); u=np.where(m,u0+t*(u1-u0),u)
    up=np.array([ss(k-w,k+w,u) for k,w in zip(SU,(.09,.09,.09,.09,.11,.13,.16))]); up[0]=1
    for i,n in enumerate(SPINE): W[:,ix[n]]=up[i]-(up[i+1] if i<6 else 0)
    k=ss(tail[0],tail[1],P[:,1])*~leg; W*=(1-k)[:,None]; W[:,ix['Tail_1']]+=k
    k=leg*ss(belly_h*1.25,belly_h*.95,P[:,2]); kl,kr=(k*(P[:,0]<0),k*(P[:,0]>=0)) if F is None else spread(P,F,leg,belly_h); W*=(1-kl-kr)[:,None]; h=P[:,2]; f=ss(foot_h*1.6,foot_h*.9,h); t=ss(heel_h*1.2,heel_h*.75,h)
    for s,m,k in (('L',1,kl),('R',1,kr)):
        W[:,ix[s+'Leg1']]+=k*(1-t)*m; W[:,ix[s+'Leg3']]+=k*t*(1-f)*m; o=IDLE[s+'LegAnkle']; dx=(P[:,0]-o[0])*(-1 if s=='L' else 1); dy=P[:,1]-IDLE[s+'LegDigit21'][1]; fr=ss(-.002,.006,dy); bk=ss(-.012,-.02,dy); an=np.degrees(np.arctan2(dx,np.maximum(dy,0)+.006)); i1=ss(-6,-16,an); o1=ss(10,22,an)
        for n,w in (('LegDigit11',fr*i1),('LegDigit31',fr*o1),('LegDigit21',fr*(1-i1)*(1-o1)),('LegDigit32',bk),('LegAnkle',1-fr-bk*(1-fr))): W[:,ix[s+n]]+=k*f*np.maximum(w,0)*m
    return clean(W)
def fly_weights(P,a,wing,tail,body=(-.16,0.),tl=(-.2,-.28,-.42),inner=(.026,.055)):      # a: along the body, wing and tail: masks 0..1
    W=np.zeros((len(P),len(names))); X=P[:,0]; ba=ss(*body,a); W[:,ix['Pelvis']]=1-ba; W[:,ix['Chest']]=ba; seg=[]
    for s in 'LR':
        for p,q in (('arm','elb'),('elb','wrist'),('wrist','wrist_5a')): seg.append((f'{s}_{p}',JP[f'{s}_{p}'],JP[f'{s}_{q}'],1.35))
        for p,q in (('wrist_5a','wrist_5b'),('wrist_2a','wrist_2b'),('wrist_3a','wrist_3b')): e=JP[f'{s}_{q}']; seg+=[(f'{s}_{p}',JP[f'{s}_{p}'],e,1),(f'{s}_{q}',e,e+AX[f'{s}_{q}']*.1,1)]
        for q in ('elb_3a','elb_2a','wrist_1a','elb_1a','arm_2a'): e=JP[f'{s}_{q}']; seg.append((f'{s}_{q}',e+AX[f'{s}_{q}']*.025,e+AX[f'{s}_{q}']*.11,1))
    D=[]
    for b,p0,p1,f in seg: v=p1-p0; t=np.clip(((P-p0)@v)/(v@v),0,1); q=P-p0-t[:,None]*v; D.append(np.hypot(np.hypot(q[:,0],q[:,1]),q[:,2]*.5)*f+(9*(X>0) if b[0]=='L' else 9*(X<0)))
    D=1/(np.array(D).T+.006)**4; D/=D.sum(1,keepdims=True); k=ss(*inner,abs(X))*wing; W*=(1-k)[:,None]
    for i,(b,*_) in enumerate(seg): W[:,ix[b]]+=D[:,i]*k
    k=ss(tl[0],tl[1],a)*tail; W*=(1-k)[:,None]; far=ss(tl[1],tl[2],a)*k; sd=np.clip(abs(X)/.03,0,1); W[:,ix['Tail_1']]+=k-far
    for s,q in (('L',X<0),('R',X>=0)): W[:,ix['Tail_2_'+s]]+=far*sd*q
    W[:,ix['Tail_2']]+=far*(1-sd); return clean(W)
def mesh(n,P,F,U):
    me=bpy.data.meshes.new(n); me.from_pydata(P.tolist(),[],F.tolist()); me.uv_layers.new(name='UVMap').data.foreach_set('uv',U.astype('f4').ravel()); me.polygons.foreach_set('use_smooth',np.ones(len(F),bool)); me.update(); return me
def start(): bpy.ops.wm.read_factory_settings(use_empty=True)
link=lambda o:bpy.context.scene.collection.objects.link(o)
def preview(P,F,U,tag,tex,mi=None,size=None,views='acdbe',res=(760,560)):      # tex: list of colour maps, one per material
    o=bpy.data.objects.new('pv',mesh('pv',P,F,U)); link(o)
    for k,f in enumerate(tex):
        m=bpy.data.materials.new(f'p{k}'); m.use_nodes=True; t=m.node_tree; b=next(q for q in t.nodes if q.type=='BSDF_PRINCIPLED'); i=t.nodes.new('ShaderNodeTexImage'); i.image=bpy.data.images.load(f); t.links.new(i.outputs[0],b.inputs['Base Color']); b.inputs['Roughness'].default_value=.7; o.data.materials.append(m)
    if mi is not None: o.data.polygons.foreach_set('material_index',np.asarray(mi,'i4'))
    S=bpy.context.scene; S.world=bpy.data.worlds.new('w'); S.world.use_nodes=True; S.world.node_tree.nodes['Background'].inputs[0].default_value=(.8,.85,.95,1); su=bpy.data.objects.new('s',bpy.data.lights.new('s','SUN')); su.data.energy=3; su.rotation_euler=(.6,.4,0); link(su)
    cam=bpy.data.objects.new('c',bpy.data.cameras.new('c')); link(cam); S.camera=cam; cam.data.type='ORTHO'; cam.data.ortho_scale=size or np.ptp(P,axis=0).max()*1.1; S.render.engine='CYCLES'; S.cycles.samples=8; S.cycles.use_denoising=True; S.render.resolution_x,S.render.resolution_y=res; S.view_settings.view_transform='Standard'; c=Vector(((P.min(0)+P.max(0))/2).tolist())
    for k,v in dict(a=(1,0,.05),b=(0,0,1),c=(.7,.8,.25),d=(-.5,-.8,.4),e=(0,0,-1),f=(0,1,0)).items():
        if k in views: v=Vector(v).normalized(); cam.location=c+v*3; cam.rotation_euler=(-v).to_track_quat('-Z','Y').to_euler(); S.render.filepath=f'{H}/k_{tag}_{k}.png'; bpy.ops.render.render(write_still=True)
def export(NAME,P,F,U,W,lods,mats,mi=None):
    import beak; hd=ix['Head']; M=np.eye(4); v=po['Head']; M[:3,:3]=np.array(v[:9]).reshape(3,3).T; M[:3,3]=v[9:]; R=M@np.linalg.inv(BW[hd]); u,_,vt=np.linalg.svd(R[:3,:3]); R[:3,:3]=u@vt; KH=SW@R@SW; K_=np.array([np.eye(4)]*len(names)); K_[hd]=KH; BB.append(beak.bone(NAME,names,par,BB,K_)); ix['Beak']=len(names)-1; W=np.c_[W,np.zeros(len(W))]      # the bill is cut in every level by itself, in the pose the bird was built in
    hp=bpy.data.objects.new('hp',mesh('hp',P,F,U)); link(hp); mm=[bpy.data.materials.new(m) for m in mats]; [hp.data.materials.append(m) for m in mm]; used=np.flatnonzero(W.sum(0))
    for k in used: hp.data.attributes.new(f'w{k}','FLOAT','POINT').data.foreach_set('value',W[:,k].astype('f4'))      # the weights go through the simplifying with the mesh: the nearest point could belong to the other foot
    if mi is not None: hp.data.polygons.foreach_set('material_index',np.asarray(mi,'i4'))
    A=bpy.data.armatures.new('Armature'); arm=bpy.data.objects.new('Armature',A); link(arm); bpy.context.view_layer.objects.active=arm; bpy.ops.object.mode_set(mode='EDIT')
    for k,n in enumerate(names):
        if n=='Scene_Root': continue      # the importer adds this one itself
        e=A.edit_bones.new(n); e.head=(0,0,0); e.tail=(0,.03,0); M=BB[k].copy(); M[:3,:3]/=np.linalg.norm(M[:3,:3],axis=0); e.matrix=Matrix(M.tolist())
        if par[k]>0: e.parent=A.edit_bones[names[par[k]]]
    bpy.ops.object.mode_set(mode='OBJECT'); err=max(np.abs(np.array(A.bones[n].matrix_local)-BB[k]).max() for k,n in enumerate(names) if n!='Scene_Root'); assert err<1e-4,err
    obs=[arm]; stat=[]
    for i,t in enumerate(lods):
        o=bpy.data.objects.new('t',hp.data.copy()); link(o)
        if t<len(F): d=o.modifiers.new('d','DECIMATE'); d.ratio=t/len(F); d.use_collapse_triangulate=True
        me=bpy.data.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get())); bpy.data.objects.remove(o); me.name=f'{NAME}_LOD{i}'; assert len(me.materials)==len(mm); assert len(set(p.material_index for p in me.polygons))==len(mm)
        o=bpy.data.objects.new(f'{NAME}_LOD{i}',me); link(o); q=np.empty(len(me.vertices)*3); me.vertices.foreach_get('co',q); w=np.zeros((len(me.vertices),len(names)))
        for k in used: v=np.empty(len(me.vertices),'f4'); me.attributes[f'w{k}'].data.foreach_get('value',v); w[:,k]=np.maximum(v,0); me.attributes.remove(me.attributes[f'w{k}'])
        w=clean(w/np.maximum(w.sum(1,keepdims=True),1e-6))
        if i<3:
            V=q.reshape(-1,3); T=np.array([p.vertices[:] for p in me.polygons]); uv=np.empty(len(me.loops)*2,'f4'); me.uv_layers[0].data.foreach_get('uv',uv); uv=uv.reshape(-1,3,2); m0=np.array([p.material_index for p in me.polygons]); V,T,uv,w=beak.add(NAME,i,(np.c_[V,np.ones(len(V))]@KH.T)[:,:3],T,uv,w,names); V=(np.c_[V,np.ones(len(V))]@np.linalg.inv(KH).T)[:,:3]; m2=mesh(me.name+'_b',V,T,uv); [m2.materials.append(m) for m in mm]; m2.polygons.foreach_set('material_index',np.where(beak.SRC<0,0,m0[beak.SRC]).astype('i4')); o.data=m2; bpy.data.meshes.remove(me); me=m2; me.name=f'{NAME}_LOD{i}'
        lr=[sum(w[:,k] for k in used if names[k][0]==c and 'Leg' in names[k]) for c in 'LR']; e=np.array([e.vertices[:] for e in me.edges]); a,b=[(lr[0][e[:,j]]-lr[1][e[:,j]]) for j in (0,1)]; print('LOD',i,'edges from one leg to the other',int(((a>.6)&(b<-.6)|(a<-.6)&(b>.6)).sum()),'mixed',int(((lr[0]>.15)&(lr[1]>.15)).sum()))
        for k,n in enumerate(names):
            v=np.flatnonzero(w[:,k]>0)
            if len(v)==0 and i>0: continue
            g=o.vertex_groups.new(name=n); [g.add([int(j)],float(w[j,k]),'REPLACE') for j in v]
        o.parent=arm; o.modifiers.new('Armature','ARMATURE').object=arm; obs.append(o); stat.append(len(me.polygons))
    print('EXPORT',NAME,'lods',stat,'bones',len(np.flatnonzero(W.sum(0)))); bpy.ops.object.select_all(action='DESELECT'); [o.select_set(True) for o in obs]
    import direct; direct.fix(arm,[o for o in bpy.context.selected_objects if o.type=='MESH'],direct.pose(NAME))
    bpy.ops.export_scene.fbx(filepath=f'{H}/out/{NAME}.fbx',use_selection=True,object_types={'MESH','ARMATURE'},use_mesh_modifiers=False,mesh_smooth_type='FACE',use_tspace=False,add_leaf_bones=False,bake_anim=False,path_mode='STRIP',primary_bone_axis='Y',secondary_bone_axis='X')
    bpy.data.objects.remove(hp); bpy.ops.wm.save_as_mainfile(filepath=f'{H}/out/{NAME}.blend')
