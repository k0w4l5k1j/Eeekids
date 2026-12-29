# Draws every picture of the Spazio launcher and saves them as PNG files in ../vm/base/art
import os,re,subprocess
src=open('gen.py').read(); ns={}
exec(src[:src.index("out={'Main'")],ns)
OBJ,APP,PL,g=ns['OBJ'],ns['APP'],ns['PL'],ns['g']
OUT='../vm/base/art'; os.makedirs(OUT,exist_ok=True)
I=dict(disegno=APP['Disegno'],mattoncini=APP['Mattoncini'],cartoni=APP['Cartoni animati'],casa=APP['Casa in 3D'])
R=lambda x,y,w,h,c,r=0:f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{c}"/>'
L=lambda d,c,w:f'<path d="{d}" fill="none" stroke="{c}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round"/>'
C=lambda x,y,r,c:f'<circle cx="{x}" cy="{y}" r="{r}" fill="{c}"/>'
K='#39406e'
I['calcolo']=R(8,8,40,40,'#e23c36',8)+R(52,8,40,40,'#2f9df4',8)+R(8,52,40,40,'#34b257',8)+R(52,52,40,40,'#ffc52b',8)+L('M28 18V38M18 28H38M62 28H82M20 64L36 80M36 64L20 80','#fff',7)+L('M62 66H82M62 78H82','#5a3a00',7)
I['geometria']='<path d="M10 90V14L86 90Z M26 74H48L26 52Z" fill="#ffc52b" fill-rule="evenodd"/><path d="M10 14L86 90H74L10 26Z" fill="#e89f0c"/>'+f'<circle cx="68" cy="32" r="20" fill="none" stroke="#2f9df4" stroke-width="8"/>'
I['grafici']=R(8,8,84,84,'#fff',8)+L('M22 18V78H82',K,6)+L('M26 70C40 70 40 30 54 34S66 60 80 22','#e23c36',7)
I['indovinelli']='<path d="M50 6A32 32 0 0 1 68 64Q64 68 64 74H36Q36 68 32 64A32 32 0 0 1 50 6Z" fill="#ffc52b"/><path d="M50 6A32 32 0 0 1 68 64Q64 68 64 74H54Q74 40 50 6Z" fill="#e89f0c"/>'+R(36,77,28,8,K,3)+R(41,87,18,7,K,3)+L('M34 34A17 17 0 0 1 46 21','#fff',5)
I['elementi']=''.join(f'<ellipse cx="50" cy="50" rx="43" ry="16" transform="rotate({a} 50 50)" fill="none" stroke="{c}" stroke-width="5"/>' for a,c in((0,'#2f9df4'),(60,'#34b257'),(120,'#8b5cf0')))+C(50,50,11,'#e23c36')+C(93,50,6,'#1b77cc')+C(28,13,6,'#25913f')
I['fisica']=R(10,8,80,9,K,3)+L('M34 17V62M52 17V62',K,3)+L('M70 17L88 58',K,3)+C(34,70,11,'#2f9df4')+C(54,70,11,'#2f9df4')+C(91,64,11,'#e23c36').replace('91','87')
I['paesi']='<path d="M6 46L34 36L64 46L94 36V84L64 94L34 84L6 94Z" fill="#8fdc8f"/><path d="M34 36L64 46V94L34 84Z" fill="#63c46c"/><path d="M50 6A22 22 0 0 1 72 28C72 44 50 66 50 66S28 44 28 28A22 22 0 0 1 50 6Z" fill="#e23c36"/>'+C(50,28,9,'#fff')
I['bandiere']=R(16,6,8,90,K,4)+'<path d="M24 12Q42 4 58 12T92 12V56Q76 64 58 56T24 56Z" fill="#2f9df4"/><path d="M24 26Q42 18 58 26T92 26V42Q76 50 58 42T24 42Z" fill="#ffc52b"/>'
I['canzoni']='<g transform="rotate(42 50 50)">'+R(46,-4,9,52,'#8a5a2b',2)+R(42,-10,17,14,K,3)+'<path d="M50 40C64 40 66 50 63 58C74 64 74 94 50 96C26 94 26 64 37 58C34 50 36 40 50 40Z" fill="#ff8a3d"/>'+C(50,66,9,K)+R(40,82,20,5,K,2)+L('M48 0V82M53 0V82','#fff',1.500)+'</g>'
I['ritmi']='<path d="M12 40V76A38 15 0 0 0 88 76V40Z" fill="#e23c36"/><path d="M60 54V90A38 15 0 0 0 88 76V40Z" fill="#b92420"/><ellipse cx="50" cy="40" rx="38" ry="15" fill="#fff"/>'+L('M14 74L30 54L46 90L62 54L78 84','#ffc52b',4)+L('M92 4L60 36M10 6L40 36','#8a5a2b',6)+C(60,36,5,'#f0b878')+C(40,36,5,'#f0b878')
I['scacchi']='<path d="M30 78C30 62 44 56 42 46L28 54L18 44L34 22L38 8L48 18C70 20 78 44 72 78Z" fill="#39406e"/><path d="M56 21C74 28 78 48 72 78H58C66 54 64 36 56 21Z" fill="#262b50"/>'+C(41,31,4,'#fff')+R(20,80,62,12,K,4)
I['sudoku']=R(8,8,84,84,'#fff',8)+R(36,36,28,28,'#ffd986')+f'<rect x="8" y="8" width="84" height="84" rx="8" fill="none" stroke="{K}" stroke-width="5"/>'+L('M36 10V90M64 10V90M10 36H90M10 64H90',K,4)+L('M18 18L23 16V29','#e23c36',4)+L('M46 46Q50 42 54 46Q55 50 46 56H55','#1b77cc',4)+L('M73 74H82L77 79Q84 80 81 85Q77 88 73 85','#25913f',4)
I['memoria']='<path d="M46 46H8A42 42 0 0 1 46 8Z" fill="#34b257"/><path d="M54 46H92A42 42 0 0 0 54 8Z" fill="#e23c36"/><path d="M46 54H8A42 42 0 0 0 46 92Z" fill="#ffc52b"/><path d="M54 54H92A42 42 0 0 1 54 92Z" fill="#2f9df4"/>'+C(50,50,15,K)
I['labirinto']=R(6,6,88,88,'#fff',8)+L('M40 12H12V88H88V12H58M12 34H40V56M58 12V38H74V56M26 74H58V56M74 74V88',K,6)+C(49,18,6,'#e23c36')
I['parole']=R(6,26,42,42,'#ffd986',7)+R(52,26,42,42,'#ffd986',7)+R(6,62,42,6,'#e89f0c',3)+R(52,62,42,6,'#e89f0c',3)+L('M18 58L27 36L36 58M21 51H33','#5a3a00',5)+L('M66 36V58H74A6 6 0 0 0 74 47H66H73A5.500 5.500 0 0 0 73 36Z','#5a3a00',5)
sp=[] # name,w,h,svg body or html
def svg(n,w,h,b): sp.append((n,w,h,f'<svg width="{w}" height="{h}" viewBox="0 0 {w} {h}">{b}</svg>'))
def globe(cx,cy,r,a,b): 
    k=r*.70711; return f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="{a}"/><path d="M{cx+k:.2f} {cy-k:.2f}A{r} {r} 0 0 1 {cx-k:.2f} {cy+k:.2f}A{r*1.25:.2f} {r*1.25:.2f} 0 0 0 {cx+k:.2f} {cy-k:.2f}Z" fill="{b}"/>'
