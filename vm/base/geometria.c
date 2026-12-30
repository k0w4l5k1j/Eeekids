/* Geometria: four small games on squared paper. Mirror a figure, read angles, measure areas and perimeters, build a figure that has them. */
#include "kit.h"
#include <stddef.h>
#include "suoni.h"
#include "premi.h"

#define NTASK 8
#define MW 12
#define MH 8

enum { MENU, PLAY, GOOD, END };                 /* GOOD: the right answer stays on the screen for a moment */
enum { MIRROR, ANGLES, AREAS, BUILD, NGAME };
#define NLV 4
enum { K_BACK, K_GAME, K_LEVEL, K_START, K_CELL, K_CHECK, K_OPT, K_SKIP, K_AGAIN, K_MENU, K_NEXT, K_GOON };

typedef struct { SDL_Rect r; int kind, arg; } Item;

static const char *GNAME[NGAME] = {"Specchio", "Angoli", "Aree", "Costruisci"}, *GSUB[NGAME] = {"completa la figura", "quanti gradi sono?", "conta e misura", "area e perimetro giusti"};
static const char *LNAME[NLV] = {"Facile", "Medio", "Difficile", "Esperto"};
static const SDL_Color YELLOW = {255, 212, 92, 255};
static const Uint32 INK[NGAME] = {0x4db8ff, 0xff7a5c, 0x5fd08a, 0xb98cff};

static SDL_Surface *plain, *home[2], *back[2], *star[2];
static TTF_Font *f36;
static Item items[130];
static int nitems, hover = -1, mode, cur = -1;
static struct { char mark[8]; int game, level; Uint8 stars[NGAME][3]; int done; struct { int on, level, task, slips, missed, clean, dirty; } r[NGAME]; Uint8 stars4[NGAME]; } k = {.mark = "GEOMET2"};      /* stars4: Esperto, added at the end so that earlier files still open */
static Uint8 *stars_of(int g, int l) { return l < 3 ? &k.stars[g][l] : &k.stars4[g]; }
#define R k.r[k.game]                           /* the round of each game, also one that was left: wrong answers, tasks given up, tasks right at once, a wrong answer in this task */
static Uint8 given[MH][MW], mine[MH][MW], want[MH][MW], bad[MH][MW];
static int gw, gh, axes;                        /* the squared paper; axes: 1 a standing mirror, 2 a lying one, 3 both, 4 a slanting one */
static int angle, turn;                         /* degrees, and how the first side is turned */
static int shape, sa, sb, sc, ask;              /* 0 squares, 1 half a rectangle, 2 any triangle, 3 a parallelogram (sc: how far its top is moved); ask: 0 area, 1 perimeter */
static int goal_a, goal_p;
static int opt[4], nopt, right_opt, out[4];
static char question[160], info[200];
static Uint32 task_at;                          /* when the buttons changed: a double click must not press the new ones */

/* ---------------------------------------------------------------- saving */
static void path(char *p, size_t n) { const char *h = getenv("HOME"); snprintf(p, n, "%s/.geometria", h ? h : "/tmp"); }
static void load(void)
{
    char p[700];
    static typeof(k) t;
    path(p, sizeof p);
    FILE *f = fopen(p, "rb");
    if (!f) return;
    if (fread(&t, 1, sizeof t, f) >= offsetof(typeof(k), stars4) && !memcmp(t.mark, k.mark, 8) && (unsigned)t.game < NGAME && (unsigned)t.level < NLV) { k = t; for (int i = 0; i < NGAME; i++) if ((unsigned)k.r[i].level >= NLV || (unsigned)k.r[i].task >= NTASK || (unsigned)k.r[i].slips > 9999 || (unsigned)k.r[i].missed > NTASK || (unsigned)k.r[i].clean > NTASK) k.r[i].on = 0; else k.r[i].on = !!k.r[i].on; for (int i = 0; i < NGAME * 3; i++) k.stars[i / 3][i % 3] = SDL_min(3, k.stars[i / 3][i % 3]); for (int i = 0; i < NGAME; i++) k.stars4[i] = SDL_min(3, k.stars4[i]); }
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
static void rbox(int x, int y, int w, int h, int r, Uint32 c)
{
    r = SDL_min(r, SDL_min(w, h) / 2);
    if (w < 2 || h < 2) return;
    for (int v = 0; v < h; v++) {
        double dy = v < r ? r - v - .5 : v >= h - r ? v - (h - r) + .5 : 0, in = dy > 0 ? r - sqrt(SDL_max(0, r * r - dy * dy)) : 0;
        int a = (int)in, cov = (int)((1 - (in - a)) * 255);
        if (y + v < 0 || y + v >= H) continue;
        Uint32 *o = row(scr, y + v);
        if (in > 0) { o[x + a] = mix(o[x + a], c, cov); o[x + w - 1 - a] = mix(o[x + w - 1 - a], c, cov); a++; }
        if (w > 2 * a) box(scr, (SDL_Rect){x + a, y + v, w - 2 * a, 1}, c);
    }
}
static void add(int kind, int arg, SDL_Rect r) { if (nitems < (int)SDL_arraysize(items)) items[nitems++] = (Item){r, kind, arg}; }
static int is_hover(void) { return hover == nitems; }
static void pill(int x, int y, int w, int h, const char *s, int kind, int arg, Uint32 bg_c, SDL_Color fg)
{
    TTF_Font *f = h > 40 ? f18 : f16;
    if (is_hover()) { rbox(x - 6, y - 6, w + 12, h + 12, h / 2 + 6, bg_c == SUN ? 0xffffff : SUN); rbox(x - 3, y - 3, w + 6, h + 6, h / 2 + 3, NIGHT); }
    rbox(x, y, w, h, h / 2, bg_c);
    text(f, s, x + w / 2, y + (h - TTF_FontHeight(f)) / 2, fg, 1, w - 16);
    add(kind, arg, (SDL_Rect){x, y, w, h});
}
static void para(TTF_Font *f, const char *s, int x, int y, int w, int lh, SDL_Color c)
{
    char line[300] = "", trial[300];
    int tw;
    while (*s) {
        int n = (int)strcspn(s, " ");
        snprintf(trial, sizeof trial, "%s%s%.*s", line, *line ? " " : "", n, s);
        TTF_SizeUTF8(f, trial, &tw, NULL);
        if (tw > w && *line) { text(f, line, x, y, c, 0, 0); y += lh; snprintf(line, sizeof line, "%.*s", n, s); }
        else strcpy(line, trial);
        s += n; while (*s == ' ') s++;
    }
    text(f, line, x, y, c, 0, 0);
}
static void header(const char *s, int inside)
{
    put((inside ? back : home)[is_hover()], scr, 12, 2);
    add(K_BACK, 0, (SDL_Rect){20, 10, 118, 44});
    text(f28, s, 204, 14, WHITE, 0, 420);
}

/* ---------------------------------------------------------------- measuring */
static int area_of(Uint8 g[MH][MW]) { int n = 0; for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) n += g[y][x] > 0; return n; }
static int border_of(Uint8 g[MH][MW])
{
    int n = 0;
    for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) if (g[y][x]) n += (!x || !g[y][x - 1]) + (x == gw - 1 || !g[y][x + 1]) + (!y || !g[y - 1][x]) + (y == gh - 1 || !g[y + 1][x]);
    return n;
}
static int one_piece(Uint8 g[MH][MW])
{
    Uint8 seen[MH][MW] = {{0}};
    int q[MH * MW], n = 0, a = 0;
    for (int i = 0; i < gw * gh && !n; i++) if (g[i / gw][i % gw]) { q[n++] = i; seen[i / gw][i % gw] = 1; }
    while (a < n) {
        int x = q[a] % gw, y = q[a] / gw; a++;
        for (int d = 0; d < 4; d++) { int u = x + (d == 0) - (d == 1), v = y + (d == 2) - (d == 3); if (u >= 0 && v >= 0 && u < gw && v < gh && g[v][u] && !seen[v][u]) { seen[v][u] = 1; q[n++] = v * gw + u; } }
    }
    return n == area_of(g);
}
static void grow_figure(Uint8 g[MH][MW], int x0, int y0, int w, int h, int n)   /* n squares that hang together, inside a rectangle */
{
    int x = x0 + rand() % w, y = y0 + rand() % h, c = 1;
    g[y][x] = 1;
    n = SDL_min(n, w * h);
    while (c < n) {
        x = x0 + rand() % w; y = y0 + rand() % h;
        if (g[y][x]) continue;
        if ((x > x0 && g[y][x - 1]) || (x < x0 + w - 1 && g[y][x + 1]) || (y > y0 && g[y - 1][x]) || (y < y0 + h - 1 && g[y + 1][x])) { g[y][x] = 1; c++; }
    }
}
static void options(int right, const int *wrong, int nw)       /* four different answers, the right one somewhere among them */
{
    int v[4] = {right}, n = 1;
    for (int i = 0; i < nw && n < 4; i++) { int ok = wrong[i] > 0; for (int j = 0; j < n; j++) ok &= v[j] != wrong[i]; if (ok) v[n++] = wrong[i]; }
    for (int d = 1; n < 4; d++) for (int s = -1; s < 2 && n < 4; s += 2) { int c = right + s * d, ok = c > 0; for (int j = 0; j < n; j++) ok &= v[j] != c; if (ok) v[n++] = c; }
    for (int i = 0; i < 4; i++) for (int j = i + 1; j < 4; j++) if (v[j] < v[i]) { int t = v[i]; v[i] = v[j]; v[j] = t; }
    nopt = 4;
    for (int i = 0; i < 4; i++) { opt[i] = v[i]; if (v[i] == right) right_opt = i; }
}

