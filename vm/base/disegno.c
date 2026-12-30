/* Disegno: the drawing app. */
#include "kit.h"
#include "premi.h"
#include "suoni.h"
#include "passi.h"

#define CX 112
#define CY 72
#define CW 584
#define CH 400
#define UNDO 12
#define PER 8

enum { PENNELLO, PASTELLO, ARCOBALENO, SPRAY, GOMMA, SECCHIELLO, LINEA, FORME, TIMBRI, CONTAGOCCE, NTOOL };
enum { B_HOME, B_ANNULLA, B_RIFAI, B_NUOVO, B_APRI, B_SALVA, B_INDIETRO, B_PRIMA, B_DOPO, NBTN };
enum { DRAW, PICK_SHAPE, PICK_STICKER, OPEN, NEW };
enum { K_BTN, K_TOOL, K_SIZE, K_COLOR, K_SHAPE, K_STICKER, K_WORK, K_PAGE, K_MIRROR, K_TAB, K_GUIDE, K_NONE };

typedef struct { SDL_Rect r; int kind, arg; } Item;

static const char *TOOL[NTOOL] = {"pennello", "pastello", "arcobaleno", "spray", "gomma", "secchiello", "linea", "forme", "timbri", "contagocce"};
static const char *TNAME[NTOOL] = {"Pennello", "Pastello", "Arcobaleno", "Spray", "Gomma", "Secchiello", "Linea", "Forme", "Timbri", "Contagocce"};
static const char *BTN[NBTN] = {"b_esci", "b_annulla", "b_rifai", "b_nuovo", "b_apri", "b_salva", "b_indietro", "b_prima", "b_dopo"};
static const char *BHINT[NBTN] = {"Chiudi Disegno", "Annulla", "Rifai", "Bianco o da colorare", "I tuoi disegni", "Salva adesso", "", "", ""};
static const char *SHAPE[5] = {"rett", "ovale", "triangolo", "stella", "cuore"};
#define NSTICK 15
static const char *STICK[NSTICK] = {"stella", "cuore", "faccina", "sole", "nuvola", "fiore", "albero", "gatto", "pesce", "farfalla", "razzo", "pianeta", "auto", "casa", "corona"};
#define NCOL 18
static const Uint32 COL[NCOL] = {0x1d1d2b, 0x7a7f92, 0xffffff, 0x8a5a2b, 0xe23c36, 0xff7a3d, 0xffc52b, 0xfff08a, 0x34b257, 0x9be05a,
    0x12b8a6, 0x6fd3ff, 0x2f6df4, 0x2c2f8f, 0x8b5cf0, 0xff8fd0, 0xd6337f, 0xf6c9a4};
static const double RAD[4] = {1.5, 4.5, 10, 21};
static const int SSIZE[4] = {40, 72, 112, 160};

/* pages to colour: their lines stay on top of every colour */
#define NPAGE 12
static const char *PAGE[NPAGE] = {"razzo", "dinosauro", "robot", "auto", "castello", "pirati", "drago", "sottomarino", "gatto", "farfalla", "mandala1", "mandala2"};
static const char *PNAME[NPAGE] = {"Razzo", "Dinosauro", "Robot", "Auto da corsa", "Castello", "Nave dei pirati", "Drago", "Sottomarino", "Gatto", "Farfalla", "Mandala tondo", "Mandala stella"};
#define MARK "EEEDIS01"
static Uint8 lines[CW * CH];                    /* 0 no line, 255 line */
static int colouring = -1;                      /* which page, -1 for a white sheet */
static int from = -1;                           /* the page a saved drawing has inside */
/* the mirror repeats everything around the middle: off, 2, 4 or 12 times */
static const char *MNAME[4] = {"Specchio", "Specchio a due", "Specchio a quattro", "Caleidoscopio"};
static int mirror;
static SDL_Surface *mirrors[4];

static SDL_Surface *paper, *under, *undo[UNDO + 1], *tools[NTOOL], *shapes[5][2], *btn[NBTN][2], *tile, *tile_h, *tile_on, *big, *big_h, *card, *card_f, *bg_plain, *ghost;
static SDL_Surface *thumbs[PER];
static SDL_Cursor *arrow;
static Uint8 mask[CW * CH], grain[128 * 128];
static int uat, ulow, uhigh;                    /* undo: current, oldest and newest snapshot numbers */
static int mode, tool, size = 1, shape = 3, filled = 1, sticker, page, hover = -1, down, moved;
static Uint32 color = 0x1d1d2b;
static double lx, ly, sx, sy, hue;
static SDL_Rect last;                           /* where the shape being drawn is now */
static SDL_Rect dirty;                          /* paper changed here, window not yet */
static int ghost_on, gx, gy;
/* the sticker placed last can still be made bigger and turned with the round handle at its corner */
static struct { double x, y, side, turn; int on, at; } live;
#define NLEVEL 4
static SDL_Surface *level[NLEVEL];              /* the chosen sticker in 320, 160, 80 and 40 pixels, colours already times alpha */
static Item items[64];
static int nitems, edited, saved = 1;
static Uint32 changed_at;
static char name[256];
/* learning a drawing step by step: the lines of the step are dots on the screen only, and pull the brush towards them */
static int guide = -1, gstep, learn;            /* which drawing, which step; the page "Passo passo" of Foglio nuovo */
static const char *made = "Disegno";            /* the first part of the file name */
static int pen(void) { return tool == PENNELLO || tool == PASTELLO || tool == ARCOBALENO; }

/* ---------------------------------------------------------------- paper */
static Uint32 *row(SDL_Surface *s, int y) { return (Uint32 *)((Uint8 *)s->pixels + y * s->pitch); }
static SDL_Rect clip(SDL_Rect r)
{
    int x0 = SDL_max(0, r.x), y0 = SDL_max(0, r.y), x1 = SDL_min(CW, r.x + r.w), y1 = SDL_min(CH, r.y + r.h);
    return (SDL_Rect){x0, y0, SDL_max(0, x1 - x0), SDL_max(0, y1 - y0)};
}
static void touch(SDL_Rect r)
{
    r = clip(r);
    if (r.w && r.h) { if (dirty.w) SDL_UnionRect(&dirty, &r, &dirty); else dirty = r; }
}
static SDL_Surface *sheet(void)
{
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, CW, CH, 32, SDL_PIXELFORMAT_XRGB8888);
    if (!s) { fprintf(stderr, "no memory\n"); exit(1); }
    SDL_FillRect(s, NULL, 0xffffffff);
    return s;
}
static void copy(SDL_Surface *from, SDL_Surface *to) { memcpy(to->pixels, from->pixels, (size_t)from->pitch * CH); }

static void remember(void)                      /* after every finished change */
{
    uat++;
    if (!undo[uat % (UNDO + 1)]) undo[uat % (UNDO + 1)] = sheet();
    copy(paper, undo[uat % (UNDO + 1)]);
    uhigh = uat;
    if (uat - ulow > UNDO) ulow = uat - UNDO;
    edited = 1; saved = 0; changed_at = SDL_GetTicks();
}
static void step(int d)
{
    if (down || uat + d < ulow || uat + d > uhigh) return;
    uat += d;
    copy(undo[uat % (UNDO + 1)], paper);
    saved = 0; edited = *name || uat > 0; changed_at = SDL_GetTicks();      /* an empty new sheet is not worth saving */
}
static void fresh_undo(void) { uat = ulow = uhigh = 0; if (!undo[0]) undo[0] = sheet(); copy(paper, undo[0]); }

