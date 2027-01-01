/* Bandiere: the flags of the world. Say whose flag it is, find a flag among others, colour one from memory, invent your own; and all 197 to look at.
   Countries and facts: mondo_dati.h, shared with Mondo. Pictures and bandiere_dati.h are made by art_bandiere.py from flag-icons (MIT licence, art/mondo_bandiere_licenza.txt). */
#include "kit.h"
#include <stddef.h>
#include "suoni.h"
#include "premi.h"
#include "comune.h"
#include "art/mondo_dati.h"
#include "art/bandiere_dati.h"

#define NLV 4
#define NQ 10                                   /* questions in a game */
#define NP 5                                    /* flags to colour in a game */
#define FW 320
#define FH 240
#define MARK "EEEBAND1"                         /* closes a saved flag */
enum { MENU, PLAY, GOOD, PEEK, END, ALBUM, CARD, MAKE, OPEN };
enum { NAME, FIND, COLOUR, NGAME, INVENT = NGAME };
enum { K_BACK, K_GAME, K_LEVEL, K_START, K_ALBUM, K_OPT, K_NEXT, K_AGAIN, K_MENU, K_AREA, K_INK, K_CHECK, K_PEEK, K_SKIP, K_CONT, K_PREV, K_FOLL, K_FLAG, K_PATTERN, K_SIGN, K_PLACE, K_SIZE, K_SAVE, K_OPEN, K_CHANCE, K_FILE, K_NEW, K_UNDO, K_REDO };
typedef struct { SDL_Rect r; int kind, arg; } Item;
typedef struct { Uint8 pattern, col[6], sign, scol, place, size, pad[5]; } Mine;                /* an invented flag, saved as it is at the end of the picture */

static const char *GNAME[NGAME + 1] = {"Di chi è?", "Trova la bandiera", "Colora", "Inventa"}, *GSUB[NGAME + 1] = {"indovina il Paese", "una sola è giusta", "come te la ricordi?", "la tua bandiera"};
static const char *LNAME[NLV] = {"Facile", "Medio", "Difficile", "Esperto"};
static const char *CNAME[7] = {"", "Europa", "Africa", "Asia", "Nord America", "Sud America", "Oceania"};
static const char *KNOWN = "ITA FRA DEU ESP GBR IRL PRT GRC CHE SWE NOR DNK FIN NLD BEL AUT POL UKR USA CAN MEX BRA ARG CHN JPN IND KOR AUS NZL EGY MAR ZAF TUR HRV JAM CUB";
#define NCOL 8
#define NPAT 12
#define NSIGN 10
#define CHIP 0x633292                           /* seen on every part of the background */
static const Uint32 COL[NCOL] = {0xd62832, 0xff821e, 0xffd228, 0x148c46, 0x5ab4eb, 0x14328c, 0xffffff, 0x141418};
static const SDL_Color YELLOW = {255, 212, 92, 255};

static SDL_Surface *plain, *home[2], *back[2], *star[2], *arrow[2][2], *card, *card_f, *sheet;
static SDL_Surface *big, *opic[6], *zone, *mypic;
static TTF_Font *f13;
static Item items[90];
static int nitems, hover = -1, mode, cur = -1;
static struct { char mark[8]; int game, level; Uint8 stars[NGAME][NLV], seen[NC + 1]; Mine my; Uint8 changed; char name[256]; } keep = {.mark = "BANDIER1"};       /* seen: recognised at least once; my, name: the flag being invented, kept every few seconds */
static int ask, asked[NQ], nasked, opt[6], nopt, right_opt, out[6], slips, missed, dirty, cont = 1, page, who, newstars;
static int paint_i, area_col[13], ink, peeked, bad[13], ax[13], ay[13];
static Uint32 task_at, peek_until;
static Mine my = {0, {3, 6, 0, 2, 5, 1}, 0, 2, 0, 1, {0}};
static int changed_mine, nundo, nredo;
static Mine undo[40], redo[40];
static char name[256], info[260];
static SDL_Surface *thumbs[8];

/* ---------------------------------------------------------------- saving */
static void path(char *p, size_t n) { const char *h = getenv("HOME"); snprintf(p, n, "%s/.bandiere", h ? h : "/tmp"); }
static void sound_mine(Mine *m)
{
    m->pattern %= NPAT; m->sign %= NSIGN; m->scol %= NCOL; m->place %= 3; m->size %= 3;
    for (int i = 0; i < 6; i++) m->col[i] %= NCOL;
}
static void load(void)
{
    char p[700];
    static typeof(keep) t;
    path(p, sizeof p);
    FILE *f = fopen(p, "rb");
    if (!f) return;
    if (fread(&t, 1, sizeof t, f) >= offsetof(typeof(keep), my) && !memcmp(t.mark, keep.mark, 8) && (unsigned)t.game <= NGAME && (unsigned)t.level < NLV) {
        keep = t;
        for (int g = 0; g < NGAME; g++) for (int l = 0; l < NLV; l++) keep.stars[g][l] = SDL_min(3, keep.stars[g][l]);
        for (int i = 0; i <= NC; i++) keep.seen[i] = !!keep.seen[i];
        if (keep.changed) { my = keep.my; sound_mine(&my); changed_mine = 1; snprintf(name, sizeof name, "%.255s", strchr(keep.name, '/') ? "" : keep.name); }
    }
    fclose(f);
}
static void store(void)
{
    char p[700], t[720];
    keep.my = my; keep.changed = changed_mine != 0; memcpy(keep.name, name, sizeof name);
    path(p, sizeof p);
    snprintf(t, sizeof t, "%s.tmp", p);
    FILE *f = fopen(t, "wb");
    int ok = f && fwrite(&keep, sizeof keep, 1, f) == 1 && !fflush(f) && !fsync(fileno(f));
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
    char line[300] = "", trial[600];
    int tw;
    while (*s) {
        int n = (int)strcspn(s, " ");
        snprintf(trial, sizeof trial, "%s%s%.*s", line, *line ? " " : "", n, s);
        TTF_SizeUTF8(f, trial, &tw, NULL);
        if (tw > w && *line) { text(f, line, x, y, c, 0, 0); y += lh; snprintf(line, sizeof line, "%.*s", n, s); }
        else snprintf(line, sizeof line, "%.299s", trial);
        s += n; while (*s == ' ') s++;
    }
    text(f, line, x, y, c, 0, 0);
}
static void header(const char *s, int inside)
{
    put((inside ? back : home)[is_hover()], scr, 12, 2);
    add(K_BACK, 0, (SDL_Rect){20, 10, 118, 44});
    text(f28, s, 204, 14, WHITE, 0, 330);
}
static void arrows(int x0, int x1, int on0, int on1)
{
    for (int i = 0; i < 2; i++) {
        int on = i ? on1 : on0, x = i ? x1 : x0;
        SDL_SetSurfaceAlphaMod(arrow[i][0], on ? 255 : 90);
        put(arrow[i][on && is_hover()], scr, x - 8, 2);
        if (on) add(i ? K_FOLL : K_PREV, 0, (SDL_Rect){x, 10, 44, 44});
    }
}
static SDL_Surface *load_flag(int i) { char n[40]; snprintf(n, sizeof n, "bandiere_%s", CO[i].code); return pic(n); }
static void framed(SDL_Surface *s, int x, int y) { if (s) { box(scr, (SDL_Rect){x - 2, y - 2, s->w + 4, s->h + 4}, 0xcbb8e2); put(s, scr, x, y); } }
static void small_flag(int i, int x, int y) { SDL_BlitSurface(sheet, &(SDL_Rect){(i - 1) % 14 * 72, (i - 1) / 14 * 54, 72, 54}, scr, &(SDL_Rect){x, y, 0, 0}); }
static void set(SDL_Surface **p, SDL_Surface *s) { SDL_FreeSurface(*p); *p = s; }

