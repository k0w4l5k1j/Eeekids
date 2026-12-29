# Draws the pictures of the app "Disegno" (and the shared buttons of the apps) into ../vm/base/art
import os,subprocess
src=open('gen.py').read(); N={}
exec(src[:src.index("out={'Main'")],N)
g,APP=N['g'],N['APP']; OUT='../vm/base/art'
R=lambda x,y,w,h,c,r=0:f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{c}"/>'
P=lambda d,c:f'<path d="{d}" fill="{c}"/>'
L=lambda d,c,w:f'<path d="{d}" fill="none" stroke="{c}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round"/>'
C=lambda x,y,r,c:f'<circle cx="{x}" cy="{y}" r="{r}" fill="{c}"/>'
E=lambda x,y,a,b,c,t='':f'<ellipse cx="{x}" cy="{y}" rx="{a}" ry="{b}" fill="{c}" {t}/>'
K='#35104f'
STAR='M50 6L63 36L95 39L71 60L78 92L50 75L22 92L29 60L5 39L37 36Z'
HEART='M50 90C10 62 4 42 8 28C14 8 40 8 50 28C60 8 86 8 92 28C96 42 90 62 50 90Z'
T={ # tools, 100x100 box
'pennello':'<g transform="rotate(38 50 50)">'+R(42,-4,16,48,'#e23c36',8)+R(51,-4,7,48,'#b92420',4)+R(38,42,24,14,'#c9d2e6',3)+P('M38 56H62C66 74 56 84 50 102C44 84 34 74 38 56Z','#8a5a2b')+'</g>',
'pastello':'<g transform="rotate(38 50 50)">'+P('M42 72L58 72L53 98H47Z','#2f9df4')+R(36,4,28,70,'#6fd3ff',5)+R(54,4,10,70,'#2f9df4',5)+R(36,20,28,8,K)+R(36,52,28,8,K)+'</g>',
'arcobaleno':L('M10 82A40 40 0 0 1 90 82','#e23c36',12)+L('M22 82A28 28 0 0 1 78 82','#ffc52b',12)+L('M34 82A16 16 0 0 1 66 82','#2f9df4',12),
'spray':R(32,38,38,56,'#34b257',8)+R(58,38,12,56,'#25913f',8)+P('M36 38C36 26 66 26 66 38Z','#c9d2e6')+R(44,16,14,14,'#fff',3)+C(28,20,4,'#ffc52b')+C(16,10,4,'#ffc52b')+C(16,30,4,'#ffc52b')+C(6,20,3.5,'#ffc52b'),
'gomma':'<g transform="rotate(-32 50 50)">'+R(8,32,84,38,'#ff8fa8',8)+R(44,32,48,38,'#fff',8)+R(44,32,14,38,'#fff')+R(8,58,84,12,'rgba(53,16,79,.22)',6)+'</g>',
'secchiello':'<g transform="rotate(-24 46 54)">'+L('M24 40A24 24 0 0 1 70 40','#c9d2e6',6)+P('M16 40H78L70 90H24Z','#6fd3ff')+P('M62 40H78L70 90H58Z','#3498cf')+E(47,40,31,9,'#e23c36')+'</g>'+P('M86 50C96 66 96 78 86 78S76 66 86 50Z','#e23c36'),
'linea':L('M16 84L84 16','#fff',10)+C(16,84,11,'#ffc52b')+C(84,16,11,'#ffc52b'),
'forme':R(6,42,48,48,'#2f9df4',5)+C(66,36,28,'#e23c36')+P('M66 52L94 94H38Z','#ffc52b'),
'timbri':P('M50 4C66 4 72 18 66 30C60 42 60 48 62 56H38C40 48 40 42 34 30C28 18 34 4 50 4Z','#ff8a3d')+P('M50 4C66 4 72 18 66 30C60 42 60 48 62 56H52C54 40 62 20 50 4Z','#d9641a')+R(16,54,68,22,'#c9d2e6',5)+R(56,54,28,22,'#9aa6c4',5)+R(10,84,80,10,'#e23c36',3),
'contagocce':'<g transform="rotate(42 50 50)">'+R(38,-4,24,36,'#e23c36',12)+R(32,28,36,12,'#c9d2e6',4)+P('M40 40H60V78L50 96L40 78Z','#eafcff')+P('M40 60H60V78L50 96L40 78Z','#6fd3ff')+'</g>',
}
W='#fff'
for n,d in dict(rett='M12 20H88V80H12Z',ovale='M50 16C104 16 104 84 50 84C-4 84 -4 16 50 16Z',triangolo='M50 12L92 86H8Z',stella=STAR,cuore=HEART).items():
    T['f_'+n+'_0']=L(d,W,8); T['f_'+n+'_1']=P(d,W)
