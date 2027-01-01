/* Mercato: maths for every day. Six places: Bancarella (money), Stazione (time), Cucina (weights, litres, recipes), Giornale (graphs, mean),
   Luna park (chance), Il giro in città (one day in five steps). Four levels, five questions a round, up to three stars, no clock running.
   The questions are in mercato_domande.h. Kept in ~/.mercato, with the kind of every question that went wrong and its date (for a later "Ripasso"). */
#include "kit.h"
#include <stddef.h>
#include "suoni.h"
#include "premi.h"
#include "comune.h"
#include "mercato_domande.h"

#define NPLACE 6
#define NLV 4
#define NLOG 300
#define MAXTRAY 14
enum { MENU, PLAY, END };
enum { ASK, RIGHT, SHOWN };
enum { K_BACK, K_PLACE, K_LEVEL, K_HINT, K_MAIN, K_COIN, K_TRAY, K_FACE, K_PAD, K_STEP, K_GLASS, K_BAR, K_OPT, K_WHEEL, K_SAME, K_TRY, K_AGAIN, K_MENU, K_BOARD };

typedef struct { SDL_Rect r; int kind, arg; } Item;
static const char *PLACE[NPLACE] = {"Bancarella", "Stazione", "Cucina", "Giornale", "Luna park", "Il giro in città"};
static const char *PSUB[NPLACE] = {"paghi e dai il resto", "orari e durate", "pesi e ricette", "grafici e medie", "che cosa è più probabile", "un po’ di tutto, in 5 passi"};
static const char *LNAME[NLV] = {"Facile", "Medio", "Difficile", "Esperto"};
static const int MONEY[10] = {1000, 500, 200, 100, 50, 20, 10, 5, 2, 1};
static const char *GOODART[12] = {"mele", "pane", "latte", "banane", "uova", "formaggio", "arance", "carote", "pomodori", "succo", "biscotti", "miele"};
enum { GREEN = 0x1c8a3c, DEEP = 0x1d2340, SLATE = 0x59677f, STEEL = 0xaebbd0, PALE = 0xcdb8e4, RED = 0xe23c36, BLUE = 0x2f6fe0 };
#define RGB(c) ((SDL_Color){(c) >> 16, ((c) >> 8) & 255, (c) & 255, 255})
static const SDL_Color YELLOW = {255, 212, 92, 255};

static SDL_Surface *plain, *home[2], *back[2], *star[2], *dstar[2], *bigstar[2], *coin, *who[8][3], *wall, *counter, *tent[NPLACE], *board_p, *icon[NPLACE], *money[10], *face, *jug[2], *scale_p, *goods_p[12], *wheel_p[2];
static TTF_Font *f36, *f24;
static Item items[48];
static int nitems, hover = -1, mode, trace, times;

static struct {
    char mark[8];
    int level, coins, rounds;
    Uint8 stars[NPLACE][NLV];
    int playing, place, plevel, at; Uint32 seed; Uint8 got[NQ];         /* got: 2 right at once, 1 later, 0 shown */
    int nlog; struct { int day; Uint8 place, level, kind, got; } log[NLOG];     /* the last questions: what went well and what did not */
    int tries, answered;                        /* of the question at hand, so that leaving and coming back changes nothing; at the end: earlier files still open */
} k = {.mark = "MERCAT1", .level = 0};

static Q qs[NQ], *q = qs;
static int state, tries, hint_on, person, sel, newstars, newbest, newcoins, dragging;
static char note[90];
/* the answer in the making */
static struct { int tray[MAXTRAY], n, t, g, v[5], pick, ntyped, ran, won[2], goal[2]; char typed[12]; } a;
static Uint32 run_at;

/* ---------------------------------------------------------------- saving */
static void path(char *p, size_t n) { const char *h = getenv("HOME"); snprintf(p, n, "%s/.mercato", h ? h : "/tmp"); }
static void load(void)
{
    char p[700];
    static typeof(k) t;
    path(p, sizeof p);
    FILE *f = fopen(p, "rb");
    if (!f) return;
    int ok = fread(&t, 1, sizeof t, f) >= offsetof(typeof(k), log) && !memcmp(t.mark, k.mark, 8) && (unsigned)t.level < NLV && t.coins >= 0 && t.rounds >= 0 && t.nlog >= 0;
    fclose(f);
    if (!ok) return;                            /* a damaged file must not break anything */
    for (int i = 0; i < NPLACE; i++) for (int l = 0; l < NLV; l++) if (t.stars[i][l] > 3) t.stars[i][l] = 0;
    if ((unsigned)t.place >= NPLACE || (unsigned)t.plevel >= NLV || (unsigned)t.at >= NQ) t.playing = t.place = t.plevel = t.at = 0;
    for (int i = 0; i < NQ; i++) if (t.got[i] > 2) t.got[i] = 0;
    t.tries = SDL_clamp(t.tries, 0, 2); t.answered = t.playing && t.answered == 1;
    k = t;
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
        int n = (int)in, cov = (int)((1 - (in - n)) * 255);
        if (y + v < 0 || y + v >= H) continue;
        Uint32 *o = row(scr, y + v);
        if (in > 0) { o[x + n] = mix(o[x + n], c, cov); o[x + w - 1 - n] = mix(o[x + w - 1 - n], c, cov); n++; }
        if (w > 2 * n) box(scr, (SDL_Rect){x + n, y + v, w - 2 * n, 1}, c);
    }
}
/* a line with round ends */
static void seg(double x0, double y0, double x1, double y1, double w, Uint32 c)
{
    double dx = x1 - x0, dy = y1 - y0, len = dx * dx + dy * dy, r = w / 2;
    for (int y = SDL_max(0, (int)(SDL_min(y0, y1) - r - 1)); y <= SDL_min(H - 1, (int)(SDL_max(y0, y1) + r + 1)); y++) {
        Uint32 *o = row(scr, y);
        for (int x = SDL_max(0, (int)(SDL_min(x0, x1) - r - 1)); x <= SDL_min(W - 1, (int)(SDL_max(x0, x1) + r + 1)); x++) {
            double t = len > 0 ? ((x - x0) * dx + (y - y0) * dy) / len : 0;
            t = SDL_clamp(t, 0, 1);
            double ex = x - x0 - t * dx, ey = y - y0 - t * dy, d = ex * ex + ey * ey;
            if (d >= (r + .5) * (r + .5)) continue;
            d = r + .5 - sqrt(d);
            o[x] = d >= 1 ? 0xff000000 | c : mix(o[x], c, (unsigned)(d * 255));
        }
    }
}
static void add(int kind, int arg, SDL_Rect r) { if (nitems < (int)SDL_arraysize(items)) items[nitems++] = (Item){r, kind, arg}; }
static int is_hover(void) { return hover == nitems; }
static void ring(SDL_Rect r, int rad, Uint32 c, Uint32 in) { rbox(r.x - 5, r.y - 5, r.w + 10, r.h + 10, rad + 5, c); rbox(r.x - 2, r.y - 2, r.w + 4, r.h + 4, rad + 2, in); }
static void pill(int x, int y, int w, int h, const char *s, int kind, int arg, Uint32 bg_c, SDL_Color fg)
{
    TTF_Font *f = h > 40 ? f18 : f16;
    int tw;
    TTF_SizeUTF8(f, s, &tw, NULL);
    if (tw > w - 16) f = f16;
    if (is_hover()) ring((SDL_Rect){x, y, w, h}, h / 2, bg_c == SUN ? 0xffffff : SUN, NIGHT);
    rbox(x, y, w, h, h / 2, bg_c);
    text(f, s, x + w / 2, y + (h - TTF_FontHeight(f)) / 2, fg, 1, w - 12);
    add(kind, arg, (SDL_Rect){x, y, w, h});
}
/* words in lines; gives how many lines; draws nothing when y < 0 */
static int para(TTF_Font *f, const char *s, int x, int y, int w, int lh, SDL_Color c, int centre)
{
    char line[330] = "", trial[320];
    int tw, n = 0;
    while (*s) {
        int l = (int)strcspn(s, " \n");
        snprintf(trial, sizeof trial, "%s%s%.*s", line, *line ? " " : "", l, s);
        TTF_SizeUTF8(f, trial, &tw, NULL);
        if (tw > w && *line) { if (y >= 0) text(f, line, x, y + n * lh, c, centre, 0); n++; snprintf(line, sizeof line, "%.*s", l, s); }
        else snprintf(line, sizeof line, "%s", trial);
        s += l;
        if (*s == '\n') { if (y >= 0) text(f, line, x, y + n * lh, c, centre, 0); n++; *line = 0; s++; }
        while (*s == ' ') s++;
    }
    if (*line) { if (y >= 0) text(f, line, x, y + n * lh, c, centre, 0); n++; }
    return n;
}
static void header(const char *s, int inside)
{
    char c[16];
    int w;
    put((inside ? back : home)[is_hover()], scr, 12, 2);
    add(K_BACK, 0, (SDL_Rect){20, 10, 118, 44});
    text(f20, s, 204, 20, WHITE, 0, 380);
    snprintf(c, sizeof c, "%d", k.coins);
    TTF_SizeUTF8(f18, c, &w, NULL);
    text(f18, c, 780, 21, WHITE, 2, 0);
    put(coin, scr, 780 - w - 32, 19);
}

