# Draws the pictures of the app "Canzoni" into ../vm/system/base/art (all named canzoni_*). Every shape is drawn here from scratch, no outside pictures.
# Needs Python 3 with Pillow and Google Chrome. Run it from its own folder.
import os,subprocess,random
from PIL import Image
OUT='../vm/system/base/art' if os.path.isdir('../vm/system/base/art') else '../vm/system/base/art'
K='#35104f'; SUN='#ffd45c'; W='#ffffff'
R=lambda x,y,w,h,c,r=0,t='':f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{c}" {t}/>'
P=lambda d,c,t='':f'<path d="{d}" fill="{c}" {t}/>'
L=lambda d,c,w,t='':f'<path d="{d}" fill="none" stroke="{c}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round" {t}/>'
C=lambda x,y,r,c,t='':f'<circle cx="{x}" cy="{y}" r="{r}" fill="{c}" {t}/>'
E=lambda x,y,a,b,c,t='':f'<ellipse cx="{x}" cy="{y}" rx="{a}" ry="{b}" fill="{c}" {t}/>'
G=lambda x,y,k,s,r=0:f'<g transform="translate({x} {y}) scale({k}) rotate({r})">{s}</g>'
O=lambda w=5:f'stroke="{K}" stroke-width="{w}" stroke-linejoin="round" paint-order="stroke"'       # a dark line around a shape
sp=[]
def svg(n,w,h,b): sp.append((n,w,h,f'<svg width="{w}" height="{h}" viewBox="0 0 {w} {h}">{b}</svg>'))

# ---- the band: 0 fox, 1 rabbit, 2 bear, 3 frog; state 0 waits, 1 plays and sings, 2 sleeps. 170 x 190, the feet at y 184
CO=[('#ff8a3c','#fff0dc','#d9601f','#3b8fd9'),('#f1e8fb','#ffc6dc','#cdb8e4','#ff6b9a'),('#b0764a','#e8c49a','#8a5531','#3fae6a'),('#6cc95f','#d6f3b4','#48a040','#ffb52e')]
def eyes(st,dx,y,r=6):
    s=''
    for i in (-1,1):
        x=85+i*dx
        s+= C(x,y,r,K)+C(x+2,y-2,r*.36,W) if st==0 else L(f'M{x-r} {y+2}Q{x} {y-r-1} {x+r} {y+2}',K,3.6) if st==1 else L(f'M{x-r} {y}Q{x} {y+r-1} {x+r} {y}',K,3.6)
    return s
def mouth(st,y,w=9):
    if st==1: return P(f'M{85-w} {y}Q85 {y-3} {85+w} {y}Q{85+w-1} {y+15} 85 {y+16}Q{85-w+1} {y+15} {85-w} {y}Z','#8d1f3f',O(2.5))+E(85,y+11,w*.55,4,'#ff7a8c')
    return L(f'M{85-w} {y}Q{85-w/2} {y+6} 85 {y}Q{85+w/2} {y+6} {85+w} {y}',K,2.8) if st==0 else L(f'M81 {y+3}Q85 {y+6} 89 {y+3}',K,2.8)
