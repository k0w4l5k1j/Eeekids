/* Tabelline: a car race driven by the times tables. Every right result gives speed, a quick one gives more of it in the same time.
   The road is drawn line by line from ready-made strips, so a slow computer only copies memory. */
#include "kit.h"
#include "suoni.h"
#include "premi.h"
#include "comune.h"

#define TOP 62                                  /* the header is above */
#define HOR 190                                 /* the horizon */
#define BAR 414                                 /* the number keys are below */
#define ROWS (BAR - HOR)
#define NEAR 12.0                               /* distance of the lowest line of the road from the eye */
#define ME 12.9                                 /* and of the player's car */
#define ROADW 370.0                             /* half the road, in pixels, on the lowest line */
#define BEND 250                                /* how far the horizon moves in the tightest bend */
#define STRIPW (W + 2 * BEND)
#define STRIPE 22.0
#define FAR 620.0
#ifndef LEN
#define LEN 6000.0                              /* length of a race; at 75 a second it lasts 80 seconds */
#endif
#define NSIZE 19
#define NTAB 10                                 /* 2..10, and all together */
#define NCAR 5
#define ALL 9

enum { B_ESCI, B_INDIETRO, B_PAUSA, B_CONTINUA, B_VIA, B_TAVOLA, B_ANCORA, B_CAMBIA, NBTN };
enum { MENU, TAVOLA, RACE, PAUSE, END };
enum { K_BTN, K_TAB, K_LEVEL, K_CAR, K_DIGIT, K_BACK };
enum { ASK, RIGHT, WRONG };

typedef struct { SDL_Rect r; int kind, arg; } Item;
typedef struct { int a, b, hide; } Sum;         /* hide: 0 the result is asked, 1 the second number */
typedef struct { double pos, v, want, phase; int car, lane, done; } Rival;

static const char *BTN[NBTN] = {"b_esci", "b_indietro", "meteoriti_b_pausa", "meteoriti_b_continua", "tabelline_b_via", "tabelline_b_tavola", "tabelline_b_ancora", "tabelline_b_cambia"};
#define NLV 4                                   /* Esperto: up to twenty times, as in 7 × 14 */
static const char *LNAME[NLV] = {"Facile", "Medio", "Difficile", "Esperto"};
static const char *LHELP[4] = {"per imparare", "per chi le sa già", "anche 7 × ? = 56", "fino a 7 × 20"};
static const double PACE[NLV][3] = {{9.5, 8, 6.6}, {6.6, 5.4, 4.4}, {4.8, 3.9, 3.1}, {11, 8.5, 6.5}};    /* a rival goes like someone who answers every ... seconds */
static const int PRICE[NCAR] = {0, 1, 3, 6, 10};         /* gold cups that open each car */
static const double LANE[4] = {-.72, -.24, .24, .72};
static const char *PLACE[4] = {"Hai vinto!", "Secondo posto!", "Terzo posto!", "Quarto posto"};
static const Uint32 SCOL[4] = {0x7a4c9e, 0xb9382f, 0xb5560f, 0x25813a};    /* new, to practise, nearly, known */

/* colours of the three landscapes: grass 1 and 2, road 1 and 2, kerb 1 and 2, lines, and the distance */
static const Uint32 LAND[3][8] = {
    {0x63c266, 0x4fa553, 0x6b6f80, 0x646878, 0xf4f4f8, 0xe23c36, 0xffffff, 0x62bd7f},
    {0xeaa564, 0xd58846, 0x7a6470, 0x725c68, 0xfff1d6, 0xc0496a, 0xffffff, 0xe58a4c},
    {0x2a3878, 0x1c2658, 0x474c70, 0x414667, 0x6fd3ff, 0x8b5cf0, 0xffe9a0, 0x262e74}};

static SDL_Surface *btn[NBTN][2], *carta[3], *livello[3], *cbox[3], *cup[4], *bigcup[4], *car_pic[NCAR], *car_no, *car_me, *flame[2], *smoke, *panel, *dialog, *bg_plain;
static SDL_Surface *rival_pic[3][NSIZE], *side[2][NSIZE], *flag[NSIZE], *pano, *strip[2];
static SDL_Surface *card, *pill_turbo, *pill_speed;
static TTF_Font *f72, *f40, *f34, *f24;
static Item items[32];
static int nitems, hover = -1, mode, land = -1;
static int tab, level, car, best[NTAB][NLV], besttime[NTAB][NLV], know[11][11];    /* tab: 0 is the table of 2 */

static double pos, speed, energy, now, asked_at, next_at, turbo_until, away, race_time;    /* seconds and metres of the race */
static Rival rv[3];
static Sum sum, missed[6];
static int state, typed, ntyped, combo, right_n, wrong_n, nmissed, place, newtime, newcup, newcar;
static struct { Sum s; int at; } review[4];
static int asked, last_a[3];
static int shown_place, shown_speed, shown_left;
static double shown_at;
static Uint32 ended_at, f_n, f_sum, f_max;
static int trace, times;

static int golds(void) { int n = 0; for (int i = 0; i < NTAB; i++) for (int l = 0; l < NLV; l++) n += best[i][l] == 1; return n; }
static int open_car(int c) { return golds() >= PRICE[c]; }
static int *known(int a, int b) { static int none; if (SDL_max(a, b) > 10) { none = 0; return &none; } return &know[SDL_min(a, b)][SDL_max(a, b)]; }
static int answer(Sum s) { return s.hide ? s.b : s.a * s.b; }
static int digits(int n) { return n > 99 ? 3 : n > 9 ? 2 : 1; }

