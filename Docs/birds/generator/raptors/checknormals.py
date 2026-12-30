"""checknormals.py -- <fbx>...: puts every model into the game's pose (standing or flying) and compares the stored directions of the surface with the real ones"""
import bpy,sys,os,json,numpy as np
H=os.path.dirname(os.path.abspath(__file__)); SW=np.eye(4)[[0,2,1,3]]
def mat(v): M=np.eye(4); M[:3,:3]=np.array(v[:9]).reshape(3,3).T; M[:3,3]=v[9:]; return M
for f in sys.argv[sys.argv.index('--')+1:]:
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=f); arm=next(o for o in bpy.data.objects if o.type=='ARMATURE'); n=os.path.basename(f)[8:-4]; B=arm.data.bones; gull=any('Larus' in b.name or b.name=='LLegToe' for b in B) ; txt=[]
    fly=not n.endswith('_Sit'); G=json.load(open(H+'/flypose.json')) if fly else {'gull':json.load(open(H+'/../work/gullpose.json')),'pigeon':json.load(open(H+'/pose.json'))['Kestrel:9']}
    big=any(k in n for k in ('Vulture','Eagle')); po=G['gull' if big else 'pigeon']; K={}
    for b in B:      # parents first
        if b.name in po: R=mat(po[b.name])@np.linalg.inv(SW@np.array(arm.matrix_world@b.matrix_local)@SW); u,_,vt=np.linalg.svd(R[:3,:3]); R[:3,:3]=u@vt; K[b.name]=SW@R@SW
        else: K[b.name]=K[b.parent.name] if b.parent else np.eye(4)
    for o in sorted((o for o in bpy.data.objects if o.type=='MESH'),key=lambda o:o.name)[:2]:
        me=o.data; me.calc_loop_triangles(); V=np.array([o.matrix_world@v.co for v in me.vertices]); R=np.array(o.matrix_world.to_3x3()); W=np.zeros((len(V),4,4)); g=[x.name for x in o.vertex_groups]
        for v in me.vertices:
            for q in v.groups: W[v.index]+=q.weight*K[g[q.group]]
        P=np.einsum('vij,vj->vi',W,np.c_[V,np.ones(len(V))])[:,:3]; F=np.array([t.vertices[:] for t in me.loop_triangles]); L=np.array([t.loops[:] for t in me.loop_triangles]); N=np.array([c.vector for c in me.corner_normals])@R.T; T=P[F]; fn=np.cross(T[:,1]-T[:,0],T[:,2]-T[:,0]); a=np.linalg.norm(fn,axis=1); vn=np.zeros_like(P); [np.add.at(vn,F[:,j],fn) for j in range(3)]
        e=np.einsum('fjk,fk->fj',W[F[:,0]][:,:3,:3],N[L[:,0]]); e/=np.linalg.norm(e,axis=1)[:,None]+1e-15; t=vn[F[:,0]]; t/=np.linalg.norm(t,axis=1)[:,None]+1e-15; d=np.degrees(np.arccos((e*t).sum(1).clip(-1,1))); txt.append('%.1f%%'%(100*a[d>60].sum()/a.sum()))
    print('CHECK %-20s area with wrong directions, two finest levels: %s'%(n,'  '.join(txt)))
