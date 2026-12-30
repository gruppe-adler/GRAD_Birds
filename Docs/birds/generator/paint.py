"""Paints the plumage of the Afghan birds: the game's own bird textures give the feathers (photo detail), the colours are laid on by body part.
paint.py <species ...|all>  ->  tex/out/GZ_Bird_<name>_BCR.png and tex/prev_<name>.png"""
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import numpy as np, os
from PIL import Image, ImageFilter
S=__import__('os').environ['GZ_BIRDS']; R=1024
def ss(a,b,x): t=np.clip((x-a)/(b-a),0,1); return t*t*(3-2*t)
def blur(a,r): return np.asarray(Image.fromarray(a.astype('f4'),'F').filter(ImageFilter.GaussianBlur(r)),dtype='f8') if False else fblur(a,r)
def fblur(a,r):
    k=np.exp(-.5*(np.arange(-3*r,3*r+1)/r)**2); k/=k.sum(); p=np.pad(a,3*r,'edge')
    F=np.fft.rfft2(p); n=p.shape; K=np.zeros(n); K[0,:]=0
    g=np.zeros(n[0]); g[:3*r+1]=k[3*r:]; g[-3*r:]=k[:3*r]; h=np.zeros(n[1]); h[:3*r+1]=k[3*r:]; h[-3*r:]=k[:3*r]
    q=np.fft.irfft2(F*np.fft.fft(g)[:,None]*np.fft.rfft(h)[None,:],n); return q[3*r:-3*r,3*r:-3*r]
class Bird:
    def __init__(s,model):
        z=np.load(f'{S}/tex/{model}_bake.npz'); s.model=model; P=z['pos']; s.ok=np.isfinite(P[...,0]); s.isl=z['isl']; P=np.nan_to_num(P)
        s.x,s.y,s.z=P[...,0],P[...,1],P[...,2]; s.ax=abs(s.x); s.up=z['nor'][...,1]>0; s.ny=z['nor'][...,1]
        t={'pigeon':'Pigeon_Domestic_BCR','gull':'Larus_argentatus_BCR'}[model]; im=Image.open(f'{S}/tex/{t}.png'); im=Image.merge('RGBA',[c.resize((R,R),Image.LANCZOS) for c in im.split()])
        a=np.asarray(im).astype(float)/255; s.src=a[...,:3]; s.rough=a[...,3]; L=s.src@[.3,.59,.11]; s.L=L
        w=s.ok.astype(float)+1e-3; s.lo=fblur(L*w,14)/fblur(w,14); s.D=np.clip((L+.03)/(s.lo+.03),.45,1.7)
        s.sat=s.src.max(-1)-s.src.min(-1); s.T=np.zeros((R,R,3)); s.k=np.ones((R,R)); s.g=np.full((R,R),np.nan); I=lambda *n: np.isin(s.isl,n)
        if model=='pigeon':
            s.eye=I(98,99,100); s.beak=I(108,110)|((s.isl==111)&(s.z>.122)&(s.y<.1125)); s.leg=(I(40,41,42,43,44,45,122,123,124,125,126,127,128,129,130,131,132,133,134,135,136)&(s.y<.03))
            s.tail=((s.z<-.054)&(s.ax<.062)&(s.y<.0965)&(s.isl!=111)&~I(20,21,22,24,25,26,109))|I(3,14,48,53,54,64,65,69,70,85,87,88,93,96); s.wing=((s.ax>.034)&(s.y>.07)&(s.z<.06)&(s.isl!=111))&~s.tail|I(23,33,37,39,86,50,71,73,82,83,84,90,91,92,94,63,81,46,74)
            s.wing&=~s.tail; s.flight=I(50,71,73,82,83,90,91,92,94,63); s.prim=I(82,83,90,91,94,63); s.sec=s.flight&~s.prim; s.gcov=I(84,81,46); s.up=s.wing&~I(23,33,74); s.cov=I(37,39)|((s.isl==38)&(s.ax>.034)&(s.y>.112)); s.under=(I(23,33,74)|((s.isl==38)&(s.ax>.034)&(s.y<=.112))); s.up|=s.tail
        else:
            s.eye=I(82)|((s.ax<.03)&(s.y>.28)&(s.z>.172)&(s.z<.192)&(s.isl!=72)); s.beak=((s.isl==72)&(s.sat>.22)&(s.z>.19))|I(71); s.leg=I(77,78,79,4)|((s.y<.115)&(s.ax>.015)&(s.z<.05)&(s.z>-.04)&(s.isl!=76)&(s.isl!=70))
            s.tail=I(95,99,103,104,105,106,107,110); s.wing=I(86,87,88,91,92,94,117); s.flight=I(91,92)|(s.wing&(s.z<-.012)); s.prim=I(91,92); s.sec=s.flight&~s.prim
            s.cov=s.wing&~s.prim; s.gcov=s.cov&(s.z<.03); s.under=s.wing&s.up; s.up=~s.up
        if model=='pigeon': s.cov|=s.wing&~(s.cov|s.under|s.gcov|s.flight)
        s.body=s.ok&~(s.wing|s.tail|s.leg|s.beak|s.eye)
    def lay(s,c,m,k=None,g=None):
        m=np.clip(np.asarray(m,float),0,1); s.T=s.T*(1-m[...,None])+np.array(c)/255.*m[...,None]
        if k is not None: s.k=s.k*(1-m)+k*m
        if g is not None: s.g=np.where(m>.5,g,s.g)
    def eyes(s,iris):
        L=s.L; e=s.eye; s.T[e]=np.clip(s.src[e].mean(-1,keepdims=True)*np.array(iris)/110.,0,1); s.k[e]=0
    def done(s,name,gamma=1.):
        T=s.T**1.35; T=T+(s.T-T)*np.clip(1-s.T.max(-1,keepdims=True)*3,0,1); bad=s.ok&(s.T.max(-1)<=0)
        if bad.any(): print(name,'unpainted',bad.sum(),np.unique(s.isl[bad]))
        out=np.clip(T*(s.D[...,None]**s.k[...,None]),.012,.93); rough=np.where(np.isfinite(s.g),s.g,s.rough)
        a=np.dstack([out,rough]); a=fill(a,s.ok); im=Image.fromarray((a*255+.5).astype('u1'),'RGBA'); os.makedirs(S+'/tex/out',exist_ok=True); im.save(f'{S}/tex/out/GZ_Bird_{name}_BCR.png'); preview(s,a,name)
