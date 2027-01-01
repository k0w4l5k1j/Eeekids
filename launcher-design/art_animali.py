# Draws the pictures of the app "Animali" (all named animali_*). Every shape is made here and in animali_disegni.py, no outside pictures.
# usage: art_animali.py [folder], default ../vm/system/base/art. Needs Python 3 with Pillow and Google Chrome; the Rubik letters come from fonts.
import os,re,random,subprocess,sys,tempfile
from concurrent.futures import ThreadPoolExecutor
from PIL import Image
from animali_disegni import *
HERE=os.path.dirname(os.path.abspath(__file__)); OUT=os.path.abspath(sys.argv[1] if len(sys.argv)>1 else HERE+'/../vm/system/base/art'); FONTS=os.path.abspath(HERE+'/fonts')
DATA=open(HERE+'/../vm/system/base/animali_dati.h').read()
SP=[(f.__name__,int(h)) for f,h in zip(ALL,re.findall(r'(\d+), (?:STAND|WALK|PEEK|SWIM|RISE),',DATA))]; assert len(SP)==36
sheets=[[]]                                         # (name, w, h, svg, opaque)
def svg(n,w,h,b,vb=None,solid=False,new=False):
    if new or sum(q[1]*q[2] for q in sheets[-1])>2200000: sheets.append([])
    sheets[-1].append((n,w,h,f'<svg width="{w}" height="{h}" viewBox="{vb or f"0 0 {w} {h}"}">{b}</svg>',solid))
rnd=random.Random(5)
# ---------------------------------------------------------------- landscapes, 1600 x 362
def bands(cs,y0,y1,x=0,w=1600): h=(y1-y0)/len(cs); return ''.join(R(x,y0+i*h,w,h+1,c) for i,c in enumerate(cs))
def hill(pts,c): return P('M'+pts+'V362H0Z',c)
def cloud(x,y,k,c=W): return M(x,y,k,P('M26 78A20 20 0 0 1 22 39A27 27 0 0 1 72 34A22 22 0 0 1 76 78Z',c))
def tuft(x,y,c,k=1): return M(x,y,k,L('M0 0Q-3 -10 -9 -14M0 0V-18M0 0Q3 -10 9 -14',c,3))
def acacia(x,y,k): return M(x,y,k,P('M-7 0C-5 -40 -4 -60 -22 -92L-14 -96L0 -66L18 -100L26 -96C8 -58 8 -40 9 0Z','#7a4a2b')+E(0,-112,84,24,'#6f9a45')+E(-34,-124,42,18,'#83b04f')+E(34,-126,46,18,'#83b04f')+E(0,-104,60,12,'#59803a'))
def pine(x,y,k,c='#1f7a55',d='#17614a'): return M(x,y,k,R(-6,-16,12,18,'#6b431c')+P('M0 -112L26 -70H-26ZM0 -88L36 -40H-36ZM0 -60L46 -10H-46Z',c)+P('M0 -112L26 -70H0ZM0 -70L36 -40H0ZM0 -40L46 -10H0Z',d))
def tree(x,y,k,a='#4fa35a',b='#3f8a4c',e='#6cbf6a'): return M(x,y,k,P('M-9 0C-6 -40 -7 -60 -7 -90H7C7 -60 6 -40 11 0Z','#7a5230')+C(-28,-100,34,b)+C(28,-100,34,b)+C(0,-128,40,a)+C(-14,-138,18,e,'opacity=".6"'))
def flower(x,y,c,k=1): return M(x,y,k,L('M0 0V-12','#2f7d45',2.6)+''.join(C(4.6*math.cos(i*1.257),-15+4.6*math.sin(i*1.257),3.6,c) for i in range(5))+C(0,-15,2.8,'#ffc52b'))
def sign(x,y,t,u):
    w=max(len(t)*13,len(u)*8.4)+30
    return R(x-5,y-30,10,42,'#7a4a2b')+R(x-w/2,y-82,w,54,'#8a5a2b',9)+R(x-w/2+4,y-78,w-8,46,'#f7e6c4',6)+f'<text x="{x}" y="{y-58}" text-anchor="middle" font-family="Rubik" font-weight="700" font-size="18" fill="{K}">{t}</text><text x="{x}" y="{y-40}" text-anchor="middle" font-family="RubikM" font-weight="500" font-size="14" fill="#6b4a7a">{u}</text>'
