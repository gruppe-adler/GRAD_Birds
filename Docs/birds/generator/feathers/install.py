"""install.py tex|mat|fbx|fx : feathers into the addon, in this order, with tools/rebuild.py after each"""
# SizeRND and VelocityRND are ADDED to the value, not a share of it (measured 2026-12-29)
import os,sys,shutil,json,random,re
from kinds import *
A=os.environ['GZ_ADDON']+'/'; W=os.path.dirname(os.path.abspath(__file__))+'/'; G=W+'guids.json'
D='Assets/Animals/Birds/Feathers/'; P='Prefabs/Animals/Birds/Feathers/'; F='Particles/Animals/Feathers/'; [os.makedirs(A+x,exist_ok=True) for x in (D,P,F)]
g=json.load(open(G)) if os.path.exists(G) else {}; rnd=random.SystemRandom()
def gid(k):
    if k not in g: g[k]='6B2F%012X'%rnd.getrandbits(48); json.dump(g,open(G,'w'),indent=1)
    return g[k]
R=lambda k:'"{%s}%s"'%(gid(k),k)
T=lambda p:open(A+p,encoding='utf-8').read()
def w(p,t): open(A+p,'w',encoding='utf-8',newline='\n').write(t)
def meta(src,new): t=T(src+'.meta'); w(new+'.meta',re.sub(r'Name "\{\w+\}[^"]*"','Name '+R(new),t,count=1))
S='Assets/Animals/Birds/'; mode=sys.argv[1]; only=[FLOCK[k] for k in sys.argv[2:] if k!='down'] or list(FLOCK.values())
if mode=='tex':
    for K in only:
        n=D+'GZ_Feather_'+K; meta(S+'Droppings/GZ_Dropping_White_BCR.edds',n+'_BCR.edds'); meta(S+'Droppings/GZ_Dropping_White_A.edds',n+'_A.edds')
        for q in ('BCR','A'): shutil.copyfile(f'{W}out/GZ_Feather_{K}_{q}.tif',f'{A}{n}_{q}.tif')
    n=D+'GZ_Feather_Down_BCA'; meta('Particles/_Materials/Fluid/T_GZ_Water_Wake_8x8_BCA.edds',n+'.edds'); shutil.copyfile(W+'out/GZ_Feather_Down_BCA.png',A+n+'.png')
if mode=='mat':
    for K in only:
        n=D+'GZ_Feather_'+K; meta(S+'Droppings/GZ_Dropping_White.emat',n+'.emat')
        w(n+'.emat','MatPBRBasic {\n Color 1 1 1 1\n Cull none\n AlphaTest 0.4\n MetalnessScale 0\n RoughnessScale 1\n BCRMap %s\n OpacityMap %s\n}\n'%(R(n+'_BCR.edds'),R(n+'_A.edds')))
    n=D+'GZ_Feather_Down.emat'; meta('Particles/_Materials/Fluid/GZ_Water_Wake.emat',n)
    w(n,'Particle {\n Color 1 1 1 1\n AlbedoMap %s clampu clampv\n NormalMap "{5A67EEB7E9758F16}Particles/_Textures/1x1_blank_N.edds"\n ReceiveShadow 1\n ReceiveProbesLighting 1\n ReceiveLights 1\n TileU 3\n TileV 2\n Softness 0.05\n CameraBlendFar 0.2\n}\n'%R(D+'GZ_Feather_Down_BCA.edds'))
if mode=='fbx':
    x=T(S+'Bone/GZ_Bone_Sheep.xob.meta')
    for c in 'ABC':
        n=D+'GZ_Feather_'+c; t=re.sub(r'Name "\{\w+\}[^"]*"','Name '+R(n+'.xob'),x,count=1).replace('SourceMaterial "GZ_Bone_Sheep"','SourceMaterial "GZ_Feather"'); t=re.sub(r'AssignedMaterial "[^"]*"','AssignedMaterial '+R(D+'GZ_Feather_Crow.emat'),t)
        i=t.index('   MeshParams {'); j=t.index('   Common TXOCommonClass'); t=t[:i]+t[j:]; assert 'Bone' not in t; w(n+'.xob.meta',t); shutil.copyfile(f'{W}out/GZ_Feather_{c}.fbx',f'{A}{n}.fbx')