def fill(a,ok):
    """grow the colours past the edge of the islands, for the mips"""
    a=a.copy(); w=ok.astype(float); 
    for r in (2,5,12,30):
        W=fblur(w,r); f=np.dstack([fblur(a[...,c]*w,r) for c in range(a.shape[2])])/np.maximum(W,1e-6)[...,None]; m=(w==0)&(W>.02); a[m]=f[m]; w=np.where(m,1,w)
    a[w==0]=a[ok].mean(0); return np.clip(a,0,1)
def alpha(model): return np.asarray(Image.open(f'{S}/tex/{ {"pigeon":"Pigeon_A","gull":"Larus_argentatus_A"}[model]}.png').convert('L').resize((R,R)))/255
def preview(s,a,name):
    op=alpha(s.model)>.5; m=s.ok&op; P=np.stack([s.x,s.y,s.z],-1)[m]; N=np.load(f'{S}/tex/{s.model}_bake.npz')['nor'][m]; C=a[...,:3][m]; views=[]
    if s.model=='pigeon': P=np.vstack([P]); 
    ext=.36 if s.model=='pigeon' else .8
    for u,v,d,sg in ((0,2,1,1),(0,2,1,-1),(2,1,0,1)):   # above, below, side
        W=620; H=430; sc=W/(2*ext) if d==1 else W/(ext*1.15); cx=P[:,u].mean() if d==0 else 0; cy=(P[:,v].min()+P[:,v].max())/2
        dep=P[:,d]*sg; o=np.argsort(dep); img=np.full((H,W,3),(.55,.66,.78)); 
        for dx in range(2 if d==1 else 3):
            for dy in range(2 if d==1 else 3):
                px=(W/2+(P[:,u]-cx)*sc).astype(int)+dx; py=(H/2-(P[:,v]-cy)*sc).astype(int)+dy; g=(px>=0)&(px<W)&(py>=0)&(py<H); g=g[o]; q=o[g]
                sh=.72+.28*np.clip(abs(N[q]@np.array([.2,.8*(sg if d==1 else 1),.35])),0,1); img[py[q],px[q]]=C[q]*sh[:,None]
        views.append(img)
    Image.fromarray((np.hstack(views)*255).clip(0,255).astype('u1')).save(f'{S}/tex/prev_{name}.png')