S={}
S['savana']=bands(['#ffd98a','#ffdf9c','#ffe6ae','#ffedc4'],0,210)+C(520,84,44,'#fff6d6')+C(520,84,34,'#ffc83f')+hill('0 190Q180 150 380 186T780 172T1200 182T1600 160','#e8b867')+''.join(acacia(x,y,k) for x,y,k in((1180,196,.45),(1530,190,.5),(420,196,.4),(60,196,.42)))+hill('0 214Q300 190 620 214T1180 206T1600 214','#dca54f')+acacia(790,262,1.45)+acacia(1490,250,1.05)+hill('0 262Q260 240 560 262T1120 250T1600 262','#cf9440')+E(1180,280,120,15,'#79c0dc')+E(1180,277,104,10,'#a5dcee')+hill('0 330Q300 308 700 330T1600 322','#c2852f')+''.join(tuft(rnd.randint(0,1600),y,c) for y,c in [(rnd.choice((232,250,268,300,316,350)),rnd.choice(('#b9812f','#e6bb62','#a06d22'))) for _ in range(70)])+M(1560,330,1,P('M-40 0Q-34 -30 -8 -28Q20 -30 30 0Z','#a08a78')+P('M-26 -18Q-14 -28 4 -26Q-6 -18 -26 -18Z','#c3b1a0'))
def trunk(x,w,c='#7a5230',d='#61401f'): return P(f'M{x} -5H{x+w}C{x+w-4} 120 {x+w+2} 220 {x+w+16} 300H{x-16}C{x-2} 220 {x+4} 120 {x} -5Z',c)+P(f'M{x+w*.65} -5H{x+w}C{x+w-4} 120 {x+w+2} 220 {x+w+16} 300H{x+w*.7}Z',d)+''.join(L(f'M{x+w*.3} {40+i*52}q4 12 0 24',d,3) for i in range(4))
S['bosco']=bands(['#cfeedd','#bfe6cf','#aedcc0'],0,230)+''.join(R(x,0,w,240,'#8fc4a6') for x,w in[(rnd.randint(0,1590),rnd.randint(10,22)) for _ in range(26)])+hill('0 220Q200 196 420 218T900 206T1600 222','#7dbb86')+''.join(tree(x,232,k,'#5fae78','#529c6b','#7fc48f') for x,k in((60,.8),(420,.9),(640,.75),(760,.85),(960,.9),(1200,.8),(1580,.9)))+hill('0 252Q300 230 640 252T1240 240T1600 250','#6cae5b')+L('M236 164Q300 146 384 154','#7a5230',14)+L('M1170 186Q1120 176 1030 180','#7a5230',12)+trunk(196,46)+trunk(1160,52)+P('M1410 300C1404 220 1450 176 1510 178C1572 180 1610 230 1606 300Z','#8d8798')+P('M1430 236Q1460 188 1510 186Q1480 210 1474 236Z','#aaa4b6')+P('M1470 300C1468 244 1490 222 1516 222C1544 222 1564 250 1562 300Z','#3a3048')+''.join(P(f'M{x} -10Q{x+60} {60+(i%3)*18} {x+130} -10Z',c) for i,(x,c) in enumerate([(j*96-40,('#4fa35a','#3f8a4c','#5fb068')[j%3]) for j in range(18)]))+hill('0 304Q260 286 620 304T1200 296T1600 306','#579a49')+''.join(flower(rnd.randint(0,1600),rnd.randint(300,356),rnd.choice(('#ff8fd0',W,'#ffd45c','#b69cff'))) for _ in range(26))+''.join(tuft(rnd.randint(0,1600),rnd.randint(262,358),rnd.choice(('#3f8a3a','#7cc062'))) for _ in range(50))+''.join(M(x,y,1,R(-4,-12,8,14,'#f7e6c4',3)+P('M-13 -11C-13 -27 13 -27 13 -11Z','#e2452f')+C(-5,-17,2.2,W)+C(4,-20,2.2,W)+C(6,-14,1.8,W)) for x,y in((400,340),(425,350),(700,332),(1240,342)))
def coral(x,y,k,c): return M(x,y,k,L('M0 0V-34M0 -12Q-20 -18 -20 -40M0 -20Q18 -26 18 -48M-20 -28Q-32 -32 -32 -44M0 -34Q-6 -44 -6 -56',c,8))
def weed(x,y,h,c): return L(f'M{x} {y}Q{x-14} {y-h*.3:.0f} {x} {y-h*.5:.0f}T{x} {y-h}',c,9)
S['mare']=bands(['#57c8ee','#45b8e4','#35a8da','#2a98cd','#2289bf','#1c7ab0','#186ca0'],0,362)+R(0,0,1600,16,'#bfe9fb')+P('M0 16'+''.join(f'Q{i*40+20} {6 if i%2 else 26} {i*40+40} 16' for i in range(40))+'V0H0Z','#d9f3ff')+''.join(P(f'M{x} 0L{x-90} 362H{x+30}L{x+70} 0Z',W,'opacity=".07"') for x in range(100,1600,260))+hill('0 292Q200 262 460 296T960 284T1600 268','#1a6390')+hill('0 330Q260 300 560 326T1100 316T1600 306','#ecd391')+hill('0 350Q400 330 800 350T1600 340','#dcbd74')+''.join(weed(x,y,h,c) for x,y,h,c in((30,340,110,'#2a9a55'),(56,344,150,'#3cb468'),(84,344,90,'#2a9a55'),(420,336,120,'#3cb468'),(446,338,80,'#2a9a55'),(1040,330,110,'#2a9a55'),(1064,332,150,'#3cb468'),(1580,322,130,'#2a9a55')))+coral(260,336,1.1,'#ff7a8c')+coral(640,336,.9,'#ffb23f')+coral(1170,326,1.2,'#c77dff')+coral(1320,322,1,'#ff7a8c')+M(330,346,.34,P('M50 6L63 36L95 39L71 60L78 92L50 75L22 92L29 60L5 39L37 36Z','#ff7a3d'))+''.join(C(rnd.randint(0,1600),rnd.randint(30,290),rnd.choice((3,4,6)),W,'opacity=".35"') for _ in range(40))
def berg(x,y,k): return M(x,y,k,P('M-90 0L-70 -60L-30 -96L10 -70L40 -110L84 -40L100 0Z','#d8eefc')+P('M40 -110L84 -40L100 0H50L30 -50Z','#a9cfec')+P('M-30 -96L10 -70L0 0H-40Z','#bfdff5'))
S['ghiacci']=bands(['#23336e','#2f4a8a','#4a6fae','#7fa3d1'],0,214,0,800)+bands(['#a9d6f5','#bfe2f9','#d3edfb','#e4f5fd'],0,214,800,800)+''.join(C(rnd.randint(4,790),rnd.randint(4,110),rnd.choice((1,1.5,2)),W) for _ in range(60))+P('M0 70Q150 10 330 70T760 40V80Q560 130 350 110T0 120Z','#6ff0c0','opacity=".45"')+P('M60 50Q260 20 420 66T780 70V92Q600 116 400 92T60 84Z','#b9ffd9','opacity=".4"')+C(1480,66,32,'#fff1a8')+cloud(1100,-6,.8)+cloud(1300,20,.5)+berg(120,206,1)+berg(420,206,.8)+berg(690,206,1.1)+berg(1080,206,1.3)+berg(1340,206,.9)+berg(1560,206,1.2)+R(0,200,1600,30,'#4c93c9')+P('M0 216Q200 200 420 214T780 212L800 232L820 210Q1000 200 1240 212T1600 208V282H0Z','#f3f8fd')+P('M0 262Q240 248 500 262T800 256T1160 262T1600 256V282H0Z','#d5e6f5')+P('M0 278'+''.join(f'Q{i*50+25} {270 if i%2 else 286} {i*50+50} 278' for i in range(32))+'V362H0Z','#3f89c4')+R(0,300,1600,62,'#3478b2')+''.join(L(f'M{x} {y}q12 -6 24 0t24 0','#7fbbe3',3) for x,y in[(rnd.randint(0,1550),rnd.randint(290,350)) for _ in range(44)])+R(797,0,6,214,W,3,'opacity=".7"')
def fern(x,y,k,c,d): return M(x,y,k,''.join(L(f'M0 0Q{a*.5} {-50+abs(a)*.2} {a} {-46+abs(a)*.5}',c if i%2 else d,7) for i,a in enumerate((-52,-30,-8,14,36,54))))
def bigleaf(x,y,k,a,c,d): return f'<g transform="translate({x} {y})rotate({a})scale({k})">'+P('M0 0C-34 -26 -34 -80 0 -116C34 -80 34 -26 0 0Z',c)+L('M0 0V-104M0 -30L-18 -46M0 -30L18 -46M0 -58L-18 -74M0 -58L18 -74',d,3)+'</g>'
S['amazzonia']=bands(['#1f7a5a','#268a62','#33996b','#45a874'],0,250)+''.join(R(x,0,w,250,'#1c6d50') for x,w in[(rnd.randint(0,1590),rnd.randint(14,30)) for _ in range(22)])+''.join(bigleaf(x,y,1,a,c,'#17583f') for x,y,a,c in[(rnd.randint(0,1600),rnd.randint(120,240),rnd.randint(-60,60),rnd.choice(('#2f9a63','#277f56'))) for _ in range(24)])+hill('0 232Q240 212 500 236T1000 226T1600 236','#3f9a4c')+trunk(110,50,'#6a4a35','#533726')+trunk(706,56,'#6a4a35','#533726')+trunk(1500,60,'#6a4a35','#533726')+L('M140 60Q300 40 470 62','#6a4a35',16)+L('M740 168Q800 158 860 160','#6a4a35',12)+''.join(L(f'M{x} -5Q{x+30} {h} {x+70} -5','#2f7d45',5) for x,h in((200,120),(420,90),(900,150),(980,110),(1240,140),(1330,90)))+hill('0 292Q260 270 560 290T900 284Q960 300 960 300H1310Q1400 280 1600 290','#357f3f')+P('M940 292Q1130 276 1300 294L1360 362H880Z','#8a6b45')+P('M960 304Q1130 290 1284 304L1330 362H912Z','#5fa3b8')+''.join(L(f'M{x} {y}q12 -5 24 0t24 0','#9fd3df',3) for x,y in((990,316),(1180,318),(940,344),(1220,346)))+hill('0 344Q240 328 520 344T880 352H1350Q1480 330 1600 344','#2c6c36')+''.join(fern(x,y,k,'#4fae58','#3c9148') for x,y,k in((30,270,.8),(420,276,.8),(480,356,.7),(800,300,.9),(1450,296,.8),(1590,350,.9)))+''.join(flower(x,y,c,1.3) for x,y,c in((180,336,'#ff5a9c'),(210,350,'#ff5a9c'),(740,340,'#ffb23f'),(770,352,'#ffb23f'),(1540,340,'#e27dff')))+M(700,336,.9,P('M-34 0C-30 -50 -20 -74 -4 -80C16 -74 26 -40 34 0Z','#a8643a')+P('M8 -76C22 -60 28 -30 34 0H12Z','#8a4d2a')+C(-8,-30,5,K)+C(10,-50,4,K))
def cyc(x,y,k): return M(x,y,k,R(-10,-56,20,58,'#7a5a3a',5)+''.join(L(f'M-8 {-12-i*14}h16','#5f4428',3) for i in range(4))+''.join(L(f'M0 -56Q{a*.6:.0f} {-104+abs(a)*.3:.0f} {a} {-62+abs(a)*.2:.0f}',c,9) for a,c in((-70,'#3c8a4a'),(70,'#3c8a4a'),(-46,'#52a55c'),(46,'#52a55c'),(-16,'#3c8a4a'),(18,'#52a55c'))))
def arau(x,y,k): return M(x,y,k,P('M-8 0L-5 -190H5L8 0Z','#7a5a3a')+''.join(E(dx,-190+dy,w,15,c) for dx,dy,w,c in((-34,20,36,'#2f7a4e'),(34,14,38,'#2f7a4e'),(-24,-8,34,'#3f9460'),(26,-14,34,'#3f9460'),(0,-32,30,'#52a872'))))
S['dinosauri']=bands(['#f6c99a','#f9d5ad','#fbe0c0','#fdebd4'],0,230,0,800)+bands(['#9fd3ea','#b4deef','#c9e9f4','#def3f9'],0,230,800,800)+C(120,60,30,'#fff3cf')+P('M1240 226L1330 96H1376L1476 226Z','#8d6b7a')+P('M1356 96H1376L1476 226H1400Z','#745462')+P('M1330 96H1376L1384 122L1366 112L1352 132L1340 112L1318 116Z','#ff7a3d')+cloud(1330,20,.7,'#b9a9b8')+cloud(1370,-10,.9,'#cbbdca')+hill('0 206Q200 170 420 204T800 190T1240 206T1600 186','#b9c98a')+''.join(arau(x,226,k) for x,k in((60,.8),(400,1),(660,.8),(740,.9)))+hill('0 236Q300 214 640 236T1200 226T1600 238','#94b868')+''.join(cyc(x,y,k) for x,y,k in((40,286,.9),(430,270,.9),(720,280,1),(1040,262,.8),(1540,272,1)))+''.join(tree(x,250,k,'#6cae5b','#5c9a4d','#8cc97a') for x,k in((890,.8),(1300,.7)))+hill('0 292Q260 268 600 292T1160 280T1600 294','#7aa552')+hill('0 344Q300 326 700 344T1600 340','#668f42')+''.join(fern(x,y,k,'#5a9a3f','#4a8534') for x,y,k in((330,350,.6),(480,298,.6),(770,358,.8),(1290,300,.6),(1590,356,.8)))+''.join(flower(x,y,c,1.2) for x,y,c in((850,310,'#ff8fd0'),(1070,352,W),(1100,346,'#ff8fd0'),(1330,350,'#ffd45c'),(1520,350,W)))+R(797,0,6,300,W,3,'opacity=".7"')
HN=list(S)
SIGN={'ghiacci':sign(686,232,'ARTIDE','Polo Nord')+sign(1086,226,'ANTARTIDE','Polo Sud'),'dinosauri':sign(520,214,'GIURASSICO','150 milioni di anni fa')+sign(950,160,'CRETACEO','da 85 a 66 milioni di anni fa')}
for n in HN: svg('fondo_'+n,1600,362,S[n]+SIGN.get(n,''),solid=True,new=True)
hero=dict(savana=(1,120,330,250),bosco=(6,925,340,150),mare=(14,150,250,150),ghiacci=(21,900,300,190),amazzonia=(25,700,250,180),dinosauri=(33,925,330,240))
for i,n in enumerate(HN):                           # the card of a place: a piece of the landscape with one animal in front
    a,x,y,h=hero[n]
    for w in 'luogo','vuoto': svg(w+'_'+n,228,116,f'<clipPath id="lc{i}"><rect width="684" height="348" rx="48"/></clipPath><g clip-path="url(#lc{i})"><g transform="scale(1.02) translate({-x} 0)">{S[n]}</g><g transform="translate({330-h*.66:.0f} {y-h}) scale({h/150:.2f})">{ALL[a](0) if w=="luogo" else ""}</g></g>','0 0 684 348',new=i==0)
