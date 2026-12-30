# blender -b --factory-startup --python-exit-code 1 -P mesh.py : three curved cards, 10 cm high, origin in the middle, one cell of the texture each
import bpy,sys,os,math
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from kinds import CELLS
O=os.path.dirname(os.path.abspath(__file__))+'/out/'
for j,(l,r,t,b) in enumerate(CELLS):
    bpy.ops.wm.read_factory_settings(use_empty=True); h=.1; w=h*(r-l)/(b-t); obs=[]; mt=bpy.data.materials.new('GZ_Feather')
    for lod,(nx,ny) in enumerate(((2,5),(1,2))):
        V=[];F=[];U=[]
        for iy in range(ny+1):
            for ix in range(nx+1):
                u,v=ix/nx,iy/ny; x=(u-.5)*w; y=(v-.5)*h; bow=(.10,.12,.20)[j]*h; z=bow*(1-(2*v-1)**2)*1.0-bow*.5-(.28,.24,.22)[j]*w*abs(2*u-1)**1.5*.5; V.append((x,y,z)); U.append((l+(r-l)*u,1-(b-(b-t)*v)))
        for iy in range(ny):
            for ix in range(nx): a=iy*(nx+1)+ix; F+=[(a,a+1,a+nx+2),(a,a+nx+2,a+nx+1)]
        m=bpy.data.meshes.new('m'); m.from_pydata(V,[],F); q=m.uv_layers.new(name='UVMap'); [setattr(q.data[i],'uv',U[lp.vertex_index]) for i,lp in enumerate(m.loops)]; m.materials.append(mt); m.shade_smooth(); o=bpy.data.objects.new(f'GZ_Feather_{"ABC"[j]}_LOD{lod}',m); bpy.context.scene.collection.objects.link(o); obs.append(o); print('TRIS',o.name,len(F))
    for o in obs: o.select_set(True)
    bpy.context.view_layer.objects.active=obs[0]; bpy.ops.export_scene.fbx(filepath=f'{O}GZ_Feather_{"ABC"[j]}.fbx',use_selection=True,object_types={'MESH'},use_mesh_modifiers=False,mesh_smooth_type='FACE',use_tspace=False,bake_anim=False,path_mode='STRIP')
