"""nofeet.py <bird:Kind...>: the feet painted (and slightly raised) on the belly of the flying birds go, since they have real legs. Shape: free/<bird>_photo/mesh.npz, skin: raptor/out/GZ_Bird_<Kind>_Body_{BCR,NMO}.tif; originals in backup_nofeet"""
import time; t0=time.time(); import sys,os,shutil,numpy as np; from PIL import Image; from scipy import ndimage as N
H=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,H); os.chdir(H+'/..'); from birds_photo import CFG; from wingless import cut
BK='backup_nofeet'; ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
# painted feet in the belly strip of the skin (x0,x1,y0,y1) and where the feathers come from
BOX=dict(Vulture=([(1280,1600,0,122)],(800,1270,8,165)),Eagle=([(1000,1450,14,172)],(770,1000,8,170)),BeardedVulture=([(1268,1508,8,124)],(1020,1262,8,190)),Chukar=([(1128,1385,44,146)],(880,1122,8,122)),Dove=([(1085,1306,30,130)],(850,1080,8,190)),
 Sparrow=([(1138,1392,58,192)],(850,1130,8,200)),Roller=([(1218,1488,28,216)],(850,1212,8,200)),Swallow=([(1036,1262,34,160)],(800,1030,8,190)),KestrelMale=([(1188,1474,8,142)],(1000,1182,8,190)),Kestrel=([(1212,1508,0,132)],(1040,1206,8,190)),
 Crow=([(1112,1328,52,172)],(800,1104,8,180)),Chough=([(1072,1280,48,186),(1278,1384,140,210)],(800,1066,8,200)),Magpie=([(1160,1484,18,204)],(1160,1260,8,92)))
def quilt(src,hh,ww,bl,o,rng):
    h,w=src.shape[:2]; bl=min(bl,h,w); out=np.zeros((hh+bl,ww+bl,src.shape[2])); use=[]
    for i,y in enumerate(range(0,hh,bl-o)):
        for j,x in enumerate(range(0,ww,bl-o)):
            T=out[y:y+bl,x:x+bl]; best=None
            for _ in range(80):
                a,b=rng.integers(0,h-bl+1),rng.integers(0,w-bl+1); p=src[a:a+bl,b:b+bl]; e=(((p[:,:o]-T[:,:o])**2)[...,:3].sum() if j else 0)+(((p[:o]-T[:o])**2)[...,:3].sum() if i else 0)+sum(.3 for u,v in use[-20:] if abs(u-a)+abs(v-b)<16)
                if best is None or e<best[0]: best=(e,a,b)
            _,a,b=best; use.append((a,b)); p=src[a:a+bl,b:b+bl]; m=np.ones((bl,bl))
            if j: m[:,:o]=np.minimum(m[:,:o],cut(((p[:,:o]-T[:,:o])**2)[...,:3].sum(2)))
            if i: m[:o]=np.minimum(m[:o],cut(((p[:o]-T[:o])**2)[...,:3].sum(2).T).T)
            m=(N.gaussian_filter(m,1.,mode='nearest') if i or j else m)[...,None]; out[y:y+bl,x:x+bl]=T*(1-m)+p*m
    return out[:hh,:ww]
for a in sys.argv[1:]:
    b,k=a.split(':'); C=CFG[b]; f=f'free/{b}_photo/mesh.npz'
    if not os.path.exists(f'{BK}/{b}.npz'): shutil.copy(f,f'{BK}/{b}.npz')
    z=dict(np.load(f'{BK}/{b}.npz',allow_pickle=True)); sc=float(z['sc']); moved=[]
    for r0,r1,c0,c1,dp in C['feet']:
        for l in ('','1','2','3','4'):
            V=z['V'+l].copy(); F=z['F'+l]; n=np.cross(V[F[:,1]]-V[F[:,0]],V[F[:,2]]-V[F[:,0]]); vn=np.zeros(len(V)); [np.add.at(vn,F[:,i],n[:,2]) for i in range(3)]; y=C['lead_py']-(V[:,1]-C['lead'][1])/sc; x=np.abs(V[:,0])/sc
            foot=dp*ss(r0,r0+25,y)*(1-ss(r1-25,r1,y))*np.sqrt(np.maximum(1-((x-(c0+c1)/2)/((c1-c0)/2))**2,0))*(vn<0); V[:,2]+=foot*sc; z['V'+l]=V; moved.append(int((foot>.5).sum()))
    np.savez(f,**z); B,Q=[np.asarray(Image.open(f'{BK}/GZ_Bird_{k}_Body_{s}.tif').convert('RGBA'),float)/255 for s in ('BCR','NMO')]; A=np.dstack([B,Q])[:262,700:1700]; A0=A.copy(); boxes,(u0,u1,v0,v1)=BOX[k]; low=lambda I:np.dstack([N.gaussian_filter(I[...,i],14,mode='nearest') for i in range(8)]); det=(A-low(A))[v0:v1,u0-700:u1-700]
    for x0,x1,y0,y1 in boxes:
        x0-=700; x1-=700; yy,xx=np.mgrid[0:262,0:1000]; m=np.zeros((262,1000),bool); r=26; dx=np.maximum(np.maximum(x0+r-xx,xx-x1+r),0); dy=np.maximum(np.maximum(y0+r-yy,yy-y1+r),0) if y0>4 else np.maximum(yy-y1+r,0); m=np.hypot(dx,dy)<r
        J=np.where(m[...,None],0,A); J=np.dstack([N.gaussian_filter(J[...,i],5) for i in range(8)])/np.maximum(N.gaussian_filter((~m).astype(float),5),1e-3)[...,None]; near=N.distance_transform_edt(m,return_indices=True)[1]; J=J[near[0],near[1]]; q=2; K=J[::q,::q].astype(np.float32); Mc=m[::q,::q]; K0=K.copy()
        for _ in range(2500): P=np.pad(K,((1,1),(1,1),(0,0)),mode='edge'); K=np.where(Mc[...,None],(P[:-2,1:-1]+P[2:,1:-1]+P[1:-1,:-2]+P[1:-1,2:])/4,K0)
        K=np.repeat(np.repeat(K,q,0),q,1)[:262,:1000]; K=np.dstack([N.gaussian_filter(K[...,i],2) for i in range(8)]); D=np.zeros_like(A); D[max(y0,0):y1,x0:x1]=quilt(det,y1-max(y0,0),x1-x0,56,18,np.random.default_rng(5)); w=ss(0,12,N.distance_transform_edt(np.pad(m,((1,0),(0,0)),mode='edge'))[1:])[...,None]; A=A*(1-w)+np.clip(K+D,0,1)*w
    for s_,T,i in (('BCR',B,0),('NMO',Q,4)): T=T.copy(); T[:262,700:1700]=A[...,i:i+4]; Image.fromarray((np.clip(T,0,1)*255+.5).astype('uint8'),'RGBA').save(f'raptor/out/GZ_Bird_{k}_Body_{s_}.tif',compression='tiff_lzw')
    c=Image.new('RGB',(950,300)); [c.paste(Image.fromarray((np.clip(I[:145*2-28,:950,:3],0,1)*255).astype('uint8')).resize((950,148)),(0,j*150)) for j,I in enumerate((A0,A))]; c.save(f'work/bk/nf_{k}.png'); print('NOFEET',k,'points',moved,'%.0f s'%(time.time()-t0))