# ---------------------------------------------------------------- the animals: big, and twice for the landscape. Their empty edges are cut away afterwards
for i,(n,h) in enumerate(SP):
    svg('g_'+n,340,264,ALL[i](0),'-5 -12 210 163')
for i,(n,h) in enumerate(SP):
    k=h/138; svg('s_'+n+'0',int(210*k*2),int(163*k*2),ALL[i](0),'-5 -12 210 163'); svg('s_'+n+'1',int(210*k*2),int(163*k*2),ALL[i](1),'-5 -12 210 163')
SK={'giraffa':'62 78 56 30','zebra':'50 62 56 30','giaguaro':'52 66 56 30','tartaruga':'58 50 56 30','pagliaccio':'66 56 60 32','riccio':'62 72 56 30','rana':'78 72 50 27','gufo':'74 76 52 28','anaconda':'62 88 64 34','stegosauro':'78 26 56 30'}
for n,vb in SK.items(): svg('pelle_'+n,330,177,R(-10,-20,230,200,'#f1e8fb')+[f for f in ALL if f.__name__==n][0](0),vb,solid=True)
# ---------------------------------------------------------------- things in front of animals that hide
svg('davanti_erba',250,86,''.join(L(f'M{x} 90Q{x+d*.3:.0f} {90-h*.6:.0f} {x+d} {90-h}',c,7) for x,d,h,c in[(8+i*9,rnd.randint(-14,14),rnd.randint(44,80),rnd.choice(('#a8731f','#c08a2e','#dcae4e','#8f6218'))) for i in range(27)]))
svg('davanti_termitaio',150,74,P('M4 74C10 40 34 18 60 12C96 10 128 34 146 74Z','#b0703a')+P('M84 13C112 18 134 44 146 74H100Z','#935a2b')+E(74,20,42,9,'#5f371b')+C(36,54,4,'#7a4a22')+C(110,58,5,'#7a4a22'))
svg('davanti_cespuglio',210,92,''.join(C(x,y,r,c) for x,y,r,c in((34,64,32,'#2f7d45'),(76,46,38,'#3a9150'),(126,48,40,'#2f7d45'),(174,64,34,'#3a9150'),(104,74,40,'#48a75e')))+R(0,72,210,20,'#3a9150',10)+''.join(C(x,y,4.5,'#e2452f') for x,y in((50,52),(92,36),(120,66),(160,56),(80,72),(34,74),(184,72))))
svg('davanti_scoglio',230,92,P('M4 92C6 62 30 42 62 44C82 14 134 10 154 40C190 36 220 58 226 92Z','#7a6f8e')+P('M154 40C190 36 220 58 226 92H150C160 74 162 56 154 40Z','#64597a')+P('M62 44C82 14 120 14 134 24C108 26 92 36 84 54Z','#9d93b0')+E(60,72,12,7,'#64597a')+E(118,64,9,5,'#64597a')+L('M186 58Q178 40 190 28M196 60Q198 44 208 38','#ff7a8c',7))
svg('davanti_anemone',170,74,'<g transform="translate(10 0)">'+''.join(L(f'M{75+(i-6)*8} 72Q{75+(i-6)*13} 44 {75+(i-6)*11+(-1)**i*5} {16+abs(i-6)*3+(i%2)*8}',('#e86fb4','#ff9bd0')[i%2],11) for i in range(13))+P('M20 74Q26 50 75 50Q124 50 130 74Z','#b8488a')+'</g>')
svg('davanti_foglie',260,110,''.join(bigleaf(x,112,k,a,c,d) for x,k,a,c,d in((50,.8,-38,'#3f9f55','#2a7a3f'),(210,.8,38,'#3f9f55','#2a7a3f'),(88,.78,-16,'#55b868','#378a4a'),(172,.78,16,'#55b868','#378a4a'),(130,.72,0,'#3f9f55','#2a7a3f'),(30,.55,-62,'#55b868','#378a4a'),(230,.55,62,'#55b868','#378a4a'))))
svg('davanti_felci',240,92,''.join(L(f'M{x} 92Q{x+a*.5:.0f} {34+abs(a)*.2:.0f} {x+a} {36+abs(a)*.5:.0f}',c,8) for x in(60,120,180) for a,c in((-52,'#4a8534'),(-30,'#62a645'),(-8,'#4a8534'),(14,'#62a645'),(36,'#4a8534'),(54,'#62a645')))+R(10,82,220,10,'#4a8534',5))
# ---------------------------------------------------------------- food and small things, 96 x 96
shrimp=lambda c,d:P('M74 26C46 14 18 34 22 62C24 78 38 86 52 82L50 72C40 72 36 64 36 58C38 42 56 36 74 42Z',c)+''.join(L(q,d,3) for q in('M58 24L56 40','M42 28L46 43','M28 42L39 51','M24 60L37 61','M32 77L42 70'))+C(66,32,3.4,K)+L('M74 30Q88 22 92 10M74 36Q90 34 94 24',d,2.6)+P('M48 74L62 90L42 92Z',d)
fish=lambda c,d:P('M70 48L92 28V68Z',d)+P('M6 48C18 24 54 20 76 48C54 76 18 72 6 48Z',c)+P('M6 48C18 72 54 76 76 48C56 58 26 58 6 48Z',d)+eye(22,43,4.4)+L('M38 34Q32 48 38 62',d,3)+smile(8,54,8)
ant=lambda x,y,k:M(x,y,k,L('M34 50L22 66M44 52L42 72M54 50L64 68M34 44L22 32M46 42L46 26M56 42L66 28M74 36L82 24M78 38L90 30',K,3.4)+E(22,48,18,13,'#8a3a22')+E(48,47,12,9,'#a84a2c')+C(70,44,12,'#8a3a22')+C(74,42,2.600,W))
I={'erba':''.join(L(f'M{x} 88Q{x+d*.2:.0f} {88-h*.6:.0f} {x+d} {88-h}',c,7) for x,d,h,c in((20,-10,44,'#2f8f45'),(32,-6,60,'#46b85c'),(44,2,72,'#2f8f45'),(56,8,62,'#46b85c'),(68,14,46,'#2f8f45')))+bigleaf(70,64,.5,40,'#7ed07a','#3f9a4c'),
 'carne':P('M16 58C10 34 34 14 58 18C82 22 90 46 78 62C66 78 48 68 40 78C30 84 18 74 16 58Z','#d8434f')+P('M16 58C18 74 30 84 40 78C48 68 66 78 78 62C82 56 84 50 83 44C74 58 60 56 48 60C36 66 26 68 16 58Z','#a92c3c')+C(58,38,12,W)+C(58,38,6,'#f3cfd3')+L('M26 48Q30 36 40 30','#f3a0a6',4),
 'pesce':fish('#5fb4ea','#3585c2'),'insetti':ant(2,6,.72)+M(38,44,.6,P('M50 30C24 30 16 50 18 70C20 88 36 94 50 94C64 94 80 88 82 70C84 50 76 30 50 30Z','#e2352f')+L('M50 34V92',K,4)+C(50,26,14,K)+C(34,52,7,K)+C(66,52,7,K)+C(32,74,6,K)+C(68,74,6,K)),
 'frutta':C(36,56,26,'#e2352f')+C(28,48,7,'#ff8a84')+L('M36 32Q36 22 42 16','#6b431c',4)+P('M40 24Q54 10 62 22Q52 32 40 24Z','#46b85c')+M(48,42,.5,P('M50 24C76 30 78 62 50 92C22 62 24 30 50 24Z','#b9743a')+P('M18 36C22 10 78 10 82 36Q50 48 18 36Z','#7a4a22')),
 'molluschi':M(-4,-4,.7,shrimp('#ff8f6b','#d8583a'))+M(36,40,.58,P('M50 90L8 46C10 20 32 8 50 8C68 8 90 20 92 46Z','#f3b6d0')+L('M50 88V14M50 88L28 18M50 88L72 18M50 88L14 36M50 88L86 36','#cf7fa6',4)),
 'c_erba':''.join(L(f'M{x} 88Q{x+d*.2:.0f} {88-h*.6:.0f} {x+d} {88-h}',c,8) for x,d,h,c in((18,-10,46,'#2f8f45'),(30,-8,66,'#46b85c'),(43,-2,78,'#2f8f45'),(56,6,70,'#46b85c'),(68,12,54,'#2f8f45'),(78,14,38,'#46b85c'))),
 'c_foglie':bigleaf(48,90,.72,-34,'#46b85c','#2a7a3f')+bigleaf(48,90,.72,34,'#46b85c','#2a7a3f')+bigleaf(48,92,.76,0,'#7ed07a','#3f9a4c'),
 'c_nocciole':''.join(M(x,y,.5,P('M50 26C78 30 80 66 50 92C20 66 22 30 50 26Z','#c98a4b')+P('M16 40C18 14 82 14 84 40C70 34 62 50 50 38C38 50 30 34 16 40Z','#6fae4a')) for x,y in((22,0),(-2,40),(46,40))),
 'c_alghe':weed(24,90,66,'#2a9a55')+weed(48,92,82,'#3cb468')+weed(72,90,58,'#2a9a55')+C(38,30,3,'#bfe9fb')+C(64,22,4,'#bfe9fb'),
 'c_krill':M(0,-4,.56,shrimp('#ff9d7a','#d8583a'))+M(40,16,.52,shrimp('#ffb59a','#d8583a'))+M(8,44,.52,shrimp('#ffb59a','#d8583a')),
 'c_pesce':fish('#5fb4ea','#3585c2'),'c_formiche':ant(4,-10,.8)+ant(22,28,.72),
 'c_topo':L('M22 72Q2 74 4 54Q6 44 14 46','#e29aa6',4)+P('M18 74C16 46 40 36 60 44C78 46 92 62 92 70C86 80 70 80 60 80H28C20 80 18 78 18 74Z','#9c8f9e')+C(56,40,11,'#9c8f9e')+C(56,40,6,'#e29aa6')+C(91,69,3.4,'#e29aa6')+eye(74,58,4)+L('M30 80H40M58 80H68','#e29aa6',4),
 'c_lombrico':L('M12 72Q26 40 42 62T70 58Q84 48 80 30','#d9788a',13)+L('M34 50L30 58M52 70L54 62M66 62L70 68','#b8566a',3)+C(79,28,2.4,K)+C(84,30,2.400,K)}
