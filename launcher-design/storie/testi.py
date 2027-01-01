# letture.txt -> letture_testi.h       usage: python3 testi.py letture.txt letture_testi.h
import sys, re
K = {'storia': 0, 'vero': 1, 'scegli': 2}
def c(s): return 'NULL' if s is None else '"' + s.replace('\\', '\\\\').replace('"', '\\"').replace('\n', '\\n') + '"'
books = []
for l in open(sys.argv[1], encoding='utf-8').read().split('\n'):
    if not l.strip(): continue
    h, r = l[0], l[1:]
    if h == '#': i, t, k, v = r.split('|'); b = dict(id=i, title=t, kind=K[k], lv=int(v), sec=[], q=[], talk=''); books.append(b); lab = None
    elif h == '=': lab = r
    elif h == '@': b['sec'].append(dict(pic=r, text=[], label=lab, go=[], end=None)); lab = None
    elif h == '>': b['sec'][-1]['go'].append(r.split('|'))
    elif h == '!': b['sec'][-1]['end'] = r
    elif h in '?~': n, t = r.split('|'); b['q'].append(dict(at=int(n) - 1, t=t, order=h == '~', o=[]))
    elif h == '+' and b['q']: b['q'][-1]['o'].append((1, r))
    elif h == '-' and b['q']: b['q'][-1]['o'].append((0, r))
    elif h.isdigit() and b['q']: b['q'][-1]['o'].append((int(h), r))
    elif h == '*': b['talk'] = r
    else: b['sec'][-1]['text'].append(l)
o = ['/* made by tools/testi.py from letture.txt: change that file, not this one. All texts are original, written for EeeKids; the fable of the crow is a retelling of Aesop. */',
     'typedef struct { const char *pic, *text, *end; int go[2]; const char *say[2]; } Sec;', 'typedef struct { int at, order; const char *t, *o[5]; } Quest;      /* o[0] is the right one; with order all of them in their right order */',
     'typedef struct { const char *id, *title, *talk; int kind, lv, nsec, nq; const Sec *sec; const Quest *q; } Book;']
for b in books:
    L = {s['label']: i for i, s in enumerate(b['sec']) if s['label']}
    o.append(f"static const Sec S_{b['id']}[] = {{")
    seen = {0}
    for s in b['sec']:
        g = [(L[x], y) for x, y in s['go']] + [(-1, None)] * 2
        seen |= {x for x, _ in g}
        o.append(f"    {{{c(s['pic'])}, {c(chr(10).join(s['text']))}, {c(s['end'])}, {{{g[0][0]}, {g[1][0]}}}, {{{c(g[0][1])}, {c(g[1][1])}}}}},")
        if b['kind'] == 2: assert s['go'] and len(s['go']) == 2 or s['end'], (b['id'], s['label'])
    o.append('};')
    if b['kind'] == 2: assert seen >= set(range(len(b['sec']))), b['id']
    else: assert all(q['at'] < len(b['sec']) for q in b['q']) and b['q']
    if b['q']:
        o.append(f"static const Quest Q_{b['id']}[] = {{")
        for q in b['q']:
            if not q['order']: assert q['o'][0][0] == 1 and len(q['o']) == 3, q
            o.append(f"    {{{q['at']}, {int(q['order'])}, {c(q['t'])}, {{{', '.join(c(x) for _, x in q['o'])}}}}},")
        o.append('};')
    n = sum(len(re.sub(r'\[([^|]*)\|[^]]*\]', r'\1', ' '.join(s['text'])).split()) for s in b['sec'])
    print(f"{b['id']:10} level {b['lv']} {['story', 'true', 'choose'][b['kind']]:7}{n:5} words {len(b['sec'])} scenes {len(b['q'])} questions")
o.append('static const Book BOOK[] = {')
for b in books: o.append(f"    {{{c(b['id'])}, {c(b['title'])}, {c(b['talk'])}, {b['kind']}, {b['lv']}, {len(b['sec'])}, {len(b['q'])}, S_{b['id']}, {'Q_' + b['id'] if b['q'] else 'NULL'}}},")
o += ['};', '#define NBOOK ((int)SDL_arraysize(BOOK))']
open(sys.argv[2], 'w', encoding='utf-8').write('\n'.join(o) + '\n')
