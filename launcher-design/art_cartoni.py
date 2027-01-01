# Draws the pictures of the app "Cartoni animati" (all named cartoni_*). usage: art_cartoni.py [folder], default ../vm/system/base/art
import os,subprocess,random,sys,math
from PIL import Image
OUT=os.path.abspath(sys.argv[1] if len(sys.argv)>1 else '../vm/system/base/art'); K='#35104f'
R=lambda x,y,w,h,c,r=0,t='':f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{c}" {t}/>'
P=lambda d,c,t='':f'<path d="{d}" fill="{c}" {t}/>'
L=lambda d,c,w:f'<path d="{d}" fill="none" stroke="{c}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round"/>'
C=lambda x,y,r,c,t='':f'<circle cx="{x}" cy="{y}" r="{r}" fill="{c}" {t}/>'
E=lambda x,y,a,b,c,t='':f'<ellipse cx="{x}" cy="{y}" rx="{a}" ry="{b}" fill="{c}" {t}/>'
T=lambda a,x,y,b:f'<g transform="rotate({a} {x} {y})">{b}</g>'
M=lambda x,y,k,b:f'<g transform="translate({x} {y})scale({k})">{b}</g>'
sp=[]
def svg(n,w,h,b,vb=None): sp.append((n,w,h,f'<svg width="{w}" height="{h}" viewBox="{vb or f"0 0 {w} {h}"}">{b}</svg>'))
W='#fff'; SK='#f6c9a4'; SK2='#e0a37c'
# ---------------------------------------------------------------- characters, 100x100, looking right, some poses each
SW=(28,8,-28,-8)                                    # how far a leg swings in the four steps of a walk
def person(i,girl):
    a=SW[i]; b=2 if i%2 else 0
    top,dk,leg,lg2=('#e23c36','#b92420','#2f6df4','#2350bd') if not girl else ('#8b5cf0','#6d3fd0','#ff8fd0','#d968ad')
    far=lambda x,y,ang,w,h,c,shoe:T(ang,x,y,R(x-w/2,y-3,w,h,c,w/2)+shoe)
    boot=lambda c:R(45,90,16,8,c,4)
    s='<g transform="translate(0 %d)">'%b
    s+=T(a,50,64,R(45,60,10,34,lg2 if not girl else SK2,5)+boot('#4a2b17'))
    s+=T(-a*1.1,50,43,R(46,40,8,24,dk,4)+C(50,66,5,SK2))
    s+=T(-a,50,64,R(45,60,10,34,leg if not girl else SK,5)+boot('#7a4a26'))
    s+=P('M42 38H58L66 72H34Z',top)+P('M52 38H58L66 72H56Z',dk) if girl else R(39,37,22,33,top,8)+P('M54 37A7 7 0 0 1 61 45V62A8 8 0 0 1 54 70Z',dk)
    if girl: s+=P('M36 12C16 10 10 24 14 40C22 38 28 30 36 26Z','#c9541c')+C(33,17,4,'#ffc52b')
    s+=C(50,21,17,SK)+P('M36 32A17 17 0 0 0 64 31A22 22 0 0 1 36 32Z',SK2)+E(68,24,3.5,3,SK)
    s+=P('M32 24C28 4 46 -2 58 4C66 7 67 13 66 17C56 18 50 14 46 13C46 20 42 22 40 26Z','#c9541c' if girl else '#5a3418')
    s+=C(59,21,2.8,K)+L('M54 29Q59 32 63 28',K,2.2)+C(44,24,3,SK2)
    s+=T(a*1.1,50,43,R(46,40,8,24,top if not girl else '#a98bff',4)+C(50,66,5,SK))
    return s+'</g>'
