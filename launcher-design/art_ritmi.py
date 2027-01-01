# Draws the pictures of the app "Ritmi" (all named ritmi_*) into the folder given as argument. Needs Pillow, Google Chrome and art_canzoni.py beside it.
import os,subprocess,sys,random
from PIL import Image
import art_canzoni as A
from art_canzoni import R,P,L,C,E,G,O,K,SUN,W,animal
OUT=sys.argv[1] if len(sys.argv)>1 else '../vm/system/base/art'
sp=[]
COL=['#ff5d6e','#ffb21e','#4db8ff','#ff7ac0','#9a7bff','#5fd08a','#ffe27a']
DEEP=['#c93a4c','#d08a08','#2b86c9','#d14f97','#6d4fd1','#38a163','#d9b23a']
def svg(n,w,h,b,t=''): sp.append((n,w,h,f'<svg width="{w}" height="{h}" viewBox="0 0 {w} {h}" {t}>{b}</svg>'))
steel=lambda d,w=5:L(d,K,w+4)+L(d,'#c9b4e8',w)+L(d,'#f1e8fb',w*.3)
def drum(x,y,rx,ry,h,c,d,lugs=5):      # a drum seen from a little above: the shell, the rim, the skin
    s=P(f'M{x-rx} {y}V{y+h}A{rx} {ry} 0 0 0 {x+rx} {y+h}V{y}Z',c,O(6))
    s+=P(f'M{x+rx*.35} {y+ry*.6}V{y+h+ry*.93}A{rx} {ry} 0 0 0 {x+rx} {y+h}V{y}Z',d,'opacity=".55"')
    for i in range(lugs):
        u=x-rx+rx*2*(i+.5)/lugs; k=(1-((u-x)/rx)**2)**.5*ry
        s+=R(u-3.5,y+k+7,7,h-10,'#f1e8fb',3,O(2.5))
    s+=P(f'M{x-rx} {y+h-3}A{rx} {ry} 0 0 0 {x+rx} {y+h-3}','none',f'stroke="{K}" stroke-width="8"')+P(f'M{x-rx} {y+h-3}A{rx} {ry} 0 0 0 {x+rx} {y+h-3}','none','stroke="#e4d8f3" stroke-width="4"')
    return s+E(x,y,rx,ry,'#e4d8f3',O(6))+E(x,y,rx-6,ry-4,'#fffaf0')+E(x,y+1,rx*.45,ry*.42,'#f0e2cf')
def cymbal(x,y,rx,ry,r=0):
    return f'<g transform="translate({x} {y}) rotate({r})">'+E(0,0,rx,ry,SUN,O(6))+E(0,-1,rx-4,ry-3,'#ffe27a')+E(0,-1,rx*.66,ry*.6,'none','stroke="#d9a92c" stroke-width="1.6"')+E(0,-2,rx*.4,ry*.4,'none','stroke="#d9a92c" stroke-width="1.6"')+E(0,-5,rx*.2,ry*.55,'#f3c23c',O(3))+'</g>'
def hand(x,y,r,f=1): return f'<g transform="translate({x} {y}) rotate({r}) scale({f} 1)">'+''.join(R(-17+i*9,(-31,-37,-36,-28)[i],8.5,34,'#ffdfc2',4.2,O(4)) for i in range(4))+R(-18,-10,36,30,'#ffdfc2',11,O(4))+R(-29,-6,20,9.5,'#ffdfc2',4.7,'transform="rotate(32 -16 -2)" '+O(4))+''.join(R(-17+i*9,(-31,-37,-36,-28)[i],8.5,34,'#ffdfc2',4.2) for i in range(4))+R(-17,-9,34,28,'#ffdfc2',10)+R(-29,-6,20,9.5,'#ffdfc2',4.7,'transform="rotate(32 -16 -2)"')+R(-19,15,38,12,'#ff7ac0',4,O(4))+'</g>'
star='M0 -24L7 -8L24 -6L11 5L15 22L0 13L-15 22L-11 5L-24 -6L-7 -8Z'
burst=lambda x,y,a,b,c,ry=1:''.join(L(f'M{x+a*k:.1f} {y+a*m*ry:.1f}L{x+b*k:.1f} {y+b*m*ry:.1f}',c,6) for k,m in((-.94,-.34),(-.64,-.77),(-.2,-.98),(.2,-.98),(.64,-.77),(.94,-.34)))
def both(n,w,h,body,b,c):               # as it is, and at the moment of the stroke
    svg(f'p{n}',w,h,body)
    svg(f'h{n}',w,h,b+f'<g style="filter:brightness(1.12) saturate(1.1)">{body}</g>')