/* ---------------------------------------------------------------- questions */
static int is_known(int i) { return strstr(KNOWN, CO[i].code) != NULL; }
static int twin(int i) { return !strcmp(CO[i].code, "TCD") || !strcmp(CO[i].code, "MCO") || !strcmp(CO[i].code, "LUX"); }     /* the same flags as Romania, Indonesia and (nearly) the Netherlands: only to look at */
static int in_pool(int i) { return !twin(i) && (keep.level > 1 || is_known(i) || (keep.level == 1 && CO[i].rank < 12)); }
static int fresh(int i) { for (int j = 0; j < nasked; j++) if (asked[j] == i) return 0; return 1; }
static int alike(int a, int b) { for (int j = 0; j < 3; j++) if (ALIKE[a][j] == b || ALIKE[b][j] == a) return 1; return 0; }
static void new_question(void)
{
    int n = 0;
    do ask = 1 + rand() % NC; while (!in_pool(ask) || !fresh(ask));
    asked[nasked++] = ask;
    nopt = keep.game == FIND && keep.level > 1 ? 6 : 4;
    opt[n++] = ask;
    for (int tries = 0; n < nopt; tries++) {
        int c = keep.level == 3 && tries < 40 ? ALIKE[ask][rand() % 6] : 1 + rand() % NC, ok = !twin(c);
        if (keep.level < 2) ok &= in_pool(c) && (!alike(ask, c) || tries > 300);
        if (keep.level == 2 && tries < 200) ok &= CO[c].cont == CO[ask].cont;
        for (int j = 0; j < n; j++) ok &= opt[j] != c;
        if (ok) opt[n++] = c;
    }
    for (int i = nopt - 1; i > 0; i--) { int j = rand() % (i + 1), t = opt[i]; opt[i] = opt[j]; opt[j] = t; }
    for (int i = 0; i < nopt; i++) if (opt[i] == ask) right_opt = i;
    if (keep.game == NAME) set(&big, load_flag(ask));
    else for (int i = 0; i < nopt; i++) { SDL_Surface *f = load_flag(opt[i]); set(&opic[i], smaller(f, 160, 120)); if (opic[i] != f) SDL_FreeSurface(f); }
}
static void ranges(int *lo, int *hi)            /* the flags to colour go from the simplest to the richest */
{
    static const int MOST[NLV] = {3, 3, 5, 12};
    *lo = 0; *hi = 0;
    for (int i = 0; i < NPAINT; i++) { if (keep.level > 1 && PAINT[i].n <= MOST[keep.level - 1]) *lo = i + 1; if (PAINT[i].n <= MOST[keep.level]) *hi = i; }
}
static void new_paint(void)
{
    int lo, hi;
    char n[40];
    ranges(&lo, &hi);
    do { paint_i = lo + rand() % (hi - lo + 1); ask = PAINT[paint_i].who; } while (!fresh(ask) || (keep.level == 0 && !is_known(ask) && rand() % 8));
    asked[nasked++] = ask;
    set(&big, load_flag(ask));
    snprintf(n, sizeof n, "bandiere_z_%s", CO[ask].code);
    SDL_Surface *g = pic(n), *z = SDL_ConvertSurfaceFormat(g, SDL_PIXELFORMAT_ARGB8888, 0);
    SDL_FreeSurface(g);
    if (!z) exit(1);
    for (int y = 0; y < z->h; y++) for (int x = 0; x < z->w; x++) row(z, y)[x] = SDL_min(12, ((row(z, y)[x] & 255) + 10) / 20);       /* the number of the area */
    set(&zone, z);
    memset(bad, 0, sizeof bad);
    for (int i = 0; i < 13; i++) area_col[i] = -1;
    int most[13] = {0};                         /* a point well inside each area, for the keyboard and for the red mark */
    for (int y = 4; y < FH - 4; y += 4) for (int x = 4; x < FW - 4; x += 4) {
        int a = (int)row(z, y)[x], r = 1;
        while (r < 40 && x - r >= 0 && y - r >= 0 && x + r < FW && y + r < FH && (int)row(z, y)[x - r] == a && (int)row(z, y)[x + r] == a && (int)row(z, y - r)[x] == a && (int)row(z, y + r)[x] == a) r++;
        if (r > most[a]) { most[a] = r; ax[a] = x; ay[a] = y; }
    }
    peeked = 0; ink = 0;
}
static void next_task(void)
{
    if (nasked == (keep.game == COLOUR ? NP : NQ)) {
        int n = slips + 2 * missed;
        newstars = n == 0 ? 3 : n <= 2 ? 2 : n <= 5;
        if (newstars > keep.stars[keep.game][keep.level]) keep.stars[keep.game][keep.level] = (Uint8)newstars;
        store(); ripasso_salva(); if (missed * 2 <= nasked) fatto_bene("bandiere", keep.level >= 2 && newstars >= 2); suono(newstars ? SU_WIN : SU_STAR);
        mode = END; hover = cur = -1; task_at = SDL_GetTicks();
        return;
    }
    memset(out, 0, sizeof out); *info = 0; dirty = 0; cur = hover = -1;
    if (keep.game == COLOUR) new_paint(); else new_question();
    mode = PLAY; task_at = SDL_GetTicks();
}
static void start(void) { nasked = slips = missed = 0; next_task(); }
static void solved(void)
{
    suono(SU_GOOD);
    if (!dirty) {
        static const char *SAME[3][2] = {{"ROU", "TCD"}, {"IDN", "MCO"}, {"NLD", "LUX"}};        /* the twins are never asked: they come with their brothers */
        keep.seen[ask] = 1;
        for (int j = 0; j < 3; j++) if (!strcmp(CO[ask].code, SAME[j][0])) for (int i = 1; i <= NC; i++) if (!strcmp(CO[i].code, SAME[j][1])) keep.seen[i] = 1;
    }
    mode = GOOD; hover = -1;
    snprintf(info, sizeof info, keep.game == NAME ? "%s. %s" : "Giusto! %s. %s", CO[ask].name, CO[ask].fact);
}
/* the flag goes to the Ripasso: a missed one comes back on other days (ripasso.h) */
static void remember(int good)
{
    char key[24], p[24];
    const char *no[3] = {NULL, NULL, NULL};
    int n = 0;
    snprintf(key, sizeof key, "%s", CO[ask].code); snprintf(p, sizeof p, "bandiere_%s", CO[ask].code);
    for (int j = 0; j < nopt && n < 3; j++) if (opt[j] != ask) no[n++] = CO[opt[j]].name;
    ripasso("bandiere", key, good, R_SCELTA, p, "Di quale Paese è questa bandiera?", CO[ask].name, no[0], no[1], no[2]);
}
static void answer(int i)
{
    if (mode != PLAY || i < 0 || i >= nopt || out[i]) return;
    if (!dirty) remember(i == right_opt);
    if (i == right_opt) { solved(); return; }
    suono(SU_BAD);
    out[i] = 1;
    if (!dirty) slips++;
    dirty = 1;
    snprintf(info, sizeof info, keep.game == NAME ? "No, la bandiera di questo Paese è un’altra: %s." : "No, questa è la bandiera di questo Paese: %s.", CO[opt[i]].name);
}
static int same_ink(int a, int want)            /* light and dark blue are the same, unless the flag has both */
{
    int four = 0, five = 0;
    for (int i = 0; i < PAINT[paint_i].n; i++) { four |= PAINT[paint_i].col[i] == 4; five |= PAINT[paint_i].col[i] == 5; }
    return a == want || (a > 3 && a < 6 && want > 3 && want < 6 && !(four && five));
}
static void check_paint(void)
{
    int wrong = 0, empty = 0;
    if (mode != PLAY) return;
    for (int i = 1; i <= PAINT[paint_i].n; i++) { if (area_col[i] < 0) empty++; else if (!same_ink(area_col[i], PAINT[paint_i].col[i - 1])) wrong++; }
    if (empty) { snprintf(info, sizeof info, empty == 1 ? "Manca ancora una parte da colorare." : "Mancano ancora %d parti da colorare.", empty); return; }
    if (!wrong) { solved(); return; }
    for (int i = 1; i <= PAINT[paint_i].n; i++) bad[i] = !same_ink(area_col[i], PAINT[paint_i].col[i - 1]);
    suono(SU_BAD);
    if (!dirty) slips++;
    dirty = 1;
    snprintf(info, sizeof info, wrong == 1 ? "Una parte ha il colore sbagliato: è quella con la croce." : "%d parti hanno il colore sbagliato: sono quelle con la croce.", wrong);
}
static void fill(int a)
{
    if (mode != PLAY || a < 1 || a > PAINT[paint_i].n) return;
    area_col[a] = area_col[a] == ink ? -1 : ink; bad[a] = 0;
    suono(SU_POP);
}

