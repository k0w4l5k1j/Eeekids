# Draws the pictures of the app "Tabelline" (all named tabelline_*). Usage: art_tabelline.py [folder], default ../vm/system/base/art
import os,sys,subprocess,random,math
from PIL import Image
OUT=sys.argv[1] if len(sys.argv)>1 else '../vm/system/base/art'; K='#35104f'
R=lambda x,y,w,h,c,r=0:f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{c}"/>'
P=lambda d,c,t='':f'<path d="{d}" fill="{c}" {t}/>'
L=lambda d,c,w:f'<path d="{d}" fill="none" stroke="{c}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round"/>'
C=lambda x,y,r,c,t='':f'<circle cx="{x}" cy="{y}" r="{r}" fill="{c}" {t}/>'
E=lambda x,y,a,b,c,t='':f'<ellipse cx="{x}" cy="{y}" rx="{a}" ry="{b}" fill="{c}" {t}/>'
sp=[]
def svg(n,w,h,b): sp.append((n,w,h,f'<svg width="{w}" height="{h}" viewBox="0 0 {w} {h}">{b}</svg>'))
# cars from behind, 170x104
CARS=(('#e23c36','#a92320','#ff6d62'),('#2f7df4','#1c51b0','#6fa9ff'),('#27a345','#17702d','#5cd07a'),('#8b5cf0','#5f37b8','#b392ff'),('#ffc22e','#c98a10','#ffe07f'))
def car(a,d,l):
    return (E(85,97,80,7,K,'opacity=".35"')+R(12,62,30,36,'#1d1230',9)+R(128,62,30,36,'#1d1230',9)          # shadow, wheels
      +P('M44 36Q50 12 60 10H110Q120 12 126 36Z',d)+P('M54 34Q58 17 64 16H106Q112 17 116 34Z','#bfe9ff')+P('M84 34L94 16H106Q112 17 116 34Z','#8fcdf0')
      +P('M8 52Q10 38 26 35Q85 27 144 35Q160 38 162 52V74Q162 84 152 84H18Q8 84 8 74Z',a)+P('M10 48Q12 38 26 35Q85 27 144 35Q158 38 160 48Q85 38 10 48Z',l)
      +P('M8 68H162V74Q162 84 152 84H18Q8 84 8 74Z',d)
      +R(16,50,32,13,'#fff',6.5)+R(18,52,28,9,'#ff3b4e',4.5)+R(122,50,32,13,'#fff',6.5)+R(124,52,28,9,'#ff3b4e',4.5)
      +R(62,50,46,19,'#fff',4)+R(54,80,20,10,'#59606f',5)+R(96,80,20,10,'#59606f',5)+C(64,85,3.4,'#1d1230')+C(106,85,3.4,'#1d1230')
      +R(4,20,162,9,d,4.5)+R(4,19,162,5,a,2.5)+R(28,24,7,13,d)+R(135,24,7,13,d))
for i,c in enumerate(CARS): svg(f'auto{i}',170,104,car(*c))
svg('auto_no',170,104,'<g opacity=".55">'+car('#7d4fa3','#59237c','#9a72bd')+'</g>'+R(68,46,34,28,'#ffd45c',6)+L('M75 46V38A10 10 0 0 1 95 38V46','#ffd45c',6)+C(85,58,4,K)+R(83.4,58,3.2,9,K))
for i,q in enumerate((0,12)):
    f=lambda x:P(f'M{x-11} 2H{x+11}Q{x+12} 26 {x} {52-q}Q{x-12} 26 {x-11} 2Z','#ff7a3d')+P(f'M{x-6} 2H{x+6}Q{x+6} 16 {x} {34-q}Q{x-6} 16 {x-6} 2Z','#ffe07f')
    svg(f'fuoco{i}',70,54,f(14)+f(56))