S={ # stickers
'stella':P(STAR,'#ffc52b')+P('M50 6L63 36L95 39L71 60L78 92L50 75Z','#e89f0c')+C(39,48,4.5,K)+C(61,48,4.5,K)+L('M42 60Q50 68 58 60',K,4),
'cuore':P(HEART,'#e23c36')+P('M50 90C90 62 96 42 92 28C89 18 80 12 71 13C88 34 74 66 50 90Z','#b92420')+L('M20 36Q20 24 30 22','#fff',6),
'faccina':C(50,50,44,'#ffc52b')+P('M81 19A44 44 0 0 1 19 81A54 54 0 0 0 81 19Z','#e89f0c')+C(35,42,6,K)+C(65,42,6,K)+P('M26 58H74A24 22 0 0 1 26 58Z','#fff')+L('M26 58H74A24 22 0 0 1 26 58Z',K,4),
'sole':''.join(f'<path d="M44 14L50 0L56 14Z" fill="#ff8a3d" transform="rotate({a} 50 50)"/>' for a in range(0,360,30))+C(50,50,31,'#ffc52b')+P('M72 28A31 31 0 0 1 28 72A38 38 0 0 0 72 28Z','#e89f0c')+C(41,46,4,K)+C(59,46,4,K)+L('M41 57Q50 65 59 57',K,4),
'nuvola':P('M26 78A20 20 0 0 1 22 39A27 27 0 0 1 72 34A22 22 0 0 1 76 78Z','#fff')+P('M26 78A20 20 0 0 1 8 66Q50 76 92 48A22 22 0 0 1 76 78Z','#b9d7f2')+L('M26 78A20 20 0 0 1 22 39A27 27 0 0 1 72 34A22 22 0 0 1 76 78Z','#8fb8df',3),
'fiore':L('M50 56V96','#25913f',6)+P('M50 84C64 66 82 70 86 74C78 88 62 90 50 84Z','#34b257')+''.join(f'<ellipse cx="50" cy="17" rx="13" ry="16" fill="{c}" transform="rotate({a} 50 40)"/>' for a,c in((0,'#ff8fd0'),(60,'#ff8fd0'),(120,'#e667b4'),(180,'#e667b4'),(240,'#ff8fd0'),(300,'#ff8fd0')))+C(50,40,13,'#ffc52b'),
'albero':R(43,62,14,34,'#8a5a2b',3)+R(51,62,6,34,'#6b431c',3)+C(32,46,24,'#34b257')+C(68,46,24,'#25913f')+C(50,28,25,'#4cc05c')+C(36,34,4.5,'#e23c36')+C(58,24,4.5,'#e23c36')+C(66,50,4.5,'#e23c36')+C(42,56,4.5,'#e23c36'),
'gatto':P('M14 8L40 26H60L86 8V56A36 34 0 0 1 14 56Z','#ff9d4d')+P('M86 8V56A36 34 0 0 1 40 88C74 82 76 44 68 20Z','#e67a26')+P('M20 20L32 28L20 36Z','#ffb3cb')+P('M80 20L68 28L80 36Z','#ffb3cb')+C(34,48,6,K)+C(66,48,6,K)+P('M44 60H56L50 67Z','#e23c36')+L('M50 67Q44 76 37 71M50 67Q56 76 63 71',K,3.5)+L('M4 58L22 60M4 70L22 67M96 58L78 60M96 70L78 67',K,2.5),
'pesce':P('M66 50L96 24Q88 50 96 76Z','#e67a26')+P('M4 50C16 18 56 14 76 50C56 86 16 82 4 50Z','#ff9d4d')+P('M4 50C24 70 56 66 76 50C56 86 16 82 4 50Z','#e67a26')+L('M44 27Q54 50 44 73M57 34Q64 50 57 66','#fff',5)+C(24,44,7,'#fff')+C(23,44,4,K),
'farfalla':P('M48 48C30 6 2 10 6 34C8 50 28 54 48 50Z','#8b5cf0')+P('M52 48C70 6 98 10 94 34C92 50 72 54 52 50Z','#6d3fd0')+P('M48 50C28 54 12 62 20 78C30 94 46 74 48 54Z','#ff8fd0')+P('M52 50C72 54 88 62 80 78C70 94 54 74 52 54Z','#e667b4')+C(24,30,7,'#ffc52b')+C(76,30,7,'#ffc52b')+R(46,28,8,50,K,4)+L('M49 30Q46 14 38 12M51 30Q54 14 62 12',K,3),
'razzo':'<g transform="rotate(32 50 50)">'+P('M42 78H58L50 104Z','#ffc52b')+P('M36 56L18 78H40Z','#e23c36')+P('M64 56L82 78H60Z','#b92420')+P('M50 -4C72 18 70 56 62 80H38C30 56 28 18 50 -4Z','#eef0fa')+P('M50 -4C72 18 70 56 62 80H52C64 50 62 20 50 -4Z','#c3cbe2')+P('M50 -4C58 4 63 12 65 22H35C37 12 42 4 50 -4Z','#e23c36')+C(50,40,10,'#35104f')+C(50,40,6.5,'#6fd3ff')+'</g>',
'pianeta':L('M12 66C-14 84 40 78 70 54S104 18 84 28','#ffc52b',7)+C(48,48,30,'#b9a2ff')+P('M69 27A30 30 0 0 1 27 69A38 38 0 0 0 69 27Z','#7d5fd8')+C(40,38,6,'#d9ccff')+L('M10 72C24 76 54 66 72 53S92 34 91 29','#ffd986',7),
'auto':P('M22 48L34 24H68L82 48Z','#2f9df4')+P('M31 46L39 30H49V46Z','#dff4ff')+P('M54 46V30H65L74 46Z','#dff4ff')+P('M6 48H84Q96 50 96 62V72H4V56Q4 48 6 48Z','#e23c36')+R(4,62,92,10,'#b92420',2)+C(26,73,13,K)+C(74,73,13,K)+C(26,73,5.5,'#c9d2e6')+C(74,73,5.5,'#c9d2e6')+R(88,53,8,7,'#ffc52b',2),
'casa':APP['Casa in 3D'],
'corona':P('M8 26L30 48L50 12L70 48L92 26L84 86H16Z','#ffc52b')+P('M50 12L70 48L92 26L84 86H58Z','#e89f0c')+R(14,76,72,12,'#ffe07a',3)+C(8,25,6,'#e23c36')+C(50,12,7,'#2f9df4')+C(92,25,6,'#34b257')+C(50,64,7,'#e23c36'),
}
sp=[]
def svg(n,w,h,b): sp.append((n,w,h,f'<svg width="{w}" height="{h}" viewBox="0 0 {w} {h}">{b}</svg>'))
for n,b in T.items(): svg('t_'+n,*((60,60,g(0,3,3,.54,b)) if n[:2]=='f_' else (34,34,g(0,1,1,.32,b))))
for n,b in S.items(): svg('s_'+n,320,320,g(0,16,16,2.88,b))
svg('tile',44,44,R(0,0,44,44,'#59237c',12)); svg('tile_h',44,44,R(0,0,44,44,'#7d4fa3',12)); svg('tile_on',44,44,R(0,0,44,44,'#ffd45c',12)); 
svg('big',96,96,R(0,0,96,96,'#59237c',16)); svg('big_h',96,96,R(0,0,96,96,'#7d4fa3',16))
def pill(n,icon,label,bg,fg,w):
    for f in('','_f'):
        o='box-shadow:0 0 0 3px #35104f,0 0 0 7px #ffd45c;' if f else ''
        sp.append((n+f,w+16,60,f'<div style="position:absolute;left:8px;top:8px;width:{w}px;height:44px;border-radius:22px;background:{bg};color:{fg};{o}display:flex;align-items:center;justify-content:center;gap:8px;font:700 18px Rubik">{icon}{label}</div>'))
