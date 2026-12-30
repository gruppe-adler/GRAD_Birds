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
back_=back
def used(d): u=np.unique(d['T']); r=np.full(len(d['V']),-1); r[u]=np.arange(len(u)); return dict(d,V=d['V'][u],W=d['W'][u],N=d['N'][u],T=r[d['T']])
SCANS=dict(Crow='crow',Chough='chough',Magpie='magpie')
def scan(kind,sb,SL):
    """the scanned birds get their plates here, from the finished standing model"""
    import shell; names=[b[0] for b in sb]; Ks=pose(sb,direct.pose('GZ_Bird_'+kind+'_Sit')); bad=[i for i,n in enumerate(names) if 'Leg' in n or n in ('Head','Beak')]; z=dict(sc=shell.SCM,names=['body','rest']); MM=[]
    for i in range(3): d=SL[i]; P,_=to(d['W'],Ks,d['V']); k=str(i) if i else ''; z.update({'V'+k:P,'F'+k:d['T'],'U'+k:d['U'],'K'+k:(d['W'][:,bad].sum(1)>.35).astype(int),'W'+k:d['W']})
    o,PL=shell.shells(z,SCANS[kind]); sb=list(sb); Bm={b[0]:b[2] for b in sb}
    for s in PL:
        for tag,parent in (('Plate','Spine'),('PlateB','Pelvis')): M=np.linalg.inv(Ks[names.index(parent)]); M[:3,3]=(M@np.r_[PL[s],1])[:3]; sb.append((s+tag,parent,M))
    nn=[b[0] for b in sb]; Ks=pose(sb,direct.pose('GZ_Bird_'+kind+'_Sit')); out=[]
    for i,d in enumerate(SL):
        k=str(i) if i else ''; W=o['W'+k] if i<3 else d['W']; W=np.c_[W,np.zeros((len(W),len(nn)-W.shape[1]))]
        if i>2: out.append(dict(d,W=W)); continue
        for s in PL: m=np.flatnonzero(o['K'+k]==list(o['names']).index(s+':wing')); back=W[m][:,[names.index('Pelvis'),names.index('Tail_1')]].sum(1); W[m]=0; W[m,nn.index(s+'PlateB')]=back; W[m,nn.index(s+'Plate')]=1-back
        P,F=o['V'+k],o['F'+k]; W/=W.sum(1,keepdims=True); v=P[F]; fn=np.cross(v[:,1]-v[:,0],v[:,2]-v[:,0]); vn=np.zeros_like(P); [np.add.at(vn,F[:,j],fn) for j in range(3)]; M=np.einsum('vb,bij->vij',W,Ks); out.append(dict(d,V=back_(M,P),W=W,T=F,U=o['U'+k],N=np.linalg.solve(M[:,:3,:3],vn[:,:,None])[:,:,0],M=np.zeros(len(F),int)))
    return sb,out
