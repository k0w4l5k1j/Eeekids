# moon_letture, moon_storia, moon_diario, planet7, ground7, storia_passo0..6 (the steps), diario_f0..5 (the moods), storia_* icons
# usage: python3 art_storie.py OUT_FOLDER ART_FOLDER
import subprocess, sys, os
OUT, ART = sys.argv[1], os.path.abspath(sys.argv[2])
I = '#35104f'; S = f'stroke="{I}" stroke-width="3" stroke-linejoin="round" stroke-linecap="round"'
def svg(w, h, b): return f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}">{b}</svg>'
def ball(r, a, b, x, c=60): return f'<clipPath id="c{r}{a[1:]}"><circle cx="{c}" cy="{c}" r="{r}"/></clipPath><circle cx="{c}" cy="{c}" r="{r}" fill="{b}"/><g clip-path="url(#c{r}{a[1:]})"><circle cx="{c-r*.36}" cy="{c-r*.36}" r="{r*1.07}" fill="{a}"/></g>' + x
def g(x, y, k, s, rot=0): return f'<g transform="translate({x},{y}) rotate({rot}) scale({k})">{s}</g>'
def im(f, x, y, w, h): return f'<image href="file://{ART}/{f}.png" x="{x-w/2}" y="{y-h/2}" width="{w}" height="{h}"/>'
BOOK = '<path d="M-40-24q22-9 40 3q18-12 40-3v46q-22-9-40 3q-18-12-40-3z" fill="#e23c36"/><path d="M-36-28q20-8 36 3q16-11 36-3v44q-20-8-36 3q-16-11-36-3z" fill="#fff"/><path d="M0-25v44" stroke="#cbb8e4" stroke-width="3"/><path d="M-29-17q11-3 21 1M-29-7q11-3 21 1M-29 3q11-3 21 1" stroke="#8b78a6" stroke-width="3" fill="none" stroke-linecap="round"/>'
STAR = '<path d="M0-13l3.800 8.700 9.200.8-7 6.200 2.200 9.300L0 6.200-8.200 11l2.200-9.300-7-6.200 9.200-.8z" fill="#ffc93c"/>'
READ = BOOK + '<path d="M8-17q11-4 21-1M8-7q11-4 21-1M8 3q11-4 21-1" stroke="#8b78a6" stroke-width="3" fill="none" stroke-linecap="round"/>'
MAKE = BOOK + g(19, -6, .95, '<path d="M-11 12L-7-2 7-28l11 6-15 26z" fill="#2f6fe0"/><path d="M7-28l11 6-3 6-11-6z" fill="#ff8fa8"/><path d="M-11 12l4-14 10 6z" fill="#f5d3ae"/><path d="M-11 12l1.500-5.500 4 2.500z" fill="#35104f"/>') + g(-18, -40, .8, STAR) + g(4, -46, .55, STAR)
DIARY = '<rect x="-27" y="-36" width="56" height="72" rx="6" fill="#16b5a8"/><rect x="-27" y="-36" width="13" height="72" rx="5" fill="#0e8d83"/><rect x="-5" y="-25" width="26" height="18" rx="4" fill="#fff"/><path d="M0-18h16M0-13h10" stroke="#8b78a6" stroke-width="2.500" stroke-linecap="round"/><path d="M8 22c-20-13-11-25 0-15c11-10 20 2 0 15z" fill="#ff5d7a"/><path d="M21-4h12v12H21z" fill="#ffc93c"/><circle cx="27" cy="2" r="2" fill="#35104f"/><path d="M-32-24h10M-32-8h10M-32 8h10M-32 24h10" stroke="#dfe6f5" stroke-width="4" stroke-linecap="round"/>'
P = {'moon_letture': (120, 120, ball(56, '#f0e8fb', '#cbb8e4', g(60, 62, .95, READ))), 'moon_storia': (120, 120, ball(56, '#f0e8fb', '#cbb8e4', g(60, 68, .92, MAKE))), 'moon_diario': (120, 120, ball(56, '#f0e8fb', '#cbb8e4', g(60, 60, .95, DIARY))),
  'planet7': (120, 120, ball(58, '#ffb25e', '#d97a26', g(60, 64, .95, READ) + g(60, 24, .7, STAR))),
  'ground7': (800, 250, '<clipPath id="g"><circle cx="400" cy="380" r="250"/></clipPath><circle cx="400" cy="380" r="250" fill="#d97a26"/><g clip-path="url(#g)"><circle cx="380" cy="400" r="262" fill="#ffb25e"/><g fill="#f09a42"><ellipse cx="290" cy="216" rx="34" ry="13"/><ellipse cx="478" cy="226" rx="24" ry="9"/><ellipse cx="506" cy="182" rx="14" ry="5"/></g></g>' + g(400, 104, 1.9, READ) + g(330, 50, .9, STAR, -12) + g(470, 52, .9, STAR, 12))}