/* ---------------------------------------------------------------- what is kept: one small file, swapped at the end */
static void keep_path(char *p, size_t n, const char *x) { const char *h = getenv("HOME"); snprintf(p, n, "%s/.tabelline%s", h ? h : "/tmp", x); }
static void load_all(void)
{
    char p[600];
    int v[3 + 60 + 81 + 1 + 20] = {0}, n = 0, bad = 0;
    keep_path(p, sizeof p, "");
    FILE *f = fopen(p, "r");
    if (!f) return;
    while (n < (int)SDL_arraysize(v) && fscanf(f, "%d", &v[n]) == 1) n++;
    fclose(f);
    if (n < 144) return;
    if (n < (int)SDL_arraysize(v)) memset(v + 144, 0, 21 * sizeof *v);      /* written before there was Esperto */
    bad = v[0] < 0 || v[0] >= NTAB || v[1] < 0 || v[1] > 2 || v[2] < 0 || v[2] >= NCAR;
    for (int i = 0; i < 30; i++) bad |= v[3 + i] < 0 || v[3 + i] > 3 || v[33 + i] < 0 || v[33 + i] > 6000;
    for (int i = 0; i < 81; i++) bad |= v[63 + i] < 0 || v[63 + i] > 3;
    for (int i = 0; i < 10; i++) bad |= v[145 + i] < 0 || v[145 + i] > 3 || v[155 + i] < 0 || v[155 + i] > 6000;
    if (bad) return;
    tab = v[0]; level = v[144] == 3 ? 3 : v[1]; car = v[2];
    for (int i = 0; i < 10; i++) { best[i][3] = v[145 + i]; besttime[i][3] = v[155 + i]; }
    for (int i = 0; i < 30; i++) { best[i / 3][i % 3] = v[3 + i]; besttime[i / 3][i % 3] = v[33 + i]; }
    for (int i = 0; i < 81; i++) know[2 + i / 9][2 + i % 9] = v[63 + i];
    if (!open_car(car)) car = 0;
}
static void save_all(void)
{
    char p[600], t[600];
    keep_path(p, sizeof p, ""); keep_path(t, sizeof t, ".tmp");
    FILE *f = fopen(t, "w");
    if (!f) { fprintf(stderr, "results not saved\n"); return; }
    fprintf(f, "%d %d %d\n", tab, SDL_min(level, 2), car);
    for (int i = 0; i < 30; i++) fprintf(f, "%d ", best[i / 3][i % 3]);
    for (int i = 0; i < 30; i++) fprintf(f, "%d ", besttime[i / 3][i % 3]);
    for (int i = 0; i < 81; i++) fprintf(f, "%d ", know[2 + i / 9][2 + i % 9]);
    fprintf(f, "\n%d ", level);                /* the fourth level comes after what earlier versions read */
    for (int i = 0; i < 10; i++) fprintf(f, "%d ", best[i][3]);
    for (int i = 0; i < 10; i++) fprintf(f, "%d ", besttime[i][3]);
    fprintf(f, "\n");
    int ok = !fflush(f) && !fsync(fileno(f));
    ok = !fclose(f) && ok;
    if (!ok || rename(t, p)) { fprintf(stderr, "results not saved\n"); unlink(t); }
}

/* ---------------------------------------------------------------- questions */
static int same(Sum a, Sum b) { return SDL_min(a.a, a.b) == SDL_min(b.a, b.b) && SDL_max(a.a, a.b) == SDL_max(b.a, b.b); }
static int recent(Sum s) { int k = SDL_min(s.a, s.b) * 32 + SDL_max(s.a, s.b); return last_a[0] == k || last_a[1] == k || last_a[2] == k; }
static void sum_text(char *t, size_t n, Sum s, const char *shown)      /* shown: what stands in place of the hidden number */
{
    if (s.hide) snprintf(t, n, "%d × %s = %d", s.a, shown, s.a * s.b); else snprintf(t, n, "%d × %d = %s", s.a, s.b, shown);
}
/* the results that are not known yet come more often; a missed one comes back after two others */
static void next_sum(void)
{
    static const int WEIGHT[4] = {5, 9, 4, 1};
    int found = 0, total = 0;
    char t[40];
    for (int i = 0; i < 4 && !found; i++) if (review[i].at && review[i].at <= asked && !recent(review[i].s)) { sum = review[i].s; review[i].at = 0; found = 1; }
    if (!found && level == 3) do sum = (Sum){tab == ALL ? 2 + rand() % 8 : tab + 2, 11 + rand() % 10, 0}; while (recent(sum));
    else if (!found) for (int a = 2; a <= 10; a++) for (int b = tab == ALL ? a : 2; b <= 10; b++) {
        Sum s = {a, b, 0};
        if ((tab != ALL && a != tab + 2) || recent(s)) continue;
        int w = WEIGHT[*known(a, b)];
        total += w;
        if (rand() % total < w) sum = s;        /* each one stays with its share of the total */
    }
    if (rand() % 2) { int t2 = sum.a; sum.a = sum.b; sum.b = t2; }
    sum.hide = level == 2 && rand() % 3 == 0;
    last_a[asked++ % 3] = SDL_min(sum.a, sum.b) * 32 + SDL_max(sum.a, sum.b);
    if (trace) { printf("sum %d\n", sum.hide ? sum.b : sum.a * sum.b); fflush(stdout); }
    typed = ntyped = 0;
    asked_at = now;
    state = ASK;
    if (trace) { sum_text(t, sizeof t, sum, "?"); printf("ask %s answer %d\n", t, answer(sum)); fflush(stdout); }
}

/* ---------------------------------------------------------------- small pictures */
static SDL_Surface *blank(int w, int h) { return SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888); }
static Uint32 *line(SDL_Surface *s, int y) { return (Uint32 *)((Uint8 *)s->pixels + y * s->pitch); }
static SDL_Surface *pill(int w, int h, Uint32 c)            /* round ends with soft, see-through edges */
{
    SDL_Surface *d = blank(w, h);
    double r = h / 2.0 - .5;
    for (int y = 0; d && y < h; y++) for (int x = 0; x < w; x++) {
        double cx = SDL_max(r, SDL_min(w - 1 - r, x)), a = r + .4 - hypot(x - cx, y - r);
        line(d, y)[x] = (Uint32)(255 * SDL_max(0, SDL_min(1, a))) << 24 | c;
    }
    return d;
}
static void write_on(SDL_Surface *d, TTF_Font *f, const char *s, int cx, SDL_Color c)
{
    SDL_Surface *t = TTF_RenderUTF8_Blended(f, s, c);
    if (t && d) put(t, d, cx - t->w / 2, d->h / 2 - t->h / 2);
    SDL_FreeSurface(t);
}
static void renew(SDL_Surface **s, SDL_Surface *with) { SDL_FreeSurface(*s); *s = with; }
static void make_card(void)
{
    char t[40], in[8] = "?";
    if (state != ASK) snprintf(in, sizeof in, "%d", answer(sum)); else if (ntyped) snprintf(in, sizeof in, "%d", typed);
    if (state == ASK && ntyped && ntyped < digits(answer(sum))) strcat(in, "_");
    sum_text(t, sizeof t, sum, in);
    renew(&card, pill(300, 62, state == RIGHT ? SUN : state == WRONG ? 0xff9aa6 : 0xffffff));
    write_on(card, f40, t, 150, DARK);
}
static void make_turbo(void)
{
    int on = now < turbo_until, n = on ? 5 : combo % 5;
    renew(&pill_turbo, pill(166, 36, on ? SUN : NIGHT));
    write_on(pill_turbo, f16, "Turbo", 40, on ? DARK : WHITE);
    for (int i = 0; i < 5; i++) disc(pill_turbo, 78 + i * 17, 17.5, 6, i < n ? (on ? 0xe23c36 : SUN) : 0x7d4fa3);
}
static void make_speed(void)
{
    char t[24];
    snprintf(t, sizeof t, "%d km/h", shown_speed);
    renew(&pill_speed, pill(112, 36, NIGHT));
    write_on(pill_speed, f16, t, 56, WHITE);
}

