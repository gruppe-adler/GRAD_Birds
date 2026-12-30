"""phototex.py <bird> <Name>: colour + roughness, normal + shade in the engine's packing"""
import sys,numpy as np; from PIL import Image
b,N=sys.argv[1:3]; k_=sys.argv[3] if len(sys.argv)>3 else 'photo'; o=lambda f:np.asarray(Image.open(f'free/{b}_{k_}/{f}.png').convert('RGB'),float)/255; c,n,r=o('Color'),o('Normal'),o('Rough')[...,0]
put=lambda a,s:Image.fromarray((np.clip(a,0,1)*255+.5).astype('uint8'),'RGBA').save(f'raptor/out/GZ_Bird_{N}_Body_{s}.tif',compression='tiff_lzw')
put(np.dstack([c,r]),'BCR'); put(np.dstack([n[...,0],1-n[...,1],0*r,np.ones_like(r)]),'NMO'); print('ok',N,c.shape,'mean',c.mean((0,1)).round(3),'normal mean',n.mean((0,1)).round(3))