/* returns 0 when it could not be saved */
static int save(void)
{
    if (saved || !edited) return 1;
    if (!*name) free_name(name, sizeof name, made, "png");
    Uint32 t = SDL_GetTicks();
    if (!(colouring < 0 ? save_png(paper, name) : save_work(paper, name, &colouring, sizeof colouring, MARK))) { changed_at = SDL_GetTicks() + 20000; return 0; }
    printf("saved in %u ms\n", SDL_GetTicks() - t);
    fflush(stdout);
    saved = 1; fatto("disegno");
    return 1;
}
#define FULL "Non riesco a salvare: forse il disco è pieno"

/* ---------------------------------------------------------------- drawing on the paper */
static Uint32 rainbow(double h)
{
    double x = fmod(h, 360) / 60, f = x - (int)x;
    int a = 225, z = 60, u = (int)(z + (a - z) * f), d = (int)(a - (a - z) * f);
    switch ((int)x) {
    case 0: return a << 16 | u << 8 | z;
    case 1: return d << 16 | a << 8 | z;
    case 2: return z << 16 | a << 8 | u;
    case 3: return z << 16 | d << 8 | a;
    case 4: return u << 16 | z << 8 | a;
    default: return a << 16 | z << 8 | d;
    }
}
static Uint32 ink(void) { return tool == GOMMA ? 0xffffff : tool == ARCOBALENO ? rainbow(hue) : color; }

static Uint32 under_lines(Uint32 c, int i) { return lines[i] ? mix(c, 0x1d1d2b, lines[i]) : 0xff000000 | c; }
/* the same point seen in the mirror, n = 0 is the point itself */
static int copies(void) { return mirror == 3 ? 12 : mirror == 2 ? 4 : mirror == 1 ? 2 : 1; }
static void reflect(int n, double *x, double *y, double *turn)
{
    double u = *x - CW / 2., v = *y - CH / 2., t = turn ? *turn : 0;
    if (n & 1) { u = -u; t = -t; }
    n >>= 1;
    if (mirror == 2 && n) { v = -v; t = -t; }
    if (mirror == 3 && n) { double c = cos(n * M_PI / 3), z = sin(n * M_PI / 3), a = u * c - v * z; v = u * z + v * c; u = a; t += n * M_PI / 3; }
    *x = CW / 2. + u; *y = CH / 2. + v;
    if (turn) *turn = t;
}

/* one short piece of a thick round line; the mask keeps a stroke even where it crosses itself */
static void piece1(double ax, double ay, double bx, double by, double r, Uint32 c, int rough)
{
    SDL_Rect q = clip((SDL_Rect){(int)floor(SDL_min(ax, bx) - r - 1), (int)floor(SDL_min(ay, by) - r - 1),
                                 (int)(fabs(ax - bx) + 2 * r + 4), (int)(fabs(ay - by) + 2 * r + 4)});
    float dx = (float)(bx - ax), dy = (float)(by - ay), l2 = dx * dx + dy * dy, il = l2 > 0 ? 1 / l2 : 0;
    float ro = (float)(r + .5), ri = (float)SDL_max(0.0, r - .5), ro2 = ro * ro, ri2 = r > .5 ? ri * ri : -1;
    for (int y = q.y; y < q.y + q.h; y++) {
        Uint8 *m = mask + y * CW;
        Uint32 *o = row(paper, y), *u = row(under, y);
        for (int x = q.x; x < q.x + q.w; x++) {
            float px = (float)(x + .5 - ax), py = (float)(y + .5 - ay), t = (px * dx + py * dy) * il;
            t = t < 0 ? 0 : t > 1 ? 1 : t;
            px -= t * dx; py -= t * dy;
            float d = px * px + py * py;
            if (d >= ro2) continue;
            int a = d <= ri2 ? 255 : (int)((ro - sqrtf(d)) * 255);
            if (a > 255) a = 255;
            if (rough) a = a * grain[(y & 127) << 7 | (x & 127)] >> 8;
            if (a > m[x]) { m[x] = (Uint8)a; o[x] = mix(u[x], under_lines(c, y * CW + x), a); }
        }
    }
    touch(q);
}
static void piece(double ax, double ay, double bx, double by, double r, Uint32 c, int rough)
{
    for (int n = 0; n < copies(); n++) {
        double a = ax, b = ay, u = bx, v = by;
        reflect(n, &a, &b, NULL); reflect(n, &u, &v, NULL);
        piece1(a, b, u, v, r, c, rough);
    }
}
static void line(double ax, double ay, double bx, double by, double r)
{
    double len = hypot(bx - ax, by - ay);
    int n = 1 + (int)(len / (tool == ARCOBALENO ? 3 : 14));
    for (int i = 0; i < n; i++) {
        if (tool == ARCOBALENO) hue += len / n * 1.2;
        piece(ax + (bx - ax) * i / n, ay + (by - ay) * i / n, ax + (bx - ax) * (i + 1) / n, ay + (by - ay) * (i + 1) / n, r, ink(), tool == PASTELLO);
    }
}
static double brush(void) { return tool == GOMMA ? RAD[size] * 1.4 + 2 : tool == PASTELLO ? RAD[size] + 2 : RAD[size]; }

static void spray(double x, double y)
{
    double R = 9 + RAD[size] * 2;
    for (int i = 0; i < 6 + size * 9; i++) {
        double a = rand() * (2 * M_PI / RAND_MAX), d = R * sqrt((double)rand() / RAND_MAX) , px = x + d * cos(a), py = y + d * sin(a);
        piece(px, py, px, py, .6 + size * .25, color, 0);
    }
}

/* the outline of a shape inside the box from (sx,sy) to (x,y) */
static int points(double x, double y, double (*p)[2])
{
    double x0 = SDL_min(sx, x), y0 = SDL_min(sy, y), w = fabs(x - sx), h = fabs(y - sy);
    int n = 0;
    if (shape == 0) { double q[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}}; memcpy(p, q, sizeof q); n = 4; }
    else if (shape == 1) for (; n < 72; n++) { p[n][0] = .5 + .5 * cos(n * M_PI / 36); p[n][1] = .5 + .5 * sin(n * M_PI / 36); }
    else if (shape == 2) { double q[3][2] = {{.5, 0}, {1, 1}, {0, 1}}; memcpy(p, q, sizeof q); n = 3; }
    else if (shape == 3) for (; n < 10; n++) {
        double r = n % 2 ? .21 : .5, a = n * M_PI / 5 - M_PI / 2;
        p[n][0] = .5 + r * cos(a) / .951; p[n][1] = (.5 + r * sin(a)) / .9045;
    }
    else for (; n < 60; n++) {
        double t = n * M_PI / 30, s = sin(t);
        p[n][0] = .5 + s * s * s / 2;
        p[n][1] = (11.93 - (13 * cos(t) - 5 * cos(2 * t) - 2 * cos(3 * t) - cos(4 * t))) / 28.93;
    }
    for (int i = 0; i < n; i++) { p[i][0] = x0 + p[i][0] * w; p[i][1] = y0 + p[i][1] * h; }
    return n;
}
static int upwards(const void *a, const void *b) { double d = *(const double *)a - *(const double *)b; return d > 0 ? 1 : d < 0 ? -1 : 0; }

