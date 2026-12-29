# Draws every picture of the app "Corpo umano" into art/ (corpo_*). All drawn here from scratch.
import os,re,subprocess,random,math,sys
from concurrent.futures import ThreadPoolExecutor
from PIL import Image
from corpo_art import *
F=os.path.realpath('../launcher-design/fonts'); OUT='art'; os.makedirs(OUT,exist_ok=True)
PL,MA,SU='#59237c','#7d4fa3','#ffd45c'
BX,BY=322,64                                    # where the body stands on the screen
def outline(d,w=1.3,c='#7d1d28'): return P(d,M1,f'stroke="{c}" stroke-width="{w}"')
f=lambda d,lines='':outline(d)+(L(lines,M3,1.4) if lines else '')
CR='#f3d9c4'
# ---- one list for each layer: (part, drawing, mirrored too)
def skin():
    k=kid()
    return [(0,shape('#f2b98c'),0),(0,k,0),
     (3,E(33,44,5,8,'#eda877'),1),(1,P('M-35 40C-42 2 -20 -8 2 -7C28 -8 42 10 35 40C32 28 26 22 20 18C6 26 -16 24 -24 18C-30 24 -33 30 -35 40Z','#5a3420'),0),
     (2,E(12.5,42,6.2,6.6,'#fff')+E(12.5,42,4,5.2,K)+C(14,40,1.4,'#fff'),1),(4,L('M-1 46Q-5 53 0 54Q4 54 4 51','#cf8a5e',3),0),
     (5,P('M-10 59Q0 63 10 59Q7 70 0 70Q-7 70 -10 59Z','#a8343a')+P('M-8 60.5Q0 63.5 8 60.5L7 63Q0 65.5 -7 63Z','#fff')+E(0,67.5,4,2,'#f07a78'),0),
     (6,E(74,222,9,12,'#f2b98c','transform="rotate(-14 74 222)"')+L('M68 216L62 224','#f2b98c',6)+L('M72 230L73 238M77 230L79 236M68 230L68 236','#f2b98c',5),1)]
def muscle():
    a=[(-1,shape('#8d5fb5'),0),(-1,shape(M2),0),(7,E(0,40,32,38,M1),0)]
    face=f('M4 10Q26 8 29 30L20 30Q12 24 4 26Z','M10 13V23M17 15V26M23 19V28')+P('M5 41Q14 32 24 40Q15 50 5 41Z',M2,'stroke="#7d1d28" stroke-width="1.2"')+E(14,41,5.5,5,'#fff')+C(14,41,2.7,K)+f('M21 46L31 44Q30 60 18 70L14 60Z','M25 49L19 63M29 49L22 64')+f('M8 49L18 56L11 60L5 54Z')
    a+=[(7,face,1),(7,P('M0 42L5 54H-5Z',CR)+E(0,63,10,5.5,M1,'stroke="#7d1d28" stroke-width="1.3"')+L('M-7 63H7','#7d1d28',1.5),0)]
    a+=[(8,f('M3 98L12 74L16 78Q16 90 30 98L4 101Z','M7 95L13 80M12 96L15 85'),1)]
    a+=[(10,f('M3 104Q24 98 38 106Q40 126 24 133Q8 136 3 128Z','M8 109L33 112M7 115L34 118M7 121L31 124M9 127L25 129'),1)]
    a+=[(9,f('M34 100Q50 98 54 114L53 136Q42 130 38 116Z','M42 104L49 128M47 105L52 124M38 106L44 124'),1)]
    a+=[(13,f('M27 135L38 128L37 160L31 194L25 190Z','M36 138L28 146M36 147L28 155M35 156L28 164M34 165L28 172')+''.join(P(f'M2 {y}H{23-i}Q{25-i} {y+7} {22-i} {y+14}H2Z',M1,'stroke="#7d1d28" stroke-width="1.3"')+L(f'M7 {y+3.5}H{18-i}',M3,1.6) for i,y in enumerate((136,151,166)))+f('M2 181H21L16 210L2 222Z','M7 186V210M12 186V204'),1)]
    a+=[(11,f('M47 128Q58 126 62 146Q63 156 58 158Q48 148 47 128Z','M52 133L58 151M56 133L60 148'),1),(12,f('M55 160Q66 156 68 172L74 206H68Q56 184 55 160Z','M60 165L69 198M64 164L71 194'),1)]
    a+=[(14,f('M7 224Q20 214 34 216Q40 250 31 286Q23 294 14 286Q5 250 7 224Z')+f('M14 222Q26 222 27 250Q26 276 22 284Q14 262 14 222Z','M18 228L22 272M22 230L24 264')+L('M31 224Q35 250 29 280M9 232Q9 258 15 280',M3,1.4),1)]
    a+=[(15,f('M13 306Q8 330 19 358L23 370L22 306Z','M16 312Q13 330 20 354')+f('M25 306Q39 324 31 352L26 370Z','M29 314Q34 330 28 356'),1)]
    a+=[(16,P('M67 209L77 207L80 230Q74 236 68 230Z',CR)+L('M70 212L69 228M73 212L74 230M76 211L78 227','#c9a284',1.3)+E(22.5,295,7,8,CR,'stroke="#7d1d28" stroke-width="1.2"')+P('M15 374H33L42 392Q43 398 36 398H17Q13 396 15 374Z',CR)+L('M24 377L38 394M20 377L29 395','#c9a284',1.3),1)]
    return a
