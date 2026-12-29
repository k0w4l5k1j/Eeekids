# Second half of the pictures of "Sistema solare": flat maps of 18 worlds that the app wraps around a turning globe, and what is not round.
# Coastlines of the Earth: Natural Earth 1:110m, public domain (terra_110m.json). All the rest is drawn here.
import json,random,math
import numpy as np
from art_sistema import *
TW,TH=1024,512
def ell(lon,lat,a,b,c):          # an ellipse in degrees, wider near the poles as it must be on a flat map, also across the edge
    x=(lon+180)/360*TW; y=(90-lat)/180*TH; rx=a/360*TW/max(.18,math.cos(math.radians(lat))); ry=b/180*TH
    return ''.join(E(round(x+k*TW,1),round(y,1),round(rx,1),round(ry,1),c) for k in(-1,0,1))
def crat(lon,lat,r,a,b): return ell(lon,lat,r,r,b)+ell(lon,lat-r*.16,r*.86,r*.82,a)
def bnd(lat,h,c,w=2,n=3,ph=0):       # a band all around, wavy, and equal at the two edges
    f=lambda x,l:(90-l)/180*TH+w*math.sin(2*math.pi*n*x/TW+ph)*TH/180
    up=[(x,f(x,lat+h/2)) for x in range(0,TW+1,16)]; dn=[(x,f(x,lat-h/2)) for x in range(TW,-1,-16)]
    return P('M'+'L'.join(f'{x} {y:.1f}' for x,y in up+dn)+'Z',c)
def many(seed,n,rmin,rmax,a,b,lat=70):
    r=random.Random(seed); return ''.join(crat(r.uniform(-180,180),r.uniform(-lat,lat),rmin+(rmax-rmin)*r.random()**2.5,a,b) for _ in range(n))
def blobs(seed,n,rmin,rmax,cols,lat=70,flat=.5):
    r=random.Random(seed); return ''.join(ell(r.uniform(-180,180),r.uniform(-lat,lat),*(lambda q:(q,q*r.uniform(flat,1 if flat>=.3 else flat*2)))(r.uniform(rmin,rmax)),r.choice(cols)) for _ in range(n))
def lines(seed,n,c,w,lat=60,ln=60):
    r=random.Random(seed); s=''
    for _ in range(n):
        x=r.uniform(0,TW); y=TH/2+r.uniform(-lat,lat)/180*TH; dx=r.uniform(-ln,ln)/360*TW*2; dy=r.uniform(-ln,ln)/180*TH*.6; bx=r.uniform(-40,40)
        for k in(-TW,0,TW): s+=L(f'M{x+k:.0f} {y:.0f}Q{x+dx/2+bx+k:.0f} {y+dy/2-bx:.0f} {x+dx+k:.0f} {y+dy:.0f}',c,w)
    return s
def earth():
    s=''
    for f in json.load(open('terra_110m.json'))['features']:
        ring_=f['geometry']['coordinates'][0]; ice=sum(q[1] for q in ring_)/len(ring_); c='#fff' if ice<-62 or (ice>66 and -60<ring_[0][0]<-15) else '#4cc05c'
        s+=P('M'+'L'.join(f'{(x+180)/360*TW:.1f} {(90-y)/180*TH:.1f}' for x,y in ring_)+'Z',c)
    s+=ell(12,22,24,8,'#e3c878')+ell(45,24,11,7,'#e3c878')+ell(132,-25,12,7,'#e3c878')          # deserts
    return s+R(0,0,TW,20,'#fff')+blobs(8,16,7,17,['#eaf4ff'],55,.16)