/* ---------------------------------------------------------------- the round */
static const char *fmt_ans(int v)
{
    return q->unit == U_EURO ? eur(v) : q->unit == U_MIN ? str("%d min", v) : q->unit == U_G ? str("%d g", v) : q->unit == U_ML ? str("%d ml", v) : str("%d", v);
}
static int tray_sum(void) { int s = 0; for (int i = 0; i < a.n; i++) s += MONEY[a.tray[i]]; return s; }
static int typed_value(void)                    /* -1: nothing written */
{
    int e = 0, c = 0, d = -1;
    if (!*a.typed) return -1;
    for (const char *s = a.typed; *s; s++) if (*s == ',') d = 0; else if (d < 0) e = e * 10 + *s - '0'; else if (d < 2) { c = c * 10 + *s - '0'; d++; }
    if (d == 1) c *= 10;
    return q->unit == U_EURO ? e * 100 + c : e;
}
static void tell(const char *s) { snprintf(note, sizeof note, "%s", s); suono(SU_BUMP); }     /* on the counter, in front of the person */
static void draw_wheel(int i)
{
    int n = 156, r = 66;
    SDL_FreeSurface(wheel_p[i]);
    wheel_p[i] = SDL_CreateRGBSurfaceWithFormat(0, n, n, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!wheel_p[i]) return;
    static const Uint32 C[3] = {0xffc52b, 0x2f9df4, 0x8b5cf0};
    double part = 2 * M_PI / q->nw[i];
    for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
        double dx = x - n / 2 + .5, dy = y - n / 2 + .5, d = sqrt(dx * dx + dy * dy);
        Uint32 c = 0x35104f;
        if (d > r + 6) { row(wheel_p[i], y)[x] = 0; continue; }
        if (d < r + .5) {
            double at = atan2(dx, -dy);
            if (at < 0) at += 2 * M_PI;
            int s = SDL_min(q->nw[i] - 1, (int)(at / part));
            double e = (at - s * part) * d, g = ((s + 1) * part - at) * d, m = SDL_min(e, g);        /* how far from the border of the slice */
            c = C[q->wheel[i][s] % 3];
            if (m < 1.5) c = mix(c, 0x35104f, (unsigned)(SDL_min(1, 1.5 - m) * 255));
            if (d > r - .5) c = mix(0x35104f, c, (unsigned)((r + .5 - d) * 255));
            if (d < 10) c = d < 9 ? 0xffffff : mix(c, 0xffffff, (unsigned)((10 - d) * 255));
        }
        row(wheel_p[i], y)[x] = (d > r + 5 ? (Uint32)((r + 6 - d) * 255) : 255u) << 24 | (c & 0xffffff);
    }
}
static void fresh(void)                         /* a new question */
{
    q = &qs[k.at];
    memset(&a, 0, sizeof a);
    a.pick = -1; a.t = q->start;
    if (q->wid == W_WHEEL) { draw_wheel(0); draw_wheel(1); }
    state = ASK; tries = hint_on = sel = dragging = 0; run_at = 0; *note = 0;
    person = (int)((k.seed + (Uint32)k.at * 3) % 8);
    if (k.place == 5) person = (int)(k.seed % 8);
    if (trace) { printf("Q %d %d kind %d wid %d ans %d min %d start %d step %d top %d v %d %d %d %d %d nopt %d panel %d unit %d | %s %s\n", k.place, k.plevel, q->kind, q->wid, q->ans, q->min, q->start, q->unit1, q->top, q->v[0], q->v[1], q->v[2], q->v[3], q->v[4], q->nopt, q->panel, q->unit, q->ask[0], q->ask[1]); fflush(stdout); }
}
static void finish(void);
static void open_place(int p)
{
    if (!(k.playing && k.place == p && k.plevel == k.level)) {      /* else: go on where it was left */
        k.playing = 1; k.place = p; k.plevel = k.level; k.at = k.tries = k.answered = 0;
        k.seed = (Uint32)rand() << 8 ^ (Uint32)rand() ^ SDL_GetTicks();
        if (getenv("EEE_SEED")) k.seed = (Uint32)atoi(getenv("EEE_SEED"));
        memset(k.got, 0, sizeof k.got);
        store();
    }
    make_round(qs, k.place, k.plevel, k.seed);
    int over = k.answered && k.at == NQ - 1;
    if (k.answered && !over) { k.at++; k.answered = k.tries = 0; store(); }     /* it had its answer already: the next one */
    mode = PLAY; fresh();
    tries = k.tries;
    if (over) finish();
}
static void finish(void)
{
    int first = 0, right = 0;
    for (int i = 0; i < NQ; i++) { first += k.got[i] == 2; right += k.got[i] > 0; }
    newstars = first == NQ ? 3 : first >= 3 ? 2 : right ? 1 : 0;
    newcoins = first * 3 + (right - first);
    newbest = newstars > k.stars[k.place][k.plevel];
    if (newbest) k.stars[k.place][k.plevel] = (Uint8)newstars;
    k.coins += newcoins; k.rounds++; k.playing = k.at = k.tries = k.answered = 0;
    store(); ripasso_salva();
    { char t[8]; snprintf(t, sizeof t, "%d", k.place); fatto_parte("mercato", t); }
    fatto_bene("mercato", newstars >= 2 && k.plevel >= 2);
    suono(newstars > 1 ? SU_WIN : SU_STAR);
    mode = END;
    if (trace) { printf("END stars %d coins %d\n", newstars, newcoins); fflush(stdout); }
}
/* the question in words alone, for the Ripasso (ripasso.h): a missed one comes back on other days. The ones that need their picture only count for the day. */
static void remember_words(int good)
{
    char s[330] = "", r[24], key[24];
    const char *unit = q->unit == U_EURO ? "€" : q->unit == U_MIN ? "minuti" : q->unit == U_G ? "grammi" : q->unit == U_ML ? "ml" : "";
    int when = 0, e, c, n = 0, sum = 0;
    unsigned h = 5381;
    switch (q->kind) {
    case Q_SUM: for (int i = 0; i < q->nrow; i++) snprintf(s + strlen(s), sizeof s - strlen(s), "%s%s", i ? " + " : "Quanto fa ", q->row[i].b); strcat(s, "?"); break;
    case Q_CHANGE: case Q_FEWEST: case Q_EXTRA:
        if (sscanf(q->row[q->nrow - 1].b, "%d,%d", &e, &c) == 2) snprintf(s, sizeof s, "Il conto è %s. Paghi con %s. Quanto ricevi di resto?", eur(e * 100 + c - q->ans), eur(e * 100 + c));
        break;
    case Q_TIMES: if (strstr(q->ask[0], " cost")) snprintf(s, sizeof s, "%s %s", q->ask[0], q->ask[1]); else snprintf(s, sizeof s, "%s Ogni pezzo costa %s. %s", q->ask[0], q->row[0].b, q->ask[1]); break;
    case Q_KILO: if (strstr(q->ask[0], " cost")) snprintf(s, sizeof s, "%s %s", q->ask[0], q->ask[1]); else snprintf(s, sizeof s, "%s Un chilo costa %s. %s", q->ask[0], q->row[0].b, q->ask[1]); break;
    case Q_DISCOUNT: snprintf(s, sizeof s, "Un cesto costa %s. C’è lo sconto del %s. Quanto paghi?", q->row[0].b, q->row[1].b); break;
    case Q_LASTS: case Q_LEFT: case Q_PEOPLE: case Q_GLASSES: snprintf(s, sizeof s, "%s %s", q->ask[0], q->ask[1]); break;
    case Q_ARRIVE: case Q_LEAVE: case Q_LATE: when = 1; snprintf(s, sizeof s, "%s %s", q->ask[0], q->ask[1]); break;
    case Q_POUR: case Q_WEIGH: if (strchr(q->ask[1], '?') && strncmp(q->ask[1], "Quanti", 6) == 0) snprintf(s, sizeof s, "%s %.*s?", q->ask[0], (int)strcspn(q->ask[1], "?"), q->ask[1]); break;
    case Q_RECIPE: for (int i = 0; i < q->nrow; i++) if (q->row[i].on) snprintf(s, sizeof s, "La ricetta %s dice: %s %s. %c%s", q->hb, q->row[i].a, q->row[i].b, q->ask[1][0] - 32, q->ask[1] + 1); break;
    case Q_MEAN:
        for (int i = 0; i < 5; i++) if (q->lit >> i & 1) { snprintf(s + strlen(s), sizeof s - strlen(s), "%s%d", n ? ", " : "Qual è la media di questi numeri? ", q->v[i]); n++; sum += q->v[i]; }
        if (!n || sum != n * q->ans) *s = 0;
    }
    if (strlen(s) > 190) *s = 0;
    for (const char *t = s; *t; t++) h = h * 33 + (unsigned char)*t;
    snprintf(key, sizeof key, "k%d_%08x", q->kind, h);
    if (when) {                                 /* three other times: an hour away, and some minutes away */
        char o[3][12];
        static const int OFF[6] = {60, -60, 10, -10, 30, 20};
        int from = (int)(h % 6);
        snprintf(r, sizeof r, "%s", hm(q->ans));
        for (int i = 0; i < 3; i++) snprintf(o[i], sizeof o[i], "%s", hm(q->ans + OFF[(from + i) % 6]));
        ripasso("mercato", key, good, R_SCELTA, NULL, s, r, o[0], o[1], o[2]);
    } else {
        if (q->unit == U_EURO) snprintf(r, sizeof r, "%d,%02d", q->ans / 100, q->ans % 100); else snprintf(r, sizeof r, "%d", q->ans);
        ripasso("mercato", key, good, R_NUMERO, NULL, s, r, unit, NULL, NULL);
    }
}
static void remember(int got)
{
    remember_words(got == 2);
    k.got[k.at] = (Uint8)got; k.answered = 1;
    int i = k.nlog++ % NLOG;
    k.log[i].day = p_today(); k.log[i].place = (Uint8)k.place; k.log[i].level = (Uint8)k.plevel; k.log[i].kind = (Uint8)q->kind; k.log[i].got = (Uint8)got;
    store();
}
static void show_answer(void)
{
    int c = q->ans;
    a.n = 0;
    if (q->wid == W_CASH) for (int i = 0; i < 10; i++) while (c >= MONEY[i] && a.n < MAXTRAY) { a.tray[a.n++] = i; c -= MONEY[i]; }
    a.t = q->ans; a.g = q->ans; a.pick = q->ans; memcpy(a.v, q->v, sizeof a.v);
    if (q->unit == U_EURO) snprintf(a.typed, sizeof a.typed, "%d,%02d", (q->ans / 100) % 1000, q->ans % 100); else snprintf(a.typed, sizeof a.typed, "%d", q->ans % 100000);
}
static void check_answer(void)
{
    int v = 0, ok, d = 0, most = 3;
    const char *s = NULL;
    switch (q->wid) {
    case W_CASH: v = tray_sum(); if (!a.n) { tell("Clicca le monete per metterle nel vassoio"); return; } d = v - q->ans; if (!d && q->min && a.n > q->min) s = "Il conto è giusto! Ma si può fare con meno pezzi."; break;
    case W_CLOCK: d = ((a.t - q->ans) % 720 + 720 + 360) % 720 - 360; if (d) s = d < 0 ? "Non ancora: prova un po’ più avanti." : "Non ancora: prova un po’ più indietro."; break;
    case W_PAD: v = typed_value(); if (v < 0) { tell("Prima scrivi un numero"); return; } d = v - q->ans; break;
    case W_JUG: case W_SCALE: if (!a.g) { tell(q->wid == W_JUG ? "La brocca è ancora vuota" : "La bilancia è ancora vuota"); return; } d = a.g - q->ans; break;
    case W_BARS: for (int i = 4; i >= 0; i--) if (a.v[i] != q->v[i]) { d = 1; s = str("Quasi! Controlla la colonna di %s.", DAY[i]); } break;
    default: if (a.pick < 0) { tell(q->wid == W_WHEEL ? "Prima scegli una ruota" : "Prima scegli una risposta"); return; } d = a.pick != q->ans; s = "Non è questa. Pensaci ancora un momento."; most = q->nopt > 2 || q->even ? 2 : 1;
    }
    ok = !d && !(q->min && a.n > q->min);
    if (trace) { printf("%s\n", ok ? "RIGHT" : "WRONG"); fflush(stdout); }
    if (ok) { state = RIGHT; hint_on = 0; remember(tries ? 1 : 2); suono(SU_GOOD); *note = 0; return; }
    tries++;
    suono(SU_BAD);
    if (tries >= most) { state = SHOWN; hint_on = 0; remember(0); show_answer(); *note = 0; return; }
    k.tries = tries; store();
    snprintf(note, sizeof note, "%s", s ? s : d > 0 ? "Non ancora: è di meno." : "Non ancora: è di più.");
    if (tries == 2) hint_on = 1;
}
static void main_button(void)
{
    if (state == ASK) { check_answer(); return; }
    if (k.at == NQ - 1) { finish(); return; }
    k.at++; k.tries = k.answered = 0;
    store();
    fresh();
    suono(SU_CLICK);
}

