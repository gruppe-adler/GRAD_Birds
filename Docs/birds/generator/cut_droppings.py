# cut.py: alpha, colour, roughness and normal of the three pictures -> atlases (tif) + check pictures
import numpy as np, os, sys
from PIL import Image
from scipy import ndimage as N
os.makedirs('tex',exist_ok=True); os.makedirs('check',exist_ok=True)
def load(k):
    a=np.asarray(Image.open(f'src/s{k}.png').convert('RGB')).astype(np.float32)
    # background: median of the picture edges' flat areas, refined as a smooth field from pixels near it
    b0=np.median(a.reshape(-1,3),0); m=(np.abs(a-b0).max(2)<5).astype(np.float32); w=N.gaussian_filter(m,60)+1e-3
    B=np.stack([N.gaussian_filter(a[...,c]*m,60)/w for c in range(3)],2); return a,B
def matte(a,B,full,cr,n=3.0,low=.12):
    d=a-B; L=d@np.array([.3,.59,.11],np.float32); C=np.abs(d-L[...,None]).max(2)          # lighter/darker and colour difference
    li=np.clip((L-n)/(full-n),0,1); da=np.clip((-L-14)/34,0,1); co=np.clip((C-5)/cr,0,1)     # weak darkening is the picture's own cast shadow: left out
    A=np.maximum(np.maximum(li,da),co)
    # inside a splat the mid tones (between white and dark) are material too: at least most of the opacity around them
    core=N.grey_closing(N.gaussian_filter(A,1.2),size=(9,9)); A=np.maximum(A,np.clip(core-.08,0,1)*.92)
    # noise islands away
    s,k=N.label(A>low); z=N.sum(np.ones_like(A),s,np.arange(k+1)); keep=N.binary_dilation((z>=14)[s]&(s>0),iterations=3); A=A*keep
    F=B+d/np.maximum(A,.18)[...,None]; F=np.where((A>.16)[...,None],F,0); F=np.clip(F,14,226)
    # colour runs on under the transparent edge: no grey fringe
    ok=A>.35; w=N.gaussian_filter(ok.astype(np.float32),1.0)
    idx=N.distance_transform_edt(~ok,return_distances=False,return_indices=True); G=F[idx[0],idx[1]]; F=np.where(ok[...,None],F,G)
    for c in range(3): F[...,c]=np.where(ok,F[...,c],N.gaussian_filter(F[...,c],2.0))
    return A,F
def surf(A,F,rough):
    lum=F@np.array([.3,.59,.11],np.float32)/255
    r=np.clip(rough+(.72-lum)*.10,0,1)                                     # taken from the picture's tone, chalk stays dull
    h=N.gaussian_filter(A,2.5)*3.0+N.gaussian_filter(lum*A,.8)*2.2             # thickness: rim and grains of the picture itself
    gy,gx=np.gradient(h); nx,ny=-gx,-gy; q=np.sqrt(nx*nx+ny*ny+1); nx/=q; ny/=q
    ao=1-np.clip((N.gaussian_filter(h,5)-h)*.35,0,.35)
    return r,nx*.5+.5,1-(-ny*.5+.5)*1.0,ao                                   # picture rows run down, so G (DirectX) = down-positive
def lab_boxes(A,grid):
    H,W=A.shape; s,k=N.label(N.binary_dilation(A>.10,iterations=4)); return s,k
