# Draws the pictures of the app "Fumetti" (all named fumetti_*, and moon_fumetti). usage: art_fumetti.py [folder], default ../vm/system/base/art
# Takes the scenes and small helpers from art_cartoni.py, which must be next to this file (or in the folder ART_CARTONI).
import os,sys,math,subprocess,random
from PIL import Image
here=os.path.dirname(os.path.abspath(__file__))
src=open(os.path.join(os.environ.get('ART_CARTONI',here),'art_cartoni.py')).read()
exec(src.split('for n,b in B.items()')[0]); sp.clear()
OUT=os.path.abspath(sys.argv[1] if len(sys.argv)>1 else '../vm/system/base/art')
INK='<defs><filter id="ink" x="-10%" y="-10%" width="120%" height="120%"><feMorphology in="SourceAlpha" operator="dilate" radius="1.5"/><feComponentTransfer result="d"><feFuncR type="discrete" tableValues="0.13"/><feFuncG type="discrete" tableValues="0.06"/><feFuncB type="discrete" tableValues="0.2"/></feComponentTransfer><feMerge><feMergeNode in="d"/><feMergeNode in="SourceGraphic"/></feMerge></filter></defs>'
# ---------------------------------------------------------------- characters, 120x150: the same bones for all, six poses
#        head      lean  left elbow, hand     right elbow, hand    left knee, foot      right knee, foot   hip
POSE=[((60,43),0,((40,90),(37,104)),((80,90),(83,104)),((52,122),(51,139)),((68,122),(69,139)),(60,106)),   # fermo
      ((60,43),0,((40,90),(37,104)),((90,78),(96,58)),((52,122),(51,139)),((68,122),(69,139)),(60,106)),    # saluta
      ((60,44),0,((33,72),(22,52)),((87,72),(98,52)),((46,118),(36,130)),((74,118),(84,130)),(60,104)),     # evviva
      ((58,43),0,((38,90),(36,104)),((86,82),(106,80)),((50,122),(49,139)),((66,122),(67,139)),(58,106)),   # indica
      ((67,43),8,((40,82),(30,94)),((88,88),(99,76)),((44,120),(24,124)),((80,116),(84,137)),(58,104)),     # corre
      ((54,59),0,((36,104),(33,120)),((76,102),(84,114)),((72,122),(94,134)),((80,116),(104,128)),(54,120))] # seduto
