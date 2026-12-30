"""blender -b -P joints/dump.py -- <n of 4>: models with their weights, in the pose of the game -> joints/<model>.npz"""
import bpy,sys,os,glob,numpy as np
W=os.environ['GZ_BIRDS']+'/'; os.chdir(W); sys.path.insert(0,W+'raptor'); import direct
SW=np.eye(4)[[0,2,1,3]]; part=int(sys.argv[-1])
for f in sorted(glob.glob(W+'raptor/out/GZ_Bird_*.fbx'))[part::4]:
    n=os.path.basename(f)[:-4]; po=direct.pose(n); bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=f)
    arm=next((o for o in bpy.data.objects if o.type=='ARMATURE'),None)
    if not arm: continue
    B=[b.name for b in arm.data.bones]; par=[B.index(b.parent.name) if b.parent else -1 for b in arm.data.bones]; bind=[SW@np.array(arm.matrix_world@b.matrix_local)@SW for b in arm.data.bones]; P=[]
    for i,b in enumerate(B):
        bind[i][:3,:3]/=np.linalg.norm(bind[i][:3,:3],axis=0)
        if b in po: M=direct.mat(po[b]); u,_,v=np.linalg.svd(M[:3,:3]); M[:3,:3]=u@v
        else: M=bind[i] if par[i]<0 else P[par[i]]@np.linalg.inv(bind[par[i]])@bind[i]
        P.append(M)
    o=sorted((o for o in bpy.data.objects if o.type=='MESH'),key=lambda o:o.name)[0]; g=[x.name for x in o.vertex_groups]; w=np.zeros((len(o.data.vertices),len(B))); V=np.zeros((len(w),4)); V[:,3]=1
    for v in o.data.vertices:
        V[v.index,:3]=np.array(o.matrix_world@v.co)[[0,2,1]]
        for q in v.groups: w[v.index,B.index(g[q.group])]=q.weight
    K=np.array(P)@np.linalg.inv(np.array(bind)); S=np.einsum('vb,bij,vj->vi',w,K,V)[:,:3]
    np.savez(W+f'joints/{n}.npz',S=S,w=w,B=np.array(B),par=par,P=np.array(P)); print('DUMP',n,len(S))
