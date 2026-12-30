# Makes the pictures and the data of "Bandiere". Usage: python3 art_bandiere.py FLAGS ART    FLAGS = flags/4x3 of the npm package flag-icons 7 (MIT licence); ART = base/art, which holds mondo_dati.h and mondo_bandiere.png
#   bandiere_XXX.png  320 x 240, one for each country;  bandiere_z_XXX.png  320 x 240, the areas of a flag that can be coloured (grey = number of the area)
#   bandiere_dati.h   which flags look alike, which can be coloured and how
import re,sys,io,os
import numpy as np
from scipy import ndimage
from PIL import Image
import cairosvg
from concurrent.futures import ProcessPoolExecutor
F,OUT=sys.argv[1:3]
co=re.findall(r'^ \{"([A-Z]{3})"',open(f'{OUT}/mondo_dati.h',encoding='utf8').read(),re.M);assert len(co)==197
ISO=dict(l.split('=') for l in open('mondo/iso.txt').read().split())
W,H=320,240
PAL={'rosso':(214,40,50),'arancio':(255,130,30),'giallo':(255,210,40),'verde':(20,140,70),'azzurro':(90,180,235),'blu':(20,50,140),'bianco':(255,255,255),'nero':(20,20,24)}
PN=list(PAL);PA=np.array([PAL[n] for n in PN],float)
def rend(c,crisp):
    s=open(f'{F}/{ISO[c].lower()}.svg').read()
    if crisp: s=s.replace('<svg ','<svg shape-rendering="crispEdges" ',1)
    k=1 if crisp else 3
    im=Image.open(io.BytesIO(cairosvg.svg2png(bytestring=s.encode(),output_width=W*k,output_height=H*k))).convert('RGBA')
    b=Image.new('RGBA',im.size,(255,255,255,255));b.alpha_composite(im);im=b.convert('RGB')
    return im if crisp else im.resize((W,H),Image.LANCZOS)
def cls(p):
    r,g,b=[float(v) for v in p]
    import colorsys
    h,s,v=colorsys.rgb_to_hsv(r/255,g/255,b/255);h*=360
    if v<.2: return 7
    if s<.16: return 6 if v>.75 else -1
    if h<14 or h>335: return 0 if v>.42 else -1
    if h<41: return 1 if s>.6 else -1
    if h<66: return 2
    if h<175: return 3
    if h<250: return 4 if v>.66 and (h<214) and s<.95 or (h<205 and v>.6) else 5
    return -1
def one(c):
    im=rend(c,0);im.quantize(96,method=Image.MEDIANCUT,dither=0).save(f'{OUT}/bandiere_{c}.png',optimize=True)
    a=np.array(rend(c,1));flat=(a[...,0].astype(int)<<16)|(a[...,1].astype(int)<<8)|a[...,2]
    small=np.array(im.resize((12,9),Image.BOX),float)
    n=0;z=np.zeros((H,W),np.uint8);cols=[];ok=1
    vals,cnt=np.unique(flat,return_counts=True)
    for v,k in zip(vals,cnt):
        lab,m=ndimage.label(flat==v)
        for i in range(1,m+1):
            q=lab==i;s=int(q.sum())
            if s<60: 
                ok&= s<10
                if s>=10: continue
            else:
                n+=1
                if n>12: ok=0;break
                z[q]=n;cols.append((cls(((v>>16)&255,(v>>8)&255,v&255)),s))
        if not ok: break
    if ok and (n<2 or any(x[0]<0 for x in cols) or min(x[1] for x in cols)<190): ok=0
    if ok and (z==0).any():
        idx=ndimage.distance_transform_edt(z==0,return_distances=False,return_indices=True);z=z[tuple(idx)]
    if ok: Image.fromarray(z*20).save(f'{OUT}/bandiere_z_{c}.png',optimize=True)
    return c,small,[x[0] for x in cols] if ok else None
if __name__=='__main__':
    with ProcessPoolExecutor(4) as ex: R=list(ex.map(one,co))
    S=np.array([r[1] for r in R])
    out=['/* Made by art_bandiere.py: do not edit. Flags: flag-icons, MIT. */','/* for each country of mondo_dati.h: the six flags that look most like its own */','static const unsigned char ALIKE[NC + 1][6] = {{0},']
    TW={'TCD','MCO','LUX'}
    for i,c in enumerate(co):
        d=np.sqrt(((S-S[i])**2).sum(-1)).mean((1,2));o=[j for j in np.argsort(d) if j!=i and co[j] not in TW][:6]
        out.append(' {'+', '.join(str(j+1) for j in o)+'}, /* '+c+': '+' '.join(co[j] for j in o)+' */')
    out.append('};')
    P=[(i+1,r[0],r[2]) for i,r in enumerate(R) if r[2] and r[0] not in TW|{'NPL'}]
    P.sort(key=lambda p:(len(p[2]),p[0]))
    out+=['/* the flags that can be coloured, from the simplest; colours: '+', '.join(f'{i} {n}' for i,n in enumerate(PN))+' */','static const struct { unsigned char who, n; signed char col[12]; } PAINT[] = {']
    out+=[' {%d, %d, {%s}}, /* %s */'%(i,len(k),', '.join(map(str,k)),c) for i,c,k in P]+['};','#define NPAINT ((int)SDL_arraysize(PAINT))','']
    open(f'{OUT}/bandiere_dati.h','w').write('\n'.join(out))
    print(len(P),'paintable')
    sheet=np.array(Image.open(f'{OUT}/mondo_bandiere.png').convert('RGBA').convert('RGB'),float)
    for i,c in enumerate(co):
        x,y=i%14*72,i//14*54;m=sheet[y+8:y+46,x+8:x+64];b=np.array(Image.open(f'{OUT}/bandiere_{c}.png').convert('RGB').resize((72,54),Image.BOX),float)[8:46,8:64];e=np.abs(m-b).mean()
        if e>14: print('differs',c,round(e,1))