if mode=='flesh':      # materials, metas, models and prefabs of the pieces of meat; textures and blood stay in the game's own files
    n=D+'GZ_Flesh.emat'; meta(S+'Droppings/GZ_Dropping_White.emat',n)
    w(n,'MatPBRBasic {\n Color 0.25 0.085 0.075 1\n SurfaceProperties "{DA94EA1EF2914EB7}Common/Materials/Game/flesh.gamemat"\n RoughnessScale 0.45\n BCRMap "{2FF4FEE4A9E5DB32}Assets/Items/Food/Data/MeatLeg_01_BCR.edds"\n NMOMap "{90553284BFA300A7}Assets/Items/Food/Data/MeatLeg_01_N.edds"\n}\n')
    for c in 'ABC':
        n=D+'GZ_Flesh_'+c; t=T(D+f'GZ_Feather_{c}.xob.meta'); i=t.find('   MeshParams {'); t=t if i<0 else t[:i]+t[t.index('   Common TXOCommonClass'):]; t=re.sub(r'Name "\{\w+\}[^"]*"','Name '+R(n+'.xob'),t,count=1).replace('SourceMaterial "GZ_Feather"','SourceMaterial "GZ_Flesh"'); t=re.sub(r'AssignedMaterial "[^"]*"','AssignedMaterial '+R(D+'GZ_Flesh.emat'),t); assert 'Feather_' not in t
        w(n+'.xob.meta',t); shutil.copyfile(f'{W}out/GZ_Flesh_{c}.fbx',f'{A}{n}.fbx')
        e=f'{P}GZ_Flesh_{c}.et'; meta('Prefabs/Animals/Birds/GZ_SwallowNest_A.et',e); w(e,'GenericEntity {\n ID "%s"\n components {\n  MeshObject "{%s}" {\n   Object %s\n  }\n }\n}\n'%(gid(e+'#id'),gid(e+'#mesh'),R(n+'.xob')))
def em(name,**p): return '  EmitterDef %s {\n%s  }\n'%(name,''.join('   %s %s\n'%(k,v) for k,v in p.items()))
CURVE=lambda *q:'{\n    '+' '.join('%g'%v for v in q)+'\n   }'
def feather(name,pre,size,n,**o):
    p=dict(ShapeType='Sphere',ShapeSize='0.14 0.12 0.14',ConeAngle='360 0 360',MaxNum=n,BirthRate=50000,LodMin=0,LodMax=1,ParticleType='Prefab',Material=R(D+'GZ_Feather_Down.emat'),Prefab=R(pre),SizeMultiplier='%.3g'%(size/.1),SizeRND='%.3g'%(size/.1*.25),RotMultiplier_3D='110 200 110',RotRND_3D='180 260 180',RandomAngle=1,RandomRotDir=1,RandomRotationSpace=1,RotationSpeedMast=CURVE(0,1,.15,.65,.5,.35,1,.15),Velocity=2.4,VelocityRND=5.2,AirResistance=4.2,AirResistanceRND=2.2,WindInfluence=.82,GravityMultiply=.032,GravityMultiplyRND=.028,EnableCollisions=1,NormalRestitution=.45,TagentialRestitution=.85,Friction=.02,RotDampBySliding=1,Lifetime=10,LifetimeRND=5,LifetimeShortening=0,Alpha=CURVE(0,1,1,1),Size=CURVE(0,1,.75,1,1,0),EmittingTime=.02,Repeat=0); p.update(o); return em(name,**p)
def down(size,n,grey,**o):
    p=dict(ShapeType='Sphere',ShapeSize='0.18 0.16 0.18',ConeAngle='360 0 360',MaxNum=n,BirthRate=50000,LodMin=0,LodMax=1,Material=R(D+'GZ_Feather_Down.emat'),SizeMultiplier='%.3g'%size,SizeRND='%.3g'%(size*.7),ScaleX=.45,RotMultiplier=90,RandomRotDir=1,RandomAngle=1,BillboardingType='Full',FlipU='Random',Velocity=2.0,VelocityRND=4.5,AirResistance=5.2,AirResistanceRND=2.4,WindInfluence=1.0,GravityMultiply=.006,GravityMultiplyRND=.012,AnimFPS=0,AnimOnce=0,LifetimeByAnim=0,RandomFrame=1,Lifetime=7,LifetimeRND=5,Color=CURVE(0,*grey,1,*grey),Alpha=CURVE(0,.5,.65,.38,1,0),Size=CURVE(0,.6,.1,1,1,1),EmittingTime=.02,Repeat=0); p.update(o); return em('down',**p)
