"""stand_uv.py -- <bird>: unrolls the flank without much stretching and lays it into the texture"""
import bpy,sys,os,numpy as np
H=os.path.dirname(os.path.abspath(__file__)); os.chdir(H+'/..'); b=sys.argv[sys.argv.index('--')+1]; z=np.load(f'free/{b}_stand/half.npz'); V,F=z['V'],z['F']
bpy.ops.wm.read_factory_settings(use_empty=True); me=bpy.data.meshes.new('h'); me.from_pydata((V*10).tolist(),[],F.tolist()); me.update(); o=bpy.data.objects.new('h',me); bpy.context.scene.collection.objects.link(o); bpy.context.view_layer.objects.active=o; o.select_set(True); me.uv_layers.new(name='UVMap')
bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT')
try: bpy.ops.uv.unwrap(method='MINIMUM_STRETCH',iterations=60,fill_holes=False,margin=0)
except TypeError: bpy.ops.uv.unwrap(method='ANGLE_BASED',margin=0)
bpy.ops.object.mode_set(mode='OBJECT'); u=np.empty(len(me.loops)*2); me.uv_layers[0].data.foreach_get('uv',u); u=u.reshape(-1,2); li=np.empty(len(me.loops),int); me.loops.foreach_get('vertex_index',li); U=np.zeros((len(V),2)); U[li]=u
# upright like the picture, forward to the right, then as large as it fits: width 1, height up to .86
A=np.c_[U,np.ones(len(U))]; f=np.linalg.lstsq(np.c_[V[:,1:],np.ones(len(V))],U,rcond=None)[0][:2]; # d(uv)/d(forward,up)
a=np.arctan2(f[0,1],f[0,0]); c,s=np.cos(-a),np.sin(-a); U=U@np.array([[c,s],[-s,c]]); f=np.linalg.lstsq(np.c_[V[:,1:],np.ones(len(V))],U,rcond=None)[0]
if f[1,1]<0: U[:,1]*=-1
best=None
for t in np.radians(np.arange(-40,41,2)):
    q=U@np.array([[np.cos(t),np.sin(t)],[-np.sin(t),np.cos(t)]]); w,h=np.ptp(q,axis=0); k=min(.992/w,.86/h)
    if best is None or k>best[0]: best=(k,q)
k,q=best; q=(q-q.min(0))*k+.004; print('UV',b,'size',np.ptp(q,axis=0).round(3),'scale',round(k,3)); np.savez(f'free/{b}_stand/half_uv.npz',P2=z['P2'],F=F,U=q,top=q[:,1].max()+.006)