L = {0: ('#ffd45c', '#d99a1f', '<path d="M0-27a21 21 0 0 1 12 38v9h-24v-9a21 21 0 0 1 12-38z" fill="#fff"/><path d="M-9 24h18M-6 31h12" stroke="#35104f" stroke-width="5" stroke-linecap="round"/><path d="M-6 10l-4-12 10 6 10-6-4 12" fill="none" stroke="#d99a1f" stroke-width="3.500" stroke-linejoin="round"/>'),
     1: ('#6fd3ff', '#3797cf', '<path d="M-26-22h17v15h-17zM9-22h17v15H9zM-8 10h17v15H-8z" fill="#fff"/><path d="M-9-15H9M17-7q0 24-8 24M-17-7q0 24 9 24" fill="none" stroke="#fff" stroke-width="4"/>'),
     2: ('#ff9d6b', '#d4602f', '<path d="M-20-30h28l12 12v46h-40z" fill="#fff"/><path d="M-12-14h16M-12-4h24M-12 6h24M-12 16h15" stroke="#d4602f" stroke-width="4" stroke-linecap="round"/>'),
     3: ('#b8f07a', '#6fb53c', '<path d="M-30-22h60v44h-60z" fill="#fff"/><path d="M-25 16l15-20 11 12 8-9 16 17z" fill="#6fb53c"/><circle cx="14" cy="-10" r="6" fill="#ffc93c"/>'),
     4: ('#b9a2ff', '#7d5fd6', '<path d="M-30-22h60v46h-60z" fill="#fff"/><path d="M-30-22h60v10h-60z" fill="#35104f"/><path d="M-24-22l6 10M-12-22l6 10M0-22l6 10M12-22l6 10" stroke="#fff" stroke-width="3.500"/><path d="M-7-5l16 10-16 10z" fill="#7d5fd6"/>'),
     5: ('#ff8fd0', '#cf4f9c', '<path d="M-10 18V-20l28-7v36" fill="none" stroke="#fff" stroke-width="6" stroke-linejoin="round"/><ellipse cx="-17" cy="19" rx="9" ry="7" fill="#fff"/><ellipse cx="11" cy="10" rx="9" ry="7" fill="#fff"/>'),
     6: ('#5fe0c8', '#2ba893', '<g transform="scale(.74)">' + READ + '</g>' + g(0, -32, .7, STAR))}
for i, (a, b, x) in L.items(): P[f'storia_passo{i}'] = (88, 88, ball(42, a, b, g(44, 44, .95, x), 44))
for i, (c, d, f) in enumerate([('#ffd45c', '#e0a51f', 1), ('#8fe0a0', '#4fb56a', 0), ('#b9c4e0', '#8593b8', 7), ('#7fc4ff', '#4a8fd0', 4), ('#ff8a7a', '#d6503f', 5), ('#c9a2ff', '#8a5fd0', 6)]):
    P[f'diario_f{i}'] = (72, 72, f'<circle cx="36" cy="36" r="33" fill="{d}"/><circle cx="33" cy="33" r="30" fill="{c}"/>' + im(f'fumetti_v{f}', 35, 36, 82, 72))
h, x = '', 0
for n, (w, hh, b) in P.items(): h += f'<div style="position:absolute;left:{x}px;top:0">{svg(w, hh, b)}</div>'; P[n] = (w, hh, x); x += w
open('/tmp/storie.html', 'w').write('<!DOCTYPE html><meta charset="utf-8"><body style="margin:0;background:transparent">' + h)
subprocess.run(['google-chrome', '--headless', '--no-sandbox', '--disable-gpu', '--hide-scrollbars', '--allow-file-access-from-files', '--default-background-color=00000000', f'--window-size={x},260', '--screenshot=/tmp/storie.png', 'file:///tmp/storie.html'], stderr=subprocess.DEVNULL, check=True)
for n, (w, hh, x) in P.items(): subprocess.run(['convert', '/tmp/storie.png', '-crop', f'{w}x{hh}+{x}+0', '+repage', '-strip', f'{OUT}/{n}.png'], check=True)
