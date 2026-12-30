"""deploy.py <Name...>: textures, materials, models in the right order; waits for every built file and copies again what Workbench missed (Workbench must run)"""
import sys,os,time,subprocess,shutil
H=os.path.dirname(os.path.abspath(__file__)); A=os.environ['GZ_ADDON']+'/Assets/Animals/Birds/'; N=sys.argv[1:]
def run(step): subprocess.run([sys.executable,H+'/install.py',step]+N,check=True,stdout=subprocess.DEVNULL)
def wait(pairs,t0):
    for rnd in range(3):
        end=time.time()+14
        while time.time()<end:
            miss=[(s,b) for s,b in pairs if not(os.path.exists(b) and os.path.getmtime(b)>=t0-1)]
            if not miss: return
            time.sleep(.5)
        print('again:',[os.path.basename(b) for _,b in miss])
        for s,b in miss: q=f'{H}/out/'+os.path.basename(s); shutil.copyfile(q,s)
    print('NOT BUILT',miss); sys.exit(1)
t0=time.time(); run('tex'); wait([(A+f'Data/GZ_Bird_{n}_Body_{k}.tif',A+f'Data/GZ_Bird_{n}_Body_{k}.edds') for n in N for k in('BCR','NMO')],t0)
run('mat'); time.sleep(2); t0=time.time(); run('fbx'); wait([(A+f'Models/GZ_Bird_{n}.fbx',A+f'Models/GZ_Bird_{n}.xob') for n in N],t0); print('built',N)