def put(out,sheet,box,A,F,rough,cell,scale=None,mirror=False):
    x0,y0,x1,y1=box; a=A[y0:y1,x0:x1]; f=F[y0:y1,x0:x1]
    cw,ch=cell[2]-cell[0],cell[3]-cell[1]; m=max(4,int(min(cw,ch)*.03)); s=min(1,(cw-2*m)/(x1-x0),(ch-2*m)/(y1-y0)) if scale is None else scale
    if s<1:
        sz=(max(1,round((x1-x0)*s)),max(1,round((y1-y0)*s))); a=np.asarray(Image.fromarray(a).resize(sz,Image.LANCZOS)).clip(0,1); f=np.stack([np.asarray(Image.fromarray(f[...,c]).resize(sz,Image.LANCZOS)) for c in range(3)],2)
    if mirror: a=a[:,::-1]; f=f[:,::-1]
    h,w=a.shape; return a,f,(cell[0]+(cw-w)//2,s,h,w,m)
def save(name,RGBs,Al,rough):
    # colour outside every splat = nearest splat colour, so small mips do not turn grey
    ok=Al>.05; i=N.distance_transform_edt(~ok,return_distances=False,return_indices=True); RGBs=np.where(ok[...,None],RGBs,RGBs[i[0],i[1]])
    r,nx,ny,ao=surf(Al,RGBs,rough); q=lambda v:np.clip(np.rint(v),0,255).astype(np.uint8)
    Image.fromarray(np.dstack([q(RGBs),q(r*255)]),'RGBA').save(f'tex/{name}_BCR.tif',compression='tiff_lzw')
    Image.fromarray(np.dstack([q(nx*255),q(ny*255),np.zeros_like(q(nx)),q(ao*255)]),'RGBA').save(f'tex/{name}_NMO.tif',compression='tiff_lzw')
    Image.fromarray(np.dstack([q(Al*255)]*3),'RGB').save(f'tex/{name}_A.tif',compression='tiff_lzw')
    H,W=Al.shape; t=[(150,120,90),(62,54,44),(120,120,118)]; c=np.zeros((H,W,3),np.float32); u=(np.arange(W)*3//W); c[:]=np.array(t,np.float32)[u]
    p=c*(1-Al[...,None])+RGBs*Al[...,None]; im=Image.fromarray(q(p)); im.thumbnail((1400,1400)); im.save(f'check/{name}.jpg',quality=92); return
def grid(k,cols,rows,name,n,size,full,cr,rough,extra=()):
    a,B=load(k); A,F=matte(a,B,full,cr); H,W=A.shape; s,c=lab_boxes(A,None); cm=N.center_of_mass(A,s,np.arange(1,c+1)); mass=N.sum(A,s,np.arange(1,c+1))
    groups={}
    for q,((y,x),m) in enumerate(zip(cm,mass),1): groups.setdefault((int(y*rows/H),int(x*cols/W)),[]).append(q)
    P=size//n; out=np.zeros((size,size,3),np.float32); al=np.zeros((size,size),np.float32); info=[]
    order=[(r,c_,False) for r in range(rows) for c_ in range(cols)]+[(r,c_,True) for r,c_ in extra]
    for i,(r,c_,mir) in enumerate(order[:n*n]):
        M=np.isin(s,groups[(r,c_)]); ys,xs=np.where(M&(A>.1)); box=(xs.min(),ys.min(),xs.max()+1,ys.max()+1)
        X0,Y0=round(i%n*size/n),round(i//n*size/n); cell=(X0,Y0,round((i%n+1)*size/n),round((i//n+1)*size/n))
        a2,f2,(x,sc,h,w,m)=put(None,None,box,np.where(M,A,0).astype(np.float32),F,rough,cell,mirror=mir); y=Y0+(cell[3]-Y0-h)//2
        al[y:y+h,x:x+w]=a2; out[y:y+h,x:x+w]=f2; info.append((i,box,round(sc,2),round(w/P,2),round(h/P,2)))
    save(name,out,al,rough); print(name); [print(' ',*t) for t in info]
def streaks():
    a,B=load(3); A,F=matte(a,B,66,16,2.0,.07); H,W=A.shape; g=1.06; k=2048/1932
    # heads (display coordinates 1932): x range, y range; loose droplets belong to the box they lie in
    bx=[(112,300,110,885),(440,600,115,775),(755,880,140,580),(1030,1180,120,690),(1290,1485,120,695),(1625,1800,125,740),(735,915,725,1312),(1030,1190,770,1240),(1335,1465,795,1310),(1665,1780,855,1235),
        (120,275,1045,1795),(430,620,895,1820),(745,870,1390,1795),(1045,1215,1360,1842),(1415,1545,1390,1825),(1555,1632,1395,1822),(1634,1730,1400,1740)]
    TW,TH,n=1024,4096,4; out=np.zeros((TH,TW,3),np.float32); al=np.zeros((TH,TW),np.float32); s,c=N.label(A>.06); s2,_=N.label(A>.3)
    for i,(j,b) in enumerate([(j,b) for j,b in enumerate(bx) if j!=9]):
        x0,x1,y0,y1=[int(v*k) for v in b]; M=np.zeros_like(A); M[y0:y1,x0:x1]=1
        if j<14:                                  # not the group of three: their films touch
            ids=np.unique(s[y0:y1,x0:x1]); cut=[q for q in ids if q and (s==q).sum()*.6>(s[y0:y1,x0:x1]==q).sum()]; M[np.isin(s,cut)]=0
        Q=np.where(M>0,A,0).astype(np.float32); ys,xs=np.where(Q>.1); box=(xs.min(),ys.min(),xs.max()+1,ys.max()+1)
        cell=(i%n*256,i//n*1024,i%n*256+256,i//n*1024+1024); a2,f2,(x,sc,h,w,m)=put(None,None,box,Q,F,.8,cell); y=cell[1]+24
        al[y:y+h,x:x+w]=a2; out[y:y+h,x:x+w]=f2; print('  streak',i,box,round(sc,2),w,h)
    save('GZ_Dropping_Streak',out,al,.78)
w=sys.argv[1]
if w=='1': grid(1,3,2,'GZ_Dropping_White',3,2048,62,16,.86,extra=((0,0),(0,2),(1,0)))
if w=='2': grid(2,4,4,'GZ_Dropping_Mixed',4,2048,62,16,.78)
if w=='3': streaks()
