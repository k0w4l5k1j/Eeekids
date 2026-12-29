# Draws the concept boards of the architecture app into project/Casa*.dc.html
import re
src=open('gen.py').read(); N={}
exec(src[:src.index("out={'Main'")],N)
g,page,BTN=N['g'],N['page'],N['BTN']; NIGHT='#35104f'
def sh(c,k): # lighter (k>1) or darker (k<1)
    v=[int(c[i:i+2],16) for i in(1,3,5)]
    return '#'+''.join(f'{int(min(255,x*k if k<=1 else x+(255-x)*(k-1))):02x}' for x in v)
class Iso:
    def __init__(s,ox,oy,t=50,h=None): s.ox,s.oy,s.t,s.h,s.o=ox,oy,t,h or t*.62,[]
    def p(s,x,y,z=0): return f'{s.ox+(x-y)*s.t/2:.1f} {s.oy+(x+y)*s.t/4-z*s.h:.1f}'
    def poly(s,pts,c,extra=''): s.o.append(f'<path d="M'+'L'.join(s.p(*q) for q in pts)+f'Z" fill="{c}" {extra}/>')
    def top(s,x0,y0,x1,y1,z,c): s.poly([(x0,y0,z),(x1,y0,z),(x1,y1,z),(x0,y1,z)],c)
    def left(s,x0,x1,y,z0,z1,c): s.poly([(x0,y,z0),(x1,y,z0),(x1,y,z1),(x0,y,z1)],c)   # faces the lower left
    def right(s,x,y0,y1,z0,z1,c): s.poly([(x,y0,z0),(x,y1,z0),(x,y1,z1),(x,y0,z1)],c)  # faces the lower right
    def box(s,x0,y0,z0,x1,y1,z1,c,a=1.25,b=1,d=.78): s.top(x0,y0,x1,y1,z1,sh(c,a)); s.left(x0,x1,y1,z0,z1,sh(c,b)); s.right(x1,y0,y1,z0,z1,sh(c,d))
    def ball(s,x,y,z,r,c):
        a,b=map(float,s.p(x,y,z).split()); r*=s.t; k=r*.707
        s.o.append(f'<circle cx="{a}" cy="{b}" r="{r:.1f}" fill="{c}"/><path d="M{a+k:.1f} {b-k:.1f}A{r:.1f} {r:.1f} 0 0 1 {a-k:.1f} {b+k:.1f}A{r*1.25:.1f} {r*1.25:.1f} 0 0 0 {a+k:.1f} {b-k:.1f}Z" fill="{sh(c,.8)}"/>')
    def tree(s,x,y,k=1): s.box(x-.07,y-.07,0,x+.07,y+.07,.8*k,'#8a5a2b'); s.ball(x,y,1.35*k,.42*k,'#34b257'); s.ball(x-.1,y-.1,1.95*k,.3*k,'#4cc05c')
    def bush(s,x,y): s.ball(x,y,.25,.22,'#34b257')
    def win_l(s,x0,x1,y,z0,z1): s.left(x0,x1,y,z0,z1,'#ffffff'); s.left(x0+.08,x1-.08,y,z0+.1,z1-.1,'#8fdcff'); m=(x0+x1)/2; s.left(m-.03,m+.03,y,z0,z1,'#ffffff')
    def win_r(s,x,y0,y1,z0,z1): s.right(x,y0,y1,z0,z1,'#e3d9ee'); s.right(x,y0+.08,y1-.08,z0+.1,z1-.1,'#5fbfe8'); m=(y0+y1)/2; s.right(x,m-.03,m+.03,z0,z1,'#e3d9ee')
    def hip(s,x0,y0,x1,y1,z,h,c): # roof with its ridge along x
        m=(y0+y1)/2; k=(y1-y0)/2
        s.poly([(x0,y0,z),(x1,y0,z),(x1-k,m,z+h),(x0+k,m,z+h)],sh(c,1.15)); s.poly([(x0,y0,z),(x0,y1,z),(x0+k,m,z+h)],sh(c,1.3))
        s.poly([(x0,y1,z),(x1,y1,z),(x1-k,m,z+h),(x0+k,m,z+h)],sh(c,1.1)); s.poly([(x1,y0,z),(x1,y1,z),(x1-k,m,z+h)],sh(c,.75))
    def svg(s): return ''.join(s.o)