for i,n in enumerate(OBJ):
    a,b=PL[n]; s=.68; o=OBJ[n].replace('#f3c4e6','#e3d3ee')
    svg(f'planet{i}',120,120,globe(60,60,58,a,b)+g(0,60-50*s,60-50*s,s,o))
for n,b in I.items(): svg('moon_'+n,120,120,globe(60,60,56,'#f1e8fb','#cdb8e4')+g(0,24,24,.72,b))
svg('ring',136,136,'<circle cx="68" cy="68" r="65" fill="none" stroke="#fff" stroke-width="5"/>')
def pill(n,icon,label,bg,fg,w):
    for f in('','_f'):
        o='box-shadow:0 0 0 3px #35104f,0 0 0 7px #ffd45c;' if f else ''
        sp.append((n+f,w+16,60,f'<div style="position:absolute;left:8px;top:8px;width:{w}px;height:44px;border-radius:22px;background:{bg};color:{fg};{o}display:flex;align-items:center;justify-content:center;gap:9px;font:700 18px Rubik">{icon}{label}</div>'))
N=ns
pill('b_lavori',N['FOLDER'],'I miei lavori','#fff','#35104f',172); pill('b_spegni',N['POWER'],'Spegni','#ff7a8c','#35104f',126); pill('b_home',N['HOME'],'Home','#fff','#35104f',118)
pill('b_si',N['POWER'],'Sì, spegni','#ff7a8c','#35104f',170); pill('b_no','','No, resto qui','#fff','#35104f',170)
pill('b_copia',N['USB'],'Copia sulla chiavetta','#ffd45c','#35104f',256)
PHONE='<svg width="42" height="50" viewBox="0 0 22 26"><rect x="3" y="1" width="16" height="24" rx="3.500" fill="none" stroke="#35104f" stroke-width="2.500"/><circle cx="11" cy="20" r="1.600" fill="#35104f"/></svg>'
def bigcard(n,bg,icon,a='',b=''):
    for f in('','_f'):
        o='box-shadow:0 0 0 3px #260a3a,0 0 0 8px %s;'%('#fff' if bg=='#ffd45c' else '#ffd45c') if f else ''
        sp.append((n+f,384,120,f'<div style="position:absolute;left:8px;top:8px;width:368px;height:104px;border-radius:20px;background:{bg};color:#35104f;{o}"><div style="position:absolute;left:22px;top:27px">{icon}</div><div style="position:absolute;left:92px;top:24px;font:700 20px/1.2 Rubik">{a}</div><div style="position:absolute;left:92px;top:54px;font:500 16px/1.2 Rubik">{b}</div></div>'))
