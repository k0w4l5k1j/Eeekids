# Draws the pictures of the app "Sistema solare" into ../vm/system/base/art (all named sistema_*). Everything is drawn here, nothing is taken from elsewhere.
import os,subprocess,random,math
from PIL import Image
OUT='../vm/system/base/art'; K='#35104f'
R=lambda x,y,w,h,c,r=0:f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{c}"/>'
P=lambda d,c,t='':f'<path d="{d}" fill="{c}" {t}/>'
L=lambda d,c,w,t='':f'<path d="{d}" fill="none" stroke="{c}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round" {t}/>'
C=lambda x,y,r,c,t='':f'<circle cx="{x}" cy="{y}" r="{r}" fill="{c}" {t}/>'
E=lambda x,y,a,b,c,t='':f'<ellipse cx="{x}" cy="{y}" rx="{a}" ry="{b}" fill="{c}" {t}/>'
NAMES=['sole','mercurio','venere','terra','marte','giove','saturno','urano','nettuno']
# each planet is drawn on a globe of radius 100 around 0,0; the shadow comes on top
def crater(x,y,r,a,b): return C(x,y,r,a)+P(f'M{x-r} {y}A{r} {r} 0 0 1 {x+r} {y}A{r} {r*.72:.1f} 0 0 0 {x-r} {y}Z',b)
def band(y,h,c,w=6): return P(f'M-110 {y}Q-55 {y-w} 0 {y}T110 {y}V{y+h}Q55 {y+h+w} 0 {y+h}T-110 {y+h}Z',c)
BODY={
'sole':('#ffc52b',E(-20,-20,70,70,'#ffd85e')+E(-28,-28,44,44,'#ffe58c')+''.join(E(x,y,a,b,'#ff9d2e') for x,y,a,b in((48,30,14,8),(62,42,6,4),(-10,62,11,6),(38,-52,8,5)))),
'mercurio':('#b9a99a',crater(-38,-30,24,'#9c8b7c','#80705f')+crater(30,-52,15,'#9c8b7c','#80705f')+crater(22,14,30,'#9c8b7c','#80705f')+crater(-46,40,17,'#9c8b7c','#80705f')+crater(-4,66,11,'#9c8b7c','#80705f')+crater(72,-14,10,'#9c8b7c','#80705f')+crater(-78,2,9,'#9c8b7c','#80705f')),
'venere':('#f0b95a',band(-66,18,'#f8d58c',10)+band(-22,14,'#e09a3a',14)+band(10,22,'#f8d58c',12)+band(56,14,'#e09a3a',10)),
'terra':('#2f86e8',P('M-70 -62C-40 -96 6 -92 2 -66C-2 -46 -26 -44 -30 -24C-32 -10 -52 -12 -62 -26C-74 -34 -84 -46 -70 -62Z','#4cc05c')+P('M-34 -2C-14 -10 8 4 10 20C10 42 -12 52 -18 76C-24 84 -34 70 -34 52C-38 34 -52 14 -34 -2Z','#4cc05c')+P('M36 -58C56 -74 92 -50 96 -20C98 4 82 -4 76 12C74 40 58 56 48 44C42 32 48 18 38 6C22 -2 22 -46 36 -58Z','#4cc05c')+E(0,-97,46,14,'#fff')+E(0,98,52,13,'#fff')+L('M-88 6Q-70 -4 -54 4M20 -20Q40 -32 62 -22M-6 58Q16 48 36 60','#eaf4ff',9)),
'marte':('#d9623a',P('M-86 -10C-60 -34 -30 -12 -4 -22C30 -36 60 -20 84 -30L70 10C40 0 20 18 -14 10C-44 4 -66 18 -86 -10Z','#b5482f')+P('M-40 46C-16 34 26 40 44 56C20 74 -24 72 -40 46Z','#b5482f')+E(0,-96,36,12,'#fff')+crater(-44,-50,17,'#b5482f','#8a3020')+crater(52,34,11,'#b5482f','#8a3020')+C(-44,-50,5,'#8a3020')),
'giove':('#f1d3a6',band(-74,16,'#d8a06a')+band(-40,24,'#c47a48')+band(2,12,'#e3b47c')+band(24,24,'#c47a48')+band(66,16,'#d8a06a')+E(34,38,27,15,'#fff0d8')+E(34,38,21,11,'#d9432f')+E(34,38,11,5,'#ef6b50')),
'saturno':('#f2cf86',band(-62,14,'#dcae5e')+band(-28,12,'#e6be72')+band(8,16,'#dcae5e')+band(48,14,'#e6be72')),
'urano':('#8fe0e4',band(-50,16,'#a9ecee',4)+band(20,18,'#78cfd6',4)),
'nettuno':('#4a7ae8',band(-58,14,'#6d98f5',10)+band(28,16,'#3a63cc',10)+E(-26,-8,24,13,'#3355b8')+L('M-52 14Q-28 24 -4 14M22 -34Q44 -42 66 -34M10 62Q30 54 48 62','#dfe8ff',6)),
}
def planet(n,shade=True):
    a,b=BODY[n]
    s=f'<clipPath id="c{n}"><circle r="100"/></clipPath><g clip-path="url(#c{n})">{C(0,0,100,a)}'
    s+=(f'<g transform="rotate({ {"giove":-6,"saturno":-14,"urano":80,"nettuno":-14}.get(n,0)})">{b}</g>')
    if shade and n!='sole': s+=P('M70.7 -70.7L110 -110V110H-110L-70.7 70.7A125 125 0 0 0 70.7 -70.7Z',K,'opacity=".38"')
    s+='</g>'
    if n=='sole': s=''.join(P('M-15 -106L0 -134L15 -106Z','#ff9d2e',f'transform="rotate({i*30})"') for i in range(12))+C(0,0,106,'#ff9d2e')+s
    def ring(half,rx,ry,c,w,rot): return f'<g transform="rotate({rot})"><path d="M-{rx} 0A{rx} {ry} 0 0 {1 if half else 0} {rx} 0" fill="none" stroke="{c}" stroke-width="{w}"/></g>'
    if n=='saturno':
        q=lambda h:ring(h,142,36,'#c99b5a',14,-14)+ring(h,164,42,'#ecd6ae',18,-14)+ring(h,186,48,'#a98458',8,-14)
        s=q(1)+s+q(0)
    if n=='urano':
        q=lambda h:ring(h,146,30,'#d6f4f6',4,76)
        s=q(1)+s+q(0)
    return s
