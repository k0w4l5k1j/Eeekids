# Draws the pictures of the app "Tastiera" into ../vm/system/base/art
import os,random,subprocess
src=open('gen.py').read(); N={}
exec(src[:src.index("out={'Main'")],N)
g=N['g']; OUT='../vm/system/base/art'; K='#35104f'
R=lambda x,y,w,h,c,r=0:f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{c}"/>'
P=lambda d,c:f'<path d="{d}" fill="{c}"/>'
L=lambda d,c,w:f'<path d="{d}" fill="none" stroke="{c}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round"/>'
C=lambda x,y,r,c:f'<circle cx="{x}" cy="{y}" r="{r}" fill="{c}"/>'
I={ # 100x100 box
'piano':R(4,18,92,66,'#e23c36',9)+R(4,18,92,22,'#b92420',9)+R(12,40,76,38,'#fff',3)+''.join(R(x,40,3,38,'#c9d2e6') for x in(26,41,56,71))+''.join(R(x,40,10,22,K,2) for x in(22,37,67)),
'organo':''.join(P(f'M{x} {y}H{x+13}V76H{x}Z','#ffc52b')+P(f'M{x+8} {y}H{x+13}V76H{x+8}Z','#e89f0c')+R(x+2,62,9,5,K,2) for x,y in((8,34),(25,20),(43,6),(61,20),(78,34)))+R(4,74,92,20,'#8a5a2b',5)+R(4,86,92,8,'#6b431c',4),
'carillon':R(6,20,14,60,'#e23c36',5)+R(23,24,14,52,'#ff9d4d',5)+R(40,28,14,44,'#ffc52b',5)+R(57,32,14,36,'#34b257',5)+R(74,36,14,28,'#2f9df4',5)+L('M30 96L74 10','#f0d0a8',6)+C(76,9,9,'#ff8fd0'),
'chitarra':'<g transform="rotate(42 50 50)">'+R(46,-4,9,52,'#8a5a2b',2)+R(42,-10,17,14,'#5a3a1c',3)+P('M50 40C64 40 66 50 63 58C74 64 74 94 50 96C26 94 26 64 37 58C34 50 36 40 50 40Z','#ff8a3d')+C(50,66,9,K)+R(40,82,20,5,K,2)+L('M48 0V82M53 0V82','#fff',1.5)+'</g>',
'spazio':'<g transform="rotate(32 50 50)">'+P('M42 78H58L50 104Z','#ffc52b')+P('M36 56L18 78H40Z','#e23c36')+P('M64 56L82 78H60Z','#b92420')+P('M50 -4C72 18 70 56 62 80H38C30 56 28 18 50 -4Z','#eef0fa')+P('M50 -4C72 18 70 56 62 80H52C64 50 62 20 50 -4Z','#c3cbe2')+P('M50 -4C58 4 63 12 65 22H35C37 12 42 4 50 -4Z','#e23c36')+C(50,40,10,K)+C(50,40,6.5,'#6fd3ff')+'</g>',
}
# the same twelve colours as in tastiera.c
COL='ff6b63 ff8658 ff9d4d ffb954 ffd45c 8fdc5a 7fd7ac 6fd3ff 94baff b9a2ff dc98e8 ff8fd0'.split()
def dark(c,k=.76): return '#'+''.join(f'{int(int(c[i:i+2],16)*k):02x}' for i in(0,2,4))
BLACK=(1,3,6,8,10)
sp=[]
def svg(n,w,h,b): sp.append(('tastiera_'+n,w,h,f'<svg width="{w}" height="{h}" viewBox="0 0 {w} {h}">{b}</svg>'))
def globe(cx,cy,r,a,b):
    k=r*.70711; return f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="{a}"/><path d="M{cx+k:.2f} {cy-k:.2f}A{r} {r} 0 0 1 {cx-k:.2f} {cy+k:.2f}A{r*1.25:.2f} {r*1.25:.2f} 0 0 0 {cx+k:.2f} {cy-k:.2f}Z" fill="{b}"/>'