usb=re.sub(r'width="\d+" height="\d+"','width="42" height="50"',N['USB'],count=1).replace('currentColor','#35104f')
bigcard('b_telefono','#ffd45c',PHONE,'Collega un telefono','Per mamma e papà')
bigcard('b_usb','#fff',usb); bigcard('b_usb_on','#ffd45c',usb)
pill('b_rete','','Usa la rete dell’Eee PC','#fff','#35104f',250); pill('b_spegnirete',N['POWER'],'Spegni la rete','#ff7a8c','#35104f',186); pill('b_genitori','','Per mamma e papà','#fff','#35104f',196)
arr=lambda d:f'<svg width="20" height="24" viewBox="0 0 20 24"><path d="{d}" fill="none" stroke="currentColor" stroke-width="4" stroke-linecap="round" stroke-linejoin="round"/></svg>'
pill('b_prima',arr('M14 3L5 12L14 21'),'','#fff','#35104f',44); pill('b_dopo',arr('M6 3L15 12L6 21'),'','#fff','#35104f',44)
svg('battery',34,18,'<rect x="1.500" y="1.500" width="27" height="15" rx="4" fill="none" stroke="#fff" stroke-width="2.500"/><rect x="30" y="6" width="3" height="6" rx="1" fill="#fff"/>')
svg('card',176,180,'<rect width="176" height="180" rx="16" fill="#fff"/>')
svg('card_f',192,196,'<rect x="3" y="3" width="190" height="194" rx="22" fill="none" stroke="#ffd45c" stroke-width="5"/>'.replace('190','186').replace('194','190'))
svg('tick',36,36,'<circle cx="18" cy="18" r="16" fill="#35104f" stroke="#fff" stroke-width="3"/><path d="M10 18l6 6l11-12" stroke="#ffd45c" stroke-width="4" fill="none" stroke-linecap="round" stroke-linejoin="round"/>')
svg('stick',180,84,'<rect x="0" y="2" width="124" height="80" rx="14" fill="#6fd3ff"/><path d="M0 62h124v6a14 14 0 0 1-14 14h-96a14 14 0 0 1-14-14z" fill="#3498cf"/><rect x="124" y="16" width="52" height="52" fill="#e6dcf3"/><rect x="124" y="54" width="52" height="14" fill="#b9a2d6"/><rect x="140" y="26" width="12" height="10" fill="#35104f"/><rect x="140" y="46" width="12" height="10" fill="#35104f"/><circle cx="24" cy="42" r="7" fill="#fff"/>')
svg('dialog',460,230,'<rect x="2" y="2" width="456" height="226" rx="26" fill="#59237c" stroke="#fff" stroke-width="4"/>')
H=['<style>body{margin:0;background:transparent;position:relative}</style>']
x=y=rowh=0; pos=[]
for n,w,h,b in sp:
    if x+w>1500: x=0; y+=rowh+4; rowh=0
    H.append(f'<div style="position:absolute;left:{x}px;top:{y}px;width:{w}px;height:{h}px;overflow:hidden">{b}</div>'); pos.append((n,x,y,w,h)); x+=w+4; rowh=max(rowh,h)