/* ---------------------------------------------------------------- new tasks */
static void new_mirror(void)
{
    static const int GWD[3] = {8, 10, 12}, GHT[3] = {6, 8, 8};
    if (k.level == 3) {                         /* the mirror goes from corner to corner: rows become columns */
        gw = gh = 8; axes = 4;
        int up = rand() % 2, touch = 0;
        memset(given, 0, sizeof given);
        for (int n = 9 + rand() % 4, c = 0, t = 0; c < n && t < 4000; t++) {
            int x = rand() % 8, y = rand() % 8;
            if (up ? x < y : x > y) { int q = x; x = y; y = q; }
            if (x == y || given[y][x]) continue;
            if (!c ? abs(x - y) > 1 : !((x && given[y][x - 1]) || (x < 7 && given[y][x + 1]) || (y && given[y - 1][x]) || (y < 7 && given[y + 1][x]))) continue;
            given[y][x] = 1; c++; touch = 1;
        }
        if (!touch) { new_mirror(); return; }
        for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) want[y][x] = given[y][x] || given[x][y];
        snprintf(question, sizeof question, "Lo specchio è di traverso! Clicca i quadretti che si vedrebbero dall’altra parte.");
        return;
    }
    gw = GWD[k.level]; gh = GHT[k.level];
    axes = k.level == 0 ? 1 : k.level == 1 ? 1 + rand() % 2 : 3;
    int w = axes & 1 ? gw / 2 : gw, h = axes & 2 ? gh / 2 : gh, x0 = axes & 1 && rand() % 2 ? gw / 2 : 0, y0 = axes & 2 && rand() % 2 ? gh / 2 : 0;
    grow_figure(given, x0, y0, w, h, k.level == 0 ? 6 + rand() % 4 : k.level == 1 ? 9 + rand() % 5 : 7 + rand() % 4);
    int touch = 0;                              /* the figure begins at the mirror, so the whole is one figure */
    for (int y = 0; y < gh; y++) touch |= axes & 1 && (given[y][gw / 2 - 1] || given[y][gw / 2]);
    for (int x = 0; x < gw; x++) touch |= axes == 2 && (given[gh / 2 - 1][x] || given[gh / 2][x]);
    if (!touch) { memset(given, 0, sizeof given); new_mirror(); return; }
    for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) want[y][x] = given[y][x] || (axes & 1 && given[y][gw - 1 - x]) || (axes & 2 && given[gh - 1 - y][x]) || (axes == 3 && given[gh - 1 - y][gw - 1 - x]);
    snprintf(question, sizeof question, "%s", axes == 3 ? "Gli specchi sono due! Clicca i quadretti che mancano nelle altre tre parti." : "Clicca i quadretti che si vedrebbero nello specchio, la linea gialla.");
}
static void new_angle(void)
{
    static const int EASY[4] = {0, 90, 0, 180};
    turn = k.level == 0 ? 0 : rand() % 12 * 30;
    if (k.level == 0) {                         /* only the kind */
        int kind = rand() % 7;
        kind = kind < 3 ? 0 : kind < 4 ? 1 : kind < 6 ? 2 : 3;
        angle = kind == 0 ? 20 + rand() % 11 * 5 : kind == 2 ? 105 + rand() % 12 * 5 : EASY[kind];
        nopt = 4; right_opt = kind;
        snprintf(question, sizeof question, "Che angolo è?");
        return;
    }
    if (k.level == 3) {                         /* work it out: the third angle of a triangle, or the rest of a straight one */
        shape = rand() % 3 > 0;
        if (shape) do { sa = 25 + rand() % 18 * 5; sb = 25 + rand() % 18 * 5; angle = 180 - sa - sb; } while (angle < 20 || angle > 130 || angle == sa || angle == sb);
        else { sa = 22 + rand() % 68 * 2; sb = 0; angle = 180 - sa; }
        int w[5] = {shape ? 180 - sa : 90 - sa, angle + 10, angle - 10, shape ? sa : 200 - sa, angle + 20};
        options(angle, w, 5);
        snprintf(question, sizeof question, shape ? "Quanti gradi misura l’angolo con il punto di domanda?" : "I due angoli insieme ne fanno uno piatto. Quanto misura quello che manca?");
        return;
    }
    int st = k.level == 1 ? 30 : 15, w[6] = {0}, n = 0;
    angle = st * (1 + rand() % (180 / st));
    for (int d = 1; d < 4; d++) for (int s = -1; s < 2; s += 2) { int c = angle + s * d * st; if (c > 0 && c <= 180) w[n++] = c; }
    for (int i = 0; i < 3 && n > 3; i++) { int j = i + rand() % (SDL_min(n, 4) - i), t = w[i]; w[i] = w[j]; w[j] = t; }
    options(angle, w, n);
    snprintf(question, sizeof question, "Quanti gradi misura questo angolo?");
}
static void new_area(void)
{
    gw = 10; gh = 7;
    memset(given, 0, sizeof given);
    if (k.level == 3) {
        shape = 2 + rand() % 2; ask = 0;
        do { sa = 3 + rand() % 6; sb = 2 + rand() % 5; sc = shape == 2 ? 1 + rand() % (sa - 1) : 1 + rand() % 4; } while ((shape == 2 && sa * sb % 2) || (shape == 3 && (sa + sc > 9 || (sa - sc) * sb == 0)));
        int right = shape == 2 ? sa * sb / 2 : sa * sb, w[4] = {shape == 2 ? sa * sb : (sa + sc) * sb, sa + sb, right + sb, right - 1};
        options(right, w, 4);
        snprintf(question, sizeof question, shape == 2 ? "Quanti quadretti copre questo triangolo?" : "Quanti quadretti copre questa figura? Si chiama parallelogramma.");
        return;
    }
    shape = k.level == 2 && rand() % 2; ask = k.level == 0 ? 0 : !shape && rand() % 2;
    int a, p = 0;
    if (shape) {                                /* half of a rectangle */
        do { sa = 2 + rand() % 7; sb = 2 + rand() % 5; } while (sa * sb % 2);
        a = sa * sb / 2;
    } else if (k.level == 0 && rand() % 2) {
        sa = 2 + rand() % 6; sb = 2 + rand() % 4;
        for (int y = 0; y < sb; y++) for (int x = 0; x < sa; x++) given[y + (gh - sb) / 2][x + (gw - sa) / 2] = 1;
        a = sa * sb; p = 2 * (sa + sb);
    } else {
        grow_figure(given, 2, 1, 6, 5, k.level == 0 ? 5 + rand() % 6 : 7 + rand() % 8);
        a = area_of(given); p = border_of(given);
    }
    int right = ask ? p : a, w[4] = {ask ? a : shape ? sa * sb : p ? p : a + 2, right + (ask ? 2 : 1), right - (ask ? 2 : 1), right + (ask ? 4 : 2)};
    options(right, w, 4);
    snprintf(question, sizeof question, "%s", ask ? "Quanto misura il contorno (il perimetro)? Conta i lati." : shape ? "Quanti quadretti copre questo triangolo?" : "Quanti quadretti copre questa figura?");
}
static void new_build(void)
{
    static const int LO[NLV] = {3, 6, 9, 13}, MORE[NLV] = {4, 5, 7, 7};
    int n = LO[k.level] + rand() % MORE[k.level];
    gw = 10; gh = 7;
    grow_figure(want, 1, 1, k.level >= 2 ? 6 : 4, 4, n);
    goal_a = n; goal_p = border_of(want);
    if (k.level) {                              /* sometimes the longest or the shortest border there is */
        int least = 2 * (int)ceil(2 * sqrt(n));
        if (rand() % 3 == 0) goal_p = least;
        if (rand() % 4 == 0) goal_p = 2 * n + 2;
        if (k.level == 3) goal_p = rand() % 2 ? least : least + 2 * (1 + rand() % 3);      /* the shortest border, or nearly: it takes some thought */
    }
    snprintf(question, sizeof question, "Costruisci una figura di un pezzo solo: area %d, perimetro %d.", goal_a, goal_p);
}
static void explain(void)                       /* what the hard words mean, there from the start */
{
    snprintf(info, sizeof info, "%s", k.game == MIRROR ? axes == 4 ? "Conta i quadretti fino allo specchio: quello che è in riga dall’altra parte va in colonna." : "Ogni quadretto ha un gemello, lontano uguale dallo specchio, ma dall’altra parte."
        : k.game == ANGLES ? k.level == 3 ? shape ? "In ogni triangolo i tre angoli insieme fanno 180 gradi." : "Un angolo piatto è di 180 gradi." : k.level ? "Un angolo retto, come quello di un foglio, è di 90 gradi. Uno piatto è di 180." : "Retto: come l’angolo di un foglio. Acuto: più chiuso. Ottuso: più aperto. Piatto: una linea dritta."
        : k.game == AREAS ? ask ? "Il perimetro è il giro attorno alla figura: conta i lati dei quadretti sul bordo scuro." : shape == 2 ? "Prova a dividerlo in due triangoli: ognuno è la metà di un rettangolo." : shape == 3 ? "Taglia il triangolo da una parte e spostalo dall’altra: che cosa diventa?" : "L’area è lo spazio dentro il bordo scuro. Un quadretto vale 1."
        : "Area: quanti quadretti usi. Perimetro: quanto è lungo il giro attorno.");
}
static void new_task(void)
{
    memset(given, 0, sizeof given); memset(mine, 0, sizeof mine); memset(want, 0, sizeof want); memset(bad, 0, sizeof bad); memset(out, 0, sizeof out);
    *info = 0; R.dirty = 0; cur = -1; mode = PLAY; task_at = SDL_GetTicks();
    if (k.game == MIRROR) new_mirror(); else if (k.game == ANGLES) { int a = angle, t = 0; do new_angle(); while (angle == a && t++ < 9); } else if (k.game == AREAS) new_area(); else new_build();
    explain();
}
static void start(void) { R.on = 1; R.level = k.level; R.task = R.slips = R.missed = R.clean = 0; angle = -1; new_task(); store(); }
static void go_on(void) { int d = R.dirty; k.level = R.level; angle = -1; new_task(); R.dirty = d; }      /* the round that was left, with a new figure */
static int stars_now(void) { int n = R.slips + 3 * R.missed; return !n ? 3 : n <= 3 ? 2 : R.clean > NTASK / 2; }     /* pressing all the answers in turn wins nothing */
static void next_task(void)
{
    if (++R.task < NTASK) { new_task(); store(); return; }
    R.on = 0; task_at = SDL_GetTicks();
    int s = stars_now();
    k.done++; if (R.missed * 2 <= NTASK) fatto_bene("geometria", k.level >= 2 && s >= 2); suono(s ? SU_WIN : SU_STAR);
    if (s > *stars_of(k.game, k.level)) *stars_of(k.game, k.level) = (Uint8)s;
    store();
    mode = END; hover = cur = -1;
}
static const char *kind_of(int a) { return a < 90 ? "acuto" : a == 90 ? "retto" : a < 180 ? "ottuso" : "piatto"; }
static void solved(void)
{
    suono(SU_GOOD);
    mode = GOOD; R.clean += !R.dirty;           /* stays until Avanti: there is time to read */
    if (k.game == MIRROR) snprintf(info, sizeof info, "Giusto! È una figura simmetrica.");
    if (k.game == ANGLES && k.level == 3) { if (shape) snprintf(info, sizeof info, "Giusto! 180 − %d − %d = %d.", sa, sb, angle); else snprintf(info, sizeof info, "Giusto! 180 − %d = %d.", sa, angle); }
    else if (k.game == ANGLES) { if (k.level) snprintf(info, sizeof info, "Giusto! %d gradi: è un angolo %s.", angle, kind_of(angle)); else snprintf(info, sizeof info, angle < 90 ? "Giusto! Un angolo acuto è più piccolo di un angolo retto." : angle == 90 ? "Giusto! L’angolo retto è quello di un quadrato: 90 gradi." : angle < 180 ? "Giusto! Un angolo ottuso è più grande di un angolo retto." : "Giusto! L’angolo piatto è una linea dritta: 180 gradi."); }
    if (k.game == AREAS) { if (shape == 3) snprintf(info, sizeof info, "Giusto! È grande come un rettangolo con la stessa base e la stessa altezza: %d × %d = %d.", sa, sb, sa * sb); else if (shape) snprintf(info, sizeof info, "Giusto! È la metà di un rettangolo: %d × %d : 2 = %d.", sa, sb, sa * sb / 2); else snprintf(info, sizeof info, ask ? "Giusto! Il perimetro è %d." : "Giusto! L’area è %d quadretti.", opt[right_opt]); }
    if (k.game == BUILD) snprintf(info, sizeof info, "Giusto! Area %d e perimetro %d.", goal_a, goal_p);
}
static void answer(int i)
{
    if (mode != PLAY || i >= nopt || out[i]) return;
    if (i == right_opt) { solved(); return; }
    suono(SU_BAD);
    out[i] = 1; R.slips++; R.dirty = 1;
    if (k.game == ANGLES && k.level == 3) snprintf(info, sizeof info, "%s", shape ? "No. Somma i due angoli che conosci, poi guarda quanto manca a 180." : "No. Quanto manca per arrivare a 180?");
    else if (k.game == ANGLES) snprintf(info, sizeof info, "%s", k.level == 0 ? "No. Confrontalo con l’angolo di un foglio: quello è retto." : angle < opt[i] ? k.level == 2 ? "No, è più piccolo. Tra una tacca e l’altra ci sono 30 gradi." : "No, è più piccolo. Un angolo retto è di 90 gradi." : k.level == 2 ? "No, è più grande. Tra una tacca e l’altra ci sono 30 gradi." : "No, è più grande. Un angolo retto è di 90 gradi.");
    else snprintf(info, sizeof info, "%s", shape == 3 ? "No. Conta la base e l’altezza: spostando un pezzo diventa un rettangolo." : shape ? "No. Immagina il rettangolo intero: il triangolo è la metà." : ask ? "No. Il perimetro è il contorno: conta i lati, uno per uno." : "No. L’area è lo spazio dentro: conta i quadretti.");
}
static void check_mirror(void)
{
    int extra = 0, miss = 0;
    if (mode != PLAY) return;
    for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) { bad[y][x] = mine[y][x] && !want[y][x]; extra += bad[y][x]; miss += want[y][x] && !given[y][x] && !mine[y][x]; }
    if (!extra && !miss) { solved(); return; }
    suono(SU_BAD);
    R.slips++; R.dirty = 1;
    if (!extra) snprintf(info, sizeof info, miss == 1 ? "Manca ancora un quadretto." : "Mancano ancora %d quadretti.", miss);
    else snprintf(info, sizeof info, "%s", extra == 1 ? "Il quadretto rosso non va bene: conta quanto è lontano dallo specchio." : "I quadretti rossi non vanno bene: conta quanto sono lontani dallo specchio.");
}
static int own_side(int x, int y)               /* in the mirror game the part with the figure can't be changed */
{
    if (k.game != MIRROR) return 0;
    if (given[y][x]) return 1;
    if (axes == 4) { for (int v = 0; v < gh; v++) for (int u = 0; u < gw; u++) if (given[v][u]) return u > v ? x >= y : x <= y; return 0; }
    for (int v = 0; v < gh; v++) for (int u = 0; u < gw; u++) if (given[v][u]) return (!(axes & 1) || (u < gw / 2) == (x < gw / 2)) && (!(axes & 2) || (v < gh / 2) == (y < gh / 2));
    return 0;
}
static void toggle(int x, int y)
{
    if (mode != PLAY || own_side(x, y)) return;
    mine[y][x] = !mine[y][x]; bad[y][x] = 0;
    if (k.game != BUILD) { suono(SU_CLICK); return; }
    int a = area_of(mine), p = border_of(mine);
    explain();
    if (a != goal_a || p != goal_p) suono(SU_CLICK);
    if (a == goal_a && p == goal_p) { if (one_piece(mine)) solved(); else snprintf(info, sizeof info, "I numeri sono giusti, ma la figura deve essere di un pezzo solo."); }
    else if (a == goal_a) snprintf(info, sizeof info, "%s", p > goal_p ? "L’area è giusta. Per accorciare il contorno, metti i quadretti più vicini." : "L’area è giusta. Per allungare il contorno, allunga la figura.");
}

