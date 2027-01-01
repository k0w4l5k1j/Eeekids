/* Fumetti: comics in panels. A page has up to 6 panels; a panel is a background and up to 40 things on it
   (characters, objects, balloons, big words, pencil drawings) that can always be changed again.
   Everything is kept as numbers and drawn at the size that is needed: small on the page, big in the editor.
   A comic is saved as a picture of its first page, with the comic itself at the end (mark EEEFUM01);
   the other pages are pictures next to it, made again when they change. */
#include "kit.h"
#include "premi.h"
#include "comune.h"
#define MANO_SOLA
#include "immagini.h"

#define CX 120
#define CY 64
#define CW 560
#define CH 336
#define PW 800                                  /* a page */
#define PH 480
#define MAXPG 8
#define MAXPN 6
#define MAXO 40
#define TXT 120
#define HIST 24
#define PER 8
#define MARK "EEEFUM01"
#define FULL "Non riesco a salvare: forse il disco è pieno"
#define INK 0x21102f

enum { HERO, THING, BALLOON, SOUND, DRAWING, PICTURE, NKIND };        /* PICTURE: a work of another app; a: its place in pics[], n: its number */
enum { PARLA, PENSA, URLA, SUSSURRA, RACCONTA, NBAL };
enum { T_SPOSTA, T_HERO, T_THING, T_BALLOON, T_SOUND, T_PEN, T_RUBBER, T_BACK, NTOOL };
enum { B_ESCI, B_ANNULLA, B_RIFAI, B_NUOVO, B_APRI, B_SALVA, B_INDIETRO, B_PRIMA, B_DOPO, NBTN };
enum { I_GIRA, I_COPIA, I_DAVANTI, I_DIETRO, I_CESTINO, I_LEGGI, I_IDEA, I_PIU, I_PAGINA, I_PIENO, NICON };
enum { PAGE, PANEL, PICK_HERO, PICK_THING, PICK_BALLOON, PICK_SOUND, PICK_BACK, IDEA, OPEN, READ };
enum { K_NONE, K_BTN, K_TOOL, K_COLOR, K_HERO, K_THING, K_BAL, K_WORD, K_SCENE, K_FACE, K_POSE, K_ACT, K_TSIZE, K_BURST, K_PSIZE, K_FILL, K_PANEL, K_LAYOUT,
       K_PAGE, K_ADD, K_DEL, K_READ, K_IDEA, K_DEMO, K_MORE, K_START, K_WORK, K_STEP, K_HOW, K_GO, K_MINE, K_COVER };

typedef struct {
    Uint8 kind, a, pose, face, flip, col, size, by_hand;        /* by_hand: 1 = the tail was moved, 2 = the balloon was moved; a: which character, object, balloon; for big words 1 = with a burst */
    float x, y, k, turn, w, tx, ty;             /* from the middle of the panel, in points of the page; w: how wide the words may be; tx,ty: the tail, from the balloon */
    Sint32 at, n;                               /* a drawing: its place in the pool */
    char t[TXT];
} Obj;
typedef struct { Uint8 bg, col, n, made; Obj o[MAXO]; } Panel;       /* made: the layout and place its things were sized for, 0 = none yet */
typedef struct { Uint8 layout, pad[3]; Panel p[MAXPN]; } Page;
typedef struct { Sint32 n; Page g[MAXPG]; } Comic;
typedef struct { Comic c; int pg, pn; } Step;   /* pn = -1: a change of the page itself */
typedef struct { SDL_Rect r; int kind, arg; } Item;
typedef Uint64 Key;

#define NHERO 14
static const char *HEROES[NHERO] = {"bambino", "bambina", "amico", "amica", "nonna", "eroina", "pirata", "maga", "astronauta", "gatto", "cane", "robot", "alieno", "drago"};
static const char *WHO[NHERO] = {"Un bambino", "Una bambina", "Un amico", "Un'amica", "Una nonna", "Una supereroina", "Un pirata", "Una maga", "Un astronauta", "Un gatto", "Un cane", "Un robot", "Un alieno", "Un drago"};
static const double HEAD[6][2] = {{60, 43}, {60, 43}, {60, 44}, {58, 43}, {67, 43}, {54, 59}};          /* as in art_fumetti.py */
#define HK (256 / 132.)
#define NPOSE 6
#define NFACE 8
static const char *POSES[NPOSE] = {"Sta in piedi", "Saluta", "Evviva!", "Indica", "Corre", "È seduto"};
static const char *FACES[NFACE] = {"Contento", "Ride", "Furbo", "Sorpreso", "Triste", "Arrabbiato", "Spaventato", "Dorme"};
#define NTHING 28
static const char *THINGS[NTHING] = {"fumetti_o_forziere", "fumetti_o_chiave", "fumetti_o_libro", "fumetti_o_lampadina", "fumetti_o_regalo", "fumetti_o_torta", "fumetti_o_gelato",
    "fumetti_o_telefono", "s_corona", "s_stella", "s_cuore", "s_fiore", "s_albero", "s_casa", "s_sole", "s_nuvola", "s_pianeta", "cartoni_p_ufo0", "cartoni_p_razzo0", "cartoni_p_auto0", "cartoni_p_palla0",
    "cartoni_p_dino0", "cartoni_p_fantasma0", "cartoni_p_uccello0", "cartoni_p_pesce0", "cartoni_p_farfalla0", "cartoni_p_cane0", "cartoni_p_botto2"};
#define NSCENE 14
#define NBACK 18
static const char *SCENES[NSCENE] = {"prato", "bosco", "spiaggia", "mare", "neve", "citta", "notte", "camera", "scuola", "castello", "caverna", "palco", "astronave", "spazio"};
static const char *BNAME[NBACK] = {"Prato", "Bosco", "Spiaggia", "Fondo del mare", "Montagna", "Città", "Città di notte", "Camera", "Scuola", "Castello", "Caverna", "Teatro", "Astronave", "Pianeta lontano", "Colore", "Raggi", "Velocità", "Puntini"};
static const char *WHERE[NSCENE] = {"in un prato", "nel bosco", "sulla spiaggia", "in fondo al mare", "in montagna", "in città", "in città, di notte", "nella sua camera", "a scuola", "davanti a un castello", "in una caverna", "a teatro", "su un'astronave", "su un pianeta lontano"};
#define NPLOT 18
static const char *PLOT[NPLOT] = {"trova una chiave misteriosa. Che cosa apre?", "sente un rumore strano. Chi è?", "perde la cosa più importante del mondo. Quale?", "incontra qualcuno che parla al contrario.",
    "scopre di poter volare, ma solo per dieci minuti.", "trova un forziere. Dentro c'è una sorpresa!", "deve preparare una festa in un'ora.", "si sveglia e tutto è diventato gigante.", "riceve una telefonata dal futuro.",
    "fa amicizia con un fantasma timido.", "partecipa a una gara molto strana.", "vede cadere una stella. E la stella parla!", "ha un superpotere buffo. Quale?", "si perde e chiede aiuto a un animale.",
    "scambia il corpo con il suo migliore amico.", "trova un uovo enorme. Che cosa nasce?", "deve consegnare un regalo. Ma a chi?", "legge un libro e finisce dentro la storia."};
#define NWORD 12
static const struct { const char *t; Uint8 col, burst; } WORDS[NWORD] = {{"BOOM!", 4, 1}, {"CRASH!", 5, 1}, {"SPLASH!", 9, 0}, {"SBAM!", 6, 1}, {"TOC TOC", 2, 0}, {"DRIIIN!", 10, 1}, {"ZZZ…", 8, 0}, {"GULP!", 7, 0}, {"WOW!", 11, 1}, {"ETCIÙ!", 13, 0}, {"AIUTO!", 4, 0}, {"", 6, 0}};
static const char *BNAMES[NBAL] = {"Parla", "Pensa", "Urla", "Sussurra", "Racconta"};
static const char *TOOL[NTOOL] = {"cartoni_t_sposta", "fumetti_t_personaggi", "fumetti_t_oggetti", "fumetti_t_balloon", "fumetti_t_rumori", "t_pennello", "t_gomma", "cartoni_t_sfondo"};
static const char *TNAME[NTOOL] = {"Sposta e cambia", "Personaggi", "Oggetti", "Fumetti con le parole", "Rumori e titoli", "Matita", "Gomma per la matita", "Sfondo"};
static const char *BTN[NBTN] = {"b_esci", "b_annulla", "b_rifai", "b_nuovo", "b_apri", "b_salva", "b_indietro", "b_prima", "b_dopo"};
static const char *ICON[NICON] = {"cartoni_i_gira", "cartoni_i_copia", "fumetti_i_davanti", "fumetti_i_dietro", "cartoni_i_cestino", "fumetti_i_leggi", "fumetti_i_idea", "fumetti_i_piu", "fumetti_i_pagina", "fumetti_i_pieno"};
#define NCOL 14
static const Uint32 COL[NCOL] = {0x1d1d2b, 0xffffff, 0x8a5a2b, 0x9aa0b4, 0xe23c36, 0xff7a3d, 0xffc52b, 0x34b257, 0x6fd3ff, 0x2f6df4, 0x8b5cf0, 0xff8fd0, 0xf6c9a4, 0x12b8a6};
static const int TPX[3] = {16, 21, 29};
static const double PEN[3] = {2, 5, 13};        /* on the screen */
#define NLAY 10
#define X0 14                                   /* the picture inside a panel: the page is 14 wide at the edge, 13 between panels */
#define FW 772
#define FH 452
#define HW 379
#define HH 219
#define TW 248
static const struct { int n; SDL_Rect r[MAXPN]; } LAY[NLAY] = {
    {1, {{X0, X0, FW, FH}}},
    {2, {{X0, X0, HW, FH}, {407, X0, HW, FH}}},
    {2, {{X0, X0, FW, HH}, {X0, 247, FW, HH}}},
    {3, {{X0, X0, HW, FH}, {407, X0, HW, HH}, {407, 247, HW, HH}}},
    {3, {{X0, X0, FW, HH}, {X0, 247, HW, HH}, {407, 247, HW, HH}}},
    {3, {{X0, X0, TW, FH}, {276, X0, TW, FH}, {538, X0, TW, FH}}},
    {4, {{X0, X0, HW, HH}, {407, X0, HW, HH}, {X0, 247, HW, HH}, {407, 247, HW, HH}}},
    {4, {{X0, X0, TW, HH}, {276, X0, 510, HH}, {X0, 247, 510, HH}, {538, 247, TW, HH}}},
    {5, {{X0, X0, HW, HH}, {407, X0, HW, HH}, {X0, 247, TW, HH}, {276, 247, TW, HH}, {538, 247, TW, HH}}},
    {6, {{X0, X0, TW, HH}, {276, X0, TW, HH}, {538, X0, TW, HH}, {X0, 247, TW, HH}, {276, 247, TW, HH}, {538, 247, TW, HH}}}};

static Comic C;                                 /* the comic now */
static Step hist[HIST];
static int low, now, high;
static Sint16 *pool;                            /* the lines of all drawings; only grows. A line: colour + 16 * filled, thickness * 8, points, then x and y * 4 */
static int npool, poolmax;
#define NPICS 16
#define PICMAX 640
typedef struct { SDL_Surface *s; Uint8 *png; Uint32 len; Sint32 id; } Pic;
static Pic pics[NPICS];                         /* the pictures of other apps in this comic: a copy, so the comic stays whole when the work goes away */
static int mode = PAGE, pg, pn, sel = -1, tool, pen = -1, psize = 1, pfill, color, caret, typing, page, demo, howread, rstep;
static int idea_who, idea_where, idea_what;
static enum { D_NONE, D_MOVE, D_TURN, D_WIDE, D_TAIL, D_PEN, D_RUB, D_SWAP } drag_is;
static int down, moved, edited, saved = 1, drafted, times, need = 2, swap_to = -1;     /* need: 1 = only the picture, 2 = everything */
static Uint32 changed_at;
static double sx, sy, lx, ly, ox, oy;
static char name[256];
static Key done[MAXPG];                         /* the pages as they are on the disk */
static Sint16 line_now[3 + 2 * 3000];

static SDL_Surface *tools[NTOOL], *btn[NBTN][2], *icon[NICON], *faces[NFACE], *facei[NFACE], *tile, *tile_h, *tile_on, *card, *card_f, *bg_plain, *minis[NSCENE], *things[NTHING], *thumbs[PER];
static SDL_Surface *canvas, *stage, *views[MAXPG], *small_page[MAXPG];
static Key viewkey[MAXPG][MAXPN + 1], smallkey[MAXPG], stagekey;
static Item items[90];
static int nitems, hover = -1;

static Uint32 *row(SDL_Surface *s, int y) { return (Uint32 *)((Uint8 *)s->pixels + y * s->pitch); }
static SDL_Surface *layer(int w, int h)
{
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!s) { fprintf(stderr, "no memory\n"); exit(1); }
    SDL_SetSurfaceBlendMode(s, SDL_BLENDMODE_NONE);
    SDL_FillRect(s, NULL, 0);
    return s;
}
/* t (colours already times its alpha) on top of b */
static Uint32 over(Uint32 b, Uint32 t)
{
    unsigned a = t >> 24, r = 256 - a - (a >> 7);
    if (a == 255) return t;
    if (!t) return b;
    return t + (((b & 0xff00ff) * r >> 8 & 0xff00ff) | ((b >> 8 & 0xff00ff) * r & 0xff00ff00));
}
static Uint32 thin(Uint32 c, unsigned a)        /* a full colour times alpha */
{
    unsigned m = a + (a >> 7);
    return a << 24 | ((c & 0xff00ff) * m >> 8 & 0xff00ff) | ((c & 0xff00) * m >> 8 & 0xff00);
}
static void times_alpha(SDL_Surface *s)
{
    for (int y = 0; y < s->h; y++) for (int x = 0; x < s->w; x++) { Uint32 *c = row(s, y) + x; *c = thin(*c, *c >> 24); }
}
static void lay(SDL_Surface *s, SDL_Surface *to, int x, int y)          /* such a picture on another one, inside its clip */
{
    SDL_Rect c;
    SDL_GetClipRect(to, &c);
    int x0 = SDL_max(c.x, x), y0 = SDL_max(c.y, y), x1 = SDL_min(c.x + c.w, x + s->w), y1 = SDL_min(c.y + c.h, y + s->h);
    for (int v = y0; v < y1; v++) {
        Uint32 *o = row(to, v), *p = row(s, v - y) - x;
        for (int u = x0; u < x1; u++) if (p[u]) o[u] = over(o[u], p[u]);
    }
}
static Key hash(Key h, const void *d, size_t n) { const Uint8 *p = d; while (n--) h = (h ^ *p++) * 0x100000001b3ull; return h; }
#define SEED 0xcbf29ce484222325ull

/* ---------------------------------------------------------------- smooth shapes: collected in a mask, then painted in one colour */
static Uint8 *mask;
static int mw, mh;
static void mask_new(int w, int h)
{
    static size_t room;
    size_t n = (size_t)w * (size_t)h;
    if (n > room) { free(mask); mask = malloc(n); room = n; if (!mask) { fprintf(stderr, "no memory\n"); exit(1); } }
    memset(mask, 0, n);
    mw = w; mh = h;
}
static void mask_piece(double ax, double ay, double bx, double by, double r)
{
    int x0 = SDL_max(0, (int)floor(SDL_min(ax, bx) - r - 1)), y0 = SDL_max(0, (int)floor(SDL_min(ay, by) - r - 1));
    int x1 = SDL_min(mw - 1, (int)ceil(SDL_max(ax, bx) + r + 1)), y1 = SDL_min(mh - 1, (int)ceil(SDL_max(ay, by) + r + 1));
    float dx = (float)(bx - ax), dy = (float)(by - ay), l2 = dx * dx + dy * dy, il = l2 > 0 ? 1 / l2 : 0;
    float ro = (float)(r + .5), ri = (float)SDL_max(0.0, r - .5), ro2 = ro * ro, ri2 = r > .5 ? ri * ri : -1;
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        float px = (float)(x + .5 - ax), py = (float)(y + .5 - ay), t = (px * dx + py * dy) * il;
        t = t < 0 ? 0 : t > 1 ? 1 : t;
        px -= t * dx; py -= t * dy;
        float d = px * px + py * py;
        if (d >= ro2) continue;
        int a = d <= ri2 ? 255 : (int)((ro - sqrtf(d)) * 255);
        Uint8 *m = mask + y * mw + x;
        if (a > *m) *m = (Uint8)SDL_min(a, 255);
    }
}
static void mask_line(double ax, double ay, double bx, double by, double r)
{
    int n = 1 + (int)(hypot(bx - ax, by - ay) / 14);
    for (int i = 0; i < n; i++) mask_piece(ax + (bx - ax) * i / n, ay + (by - ay) * i / n, ax + (bx - ax) * (i + 1) / n, ay + (by - ay) * (i + 1) / n, r);
}
static int upwards(const void *a, const void *b) { float d = *(const float *)a - *(const float *)b; return d > 0 ? 1 : d < 0 ? -1 : 0; }
static void mask_fill(double (*p)[2], int n)    /* the inside of an outline */
{
    static float acc[4100];
    double lo = 1e9, hi = -1e9;
    for (int i = 0; i < n; i++) { lo = SDL_min(lo, p[i][1]); hi = SDL_max(hi, p[i][1]); }
    for (int y = SDL_max(0, (int)floor(lo)); y <= SDL_min(mh - 1, (int)ceil(hi)); y++) {
        int any = 0;
        for (int k = 0; k < 4; k++) {
            float c[64], q = (float)(y + (k + .5) / 4);
            int m = 0;
            for (int i = 0; i < n && m < 64; i++) {
                double *a = p[i], *b = p[(i + 1) % n];
                if ((a[1] <= q) != (b[1] <= q)) c[m++] = (float)(a[0] + (q - a[1]) * (b[0] - a[0]) / (b[1] - a[1]));
            }
            qsort(c, m, sizeof *c, upwards);
            for (int i = 0; i + 1 < m; i += 2) {
                float l = SDL_max(0.f, c[i]), r = SDL_min((float)mw, c[i + 1]);
                if (r <= l) continue;
                if (!any) memset(acc, 0, (size_t)(mw + 1) * sizeof *acc);
                any = 1;
                for (int x = (int)l; x < r && x < mw; x++) acc[x] += SDL_min(r, x + 1.f) - SDL_max(l, (float)x);
            }
        }
        if (any) for (int x = 0; x < mw; x++) { int a = (int)(acc[x] * 63.75f + .5f); Uint8 *m = mask + y * mw + x; if (a > *m) *m = (Uint8)SDL_min(a, 255); }
    }
}
static void mask_paint(SDL_Surface *to, int x, int y, Uint32 c)
{
    SDL_Rect q;
    SDL_GetClipRect(to, &q);
    for (int v = SDL_max(0, q.y - y); v < mh && v + y < q.y + q.h; v++) {
        Uint32 *o = row(to, v + y) + x;
        Uint8 *m = mask + v * mw;
        for (int u = SDL_max(0, q.x - x); u < mw && u + x < q.x + q.w; u++) if (m[u]) o[u] = over(o[u], thin(c, m[u]));
    }
}