x2=lambda a,b:a[:,0]*b[:,1]-a[:,1]*b[:,0]
def bare(kind,P,T,U,M,skip):
    """the painted wing goes off the body: every triangle under the closed wing wears the plumage of the flank below it, mirrored at the lower edge of the wing. P: standing. skip: not body"""
    import shell
    b=KEY.get(kind) or SCANS[kind]; S=shell.SHELL[b]; C=CFG.get(b,shell.SCAN); sc=float(np.load(f'free/{b}_stand/mesh.npz',allow_pickle=True)['sc']) if b in CFG else shell.SCM
    px=np.c_[(P[:,1]-C['foot'])/sc+C['leg']['ankle'][0],C['sole']-P[:,2]/sc]; v=P[T]; c=px[T].mean(1); side=np.sign(v[:,:,0].mean(1)); n=np.cross(v[:,1]-v[:,0],v[:,2]-v[:,0]); n/=np.linalg.norm(n,axis=1)[:,None]+1e-12
    d,up=shell.dist(c,S['A'],S['E']); under=(d>-14)&~skip&((up<.5)|(d>0)); body=~skip&(d<-14)&(abs(n[:,0])>.35)
    ring=np.array(S['A']+S['E'],float); ring=np.r_[ring,ring[:1]]; g=np.arange(0,2700,12.); hi,lo=np.full(len(g),np.nan),np.full(len(g),np.nan)
    for i,x in enumerate(g):
        y=[a[1]+(x-a[0])/(e[0]-a[0])*(e[1]-a[1]) for a,e in zip(ring[:-1],ring[1:]) if (a[0]-x)*(e[0]-x)<=0 and a[0]!=e[0]]
        if len(y)>1: hi[i],lo[i]=min(y),max(y)
    k=~np.isnan(lo); bot=np.array([np.quantile(c[body&(abs(c[:,0]-x)<30),1],.97) if (body&(abs(c[:,0]-x)<30)).sum()>3 else 0 for x in g]); gap=np.where(k,bot-np.where(k,lo,0),0); ok=np.flatnonzero(k&(gap>.45*gap.max())); xa,xb=g[ok[0]],g[ok[-1]]; L=lambda x,a:np.interp(x,g[ok],a[ok])
    # at its real size, thrown back and forth between the edge of the wing and the belly, and at the front and the rear end: nothing is stretched. The way of the middle goes for the whole triangle
    band=max(.34*np.median(bot[ok]-lo[ok]),20.); wide_=xb-xa
    def go(q,mid):
        def one(x,m,n): r=np.floor(m/n); return np.where(r%2==0,x-r*n,(r+1)*n-x)
        x=xa+one(q[:,0]-xa,mid[:,0]-xa,wide_); xm=np.clip(xa+one(mid[:,0]-xa,mid[:,0]-xa,wide_),xa,xb); e=L(np.clip(mid[:,0],g[ok[0]],g[ok[-1]]),lo); return np.c_[x,L(xm,lo)+.30*np.maximum(L(xm,bot)-L(xm,lo),1)+one(e-q[:,1],e-mid[:,1],band)]
    U0=U; U=U.copy(); M=M.copy()
    for sd in (-1,1):
        a=np.flatnonzero(under&(side==sd)); z=np.flatnonzero(body&(side==sd)&(c[:,0]>xa-40)&(c[:,0]<xb+40)); z=z[abs(x2(px[T[z,1]]-px[T[z,0]],px[T[z,2]]-px[T[z,0]]))>4]
        if len(a)==0 or len(z)==0: continue
        want=go(c[a],c[a]); j=np.concatenate([z[((want[i:i+500,None]-c[z][None])**2).sum(2).argmin(1)] for i in range(0,len(a),500)]); A,B_,D=(px[T[j,i]] for i in range(3)); ar=x2(B_-A,D-A)
        for m in range(3): q=go(px[T[a,m]],c[a]); w1=x2(q-A,D-A)/ar; w2=x2(B_-A,q-A)/ar; w=np.clip(np.c_[1-w1-w2,w1,w2],-3,4); w/=w.sum(1,keepdims=True); U[a,m]=np.einsum('ij,ijk->ik',w,U0[j])
        M[a]=M[j]
    return U,M
def build(kind):
    N='GZ_Bird_'+kind; NL=N+'_Land'; fb,FL=read(f'{H}/out/{N}.fbx'); sb,SL=read(f'{H}/out/{N}_Sit.fbx' if not os.path.exists(f'{H}/out/base/{N}_Sit.fbx') else f'{H}/out/base/{N}_Sit.fbx'); names=[b[0] for b in sb]; miss=[b[0] for b in fb if b[0] not in names]; assert not miss,miss
    if kind in SCANS: sb,SL=scan(kind,sb,SL); names=[b[0] for b in sb]
    Ks=pose(sb,direct.pose(N+'_Sit')); b=KEY.get(kind); C=CFG[b] if b else None; tailbones=[i for i,n in enumerate(names) if n.startswith('Tail')]; wing=[i for i,n in enumerate(names) if n[:2] in ('L_','R_')]; leg=[i for i,n in enumerate(names) if 'Leg' in n]; head=[names.index(n) for n in ('Head','Beak')]
    out=[]
    for lod in range(5):
        s=dict(SL[lod]); f=dict(FL[lod]); W=np.zeros((len(f['V']),len(names))); W[:,[names.index(x[0]) for x in fb]]=f['W']; f['W']=W; plate=[i for i,n in enumerate(names) if 'Plate' in n]; slim=bool(plate) and lod<3
        if slim: s=used(dict(s,T=s['T'][(q:=s['W'][:,plate].sum(1)[s['T']].max(1)<.01)],U=s['U'][q],M=s['M'][q]))      # the closed wings come off, the body below them is already slim
        P,M=to(s['W'],Ks,s['V'])
        if slim: s['U'],s['M']=bare(kind,P,s['T'],s['U'],s['M'],s['W'][:,leg+head].sum(1)[s['T']].max(1)>.3)
        if b in END:
            sc=float(np.load(f'free/{b}_stand/mesh.npz',allow_pickle=True)['sc']); X=lambda p:np.array([(p[0]-C['leg']['ankle'][0])*sc+C['foot'],(C['sole']-p[1])*sc]); px=np.c_[(P[:,1]-C['foot'])/sc+C['leg']['ankle'][0],C['sole']-P[:,2]/sc]; body=s['W'][:,leg+head].sum(1)<.35
            pc,tip,D=END[b]; c0=X(pc); t=X(tip)-c0; t/=np.linalg.norm(t); D*=sc*1.55
            if b in WING and not slim:      # the flank without the wing on it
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
    write(NL,sb,names,out)
    if plate0(sb): sw,nw=list(sb),list(names); write(N+'_Sit',sw,nw,whole(kind,sw,nw,SL,FL,fb))
    d=out[0]; bind=np.array([SW@m@SW for _,_,m in sb]); bind[:,:3,:3]/=np.linalg.norm(bind[:,:3,:3],axis=1)[:,None]; np.savez(f'fold/{NL}.npz',V=d['V'][:,[0,2,1]],w=d['W'],B=np.array(names),names=np.array(names),par=np.array([names.index(p) if p else -1 for _,p,_ in sb]),bind=bind,T=d['T'],U=d['U'],M=d['M'],N=np.array(d['mats']),nbody=len(SL[0]['V'])); print('LAND',kind,[len(q['T']) for q in out],d['mats'])
