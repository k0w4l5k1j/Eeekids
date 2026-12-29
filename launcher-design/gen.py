import re
# Generates the launcher look artboards (800x480 each).
import json
INK='#1d2140'
def g(t,x,y,s,body): return f'<g transform="translate({x} {y}) scale({s})">{body}</g>'
# --- objects, drawn on a 100x100 box, light from the upper left
OBJ={
'Creare':'''<g transform="rotate(38 50 50)"><rect x="38" y="4" width="24" height="12" rx="5" fill="#ff8fa8"/><rect x="38" y="15" width="24" height="7" fill="#c9d2e6"/><rect x="38" y="22" width="24" height="50" fill="#ffc62e"/><rect x="54" y="22" width="8" height="50" fill="#e89f0c"/><rect x="38" y="22" width="7" height="50" fill="#ffe07a"/><path d="M38 72 L62 72 L50 97 Z" fill="#ffe3c2"/><path d="M54 72 L62 72 L50 97 Z" fill="#efc498"/><path d="M45.500 87.500 L54.500 87.500 L50 97 Z" fill="#1d2140"/></g>''',
'Matematica':'''<rect x="20" y="6" width="60" height="88" rx="10" fill="#ffffff"/><path d="M70 6 h0 a10 10 0 0 1 10 10 v68 a10 10 0 0 1 -10 10 z" fill="#cfd8ee"/><rect x="28" y="15" width="44" height="20" rx="4" fill="#1d2140"/><path d="M56 20 h9 v10 h-9 M56 25 h9" stroke="#7df0c0" stroke-width="3" fill="none"/><g fill="#5b6cf0"><rect x="28" y="43" width="12" height="12" rx="3"/><rect x="44" y="43" width="12" height="12" rx="3"/><rect x="28" y="59" width="12" height="12" rx="3"/><rect x="44" y="59" width="12" height="12" rx="3"/><rect x="28" y="75" width="12" height="12" rx="3"/><rect x="44" y="75" width="12" height="12" rx="3"/></g><rect x="60" y="43" width="12" height="12" rx="3" fill="#ff7a3d"/><rect x="60" y="59" width="12" height="28" rx="3" fill="#ff7a3d"/>''',
'Scienze':'''<path d="M40 8 h20 v30 l24 44 a9 9 0 0 1 -8 13 h-52 a9 9 0 0 1 -8 -13 l24 -44 z" fill="#eafcff"/><path d="M29 58 h42 l13 24 a9 9 0 0 1 -8 13 h-52 a9 9 0 0 1 -8 -13 z" fill="#ff5d8f"/><path d="M58 58 h13 l13 24 a9 9 0 0 1 -8 13 h-12 z" fill="#d93a70"/><rect x="35" y="4" width="30" height="8" rx="4" fill="#b9dbe6"/><circle cx="42" cy="74" r="6" fill="#ffb3cb"/><circle cx="56" cy="84" r="4" fill="#ffb3cb"/><circle cx="50" cy="48" r="4" fill="#ff5d8f"/><path d="M44 16 v24 l-9 16" stroke="#ffffff" stroke-width="4" fill="none" stroke-linecap="round"/>''',
'Geografia':'''<path d="M50 88 v6 M32 96 h36" stroke="#8a5a2b" stroke-width="6" stroke-linecap="round"/><path d="M78 12 a48 48 0 0 1 -56 70" stroke="#c98a3d" stroke-width="6" fill="none" stroke-linecap="round"/><circle cx="48" cy="44" r="35" fill="#2f9df4"/><path d="M72 19 a35 35 0 0 1 -48 50 a42 42 0 0 0 48 -50 z" fill="#1b77cc"/><path d="M27 24 c10 -9 22 -10 26 -4 c4 7 -8 8 -8 15 c0 7 -10 5 -13 11 c-3 5 -13 -2 -15 -8 c1 -5 5 -10 10 -14z" fill="#63d471"/><path d="M58 42 c7 -4 17 -2 21 3 c0 11 -5 19 -12 24 c-6 -3 -4 -10 -8 -14 c-4 -4 -5 -10 -1 -13z" fill="#4cc05c"/><path d="M36 64 c5 -2 10 1 11 6 l-3 6 c-6 -1 -11 -5 -8 -12z" fill="#63d471"/>''',
'Musica':'''<path d="M36 22 L82 10 V66" stroke="#ffffff" stroke-width="9" fill="none" stroke-linejoin="round"/><path d="M36 22 V76" stroke="#ffffff" stroke-width="9" stroke-linecap="round"/><path d="M36 26 L82 14 V29 L36 41 Z" fill="#ffffff"/><ellipse cx="26" cy="78" rx="15" ry="12" transform="rotate(-18 26 78)" fill="#ffffff"/><ellipse cx="72" cy="68" rx="15" ry="12" transform="rotate(-18 72 68)" fill="#ffffff"/><path d="M14 84 a15 12 -18 0 0 26 -9 q-8 10 -26 9z M60 74 a15 12 -18 0 0 26 -9 q-8 10 -26 9z" fill="#f3c4e6"/>''',
'Giochi':'''<path d="M28 28 h44 c14 0 20 12 23 30 c3 18 -1 26 -9 26 c-9 0 -13 -14 -22 -14 h-28 c-9 0 -13 14 -22 14 c-8 0 -12 -8 -9 -26 c3 -18 9 -30 23 -30z" fill="#ffffff"/><path d="M95 58 c3 18 -1 26 -9 26 c-9 0 -13 -14 -22 -14 h-28 c-9 0 -13 14 -22 14 c-8 0 -10 -6 -9 -16 c8 6 16 -8 30 -8 h30 c14 0 22 12 30 -2z" fill="#d3daef"/><path d="M31 38 v18 M22 47 h18" stroke="#1d2140" stroke-width="7" stroke-linecap="round"/><circle cx="66" cy="52" r="5.500" fill="#ff4d6d"/><circle cx="78" cy="42" r="5.500" fill="#2f9df4"/>''',
}
NAMES=list(OBJ)
FOLDER='<svg width="26" height="26" viewBox="0 0 26 26" aria-hidden="true"><path d="M2 6 a2 2 0 0 1 2 -2 h6 l3 3 h9 a2 2 0 0 1 2 2 v11 a2 2 0 0 1 -2 2 h-18 a2 2 0 0 1 -2 -2z" fill="currentColor"/></svg>'
POWER='<svg width="24" height="24" viewBox="0 0 24 24" aria-hidden="true"><path d="M12 3 v9 M6.500 6.500 a8 8 0 1 0 11 0" stroke="currentColor" stroke-width="3" fill="none" stroke-linecap="round"/></svg>'
HOME='<svg width="26" height="26" viewBox="0 0 26 26" aria-hidden="true"><path d="M3 13 L13 4 L23 13 V22 a1 1 0 0 1 -1 1 h-6 v-7 h-6 v7 h-6 a1 1 0 0 1 -1 -1z" fill="currentColor"/></svg>'
CAM='<svg width="28" height="26" viewBox="0 0 28 26" aria-hidden="true"><path d="M3 8 h5 l2 -4 h8 l2 4 h5 a1 1 0 0 1 1 1 v13 a1 1 0 0 1 -1 1 h-22 a1 1 0 0 1 -1 -1 v-13 a1 1 0 0 1 1 -1z M14 10 a5 5 0 1 0 0.010 0z" fill="currentColor" fill-rule="evenodd"/></svg>'
USB='<svg width="26" height="26" viewBox="0 0 26 26" aria-hidden="true"><path d="M8 3 h10 v7 h-10z" stroke="currentColor" stroke-width="2.500" fill="none"/><path d="M5 10 h16 v11 a2 2 0 0 1 -2 2 h-12 a2 2 0 0 1 -2 -2z" fill="currentColor"/></svg>'
DISK='<svg width="24" height="24" viewBox="0 0 24 24" aria-hidden="true"><path d="M3 4 a1 1 0 0 1 1 -1 h13 l4 4 v13 a1 1 0 0 1 -1 1 h-16 a1 1 0 0 1 -1 -1z M7 3 v6 h9 v-6 M7 21 v-8 h10 v8" fill="none" stroke="currentColor" stroke-width="2.500" stroke-linejoin="round"/></svg>'
def BAT(c): return f'<svg width="34" height="18" viewBox="0 0 34 18" role="img" aria-label="Batteria carica a tre quarti"><rect x="1.500" y="1.500" width="27" height="15" rx="4" fill="none" stroke="{c}" stroke-width="2.500"/><rect x="5" y="5" width="15" height="8" rx="1.500" fill="{c}"/><rect x="30" y="6" width="3" height="6" rx="1" fill="{c}"/></svg>'
def page(title,font,body):
    fam=font.replace(' ','+')
    return f'''<!doctype html>
<html lang="it">
<head>
<meta charset="utf-8">
<title>{title}</title>
<script src="./support.js"></script>
</head>
<body>
<x-dc>
<helmet>
<link rel="stylesheet" href="https://fonts.googleapis.com/css2?family={fam}:wght@500;600;700&amp;display=swap">
<style>
body{{margin:0}}
a{{color:#1d2140}}a:hover{{color:#000}}
</style>
</helmet>
<div style="position: relative; width: 800px; height: 480px; box-sizing: border-box; overflow: hidden; font-family: '{font}', sans-serif; {body[0]}">
{body[1]}
</div>
</x-dc>
<script type="text/x-dc" data-dc-script data-props='{{"$preview":{{"width":800,"height":480}}}}'>
class Component extends DCLogic {{
renderVals() {{ return {{}}; }}
}}
</script>
</body>
</html>
'''
BTN='border: 0; margin: 0; padding: 0; font: inherit; cursor: pointer; '
# ---------------------------------------------------------------- A: Blocchi
COL={'Creare':('#ff5a4e','#e23c36','#fff'),'Matematica':('#3f51e6','#2c3ac2','#fff'),'Scienze':('#12b8a6','#0b9588','#0c2430'),
     'Geografia':('#ffc52b','#f0a90c','#2a1c00'),'Musica':('#b03ad6','#8d23b2','#fff'),'Giochi':('#22a0f0','#0f7fcb','#0a1a33')}
