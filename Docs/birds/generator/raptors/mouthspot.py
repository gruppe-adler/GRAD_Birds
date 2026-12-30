"""mouthspot.py: a free place in every bird texture for the inside of the mouth -> mouthspot.json: u, v (up), radius"""
import json,glob,os,numpy as np,cv2
H=os.path.dirname(os.path.abspath(__file__)); os.chdir(H+'/..'); o={}
for f in sorted(glob.glob('work/bk/uv_*.npy')):
    n=os.path.basename(f)[3:-4]; u=np.load(f); R=1024; m=np.full((R,R),255,'u1'); u=u-np.floor(u.mean(1,keepdims=True)*0+np.floor(u.mean(1,keepdims=True)))
    for t in u: q=np.round(np.c_[t[:,0]*R,(1-t[:,1])*R]).astype('i4'); cv2.fillPoly(m,[q],0); cv2.polylines(m,[q],True,0,1)
    m[0]=m[-1]=0; m[:,0]=m[:,-1]=0; d=cv2.distanceTransform(m,cv2.DIST_L2,5); y,x=np.unravel_index(d.argmax(),d.shape); r=min(d.max()*.6,22); o[n]=[round((float(x)+.5)/R,5),round(1-(y+.5)/R,5),round(float(r)/R,5)]; print(n,'free',round(d.max()*2),'px of 2048, used radius',round(r*2),end=' | ')
json.dump(o,open(H+'/mouthspot.json','w'))
