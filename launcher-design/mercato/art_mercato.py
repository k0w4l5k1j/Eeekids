# Pictures of Mercato and of its stall on the maths planet. python3 art_mercato.py OUTDIR -> PNG files. Drawings shared with gen.py and pianeta.py
import subprocess,sys,os,math
from PIL import Image
here=os.path.dirname(os.path.abspath(__file__)); out=sys.argv[1]
src=open(here+'/gen.py').read(); a,b=src.index('# 1 menu'),src.index("b=top('Mercato'"); exec(src[:src.index('S={}')]); exec(src[a:b])
p=open(here+'/pianeta.py').read(); exec(p[p.index('def stand'):p.index('def page')])
S={}
def add(n,w,h,body): S[n]=(w,h,body)
def c_(x,y,s): return f'<g transform="translate({x} {y})">{s}</g>'
add('mercato_sfondo',194,352,c_(0,-62,R(0,62,194,352,'#7d4fa3')+''.join(R(i*39,62,19,352,'#74479a') for i in range(5))+C(97,180,72,'#bfe6ff')))
add('mercato_banco',194,80,R(0,4,194,76,'#a9632f')+R(0,0,194,10,'#f0b765'))
def tenda(col): return ''.join(R(i*39,0,20,26,col)+R(i*39+20,0,19,26,'#fff') for i in range(5))
for i,c in enumerate(('#2c9e4b','#2f7de0','#ff8a3d','#e23c6a','#8b5cf0','#16b5a8')): add(f'mercato_tenda{i}',194,26,tenda(c))
add('mercato_lavagna',182,232,R(0,0,182,232,'#7a4420',12)+R(6,6,170,220,'#1f5b46',8)+R(6,6,170,4,'#17483a',2)+R(60,220,34,6,'#fff',3)+R(100,220,20,6,SUN,3))
for i,d in enumerate(icon): add(f'mercato_i{i}',78,78,C(39,39,38,'#fff')+G(39,41,.92,d))
star='M0 -11L3.300 -3.700L11 -3L5 2.200L7 10L0 6L-7 10L-5 2.200L-11 -3L-3.300 -3.700Z'
for j in (0,1): add(f'mercato_stella{j}',24,24,G(12,12,1,P(star,(K if j else '#dcae3c'))))
for v,r in ((200,26),(100,24),(50,24),(20,22),(10,20),(5,21),(2,18),(1,16)): add(f'mercato_m{v}',r*2+2,r*2+2,c_(r+1,r+1,coin(v,r)))
add('mercato_b500',74,46,note(5,'#cfd6dd','#7f8a96',74,46)); add('mercato_b1000',74,46,note(10,'#f0a79a','#b4564a',74,46))
add('mercato_orologio',216,216,c_(108,108,clock(107,0,0).split('<path d="M0 0L')[0]))
# goods, in a 44 x 44 box around 0 0
round_=lambda c,l,leaf='#2c9e4b': C(0,2,15,c)+C(-5,-3,4,l)+P('M0 -12Q8 -22 13 -14Q7 -9 0 -12Z',leaf)
goods=dict(
 mele=apple(), pane=G(0,0,.86,bread()),
 latte=P('M-11 -8L-7 -18H7L11 -8V18H-11Z','#eef6ff')+P('M-11 -8L-7 -18H7L11 -8Z','#2f7de0')+R(-11,0,22,10,'#2f7de0')+T(0,8.5,'latte',8,'#fff',700,'middle'),
 banane=P('M-16 -8Q-10 14 14 10Q19 9 18 5Q0 6 -9 -12Q-12 -16 -16 -8Z','#ffc52b')+P('M-16 -8Q-12 -16 -9 -12L-11 -17L-15 -16Z','#7a4420')+L('M-12 -5Q-5 10 14 7.500','#e0a316',1.8),
 uova=C(-8,2,9,'#f3dcc0')+C(8,2,9,'#f8e9d6')+C(0,-4,9,'#fff')+P('M-20 4H20L15 17H-15Z','#8d7aa6'),
 formaggio=P('M-19 4L12 -13Q19 -8 19 4Z','#ffe08a')+R(-19,4,38,12,'#ffc52b',2)+C(-6,10,3,'#dfa21c')+C(8,8,2.5,'#dfa21c')+C(8,-3,2.5,'#f0c04a'),
 arance=round_('#ff9a3d','#ffc58a'),
 carote=G(0,2,1,P('M-13 14L4 -9Q12 -10 11 -2Z','#ff7f32')+L('M8 -8Q8 -18 4 -19M9 -7Q14 -15 17 -14M9 -6Q16 -9 19 -7','#2c9e4b',3.2)+L('M-3 1L1 4M-7 7L-4 9','#d65f1a',1.8)),
 pomodori=C(0,3,15,'#e23c36')+C(-6,-2,3.6,'#ff9a90')+P('M0 -7L-9 -12L-3 -13L0 -19L3 -13L9 -12Z','#2c9e4b'),
 succo=R(-10,-10,20,28,'#ff9a3d',3)+R(-10,-2,20,12,'#fff')+C(0,4,4.5,'#ff9a3d')+L('M2 -10L5 -20L11 -21','#e23c6a',2.6),
 biscotti=C(-6,4,12,'#d99a5a')+C(8,-3,12,'#e6ae70')+''.join(C(x,y,2,'#6b3a1c') for x,y in ((-10,2),(-4,9),(5,-6),(12,-3),(6,3))),
 miele=R(-13,-9,26,27,'#ffb52b',6)+R(-14,-15,28,8,'#7a4420',3)+R(-13,-1,26,11,'#fff')+T(0,7.5,'miele',7.5,K,700,'middle'))
