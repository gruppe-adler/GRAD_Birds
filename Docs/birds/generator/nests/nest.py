# blender -b --factory-startup --python-exit-code 1 -P nest/nest.py -- <A|B>     barn swallow's nest: pellets of mud in rings, straw; baked onto a light model
# Blender axes: wall = plane y 0, the nest stands out towards +y, z up, origin = middle of the rim on the wall
import bpy,sys,math,random,os,numpy as np
from mathutils import Vector,Matrix,noise
V=sys.argv[-1]; W=os.environ['GZ_BIRDS']+'/nest'; A=os.environ['GZ_ADDON']+'/'
random.seed({'A':5,'B':23}[V]); NAME=f'GZ_SwallowNest_{V}'; N=1024
RX,RY,H={'A':(.086,.096,.092),'B':(.094,.088,.112)}[V]; T=.013       # half width, depth, height, thickness of the wall
OFF=Vector((random.random()*50,random.random()*50,3))
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene
def outer(th,d):            # th 0..pi along the wall round the front, d 0 rim .. 1 lowest point
    k=(1-d**2.15)**.5 if d<1 else 0; b=1+.13*noise.noise(Vector((math.cos(th)*1.4,math.sin(th)*1.4,d*2))+OFF)
    k*=1+.05*math.sin(min(d/.35,1)*math.pi)                                   # slightly narrower at the rim
    rim=.016*noise.noise(Vector((math.cos(th)*2.6,math.sin(th)*2.6,9))+OFF)-.006*math.sin(th)
    return Vector((math.cos(th)*RX*k*b,math.sin(th)*RY*k*b,rim*(1-d)-d*H))
def inner(th,d):
    dd=d*.72; k=(1-(d**2.2))**.5 if d<1 else 0; o=outer(th,0); s=1-T/RX
    return Vector((o.x*s*k,o.y*s*k,o.z-.001-dd*H))
def nrm(f,th,d,s=1):
    e=.01; a=f(min(th+e,math.pi),d)-f(max(th-e,0),d); b=f(th,min(d+e,.999))-f(th,max(d-e,0)); n=a.cross(b); n.normalize(); p=f(th,d)
    if n.dot(Vector((p.x,p.y,p.z+H*.4)))*s<0: n=-n
    return n
# ---- pellets
import bmesh
hv=[];hf=[];hc=[];hu=[]
bm=bmesh.new(); bmesh.ops.create_icosphere(bm,subdivisions=3,radius=1); IV=[v.co.copy() for v in bm.verts]; IF=[[v.index for v in f.verts] for f in bm.faces]; bm.free()
def pellet(p,n,t,size,kind):
    b=n.cross(t).normalized(); t=b.cross(n).normalized(); sx,sy,sz=size; o=Vector((random.random()*99,random.random()*99,random.random()*99)); r=random.random(); base=len(hv); uo=(random.random(),random.random())
    for q in IV:
        w=1+.34*noise.noise(q*1.3+o)+.17*noise.noise(q*3.2+o)+.09*noise.noise(q*7+o); x=q*w
        c=p+t*(x.x*sx)+b*(x.y*sy)+n*(x.z*sz); hv.append(c); hc.append((r,kind,.5+.5*noise.noise(c*70+OFF),1)); hu.append((uo[0]+(q.x*sx+q.z*sz*.5)*1.6,uo[1]+(q.y*sy+q.z*sz*.5)*1.6))
    for f in IF: hf.append([base+i for i in f])
def rings(f,step,size,s,kind,d0=0,d1=.999):
    d=d0; k=0
    while d<d1:
        L=sum((f(math.pi*(i+1)/24,d)-f(math.pi*i/24,d)).length for i in range(24)); n=max(2,int(L/(size*1.5)))
        for i in range(n):
            th=math.pi*min(max((i+.5*(k%2)+random.uniform(-.5,.5)+.25)/n,0),1); dd=min(max(d+random.uniform(-.04,.04),0),.997)
            nn=nrm(f,th,dd,s); e=.02; t=f(min(th+e,math.pi),dd)-f(max(th-e,0),dd); z=size*random.choice([.7,.85,1,1,1.15,1.4])*random.uniform(.9,1.1)
            pellet(f(th,dd)-nn*z*.32,nn,(t.normalized()+Vector((random.uniform(-.6,.6),random.uniform(-.6,.6),random.uniform(-.6,.6)))).normalized(),(z*1.0,z*.74,z*.72),kind)
        a=f(math.pi/2,d); g=d
        while g<1 and (f(math.pi/2,g)-a).length<step: g+=.004
        d=g; k+=1
