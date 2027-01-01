/* Meteoriti: a sum to solve, some rocks with possible results, and a ship that must shoot the right one.
   Only the small parts of the window that move are drawn again, so a slow computer is enough. */
#include "kit.h"
#include "suoni.h"
#include "premi.h"
#include "comune.h"

#define TOP 62                                  /* the header is above, the sky below */
#define LAND 292                                /* centre of a rock when it reaches the ship */
#define NOSE 312                                /* top of the ship */
#define BAR 412                                 /* lives and sum */
#define SHIP_MIN 44
#define SHIP_MAX (W - 44)
#define SPEED 560                               /* of the ship with the arrows, and of its shots, in pixels a second */
#define SHOT 760
#define MAXM 4
#define MAXS 3
#define MAXFX 16
#define MAXR 128

enum { B_HOME, B_PAUSA, B_GIOCA, B_CONTINUA, B_ANCORA, B_CAMBIA, B_INDIETRO, NBTN };
enum { MENU, PLAY, PAUSE, END };
enum { K_BTN, K_OP, K_LEVEL };
enum { FX_BOOM, FX_PUFF, FX_TEXT };
enum { FALLING, RIGHT, WRONG, WAIT };          /* what the sum on show is doing */

typedef struct { SDL_Rect r; int kind, arg; } Item;
#define NLV 4                                   /* Esperto: the number that is missing, 56 : ? = 8 */
typedef struct { int op, a, b, ans, hide, r; } Sum;            /* hide: the answer is b, and r the result that is written */
typedef struct { int n; double x, y; int rock; SDL_Surface *body; } Meteor;
typedef struct { double x, y; } Shot;
typedef struct { int kind; double t, x, y; SDL_Surface *s; } Fx;

static const char *BTN[NBTN] = {"b_esci", "meteoriti_b_pausa", "meteoriti_b_gioca", "meteoriti_b_continua", "meteoriti_b_ancora", "meteoriti_b_cambia", "b_indietro"};
static const char *OPIC[5] = {"piu", "meno", "per", "diviso", "misto"};
static const char *ONAME[5] = {"Più", "Meno", "Per", "Diviso", "Misto"};
static const char *SIGN[4] = {"+", "−", "×", ":"};
static const char *LNAME[NLV] = {"Facile", "Medio", "Difficile", "Esperto"};
static const char *EXAMPLE[5][NLV] = {{"14 + 8", "47 + 36", "285 + 140", "36 + ? = 90"}, {"23 − 7", "82 − 45", "340 − 125", "74 − ? = 39"}, {"5 × 4", "7 × 8", "16 × 7", "8 × ? = 96"}, {"20 : 4", "56 : 7", "112 : 7", "96 : ? = 8"}, {"un po’ di tutto", "un po’ di tutto", "un po’ di tutto", "un po’ di tutto"}};
static const double FALL[4][NLV] = {{10, 13, 20, 20}, {11, 14, 22, 22}, {10, 11, 18, 18}, {10, 11, 18, 18}};    /* seconds to come down in the first wave */

static SDL_Surface *btn[NBTN][2], *opic[5], *carta[3], *livello[3], *rock[3], *flame[2], *boom[4], *ship_pic[2], *shot_pic, *heart[2], *lives_bar, *sum_bar[3], *panel, *dialog, *bg_plain, *fondo;
static SDL_Surface *bg;                         /* everything that stands still, in the format of the window */
static TTF_Font *f40, *f34, *f24;
static Item items[16];
static int nitems, hover = -1, mode;
static int op, level, record[5][NLV];
static Meteor me[MAXM];
static Shot shots[MAXS];
static Sum now_sum;
static Fx fx[MAXFX];
static int nme, nfx, nshots, lives, score, combo, wave, left, killed, newrecord, spawned, state;
static double now, next_at, over_at, last_shot, fall_speed;     /* seconds of play; 0 = not set */
static int mouse_shot;                          /* a click: shoot on arrival, not from halfway */
static double ship = W / 2, mouse_to = -1;      /* the ship, and where the mouse calls it (-1 = nowhere) */
static Sum missed[6], recent[8];
static int nmissed, nrecent;
static struct { Sum s; int at; } review[4];     /* a missed sum comes back a little later */
static SDL_Surface *banner;
static double banner_until;
static SDL_Rect dirty[2][MAXR];                 /* what was drawn in the last picture, and in this one */
static int nd[2];
static Uint32 ended_at, f_n, f_sum, f_max;
static int trace, times;

/* ---------------------------------------------------------------- sums */
static int between(int a, int b) { return a + rand() % (b - a + 1); }

