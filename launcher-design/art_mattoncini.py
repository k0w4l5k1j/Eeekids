# Draws the pictures of the app "Mattoncini" into ../vm/system/base/art (named mattoncini_*, and esempio_mattoncini* for the help). The bricks are drawn by the app itself.
# Needs Python 3 with Pillow and Google Chrome. Run it from its own folder: python3 art_mattoncini.py BUILT_PROGRAM
import os,subprocess,sys,tempfile,glob
from PIL import Image
OUT='../vm/system/base/art'; tmp=tempfile.mkdtemp()
w='#ffffff'
L=lambda d,x=2.6,c=w:f'<path d="{d}" fill="none" stroke="{c}" stroke-width="{x}" stroke-linecap="round" stroke-linejoin="round"/>'
P=lambda d,c=w,o=1:f'<path d="{d}" fill="{c}" opacity="{o}"/>'
sp=[('t0',22,22,P('M3 13H19V20H3ZM5 10.500H9V13H5ZM13 10.500H17V13H13Z')+L('M11 1.500V7M8 4.800L11 7.800L14 4.800',2.2)),
 ('t1',22,22,L('M11 2V20M2 11H20M8 5L11 2L14 5M8 17L11 20L14 17M5 8L2 11L5 14M17 8L20 11L17 14',2.2)),
 ('t2',22,22,P('M19.500 2.500Q21 4 19.500 6L12 14L8.500 10.500L16.500 2.500Q18 1 19.500 2.500Z')+P('M7.300 11.700L10.800 15.200Q10.500 20.500 2 20Q4.500 18 4.300 15Q4.500 12 7.300 11.700Z')),
 ('t3',22,22,P('M12.500 3L20 10.500L15 15.500L7.500 8Z')+P('M6.500 9L14 16.500L11.500 19H7L2.500 14.500Q1.500 13.500 2.500 12.800Z',w,.75)+L('M11 20H20',2)),
 ('gira',20,20,L('M16.500 11A6.500 6.500 0 1 1 13.500 5M10.500 1.500L14 5L10.500 8.500',2.5)),
 ('vista',20,20,P('M10 5L18 9L10 13L2 9Z')+L('M2.500 13.500Q6 18 12 17M10 14.200L12.800 16.900L10 19.200',2)),
 ('moon',120,120,'<circle cx="60" cy="60" r="56" fill="#f1e8fb"/>'+P('M99.6 20.4A56 56 0 0 1 20.4 99.6A70 70 0 0 0 99.6 20.4Z','#cdb8e4'))]
x=0; h=''; pos=[]
for n,a,b,s in sp: h+=f'<svg style="position:absolute;left:{x}px;top:0" width="{a}" height="{b}" viewBox="0 0 {a} {b}">{s}</svg>'; pos.append((n,x,a,b)); x+=a+4
open(tmp+'/a.html','w').write('<!doctype html><meta charset=utf-8><style>body{margin:0;background:transparent}</style>'+h)
subprocess.run(['google-chrome','--headless','--no-sandbox','--disable-gpu','--hide-scrollbars','--default-background-color=00000000',f'--window-size={max(x,500)},200','--screenshot='+tmp+'/a.png','file://'+tmp+'/a.html'],stderr=subprocess.DEVNULL,check=True,timeout=60)
im=Image.open(tmp+'/a.png').convert('RGBA')
subprocess.run([os.path.realpath(sys.argv[1]),'foto',tmp],check=True)
for n,x,a,b in pos:
    q=im.crop((x,0,x+a,b))
    if n=='moon': q.alpha_composite(Image.open(tmp+'/moon_pezzi.png').convert('RGBA'))
    q.save(f'{OUT}/mattoncini_{n}.png',optimize=True)
for f in glob.glob(tmp+'/mattoncini_m*.png')+glob.glob(tmp+'/esempio_mattoncini*.png'): Image.open(f).save(f'{OUT}/'+os.path.basename(f),optimize=True)