/* ---------------------------------------------------------------- an invented flag */
static const Uint8 AREAS[NPAT] = {1, 2, 2, 3, 3, 3, 3, 2, 2, 2, 4, 2};      /* how many colours a pattern has */
static int pattern_at(int p, double x, double y)               /* the area of a point; x from 0 to 4, y from 0 to 3 */
{
    double d;
    switch (p) {
    case 1: return y > 1.5;
    case 2: return x > 2;
    case 3: return (int)y;
    case 4: return (int)(x * .75);
    case 5: return x < y * 2 / 1.5 && x < (3 - y) * 2 / 1.5 ? 0 : 1 + (y > 1.5);      /* a triangle at the pole */
    case 6: d = SDL_min(fabs(x - 1.45), fabs(y - 1.5)); return d < .18 ? 2 : d < .34 ? 1 : 0;       /* the cross of the northern countries */
    case 7: d = SDL_min(fabs(x - 2), fabs(y - 1.5)); return d < .3;
    case 8: return y > 3 - x * .75;
    case 9: return SDL_min(fabs(y - x * .75), fabs(y - 3 + x * .75)) < .36;
    case 10: return (x > 2) + 2 * (y > 1.5);
    case 11: return (int)(y * 3) & 1;
    }
    return 0;
}
static int sign_at(int s, double u, double v)   /* u to the right, v down, both from -1 to 1 */
{
    double r = hypot(u, v), a = atan2(u, -v);
    switch (s) {
    case 1: { double t = fmod(fabs(a), 2 * M_PI / 5); t = SDL_min(t, 2 * M_PI / 5 - t); return r < sin(M_PI / 10) / sin(M_PI * .9 - t); }       /* a star with five points */
    case 2: { double t = fmod(fabs(a), M_PI / 4); t = fabs(t - M_PI / 8) / (M_PI / 8); return r < .5 || (r > .58 && r < .58 + .42 * t * t * t && t > .3); }
    case 3: return r < 1 && hypot(u - .42, v) > .8;
    case 4: return r < .8;
    case 5: { double x = u * 1.15, y = -v * 1.15 + .15; double q = x * x + y * y - .72; return q * q * q - x * x * y * y * y < 0; }
    case 6: return v < .8 && v > -.85 && fabs(u) < (v + .85) * .6;
    case 7: return (fabs(u) < .28 && fabs(v) < .95) || (fabs(v) < .28 && fabs(u) < .95);
    case 8: return fabs(u) * 1.35 + fabs(v) < 1;
    case 9: return fabs(v + .28 * sin(u * M_PI * 1.5)) < .16 || fabs(v - .5 + .28 * sin(u * M_PI * 1.5)) < .13 || fabs(v + .5 + .28 * sin(u * M_PI * 1.5)) < .13;
    }
    return 0;
}
static Uint32 my_colour(const Mine *m, double x, double y)
{
    static const double PX_[3] = {2, 1, .75}, PY_[3] = {1.5, 1.5, .8}, SZ[3] = {.42, .68, 1.05};
    if (m->sign) {
        double z = SZ[m->size] * (m->place == 2 ? .72 : 1), u = (x - PX_[m->place]) / z, v = (y - PY_[m->place]) / z;
        if (fabs(u) <= 1 && fabs(v) <= 1 && sign_at(m->sign, u, v)) return COL[m->scol];
    }
    return COL[m->col[pattern_at(m->pattern, x, y)]];
}
static void draw_mine(SDL_Surface *d, const Mine *m, int n)     /* n x n points for each pixel: soft edges */
{
    double k = 4. / d->w / n, h = 3. / d->h / n;
    for (int y = 0; y < d->h; y++) for (int x = 0; x < d->w; x++) {
        Uint32 r = 0, g = 0, b = 0;
        for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) { Uint32 c = my_colour(m, (x * n + i + .5) * k, (y * n + j + .5) * h); r += c >> 16; g += c >> 8 & 255; b += c & 255; }
        int q = n * n;
        row(d, y)[x] = 0xff000000 | r / q << 16 | g / q << 8 | b / q;
    }
}
static void change(void) { if (nundo == 40) memmove(undo, undo + 1, sizeof *undo * (size_t)--nundo); undo[nundo++] = my; nredo = 0; changed_mine = 1; }       /* call it before a change */
static void seen_sign(int sign)                 /* a new sign must not have the colour of the flag under it */
{
    Mine m = my;
    m.sign = 0;
    Uint32 under = my_colour(&m, m.place ? m.place == 1 ? 1 : .75 : 2, m.place == 2 ? .8 : 1.5);
    my.sign = (Uint8)sign;
    if (under == COL[my.scol]) my.scol = under == COL[6] ? 0 : 6;
}
static void renew(void) { draw_mine(mypic, &my, 2); }
static int is_mine(const char *n) { return is_picture(n) && work_data(n, NULL, 0, MARK); }
static int save_mine(void)
{
    if (!changed_mine) return 1;
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 640, 480, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!s) return 0;
    draw_mine(s, &my, 2);
    if (!*name) free_name(name, sizeof name, "Bandiera", "png");
    int ok = save_work(s, name, &my, sizeof my, MARK);
    SDL_FreeSurface(s);
    if (ok) { changed_mine = 0; fatto("bandiere"); }
    return ok;
}
static void thumb_page(void)
{
    char p[1100];
    for (int i = 0; i < 8; i++) {
        SDL_FreeSurface(thumbs[i]); thumbs[i] = NULL;
        if (page * 8 + i >= nworks) continue;
        snprintf(p, sizeof p, "%s/%s", workdir, works[page * 8 + i].name);
        SDL_Surface *s = IMG_Load(p), *c = s ? SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ARGB8888, 0) : NULL;
        if (c) { thumbs[i] = smaller(c, 144, 108); if (thumbs[i] == c) c = NULL; }
        SDL_FreeSurface(c); SDL_FreeSurface(s);
    }
}

