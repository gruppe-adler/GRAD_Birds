# blender: gdump.py in.blend outdir : all meshes joined and welded -> mesh.npz (V,F,U,piece), textures by their role
import bpy,sys,bmesh,os,numpy as np
a=sys.argv[sys.argv.index('--')+1:]; bpy.ops.wm.open_mainfile(filepath=a[0]); D=a[1]
b=bmesh.new()
for o in [x for x in bpy.data.objects if x.type=='MESH']:
    me=o.data; uv=me.uv_layers.active
    if uv.name!='UVMap': uv.name='UVMap'
    t=me.copy(); t.transform(o.matrix_world); b.from_mesh(t)
bmesh.ops.triangulate(b,faces=b.faces); s=max(v.co.length for v in b.verts); n0=len(b.verts); bmesh.ops.remove_doubles(b,verts=b.verts,dist=1e-5*s)
b.verts.index_update(); b.verts.ensure_lookup_table(); piece=np.full(len(b.verts),-1); k=0
for v in b.verts:
    if piece[v.index]>=0: continue
    st=[v]; piece[v.index]=k
    while st:
        q=st.pop()
        for e in q.link_edges:
            w=e.other_vert(q)
            if piece[w.index]<0: piece[w.index]=k; st.append(w)
    k+=1
me=bpy.data.meshes.new('m'); b.to_mesh(me); V=np.empty(len(me.vertices)*3); me.vertices.foreach_get('co',V); F=np.empty(len(me.polygons)*3,int); me.polygons.foreach_get('vertices',F); U=np.empty(len(me.loops)*2); me.uv_layers[0].data.foreach_get('uv',U)
V=V.reshape(-1,3); np.savez(D+'/mesh.npz',V=V,F=F.reshape(-1,3),U=U.reshape(-1,3,2),piece=piece); c=np.bincount(piece); o=np.argsort(-c)[:14]
print('DUMP',D[-8:],n0,'->',len(V),'faces',len(F)//3,'pieces',k); [print('   piece',i,c[i],V[piece==i].min(0).round(3),V[piece==i].max(0).round(3)) for i in o]
mat=next(m for m in bpy.data.materials if m.node_tree and any(n.type=='TEX_IMAGE' for n in m.node_tree.nodes)); P=next((n for n in mat.node_tree.nodes if n.type=='BSDF_PRINCIPLED'),None)
def src(s,depth=0):
    if not s.is_linked or depth>5: return None
    n=s.links[0].from_node
    if n.type=='TEX_IMAGE': return n.image
    for i in n.inputs:
        r=src(i,depth+1)
        if r: return r
for role,key in (('Color','Base Color'),('Normal','Normal'),('Rough','Roughness')):
    im=src(P.inputs[key]) if P else (next(n.image for n in mat.node_tree.nodes if n.type=='TEX_IMAGE') if role=='Color' else None); print('   ',role,im and (im.name,im.size[:],im.colorspace_settings.name))
    if im:
        im.colorspace_settings.name='sRGB' if role=='Color' else 'Non-Color'; im.filepath_raw=f'{D}/{role}.png'; im.file_format='PNG'; im.save()