svg('fumo',150,70,''.join(C(x,y,r,'#fff',f'opacity="{o}"') for x,y,r,o in ((30,44,22,.55),(56,30,20,.5),(82,40,24,.6),(110,28,18,.45),(126,46,18,.5))))
# things beside the road, 200x220, standing on the lower edge; three landscapes
svg('lato0_0',200,220,E(100,214,60,6,'#000','opacity=".18"')+R(88,130,24,84,'#8a5530',6)+P('M100 130H112V214H100Z','#6f4224')+C(100,72,62,'#2c9a48')+C(58,104,40,'#2c9a48')+C(144,102,42,'#23833b')+C(112,60,46,'#3fb65c')+C(78,64,30,'#54c872'))
svg('lato0_1',200,220,E(100,214,54,6,'#000','opacity=".18"')+R(90,170,20,44,'#7a4a2a',4)+P('M100 6L150 86H50Z','#2b8c58')+P('M100 50L164 136H36Z','#247a4c')+P('M100 98L176 188H24Z','#1c6840')+P('M100 6L150 86H100ZM100 50L164 136H100ZM100 98L176 188H100Z','#000','opacity=".12"'))
svg('lato1_0',200,220,E(100,214,54,6,'#000','opacity=".18"')+L('M100 206V44','#2f9a5a',40)+L('M100 150H46V92','#2f9a5a',28)+L('M100 122H154V70','#2f9a5a',28)+L('M92 200V44M42 134V94M150 108V74','#5cc983',6)+C(100,24,11,'#ff6f91')+C(154,56,8,'#ff6f91'))
svg('lato1_1',200,220,E(100,214,92,7,'#000','opacity=".18"')+P('M14 214L32 150L58 128L80 84L122 76L142 116L172 142L188 214Z','#d9713d')+P('M122 76L142 116L172 142L188 214H120L134 150Z','#b45527')+P('M80 84L122 76L128 104L76 112Z','#f09a62'))
svg('lato2_0',200,220,E(100,214,40,5,'#000','opacity=".3"')+C(60,40,36,'#ffe9a0','opacity=".22"')+R(114,30,12,184,'#8e96b8',5)+R(102,200,36,14,'#6d7599',5)+L('M120 34Q118 18 92 20H70','#8e96b8',9)+R(40,20,42,16,'#fff2b8',8))
svg('lato2_1',200,220,R(36,8,128,206,'#3a4590',8)+P('M116 8H156Q164 8 164 16V214H116Z','#2b3473')+''.join(R(50+j*26,24+i*28,16,16,('#ffd45c','#6fd3ff','#26306b')[(i*5+j*3+i*j)%3],3) for i in range(6) for j in range(4))+R(80,190,30,24,'#1a2150',3))
svg('bandiera',200,220,R(92,10,10,204,'#dfe4f2',4)+R(100,14,90,68,'#fff',2)+''.join(R(100+i*15,14+j*17,15,17,'#1d1230') for i in range(6) for j in range(4) if (i+j)%2))
# far landscapes, 1600x128, the two ends meet
def wave(y,amps,n=80):
    pts=[(x*1600/n, y+sum(a*math.sin(2*math.pi*k*x/n+p) for a,k,p in amps)) for x in range(n+1)]
    return 'M0 128L'+'L'.join(f'{a:.0f} {b:.1f}' for a,b in pts)+'L1600 128Z'