for n,d in goods.items(): add('mercato_g_'+n,44,44,c_(22,22,d))
def jug(full):
    b=P('M2 2H142L130 192H14Z','#dff3ff')
    if full: b=P('M2 2H142L130 192H14Z','#fff')+R(0,0,0,0,'#fff')
    return b+L('M2 2L14 192H130L142 2','#9cc9e8',3)
for i in (0,1): add(f'mercato_brocca{i}',144,196,jug(i))
add('mercato_bilancia',190,190,P('M40 60Q48 14 95 14Q142 14 150 60Z','#fffaf0')+P('M60 60Q70 28 95 24Q84 40 84 60Z','#eadfcc')+P('M14 56H176Q170 84 130 84H60Q20 84 14 56Z','#aebbd0')+R(84,82,22,22,'#59677f')+P('M34 102H156L176 184H14Z','#e23c6a')+R(46,122,98,40,'#1d2340',8))
b='<g opacity=".9">'+C(60,60,56,'#2f7de0')+'</g>'
add('moon_mercato',120,120,C(60,60,58,'#ffb45c')+P('M74 4A58 58 0 0 1 74 116A80 80 0 0 0 74 4Z','#ef8f36')+C(26,40,7,'#ef9a45')+C(38,98,6,'#ef9a45')+G(60,66,.4,stand(0).split('/>',1)[1]))
for on in (0,1): add('stall_mercato'+('_f' if on else ''),220,156,G(110,82,.92,stand(on)))
add('ground1',800,250,c_(0,-230,C(400,610,250,'#6fd3ff')+P('M500 381A250 250 0 0 1 650 610A330 330 0 0 0 500 381Z','#3498cf')+'<g fill="#3498cf" opacity=".55"><ellipse cx="290" cy="446" rx="34" ry="13"/><ellipse cx="478" cy="456" rx="24" ry="9"/></g>'))
add('esempio_mercato',340,150,R(0,0,340,150,'#59237c',18)+G(96,82,.78,stand(0).split('/>',1)[1])+G(222,46,.32,clock(107,10,10))+G(294,48,.5,wheel(66,[Y,V,Y,B]))+G(210,116,1,coin(200,24))+G(258,118,1,coin(50,22))+G(304,118,1,coin(20,20)))
W=1000;x=y=rh=0;pos={};h=''
for n,(w,q,d) in S.items():
    if x+w>W: x=0;y+=rh+4;rh=0
    pos[n]=(x,y,x+w,y+q); h+=f'<svg style="position:absolute;left:{x}px;top:{y}px" width="{w}" height="{q}" viewBox="0 0 {w} {q}">{d}</svg>'; x+=w+4; rh=max(rh,q)
css='<style>@font-face{font-family:Rubik;font-weight:700;src:url(%sRubik-Bold.ttf)}@font-face{font-family:Rubik;font-weight:500;src:url(%sRubik-Medium.ttf)}body{margin:0;background:transparent}svg{display:block;font-family:Rubik}</style>'%(F,F)
open('/tmp/am.html','w').write('<!doctype html><meta charset=utf-8>'+css+h)
subprocess.run(['google-chrome','--headless','--no-sandbox','--disable-gpu','--hide-scrollbars','--allow-file-access-from-files','--default-background-color=00000000',f'--window-size={W},{y+rh}','--virtual-time-budget=3000','--screenshot=/tmp/am.png','file:///tmp/am.html'],stderr=subprocess.DEVNULL)
im=Image.open('/tmp/am.png').convert('RGBA')
for n,r in pos.items(): im.crop(r).save(f'{out}/{n}.png',optimize=True)
o=Image.new('RGB',im.size,'#8a6aa8'); o.paste(im,(0,0),im); o.save('/tmp/am_look.png'); print(len(pos),im.size)