st=f'stroke="{BD}" stroke-width="1.5"'
def bones():
    spine=''.join(R(-5-i*.12,78+i*7,10+i*.24,5.4,B,2)+L(f'M-7 {81+i*7}H7',B,2) for i in range(17))
    ribs=''
    for i,(w,y,d) in enumerate(((17,103,7),(25,108,10),(30,115,12),(33,123,13),(34,131,14),(34,139,14),(32,147,13))):
        r=f'M4 {y}C{w*.7:.0f} {y-6} {w+2} {y+1} {w} {y+d*.55:.0f}C{w-3} {y+d} {w*.5:.0f} {y+d+3} 5 {y+d-1 if i<5 else y+d-4}'
        ribs+=both(L(r,BD,5)+L(r,B,3.4))
    ribs+=P('M-5 101H5L4 144L0 152L-4 144Z',B,f'stroke="{BD}" stroke-width="1.2"')
    hand=''.join(L(f'M{x1} {y1}L{x2} {y2}',B,2.7,'stroke-dasharray="7 3.6"') for (x1,y1),(x2,y2) in (((69,212),(63,224)),((71,213),(67,234)),((73,213),(72,238)),((75,212),(77,237)),((77,211),(81,231))))+C(71,210,3,B)+C(75,209,3,B)
    pelvis=both(P('M6 196C16 186 34 184 38 194C40 206 30 212 24 218C22 228 12 232 5 228L4 220C10 218 8 208 6 196Z',B,st)+E(13,221,4,4,'#6b3a94'))+P('M-7 196H7L4 222Q0 230 -4 222Z',B,f'stroke="{BD}" stroke-width="1"')
    skull=P('M0 1C24 1 33 18 32 34C31 46 24 48 23 56L14 62H-14L-23 56C-24 48 -31 46 -32 34C-33 18 -24 1 0 1Z',B,st)+both(P('M6 38Q14 32 22 37Q24 47 15 50Q7 49 6 38Z',K))+P('M0 47L5 56Q0 58 -5 56Z',K)+R(-11,60.5,22,5,'#fff',2)+L('M-7.5 61.5V65M-3.7 61.5V65M0 61.5V65M3.7 61.5V65M7.5 61.5V65',BD,1.1)
    jaw=P('M-20 57L-15 61H15L20 57L15 72Q8 80 0 80Q-8 80 -15 72Z',B,st)+R(-11,65,22,5.5,'#fff',2)+L('M-11 65.3H11M-7.5 66V70M-3.7 66V70M0 66V70M3.7 66V70M7.5 66V70',BD,1.1)
    return [(-1,shape('#6b3a94'),0),(22,spine,0),(20,P('M20 106L38 106L28 142Q22 128 20 106Z','#e2cda8',f'stroke="{BD}" stroke-width="1"'),1),(21,ribs,0),(19,L('M4 101Q18 96 39 103',BD,6)+L('M4 101Q18 96 39 103',B,4),1),
     (26,pelvis,0),(23,bone(42,109,58,156,6),1),(24,bone(57,164,67,206,3.4)+bone(62,163,73,204,3.8),1),(25,hand,1),(27,bone(23,218,22,290,7.5),1),(29,bone(30,305,28,366,2.6)+bone(21,304,22,368,6.5),1),(28,C(22,296,6,BD)+C(22,296,5,B),1),
     (30,P('M16 376Q22 372 28 376L42 392Q43 398 36 398H18Q13 396 16 376Z',B,f'stroke="{BD}" stroke-width="1.3"')+L('M27 384L38 394M22 385L30 395',BD,1.3),1),(18,jaw,0),(17,skull,0)]