/* ---------------------------------------------------------------- the landscape: strips for each line of the road, and things in many sizes */
static double size_of(int i) { return pow(.82, i) * 1.25; }
static int size_for(double k) { int i = (int)lround(log(k / 1.25) / log(.82)); return SDL_max(0, i); }
static void sizes(SDL_Surface *s, SDL_Surface **out)
{
    for (int i = 0; i < NSIZE; i++) {
        SDL_FreeSurface(out[i]);
        out[i] = smaller(s, SDL_max(1, (int)(s->w * SDL_min(1, size_of(i)))), s->h);
    }
}
static Uint32 blend(Uint32 a, Uint32 b, double t) { return mix(a, b, (unsigned)(255 * SDL_max(0, SDL_min(1, t)))) & 0xffffff; }
static void one_strip(int v)
{
    const Uint32 *c = LAND[land];
    for (int y = 0; y < ROWS; y++) {
        double k = (y + .5) / ROWS, half = ROADW * k, mist = SDL_max(0, 1 - k / .12), same_ = SDL_max(0, 1 - k / .07);
        Uint32 col[2][4], out[4], *o = line(strip[v], y);
        for (int i = 0; i < 2; i++) { col[i][0] = c[i]; col[i][1] = c[4 + i]; col[i][2] = c[2 + i]; col[i][3] = i ? c[3] : c[6]; }
        for (int i = 0; i < 4; i++) out[i] = blend(blend(col[v][i], blend(col[0][i], col[1][i], .5), same_), c[7], mist * .85);    /* far away the stripes would only flicker */
        double kerb = half * .09, edge = half * .025, mid = SDL_max(.5, half * .014);
        for (int x = 0; x < STRIPW; x++) {
            double d = fabs(x + .5 - STRIPW / 2.0), l;
            Uint32 p = blend(out[2], out[0], 0);
            l = fabs(fabs(x + .5 - STRIPW / 2.0) - half * .48);
            p = blend(p, out[3], SDL_min(mid + .5 - SDL_min(l, d), 1) * (v ? 0 : .8));      /* the three broken lines */
            p = blend(p, c[6], SDL_min(edge / 2 + .5 - fabs(d - half * .955), 1) * (1 - mist) * .8);
            p = blend(p, out[1], d - half + .5);
            p = blend(p, out[0], d - half - kerb + .5);
            o[x] = rgb(strip[v], p);
        }
    }
}
static void load_land(int n)
{
    char s[60];
    if (n == land) return;
    land = n;
    one_strip(0); one_strip(1);
    snprintf(s, sizeof s, "tabelline_fondo%d", n);
    SDL_Surface *p = pic(s);
    renew(&pano, SDL_ConvertSurface(p, scr->format, 0));
    SDL_SetSurfaceBlendMode(pano, SDL_BLENDMODE_NONE);
    SDL_FreeSurface(p);
    for (int i = 0; i < 2; i++) { snprintf(s, sizeof s, "tabelline_lato%d_%d", n, i); p = pic(s); sizes(p, side[i]); SDL_FreeSurface(p); }
}