def dog(i):
    a=SW[i]*.9; c,d='#c98a4b','#9c6530'
    lg=lambda x,ang,col:T(ang,x,62,R(x-5,58,10,32,col,5)+R(x-5,84,13,7,col,3.5))
    return lg(32,a,d)+lg(70,-a,d)+T(-14+(i%2)*26,18,48,L('M20 50Q6 44 8 28',c,8))+R(16,42,62,26,c,13)+P('M18 60Q46 70 77 58Q74 68 64 68H29Q20 67 18 60Z',d)+lg(26,-a,c)+lg(64,a,c)+C(76,34,16,c)+R(78,32,20,13,'#f1d9b8',6.5)+C(96,34,4,K)+C(82,29,2.8,K)+P('M64 20C54 24 54 44 62 50C70 46 72 32 72 22Z',d)+L('M86 42Q90 46 94 42',K,2)+R(64,47,18,5,'#e23c36',2.5)
def dino(i):
    a=SW[i]*.8; g,d='#34b257','#25913f'; op=i%2*7
    lg=lambda x,y,ang,c:T(ang,x,y,P(f'M{x-9} {y-6}H{x+9}L{x+5} {y+26}H{x+13}Q{x+15} {y+31} {x+13} {y+33}H{x-6}Z',c))
    s=lg(44,62,a,d)+P('M4 74C18 78 26 62 30 48C34 34 48 32 58 36L64 60C60 74 46 78 34 74C24 84 10 84 4 74Z',g)+P('M46 72C58 70 62 62 62 50L58 42C50 50 44 62 46 72Z','#c9ef8f')
    s+=P('M46 40C44 14 56 6 74 8C92 10 98 18 97 26H70C66 40 64 48 62 54Z',g)+T(op,68,28,P('M66 26H92Q92 36 78 36H64Z',d))+P('M76 26L79 31L82 26ZM84 26L87 31L90 26Z',W)+C(72,16,5,W)+C(73.5,16,2.8,K)+C(92,15,1.6,d)
    s+=''.join(P(f'M{x} {y}L{x-9} {y-3}L{x-2} {y+9}Z','#ffc52b') for x,y in((50,18),(46,28),(40,38),(31,47),(25,58)))
    return s+T(-a/2,60,50,L('M58 50L70 54L73 50',d,5))+lg(42,64,-a,g)
def bird(i):
    w=('M56 48C46 30 34 14 16 8C18 30 28 48 44 58Z','M56 48C40 38 22 34 4 38C16 50 30 58 46 58Z','M56 48C42 54 26 70 20 92C38 88 52 74 58 58Z','M56 48C40 38 22 34 4 38C16 50 30 58 46 58Z')[i]
    v=w.replace('M56','M62')
    return P('M30 52L4 58L10 68L34 64Z','#2350bd')+M(10,-3,.92,P(w,'#2350bd'))+P('M26 56C32 42 50 38 64 40C70 28 90 28 92 44C92 62 70 72 50 70C38 69 30 64 26 56Z','#2f9df4')+P('M44 69C60 70 84 64 91 50C92 64 66 78 44 69Z','#dff4ff')+P('M90 40L100 46L90 50Z','#ffc52b')+C(81,41,4.6,W)+C(82.5,41,2.6,K)+P(w,'#6fb8ff')
def fish(i):
    k=(1,.55)[i]
    return f'<g transform="translate(28 50)scale({k} 1)">'+P('M4 0L-24 -26Q-16 0 -24 26Z','#e67a26')+'</g>'+P('M96 50C84 18 44 14 24 50C44 86 84 82 96 50Z','#ff9d4d')+P('M96 50C76 70 44 66 24 50C44 86 84 82 96 50Z','#e67a26')+P('M48 24Q58 6 72 24Z','#e67a26')+L('M56 27Q46 50 56 73M43 34Q36 50 43 66',W,5)+C(77,43,7,W)+C(79,43,4,K)+L('M84 60Q88 58 90 54',K,2.5)+T(-10+i*24,56,56,P('M60 52L44 48Q42 62 50 66Z','#ffc52b'))
def rocket(i):
    f=(30,20)[i]
    return P(f'M38 76H62Q58 {82+f*.4} 50 {76+f}Q42 {82+f*.4} 38 76Z','#ff7a3d')+P(f'M43 76H57L50 {76+f*.6}Z','#ffd45c')+P('M34 46L14 74H38Z','#e23c36')+P('M66 46L86 74H62Z','#b92420')+P('M50 -2C70 18 68 52 61 76H39C32 52 30 18 50 -2Z','#eef0fa')+P('M50 -2C70 18 68 52 61 76H52C64 48 62 20 50 -2Z','#c3cbe2')+P('M50 -2C57 5 62 13 64 22H36C38 13 43 5 50 -2Z','#e23c36')+C(50,38,10,K)+C(50,38,6.5,'#6fd3ff')