/* ---------------------------------------------------------------- the parts of a question */
static void draw_table(SDL_Rect p)
{
    int dark = q->panel == P_BOARD, brown = q->panel == P_BILL, two = *q->hc != 0, small = p.h < 130;
    SDL_Color ink = dark ? RGB(0xc9d2f5) : DARK;
    rbox(p.x, p.y, p.w, p.h, 16, dark ? DEEP : brown ? 0xdba062 : 0xffffff);
    int y = p.y + (small ? 8 : 16), lh = small ? (q->nrow > 3 ? 28 : dark ? 24 : 34) : q->nrow > 3 ? 46 : 52, rx = p.x + p.w - 18, bx = two ? rx - 82 : rx;
    if (*q->title) {
        int hw = 0, tw, room;
        if (two) TTF_SizeUTF8(f16, q->hb, &hw, NULL);
        room = two ? bx - hw - 8 - p.x - 18 : p.w - 36;
        TTF_SizeUTF8(f18, q->title, &tw, NULL);
        text(dark ? f15 : tw > room ? f16 : f18, q->title, p.x + 18, y + (tw > room && !dark ? 2 : 0), dark ? RGB(0x8fa0d8) : DARK, 0, room);
        if (two) { text(f16, q->hb, bx, y + 2, RGB(0x7d4fa3), 2, 0); text(f16, q->hc, rx, y + 2, RGB(GREEN), 2, 0); }
        y += small ? 24 : 34;
        if (!dark) { box(scr, (SDL_Rect){p.x + 16, y - 4, p.w - 32, 2}, brown ? 0xc0854a : 0xd6c4ec); y += 6; }
    }
    if (small && !*q->title) y += (106 - q->nrow * lh) / 2;
    if (brown && !small && q->wid == W_PAD) {
        box(scr, (SDL_Rect){p.x + 16, p.y + p.h - 66, p.w - 32, 2}, 0xc0854a);
        text(f20, q->kind == Q_DISCOUNT ? "Prezzo scontato" : "Da pagare", p.x + 18, p.y + p.h - 48, DARK, 0, 0);
        if (state == ASK) { rbox(rx - 56, p.y + p.h - 54, 58, 38, 10, SUN); text(f20, "?", rx - 27, p.y + p.h - 48, DARK, 1, 0); }
        else text(f24, eur(q->ans), rx, p.y + p.h - 50, DARK, 2, 0);
        lh = q->nrow > 2 ? 56 : 66; y = p.y + 10 + (182 - q->nrow * lh) / 2;
    }
    for (int i = 0; i < q->nrow; i++, y += lh) {
        int tx = p.x + 18, ty = y + (lh - 22) / 2;
        SDL_Color c = dark && q->row[i].on ? YELLOW : ink;
        int per = !strcmp(q->row[i].c, "al chilo");
        if (q->row[i].icon >= 0) {
            SDL_Surface *g = goods_p[q->row[i].icon];
            if (small) { static SDL_Surface *mini[12]; if (!mini[q->row[i].icon]) mini[q->row[i].icon] = smaller(g, 28, 28); g = mini[q->row[i].icon]; }
            put(g, scr, p.x + 12, y + (lh - g->h) / 2); tx = p.x + 12 + g->w + 8;
        }
        int won = state != ASK && (!strcmp(q->row[i].b, "?") || !strcmp(q->row[i].c, "?")) && q->row[i].on;
        for (int j = 0; j < 1 + (two || *q->row[i].c); j++) {
            const char *s = j ? q->row[i].c : q->row[i].b;
            int x = per && j ? rx : two ? (j ? rx : bx) : rx;
            if (per) { if (j) { text(f15, s, rx, ty + 18, RGB(0x5a3410), 2, 0); continue; } ty -= 6; }
            if (!strcmp(s, "?")) {
                if (won) { text(f18, fmt_ans(q->ans), x, ty, RGB(GREEN), 2, 0); continue; }
                rbox(x - 48, ty - 4, 50, 30, 8, q->row[i].on ? SUN : 0xf1e8fb); text(f18, "?", x - 23, ty, DARK, 1, 0);
            } else text(f18, s, x, ty, two && j && !dark ? RGB(GREEN) : c, 2, 0);
        }
        int bw;
        TTF_SizeUTF8(f18, q->row[i].b, &bw, NULL);
        text(q->row[i].on && brown ? f18 : f16, q->row[i].a, tx, y + (lh - 22) / 2 + 1, c, 0, (two ? bx : rx) - bw - tx - 8);
    }
}
static void draw_chart(int live)                /* live: the bars that are being drawn */
{
    const int X = 210, Y0 = 376;
    double u = 160.0 / q->top;
    rbox(X, 156, 400, 258, 16, 0xffffff);
    text(f16, q->title, X + 18, 166, DARK, 0, 364);
    for (int v = 0; v <= q->top; v += q->unit1) {
        int y = Y0 - (int)lround(v * u), big = v % q->line == 0;
        box(scr, (SDL_Rect){X + 46, y - (v == 0), 338, v ? 1 : 3}, v == 0 ? NIGHT : big ? 0xb9a5cf : 0xeee6f6);
        if (big) text(f15, str("%d", v), X + 38, y - 10, DARK, 2, 0);
    }
    for (int i = 0; i < 5; i++) {
        int x = X + 62 + i * 65, v = live && state == ASK ? a.v[i] : q->v[i], h = (int)lround(v * u);
        SDL_Rect col = {x - 10, 196, 62, 206};
        if (live && state == ASK && (hover == nitems || sel == i)) rbox(x - 6, 200, 54, 204, 8, 0xfff1c4);
        if (live) add(K_BAR, i, col);
        if (q->blank == i && state == ASK) { rbox(x, Y0 - 58, 42, 56, 6, SUN); text(f24, "?", x + 21, Y0 - 44, DARK, 1, 0); }
        else if (h > 1) { rbox(x, Y0 - h, 42, h + 1, 4, live ? 0x2f9df4 : q->lit >> i & 1 ? (q->lit & ((1 << i) - 1) ? 0xe23c6a : 0x2f9df4) : PALE); box(scr, (SDL_Rect){x, Y0 - SDL_min(h, 4), 42, SDL_min(h, 4)}, live ? 0x2f9df4 : q->lit >> i & 1 ? (q->lit & ((1 << i) - 1) ? 0xe23c6a : 0x2f9df4) : PALE); }
        if (live && state == ASK) { int hy = Y0 - h; rbox(x - 2, hy - 5, 46, 10, 5, sel == i ? NIGHT : 0x7d4fa3); }
        box(scr, (SDL_Rect){x - 8, Y0 - 1, 58, 3}, NIGHT);
        text(f15, q->lab[i], x + 21, 385, DARK, 1, 0);
    }
}
static void draw_bag(SDL_Rect p)
{
    int n = 0, col[24], i = 0;
    rbox(p.x, p.y, p.w, p.h, 16, PLUM);
    for (int c = 0; c < 4; c++) n += q->bag[c];
    n = SDL_min(n, 24);
    for (int c = 0; c < 4; c++) for (int j = 0; j < q->bag[c] && i < 24; j++) col[i++] = c;
    Uint32 keep = seed_;
    seed_ = 77 + (Uint32)n * 31 + (Uint32)q->ans;
    for (i = n - 1; i > 0; i--) { int j = rnd(0, i), t = col[i]; col[i] = col[j]; col[j] = t; }
    seed_ = keep;
    int cx = p.x + p.w / 2, per = 5, w = 236, x0 = cx - w / 2;
    rbox(x0, p.y + 34, w, 210, 44, 0xb9a5cf); rbox(x0 + 4, p.y + 38, w - 8, 202, 40, 0xf1e8fb);
    rbox(x0 + 40, p.y + 14, w - 80, 26, 10, 0xb9a5cf);
    for (i = 0; i < n; i++) {
        int r = i / per, in = SDL_min(per, n - r * per), x = cx + (int)((i % per - (in - 1) / 2.0) * 42), y = p.y + 216 - r * 39;
        disc(scr, x, y, 18, 0x35104f); disc(scr, x, y, 16, (Uint32)BAGCOL[col[i]]); disc(scr, x - 5, y - 5, 4, 0xffffff);
    }
}
static void draw_die(int x, int y, int n)
{
    static const int D[7] = {0, 16, 68, 84, 325, 341, 455 - 0};
    rbox(x, y, 88, 88, 18, NIGHT); rbox(x + 3, y + 3, 82, 82, 16, 0xffffff);
    for (int i = 0; i < 9; i++) if (D[n] >> i & 1) disc(scr, x + 22 + i % 3 * 22, y + 22 + i / 3 * 22, 8, RED);
}
static void draw_face(int cx, int cy, int t)
{
    double h = (t % 720) / 720.0 * 2 * M_PI, m = t % 60 / 60.0 * 2 * M_PI;
    put(face, scr, cx - 108, cy - 108);
    seg(cx, cy, cx + 46 * sin(h), cy - 46 * cos(h), 9, NIGHT);
    seg(cx, cy, cx + 76 * sin(m), cy - 76 * cos(m), 6, RED);
    disc(scr, cx, cy, 8, NIGHT);
}
static const char *hm12(int t) { t %= 720; return hm(t < 60 ? t + 720 : t); }
static void draw_jumps(void)
{
    rbox(474, 280, 306, 134, 16, 0xffffff);
    if (!q->nmark) {                            /* what the two hands say */
        text(f16, "Le lancette", 490, 290, DARK, 0, 0);
        seg(500, 332, 540, 332, 9, NIGHT); text(f15, "corta: le ore", 562, 322, DARK, 0, 0);
        seg(500, 366, 552, 366, 6, RED); text(f15, "lunga: i minuti", 566, 356, DARK, 0, 0);
        text(f15, "Da un numero all’altro: 5 min", 490, 386, RGB(0x7d4fa3), 0, 280);
        return;
    }
    text(f16, "Un salto alla volta", 490, 290, DARK, 0, 0);
    int full = hint_on || state != ASK, n = full ? q->nmark : 2;
    seg(502, 366, 752, 366, 4, NIGHT);
    for (int i = 0; i < n; i++) {
        double x = 502 + 250.0 * i / (n - 1);
        if (i && full) {
            double x0 = 502 + 250.0 * (i - 1) / (n - 1);
            int d = abs(q->mark[i] - q->mark[i - 1]);
            for (int j = 0; j < 12; j++) { double s = j / 12., e = (j + 1) / 12.; seg(x0 + 4 + (x - x0 - 8) * s, 356 - 88 * s * (1 - s), x0 + 4 + (x - x0 - 8) * e, 356 - 88 * e * (1 - e), 3, BLUE); }
            text(f15, d % 60 ? str(q->back ? "– %d min" : "+ %d min", d) : str(d == 60 ? (q->back ? "– %d ora" : "+ %d ora") : (q->back ? "– %d ore" : "+ %d ore"), d / 60), (int)(x + x0) / 2, 312, RGB(BLUE), 1, 0);
        }
        disc(scr, x, 366, 6, NIGHT);
        text(f15, i && i == n - 1 && state == ASK ? "?" : hm(q->mark[full ? i : 0]), (int)x + (i == 0 ? 4 : i == n - 1 ? -2 : 0), 380, DARK, 1, 0);
    }
    if (!full) text(f15, "Clicca Aiuto per vederli", 627, 326, RGB(0x7d4fa3), 1, 0);
}
static int pw(int i) { return money[i]->w; }
static void draw_cash(void)
{
    draw_table((SDL_Rect){210, 156, 276, 122});
    rbox(498, 156, 282, 122, 16, SLATE); rbox(503, 161, 272, 112, 13, STEEL);
    text(f15, q->tray, 516, 166, DARK, 0, 0);
    int all = 0;
    for (int i = 0; i < a.n; i++) all += pw(a.tray[i]) + 4;
    double x = 512, f = all > 256 ? (256.0 - pw(a.tray[a.n - 1])) / (all - pw(a.tray[a.n - 1]) - 4) : 1;
    for (int i = 0; i < a.n; i++) {
        SDL_Surface *m = money[a.tray[i]];
        SDL_Rect r = {(int)x, 218 - m->h / 2, m->w, m->h};
        if (is_hover() && state == ASK) r.y -= 4;
        put(m, scr, r.x, r.y);
        add(K_TRAY, i, r);
        x += (pw(a.tray[i]) + 4) * f;
    }
    if (!a.n) text(f15, "vuoto", 639, 208, RGB(0x4b5a72), 1, 0);
    text(f18, eur(tray_sum()), 764, 248, DARK, 2, 0);
    if (q->min) text(f15, str(a.n == 1 ? "%d pezzo" : "%d pezzi", a.n), 516, 250, DARK, 0, 0);
    rbox(210, 288, 570, 126, 16, PLUM);
    text(f15, q->kind == Q_PAY ? "Il tuo borsellino: clicca per mettere nel vassoio" : "La cassa: clicca per mettere nel vassoio", 226, 296, LILAC, 0, 540);
    int total = 0, xx = 224;
    for (int i = 0; i < 10; i++) total += pw(i);
    int gap = (542 - total) / 9;
    for (int i = 0; i < 10; i++) {
        SDL_Rect r = {xx, 350 - money[i]->h / 2, pw(i), money[i]->h};
        if (state == ASK && (is_hover() || (sel == i + 1))) rbox(r.x - 3, r.y - 3, r.w + 6, r.h + 6, i < 2 ? 8 : 40, SUN);
        put(money[i], scr, r.x, r.y);
        add(K_COIN, i, r);
        xx += pw(i) + gap;
    }
    text(f15, "Tasto destro: lo rimetti a posto", 226, 385, LILAC, 0, 0);
}
static void draw_pad(void)
{
    rbox(622, 156, 158, 258, 16, PLUM);
    text(f15, q->unit == U_EURO ? "Risposta in euro" : q->unit == U_MIN ? "Risposta in minuti" : q->unit == U_G ? "Risposta in grammi" : "Risposta", 701, 164, LILAC, 1, 0);
    rbox(638, 190, 126, 46, 12, state == ASK ? 0xffffff : 0xd9f5df);
    text(f24, *a.typed ? a.typed : state == ASK ? "_" : "", 701, 198, *a.typed ? DARK : RGB(0xb9a5cf), 1, 118);
    static const char *const KEY[12] = {"7", "8", "9", "4", "5", "6", "1", "2", "3", "0", ",", ""};
    for (int i = 0; i < 12; i++) {
        if (i == 10 && q->unit != U_EURO) continue;
        SDL_Rect r = {638 + i % 3 * 44, 246 + i / 3 * 41, i == 9 && q->unit != U_EURO ? 82 : 38, 35};
        int on = is_hover() && state == ASK;
        rbox(r.x, r.y, r.w, r.h, 9, on ? SUN : MAUVE);
        if (i < 11) text(f18, KEY[i], r.x + r.w / 2, r.y + 6, on ? DARK : WHITE, 1, 0);
        else { Uint32 c = on ? NIGHT : 0xffffff; seg(r.x + 10, r.y + 17, r.x + 28, r.y + 17, 3, c); seg(r.x + 10, r.y + 17, r.x + 17, r.y + 10, 3, c); seg(r.x + 10, r.y + 17, r.x + 17, r.y + 24, 3, c); }
        add(K_PAD, i, r);
    }
}
static void step_button(int cx, int cy, int by, int label)
{
    int plus = by > 0, on = is_hover() && state == ASK;
    if (on) disc(scr, cx, cy, 30, plus ? 0xffffff : SUN);
    disc(scr, cx, cy, 25, plus ? SUN : 0xffffff);
    if (label) text(f15, str("%s%d", plus ? "+" : "–", abs(by)), cx, cy - 10, DARK, 1, 0);
    else { seg(cx - 10, cy, cx + 10, cy, 4, NIGHT); if (plus) seg(cx, cy - 10, cx, cy + 10, 4, NIGHT); }
    add(K_STEP, by, (SDL_Rect){cx - 26, cy - 26, 52, 52});
}
#define JX 564
#define JY 206
static void draw_vessel(void)
{
    if (q->panel == P_NONE) {                   /* nothing to read: a reminder of the measures */
        int g = q->wid == W_SCALE;
        static const char *const A[2][3] = {{"1 litro", "1 brocca", "1 segno lungo"}, {"1 chilo", "1 etto", "1 chilo"}}, *const B[2][3] = {{"1000 ml", "500 ml", "100 ml"}, {"1000 g", "100 g", "10 etti"}};
        rbox(210, 156, 270, 258, 16, 0xffffff);
        text(f18, "Le misure", 228, 172, DARK, 0, 0); box(scr, (SDL_Rect){226, 202, 238, 2}, 0xd6c4ec);
        for (int i = 0; i < 3; i++) { text(f16, A[g][i], 228, 224 + i * 48, DARK, 0, 0); text(f18, B[g][i], 462, 223 + i * 48, RGB(0x7d4fa3), 2, 0); }
        text(f15, g ? "g vuol dire grammi" : "ml vuol dire millilitri", 345, 380, RGB(0x7d4fa3), 1, 0);
    } else draw_table((SDL_Rect){210, 156, 270, 258});
    rbox(492, 156, 288, 258, 16, PLUM);
    text(f16, *q->tray ? q->tray : q->title, 636, 168, WHITE, 1, 0);
    if (q->wid == W_JUG) {
        put(jug[0], scr, JX, JY);
        int y = 190 - a.g * 175 / 500;          /* the milk: 500 ml are 15 px below the rim */
        SDL_Rect from = {0, y, 144, 196 - y};
        if (a.g) SDL_BlitSurface(jug[1], &from, scr, &(SDL_Rect){JX, JY + y, 0, 0});
        for (int m = 50; m <= 500; m += 50) { int v = JY + 190 - m * 175 / 500, big = m % 100 == 0; seg(JX + 34, v, JX + 34 + (big ? 24 : 12), v, 3, big ? 0x35104f : 0x9d8bb5); if (big) text(f15, str("%d ml", m), JX + 66, v - 10, DARK, 0, 0); }
        add(K_GLASS, 0, (SDL_Rect){JX, JY, 144, 196});
        step_button(746, 300, -q->unit1, 0); step_button(526, 300, q->unit1, 0);
    } else {
        put(scale_p, scr, 541, 208);
        text(f20, str("%d g", a.g), 636, 335, RGB(0x7dffb0), 1, 0);
        int s = q->unit1 >= 50 ? 50 : 10;
        step_button(520, 252, 100, 1); step_button(520, 322, s, 1); step_button(752, 252, -100, 1); step_button(752, 322, -s, 1);
    }
}
static void draw_options(void)
{
    int narrow = q->panel == P_CHART, x = narrow ? 622 : 492, w = narrow ? 158 : 288, h = q->nopt > 3 ? 54 : 66, gap = q->nopt > 3 ? 14 : 20, y = 156 + (258 - q->nopt * h - (q->nopt - 1) * gap) / 2;
    for (int i = 0; i < q->nopt; i++, y += h + gap) {
        int on = a.pick == i, good = state != ASK && i == q->ans;
        if (is_hover() && state == ASK && !on) ring((SDL_Rect){x, y, w, h}, 16, SUN, NIGHT);
        rbox(x, y, w, h, 16, good || (on && state == ASK) ? SUN : MAUVE);
        int c = q->ocol[i], tx = x + w / 2;
        if (c) { disc(scr, x + 50, y + h / 2, 17, NIGHT); disc(scr, x + 50, y + h / 2, 15, (Uint32)c); tx += 14; }
        text(narrow || strlen(q->opt[i]) > 18 ? f18 : f20, q->opt[i], tx, y + (h - 24) / 2, good || (on && state == ASK) ? DARK : WHITE, 1, w - 12);
        add(K_OPT, i, (SDL_Rect){x, y, w, h});
    }
}
static void draw_wheels(void)
{
    for (int i = 0; i < 2; i++) {
        SDL_Rect r = {210 + i * 208, 156, 196, 258};
        int on = a.pick == i, w = wins(q, i);
        if (on) rbox(r.x - 1, r.y - 1, r.w + 2, r.h + 2, 17, SUN); else if (is_hover() && state == ASK) rbox(r.x - 1, r.y - 1, r.w + 2, r.h + 2, 17, 0xffffff);
        rbox(r.x + (on ? 4 : 2), r.y + (on ? 4 : 2), r.w - (on ? 8 : 4), r.h - (on ? 8 : 4), 14, PLUM);
        if (wheel_p[i]) put(wheel_p[i], scr, r.x + 98 - 78, 262 - 78);
        for (int j = 0; j < 15; j++) box(scr, (SDL_Rect){r.x + 98 - 10 + j * 10 / 15, 182 + j, 20 - 2 * (j * 10 / 15), 1}, 0xffffff);
        text(f18, i ? "Ruota B" : "Ruota A", r.x + 98, 350, WHITE, 1, 0);
        text(f16, hint_on || state != ASK ? str("%d su %d", w, q->nw[i]) : str("%d spicchi", q->nw[i]), r.x + 98, 377, on ? YELLOW : LILAC, 1, 0);
        add(K_WHEEL, i, r);
    }
    rbox(626, 156, 154, 258, 16, 0xffffff);
    text(f15, a.ran ? str("%d giri di prova", a.ran) : "100 giri di prova", 703, 166, DARK, 1, 0);
    if (!a.ran) { para(f15, "Vuoi vedere che cosa succede? Provale per davvero.", 703, 216, 126, 21, RGB(0x7d4fa3), 1); }
    for (int i = 0; i < 2 && a.ran; i++) {
        int h = a.won[i] * 136 / 100, x = 652 + i * 64;
        if (h > 1) rbox(x, 350 - h, 38, h, 4, i ? 0xffc52b : PALE);
        text(f16, str("%d", a.won[i]), x + 19, 350 - h - 24, DARK, 1, 0);
        text(f16, i ? "B" : "A", x + 19, 356, DARK, 1, 0);
    }
    if (a.ran) { box(scr, (SDL_Rect){642, 349, 122, 3}, NIGHT); text(f15, "vittorie", 703, 382, RGB(0x7d4fa3), 1, 0); }
}

