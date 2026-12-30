"""ElevenLabs downloads -> mono samples without background noise.  soundclean.py [out]
noise print from the quiet frames of each file, soft spectral gate, then real silence outside the call"""
import glob,os,sys,re,json,numpy as np,soundfile as sf
from scipy.signal import stft,istft,butter,sosfiltfilt
from scipy.ndimage import uniform_filter,maximum_filter1d,gaussian_filter1d,label
OUT=sys.argv[1] if len(sys.argv)>1 else 'work/sounds_clean'; os.makedirs(OUT,exist_ok=True); [os.remove(f) for f in glob.glob(OUT+'/*.wav')]
# start of the download name: (new name, low cut Hz, loudest 50 ms in dBFS, gate for the ends dB below the loudest, longest gap kept s)
K={'Eurasian_tree':('Sparrow_Chirp',1200,-22,34,.9),'Tree_sparrows':('Sparrow_Chatter',1200,-22,40,2),'Barn_swallow_singing':('Swallow_Song',1200,-22,40,2),'Barn_swallow_flight':('Swallow_Call',1200,-22,28,.5),
 'Laughing_dove':('Dove_Coo',140,-22,32,.9),'European_roller':('Roller_Call',350,-22,34,.5),'Red-billed':('Chough_Call',350,-22,32,.5),'Common_kestrel':('Kestrel_Call',1200,-22,34,.5),
 'Chukar':('Chukar_Rally',350,-22,36,1.2),'Partridge':('Chukar_Flush',90,-18,34,.6),'Golden_eagle':('Eagle_Call',600,-22,34,1.2),'Griffon':('Vulture_Feed',230,-22,30,1.5),
 'Bearded':('BeardedVulture_Call',500,-22,26,.12),'Large_':('BigWings',70,-18,34,.9)}
db=lambda v:20*np.log10(np.maximum(v,1e-9)); cnt={}; rec=[]
for f in sorted(glob.glob('sounds/*.wav'),key=lambda f:(os.path.basename(f).split('#')[0],f.rsplit('-',1)[1])):
    b=os.path.basename(f); k=next(q for q in K if b.startswith(q)); name,lo,level,end,gap=K[k]; x,sr=sf.read(f,always_2d=True)
    l,r=x[:,0],x[:,-1]; m=(l+r)/2; x=m if (m**2).mean()>.35*max((l**2).mean(),(r**2).mean()) else (l if (l**2).mean()>(r**2).mean() else r)     # sides that cancel out: take the louder one
    x=np.r_[np.zeros(sr//4),x,np.zeros(sr//4)]; x=sosfiltfilt(butter(4,lo,'high',fs=sr,output='sos'),x)
    fr,t,Z=stft(x,sr,nperseg=1024,noverlap=768); P=np.abs(Z)**2; e=P.sum(0); real=(t>.29)&(t<t[-1]-.29); q=e[real]; quiet=real&(e<=np.quantile(q[q>q.max()*1e-9],.18))
    N=np.median(P[:,quiet],1)*1.44; N=gaussian_filter1d(N,2); S=uniform_filter(P,(3,3)); snr=S/np.maximum(N[:,None],1e-16)
    G=np.clip((10*np.log10(np.maximum(snr,1e-9))-7)/9,0,1)**1.5; G=uniform_filter(maximum_filter1d(G,3,1),(3,3)); _,y=istft(Z*G,sr,nperseg=1024,noverlap=768); y=y[:len(x)]
    n=sr//100; env=db(np.sqrt(np.maximum(uniform_filter(np.r_[y,np.zeros(n)]**2,n*2),0)))[:len(y)]; on=env>env.max()-end; g=int(gap*sr)      # calls and the gaps inside them
    i=np.flatnonzero(on); parts=np.split(i,np.flatnonzero(np.diff(i)>g)+1); best=max(parts,key=lambda p:(10**(env[p]/10)).sum()); a,z=max(best[0]-n,0),min(best[-1]+4*n,len(y))
    near=maximum_filter1d((env[a:z]>env.max()-end-6).astype(float),int(.05*sr)); near=gaussian_filter1d(near,.006*sr); c=y[a:z]*np.clip(near,0,1)
    w=np.ones(len(c)); u,v=int(.004*sr),int(.035*sr); w[:u]=np.linspace(0,1,u); w[-v:]=np.linspace(1,0,v)**2; c=c*w; e5=np.sqrt(np.maximum(uniform_filter(c**2,sr//20),0)).max(); c=c*10**((level-db(e5))/20); pk=np.abs(c).max()
    if pk>.7: c=c*.7/pk
    cnt[name]=cnt.get(name,0)+1; o=f'GZ_Bird_{name}_{cnt[name]:02d}.wav'; sf.write(f'{OUT}/{o}',c.astype('f4'),sr,subtype='PCM_16')
    rec.append((o,b)); print(f'{o:36s} {len(c)/sr:4.2f}s peak {db(np.abs(c).max()):5.1f} noise below call {env.max()-10*np.log10(max(N.sum(),1e-12))+0:5.1f} dB  parts {len(parts)}  <- {b[:42]}')
json.dump(rec,open(OUT+'/sources.json','w'),indent=0)
