"""dim.py <folder of the addon>: how light the plumage is. The pictures are exposed like photos, too bright for the engine's sun"""
import sys,re,os
DIM={'Vulture':.56,'BeardedVulture':.72,'Eagle':.75,'Chukar':.6,'Dove':.6,'Sparrow':.74,'Swallow':.8,'Roller':.75,'Kestrel':.72,'KestrelMale':.72,'Magpie':.9}
def line(name): f=DIM.get(name.replace('_Sit',''),1); return f' Color {f:g} {f:g} {f:g} 1\n' if f<1 else ''
if __name__=='__main__':
    for n in DIM:
        for s in ('','_Sit'):
            p=f'{sys.argv[1]}/Assets/Animals/Birds/Data/GZ_Bird_{n}{s}_Body.emat'
            if not os.path.exists(p): print('none',n+s); continue
            t=re.sub(r'^ Color .*\n','',open(p).read(),flags=re.M); assert t.startswith('MatPBRBasic {\n'); open(p,'w',newline='\n').write('MatPBRBasic {\n'+line(n)+t[len('MatPBRBasic {\n'):])