/* ---------------------------------------------------------------- drawing */
static SDL_Rect paper(void) { int q = SDL_min(500 / gw, 344 / gh); return (SDL_Rect){24 + (500 - q * gw) / 2, 112 + (348 - q * gh) / 2, q, q}; }
static void line(double x0, double y0, double x1, double y1, double r, Uint32 c)
{
    int n = SDL_max(1, (int)(hypot(x1 - x0, y1 - y0) / SDL_max(1, r * .6)));
    for (int i = 0; i <= n; i++) disc(scr, x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n, r, c);
}
static void draw_paper(void)
{
    SDL_Rect p = paper();
    int q = p.w;
    rbox(p.x - 8, p.y - 8, q * gw + 16, q * gh + 16, 14, 0xffffff);
    for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) {
        SDL_Rect r = {p.x + x * q, p.y + y * q, q, q};
        int free_cell = (k.game == MIRROR || k.game == BUILD) && mode == PLAY && !own_side(x, y);
        Uint32 c = bad[y][x] ? 0xe5405a : given[y][x] ? INK[k.game] : mine[y][x] ? k.game == MIRROR ? 0x8fd4ff : INK[k.game] : free_cell && (is_hover() || cur == y * gw + x) ? 0xe2d2ff : k.game == MIRROR && own_side(x, y) ? 0xf1ecf8 : 0xffffff;
        box(scr, r, 0xcbbde0);
        box(scr, (SDL_Rect){r.x + 1, r.y + 1, q - 1, q - 1}, c);
        if (cur == y * gw + x) { box(scr, (SDL_Rect){r.x + 1, r.y + 1, q - 1, 3}, NIGHT); box(scr, (SDL_Rect){r.x + 1, r.y + q - 3, q - 1, 3}, NIGHT); box(scr, (SDL_Rect){r.x + 1, r.y + 1, 3, q - 1}, NIGHT); box(scr, (SDL_Rect){r.x + q - 3, r.y + 1, 3, q - 1}, NIGHT); }
        if (free_cell) add(K_CELL, y * gw + x, r);
    }
    if (k.game == MIRROR && axes & 1) box(scr, (SDL_Rect){p.x + gw / 2 * q - 2, p.y - 8, 6, gh * q + 16}, 0xffb21e);
    if (k.game == MIRROR && axes & 2) box(scr, (SDL_Rect){p.x - 8, p.y + gh / 2 * q - 2, gw * q + 16, 6}, 0xffb21e);
    if (k.game == MIRROR && axes == 4) line(p.x, p.y, p.x + gw * q, p.y + gh * q, 3, 0xffb21e);
    if (k.game == AREAS && shape > 1) {
        int x0 = p.x + (gw - sa - (shape == 3 ? sc : 0)) / 2 * q, y0 = p.y + (gh - sb) / 2 * q, w = sa * q, h = sb * q, m = sc * q;
        for (int v = 0; v < h; v++) {
            Uint32 *o = row(scr, y0 + v);
            int a = shape == 2 ? m - m * v / h : m * v / h, b = shape == 2 ? m + (w - m) * v / h : a + w;      /* the parallelogram leans to the left at the top */
            for (int u = a; u < b; u++) o[x0 + u] = mix(o[x0 + u], INK[AREAS], u % q && v % q ? 255 : 190);
        }
        if (shape == 2) { line(x0 + m, y0, x0, y0 + h, 2, NIGHT); line(x0 + m, y0, x0 + w, y0 + h, 2, NIGHT); line(x0, y0 + h, x0 + w, y0 + h, 2, NIGHT); }
        else { line(x0, y0, x0 + w, y0, 2, NIGHT); line(x0 + w, y0, x0 + w + m, y0 + h, 2, NIGHT); line(x0 + w + m, y0 + h, x0 + m, y0 + h, 2, NIGHT); line(x0 + m, y0 + h, x0, y0, 2, NIGHT); }
    } else if (k.game == AREAS && shape) {             /* a right-angled triangle, with the squares showing through */
        int x0 = p.x + (gw - sa) / 2 * q, y0 = p.y + (gh - sb) / 2 * q, w = sa * q, h = sb * q;
        for (int v = 0; v < h; v++) {
            Uint32 *o = row(scr, y0 + v);
            for (int u = 0; u <= (v + 1) * w / h && u < w; u++) o[x0 + u] = mix(o[x0 + u], INK[AREAS], u % q && v % q ? 255 : 190);
        }
        line(x0, y0, x0, y0 + h, 2, NIGHT); line(x0, y0 + h, x0 + w, y0 + h, 2, NIGHT); line(x0, y0, x0 + w, y0 + h, 2, NIGHT);
    } else if (k.game == AREAS) for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) if (given[y][x]) {     /* a dark outline */
        int X = p.x + x * q, Y = p.y + y * q;
        if (!x || !given[y][x - 1]) box(scr, (SDL_Rect){X - 1, Y - 1, 4, q + 3}, NIGHT);
        if (x == gw - 1 || !given[y][x + 1]) box(scr, (SDL_Rect){X + q - 2, Y - 1, 4, q + 3}, NIGHT);
        if (!y || !given[y - 1][x]) box(scr, (SDL_Rect){X - 1, Y - 1, q + 3, 4}, NIGHT);
        if (y == gh - 1 || !given[y + 1][x]) box(scr, (SDL_Rect){X - 1, Y + q - 2, q + 3, 4}, NIGHT);
    }
}
static void draw_angle(int cx, int cy, int len, int from, int a, double r)
{
    double t0 = -from * M_PI / 180, t1 = -(from + a) * M_PI / 180;
    if (a == 90 && k.level == 0 && len > 100) {         /* the sign of the right angle */
        double q = len * .16;
        line(cx + q * cos(t0), cy + q * sin(t0), cx + q * (cos(t0) + cos(t1)), cy + q * (sin(t0) + sin(t1)), r * .6, 0xff9a80);
        line(cx + q * cos(t1), cy + q * sin(t1), cx + q * (cos(t0) + cos(t1)), cy + q * (sin(t0) + sin(t1)), r * .6, 0xff9a80);
    } else for (int d = 0; d <= a; d += 2) { double t = -(from + d) * M_PI / 180; disc(scr, cx + len * .24 * cos(t), cy + len * .24 * sin(t), r * .6, 0xff9a80); }
    if (k.level == 2 && len > 100) for (int d = 0; d <= 180; d += 30) {      /* marks every 30 degrees, to judge the others by */
        double t = -(from + d) * M_PI / 180;
        line(cx + len * .72 * cos(t), cy + len * .72 * sin(t), cx + len * .8 * cos(t), cy + len * .8 * sin(t), 1.6, 0xb9a6d3);
    }
    line(cx, cy, cx + len * cos(t0), cy + len * sin(t0), r, NIGHT);
    line(cx, cy, cx + len * cos(t1), cy + len * sin(t1), r, NIGHT);
    disc(scr, cx, cy, r * 1.7, 0xff7a5c);
}
static void draw_reasoning(void)                /* a triangle with two known angles, or a straight line with a ray */
{
    char s[20];
    if (!shape) {
        double t = (180 - sa) * M_PI / 180;     /* the known angle is on the left */
        for (int d = 0; d <= 180; d += 2) { double u = d * M_PI / 180; disc(scr, 274 + 50 * cos(u), 360 - 50 * sin(u), 2.2, d > 180 - sa ? 0xff9a80 : 0x7ab8ff); }
        line(74, 360, 474, 360, 3.5, NIGHT); line(274, 360, 274 + 210 * cos(t), 360 - 210 * sin(t), 3.5, NIGHT);
        disc(scr, 274, 360, 6, 0xff7a5c);
        double a = (180 - sa / 2.0) * M_PI / 180, b = (180 - sa) / 2.0 * M_PI / 180;
        snprintf(s, sizeof s, "%d°", sa);
        text(f20, s, 274 + (int)(92 * cos(a)), 348 - (int)(84 * sin(a)), DARK, 1, 0); text(f28, "?", 274 + (int)(92 * cos(b)), 344 - (int)(84 * sin(b)), DARK, 1, 0);
        return;
    }
    double A = sa * M_PI / 180, B = sb * M_PI / 180, c = 1, h = c * sin(A) * sin(B) / sin(A + B), px = h / tan(A);      /* base 1; the unknown angle on top */
    double lo = SDL_min(0, px), hi = SDL_max(1, px), z = SDL_min(330 / (hi - lo), 215 / h), x0 = 274 - (lo + hi) / 2 * z, y0 = 286 + h * z / 2;
    double X[3] = {x0, x0 + z, x0 + px * z}, Y[3] = {y0, y0, y0 - h * z}, mx = (X[0] + X[1] + X[2]) / 3, my = (Y[0] + Y[1] + Y[2]) / 3;
    for (int i = 0; i < 3; i++) line(X[i], Y[i], X[(i + 1) % 3], Y[(i + 1) % 3], 3.5, NIGHT);
    for (int i = 0; i < 3; i++) {
        double d = hypot(mx - X[i], my - Y[i]), far = -28;               /* outside the triangle: inside a narrow corner there is no room */
        disc(scr, X[i], Y[i], 6, i == 2 ? 0x2f8be8 : 0xff7a5c);
        if (i < 2) snprintf(s, sizeof s, "%d°", i ? sb : sa); else snprintf(s, sizeof s, "?");
        text(i < 2 ? f18 : f28, s, (int)(X[i] + (mx - X[i]) / d * far), (int)(Y[i] + (my - Y[i]) / d * far) - (i < 2 ? 11 : 16), DARK, 1, 0);
    }
}
static void draw_play(void)
{
    static const char *KIND[4] = {"acuto", "retto", "ottuso", "piatto"};
    char s[60];
    put(plain, scr, 0, 0);
    nitems = 0;
    header(GNAME[k.game], 1);
    for (int i = 0; i < NTASK; i++) disc(scr, 584 + i * 27, 32, i == R.task ? 10 : 7, i < R.task ? 0x6fd38b : i == R.task ? 0xffffff : MAUVE);
    text(f18, question, W / 2, 68, WHITE, 1, 770);
    if (k.game == ANGLES) {
        rbox(24, 104, 500, 364, 18, 0xffffff);
        if (k.level == 3) draw_reasoning();
        else {
        double mid = -(turn + angle / 2.0) * M_PI / 180;        /* the drawing stands in the middle of the sheet */
        draw_angle(274 - (int)(60 * cos(mid)), 286 - (int)(60 * sin(mid)), 150, turn, angle, 3.5);
        }
    } else draw_paper();
    if (k.game == ANGLES || k.game == AREAS) for (int i = 0; i < nopt; i++) {
        SDL_Rect r = {544 + i % 2 * 122, 112 + i / 2 * 76, 114, 66};
        int good = mode == GOOD && i == right_opt, kinds = k.game == ANGLES && !k.level;
        if (is_hover() && !out[i] && mode == PLAY) rbox(r.x - 4, r.y - 4, r.w + 8, r.h + 8, 20, SUN);
        rbox(r.x, r.y, r.w, r.h, 16, good ? 0x6fd38b : out[i] ? PLUM : 0xffffff);
        if (kinds) snprintf(s, sizeof s, "%s", KIND[i]); else snprintf(s, sizeof s, k.game == ANGLES ? "%d°" : "%d", opt[i]);
        text(kinds ? f20 : f28, s, r.x + 57, r.y + (66 - TTF_FontHeight(kinds ? f20 : f28)) / 2, out[i] ? (SDL_Color){140, 118, 165, 255} : DARK, 1, 0);
        add(K_OPT, i, r);
    }
    if (k.game == BUILD) for (int i = 0; i < 2; i++) {
        int v = i ? border_of(mine) : area_of(mine), g = i ? goal_p : goal_a;
        rbox(544, 112 + i * 76, 236, 66, 16, v == g ? 0x6fd38b : PLUM);
        text(f18, i ? "Perimetro" : "Area", 562, 134 + i * 76, v == g ? DARK : WHITE, 0, 0);
        snprintf(s, sizeof s, "%d su %d", v, g);
        text(f20, s, 764, 133 + i * 76, v == g ? DARK : WHITE, 2, 0);
    }
    if (k.game == MIRROR) pill(544, 112, 236, 50, "Controlla", K_CHECK, 0, SUN, DARK);
    int y = k.game == MIRROR ? 180 : 272;
    rbox(544, y, 236, 130, 16, NIGHT);
    para(f16, info, 558, y + 13, 212, 22, mode == GOOD ? YELLOW : WHITE);
    if (mode == GOOD) pill(544, 418, 236, 44, "Avanti", K_NEXT, 0, 0x6fd38b, DARK);
    else pill(544, 418, 236, 44, "Salta", K_SKIP, 0, 0xffffff, DARK);
}
static void draw_menu(void)
{
    static const Uint8 A[4][3] = {{0, 1, 1}, {1, 1, 0}, {0, 1, 1}, {0, 0, 1}};
    char s[80];
    put(plain, scr, 0, 0);
    nitems = 0;
    header("Geometria", 0);
    for (int i = 0; i < NGAME; i++) {
        int x = 24 + i * 191, y = 78, on = i == k.game;
        if (on || is_hover()) rbox(x - 4, y - 4, 187, 178, 24, on ? SUN : MAUVE);
        rbox(x, y, 179, 170, 20, on ? MAUVE : PLUM);
        rbox(x + 32, y + 14, 115, 80, 10, 0xffffff);
        if (i == MIRROR) { for (int v = 0; v < 4; v++) for (int u = 0; u < 6; u++) if (A[v][u < 3 ? u : 5 - u]) box(scr, (SDL_Rect){x + 41 + u * 16, y + 22 + v * 16, 15, 15}, u < 3 ? INK[0] : 0xc4e8ff); box(scr, (SDL_Rect){x + 87, y + 17, 4, 74}, 0xffb21e); }
        if (i == ANGLES) draw_angle(x + 64, y + 80, 62, 0, 50, 2.4);
        if (i == AREAS) for (int v = 0; v < 3; v++) for (int u = 0; u < 4; u++) if (v < 2 || u < 2) box(scr, (SDL_Rect){x + 52 + u * 20, y + 24 + v * 20, 19, 19}, INK[2]);
        if (i == BUILD) for (int v = 0; v < 3; v++) for (int u = 0; u < 5; u++) box(scr, (SDL_Rect){x + 41 + u * 20, y + 24 + v * 20, 19, 19}, (u + v) % 4 == 1 || v == 1 ? INK[3] : 0xe9dff5);
        text(f20, GNAME[i], x + 89, y + 102, WHITE, 1, 170);
        text(f15, GSUB[i], x + 89, y + 130, on ? WHITE : LILAC, 1, 174);
        add(K_GAME, i, (SDL_Rect){x, y, 179, 170});
    }
    for (int i = 0; i < NLV; i++) {
        pill(24 + i * 191, 276, 179, 46, LNAME[i], K_LEVEL, i, i == k.level ? SUN : PLUM, i == k.level ? DARK : WHITE);
        for (int j = 0; j < 3; j++) disc(scr, 89 + i * 191 + j * 24, 342, 7, j < *stars_of(k.game, i) ? SUN : MAUVE);
    }
    if (R.on && R.level == k.level) snprintf(s, sizeof s, "Sei arrivato alla prova %d di %d.", R.task + 1, NTASK);
    else if (R.on) snprintf(s, sizeof s, "Se giochi qui, si chiude la partita lasciata a metà: %s.", LNAME[R.level]);
    else snprintf(s, sizeof s, "Una partita sono %d prove. Senza errori vinci 3 stelle.", NTASK);
    text(f16, s, W / 2, 368, LILAC, 1, 0);
    if (R.on && R.level == k.level) { pill(190, 408, 200, 48, "Nuova partita", K_START, 0, 0xffffff, DARK); pill(410, 408, 200, 48, "Continua", K_GOON, 0, SUN, DARK); }
    else pill(300, 408, 200, 48, "Gioca", K_START, 0, SUN, DARK);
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
    snprintf(s, sizeof s, "Prove risolte: %d su %d", NTASK - R.missed, NTASK);
    text(f20, s, W / 2, 252, YELLOW, 1, 0);
    snprintf(s, sizeof s, R.slips == 1 ? "Con un errore" : R.slips ? "Con %d errori" : "Senza errori", R.slips);
    text(f18, s, W / 2, 288, WHITE, 1, 0);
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
    if (getenv("EEE_TRACE") && mode == PLAY) {          /* for the tests: the answer */
        printf("TASK %d %d %d %d %d |", k.game, R.task, right_opt, goal_a, goal_p);
        for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) if (want[y][x] && !given[y][x]) printf(" %d,%d", x, y);
        printf("\n"); fflush(stdout);
    }
}

