# name: (model, size, settings of the flock)
E_=dict(FLOCK=0,SOAR=1,HOVER=2,RUNNER=3); G_=dict(STAND=0,WALK=1,HOP=2,BOTH=3)
H_=dict(COURT=1,TUMBLE=2,PLUNGE=4,STRIKE=8,SALLY=16,MOB=32,SKIM=64,DUST=128,SENTRY=256,CONTOUR=512,BONES=1024,PREY=2048)
h=lambda t:sum(H_[x] for x in t.split())
def F(**k):
    n=dict(count='m_iCount',cruise='m_fCruise',roam='m_fRoam',lo='m_fMinHeight',hi='m_fMaxHeight',turn='m_fMaxTurn',glide='m_fGlideShare',space='m_fSpacing',coh='m_fCohesion',ali='m_fAlignment',rest='m_fRestless',air='m_fAirTime',sit='m_fGroundTime',feed='m_fFeedRadius',land='m_fLandRadius',show='m_fShowDistance',
      style='m_eStyle',own='m_bOwnRhythm',wing='m_vWingShape',tail='m_vTailShape',head='m_fHeadSize',beat='m_fBeatPace',wire='m_fWireShare',pole='m_fPoleShare',reach='m_fPerchRadius',gap='m_fPerchGap',gait='m_eGait',walk='m_fWalkSpeed',area='m_fGroundRoam',peck='m_fPeck',run='m_fRunRadius',shot='m_fShotRadius',car='m_fVehicleRadius',call='m_fCallPause',habits='m_eHabits',flick='m_fTailFlick',bone='m_sBone',carr='m_fCarrionRadius',cdelay='m_fCarrionDelay',cstay='m_fCarrionTime',rank='m_iCarrionRank',beak='m_fReach',drop='m_fDroppingTime',mark='m_fDroppingSize',chalk='m_eDropping',voice='m_sCall',song='m_sSong',feast='m_sFeast',knee='m_vKnee',heel='m_vHeel',waddle='m_fWaddle',bob='m_fHeadBob',toe='m_fToe',ahead='m_fFootAhead',nests='m_iNests',nestset='m_aNestModels')
    return {n[a]:(f'"{b}"' if a in ('voice','song','feast') else b) for a,b in k.items()}