/* ---------------------------------------------------------------- the race on the screen */
static double bend_at(double p) { return SDL_min(1, p / 400) * (.62 * sin(p / 390) + .38 * sin(p / 171 + 1)); }
static double shift(double k, double bend) { double q = 1 - SDL_min(1, k); return bend * BEND * q * q * q; }
static void stand(SDL_Surface **s, double z, double x, double bend)      /* a thing with its foot on the road, z from the eye, x in half roads */
{
    double k = NEAR / z;
    if (k > 1.6 || z > FAR) return;
    SDL_Surface *p = s[SDL_min(NSIZE - 1, size_for(k))];
    int cx = (int)lround(W / 2 + shift(k, bend) + x * ROADW * k), foot = (int)lround(HOR + ROWS * k);
    if (cx + p->w / 2 < 0 || cx - p->w / 2 > W) return;
    put(p, scr, cx - p->w / 2, foot - p->h + (int)(p->h * .03));
}
static unsigned hash(int i) { unsigned h = (unsigned)i * 2654435761u; return h ^ h >> 13; }
static void draw_road(void)
{
    double bend = bend_at(pos);
    int from = (int)away % 1600;
    if (from < 0) from += 1600;
    SDL_BlitSurface(pano, &(SDL_Rect){from, 0, W, HOR - TOP}, scr, &(SDL_Rect){0, TOP, 0, 0});
    if (from > 800) SDL_BlitSurface(pano, &(SDL_Rect){0, 0, W, HOR - TOP}, scr, &(SDL_Rect){1600 - from, TOP, 0, 0});
    Uint32 dark = rgb(scr, 0x1d1230), white = rgb(scr, 0xffffff);
    for (int y = 0; y < ROWS; y++) {
        double k = (y + .5) / ROWS, at = pos - ME + NEAR / k, half = ROADW * k;
        int off = (int)lround(shift(k, bend));
        Uint32 *o = line(scr, HOR + y);
        memcpy(o, line(strip[(int)floor(at / STRIPE) & 1], y) + BEND - off, W * 4);
        for (int g = 0; g < 2; g++) {           /* start and finish */
            double in = at - g * LEN;
            if (in < 0 || in > 9) continue;
            for (int x = SDL_max(0, (int)(W / 2 + off - half)); x < SDL_min(W, (int)(W / 2 + off + half)); x++)
                o[x] = ((int)((x - W / 2 - off + half) / (half / 10)) + (int)(in / 3)) & 1 ? dark : white;
        }
    }
    /* far things first; the rivals are put between them */
    int order[3] = {0, 1, 2}, r = 0;
    for (int i = 0; i < 2; i++) for (int j = 0; j < 2 - i; j++) if (rv[order[j]].pos < rv[order[j + 1]].pos) { int t = order[j]; order[j] = order[j + 1]; order[j + 1] = t; }
    double eye = pos - ME;
    for (int i = (int)((eye + FAR) / 46); i >= (int)(eye / 46); i--) {
        double z = i * 46 - eye;
        while (r < 3 && rv[order[r]].pos - eye > z) { Rival *q = &rv[order[r]]; if (q->pos - eye > 6) stand(rival_pic[order[r]], q->pos - eye, LANE[q->lane], bend); r++; }
        if (z < 6) continue;
        for (int g = 0; g < 2; g++) if (fabs(i * 46 - g * LEN) < 23) { stand(flag, z, -1.22, bend); stand(flag, z, 1.22, bend); }
        unsigned h = hash(i);
        stand(side[h >> 5 & 1], z, (i & 1 ? 1 : -1) * (1.5 + (h >> 8 & 15) / 14.0), bend);
    }
    while (r < 3) { Rival *q = &rv[order[r]]; if (q->pos - eye > 6) stand(rival_pic[order[r]], q->pos - eye, LANE[q->lane], bend); r++; }
}
static int my_place(void) { int n = 0; for (int i = 0; i < 3; i++) n += rv[i].pos > pos; return n; }
static int hidden;                              /* while the "?" is open the sum isn't shown: it must not give time to think */
static void draw_view(void)
{
    char s[12];
    SDL_SetClipRect(scr, &(SDL_Rect){0, TOP, W, BAR - TOP});
    draw_road();
    int foot = HOR + (int)(ROWS * NEAR / ME), x = (int)(W / 2 + LANE[2] * ROADW * NEAR / ME - bend_at(pos) * 16), y = foot - 100;
    if (speed > 15) y += (int)(now * 14) & 1;
    if (state == WRONG && next_at - now > 1) { x += (int)(sin(now * 26) * 5); put(smoke, scr, x - 75, foot - 52); }
    if (now < turbo_until) put(flame[(int)(now * 12) & 1], scr, x - 35, y + 82);
    put(car_me, scr, x - 85, y);
    if (now < 0) {
        snprintf(s, sizeof s, "%d", (int)ceil(-now));
        disc(scr, W / 2, 142, 58, SUN);
        text(f72, s, W / 2, 98, DARK, 1, 0);
    } else if (card && !hidden) put(card, scr, 250, 72);
    if (now >= 0 && now < .9 && asked < 2) text(f40, "Via!", W / 2, 146, WHITE, 1, 0);
    else if (now >= 0 && asked < 3 && !golds() && !hidden) {      /* the first race: what to do */
        disc(scr, 262, 160, 18, NIGHT); disc(scr, W - 262, 160, 18, NIGHT); box(scr, (SDL_Rect){262, 142, W - 524, 36}, NIGHT);
        text(f16, "Scrivi il risultato con i numeri", W / 2, 150, WHITE, 1, 0);
    }
    if (pill_turbo) put(pill_turbo, scr, 20, 72);
    if (pill_speed) put(pill_speed, scr, 668, 72);
    SDL_SetClipRect(scr, NULL);
}
static void add(int kind, int arg, SDL_Rect r) { if (nitems < (int)SDL_arraysize(items)) items[nitems++] = (Item){r, kind, arg}; }
static void button(int id, int x, int y)
{
    put(btn[id][hover == nitems], scr, x - 8, y - 8);
    add(K_BTN, id, (SDL_Rect){x, y, btn[id][0]->w - 16, 44});
}
static void draw_header(void)
{
    char s[60];
    static const char *ORD[4] = {"1°", "2°", "3°", "4°"};
    static const Uint32 DOT[NCAR] = {0xe23c36, 0x2f7df4, 0x27a345, 0x8b5cf0, 0xffc22e};
    box(scr, (SDL_Rect){0, 0, W, TOP}, NIGHT);
    nitems = 0;
    button(B_INDIETRO, 20, 10);
    button(B_PAUSA, 200, 10);
    box(scr, (SDL_Rect){330, 28, 310, 8}, MAUVE);
    for (int i = 0; i < 6; i++) box(scr, (SDL_Rect){640 + i % 2 * 6, 20 + i / 2 * 8, 6, 8}, 0xffffff);
    for (int i = 0; i < 6; i++) box(scr, (SDL_Rect){646 - i % 2 * 6, 20 + i / 2 * 8, 6, 8}, i / 2 % 2 ? 0xffffff : 0x1d1230);
    for (int i = 0; i < 3; i++) disc(scr, 330 + 310 * SDL_min(1, rv[i].pos / LEN), 31.5, 7, DOT[rv[i].car]);
    double x = 330 + 310 * SDL_min(1, pos / LEN);
    disc(scr, x, 31.5, 12, 0xffffff); disc(scr, x, 31.5, 9, DOT[car]);
    snprintf(s, sizeof s, "%s posto", ORD[my_place()]);
    text(f24, s, 780, 16, my_place() ? WHITE : (SDL_Color){255, 212, 92, 255}, 2, 0);
}
static void draw_keys(void)
{
    char s[4];
    box(scr, (SDL_Rect){0, BAR, W, H - BAR}, NIGHT);
    for (int i = 0; i < 11; i++) {
        int x = 20 + i * 64, w = i == 10 ? 120 : 56, on = hover == nitems;
        SDL_Rect r = {x, BAR + 8, w, 50};
        Uint32 c = on ? SUN : PLUM;
        box(scr, (SDL_Rect){r.x + 12, r.y, r.w - 24, r.h}, c); box(scr, (SDL_Rect){r.x, r.y + 12, r.w, r.h - 24}, c);
        for (int q = 0; q < 4; q++) disc(scr, q & 1 ? r.x + r.w - 13 : r.x + 12, q & 2 ? r.y + r.h - 13 : r.y + 12, 12, c);
        snprintf(s, sizeof s, "%d", (i + 1) % 10);
        text(i == 10 ? f18 : f28, i == 10 ? "Cancella" : s, r.x + w / 2, r.y + (i == 10 ? 13 : 7), on ? DARK : WHITE, 1, 0);
        add(i == 10 ? K_BACK : K_DIGIT, (i + 1) % 10, r);
    }
}

