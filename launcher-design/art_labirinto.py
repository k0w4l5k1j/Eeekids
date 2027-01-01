# Draws the pictures of the app "Labirinto" (all named labirinto_*). usage: art_labirinto.py [folder], default ../vm/system/base/art
import os,subprocess,random,sys
from PIL import Image
OUT=os.path.abspath(sys.argv[1] if len(sys.argv)>1 else '../vm/system/base/art'); K='#35104f'
if os.path.isdir('fonts'): F=os.path.abspath('fonts')
elif os.path.isdir('../launcher-design/fonts'): F=os.path.abspath('../launcher-design/fonts')
R=lambda x,y,w,h,c,r=0,t='':f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{c}" {t}/>'
P=lambda d,c,t='':f'<path d="{d}" fill="{c}" {t}/>'
L=lambda d,c,w:f'<path d="{d}" fill="none" stroke="{c}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round"/>'
C=lambda x,y,r,c,t='':f'<circle cx="{x}" cy="{y}" r="{r}" fill="{c}" {t}/>'
E=lambda x,y,a,b,c,t='':f'<ellipse cx="{x}" cy="{y}" rx="{a}" ry="{b}" fill="{c}" {t}/>'
sp=[]
def svg(n,w,h,b,k=1):
    w2,h2=round(w*k),round(h*k); sp.append((n,w2,h2,f'<svg width="{w2}" height="{h2}" viewBox="0 0 {w} {h}">{b}</svg>'))