# 0 bass drum, 200 x 196
both(0,200,196,steel('M40 160L20 188')+steel('M160 160L180 188')+C(100,100,84,DEEP[0],O(7))+C(100,100,78,COL[0])+C(100,100,68,K)+C(100,100,65,'#fff6ea')+C(100,100,52,'none','stroke="#f0dcc6" stroke-width="3"')+f'<g transform="translate(100 100) scale(1.35)">{P(star,SUN,O(4))}</g>'+''.join(f'<g transform="rotate({a} 100 100)">'+R(94,13,12,17,'#f1e8fb',4,O(3))+'</g>' for a in range(22,360,45)),burst(100,102,87,96,'#fff'),0)
# 1 snare on its stand, 150 x 170
both(1,150,170,steel('M75 90V130M75 128L36 162M75 128L114 162M75 128V160')+drum(75,54,58,19,38,COL[1],DEEP[1]),burst(75,54,60,70,'#fff',.66),1)
# 2 hi-hat, 130 x 250
both(2,130,250,steel('M65 26V214M65 206L30 242M65 206L100 242M65 206V240',4)+R(20,243,44,1,K)+cymbal(65,86,54,11)+cymbal(65,72,54,11)+R(60,52,10,14,'#f1e8fb',3,O(3)),burst(65,74,48,59,'#fff',.8),2)
# 3 the hands on a pad, 150 x 150
both(3,150,150,C(75,75,66,DEEP[3],O(7))+C(75,75,59,COL[3])+C(75,75,48,'#7d2a5c')+hand(53,84,-14)+hand(98,84,14,-1),''.join(L(f'M75 {y}L{75+d} {y-14}',W,6) for y,d in((26,0),(28,-20),(28,20))),3)
svg('h3',150,150,C(75,75,72,'#fff')+C(75,75,66,DEEP[3],O(7))+C(75,75,59,'#ff9ad2')+C(75,75,48,'#7d2a5c')+hand(66,88,8)+hand(84,88,-8,-1)+''.join(L(f'M{75+a} {b}L{75+c} {d}',SUN,5) for a,b,c,d in((0,34,0,18),(-26,42,-36,30),(26,42,36,30))))
sp[:]=[s for i,s in enumerate(sp) if not(s[0]=='h3' and i!=len(sp)-1)]
# 4 tom, 140 x 130
both(4,140,130,steel('M104 84L122 124')+drum(70,48,54,18,44,COL[4],DEEP[4]),burst(70,50,56,66,'#fff',.66),4)
# 5 cowbell on its arm, 130 x 130
both(5,130,130,steel('M52 80L34 124')+f'<g transform="rotate(-12 70 60)">'+P('M34 34L94 26Q100 26 101 32L106 86Q106 92 100 92L38 88Q32 88 32 82Z',COL[5],O(6))+P('M88 27L94 26Q100 26 101 32L106 86Q106 92 100 92L90 91Z',DEEP[5])+R(48,40,30,10,'#a9efc6',5)+P('M34 84L100 88L99 95Q99 98 95 98L40 94Q34 94 34 90Z',K)+'</g>',burst(68,56,48,59,'#fff',.85),5)
# 6 crash, 180 x 260
both(6,180,260,steel('M92 60V226M92 216L52 252M92 216L132 252M92 216V250',4)+cymbal(90,56,78,17,-9)+C(91,40,6,'#f1e8fb',O(3)),burst(90,56,74,84,'#fff',.6),6)
# the frog that plays, 170 x 190: arms down, arms up. It holds the sticks
stick=lambda x,y,a,b:L(f'M{x} {y}L{a} {b}',K,9)+L(f'M{x} {y}L{a} {b}','#f0d9b0',5)+C(a,b,4.5,'#f0d9b0',O(3))
for st,hy,hx in((0,140,34),(1,118,40)):
    svg(f'rana{st}',210,230,G(3,16,1.2,animal(3,st)+''.join(stick(85+i*hx,hy,85+i*(hx+ (26 if st else 34)),hy+(-30 if st else 10))+C(85+i*hx,hy,7.5,'#6cc95f',O(4)) for i in(-1,1))))