def dove():
    b=Bird('pigeon'); x,y,z,ax=b.x,b.y,b.z,b.ax
    b.lay((172,138,128),b.body); b.lay((150,108,82),b.body*ss(.098,.112,y)*(1-ss(.045,.062,z)),1.4); b.lay((226,218,210),b.body*(1-ss(-.012,.028,z))*(1-ss(.07,.09,y)))
    neck=b.body*np.exp(-((z-.066)/.011)**2)*(1-ss(.104,.116,y)); b.lay((92,52,40),neck*.8*ss(.95,1.05,b.D)); b.lay((186,140,110),neck*.5*(1-ss(.95,1.05,b.D)))
    b.lay((152,108,80),b.cov,1.2); b.lay((128,138,154),(b.cov|b.gcov)*ss(.075,.115,ax)); b.lay((150,110,84),b.gcov*(1-ss(.075,.115,ax))); b.lay((128,112,104),b.sec); b.lay((66,58,56),b.prim)
    b.lay((140,146,158),b.under); b.lay((60,56,56),b.under&(b.isl==74),.7)
    b.lay((132,106,90),b.tail); o=b.tail*ss(.006,.016,ax); b.lay((44,42,44),o); b.lay((232,228,224),o*(1-ss(-.128,-.112,z))); b.lay((168,72,78),b.leg); b.lay((54,48,50),b.beak); b.eyes((60,30,24)); b.done('Dove')
def crow(name='Crow',beak=(26,26,28),leg=(28,27,29),black=(33,33,38)):
    b=Bird('pigeon'); b.lay(black,b.ok,.75,.62); b.lay((30,31,40),(b.wing&b.up)|b.tail,.8,.58); b.lay((40,40,45),b.under,.8,.62); b.lay(beak,b.beak,.35,.42); b.lay(leg,b.leg,.5,.55); b.eyes((26,20,16)); b.done(name)
def chough(): crow('Chough',(196,44,28),(200,52,34),(30,30,35))
def magpie():
    b=Bird('pigeon'); x,y,z,ax=b.x,b.y,b.z,b.ax; k=(27,27,32)
    b.lay(k,b.ok,.7,.6); w=(236,234,229); b.lay(w,b.body*(1-ss(.026,.036,z+(y-.07)*.35))*(1-ss(.078,.088,y))*ss(-.074,-.06,z),.6,.7)
    b.lay(w,b.cov*(1-ss(.085,.1,ax))*ss(-.012,.0,z),.6,.7); b.lay((30,52,92),(b.sec|b.gcov)&b.up,.8,.5); b.lay((26,58,66),b.tail&b.up,.8,.48); b.lay((30,30,36),b.tail&~b.up,.7)
    b.lay(w,b.prim*np.exp(-((ax-.2)/.045)**4),.6,.7); b.lay((44,44,48),b.under,.7); b.lay(w,(b.isl==74)*ss(.13,.15,ax)*(1-ss(.2,.215,ax)),.6); b.eyes((26,20,16)); b.done('Magpie')
def sparrow():
    b=Bird('pigeon'); x,y,z,ax=b.x,b.y,b.z,b.ax
    b.lay((168,158,146),b.body); b.lay((206,200,190),b.body*(1-ss(.055,.08,y))); b.lay((146,104,68),b.body*ss(.1,.112,y)*(1-ss(.055,.07,z)),2.4); b.lay((58,42,32),b.body*ss(.104,.114,y)*(1-ss(.045,.06,z))*(1-ss(.86,.97,b.D)),1.)
    h=b.body*ss(.074,.082,z); b.lay((204,196,184),h,.6); b.lay((112,64,42),h*ss(.1185,.1225,y+(.1-z)*.18),.9); b.lay((30,26,25),h*np.exp(-(((z-.088)/.006)**2+((y-.109)/.0055)**2)),.5); b.lay((28,24,23),b.body*ss(.07,.084,z)*(1-ss(.094,.101,y))*(1-ss(.009,.014,ax)),.5)
    b.lay((132,88,56),b.cov,2.2); b.lay((226,218,204),b.cov*np.exp(-((z+.004)/.0045)**2)*(ax<.15),.5); b.lay((112,82,58),b.gcov,1.7); b.lay((104,78,58),b.sec,1.3); b.lay((82,64,50),b.prim,1.2); b.lay((150,138,126),b.under); b.lay((92,72,56),b.tail,1.2)
    b.lay((172,128,108),b.leg); b.lay((38,34,34),b.beak); b.eyes((36,24,18)); b.done('Sparrow')