for n,b in I.items(): svg('i_'+n,28,28,g(0,0,0,.28,b))
svg('moon',120,120,globe(60,60,56,'#f1e8fb','#cdb8e4')+g(0,24,24,.72,I['piano']))
W,H,BW,BH=46,174,30,106
def white(f,s,y): return P(f'M1 0H{W-1}V{H-10}a9 9 0 0 1 -9 9H10a9 9 0 0 1 -9 -9Z',s)+P(f'M1 0H{W-1}V{H-10-y}a9 9 0 0 1 -9 9H10a9 9 0 0 1 -9 -9Z',f)
def black(f,s,y): return P(f'M0 0H{BW}V{BH-7}a7 7 0 0 1 -7 7H7a7 7 0 0 1 -7 -7Z',s)+P(f'M3 0H{BW-3}V{BH-7-y}a5 5 0 0 1 -5 5H8a5 5 0 0 1 -5 -5Z',f)
svg('bianco',W,H,white('#fff','#cdb8e4',8)); svg('nero',BW,BH,black('#59237c','#35104f',9))
for i,c in enumerate(COL): svg(f'giu{i}',*((BW,BH,black('#'+c,'#35104f',3)) if i in BLACK else (W,H,white('#'+c,dark(c),3))))
def pill(n,icon,label,bg,w,fg=K):
    for f in('','_f'):
        o='box-shadow:0 0 0 3px #35104f,0 0 0 7px %s;'%('#fff' if bg=='#ffd45c' else '#ffd45c') if f else ''
        sp.append(('tastiera_'+n+f,w+16,60,f'<div style="position:absolute;left:8px;top:8px;width:{w}px;height:44px;border-radius:22px;background:{bg};color:{fg};{o}display:flex;align-items:center;justify-content:center;gap:8px;font:700 18px Rubik">{icon}{label}</div>'))
ic=lambda b:f'<svg width="22" height="22" viewBox="0 0 22 22">{b}</svg>'
STOP=ic(R(3,3,16,16,K,3))
pill('registra',ic(C(11,11,9,'#c4142e')),'Registra','#ff7a8c',134); pill('fermareg',STOP,'Ferma','#ff7a8c',134)
pill('ascolta',ic(P('M5 2.5Q5 1 6.500 1.800L19 9.600Q20.500 11 19 12.400L6.500 20.200Q5 21 5 19.500Z',K)),'Ascolta','#fff',122); pill('ferma',STOP,'Ferma','#ffd45c',122)
NOTE=ic(R(7.4,3,2.6,14,K)+R(17.4,1,2.6,14,K)+P('M7.400 3L20 1V6L7.400 8Z',K)+f'<ellipse cx="6" cy="17.500" rx="4" ry="3.200" fill="{K}"/><ellipse cx="16" cy="15.500" rx="4" ry="3.200" fill="{K}"/>')
pill('impara',NOTE,'Impara','#ff8fd0',120); pill('impara_canzone',NOTE,'Impara una canzone','#ff8fd0',250)
pill('nuovo','<svg width="24" height="24" viewBox="0 0 24 24"><path d="M12 4V20M4 12H20" fill="none" stroke="currentColor" stroke-width="3.6" stroke-linecap="round"/></svg>','','#fff',44)
STARD='M50 4L64 35L97 39L72 61L79 94L50 77L21 94L28 61L3 39L36 35Z'
pill('suona',ic(f'<path transform="scale(.22)" d="{STARD}" fill="{K}"/>'),'Suona','#8fdc5a',122); pill('fermasuona',STOP,'Ferma','#8fdc5a',122)
pill('ancora','<svg width="24" height="24" viewBox="0 0 24 24"><path d="M19 7A8.500 8.500 0 1 0 20.500 13M20 2V8H14" fill="none" stroke="currentColor" stroke-width="3" stroke-linecap="round" stroke-linejoin="round"/></svg>','Ancora','#8fdc5a',130); pill('altra',NOTE,'Altra canzone','#fff',182)
for n,b in I.items(): svg('g_'+n,56,56,g(0,0,0,.56,b))
svg('stella',44,44,g(0,2,2,.4,P(STARD,'#ffc52b')+P('M50 4L64 35L97 39L72 61L79 94L50 77Z','#e89f0c'))); svg('stella_no',44,44,g(0,2,2,.4,P(STARD,'#7d4fa3')))
random.seed(88)
def stars(w,h,n): return ''.join(f'<circle cx="{random.randint(6,w-6)}" cy="{random.randint(6,h-6)}" r="{random.choice((1.2,1.2,1.8,2.6))}" fill="#e9d8ff"/>' for _ in range(n))
hill=lambda w,h:P(f'M0 {h*.72}Q{w*.28} {h*.3} {w*.52} {h*.66}T{w} {h*.42}V{h}H0Z','#461a66')+P(f'M0 {h*.95}Q{w*.32} {h*.62} {w*.6} {h*.9}T{w} {h*.76}V{h}H0Z','#59237c')
svg('cielo',800,182,R(0,0,800,182,'#2a0b40')+stars(800,120,46)+hill(800,182))
keys=''.join(R(20+i*(600/21)+1,330,600/21-2,62,'#fff',4) for i in range(21))+''.join(R(20+(i+1)*(600/21)-8,328,16,38,K,3) for i in range(21) if i%7 not in(2,6))
svg('foglio',640,400,R(0,0,640,400,'#35104f')+stars(640,220,40)+hill(640,400)+R(0,322,640,78,K)+keys)
# the staff: a cream sheet, lines 12 apart, the bottom one (Mi) at y=96
SHEET='#fff8ec'
svg('rigo',782,142,R(0,0,782,142,SHEET,14)+''.join(R(14,95-12*i,754,2,'#b7a3cc') for i in range(5)))
svg('chiave',44,104,'<g transform="translate(20 20) scale(.7)">'+L('M8 74C-2 74 -2 62 7 62C20 62 24 84 10 88C-10 92 -22 72 -10 56C2 42 16 30 10 10C6 -2 -2 6 -1 22L9 92C11 106 -4 110 -8 100',K,5.5)+'</g>')
svg('diesis',12,22,L('M4 3V20M8.5 2V19',K,1.8)+L('M1.5 8.500L11 6.500M1.500 15.500L11 13.500',K,2.6))
for i,c in enumerate(COL):
    for e in(0,1): svg(f'nota{i}{"v" if e else ""}',20,16,f'<ellipse cx="10" cy="8" rx="8" ry="5.600" transform="rotate(-18 10 8)" fill="{SHEET if e else "#"+c}" stroke="{"#"+c if e else K}" stroke-width="{3 if e else 1.6}"/>'+(f'<ellipse cx="10" cy="8" rx="9" ry="6.600" transform="rotate(-18 10 8)" fill="none" stroke="{K}" stroke-width="1.2"/>' if e else ''))
