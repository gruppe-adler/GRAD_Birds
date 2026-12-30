from PIL import Image
K='Sparrow Swallow Dove Roller Kestrel KestrelMale Magpie Chough Crow Chukar Eagle Vulture BeardedVulture'.split()
o=Image.new('RGB',(2000,1400))
for i,k in enumerate(K): o.paste(Image.open(f'work/bk/fold_{k}.jpg').resize((1000,200)),(i%2*1000,i//2*200))
o.save('work/bk/fold_all.jpg',quality=88)
