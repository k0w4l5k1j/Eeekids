# Draws the pictures of the app "Pizzeria" (all named pizzeria_*). Usage: art_pizzeria.py [folder], default ../vm/system/base/art. Run from launcher-design (fonts/).
import os,sys,subprocess,random,math
from PIL import Image
OUT=sys.argv[1] if len(sys.argv)>1 else '../vm/system/base/art'; K='#35104f'
R=lambda x,y,w,h,c,r=0,t='':f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{c}" {t}/>'
P=lambda d,c,t='':f'<path d="{d}" fill="{c}" {t}/>'
L=lambda d,c,w,t='':f'<path d="{d}" fill="none" stroke="{c}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round" {t}/>'
C=lambda x,y,r,c,t='':f'<circle cx="{x}" cy="{y}" r="{r}" fill="{c}" {t}/>'
E=lambda x,y,a,b,c,t='':f'<ellipse cx="{x}" cy="{y}" rx="{a}" ry="{b}" fill="{c}" {t}/>'
G=lambda t,b:f'<g transform="{t}">{b}</g>'
sp=[]
def svg(n,w,h,b,vb=None): sp.append((n,w,h,f'<svg width="{w}" height="{h}" viewBox="{vb or f"0 0 {w} {h}"}">{b}</svg>'))
# ---- the pizza, drawn around 0,0 with radius 100
random.seed(11)
def blob(r,k,j,n=40):
    ph=[random.uniform(0,6.28) for _ in range(3)]
    p=[]
    for i in range(n):
        a=6.2832*i/n; q=r+j*(math.sin(k*a+ph[0])+.6*math.sin((k+3)*a+ph[1])); p.append((q*math.cos(a),q*math.sin(a)))
    return 'M'+'L'.join(f'{x:.1f} {y:.1f}' for x,y in p)+'Z'
pz=C(0,0,100,'#b96a28')+C(0,-1.5,98,'#e09a45')+C(0,-2,93,'#f0b765')+P(blob(84,7,.9),'#c8371f')+P(blob(79,9,1.6),'#ffd257')
for _ in range(16):
    a=random.uniform(0,6.28); q=76*math.sqrt(random.random())*.92; x,y=q*math.cos(a),q*math.sin(a); s=random.uniform(6,12)
    pz+=E(f'{x:.1f}',f'{y:.1f}',f'{s:.1f}',f'{s*.8:.1f}','#ffe9a6')
for _ in range(12):
    a=random.uniform(0,6.28); q=74*math.sqrt(random.random()); pz+=C(f'{q*math.cos(a):.1f}',f'{q*math.sin(a):.1f}',f'{random.uniform(2,4):.1f}','#ef9a3a')
for i in range(15):
    a=6.2832*i/15+random.uniform(-.1,.1); pz+=E(f'{91*math.cos(a):.1f}',f'{91*math.sin(a):.1f}',random.choice((3,4,5)),2.6,'#cf8232',f'transform="rotate({math.degrees(a)+90:.0f} {91*math.cos(a):.1f} {91*math.sin(a):.1f})"')