static Sum make_sum(int o, int l)
{
    if (l == 3) {                               /* the second number is missing */
        Sum s = {o == 4 ? rand() % 4 : o, 0, 0, 0, 1, 0};
        if (s.op == 0) { s.a = between(18, 160); s.b = between(13, 95); s.r = s.a + s.b; }
        else if (s.op == 1) { s.a = between(45, 220); s.b = between(12, SDL_min(s.a - 8, 95)); s.r = s.a - s.b; }
        else if (s.op == 2) { s.a = between(3, 12); s.b = between(6, 15); s.r = s.a * s.b; }
        else { s.r = between(3, 12); s.b = between(3, 12); s.a = s.r * s.b; }
        s.ans = s.b;
        return s;
    }
    static const int EASY[5] = {2, 3, 4, 5, 10};
    Sum s = {o == 4 ? rand() % 4 : o, 0, 0, 0, 0, 0};
    if (s.op == 0) {
        s.a = l == 0 ? between(3, 20) : l == 1 ? between(11, 79) : between(110, 480);
        s.b = l == 0 ? between(2, 12) : l == 1 ? between(6, 99 - s.a) : between(15, 190);
        if (l < 2 && rand() % 2) { int t = s.a; s.a = s.b; s.b = t; }
        s.ans = s.a + s.b;
    } else if (s.op == 1) {
        s.a = l == 0 ? between(8, 30) : l == 1 ? between(31, 99) : between(120, 500);
        s.b = l == 0 ? between(2, SDL_min(s.a - 1, 12)) : l == 1 ? between(6, s.a - 3) : between(15, SDL_min(s.a - 20, 250));
        s.ans = s.a - s.b;
    } else {
        int big = l == 2 && rand() % 2;
        int x = l == 0 ? EASY[rand() % 5] : l == 1 || big ? between(3, 9) : between(6, 12);
        int y = l == 0 ? between(2, 10) : l == 1 ? between(3, 10) : big ? between(11, 25) : between(6, 12);
        if (s.op == 2) { int t = rand() % 2; s.a = t ? x : y; s.b = t ? y : x; s.ans = x * y; }
        else { s.a = x * y; s.b = x; s.ans = y; }
    }
    return s;
}
static int same(Sum a, Sum b) { return a.op == b.op && ((a.a == b.a && a.b == b.b) || ((a.op == 0 || a.op == 2) && a.a == b.b && a.b == b.a)); }
static int choose_sum(Sum *out)
{
    for (int i = 0; i < 4; i++) if (review[i].at && review[i].at <= spawned) { *out = review[i].s; review[i].at = 0; return 1; }
    for (int n = 0; ; n++) {
        Sum s = make_sum(op, level);
        int seen = 0;
        for (int i = 0; n < 120 && i < SDL_min(nrecent, 8); i++) seen |= same(recent[i], s);
        if (!seen) { *out = s; return 1; }
    }
}
/* wrong results that look possible: the mistakes one really makes. The first is the right one. */
static int results(Sum s, int *v, int want)
{
    int n = 1;
    v[0] = s.ans;
    for (int tries = 0; n < want; tries++) {
        int d = rand() % 2 ? 1 : -1, x;
        if (tries > 60) x = s.ans + between(1, 12);
        else if (s.hide) x = s.ans + d * (s.op < 2 && n == 1 ? 10 : between(1, 3));
        else if (s.op == 2) x = rand() % 5 == 0 ? s.ans + 10 * d : rand() % 2 ? (s.a + d) * s.b : s.a * (s.b + d);
        else if (s.op == 3) x = s.ans + d * between(1, 2);
        else if (n == 1 && s.ans > 12) x = s.ans + 10 * d;         /* same last digit: looking at that alone is not enough */
        else x = s.ans + d * (rand() % 3 == 0 && s.ans > 100 ? 100 : rand() % 3 == 0 ? 10 : between(1, 3));
        int bad = x < 1;
        for (int i = 0; i < n; i++) bad |= v[i] == x;
        if (!bad) v[n++] = x;
    }
    return n;
}
static void sum_text(char *t, size_t n, Sum s, int whole)
{
    if (s.hide) { if (whole) snprintf(t, n, "%d %s %d = %d", s.a, SIGN[s.op], s.b, s.r); else snprintf(t, n, "%d %s ? = %d", s.a, SIGN[s.op], s.r); }
    else if (whole) snprintf(t, n, "%d %s %d = %d", s.a, SIGN[s.op], s.b, s.ans);
    else snprintf(t, n, "%d %s %d", s.a, SIGN[s.op], s.b);
}

/* ---------------------------------------------------------------- records: one small file, swapped at the end */
static void record_path(char *p, size_t n, const char *x) { const char *h = getenv("HOME"); snprintf(p, n, "%s/.meteoriti-nave%s", h ? h : "/tmp", x); }
static void load_records(void)
{
    char p[600];
    int o, l, v[21] = {0}, n = 0;
    record_path(p, sizeof p, "");
    FILE *f = fopen(p, "r");
    if (!f) return;
    if (fscanf(f, "%d %d", &o, &l) == 2 && o >= 0 && o < 5 && l >= 0 && l < 3) {
        while (n < 21 && fscanf(f, "%d", &v[n]) == 1 && v[n] >= 0) n++;
        if (n < 21 || v[15] > 3) memset(v + 15, 0, 6 * sizeof *v);       /* written before there was Esperto */
        if (n >= 15) { op = o; level = v[15] == 3 ? 3 : l; for (int i = 0; i < 15; i++) record[i / 3][i % 3] = v[i]; for (int i = 0; i < 5; i++) record[i][3] = v[16 + i]; }
    }
    fclose(f);
}
static void save_records(void)
{
    char p[600], t[600];
    record_path(p, sizeof p, ""); record_path(t, sizeof t, ".tmp");
    FILE *f = fopen(t, "w");
    if (!f) { fprintf(stderr, "records not saved\n"); return; }
    fprintf(f, "%d %d", op, SDL_min(level, 2));
    for (int i = 0; i < 15; i++) fprintf(f, " %d", record[i / 3][i % 3]);
    fprintf(f, " %d", level);                   /* the fourth level comes after what earlier versions read */
    for (int i = 0; i < 5; i++) fprintf(f, " %d", record[i][3]);
    fprintf(f, "\n");
    int ok = !fflush(f) && !fsync(fileno(f));
    ok = !fclose(f) && ok;
    if (!ok || rename(t, p)) { fprintf(stderr, "records not saved\n"); unlink(t); }
}
static void keep_score(void) { if (score > record[op][level]) { record[op][level] = score; newrecord = 1; } save_records(); }

