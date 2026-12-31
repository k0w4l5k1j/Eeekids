# Draws the pictures of the app "Circuiti" into ../base/art (all named circuiti_*). Every shape is drawn here from scratch.
# Needs Python 3 with Pillow and Google Chrome. Run it from its own folder; fonts are taken from ./fonts or ../../launcher-design/fonts.
import os,subprocess,math
from PIL import Image
OUT='../base/art' if os.path.isdir('../base/art') else '../vm/base/art'
FONTS=os.path.realpath('fonts' if os.path.isdir('fonts') else '../../launcher-design/fonts')
K='#35104f'; SUN='#ffd45c'; WIRE='#4db2ff'; WIRED='#2a86d0'
R=lambda x,y,w,h,c,r=0,t='':f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{c}" {t}/>'
P=lambda d,c,t='':f'<path d="{d}" fill="{c}" {t}/>'
L=lambda d,c,w,t='':f'<path d="{d}" fill="none" stroke="{c}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round" {t}/>'
C=lambda x,y,r,c,t='':f'<circle cx="{x}" cy="{y}" r="{r}" fill="{c}" {t}/>'
# every part lies on a line from (-37,0) to (37,0), centred on 0,0
def lead(a,b): return L(f'M-37 0H{a}M{b} 0H37',WIRED,9)+L(f'M-37 0H{a}M{b} 0H37',WIRE,5)
def pila():
    s=lead(-28,28)+R(-31,-15,56,30,K,7)+R(24,-8,9,16,K,3)+R(25,-5,5,10,'#d7dce6',2)
    s+=R(-28,-12,50,24,'#3b3f55',5)+P('M2 -12H17A5 5 0 0 1 22 -7V7A5 5 0 0 1 17 12H2Z','#ff9a3c')+R(-28,-9,50,5,'#ffffff',2,'opacity=".25"')
    s+=L('M7 1H17M12 -4V6',K,3.6)+L('M-22 1H-13','#fff',3.6)
    return s
def lamp(st):       # 0 off, 1-3 light, 4 burnt
    glass=('#cfc3e6','#ffe08a','#ffd23c','#fff0a0','#5b5068')[st]; fil=('#6b5a8a','#ff9a3c','#ff8a1c','#ffffff','#241030')[st]
    s=lead(-14,14)
    s+=C(0,-20,18.5,K)+P('M-11 -10L-9 4H9L11 -10Z',K)+C(0,-20,15.5,glass)+P('M-9 -10L-7 2H7L9 -10Z',glass)
    s+=L('M-5 -2V-15L-8 -22L-3 -18L0 -24L3 -18L8 -22L5 -15V-2',fil,2.4) if st<4 else L('M-5 -2V-15L-8 -22M8 -22L5 -15V-2',fil,2.4)+L('M-9 -30Q-2 -36 6 -32',K,3,'opacity=".6"')
    s+=L('M-9 -26Q-6 -31 -1 -32','#fff',3,'opacity=".7"') if st<3 else ''
    s+=R(-14,-2,28,15,K,5)+R(-11,0,22,5,'#e3e7f0',2)+R(-11,6,22,4,'#aeb4c4',2)
    return s
def switch(on):
    s=lead(-24,24)+R(-30,-3,60,17,K,7)+R(-27,0,54,11,'#8a62b4',5)
    e=(21,-3) if on else (15,-25)
    s+=L(f'M-20 -2L{e[0]} {e[1]}',K,11)+L(f'M-20 -2L{e[0]} {e[1]}','#4cc06a' if on else '#ff7a8c',6)
    return s+C(-20,-1,6.5,K)+C(-20,-1,4,'#fff')+C(21,1,5.5,K)+C(21,1,3.2,'#fff')
def button(on):
    y=-6 if on else -13
    return lead(-22,22)+R(-11,y-3,22,20,K,6)+R(-8,y,16,14,'#ff5b72',4)+R(-8,y,16,4,'#ffa3b0',2)+R(-25,-3,50,17,K,7)+R(-22,0,44,11,'#8a62b4',5)