TR=L('M0 66V118','#8fd0e8',7)+L('M0 70V118','#5aa7c8',7,'stroke-dasharray="2 4"')+L('M0 116L-12 128M0 116L12 126','#8fd0e8',5)
LR=P('M-5 112C-10 98 -26 98 -32 114C-38 130 -38 148 -35 158Q-20 158 -7 150Z','#f08fa0','stroke="#c05a72" stroke-width="1.3"')+L('M-35 134Q-20 130 -7 138M-31 116Q-20 120 -8 120','#c05a72',1.5)
LL=P('M5 112C10 98 26 98 32 114C38 130 38 148 35 158Q22 158 17 150Q8 142 6 132Z','#f08fa0','stroke="#c05a72" stroke-width="1.3"')+L('M35 140Q24 132 9 124','#c05a72',1.5)
KD=P('M25 176C32 175 35 184 33 192C31 200 23 200 21 194C20 189 25 188 23 184C21 180 22 176 25 176Z','#a04646','stroke="#6d2519" stroke-width="1.2"')
ST=P('M14 160C28 156 36 166 32 178C28 190 12 192 2 186L4 180C14 182 18 176 12 170Z','#f2a35e','stroke="#b9682d" stroke-width="1.3"')
LV=P('M-36 162Q-10 152 14 160Q10 172 -10 176Q-22 186 -33 184Q-38 174 -36 162Z','#a5432f','stroke="#6d2519" stroke-width="1.3"')+E(-14,177,4,6,'#6fb65a')
CO=L('M-27 216V196H27V214Q24 222 6 222','#d98a5b',9)+L('M-27 216V196H27V214','#f0ad80',4,'stroke-dasharray="1 7"')
SI=L('M-17 203H15Q20 203 20 207T15 211H-14Q-19 211 -19 215T-14 219H10','#f6b7a8',6)+L('M-17 203H15Q20 203 20 207T15 211H-14Q-19 211 -19 215T-14 219H10','#d98476',1)
HE=G(heart(),'translate(5 138) scale(.27)'); BR=G(brain(),'translate(0 21) scale(.98)')
def organ(): return [(-1,shape('#6b3a94'),0),(32,TR,0),(33,LR,0),(33,LL,0),(39,KD,1),(36,ST,0),(35,LV,0),(38,CO,0),(37,SI,0),(34,HE,0),(31,BR,0)]
def blood():
    net='M64 217L62 224M68 222L67 234M73 224L73 236M77 222L79 233M66 216Q74 226 79 216M65 226Q74 232 81 227M16 380Q26 388 38 394M18 386L28 396M24 378L22 396M14 392Q26 384 34 388'
    head='M-1 60Q-1 50 -4 40T-3 14M-3 34Q-14 30 -20 16M-3 44Q-20 44 -26 32'
    cell=lambda x,y,s,r:G(E(0,0,30,20,'#e23f3a')+E(0,-2,25,14,'#f2685c')+E(0,0,14,7,'#c02c30'),f'translate({x} {y}) rotate({r}) scale({s})')
    white=G(''.join(C(round(24*math.cos(i*.785),1),round(24*math.sin(i*.785),1),9,'#dfe6ff') for i in range(8))+C(0,0,27,'#f4f6ff')+C(-7,-3,10,'#a99be8')+C(7,5,9,'#a99be8'),'translate(14 -14) scale(.62)')
    plat=lambda x,y:P(f'M{x-6} {y}L{x-2} {y-5}L{x+4} {y-5}L{x+7} {y+1}L{x+2} {y+5}L{x-4} {y+5}Z','#c9822a')
    dr=lambda s:G(s,'translate(-227 344)')      # the drop under the magnifier: 95,408 on the screen
    a=[(-1,shape('#6b3a94'),0),(43,L(net,'#e58fd0',1.7),1),(43,L('M-20 16L-26 12M-20 16L-16 8M-3 14L-9 6M-3 14L3 6M20 16L26 12M20 16L16 8M26 32L31 26M-26 32L-31 26','#e58fd0',1.7),0),
     (42,L('M-7 112Q24 103 40 111L55 158L67 210M-7 108V214Q18 218 16 234L18 296L19 374M-5 106Q8 84 8 60T9 14M8 34Q18 30 20 16M8 46Q22 44 26 32','#5b8cf0',3.6),0),(42,G(L('M7 111Q24 103 40 111L55 158L67 210M7 212Q18 218 16 234L18 296L19 374','#5b8cf0',3.6),'scale(-1 1)'),0),
     (41,L('M0 104Q20 98 43 105L61 156L72 208M0 212Q22 212 23 232L25 296L27 374','#ef4a42',3.6),1),(41,L(head,'#ef4a42',3),0),(40,L('M1 134Q-1 109 5 108Q10 108 9 120V200Q8 210 0 212','#c81f2e',7.5),0),(34,HE,0),
     (-1,dr(C(0,0,57,SU)),0),(47,dr(C(0,0,51,'#f3dfa0')),0),(44,dr(cell(-20,-22,.62,18)+cell(-20,16,.68,-20)+cell(18,24,.6,40)+cell(-1,-2,.44,60)),0),(45,dr(white),0),(46,dr(plat(30,2)+plat(3,41)+plat(-38,-3)+plat(-3,-38)),0)]
    return a