/* ---------------------------------------------------------------- drawing */
static void mark(int which, SDL_Rect r)
{
    int x0 = SDL_max(0, r.x), y0 = SDL_max(0, r.y), x1 = SDL_min(W, r.x + r.w), y1 = SDL_min(H, r.y + r.h);
    if (x1 <= x0 || y1 <= y0) return;
    if (nd[which] >= MAXR) { nd[which] = 1; x0 = y0 = 0; x1 = W; y1 = H; dirty[which][0] = (SDL_Rect){0, 0, W, H}; return; }
    dirty[which][nd[which]++] = (SDL_Rect){x0, y0, x1 - x0, y1 - y0};
}
static void sprite(SDL_Surface *s, double cx, double cy)    /* below the header only */
{
    int x = (int)lround(cx) - s->w / 2, y = (int)lround(cy) - s->h / 2;
    put(s, scr, x, y);
    int y0 = SDL_max(TOP, y);
    mark(1, (SDL_Rect){x, y0, s->w, y + s->h - y0});
}
static void add(int kind, int arg, SDL_Rect r) { if (nitems < (int)SDL_arraysize(items)) items[nitems++] = (Item){r, kind, arg}; }
static void button(int id, int x, int y)
{
    put(btn[id][hover == nitems], scr, x - 8, y - 8);
    add(K_BTN, id, (SDL_Rect){x, y, btn[id][0]->w - 16, 44});
}
static SDL_Surface *words(TTF_Font *f, const char *s, SDL_Color c) { return TTF_RenderUTF8_Blended(f, s, c); }
static SDL_Surface *yellow(const char *s)       /* a yellow label with words */
{
    SDL_Surface *t = words(f24, s, DARK), *d;
    if (!t) return NULL;
    d = SDL_CreateRGBSurfaceWithFormat(0, t->w + 48, 46, 32, SDL_PIXELFORMAT_ARGB8888);
    if (d) {
        for (int y = 0; y < d->h; y++) for (int x = 0; x < d->w; x++) {       /* round ends with soft, see-through edges */
            double cx = SDL_max(22.5, SDL_min(d->w - 23.5, x)), a = 22.9 - hypot(x - cx, y - 22.5);
            ((Uint32 *)((Uint8 *)d->pixels + y * d->pitch))[x] = (Uint32)(255 * SDL_max(0, SDL_min(1, a))) << 24 | SUN;
        }
        put(t, d, 24, 23 - t->h / 2);
    }
    SDL_FreeSurface(t);
    return d;
}
static void announce(const char *s, double secs)
{
    if (banner) SDL_FreeSurface(banner);
    banner = yellow(s);
    banner_until = now + secs;
}

/* the still parts are drawn on bg; scr is set to it for a moment, so the kit's functions work */
static void still_header(void)
{
    char s[64];
    SDL_Rect r = {0, 0, W, TOP};
    SDL_BlitSurface(fondo, &r, scr, &(SDL_Rect){0, 0, 0, 0});
    nitems = 0;
    button(B_INDIETRO, 20, 10);
    button(B_PAUSA, 200, 10);
    snprintf(s, sizeof s, "Ondata %d", wave);
    text(f20, s, 330, 20, WHITE, 0, 0);
    int m = SDL_min(5, 1 + combo / 5);
    if (m > 1) { snprintf(s, sizeof s, "Serie ×%d", m); text(f20, s, 508, 20, (SDL_Color){255, 212, 92, 255}, 1, 0); }
    snprintf(s, sizeof s, "Punti %d", score);
    text(f24, s, 780, 17, WHITE, 2, 0);
    mark(0, r);
}
static int hidden;                              /* while the "?" is open the sum isn't shown: it must not give time to think */
static void still_bar(void)                     /* lives and sum */
{
    char s[80];
    SDL_Rect r = {0, BAR, W, 60};
    SDL_BlitSurface(fondo, &r, scr, &(SDL_Rect){r.x, r.y, 0, 0});
    put(lives_bar, scr, 20, BAR);
    text(f20, "Vite", 40, BAR + 18, WHITE, 0, 0);
    for (int i = 0; i < 3; i++) put(heart[i < lives], scr, 102 + i * 42, BAR + 15);
    text(f15, "Frecce e spazio,", 378, BAR + 11, LILAC, 1, 0);
    text(f15, "oppure il mouse", 378, BAR + 31, LILAC, 1, 0);
    if (state != WAIT) {
        put(sum_bar[state], scr, 520, BAR);
        sum_text(s, sizeof s, now_sum, state != FALLING);
        if (state == FALLING && !now_sum.hide) strcat(s, " = ?");
        if (hidden) snprintf(s, sizeof s, "?");
        TTF_Font *f = f34;
        int w = 0, h = 0;
        TTF_SizeUTF8(f, s, &w, &h);
        if (w > 236) { f = f24; TTF_SizeUTF8(f, s, &w, &h); }
        if (w > 236) { f = f20; TTF_SizeUTF8(f, s, &w, &h); }
        text(f, s, 650, BAR + 30 - h / 2, DARK, 1, 0);
    }
    mark(0, r);
}
static void on_bg(void (*f)(void)) { SDL_Surface *k = scr; scr = bg; f(); scr = k; }
static void hide_sum(void)
{
    if (mode != PLAY || !(scr = SDL_GetWindowSurface(win))) return;
    hidden = 1; on_bg(still_bar); hidden = 0;
    SDL_BlitSurface(bg, &(SDL_Rect){500, BAR, 300, 60}, scr, &(SDL_Rect){500, BAR, 0, 0});
    on_bg(still_bar);
}
static void still_all(void) { put(fondo, scr, 0, 0); still_header(); still_bar(); mark(0, (SDL_Rect){0, 0, W, H}); }

