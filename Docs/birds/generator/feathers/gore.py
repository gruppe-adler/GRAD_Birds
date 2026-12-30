"""gore.py : flesh and blood of the burst and hit effects of GRAD Birds, written into the finished .ptc files (run after install.py fx). All sizes are here."""
import os,re,sys,json,random
A=os.environ['GZ_ADDON']+'/'; F='Particles/Animals/Feathers/'; G=os.path.dirname(os.path.abspath(__file__))+'/guids.json'
g=json.load(open(G)); rnd=random.SystemRandom()
def gid(k):
    if k not in g: g[k]='6B2F%012X'%rnd.getrandbits(48); json.dump(g,open(G,'w'),indent=1)
    return g[k]
MASS=dict(Vulture=8,BeardedVulture=6,Eagle=4.5,Chukar=.55,Chough=.3,Crow=.5,Magpie=.22,Dove=.15,Pigeon=.3,Roller=.15,Sparrow=.028,Swallow=.02,Kestrel=.2,KestrelMale=.2)
# the game's materials let the sky through: thin dark blood in front of it looked blue. The same pictures, but dense
BASE='Particle {\n Color 1 1 1 1\n AlbedoMap "%s"\n NormalMap "%s"\n Diffuse 1 1 1 1\n Ambient 0.5 0.5 0.5 1\n AlphaMul %g\n ReceiveShadow 1\n ReceiveProbesLighting 1\n ReceiveLights 1\n TileU %d\n%s Softness 0.05\n CameraBlendFar 0.2\n}\n'
MATS={'GZ_Blood_Mist':BASE%('{EB15A199201356F4}Particles/_Textures/Blood_splatters_02_BCA.edds','{1320D9900342F1D0}Particles/_Textures/2x2_sphere_N.edds',3,2,' TileV 2\n'),
      'GZ_Blood_Streak':BASE%('{16104BEEB304F46E}Particles/_Textures/Blood_squirt_01_BCA.edds','{5A67EEB7E9758F16}Particles/_Textures/1x1_blank_N.edds',3,3,'')}
# the game's stains are as smooth as a mirror (roughness 0.02): the blue sky in them made the blood lilac. The same shapes, dark red and nearly dry
STAIN='''MatPBRDecal {
 Color 0.075 0.003 0.0025 1
 SpecularIBL 0.1 0.1 0.1 1
 RoughnessScale 0.95
 AlphaTest 0.1
 AlphaMul %g
 BlendMode AlphaBlend
 OpacityMap "{628EF85E2F77EA4A}Assets/Decals/Blood/Data/BloodStains_01_A.edds"
 GlobalMapsUVTransform MatUVTransform "{5F26D217FE30AFE4}" {
  TilingU %g
  TilingV %g
  OffsetU %g
  OffsetV %g
 }
}
'''
MATS.update(GZ_Blood_StainA=STAIN%(3.071,.42,.53,.01,.029),GZ_Blood_StainB=STAIN%(3.006,.42,.53,.447,.029),GZ_Blood_StainSmall=STAIN%(4.196,.4,.4,.453,-.402))
def w(p,t): open(A+p,'w',encoding='utf8',newline='\n').write(t)
for n,t in MATS.items():
    p=F+n+'.emat'; w(p,t); m=open(A+'Assets/Animals/Birds/Feathers/GZ_Feather_Down.emat.meta',encoding='utf8').read(); w(p+'.meta',re.sub(r'Name "[^"]*"','Name "{%s}%s"'%(gid(p),p),m,count=1))
MIST='0 0.17 0.005 0.004 1 0.12 0.004 0.003'; DROP='0 0.3 0.01 0.008 1 0.24 0.008 0.007'; STREAK='0 0.16 0.005 0.004 1 0.1 0.003 0.003'; SOLID='0 1 1 1'   # it shrinks away: half transparent dark red looks blue in front of the sky
FEATHERS=dict(wing=lambda kg:8,body=lambda kg:26,small=lambda kg:40,down=lambda kg:40)      # fewer than before: they hid the flesh
def put(e,**k):
    for a,b in k.items():
        if a in('Color','Alpha','Size'): e,n=re.subn(r'(   %s \{\r?\n    )[^\r\n]*'%a,lambda m:m[1]+b,e)
        else: e,n=re.subn(r'(?m)^(   %s )[^\r\n]*'%a,lambda m:m[1]+str(b),e)
        assert n==1,(a,n)
    return e
def change(name,kg,hit):
    p=A+F+name+'.ptc'; t=open(p,encoding='utf8',newline='').read(); q=re.split(r'(?=^  EmitterDef )',t,flags=re.M); m=min(max(kg**.4,.45),2.1); b=min(m,1.4) if kg<2 else .8
    s=min(max(.033*kg**(1/3),.012),.06); L=.2 if hit else min(max(.32*kg**(1/3),.10),.42)*.85; v=.8 if hit else 1.25; N=lambda x:max(1,round(x)); f='%.3g'
    for i,e in enumerate(q):
        k=re.match(r'  EmitterDef (\w+)',e); k=k and k[1]
        if k and k[:6]=='flesh_':
            c={'a':(22,1.3),'b':(18,1.6),'c':(8,1.4)}[k[6]]; e=put(e,MaxNum=N(c[0]*m),SizeMultiplier=f%(s*c[1]*10),SizeRND=f%(s*c[1]*10*.9),Velocity=1.2,VelocityRND=4.4,LodMax=2)
        if k=='blood_cloud': e=put(e,MaxNum=N((6 if hit else 16)*b),SizeMultiplier=f%(L*1.2),SizeRND=f%(L*1.0),Color=MIST,Alpha=SOLID,Material='"{%s}%s"'%(gid(F+'GZ_Blood_Mist.emat'),F+'GZ_Blood_Mist.emat'),ConeAngle='360 0 360',Velocity=f%(.2*v),VelocityRND=f%(1.7*v),AirResistance=5,Lifetime=.4,LifetimeRND=.35,Size='0 0.35 0.3 1 0.6 0.9 1 0')
        if k=='blood_streaks': e=put(e,MaxNum=N((6 if hit else 14)*b),SizeMultiplier=f%(L*.45),SizeRND=f%(L*.6),Color=STREAK,Alpha=SOLID,Material='"{%s}%s"'%(gid(F+'GZ_Blood_Streak.emat'),F+'GZ_Blood_Streak.emat'),ConeAngle='360 0 360',Velocity=f%(.6*v),VelocityRND=f%(2.0*v),Lifetime=.35,LifetimeRND=.3,Size='0 0.2 0.35 0.9 0.65 0.8 1 0')
        if k=='blood_drops': e=put(e,MaxNum=N((26 if hit else 60)*b),ConeAngle='360 0 360',SizeMultiplier=.007,SizeRND=.013,Color=DROP,Alpha=SOLID,Velocity=f%(1.6*v),VelocityRND=f%(4.4*v))
        if k in FEATHERS: e=put(e,MaxNum=FEATHERS[k](kg))
        if k: e=re.sub(r'(?m)^(   EmittingTime )[^\r\n]*',r'\g<1>0.1',e); e=re.sub(r'(?m)^(   BirthRate )[^\r\n]*',r'\g<1>50000',e)      # 0.02 s was as long as one picture: most of it was never born
        q[i]=e
    open(p,'w',encoding='utf8',newline='').write(''.join(q))
for k,kg in MASS.items(): change('GZ_Feathers_%s_Burst'%k,kg,False)
change('GZ_Blood_Hit',.28,True); print(len(MASS)+1,'effects')