def animal(a,st):
    c,l,d,j=CO[a]; s=''
    if a==0: s+=P('M118 168Q168 176 160 122Q157 104 146 98Q150 128 116 146Z',c,O())+P('M160 122Q157 104 146 98Q148 112 143 122Q152 118 160 122Z',l)
    if a==1: s+=C(124,164,11,W,O(4))
    # legs and body
    s+=''.join(E(85+i*20,178,17,9,d if a!=1 else '#e0d0f2',O()) for i in(-1,1))
    s+=P('M53 176Q46 108 85 102Q124 108 117 176Q85 188 53 176Z',c,O())
    s+=P('M55 160Q53 128 62 114Q85 124 108 114Q117 128 115 160Q85 170 55 160Z',j)+C(85,132,3,W)+C(85,147,3,W)      # a jacket
    # ears
    up=-3 if st==1 else 0
    if a==0: s+=''.join(f'<g transform="translate(85 0) scale({i} 1)">'+P('M12 26L38 -2Q46 18 42 44Z',c,O())+P('M22 25L36 9Q39 20 37 32Z',K)+'</g>' for i in(-1,1))
    if a==1: s+=''.join(f'<g transform="translate({85+i*17} 32) rotate({i*(8 if st!=2 else 38)})">'+E(0,-12,10.5,25,c,O())+E(0,-10,5,17,l)+'</g>' for i in(-1,1))
    if a==2: s+=''.join(C(85+i*33,28,13,c,O())+C(85+i*33,28,6.5,l) for i in(-1,1))
    if a==3: s+=''.join(C(85+i*21,28,15,c,O()) for i in(-1,1))
    # head
    if a==0: s+=P('M44 48Q44 18 85 18Q126 18 126 48Q126 72 85 96Q44 72 44 48Z',c,O())+P('M45 55Q62 52 72 66Q80 76 85 76Q90 76 98 66Q108 52 125 55Q122 74 85 95Q48 74 45 55Z',l)
    elif a==3: s+=E(85,60,46,33,c,O())+''.join(C(85+i*21,28,12.5,c) for i in(-1,1))+E(85,76,30,14,l)
    else: s+=E(85,58,42,37,c,O())
    if a==1: s+=E(85,74,16,11,W)
    if a==2: s+=E(85,72,21,16,l)
    # face
    if a==3:
        for i in (-1,1):
            x=85+i*21
            s+= C(x,28,9,W)+C(x,29,5.5,K)+C(x+2,27,2,W) if st==0 else C(x,28,9,'#a5e07f')+L(f'M{x-7} {31 if st==1 else 28}Q{x} {20 if st==1 else 34} {x+7} {31 if st==1 else 28}',K,3.4)
        s+=mouth(st,66 if st==1 else 70,17)+C(80,56,1.6,K)+C(90,56,1.6,K)
    else:
        s+=eyes(st,18 if a else 19,50 if a else 47)
        if a==0: s+=mouth(st,76,7)+E(85,70,7.5,5.5,K)+E(83,68,2.4,1.5,W)
        if a==1: s+=mouth(st,74,7)+E(85,67,5.5,4,'#ff6b9a',O(2.5))+R(81,75 if st!=1 else 74,8,6,W,1.5,f'stroke="{K}" stroke-width="1.6"')
        if a==2: s+=mouth(st,73,8)+E(85,65,8.5,6,K)+E(83,63,2.8,1.7,W)
    s+=''.join(E(85+i*31,64 if a!=3 else 62,6,4,'#ff6b81','opacity=".45"') for i in(-1,1))
    # arms: up while playing
    for i in (-1,1):
        y=(118 if st==1 else 140) if st!=2 else 150
        s+=f'<g transform="translate(85 0) scale({i} 1)">'+L(f'M31 120Q46 {y-2 if st!=1 else 128} {40 if st==1 else 34} {y}',K,18)+L(f'M31 120Q46 {y-2 if st!=1 else 128} {40 if st==1 else 34} {y}',j,12)+C(40 if st==1 else 34,y,7.5,c,O(4))+'</g>'
    if st==2: s+=''.join(f'<text x="{x}" y="{y}" font-family="Rubik" font-weight="700" font-size="{z}" fill="#d6c4ec">z</text>' for x,y,z in((134,34,20),(148,18,15)))
    return s
for a in range(4):
    for st in range(3): svg(f'a{a}{st}',170,190,animal(a,st))