/* ---------------------------------------------------------------- pictures to turn and resize: kept in full size, 1/2, 1/4 and 1/8 */
typedef struct { Key key; Uint32 used; SDL_Surface *lev[4]; } Source;
#define NSRC 26
static Source sources[NSRC];
static Uint32 clock_now;
static Source *levels(Source *s, SDL_Surface *b)        /* b: normal colours; is freed */
{
    s->lev[0] = b;
    for (int l = 1; l < 4; l++) s->lev[l] = smaller(b, SDL_max(2, b->w >> l), SDL_max(2, b->h >> l));
    for (int l = 0; l < 4; l++) { if (!s->lev[l]) { fprintf(stderr, "no memory\n"); exit(1); } times_alpha(s->lev[l]); }
    return s;
}
static Source *place_for(Key k, int *found)
{
    Source *old = sources;
    for (int i = 0; i < NSRC; i++) {
        if (sources[i].key == k) { sources[i].used = ++clock_now; *found = 1; return &sources[i]; }
        if (sources[i].used < old->used) old = &sources[i];
    }
    for (int l = 0; l < 4; l++) { SDL_FreeSurface(old->lev[l]); old->lev[l] = NULL; }
    old->key = k; old->used = ++clock_now; *found = 0;
    return old;
}
static TTF_Font *fontpx(int px)
{
    static struct { int px; Uint32 used; TTF_Font *f; } F[14];
    int old = 0;
    px = SDL_clamp(px, 5, 160);
    for (int i = 0; i < 14; i++) { if (F[i].px == px) { F[i].used = ++clock_now; return F[i].f; } if (F[i].used < F[old].used) old = i; }
    if (F[old].f) TTF_CloseFont(F[old].f);
    F[old].px = px; F[old].used = ++clock_now;
    return F[old].f = font("Rubik-Bold", px);
}
static const char *shown_word(const Obj *o) { return *o->t ? o->t : "SCRIVI"; }
/* big words: letters that jump a little, with a thick dark edge, and a burst behind them */
static SDL_Surface *make_word(const Obj *o)
{
    const char *t = shown_word(o);
    TTF_Font *f = fontpx(72);
    int w = 0, h = 0, mx = o->a ? 70 : 14, my = o->a ? 56 : 18, x = mx, n = 0;
    TTF_SizeUTF8(f, t, &w, &h);
    w += (int)strlen(t) * 2;
    SDL_Surface *s = layer(w + 2 * mx, h + 2 * my);
    double cx = s->w / 2., cy = s->h / 2.;
    if (o->a) {
        double p[80][2];
        int m = SDL_clamp((int)((s->w + s->h) / 42) * 2, 16, 60);
        for (int i = 0; i < m; i++) { double a = i * 2 * M_PI / m + .1, r = i % 2 ? .74 : i % 4 ? .97 : .9; p[i][0] = cx + (cx - 7) * r * cos(a); p[i][1] = cy + (cy - 7) * r * sin(a); }
        mask_new(s->w, s->h);
        for (int i = 0; i < m; i++) mask_line(p[i][0], p[i][1], p[(i + 1) % m][0], p[(i + 1) % m][1], 4.5);
        mask_paint(s, 0, 0, INK);
        mask_new(s->w, s->h); mask_fill(p, m);
        mask_paint(s, 0, 0, o->col == 6 || o->col == 5 ? 0xe23c36 : o->col == 1 ? 0x8b5cf0 : 0xffd45c);
    }
    static const int JUMP[6] = {-4, 3, -1, 5, -5, 1};
    for (int pass = 0; pass < 2; pass++) for (x = mx, n = 0; t[n] || !n; ) {
        char c[8] = "";
        int l = 1, adv = 0;
        while ((t[n + l] & 0xC0) == 0x80 && l < 6) l++;
        memcpy(c, t + n, (size_t)l);
        TTF_SizeUTF8(f, c, &adv, NULL);
        Uint32 k = pass ? COL[o->col] : o->col ? INK : 0xffffff;
        SDL_Surface *g = *c == ' ' ? NULL : TTF_RenderUTF8_Blended(f, c, (SDL_Color){(Uint8)(k >> 16), (Uint8)(k >> 8), (Uint8)k, 255}), *q = g ? SDL_ConvertSurfaceFormat(g, SDL_PIXELFORMAT_ARGB8888, 0) : NULL;
        if (q) {
            int y = my + JUMP[(x / 7 + n) % 6];
            times_alpha(q);
            if (pass) lay(q, s, x, y);
            else for (int a = 0; a < 24; a++) lay(q, s, x + (int)lround(6.4 * cos(a * M_PI / 12)), y + (int)lround(6.4 * sin(a * M_PI / 12)) + (a % 2 ? 0 : 1));
        }
        SDL_FreeSurface(q); SDL_FreeSurface(g);
        x += adv + 2; n += l;
    }
    for (int y = 0; y < s->h; y++) for (int u = 0; u < s->w; u++) {        /* back to normal colours, as levels() wants them */
        Uint32 *c = row(s, y) + u, a = *c >> 24;
        if (a && a < 255) *c = a << 24 | SDL_min(255, (*c >> 16 & 255) * 255 / a) << 16 | SDL_min(255, (*c >> 8 & 255) * 255 / a) << 8 | SDL_min(255, (*c & 255) * 255 / a);
    }
    return s;
}
/* ---------------------------------------------------------------- pictures from other apps */
static void pic_drop(Pic *p) { SDL_FreeSurface(p->s); free(p->png); memset(p, 0, sizeof *p); }
static int pic_used(int a, int anywhere)        /* in the comic now, or also in a step that can come back */
{
    for (int h = anywhere ? low : now; h <= (anywhere ? high : now); h++) {
        const Comic *c = anywhere ? &hist[h % HIST].c : &C;
        for (int g = 0; g < c->n; g++) for (int i = 0; i < MAXPN; i++) for (int j = 0; j < c->g[g].p[i].n; j++) if (c->g[g].p[i].o[j].kind == PICTURE && c->g[g].p[i].o[j].a == a) return 1;
    }
    return 0;
}
static int pic_add(int a, Uint8 *png, Uint32 len)       /* keeps png; returns 0 when it is no good */
{
    SDL_RWops *f = SDL_RWFromConstMem(png, (int)len);
    SDL_Surface *b = f ? IMG_LoadPNG_RW(f) : NULL, *s = b ? SDL_ConvertSurfaceFormat(b, SDL_PIXELFORMAT_ARGB8888, 0) : NULL;
    if (f) SDL_RWclose(f);
    SDL_FreeSurface(b);
    if (!s || s->w < 2 || s->h < 2 || s->w > PICMAX || s->h > PICMAX) { SDL_FreeSurface(s); return 0; }
    pic_drop(&pics[a]);
    pics[a] = (Pic){s, png, len, (Sint32)(hash(SEED, png, len) & 0x3fffffff) + 1};
    return 1;
}
static int pic_from(SDL_Surface *s)             /* a picture (freed here) into pics[]; -1 = it can't be read, -2 = no more room */
{
    SDL_Surface *k = s && (s->w > PICMAX || s->h > PICMAX) ? smaller(s, PICMAX, PICMAX) : s;
    if (k != s) SDL_FreeSurface(s);
    if (!k) return -1;
    size_t room = (size_t)k->w * (size_t)k->h * 4 + (size_t)k->h + 70000;
    Uint8 *b = malloc(room);
    SDL_RWops *f = b ? SDL_RWFromMem(b, (int)room) : NULL;
    int ok = f && !IMG_SavePNG_RW(k, f, 0);
    Uint32 len = ok ? (Uint32)SDL_RWtell(f) : 0;
    if (f) SDL_RWclose(f);
    SDL_FreeSurface(k);
    if (!ok) { free(b); return -1; }
    Sint32 id = (Sint32)(hash(SEED, b, len) & 0x3fffffff) + 1;
    for (int i = 0; i < NPICS; i++) if (pics[i].s && pics[i].id == id) { free(b); return i; }
    for (int i = 0; i < NPICS; i++) if (!pics[i].s || (!pic_used(i, 1) && !pic_used(i, 0))) { if (pic_add(i, b, len)) return i; free(b); return -1; }
    free(b);
    return -2;
}
static int pic_take(const char *file) { return pic_from(prendi_ritagliato(file)); }
static Source *source(const Obj *o)
{
    char s[60];
    int found;
    Key k = hash(SEED, &o->kind, 2);
    if (o->kind == HERO) { k = hash(k, &o->pose, 2); snprintf(s, sizeof s, "fumetti_p_%s%d", HEROES[o->a], o->pose); }
    else if (o->kind == THING) snprintf(s, sizeof s, "%s", THINGS[o->a]);
    else if (o->kind == PICTURE) k = hash(k, &o->n, 4);
    else { k = hash(k, &o->col, 1); k = hash(k, o->t, strlen(o->t)); }
    Source *p = place_for(k, &found);
    if (found) return p;
    SDL_Surface *b = o->kind == SOUND ? make_word(o) : o->kind == PICTURE ? SDL_ConvertSurface(pics[o->a].s, pics[o->a].s->format, 0) : pic(s);
    if (!b) { fprintf(stderr, "no memory\n"); exit(1); }
    if (o->kind == HERO) put(faces[o->face], b, (int)lround((HEAD[o->pose][0] + 6) * HK) - 64, (int)lround((HEAD[o->pose][1] + 14) * HK) - 56);
    return levels(p, b);
}

/* ---------------------------------------------------------------- balloons */
typedef struct { int n, lh, s[14], l[14], w[14]; double hw, hh; } Geo;      /* the lines of text, and half the size of the balloon */
static void geo(const Obj *o, Geo *g)
{
    TTF_Font *f = fontpx(TPX[o->size]);
    int at = 0, len = (int)strlen(o->t), wide = 0, max = (int)SDL_max(30.f, o->w);
    char s[TXT];
    memset(g, 0, sizeof *g);
    g->lh = TPX[o->size] * 118 / 100;
    do {
        int end = at, fit = 0, cnt = 0, w = 0;
        while (o->t[end] && o->t[end] != '\n') end++;
        memcpy(s, o->t + at, (size_t)(end - at)); s[end - at] = 0;
        if (*s) TTF_MeasureUTF8(f, s, max, &w, &cnt);
        for (; cnt > 0 && s[fit]; cnt--) do fit++; while ((s[fit] & 0xC0) == 0x80);        /* letters to bytes */
        if (*s && !fit) do fit++; while ((s[fit] & 0xC0) == 0x80);
        int next = at + fit;
        if (next < end) {                       /* too long: break at the last space */
            int b = fit;
            while (b > 0 && s[b] != ' ') b--;
            if (b > 0) { fit = b; next = at + b + 1; }
        } else if (o->t[end] == '\n') next = end + 1;
        s[fit] = 0;
        w = 0; if (*s) TTF_SizeUTF8(f, s, &w, NULL);
        g->s[g->n] = at; g->l[g->n] = fit; g->w[g->n] = w; wide = SDL_max(wide, w);
        g->n++;
        if (next >= len) { if (len && o->t[len - 1] == '\n' && next == len && g->n < 14 && at < len) { g->s[g->n] = len; g->n++; } break; }
        at = next;
    } while (g->n < 14);
    double bw = wide / 2., bh = g->n * g->lh / 2.;
    if (o->a == RACCONTA) { g->hw = SDL_max(30, bw) + 11; g->hh = bh + 7; }
    else if (o->a == URLA) { g->hw = SDL_max(26, bw) * 1.2 + 30; g->hh = bh * 1.3 + 25; }
    else if (o->a == PENSA) { g->hw = SDL_max(26, bw) * 1.12 + 27; g->hh = bh * 1.2 + 23; }
    else { g->hw = SDL_max(24, bw) * 1.1 + 15; g->hh = bh * 1.14 + 10; }
}

typedef struct { Key key; Uint32 used; SDL_Surface *s; int x, y; } Sprite;     /* a thing as it is on the screen; x,y: from its middle to the corner */
#define NSPR 90
static Sprite sprites[NSPR];
static size_t sprite_bytes;
static void forget(Sprite *s) { if (s->s) sprite_bytes -= (size_t)s->s->pitch * (size_t)s->s->h; SDL_FreeSurface(s->s); memset(s, 0, sizeof *s); }
static Sprite *new_sprite(Key k, int x, int y, int w, int h)
{
    Sprite *old = NULL;
    w = SDL_clamp(w, 1, 2400); h = SDL_clamp(h, 1, 2400);
    size_t n = (size_t)w * (size_t)h * 4;
    for (;;) {
        old = sprites;
        int empty = 0;
        for (int i = 0; i < NSPR; i++) { if (!sprites[i].s) { old = &sprites[i]; empty = 1; break; } if (sprites[i].used < old->used) old = &sprites[i]; }
        if (empty && sprite_bytes + n < 28u << 20) break;
        if (empty) {                            /* a free place, but too much memory in use: let the oldest one go */
            Sprite *o = NULL;
            for (int i = 0; i < NSPR; i++) if (sprites[i].s && (!o || sprites[i].used < o->used)) o = &sprites[i];
            if (!o) break;
            forget(o);
        } else forget(old);
    }
    *old = (Sprite){k, ++clock_now, layer(w, h), x, y};
    sprite_bytes += (size_t)old->s->pitch * (size_t)h;
    return old;
}
static Sprite *draw_balloon(const Obj *o, double z, Key key)
{
    Geo g;
    double p[90][2], q[3][2], len = hypot(o->tx, o->ty), dx = len > 1 ? o->tx / len : 0, dy = len > 1 ? o->ty / len : 1;
    int n = 0, tail = o->a != RACCONTA;
    geo(o, &g);
    double hx = SDL_max(g.hw, tail ? fabs(o->tx) : 0) * z + 6 * z + 3, hy = SDL_max(g.hh, tail ? fabs(o->ty) : 0) * z + 6 * z + 3;
    Sprite *s = new_sprite(key, (int)-ceil(hx), (int)-ceil(hy), 2 * (int)ceil(hx), 2 * (int)ceil(hy));
    double cx = -s->x, cy = -s->y, r = SDL_max(1., 2.2 * z);
    if (o->a == RACCONTA) { double c[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}}; for (; n < 4; n++) { p[n][0] = cx + c[n][0] * g.hw * z; p[n][1] = cy + c[n][1] * g.hh * z; } }
    else if (o->a == URLA) {
        n = SDL_clamp((int)((g.hw + g.hh) / 13) * 2, 18, 64);
        for (int i = 0; i < n; i++) { double a = (i + .5) * 2 * M_PI / n, d = i % 2 ? 0 : i % 4 ? 1 : .55; p[i][0] = cx + cos(a) * (g.hw - 17 + 17 * d) * z; p[i][1] = cy + sin(a) * (g.hh - 17 + 17 * d) * z; }
    } else if (o->a == PENSA) for (n = 0; n < 60; n++) { double a = n * M_PI / 30; p[n][0] = cx + cos(a) * (g.hw - 11) * z; p[n][1] = cy + sin(a) * (g.hh - 11) * z; }
    else for (n = 0; n < 80; n++) {
        double a = n * M_PI / 40, c = cos(a), v = sin(a);
        p[n][0] = cx + copysign(pow(fabs(c), .72), c) * g.hw * z; p[n][1] = cy + copysign(pow(fabs(v), .72), v) * g.hh * z;
    }
    /* the tail starts inside, a little towards its end */
    double in = SDL_min(g.hw, g.hh) * .35, b = SDL_min(12, g.hh * .5);
    q[0][0] = cx + (dx * in - dy * b) * z; q[0][1] = cy + (dy * in + dx * b) * z;
    q[1][0] = cx + o->tx * z; q[1][1] = cy + o->ty * z;
    q[2][0] = cx + (dx * in + dy * b) * z; q[2][1] = cy + (dy * in - dx * b) * z;
    int blobs = SDL_clamp((int)((g.hw + g.hh) / 13), 9, 26);
    for (int pass = 0; pass < 2; pass++) {      /* first all of it a little bigger and dark, then the inside */
        mask_new(s->s->w, s->s->h);
        if (o->a == PENSA) {
            for (int i = 0; i < blobs; i++) { double a = (i + .3) * 2 * M_PI / blobs, x = cx + cos(a) * (g.hw - 14) * z, y = cy + sin(a) * (g.hh - 14) * z; mask_piece(x, y, x, y, (i % 2 ? 13 : 11) * z + (pass ? 0 : r)); }
            double e = 1 / SDL_max(hypot(dx / g.hw, dy / g.hh), 1e-6);       /* where the cloud ends in that direction */
            for (int i = 0; i < 3 && len > e; i++) { double d = e + (len - e) * (i + .8) / 3 - 1, x = cx + dx * d * z, y = cy + dy * d * z; mask_piece(x, y, x, y, (7 - 2 * i) * z + (pass ? 0 : r)); }
        } else {
            if (!pass) for (int i = 0; i < n; i++) if (o->a != SUSSURRA || i % 4 < 2) mask_line(p[i][0], p[i][1], p[(i + 1) % n][0], p[(i + 1) % n][1], r);
            if (tail) { if (pass) mask_fill(q, 3); else { mask_line(q[0][0], q[0][1], q[1][0], q[1][1], r); mask_line(q[2][0], q[2][1], q[1][0], q[1][1], r); } }
        }
        if (pass || o->a == PENSA) mask_fill(p, n);
        mask_paint(s->s, 0, 0, pass ? (o->a == RACCONTA ? COL[o->col] : 0xffffff) : o->a == SUSSURRA ? 0x7b7390 : INK);
    }
    Uint32 c = o->a == RACCONTA ? (o->col == 0 || o->col == 2 || o->col == 4 || o->col == 9 || o->col == 10 ? 0xffffff : INK) : o->col == 1 ? INK : COL[o->col];
    TTF_Font *f = fontpx((int)lround(TPX[o->size] * z));
    for (int i = 0; i < g.n; i++) {
        char t[TXT];
        snprintf(t, sizeof t, "%.*s", g.l[i], o->t + g.s[i]);
        SDL_Surface *a = *t ? TTF_RenderUTF8_Blended(f, t, (SDL_Color){(Uint8)(c >> 16), (Uint8)(c >> 8), (Uint8)c, 255}) : NULL, *b2 = a ? SDL_ConvertSurfaceFormat(a, SDL_PIXELFORMAT_ARGB8888, 0) : NULL;
        if (b2) { times_alpha(b2); lay(b2, s->s, (int)lround(cx - b2->w / 2.), (int)lround(cy + (i + .5 - g.n / 2.) * g.lh * z - b2->h / 2.)); }
        SDL_FreeSurface(b2); SDL_FreeSurface(a);
    }
    return s;
}

/* ---------------------------------------------------------------- drawings */
static int grow(int n)                          /* room for n more numbers in the pool; 0 when there is none */
{
    if (npool + n > poolmax) {
        int m = (npool + n) * 3 / 2 + 20000;
        Sint16 *q = realloc(pool, (size_t)m * sizeof *q);
        if (!q) return 0;
        pool = q; poolmax = m;
    }
    return 1;
}
static void drawing_box(const Obj *o, double b[4])      /* as drawn: left, top, right, bottom */
{
    b[0] = b[1] = 1e9; b[2] = b[3] = -1e9;
    for (const Sint16 *p = pool + o->at, *e = p + o->n; p < e; p += 3 + 2 * p[2]) for (int i = 0; i < p[2]; i++) {
        double x = p[3 + 2 * i] / 4., y = p[4 + 2 * i] / 4., r = p[1] / 8.;
        b[0] = SDL_min(b[0], x - r); b[1] = SDL_min(b[1], y - r); b[2] = SDL_max(b[2], x + r); b[3] = SDL_max(b[3], y + r);
    }
    if (b[0] > b[2]) b[0] = b[1] = b[2] = b[3] = 0;
}
static Sprite *draw_drawing(const Obj *o, double z, Key key)
{
    static double p[3000][2];
    double b[4], c = cos(o->turn) * o->k * z, v = sin(o->turn) * o->k * z, g = o->flip ? -1 : 1, x0 = 1e9, y0 = 1e9, x1 = -1e9, y1 = -1e9;
    drawing_box(o, b);
    for (int i = 0; i < 4; i++) {
        double x = b[i % 2 * 2] * g, y = b[1 + i / 2 * 2], u = x * c - y * v, w = x * v + y * c;
        x0 = SDL_min(x0, u); x1 = SDL_max(x1, u); y0 = SDL_min(y0, w); y1 = SDL_max(y1, w);
    }
    Sprite *s = new_sprite(key, (int)floor(x0) - 2, (int)floor(y0) - 2, (int)(x1 - x0) + 6, (int)(y1 - y0) + 6);
    for (const Sint16 *q = pool + o->at, *e = q + o->n; q < e; q += 3 + 2 * q[2]) {
        int n = SDL_min(q[2], 3000);
        double r = SDL_max(.6, q[1] / 8. * o->k * z), lx0 = 1e9, ly0 = 1e9, lx1 = -1e9, ly1 = -1e9;
        for (int i = 0; i < n; i++) {
            double x = q[3 + 2 * i] / 4. * g, y = q[4 + 2 * i] / 4.;
            p[i][0] = x * c - y * v - s->x; p[i][1] = x * v + y * c - s->y;
            lx0 = SDL_min(lx0, p[i][0]); lx1 = SDL_max(lx1, p[i][0]); ly0 = SDL_min(ly0, p[i][1]); ly1 = SDL_max(ly1, p[i][1]);
        }
        int mx = (int)floor(lx0 - r - 2), my = (int)floor(ly0 - r - 2);
        mask_new(SDL_clamp((int)(lx1 - lx0 + 2 * r) + 6, 1, 4096), SDL_clamp((int)(ly1 - ly0 + 2 * r) + 6, 1, 4096));
        for (int i = 0; i < n; i++) { p[i][0] -= mx; p[i][1] -= my; }
        for (int i = 0; i + 1 < SDL_max(n, 2); i++) mask_line(p[i][0], p[i][1], p[SDL_min(i + 1, n - 1)][0], p[SDL_min(i + 1, n - 1)][1], r);
        if (q[0] & 16 && n > 2) mask_fill(p, n);
        mask_paint(s->s, mx, my, COL[q[0] & 15]);
    }
    return s;
}