# ---- the explorer: 96x96, seen from the front, the back and the side, two steps each, two colours
SH=lambda:E(48,86,24,6,'#1a0730','opacity=".28"')
def astro(d,f,a,b):
    l,r=(0,4) if f else (4,0); s=SH()
    if d=='lato':
        x=6 if f else -4
        s+=R(41+x,66,13,20-abs(x)//2,'#d5dcf0',6)+R(43-x,66,13,20-abs(x)//2,'#fff',6)
        s+=R(22,42,18,28,b,7)+R(32,44,32,30,'#fff',12)+R(32,58,32,7,a)+R(42+x/2,50,11,20,'#dfe5f5',5.5)+C(47.5+x/2,69,5.5,a)
        s+=C(49,30,24,'#fff')+P('M54 14C70 14 74 24 74 31C74 38 70 46 54 46C46 44 46 16 54 14Z',K)+P('M58 18C68 19 70 26 70 31C63 27 58 27 53 29C52 24 54 20 58 18Z','#6fd3ff')+C(35,31,5,a)
    else:
        s+=R(34,68-l,13,18,'#fff',6)+R(49,68-r,13,18,'#fff',6)+R(34,80-l,13,6,a,3)+R(49,80-r,13,6,a,3)
        s+=R(19,48+l,12,22,'#e3e8f6',6)+R(65,48+r,12,22,'#e3e8f6',6)+C(25,70+l,5.5,a)+C(71,70+r,5.5,a)
        s+=R(28,44,40,30,'#fff',12)
        if d=='giu':
            s+=R(28,60,40,6,a)+R(40,50,16,8,'#c9d3ea',3)+C(44,54,2,'#e23c36')+C(51,54,2,'#25913f')
            s+=C(48,30,26,'#fff')+R(27,17,42,28,K,14)+P('M33 27Q34 21 42 20H56Q63 21 64 28Q56 24 48 26Q40 24 33 27Z','#6fd3ff')+C(41,34,3,'#fff')+C(55,34,3,'#fff')+L('M44 39Q48 42 52 39','#fff',2)
        else:
            s+=R(31,42,34,28,b,8)+R(36,47,24,5,a,2.5)+R(36,56,24,5,a,2.5)+C(48,30,26,'#fff')+L('M30 30Q48 38 66 30','#d5dcf0',3)
        s+=C(22,31,5,a)+C(74,31,5,a)
    return s
for c,(a,b) in enumerate((('#ff7a3d','#c9541c'),('#1fa7e0','#1477a8'))):
    for d in('giu','su','lato'):
        for f in(0,1): svg(f'astro{c}_{d}{f}',96,96,astro(d,f,a,b))
# ---- things in the maze, 96x96
ROCKET=P('M24 44L0 84H30Z','#e23c36')+P('M70 44L94 84H64Z','#b92420')+P('M47 0C70 22 72 58 64 88H30C22 58 24 22 47 0Z','#eef0fa')+P('M47 0C70 22 72 58 64 88H50C62 56 60 24 47 0Z','#c3cbe2')+P('M47 0C54 7 59 14 62 22H32C35 14 40 7 47 0Z','#e23c36')+C(47,42,12,K)+C(47,42,8,'#6fd3ff')
svg('razzo',96,96,'<g transform="translate(5 2)scale(.92 1.02)">'+ROCKET+'</g>')
svg('fuoco',96,96,P('M22 0H74Q74 40 48 92Q22 40 22 0Z','#ff7a3d')+P('M34 0H62Q62 30 48 60Q34 30 34 0Z','#ffd45c'))
STAR='M48 8L60 34L88 37L67 56L73 84L48 70L23 84L29 56L8 37L36 34Z'
svg('stella',96,96,P(STAR,'#ffd45c',f'stroke="{K}" stroke-width="7" stroke-linejoin="round"')+P('M48 8L60 34L88 37L67 56L73 84L48 70Z','#f5b52e'))
svg('stella_no',96,96,P(STAR,'#9a78bd','stroke="#9a78bd" stroke-width="7" stroke-linejoin="round"'))
COL=('#e23c36','#2f6df4','#1f9a45')
SY=(lambda x,y,s,c:C(x,y,s,c),lambda x,y,s,c:R(x-s*.9,y-s*.9,s*1.8,s*1.8,c,s*.2),lambda x,y,s,c:P(f'M{x} {y-s*1.1}L{x+s*1.15} {y+s*.85}H{x-s*1.15}Z',c))
for i,c in enumerate(COL):
    k=lambda col,w:C(32,36,20,col)+L('M46 50L78 80M66 69L75 60M75 78L83 69',col,w)
    svg(f'chiave{i}',96,96,C(32,36,27,K)+L('M46 50L78 80M66 69L75 60M75 78L83 69',K,20)+k(c,10)+C(32,36,20,c)+SY[i](32,36,10,'#fff'))
    svg(f'segno{i}',96,96,C(48,48,46,K)+C(48,48,39,c)+SY[i](48,48,20,'#fff'))
svg('lampada',96,96,C(48,46,44,'#ffd45c','opacity=".35"')+C(48,46,33,'#ffd45c','opacity=".45"')+L('M36 24Q48 8 60 24',K,6)+R(32,24,32,10,K,4)+R(34,34,28,32,'#fff3bf',4,f'stroke="{K}" stroke-width="5"')+P('M48 39Q58 50 48 62Q38 50 48 39Z','#ff7a3d')+R(28,64,40,12,K,4))
for i,(a,b) in enumerate((('#ffb02e','#fff0b8'),('#d64bd0','#f9c8f6'))):
    svg(f'portale{i}',96,96,C(48,48,44,K)+C(48,48,39,a)+C(48,48,27,b)+L('M48 48Q58 46 56 38Q50 28 38 34Q26 44 34 58Q46 72 62 62Q72 54 70 42' if i==0 else 'M48 34L62 48L48 62L34 48Z',a if i==0 else '#a42aa0',7))
for f in(0,1):
    svg(f'robot{f}',96,96,SH()+C(30,82,8,K)+C(48,84,8,K)+C(66,82,8,K)+R(16,30,64,48,'#e23c36',14)+R(16,58,64,20,'#b92420',10)+R(16,54,64,10,'#b92420')+R(24,38,48,20,K,10)+C(38,48,6,'#ffd45c')+C(58,48,6,'#ffd45c')+L('M48 30V16',K,5)+C(48,13,7,'#ffd45c' if f else '#ff7a3d')+L('M36 69H60','#fff',4))
# ---- the four places
random.seed(5)
def place(i,base,dark,light):
    s=C(48,48,46,base)+P('M80.5 15.5A46 46 0 0 1 15.5 80.5A58 58 0 0 0 80.5 15.5Z',dark)
    if i==0: s+=E(32,34,11,9,dark)+E(60,56,8,7,dark)+E(30,62,6,5,dark)+E(58,24,5,4,light)
    if i==1: s+=L('M8 42Q30 30 50 40T88 34','#8a3020',5)+L('M12 62Q36 52 56 62T86 56',light,5)+C(36,24,6,dark)
    if i==2: s+=P('M20 74V52Q20 24 48 24Q76 24 76 52V74Z',K)+P('M34 74V60Q34 44 48 44Q62 44 62 60V74Z','#ffd45c')+P('M30 28L36 44L42 26ZM56 26L62 42L67 30Z',light)
    if i==3: s=C(48,48,46,K)+R(4,38,22,24,'#2f6df4',3)+R(70,38,22,24,'#2f6df4',3)+L('M4 50H26M70 50H92M15 38V62M81 38V62','#9cc0ff',2)+R(24,46,48,8,'#c3cbe2')+R(32,20,32,58,'#eef0fa',12)+P('M50 20H54Q64 20 64 32V66Q64 78 54 78H50Z','#c3cbe2')+C(48,38,8,K)+C(48,38,5,'#6fd3ff')+R(38,56,20,5,'#e23c36',2)
    return s
for i,c in enumerate((('#c9bfe2','#a295c6','#e9e3f6'),('#d9694b','#b5482f','#f09a7c'),('#2f8f94','#1f6c78','#7cd0cc'),('#eef0fa','#c3cbe2','#fff'))): svg(f'mondo{i}',96,96,place(i,*c),5/3)
svg('costruisci',96,96,R(6,6,84,84,'#f1e8fb',14)+L('M20 22H54M20 22V74H42M54 22V44H38M74 22V74H58M58 74V60',K,8)+'<g transform="translate(46 34)rotate(40 20 20)">'+R(14,-6,14,40,'#ffb02e')+P('M14 34H28L21 48Z','#f4d9b5')+P('M18.5 43H23.5L21 48Z',K)+R(14,-14,14,9,'#ff7a8c',3)+'</g>')
svg('indue',96,96,'<g transform="translate(-6 12)scale(.68)">'+astro('giu',0,'#ff7a3d','#c9541c')+'</g><g transform="translate(37 12)scale(.68)">'+astro('giu',1,'#1fa7e0','#1477a8')+'</g>')
svg('muro',96,96,''.join(R(10+x,18+y,w,17,'#8b5cf0',3) for x,y,w in((0,0,34),(38,0,38),(0,21,18),(22,21,34),(60,21,16),(0,42,34),(38,42,38)))); 
svg('gomma',96,96,'<g transform="rotate(-35 48 48)">'+R(10,30,76,36,'#ff7a8c',8)+R(10,30,28,36,'#fff',8)+R(30,30,10,36,'#fff')+'</g>')
svg('caso',96,96,R(12,12,72,72,'#fff',16)+''.join(C(x,y,7.5,K) for x,y in((32,32),(64,32),(48,48),(32,64),(64,64))))
# ---- cards
for n,c in(('','#59237c'),('_h','#7d4fa3')):
    svg('carta'+n,176,170,R(0,0,176,170,c,18)); svg('largo'+n,365,96,R(0,0,365,96,c,18)); svg('livello'+n,136,112,R(0,0,136,112,c,18))
    svg('attrezzo'+n,98,42,R(0,0,98,42,c,10)); 
svg('attrezzo_on',98,42,R(0,0,98,42,'#ffd45c',10)); svg('livello_no',136,112,R(0,0,136,112,'#471a66',18))
svg('lucchetto',96,96,L('M32 46V32Q32 16 48 16Q64 16 64 32V46','#a98cc6',9)+R(22,44,52,40,'#a98cc6',9)+C(48,60,6,'#471a66')+R(45.5,60,5,13,'#471a66',2))
svg('pannello',560,330,R(2,2,556,326,'#59237c',26)+'<rect x="2" y="2" width="556" height="326" rx="26" fill="none" stroke="#fff" stroke-width="4"/>')
def pill(n,icon,label,bg,w):
    for f in('','_f'):
        o='box-shadow:0 0 0 3px #35104f,0 0 0 7px %s;'%('#fff' if bg=='#ffd45c' else '#ffd45c') if f else ''
        sp.append((n+f,w+16,60,f'<div style="position:absolute;left:8px;top:8px;width:{w}px;height:44px;border-radius:22px;background:{bg};color:{K};{o}display:flex;align-items:center;justify-content:center;gap:9px;font:700 18px Rubik">{icon}{label}</div>'))
ic=lambda d,w=3.2:f'<svg width="24" height="24" viewBox="0 0 24 24">{L(d,K,w)}</svg>'
play='<svg width="20" height="22" viewBox="0 0 20 22"><path d="M3 2L18 11L3 20Z" fill="#35104f" stroke="#35104f" stroke-width="3" stroke-linejoin="round"/></svg>'
bulb='<svg width="22" height="26" viewBox="0 0 22 26">'+P('M11 1A9 9 0 0 1 16 17.500V19H6V17.500A9 9 0 0 1 11 1Z',K)+R(6.5,21,9,4,K,2)+'</svg>'
again=ic('M19 7A9 9 0 1 0 21 13M20 2V8H14'); dice='<svg width="24" height="24" viewBox="0 0 24 24">'+R(1,1,22,22,K,6)+''.join(C(x,y,2.3,'#ffd45c') for x,y in((7,7),(17,7),(12,12),(7,17),(17,17)))+'</svg>'
pill('b_aiuto',bulb,'Aiuto','#fff',112); pill('b_ancora',again,'Ancora','#fff',150); pill('b_avanti',play,'Avanti','#ffd45c',160); pill('b_livelli','','Livelli','#fff',130)
pill('b_continua',play,'Continua','#ffd45c',160); pill('b_caso',dice,'A sorpresa','#ffd45c',180); pill('b_prova',play,'Prova','#ffd45c',116); pill('b_modifica',ic('M4 20L5 15L16 4L20 8L9 19Z'),'Modifica','#fff',150)
pill('b_riempi','','Riempi','#fff',92); pill('b_svuota','','Svuota','#fff',92); pill('b_gioca',play,'Gioca','#ffd45c',150)
# ---- backgrounds: the night sky with a bit of ground of each place
def sky(i,a,b):
    s=R(0,0,800,480,K)+''.join(C(random.randint(4,796),random.randint(64,478),random.choice((1,1.2,1.8)),'#e9d8ff') for _ in range(50))
    return s+P('M0 330Q200 280 400 312T800 290V480H0Z',a)+P('M0 400Q220 352 440 390T800 366V480H0Z',b)
for i,c in enumerate((('#4a2470','#59307f'),('#5c2349','#742c48'),('#2b1a52','#233057'),('#33205f','#2f2c6c'))): svg(f'fondo{i}',800,480,sky(i,*c))
H=['<style>@font-face{font-family:Rubik;font-weight:700;src:url(file://%s/Rubik-Bold.ttf)}svg{display:block}body{margin:0;background:transparent}</style>'%F]
x=y=rowh=0; pos=[]
for n,w,h,b in sp:
    if x+w>1600: x=0; y+=rowh+4; rowh=0
    H.append(f'<div style="position:absolute;left:{x}px;top:{y}px;width:{w}px;height:{h}px;overflow:hidden">{b}</div>'); pos.append((n,x,y,w,h)); x+=w+4; rowh=max(rowh,h)
open('/tmp/lab.html','w').write('<!doctype html><meta charset=utf-8>'+''.join(H))
subprocess.run(['google-chrome','--headless','--no-sandbox','--disable-gpu','--hide-scrollbars','--allow-file-access-from-files','--default-background-color=00000000',f'--window-size=1600,{y+rowh}','--virtual-time-budget=3000','--screenshot=/tmp/lab.png','file:///tmp/lab.html'],stderr=subprocess.DEVNULL,check=True)
im=Image.open('/tmp/lab.png').convert('RGBA'); os.makedirs(OUT,exist_ok=True)
for n,x,y,w,h in pos: im.crop((x,y,x+w,y+h)).save(f'{OUT}/labirinto_{n}.png',optimize=True)
print(len(pos),'pictures',sum(os.path.getsize(f'{OUT}/labirinto_{p[0]}.png') for p in pos)//1024,'KB')