/* ---------------------------------------------------------------- input */
static void choose(int g) { k.game = g; if (R.on) k.level = R.level; }
static int press(int kind, int arg)
{
    if ((kind == K_SKIP || kind == K_MENU || kind == K_AGAIN) && SDL_GetTicks() - task_at < 600) return 1;
    switch (kind) {
    case K_BACK: if (mode == MENU) return 0; if (mode == GOOD) { next_task(); if (mode == END) break; } mode = MENU; hover = -1; store(); break;
    case K_GAME: choose(arg); break;
    case K_GOON: go_on(); break;
    case K_LEVEL: k.level = arg; break;
    case K_START: case K_AGAIN: start(); break;
    case K_MENU: mode = MENU; break;
    case K_CELL: toggle(arg % gw, arg / gw); break;
    case K_CHECK: check_mirror(); break;
    case K_OPT: answer(arg); break;
    case K_SKIP: R.missed++; next_task(); break;
    case K_NEXT: next_task(); break;
    }
    return 1;
}
static int key(SDL_KeyboardEvent *e)
{
    SDL_Keycode s = e->keysym.sym;
    if (kit_key(e)) return 1;
    int enter = !e->repeat && (s == SDLK_RETURN || s == SDLK_KP_ENTER), dx = (s == SDLK_RIGHT) - (s == SDLK_LEFT), dy = (s == SDLK_DOWN) - (s == SDLK_UP);
    if (s == SDLK_ESCAPE) return e->repeat ? 1 : press(K_BACK, 0);
    if (mode == MENU) {
        if (dx) choose((k.game + dx + NGAME) % NGAME);
        if (dy) k.level = (k.level + dy + NLV) % NLV;
        if (enter) { if (R.on && R.level == k.level) go_on(); else start(); }
    } else if (mode == END) { if (enter) start(); }
    else if (mode == GOOD) { if (enter) next_task(); }
    else if (k.game == ANGLES || k.game == AREAS) { int n = e->keysym.scancode >= SDL_SCANCODE_1 && e->keysym.scancode <= SDL_SCANCODE_4 ? (int)e->keysym.scancode - SDL_SCANCODE_1 : -1; if (n >= 0 && !e->repeat) answer(n); }
    else {
        if (dx || dy) { if (cur < 0) cur = gh / 2 * gw + gw / 2; else cur = (cur / gw + dy + gh) % gh * gw + (cur % gw + dx + gw) % gw; }
        if (s == SDLK_SPACE && !e->repeat && cur >= 0) toggle(cur % gw, cur / gw);
        if (enter && k.game == MIRROR) check_mirror();
    }
    return 1;
}
static int at(int x, int y)
{
    for (int i = nitems - 1; i >= 0; i--) if (SDL_PointInRect(&(SDL_Point){x, y}, &items[i].r)) return i;
    return -1;
}