def grad(i,*st): return f'<defs><linearGradient id="g{i}" x1="0" y1="0" x2="0" y2="1">'+''.join(f'<stop offset="{o}" stop-color="{c}"/>' for o,c in st)+f'</linearGradient></defs>'+R(0,0,1600,128,f'url(#g{i})')
cl=lambda x,y,s:'<g opacity=".92">'+E(x,y,40*s,11*s,'#fff')+C(x-12*s,y-7*s,13*s,'#fff')+C(x+10*s,y-10*s,16*s,'#fff')+'</g>'
svg('fondo0',1600,128,grad(0,(0,'#58b8ff'),(1,'#d3f1ff'))+cl(120,34,1)+cl(520,24,.8)+cl(890,40,1.1)+cl(1290,26,.9)+P(wave(92,((12,3,0),(8,7,1))),'#8fd3b0')+P(wave(108,((7,5,2),(5,9,0))),'#62bd7f'))
random.seed(4)
mesa=''.join(P(f'M{x-w} 128L{x-w*.8:.0f} {y}H{x+w*.8:.0f}L{x+w} 128Z',c)+P(f'M{x+w*.2:.0f} {y}H{x+w*.8:.0f}L{x+w} 128H{x+w*.3:.0f}Z','#7a2c5a','opacity=".25"') for x,w,y,c in ((170,80,70,'#c0496a'),(430,120,86,'#d35f5f'),(760,60,60,'#c0496a'),(1010,110,80,'#d35f5f'),(1380,90,66,'#c0496a')))
svg('fondo1',1600,128,grad(1,(0,'#7a3fa8'),(.55,'#ff8a5c'),(1,'#ffd98a'))+C(620,70,30,'#fff1b8')+mesa+P(wave(114,((5,4,1),(3,11,0))),'#e58a4c'))
st=''.join(C(random.randint(4,1596),random.randint(4,70),random.choice((1,1.3,1.9)),'#e9e4ff') for _ in range(110))
x=0; b=''
while x<1590:
    w=random.randint(34,76); w=min(w,1600-x); h=random.randint(26,78)
    b+=R(x,128-h,w,h,random.choice(('#262e74','#2f3888','#1f2663')))+''.join(R(x+6+i*11,128-h+7+j*12,5,6,random.choice(('#ffd45c','#ffd45c','#8fdcff'))) for i in range((w-8)//11) for j in range((h-8)//12) if random.random()<.45); x+=w
svg('fondo2',1600,128,grad(2,(0,'#0f1445'),(1,'#4a3f9e'))+st+C(1120,34,20,'#fff4cf')+C(1129,29,17,'#1a1d57')+b)
# cups
cup=lambda a,d,l:(L('M24 24H10Q8 50 32 54M76 24H90Q92 50 68 54',d,7)+P('M24 12H76Q78 62 50 66Q22 62 24 12Z',a)+P('M58 12H76Q78 62 50 66Q62 50 58 12Z',d)+R(33,18,8,26,l,4)+R(45,62,10,16,d)+R(30,76,40,12,a,4))
for i,c in enumerate((('#7d4fa3','#6d4193','#8c60b0'),('#ffc83d','#d9971a','#fff0b0'),('#cfd6e6','#9aa5bf','#fff'),('#d98a4e','#a9602b','#f7bd90'))):
    svg(f'coppa{i}',26,26,f'<g transform="scale(.26)">{cup(*c)}</g>'); svg(f'coppona{i}',110,110,f'<g transform="scale(1.1)">{cup(*c)}</g>')
# the menu
for n,w,h,r in (('carta',136,84,18),('livello',200,56,18),('box',128,72,16)):
    for f,c in (('','#59237c'),('_h','#7d4fa3')): svg(n+f,w,h,R(0,0,w,h,c,r))
    svg(n+'_on',w,h,R(0,0,w,h,'#ffd45c',r)+(R(5,5,w-10,h-10,'#7d4fa3',r-4) if n!='livello' else ''))
svg('pannello',640,350,R(2,2,636,346,'#59237c',26)+'<rect x="2" y="2" width="636" height="346" rx="26" fill="none" stroke="#fff" stroke-width="4"/>')
b=C(60,60,56,'#f1e8fb')+P('M99.6 20.4A56 56 0 0 1 20.4 99.6A70 70 0 0 0 99.6 20.4Z','#cdb8e4')
svg('moon',120,120,b+'<g transform="translate(22 42) scale(.45)">'+car(*CARS[0])+'</g>'+'<g transform="translate(60 31)">'+C(0,0,15,'#ffd45c')+L('M-5.5 -5.5L5.5 5.5M5.5 -5.5L-5.5 5.5',K,5)+'</g>')
def pill(n,icon,label,bg,w):
    for f in('','_f'):
        o='box-shadow:0 0 0 3px #35104f,0 0 0 7px %s;'%('#fff' if bg=='#ffd45c' else '#ffd45c') if f else ''
        sp.append((n+f,w+16,60,f'<div style="position:absolute;left:8px;top:8px;width:{w}px;height:44px;border-radius:22px;background:{bg};color:{K};{o}display:flex;align-items:center;justify-content:center;gap:9px;font:700 18px Rubik">{icon}{label}</div>'))
play='<svg width="20" height="22" viewBox="0 0 20 22"><path d="M3 2L18 11L3 20Z" fill="#35104f" stroke="#35104f" stroke-width="3" stroke-linejoin="round"/></svg>'
again='<svg width="24" height="24" viewBox="0 0 24 24"><path d="M19 7A9 9 0 1 0 21 13M20 2V8H14" fill="none" stroke="#35104f" stroke-width="3.4" stroke-linecap="round" stroke-linejoin="round"/></svg>'
grid='<svg width="22" height="22" viewBox="0 0 22 22">'+''.join(R(1+i*7.2,1+j*7.2,5.6,5.6,c,1.6) for i in range(3) for j,c in enumerate(('#25913f','#d9641a',K)))+'</svg>'
pill('b_via',play,'Via!','#ffd45c',170); pill('b_tavola',grid,'La mia tavola','#fff',190)
pill('b_ancora',again,'Ancora','#ffd45c',170); pill('b_cambia','','Cambia gara','#fff',170)
H=['<style>@font-face{font-family:Rubik;font-weight:700;src:url(file://%s/fonts/Rubik-Bold.ttf)}svg{display:block}body{margin:0;background:transparent}</style>'%os.getcwd()]
x=y=rowh=0; pos=[]
for n,w,h,b in sp:
    if x+w>1700: x=0; y+=rowh+4; rowh=0
    H.append(f'<div style="position:absolute;left:{x}px;top:{y}px;width:{w}px;height:{h}px;overflow:hidden">{b}</div>'); pos.append((n,x,y,w,h)); x+=w+4; rowh=max(rowh,h)
open('/tmp/tab.html','w').write('<!doctype html><meta charset=utf-8>'+''.join(H))
subprocess.run(['google-chrome','--headless','--no-sandbox','--disable-gpu','--hide-scrollbars','--allow-file-access-from-files','--default-background-color=00000000',f'--window-size=1700,{y+rowh+100}','--virtual-time-budget=3000','--screenshot=/tmp/tab.png','file:///tmp/tab.html'],stderr=subprocess.DEVNULL,check=True)
im=Image.open('/tmp/tab.png').convert('RGBA')
for n,x,y,w,h in pos: im.crop((x,y,x+w,y+h)).save(f'{OUT}/tabelline_{n}.png',optimize=True)
print(len(pos),'pictures')
