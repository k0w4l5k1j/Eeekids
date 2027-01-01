# Previews of "Mercato" (everyday maths, 0.6.0). python3 gen.py -> 6 pictures 800x480 and tutte.png
import math,subprocess,os
from PIL import Image
here=globals().get('here') or os.path.dirname(os.path.abspath(__file__)); A='file://'+here+'/../../vm/system/base/art/'; F='file://'+here+'/../fonts/'
K='#35104f';SUN='#ffd45c'
def T(x,y,s,sz=18,c='#fff',w=700,a='start'): return f'<text x="{x}" y="{y}" font-size="{sz}" font-weight="{w}" fill="{c}" text-anchor="{a}">{s}</text>'
def R(x,y,w,h,c,r=0,t=''): return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{c}" {t}/>'
def C(x,y,r,c,t=''): return f'<circle cx="{x}" cy="{y}" r="{r}" fill="{c}" {t}/>'
def L(d,c,w,t=''): return f'<path d="{d}" fill="none" stroke="{c}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round" {t}/>'
def P(d,c,t=''): return f'<path d="{d}" fill="{c}" {t}/>'
def I(n,x,y,w,h): return f'<image href="{A}{n}.png" x="{x}" y="{y}" width="{w}" height="{h}"/>'
def G(x,y,s,b): return f'<g transform="translate({x} {y}) scale({s})">{b}</g>'
def pill(x,y,w,s,c='#fff',h=44,sz=18): return R(x,y,w,h,c,h/2)+T(x+w/2,y+h/2+6,s,sz,K,700,'middle')
def dots(n,on): return ''.join(C(610+i*22,32,8 if i==on else 6,SUN if i<=on else '#7d4fa3') for i in range(n))
def top(title,back='Indietro',n=None,on=0):
    ic=L('M37 24L29 32L37 40',K,3.5) if back=='Indietro' else L('M38 23H32V41H38M37 32H50M45 27L50 32L45 37',K,3)
    return R(20,10,118,44,'#fff',22)+ic+T(94 if back=='Esci' else 87,38,back,17,K,700,'middle')+C(168,32,22,SUN)+T(168,40,'?',22,K,700,'middle')+T(204,39,title,20)+(dots(n,on) if n else '')+I('pizzeria_moneta',734 if n else 716,20,24,24)+T(764 if n else 746,38,'36',18)
