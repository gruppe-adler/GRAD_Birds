# blender -b --factory-startup --python-exit-code 1 -P bone/bone.py      a sheep's leg bone, long axis = y, origin in its middle; baked onto a light model
import bpy,math,random,numpy as np,os
from mathutils import Vector,noise
W=os.environ['GZ_BIRDS']+'/bone'; A=os.environ['GZ_ADDON']+'/'
random.seed(4); N=1024; NAME='GZ_Bone_Sheep'; bpy.ops.wm.read_factory_settings(use_empty=True); sc=bpy.context.scene
# shape: smooth union of balls and a bent shaft
S=[]                                        # (centre, radius)
def ax(t): return Vector((.004*math.sin(t*3.1),(t-.5)*.185,.007*math.sin(t*math.pi)))
for i in range(60):
    t=i/59; r=.0082+.0062*abs(2*t-1)**3.2; S.append((ax(t),r,.004))
for c,r in (((.0135,-.098,.002),.0125),((-.0125,-.097,.001),.0135),((0,-.092,.009),.0095),((.0,-.090,-.006),.010),((.017,.092,.004),.0135),((-.0115,.094,-.002),.0115),((-.019,.083,.004),.0075),((.004,.088,.010),.010),((.002,.09,-.005),.0115)): S.append((Vector(c),r,.006))
import bmesh
b_=bmesh.new()
for c,r,_ in S: bmesh.ops.create_icosphere(b_,subdivisions=4,radius=r,matrix=__import__('mathutils').Matrix.Translation(c))
me=bpy.data.meshes.new('high'); b_.to_mesh(me); hi=bpy.data.objects.new('high',me); sc.collection.objects.link(hi); bpy.context.view_layer.objects.active=hi; hi.select_set(True)
me.remesh_voxel_size=.0011; bpy.ops.object.voxel_remesh()
def mod(o,k,**p):
    m=o.modifiers.new('m',k); [setattr(m,x,y) for x,y in p.items()]; bpy.context.view_layer.objects.active=o; bpy.ops.object.modifier_apply(modifier='m')
mod(hi,'SMOOTH',factor=.5,iterations=14); base=hi.data.copy(); mod(hi,'SUBSURF',levels=1,render_levels=1); me=hi.data; n=len(me.vertices); Q=np.zeros(n*3); me.vertices.foreach_get('co',Q); Q=Q.reshape(-1,3); D=np.zeros(n*3); me.vertices.foreach_get('normal',D); D=D.reshape(-1,3); print('HIGH',n)
def rough(p):
    v=Vector(p); end=min(max((abs(v.y)-.06)/.03,0),1); g=noise.noise(Vector((v.x*220,v.y*28,v.z*220)))*.00022*(1-end*.6)+noise.noise(v*160)*.0005*(.35+end)+noise.noise(v*520)*.00016*(.3+end); pit=max(0,noise.noise(v*300+Vector((9,3,1)))-.38)*.0028*end; return g-pit
rr=np.array([rough(p) for p in Q]); Qh=Q+D*rr[:,None]; me.vertices.foreach_set('co',Qh.ravel()); me.update(); me.shade_smooth()
c=me.color_attributes.new('c','FLOAT_COLOR','POINT'); endc=np.clip((np.abs(Q[:,1])-.072)/.022,0,1); blot=np.array([.5+.5*noise.noise(Vector(p)*55+Vector((4,1,7))) for p in Q]); c.data.foreach_set('color',np.stack([endc,blot,np.clip(-rr*900,0,1),np.ones(n)],1).astype(np.float32).ravel())
# light models: the same surface on coarse grids
def light(name,tris):
    o=bpy.data.objects.new(name,base.copy()); sc.collection.objects.link(o)
    for q in sc.objects: q.select_set(q is o)
    o.data.calc_loop_triangles(); mod(o,'DECIMATE',ratio=tris/len(o.data.loop_triangles),use_collapse_triangulate=True); bpy.ops.object.shade_smooth(); return o