for n,s in ((0,226),(1,178),(2,142)): svg(f'pizza{n}',s,s,pz,'-101 -101 202 202')
# ---- toppings, drawn in 40x40
TOP=[
 P('M20 5C31 5 37 13 36 20Q35 24 28 23V31Q28 35 20 35Q12 35 12 31V23Q5 24 4 20C3 13 9 5 20 5Z','#8a5a3c')+P('M20 9C28 9 32 14 32 19Q28 19 24 18V30Q24 32 20 32Q16 32 16 30V18Q12 19 8 19C8 14 12 9 20 9Z','#f6e6d2'),
 C(20,20,17,'#a81f2b')+C(20,20,15,'#d9394a')+''.join(C(x,y,r,'#f6a6a4') for x,y,r in ((13,14,2.6),(24,11,2),(28,21,2.8),(17,24,2.2),(23,30,2.4),(10,22,1.6),(20,18,1.5))),
 C(20,20,14,'#241536')+C(20,20,12.5,'#463064')+C(20,20,5.5,'#f0c04a')+L('M12 15Q14 11 18 10','#8d74b8',2.4),
 L('M8 30Q5 12 20 9Q35 12 32 30','#1f8f3f',8)+L('M9 28Q7 13 20 10.5Q33 13 31 28','#4cc767',3),
 G('rotate(-38 20 20)',R(3,13,34,14,'#a8482c',7)+R(4,13.5,32,9,'#d9704b',4.5)+L('M12 14L15 20M20 14L23 20M28 14L31 20','#8f3a22',2)),
 P('M20 4L37 32Q20 40 3 32Z','#e0a010')+P('M20 6L34.5 30.5Q20 37 5.5 30.5Z','#ffe14d')+L('M20 13V30M14 22L15 31M26 22L25 31','#e8b820',2),
 L('M30 11Q12 5 9 19Q8 32 24 31','#e8643c',10)+L('M30 11Q12 5 9 19Q8 32 24 31','#ff9a72',5.5)+L('M12 12L17 16M8 21L14 21M13 30L16 25','#e8643c',2)+P('M24 26L36 24L33 31L36 37L24 35Z','#e8643c'),
 P('M20 37Q2 26 20 3Q38 26 20 37Z','#1c8a3c')+P('M20 37Q2 26 20 3Z','#33b557')+L('M20 34V11M20 27L13 22M20 27L27 22M20 19L15 15M20 19L25 15','#a6e8b0',1.6)]
for i,b in enumerate(TOP):
    svg(f'g{i}_0',28,28,b,'0 0 40 40'); svg(f'g{i}_1',22,22,b,'0 0 40 40'); svg(f'g{i}_2',38,38,b,'0 0 40 40')
# ---- table, chopping board, plate, boxes
wood=''.join(R(0,i*49,592,48,('#dba062','#d59858')[i%2])+L(f'M{40+i*70} {i*49+17}h{120+i*12}M{300-i*22} {i*49+33}h{170-i*9}','#c4854a',2) for i in range(5))
svg('tavolo',592,244,'<defs><clipPath id="t"><rect width="592" height="244" rx="22"/></clipPath></defs><g clip-path="url(#t)"><rect width="592" height="244" fill="#b87c42"/>'+wood+'</g>')
svg('tagliere',240,240,C(120,122,119,'#7a4420')+C(120,119,118,'#a9632f')+C(120,119,110,'#b87038')+L('M30 90Q120 70 210 92M22 130H218M36 170Q120 186 204 168','#a9632f',2))
svg('tagliere1',192,192,C(96,97,95,'#7a4420')+C(96,95,94,'#a9632f')+C(96,95,88,'#b87038'))
svg('piatto',240,240,C(120,123,117,'#8d5a2c','opacity=".5"')+C(120,119,118,'#dfe4f2')+C(120,119,115,'#fff')+C(120,119,92,'#eef1f9')+C(120,119,90,'#fbfcff'))
for f,e in (('','#c98f52'),('_h','#ffd45c')):
    svg('scatola'+f,186,186,R(3,3,180,180,e,16)+R(8,8,170,170,'#f3ddb8',12)+L('M8 26H178','#d9b887',3)+R(38,40,110,118,'#fff',14)+''.join(C(x,y,5,'#c8371f') for x,y in ((22,46),(22,150),(164,46),(164,150))))
for n,e in (('ap','#c98f52'),('ok','#2fae4f'),('no','#c98f52')): svg('scatola_'+n,186,186,R(3,3,180,180,e,16)+R(9,9,168,168,'#f8e8cb',12)+R(15,15,156,156,'#ecd3a6',8))
svg('vassoio',280,216,R(0,0,280,216,'#59677f',18)+R(5,5,270,206,'#aebbd0',14)+R(11,11,258,194,'#c9d4e4',10))
# ---- the corner of the pizzeria with the customer
random.seed(5)
st=lambda n,x0,y0,w,h:''.join(C(random.randint(x0,x0+w),random.randint(y0,y0+h),random.choice((1,1.4,2)),'#e9e4ff') for _ in range(n))
svg('sala',194,352,R(0,0,194,352,'#7d4fa3')+''.join(R(i*39,0,19,352,'#74479a') for i in range(5))+R(0,0,194,16,'#c8371f')+''.join(P(f'M{i*39-10} 16h20v10a10 10 0 0 1 -20 0Z','#c8371f')+P(f'M{i*39+10} 16h19v10a9.5 10 0 0 1 -19 0Z','#fff') for i in range(6))
 +C(97,112,72,'#f1e8fb')+C(97,112,64,'#1a1150')+st(26,46,60,102,104)+C(128,82,17,'#ff9a5c')+C(132,78,13,'#ffb27f')+E(128,82,27,5,'none','stroke="#ffe07f" stroke-width="3" transform="rotate(-18 128 82)"'))