/* ---------------------------------------------------------------- screens */
static void draw_menu(void)
{
    header("Mercato", 0);
    text(f18, "Dove andiamo oggi?", 400, 68, LILAC, 1, 0);
    for (int i = 0; i < NPLACE; i++) {
        int x = 20 + i % 3 * 257, y = 102 + i / 3 * 152, on = is_hover(), go = k.playing && k.place == i && k.plevel == k.level;
        rbox(x, y, 246, 140, 18, on ? SUN : PLUM);
        put(icon[i], scr, x + 11, y + 13);
        text(f18, PLACE[i], x + 100, y + 26, on ? DARK : WHITE, 0, 142);
        for (int j = 0; j < 3; j++) put((on ? dstar : star)[j < k.stars[i][k.level]], scr, x + 99 + j * 28, y + 56);
        text(f16, go ? k.answered && k.at == NQ - 1 ? "guarda le tue stelle" : str("continua: domanda %d di 5", k.at + 1 + k.answered) : PSUB[i], x + 16, y + 104, on ? DARK : go ? YELLOW : LILAC, 0, 222);
        add(K_PLACE, i, (SDL_Rect){x, y, 246, 140});
    }
    for (int i = 0; i < NLV; i++) pill(150 + i * 127, 416, 119, 44, LNAME[i], K_LEVEL, i, i == k.level ? SUN : MAUVE, i == k.level ? DARK : WHITE);
}
static void draw_person(void)
{
    put(wall, scr, 0, 62);
    if (!hint_on) { SDL_Surface *p = who[person][state == RIGHT ? 1 : tries && state == ASK ? 2 : 0]; put(p, scr, 7, 92); }
    put(tent[k.place], scr, 0, 62);
    if (hint_on) {
        put(board_p, scr, 6, 96);
        para(f15, q->hint, 18, 106, 160, 19, WHITE, 0);
        add(K_BOARD, 0, (SDL_Rect){6, 96, 182, 232});
    }
    put(counter, scr, 0, 336);
    if (*note) para(f15, note, 97, 352, 182, 20, WHITE, 1);
}
static void draw_play(void)
{
    header(PLACE[k.place], 1);
    for (int i = 0; i < NQ; i++) {
        if (i == k.at) disc(scr, 600 + i * 22, 32, 8, SUN);
        else disc(scr, 600 + i * 22, 32, 6, i < k.at ? SUN : MAUVE);
    }
    draw_person();
    int done = state != ASK;
    rbox(210, 68, 570, 78, 18, state == RIGHT ? 0xd9f5df : state == SHOWN ? 0xfff1c4 : 0xffffff);
    for (int i = 0; i < 16; i++) box(scr, (SDL_Rect){210 - i, 100 + i / 2, 1, 18 - i}, state == RIGHT ? 0xd9f5df : state == SHOWN ? 0xfff1c4 : 0xffffff);
    if (done) {
        int x = 232;
        if (state == RIGHT) { disc(scr, 246, 107, 17, GREEN); seg(238, 108, 244, 114, 4, 0xffffff); seg(244, 114, 255, 101, 4, 0xffffff); x = 280; }
        for (int i = 0; i < 2; i++) text(f18, q->why[i], x, 80 + i * 27, DARK, 0, 770 - x);
    } else for (int i = 0; i < 2; i++) { int w; TTF_SizeUTF8(f20, q->ask[i], &w, NULL); TTF_Font *f = w > 534 ? f18 : f20; text(f, q->ask[i], 230, (f == f18 ? 80 : 78) + i * 28, DARK, 0, 542); }
    switch (q->wid) {
    case W_CASH: draw_cash(); break;
    case W_CLOCK:
        rbox(210, 156, 252, 258, 16, PLUM);
        draw_face(336, 274, a.t);
        text(f15, "Trascina le lancette", 336, 389, LILAC, 1, 0);
        add(K_FACE, 0, (SDL_Rect){228, 166, 216, 216});
        if (q->panel == P_BOARD) draw_table((SDL_Rect){474, 156, 306, 114});
        else {
            rbox(474, 156, 306, 114, 16, DEEP);
            text(f15, "L’orologio digitale", 627, 166, RGB(0x8fa0d8), 1, 0);
            text(f36, q->kind == Q_24 && state == ASK ? hm(q->ans) : q->kind == Q_SET ? hm12(a.t) : hm(a.t), 627, 196, RGB(0x7dffb0), 1, 0);
            text(f15, q->kind == Q_24 ? "quello del cartello" : "segna la tua ora", 627, 242, RGB(0xc9d2f5), 1, 0);
        }
        draw_jumps();
        break;
    case W_PAD:
        if (q->panel == P_CHART) draw_chart(0); else if (q->panel == P_BAG) draw_bag((SDL_Rect){210, 156, 400, 258}); else draw_table((SDL_Rect){210, 156, 400, 258});
        draw_pad(); break;
    case W_JUG: case W_SCALE: draw_vessel(); break;
    case W_BARS:
        draw_chart(1);
        rbox(622, 156, 158, 258, 16, PLUM); text(f16, "La tabella", 701, 166, LILAC, 1, 0);
        for (int i = 0; i < 5; i++) { rbox(638, 196 + i * 42, 126, 36, 8, i == sel && state == ASK ? SUN : MAUVE); SDL_Color c = i == sel && state == ASK ? DARK : WHITE; text(f16, q->lab[i], 652, 204 + i * 42, c, 0, 0); text(f18, str("%d", q->v[i]), 750, 203 + i * 42, c, 2, 0); }
        break;
    case W_WHEEL: draw_wheels(); break;
    default:
        if (q->panel == P_CHART) draw_chart(0);
        else if (q->panel == P_BAG) draw_bag((SDL_Rect){210, 156, 270, 258});
        else if (q->panel == P_DICE) { rbox(210, 156, 270, 258, 16, PLUM); draw_die(246, 196, 3); draw_die(356, 196, 5); text(f16, "Due dadi: da 1 a 6 punti", 345, 316, WHITE, 1, 250); text(f15, "Qui 3 + 5 fa 8", 345, 346, LILAC, 1, 0); }
        else if (q->panel == P_CLOCK) { rbox(210, 156, 270, 258, 16, PLUM); draw_face(345, 285, q->panel_t); }
        else draw_table((SDL_Rect){210, 156, 270, 258});
        draw_options();
    }
    if (!done) {
        pill(210, 424, 110, 44, hint_on ? "Chiudi" : "Aiuto", K_HINT, 0, 0xffffff, DARK);
        if (q->wid == W_WHEEL) {
            pill(332, 424, 148, 44, a.ran && !run_at ? "Altri 100 giri" : "Prova 100 giri", K_TRY, 0, 0xffffff, DARK);
            if (q->even) pill(492, 424, 112, 44, "Uguali", K_SAME, 0, a.pick == 2 ? SUN : MAUVE, a.pick == 2 ? DARK : WHITE);
        }
    }
    const char *val = q->wid == W_CLOCK && (q->kind == Q_24 || q->panel == P_BOARD) ? (q->kind == Q_24 ? hm12(a.t) : hm(a.t)) : q->wid == W_JUG ? str("%d ml", a.g) : NULL;
    if (val) text(f20, val, 538, 434, WHITE, 1, 0);
    pill(616, 424, 164, 44, done ? (k.at + 1 < NQ ? "Avanti" : "Finito!") : q->wid == W_WHEEL && a.pick >= 0 ? (a.pick == 2 ? "Sono uguali" : a.pick ? "Scelgo la B" : "Scelgo la A") : q->wid == W_WHEEL ? "Scelgo" : q->btn, K_MAIN, 0, SUN, DARK);
}
static void draw_end(void)
{
    char s[60];
    header(str("%s, %s", PLACE[k.place], LNAME[k.plevel]), 1);
    put(wall, scr, 0, 62); put(who[person][1], scr, 7, 92); put(tent[k.place], scr, 0, 62); put(counter, scr, 0, 336);
    rbox(210, 76, 570, 330, 24, PLUM);
    text(f28, newstars == 3 ? "Perfetto!" : newstars == 2 ? "Bel lavoro!" : newstars ? "Finito!" : "Ci riprovi?", 495, 94, WHITE, 1, 0);
    for (int i = 0; i < 3; i++) put(bigstar[i < newstars], scr, 345 + i * 104, 138);
    int first = 0;
    for (int i = 0; i < NQ; i++) first += k.got[i] == 2;
    snprintf(s, sizeof s, "Giuste al primo colpo: %d su %d", first, NQ);
    text(f18, s, 495, 250, WHITE, 1, 0);
    for (int i = 0; i < NQ; i++) {              /* green: at once; yellow: later; empty: shown */
        int x = 411 + i * 42, y = 300;
        disc(scr, x, y, 15, k.got[i] == 2 ? 0x3fb85f : k.got[i] ? SUN : MAUVE);
        if (k.got[i]) { Uint32 c = k.got[i] == 2 ? 0xffffff : NIGHT; seg(x - 6, y + 1, x - 2, y + 5, 3, c); seg(x - 2, y + 5, x + 6, y - 5, 3, c); }
    }
    put(coin, scr, 442, 333); snprintf(s, sizeof s, "+ %d %s", newcoins, newcoins == 1 ? "moneta" : "monete"); text(f18, s, 474, 334, YELLOW, 0, 0);
    text(f16, newstars == 3 && k.plevel < 3 ? "Prova il livello dopo!" : newbest ? "È il tuo nuovo record." : newstars < 3 ? "Tre stelle: tutto giusto al primo colpo." : "Sei un esperto!", 495, 368, LILAC, 1, 540);
    pill(210, 424, 130, 44, "Mercato", K_MENU, 0, 0xffffff, DARK);
    pill(616, 424, 164, 44, "Un altro giro", K_AGAIN, 0, SUN, DARK);
}
static void draw(void)
{
    Uint32 t = SDL_GetTicks();
    if (!(scr = SDL_GetWindowSurface(win))) return;
    nitems = 0;
    put(plain, scr, 0, 0);
    if (mode == MENU) draw_menu(); else if (mode == PLAY) draw_play(); else draw_end();
    if (times) { printf("draw %d: %u ms\n", mode, SDL_GetTicks() - t); fflush(stdout); }
    SDL_UpdateWindowSurface(win);
}

