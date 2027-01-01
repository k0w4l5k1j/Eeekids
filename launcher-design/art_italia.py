# Draws the maps and pictures of the app "Italia" into ../vm/system/base/art (italia_*) and writes its facts to italia_dati.h.
# Usage: python3 art_italia.py GEO [OUT]     GEO = folder with the downloaded maps:
#   limits_IT_regions.geojson, limits_IT_municipalities.geojson   github.com/guglielmo/geojson-italy  (ISTAT, 1 Jan 2026, CC BY 4.0: keep the credit in the app)
#   ne_10m_admin_0_countries, ne_10m_lakes, ne_10m_lakes_europe    naturalearthdata.com                (public domain)
# Each map is an RGB picture that the app colours by itself:
#   R = region number (low 5 bits) + foreign land 0-7 (high 3 bits), G = how much of the pixel is region, B = how much is Italy (region or white border)
import json,math,os,subprocess,sys
from multiprocessing import Pool
import numpy as np
from PIL import Image,ImageDraw,ImageFont
from shapely.geometry import shape,Point,box
from shapely.ops import unary_union
from shapely.prepared import prep
GEO=sys.argv[1]; OUT=sys.argv[2] if len(sys.argv)>2 else '../vm/system/base/art'
VW,VH,SS=456,400,4
# ISTAT number: name, capital, people (ISTAT, 1 Jan 2026, rounded), km2, sea, countries next to it, did you know
REG={
1:('Piemonte','Torino','4,3 milioni',25387,'','Francia, Svizzera','Qui nasce il Po, il fiume più lungo d’Italia: la sorgente è ai piedi del Monviso.'),
2:('Valle d’Aosta','Aosta','122 mila',3261,'','Francia, Svizzera','È la regione più piccola, ma ha la montagna più alta: il Monte Bianco supera i 4800 metri.'),
3:('Lombardia','Milano','10,1 milioni',23863,'','Svizzera','È la regione con più abitanti: circa un italiano su sei vive qui.'),
4:('Trentino-Alto Adige','Trento','1,1 milioni',13605,'','Svizzera, Austria','Oltre all’italiano, qui molti parlano tedesco e alcuni ladino.'),
5:('Veneto','Venezia','4,9 milioni',18355,'Mare Adriatico','Austria','Nella laguna c’è Murano, l’isola dove i maestri soffiano il vetro.'),
6:('Friuli-Venezia Giulia','Trieste','1,2 milioni',7933,'Mare Adriatico','Austria, Slovenia','È la regione più a est del Nord Italia, e a Trieste soffia la bora, un vento fortissimo.'),
7:('Liguria','Genova','1,5 milioni',5418,'Mar Ligure','Francia','È una striscia di terra ad arco, stretta tra le montagne e il mare.'),
8:('Emilia-Romagna','Bologna','4,5 milioni',22502,'Mare Adriatico','San Marino','Una parte del nome viene dalla Via Emilia, una strada costruita dagli antichi Romani.'),
9:('Toscana','Firenze','3,7 milioni',22990,'Mar Ligure e Mar Tirreno','','Leonardo da Vinci nacque qui, vicino al paese di Vinci.'),
10:('Umbria','Perugia','849 mila',8464,'','','È l’unica regione che non tocca né il mare né un altro Paese.'),
11:('Marche','Ancona','1,5 milioni',9346,'Mare Adriatico','San Marino','Nelle Grotte di Frasassi c’è una sala così grande che ci starebbe il Duomo di Milano.'),
12:('Lazio','Roma','5,7 milioni',17239,'Mar Tirreno','Città del Vaticano','Dentro Roma c’è lo Stato più piccolo del mondo: la Città del Vaticano.'),
13:('Abruzzo','L’Aquila','1,3 milioni',10832,'Mare Adriatico','','Il Gran Sasso, con i suoi 2912 metri, è la cima più alta degli Appennini.'),
14:('Molise','Campobasso','285 mila',4461,'Mare Adriatico','','È la regione più giovane: fino al 1963 era unita all’Abruzzo.'),
15:('Campania','Napoli','5,6 milioni',13676,'Mar Tirreno','','Il Vesuvio è un vulcano ancora attivo, anche se adesso è tranquillo.'),
16:('Puglia','Bari','3,9 milioni',19543,'Adriatico e Ionio','','È il tacco dello stivale. Vicino a Otranto c’è il punto più a est d’Italia.'),
17:('Basilicata','Potenza','525 mila',10073,'Mar Tirreno e Mar Ionio','','Ha anche un altro nome, molto antico: Lucania.'),
18:('Calabria','Catanzaro','1,8 milioni',15219,'Mar Tirreno e Mar Ionio','','È la punta dello stivale: la Sicilia è a poco più di 3 chilometri di mare.'),
19:('Sicilia','Palermo','4,8 milioni',25835,'Mediterraneo, Ionio, Tirreno','','È la regione più grande. L’Etna è il vulcano attivo più alto d’Europa.'),
20:('Sardegna','Cagliari','1,6 milioni',24109,'Mar di Sardegna e Mar Tirreno','','Ci sono circa 7000 nuraghi, torri di pietra di più di 3000 anni fa.'),
}
# region, city, municipality if the name differs, lat, lon, one line about it. The capital comes first.
CITY=[
(1,'Torino',45.0703,7.6869,'Nella Mole Antonelliana, il suo simbolo, c’è il Museo del Cinema.'),
(1,'Novara',45.4469,8.6220,'La cupola di San Gaudenzio è alta 121 metri e si vede da lontano.'),
(1,'Asti',44.9008,8.2064,'A settembre si corre il Palio, con cavalli montati senza sella.'),
(1,'Alba',44.7008,8.0357,'È famosa per i tartufi bianchi, che i cani trovano con il fiuto.'),
(1,'Cuneo',44.3893,7.5479,'Si chiama così perché sta su un cuneo di terra tra due fiumi.'),
(1,'Alessandria',44.9130,8.6150,'Qui sono nati i cappelli Borsalino, famosi in tutto il mondo.'),
(2,'Aosta',45.7370,7.3201,'L’hanno fondata i Romani: c’è ancora l’Arco di Augusto.'),
(2,'Courmayeur',45.7969,6.9690,'È un paese ai piedi del Monte Bianco.'),
(2,'Cogne',45.6080,7.3560,'È tra i monti del Gran Paradiso, il primo parco nazionale italiano.'),
(3,'Milano',45.4642,9.1900,'In cima al Duomo brilla la Madonnina, una statua dorata.'),
(3,'Bergamo',45.6983,9.6773,'La Città Alta è chiusa da grandi mura costruite dai Veneziani.'),
(3,'Brescia',45.5398,10.2200,'Da qui parte la Mille Miglia, una corsa di auto d’epoca.'),
(3,'Como',45.8081,9.0852,'Qui nacque Alessandro Volta, l’inventore della pila.'),
(3,'Mantova',45.1564,10.7914,'Ha l’acqua dei laghi su tre lati.'),
(3,'Cremona',45.1332,10.0227,'È la città dei violini: qui lavorava Antonio Stradivari.'),
(4,'Trento',46.0679,11.1211,'C’è il MUSE, un grande museo delle scienze.'),
(4,'Bolzano',46.4983,11.3548,'Un museo conserva Ötzi, l’uomo dei ghiacci di 5000 anni fa.'),
(4,'Merano',46.6713,11.1594,'Alle sue terme ci sono 25 piscine, al chiuso e all’aperto.'),
(4,'Rovereto',45.8883,11.0405,'Ogni sera una campana enorme suona 100 rintocchi per la pace.'),
(5,'Venezia',45.4375,12.3358,'È costruita su più di 100 isolette: ci si sposta a piedi o in barca.'),
(5,'Verona',45.4384,10.9916,'Nell’Arena, un anfiteatro romano, d’estate si canta l’opera.'),
(5,'Padova',45.4064,11.8768,'Galileo Galilei insegnò nella sua università.'),
(5,'Vicenza',45.5455,11.5354,'È la città di Andrea Palladio, un architetto copiato in tutto il mondo.'),
(5,'Treviso',45.6669,12.2430,'Ha canali, mura e un radicchio rosso molto famoso.'),
(5,'Belluno',46.1425,12.2167,'È vicina alle Dolomiti, le montagne che al tramonto diventano rosa.'),
(6,'Trieste',45.6495,13.7768,'Piazza Unità d’Italia ha un lato aperto sul mare.'),
(6,'Udine',46.0637,13.2446,'Il suo castello sta su una collina in mezzo alla città.'),
(6,'Pordenone',45.9564,12.6615,'Il nome viene dal porto che aveva sul fiume Noncello.'),
(6,'Gorizia',45.9402,13.6202,'Ha una piazza a metà tra Italia e Slovenia.'),
(7,'Genova',44.4056,8.9463,'Ha un grande acquario e un faro antico, la Lanterna.'),
(7,'La Spezia',44.1025,9.8241,'È vicina alle Cinque Terre, cinque paesi famosi sulla costa.'),
(7,'Savona',44.3080,8.4810,'Una grande fortezza, il Priamar, sta vicino al vecchio porto.'),
(7,'Imperia',43.8894,8.0395,'È nata nel 1923 unendo due città: Oneglia e Porto Maurizio.'),
(7,'Sanremo',43.8159,7.7760,'Ogni anno c’è il Festival della canzone italiana.'),
(8,'Bologna',44.4949,11.3426,'Ha l’università più antica d’Europa e due torri famose.'),
(8,'Modena',44.6471,10.9252,'Qui nacque Enzo Ferrari, che creò le auto rosse da corsa.'),
(8,'Parma',44.8015,10.3279,'È famosa per il prosciutto e il Parmigiano.'),
(8,'Ferrara',44.8381,11.6198,'Il castello ha ancora il fossato pieno d’acqua.'),
(8,'Ravenna',44.4184,12.2035,'Ha mosaici antichissimi e la tomba di Dante.'),
(8,'Rimini',44.0594,12.5683,'Ha una spiaggia lunghissima e un ponte romano di 2000 anni.'),
(9,'Firenze',43.7731,11.2560,'La cupola del Duomo è di Brunelleschi: è fatta di mattoni.'),
(9,'Pisa',43.7160,10.4017,'La sua torre pende perché il terreno sotto è morbido.'),
(9,'Siena',43.3188,11.3308,'Due volte all’anno si corre il Palio in Piazza del Campo.'),
(9,'Livorno',43.5485,10.3106,'È una città di mare con canali e un grande porto.'),
(9,'Lucca',43.8430,10.5050,'Sopra le sue antiche mura c’è una lunga passeggiata.'),
(9,'Arezzo',43.4633,11.8796,'Alla Giostra del Saracino gareggiano otto cavalieri con la lancia.'),
(10,'Perugia',43.1107,12.3908,'In autunno c’è una grande festa del cioccolato.'),
(10,'Terni',42.5636,12.6427,'Vicino c’è la Cascata delle Marmore: i Romani ci portarono l’acqua con un canale.'),
(10,'Assisi',43.0707,12.6196,'È la città di san Francesco.'),
(10,'Orvieto',42.7185,12.1107,'Sta sopra una rupe e ha un pozzo profondo più di 50 metri.'),
(10,'Gubbio',43.3515,12.5773,'A maggio si corre portando in spalla i Ceri, altissimi e pesanti.'),
(11,'Ancona',43.6158,13.5189,'In greco il nome vuol dire gomito, come la forma della costa.'),
(11,'Pesaro',43.9100,12.9132,'Qui nacque Gioachino Rossini, un grande musicista.'),
(11,'Urbino',43.7263,12.6366,'Qui nacque il pittore Raffaello.'),
(11,'Macerata',43.3002,13.4532,'D’estate si canta l’opera all’aperto, allo Sferisterio.'),
(11,'Ascoli Piceno',42.8540,13.5749,'Da qui vengono le olive ripiene e fritte.'),
(12,'Roma',41.8931,12.4828,'È la capitale d’Italia. Il Colosseo ha quasi 2000 anni.'),
(12,'Viterbo',42.4206,12.1077,'Nel Medioevo qui abitarono i papi: c’è ancora il loro palazzo.'),
(12,'Rieti',42.4026,12.8628,'Una sua piazza è considerata il centro d’Italia.'),
(12,'Latina',41.4676,12.9037,'È una città giovane: è nata nel 1932.'),
(12,'Frosinone',41.6396,13.3512,'È la città più grande della Valle Latina.'),
(13,'L’Aquila',42.3498,13.3995,'Ha una fontana famosa, chiamata delle 99 cannelle.'),
(13,'Pescara',42.4618,14.2161,'Sul Ponte del Mare passano solo bici e pedoni.'),
(13,'Chieti',42.3510,14.1675,'In un museo c’è il Guerriero di Capestrano, una statua di 2500 anni fa.'),
(13,'Teramo',42.6612,13.6990,'Sta tra il Gran Sasso e il mare.'),
(13,'Sulmona',42.0489,13.9261,'È la città dei confetti.'),
(14,'Campobasso',41.5603,14.6627,'In cima alla collina c’è il Castello Monforte.'),
(14,'Isernia',41.5960,14.2331,'Qui hanno trovato un dentino di bambino di più di 500 mila anni fa.'),
(14,'Termoli',42.0031,14.9950,'Il borgo antico è sul mare. Da qui si va alle Isole Tremiti.'),
(15,'Napoli',40.8518,14.2681,'Si racconta che la pizza Margherita sia nata qui nel 1889.'),
(15,'Salerno',40.6824,14.7681,'Nel Medioevo aveva una famosa scuola di medicina.'),
(15,'Caserta',41.0747,14.3324,'La sua Reggia è un palazzo reale con più di mille stanze.'),
(15,'Benevento',41.1297,14.7826,'Ha un arco romano e tante leggende sulle streghe.'),
(15,'Avellino',40.9143,14.7906,'È circondata da monti verdi e da boschi di nocciole.'),
(15,'Pompei',40.7497,14.4997,'Il Vesuvio la coprì di cenere nel 79 dopo Cristo.'),
(16,'Bari',41.1282,16.8700,'La sua grande basilica è dedicata a san Nicola, il santo dei bambini.'),
(16,'Lecce',40.3515,18.1720,'I suoi palazzi sono di pietra dorata, piena di decorazioni.'),
(16,'Taranto',40.4644,17.2470,'È tra due mari e ha un ponte che si apre per le navi.'),
(16,'Foggia',41.4622,15.5446,'Sta in mezzo al Tavoliere, una pianura enorme.'),
(16,'Brindisi',40.6380,17.9458,'Qui finiva la Via Appia, che partiva da Roma.'),
(16,'Alberobello',40.7846,17.2375,'È il paese dei trulli, case con il tetto rotondo di pietra.'),
(17,'Potenza',40.6404,15.8056,'È il capoluogo di regione più in alto: 819 metri.'),
(17,'Matera',40.6664,16.6090,'I Sassi sono case scavate nella roccia.'),
(17,'Melfi',40.9960,15.6520,'Ha un castello con dieci torri, dove andava l’imperatore Federico II.'),
(17,'Maratea',39.9930,15.7200,'Sul monte c’è una statua di Cristo alta circa 22 metri.'),
(18,'Catanzaro',38.9098,16.5877,'Un ponte altissimo, con un solo grande arco, porta in città.'),
(18,'Reggio Calabria',38.1113,15.6473,'Il museo ha i Bronzi di Riace, due guerrieri trovati in mare.','Reggio di Calabria'),
(18,'Cosenza',39.2983,16.2537,'Una leggenda dice che sotto il fiume c’è il tesoro di re Alarico.'),
(18,'Crotone',39.0808,17.1271,'Qui aprì la sua scuola Pitagora, il matematico.'),
(18,'Vibo Valentia',38.6762,16.1010,'Ha un castello antico in cima a una collina.'),
(19,'Palermo',38.1157,13.3615,'Il Teatro Massimo è il teatro d’opera più grande d’Italia.'),
(19,'Catania',37.5079,15.0830,'È vicina all’Etna e ha per simbolo un elefante.'),
(19,'Messina',38.1938,15.5540,'A mezzogiorno le statue del campanile si muovono a suon di musica.'),
(19,'Siracusa',37.0755,15.2866,'È la città di Archimede, il grande inventore.'),
(19,'Agrigento',37.3111,13.5766,'Nella Valle dei Templi ci sono templi greci di 2400 anni fa.'),
(19,'Trapani',38.0176,12.5372,'Vicino al mare ci sono le saline, con i mulini a vento.'),
(20,'Cagliari',39.2238,9.1217,'Vicino alla città vivono i fenicotteri rosa.'),
(20,'Sassari',40.7259,8.5556,'A maggio la Cavalcata Sarda sfila con cavalli e costumi.'),
(20,'Nuoro',40.3211,9.3300,'Qui nacque Grazia Deledda, che vinse il Premio Nobel.'),
(20,'Oristano',39.9037,8.5912,'Alla Sartiglia i cavalieri infilano una stella con la spada.'),
(20,'Olbia',40.9236,9.4964,'Ha un grande porto: molti arrivano qui in traghetto.'),
(20,'Alghero',40.5589,8.3190,'Alcuni abitanti parlano ancora il catalano, una lingua della Spagna.'),
]
CITY=[c if len(c)==6 else c+(c[1],) for c in CITY]
load=lambda n:json.load(open(f'{GEO}/{n}.geojson'))['features']
def tm(lon,lat):                                # transverse Mercator around 12.5 E
    l,p=math.radians(lon-12.5),math.radians(lat); b=math.cos(p)*math.sin(l)
    return math.atanh(b),-math.atan2(math.tan(p),math.cos(l))