svg('banco',194,72,R(0,0,194,14,'#f0b765')+R(0,12,194,60,'#a9632f')+''.join(R(i*49+4,20,41,46,'#b87038',6) for i in range(4))+R(0,12,194,4,'#7a4420'))
# ---- customers 180x250, three faces: 0 waiting, 1 happy, 2 puzzled
def face(m,cx,ey,dx,my,k=K,r=6,brow=1,cheek='#ff8f8f'):
    s=''
    for q in (-1,1):
        x=cx+q*dx
        if m==1: s+=L(f'M{x-r-2} {ey+2}Q{x} {ey-r-5} {x+r+2} {ey+2}',k,4)
        else: s+=C(x,ey,r,k)+C(x+2,ey-2,r*.33,'#fff')
        if brow and m==2: s+=L(f'M{x-9} {ey-15-(4 if q>0 else 0)}Q{x} {ey-(21 if q>0 else 17)} {x+9} {ey-15+(0 if q>0 else 3)}',k,3.4)
        elif brow: s+=L(f'M{x-8} {ey-15-3*m}Q{x} {ey-19-3*m} {x+8} {ey-15-3*m}',k,3.4)
        if cheek: s+=E(x+q*9,ey+15,7,4.5,cheek,'opacity=".6"')
    if m==1: s+=P(f'M{cx-15} {my-3}H{cx+15}Q{cx+13} {my+15} {cx} {my+15}Q{cx-13} {my+15} {cx-15} {my-3}Z','#7a1230')+P(f'M{cx-9} {my+10}Q{cx} {my+4} {cx+9} {my+10}Q{cx+5} {my+15} {cx} {my+15}Q{cx-5} {my+15} {cx-9} {my+10}Z','#ff6f7d')
    elif m==2: s+=L(f'M{cx-10} {my+5}Q{cx-3} {my-2} {cx+3} {my+4}T{cx+12} {my+2}',k,4)
    else: s+=L(f'M{cx-10} {my}Q{cx} {my+9} {cx+10} {my}',k,4)
    return s
body=lambda c,d:P('M22 250Q18 184 60 176H120Q162 184 158 250Z',c)+P('M120 176Q162 184 158 250H132Q138 200 112 176Z',d)
neck=lambda s:R(76,150,28,36,s,12)
head=lambda s,d:C(38,112,11,d)+C(142,112,11,d)+E(90,106,52,56,s)
def boy(m): return body('#2f7df4','#1c5fc4')+neck('#e0a47a')+P('M74 176Q90 196 106 176Z','#fff')+head('#f4c19a','#e0a47a')+P('M36 100Q30 44 90 40Q150 42 145 100Q138 80 122 74Q96 84 62 72Q42 80 36 100Z','#5a3420')+L('M84 42Q88 28 100 30','#5a3420',7)+face(m,90,110,21,136)
def girl(m): return P('M34 100Q26 170 48 186H132Q154 170 146 100Z','#2b1a26')+body('#ff7eb0','#de5a90')+neck('#8a5236')+head('#a86c48','#8a5236')+P('M36 104Q28 42 90 38Q152 42 144 104Q136 74 90 70Q46 74 36 104Z','#2b1a26')+C(40,58,20,'#2b1a26')+C(140,58,20,'#2b1a26')+C(50,70,7,'#ffd45c')+C(130,70,7,'#ffd45c')+face(m,90,110,21,136,cheek='#e0605a')
def nonna(m): return C(90,34,24,'#dfe0ea')+body('#7b4bb8','#5f3696')+neck('#e3b391')+R(56,174,68,14,'#fff',7)+C(90,184,6,'#ffd45c')+head('#f6cfb0','#e3b391')+P('M34 106Q30 46 90 42Q150 46 146 106Q138 72 114 66Q90 78 66 66Q42 72 34 106Z','#dfe0ea')+L('M52 58Q70 46 88 58M96 56Q112 48 130 60','#c3c5d6',4)+face(m,90,110,22,138,brow=0)+C(68,110,15,'none','stroke="#8a5fc0" stroke-width="4"')+C(112,110,15,'none','stroke="#8a5fc0" stroke-width="4"')+L('M83 108Q90 104 97 108','#8a5fc0',4)
def alien(m):
    g='#6fd36a'; d='#48a84a'
    return L('M66 62Q54 34 44 26M114 62Q126 34 136 26',d,6)+C(42,24,10,'#ffd45c')+C(138,24,10,'#ffd45c')+body('#ff8a3d','#d96a20')+neck(d)+P('M90 48Q152 48 148 104Q142 164 90 164Q38 164 32 104Q28 48 90 48Z',g)+P('M118 54Q152 66 148 104Q142 164 90 164Q134 144 130 92Q128 68 118 54Z',d,'opacity=".5"')+C(90,72,11,'#fff')+C(91,73,5.5,K)+face(m,90,108,25,138,r=8,brow=0,cheek='#ff9d6b')+(L('M80 54Q90 48 100 56',K,3.4) if m==2 else '')