def robot(i):
    u,v=((0,5) if i else (5,0))
    return R(34,70-u,11,24,'#7a7f92',4)+R(55,70-v,11,24,'#7a7f92',4)+R(30,89-u,20,9,K,4)+R(52,89-v,20,9,K,4)+T(20 if i else -20,24,44,R(18,42,11,28,'#7a7f92',5)+C(23.5,72,6,K))+T(-20 if i else 20,76,44,R(71,42,11,28,'#7a7f92',5)+C(76.5,72,6,K))+R(26,38,48,38,'#c3cbe2',8)+R(60,38,14,38,'#9aa6c4',8)+R(34,46,28,16,K,4)+C(41,54,3.5,'#e23c36' if i else '#ffc52b')+C(50,54,3.5,'#ffc52b' if i else '#34b257')+R(30,12,40,24,'#c3cbe2',8)+R(60,12,10,24,'#9aa6c4',6)+R(36,18,30,12,K,6)+C(45,24,3.6,'#6fd3ff')+C(58,24,3.6,'#6fd3ff')+L('M50 12V5',"#7a7f92",3)+C(50,4,4,'#e23c36' if i else '#ff9d9a')
def ghost(i):
    b='Q76 80 68 90T52 90T36 90T20 94' if i else 'Q80 98 70 92T53 92T36 92T18 86'
    return P(f'M18 88V42C18 -6 82 -6 82 42V90{b}Z','#eef0fa')+P(f'M60 10C78 16 82 28 82 42V90{b.split("T")[0]}C76 60 74 30 60 10Z','#c3cbe2')+E(42,40,6,8,K)+E(64,40,6,8,K)+E(53,60,7,9 if i else 5,K)+T(-20+i*30,20,56,P('M22 50Q4 52 4 66Q16 68 24 62Z','#eef0fa'))
def ball(i):
    s=''
    for k,c in enumerate(('#e23c36',W,'#2f9df4',W,'#ffc52b',W)):
        a,b=math.radians(k*60),math.radians(k*60+60)
        s+=P(f'M50 50L{50+44*math.cos(a):.2f} {50+44*math.sin(a):.2f}A44 44 0 0 1 {50+44*math.cos(b):.2f} {50+44*math.sin(b):.2f}Z',c)
    return T(i*45,50,50,s+C(50,50,8,'#eef0fa'))+P('M81 19A44 44 0 0 1 19 81A54 54 0 0 0 81 19Z',K,'opacity=".18"')+E(34,26,9,5,W,'opacity=".7" transform="rotate(-35 34 26)"')
def car(i):
    wh=lambda x:C(x,74,13,K)+T(i*45,x,74,C(x,74,7,'#c9d2e6')+R(x-7,72.6,14,2.8,K)+R(x-1.4,67,2.8,14,K))
    return P('M20 48L32 24H62L80 48Z','#2f9df4')+P('M29 46L37 30H47V46Z','#dff4ff')+P('M52 46V30H60L72 46Z','#dff4ff')+P('M6 48H84Q96 50 96 62V74H4V56Q4 48 6 48Z','#e23c36')+R(4,64,92,10,'#b92420',2)+wh(26)+wh(74)+R(88,53,8,7,'#ffc52b',2)+(C(-1,70,4,'#c9d2e6')+C(-8,66,6,'#c9d2e6') if i else C(0,72,3,'#c9d2e6'))
