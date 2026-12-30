"""land.py -- <Kind...>: landing model = body, head and legs of the standing bird + wings and tail of the flying one -> out/GZ_Bird_<Kind>_Land.fbx, joints/ and fold/ data for the solver.
Both FBX share the skeleton and its rest pose. The closed wing is taken off the body: tips behind the cut, thickness at the flank; the skin comes from stand_land.py"""
import bpy,sys,os,json,numpy as np
H=os.path.dirname(os.path.abspath(__file__)); sys.path[:0]=[H]; os.chdir(H+'/..'); import direct
from mathutils import Matrix
from stand_cfg import CFG; from land_cfg import WING,END
SW=direct.SW; KEY=dict(Vulture='vulture',Eagle='eagle',BeardedVulture='bearded',Chukar='chukar',Dove='dove',Sparrow='sparrow',Roller='roller',Swallow='swallow',KestrelMale='kestrelmale',Kestrel='kestrel')
def read(path):
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.fbx(filepath=path); arm=next(o for o in bpy.data.objects if o.type=='ARMATURE'); A=np.array(arm.matrix_world); L=[]
    bones=[(b.name,b.parent.name if b.parent else None,A@np.array(b.matrix_local)) for b in arm.data.bones]; names=[b[0] for b in bones]
    for o in sorted([o for o in bpy.data.objects if o.type=='MESH'],key=lambda o:o.name):
        me=o.data; me.calc_loop_triangles(); M=np.array(o.matrix_world); V=np.array([v.co for v in me.vertices])@M[:3,:3].T+M[:3,3]; g=[x.name for x in o.vertex_groups]; W=np.zeros((len(V),len(names)))
        for v in me.vertices:
            for q in v.groups: W[v.index,names.index(g[q.group])]+=q.weight
        T=np.array([t.vertices[:] for t in me.loop_triangles]); uv=np.array([d.uv[:] for d in me.uv_layers[0].data]); U=np.array([[uv[l] for l in t.loops] for t in me.loop_triangles]); N=np.zeros_like(V); cn=np.array([c.vector[:] for c in me.corner_normals])@np.linalg.inv(M[:3,:3])
        for t in me.loop_triangles:
            for v,l in zip(t.vertices,t.loops): N[v]+=cn[l]
        N/=np.linalg.norm(N,axis=1)[:,None]+1e-12; L.append(dict(V=V,W=W/np.maximum(W.sum(1,keepdims=True),1e-9),T=T,U=U,N=N,M=np.array([t.material_index for t in me.loop_triangles]),mats=[m.name.split('.')[0] for m in me.materials]))
    return bones,L
def pose(bones,po):
    K={}
    for n,p,m in bones:
        if n in po: B=m.copy(); B[:3,:3]/=np.linalg.norm(B[:3,:3],axis=0); R=direct.mat(po[n])@np.linalg.inv(SW@B@SW); u,_,vt=np.linalg.svd(R[:3,:3]); R[:3,:3]=u@vt; K[n]=SW@R@SW
        else: K[n]=K[p] if p else np.eye(4)
    return np.array([K[n] for n,_,_ in bones])
def inside(q,poly):
    """0 outside, 1 deep inside a polygon, soft over 100 pixels"""
    a=np.array(poly,float); b=np.roll(a,-1,0); d=np.full(len(q),1e9); c=np.zeros(len(q),bool)
    for u,v in zip(a,b):
        e=v-u; t=np.clip(((q-u)@e)/(e@e),0,1); d=np.minimum(d,np.linalg.norm(q-u-t[:,None]*e,axis=1)); y=(u[1]>q[:,1])!=(v[1]>q[:,1]); c^=y&(q[:,0]<(v[0]-u[0])*(q[:,1]-u[1])/((v[1]-u[1]) or 1e-9)+u[0])
    x=np.clip(.5+np.where(c,d,-d)/100,0,1); return x*x*(3-2*x)