W_={
'sole':('#ffc52b',blobs(1,60,8,26,['#ffd350','#ffb91f'],80)+blobs(2,16,2,6,['#f08a1c'],35)),
'mercurio':('#b9a99a',blobs(3,24,12,30,['#afa08f','#c4b5a6'])+many(4,95,2,13,'#9c8b7c','#80705f')),
'venere':('#f0b95a',bnd(62,14,'#f8d58c',4)+bnd(34,10,'#e09a3a',5,2,1)+bnd(10,16,'#f8d58c',6,2,2)+bnd(-14,9,'#e09a3a',6,3,.5)+bnd(-38,14,'#f8d58c',5,2,3)+bnd(-64,10,'#e09a3a',3)),
'terra':('#2f86e8',earth()),
'marte':('#d9623a',blobs(5,16,10,30,['#e07a50','#c95530'],50)+blobs(6,9,14,34,['#b5482f'],35,.3)+many(7,40,1.5,6,'#c0522f','#93371f')
   +L('M250 266Q300 256 340 270T420 276','#7c2c18',9)+crat(-134,19,10,'#e58a60','#a8432a')+crat(-134,19,2.6,'#7c2c18','#7c2c18')+''.join(crat(a,b,4,'#e58a60','#a8432a') for a,b in((-112,1),(-104,11),(-121,-9)))+R(0,0,TW,26,'#fff')+bnd(82,5,'#fff',2,5)+R(0,TH-16,TW,16,'#fff')),
'giove':('#f1d3a6',bnd(70,26,'#c9a27c',1)+bnd(48,8,'#d8a06a',1.2,5)+bnd(34,6,'#e3b47c',1,4)+bnd(14,15,'#c47a48',1.6,6)+bnd(16,5,'#a9603a',1.4,7,1)+bnd(-14,16,'#c47a48',1.6,5,2)+bnd(-10,4,'#a9603a',1.5,8)+bnd(-40,7,'#d8a06a',1.2,6)+bnd(-52,5,'#e3b47c',1,4)+bnd(-72,26,'#c9a27c',1)
   +ell(-60,-22,14,8.5,'#fff0d8')+ell(-60,-22,11,6.4,'#d9432f')+ell(-60,-22,6,3,'#ef6b50')+''.join(ell(q,-34,3,2,'#fff0d8') for q in(20,34,48,62))),
'saturno':('#f2cf86',bnd(66,14,'#dcae5e',.6)+bnd(44,10,'#e6be72',.6)+bnd(24,9,'#dcae5e',.6)+bnd(2,14,'#f8dfa6',.6)+bnd(-20,10,'#dcae5e',.6)+bnd(-44,12,'#e6be72',.6)+bnd(-68,14,'#dcae5e',.6)),
'urano':('#8fe0e4',bnd(60,44,'#a9ecee',1)+bnd(0,18,'#83d6dc',1)+bnd(-50,22,'#7acdd5',1)+blobs(9,5,4,8,['#d3f7f8'],40,.3)),
'nettuno':('#4a7ae8',bnd(52,12,'#6d98f5',2)+bnd(20,10,'#5c89f0',2,4)+bnd(-34,14,'#3a63cc',2,3)+bnd(-66,16,'#3a63cc',1)+ell(-30,-20,15,7.5,'#3355b8')+blobs(10,14,6,13,['#dfe8ff'],50,.14)),
'cerere':('#8d8a90',blobs(11,18,12,28,['#827f86','#99969c'])+many(12,85,2,10,'#77747c','#5d5a63')+ell(-121,20,4,3,'#fff')+ell(-115,19,2,1.6,'#fff')+ell(10,40,2,2,'#fff')),
'plutone':('#d9b795',blobs(13,14,14,30,['#cda582','#e6cbb0'],70)+ell(-60,-8,48,11,'#7d4a36')+ell(80,-5,40,12,'#7d4a36')+many(14,20,2,5,'#c39a78','#a47b5b',60)
   +P('M517 226Q470 196 474 160Q482 128 512 140Q528 148 532 162Q548 142 574 150Q600 164 584 198Q562 232 517 262Z','#fff4e4')+R(0,0,TW,40,'#c98f6a')),
'luna':('#d5d2da',blobs(15,20,14,30,['#cbc8d1','#dedbe3'])+''.join(ell(a,b,c,d,'#9b98a6') for a,b,c,d in((-16,33,17,13),(18,27,11,9),(30,8,12,9),(59,17,7,6),(-57,18,17,22),(51,-6,10,11),(34,-15,8,7),(-39,-24,6,6),(-15,-20,10,7),(-23,-10,9,6)))+many(16,85,1.5,7,'#bcb9c4','#a19eab')+crat(-11,-43,4.5,'#fff','#b3b0bc')+crat(-20,10,4,'#fff','#b3b0bc')),
'io':('#f3d64e',blobs(17,26,8,24,['#f9e88a','#e8bd3a','#f0a63c'],70)+blobs(18,46,1.5,5,['#5a3a1c','#3d2a18','#c2411f'],65)+ell(-105,-18,15,13,'#d8562b')+ell(-105,-18,8,7,'#f3d64e')+ell(-105,-18,3,3,'#3d2a18')+R(0,0,TW,36,'#c98f4a')+R(0,TH-36,TW,36,'#c98f4a')),
'europa':('#efe6d6',blobs(19,18,12,26,['#e2d3bb','#f8f2e8'])+lines(20,34,'#b0683f',3.4)+lines(21,30,'#c98a5e',1.8)),
'ganimede':('#a3968a',blobs(22,22,14,34,['#7c6f66','#8c7f74'],60)+lines(23,16,'#c9beb2',6,55,40)+many(24,46,1.5,5,'#e9e2da','#b8ada2')+R(0,0,TW,34,'#d8d0c8')+R(0,TH-34,TW,34,'#d8d0c8')),
'titano':('#e8a33c',bnd(70,20,'#c98427',1)+bnd(30,22,'#f0b355',2,2)+bnd(-6,14,'#dd952f',3,2,1)+bnd(-44,24,'#f0b355',2,2)+blobs(25,7,9,18,['#cf8a2c'],25,.4)),
'encelado':('#f4f8fb',blobs(26,14,12,26,['#e6eef4','#ffffff'])+many(27,28,1.5,4,'#dfe8ef','#c3d1dc',80)+lines(28,14,'#bcd3e2',2.2,50,40)+''.join(L(f'M0 {y}Q256 {y-9} 512 {y}T1024 {y}','#5fb4d8',4) for y in(424,441,458,475))),
'tritone':('#e8cfc6',blobs(29,16,10,24,['#dcbdb4','#f2e0d9'],50)+lines(30,22,'#c39c94',2.4,45,30)+bnd(-58,46,'#f7e6e2',4,4)+blobs(31,16,1.5,4,['#6f5560'],-0,.4)+''.join(ell(q,-45-(q%7),7,1.8,'#7d6470') for q in range(-170,180,34))),
}
SPH=list(W_)
IDX=dict(sole=0,mercurio=1,venere=2,terra=3,marte=4,giove=5,saturno=6,urano=7,nettuno=8,cerere=9,halley=10,plutone=11,vialattea=12,luna=13,stazione=14,fobos=15,io=16,europa=17,ganimede=18,titano=19,encelado=20,tritone=21)
def galaxy(s):                      # 480x480, seen a little from the side
    r=np.random.default_rng(5); im=np.zeros((480,480,4)); y,x=np.mgrid[0:480,0:480]; u=(x-240)/225; v=(y-240)/225/.62
    a=math.radians(-18); u,v=u*math.cos(a)-v*math.sin(a),u*math.sin(a)+v*math.cos(a); q=np.hypot(u,v)+1e-6; t=np.arctan2(v,u)
    arm=.5+.5*np.cos(2*(t-3.1*np.log(q+.06))); arm2=.5+.5*np.cos(4*(t-3.1*np.log(q+.06))+.6)
    d=np.clip(1-q,0,1)**.9; I=d*(.22+.75*arm**2.4+.25*arm2**4); bar=np.exp(-((u*math.cos(.5)+v*math.sin(.5))**2/.055+(-u*math.sin(.5)+v*math.cos(.5))**2/.010)); core=np.exp(-q*q/.018)
    pal=[(.05,(70,40,130)),(.13,(105,70,185)),(.24,(150,105,225)),(.38,(120,170,250)),(.55,(205,225,255))]
    rgb=np.zeros((480,480,3)); al=np.zeros((480,480))
    for k,c in pal: m=np.clip((I-k)*28,0,1); rgb=rgb*(1-m[...,None])+np.array(c)*m[...,None]; al=np.maximum(al,m)
    for k,c in((.18,(255,197,43)),(.45,(255,224,130)),(.8,(255,248,220))): m=np.clip((np.maximum(bar,core)-k)*14,0,1); rgb=rgb*(1-m[...,None])+np.array(c)*m[...,None]; al=np.maximum(al,m)
    for _ in range(420):
        k=r.uniform(.1,.97); th=r.uniform(0,6.283); w=int(240+225*k*(math.cos(th)*math.cos(-a)-math.sin(th)*math.sin(-a))); h=int(240+225*.62*k*(math.cos(th)*math.sin(-a)+math.sin(th)*math.cos(-a)))
        if 1<w<478 and 1<h<478: n=r.integers(1,3); rgb[h:h+n,w:w+n]=(255,255,255); al[h:h+n,w:w+n]=1
    return Image.fromarray(np.dstack([rgb,al*255]).round().clip(0,255).astype('uint8'),'RGBA').resize((s,s),Image.LANCZOS)
