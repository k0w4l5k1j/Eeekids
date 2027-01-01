# Draws the pictures of the app "Scacchi" into ../vm/system/base/art (all named scacchi_*). Every shape is drawn here from scratch.
import os,subprocess
from PIL import Image
OUT=os.environ.get('OUT','../vm/system/base/art'); K='#35104f'
R=lambda x,y,w,h,c,r=0:f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{c}"/>'
P=lambda d,c,t='':f'<path d="{d}" fill="{c}" {t}/>'
L=lambda d,c,w:f'<path d="{d}" fill="none" stroke="{c}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round"/>'
C=lambda x,y,r,c,t='':f'<circle cx="{x}" cy="{y}" r="{r}" fill="{c}" {t}/>'
E=lambda x,y,a,b,c,t='':f'<ellipse cx="{x}" cy="{y}" rx="{a}" ry="{b}" fill="{c}" {t}/>'
circ=lambda x,y,r:f'M{x-r} {y}A{r} {r} 0 1 1 {x+r} {y}A{r} {r} 0 1 1 {x-r} {y}Z'
base=lambda x,w:f'M{x+5} 80H{x+w-5}A5 5 0 0 1 {x+w} 85V89A5 5 0 0 1 {x+w-5} 94H{x+5}A5 5 0 0 1 {x} 89V85A5 5 0 0 1 {x+5} 80Z'
# the outline of each piece in a 100x100 square: p pawn, n knight, b bishop, r rook, q queen, k king
SHAPE={
 'p':[base(24,52),'M38 50H62Q60 66 70 80H30Q40 66 38 50Z',circ(50,36,17)],
 'r':[base(20,60),'M33 42H67L71 80H29Z','M24 14H37V24H44V14H56V24H63V14H76V38L70 46H30L24 38Z'],
 'n':[base(20,60),'M28 80C28 64 44 58 43 47L29 56L17 45L33 22L37 6L49 17C72 19 81 46 73 80Z'],
 'b':[base(22,56),'M36 58H64L70 80H30Z','M50 14C70 28 74 46 63 60H37C26 46 30 28 50 14Z',circ(50,12,7)],
 'q':[base(20,60),'M30 62H70L74 80H26Z','M14 26L30 40L36 16L50 36L64 16L70 40L86 26L72 64H28Z',circ(14,24,6),circ(36,14,6),circ(64,14,6),circ(86,24,6)],
 'k':[base(20,60),'M30 64H70L74 80H26Z','M50 40C58 24 84 26 84 44C84 54 76 60 72 66H28C24 60 16 54 16 44C16 26 42 24 50 40Z','M45 5H55V12H63V21H55V36H45V21H37V12H45Z'],
}
DETAIL={'p':'','r':'M36 58H64','n':'','b':'M52 28L43 42','q':'M32 72H68','k':'M32 74H68'}
EYES={'p':(43,57,37),'r':(41,59,56),'n':(40,None,33),'b':(43,57,44),'q':(41,59,51),'k':(40,60,53)}
N_=[0]
def piece(k,a,b,line,face=0,w=5):       # a light side, b dark side, line = outline
    N_[0]+=1; i=f'c{N_[0]}'; d=' '.join(SHAPE[k])
    s=''.join(P(q,line,f'stroke="{line}" stroke-width="{2*w}" stroke-linejoin="round"') for q in SHAPE[k])
    s+=''.join(P(q,a) for q in SHAPE[k])
    s+=f'<clipPath id="{i}"><path d="M56 0H100V100H48Q64 60 56 0Z"/></clipPath><g clip-path="url(#{i})">'+''.join(P(q,b) for q in SHAPE[k])+'</g>'
    if DETAIL[k]: s+=L(DETAIL[k],line,4)
    if face:
        l,r,y=EYES[k]
        for x in (l,r):
            if x: s+=C(x,y,6.5,'#fff')+C(x+1.5,y+1,3.4,K)
        if r: s+=L(f'M{l+3} {y+11}Q50 {y+16} {r-3} {y+11}',K,3)
    elif k=='n': s+=C(41,32,4.5,line)
    return s
