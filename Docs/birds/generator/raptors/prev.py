import bpy,sys,math,os
from mathutils import Vector,Euler,Matrix
import numpy as np
n=sys.argv[sys.argv.index('--')+1]; H=os.path.dirname(os.path.abspath(__file__)); N='GZ_Bird_'+n.capitalize()
bpy.ops.wm.open_mainfile(filepath=f'{H}/out/{N}.blend'); lod=[o for o in bpy.data.objects if o.name.startswith(N+'_LOD')]
for o in lod: o.hide_render=not o.name.endswith('LOD0')
o=[x for x in lod if x.name.endswith('LOD0')][0]; m=bpy.data.materials[N]; m.use_nodes=True; t=m.node_tree; b=next(x for x in t.nodes if x.type=='BSDF_PRINCIPLED'); i=t.nodes.new('ShaderNodeTexImage'); i.image=bpy.data.images.load(f'{H}/dl_{n}/'+('Color_tone.png' if os.path.exists(f'{H}/dl_{n}/Color_tone.png') else 'Color.png')+''); t.links.new(i.outputs[0],b.inputs['Base Color']); b.inputs['Roughness'].default_value=.7
S=bpy.context.scene; S.world=bpy.data.worlds.new('w'); S.world.use_nodes=True; S.world.node_tree.nodes['Background'].inputs[0].default_value=(.8,.85,.95,1)
su=bpy.data.objects.new('s',bpy.data.lights.new('s','SUN')); su.data.energy=3; su.rotation_euler=(.6,.4,0); S.collection.objects.link(su); cam=bpy.data.objects.new('c',bpy.data.cameras.new('c')); S.collection.objects.link(cam); S.camera=cam; cam.data.type='ORTHO'; cam.data.ortho_scale=1.6
S.render.engine='CYCLES'; S.cycles.samples=10; S.cycles.use_denoising=True; S.render.resolution_x=900; S.render.resolution_y=560; S.view_settings.view_transform='Standard'
arm=bpy.data.objects['Armature']; c=Vector((0,-.05,.23))
def shot(k,d):
    d=Vector(d).normalized(); cam.location=c+d*4; cam.rotation_euler=(-d).to_track_quat('-Z','Y').to_euler(); S.render.filepath=f'{H}/p_{n}_{k}.png'; bpy.ops.render.render(write_still=True)
shot('0top',(0,0,1)); shot('1front',(0.25,1,.12))
def turn(bone,axis,deg):
    p=arm.pose.bones[bone]; M=p.matrix.copy(); q=M.translation.copy(); p.matrix=Matrix.Translation(q)@Matrix.Rotation(math.radians(deg),4,axis)@Matrix.Translation(-q)@M; bpy.context.view_layer.update()
for s,k in (('L',1),('R',-1)): turn(s+'_arm','Y',35*k); turn(s+'_elb','Y',-20*k); turn(s+'_wrist','Y',-35*k)
shot('2up',(0.25,1,.12))
for s,k in (('L',1),('R',-1)): turn(s+'_elb','Z',-25*k); turn(s+'_wrist','Z',55*k)
shot('3fold',(0,0,1))