/* a thing at zoom z, from the cache or drawn now */
static Sprite *sprite(const Obj *o, double z)
{
    Key k = hash(SEED, &z, sizeof z);
    k = hash(k, o, 8);
    k = hash(k, &o->k, sizeof(float) * 5);      /* k, turn, w, tx, ty */
    k = hash(k, &o->at, 8);
    if (o->kind == BALLOON || o->kind == SOUND) k = hash(k, o->t, strlen(o->t));
    for (int i = 0; i < NSPR; i++) if (sprites[i].key == k && sprites[i].s) { sprites[i].used = ++clock_now; return &sprites[i]; }
    if (o->kind == BALLOON) return draw_balloon(o, z, k);
    if (o->kind == DRAWING) return draw_drawing(o, z, k);
    Source *src = source(o);
    double q = o->k * z, w0 = src->lev[0]->w * q, h0 = src->lev[0]->h * q, c = cos(o->turn), v = sin(o->turn), g = o->flip && o->kind != SOUND ? -1 : 1;
    int l = 0;
    while (l < 3 && src->lev[l + 1]->w >= w0) l++;
    SDL_Surface *s = src->lev[l];
    double hx = (w0 * fabs(c) + h0 * fabs(v)) / 2 + 1, hy = (w0 * fabs(v) + h0 * fabs(c)) / 2 + 1, ku = s->w / w0, kv = s->h / h0;
    Sprite *t = new_sprite(k, (int)-ceil(hx), (int)-ceil(hy), 2 * (int)ceil(hx), 2 * (int)ceil(hy));
    int du = (int)lround(c * ku * g * 65536), dv = (int)lround(-v * kv * 65536);
    for (int y = 0; y < t->s->h; y++) {
        Uint32 *o2 = row(t->s, y);
        double px = t->x + .5, py = y + t->y + .5;
        int u = (int)lround(((px * c + py * v) * ku * g + s->w / 2. - .5) * 65536), e = (int)lround(((py * c - px * v) * kv + s->h / 2. - .5) * 65536);
        for (int x = 0; x < t->s->w; x++, u += du, e += dv) {
            int a = u >> 16, b = e >> 16;
            if (a < 0 || b < 0 || a >= s->w - 1 || b >= s->h - 1) continue;
            unsigned f = (u >> 8) & 255, i = (e >> 8) & 255, m[4] = {(256 - f) * (256 - i) >> 8, f * (256 - i) >> 8, (256 - f) * i >> 8, f * i >> 8};
            Uint32 *r1 = row(s, b) + a, *r2 = row(s, b + 1) + a, p[4] = {r1[0], r1[1], r2[0], r2[1]}, rb = 0, ag = 0;
            if (!(p[0] | p[1] | p[2] | p[3])) continue;
            if (p[0] == p[1] && p[0] == p[2] && p[0] == p[3]) { o2[x] = p[0]; continue; }
            for (int j = 0; j < 4; j++) { rb += (p[j] & 0xff00ff) * m[j] >> 8 & 0xff00ff; ag += (p[j] >> 8 & 0xff00ff) * m[j] >> 8 & 0xff00ff; }
            o2[x] = rb | ag << 8;
        }
    }
    return t;
}

/* ---------------------------------------------------------------- backgrounds */
static SDL_Surface *backdrop(int bg, int col, int w, int h)
{
    static struct { int bg, col; Uint32 used; SDL_Surface *s; } B[10];
    static SDL_Surface *big;
    static int bigis = -1;
    int old = 0;
    if (bg < NSCENE) col = 0;
    for (int i = 0; i < 10; i++) {
        if (B[i].s && B[i].bg == bg && B[i].col == col && B[i].s->w == w && B[i].s->h == h) { B[i].used = ++clock_now; return B[i].s; }
        if (B[i].used < B[old].used) old = i;
    }
    SDL_FreeSurface(B[old].s);
    SDL_Surface *s = B[old].s = layer(w, h);
    B[old].bg = bg; B[old].col = col; B[old].used = ++clock_now;
    if (bg < NSCENE) {
        char n[60];
        snprintf(n, sizeof n, "fumetti_f_%s", SCENES[bg]);
        if (bigis != bg) { SDL_FreeSurface(big); big = pic(n); bigis = bg; }
        double k = SDL_min((double)big->w / w, (double)big->h / h), x0 = (big->w - w * k) / 2, y0 = (big->h - h * k) / 2;
        int m = k > 2.2 ? 3 : k > 1.15 ? 2 : 1;     /* how many points to mix, across and down */
        for (int y = 0; y < h; y++) {
            Uint32 *o = row(s, y);
            Uint32 *r[3];
            for (int j = 0; j < m; j++) r[j] = row(big, SDL_clamp((int)(y0 + (y + (j + .5) / m) * k), 0, big->h - 1));
            Uint32 fx = (Uint32)(x0 * 65536), step = (Uint32)(k * 65536 / m);
            fx += step / 2;
            for (int x = 0; x < w; x++) {
                unsigned a = 0, g = 0, b = 0;
                for (int i = 0; i < m; i++, fx += step) {
                    int u = SDL_min((int)(fx >> 16), big->w - 1);
                    for (int j = 0; j < m; j++) { Uint32 c = r[j][u]; a += c >> 16 & 255; g += c >> 8 & 255; b += c & 255; }
                }
                unsigned q = (unsigned)(m * m);
                o[x] = 0xff000000 | (a / q) << 16 | (g / q) << 8 | b / q;
            }
        }
        return s;
    }
    Uint32 c = 0xff000000 | COL[col], l = mix(c, col == 1 ? 0xd9d3ea : 0xffffff, col == 0 ? 60 : 130);
    SDL_FillRect(s, NULL, c);
    double u = SDL_min(w, h) / 220.;            /* the pattern grows with the picture */
    if (bg == NSCENE + 1) for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        float dx = x - w / 2.f, dy = y - h * .52f, r = sqrtf(dx * dx + dy * dy), a = sinf(atan2f(dy, dx) * 12) * r / 12 + .5f;
        if (a > 0) row(s, y)[x] = mix(c, l, a >= 1 ? 255 : (unsigned)(a * 255));
    }
    else if (bg == NSCENE + 2) {
        Uint32 seed = 7;
        mask_new(w, h);
        for (int i = 0; i < 46; i++) {
            seed = seed * 1103515245 + 12345; double y = (seed >> 16 & 1023) / 1023. * h, r = (.6 + (seed >> 8 & 3) * .8) * u;
            seed = seed * 1103515245 + 12345; double x = ((seed >> 16 & 1023) / 1023. * 1.3 - .3) * w, n = (.2 + (seed >> 8 & 255) / 512.) * w;
            mask_line(x, y, x + n, y, r);
        }
        mask_paint(s, 0, 0, l);
    } else if (bg == NSCENE + 3) {
        double d = 13 * u;
        mask_new(w, h);
        for (int j = 0; j * d / 2 < h + d; j++) for (double x = j % 2 ? d / 2 : 0; x < w + d; x += d) { double y = j * d / 2, r = d * .46 * SDL_min(1, y / h * 1.05); if (r > .5) mask_piece(x, y, x, y, r); }
        mask_paint(s, 0, 0, l);
    }
    return s;
}
static void render_panel(SDL_Surface *to, SDL_Rect r, const Panel *p, double z)
{
    SDL_Rect was, c;
    SDL_GetClipRect(to, &was);
    SDL_IntersectRect(&was, &r, &c);
    SDL_SetClipRect(to, &c);
    SDL_BlitSurface(backdrop(p->bg, p->col, r.w, r.h), NULL, to, &(SDL_Rect){r.x, r.y, 0, 0});
    for (int i = 0; i < p->n; i++) {
        Sprite *s = sprite(&p->o[i], z);
        lay(s->s, to, (int)lround(r.x + r.w / 2. + p->o[i].x * z) + s->x, (int)lround(r.y + r.h / 2. + p->o[i].y * z) + s->y);
    }
    SDL_SetClipRect(to, &was);
}
static SDL_Rect panel_at(int layout, int i, double z, int x, int y)
{
    SDL_Rect a = LAY[layout].r[i];
    int l = (int)lround(a.x * z), t = (int)lround(a.y * z);
    return (SDL_Rect){x + l, y + t, (int)lround((a.x + a.w) * z) - l, (int)lround((a.y + a.h) * z) - t};
}
static void render_frame(SDL_Surface *to, SDL_Rect r, double z) { int b = SDL_max(1, (int)lround(3 * z)); box(to, (SDL_Rect){r.x - b, r.y - b, r.w + 2 * b, r.h + 2 * b}, INK); }
static void render_page(SDL_Surface *to, int g, double z, int x, int y)
{
    box(to, (SDL_Rect){x, y, (int)lround(PW * z), (int)lround(PH * z)}, 0xffffff);
    for (int i = 0; i < LAY[C.g[g].layout].n; i++) {
        SDL_Rect r = panel_at(C.g[g].layout, i, z, x, y);
        render_frame(to, r, z);
        render_panel(to, r, &C.g[g].p[i], z);
    }
}
static Key panel_key(const Panel *p) { return hash(hash(SEED, p, 3), p->o, p->n * sizeof(Obj)); }
static Key page_key(const Page *g)
{
    Key k = hash(SEED, &g->layout, 1);
    for (int i = 0; i < LAY[g->layout].n; i++) { Key q = panel_key(&g->p[i]); k = hash(k, &q, sizeof q); }
    return k;
}
/* the page as shown in the page view, made again only where it changed */
#define VZ (CW / (double)PW)
static SDL_Surface *view_of(int g)
{
    Key l = C.g[g].layout + 1;
    if (!views[g]) views[g] = layer(CW, CH);
    if (viewkey[g][MAXPN] != l) { memset(viewkey[g], 0, sizeof viewkey[g]); SDL_FillRect(views[g], NULL, 0xffffffff); viewkey[g][MAXPN] = l; }
    for (int i = 0; i < LAY[C.g[g].layout].n; i++) {
        Key k = panel_key(&C.g[g].p[i]);
        if (viewkey[g][i] == k) continue;
        SDL_Rect r = panel_at(C.g[g].layout, i, VZ, 0, 0);
        render_frame(views[g], r, VZ);
        render_panel(views[g], r, &C.g[g].p[i], VZ);
        viewkey[g][i] = k;
    }
    return views[g];
}
static SDL_Surface *small_of(int g)
{
    Key k = page_key(&C.g[g]);
    if (!small_page[g] || smallkey[g] != k) { SDL_FreeSurface(small_page[g]); small_page[g] = smaller(view_of(g), 84, 51); smallkey[g] = k; }
    return small_page[g];
}

/* ---------------------------------------------------------------- the comic and its steps */
static Panel *P(void) { return &C.g[pg].p[pn]; }
static Obj *S(void) { return sel >= 0 && sel < P()->n ? &P()->o[sel] : NULL; }
static SDL_Rect R(void) { return LAY[C.g[pg].layout].r[pn]; }
static double Z(void) { SDL_Rect r = R(); return SDL_min((double)CW / r.w, (double)CH / r.h); }
static SDL_Rect where(void) { SDL_Rect r = R(); int w = (int)lround(r.w * Z()), h = (int)lround(r.h * Z()); return (SDL_Rect){CX + (CW - w) / 2, CY + (CH - h) / 2, w, h}; }
static int has_words(const Obj *o) { return o && (o->kind == BALLOON || o->kind == SOUND); }

static void changed(void) { edited = 1; saved = drafted = 0; changed_at = SDL_GetTicks(); }
static void half(const Obj *o, double *w, double *h);
static void keep_in(Obj *o, SDL_Rect r)         /* a balloon stays where it can be read */
{
    double w, h;
    half(o, &w, &h);
    if (2 * w < r.w - 8) o->x = (float)SDL_clamp(o->x, -r.w / 2. + w + 5, r.w / 2. - w - 5);
    if (2 * h < r.h - 8) o->y = (float)SDL_clamp(o->y, -r.h / 2. + h + 5, r.h / 2. - h - 5);
}
static void aim(Panel *p);
static void fit(Panel *p, int layout, int i)    /* in a panel of another shape everything becomes bigger or smaller with it */
{
    int m = layout * MAXPN + i + 1;
    if (p->made == m) return;
    SDL_Rect a = p->made ? LAY[(p->made - 1) / MAXPN].r[(p->made - 1) % MAXPN] : LAY[layout].r[i], b = LAY[layout].r[i];
    p->made = (Uint8)m;
    if (a.w == b.w && a.h == b.h) return;
    double u = (double)b.w / a.w, v = (double)b.h / a.h, k = sqrt(u * v);      /* going back gives the same as before */
    for (int j = 0; j < p->n; j++) {
        Obj *o = &p->o[j];
        double feet = o->kind == HERO ? 158 * o->k : 0;
        o->x = (float)(o->x * u);
        if (o->kind == BALLOON) { o->y = (float)(o->y * v); o->w = (float)SDL_clamp(o->w * u, 60, b.w * .9); o->tx = (float)(o->tx * u); o->ty = (float)(o->ty * v); keep_in(o, b); continue; }
        o->k = (float)(o->k * k);
        o->y = (float)(o->kind == HERO ? b.h / 2. - (a.h / 2. - o->y - feet) * k - feet * k : o->y * v);
    }
    aim(p);
}
static void fit_all(void) { for (int g = 0; g < C.n; g++) for (int i = 0; i < LAY[C.g[g].layout].n; i++) fit(&C.g[g].p[i], C.g[g].layout, i); }
static void commit(int of_page)                 /* after every finished change; does nothing when nothing changed */
{
    typing = 0;
    fit_all();
    if (!memcmp(&hist[now % HIST].c, &C, sizeof C)) return;
    high = ++now;
    if (high - low >= HIST) low++;
    hist[now % HIST].c = C; hist[now % HIST].pg = pg; hist[now % HIST].pn = of_page ? -1 : pn;
    changed();
}
static void unselect(void)
{
    Obj *o = mode == PAGE ? NULL : S();
    if (o && o->kind == SOUND && !*o->t) { memmove(o, o + 1, (size_t)(--P()->n - sel) * sizeof *o); memset(&P()->o[P()->n], 0, sizeof *o); }
    if (typing || o) commit(0);
    sel = -1;
}
static void undo_step(int d)
{
    if (down) return;
    unselect();
    if (now + d < low || now + d > high) return;
    Step *s = &hist[SDL_max(now, now + d) % HIST];
    int at = s->pg, was = s->pn;
    now += d;
    C = hist[now % HIST].c;
    pen = -1; sel = -1;
    pg = SDL_min(at, C.n - 1);
    if (was < 0) mode = PAGE;
    else if (mode != PAGE) pn = was;
    changed();
}
static void blank_panel(Panel *p) { memset(p, 0, sizeof *p); p->bg = NSCENE; p->col = 1; }
static void blank_page(Page *g, int layout) { memset(g, 0, sizeof *g); g->layout = (Uint8)layout; for (int i = 0; i < MAXPN; i++) blank_panel(&g->p[i]); }
static int is_blank(const Panel *p) { return !p->n && p->bg == NSCENE && p->col == 1; }
static void fresh(void)                         /* the steps start again from the comic as it is now */
{
    low = now = high = 0;
    fit_all();
    hist[0].c = C; hist[0].pg = 0; hist[0].pn = -1;
    pg = pn = 0; sel = pen = -1; mode = PAGE; tool = T_SPOSTA;
    typing = edited = drafted = 0; saved = 1; *name = 0; demo = 0;
    memset(done, 0, sizeof done);
}
static void blank(void)
{
    memset(&C, 0, sizeof C);
    C.n = 1;
    for (int i = 0; i < MAXPG; i++) blank_page(&C.g[i], 6);
    npool = 0;
    for (int i = 0; i < NPICS; i++) pic_drop(&pics[i]);
    for (int i = 0; i < NSPR; i++) forget(&sprites[i]);
    memset(viewkey, 0, sizeof viewkey); memset(smallkey, 0, sizeof smallkey); stagekey = 0;
    fresh();
}

/* ---------------------------------------------------------------- saving */
typedef struct { Uint8 *p; size_t n, max; int bad; } Buf;
static void add_bytes(Buf *b, const void *d, size_t n)
{
    if (b->bad || !n) return;
    if (b->n + n > b->max) {
        size_t m = (b->n + n) * 3 / 2 + 4096;
        Uint8 *q = realloc(b->p, m);
        if (!q) { b->bad = 1; return; }
        b->p = q; b->max = m;
    }
    memcpy(b->p + b->n, d, n); b->n += n;
}
typedef struct { Uint32 version, n, len; } Head;
static void page_file(char *out, size_t n, int g)       /* "Fumetto 1 pag 2.png" */
{
    char s[256];
    snprintf(s, sizeof s, "%s", name);
    nome_corto(s);
    snprintf(out, n, "%s pag %d.png", s, g + 1);
}
static int exists(const char *f) { char p[1024]; struct stat st; snprintf(p, sizeof p, "%s/%s", workdir, f); return !lstat(p, &st); }
static void new_name(void)                      /* a number that no page of an older comic uses */
{
    for (int i = 1, used = 1; used; i++) {
        char f[300];
        snprintf(name, sizeof name, "Fumetto %d.png", i);
        used = exists(name);
        for (int g = 1; g < MAXPG && !used; g++) { page_file(f, sizeof f, g); used = exists(f); }
    }
}
static int empty(void) { for (int g = 0; g < C.n; g++) for (int i = 0; i < LAY[C.g[g].layout].n; i++) if (!is_blank(&C.g[g].p[i])) return 0; return 1; }
static int unsaved(void) { return !saved && edited && !empty(); }
static SDL_Surface *first_page(void)
{
    static SDL_Surface *sheet;
    if (!sheet) sheet = SDL_CreateRGBSurfaceWithFormat(0, PW, PH, 32, SDL_PIXELFORMAT_XRGB8888);
    if (sheet) render_page(sheet, 0, 1, 0, 0);
    return sheet;
}
static int pack(Buf *b)                         /* the comic as bytes: pages, things and their lines; then the pictures (version 2) */
{
    Uint32 some = 0;
    for (int g = 0; g < C.n; g++) {
        Page *q = &C.g[g];
        add_bytes(b, &q->layout, 4);
        for (int i = 0; i < MAXPN; i++) {
            Panel *p = &q->p[i];
            add_bytes(b, p, 4);
            for (int j = 0; j < p->n; j++) { add_bytes(b, &p->o[j], sizeof(Obj)); if (p->o[j].kind == DRAWING) add_bytes(b, pool + p->o[j].at, (size_t)p->o[j].n * 2); }
        }
    }
    for (Uint32 i = 0; i < NPICS; i++) if (pics[i].s && pic_used((int)i, 0)) { some = 1; add_bytes(b, &i, 4); add_bytes(b, &pics[i].len, 4); add_bytes(b, pics[i].png, pics[i].len); }
    Head h = {1 + some, (Uint32)C.n, (Uint32)b->n};
    add_bytes(b, &h, sizeof h);
    if (b->bad) free(b->p);
    return !b->bad;
}
static int draft(void)                          /* not in "I miei lavori": only for a power cut or when the time is over */
{
    Buf b = {0};
    static SDL_Surface *s;                      /* nobody sees the picture of a draft: a tiny one is quick to make */
    if (saved || drafted) return 1;
    drafted = 1;
    if (!unsaved()) { bozza_via(); return 1; }
    if (!pack(&b)) return 0;
    if (!s) s = SDL_CreateRGBSurfaceWithFormat(0, 8, 8, 32, SDL_PIXELFORMAT_ARGB8888);
    int ok = s && bozza_salva(s, name, b.p, b.n, MARK);
    free(b.p);
    if (!ok) { drafted = 0; changed_at = SDL_GetTicks() + 20000; }
    return ok;
}
static int save(void)                           /* returns 0 when it could not be saved */
{
    Buf b = {0};
    SDL_Surface *sheet;
    Uint32 t = SDL_GetTicks();
    int made = 1;
    if (saved || !edited) return 1;
    if (!*name) new_name();
    if (!(sheet = first_page()) || !pack(&b)) return 0;
    char f[300];
    int ok = 1;
    for (int g = 1; g < C.n && ok; g++) {       /* the other pages first, so that the first one is the newest */
        Key k = page_key(&C.g[g]);
        if (done[g] == k) continue;
        render_page(sheet, g, 1, 0, 0);
        page_file(f, sizeof f, g);
        ok = save_png(sheet, f); made++;
        if (ok) done[g] = k;
    }
    if (!save_work(first_page(), name, b.p, b.n, MARK)) ok = 0;
    free(b.p);
    for (int g = C.n; g < MAXPG && ok; g++) { char p[1024]; page_file(f, sizeof f, g); done[g] = 0; snprintf(p, sizeof p, "%s/%s", workdir, f); unlink(p); }        /* pages that are no longer there */
    printf("saved %d pages, %d pictures, in %u ms\n", C.n, made, SDL_GetTicks() - t);
    fflush(stdout);
    if (ok) { saved = 1; fatto("fumetti"); bozza_via(); }
    return ok;
}
/* before another comic takes its place; returns 0 to stay here */
static int let_go(void)
{
    if (!unsaved()) { if (!saved) bozza_via(); return 1; }
    int a = chiedi_salva("Se salvi, ritrovi il fumetto in I miei lavori.");
    if (a == RESTA) return 0;
    if (a == SALVA) { if (save()) return 1; say(FULL); return 0; }
    bozza_via(); saved = 1;
    return 1;
}
static int is_comic(const char *n) { return is_picture(n) && work_data(n, NULL, 0, MARK); }

