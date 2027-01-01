/* Geometria: four games where geometry is something one does. Tangram: fill a figure with seven pieces. Taglia: one straight cut that divides a
   figure as asked. Angoli: aim a cannon by degrees. Recinto: a fence for the sheep, with the right area and perimeter. */
#include "kit.h"
#include <stddef.h>
#include "suoni.h"
#include "premi.h"
#include "comune.h"

enum { MENU, DEMO, PLAY, GOOD, END };           /* DEMO: a hand shows how the game works; GOOD: the right answer stays on the screen */
enum { TANGRAM, CUT, ANGLES, FENCE, NGAME };
#define NLV 4
enum { K_BACK, K_GAME, K_LEVEL, K_START, K_GOON, K_DEMO, K_READY, K_SKIP, K_AGAIN, K_MENU, K_NEXT, K_TURN, K_FLIP, K_HELP, K_DONE };

typedef struct { SDL_Rect r; int kind, arg; } Item;
typedef struct { double x, y; } Pt;

static const char *GNAME[NGAME] = {"Tangram", "Taglia", "Angoli", "Recinto"}, *GSUB[NGAME] = {"componi la figura", "un taglio solo", "mira con i gradi", "area e perimetro"};
static const char *LNAME[NLV] = {"Facile", "Medio", "Difficile", "Esperto"};
static const int NT[NGAME] = {3, 8, 8, 6};      /* tasks in a round */
static const SDL_Color YELLOW = {255, 212, 92, 255};
#define PAPER ((SDL_Rect){24, 104, 500, 364})

static SDL_Surface *plain, *home[2], *back[2], *star[2], *sea, *mist, *grass;
static Item items[60];
static int nitems, hover = -1, mode;
static struct { char mark[8]; int game, level; Uint8 stars[NGAME][NLV], seen[NGAME]; struct { int on, level, task, slips, missed; } r[NGAME]; Uint8 skipped[NGAME]; } k = {.mark = "GEOMET3"};
#define R k.r[k.game]                           /* the round of each game, also one that was left: wrong answers, tasks given up. k.skipped: which ones, a bit each; added at the end, so shorter files open too */
static char question[200], info[240];
static Uint32 task_at, anim_at;                 /* when the buttons changed (a double click must not press the new ones); when a movement began */
static int moving;                              /* something moves: draw many times a second */
static int wrong;                               /* wrong answers in this task */
static int mx, my;                              /* the mouse */

/* ---------------------------------------------------------------- saving */
static void path(char *p, size_t n) { const char *h = getenv("HOME"); snprintf(p, n, "%s/.geometria", h ? h : "/tmp"); }
static void load(void)
{
    char p[700];
    static struct { char mark[8]; int game, level; Uint8 stars[4][3]; int done; struct { int on, level, task, slips, missed, clean, dirty; } r[4]; Uint8 stars4[4]; } old;     /* up to 0.4.1: Specchio, Angoli, Aree, Costruisci */
    static typeof(k) t;
    path(p, sizeof p);
    FILE *f = fopen(p, "rb");
    if (!f) return;
    size_t n = fread(&t, 1, sizeof t, f);
    if (n >= offsetof(typeof(k), skipped) && !memcmp(t.mark, k.mark, 8) && (unsigned)t.game < NGAME && (unsigned)t.level < NLV) {
        k = t;
        for (int g = 0; g < NGAME; g++) {
            if ((unsigned)k.r[g].level >= NLV || (unsigned)k.r[g].task >= (unsigned)NT[g] || (unsigned)k.r[g].slips > 9999 || (unsigned)k.r[g].missed > (unsigned)NT[g]) k.r[g].on = 0; else k.r[g].on = !!k.r[g].on;
            for (int l = 0; l < NLV; l++) k.stars[g][l] = SDL_min(3, k.stars[g][l]);
        }
    } else {
        rewind(f);
        n = fread(&old, 1, sizeof old, f);
        if (n >= offsetof(typeof(old), stars4) && !memcmp(old.mark, "GEOMET2", 8)) for (int l = 0; l < NLV; l++) {       /* the stars of Angoli stay; those of Aree and Costruisci go to Recinto */
            int a = l < 3 ? old.stars[1][l] : old.stars4[1], b = l < 3 ? old.stars[2][l] : old.stars4[2], c = l < 3 ? old.stars[3][l] : old.stars4[3];
            k.stars[ANGLES][l] = SDL_min(3, a); k.stars[FENCE][l] = SDL_min(3, SDL_max(b, c));
        }
    }
    fclose(f);
}
static void store(void)
{
    char p[700], t[720];
    path(p, sizeof p);
    snprintf(t, sizeof t, "%s.tmp", p);
    FILE *f = fopen(t, "wb");
    int ok = f && fwrite(&k, sizeof k, 1, f) == 1 && !fflush(f) && !fsync(fileno(f));
    if (f && fclose(f)) ok = 0;
    if (!ok || rename(t, p)) { fprintf(stderr, "saving %s failed\n", p); unlink(t); }
}

/* ---------------------------------------------------------------- shapes */
static Uint32 *row(SDL_Surface *s, int y) { return (Uint32 *)((Uint8 *)s->pixels + y * s->pitch); }
/* any figure, with smooth edges; a: how solid, 0 to 255 */
static void poly(const Pt *p, int n, Uint32 c, int a)
{
    double lo = H, hi = 0, xl = W, xh = 0;
    static float cov[W + 2];
    for (int i = 0; i < n; i++) { lo = SDL_min(lo, p[i].y); hi = SDL_max(hi, p[i].y); xl = SDL_min(xl, p[i].x); xh = SDL_max(xh, p[i].x); }
    int x0 = SDL_max(0, (int)floor(xl)), x1 = SDL_min(W - 1, (int)ceil(xh));
    if (x1 < x0) return;
    for (int y = SDL_max(0, (int)floor(lo)); y < H && y <= hi; y++) {
        memset(cov + x0, 0, (size_t)(x1 - x0 + 2) * sizeof *cov);
        for (int s = 0; s < 4; s++) {
            double v = y + (s + .5) / 4, cut[80];
            int m = 0;
            for (int i = 0, j = n - 1; i < n; j = i++) if ((p[i].y > v) != (p[j].y > v) && m < 80) {
                double x = p[i].x + (v - p[i].y) * (p[j].x - p[i].x) / (p[j].y - p[i].y);
                int q = m++;
                while (q && cut[q - 1] > x) { cut[q] = cut[q - 1]; q--; }
                cut[q] = x;
            }
            for (int i = 0; i + 1 < m; i += 2) {
                double l = SDL_max(cut[i], x0), r = SDL_min(cut[i + 1], x1 + 1);
                if (r <= l) continue;
                int a0 = (int)l, b0 = (int)r;
                if (a0 == b0) { cov[a0] += (float)(r - l); continue; }
                cov[a0] += (float)(a0 + 1 - l);
                for (int x = a0 + 1; x < b0; x++) cov[x] += 1;
                cov[b0] += (float)(r - b0);
            }
        }
        Uint32 *o = row(scr, y);
        for (int x = x0; x <= x1; x++) if (cov[x] > 0) { int q = (int)(cov[x] * a / 4); o[x] = q >= 255 ? 0xff000000 | c : mix(o[x], c, (unsigned)q); }
    }
}
static void line(double x0, double y0, double x1, double y1, double r, Uint32 c)
{
    double l = hypot(x1 - x0, y1 - y0);
    if (l > .01) {
        double u = (y1 - y0) / l * r, v = -(x1 - x0) / l * r;
        poly((Pt[4]){{x0 + u, y0 + v}, {x1 + u, y1 + v}, {x1 - u, y1 - v}, {x0 - u, y0 - v}}, 4, c, 255);
    }
    if (r > 1.2) { disc(scr, x0, y0, r - .5, c); disc(scr, x1, y1, r - .5, c); }
}
static void rbox(int x, int y, int w, int h, int r, Uint32 c) { aiuto_box(scr, x, y, w, h, SDL_min(r, SDL_min(w, h) / 2), 0, c); }
static void add(int kind, int arg, SDL_Rect r) { if (nitems < (int)SDL_arraysize(items)) items[nitems++] = (Item){r, kind, arg}; }
static int is_hover(void) { return hover == nitems; }
static void pill(int x, int y, int w, int h, const char *s, int kind, int arg, Uint32 bg_c, SDL_Color fg)
{
    TTF_Font *f = h > 42 ? f18 : f16;
    if (is_hover()) { rbox(x - 6, y - 6, w + 12, h + 12, h / 2 + 6, bg_c == SUN ? 0xffffff : SUN); rbox(x - 3, y - 3, w + 6, h + 6, h / 2 + 3, NIGHT); }
    rbox(x, y, w, h, h / 2, bg_c);
    text(f, s, x + w / 2, y + (h - TTF_FontHeight(f)) / 2, fg, 1, w - 12);
    add(kind, arg, (SDL_Rect){x, y, w, h});
}
static void para(TTF_Font *f, const char *s, int x, int y, int w, int lh, SDL_Color c) { aiuto_para(scr, f, s, x, y, w, lh, (Uint32)c.r << 16 | (Uint32)c.g << 8 | c.b, NULL); }
static void header(const char *s, int inside)
{
    put((inside ? back : home)[is_hover()], scr, 12, 2);
    add(K_BACK, 0, (SDL_Rect){20, 10, 118, 44});
    text(f28, s, 204, 14, WHITE, 0, 360);
}
static void arrow(double x, double y, int down)  /* the mouse pointer of the demos */
{
    static const Pt A[7] = {{0, 0}, {0, 27}, {6.5, 21}, {11, 31}, {16, 29}, {11.5, 19.5}, {20, 19}};
    Pt p[7];
    if (down) for (int i = 0; i < 24; i++) disc(scr, x + 17 * cos(i * M_PI / 12), y + 17 * sin(i * M_PI / 12), 2.2, SUN);
    for (int i = 0; i < 7; i++) p[i] = (Pt){x + A[i].x, y + A[i].y};
    for (int i = 0; i < 7; i++) line(p[i].x, p[i].y, p[(i + 1) % 7].x, p[(i + 1) % 7].y, 2.6, NIGHT);
    poly(p, 7, 0xffffff, 255);
}
static double ease(double t) { t = SDL_max(0, SDL_min(1, t)); return t * t * (3 - 2 * t); }
static double since(void) { return (SDL_GetTicks() - anim_at) / 1000.; }

/* ================================================================ Tangram */
#define NFIG 20
#define TS 36                                   /* pixels for one unit: the whole figure has an area of 16 units */
#define TPAPER 470                              /* its sheet is a bit narrower: the pieces need room beside it */
typedef struct { int k, f; double x, y; } Pose; /* eighths of a turn, turned over, the middle */
typedef struct { const char *name; int rot; Pose p[7]; } Fig;      /* rot: the finished figure is turned by one eighth */
static const Fig FIG[NFIG] = {
    {"un quadrato", 0, {{0, 0, 2, 0.666667}, {2, 0, 3.33333, 2}, {6, 0, 0.666667, 3.33333}, {4, 0, 2, 2.66667}, {6, 0, 0.333333, 1}, {6, 0, 1, 2}, {4, 0, 2.5, 3.5}}},
    {"una casa", 1, {{0, 0, 2, 0.666667}, {0, 0, 3, 3.66667}, {6, 0, 0.666667, 1.33333}, {4, 0, 4, 2.66667}, {6, 0, 0.333333, 3}, {6, 0, 3, 2}, {4, 0, 1.5, 2.5}}},
    {"un pesce", 0, {{2, 0, 3.33333, 2}, {2, 0, 5.33333, 2}, {6, 0, 1.66667, 2.33333}, {0, 0, 3, 0.333333}, {2, 0, 0.666667, 2}, {6, 0, 2, 1}, {4, 0, 2.5, 3.5}}},
    {"un gatto", 0, {{2, 0, 3.33333, 2}, {6, 0, 0.666667, 2}, {4, 0, 1.33333, 3.33333}, {0, 0, 2, 1.33333}, {6, 0, 2.33333, 3}, {6, 0, 3, 4}, {4, 0, 1.5, 4.5}}},
    {"una barca", 0, {{0, 0, 2, 2.66667}, {4, 0, 4, 3.33333}, {0, 0, 6.66667, 2.66667}, {2, 0, 5.66667, 3}, {4, 0, 4, 0.666667}, {6, 0, 5, 2}, {4, 1, 3.5, 1.5}}},
    {"un razzo", 0, {{2, 0, 3.33333, 3}, {4, 0, 2, 4.33333}, {6, 0, 4.66667, 4.33333}, {4, 0, 2, 5.66667}, {6, 0, 2.33333, 2}, {6, 0, 3, 1}, {4, 0, 3.5, 5.5}}},
    {"un albero", 0, {{2, 0, 3.33333, 3}, {4, 0, 3, 5.33333}, {6, 0, 4.66667, 2.33333}, {4, 0, 2, 1.66667}, {6, 0, 2.33333, 4}, {6, 0, 3, 1}, {4, 1, 1.5, 2.5}}},
    {"una campana", 0, {{2, 0, 3.33333, 2}, {4, 0, 2, 3.33333}, {6, 0, 4.66667, 3.33333}, {0, 0, 3, 0.333333}, {6, 0, 1.33333, 2}, {6, 0, 2, 1}, {6, 1, 4.5, 1.5}}},
    {"un vaso", 0, {{0, 0, 2, 0.666667}, {2, 0, 3.33333, 2}, {0, 0, 4.66667, 0.666667}, {4, 0, 3, 3.66667}, {6, 0, 1.33333, 2}, {6, 0, 2, 3}, {6, 0, 4.5, 2.5}}},
    {"una coppa", 0, {{0, 0, 2, 0.666667}, {4, 0, 2, 5.33333}, {6, 0, 0.666667, 1.33333}, {0, 0, 2, 3.33333}, {2, 0, 3.66667, 1}, {6, 0, 3, 2}, {4, 0, 1.5, 2.5}}},
    {"un aeroplano", 0, {{0, 0, 2, 3.66667}, {4, 0, 3, 5.33333}, {4, 0, 3.33333, 2.33333}, {0, 0, 5, 3.33333}, {6, 0, 3.33333, 1}, {6, 0, 4, 4}, {6, 0, 2.5, 1.5}}},
    {"una lampada", 0, {{4, 0, 2, 2.33333}, {4, 0, 6, 2.33333}, {0, 0, 4.66667, 1.66667}, {2, 0, 3.66667, 2}, {4, 0, 4, 3.66667}, {6, 0, 3, 1}, {4, 0, 4.5, 0.5}}},
    {"una clessidra", 0, {{0, 0, 2, 0.666667}, {4, 0, 2, 3.33333}, {6, 0, 3.66667, 2.33333}, {0, 0, 5, 0.333333}, {2, 0, 2.66667, 2}, {6, 0, 4, 1}, {4, 0, 4.5, 3.5}}},
    {"una bottiglia", 0, {{2, 0, 2.33333, 3}, {4, 0, 2, 5.33333}, {0, 0, 0.666667, 4.66667}, {4, 0, 1, 3.66667}, {6, 0, 1.33333, 2}, {6, 0, 2, 1}, {6, 1, 3.5, 4.5}}},
    {"una freccia", 0, {{0, 0, 4, 2.66667}, {2, 0, 1.33333, 4}, {6, 0, 2.66667, 3.33333}, {2, 0, 1.66667, 1}, {6, 0, 0.333333, 3}, {6, 0, 1, 2}, {4, 1, 5.5, 3.5}}},
    {"un triangolo", 0, {{2, 0, 3.33333, 2}, {4, 0, 2, 3.33333}, {6, 0, 4.66667, 3.33333}, {4, 0, 6, 2.66667}, {6, 0, 4.33333, 1}, {6, 0, 5, 2}, {4, 0, 6.5, 3.5}}},
    {"un cigno", 0, {{2, 0, 2.33333, 2}, {4, 0, 4, 4.33333}, {4, 0, 6.33333, 3.33333}, {0, 0, 1, 1.33333}, {6, 0, 1.33333, 3}, {6, 0, 2, 4}, {4, 1, 1.5, 0.5}}},
    {"un dinosauro", 0, {{4, 0, 6, 3.33333}, {6, 0, 3.66667, 3}, {2, 0, 2.33333, 0.666667}, {4, 0, 1, 0.666667}, {6, 0, 2.33333, 2}, {6, 0, 5, 2}, {6, 0, 2.5, 3.5}}},
    {"un rettangolo", 1, {{0, 0, 2, 2.66667}, {4, 0, 2, 1.33333}, {0, 0, 4.66667, 4.66667}, {2, 0, 3.66667, 5}, {4, 0, 4, 2.66667}, {6, 0, 3, 4}, {4, 0, 4.5, 3.5}}},
    {"un parallelogramma", 0, {{0, 0, 2, 0.666667}, {2, 0, 3.33333, 2}, {6, 0, 4.66667, 3.33333}, {4, 0, 6, 2.66667}, {6, 0, 4.33333, 1}, {6, 0, 5, 2}, {4, 0, 6.5, 3.5}}},
};
static const int KIND[7] = {0, 0, 1, 2, 2, 3, 4};           /* big, middle, small triangle, square, parallelogram */
static const int BN[5] = {3, 3, 3, 4, 4};
static const Pt BASE[5][4] = {{{0, 0}, {4, 0}, {2, 2}}, {{0, 0}, {2, 0}, {0, 2}}, {{0, 0}, {2, 0}, {1, 1}}, {{1, 0}, {2, 1}, {1, 2}, {0, 1}}, {{0, 0}, {2, 0}, {3, 1}, {1, 1}}};
static const Uint32 TINK[7] = {0xe5405a, 0x4db8ff, 0xffb21e, 0x5fd08a, 0xff7ac0, 0xb98cff, 0x2fb5ac};
static const char *PNAME[5] = {"triangolo grande", "triangolo medio", "triangolo piccolo", "quadrato", "parallelogramma"};
static struct { int fig, sel, drag, lines; double gx, gy, hx, hy; Pose p[7], tray[7]; int order[7], pre; unsigned used; } tg;   /* used: figures of this round */

