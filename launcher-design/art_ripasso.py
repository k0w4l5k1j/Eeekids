# Pictures of 0.6.0: the moon of Ripasso, its example, and the stickers of the second album that were too small. python3 art_ripasso.py OUTDIR
import subprocess,sys,os
from PIL import Image
mine=os.path.dirname(os.path.abspath(__file__)); base=mine+'/mercato'; final=sys.argv[1]
whole=open(base+'/art_mercato.py').read(); here=base
sys.argv=[sys.argv[0],'/tmp']; exec(whole[:whole.index('W=1000;x=y=rh=0')].replace('os.path.abspath(__file__)',"os.path.abspath(base+'/x')"))
S={}
for n,d in goods.items(): add('adesivo_'+n,200,200,G(100,100,4.4,d))
can={'__name__':'art','__file__':'x'}; exec(open(mine+'/art_canzoni.py').read(),can)
for n,w,h,b in can['sp']:
    if n[:2]=='g_': add('adesivo_'+n[2:],200,200,f'<svg width="200" height="200" viewBox="0 0 {w} {h}">'+b.split('>',1)[1])
# a circle that comes back round a question mark
arrow=lambda c,w: f'<path d="M-25 -12A28 28 0 1 1 -28 6" fill="none" stroke="{c}" stroke-width="{w}" stroke-linecap="round"/>'+P('M-36 -27L-33 -2L-12 -14Z',c)
q=T(0,13,'?',38,K,700,'middle')
add('moon_ripasso',120,120,C(60,60,58,'#8fe0b4')+P('M74 4A58 58 0 0 1 74 116A80 80 0 0 0 74 4Z','#62c592')+C(24,42,7,'#74d3a2')+C(36,98,6,'#74d3a2')+G(60,60,1.12,C(0,0,21,'#fff')+arrow(K,7)+q))
def card(x,t,c,k): return G(x,60,1,R(-46,-34,92,68,'#fff',14)+T(0,-4,t,19,K,700,'middle')+R(-34,8,68,16,c,8)+T(0,20.5,k,11.5,K,700,'middle'))
add('esempio_ripasso',340,120,R(0,0,340,120,'#59237c',18)+card(62,'7 × 8','#ffd45c','domani')+card(170,'7 × 8','#8fe0b4','tra 3 giorni')+card(278,'7 × 8','#8fe0b4','tra 7 giorni')+L('M112 60L118 60M220 60L226 60','#fff',4))
out=final
exec(whole[whole.index('W=1000;x=y=rh=0'):])