LAYERS=[skin(),muscle(),bones(),organ(),blood()]
full=lambda ls:''.join(both(s) if p else s for _,s,p in ls)
def flat(s,c):                                  # the same drawing in one colour, to know which part is under the pointer
    s=re.sub(r'fill="#[0-9a-fA-F]+"',f'fill="{c}"',s); return re.sub(r'stroke="#[0-9a-fA-F]+"',f'stroke="{c}"',s)
# ---- close-ups, 472 x 404
def big_heart(k=3.0): return G(heart(),f'translate(236 212) scale({k})')
def big_brain():
    s=P('M262 262Q270 320 246 372H296Q306 320 312 276Z','#e0a27e','stroke="#a86a4a" stroke-width="3"')
    s+=P('M286 268C300 236 392 232 398 268C402 306 340 330 306 312Q284 298 286 268Z','#c98be0','stroke="#8a4fa6" stroke-width="3"')+L('M300 270Q350 254 390 266M302 284Q350 270 390 282M308 298Q346 288 378 298','#8a4fa6',3)
    fr='M196 60C120 58 52 110 48 172C44 216 72 246 116 244L160 214Q196 190 212 150Q222 100 214 60Z'; pa='M214 60C286 48 356 86 380 134L330 190L250 200Q206 196 206 168Q222 120 214 60Z'
    oc='M380 134C412 180 408 236 370 256Q340 262 318 246L330 190Z'; te='M116 244Q150 224 164 212Q190 194 212 180Q212 204 250 200L330 190L318 246Q280 284 210 282Q140 284 116 244Z'
    s+=E(206,190,40,22,'#9adf9a')+P(fr,'#f79fb4')+P(pa,'#8fd3f0')+P(oc,'#ffc86a')+P(te,'#9adf9a')
    s+=L('M196 60C120 58 52 110 48 172C44 216 72 246 116 244Q140 284 210 282Q280 284 318 246Q340 262 370 256C408 236 412 180 380 134C356 86 286 48 214 60Q205 58 196 60ZM116 244Q196 200 212 150Q222 100 214 60M206 168Q206 196 250 200L330 190L380 134M330 190L318 246','#6b3a5c',4)
    s+=L('M92 108Q112 100 116 122T146 136M66 160Q88 150 98 168T134 172M150 78Q164 92 154 108T180 128M86 206Q104 194 120 206','#c25f80',4)+L('M248 82Q240 104 258 114T262 144M302 88Q290 112 312 122T320 158M242 168Q262 158 280 170','#3f8fb4',4)+L('M362 160Q350 180 370 190T366 226M344 210Q336 226 346 238','#c08a26',4)+L('M160 236Q186 222 206 234T258 222M176 260Q206 248 232 260T290 238','#4c9c56',4)
    return G(s,'translate(8 6)')