static int corners(int piece, Pose o, Pt *out)  /* on the screen */
{
    int b = KIND[piece], n = BN[b];
    double cx = 0, cy = 0, c = cos(o.k * M_PI / 4), s = sin(o.k * M_PI / 4);
    for (int i = 0; i < n; i++) { cx += (o.f ? -1 : 1) * BASE[b][i].x / n; cy += BASE[b][i].y / n; }
    for (int i = 0; i < n; i++) { double u = (o.f ? -1 : 1) * BASE[b][i].x - cx, v = BASE[b][i].y - cy; out[i] = (Pt){o.x + (u * c - v * s) * TS, o.y + (u * s + v * c) * TS}; }
    return n;
}
static double fig_box(int fig, double *w, double *h, double *x0, double *y0)    /* where the figure turned by rot reaches, in units */
{
    double a = 1e9, b = 1e9, c = -1e9, d = -1e9;
    for (int i = 0; i < 7; i++) {
        Pose o = FIG[fig].p[i];
        double t = FIG[fig].rot * M_PI / 4, x = o.x * cos(t) - o.y * sin(t), y = o.x * sin(t) + o.y * cos(t);
        Pt q[4];
        o.k += FIG[fig].rot; o.x = x * TS; o.y = y * TS;
        int n = corners(i, o, q);
        for (int j = 0; j < n; j++) { a = SDL_min(a, q[j].x); c = SDL_max(c, q[j].x); b = SDL_min(b, q[j].y); d = SDL_max(d, q[j].y); }
    }
    *w = c - a; *h = d - b; *x0 = a; *y0 = b;
    return 0;
}
static Pose goal(int i)                         /* where a piece goes on the screen */
{
    Pose o = FIG[tg.fig].p[i];
    double t = FIG[tg.fig].rot * M_PI / 4, x = o.x * cos(t) - o.y * sin(t), y = o.x * sin(t) + o.y * cos(t);
    return (Pose){(o.k + FIG[tg.fig].rot) % 8, o.f, tg.gx + x * TS, tg.gy + y * TS};
}
static double apart(int a, Pose p, int b, Pose q)       /* the greatest distance between the corners of two equal pieces, whatever corner comes first */
{
    Pt u[4], v[4];
    double most = 0;
    if (KIND[a] != KIND[b]) return 1e9;
    int n = corners(a, p, u);
    corners(b, q, v);
    for (int i = 0; i < n; i++) { double d = 1e9; for (int j = 0; j < n; j++) d = SDL_min(d, hypot(u[i].x - v[j].x, u[i].y - v[j].y)); most = SDL_max(most, d); }
    return most;
}
static int on_paper(Pose p) { return p.x < 498; }
/* which quarters of the squares of the paper the pieces cover. Every piece lies on whole corners, or it does not count */
static int cover(int solution, Uint8 q[16][16][4], int *bx, int *by)
{
    double t = -FIG[tg.fig].rot * M_PI / 4;
    int lx = 99, ly = 99, bad = 0;
    static const double QX[4] = {.5, .8, .5, .2}, QY[4] = {.2, .5, .8, .5};
    static Uint8 all[40][40][4];
    memset(all, 0, sizeof all);
    memset(q, 0, 16 * 16 * 4);
    for (int i = 0; i < 7; i++) {
        Pt c[4];
        Pose o = solution ? goal(i) : tg.p[i];
        if (!on_paper(o)) return 0;
        int n = corners(i, o, c);
        for (int j = 0; j < n; j++) {
            double x = (c[j].x - tg.gx) / TS, y = (c[j].y - tg.gy) / TS, u = x * cos(t) - y * sin(t), v = x * sin(t) + y * cos(t);
            if (fabs(u - round(u)) > .06 || fabs(v - round(v)) > .06) return 0;
            c[j] = (Pt){round(u) + 16, round(v) + 16};
            if (c[j].x < 0 || c[j].y < 0 || c[j].x > 39 || c[j].y > 39) return 0;
        }
        for (int y = 0; y < 40; y++) for (int x = 0; x < 40; x++) for (int z = 0; z < 4; z++) {
            int in = 0;
            double X = x + QX[z], Y = y + QY[z] + .0007;
            for (int a = 0, b = n - 1; a < n; b = a++) if ((c[a].y > Y) != (c[b].y > Y) && X < (c[b].x - c[a].x) * (Y - c[a].y) / (c[b].y - c[a].y) + c[a].x) in = !in;
            if (in) { bad |= all[y][x][z]; all[y][x][z] = 1; lx = SDL_min(lx, x); ly = SDL_min(ly, y); }
        }
    }
    for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) for (int z = 0; z < 4; z++) q[y][x][z] = ly + y < 40 && lx + x < 40 ? all[ly + y][lx + x][z] : 0;
    *bx = lx; *by = ly;
    return !bad;
}
static int tangram_done(void)
{
    static Uint8 a[16][16][4], b[16][16][4];
    int ax, ay, bx, by;
    for (int i = 0; i < 7; i++) if (!on_paper(tg.p[i])) return 0;
    return cover(0, a, &ax, &ay) && cover(1, b, &bx, &by) && !memcmp(a, b, sizeof a) && (k.level == 3 || (ax == bx && ay == by));
}
static void snap(int i)                         /* to its place when it is near, or to the corners of the invisible squared paper */
{
    double best = 1e9, bx = 0, by = 0, t = FIG[tg.fig].rot * M_PI / 4;
    Pt c[4];
    if (k.level < 2) for (int j = 0; j < 7; j++) if (KIND[j] == KIND[i]) {
        Pose g = goal(j);
        int taken = 0;
        for (int o = 0; o < 7; o++) taken |= o != i && apart(o, tg.p[o], j, g) < 2;
        double d = hypot(tg.p[i].x - g.x, tg.p[i].y - g.y);
        if (!taken && d < 24 && apart(i, (Pose){tg.p[i].k, tg.p[i].f, g.x, g.y}, j, g) < 2) { tg.p[i].x = g.x; tg.p[i].y = g.y; return; }
    }
    corners(i, tg.p[i], c);
    int gx = (int)round(((c[0].x - tg.gx) * cos(-t) - (c[0].y - tg.gy) * sin(-t)) / TS), gy = (int)round(((c[0].x - tg.gx) * sin(-t) + (c[0].y - tg.gy) * cos(-t)) / TS);
    if ((tg.p[i].k + FIG[tg.fig].rot) % 2) return;          /* on the slant it can't lie on whole corners */
    for (int v = gy - 1; v <= gy + 1; v++) for (int u = gx - 1; u <= gx + 1; u++) {
        double x = tg.gx + (u * cos(t) - v * sin(t)) * TS, y = tg.gy + (u * sin(t) + v * cos(t)) * TS, d = hypot(x - c[0].x, y - c[0].y);
        if (d < best) { best = d; bx = x - c[0].x; by = y - c[0].y; }
    }
    if (best < 24) { tg.p[i].x += bx; tg.p[i].y += by; }
}
static void to_front(int i) { int n = 0, o[7]; for (int j = 0; j < 7; j++) if (tg.order[j] != i) o[n++] = tg.order[j]; o[n] = i; memcpy(tg.order, o, sizeof o); }
static void set_figure(int fig)
{
    static const int TX[7] = {579, 721, 541, 628, 636, 541, 735}, TY[7] = {164, 164, 270, 266, 342, 342, 322};
    double w, h, x, y;
    tg.fig = fig; tg.sel = -1; tg.drag = -1; tg.lines = 0;
    fig_box(fig, &w, &h, &x, &y);
    tg.gx = 259 - w / 2 - x; tg.gy = 286 - h / 2 - y;
    for (int i = 0; i < 7; i++) {
        tg.order[i] = i;
        int turn = k.level == 0 ? goal(i).k : (goal(i).k + 2 * (1 + rand() % 3)) % 8;       /* Facile: already turned the right way */
        tg.p[i] = (Pose){turn, k.level ? 0 : goal(i).f, TX[i], TY[i]};
        Pt c[4];                                /* the middle of the room it takes, not its own middle, lies there */
        double a = 1e9, b = 1e9, u = -1e9, v = -1e9;
        for (int j = 0, n = corners(i, tg.p[i], c); j < n; j++) { a = SDL_min(a, c[j].x); u = SDL_max(u, c[j].x); b = SDL_min(b, c[j].y); v = SDL_max(v, c[j].y); }
        tg.p[i].x += TX[i] - (a + u) / 2; tg.p[i].y += TY[i] - (b + v) / 2;
        tg.tray[i] = tg.p[i];
    }
}
static void new_tangram(void)
{
    int n = k.level == 0 ? 10 : NFIG, f = 0;
    if (!(((1u << n) - 1) & ~tg.used)) tg.used = 0;
    do f = rand() % n; while (tg.used >> f & 1 || f == tg.pre);
    tg.used |= 1u << f; tg.pre = f;
    set_figure(f);
    snprintf(question, sizeof question, k.level == 3 ? "Guarda il modello piccolo e costruisci %s con tutti e sette i pezzi." : "Riempi la sagoma con tutti e sette i pezzi: è %s.", FIG[f].name);
}
static void piece(int i, Pose o, Uint32 c, int edge)
{
    Pt p[4];
    int n = corners(i, o, p);
    poly(p, n, c, 255);
    for (int j = 0; j < n; j++) line(p[j].x, p[j].y, p[(j + 1) % n].x, p[(j + 1) % n].y, edge ? 2.4 : 1.1, edge ? NIGHT : 0xffffff);
}
static void draw_tangram(void)
{
    rbox(PAPER.x, PAPER.y, TPAPER, PAPER.h, 18, 0xffffff);
    if (k.level < 3 || mode == DEMO) {
        for (int i = 0; i < 7; i++) { Pt p[4]; int n = corners(i, goal(i), p); poly(p, n, 0xb9aacb, 255); for (int j = 0; j < n; j++) line(p[j].x, p[j].y, p[(j + 1) % n].x, p[(j + 1) % n].y, .8, 0xb9aacb); }
        if (k.level < 2 || mode == DEMO || tg.lines) for (int i = 0; i < 7; i++) { Pt p[4]; int n = corners(i, goal(i), p); for (int j = 0; j < n; j++) line(p[j].x, p[j].y, p[(j + 1) % n].x, p[(j + 1) % n].y, 1, 0xffffff); }
    } else {                                    /* the model, small, in the corner */
        double w, h, x, y, z = .42;
        rbox(PAPER.x + 8, PAPER.y + 8, 142, 128, 14, 0xf1e8fb);
        fig_box(tg.fig, &w, &h, &x, &y);
        for (int pass = 0; pass < 2; pass++) for (int i = 0; i < 7; i++) {
            Pt p[4];
            int n = corners(i, goal(i), p);
            for (int j = 0; j < n; j++) { p[j].x = PAPER.x + 79 + (p[j].x - tg.gx - x - w / 2) * z; p[j].y = PAPER.y + 72 + (p[j].y - tg.gy - y - h / 2) * z; }
            if (!pass) { poly(p, n, 0x7d4fa3, 255); for (int j = 0; j < n; j++) line(p[j].x, p[j].y, p[(j + 1) % n].x, p[(j + 1) % n].y, .7, 0x7d4fa3); }
            else if (tg.lines) for (int j = 0; j < n; j++) line(p[j].x, p[j].y, p[(j + 1) % n].x, p[(j + 1) % n].y, .8, 0xffffff);
        }
    }
    for (int j = 0; j < 7; j++) { int i = tg.order[j]; Pose o = tg.p[i]; if (mode == GOOD) { double t = since() * 3 - i * .15; o.y -= t > 0 && t < 1 ? 12 * sin(t * M_PI) : 0; } piece(i, o, TINK[i], mode != GOOD && i == tg.sel); }
}
static int piece_at(int x, int y)
{
    for (int j = 6; j >= 0; j--) {
        Pt c[4];
        int i = tg.order[j], n = corners(i, tg.p[i], c), in = 0;
        for (int a = 0, b = n - 1; a < n; b = a++) if ((c[a].y > y) != (c[b].y > y) && x < (c[b].x - c[a].x) * (y - c[a].y) / (c[b].y - c[a].y) + c[a].x) in = !in;
        if (in) return i;
    }
    return -1;
}
static void tangram_help(void)                  /* puts one piece in its place; Esperto: shows how the model is made */
{
    if (k.level == 3) { if (tg.lines) { say("Le linee sono già nel modello"); return; } tg.lines = 1; R.slips++; suono(SU_TAKE); return; }
    int slot[7], who[7];                        /* first what already lies well */
    for (int i = 0; i < 7; i++) slot[i] = who[i] = -1;
    for (int j = 0; j < 7; j++) for (int i = 0; i < 7; i++) if (slot[i] < 0 && who[j] < 0 && apart(i, tg.p[i], j, goal(j)) < 3) { slot[i] = j; who[j] = i; }
    for (int j = 0; j < 7; j++) if (who[j] < 0) for (int i = 0; i < 7; i++) if (slot[i] < 0 && KIND[i] == KIND[j]) {
        Pose g = goal(j);
        Pt c[4];
        int n = corners(j, g, c);
        double cx = 0, cy = 0;
        for (int a = 0; a < n; a++) { cx += c[a].x / n; cy += c[a].y / n; }
        tg.p[i] = g; to_front(i);             /* whatever lies in the way goes back to its place */
        for (int o = 0; o < 7; o++) if (o != i && slot[o] < 0 && on_paper(tg.p[o])) {
            int hit = 0;
            Pt d[4];
            int m = corners(o, tg.p[o], d);
            for (int a = 0; a < 12 && !hit; a++) for (int b = 0; b < 12 && !hit; b++) {
                double x = c[0].x + (c[1].x - c[0].x) * (a + .5) / 12 + (c[n - 1].x - c[0].x) * (b + .5) / 12, y = c[0].y + (c[1].y - c[0].y) * (a + .5) / 12 + (c[n - 1].y - c[0].y) * (b + .5) / 12;
                if (n == 3 && a + b > 10) continue;
                for (int u = 0, v = m - 1; u < m; v = u++) if ((d[u].y > y) != (d[v].y > y) && x < (d[v].x - d[u].x) * (y - d[u].y) / (d[v].y - d[u].y) + d[u].x) hit = !hit;
            }
            if (hit) { tg.p[o].x = tg.tray[o].x; tg.p[o].y = tg.tray[o].y; }
        }
        tg.sel = i; R.slips++; suono(SU_TAKE);
        return;
    }
}