FONT="<style>@font-face{font-family:Rubik;font-weight:700;src:url(file://%s/fonts/Rubik-Bold.ttf)}@font-face{font-family:Rubik;font-weight:500;src:url(file://%s/fonts/Rubik-Medium.ttf)}svg{display:block}</style>"%(os.getcwd(),os.getcwd())
def shot(html,w,h,out):
    open('/tmp/a.html','w').write('<!doctype html><meta charset=utf-8>'+FONT+html)
    subprocess.run(['google-chrome','--headless','--no-sandbox','--disable-gpu','--hide-scrollbars','--allow-file-access-from-files','--default-background-color=00000000',f'--window-size={w},{h}','--virtual-time-budget=3000',f'--screenshot={out}','file:///tmp/a.html'],stderr=subprocess.DEVNULL,check=True)
shot(''.join(H),1500,y+rowh,'/tmp/sheet.png')
for n,x,y,w,h in pos: subprocess.run(['convert','/tmp/sheet.png','-crop',f'{w}x{h}+{x}+{y}','+repage','-define','png:color-type=6',f'{OUT}/{n}.png'],check=True)
import random; random.seed(701)
SK=[(random.randint(6,794),random.randint(66,476),random.choice((1.2,1.2,1.8,2.6))) for _ in range(95)]
def stars(ymax,avoid=()): return ''.join(f'<circle cx="{x}" cy="{y}" r="{r}" fill="#e9d8ff"/>' for x,y,r in SK if y<ymax and not any(a<x<a+w and b<y<b+h for a,b,w,h in avoid))
S='<style>body{margin:0}</style><svg width="800" height="480" viewBox="0 0 800 480"><rect width="800" height="480" fill="#35104f"/>'
D='<path d="M0 300Q220 180 420 300T800 240V480H0Z" fill="#461a66"/><path d="M0 400Q260 300 480 390T800 340V480H0Z" fill="#59237c"/>'
hp=[(20,72,160,164),(214,112,160,164),(408,72,160,164),(602,112,160,164),(117,262,160,164),(505,262,160,164)]
shot(S+D+stars(420,hp)+'</svg>',800,480,OUT+'/bg_home.png')
shot(S+D+'</svg>',800,480,OUT+'/bg_plain.png')
shot(S+stars(410,[(320,235,160,240)])+'</svg>',800,480,OUT+'/bg_sky.png')
for i,n in enumerate(OBJ):
    a,b=PL[n]; o=OBJ[n].replace('#f3c4e6','#e3d3ee')
    if n=='Musica': o=o  # white notes read well on the sky
    shot(f'<style>body{{margin:0;background:transparent}}</style><svg width="800" height="250" viewBox="0 230 800 250"><circle cx="400" cy="610" r="250" fill="{a}"/><path d="M500 381A250 250 0 0 1 650 610A330 330 0 0 0 500 381Z" fill="{b}"/><g fill="{b}" opacity=".55"><ellipse cx="290" cy="446" rx="34" ry="13"/><ellipse cx="478" cy="456" rx="24" ry="9"/><ellipse cx="506" cy="412" rx="14" ry="5"/></g>{g(0,335 if n=="Creare" else 335,248 if n=="Creare" else 246,1.3,o)}</svg>',800,250,f'{OUT}/ground{i}.png')
print(len(os.listdir(OUT)),'pictures')