def star(n,r,q,c,a=0): return P('M'+'L'.join(f'{50+(q if k%2 else r)*math.cos(math.pi*k/n+a):.1f} {50+(q if k%2 else r)*math.sin(math.pi*k/n+a):.1f}' for k in range(2*n))+'Z',c)
def boom(i):
    if i==0: return star(9,18,10,'#ff7a3d')+star(9,11,6,'#ffd45c')+C(50,50,4,W)
    if i==1: return star(11,36,21,'#e23c36')+star(11,27,16,'#ff9d4d',.2)+star(9,17,10,'#ffd45c')+C(50,50,7,W)
    if i==2: return star(13,50,32,'#e23c36')+star(13,40,26,'#ff9d4d',.2)+star(11,28,18,'#ffd45c')+star(9,14,8,W)
    return ''.join(C(50+34*math.cos(k*.9),50+34*math.sin(k*.9),13-k%3*2,('#9aa6c4','#c3cbe2')[k%2]) for k in range(7))+star(11,22,11,'#ff9d4d')
def ufo(i):
    return (P('M34 62L14 100H86L66 62Z','#d8ff8f','opacity=".55"') if i else '')+P('M28 42C28 12 72 12 72 42Z','#aee6ff')+C(50,32,8,'#34b257')+C(47,31,2.2,K)+C(54,31,2.2,K)+L('M50 24V18','#34b257',2.5)+E(50,50,46,14,'#9aa6c4')+E(50,46,46,11,'#c3cbe2')+''.join(C(x,y,4,'#ffd45c' if (k+i)%2 else '#e23c36') for k,(x,y) in enumerate(((16,49),(33,53),(50,55),(67,53),(84,49))))
def butterfly(i):
    k=(1,.45)[i]
    return f'<g transform="translate(50 50)scale({k} 1)translate(-50 -50)">'+P('M48 48C30 6 2 10 6 34C8 50 28 54 48 50Z','#8b5cf0')+P('M52 48C70 6 98 10 94 34C92 50 72 54 52 50Z','#6d3fd0')+P('M48 50C28 54 12 62 20 78C30 94 46 74 48 54Z','#ff8fd0')+P('M52 50C72 54 88 62 80 78C70 94 54 74 52 54Z','#e667b4')+C(24,30,7,'#ffc52b')+C(76,30,7,'#ffc52b')+'</g>'+R(46,28,8,50,K,4)+L('M49 30Q46 14 38 12M51 30Q54 14 62 12',K,3)
CH=[('bambino',person,4,0),('bambina',person,4,1),('cane',dog,4,None),('dino',dino,4,None),('uccello',bird,4,None),('pesce',fish,2,None),('robot',robot,2,None),('fantasma',ghost,2,None),('ufo',ufo,2,None),('razzo',rocket,2,None),('auto',car,2,None),('palla',ball,8,None),('botto',boom,4,None),('farfalla',butterfly,2,None)]
for n,f,k,arg in CH:
    for i in range(k): svg(f'p_{n}{i}',320,320,M(16,16,2.88,f(i) if arg is None else f(i,arg)))
# ---------------------------------------------------------------- backgrounds, 560x328
random.seed(11); rnd=random.randint
def cloud(x,y,k,c=W): return M(x,y,k,P('M26 78A20 20 0 0 1 22 39A27 27 0 0 1 72 34A22 22 0 0 1 76 78Z',c))
def sky(a,b): return f'<defs><linearGradient id="g" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="{a}"/><stop offset="1" stop-color="{b}"/></linearGradient></defs>'
def bands(cs,y0=0,y1=328):                          # a sky in flat bands: small files and quick to pack
    h=(y1-y0)/len(cs); return ''.join(R(0,y0+i*h,560,h+1,c) for i,c in enumerate(cs))