def eye():
    s=''.join(L(f'M4 {y}L96 {200+(y-200)*.5:.0f}',SU,4,'stroke-dasharray="10 8"') for y in(120,200,280))
    s+=P('M344 214C392 222 420 240 470 246V292C420 284 372 268 330 262Z','#ffc86a','stroke="#b9822a" stroke-width="4"')+L('M352 232Q410 250 466 262M350 248Q400 262 466 276','#b9822a',2.5)
    s+=C(228,204,134,'#fff')+C(228,204,124,'#e2553f')+C(228,204,117,'#ffb27a')+C(228,204,108,'#cfeefb')
    s+=P('M126 132A126 126 0 0 0 126 276Q70 250 70 204Q70 158 126 132Z','#d9f4ff','stroke="#8cc7e0" stroke-width="5"')
    s+=P('M126 132L146 140L134 178Q126 176 124 170Z','#3fa66a','stroke="#23683f" stroke-width="3"')+P('M126 276L146 268L134 230Q126 232 124 238Z','#3fa66a','stroke="#23683f" stroke-width="3"')
    s+=L('M150 142L164 158M150 266L164 250','#c05a72',6)+E(164,204,24,48,'#fff6c9','stroke="#d9b95a" stroke-width="4"')+E(157,190,7,20,'#fff')
    s+=L('M96 160L160 172L342 226M96 200L164 204L346 206M96 240L160 236L342 186','#ffd45c',3,'stroke-dasharray="9 7" opacity=".9"')
    s+=L('M330 134Q300 120 268 122M332 146Q314 158 300 154M326 282Q300 292 270 288','#e2553f',3)
    return s
def ear():
    s=R(0,96,472,308,'#e9a77e')+P('M0 96H472V120Q300 150 150 128Q60 116 0 130Z','#f2b98c')+R(170,100,302,304,'#d8b48c')+''.join(C(random.Random(i).randint(180,466),random.Random(i+99).randint(110,396),random.Random(i+7).choice((3,5,7)),'#c79f74') for i in range(70))
    s=R(0,0,472,404,'#24093a')+P('M150 40H472V404H150Q176 330 160 260V180Q176 100 150 40Z','#e3c49c','stroke="#c79f74" stroke-width="4"')+''.join(C(random.Random(i).randint(196,460),random.Random(i+99).randint(60,392),random.Random(i+7).choice((3,5,6)),'#cfab80') for i in range(46))
    s+=P('M150 86C130 26 40 22 26 100C16 160 50 190 52 236C54 290 84 324 118 306C146 292 132 262 150 240Z','#f2b98c','stroke="#c98a5e" stroke-width="4"')+L('M132 92C112 58 62 60 54 108C50 146 78 158 80 196M112 118C92 116 84 134 96 152Q110 172 96 200','#d9986a',8)
    s+=P('M104 186Q190 176 262 176V240Q190 236 104 236Q92 212 104 186Z','#7a3a4c','stroke="#c98a5e" stroke-width="5"')+P('M262 150H338Q350 190 338 250H262Z','#7a3a4c')
    s+=P('M256 164Q276 206 256 252L266 252Q288 206 266 164Z','#ffe3ec','stroke="#e58fa6" stroke-width="3"')
    s+=bone(280,206,292,170,9)+bone(296,172,312,196,8)+L('M314 198L330 204M332 194V216',B,6)
    s+=''.join(L(d,'#5a7fd6',15)+L(d,'#9dbcff',8) for d in('M352 190C330 120 390 96 396 140C400 166 380 180 368 194','M362 190C380 130 446 136 430 176C420 198 390 196 374 200','M350 196C340 150 372 150 374 190'))
    s+=C(384,250,49,'#5a7fd6')+E(356,206,26,22,'#5a7fd6')+E(356,206,20,16,'#9dbcff')+L('M344 212C326 262 352 290 384 288C418 286 430 252 410 232C392 216 364 228 366 250C368 266 390 270 394 254','#9dbcff',13)
    s+=P('M424 262Q446 268 472 260V296Q440 300 414 286Z','#ffc86a','stroke="#b9822a" stroke-width="3"')
    return s+''.join(L(f'M{8+i*13} {204-i*7}Q{16+i*13} 212 {8+i*13} {222+i*7}',SU,4) for i in range(2))