def station():
    p=lambda x,y:R(x,y,44,118,'#ffb347',3)+R(x+4,y+4,16,110,'#d9842b')+R(x+24,y+4,16,110,'#d9842b')+''.join(R(x+2,y+q,40,2,'#ffd08a') for q in range(14,116,14))
    return (''.join(p(x,y) for x in(10,62,374,426) for y in(66,196))+R(16,184,448,12,'#c3cbe2',3)+R(16,190,448,6,'#8f98b8',3)+''.join(R(x,120,16,140,'#eef0fa',3) for x in(142,322))
      +R(206,60,68,56,'#eef0fa',14)+R(240,60,34,56,'#c3cbe2',14)+R(214,112,52,86,'#eef0fa',10)+R(242,112,24,86,'#c3cbe2',10)+R(210,196,60,70,'#eef0fa',12)+R(242,196,28,70,'#c3cbe2',12)+R(218,262,44,70,'#dfe4f2',10)+R(242,262,20,70,'#b4bdd8',10)
      +R(150,212,62,34,'#dfe4f2',10)+R(268,212,62,34,'#c3cbe2',10)+C(228,86,7,'#6fd3ff')+C(240,230,8,'#6fd3ff')+C(240,300,6,'#6fd3ff')+P('M228 332H252L262 356H218Z','#8f98b8')+R(176,326,40,12,'#2f6df4',2)+R(264,326,40,12,'#2f6df4',2))
