import numpy as np
from PIL import Image
for v in 'AB':
    z=np.load(f'nest/out/GZ_SwallowNest_{v}_px.npz')
    b=z['bcr'];m=z['nmo']; from scipy import ndimage as nd
    hole=(b[...,:3].max(2)<9); i=nd.distance_transform_edt(hole,return_distances=False,return_indices=True); z={'bcr':b[i[0],i[1]],'nmo':np.where(hole[...,None],m[i[0],i[1]],m)}
    for k in ('bcr','nmo'): Image.fromarray(z[k],'RGBA').save(f'nest/out/GZ_SwallowNest_{v}_{k.upper()}.tif')
    a=[Image.fromarray(z[k][...,:3]).resize((600,600)) for k in ('bcr','nmo')]; o=Image.new('RGB',(1200,600)); o.paste(a[0],(0,0)); o.paste(a[1],(600,0)); o.save(f'shots/nest_{v}_tex.jpg')