def lungs():
    lr='M206 112C190 40 104 40 74 130C48 208 46 290 58 334Q130 330 206 296Z'; ll='M266 112C282 40 368 40 398 130C424 208 426 290 414 334Q350 334 322 296Q276 262 270 204Z'
    s=''.join(P(d,'#f08fa0','stroke="#c05a72" stroke-width="5"') for d in(lr,ll))+L('M60 214Q130 200 204 236M84 124Q140 148 204 146M412 250Q350 220 274 176','#c05a72',4)
    t='M236 104L190 150L150 170M190 150L164 116L146 92M190 150L188 206L160 262M188 206L190 268M150 170L108 168M150 170L118 214L96 262M118 214L82 218M236 104L282 146L322 168M282 146L308 112L328 88M322 168L366 166M322 168L350 214L378 266M350 214L392 214M322 168L328 224L346 284'
    s+=L(t,'#5aa7c8',11)+L(t,'#a9e0f2',6)+L('M236 0V104','#5aa7c8',34)+L('M236 0V104','#a9e0f2',26)+L('M236 6V104','#5aa7c8',26,'stroke-dasharray="4 13" stroke-linecap="butt"')
    s+=P('M20 372Q120 310 236 344Q352 310 452 372Q352 344 236 368Q120 344 20 372Z',M1,'stroke="#7d1d28" stroke-width="4"')
    s+=L('M392 214L404 262','#ffd45c',3)+C(404,322,62,SU)+C(404,322,55,'#ffe3ec')+L('M404 268V304','#5aa7c8',12)+L('M404 268V304','#a9e0f2',7)+''.join(C(404+x,322+y,17,'#f7a6b4','stroke="#d9483f" stroke-width="3"') for x,y in((-22,-8),(22,-8),(-26,18),(26,18),(0,30),(0,2)))+L('M362 350Q404 384 446 350','#5b8cf0',5)
    return s
def inbone():
    head='M150 404V230C150 190 92 178 84 120C76 56 150 20 210 44C236 54 246 66 262 60C322 36 394 66 384 130C378 184 322 196 322 236V404Z'
    s=P(head,'#8fd0e8')+P('M156 404V232C156 190 104 172 96 120C90 70 152 36 206 58C232 70 248 78 268 72C318 54 380 78 372 128C364 176 316 190 316 234V404Z',B,f'stroke="{BD}" stroke-width="4"')
    s+=P('M186 404V262C186 210 122 170 112 122C108 82 156 56 202 74C232 88 250 92 274 86C314 74 364 92 356 128C348 164 288 204 288 262V404Z','#e9b98a')
    r=random.Random(4)
    for i in range(150):
        x,y=r.randint(118,350),r.randint(80,250); w=70-abs(y-120)*.0
        if (y<150 or abs(x-236)<(262-y)*.75+42) and not(y<100 and (x<140 or x>335 or 215<x<260)): s+=E(x,y,r.randint(4,9),r.randint(3,6),'#b56a4c',f'transform="rotate({r.randint(0,180)} {x} {y})"')
    s+=P('M206 404V300Q206 256 237 256Q268 256 268 300V404Z','#ffd98a','stroke="#c9953c" stroke-width="3"')+''.join(C(r.randint(214,260),r.randint(276,396),r.choice((4,6)),r.choice(('#e2553f','#f2b84a','#e2553f'))) for _ in range(26))
    s+=L('M112 170Q180 200 237 190T360 168','#8fd0e8',7)
    s+=L('M330 300Q300 300 292 310M330 300Q380 300 420 270M330 312Q300 314 292 322M330 312Q390 312 424 288','#e8453c',5)
    return s
def inskin():
    s=R(0,300,472,104,'#ffd98a')+''.join(C(x,y,24,'#ffe7ad','stroke="#e6b757" stroke-width="3"') for y in(326,368) for x in range(12+(y>340)*22,480,46))
    s+=R(0,100,472,60,'#f29a94')+P('M0 126Q40 150 80 126T160 126T240 126T320 126T400 126T480 126V304H0Z','#f29a94')
    s+=P('M0 84Q60 70 120 84T240 84T360 84T480 84V126Q440 150 400 126T320 126T240 126T160 126T80 126T0 126Z','#f2b98c','stroke="#c98a5e" stroke-width="3"')+L('M0 100Q60 88 120 100T240 100T360 100T480 100','#d9986a',3)
    s+=L('M0 292Q120 280 236 292T472 286','#e8453c',7)+L('M0 306Q120 296 236 306T472 300','#4b7be0',7)+L('M70 288Q74 220 62 164M190 290Q196 220 204 160M404 286Q396 220 400 160','#e8453c',4)
    s+=P('M112 84Q124 200 104 268Q118 290 138 268Q136 180 136 84Z','#e58a7a','stroke="#b5544a" stroke-width="3"')+L('M122 270Q130 150 124 84Q118 40 86 4','#5a3420',9)+E(150,176,18,12,'#ffd98a','stroke="#c9953c" stroke-width="3"')+L('M96 262Q140 250 164 210',M1,7)
    s+=L('M290 72V210Q290 226 276 232T300 246T272 256T302 266T280 274','#5aa7c8',10)+L('M290 72V210Q290 226 276 232T300 246T272 256T302 266T280 274','#a9e0f2',5)+P('M290 38Q302 56 290 64Q278 56 290 38Z','#8fe3ff')+P('M316 50Q325 64 316 71Q307 64 316 50Z','#8fe3ff')
    s+=L('M364 164V210Q364 260 430 268H472',SU,5)+E(364,158,15,22,'#fff1c0','stroke="#c9953c" stroke-width="3"')+L('M354 150H374M354 158H374M354 166H374','#c9953c',2.5)
    return s
