import sys,io,glob,os
sys.path.insert(0,sys.argv[1]+'/Docs/blender/coalmine'); S=sys.argv[2]
from vanilla_edds import decode_edds_top_mip as D
from PIL import Image
for f in glob.glob(S+'/game/data_data/Assets/Animals/*/*ata/*.edds'):
    b,w,h=D(open(f,'rb').read()); n=os.path.basename(f)[:-5]
    try: im=Image.open(io.BytesIO(b)); im.load(); im.save(S+f'/tex/{n}.png'); print(n,im.size,im.mode)
    except Exception as e: print(n,w,h,e)
