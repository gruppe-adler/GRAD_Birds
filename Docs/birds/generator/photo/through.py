"""through.py <Name...>: share of the wing where the wrong side is seen from straight above / below, per LOD, at rest and with the wings raised"""
import bpy,sys,os,math,numpy as np; from mathutils import Matrix,Vector; from mathutils.bvhtree import BVHTree
H=os.path.dirname(os.path.abspath(__file__))
def turn(arm,bone,axis,deg): p=arm.pose.bones[bone]; M=p.matrix.copy(); q=M.translation.copy(); p.matrix=Matrix.Translation(q)@Matrix.Rotation(math.radians(deg),4,axis)@Matrix.Translation(-q)@M; bpy.context.view_layer.update()
for NAME in sys.argv[sys.argv.index('--')+1:]:
    bpy.ops.wm.open_mainfile(filepath=f'{H}/out/GZ_Bird_{NAME}.blend'); arm=bpy.data.objects['Armature']; res=[]
    for pose in (0,1):
        if pose:
            for s,k in (('L',1),('R',-1)): turn(arm,s+'_arm','Y',30*k); turn(arm,s+'_elb','Y',-12*k); turn(arm,s+'_wrist','Y',-25*k)
        dg=bpy.context.evaluated_depsgraph_get()
        for l in range(5):
            o=bpy.data.objects[f'GZ_Bird_{NAME}_LOD{l}']; me=o.evaluated_get(dg).to_mesh(); V=[v.co.copy() for v in me.vertices]; F=[tuple(p.vertices) for p in me.polygons]; uv=me.uv_layers[0].data; mu=[np.mean([tuple(uv[i].uv) for i in p.loop_indices],0) for p in me.polygons]; T=BVHTree.FromPolygons(V,F); X=np.array([tuple(v) for v in V]); a,b=X.min(0),X.max(0); bad=n=0
            for x in np.linspace(a[0],b[0],90):
                for y in np.linspace(a[1],b[1],70):
                    for sd in (1,-1):
                        h=T.ray_cast(Vector((x,y,sd*3)),Vector((0,0,-sd)))
                        if h[0] is None: continue
                        u,v=mu[h[2]]
                        if v>.73: continue
                        n+=1; bad+=(u>.5)==(sd>0)
            res.append(f'{100*bad/n:.1f}')
    print('THROUGH',NAME,'rest LOD0-4:',res[:5],'raised:',res[5:])