# ---- furniture, on the floor at x,y
def bed(i,x,y,w,l,c): i.box(x,y,0,x+w,y+l,.28,'#c98a3d'); i.box(x+.05,y+.05,.28,x+w-.03,y+l-.03,.48,'#ffffff'); i.box(x+.02,y+.75,.3,x+w,y+l,.55,c); i.box(x+.15,y+.12,.48,x+w-.15,y+.5,.62,'#eaf4ff')
def sofa(i,x,y,w,c): i.box(x,y,0,x+w,y+.25,.8,c); i.box(x,y,0,x+.22,y+.9,.58,c); i.box(x+.22,y+.25,0,x+w-.22,y+.9,.38,sh(c,1.2)); i.box(x+w-.22,y,0,x+w,y+.9,.58,c)
def table(i,x,y,w,l,c='#c98a3d'):
    for a,b in((x+.05,y+l-.13),(x+w-.13,y+.05),(x+w-.13,y+l-.13)): i.box(a,b,0,a+.08,b+.08,.5,sh(c,.8))
    i.box(x,y,.5,x+w,y+l,.6,c)
def chair(i,x,y,c): i.box(x,y,0,x+.4,y+.4,.32,c)
# ---- walls: windows and doors are painted on the inside of the back walls
WH=1.75; T=.14
def cut_house(i,ex=''):
    W,L=9,7
    i.top(-1.2,-1.2,W+1.2,L+1.2,0,'#8fdc6f'); i.box(-T,-T,-.1,W+T,L+T,.0,'#d9cfe6')
    F=[(0,0,5,4,'#f0c98a'),(5,0,9,4,'#ffe9b8'),(0,4,4,7,'#c9b2f2'),(4,4,6,7,'#a9e0f5'),(6,4,9,7,'#ffc2dc')]
    for a,b,c,d,f in F:
        i.top(a,b,c,d,0,f)
        if f=='#f0c98a':
            for k in range(1,8): i.top(a,b+k*.5-.015,c,b+k*.5+.015,0,'#d9ab63')
        if f in('#ffe9b8','#a9e0f5'):
            for u in range(int((c-a)*2)):
                for v in range(int((d-b)*2)):
                    if (u+v)%2: i.top(a+u/2,b+v/2,a+u/2+.5,b+v/2+.5,0,sh(f,.93))
    # back walls, whole height
    i.left(0,5,0,0,WH,'#fff3dc'); i.left(5,9,0,0,WH,'#ffd9a0'); i.right(0,0,4,0,WH,'#e8d5b4'); i.right(0,4,7,0,WH,'#a991dd')
    i.top(-T,-T,W+T,0,WH,NIGHT); i.top(-T,-T,0,L+T,WH,NIGHT); i.right(W+T,-T,0,0,WH,'#4a2468'); i.left(-T,0,L+T,0,WH,'#59237c')
    i.win_l(1.1,2.5,0,.7,1.45); i.win_l(6.2,7.6,0,.9,1.45); i.win_r(0,1.5,2.9,.7,1.45); i.win_r(0,5,6.2,.7,1.45)
    # living room and kitchen
    i.top(1.2,1.3,3.7,3.1,.01,'#ff8fa8'); i.top(1.35,1.45,3.55,2.95,.01,'#ffd1dc')
    sofa(i,1.3,.15,2.2,'#2f9df4'); table(i,2,1.75,1.1,.7)
    i.box(4.1,.1,0,4.75,.6,1.35,'#c98a3d')
    for k,c in((.35,'#e23c36'),(.7,'#ffc52b'),(1.0,'#34b257')): i.left(4.2,4.65,.6,k,k+.2,c)
    i.box(5.2,.05,0,7.9,.65,.62,'#ffffff'); i.box(5.2,.05,.62,7.9,.68,.68,'#8b5cf0'); i.top(5.5,.2,6.1,.5,.69,'#9aa6c4'); i.top(6.9,.15,7.6,.55,.69,'#1d1d2b'); i.box(8.1,.05,0,8.8,.7,1.3,'#dfe6f2')
    chair(i,6.2,1.75,'#e23c36'); chair(i,7.3,1.75,'#e23c36'); table(i,6,2.1,1.9,.9); chair(i,6.2,3.1,'#e23c36'); chair(i,7.3,3.1,'#e23c36')
    # inside walls, low so that every room can be seen; the gaps are the doors
    LOW=.42; c='#efe3fa'
    w=lambda x0,y0,x1,y1:i.box(x0,y0,0,x1,y1,LOW,c,a=1,b=.9,d=.75)
    w(5-.07,0,5.07,1.4); w(5-.07,2.4,5.07,4)
    w(0,3.93,1.4,4.07); w(2.3,3.93,4.4,4.07); w(5.2,3.93,6.9,4.07); w(7.8,3.93,9,4.07)
    bed(i,.35,4.6,1.5,2.05,'#8b5cf0'); i.box(2.3,4.25,0,3.8,4.75,.55,'#c98a3d'); chair(i,2.8,4.9,'#ffc52b'); i.box(2.75,4.35,.55,3.35,4.45,.95,'#1d1d2b')
    w(4-.07,4,4.07,7)
    i.box(4.25,4.95,0,5.0,6.75,.5,'#ffffff'); i.top(4.37,5.08,4.88,6.62,.5,'#6fd3ff'); i.box(5.35,5.9,0,5.75,6.5,.4,'#ffffff')
    w(6-.07,4,6.07,7)
    bed(i,6.3,4.75,1.1,1.95,'#e23c36'); i.box(8.1,4.4,0,8.85,5.6,.55,'#ffc52b'); i.ball(8.1,6.3,.2,.16,'#2f9df4')
    w(W,0,W+T,2.6); w(W,3.6,W+T,L+T)
    w(-T,L,W+T,L+T)
    i.top(W+T,2.6,W+1.2,3.6,0,'#e8d5b4'); i.bush(9.6,1.2); i.bush(9.6,2); i.bush(9.6,4.4)