SPECIES={
 # laughing dove: pairs and small groups in every village, on wires, walls and paths
 'Dove':('pigeon+',0.78,F(toe=0.044,knee='0.041 -0.015 0',heel='0.016 -0.008 0',count=6,own=1,cruise=11,roam=45,lo=6,hi=16,air=14,sit=45,feed=22,wire=.6,pole=.1,gap=.22,walk=.2,peck=.5,beat=1.1,coh=0,ali=0,run=9,call=30,voice='',song='SOUND_SONG',wing='1 1 1',tail='1 1 1',head=1,habits=h('COURT PREY'),drop=6,mark=0.025)),
 # carrion crow: loose company, walks and hops, sits high
 'Crow':('pigeon+',1.26,F(toe=0.045,knee='0.048 -0.02 0',heel='0.034 -0.012 0',bob=.5,waddle=1.3,count=5,own=1,cruise=10,roam=90,lo=10,hi=35,turn=8,air=25,sit=50,feed=35,wire=.3,pole=.35,gap=.6,gait=G_['BOTH'],walk=.35,area=6,peck=.35,wing='1 1 1',tail='1 1 1',head=1,beat=.8,coh=0,ali=0,space=3,run=16,show=600,reach=140,call=25,habits=h('MOB SENTRY'),carr=350,cdelay=25,cstay=90,rank=2,drop=6,mark=0.045)),
 # red-billed chough: noisy flocks along the cliffs, acrobats
 'Chough':('pigeon+',1.06,F(toe=0.045,knee='0.048 -0.02 0',heel='0.034 -0.012 0',bob=.5,waddle=1.2,count=16,cruise=13,roam=110,lo=18,hi=75,turn=14,glide=.4,space=2.6,coh=.35,ali=.7,rest=4.5,air=70,sit=35,feed=30,land=8,gait=G_['BOTH'],walk=.35,area=5,peck=.6,wing='1 1 1',beat=.8,gap=.4,run=16,show=700,call=10,wire=0,habits=h('PLUNGE SENTRY PREY'),drop=6,mark=0.035)),
 # magpie: pairs, always hopping, long tail
 'Magpie':('pigeon+',1.0,F(ahead=0.048,toe=0.045,knee='0.055 -0.012 0',heel='0.037 -0.01 0',bob=.5,count=2,own=1,cruise=9,roam=40,lo=4,hi=12,air=8,sit=30,feed=25,wire=.25,pole=.35,gap=.5,gait=G_['BOTH'],walk=.3,area=6,peck=.35,wing='1 1 1',tail='1 1 1',beat=1.15,coh=0,ali=0,run=12,call=30,habits=h('MOB'),carr=120,cdelay=45,cstay=50,rank=1,flick=1.8,drop=6,mark=0.035)),
 # tree sparrow: chattering troops, hop, sit in rows
 'Sparrow':('pigeon+',0.4,F(toe=0.054,knee='0.045 -0.03 0',heel='0.016 -0.011 0',bob=0,count=14,own=1,cruise=9,roam=25,lo=3,hi=8,turn=16,air=5,sit=22,feed=14,land=3,wire=.45,gap=.13,gait=G_['HOP'],area=2.5,peck=.55,beat=2,coh=0,ali=0,space=.8,glide=.3,run=6,car=20,show=220,call=6,song='SOUND_SONG',wing='1 1 1',tail='1 1 1',head=1,habits=h('DUST PREY'),drop=5,mark=0.012)),
 # European roller: alone on a wire, drops to the ground for beetles, back to the wire
 'Roller':('pigeon+',1.05,F(toe=0.042,knee='0.035 -0.017 0',heel='0.011 -0.009 0',bob=0,count=1,own=1,cruise=11,roam=45,lo=5,hi=16,air=7,sit=40,feed=18,wire=.8,pole=.15,gait=G_['HOP'],area=1,peck=.3,coh=0,ali=0,run=14,call=45,wing='1 1 1',tail='1 1 1',head=1,habits=h('SALLY TUMBLE'),drop=5,mark=0.03)),
 # barn swallow: rows on the wires, then low fast hunting flights
 'Swallow':('pigeon+',0.53,F(toe=0.034,knee='0.023 -0.017 0',heel='0.006 -0.006 0',bob=0,count=16,cruise=11,roam=45,lo=2.5,hi=14,turn=20,glide=.45,space=2.2,coh=.12,ali=.1,rest=6,air=55,sit=45,feed=10,wire=1,gap=.16,nests=6,nestset='{\n  "{6B1E3331B8327668}Prefabs/Animals/Birds/GZ_SwallowNest_A.et"\n  "{6B1E792B140FAF8F}Prefabs/Animals/Birds/GZ_SwallowNest_B.et"\n }',gait=G_['STAND'],peck=0,area=0,beat=1.1,run=6,show=260,call=14,song='SOUND_SONG',wing='1 1 1',tail='1 1 1',head=1,habits=h('SKIM MOB'),drop=5,mark=0.015)),
 # kestrel: stands in the air over the slopes, sits on poles
 'Kestrel':('pigeon+',1.05,F(ahead=0.043,toe=0.042,knee='0.055 -0.018 0',heel='0.021 -0.012 0',bob=0,count=1,style=E_['HOVER'],own=1,cruise=11,roam=80,lo=12,hi=25,air=30,sit=50,feed=30,wire=.3,pole=.6,reach=160,gait=G_['STAND'],peck=0,area=0,wing='1 1 1',tail='1 1 1',beat=1.2,run=20,show=500,call=50,habits=h('STRIKE'),drop=7,mark=0.05,chalk=0)),
 # chukar partridge: covey on the stony slopes, runs, bursts into the air when pressed
 'Chukar':('pigeon+',1.0,F(toe=0.054,knee='0.068 -0.009 0',heel='0.03 -0.008 0',bob=.8,count=9,style=E_['RUNNER'],cruise=13,roam=70,lo=2.5,hi=6,turn=9,glide=.35,space=2,coh=.5,ali=1.3,air=5,sit=595,feed=0,land=5,walk=.35,area=9,peck=.5,beat=1.7,run=9,shot=80,gap=.45,wire=0,call=40,wing='1 1 1',tail='1 1 1',head=1,habits=h('DUST SENTRY PREY'),drop=8,mark=0.03)),
 # griffon vulture: high circles on still wings
 'Vulture':('gull+',1.76,F(ahead=0.125,toe=0.095,knee='0.136 -0.024 0',heel='0.051 -0.014 0',waddle=1.6,bob=0,walk=.45,count=5,style=E_['SOAR'],cruise=12,roam=260,lo=70,hi=170,turn=4,glide=.6,space=14,air=600,sit=0,wing='1 1 1',tail='1 1 1',head=1,beat=.75,show=1200,wire=0,call=0,voice='',feast='SOUND_FEAST',carr=900,cdelay=60,cstay=200,rank=4,beak=.3,gap=.8,run=35,shot=200,car=60,drop=8,mark=0.14,chalk=0)),
 # golden eagle: alone, lower
 'Eagle':('gull+',1.45,F(ahead=0.125,toe=0.082,knee='0.14 -0.026 0',heel='0.032 -0.016 0',waddle=1.8,bob=0,walk=.4,count=1,style=E_['SOAR'],cruise=13,roam=220,lo=45,hi=120,turn=5,glide=.6,air=420,sit=150,feed=60,pole=.6,reach=220,area=0,peck=0,wing='1 1 1',tail='1 1 1',head=1,beat=.8,show=1100,call=70,wire=0,habits=h('STRIKE'),carr=600,cdelay=150,cstay=120,rank=5,beak=.3,gap=.8,run=45,shot=200,car=60,drop=8,mark=0.11,chalk=0)),
 # bearded vulture: alone or in pairs along the ridges, lower than the griffons
 'BeardedVulture':('gull+',1.85,F(bone='{6B1E68A85C6EE944}Assets/Animals/Birds/Bone/GZ_Bone_Sheep.xob',ahead=0.125,toe=0.079,knee='0.115 -0.026 0',heel='0.028 -0.014 0',waddle=1.6,bob=0,walk=.45,count=1,style=E_['SOAR'],cruise=14,roam=280,lo=35,hi=110,turn=4,glide=.7,space=20,air=500,sit=120,feed=80,pole=0,area=0,peck=0,wing='1 1 1',tail='1 1 1',head=1,beat=.7,show=1200,wire=0,call=90,habits=h('CONTOUR BONES'),carr=900,cdelay=200,cstay=60,rank=3,beak=.3,gap=.8,run=40,shot=200,car=60,drop=8,mark=0.14,chalk=0)),
 # male kestrel: only the bird itself, the kestrel's flock picks male or female
 'KestrelMale':('pigeon+',1.05,None),
}