static void restore(SDL_Rect r)
{
    r = clip(r);
    for (int y = r.y; y < r.y + r.h; y++) { memcpy(row(paper, y) + r.x, row(under, y) + r.x, r.w * 4); memset(mask + y * CW + r.x, 0, r.w); }
    touch(r);
}
/* draws the line or shape from the first point to (x,y), in place of the last try */
static void stretch(double x, double y)
{
    double p[80][2], r = tool == FORME && filled ? .7 : RAD[size];
    int n = 2;
    restore(last);
    if (tool == LINEA) { p[0][0] = sx; p[0][1] = sy; p[1][0] = x; p[1][1] = y; }
    else n = points(x, y, p);
    for (int i = 0; i < (tool == LINEA ? 1 : n); i++) line(p[i][0], p[i][1], p[(i + 1) % n][0], p[(i + 1) % n][1], r);
    if (tool == FORME && filled) for (int w = 0; w < copies(); w++) {
        double g[80][2];
        for (int i = 0; i < n; i++) { g[i][0] = p[i][0]; g[i][1] = p[i][1]; reflect(w, &g[i][0], &g[i][1], NULL); }
        for (int v = 0; v < CH; v++) {
            double c[16];
            int k = 0;
            for (int i = 0; i < n && k < 16; i++) {
                double *a = g[i], *b = g[(i + 1) % n], q = v + .5;
                if ((a[1] <= q) != (b[1] <= q)) c[k++] = a[0] + (q - a[1]) * (b[0] - a[0]) / (b[1] - a[1]);
            }
            qsort(c, k, sizeof *c, upwards);
            for (int i = 0; i + 1 < k; i += 2) for (int u = SDL_max(0, (int)ceil(c[i] - .5)); u + .5 <= c[i + 1] && u < CW; u++) { mask[v * CW + u] = 255; row(paper, v)[u] = under_lines(color, v * CW + u); }
        }
    }
    int m = (int)r + 3;
    last = (SDL_Rect){(int)SDL_min(sx, x) - m, (int)SDL_min(sy, y) - m, (int)fabs(x - sx) + 2 * m + 2, (int)fabs(y - sy) + 2 * m + 2};
    if (mirror) last = (SDL_Rect){0, 0, CW, CH};
    touch(last);
}