/* ================================================================ Taglia */
#define NPT 48
enum { S_SQUARE, S_RECT, S_CIRCLE, S_TRI, S_HEART, S_HEX, S_STAR, S_RHOMB, S_PENTA, S_L, S_SCALENE, S_PARA, S_ARROW, S_BOAT, S_QUAD, S_HOUSE, S_EGG, NSHAPE };
static const char *SNAME[NSHAPE] = {"il quadrato", "il rettangolo", "il cerchio", "il triangolo", "il cuore", "l’esagono", "la stella", "il rombo", "il pentagono", "questa figura", "il triangolo", "il parallelogramma", "la freccia", "la barca", "il quadrilatero", "la casetta", "l’uovo"};
typedef struct { int shape, a, b, same, right; const char *what; } Parts;      /* a cut that makes two figures with a and b corners, equal ones, with only right angles */
static const Parts PARTS[] = {
    {S_SQUARE, 3, 3, 1, 0, "Taglia il quadrato in due triangoli."}, {S_RECT, 4, 4, 1, 1, "Taglia il rettangolo in due quadrati."}, {S_RECT, 3, 3, 1, 0, "Taglia il rettangolo in due triangoli."},
    {S_SQUARE, 3, 4, 0, 0, "Taglia il quadrato: un triangolo e un trapezio."}, {S_SQUARE, 3, 5, 0, 0, "Taglia il quadrato: un triangolo e un pentagono."}, {S_HEX, 4, 4, 1, 0, "Taglia l’esagono in due trapezi uguali."},
    {S_HEX, 3, 5, 0, 0, "Taglia l’esagono: un triangolo e un pentagono."}, {S_HEX, 5, 5, 1, 0, "Taglia l’esagono in due pentagoni uguali."}, {S_TRI, 3, 4, 0, 0, "Taglia il triangolo: un triangolo e un quadrilatero."}, {S_TRI, 3, 3, 1, 0, "Taglia il triangolo in due triangoli uguali."},
    {S_PENTA, 3, 4, 0, 0, "Taglia il pentagono: un triangolo e un quadrilatero."}, {S_PENTA, 4, 4, 1, 0, "Taglia il pentagono in due quadrilateri uguali."}, {S_RHOMB, 3, 3, 1, 0, "Taglia il rombo in due triangoli."}, {S_RHOMB, 3, 5, 0, 0, "Taglia il rombo: un triangolo e un pentagono."},
};
static struct { int shape, part, n, goal, down, done, pre; double x0, y0, x1, y1, share, spin; unsigned used; Pt p[NPT], a[NPT * 2], b[NPT * 2]; int na, nb; } ct;     /* goal: percent of one side, 0 when it asks for figures; done: the cut has been made */

static int shape_points(int s, Pt *p)
{
    static const Pt SQ[] = {{-.72, -.72}, {.72, -.72}, {.72, .72}, {-.72, .72}}, RE[] = {{-1.1, -.55}, {1.1, -.55}, {1.1, .55}, {-1.1, .55}}, TR[] = {{0, -.95}, {1.05, .75}, {-1.05, .75}}, RH[] = {{0, -.95}, {.7, 0}, {0, .95}, {-.7, 0}},
        LL[] = {{-.8, -.95}, {-.1, -.95}, {-.1, .25}, {.9, .25}, {.9, .9}, {-.8, .9}}, SC[] = {{-1, .7}, {1.1, .7}, {-.55, -.9}}, PA[] = {{-1.15, .55}, {-.45, -.6}, {1.15, -.6}, {.45, .55}},
        AR[] = {{-1.1, -.3}, {.1, -.3}, {.1, -.85}, {1.1, 0}, {.1, .85}, {.1, .3}, {-1.1, .3}}, BO[] = {{-1.1, .3}, {-.1, .3}, {-.1, -.95}, {.85, .1}, {.05, .1}, {.05, .3}, {1.1, .3}, {.7, .85}, {-.7, .85}},
        QU[] = {{-.9, -.5}, {.5, -.9}, {1.05, .5}, {-.5, .85}}, HO[] = {{-.75, -.15}, {0, -.9}, {.75, -.15}, {.75, .85}, {-.75, .85}};
#define COPY(a) do { memcpy(p, a, sizeof a); return (int)SDL_arraysize(a); } while (0)
    switch (s) {
    case S_SQUARE: COPY(SQ); case S_RECT: COPY(RE); case S_TRI: COPY(TR); case S_RHOMB: COPY(RH); case S_L: COPY(LL); case S_SCALENE: COPY(SC); case S_PARA: COPY(PA); case S_ARROW: COPY(AR); case S_BOAT: COPY(BO); case S_QUAD: COPY(QU); case S_HOUSE: COPY(HO);
    case S_HEX: case S_PENTA: { int n = s == S_HEX ? 6 : 5; for (int i = 0; i < n; i++) p[i] = (Pt){.95 * sin(i * 2 * M_PI / n), -.95 * cos(i * 2 * M_PI / n)}; return n; }
    case S_STAR: for (int i = 0; i < 10; i++) { double r = i % 2 ? .45 : 1.05; p[i] = (Pt){r * sin(i * M_PI / 5), .06 - r * cos(i * M_PI / 5)}; } return 10;
    }
    for (int i = 0; i < NPT; i++) {
        double t = i * 2 * M_PI / NPT;
        if (s == S_CIRCLE) p[i] = (Pt){.95 * cos(t), .95 * sin(t)};
        else if (s == S_EGG) p[i] = (Pt){.72 * cos(t) * (1 + .22 * sin(t)), .98 * sin(t)};
        else p[i] = (Pt){pow(sin(t), 3) * .98, -(13 * cos(t) - 5 * cos(2 * t) - 2 * cos(3 * t) - cos(4 * t)) / 16.5 - .1};
    }
    return NPT;
}
static double area_of(const Pt *p, int n) { double a = 0; for (int i = 0, j = n - 1; i < n; j = i++) a += p[j].x * p[i].y - p[i].x * p[j].y; return fabs(a / 2); }
static int half(const Pt *p, int n, double sign, Pt *out)       /* the part of the figure on one side of the cut */
{
    double dx = ct.x1 - ct.x0, dy = ct.y1 - ct.y0, l = hypot(dx, dy);
    int m = 0;
    for (int i = 0; i < n; i++) {
        Pt a = p[i], b = p[(i + 1) % n];
        double u = sign * ((a.x - ct.x0) * dy - (a.y - ct.y0) * dx) / l, v = sign * ((b.x - ct.x0) * dy - (b.y - ct.y0) * dx) / l;
        if (u >= 0) out[m++] = a;
        if ((u > 0 && v < 0) || (u < 0 && v > 0)) out[m++] = (Pt){a.x + (b.x - a.x) * u / (u - v), a.y + (b.y - a.y) * u / (u - v)};
    }
    return m;
}
static int real_corners(const Pt *p, int n, int *right)         /* without the double ones and those on a straight side; right: all of 90 degrees */
{
    Pt q[NPT * 2];
    int m = 0, c = 0;
    *right = 1;
    for (int i = 0; i < n; i++) if (!m || hypot(p[i].x - q[m - 1].x, p[i].y - q[m - 1].y) > 5) q[m++] = p[i];
    while (m > 1 && hypot(q[0].x - q[m - 1].x, q[0].y - q[m - 1].y) <= 5) m--;
    for (int i = 0; i < m; i++) {
        Pt a = q[(i + m - 1) % m], b = q[i], d = q[(i + 1) % m];
        double t = fabs(atan2((b.x - a.x) * (d.y - b.y) - (b.y - a.y) * (d.x - b.x), (b.x - a.x) * (d.x - b.x) + (b.y - a.y) * (d.y - b.y))) * 180 / M_PI;
        if (t > 4) { c++; if (fabs(t - 90) > 7) *right = 0; }
    }
    return c;
}
static void set_shape(int s, double spin)
{
    ct.shape = s; ct.n = shape_points(s, ct.p); ct.done = ct.down = 0; ct.spin = spin;
    for (int i = 0; i < ct.n; i++) { double x = ct.p[i].x * 148, y = ct.p[i].y * 148; ct.p[i] = (Pt){274 + x * cos(spin) - y * sin(spin), 286 + x * sin(spin) + y * cos(spin)}; }
}
static void new_cut(void)
{
    static const int EASY[] = {S_SQUARE, S_RECT, S_CIRCLE, S_TRI, S_HEART, S_HEX, S_STAR, S_RHOMB, S_HOUSE, S_EGG}, HARD[] = {S_L, S_SCALENE, S_PARA, S_ARROW, S_BOAT, S_QUAD, S_HOUSE, S_EGG, S_PENTA, S_HEART};
    static const struct { int pc; const char *say; } SHARE[] = {{25, "un quarto"}, {33, "un terzo"}, {20, "un quinto"}, {40, "il 40%"}, {30, "il 30%"}, {10, "un decimo"}, {25, "il 25%"}};
    int n = k.level == 1 ? (int)SDL_arraysize(PARTS) : 10, i;
    if (!(((1u << n) - 1) & ~ct.used)) ct.used = 0;
    do i = rand() % n; while (ct.used >> i & 1);
    ct.used |= 1u << i;
    ct.part = -1; ct.goal = 50;
    if (k.level == 0) { set_shape(EASY[i], 0); snprintf(question, sizeof question, "Taglia %s in due parti uguali.", SNAME[ct.shape]); }
    else if (k.level == 1) { ct.part = i; ct.goal = 0; set_shape(PARTS[i].shape, 0); snprintf(question, sizeof question, "%s", PARTS[i].what); }
    else {
        set_shape(HARD[i], (k.level == 3 ? rand() % 8 * M_PI / 4 : (rand() % 5 - 2) * M_PI / 12));
        if (k.level == 2) snprintf(question, sizeof question, "Taglia %s in due parti grandi uguali, anche se hanno forma diversa.", SNAME[ct.shape]);
        else { int s; do s = rand() % 7; while (s == ct.pre); ct.pre = s; ct.goal = SHARE[s].pc; snprintf(question, sizeof question, "Con un taglio, stacca %s di tutta la figura.", SHARE[s].say); }
    }
}
static int tolerance(void) { return k.level == 0 ? 5 : k.level == 2 ? 5 : 4; }
static void magnet(void)                        /* a cut that passes near a corner goes through it, near two through both */
{
    if (k.level > 1) return;
    double dx = ct.x1 - ct.x0, dy = ct.y1 - ct.y0, l = hypot(dx, dy), far = 0;
    int c[NPT], n = 0, a = 0, b = 0;
    if (l < 20 || ct.n > 12) return;
    for (int i = 0; i < ct.n; i++) if (fabs(((ct.p[i].x - ct.x0) * dy - (ct.p[i].y - ct.y0) * dx) / l) < 11) c[n++] = i;
    for (int i = 0; i < n; i++) for (int j = i + 1; j < n; j++) { double d = hypot(ct.p[c[i]].x - ct.p[c[j]].x, ct.p[c[i]].y - ct.p[c[j]].y); if (d > far) { far = d; a = c[i]; b = c[j]; } }
    if (n > 1) { Pt u = ct.p[a], v = ct.p[b]; if ((v.x - u.x) * dx + (v.y - u.y) * dy < 0) { Pt t = u; u = v; v = t; } ct.x0 = u.x; ct.y0 = u.y; ct.x1 = v.x; ct.y1 = v.y; }
    else if (n) { double d = ((ct.p[c[0]].x - ct.x0) * dy - (ct.p[c[0]].y - ct.y0) * dx) / l, u = dy / l * d, v = -dx / l * d; ct.x0 += u; ct.x1 += u; ct.y0 += v; ct.y1 += v; }
}
static void divide(void)
{
    ct.na = half(ct.p, ct.n, 1, ct.a); ct.nb = half(ct.p, ct.n, -1, ct.b);
    ct.share = area_of(ct.a, ct.na) / area_of(ct.p, ct.n);
}
static void draw_cut(void)
{
    char s[20];
    rbox(PAPER.x, PAPER.y, PAPER.w, PAPER.h, 18, 0xffffff);
    if (!ct.done) {
        poly(ct.p, ct.n, 0x4db8ff, 255);
        for (int i = 0; i < ct.n; i++) line(ct.p[i].x, ct.p[i].y, ct.p[(i + 1) % ct.n].x, ct.p[(i + 1) % ct.n].y, 1.8, 0x1d6fae);
        if (ct.n < 12) for (int i = 0; i < ct.n; i++) disc(scr, ct.p[i].x, ct.p[i].y, 5, 0x1d6fae);
    } else {
        double l = hypot(ct.x1 - ct.x0, ct.y1 - ct.y0), m = 13 * ease(since() * 4), u = (ct.y1 - ct.y0) / l * m, v = -(ct.x1 - ct.x0) / l * m;
        for (int q = 0; q < 2; q++) {
            Pt p[NPT * 2] = {{0, 0}};
            int n = q ? ct.nb : ct.na;
            double cx = 0, cy = 0, a = 0;
            for (int i = 0; i < n; i++) p[i] = (Pt){(q ? ct.b : ct.a)[i].x + (q ? -u : u), (q ? ct.b : ct.a)[i].y + (q ? -v : v)};
            poly(p, n, q ? 0xffb21e : 0x4db8ff, 255);
            for (int i = 0, j = n - 1; i < n; j = i++) { double w = p[j].x * p[i].y - p[i].x * p[j].y; a += w; cx += (p[j].x + p[i].x) * w; cy += (p[j].y + p[i].y) * w; line(p[j].x, p[j].y, p[i].x, p[i].y, 1.8, q ? 0xb8720a : 0x1d6fae); }
            if (fabs(a) < 1) continue;
            snprintf(s, sizeof s, "%d%%", q ? 100 - (int)round(ct.share * 100) : (int)round(ct.share * 100));
            if (ct.goal && (q ? 1 - ct.share : ct.share) > .08) text(f20, s, (int)(cx / a / 3), (int)(cy / a / 3) - 12, DARK, 1, 0);
        }
    }
    if (ct.down || (!ct.done && hypot(ct.x1 - ct.x0, ct.y1 - ct.y0) > 1)) {       /* the line, going on lightly on both sides */
        double l = hypot(ct.x1 - ct.x0, ct.y1 - ct.y0);
        if (l > 6) for (double t = -500; t < 500; t += 12) {
            double x = ct.x0 + (ct.x1 - ct.x0) * t / l, y = ct.y0 + (ct.y1 - ct.y0) * t / l;
            if (x > PAPER.x + 8 && x < PAPER.x + PAPER.w - 8 && y > PAPER.y + 8 && y < PAPER.y + PAPER.h - 8) disc(scr, x, y, t >= 0 && t <= l ? 2.8 : 1.6, 0xe5405a);
        }
        disc(scr, ct.x0, ct.y0, 6, 0xe5405a);
    }
}