/* ---------------------------------------------------------------- the other screens */
static void clock_text(char *s, size_t n, int tenths) { snprintf(s, n, "%d:%02d,%d", tenths / 600, tenths / 10 % 60, tenths % 10); }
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
    char s[90], t[20];
    put(bg_plain, scr, 0, 0);
    nitems = 0;
    button(B_ESCI, 20, 10);
    text(f28, "Tabelline", 204, 14, WHITE, 0, 0);
    button(B_TAVOLA, 590, 10);
    text(f15, "Rispondi giusto e la tua auto", 368, 14, LILAC, 0, 218); text(f15, "va più veloce delle altre.", 368, 34, LILAC, 0, 218);
    for (int i = 0; i < NTAB; i++) {
        int x = 28 + i % 5 * 152, y = 66 + i / 5 * 92;
        put(carta[i == tab ? 2 : hover == nitems], scr, x, y);
        snprintf(s, sizeof s, i == ALL ? "Tutte" : "× %d", i + 2);
        text(i == ALL ? f24 : f34, s, x + 68, y + (i == ALL ? 15 : 8), WHITE, 1, 0);
        for (int l = 0; l < NLV; l++) put(cup[best[i][l]], scr, x + 11 + l * 30, y + 50);
        add(K_TAB, i, (SDL_Rect){x, y, 136, 84});
    }
    for (int i = 0; i < NLV; i++) {
        int x = 28 + i * 190, y = 254, on = i == level;
        put(livello[on ? 2 : hover == nitems], scr, x, y);
        text(f20, LNAME[i], x + 87, y + 5, on ? DARK : WHITE, 1, 0);
        text(f16, LHELP[i], x + 87, y + 30, on ? DARK : LILAC, 1, 0);
        add(K_LEVEL, i, (SDL_Rect){x, y, 174, 56});
    }
    for (int i = 0; i < NCAR; i++) {
        int x = 40 + i * 148, y = 320, ok = open_car(i);
        put(cbox[i == car ? 2 : ok && hover == nitems], scr, x, y);
        SDL_Surface *p = smaller(ok ? car_pic[i] : car_no, 92, 60);
        put(p, scr, x + 64 - p->w / 2, y + (ok ? 9 : 1));
        SDL_FreeSurface(p);
        if (!ok) { snprintf(s, sizeof s, "%d", PRICE[i]); put(cup[1], scr, x + 34, y + 46); text(f16, s, x + 66, y + 49, WHITE, 0, 0); }
        add(K_CAR, i, (SDL_Rect){x, y, 128, 72});
    }
    if (besttime[tab][level]) { clock_text(t, sizeof t, besttime[tab][level]); snprintf(s, sizeof s, "Tempo migliore: %s", t); }
    else snprintf(s, sizeof s, "Gara ancora da vincere");
    text(f16, s, 28, 422, LILAC, 0, 270);
    button(B_VIA, 315, 410);
    snprintf(s, sizeof s, "Coppe d’oro: %d su 40", golds());
    text(f16, s, 772, 422, LILAC, 2, 270);
}
static void draw_tavola(void)
{
    static const char *NAME[4] = {"Da provare", "Da ripassare", "Quasi", "La sai!"};
    static const char *TIP[3] = {"Rispondi giusto", "e in fretta: la casella", "diventa verde."};
    char s[60];
    int n[4] = {0}, hot = 0;
    put(bg_plain, scr, 0, 0);
    nitems = 0;
    button(B_INDIETRO, 20, 10);
    text(f28, "La mia tavola", 204, 14, WHITE, 0, 0);
    int mx = 0, my = 0;
    SDL_GetMouseState(&mx, &my);
    for (int a = 1; a <= 10; a++) for (int b = 1; b <= 10; b++) {
        int x = 24 + (b - 1) * 53, y = 70 + (a - 1) * 39;
        SDL_Rect r = {x, y, 49, 35};
        if (a == 1 && b == 1) { text(f20, "×", x + 24, y + 5, LILAC, 1, 0); continue; }
        int head = a == 1 || b == 1;
        if (!head && a <= b) n[*known(a, b)]++;
        int over = !head && SDL_PointInRect(&(SDL_Point){mx, my}, &r);
        if (over) hot = a * 16 + b;
        box(scr, r, over ? SUN : head ? NIGHT : SCOL[*known(a, b)]);
        snprintf(s, sizeof s, "%d", a * b);
        text(head ? f20 : f18, s, x + 24, y + (head ? 5 : 7), over ? DARK : head ? (SDL_Color){255, 212, 92, 255} : WHITE, 1, 0);
    }
    for (int i = 0; i < 4; i++) {
        box(scr, (SDL_Rect){580, 74 + i * 44, 34, 34}, 0xffffff); box(scr, (SDL_Rect){582, 76 + i * 44, 30, 30}, SCOL[i]);
        snprintf(s, sizeof s, "%s: %d", NAME[i], n[i]);
        text(f18, s, 626, 80 + i * 44, WHITE, 0, 165);
    }
    for (int i = 0; i < 3; i++) text(f16, TIP[i], 580, 266 + i * 23, LILAC, 0, 0);
    if (hot) { snprintf(s, sizeof s, "%d × %d = %d", hot / 16, hot % 16, hot / 16 * (hot % 16)); text(f28, s, 580, 370, (SDL_Color){255, 212, 92, 255}, 0, 0); }
    else text(f16, "Passa sulle caselle!", 580, 376, WHITE, 0, 0);
}
static void draw_race(void) { draw_header(); draw_view(); draw_keys(); }
static void draw_pause(void)
{
    box(scr, (SDL_Rect){0, 0, W, H}, NIGHT);    /* the question is hidden: a pause is not for counting */
    nitems = 0;
    button(B_INDIETRO, 20, 10);
    put(dialog, scr, 170, 100);
    text(f28, "Pausa", W / 2, 130, WHITE, 1, 0);
    text(f18, "La gara ti aspetta.", W / 2, 180, WHITE, 1, 0);
    button(B_CAMBIA, 215, 250);
    button(B_CONTINUA, 415, 250);
}
static void draw_end(void)
{
    char s[90], t[20];
    put(bg_plain, scr, 0, 0);
    nitems = 0;
    button(B_INDIETRO, 20, 10);
    put(panel, scr, 80, 66);
    put(bigcup[place < 3 ? place + 1 : 0], scr, 118, 92);
    text(f34, PLACE[place], 262, 86, place ? WHITE : (SDL_Color){255, 212, 92, 255}, 0, 0);
    clock_text(t, sizeof t, (int)(race_time * 10));
    snprintf(s, sizeof s, newtime ? "Tempo: %s, il tuo record!" : "Tempo: %s", t);
    text(f20, s, 262, 134, WHITE, 0, 440);
    snprintf(s, sizeof s, right_n == 1 ? "%d risposta giusta su %d" : "%d risposte giuste su %d", right_n, right_n + wrong_n);
    text(f18, s, 262, 166, LILAC, 0, 440);
    if (newcar) text(f18, "Hai una nuova auto: sceglila per la prossima gara!", W / 2, 212, (SDL_Color){255, 212, 92, 255}, 1, 610);
    else if (place) text(f18, wrong_n > 2 ? "Ogni errore rallenta l’auto: pensaci bene!" : "Le risposte veloci danno più velocità.", W / 2, 212, WHITE, 1, 610);
    else if (newcup) text(f18, "Una nuova coppa d’oro!", W / 2, 212, (SDL_Color){255, 212, 92, 255}, 1, 610);
    text(f16, nmissed ? "Da ripassare:" : "Nessun errore: bravissimo!", W / 2, nmissed ? 240 : 270, nmissed ? LILAC : WHITE, 1, 0);
    for (int i = 0; i < nmissed; i++) {
        int in = i < 3 ? SDL_min(3, nmissed) : nmissed - 3, x = W / 2 - in * 100 + i % 3 * 200 + 4, y = 266 + i / 3 * 42;
        box(scr, (SDL_Rect){x, y, 192, 36}, NIGHT);
        snprintf(s, sizeof s, "%d × %d = %d", missed[i].a, missed[i].b, missed[i].a * missed[i].b);
        text(f20, s, x + 96, y + 6, WHITE, 1, 186);
    }
    button(B_CAMBIA, 215, 354);
    button(B_ANCORA, 415, 354);
}
static void draw(void)                          /* the whole window */
{
    if (!(scr = SDL_GetWindowSurface(win))) return;
    if (mode == MENU) draw_menu(); else if (mode == TAVOLA) draw_tavola(); else if (mode == RACE) draw_race(); else if (mode == PAUSE) draw_pause(); else draw_end();
    SDL_UpdateWindowSurface(win);
}
static void hide_sum(void) { if (mode == RACE) { hidden = 1; draw(); hidden = 0; } }
static void frame(void)                         /* one picture of the race: the road, and the header now and then */
{
    Uint32 t = SDL_GetTicks();
    if (!(scr = SDL_GetWindowSurface(win))) return;
    int head = my_place() != shown_place || fabs(now - shown_at) > .5, on = now < turbo_until;
    if (head) {
        int keep = nitems;
        shown_place = my_place(); shown_at = now;
        draw_header();                          /* its two buttons are the first of the list, the keys stay as they were */
        nitems = keep;
    }
    if (on != shown_left) { shown_left = on; make_turbo(); }
    int v = (int)(speed * 2.2) / 4 * 4;
    if (v != shown_speed) { shown_speed = v; make_speed(); }
    draw_view();
    SDL_UpdateWindowSurfaceRects(win, &(SDL_Rect){0, head ? 0 : TOP, W, head ? BAR : BAR - TOP}, 1);
    t = SDL_GetTicks() - t;
    f_n++; f_sum += t; if (t > f_max) f_max = t;
}