static int far(Uint32 a, Uint32 b)
{
    int r = (int)((a >> 16) & 255) - (int)((b >> 16) & 255), g = (int)((a >> 8) & 255) - (int)((b >> 8) & 255), l = (int)(a & 255) - (int)(b & 255);
    return SDL_max(abs(r), SDL_max(abs(g), abs(l)));
}
/* returns 1 when something changed */
static int fill1(int x, int y)
{
    static int stack[CW * CH];
    Uint32 old = row(paper, y)[x] & 0xffffff;
    int n = 0;
    if (old == color || lines[y * CW + x] > 100) return 0;      /* the lines of a page stay as they are */
    copy(paper, under);
    memset(mask, 0, sizeof mask);
    mask[y * CW + x] = 1; stack[n++] = y * CW + x;
    #define TRY(i) if (!mask[i] && lines[i] < 100 && far(row(under, (i) / CW)[(i) % CW], old) <= 40) { mask[i] = 1; stack[n++] = i; }
    while (n) {
        int i = stack[--n], u = i % CW, v = i / CW;
        row(paper, v)[u] = under_lines(color, i);
        if (u) TRY(i - 1)
        if (u < CW - 1) TRY(i + 1)
        if (v) TRY(i - CW)
        if (v < CH - 1) TRY(i + CW)
    }
    /* the soft edge of a line keeps its softness, with the new colour below it */
    static const int D[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for (int v = 0; v < CH; v++) for (int u = 0; u < CW; u++) {
        if (mask[v * CW + u] != 1) continue;
        for (int d = 0; d < 4; d++) {
            int a = u + D[d][0], b = v + D[d][1], c = a + D[d][0], e = b + D[d][1];
            if (a < 0 || b < 0 || a >= CW || b >= CH || mask[b * CW + a]) continue;
            Uint32 edge = row(under, b)[a], solid = c < 0 || e < 0 || c >= CW || e >= CH ? edge : row(under, e)[c];
            int all = far(solid, old), part = far(solid, edge);
            if (all < 24 || part >= all) continue;
            row(paper, b)[a] = mix(solid, color, part * 255 / all);
            mask[b * CW + a] = 2;
        }
    }
    touch((SDL_Rect){0, 0, CW, CH});
    return 1;
}

static int fill(int x, int y)
{
    int any = 0;
    for (int n = 0; n < copies(); n++) {
        double a = x + .5, b = y + .5;
        reflect(n, &a, &b, NULL);
        if (a >= 0 && b >= 0 && a < CW && b < CH) any |= fill1((int)a, (int)b);
    }
    return any;
}

/* draws the chosen sticker on the paper, centre (cx,cy), any size and turned by "turn" */
static void stamp1(double cx, double cy, double side, double turn)
{
    int l = 0;
    while (l + 1 < NLEVEL && level[l + 1]->w >= side) l++;
    SDL_Surface *s = level[l];
    double k = s->w / side, half = side * (fabs(cos(turn)) + fabs(sin(turn))) / 2 + 1;
    SDL_Rect q = clip((SDL_Rect){(int)floor(cx - half), (int)floor(cy - half), (int)(2 * half) + 2, (int)(2 * half) + 2});
    int du = (int)lround(cos(turn) * k * 65536), dv = (int)lround(-sin(turn) * k * 65536), n = s->w;
    for (int y = q.y; y < q.y + q.h; y++) {
        Uint32 *o = row(paper, y);
        double px = q.x + .5 - cx, py = y + .5 - cy;
        int u = (int)lround(((px * cos(turn) + py * sin(turn)) * k + n / 2. - .5) * 65536), v = (int)lround(((py * cos(turn) - px * sin(turn)) * k + n / 2. - .5) * 65536);
        for (int x = q.x; x < q.x + q.w; x++, u += du, v += dv) {
            int a = u >> 16, b = v >> 16;
            if (a < 0 || b < 0 || a >= n - 1 || b >= n - 1) continue;       /* the pictures have an empty border */
            unsigned f = (u >> 8) & 255, g = (v >> 8) & 255, w[4] = {(256 - f) * (256 - g) >> 8, f * (256 - g) >> 8, (256 - f) * g >> 8, f * g >> 8};
            Uint32 *t = row(s, b) + a, *t2 = row(s, b + 1) + a, c[4] = {t[0], t[1], t2[0], t2[1]}, rb = 0, ag = 0;
            if (!(c[0] | c[1] | c[2] | c[3])) continue;
            for (int i = 0; i < 4; i++) { rb += ((c[i] & 0xff00ff) * w[i] >> 8) & 0xff00ff; ag += ((c[i] >> 8 & 0xff00ff) * w[i] >> 8) & 0xff00ff; }
            unsigned rest = 256 - (ag >> 16) - (ag >> 23 & 1);
            rb += ((o[x] & 0xff00ff) * rest >> 8) & 0xff00ff; ag += ((o[x] >> 8 & 0xff) * rest >> 8) & 0xff;
            o[x] = 0xff000000 | (rb & 0xff0000) | (ag & 0xff) << 8 | (rb & 0xff);
        }
    }
}
static void stamp(double cx, double cy, double side, double turn)
{
    for (int n = copies() - 1; n >= 0; n--) {   /* the one under the pointer goes on top */
        double x = cx, y = cy, t = turn;
        reflect(n, &x, &y, &t);
        stamp1(x, y, side, t);
    }
}
static int is_live(void) { return live.on && tool == TIMBRI && mode == DRAW && (down || live.at == uat); }
static void corner(double i, double j, double *x, double *y)    /* i and j from -1 to 1 */
{
    double c = cos(live.turn), z = sin(live.turn), h = live.side / 2;
    *x = live.x + (i * c - j * z) * h; *y = live.y + (i * z + j * c) * h;
}
/* where the sticker is, with its frame and handle */
static SDL_Rect live_box(void)
{
    double h = live.side * .7072 + 18;
    if (mirror) return (SDL_Rect){0, 0, CW, CH};
    return (SDL_Rect){(int)(live.x - h), (int)(live.y - h), (int)(2 * h) + 2, (int)(2 * h) + 2};
}
static int on_handle(int mx, int my)
{
    double x, y;
    if (!is_live()) return 0;
    corner(1, 1, &x, &y);
    x = SDL_clamp(x, 10, CW - 10); y = SDL_clamp(y, 10, CH - 10);
    return hypot(mx - CX - x, my - CY - y) < 20;
}
static void draw_frame(void)
{
    double x, y;
    int n = SDL_max(2, (int)(live.side / 12));
    for (int e = 0; e < 4; e++) for (int i = 0; i < n; i++) {
        double t = 2. * i / n - 1;
        corner(e == 0 ? t : e == 1 ? 1 : e == 2 ? -t : -1, e == 0 ? -1 : e == 1 ? t : e == 2 ? 1 : -t, &x, &y);
        if (x > 1 && y > 1 && x < CW - 1 && y < CH - 1) { disc(scr, CX + x, CY + y, 2.4, 0xffffff); disc(scr, CX + x, CY + y, 1.6, PLUM); }
    }
    corner(1, 1, &x, &y);
    x = CX + SDL_clamp(x, 10, CW - 10); y = CY + SDL_clamp(y, 10, CH - 10);
    disc(scr, x, y, 11, NIGHT); disc(scr, x, y, 8.5, SUN);
}

static void make_ghost(void)
{
    char s[40];
    if (ghost) SDL_FreeSurface(ghost);
    snprintf(s, sizeof s, "s_%s", STICK[sticker]);
    SDL_Surface *b = pic(s);
    ghost = smaller(b, SSIZE[size], SSIZE[size]);
    for (int l = 0; l < NLEVEL; l++) {
        if (level[l]) SDL_FreeSurface(level[l]);
        level[l] = smaller(b, 320 >> l, 320 >> l);
        for (int y = 0; y < level[l]->h; y++) for (int x = 0; x < level[l]->w; x++) {
            Uint32 *c = row(level[l], y) + x, a = *c >> 24;
            *c = a << 24 | (*c >> 16 & 255) * a / 255 << 16 | (*c >> 8 & 255) * a / 255 << 8 | (*c & 255) * a / 255;
        }
    }
    SDL_FreeSurface(b);
}

/* ---------------------------------------------------------------- the page around the paper */
static void add(int kind, int arg, SDL_Rect r) { if (nitems < (int)SDL_arraysize(items)) items[nitems++] = (Item){r, kind, arg}; }
static int is_hover(void) { return hover == nitems; }

static void button(int id, int x, int y, int on)
{
    SDL_SetSurfaceAlphaMod(btn[id][0], on ? 255 : 90);
    put(btn[id][on && is_hover()], scr, x - 8, y - 8);
    add(on ? K_BTN : K_NONE, id, (SDL_Rect){x, y, btn[id][0]->w - 16, 44});
}
static void small_tile(int x, int y, int on) { put(on ? tile_on : is_hover() ? tile_h : tile, scr, x, y); }

static void name_in(const char *s, int x, int cy, int w, TTF_Font *one, TTF_Font *two)          /* a name in one line, or in two smaller ones */
{
    int tw, cut = 0;
    char a[256];
    TTF_SizeUTF8(one, s, &tw, NULL);
    if (tw <= w) { text(one, s, x, cy - TTF_FontHeight(one) / 2, WHITE, 0, w); return; }
    for (int i = 0; s[i] && i < 255; i++) if (s[i] == ' ') { snprintf(a, sizeof a, "%.*s", i, s); TTF_SizeUTF8(two, a, &tw, NULL); if (tw <= w) cut = i; }
    if (!cut) { text(two, s, x, cy - TTF_FontHeight(two) / 2, WHITE, 0, w); return; }
    snprintf(a, sizeof a, "%.*s", cut, s);
    text(two, a, x, cy - 16, WHITE, 0, w); text(two, s + cut + 1, x, cy, WHITE, 0, w);
}
static void title(void)
{
    char s[256];
    box(scr, (SDL_Rect){196, 2, 148, 60}, NIGHT);
    Item *h = hover >= 0 && hover < nitems ? &items[hover] : NULL;
    snprintf(s, sizeof s, "%s", h && h->kind == K_TOOL ? TNAME[h->arg] : h && h->kind == K_BTN && *BHINT[h->arg] ? BHINT[h->arg] : h && h->kind == K_MIRROR ? MNAME[mirror] : *name ? name : colouring >= 0 ? PNAME[colouring] : strcmp(made, "Disegno") ? made : "Foglio nuovo");
    if (guide >= 0 && (!h || (h->kind != K_TOOL && h->kind != K_BTN && h->kind != K_MIRROR))) {
        const char *w = GUIDE[guide].step[gstep][0], *from[4] = {w};    /* at most three short lines */
        int lines = 1, tw;
        for (const char *c = w; *c && lines < 4; c++) if (c[1] == ' ' || !c[1]) {
            snprintf(s, sizeof s, "%.*s", (int)(c + 1 - from[lines - 1]), from[lines - 1]);
            TTF_SizeUTF8(f15, s, &tw, NULL);
            if (tw > 142) { const char *b = c; while (b > from[lines - 1] && *b != ' ') b--; from[lines++] = b + 1; }
        }
        for (int i = 0; i < lines; i++) {
            snprintf(s, sizeof s, "%.*s", i + 1 < lines ? (int)(from[i + 1] - 1 - from[i]) : 99, from[i]);
            text(f15, s, 200, 23 - (lines - 1) * 8 + i * 16, WHITE, 0, 0);
        }
        return;
    }
    if ((!h || (h->kind != K_TOOL && h->kind != K_BTN && h->kind != K_MIRROR)) && strrchr(s, '.')) *strrchr(s, '.') = 0;
    name_in(s, 200, 32, 142, f16, f15);
}

static SDL_Rect show_paper(SDL_Rect r)          /* paper, floating sticker and message, only inside r */
{
    r = clip(r);
    SDL_Rect to = {CX + r.x, CY + r.y, r.w, r.h}, d = to;
    SDL_BlitSurface(paper, &r, scr, &d);
    SDL_SetClipRect(scr, &to);
    if (mirror) for (int k = 0; k < (mirror == 3 ? 6 : mirror); k++) {      /* where the mirrors are: only on the screen */
        double a = mirror == 3 ? k * M_PI / 6 + M_PI / 2 : (k + 1) * M_PI / 2, c = cos(a), z = sin(a);
        for (int t = -350; t <= 350; t += 10) {
            int x = CX + CW / 2 + (int)lround(c * t), y = CY + CH / 2 + (int)lround(z * t);
            if (SDL_PointInRect(&(SDL_Point){x, y}, &to)) box(scr, (SDL_Rect){x - 1, y - 1, 2, 2}, 0xa98fc4);
        }
    }
    if (guide >= 0) for (int i = 0; i < ngp; i++) if (!gdone[i] && (gfirst[i] || i % 5 == 0) && gp[i][0] > r.x - 4 && gp[i][0] < r.x + r.w + 4 && gp[i][1] > r.y - 4 && gp[i][1] < r.y + r.h + 4) disc(scr, CX + gp[i][0], CY + gp[i][1], 2.6, 0x2f8df4);
    if (ghost_on && ghost) put(ghost, scr, CX + gx - ghost->w / 2, CY + gy - ghost->h / 2);
    if (is_live()) draw_frame();
    SDL_SetClipRect(scr, NULL);
    return to;
}

static void thumb_page(void)
{
    char p[1024];
    for (int i = 0; i < PER; i++) {
        if (thumbs[i]) SDL_FreeSurface(thumbs[i]);
        thumbs[i] = NULL;
        if (page * PER + i >= nworks) continue;
        snprintf(p, sizeof p, "%s/%s", workdir, works[page * PER + i].name);
        SDL_Surface *s = IMG_Load(p), *c = s ? SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ARGB8888, 0) : NULL;
        if (c) thumbs[i] = smaller(c, 156, 108);
        SDL_FreeSurface(s); SDL_FreeSurface(c);
    }
}