def robot(m):
    e='#5ff0ff'
    s=L('M90 44V22','#8894ab',6)+C(90,18,9,'#ff5a5a' if m==2 else '#5cf08a' if m==1 else '#ffd45c')+R(26,182,128,80,'#8fa0ba',20)+R(48,200,84,44,'#5b6a84',10)+C(66,222,8,'#ff5a5a')+C(90,222,8,'#ffd45c')+C(114,222,8,'#5cf08a')+R(74,156,32,30,'#5b6a84',4)+R(20,90,14,36,'#5b6a84',6)+R(146,90,14,36,'#5b6a84',6)+R(32,46,116,114,'#b9c6da',24)+R(32,46,116,20,'#d3deee',10)+R(44,72,92,72,'#1c2140',16)
    return s+(face(m,90,102,22,124,k=e,r=8,brow=m==2,cheek=''))
def astro(m): return R(38,150,104,100,'#c9cfdf',24)+body('#f2f4fa','#d3d8e6')+R(62,204,56,30,'#2f7df4',8)+C(76,219,6,'#ff5a5a')+C(94,219,6,'#ffd45c')+C(90,104,72,'#f2f4fa')+C(90,104,60,'#2b2f6b')+E(90,110,44,46,'#d99c70')+P('M48 100Q50 60 90 62Q130 60 132 100Q118 76 90 78Q62 76 48 100Z','#2b1a26')+face(m,90,108,18,132,r=5.5)+P('M48 70Q58 52 78 48','none','stroke="#fff" stroke-width="7" stroke-linecap="round" opacity=".7"')
def gatto(m):
    o='#f29b3c'; d='#d47a1e'
    return neck(d)+body('#1f9c8a','#157566')+C(90,190,9,'#ffd45c')+P('M38 92L34 34L78 56Z',o)+P('M142 92L146 34L102 56Z',o)+P('M45 72L43 48L64 60Z','#ffb8b8')+P('M135 72L137 48L116 60Z','#ffb8b8')+E(90,108,58,52,o)+L('M90 58V76M74 60L78 75M106 60L102 75',d,6)+E(90,130,26,20,'#fff3e0')+P('M83 119H97L90 127Z','#e0607a')+L('M46 122L20 116M46 132L20 134M134 122L160 116M134 132L160 134',K,2.4)+face(m,90,104,26,134,r=7,brow=m==2,cheek='')
def polpo(m):
    a='#e2568c'; d='#b93a6c'
    return ''.join(L(f'M{x} 170Q{x+w} 210 {x+w*1.4} 256',d if i%2 else a,24) for i,(x,w) in enumerate(((52,-20),(74,-8),(106,8),(128,20))))+P('M90 34Q154 36 150 110Q148 180 90 184Q32 180 30 110Q26 36 90 34Z',a)+P('M116 40Q152 54 150 110Q148 180 90 184Q134 160 132 100Q130 62 116 40Z',d,'opacity=".55"')+C(58,62,9,'#f58db4')+C(76,50,5,'#f58db4')+C(50,82,4,'#f58db4')+P('M60 176L90 188L120 176V202L90 190L60 202Z','#ffd45c')+C(90,189,6,'#e0a010')+face(m,90,112,24,140,r=8,cheek='#ffb0a0')
