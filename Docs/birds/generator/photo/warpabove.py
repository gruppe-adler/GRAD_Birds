"""warpabove.py <from> <to>: fits the picture from above to the outline of the picture from below (birds whose two pictures do not match); writes refs/<to>_{above,below,side}.png"""
import sys,glob,shutil,numpy as np
from PIL import Image; from scipy import ndimage as N
a_,b_=sys.argv[1:]; R=lambda k:np.asarray(Image.open(max([q for q in glob.glob(f'refs/{a_}_{k}.*')],key=lambda q:Image.open(q).size[0])).convert('RGB'),float)/255
def mask(a): key=np.where(a[...,0]>=.8*a[...,2],(np.minimum(a[...,0],a[...,2])-a[...,1])/(a.max(2)+.06),0); q=N.binary_opening((key<.5*np.median(key[0]))|(a.max(2)<.3)); l,c=N.label(q); return N.binary_fill_holes(l==1+np.argmax(N.sum(q,l,range(1,c+1))))
A,B=R('above'),R('below'); MA,MB=mask(A),mask(B); H,Wd=MA.shape; cx=Wd//2; D=np.arange(cx); D0,D1=190,235
def marks(M):
    h=(M[:,cx:]|M[:,:cx][:,::-1]); full=N.binary_closing(np.pad(h,60),iterations=45)[60:-60,60:-60]; r=np.arange(H)[:,None]; tip=np.flatnonzero(h[:,:8].any(1))[0]; end=np.flatnonzero(h.any(1)&(np.arange(H)>H*.6))[-1]
    ld=np.array([np.flatnonzero(full[:,d])[0] if full[:,d].any() else -1 for d in D],float); tr=np.array([np.flatnonzero(full[:,d])[-1] if full[:,d].any() else -1 for d in D],float); xm=np.flatnonzero(ld>=0)[-1]; ld[xm:]=ld[xm]; tr[xm:]=tr[xm]; ld[:D0]=ld[D0]; tr[:D1]=tr[D1]; return tip,N.gaussian_filter1d(ld,12),N.gaussian_filter1d(tr,12),end,xm
ma,mb=marks(MA),marks(MB); print([(m[0],m[1][D0].round(),m[2][D1].round(),m[3],m[4]) for m in (ma,mb)])
er=N.binary_erosion(MA,iterations=4); i=N.distance_transform_edt(~er,return_distances=False,return_indices=True); A=A[i[0],i[1]]
sx=ma[4]/mb[4]; rows=np.zeros((H,Wd)); cols=np.zeros((H,Wd)); y=np.arange(H,dtype=float)
for c in range(Wd):
    d=abs(c-cx); e=min(int(d*sx),cx-1); d=min(d,cx-1); rows[:,c]=np.interp(y,[0,mb[0],mb[1][d],mb[2][d],mb[3]+2,H],[0,ma[0],ma[1][e],ma[2][e],ma[3]+2,H]); cols[:,c]=cx+np.sign(c-cx)*d*sx
out=np.dstack([N.map_coordinates(A[...,k],[rows,cols],order=1,mode='nearest') for k in range(3)]); bg=np.median(np.r_[B[0],B[-1]],0); soft=N.gaussian_filter(MB.astype(float),.8)[...,None]; out=out*soft+bg*(1-soft)
Image.fromarray((np.clip(out,0,1)*255+.5).astype('uint8')).save(f'refs/{b_}_above.png')
for k in('below','side'): Image.fromarray((R(k)*255).round().astype('uint8')).save(f'refs/{b_}_{k}.png')