for n,b in I.items(): svg('cibo_'+n if n[:2]!='c_' else n,96,96,b)
# ---------------------------------------------------------------- tracks: a print points up in a 100 x 100 square; the panel shows a trail that goes right and one big print
B1='#8a5f35'; B2='#6f4824'
tip=lambda x,y,a,h=14,w=6:f'<g transform="translate({x} {y})rotate({a})">'+P(f'M{-w/2} 0L0 {-h}L{w/2} 0Z',B2)+'</g>'
toe=lambda x,y,a,b,r:f'<g transform="translate({x} {y})rotate({r})">'+E(0,0,a,b,B2)+'</g>'
IM={'leone':P('M50 52C72 52 82 72 78 82C72 92 60 86 50 86C40 86 28 92 22 82C18 72 28 52 50 52Z',B2)+toe(18,48,9,13,-24)+toe(38,28,9.5,14,-8)+toe(62,28,9.5,14,8)+toe(82,48,9,13,24),
 'volpe':P('M50 60C62 60 68 74 66 82C60 88 55 84 50 84C45 84 40 88 34 82C32 74 38 60 50 60Z',B2)+toe(29,54,7,12,-14)+toe(42,34,7,13,-4)+toe(58,34,7,13,4)+toe(71,54,7,12,14)+tip(26,41,-14,12,5)+tip(41,20,-3,13,5)+tip(59,20,3,13,5)+tip(74,41,14,12,5),
 'orso':P('M50 46C74 46 84 54 80 66C76 76 66 78 64 90C62 100 38 100 36 90C34 78 24 76 20 66C16 54 26 46 50 46Z',B2)+toe(16,42,6.5,9,-26)+toe(31,33,7,10,-12)+toe(50,29,7.5,10,0)+toe(69,33,7,10,12)+toe(84,42,6.5,9,26)+tip(11,31,-26,16,5)+tip(28,21,-10,17,5)+tip(50,17,0,17,5)+tip(72,21,10,17,5)+tip(89,31,26,16,5),
 'elefante':C(50,54,42,B2)+C(50,54,36,B1)+L('M30 40L44 50L38 66M58 36L62 52L74 56M46 76L58 70',B2,3)+''.join(E(50+40*math.sin(a),54-40*math.cos(a),8,6,B2,f'transform="rotate({math.degrees(a):.0f} {50+40*math.sin(a):.1f} {54-40*math.cos(a):.1f})"') for a in(-.7,-.25,.25,.7)),
 'zebra':P('M50 12C76 12 84 40 82 62C80 78 74 86 66 88L50 58L34 88C26 86 20 78 18 62C16 40 24 12 50 12Z',B2),
 'cervo':P('M46 12C30 22 22 48 26 78C32 90 46 88 47 78Z',B2)+P('M54 12C70 22 78 48 74 78C68 90 54 88 53 78Z',B2),
 'struzzo':P('M38 6C52 8 56 26 54 44C58 66 54 92 42 94C28 94 24 70 26 48C24 26 28 8 38 6Z',B2)+P('M72 42C82 44 82 60 76 72C70 82 58 84 56 78C58 66 62 44 72 42Z',B2),
 'gufo':''.join(L(f'M50 52L{x} {y}',B2,11) for x,y in((34,16),(66,16),(24,80),(74,84)))+C(50,52,10,B2)+tip(31,12,-22,10,6)+tip(69,12,22,10,6)+tip(20,85,-138,10,6)+tip(78,90,144,10,6),
 'scoiattolo':''.join(M(x,y,k,P('M50 50C66 50 68 70 64 92C58 98 42 98 36 92C32 70 34 50 50 50Z',B2)+''.join(toe(50+i*13,38-abs(abs(i)-2)*4,5.5,10,i*7) for i in((-2,-1,0,1,2) if k>.4 else(-1.6,-.5,.5,1.6)))) for x,y,k in((0,-4,.48),(52,-4,.48),(17,56,.34),(49,56,.34))),
 'pinguino':P('M50 92C42 84 40 70 18 34Q32 38 38 30L50 18L62 30Q68 38 82 34C60 70 58 84 50 92Z',B1)+L('M50 86L20 36M50 86V22M50 86L80 36',B2,9)+tip(16,30,-30,12,7)+tip(50,17,0,12,7)+tip(84,30,30,12,7),
 'tirannosauro':P('M50 94C40 94 34 82 34 68L14 38C12 28 24 26 30 34L41 48L42 20C44 8 56 8 58 20L59 48L70 34C76 26 88 28 86 38L66 68C66 82 60 94 50 94Z',B2)+tip(17,30,-30,16,9)+tip(50,13,0,16,10)+tip(83,30,30,16,9)}