/* ================================================================ Angoli */
#define CX 274
#define CY 436
#define FAR 226
static struct { int goal, ships[4], nship, aim10, phase, shot, hit, fog, marks; double aim; } an;       /* phase: 0 aiming, 1 the ball flies, 2 it has fallen; shot: where; hit: which ship, -1 none */

static void new_angle(void)
{
    int old = an.goal;
    an.phase = 0; an.nship = 0; an.fog = k.level > 1; an.hit = -1; an.aim = 90; an.marks = k.level == 0 ? 2 : k.level == 1;
    do an.goal = k.level == 0 ? 30 * (1 + rand() % 5) : k.level == 1 ? 10 * (2 + rand() % 15) : 5 * (3 + rand() % 31); while (an.goal == old);
    int g = an.goal;
    if (k.level < 2) {                          /* three or four ships, only one is right */
        int n = 3 + rand() % 2;
        an.ships[an.nship++] = g;
        for (int t = 0; an.nship < n && t < 200; t++) {
            int c = k.level == 0 ? 30 * (1 + rand() % 5) : 10 * (2 + rand() % 15), ok = 1;
            for (int i = 0; i < an.nship; i++) ok &= abs(an.ships[i] - c) >= 30;
            if (ok) an.ships[an.nship++] = c;
        }
        snprintf(question, sizeof question, "Colpisci la nave dei pirati che sta a %d gradi.", g);
        return;
    }
    an.ships[an.nship++] = g;
    if (k.level == 2) { snprintf(question, sizeof question, "C’è nebbia! Il radar dice: nave a %d gradi.", g); return; }
    switch (rand() % 5) {
    case 0: snprintf(question, sizeof question, "Contando da sinistra, la nave è a %d gradi. E da destra?", 180 - g); break;
    case 1: if (g == 90) g = an.goal = an.ships[0] = 65; snprintf(question, sizeof question, g > 90 ? "La nave è %d gradi più in là dell’angolo retto." : "Alla nave mancano %d gradi per arrivare all’angolo retto.", abs(g - 90)); break;
    case 2: { int a = 5 * (3 + rand() % ((180 - g) / 5 - 5 > 0 ? (180 - g) / 5 - 5 : 1)); if (g > 145) { g = an.goal = an.ships[0] = 70; a = 45; } snprintf(question, sizeof question, "Due angoli di un triangolo sono di %d e %d gradi. Mira con il terzo.", a, 180 - g - a); break; }
    case 3: if (g > 85) g = an.goal = an.ships[0] = 5 * (3 + rand() % 14); snprintf(question, sizeof question, "La nave è alla metà di un angolo di %d gradi.", 2 * g); break;
    default: g = an.goal = an.ships[0] = 10 * (3 + rand() % 12); snprintf(question, sizeof question, "La nave è alla somma di %d e %d gradi.", g / 2 - 5 + g % 20 / 2, g - (g / 2 - 5 + g % 20 / 2)); break;
    }
}
static Pt at_angle(double a, double r) { a *= M_PI / 180; return (Pt){CX + r * cos(a), CY - r * sin(a)}; }
static void ship(double x, double y, double z, double sink)
{
    int top = (int)(sink * 34 * z);
    y += top;
    line(x, y + 4 * z, x, y - 25 * z, 1.7 * z, 0x5a3520);
    poly((Pt[4]){{x - 15 * z, y - 22 * z}, {x + 15 * z, y - 22 * z}, {x + 12 * z, y - 3 * z}, {x - 12 * z, y - 3 * z}}, 4, 0xffffff, 255);
    poly((Pt[4]){{x - 14.4 * z, y - 18 * z}, {x + 14.4 * z, y - 18 * z}, {x + 13.6 * z, y - 13 * z}, {x - 13.6 * z, y - 13 * z}}, 4, 0xe5405a, 255);
    poly((Pt[4]){{x - 13 * z, y - 9 * z}, {x + 13 * z, y - 9 * z}, {x + 12.2 * z, y - 5 * z}, {x - 12.2 * z, y - 5 * z}}, 4, 0xe5405a, 255);
    poly((Pt[3]){{x, y - 33 * z}, {x + 11 * z, y - 29 * z}, {x, y - 25 * z}}, 3, NIGHT, 255);
    poly((Pt[5]){{x - 22 * z, y - 1 * z}, {x + 24 * z, y - 1 * z}, {x + 17 * z, y + 12 * z}, {x - 15 * z, y + 12 * z}, {x - 20 * z, y + 5 * z}}, 5, 0x8a5230, 255);
    line(x - 21 * z, y, x + 23 * z, y, 1.6 * z, 0xc98a4f);
    for (int i = -1; i < 2; i++) disc(scr, x + i * 9 * z, y + 5 * z, 2 * z, NIGHT);
}
static void arc(double a0, double a1, double r, double w, Uint32 c) { for (double a = a0; a <= a1; a += 60 / r) { Pt p = at_angle(a, r); disc(scr, p.x, p.y, w, c); } }
static void draw_marks(int all)                 /* the protractor */
{
    char s[20];
    arc(0, 180, 130, 1.2, 0xffffff);
    for (int a = 0; a <= 180; a += all ? 10 : 90) {
        int big = a % 30 == 0;
        Pt p = at_angle(a, 130), q = at_angle(a, big ? 142 : 136), t = at_angle(a, 160);
        line(p.x, p.y, q.x, q.y, big ? 1.8 : 1, 0xffffff);
        snprintf(s, sizeof s, "%d°", a);
        if (big) text(f16, s, (int)t.x + 2, (int)t.y - 10 - (a % 180 == 0 ? 6 : 0), WHITE, 1, 0);
    }
}
static const char *kind_of(int a) { return a < 90 ? "acuto" : a == 90 ? "retto" : a < 180 ? "ottuso" : "piatto"; }
static void draw_angles(void)
{
    char s[40];
    double t = since(), fly = SDL_min(1, t / .5);
    put(an.fog && mode != GOOD && mode != DEMO ? mist : sea, scr, PAPER.x, PAPER.y);
    if (mode == GOOD) {
        Pt p = at_angle(0, 210), q = at_angle(an.goal, 190);
        line(CX, CY, p.x, p.y, 2, SUN); line(CX, CY, q.x, q.y, 2, SUN);
        arc(0, an.goal, 90, 3, SUN);
        q = at_angle(an.goal / 2., 122);
        snprintf(s, sizeof s, "%d°", an.goal);
        rbox((int)q.x - 34, (int)q.y - 17, 68, 34, 17, SUN); text(f20, s, (int)q.x, (int)q.y - 12, DARK, 1, 0);
    } else if (an.marks) draw_marks(an.marks > 1);
    for (int i = 0; i < an.nship; i++) {
        Pt p = at_angle(an.ships[i], FAR - 14);
        int hit = an.phase == 2 && an.hit == i && an.ships[i] == an.goal;
        if (an.fog && !hit && mode != DEMO) continue;
        if (hit) { double u = SDL_min(1, t / 1.2); for (int j = 0; j < 9 && u < .8; j++) disc(scr, p.x + cos(j * .7) * (10 + 60 * u), p.y - 10 + sin(j * .7) * (10 + 45 * u), 9 * (1 - u), j % 2 ? SUN : 0xff7a5c); ship(p.x, p.y + 4 * sin(t * 9) * (1 - u), 1, 0); }
        else ship(p.x, p.y + 1.5 * sin(p.x), 1, 0);
        if (hit) { text(f16, "Colpita!", (int)p.x, (int)p.y - 56, WHITE, 1, 0); }
    }
    double a = (an.phase ? an.shot : an.aim) * M_PI / 180, dx = cos(a), dy = -sin(a);
    if (!an.phase) for (int r = 62; r < 118; r += 11) disc(scr, CX + dx * r, CY + dy * r, 2, 0xffffff);
    disc(scr, CX, CY + 4, 27, 0x7a4a28);
    poly((Pt[4]){{CX - dy * 11 - dx * 12, CY + dx * 11 - dy * 12}, {CX - dy * 8 + dx * 50, CY + dx * 8 + dy * 50}, {CX + dy * 8 + dx * 50, CY - dx * 8 + dy * 50}, {CX + dy * 11 - dx * 12, CY - dx * 11 - dy * 12}}, 4, 0x2c2740, 255);
    disc(scr, CX - dx * 12, CY - dy * 12, 11, 0x2c2740); disc(scr, CX, CY, 6, 0xffb21e);
    if (an.phase == 1) { Pt p = at_angle(an.shot, 50 + (FAR - 64) * fly); disc(scr, p.x, p.y, 6 + 5 * sin(fly * M_PI), 0x1a1626); }
    if (an.phase == 2 && (an.hit < 0 || an.ships[an.hit] != an.goal)) {
        Pt p = at_angle(an.shot, FAR - 14);
        double u = SDL_min(1, t / .6);
        for (int j = 0; j < 8; j++) disc(scr, p.x + (12 + 12 * u) * cos(j * M_PI / 4), p.y + (6 + 6 * u) * sin(j * M_PI / 4) - 10 * sin(u * M_PI), 4 - 1.5 * u, 0xe8f7ff);
        snprintf(s, sizeof s, "%d°", an.shot);
        rbox((int)p.x - 26, (int)p.y - 14, 52, 28, 14, 0xe5405a); text(f18, s, (int)p.x, (int)p.y - 11, WHITE, 1, 0);
    }
}

/* ================================================================ Recinto */
#define GW 12
#define GH 8
#define Q 40
#define GX (PAPER.x + 10)
#define GY (PAPER.y + 22)
static struct { int area, border, best, x0, y0, x1, y1, down, paint, cur; Uint8 mine[GH][GW], wet[GH][GW]; } fe;       /* the rectangle that is being drawn, or the squares; wet: ponds */

