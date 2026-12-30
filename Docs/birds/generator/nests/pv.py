import bpy,sys,math,os
from mathutils import Vector
v=sys.argv[-1]; W=os.environ['GZ_BIRDS']+'/nest/out/'
bpy.ops.wm.open_mainfile(filepath=W+f'GZ_SwallowNest_{v}.blend'); sc=bpy.context.scene
for o in sc.objects: o.hide_render=o.name not in (f'GZ_SwallowNest_{v}_LOD0','wall')
m=bpy.data.materials.new('p'); m.use_nodes=True; t=m.node_tree; b=next(n for n in t.nodes if n.type=='BSDF_PRINCIPLED'); L=t.links.new
i=t.nodes.new('ShaderNodeTexImage'); i.image=bpy.data.images.load(W+f'GZ_SwallowNest_{v}_BCR.tif'); i.image.alpha_mode='CHANNEL_PACKED'; L(i.outputs[0],b.inputs['Base Color']); b.inputs['Roughness'].default_value=.9
n=t.nodes.new('ShaderNodeTexImage'); n.image=bpy.data.images.load(W+f'GZ_SwallowNest_{v}_NMO.tif'); n.image.alpha_mode='CHANNEL_PACKED'; n.image.colorspace_settings.name='Non-Color'
s=t.nodes.new('ShaderNodeSeparateColor'); L(n.outputs[0],s.inputs[0]); c=t.nodes.new('ShaderNodeCombineColor'); L(s.outputs[0],c.inputs[0]); iv=t.nodes.new('ShaderNodeMath'); iv.operation='SUBTRACT'; iv.inputs[0].default_value=1; L(s.outputs[1],iv.inputs[1]); L(iv.outputs[0],c.inputs[1]); c.inputs[2].default_value=1
nm=t.nodes.new('ShaderNodeNormalMap'); L(c.outputs[0],nm.inputs[1]); L(nm.outputs[0],b.inputs['Normal'])
o=bpy.data.objects[f'GZ_SwallowNest_{v}_LOD0']; o.data.materials.clear(); o.data.materials.append(m)
w=bpy.data.materials.new('w'); w.diffuse_color=(.4,.33,.24,1); w.use_nodes=True; next(n for n in w.node_tree.nodes if n.type=='BSDF_PRINCIPLED').inputs['Base Color'].default_value=(.42,.34,.24,1); bpy.data.objects['wall'].data.materials.append(w)
l=bpy.data.lights.new('s','SUN'); l.energy=3; l.angle=.05; lo=bpy.data.objects.new('s',l); lo.rotation_euler=(math.radians(-55),math.radians(25),0); sc.collection.objects.link(lo)
wd=bpy.data.worlds.new('w'); sc.world=wd; wd.use_nodes=True; next(n for n in wd.node_tree.nodes if n.type=='BACKGROUND').inputs[0].default_value=(.5,.6,.75,1)
cam=bpy.data.cameras.new('c'); co=bpy.data.objects.new('c',cam); sc.collection.objects.link(co); sc.camera=co; cam.lens=40; cam.clip_start=.01
sc.render.engine='CYCLES'; sc.cycles.samples=24; sc.render.threads_mode='FIXED'; sc.render.threads=8; sc.render.resolution_x=760; sc.render.resolution_y=640; sc.view_settings.view_transform='Standard'
for k,p in enumerate([(.14,.36,-.16),(-.2,.3,.16),(.0,.17,-.07)]):
    co.location=p; co.rotation_euler=(Vector((0,.04,-.045))-Vector(p)).to_track_quat('-Z','Y').to_euler(); sc.render.filepath=W+f'pv_{v}{k}.png'; bpy.ops.render.render(write_still=True)