stars=lambda n,h:''.join(C(rnd(4,556),rnd(4,h),random.choice((.9,1.3,1.9)),'#e9d8ff') for _ in range(n))
def tree(x,y,k): return M(x,y,k,R(43,62,14,36,'#8a5a2b',3)+R(51,62,6,36,'#6b431c',3)+C(32,46,24,'#2fa04e')+C(68,46,24,'#25853d')+C(50,28,25,'#3cb45a'))
def wave(y,a,n,c): return P(f'M0 {y}'+''.join(f'Q{560/n*(i+.5):.1f} {y+(a if i%2 else -a)} {560/n*(i+1):.1f} {y}' for i in range(n))+'V328H0Z',c)
B={}
B['bianco']=R(0,0,560,328,W)
B['prato']=bands(['#8fd6ff','#a2deff','#b6e6ff','#c9eeff'],0,240)+C(486,58,30,'#ffd45c')+cloud(60,4,.9)+cloud(300,30,.6)+P('M0 214Q120 130 260 206T560 176V328H0Z','#8ed16a')+P('M0 246Q180 204 330 244T560 232V328H0Z','#6cbf52')+tree(20,142,1)+tree(438,150,.8)+wave(286,8,4,'#54a840')+''.join(M(x,y,.2,L('M50 56V96','#25913f',8)+C(50,40,26,c)+C(50,40,11,'#ffc52b')) for x,y,c in((130,284,W),(180,300,'#ff8fd0'),(300,290,W),(350,304,'#e23c36'),(240,306,'#ff8fd0'),(420,296,W)))
B['spazio']=R(0,0,560,328,'#1d1147')+P('M0 0H560V120Q300 60 0 200Z','#251658')+stars(90,250)+C(450,74,42,'#ff9d4d')+P('M480 44A42 42 0 0 1 420 104A56 56 0 0 0 480 44Z','#d9641a')+L('M392 92C370 108 420 104 468 78S528 38 508 42','#ffd986',6)+C(94,64,18,'#6fd3ff')+P('M107 51A18 18 0 0 1 81 77A24 24 0 0 0 107 51Z','#3498cf')+P('M0 262Q140 232 290 258T560 246V328H0Z','#b9a2ff')+P('M0 292Q170 268 330 292T560 282V328H0Z','#9b82e6')+''.join(E(x,y,a,a*.3,'#7d5fd8') for x,y,a in((90,274,26),(250,304,34),(410,272,22),(500,306,28)))
B['mare']=bands(['#3fb8e8','#2fa6dc','#2193cc','#1a80b8','#156ea3'])+P('M80 0L20 230H120L150 0ZM260 0L250 250H350L330 0ZM450 0L470 220H550L510 0Z','#fff','opacity=".09"')+wave(274,10,3,'#f0d793')+wave(298,7,4,'#dfc076')+''.join(L(f'M{x} 300Q{x-14} 266 {x} 240T{x} 184',c,9) for x,c in((40,'#25913f'),(62,'#34b257'),(512,'#25913f'),(534,'#34b257')))+P('M418 300C410 270 396 276 392 250M418 300C420 262 440 268 442 236M418 300V246','none','stroke="#ff7a8c" stroke-width="9" stroke-linecap="round"')+M(120,276,.34,P('M50 6L63 36L95 39L71 60L78 92L50 75L22 92L29 60L5 39L37 36Z','#ff7a3d'))+''.join(C(x,y,r,'#dff4ff','opacity=".6"') for x,y,r in((200,90,6),(212,64,4),(204,40,3),(380,130,7),(392,98,4)))
def house(x,w,h,c,d,win): 
    s=R(x,250-h,w,h,c)+R(x+w-8,250-h,8,h,d)
    for v in range(int(250-h+12),232,24):
        for u in range(int(x+10),int(x+w-20),20): s+=R(u,v,10,13,win if random.random()<.75 else d,1)
    return s
