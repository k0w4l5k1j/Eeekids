# Makes the maps and mondo_dati.h of the app "Mondo". Usage: python3 dati.py INPUT OUT
#   INPUT/geo: ne_10m_admin_0_countries_ita.geojson, ne_10m_lakes.geojson, adm1.geojson (= ne_50m_admin_1_states_provinces), places.geojson (= ne_10m_populated_places_simple)   Natural Earth, public domain
#   INPUT/cldr/cldr-core: npm package cldr-core (Unicode licence), for the number of people
# Map pictures: R = country number (1-197, 198 Asian Russia, 199 other land, 201-206 other land of a continent on the world map), G = how much of the pixel is land, B = how much is border
import json,math,os,sys,pickle
from multiprocessing import Pool
import numpy as np
from PIL import Image,ImageDraw
from shapely.geometry import shape,box
from shapely.ops import transform,unary_union
from shapely.affinity import translate
IN,OUT=sys.argv[1],sys.argv[2]
CON=['EU','AF','AS','NA','SA','OC'];C=[];cont=0
for l in open(os.path.dirname(os.path.abspath(__file__))+'/paesi.txt',encoding='utf8'):
    l=l.rstrip('\n')
    if l.startswith('## '): cont=CON.index(l[3:])+1
    elif l and l[0]!='#': C.append((cont,*l.split('|')))
C.sort(key=lambda c:c[0])
ID={c[1]:i+1 for i,c in enumerate(C)};N=len(C);assert N==197
load=lambda n:json.load(open(f'{IN}/geo/{n}.geojson'))['features']
polys=lambda g:[q for q in getattr(g,"geoms",[g]) if q.geom_type=="Polygon" and not q.is_empty]
def countries():
    p=f'{IN}/dati.pkl'
    if os.path.exists(p): return pickle.load(open(p,'rb'))
    F=load('ne_10m_admin_0_countries_ita');G={f['properties']['ADM0_A3']:shape(f['geometry']).buffer(0) for f in F}
    iso={f['properties']['ADM0_A3']:f['properties']['ISO_A2_EH'] for f in F}
    iso.update(KOS='XK',PSX='PS',SDS='SS')
    K=list(ID);near={k:set() for k in K}
    B={k:G[k].buffer(.002) for k in K}
    for i,a in enumerate(K):
        for b in K[i+1:]:
            if box(*B[a].bounds).intersects(box(*B[b].bounds)) and B[a].intersects(B[b]):
                w=B[a].intersection(B[b]).area/.004                 # about the length of the border in degrees
                if w>.02 or b in('SMR','VAT','MCO') or a in('SMR','VAT','MCO'): near[a].add(b); near[b].add(a)
    pickle.dump((G,iso,near),open(p,'wb'));return G,iso,near
G,ISO,NEAR=countries()
from shapely.geometry import Polygon
G['GAP']=unary_union([Polygon(r) for q in polys(unary_union(list(G.values()))) for r in q.interiors if .05<Polygon(r).area<2]).buffer(.01)   # argued land that belongs to nobody in the file
NEAR['BWA'].add('ZMB');NEAR['ZMB'].add('BWA')                  # a border of only 150 metres
PLC={}
for f in sorted(load('places'),key=lambda f:f['properties']['featurecla']!='Admin-0 capital'):     # the real capital before a second one (alt)
    p=f['properties']
    if p['featurecla'].startswith('Admin-0 cap') and p['adm0_a3'] not in PLC: PLC[p['adm0_a3']]=(p['latitude'],p['longitude'])