rings(outer,.0056,.0058,1,0.); rings(inner,.0085,.0072,-1,.5,.02)
BITS=[]
for i in range(46):
    th=random.uniform(.05,.95)*math.pi; d=random.uniform(.03,.9); q=nrm(outer,th,d); t=(outer(min(th+.05,math.pi),d)-outer(max(th-.05,0),d)).normalized(); g=q.cross(t); w=random.uniform(-.9,.9); u=(t*math.cos(w)+g*math.sin(w)).normalized(); BITS.append((outer(th,d)+q*.0024,u,q,random.uniform(.006,.017)))
for i in range(64):                                                               # the rim itself
    th=math.pi*(i+random.random())/64; o=outer(th,0).lerp(inner(th,0),random.uniform(.2,.8)); pellet(o-Vector((0,0,.0022)),Vector((0,0,1)),Vector((-math.sin(th),math.cos(th),0)),(.0066*random.uniform(.8,1.2),.0052,.0046*random.uniform(.7,1.3)),0.)
def mesh(name,v,f):
    m=bpy.data.meshes.new(name); m.from_pydata(v,[],f); o=bpy.data.objects.new(name,m); sc.collection.objects.link(o); m.shade_smooth(); return o
hi=mesh('high',hv,hf); ca=hi.data.color_attributes.new('c','FLOAT_COLOR','POINT'); ca.data.foreach_set('color',np.array(hc,dtype=np.float32).ravel())
ul=hi.data.uv_layers.new(name='uv'); vi=np.zeros(len(hi.data.loops),int); hi.data.loops.foreach_get('vertex_index',vi); ul.data.foreach_set('uv',np.array(hu,dtype=np.float32)[vi].ravel())
# ---- light model: half discs in the texture (outer: middle at .5 .50 radius .49 | inner: middle at .30 .28 radius .27), straw in the strip x .62..1, y .02..
def arc(f,n=60):
    s=[0]
    for i in range(n): s.append(s[-1]+(f(math.pi/2,1-(i+1)/n)-f(math.pi/2,1-i/n)).length)
    return [x/s[-1] for x in s]
AO,AI=arc(outer),arc(inner)
def rad(t,d): x=(1-d)*60; i=min(int(x),59); return t[i]+(t[i+1]-t[i])*(x-i)
STR=[]
for i in range({'A':17,'B':13}[V]):
    th=random.uniform(.12,.88)*math.pi; d=random.choice([0,0,0,0,.02,.15,.3,.5,.7]); p=outer(th,d)-nrm(outer,th,d)*.004; n=nrm(outer,th,d); t=(outer(min(th+.05,math.pi),d)-outer(max(th-.05,0),d)).normalized()*random.choice([-1,1])
    L=random.uniform(.03,.085); v=(t*random.uniform(.5,1)+n*random.uniform(.12,.55)+Vector((0,0,random.uniform(-.5,.12)))).normalized(); sag=random.uniform(.1,.5); STR.append([p-v*.012+v*L*q-Vector((0,0,sag*L*q*q)) for q in np.linspace(0,1,5)])
def light(na,no,ni,straws,sides,segs):
    v=[];f=[];uv=[]
    def grid(fn,rows,uvf,flip):
        idx=[]
        for r in rows:
            row=[]
            for i in range(na+1):
                th=math.pi*i/na; v.append(fn(th,r)); uv.append(uvf(th,r)); row.append(len(v)-1)
            idx.append(row)
        for a,b in zip(idx,idx[1:]):
            for i in range(na):
                q=[a[i],a[i+1],b[i+1],b[i]]; q=q[::-1] if flip else q
                f.append((q[0],q[1],q[2])); f.append((q[0],q[2],q[3]))
        return idx
    ov=lambda th,d:(.5+math.cos(th)*rad(AO,d)*.465,.505+math.sin(th)*rad(AO,d)*.465)
    iv=lambda th,d:(.29+math.cos(th)*rad(AI,d)*.27,.485-math.sin(th)*rad(AI,d)*.27)
    a=grid(outer,[ (i/no)**1.0 if i<no else 1 for i in range(no+1)],ov,True); b=grid(lambda t,d:inner(t,d),[i/ni for i in range(ni+1)],iv,False)
    # rim: outer edge to inner edge, uses the band just outside the outer half disc
    s=len(v)
    for i in range(na+1):
        th=math.pi*i/na; v.append(outer(th,0)); uv.append((.5+math.cos(th)*.465,.505+math.sin(th)*.465))
    for i in range(na+1):
        th=math.pi*i/na; v.append(inner(th,0)); uv.append((.5+math.cos(th)*.494,.505+math.sin(th)*.494))
    for i in range(na): f.append((s+i,s+i+1,s+na+1+i+1)); f.append((s+i,s+na+1+i+1,s+na+1+i))
    body=len(f)
    for k,c in enumerate(STR[:straws]):
        c=[c[round(j*4/segs)] for j in range(segs+1)]; x0=.60+.022*k; base=len(v)
        for j,p in enumerate(c):
            t=(c[min(j+1,segs)]-c[max(j-1,0)]).normalized(); a1=t.cross(Vector((.3,.2,1))).normalized(); a2=t.cross(a1); r=.00075*(1-.45*j/segs)
            for q in range(sides+1): w=2*math.pi*q/sides; v.append(p+a1*math.cos(w)*r+a2*math.sin(w)*r); uv.append((x0+.018*q/sides,.03+.40*j/segs))
        for j in range(segs):
            for q in range(sides): i=base+j*(sides+1)+q; f+= [(i,i+1,i+sides+2),(i,i+sides+2,i+sides+1)]
    return v,f,uv,body
