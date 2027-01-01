from PIL import Image,ImageDraw
import os
S=os.path.dirname(os.path.abspath(__file__))+'/esempio/'; A=os.path.dirname(os.path.abspath(__file__))+'/../vm/system/base/art/'
def rnd(im,n):
    im=im.convert('RGB').resize((317,190),Image.LANCZOS); m=Image.new('L',(1268,760),0); ImageDraw.Draw(m).rounded_rectangle((0,0,1267,759),56,fill=255); im.putalpha(m.resize((317,190),Image.LANCZOS)); im.save(A+'esempio_animali%d.png'%n)
def on(im):
    d=ImageDraw.Draw(im); d.rectangle((140,0,199,61),fill=im.getpixel((3,3)) ); return im   # without the "?"
rnd(Image.open(S+'c5z.png'),1); rnd(Image.open(S+'c53.png'),2); rnd(Image.open(S+'q2a.png'),3)
bg=Image.open(A+'animali_fondo_mare.png').convert('RGBA').crop((0,0,600,360)).resize((800,480),Image.LANCZOS)
def st(n,w,x,y,f=0):
    a=Image.open(A+'animali_g_%s.png'%n).convert('RGBA'); a=a.resize((w,a.height*w//a.width),Image.LANCZOS); a=a.transpose(Image.FLIP_LEFT_RIGHT) if f else a; bg.alpha_composite(a,(x,y))
st('leone',300,60,190); st('polpo',250,470,220,1); st('pinguino',120,380,60)
d=ImageDraw.Draw(bg)
from PIL import ImageFont
F=ImageFont.truetype(A+'Rubik-Bold.ttf',38)
d.rounded_rectangle((40,40,330,130),40,fill='white'); d.polygon([(200,125),(250,125),(262,175)],fill='white'); d.text((185,85),'Bel posto!',font=F,fill='#35104f',anchor='mm')
rnd(bg,4)