def phobos():
    d='M70 250C58 170 110 96 196 84C286 66 392 96 420 184C444 262 398 356 300 384C200 410 92 372 70 250Z'
    rr=random.Random(33); s=f'<clipPath id="fo"><path d="{d}"/></clipPath><g clip-path="url(#fo)">'+P(d,'#9c8576')
    s+=''.join(L(f'M{90+i*34} {70+i*6}Q{150+i*30} 220 {130+i*36} 400','#8a7466',5) for i in range(9))
    s+=''.join(crater(rr.randint(90,400),rr.randint(100,370),rr.choice((8,10,14,20,26)),'#857063','#6b584c') for _ in range(24))+crater(142,226,60,'#7d695c','#5f4e44')+C(142,222,16,'#8a7466')
    return s+P('M440 100L470 420H60Q90 380 110 350Q300 380 400 120Z',K,'opacity=".36"')+'</g>'
def halley():
    return '<g transform="translate(480 0) scale(-1 1)">'+P('M250 250L20 60Q70 170 190 290Z','#6fd3ff','opacity=".35"')+P('M262 236L70 24Q150 130 216 268Z','#dff4ff','opacity=".5"')+L('M236 226L60 84M222 262L52 160M262 214L130 40','#dff4ff',7)+C(290,290,104,'#6fd3ff','opacity=".25"')+C(290,290,82,'#a9e2ff','opacity=".45"')+C(290,290,60,'#dff4ff')\
      +P('M256 268Q276 238 312 250Q344 262 336 296Q330 334 292 330Q250 322 256 268Z','#5b4a58')+P('M336 296Q330 334 292 330Q268 326 258 306Q300 316 320 262Q340 272 336 296Z','#43343f')+C(284,274,7,'#43343f')+C(304,300,9,'#362a34')+'</g>'
