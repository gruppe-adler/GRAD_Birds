"""legs_pack.py: puts the skin of the legs into the free part of the texture of the flying bird -> free/legs/<Name>_fly.npz and raptor/out/GZ_Bird_<Name>_Body_*.tif"""
import numpy as np,os,sys
from PIL import Image,ImageDraw
from scipy import ndimage as N
from scipy.sparse import coo_matrix; from scipy.sparse.csgraph import connected_components
H=os.path.dirname(os.path.abspath(__file__)); os.chdir(H+'/..'); BIRD=dict(Vulture='griffon',BeardedVulture='bearded'); S=2048
AD=os.environ['GZ_ADDON']+'/Assets/Animals/Birds/Data/'
def free(b):
    z=np.load(f'free/{b}_photo/mesh.npz'); R=512; m=Image.new('L',(R,R)); d=ImageDraw.Draw(m)
    for t in np.r_[z['U'],z['U1'],z['U2']]: d.polygon([(float(u*R),float((1-v)*R)) for u,v in t],fill=255,outline=255)
    a=N.binary_dilation(np.asarray(m)>0,iterations=2); D=np.zeros((R+1,R+1),int)
    for y in range(R-1,-1,-1):
        for x in range(R-1,-1,-1): D[y,x]=0 if a[y,x] else 1+min(D[y+1,x],D[y,x+1],D[y+1,x+1])
    y,x=divmod(D.argmax(),R+1); return x*4+4,y*4+4,int(D.max())*4-8
for n in sys.argv[1:]:
    z=np.load(f'free/legs/{n}.npz'); b=BIRD.get(n,n.lower()); X,Y,Q=free(b); rects=[]; isl={}
    for l in (1,2):
        U=z[f'U{l}'].reshape(-1,2); k,inv=np.unique(np.round(U*4096).astype(int),axis=0,return_inverse=True); f=inv.reshape(-1,3); A=coo_matrix((np.ones(len(f)*2),(np.r_[f[:,0],f[:,1]],np.r_[f[:,1],f[:,2]])),shape=(len(k),)*2); c=connected_components(A,False)[1][f[:,0]]; isl[l]=c
        for q in range(c.max()+1): t=z[f'U{l}'][c==q].reshape(-1,2); m=int(np.bincount(z[f'M{l}'][c==q]).argmax()); rects.append([l,q,m,*(t.min(0)*S),*(t.max(0)*S)])
    # parts of LOD2 use the same skin as LOD1: boxes that overlap are one
    box=[]
    for r in rects:
        r=[r[2],r[3]-3,r[4]-3,r[5]+3,r[6]+3]
        while True:
            hit=[q for q in box if q[0]==r[0] and q[1]<r[3] and q[3]>r[1] and q[2]<r[4] and q[4]>r[2]]
            if not hit: break
            for q in hit: box.remove(q); r=[r[0],min(r[1],q[1]),min(r[2],q[2]),max(r[3],q[3]),max(r[4],q[4])]
        box.append(r)
    box.sort(key=lambda q:-(q[4]-q[2]))
    def pack(s):
        x=y=h=0; out=[]
        for q in box:
            w,hh=(q[3]-q[1])*s+4,(q[4]-q[2])*s+4
            if w>Q: return None
            if x+w>Q: x=0; y+=h; h=0
            if y+hh>Q: return None
            out.append((x+2,y+2)); x+=w; h=max(h,hh)
        return out
    s=1.
    while pack(s) is None: s*=.97
    pos=pack(s); tex=dict(zip(range(4),[f'GZ_Bird_{n}_Sit_Body' if m.endswith('_Sit') else 'GZ_Bird_KestrelLegs_Body' for m in z['mats']])); res={k:z[k] for k in z.files}
    for m in ('BCR','NMO'):
        g=f'GZ_Bird_{n}_Body_{m}.tif'; p=f'backup_feedback/flytex/{g}'; os.makedirs('backup_feedback/flytex',exist_ok=True)
        if not os.path.exists(p): Image.open(AD+g).save(p,compression='tiff_lzw')
        T=Image.open(p).convert('RGBA'); K=T.size[0]/S; src={}
        for q,(x,y) in zip(box,pos):
            I=src.setdefault(q[0],Image.open(AD+f'{tex[q[0]]}_{m}.tif').convert('RGBA')); u=I.size[0]/S; c=I.crop((int(q[1]*u),int((S-q[4])*u),int(np.ceil(q[3]*u)),int(np.ceil((S-q[2])*u)))); w,h=max(1,round((q[3]-q[1])*s*K)),max(1,round((q[4]-q[2])*s*K))
            c=Image.merge('RGBA',[a.resize((w,h),Image.LANCZOS) for a in c.split()]); T.paste(c,(round((X+x)*K),round((Y+y)*K)))
        T.save(f'raptor/out/{g}',compression='tiff_lzw')
    for l in (1,2):
        U=z[f'U{l}'].copy(); mid=U.mean(1)*S
        for q,(x,y) in zip(box,pos):
            k=(z[f'M{l}']==q[0])&(mid[:,0]>q[1])&(mid[:,0]<q[3])&(mid[:,1]>q[2])&(mid[:,1]<q[4]); t=z[f'U{l}'][k]*S; U[k]=np.stack([(X+x+(t[...,0]-q[1])*s)/S,1-(Y+y+(q[4]-t[...,1])*s)/S],-1)
        res[f'U{l}']=U; assert (U[...,0]>=X/S-.001).all() and (U[...,0]<=(X+Q)/S+.001).all(),n
    np.savez(f'free/legs/{n}_fly.npz',**res); print(n,'boxes',len(box),'scale',round(s,2),'square',Q,'tris',len(res['F1']),len(res['F2']))