for i,f in enumerate((boy,girl,nonna,alien,robot,astro,gatto,polpo)):
    for m in range(3): svg(f'c{i}_{m}',180,250,f(m))
hat=P('M44 82Q18 74 24 48Q30 26 54 32Q64 8 90 10Q116 8 126 32Q150 26 156 48Q162 74 136 82V96H44Z','#fff')+R(44,82,92,16,'#e6e9f4',5)
def chef(m): return body('#fff','#dfe4f2')+neck('#e0a47a')+P('M62 174L90 194L118 174V200L90 194L62 200Z','#c8371f')+head('#f4c19a','#e0a47a')+hat+face(m,90,114,20,142)+L('M72 134Q82 126 90 133Q98 126 108 134','#5a3420',6)
svg('cuoco',180,250,chef(0))
# ---- coin, stars
coin=C(20,20,18,'#d9971a')+C(20,18.5,17,'#ffc83d')+C(20,18.5,12,'none','stroke="#fff0b0" stroke-width="2.5"')+P('M20 10L28 26H12Z','#d9971a')
svg('moneta',26,26,coin,'0 0 40 40'); svg('moneta_g',44,44,coin,'0 0 40 40')
star='M50 6L63 36L95 39L71 61L78 93L50 76L22 93L29 61L5 39L37 36Z'
for n,c,l in (('0','#9a72bd','#9a72bd'),('1','#ffd45c','#fff0b0')):
    b=P(star,c,f'stroke="{c}" stroke-width="8" stroke-linejoin="round"')+(P('M50 14L58 38L42 40Z',l) if n=='1' else '')
    svg('stella'+n,24,24,b,'0 0 100 100'); svg('stellona'+n,92,92,b,'0 0 100 100')
svg('orologio',30,30,C(20,21,16,'#fff')+C(20,21,12.5,K)+L('M20 13V21L26 24','#ffd45c',3)+R(16,1,8,5,'#fff',2),'0 0 40 40')
# ---- menu cards, chips, topping keys, end panel
for f,c in (('','#59237c'),('_h','#7d4fa3')):
    svg('giorno'+f,180,92,R(0,0,180,92,c,18)); svg('gusto'+f,150,52,R(0,0,150,52,'#fff' if f else '#f3ddb8',14)); svg('num'+f,46,46,R(0,0,46,46,c if not f else '#7d4fa3',14))