def uv(o):
    m=o.data; l=m.uv_layers.new(name='UVMap')
    for p in m.polygons:                                         # round the shaft, seam below; caps apart
        cap=abs(p.normal.y)>.72 and abs(p.center.y)>.08; an=[math.atan2(m.vertices[i].co.x,m.vertices[i].co.z+.004) for i in p.vertices]
        if max(an)-min(an)>math.pi: an=[q+2*math.pi if q<0 else q for q in an]
        for k,(li,i) in enumerate(zip(p.loop_indices,p.vertices)):
            c=m.vertices[i].co; l.data[li].uv=((.14+c.x*3.2,(.62 if c.y>0 else .86)+c.z*3.2) if cap else (.30+(an[k]+math.pi)/(2*math.pi)*.60,.03+(c.y+.112)/.224*.94))
L=[light(f'{NAME}_LOD{i}',q) for i,q in enumerate((900,260,70))]; low=L[0]
for o in L: uv(o); print('TRIS',o.name,len(o.data.polygons))
mt=bpy.data.materials.new('hi'); mt.use_nodes=True; t_=mt.node_tree; t_.nodes.clear(); nn=lambda k,**p:(lambda q:([setattr(q,a,b) for a,b in p.items()],q)[1])(t_.nodes.new(k)); lk=t_.links.new
im=bpy.data.images.load(A+'Assets/Tunnels/Cave/Textures/Cave_Chalk_BCR.tif'); im.alpha_mode='CHANNEL_PACKED'; co=nn('ShaderNodeTexCoord'); mp=nn('ShaderNodeMapping'); mp.inputs[3].default_value=(5,1.6,5); lk(co.outputs['Object'],mp.inputs[0]); tx=nn('ShaderNodeTexImage',image=im,projection='BOX',projection_blend=.3); lk(mp.outputs[0],tx.inputs[0]); bw=nn('ShaderNodeRGBToBW'); lk(tx.outputs[0],bw.inputs[0]); r=nn('ShaderNodeMapRange'); lk(bw.outputs[0],r.inputs[0]); r.inputs[1].default_value=.15; r.inputs[2].default_value=.65; r.inputs[3].default_value=.72; r.inputs[4].default_value=1.12
at=nn('ShaderNodeVertexColor',layer_name='c'); sp=nn('ShaderNodeSeparateColor'); lk(at.outputs[0],sp.inputs[0]); mu=nn('ShaderNodeMath',operation='MULTIPLY'); lk(sp.outputs[0],mu.inputs[0]); lk(sp.outputs[1],mu.inputs[1]); mx=nn('ShaderNodeMix',data_type='RGBA'); lk(mu.outputs[0],mx.inputs[0]); mx.inputs[6].default_value=(.56,.47,.34,1); mx.inputs[7].default_value=(.27,.12,.07,1)
m2=nn('ShaderNodeMix',data_type='RGBA'); lk(sp.outputs[2],m2.inputs[0]); lk(mx.outputs[2],m2.inputs[6]); m2.inputs[7].default_value=(.16,.11,.07,1); h=nn('ShaderNodeVectorMath',operation='SCALE'); lk(m2.outputs[2],h.inputs[0]); lk(r.outputs[0],h.inputs[3]); em=nn('ShaderNodeEmission'); lk(h.outputs[0],em.inputs[0]); ou=nn('ShaderNodeOutputMaterial'); lk(em.outputs[0],ou.inputs[0]); me.materials.clear(); me.materials.append(mt)
bm=bpy.data.materials.new('b'); bm.use_nodes=True; tn=bm.node_tree.nodes.new('ShaderNodeTexImage'); low.data.materials.append(bm); sc.render.engine='CYCLES'; sc.render.threads_mode='FIXED'; sc.render.threads=8; bk=sc.render.bake; bk.use_selected_to_active=True; bk.cage_extrusion=.004; bk.max_ray_distance=.012; bk.margin=16
for o in L[1:]: o.hide_render=True
def bake(k,s):
    i=bpy.data.images.new(k,N,N,float_buffer=True); i.colorspace_settings.name='Non-Color'; tn.image=i; bm.node_tree.nodes.active=tn; sc.cycles.samples=s
    for o in sc.objects: o.select_set(o in (hi,low))
    bpy.context.view_layer.objects.active=low; bpy.ops.object.bake(type=k); a=np.empty(N*N*4,np.float32); i.pixels.foreach_get(a); return a.reshape(N,N,4)