# how far a picture reaches from the centre, for a globe of radius 1
REACH={'sole':1.36,'saturno':1.96,'urano':1.5}
MAPR=dict(sole=22,mercurio=8,venere=12,terra=13,marte=10,giove=27,saturno=19,urano=16,nettuno=16)
def ship(flame):
    s=(P(f'M34 84L60 84L47 {118+flame}Z','#ff7a3d')+P(f'M40 84L54 84L47 {102+flame/2}Z','#ffd45c')) if flame is not None else ''
    return s+P('M24 44L0 84H30Z','#e23c36')+P('M70 44L94 84H64Z','#b92420')+P('M47 0C70 22 72 58 64 88H30C22 58 24 22 47 0Z','#eef0fa')+P('M47 0C70 22 72 58 64 88H50C62 56 60 24 47 0Z','#c3cbe2')+P('M47 0C54 7 59 14 62 22H32C35 14 40 7 47 0Z','#e23c36')+C(47,44,13,K)+C(47,44,9,'#6fd3ff')
STAR='M50 6L63 36L95 39L71 60L78 92L50 75L22 92L29 60L5 39L37 36Z'
def comet(): return L('M36 24L12 8M34 30L6 26M40 18L26 2','#6fd3ff',5)+C(44,28,13,'#dff4ff')+C(47,31,9,'#a9d8f0')
# orbits: centre 400,270
CX,CY=400,272
ORB=[(0,0),(60,33),(98,54),(138,76),(178,96),(232,122),(290,148),(338,170),(380,188)]
EXTRA=dict(vialattea=(48,106),halley=(748,104),plutone=(770,392))
random.seed(41)
STARS=''.join(C(random.randint(6,794),random.randint(68,474),random.choice((1.2,1.2,1.8,2.4)),'#e9d8ff') for _ in range(80))
def orbits(): return ''.join(f'<ellipse cx="{CX}" cy="{CY}" rx="{a}" ry="{b}" fill="none" stroke="#7d4fa3" stroke-width="1.6"/>' for a,b in ORB[1:])
def belt():
    r=random.Random(5); s=''
    for i in range(150):
        t=r.random()*2*math.pi; q=r.uniform(-7,7); s+=C(round(CX+(204+q)*math.cos(t),1),round(CY+(109+q*.55)*math.sin(t),1),r.choice((1,1.4,2)),'#a58a78')
    return s
