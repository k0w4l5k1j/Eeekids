/* Ripasso: the questions that went wrong in the games come back on other days: tomorrow, then after 3, 7 and 21 days (ripasso.h).
   At most ten at a time. It knows nothing about the games: every question is kept with its words, its answers and its picture.
   Opened from Missioni, and goes back there. Self-test: "ripasso check FILE" looks at every question of a ~/.ripasso. */
#include "kit.h"
#include "suoni.h"
#include "premi.h"
#include "art/italia_dati.h"
#include "art/mondo_dati.h"

enum { PLAY, DONE, END, EMPTY };
enum { K_BACK, K_OPT, K_DIGIT, K_COMMA, K_RUB, K_OK, K_NEXT, K_MORE, K_MISSIONI };
#define MOST 10
#define PX 24                                   /* the picture of a question */
#define PY 76
#define PW 408
#define PH 380
#define GREEN 0x6fd38b
#define ROSE 0xff9aa6
typedef struct { SDL_Rect r; int kind, arg; } Item;

static const SDL_Color YELLOW = {255, 212, 92, 255};
static SDL_Surface *plain, *back[2], *picture, *moon;
static TTF_Font *f40;
static Item items[24];
static int nitems, hover = -1, mode;
static Ripasso all[R_MAX], *q;
static int nall, turn[2 * MOST + 2], nturn, at, first_n, again_n;        /* turn: numbers in all[]; the ones after first_n are second tries of today */
static char opt[4][64], typed[10];
static int nopt, right_opt, chosen, good, good_n, learnt[MOST], nlearnt, got_step, left_more;
static char mark[2 * MOST + 2], gift;                 /* 1 right, 2 wrong */
static int trace;

/* ---------------------------------------------------------------- shapes */
static Uint32 *row(SDL_Surface *d, int y) { return (Uint32 *)((Uint8 *)d->pixels + y * d->pitch); }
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
static void stroke(double x0, double y0, double x1, double y1, double r, Uint32 c)
{
    int n = SDL_max(1, (int)(hypot(x1 - x0, y1 - y0) / SDL_max(1, r * .6)));
    for (int i = 0; i <= n; i++) disc(scr, x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n, r, c);
}
static void tick(int x, int y, double k, Uint32 c) { stroke(x - 9 * k, y, x - 3 * k, y + 7 * k, 2.4 * k, c); stroke(x - 3 * k, y + 7 * k, x + 10 * k, y - 8 * k, 2.4 * k, c); }
static void add(int kind, int arg, SDL_Rect r) { if (nitems < (int)SDL_arraysize(items)) items[nitems++] = (Item){r, kind, arg}; }
static int is_hover(void) { return hover == nitems; }
static void pill(int x, int y, int w, int h, TTF_Font *f, const char *t, int kind, int arg, Uint32 bg_c, SDL_Color fg)
{
    int tw;
    if (kind >= 0 && is_hover()) { rbox(x - 6, y - 6, w + 12, h + 12, h / 2 + 6, bg_c == SUN ? 0xffffff : SUN); rbox(x - 3, y - 3, w + 6, h + 6, h / 2 + 3, NIGHT); }
    rbox(x, y, w, h, h / 2, bg_c);
    TTF_SizeUTF8(f, t, &tw, NULL);
    if (tw > w - 20) { f = f16; TTF_SizeUTF8(f, t, &tw, NULL); if (tw > w - 20) f = f15; }
    text(f, t, x + w / 2, y + (h - TTF_FontHeight(f)) / 2, fg, 1, w - 20);
    if (kind >= 0) add(kind, arg, (SDL_Rect){x, y, w, h});
}
static int lines(TTF_Font *f, const char *t, int cx, int y, int w, int lh, SDL_Color c, int show)       /* centred; gives how many */
{
    char l[300] = "", trial[620];
    int tw, k = 0;
    while (*t) {
        int n = (int)strcspn(t, " ");
        snprintf(trial, sizeof trial, "%s%s%.*s", l, *l ? " " : "", n, t);
        TTF_SizeUTF8(f, trial, &tw, NULL);
        if (tw > w && *l) { if (show) text(f, l, cx, y + k * lh, c, 1, 0); k++; snprintf(l, sizeof l, "%.*s", n, t); }
        else snprintf(l, sizeof l, "%.299s", trial);
        t += n; while (*t == ' ') t++;
    }
    if (show) text(f, l, cx, y + k * lh, c, 1, 0);
    return k + 1;
}
static void centred(const char *t, int cx, int cy, int w, int big, SDL_Color c)        /* in the middle of a place, in the largest letters that fit */
{
    TTF_Font *f[3] = {f40, f28, f20};
    static const int LH[3] = {48, 35, 27};
    int i = big ? 0 : 1;
    for (; i < 2; i++) { int n = lines(f[i], t, 0, 0, w, 0, c, 0); if (n <= (i ? 3 : 1)) break; }
    int n = lines(f[i], t, 0, 0, w, 0, c, 0);
    lines(f[i], t, cx, cy - n * LH[i] / 2, w, LH[i], c, 1);
}

