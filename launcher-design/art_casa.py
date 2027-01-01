# Draws the icons of the app "Architetto" into ../vm/system/base/art
import subprocess
src=open('casa.py').read(); C={'__name__':'x'}
exec(src,C)
IC,g=C['IC'],C['g']; OUT='../vm/system/base/art'
R=lambda x,y,w,h,c,r=0: f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{c}"/>'
IC['Balcone']=R(30,6,40,52,'#fff',5)+R(36,12,28,46,'#6fd3ff',2)+R(48,12,4,46,'#fff')+''.join(R(12+k*14.5,52,6,30,'#ffd45c') for k in range(6))+R(6,46,88,9,'#ffc52b',4)+R(4,80,92,13,'#b9a2ff',3)
P={'a_'+n.lower():(28,28,f'<svg width="28" height="28" viewBox="0 0 100 100">{IC[n]}</svg>') for n in 'Stanza Muro Porta Finestra Mobili Giardino Pavimento Colore Tetto Sposta Gomma Balcone'.split()}
P['a_gira']=(48,48,'<svg width="48" height="48" viewBox="516 334 48 48"><circle cx="540" cy="358" r="23.5" fill="#fff"/><path d="M550 350A12 12 0 1 0 552 362M552 342V352H542" fill="none" stroke="#35104f" stroke-width="4" stroke-linecap="round" stroke-linejoin="round"/></svg>')
ARC='<path d="M9.500 10.500A11.500 11.500 0 1 1 6.500 20M9 3.500V11H16.500" fill="none" stroke="#35104f" stroke-width="4.500" stroke-linecap="round" stroke-linejoin="round"/>'
P['a_sinistra']=(36,36,f'<svg width="36" height="36" viewBox="0 0 36 36">{ARC}</svg>'); P['a_destra']=(36,36,f'<svg width="36" height="36" viewBox="0 0 36 36"><g transform="matrix(-1 0 0 1 36 0)">{ARC}</g></svg>')
h='<!doctype html><style>body{margin:0;background:transparent}svg{display:block}</style>'
for k,(n,(w,q,b)) in enumerate(P.items()): h+=f'<div style="position:absolute;left:{k*60}px;top:0;width:{w}px;height:{q}px;overflow:hidden">{b}</div>'
open('/tmp/a.html','w').write(h)
subprocess.run(['google-chrome','--headless','--no-sandbox','--disable-gpu','--hide-scrollbars','--default-background-color=00000000','--window-size=1000,60','--screenshot=/tmp/sheet.png','file:///tmp/a.html'],stderr=subprocess.DEVNULL,check=True)
for k,(n,(w,q,b)) in enumerate(P.items()): subprocess.run(['convert','/tmp/sheet.png','-crop',f'{w}x{q}+{k*60}+0','+repage','-strip','-define','png:color-type=6',f'{OUT}/{n}.png'],check=True)
print(len(P),'pictures')
