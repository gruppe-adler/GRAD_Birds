"""matchcolor.py: the scans of crow and chough are darker and glossier than the flying models: brings brightness and roughness of the sitting textures towards them, so the change of the model does not show. Works from the untouched textures in backup_match"""
import os,shutil,numpy as np
from PIL import Image
A=os.environ['GZ_ADDON']+'/Assets/Animals/Birds/Data/'
B=os.environ['GZ_BIRDS']+'/backup_match/'; os.makedirs(B,exist_ok=True)
for n,gain,tint,rough in (('Crow',1.35,(1.02,1.02,.97),24),('Chough',1.3,(.97,1.03,1),22),('Magpie',1.0,(1,1,1),22)):
    f=f'GZ_Bird_{n}_Sit_Body_BCR.tif'
    if not os.path.exists(B+f): shutil.copy2(A+f,B+f)
    a=np.asarray(Image.open(B+f)).astype(np.float32); c=a[...,:3]; l=c.mean(2,keepdims=True); g=1+(gain-1)*np.clip((140-l)/60,0,1)   # bright parts stay
    red=np.clip((c[...,:1]-c[...,1:3].max(2,keepdims=True)-18)/20,0,1); g=1+(g-1)*(1-red); a[...,:3]=np.clip(c*g*(1+(np.array(tint)-1)*(1-red)),0,255)
    glossy=a[...,3:]; a[...,3:]=np.clip(glossy+rough*np.clip((glossy-60)/40,0,1),0,250)   # eyes stay glossy
    Image.fromarray(a.round().astype(np.uint8)).save(A+f,compression='tiff_lzw'); print(n,Image.open(B+f).mode,a.shape)