static int free_form(void) { return k.level == 2 && mode != DEMO; }
static int count(Uint8 g[GH][GW]) { int n = 0; for (int i = 0; i < GH * GW; i++) n += g[i / GW][i % GW]; return n; }
static int border_of(Uint8 g[GH][GW])
{
    int n = 0;
    for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) if (g[y][x]) n += (!x || !g[y][x - 1]) + (x == GW - 1 || !g[y][x + 1]) + (!y || !g[y - 1][x]) + (y == GH - 1 || !g[y + 1][x]);
    return n;
}
static int one_piece(Uint8 g[GH][GW])
{
    Uint8 seen[GH][GW] = {{0}};
    int q[GH * GW], n = 0, a = 0;
    for (int i = 0; i < GW * GH && !n; i++) if (g[i / GW][i % GW]) { q[n++] = i; seen[i / GW][i % GW] = 1; }
    while (a < n) {
        int x = q[a] % GW, y = q[a] / GW; a++;
        for (int d = 0; d < 4; d++) { int u = x + (d == 0) - (d == 1), v = y + (d == 2) - (d == 3); if (u >= 0 && v >= 0 && u < GW && v < GH && g[v][u] && !seen[v][u]) { seen[v][u] = 1; q[n++] = v * GW + u; } }
    }
    return n == count(g);
}
static int dry(int x, int y, int w, int h) { for (int v = y; v < y + h; v++) for (int u = x; u < x + w; u++) if (fe.wet[v][u]) return 0; return 1; }
static void rectangle(void)                     /* from the two corners to the squares */
{
    memset(fe.mine, 0, sizeof fe.mine);
    for (int y = SDL_min(fe.y0, fe.y1); y <= SDL_max(fe.y0, fe.y1); y++) for (int x = SDL_min(fe.x0, fe.x1); x <= SDL_max(fe.x0, fe.x1); x++) fe.mine[y][x] = 1;
}
static void new_fence(void)
{
    int old = fe.area * 100 + fe.border, w, h;
    memset(&fe, 0, sizeof fe); fe.cur = -1; fe.x0 = -1;
    if (k.level < 2) {
        do { w = 2 + rand() % (k.level ? 8 : 6); h = 2 + rand() % (k.level ? 6 : 4); fe.area = w * h; fe.border = k.level ? 2 * (w + h) : 0; } while (fe.area * 100 + fe.border == old || fe.area < 6);
        if (k.level) snprintf(question, sizeof question, "Fai un recinto di %d quadretti usando %d pezzi di steccato.", fe.area, fe.border);
        else snprintf(question, sizeof question, "Alle pecore servono %d quadretti d’erba. Fai un recinto rettangolare.", fe.area);
        return;
    }
    if (k.level == 2) {                         /* any shape: first one that exists, so there is always a way */
        Uint8 g[GH][GW] = {{0}};
        int n = 8 + rand() % 8, c = 1;
        for (int i = 0; i < 9; i++) fe.wet[rand() % GH][rand() % GW] = 1;
        int x = 5, y = 3; g[y][x] = 1; fe.wet[y][x] = 0; fe.wet[y][x + 1] = 0;
        for (int t = 0; c < n && t < 20000; t++) {
            x = rand() % GW; y = rand() % GH;
            if (g[y][x] || fe.wet[y][x]) continue;
            if ((x && g[y][x - 1]) || (x < GW - 1 && g[y][x + 1]) || (y && g[y - 1][x]) || (y < GH - 1 && g[y + 1][x])) { g[y][x] = 1; c++; }
        }
        fe.area = count(g); fe.border = border_of(g);
        if (fe.area < 6) { new_fence(); return; }
        snprintf(question, sizeof question, "Recinto della forma che vuoi: %d quadretti d’erba e %d pezzi di steccato.", fe.area, fe.border);
        return;
    }
    for (int i = 0; i < 6; i++) fe.wet[rand() % GH][rand() % GW] = 1;
    int most = rand() % 2;
    if (most) {                                 /* the largest field for so much fence */
        fe.border = 2 * (5 + rand() % 6);
        for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) for (h = 1; y + h <= GH; h++) for (w = 1; x + w <= GW; w++) if (2 * (w + h) <= fe.border && w * h > fe.best && dry(x, y, w, h)) fe.best = w * h;
        snprintf(question, sizeof question, "Hai %d pezzi di steccato: fai il rettangolo più grande che puoi.", fe.border);
    } else {                                    /* the shortest fence for so much field */
        static const int A[] = {12, 16, 18, 20, 24, 28, 30, 32, 36};
        fe.area = A[rand() % 9]; fe.best = 999;
        for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) for (h = 1; y + h <= GH; h++) for (w = 1; x + w <= GW; w++) if (w * h == fe.area && 2 * (w + h) < fe.best && dry(x, y, w, h)) fe.best = 2 * (w + h);
        if (fe.best == 999) { new_fence(); return; }
        snprintf(question, sizeof question, "Fai un rettangolo di %d quadretti con meno steccato che puoi.", fe.area);
    }
}
static void sheep(double x, double y, double z)
{
    line(x - 6 * z, y + 6 * z, x - 6 * z, y + 12 * z, 1.6 * z, NIGHT); line(x + 5 * z, y + 6 * z, x + 5 * z, y + 12 * z, 1.6 * z, NIGHT);
    static const Pt P[7] = {{-8, 0}, {-4, -6}, {3, -7}, {8, -2}, {6, 4}, {-1, 5}, {-6, 4}};
    for (int i = 0; i < 7; i++) disc(scr, x + P[i].x * z, y + P[i].y * z, 5.8 * z, 0xd9d2e6);
    for (int i = 0; i < 7; i++) disc(scr, x + P[i].x * z, y + P[i].y * z, 4.8 * z, 0xffffff);
    disc(scr, x, y, 6 * z, 0xffffff);
    disc(scr, x + 12 * z, y - 4 * z, 4.6 * z, 0x3a3048); disc(scr, x + 8 * z, y - 7 * z, 2 * z, 0x3a3048);
    disc(scr, x + 13.4 * z, y - 5.2 * z, 1.2 * z, 0xffffff);
}
static void rail(int x0, int y0, int x1, int y1)        /* one piece of fence */
{
    if (y0 == y1) { for (int d = -6; d < 4; d += 6) { box(scr, (SDL_Rect){x0, y0 + d - 1, x1 - x0, 4}, 0x8a5230); box(scr, (SDL_Rect){x0, y0 + d - 1, x1 - x0, 2}, 0xe0ab6c); } }
    else { box(scr, (SDL_Rect){x0 - 3, y0, 6, y1 - y0}, 0x8a5230); box(scr, (SDL_Rect){x0 - 2, y0, 3, y1 - y0}, 0xe0ab6c); }
    for (int i = 0; i < 2; i++) { int x = i ? x1 : x0, y = i ? y1 : y0; rbox(x - 4, y - 10, 8, 16, 3, 0x6b3d20); box(scr, (SDL_Rect){x - 2, y - 7, 3, 10}, 0xc98a4f); }
}
static void draw_fence(void)
{
    put(grass, scr, PAPER.x, PAPER.y);
    int n = 0;
    for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) {
        SDL_Rect r = {GX + x * Q, GY + y * Q, Q, Q};
        if (fe.mine[y][x]) box(scr, (SDL_Rect){r.x + 1, r.y + 1, Q - 1, Q - 1}, fe.wet[y][x] ? 0xe5705a : 0xc9ef8a);
        if (fe.wet[y][x]) { poly((Pt[8]){{r.x + 9, r.y + 6}, {r.x + 28, r.y + 5}, {r.x + 36, r.y + 15}, {r.x + 34, r.y + 29}, {r.x + 23, r.y + 35}, {r.x + 9, r.y + 33}, {r.x + 4, r.y + 23}, {r.x + 4, r.y + 13}}, 8, 0x4db8ff, 255); line(r.x + 12, r.y + 14, r.x + 21, r.y + 13, 1.4, 0xd8f1ff); }
        if (mode == PLAY && fe.cur == y * GW + x) aiuto_box(scr, r.x + 2, r.y + 2, Q - 3, Q - 3, 6, 3, NIGHT);
    }
    double t = since();
    if (mode == GOOD) for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) if (fe.mine[y][x]) { double u = (t - n * .05) * 3; n++; if (u > 0) sheep(GX + x * Q + 18, GY + y * Q + 20 - (u < 1 ? 14 * sin(u * M_PI) : 0), 1); }
    for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) if (fe.mine[y][x]) {
        int X = GX + x * Q, Y = GY + y * Q;
        if (!y || !fe.mine[y - 1][x]) rail(X, Y, X + Q, Y);
        if (!x || !fe.mine[y][x - 1]) rail(X, Y, X, Y + Q);
        if (x == GW - 1 || !fe.mine[y][x + 1]) rail(X + Q, Y, X + Q, Y + Q);
        if (y == GH - 1 || !fe.mine[y + 1][x]) rail(X, Y + Q, X + Q, Y + Q);
    }
}

/* ================================================================ the round */
static void explain(void)
{
    const char *s = "";
    if (k.game == CUT) s = k.level == 0 ? "Premi, trascina e lascia: il taglio attraversa la figura. Cerca la metà." : k.level == 1 ? "Conta gli angoli dei due pezzi: 3 triangolo, 4 quadrilatero, 5 pentagono. Vicino a un angolo il taglio ci passa da solo." :
        k.level == 2 ? "Le due parti possono avere forme diverse: conta solo quanto sono grandi." : "Un quarto è il 25%, un terzo il 33%, un quinto il 20%, un decimo il 10%.";
    if (k.game == ANGLES) s = k.level == 0 ? "Si conta da destra: 0 gradi. Dritto in alto sono 90, a sinistra 180." : k.level == 1 ? "Un angolo retto è di 90 gradi. La sua metà è 45." : k.level == 2 ? "Immagina i 90 gradi, dritto in alto. La nave è prima o dopo?" : "Da destra a sinistra sono 180 gradi. Anche i tre angoli di un triangolo insieme fanno 180.";
    if (k.game == FENCE) s = k.level == 0 ? "Premi su un quadretto e trascina. Area: base per altezza." : k.level == 1 ? "Il perimetro è lo steccato: due volte la base più due volte l’altezza." : k.level == 2 ? "Clicca o trascina sui quadretti. Più la forma è allungata, più steccato serve." : fe.area ? "Con la stessa area, il recinto più quadrato usa meno steccato. L’acqua resta fuori." : "Con lo stesso steccato, più è quadrato e più è grande. L’acqua resta fuori.";
    snprintf(info, sizeof info, "%s", s);
}
static int slipped;                             /* this one already counts as wrong for the day (ripasso.h) */
static void new_task(void)
{
    *info = 0; mode = PLAY; wrong = slipped = 0; moving = 0; task_at = SDL_GetTicks();
    if (k.game == TANGRAM) new_tangram(); else if (k.game == CUT) { new_cut(); ct.x0 = ct.x1 = ct.y0 = ct.y1 = 0; } else if (k.game == ANGLES) new_angle(); else new_fence();
    explain();
}
static int stars_now(void) { int n = NT[k.game]; return !R.missed && R.slips <= 1 ? 3 : R.missed * 4 <= n && R.slips + R.missed <= n / 2 + 1 ? 2 : R.missed * 2 < n ? 1 : 0; }
static void next_task(void)
{
    if (++R.task < NT[k.game]) { new_task(); store(); return; }
    int s = stars_now();
    R.on = 0; mode = END; moving = 0; task_at = SDL_GetTicks();
    if (s > k.stars[k.game][k.level]) k.stars[k.game][k.level] = (Uint8)s;
    if (s) fatto_bene("geometria", k.level >= 2 && s >= 2);      /* a round where nearly everything was skipped is not a mission */
    suono(s ? SU_WIN : SU_CLICK);
    store();
}
static void demo(void);
static void start(void)
{
    memset(&R, 0, sizeof R); k.skipped[k.game] = 0;
    R.on = 1; R.level = k.level; tg.used = ct.used = 0; tg.pre = ct.pre = -1;
    if (!k.seen[k.game]) { demo(); return; }
    new_task(); store();
}
static void go_on(void) { k.level = R.level; if (!k.seen[k.game]) { demo(); return; } new_task(); }
static void solved(void) { mode = GOOD; anim_at = task_at = SDL_GetTicks(); moving = 1; suono(SU_GOOD); if (!slipped) ripasso("geometria", "", 1, 0, NULL, NULL, NULL, NULL, NULL, NULL); slipped = 0; }
static void slip(void) { if (!slipped) ripasso("geometria", "", 0, 0, NULL, NULL, NULL, NULL, NULL, NULL); slipped = 1; wrong++; R.slips++; suono(SU_BAD); }

/* ---------------------------------------------------------------- answers */
static void cut_now(void)
{
    double l = hypot(ct.x1 - ct.x0, ct.y1 - ct.y0);
    ct.down = 0;
    if (l < 20) { ct.x1 = ct.x0; ct.y1 = ct.y0; return; }
    magnet(); divide();
    if (ct.share < .015 || ct.share > .985) { ct.x1 = ct.x0; ct.y1 = ct.y0; snprintf(info, sizeof info, "Il taglio non tocca la figura: attraversala da una parte all’altra."); return; }
    ct.done = 1; anim_at = SDL_GetTicks(); moving = 1;
    double pc = ct.share * 100, small = SDL_min(pc, 100 - pc);
    int a = (int)round(small);
    if (ct.part >= 0) {
        const Parts *w = &PARTS[ct.part];
        int r1, r2, n1 = real_corners(ct.a, ct.na, &r1), n2 = real_corners(ct.b, ct.nb, &r2);
        static const char *N[] = {"", "", "", "un triangolo", "un quadrilatero", "un pentagono", "un esagono", "un poligono di 7 lati"}, *N2[] = {"", "", "", "due triangoli", "due quadrilateri", "due pentagoni", "due esagoni", "due poligoni"};
        char made[80];
        if (n1 == n2) snprintf(made, sizeof made, "%s", N2[SDL_min(n1, 7)]); else snprintf(made, sizeof made, "%s e %s", N[SDL_min(n1, 7)], N[SDL_min(n2, 7)]);
        if (((n1 == w->a && n2 == w->b) || (n1 == w->b && n2 == w->a)) && (!w->same || fabs(pc - 50) <= 4) && (!w->right || (r1 && r2))) { snprintf(info, sizeof info, "Giusto! Hai fatto %s.", made); solved(); return; }
        slip();
        if ((n1 == w->a && n2 == w->b) || (n1 == w->b && n2 == w->a)) snprintf(info, sizeof info, "%s", w->same && fabs(pc - 50) > 4 ? "Le forme vanno bene, ma non sono uguali. Riprova!" : "Quasi: ma un quadrato ha tutti gli angoli retti. Taglia dritto.");
        else snprintf(info, sizeof info, "Così vengono %s. Riprova!", made);
        return;
    }
    if (fabs(small - ct.goal) <= tolerance()) { snprintf(info, sizeof info, a == ct.goal ? "Perfetto: %d%% e %d%%! Occhio da campione." : "Giusto! %d%% e %d%%: hai buon occhio.", a, 100 - a); solved(); return; }
    slip();
    if (ct.goal == 50) snprintf(info, sizeof info, "Una parte è %d%% e l’altra %d%%. Sposta il taglio verso la parte più grande.", a, 100 - a);
    else snprintf(info, sizeof info, "Hai staccato il %d%%, ma serve il %d%%. %s", a, ct.goal, small > ct.goal ? "Staccane di meno." : "Staccane di più.");
}
static void fire(void)
{
    if (mode != PLAY || k.game != ANGLES || an.phase == 1) return;
    an.shot = SDL_clamp((int)round(an.aim), 0, 180); an.phase = 1; an.hit = -1; anim_at = SDL_GetTicks(); moving = 1;
    for (int i = 0, near = 9; i < an.nship; i++) if (abs(an.ships[i] - an.shot) < near) { near = abs(an.ships[i] - an.shot); an.hit = i; }
    suono(SU_SHOT);
}
static void landed(void)
{
    int g = an.goal, s = an.shot;
    an.phase = 2; anim_at = SDL_GetTicks();
    if (an.hit >= 0 && an.ships[an.hit] == g) {
        suono(SU_BOOM);
        if (k.level == 3 && s != g) snprintf(info, sizeof info, "Colpita! La risposta è %d gradi, tu hai mirato a %d: un angolo %s.", g, s, kind_of(g));
        else snprintf(info, sizeof info, g == 90 ? "Colpita! 90 gradi: è un angolo retto, come quello di un foglio." : g < 90 ? "Colpita! %d gradi: è un angolo acuto, più chiuso di quello retto." : "Colpita! %d gradi: è un angolo ottuso, più aperto di quello retto.", g);
        solved();
        return;
    }
    suono(SU_WATER); slip();
    if (k.level >= 2 && wrong == 2) an.marks = 1;
    if (k.level >= 2 && wrong >= 3) an.marks = 2;
    if (an.hit >= 0) snprintf(info, sizeof info, "Quella nave è a %d gradi. Tu cerchi quella a %d: %s.", an.ships[an.hit], g, g > an.ships[an.hit] ? "più a sinistra" : "più a destra");
    else if (k.level == 3) snprintf(info, sizeof info, "Hai mirato a %d gradi. Rifai il conto: la nave è più a %s.", s, g > s ? "sinistra" : "destra");
    else snprintf(info, sizeof info, "Acqua! Hai mirato a %d gradi: la nave è più a %s.", s, g > s ? "sinistra" : "destra");
}
static void fence_done(void)
{
    int a = count(fe.mine), p = border_of(fe.mine), ok;
    if (mode != PLAY || k.game != FENCE) return;
    if (!a) { snprintf(info, sizeof info, "Prima fai il recinto: premi su un quadretto e trascina."); return; }
    for (int i = 0; i < GH * GW; i++) if (fe.mine[i / GW][i % GW] && fe.wet[i / GW][i % GW]) { snprintf(info, sizeof info, "Dentro il recinto c’è l’acqua: lasciala fuori."); return; }
    if (!one_piece(fe.mine)) { snprintf(info, sizeof info, "Il recinto deve essere uno solo: unisci i quadretti."); return; }
    if (k.level < 3) {
        ok = a == fe.area && (!fe.border || p == fe.border);
        if (ok) { if (k.level == 2) snprintf(info, sizeof info, "Giusto! Area %d, perimetro %d. Le pecore ringraziano.", a, p); else { int w = SDL_abs(fe.x1 - fe.x0) + 1; snprintf(info, sizeof info, k.level ? "Giusto! Area %d × %d = %d. Perimetro %d." : "Giusto! %d × %d = %d quadretti.", w, a / w, a, p); } solved(); return; }
        slip();
        if (a != fe.area) snprintf(info, sizeof info, "Dentro ci sono %d quadretti, ne servono %d: %s.", a, fe.area, a < fe.area ? "ne mancano ancora" : "sono troppi");
        else snprintf(info, sizeof info, "L’area è giusta! Ma usi %d pezzi di steccato, non %d: fai una forma più %s.", p, fe.border, p > fe.border ? "raccolta" : "allungata");
        return;
    }
    ok = fe.area ? a == fe.area && p == fe.best : p <= fe.border && a == fe.best;
    if (ok) { if (fe.area) snprintf(info, sizeof info, "Giusto! %d pezzi: meno di così non si può.", p); else snprintf(info, sizeof info, "Giusto! %d quadretti: più di così non si può.", a); solved(); return; }
    slip();
    if (fe.area) { if (a != fe.area) snprintf(info, sizeof info, "Dentro ci sono %d quadretti, ne servono %d.", a, fe.area); else snprintf(info, sizeof info, "%d quadretti, giusto. Ma si può fare con meno di %d pezzi di steccato.", a, p); }
    else if (p > fe.border) snprintf(info, sizeof info, "Ti servono %d pezzi di steccato, ma ne hai solo %d.", p, fe.border);
    else snprintf(info, sizeof info, "Il tuo è di %d quadretti. Se ne può fare uno più grande!", a);
}

