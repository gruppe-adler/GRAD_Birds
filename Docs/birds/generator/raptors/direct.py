"""direct.py: directions of the surface (normals) as they are in the game's pose. The rest pose of the game's skeleton folds the skin of the neck,
and directions taken from it show as grey patches on the breast. fix(armature, meshes, pose) before the export; checknormals.py must print 0.0 %"""
import json,os,numpy as np
H=os.path.dirname(os.path.abspath(__file__)); SW=np.eye(4)[[0,2,1,3]]
def mat(v): M=np.eye(4); M[:3,:3]=np.array(v[:9]).reshape(3,3).T; M[:3,3]=v[9:]; return M
def pose(name):      # GZ_Bird_<kind>[_Sit]
    g='gull' if any(k in name for k in ('Vulture','Eagle')) else 'pigeon'
    if not name.endswith('_Sit'): return json.load(open(H+'/flypose.json'))[g]
    return json.load(open(H+'/../work/gullpose.json')) if g=='gull' else json.load(open(H+'/pose.json'))['Kestrel:9']
def fix(arm,meshes,po):
    K={}
    for b in arm.data.bones:      # parents first
        if b.name in po: R=mat(po[b.name])@np.linalg.inv(SW@np.array(b.matrix_local)@SW); u,_,vt=np.linalg.svd(R[:3,:3]); R[:3,:3]=u@vt; K[b.name]=SW@R@SW
        else: K[b.name]=K[b.parent.name] if b.parent else np.eye(4)
    for o in meshes:
        me=o.data; me.calc_loop_triangles(); V=np.array([v.co for v in me.vertices]); g=[x.name for x in o.vertex_groups]; W=np.zeros((len(V),4,4))
        for v in me.vertices:
            for q in v.groups: W[v.index]+=q.weight*K[g[q.group]]
        P=np.einsum('vij,vj->vi',W,np.c_[V,np.ones(len(V))])[:,:3]; F=np.array([t.vertices[:] for t in me.loop_triangles]); T=P[F]; fn=np.cross(T[:,1]-T[:,0],T[:,2]-T[:,0]); vn=np.zeros_like(P); [np.add.at(vn,F[:,j],fn) for j in range(3)]
        bad=np.abs(np.linalg.det(W[:,:3,:3]))<1e-4; W[bad]=np.eye(4); n=np.linalg.solve(W[:,:3,:3],vn[:,:,None])[:,:,0]; l=np.linalg.norm(n,axis=1); n[l<1e-15]=(0,0,1); n/=np.linalg.norm(n,axis=1)[:,None]; me.normals_split_custom_set_from_vertices(n.tolist())