def tooth():
    s=R(0,196,472,208,'#e3c49c')+''.join(C(random.Random(i+3).randint(6,466),random.Random(i+60).randint(250,396),5,'#cfab80') for i in range(46))+P('M0 176Q80 150 120 196L132 240H0ZM472 176Q392 150 352 196L340 240H472Z','#f28a94','stroke="#c95a68" stroke-width="4"')
    body='M116 188C90 110 104 40 160 36C196 34 212 52 236 52C260 52 276 34 312 36C368 40 382 110 356 188C348 260 344 330 316 376C296 392 288 330 270 282Q252 244 236 244Q220 244 202 282C184 330 176 392 156 376C128 330 124 260 116 188Z'
    s+=P(body,'#f3d28e','stroke="#c9953c" stroke-width="4"')+P('M114 184C90 110 104 40 160 36C196 34 212 52 236 52C260 52 276 34 312 36C368 40 382 110 358 184Q344 176 334 160C346 110 336 78 304 74C276 72 262 88 236 88C210 88 196 72 168 74C136 78 126 110 138 160Q128 176 114 184Z','#ffffff','stroke="#c3cbe2" stroke-width="4"')
    s+=P('M176 124Q196 108 236 126Q276 108 296 124Q310 170 296 206Q300 280 304 350Q282 270 262 230Q236 204 210 230Q190 270 168 350Q172 280 176 206Q162 170 176 124Z','#e8685f','stroke="#a92033" stroke-width="3"')
    s+=L('M198 146V200Q180 260 170 366V404M216 150V206','#5b8cf0',4)+L('M274 146V200Q294 260 302 366V404M256 150V206',SU,4)+L('M130 74Q138 58 156 54','#e8f0ff',8)
    return s
ZOOM=[big_heart(),big_brain(),eye(),ear(),lungs(),inbone(),inskin(),tooth()]
# ---- the pieces of the two puzzles: (list, number in the list, mirrored one too)
def pieces(): 
    b=LAYERS[2]; g=lambda *ids:''.join(both(s) if p else s for i,s,p in b if i in ids); one=lambda *ids:''.join(s for i,s,p in b if i in ids)
    return [g(17,18),g(22),g(19,20,21),g(26),one(23),one(24),one(25),one(27),one(28,29),one(30)],[BR,TR,LR,LL,HE,LV,ST,CO,SI,KD]
def chrome(name,html,w,h,bg='00000000'):
    p=f'/tmp/w/{name}'; open(p+'.html','w').write('<!doctype html><meta charset=utf-8><style>svg{display:block}body{margin:0;background:transparent}</style>'+html)
    subprocess.run(['google-chrome','--headless','--no-sandbox','--disable-gpu','--hide-scrollbars',f'--user-data-dir=/tmp/w/p_{name}',f'--default-background-color={bg}',f'--window-size={max(w,600)},{max(h,400)}',f'--screenshot={p}.png',f'file://{p}.html'],stderr=subprocess.DEVNULL,check=True); return p+'.png'