# ---- the rehearsal room, 800 x 480: brick wall, little lamps, two loudspeakers, a round carpet
q=random.Random(9)
b=R(0,0,800,480,'#173a52')
for r in range(18):
    for c in range(-1,14):
        b+=R(c*62+(r%2)*31+2,r*20+2,58,16,q.choice(['#1d4964','#205069','#1b445e','#245873','#1d4964']),3)
b+=E(400,170,420,230,'#6fd3ff','opacity=".10"')+E(400,190,270,170,'#ffe9a8','opacity=".13"')
b+=R(0,340,800,140,'#7a4a34')+''.join(R(0,340+i*21,800,2,'#653b29') for i in range(1,7))+R(0,334,800,8,'#0f2a3d')
b+=E(400,374,350,48,K,'opacity=".25"')+E(400,370,346,46,'#d3405e')+E(400,370,322,40,'none',f'stroke="{SUN}" stroke-width="4"')+E(400,370,296,34,'#a82a4a')
def amp(x,y,w,h): return R(x,y,w,h,'#231033',10,O(5))+R(x+8,y+8,w-16,18,'#4a2467',5)+''.join(C(x+18+i*14,y+17,3.6,SUN if i%2 else '#ff7a8c') for i in range(4))+C(x+w/2,y+26+(h-26)/2,min(w,h-26)/2-8,'#3a1c52')+C(x+w/2,y+26+(h-26)/2,min(w,h-26)/2-13,'#4a2467')+C(x+w/2,y+26+(h-26)/2,10,'#231033')
b+=amp(4,236,84,110)+amp(712,226,84,120)
b+=P('M0 74Q100 118 200 82T400 80T600 82T800 74','none','stroke="#0f2a3d" stroke-width="4"')
for i in range(15):
    x=28+i*53; y=100-abs((x%200)-100)*.12-4
    c=['#ffd45c','#ff7a8c','#6fd3ff','#8fdc5a'][i%4]; b+=C(x,y+9,17,c,'opacity=".18"')+R(x-4,y-5,8,7,'#0f2a3d',2)+E(x,y+8,7,9,c)
b+=R(0,0,800,64,'#10293c')+R(0,61,800,3,'#4db8ff')
b+=R(0,384,800,96,'#10293c')+R(0,384,800,3,'#4db8ff')
svg('sala',800,480,b)
# the other pages: the same wall, almost dark
b=R(0,0,800,480,'#10293c')
for r in range(24):
    for c in range(-1,14):
        b+=R(c*62+(r%2)*31+2,r*20+2,58,16,q.choice(['#122d42','#143047','#112b3f']),3)
svg('muro',800,480,b)
if __name__=='__main__':
    F=os.path.realpath('fonts'); H=['<style>svg{display:block}body{margin:0;background:transparent}</style>']; x=y=rowh=0; pos=[]
    for n,a,h,s in sp:
        if x+a>1000: x=0; y+=rowh+4; rowh=0
        H.append(f'<div style="position:absolute;left:{x}px;top:{y}px;width:{a}px;height:{h}px;overflow:hidden">{s}</div>'); pos.append((n,x,y,a,h)); x+=a+4; rowh=max(rowh,h)
    open('/tmp/ritmi.html','w').write('<!doctype html><meta charset=utf-8>'+''.join(H))
    subprocess.run(['google-chrome','--headless','--no-sandbox','--disable-gpu','--hide-scrollbars','--default-background-color=00000000',f'--window-size=1000,{y+rowh}','--virtual-time-budget=3000','--screenshot=/tmp/ritmi.png','file:///tmp/ritmi.html'],stderr=subprocess.DEVNULL,check=True,timeout=60)
    im=Image.open('/tmp/ritmi.png').convert('RGBA')
    for n,x,y,a,h in pos: im.crop((x,y,x+a,y+h)).save(f'{OUT}/ritmi_{n}.png',optimize=True)
    print(len(pos),'pictures')
