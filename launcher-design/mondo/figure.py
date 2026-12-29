# Draws the flags, icons and the planet picture of "Mondo" with Chrome. Usage: python3 figure.py FLAGS OUT     FLAGS = flags/4x3 of the npm package flag-icons (MIT licence)
import re,subprocess,sys,os,base64
from PIL import Image
F,OUT=sys.argv[1:3]
co=[(m[1],) for m in re.finditer(r'^ \{"([A-Z]{3})"',open(f'{OUT}/mondo_dati.h',encoding='utf8').read(),re.M)];assert len(co)==197
ISO=dict(l.split('=') for l in open(os.path.dirname(os.path.abspath(__file__))+'/iso.txt').read().split())
def shot(html,w,h,name):
    open(f'/tmp/{name}.html','w').write('<!doctype html><meta charset=utf-8><style>body{margin:0;background:transparent}img,svg{display:block;position:absolute}</style>'+html)
    subprocess.run(['google-chrome','--headless','--no-sandbox','--disable-gpu','--hide-scrollbars','--default-background-color=00000000',f'--window-size={w},{h}',f'--screenshot=/tmp/{name}.png',f'file:///tmp/{name}.html'],stderr=subprocess.DEVNULL,check=True)
    return Image.open(f'/tmp/{name}.png').convert('RGBA')
h=''
for i,(c,) in enumerate(co):
    d=base64.b64encode(open(f'{F}/{ISO[c].lower()}.svg','rb').read()).decode()
    h+=f'<img src="data:image/svg+xml;base64,{d}" style="left:{i%14*72}px;top:{i//14*54}px;width:72px;height:54px;border-radius:7px">'
shot(h,1008,810,'mflags').quantize(256,method=Image.FASTOCTREE).save(f'{OUT}/mondo_bandiere.png',optimize=True)
K='#35104f';STAR='M50 6L63 36L95 39L71 60L78 92L50 75L22 92L29 60L5 39L37 36Z';PIN='M50 6A24 24 0 0 1 74 30C74 48 50 72 50 72S26 48 26 30A24 24 0 0 1 50 6Z'
P=lambda d,c,e='':f'<path d="{d}" fill="{c}" {e}/>'
L=lambda d,c,w,e='':f'<path d="{d}" fill="none" stroke="{c}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round" {e}/>'
C=lambda x,y,r,c,e='':f'<circle cx="{x}" cy="{y}" r="{r}" fill="{c}" {e}/>'
land=P('M22 26Q38 14 48 22Q50 32 40 36Q42 46 30 48Q18 42 22 26Z','#4cc06a')+P('M36 54Q50 52 54 62Q50 78 42 86Q34 72 36 54Z','#4cc06a')+P('M60 20Q80 22 88 40Q84 48 74 44Q70 52 78 60Q74 76 66 72Q62 60 58 52Q50 44 58 36Z','#8fdc8f')
globe=C(50,50,44,'#2f9df4')+land+P('M81 19A44 44 0 0 1 19 81A52 52 0 0 0 81 19Z','#1b77cc','opacity=".55"')
I={'g0':globe+'<g transform="translate(26 -4) scale(.72)">'+P(PIN,'#e23c36')+C(50,30,9,'#fff')+'</g>',
 'g1':L('M36 26V16Q36 10 42 10H58Q64 10 64 16V26','#c9d2e6',7)+'<rect x="8" y="26" width="84" height="62" rx="12" fill="#ff8a3d"/>'+P('M80 26A12 12 0 0 1 92 38V76A12 12 0 0 1 80 88H60Q82 70 80 26Z','#d9641a')+L('M24 70Q34 44 50 58T76 42','#fff',5,'stroke-dasharray="1 10"')+C(24,70,6,K)+C(76,42,7,'#ffd45c'),
 'g2':C(42,42,30,'#fff')+C(42,42,30,'#2f9df4','opacity=".35"')+'<g transform="translate(15 15) scale(.54)">'+land+'</g>'+C(42,42,31,'none',f'stroke="#ffc52b" stroke-width="9"')+L('M67 67L86 86','#d9641a',14),
 'stella1':P(STAR,'#ffc52b')+P('M50 6L63 36L95 39L71 60L78 92L50 75Z','#e89f0c'),'stella0':P(STAR,'#4a1a6b')}
h='';x=0;pos=[]
for n,b in I.items(): h+=f'<svg style="left:{x}px;top:0" width="72" height="72" viewBox="0 0 100 100">{b}</svg>';pos.append((n,x,72));x+=76
r=56;q=r*.70711;moon=f'<circle cx="60" cy="60" r="56" fill="#f1e8fb"/><path d="M{60+q:.2f} {60-q:.2f}A{r} {r} 0 0 1 {60-q:.2f} {60+q:.2f}A{r*1.25:.2f} {r*1.25:.2f} 0 0 0 {60+q:.2f} {60-q:.2f}Z" fill="#cdb8e4"/><g transform="translate(20 20) scale(.8)">{globe}</g>'
h+=f'<svg style="left:{x}px;top:0" width="120" height="120" viewBox="0 0 120 120">{moon}</svg>';pos.append(('moon',x,120));x+=120
im=shot(h,x,120,'micons')
for n,a,w in pos: im.crop((a,0,a+w,w)).save(f'{OUT}/mondo_{n}.png',optimize=True)