def finished(i):
    i.top(-1.6,-1.2,10,8.4,0,'#8fdc6f'); i.top(3.1,6,4.1,8.4,.0,'#e8d5b4'); i.top(6.6,5.1,9.6,8,.0,'#d9cfe6'); i.top(6.8,5.3,9.4,7.8,.0,'#5fc8f5'); i.top(7,5.5,8.4,6,.0,'#a4e2fc')
    i.tree(-.9,.2,1.1); i.tree(-1,3.2,.95)
    H1=1.75
    i.box(0,0,0,8,5,H1,'#fff1d6',a=1,b=1,d=.82)
    i.left(0,8,5,0,.2,'#c9a77a'); i.right(8,0,5,0,.2,'#a88a62')
    i.box(3.2,5,0,4,5.02,1.3,'#e23c36'); i.ball(3.85,5.03,.62,.035,'#ffd45c')
    i.win_l(.8,2.4,5,.6,1.35); i.win_l(5,7.2,5,.45,1.4); i.win_r(8,.8,2,.6,1.35); i.win_r(8,3,4.2,.6,1.35)
    i.box(-.1,-.1,H1,8.1,5.1,H1+.12,'#b9a2ff')
    z=H1+.12; H2=z+1.6
    i.box(0,0,z,5,5,H2,'#ffb36b',a=1,b=1,d=.82); i.win_l(.7,2,5,z+.5,z+1.25); i.win_l(3,4.3,5,z+.5,z+1.25); i.right(5,1.9,2.7,z,z+1.2,'#8a5a2b'); i.win_r(5,3.3,4.5,z+.5,z+1.2)
    i.box(6,1.2,z,6.8,1.9,z+.35,'#c98a3d'); i.ball(6.4,1.5,z+.6,.25,'#34b257')
    i.box(6,3,z,7.4,3.6,z+.25,'#2f9df4'); i.box(6,3,z+.25,6.3,3.6,z+.5,'#2f9df4')
    for x in[5.2+.4*k for k in range(8)]: i.box(x,4.95,z,x+.06,5.01,z+.5,'#ffffff')
    i.box(5,4.95,z+.5,8.02,5.03,z+.57,'#ffffff')
    for y in[.1+.4*k for k in range(13)]: i.box(7.96,y,z,8.02,y+.06,z+.5,'#ffffff')
    i.box(7.94,0,z+.5,8.02,5.03,z+.57,'#ffffff')
    i.hip(-.35,-.35,5.35,5.35,H2,1.5,'#d9402f'); 
    i.box(3.6,1.1,H2+.55,4.1,1.6,H2+1.6,'#c98a3d')
    i.bush(.7,5.6); i.bush(1.4,5.6); i.bush(2.1,5.6); i.tree(-.8,6.9); i.tree(9.4,.2,.9); i.bush(5.3,7.6); i.box(9.5,4.2,0,9.9,5.1,.2,'#ffc52b')
