# Draws the pictures of the app "Robot" into ../vm/system/base/art (all named robot_*). Every shape is drawn here from scratch, no outside pictures.
# Needs Python 3 with Pillow and Google Chrome. Run it from its own folder.
import os,subprocess,random
from PIL import Image
OUT='../vm/system/base/art' if os.path.isdir('../vm/system/base/art') else '../vm/system/base/art'
K='#35104f'; SUN='#ffd45c'
R=lambda x,y,w,h,c,r=0,t='':f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{c}" {t}/>'
P=lambda d,c,t='':f'<path d="{d}" fill="{c}" {t}/>'
L=lambda d,c,w,t='':f'<path d="{d}" fill="none" stroke="{c}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round" {t}/>'
C=lambda x,y,r,c,t='':f'<circle cx="{x}" cy="{y}" r="{r}" fill="{c}" {t}/>'
E=lambda x,y,a,b,c,t='':f'<ellipse cx="{x}" cy="{y}" rx="{a}" ry="{b}" fill="{c}" {t}/>'
G=lambda x,y,k,s,r=0:f'<g transform="translate({x} {y}) scale({k}) rotate({r})">{s}</g>'
sp=[]
def svg(n,w,h,b): sp.append((n,w,h,f'<svg width="{w}" height="{h}" viewBox="0 0 {w} {h}">{b}</svg>'))
# one square of the garden is 54 x 32; x goes to the lower right, y to the lower left, z up
def pt(x,y,z=0): return f'{(x-y)*27:.1f} {(x+y)*16-z:.1f}'
def poly(ps,c,t=''): return P('M'+'L'.join(ps)+'Z',c,t)
def cube(cx,cy,a,b,z,h,top,left,right,out=2.6):
    A=lambda i,j,k:pt(cx+i*a,cy+j*b,k)
    z1=z+h
    o=f'stroke="{K}" stroke-width="{out}" stroke-linejoin="round"'
    s=poly([A(-1,-1,z1),A(1,-1,z1),A(1,-1,z),A(1,1,z),A(-1,1,z),A(-1,1,z1)],K,f'stroke="{K}" stroke-width="{out*2}" stroke-linejoin="round"') if out else ''
    return s+poly([A(-1,-1,z1),A(1,-1,z1),A(1,1,z1),A(-1,1,z1)],top)+poly([A(-1,1,z1),A(1,1,z1),A(1,1,z),A(-1,1,z)],left)+poly([A(1,-1,z1),A(1,1,z1),A(1,1,z),A(1,-1,z)],right)
def on(face,d,z,s):     # draws s on the right or left side of a cube, d squares away from the middle; u to the right, v down
    x,y=((d*27,d*16-z) if face=='r' else (-d*27,d*16-z))
    return f'<g transform="matrix(.87 {-.516 if face=="r" else .516} 0 1 {x:.1f} {y:.1f})">{s}</g>'
def tile(top,edge,l,r,deco=''):
    s=poly([pt(-.5,.5),pt(.5,.5),pt(.5,.5,-13),pt(-.5,.5,-13)],l)+poly([pt(.5,-.5),pt(.5,.5),pt(.5,.5,-13),pt(.5,-.5,-13)],r)
    s+=poly([pt(-.5,.5),pt(.5,.5),pt(.5,.5,-4),pt(-.5,.5,-4)],edge)+poly([pt(.5,-.5),pt(.5,.5),pt(.5,.5,-4),pt(.5,-.5,-4)],edge,'opacity=".85"')
    s+=poly([pt(-.5,-.5),pt(.5,-.5),pt(.5,.5),pt(-.5,.5)],top,f'stroke="{top}" stroke-width=".8"')+deco
    return G(28,17,1,s)
def blades(seed,c):
    q=random.Random(seed); s=''
    for _ in range(3):
        x,y=q.uniform(-.34,.34),q.uniform(-.34,.34); X,Y=(x-y)*27,(x+y)*16
        s+=L(f'M{X-2:.1f} {Y-3:.1f}L{X:.1f} {Y:.1f}L{X+2.4:.1f} {Y-3:.1f}',c,1.5)
    return s