def main():
    random.seed(9); STARS=''.join(C(random.randint(6,794),random.randint(68,474),random.choice((1.2,1.2,1.8,2.4)),'#e9d8ff') for _ in range(70))
    jobs={}; ex=ThreadPoolExecutor(4)
    svg=lambda b,w=800,h=480,t='':f'<svg width="{w}" height="{h}" viewBox="0 0 {w} {h}" {t}>{b}</svg>'
    for i,ls in enumerate(LAYERS):
        jobs[f's{i}']=(svg(R(0,0,800,480,K)+STARS+E(BX,BY+398,120,11,'#24093a')+G(full(ls),f'translate({BX} {BY})')),800,480)
        hit=''.join(flat(both(s) if p else s,'#%02x0000'%((n+1)*4)) for n,s,p in ls)
        jobs[f'h{i}']=(svg(G(hit,f'translate({BX} {BY})'),t='shape-rendering="crispEdges"'),800,480)
    jobs['bg']=(svg(R(0,0,800,480,K)+STARS),800,480)
    for i,z in enumerate(ZOOM): jobs[f'z{i}']=(svg(R(0,0,472,404,K)+f'<clipPath id="r"><rect width="472" height="404" rx="22"/></clipPath><g clip-path="url(#r)">{R(0,0,472,404,"#24093a")}{z}</g>',472,404),472,404)
    for i,k in enumerate((3.1,3.2,3.06)): jobs[f'zb{i}']=(svg(R(0,0,472,404,K)+f'<clipPath id="r"><rect width="472" height="404" rx="22"/></clipPath><g clip-path="url(#r)">{R(0,0,472,404,"#24093a")}{big_heart(k)}</g>',472,404),472,404)
    sk,og=pieces(); cw,ch=200,410; ow,oh=200,410
    jobs['p0']=(svg(''.join(f'<svg x="{i*cw}" width="{cw}" height="{ch}">{G(s,"translate(100 4)")}</svg>' for i,s in enumerate(sk)),cw*10,ch),cw*10,ch)
    jobs['p1']=(svg(''.join(f'<svg x="{i*ow}" width="{ow}" height="{oh}">{G(s,"translate(100 4) scale(1.68)")}</svg>' for i,s in enumerate(og)),ow*10,oh),ow*10,oh)
    jobs['b0']=(svg(R(0,0,800,480,K)+STARS+E(236,462,120,11,'#24093a')+G(shape('#6b3a94'),'translate(236 64)')),800,480)
    jobs['b1']=(svg(R(0,0,800,480,K)+STARS+f'<clipPath id="r"><rect x="40" y="62" width="400" height="408" rx="22"/></clipPath><g clip-path="url(#r)">'+R(40,62,400,408,'#24093a')+G(shape('#6b3a94'),'translate(236 74) scale(1.68)')+'</g>'),800,480)
    q=56*.70711
    jobs['moon']=(svg(C(60,60,56,'#f1e8fb')+P(f'M{60+q:.2f} {60-q:.2f}A56 56 0 0 1 {60-q:.2f} {60+q:.2f}A70 70 0 0 0 {60+q:.2f} {60-q:.2f}Z','#cdb8e4')+f'<clipPath id="a"><rect x="0" y="0" width="60" height="120"/></clipPath><clipPath id="b"><rect x="60" y="0" width="60" height="120"/></clipPath>'+G(f'{full(LAYERS[2][-2:])}','translate(60 21) scale(.98)')+'',120,120),120,120)
    icon=lambda b:svg(b,84,84)
    jobs['g0']=(icon(G(full(LAYERS[2][1:5]+LAYERS[2][-2:]),'translate(42 0) scale(.52)')),84,84)
    jobs['g1']=(icon(G(brain(),'translate(42 20) scale(1.05)')+G(heart(),'translate(24 60) scale(.42)')+G(ST,'translate(46 -36) scale(.56) translate(2 0)')),84,84)
    only=sys.argv[1:] ; done=dict(zip(jobs,ex.map(lambda n:chrome(n,*jobs[n]),jobs)))
    for n in jobs:
        im=Image.open(done[n]).convert('RGBA')
        im=im.crop((0,0,jobs[n][1],jobs[n][2]))
        if n[0]=='h' : im=im.getchannel('R').point(lambda v:round(v/4)); im.save(f'{OUT}/corpo_{n}.png',optimize=True)   # grey = part + 1
        elif n in('p0','p1'):
            pos=[]
            for i in range(10):
                c=im.crop((i*200,0,i*200+200,410)); bb=c.getbbox(); c.crop(bb).save(f'{OUT}/corpo_{n}_{i}.png',optimize=True); pos.append((bb[0]-100+236,bb[1]-4+(64 if n=='p0' else 74),bb[2]-bb[0],bb[3]-bb[1]))
            print(n,pos)
        elif n[0] in 'sb' or n[0]=='z': im.convert('RGB').save(f'{OUT}/corpo_{n}.png',optimize=True)
        else: im.save(f'{OUT}/corpo_{n}.png',optimize=True)
if __name__=='__main__': main()