def wrap(im,R_,tilt,lon,ringc=None):        # the same globe the app draws, for the small pictures
    S=4; n=int(R_*(2.3 if ringc else 1))+1; g=(np.mgrid[0:2*n*S,0:2*n*S]+.5)/S-n; dy,dx=g; t=math.radians(tilt); u=(dx*math.cos(t)+dy*math.sin(t))/R_; v=(-dx*math.sin(t)+dy*math.cos(t))/R_
    q=u*u+v*v; ins=q<1; cl=np.sqrt(np.clip(1-v*v,1e-9,1)); la=np.arcsin(np.clip(v,-1,1)); lo=np.arcsin(np.clip(u/cl,-1,1)); T=np.asarray(im.convert('RGB')).astype(float)
    c=T[np.clip(((la/math.pi+.5)*TH).astype(int),0,TH-1),((lo/(2*math.pi)+.5+lon/360)*TW).astype(int)%TW]; sh=((dx+.42*R_)**2+(dy+.42*R_)**2>(1.13*R_)**2)
    c[sh]=c[sh]*.62+np.array((53,16,79))*.38
    o=np.dstack([c,ins*255.])*ins[...,None]
    o[...,:3]=np.where(ins[...,None],o[...,:3],0); f=o.reshape(2*n,S,2*n,S,4); al=f[...,3].mean((1,3)); col=f[...,:3].sum((1,3))/np.maximum(1,(f[...,3]>0).sum((1,3)))[...,None]
    return Image.fromarray(np.dstack([col,al]).round().astype('uint8'),'RGBA')
def main2():
    maps={}
    for n in SPH:
        a,b=W_[n]; render(f'<svg width="{TW}" height="{TH}">{R(0,0,TW,TH,a)}{b}</svg>',TW,TH,'/tmp/sis_t.png'); im=Image.open('/tmp/sis_t.png').convert('RGB'); maps[n]=im
        im.quantize(64,method=Image.Quantize.MEDIANCUT,dither=Image.Dither.NONE).save(f'{OUT}/sistema_t{IDX[n]}.png',optimize=True)
    big={}
    for n,f in(('stazione',station),('fobos',phobos),('halley',halley)):
        render(f'<svg width="480" height="480">{f()}</svg>',480,480,'/tmp/sis_t.png'); big[n]=Image.open('/tmp/sis_t.png').convert('RGBA')
    big['vialattea']=galaxy(480)
    for n,im in big.items(): im.save(f'{OUT}/sistema_v{IDX[n]}.png',optimize=True)
    sm=lambda im,s:im.resize((s,s),Image.LANCZOS)
    LON=dict(plutone=0,luna=0,cerere=-110,io=-90,europa=0,ganimede=0,titano=0,encelado=0,tritone=0)
    for n,q in LON.items(): wrap(maps[n],15,0,q).save(f'{OUT}/sistema_i{IDX[n]}.png')
    for i,n in enumerate(NAMES):
        k=Image.open(f'{OUT}/sistema_c{i}.png').convert('RGBA'); sm(k,34 if n in('saturno','urano','sole') else 30).save(f'{OUT}/sistema_i{i}.png')
    for n,im in big.items(): sm(im,34).save(f'{OUT}/sistema_i{IDX[n]}.png')
    for n,s in(('cerere',8),('plutone',8)): wrap(maps[n],s,0,LON[n]).save(f'{OUT}/sistema_m{IDX[n]}.png')
    sm(big['halley'],64).save(f'{OUT}/sistema_m10.png'); sm(big['vialattea'],72).save(f'{OUT}/sistema_m12.png')
    # the cockpit: window 500x290 at 14,66
    render(f'<svg width="500" height="290">{P("M0 0H500V290H0ZM30 12Q14 12 16 28L36 262Q38 276 54 276H446Q462 276 464 262L484 28Q486 12 470 12Z",PLUM,"fill-rule=%sevenodd%s"%(chr(34),chr(34)))}{L("M30 12Q14 12 16 28L36 262Q38 276 54 276H446Q462 276 464 262L484 28Q486 12 470 12Z","#7d4fa3",7)}{"".join(C(x,y,3.5,"#7d4fa3") for x,y in((9,8),(491,8),(14,280),(486,280),(8,150),(492,150)))}</svg>',500,290,'/tmp/sis_t.png'); Image.open('/tmp/sis_t.png').convert('RGBA').save(f'{OUT}/sistema_cabina.png',optimize=True)
    for i in range(9):
        p=f'{OUT}/sistema_g{i}.png'
        if os.path.exists(p): os.remove(p)
PLUM='#59237c'
if __name__=='__main__': main2()
