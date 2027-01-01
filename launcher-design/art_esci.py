# The two buttons at the top left of every screen: "Esci" ends a program, "Indietro" goes back one step
import os,subprocess
ic=lambda d,w:f'<svg width="24" height="24" viewBox="0 0 24 24"><path d="{d}" fill="none" stroke="currentColor" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round"/></svg>'
for n,icon,label,w in (('b_esci',ic('M12 4H5V20H12M11 12H21M17 8L21 12L17 16',3),'Esci',118),('b_indietro',ic('M14 4L6 12L14 20',4),'Indietro',118)):
    for f in ('','_f'):
        o='box-shadow:0 0 0 3px #35104f,0 0 0 7px #ffd45c;' if f else ''
        open('/tmp/a.html','w').write(f'<!doctype html><meta charset=utf-8><style>@font-face{{font-family:Rubik;font-weight:700;src:url(file://{os.getcwd()}/fonts/Rubik-Bold.ttf)}}body{{margin:0}}svg{{display:block}}</style><div style="position:absolute;left:8px;top:8px;width:{w}px;height:44px;border-radius:22px;background:#fff;color:#35104f;{o}display:flex;align-items:center;justify-content:center;gap:8px;font:700 18px Rubik">{icon}{label}</div>')
        out=f'../vm/system/base/art/{n}{f}.png'
        subprocess.run(['google-chrome','--headless','--no-sandbox','--disable-gpu','--hide-scrollbars','--allow-file-access-from-files','--default-background-color=00000000','--window-size=500,200','--virtual-time-budget=3000','--screenshot=/tmp/a.png','file:///tmp/a.html'],stderr=subprocess.DEVNULL,check=True)
        subprocess.run(['convert','/tmp/a.png','-crop',f'{w+16}x60+0+0','+repage','-define','png:color-type=6',out],check=True)