/* ---------------------------------------------------------------- the race */
static double steady(double pace) { return 40 + 28 * 5 / pace; }       /* average speed of someone who answers every "pace" seconds */
static void begin(void)
{
    int other = 0;
    Uint32 t0 = SDL_GetTicks();
    load_land(tab % 3);
    renew(&car_me, SDL_ConvertSurfaceFormat(car_pic[car], SDL_PIXELFORMAT_ARGB8888, 0));
    char s[12];
    snprintf(s, sizeof s, tab == ALL ? "2–10" : "× %d", tab + 2);        /* the number plate */
    SDL_Surface *t = TTF_RenderUTF8_Blended(f15, s, DARK);
    if (t) put(t, car_me, 85 - t->w / 2, 60 - t->h / 2);
    SDL_FreeSurface(t);
    for (int i = 0; i < 3; i++) {
        if (other == car) other++;
        rv[i] = (Rival){20 + 22 * i, 0, steady(PACE[level][i]), rand() % 60 / 10.0, other, i == 2 ? 3 : i, 0};
        sizes(car_pic[other++], rival_pic[i]);
    }
    pos = speed = energy = away = race_time = 0;
    turbo_until = -9;
    now = -3; suono(SU_BEEP);
    combo = right_n = wrong_n = nmissed = asked = newtime = newcup = newcar = 0;
    memset(review, 0, sizeof review); memset(last_a, 0, sizeof last_a);
    f_n = f_sum = f_max = 0;
    shown_place = shown_speed = -1; shown_left = 0; shown_at = -9;
    state = ASK; mode = RACE; hover = -1;
    renew(&card, NULL);
    make_turbo(); shown_speed = 0; make_speed();
    draw();
    if (times) { printf("tabelline: race ready in %u ms\n", SDL_GetTicks() - t0); fflush(stdout); }
}
static void finish(void)
{
    if (times) { printf("tabelline: %u pictures, %.1f ms each, slowest %u ms\n", f_n, f_n ? (double)f_sum / f_n : 0, f_max); fflush(stdout); }
    int had = golds(), t = SDL_min(6000, (int)(race_time * 10)), *b = &best[tab][level], *bt = &besttime[tab][level];
    place = 0;
    for (int i = 0; i < 3; i++) place += rv[i].done;
    fatto_bene("tabelline", level >= 2 && place < 3);
    { char t2[16]; snprintf(t2, sizeof t2, "%d", tab + 2); fatto_parte("tabelline", tab == ALL ? "tutte" : t2); }
    ripasso_salva();
    if (place < 3 && (!*b || place + 1 < *b)) { newcup = place == 0; *b = place + 1; }
    if (!*bt || t < *bt) { newtime = 1; *bt = t; }
    for (int i = 0; i < NCAR; i++) newcar |= had < PRICE[i] && golds() >= PRICE[i];
    save_all();
    suono(place == 0 ? SU_WIN : place < 3 ? SU_STAR : SU_LOSE);
    mode = END; hover = -1; ended_at = SDL_GetTicks();
    if (trace) { printf("end place %d time %.1f right %d wrong %d\n", place + 1, race_time, right_n, wrong_n); fflush(stdout); }
    draw();
}
/* the sum goes to the Ripasso: a missed one comes back on other days (ripasso.h) */
static void remember(int good)
{
    char key[24], q[40], r[12];
    snprintf(key, sizeof key, "%dx%d%s", SDL_min(sum.a, sum.b), SDL_max(sum.a, sum.b), sum.hide ? "?" : "");
    sum_text(q, sizeof q, sum, "?"); snprintf(r, sizeof r, "%d", answer(sum));
    ripasso("tabelline", key, good, R_NUMERO, NULL, q, r, NULL, NULL, NULL);
}
static void answered(void)
{
    int *k = known(sum.a, sum.b);
    double took = now - asked_at;
    remember(typed == answer(sum));
    if (typed == answer(sum)) {
        right_n++; combo++;
        *k = took < 4 ? SDL_min(3, *k ? *k + 1 : 2) : SDL_max(2, *k);
        energy = SDL_min(3.2, energy + 1);
        suono(combo % 5 ? SU_GOOD : SU_TURBO);
        if (combo % 5 == 0) { turbo_until = now + 3.5; energy = SDL_min(4, energy + 1); }
        state = RIGHT; next_at = now + .45;
    } else {
        int seen = 0;
        suono(SU_BAD);
        wrong_n++; combo = 0; *k = 1;
        energy = 0; turbo_until = -9;
        for (int i = 0; i < nmissed; i++) seen |= same(missed[i], sum);
        if (!seen && nmissed < 6) missed[nmissed++] = sum;
        for (int i = 0; i < 4; i++) if (!review[i].at) { review[i].s = sum; review[i].at = asked + 2; break; }
        state = WRONG; next_at = now + 2.2;
    }
    if (trace) { printf("%s place %d pos %.0f speed %.0f\n", state == RIGHT ? "right" : "wrong", my_place() + 1, pos, speed); fflush(stdout); }
    make_turbo(); make_card();
}
static void digit(int d)
{
    if (mode != RACE || now < 0 || state != ASK || (!ntyped && !d)) return;
    typed = typed * 10 + d; ntyped++;
    if (ntyped >= digits(answer(sum))) answered(); else make_card();
}
static void back(void) { if (mode == RACE && state == ASK && ntyped) { typed /= 10; ntyped--; make_card(); } }
static void step(double dt)
{
    double was = now;
    now += dt;
    if (floor(now) > floor(was) && now < .9) suono(now < 0 ? SU_BEEP : SU_GO);     /* 3, 2, 1, go */
    if (now < 0) return;
    if (was < 0) { energy = .8; next_sum(); make_card(); }
    race_time += dt;
    energy *= exp(-dt / 5);
    double want = state == WRONG ? 22 : 40 + 28 * energy;
    speed += (want - speed) * (1 - exp(-dt * (want > speed ? 2.2 : 3)));
    pos += speed * dt;
    away += bend_at(pos) * speed * dt * .5;
    for (int i = 0; i < 3; i++) {               /* the rivals wait a little for who is behind, and hurry a little when they are */
        Rival *r = &rv[i];
        double w = r->want * (1 + .06 * sin(now * .7 + r->phase)) * (r->pos > pos + 450 ? .93 : r->pos < pos - 450 ? 1.05 : 1);
        r->v += (w - r->v) * (1 - exp(-dt * 1.6));
        r->pos += r->v * dt;
        if (r->pos >= LEN) r->done = 1;
    }
    if (state != ASK && now >= next_at) { next_sum(); make_card(); }
    if (pos >= LEN) finish();
}