rim=lambda c,k:poly([pt(-k,-k),pt(k,-k),pt(k,k),pt(-k,k)],'none',f'stroke="{c}" stroke-width="2" stroke-linejoin="round"')
soil=('#8a5a86','#6d4470')
svg('t0',56,48,tile('#7fd077','#58ad5c',*soil,blades(1,'#5fb562'))); svg('t1',56,48,tile('#8fdb84','#58ad5c',*soil,blades(2,'#6cc26c')))
svg('t2',56,48,tile('#ffd34e','#d99a25',*soil,rim('#fff0b0',.36))); svg('t3',56,48,tile('#57bdf5','#2b86c9',*soil,rim('#c2eaff',.36)))
def pad():
    return E(0,0,21,12.4,K)+E(0,-1,18.5,10.8,'#f4f1fa')+E(0,-1,13,7.6,'#ff6b81')+E(0,-1,8,4.6,'#f4f1fa')+E(0,-1,3.4,2,'#ff6b81')
svg('casa',56,48,tile('#c9b4e8','#9a7cc4',*soil,pad()))
svg('traccia',56,48,G(28,17,1,poly([pt(-.5,-.5),pt(.5,-.5),pt(.5,.5),pt(-.5,.5)],'none',f'stroke="{SUN}" stroke-width="2.6" stroke-dasharray="5 4"')))
# rocks and a bush, standing on the middle of the square (28,46)
def rock(a): 
    if a==0: return E(0,2,21,9,K,'opacity=".25"')+P('M-20 2L-17 -14L-6 -26L8 -24L18 -11L20 2L8 9H-9Z',K,f'stroke="{K}" stroke-width="5" stroke-linejoin="round"')+P('M-20 2L-17 -14L-6 -26L8 -24L18 -11L20 2L8 9H-9Z','#9c8fb8')+P('M-17 -14L-6 -26L8 -24L2 -12Z','#cfc4e4')+P('M8 -24L18 -11L20 2L8 9L2 -12Z','#7b6d9b')+L('M-10 -4L-6 1','#7b6d9b',2)
    if a==1: return E(0,3,22,9,K,'opacity=".25"')+P('M-21 3L-20 -8L-10 -15L-1 -11L4 -29L14 -27L20 -6L19 4L6 9H-10Z',K,f'stroke="{K}" stroke-width="5" stroke-linejoin="round"')+P('M-21 3L-20 -8L-10 -15L-1 -11L2 8L-10 9Z','#a99cc4')+P('M4 -29L14 -27L20 -6L19 4L6 9L2 8L-1 -11Z','#8a7cab')+P('M4 -29L14 -27L9 -10L-1 -11Z','#d6cdea')
    return E(0,3,21,9,K,'opacity=".25"')+''.join(C(x,y,r+2.6,K) for x,y,r in((-10,-4,10),(10,-4,10),(0,-15,12)))+''.join(C(x,y,r,c) for x,y,r,c in((-10,-4,10,'#3f9a56'),(10,-4,10,'#358a4c'),(0,-15,12,'#55b466'),(-4,-19,5,'#7bd083')))+C(8,-10,2.4,'#ff6b81')+C(-9,-3,2.4,'#ff6b81')+C(2,-3,2.4,'#ff6b81')