/* ---------------------------------------------------------------- mouse and keys */
static int at(int x, int y) { for (int i = nitems - 1; i >= 0; i--) if (SDL_PointInRect(&(SDL_Point){x, y}, &items[i].r)) return i; return -1; }
static void put_coin(int i) { if (a.n == MAXTRAY) { tell("Il vassoio è pieno: usa pezzi più grandi."); return; } a.tray[a.n++] = i; suono(SU_COIN); }
static void take_coin(int i) { if (i < 0 || i >= a.n) return; memmove(a.tray + i, a.tray + i + 1, sizeof(int) * (size_t)(a.n - 1 - i)); a.n--; suono(SU_TAKE); }
static void type(int c)                         /* a digit, ',' or 8 for the eraser */
{
    int n = (int)strlen(a.typed), comma = (int)strcspn(a.typed, ",");
    if (c == 8) { if (n) a.typed[n - 1] = 0; return; }
    if (c == ',') { if (q->unit != U_EURO || comma < n || n > 4) return; if (!n) a.typed[n++] = '0'; }
    else { if (comma < n ? n - comma > 2 : n >= (q->unit == U_EURO ? 3 : 5)) return; if (n == 1 && *a.typed == '0') n = 0; }
    a.typed[n] = (char)c; a.typed[n + 1] = 0;
    suono(SU_CLICK);
}
static void pour(int by) { a.g = SDL_clamp(a.g + by, 0, q->wid == W_JUG ? 500 : 990 + (q->unit1 >= 50 ? 10 : 0)); suono(q->wid == W_JUG ? SU_WATER : SU_CLICK); }
static void glass_to(int y) { a.g = SDL_clamp((int)lround((JY + 190 - y) * 500.0 / 175 / 50) * 50, 0, 500); }
static void bar_to(int i, int y) { a.v[i] = SDL_clamp((int)lround((376 - y) * (double)q->top / 160 / q->unit1) * q->unit1, 0, q->top); sel = i; }
static double turn(double x) { while (x > M_PI) x -= 2 * M_PI; while (x < -M_PI) x += 2 * M_PI; return x; }
static void hands(int x, int y, int down)       /* a hand follows the pointer; the short one goes on by itself with the long one */
{
    double at = atan2(x - 336, 274 - y), h = (a.t % 720) / 720.0 * 2 * M_PI, m = a.t % 60 / 60.0 * 2 * M_PI, d = hypot(x - 336, y - 274);
    if (down) dragging = d < 62 && fabs(turn(at - h)) < fabs(turn(at - m)) ? 2 : 1;
    if (d < 6) return;
    if (dragging == 2) { int n = (int)lround(turn(at - h) / (2 * M_PI) * 12); a.t += n * 60; }
    else { int s = q->unit1, n = (int)lround(turn(at - m) / (2 * M_PI) * 60 / s) * s; a.t += n; }
    a.t = (a.t % 1440 + 1440) % 1440;
}
static void start_run(void)
{
    if (run_at) return;
    a.ran = a.won[0] = a.won[1] = 0; run_at = SDL_GetTicks();
}
static void run_more(void)                      /* 5 turns at a time, really by chance */
{
    for (int n = 0; n < 5 && a.ran < 100; n++, a.ran++) for (int i = 0; i < 2; i++) a.won[i] += q->wheel[i][(rand() >> 4) % q->nw[i]] == q->win;
    if (a.ran >= 100) { run_at = 0; suono(SU_POP); if (trace) { printf("RUN %d %d\n", a.won[0], a.won[1]); fflush(stdout); } } else run_at = SDL_GetTicks();
}
static void go_menu(void) { mode = MENU; toast_end = 0; run_at = 0; dragging = 0; }
static int press(Item it, int x, int y)         /* 0: close */
{
    int live = mode == PLAY && state == ASK;
    switch (it.kind) {
    case K_BACK: suono(SU_CLICK); if (mode == MENU) return 0; go_menu(); break;
    case K_MENU: suono(SU_CLICK); go_menu(); break;
    case K_PLACE: suono(SU_CLICK); open_place(it.arg); break;
    case K_LEVEL: suono(SU_CLICK); k.level = it.arg; store(); break;
    case K_AGAIN: suono(SU_CLICK); k.level = k.plevel; open_place(k.place); break;
    case K_MAIN: main_button(); break;
    case K_HINT: suono(SU_CLICK); hint_on ^= 1; break;
    case K_BOARD: hint_on = 0; break;
    default:
        if (!live) break;
        *note = 0;
        switch (it.kind) {
        case K_COIN: sel = 0; put_coin(it.arg); break;
        case K_TRAY: take_coin(it.arg); break;
        case K_FACE: hands(x, y, 1); break;
        case K_PAD: type(it.arg == 11 ? 8 : it.arg == 10 ? ',' : "7894561230"[it.arg]); break;
        case K_STEP: pour(it.arg); break;
        case K_GLASS: dragging = 3; glass_to(y); break;
        case K_BAR: dragging = 4; bar_to(it.arg, y); break;
        case K_OPT: case K_WHEEL: a.pick = it.arg; suono(SU_CLICK); break;
        case K_SAME: a.pick = 2; suono(SU_CLICK); break;
        case K_TRY: start_run(); break;
        }
    }
    return 1;
}
static int click(int x, int y) { int i = at(x, y); return i < 0 ? 1 : press(items[i], x, y); }
static void right_click(int x, int y)
{
    int i = at(x, y);
    if (i < 0 || mode != PLAY || state != ASK) return;
    if (items[i].kind == K_TRAY) take_coin(items[i].arg);
    else if (items[i].kind == K_COIN) for (int j = a.n - 1; j >= 0; j--) if (a.tray[j] == items[i].arg) { take_coin(j); break; }
}
static void wheel(int by)
{
    if (mode != PLAY || state != ASK) return;
    if (q->wid == W_CLOCK) a.t = (a.t + by * q->unit1 + 1440) % 1440;
    else if (q->wid == W_JUG || q->wid == W_SCALE) pour(by * q->unit1);
    else if (q->wid == W_BARS) { int i = hover >= 0 && hover < nitems && items[hover].kind == K_BAR ? items[hover].arg : sel; a.v[i] = SDL_clamp(a.v[i] + by * q->unit1, 0, q->top); sel = i; }
}
static void move(int dx, int dy)                /* in the menu: to the nearest one that way */
{
    int best = -1, score = 1 << 30;
    if (hover < 0 || hover >= nitems) { hover = mode == MENU ? 1 : nitems - 1; return; }
    SDL_Rect r = items[hover].r;
    for (int i = 0; i < nitems; i++) {
        SDL_Rect b = items[i].r;
        int x = b.x + b.w / 2 - r.x - r.w / 2, y = b.y + b.h / 2 - r.y - r.h / 2, along = dx ? x * dx : y * dy, side = abs(dx ? y : x);
        if (i == hover || along < 12 || side > along * 4) continue;
        if (along + 2 * side < score) { score = along + 2 * side; best = i; }
    }
    if (best >= 0) hover = best;
}
static int key(SDL_KeyboardEvent *e)            /* 0: close */
{
    SDL_Keycode s = e->keysym.sym;
    int dx = (s == SDLK_RIGHT) - (s == SDLK_LEFT), dy = (s == SDLK_DOWN) - (s == SDLK_UP), rep = e->repeat;
    if (e->keysym.mod & KMOD_ALT) return 1;
    if (s == SDLK_ESCAPE) { if (rep) return 1; if (mode == MENU) return 0; go_menu(); hover = -1; return 1; }
    if (mode != PLAY) {
        if (dx || dy) move(dx, dy);
        else if ((s == SDLK_RETURN || s == SDLK_KP_ENTER || s == SDLK_SPACE) && !rep) {
            if (mode == END && (hover < 0 || s != SDLK_SPACE)) return press((Item){.kind = K_AGAIN}, 0, 0);
            if (hover >= 0 && hover < nitems) return press(items[hover], 0, 0);
            move(0, 0);
        } else if (mode == MENU && s >= SDLK_1 && s <= SDLK_6 && !rep) open_place((int)(s - SDLK_1));
        return 1;
    }
    if (s == SDLK_RETURN || s == SDLK_KP_ENTER) { if (!rep) main_button(); return 1; }
    if (state != ASK) { if (s == SDLK_SPACE && !rep) main_button(); return 1; }
    if (s == SDLK_a && !rep) { hint_on ^= 1; return 1; }
    *note = 0;
    int num = s >= SDLK_0 && s <= SDLK_9 ? (int)(s - SDLK_0) : s == SDLK_KP_0 ? 0 : s >= SDLK_KP_1 && s <= SDLK_KP_9 ? (int)(s - SDLK_KP_1) + 1 : -1;
    int undo = s == SDLK_BACKSPACE || s == SDLK_DELETE || (s == SDLK_z && e->keysym.mod & KMOD_CTRL);
    switch (q->wid) {
    case W_CASH:
        if (dx) sel = sel ? SDL_clamp(sel + dx, 1, 10) : dx > 0 ? 1 : 10;
        else if (s == SDLK_SPACE && sel && !rep) put_coin(sel - 1);
        else if (undo) take_coin(a.n - 1);
        break;
    case W_CLOCK: if (dx || dy) a.t = (a.t + dx * q->unit1 - dy * 60 + 1440) % 1440; break;
    case W_PAD: if (num >= 0) type('0' + num); else if (s == SDLK_COMMA || s == SDLK_PERIOD || s == SDLK_KP_PERIOD || s == SDLK_KP_COMMA) type(','); else if (undo) type(8); break;
    case W_JUG: case W_SCALE: if (dx || dy) pour((dx - dy) * (dy && q->wid == W_SCALE ? 100 : q->unit1)); break;
    case W_BARS: if (dx) sel = (sel + dx + 5) % 5; else if (dy) a.v[sel] = SDL_clamp(a.v[sel] - dy * q->unit1, 0, q->top); break;
    case W_WHEEL: if (dx) a.pick = a.pick < 0 ? (dx > 0 ? 0 : 1) : SDL_clamp(a.pick + dx, 0, 1 + q->even); else if (s == SDLK_SPACE && !rep) start_run(); break;
    default: if (dx || dy) a.pick = a.pick < 0 ? 0 : (a.pick + dx + dy + q->nopt) % q->nopt;
    }
    return 1;
}