def sheet():
    sp=[]
    def svg(n,w,h,b): sp.append((n,w,h,f'<svg width="{w}" height="{h}" viewBox="0 0 {w} {h}">{b}</svg>'))
    def globe(name,n,r,extra=0):
        q=math.ceil(r*REACH.get(n,1.0))+1+extra; svg(name,2*q,2*q,f'<g transform="translate({q} {q}) scale({r/100})">{planet(n)}</g>')
    for i,n in enumerate(NAMES): globe(f'm{i}',n,MAPR[n])

    for i,n in enumerate(NAMES): globe(f'c{i}',n,{'saturno':18,'sole':25,'urano':24}.get(n,32))
    for f in range(3):
        for i in range(24):
            svg(f'nave{f}_{i:02d}',56,56,f'<g transform="translate(28 28) rotate({i*15}) scale(.4) translate(-47 -52)">{ship([None,0,14][f])}</g>')
    svg('cometa',60,44,comet())
    svg('scia',14,14,C(7,7,6,'#6fd3ff'))
    svg('stella1',72,72,f'<g transform="scale(.72)">{P(STAR,"#ffc52b")}{P("M50 6L63 36L95 39L71 60L78 92L50 75Z","#e89f0c")}</g>'); svg('stella0',72,72,f'<g transform="scale(.72)">{P(STAR,"#4a1a6b")}</g>')
    g=lambda n,x,y,s:f'<g transform="translate({x} {y}) scale({s})">{planet(n)}</g>'
    svg('g_missione',84,84,g('giove',56,56,.24)+f'<g transform="translate(26 30) rotate(120) scale(.5) translate(-47 -52)">{ship(4)}</g>'+L('M50 12Q70 10 74 26','#ffd45c',4,'stroke-dasharray="1 8"'))
    svg('g_quiz',84,84,C(42,42,38,'#ffc52b')+P('M68.900 15.100A38 38 0 0 1 15.100 68.900A48 48 0 0 0 68.900 15.100Z','#e89f0c')+L('M29 32Q30 19 43 19T56 32Q56 40 43 46V51',K,8)+C(43,64,5,K))
    svg('g_ordine',84,84,g('mercurio',13,46,.09)+g('terra',35,44,.14)+g('giove',64,40,.19)+L('M8 72H74M66 64L75 72L66 80','#ffd45c',5))
    q=56*.70711
    svg('moon',120,120,C(60,60,56,'#f1e8fb')+P(f'M{60+q:.2f} {60-q:.2f}A56 56 0 0 1 {60-q:.2f} {60+q:.2f}A70 70 0 0 0 {60+q:.2f} {60-q:.2f}Z','#cdb8e4')
        +'<ellipse cx="60" cy="60" rx="40" ry="24" fill="none" stroke="#8b5cf0" stroke-width="3.500"/>'+g('sole',60,60,.13)+g('terra',28,46,.1)+g('giove',92,74,.14)+g('marte',50,83,.07))
    return sp
def render(html,w,h,out,bg='00000000'):
    open('/tmp/sis.html','w').write('<!doctype html><meta charset=utf-8><style>@font-face{font-family:Rubik;font-weight:700;src:url(file://%s/fonts/Rubik-Bold.ttf)}@font-face{font-family:Rubik;font-weight:500;src:url(file://%s/fonts/Rubik-Medium.ttf)}svg{display:block}body{margin:0;background:transparent}</style>'%(os.getcwd(),os.getcwd())+html)
    subprocess.run(['google-chrome','--headless','--no-sandbox','--disable-gpu','--hide-scrollbars','--allow-file-access-from-files',f'--default-background-color={bg}',f'--window-size={w},{h}','--virtual-time-budget=3000',f'--screenshot={out}','file:///tmp/sis.html'],stderr=subprocess.DEVNULL,check=True)
def main():
    x=y=rowh=0; pos=[]; H=''
    for n,w,h,b in sheet():
        if x+w>1500: x=0; y+=rowh+4; rowh=0
        H+=f'<div style="position:absolute;left:{x}px;top:{y}px;width:{w}px;height:{h}px;overflow:hidden">{b}</div>'; pos.append((n,x,y,w,h)); x+=w+4; rowh=max(rowh,h)
    render(H,1500,y+rowh,'/tmp/sis.png'); im=Image.open('/tmp/sis.png').convert('RGBA')
    for n,x,y,w,h in pos: im.crop((x,y,x+w,y+h)).save(f'{OUT}/sistema_{n}.png',optimize=True)
    # the 72 ship pictures become one
    s=Image.new('RGBA',(56*24,56*3))
    for f in range(3):
        for i in range(24): p=f'{OUT}/sistema_nave{f}_{i:02d}.png'; s.paste(Image.open(p),(56*i,56*f)); os.remove(p)
    s.save(f'{OUT}/sistema_nave.png',optimize=True)
    render(f'<svg width="800" height="480">{R(0,0,800,480,K)}{STARS}{orbits()}{belt()}</svg>',800,480,'/tmp/sis_bg.png'); Image.open('/tmp/sis_bg.png').convert('RGB').save(f'{OUT}/sistema_mappa.png',optimize=True)
    print(len(pos)-71+1,'pictures')
if __name__=='__main__': main()