def fan():
    return lead(-26,26)+C(0,0,31,K)+C(0,0,28,'#7d4fa3')+C(0,0,24,'#45206a')+C(-31,0,5.5,K)+C(-31,0,3.6,'#ff5b72')
def blades(a):
    s=''.join(f'<g transform="rotate({a+k*120})">'+P('M0 0C-12 -6 -13 -20 -3 -22C6 -23 9 -10 0 0Z','#bfe6ff')+P('M0 0C-3 -8 -2 -18 -3 -22C6 -23 9 -10 0 0Z','#7cc4f5')+'</g>' for k in range(3))
    return s+C(0,0,5,K)+C(0,0,2.8,SUN)
def buzz(on):
    s=lead(-20,20)+C(0,0,23,K)+C(0,0,20,SUN if on else '#e9b84a')+C(0,0,12,'#c98a1e')+C(0,0,5,K)
    if on: s+=''.join(L(d,'#fff',3.4) for d in('M-13 -27Q0 -35 13 -27','M-13 27Q0 35 13 27'))
    return s
def led(on):
    a,b=('#ff4a5e','#ffb3bd') if on else ('#b8475a','#d98a98')
    s=lead(-16,18)+P('M-19 -17H1A17 17 0 0 1 1 17H-19Z',K,f'stroke="{K}" stroke-width="5" stroke-linejoin="round"')+P('M-17 -15H1A15 15 0 0 1 1 15H-17Z',a)+R(-19,-17,6,34,'#7c2536' if not on else '#c22d42',2)+L('M-8 -9H2',b,4)
    return s+P('M-8 -5L3 1.500L-8 8Z','#fff')
OBJ=['chiave','moneta','chiodo','matita','righello','gomma','legno','vetro']
def obj(i,bare=0):
    s='' if bare else lead(-24,24)
    if i==0: s+=L('M-4 0H20M12 0V8M18 0V7',K,9)+C(-12,0,12,K)+L('M-4 0H20M12 0V8M18 0V7','#e3b341',4.5)+C(-12,0,9,'#e3b341')+C(-13,0,3.6,K)
    if i==1: s+=C(0,0,19,K)+C(0,0,16,'#e3b341')+C(0,0,10.5,'#dfe4ee')+f'<text x="0" y="6" text-anchor="middle" font-family="Rubik" font-weight="700" font-size="16" fill="{K}">1</text>'
    if i==2: s+=P('M-19 -10H-15V-3H16L23 0L16 3H-15V10H-19Z',K,f'stroke="{K}" stroke-width="6" stroke-linejoin="round"')+P('M-15 -3H16L23 0L16 3H-15Z','#b9c1d1')+P('M-15 0H23L16 3H-15Z','#8d96aa')+R(-19,-10,4,20,'#dfe4ee',1)
    if i==3: s+=R(-23,-8,46,16,K,4)+R(-21,-5.5,34,11,'#ff9a3c')+R(-21,-1.5,34,3,'#e07a18')+P('M13 -5.500L22 0L13 5.500Z','#f3d9ae')+R(-24,-2,6,4,'#1c1c24',1)+P('M18 -2.500L23 0L18 2.500Z','#1c1c24')
    if i==4: s+=R(-24,-10,48,20,K,4)+R(-21,-7,42,14,'#6fd38b',2)+L('M-16 -6V0M-10 -6V-2M-4 -6V0M2 -6V-2M8 -6V0M14 -6V-2',K,2)
    if i==5: s+=R(-21,-12,42,24,K,7)+R(-18,-9,36,18,'#ff8fb0',5)+P('M4 -9H13A5 5 0 0 1 18 -4V4A5 5 0 0 1 13 9H4Z','#4db2ff')
    if i==6: s+=R(-24,-8,48,16,K,8)+R(-21,-5,42,10,'#d9a066',5)+L('M-14 -1H4M-6 2H14','#a8703a',2)
    if i==7: s+=P('M-15 -17H15L11 17H-11Z',K,f'stroke="{K}" stroke-width="7" stroke-linejoin="round"')+P('M-15 -17H15L11 17H-11Z','#c9f1f7')+P('M-13.500 -4H13.500L11 17H-11Z','#6cc4e8')+L('M-9 -12L-6 12','#fff',3)
    if bare: return s
    for x,d in((-25,1),(25,-1)): s+=R(x-6,-7,12,14,K,4)+R(x-3.5,-4.5,7,9,'#ff5b72' if d>0 else '#8a8fa3',2)
    return s