svg('gusto_on',150,52,R(0,0,150,52,K,14)+R(4,4,142,44,'#ffd45c',11)); svg('num_on',46,46,R(0,0,46,46,'#ffd45c',14))
svg('giorno_on',180,92,R(0,0,180,92,'#ffd45c',18)+R(4,4,172,84,'#7d4fa3',14))
svg('nuvola',596,100,P('M22 40L0 58L22 66Z','#fff')+R(16,2,578,96,'#fff',22))
svg('pannello',560,330,R(2,2,556,326,'#59237c',26,'stroke="#fff" stroke-width="4"'))
# ---- the whole pizzeria, 800x418
random.seed(8)
sc=R(0,0,800,418,'#7d4fa3')+''.join(R(i*50,0,25,300,'#74479a') for i in range(16))+R(0,0,800,14,'#c8371f')+''.join(P(f'M{i*40} 14h20v10a10 10 0 0 1 -20 0Z','#c8371f')+P(f'M{i*40+20} 14h20v10a10 10 0 0 1 -20 0Z','#fff') for i in range(20))
sc+=R(262,52,276,128,'#f1e8fb',26)+R(272,62,256,108,'#1a1150',18)+st(46,280,68,240,94)+C(470,104,26,'#ff9a5c')+C(476,97,20,'#ffb27f')+E(470,104,42,7,'none','stroke="#ffe07f" stroke-width="4" transform="rotate(-18 470 104)"')+C(320,138,12,'#6fd3ff')+R(396,62,8,108,'#f1e8fb')
sc+=''.join(R(i*40,300+j*30,40,30,('#e9dff5','#b79ad3')[(i+j)%2]) for i in range(20) for j in range(4))+R(0,294,800,8,'#4a1b69')
# oven and counter
sc+=P('M20 300V170Q20 96 96 96Q172 96 172 170V300Z','#b5482c')+''.join(L(f'M{20 if j%2 else 34} {186+j*20}H172','#8f3420',2) for j in range(6))+P('M50 262V204Q50 160 96 160Q142 160 142 204V262Z','#3a1212')+P('M62 262Q56 226 78 218Q80 234 88 236Q86 206 104 196Q104 220 118 224Q134 236 130 262Z','#ff8a2b')+P('M80 262Q78 244 92 240Q100 228 104 240Q116 246 112 262Z','#ffe07f')+R(40,260,112,12,'#6f2a18',4)+R(82,26,28,76,'#8f3420',4)
sc+=G('translate(196 128) scale(.72)',chef(1))+R(180,258,200,14,'#f0b765',6)+R(186,270,188,62,'#a9632f')+''.join(R(192+i*46,277,38,48,'#b87038',6) for i in range(4))+E(336,257,34,7,'#fff')+E(336,252,28,6,'#e09a45')+E(336,250,24,5,'#ffd257')
# two tables
for x in (470,250):
    y=352 if x==250 else 330
    sc+=E(x,y+52,34,7,K,'opacity=".3"')+R(x-5,y,10,50,'#6b4a8a')+E(x,y+50,24,6,'#6b4a8a')+E(x,y+4,62,17,'#a81f2b')+E(x,y,62,17,'#e23c36')+E(x,y-2,26,7,'#fff')+E(x,y-4,21,5,'#ffd257')