def polys(g): return [g] if g.geom_type=='Polygon' else [q for q in getattr(g,'geoms',[]) if q.geom_type=='Polygon']
def scale(bounds,w,h,cx,cy):
    x0,y0,x1,y1=bounds; k=min(w/(x1-x0),h/(y1-y0))
    return k,cx-k*(x0+x1)/2,cy-k*(y0+y1)/2
PEL=lambda lon,lat:lat<36                       # Lampedusa and Linosa go in a small box
INSET=(14,330,62,62)
def init():
    global R,F,LK
    R={f['properties']['reg_istat_code_num']:shape(f['geometry']) for f in load('limits_IT_regions')}
    area=box(-2,30,27,53)
    land=[shape(f['geometry']) for f in load('ne_10m_admin_0_countries') if f['properties']['ADM0_A3']=='ITA'][0]
    # the towns' borders include the lagoons of Venice and Grado: take the water out
    for i,b in((5,box(12.08,45.17,12.66,45.62)),(6,box(13.0,45.66,13.5,45.80))): R[i]=R[i].difference(b.difference(land).buffer(-.004).buffer(.004))
    F=[shape(f['geometry']).intersection(area) for f in load('ne_10m_admin_0_countries') if f['properties']['ADM0_A3']!='ITA' and shape(f['geometry']).intersects(area)]
    F=[g.buffer(.02) for g in F]
    LK=[]
    for n in('ne_10m_lakes','ne_10m_lakes_europe'):
        for f in load(n):
            if f['geometry']:
                g=shape(f['geometry'])
                if g.intersects(area) and g.area>.004 and not any(g.intersects(q) for q in LK): LK.append(g)