for i in range(3): svg(f'ostacolo{i}',56,56,G(28,42,1,rock(i)))
# flowers, standing on (22,38) of 44 x 46
stem=lambda h:L(f'M0 0Q1 {-h/2} 0 {-h}','#2f7d45',3.4)+P('M0 -4Q-11 -5 -12 -13Q-2 -13 0 -4Z','#3f9a56')+P('M0 -6Q10 -8 11 -15Q2 -14 0 -6Z','#55b466')
FL=(('#ff6b9a','#ffb0c8'),('#ffd45c','#fff0b0'),('#8f7bff','#c9beff'),('#ff8a3c','#ffc48a'),('#f7f2ff','#ffffff'))
def bloom(i,k=1):
    c,l=FL[i]; s=''
    for a in range(0,360,60 if i%2 else 72): s+=f'<g transform="rotate({a})">'+E(0,-7.5,5.6,7.2,K)+'</g>'
    for a in range(0,360,60 if i%2 else 72): s+=f'<g transform="rotate({a})">'+E(0,-7.5,3.9,5.5,c)+E(0,-8.500,1.6,3,l)+'</g>'
    return G(0,-24,k,s+C(0,0,4.8,K)+C(0,0,3.3,'#ffb52e' if i!=1 else '#c96a1c'))
wet=E(0,1,13,6.5,'#5a3a5e')
bud=E(0,1,13,6.5,'#a8744e')+E(0,1,8,3.6,'#8a5a3c')+L('M0 0Q2 -8 -1 -14',K,6)+L('M0 0Q2 -8 -1 -14','#6f9e58',3)+P('M-1 -12Q-9 -16 -4 -25Q5 -22 4 -14Z',K,f'stroke="{K}" stroke-width="3"')+P('M-1 -12Q-9 -16 -4 -25Q5 -22 4 -14Z','#a9c26a')+L('M-3 -22Q-3 -17 0 -14','#7d9a48',1.6)
svg('germoglio',44,46,G(22,38,1,bud))
for i in range(5):
    svg(f'fiore{i}',44,46,G(22,38,1,wet+stem(22)+bloom(i))); svg(f'fiorino{i}',44,46,G(22,38,1,wet+G(0,0,.75,stem(22)+bloom(i,.75))))
svg('goccia',8,10,P('M4 0Q8 5 7 7A3.200 3.200 0 0 1 1 7Q0 5 4 0Z','#8fdcff'))
# the robot, standing on (30,58) of 60 x 70. Directions: 0 up right, 1 down right, 2 down left, 3 up left
def robot(d,happy=0):
    W1,W2,W3='#ffffff','#dfe6f7','#c3cde8'; o1,o2,o3='#ff9d7a','#ff7a5c','#e05c48'
    s=E(0,2,19,10,K,'opacity=".28"')
    tr=lambda c:cube(*c,z=0,h=6,top='#6b5a8a',left='#55446f',right='#46365e',out=2)
    s+=tr((0,-.2,.3,.1)) if d in(1,3) else tr((-.2,0,.1,.3))
    s+=tr((0,.2,.3,.1)) if d in(1,3) else tr((.2,0,.1,.3))
    spout=lambda x1,y1,x2,y2:L(f'M{x1} {y1}L{x2} {y2}',K,8)+L(f'M{x1} {y1}L{x2} {y2}','#8fa0c8',4)+C(x2,y2,4.6,K)+C(x2,y2,2.8,'#8fdcff')
    if d==0: s+=spout(5,-14,17,-19)
    if d==3: s+=spout(-5,-14,-17,-19)
    s+=cube(0,0,.24,.24,6,11,o1,o2,o3,2.4)
    if d==1: s+=spout(6,-8,17,-3)
    if d==2: s+=spout(-6,-8,-17,-3)
    s+=cube(0,0,.35,.35,18,18,W1,W2,W3,2.6)
    eye=(L('M-5.500 1Q-4 -3 -2.500 1M2.500 1Q4 -3 5.500 1','#7df0ff',2.2) if happy else R(-5.6,-3.4,3.6,6,'#7df0ff',1.8)+R(2,-3.4,3.6,6,'#7df0ff',1.8))
    face=R(-8.4,-7,16.8,13.5,'#2a1148',4)+eye+L('M-2 4Q0 5.500 2 4','#7df0ff',1.3)
    back=R(-7,-5.500,14,11,'#8fdcff',4,f'stroke="{K}" stroke-width="1.6"')+R(-5,0,10,4,'#4db2ff',2)
    if d==1: s+=on('r',.35/1,27,face)
    if d==2: s+=on('l',.35/1,27,face)
    if d==0: s+=on('l',.35/1,27,back)
    if d==3: s+=on('r',.35/1,27,back)
    s+=L('M0 -36V-43',K,5)+L('M0 -36V-43','#8fa0c8',2)
    lf=lambda q:P('M0 -42Q-13 -41 -14 -52Q-2 -54 0 -42Z',q)+P('M0 -42Q12 -42 13 -51Q2 -53 0 -42Z',q)
    s+=P('M0 -42Q-13 -41 -14 -52Q-2 -54 0 -42ZM0 -42Q12 -42 13 -51Q2 -53 0 -42Z',K,f'stroke="{K}" stroke-width="4" stroke-linejoin="round"')+P('M0 -42Q-13 -41 -14 -52Q-2 -54 0 -42Z','#6fd06f')+P('M0 -42Q12 -42 13 -51Q2 -53 0 -42Z','#4db45c')
    return s
