# pictures of one bird with a pixel grid, to read the settings from
import sys,glob
from PIL import Image,ImageDraw
n=sys.argv[1]; ims=[Image.open(max(glob.glob(f'refs/{n}_{k}.jp*g')+glob.glob(f'refs/{n}_{k}.png'),key=lambda q:Image.open(q).size[0])).convert('RGB') for k in ('above','below','side')]
H=0; out=[]
for im in ims:
    s=1150/im.size[0]; q=im.resize((1150,int(im.size[1]*s))); d=ImageDraw.Draw(q)
    for v in range(0,im.size[0],200): d.line((v*s,0,v*s,q.size[1]),fill=(255,255,255)); d.text((v*s+2,2),str(v),fill=(255,255,0))
    for v in range(0,im.size[1],200): d.line((0,v*s,1150,v*s),fill=(255,255,255)); d.text((2,v*s+2),str(v),fill=(255,255,0))
    out.append(q); H+=q.size[1]
o=Image.new('RGB',(1150,H)); y=0
for q in out: o.paste(q,(0,y)); y+=q.size[1]
o.save(f'shots/ref_{n}.jpg',quality=88)