static SDL_Surface *narrow(SDL_Surface *s, int w)            /* the two ends of a wide button, closer together */
{
    SDL_Surface *d = s ? SDL_CreateRGBSurfaceWithFormat(0, w, s->h, 32, SDL_PIXELFORMAT_ARGB8888) : NULL;
    if (!d) return s;
    SDL_SetSurfaceBlendMode(s, SDL_BLENDMODE_NONE);
    SDL_BlitSurface(s, &(SDL_Rect){0, 0, w / 2, s->h}, d, NULL);
    SDL_BlitSurface(s, &(SDL_Rect){s->w - (w - w / 2), 0, w - w / 2, s->h}, d, &(SDL_Rect){w / 2, 0, 0, 0});
    SDL_FreeSurface(s);
    return d;
}
static void draw_menu(void)
{
    char s[80];
    put(bg_plain, scr, 0, 0);
    nitems = 0;
    button(B_HOME, 20, 10);
    text(f28, "Meteoriti", 204, 14, WHITE, 0, 0);
    text(f18, "Colpisci il meteorite con il risultato giusto!", W / 2, 72, WHITE, 1, 0);
    for (int i = 0; i < 5; i++) {
        int x = 28 + i * 152, y = 108;
        put(carta[i == op ? 2 : hover == nitems], scr, x, y);
        put(opic[i], scr, x + 26, y + 16);
        text(f20, ONAME[i], x + 68, y + 110, WHITE, 1, 0);
        add(K_OP, i, (SDL_Rect){x, y, 136, 150});
    }
    for (int i = 0; i < NLV; i++) {
        int x = 28 + i * 190, y = 282, on = i == level;
        put(livello[on ? 2 : hover == nitems], scr, x, y);
        text(f20, LNAME[i], x + 87, y + 7, on ? DARK : WHITE, 1, 0);
        text(f16, EXAMPLE[op][i], x + 87, y + 33, on ? DARK : LILAC, 1, 0);
        add(K_LEVEL, i, (SDL_Rect){x, y, 174, 60});
    }
    if (record[op][level]) snprintf(s, sizeof s, "Il tuo record: %d punti", record[op][level]);
    else snprintf(s, sizeof s, "Qui non hai ancora un record");
    text(f18, s, W / 2, 360, WHITE, 1, 0);
    button(B_GIOCA, 315, 406);
}
static void draw_pause(void)
{
    put(bg, scr, 0, 0);                         /* without the rocks: a pause is not for counting */
    nitems = 0;
    button(B_INDIETRO, 20, 10);
    add(K_BTN, B_CONTINUA, (SDL_Rect){200, 10, 112, 44});
    put(dialog, scr, 170, 100);
    text(f28, "Pausa", W / 2, 130, WHITE, 1, 0);
    text(f18, "I meteoriti ti aspettano.", W / 2, 180, WHITE, 1, 0);
    button(B_CAMBIA, 215, 250);
    button(B_CONTINUA, 415, 250);
}
static void draw_end(void)
{
    char s[80];
    put(fondo, scr, 0, 0);
    nitems = 0;
    button(B_INDIETRO, 20, 10);
    put(panel, scr, 80, 72);
    text(f28, newrecord ? "Nuovo record!" : "Fine della partita", W / 2, 88, newrecord ? (SDL_Color){255, 212, 92, 255} : WHITE, 1, 0);
    snprintf(s, sizeof s, "%d punti", score);
    text(f40, s, W / 2, 124, WHITE, 1, 0);
    snprintf(s, sizeof s, killed == 1 ? "%d meteorite distrutto" : "%d meteoriti distrutti", killed);
    text(f18, s, W / 2, 180, WHITE, 1, 0);
    text(f16, "Da ripassare:", W / 2, 218, LILAC, 1, 0);
    for (int i = 0; i < nmissed; i++) {
        int in = i < 3 ? SDL_min(3, nmissed) : nmissed - 3, x = W / 2 - in * 100 + i % 3 * 200 + 4, y = 246 + i / 3 * 48;
        SDL_Rect r = {x, y, 192, 40};
        box(scr, r, NIGHT);
        sum_text(s, sizeof s, missed[i], 1);
        text(f20, s, x + 96, y + 8, WHITE, 1, 186);
    }
    button(B_CAMBIA, 215, 378);
    button(B_ANCORA, 415, 378);
}
static void draw(void)                          /* the whole window */
{
    if (!(scr = SDL_GetWindowSurface(win))) return;
    if (mode == PLAY) { on_bg(still_all); return; }
    if (mode == MENU) draw_menu(); else if (mode == PAUSE) draw_pause(); else draw_end();
    SDL_UpdateWindowSurface(win);
}