def roller():
    b=Bird('pigeon'); x,y,z,ax=b.x,b.y,b.z,b.ax
    b.lay((108,158,170),b.body,.9); b.lay((138,178,184),b.body*ss(.07,.085,z)*(1-ss(.1,.108,y))); b.lay((158,106,74),b.body*ss(.1,.112,y)*(1-ss(.055,.07,z))*ss(-.06,-.05,z),1.2); b.lay((54,72,132),b.body*(1-ss(-.066,-.056,z))*ss(.085,.095,y))
    b.lay((160,108,76),b.cov*(1-ss(.055,.075,ax)),1.2); b.lay((64,80,142),b.cov*ss(.055,.075,ax)*ss(.022,.032,z)); b.lay((116,164,182),b.cov*ss(.055,.075,ax)*(1-ss(.022,.032,z))); b.lay((116,164,182),b.gcov); b.lay((46,56,96),b.sec,.8); b.lay((34,38,66),b.prim,.8)
    b.lay((110,154,178),b.under); b.lay((62,78,126),b.under&(b.isl==74),.8); b.lay((82,122,154),b.tail); b.lay((82,104,98),b.tail*(1-ss(.006,.012,ax))*b.up); b.lay((186,150,84),b.leg); b.lay((40,38,40),b.beak); b.eyes((60,36,22)); b.done('Roller')
def swallow():
    b=Bird('pigeon'); x,y,z,ax=b.x,b.y,b.z,b.ax; k=(30,34,56)
    b.lay(k,b.ok,.7,.58); b.lay((230,212,188),b.body*(1-ss(.045,.055,z))*(1-ss(.084,.096,y)),.7,.7); b.lay((128,50,32),b.body*ss(.083,.09,z)*(1-ss(.1,.106,y)),.6,.7); b.lay((128,50,32),b.body*ss(.1145,.119,z)*ss(.111,.116,y),.6,.7)
    b.lay((40,40,50),b.flight,.8,.62); b.lay((224,204,178),b.under&(b.isl!=74),.7,.7); b.lay((72,68,72),b.under&(b.isl==74),.8,.6); b.lay((36,40,62),b.tail,.7); b.lay((226,222,214),b.tail*np.exp(-((z+.128)/.007)**2)*(ax>.008),.4); b.lay((44,34,32),b.leg); b.lay((26,25,27),b.beak); b.eyes((26,20,16)); b.done('Swallow')
def kestrel():
    b=Bird('pigeon'); x,y,z,ax=b.x,b.y,b.z,b.ax; r=(178,104,62)
    b.lay((220,190,150),b.body,.9); b.lay((84,56,40),b.body*(1-ss(.72,1.02,b.D))*(1-ss(.066,.08,z))*(1-ss(.098,.106,y))*.65,.9); b.lay(r,b.body*ss(.099,.111,y)*(1-ss(.055,.07,z)),1.4); h=b.body*ss(.07,.084,z); b.lay((134,138,148),h*ss(.1,.108,y)); b.lay((226,206,176),h*(1-ss(.1,.108,y)),.6)
    b.lay((62,58,62),h*np.exp(-((z-.1025)/.0035)**2)*(1-ss(.109,.113,y))*ss(.006,.009,ax)*ss(.092,.097,y),.6); b.lay(r,b.cov,1.); sp=np.where(b.isl==84,1-ss(.55,.8,b.L/np.maximum(fblur(b.L,40),.05)),.8*(1-ss(.86,.97,b.D))); b.lay((48,36,32),(b.cov|b.gcov)*sp,.5); b.lay(r,b.gcov*(1-ss(.1,.13,ax))*(1-sp),1.); b.lay((66,52,46),b.gcov*ss(.1,.13,ax)); b.lay((150,92,60),b.sec*(1-ss(.08,.1,ax)),1.1); b.lay((66,52,46),b.sec*ss(.08,.1,ax)); b.lay((58,48,44),b.prim)
    b.lay((222,206,182),b.under,1.3); b.lay((186,172,154),b.under&(b.isl==74),1.5); b.lay((142,146,156),b.tail); b.lay((36,34,36),b.tail*np.exp(-((z+.118)/.011)**4),.6); b.lay((226,222,216),b.tail*(1-ss(-.145,-.133,z)),.6); b.lay((212,168,44),b.leg); b.lay((74,82,96),b.beak); b.lay((214,176,52),b.beak*(1-ss(.119,.123,z)),.5); b.eyes((30,22,18)); b.done('Kestrel')
