"""cut.py: single wing beats out of the recordings of whole flights -> sounds_flight/out/GZ_Bird_Wing{Small,Medium,Large}_NN.wav, mono 48 kHz, one beat each. The script of the flock plays one at every downstroke"""
import soundfile as sf,numpy as np,glob,os
from scipy import signal as S,ndimage as N
R=48000; os.makedirs('sounds_flight/out',exist_ok=True); [os.remove(f) for f in glob.glob('sounds_flight/out/GZ_*.wav')]
def beats(f,hp):
    x,r=sf.read(f); m=x.mean(1); c=[np.corrcoef(x[:,0],x[:,1])[0,1]]; m=x[:,np.argmax((x**2).sum(0))] if c[0]<.3 else m
    m=S.sosfiltfilt(S.butter(3,hp,'hp',fs=r,output='sos'),m); e=np.sqrt(N.uniform_filter1d(m*m,int(r*.02))+1e-14); E=N.gaussian_filter1d(e,r*.012); d=20*np.log10(E)
    pk,_=S.find_peaks(d,prominence=9,distance=int(r*.07)); out=[]
    for p in pk:
        a=max(p-int(.12*r),0); b=min(p+int(.16*r),len(m)-1); a=a+d[a:p].argmin(); b=p+d[p:b].argmin(); depth=d[p]-max(d[a],d[b]); 
        if d[p]>-38 and b-a>.05*r: out.append((depth,m[a:b].copy(),(p-a)/(b-a),os.path.basename(f)[:24]))
    return out
def shape(y,peak,slow,lp,tail):
    n=int(len(y)*slow); y=S.resample_poly(y,int(round(slow*100)),100); k=int(len(y)*peak); t=np.arange(len(y)); w=np.where(t<k,np.sin(np.clip(t/max(k*.8,1),0,1)*np.pi/2)**2,np.cos(np.clip((t-k)/(len(y)-k),0,1)**tail*np.pi/2)**2); y=y*w
    return S.sosfiltfilt(S.butter(2,lp,'lp',fs=R,output='sos'),y)
def air(n,peak,f0,f1,seed):      # the air that a big wing pushes: soft noise that swells with the stroke
    g=np.random.default_rng(seed).normal(size=n+4000); g=S.sosfiltfilt(S.butter(2,(f0,f1),'bp',fs=R,output='sos'),g)[2000:2000+n]; t=np.linspace(0,1,n); w=np.where(t<peak,(t/peak)**2,((1-t)/(1-peak))**1.7); return g*w/np.sqrt((g*g).mean())
SRC=dict(small='small_bird_f',large='large_bird_f')
def make(kind,src,hp,slow,lp,tail,mix,rms,count):
    B=[b for f in sorted(glob.glob('sounds_flight/src/*.wav')) if os.path.basename(f).startswith(src) for b in beats(f,hp)]; B.sort(key=lambda b:-b[0]); print(kind,len(B),'beats, clean ones',[round(b[0]) for b in B[:count]],[b[3] for b in B[:count]])
    for i,(dep,y,pk,f) in enumerate(B[:count]):
        s=slow[i%len(slow)]; y=shape(y,pk,s,lp,tail)
        if mix: n=int(R*mix[0]); z=np.zeros(max(n,len(y))); o=int(len(z)*.42-len(y)*pk); o=min(max(o,0),len(z)-len(y)); z[o:o+len(y)]=y/np.sqrt((y*y).mean()); y=z+air(len(z),.42,*mix[1:3],i)*mix[3]
        k=np.sort(np.abs(y))[-int(.05*R):]; q=np.sqrt((k*k).mean()); y=y/q*rms; y=np.tanh(y*1.0/.9)*.9 if abs(y).max()>.9 else y; h=int(.004*R); y[:h]*=np.linspace(0,1,h); y[-h:]*=np.linspace(1,0,h)
        sf.write(f'sounds_flight/out/GZ_Bird_Wing{kind}_{i+1:02d}.wav',y,R,subtype='PCM_16')
make('Small','small',260,(1,.94,1.06),9000,.8,None,.25,10)
make('Medium','small',130,(1.35,1.5,1.25),5500,.8,None,.25,10)
make('Large','large',55,(2.0,2.3,2.15),2600,.9,(.46,90,900,.55),.25,8)
for f in sorted(glob.glob('sounds_flight/out/*.wav')):
    x,_=sf.read(f); sp=abs(np.fft.rfft(x))**2; fr=np.fft.rfftfreq(len(x),1/R); c=np.cumsum(sp)/sp.sum(); print(os.path.basename(f)[8:-4],'%.0f ms'%(len(x)/48),'peak %.2f rms %.3f'%(abs(x).max(),np.sqrt((x*x).mean())),'half the energy below %d Hz, 90 %% below %d'%(fr[np.searchsorted(c,.5)],fr[np.searchsorted(c,.9)]))