def make(name,*a):
    v,f,uv,body=light(*a)
    keep=[t for t in f if (v[t[1]]-v[t[0]]).cross(v[t[2]]-v[t[0]]).length>1e-9]
    o=mesh(name,v,keep); l=o.data.uv_layers.new(name='UVMap'); x=np.zeros(len(o.data.loops),int); o.data.loops.foreach_get('vertex_index',x); l.data.foreach_set('uv',np.array(uv,dtype=np.float32)[x].ravel()); return o
L=[make(f'{NAME}_LOD{i}',*p) for i,p in enumerate([(26,11,5,99,3,4),(14,6,3,9,3,2),(8,3,2,0,3,1),(5,2,1,0,3,1)])]
low=L[0]
# smooth normals across the seam vertices come from positions
def weld(o):
    m=o.data; m.calc_loop_triangles(); acc={}
    for p in m.polygons:
        for i in p.vertices: k=tuple(round(c,5) for c in m.vertices[i].co); acc[k]=acc.get(k,Vector())+p.normal*p.area
    m.normals_split_custom_set_from_vertices([acc[tuple(round(c,5) for c in w.co)].normalized() for w in m.vertices])
for o in L: weld(o); print('TRIS',o.name,len(o.data.polygons))
# facing check: outer triangles must look away from the inside
bad=sum(1 for p in low.data.polygons[:400] if p.normal.dot(Vector((p.center.x,p.center.y,p.center.z+H*.4)))<0); print('OUTER INWARDS',bad)
# ---- materials
def img(path,nc=False):
    from_=os.path.join(A,path); i=bpy.data.images.load(from_); i.colorspace_settings.name='Non-Color' if nc else 'sRGB'; i.alpha_mode='CHANNEL_PACKED'; return i
def node(t,k,**p):
    n=t.nodes.new(k)
    for a,b in p.items(): setattr(n,a,b)
    return n
def mat(name,straw):
    m=bpy.data.materials.new(name); m.use_nodes=True; t=m.node_tree; t.nodes.clear(); out=node(t,'ShaderNodeOutputMaterial'); em=node(t,'ShaderNodeEmission'); bs=node(t,'ShaderNodeBsdfDiffuse'); uvn=node(t,'ShaderNodeUVMap'); lk=t.links.new
    a=node(t,'ShaderNodeTexImage',image=img('Assets/Tunnels/Cave/Textures/Cave_Mud_BCR.tif')); b=node(t,'ShaderNodeTexImage',image=img('Prefabs/Structures/AfghanHouses/_Layers/HouseLayer_ClayPlaster_BCR.tif'))
    for q in (a,b): lk(uvn.outputs[0],q.inputs[0])
    g=node(t,'ShaderNodeVectorMath',operation='MULTIPLY'); lk(a.outputs[0],g.inputs[0]); g.inputs[1].default_value=(2.15,2.0,1.75)
    mx=node(t,'ShaderNodeMix',data_type='RGBA'); lk(g.outputs[0],mx.inputs[6]); lk(b.outputs[0],mx.inputs[7])
    if straw: mx.inputs[0].default_value=1; end=mx.outputs[2]; h=node(t,'ShaderNodeVectorMath',operation='MULTIPLY'); lk(end,h.inputs[0]); h.inputs[1].default_value=(1.35,1.2,.85); end=h.outputs[0]
    else:
        at=node(t,'ShaderNodeVertexColor',layer_name='c'); sp=node(t,'ShaderNodeSeparateColor'); lk(at.outputs[0],sp.inputs[0])
        r=node(t,'ShaderNodeMapRange'); lk(sp.outputs[0],r.inputs[0]); r.inputs[3].default_value=.08; r.inputs[4].default_value=.62; lk(r.outputs[0],mx.inputs[0])
        r2=node(t,'ShaderNodeMapRange'); lk(sp.outputs[2],r2.inputs[0]); r2.inputs[3].default_value=.72; r2.inputs[4].default_value=1.12
        h=node(t,'ShaderNodeVectorMath',operation='SCALE'); lk(mx.outputs[2],h.inputs[0]); lk(r2.outputs[0],h.inputs[3]); end=h.outputs[0]
    lk(end,em.inputs[0]); lk(end,bs.inputs[0]); lk(em.outputs[0],out.inputs[0]); m['em']=em.name; m['bs']=bs.name; m['out']=out.name; return m