static void draw_open(void)
{
    char s[256];
    put(bg_plain, scr, 0, 0);
    button(B_INDIETRO, 20, 10, 1);
    text(f28, "I tuoi disegni", 204, 14, WHITE, 0, 260);
    if (nworks > PER) {
        button(B_PRIMA, 600, 10, page > 0);
        button(B_DOPO, 736, 10, (page + 1) * PER < nworks);
        snprintf(s, sizeof s, "%d di %d", page + 1, (nworks + PER - 1) / PER);
        text(f18, s, 690, 21, WHITE, 1, 0);
    }
    if (!nworks) text(f20, "Qui troverai i disegni che salvi.", W / 2, 210, WHITE, 1, 0);
    for (int i = 0; i < PER && page * PER + i < nworks; i++) {
        int x = 24 + i % 4 * 192, y = 78 + i / 4 * 200;
        put(card, scr, x, y);
        if (is_hover()) put(card_f, scr, x - 8, y - 8);
        box(scr, (SDL_Rect){x + 8, y + 10, 160, 112}, CREAM);
        if (thumbs[i]) put(thumbs[i], scr, x + 88 - thumbs[i]->w / 2, y + 66 - thumbs[i]->h / 2);
        snprintf(s, sizeof s, "%s", works[page * PER + i].name);
        if (strrchr(s, '.')) *strrchr(s, '.') = 0;
        text(f18, s, x + 88, y + 136, DARK, 1, 152);
        add(K_WORK, page * PER + i, (SDL_Rect){x, y, 176, 180});
    }
}

static SDL_Surface *mini[NPAGE], *gmini[NGUIDE];
static void tab(int x, int w, const char *t, int k)
{
    int on = learn == k;
    if (!on && is_hover()) { disc(scr, x + 22, 32, 25, SUN); disc(scr, x + w - 22, 32, 25, SUN); box(scr, (SDL_Rect){x + 22, 7, w - 44, 50}, SUN); }
    Uint32 c = on ? SUN : PLUM;
    disc(scr, x + 22, 32, 21.5, c); disc(scr, x + w - 22, 32, 21.5, c); box(scr, (SDL_Rect){x + 22, 10, w - 44, 44}, c);
    text(f18, t, x + w / 2, 21, on ? DARK : WHITE, 1, 0);
    add(K_TAB, k, (SDL_Rect){x, 10, w, 44});
}
static void draw_learn(void)
{
    for (int i = 0; i < PER && page * PER + i < NGUIDE; i++) {
        int x = 24 + i % 4 * 192, y = 78 + i / 4 * 200, n = page * PER + i;
        if (!gmini[n]) {
            gmini[n] = SDL_CreateRGBSurfaceWithFormat(0, 156, 108, 32, SDL_PIXELFORMAT_ARGB8888);
            SDL_FillRect(gmini[n], NULL, 0xffffffff);
            for (int k = 0; k < NSTEP; k++) { g_load(GUIDE[n].step[k][1]); for (int j = 0; j < ngp; j += 2) disc(gmini[n], gp[j][0] * .267, 1 + gp[j][1] * .265, .8, 0x1d1d2b); }
        }
        put(card, scr, x, y);
        if (is_hover()) put(card_f, scr, x - 8, y - 8);
        box(scr, (SDL_Rect){x + 8, y + 10, 160, 112}, CREAM);
        put(gmini[n], scr, x + 10, y + 12);
        text(f18, GUIDE[n].name, x + 88, y + 136, DARK, 1, 160);
        add(K_GUIDE, n, (SDL_Rect){x, y, 176, 180});
    }
}
static void draw_new(void)
{
    put(bg_plain, scr, 0, 0);
    button(B_INDIETRO, 20, 10, 1);
    tab(200, 180, "Da colorare", 0); tab(390, 180, "Passo passo", 1);
    button(B_PRIMA, 600, 10, page > 0);
    button(B_DOPO, 736, 10, (page + 1) * PER < (learn ? NGUIDE : NPAGE + 1));
    char s[60];
    snprintf(s, sizeof s, "%d di %d", page + 1, learn ? (NGUIDE + PER - 1) / PER : NPAGE / PER + 1);
    text(f18, s, 690, 21, WHITE, 1, 0);
    if (learn) { draw_learn(); return; }
    for (int i = 0; i < PER && page * PER + i <= NPAGE; i++) {
        int x = 24 + i % 4 * 192, y = 78 + i / 4 * 200, n = page * PER + i - 1;
        put(card, scr, x, y);
        if (is_hover()) put(card_f, scr, x - 8, y - 8);
        box(scr, (SDL_Rect){x + 8, y + 10, 160, 112}, CREAM);
        if (n < 0) box(scr, (SDL_Rect){x + 10, y + 12, 156, 108}, 0xffffff);
        else {
            if (!mini[n]) { snprintf(s, sizeof s, "p_%s_s", PAGE[n]); mini[n] = pic(s); }
            put(mini[n], scr, x + 10, y + 12);
        }
        text(f18, n < 0 ? "Foglio bianco" : PNAME[n], x + 88, y + 136, DARK, 1, 160);
        add(K_PAGE, n, (SDL_Rect){x, y, 176, 180});
    }
}