plate0=lambda sb:any('Plate' in b[0] for b in sb)
def whole(kind,sb,names,SL,FL,fb):
    """the standing bird with both: closed wings (plates) and the wings of the flying one. The game shows one of them, see GZ_BirdPose"""
    # the skin between body and open wing hangs on bones of its own: hidden wings shrink to a point inside the body, with this skin
    for sd in 'LR':
        for n,p,o in (('Root','Chest','Plate'),('RootB','Pelvis','PlateB')):
            m=next(x[2] for x in sb if x[0]==sd+o).copy(); m[0,3]*=.45; sb.append((sd+n,p,m)); names.append(sd+n)
    N='GZ_Bird_'+kind; plate=[i for i,n in enumerate(names) if 'Plate' in n]; wing=[i for i,n in enumerate(names) if n[:2] in ('L_','R_')]; res=[]
    for lod in range(5):
        s=dict(SL[lod]); s['W']=np.c_[s['W'],np.zeros((len(s['W']),len(names)-s['W'].shape[1]))]; assert s['mats']==[N+'_Sit'],s['mats']; f=dict(FL[lod]); W=np.zeros((len(f['V']),len(names))); W[:,[names.index(x[0]) for x in fb]]=f['W']; rest=[i for i in range(len(names)) if i not in wing]; tail=[i for i in rest if names[i]=='Pelvis' or names[i].startswith('Tail')]; front=[i for i in rest if i not in tail]; keep=W.copy()
        for sd,on in (('L',f['V'][:,0]<0),('R',f['V'][:,0]>=0)): keep[on,names.index(sd+'Root')]=W[on][:,front].sum(1); keep[on,names.index(sd+'RootB')]=W[on][:,tail].sum(1)
        keep[:,[i for i in rest if 'Root' not in names[i]]]=0; f['W']=keep; q=W[:,wing].sum(1)[f['T']].max(1)>.05; g=used(dict(f,T=f['T'][q],U=f['U'][q],M=f['M'][q])); pl=s['W'][:,plate].sum(1)[s['T']].max(1)>.01 if lod<3 else np.ones(len(s['T']),bool)      # the flank under a plate wears the feathers of the landing model
        own=[]      # until bare() came the flank wore the landing texture
        if own and lod<3:      # the feathers without a wing only right under the plate, everywhere else the skin it always had
            import shell; b=KEY[kind]; C=CFG[b]; sc=float(np.load(f'free/{b}_stand/mesh.npz',allow_pickle=True)['sc']); P=to(SL[lod]['W'],pose(sb[:-4],direct.pose(N+'_Sit')),s['V'])[0][s['T']].mean(1); under=shell.dist(np.c_[(P[:,1]-C['foot'])/sc+C['leg']['ankle'][0],C['sole']-P[:,2]/sc],shell.SHELL[b]['A'],shell.SHELL[b]['E'])[0]>0; pl=pl|~under
        mi=np.where(pl,0,len(own))
        if lod<3: PS=to(SL[lod]['W'],pose(sb[:-4],direct.pose(N+'_Sit')),s['V'])[0]; no=[i for i,n in enumerate(names) if 'Leg' in n or 'Plate' in n or n in ('Head','Beak')]; s['U'],mi=bare(kind,PS,s['T'],s['U'],mi,s['W'][:,no].sum(1)[s['T']].max(1)>.3)
        res.append(dict(V=np.r_[s['V'],g['V']],W=np.r_[s['W'],g['W']],N=np.r_[s['N'],g['N']],T=np.r_[s['T'],g['T']+len(s['V'])],U=np.r_[s['U'],g['U']],M=np.r_[mi,g['M']*0+1+len(own)],mats=[N+'_Sit']+own+[N]))
    print('WHOLE',kind,[len(q['T']) for q in res]); return res
def write(NL,sb,names,out):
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
for k in sys.argv[sys.argv.index('--')+1:]: build(k)