# --- flesh and blood. mass in kg says how much there is of it
MASS=dict(vulture=8,bearded=6,eagle=4.5,chukar=.55,chough=.3,crow=.5,magpie=.22,dove=.15,pigeon=.3,roller=.15,sparrow=.028,swallow=.02,kestrel=.2,kestrelmale=.2)
FL='Particles/_Materials/Fluid/'; SPLAT='"{6B2D897C94427523}'+FL+'Blood_splatter_02.emat"'; STREAK='"{5A939336004F3C25}'+FL+'Water_Base_Splash_Blood_01.emat"'; DROP='"{0583F3B3DD46E8FD}'+FL+'Blood_Red_Stones.emat"'
RED=CURVE(0,.062,.005,.004,1,.035,.003,.003)
def flesh(q,size,n,**o):
    p=dict(ShapeSize='0.04 0.04 0.04',ConeAngle='360 0 360',MaxNum=n,BirthRate=50000,EmittingTime=.02,SizeMultiplier='%.3g'%(size/.1),SizeRND='%.3g'%(size/.1*.7),Prefab=R(f'{P}GZ_Flesh_{q}.et'),RandomAngle=1,RandomRotationSpace=1,RotMultiplier_3D='300 200 300',RotRND_3D='400 400 400',RotationSpeedMast=CURVE(0,1,.02,1,.05,0,1,0),Velocity=2.4,VelocityRND=4.0,AirResistance=.25,AirResistanceRND=.2,WindInfluence=0,GravityMultiply=1,GravityMultiplyRND=0,NormalRestitution=.03,TagentialRestitution=0,Friction=1,RotDampBySliding=20,Lifetime=35,LifetimeRND=10,Size=CURVE(0,1,.94,1,1,0)); p.update(o); return feather('flesh_'+q.lower(),f'{P}GZ_Flesh_{q}.et',size,n,**p)
def blood(size,k,hard=1.):
    """size: m, about the length of the body; k: how much"""
    c=dict(ShapeType='Sphere',ShapeSize='0.02 0.02 0.02',LodMin=0,LodMax=1,BillboardingType='Full',RandomAngle=1,RandomRotDir=1,AnimOnce=0,AnimFPS=0,LifetimeByAnim=0,RandomFrame=1,Color=RED,EmittingTime=.02,Repeat=0)
    N=lambda n:max(1,round(n*k))
    return (em('blood_cloud',**dict(c,ConeAngle='360 0 90',MaxNum=N(5),BirthRate=400,Material=SPLAT,SizeMultiplier='%.3g'%(size*1.1),SizeRND='%.3g'%(size*.8),FlipU='Random',Velocity=.8*hard,VelocityRND=1.6*hard,AirResistance=3,WindInfluence=.4,GravityMultiply=.35,Lifetime=.28,LifetimeRND=.25,Alpha=CURVE(0,.9,.4,.6,1,0),Size=CURVE(0,.3,.35,.85,1,1.2)))
      +em('blood_streaks',**dict(c,ConeAngle='360 0 100',MaxNum=N(7),BirthRate=400,Material=STREAK,SizeMultiplier='%.3g'%(size*.8),SizeRND='%.3g'%(size*.8),RandomAngle=0,VelAngle=1,Velocity=1.8*hard,VelocityRND=3*hard,AirResistance=1,GravityMultiply=.8,Lifetime=.22,LifetimeRND=.25,Alpha=CURVE(0,.9,.6,.7,1,0),Size=CURVE(0,.15,.5,.8,1,1.1)))
      +em('blood_drops',**dict(c,ConeAngle='360 0 110',MaxNum=N(26),BirthRate=1500,Material=DROP,Color=CURVE(0,.25,.02,.016,1,.2,.015,.012),SizeMultiplier=.005,SizeRND=.009,ScaleX=.6,Velocity=1.6*hard,VelocityRND=4*hard,AirResistance=.3,GravityMultiply=1,EnableCollisions=1,LifetimeShortening=1,Lifetime=1.6,LifetimeRND=.8,Alpha=CURVE(0,1,.9,1,1,0),Size=CURVE(0,1,1,.8))))