/* ---------------------------------------------------------------- the pages */
static void dots(void)
{
    int n = keep.game == COLOUR ? NP : NQ;
    for (int i = 0; i < n; i++) disc(scr, 780 - (n - 1 - i) * 24, 32, i == nasked - 1 ? 9 : 6, i < nasked - 1 ? 0x6fd38b : i == nasked - 1 ? 0xffffff : MAUVE);
}
static void strip(void)                         /* the words under the game, and the way on */
{
    rbox(24, 392, 752, 72, 18, NIGHT);
    int tw;
    TTF_SizeUTF8(f16, info, &tw, NULL);
    para(f16, info, 44, tw > 560 ? 406 : 418, 560, 22, mode == GOOD ? YELLOW : WHITE);
    if (mode == GOOD) pill(626, 406, 132, 44, "Avanti", K_NEXT, 0, SUN, DARK);
    else if (mode == PLAY) pill(626, 406, 132, 44, "Salta", K_SKIP, 0, 0xffffff, DARK);
}
static void draw_name(void)
{
    text(f18, "Di quale Paese è questa bandiera?", W / 2, 68, WHITE, 1, 0);
    framed(big, 34, 114);
    for (int i = 0; i < nopt; i++) {
        SDL_Rect r = {392, 108 + i * 66, 384, 56};
        int good = mode == GOOD && i == right_opt, on = mode == PLAY && !out[i] && (is_hover() || cur == i);
        if (on) rbox(r.x - 4, r.y - 4, r.w + 8, r.h + 8, 20, SUN);
        rbox(r.x, r.y, r.w, r.h, 16, good ? 0x6fd38b : out[i] ? PLUM : 0xffffff);
        text(f20, CO[opt[i]].name, r.x + r.w / 2, r.y + 16, out[i] ? (SDL_Color){140, 118, 165, 255} : DARK, 1, r.w - 24);
        add(K_OPT, i, r);
    }
}
static void draw_find(void)
{
    char s[140];
    if (keep.level == 3) snprintf(s, sizeof s, "La sua capitale è %s", CO[ask].capital); else snprintf(s, sizeof s, "%s", CO[ask].name);
    int six = nopt == 6;
    text(f28, s, W / 2, 62, YELLOW, 1, 760);
    for (int i = 0; i < nopt; i++) {
        SDL_Rect r = {six ? 130 + i % 3 * 190 : 26 + i * 196, six ? 108 + i / 3 * 140 : 170, 160, 120};
        int on = mode == PLAY && !out[i] && (is_hover() || cur == i), good = mode == GOOD && i == right_opt;
        if (on || good) box(scr, (SDL_Rect){r.x - 7, r.y - 7, r.w + 14, r.h + 14}, good ? 0x6fd38b : SUN);
        framed(opic[i], r.x, r.y);
        if (out[i]) { SDL_Surface *v = SDL_CreateRGBSurfaceWithFormat(0, r.w, r.h, 32, SDL_PIXELFORMAT_ARGB8888); if (v) { SDL_FillRect(v, NULL, 0xc035104f); SDL_BlitSurface(v, NULL, scr, &r); SDL_FreeSurface(v); } }
        add(K_OPT, i, r);
    }
}
static void draw_paint(void)
{
    char s[120];
    snprintf(s, sizeof s, "Colora la bandiera di questo Paese: %s", CO[ask].name);
    text(f18, s, W / 2, 68, WHITE, 1, 770);
    if (mode != PLAY) framed(big, 34, 114);
    else {
        box(scr, (SDL_Rect){32, 112, FW + 4, FH + 4}, 0xcbb8e2);
        for (int y = 0; y < FH; y++) {
            Uint32 *z = row(zone, y), *o = row(scr, 114 + y) + 34, *u = y ? row(zone, y - 1) : z;
            for (int x = 0; x < FW; x++) {
                int a = (int)z[x], edge = (x && z[x - 1] != z[x]) || u[x] != z[x] || (x > 1 && z[x - 2] != z[x]);
                Uint32 c = area_col[a] >= 0 ? COL[area_col[a]] : 0xf4eefb;
                if (area_col[a] < 0 && (x + y) % 12 < 2) c = 0xe2d6f0;     /* not coloured yet */
                o[x] = edge ? 0x55406e : a == cur ? mix(c, 0xb48ae0, 70) : c;
            }
        }
        for (int i = 1; i <= PAINT[paint_i].n; i++) if (bad[i]) for (int d = -7; d <= 7; d++) for (int q = -1; q < 2; q += 2) { disc(scr, 34 + ax[i] + d, 114 + ay[i] + q * d, 4.5, 0xffffff); }
        for (int i = 1; i <= PAINT[paint_i].n; i++) if (bad[i]) for (int d = -7; d <= 7; d++) for (int q = -1; q < 2; q += 2) disc(scr, 34 + ax[i] + d, 114 + ay[i] + q * d, 2.6, 0xe5405a);
    }
    for (int i = 0; i < NCOL; i++) {
        int x = 424 + i % 4 * 78, y = 142 + i / 4 * 78;
        if (i == ink || is_hover()) disc(scr, x, y, 34, i == ink ? SUN : 0xffffff);
        if (i == ink) disc(scr, x, y, 30, NIGHT);
        disc(scr, x, y, 27, COL[i]);
        add(K_INK, i, (SDL_Rect){x - 37, y - 37, 74, 74});
    }
    if (mode == PLAY) {
        pill(392, 290, 180, 48, "Controlla", K_CHECK, 0, SUN, DARK);
        pill(588, 290, 180, 48, "Aiuto", K_PEEK, 0, 0x6fd38b, DARK);
    } else if (mode == PEEK) text(f18, "Guardala bene…", 580, 304, YELLOW, 1, 0);
}
static void icon(int g, int x, int y)           /* the pictures of the menu, 96 x 72 */
{
    static int it, jp, br, fr;
    if (!it) for (int i = 1; i <= NC; i++) { if (!strcmp(CO[i].code, "ITA")) it = i; if (!strcmp(CO[i].code, "JPN")) jp = i; if (!strcmp(CO[i].code, "BRA")) br = i; if (!strcmp(CO[i].code, "FRA")) fr = i; }
    if (g == NAME) { small_flag(it, x + 32, y + 9); }
    if (g == FIND) { small_flag(fr, x, y + 2); small_flag(br, x + 32, y + 9); small_flag(jp, x + 64, y + 18); }
    if (g == COLOUR) { rbox(x + 30, y + 7, 76, 58, 9, 0x55406e); for (int i = 0; i < 3; i++) box(scr, (SDL_Rect){x + 33 + i * 24, y + 10, 22, 52}, i == 0 ? COL[3] : i == 1 ? 0xffffff : 0xe2d6f0); disc(scr, x + 104, y + 58, 13, COL[0]); }
    if (g == INVENT) { rbox(x + 30, y + 7, 76, 58, 9, 0x5ab4eb); for (int v = -20; v <= 20; v++) for (int u = -20; u <= 20; u++) if (sign_at(1, u / 21., v / 21.)) row(scr, y + 37 + v)[x + 68 + u] = 0xffd228; }
}
static int count_seen(int c) { int n = 0; for (int i = 1; i <= NC; i++) n += keep.seen[i] && (!c || CO[i].cont == c); return n; }
static int count_all(int c) { int n = 0; for (int i = 1; i <= NC; i++) n += !c || CO[i].cont == c; return n; }
static void draw_menu(void)
{
    char s[120];
    header("Bandiere", 0);
    pill(596, 10, 184, 44, "Tutte le bandiere", K_ALBUM, 0, 0xffffff, DARK);
    for (int i = 0; i <= NGAME; i++) {
        int x = 24 + i * 191, y = 78, on = i == keep.game;
        if (on || is_hover()) rbox(x - 4, y - 4, 187, 178, 24, on ? SUN : MAUVE);
        rbox(x, y, 179, 170, 20, on ? MAUVE : PLUM);
        icon(i, x + 21, y + 18);
        text(f18, GNAME[i], x + 89, y + 104, WHITE, 1, 172);
        text(f15, GSUB[i], x + 89, y + 130, on ? WHITE : LILAC, 1, 174);
        add(K_GAME, i, (SDL_Rect){x, y, 179, 170});
    }
    if (keep.game == INVENT) {
        text(f18, "Scegli il disegno, i colori e il simbolo.", W / 2, 286, WHITE, 1, 0);
        text(f16, "Una buona bandiera ha pochi colori e si riconosce da lontano.", W / 2, 320, LILAC, 1, 0);
    } else {
        static const char *HOW[NGAME][NLV] = {{"Le bandiere più famose.", "Più Paesi di tutti i continenti.", "Tutto il mondo: i Paesi sono dello stesso continente.", "Tutto il mondo, e i Paesi hanno bandiere con colori simili."},
            {"Le bandiere più famose.", "Più Paesi di tutti i continenti.", "Tutto il mondo: scegli fra sei.", "Bandiere con colori simili, e di ogni Paese sai solo la capitale."},
            {"Bandiere famose con pochi colori.", "Bandiere semplici di tutto il mondo.", "Quattro o cinque parti da colorare.", "Le bandiere più ricche: fino a undici parti."}};
        for (int i = 0; i < NLV; i++) {
            pill(24 + i * 191, 276, 179, 46, LNAME[i], K_LEVEL, i, i == keep.level ? SUN : PLUM, i == keep.level ? DARK : WHITE);
            for (int j = 0; j < 3; j++) disc(scr, 89 + i * 191 + j * 24, 342, 7, j < keep.stars[keep.game][i] ? SUN : MAUVE);
        }
        text(f16, HOW[keep.game][keep.level], W / 2, 366, LILAC, 1, 0);
    }
    pill(300, 408, 200, 48, keep.game == INVENT ? "Inventa" : "Gioca", K_START, 0, SUN, DARK);
    snprintf(s, sizeof s, "Riconosciute: %d di %d", count_seen(0), NC);
    text(f15, s, 776, 424, LILAC, 2, 0);
}
static void draw_end(void)
{
    char s[120];
    header(GNAME[keep.game], 1);
    rbox(150, 80, 500, 376, 26, CHIP);
    text(f28, newstars == 3 ? "Perfetto!" : newstars == 2 ? "Molto bene!" : newstars ? "Bene!" : "Riproviamo?", W / 2, 98, WHITE, 1, 0);
    for (int i = 0; i < 3; i++) put(star[i < newstars], scr, W / 2 - 124 + i * 88, 146);
    int all = keep.game == COLOUR ? NP : NQ;
    snprintf(s, sizeof s, "Giuste al primo colpo: %d su %d", SDL_max(0, all - slips - missed), all);
    text(f20, s, W / 2, 252, YELLOW, 1, 0);
    snprintf(s, sizeof s, "Bandiere riconosciute finora: %d di %d", count_seen(0), NC);
    text(f16, s, W / 2, 290, WHITE, 1, 0);
    if (newstars == 3 && keep.level < 3) { snprintf(s, sizeof s, "Sei pronto per il livello dopo: %s!", LNAME[keep.level + 1]); text(f16, s, W / 2, 330, WHITE, 1, 0); }
    pill(190, 386, 200, 48, "Ancora", K_AGAIN, 0, SUN, DARK);
    pill(410, 386, 200, 48, "Scegli", K_MENU, 0, 0xffffff, DARK);
}
#define PER 40
static int in_cont(int n) { for (int i = 1; i <= NC; i++) if (CO[i].cont == cont && !n--) return i; return 0; }       /* the n-th country of the continent */
static void draw_album(void)
{
    char s[60];
    header("Tutte le bandiere", 1);
    int n = count_all(cont);
    if (n > PER) arrows(682, 736, page > 0, (page + 1) * PER < n);
    snprintf(s, sizeof s, "%d di %d", count_seen(cont), n);
    text(f18, s, n > PER ? 664 : 776, 22, WHITE, 2, 0);
    for (int i = 1; i < 7; i++) pill(20 + (i - 1) * 128, 66, 120, 36, CNAME[i], K_CONT, i, i == cont ? SUN : PLUM, i == cont ? DARK : WHITE);
    for (int j = 0; j < PER; j++) {
        int i = in_cont(page * PER + j), x = 26 + j % 8 * 96, y = 118 + j / 8 * 71;
        if (!i) break;
        if (is_hover() || cur == j) rbox(x - 4, y - 4, 80, 62, 11, SUN);
        small_flag(i, x, y);
        if (keep.seen[i]) { disc(scr, x + 68, y + 48, 9, NIGHT); disc(scr, x + 68, y + 48, 6.5, SUN); }
        add(K_FLAG, i, (SDL_Rect){x, y, 76, 58});
    }
}
static void draw_card(void)
{
    char s[300];
    const Country *c = &CO[who];
    header(CNAME[c->cont], 1);
    arrows(682, 736, 1, 1);
    framed(big, 34, 100);
    rbox(392, 84, 384, 372, 22, CHIP);
    text(f28, c->name, 584, 100, YELLOW, 1, 350);
    static const char *W_[3] = {"Capitale", "Lingue", "Abitanti"};
    const char *v[3] = {c->capital, c->langs, c->people};
    for (int i = 0; i < 3; i++) { text(f15, i == 1 && !strchr(c->langs, ',') && !strstr(c->langs, " e ") ? "Lingua" : W_[i], 416, 152 + i * 50, LILAC, 0, 0); text(f18, v[i], 416, 170 + i * 50, WHITE, 0, 340); }
    para(f16, c->fact, 416, 318, 340, 24, WHITE);
    snprintf(s, sizeof s, keep.seen[who] ? "L’hai già riconosciuta in un gioco." : "Non l’hai ancora riconosciuta in un gioco.");
    text(f16, s, 194, 366, keep.seen[who] ? YELLOW : LILAC, 1, 0);
    text(f13, "Bandiere: flag-icons, licenza MIT", 194, 440, LILAC, 1, 0);
}
static void draw_make(void)
{
    static const char *PL[3] = {"Al centro", "A sinistra", "In alto"}, *SZ[3] = {"Piccolo", "Medio", "Grande"};
    char s[256];
    header("", 1);
    snprintf(s, sizeof s, "%s", *name ? name : "Bandiera nuova");
    if (*name) nome_corto(s);
    text(f16, s, 204, 22, WHITE, 0, 138);
    static const int KD[5] = {K_UNDO, K_REDO, K_NEW, K_OPEN, K_SAVE};
    for (int i = 0; i < 5; i++) { int on = i == B_UNDO ? nundo > 0 : i == B_REDO ? nredo > 0 : 1; SDL_Rect r = barra_tasto(i, is_hover(), on); if (on) add(KD[i], 0, r); }
    pill(652, 426, 128, 44, "A caso", K_CHANCE, 0, 0xffffff, DARK);
    framed(mypic, 26, 72);
    add(K_AREA, 0, (SDL_Rect){26, 72, FW, FH});
    for (int i = 0; i < NPAT; i++) {
        static SDL_Surface *mini[NPAT];
        int x = 22 + i % 6 * 56, y = 326 + i / 6 * 72, on = i == my.pattern;
        if (!mini[i]) { Mine m = {(Uint8)i, {5, 6, 4, 1, 0, 0}, 0, 0, 0, 0, {0}}; mini[i] = SDL_CreateRGBSurfaceWithFormat(0, 40, 30, 32, SDL_PIXELFORMAT_ARGB8888); draw_mine(mini[i], &m, 3); }
        rbox(x, y, 50, 66, 12, on ? SUN : is_hover() ? MAUVE : CHIP);
        put(mini[i], scr, x + 5, y + 18);
        add(K_PATTERN, i, (SDL_Rect){x - 2, y - 2, 54, 70});
    }
    for (int i = 0; i < NCOL; i++) {
        int x = 392 + i * 51, y = 96;
        if (i == ink || is_hover()) disc(scr, x, y, 24, i == ink ? SUN : 0xffffff);
        if (i == ink) disc(scr, x, y, 21, NIGHT);
        disc(scr, x, y, 18, COL[i]);
        add(K_INK, i, (SDL_Rect){x - 25, y - 28, 50, 56});
    }
    text(f15, "Scegli un colore, poi clicca la bandiera.", 576, 128, LILAC, 1, 0);
    for (int i = 0; i < NSIGN; i++) {
        int x = 372 + i % 5 * 83, y = 158 + i / 5 * 76, on = i == my.sign;
        rbox(x, y, 76, 68, 14, on ? SUN : is_hover() ? MAUVE : CHIP);
        if (i) for (int v = -26; v <= 26; v++) for (int u = -26; u <= 26; u++) {
            int n = 0;
            for (int q = 0; q < 4; q++) n += sign_at(i, (u + (q & 1) * .5) / 25., (v + (q >> 1) * .5) / 25.);
            Uint32 *o = row(scr, y + 34 + v) + x + 38 + u;
            if (n) *o = mix(*o, on ? NIGHT : 0xffffff, n * 255 / 4);
        }
        else text(f15, "Niente", x + 38, y + 24, on ? DARK : WHITE, 1, 0);
        add(K_SIGN, i, (SDL_Rect){x, y, 80, 72});
    }
    if (my.sign) for (int i = 0; i < 3; i++) {
        pill(372 + i * 138, 326, 130, 40, PL[i], K_PLACE, i, i == my.place ? SUN : CHIP, i == my.place ? DARK : WHITE);
        pill(372 + i * 138, 376, 130, 40, SZ[i], K_SIZE, i, i == my.size ? SUN : CHIP, i == my.size ? DARK : WHITE);
    }
    text(f15, my.sign ? "Clicca il simbolo per colorarlo." : "Aggiungi un simbolo, se vuoi.", my.sign ? 376 : 576, my.sign ? 438 : 346, LILAC, my.sign ? 0 : 1, 0);
}
static void draw_open(void)
{
    char s[256];
    header("Le tue bandiere", 1);
    if (nworks > 8) {
        arrows(600, 736, page > 0, (page + 1) * 8 < nworks);
        snprintf(s, sizeof s, "%d di %d", page + 1, (nworks + 7) / 8); text(f18, s, 690, 21, WHITE, 1, 0);
    }
    if (!nworks) text(f20, "Qui troverai le bandiere che inventi.", W / 2, 210, WHITE, 1, 0);
    for (int i = 0; i < 8 && page * 8 + i < nworks; i++) {
        int x = 24 + i % 4 * 192, y = 78 + i / 4 * 200;
        put(card, scr, x, y);
        if (is_hover()) put(card_f, scr, x - 8, y - 8);
        if (thumbs[i]) framed(thumbs[i], x + 88 - thumbs[i]->w / 2, y + 66 - thumbs[i]->h / 2);
        snprintf(s, sizeof s, "%s", works[page * 8 + i].name);
        nome_corto(s);
        text(f18, s, x + 88, y + 136, DARK, 1, 160);
        add(K_FILE, page * 8 + i, (SDL_Rect){x, y, 176, 180});
    }
}
static void draw(void)
{
    if (!(scr = SDL_GetWindowSurface(win))) return;
    Uint32 t = SDL_GetTicks();
    put(plain, scr, 0, 0);
    nitems = 0;
    if (mode == MENU) draw_menu();
    else if (mode == END) draw_end();
    else if (mode == ALBUM) draw_album();
    else if (mode == CARD) draw_card();
    else if (mode == MAKE) draw_make();
    else if (mode == OPEN) draw_open();
    else {
        header(GNAME[keep.game], 1);
        dots();
        if (keep.game == NAME) draw_name(); else if (keep.game == FIND) draw_find(); else draw_paint();
        strip();
    }
    draw_toast(W / 2, 424);
    SDL_UpdateWindowSurface(win);
    if (getenv("EEE_TIMES")) { printf("page %d drawn in %u ms\n", mode, SDL_GetTicks() - t); fflush(stdout); }
    if (getenv("EEE_TRACE") && mode == PLAY) {          /* for the tests: the answer */
        printf("TASK %d %s %d", keep.game, CO[ask].code, right_opt);
        if (keep.game == COLOUR) for (int i = 1; i <= PAINT[paint_i].n; i++) printf(" %d,%d=%d", ax[i], ay[i], PAINT[paint_i].col[i - 1]);
        printf("\n"); fflush(stdout);
    }
}