def panel(n):
    s=f'<clipPath id="ip{n}"><rect width="360" height="176" rx="20"/></clipPath><g clip-path="url(#ip{n})">'+R(0,0,360,176,'#e6c288')+''.join(E(rnd.randint(0,360),rnd.randint(0,176),rnd.choice((2,3,5)),1.6,'#d3a968') for _ in range(50))+P('M0 0H360V10Q180 24 0 10Z','#f0d4a4')
    if n=='tartaruga':
        s+=L('M8 88H352','#c99f62',26)+''.join(P(f'M{x} {74 if u else 102}q-14 {-30 if u else 30} -34 {-38 if u else 38}q4 {24 if u else -24} 14 {40 if u else -40}Z',B2) for i in range(6) for x,u in((58+i*56,i%2),))
        return s+'</g>'
    big=IM[n]; k=.36 if n!='elefante' else .4
    for i in range(4): s+=f'<g transform="translate({24+i*48} {(64 if i%2 else 122) if n not in("scoiattolo",) else 90})rotate(90)scale({k} {k if i%2 else k})translate(-50 -50)" opacity=".85">{big if i%2 else "<g transform=%stranslate(100 0)scale(-1 1)%s>"%(chr(34),chr(34))+big+"</g>"}</g>' if n!='scoiattolo' or i<3 else ''
    return s+f'<g transform="translate(212 20)scale(1.36)">{big}</g></g>'