# ---- instruments, 64 x 64
key=lambda x,y,w,h,n:''.join(R(x+i*w,y,w-1,h,W,1.5) for i in range(n))+''.join(R(x+i*w+w-w*.32,y,w*.6,h*.6,K,1) for i in range(n-1) if i%7 not in(2,6))
S={'piano':R(4,12,56,40,'#b3412f',7,O())+R(4,12,56,12,'#d9604a',6)+key(8,28,8.1,20,6)+C(12,18,2,SUN)+C(18,18,2,SUN),
 'carillon':R(9,28,46,28,'#ff8fd0',6,O())+R(9,40,46,5,'#d95fa6')+P('M7 28L12 8H52L57 28Z','#ffc0e4',O())+R(20,18,24,7,SUN,3)+''.join(R(21+i*4.6,18,1.6,7,'#b67d10') for i in range(5))+L('M55 44H61V36',K,6)+L('M55 44H61V36','#c9b4e8',2.6)+C(61,35,3.4,SUN,O(2)),
 'chitarra':G(32,32,1,L('M0 0V-30',K,10)+P('M-9 -3Q-16 -4 -14 5Q-13 9 -17 13Q-21 26 0 27Q21 26 17 13Q13 9 14 5Q16 -4 9 -3Q0 0 -9 -3Z','#e8944a',O())+L('M0 4V-28','#7a4526',5.5)+R(-5,-34,10,9,'#7a4526',2,O(3))+C(0,8,5.5,K)+R(-7,17,14,3.4,'#7a4526',1)+L('M-1.4 17V-26M1.4 17V-26','#fff3dc',.9),40),
 'flauto':G(32,32,1,R(-29,-6,58,12,'#fff0c9',6,O())+R(-29,-6,14,12,'#e8b04a',5)+R(12,-6,4,12,'#e8b04a')+''.join(C(-8+i*7.5,0,2.3,K) for i in range(3))+C(21,0,2.3,K)+R(-23,-3,6,3,K,1),-38),
 'tromba':P('M40 26Q52 24 60 12V48Q52 38 40 36Z',SUN,O())+L('M6 31H42',K,11)+L('M22 31H16Q9 31 9 40T17 49H34Q42 49 42 40T34 31',K,10)+L('M22 31H16Q9 31 9 40T17 49H34Q42 49 42 40T34 31','#e8a92c',4.6)+L('M6 31H44',SUN,5.4)+R(2,26,5,10,'#e8a92c',2,O(2.5))+''.join(R(17+i*7,17,5,14,W,2,O(2.5)) for i in range(3)),
 'violino':G(30,34,1,L('M0 0V-31',K,8.5)+P('M-8 -10Q-14 -10 -13 -2Q-8 1 -13 5Q-19 21 0 23Q19 21 13 5Q8 1 13 -2Q14 -10 8 -10Q0 -7 -8 -10Z','#c9573a',O())+L('M0 14V-29',K,4.6)+C(0,-31,4,K)+L('M-6 0Q-3 4 -6 8M6 0Q3 4 6 8',K,1.8)+R(-5,9,10,2.4,'#fff3dc',1),32)+L('M12 58L58 26',K,5.5)+L('M12 58L58 26','#f0d9b0',2),
 'xilofono':L('M6 20L58 12M6 46L58 54',K,7)+L('M6 20L58 12M6 46L58 54','#7a4526',3)+''.join(R(7+i*10.4,11+i*3,9,44-i*6,c,3,O(3)) for i,c in enumerate(('#ff6b63','#ff9d4d','#ffd45c','#8fdc5a','#6fd3ff')))+L('M30 60L50 34',K,5)+L('M30 60L50 34','#f0d9b0',2.2)+C(51,32,5,'#ff8fd0',O(3)),
 'gatto':P('M10 34L9 8L24 17Q32 14 40 17L55 8L54 34Q54 56 32 57Q10 56 10 34Z','#8d86a8',O())+P('M13 14L14 26L21 19ZM51 14L50 26L43 19Z','#ff9cc0')+L('M19 32Q23 27 27 32M37 32Q41 27 45 32',K,3)+P('M28 38H36L32 42Z','#ff6b9a')+E(32,48,5,6,'#8d1f3f',O(2))+L('M16 42L4 40M16 46L5 49M48 42L60 40M48 46L59 49',K,2)}
for n,b in S.items(): svg('s_'+n,64,64,b)
for n,b in S.items():
    if n!='gatto': svg('g_'+n,96,96,G(0,0,1.5,b))      # the same, larger, for the stage