def chukar():
    b=Bird('pigeon'); x,y,z,ax=b.x,b.y,b.z,b.ax
    b.lay((158,150,146),b.body); b.lay((164,136,114),b.body*ss(.098,.112,y)*(1-ss(.045,.062,z)),1.2); b.lay((216,184,142),b.body*(1-ss(.0,.03,z))*(1-ss(.062,.082,y)))
    fl=b.body*ss(.06,.068,y)*(1-ss(.094,.101,y))*(1-ss(.012,.022,z))*ss(-.05,-.042,z); b.lay((226,212,186),fl,.6); ph=(z+.05)/.0092%1; b.lay((38,32,32),fl*(ph<.24),.5); b.lay((140,78,50),fl*(ph>.24)*(ph<.42),.6)
    h=b.body*ss(.076,.082,z); b.lay((232,222,206),h*(1-ss(.111,.115,y)),.5); b.lay((154,148,146),h*ss(.114,.119,y)); d=abs(y-(.113+(z-.1)*.25)); line=np.where(z>.082,np.exp(-(d/.0028)**2),0); b.lay((26,24,26),b.body*line*(z<.118),.4); b.lay((26,24,26),b.body*np.exp(-((z-.079-(y-.09)*.15)/.0036)**2)*(y<.114),.4)
    b.lay((160,138,120),b.cov|b.gcov,1.2); b.lay((134,114,100),b.sec); b.lay((88,74,66),b.prim); b.lay((150,140,130),b.under); b.lay((150,136,126),b.tail); b.lay((160,96,62),b.tail*ss(.008,.016,ax)); b.lay((204,58,42),b.leg); b.lay((206,48,36),b.beak); b.eyes((70,30,22)); b.done('Chukar')
def vulture():
    b=Bird('gull'); x,y,z,ax=b.x,b.y,b.z,b.ax
    b.lay((142,112,82),b.body,1.5); b.lay((124,96,70),b.body*(1-ss(.2,.24,y))*(1-ss(.02,.09,z)),1.5); b.lay((196,184,166),b.body*ss(.085,.115,z),1.1); b.lay((138,109,80),b.cov&b.up,1.6); b.lay((168,140,106),b.cov&~b.up,1.4); b.lay((112,90,68),b.wing*(1-ss(.0,.05,z))*.7,1.3); fl=np.where(b.prim|(b.isl==94)|(b.isl==88),1,b.wing*(1-ss(-.04,.012,z-(b.D-1)*.05))); b.lay((54,45,40),fl,1.1); b.lay((52,44,40),b.tail,1.1)
    b.lay((124,116,102),b.beak,.6); b.lay((112,108,104),b.leg); b.eyes((70,52,30)); b.done('Vulture')
def eagle():
    b=Bird('gull'); x,y,z,ax=b.x,b.y,b.z,b.ax
    b.lay((84,62,46),b.body,1.5); b.lay((168,122,72),b.body*ss(.09,.13,z)*ss(.22,.25,y),1.3); b.lay((88,66,48),b.cov,1.5); b.lay((120,94,66),b.cov*np.exp(-((z-.045)/.02)**2)*b.up,1.4); fl=np.where(b.prim|(b.isl==94)|(b.isl==88),1,b.wing*(1-ss(-.04,.012,z-(b.D-1)*.05))); b.lay((58,46,38),fl,1.1); b.lay((92,82,74),fl*b.under*.8,1.2); b.lay((74,60,50),b.tail,1.1); b.lay((44,36,32),b.tail*(1-ss(-.3,-.28,z)))
    b.lay((60,60,66),b.beak,.6); b.lay((208,168,52),b.beak*(1-ss(.2,.212,z)),.5); b.lay((206,166,56),b.leg); b.eyes((90,60,26)); b.done('Eagle')
ALL=dict(Dove=dove,Crow=crow,Chough=chough,Magpie=magpie,Sparrow=sparrow,Roller=roller,Swallow=swallow,Kestrel=kestrel,Chukar=chukar,Vulture=vulture,Eagle=eagle)
if __name__=='__main__':
    for n in (ALL if sys.argv[1:]==['all'] else sys.argv[1:]): ALL[n]()
