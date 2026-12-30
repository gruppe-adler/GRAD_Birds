"""blender -b -P legs_out.py: the legs of all standing models (LOD1 and LOD2) -> free/legs/<Name>.npz"""
import bpy,os,glob,sys,numpy as np
H=os.path.dirname(os.path.abspath(__file__)); os.makedirs(H+'/../free/legs',exist_ok=True); D=[a for a in sys.argv[sys.argv.index('--')+1:]] if '--' in sys.argv else []
for f in sorted(glob.glob(H+'/out/*_Sit.fbx')):
    n=os.path.basename(f)[8:-8]
    if D and n not in D: continue
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=f); r={}
    for l in (1,2):
        o=next(q for q in bpy.data.objects if q.type=='MESH' and q.name.endswith(f'LOD{l}')); me=o.data; g=[x.name for x in o.vertex_groups]; P=np.array([o.matrix_world@v.co for v in me.vertices]); W=np.zeros((len(P),len(g)))
        for v in me.vertices:
            for w in v.groups: W[v.index,w.group]=w.weight
        L=[i for i,x in enumerate(g) if 'Leg' in x]; F=np.array([p.vertices[:] for p in me.polygons]); uv=np.empty(len(me.loops)*2); me.uv_layers[0].data.foreach_get('uv',uv); U=uv.reshape(-1,3,2); mi=np.array([p.material_index for p in me.polygons])
        k=(W[:,L].sum(1)>.45)[F].all(1); e,inv=np.unique(F[k],return_inverse=True); w=W[e][:,L]; r.update({f'P{l}':P[e],f'F{l}':inv.reshape(-1,3),f'U{l}':U[k],f'W{l}':w/w.sum(1,keepdims=True),f'M{l}':mi[k]})
    np.savez(H+f'/../free/legs/{n}.npz',bones=np.array([g[i] for i in L]),mats=np.array([m.name.split('.')[0] for m in me.materials]),**r); print('LEGS',n,len(r['F1']),len(r['F2']),r['P1'].min(0).round(3),r['P1'].max(0).round(3),[g[i] for i in L][:4])