/* ================================================================ the demos: about five seconds, again and again */
static const char *DEMO_SAY[NGAME] = {"Trascina i pezzi sulla sagoma. Con R o con il tasto destro li giri.", "Premi, trascina e lascia: il taglio divide la figura in due.", "Muovi il mouse per mirare, poi clicca per sparare.", "Premi su un quadretto e trascina: lo steccato si chiude da solo."};
static int demo_level, demo_go;                 /* the level to come back to; what follows: 1 the game, 0 the menu */
static void demo(void)
{
    mode = DEMO; anim_at = task_at = SDL_GetTicks(); moving = 1; demo_level = k.level; demo_go = R.on;
    k.level = 0;
    if (k.game == TANGRAM) { set_figure(0); for (int i = 0; i < 7; i++) if (i != 1 && i != 6) tg.p[i] = goal(i); tg.p[1].k = (goal(1).k + 6) % 8; }
    if (k.game == CUT) { ct.part = -1; ct.goal = 50; set_shape(S_HOUSE, 0); }
    if (k.game == ANGLES) { an.goal = 60; an.nship = 3; an.ships[0] = 60; an.ships[1] = 120; an.ships[2] = 150; an.fog = 0; an.marks = 2; an.phase = 0; an.hit = -1; }
    if (k.game == FENCE) { memset(&fe, 0, sizeof fe); fe.cur = -1; }
    k.level = demo_level;
}
static void demo_end(void)
{
    k.seen[k.game] = 1; moving = 0;
    if (demo_go) { new_task(); store(); } else { mode = MENU; store(); }
}
static void draw_demo(void)
{
    double t = fmod(since(), 5.5), x = 0, y = 0;
    int down = 0, lv = k.level;
    k.level = 0;
    if (k.game == TANGRAM) {
        Pose g = goal(1), from = tg.tray[1];
        double u = ease((t - 2) / 1.3);
        int turn = t < 1.1 ? 6 : 8;
        tg.p[1] = (Pose){(g.k + turn) % 8, g.f, from.x + (g.x - from.x) * u, from.y + (g.y - from.y) * u};
        tg.sel = t < 3.6 ? 1 : -1;
        tg.p[6] = tg.tray[6];
        draw_tangram();
        x = tg.p[1].x; y = tg.p[1].y; down = t > 1.8 && t < 3.5;
        if (t > .5 && t < 1.8) { rbox((int)x - 128, (int)y + 40, 170, 34, 17, SUN); text(f16, "gira con il tasto R", (int)x - 43, (int)y + 47, DARK, 1, 0); }
    } else if (k.game == CUT) {
        double u = ease((t - .8) / 1.2);
        ct.x0 = 274; ct.y0 = 126; ct.x1 = 274; ct.y1 = 126 + 316 * u; ct.down = t > .8 && t < 2.2; ct.done = 0;
        Uint32 keep = anim_at;
        if (t >= 2.2) { ct.y1 = 442; divide(); ct.done = 1; anim_at = SDL_GetTicks() - (Uint32)((t - 2.2) * 1000); }
        else if (t <= .8) ct.y1 = ct.y0;
        draw_cut();
        anim_at = keep; x = ct.x1; y = ct.y1; down = ct.down;
    } else if (k.game == ANGLES) {
        Uint32 keep = anim_at;
        an.aim = 150 - 90 * ease(t / 2);
        an.phase = t < 2.5 ? 0 : t < 3 ? 1 : 2; an.shot = 60; an.hit = 0;
        if (an.phase) anim_at = SDL_GetTicks() - (Uint32)((t - (an.phase == 1 ? 2.5 : 3)) * 1000);
        draw_angles();
        anim_at = keep;
        Pt p = at_angle(an.aim, 175);
        x = p.x; y = p.y; down = t > 2.3 && t < 2.8;
    } else {
        double u = ease((t - .8) / 1.6);
        fe.x0 = 3; fe.y0 = 2; fe.x1 = 3 + (int)(4.3 * u); fe.y1 = 2 + (int)(2.3 * u);
        if (t > .7) rectangle(); else memset(fe.mine, 0, sizeof fe.mine);
        draw_fence();
        x = GX + (3.5 + 4 * u) * Q; y = GY + (2.5 + 2 * u) * Q; down = t > .7 && t < 2.7;
        if (t > 2.8) { rbox(GX + 3 * Q + 36, GY + 5 * Q + 12, 128, 34, 17, SUN); text(f18, "5 × 3 = 15", GX + 3 * Q + 100, GY + 5 * Q + 18, DARK, 1, 0); }
    }
    k.level = lv;
    arrow(x, y, down);
}

/* ================================================================ the pages */
static void side_box(int y, int h) { rbox(544, y, 236, h, 16, NIGHT); para(f16, info, 558, y + 12, 210, 22, mode == GOOD ? YELLOW : WHITE); }
static void stat_row(int y, const char *s, const char *v, int good) { rbox(544, y, 236, 50, 16, good ? 0x6fd38b : PLUM); text(f16, s, 560, y + 15, good ? DARK : WHITE, 0, 0); text(f20, v, 766, y + 13, good ? DARK : WHITE, 2, 0); }
static void bar(int y, const char *s, double a, int cut)       /* how the whole is divided */
{
    char t[30];
    int w = (int)(204 * a);
    text(f16, s, 560, y, WHITE, 0, 0);
    if (cut || ct.done) snprintf(t, sizeof t, "%d%%", (int)round(a * 100)); else snprintf(t, sizeof t, "?");
    text(f16, t, 764, y, WHITE, 2, 0);
    rbox(560, y + 25, 204, 18, 9, cut || ct.done ? 0xffb21e : MAUVE);
    if ((cut || ct.done) && w > 4) { rbox(560, y + 25, w, 18, 9, 0x4db8ff); if (w > 18) box(scr, (SDL_Rect){560 + w - 9, y + 25, 9, 18}, 0x4db8ff); }
}
static void draw_play(void)
{
    char s[60];
    int n = NT[k.game];
    put(plain, scr, 0, 0);
    nitems = 0;
    header(GNAME[k.game], 1);
    if (mode == DEMO) {
        text(f18, DEMO_SAY[k.game], W / 2, 68, WHITE, 1, 770);
        snprintf(info, sizeof info, "%s", k.game == TANGRAM ? "Sette pezzi, sempre gli stessi: girandoli diventano una casa, una volpe, un razzo…" : k.game == CUT ? "Dopo il taglio vedi quanto sono grandi le due parti." : k.game == ANGLES ? "I gradi si contano da destra: 0. Dritto in alto sono 90, a sinistra 180." : "Dentro c’è l’area, i quadretti d’erba. Intorno c’è il perimetro, lo steccato.");
        draw_demo();
        if (k.game != TANGRAM) side_box(112, 150);
        pill(544, 418, 236, 44, demo_go ? "Ho capito, gioco!" : "Ho capito", K_READY, 0, SUN, DARK);
        return;
    }
    for (int i = 0; i < n; i++) {               /* green: solved; an empty ring: skipped */
        int x = 773 - (n - 1 - i) * 27, ring = i < R.task && k.skipped[k.game] >> i & 1;
        if (ring) aiuto_box(scr, x - 7, 25, 15, 15, 7.5, 2.5, 0xd6c4ec);
        else disc(scr, x, 32, i == R.task ? 10 : 7, i < R.task ? 0x6fd38b : i == R.task ? 0xffffff : MAUVE);
    }
    text(f18, k.game == TANGRAM && mode == GOOD ? "Fatto! Tutti i pezzi sono al loro posto." : question, W / 2, 68, mode == GOOD && k.game == TANGRAM ? YELLOW : WHITE, 1, 780);
    if (k.game == TANGRAM) {
        if (mode == PLAY) {
            pill(510, 386, 132, 36, "Gira", K_TURN, 0, 0xffffff, DARK); pill(654, 386, 132, 36, "Ribalta", K_FLIP, 0, 0xffffff, DARK);
            pill(510, 430, 132, 36, "Aiuto", K_HELP, 0, 0x6fd38b, DARK); pill(654, 430, 132, 36, "Salta", K_SKIP, 0, 0xffffff, DARK);
        } else pill(544, 418, 236, 44, "Avanti", K_NEXT, 0, SUN, DARK);
        draw_tangram();
        draw_toast(W / 2, 412);
        return;
    }
    int y = 112, h = 292;
    if (k.game == CUT) {
        draw_cut();
        if (ct.goal) { rbox(544, 112, 236, 126, 16, PLUM); bar(122, "Devi fare", ct.goal / 100., 1); bar(178, "Il tuo taglio", ct.goal < 50 ? SDL_min(ct.share, 1 - ct.share) : ct.share, 0); y = 248; h = 156; }
    } else if (k.game == ANGLES) {
        static const char *KIND4[4] = {"acuto", "retto", "ottuso", "piatto"};
        static const int DEG[4] = {45, 90, 135, 180};
        draw_angles();
        rbox(544, 112, 236, 126, 16, PLUM);
        for (int i = 0; i < 4; i++) {
            int x = 603 + i % 2 * 118, v = 146 + i / 2 * 60, on = mode == GOOD && !strcmp(kind_of(an.goal), KIND4[i]);
            double t = DEG[i] * M_PI / 180;
            line(x, v, x + 26, v, 1.8, on ? SUN : 0xffffff); line(x, v, x + 26 * cos(t), v - 26 * sin(t), 1.8, on ? SUN : 0xffffff);
            text(f16, KIND4[i], x, v + 4, on ? YELLOW : LILAC, 1, 0);
        }
        y = 248; h = 156;
    } else {
        int a = count(fe.mine), p = border_of(fe.mine);
        draw_fence();
        if (free_form() || !a) snprintf(s, sizeof s, free_form() ? "%d" : "–", fe.area);
        else snprintf(s, sizeof s, "%d × %d", SDL_abs(fe.x1 - fe.x0) + 1, SDL_abs(fe.y1 - fe.y0) + 1);
        stat_row(112, free_form() ? "Erba che serve" : "Base × altezza", s, mode == GOOD);
        if (fe.border) snprintf(s, sizeof s, "%d su %d", p, fe.border); else snprintf(s, sizeof s, "%d", p);
        stat_row(168, "Steccato", s, mode == GOOD || (k.level < 3 && fe.border && p == fe.border));
        if (mode == PLAY) { pill(544, 230, 236, 44, "Fatto!", K_DONE, 0, SUN, DARK); y = 284; h = 124; } else { y = 230; h = 174; }
    }
    side_box(y, h);
    if (mode == GOOD) pill(544, 418, 236, 44, "Avanti", K_NEXT, 0, SUN, DARK);
    else pill(544, 418, 236, 44, "Salta", K_SKIP, 0, 0xffffff, DARK);
}
static void little(int g, int x, int y)         /* the picture of a game in the menu, 155 x 86 */
{
    if (g == TANGRAM) {
        int keep = tg.fig; double gx = tg.gx, gy = tg.gy, bw, bh, x0, y0, z = .27;
        rbox(x, y, 155, 86, 10, 0xffffff);
        for (int f = 0; f < 2; f++) {
            tg.fig = f ? 5 : 3; tg.gx = tg.gy = 0;
            fig_box(tg.fig, &bw, &bh, &x0, &y0);
            for (int i = 0; i < 7; i++) { Pt p[4]; int n = corners(i, goal(i), p); for (int j = 0; j < n; j++) { p[j].x = x + 45 + f * 70 + (p[j].x - x0 - bw / 2) * z; p[j].y = y + 43 + (p[j].y - y0 - bh / 2) * z; } poly(p, n, TINK[i], 255); for (int j = 0; j < n; j++) line(p[j].x, p[j].y, p[(j + 1) % n].x, p[(j + 1) % n].y, .6, 0xffffff); }
        }
        tg.fig = keep; tg.gx = gx; tg.gy = gy;
    } else if (g == CUT) {
        rbox(x, y, 155, 86, 10, 0xffffff);
        poly((Pt[4]){{x + 34, y + 38}, {x + 72, y + 8}, {x + 72, y + 78}, {x + 34, y + 78}}, 4, 0x4db8ff, 255); poly((Pt[4]){{x + 83, y + 8}, {x + 121, y + 38}, {x + 121, y + 78}, {x + 83, y + 78}}, 4, 0xffb21e, 255);
        for (int i = 0; i < 8; i++) disc(scr, x + 77.5, y + 6 + i * 10.6, 2, 0xe5405a);
        text(f15, "50%", x + 54, y + 48, DARK, 1, 0); text(f15, "50%", x + 102, y + 48, DARK, 1, 0);
    } else if (g == ANGLES) {
        rbox(x, y, 155, 86, 10, 0x2f8fd0);
        for (int a = 0; a <= 180; a += 6) disc(scr, x + 77 + 38 * cos(a * M_PI / 180), y + 80 - 38 * sin(a * M_PI / 180), a % 90 ? 1 : 2.2, 0xffffff);
        ship(x + 122, y + 40, .8, 0); ship(x + 28, y + 42, .8, 0);
        double t = 42 * M_PI / 180, c = cos(t), s = -sin(t);
        poly((Pt[4]){{x + 77 - s * 6, y + 78 + c * 6}, {x + 77 - s * 4 + c * 28, y + 78 + c * 4 + s * 28}, {x + 77 + s * 4 + c * 28, y + 78 - c * 4 + s * 28}, {x + 77 + s * 6, y + 78 - c * 6}}, 4, 0x2c2740, 255);
        disc(scr, x + 77, y + 77, 8, 0x7a4a28);
    } else {
        rbox(x, y, 155, 86, 10, 0x7cc653);
        rail(x + 22, y + 22, x + 62, y + 22); rail(x + 62, y + 22, x + 102, y + 22); rail(x + 102, y + 22, x + 134, y + 22);
        rail(x + 22, y + 22, x + 22, y + 72); rail(x + 134, y + 22, x + 134, y + 72);
        sheep(x + 46, y + 46, 1.1); sheep(x + 94, y + 48, 1.1);
        rail(x + 22, y + 72, x + 62, y + 72); rail(x + 62, y + 72, x + 102, y + 72); rail(x + 102, y + 72, x + 134, y + 72);
    }
}
static void draw_menu(void)
{
    char s[120];
    put(plain, scr, 0, 0);
    nitems = 0;
    header("Geometria", 0);
    for (int i = 0; i < NGAME; i++) {
        int x = 24 + i * 191, y = 78, on = i == k.game;
        if (on || is_hover()) rbox(x - 4, y - 4, 187, 178, 24, on ? SUN : MAUVE);
        rbox(x, y, 179, 170, 20, on ? MAUVE : PLUM);
        little(i, x + 12, y + 12);
        text(f20, GNAME[i], x + 89, y + 106, WHITE, 1, 170);
        text(f15, GSUB[i], x + 89, y + 134, on ? WHITE : LILAC, 1, 174);
        add(K_GAME, i, (SDL_Rect){x, y, 179, 170});
    }
    for (int i = 0; i < NLV; i++) {
        pill(24 + i * 191, 276, 179, 46, LNAME[i], K_LEVEL, i, i == k.level ? SUN : PLUM, i == k.level ? DARK : WHITE);
        for (int j = 0; j < 3; j++) disc(scr, 89 + i * 191 + j * 24, 342, 7, j < k.stars[k.game][i] ? SUN : MAUVE);
    }
    int half_way = R.on && R.level == k.level;
    static const char *WHAT[NGAME][NLV] = {
        {"I pezzi sono già girati: basta metterli al loro posto.", "Vedi dove vanno i pezzi, ma devi girarli.", "Vedi solo la sagoma: come si fa lo scopri tu.", "Hai solo un modello piccolo e il foglio vuoto."},
        {"Dividi le figure a metà.", "Dal taglio devono uscire triangoli, trapezi, pentagoni…", "Metà precise anche con figure strane.", "Un quarto, un terzo, il 30%: a occhio."},
        {"Con il goniometro disegnato sul mare.", "Senza numeri: ti restano solo 0, 90 e 180.", "Nella nebbia: conta solo il tuo occhio.", "Prima il ragionamento, poi la mira."},
        {"Recinti rettangolari: base per altezza.", "Area e perimetro giusti insieme.", "Recinti di qualsiasi forma, attorno agli stagni.", "Il recinto più grande, o con meno steccato."}};
    if (half_way) snprintf(s, sizeof s, "Sei arrivato alla prova %d di %d.", R.task + 1, NT[k.game]);
    else if (R.on) snprintf(s, sizeof s, "Se giochi qui, si chiude la partita lasciata a metà: %s.", LNAME[R.level]);
    else snprintf(s, sizeof s, "%s", WHAT[k.game][k.level]);
    text(f16, s, W / 2, 366, WHITE, 1, 760);
    if (half_way) { pill(72, 408, 208, 48, "Guarda come si fa", K_DEMO, 0, 0xffffff, DARK); pill(300, 408, 200, 48, "Nuova partita", K_START, 0, 0xffffff, DARK); pill(520, 408, 208, 48, "Continua", K_GOON, 0, SUN, DARK); }
    else { pill(182, 408, 208, 48, "Guarda come si fa", K_DEMO, 0, 0xffffff, DARK); pill(410, 408, 208, 48, "Gioca", K_START, 0, SUN, DARK); }
}
static void draw_end(void)
{
    char s[120];
    int n = stars_now();
    put(plain, scr, 0, 0);
    nitems = 0;
    header(GNAME[k.game], 1);
    rbox(150, 80, 500, 376, 26, PLUM);
    text(f28, n == 3 ? "Perfetto!" : n == 2 ? "Molto bene!" : n ? "Bene!" : "Riproviamo?", W / 2, 98, WHITE, 1, 0);
    for (int i = 0; i < 3; i++) put(star[i < n], scr, W / 2 - 124 + i * 88, 146);
    snprintf(s, sizeof s, "Prove risolte: %d su %d", NT[k.game] - R.missed, NT[k.game]);
    text(f20, s, W / 2, 250, YELLOW, 1, 0);
    if (k.game == TANGRAM) snprintf(s, sizeof s, R.slips == 1 ? "Con un aiuto" : R.slips ? "Con %d aiuti" : "Senza aiuti", R.slips);
    else snprintf(s, sizeof s, R.slips == 1 ? "Con un errore" : R.slips ? "Con %d errori" : "Senza errori", R.slips);
    text(f18, s, W / 2, 284, WHITE, 1, 0);
    if (n < 3) text(f16, k.game == TANGRAM ? "Tre stelle: tutte le prove, al massimo con un aiuto." : "Tre stelle: tutte le prove, al massimo con un errore.", W / 2, 322, LILAC, 1, 480);
    else if (k.level < 3) { snprintf(s, sizeof s, "Adesso prova il livello %s!", LNAME[k.level + 1]); text(f16, s, W / 2, 322, LILAC, 1, 480); }
    pill(190, 386, 200, 48, "Ancora", K_AGAIN, 0, SUN, DARK);
    pill(410, 386, 200, 48, "Scegli", K_MENU, 0, 0xffffff, DARK);
}
static void draw(void)
{
    if (!(scr = SDL_GetWindowSurface(win))) return;
    Uint32 t = SDL_GetTicks();
    if (mode == MENU) draw_menu(); else if (mode == END) draw_end(); else draw_play();
    SDL_UpdateWindowSurface(win);
    if (getenv("EEE_TIMES")) { printf("page %d drawn in %u ms\n", mode, SDL_GetTicks() - t); fflush(stdout); }
    if (getenv("EEE_TRACE") && mode == PLAY && !moving) {          /* for the tests: the answer */
        static Uint32 told;
        if (told == task_at + 1) return;
        told = task_at + 1;
        printf("TASK %d %d %d", k.game, k.level, R.task);
        if (k.game == ANGLES) printf(" %d", an.goal);
        if (k.game == CUT) printf(" %d %d %d", ct.goal, ct.part, ct.shape);
        if (k.game == FENCE) printf(" %d %d %d", fe.area, fe.border, fe.best);
        if (k.game == TANGRAM) for (int i = 0; i < 7; i++) printf(" %.0f,%.0f,%d,%d,%.0f,%.0f,%d,%d", tg.p[i].x, tg.p[i].y, tg.p[i].k, tg.p[i].f, goal(i).x, goal(i).y, goal(i).k, goal(i).f);
        printf("\n"); fflush(stdout);
    }
}
static void backgrounds(void)                   /* the sea, the sea in the mist and the grass: drawn once */
{
    SDL_Surface *was = scr, *t = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!t) exit(1);
    for (int b = 0; b < 3; b++) {
        scr = t;
        put(plain, scr, 0, 0);
        if (b < 2) {
            Uint32 deep = b ? 0x6f93ad : 0x1f6fb4, light = b ? 0xb4c9d6 : 0x55b9e8;
            rbox(PAPER.x, PAPER.y, PAPER.w, PAPER.h, 18, deep);
            for (int y = PAPER.y; y < PAPER.y + PAPER.h; y++) { Uint32 *o = row(scr, y); for (int x = PAPER.x; x < PAPER.x + PAPER.w; x++) if ((o[x] & 0xffffff) == deep) o[x] = mix(deep, light, (unsigned)SDL_min(255, (int)(hypot(x - CX, (y - CY) * 1.1) * .55))); }
            for (int i = 0; i < 34; i++) { int x = PAPER.x + 24 + (i * 137) % 440, y = PAPER.y + 18 + (i * 71) % 300; if (hypot(x - CX, y - CY) < 60) continue; for (int j = 0; j < 14; j++) disc(scr, x + j, y + 2 * sin(j * .9), .8, b ? 0xd4e2ea : 0x9adcf7); }
            if (b) for (int i = 0; i < 40; i++) { double a = i * 180. / 39; Pt p = at_angle(a, FAR - 30 + (i * 53) % 60); if (p.x > PAPER.x + 34 && p.x < PAPER.x + PAPER.w - 34 && p.y < 436) disc(scr, p.x, p.y, 20 + (i * 7) % 12, 0xdfe8ee); }
            for (int y = CY - 46; y < PAPER.y + PAPER.h - 2; y++) for (int x = CX - 70; x < CX + 70; x++) { double d = hypot((x - CX) / 62., (y - CY - 14) / 44.); if (d < 1) row(scr, y)[x] = 0xff000000 | (d > .86 ? 0xf7e3a8 : 0xecc877); }
        } else {
            rbox(PAPER.x, PAPER.y, PAPER.w, PAPER.h, 18, 0x5aa83c);
            for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) { SDL_Rect r = {GX + x * Q, GY + y * Q, Q, Q}; box(scr, r, 0x5aa83c); box(scr, (SDL_Rect){r.x + 1, r.y + 1, Q - 1, Q - 1}, (x + y) % 2 ? 0x7cc653 : 0x84ce5a); int s = (x * 7 + y * 5) % 11; for (int j = 0; j < 3; j++) line(r.x + 8 + s * 2, r.y + 26, r.x + 4 + s * 2 + j * 4, r.y + 19, .8, 0x5aa83c); }
        }
        SDL_Surface *c = SDL_CreateRGBSurfaceWithFormat(0, PAPER.w, PAPER.h, 32, SDL_PIXELFORMAT_ARGB8888);
        if (!c) exit(1);
        SDL_SetSurfaceBlendMode(t, SDL_BLENDMODE_NONE);
        SDL_BlitSurface(t, &(SDL_Rect){PAPER.x, PAPER.y, PAPER.w, PAPER.h}, c, NULL);
        *(b == 0 ? &sea : b == 1 ? &mist : &grass) = SDL_ConvertSurface(c, was->format, 0);
        SDL_FreeSurface(c);
    }
    SDL_FreeSurface(t);
    scr = was;
    if (!sea || !mist || !grass) exit(1);
    SDL_SetSurfaceBlendMode(sea, SDL_BLENDMODE_NONE); SDL_SetSurfaceBlendMode(mist, SDL_BLENDMODE_NONE); SDL_SetSurfaceBlendMode(grass, SDL_BLENDMODE_NONE);
}