PLC.update({'GNQ':(1.59,10.82),'KOS':(42.667,21.166),'PSX':(31.90,35.20),'ISR':(31.78,35.22),'SDS':(4.85,31.6),'BDI':(-3.43,29.92),'TZA':(-6.18,35.75),'CIV':(6.82,-5.28),'BEN':(6.49,2.62),'LKA':(6.89,79.92),'BOL':(-19.04,-65.26),'ZAF':(-25.75,28.19),'MMR':(19.75,96.1),'NGA':(9.06,7.49),'KAZ':(51.17,71.43),'PLW':(7.5,134.62),'NLD':(52.37,4.89),'NRU':(-.547,166.92),'KIR':(1.33,173.0),'CHL':(-33.45,-70.67)})
def laea(lon,lat,l0,p0):
    l,p=math.radians(lon-l0),math.radians(lat);q=math.radians(p0)
    k=math.sqrt(2/max(1e-9,1+math.sin(q)*math.sin(p)+math.cos(q)*math.cos(p)*math.cos(l)))*6371
    return k*math.cos(p)*math.sin(l),-k*(math.cos(q)*math.sin(p)-math.sin(q)*math.cos(p)*math.cos(l))
VW,VH,Z=456,400,2.5
# centre, then places that must be inside
VIEW={1:(14,52,[(-24.3,65),(33.5,34.6),(14,71.6),(14,34.2),(-10,38)],6),2:(17,2,[(17,38),(17,-35.5),(-25.5,15),(58,-20)],6),3:(85,28,[(25.5,39.5),(146,44),(100,-11.5),(80,56),(127.5,-9)],8),4:(-88,40,[(-158,58),(-52,50),(-80,6.5),(-100,72.5),(-59,13)],4),5:(-60,-20,[(-60,13.5),(-60,-56.5)],14),6:(156,-15,[(113,-24),(188.5,-14),(150,15),(170,-47.5),(134,8)],10)}
def view(c):
    l0,p0,pts,pad=VIEW[c];q=[laea(a,b,l0,p0) for a,b in pts];X=[p[0] for p in q];Y=[p[1] for p in q]
    k=min((VW-pad)/max(1,max(X)-min(X)),(VH-pad)/(max(Y)-min(Y)));cx,cy=(min(X)+max(X))/2,(min(Y)+max(Y))/2
    return lambda lon,lat:(lambda p:((p[0]-cx)*k+VW/2,(p[1]-cy)*k+VH/2))(laea(lon,lat,l0,p0))