/* one picture of the game: put back what was under the moving things, draw them again, show those parts */
static void frame(void)
{
    Uint32 t = SDL_GetTicks();
    if (!(scr = SDL_GetWindowSurface(win))) return;
    nd[1] = 0;
    for (int i = 0; i < nd[0]; i++) { SDL_Rect r = dirty[0][i], d = r; SDL_BlitSurface(bg, &r, scr, &d); }
    SDL_SetClipRect(scr, &(SDL_Rect){0, TOP, W, H - TOP});
    for (int i = 0; i < nme; i++) {
        sprite(flame[((int)(now * 8) + i) & 1], me[i].x - 2, me[i].y - 58);
        sprite(me[i].body, me[i].x, me[i].y);
    }
    for (int i = 0; i < nshots; i++) sprite(shot_pic, shots[i].x, shots[i].y);
    if (lives) sprite(ship_pic[(int)(now * 8) & 1], ship, NOSE + 52);
    for (int i = 0; i < nfx; i++) {
        Fx *f = &fx[i];
        double age = now - f->t;
        if (f->kind == FX_BOOM) sprite(boom[SDL_min(3, (int)(age / .09))], f->x, f->y);
        else if (f->kind == FX_PUFF) sprite(boom[3], f->x, f->y);
        else sprite(f->s, f->x, f->y - age * 30);
    }
    if (banner && now < banner_until) sprite(banner, W / 2, 100);
    SDL_SetClipRect(scr, NULL);
    static SDL_Rect all[2 * MAXR];
    memcpy(all, dirty[0], nd[0] * sizeof *all);
    memcpy(all + nd[0], dirty[1], nd[1] * sizeof *all);
    if (nd[0] + nd[1]) SDL_UpdateWindowSurfaceRects(win, all, nd[0] + nd[1]);
    memcpy(dirty[0], dirty[1], nd[1] * sizeof *all);
    nd[0] = nd[1];
    t = SDL_GetTicks() - t;
    f_n++; f_sum += t; if (t > f_max) f_max = t;
}