def small(n,b): svg('v_'+n,28,28,g(0,0,0,.28,b))
small('spartito',R(2,14,96,72,'#fff8ec',10)+''.join(R(8,y,84,4,'#b7a3cc') for y in(28,40,52,64))+f'<ellipse cx="32" cy="66" rx="13" ry="10" fill="#ff6b63"/>'+R(41,30,5,36,K)+f'<ellipse cx="68" cy="54" rx="13" ry="10" fill="#6fd3ff"/>'+R(77,18,5,36,K))
small('volano',R(8,58,22,34,'#ff6b63',6)+R(39,30,22,40,'#ffd45c',6)+R(70,6,22,30,'#6fd3ff',6)+R(70,62,22,30,'#8fdc5a',6))
H_=['<style>body{margin:0;background:transparent;position:relative}</style>']; x=y=rowh=0; pos=[]
for n,w,h,b in sp:
    if x+w>1500: x=0; y+=rowh+4; rowh=0
    H_.append(f'<div style="position:absolute;left:{x}px;top:{y}px;width:{w}px;height:{h}px;overflow:hidden">{b}</div>'); pos.append((n,x,y,w,h)); x+=w+4; rowh=max(rowh,h)
FONT="<style>@font-face{font-family:Rubik;font-weight:700;src:url(file://%s/fonts/Rubik-Bold.ttf)}svg{display:block}</style>"%os.getcwd()
open('/tmp/tastiera.html','w').write('<!doctype html><meta charset=utf-8>'+FONT+''.join(H_))
subprocess.run(['google-chrome','--headless','--no-sandbox','--disable-gpu','--hide-scrollbars','--allow-file-access-from-files','--default-background-color=00000000',f'--window-size=1500,{y+rowh}','--virtual-time-budget=3000','--screenshot=/tmp/tastiera.png','file:///tmp/tastiera.html'],stderr=subprocess.DEVNULL,check=True)
for n,x,y,w,h in pos: subprocess.run(['convert','/tmp/tastiera.png','-crop',f'{w}x{h}+{x}+{y}','+repage','-strip','-define','png:color-type=6',f'{OUT}/{n}.png'],check=True)
print(len(pos),'pictures')
