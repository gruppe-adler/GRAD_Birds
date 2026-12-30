"""verify.py: tests every nest place of nestlist.txt against the drawn meshes, moves it onto the drawn wall and ceiling -> nest/places.json {house: [[pos, out, corner, free] in the space of the house]}"""
import sys,os,re,json,collections; sys.path[:0]=['nest']
import numpy as np, xobmesh as X
MESH={}; SW=[[],[]]; SC=[[],[]]; SGN=1
def mesh(n):
    if n not in MESH: P,F,g,k,_=X.mesh('nest/xob/'+n); MESH[n]=(P,F) if g==k else None
    return MESH[n]
def ray(T,o,d,far):      # nearest hit: distance, normal
    e1=T[:,1]-T[:,0]; e2=T[:,2]-T[:,0]; p=np.cross(d,e2); q=(e1*p).sum(1)
    with np.errstate(all='ignore'):
        i=1/q; s=o-T[:,0]; u=(s*p).sum(1)*i; c=np.cross(s,e1); v=(c@d)*i; t=(e2*c).sum(1)*i
    ok=(abs(q)>1e-12)&(u>=-1e-4)&(v>=-1e-4)&(u+v<=1.0001)&(t>1e-4)&(t<far)
    if not ok.any(): return None,None
    j=np.nonzero(ok)[0][t[ok].argmin()]; N=np.cross(e1[j],e2[j]); return t[j],N/np.linalg.norm(N)
vec=lambda s:np.array([float(x) for x in s.split()])
up=np.array([0,1.,0]); R=collections.defaultdict(list); H={}; why=collections.Counter(); FACE=[]; FACING=None if len(sys.argv)<2 else sys.argv[1]=='+'; per=collections.defaultdict(collections.Counter); done=[]
for l in open('nest/nestlist.txt',encoding='utf8',errors='ignore'):
    p=l.rstrip('\n').split(';')
    if p[0]=='H': H[p[1]]=int(p[2]); continue
    key=p[1]; pos=vec(p[6]); out=vec(p[7]); out/=np.linalg.norm(out); side=np.cross(up,out); corner=p[4]=='1'; Lp=vec(p[2]); Lo=vec(p[3]); Lf=vec(p[5]); scale=float(p[8]); tri=[]; bad=False
    house=None
    for e in p[9:]:
        n,a,b,c,o=e.split('|'); M=mesh(n.split('/')[-1])
        if M is None: bad=True; continue
        P=M[0]@np.array([vec(a),vec(b),vec(c)])+vec(o); T=P[M[1]]; near=(T.min(1)<pos+1.2).all(1)&(T.max(1)>pos-1.2).all(1); tri.append(T[near])
    def no(r): why[r]+=1; per[key][r]+=1
    if bad: no('mesh not readable'); continue
    T=np.concatenate(tri); at=pos.copy(); fail=None
    for turn in range(2):       # first onto the drawn wall and ceiling, then the test at the new place
        D=[]; ok=True
        for s in (-.075,0,.075):
            for h in (-.004,-.05,-.1):
                d,N=ray(T,at+out*.14+side*s+up*h,-out,.5)
                if d is None or N is not None and abs(N@out)<.93: ok=False; break
                D.append(d-.14); SW[turn].append(float(N@out)*SGN)
            if not ok: break
        if not ok: fail='no drawn wall behind it'; break
        if max(D)-min(D)>.018: fail='wall uneven'; break
        if turn and abs(np.median(D))>.01: fail='wall'; break
        at=at-out*(min(D)-(0 if turn else .0))
        C=[]
        for s in (-.075,0,.075):
            for f in (.02,.06,.1):
                d,N=ray(T,at+out*f+side*s-up*.03,up,.6)
                if d is None or abs(N[1])<.7: ok=False; break
                C.append(d-.03); SC[turn].append(float(-N[1])*SGN)
            if not ok: break
        if not ok: fail='no drawn ceiling above it'; break
        if max(C)-min(C)>.05: fail='ceiling uneven'; break
        if turn==0: at=at+up*(min(C)-.05)
    if fail: no(fail); continue
    a,b=sum(x>0 for x in SW[1][-9:]),sum(x>0 for x in SC[1][-9:]); FACE.append((a,b,key))
    if FACING is not None and (min(a,b)<9 if FACING else max(a,b)>0): no('wall or ceiling drawn from the other side only'); continue
    if any(ray(T,at+out*.13+side*s-up*.04,out,.6)[0] is not None for s in(-.05,.05)): no('something in front'); continue
    if any(ray(T,at+out*.05-up*h,side*w,.085)[0] is not None for w in(-1,1) for h in(.02,.09)): no('something in the nest'); continue
    if corner:
        f=vec(p[5]); w=np.array([0.,0,0]); sd=1 if (Lf@np.cross(up,Lo))<0 else -1; d,N=ray(T,at+out*.05-up*.05,side*sd,.4)
        if d is None: corner=False
        else: at=at+side*sd*(d-.09)
    # back into the space of the house: the change turned the same way as the direction
    d=at-pos; Ls=np.cross(up,Lo); Lat=Lp+(Lo*(d@out)+Ls*(d@side)+up*d[1])/scale
    if any(np.linalg.norm(Lat-np.array(q[0]))<.35 for q in R[key]): no('double'); continue
    R[key].append([Lat.round(3).tolist(),Lo.round(4).tolist(),int(corner),Lf.round(3).tolist() if corner else [0,0,0]]); no('good'); done.append((key,at.round(3).tolist(),np.linalg.norm(d)))
print(dict(why)); json.dump({'houses':H,'places':R,'world':done},open('nest/places.json','w'))
print(len(H),'kinds of houses on the map,',sum(H.values()),'houses;',len(R),'kinds with good places on',sum(H[k] for k in R if k in H),'houses')
for k in sorted(per,key=lambda k:-per[k]['good']): print('%3d good  x%-3d %-60s %s'%(per[k]['good'],H.get(k,0),k.split('/')[-1][:60],{a:b for a,b in per[k].items() if a!='good'}))

print('faces towards the nest (wall, ceiling of 9):',collections.Counter((a,b) for a,b,_ in FACE).most_common(8))