static float sane(float v, float lo, float hi) { return v >= lo ? v <= hi ? v : hi : lo; }       /* also when it is not a number */
static int read_comic(const Uint8 *d, size_t len, int n)        /* into C and the pool, never trusting the file */
{
    size_t at = 0;
    C.n = n;
    for (int g = 0; g < n; g++) {
        Page *q = &C.g[g];
        if (at + 4 > len) return 0;
        q->layout = d[at]; at += 4;
        if (q->layout >= NLAY) return 0;
        for (int i = 0; i < MAXPN; i++) {
            Panel *p = &q->p[i];
            if (at + 4 > len) return 0;
            p->bg = d[at]; p->col = d[at + 1]; p->n = d[at + 2]; p->made = d[at + 3]; at += 4;
            if (p->made && (p->made - 1) % MAXPN >= (p->made <= NLAY * MAXPN ? LAY[(p->made - 1) / MAXPN].n : 0)) p->made = 0;
            if (p->bg >= NBACK || p->col >= NCOL || p->n > MAXO) return 0;
            for (int j = 0; j < p->n; j++) {
                Obj *o = &p->o[j];
                if (at + sizeof *o > len) return 0;
                memcpy(o, d + at, sizeof *o); at += sizeof *o;
                static const int MOST[NKIND] = {NHERO, NTHING, NBAL, 2, 1, NPICS};
                if (o->kind >= NKIND || o->a >= MOST[o->kind] || o->pose >= NPOSE || o->face >= NFACE || o->col >= NCOL || o->size > 2) return 0;
                o->x = sane(o->x, -900, 900); o->y = sane(o->y, -900, 900); o->k = sane(o->k, .02f, 6); o->turn = sane(o->turn, -20, 20);
                o->w = sane(o->w, 30, 800); o->tx = sane(o->tx, -900, 900); o->ty = sane(o->ty, -900, 900);
                size_t l = strnlen(o->t, TXT - 1);
                memset(o->t + l, 0, TXT - l);
                if (o->kind != DRAWING) { o->at = o->n = 0; continue; }        /* a picture gets its number below */
                if (o->n < 5 || o->n > 40000 || at + (size_t)o->n * 2 > len || !grow(o->n)) return 0;
                memcpy(pool + npool, d + at, (size_t)o->n * 2); at += (size_t)o->n * 2;
                o->at = npool;
                Sint16 *s = pool + npool, *e = s + o->n;
                while (s < e) { if (e - s < 5 || s[2] < 1 || s[2] > 3000 || 3 + 2 * s[2] > e - s || (s[0] & 15) >= NCOL || s[1] < 1 || s[1] > 2000) return 0; s += 3 + 2 * s[2]; }
                double b[4];
                drawing_box(o, b);
                o->k = (float)SDL_min(o->k, 2000 / SDL_max(1, SDL_max(b[2] - b[0], b[3] - b[1])));
                npool += o->n;
            }
        }
    }
    while (at + 8 <= len) {                     /* the pictures */
        Uint32 i, l;
        memcpy(&i, d + at, 4); memcpy(&l, d + at + 4, 4); at += 8;
        if (i >= NPICS || l > len - at || l < 8) return 0;
        Uint8 *b = malloc(l);
        if (!b) return 0;
        memcpy(b, d + at, l); at += l;
        if (!pic_add((int)i, b, l)) { free(b); return 0; }
    }
    for (int g = 0; g < n; g++) for (int i = 0; i < MAXPN; i++) for (int j = 0; j < C.g[g].p[i].n; j++) {
        Obj *o = &C.g[g].p[i].o[j];
        if (o->kind == PICTURE && !pics[o->a].s) return 0;
        if (o->kind == PICTURE) o->n = pics[o->a].id;
    }
    return 1;
}
static void open_work(const char *n)
{
    char p[1024];
    Head h;
    snprintf(p, sizeof p, "%s/%s", workdir, n);
    int ok = work_data(n, &h, sizeof h, MARK) && h.version >= 1 && h.version <= 2 && h.n >= 1 && h.n <= MAXPG && h.len < 20u << 20;
    FILE *f = ok ? fopen(p, "rb") : NULL;
    Uint8 *d = f ? malloc(h.len + 1) : NULL;
    ok = d && !fseek(f, -8 - (long)sizeof h - (long)h.len, SEEK_END) && fread(d, 1, h.len, f) == h.len;
    if (f) fclose(f);
    blank();
    if (ok && !read_comic(d, h.len, (int)h.n)) { ok = 0; blank(); }
    free(d);
    if (!ok) { mode = OPEN; say("Non riesco ad aprire questo fumetto"); return; }
    fresh();
    snprintf(name, sizeof name, "%s", n);
    for (int g = 1; g < C.n; g++) { char q[300]; page_file(q, sizeof q, g); if (exists(q)) done[g] = page_key(&C.g[g]); }
    toast_end = 0;
}

/* ---------------------------------------------------------------- things on the panel */
static void half(const Obj *o, double *w, double *h)    /* half its size */
{
    if (o->kind == BALLOON) { Geo g; geo(o, &g); *w = g.hw; *h = g.hh; }
    else if (o->kind == HERO) { *w = 102 * o->k; *h = 158 * o->k; }
    else if (o->kind == DRAWING) { double b[4]; drawing_box(o, b); *w = (b[2] - b[0]) / 2 * o->k + 4; *h = (b[3] - b[1]) / 2 * o->k + 4; }
    else if (o->kind == PICTURE) { *w = pics[o->a].s->w * o->k / 2; *h = pics[o->a].s->h * o->k / 2; }
    else if (o->kind == SOUND) { Source *s = source(o); *w = s->lev[0]->w * o->k / 2; *h = s->lev[0]->h * o->k / 2; }
    else *w = *h = 150 * o->k;
}
static void head_of(const Obj *o, double *x, double *y, double *r)
{
    double u = ((HEAD[o->pose][0] + 6) * HK - 128) * o->k * (o->flip ? -1 : 1), v = ((HEAD[o->pose][1] + 14) * HK - 160) * o->k;
    *x = o->x + u * cos(o->turn) - v * sin(o->turn); *y = o->y + u * sin(o->turn) + v * cos(o->turn);
    *r = 30 * HK * o->k;
}
/* the tails that nobody moved by hand point at the nearest character */
static void aim(Panel *p)
{
    for (int i = 0; i < p->n; i++) {
        Obj *o = &p->o[i];
        double best = 1e9;
        if (o->kind != BALLOON || o->by_hand & 1) continue;
        Geo g;
        geo(o, &g);
        o->tx = -14; o->ty = (float)(g.hh + 26);
        for (int j = 0; j < p->n; j++) if (p->o[j].kind == HERO) {
            double x, y, r;
            head_of(&p->o[j], &x, &y, &r);
            double dx = o->x - x, dy = o->y - y, d = hypot(dx, dy);
            if (d >= best) continue;
            best = d;
            if (d < 1) continue;
            o->tx = (float)(-dx + dx / d * r * 1.12); o->ty = (float)(-dy + dy / d * r * 1.12);
        }
    }
}
static Obj *add_obj(int kind, int a)
{
    Panel *p = P();
    if (p->n >= MAXO) { say("Questa vignetta è piena"); return NULL; }
    Obj *o = &p->o[p->n];
    memset(o, 0, sizeof *o);
    o->kind = (Uint8)kind; o->a = (Uint8)a; o->k = 1; o->w = 150;
    sel = p->n++;
    pen = -1;
    return o;
}
static int add_hero(int a)
{
    SDL_Rect r = R();
    int n = 0;
    for (int i = 0; i < P()->n; i++) n += P()->o[i].kind == HERO;
    Obj *o = add_obj(HERO, a);
    if (!o) return 0;
    double h = SDL_min(r.h * .66, r.w * .7);
    o->k = (float)(h / 320);
    o->x = (float)(n % 3 == 0 ? -r.w * .22 : n % 3 == 1 ? r.w * .22 : 0); o->y = (float)(r.h / 2. - h / 2 + 2);
    o->flip = n % 3 == 1;
    aim(P());
    return 1;
}
static int add_thing(int a)
{
    SDL_Rect r = R();
    int n = P()->n;
    Obj *o = add_obj(THING, a);
    if (!o) return 0;
    double h = SDL_min(r.h, r.w) * (a >= 12 && a < 20 ? .5 : .36);
    o->k = (float)(h / 320); o->x = (float)((n % 5 - 2) * r.w * .08); o->y = (float)(a >= 14 && a < 18 ? -r.h * .25 : r.h * .22);
    return 1;
}
static void uncover(void)                       /* a picture that was the background goes away: another one comes */
{
    Obj *o = P()->o;
    SDL_Rect r = R();
    for (int i = 0; i < P()->n; i++) if (o[i].kind == PICTURE && o[i].pose == 1) { memmove(o + i, o + i + 1, (size_t)(--P()->n - i) * sizeof *o); sel = -1; return; }    /* pose 1: it was made the background */
    if (!P()->n || o->kind != PICTURE || o->x || o->y || o->turn || o->k * pics[o->a].s->w < r.w || o->k * pics[o->a].s->h < r.h) return;
    memmove(o, o + 1, (size_t)--P()->n * sizeof *o); sel = -1;
}
static void cover_panel(Obj *o);
static void take_picture(int under)             /* under: as the background */
{
    char n[256];
    if (P()->n >= MAXO) { say("Questa vignetta è piena"); return; }
    if (!scegli_lavoro(n, sizeof n, under ? (L_IMMAGINI & ~L_FUMETTO) | L_PRIMA : L_IMMAGINI & ~L_FUMETTO, under ? "Scegli lo sfondo" : "I miei lavori")) return;
    int a = pic_take(n);
    if (a < 0) { say(a == -1 ? "Non riesco ad aprire questo lavoro" : "Il fumetto ha già 16 immagini: è il massimo"); return; }
    SDL_Rect r = R();
    Obj *o = add_obj(PICTURE, a);
    o->n = pics[a].id;
    o->k = (float)SDL_min(.62 * r.w / pics[a].s->w, .62 * r.h / pics[a].s->h);
    if (under) { Obj t = *o; P()->n--; uncover(); P()->o[P()->n++] = t; sel = P()->n - 1; cover_panel(&P()->o[sel]); mode = PANEL; tool = T_SPOSTA; say("Spostalo e ingrandiscilo come vuoi, poi metti i personaggi"); return; }
    commit(0);
    say(MANO_DETTO);
}
static void cover_panel(Obj *o)                 /* as big as the whole panel, behind everything */
{
    SDL_Rect r = R();
    Obj t = *o;
    t.k = (float)SDL_max((r.w + 4.) / pics[o->a].s->w, (r.h + 4.) / pics[o->a].s->h);
    t.k = SDL_min(t.k, 6); t.x = t.y = t.turn = 0; t.pose = 1;
    memmove(P()->o + 1, P()->o, (size_t)sel * sizeof t);
    P()->o[0] = t; sel = 0;
    aim(P()); commit(0);
}
static int aimed(const Obj *b, double x, double y)       /* the character nearest to a balloon at x,y; -1 = nobody */
{
    int who = -1;
    double best = 1e9, u, v, r;
    (void)b;
    for (int i = 0; i < P()->n; i++) if (P()->o[i].kind == HERO) { head_of(&P()->o[i], &u, &v, &r); if (hypot(x - u, y - v) < best) { best = hypot(x - u, y - v); who = i; } }
    return who;
}
static double cover(const Obj *o, double x, double y)   /* how much of the heads and of the other balloons it would hide there */
{
    double w, h, a, b, u, v, r, sum = 0;
    half(o, &w, &h);
    for (int i = 0; i < P()->n; i++) {
        Obj *q = &P()->o[i];
        if (q == o || (q->kind != HERO && q->kind != BALLOON)) continue;
        if (q->kind == HERO) { head_of(q, &u, &v, &r); a = b = r * .95; } else { half(q, &a, &b); u = q->x; v = q->y; }
        double dx = SDL_min(x + w, u + a) - SDL_max(x - w, u - a), dy = SDL_min(y + h, v + b) - SDL_max(y - h, v - b);
        if (dx > 0 && dy > 0) sum += dx * dy;
    }
    return sum;
}
static void place(Obj *o, int who)              /* a balloon that nobody moved looks for a free place near its character */
{
    SDL_Rect r = R();
    double w, h, x, y, d, best = 1e18, bx = o->x, by = o->y;
    if (o->by_hand & 2) { keep_in(o, r); return; }
    if (o->x > -1000 && cover(o, o->x, o->y) < 1 && (o->a == RACCONTA || aimed(o, o->x, o->y) == who)) { keep_in(o, r); if (cover(o, o->x, o->y) < 1) return; }
    half(o, &w, &h);
    double mx = SDL_max(0, r.w / 2. - w - 5), my = SDL_max(0, r.h / 2. - h - 5);
    x = 0; y = -my;
    if (who >= 0 && o->a != RACCONTA) head_of(&P()->o[who], &x, &y, &d);
    else x = -mx;
    for (int j = 0; j < 8; j++) for (int i = 0; i < 13; i++) {
        double u = -mx + mx * i / 6, v = -my + 2 * my * j / 7, c = cover(o, u, v) * 40 + hypot(u - x, v - y) * 8 + (v + my) * 12;
        if (who >= 0 && o->a != RACCONTA && (aimed(o, u, v) != who || v > y)) c += 20000;
        if (c < best) { best = c; bx = u; by = v; }
    }
    o->x = (float)bx; o->y = (float)by;
}
static void grown(Obj *o, int who)               /* after typing: first a better place, then a wider balloon, then smaller letters */
{
    SDL_Rect r = R();
    if (o->a == RACCONTA) who = -1;
    place(o, who);
    if (o->by_hand & 2 || cover(o, o->x, o->y) < 60) return;
    if (o->w < r.w * .6) { o->w = r.w * .62f; place(o, who); }
    while (o->size && cover(o, o->x, o->y) >= 60) { o->size--; place(o, who); }
}
static int add_balloon(int a, const char *t)
{
    SDL_Rect r = R();
    Obj *who = S();
    int h = who && who->kind == HERO ? sel : -1;
    for (int i = P()->n - 1; i >= 0 && h < 0; i--) if (P()->o[i].kind == HERO) h = i;
    Obj *o = add_obj(BALLOON, a);
    if (!o) return 0;
    snprintf(o->t, TXT, "%s", t);
    o->size = r.w > 350; o->w = (float)SDL_clamp(r.w * (a == RACCONTA ? .8 : .46), 100, 330);
    o->col = a == RACCONTA ? 6 : 0;
    o->x = -2000; o->y = -2000;
    if (h >= 0 && a != RACCONTA) { double x, y, d; head_of(&P()->o[h], &x, &y, &d); o->x = (float)x; o->y = (float)y; } else h = -1;
    place(o, a == RACCONTA ? -1 : h);
    aim(P());
    caret = (int)strlen(o->t);
    return 1;
}
static int add_word(const char *t, int col, int burst)
{
    SDL_Rect r = R();
    Obj *o = add_obj(SOUND, burst);
    if (!o) return 0;
    o->col = (Uint8)col;
    snprintf(o->t, TXT, "%s", t);
    Source *s = source(o);
    o->k = (float)SDL_min(r.w * .55 / s->lev[0]->w, r.h * .4 / s->lev[0]->h); o->turn = burst ? -.12f : -.06f;
    o->x = (float)(r.w * .12); o->y = (float)(-r.h * .2);
    caret = (int)strlen(o->t);
    return 1;
}
static void remove_sel(void)
{
    Panel *p = P();
    if (!S()) return;
    memmove(&p->o[sel], &p->o[sel + 1], (size_t)(p->n - sel - 1) * sizeof(Obj));
    memset(&p->o[--p->n], 0, sizeof(Obj));
    sel = pen = -1;
    aim(p); commit(0);
}
/* ---------------------------------------------------------------- copy and paste: here with everything, in the other programs as a picture */
static struct { Panel p; int whole; Sint32 stamp[2]; Sint16 *q[MAXO]; Uint8 *png[MAXO]; Uint32 len[MAXO]; } kept;       /* whole: a panel, not one thing */
static void keep(const Obj *o, int n)
{
    for (int i = 0; i < MAXO; i++) { free(kept.q[i]); free(kept.png[i]); kept.q[i] = NULL; kept.png[i] = NULL; }
    kept.p.n = 0;
    for (int i = 0; i < n; i++) {
        int k = kept.p.n;
        if (o[i].kind == DRAWING) { if (!(kept.q[k] = malloc((size_t)o[i].n * 2 + 2))) continue; memcpy(kept.q[k], pool + o[i].at, (size_t)o[i].n * 2); }
        if (o[i].kind == PICTURE) { const Pic *c = &pics[o[i].a]; if (!(kept.png[k] = malloc(c->len))) continue; memcpy(kept.png[k], c->png, c->len); kept.len[k] = c->len; }
        kept.p.o[kept.p.n++] = o[i];
    }
}
static int put_kept(Panel *p, int i)            /* thing i of the copy at the end of p */
{
    Obj o = kept.p.o[i];
    if (p->n >= MAXO) { say("Questa vignetta è piena"); return 0; }
    if (o.kind == DRAWING) { if (!grow(o.n)) return 0; memcpy(pool + npool, kept.q[i], (size_t)o.n * 2); o.at = npool; npool += o.n; }
    if (o.kind == PICTURE) {
        SDL_RWops *f = SDL_RWFromConstMem(kept.png[i], (int)kept.len[i]);
        int a = -1;
        for (int j = 0; j < NPICS; j++) if (pics[j].s && pics[j].id == o.n) a = j;
        if (a < 0) { SDL_Surface *b = f ? IMG_LoadPNG_RW(f) : NULL; a = pic_from(b ? SDL_ConvertSurfaceFormat(b, SDL_PIXELFORMAT_ARGB8888, 0) : NULL); SDL_FreeSurface(b); }
        if (f) SDL_RWclose(f);
        if (a < 0) { say("Il fumetto ha già 16 immagini: è il massimo"); return 0; }
        o.a = (Uint8)a; o.n = pics[a].id;
    }
    p->o[p->n++] = o;
    return 1;
}
static int give(SDL_Surface *s)
{
    static Sint32 count;
    kept.stamp[0] = (Sint32)getpid(); kept.stamp[1] = ++count;
    return appunti_metti(s, kept.stamp, sizeof kept.stamp, "EEEFUMc1");
}
static int is_kept(void) { Sint32 t[2]; return kept.stamp[1] && appunti_miei(t, sizeof t, "EEEFUMc1") && t[0] == kept.stamp[0] && t[1] == kept.stamp[1]; }
static int copy_obj(void)
{
    double w, h;
    Obj *o = S();
    if (!o || (o->kind == SOUND && !*o->t)) return 0;
    keep(o, 1); kept.whole = 0;
    half(o, &w, &h);
    Sprite *q = sprite(o, SDL_clamp(200 / SDL_max(1, SDL_max(w, h)), .3, 4));
    SDL_Surface *c = SDL_ConvertSurface(q->s, q->s->format, 0);
    if (!c) return 0;
    colori_pieni(c);
    c = ritaglia(c, 0);
    int ok = give(c);
    SDL_FreeSurface(c);
    return ok;
}
static int copy_panel(const Panel *p, int layout, int i)
{
    double z = 480. / LAY[layout].r[i].w;
    SDL_Rect r = {0, 0, 480, (int)lround(LAY[layout].r[i].h * z)};
    if (r.h > 400) { z *= 400. / r.h; r.w = (int)lround(LAY[layout].r[i].w * z); r.h = 400; }
    SDL_Surface *s = layer(r.w, r.h);
    if (!s) return 0;
    render_panel(s, r, p, z);
    keep(p->o, p->n); kept.p.bg = p->bg; kept.p.col = p->col; kept.p.made = p->made; kept.whole = 1;
    int ok = give(s);
    SDL_FreeSurface(s);
    return ok;
}
static void paste_panel(void)                   /* a copied panel over this one; the steps bring the old one back */
{
    Panel *p = P();
    blank_panel(p);
    p->bg = kept.p.bg; p->col = kept.p.col; p->made = kept.p.made;
    for (int i = 0; i < kept.p.n; i++) put_kept(p, i);
    sel = -1; commit(mode == PAGE);
}
static void paste_here(double x, double y, int near)    /* near: a little beside where it was, otherwise the middle goes to x,y */
{
    SDL_Rect r = R();
    if (is_kept()) {
        if (kept.whole) { if (is_blank(P())) paste_panel(); else say("Una vignetta si incolla dalla pagina, con il tasto destro"); return; }
        unselect();
        if (!put_kept(P(), 0)) return;
        sel = P()->n - 1; pen = -1;
        Obj *o = S();
        if (near) { x = o->x + (o->x > 0 ? -28 : 28); y = o->y + (o->kind == HERO ? 0 : 18); }
        o->x = (float)SDL_clamp(x, -r.w / 2., r.w / 2.); o->y = (float)SDL_clamp(y, -r.h / 2., r.h / 2.);
        aim(P());
    } else {
        SDL_Surface *s = appunti_prendi();
        if (!s) { say("Prima copia qualcosa con Ctrl + C"); return; }
        if (P()->n >= MAXO) { SDL_FreeSurface(s); say("Questa vignetta è piena"); return; }
        int a = pic_from(s);
        if (a < 0) { say(a == -1 ? "Non riesco a incollare questa immagine" : "Il fumetto ha già 16 immagini: è il massimo"); return; }
        unselect();
        Obj *o = add_obj(PICTURE, a);
        o->n = pics[a].id;
        o->k = (float)SDL_min(.62 * r.w / pics[a].s->w, .62 * r.h / pics[a].s->h);
        if (!near) { o->x = (float)x; o->y = (float)y; }
    }
    tool = T_SPOSTA; if (has_words(S())) caret = (int)strlen(S()->t);
    commit(0);
}
enum { DO_COPY, DO_CUT, DO_PASTE, DO_MORE, DO_TURN, DO_FLIP, DO_FRONT, DO_BACK, DO_AWAY };
static void act(int a);
static void set_tool(int t);
static void doing(int k, double x, double y, int near)
{
    Obj *o = S();
    if (k != DO_PASTE && !o) { say(P()->n ? "Prima clicca una cosa della vignetta" : "Qui non c’è ancora niente"); return; }
    if (k == DO_COPY || k == DO_CUT) { commit(0); if (!copy_obj()) return; if (k == DO_CUT) remove_sel(); say(k == DO_CUT ? "Tagliato! Con Ctrl + V lo incolli" : "Copiato! Con Ctrl + V lo incolli, anche in altri programmi"); }
    else if (k == DO_PASTE) paste_here(x, y, near);
    else if (k == DO_TURN) { if (o->kind == BALLOON) { say("I fumetti restano diritti: trascina la coda"); return; } o->turn = (float)remainder(o->turn + M_PI / 4, 2 * M_PI); commit(0); }
    else act(k == DO_MORE ? 1 : k == DO_FLIP ? 0 : k == DO_FRONT ? 2 : k == DO_BACK ? 3 : 4);
}