# bass and drums, on the same 170 x 190 as the animals
svg('basso',170,190,L('M110 112L128 20',K,12)+G(98,146,1.0,P('M-19 -34Q-33 -32 -28 -14Q-20 -6 -30 4Q-42 40 0 42Q42 40 30 4Q20 -6 28 -14Q33 -32 19 -34Q0 -26 -19 -34Z','#c9573a',O())+R(-3.500,-60,7,82,K,3)+L('M-12 -10Q-7 -3 -12 4M12 -10Q7 -3 12 4',K,2.6)+R(-10,12,20,4,'#fff3dc',1.5)+L('M-1.500 14V-60M1.500 14V-60','#fff3dc',1),12)+L('M110 112L126 28','#4a2467',5)+C(128,18,7,'#4a2467',O(4))+L('M52 150L118 136',K,6)+L('M52 150L118 136','#f0d9b0',2.4)+C(52,150,7,'#b0764a',O(4)))
cym=lambda x,y:L(f'M{x} {y}V182',K,5)+L(f'M{x} {y}V182','#c9b4e8',2)+E(x,y,22,6,SUN,O(4))+E(x,y-2,6,3,'#fff0b0')
svg('batteria',170,190,cym(25,116)+cym(146,112)+R(38,128,32,24,'#ff6b81',4,O())+E(54,128,16,6,W,O(4))+R(100,128,32,24,'#ff6b81',4,O())+E(116,128,16,6,W,O(4))+C(85,158,29,'#d3405e',O())+C(85,158,23,'#fff3e6')+P('M85 144L89 153L99 154L91.500 160.500L94 170L85 165L76 170L78.500 160.500L71 154L81 153Z',SUN))

# ---- small signs: white, 26 x 24 (dark ones are made from them)
I={'play':P('M8 4L22 12L8 20Z',W,f'stroke="{W}" stroke-width="3" stroke-linejoin="round"'),'stop':R(5,4,16,16,W,3),
 'ripeti':L('M20 8A8 8 0 1 0 21 14M21 3V9H15',W,3),
 'dado':P('M4 3h18v18h-18Z',W,f'stroke="{W}" stroke-width="2" stroke-linejoin="round"')+''.join(C(x,y,2.2,'#7d4fa3') for x,y in((8,7),(18,7),(13,12),(8,17),(18,17))),
 'magia':L('M4 21L15 10',W,3.6)+P('M18 1L19.500 5.500L24 7L19.500 8.500L18 13L16.500 8.500L12 7L16.500 5.500Z',W)+C(7,7,1.6,W)+C(22,17,1.8,W),
 'copia':R(9,2,13,14,'none',2.5,f'stroke="{W}" stroke-width="2.6"')+R(4,8,13,14,W,2.5),
 'togli':R(3,5,20,14,'none',3,f'stroke="{W}" stroke-width="2.6"')+L('M9 12H17',W,3),
 'cestino':L('M4 6H22M10 6V3H16V6M6 6L7.500 21H18.500L20 6M11 11V17M15 11V17',W,2.4),
 'concerto':P('M3 3H23V7H3Z',W)+P('M3 7Q11 9 5 21H3ZM23 7Q15 9 21 21H23Z',W)+C(13,13,3,W)+P('M8.500 22Q8.500 17 13 17T17.500 22Z',W),
 'lumaca':C(11,12,7,'none',f'stroke="{W}" stroke-width="2.6"')+C(11,12,2.4,W)+L('M3 20H20Q23 20 23 15V11M23 11L25 7M23 11L20 7',W,2.6),
 'coniglio':E(10,16,7,5.500,W)+C(18,12,4.600,W)+E(15,5,2,5,W,'transform="rotate(-20 15 5)"')+E(20,4.500,2,5,W,'transform="rotate(8 20 4.500)"')+C(3.500,14,2.400,W)+R(8,19,9,3,W,1.5),
 'tamburo':E(13,9,10,4.500,'none',f'stroke="{W}" stroke-width="2.4"')+L('M3 9V17Q6 21.500 13 21.500T23 17V9',W,2.4)+L('M4 1L12 8M22 1L14 8',W,2.2),
 'accordi':''.join(E(x,y,4,3.200,W,f'transform="rotate(-20 {x} {y})"') for x,y in((9,20),(9,14),(9,8)))+L('M12.500 19V2Q18 3 18 8',W,2.4),
 'matita':P('M4 21L6 14L17 3L22 8L11 19Z',W)+L('M14.500 5.500L19.500 10.500','#59237c',1.8),
 'si':L('M5 12L11 18L21 6',W,4),'no':L('M7 6L19 18M19 6L7 18',W,4),
 'sole':C(12,12,5.500,K)+L('M12 2V4M12 20V22M2 12H4M20 12H22M5 5L6.400 6.400M17.600 17.600L19 19M19 5L17.600 6.400M5 19L6.400 17.600',K,2.4),
 'pioggia':P('M6 14Q1 14 2 9.500Q3 6 7 7Q8 2 13 3Q17 4 17 8Q22 8 21 12Q20 14 18 14Z',K)+L('M7 17L6 20M12 17L11 20M17 17L16 20',K,2.4),
 'fumetto':P('M4 3H22Q24 3 24 5V14Q24 16 22 16H13L7 22V16H4Q2 16 2 14V5Q2 3 4 3Z',W)+L('M7 8H19M7 12H15','#59237c',2)}
