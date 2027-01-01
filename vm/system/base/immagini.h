/* The pictures a child brings into Disegno, Cartoni and Fumetti (works, photos, what was copied). Include after comune.h.
   1. The handles, the same everywhere: drag the middle = move, a yellow corner = bigger or smaller, the green knob = turn. All in points of the screen.
        Riquadro q = {x, y, half width, half height, turn};  h = mano_su(&q, area, mx, my);  mano_prendi(&q, h, area, mx, my);  while pulling: k = mano_tira(&q, mx, my, least, most);
        mano_disegna(&q, area, colour of the dots);  mano_zoom(&q, notches, least, most) for the wheel. k = how many times bigger than before.
   2. A list of pictures that can still be moved after the child drew on them (Disegno, Cartoni). For each picture the list knows the sheet as it was below it;
      what is drawn later is the difference between the sheet and "below + picture". So a picture moves and the drawing on it stays.
      The sheet has colours times alpha. imm_opaco = 1 when the sheet has no see-through parts (Disegno). */
#ifndef IMMAGINI_H
#define IMMAGINI_H

/* ---------------------------------------------------------------- the handles */
typedef struct { double x, y, hw, hh, turn; } Riquadro;
enum { MANO_NO, MANO_MUOVI, MANO_GIRA, MANO_ANGOLO };           /* MANO_ANGOLO + 0..3: the corner, clockwise from the top left one */
static struct { int h; double fx, fy, ox, oy; Riquadro da; } mano;
KIT void mano_vero(const Riquadro *q, int h, double *x, double *y)      /* where a handle belongs */
{
    double c = cos(q->turn), s = sin(q->turn), w = SDL_max(q->hw, 13), t = SDL_max(q->hh, 13);
    double u = h == MANO_ANGOLO || h == MANO_ANGOLO + 3 ? -w : w, v = h == MANO_ANGOLO || h == MANO_ANGOLO + 1 ? -t : t;
    if (h == MANO_MUOVI) u = v = 0;
    if (h == MANO_GIRA) { u = 0; v = -t - 30; }
    *x = q->x + u * c - v * s; *y = q->y + u * s + v * c;
}
KIT void mano_dove(const Riquadro *q, int h, SDL_Rect a, double *x, double *y)     /* where it is drawn: always in sight */
{
    mano_vero(q, h, x, y);
    *x = SDL_clamp(*x, a.x + 13, a.x + a.w - 14); *y = SDL_clamp(*y, a.y + 13, a.y + a.h - 14);
    if (h == MANO_GIRA) for (int k = 0; k < 4; k++) {           /* never on top of a corner */
        double u, v;
        mano_dove(q, MANO_ANGOLO + k, a, &u, &v);
        if (hypot(*x - u, *y - v) < 26) { *x = SDL_clamp(q->x, a.x + 40, a.x + a.w - 40); *y = SDL_clamp(*y, a.y + 13, a.y + a.h - 14); if (hypot(*x - u, *y - v) < 26) *y = v < a.y + a.h / 2 ? v + 30 : v - 30; }
    }
}
KIT int mano_dentro(const Riquadro *q, double mx, double my)
{
    double u = mx - q->x, v = my - q->y, c = cos(q->turn), s = sin(q->turn);
    return fabs(u * c + v * s) <= q->hw + 4 && fabs(v * c - u * s) <= q->hh + 4;
}
KIT int mano_su(const Riquadro *q, SDL_Rect a, int mx, int my)
{
    double best = 18, x, y;
    int b = MANO_NO;
    for (int h = MANO_GIRA; h < MANO_ANGOLO + 4; h++) { mano_dove(q, h, a, &x, &y); double d = hypot(mx - x, my - y); if (d < best) { best = d; b = h; } }
    return b ? b : mano_dentro(q, mx, my) ? MANO_MUOVI : MANO_NO;
}
KIT void mano_prendi(const Riquadro *q, int h, SDL_Rect a, int mx, int my)
{
    double x, y;
    (void)a;
    mano.h = h; mano.da = *q;
    mano_vero(q, h, &x, &y);
    if (h == MANO_GIRA) { mano.ox = remainder(q->turn - atan2(my - q->y, mx - q->x), 2 * M_PI); return; }
    mano.ox = x - mx; mano.oy = y - my;
    if (h >= MANO_ANGOLO) mano_vero(q, MANO_ANGOLO + (h - MANO_ANGOLO + 2) % 4, &mano.fx, &mano.fy);    /* the corner in front of it stays where it is */
}
/* least and most: the smallest and the biggest half diagonal */
KIT double mano_tira(Riquadro *q, int mx, int my, double least, double most)
{
    double k = 1, d0 = hypot(mano.da.hw, mano.da.hh);
    *q = mano.da;
    if (mano.h == MANO_MUOVI) { q->x = mx + mano.ox; q->y = my + mano.oy; }
    else if (mano.h == MANO_GIRA) {
        if (hypot(mx - q->x, my - q->y) < 6) return 1;
        q->turn = remainder(atan2(my - q->y, mx - q->x) + mano.ox, 2 * M_PI);
        double r = round(q->turn / (M_PI / 4)) * (M_PI / 4);
        if (fabs(q->turn - r) < .07) q->turn = r;               /* easy to keep it straight */
    } else {
        double x, y, u, v;
        mano_vero(&mano.da, mano.h, &x, &y);
        u = x - mano.fx; v = y - mano.fy;                       /* along the diagonal: the shape stays */
        k = ((mx + mano.ox - mano.fx) * u + (my + mano.oy - mano.fy) * v) / (u * u + v * v);
        k = SDL_clamp(k, SDL_min(1, least / d0), SDL_max(1, most / d0));
        q->hw *= k; q->hh *= k;
        q->x = mano.fx + (q->x - mano.fx) * k; q->y = mano.fy + (q->y - mano.fy) * k;
    }
    return k;
}
KIT double mano_zoom(Riquadro *q, double notches, double least, double most)
{
    double d = hypot(q->hw, q->hh), k = SDL_clamp(pow(1.1, notches), SDL_min(1, least / d), SDL_max(1, most / d));
    q->hw *= k; q->hh *= k;
    return k;
}
KIT void mano_punti(double ax, double ay, double bx, double by, SDL_Rect a, Uint32 c)
{
    int n = SDL_clamp((int)(hypot(bx - ax, by - ay) / 12), 1, 400);
    for (int i = 0; i < n; i++) {
        double x = ax + (bx - ax) * i / n, y = ay + (by - ay) * i / n;
        if (x > a.x + 1 && y > a.y + 1 && x < a.x + a.w - 2 && y < a.y + a.h - 2) { disc(scr, x, y, 2.4, 0xffffff); disc(scr, x, y, 1.6, c); }
    }
}
KIT void mano_disegna(const Riquadro *q, SDL_Rect a, Uint32 c, int handles)
{
    double p[4][2], x, y;
    for (int i = 0; i < 4; i++) mano_vero(q, MANO_ANGOLO + i, &p[i][0], &p[i][1]);
    for (int i = 0; i < 4; i++) mano_punti(p[i][0], p[i][1], p[(i + 1) % 4][0], p[(i + 1) % 4][1], a, c);
    if (!handles) return;
    mano_dove(q, MANO_GIRA, a, &x, &y);
    if (y < q->y || q->turn) mano_punti((p[0][0] + p[1][0]) / 2, (p[0][1] + p[1][1]) / 2, x, y, a, c);
    for (int h = MANO_GIRA; h < MANO_ANGOLO + 4; h++) {
        mano_dove(q, h, a, &x, &y);
        disc(scr, x, y, 11, NIGHT); disc(scr, x, y, 8.5, h == MANO_GIRA ? 0x6fd38b : SUN);
        if (h == MANO_GIRA) for (int k = 0; k < 14; k++) disc(scr, x + 4 * cos(k * .36 - 1), y + 4 * sin(k * .36 - 1), .9, NIGHT);
    }
}
#define MANO_DETTO "Trascinala. Gli angoli cambiano misura, il verde la gira"