for n in('leone','elefante','zebra','struzzo','volpe','cervo','orso','gufo','scoiattolo','tartaruga','pinguino','tirannosauro'): svg('orma_'+n,360,176,panel(n))
# ---------------------------------------------------------------- the child and the hand that show how big an animal is; the six games; the moon
KID='#c9b4e8'
svg('bimbo',60,132,C(30,16,15,KID)+R(17,34,26,46,KID,11)+R(8,36,9,40,KID,4.5)+R(43,36,9,40,KID,4.5)+R(18,70,11,62,KID,5)+R(31,70,11,62,KID,5))
svg('mano',80,132,R(8,48,56,60,KID,20)+R(18,96,36,36,KID,8)+''.join(R(x,y,12,60,KID,6) for x,y in((8,20),(22,6),(36,4),(50,14)))+f'<g transform="rotate(38 66 80)">'+R(58,50,13,46,KID,6.5)+'</g>')
G6={'dove':P('M50 8C28 8 14 24 14 44C14 66 50 96 50 96S86 66 86 44C86 24 72 8 50 8Z','#ff7a5c')+C(50,42,18,W)+P('M38 48L50 34L62 48Z','#34b257')+R(47,46,6,8,'#7a4a26'),
 'cibo':I['frutta'],'orme':M(0,0,1,IM['volpe'].replace(B2,'#ffd45c')),
 'peso':R(46,14,8,70,'#c3cbe2',3)+R(26,82,48,10,'#c3cbe2',5)+T(-10,50,22,R(8,18,84,7,'#eef0fa',3.5)+L('M16 22L6 52M16 22L28 52M84 22L74 52M84 22L96 52','#c3cbe2',2.4)+P('M2 52H32Q28 66 17 66Q6 66 2 52Z','#ffd45c')+P('M70 52H100Q96 66 85 66Q74 66 70 52Z','#ff9d4d')),
 'ombre':M(4,14,.46,re.sub(r'fill="(?!none)[^"]*"','fill="#1d0a30"',re.sub(r'stroke="#[^"]*"','stroke="#1d0a30"',leone(0))))+'<text x="78" y="44" text-anchor="middle" font-family="Rubik" font-weight="700" font-size="44" fill="#ffd45c">?</text>',
 'catena':M(-2,30,.36,I['c_erba'])+M(30,6,.34,I['c_topo'])+M(62,30,.36,M(0,-10,.62,volpe(0)))+L('M22 24L30 16M66 16L76 26','#ffd45c',5)}