FADE=CURVE(0,1,.3,.55,1,.12)
if mode=='fx':
    # how many: big birds have more feathers to lose
    for k,(a,b,c,cols) in KINDS.items():
        K=FLOCK[k]; a*=.55; b=max(b*.65,.032); c=max(c*.7,.028)      # real lengths looked too big beside the bird (user); smaller ones cannot be seen. The spin is about the vertical axis only: anything else lets them land upright
        if K not in only: continue
        big=dict(vulture=1.6,bearded=1.6,eagle=1.5,sparrow=.6,swallow=.6,dove=.8,roller=.85).get(k,1.); pre=[]
        for j,q in enumerate('ABC'):
            n=f'{P}GZ_Feather_{K}_{q}.et'; pre.append(n); meta('Prefabs/Animals/Birds/GZ_SwallowNest_A.et',n)
            w(n,'GenericEntity {\n ID "%s"\n components {\n  MeshObject "{%s}" {\n   Object %s\n   Materials {\n    MaterialAssignClass "{%s}" {\n     SourceMaterial "GZ_Feather"\n     AssignedMaterial %s\n    }\n   }\n  }\n }\n}\n'%(gid(n+'#id'),gid(n+'#mesh'),R(D+f'GZ_Feather_{q}.xob'),gid(n+'#mat'),R(D+f'GZ_Feather_{K}.emat')))
        soft=max(c*1.6,.045); m=max(cols[2]); grey=[round((.35+.45*v/255)**2.2,3) for v in cols[2]] if m>120 else [.16,.16,.17]
        burst=(feather('wing',pre[0],a,round(12*big),Velocity=2.2,VelocityRND=4.6,AirResistance=3.8,AirResistanceRND=1.8,WindInfluence=.72,GravityMultiply=.045,GravityMultiplyRND=.035,Lifetime=12,LifetimeRND=6)
              +feather('body',pre[1],b*1.1,round(55*big),RotMultiplier_3D='140 220 140',RotRND_3D='200 260 200',Velocity=2.4,VelocityRND=5.4,AirResistance=4.4,AirResistanceRND=2.2,WindInfluence=.85,GravityMultiply=.025,GravityMultiplyRND=.025,Lifetime=10,LifetimeRND=5)
              +feather('small',pre[2],c*1.2,round(100*big),RotMultiplier_3D='190 240 190',RotRND_3D='240 280 240',Velocity=2.8,VelocityRND=6.2,AirResistance=5.0,AirResistanceRND=2.6,WindInfluence=.95,GravityMultiply=.012,GravityMultiplyRND=.018,Lifetime=9,LifetimeRND=5)
              +down(soft*.28,round(85*big),grey))
        # Clean death / graze feather explosion (no flesh chunks, zero delayed drip: instantaneous 360-deg wind-blown scatter)
        trail=(feather('wing',pre[0],a,round(6*big),Velocity=2.0,VelocityRND=4.2,AirResistance=3.8,AirResistanceRND=1.8,WindInfluence=.72,GravityMultiply=.045,GravityMultiplyRND=.035,Lifetime=11,LifetimeRND=5)
              +feather('body',pre[1],b*1.1,round(28*big),RotMultiplier_3D='140 220 140',RotRND_3D='200 260 200',Velocity=2.2,VelocityRND=5.0,AirResistance=4.4,AirResistanceRND=2.2,WindInfluence=.85,GravityMultiply=.025,GravityMultiplyRND=.025,Lifetime=10,LifetimeRND=5)
              +feather('small',pre[2],c*1.15,round(55*big),RotMultiplier_3D='190 240 190',RotRND_3D='240 280 240',Velocity=2.6,VelocityRND=5.8,AirResistance=5.0,AirResistanceRND=2.6,WindInfluence=.95,GravityMultiply=.012,GravityMultiplyRND=.018,Lifetime=9,LifetimeRND=5)
              +down(soft*.25,round(55*big),grey))
        kg=MASS[k]; s=min(max(.021*kg**(1/3),.011),.04); L=min(max(.32*kg**(1/3),.10),.62); m=min(max(kg**.4,.45),2.1)
        burst+=flesh('A',s,round(6*m))+flesh('B',s*1.15,round(6*m))+flesh('C',s,round(3*m) or 1)+blood(L*.85,min(m,1.4))
        for q,t in (('Burst',burst),('Trail',trail)): n=f'{F}GZ_Feathers_{K}_{q}.ptc'; meta('Particles/Animals/GZ_BirdDust.ptc',n); w(n,'EffectDef {\n Version 2\n Emitters {\n'+t+' }\n}\n')
if mode in('fx','blood'):      # one shot through the body: the script makes it as big as the bird, made for one of 0.5 kg
    n=F+'GZ_Blood_Hit.ptc'; meta('Particles/Animals/GZ_BirdDust.ptc',n); w(n,'EffectDef {\n Version 2\n Emitters {\n'+blood(.2,.6,.8)+' }\n}\n')
ids=list(g.values()); assert len(ids)==len(set(ids)); print(mode,'ok',len(ids),'ids')