def castle(i):
    G='#b9c0d6'
    i.top(-1,-1,10,8,0,'#8fdc6f'); i.top(-.6,-.6,9.6,7.6,0,'#5fc8f5'); i.top(0,0,9,7,0,'#d8c79a'); i.top(4,7,5.2,8,.0,'#a8742f')
    def bl(x,y,z,x1,y1,z1,c=G): i.box(x,y,z,x1,y1,z1,c)
    def crown(x0,y0,x1,y1,z,c=G):
        n=round((x1-x0)/.5); m=round((y1-y0)/.5)
        for k in range(0,n,2): bl(x0+k*.5,y0,z,x0+k*.5+.5,y0+.3,z+.3,c)
        for k in range(0,m,2): bl(x0,y0+k*.5,z,x0+.3,y0+k*.5+.5,z+.3,c); bl(x1-.3,y0+k*.5,z,x1,y0+k*.5+.5,z+.3,c)
        for k in range(0,n,2): bl(x0+k*.5,y1-.3,z,x0+k*.5+.5,y1,z+.3,c)
    def tower(x,y,h,c=G,cone=None):
        bl(x,y,0,x+1.5,y+1.5,h,c)
        for k in range(1,int(h/.6)): i.left(x,x+1.5,y+1.5,k*.6-.012,k*.6+.012,sh(c,.85)); i.right(x+1.5,y,y+1.5,k*.6-.012,k*.6+.012,sh(c,.66))
        i.left(x+.6,x+.9,y+1.5,h-1,h-.45,NIGHT); i.right(x+1.5,y+.6,y+.9,h-1,h-.45,NIGHT)
        if cone:
            a=(x+.75,y+.75,h+1.7); q=[(x-.12,y-.12,h),(x+1.62,y-.12,h),(x+1.62,y+1.62,h),(x-.12,y+1.62,h)]
            i.poly([q[3],q[2],a],cone); i.poly([q[1],q[2],a],sh(cone,.75))
        else: crown(x,y,x+1.5,y+1.5,h,c)
    tower(0,0,2.8,cone='#e23c36'); bl(1.5,.4,0,7.5,1,1.7); crown(1.5,.4,7.5,1.1,1.7); tower(7.5,0,2.8,cone='#2f9df4'); bl(.4,1.5,0,1,5.5,1.7); crown(.4,1.5,1.1,5.5,1.7)
    tower(3.6,2,3.6,'#ffb36b','#8b5cf0'); i.box(4.1,3.5,0,4.6,3.52,.8,'#8a5a2b')
    bl(8,1.5,0,8.6,5.5,1.4); crown(7.9,1.5,8.6,5.5,1.4); tower(0,5.5,2.4); bl(1.5,6,0,7.5,6.6,1.4); crown(1.5,5.9,7.5,6.6,1.4)
    i.left(4,5.2,6.6,0,1.05,'#8a5a2b'); i.left(4.1,5.1,6.6,0,.95,'#5e3a17'); tower(7.5,5.5,2.4)
# ---------------------------------------------------------------- icons and frame
L=lambda d,c='#fff',w=8:f'<path d="{d}" fill="none" stroke="{c}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round"/>'
R=lambda x,y,w,h,c,r=0:f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{c}"/>'
def mini(f,ox,oy,t):
    i=Iso(ox,oy,t); f(i); return i.svg()