/* ---------------------------------------------------------------- input */
static int area_at(int x, int y)                /* the area of the flag to colour under a point of the screen, or 0 */
{
    x -= 34; y -= 114;
    return mode == PLAY && keep.game == COLOUR && x >= 0 && y >= 0 && x < FW && y < FH ? (int)row(zone, y)[x] : 0;
}
static void open_card(int i) { who = i; set(&big, load_flag(i)); mode = CARD; hover = -1; }
static void new_mine(void) { my = (Mine){0, {3, 6, 0, 2, 5, 1}, 0, 2, 0, 1, {0}}; *name = 0; changed_mine = nundo = nredo = 0; ink = 0; renew(); }
static void by_chance(void)
{
    my.pattern = (Uint8)(1 + rand() % (NPAT - 1));
    for (int i = 0; i < 6; i++) do my.col[i] = (Uint8)(rand() % NCOL); while (i && i < AREAS[my.pattern] && my.col[i] == my.col[i - 1]);
    my.sign = (Uint8)(rand() % 3 ? 1 + rand() % (NSIGN - 1) : 0); my.scol = (Uint8)(rand() % NCOL); my.place = (Uint8)(rand() % 3); my.size = (Uint8)(rand() % 3);
}
static const char *FULL = "Non riesco a salvare: forse il disco è pieno";
/* before another flag takes its place, or one leaves. Until then it stays in ~/.bandiere, also in a power cut */
static int let_go(void)
{
    if (!changed_mine) return 1;
    int a = chiedi_salva("Se salvi, ritrovi la bandiera in I miei lavori.");
    if (a == RESTA) return 0;
    if (a == SALVA) { if (save_mine()) return 1; say(FULL); return 0; }
    new_mine();
    return 1;
}
static int press(int kind, int arg)
{
    if ((kind == K_SKIP || kind == K_MENU || kind == K_AGAIN) && SDL_GetTicks() - task_at < 600) return 1;
    switch (kind) {
    case K_BACK:
        cur = -1; hover = -1; toast_end = 0;
        if (mode == MENU) return 0;
        if (mode == CARD) mode = ALBUM;
        else if (mode == OPEN) mode = MAKE;
        else if (mode == MAKE) { if (let_go()) mode = MENU; }
        else mode = MENU;
        store();
        break;
    case K_GAME: keep.game = arg; break;
    case K_LEVEL: keep.level = arg; break;
    case K_START: if (keep.game == INVENT) { mode = MAKE; hover = -1; renew(); if (changed_mine) say("Ecco la bandiera che avevi lasciato"); } else start(); break;
    case K_AGAIN: start(); break;
    case K_MENU: mode = MENU; break;
    case K_ALBUM: mode = ALBUM; page = 0; hover = -1; break;
    case K_CONT: cont = arg; page = 0; cur = -1; break;
    case K_FLAG: open_card(arg); break;
    case K_PREV: case K_FOLL: {
        int d = kind == K_FOLL ? 1 : -1;
        if (mode == CARD) { int i = who; do i = (i - 1 + d + NC) % NC + 1; while (CO[i].cont != cont); open_card(i); }
        else { page += d; cur = -1; if (mode == OPEN) thumb_page(); }
        break; }
    case K_OPT: answer(arg); break;
    case K_NEXT: next_task(); break;
    case K_SKIP: missed++; next_task(); break;
    case K_INK: ink = arg; break;
    case K_CHECK: check_paint(); break;
    case K_PEEK: if (mode == PLAY) { if (!dirty) slips++; dirty = 1; mode = PEEK; peek_until = SDL_GetTicks() + 2500; snprintf(info, sizeof info, "Tra poco sparisce."); } break;
    case K_PATTERN: change(); my.pattern = (Uint8)arg; renew(); suono(SU_CLICK); break;
    case K_SIGN: change(); seen_sign(arg); renew(); suono(SU_CLICK); break;
    case K_PLACE: change(); my.place = (Uint8)arg; renew(); break;
    case K_SIZE: change(); my.size = (Uint8)arg; renew(); break;
    case K_CHANCE: change(); by_chance(); renew(); suono(SU_POP); break;
    case K_SAVE: changed_mine = 1; say(save_mine() ? "Salvata in I miei lavori" : FULL); break;
    case K_NEW: if (let_go()) new_mine(); break;
    case K_UNDO: if (nundo) { redo[nredo++] = my; my = undo[--nundo]; changed_mine = 1; renew(); } break;
    case K_REDO: if (nredo) { undo[nundo++] = my; my = redo[--nredo]; changed_mine = 1; renew(); } break;
    case K_OPEN: load_works(is_mine); page = 0; thumb_page(); mode = OPEN; hover = -1; break;
    case K_FILE: {
        Mine m;
        if (!let_go()) break;
        if (!work_data(works[arg].name, &m, sizeof m, MARK)) { say("Non riesco ad aprire questa bandiera"); break; }
        sound_mine(&m); my = m; changed_mine = nundo = nredo = 0;
        snprintf(name, sizeof name, "%s", works[arg].name);
        renew(); mode = MAKE; hover = -1;
        break; }
    }
    return 1;
}
static void click_mine(int x, int y)            /* gives the colour to the area, or to the sign */
{
    double u = (x - 26 + .5) * 4 / FW, v = (y - 72 + .5) * 3 / FH;
    Mine m = my;
    change();
    m.scol = 7; for (int i = 0; i < 6; i++) m.col[i] = 6;
    if (my_colour(&m, u, v) == COL[7]) my.scol = (Uint8)ink; else my.col[pattern_at(my.pattern, u, v)] = (Uint8)ink;
    renew(); suono(SU_POP);
}
/* copy and paste: the whole flag */
#define COPIED "EEEBANc1"
static void copy_mine(void)
{
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 400, 300, 32, SDL_PIXELFORMAT_ARGB8888);
    if (s) draw_mine(s, &my, 2);
    say(appunti_metti(s, &my, sizeof my, COPIED) ? "Copiata! Puoi incollarla anche in Disegno e Fumetti" : FULL);
    SDL_FreeSurface(s);
}
static void paste_mine(void)
{
    Mine m;
    if (!appunti_miei(&m, sizeof m, COPIED)) { say(appunti_c_e(NULL) ? "Qui si incollano solo le bandiere" : "Prima copia una bandiera con Ctrl + C"); return; }
    sound_mine(&m); change(); my = m; renew(); suono(SU_POP);
}
static void menu(int x, int y)
{
    toast_end = 0; hover = -1; draw();
    const Voce v[] = {{IC_COPIA, "Copia la bandiera", "Ctrl C", 1}, {IC_INCOLLA, "Incolla", "Ctrl V", appunti_c_e(COPIED)}, {IC_TOGLI, "Togli il simbolo", "Canc", my.sign != 0}};
    switch (menu_destro(x, y, v, 3)) { case 0: copy_mine(); break; case 1: paste_mine(); break; case 2: press(K_SIGN, 0); break; }
}
static int key(SDL_KeyboardEvent *e)
{
    SDL_Keycode s = e->keysym.sym;
    if (kit_key(e)) return 1;
    int enter = !e->repeat && (s == SDLK_RETURN || s == SDLK_KP_ENTER), dx = (s == SDLK_RIGHT) - (s == SDLK_LEFT), dy = (s == SDLK_DOWN) - (s == SDLK_UP);
    int n = e->keysym.scancode >= SDL_SCANCODE_1 && e->keysym.scancode <= SDL_SCANCODE_8 && !e->repeat ? (int)e->keysym.scancode - SDL_SCANCODE_1 : -1;
    if (s == SDLK_ESCAPE) return e->repeat ? 1 : press(K_BACK, 0);
    if (e->keysym.mod & KMOD_CTRL) { 
        if (mode != MAKE || e->repeat) return 1;
        if (s == SDLK_y || (s == SDLK_z && e->keysym.mod & KMOD_SHIFT)) return press(K_REDO, 0);
        if (s == SDLK_c) copy_mine(); else if (s == SDLK_v) paste_mine();
        return s == SDLK_z ? press(K_UNDO, 0) : s == SDLK_s ? press(K_SAVE, 0) : s == SDLK_o ? press(K_OPEN, 0) : s == SDLK_n ? press(K_NEW, 0) : 1;
    }
    if (mode == MAKE) { if ((s == SDLK_DELETE || s == SDLK_BACKSPACE) && my.sign) press(K_SIGN, 0); else if (n >= 0) ink = n; return 1; }
    if (mode == MENU) {
        if (dx) keep.game = (keep.game + dx + NGAME + 1) % (NGAME + 1);
        if (dy) keep.level = (keep.level + dy + NLV) % NLV;
        if (enter) press(K_START, 0);
    } else if (mode == GOOD) { if (enter || s == SDLK_SPACE) press(K_NEXT, 0); }
    else if (mode == END) { if (enter) press(K_AGAIN, 0); }
    else if (mode == CARD) { if (dx) press(dx > 0 ? K_FOLL : K_PREV, 0); }
    else if (mode == ALBUM) {
        int m = SDL_min(PER, count_all(cont) - page * PER);
        if (dx || dy) cur = cur < 0 ? 0 : SDL_clamp(cur + dx + 8 * dy, 0, m - 1);
        if (enter && cur >= 0) press(K_FLAG, in_cont(page * PER + cur));
    } else if (mode == PLAY && keep.game == COLOUR) {
        if (dx || dy) cur = cur < 1 ? 1 : (cur - 1 + (dx + dy) + PAINT[paint_i].n) % PAINT[paint_i].n + 1;
        if (n >= 0) ink = n;
        if (s == SDLK_SPACE && !e->repeat && cur > 0) fill(cur);
        if (enter) press(K_CHECK, 0);
    } else if (mode == PLAY) {
        if (dx || dy) cur = cur < 0 ? 0 : (cur + dx + (keep.game == FIND && nopt == 6 ? 3 : 1) * dy + nopt) % nopt;
        if (n >= 0) answer(n);
        if ((enter || s == SDLK_SPACE) && cur >= 0) answer(cur);
    }
    return 1;
}
static int at(int x, int y)
{
    for (int i = nitems - 1; i >= 0; i--) if (SDL_PointInRect(&(SDL_Point){x, y}, &items[i].r)) return i;
    return -1;
}