/* ---------------------------------------------------------------- input */
static int at(int x, int y)
{
    for (int i = nitems - 1; i >= 0; i--) if (SDL_PointInRect(&(SDL_Point){x, y}, &items[i].r)) return i;
    return -1;
}
static int press_btn(int b)                     /* returns 0 to leave the app */
{
    switch (b) {
    case B_ESCI: save_all(); return 0;
    case B_PAUSA: mode = PAUSE; break;
    case B_CONTINUA: mode = RACE; break;
    case B_TAVOLA: mode = TAVOLA; break;
    case B_INDIETRO: case B_CAMBIA: save_all(); mode = MENU; break;
    case B_VIA: case B_ANCORA: begin(); return 1;
    }
    hover = -1;
    draw();
    return 1;
}
static int press(int i)
{
    if (i < 0) return 1;
    int a = items[i].arg;
    switch (items[i].kind) {
    case K_BTN: return press_btn(a);
    case K_DIGIT: digit(a); return 1;
    case K_BACK: back(); return 1;
    case K_TAB: tab = a; break;
    case K_LEVEL: level = a; break;
    case K_CAR: if (open_car(a)) car = a; break;
    }
    draw();
    return 1;
}
static int key(SDL_KeyboardEvent *k)
{
    SDL_Keycode s = k->keysym.sym;
    if (kit_key(k)) return 1;
    int enter = s == SDLK_RETURN || s == SDLK_KP_ENTER;
    if (k->repeat) return 1;
    if (mode == RACE) {
        /* the row of numbers by its place on the keyboard: on some layouts a number needs Shift */
        SDL_Scancode c = k->keysym.scancode;
        if (s >= SDLK_0 && s <= SDLK_9) digit(s - SDLK_0);
        else if (s == SDLK_KP_0) digit(0);
        else if (s >= SDLK_KP_1 && s <= SDLK_KP_9) digit(s - SDLK_KP_1 + 1);
        else if (c >= SDL_SCANCODE_1 && c <= SDL_SCANCODE_0) digit((c - SDL_SCANCODE_1 + 1) % 10);
        else if (s == SDLK_BACKSPACE || s == SDLK_DELETE) back();
        else if (s == SDLK_ESCAPE || s == SDLK_p) return press_btn(B_PAUSA);
        return 1;
    }
    if (mode == PAUSE) return enter || s == SDLK_ESCAPE || s == SDLK_p || s == SDLK_SPACE ? press_btn(B_CONTINUA) : 1;
    if (mode == TAVOLA) return enter || s == SDLK_ESCAPE ? press_btn(B_INDIETRO) : 1;
    if (mode == END) {                          /* a key meant for the last question must not start a new race */
        if (!SDL_TICKS_PASSED(SDL_GetTicks(), ended_at + 800)) return 1;
        return enter ? press_btn(B_ANCORA) : s == SDLK_ESCAPE ? press_btn(B_CAMBIA) : 1;
    }
    if (s == SDLK_ESCAPE) return press_btn(B_ESCI);
    if (enter) return press_btn(B_VIA);
    if (s == SDLK_RIGHT) tab = (tab + 1) % NTAB;
    else if (s == SDLK_LEFT) tab = (tab + NTAB - 1) % NTAB;
    else if (s == SDLK_UP || s == SDLK_DOWN) tab = (tab + 5) % NTAB;
    else if (s == SDLK_SPACE) level = (level + 1) % NLV;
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
        case B_ESCI: return card_barra(r, "Esci", NULL);
        case B_INDIETRO: return card_barra(r, "Indietro", NULL);
        case B_PAUSA: aiuto_card(r, NULL, "Pausa", "Ferma la gara per un momento", "P"); return 1;
        case B_TAVOLA: aiuto_card(r, NULL, "La mia tavola", "I conti che sai e quelli da ripassare", NULL); return 1;
        }
        break;
    }
    return 0;
}
static void help_tips(void)
{
    if (mode == MENU) {
        aiuto_example("esempio_tabelline", "Una gara d’auto con le tabelline: esce un conto, tu scrivi il risultato, e ogni risposta giusta ti fa andare più veloce.");
        aiuto_item(K_TAB, -1, "Primo: scegli la tabellina. Le coppe dicono come è andata la gara migliore.");
        aiuto_item(K_LEVEL, -1, "Secondo: scegli quanto corrono gli altri.\nFacile|per imparare\nMedio|se le sai già\nDifficile|anche al contrario: 7 × ? = 56\nEsperto|si moltiplica fino a 20");
        aiuto_item(K_CAR, -1, "Scegli l’auto. Le altre si aprono vincendo coppe d’oro.");
        aiuto_item(K_BTN, B_TAVOLA, "La mia tavola ti mostra quali conti sai già e quali devi ripassare.");
        aiuto_item(K_BTN, B_VIA, "Terzo: Via! La gara comincia.");
        aiuto_key("Clic", "sceglie");
        aiuto_key("Frecce", "scelgono la tabellina");
        aiuto_key("Spazio", "cambia il livello");
        aiuto_key("Invio", "comincia la gara");
        aiuto_key("Esc", "chiude Tabelline");
    } else if (mode == TAVOLA) {
        aiuto_say("Ogni casella è un conto. Più è colorata, meglio lo sai.");
        aiuto_say("Passaci sopra con il mouse per vedere il risultato.");
    } else if (mode == RACE) {
        aiuto_first("gara");
        aiuto_say("Il conto appare qui in mezzo: scrivi il risultato prima che puoi. La gara aspetta che tu finisca di leggere.");
        aiuto_item(K_DIGIT, -1, "Usa i numeri della tastiera, o clicca questi. Quando il numero è giusto l’auto accelera da sola: non serve Invio.");
        aiuto_item(K_BACK, -1, "Hai sbagliato tasto? Cancella.");
        aiuto_area(320, 14, 340, 36, "Qui vedi dove sono le auto: il traguardo è in fondo.");
        aiuto_item(K_BTN, B_PAUSA, "Ferma la gara per un momento.");
        aiuto_say("Se sbagli rallenti e vedi il risultato giusto. Quei conti tornano più spesso, così li impari.");
        aiuto_key("0 - 9", "scrivono il risultato");
        aiuto_key("Cancella", "toglie l’ultimo numero");
        aiuto_key("P", "pausa");
        aiuto_key("Clic", "sui numeri in basso");
        aiuto_key("Esc", "pausa");
    } else if (mode == PAUSE) {
        aiuto_say("La gara è ferma. Continua quando vuoi, oppure cambia gara.");
        aiuto_key("Invio", "continua");
        aiuto_key("Esc", "continua");
    } else {
        aiuto_say("Le coppe:\n@tabelline_coppa3 Primo|coppa d’oro\n@tabelline_coppa2 Secondo|d’argento\n@tabelline_coppa1 Terzo|di bronzo\nCon le coppe d’oro si aprono altre auto.");
        aiuto_key("Invio", "un’altra gara");
        aiuto_key("Esc", "cambia gara");
    }
}