/* ---------------------------------------------------------------- the "?" */
static int my_cards(int x, int y)
{
    int i = at(x, y);
    if (i < 0) return 0;
    SDL_Rect r = items[i].r;
    if (items[i].kind == K_BACK) return card_barra(r, mode == MENU ? "Esci" : "Indietro", mode == MENU ? "Torna ai pianeti" : "Torna alle bancarelle: la partita ti aspetta");
    if (items[i].kind == K_HINT) { aiuto_card(r, NULL, hint_on ? "Chiudi" : "Aiuto", hint_on ? "Torna la persona" : "Ti dice come pensarci, non la risposta", "A"); return 1; }
    if (items[i].kind == K_TRY) { aiuto_card(r, NULL, "Prova 100 giri", "Gira le due ruote 100 volte e conta le vittorie", "Spazio"); return 1; }
    return 0;
}
static void help_tips(void)
{
    if (mode == MENU) {
        aiuto_example("esempio_mercato", "La matematica di tutti i giorni: soldi, orari, ricette, grafici e fortuna.");
        aiuto_item(K_PLACE, 0, "Scegli dove andare. In ogni posto ti aspettano cinque domande, senza fretta.");
        aiuto_item(K_PLACE, 5, "Qui vivi una giornata intera: cinque passi, uno dopo l’altro.");
        aiuto_item(K_LEVEL, -1, "Scegli quanto è difficile. Sono tutti aperti: puoi cambiare quando vuoi.");
        aiuto_key("Clic", "sceglie un posto"); aiuto_key("Frecce", "vanno da un posto all’altro"); aiuto_key("Invio o Spazio", "entra"); aiuto_key("1 - 6", "entra subito in un posto"); aiuto_key("Esc", "chiude Mercato");
    } else if (mode == PLAY) {
        static const char *const F[8] = {"soldi", "orologio", "numeri", "brocca", "bilancia", "disegna", "scegli", "ruote"};
        aiuto_first(F[q->wid]);
        aiuto_area(210, 68, 570, 78, "Leggi bene che cosa ti chiedono.");
        switch (q->wid) {
        case W_CASH:
            aiuto_area(210, 156, 276, 122, "Qui leggi quanto costa.");
            aiuto_area(210, 288, 570, 126, "Clicca le banconote e le monete per metterle nel vassoio.");
            aiuto_area(498, 156, 282, 122, "Il vassoio: sotto c’è quanto hai messo. Un clic su una moneta e torna a posto.");
            aiuto_key("Clic", "mette una moneta nel vassoio"); aiuto_key("Tasto destro", "la rimette a posto"); aiuto_key("Destra, sinistra", "scelgono una moneta"); aiuto_key("Spazio", "mette quella scelta"); aiuto_key("Ctrl + Z", "toglie l’ultima"); break;
        case W_CLOCK:
            aiuto_item(K_FACE, -1, "Trascina le lancette. Quella corta dice le ore, quella lunga e rossa i minuti.");
            if (q->nmark) aiuto_area(474, 280, 306, 134, "Con Aiuto il viaggio si divide in salti piccoli.");
            aiuto_key("Trascina", "muove una lancetta"); aiuto_key("Destra, sinistra", q->unit1 == 1 ? "un minuto avanti o indietro" : "5 minuti avanti o indietro"); aiuto_key("Su, giù", "un’ora avanti o indietro"); aiuto_key("Rotella", "muove la lancetta lunga"); break;
        case W_PAD:
            aiuto_area(210, 156, 400, 258, "Qui trovi quello che ti serve per il conto.");
            aiuto_area(622, 156, 158, 258, "Scrivi il numero con i tasti, o con la tastiera del computer.");
            aiuto_key("0 - 9", "scrivono il numero"); if (q->unit == U_EURO) aiuto_key("Virgola", "divide gli euro dai centesimi"); aiuto_key("Cancella", "cancella"); break;
        case W_JUG: case W_SCALE:
            aiuto_area(210, 156, 270, 258, "Qui leggi le misure o la ricetta.");
            aiuto_item(K_STEP, -1, q->wid == W_JUG ? "Il più versa, il meno toglie." : "Aggiungi o togli: 100 grammi, oppure pochi alla volta.");
            if (q->wid == W_JUG) aiuto_item(K_GLASS, -1, "Puoi anche cliccare nella brocca: il latte arriva lì.");
            aiuto_key("Destra, sinistra", "un po’ di più o di meno"); if (q->wid == W_SCALE) aiuto_key("Su, giù", "100 grammi di più o di meno"); aiuto_key("Rotella", "un po’ di più o di meno"); break;
        case W_BARS:
            aiuto_area(622, 156, 158, 258, "La tabella dice quanto deve essere alta ogni colonna.");
            aiuto_area(210, 156, 400, 258, "Clicca o trascina per alzare le colonne.");
            aiuto_key("Trascina", "alza o abbassa una colonna"); aiuto_key("Destra, sinistra", "scelgono una colonna"); aiuto_key("Su, giù", "la alzano o la abbassano"); break;
        case W_WHEEL:
            aiuto_item(K_WHEEL, -1, "Quale ruota fa vincere più spesso? Guarda gli spicchi del colore giusto, poi clicca la ruota.");
            aiuto_item(K_TRY, -1, "Le fa girare davvero 100 volte. Il caso a volte fa scherzi: riprova!");
            aiuto_item(K_SAME, -1, "Se nessuna delle due è migliore, scegli Uguali.");
            aiuto_key("Destra, sinistra", "scelgono la ruota"); aiuto_key("Spazio", "prova 100 giri"); break;
        default:
            aiuto_item(K_OPT, -1, "Scegli la risposta, poi conferma con il pulsante giallo.");
            aiuto_key("Clic", "sceglie una risposta"); aiuto_key("Frecce", "vanno da una risposta all’altra");
        }
        aiuto_item(K_HINT, -1, "Aiuto ti dice come pensarci, passo per passo. Non fa perdere stelle.");
        aiuto_item(K_MAIN, -1, "Quando sei pronto, conferma qui. Se sbagli, puoi riprovare.");
        aiuto_key("A", "apre e chiude l’aiuto"); aiuto_key("Invio", "conferma, poi va avanti");
    } else { aiuto_say("Tre stelle: tutto giusto al primo colpo. Verde vuol dire subito giusta, giallo giusta dopo un altro tentativo."); aiuto_key("Invio", "comincia un altro giro"); }
}