/* ---------------------------------------------------------------- the "?" */
static int my_cards(int x, int y)                       /* the pointer cards */
{
    int i = at(x, y);
    if (i < 0) return 0;
    SDL_Rect r = items[i].r;
    switch (items[i].kind) {
    case K_BACK: return card_barra(r, mode == MENU ? "Esci" : "Indietro", NULL);
    case K_UNDO: return card_barra(r, "Annulla", NULL);
    case K_REDO: return card_barra(r, "Rifai", NULL);
    case K_NEW: return card_barra(r, "Nuovo", "Una bandiera vuota");
    case K_OPEN: return card_barra(r, "Apri", "Riprende una bandiera salvata");
    case K_SAVE: return card_barra(r, "Salva", "La ritrovi in I miei lavori");
    case K_CHANCE: aiuto_card(r, NULL, "A caso", "Il computer ne prepara una", NULL); return 1;
    case K_SKIP: aiuto_card(r, NULL, "Salta", "Passa alla prossima", NULL); return 1;
    case K_PEEK: aiuto_card(r, NULL, "Aiuto", "Mostra la bandiera per un momento", NULL); return 1;
    }
    return 0;
}
static void help_tips(void)
{
    if (mode == MENU) {
        aiuto_example("esempio_bandiere1 esempio_bandiere2 esempio_bandiere3", "Le bandiere di tutti i Paesi del mondo: impara a riconoscerle, poi inventa la tua.");
        aiuto_item(K_GAME, -1, "Scegli il gioco:\n@bandiere_ITA Di chi è?|vedi la bandiera, trova il Paese\n@ic_lente Trova la bandiera|vedi il Paese\n@ic_colore Colora|rifai i colori a memoria\n@ic_matita Inventa|la bandiera che vuoi tu");
        aiuto_item(K_LEVEL, -1, "Scegli quanto è difficile. Puoi cominciare da dove vuoi. I cerchietti gialli sono le stelle che hai vinto.");
        aiuto_item(K_ALBUM, -1, "Qui le trovi tutte, continente per continente, con la capitale e una curiosità.");
        aiuto_item(K_START, -1, "Poi si comincia!");
        aiuto_key("Clic", "sceglie");
        aiuto_key("Destra, sinistra", "cambiano gioco");
        aiuto_key("Su, giù", "cambiano livello");
        aiuto_key("Invio", "comincia");
        aiuto_key("Esc", "chiude Bandiere");
    } else if (mode == PLAY && keep.game != COLOUR) {
        aiuto_first(keep.game == NAME ? "nome" : "trova");
        aiuto_item(K_OPT, -1, keep.game == NAME ? "Clicca il Paese che ha questa bandiera." : "Clicca la bandiera giusta.");
        aiuto_say("Un trucco: guarda se le strisce sono in piedi o sdraiate, e in che ordine vengono i colori.");
        aiuto_item(K_SKIP, -1, "Non la sai? Salta. Poi cercala in Tutte le bandiere.");
        aiuto_key("Clic", "risponde");
        aiuto_key(keep.game == NAME ? "1 - 4" : "1 - 6", "rispondono con il numero");
        aiuto_key("Frecce", "scelgono la risposta");
        aiuto_key("Invio o Spazio", "conferma");
    } else if (mode == PLAY) {
        aiuto_first("colora");
        aiuto_item(K_INK, -1, "Scegli un colore.");
        aiuto_area(34, 114, FW, FH, "Poi clicca una parte della bandiera. Un altro clic toglie il colore.");
        aiuto_item(K_CHECK, -1, "Quando hai colorato tutto, controlla.");
        aiuto_item(K_PEEK, -1, "Aiuto ti fa vedere la bandiera per un momento.");
        aiuto_key("Clic", "colora una parte");
        aiuto_key("1 - 8", "scelgono il colore");
        aiuto_key("Frecce", "scelgono la parte");
        aiuto_key("Spazio", "colora la parte scelta");
        aiuto_key("Invio", "controlla");
    } else if (mode == GOOD) { aiuto_item(K_NEXT, -1, "Leggi la curiosità, poi vai avanti."); aiuto_key("Invio o Spazio", "va avanti"); }
    else if (mode == ALBUM) {
        aiuto_item(K_CONT, -1, "Scegli il continente.");
        aiuto_item(K_FLAG, -1, "Clicca una bandiera per conoscere il suo Paese. Il punto giallo dice che l’hai riconosciuta in un gioco.");
        aiuto_key("Frecce e Invio", "scegli senza mouse");
    } else if (mode == MAKE) {
        aiuto_first("inventa");
        aiuto_item(K_PATTERN, -1, "Scegli come è divisa la bandiera.");
        aiuto_item(K_INK, -1, "Scegli un colore…");
        aiuto_area(26, 72, FW, FH, "…e clicca la parte da colorare.");
        aiuto_item(K_SIGN, -1, "Aggiungi un simbolo. Pensa a che cosa vuol dire per te.");
        aiuto_item(K_CHANCE, -1, "Non hai idee? A caso ne prepara una, da cambiare come vuoi.");
        aiuto_item(K_SAVE, -1, "Ricordati di salvare! La bandiera la ritrovi in I miei lavori.");
        aiuto_key("Clic", "colora una parte o il simbolo");
        aiuto_key("Tasto destro", "apre il menu: copia, incolla, togli");
        aiuto_key("1 - 8", "scelgono il colore");
        aiuto_key("Canc", "toglie il simbolo");
        aiuto_key("Ctrl + C", "copia la bandiera");
        aiuto_key("Ctrl + V", "incolla una bandiera");
        aiuto_key("Ctrl + Z", "annulla");
        aiuto_key("Ctrl + Y", "rifà");
        aiuto_key("Ctrl + S", "salva");
        aiuto_key("Ctrl + N", "bandiera nuova");
        aiuto_key("Ctrl + O", "apre una bandiera");
    } else if (mode == OPEN) aiuto_say("Clicca una bandiera per riaprirla e cambiarla.");
    else if (mode == CARD) { aiuto_say("Con le frecce in alto passi alla bandiera dopo."); aiuto_key("Destra, sinistra", "cambiano bandiera"); }
    else { aiuto_say("Tre stelle: tutte giuste al primo colpo. Resta sempre il risultato migliore."); aiuto_key("Invio", "gioca ancora"); }
}