CHARS={}
def ch(n,**k): CHARS[n]=k
hair=lambda c,d:(lambda:'',lambda:P('M32 42C28 12 48 6 62 8C82 9 92 24 88 42C84 34 80 30 74 26C64 31 48 31 42 27C37 31 34 36 32 42Z',c)+P('M74 26C80 30 84 34 88 42C91 30 88 20 80 14Z',d))
def h_bambina(): return P('M30 34C18 30 8 40 12 62C22 60 28 52 32 44Z','#c9541c')+P('M90 34C102 30 112 40 108 62C98 60 92 52 88 44Z','#a8410f')+C(30,38,4.5,'#ffc52b')+C(90,38,4.5,'#ffc52b')
def h_amica(): return C(60,12,13,'#1f1830')+P('M30 44C26 66 32 72 38 72H82C88 72 94 66 90 44Z','#1f1830')
def h_maga(): return P('M30 40C22 70 26 84 34 86H86C94 84 98 70 90 40Z','#8b5cf0')+P('M76 86H86C94 84 98 70 90 40Z','#6d3fd0')
ch('bambino',skin=SK,sk2=SK2,top='#e23c36',top2='#b92420',leg='#2f6df4',leg2='#2350bd',shoe='#7a4a26',front=hair('#5a3418','#432510')[1])
ch('bambina',skin=SK,sk2=SK2,top='#8b5cf0',top2='#6d3fd0',leg='#ff8fd0',leg2='#d968ad',shoe='#7a4a26',skirt=1,back=h_bambina,front=lambda:P('M32 42C28 10 50 7 60 8C80 7 92 22 88 42C84 32 78 26 66 20C60 28 44 30 38 30C35 34 33 38 32 42Z','#e06a2b')+P('M66 20C78 26 84 32 88 42C91 28 86 16 74 11Z','#c9541c'))
ch('amico',skin='#9a5f38',sk2='#7a4626',top='#ffc52b',top2='#e09f12',leg='#25913f',leg2='#1b6f2f',shoe='#eef0fa',front=lambda:''.join(C(x,y,9,c) for x,y,c in((34,32,'#241a2a'),(40,22,'#2f2438'),(50,16,'#241a2a'),(61,14,'#2f2438'),(72,17,'#241a2a'),(81,24,'#2f2438'),(86,33,'#241a2a'),(56,23,'#241a2a'),(68,24,'#2f2438'))))
ch('amica',skin='#f3d0a0',sk2='#d9a96f',top='#12b8a6',top2='#0c8f81',leg='#39406e',leg2='#262b50',shoe='#e23c36',back=h_amica,front=lambda:P('M32 44C28 12 48 9 60 9C76 9 92 16 88 44C85 36 84 32 82 30H38C36 32 34 38 32 44Z','#2f2645')+R(50,5,20,4,'#e23c36',2))
ch('nonna',skin=SK,sk2=SK2,top='#d968ad',top2='#b04888',leg='#7a4a86',leg2='#5e3568',shoe='#4a2b17',skirt=1,back=lambda:C(60,10,12,'#d9dcea')+C(36,28,12,'#c3c7da')+C(84,28,12,'#c3c7da'),front=lambda:P('M32 40C30 12 50 9 60 9C74 9 90 14 88 40C84 28 74 22 60 22C46 22 36 28 32 40Z','#e8eaf4'),over=lambda:'<g fill="none" stroke="#2350bd" stroke-width="2">'+'<circle cx="49.500" cy="46" r="8.500"/><circle cx="70.500" cy="46" r="8.500"/><path d="M58 45Q60 43 62 45"/></g>')
ch('eroina',skin='#c98a5a',sk2='#a86c40',top='#2f6df4',top2='#2350bd',leg='#2f6df4',leg2='#2350bd',shoe='#e23c36',glove='#e23c36',cape='#e23c36',emblem=1,back=lambda:P('M30 40C24 64 28 76 34 78H86C92 76 96 64 90 40Z','#2a1a14'),front=lambda:P('M32 42C28 10 50 8 60 8C80 8 92 20 88 42C82 32 76 28 70 22C62 28 44 28 38 28C34 34 33 38 32 42Z','#3d271d')+P('M33 40Q46 34 60 39Q74 34 87 40Q89 54 74 56Q64 55 60 50Q56 55 46 56Q31 54 33 40Z','#e23c36')+E(50,46,7.5,7,W)+E(70,46,7.5,7,W))
ch('pirata',skin=SK,sk2=SK2,top='#eef0fa',top2='#c3cbe2',leg='#39406e',leg2='#262b50',shoe='#1d1d2b',stripes=1,front=lambda:P('M34 48C32 66 44 80 60 80C76 80 88 66 86 48C84 58 78 60 72 60H48C42 60 36 58 34 48Z','#5a3418')+E(60,62,12,6,SK)+P('M22 32C30 20 40 22 44 10C54 2 66 2 76 10C80 22 90 20 98 32C76 24 44 24 22 32Z','#1d1d2b')+P('M22 32C44 24 76 24 98 32L95 35C76 28 44 28 25 35Z','#ffc52b')+C(60,14,5,W)+R(57,17,6,4,W,1)+C(58,14,1.2,K)+C(62,14,1.2,K))
ch('maga',skin='#f3d0a0',sk2='#d9a96f',top='#4b2f9c',top2='#372077',leg='#4b2f9c',leg2='#372077',shoe='#1d1d2b',skirt=2,back=h_maga,front=lambda:P('M32 42C30 26 40 22 60 22C80 22 90 26 88 42C82 32 74 30 60 30C46 30 38 32 32 42Z','#a98bff')+E(60,26,42,7,'#372077')+P('M34 25C40 12 50 0 76 -6C70 4 82 16 86 25Q60 32 34 25Z','#4b2f9c')+P('M35 24Q60 31 85 24L83 18Q60 25 38 18Z','#ffc52b')+M(52,2,.13,star(5,46,20,'#ffd45c')))
ch('astronauta',skin=SK,sk2=SK2,top='#eef0fa',top2='#c3cbe2',leg='#eef0fa',leg2='#c3cbe2',shoe='#7a7f92',glove='#7a7f92',pack=1,back=lambda:C(60,43,35,'#dfe4f2'),front=lambda:P('M36 36C36 20 50 14 60 14C74 14 84 22 84 36C78 28 70 26 64 24C56 30 44 30 36 36Z','#5a3418')+f'<circle cx="60" cy="43" r="31" fill="#6fd3ff" opacity=".16"/><circle cx="60" cy="43" r="32.500" fill="none" stroke="#eef0fa" stroke-width="5"/>'+L('M38 32Q43 22 52 19',W,4)+C(26,44,5,'#e23c36')+C(94,44,5,'#e23c36'))
muz=lambda c,n='#35104f':E(60,57,15,10,c)+P('M55 51H65Q62 57 60 57Q58 57 55 51Z',n)
ch('gatto',skin='#ff9d4d',sk2='#e67a26',top='#2f9df4',top2='#1b77cc',leg='#ff9d4d',leg2='#e67a26',shoe='#fff',tail=('#e67a26',7),glove='#fff',back=lambda:P('M34 36L30 4L56 20Z','#ff9d4d')+P('M86 36L90 4L64 20Z','#e67a26')+P('M37 28L35 12L49 21Z','#ffb0c4')+P('M83 28L85 12L71 21Z','#ffb0c4'),front=lambda:muz(W,'#e2456a')+L('M54 18V27M60 16V28M66 18V27','#d9641a',3.5)+L('M30 54L16 51M30 59L17 62M90 54L104 51M90 59L103 62',K,1.4))
ch('cane',skin='#c98a4b',sk2='#9c6530',top='#34b257',top2='#25913f',leg='#c98a4b',leg2='#9c6530',shoe='#f1d9b8',tail=('#9c6530',9),glove='#f1d9b8',front=lambda:E(71,44,13,14,'#f1d9b8')+muz('#f1d9b8')+P('M40 18C22 16 16 34 20 56C28 62 36 54 36 42Z','#8a5527')+P('M80 18C98 16 104 34 100 56C92 62 84 54 84 42Z','#74441c'))
ch('robot',skin='#c3cbe2',sk2='#9aa6c4',top='#9aa6c4',top2='#7a86a8',leg='#7a7f92',leg2='#5d6275',shoe='#ff9d4d',glove='#ff9d4d',square=1,emblem=2,back=lambda:L('M60 16V4',"#7a7f92",4)+C(60,3,6,'#e23c36')+R(22,36,12,18,'#7a7f92',4)+R(86,36,12,18,'#5d6275',4),front=lambda:R(37,30,46,38,'#dff8ff',9))
ch('alieno',skin='#7fdc6a',sk2='#52b03f',top='#e667b4',top2='#c2458f',leg='#4b2f9c',leg2='#372077',shoe='#ffc52b',back=lambda:L('M46 20Q42 6 34 4M74 20Q78 6 86 4','#52b03f',4)+C(33,3,6,'#ffd45c')+C(87,3,6,'#ffd45c')+P('M34 44L12 32Q16 54 34 56Z','#7fdc6a')+P('M86 44L108 32Q104 54 86 56Z','#52b03f'),front=lambda:C(42,24,3.5,'#52b03f')+C(50,20,2.4,'#52b03f')+C(80,30,3,'#3d9130'))
ch('drago',skin='#3cb45a',sk2='#25853d',top='#3cb45a',top2='#25853d',leg='#3cb45a',leg2='#25853d',shoe='#ffd45c',belly='#d8f3a8',wings=1,tail=('#25853d',11),back=lambda:P('M40 22L34 0L54 14Z','#ffd45c')+P('M80 22L86 0L66 14Z','#e89f0c'),front=lambda:E(60,58,17,11,'#8edb7f')+C(55,53,1.8,'#25853d')+C(65,53,1.8,'#25853d')+P('M54 16L60 4L66 16Z','#ff7a3d')+P('M56 26L60 14L64 26Z','#ff7a3d'))
def figure(c,i):
    g=CHARS[c]; (hx,hy),lean,la,ra,ll,rl,(px,py)=POSE[i]; sk,sk2=g['skin'],g['sk2']; top,top2=g['top'],g['top2']; sh=(hx-60)*.55+60; sy=hy+34
    if i==5: sh=54
    hand=g.get('glove',sk); s=''; ls,rs=(sh-13,sy),(sh+13,sy)
    def limb(a,b,c1,w): return L(f'M{a[0]} {a[1]}L{b[0]} {b[1]}',c1,w)
    if 'cape' in g: s+=P(f'M{sh-14} {sy-5}H{sh+14}L{px+(30 if i!=4 else 4)} {py+22}Q{px-(4 if i!=4 else 30)} {py+30} {px-(30 if i!=4 else 46)} {py+(22 if i!=4 else 2)}Z',g['cape'])
    if 'wings' in g: s+=P(f'M{sh-8} {sy+4}L{sh-46} {sy-22}Q{sh-46} {sy+2} {sh-36} {sy+8}Q{sh-34} {sy+16} {sh-24} {sy+16}Q{sh-18} {sy+22} {sh-8} {sy+18}Z','#ff9d4d')+P(f'M{sh+8} {sy+4}L{sh+46} {sy-22}Q{sh+46} {sy+2} {sh+36} {sy+8}Q{sh+34} {sy+16} {sh+24} {sy+16}Q{sh+18} {sy+22} {sh+8} {sy+18}Z','#e67a26')
    if 'tail' in g: s+=L(f'M{px-6} {py}Q{px-30} {py+12} {px-34} {py-10}',*g['tail'])
    if 'pack' in g: s+=R(sh-21,sy-6,42,36,'#9aa6c4',8)
    def leg(k,l,col,x):
        a=(px+x,py); foot=f'<g transform="translate({l[1][0]} {l[1][1]})">'+(P('M-6 -4H4Q12 -3 12 4H-6Z',g['shoe']) if x>0 or i in(4,5) else P('M6 -4H-4Q-12 -3 -12 4H6Z',g['shoe']))+'</g>'
        return L(f'M{a[0]} {a[1]}L{l[0][0]} {l[0][1]}L{l[1][0]} {l[1][1]-2}',col,11)+foot
    lc,lc2=(g['leg'],g['leg2']) if g.get('skirt')!=1 else (sk,sk2)
    s+=leg(0,ll,lc2,-7)+leg(1,rl,lc,7)
    # body
    b=f'M{sh-12} {sy-6}Q{sh} {sy-9} {sh+12} {sy-6}Q{sh+17} {sy-3} {sh+16} {sy+6}L{px+14} {py+4}Q{px} {py+9} {px-14} {py+4}L{sh-16} {sy+6}Q{sh-17} {sy-3} {sh-12} {sy-6}Z'
    side=f'M{sh+6} {sy-7}Q{sh+17} {sy-6} {sh+16} {sy+6}L{px+14} {py+4}Q{px+10} {py+7} {px+4} {py+7}Q{sh+11} {(sy+py)/2} {sh+6} {sy-7}Z'
    if g.get('square'): b=f'M{sh-17} {sy-6}H{sh+17}L{px+16} {py+6}H{px-16}Z'
    if g.get('skirt'):
        e=(20,26)[g['skirt']-1]; yy=py+(8,24)[g['skirt']-1]*(1 if i!=5 else .3)
        s+=P(f'M{sh-9} {sy+14}H{sh+9}L{px+e} {yy}Q{px} {yy+6} {px-e} {yy}Z',g['leg'])+P(f'M{sh+4} {sy+14}H{sh+9}L{px+e} {yy}Q{px+e*.6} {yy+4} {px+e*.4} {yy+3}Z',g['leg2'])
        if g['skirt']==1: b=b.replace(f'L{px+14} {py+4}Q{px} {py+9} {px-14} {py+4}',f'L{(sh+px)/2+13} {py-6}Q{px} {py-2} {(sh+px)/2-13} {py-6}'); side=side.replace(f'L{px+14} {py+4}Q{px+10} {py+7} {px+4} {py+7}',f'L{(sh+px)/2+13} {py-6}Q{px+8} {py-4} {px+4} {py-4}')
    s+=P(b,top)+P(side,top2)
    if 'belly' in g: s+=E((sh+px)/2,(sy+py)/2+2,10,15,g['belly'])
    if 'stripes' in g: s+=''.join(L(f'M{sh-14+(px-sh)*k} {sy+4+k*22}H{sh+14+(px-sh)*k}','#e23c36',4) for k in(.05,.45,.85))
    if g.get('emblem')==1: s+=M((sh+px)/2-9,sy+3,.18,star(5,50,22,'#ffd45c'))+L(f'M{px-13} {py}H{px+13}','#ffd45c',4)
    if g.get('emblem')==2: s+=R((sh+px)/2-10,sy+4,20,12,K,3)+C((sh+px)/2-4,sy+10,2.5,'#e23c36')+C((sh+px)/2+4,sy+10,2.5,'#34b257')
    if c=='astronauta': s+=R(sh-9,sy+8,18,11,'#2f9df4',2)+C(sh-4,sy+13.5,2.4,'#e23c36')+C(sh+3,sy+13.5,2.4,'#ffc52b')
    if c=='maga': s+=L(f'M{sh-12} {sy+15}H{sh+12}','#ffc52b',4)
    # head
    h=g.get('back',lambda:'')()
    if g.get('square'): h+=R(32,17,56,55,sk,12)+R(76,17,12,55,sk2,10)
    else: h+=C(33,47,5,sk)+C(87,47,5,sk2)+C(60,43,28,sk)+P('M80 24A28 28 0 0 1 46 67A33 33 0 0 0 80 24Z',sk2,'opacity=".55"')
    h+=g.get('front',lambda:'')()
    s+=R(sh-4,sy-12,8,9,sk2)+f'<g transform="translate({hx-60} {hy-43})">{h}</g>'
    # arms on top
    def arm(a,m,col,col2,point,right):
        e,hd=m; mid=(e[0]+(hd[0]-e[0])*.25,e[1]+(hd[1]-e[1])*.25)
        o=limb(e,hd,hand if hand!=sk else sk,8)+C(hd[0],hd[1],5.6,hand)
        if 'glove' in g: o=limb(e,hd,col,8)+C(hd[0],hd[1],6.2,hand)
        if point: o+=L(f'M{hd[0]} {hd[1]-2}L{hd[0]+10} {hd[1]-3}',hand,4)
        return o+L(f'M{a[0]} {a[1]}L{e[0]} {e[1]}'+(f'L{mid[0]} {mid[1]}'),col,9.5)
    s+=arm(ls,la,top2,top2,0,0)+arm(rs,ra,top,top2,i==3,1)
    if c=='maga' and i in(1,2,3): x,y=ra[1]; s+=L(f'M{x} {y}L{x+7} {y-18}','#8a5a2b',3)+M(x+1,y-29,.14,star(5,50,22,'#ffd45c'))
    return s+(f'<g transform="translate({hx-60} {hy-43})">{g["over"]()}</g>' if 'over' in g else '')