/* ================================================================ input */
static void choose(int g) { k.game = g; if (R.on) k.level = R.level; }
static void turn_piece(int i, int d)
{
    if (mode != PLAY || i < 0) { if (mode == PLAY) say("Prima clicca un pezzo"); return; }
    tg.p[i].k = (tg.p[i].k + 2 * d + 8) % 8; tg.sel = i;
    to_front(i);
    suono(SU_CLICK);
    if (tg.drag < 0) { if (on_paper(tg.p[i]) && !((tg.p[i].k + FIG[tg.fig].rot) & 1)) snap(i); if (tangram_done()) { tg.sel = -1; solved(); } }
}
static void flip_piece(int i)
{
    if (i < 0) { say("Prima clicca un pezzo"); return; }
    if (KIND[i] != 4) { char s[80]; snprintf(s, sizeof s, "Il %s è uguale anche ribaltato", PNAME[KIND[i]]); say(s); return; }
    tg.p[i].f = !tg.p[i].f; tg.sel = i; to_front(i); suono(SU_CLICK);
    if (tg.drag < 0) { if (on_paper(tg.p[i])) snap(i); if (tangram_done()) { tg.sel = -1; solved(); } }
}
static int press(int kind, int arg)
{
    if ((kind == K_SKIP || kind == K_MENU || kind == K_AGAIN || kind == K_NEXT || kind == K_READY) && SDL_GetTicks() - task_at < 500) return 1;
    switch (kind) {
    case K_BACK:
        if (mode == MENU) return 0;
        if (mode == DEMO) { moving = 0; if (demo_go && !k.seen[k.game] && !R.task) R.on = 0; mode = MENU; hover = -1; store(); break; }
        if (mode == GOOD) { next_task(); if (mode == END) break; }
        mode = MENU; moving = 0; hover = -1; store(); break;
    case K_GAME: choose(arg); suono(SU_CLICK); break;
    case K_LEVEL: k.level = arg; suono(SU_CLICK); break;
    case K_GOON: go_on(); break;
    case K_START: case K_AGAIN: start(); break;
    case K_DEMO: demo(); demo_go = 0; break;
    case K_READY: demo_end(); break;
    case K_MENU: mode = MENU; break;
    case K_SKIP: if (mode == PLAY) { R.missed++; k.skipped[k.game] |= (Uint8)(1 << R.task); next_task(); } break;
    case K_NEXT: if (mode == GOOD) next_task(); break;
    case K_TURN: turn_piece(tg.sel, 1); break;
    case K_FLIP: flip_piece(tg.sel); break;
    case K_HELP: tangram_help(); if (tangram_done()) { tg.sel = -1; solved(); } break;
    case K_DONE: fence_done(); break;
    }
    return 1;
}
static int in_paper(int x, int y) { return SDL_PointInRect(&(SDL_Point){x, y}, &PAPER); }
static int cell_at(int x, int y, int near)      /* near: also a little outside, while dragging */
{
    int u = (int)floor((x - GX) / (double)Q), v = (int)floor((y - GY) / (double)Q);
    if (near) return SDL_clamp(v, 0, GH - 1) * GW + SDL_clamp(u, 0, GW - 1);
    return u < 0 || v < 0 || u >= GW || v >= GH ? -1 : v * GW + u;
}
static void paint_cell(int c, int on)
{
    if (c < 0 || fe.mine[c / GW][c % GW] == on) return;
    if (on && fe.wet[c / GW][c % GW]) { snprintf(info, sizeof info, "Nell’acqua il recinto non si può fare."); return; }
    fe.mine[c / GW][c % GW] = (Uint8)on; suono(SU_WOOD);
}
static void mouse_down(int x, int y, int button)
{
    if (mode != PLAY) return;
    if (k.game == TANGRAM) {
        int i = piece_at(x, y);
        if (i < 0) { if (button == SDL_BUTTON_LEFT) tg.sel = -1; return; }
        if (button == SDL_BUTTON_RIGHT) {
            tg.sel = i; draw();
            const Voce v[] = {{IC_GIRA, "Gira", "R", 1}, {IC_SPECCHIO, "Ribalta", "F", 1}};
            int what = menu_destro(x, y, v, 2);
            if (what == 0) turn_piece(i, 1); else if (what == 1) flip_piece(i);
            return;
        }
        if (button != SDL_BUTTON_LEFT) return;
        tg.sel = tg.drag = i; tg.hx = tg.p[i].x - x; tg.hy = tg.p[i].y - y; to_front(i); suono(SU_CLICK);
        return;
    }
    if (button != SDL_BUTTON_LEFT || !in_paper(x, y)) return;
    if (k.game == CUT) { ct.down = 1; ct.done = 0; moving = 0; ct.x0 = ct.x1 = x; ct.y0 = ct.y1 = y; }
    else if (k.game == ANGLES) { if (an.phase == 1) return; an.phase = 0; if (hypot(x - CX, y - CY) > 12) an.aim = SDL_clamp(atan2(CY - y, x - CX) * 180 / M_PI + (x < CX && y > CY ? 360 : 0), 0, 180); fire(); }
    else {
        int c = cell_at(x, y, 0);
        fe.cur = -1;
        if (c < 0) return;
        fe.down = 1;
        if (free_form()) { fe.paint = !fe.mine[c / GW][c % GW]; paint_cell(c, fe.paint); }
        else { fe.x0 = fe.x1 = c % GW; fe.y0 = fe.y1 = c / GW; rectangle(); suono(SU_WOOD); }
    }
}
static int mouse_move(int x, int y)
{
    if (mode != PLAY) return 0;
    if (k.game == TANGRAM && tg.drag >= 0) { tg.p[tg.drag].x = SDL_clamp(x + tg.hx, 30, 780); tg.p[tg.drag].y = SDL_clamp(y + tg.hy, 104, 466); return 1; }
    if (k.game == CUT && ct.down) { ct.x1 = SDL_clamp(x, PAPER.x, PAPER.x + PAPER.w - 1); ct.y1 = SDL_clamp(y, PAPER.y, PAPER.y + PAPER.h - 1); return 1; }
    if (k.game == ANGLES && an.phase != 1 && in_paper(x, y)) { if (hypot(x - CX, y - CY) < 12) return 0; if (an.phase == 2 && since() < .7) return 0; an.phase = 0; an.aim = SDL_clamp(atan2(CY - y, x - CX) * 180 / M_PI + (x < CX && y > CY ? 360 : 0), 0, 180); return 1; }
    if (k.game == FENCE && fe.down) {
        if (free_form()) { paint_cell(cell_at(x, y, 0), fe.paint); return 1; }
        int c = cell_at(x, y, 1);
        if (c % GW != fe.x1 || c / GW != fe.y1) { fe.x1 = c % GW; fe.y1 = c / GW; rectangle(); suono(SU_WOOD); return 1; }
    }
    return 0;
}
static void mouse_up(void)
{
    if (k.game == TANGRAM && tg.drag >= 0) {
        int i = tg.drag;
        tg.drag = -1;
        if (mode != PLAY) return;
        if (on_paper(tg.p[i])) snap(i);
        if (tangram_done()) { tg.sel = -1; solved(); }
    }
    if (k.game == CUT && ct.down) { if (mode == PLAY) cut_now(); ct.down = 0; }
    fe.down = 0;
}
static int key(SDL_KeyboardEvent *e)
{
    SDL_Keycode s = e->keysym.sym;
    if (kit_key(e)) return 1;
    int enter = !e->repeat && (s == SDLK_RETURN || s == SDLK_KP_ENTER), space = !e->repeat && s == SDLK_SPACE, dx = (s == SDLK_RIGHT) - (s == SDLK_LEFT), dy = (s == SDLK_DOWN) - (s == SDLK_UP);
    if (s == SDLK_ESCAPE) return e->repeat ? 1 : press(K_BACK, 0);
    if (mode == MENU) {
        if (dx) choose((k.game + dx + NGAME) % NGAME);
        if (dy) k.level = (k.level + dy + NLV) % NLV;
        if (enter) { if (R.on && R.level == k.level) go_on(); else start(); }
    } else if (mode == DEMO) { if (enter) press(K_READY, 0); }
    else if (mode == END) { if (enter) press(K_AGAIN, 0); }
    else if (mode == GOOD) { if (enter) press(K_NEXT, 0); }
    else if (k.game == TANGRAM) {
        if (s == SDLK_TAB && !e->repeat && tg.drag < 0) { tg.sel = (tg.sel + 1) % 7; to_front(tg.sel); }
        else if (space || s == SDLK_r) turn_piece(tg.sel, 1);
        else if (s == SDLK_f && !e->repeat) flip_piece(tg.sel);
        else if ((dx || dy) && tg.sel >= 0 && tg.drag < 0) {     /* half a square at a time; Invio lays it down */
            tg.p[tg.sel].x = SDL_clamp(tg.p[tg.sel].x + dx * TS / 2, 30, 780); tg.p[tg.sel].y = SDL_clamp(tg.p[tg.sel].y + dy * TS / 2, 104, 466);
        } else if (enter && tg.sel >= 0 && tg.drag < 0) { if (on_paper(tg.p[tg.sel])) snap(tg.sel); if (tangram_done()) { tg.sel = -1; solved(); } }
    } else if (k.game == CUT) {                 /* the line moves with the arrows: left and right turn it, up and down shift it */
        if (ct.down) return 1;
        if (dx || dy) {
            if (ct.done || hypot(ct.x1 - ct.x0, ct.y1 - ct.y0) < 20) { if (!ct.done) { ct.x0 = 274; ct.y0 = 116; ct.x1 = 274; ct.y1 = 456; } ct.done = 0; moving = 0; }
            double cx = (ct.x0 + ct.x1) / 2, cy = (ct.y0 + ct.y1) / 2, a = atan2(ct.y1 - ct.y0, ct.x1 - ct.x0) + dx * M_PI / 60;
            cx = SDL_clamp(cx - sin(a) * dy * 5, PAPER.x + 20, PAPER.x + PAPER.w - 20); cy = SDL_clamp(cy + cos(a) * dy * 5, PAPER.y + 20, PAPER.y + PAPER.h - 20);
            ct.x0 = cx - 170 * cos(a); ct.x1 = cx + 170 * cos(a); ct.y0 = cy - 170 * sin(a); ct.y1 = cy + 170 * sin(a);
        }
        if ((space || enter) && !ct.done && hypot(ct.x1 - ct.x0, ct.y1 - ct.y0) > 20) cut_now();
    } else if (k.game == ANGLES) {
        if ((dx || dy) && an.phase != 1) { an.phase = 0; an.aim = SDL_clamp(round(an.aim) - dx * 5 - dy, 0, 180); }
        if (space || enter) fire();
    } else {
        if (dx || dy) {
            if (fe.cur < 0) fe.cur = 3 * GW + 5; else fe.cur = (fe.cur / GW + dy + GH) % GH * GW + (fe.cur % GW + dx + GW) % GW;
            if (!free_form() && e->keysym.mod & KMOD_SHIFT && fe.x0 >= 0) { fe.x1 = fe.cur % GW; fe.y1 = fe.cur / GW; rectangle(); }
        }
        if (space && fe.cur >= 0) { if (free_form()) paint_cell(fe.cur, !fe.mine[fe.cur / GW][fe.cur % GW]); else { fe.x0 = fe.x1 = fe.cur % GW; fe.y0 = fe.y1 = fe.cur / GW; rectangle(); suono(SU_WOOD); } }
        if (enter) fence_done();
    }
    return 1;
}
static int at(int x, int y)
{
    for (int i = nitems - 1; i >= 0; i--) if (SDL_PointInRect(&(SDL_Point){x, y}, &items[i].r)) return i;
    return -1;
}