svg('locale',800,418,sc)
# things to buy, each with its own size
I=[
 ('pianta',70,120,P('M18 78H52L47 118H23Z','#e06a3a')+R(14,72,42,12,'#f08a56',4)+L('M35 74Q34 40 35 12',"#1f8f3f",5)+''.join(P(f'M35 {y}Q{35+q*22} {y-22} {35+q*32} {y-6}Q{35+q*18} {y+8} 35 {y}Z',('#27a345','#3fc060')[q>0]) for y in (70,52,34) for q in (-1,1))+P('M35 30Q22 10 35 2Q48 10 35 30Z','#3fc060')),
 ('quadro',84,70,R(0,0,84,70,'#c98a10',6)+R(6,6,72,58,'#8fdcff',2)+P('M6 64V46L30 26L50 48L62 38L78 54V64Z','#3fb65c')+C(62,20,8,'#ffd45c')+P('M22 60L36 36L50 60Z','#ffd257')+P('M33 41L36 36L39 41Z','#b96a28')),
 ('lampade',120,84,''.join(L(f'M{x} 0V{h}',K,3)+C(x,h+22,18,'#ffe07f','opacity=".35"')+P(f'M{x-18} {h+18}Q{x-16} {h-2} {x} {h-2}Q{x+16} {h-2} {x+18} {h+18}Z',c)+E(x,h+18,9,4,'#fff6c8') for x,h,c in ((22,24,'#27a345'),(60,42,'#ffc22e'),(98,24,'#e23c36')))),
 ('jukebox',90,136,P('M4 132V44Q4 4 45 4Q86 4 86 44V132Z','#c8371f')+P('M12 128V46Q12 12 45 12Q78 12 78 46V128Z','#ffc22e')+P('M20 124V48Q20 20 45 20Q70 20 70 48V124Z','#8b5cf0')+R(26,38,38,26,'#1d1230',5)+C(45,51,10,'#59606f')+C(45,51,3.5,'#ffd45c')+''.join(R(28+i*13,72,9,6,c,2) for i,c in enumerate(('#fff','#6fd3ff','#ff7eb0')))+R(27,86,36,32,'#3a1f70',5)+''.join(R(31,90+i*7,28,3,'#b392ff',1) for i in range(4))),
 ('acquario',116,84,R(8,60,100,22,'#6b4a8a',4)+R(4,4,108,60,'#e6f7ff',8)+R(9,12,98,47,'#35b6e8',4)+P('M9 50Q40 42 70 51T107 48V59H9Z','#f0d27a')+L('M24 52Q18 40 25 30M90 52Q96 38 88 26','#27a345',4)+E(52,30,12,7,'#ff8a2b')+P('M62 30L72 22V38Z','#ff8a2b')+C(46,28,1.8,K)+E(78,42,8,5,'#ffd45c')+P('M71 42L64 37V47Z','#ffd45c')+C(82,41,1.4,K)),
 ('neon',150,56,R(0,0,150,56,'#1d1230',12)+R(5,5,140,46,'none',9,'stroke="#ff5a9c" stroke-width="3"')+'<text x="75" y="38" text-anchor="middle" font-family="Rubik" font-weight="700" font-size="27" fill="#6ff0ff">PIZZA</text>'),
 ('gelati',104,92,R(2,24,100,64,'#f2f4fa',8)+R(2,58,100,30,'#ff7eb0',8)+R(10,30,84,24,'#8fdcff',5)+''.join(C(22+i*20,46,9,c) for i,c in enumerate(('#fff3c8','#7a4a2a','#ff8fa8','#9be08a')))+P('M8 30H96L88 8H16Z','#dff4ff','opacity=".75"')+P('M44 66H60L52 84Z','#e0a45c')+C(52,64,8,'#fff')),
 ('robot',84,130,R(16,108,52,18,'#3a4766',9)+C(26,120,8,'#1d1230')+C(58,120,8,'#1d1230')+R(18,54,48,56,'#8fa0ba',10)+R(28,64,28,16,'#1c2140',4)+R(33,42,18,14,'#5b6a84')+R(14,6,56,38,'#b9c6da',12)+R(20,13,44,24,'#1c2140',8)+L('M28 26Q32 19 36 26M48 26Q52 19 56 26','#5ff0ff',3.4)+L('M66 66H78V52','#5b6a84',7)+E(72,48,12,3.5,'#fff')+E(72,45,9,3,'#ffd257')),
 ('calcetto',150,92,L('M22 46L14 90M128 46L136 90','#5a3420',9)+P('M14 28H136L146 54H4Z','#8a5530')+P('M24 32H126L133 49H17Z','#2fae4f')+L('M75 32V49','#fff',2)+E(75,40,9,4,'none','stroke="#fff" stroke-width="2"')+''.join(L(f'M{x} 22V60','#c9cfdf',4)+R(x-4,32,8,12,c,2)+C(x,30,4,'#f4c19a')+C(x,63,5,K) for x,c in ((36,'#e23c36'),(56,'#2f7df4'),(94,'#e23c36'),(114,'#2f7df4')))),
 ('razzo',90,150,P('M20 96L4 128L26 122Z','#a92320')+P('M70 96L86 128L64 122Z','#a92320')+P('M34 122H56L52 148L45 138L38 148Z','#ff8a2b')+P('M45 4Q76 40 68 122H22Q14 40 45 4Z','#f2f4fa')+P('M45 4Q62 22 68 48H22Q28 22 45 4Z','#e23c36')+C(45,70,14,'#59677f')+C(45,70,10,'#6fd3ff')+R(24,100,42,8,'#e23c36'))]
