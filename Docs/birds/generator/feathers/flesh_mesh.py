# blender -b --factory-startup --python-exit-code 1 -P flesh_mesh.py : three torn pieces of meat, 10 cm long at size 1 (the effect scales them), textured from the raw cut of the game's MeatLeg_01
import bpy,bmesh,os,random,math
from mathutils import Vector,noise
O=os.path.dirname(os.path.abspath(__file__))+'/out/'
CUT=(.575,.03,.37,.27); BONE=(.045,.90,.10,.08)      # u, v from the top, width, height: the red cut and the pale bone end
def lump(half,seed,rough,sub,twist=0):
    bm=bmesh.new(); bmesh.ops.create_icosphere(bm,subdivisions=sub,radius=1); s=Vector((seed*7.3,seed*3.1,seed*1.7))
    for v in bm.verts:
        d=v.co.normalized(); n=noise.noise(d*1.3+s)*.55+noise.noise(d*3.1+s)*rough; p=d*(1+n); p.x+=.35*noise.noise(d*.9+s*2); a=twist*p.y; c,q=math.cos(a),math.sin(a)
        p=Vector((p.x*half[0],p.y*half[1],p.z*half[2])); v.co=Vector((p.x*c-p.z*q,p.y,p.x*q+p.z*c))
    return bm
def add(me,V,F,U,cell,bm):
    k=len(V); bm.verts.ensure_lookup_table(); bm.normal_update(); lo=Vector([min(v.co[i] for v in bm.verts) for i in range(3)]); hi=Vector([max(v.co[i] for v in bm.verts) for i in range(3)]); L=max(hi-lo)
    V+=[v.co.copy() for v in bm.verts]
    for f in bm.faces:
        n=f.normal; ax=max(range(3),key=lambda i:abs(n[i])); a,b=[(1,2),(0,1),(0,1)][ax] if ax!=1 else (0,2); F.append([k+v.index for v in f.verts])
        for v in f.verts: q=(v.co-lo)/L; U.append((cell[0]+cell[2]*q[a],1-(cell[1]+cell[3]*q[b])))
def stick(r,y0,y1,x,seed):
    bm=bmesh.new(); R=[]; rnd=random.Random(seed); N=5; ends=[y0,(y0+y1)/2,y1]
    for i,y in enumerate(ends): R.append([bm.verts.new((x+math.cos(2*math.pi*j/N)*r*(1,.8,.95)[i],y+(rnd.uniform(-1,.6)*r*1.6 if i==2 else 0),math.sin(2*math.pi*j/N)*r*(1,.8,.95)[i])) for j in range(N)])
    for i in range(2):
        for j in range(N): a,b,c,d=R[i][j],R[i][(j+1)%N],R[i+1][(j+1)%N],R[i+1][j]; bm.faces.new((a,d,c)); bm.faces.new((a,c,b))
    for r_,s in ((R[0],1),(R[2],-1)):
        for j in range(1,N-1): bm.faces.new((r_[0],r_[j],r_[j+1]) if s>0 else (r_[0],r_[j+1],r_[j]))
    return bm
SH=dict(A=((.036,.045,.028),1,.35,0),B=((.016,.052,.009),4,.5,1.1),C=((.026,.030,.022),9,.4,0))
for k,(half,seed,rough,tw) in SH.items():
    bpy.ops.wm.read_factory_settings(use_empty=True); mt=bpy.data.materials.new('GZ_Flesh'); obs=[]
    for lod,sub in ((0,3 if k!='C' else 2),(1,2 if k=='B' else 1)):
        V,F,U=[],[],[]; me=bpy.data.meshes.new('m'); add(me,V,F,U,CUT,lump(half,seed,rough,sub,tw))
        if k=='C': add(me,V,F,U,BONE,stick(.0055,-.02,.062,.004,3))
        me.from_pydata(V,[],F); q=me.uv_layers.new(name='UVMap'); [setattr(q.data[i],'uv',u) for i,u in enumerate(U)]; me.materials.append(mt); me.shade_smooth(); o=bpy.data.objects.new(f'GZ_Flesh_{k}_LOD{lod}',me); bpy.context.scene.collection.objects.link(o)
        if lod==0 and k!='C': d=o.modifiers.new('d','DECIMATE'); d.ratio=.3; bpy.context.view_layer.objects.active=o; o.select_set(True); bpy.ops.object.modifier_apply(modifier='d'); o.select_set(False)
        bm=bmesh.new(); bm.from_mesh(o.data); bmesh.ops.triangulate(bm,faces=bm.faces); vol=bm.calc_volume(signed=True); bm.to_mesh(o.data); assert vol>0,(k,lod,vol); obs.append(o); print('TRIS',o.name,len(o.data.polygons),'open edges',sum(1 for e in bm.edges if not e.is_manifold))
    for o in obs: o.select_set(True)
    bpy.context.view_layer.objects.active=obs[0]; bpy.ops.export_scene.fbx(filepath=f'{O}GZ_Flesh_{k}.fbx',use_selection=True,object_types={'MESH'},use_mesh_modifiers=False,mesh_smooth_type='FACE',use_tspace=False,bake_anim=False,path_mode='STRIP')