col=bake('EMIT',4)[...,:3]; nor=bake('NORMAL',4)[...,:3]; ao=bake('AO',48)[...,0]; srgb=lambda c:np.where(c<=.0031308,c*12.92,1.055*np.clip(c,1e-6,None)**(1/2.4)-.055); u8=lambda a:(np.clip(a,0,1)*255+.5).astype(np.uint8)[::-1]
np.savez(f'{W}/out/{NAME}_px.npz',bcr=u8(np.dstack([srgb(col),np.full((N,N),.62)+.2*(1-ao)])),nmo=u8(np.dstack([nor[...,0],1-nor[...,1],np.zeros((N,N)),np.clip(ao,.05,1)])))
low.data.materials.clear(); fm=bpy.data.materials.new(NAME)
for o in L: o.data.materials.append(fm); o.hide_render=False
for o in sc.objects: o.select_set(o in L)
bpy.context.view_layer.objects.active=low; bpy.ops.export_scene.fbx(filepath=f'{W}/out/{NAME}.fbx',use_selection=True,object_types={'MESH'},use_mesh_modifiers=False,mesh_smooth_type='FACE',use_tspace=False,bake_anim=False,path_mode='STRIP')
# preview of the light model
m=bpy.data.materials.new('p'); m.use_nodes=True; t=m.node_tree; b=next(x for x in t.nodes if x.type=='BSDF_PRINCIPLED'); i=bpy.data.images.new('pv',N,N); i.pixels.foreach_set(np.dstack([srgb(col),np.ones((N,N))]).astype(np.float32).ravel()); x=t.nodes.new('ShaderNodeTexImage'); x.image=i; t.links.new(x.outputs[0],b.inputs['Base Color']); b.inputs['Roughness'].default_value=.65; i2=bpy.data.images.new('pn',N,N,float_buffer=True); i2.colorspace_settings.name='Non-Color'; i2.pixels.foreach_set(np.dstack([nor,np.ones((N,N))]).astype(np.float32).ravel()); y=t.nodes.new('ShaderNodeTexImage'); y.image=i2; nm=t.nodes.new('ShaderNodeNormalMap'); t.links.new(y.outputs[0],nm.inputs[1]); t.links.new(nm.outputs[0],b.inputs['Normal']); low.data.materials.clear(); low.data.materials.append(m)
for o in sc.objects: o.hide_render=o is not low
l=bpy.data.lights.new('s','SUN'); l.energy=3; lo=bpy.data.objects.new('s',l); lo.rotation_euler=(.8,.4,.3); sc.collection.objects.link(lo); w=bpy.data.worlds.new('w'); sc.world=w; w.use_nodes=True; next(q for q in w.node_tree.nodes if q.type=='BACKGROUND').inputs[0].default_value=(.4,.5,.6,1)
cam=bpy.data.cameras.new('c'); ob=bpy.data.objects.new('c',cam); sc.collection.objects.link(ob); sc.camera=ob; cam.lens=50; cam.clip_start=.01; p=Vector((.28,-.12,.2)); ob.location=p; ob.rotation_euler=(-p).to_track_quat('-Z','Y').to_euler(); sc.cycles.samples=24; sc.render.resolution_x=1000; sc.render.resolution_y=560; sc.view_settings.view_transform='Standard'; sc.render.filepath=f'{W}/out/pv.png'; bpy.ops.render.render(write_still=True)
