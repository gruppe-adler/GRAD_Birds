"""blender -b -P fold/dump2.py -- <names>: bones, weights, triangles of out/<name>.fbx -> fold/d_<name>.npz (engine axes)"""
import sys,os,re; W=os.environ['GZ_BIRDS']+'/'; os.chdir(W); sys.path.insert(0,W+'raptor')
src=open('raptor/land.py').read(); src=src[:src.rindex('for k in sys.argv')]; H=W+'raptor'; exec(compile(src.replace("H=os.path.dirname(os.path.abspath(__file__));","H=r'"+H+"';"),'land','exec'))
for n in sys.argv[sys.argv.index('--')+1:]:
    b,L=read(f'{H}/out/{n}.fbx'); d=L[0]; names=[x[0] for x in b]; bind=np.array([SW@x[2]@SW for x in b]); bind[:,:3,:3]/=np.linalg.norm(bind[:,:3,:3],axis=1)[:,None]; Ks=pose(b,direct.pose(n if n.endswith('_Sit') else n.replace('_Land','')+'_Sit')); P=np.array([SW@k@SW for k in Ks])@bind
    np.savez(f'fold/d_{n}.npz',V=d['V'][:,[0,2,1]],w=d['W'],B=np.array(names),par=np.array([names.index(x[1]) if x[1] else -1 for x in b]),bind=bind,P=P,T=d['T'],U=d['U'],M=d['M'],N=np.array(d['mats'])); print('D',n,len(d['T']),d['mats'])