def shape(i,c):
    return ['<circle cx="190" cy="150" r="110" fill="%s"/>','<path d="M60 172 L266 -20 V172 Z" fill="%s"/>','<path d="M0 172 q70 -90 140 -40 t126 -60 V172 Z" fill="%s"/>',
            '<path d="M266 0 V172 H110 A156 172 0 0 1 266 0Z" fill="%s"/>','<path d="M90 172 V120 H140 V80 H190 V40 H240 V0 H266 V172Z" fill="%s"/>','<path d="M178 -20 L290 86 L178 192 L66 86Z" fill="%s"/>'][i]%c
def bar_a(left,right): return f'<div style="position: absolute; left: 0; top: 0; width: 800px; height: 64px; display: flex; align-items: center; justify-content: space-between; padding: 0 20px; box-sizing: border-box">{left}{right}</div>'
def pill(icon,label,bg,fg): return f'<button style="{BTN}height: 44px; padding: 0 18px 0 14px; border-radius: 22px; background: {bg}; color: {fg}; font-weight: 600; font-size: 18px; display: flex; align-items: center; gap: 9px">{icon}{label}</button>'
t=''
for i,n in enumerate(NAMES):
    c,d,f=COL[n]; x=(i%3)*267; y=64+(i//3)*173
    sel='<span style="position: absolute; left: 6px; top: 6px; right: 6px; bottom: 6px; border: 6px solid #ffffff; box-sizing: border-box"></span>' if i==0 else ''
    t+=f'''<button style="{BTN}position: absolute; left: {x}px; top: {y}px; width: {266 if i%3<2 else 266}px; height: 172px; overflow: hidden; background: {c}; color: {f}; text-align: left">
<svg width="266" height="172" viewBox="0 0 266 172" aria-hidden="true" style="position: absolute; left: 0; top: 0">{shape(i,d)}{g(0,142,46,1.18,OBJ[n])}</svg>
<span style="position: absolute; left: 22px; top: 20px; font-size: 25px; font-weight: 700; line-height: 1.1">{n}</span>{sel}</button>
'''
clock=lambda c: f'<div style="display: flex; align-items: center; gap: 14px; color: {c}; font-weight: 600; font-size: 20px"><span>16:40</span>{BAT(c)}</div>'
foot=f'''<div style="position: absolute; left: 0; top: 410px; width: 800px; height: 70px; background: {INK}; display: flex; align-items: center; justify-content: space-between; padding: 0 20px; box-sizing: border-box; color: #fff">{pill(FOLDER,'I miei lavori','#ffffff',INK)}<span style="font-size: 16px; font-weight: 500">Usa le frecce o il touchpad, poi premi Invio</span>{pill(POWER,'Spegni','#ff4d5e','#2a0509')}</div>'''
A=page('Blocchi','Lexend',('background: '+INK+';',bar_a('<h1 style="margin: 0; color: #fff; font-size: 28px; font-weight: 700">Cosa facciamo oggi?</h1>',clock('#fff'))+t+foot))
# in-app
fish='''<svg width="800" height="416" viewBox="0 0 800 416" role="img" aria-label="Disegno di un pesce fatto dal bambino" style="position: absolute; left: 0; top: 64px"><rect width="800" height="416" fill="#fff"/><path d="M84 330 q83 -26 176 0 t180 0 t180 0 t180 -10 V416 H84Z" fill="#9adcf5"/><path d="M270 210 C330 120 480 120 545 205 L625 150 Q605 212 628 276 L545 222 C480 300 330 296 270 210Z" fill="#ff8a3d" stroke="#1d2140" stroke-width="7" stroke-linejoin="round"/><path d="M400 146 q34 66 0 128 M456 150 q32 62 0 122" stroke="#1d2140" stroke-width="7" fill="none" stroke-linecap="round"/><circle cx="326" cy="196" r="13" fill="#1d2140"/><path d="M292 232 q18 14 36 6" stroke="#1d2140" stroke-width="7" fill="none" stroke-linecap="round"/><g fill="none" stroke="#2f9df4" stroke-width="6"><circle cx="232" cy="150" r="14"/><circle cx="208" cy="108" r="9"/><circle cx="240" cy="78" r="6"/></g></svg>'''
sw=''.join(f'<button aria-label="{n}" style="{BTN}width: 44px; height: 44px; border-radius: 22px; background: {c};{" outline: 4px solid #1d2140; outline-offset: 3px;" if i==1 else ""}"></button>' for i,(n,c) in enumerate([('Nero','#1d2140'),('Arancione','#ff8a3d'),('Rosso','#e23c36'),('Giallo','#ffc52b'),('Verde','#34b257'),('Azzurro','#2f9df4')]))
tb=f'''<div style="position: absolute; left: 0; top: 0; width: 800px; height: 64px; background: #ff5a4e; display: flex; align-items: center; justify-content: space-between; padding: 0 14px; box-sizing: border-box"><div style="display: flex; align-items: center; gap: 16px">{pill(HOME,'Home',INK,'#fff')}<h1 style="margin: 0; font-size: 22px; font-weight: 700; color: {INK}">Il mio pesce</h1></div><div style="display: flex; align-items: center; gap: 10px"><span style="font-size: 16px; font-weight: 600; color: {INK}">Salvato</span>{pill(DISK,'Salva','#fff',INK)}{pill(CAM,'Foto','#fff',INK)}</div></div>'''
B=page('Dentro un programma','Lexend',('background: #fff;',fish+f'<div style="position: absolute; left: 0; top: 64px; width: 84px; height: 416px; background: #eceff8; display: flex; flex-direction: column; align-items: center; justify-content: center; gap: 18px">{sw}</div>'+tb))
# files
def thumb(k):
    return ['<rect width="172" height="104" fill="#e6f7ff"/><path d="M50 54 C70 30 104 30 122 53 L142 38 Q137 54 143 72 L122 58 C104 80 70 78 50 54Z" fill="#ff8a3d" stroke="#1d2140" stroke-width="3"/><circle cx="66" cy="50" r="3.500" fill="#1d2140"/>',
    '<rect width="172" height="104" fill="#bfe8ff"/><circle cx="140" cy="24" r="12" fill="#ffc52b"/><path d="M0 84 q50 -24 100 -6 t72 -4 V104 H0Z" fill="#4cc05c"/><rect x="56" y="44" width="50" height="40" fill="#fff"/><path d="M48 46 L81 20 L114 46Z" fill="#e23c36"/><rect x="74" y="60" width="14" height="24" fill="#8a5a2b"/>',
    '<rect width="172" height="104" fill="#2a1250"/><g stroke="#8d6fd0" stroke-width="2"><path d="M12 30 H160 M12 42 H160 M12 54 H160 M12 66 H160 M12 78 H160"/></g><g fill="#ffc52b"><circle cx="40" cy="66" r="7"/><circle cx="76" cy="54" r="7"/><circle cx="112" cy="42" r="7"/><circle cx="146" cy="60" r="7"/></g>',
    '<rect width="172" height="104" fill="#0f1c3f"/><circle cx="86" cy="54" r="26" fill="#f0a35a"/><path d="M106 38 a26 26 0 0 1 -36 36 a34 34 0 0 0 36 -36z" fill="#c97a34"/><ellipse cx="86" cy="56" rx="48" ry="10" fill="none" stroke="#ffe1a8" stroke-width="5" transform="rotate(-16 86 56)"/><g fill="#fff"><circle cx="24" cy="22" r="2"/><circle cx="148" cy="20" r="2"/><circle cx="30" cy="86" r="2"/></g>'][k]
fl=''
for k,(n,d) in enumerate([('Il mio pesce','oggi'),('Casa in collina','ieri'),('Canzone 3','domenica'),('Saturno','sabato')]):
    x=24+k*192; on=k in(0,2)
    tick='<svg width="36" height="36" viewBox="0 0 36 36" aria-hidden="true" style="position: absolute; right: 8px; top: 8px"><circle cx="18" cy="18" r="17" fill="#1d2140"/><path d="M10 18 l6 6 l11 -12" stroke="#fff" stroke-width="4" fill="none" stroke-linecap="round" stroke-linejoin="round"/></svg>' if on else ''
    fl+=f'''<button aria-pressed="{'true' if on else 'false'}" style="{BTN}position: absolute; left: {x}px; top: 92px; width: 176px; height: 180px; border-radius: 16px; overflow: hidden; background: #fff; text-align: left; color: {INK}; display: flex; flex-direction: column; justify-content: flex-start; align-items: stretch; outline: {'5px solid '+INK if on else '0 solid #fff'}"><svg width="176" height="106" viewBox="0 0 172 104" aria-hidden="true" style="display: block">{thumb(k)}</svg><span style="display: block; padding: 11px 14px 0; font-size: 18px; font-weight: 600">{n}</span><span style="display: block; padding: 2px 14px 0; font-size: 15px; font-weight: 500">{d}</span>{tick}</button>'''
F=page('I miei lavori','Lexend',('background: #ffc52b;',bar_a(f'<div style="display: flex; align-items: center; gap: 16px">{pill(HOME,"Home",INK,"#fff")}<h1 style="margin: 0; font-size: 26px; font-weight: 700; color: {INK}">I miei lavori</h1></div>',clock(INK))+fl+
 f'''<div style="position: absolute; left: 0; top: 304px; width: 800px; height: 176px; background: {INK}; color: #fff"><svg width="190" height="120" viewBox="0 0 190 120" aria-hidden="true" style="position: absolute; left: 28px; top: 28px"><rect x="0" y="14" width="124" height="80" rx="14" fill="#22a0f0"/><path d="M0 74 h124 v6 a14 14 0 0 1 -14 14 h-96 a14 14 0 0 1 -14 -14z" fill="#0f7fcb"/><rect x="124" y="28" width="52" height="52" fill="#d5dcec"/><rect x="124" y="66" width="52" height="14" fill="#a9b4cf"/><rect x="140" y="38" width="12" height="10" fill="{INK}"/><rect x="140" y="58" width="12" height="10" fill="{INK}"/><circle cx="24" cy="54" r="7" fill="#fff"/></svg><div style="position: absolute; left: 236px; top: 40px; width: 214px"><p style="margin: 0; font-size: 22px; font-weight: 700">Chiavetta pronta</p><p style="margin: 8px 0 0; font-size: 17px; font-weight: 500; line-height: 1.35">Hai scelto 2 lavori: c'è posto per tutti e due.</p></div><button style="{BTN}position: absolute; right: 28px; top: 54px; height: 64px; padding: 0 26px; border-radius: 32px; background: #ffc52b; color: {INK}; font-size: 20px; font-weight: 700; display: flex; align-items: center; gap: 12px">{USB}Copia sulla chiavetta</button></div>'''))
# ---------------------------------------------------------------- B: Isole
def island(x,y,w,label,obj,s=.95):
    h=w*.42
    return f'''<button style="{BTN}position: absolute; left: {x}px; top: {y}px; width: {w}px; height: 172px; background: transparent; color: #10314a"><svg width="{w}" height="150" viewBox="0 0 {w} 150" aria-hidden="true" style="position: absolute; left: 0; top: 0"><ellipse cx="{w/2}" cy="128" rx="{w*.47}" ry="18" fill="#1a9cc4"/><path d="M{w*.06} 106 Q{w/2} 74 {w*.94} 106 Q{w*.9} 134 {w/2} 134 Q{w*.1} 134 {w*.06} 106Z" fill="#f6d58a"/><path d="M{w*.6} 133 Q{w*.9} 130 {w*.94} 106 Q{w*.8} 120 {w*.6} 133Z" fill="#dcae5c"/><path d="M{w*.13} 103 Q{w/2} 62 {w*.87} 103 Q{w/2} 118 {w*.13} 103Z" fill="#58c767"/><path d="M{w*.55} 111 Q{w*.8} 108 {w*.87} 103 Q{w*.78} 88 {w*.66} 83 Q{w*.7} 100 {w*.55} 111Z" fill="#3aa650"/>{g(0,w/2-50*s,2,s,obj)}</svg><span style="position: absolute; left: 50%; top: 126px; transform: translateX(-50%); background: #fff; border-radius: 16px; padding: 5px 16px 6px; font-size: 20px; font-weight: 600; white-space: nowrap">{label}</span></button>'''
dark=lambda s:s.replace('#ffffff','#7b3ff2').replace('#f3c4e6','#5a22c4')
pos=[(30,72),(290,76),(552,74),(28,240),(290,250),(552,240)]
sea='''<svg width="800" height="480" viewBox="0 0 800 480" aria-hidden="true" style="position: absolute; left: 0; top: 0"><rect width="800" height="480" fill="#2bb8dc"/><rect width="800" height="70" fill="#bdeaf7"/><path d="M0 70 q60 -22 130 0 q70 -34 150 0 h240 q70 -28 130 0 q70 -20 150 0 V72 H0Z" fill="#8ed3e8"/><g fill="none" stroke="#6fd6ee" stroke-width="5" stroke-linecap="round"><path d="M250 150 q12 -9 24 0 t24 0 M520 200 q12 -9 24 0 t24 0 M250 330 q12 -9 24 0 t24 0 M516 360 q12 -9 24 0 t24 0 M20 232 q12 -9 24 0 t24 0 M730 226 q12 -9 24 0"/></g></svg>'''
C=page('Isole','Fredoka',('background: #2bb8dc;',sea+''.join(island(x,y,220,n,dark(OBJ[n]) if n=='Musica' else OBJ[n]) for (x,y),n in zip(pos,NAMES))+bar_a('<h1 style="margin: 0; color: #10314a; font-size: 30px; font-weight: 700">Dove andiamo oggi?</h1>',clock('#10314a'))+f'''<div style="position: absolute; left: 0; top: 424px; width: 800px; height: 56px; background: #10314a; display: flex; align-items: center; justify-content: space-between; padding: 0 20px; box-sizing: border-box">{pill(FOLDER,'I miei lavori','#ffd257','#10314a')}{pill(POWER,'Spegni','#fff','#10314a')}</div>'''))
# ---------------------------------------------------------------- C: Spazio
PL={'Creare':('#ff7a59','#c94a34'),'Matematica':('#6fd3ff','#3498cf'),'Scienze':('#ffd45c','#d99a1e'),'Geografia':('#b8f07a','#6fb63a'),'Musica':('#ff8fd0','#cf4f98'),'Giochi':('#b9a2ff','#7d5fd8')}
pp=[(20,72,160),(214,112,160),(408,72,160),(602,112,160),(117,262,160),(505,262,160)]
stars=''.join(f'<circle cx="{(i*197+37)%800}" cy="{(i*113+19)%420}" r="{1.2+(i%3)*.8}" fill="#e9d8ff"/>' for i in range(60) if (i*113+19)%420>66 and not any(x-6<(i*197+37)%800<x+w+6 and y<(i*113+19)%420<y+w for x,y,w in pp))
sp=f'<svg width="800" height="480" viewBox="0 0 800 480" aria-hidden="true" style="position: absolute; left: 0; top: 0"><rect width="800" height="480" fill="#35104f"/><path d="M0 300 Q220 180 420 300 T800 240 V480 H0Z" fill="#461a66"/><path d="M0 400 Q260 300 480 390 T800 340 V480 H0Z" fill="#59237c"/>{stars}<path d="M100 134 L294 174 L488 134 L682 174 M197 324 Q390 356 585 324" fill="none" stroke="#e9d8ff" stroke-width="3" stroke-dasharray="2 12" stroke-linecap="round"/></svg>'
def planet(x,y,w,n):
    a,b=PL[n]; r=w*.36; cx=w/2; cy=r+4; s=r*1.15/100
    o=OBJ[n]
    if n=='Musica': o=o.replace('#f3c4e6','#e3d3ee')
    return f'''<button style="{BTN}position: absolute; left: {x}px; top: {y}px; width: {w}px; height: {r*2+44:.0f}px; background: transparent; color: #fff"><svg width="{w}" height="{r*2+8:.0f}" viewBox="0 0 {w} {r*2+8:.0f}" aria-hidden="true" style="position: absolute; left: 0; top: 0"><circle cx="{cx}" cy="{cy}" r="{r}" fill="{a}"/><path d="M{cx+r*.7:.1f} {cy-r*.7:.1f} A{r} {r} 0 0 1 {cx-r*.7:.1f} {cy+r*.7:.1f} A{r*1.25:.1f} {r*1.25:.1f} 0 0 0 {cx+r*.7:.1f} {cy-r*.7:.1f}Z" fill="{b}"/>{g(0,cx-50*s,cy-50*s,s,o)}</svg><span style="position: absolute; left: 0; width: 100%; top: {r*2+10:.0f}px; text-align: center; font-size: 21px; font-weight: 700">{n}</span></button>'''
D=page('Spazio','Rubik',('background: #35104f;',sp+''.join(planet(*p,n) for p,n in zip(pp,NAMES))+bar_a('<h1 style="margin: 0; color: #fff; font-size: 28px; font-weight: 700">Scegli un pianeta</h1>',clock('#fff'))+f'''<div style="position: absolute; left: 20px; right: 20px; top: 424px; display: flex; justify-content: space-between">{pill(FOLDER,'I miei lavori','#fff','#35104f')}{pill(POWER,'Spegni','#ff7a8c','#35104f')}</div>'''))
# ---------------------------------------------------------------- submenus
APP={
'Disegno':"""<path d="M50 12 C80 12 96 32 94 54 C92 70 78 70 70 68 C60 66 56 74 60 82 C62 90 54 92 46 91 C22 88 6 70 6 50 C6 28 26 12 50 12Z" fill="#f0b878"/><path d="M94 54 C92 70 78 70 70 68 C60 66 56 74 60 82 C62 90 54 92 46 91 C34 89 24 84 17 77 C30 84 44 84 50 80 C48 66 58 58 72 60 C82 61 90 58 94 54Z" fill="#cf9150"/><circle cx="32" cy="36" r="8" fill="#e23c36"/><circle cx="54" cy="28" r="8" fill="#ffc52b"/><circle cx="75" cy="40" r="8" fill="#34b257"/><circle cx="24" cy="57" r="8" fill="#2f9df4"/>""",
'Mattoncini':"""<rect x="8" y="58" width="50" height="30" rx="3" fill="#2f9df4"/><rect x="44" y="58" width="14" height="30" rx="3" fill="#1b77cc"/><rect x="15" y="51" width="13" height="8" rx="2" fill="#2f9df4"/><rect x="37" y="51" width="13" height="8" rx="2" fill="#2f9df4"/><rect x="60" y="58" width="32" height="30" rx="3" fill="#ffc52b"/><rect x="80" y="58" width="12" height="30" rx="3" fill="#e89f0c"/><rect x="69" y="51" width="13" height="8" rx="2" fill="#ffc52b"/><rect x="26" y="24" width="50" height="30" rx="3" fill="#e23c36"/><rect x="62" y="24" width="14" height="30" rx="3" fill="#b92420"/><rect x="33" y="17" width="13" height="8" rx="2" fill="#e23c36"/><rect x="55" y="17" width="13" height="8" rx="2" fill="#e23c36"/>""",
'Cartoni animati':"""<rect x="8" y="42" width="84" height="48" rx="6" fill="#39406e"/><path d="M78 42 h8 a6 6 0 0 1 6 6 v36 a6 6 0 0 1 -6 6 h-8z" fill="#262b50"/><path d="M41 54 L63 66 L41 78Z" fill="#ffc52b"/><g transform="rotate(-12 10 38)"><rect x="8" y="22" width="84" height="16" rx="3" fill="#ffc52b"/><path d="M18 22 h14 l-9 16 h-14z M46 22 h14 l-9 16 h-14z M74 22 h14 l-9 16 h-14z" fill="#39406e"/></g>""",
'Casa in 3D':"""<path d="M50 40 L92 58 V80 L50 98 Z" fill="#cbd4ea"/><path d="M50 40 L8 58 V80 L50 98 Z" fill="#ffffff"/><path d="M50 8 L4 56 L50 74 L96 56 Z" fill="#b92420"/><path d="M50 8 L4 56 L50 74 Z" fill="#ff7466"/><path d="M22 68 L36 74 V91 L22 85Z" fill="#8a5a2b"/><path d="M62 74 L80 67 V78 L62 85Z" fill="#2f9df4"/>""",
}
AN=list(APP)
cards=''
for i,n in enumerate(AN):
    x=286+(i%2)*250; y=84+(i//2)*192
    ring=f'; outline: 6px solid {INK}' if i==0 else ''
    more='<span style="font-size: 15px; font-weight: 500; line-height: 1.2">Continua: Il mio pesce</span>' if i==0 else ''
    cards+=f"""<button style="{BTN}position: absolute; left: {x}px; top: {y}px; width: 234px; height: 176px; border-radius: 18px; background: #fff; color: {INK}{ring}; display: flex; flex-direction: column; align-items: center; justify-content: center; gap: 5px"><svg width="{92 if i==0 else 108}" height="{92 if i==0 else 108}" viewBox="0 0 100 100" aria-hidden="true">{APP[n]}</svg><span style="font-size: 21px; font-weight: 700; line-height: 1.2">{n}</span>{more}</button>"""
SA=page('Creare, stile Blocchi','Lexend',('background: #ff5a4e;',f'<svg width="800" height="480" viewBox="0 0 800 480" aria-hidden="true" style="position: absolute; left: 0; top: 0"><circle cx="120" cy="470" r="300" fill="#e23c36"/>{g(0,-6,196,2.7,OBJ["Creare"])}</svg>'+
 f'<div style="position: absolute; left: 20px; top: 12px">{pill(HOME,"Home",INK,"#fff")}</div><h1 style="margin: 0; position: absolute; left: 22px; top: 84px; font-size: 48px; line-height: 1.1; font-weight: 700; color: #fff">Creare</h1><p style="margin: 0; position: absolute; left: 24px; top: 142px; width: 230px; font-size: 19px; line-height: 1.3; font-weight: 600; color: {INK}">Scegli un programma</p><div style="position: absolute; right: 20px; top: 22px">{clock(INK)}</div>'+cards))
mo=[(30,196),(214,82),(414,82),(598,196)]
moons=''
for i,((x,y),n) in enumerate(zip(mo,AN)):
    ring='<circle cx="86" cy="66" r="63" fill="none" stroke="#fff" stroke-width="5"/>' if i==0 else ''
    moons+=f"""<button style="{BTN}position: absolute; left: {x}px; top: {y}px; width: 172px; height: 166px; background: transparent; color: #fff"><svg width="172" height="132" viewBox="0 0 172 132" aria-hidden="true" style="position: absolute; left: 0; top: 0"><circle cx="86" cy="66" r="56" fill="#f1e8fb"/><path d="M125.600 26.400 A56 56 0 0 1 46.400 105.600 A70 70 0 0 0 125.600 26.400Z" fill="#cdb8e4"/>{g(0,50,30,.72,APP[n])}{ring}</svg><span style="position: absolute; left: 0; width: 100%; top: 134px; text-align: center; font-size: 20px; font-weight: 700; line-height: 1.2">{n}</span></button>"""
st2=''.join(f'<circle cx="{(i*197+37)%800}" cy="{(i*113+19)%400}" r="{1.2+(i%3)*.8}" fill="#e9d8ff"/>' for i in range(60) if (i*113+19)%400>66 and not any(x-6<(i*197+37)%800<x+178 and y-6<(i*113+19)%400<y+172 for x,y in mo+[(320,250)]))
SC=page('Creare, stile Spazio','Rubik',('background: #35104f;',f'<svg width="800" height="480" viewBox="0 0 800 480" aria-hidden="true" style="position: absolute; left: 0; top: 0"><rect width="800" height="480" fill="#35104f"/>{st2}<path d="M116 262 Q190 170 300 148 H500 Q610 170 684 262" fill="none" stroke="#e9d8ff" stroke-width="3" stroke-dasharray="2 12" stroke-linecap="round"/><circle cx="400" cy="610" r="250" fill="#ff7a59"/><path d="M500 381 A250 250 0 0 1 650 610 A330 330 0 0 0 500 381Z" fill="#c94a34"/><g fill="#e8603f"><ellipse cx="300" cy="440" rx="34" ry="13"/><ellipse cx="478" cy="452" rx="24" ry="9"/><ellipse cx="506" cy="408" rx="14" ry="5"/></g>{g(0,326,256,1.5,OBJ["Creare"])}</svg>'+moons+
 f'<div style="position: absolute; left: 20px; top: 10px; display: flex; align-items: center; gap: 16px">{pill(HOME,"Home","#fff","#35104f")}<h1 style="margin: 0; font-size: 28px; font-weight: 700; color: #fff">Pianeta Creare</h1></div><div style="position: absolute; right: 20px; top: 20px">{clock("#fff")}</div>'))
# ---------------------------------------------------------------- home screen: the planets in a closed loop, or without lines
def home(title,loop):
    P=[(100,134),(294,174),(488,134),(682,174),(197,324),(585,324)]
    W=[70,122,82,108,72,68]
    m='<mask id="gap"><rect width="800" height="480" fill="#fff"/>'+''.join(f'<circle cx="{x}" cy="{y}" r="67" fill="#000"/><rect x="{x-w/2-9}" y="{y+60}" width="{w+18}" height="38" fill="#000"/>' for (x,y),w in zip(P,W))+'</mask>'
    old=re.search(r'<path d="M100 134 L294.*?/>',sp).group(0)
    line=f'{m}<path mask="url(#gap)" d="M100 134 L294 174 L488 134 L682 174 C815 190 815 325 585 324 Q390 390 197 324 C20 325 0 215 100 134" fill="none" stroke="#e9d8ff" stroke-width="3" stroke-dasharray="0.100 12" stroke-linecap="round"/>' if loop else ''
    return D.replace('<title>Spazio<',f'<title>{title}<').replace(old,line)
H1=home('Anello chiuso',True)
H2=home('Senza linee',False)
out={'Main':A,'Isole':C,'Spazio':D,'Programma':B,'Lavori':F,'CreareA':SA,'CreareC':SC,'HomeAnello':H1,'HomeSenza':H2}
for k,v in out.items(): open(f'project/{k}.dc.html','w').write(v)
# project/canvas.json is edited by hand from here on, so that changes made on the canvas page are kept