for n in CHARS:
    for i in range(6): svg(f'p_{n}{i}',256,320,INK+'<g filter="url(#ink)">'+figure(n,i)+'</g>','-6 -14 132 165')
# ---------------------------------------------------------------- faces: put with their middle on the middle of the head; 64x56 around (0,0)
eye=lambda x,y=3:E(x,y,3.5,4.8,K)+C(x+1.2,y-1.6,1.3,W)
big=lambda x,r=6.6,p=2.6:C(x,2,r,K)+C(x,2,r-1.4,W)+C(x,2,p,K)
arc=lambda x,d:L(f'M{x-5} {4}Q{x} {4-d} {x+5} 4',K,2.8)
brow=lambda x,a,b:L(f'M{x-5} {a}L{x+5} {b}',K,2.8)
FACE=[eye(-10.5)+eye(10.5)+L('M-7 13Q0 20 7 13',K,2.6),
 arc(-10.5,8)+arc(10.5,8)+P('M-9 11H9Q8 24 0 24Q-8 24 -9 11Z',K)+P('M-5 20Q0 15 5 20Q3 23 0 23Q-3 23 -5 20Z','#ff7a8c')+R(-6,11,12,3,W,1),
 eye(-10.5)+arc(10.5,-6)+L('M-5 14Q3 20 8 11',K,2.6)+brow(-10,-6,-7),
 big(-10.5)+big(10.5)+brow(-11,-9,-11)+brow(11,-11,-9)+E(0,17,4.2,6,K),
 eye(-10.5,4)+eye(10.5,4)+brow(-11,-3,-7)+brow(11,-7,-3)+L('M-7 19Q0 11 7 19',K,2.6)+P('M15 8Q20 15 15.500 18Q10.500 16 15 8Z','#6fd3ff',f'stroke="{K}" stroke-width=".9"'),
 eye(-10.5,4)+eye(10.5,4)+brow(-10,-6,0)+brow(10,0,-6)+P('M-9 13Q0 9 9 13V20Q0 16 -9 20Z',K)+L('M-6 15.500Q0 12.800 6 15.500',W,2.4),
 big(-10.5,7,1.7)+big(10.5,7,1.7)+brow(-12,-7,-11)+brow(12,-11,-7)+L('M-9 16L-5 13L-1 17L3 13L7 17L10 14',K,2.6)+P('M22 -8Q27 0 22.500 3Q17.500 1 22 -8Z','#6fd3ff',f'stroke="{K}" stroke-width=".9"'),
 arc(-10.5,-5)+arc(10.5,-5)+E(0,16,3.2,2.6,K)]