/* ---------------------------------------------------------------- pictures that can still be moved */
#ifndef MANO_SOLA                               /* Fumetti has its own things and needs only the handles */
#define MAXIMM 8
#define IMMPX 800                               /* the longest side kept of a picture */
typedef struct { int refs, w, h; SDL_Surface *lev[4]; Uint8 *png; Uint32 len; } Foto;      /* full, 1/2, 1/4, 1/8, colours times alpha, with an empty border of 2 */
typedef struct { Foto *f; double x, y, k, turn; int flip, fondo; SDL_Surface *sotto; } Immagine;       /* fondo: it is the background; sotto: the sheet below it, never changed */
typedef struct { int n; Immagine i[MAXIMM]; } Immagini;
static int imm_opaco;
static void (*imm_righe)(SDL_Surface *s, SDL_Rect r);           /* lines that stay on top of a background, or NULL */

KIT Uint32 *imm_fila(SDL_Surface *s, int y) { return (Uint32 *)((Uint8 *)s->pixels + y * s->pitch); }
KIT Uint32 imm_sopra(Uint32 b, Uint32 t)        /* t (times its alpha) on top of b */
{
    unsigned a = t >> 24, r = 256 - a - (a >> 7);
    if (a == 255) return t;
    if (!t) return b;
    return t + (((b & 0xff00ff) * r >> 8 & 0xff00ff) | ((b >> 8 & 0xff00ff) * r & 0xff00ff00));
}
KIT SDL_Surface *imm_foglio(int w, int h)
{
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!s) { fprintf(stderr, "no memory\n"); exit(1); }
    SDL_FillRect(s, NULL, 0); SDL_SetSurfaceBlendMode(s, SDL_BLENDMODE_NONE);
    return s;
}
KIT void imm_come(SDL_Surface *da, SDL_Surface *a) { for (int y = 0; y < a->h; y++) memcpy(imm_fila(a, y), imm_fila(da, y), (size_t)a->w * 4); }
KIT SDL_Surface *imm_copia(SDL_Surface *s) { SDL_Surface *d = imm_foglio(s->w, s->h); imm_come(s, d); return d; }
KIT SDL_Rect imm_taglia(SDL_Rect r, SDL_Surface *s) { SDL_Rect a = {0, 0, s->w, s->h}, o; return SDL_IntersectRect(&r, &a, &o) ? o : (SDL_Rect){0, 0, 0, 0}; }