IC={
'Stanza':R(10,16,80,68,'#c9b2f2')+L('M10 16H90V84H56M34 84H10V16','#fff',10),
'Muro':mini(lambda i:i.box(0,0,0,1.6,.35,1.3,'#ff9d6b'),36,56,58)+L('M37 44L82 66M37 60L82 82','#c9572a',3),
'Porta':R(26,8,48,86,'#8a5a2b',4)+R(33,16,34,30,'#a8742f',3)+R(33,52,34,34,'#a8742f',3)+'<circle cx="64" cy="52" r="5" fill="#ffd45c"/>',
'Finestra':R(12,14,76,72,'#fff',5)+R(20,22,27,26,'#6fd3ff')+R(53,22,27,26,'#6fd3ff')+R(20,54,27,24,'#6fd3ff')+R(53,54,27,24,'#6fd3ff'),
'Mobili':mini(lambda i:sofa(i,0,0,1.6,'#2f9df4'),42,34,56),
'Pavimento':'<path d="M50 14L94 50L50 86L6 50Z" fill="#ffe9b8"/><path d="M50 14L72 32L50 50L28 32ZM50 50L72 68L50 86L28 68Z" fill="#e8b45c"/>',
'Colore':'<g transform="rotate(38 50 50)">'+R(20,6,60,24,'#e23c36',6)+L('M50 32V52','#c9d2e6',7)+R(41,52,18,44,'#8a5a2b',7)+'</g>',
'Tetto':mini(lambda i:i.hip(0,0,1.7,1.4,0,.9,'#e23c36'),46,38,58),
'Giardino':'<circle cx="50" cy="36" r="30" fill="#34b257"/><path d="M71 15A30 30 0 0 1 29 57A38 38 0 0 0 71 15Z" fill="#25913f"/>'+R(44,60,12,34,'#8a5a2b',3),
'Scale':''.join(R(10+20*k,70-18*k,20,24+18*k,('#ffd45c','#ffc52b')[k%2]) for k in range(4)),
'Gomma':'<g transform="rotate(-32 50 50)">'+R(8,32,84,38,'#ff8fa8',8)+R(44,32,48,38,'#fff',8)+R(44,32,14,38,'#fff')+'</g>',
'Sposta':L('M50 10V90M10 50H90M38 22L50 10L62 22M38 78L50 90L62 78M22 38L10 50L22 62M78 38L90 50L78 62','#fff',8),
}
ST=f'<svg width="24" height="24" viewBox="0 0 24 24" aria-hidden="true"><path d="%s" fill="none" stroke="currentColor" stroke-width="3" stroke-linecap="round" stroke-linejoin="round"/></svg>'
def btn(x,y,w,label,bg='#fff',icon='',fg=NIGHT): return f'<button style="{BTN}position: absolute; left: {x}px; top: {y}px; width: {w}px; height: 44px; border-radius: 22px; background: {bg}; color: {fg}; font-weight: 700; font-size: 18px; display: flex; align-items: center; justify-content: center; gap: 7px">{icon}{label}</button>'
def tools(names,on):
    o=''
    for k,n in enumerate(names):
        o+=f'<button aria-label="{n}" style="{BTN}position: absolute; left: 8px; top: {72+k*57.5}px; width: 84px; height: 54px; border-radius: 12px; background: {"#ffd45c" if n==on else "#59237c"}; color: {NIGHT if n==on else "#fff"}"><svg width="30" height="30" viewBox="0 0 100 100" aria-hidden="true" style="position: absolute; left: 27px; top: 3px">{IC[n]}</svg><span style="position: absolute; left: 0; width: 100%; top: 34px; text-align: center; font-size: 14px; font-weight: 600; line-height: 1.2">{n}</span></button>'
    return o
def frame(title,name,mode,left,on,body,right,modes=('Pianta','Modello')):
    seg=f'<div style="position: absolute; left: 300px; top: 10px; width: 236px; height: 44px; border-radius: 22px; background: #59237c"></div>'
    for k,m in enumerate(modes): seg+=f'<button style="{BTN}position: absolute; left: {304+k*114}px; top: 14px; width: 114px; height: 36px; border-radius: 18px; background: {"#ffd45c" if m==mode else "transparent"}; color: {NIGHT if m==mode else "#fff"}; font-weight: 700; font-size: 18px">{m}</button>'
    top=btn(20,10,112,'Home',icon=N['HOME'])+f'<h1 style="position: absolute; left: 146px; top: 20px; margin: 0; width: 150px; white-space: nowrap; font-size: 20px; font-weight: 700; color: #fff; line-height: 1.2">{name}</h1>'+seg+btn(550,10,44,'',icon=ST%'M8 4L3 9L8 14M3 9H14A6 6 0 0 1 14 21H8')+btn(602,10,72,'Apri')+btn(682,10,98,'Salva','#ffd45c',N['DISK'])
    return page(title,'Rubik',(f'background: {NIGHT};',top+tools(left,on)+f'<svg width="584" height="400" viewBox="0 0 584 400" aria-hidden="true" style="position: absolute; left: 104px; top: 72px">{body}</svg>'+right))