WHITE=('#ffffff','#d3c0ea',K); BLACK=('#54207e','#3a1259','#ffffff')
SUN=('#ffd45c','#f0a92a',K); BLUE=('#3fa7f5','#1f78cc',K)
# the four opponents: 100x100
def robot(i,mood=0):
    a,b=(('#6fd38b','#38a85a'),('#5cc3ff','#2a86d0'),('#ffb04a','#e07a18'),('#ff7a8c','#cf3d58'))[i]
    s=''
    if i==0: s+=L('M50 24V10',K,5)+C(50,9,7,'#ffd45c')+R(16,24,68,56,a,26)+P('M58 24A26 26 0 0 1 84 50V54A26 26 0 0 1 58 80H50Q72 60 58 24Z',b)+R(30,82,40,12,b,6)
    if i==1: s+=L('M30 26L22 10M70 26L78 10',K,5)+C(22,9,6,'#ffd45c')+C(78,9,6,'#ffd45c')+R(14,24,72,54,a,14)+P('M62 24H72A14 14 0 0 1 86 38V64A14 14 0 0 1 72 78H54Q70 56 62 24Z',b)+R(6,42,8,20,b,4)+R(86,42,8,20,b,4)+R(28,80,44,14,b,6)
    if i==2: s+=P('M50 4L62 24H38Z','#ffd45c')+P('M24 22H76L88 50L76 80H24L12 50Z',a,f'stroke="{a}" stroke-width="6" stroke-linejoin="round"')+P('M62 20H76L89 50L77 82H56Q74 54 62 20Z',b)+R(26,84,48,11,b,5)
    if i==3: s+=P('M20 26L16 4L36 18L50 2L64 18L84 4L80 26Z','#ffd45c')+R(16,24,68,58,a,18)+P('M60 24H66A18 18 0 0 1 84 42V64A18 18 0 0 1 66 82H52Q70 58 60 24Z',b)+R(24,84,52,11,b,5)
    s+=R(24,36,52,32,K,14)
    if mood==0: s+=E(39,50,5.5,7,'#fff')+E(61,50,5.5,7,'#fff')+L('M44 61Q50 65 56 61','#fff',3)
    if mood==1: s+=E(39,46,5.5,6,'#fff')+E(61,46,5.5,6,'#fff')+''.join(C(x,60,3,'#ffd45c') for x in(40,50,60))     # thinking
    if mood==2: s+=L('M33 52Q39 43 45 52M55 52Q61 43 67 52','#fff',4)+L('M43 59Q50 66 57 59','#fff',3)               # happy
    if mood==3: s+=E(39,49,5,6,'#fff')+E(61,49,5,6,'#fff')+L('M44 63Q50 58 56 63','#fff',3)                           # sad
    return s
