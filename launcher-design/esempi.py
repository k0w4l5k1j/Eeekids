# The small pictures of the first help page, cut from pictures of the screen: esempi.py FOLDER-OF-SCREENS OUT
import sys
from PIL import Image,ImageDraw
S,O=sys.argv[1:3]
for src,(a,b),out in (('e_stage',(62,470),'canzoni_es1'),('e_edit',(60,480),'canzoni_es2'),('e_k7',(64,430),'ritmi_es1'),('e_grid',(60,420),'ritmi_es2')):
    i=Image.open(f'{S}/{src}.png').convert('RGB').crop((0,a,800,b)); h=round((b-a)*.45); i=i.resize((360,h),Image.LANCZOS)
    m=Image.new('L',(1440,h*4),0); ImageDraw.Draw(m).rounded_rectangle((0,0,1439,h*4-1),56,fill=255); i.putalpha(m.resize((360,h),Image.LANCZOS)); i.save(f'{O}/{out}.png',optimize=True)