KIT void foto_lascia(Foto *f)
{
    if (!f || --f->refs) return;
    for (int l = 0; l < 4; l++) SDL_FreeSurface(f->lev[l]);
    free(f->png); free(f);
}
KIT Foto *foto_nuova(SDL_Surface *s)            /* usual colours; freed here. NULL when it is empty */
{
    SDL_Surface *b = s && (s->w > IMMPX || s->h > IMMPX) ? smaller(s, IMMPX, IMMPX) : s;
    if (b != s) SDL_FreeSurface(s);
    if (!b) return NULL;
    Foto *f = calloc(1, sizeof *f);
    if (!f) { SDL_FreeSurface(b); return NULL; }
    f->refs = 1; f->w = b->w + 4; f->h = b->h + 4;
    f->lev[0] = imm_foglio(f->w, f->h);
    for (int y = 0; y < b->h; y++) memcpy(imm_fila(f->lev[0], y + 2) + 2, imm_fila(b, y), (size_t)b->w * 4);
    SDL_FreeSurface(b);
    for (int l = 1; l < 4; l++) if (!(f->lev[l] = smaller(f->lev[0], SDL_max(2, f->w >> l), SDL_max(2, f->h >> l)))) f->lev[l] = imm_foglio(2, 2);
    for (int l = 0; l < 4; l++) for (int y = 0; y < f->lev[l]->h; y++) for (int x = 0; x < f->lev[l]->w; x++) {
        Uint32 *c = imm_fila(f->lev[l], y) + x, a = *c >> 24;
        *c = a << 24 | (*c >> 16 & 255) * a / 255 << 16 | (*c >> 8 & 255) * a / 255 << 8 | (*c & 255) * a / 255;
    }
    return f;
}
KIT int foto_png(Foto *f)                       /* only when it has to be saved, and only once */
{
    if (f->png) return 1;
    SDL_Surface *s = imm_foglio(f->w - 4, f->h - 4);
    for (int y = 0; y < s->h; y++) memcpy(imm_fila(s, y), imm_fila(f->lev[0], y + 2) + 2, (size_t)s->w * 4);
    colori_pieni(s);
    size_t room = (size_t)s->w * (size_t)s->h * 4 + (size_t)s->h + 70000;
    SDL_RWops *o = (f->png = malloc(room)) ? SDL_RWFromMem(f->png, (int)room) : NULL;
    int ok = o && !IMG_SavePNG_RW(s, o, 0);
    f->len = ok ? (Uint32)SDL_RWtell(o) : 0;
    if (o) SDL_RWclose(o);
    SDL_FreeSurface(s);
    if (!ok) { free(f->png); f->png = NULL; }
    else { Uint8 *p = realloc(f->png, f->len); if (p) f->png = p; }
    return ok;
}