BULB='<svg width="20" height="24" viewBox="0 0 20 24"><path d="M10 2A7 7 0 0 1 14 15V17H6V15A7 7 0 0 1 10 2Z" fill="#35104f"/><path d="M7 21H13" stroke="#35104f" stroke-width="3" stroke-linecap="round"/></svg>'
BACK='<svg width="24" height="22" viewBox="0 0 24 22"><path d="M8 3L3 8L8 13M3 8H15A5.500 5.500 0 0 1 15 19H9" fill="none" stroke="#35104f" stroke-width="3.400" stroke-linecap="round" stroke-linejoin="round"/></svg>'
PLAY='<svg width="20" height="22" viewBox="0 0 20 22"><path d="M3 2L18 11L3 20Z" fill="#35104f" stroke="#35104f" stroke-width="3" stroke-linejoin="round"/></svg>'
AGAIN='<svg width="24" height="24" viewBox="0 0 24 24"><path d="M19 7A9 9 0 1 0 21 13M20 2V8H14" fill="none" stroke="#35104f" stroke-width="3.400" stroke-linecap="round" stroke-linejoin="round"/></svg>'
STAR=lambda f,c,k:f'<svg width="{k}" height="{k}" viewBox="0 0 30 30"><path d="M15 4L18.400 11.200L26 12.200L20.400 17.600L21.800 25.200L15 21.500L8.200 25.200L9.600 17.600L4 12.200L11.600 11.200Z" fill="{f}" stroke="{c}" stroke-width="2.600" stroke-linejoin="round"/></svg>'
# ---- save
if __name__=='__main__':
    sp=[]
    def svg(n,w,h,b): sp.append((n,w,h,f'<svg width="{w}" height="{h}" viewBox="0 0 {w} {h}">{b}</svg>'))
    G=lambda x,y,k,s:f'<g transform="translate({x} {y}) scale({k})">{s}</g>'
    for q in 'pnbrqk':
        for c,col in (('w',WHITE),('b',BLACK)):
            svg(f'{c}{q}',50,50,G(3,2,.44,piece(q,*col))); svg(f'{c}{q}_s',30,30,G(0,0,.3,piece(q,*col,w=6)))
    for i in range(4):
        for m in range(4): svg(f'robot{i}_{m}',88,88,G(0,0,.88,robot(i,m)))
    svg('due',88,88,G(-6,12,.62,piece('k',*WHITE))+G(30,12,.62,piece('k',*BLACK)))
    svg('carta',136,150,R(0,0,136,150,'#59237c',18)); svg('carta_h',136,150,R(0,0,136,150,'#7d4fa3',18))
    svg('carta_on',136,150,R(0,0,136,150,'#ffd45c',18)+R(5,5,126,140,'#7d4fa3',14))
    for n,c in (('','#59237c'),('_h','#7d4fa3'),('_on','#ffd45c')): svg('colore'+n,200,60,R(0,0,200,60,c,18))
    svg('pannello',346,400,R(0,0,346,400,'#59237c',22)+P('M138 12H318A16 16 0 0 1 334 28V104A16 16 0 0 1 318 120H138A16 16 0 0 1 122 104V78L108 66L122 58V28A16 16 0 0 1 138 12Z','#fff')+R(16,216,314,104,K,16))
    svg('punto',20,20,C(10,10,9,'#2f9e57')); svg('presa',50,50,'<circle cx="25" cy="25" r="21" fill="none" stroke="#2f9e57" stroke-width="5"/>')
    svg('cursore',50,50,'<rect x="2.500" y="2.500" width="45" height="45" rx="4" fill="none" stroke="#2f7df4" stroke-width="5"/>')
    svg('cornice',412,412,R(0,0,412,412,'#260a3a',12))
    svg('moon',120,120,C(60,60,56,'#f1e8fb')+P('M99.6 20.4A56 56 0 0 1 20.4 99.6A70 70 0 0 0 99.6 20.4Z','#cdb8e4')+G(18,16,.72,piece('n',*BLACK).replace('#ffffff','#f1e8fb'))+G(52,42,.5,piece('p',*SUN)))
    def pill(n,icon,label,bg,w):
        for f in('','_f'):
            o='box-shadow:0 0 0 3px #35104f,0 0 0 7px %s;'%('#fff' if bg=='#ffd45c' else '#ffd45c') if f else ''
            sp.append((n+f,w+16,60,f'<div style="position:absolute;left:8px;top:8px;width:{w}px;height:44px;border-radius:22px;background:{bg};color:{K};{o}display:flex;align-items:center;justify-content:center;gap:9px;font:700 18px Rubik">{icon}{label}</div>'))
    pill('b_nuova','','Nuova partita','#fff',150); pill('b_aiuto',BULB,'Aiuto','#ffd45c',150); pill('b_annulla',BACK,'Annulla','#fff',150)
    pill('b_gioca',PLAY,'Gioca','#ffd45c',170); pill('b_continua',PLAY,'Continua','#ffd45c',170); pill('b_ancora',AGAIN,'Ancora','#ffd45c',150)
    # the problems
    pill('b_problemi',STAR('#35104f','#35104f',20),'Problemi','#ffd45c',170); pill('b_prossimo',PLAY,'Prossimo','#fff',150)
    svg('stella_0',30,30,STAR('none','#ffd45c',30)); svg('stella_1',30,30,STAR('#ffd45c','#ffd45c',30))
    for n,b in (('','#59237c'),('_h','#7d4fa3')): svg('casella'+n,82,47,R(0,0,82,47,'#7d4fa3',12)+R(2,2,78,43,b,10))
    svg('casella_on',82,47,R(0,0,82,47,'#ffd45c',12)+R(4,4,74,39,'#7d4fa3',9))
    H=['<style>@font-face{font-family:Rubik;font-weight:700;src:url(file://%s/fonts/Rubik-Bold.ttf)}svg{display:block}body{margin:0;background:transparent}</style>'%os.getcwd()]
    x=y=rowh=0; pos=[]
    for n,w,h,b in sp:
        if x+w>1500: x=0; y+=rowh+4; rowh=0
        H.append(f'<div style="position:absolute;left:{x}px;top:{y}px;width:{w}px;height:{h}px;overflow:hidden">{b}</div>'); pos.append((n,x,y,w,h)); x+=w+4; rowh=max(rowh,h)
    open('/tmp/scacchi.html','w').write('<!doctype html><meta charset=utf-8>'+''.join(H))
    subprocess.run(['google-chrome','--headless','--no-sandbox','--disable-gpu','--hide-scrollbars','--allow-file-access-from-files','--default-background-color=00000000',f'--window-size=1500,{y+rowh}','--virtual-time-budget=3000','--screenshot=/tmp/scacchi.png','file:///tmp/scacchi.html'],stderr=subprocess.DEVNULL,check=True)
    im=Image.open('/tmp/scacchi.png').convert('RGBA')
    for n,x,y,w,h in pos: im.crop((x,y,x+w,y+h)).save(f'{OUT}/scacchi_{n}.png',optimize=True)
    print(len(pos),'pictures')