for d in range(4): svg(f'r{d}',60,70,G(30,58,1,robot(d)))
svg('felice1',60,70,G(30,58,1,robot(1,1))); svg('felice2',60,70,G(30,58,1,robot(2,1)))
# the arrow on the ground in front of the robot
for d,(x,y) in enumerate(((0,-1),(1,0),(0,1),(-1,0))):
    q=lambda u,v:pt(x*u-y*v,y*u+x*v)
    svg(f'freccia{d}',56,48,G(28,17,1,poly([q(.36,.2),q(.6,0),q(.36,-.2)],SUN,f'stroke="{K}" stroke-width="2.4" stroke-linejoin="round" paint-order="stroke"')))
# small signs on the blocks, white, 24 x 24
w='#ffffff'
I=[L('M12 20V5M6 11L12 5L18 11',w,3.4),
   L('M18 20V12Q18 8 14 8H6M10 3.500L5.500 8L10 12.500',w,3.2),L('M6 20V12Q6 8 10 8H18M14 3.500L18.500 8L14 12.500',w,3.2),
   P('M12 2Q20 12 19 16A7 7 0 0 1 5 16Q4 12 12 2Z',w)+L('M9 15Q9 18 12 19','#9fd8f5',2),
   L('M19 12A7 7 0 1 1 16.500 6.500M17 2V7H12',w,3),
   f'<text x="12" y="19" text-anchor="middle" font-family="Rubik" font-weight="700" font-size="20" fill="{w}">?</text>',
   L('M12 21V14M12 14L6 8V3M12 14L18 8V3',w,3.2),
   L('M19 12A7 7 0 1 1 16.500 6.500',w,3)+f'<text x="12" y="16.500" text-anchor="middle" font-family="Rubik" font-weight="700" font-size="12" fill="{w}">?</text>',
   L('M12 12C9 7 3 7 3 12S9 17 12 12S21 7 21 12S15 17 12 12Z',w,3),
   P('M12 2L14.800 9L22 9.500L16.500 14L18.300 21L12 17L5.700 21L7.500 14L2 9.500L9.200 9Z',w),
   ''.join(f'<g transform="rotate({a} 12 12)">'+E(12,6.500,3.4,4.6,w)+'</g>' for a in range(0,360,72))+C(12,12,3,'#c9548a')]
for i,b in enumerate(I): svg(f'i{i}',24,24,b)
# signs for the controls, 34 x 34
B={'play':P('M10 6L28 17L10 28Z',K,f'stroke="{K}" stroke-width="3" stroke-linejoin="round"'),'stop':R(8,8,18,18,'#ffffff',4),
   'passo':P('M8 8L20 17L8 26Z','#ffffff',f'stroke="#fff" stroke-width="3" stroke-linejoin="round"')+R(23,7,5,20,'#ffffff',2),
   'annulla':L('M9 13H20A7 7 0 0 1 20 27H14M14 7L8 13L14 19','#ffffff',3.6),
   'cestino':L('M7 10H27M13 10V7H21V10M10 10L11.500 28H22.500L24 10M15 15V23M19 15V23','#ffffff',3),
   'lento':C(17,19,9,'#ffffff')+P('M8 24H30Q29 28 26 28H10Q7 28 8 24Z',w)+C(17,19,5.5,'#7d4fa3')+C(17,19,2.4,w)+L('M27 24V14M30 24L31 15',w,2.6),
   'veloce':P('M20 3L7 19H16L13 31L27 14H18Z',w)}