static void draw(void)
{
    if (!(scr = SDL_GetWindowSurface(win))) return;
    nitems = 0;
    if (mode == NEW) { draw_new(); draw_toast(W / 2, 424); SDL_UpdateWindowSurface(win); return; }
    if (mode == OPEN) { draw_open(); draw_toast(W / 2, 424); SDL_UpdateWindowSurface(win); return; }
    SDL_FillRect(scr, NULL, rgb(scr, NIGHT));
    button(guide >= 0 ? B_INDIETRO : B_HOME, 20, 10, 1);
    button(B_ANNULLA, 348, 10, uat > ulow);
    button(B_RIFAI, 400, 10, uat < uhigh);
    if (guide >= 0) {
        char s[30];
        button(B_PRIMA, 456, 10, gstep > 0);
        snprintf(s, sizeof s, "Passo %d di %d", gstep + 1, NSTEP);
        text(f16, s, 561, 22, WHITE, 1, 0);
        button(B_DOPO, 622, 10, 1);
    } else { button(B_NUOVO, 452, 10, 1); button(B_APRI, 570, 10, 1); }
    button(B_SALVA, 672, 10, 1);
    for (int i = 0; i < NTOOL; i++) {
        int x = 8 + i % 2 * 50, y = CY + i / 2 * 50;
        small_tile(x, y, i == tool);
        put(tools[i], scr, x + 5, y + 5);
        add(K_TOOL, i, (SDL_Rect){x - 2, y - 2, 49, 49});
    }
    for (int i = 0; i < 4; i++) {
        int x = 8 + i % 2 * 50, y = 332 + i / 2 * 50;
        small_tile(x, y, i == size);
        disc(scr, x + 21.5, y + 21.5, 2.5 + i * 4, i == size ? NIGHT : 0xffffff);
        add(K_SIZE, i, (SDL_Rect){x - 2, y - 2, 49, 49});
    }
    disc(scr, 30, 454, 19, 0xffffff);           /* the colour in use */
    disc(scr, 30, 454, 16, color);
    small_tile(58, 432, mirror > 0);
    put(mirrors[mirror], scr, 63, 437);
    add(K_MIRROR, 0, (SDL_Rect){56, 430, 49, 49});
    for (int i = 0; i < NCOL; i++) {
        double x = 726 + i % 2 * 46, y = CY + 21 + i / 2 * 44.5;
        if (COL[i] == color) { disc(scr, x, y, 21, SUN); disc(scr, x, y, 18, NIGHT); }
        else if (is_hover()) disc(scr, x, y, 19, 0xffffff);
        disc(scr, x, y, COL[i] == color ? 15 : 16.5, COL[i]);
        add(K_COLOR, i, (SDL_Rect){(int)x - 22, (int)y - 22, 45, 44});
    }
    show_paper((SDL_Rect){0, 0, CW, CH});
    if (mode == PICK_SHAPE || mode == PICK_STICKER) {
        SDL_Rect p = {CX + 22, mode == PICK_SHAPE ? CY + 60 : CY + 5, 540, mode == PICK_SHAPE ? 272 : 390};
        box(scr, p, NIGHT);
        text(f20, mode == PICK_SHAPE ? "Scegli una forma" : "Scegli un timbro", p.x + 270, p.y + 12, WHITE, 1, 0);
        for (int i = 0; i < (mode == PICK_SHAPE ? 10 : NSTICK); i++) {
            int x = p.x + 18 + i % 5 * 102, y = p.y + 48 + i / 5 * (mode == PICK_SHAPE ? 106 : 112);
            put(is_hover() ? big_h : big, scr, x, y);
            if (mode == PICK_SHAPE) put(shapes[i % 5][i / 5], scr, x + 18, y + 18);
            else { static SDL_Surface *s[NSTICK]; char n[40]; if (!s[i]) { snprintf(n, sizeof n, "s_%s", STICK[i]); SDL_Surface *b = pic(n); s[i] = smaller(b, 84, 84); SDL_FreeSurface(b); } put(s[i], scr, x + 6, y + 6); }
            add(mode == PICK_SHAPE ? K_SHAPE : K_STICKER, i, (SDL_Rect){x, y, 96, 96});
        }
    }
    title();
    draw_toast(CX + CW / 2, 418);
    dirty = (SDL_Rect){0, 0, 0, 0};
    SDL_UpdateWindowSurface(win);
}

/* shows only the changed part of the paper: quick on a slow computer */
static void flush(void)
{
    if (mode != DRAW || !dirty.w) return;
    if (!(scr = SDL_GetWindowSurface(win))) return;
    SDL_Rect r = show_paper(dirty);
    if (toast_end) { draw_toast(CX + CW / 2, 418); r = (SDL_Rect){CX, CY, CW, CH}; }
    dirty = (SDL_Rect){0, 0, 0, 0};
    SDL_UpdateWindowSurfaceRects(win, &r, 1);
}

/* ---------------------------------------------------------------- pointer */
static SDL_Cursor *ring(double r)
{
    int n = (int)(2 * r) + 7, c = n / 2;
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, n, n, 32, SDL_PIXELFORMAT_ARGB8888);
    SDL_FillRect(s, NULL, 0);
    for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
        double d = hypot(x - c, y - c) - r;
        if (d > -.5 && d <= .7) row(s, y)[x] = 0xff000000;
        else if (d > .7 && d < 2) row(s, y)[x] = 0xffffffff;
        else if (x == c && y == c) row(s, y)[x] = 0xff808080;
    }
    SDL_Cursor *k = SDL_CreateColorCursor(s, c, c);
    SDL_FreeSurface(s);
    return k;
}
static void pointer(int on_paper)
{
    static SDL_Cursor *now;
    static double had = -1;
    static SDL_Cursor *mine;
    SDL_Cursor *want = arrow;
    if (on_paper == 1 && mode == DRAW) {
        double r = tool == TIMBRI ? 1.5 : tool == SECCHIELLO || tool == CONTAGOCCE || (tool == FORME && filled) ? 4 : tool == SPRAY ? 9 + RAD[size] * 2 : SDL_max(2.5, brush());
        if (r > 28) r = 28;
        if (r != had || !mine) { SDL_Cursor *k = ring(r); if (k) { SDL_SetCursor(k); if (mine) SDL_FreeCursor(mine); mine = now = k; had = r; } }
        if (mine) want = mine;
    }
    if (want && want != now) { SDL_SetCursor(want); now = want; }
}
static int on_paper(int x, int y) { return mode == DRAW && x >= CX && y >= CY && x < CX + CW && y < CY + CH; }
static int at(int x, int y)
{
    for (int i = nitems - 1; i >= 0; i--) if (SDL_PointInRect(&(SDL_Point){x, y}, &items[i].r)) return i;
    return -1;
}

static void move_ghost(int x, int y)
{
    double e = live.side * .7072 + 18;
    SDL_Rect l = {(int)(live.x - e), (int)(live.y - e), (int)(2 * e) + 2, (int)(2 * e) + 2};     /* no floating sticker over the one that can still be changed */
    int on = tool == TIMBRI && on_paper(x, y) && !(is_live() && SDL_PointInRect(&(SDL_Point){x - CX, y - CY}, &l));
    if (!ghost || (!on && !ghost_on)) return;
    int w = ghost->w, h = ghost->h;
    if (ghost_on) touch((SDL_Rect){gx - w / 2, gy - h / 2, w, h});
    ghost_on = on; gx = x - CX; gy = y - CY;
    if (on) touch((SDL_Rect){gx - w / 2, gy - h / 2, w, h});
}

