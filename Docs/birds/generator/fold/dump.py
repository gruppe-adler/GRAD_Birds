"""blender -b --factory-startup -P fold/dump.py -- <n of 4>: triangles and texture places of all models -> fold/<model>.npz (points in the order of joints/<model>.npz)"""
import bpy,sys,os,glob,numpy as np
W=os.environ['GZ_BIRDS']+'/'; part=int(sys.argv[-1])
for f in sorted(glob.glob(W+'raptor/out/GZ_Bird_*.fbx'))[part::4]:
    n=os.path.basename(f)[:-4]; bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=f)
    L=[o for o in bpy.data.objects if o.type=='MESH']
    if not L or not os.path.exists(W+f'joints/{n}.npz'): continue
    o=sorted(L,key=lambda o:o.name)[0]; me=o.data; me.calc_loop_triangles(); arm=next(q for q in bpy.data.objects if q.type=='ARMATURE'); SW=np.eye(4)[[0,2,1,3]]; bind=np.array([SW@np.array(arm.matrix_world@b.matrix_local)@SW for b in arm.data.bones]); bind[:,:3,:3]/=np.linalg.norm(bind[:,:3,:3],axis=1)[:,None]; V=np.array([np.array(o.matrix_world@v.co)[[0,2,1]] for v in me.vertices]); uv=me.uv_layers[0].data
    np.savez(W+f'fold/{n}.npz',V=V,bind=bind,names=np.array([b.name for b in arm.data.bones]),T=np.array([t.vertices[:] for t in me.loop_triangles]),U=np.array([[uv[l].uv[:] for l in t.loops] for t in me.loop_triangles]),M=np.array([t.material_index for t in me.loop_triangles]),N=[m.name for m in me.materials]); print('DUMP',n,o.name,len(me.vertices),len(np.load(W+f'joints/{n}.npz')['S']))