#ifdef CHECK
/* looks at many rounds: every answer can be given, every text fits */
static int fits(TTF_Font *f, const char *s, int w) { int tw; TTF_SizeUTF8(f, s, &tw, NULL); return tw <= w; }
static int check(void)
{
    int bad = 0, count = 0, kinds[NKIND] = {0}, longest = 0;
#define BAD(c, what) if (c) { bad++; static char seen[NKIND]; if (seen[q->kind]++ < 2) printf("BAD %s: place %d level %d seed %u q %d kind %d ans %d | %s | %s | %s | %s\n", what, p, l, s, i, q->kind, q->ans, q->ask[0], q->ask[1], q->why[0], q->why[1]); }
    for (int p = 0; p < NPLACE; p++) for (int l = 0; l < NLV; l++) for (Uint32 s = 1; s <= 2500; s++) {
        make_round(qs, p, l, s * 7919);
        for (int i = 0; i < NQ; i++) {
            q = &qs[i]; count++; kinds[q->kind]++;
            for (int j = 0; j < 2; j++) { BAD(!fits(f18, q->ask[j], 542) || !*q->ask[j], "ask"); BAD(!fits(f18, q->why[j], 490) || !*q->why[j], "why"); BAD(strstr(q->ask[j], "…") && q->kind != Q_CERTAIN, "cut"); }
            int n = para(f15, q->hint, 0, -1, 160, 19, WHITE, 0);
            longest = SDL_max(longest, n); BAD(n > 11 || !*q->hint, "hint"); BAD(strlen(q->hint) > 255, "hint cut");
            BAD(!fits(f18, q->btn, 150), "button"); BAD(!fits(f16, q->title, 364), "title");
            if (*q->hc) { int hw; TTF_SizeUTF8(f16, q->hb, &hw, NULL); BAD(!fits(f16, q->title, (q->wid == W_PAD ? 400 : 270) - 126 - hw), "table title"); }
            for (int j = 0; j < q->nrow; j++) { int w1, w2; TTF_SizeUTF8(f18, q->row[j].b, &w1, NULL); TTF_SizeUTF8(q->row[j].on && q->panel == P_BILL ? f18 : f16, q->row[j].a, &w2, NULL); BAD(w1 + w2 + (q->row[j].icon < 0 ? 24 : q->wid == W_CASH ? 50 : 66) + (*q->hc ? 82 : 0) > (q->wid == W_CASH ? 270 : q->wid == W_CLOCK ? 300 : q->wid == W_PAD ? 390 : 264), "row"); BAD(strlen(q->row[j].a) > 22, "row name cut"); }
            BAD(q->wid == W_CASH && (q->ans <= 0 || coins_for(q->ans) > MAXTRAY || (!l && coins_for(q->ans) > 7)), "money");
            BAD(q->wid == W_PAD && (q->ans <= 0 || q->ans > 99999), "number");
            BAD(q->wid == W_CLOCK && (q->ans % q->unit1 || q->start % q->unit1 || q->unit1 < 1), "clock");
            BAD(q->nmark && q->mark[q->nmark - 1] != q->ans, "jumps"); BAD(q->nmark > 4, "marks");
            BAD(q->wid == W_JUG && (q->ans < 50 || q->ans > 500 || q->ans % 50), "jug");
            BAD(q->wid == W_SCALE && (q->ans < 10 || q->ans > 990 || q->ans % (q->unit1 >= 50 ? 50 : 10)), "scale");
            BAD(q->wid == W_PICK && (q->nopt < 3 || (unsigned)q->ans >= (unsigned)q->nopt), "options");
            for (int j = 0; j < q->nopt; j++) for (int m = 0; m < j; m++) BAD(!strcmp(q->opt[j], q->opt[m]), "twice");
            BAD(q->wid == W_WHEEL && (wins(q, 0) < 1 || wins(q, 1) < 1 || (q->ans == 2) != (wins(q, 0) * q->nw[1] == wins(q, 1) * q->nw[0]) || (q->ans == 2 && !q->even)), "wheels");
            BAD(q->nbar && (q->v[0] > q->top || q->v[1] > q->top), "chart");
            if (s == 1 || (s == 2 && p == 5)) printf("%d.%d.%d  %s / %s\n      = %d; %s / %s\n      ? %s\n", p, l, i, q->ask[0], q->ask[1], q->ans, q->why[0], q->why[1], q->hint);
        }
        for (int i = 0; i < NQ; i++) for (int j = 0; j < i; j++) { q = &qs[i]; BAD(q->kind == qs[j].kind && q->ans == qs[j].ans && !strcmp(q->ask[0], qs[j].ask[0]) && !strcmp(q->ask[1], qs[j].ask[1]) && !memcmp(q->bag, qs[j].bag, sizeof q->bag) && !memcmp(q->v, qs[j].v, sizeof q->v), "same"); }
    }
    for (int i = 0; i < NKIND; i++) printf("kind %d: %d\n", i, kinds[i]);
    printf("%d questions, %d bad, longest help %d lines\n", count, bad, longest);
    return bad != 0;
}
#endif