def tray(cells,on=0,label=''):
    o=f'<div style="position: absolute; left: 696px; top: 72px; width: 96px; font-size: 14px; font-weight: 600; text-align: center; color: #fff; line-height: 1.2">{label}</div>'
    for k,c in enumerate(cells):
        o+=f'<button style="{BTN}position: absolute; left: 700px; top: {94+k*76}px; width: 88px; height: 72px; border-radius: 12px; background: {"#ffd45c" if k==on else "#59237c"}"><svg width="88" height="72" viewBox="0 0 88 72" aria-hidden="true" style="position: absolute; left: 0; top: 0">{c}</svg></button>'
    return o
# ---------------------------------------------------------------- board 1: the floor plan, seen from above
c=48; ox,oy=76,34
X=lambda v:round(ox+v*c,1); Y=lambda v:round(oy+v*c,1)
def r(x,y,w,h,f,rr=0,e=''): return f'<rect x="{X(x)}" y="{Y(y)}" width="{round(w*c,1)}" height="{round(h*c,1)}" rx="{rr}" fill="{f}" {e}/>'
b='<rect width="584" height="400" fill="#f6f1ff"/>'+''.join(f'<path d="M{X(k)} 0V400" stroke="#dccff0" stroke-width="1"/>' for k in range(-1,11))+''.join(f'<path d="M0 {Y(k)}H584" stroke="#dccff0" stroke-width="1"/>' for k in range(0,8))
rooms=[(0,0,5,4,'#f5d6a0','Soggiorno'),(5,0,4,4,'#ffeec4','Cucina'),(0,4,4,3,'#d9c8f7','Camera'),(4,4,2,3,'#bfe9f8','Bagno'),(6,4,3,3,'#ffd3e5','Cameretta')]
for x,y,w,h,f,n in rooms: b+=r(x,y,w,h,f)
o='stroke="#35104f" stroke-width="2"'
b+=r(1.3,.15,2.2,.9,'#6fb9f7',6,o)+r(1.5,.4,1.8,.6,'#2f9df4',4)+r(1.9,1.5,1.1,.6,'#d9a05a',4,o)+r(4.1,.15,.65,.5,'#c98a3d',2,o)
b+=r(5.2,.12,2.7,.6,'#fff',3,o)+r(5.45,.22,.6,.38,'#c3cbe2',5,o)+''.join(f'<circle cx="{X(q)}" cy="{Y(.42)}" r="7" fill="#1d1d2b"/>' for q in(6.95,7.4))+r(8.15,.12,.7,.65,'#dfe6f2',3,o)
b+=''.join(r(q,v,.4,.35,'#e23c36',4,o) for q in(6.2,7.3) for v in(1.35,2.45))+r(6,1.6,1.9,.95,'#d9a05a',5,o)
b+=r(.3,4.4,1.5,2.05,'#fff',5,o)+r(.3,5.1,1.5,1.35,'#8b5cf0',5,o)+r(.5,4.5,1.1,.42,'#eaf4ff',4,o)+r(2.4,4.25,1.4,.5,'#d9a05a',3,o)
b+=r(4.13,4.7,.64,1.9,'#fff',8,o)+r(4.22,4.85,.46,1.6,'#6fd3ff',8)+r(5.4,5.75,.4,.6,'#fff',8,o)
b+=r(6.25,4.5,1.05,1.95,'#fff',5,o)+r(6.25,5.15,1.05,1.3,'#e23c36',5,o)+r(8.3,4.3,.5,1.2,'#ffc52b',3,o)
def wall(x0,y0,x1,y1,w=9): return f'<path d="M{X(x0)} {Y(y0)}L{X(x1)} {Y(y1)}" stroke="{NIGHT}" stroke-width="{w}" stroke-linecap="square"/>'
B=7
b+=wall(0,0,9,0)+wall(0,0,0,B)+wall(9,0,9,2.6)+wall(9,3.6,9,B)+wall(0,B,9,B)+wall(5,0,5,1.4,7)+wall(5,2.4,5,4,7)+wall(0,4,1.4,4,7)+wall(2.3,4,4.4,4,7)+wall(5.2,4,6.9,4,7)+wall(7.8,4,9,4,7)+wall(4,4,4,B,7)+wall(6,4,6,B,7)
def win(x0,y0,x1,y1): return f'<path d="M{X(x0)} {Y(y0)}L{X(x1)} {Y(y1)}" stroke="#fff" stroke-width="9"/><path d="M{X(x0)} {Y(y0)}L{X(x1)} {Y(y1)}" stroke="#2f9df4" stroke-width="4"/>'
b+=win(1.1,0,2.5,0)+win(6.2,0,7.6,0)+win(0,1.5,0,2.9)+win(0,5,0,6)+win(9,4.8,9,5.9)
def door(x,y,w,a): # hinge, width, direction
    e={'n':(x+w,y,x,y-w,0),'s':(x+w,y,x,y+w,1),'e':(x,y+w,x+w,y,0)}[a]
    return f'<path d="M{X(x)} {Y(y)}L{X(e[2])} {Y(e[3])}A{w*c} {w*c} 0 0 {1-e[4]} {X(e[0])} {Y(e[1])}" fill="rgba(255,255,255,.5)" stroke="#8a5a2b" stroke-width="3"/>'