static void to_panel(int mx, int my, double *x, double *y) { SDL_Rect w = where(); double z = Z(); *x = (mx + .5 - w.x - w.w / 2.) / z; *y = (my + .5 - w.y - w.h / 2.) / z; }
static void to_screen(double x, double y, double *mx, double *my) { SDL_Rect w = where(); double z = Z(); *mx = w.x + w.w / 2. + x * z; *my = w.y + w.h / 2. + y * z; }

static int hit(const Obj *o, int mx, int my)
{
    double x, y;
    Sprite *s = sprite(o, Z());
    to_screen(o->x, o->y, &x, &y);
    int u = mx - (int)lround(x) - s->x, v = my - (int)lround(y) - s->y, d = o->kind == DRAWING ? 8 : 3;
    for (int b = v - d; b <= v + d; b += 2) for (int a = u - d; a <= u + d; a += 2) if (a >= 0 && b >= 0 && a < s->s->w && b < s->s->h && row(s->s, b)[a] >> 24 > 60) return 1;
    return 0;
}
static void corner(const Obj *o, double *mx, double *my)        /* the yellow handle */
{
    double w, h;
    SDL_Rect q = where();
    half(o, &w, &h);
    double c = cos(o->turn), s = sin(o->turn);
    if (o->kind == BALLOON) { c = 1; s = 0; }
    to_screen(o->x + w * c - h * s, o->y + w * s + h * c, mx, my);
    *mx = SDL_clamp(*mx, q.x + 12, q.x + q.w - 12); *my = SDL_clamp(*my, q.y + 12, q.y + q.h - 12);
}
static Riquadro quad(const Obj *o)               /* its frame on the screen */
{
    double w, h, x, y, z = Z();
    half(o, &w, &h);
    to_screen(o->x, o->y, &x, &y);
    return (Riquadro){x, y, w * z, h * z, o->turn};
}
static void near(Obj *o)                        /* a part of it always stays in sight; a big picture can go far */
{
    double w = 0, h = 0;
    SDL_Rect r = R();
    if (o->kind == PICTURE) { half(o, &w, &h); w = r.w / 2. + w - 20; h = r.h / 2. + h - 20; } else { w = r.w * .62; h = r.h * .7; }
    o->x = (float)SDL_clamp(o->x, -w, w); o->y = (float)SDL_clamp(o->y, -h, h);
}
static void from_quad(Obj *o, const Riquadro *q, double k0, double k)
{
    double x, y;
    SDL_Rect w = where();
    double z = Z();
    x = (q->x - w.x - w.w / 2.) / z; y = (q->y - w.y - w.h / 2.) / z;
    o->x = (float)x; o->y = (float)y;
    o->k = (float)(k0 * k); o->turn = (float)q->turn;
    near(o);
}
static double most(void) { SDL_Rect r = R(); return SDL_max(1.1 * hypot(r.w, r.h), 60) * Z(); }
static double k_from;
static int in_frame(const Obj *o, int mx, int my)
{
    double w, h, px, py;
    to_panel(mx, my, &px, &py);
    half(o, &w, &h);
    px -= o->x; py -= o->y;
    double c = o->kind == BALLOON ? 1 : cos(o->turn), s = o->kind == BALLOON ? 0 : sin(o->turn);
    return fabs(px * c + py * s) < w + 4 && fabs(py * c - px * s) < h + 4;
}

static void centre(Obj *o)
{
    double b[4];
    drawing_box(o, b);                          /* x,y is always its middle */
    int cx = (int)lround((b[0] + b[2]) / 2) * 4, cy = (int)lround((b[1] + b[3]) / 2) * 4;
    for (Sint16 *q = pool + o->at, *e = q + o->n; q < e; q += 3 + 2 * q[2]) for (int i = 0; i < q[2]; i++) { q[3 + 2 * i] -= (Sint16)cx; q[4 + 2 * i] -= (Sint16)cy; }
    double x = cx / 4. * o->k * (o->flip ? -1 : 1), y = cy / 4. * o->k;
    o->x += (float)(x * cos(o->turn) - y * sin(o->turn)); o->y += (float)(x * sin(o->turn) + y * cos(o->turn));
}
/* a finished line becomes part of the drawing */
static void add_line(void)
{
    int n = line_now[2];
    Panel *p = P();
    Obj *o = pen >= 0 && pen < p->n && p->o[pen].kind == DRAWING && p->o[pen].n < 16000 && p->o[pen].k == 1 && !p->o[pen].turn && !p->o[pen].flip ? &p->o[pen] : NULL;
    if (!o) {
        o = add_obj(DRAWING, 0);
        sel = -1;
        if (!o) return;
        pen = p->n - 1;
    }
    int more = 3 + 2 * n, at = npool;
    if (!grow(o->n + more)) return;
    memcpy(pool + at, pool + o->at, (size_t)o->n * 2);
    memcpy(pool + at + o->n, line_now, (size_t)more * 2);
    for (int i = 0; i < n; i++) { pool[at + o->n + 3 + 2 * i] -= (Sint16)lround(o->x * 4); pool[at + o->n + 4 + 2 * i] -= (Sint16)lround(o->y * 4); }
    o->at = at; o->n += more; npool += o->n;
    centre(o);
    commit(0);
}
static int rub(double x, double y, double r)    /* takes away the pencil lines under the point */
{
    Panel *p = P();
    int any = 0;
    for (int i = p->n - 1; i >= 0; i--) {
        Obj *o = &p->o[i];
        if (o->kind != DRAWING) continue;
        double c = cos(o->turn), s = sin(o->turn), u = x - o->x, v = y - o->y, a = (u * c + v * s) / o->k * (o->flip ? -1 : 1), b = (v * c - u * s) / o->k;
        int at = npool, n = 0, less = 0;
        if (!grow(o->n)) return any;
        for (Sint16 *q = pool + o->at, *e = q + o->n; q < e; q += 3 + 2 * q[2]) {
            double best = 1e9;
            for (int k = 0; k < q[2]; k++) {
                int m = SDL_min(k + 1, q[2] - 1);
                double ax = q[3 + 2 * k] / 4., ay = q[4 + 2 * k] / 4., dx = q[3 + 2 * m] / 4. - ax, dy = q[4 + 2 * m] / 4. - ay, l = dx * dx + dy * dy, t = l > 0 ? SDL_clamp(((a - ax) * dx + (b - ay) * dy) / l, 0, 1) : 0;
                best = SDL_min(best, hypot(ax + t * dx - a, ay + t * dy - b));
            }
            if (best < q[1] / 8. + r / o->k) { less = 1; continue; }
            memcpy(pool + at + n, q, (size_t)(3 + 2 * q[2]) * 2); n += 3 + 2 * q[2];
        }
        if (!less) continue;
        any = 1;
        if (n) { o->at = at; o->n = n; npool += n; centre(o); }
        else { memmove(o, o + 1, (size_t)(--p->n - i) * sizeof *o); memset(&p->o[p->n], 0, sizeof *o); pen = -1; }
    }
    return any;
}

/* ---------------------------------------------------------------- the example */
static Obj *last(void) { return &P()->o[P()->n - 1]; }
static void hero(int a, int pose, int face, double x, int flip) { if (add_hero(a)) { Obj *o = last(); o->pose = (Uint8)pose; o->face = (Uint8)face; o->x = (float)x; o->flip = (Uint8)flip; } }
static void make_demo(void)
{
    blank();
    C.n = 2;
    blank_page(&C.g[0], 0); blank_page(&C.g[1], 6);
    pg = 0; pn = 0;
    P()->bg = 2; hero(6, 1, 0, -170, 0); hero(9, 2, 3, 150, 1); add_thing(0); last()->x = -10; last()->y = 150;
    add_word("IL TESORO", 6, 0); last()->x = 0; last()->y = -150; last()->turn = -.05f; last()->k = 1.05f;
    pg = 1; pn = 0;
    P()->bg = 2; hero(6, 3, 0, -90, 0); hero(9, 0, 3, 90, 1); sel = 0; add_balloon(PARLA, "Guarda! Un forziere!"); add_balloon(RACCONTA, "Un giorno, sulla spiaggia…"); last()->size = 0; last()->y = 92; last()->x = 60;
    pn = 1;
    P()->bg = NSCENE + 1; P()->col = 6; hero(9, 2, 6, -80, 0); add_balloon(URLA, "Non aprirlo!"); add_thing(0); last()->x = 95; last()->y = 50; last()->k = .36f;
    pn = 2;
    P()->bg = NSCENE + 1; P()->col = 8; add_thing(0); last()->x = 0; last()->y = 50; last()->k = .4f; add_word("CRIIIC…", 4, 1); last()->x = 0; last()->y = -52;
    pn = 3;
    P()->bg = 2; hero(6, 5, 1, -95, 0); hero(9, 2, 1, 95, 1); add_thing(5); last()->x = 5; last()->y = 62; last()->k = .3f; sel = 0; add_balloon(PARLA, "Una torta! Il miglior tesoro del mondo!");
    last()->size = 0; last()->x = 0; last()->y = -78;
    aim(P());
    fresh();
    demo = 1;
}

/* ---------------------------------------------------------------- the screen */
static void add(int kind, int arg, SDL_Rect r) { if (nitems < (int)SDL_arraysize(items)) items[nitems++] = (Item){r, kind, arg}; }
static int is_hover(void) { return hover == nitems; }
static void capsule(int x, int y, int w, int h, Uint32 c)
{
    double r = h / 2.;
    disc(scr, x + r - .5, y + r - .5, r, c); disc(scr, x + w - r - .5, y + r - .5, r, c);
    box(scr, (SDL_Rect){x + h / 2, y, w - h, h}, c);
}
static void button(int id, int x, int y, int on)
{
    SDL_SetSurfaceAlphaMod(btn[id][0], on ? 255 : 90);
    put(btn[id][on && is_hover()], scr, x - 8, y - 8);
    add(on ? K_BTN : K_NONE, id, (SDL_Rect){x, y, btn[id][0]->w - 16, 44});
}
static void pill(int x, int y, int w, int ic, const char *s, Uint32 c, int kind, int arg)
{
    int tw = 0;
    if (is_hover()) { capsule(x - 7, y - 7, w + 14, 58, c == SUN ? 0xffffff : SUN); capsule(x - 3, y - 3, w + 6, 50, NIGHT); }
    capsule(x, y, w, 44, c);
    TTF_SizeUTF8(f18, s, &tw, NULL);
    int full = tw + (ic >= 0 ? 30 + (*s ? 6 : 0) : 0), at = x + (w - full) / 2;
    if (ic >= 0) { put(icon[ic], scr, at - 2, y + 5); at += 36; }
    text(f18, s, at, y + 11, c == PLUM ? WHITE : DARK, 0, 0);
    add(kind, arg, (SDL_Rect){x, y, w, 44});
}
static void small_tile(int x, int y, int on) { put(on ? tile_on : is_hover() ? tile_h : tile, scr, x, y); }
static void edge(SDL_Rect r, int b, Uint32 c)
{
    box(scr, (SDL_Rect){r.x - b, r.y - b, r.w + 2 * b, b}, c); box(scr, (SDL_Rect){r.x - b, r.y + r.h, r.w + 2 * b, b}, c);
    box(scr, (SDL_Rect){r.x - b, r.y, b, r.h}, c); box(scr, (SDL_Rect){r.x + r.w, r.y, b, r.h}, c);
}

static void draw_frame(const Obj *o)            /* around the chosen thing, with its handles */
{
    double w, h, x, y, z = Z(), c = cos(o->turn), s = sin(o->turn);
    SDL_Rect q = where();
    if (o->kind != BALLOON) { Riquadro u = quad(o); mano_disegna(&u, q, PLUM, 1); return; }
    half(o, &w, &h);
    c = 1; s = 0;
    for (int e = 0; e < 4; e++) {
        int n = SDL_max(2, (int)((e % 2 ? h : w) * 2 * z / 12));
        for (int i = 0; i < n; i++) {
            double t = 2. * i / n - 1, u = (e == 0 ? t : e == 1 ? 1 : e == 2 ? -t : -1) * w, v = (e == 0 ? -1 : e == 1 ? t : e == 2 ? 1 : -t) * h;
            to_screen(o->x + u * c - v * s, o->y + u * s + v * c, &x, &y);
            if (x > q.x + 1 && y > q.y + 1 && x < q.x + q.w - 2 && y < q.y + q.h - 2) { disc(scr, x, y, 2.4, 0xffffff); disc(scr, x, y, 1.6, PLUM); }
        }
    }
    if (o->kind == BALLOON) {                   /* the text cursor, and the blue handle of the tail */
        Geo g;
        geo(o, &g);
        int l = 0, cw = 0;
        while (l < g.n - 1 && caret >= g.s[l + 1]) l++;
        char t[TXT];
        snprintf(t, sizeof t, "%.*s", SDL_clamp(caret - g.s[l], 0, g.l[l]), o->t + g.s[l]);
        if (*t) TTF_SizeUTF8(fontpx(TPX[o->size]), t, &cw, NULL);
        to_screen(o->x - g.w[l] / 2. + cw, o->y + (l - g.n / 2.) * g.lh, &x, &y);
        box(scr, (SDL_Rect){(int)lround(x), (int)lround(y + 1), 2, (int)(g.lh * z) - 2}, 0xe23c36);
        if (o->a != RACCONTA) {
            to_screen(o->x + o->tx, o->y + o->ty, &x, &y);
            disc(scr, x, y, 10, NIGHT); disc(scr, x, y, 7.5, 0x6fd3ff);
        }
    }
    corner(o, &x, &y);
    disc(scr, x, y, 11, NIGHT); disc(scr, x, y, 8.5, SUN);
}
static void show_panel(void)
{
    SDL_Rect w = where();
    box(scr, (SDL_Rect){CX - 4, CY - 2, CW + 8, CH + 4}, 0x210833);
    if (!canvas || canvas->w != w.w || canvas->h != w.h) { SDL_FreeSurface(canvas); canvas = layer(w.w, w.h); }
    render_panel(canvas, (SDL_Rect){0, 0, w.w, w.h}, P(), Z());
    put(canvas, scr, w.x, w.y);
    SDL_SetClipRect(scr, &w);
    if (S() && drag_is != D_PEN) draw_frame(S());
    SDL_SetClipRect(scr, NULL);
}

static void mini_layout(int l, int x, int y, Uint32 paper, Uint32 ink)          /* 36 x 22 */
{
    box(scr, (SDL_Rect){x, y, 36, 24}, paper);
    for (int i = 0; i < LAY[l].n; i++) {
        SDL_Rect a = LAY[l].r[i];
        int x0 = 2 + a.x * 32 / PW, y0 = 2 + a.y * 20 / PH, x1 = 2 + (a.x + a.w) * 32 / PW, y1 = 2 + (a.y + a.h) * 20 / PH;
        box(scr, (SDL_Rect){x + x0 + (x0 > 3), y + y0 + (y0 > 4), x1 - x0 - (x0 > 3), y1 - y0 - (y0 > 4)}, ink);
    }
}
static const char *title_of(void)
{
    static char s[256];
    snprintf(s, sizeof s, "%s", *name ? name : demo ? "Esempio" : "Fumetto nuovo");
    if (*name) nome_corto(s);
    return s;
}
static void draw_page(void)
{
    char s[60];
    SDL_FillRect(scr, NULL, rgb(scr, NIGHT));
    button(B_ESCI, 20, 10, 1);
    button(B_ANNULLA, 348, 10, now > low);
    button(B_RIFAI, 400, 10, now < high);
    button(B_NUOVO, 452, 10, 1);
    button(B_APRI, 570, 10, 1);
    button(B_SALVA, 672, 10, 1);
    text(f16, title_of(), 200, 22, WHITE, 0, 142);
    for (int i = 0; i < NLAY; i++) {
        int x = 10 + i % 2 * 52, y = CY + i / 2 * 55, on = i == C.g[pg].layout;
        small_tile(x, y, on);
        mini_layout(i, x + 4, y + 10, on ? NIGHT : 0xffffff, on ? SUN : MAUVE);
        add(K_LAYOUT, i, (SDL_Rect){x - 4, y - 5, 52, 55});
    }
    text(f15, "Vignette", 58, 346, LILAC, 1, 0);
    put(view_of(pg), scr, CX, CY);
    for (int i = 0; i < LAY[C.g[pg].layout].n; i++) {
        SDL_Rect r = panel_at(C.g[pg].layout, i, VZ, CX, CY);
        if (is_blank(&C.g[pg].p[i])) {
            int cx = r.x + r.w / 2, cy = r.y + r.h / 2;
            disc(scr, cx, cy - 8, 25, is_hover() ? SUN : CREAM); put(icon[I_PIU], scr, cx - 17, cy - 25);
            snprintf(s, sizeof s, "%d", i + 1);
            text(f16, s, r.x + 12, r.y + 6, (SDL_Color){154, 160, 180, 255}, 0, 0);
        }
        if (drag_is == D_SWAP && moved ? i == swap_to || i == pn : is_hover()) edge(r, 4, i == swap_to || !(drag_is == D_SWAP && moved) ? SUN : MAUVE);
        add(K_PANEL, i, r);
    }
    pill(690, 64, 102, I_LEGGI, "Leggi", SUN, K_READ, 0);
    pill(690, 122, 102, I_IDEA, "Idea", 0xffffff, K_IDEA, 0);
    pill(690, 180, 102, -1, "Esempio", PLUM, K_DEMO, 0);
    small_tile(694, 280, 0); put(icon[I_PAGINA], scr, 699, 285); add(K_ADD, 0, (SDL_Rect){690, 276, 52, 52});
    small_tile(744, 280, 0); put(icon[I_CESTINO], scr, 749, 285); add(K_DEL, 0, (SDL_Rect){742, 276, 52, 52});
    snprintf(s, sizeof s, "Pagina %d", pg + 1);
    text(f15, s, 741, 336, LILAC, 1, 0);
    box(scr, (SDL_Rect){0, 408, W, 72}, 0x210833);
    for (int i = 0; i < MAXPG; i++) {
        int x = 12 + i * 98, y = 420;
        if (i >= C.n) { box(scr, (SDL_Rect){x, y, 84, 50}, 0x2f1147); continue; }
        if (i == pg) edge((SDL_Rect){x, y, 84, 50}, 4, SUN); else if (is_hover()) edge((SDL_Rect){x, y, 84, 50}, 3, 0xffffff);
        SDL_Surface *t = small_of(i);
        if (t) put(t, scr, x, y);
        snprintf(s, sizeof s, "%d", i + 1);
        box(scr, (SDL_Rect){x, y + 32, 17, 18}, i == pg ? SUN : NIGHT);
        text(f15, s, x + 8, y + 32, i == pg ? DARK : WHITE, 1, 0);
        add(K_PAGE, i, (SDL_Rect){x - 6, y - 6, 97, 62});
    }
}