LAKES=[shape(f['geometry']).buffer(0) for f in load('ne_10m_lakes') if f['geometry'] and f['properties'].get('scalerank',9)<=2]
def raster(w,h,SS,z,shapes,lakes,lw,at):
    """shapes: (number, polygons, border?) already in map pixels"""
    idm=Image.new('L',(w*SS,h*SS));bo=Image.new('L',(w*SS,h*SS));d=ImageDraw.Draw(idm);e=ImageDraw.Draw(bo)
    frame=box(-20,-20,w+20,h+20)
    def pts(r): return [(x*SS,y*SS) for x,y in r.coords]
    for i,g,b in shapes:
        g=g.intersection(frame).simplify(.3)
        for q in polys(g):
            d.polygon(pts(q.exterior),fill=i)
            for r in q.interiors: d.polygon(pts(r),fill=0)      # what is inside is drawn later (small countries come after)
            if b and q.area>.8:
                for r in[q.exterior,*q.interiors]: e.line(pts(r),fill=255,width=max(1,round(lw*SS)),joint='curve')
    for g in lakes:
        for q in polys(g.intersection(frame)):
            if q.area>6: d.polygon(pts(q.exterior),fill=0); e.polygon(pts(q.exterior),fill=0)
    L=np.array(idm).reshape(h,SS,w,SS).transpose(0,2,1,3).reshape(h,w,SS*SS);B=np.array(bo).reshape(h,SS,w,SS).transpose(0,2,1,3).reshape(h,w,SS*SS)
    s=np.sort(L,2);best=np.zeros((h,w),np.uint8);bc=np.zeros((h,w),np.int16)
    for j in range(SS*SS):                                      # the most common number in each pixel
        v=s[:,:,j];n=(L==v[:,:,None]).sum(2);m=(v>0)&(n>bc);best[m]=v[m];bc[m]=n[m]
    land=(L>0).sum(2)*255//(SS*SS)
    return np.stack([best,land.astype(np.uint8),(B>0).sum(2)*255//(SS*SS)],2).astype(np.uint8)
def project(c,z):
    at=view(c);l0=VIEW[c][0];ar=box(l0-88,-80,l0+88,86)
    pj=lambda x,y,zz=None:tuple(zip(*[(p[0]*z,p[1]*z) for p in(at(a,b) for a,b in zip(x,y))]))
    def go(g):
        q=[translate(g,d) for d in(-360,0,360)];q=[t.intersection(ar).buffer(1e-4) for t in q if t.intersects(ar)]
        return transform(pj,unary_union(q).segmentize(1)).buffer(0) if q else None
    out=[]
    for k,g in G.items():
        own=k in ID and C[ID[k]-1][0]==c
        u=go(g)
        if u is not None and not u.is_empty: out.append((ID[k] if own else 199,u,own))
    out.sort(key=lambda s:(s[2],-s[1].area))
    return at,out,[go(g) for g in LAKES if g.intersects(ar)]
def cont_map(c):
    at,sh,lk=project(c,1);res={}
    for z in(1,Z):
        if z!=1: at,sh,lk=project(c,z)
        w,h=int(VW*z),int(VH*z);o=raster(w,h,4 if z==1 else 3,z,sh,lk,1.0 if z==1 else 1.3,at)
        Image.fromarray(o,'RGB').save(f'{OUT}/mondo_{c}{"" if z==1 else "g"}.png',optimize=True)
        area={i:g.intersection(box(0,0,w,h)).area for i,g,b in sh if b};pos={}
        for cc in C:
            if cc[0]!=c: continue
            i=ID[cc[1]];la,lo=PLC[cc[1]];cp=at(lo+(360 if lo-VIEW[c][0]<-180 else -360 if lo-VIEW[c][0]>180 else 0),la);cp=(cp[0]*z,cp[1]*z)
            dot=area.get(i,0)<(45 if z==1 else 110);x,y=cp
            if not dot:
                d=o[:,:,0]==i
                while d.any():
                    last=d;p=np.pad(d,1);d=d&p[:-2,1:-1]&p[2:,1:-1]&p[1:-1,:-2]&p[1:-1,2:]
                ys,xs=np.nonzero(last);j=len(xs)//2;x,y=xs[j],ys[j]
            if cc[1]=='ISR': x,y=(v*z for v in at(34.9,30.7))            # away from the dot of Palestine
            pos[i]=[x,y,dot,cp]
            assert 0<=x<w and 0<=y<h,(cc[1],x,y)
        for i,p in pos.items():
            if p[2]:
                m=min([math.hypot(p[0]-q[0],p[1]-q[1]) for j,q in pos.items() if j!=i and q[2]] or[99]);p.append(max(2.5,min(5 if z==1 else 8,m*.48)))
            else: p.append(0)
        res[z]=pos
    return c,res
def ee(lon,lat):
    A=(1.340264,-.081106,.000893,.003796);t=math.asin(math.sqrt(3)/2*math.sin(math.radians(lat)))
    return 2*math.sqrt(3)*math.radians(lon-11)*math.cos(t)/(3*(9*A[3]*t**8+7*A[2]*t**6+3*A[1]*t*t+A[0])),-(A[3]*t**9+A[2]*t**7+A[1]*t**3+A[0]*t)
NEUTRAL={'GRL':4,'SAH':2,'PRI':4,'FLK':5,'NCL':6}
def world():
    ru=unary_union([shape(f['geometry']).buffer(.02) for f in load('adm1') if f['properties']['adm0_a3']=='RUS' and f['properties']['region'] in('Urals','Siberian','Far Eastern')])
    k=134;cy=(ee(11,84)[1]+ee(11,-57)[1])/2+.01;ar=box(-169,-58,191,84)
    at=lambda lon,lat:(lambda p:(388+p[0]*k,158+(p[1]-cy)*k))(ee(lon,lat))
    pj=lambda x,y,z=None:tuple(zip(*[at(a,b) for a,b in zip(x,y)]))
    def go(g):
        q=[translate(g,d).intersection(ar) for d in(0,360)];u=unary_union([t.buffer(1e-4) for t in q if not t.is_empty])
        return transform(pj,u.segmentize(3)).buffer(0) if not u.is_empty else None
    L=[(200+NEUTRAL[n] if n in NEUTRAL else 199,G[n]) for n in G if n not in ID]
    for n,i in ID.items():
        g=G[n]
        if n=='RUS': L+=[(198,g.intersection(ru)),(i,g.difference(ru))];continue
        if n=='FRA': L.append((205,g.intersection(box(-56,1,-50,7))));g=g.intersection(box(-10,40,12,52))
        L.append((i,g))
    S=[(i,go(g),i!=199) for i,g in L];S=[s for s in S if s[1] is not None and not s[1].is_empty]
    S.sort(key=lambda s:(s[2],-s[1].area))
    Image.fromarray(raster(776,316,4,1,S,[go(g) for g in LAKES],.55,at),'RGB').save(f'{OUT}/mondo_0.png',optimize=True)
def silhouettes():
    W,H=96,60;sh=Image.new('L',(W*14,H*15))
    for n,i in ID.items():
        g=G[n];big=max(polys(g),key=lambda q:q.area);cx,cy=big.centroid.x,big.centroid.y
        near=[q for d in(-360,0,360) for q in polys(translate(g,d)) if q.area>big.area*.004 and box(*big.bounds).distance(q)<max(1,(big.bounds[2]-big.bounds[0])*.35)] 
        pj=lambda x,y,z=None:tuple(zip(*[laea(a,b,cx,cy) for a,b in zip(x,y)]))
        u=transform(pj,unary_union(near).segmentize(1)).buffer(0);b=u.bounds;k=min((W-6)/(b[2]-b[0]),(H-6)/(b[3]-b[1]))*4
        im=Image.new('L',(W*4,H*4));d=ImageDraw.Draw(im)
        for q in polys(u):
            for j,r in enumerate([q.exterior,*q.interiors]): d.polygon([((x-(b[0]+b[2])/2)*k+W*2,(y-(b[1]+b[3])/2)*k+H*2) for x,y in r.coords],fill=0 if j else 255)
        sh.paste(im.resize((W,H),Image.BOX),((i-1)%14*W,(i-1)//14*H))
    sh.save(f'{OUT}/mondo_forme.png',optimize=True)
def job(j): return world() if j==0 else silhouettes() if j==7 else cont_map(j)
NOSEA='AND AUT BLR CZE HUN KOS LIE LUX MDA MKD SMR SRB SVK CHE VAT AFG ARM BTN KGZ LAO MNG NPL TJK UZB BWA BDI BFA CAF TCD SWZ ETH LSO MWI MLI NER RWA SDS UGA ZMB ZWE BOL PRY'.split();CASPIAN=['AZE','KAZ','TKM']
SEAWAY='''GBR-FRA MLT-ITA DNK-SWE EST-FIN ISL-GBR ISL-NOR ITA-GRC GRC-CYP ITA-HRV
JPN-KOR PHL-TWN PHL-MYS PHL-IDN TWN-CHN LKA-IND MDV-LKA SGP-MYS SGP-IDN BHR-SAU BHR-QAT TUR-GEO
MDG-MOZ COM-MDG COM-MOZ MUS-MDG SYC-MDG STP-GAB STP-GNQ CPV-SEN
CUB-MEX CUB-JAM CUB-HTI CUB-BHS BHS-USA JAM-HTI DOM-KNA KNA-ATG ATG-DMA DMA-LCA LCA-VCT LCA-BRB VCT-BRB VCT-GRD GRD-TTO
AUS-PNG PNG-SLB SLB-VUT VUT-FJI FJI-TON TON-WSM WSM-TUV TUV-KIR FJI-TUV KIR-MHL MHL-FSM FSM-PLW PLW-PNG FSM-PNG NRU-KIR NRU-SLB NZL-AUS NZL-TON NZL-FJI'''.split()
def main():
    with Pool(4) as p: R={r[0]:r[1] for r in p.imap_unordered(job,[3,1,2,4,6,5,0,7],chunksize=1) if r}
    ti=json.load(open(f'{IN}/cldr/cldr-core/package/supplemental/territoryInfo.json'))['supplemental']['territoryInfo']
    sea={n:set() for n in ID}
    for l in SEAWAY:
        a,b=l.split('-')
        if b not in NEAR[a]: sea[a].add(b);sea[b].add(a)
    pop={n:int(ti[ISO[n]]['_population']) for n in ID};pop['ITA']=58900000;pop['VAT']=882
    def people(n):
        v=pop[n]
        if v>=999.5e6: s='%.1f miliardi'%(v/1e9)
        elif v>=99.5e6: s='%d milioni'%round(v/1e6)
        elif v>=999.5e3: s='%.1f milioni'%(v/1e6)
        elif v>=9950: s='%d mila'%round(v/1e3)
        elif v>=1000: s='%d mila'%round(v/1e3)
        else: s='%d'%(round(v/100)*100)
        s=s.replace('.0 ',' ').replace('.',',');return 'circa '+('1 milione' if s=='1 milioni' else s)
    rank={}
    for c in range(1,7):
        m=[x[1] for x in C if x[0]==c];pa=sorted(m,key=lambda n:-pop[n]);ar=sorted(m,key=lambda n:-G[n].area)
        for j,n in enumerate(sorted(m,key=lambda n:(pa.index(n)*1.5+ar.index(n),n))): rank[n]=j
    col={}
    for c in range(1,7):
        m=sorted([x[1] for x in C if x[0]==c],key=lambda n:-len(NEAR[n]))
        def go(j):
            if j==len(m): return True
            for q in sorted(range(5),key=lambda q:sum(col.get(n)==q for n in m)):
                if all(col.get(b)!=q for b in NEAR[m[j]]):
                    col[m[j]]=q
                    if go(j+1): return True
                    del col[m[j]]
            return False
        assert go(0)
    q=lambda s:json.dumps(s,ensure_ascii=False)
    ODD='MAR MRT DZA BRA SUR FRA NLD ISR PSX EGY JOR SYR LBN ESP GBR CHN PAK IND CUB ITA DNK CAN CYP'.split()       # overseas land or argued borders: no clue with the number
    h=['/* Made by dati.py: do not edit. Maps: Natural Earth, public domain. Flags: flag-icons, MIT. */',
    'typedef struct { const char *code, *name, *capital, *langs, *money, *people, *fact; unsigned char cont, col, rank, borders, sea; float lat, lon; struct { short x, y; float r; short cx, cy; } at[2]; } Country;   /* borders 255 = not told; sea 0 no, 1 yes, 2 only the Caspian; at[0] small map, at[1] big; r > 0: drawn as a dot; cx,cy the capital */',
    '#define NC %d'%N,'static const Country CO[NC + 1] = {{0},']
    for c,n,*t in C:
        i=ID[n];a=[R[c][z][i] for z in(1,Z)];land=NEAR[n]
        h.append(' {%s, %d, %d, %d, %d, %d, %.2f, %.2f, {%s}},'%(', '.join(map(q,(n,t[0],t[1],t[2],t[3],people(n),t[4]))),c,col[n],rank[n],255 if n in ODD else len(land),0 if n in NOSEA else 2 if n in CASPIAN else 1,*PLC[n],', '.join('{%d, %d, %.1f, %d, %d}'%(round(p[0]),round(p[1]),p[4],round(p[3][0]),round(p[3][1])) for p in a)))
    h+=['};','/* neighbours: by land, then 0; by sea, then 0 */','static const unsigned char NEXT[NC + 1][32] = {{0},']
    for c,n,*t in C: h.append(' {%s},'%', '.join(map(str,[ID[x] for x in sorted(NEAR[n],key=lambda x:C[ID[x]-1][2])]+[0]+[ID[x] for x in sorted(sea[n])]+[0])))
    h.append('};')
    open(f'{OUT}/mondo_dati.h','w',encoding='utf8').write('\n'.join(h)+'\n')
    for c,n,*t in C: print(CON[c-1],rank[n],t[0],'|',people(n),'|',len(NEAR[n]),' '.join(sorted(NEAR[n])),'| dots',R[c][1][ID[n]][2],R[c][Z][ID[n]][2])
if __name__=='__main__': main()