b+=door(9,2.6,1,'e')+door(1.4,4,.9,'n')+door(4.4,4,.8,'n')+door(6.9,4,.9,'n')+door(5,1.4,1,'e')
for x,y,w,h,f,n in rooms:
    yy={'Soggiorno':2.75,'Cucina':3.3,'Camera':5.6,'Bagno':4.75,'Cameretta':6.8}[n]; xx={'Soggiorno':2.5,'Cucina':5.95,'Camera':2.9,'Bagno':5.38,'Cameretta':7.5}[n]
    m=f'{w*h:g} m²'
    if n=='Cameretta': b+=f'<text x="{X(xx)}" y="{Y(yy)}" text-anchor="middle" font-size="15" font-weight="700" fill="{NIGHT}">{n} {m}</text>'
    else: b+=f'<text x="{X(xx)}" y="{Y(yy)}" text-anchor="middle" font-size="16" font-weight="700" fill="{NIGHT}">{n}</text><text x="{X(xx)}" y="{Y(yy)+17}" text-anchor="middle" font-size="14" font-weight="600" fill="{NIGHT}">{m}</text>'
b+=f'<g stroke="#2f6df4" stroke-width="2" fill="none"><path d="M{X(0)} 12H{X(9)}M{X(0)} 6V18M{X(9)} 6V18"/></g><rect x="{X(4.5)-24}" y="0" width="48" height="23" fill="#f6f1ff"/><text x="{X(4.5)}" y="17" text-anchor="middle" font-size="15" font-weight="700" fill="#2f6df4">9 m</text>'
def one(f,ox,oy,t):
    i=Iso(ox,oy,t); f(i); return i.svg()