k=256/132
for i,f in enumerate(FACE):
    svg(f'v{i}',128,112,f,f'{-64/k} {-56/k} {128/k} {112/k}')
    svg(f'vi{i}',34,34,C(0,2,25.5,'#ffd986')+f,'-26 -24 52 52')
# ---------------------------------------------------------------- more scenes, 560x328 like those of Cartoni
flo=lambda c,d,y=236:R(0,y,560,328-y,c)+''.join(L(f'M{280+(x-280)*.7:.0f} {y}L{280+(x-280)*1.5:.0f} 328',d,2.5) for x in range(-60,640,70))
B.pop('bianco')
B['camera']=R(0,0,560,328,'#a9d8f0')+''.join(R(x,0,20,236,'#9bcde8') for x in range(0,560,40))+R(196,30,120,104,W,4)+R(204,38,104,88,'#23315f')+C(280,66,14,'#fff3bf')+''.join(C(x,y,1.8,W) for x,y in((220,54),(240,84),(228,104),(262,100),(294,108)))+R(253,38,6,88,W)+R(204,79,104,6,W)+P('M184 24H214Q212 90 190 146H184ZM328 24H298Q300 90 322 146H328Z','#ffc52b')+R(368,52,150,8,'#8a5a2b',2)+''.join(R(x,y,w,52-y,c,1) for x,y,w,c in((376,18,12,'#e23c36'),(390,24,10,'#2f6df4'),(402,14,14,'#34b257'),(418,22,10,'#ffc52b'),(432,18,12,'#8b5cf0')))+C(486,38,14,'#ff7a3d')+flo('#d9a066','#c08a50')+E(290,286,150,26,'#e667b4')+E(290,286,118,19,'#ff9fd2')+R(20,176,16,100,'#7a4a26',4)+R(20,212,166,46,'#8a5a2b',6)+R(28,190,154,40,W,8)+R(66,192,120,48,'#2f6df4',8)+R(66,192,120,12,'#6fa0ff',6)+R(30,180,48,24,W,10)+R(178,220,12,58,'#7a4a26',4)+R(420,170,110,82,'#8a5a2b',4)+R(428,180,94,28,'#a8713a',3)+R(428,214,94,28,'#a8713a',3)+C(475,194,3.5,K)+C(475,228,3.5,K)+P('M462 170V150H478V170Z','#c9ccd8')+P('M446 150L456 122H484L494 150Z','#ffd45c')
B['scuola']=R(0,0,560,328,'#ffe7b8')+R(0,200,560,36,'#e8c57e')+R(120,28,320,140,'#8a5a2b',5)+R(130,38,300,120,'#1f6b4a')+L('M160 70H250M160 92H220M320 120L344 76L368 120ZM390 74A18 18 0 1 1 389.900 74',W,3.5)+R(180,164,60,6,W,2)+C(64,64,28,W)+f'<circle cx="64" cy="64" r="28" fill="none" stroke="#e23c36" stroke-width="6"/>'+L('M64 64V46M64 64L76 70',K,4)+R(468,36,70,86,'#6fd3ff',3)+R(468,86,70,36,'#7ec95f')+R(500,36,6,86,W)+f'<rect x="468" y="36" width="70" height="86" fill="none" stroke="#fff" stroke-width="7"/>'+flo('#c98a4b','#b17638')+''.join(R(x+8,262,8,50,'#5d6275')+R(x+94,262,8,50,'#5d6275')+R(x,248,110,16,c,4)+R(x+14,238,40,10,d,2) for x,c,d in((20,'#ffb45c','#e23c36'),(226,'#ffb45c','#2f6df4'),(430,'#ffb45c','#34b257')))
B['bosco']=bands(['#bfe8c8','#a6dcb4','#8fcf9f'],0,270)+''.join(R(x,0,w,240,'#5f9d74') for x,w in((30,18),(96,14),(170,20),(250,14),(330,18),(410,14),(480,20),(530,14)))+''.join(R(x,0,w,262,c)+R(x+w*.62,0,w*.38,262,d)+P(f'M{x-14} 266Q{x} 250 {x} 220H{x+w}Q{x+w} 250 {x+w+14} 266Z',c) for x,w,c,d in((56,38,'#7a4f2c','#5e3a1c'),(446,44,'#7a4f2c','#5e3a1c'),(280,28,'#8a5f3a','#6b431c')))+''.join(C(x,y,r,c) for x,y,r,c in((20,10,56,'#2f8f4c'),(90,-6,60,'#25793c'),(170,8,52,'#2f8f4c'),(250,-10,58,'#25793c'),(330,6,54,'#2f8f4c'),(410,-8,60,'#25793c'),(490,8,56,'#2f8f4c'),(556,-4,56,'#25793c')))+P('M0 252Q160 230 300 250T560 244V328H0Z','#4c9a45')+P('M210 328Q250 280 230 250H290Q300 284 360 328Z','#d9b27a')+''.join(P(f'M{x} {y}Q{x+2} {y-18} {x-8} {y-26}Q{x+8} {y-22} {x+8} {y-6}Q{x+12} {y-22} {x+24} {y-24}Q{x+14} {y-14} {x+14} {y}Z','#2f7d35') for x,y in((130,290),(400,300),(20,310),(520,286)))+''.join(R(x-4,y-14,8,14,W,3)+P(f'M{x-13} {y-12}Q{x} {y-32} {x+13} {y-12}Z','#e23c36')+C(x-4,y-18,2,W)+C(x+5,y-16,2,W) for x,y in((180,300),(440,286),(456,294)))
B['spiaggia']=bands(['#7fd0ff','#9adcff','#b7e8ff','#d3f2ff'],0,170)+C(420,60,28,'#ffd45c')+cloud(40,0,.8)+cloud(250,24,.5)+R(0,150,560,100,'#2f9df4')+wave(176,4,8,'#4fb2f8')+wave(206,5,7,'#74c8fb')+wave(228,5,5,'#c9eeff')+wave(236,5,5,'#f6dc9a')+P('M0 284Q200 262 560 292V328H0Z','#e8c679')+P('M470 262Q486 180 462 116L474 112Q502 180 490 262Z','#a8713a')+''.join(T(a,468,112,P('M468 112Q500 84 536 104Q500 100 468 118Z',c)) for a,c in((-10,'#25913f'),(28,'#34b257'),(-70,'#34b257'),(-120,'#25913f'),(-165,'#34b257'),(160,'#25913f')))+C(464,120,6,'#7a4a26')+C(474,122,6,'#5e3a1c')+R(92,196,5,86,'#eef0fa',2)+P('M34 206A62 50 0 0 1 156 206Z','#e23c36')+P('M74 206Q78 168 95 156Q112 168 116 206Z',W)+R(60,280,84,8,'#8b5cf0',4)+P('M296 292H330L326 268H300Z','#ffc52b')+L('M300 268Q313 246 326 268','#e09f12',3)
B['astronave']=R(0,0,560,328,'#39406e')+P('M0 0H560V40L500 60H60L0 40Z','#4c548a')+P('M70 66H490L520 190H40Z','#9aa6c4')+P('M82 76H478L504 180H56Z','#120a33')+''.join(C(rnd(96,470),rnd(82,172),random.choice((1,1.6,2.2)),W) for _ in range(46))+C(392,128,30,'#ff7a3d')+P('M410 104A30 30 0 0 1 368 146A40 40 0 0 0 410 104Z','#c9541c')+C(170,112,12,'#6fd3ff')+R(274,68,10,118,'#9aa6c4')+R(0,190,560,46,'#2a3059')+''.join(R(x,200,44,24,c,4)+R(x+6,205,26,4,W,2) for x,c in((60,'#2f9df4'),(456,'#e23c36')))+''.join(C(x,212,7,c) for x,c in zip(range(130,440,28),('#e23c36','#ffc52b','#34b257','#6fd3ff')*3))+R(0,236,560,92,'#5a639a')+''.join(L(f'M{280+(x-280)*.7:.0f} 236L{280+(x-280)*1.6:.0f} 328','#474f82',3) for x in range(-60,640,80))+L('M0 276H560','#474f82',3)
B['caverna']=R(0,0,560,328,'#2b2140')+P('M0 0H560V328H470Q520 200 440 110Q360 40 250 56Q120 70 90 170Q70 250 110 328H0Z','#4a3a63')+P('M0 0H560V60Q500 40 470 88Q380 4 250 30Q120 40 60 130Q30 220 50 328H0Z','#5d4b7a')+''.join(P(f'M{x} {y}H{x+w}L{x+w*.5} {y+h}Z',c) for x,y,w,h,c in((150,40,30,64,'#5d4b7a'),(210,20,24,60,'#6d5a8c'),(300,20,32,76,'#5d4b7a'),(368,26,24,58,'#6d5a8c'),(420,44,26,60,'#5d4b7a')))+P('M0 268Q160 246 300 262T560 256V328H0Z','#6d5a8c')+P('M0 296Q200 278 560 300V328H0Z','#7d6a9c')+''.join(P(f'M{x} {y}L{x+8} {y-h}L{x+18} {y}Z',c)+P(f'M{x+8} {y-h}L{x+18} {y}H{x+10}Z',d) for x,y,h,c,d in((120,272,50,'#6fd3ff','#3498cf'),(134,276,34,'#9fe4ff','#6fd3ff'),(104,278,30,'#6fd3ff','#3498cf'),(420,268,56,'#ff8fd0','#d968ad'),(438,272,36,'#ffb8e2','#ff8fd0'),(404,274,30,'#ff8fd0','#d968ad')))+E(270,276,34,6,'#ffd45c')+P('M240 276Q270 246 300 276Z','#ffc52b')+''.join(C(x,y,4,'#ffe58f') for x,y in((256,268),(270,260),(284,268),(236,278),(308,279)))
B['notte']=bands(['#1b1447','#251a5c','#32246f','#453084'],0,250)+stars(70,150)+C(90,60,28,'#fff3bf')+C(102,52,24,'#1f174e')+''.join(R(x,250-h,w,h,'#2a2058') for x,w,h in((0,60,130),(66,50,170),(300,60,150),(366,54,190),(486,74,140)))+house(120,86,120,'#4b3a86','#372a68','#ffd45c')+house(214,70,150,'#5a4596','#413074','#ffd45c')+house(424,80,110,'#4b3a86','#372a68','#ffd45c')+R(0,250,560,14,'#7a74a0')+R(0,264,560,64,'#332c52')+''.join(R(x,293,44,6,'#c9c3e6',2) for x in range(12,560,80))+P('M352 110L300 264H420L366 110Z','#ffe58f','opacity=".22"')+R(354,104,7,150,'#1d1638')+R(340,98,36,10,'#1d1638',4)+R(346,108,24,7,'#fff3bf',3)
def small(n,w,h,b,vb): svg(n,w,h,b,vb)
for n,b in B.items(): svg('f_'+n,800,469,b,'0 0 560 328'); svg('f_'+n+'_s',84,56,b,'34 0 492 328')
# ---------------------------------------------------------------- things
O={}
O['forziere']=R(8,46,84,44,'#8a5a2b',5)+R(8,46,84,10,'#6b431c')+P('M8 46C8 20 24 14 34 14H66C76 14 92 20 92 46Z','#a8713a')+R(18,14,9,76,'#ffc52b')+R(73,14,9,76,'#e09f12')+R(41,38,18,22,'#ffd45c',4)+C(50,47,3.6,K)+R(48.5,47,3,8,K)
O['torta']=R(16,52,68,36,'#ffb8d8',6)+P('M16 58Q16 46 24 46H76Q84 46 84 58Q78 68 72 58Q66 70 58 59Q50 70 42 59Q34 70 28 58Q22 68 16 58Z',W)+R(10,86,80,6,'#c3cbe2',3)+''.join(R(x,26,6,20,c,2)+P(f'M{x+3} 10Q{x+10} 20 {x+3} 24Q{x-4} 20 {x+3} 10Z','#ffc52b') for x,c in((29,'#2f6df4'),(47,'#e23c36'),(65,'#34b257')))
O['lampadina']=P('M50 6C28 6 16 22 18 40C20 54 34 58 36 72H64C66 58 80 54 82 40C84 22 72 6 50 6Z','#ffd45c')+P('M62 9C80 16 84 28 82 40C80 54 66 58 64 72H54C56 54 76 40 62 9Z','#ffb92e')+L('M42 70L38 46L50 54L62 46L58 70','#e67a26',3)+R(36,72,28,7,'#9aa6c4',3)+R(38,80,24,7,'#7a7f92',3)+R(43,88,14,6,'#5d6275',3)
O['regalo']=R(14,40,72,52,'#8b5cf0',4)+R(8,28,84,18,'#a98bff',4)+R(42,28,16,64,'#ffc52b')+P('M50 28C40 4 16 8 24 22Q30 30 50 28ZM50 28C60 4 84 8 76 22Q70 30 50 28Z','#ffc52b')+C(50,27,6,'#e09f12')
O['libro']=P('M6 20Q30 10 50 22V88Q30 76 6 86Z',W)+P('M94 20Q70 10 50 22V88Q70 76 94 86Z','#e3e7f3')+P('M2 24H6V86Q30 76 50 88Q70 76 94 86V24H98V94H2Z','#e23c36')+L('M14 32Q28 26 42 33M14 46Q28 40 42 47M14 60Q28 54 42 61M58 33Q72 26 86 32M58 47Q72 40 86 46','#9aa6c4',3)
O['chiave']=f'<circle cx="28" cy="50" r="18" fill="none" stroke="#ffc52b" stroke-width="11"/>'+R(44,45,50,10,'#ffc52b',3)+R(72,50,9,22,'#e09f12',2)+R(86,50,8,17,'#e09f12',2)
O['telefono']=R(28,4,44,92,'#262b50',9)+R(33,14,34,66,'#6fd3ff',3)+C(50,88,3.6,W)+R(38,24,24,14,W,5)+P('M42 36L40 46L52 38Z',W)+R(40,52,22,12,'#34b257',5)
O['gelato']=P('M30 50L50 98L70 50Z','#e8a95c')+L('M38 58L56 82M48 52L62 70M62 56L46 82','#c08a40',2.5)+C(36,40,17,'#ff9fd2')+C(64,40,17,'#fff3d6')+C(50,24,18,'#8a5a2b')+R(28,46,44,8,'#d9923f',4)+C(50,6,5,'#e23c36')
for n,b in O.items(): svg('o_'+n,320,320,INK+'<g filter="url(#ink)">'+b+'</g>','-6 -6 112 112')
# ---------------------------------------------------------------- tools 34x34
def tool(n,b): svg(n,34,34,M(1,1,.32,b))
def head(n): return f'<g transform="translate(-14 -2) scale(1.07)">'+CHARS[n].get('back',lambda:'')()+C(60,43,28,SK)+CHARS[n]['front']()+f'<g transform="translate(60 43)">{FACE[0]}</g></g>'
tool('t_personaggi',M(0,8,1,head('bambino')))
tool('t_oggetti',M(0,0,1,O['forziere']))
tool('t_balloon',P('M50 10C20 10 4 24 4 42C4 58 18 68 32 72L24 94L52 74C80 74 96 60 96 42C96 24 80 10 50 10Z',W)+C(28,42,6,K)+C(50,42,6,K)+C(72,42,6,K))
tool('t_rumori',star(11,50,32,'#ffc52b')+star(11,40,27,'#e23c36',.1)+R(45,24,11,32,W,4)+C(50.5,68,6.5,W))
tool('i_davanti',R(8,34,52,52,'#9a7fbb',5)+R(34,10,58,58,W,5)+L('M63 56V24M50 36L63 22L76 36','#25913f',8))
tool('i_dietro',R(34,10,58,58,W,5)+R(8,34,52,56,'#9a7fbb',5)+L('M34 48V78M21 66L34 80L47 66','#fff',8))
tool('i_leggi',P('M4 18Q28 8 48 20V88Q28 76 4 84Z',K)+P('M96 18Q72 8 52 20V88Q72 76 96 84Z',K))
tool('i_idea',M(0,0,1,O['lampadina'])); tool('i_piu',L('M50 16V84M16 50H84',K,16))
tool('i_pagina',P('M14 4H62L86 28V96H14Z',W)+P('M62 4L86 28H62Z','#c3cbe2')+L('M50 44V80M32 62H68','#25913f',11))
tool('i_pieno',P('M14 78Q0 40 34 22T88 40T64 84T14 78Z','#6fd3ff')+L('M14 78Q0 40 34 22T88 40T64 84T14 78Z',W,8))
q=56*.70711
svg('moon',120,120,C(60,60,56,'#f1e8fb')+P(f'M{60+q:.2f} {60-q:.2f}A56 56 0 0 1 {60-q:.2f} {60+q:.2f}A70 70 0 0 0 {60+q:.2f} {60-q:.2f}Z','#cdb8e4')+R(24,30,72,60,K,6)+R(29,35,30,50,'#8fd6ff',2)+R(63,35,28,23,'#ffc52b',2)+R(63,62,28,23,'#ff8fd0',2)+M(28,48,.25,head('bambino'))+P('M50 18C70 12 104 14 104 32C104 46 84 50 72 48L58 58L60 46C44 42 38 24 50 18Z',W,f'stroke="{K}" stroke-width="4" stroke-linejoin="round"')+C(62,32,4,K)+C(75,32,4,K)+C(88,32,4,K))
# ---------------------------------------------------------------- all in a few big pictures, then cut
from concurrent.futures import ThreadPoolExecutor
os.makedirs(OUT,exist_ok=True)
sheets=[[]]; x=y=rowh=0
for n,w,h,b in sp:
    if x+w>2000: x=0; y+=rowh+4; rowh=0
    if y+h>2400: sheets.append([]); x=y=rowh=0
    sheets[-1].append((n,x,y,w,h,b)); x+=w+4; rowh=max(rowh,h)