for n,b in G6.items(): svg('gioco_'+n,84,84,b,'-2 -2 104 104')
svg('moon',120,120,C(60,60,56,'#f1e8fb')+P('M99.6 20.4A56 56 0 0 1 20.4 99.6A70 70 0 0 0 99.6 20.4Z','#cdb8e4')+f'<clipPath id="mk"><circle cx="144" cy="54" r="46.5"/></clipPath><g transform="translate(-104 5) scale(1.12)"><g clip-path="url(#mk)">'+leone(0)+'</g></g>')
# ----------------------------------------------------------------
def draw(sheet):
    x=y=rowh=0; pos=[]; H=[f'<!doctype html><meta charset=utf-8><style>@font-face{{font-family:Rubik;font-weight:700;src:url(file://{FONTS}/Rubik-Bold.ttf)}}@font-face{{font-family:RubikM;font-weight:500;src:url(file://{FONTS}/Rubik-Medium.ttf)}}svg{{display:block}}body{{margin:0;background:transparent}}</style>']
    for n,w,h,b,o in sheet:
        if x+w>1700: x=0; y+=rowh+4; rowh=0
        H.append(f'<div style="position:absolute;left:{x}px;top:{y}px;width:{w}px;height:{h}px;overflow:hidden">{b}</div>'); pos.append((n,x,y,w,h,o)); x+=w+4; rowh=max(rowh,h)
    with tempfile.TemporaryDirectory() as t:
        open(t+'/a.html','w').write(''.join(H))
        subprocess.run(['google-chrome','--headless','--no-sandbox','--disable-gpu','--hide-scrollbars','--allow-file-access-from-files',f'--user-data-dir={t}/p','--default-background-color=00000000',f'--window-size=1700,{y+rowh+100}','--virtual-time-budget=3000',f'--screenshot={t}/a.png',f'file://{t}/a.html'],stderr=subprocess.DEVNULL,check=True)
        im=Image.open(t+'/a.png').convert('RGBA')
    return [(n,im.crop((x,y,x+w,y+h)),o) for n,x,y,w,h,o in pos]
def save(q):
    n,c,o=q
    if n[:2]=='s_': a,b=(PICS[n[:-1]+i].getbbox() for i in '01'); c=c.crop((min(a[0],b[0]),min(a[1],b[1]),max(a[2],b[2]),max(a[3],b[3]))); h=dict(SP)[n[2:-1]]; c=c.resize((round(c.width*h/c.height),h),Image.LANCZOS)      # both poses keep the same edges
    elif n[:2]=='g_': c=c.crop(c.getbbox())
    c=c.convert('RGB').quantize(200,dither=0) if n[:6]=='fondo_' else c.convert('RGB') if o else c
    c.save(f'{OUT}/animali_{n}.png',optimize=True); return os.path.getsize(f'{OUT}/animali_{n}.png')
if __name__=='__main__':
    os.makedirs(OUT,exist_ok=True)
    with ThreadPoolExecutor(3) as ex:
        r=sum(ex.map(draw,[s for s in sheets if s]),[]); PICS={n:c for n,c,_ in r}
        print(len(r),'pictures',sum(ex.map(save,r))//1024,'KB')