int main(void)
{
    char s[60];
    kit_start("Tabelline");
    aiuto_tell = help_tips; aiuto_cards = my_cards; aiuto_before = hide_sum;
    srand((unsigned)time(NULL) ^ (unsigned)getpid() << 8);
    trace = getenv("EEE_TRACE") != NULL; times = getenv("EEE_TIMES") != NULL;
    f72 = font("Rubik-Bold", 72); f40 = font("Rubik-Bold", 40); f34 = font("Rubik-Bold", 34); f24 = font("Rubik-Bold", 24);
    for (int i = 0; i < NBTN; i++) { btn[i][0] = pic(BTN[i]); snprintf(s, sizeof s, "%s_f", BTN[i]); btn[i][1] = pic(s); }
    static const char *ST[3] = {"", "_h", "_on"};
    for (int i = 0; i < 3; i++) {
        snprintf(s, sizeof s, "tabelline_carta%s", ST[i]); carta[i] = pic(s);
        snprintf(s, sizeof s, "tabelline_livello%s", ST[i]); livello[i] = narrow(pic(s), 174);
        snprintf(s, sizeof s, "tabelline_box%s", ST[i]); cbox[i] = pic(s);
    }
    for (int i = 0; i < 4; i++) { snprintf(s, sizeof s, "tabelline_coppa%d", i); cup[i] = pic(s); snprintf(s, sizeof s, "tabelline_coppona%d", i); bigcup[i] = pic(s); }
    for (int i = 0; i < NCAR; i++) { snprintf(s, sizeof s, "tabelline_auto%d", i); car_pic[i] = pic(s); }
    for (int i = 0; i < 2; i++) { snprintf(s, sizeof s, "tabelline_fuoco%d", i); flame[i] = pic(s); strip[i] = SDL_CreateRGBSurfaceWithFormat(0, STRIPW, ROWS, 32, scr->format->format); }
    if (!strip[0] || !strip[1]) { fprintf(stderr, "no memory\n"); return 1; }
    car_no = pic("tabelline_auto_no"); smoke = pic("tabelline_fumo"); panel = pic("tabelline_pannello"); dialog = pic("dialog"); bg_plain = pic("bg_plain");
    SDL_Surface *f = pic("tabelline_bandiera");
    sizes(f, flag);
    SDL_FreeSurface(f);
    load_all();
    printf("tabelline ready after %u ms\n", SDL_GetTicks()); fflush(stdout);
    draw();
    Uint32 last = SDL_GetTicks();
    for (;;) {
        SDL_Event ev;
        int again = 0, wait = 400;
        if (mode == RACE) wait = SDL_max(1, 33 - (int)(SDL_GetTicks() - last));
        if (SDL_WaitEventTimeout(&ev, wait)) do switch (ev.type) {
            case SDL_QUIT: save_all(); return 0;
            case SDL_WINDOWEVENT:
                if (ev.window.event == SDL_WINDOWEVENT_FOCUS_LOST && mode == RACE) { mode = PAUSE; hover = -1; }
                again = 1;
                break;
            case SDL_KEYDOWN: if (!key(&ev.key)) return 0; break;
            case SDL_MOUSEMOTION: { int h = at(ev.motion.x, ev.motion.y); if (h != hover || mode == TAVOLA) { hover = h; again = 1; } break; }
            case SDL_MOUSEBUTTONDOWN:
                if (ev.button.button != SDL_BUTTON_LEFT) break;
                if (!press(at(ev.button.x, ev.button.y))) return 0;
                { int h = at(ev.button.x, ev.button.y); if (h != hover) { hover = h; again = 1; } }
                break;
        } while (SDL_PollEvent(&ev));
        if (again) draw();
        Uint32 t = SDL_GetTicks();
        if (mode != RACE) last = t;
        else if (t - last >= 30) {              /* about 30 pictures a second; a slower computer shows fewer, at the same speed */
            double dt = SDL_min(150, t - last) / 1000.0;
            last = t;
            step(dt);
            if (mode == RACE) frame();
        }
    }
}
