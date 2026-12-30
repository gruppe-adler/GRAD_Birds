"""birdtex.py <crow_sit|crow|magpie_sit|magpie> : colour + roughness and normal + shade in the engine's packing"""
import sys,os,numpy as np
from PIL import Image,ImageDraw,ImageFilter
w=sys.argv[1]; src={'kestrel_sit':'kestrel','crow_sit':'crow','magpie_sit':'magpie','crow':'raven','magpie':'raven','chough':'raven','chough_sit':'crow'}[w]; D=f'../free/{src}/'; R=2048; Image.MAX_IMAGE_PIXELS=None; N='GZ_Bird_'+w.split('_')[0].capitalize()+('_Sit' if 'sit' in w else '')
o=lambda f:np.asarray(Image.open(D+f+'.png').convert('RGB').resize((R,R),Image.LANCZOS),float)/255
c=o('Color'); nm=o('Normal') if os.path.exists(D+'Normal.png') else np.dstack([c[...,0]*0+.5,c[...,0]*0+.5,c[...,0]*0+1]); r=o('Rough')[...,1] if os.path.exists(D+'Rough.png') else c[...,0]*0+.72; EY=eval(os.environ.get('EY','(.374,.446,.017)')); ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1)); g=c.mean(2,keepdims=True); print(w,'mean',c.mean((0,1)).round(3),'rough',r.mean().round(3))
if src=='raven':
    z=np.load('../free/raven/mesh.npz'); q=np.load(f'../free/raven/zones_{w}.npz'); U=z['U']
    def lay(v,b=2):
        m=Image.new('L',(R,R)); dr=ImageDraw.Draw(m)
        for k in np.flatnonzero(v>.02): dr.polygon([(u*R,(1-t)*R) for u,t in U[k]],fill=int(255*min(v[k],1)))
        return (np.asarray(m.filter(ImageFilter.MaxFilter(3)).filter(ImageFilter.GaussianBlur(b)),float)/255)[...,None]
    det=g/np.maximum(np.asarray(Image.fromarray((g[...,0]*255).astype('uint8')).filter(ImageFilter.GaussianBlur(40)),float)[...,None]/255,.03)      # feather detail without the large shading
    det=np.clip(det,.45,1.7); bk=np.array([.115,.116,.124])*(.95 if w=='magpie' else 1); c=bk*det
    beak=lay((q['y']>.135)*(q['z']<.108)*(q['L']<.03)*1.,1); c=c*(1-beak)+beak*np.array([.10,.10,.104])*np.clip(det,.7,1.3)
    if w=='chough': m=lay((q['leg']>.5)*(q['T']>.3)*1.,1); beak=np.maximum(beak*(lay((q["z"]<.083)*1.,1)),m); c=c*(1-beak)+beak*np.array([.42,.062,.042])*np.clip(det,.75,1.25)
    if w=='magpie':
        a,L,X,up,wg,d=q['a'],q['L'],q['X'],q['upper'],q['wing'],q['d']; tl=q['tail']*ss(-.10,-.13,a); tt=X
        # secondaries and coverts blue, tail green, hand white with black tips, shoulders and belly white
        for v,col in ((wg*ss(.10,.14,X)*ss(-.3,.2,up),(.085,.115,.185)),(tl*ss(-.3,.2,up),(.075,.135,.125))): m=lay(v,3); c=c*(1-m)+m*np.array(col)*det
        aw=q['aw']; hand=wg*ss(.27,.31,X)*(1-ss(.425,.455,X))*(1-ss(.075,.09,aw)); sh=wg*ss(.055,.07,X)*(1-ss(.115,.14,X))*ss(.0,.3,up)*ss(-.05,-.02,aw)*(1-ss(.06,.075,aw)); be=(1-wg)*(1-q['tail'])*(1-q['leg'])*ss(.005,.025,d)*(1-ss(.035,.055,a))*(q['y']<.1)
        for v,am in ((hand,.92),(sh,.95),(be,1)): m=lay(v,3)*am; c=c*(1-m)+m*np.array([.80,.79,.77])*np.clip(det,.72,1.12)
    r=np.clip(.52+(r-r.mean())*.5,.35,.8)
elif w=='kestrel_sit':      # stray colours of the scan (tips, underside) to brown, the whole bird a little warmer: a female
    odd=np.clip(np.maximum(c[...,2]-c[...,0]*.93,0)*14,0,1)+np.clip(np.maximum(c[...,0]-c[...,1]*1.75,0)*9,0,1)*(c[...,0]>.25)+np.clip(np.maximum(c[...,1]-c[...,0]*1.0,0)*14,0,1); odd=np.asarray(Image.fromarray((np.clip(odd,0,1)*255).astype('uint8')).filter(ImageFilter.MaxFilter(5)).filter(ImageFilter.GaussianBlur(2)),float)[...,None]/255
    c=c*(1-odd)+odd*np.clip(g,.12,.5)*np.array([1.18,.98,.80]); c=c*np.array([.99,.86,.72])
elif w in ('crow_sit','chough_sit'):
    m=c.mean((0,1)); c=g+(c-g)*.55; c=c*(.115/max(c.mean(),.01)); r=np.clip(r*.5+.27,.35,.8)
    if w=='chough_sit':      # red bill and legs
        z=np.load(D+'mesh.npz'); V,F,U=z['V'],z['F'],z['U']; q=-V[F].mean(1)/np.ptp(V,axis=0).max(); q[:,2]*=-1; m=Image.new('L',(R,R)); dr=ImageDraw.Draw(m)
        for k in np.flatnonzero(((q[:,1]>.402)&(q[:,2]>.2))|((q[:,2]<-.187)&(q[:,1]>-.12))): dr.polygon([(u*R,(1-t)*R) for u,t in U[k]],fill=255)
        h=(np.asarray(m.filter(ImageFilter.MaxFilter(5)).filter(ImageFilter.GaussianBlur(1.5)),float)/255)[...,None]; g2=c.mean(2,keepdims=True); c=c*(1-h)+h*np.array([.42,.062,.042])*np.clip(g2/.15,.6,1.2)
else:
    c=np.clip(c*1.08,0,.84); r=np.clip(r,.4,.85); z=np.load(D+'mesh.npz'); V,F,U=z['V'],z['F'],z['U']; m=Image.new('L',(R,R)); dr=ImageDraw.Draw(m); q=V[F].mean(1)/np.ptp(V,axis=0).max()      # the bright ring around the eye is not a magpie's
    for k in np.flatnonzero(np.hypot(abs(q[:,1])-EY[0],q[:,2]-EY[1])<EY[2]): dr.polygon([(u*R,(1-t)*R) for u,t in U[k]],fill=255)
    h=(np.asarray(m.filter(ImageFilter.MaxFilter(5)).filter(ImageFilter.GaussianBlur(2)),float)/255)[...,None]; l=c.max(2,keepdims=True); c=c*(1-h)+h*c*np.minimum(1,.14/np.maximum(l,.01))
put=lambda a,s:Image.fromarray((np.clip(a,0,1)*255+.5).astype('uint8'),'RGBA').save(f'out/{N}_Body_{s}.tif',compression='tiff_lzw')
put(np.dstack([c,r]),'BCR'); put(np.dstack([nm[...,0],1-nm[...,1],0*r,np.ones_like(r)]),'NMO')
Image.fromarray((np.clip(c,0,1)*255).astype('uint8')).save(D+(f'tone_{w}.png' if src=='raven' else 'tone.png')); print('ok',N,c.mean((0,1)).round(3))
