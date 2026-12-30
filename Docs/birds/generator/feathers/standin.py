"""stand-ins until the pictures are there: three drawn feathers on magenta, same layout as asked for in prompts.md"""
import numpy as np,sys
from PIL import Image
from kinds import *
N=1024
def feather(w,h,col,fluff,rng):
    y,x=np.mgrid[0:h,0:w]; t=1-y/h; u=(x/w-.5)*2          # t: 0 quill .. 1 tip
    prof=np.clip(np.sin(np.clip((t-.12)/.88,0,1)**.62*np.pi)**.55,0,1)*np.clip((t-.1)/.06,0,1); side=np.where(u<0,.62,.95)
    barb=(t-np.abs(u)*.16)*h/3.2; n=rng.random(4096); a=n[(barb.astype(int)+(u>0)*1999)%4096]
    edge=prof*side*(1-.10*a-fluff*.35*a*(1-t)); vane=np.clip((edge-np.abs(u))*w/3,0,1)
    split=(n[(barb/9).astype(int)%4096]>.93)&(np.abs(u)>.45*prof); vane=vane*(1-split)
    sh=np.clip((.035*(1-t)+.012-np.abs(u))*w/2,0,1); al=np.maximum(vane,sh)
    c=np.array(col,float)*(.80+.28*a[...,None])*(1-.25*np.abs(u)[...,None]); c=c*(1-sh[...,None])+np.array((205,190,165))*sh[...,None]; return c,al
for i,(k,v) in enumerate(KINDS.items()):
    rng=np.random.default_rng(i); im=np.zeros((N,N,3))+(255,0,255)
    for j,(w,h,f) in enumerate(((150,880,.2),(190,880,.2) if v[1]>.1 else (270,620,.6),(290,500,1.6))):
        c,a=feather(w,h,v[3][j],f,rng); x=int(N*(j+.5)/3-w/2); y=(N-h)//2; q=im[y:y+h,x:x+w]; im[y:y+h,x:x+w]=q*(1-a[...,None])+np.clip(c,0,255)*a[...,None]
    Image.fromarray(im.astype(np.uint8)).save(f'standin/feather_{k}.png')
im=np.zeros((N,N,3))+(255,0,255); rng=np.random.default_rng(99); y,x=np.mgrid[0:N,0:N]
for j in range(6):
    cx=N*(j%3+.5)/3; cy=N*(j//3+.5)/2; a=np.zeros((N,N))
    for q in range(90):
        an=rng.random()*6.283; L=rng.uniform(60,140); s=np.linspace(0,1,160); b=rng.uniform(-1,1); px=cx+np.cos(an+b*s)*L*s; py=cy+np.sin(an+b*s)*L*s
        for d in (0,1): np.maximum.at(a,(np.clip(py.astype(int)+d,0,N-1),np.clip(px.astype(int)+d,0,N-1)),.8-.5*s)
    from PIL import ImageFilter; a=np.asarray(Image.fromarray((a*255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(1.6)))/255*1.6; a=np.clip(a,0,1)[...,None]; im=im*(1-a)+(np.array((244,242,236)) if j<3 else np.array((176,176,178)))*a
Image.fromarray(im.astype(np.uint8)).save('standin/feather_down.png')