static void bar(void)                           /* below the panel: what can be changed */
{
    Obj *o = S();
    box(scr, (SDL_Rect){0, 404, W, 76}, 0x210833);
    if (!o) {
        if (tool == T_PEN) {
            for (int i = 0; i < 3; i++) {
                int x = 126 + i * 52;
                box(scr, (SDL_Rect){x, 416, 48, 52}, i == psize ? SUN : is_hover() ? MAUVE : PLUM);
                disc(scr, x + 23.5, 441.5, 3 + i * 4.5, i == psize ? NIGHT : 0xffffff);
                add(K_PSIZE, i, (SDL_Rect){x - 2, 412, 52, 60});
            }
            pill(300, 420, 138, I_PIENO, "Riempi", pfill ? SUN : PLUM, K_FILL, 0);
            text(f16, pfill ? "Fai un giro: si colora dentro" : "Disegna sulla vignetta", 456, 432, LILAC, 0, 330);
        } else text(f18, tool == T_RUBBER ? "Passa sulle righe a matita per toglierle" : P()->n ? "Clicca su una cosa per cambiarla" : "Scegli uno sfondo e un personaggio", CX + CW / 2, 431, LILAC, 1, 0);
        return;
    }
    if (o->kind == HERO) {
        for (int i = 0; i < NFACE; i++) {
            int x = 6 + i * 39;
            box(scr, (SDL_Rect){x, 418, 38, 48}, i == o->face ? SUN : is_hover() ? MAUVE : PLUM);
            put(facei[i], scr, x + 2, 425);
            add(K_FACE, i, (SDL_Rect){x, 408, 39, 68});
        }
        for (int i = 0; i < NPOSE; i++) {
            int x = 328 + i * 41;
            Obj p = *o;
            p.pose = (Uint8)i;
            box(scr, (SDL_Rect){x, 418, 40, 48}, i == o->pose ? SUN : is_hover() ? MAUVE : PLUM);
            lay(source(&p)->lev[3], scr, x + 4, 422);
            add(K_POSE, i, (SDL_Rect){x, 408, 41, 68});
        }
    } else if (o->kind == BALLOON) {
        for (int i = 0; i < NBAL; i++) {
            int x = 6 + i * 64;
            Obj b = {.kind = BALLOON, .a = (Uint8)i, .k = 1, .w = 60, .tx = -14, .ty = 38, .size = 0, .col = i == RACCONTA ? 6 : 0, .t = "Ah"};
            box(scr, (SDL_Rect){x, 414, 60, 56}, i == o->a ? SUN : is_hover() ? MAUVE : PLUM);
            Sprite *s = sprite(&b, i == URLA || i == PENSA ? .55 : .62);
            lay(s->s, scr, x + 30 + s->x, (i == RACCONTA ? 442 : 437) + s->y);
            add(K_BAL, i, (SDL_Rect){x - 2, 408, 64, 68});
        }
        for (int i = 0; i < 3; i++) {
            int x = 344 + i * 46, h = 0;
            TTF_Font *f = i == 0 ? f15 : i == 1 ? f20 : f28;
            box(scr, (SDL_Rect){x, 414, 43, 56}, i == o->size ? SUN : is_hover() ? MAUVE : PLUM);
            TTF_SizeUTF8(f, "A", NULL, &h);
            text(f, "A", x + 21, 442 - h / 2, i == o->size ? DARK : WHITE, 1, 0);
            add(K_TSIZE, i, (SDL_Rect){x - 2, 408, 46, 68});
        }
    } else if (o->kind == SOUND) {
        pill(12, 420, 118, -1, "Scoppio", o->a ? SUN : PLUM, K_BURST, 0);
        text(f16, "Scrivi con la tastiera, scegli un colore", 148, 432, LILAC, 0, 400);
    } else if (o->kind == PICTURE) {
        pill(12, 420, 176, -1, "Usa come sfondo", PLUM, K_COVER, 0);
        text(f16, "Angoli: misura. Verde: gira", 204, 432, LILAC, 0, 360);
    } else text(f16, "Gli angoli cambiano misura, il punto verde gira", 20, 432, LILAC, 0, 520);
    for (int i = 0; i < 5; i++) {
        int x = 582 + i * 43;
        box(scr, (SDL_Rect){x, 418, 40, 48}, is_hover() ? MAUVE : PLUM);
        put(icon[I_GIRA + i], scr, x + 3, 425);
        add(K_ACT, i, (SDL_Rect){x - 1, 408, 43, 68});
    }
}
static void draw_panel_mode(void)
{
    char s[60];
    SDL_FillRect(scr, NULL, rgb(scr, NIGHT));
    button(B_INDIETRO, 20, 10, 1);
    button(B_ANNULLA, 348, 10, now > low || typing);
    button(B_RIFAI, 400, 10, now < high);
    for (int k = 0; k <= NTOOL; k++) {          /* next to Sposta, as in Disegno and Cartoni: a picture from outside */
        int x = 10 + k % 2 * 52, y = CY + k / 2 * 51, i = k > 1 ? k - 1 : 0;
        small_tile(x, y, k != 1 && i == tool);
        if (k == 1) aiuto_icon(scr, IC_IMMAGINE, x + 7, y + 7, 30, 0xffffff); else put(tools[i], scr, x + 5, y + 5);
        add(k == 1 ? K_MINE : K_TOOL, k == 1 ? 1 : i, (SDL_Rect){x - 4, y - 4, 52, 51});
    }
    int n = LAY[C.g[pg].layout].n;
    if (n > 1) {
        button(B_PRIMA, 10, 318, pn > 0);
        button(B_DOPO, 62, 318, pn < n - 1);
    }
    snprintf(s, sizeof s, "Vignetta %d", pn + 1);
    text(f15, s, 58, 372, LILAC, 1, 0);
    for (int i = 0; i < NCOL; i++) {
        double x = 716 + i % 2 * 50, y = CY + 22 + i / 2 * 47;
        Obj *o = S();
        int is = i == (o && has_words(o) ? o->col : o ? -1 : tool == T_SPOSTA && P()->bg >= NSCENE ? P()->col : color);
        if (is) { disc(scr, x, y, 22, SUN); disc(scr, x, y, 19, NIGHT); }
        else if (is_hover()) disc(scr, x, y, 20, 0xffffff);
        disc(scr, x, y, is ? 16 : 17.5, COL[i]);
        add(K_COLOR, i, (SDL_Rect){(int)x - 25, (int)y - 23, 50, 47});
    }
    show_panel();
    bar();
    const char *t = title_of();
    text(f18, t, 204, 21, WHITE, 0, 138);
    button(B_SALVA, 672, 10, 1);
}

static void draw_picker(void)
{
    SDL_Rect p = {CX + 2, CY + 4, CW - 4, CH - 8};
    char s[60];
    if (mode == PICK_BALLOON) { p.y = CY + 50; p.h = 190; }
    if (mode == PICK_HERO) { p.y = CY + 40; p.h = 250; }
    box(scr, p, NIGHT);
    edge((SDL_Rect){p.x + 3, p.y + 3, p.w - 6, p.h - 6}, 3, MAUVE);
    int mid = p.x + p.w / 2, y0 = p.y + 14;
    Item *h = hover >= 0 && hover < nitems + 40 ? &items[hover] : NULL;       /* the same list as in the last drawing */
    static const char *TITLE[5] = {"Chi c'è nella vignetta?", "Scegli un oggetto", "Come parla?", "Rumori e titoli", "Dove siamo?"};
    snprintf(s, sizeof s, "%s", h && h->kind == K_SCENE ? BNAME[h->arg] : TITLE[mode - PICK_HERO]);
    if (mode == PICK_THING || mode == PICK_BACK) {
        text(f20, s, p.x + 20, y0, WHITE, 0, 0);
        SDL_Rect q = {p.x + p.w - 262, p.y + 8, 246, 34};
        capsule(q.x, q.y, q.w, q.h, is_hover() ? SUN : 0xffffff);
        text(f16, "I miei lavori", q.x + q.w / 2, q.y + 7, DARK, 1, 0);
        add(K_MINE, 0, q);
    } else text(f20, s, mid, y0, WHITE, 1, 0);
    if (mode == PICK_HERO) for (int i = 0; i < NHERO; i++) {
        int x = p.x + 16 + i % 7 * 75, y = p.y + 50 + i / 7 * 96;
        Obj o = {.kind = HERO, .a = (Uint8)i};
        box(scr, (SDL_Rect){x, y, 71, 90}, is_hover() ? MAUVE : PLUM);
        lay(source(&o)->lev[2], scr, x + 3, y + 5);
        add(K_HERO, i, (SDL_Rect){x, y, 75, 94});
    }
    if (mode == PICK_THING) for (int i = 0; i < NTHING; i++) {
        int x = p.x + 16 + i % 7 * 75, y = p.y + 46 + i / 7 * 69;
        if (!things[i]) { SDL_Surface *b = pic(THINGS[i]); things[i] = smaller(b, 58, 58); SDL_FreeSurface(b); }
        box(scr, (SDL_Rect){x, y, 71, 65}, is_hover() ? MAUVE : PLUM);
        put(things[i], scr, x + 6, y + 3);
        add(K_THING, i, (SDL_Rect){x, y, 75, 69});
    }
    if (mode == PICK_BALLOON) for (int i = 0; i < NBAL; i++) {
        int x = p.x + 13 + i * 107, y = p.y + 50;
        Obj b = {.kind = BALLOON, .a = (Uint8)i, .k = 1, .w = 80, .tx = -20, .ty = 46, .size = 0, .col = i == RACCONTA ? 6 : 0};
        snprintf(b.t, TXT, "%s", i == PARLA ? "Ciao!" : i == PENSA ? "Mmm…" : i == URLA ? "EHI!" : i == SUSSURRA ? "Psst…" : "Intanto…");
        box(scr, (SDL_Rect){x, y, 102, 122}, is_hover() ? MAUVE : PLUM);
        Sprite *q = sprite(&b, 1);
        lay(q->s, scr, x + 51 + q->x, y + 44 + q->y);
        text(f16, BNAMES[i], x + 51, y + 96, WHITE, 1, 0);
        add(K_BAL, i, (SDL_Rect){x, y, 107, 122});
    }
    if (mode == PICK_SOUND) for (int i = 0; i < NWORD; i++) {
        int x = p.x + 13 + i % 4 * 133, y = p.y + 50 + i / 4 * 90;
        Obj o = {.kind = SOUND, .a = WORDS[i].burst, .col = WORDS[i].col};
        snprintf(o.t, TXT, "%s", WORDS[i].t);
        box(scr, (SDL_Rect){x, y, 129, 86}, is_hover() ? MAUVE : PLUM);
        if (!*o.t) { text(f20, "Scrivi tu", x + 64, y + 30, (SDL_Color){255, 212, 92, 255}, 1, 0); }
        else {
            Source *q = source(&o);
            o.k = (float)SDL_min(118. / q->lev[0]->w, 76. / q->lev[0]->h);
            Sprite *b = sprite(&o, 1);
            lay(b->s, scr, x + 64 + b->x, y + 43 + b->y);
        }
        add(K_WORD, i, (SDL_Rect){x, y, 133, 90});
    }
    if (mode == PICK_BACK) for (int i = 0; i < NBACK; i++) {
        int x = p.x + 14 + i % 6 * 89, y = p.y + 54 + i / 6 * 84;
        if (is_hover()) edge((SDL_Rect){x, y, 84, 70}, 3, SUN);
        if (i >= NSCENE || !minis[i]) put(backdrop(i, color == 1 && i > NSCENE ? 8 : color, 84, 70), scr, x, y);
        else { box(scr, (SDL_Rect){x, y, 84, 70}, PLUM); put(minis[i], scr, x, y + 7); }
        add(K_SCENE, i, (SDL_Rect){x, y, 89, 84});
    }
}
static void draw_idea(void)
{
    SDL_Rect p = {110, 76, 580, 316};
    char s[300];
    nitems = 0;                                 /* only its own buttons work */
    box(scr, p, NIGHT);
    edge((SDL_Rect){p.x + 3, p.y + 3, p.w - 6, p.h - 6}, 3, MAUVE);
    text(f28, "Un'idea per la storia", 400, p.y + 18, WHITE, 1, 0);
    Panel q;
    blank_panel(&q);
    q.bg = (Uint8)idea_where; q.n = 1;
    q.o[0] = (Obj){.kind = HERO, .a = (Uint8)idea_who, .pose = 1, .k = .5f, .y = 14};
    SDL_Rect r = {p.x + 28, p.y + 70, 200, 160};
    render_frame(scr, r, 1);
    render_panel(scr, r, &q, 1);
    snprintf(s, sizeof s, "%s, %s, %s", WHO[idea_who], WHERE[idea_where], PLOT[idea_what]);
    SDL_Surface *t = TTF_RenderUTF8_Blended_Wrapped(f20, s, WHITE, 300);
    if (t) put(t, scr, p.x + 254, p.y + 150 - t->h / 2);
    SDL_FreeSurface(t);
    pill(p.x + 28, p.y + 254, 170, I_IDEA, "Un'altra", 0xffffff, K_MORE, 0);
    pill(p.x + 212, p.y + 254, 130, -1, "Chiudi", PLUM, K_MORE, 1);
    pill(p.x + 356, p.y + 254, 196, -1, "Inizia così", SUN, K_START, 0);
}

static void thumb_page(void)
{
    char p[1024];
    for (int i = 0; i < PER; i++) {
        SDL_FreeSurface(thumbs[i]); thumbs[i] = NULL;
        if (page * PER + i >= nworks) continue;
        snprintf(p, sizeof p, "%s/%s", workdir, works[page * PER + i].name);
        SDL_Surface *s = IMG_Load(p), *c = s ? SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ARGB8888, 0) : NULL;
        if (c) thumbs[i] = smaller(c, 156, 108);
        SDL_FreeSurface(c); SDL_FreeSurface(s);
    }
}
static void draw_cards(void)
{
    char s[256];
    put(bg_plain, scr, 0, 0);
    button(B_INDIETRO, 20, 10, 1);
    text(f28, "I tuoi fumetti", 204, 14, WHITE, 0, 330);
    if (nworks > PER) {
        button(B_PRIMA, 600, 10, page > 0);
        button(B_DOPO, 736, 10, (page + 1) * PER < nworks);
        snprintf(s, sizeof s, "%d di %d", page + 1, (nworks + PER - 1) / PER);
        text(f18, s, 690, 21, WHITE, 1, 0);
    }
    if (!nworks) text(f20, "Qui troverai i fumetti che fai.", W / 2, 210, WHITE, 1, 0);
    for (int i = 0; i < PER && page * PER + i < nworks; i++) {
        int x = 24 + i % 4 * 192, y = 78 + i / 4 * 200, n = page * PER + i;
        SDL_Surface *t = thumbs[i];
        put(card, scr, x, y);
        if (is_hover()) put(card_f, scr, x - 8, y - 8);
        box(scr, (SDL_Rect){x + 8, y + 10, 160, 112}, CREAM);
        if (t) put(t, scr, x + 88 - t->w / 2, y + 66 - t->h / 2);
        snprintf(s, sizeof s, "%s", works[n].name);
        nome_corto(s);
        text(f18, s, x + 88, y + 136, DARK, 1, 160);
        add(K_WORK, n, (SDL_Rect){x, y, 176, 180});
    }
}

/* reading: whole pages, or one panel after the other as big as possible */
#define RW 672
#define RH 403
static int steps(void) { int n = 0; if (!howread) return C.n; for (int g = 0; g < C.n; g++) n += LAY[C.g[g].layout].n; return n; }
static void at_step(int k, int *g, int *i) { *g = k; *i = 0; if (howread) for (*g = 0, *i = k; *g < C.n - 1 && *i >= LAY[C.g[*g].layout].n; ++*g) *i -= LAY[C.g[*g].layout].n; }
static void draw_read(void)
{
    char s[40];
    int g, i, n = steps();
    rstep = SDL_clamp(rstep, 0, n - 1);
    at_step(rstep, &g, &i);
    SDL_FillRect(scr, NULL, rgb(scr, 0x140422));
    button(B_INDIETRO, 20, 10, 1);
    pill(300, 10, 112, -1, "Pagine", howread ? PLUM : 0xffffff, K_HOW, 0);
    pill(424, 10, 124, -1, "Vignette", howread ? 0xffffff : PLUM, K_HOW, 1);
    snprintf(s, sizeof s, "%d di %d", rstep + 1, n);
    text(f18, s, 776, 21, WHITE, 2, 0);
    Key k = howread ? panel_key(&C.g[g].p[i]) + (Key)(g * 8 + i + 1) * 31 : page_key(&C.g[g]) + (Key)g;
    if (!stage) stage = layer(RW, RH);
    if (stagekey != k) {
        SDL_FillRect(stage, NULL, 0xff140422);
        if (!howread) render_page(stage, g, RW / (double)PW, 0, 0);
        else {
            SDL_Rect a = LAY[C.g[g].layout].r[i];
            double z = SDL_min((RW - 8.) / a.w, (RH - 8.) / a.h);
            int w = (int)lround(a.w * z), h = (int)lround(a.h * z);
            SDL_Rect r = {(RW - w) / 2, (RH - h) / 2, w, h};
            box(stage, (SDL_Rect){r.x - 4, r.y - 4, w + 8, h + 8}, 0xffffff);
            render_panel(stage, r, &C.g[g].p[i], z);
        }
        stagekey = k;
    }
    put(stage, scr, 64, 68);
    add(K_STEP, 0, (SDL_Rect){64, 68, RW, RH});
    button(B_PRIMA, 10, 248, rstep > 0);
    button(B_DOPO, 746, 248, rstep < n - 1);
}

static void draw(void)
{
    if (!(scr = SDL_GetWindowSurface(win))) return;
    Uint32 t0 = SDL_GetTicks();
    int only = need == 1 && mode == PANEL;
    need = 0;
    if (only) {                                 /* while something is dragged: only the picture */
        SDL_Rect r = {CX - 4, CY - 2, CW + 8, CH + 4};
        show_panel();
        SDL_UpdateWindowSurfaceRects(win, &r, 1);
        if (times) { printf("drag %u ms\n", SDL_GetTicks() - t0); fflush(stdout); }
        return;
    }
    nitems = 0;
    if (mode == OPEN) draw_cards();
    else if (mode == READ) draw_read();
    else if (mode == PAGE || mode == IDEA) { draw_page(); if (mode == IDEA) draw_idea(); }
    else { draw_panel_mode(); if (mode != PANEL) draw_picker(); }
    draw_toast(W / 2, mode == OPEN || mode == READ ? 424 : 348);
    SDL_UpdateWindowSurface(win);
    if (times) { printf("draw %u ms\n", SDL_GetTicks() - t0); fflush(stdout); }
}