KIT void imm_prendi(Immagini *a, const Immagini *da)    /* a becomes a copy; the pictures and sheets are shared */
{
    Immagini v = *a;
    for (int i = 0; i < da->n; i++) { da->i[i].f->refs++; if (da->i[i].sotto) da->i[i].sotto->refcount++; }
    *a = *da;
    for (int i = 0; i < v.n; i++) { foto_lascia(v.i[i].f); SDL_FreeSurface(v.i[i].sotto); }
}
KIT void imm_vuota(Immagini *a) { static const Immagini Z; imm_prendi(a, &Z); }
KIT Riquadro imm_quadro(const Immagine *m, int ox, int oy) { return (Riquadro){ox + m->x, oy + m->y, (m->f->w - 4) * m->k / 2, (m->f->h - 4) * m->k / 2, m->turn}; }
KIT SDL_Rect imm_spazio(const Immagine *m)      /* what it covers, with its handles */
{
    double h = hypot(m->f->w, m->f->h) * m->k / 2 + 46;
    return (SDL_Rect){(int)floor(m->x - h), (int)floor(m->y - h), (int)(2 * h) + 2, (int)(2 * h) + 2};
}
KIT void imm_stampa(SDL_Surface *su, const Immagine *m, SDL_Rect dentro)        /* draws it, only inside this part of the sheet */
{
    int l = 0;
    double w = m->f->w * m->k, h = m->f->h * m->k, c = cos(m->turn), z = sin(m->turn), g = m->flip ? -1 : 1;
    while (l < 3 && m->f->lev[l + 1]->w >= w) l++;
    SDL_Surface *s = m->f->lev[l];
    double ku = s->w / w, kv = s->h / h, hx = (w * fabs(c) + h * fabs(z)) / 2 + 1, hy = (w * fabs(z) + h * fabs(c)) / 2 + 1;
    SDL_Rect q = {(int)floor(m->x - hx), (int)floor(m->y - hy), (int)(2 * hx) + 2, (int)(2 * hy) + 2}, o;
    dentro = imm_taglia(dentro, su);
    if (!SDL_IntersectRect(&q, &dentro, &o)) return;
    q = o;
    int du = (int)lround(c * ku * g * 65536), dv = (int)lround(-z * kv * 65536);
    for (int y = q.y; y < q.y + q.h; y++) {
        Uint32 *t = imm_fila(su, y);
        double px = q.x + .5 - m->x, py = y + .5 - m->y;
        int u = (int)lround(((px * c + py * z) * ku * g + s->w / 2. - .5) * 65536), v = (int)lround(((py * c - px * z) * kv + s->h / 2. - .5) * 65536);
        for (int x = q.x; x < q.x + q.w; x++, u += du, v += dv) {
            int a = u >> 16, b = v >> 16;
            if (a < 0 || b < 0 || a >= s->w - 1 || b >= s->h - 1) continue;         /* the pictures have an empty border */
            unsigned f = (u >> 8) & 255, e = (v >> 8) & 255, k[4] = {(256 - f) * (256 - e) >> 8, f * (256 - e) >> 8, (256 - f) * e >> 8, f * e >> 8};
            Uint32 *p = imm_fila(s, b) + a, *p2 = imm_fila(s, b + 1) + a, n[4] = {p[0], p[1], p2[0], p2[1]}, rb = 0, ag = 0;
            if (!(n[0] | n[1] | n[2] | n[3])) continue;
            k[0] += 256 - (k[0] + k[1] + k[2] + k[3]);          /* so that what is full stays full */
            for (int i = 0; i < 4; i++) { rb += (n[i] & 0xff00ff) * k[i]; ag += (n[i] >> 8 & 0xff00ff) * k[i]; }
            t[x] = imm_sopra(t[x], (rb >> 8 & 0xff00ff) | (ag & 0xff00ff00));
            if (imm_opaco) t[x] |= 0xff000000;
        }
    }
    if (m->fondo && imm_righe) imm_righe(su, q);
}
KIT SDL_Surface *imm_con(const Immagine *m)     /* a new sheet: what is below it, and the picture */
{
    SDL_Surface *d = imm_copia(m->sotto);
    imm_stampa(d, m, (SDL_Rect){0, 0, d->w, d->h});
    return d;
}
KIT SDL_Surface *imm_pulito(const Immagini *a, int n, SDL_Surface *base)       /* only the first n pictures, without anything drawn; base: the empty sheet, or NULL */
{
    SDL_Surface *d = base ? imm_copia(base) : imm_foglio(a->i[0].sotto->w, a->i[0].sotto->h);
    for (int i = 0; i < n; i++) imm_stampa(d, &a->i[i], (SDL_Rect){0, 0, d->w, d->h});
    return d;
}
/* what is drawn on "prima" to get "dopo", as a see-through sheet. The soft edge of a line gives back the colour of what was below it. */
#define IMM_UGUALI(p, q) (!(((p) ^ (q)) & (imm_opaco ? 0xffffffu : 0xffffffffu)))
KIT int imm_lontano(Uint32 a, Uint32 b) { int r = (int)(a >> 16 & 255) - (int)(b >> 16 & 255), g = (int)(a >> 8 & 255) - (int)(b >> 8 & 255), c = (int)(a & 255) - (int)(b & 255); return r * r + g * g + c * c; }
KIT SDL_Surface *imm_disegno(SDL_Surface *dopo, SDL_Surface *prima)
{
    int w = dopo->w, h = dopo->h;
    SDL_Surface *d = imm_foglio(w, h);
    for (int y = 0; y < h; y++) {
        Uint32 *a = imm_fila(dopo, y), *b = imm_fila(prima, y), *o = imm_fila(d, y);
        for (int x = 0; x < w; x++) {
            if (IMM_UGUALI(a[x], b[x])) continue;
            Uint32 p = a[x], q = b[x];
            if (imm_opaco) { p |= 0xff000000; q |= 0xff000000; }
            o[x] = p;
            if (p >> 24 != 255 || q >> 24 != 255) continue;
            int edge = 0, best = imm_lontano(p, q), bx = x, by = y;
            for (int k = 0; k < 9; k++) {
                int u = x + k % 3 - 1, v = y + k / 3 - 1;
                if (k == 4 || u < 0 || v < 0 || u >= w || v >= h) continue;
                Uint32 p2 = imm_fila(dopo, v)[u], q2 = imm_fila(prima, v)[u];
                if (IMM_UGUALI(p2, q2)) { edge = 1; continue; }
                int f = imm_lontano(p2, q);
                if (f > best) { best = f; bx = u; by = v; }
            }
            if (!edge || (bx == x && by == y)) continue;
            Uint32 c = imm_fila(dopo, by)[bx];
            double dot = 0, all = 0, off = 0;
            for (int k = 0; k < 24; k += 8) { double e = (double)(c >> k & 255) - (q >> k & 255); dot += e * ((double)(p >> k & 255) - (q >> k & 255)); all += e * e; }
            double t = SDL_clamp(dot / all, 0, 1);
            for (int k = 0; k < 24; k += 8) { double e = (double)(q >> k & 255) + t * ((double)(c >> k & 255) - (q >> k & 255)) - (p >> k & 255); off += e * e; }
            if (off > 500 || t > .97) continue;                 /* another colour, not a soft edge */
            Uint32 n = (Uint32)(t * 255 + .5);
            o[x] = n << 24 | (c >> 16 & 255) * n / 255 << 16 | (c >> 8 & 255) * n / 255 << 8 | (c & 255) * n / 255;
        }
    }
    return d;
}
KIT void imm_posa(SDL_Surface *su, SDL_Surface *disegno, SDL_Rect r)
{
    r = imm_taglia(r, su);
    for (int y = r.y; y < r.y + r.h; y++) { Uint32 *o = imm_fila(su, y), *t = imm_fila(disegno, y); for (int x = r.x; x < r.x + r.w; x++) if (t[x]) {
        Uint32 n = imm_sopra(o[x], t[x]);
        if (imm_opaco) n |= 0xff000000;
        if (t[x] >> 24 > 127 && n >> 24 == 255 && IMM_UGUALI(n, o[x])) n ^= 1;     /* the same colour as below: a hair different, as in imm_segna */
        o[x] = n;
    } }
}
/* below the pictures from i on the sheet changed from "prima" to "dopo" (both freed here): the pictures above and the sheet follow */
KIT void imm_ricuci(Immagini *a, int i, SDL_Surface *prima, SDL_Surface *dopo, SDL_Surface *foglio)
{
    SDL_Rect all = {0, 0, foglio->w, foglio->h};
    for (; i <= a->n; i++) {
        SDL_Surface *d = imm_disegno(i < a->n ? a->i[i].sotto : foglio, prima);
        imm_posa(dopo, d, all);
        SDL_FreeSurface(d); SDL_FreeSurface(prima);
        if (i == a->n) { imm_come(dopo, foglio); SDL_FreeSurface(dopo); return; }
        prima = imm_con(&a->i[i]);
        SDL_FreeSurface(a->i[i].sotto); a->i[i].sotto = dopo;
        dopo = imm_con(&a->i[i]);
    }
}
KIT void imm_cambia(Immagini *a, int i, const Immagine *m, SDL_Surface *foglio)        /* picture i gets the place, size and side of m */
{
    SDL_Surface *prima = imm_con(&a->i[i]);
    Immagine *o = &a->i[i];
    o->x = m->x; o->y = m->y; o->k = m->k; o->turn = m->turn; o->flip = m->flip;
    imm_ricuci(a, i + 1, prima, imm_con(o), foglio);
}
KIT void imm_togli(Immagini *a, int i, SDL_Surface *foglio)
{
    SDL_Surface *prima = imm_con(&a->i[i]), *dopo = a->i[i].sotto;
    foto_lascia(a->i[i].f);
    memmove(&a->i[i], &a->i[i + 1], (size_t)(--a->n - i) * sizeof *a->i);
    if (dopo->refcount > 1) { SDL_Surface *c = imm_copia(dopo); SDL_FreeSurface(dopo); dopo = c; }
    imm_ricuci(a, i, prima, dopo, foglio);
}
/* on top of everything. The list keeps f (one more owner). When it is full the lowest one becomes part of the drawing. Gives its number */
KIT int imm_metti(Immagini *a, Foto *f, double x, double y, double k, double turn, int flip, SDL_Surface *foglio)
{
    if (a->n == MAXIMM) {
        int i = a->i[0].fondo;
        foto_lascia(a->i[i].f); SDL_FreeSurface(a->i[i].sotto);
        memmove(&a->i[i], &a->i[i + 1], (size_t)(--a->n - i) * sizeof *a->i);
    }
    f->refs++;
    a->i[a->n] = (Immagine){f, x, y, k, turn, flip, 0, imm_copia(foglio)};
    imm_stampa(foglio, &a->i[a->n], (SDL_Rect){0, 0, foglio->w, foglio->h});
    return a->n++;
}
/* below everything: vuoto is the empty sheet. m says its place; the list keeps m->f (one more owner) */
KIT void imm_metti_sotto(Immagini *a, const Immagine *m, SDL_Surface *vuoto, SDL_Surface *foglio)
{
    if (a->n == MAXIMM) { int i = a->i[0].fondo; foto_lascia(a->i[i].f); SDL_FreeSurface(a->i[i].sotto); memmove(&a->i[i], &a->i[i + 1], (size_t)(--a->n - i) * sizeof *a->i); }
    memmove(&a->i[1], &a->i[0], (size_t)a->n++ * sizeof *a->i);
    a->i[0] = *m; m->f->refs++; a->i[0].sotto = imm_copia(vuoto);
    imm_ricuci(a, 1, imm_copia(vuoto), imm_con(&a->i[0]), foglio);
}
/* the rubber went over the sheet (mask: 0..255 for each point): what was drawn below the pictures goes away there too. vuoto: the empty sheet, or NULL */
KIT void imm_gomma(Immagini *a, const Uint8 *mask, SDL_Surface *vuoto)
{
    if (!a->n) return;
    SDL_Surface *p = vuoto ? imm_copia(vuoto) : imm_foglio(a->i[0].sotto->w, a->i[0].sotto->h);
    for (int i = 0; i < a->n; i++) {
        SDL_Surface *d = imm_copia(a->i[i].sotto);
        const Uint8 *m = mask;
        for (int y = 0; y < d->h; y++) { Uint32 *o = imm_fila(d, y), *t = imm_fila(p, y); for (int x = 0; x < d->w; x++, m++) if (*m) {
            unsigned b = *m + (*m >> 7);
            o[x] = (((t[x] & 0xff00ff) * b + (o[x] & 0xff00ff) * (256 - b)) >> 8 & 0xff00ff) | (((t[x] >> 8 & 0xff00ff) * b + (o[x] >> 8 & 0xff00ff) * (256 - b)) & 0xff00ff00);
        } }
        SDL_FreeSurface(a->i[i].sotto); a->i[i].sotto = d;
        imm_stampa(p, &a->i[i], (SDL_Rect){0, 0, p->w, p->h});
    }
    SDL_FreeSurface(p);
}
/* something was just drawn (mask) on the highest picture's sheet: where it has the very colour that was there already it becomes a hair different,
   so that it is known as drawn later, and stays when the picture moves away */