/* ---------------------------------------------------------------- the "?" */
static void help_tips(void)
{
    if (mode == MENU) {
        aiuto_say("Quattro giochi con figure, angoli e misure. Una partita sono otto prove. In Esperto si impara la geometria delle medie.");
        aiuto_item(K_GAME, -1, "Scegli il gioco: ognuno allena una cosa diversa.");
        aiuto_item(K_LEVEL, -1, "Scegli quanto è difficile. I cerchietti gialli sono le stelle che hai già vinto.");
        aiuto_item(K_GOON, -1, "Riprende la partita lasciata a metà.");
        aiuto_item(K_START, -1, "Comincia da capo. Senza errori vinci tre stelle.");
    } else if (mode == PLAY) {
        aiuto_say(k.game == MIRROR ? "Completa la figura: la linea gialla è uno specchio e ogni quadretto ha il suo gemello dall’altra parte." : k.game == ANGLES && k.level == 3 ? "Qui non basta guardare: gli angoli di un triangolo insieme fanno sempre 180 gradi." : k.game == ANGLES ? "Guarda quanto è aperto l’angolo. Un angolo retto, come quello di un foglio, è di 90 gradi." :
            k.game == AREAS ? "L’area è quanti quadretti stanno dentro. Il perimetro è quanto è lungo il bordo." : "Costruisci una figura con l’area e il perimetro che ti chiedo.");
        aiuto_item(K_CELL, -1, k.game == MIRROR ? "Clicca i quadretti per colorarli, o trascina per colorarne tanti. Un altro clic li toglie." : "Clicca i quadretti per metterli o toglierli. Devono toccarsi con un lato.");
        aiuto_item(K_OPT, -1, "Clicca la risposta giusta, o premi il suo tasto da 1 a 4.");
        aiuto_item(K_CHECK, -1, "Quando hai finito, controlla. I quadretti sbagliati si vedono subito.");
        aiuto_area(544, 160, 236, 250, "Qui trovi la spiegazione: se una parola è nuova, leggila qui.");
        aiuto_item(K_SKIP, -1, "Troppo difficile? Salta e passa a un’altra prova.");
    } else if (mode == GOOD) aiuto_item(K_NEXT, -1, "Guarda la risposta con calma, poi vai avanti.");
    else aiuto_say("Tre stelle: nessun errore. Puoi rigiocare quando vuoi: resta sempre il risultato migliore.");
}