static void pull(double *x, double *y);
static void tick_off(double ax, double ay, double bx, double by);
static void press_paper(int mx, int my)
{
    double x = mx - CX + .5, y = my - CY + .5;
    if (tool == CONTAGOCCE) { color = row(paper, my - CY)[mx - CX] & 0xffffff; tool = PENNELLO; draw(); return; }
    if (tool == SECCHIELLO) { if (fill(mx - CX, my - CY)) { remember(); draw(); } return; }
    if (tool == TIMBRI) {
        if (!ghost) return;
        ghost_on = 0;
        if (on_handle(mx, my)) moved = 0;
        else {                                  /* a click places it, pulling makes it bigger and turns it */
            if (is_live()) touch(live_box());
            copy(paper, under);
            live.x = x; live.y = y; live.side = SSIZE[size]; live.turn = 0; live.on = 1;
            stamp(x, y, live.side, 0);
            moved = 1;
        }
        down = 1; sx = x; sy = y;
        touch(live_box());
        return;
    }
    copy(paper, under);
    memset(mask, 0, sizeof mask);
    down = 1; moved = 0;
    if (tool != LINEA && tool != FORME && tool != SPRAY) { pull(&x, &y); tick_off(x, y, x, y); }
    lx = sx = x; ly = sy = y;
    last = (SDL_Rect){0, 0, 0, 0};
    if (tool == SPRAY) { spray(x, y); moved = 1; }
    else if (tool != LINEA && tool != FORME) { line(x, y, x, y, brush()); moved = 1; }
}
/* near a dotted line the brush follows it */
static void pull(double *x, double *y)
{
    double best = 17 * 17; int b = -1;
    if (guide < 0 || !pen() || mirror) return;
    for (int i = 0; i < ngp; i++) { double d = (gp[i][0] - *x) * (gp[i][0] - *x) + (gp[i][1] - *y) * (gp[i][1] - *y); if (d < best) { best = d; b = i; } }
    if (b >= 0) { *x = gp[b][0]; *y = gp[b][1]; }
}
static void tick_off(double ax, double ay, double bx, double by)
{
    if (guide < 0 || !pen()) return;
    double dx = bx - ax, dy = by - ay, l2 = dx * dx + dy * dy, r = 5 + RAD[size] / 2;
    for (int i = 0; i < ngp; i++) if (!gdone[i]) {
        double u = gp[i][0] - ax, v = gp[i][1] - ay, t = l2 > 0 ? SDL_clamp((u * dx + v * dy) / l2, 0, 1) : 0;
        if (hypot(u - t * dx, v - t * dy) < r) gdone[i] = 1;
    }
}
static void drag(int mx, int my)
{
    double x = mx - CX + .5, y = my - CY + .5;
    if (tool == TIMBRI) {
        double d = hypot(x - live.x, y - live.y);
        if (hypot(x - sx, y - sy) < 8 && (live.side == SSIZE[size] || !moved)) return;
        restore(live_box());
        live.side = SDL_clamp(d * sqrt(2), 24, 460);
        live.turn = d > 4 ? atan2(y - live.y, x - live.x) - M_PI / 4 : 0;
        double q = round(live.turn / (M_PI / 2)) * (M_PI / 2);
        if (fabs(live.turn - q) < .16) live.turn = q;                       /* easy to keep it straight */
        stamp(live.x, live.y, live.side, live.turn);
        touch(live_box());
        moved = 1;
        return;
    }
    if (tool == LINEA || tool == FORME) { if (moved || hypot(x - sx, y - sy) > 3) { stretch(x, y); moved = 1; } }
    else if (tool == SPRAY) spray(x, y);
    else { pull(&x, &y); line(lx, ly, x, y, brush()); tick_off(lx, ly, x, y); }
    lx = x; ly = y;
}
static void go_step(int k)
{
    if (k >= NSTEP) {
        guide = -1; tool = SECCHIELLO;
        if (color == 0x1d1d2b || color == 0xffffff) color = COL[4];
        say("L’hai disegnato tu! Adesso coloralo"); suono(SU_WIN);
        return;
    }
    gstep = k;
    g_load(GUIDE[guide].step[k][1]);
}
/* nearly the whole step is drawn: the small holes close by themselves, then the next step comes */
static void step_done(void)
{
    int n = 0;
    if (guide < 0 || !ngp || !pen()) return;
    for (int i = 0; i < ngp; i++) n += gdone[i];
    if (n < ngp * .9) return;
    for (int i = 1; i < ngp; i++) if (!gfirst[i] && !(gdone[i] && gdone[i - 1])) line(gp[i - 1][0], gp[i - 1][1], gp[i][0], gp[i][1], brush());
    if (gstep < NSTEP - 1) suono(SU_GOOD);
    go_step(gstep + 1);
}
static void release(void)
{
    if (!down) return;
    down = 0;
    if (moved && !mirror) step_done();
    if (moved) { remember(); live.at = uat; draw(); }
}

/* ---------------------------------------------------------------- actions */
static void take_lines(int n)                   /* the page n, or -1 for none */
{
    char f[60];
    colouring = n;
    memset(lines, 0, sizeof lines);
    if (n < 0) return;
    snprintf(f, sizeof f, "p_%s", PAGE[n]);
    SDL_Surface *p = pic(f);
    for (int y = 0; y < CH && y < p->h; y++) for (int x = 0; x < CW && x < p->w; x++) lines[y * CW + x] = (Uint8)SDL_clamp((255 - (int)(row(p, y)[x] >> 8 & 255)) * 255 / 226, 0, 255);
    SDL_FreeSurface(p);
}
static void blank(int n)
{
    take_lines(n);
    for (int i = 0; i < CW * CH; i++) row(paper, i / CW)[i % CW] = under_lines(0xffffff, i);
    mirror = 0;
    fresh_undo();
    *name = 0; edited = 0; saved = 1; live.on = 0;
    guide = -1; made = "Disegno";
}
/* a film, a maze, a house…: its own data stands at the end of the file and must not be lost */
static int other_app(const char *n)
{
    char p[1024], m[8];
    snprintf(p, sizeof p, "%s/%s", workdir, n);
    FILE *f = fopen(p, "rb");
    int ok = f && !fseek(f, -8, SEEK_END) && fread(m, 1, 8, f) == 8 && !memcmp(m, "EEE", 3) && memcmp(m, MARK, 8);
    if (f) fclose(f);
    return ok;
}
static void open_work(const char *n)
{
    char p[1024];
    snprintf(p, sizeof p, "%s/%s", workdir, n);
    SDL_Surface *s = IMG_Load(p), *c = s ? SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ARGB8888, 0) : NULL;
    if (!c) { SDL_FreeSurface(s); say("Non riesco ad aprire questo disegno"); return; }
    from = -1;
    if (c->w != CW || c->h != CH || !work_data(n, &from, sizeof from, MARK) || from < 0 || from >= NPAGE) from = -1;
    blank(from);
    const char *x = strrchr(n, '.');
    if (c->w == CW && c->h == CH && x && !strcasecmp(x, ".png") && !other_app(n)) snprintf(name, sizeof name, "%s", n);   /* ours: keep working on it */
    if (from < 0) SDL_FillRect(paper, NULL, 0xffffffff);
    SDL_Surface *k = smaller(c, CW, CH);                       /* another picture: its changes become a new drawing */
    if (k) put(k, paper, (CW - k->w) / 2, (CH - k->h) / 2);
    SDL_FreeSurface(k); SDL_FreeSurface(c); SDL_FreeSurface(s);
    fresh_undo();
    mode = DRAW; toast_end = 0;
}
static void set_tool(int t)
{
    tool = t;
    mode = t == FORME ? PICK_SHAPE : t == TIMBRI ? PICK_STICKER : DRAW;
    ghost_on = 0; live.on = 0;
}
/* returns 0 to leave the app */
static int press(int i)
{
    if (i < 0 || i >= nitems) { if (mode == PICK_SHAPE || mode == PICK_STICKER) mode = DRAW; return 1; }
    Item it = items[i];
    if ((mode == PICK_SHAPE || mode == PICK_STICKER) && it.kind != K_SHAPE && it.kind != K_STICKER) mode = DRAW;
    switch (it.kind) {
    case K_TOOL: set_tool(it.arg); break;
    case K_SIZE: size = it.arg; if (ghost) make_ghost(); break;
    case K_COLOR: color = COL[it.arg]; if (tool == GOMMA || tool == ARCOBALENO || tool == CONTAGOCCE) tool = PENNELLO; break;
    case K_SHAPE: shape = it.arg % 5; filled = it.arg / 5; mode = DRAW; break;
    case K_STICKER: sticker = it.arg; make_ghost(); mode = DRAW; say("Clicca per metterlo, trascina per ingrandirlo e girarlo"); break;
    case K_PAGE:
        if (*name) say("Il disegno di prima è salvato");
        blank(it.arg);
        mode = DRAW;
        if (it.arg >= 0) { tool = SECCHIELLO; if (color == 0x1d1d2b || color == 0xffffff) color = COL[4]; say("Clicca dentro le linee per colorare"); }
        else if (tool == SECCHIELLO) tool = PENNELLO;
        break;
    case K_TAB: learn = it.arg; page = 0; break;
    case K_GUIDE:
        if (*name) say("Il disegno di prima è salvato");
        blank(-1);
        guide = it.arg; made = GUIDE[guide].name; go_step(0);
        mode = DRAW; tool = PENNELLO; size = 1; color = COL[0];
        say("Ripassa i puntini blu tenendo premuto");
        break;
    case K_MIRROR: mirror = (mirror + 1) % 4; live.on = 0; if (mirror) say(MNAME[mirror]); break;
    case K_WORK: open_work(works[it.arg].name); break;
    case K_BTN: switch (it.arg) {
        case B_HOME: if (save()) return 0; say(FULL); break;
        case B_ANNULLA: step(-1); break;
        case B_RIFAI: step(1); break;
        case B_NUOVO: if (!save()) { say(FULL); break; } page = 0; mode = NEW; toast_end = 0; break;
        case B_APRI: if (!save()) { say(FULL); break; } load_works(is_picture); page = 0; mode = OPEN; toast_end = 0; thumb_page(); break;
        case B_SALVA: if (!edited && !*name) say("Prima disegna qualcosa!"); else say(save() ? "Salvato in I miei lavori" : FULL); break;
        case B_INDIETRO: if (mode != DRAW || guide < 0) mode = DRAW; else if (save()) { learn = 1; page = guide / PER; mode = NEW; toast_end = 0; } else say(FULL); break;
        case B_PRIMA: if (mode == DRAW) { go_step(gstep - 1); break; } page--; if (mode == OPEN) thumb_page(); break;
        case B_DOPO: if (mode == DRAW) { go_step(gstep + 1); break; } page++; if (mode == OPEN) thumb_page(); break;
    } break;
    }
    return 1;
}
static int key(SDL_KeyboardEvent *k)
{
    SDL_Keycode s = k->keysym.sym;
    if (kit_key(k)) return 1;
    int ctrl = k->keysym.mod & KMOD_CTRL, b = -1;
    if (s == SDLK_ESCAPE && !k->repeat && !down) {
        if (mode != DRAW) { mode = DRAW; return 1; }
        b = guide >= 0 ? B_INDIETRO : B_HOME;
    }
    if (mode != DRAW || down) return 1;
    if (ctrl && s == SDLK_z) b = k->keysym.mod & KMOD_SHIFT ? B_RIFAI : B_ANNULLA;
    if (ctrl && s == SDLK_y) b = B_RIFAI;
    if (ctrl && s == SDLK_s) b = B_SALVA;
    if (ctrl && s == SDLK_n && !k->repeat) b = B_NUOVO;
    if (ctrl && s == SDLK_o && !k->repeat) b = B_APRI;
    for (int i = 0; b >= 0 && i < nitems; i++) if (items[i].kind == K_BTN && items[i].arg == b) return press(i);
    return 1;
}