KIT void imm_segna(const Immagini *a, const Uint8 *mask, SDL_Surface *foglio)
{
    if (!a->n) return;
    SDL_Surface *c = imm_con(&a->i[a->n - 1]);
    for (int y = 0; y < c->h; y++) { Uint32 *o = imm_fila(foglio, y), *t = imm_fila(c, y); for (int x = 0; x < c->w; x++, mask++) if (*mask > 127 && IMM_UGUALI(o[x], t[x]) && (imm_opaco || o[x] >> 24 == 255)) o[x] ^= 1; }
    SDL_FreeSurface(c);
}
KIT int imm_qui(const Immagini *a, double x, double y)  /* the highest picture at this point of the sheet, -1 = none */
{
    for (int i = a->n - 1; i >= 0; i--) {
        const Immagine *m = &a->i[i];
        double c = cos(m->turn), z = sin(m->turn), px = x - m->x, py = y - m->y, u = (px * c + py * z) / m->k * (m->flip ? -1 : 1) + m->f->w / 2., v = (py * c - px * z) / m->k + m->f->h / 2.;
        if (u < 0 || v < 0 || u >= m->f->w || v >= m->f->h) continue;
        for (int k = 0; k < 9; k++) { int p = (int)u + (k % 3 - 1) * 4, q = (int)v + (k / 3 - 1) * 4; if (p >= 0 && q >= 0 && p < m->f->w && q < m->f->h && imm_fila(m->f->lev[0], q)[p] >> 24 > 40) return i; }
    }
    return -1;
}
KIT double imm_k_pieno(const Foto *f, int w, int h) { return SDL_max((w + 2.) / (f->w - 4), (h + 2.) / (f->h - 4)); }       /* fills the whole sheet */
KIT double imm_k_dentro(const Foto *f, double w, double h) { return SDL_min(w / (f->w - 4), h / (f->h - 4)); }

