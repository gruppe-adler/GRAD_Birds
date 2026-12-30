"""stand_land.py <bird>: the skin of the standing bird once as it is and once with the closed wing painted over with the feathers below it -> free/<bird>_stand/land/{a,b}/{Color,Normal}.png"""
import sys,os; H=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,H); b=sys.argv[1]; src=open(H+'/stand.py',encoding='utf8').read()
for step in ('b',):      # a = the skin as it is, the same as Color.png
    os.makedirs(f'free/{b}_stand/land/{step}',exist_ok=True); s=src.replace("D+'/Color.png'",f"D+'/land/{step}/Color.png'").replace("D+'/Normal.png'",f"D+'/land/{step}/Normal.png'").replace("D+'/Rough.png'",f"D+'/land/{step}/Rough.png'").replace("np.savez(D+'/mesh.npz'","(lambda *a,**k:0)(D+'/mesh.npz'")
    if step=='b': s=s.replace("# widths of the other pictures","import wingless; S=wingless.paint(S,MS,b)\n# widths of the other pictures",1); assert 'wingless' in s
    sys.argv=['stand.py',b,'tex']; exec(compile(s,'stand.py','exec'),{'__name__':'x','__file__':H+'/stand.py'})
