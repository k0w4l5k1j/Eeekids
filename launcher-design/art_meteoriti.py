# Draws the pictures of the app "Meteoriti" into ../vm/system/base/art (all named meteoriti_*)
import os,subprocess,random
from PIL import Image
OUT='../vm/system/base/art'; K='#35104f'
R=lambda x,y,w,h,c,r=0:f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{c}"/>'
P=lambda d,c,t='':f'<path d="{d}" fill="{c}" {t}/>'
L=lambda d,c,w:f'<path d="{d}" fill="none" stroke="{c}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round"/>'
C=lambda x,y,r,c,t='':f'<circle cx="{x}" cy="{y}" r="{r}" fill="{c}" {t}/>'
E=lambda x,y,a,b,c,t='':f'<ellipse cx="{x}" cy="{y}" rx="{a}" ry="{b}" fill="{c}" {t}/>'
sp=[]
def svg(n,w,h,b): sp.append((n,w,h,f'<svg width="{w}" height="{h}" viewBox="0 0 {w} {h}">{b}</svg>'))
# the sky
random.seed(12)
stars=''.join(C(random.randint(6,794),random.randint(70,400),random.choice((1.2,1.2,1.8,2.6)),'#e9d8ff') for _ in range(75))
svg('cielo',800,480,R(0,0,800,480,K)+stars)
# rocks: 112x88, the sum is written over them
ROCK='M20 14L52 4L88 10L108 32L106 58L84 80L46 84L14 72L4 44Z'
for i,(a,b,c) in enumerate((('#b5482f','#8a3020','#d9694b'),('#7d5bd0','#5a3aa8','#9d80e6'),('#2b78b8','#1c568a','#4f9bd8'))):
    svg(f'roccia{i}',112,88,P(ROCK,a)+P('M88 10L108 32L106 58L84 80L46 84L14 72Q92 72 88 10Z',b)+E(30,24,9,6,c)+E(88,68,8,5,a)+E(20,56,5,4,b))
for i,(h,d) in enumerate(((0,0),(9,5))):    # two flames, one after the other
    svg(f'fiamma{i}',88,72,P(f'M4 72Q6 {36+d} 18 {20+h}Q24 {34-d} 30 {30+d}Q34 {12+d} 46 {2+h}Q50 {22-d} 58 {28+d}Q64 {20+d} 70 {14+h}Q84 {40-d} 84 72Z','#ff7a3d')+P(f'M18 72Q20 {50-d} 28 {44+d}Q36 {44-d} 44 {26+h}Q52 {44+d} 60 {44-d}Q70 {52+d} 70 72Z','#ffd45c'))
for i,(r,c1,c2) in enumerate(((26,'#fff','#ffd45c'),(42,'#ffd45c','#ff7a3d'),(54,'#ff7a3d','#e23c36'),(58,'none','#8b5cf0'))):
    import math
    pt=lambda q,k,n=11:'M'+'L'.join(f'{60+(q if j%2 else q*k)*math.cos(j*math.pi/n+i*.3):.1f} {60+(q if j%2 else q*k)*math.sin(j*math.pi/n+i*.3):.1f}' for j in range(2*n))+'Z'
    svg(f'scoppio{i}',120,120,(P(pt(r,.68),c2)+P(pt(r*.66,.68),c1)) if i<3 else ''.join(C(60+q*math.cos(j*.9),60+q*math.sin(j*.9),4 if j%2 else 6,'#ff7a3d' if j%3 else '#ffd45c') for j,q in enumerate((50,40,53,44,50,38,52))))
# the ship: 76x104, with two flames; the bottom bar
for i,q in enumerate((0,12)):
    svg(f'nave{i}',76,104,'<g transform="scale(.8)">'+P(f'M34 84L60 84L47 {126-q}Z','#ff7a3d')+P(f'M40 84L54 84L47 {108-q/2}Z','#ffd45c')+P('M24 44L0 84H30Z','#e23c36')+P('M70 44L94 84H64Z','#b92420')
      +P('M47 0C70 22 72 58 64 88H30C22 58 24 22 47 0Z','#eef0fa')+P('M47 0C70 22 72 58 64 88H50C62 56 60 24 47 0Z','#c3cbe2')+P('M47 0C54 7 59 14 62 22H32C35 14 40 7 47 0Z','#e23c36')+C(47,42,12,K)+C(47,42,8,'#6fd3ff')+'</g>')
svg('sparo',10,24,R(0,0,10,24,'#ff7a3d',5)+R(2,2,6,20,'#ffd45c',3))
HEART='M50 90C10 62 4 42 8 28C14 8 40 8 50 28C60 8 86 8 92 28C96 42 90 62 50 90Z'
for i,c in enumerate(('#35104f','#ff7a8c')): svg(f'cuore{i}',32,32,f'<g transform="scale(.32)">{P(HEART,c)}</g>')
svg('vite',216,60,R(0,0,216,60,'#59237c',20))
for n,c in(('','#fff'),('_si','#ffd45c'),('_no','#ff7a8c')): svg('conto'+n,260,60,R(0,0,260,60,c,20))
# the menu
S={'piu':L('M50 20V80M20 50H80','#fff',17),'meno':L('M20 50H80','#fff',17),'per':L('M28 28L72 72M72 28L28 72','#fff',17),'diviso':C(50,28,11,'#fff')+C(50,72,11,'#fff'),
   'misto':'<g transform="translate(6 6) scale(.42)">'+L('M50 20V80M20 50H80','#fff',18)+'</g><g transform="translate(52 6) scale(.42)">'+L('M20 50H80','#fff',18)+'</g><g transform="translate(6 52) scale(.42)">'+L('M28 28L72 72M72 28L28 72','#fff',18)+'</g><g transform="translate(52 52) scale(.42)">'+C(50,28,12,'#fff')+C(50,72,12,'#fff')+'</g>'}