def to(W,K,V): M=np.einsum('vb,bij->vij',W,K); return np.einsum('vij,vj->vi',M,np.c_[V,np.ones(len(V))])[:,:3],M
back=lambda M,P:np.linalg.solve(M,np.c_[P,np.ones(len(P))][:,:,None])[:,:3,0]
def used(d): u=np.unique(d['T']); r=np.full(len(d['V']),-1); r[u]=np.arange(len(u)); return dict(d,V=d['V'][u],W=d['W'][u],N=d['N'][u],T=r[d['T']])
def build(kind):
    N='GZ_Bird_'+kind; NL=N+'_Land'; fb,FL=read(f'{H}/out/{N}.fbx'); sb,SL=read(f'{H}/out/{N}_Sit.fbx'); names=[b[0] for b in sb]; miss=[b[0] for b in fb if b[0] not in names]; assert not miss,miss
    Ks=pose(sb,direct.pose(N+'_Sit')); b=KEY.get(kind); C=CFG[b] if b else None; tailbones=[i for i,n in enumerate(names) if n.startswith('Tail')]; wing=[i for i,n in enumerate(names) if n[:2] in ('L_','R_')]; leg=[i for i,n in enumerate(names) if 'Leg' in n]; head=[names.index(n) for n in ('Head','Beak')]
    out=[]
    for lod in range(5):
        s=dict(SL[lod]); f=dict(FL[lod]); W=np.zeros((len(f['V']),len(names))); W[:,[names.index(x[0]) for x in fb]]=f['W']; f['W']=W; P,M=to(s['W'],Ks,s['V'])
        if b in END:
            sc=float(np.load(f'free/{b}_stand/mesh.npz',allow_pickle=True)['sc']); X=lambda p:np.array([(p[0]-C['leg']['ankle'][0])*sc+C['foot'],(C['sole']-p[1])*sc]); px=np.c_[(P[:,1]-C['foot'])/sc+C['leg']['ankle'][0],C['sole']-P[:,2]/sc]; body=s['W'][:,leg+head].sum(1)<.35
            pc,tip,D=END[b]; c0=X(pc); t=X(tip)-c0; t/=np.linalg.norm(t); D*=sc*1.55
            if b in WING:      # the flank without the wing on it
                P[:,0]*=1-.13*body*inside(px,WING[b][0]+WING[b][1])
            d=(P[:,1:]-c0)@t; k=body&(d>0); dn=D*np.tanh(d[k]/D*1.3); r=np.maximum(1-(dn/D)**1.6,.0)**.8; o=P[k][:,1:]-c0-d[k][:,None]*t; up=np.array([-t[1],t[0]]); up*=np.sign(up[1]) or 1; hu=o@up
            if b=='chukar': o-=(np.maximum(hu,0)*(1-np.clip(1-(dn/D-.5)/.35,0,1)))[:,None]*up      # the tip stays under the tail
            P[k]=np.c_[P[k][:,0]*r,c0+dn[:,None]*t+o*r[:,None]]
            gone=np.zeros(len(P),bool); gone[k]=dn>.985*D; keep=~gone[s['T']].all(1); 
            ft=f['W'][:,tailbones].sum(1); q=ft[f['T']].min(1)>.35; tl=used(dict(f,T=f['T'][q],U=f['U'][q],M=f['M'][q])); Q,MT=to(tl['W'],Ks,tl['V']); y=Q[:,1]; mid=np.abs(Q[:,0])<np.abs(Q[:,0]).max()*.35; hi=mid&(y>np.quantile(y,.85)); lo=(mid if b!='swallow' else np.ones(len(Q),bool))&(y<np.quantile(y,.3 if b=='swallow' else .12)); a=Q[hi].mean(0)[1:]; e=Q[lo].mean(0)[1:]-a; e/=np.linalg.norm(e); an=np.arctan2(t[1],t[0])-np.arctan2(e[1],e[0]); co,si=np.cos(an),np.sin(an); R=np.array([[1,0,0],[0,co,-si],[0,si,co]])
            Q=(Q-np.r_[0,a])@R.T+np.r_[0,c0+t*D*.5];
            if b=='chukar': g_=(Q[:,1:]-c0)@t; u_=np.array([-t[1],t[0]]); u_=u_ if u_[1]>0 else -u_; Q[:,1:]-=(np.maximum(D*.6-g_,0)*1.15)[:,None]*u_      # its front edge goes under the back
            Nq=np.einsum('vij,vj->vi',MT[:,:3,:3],tl['N'])@R.T; tl['V']=back(MT,Q); tl['N']=np.linalg.solve(MT[:,:3,:3],Nq[:,:,None])[:,:,0]
            if lod==0: print('TAIL',kind,'turned',round(float(np.degrees(an)),1),'moved mm',((c0+t*D*.5)-a).round(3)*1000)
        else: keep=np.ones(len(s['T']),bool); tl=None
        v=P[s['T'][keep]]; fn=np.cross(v[:,1]-v[:,0],v[:,2]-v[:,0]); vn=np.zeros_like(P); [np.add.at(vn,s['T'][keep][:,j],fn) for j in range(3)]; s['V']=back(M,P); s['N']=np.linalg.solve(M[:,:3,:3],vn[:,:,None])[:,:,0]; s=used(dict(s,T=s['T'][keep],U=s['U'][keep],M=s['M'][keep]))
        ww=f['W'][:,wing].sum(1); q=ww[f['T']].max(1)>.05; wg=used(dict(f,T=f['T'][q],U=f['U'][q],M=f['M'][q])); parts=[s,wg]+([tl] if tl else [])
        mats=[(NL if (m==N+'_Sit' and b in WING) else m) for m in s['mats']]; nm=len(mats); mats+=[m for m in f['mats']]; base=0; V,WW,T,U,MI,NN=[],[],[],[],[],[]
        for i,p in enumerate(parts): V.append(p['V']); WW.append(p['W']); NN.append(p['N']); T.append(p['T']+base); U.append(p['U']); MI.append(p['M']+(nm if i else 0)); base+=len(p['V'])
        out.append(dict(V=np.concatenate(V),W=np.concatenate(WW),N=np.concatenate(NN),T=np.concatenate(T),U=np.concatenate(U),M=np.concatenate(MI),mats=mats))
    # write
    bpy.ops.wm.read_factory_settings(use_empty=True); link=bpy.context.scene.collection.objects.link; A=bpy.data.armatures.new('Armature'); arm=bpy.data.objects.new('Armature',A); link(arm); bpy.context.view_layer.objects.active=arm; bpy.ops.object.mode_set(mode='EDIT')
    for n,p,m in sb:
        e=A.edit_bones.new(n); e.head=(0,0,0); e.tail=(0,.03,0); m=m.copy(); m[:3,:3]/=np.linalg.norm(m[:3,:3],axis=0); e.matrix=Matrix(m.tolist())
        if p: e.parent=A.edit_bones[p]
    bpy.ops.object.mode_set(mode='OBJECT'); mt={}; obs=[arm]
    for i,d in enumerate(out):
        me=bpy.data.meshes.new(f'{NL}_LOD{i}'); me.from_pydata(d['V'].tolist(),[],d['T'].tolist()); me.uv_layers.new(name='UVMap').data.foreach_set('uv',d['U'].astype('f4').ravel())
        for m in d['mats']: me.materials.append(mt.setdefault(m,bpy.data.materials.get(m) or bpy.data.materials.new(m)))
        me.polygons.foreach_set('material_index',d['M'].astype('i4')); me.polygons.foreach_set('use_smooth',np.ones(len(d['T']),bool)); me.update(); n=d['N']/np.maximum(np.linalg.norm(d['N'],axis=1),1e-12)[:,None]; n[np.abs(n).sum(1)<.1]=(0,0,1); me.normals_split_custom_set_from_vertices(n.tolist()); o=bpy.data.objects.new(me.name,me); link(o)
        w=d['W']; top=np.sort(w,1)[:,-4:-3]; w=np.where(w<np.maximum(top,.005),0,w); w/=w.sum(1,keepdims=True); d['W']=w
        for k,bn in enumerate(names):
            q=np.flatnonzero(w[:,k]>0)
            if len(q)==0 and i>0: continue
            g=o.vertex_groups.new(name=bn); [g.add([int(j)],float(w[j,k]),'REPLACE') for j in q]
        o.parent=arm; o.modifiers.new('Armature','ARMATURE').object=arm; obs.append(o)
    [o.select_set(True) for o in obs]; bpy.ops.export_scene.fbx(filepath=f'{H}/out/{NL}.fbx',use_selection=True,object_types={'MESH','ARMATURE'},use_mesh_modifiers=False,mesh_smooth_type='FACE',use_tspace=False,add_leaf_bones=False,bake_anim=False,path_mode='STRIP',primary_bone_axis='Y',secondary_bone_axis='X')
    d=out[0]; bind=np.array([SW@m@SW for _,_,m in sb]); bind[:,:3,:3]/=np.linalg.norm(bind[:,:3,:3],axis=1)[:,None]; np.savez(f'fold/{NL}.npz',V=d['V'][:,[0,2,1]],w=d['W'],B=np.array(names),names=np.array(names),par=np.array([names.index(p) if p else -1 for _,p,_ in sb]),bind=bind,T=d['T'],U=d['U'],M=d['M'],N=np.array(d['mats']),nbody=len(SL[0]['V'])); print('LAND',kind,[len(q['T']) for q in out],d['mats'])
for k in sys.argv[sys.argv.index('--')+1:]: build(k)