int main(int argc, char **argv)
{
    char s[40];
    kit_start("Bandiere");
    aiuto_tell = help_tips; aiuto_cards = my_cards;
    srand((unsigned)time(NULL) ^ (unsigned)getpid() << 8);
    if (argc > 1 && !strcmp(argv[1], "check")) {                /* every flag is there, and many questions of every kind can be made */
        int bad_ = 0;
        for (int i = 1; i <= NC; i++) { SDL_Surface *f = load_flag(i); bad_ += f->w != FW || f->h != FH; SDL_FreeSurface(f); }
        for (keep.level = 0; keep.level < NLV; keep.level++) for (keep.game = 0; keep.game < NGAME; keep.game++) for (int r = 0; r < 12; r++) {
            nasked = 0;
            for (int i = 0; i < (keep.game == COLOUR ? NP : NQ); i++) {
                if (keep.game == COLOUR) { new_paint(); for (int a = 1; a <= PAINT[paint_i].n; a++) bad_ += (int)row(zone, ay[a])[ax[a]] != a; }
                else { new_question(); for (int a = 0; a < nopt; a++) for (int b = 0; b < a; b++) bad_ += opt[a] == opt[b]; bad_ += opt[right_opt] != ask; }
            }
        }
        printf("bandiere check: %d wrong\n", bad_);
        return bad_ != 0;
    }
    SDL_Surface *b = pic("bg_plain");
    plain = SDL_ConvertSurface(b, scr->format, 0);
    if (!plain) return 1;
    SDL_FreeSurface(b);
    SDL_SetSurfaceBlendMode(plain, SDL_BLENDMODE_NONE);
    f13 = font("Rubik-Medium", 13);
    home[0] = pic("b_esci"); home[1] = pic("b_esci_f"); back[0] = pic("b_indietro"); back[1] = pic("b_indietro_f");
    star[0] = pic("sistema_stella0"); star[1] = pic("sistema_stella1"); card = pic("card"); card_f = pic("card_f"); sheet = pic("mondo_bandiere");
    for (int i = 0; i < 4; i++) { snprintf(s, sizeof s, "b_%s%s", i / 2 ? "dopo" : "prima", i & 1 ? "_f" : ""); arrow[i / 2][i & 1] = pic(s); }
    mypic = SDL_CreateRGBSurfaceWithFormat(0, FW, FH, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!mypic) return 1;
    load();
    printf("bandiere ready after %u ms\n", SDL_GetTicks());
    fflush(stdout);
    draw();
    int seen_area = 0;
    Uint32 kept_at = 0;
    for (;;) {
        SDL_Event ev;
        int again = 0;
        if (SDL_WaitEventTimeout(&ev, mode == PEEK ? 100 : 400)) do switch (ev.type) {
            case SDL_QUIT: store(); return 0;
            case SDL_WINDOWEVENT: again = 1; break;
            case SDL_KEYDOWN: if (!key(&ev.key)) { store(); return 0; } again = 1; draw(); break;
            case SDL_MOUSEMOTION: {
                int h = at(ev.motion.x, ev.motion.y), a = area_at(ev.motion.x, ev.motion.y);
                if (h != hover || a != seen_area) { hover = h; seen_area = a; cur = a ? a : -1; again = 1; }
                break; }
            case SDL_MOUSEWHEEL:
                if (ev.wheel.y && (mode == ALBUM || mode == OPEN || mode == CARD)) for (int i = 0; i < nitems; i++) if (items[i].kind == (ev.wheel.y > 0 ? K_PREV : K_FOLL)) { press(items[i].kind, items[i].arg); again = 1; draw(); break; }
                break;
            case SDL_MOUSEBUTTONDOWN: {
                if (ev.button.button == SDL_BUTTON_RIGHT && mode == MAKE && SDL_PointInRect(&(SDL_Point){ev.button.x, ev.button.y}, &(SDL_Rect){26, 72, FW, FH})) { menu(ev.button.x, ev.button.y); again = 1; break; }
                if (ev.button.button != SDL_BUTTON_LEFT) break;
                int i = at(ev.button.x, ev.button.y), a = area_at(ev.button.x, ev.button.y);
                if (a) fill(a);
                else if (i >= 0 && items[i].kind == K_AREA) click_mine(ev.button.x, ev.button.y);
                else if (i >= 0 && !press(items[i].kind, items[i].arg)) { store(); return 0; }
                again = 1;
                draw();                         /* later clicks must find the new buttons */
                break; }
        } while (SDL_PollEvent(&ev));
        if (mode == PEEK && SDL_GetTicks() > peek_until) { mode = PLAY; *info = 0; again = 1; }
        if (changed_mine && SDL_GetTicks() - kept_at > 8000) { kept_at = SDL_GetTicks(); if (memcmp(&keep.my, &my, sizeof my) || !keep.changed) store(); }
        if (toast_end && SDL_GetTicks() > toast_end) { toast_end = 0; again = 1; }
        if (again) draw();
    }
}