for n,b in B.items(): svg(n,34,34,b)
# tools that change the garden, 44 x 40
svg('a0',44,40,G(22,27,.72,rock(0))); svg('a1',44,40,G(22,33,.95,bud))
mini=lambda top,e,d='':G(22,15,.72,f'<g transform="translate(-28 -17)">{tile(top,e,*soil,d)}</g>')
svg('a2',44,40,mini('#ffd34e','#d99a25',rim('#fff0b0',.36))); svg('a3',44,40,mini('#57bdf5','#2b86c9',rim('#c2eaff',.36))); svg('a4',44,40,mini('#7fd077','#58ad5c'))
svg('a5',44,40,G(22,16,.72,poly([pt(-.5,-.5),pt(.5,-.5),pt(.5,.5),pt(-.5,.5)],'none','stroke="#fff" stroke-width="3" stroke-dasharray="6 4"')))
svg('a6',44,40,G(22,36,.62,robot(1)))
hand='M12 3Q15 3 15 6V15L24 17Q28 18 27.500 22L26 30Q25 34 21 34H13Q10 34 8 31L3.500 23Q2.500 20.500 5 19.500Q7 19 9 21V6Q9 3 12 3Z'
svg('dito',34,40,G(3,2,1,P(hand,K,f'stroke="{K}" stroke-width="5" stroke-linejoin="round"')+P(hand,'#ffffff')+L('M15 20V25M19.500 21V25','#c9bfe0',2)))
svg('moon',120,120,f'<clipPath id="mo"><circle cx="60" cy="60" r="56"/></clipPath>'+C(60,60,56,'#f1e8fb')+P('M99.6 20.4A56 56 0 0 1 20.4 99.6A70 70 0 0 0 99.6 20.4Z','#cdb8e4')+'<g clip-path="url(#mo)">'+G(60,87,1.35,f'<g transform="translate(-28 -17)">{tile("#7fd077","#58ad5c",*soil)}</g>')+G(60,86,1.3,robot(1))+'</g>')
if __name__=='__main__':
    F=os.path.realpath('fonts' if os.path.isdir('fonts') else 'fonts')
    H=['<style>@font-face{font-family:Rubik;font-weight:700;src:url(file://%s/Rubik-Bold.ttf)}svg{display:block}body{margin:0;background:transparent}</style>'%F]
    x=y=rowh=0; pos=[]
    for n,a,h,b in sp:
        if x+a>1000: x=0; y+=rowh+4; rowh=0
        H.append(f'<div style="position:absolute;left:{x}px;top:{y}px;width:{a}px;height:{h}px;overflow:hidden">{b}</div>'); pos.append((n,x,y,a,h)); x+=a+4; rowh=max(rowh,h)
    open('/tmp/robot.html','w').write('<!doctype html><meta charset=utf-8>'+''.join(H))
    subprocess.run(['google-chrome','--headless','--no-sandbox','--disable-gpu','--hide-scrollbars','--allow-file-access-from-files','--default-background-color=00000000',f'--window-size=1000,{y+rowh}','--virtual-time-budget=3000','--screenshot=/tmp/robot.png','file:///tmp/robot.html'],stderr=subprocess.DEVNULL,check=True,timeout=60)
    im=Image.open('/tmp/robot.png').convert('RGBA')
    for n,x,y,a,h in pos: im.crop((x,y,x+a,y+h)).save(f'{OUT}/robot_{n}.png',optimize=True)
    print(len(pos),'pictures')