/* ---------------------------------------------------------------- the game */
static void effect(int kind, double x, double y, SDL_Surface *s)
{
    if (nfx == MAXFX) { if (s) SDL_FreeSurface(s); return; }
    fx[nfx++] = (Fx){kind, now, x, y, s};
}
static void drop(int i) { SDL_FreeSurface(me[i].body); memmove(me + i, me + i + 1, (--nme - i) * sizeof *me); }
static void clear_sky(void)
{
    while (nme) drop(0);
    while (nfx) if (fx[--nfx].s) SDL_FreeSurface(fx[nfx].s);
    nshots = 0;
    if (banner) SDL_FreeSurface(banner);
    banner = NULL;
}
static double slower(void)
{
    double k = 1;
    for (int i = 1; i < wave; i++) k *= .94;
    return SDL_max(.45, k);
}
static void begin_wave(void)
{
    char s[60];
    if (wave == 1) fatto_bene("meteoriti", level >= 2);
    if (wave) suono(SU_STAR);
    wave++;
    left = 8;
    int more = wave > 1 && lives < 3;
    lives += more;
    snprintf(s, sizeof s, more ? "Ondata %d: una vita in più!" : "Ondata %d", wave);
    announce(s, 1.6);
    state = WAIT; next_at = now + 1.6;
    on_bg(still_header); on_bg(still_bar);
}
static void begin(void)
{
    clear_sky();
    memset(review, 0, sizeof review);
    lives = 3;
    score = combo = wave = killed = newrecord = spawned = nmissed = nrecent = 0;
    now = 1; over_at = last_shot = 0; ship = W / 2; mouse_to = -1; mouse_shot = 0;
    f_n = f_sum = f_max = 0;
    mode = PLAY; hover = -1;
    begin_wave();
    draw();
}
/* a new sum, with one rock for each possible result */
static void next_sum(void)
{
    char t[40];
    int v[MAXM], n = level >= 2 ? 4 : 3, wide = 640 / (n - 1);
    choose_sum(&now_sum);
    recent[nrecent++ % 8] = now_sum;
    spawned++; left--;
    results(now_sum, v, n);
    for (int i = n - 1; i > 0; i--) { int k = rand() % (i + 1), x = v[i]; v[i] = v[k]; v[k] = x; }
    double low = 0;
    for (int i = 0; i < n; i++) {
        Meteor m = {v[i], 80 + i * wide + between(-15, 15), 62 + between(0, 50), (spawned + i) % 3, NULL};
        m.body = SDL_ConvertSurfaceFormat(rock[m.rock], SDL_PIXELFORMAT_ARGB8888, 0);
        snprintf(t, sizeof t, "%d", m.n);
        SDL_Surface *s = words(f34, t, WHITE);
        if (s && m.body) put(s, m.body, 55 - s->w / 2, 44 - s->h / 2);
        SDL_FreeSurface(s);
        if (!m.body) continue;
        me[nme++] = m;
        low = SDL_max(low, m.y);
    }
    fall_speed = (LAND - low) / (FALL[now_sum.op][level] * slower());
    state = FALLING;
    on_bg(still_bar);
    if (trace) { sum_text(t, sizeof t, now_sum, 1); printf("sum %s", t); for (int i = 0; i < nme; i++) printf(" @%d:%d", me[i].n, (int)me[i].x); printf("\n"); fflush(stdout); }
}
/* the sum goes to the Ripasso: a missed one comes back on other days (ripasso.h) */
static void remember(int right)
{
    static const char *OP[4] = {"+", "-", "x", ":"};
    char key[24], t[40], q[44], r[12];
    snprintf(key, sizeof key, "%d%s%d%s", now_sum.a, OP[now_sum.op], now_sum.b, now_sum.hide ? "?" : "");
    sum_text(t, sizeof t, now_sum, 0); snprintf(q, sizeof q, now_sum.hide ? "%s" : "%s = ?", t); snprintf(r, sizeof r, "%d", now_sum.ans);
    ripasso("meteoriti", key, right, R_NUMERO, NULL, q, r, NULL, NULL, NULL);
}
static void clear_rocks(void) { while (nme) { effect(FX_PUFF, me[0].x, SDL_max(TOP + 30, me[0].y), NULL); drop(0); } }
static void good(int i)
{
    char s[20];
    Meteor *m = &me[i];
    int pts = (10 + SDL_max(0, SDL_min(10, (int)(12 * (LAND - m->y) / (LAND - 62))))) * SDL_min(5, 1 + combo / 5);
    suono(SU_BOOM); remember(1);
    score += pts; combo++; killed++;
    snprintf(s, sizeof s, "+%d", pts);
    effect(FX_BOOM, m->x, SDL_max(TOP + 30, m->y), NULL);
    effect(FX_TEXT, m->x, SDL_max(TOP + 60, m->y), words(f28, s, WHITE));
    drop(i);
    clear_rocks();
    state = RIGHT; next_at = now + .8;
    if (trace) { printf("hit %d score %d\n", killed, score); fflush(stdout); }
    on_bg(still_header); on_bg(still_bar);
}
/* the wrong rock was shot, or the right one came down: the sum with its result stays on show for a while */
static void bad(int i, int came_down)
{
    int known = 0;
    effect(FX_BOOM, came_down ? ship : me[i].x, came_down ? NOSE + 30 : SDL_max(TOP + 30, me[i].y), NULL);
    drop(i);
    clear_rocks();
    suono(SU_BAD); remember(0);
    lives--; combo = 0;
    for (int k = 0; k < nmissed; k++) known |= same(missed[k], now_sum);
    if (!known && nmissed < 6) missed[nmissed++] = now_sum;
    for (int k = 0; k < 4; k++) if (!review[k].at) { review[k].s = now_sum; review[k].at = spawned + 2; break; }
    state = WRONG; next_at = now + 2.4;
    if (!lives) over_at = now + 2.4;
    if (trace) { printf("%s lives %d\n", came_down ? "land" : "wrong", lives); fflush(stdout); }
    on_bg(still_header); on_bg(still_bar);
}
static void shoot(void)
{
    if (state != FALLING || nshots == MAXS || now < last_shot + .25) return;
    shots[nshots++] = (Shot){ship, NOSE - 8};
    last_shot = now;
    suono(SU_SHOT);
}
static void finish(void)
{
    if (times) { printf("meteoriti: %u pictures, %.1f ms each, slowest %u ms\n", f_n, f_n ? (double)f_sum / f_n : 0, f_max); fflush(stdout); }
    keep_score(); ripasso_salva();
    suono(newrecord ? SU_WIN : SU_LOSE);
    clear_sky();
    mode = END; hover = -1; ended_at = SDL_GetTicks();
    draw();
}
static void steer(double dt)
{
    const Uint8 *k = SDL_GetKeyboardState(NULL);
    int d = (k[SDL_SCANCODE_RIGHT] || k[SDL_SCANCODE_D]) - (k[SDL_SCANCODE_LEFT] || k[SDL_SCANCODE_A]);
    if (d) { ship += d * SPEED * dt; mouse_to = -1; mouse_shot = 0; }
    else if (mouse_to >= 0) {
        double far = mouse_to - ship, most = 1500 * dt;
        ship += SDL_max(-most, SDL_min(most, far));
    }
    ship = SDL_max(SHIP_MIN, SDL_min(SHIP_MAX, ship));
    if (mouse_shot && fabs(SDL_max(SHIP_MIN, SDL_min(SHIP_MAX, mouse_to)) - ship) < 3) { mouse_shot = 0; shoot(); }
}
/* moves everything forward by dt seconds */
static void step(double dt)
{
    now += dt;
    for (int i = nfx - 1; i >= 0; i--) if (now - fx[i].t > (fx[i].kind == FX_PUFF ? .2 : fx[i].kind == FX_BOOM ? .36 : .8)) {
        if (fx[i].s) SDL_FreeSurface(fx[i].s);
        fx[i] = fx[--nfx];
    }
    if (over_at) { if (now > over_at) finish(); return; }
    steer(dt);
    for (int i = 0; i < nme; i++) me[i].y += fall_speed * dt;
    for (int i = nshots - 1; i >= 0; i--) {
        double from = shots[i].y;
        shots[i].y -= SHOT * dt;
        int hit = -1;                           /* the whole way of the shot in this step counts, also on a slow computer */
        for (int k = 0; k < nme; k++) if (fabs(me[k].x - shots[i].x) < 52 && shots[i].y < me[k].y + 36 && from > me[k].y - 40) hit = k;
        if (hit >= 0 || shots[i].y < TOP - 12) shots[i] = shots[--nshots];
        if (hit >= 0) { if (me[hit].n == now_sum.ans) good(hit); else bad(hit, 0); }
    }
    if (state == FALLING) for (int i = nme - 1; i >= 0; i--) if (me[i].y >= LAND) {
        if (me[i].n == now_sum.ans) { bad(i, 1); break; }
        effect(FX_PUFF, me[i].x, me[i].y, NULL); drop(i);
    }
    if (state != FALLING && !over_at && now >= next_at) { if (left) next_sum(); else begin_wave(); }
}

