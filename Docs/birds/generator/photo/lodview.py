"""lodview.py <bird> <Name>: the five LODs side by side with raised wings"""
import bpy,sys,os,math; from mathutils import Matrix,Vector
H=os.path.dirname(os.path.abspath(__file__)); os.chdir(H+'/..'); bird,NAME=sys.argv[sys.argv.index('--')+1:]
bpy.ops.wm.open_mainfile(filepath=f'{H}/out/GZ_Bird_{NAME}.blend'); S=bpy.context.scene; arm=bpy.data.objects['Armature']; m=sorted([o for o in bpy.data.objects if o.type=='MESH'],key=lambda o:o.name); mat=m[0].data.materials[0]; mat.use_nodes=True; t=mat.node_tree; b=next(q for q in t.nodes if q.type=='BSDF_PRINCIPLED'); i=t.nodes.new('ShaderNodeTexImage'); i.image=bpy.data.images.load(os.path.abspath(f'free/{bird}_photo/Color.png')); t.links.new(i.outputs[0],b.inputs['Base Color'])
S.world=bpy.data.worlds.new('w'); S.world.use_nodes=True; S.world.node_tree.nodes['Background'].inputs[0].default_value=(.9,.95,1,1)
def turn(bone,axis,deg): p=arm.pose.bones[bone]; M=p.matrix.copy(); q=M.translation.copy(); p.matrix=Matrix.Translation(q)@Matrix.Rotation(math.radians(deg),4,axis)@Matrix.Translation(-q)@M; bpy.context.view_layer.update()
for s,k in (('L',1),('R',-1)): turn(s+'_arm','Y',30*k); turn(s+'_elb','Y',-12*k); turn(s+'_wrist','Y',-25*k)
w=max(o.dimensions.x for o in m)*1.02; dg=bpy.context.evaluated_depsgraph_get()
for k,o in enumerate(m): me=bpy.data.meshes.new_from_object(o.evaluated_get(dg)); q=bpy.data.objects.new('v',me); q.location=(k*w,0,0); S.collection.objects.link(q); o.hide_render=True
cam=bpy.data.objects.new('c',bpy.data.cameras.new('c')); S.collection.objects.link(cam); S.camera=cam; cam.data.type='ORTHO'; cam.data.ortho_scale=5*w; S.render.engine='CYCLES'; S.cycles.samples=4; S.cycles.use_denoising=True; S.render.resolution_x=1500; S.render.resolution_y=230; S.view_settings.view_transform='Standard'
d=Vector((0,.35,1)).normalized(); cam.location=Vector((2*w,-.05*w,.15))+d*6; cam.rotation_euler=(-d).to_track_quat('-Z','Y').to_euler(); S.render.filepath=os.path.abspath(f'shots/lod_{bird}.png'); bpy.ops.render.render(write_still=True)