int main(void)
{
    kit_start("Geometria");
    aiuto_tell = help_tips;
    srand((unsigned)time(NULL) ^ (unsigned)getpid() << 8);
    SDL_Surface *b = pic("bg_plain");
    plain = SDL_ConvertSurface(b, scr->format, 0);
    if (!plain) return 1;
    SDL_FreeSurface(b);
    SDL_SetSurfaceBlendMode(plain, SDL_BLENDMODE_NONE);
    f36 = font("Rubik-Bold", 36);
    home[0] = pic("b_esci"); home[1] = pic("b_esci_f"); back[0] = pic("b_indietro"); back[1] = pic("b_indietro_f");
    star[0] = pic("sistema_stella0"); star[1] = pic("sistema_stella1");
    load();
    printf("geometria ready after %u ms\n", SDL_GetTicks());
    fflush(stdout);
    draw();
    int paint = -1;                             /* dragging over the squares: 1 puts, 0 takes away */
    for (;;) {
        SDL_Event ev;
        int again = 0;
        if (SDL_WaitEventTimeout(&ev, 500)) do switch (ev.type) {
            case SDL_QUIT: if (mode == GOOD) next_task(); store(); return 0;
            case SDL_WINDOWEVENT: again = 1; break;
            case SDL_KEYDOWN: if (!key(&ev.key)) { store(); return 0; } again = 1; break;
            case SDL_MOUSEMOTION: {
                int h = at(ev.motion.x, ev.motion.y);
                if (cur >= 0) { cur = -1; again = 1; }
                if (!(ev.motion.state & SDL_BUTTON_LMASK)) paint = -1;
                if (h != hover) { hover = h; again = 1; if (paint >= 0 && h >= 0 && items[h].kind == K_CELL) { int c = items[h].arg; if (mine[c / gw][c % gw] != paint) toggle(c % gw, c / gw); } }
                break; }
            case SDL_MOUSEBUTTONDOWN: {
                if (ev.button.button != SDL_BUTTON_LEFT) break;
                int i = at(ev.button.x, ev.button.y);
                if (i >= 0 && items[i].kind == K_CELL) paint = !mine[items[i].arg / gw][items[i].arg % gw];
                if (i >= 0 && !press(items[i].kind, items[i].arg)) { store(); return 0; }
                if (mode != PLAY) paint = -1;
                again = 1;
                draw();                         /* the buttons may have changed: later clicks must find the new ones */
                break; }
            case SDL_MOUSEBUTTONUP: paint = -1; break;
        } while (SDL_PollEvent(&ev));
        if (again) {
            int x, y;
            draw();
            SDL_GetMouseState(&x, &y);
            int h = at(x, y);
            if (h != hover) { hover = h; draw(); }
        }
    }
}