def render(k):
    H='<!doctype html><meta charset=utf-8><style>svg{display:block}body{margin:0;background:transparent}</style>'+''.join(f'<div style="position:absolute;left:{x}px;top:{y}px;width:{w}px;height:{h}px;overflow:hidden">{b.replace("ink",n+"_ink").replace("id=%sg%s"%(chr(34),chr(34)),"id=%sg_%s%s"%(chr(34),n,chr(34)))}</div>' for n,x,y,w,h,b in sheets[k])
    f=f'/tmp/fum{k}'; open(f+'.html','w').write(H)
    subprocess.run(['google-chrome','--headless','--no-sandbox','--disable-gpu','--hide-scrollbars',f'--user-data-dir={f}_p','--default-background-color=00000000','--window-size=2000,2800','--virtual-time-budget=3000',f'--screenshot={f}.png',f'file://{f}.html'],stderr=subprocess.DEVNULL,check=True)
    im=Image.open(f+'.png').convert('RGBA'); t=0
    for n,x,y,w,h,b in sheets[k]:
        c=im.crop((x,y,x+w,y+h)); p=f'{OUT}/moon_fumetti.png' if n=='moon' else f'{OUT}/fumetti_{n}.png'
        c=c.convert('RGB').quantize(255,Image.Quantize.MEDIANCUT,dither=0) if n[:2]=='f_' else c.quantize(255,Image.Quantize.FASTOCTREE,dither=0) if w>200 else c
        c.save(p,optimize=True); t+=os.path.getsize(p)
    return t
with ThreadPoolExecutor(3) as ex: print(len(sp),'pictures',sum(ex.map(render,range(len(sheets))))//1024,'KB')