def bubble(l1,l2=''): return R(210,68,570,78,'#fff',18)+P('M212 100L196 108L212 118Z','#fff')+T(232,102 if l2 else 114,l1,19,K)+(T(232,130,l2,19,K) if l2 else '')
def stall(who,face=0): return R(0,62,194,352,'#7d4fa3')+''.join(R(i*39,62,19,352,'#74479a') for i in range(5))+C(97,180,72,'#bfe6ff')+I(f'pizzeria_c{who}_{face}',7,92,180,250)+R(0,342,194,72,'#a9632f')+R(0,338,194,10,'#f0b765')+''.join(R(i*39,62,20,26,'#2c9e4b')+R(i*39+20,62,19,26,'#fff') for i in range(5))
# money, drawn in our own style
def coin(v,r):
    s=str(v); e=v<100
    if v>=100:
        o,i=(('#f3cf5a','#d8dde8') if v==100 else ('#d8dde8','#f3cf5a')); t=C(0,0,r,'#7a6a4a')+C(0,-1,r-1.5,o)+C(0,-1,r*.68,i); lab=str(v//100); u='euro'
    else:
        o='#f3cf5a' if v>=10 else '#d98a52'; t=C(0,0,r,'#7a5a2a')+C(0,-1,r-1.5,o)+C(0,-1,r-5,'none','stroke="#fff" stroke-opacity=".45" stroke-width="1.5"'); lab=s; u='cent'
    return t+T(0,r*(.18 if r>=22 else .3),lab,r*.78,K,700,'middle')+(T(0,r*.55,u,r*.36,K,700,'middle') if r>=22 else '')
def note(v,c,d,w=92,h=50): return R(0,0,w,h,d,5)+R(2,2,w-4,h-4,c,4)+R(w*.56,8,w*.32,h-16,'#fff',12,'opacity=".45"')+T(10,h*.64,v,24,K)+T(w*.72,h*.6,'euro',11,K,700,'middle')
apple=lambda: C(0,2,15,'#d9394a')+C(-5,-2,4,'#ff8f8f')+L('M0 -12Q1 -18 6 -20','#7a4420',3)
bread=lambda: P('M-22 10Q-24 -12 0 -12Q24 -12 22 10Z','#d98f4e')+L('M-10 -6L-6 4M0 -8L4 4M10 -6L14 4','#a9632f',3)
S={}
# 1 menu
places=[('Bancarella','paghi e dai il resto',3,'#2c9e4b'),('Stazione','orari e durate',2,'#2f9df4'),('Cucina','pesi e ricette',1,'#ff8a3d'),('Giornale','grafici e medie',0,'#e23c6a'),('Luna park','che cosa è più probabile',0,'#8b5cf0'),('Il giro in città','un po’ di tutto, in più passi',0,'#16b5a8')]
def clock(r,h,m,ticks=True):
    ha=math.radians((h%12+m/60)*30);ma=math.radians(m*6)
    t=C(0,0,r,K)+C(0,0,r*.92,'#fff')
    if ticks:
        for i in range(60):
            a=math.radians(i*6);q=r*(.80 if i%5==0 else .86);t+=L(f'M{q*math.sin(a):.1f} {-q*math.cos(a):.1f}L{r*.89*math.sin(a):.1f} {-r*.89*math.cos(a):.1f}',K if i%5==0 else '#b7a3cc',3 if i%5==0 else 1.4)
        for i in range(1,13):
            a=math.radians(i*30);t+=T(round(r*.66*math.sin(a),1),round(-r*.66*math.cos(a)+6,1),str(i),18,K,700,'middle')
    return t+L(f'M0 0L{r*.42*math.sin(ha):.1f} {-r*.42*math.cos(ha):.1f}',K,r*.07)+L(f'M0 0L{r*.7*math.sin(ma):.1f} {-r*.7*math.cos(ma):.1f}','#e23c36',r*.05)+C(0,0,r*.07,K)
def wheel(r,cols,ptr=True):
    n=len(cols);t=C(0,0,r+5,K)
    for i,c in enumerate(cols):
        a,b=2*math.pi*i/n,2*math.pi*(i+1)/n;t+=P(f'M0 0L{r*math.sin(a):.1f} {-r*math.cos(a):.1f}A{r} {r} 0 {1 if n<2 else 0} 1 {r*math.sin(b):.1f} {-r*math.cos(b):.1f}Z',c,f'stroke="{K}" stroke-width="2"')
    return t+C(0,0,r*.14,'#fff')+(P(f'M-11 {-r-16}H11L0 {-r+8}Z','#fff',f'stroke="{K}" stroke-width="3" stroke-linejoin="round"') if ptr else '')
Y,V,B='#ffc52b','#8b5cf0','#2f9df4'
icon=[R(-28,-6,56,26,'#a9632f',3)+''.join(R(-30+i*12,-26,12,20,('#2c9e4b','#fff')[i%2]) for i in range(5))+C(-12,-1,7,'#d9394a')+C(4,-1,7,'#d9394a')+C(18,-1,6,'#ffc52b'),
 clock(30,10,10,False), R(-24,-8,48,30,'#59677f',6)+R(-30,-14,60,7,'#aebbd0',3)+L('M-10 -22Q-14 -28 -8 -32M8 -22Q4 -28 10 -32','#7d4fa3',4),
 R(-28,-26,56,52,'#fff',5,f'stroke="{K}" stroke-width="3"')+R(-18,0,9,18,'#e23c6a')+R(-4,-12,9,30,'#2f9df4')+R(10,-6,9,24,'#ffc52b'),
 wheel(25,[Y,V,B,Y,V,B],False), L('M-26 20Q-30 0 -6 2T22 -18',K,5,'stroke-dasharray="2 9"')+C(-26,20,7,'#2c9e4b')+P('M22 -12Q8 -26 22 -34Q36 -26 22 -12Z','#e23c36')]
b=top('Mercato','Esci')
b+=T(400,86,'Dove andiamo oggi?',18,'#d6c4ec',700,'middle')
for i,(n,d,st,c) in enumerate(places):
    x,y=20+i%3*257,102+i//3*152;on=i==1
    b+=R(x,y,246,140,SUN if on else '#59237c',18)+C(x+50,y+52,38,'#fff')+G(x+50,y+54,.92,icon[i])+T(x+100,y+44,n,19 if len(n)<14 else 18,K if on else '#fff')
    for j in range(3): b+=I('pizzeria_stella%d'%(j<st),x+99+j*28,y+56,24,24) if not on else G(x+111+j*28,y+68,1,P('M0 -11L3.300 -3.700L11 -3L5 2.200L7 10L0 6L-7 10L-5 2.200L-11 -3L-3.300 -3.700Z',K if j<st else '#dcae3c'))
    b+=T(x+16,y+121,d,15.5,K if on else '#d6c4ec',500)
lv=['Facile','Medio','Difficile','Esperto']
for i,l in enumerate(lv): b+=pill(150+i*127,416,119,l,SUN if i==1 else '#7d4fa3') if i==1 else R(150+i*127,416,119,44,'#7d4fa3',22)+T(209.5+i*127,444,l,17,'#fff',700,'middle')
S['1-menu']=b
# 2 stall
b=top('Bancarella',n=5,on=1)+stall(0)+bubble('Prendo le mele e il pane.','Ecco 10 euro: quanto mi dai di resto?')
b+=R(210,156,276,122,'#dba062',16)+G(244,190,1,apple())+T(276,196,'Mele',17,K)+T(470,196,'1,80 €',18,K,700,'end')+G(244,228,.8,bread())+T(276,234,'Pane',17,K)+T(470,234,'2,35 €',18,K,700,'end')+T(228,266,'Il cliente ti dà',15.5,'#5a3410',500)+T(470,266,'10,00 €',18,K,700,'end')
b+=R(498,156,282,122,'#59677f',16)+R(503,161,272,112,'#aebbd0',13)+T(516,182,'Il vassoio del resto',15,K,500)+G(516,194,.95,note(5,'#cfd6dd','#7f8a96'))+G(642,220,1,coin(50,22))+G(692,220,1,coin(20,20))+T(764,264,'5,70 €',18,K,700,'end')
b+=R(210,288,570,126,'#59237c',16)+T(226,310,'La tua cassa: clicca per mettere nel vassoio',15,'#d6c4ec',500)
b+=G(226,328,.86,note(5,'#cfd6dd','#7f8a96'))
for v,x,r in ((200,346,26),(100,404,24),(50,460,24),(20,515,22),(10,566,20),(5,614,21),(2,661,18),(1,704,16)): b+=G(x,352,1,coin(v,r))
b+=T(226,402,'Tasto destro: lo rimetti in cassa',15,'#d6c4ec',500)
b+=pill(210,424,110,'Aiuto')+pill(616,424,164,'Ecco il resto',SUN)
S['2-bancarella']=b
# 3 station
b=top('Stazione',n=5,on=2)+stall(5)+bubble('Il treno per Firenze parte alle 10:25.','Viaggia 1 ora e 50 minuti. Quando arriva?')
b+=R(210,156,252,258,'#59237c',16)+G(336,276,1,clock(104,12,15))+T(336,403,'Trascina le lancette',15,'#d6c4ec',500,'middle')
b+=R(474,156,306,114,'#1d2340',16)+T(490,180,'PARTENZE',14,'#8fa0d8')+''.join(T(490,204+i*24,t,16,c)+T(764,204+i*24,o,16,c,700,'end') for i,(t,o,c) in enumerate((('Bologna','10:10','#c9d2f5'),('Firenze','10:25',SUN),('Venezia','10:40','#c9d2f5'))))
b+=R(474,280,306,134,'#fff',16)+T(490,304,'Un salto alla volta',16,K)
xs=[500,612,680,748]
b+=L('M500 366H748',K,4)+''.join(C(x,366,6,K) for x in xs)+L('M500 358Q556 318 612 358M612 358Q646 332 680 358M680 358Q714 332 748 358','#2f6fe0',3)
for x,t in zip(xs,('10:25','11:25','12:00','12:15')): b+=T(x,392,t,15,K,700,'middle')
for x,t,y in ((556,'+ 1 ora',330),(646,'+ 35 min',336),(716,'+ 15 min',336)): b+=T(x,y,t,14,'#2f5fe0',700,'middle')
b+=pill(210,424,110,'Aiuto')+R(476,424,124,44,'#59237c',22)+T(538,453,'12:15',20,'#fff',700,'middle')+pill(616,424,164,'Arriva!',SUN)
S['3-stazione']=b
# 4 kitchen
b=top('Cucina',n=5,on=0)+stall(3)+bubble('La ricetta dei pancake è per 4 persone,','ma stasera siamo in 6. Mi aiuti?')
b+=R(210,156,270,258,'#fff',16)+T(228,184,'Pancake',19,K)+T(384,184,'per 4',16,'#7d4fa3',700,'end')+T(462,184,'per 6',16,'#1c8a3c',700,'end')+L('M226 196H464','#d6c4ec',2)
for i,(n,a_,c) in enumerate((('Farina','200 g','300 g'),('Latte','300 ml','?'),('Uova','2','?'))):
    y=230+i*44; b+=T(228,y,n,17,K,500)+T(384,y,a_,17,K,700,'end')+(T(462,y,c,17,'#1c8a3c',700,'end') if c!='?' else R(414,y-22,50,30,'#f1e8fb' if i==2 else SUN,8)+T(439,y,'?',17,K,700,'middle'))
b+=R(226,344,238,56,'#f1e8fb',12)+T(345,368,'Per 2 persone servono 150 ml.',14.5,K,500,'middle')+T(345,389,'6 persone sono 3 volte 2.',14.5,K,500,'middle')
b+=R(492,156,288,258,'#59237c',16)+T(636,184,'Versa il latte',17,'#fff',700,'middle')
b+=P('M566 204H706L694 392H578Z','#dff3ff')+P('M572.4 301H699.6L694 392H578Z','#fff')
for i,ml in enumerate((500,400,300,200,100)): y=228+i*33; b+=L(f'M{600} {y}H{624}',K,3)+T(632,y+5,f'{ml} ml',15,K,500)
b=b.replace('M572.4 301H699.6','M568.6 244.500H703.4')
b+=C(530,300,24,SUN)+L('M530 290V310M520 300H540',K,4)+C(742,300,24,'#fff')+L('M732 300H752',K,4)
b+=pill(210,424,110,'Aiuto')+R(476,424,124,44,'#59237c',22)+T(538,453,'450 ml',19,'#fff',700,'middle')+pill(616,424,164,'Pronto',SUN)
S['4-cucina']=b
# 5 newspaper
b=top('Giornale',n=5,on=3)+stall(1)+bubble('Quanti gelati in più abbiamo venduto','venerdì rispetto a mercoledì?')
b+=R(210,156,400,258,'#fff',16)+T(228,184,'Gelati venduti questa settimana',17,K)
y0=376;u=7.2
for v in (0,5,10,15,20): y=y0-v*u; b+=L(f'M256 {y}H594',K if v==0 else '#ddd0ea',2.5 if v==0 else 1.500)+T(246,y+5,str(v),15,K,500,'end')
for i,(d,v,c) in enumerate((('Lun',12,'#cdb8e4'),('Mar',18,'#cdb8e4'),('Mer',9,'#2f9df4'),('Gio',15,'#cdb8e4'),('Ven',21,'#e23c6a'))): x=272+i*65; b+=R(x,y0-v*u,42,v*u,c,4)+T(x+21,400,d,15,K,700,'middle')
b+=R(622,156,158,258,'#59237c',16)+T(701,184,'Risposta',16,'#d6c4ec',500,'middle')+R(646,196,110,46,'#fff',12)+T(701,227,'12',24,K,700,'middle')
for i,k in enumerate('789456123'): x,y=638+i%3*44,254+i//3*38; b+=R(x,y,38,32,'#7d4fa3',8)+T(x+19,y+22,k,17,'#fff',700,'middle')
b+=R(638,368,126,32,'#7d4fa3',8)+T(701,390,'0',17,'#fff',700,'middle')
b+=pill(210,424,110,'Aiuto')+T(340,452,'Poi disegni tu il grafico di domani',15,'#d6c4ec',500)+pill(616,424,164,'Stampa!',SUN)
S['5-giornale']=b
# 6 luna park
b=top('Luna park',n=5,on=4)+stall(7)+bubble('Vinci se esce il giallo.','Quale ruota ti conviene girare?')
b+=R(210,156,196,258,'#59237c',16)+G(308,262,1,wheel(66,[Y,V,Y,B,V,Y,B,V]))+T(308,368,'Ruota A',18,'#fff',700,'middle')+T(308,394,'3 gialli su 8',16,'#d6c4ec',500,'middle')
b+=R(418,156,196,258,'#59237c',16,f'stroke="{SUN}" stroke-width="5"')+G(516,262,1,wheel(66,[Y,V,Y,B]))+T(516,368,'Ruota B',18,'#fff',700,'middle')+T(516,394,'2 gialli su 4',16,SUN,700,'middle')
b+=R(626,156,154,258,'#fff',16)+T(703,184,'100 giri di prova',14.5,K,700,'middle')+R(652,350-39*3,38,39*3,'#cdb8e4',4)+R(716,350-52*3+0,38,52*3,Y,4)+L('M642 350H764',K,2.5)+T(671,372,'A',16,K,700,'middle')+T(735,372,'B',16,K,700,'middle')+T(671,227,'39',16,K,700,'middle')+T(735,220,'52',16,K,700,'middle').replace('y="220"','y="214"').replace('#35104f','#35104f')+T(703,398,'vittorie',14.5,'#7d4fa3',500,'middle')
b=b.replace('y="214"','y="216"')
b+=pill(210,424,110,'Aiuto')+pill(332,424,150,'Prova 100 giri')+pill(616,424,164,'Scelgo la B',SUN)
S['6-luna-park']=b
css='<style>@font-face{font-family:Rubik;font-weight:700;src:url(%sRubik-Bold.ttf)}@font-face{font-family:Rubik;font-weight:500;src:url(%sRubik-Medium.ttf)}body{margin:0}svg{display:block;font-family:Rubik}</style>'%(F,F)
h='<!doctype html><meta charset=utf-8>'+css
for k in S: h+=f'<svg width="800" height="480" viewBox="0 0 800 480">{I("bg_plain",0,0,800,480)}{S[k]}</svg>'
open('/tmp/merc.html','w').write(h)
subprocess.run(['google-chrome','--headless','--no-sandbox','--disable-gpu','--hide-scrollbars','--allow-file-access-from-files',f'--window-size=800,{480*len(S)}','--virtual-time-budget=3000','--screenshot=/tmp/merc.png','file:///tmp/merc.html'],stderr=subprocess.DEVNULL)
im=Image.open('/tmp/merc.png').convert('RGB'); o=Image.new('RGB',(1616,1472),'#fff')
for i,k in enumerate(S): c=im.crop((0,480*i,800,480*i+480)); c.save(k+'.png'); o.paste(c,(i%2*816,i//2*496))
o.save('tutte.png')