for n,b in I.items(): svg('i_'+n,26 if n not in('sole','pioggia') else 24,24,b)
svg('nota',28,34,E(10,26,8.500,6.500,W,f'transform="rotate(-20 10 26)" {O(3)}')+L('M17 24V5Q25 7 25 15',K,6.500)+L('M17 24V5Q25 7 25 15',W,3.4)+E(10,26,8.500,6.500,W,'transform="rotate(-20 10 26)"'))

# ---- the four cards of the first screen, 160 x 104
CC=['#ff6b63','#ff9d4d','#ffd45c','#8fdc5a','#6fd3ff','#b9a2ff','#ff8fd0']
bar=lambda x,y,w,c:R(x,y,w,11,c,5)
bg=R(4,4,152,96,'#2a0b40',14)
grid=''.join(R(14+i*17,14+j*15,14,12,'#4a2169',3) for i in range(8) for j in range(5))
svg('c0',160,104,bg+grid+''.join(R(14+x*17,14+y*15,n*17-3,12,CC[c],4) for x,y,n,c in((0,4,1,0),(1,3,1,1),(2,2,2,2),(4,3,1,1),(5,1,1,4),(6,0,2,5)))+G(118,56,1.5,I['matita'].replace('#59237c',K).replace(f'fill="{W}"',f'fill="{SUN}" {O(3)}')))
svg('c1',160,104,bg+''.join(C(32,24+i*28,10,'#5fd08a' if i<2 else '#6b3490')+(L(f'M27 {24+i*28}L31 {28+i*28}L37 {19+i*28}',W,3.4) if i<2 else '')+R(50,19+i*28,(62,48,56)[i],10,CC[(4,1,5)[i]],5) for i in range(3))+P('M132 26L137 38L150 39L140 47.500L143 60L132 53L121 60L124 47.500L114 39L127 38Z',SUN,O(4)))
svg('c2',160,104,bg+grid+''.join(R(14+x*17,14+y*15,n*17-3,12,CC[c],4) for x,y,n,c in((0,4,1,0),(1,2,2,2),(5,2,1,2),(6,1,2,4)))+R(63,10,36,80,'#8f63b8',7,f'stroke="{SUN}" stroke-width="3" stroke-dasharray="7 5"')+f'<text x="81" y="65" text-anchor="middle" font-family="Rubik" font-weight="700" font-size="42" fill="{SUN}">?</text>')
disc_=C(62,52,38,K)+C(62,52,35,'#4b4460')+''.join(C(62,52,r,'none','stroke="#6a6284" stroke-width="1.6"') for r in(30,25,20))+C(62,52,14,'#ff6b63')+C(62,52,3.500,K)
svg('c3',160,104,bg+disc_+L('M118 22V40L92 62',K,8)+L('M118 22V40L92 62','#c9b4e8',4)+C(118,20,8,SUN,O(4))+G(124,56,1.05,E(10,26,8.500,6.500,'#6fd3ff','transform="rotate(-20 10 26)"')+L('M17 24V5Q25 7 25 15','#6fd3ff',3.6)))