def wire(): return L('M-37 0H37',WIRED,9)+L('M-37 0H37',WIRE,5)
def halo(r,c,o): return f'<defs><radialGradient id="h{r}"><stop offset="0" stop-color="{c}" stop-opacity="{o}"/><stop offset=".35" stop-color="{c}" stop-opacity="{o*.6}"/><stop offset="1" stop-color="{c}" stop-opacity="0"/></radialGradient></defs>'+C(0,0,r,f'url(#h{r})')
def bolt(c=SUN,st=K,w=6): return P('M6 -34L-22 6H-3L-8 34L22 -8H3Z',c,f'stroke="{st}" stroke-width="{w}" stroke-linejoin="round" paint-order="stroke"')
def socket():       # Italian mains socket, three holes in a row
    return R(-62,-44,124,88,K,16)+R(-57,-39,114,78,'#f4f1fa',12)+R(-24,-34,48,68,'#dcd4ea',10)+''.join(C(0,y,5.5,K) for y in(-19,0,19))
def book(): return P('M0 -20C-12 -30 -30 -30 -38 -26V26C-30 22 -12 22 0 32C12 22 30 22 38 26V-26C30 -30 12 -30 0 -20Z','#fff',f'stroke="{K}" stroke-width="6" stroke-linejoin="round" paint-order="stroke"')+L('M0 -18V28',K,4)+L('M-28 -14Q-18 -16 -10 -12M-28 -2Q-18 -4 -10 0','#b79bd3',4)+f'<g transform="translate(19 2) scale(.5)">{bolt()}</g>'
def cup(): return L('M-22 -24H-36Q-36 0 -16 2M22 -24H36Q36 0 16 2',SUN,7)+P('M-24 -32H24V-10Q24 14 0 16Q-24 14 -24 -10Z',SUN)+P('M8 -32H24V-10Q24 14 0 16Q12 8 8 -32Z','#f0a92a')+R(-5,14,10,12,'#f0a92a')+R(-20,25,40,9,SUN,4)
def tri(): return P('M0 -34L38 32H-38Z',SUN,f'stroke="{K}" stroke-width="8" stroke-linejoin="round" paint-order="stroke"')+P('M0 -34L38 32H-38Z',SUN,f'stroke="{SUN}" stroke-width="4" stroke-linejoin="round"')+f'<g transform="translate(0 8) scale(.55)">{bolt(K,K,0)}</g>'
sp=[]
def svg(n,w,h,b): sp.append((n,w,h,f'<svg width="{w}" height="{h}" viewBox="0 0 {w} {h}">{b}</svg>'))
def part(n,b,rots,size=80):
    for r in range(rots): svg(f'{n}_{r}',size,size,f'<g transform="translate({size/2} {size/2}) rotate({(0,90,180,270)[r]})">{b}</g>')
