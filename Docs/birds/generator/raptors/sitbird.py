"""sitbird.py <crow|magpie> : a standing bird with folded wings on the pigeon's skeleton"""
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from birdfit import *
n=sys.argv[sys.argv.index('--')+1]; chough=n=='chough'; N='GZ_Bird_'+n.capitalize()+'_Sit'; n='crow' if chough else n
C=dict(crow=dict(yaw=180,s=.374,foot=.11,ground=-.302,pelvis=(-.02,-.02),neck=(.24,.10),head=(.33,.20),leg=lambda x,y,z:(z<-.13)&(y>-.02)&(y<.27)&(abs(x)>.012)&(abs(x)<.14)&((z<-.185)|(abs(y-.05)<.06)),foot_h=.045,heel_h=.115,belly_h=.125,tail=(-.22,-.42),lods=(5690,2800,1300,600,250)),
       magpie=dict(yaw=180,s=.465,foot=.225,ground=.003,pelvis=(.03,.22),neck=(.26,.33),head=(.33,.40),leg=lambda x,y,z:(z<.155)&(y>.12)&(y<.36)&(abs(x)>.012)&((z<.115)|(abs(y-.2)<.07)),foot_h=.035,heel_h=.10,belly_h=.125,tail=(-.0,-.14),lods=(14000,6000,2400,1100,600)))[n]
V,F,U=load(n,C['yaw'])
if chough: k=ss(.385,.425,V[:,1]); V[:,0]*=1-.42*k; V[:,2]+=k*((V[:,2]-.243)*-.45-3.4*np.maximum(V[:,1]-.40,0)**2); V[:,1]+=.12*np.maximum(V[:,1]-.40,0)      # slim, curved bill
x,y,z=V.T; leg=C['leg'](x,y,z); s=C['s']; T=lambda p:(.052+(p[0]-C['foot'])*s,(p[1]-C['ground'])*s)
P=np.c_[x*s,.052+(y-C['foot'])*s,(z-C['ground'])*s]; 
if n=='magpie':      # the scanned bird stood on uneven ground: both feet below the body, side by side
    q=leg&(P[:,2]<.075); k=ss(.062,.02,P[:,2])*q; l=P[:,0]<0; P[:,0]+=k*np.where(l,.014,-.007); P[:,1]+=k*np.where(l,.012,-.013)
print('SIT',n,P.min(0).round(3),P.max(0).round(3),'head',np.round(T(C['head']),3),'pigeon',IDLE['Head'].round(3),'leg verts',leg.sum())
W=sit_weights(P,T(C['pelvis']),T(C['neck']),T(C['head']),leg,C['foot_h']*s,C['heel_h']*s,C['belly_h']*s,(T((C['tail'][0],0))[0],T((C['tail'][1],0))[0]),F)
FEET=dict(L=((-0.017,0.045),[(-0.015, 0.101), (-0.031, 0.104), (-0.05, 0.095), (-0.012, 0.02)]),R=((0.017,0.045),[(0.015, 0.101), (0.031, 0.104), (0.05, 0.095), (0.012, 0.02)])) if n=='crow' else dict(L=((-.021,.047),[(-.008,.077),(-.023,.088),(-.041,.077),(-.017,.022)]),R=((.021,.047),[(.014,.084),(.036,.092),(.051,.078),(.016,.033)])); W=claws(P,W,FEET); start(); print('weights',{names[i]:int((W[:,i]>.5).sum()) for i in np.flatnonzero(W.sum(0))}); import eyes; P,F,U,W=eyes.add(N,0,P,F,U,W,names.index('Head')); export(N,unpose(P,W),F,U,W,C['lods'],[N])