furn=[one(lambda i:sofa(i,0,0,1.7,'#2f9df4'),36,24,34),one(lambda i:bed(i,0,0,1.2,2,'#8b5cf0'),52,14,32),one(lambda i:table(i,0,0,1.5,1),40,28,38),one(lambda i:(i.box(0,0,0,1.5,.6,.65,'#ffffff'),i.box(0,0,.65,1.5,.62,.72,'#8b5cf0')),34,30,40),one(lambda i:i.box(0,0,0,1,.5,1.5,'#c98a3d'),40,40,36)]
P1=frame('Pianta','Casa 1','Pianta',['Stanza','Muro','Porta','Finestra','Mobili','Pavimento','Gomma'],'Mobili',b,tray(furn,0,'Mobili'))
# ---------------------------------------------------------------- board 2: the same house as a model, open from above
sky='<defs><linearGradient id="s" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#59237c"/><stop offset="1" stop-color="#7d4fa3"/></linearGradient></defs><rect width="584" height="400" fill="url(#s)"/>'
i=Iso(292,98,53); cut_house(i)
def pillm(x,y,w,t,on): return f'<rect x="{x}" y="{y}" width="{w}" height="32" rx="16" fill="{"#ffd45c" if on else NIGHT}"/><text x="{x+w/2}" y="{y+22}" text-anchor="middle" font-size="16" font-weight="700" fill="{NIGHT if on else "#fff"}">{t}</text>'
turn=f'<circle cx="540" cy="358" r="24" fill="#fff"/><path d="M550 350A12 12 0 1 0 552 362M552 342V352H542" fill="none" stroke="{NIGHT}" stroke-width="4" stroke-linecap="round" stroke-linejoin="round"/>'
fl=lambda on:pillm(12,12,86,'Tetto',on==2)+pillm(12,50,86,'Piano 2',on==1)+pillm(12,88,86,'Piano 1',on==0)
pal=lambda cs,l:f'<div style="position: absolute; left: 696px; top: 72px; width: 96px; font-size: 14px; font-weight: 600; text-align: center; color: #fff; line-height: 1.2">{l}</div>'+''.join(f'<button aria-label="Colore" style="{BTN}position: absolute; left: {701+k%2*46}px; top: {98+k//2*46}px; width: 40px; height: 40px; border-radius: 50%; background: {q};{" box-shadow: 0 0 0 3px #35104f, 0 0 0 6px #ffd45c" if k==1 else ""}"></button>' for k,q in enumerate(cs))
CS=['#ffffff','#fff1d6','#ffc52b','#ffb36b','#e23c36','#ff8fd0','#b9a2ff','#8b5cf0','#6fd3ff','#2f6df4','#9be05a','#34b257','#c98a3d','#8a5a2b','#9aa6c4','#1d1d2b']
P2=frame('Modello aperto','Casa 1','Modello',['Mobili','Pavimento','Colore','Scale','Tetto','Giardino','Sposta'],'Colore',sky+i.svg()+fl(0)+turn,pal(CS,'Muri'))
i=Iso(262,150,52); finished(i)
day='<defs><linearGradient id="d" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#6fc6ff"/><stop offset="1" stop-color="#d6f1ff"/></linearGradient></defs><rect width="584" height="400" fill="url(#d)"/><circle cx="520" cy="54" r="26" fill="#ffd45c"/><path d="M400 70a16 16 0 0 1 4-31a22 22 0 0 1 42-3a17 17 0 0 1 4 34z" fill="#fff"/>'
gar=[one(lambda i:i.tree(0,0,.9),44,58,38),one(lambda i:(i.top(0,0,1.7,1.4,0,'#d9cfe6'),i.top(.12,.12,1.58,1.28,0,'#5fc8f5')),38,16,48),one(lambda i:[i.box(q,0,0,q+.12,.1,.7,'#ffffff') for q in(0,.3,.6,.9,1.2)]+[i.box(0,.1,.35,1.35,.14,.48,'#ffffff')],26,34,48),one(lambda i:(i.bush(0,0),i.ball(.1,.1,.42,.05,'#ff8fd0'),i.ball(-.1,.2,.4,.05,'#ffd45c')),44,44,70),one(lambda i:(i.box(0,0,.25,1.5,.45,.35,'#c98a3d'),i.box(0,0,.35,1.5,.1,.8,'#c98a3d')),32,34,42)]
P3=frame('Modello finito','Casa 1','Modello',['Mobili','Pavimento','Colore','Scale','Tetto','Giardino','Sposta'],'Giardino',day+i.svg()+fl(2)+turn,tray(gar,0,'Giardino'))
i=Iso(272,166,52); castle(i)
blk=[one(lambda i:i.box(0,0,0,1,1,.8,'#b9c0d6'),44,30,42),one(lambda i:i.box(0,0,0,1.8,.5,.8,'#b9c0d6'),32,30,38),one(lambda i:(i.poly([(0,1,0),(1,1,0),(.5,.5,1.2)],'#e23c36'),i.poly([(1,0,0),(1,1,0),(.5,.5,1.2)],sh('#e23c36',.75))),44,32,50),one(lambda i:(i.left(0,1.2,0,0,1.2,'#8a5a2b'),i.left(.12,1.08,0,0,1.08,'#5e3a17')),30,42,44),one(lambda i:i.top(0,0,1.4,1.4,0,'#5fc8f5'),44,16,48)]

IC['Blocchi']=mini(lambda i:i.box(0,0,0,1,1,.9,'#ff9d6b'),50,42,72); IC['Torri']=R(26,30,48,64,'#b9c0d6')+'<path d="M20 32L50 2L80 32Z" fill="#e23c36"/>'+R(43,48,14,22,NIGHT,7); IC['Porte']=IC['Porta']; IC['Acqua']='<path d="M50 6C74 38 82 50 82 64A32 32 0 0 1 18 64C18 50 26 38 50 6Z" fill="#5fc8f5"/>'
P4=frame('Blocchi','Castello 1','Modello',['Blocchi','Torri','Porte','Tetto','Acqua','Giardino','Gomma'],'Blocchi',day+i.svg()+turn,tray(blk,0,'Blocchi'))
if __name__=='__main__':
    for k,v in dict(CasaPianta=P1,CasaModello=P2,CasaFinita=P3,CasaBlocchi=P4).items(): open(f'project/{k}.dc.html','w').write(v)