ic=lambda d,w=3:f'<svg width="24" height="24" viewBox="0 0 24 24"><path d="{d}" fill="none" stroke="currentColor" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round"/></svg>'
pill('b_nuovo',ic('M12 4V20M4 12H20',3.6),'Nuovo','#fff',K,110)
pill('b_apri',N['FOLDER'],'Apri','#fff',K,94)
pill('b_salva',N['DISK'],'Salva','#ffd45c',K,108)
pill('b_annulla',ic('M8 4L3 9L8 14M3 9H14A6 6 0 0 1 14 21H8'),'','#fff',K,44)
pill('b_rifai',ic('M16 4L21 9L16 14M21 9H10A6 6 0 0 0 10 21H16'),'','#fff',K,44)
pill('b_indietro',ic('M14 4L6 12L14 20',4),'Torna al disegno','#fff',K,206)
H=['<style>body{margin:0;background:transparent;position:relative}</style>']; x=y=rowh=0; pos=[]
for n,w,h,b in sp:
    if x+w>1500: x=0; y+=rowh+4; rowh=0
    H.append(f'<div style="position:absolute;left:{x}px;top:{y}px;width:{w}px;height:{h}px;overflow:hidden">{b}</div>'); pos.append((n,x,y,w,h)); x+=w+4; rowh=max(rowh,h)
FONT="<style>@font-face{font-family:Rubik;font-weight:700;src:url(file://%s/fonts/Rubik-Bold.ttf)}svg{display:block}</style>"%os.getcwd()
open('/tmp/a.html','w').write('<!doctype html><meta charset=utf-8>'+FONT+''.join(H))
subprocess.run(['google-chrome','--headless','--no-sandbox','--disable-gpu','--hide-scrollbars','--allow-file-access-from-files','--default-background-color=00000000',f'--window-size=1500,{y+rowh}','--virtual-time-budget=3000','--screenshot=/tmp/sheet.png','file:///tmp/a.html'],stderr=subprocess.DEVNULL,check=True)
for n,x,y,w,h in pos: subprocess.run(['convert','/tmp/sheet.png','-crop',f'{w}x{h}+{x}+{y}','+repage','-strip','-define','png:color-type=6',f'{OUT}/{n}.png'],check=True)
print(len(pos),'pictures')