/* ---------------------------------------------------------------- pointer */
static int at(int x, int y)
{
    for (int i = nitems - 1; i >= 0; i--) if (SDL_PointInRect(&(SDL_Point){x, y}, &items[i].r)) return i;
    return -1;
}
static void pen_point(double x, double y)       /* one more point of the line, shown at once */
{
    int n = line_now[2];
    double z = Z(), a, b, c, d, r = line_now[1] / 8. * z;
    if (n >= 3000) return;
    line_now[3 + 2 * n] = (Sint16)lround(SDL_clamp(x, -900, 900) * 4); line_now[4 + 2 * n] = (Sint16)lround(SDL_clamp(y, -900, 900) * 4);
    line_now[2] = (Sint16)(n + 1);
    int m = n ? n - 1 : 0;
    to_screen(line_now[3 + 2 * m] / 4., line_now[4 + 2 * m] / 4., &a, &b);
    to_screen(line_now[3 + 2 * n] / 4., line_now[4 + 2 * n] / 4., &c, &d);
    if (!(scr = SDL_GetWindowSurface(win))) return;
    SDL_Rect q = where(), u = {(int)floor(SDL_min(a, c) - r - 2), (int)floor(SDL_min(b, d) - r - 2), (int)(fabs(a - c) + 2 * r) + 5, (int)(fabs(b - d) + 2 * r) + 5}, v;
    mask_new(u.w, u.h);
    mask_line(a - u.x, b - u.y, c - u.x, d - u.y, r);
    SDL_SetClipRect(scr, &q);
    mask_paint(scr, u.x, u.y, COL[line_now[0] & 15]);
    SDL_SetClipRect(scr, NULL);
    if (SDL_IntersectRect(&u, &q, &v)) SDL_UpdateWindowSurfaceRects(win, &v, 1);
}
static void press_panel(int mx, int my)
{
    double x, y, a, b;
    to_panel(mx, my, &x, &y);
    down = 1; moved = 0; sx = lx = x; sy = ly = y;
    toast_end = 0; need = 2;
    if (tool == T_PEN) {
        unselect();
        need = 0; draw();
        drag_is = D_PEN;
        line_now[0] = (Sint16)(color | (pfill ? 16 : 0)); line_now[1] = (Sint16)SDL_max(1, lround(PEN[psize] / Z() * 8)); line_now[2] = 0;
        pen_point(x, y);
        return;
    }
    if (tool == T_RUBBER) { unselect(); drag_is = D_RUB; moved = rub(x, y, 7 / Z()); return; }
    Obj *o = S();
    if (o) {
        if (o->kind == BALLOON && o->a != RACCONTA) { to_screen(o->x + o->tx, o->y + o->ty, &a, &b); if (hypot(mx - a, my - b) < 17) { drag_is = D_TAIL; ox = o->x + o->tx - x; oy = o->y + o->ty - y; return; } }
        if (o->kind != BALLOON) {
            Riquadro q = quad(o);
            int h = mano_su(&q, where(), mx, my);
            if (h > MANO_MUOVI) { drag_is = D_TURN; k_from = o->k; mano_prendi(&q, h, where(), mx, my); return; }
        } else corner(o, &a, &b);
        if (o->kind == BALLOON && hypot(mx - a, my - b) < 20) {
            drag_is = D_WIDE;
            to_panel((int)a, (int)b, &ox, &oy); ox -= x; oy -= y;
            return;
        }
    }
    int found = -1;
    for (int i = P()->n - 1; i >= 0 && found < 0; i--) if (hit(&P()->o[i], mx, my)) found = i;
    if (found < 0 && o && in_frame(o, mx, my)) found = sel;
    if (found != sel) {
        int n = P()->n, was = sel;
        unselect();
        if (P()->n < n && found > was) found--;
        sel = found;
        if (has_words(S())) caret = (int)strlen(S()->t);
    }
    if (sel < 0) { drag_is = D_NONE; down = 0; return; }
    drag_is = D_MOVE; ox = S()->x - x; oy = S()->y - y;
}
static void drag(int mx, int my)
{
    double x, y;
    if (drag_is == D_SWAP) {
        if (!moved && hypot(mx - sx, my - sy) < 8) return;
        int i = at(mx, my), t = i >= 0 && items[i].kind == K_PANEL ? items[i].arg : -1;
        if (!moved || t != swap_to) need = 2;
        moved = 1; swap_to = t;
        return;
    }
    to_panel(mx, my, &x, &y);
    Obj *o = S();
    SDL_Rect r = R();
    if (drag_is == D_PEN) { if (hypot(x - lx, y - ly) * Z() < 2) return; pen_point(x, y); lx = x; ly = y; return; }
    if (drag_is == D_RUB) {
        int n = 1 + (int)(hypot(x - lx, y - ly) * Z() / 8);
        for (int i = 1; i <= n; i++) if (rub(lx + (x - lx) * i / n, ly + (y - ly) * i / n, 7 / Z())) { moved = 1; need = SDL_max(need, 1); }
        lx = x; ly = y;
        return;
    }
    if (!o || (!moved && hypot(x - sx, y - sy) * Z() < 4)) return;
    moved = 1; need = SDL_max(need, 1);
    if (drag_is == D_MOVE) {
        o->x = (float)(x + ox); o->y = (float)(y + oy); near(o);
        if (o->kind == BALLOON) o->by_hand |= 2;
        aim(P());
    } else if (drag_is == D_TAIL) { o->tx = (float)SDL_clamp(x + ox - o->x, -r.w, r.w); o->ty = (float)SDL_clamp(y + oy - o->y, -r.h, r.h); o->by_hand |= 1; }
    else if (drag_is == D_WIDE) {
        Geo g;
        double wide = fabs(x + ox - o->x);
        o->by_hand |= 2;
        geo(o, &g);
        o->w = (float)SDL_clamp(2 * (o->a == RACCONTA ? wide - 11 : o->a == URLA ? (wide - 30) / 1.2 : o->a == PENSA ? (wide - 27) / 1.12 : (wide - 15) / 1.1), 40, r.w * .95);
        aim(P());
    } else if (drag_is == D_TURN) {
        Riquadro q;
        double k = mano_tira(&q, mx, my, 14, most());
        from_quad(o, &q, k_from, k);
        aim(P());
    }
}
static void release(void)
{
    if (!down) return;
    int was = drag_is;
    down = 0; drag_is = D_NONE; need = 2;
    if (was == D_PEN) add_line();
    else if (was == D_SWAP) {
        if (!moved) { mode = PANEL; tool = T_SPOSTA; sel = pen = -1; }
        else if (swap_to >= 0 && swap_to != pn) {
            static Panel t;
            t = C.g[pg].p[pn]; C.g[pg].p[pn] = C.g[pg].p[swap_to]; C.g[pg].p[swap_to] = t;
            commit(1); say("Vignette scambiate");
        }
        swap_to = -1; moved = 0;
    } else if (moved) commit(0);
}

/* ---------------------------------------------------------------- actions */
static void act(int a)
{
    Panel *p = P();
    Obj *o = S(), t;
    if (!o) return;
    commit(0);
    if (a == 0) { if (o->kind == HERO || o->kind == THING || o->kind == DRAWING || o->kind == PICTURE) { o->flip = !o->flip; aim(p); } else if (o->kind == BALLOON) { o->tx = -o->tx; o->by_hand |= 1; } else o->turn = -o->turn; }
    else if (a == 1) {
        t = *o;
        o = add_obj(t.kind, t.a);
        if (!o) return;
        *o = t;
        if (o->kind == PICTURE) o->pose = 0;
        o->x += o->x > 0 ? -28 : 28; o->y += o->kind == HERO ? 0 : 18;
        aim(p);
    } else if (a == 2 && sel < p->n - 1) { t = *o; memmove(o, o + 1, (size_t)(p->n - 1 - sel) * sizeof t); sel = p->n - 1; p->o[sel] = t; }
    else if (a == 3 && sel > 0) { t = *o; memmove(p->o + 1, p->o, (size_t)sel * sizeof t); sel = 0; p->o[0] = t; }
    else if (a == 4) { remove_sel(); return; }
    pen = -1;
    commit(0);
}
static void page_do(int k)                      /* with a whole panel: draw it, copy it, paste there, empty it */
{
    Panel *p = P();
    int full = !is_blank(p);
    need = 2;
    if (k == 0) { mode = PANEL; tool = T_SPOSTA; sel = -1; }
    else if (k == 1) say(!full ? "Questa vignetta è vuota" : copy_panel(p, C.g[pg].layout, pn) ? "Vignetta copiata! Incollala in un’altra con Ctrl + V" : "Non sono riuscito a copiarla");
    else if (k == 2) { if (is_kept() && kept.whole) { paste_panel(); say("Vignetta incollata. Annulla rimette quella di prima"); } else if (appunti_c_e(NULL)) { mode = PANEL; tool = T_SPOSTA; sel = -1; paste_here(0, 0, 0); } else say("Prima copia qualcosa con Ctrl + C"); }
    else if (k == 3 && full) { blank_panel(p); commit(1); say("Vignetta svuotata. Annulla la fa tornare"); }
}
static void right_button(int mx, int my)
{
    double x, y;
    if (mode == PAGE) {
        int i = at(mx, my);
        if (i < 0 || items[i].kind != K_PANEL) return;
        pn = items[i].arg;
        Panel *p = P();
        int full = !is_blank(p);
        const Voce v[] = {{IC_MATITA, "Disegnala", "Clic", 1}, {IC_COPIA, "Copia la vignetta", "Ctrl C", full}, {IC_INCOLLA, "Incolla qui", "Ctrl V", appunti_c_e(NULL)}, {IC_TOGLI, "Svuotala", "Canc", full}};
        page_do(menu_destro(mx, my, v, 4));
        return;
    }
    set_tool(T_SPOSTA); drag_is = D_NONE;
    press_panel(mx, my); down = 0; drag_is = D_NONE;
    draw(); need = 2;
    to_panel(mx, my, &x, &y);
    int one = S() != NULL, words = has_words(S()), b = one && S()->kind == BALLOON;
    const Voce v[] = {{IC_COPIA, "Copia", "Ctrl C", one}, {IC_TAGLIA, "Taglia", "Ctrl X", one}, {IC_INCOLLA, "Incolla", "Ctrl V", appunti_c_e(NULL)}, {IC_UGUALE, "Fanne uno uguale", "Ctrl D", one}, {IC_GIRA, "Gira", words ? NULL : "R", one && !b},
        {IC_SPECCHIO, "Dall’altra parte", NULL, one}, {IC_DAVANTI, "Mettilo davanti", NULL, one}, {IC_DIETRO, "Mettilo dietro", NULL, one}, {IC_TOGLI, "Togli", words && b ? NULL : "Canc", one}};
    int k = menu_destro(mx, my, v, 9);
    if (k >= 0) doing(k, x, y, 0);
}
static int my_cards(int x, int y)
{
    static const char *SAY[NTOOL] = {"Clicca una cosa, poi trascinala", "Scegline uno, poi faccia e posa", "Oggetti, e i tuoi disegni e foto", "Le parole che dicono", "BUM, CRASH e i titoli", "Disegni tu, sopra la vignetta", "Toglie le righe a matita", "Dove siamo"};
    static const char *ASAY[5] = {"Si gira dall’altra parte", "Ne mette un altro accanto", "Passa davanti a tutto", "Passa dietro a tutto", "Lo toglie dalla vignetta"}, *ANAME[5] = {"Specchio", "Fanne uno uguale", "Davanti", "Dietro", "Togli"}, *AKEY[5] = {NULL, "Ctrl D", NULL, NULL, "Canc"};
    static const char *BNAME[NBTN] = {"Esci", "Annulla", "Rifai", "Nuovo", "Apri", "Salva", "Indietro", "", ""};
    int i = at(x, y);
    if (i < 0 || (mode != PAGE && mode != PANEL)) return 0;
    Item t = items[i];
    if (t.kind == K_TOOL) aiuto_card(t.r, TOOL[t.arg], TNAME[t.arg], SAY[t.arg], NULL);
    else if (t.kind == K_MINE && t.arg) aiuto_card(t.r, NULL, "Metti un’immagine", "Una foto, o un tuo lavoro", NULL);
    else if (t.kind == K_ACT) aiuto_card(t.r, NULL, ANAME[t.arg], ASAY[t.arg], AKEY[t.arg]);
    else if (t.kind == K_FACE) aiuto_card(t.r, NULL, FACES[t.arg], "Cambia la faccia", NULL);
    else if (t.kind == K_POSE) aiuto_card(t.r, NULL, POSES[t.arg], "Cambia la posa", NULL);
    else if (t.kind == K_BAL) aiuto_card(t.r, NULL, BNAMES[t.arg], "Cambia la forma del fumetto", NULL);
    else if (t.kind == K_BTN && t.arg == B_PRIMA) aiuto_card(t.r, NULL, "Vignetta prima", "Torna a quella prima", "Pag su");
    else if (t.kind == K_BTN && t.arg == B_DOPO) aiuto_card(t.r, NULL, "Vignetta dopo", "Passa alla prossima", "Pag giù");
    else if (t.kind == K_BTN) return card_barra(t.r, BNAME[t.arg], NULL);
    else if (t.kind == K_LAYOUT) aiuto_card(t.r, NULL, "Vignette", "Quante sono e come sono messe", NULL);
    else if (t.kind == K_READ) aiuto_card(t.r, NULL, "Leggi", "Il fumetto a schermo intero", NULL);
    else if (t.kind == K_IDEA) aiuto_card(t.r, NULL, "Idea", "Una storia da cominciare", NULL);
    else if (t.kind == K_DEMO) aiuto_card(t.r, NULL, "Esempio", "Un fumetto già fatto da guardare", NULL);
    else if (t.kind == K_ADD) aiuto_card(t.r, NULL, "Una pagina in più", "La mette dopo questa", NULL);
    else if (t.kind == K_DEL) aiuto_card(t.r, NULL, "Togli la pagina", "Annulla la fa tornare", NULL);
    else return 0;
    return 1;
}
static void new_idea(void) { idea_who = rand() % NHERO; idea_where = rand() % NSCENE; int w = rand() % (NPLOT - 1); idea_what = w + (w >= idea_what); }
static void start_idea(void)                    /* the first empty panel gets the place, the character and the first words */
{
    int i = 0, n = LAY[C.g[pg].layout].n;
    char s[TXT];
    while (i < n && !is_blank(&C.g[pg].p[i])) i++;
    if (i == n) {
        if (C.n >= MAXPG) { mode = PAGE; say("Il fumetto è pieno: 8 pagine"); return; }
        memmove(&C.g[pg + 2], &C.g[pg + 1], (size_t)(C.n - pg - 1) * sizeof(Page));
        blank_page(&C.g[++pg], 6); C.n++; i = 0;
    }
    pn = i; sel = -1;
    P()->bg = (Uint8)idea_where;
    add_hero(idea_who);
    snprintf(s, sizeof s, "Un giorno, %s…", WHERE[idea_where]);
    add_balloon(RACCONTA, s);
    sel = -1; mode = PANEL; tool = T_SPOSTA;
    commit(0);
    say("Ecco l'inizio. Continua tu!");
}
static void set_tool(int t)
{
    unselect();
    pen = -1; tool = t; toast_end = 0;
    mode = t == T_HERO ? PICK_HERO : t == T_THING ? PICK_THING : t == T_BALLOON ? PICK_BALLOON : t == T_SOUND ? PICK_SOUND : t == T_BACK ? PICK_BACK : PANEL;
}
static void to_place(int g, int p) { unselect(); pg = g; pn = p; pen = -1; }
static int picking(void) { return mode >= PICK_HERO && mode <= PICK_BACK; }
static void back(void)
{
    if (picking()) { mode = PANEL; tool = T_SPOSTA; }
    else if (mode == PANEL) { unselect(); mode = PAGE; pen = -1; }
    else { mode = PAGE; if (demo && !edited) say("Cambialo come vuoi, o clicca Nuovo"); }
}
static int press(int i)                         /* returns 0 to leave the app */
{
    need = 2;
    if (i < 0 || i >= nitems) { if (picking()) back(); return 1; }
    Item a = items[i];
    Obj *o = mode == PANEL ? S() : NULL;
    int was = mode;
    if (a.kind != K_NONE) toast_end = 0;
    if (picking() && (a.kind < K_HERO || a.kind > K_SCENE)) { mode = PANEL; if (a.kind != K_TOOL && a.kind != K_COLOR) tool = T_SPOSTA; }
    switch (a.kind) {
    case K_TOOL: set_tool(a.arg); break;
    case K_COLOR:
        if (has_words(o)) { commit(0); o->col = (Uint8)a.arg; commit(0); break; }
        color = a.arg;
        if (tool != T_PEN && !o && P()->bg >= NSCENE) { P()->col = (Uint8)color; tool = T_SPOSTA; commit(0); }
        else { unselect(); tool = T_PEN; }
        break;
    case K_HERO: mode = PANEL; tool = T_SPOSTA; if (add_hero(a.arg)) { commit(0); say("Scegli la faccia e la posa qui sotto"); } break;
    case K_THING: mode = PANEL; tool = T_SPOSTA; if (add_thing(a.arg)) commit(0); break;
    case K_BAL:
        if (mode == PICK_BALLOON) { mode = PANEL; tool = T_SPOSTA; if (add_balloon(a.arg, "")) { commit(0); say("Scrivi con la tastiera!"); } }
        else if (o) {
            commit(0);
            if ((o->a == RACCONTA) != (a.arg == RACCONTA)) o->col = a.arg == RACCONTA ? 6 : 0;
            { int who = aimed(o, o->x, o->y); o->a = (Uint8)a.arg; place(o, a.arg == RACCONTA ? -1 : who); } aim(P()); commit(0);
        }
        break;
    case K_WORD: mode = PANEL; tool = T_SPOSTA; if (add_word(WORDS[a.arg].t, WORDS[a.arg].col, WORDS[a.arg].burst)) { if (*WORDS[a.arg].t) commit(0); else say("Scrivi con la tastiera!"); } break;
    case K_SCENE:
        mode = PANEL; tool = T_SPOSTA; uncover();
        P()->bg = (Uint8)a.arg;
        if (a.arg >= NSCENE) P()->col = (Uint8)(color == 1 && a.arg > NSCENE ? 8 : color); else P()->col = 1;
        commit(0);
        if (a.arg >= NSCENE) say("Scegli il colore a destra");
        break;
    case K_MINE: if (a.arg) { unselect(); mode = PANEL; tool = T_SPOSTA; pen = -1; } take_picture(was == PICK_BACK && !a.arg); break;
    case K_COVER: if (o && o->kind == PICTURE) { commit(0); cover_panel(o); } break;
    case K_FACE: if (o) { o->face = (Uint8)a.arg; commit(0); } break;
    case K_POSE: if (o) { o->pose = (Uint8)a.arg; aim(P()); commit(0); } break;
    case K_ACT: act(a.arg); break;
    case K_TSIZE: if (o) { commit(0); { int who = aimed(o, o->x, o->y); o->size = (Uint8)a.arg; place(o, o->a == RACCONTA ? -1 : who); o->by_hand |= 2; } aim(P()); commit(0); } break;
    case K_BURST: if (o) { commit(0); o->a = !o->a; commit(0); } break;
    case K_PSIZE: psize = a.arg; break;
    case K_FILL: pfill = !pfill; break;
    case K_LAYOUT:
        if (C.g[pg].layout == a.arg) break;
        for (int k = LAY[a.arg].n; k < LAY[C.g[pg].layout].n; k++) if (!is_blank(&C.g[pg].p[k])) { say("Le altre vignette restano da parte"); break; }
        C.g[pg].layout = (Uint8)a.arg; commit(1);
        break;
    case K_PAGE: to_place(a.arg, 0); break;
    case K_ADD:
        if (C.n >= MAXPG) { say("Il fumetto è pieno: 8 pagine"); break; }
        memmove(&C.g[pg + 2], &C.g[pg + 1], (size_t)(C.n - pg - 1) * sizeof(Page));
        blank_page(&C.g[pg + 1], C.g[pg].layout ? C.g[pg].layout : 6); C.n++; pg++; commit(1);
        break;
    case K_DEL:
        if (C.n == 1) blank_page(&C.g[0], C.g[0].layout);
        else { memmove(&C.g[pg], &C.g[pg + 1], (size_t)(C.n - pg - 1) * sizeof(Page)); C.n--; blank_page(&C.g[C.n], 6); pg = SDL_min(pg, C.n - 1); }
        fit_all();
        if (memcmp(&hist[now % HIST].c, &C, sizeof C)) { commit(1); say("Pagina tolta. La freccia la fa tornare"); }
        break;
    case K_READ: mode = READ; rstep = 0; if (howread) for (int g = 0; g < pg; g++) rstep += LAY[C.g[g].layout].n; else rstep = pg; break;
    case K_HOW: { int g, k; if (a.arg == howread) break; at_step(rstep, &g, &k); howread = a.arg; rstep = g; if (howread) { rstep = 0; for (int j = 0; j < g; j++) rstep += LAY[C.g[j].layout].n; } } break;
    case K_STEP: if (rstep < steps() - 1) rstep++; else back(); break;
    case K_IDEA: new_idea(); mode = IDEA; break;
    case K_MORE: if (a.arg) mode = PAGE; else new_idea(); break;
    case K_START: start_idea(); break;
    case K_DEMO: if (!let_go()) break; make_demo(); mode = READ; rstep = 0; howread = 0; break;
    case K_WORK: if (!let_go()) break;
        open_work(works[a.arg].name); break;
    case K_PANEL: to_place(pg, a.arg); mode = PANEL; tool = T_SPOSTA; break;
    case K_BTN: switch (a.arg) {
        case B_ESCI: if (let_go()) return 0; break;
        case B_ANNULLA: undo_step(-1); break;
        case B_RIFAI: undo_step(1); break;
        case B_NUOVO: if (!let_go()) break; blank(); say("Clicca su una vignetta"); break;
        case B_APRI: load_works(is_comic); page = 0; mode = OPEN; thumb_page(); break;
        case B_SALVA: if (mode == PANEL) commit(0); if (!edited && !*name) say("Prima disegna qualcosa!"); else say(save() ? "Salvato in I miei lavori" : FULL); break;
        case B_INDIETRO: back(); break;
        case B_PRIMA: if (mode == OPEN) { page--; thumb_page(); } else if (mode == READ) rstep--; else to_place(pg, pn - 1); break;
        case B_DOPO: if (mode == OPEN) { page++; thumb_page(); } else if (mode == READ) rstep++; else to_place(pg, pn + 1); break;
    } break;
    }
    return 1;
}
static int press_kind(int kind, int arg)
{
    for (int i = 0; i < nitems; i++) if (items[i].kind == kind && items[i].arg == arg) return press(i);
    return 1;
}
static void walk(int dx, int dy)                /* the arrow keys go from button to button */
{
    int best = -1;
    double least = 1e9;
    need = 2;
    if (hover < 0 || hover >= nitems) { for (int i = 0; i < nitems; i++) if (items[i].kind == K_PANEL || items[i].kind == K_HERO || items[i].kind == K_THING || items[i].kind == K_BAL || items[i].kind == K_WORD || items[i].kind == K_SCENE || items[i].kind == K_WORK || items[i].kind == K_MINE || items[i].kind == K_START) { hover = i; return; } hover = 0; return; }
    SDL_Rect a = items[hover].r;
    for (int i = 0; i < nitems; i++) {
        SDL_Rect b = items[i].r;
        double x = b.x + b.w / 2. - a.x - a.w / 2., y = b.y + b.h / 2. - a.y - a.h / 2., f = x * dx + y * dy, s = fabs(x * dy) + fabs(y * dx);
        if (i == hover || items[i].kind == K_NONE || f < 6 || (picking() && items[i].kind != K_MINE && (items[i].kind < K_HERO || items[i].kind > K_SCENE || (items[i].kind == K_BAL && mode != PICK_BALLOON)))) continue;
        if (f + 2.5 * s < least) { least = f + 2.5 * s; best = i; }
    }
    if (best >= 0) hover = best;
}
static void put_text(const char *t)
{
    Obj *o = S();
    size_t n = strlen(t), l = o ? strlen(o->t) : 0;
    if (!has_words(o) || !n) return;
    if (l + n > (o->kind == SOUND ? 26u : TXT - 2u)) { say("Non ci sta altro"); need = 2; return; }
    int who = aimed(o, o->x, o->y);
    if (o->kind == SOUND) caret = (int)l;
    caret = SDL_clamp(caret, 0, (int)l);
    memmove(o->t + caret + n, o->t + caret, l - (size_t)caret + 1);
    memcpy(o->t + caret, t, n);
    caret += (int)n;
    if (o->kind == BALLOON) { grown(o, who); aim(P()); }
    typing = 1; changed(); need = 2;
}
static void rub_text(int before)
{
    Obj *o = S();
    int l = (int)strlen(o->t), a = o->kind == SOUND ? l : SDL_clamp(caret, 0, l), b = a;
    if (before) { if (!a) return; do a--; while (a > 0 && (o->t[a] & 0xC0) == 0x80); }
    else { if (b >= l) return; do b++; while ((o->t[b] & 0xC0) == 0x80); }
    memmove(o->t + a, o->t + b, (size_t)(l - b + 1));
    memset(o->t + l - (b - a), 0, TXT - (size_t)(l - (b - a)));
    caret = a;
    aim(P());
    typing = 1; changed(); need = 2;
}
static void wheel(int d)                         /* on the chosen thing: bigger or smaller */
{
    Obj *o = S();
    if (!o || o->kind == BALLOON || down) return;
    Riquadro q = quad(o);
    o->k *= (float)mano_zoom(&q, SDL_clamp(d, -3, 3), 14, most());
    aim(P()); typing = 1; changed(); need = 2;
}
static int key(SDL_KeyboardEvent *k)
{
    SDL_Keycode s = k->keysym.sym;
    if (kit_key(k)) return 1;
    if (down) return 1;
    int ctrl = k->keysym.mod & KMOD_CTRL;
    Obj *o = mode == PANEL ? S() : NULL;
    if (s == SDLK_ESCAPE) {
        if (k->repeat) return 1;
        need = 2;
        if (o) { unselect(); return 1; }
        if (mode == PAGE) return press_kind(K_BTN, B_ESCI);
        back();
        return 1;
    }
    if (ctrl) {
        if (mode == PAGE || mode == PANEL) { need = 2; if (s == SDLK_z) undo_step(-1); else if (s == SDLK_y) undo_step(1); else if (!k->repeat && mode == PAGE) {
                int i = hover; if (s != SDLK_c && s != SDLK_v) i = -1;
                if (i >= 0 && i < nitems && items[i].kind == K_PANEL) { pn = items[i].arg; page_do(s == SDLK_c ? 1 : 2); }
                else if (s == SDLK_c || s == SDLK_v) say("Metti il mouse su una vignetta");
                else if (s == SDLK_n) return press_kind(K_BTN, B_NUOVO); else if (s == SDLK_o) return press_kind(K_BTN, B_APRI);
            } else if (!k->repeat && (s == SDLK_c || s == SDLK_x || s == SDLK_v || s == SDLK_d)) doing(s == SDLK_c ? DO_COPY : s == SDLK_x ? DO_CUT : s == SDLK_v ? DO_PASTE : DO_MORE, 0, 0, 1); }
        if (s == SDLK_s && !k->repeat && edited) { commit(mode == PAGE); say(save() ? "Salvato in I miei lavori" : FULL); need = 2; }
        return 1;
    }
    if (mode == READ) {
        need = 2;
        if (s == SDLK_LEFT || s == SDLK_PAGEUP) { if (rstep > 0) rstep--; }
        else if (s == SDLK_RIGHT || s == SDLK_PAGEDOWN) { if (rstep < steps() - 1) rstep++; }
        else if (s == SDLK_RETURN || s == SDLK_SPACE) press_kind(K_STEP, 0);
        return 1;
    }
    if (s == SDLK_PAGEUP || s == SDLK_PAGEDOWN) {
        int d = s == SDLK_PAGEUP ? -1 : 1;
        need = 2;
        if (mode == PAGE && pg + d >= 0 && pg + d < C.n) to_place(pg + d, 0);
        if (mode == PANEL && pn + d >= 0 && pn + d < LAY[C.g[pg].layout].n) to_place(pg, pn + d);
        if (mode == OPEN && page + d >= 0 && (page + d) * PER < nworks) { page += d; thumb_page(); }
        return 1;
    }
    if (mode == PAGE && s == SDLK_DELETE && hover >= 0 && hover < nitems && items[hover].kind == K_PANEL) { pn = items[hover].arg; page_do(3); return 1; }
    if (mode != PANEL) {
        if (s == SDLK_LEFT) walk(-1, 0); else if (s == SDLK_RIGHT) walk(1, 0); else if (s == SDLK_UP) walk(0, -1); else if (s == SDLK_DOWN) walk(0, 1);
        else if ((s == SDLK_RETURN || s == SDLK_KP_ENTER || s == SDLK_SPACE) && hover >= 0 && !k->repeat) return press(hover);
        return 1;
    }
    if (s == SDLK_TAB && P()->n) { int n = sel + 1; unselect(); sel = P()->n ? n % P()->n : -1; tool = T_SPOSTA; if (has_words(S())) caret = (int)strlen(S()->t); need = 2; return 1; }
    if (!o) return 1;
    if (has_words(o)) {
        int l = (int)strlen(o->t);
        need = 2;
        if (s == SDLK_BACKSPACE) rub_text(1);
        else if (s == SDLK_DELETE) { if (o->kind == SOUND || !*o->t) remove_sel(); else rub_text(0); }
        else if ((s == SDLK_RETURN || s == SDLK_KP_ENTER) && o->kind == BALLOON) put_text("\n");
        else if (s == SDLK_LEFT && caret > 0) do caret--; while (caret > 0 && (o->t[caret] & 0xC0) == 0x80);
        else if (s == SDLK_RIGHT && caret < l) do caret++; while ((o->t[caret] & 0xC0) == 0x80);
        else if (s == SDLK_HOME) caret = 0;
        else if (s == SDLK_END) caret = l;
        return 1;
    }
    if (s == SDLK_DELETE || s == SDLK_BACKSPACE) { need = 2; remove_sel(); return 1; }
    if (s == SDLK_r && !k->repeat) { need = 2; doing(DO_TURN, 0, 0, 1); return 1; }
    int dx = (s == SDLK_RIGHT) - (s == SDLK_LEFT), dy = (s == SDLK_DOWN) - (s == SDLK_UP);
    if (dx || dy) { o->x += (float)dx * 4; o->y += (float)dy * 4; near(o); aim(P()); typing = 1; changed(); need = SDL_max(need, 1); }
    return 1;
}