/* ---------------------------------------------------------------- the "?" */
static void help_tips(void)
{
    if (mode == NEW) {
        aiuto_say(learn ? "Scegli un disegno: ti faccio vedere come si fa, un passo alla volta. Più avanti ce ne sono di più difficili." : "Scegli un foglio bianco, oppure un disegno già pronto da colorare.");
        aiuto_item(K_TAB, -1, "Da colorare o Passo passo: qui cambi pagina.");
    } else if (mode == OPEN) {
        aiuto_say("Clicca un disegno per riaprirlo e continuarlo.");
    } else {
        if (guide >= 0) aiuto_area(CX, CY, CW, CH, "Segui i puntini blu tenendo premuto. Quando il passo è finito arriva il prossimo.");
        else aiuto_area(CX, CY, CW, CH, "Questo è il foglio: tieni premuto e muovi il mouse per disegnare.");
        aiuto_item(K_TOOL, -1, "Gli strumenti: pennelli, gomma, secchiello, linee, forme e adesivi. Passaci sopra e leggi il nome in alto.");
        aiuto_item(K_SIZE, -1, "Quanto è grosso il tratto.");
        if (guide < 0) aiuto_item(K_MIRROR, -1, "Lo specchio ripete quello che disegni: prova a fare una farfalla o un fiocco di neve.");
        aiuto_item(K_COLOR, -1, "I colori.");
        aiuto_item(K_BTN, B_ANNULLA, "Hai sbagliato? Annulla torna indietro. La freccia accanto rifà.");
        aiuto_item(K_BTN, B_NUOVO, "Nuovo: un foglio bianco, un disegno da colorare o uno da imparare passo passo.");
        aiuto_item(K_BTN, B_SALVA, "Salva mette il disegno in I miei lavori. Succede anche da solo quando esci.");
    }
}

int main(void)
{
    char s[40];
    kit_start("Disegno");
    aiuto_tell = help_tips;
    paper = sheet(); under = sheet();
    fresh_undo();
    for (int i = 0; i < NTOOL; i++) { snprintf(s, sizeof s, "t_%s", TOOL[i]); tools[i] = pic(s); }
    for (int i = 0; i < 10; i++) { snprintf(s, sizeof s, "t_f_%s_%d", SHAPE[i % 5], i / 5); shapes[i % 5][i / 5] = pic(s); }
    for (int i = 0; i < NBTN; i++) { btn[i][0] = pic(BTN[i]); snprintf(s, sizeof s, "%s_f", BTN[i]); btn[i][1] = pic(s); }
    for (int i = 0; i < 4; i++) { snprintf(s, sizeof s, "t_specchio_%d", i); mirrors[i] = pic(s); }
    tile = pic("tile"); tile_h = pic("tile_h"); tile_on = pic("tile_on"); big = pic("big"); big_h = pic("big_h");
    card = pic("card"); card_f = pic("card_f"); bg_plain = pic("bg_plain");
    for (int i = 0; i < 128 * 128; i++) { int v = 70 + rand() % 330; grain[i] = (Uint8)SDL_min(255, v); }     /* paper grain for the crayon */
    arrow = SDL_GetDefaultCursor();
    printf("disegno ready after %u ms\n", SDL_GetTicks());
    fflush(stdout);
    draw();
    for (;;) {
        SDL_Event ev;
        int again = 0, wait = down && tool == SPRAY ? 30 : 400;
        int got = SDL_WaitEventTimeout(&ev, wait);
        if (got) do switch (ev.type) {
            case SDL_QUIT: save(); return 0;
            case SDL_WINDOWEVENT: again = 1; break;
            case SDL_KEYDOWN: if (!key(&ev.key)) return 0; again = 1; break;
            case SDL_MOUSEMOTION:
                if (down) { drag(ev.motion.x, ev.motion.y); break; }
                pointer(on_paper(ev.motion.x, ev.motion.y) + on_handle(ev.motion.x, ev.motion.y));
                move_ghost(ev.motion.x, ev.motion.y);
                { int h = at(ev.motion.x, ev.motion.y); if (h != hover) { hover = h; again = 1; } }
                break;
            case SDL_MOUSEBUTTONDOWN:
                if (ev.button.button != SDL_BUTTON_LEFT || down) break;
                if (on_paper(ev.button.x, ev.button.y)) press_paper(ev.button.x, ev.button.y);
                else {
                    if (!press(at(ev.button.x, ev.button.y))) return 0;
                    draw();                     /* the buttons may have changed place */
                    hover = at(ev.button.x, ev.button.y);
                    pointer(on_paper(ev.button.x, ev.button.y));
                    again = 1;
                }
                break;
            case SDL_MOUSEBUTTONUP: if (ev.button.button == SDL_BUTTON_LEFT) release(); break;
        } while (SDL_PollEvent(&ev));
        if (!got && down && tool == SPRAY) spray(lx, ly);
        if (toast_end && SDL_TICKS_PASSED(SDL_GetTicks(), toast_end)) { toast_end = 0; again = 1; }
        if (!saved && !down && SDL_TICKS_PASSED(SDL_GetTicks(), changed_at + 5000)) { if (!save()) say(FULL); again = 1; }
        if (again && !down) draw(); else flush();
    }
}