part('pila',pila(),4); part('fan',fan(),4); part('led0',led(0),4); part('led1',led(1),4)
for i in range(5): part(f'luce{i}',lamp(i),2)
for i in range(2): part(f'int{i}',switch(i),2); part(f'tasto{i}',button(i),2); part(f'cic{i}',buzz(i),2)
for i in range(8): part(f'ogg{i}',obj(i),2)
for i in range(8): svg(f'pale{i}',50,50,f'<g transform="translate(25 25)">{blades(i*15)}</g>')
for i,(r,c,o) in enumerate(((44,'#ffb84a',.55),(62,'#ffd45c',.8),(80,'#fff0a0',.95))): svg(f'alone{i+1}',2*r,2*r,f'<g transform="translate({r} {r})">{halo(r,c,o)}</g>')
svg('alone4',90,90,f'<g transform="translate(45 45)">{halo(45,"#ff5b72",.75)}</g>')     # led
svg('alone5',110,110,f'<g transform="translate(55 55)">{halo(55,"#ff3030",.9)}</g>')     # hot battery
svg('punto',12,12,C(6,6,5.5,K)+C(6,6,4.2,SUN)); svg('punto_r',12,12,C(6,6,5.5,K)+C(6,6,4.2,'#ff5b72'))
svg('nodo',14,14,C(7,7,5,'#8a62b4')); svg('nodo_f',14,14,C(7,7,6.5,WIRED)+C(7,7,4,'#fff'))
svg('gira',30,30,C(15,15,14.5,K)+C(15,15,12,SUN)+L('M20.500 12.500A6.200 6.200 0 1 0 20.800 17.500M21.500 7.500V13H16',K,3))
svg('si',16,16,C(8,8,8,K)+C(8,8,6.5,'#4cc06a')+L('M5 8.300L7.300 10.600L11 6','#fff',2.2)); svg('no',16,16,C(8,8,8,K)+C(8,8,6.5,'#ff5b72')+L('M5.700 5.700L10.300 10.300M10.300 5.700L5.700 10.300','#fff',2.2))
G=lambda x,y,k,s:f'<g transform="translate({x} {y}) scale({k})">{s}</g>'
rub=R(-20,-12,40,24,K,7)+R(-17,-9,34,18,'#ff8fb0',5)+R(-17,-9,14,18,'#fff',5)
for i,(b,dy) in enumerate(((wire(),0),(pila(),0),(lamp(2),11),(switch(0),5),(button(0),3),(fan()+blades(10),0),(buzz(0),0),(led(1),0),(obj(2),0),(rub,0))): svg(f"i{i}",42,34,G(21,17+dy*.5,.53,b))
for i in range(8): svg(f'cosa{i}',40,40,G(20,20,.78,obj(i,1)))
svg('m0',110,90,G(55,58,1.45,lamp(3)))
svg('m1',110,90,G(55,45,1.2,cup())); svg('m2',110,90,G(55,44,1.2,book())); svg('m3',110,90,G(55,45,1.12,tri()))
svg('presa',150,110,G(75,55,1.1,socket())); svg('attento',90,80,G(45,41,1,tri()))
svg('moon',120,120,C(60,60,56,'#f1e8fb')+P('M99.6 20.4A56 56 0 0 1 20.4 99.6A70 70 0 0 0 99.6 20.4Z','#cdb8e4')+G(60,66,.75,halo(66,'#ffc62e',.95))+f'<clipPath id="mo"><circle cx="60" cy="60" r="56"/></clipPath><g clip-path="url(#mo)">'+G(60,72,1.5,lamp(2))+'</g>')
if __name__=='__main__':
    H=['<style>@font-face{font-family:Rubik;font-weight:700;src:url(file://%s/Rubik-Bold.ttf)}svg{display:block}body{margin:0;background:transparent}</style>'%FONTS]
    x=y=rowh=0; pos=[]
    for n,w,h,b in sp:
        if x+w>1500: x=0; y+=rowh+4; rowh=0
        H.append(f'<div style="position:absolute;left:{x}px;top:{y}px;width:{w}px;height:{h}px;overflow:hidden">{b}</div>'); pos.append((n,x,y,w,h)); x+=w+4; rowh=max(rowh,h)
    open('/tmp/circuiti.html','w').write('<!doctype html><meta charset=utf-8>'+''.join(H))
    subprocess.run(['google-chrome','--headless','--no-sandbox','--disable-gpu','--hide-scrollbars','--allow-file-access-from-files','--default-background-color=00000000',f'--window-size=1500,{y+rowh}','--virtual-time-budget=3000','--screenshot=/tmp/circuiti.png','file:///tmp/circuiti.html'],stderr=subprocess.DEVNULL,check=True,timeout=60)
    im=Image.open('/tmp/circuiti.png').convert('RGBA')
    for n,x,y,w,h in pos: im.crop((x,y,x+w,y+h)).save(f'{OUT}/circuiti_{n}.png',optimize=True)
    print(len(pos),'pictures')
