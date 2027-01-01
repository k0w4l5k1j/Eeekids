# The calculator of ground1 goes away: the stall takes its place.
# Preview: the market stall on the ground of the planet Matematica, made from the launcher's own pictures and places
import subprocess
from PIL import Image
src=open('gen.py').read(); exec(src[:src.index('S={}')])
def stand(on):
    b='<ellipse cx="0" cy="66" rx="112" ry="13" fill="#3498cf" opacity=".7"/>'
    body=R(-84,-34,8,98,'#7a4420',3)+R(76,-34,8,98,'#7a4420',3)+R(-76,-30,152,46,'#35104f',0,'opacity=".28"')
    body+=''.join(G(x,-6,.95,C(0,2,11,c)+C(-4,-2,3,'#fff','opacity=".5"')+L('M0 -9Q1 -13 5 -15','#7a4420',2.5)) for x,c in ((-60,'#d9394a'),(-38,'#d9394a'),(-49,'#e8505f')))
    body+=G(0,-2,.72,bread())+G(32,-2,.72,bread())+''.join(C(x,y,8,'#ff9a3d')+C(x-3,y-3,2.4,'#ffd0a0') for x,y in ((56,0),(68,0),(62,-11)))
    body+=R(-90,8,180,56,'#a9632f',6)+R(-90,8,180,9,'#f0b765',4)+''.join(R(-82+i*42,24,38,34,'#b87038',5) for i in range(4))
    body+=G(-62,41,1,coin(200,14))+G(62,41,1,coin(50,14))
    for i in range(8):
        c=('#2c9e4b','#fff')[i%2];x=-104+i*26; body+=P(f'M{x+8*(1-(i)/4):.1f} -74H{x+26+8*(1-(i+1)/4):.1f}L{x+26} -36H{x}Z',c)+P(f'M{x} -37H{x+26}V-30A13 11 0 0 1 {x} -30Z',c)
    body+=R(-46,28,92,26,'#fff',13)+T(0,47,'Mercato',17,K,700,'middle')
    glow=R(-114,-84,228,158,'none',22,f'stroke="{SUN}" stroke-width="5"') if on else ''
    return b+glow+body
def page(on):
    b=I('bg_sky',0,0,800,480)+C(400,610,250,'#6fd3ff')+P('M500 381A250 250 0 0 1 650 610A330 330 0 0 0 500 381Z','#3498cf')+'<g fill="#3498cf" opacity=".55"><ellipse cx="290" cy="446" rx="34" ry="13"/><ellipse cx="478" cy="456" rx="24" ry="9"/></g>'
    pts=[(88,306),(214,172),(400,138),(586,172),(712,306)]
    import math
    for (ax,ay),(bx,by) in zip(pts,pts[1:]):
        n=math.hypot(bx-ax,by-ay);q=74
        while q<n-74: b+=C(ax+(bx-ax)*q/n,ay+(by-ay)*q/n,1.5,'#e9d8ff'); q+=13
    for (x,y),(i,n) in zip(pts,(('meteoriti','Meteoriti'),('tabelline','Tabelline'),('geometria','Geometria'),('robot','Robot'),('pizzeria','Pizzeria'))):
        b+=R(x-76,y+66,152,30,'#35104f')+C(x,y,64,'#35104f')+I('moon_'+i,x-60,y-60,120,120)+T(x,y+87,n,20,'#fff',700,'middle')
    b+=G(400,336,.92,stand(on))
    b+=I('b_indietro',12,2,BW,BH)+T(200,40,'Pianeta Matematica',24)
    if on: b+=R(258,432,284,36,K,17)+T(400,456,'Fai la spesa, prendi il treno, cucina',16,'#fff',500,'middle')
    return b
art=here+'/../../vm/system/base/art/'
GW,GH=Image.open(art+'ground1.png').size; BW,BH=Image.open(art+'b_indietro.png').size
css='<style>@font-face{font-family:Rubik;font-weight:700;src:url(%sRubik-Bold.ttf)}@font-face{font-family:Rubik;font-weight:500;src:url(%sRubik-Medium.ttf)}body{margin:0}svg{display:block;font-family:Rubik}</style>'%(F,F)
open('/tmp/pi.html','w').write('<!doctype html><meta charset=utf-8>'+css+''.join(f'<svg width="800" height="480" viewBox="0 0 800 480">{page(o)}</svg>' for o in (0,1)))
subprocess.run(['google-chrome','--headless','--no-sandbox','--disable-gpu','--hide-scrollbars','--allow-file-access-from-files','--window-size=800,960','--virtual-time-budget=3000','--screenshot=/tmp/pi.png','file:///tmp/pi.html'],stderr=subprocess.DEVNULL)
im=Image.open('/tmp/pi.png').convert('RGB');o=Image.new('RGB',(800,976),'#fff');o.paste(im.crop((0,0,800,480)),(0,0));o.paste(im.crop((0,480,800,960)),(0,496));o.save('bancarella-sul-pianeta.png')