/* ---------------------------------------------------------------- pictures */
static SDL_Surface *blank(int w, int h) { return SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888); }
static SDL_Surface *map_italy(int r)            /* the number of the region is in the red of italia_00.png, as in italia.c */
{
    SDL_Surface *z = pic("italia_00"), *d = blank(z->w, z->h);
    for (int y = 0; d && y < z->h; y++) for (int x = 0; x < z->w; x++) {
        Uint32 v = row(z, y)[x], n = v >> 16 & 31, g = v >> 8 & 255, b = v & 255, sea = mix(0x2c4fb8, 0x6b4a9a, (v >> 21 & 7) * 255 / 7), out = b ? mix(sea, 0xffffff, b) : sea;
        row(d, y)[x] = g ? mix(out, (int)n == r ? SUN : 0x8f6fbe, g) : out;
    }
    SDL_FreeSurface(z);
    return d;
}
static SDL_Surface *map_world(int k)            /* mondo_N.png, or a part of the large mondo_Ng.png when the country is small */
{
    char n[20];
    int c = CO[k].cont, x0 = 1 << 20, x1 = -1, y0 = 1 << 20, y1 = -1;
    snprintf(n, sizeof n, "mondo_%dg", c);
    SDL_Surface *z = pic(n);
    for (int y = 0; y < z->h; y++) for (int x = 0; x < z->w; x++) if ((int)(row(z, y)[x] >> 16 & 255) == k) { x0 = SDL_min(x0, x); x1 = SDL_max(x1, x); y0 = SDL_min(y0, y); y1 = SDL_max(y1, y); }
    int dot = CO[k].at[1].r > 0, big = !dot && (x1 - x0 > PW * .6 || y1 - y0 > PH * .6), cx = dot ? CO[k].at[1].x : (x0 + x1) / 2, cy = dot ? CO[k].at[1].y : (y0 + y1) / 2;
    if (!dot && x1 < 0) { SDL_FreeSurface(z); return NULL; }
    if (big) { SDL_FreeSurface(z); snprintf(n, sizeof n, "mondo_%d", c); z = pic(n); }
    int w = big ? z->w : PW, h = big ? z->h : PH, ox = big ? 0 : SDL_clamp(cx - w / 2, 0, z->w - w), oy = big ? 0 : SDL_clamp(cy - h / 2, 0, z->h - h);
    SDL_Surface *d = blank(w, h);
    for (int y = 0; d && y < h; y++) for (int x = 0; x < w; x++) {
        Uint32 v = row(z, y + oy)[x + ox], i = v >> 16 & 255, g = v >> 8 & 255, b = v & 255, col = (int)i == k ? SUN : i && i <= NC && CO[i].cont == c ? 0x8f6fbe : 0x6b4a9a, out = mix(0x2c4fb8, col, g);
        row(d, y)[x] = b ? mix(out, 0xffffff, b) : out;
    }
    for (int i = 1; d && i <= NC; i++) if (CO[i].cont == c && CO[i].at[!big].r > 0) {
        double r = CO[i].at[!big].r, X = CO[i].at[!big].x - ox, Y = CO[i].at[!big].y - oy;
        disc(d, X, Y, r + 1.2, 0xffffff); disc(d, X, Y, r - .6, i == k ? SUN : 0x8f6fbe);
    }
    if (d && !big && (dot || (x1 - x0 < 50 && y1 - y0 < 50))) for (double t = 0; t < 2 * M_PI; t += .02) disc(d, cx - ox + 36 * cos(t), cy - oy + 36 * sin(t), 2, SUN);
    SDL_FreeSurface(z);
    return d;
}
static SDL_Surface *load_picture(const char *name)
{
    SDL_Surface *s = NULL, *d;
    int k;
    if (sscanf(name, "italia#%d", &k) == 1) { if (k > 0 && k <= 20) s = map_italy(k); }
    else if (sscanf(name, "mondo#%d", &k) == 1) { if (k > 0 && k <= NC) s = map_world(k); }
    else if (*name && strspn(name, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_") == strlen(name)) {
        char p[700];
        snprintf(p, sizeof p, "%s/art/%s.png", dir, name);
        if (!access(p, R_OK)) s = pic(name);
    }
    if (!s || (s->w <= PW && s->h <= PH)) return s;
    d = smaller(s, PW, PH);
    SDL_FreeSurface(s);
    return d;
}

/* ---------------------------------------------------------------- the round */
static int visible(const char *app)             /* not hidden by the parents */
{
    const char *h = getenv("EEE_HIDE");
    char l[400], w[40];
    snprintf(l, sizeof l, ",%s,", h ? h : ""); snprintf(w, sizeof w, ",%s,", app);
    return !strstr(l, w);
}
static void ask(void)
{
    char n[40], p[700];
    q = &all[turn[at]];
    memset(opt, 0, sizeof opt); *typed = 0; chosen = -1; good = 0; hover = -1; nopt = 0; right_opt = 0;
    if (q->kind == R_SCELTA) {
        snprintf(opt[nopt++], sizeof opt[0], "%s", q->ans);
        for (int i = 0; i < 3; i++) if (*q->no[i]) snprintf(opt[nopt++], sizeof opt[0], "%s", q->no[i]);
        for (int i = nopt - 1; i > 0; i--) { int j = rand() % (i + 1); char t[64]; memcpy(t, opt[i], 64); memcpy(opt[i], opt[j], 64); memcpy(opt[j], t, 64); }
        for (int i = 0; i < nopt; i++) if (!strcmp(opt[i], q->ans)) right_opt = i;
    }
    SDL_FreeSurface(picture); picture = load_picture(q->pic);
    SDL_FreeSurface(moon); moon = NULL;
    snprintf(n, sizeof n, "moon_%.13s", q->app); snprintf(p, sizeof p, "%s/art/%s.png", dir, n);
    if (strspn(q->app, "abcdefghijklmnopqrstuvwxyz") == strlen(q->app) && !access(p, R_OK)) { SDL_Surface *m = pic(n); moon = smaller(m, 44, 44); if (moon != m) SDL_FreeSurface(m); }
    mode = PLAY;
    if (trace) { printf("ASK %s %s kind %d answer %s option %d\n", q->app, q->key, q->kind, q->ans, right_opt); fflush(stdout); }
}
static void start(void)
{
    int today = r_today(), due = 0;
    nall = r_load(all); nturn = at = good_n = nlearnt = again_n = 0;
    memset(mark, 0, sizeof mark);
    static int list[R_MAX];
    for (int i = 0; i < nall; i++) if (r_is_due(&all[i], today) && visible(all[i].app)) list[due++] = i;
    for (int i = due - 1; i > 0; i--) { int j = rand() % (i + 1), t = list[i]; list[i] = list[j]; list[j] = t; }
    for (int i = 1; i < due; i++) for (int j = i; j > 0 && all[list[j]].due < all[list[j - 1]].due; j--) { int t = list[j]; list[j] = list[j - 1]; list[j - 1] = t; }       /* the ones that wait longest first */
    for (int i = 0; i < due && i < MOST; i++) turn[nturn++] = list[i];
    left_more = due - nturn; first_n = nturn;
    for (int i = nturn - 1; i > 0; i--) { int j = rand() % (i + 1), t = turn[i]; turn[i] = turn[j]; turn[j] = t; }
    if (nturn) ask(); else { mode = EMPTY; sfide_fatto("ripasso"); }    /* nothing waits today: a challenge for the Ripasso of today is done */
}
static void finish(void)
{
    mode = END; hover = -1;
    left_more = 0;
    for (int i = 0; i < nall; i++) left_more += r_is_due(&all[i], r_today()) && visible(all[i].app);
    { char today[720]; p_done(today, sizeof today, p_today()); gift = !p_has(today, "ripasso"); }
    fatto("ripasso"); suono(SU_WIN);
}
static void answered(int ok)
{
    good = ok; mode = DONE; hover = -1;
    suono(ok ? SU_GOOD : SU_BAD);
    mark[at] = ok ? 1 : 2;
    if (at < first_n) {
        giorno_conta(q->app, ok, !ok, 0);
        r_answer(q, ok, r_today());
        good_n += ok;
        if (q->step == R_LEARNT) learnt[nlearnt++] = turn[at];
        r_store(all, nall);
    }
    got_step = q->step;
    if (!ok && again_n < MOST) { int n = 0; for (int i = first_n; i < nturn; i++) n += turn[i] == turn[at]; if (n < 2) { turn[nturn++] = turn[at]; again_n++; } }     /* once more at the end, while it is fresh */
    if (trace) { printf("%s step %d\n", ok ? "RIGHT" : "WRONG", q->step); fflush(stdout); }
}
static void go_on(void) { if (++at >= nturn) finish(); else { ask(); suono(SU_CLICK); } }
static double value(const char *s) { char t[70]; snprintf(t, sizeof t, "%s", s); for (char *c = t; *c; c++) if (*c == ',') *c = '.'; return atof(t); }      /* the decimal sign of the C locale */
static void check_number(void)
{
    if (!*typed) { say("Prima scrivi un numero"); return; }
    answered(fabs(value(typed) - value(q->ans)) < .0005);
}
static void letter(char c)
{
    size_t n = strlen(typed);
    if (mode != PLAY || q->kind != R_NUMERO || n > 7) return;
    if (c == ',' && (!n || strchr(typed, ','))) return;
    if (c != ',' && strchr(typed, ',') && strlen(strchr(typed, ',')) > 2) return;
    if (!strcmp(typed, "0") && c != ',') n = 0;
    typed[n] = c; typed[n + 1] = 0;
    suono(SU_CLICK);
}
static void leave(void)                         /* back to Missioni, in our place: the launcher sees one program */
{
    char p[600];
    snprintf(p, sizeof p, "%s/missioni", dir);
    put(plain, scr, 0, 0); SDL_UpdateWindowSurface(win);
    SDL_Quit();
    execl(p, p, (char *)NULL);
    exit(0);
}

/* ---------------------------------------------------------------- drawing */
static void header(void)
{
    put(back[is_hover()], scr, 12, 2);
    add(K_BACK, 0, (SDL_Rect){20, 10, 118, 44});
    text(f28, "Ripasso", 204, 14, WHITE, 0, 0);
    if (mode > DONE) return;
    int n = nturn, x = 776 - (n - 1) * 22;
    for (int i = 0; i < n; i++) disc(scr, x + i * 22, 32, i == at ? 8 : 6, mark[i] == 1 ? GREEN : mark[i] ? ROSE : i == at ? 0xffffff : MAUVE);
}
static const char *when_text(void)
{
    if (at >= first_n) return good ? "Bene! Domani torna." : "Domani ci riproviamo.";
    if (!good) return "Te lo richiedo domani.";
    return got_step == 1 ? "Torna tra 3 giorni." : got_step == 2 ? "Torna tra una settimana." : got_step == 3 ? "Torna tra 3 settimane." : "Ormai la sai!";
}
static void option(int i, int x, int y, int w, int h)
{
    int done = mode == DONE, r = i == right_opt;
    Uint32 c = !done ? 0xffffff : r ? GREEN : i == chosen ? ROSE : 0x6a3290;
    pill(x, y, w, h, f20, opt[i], done ? -1 : K_OPT, i, c, done && !r && i != chosen ? LILAC : DARK);
    if (done && r) { disc(scr, x + 7, y + 7, 15, NIGHT); disc(scr, x + 7, y + 7, 13, 0xffffff); tick(x + 7, y + 7, .7, NIGHT); }       /* on the corner: a long answer needs the whole width */
}
static void draw_source(int x, int y, int cx)   /* which game it comes from */
{
    static const struct { const char *app, *name; } N[] = {{"tabelline", "Tabelline"}, {"meteoriti", "Meteoriti"}, {"italia", "Italia"}, {"mondo", "Mondo"}, {"bandiere", "Bandiere"}, {"mercato", "Mercato"}, {"sistema", "Sistema solare"}, {"animali", "Animali"}, {"letture", "Letture"}};
    const char *s = "";
    int w;
    for (size_t i = 0; i < SDL_arraysize(N); i++) if (!strcmp(N[i].app, q->app)) s = N[i].name;
    TTF_SizeUTF8(f16, s, &w, NULL);
    int all_w = w + (moon ? 52 : 0), X = cx ? x - all_w / 2 : x;
    if (moon) { put(moon, scr, X + 22 - moon->w / 2, y + 22 - moon->h / 2); X += 52; }
    text(f16, s, X, y + 12, LILAC, 0, 0);
}
static void draw_play(void)
{
    char t[140];
    int done = mode == DONE;
    if (picture) {
        int w = picture->w, h = picture->h, x = PX + (PW - w) / 2, y = PY + (PH - h) / 2, map = strchr(q->pic, '#') != NULL;
        if (!map) rbox(PX, PY, PW, PH, 20, strncmp(q->pic, "animali", 7) ? PLUM : 0xffffff);
        put(picture, scr, x, y);
        draw_source(452, 72, 0);
        centred(q->ask, 614, 158, 322, 0, WHITE);
        for (int i = 0; i < nopt; i++) option(i, 452, 208 + i * 53, 324, 46);
        if (done) { text(f16, when_text(), 452, 432, good ? YELLOW : WHITE, 0, 190); pill(656, 424, 120, 44, f18, "Avanti", K_NEXT, 0, SUN, DARK); }
        if (q->kind == R_SCELTA) return;
    }
    rbox(24, 70, 752, 176, 22, PLUM);
    draw_source(400, 78, 1);
    centred(q->ask, 400, 178, 700, q->kind == R_NUMERO, WHITE);
    if (q->kind == R_SCELTA) {
        for (int i = 0; i < nopt; i++) option(i, 24 + i % 2 * 384, 266 + i / 2 * 68, 368, 54);
        if (done) { text(f18, when_text(), 400, 424, good ? YELLOW : WHITE, 2, 360); pill(424, 412, 150, 48, f18, "Avanti", K_NEXT, 0, SUN, DARK); }
        return;
    }
    Uint32 c = !done ? 0xffffff : good ? GREEN : ROSE;
    int euro = !strcmp(q->no[0], "€");
    rbox(260, 262, 280, 62, 20, c);
    snprintf(t, sizeof t, "%s%s%s", done && !good ? q->ans : *typed ? typed : done ? "" : "…", *q->no[0] ? " " : "", q->no[0]);
    text(strlen(t) > 11 ? f28 : f40, t, 400, strlen(t) > 11 ? 276 : 268, *typed || done ? DARK : (SDL_Color){160, 140, 185, 255}, 1, 270);
    if (done) {
        if (!good) { snprintf(t, sizeof t, "Hai scritto %s. Il risultato giusto è questo.", typed); text(f16, t, 400, 338, LILAC, 1, 0); }
        text(f20, when_text(), 400, 364, good ? YELLOW : WHITE, 1, 0);
        pill(325, 408, 150, 48, f18, "Avanti", K_NEXT, 0, SUN, DARK);
        return;
    }
    int keys = 11 + euro, w = 56, x = 400 - (keys * (w + 6) - 6) / 2;
    for (int i = 0; i < 10; i++, x += w + 6) { snprintf(t, sizeof t, "%d", (i + 1) % 10); pill(x, 342, w, 46, f20, t, K_DIGIT, (i + 1) % 10, MAUVE, WHITE); }
    if (euro) { pill(x, 342, w, 46, f20, ",", K_COMMA, 0, MAUVE, WHITE); x += w + 6; }
    pill(x, 342, w, 46, f20, "", K_RUB, 0, MAUVE, WHITE);
    stroke(x + 20, 365, x + 38, 365, 2, 0xffffff); stroke(x + 20, 365, x + 27, 358, 2, 0xffffff); stroke(x + 20, 365, x + 27, 372, 2, 0xffffff);
    pill(320, 410, 160, 48, f18, "Controlla", K_OK, 0, SUN, DARK);
}
static void draw_end(void)
{
    char t[200];
    rbox(130, 82, 540, 300, 26, PLUM);
    if (mode == EMPTY) {
        text(f28, "Oggi niente da ripassare", W / 2, 116, WHITE, 1, 0);
        lines(f18, "Quando sbagli una domanda in un gioco, la trovi qui il giorno dopo. Poi torna ancora, sempre più di rado, finché la sai.", W / 2, 176, 460, 27, LILAC, 1);
        int next = 99, n = 0, today = r_today();
        for (int i = 0; i < nall; i++) if (all[i].step < R_LEARNT && visible(all[i].app)) { n++; next = SDL_min(next, all[i].due - today); }
        if (n) { if (next <= 1) snprintf(t, sizeof t, "La prossima volta: domani."); else snprintf(t, sizeof t, "La prossima volta: tra %d giorni.", next); text(f18, t, W / 2, 322, YELLOW, 1, 0); }
    } else {
        text(f28, "Ripasso finito!", W / 2, 104, WHITE, 1, 0);
        snprintf(t, sizeof t, good_n == 1 ? "%d risposta giusta su %d" : "%d risposte giuste su %d", good_n, first_n);
        text(f20, t, W / 2, 152, YELLOW, 1, 0);
        int y = 196;
        if (nlearnt) {
            text(f18, nlearnt == 1 ? "Questa ormai la sai:" : "Queste ormai le sai:", W / 2, y, WHITE, 1, 0); y += 30;
            for (int i = 0; i < nlearnt && i < 3; i++, y += 25) {
                const Ripasso *r = &all[learnt[i]];
                if (strchr(r->pic, '#') || !strncmp(r->pic, "bandiere", 8)) snprintf(t, sizeof t, "%s", r->ans); else snprintf(t, sizeof t, "%.110s  %s", r->ask, r->ans);
                text(f16, t, W / 2, y, LILAC, 1, 480);
            }
        } else y += lines(f18, good_n == first_n ? "Tra qualche giorno te le richiedo, per vedere se te le ricordi ancora." : "Quelle sbagliate tornano domani. Così si impara davvero.", W / 2, y, 440, 26, LILAC, 1) * 26;
        if (gift) text(f18, "C’è una busta per te in Missioni!", W / 2, 330, WHITE, 1, 0);
    }
    if (mode == END && left_more) { pill(170, 402, 220, 48, f18, "Missioni", K_MISSIONI, 0, SUN, DARK); pill(410, 402, 220, 48, f18, "Ancora domande", K_MORE, 0, 0xffffff, DARK); }
    else pill(290, 402, 220, 48, f18, "Missioni", K_MISSIONI, 0, SUN, DARK);
}
static void draw(void)
{
    if (!(scr = SDL_GetWindowSurface(win))) return;
    Uint32 t = SDL_GetTicks();
    put(plain, scr, 0, 0);
    nitems = 0;
    header();
    if (mode <= DONE) draw_play(); else draw_end();
    if (toast_end && SDL_TICKS_PASSED(SDL_GetTicks(), toast_end)) toast_end = 0;
    draw_toast(W / 2, 200);
    SDL_UpdateWindowSurface(win);
    if (getenv("EEE_TIMES")) { printf("page %d drawn in %u ms\n", mode, SDL_GetTicks() - t); fflush(stdout); }
}

/* ---------------------------------------------------------------- input */
static void press(int kind, int arg)
{
    toast_end = 0;
    switch (kind) {
    case K_BACK: case K_MISSIONI: leave(); break;
    case K_OPT: if (mode == PLAY && arg < nopt) { chosen = arg; answered(arg == right_opt); } break;
    case K_DIGIT: letter((char)('0' + arg)); break;
    case K_COMMA: letter(','); break;
    case K_RUB: if (*typed) typed[strlen(typed) - 1] = 0; break;
    case K_OK: check_number(); break;
    case K_NEXT: go_on(); break;
    case K_MORE: start(); break;
    }
}
static int item_at(int x, int y) { for (int i = nitems - 1; i >= 0; i--) if (SDL_PointInRect(&(SDL_Point){x, y}, &items[i].r)) return i; return -1; }
static void key(SDL_KeyboardEvent *e)
{
    SDL_Keycode c = e->keysym.sym;
    if (kit_key(e)) return;
    int enter = c == SDLK_RETURN || c == SDLK_KP_ENTER, n = c >= SDLK_0 && c <= SDLK_9 ? c - SDLK_0 : c >= SDLK_KP_1 && c <= SDLK_KP_9 ? c - SDLK_KP_1 + 1 : c == SDLK_KP_0 ? 0 : -1;
    int move = (c == SDLK_RIGHT || c == SDLK_DOWN || c == SDLK_TAB) - (c == SDLK_LEFT || c == SDLK_UP);
    if (c == SDLK_BACKSPACE && mode == PLAY) { press(K_RUB, 0); return; }
    if (e->repeat) return;
    if (c == SDLK_ESCAPE) { press(K_BACK, 0); return; }
    if (mode == PLAY && q->kind == R_NUMERO && n >= 0) { letter((char)('0' + n)); return; }
    if (mode == PLAY && q->kind == R_NUMERO && (c == SDLK_COMMA || c == SDLK_PERIOD || c == SDLK_KP_PERIOD || c == SDLK_KP_COMMA)) { if (!strcmp(q->no[0], "€")) letter(','); return; }
    if (mode == PLAY && q->kind == R_SCELTA && n > 0 && n <= nopt) { press(K_OPT, n - 1); return; }
    if (move) { hover = hover < 0 ? (move > 0 ? SDL_min(1, nitems - 1) : nitems - 1) : (hover + move + nitems) % nitems; return; }
    if ((enter || c == SDLK_SPACE) && hover >= 0 && hover < nitems) { press(items[hover].kind, items[hover].arg); return; }
    if (enter || c == SDLK_SPACE) press(mode == DONE ? K_NEXT : mode >= END ? K_MISSIONI : q->kind == R_NUMERO ? K_OK : -1, 0);
}

/* ---------------------------------------------------------------- the "?" */
static void help_tips(void)
{
    if (mode == PLAY) {
        aiuto_example("esempio_ripasso", "Qui tornano le domande che hai sbagliato nei giochi.");
        aiuto_say("Se rispondi bene, la domanda torna tra 3 giorni, poi tra una settimana, poi tra tre settimane. Così resta in testa.");
        if (q->kind == R_NUMERO) { aiuto_item(K_DIGIT, -1, "Scrivi il risultato, con il mouse o con la tastiera."); aiuto_item(K_OK, -1, "Poi clicca Controlla."); }
        else aiuto_item(K_OPT, -1, "Clicca la risposta giusta. Se sbagli non perdi niente.");
        aiuto_key("Clic", "sceglie");
        if (q->kind == R_NUMERO) { aiuto_key("0 - 9", "scrivono il numero"); if (!strcmp(q->no[0], "€")) aiuto_key("Virgola", "divide gli euro dai centesimi"); aiuto_key("Cancella", "toglie l’ultima cifra"); }
        else aiuto_key("1 - 4", "scelgono una risposta");
        aiuto_key("Invio", q->kind == R_NUMERO ? "controlla" : "va avanti");
        aiuto_key("Esc", "torna a Missioni");
    } else if (mode == DONE) {
        aiuto_say("Qui vedi la risposta giusta, e quando torna la domanda.");
        aiuto_item(K_NEXT, -1, "Avanti passa alla prossima. Quelle sbagliate tornano subito anche alla fine.");
        aiuto_key("Invio", "va avanti"); aiuto_key("Esc", "torna a Missioni");
    } else {
        aiuto_say("Il primo ripasso finito della giornata ti regala una busta.");
        aiuto_item(K_MISSIONI, -1, "Qui torni alle missioni e apri la busta.");
        aiuto_item(K_MORE, -1, "Ci sono ancora domande: puoi farle adesso o un altro giorno.");
        aiuto_key("Invio", "torna a Missioni");
    }
}
static int check(void)                          /* every question kept in ~/.ripasso fits on its page */
{
    int bad = 0;
    nall = r_load(all);
    for (int i = 0; i < nall; i++) {
        Ripasso *r = &all[i];
        int w = 0;
        if (*r->pic) { SDL_Surface *s = load_picture(r->pic); if (!s) { printf("no picture: %s\n", r->pic); bad++; } SDL_FreeSurface(s); }
        if (*r->pic ? lines(f20, r->ask, 0, 0, 322, 0, WHITE, 0) > 3 : lines(f20, r->ask, 0, 0, 700, 0, WHITE, 0) > 3) { printf("long: %s\n", r->ask); bad++; }
        for (int k = -1; r->kind == R_SCELTA && k < 3; k++) { const char *t = k < 0 ? r->ans : r->no[k]; TTF_SizeUTF8(f15, t, &w, NULL); if (w > (*r->pic ? 304 : 348)) { printf("wide: %s\n", t); bad++; } for (int j = k + 1; j < 3; j++) if (*t && !strcmp(t, r->no[j])) { printf("twice: %s in %s\n", t, r->ask); bad++; } }
    }
    printf("ripasso check: %d questions, %d wrong\n", nall, bad);
    return bad != 0;
}

int main(int argc, char **argv)
{
    kit_start("Ripasso");
    aiuto_tell = help_tips;
    trace = getenv("EEE_TRACE") != NULL;
    srand((unsigned)time(NULL) ^ (unsigned)getpid() << 8);
    f40 = font("Rubik-Bold", 40);
    if (argc > 1 && !strcmp(argv[1], "check")) return check();
    SDL_Surface *b = pic("bg_plain");
    plain = SDL_ConvertSurface(b, scr->format, 0);
    if (!plain) return 1;
    SDL_FreeSurface(b);
    SDL_SetSurfaceBlendMode(plain, SDL_BLENDMODE_NONE);
    back[0] = pic("b_indietro"); back[1] = pic("b_indietro_f");
    start();
    draw();
    printf("ripasso ready after %u ms\n", SDL_GetTicks());
    fflush(stdout);
    for (;;) {
        SDL_Event ev;
        int again = 0;
        if (SDL_WaitEventTimeout(&ev, 500)) do switch (ev.type) {
            case SDL_QUIT: return 0;
            case SDL_WINDOWEVENT: again = 1; break;
            case SDL_KEYDOWN: key(&ev.key); again = 1; draw(); break;
            case SDL_MOUSEMOTION: { int h = item_at(ev.motion.x, ev.motion.y); if (h != hover) { hover = h; again = 1; } break; }
            case SDL_MOUSEBUTTONDOWN: {
                if (ev.button.button != SDL_BUTTON_LEFT) break;
                int i = item_at(ev.button.x, ev.button.y);
                if (i >= 0) press(items[i].kind, items[i].arg);
                again = 1;
                draw();
                break; }
        } while (SDL_PollEvent(&ev));
        if (toast_end && SDL_TICKS_PASSED(SDL_GetTicks(), toast_end)) again = 1;
        if (again) draw();
    }
}