B['citta']=bands(['#8fd6ff','#a8e0ff','#c4ebff'],0,250)+C(80,54,26,'#ffd45c')+cloud(360,-8,.8)+''.join(R(x,250-h,60,h,'#a9c8e6') for x,h in((0,120),(70,160),(150,110),(230,180),(310,130),(380,170),(460,140),(520,110)))+house(10,82,130,'#ff9d4d','#d9782e','#fff3bf')+house(104,66,94,'#ff8fa8','#d66880','#fff3bf')+house(182,94,150,'#8b7ae0','#6b5abf','#fff3bf')+house(290,70,104,'#ffd45c','#dcae34',"#dff4ff")+house(372,88,138,'#5fc9b0','#3fa189','#fff3bf')+house(470,82,96,'#e2645e','#b9433e','#fff3bf')+R(0,250,560,14,'#c9ccd8')+R(0,264,560,64,'#5a5f73')+''.join(R(x,293,44,6,W,2) for x in range(12,560,80))
B['castello']=R(0,0,560,328,'#231452')+P('M0 0H560V90Q280 160 0 80Z','#1b0e42')+stars(60,190)+C(462,66,32,'#fff3bf')+C(474,58,28,'#231452')+P('M0 236Q160 180 320 226T560 210V328H0Z','#2f3f72')+M(150,46,1,''.join(R(x,y,w,h,c) for x,y,w,h,c in((20,60,40,140,'#8a7fb0'),(200,60,40,140,'#8a7fb0'),(60,100,140,100,'#7468a0'),(104,40,52,160,'#8a7fb0'),(48,60,12,140,'#6a5e96'),(228,60,12,140,'#6a5e96'),(142,40,14,160,'#6a5e96')))+P('M12 62L40 14L68 62ZM192 62L220 14L248 62ZM96 42L130 -16L164 42Z','#c2406e')+P('M40 14L68 62H52ZM220 14L248 62H232ZM130 -16L164 42H146Z','#992c54')+''.join(R(x,92,12,10,'#8a7fb0') for x in(62,84,164,186))+''.join(R(x,y,12,18,'#ffd45c',6) for x,y in((34,84),(214,84),(122,64),(34,124),(214,124),(78,122),(168,122)))+P('M112 200V168A18 18 0 0 1 148 168V200Z','#35104f'))+P('M0 262Q180 226 340 254T560 246V328H0Z','#24542f')+P('M250 250H310Q300 280 340 328H220Q262 290 250 250Z','#8a6b52')+wave(306,6,5,'#1d4427')
B['neve']=bands(['#b9dcf7','#c9e5fa','#d9eefc'],0,260)+P('M-20 240L110 60L220 200L300 90L430 240Z','#8fb3d9')+P('M110 60L78 104L100 98L112 114L126 98L146 106ZM300 90L272 128L292 122L304 136L316 124L332 128Z',W)+P('M330 240L460 80L600 240Z','#7aa1cc')+P('M460 80L426 122L448 116L460 132L474 116L494 120Z',W)+P('M0 232Q160 196 320 232T560 218V328H0Z','#eef6fd')+''.join(M(x,y,k,R(44,80,12,18,'#6b431c')+P('M50 4L74 40H26ZM50 26L80 64H20ZM50 48L86 86H14Z','#1f7a55')+P('M50 4L62 22L50 18L38 22ZM50 26L63 43L50 38L37 43Z',W)) for x,y,k in((14,150,.9),(80,176,.6),(448,144,.9),(510,170,.62)))+P('M0 276Q190 250 340 280T560 270V328H0Z',W)+''.join(C(rnd(6,554),rnd(6,320),random.choice((2,3)),W) for _ in range(50))
B['palco']=R(0,0,560,328,'#5b1737')+P('M110 0H450L520 250H40Z','#ffd45c','opacity=".16"')+P('M180 0H380L440 250H120Z','#ffd45c','opacity=".18"')+R(0,246,560,82,'#b9743d')+''.join(L(f'M{280+(x-280)*.8:.0f} 246L{280+(x-280)*1.5:.0f} 328','#9a5c2c',3) for x in range(-40,620,60))+E(280,286,190,24,'#ffe29a','opacity=".55"')+''.join(P(f'M{x} 0H{x+22}V{270-abs(j)*4}Q{x+11} {282-abs(j)*4} {x} {270-abs(j)*4}Z',c) for j,x,c in((0,0,'#e23c36'),(1,22,'#b92420'),(2,44,'#e23c36'),(3,66,'#b92420'),(0,538,'#e23c36'),(1,516,'#b92420'),(2,494,'#e23c36'),(3,472,'#b92420')))+''.join(P(f'M{x} 0H{x+70}V30Q{x+35} 62 {x} 30Z',c) for x,c in zip(range(0,560,70),('#e23c36','#c92f2a')*4))+R(0,0,560,10,'#ffd45c')
for n,b in B.items(): svg('f_'+n,560,328,b); svg('f_'+n+'_s',156,92,b,'0 0 560 328')
# ---------------------------------------------------------------- tools 34x34
def tool(n,b): svg(n,34,34,M(1,1,.32,b))
tool('t_sposta',P('M50 2L66 20H56V44H80V34L98 50L80 66V56H56V80H66L50 98L34 80H44V56H20V66L2 50L20 34V44H44V20H34Z','#6fd3ff'))
tool('t_personaggi',M(0,0,1,person(0,0)))
tool('t_sfondo',R(4,12,92,76,W,8)+R(10,18,80,64,'#8fd6ff',4)+C(70,36,9,'#ffc52b')+P('M10 72L36 40L56 66L68 54L90 76V82H10Z','#34b257'))
tool('t_scritta',P('M8 10H92V70H52L28 94V70H8Z',W)+P('M30 60L46 20H54L70 60H59L56 52H44L41 60ZM47 43H53L50 33Z',K))
tool('i_vuoto',P('M14 4H62L86 28V96H14Z',W)+P('M62 4L86 28H62Z','#c3cbe2')+L('M50 44V80M32 62H68','#25913f',11))
tool('i_copia',P('M6 4H50L66 20V70H6Z','#c3cbe2')+P('M32 26H76L94 44V96H32Z',W)+L('M63 52V84M47 68H79','#2f6df4',10))
tool('i_cestino',R(20,30,60,64,W,8)+R(12,16,76,12,W,5)+R(38,4,24,14,W,5)+L('M38 44V80M50 44V80M62 44V80','#e23c36',7))
for k in(0,1): tool(f'i_velina{k}',P('M6 26H58V94H6Z','#c3cbe2' if k else '#9a7fbb')+P('M26 6H94V76H26Z',W if k else '#b79fd4','opacity=".78"')+M(38,18,.44,(star(5,46,20,'#8b5cf0') if k else ''))+('' if k else L('M10 92L92 8','#ff7a8c',9)))
tool('i_gira',L('M50 6V94',W,5)+P('M42 22V80L6 80Z','#6fd3ff')+P('M58 22V80L94 80Z','none','stroke="#6fd3ff" stroke-width="6" stroke-linejoin="round"'))
tool('i_play',P('M22 10L90 50L22 90Z',K,f'stroke="{K}" stroke-width="10" stroke-linejoin="round"')); tool('i_pausa',R(18,8,24,84,K,8)+R(58,8,24,84,K,8))
tool('i_rec',C(50,50,34,'#e23c36')); tool('i_stop',R(18,18,64,64,'#e23c36',10))
svg('cartello',120,120,C(60,60,56,K,'opacity=".72"')+P('M46 34L88 60L46 86Z','#ffd45c','stroke="#ffd45c" stroke-width="9" stroke-linejoin="round"'))
H=['<style>svg{display:block}body{margin:0;background:transparent}</style>']; x=y=rowh=0; pos=[]
for n,w,h,b in sp:
    if x+w>2000: x=0; y+=rowh+4; rowh=0
    H.append(f'<div style="position:absolute;left:{x}px;top:{y}px;width:{w}px;height:{h}px;overflow:hidden">{b}</div>'); pos.append((n,x,y,w,h)); x+=w+4; rowh=max(rowh,h)
open('/tmp/car.html','w').write('<!doctype html><meta charset=utf-8>'+''.join(H))
subprocess.run(['google-chrome','--headless','--no-sandbox','--disable-gpu','--hide-scrollbars','--default-background-color=00000000',f'--window-size=2000,{y+rowh}','--virtual-time-budget=3000','--screenshot=/tmp/car.png','file:///tmp/car.html'],stderr=subprocess.DEVNULL,check=True)
im=Image.open('/tmp/car.png').convert('RGBA'); os.makedirs(OUT,exist_ok=True)
for n,x,y,w,h in pos:
    c=im.crop((x,y,x+w,y+h)); (c.convert('RGB') if n[:2]=='f_' else c).save(f'{OUT}/cartoni_{n}.png',optimize=True)
print(len(pos),'pictures',sum(os.path.getsize(f'{OUT}/cartoni_{p[0]}.png') for p in pos)//1024,'KB')