BG={'piu':('#e23c36','#b92420'),'meno':('#2f6df4','#2350bd'),'per':('#25913f','#1b6d2f'),'diviso':('#d9641a','#ad4c10'),'misto':('#8b5cf0','#6d3fd0')}
for n in S:
    a,b=BG[n]
    svg('op_'+n,84,84,C(42,42,41,a)+P('M71 13A41 41 0 0 1 13 71A52 52 0 0 0 71 13Z',b)+f'<g transform="translate(14 14) scale(.56)">{S[n]}</g>')
svg('carta',136,150,R(0,0,136,150,'#59237c',18)); svg('carta_h',136,150,R(0,0,136,150,'#7d4fa3',18))
svg('carta_on',136,150,R(0,0,136,150,'#ffd45c',18)+R(5,5,126,140,'#7d4fa3',14))
svg('livello',200,60,R(0,0,200,60,'#59237c',18)); svg('livello_h',200,60,R(0,0,200,60,'#7d4fa3',18)); svg('livello_on',200,60,R(0,0,200,60,'#ffd45c',18))
svg('pannello',640,380,R(2,2,636,376,'#59237c',26)+'<rect x="2" y="2" width="636" height="376" rx="26" fill="none" stroke="#fff" stroke-width="4"/>')
b=C(60,60,56,'#f1e8fb')+P('M99.6 20.4A56 56 0 0 1 20.4 99.6A70 70 0 0 0 99.6 20.4Z','#cdb8e4')  # for the launcher
svg('moon',120,120,b+'<g transform="rotate(40 60 60)">'+P('M36 62Q38 34 46 26Q50 38 54 34Q56 22 62 14Q66 32 70 32Q74 28 77 24Q86 42 84 62Z','#ff7a3d')+P('M46 62Q48 46 56 42Q60 40 62 32Q68 44 72 46Q76 52 74 62Z','#ffd45c')+'</g>'+'<g transform="translate(27 51) scale(.44)">'+P(ROCK,'#7d5bd0')+P('M88 10L108 32L106 58L84 80L46 84L14 72Q92 72 88 10Z','#5a3aa8')+L('M56 26V62M38 44H74','#fff',11)+'</g>')
def pill(n,icon,label,bg,w):
    for f in('','_f'):
        o='box-shadow:0 0 0 3px #35104f,0 0 0 7px %s;'%('#fff' if bg=='#ffd45c' else '#ffd45c') if f else ''
        sp.append((n+f,w+16,60,f'<div style="position:absolute;left:8px;top:8px;width:{w}px;height:44px;border-radius:22px;background:{bg};color:{K};{o}display:flex;align-items:center;justify-content:center;gap:9px;font:700 18px Rubik">{icon}{label}</div>'))
play='<svg width="20" height="22" viewBox="0 0 20 22"><path d="M3 2L18 11L3 20Z" fill="#35104f" stroke="#35104f" stroke-width="3" stroke-linejoin="round"/></svg>'
again='<svg width="24" height="24" viewBox="0 0 24 24"><path d="M19 7A9 9 0 1 0 21 13M20 2V8H14" fill="none" stroke="#35104f" stroke-width="3.4" stroke-linecap="round" stroke-linejoin="round"/></svg>'
pill('b_gioca',play,'Gioca','#ffd45c',170); pill('b_pausa','<svg width="18" height="20" viewBox="0 0 18 20"><path d="M4 2V18M14 2V18" stroke="#35104f" stroke-width="5" stroke-linecap="round"/></svg>','Pausa','#fff',112)
pill('b_continua',play,'Continua','#ffd45c',170); pill('b_ancora',again,'Ancora','#ffd45c',170); pill('b_cambia','','Cambia gioco','#fff',170)
H=['<style>@font-face{font-family:Rubik;font-weight:700;src:url(file://%s/fonts/Rubik-Bold.ttf)}svg{display:block}body{margin:0;background:transparent}</style>'%os.getcwd()]
x=y=rowh=0; pos=[]
for n,w,h,b in sp:
    if x+w>1500: x=0; y+=rowh+4; rowh=0
    H.append(f'<div style="position:absolute;left:{x}px;top:{y}px;width:{w}px;height:{h}px;overflow:hidden">{b}</div>'); pos.append((n,x,y,w,h)); x+=w+4; rowh=max(rowh,h)
open('/tmp/met.html','w').write('<!doctype html><meta charset=utf-8>'+''.join(H))
subprocess.run(['google-chrome','--headless','--no-sandbox','--disable-gpu','--hide-scrollbars','--allow-file-access-from-files','--default-background-color=00000000',f'--window-size=1500,{y+rowh}','--virtual-time-budget=3000','--screenshot=/tmp/met.png','file:///tmp/met.html'],stderr=subprocess.DEVNULL,check=True)
im=Image.open('/tmp/met.png').convert('RGBA')
for n,x,y,w,h in pos: im.crop((x,y,x+w,y+h)).save(f'{OUT}/meteoriti_{n}.png',optimize=True)
print(len(pos),'pictures')