# ---- the stage, 800 x 480
q=random.Random(4)
fold=lambda x,w,h:P(f'M{x} 0H{x+w}Q{x+w+3} {h/2} {x+w-2} {h}Q{x+w/2} {h+8} {x+2} {h}Q{x-2} {h/2} {x} 0Z','#b3264f')+P(f'M{x+w*.58} 0H{x+w}Q{x+w+3} {h/2} {x+w-2} {h}Q{x+w*.8} {h+6} {x+w*.6} {h+4}Z','#8d1a3f')
st=R(0,0,800,480,'#4a2169')+E(400,300,470,250,'#6b3490')+E(400,320,330,200,'#8450ad','opacity=".7"')
st+=''.join(P('M0 -7L1.800 -1.800L7 0L1.800 1.800L0 7L-1.800 1.800L-7 0L-1.800 -1.800Z',SUN,f'opacity="{q.uniform(.35,.9):.2f}" transform="translate({q.uniform(90,710):.0f} {q.uniform(78,170):.0f}) scale({q.uniform(.4,1):.2f})"') for _ in range(26))
st+=''.join(P(f'M{x} 60L{a} 372H{b}Z','#fff0b0','opacity=".09"') for x,a,b in((180,20,240),(330,200,420),(470,390,620),(620,570,790)))
st+=P('M0 352Q400 318 800 352V480H0Z','#c98a4b')+''.join(L(f'M{400+(x-400)*.86:.0f} 340L{x} 400','#a96f38',2) for x in range(-60,880,72))+P('M0 352Q400 318 800 352','none',f'stroke="#e6b071" stroke-width="4"')
st+=''.join(E(x,y,72,9,K,'opacity=".28"') for x,y in((118,382),(686,382),(306,362),(498,362)))
st+=R(0,392,800,88,K)+R(0,392,800,6,'#8a5531')+''.join(C(x,395,6,SUN)+C(x,395,10,SUN,'opacity=".25"') for x in range(40,800,80))
st+=''.join(fold(x,24,392) for x in(0,20))+''.join(fold(x,24,392) for x in(756,776))
st+=''.join(P(f'M{x} 60H{x+100}Q{x+96} 84 {x+50} 86Q{x+4} 84 {x} 60Z','#b3264f' if i%2 else '#c9305c') for i,x in enumerate(range(0,800,100)))+R(0,0,800,64,K)+R(0,60,800,5,SUN)
svg('palco',800,480,st)
svg('moon',120,120,'<clipPath id="mo"><circle cx="60" cy="60" r="56"/></clipPath>'+C(60,60,56,'#f1e8fb')+P('M99.6 20.4A56 56 0 0 1 20.4 99.6A70 70 0 0 0 99.6 20.4Z','#cdb8e4')+'<g clip-path="url(#mo)">'+G(-6,28,.72,animal(0,1))+'</g>'+G(76,12,1.1,E(10,26,8.500,6.500,'#ff5d8f',f'transform="rotate(-20 10 26)" {O(4)}')+L('M17 24V5Q25 7 25 15',K,7)+L('M17 24V5Q25 7 25 15','#ff5d8f',3.4)))
if __name__=='__main__':
    F=os.path.realpath('fonts' if os.path.isdir('fonts') else 'fonts')
    H=['<style>@font-face{font-family:Rubik;font-weight:700;src:url(file://%s/Rubik-Bold.ttf)}svg{display:block}body{margin:0;background:transparent}</style>'%F]
    x=y=rowh=0; pos=[]
    for n,a,h,b in sp:
        if x+a>1000: x=0; y+=rowh+4; rowh=0
        H.append(f'<div style="position:absolute;left:{x}px;top:{y}px;width:{a}px;height:{h}px;overflow:hidden">{b}</div>'); pos.append((n,x,y,a,h)); x+=a+4; rowh=max(rowh,h)
    open('/tmp/canzoni.html','w').write('<!doctype html><meta charset=utf-8>'+''.join(H))
    subprocess.run(['google-chrome','--headless','--no-sandbox','--disable-gpu','--hide-scrollbars','--allow-file-access-from-files','--default-background-color=00000000',f'--window-size=1000,{y+rowh}','--virtual-time-budget=3000','--screenshot=/tmp/canzoni.png','file:///tmp/canzoni.html'],stderr=subprocess.DEVNULL,check=True,timeout=60)
    im=Image.open('/tmp/canzoni.png').convert('RGBA')
    for n,x,y,a,h in pos: im.crop((x,y,x+a,y+h)).save(f'{OUT}/canzoni_{n}.png',optimize=True)
    print(len(pos),'pictures')