/* ---------------------------------------------------------------- input */
static int at(int x, int y)
{
    for (int i = nitems - 1; i >= 0; i--) if (SDL_PointInRect(&(SDL_Point){x, y}, &items[i].r)) return i;
    return -1;
}
static void leave(void) { if (mode == PLAY || mode == PAUSE) keep_score(); clear_sky(); }     /* the record counts even if you stop */
static int press_btn(int b)                     /* returns 0 to leave the app */
{
    switch (b) {
    case B_HOME: leave(); return 0;
    case B_PAUSA: mode = PAUSE; break;
    case B_CONTINUA: mode = PLAY; break;
    case B_CAMBIA: case B_INDIETRO: leave(); mode = MENU; break;
    case B_GIOCA: case B_ANCORA: begin(); return 1;
    }
    hover = -1;
    draw();
    return 1;
}
static int press(int i)
{
    if (i < 0) return 1;
    if (items[i].kind == K_OP) op = items[i].arg;
    else if (items[i].kind == K_LEVEL) level = items[i].arg;
    else return press_btn(items[i].arg);
    draw();
    return 1;
}
static int key(SDL_KeyboardEvent *k)
{
    SDL_Keycode s = k->keysym.sym;
    if (kit_key(k)) return 1;
    int enter = s == SDLK_RETURN || s == SDLK_KP_ENTER;
    if (mode == PLAY) {
        if (k->repeat) return 1;
        if (s == SDLK_ESCAPE || s == SDLK_p) return press_btn(B_PAUSA);
        if (s == SDLK_SPACE || s == SDLK_UP) shoot();
        return 1;
    }
    if (k->repeat) return 1;
    if (mode == PAUSE) return enter || s == SDLK_ESCAPE || s == SDLK_p || s == SDLK_SPACE ? press_btn(B_CONTINUA) : 1;
    if (mode == END) {                          /* a key meant for the last rock must not start a new game */
        if (!SDL_TICKS_PASSED(SDL_GetTicks(), ended_at + 800)) return 1;
        return enter ? press_btn(B_ANCORA) : s == SDLK_ESCAPE ? press_btn(B_CAMBIA) : 1;
    }
    if (s == SDLK_ESCAPE) return press_btn(B_HOME);
    if (enter) return press_btn(B_GIOCA);
    if (s == SDLK_RIGHT) op = (op + 1) % 5;
    else if (s == SDLK_LEFT) op = (op + 4) % 5;
    else if (s == SDLK_UP) level = (level + NLV - 1) % NLV;
    else if (s == SDLK_DOWN) level = (level + 1) % NLV;
    else return 1;
    draw();
    return 1;
}

/* ---------------------------------------------------------------- the "?" */
/* the pointer cards */
static int my_cards(int x, int y)
{
    int i = at(x, y);
    if (i < 0) return 0;
    SDL_Rect r = items[i].r;
    switch (items[i].kind) {
    case K_BTN:
        switch (items[i].arg) {
        case B_HOME: return card_barra(r, "Esci", NULL);
        case B_INDIETRO: return card_barra(r, "Indietro", NULL);
        case B_PAUSA: aiuto_card(r, NULL, "Pausa", "Ferma il gioco per un momento", "P"); return 1;
        }
        break;
    }
    return 0;
}
static void help_tips(void)
{
    if (mode == MENU) {
        aiuto_example("esempio_meteoriti", "Sei il pilota di un’astronave. Colpisci il meteorite con il risultato giusto.");
        aiuto_item(K_OP, -1, "Scegli quali conti allenare:\n@meteoriti_op_piu Più|addizioni\n@meteoriti_op_meno Meno|sottrazioni\n@meteoriti_op_per Per|moltiplicazioni\n@meteoriti_op_diviso Diviso|divisioni\n@meteoriti_op_misto Misto|un po’ di tutto");
        aiuto_item(K_LEVEL, -1, "Scegli il livello:\nFacile|numeri piccoli, meteoriti lenti\nMedio|numeri più grandi\nDifficile|ancora più grandi e veloci\nEsperto|trovi il numero che manca");
        aiuto_item(K_BTN, B_GIOCA, "Pronto? Si parte!");
        aiuto_key("Clic", "sceglie");
        aiuto_key("Destra, sinistra", "cambiano i conti");
        aiuto_key("Su, giù", "cambiano livello");
        aiuto_key("Invio", "comincia");
        aiuto_key("Esc", "chiude Meteoriti");
    } else if (mode == PLAY) {
        aiuto_first("volo");
        aiuto_area(520, BAR, 260, 60, "Prima leggi il conto qui.");
        aiuto_say("Poi:\n@meteoriti_nave0 Vai sotto|al meteorite con il risultato, con le frecce o con il mouse\n@meteoriti_sparo Spara|con la barra spaziatrice o con un clic");
        aiuto_area(20, BAR, 230, 60, "Perdi un cuore se colpisci quello sbagliato, o se quello giusto arriva a terra.");
        aiuto_area(320, 10, 470, 44, "Tante risposte giuste di fila fanno crescere la serie: ogni colpo vale di più.");
        aiuto_key("Frecce", "muovono l’astronave");
        aiuto_key("Mouse", "muove l’astronave");
        aiuto_key("Spazio", "spara");
        aiuto_key("Clic", "spara");
        aiuto_key("P", "pausa");
        aiuto_key("Esc", "pausa");
    } else if (mode == PAUSE) { aiuto_say("La partita è ferma. Continua quando vuoi, oppure cambia gioco."); aiuto_key("Invio", "continua"); aiuto_key("Esc", "continua"); }
    else { aiuto_say("Qui vedi i punti e i conti da ripassare. Ogni ondata è un po’ più veloce della precedente."); aiuto_key("Invio", "gioca ancora"); aiuto_key("Esc", "cambia gioco"); }
}

