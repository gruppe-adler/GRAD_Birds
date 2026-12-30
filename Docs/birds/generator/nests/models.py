"""models.py: collects the drawn models around the nest places into nest/xob (from the addon, else out of the .pak files)"""
import os,re,glob,sys,shutil
sys.path.insert(0,'tools'); import pak
A=os.environ['GZ_ADDON']+'/../'; os.makedirs('nest/xob',exist_ok=True)
pak.ROOTS=[pak.ROOTS[0],A+'ArmaTerrainCore_60B524F7A5AE96A8',A+'OutsideTerrainCore_61F0D506562D9BC9',A+'OutsideTerrainTool_61F2B96F0D3F27D4']
W=set(re.findall(r'\}([^;|]+\.xob)\|',open('nest/nestlist.txt').read())); L={}
for w in sorted(W):
    if os.path.exists(A+'GRAD_Birds/'+w): shutil.copy(A+'GRAD_Birds/'+w,'nest/xob/'+os.path.basename(w)); L[w]=1
rest={w.lower():w for w in W-set(L)}
for p in pak.paks():
    for e in pak.index(p) or []:
        k=e[1].lower()
        if k in rest: open('nest/xob/'+os.path.basename(rest[k]),'wb').write(pak.read(*((e[0],)+e[2:]))); L[rest.pop(k)]=2
print(len(W),'models',len(L),'found; missing',list(rest.values()))