int main(void)
{
    char s[80];
    kit_start("Mercato");
    srand((unsigned)time(NULL) ^ (unsigned)getpid() << 8);
    aiuto_tell = help_tips; aiuto_cards = my_cards;
    trace = getenv("EEE_TRACE") != NULL; times = getenv("EEE_TIMES") != NULL;
    f36 = font("Rubik-Bold", 36); f24 = font("Rubik-Bold", 24);
#ifdef CHECK
    return check();
#endif
    plain = pic("bg_plain");
    home[0] = pic("b_esci"); home[1] = pic("b_esci_f"); back[0] = pic("b_indietro"); back[1] = pic("b_indietro_f");
    for (int i = 0; i < 2; i++) {
        snprintf(s, sizeof s, "pizzeria_stella%d", i); star[i] = pic(s); snprintf(s, sizeof s, "pizzeria_stellona%d", i); bigstar[i] = pic(s);
        snprintf(s, sizeof s, "mercato_stella%d", i); dstar[i] = pic(s); snprintf(s, sizeof s, "mercato_brocca%d", i); jug[i] = pic(s);
    }
    for (int i = 0; i < 8; i++) for (int j = 0; j < 3; j++) { snprintf(s, sizeof s, "pizzeria_c%d_%d", i, j); who[i][j] = pic(s); }
    for (int i = 0; i < NPLACE; i++) { snprintf(s, sizeof s, "mercato_tenda%d", i); tent[i] = pic(s); snprintf(s, sizeof s, "mercato_i%d", i); icon[i] = pic(s); }
    for (int i = 0; i < 10; i++) { snprintf(s, sizeof s, "mercato_%c%d", i < 2 ? 'b' : 'm', MONEY[i]); money[i] = pic(s); }
    for (int i = 0; i < 12; i++) { snprintf(s, sizeof s, "mercato_g_%s", GOODART[i]); goods_p[i] = pic(s); }
    coin = pic("pizzeria_moneta"); wall = pic("mercato_sfondo"); counter = pic("mercato_banco"); board_p = pic("mercato_lavagna"); face = pic("mercato_orologio"); scale_p = pic("mercato_bilancia");
    load();
    printf("mercato ready after %u ms\n", SDL_GetTicks()); fflush(stdout);
    draw();
    for (;;) {
        SDL_Event ev;
        int again = 0;
        if (SDL_WaitEventTimeout(&ev, run_at ? 20 : toast_end ? 100 : 1000)) do switch (ev.type) {
            case SDL_QUIT: store(); return 0;
            case SDL_WINDOWEVENT: again = 1; break;
            case SDL_KEYDOWN: if (!key(&ev.key)) { store(); return 0; } again = 1; draw(); break;
            case SDL_MOUSEMOTION:
                if (dragging && mode == PLAY && state == ASK) {
                    if (dragging < 3) hands(ev.motion.x, ev.motion.y, 0); else if (dragging == 3) glass_to(ev.motion.y); else bar_to(sel, ev.motion.y);
                    again = 1;
                } else { int h = at(ev.motion.x, ev.motion.y); if (h != hover) { hover = h; again = 1; } }
                break;
            case SDL_MOUSEBUTTONUP: if (dragging) { dragging = 0; suono(SU_CLICK); } break;
            case SDL_MOUSEWHEEL: wheel(ev.wheel.y > 0 ? 1 : -1); again = 1; break;
            case SDL_MOUSEBUTTONDOWN:
                if (ev.button.button == SDL_BUTTON_RIGHT) right_click(ev.button.x, ev.button.y);
                else if (ev.button.button == SDL_BUTTON_LEFT && !click(ev.button.x, ev.button.y)) { store(); return 0; }
                draw();                         /* a new screen has new buttons */
                { int h = at(ev.button.x, ev.button.y); again |= h != hover; hover = h; }
                break;
        } while (SDL_PollEvent(&ev));
        Uint32 t = SDL_GetTicks();
        if (run_at && t - run_at >= 50) { run_more(); again = 1; }
        if (toast_end && t >= toast_end) { toast_end = 0; again = 1; }
        if (again) draw();
    }
}