/* ---- in a file. The lists of several sheets go together: a picture or a sheet that is in more than one is written once.
   All little endian: "IMG1", how many pictures, sheets and lists; each picture: length, png; each sheet: which list it is compared with, length, runs; each list: how many, and each: picture, sheet, x y k turn (float), flip, fondo.
   A sheet is written as its difference from the finished sheet of its list, which the reader must have already. */
typedef struct { Uint8 *p; size_t n, max; int bad; } ImmBuf;
KIT void imm_byte(ImmBuf *b, const void *d, size_t n)
{
    if (b->bad) return;
    if (b->n + n > b->max) { size_t m = (b->n + n) * 3 / 2 + 4096; Uint8 *p = realloc(b->p, m); if (!p) { b->bad = 1; return; } b->p = p; b->max = m; }
    memcpy(b->p + b->n, d, n); b->n += n;
}
KIT void imm_num(ImmBuf *b, Uint32 v) { imm_byte(b, &v, 4); }
/* a run: its length * 4 + kind (0 as in the finished sheet, 1 one colour many times, 2 the colours one by one) */
KIT void imm_corse(ImmBuf *b, SDL_Surface *s, SDL_Surface *come)
{
    int n = s->w * s->h, w = s->w;
#define AT(S, i) (imm_fila(S, (i) / w)[(i) % w] | (imm_opaco ? 0xff000000u : 0))
    for (int i = 0; i < n; ) {
        int j = i;
        while (j < n && AT(s, j) == AT(come, j)) j++;
        if (j > i) { imm_num(b, (Uint32)(j - i) << 2); i = j; continue; }
        while (j < n && AT(s, j) == AT(s, i)) j++;
        if (j - i > 2) { imm_num(b, (Uint32)(j - i) << 2 | 1); imm_num(b, AT(s, i)); i = j; continue; }
        for (j = i; j < n && AT(s, j) != AT(come, j) && !(j + 2 < n && AT(s, j) == AT(s, j + 1) && AT(s, j) == AT(s, j + 2)); ) j++;
        imm_num(b, (Uint32)(j - i) << 2 | 2);
        for (; i < j; i++) imm_num(b, AT(s, i));
    }
#undef AT
}
KIT void imm_scrivi(ImmBuf *b, Immagini **l, SDL_Surface **fogli, int nl)
{
    int all = 0, nf = 0, ns = 0;
    for (int i = 0; i < nl; i++) all += l[i]->n;
    Foto **f = malloc(sizeof *f * (size_t)(all + 1));
    SDL_Surface **s = malloc(sizeof *s * (size_t)(all + 1));
    int *di = malloc(sizeof *di * (size_t)(all + 1));
    if (!f || !s || !di) { b->bad = 1; goto out; }
#define TROVA(t, n, v) ({ int q_ = 0; while (q_ < n && t[q_] != v) q_++; q_; })
    for (int i = 0; i < nl; i++) for (int k = 0; k < l[i]->n; k++) {
        const Immagine *m = &l[i]->i[k];
        if (TROVA(f, nf, m->f) == nf) f[nf++] = m->f;
        if (m->sotto && TROVA(s, ns, m->sotto) == ns) { di[ns] = i; s[ns++] = m->sotto; }
    }
    imm_byte(b, "IMG1", 4); imm_num(b, (Uint32)nf); imm_num(b, (Uint32)ns); imm_num(b, (Uint32)nl);
    for (int i = 0; i < nf; i++) { if (!foto_png(f[i])) { b->bad = 1; goto out; } imm_num(b, f[i]->len); imm_byte(b, f[i]->png, f[i]->len); }
    for (int i = 0; i < ns; i++) {
        size_t at;
        imm_num(b, (Uint32)di[i]); at = b->n; imm_num(b, 0);
        imm_corse(b, s[i], fogli[di[i]]);
        if (!b->bad) { Uint32 n = (Uint32)(b->n - at - 4); memcpy(b->p + at, &n, 4); }
    }
    for (int i = 0; i < nl; i++) {
        imm_num(b, (Uint32)l[i]->n);
        for (int k = 0; k < l[i]->n; k++) {
            const Immagine *m = &l[i]->i[k];
            float v[4] = {(float)m->x, (float)m->y, (float)m->k, (float)m->turn};
            imm_num(b, (Uint32)TROVA(f, nf, m->f)); imm_num(b, m->sotto ? (Uint32)TROVA(s, ns, m->sotto) : 0xffffffffu);
            imm_byte(b, v, sizeof v); imm_num(b, (Uint32)m->flip); imm_num(b, (Uint32)m->fondo);
        }
    }
out:
#undef TROVA
    free(f); free(s); free(di);
}
/* never trusts the file. l: nl empty lists; gives 0 (and leaves them empty) when something is wrong. senza: a list whose pictures have no sheet below, or -1 */
KIT int imm_leggi(const Uint8 *d, size_t len, Immagini **l, SDL_Surface **fogli, int nl, int senza)
{
    size_t at = 4;
    Uint32 nf, ns, n, c;
    int ok = 0, w = fogli[0]->w, h = fogli[0]->h;
    Foto **f = NULL;
    SDL_Surface **s = NULL;
#define NUM(v) do { if (len - at < 4) goto out; memcpy(&(v), d + at, 4); at += 4; } while (0)
    if (len < 16 || memcmp(d, "IMG1", 4)) return 0;
    memcpy(&nf, d + 4, 4); memcpy(&ns, d + 8, 4); memcpy(&n, d + 12, 4); at = 16;
    if (n != (Uint32)nl || nf > 500 || ns > 500) return 0;
    f = calloc(nf + 1, sizeof *f); s = calloc(ns + 1, sizeof *s);
    if (!f || !s) goto out;
    for (Uint32 i = 0; i < nf; i++) {
        NUM(n);
        if (n < 33 || n > len - at || memcmp(d + at, "\x89PNG\r\n\x1a\n", 8)) goto out;
        const Uint8 *q = d + at + 16;           /* its size before anything is unpacked */
        if (q[0] || q[1] || q[4] || q[5] || (q[2] << 8 | q[3]) > IMMPX || (q[6] << 8 | q[7]) > IMMPX) goto out;
        SDL_RWops *o = SDL_RWFromConstMem(d + at, (int)n);
        SDL_Surface *b = o ? IMG_LoadPNG_RW(o) : NULL, *e = b ? SDL_ConvertSurfaceFormat(b, SDL_PIXELFORMAT_ARGB8888, 0) : NULL;
        if (o) SDL_RWclose(o);
        SDL_FreeSurface(b);
        if (!(f[i] = foto_nuova(e))) goto out;
        if ((f[i]->png = malloc(n))) { memcpy(f[i]->png, d + at, n); f[i]->len = n; }
        at += n;
    }
    for (Uint32 i = 0; i < ns; i++) {
        Uint32 di;
        NUM(di); NUM(n);
        if (di >= (Uint32)nl || !fogli[di] || n > len - at) goto out;
        size_t end = at + n;
        s[i] = imm_foglio(w, h);
        int p = 0, tot = w * h;
        while (p < tot) {
            if (end - at < 4) goto out;
            memcpy(&c, d + at, 4); at += 4;
            Uint32 run = c >> 2, kind = c & 3, v = 0;
            if (!run || run > (Uint32)(tot - p) || kind > 2) goto out;
            if (kind == 1) { if (end - at < 4) goto out; memcpy(&v, d + at, 4); at += 4; }
            if (kind == 2 && (end - at) / 4 < run) goto out;
            for (; run; run--, p++) {
                if (!kind) v = imm_fila(fogli[di], p / w)[p % w]; else if (kind == 2) { memcpy(&v, d + at, 4); at += 4; }

                if (imm_opaco) v |= 0xff000000;
                imm_fila(s[i], p / w)[p % w] = v;
            }
        }
        if (at != end) goto out;
    }
    for (int i = 0; i < nl; i++) {
        NUM(n);
        if (n > MAXIMM) goto out;
        for (Uint32 k = 0; k < n; k++) {
            Uint32 a, b, flip, fondo;
            float v[4];
            NUM(a); NUM(b);
            if (len - at < sizeof v) goto out;
            memcpy(v, d + at, sizeof v); at += sizeof v;
            NUM(flip); NUM(fondo);
            if (a >= nf || (i == senza ? b != 0xffffffffu : b >= ns)) goto out;
            if (!(v[0] > -5000 && v[0] < 5000 && v[1] > -5000 && v[1] < 5000 && v[2] >= .005 && v[2] <= 500 && v[3] > -10 && v[3] < 10)) goto out;
            f[a]->refs++; if (i != senza) s[b]->refcount++;
            l[i]->i[l[i]->n++] = (Immagine){f[a], v[0], v[1], v[2], v[3], flip != 0, fondo != 0 && !k, i == senza ? NULL : s[b]};
        }
    }
    ok = 1;
out:
#undef NUM
    for (Uint32 i = 0; f && i < nf; i++) foto_lascia(f[i]);
    for (Uint32 i = 0; s && i < ns; i++) SDL_FreeSurface(s[i]);
    free(f); free(s);
    if (!ok) for (int i = 0; i < nl; i++) imm_vuota(l[i]);
    return ok;
}
#endif
#endif