hm=mat('high_mud',False); hi.data.materials.append(hm)
sm=mat('high_straw',True)
# straw for the bake: the light model's own straws, turned into a separate object with a scan uv
sv,sf,suv,body=light(26,11,5,99,3,4); first=min(min(t) for t in sf[body:]); so=mesh('straw',[x for x in sv[first:]],[[i-first for i in t] for t in sf[body:]]); so.data.materials.append(sm)
l=so.data.uv_layers.new(name='uv'); x=np.zeros(len(so.data.loops),int); so.data.loops.foreach_get('vertex_index',x); q=np.array(suv[first:],dtype=np.float32); q[:,0]*=.6; q[:,1]*=.25; l.data.foreach_set('uv',q[x].ravel())
bv=[];bf=[]
for p,u,q,Lb in BITS:
    g=u.cross(q); r=.0007; k=len(bv)
    for e in (-Lb/2,Lb/2):
        for j in range(6): w_=j*math.pi/3; bv.append(p+u*e+q*(math.cos(w_)*r-abs(e)*.12)+g*math.sin(w_)*r)
    for j in range(6): bf.append((k+j,k+(j+1)%6,k+6+(j+1)%6,k+6+j))
bo=mesh('bits',bv,bf); bo.data.materials.append(sm); lb=bo.data.uv_layers.new(name='uv'); lb.data.foreach_set('uv',np.random.rand(len(bo.data.loops)*2).astype(np.float32)*.2+.4)
wall=mesh('wall',[Vector((-1,-.0005,-1)),Vector((1,-.0005,-1)),Vector((1,-.0005,.055)),Vector((-1,-.0005,.055))],[(0,1,2,3)])
bm_=bpy.data.materials.new('b'); bm_.use_nodes=True; tn=node(bm_.node_tree,'ShaderNodeTexImage'); low.data.materials.append(bm_)
sc.render.engine='CYCLES'; sc.cycles.device='CPU'; sc.render.threads_mode='FIXED'; sc.render.threads=10
bk=sc.render.bake; bk.use_selected_to_active=True; bk.cage_extrusion=.009; bk.max_ray_distance=.02; bk.margin=12; bk.use_clear=True
def bake(kind,samples,**k):
    im=bpy.data.images.new(kind+V,N,N,float_buffer=True,alpha=True); im.colorspace_settings.name='Non-Color'; tn.image=im; bm_.node_tree.nodes.active=tn; sc.cycles.samples=samples
    for o in sc.objects: o.select_set(False)
    hi.select_set(True); so.select_set(True); bo.select_set(True); low.select_set(True); bpy.context.view_layer.objects.active=low
    bpy.ops.object.bake(type=kind,**k); a=np.empty(N*N*4,np.float32); im.pixels.foreach_get(a); return a.reshape(N,N,4)
for o in L[1:]: o.hide_render=True
col=bake('EMIT',4)[...,:3]; nor=bake('NORMAL',4)[...,:3]; ao=bake('AO',48)[...,0]
np.savez(f'{W}/out/{NAME}.npz',col=col,nor=nor,ao=ao)
srgb=lambda c:np.where(c<=.0031308,c*12.92,1.055*np.clip(c,1e-6,None)**(1/2.4)-.055)
rough=np.clip(.93-.06*(col.mean(2)-.1),.8,1)
u8=lambda a:(np.clip(a,0,1)*255+.5).astype(np.uint8)[::-1]
np.savez(f'{W}/out/{NAME}_px.npz',bcr=u8(np.dstack([srgb(col*(.55+.45*ao[...,None])),rough])),nmo=u8(np.dstack([nor[...,0],1-nor[...,1],np.zeros((N,N)),np.clip(ao,.05,1)])))
print('MEAN',srgb(col).mean((0,1)),'AO',ao.mean())
low.data.materials.clear(); bpy.data.materials.remove(bm_); fm=bpy.data.materials.new('GZ_SwallowNest_'+V)
for o in L: o.data.materials.append(fm)
for o in sc.objects: o.select_set(o in L); o.hide_render=False
bpy.context.view_layer.objects.active=low
bpy.ops.export_scene.fbx(filepath=f'{W}/out/{NAME}.fbx',use_selection=True,object_types={'MESH'},use_mesh_modifiers=False,mesh_smooth_type='FACE',use_tspace=False,bake_anim=False,path_mode='STRIP')
bpy.ops.wm.save_as_mainfile(filepath=f'{W}/out/{NAME}.blend')