int main(void)
{
    char s[60];
    kit_start("Meteoriti");
    aiuto_tell = help_tips; aiuto_cards = my_cards; aiuto_before = hide_sum;
    srand((unsigned)time(NULL) ^ (unsigned)getpid() << 8);
    trace = getenv("EEE_TRACE") != NULL; times = getenv("EEE_TIMES") != NULL;
    f40 = font("Rubik-Bold", 40); f34 = font("Rubik-Bold", 34); f24 = font("Rubik-Bold", 24);
    for (int i = 0; i < NBTN; i++) { btn[i][0] = pic(BTN[i]); snprintf(s, sizeof s, "%s_f", BTN[i]); btn[i][1] = pic(s); }
    for (int i = 0; i < 5; i++) { snprintf(s, sizeof s, "meteoriti_op_%s", OPIC[i]); opic[i] = pic(s); }
    static const char *ST[3] = {"", "_h", "_on"};
    for (int i = 0; i < 3; i++) {
        snprintf(s, sizeof s, "meteoriti_carta%s", ST[i]); carta[i] = pic(s);
        snprintf(s, sizeof s, "meteoriti_livello%s", ST[i]); livello[i] = narrow(pic(s), 174);
        snprintf(s, sizeof s, "meteoriti_roccia%d", i); rock[i] = pic(s);
    }
    for (int i = 0; i < 4; i++) { snprintf(s, sizeof s, "meteoriti_scoppio%d", i); boom[i] = pic(s); }
    for (int i = 0; i < 2; i++) { snprintf(s, sizeof s, "meteoriti_fiamma%d", i); flame[i] = pic(s); snprintf(s, sizeof s, "meteoriti_nave%d", i); ship_pic[i] = pic(s); snprintf(s, sizeof s, "meteoriti_cuore%d", i); heart[i] = pic(s); }
    sum_bar[FALLING] = pic("meteoriti_conto"); sum_bar[RIGHT] = pic("meteoriti_conto_si"); sum_bar[WRONG] = pic("meteoriti_conto_no");
    shot_pic = pic("meteoriti_sparo"); lives_bar = pic("meteoriti_vite");
    panel = pic("meteoriti_pannello"); dialog = pic("dialog"); bg_plain = pic("bg_plain");
    SDL_Surface *f = pic("meteoriti_cielo");
    fondo = SDL_ConvertSurface(f, scr->format, 0); bg = SDL_ConvertSurface(f, scr->format, 0);
    SDL_FreeSurface(f);
    if (!fondo || !bg) { fprintf(stderr, "no memory\n"); return 1; }
    SDL_SetSurfaceBlendMode(fondo, SDL_BLENDMODE_NONE); SDL_SetSurfaceBlendMode(bg, SDL_BLENDMODE_NONE);
    load_records();
    printf("meteoriti ready after %u ms\n", SDL_GetTicks()); fflush(stdout);
    draw();
    Uint32 last = SDL_GetTicks();
    for (;;) {
        SDL_Event ev;
        int again = 0, wait = 400;
        if (mode == PLAY) wait = SDL_max(1, 33 - (int)(SDL_GetTicks() - last));
        if (SDL_WaitEventTimeout(&ev, wait)) do switch (ev.type) {
            case SDL_QUIT: leave(); return 0;
            case SDL_WINDOWEVENT:
                if (ev.window.event == SDL_WINDOWEVENT_FOCUS_LOST && mode == PLAY && !over_at) { mode = PAUSE; hover = -1; }
                again = 1;
                break;
            case SDL_KEYDOWN: if (!key(&ev.key)) return 0; break;
            case SDL_MOUSEMOTION: { int h = at(ev.motion.x, ev.motion.y); if (h != hover) { hover = h; if (mode == PLAY) on_bg(still_header); else again = 1; } if (mode == PLAY && ev.motion.y > TOP) mouse_to = ev.motion.x; break; }
            case SDL_MOUSEBUTTONDOWN:
                if (ev.button.button != SDL_BUTTON_LEFT) break;
                if (mode == PLAY && ev.button.y > TOP) { mouse_to = ev.button.x; mouse_shot = 1; break; }
                if (!press(at(ev.button.x, ev.button.y))) return 0;
                { int h = at(ev.button.x, ev.button.y); if (h != hover) { hover = h; again = 1; } }
                break;
        } while (SDL_PollEvent(&ev));
        if (again) draw();
        Uint32 t = SDL_GetTicks();
        if (mode != PLAY) last = t;
        else if (t - last >= 30) {              /* about 30 pictures a second; if the computer is slower the rocks wait for it */
            double dt = SDL_min(100, t - last) / 1000.0;
            last = t;
            step(dt);
            if (mode == PLAY) frame();
        }
    }
}
