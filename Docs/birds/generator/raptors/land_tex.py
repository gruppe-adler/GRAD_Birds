"""land_tex.py <Kind...>: skin of the landing model = finished skin of the standing one, only the closed wing exchanged (stand_land.py), brought to the same light"""
import sys,os,numpy as np; from PIL import Image; from scipy import ndimage as N
H=os.path.dirname(os.path.abspath(__file__)); os.chdir(H+'/..'); D=os.environ['GZ_ADDON']+'/Assets/Animals/Birds/Data/'
KEY=dict(Vulture='vulture',Eagle='eagle',BeardedVulture='bearded',Dove='dove',Sparrow='sparrow',Roller='roller',Swallow='swallow',KestrelMale='kestrelmale',Kestrel='kestrel',Chukar='chukar')
for k in sys.argv[1:]:
    b=KEY[k]; o=lambda p:np.asarray(Image.open(p).convert('RGB'),float)/255; a,c=o(f'free/{b}_stand/Color.png'),o(f'free/{b}_stand/land/b/Color.png'); na,nb=o(f'free/{b}_stand/Normal.png'),o(f'free/{b}_stand/land/b/Normal.png')
    S=np.asarray(Image.open(D+f'GZ_Bird_{k}_Sit_Body_BCR.tif').convert('RGBA'),float)/255; Q=np.asarray(Image.open(D+f'GZ_Bird_{k}_Sit_Body_NMO.tif').convert('RGBA'),float)/255; assert S.shape[:2]==a.shape[:2]==Q.shape[:2],(S.shape,a.shape)
    m=np.clip(N.gaussian_filter(N.binary_opening(np.abs(a-c).max(2)>.02,iterations=2).astype(float),3)*1.6,0,1)[...,None]
    same=(np.abs(a-c).max(2)<.004)&(np.abs(S[...,:3]-a).max(2)<.35); g=lambda x:N.gaussian_filter(np.where(same,x,0),60)/np.maximum(N.gaussian_filter(same.astype(float),60),1e-3); gain=np.clip(np.dstack([g(S[...,i])/np.maximum(g(a[...,i]),.02) for i in range(3)]),.5,2)
    col=S.copy(); col[...,:3]=S[...,:3]*(1-m)+np.clip(c*gain,0,1)*m; n=Q.copy(); n[...,0:1]=Q[...,0:1]*(1-m)+nb[...,0:1]*m; n[...,1:2]=Q[...,1:2]*(1-m)+(1-nb[...,1:2])*m
    for s,x in (('BCR',col),('NMO',n)): Image.fromarray((np.clip(x,0,1)*255+.5).astype('uint8'),'RGBA').save(f'raptor/out/GZ_Bird_{k}_Land_Body_{s}.tif',compression='tiff_lzw')
    chk=abs((na[...,1]).mean()-(1-Q[...,1]).mean()); print('SKIN',k,'exchanged %.0f%%'%(100*m.mean()),'gain',gain.mean((0,1)).round(2),'normal check %.3f'%chk)