/* ---------------------------------------------------------------- the "?" */
static void help_tips(void)
{
    if (mode == READ) {
        aiuto_say("Leggi il fumetto: clicca, oppure usa le frecce.");
        aiuto_item(K_HOW, -1, "Una pagina intera, oppure una vignetta alla volta, grande.");
    } else if (mode == OPEN) aiuto_say("Clicca un fumetto per riaprirlo e continuarlo.");
    else if (mode == IDEA) {
        aiuto_say("Non sai che cosa raccontare? Ecco un’idea.");
        aiuto_item(K_MORE, 0, "Un’altra idea.");
        aiuto_item(K_START, -1, "Prepara la prima vignetta, e tu continui la storia.");
    } else if (mode == PAGE) {
        aiuto_example("esempio_fumetti1 esempio_fumetti2", "Qui inventi fumetti: scegli i personaggi, li metti in posa e scrivi che cosa dicono.");
        aiuto_item(K_PANEL, -1, "Clicca una vignetta per disegnarla. Trascinala su un’altra per scambiarle.");
        aiuto_item(K_LAYOUT, -1, "Quante vignette ha la pagina, e come sono messe.");
        aiuto_item(K_READ, -1, "I tre bottoni:\nLeggi|il fumetto a schermo intero\nIdea|una storia da cominciare\nEsempio|un fumetto già fatto da guardare");
        aiuto_item(K_ADD, -1, "Le pagine:\nFoglio con il più|aggiunge una pagina\nCestino|la toglie");
        aiuto_item(K_BTN, B_SALVA, "Ricordati di salvare! Quello che salvi lo ritrovi in I miei lavori.");
        aiuto_key("Clic", "apre una vignetta");
        aiuto_key("Trascina", "scambia due vignette");
        aiuto_key("Tasto destro", "copia, incolla o svuota una vignetta");
        aiuto_key("Rotella", "cambia pagina");
        aiuto_key("Ctrl + C", "copia la vignetta sotto il mouse");
        aiuto_key("Ctrl + V", "incolla nella vignetta sotto il mouse");
        aiuto_key("Pag su, Pag giù", "cambia pagina");
        aiuto_key("Frecce e Invio", "scegli senza mouse");
        aiuto_key("Ctrl + Z", "annulla");
        aiuto_key("Ctrl + Y", "rifà");
        aiuto_key("Ctrl + S", "salva");
        aiuto_key("Ctrl + N", "fumetto nuovo");
        aiuto_key("Ctrl + O", "apre un fumetto");
        aiuto_key("Esc", "chiude Fumetti");
    } else if (mode == PANEL) {
        aiuto_first("vignetta");
        aiuto_area(CX, CY, CW, CH, "La vignetta. Clicca una cosa per sceglierla e trascinala. I punti gialli cambiano misura, il punto verde la gira.");
        aiuto_item(K_TOOL, -1, "Che cosa ci metti:\n@fumetti_t_personaggi Personaggi|poi faccia e posa\n@fumetti_t_oggetti Oggetti|e i tuoi disegni e foto\n@fumetti_t_balloon Fumetti|le parole che dicono\n@fumetti_t_rumori Rumori|BUM, CRASH e i titoli\n@t_pennello Matita|disegni tu\n@cartoni_t_sfondo Sfondo|un posto pronto, o la tua casa di Architetto");
        aiuto_item(K_MINE, 1, "Mette nella vignetta un’immagine:\n@ic_immagine Una foto|anche quella mandata dal telefono\n@ic_matita Un tuo lavoro|disegni, case, bandiere\n@cartoni_t_sposta Poi Sposta|trascinala, i punti gialli cambiano misura, il punto verde la gira");
        aiuto_item(K_COLOR, -1, "I colori delle parole, della matita e dello sfondo.");
        aiuto_item(K_ACT, -1, "Per la cosa che hai scelto: girala, fanne un’altra uguale, mettila davanti o dietro, toglila.");
        aiuto_item(K_BTN, B_DOPO, "Passa alla vignetta dopo.");
        aiuto_say("Un segreto dei fumettisti: cambia inquadratura. Un viso grande fa capire che cosa prova, una scena larga fa capire dove siamo.");
        aiuto_key("Clic", "sceglie una cosa");
        aiuto_key("Trascina", "la sposta");
        aiuto_key("Tasto destro", "apre il menu: copia, incolla, gira, togli");
        aiuto_key("Rotella", "la ingrandisce o la rimpicciolisce");
        aiuto_key("Frecce", "la spostano piano");
        aiuto_key("Tab", "sceglie la cosa dopo");
        aiuto_key("Ctrl + C", "copia");
        aiuto_key("Ctrl + X", "taglia");
        aiuto_key("Ctrl + V", "incolla, anche da altri programmi");
        aiuto_key("Ctrl + D", "ne fa una uguale");
        aiuto_key("R", "la gira");
        aiuto_key("Canc", "la toglie");
        aiuto_key("Ctrl + Z", "annulla");
        aiuto_key("Ctrl + Y", "rifà");
        aiuto_key("Ctrl + S", "salva");
        aiuto_key("Pag su, Pag giù", "cambia vignetta");
        aiuto_key("Esc", "torna alla pagina");
    } else if (mode == PICK_THING) {
        aiuto_say("Clicca l’oggetto che vuoi mettere nella vignetta.");
        aiuto_item(K_MINE, 0, "Ci puoi mettere anche un tuo disegno, una foto, una casa o una bandiera che hai salvato.");
    } else aiuto_say("Clicca quello che vuoi mettere nella vignetta. Esc torna indietro.");
}

int main(void)
{
    char s[80];
    SDL_Event e;
    int run = 1;
    _Static_assert(sizeof(Obj) == 164, "the saved form of a thing");
    times = getenv("EEE_TIMES") != NULL;
    srand((unsigned)time(NULL));
    kit_start("Fumetti");
    aiuto_tell = help_tips; aiuto_cards = my_cards;
    for (int i = 0; i < NTOOL; i++) tools[i] = pic(TOOL[i]);
    for (int i = 0; i < NBTN; i++) { btn[i][0] = pic(BTN[i]); snprintf(s, sizeof s, "%s_f", BTN[i]); btn[i][1] = pic(s); }
    for (int i = 0; i < NICON; i++) icon[i] = pic(ICON[i]);
    for (int i = 0; i < NFACE; i++) { snprintf(s, sizeof s, "fumetti_v%d", i); faces[i] = pic(s); snprintf(s, sizeof s, "fumetti_vi%d", i); facei[i] = pic(s); }
    for (int i = 0; i < NSCENE; i++) { snprintf(s, sizeof s, "fumetti_f_%s_s", SCENES[i]); minis[i] = pic(s); }
    tile = pic("tile"); tile_h = pic("tile_h"); tile_on = pic("tile_on"); card = pic("card"); card_f = pic("card_f"); bg_plain = pic("bg_plain");
    blank();
    char file[256], was[256];
    say("Clicca su una vignetta, o clicca Idea");
    if (bozza_c_e(file, was)) {
        bozza_dentro(); open_work(file); bozza_fuori();
        if (mode == PAGE) { snprintf(name, sizeof name, "%s", was); edited = drafted = 1; saved = 0; say("Ecco il fumetto che avevi lasciato"); }
        else { mode = PAGE; bozza_via(); }
    }
    SDL_StartTextInput();
    while (run) {
        if (need) draw();
        int got = SDL_WaitEventTimeout(&e, toast_end || typing || !saved ? 100 : 1000);
        for (; got && run; got = SDL_PollEvent(&e)) {
            switch (e.type) {
            case SDL_QUIT: release(); if (mode == PANEL || picking()) unselect(); draft(); run = 0; break;
            case SDL_KEYDOWN: run = key(&e.key); break;
            case SDL_TEXTINPUT: if (mode == PANEL && !down && !(SDL_GetModState() & KMOD_CTRL)) put_text(e.text.text); break;
            case SDL_MOUSEMOTION:
                if (down) drag(e.motion.x, e.motion.y);
                else { int h = at(e.motion.x, e.motion.y); if (h != hover) { hover = h; need = 2; } }
                break;
            case SDL_MOUSEBUTTONDOWN: {
                if (e.button.button == SDL_BUTTON_RIGHT && !down) {
                    if (need) draw();
                    SDL_Rect f = mode == PANEL ? where() : (SDL_Rect){0, 0, W, H};
                    if ((mode == PANEL || mode == PAGE) && SDL_PointInRect(&(SDL_Point){e.button.x, e.button.y}, &f)) right_button(e.button.x, e.button.y);
                    break;
                }
                if (e.button.button != SDL_BUTTON_LEFT || down) break;
                if (need) draw();               /* so that the buttons are where they are seen */
                SDL_Rect w = {0, 0, 0, 0};
                if (mode == PANEL) w = where();
                if (mode == PANEL && SDL_PointInRect(&(SDL_Point){e.button.x, e.button.y}, &w)) { press_panel(e.button.x, e.button.y); break; }
                int i = at(e.button.x, e.button.y);
                if (mode == PAGE && i >= 0 && items[i].kind == K_PANEL) { down = 1; moved = 0; drag_is = D_SWAP; pn = items[i].arg; swap_to = -1; sx = e.button.x; sy = e.button.y; toast_end = 0; break; }
                run = press(i);
            } break;
            case SDL_MOUSEBUTTONUP:
                if (e.button.button == SDL_BUTTON_LEFT) { release(); if (need) draw(); int h = at(e.button.x, e.button.y); if (h != hover) { hover = h; need = 2; } }
                break;
            case SDL_MOUSEWHEEL: {
                int d = e.wheel.y > 0 ? -1 : 1;
                if (!e.wheel.y || down) break;
                if (mode == PANEL) wheel(-d);
                if (mode == PAGE && pg + d >= 0 && pg + d < C.n) to_place(pg + d, 0);
                if (mode == OPEN && page + d >= 0 && (page + d) * PER < nworks) { page += d; thumb_page(); }
                if (mode == READ && rstep + d >= 0 && rstep + d < steps()) rstep += d;
                need = 2;
            } break;
            case SDL_WINDOWEVENT: if (e.window.event == SDL_WINDOWEVENT_EXPOSED) need = 2; break;
            }
        }
        Uint32 t = SDL_GetTicks();
        if (toast_end && SDL_TICKS_PASSED(t, toast_end)) { toast_end = 0; need = 2; }
        if (typing && !down && SDL_TICKS_PASSED(t, changed_at + 1500)) { commit(0); need = SDL_max(need, 2); }
        if (run && !saved && !drafted && !down && !typing && SDL_TICKS_PASSED(t, changed_at + 8000)) draft();
    }
    SDL_Quit();
    return 0;
}