/* ---------------------------------------------------------------- the "?" */
/* the pointer cards */
static int my_cards(int x, int y)
{
    int i = at(x, y);
    if (i < 0) return 0;
    SDL_Rect r = items[i].r;
    switch (items[i].kind) {
    case K_BACK: return card_barra(r, mode == MENU ? "Esci" : "Indietro", NULL);
    case K_TURN: aiuto_card(r, NULL, "Gira", "Gira il pezzo scelto", "R"); return 1;
    case K_FLIP: aiuto_card(r, NULL, "Ribalta", "Come in uno specchio", "F"); return 1;
    case K_SKIP: aiuto_card(r, NULL, "Salta", "Passa a un’altra prova", NULL); return 1;
    }
    return 0;
}
static void help_tips(void)
{
    if (mode == MENU) {
        aiuto_example("geometria_es1 geometria_es2 geometria_es3", "Qui la geometria si fa con le mani: componi, taglia, mira e costruisci.");
        aiuto_item(K_GAME, -1, "Tangram|componi una figura con sette pezzi\nTaglia|dividi una figura con un taglio\nAngoli|colpisci la nave con i gradi\nRecinto|area e perimetro per le pecore");
        aiuto_item(K_LEVEL, -1, "Scegli quanto è difficile. I cerchietti gialli sono le stelle che hai già vinto.");
        aiuto_item(K_DEMO, -1, "Non sai come si gioca? Guarda un esempio.");
        aiuto_item(K_GOON, -1, "Riprende la partita lasciata a metà.");
        aiuto_item(K_START, -1, "Comincia una partita nuova.");
        aiuto_key("Destra, sinistra", "cambia gioco");
        aiuto_key("Su, giù", "cambia livello");
        aiuto_key("Invio", "gioca o continua");
        aiuto_key("Esc", "esce da Geometria");
        return;
    }
    if (mode == DEMO) return;
    if (mode == GOOD) { aiuto_item(K_NEXT, -1, "Guarda la risposta con calma, poi vai avanti."); aiuto_key("Invio", "avanti"); return; }
    if (mode == END) { aiuto_say("Tre stelle: tutte le prove, al massimo con un errore. Resta sempre il risultato migliore."); aiuto_key("Invio", "un’altra partita"); return; }
    if (k.game == TANGRAM) {
        aiuto_say(k.level == 3 ? "Costruisci sul foglio la figura del modello. Servono tutti e sette i pezzi." : "Copri tutta la sagoma con i sette pezzi, senza metterli uno sull’altro.");
        aiuto_area(502, 100, 290, 278, "Trascina i pezzi sul foglio. Quando sono vicini al posto giusto si attaccano.");
        aiuto_area(510, 386, 276, 80, k.level == 3 ? "@ic_gira Gira|gira il pezzo scelto\n@ic_specchio Ribalta|serve per il parallelogramma\n@ic_idea Aiuto|mostra le linee nel modello\n@ic_avanti Salta|passa a un’altra figura" : "@ic_gira Gira|gira il pezzo scelto\n@ic_specchio Ribalta|serve per il parallelogramma\n@ic_idea Aiuto|mette un pezzo al suo posto\n@ic_avanti Salta|passa a un’altra figura");
        aiuto_key("Trascina", "sposta un pezzo");
        aiuto_key("Tasto destro", "apre il menu del pezzo");
        aiuto_key("R", "gira il pezzo");
        aiuto_key("Tab", "sceglie un altro pezzo");
        aiuto_key("Frecce", "spostano il pezzo scelto");
        aiuto_key("Invio", "appoggia il pezzo scelto");
        aiuto_key("Spazio", "gira il pezzo scelto");
        aiuto_key("F", "ribalta il pezzo scelto");
    } else if (k.game == CUT) {
        aiuto_say(ct.goal ? "Taglia la figura con una linea sola. Conta quanto sono grandi le due parti, non la forma." : "Taglia con una linea sola: conta quali figure vengono fuori.");
        aiuto_area(PAPER.x, PAPER.y, PAPER.w, PAPER.h, "Premi da una parte, trascina fino all’altra e lascia. Se sbagli, taglia di nuovo.");
        if (ct.goal) aiuto_area(544, 112, 236, 126, "Sopra vedi che cosa devi fare, sotto che cosa è venuto.");
        aiuto_item(K_SKIP, -1, "Troppo difficile? Passa a un’altra prova.");
        aiuto_key("Trascina", "taglia la figura");
        aiuto_key("Destra, sinistra", "girano la linea");
        aiuto_key("Su, giù", "spostano la linea");
        aiuto_key("Spazio", "taglia dove sta la linea");
    } else if (k.game == ANGLES) {
        aiuto_say("Un angolo dice quanto si gira. Qui si parte da destra, 0 gradi, e si gira verso l’alto e poi a sinistra.");
        aiuto_area(PAPER.x, PAPER.y, PAPER.w, PAPER.h, "Muovi il mouse per girare il cannone, clicca per sparare.");
        aiuto_area(544, 112, 236, 126, "acuto|più piccolo di 90 gradi\nretto|90 gradi, come un foglio\nottuso|più grande di 90 gradi\npiatto|180 gradi, una linea dritta");
        aiuto_item(K_SKIP, -1, "Troppo difficile? Passa a un’altra nave.");
        aiuto_key("Muovi il mouse", "gira il cannone");
        aiuto_key("Clic", "spara");
        aiuto_key("Destra, sinistra", "girano di 5 gradi");
        aiuto_key("Su, giù", "girano di un grado");
        aiuto_key("Spazio", "spara");
    } else {
        aiuto_say("L’area è l’erba dentro il recinto: conta i quadretti. Il perimetro è lo steccato tutto intorno.");
        aiuto_area(PAPER.x, PAPER.y, PAPER.w, PAPER.h, free_form() ? "Clicca o trascina sui quadretti per metterli. Cliccali di nuovo per toglierli." : "Premi su un quadretto e trascina fino all’angolo opposto. Puoi rifarlo quante volte vuoi.");
        aiuto_area(544, 112, 236, 106, "Qui vedi com’è fatto il tuo recinto.");
        aiuto_item(K_DONE, -1, "Quando sei sicuro clicca qui: se è giusto, entrano le pecore.");
        aiuto_item(K_SKIP, -1, "Troppo difficile? Passa a un’altra prova.");
        aiuto_key(free_form() ? "Clic" : "Trascina", free_form() ? "mette o toglie un quadretto" : "fa il recinto");
        if (free_form()) aiuto_key("Trascina", "ne mette o toglie tanti");
        aiuto_key("Frecce", "scelgono un quadretto");
        aiuto_key("Spazio", free_form() ? "mette o toglie il quadretto" : "comincia il recinto da lì");
        if (!free_form()) aiuto_key("Maiusc + Frecce", "allargano il recinto");
        aiuto_key("Invio", "Fatto!");
    }
}

int main(void)
{
    kit_start("Geometria");
    aiuto_tell = help_tips; aiuto_cards = my_cards;
    srand((unsigned)time(NULL) ^ (unsigned)getpid() << 8);
    SDL_Surface *b = pic("bg_plain");
    plain = SDL_ConvertSurface(b, scr->format, 0);
    if (!plain) return 1;
    SDL_FreeSurface(b);
    SDL_SetSurfaceBlendMode(plain, SDL_BLENDMODE_NONE);
    home[0] = pic("b_esci"); home[1] = pic("b_esci_f"); back[0] = pic("b_indietro"); back[1] = pic("b_indietro_f");
    star[0] = pic("sistema_stella0"); star[1] = pic("sistema_stella1");
    backgrounds();
    load();
    printf("geometria ready after %u ms\n", SDL_GetTicks());
    fflush(stdout);
    draw();
    for (;;) {
        SDL_Event ev;
        int again = 0;
        if (SDL_WaitEventTimeout(&ev, moving ? 30 : 500)) do switch (ev.type) {
            case SDL_QUIT: if (mode == GOOD) next_task(); store(); return 0;
            case SDL_WINDOWEVENT: again = 1; break;
            case SDL_KEYDOWN: if (!key(&ev.key)) { store(); return 0; } again = 1; break;
            case SDL_MOUSEMOTION: {
                mx = ev.motion.x; my = ev.motion.y;
                int h = at(mx, my);
                if (h != hover) { hover = h; again = 1; }
                if ((tg.drag >= 0 || ct.down || fe.down) && !(ev.motion.state & SDL_BUTTON_LMASK)) { mouse_up(); again = 1; }
                again |= mouse_move(mx, my);
                break; }
            case SDL_MOUSEBUTTONDOWN: {
                mx = ev.button.x; my = ev.button.y;
                int i = at(mx, my);
                if (i < 0 || ev.button.button != SDL_BUTTON_LEFT) mouse_down(mx, my, ev.button.button);
                else if (!press(items[i].kind, items[i].arg)) { store(); return 0; }
                again = 1;
                draw();                         /* the buttons may have changed: later clicks must find the new ones */
                break; }
            case SDL_MOUSEBUTTONUP: if (ev.button.button == SDL_BUTTON_LEFT) { mouse_up(); again = 1; } break;
        } while (SDL_PollEvent(&ev));
        if (toast_end && SDL_GetTicks() > toast_end) { toast_end = 0; again = 1; }
        if (moving) {
            again = 1;
            if (mode == PLAY && k.game == ANGLES && an.phase == 1 && since() > .5) landed();
            else if (mode != DEMO && since() > (mode == GOOD && k.game == FENCE ? 5 : 1.6)) moving = 0;
        }
        if (again) {
            draw();
            int h = at(mx, my);
            if (h != hover) { hover = h; draw(); }
        }
    }
}