def view(r):
    """r = 0 the whole country, 1-20 one region; returns scale and offset"""
    b=[tm(x,y) for i in(R if r==0 else [r]) for q in polys(R[i]) for x,y in q.exterior.coords if not PEL(x,y)]
    b=(min(p[0] for p in b),min(p[1] for p in b),max(p[0] for p in b),max(p[1] for p in b))
    return scale(b,VW-16,VH-12,VW/2,VH/2) if r==0 else scale(b,VW-76,VH-64,VW/2,VH/2)
def draw(r):
    k,ox,oy=view(r)
    def at(x,y):
        a,b=tm(x,y); return (a*k+ox)*SS,(b*k+oy)*SS
    lab=Image.new('L',(VW*SS,VH*SS)); d=ImageDraw.Draw(lab)
    fo=Image.new('L',lab.size); e=ImageDraw.Draw(fo)
    def ring(dr,g,c,hole=None,shift=None):
        for q in polys(g):
            for i,l in enumerate([q.exterior]+list(q.interiors)):
                p=[at(*xy[:2]) for xy in l.coords]
                if shift: p=[(x+shift[0]*SS,y+shift[1]*SS) for x,y in p]
                if len(p)>2: dr.polygon(p,fill=c if i==0 else hole)
    for g in F: ring(e,g,1,0)
    box36=[q for q in polys(R[19]) if q.bounds[3]<36]
    for i,g in R.items():
        for q in polys(g):
            if q not in box36: ring(d,q,i,0)
    if r==0:                                    # the small box for Lampedusa and Linosa, three times bigger
        x0,y0,w,h=INSET; e.rectangle([x0*SS,y0*SS,(x0+w)*SS,(y0+h)*SS],fill=0); u=unary_union(box36)
        P=[tm(*xy) for q in polys(u) for xy in q.exterior.coords]
        k2,ax,ay=scale((min(p[0] for p in P),min(p[1] for p in P),max(p[0] for p in P),max(p[1] for p in P)),w-16,h-16,x0+w/2,y0+h/2)
        for q in polys(u): d.polygon([((tm(*xy)[0]*k2+ax)*SS,(tm(*xy)[1]*k2+ay)*SS) for xy in q.exterior.coords],fill=19)
    for g in LK: ring(d,g,0); ring(e,g,0)
    L=np.array(lab); f=np.array(fo)
    if r==0: # holes of the countries inside Italy are foreign land already
        pass
    def disk(q): return [(y,x) for y in range(-q,q+1) for x in range(-q,q+1) if (x or y) and x*x+y*y<=q*q+1]
    pad=6; Lp=np.pad(L,pad,mode='edge'); fp=np.pad(f,pad,mode='edge'); inner=L>0; italy=L>0
    H,Wd=L.shape
    for y,x in disk(3 if r==0 else 4):
        S=Lp[pad+y:pad+y+H,pad+x:pad+x+Wd]; Sf=fp[pad+y:pad+y+H,pad+x:pad+x+Wd]
        inner&=~((S!=L)&((S>0)|(Sf>0)))
        italy|=(S>0)
    bl=lambda a:a.reshape(VH,SS,VW,SS).transpose(0,2,1,3).reshape(VH,VW,SS*SS)
    Lb,ib,yb,fb=bl(L),bl(inner),bl(italy),bl(f)
    cnt=np.stack([(Lb==i).sum(2) for i in range(21)],2); cnt[:,:,0]=0; best=cnt.argmax(2); best[cnt.max(2)==0]=0
    cov=(ib&(Lb==best[:,:,None])).sum(2)*255//(SS*SS)
    out=np.stack([best|(np.minimum(7,(fb.mean(2)*7.99).astype(int))<<5),cov,yb.sum(2)*255//(SS*SS)],2).astype(np.uint8)
    Image.fromarray(out,'RGB').save(f'{OUT}/italia_{r:02d}.png',optimize=True)
    return r,(k,ox,oy),out
def main():
    init(); res={}
    with Pool(4,init) as p:
        for r,v,out in p.imap_unordered(draw,range(21),chunksize=1): res[r]=(v,out)
    where={f['properties']['name']:f for f in load('limits_IT_municipalities')}
    for r,n,la,lo,t,m in CITY:                   # every city must fall inside its own town and region
        k=load_cache(where,m.replace('’',"'"))
        assert k,('no town',n)
        g=shape(k[0]['geometry']); p=Point(lo,la)
        if not g.contains(p): print('OUTSIDE its town by degrees',n,round(g.distance(p),4))
        assert k[0]['properties']['reg_istat_code_num']==r,(n,'region')
    near={r:[] for r in R}
    for a in R:
        for b in R:
            if a!=b and R[a].buffer(.001).intersection(R[b]).area>1e-6: near[a].append(b)
    fnt=ImageFont.truetype('fonts/Rubik-Bold.ttf',16)
    h=['/* Made by launcher-design/art_italia.py: do not edit. Borders: ISTAT, CC BY 4.0. */',
       'typedef struct { const char *name, *capital, *people, *sea, *fact, *next; int km2; Uint32 near; short x, y; } Region;',
       'typedef struct { int region; const char *name, *fact; short x, y, bx, by; Uint8 side; } City;   /* x,y on its region map, bx,by on the big map; side of the name: 0 right, 1 left, 2 above, 3 below */',
       'static const SDL_Rect INSET = {%d, %d, %d, %d};'%INSET,'static const Region REG[21] = {{0},']
    q=lambda s:json.dumps(s,ensure_ascii=False)
    for r in range(1,21):
        n,c,pe,km,sea,ab,fact=REG[r]; o=res[0][1]; ids=(o[:,:,0]&31)==r
        x0,y0,w,hh=INSET; ids[y0:y0+hh,x0:x0+w]=False
        # the place for the name: the widest point well inside the region
        d=ids.copy(); last=d
        while d.any():
            last=d; pd=np.pad(d,1); d=d&pd[:-2,1:-1]&pd[2:,1:-1]&pd[1:-1,:-2]&pd[1:-1,2:]
        ys,xs=np.nonzero(last); j=len(xs)//2
        nx=', '.join([REG[b][0] for b in near[r]]+([ab] if ab else []))
        h.append(' {%s, %s, %s, %s, %s, %s, %d, 0x%x, %d, %d},'%(q(n),q(c),q(pe),q(sea),q(fact),q(nx),km,sum(1<<b for b in near[r]),xs[j],ys[j]))
    h+=['};','static const City CITY[] = {']
    for r in range(1,21):
        mine=[c for c in CITY if c[0]==r]; assert mine[0][1]==REG[r][1]
        k,ox,oy=res[r][0]; pos=[]
        for c in mine: a,b=tm(c[3],c[2]); pos.append((a*k+ox,b*k+oy))
        taken=[(x-9,y-9,x+9,y+9) for x,y in pos]
        for c,(x,y) in zip(mine,pos):
            w=fnt.getlength(c[1])+4; best=None
            for s,(bx,by) in enumerate(((x+11,y-10),(x-11-w,y-10),(x-w/2,y-30),(x-w/2,y+10))):
                B=(bx,by,bx+w,by+20); bad=sum(max(0,min(B[2],T[2])-max(B[0],T[0]))*max(0,min(B[3],T[3])-max(B[1],T[1])) for T in taken)
                bad+=1000*(B[0]<2 or B[1]<2 or B[2]>VW-2 or B[3]>VH-2)
                if best is None or bad<best[0]: best=(bad,s,B)
            if best[0]>0: print('names overlap',c[1],best[:2])
            taken.append(best[2]); K,X,Y=res[0][0]; a,b=tm(c[3],c[2])
            h.append(' {%d, %s, %s, %d, %d, %d, %d, %d},'%(r,q(c[1]),q(c[4]),round(x),round(y),round(a*K+X),round(b*K+Y),best[1]))
    h+=['};','#define NCITY %d'%len(CITY)]
    open(f'{OUT}/italia_dati.h','w').write('\n'.join(h)+'\n')
    for r in range(1,21): print(REG[r][0],'|',', '.join(REG[b][0] for b in near[r]),'|',REG[r][5])
    print(len(CITY),'cities')
def load_cache(w,m): return [f for n,f in w.items() if n==m or n.startswith(m+'/')]
# ---- icons
def icons():
    src=open('gen.py').read(); N={}; exec(src[:src.index("out={'Main'")],N); g=N['g']
    K='#35104f'
    P=lambda d,c:f'<path d="{d}" fill="{c}"/>'
    L=lambda d,c,w:f'<path d="{d}" fill="none" stroke="{c}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round"/>'
    C=lambda x,y,r,c:f'<circle cx="{x}" cy="{y}" r="{r}" fill="{c}"/>'
    STAR='M50 6L63 36L95 39L71 60L78 92L50 75L22 92L29 60L5 39L37 36Z'
    PIN='M50 6A24 24 0 0 1 74 30C74 48 50 72 50 72S26 48 26 30A24 24 0 0 1 50 6Z'
    k,ox,oy=view(0); boot=unary_union([g2 for i,g2 in R.items()]).simplify(.04)
    pt=lambda x,y:'%.1f %.1f'%(((tm(x,y)[0]*k+ox)-228)*.2475+50,((tm(x,y)[1]*k+oy)-200)*.2475+50)
    big=[q for q in polys(boot) if q.area>.3]
    def shp(c,dx=0): return f'<g transform="translate({dx} 0)">'+''.join(P('M'+'L'.join(pt(*xy) for xy in q.exterior.coords)+'Z',c) for q in big)+'</g>'
    ITA=shp('#25913f',1.6)+shp('#4cc05c')+C(47,46,4.5,'#e23c36')
    land=P('M6 46L34 36L64 46L94 36V84L64 94L34 84L6 94Z','#8fdc8f')+P('M34 36L64 46V94L34 84Z','#63c46c')
    I={'g0':land+P(PIN,'#e23c36')+C(50,30,9,'#fff'),
       'g1':shp('#5fd6c8')+C(66,34,24,'#ffd45c')+L('M58 28Q58 20 66 20T74 28Q74 33 66 37V40',K,5.5)+C(66,48.5,3.4,K),
       'g2':P('M14 92V52H38V92Z','#2f9df4')+P('M62 92V44H86V92Z','#1b77cc')+P('M34 92V30L50 14L66 30V92Z','#ff8a3d')+P('M50 14L66 30V92H50Z','#d9641a')+P('M44 92V76H56V92Z',K)+''.join(f'<rect x="{x}" y="{y}" width="7" height="8" fill="#ffd986"/>' for x,y in((40,38),(53,38),(40,54),(53,54),(20,60),(20,74),(72,54),(72,68)))+f'<g transform="translate(37 -8) scale(.26)">{P(STAR,"#ffc52b")}</g>',
       'g3':land+'<g transform="translate(-14 14) scale(.8)">'+P(PIN,'#2f9df4')+C(50,30,9,'#fff')+'</g><g transform="translate(30 4) scale(.8)">'+P(PIN,'#ff8a3d')+C(50,30,9,'#fff')+'</g>',
       'g4':'<rect x="42" y="2" width="16" height="14" rx="3" fill="#c9d2e6"/>'+L('M80 24L87 17','#c9d2e6',8)+C(50,56,40,'#ff8a3d')+P('M78 28A40 40 0 0 1 22 84A48 48 0 0 0 78 28Z','#d9641a')+C(50,56,30,'#fff')+P(STAR,'#ffc52b').replace('<path','<path transform="translate(26 32) scale(.48)"')+L('M50 56V36',K,5)+C(50,56,4.5,K),
       'stella1':P(STAR,'#ffc52b')+P('M50 6L63 36L95 39L71 60L78 92L50 75Z','#e89f0c'),'stella0':P(STAR,'#4a1a6b')}
    sp=[(n,72,72,f'<svg width="72" height="72" viewBox="0 0 72 72">{g(0,0,0,.72,b)}</svg>') for n,b in I.items()]
    r=56; q=r*.70711; globe=f'<circle cx="60" cy="60" r="56" fill="#f1e8fb"/><path d="M{60+q:.2f} {60-q:.2f}A{r} {r} 0 0 1 {60-q:.2f} {60+q:.2f}A{r*1.25:.2f} {r*1.25:.2f} 0 0 0 {60+q:.2f} {60-q:.2f}Z" fill="#cdb8e4"/>'
    sp.append(('moon',120,120,f'<svg width="120" height="120" viewBox="0 0 120 120">{globe}{g(0,20,20,.8,ITA)}</svg>'))
    H='<!doctype html><meta charset=utf-8><style>body{margin:0;background:transparent}svg{display:block}</style>'; x=0; pos=[]
    for n,w,hh,b in sp: H+=f'<div style="position:absolute;left:{x}px;top:0">{b}</div>'; pos.append((n,x,w,hh)); x+=w+4
    open('/tmp/italia.html','w').write(H)
    subprocess.run(['google-chrome','--headless','--no-sandbox','--disable-gpu','--hide-scrollbars','--default-background-color=00000000',f'--window-size={x},120','--screenshot=/tmp/italia_sheet.png','file:///tmp/italia.html'],stderr=subprocess.DEVNULL,check=True)
    im=Image.open('/tmp/italia_sheet.png').convert('RGBA')
    for n,x,w,hh in pos: im.crop((x,0,x+w,hh)).save(f'{OUT}/italia_{n}.png',optimize=True)
if __name__=='__main__': main(); icons()