for n,w,h,b in I: svg('o_'+n,w,h,b)
# the picture of the planet's menu
sl=lambda k,n,off:G(f'translate({off*math.sin(6.2832*(k+.5)/n):.1f} {-off*math.cos(6.2832*(k+.5)/n):.1f})',f'<g clip-path="url(#s{k})">{pz}</g>')
pie=''.join(f'<clipPath id="s{k}"><path d="M0 0L{120*math.sin(6.2832*k/4):.1f} {-120*math.cos(6.2832*k/4):.1f}A120 120 0 0 1 {120*math.sin(6.2832*(k+1)/4):.1f} {-120*math.cos(6.2832*(k+1)/4):.1f}Z"/></clipPath>' for k in range(4))
sal=lambda x,y:G(f'translate({x-20} {y-20})',TOP[1])
svg('moon',120,120,C(60,60,56,'#f1e8fb')+P('M99.6 20.4A56 56 0 0 1 20.4 99.6A70 70 0 0 0 99.6 20.4Z','#cdb8e4')+G('translate(57 63) scale(.36)',pie+''.join(sl(k,4,20 if k==0 else 4) for k in range(4))+sal(48,-52)+sal(-38,-40)+sal(-42,36)+sal(38,42)))
def pill(n,icon,label,bg,w,bg2=None):
    for f in('','_f'):
        o='box-shadow:0 0 0 3px #35104f,0 0 0 7px %s;'%('#fff' if bg=='#ffd45c' else '#ffd45c') if f else ''
        sp.append((n+f,w+16,60,f'<div style="position:absolute;left:8px;top:8px;width:{w}px;height:44px;border-radius:22px;background:{bg};color:{K};{o}display:flex;align-items:center;justify-content:center;gap:9px;font:700 18px Rubik">{icon}{label}</div>'))
ic=lambda b,w=24:f'<svg width="{w}" height="24" viewBox="0 0 {w} 24">{b}</svg>'
next_=ic(L('M3 12H20M13 5L20 12L13 19',K,3.6)); again=ic(P('M19 7A9 9 0 1 0 21 13M20 2V8H14','none',f'stroke="{K}" stroke-width="3.4" stroke-linecap="round" stroke-linejoin="round"'))
bell=ic(P('M2 18A10 10 0 0 1 22 18Z',K)+R(1,19.5,22,3,K,1.5)+C(12,5.5,2.4,K)); help_=ic(C(12,12,11,K)+'<text x="12" y="17.5" text-anchor="middle" font-family="Rubik" font-weight="700" font-size="16" fill="#fff">?</text>')
house=ic(P('M3 10L5 3H19L21 10Z','#c8371f')+R(4,10,16,12,K,1)+R(9,14,6,8,'#ffd45c')); mini=ic(C(12,12,11,'#c97a30')+C(12,12,8.4,'#ffd257')+C(9,9,2.2,'#d9394a')+C(15,11,2.2,'#d9394a')+C(10.5,15.5,2.2,'#d9394a')); disk=ic(P('M12 3V14M7 10L12 15L17 10M4 20H20','none',f'stroke="{K}" stroke-width="3.4" stroke-linecap="round" stroke-linejoin="round"'))
pill('b_servi',bell,'Servi','#ffd45c',164); pill('b_avanti',next_,'Avanti','#ffd45c',164); pill('b_aiuto',help_,'Aiuto','#fff',104)
pill('b_locale',house,'La mia pizzeria','#fff',214); pill('b_inventa',mini,'Inventa una pizza','#fff',226); pill('b_salva',disk,'Salva','#ffd45c',164)
pill('b_ancora',again,'Ancora','#fff',164); pill('b_giorni','','Altro giorno','#ffd45c',164)
H=['<style>@font-face{font-family:Rubik;font-weight:700;src:url(file://%s/fonts/Rubik-Bold.ttf)}svg{display:block}body{margin:0;background:transparent}</style>'%os.getcwd()]
x=y=rowh=0; pos=[]
for n,w,h,b in sp:
    if x+w>1700: x=0; y+=rowh+4; rowh=0
    H.append(f'<div style="position:absolute;left:{x}px;top:{y}px;width:{w}px;height:{h}px;overflow:hidden">{b}</div>'); pos.append((n,x,y,w,h)); x+=w+4; rowh=max(rowh,h)
open('/tmp/piz.html','w').write('<!doctype html><meta charset=utf-8>'+''.join(H))
subprocess.run(['google-chrome','--headless','--no-sandbox','--disable-gpu','--hide-scrollbars','--allow-file-access-from-files','--default-background-color=00000000',f'--window-size=1700,{y+rowh+100}','--virtual-time-budget=3000','--screenshot=/tmp/piz.png','file:///tmp/piz.html'],stderr=subprocess.DEVNULL,check=True)
im=Image.open('/tmp/piz.png').convert('RGBA')
for n,x,y,w,h in pos: im.crop((x,y,x+w,y+h)).save(f'{OUT}/pizzeria_{n}.png',optimize=True)
print(len(pos),'pictures',im.size)
