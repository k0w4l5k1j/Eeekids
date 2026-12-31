/* Pizzeria: fractions in a pizzeria between the planets. The customers ask, the child cuts, serves, tops, counts and compares.
   The screen never writes the fraction that is on the plate before "Servi": counting the slices is the game. */
#include "kit.h"
#include "suoni.h"
#include "premi.h"
#include "comune.h"

#define NDAY 12
#define RUSH 11                                 /* the last day: as many customers as possible */
#define NORD 6                                  /* customers of a day */
#define NTOP 8
#define NWHO 8
#define NOBJ 10
#ifndef RUSH_MS
#define RUSH_MS 180000
#endif
#define MARGH (-1)
#define TX 200                                  /* the table */
#define TY 168
#define TW 592
#define TH 244
#define MOVE_MS 170

enum { B_ESCI, B_INDIETRO, B_SERVI, B_AVANTI, B_AIUTO, B_LOCALE, B_INVENTA, B_SALVA, B_ANCORA, B_GIORNI, NBTN, B_ANNULLA, B_RIFAI, B_NUOVO };
enum { MENU, PLAY, END, FREE, SHOP };
enum { SERVE, TOPS, CMP, COUNT };
enum { K_BTN, K_DAY, K_CUT, K_TOP, K_BOX, K_STEP, K_OBJ };
enum { ASK, RIGHT, SHOWN };                     /* SHOWN: after three mistakes the pizzeria shows how it is done */

typedef struct { SDL_Rect r; int kind, arg; } Item;
typedef struct { int n, d; } Frac;
typedef struct {
    int type, cut, np, style;                   /* cut 0: the child chooses; np pizzas; style: what lies on a pizza to serve */
    Frac f;                                     /* to serve, or the part of the things to count */
    int nt, top[2]; Frac tf[2];                 /* toppings asked for */
    int nc, small; Frac cf[3];                  /* boxes to compare */
    int total, thing;                           /* things to count */
    char ask[200], hint[200], well[200];
} Order;

static const char *BTN[NBTN] = {"b_esci", "b_indietro", "pizzeria_b_servi", "pizzeria_b_avanti", "pizzeria_b_aiuto", "pizzeria_b_locale", "pizzeria_b_inventa", "pizzeria_b_salva", "pizzeria_b_ancora", "pizzeria_b_giorni"};
static const char *DAY[NDAY] = {"Le prime fette", "Fette piccole", "Due gusti", "Già tagliata", "Quello che resta", "Chi ne ha di più?", "Conta e dividi", "Tutto in un piatto", "Fette diverse", "Più di una pizza", "Virgole e percento", "Ora di punta"};
static const char *TNAME[NTOP] = {"funghi", "salame", "olive", "peperoni", "würstel", "ananas", "gamberetti", "basilico"};
static const char *TWITH[NTOP] = {"ai funghi", "al salame", "alle olive", "ai peperoni", "ai würstel", "all’ananas", "ai gamberetti", "al basilico"};
static const char *THING[NTOP] = {"funghi", "fette di salame", "olive", "peperoni", "würstel", "pezzi di ananas", "gamberetti", "foglie di basilico"};
static const int CUTS[8] = {2, 3, 4, 5, 6, 8, 10, 12};
static const int PR[3] = {112, 88, 70};         /* the three sizes of a pizza */
static const struct { const char *file, *name; int x, y, price; } OBJ[NOBJ] = {   /* places inside the 800x418 room */
    {"pianta", "Pianta", 716, 190, 10}, {"quadro", "Quadro", 562, 76, 15}, {"lampade", "Lampade", 660, 24, 20}, {"gelati", "Gelati", 394, 216, 30},
    {"acquario", "Acquario", 592, 216, 40}, {"neon", "Insegna", 180, 30, 45}, {"jukebox", "Jukebox", 506, 168, 50}, {"robot", "Robot cameriere", 330, 278, 60},
    {"calcetto", "Calcetto", 560, 318, 70}, {"razzo", "Razzo", 30, 262, 80}};

static SDL_Surface *btn[NBTN][2], *pizza[3], *top[NTOP][3], *who[NWHO][3], *board, *board1, *plate, *table, *tray, *sala, *banco, *cloud, *chef, *panel, *bg_plain;
static SDL_Surface *box_c[2], *box_ap, *box_ok, *coin, *bigcoin, *star[2], *bigstar[2], *day_p[3], *gusto[3], *num[3], *room, *obj[NOBJ], *clock_p;
static TTF_Font *f40, *f24, *f13;
static Uint16 *map[3]; static int map_n[3];     /* for each pixel of a pizza: slice << 8 | how much of it is there */

static Item items[40];
static int nitems, hover = -1, mode, trace, times;
/* kept */
static int coins, stars[NDAY], record, owned, free_n = 8, free_t[12], sday = -1;      /* sday: the last day that was left */
static struct { int on, seed, idx, mist, coins, tries, helped; } left[RUSH];     /* every day that is not finished */
/* the day */
static int day, idx, mist, earned, tries, helped, state, bub, person, served, pick = -1, count_n, taking, cur_top, cut_n, cursor, keys;
static unsigned seed;
static Order list[NORD], o;
static int sl[3][12];                           /* serve: 1 on the plate; tops: topping + 1 */
static char fb[240];
static Uint32 rush_end, next_at, enter_at, end_at;
static struct { int on, k, to; Uint32 t0; } mv;
static int newstars, newrecord;

static int at(int x, int y) { for (int i = nitems - 1; i >= 0; i--) if (SDL_PointInRect(&(SDL_Point){x, y}, &items[i].r)) return i; return -1; }
static void add(int kind, int arg, SDL_Rect r) { if (nitems < 40) items[nitems++] = (Item){r, kind, arg}; }
static void button(int b, int x, int y)
{
    int in = hover == nitems;
    SDL_Surface *s = btn[b][in];
    SDL_Rect r = {x, y, s->w - 16, 44};
    put(s, scr, x - 8, y - 8);
    add(K_BTN, b, r);
}
static int gcd(int a, int b) { return b ? gcd(b, a % b) : a; }
static Frac low(int n, int d) { int g = gcd(n, d); return g ? (Frac){n / g, d / g} : (Frac){n, d}; }

/* ---------------------------------------------------------------- what is kept: one small file, swapped at the end */
static void keep_path(char *p, size_t n, const char *x) { const char *h = getenv("HOME"); snprintf(p, n, "%s/.pizzeria%s", h ? h : "/tmp", x); }
#define NKEEP (6 + NDAY + 12 + RUSH * 7)
static int in(int v, int a, int b) { return v >= a && v <= b; }
static int is_cut(int n) { for (int i = 0; i < 8; i++) if (CUTS[i] == n) return 1; return 0; }
static void load_all(void)
{
    char p[600];
    int v[NKEEP], n = 0, k = 0;
    keep_path(p, sizeof p, "");
    FILE *f = fopen(p, "r");
    if (!f) return;
    while (n < NKEEP && fscanf(f, "%d", &v[n]) == 1) n++;
    fclose(f);
    if (n < NKEEP || v[0] != 2) return;
    int c = v[1], r = v[2], ow = v[3], fn = v[4];
    if (!in(c, 0, 99999) || !in(r, 0, 999) || !in(ow, 0, (1 << NOBJ) - 1) || !is_cut(fn)) return;
    for (int i = 0; i < NDAY; i++) if (!in(v[6 + i], 0, 3)) return;
    for (int i = 0; i < 12; i++) if (!in(v[6 + NDAY + i], 0, NTOP)) return;
    coins = c; record = r; owned = ow; free_n = fn; k = 6;
    for (int i = 0; i < NDAY; i++) stars[i] = v[k++];
    for (int i = 0; i < 12; i++) free_t[i] = v[k++];
    for (int i = 0; i < RUSH; i++, k += 7) if (v[k] == 1 && in(v[k + 2], 0, NORD - 1) && in(v[k + 3], 0, 99) && in(v[k + 4], 0, 99) && in(v[k + 5], 0, 2) && in(v[k + 6], 0, 1)) {
        left[i].on = 1; left[i].seed = v[k + 1]; left[i].idx = v[k + 2]; left[i].mist = v[k + 3]; left[i].coins = v[k + 4]; left[i].tries = v[k + 5]; left[i].helped = v[k + 6];
    }
    if (in(v[5], 0, RUSH - 1) && left[v[5]].on) sday = v[5];
}
static void save_all(void)
{
#ifdef CHECK
    return;
#endif
    char p[600], t[600];
    keep_path(p, sizeof p, ""); keep_path(t, sizeof t, ".tmp");
    FILE *f = fopen(t, "w");
    if (!f) { fprintf(stderr, "cannot write %s\n", t); return; }
    fprintf(f, "2 %d %d %d %d %d\n", coins, record, owned, free_n, sday);
    for (int i = 0; i < NDAY; i++) fprintf(f, "%d ", stars[i]);
    for (int i = 0; i < 12; i++) fprintf(f, "%d ", free_t[i]);
    for (int i = 0; i < RUSH; i++) fprintf(f, "\n%d %d %d %d %d %d %d", left[i].on, left[i].seed, left[i].idx, left[i].mist, left[i].coins, left[i].tries, left[i].helped);
    fprintf(f, "\n");
    int ok = !fflush(f) && !fsync(fileno(f));
    ok = !fclose(f) && ok;
    if (!ok || rename(t, p)) { fprintf(stderr, "saving %s failed\n", p); unlink(t); }
}

/* ---------------------------------------------------------------- the orders. The same seed gives the same day, so a day can go on tomorrow */
static unsigned rs;
static int rnd(int n) { rs = rs * 1103515245u + 12345u; return (int)((rs >> 16 & 0x7fff) % (unsigned)n); }
static Frac rnd_frac(const int *q, int nq) { int d = q[rnd(nq)]; Frac f; do f = (Frac){1 + rnd(d - 1), d}; while (d > 2 && gcd(f.n, d) > 1); return f; }
#define SAY(to, ...) snprintf(to, sizeof to, __VA_ARGS__)

static void make_serve(Order *r, Frac f)
{
    r->type = SERVE; r->f = f; r->np = 1; r->style = rnd(3) ? rnd(NTOP) : MARGH;
}
static const char *with(int style) { return style == MARGH ? "margherita" : TWITH[style]; }

static void make(Order *r, int d)
{
    static const int Q0[] = {2, 3, 4}, Q1[] = {5, 6, 8, 10, 12}, QE[] = {2, 3, 4, 5}, QM[] = {2, 3, 4, 5, 6};
    static const int MULT[6][3] = {{0}, {0}, {4, 6, 10}, {6, 12, 6}, {8, 12, 8}, {10, 10, 10}};
    int a, b, q;
    Frac f, g;
    memset(r, 0, sizeof *r);
    r->style = MARGH; r->np = 1;
    if (d == RUSH) { do d = rnd(RUSH); while (d == 5 && rnd(2)); }
    switch (d) {
    case 0: case 1:
        if (d == 0) { f = rnd_frac(Q0, 3); if (!rnd(6)) f.n = f.d; }
        else { q = Q1[rnd(5)]; f = (Frac){1 + rnd(q - 1), q}; }
        make_serve(r, f);
        SAY(r->ask, rnd(2) ? "Vorrei {%d/%d} di pizza %s, per favore!" : "Ciao! Per me {%d/%d} di pizza %s.", f.n, f.d, with(r->style));
        SAY(r->hint, "Il numero sotto dice in quante parti uguali tagliare. Quello sopra dice quante fette dare.");
        if (f.n == f.d) SAY(r->well, "{%d/%d} è la pizza intera: che fame!", f.n, f.d);
        else SAY(r->well, "Perfetto! %d parti uguali: %s %d per me.", f.d, f.n == 1 ? "ne hai data" : "ne hai date", f.n);
        break;
    case 2: {
        static const int SETS[9][5] = {{1, 2, 1, 4, 4}, {1, 3, 1, 3, 3}, {2, 5, 1, 5, 5}, {3, 8, 2, 8, 8}, {1, 2, 1, 6, 6}, {1, 2, 1, 8, 8}, {1, 4, 3, 8, 8}, {1, 3, 1, 6, 6}, {3, 10, 1, 2, 10}};
        const int *s = SETS[rnd(9)];
        r->type = TOPS; r->nt = 2; r->top[0] = rnd(NTOP); do r->top[1] = rnd(NTOP); while (r->top[1] == r->top[0]);
        r->tf[0] = (Frac){s[0], s[1]}; r->tf[1] = (Frac){s[2], s[3]};
        SAY(r->ask, "Una pizza con {%d/%d} %s e {%d/%d} %s. Il resto margherita!", s[0], s[1], TWITH[r->top[0]], s[2], s[3], TWITH[r->top[1]]);
        if (s[1] == s[3]) SAY(r->hint, "Taglia la pizza in %d parti uguali: ogni gusto ha le sue fette.", s[4]);
        else SAY(r->hint, "Serve un taglio che vada bene per tutti e due: prova con %d. Quante fette sono {%d/%d}?", s[4], s[1] == s[4] ? s[2] : s[0], s[1] == s[4] ? s[3] : s[1]);
        SAY(r->well, "Che bella! Tutti i gusti al posto giusto.");
        break; }
    case 3:
        f = rnd_frac(QE, 4); q = MULT[f.d][rnd(3)];
        make_serve(r, f); r->cut = q; a = q / f.d;
        SAY(r->ask, "La pizza è già tagliata. Me ne dai {%d/%d}?", f.n, f.d);
        SAY(r->hint, "Dividi le fette in %d gruppi uguali: in ogni gruppo ce ne sono %d. Quanti gruppi servono?", f.d, a);
        SAY(r->well, "Giusto! {%d/%d} e {%d/%d} sono la stessa quantità.", f.n * a, q, f.n, f.d);
        break;
    case 4: {
        static const char *WHO[4] = {"Il mio gatto", "Mio fratello", "Il mio robot", "Mia nonna"};
        q = CUTS[1 + rnd(6)]; do a = 1 + rnd(q - 1); while (gcd(a, q) > 1);
        f = (Frac){q - a, q};
        make_serve(r, f);
        SAY(r->ask, "%s vuole {%d/%d} di questa pizza. Dammi tutto il resto!", WHO[rnd(4)], a, q);
        SAY(r->hint, "La pizza intera è {%d/%d}. Togli {%d/%d}: quello che rimane è mio.", q, q, a, q);
        SAY(r->well, "Giusto! {%d/%d} + {%d/%d} = una pizza intera.", a, q, f.n, q);
        break; }
    case 5: {
        int k = rnd(4);
        r->type = CMP; r->small = rnd(3) == 0; r->nc = k == 3 ? 3 : 2;
        if (k == 0) { q = CUTS[2 + rnd(6)]; a = 1 + rnd(q - 1); do b = 1 + rnd(q - 1); while (b == a); r->cf[0] = (Frac){a, q}; r->cf[1] = (Frac){b, q}; SAY(r->well, "Le fette sono uguali: conta solo quante sono."); }
        else if (k == 1) { a = CUTS[rnd(8)]; do b = CUTS[rnd(8)]; while (b == a); q = 1 + rnd(SDL_min(3, SDL_min(a, b) - 1)); r->cf[0] = (Frac){q, a}; r->cf[1] = (Frac){q, b}; SAY(r->well, "Stesso numero di fette, ma più parti fai, più ogni fetta è piccola."); }
        else {
            do for (int i = 0; i < r->nc; i++) r->cf[i] = rnd_frac(CUTS, 6);
            while (abs(r->cf[0].n * r->cf[1].d - r->cf[1].n * r->cf[0].d) * 12 < r->cf[0].d * r->cf[1].d ||
                   (r->nc == 3 && (abs(r->cf[0].n * r->cf[2].d - r->cf[2].n * r->cf[0].d) * 12 < r->cf[0].d * r->cf[2].d || abs(r->cf[1].n * r->cf[2].d - r->cf[2].n * r->cf[1].d) * 12 < r->cf[1].d * r->cf[2].d)));
            SAY(r->well, "Guarda le pizze: ora si vede bene!");
        }
        if (r->small) SAY(r->ask, "Ho poca fame: in quale scatola c’è meno pizza?");
        else SAY(r->ask, "Ho una fame da lupo! In quale scatola c’è più pizza?");
        SAY(r->hint, k == 0 ? "Le fette sono tutte grandi uguali: guarda i numeri sopra." : k == 1 ? "Immagina una pizza divisa in %d e una divisa in %d: quali fette sono più grandi?" : "Confronta ogni pizza con la metà: ne ha di più o di meno?", r->cf[0].d, r->cf[1].d);
        break; }
    case 6: {
        static const int TH_[4] = {0, 1, 2, 6};
        f = rnd_frac(QM, 5); a = 2 + rnd(SDL_min(7, 24 / f.d) - 1);
        r->type = COUNT; r->f = f; r->total = a * f.d; r->thing = TH_[rnd(4)];
        SAY(r->ask, "Ho portato %d %s! Mettine {%d/%d} sulla mia pizza.", r->total, THING[r->thing], f.n, f.d);
        SAY(r->hint, f.n == 1 ? "Ecco %d gruppi uguali: metti sulla pizza un gruppo solo." : "Ecco %d gruppi uguali: metti sulla pizza %d gruppi.", f.d, f.n);
        SAY(r->well, f.n == 1 ? "Sì! %d diviso %d fa %d." : "Sì! %d diviso %d fa %d, e %d per %d fa %d.", r->total, f.d, a, a, f.n, a * f.n);
        break; }
    case 7:
        q = CUTS[2 + rnd(6)];
        if (rnd(3)) {
            a = 1 + rnd(q - 2); b = 1 + rnd(q - a);
            make_serve(r, (Frac){a + b, q});
            SAY(r->ask, "{%d/%d} per me e {%d/%d} per mia sorella, tutto in un piatto!", a, q, b, q);
            SAY(r->hint, "Le parti sono tutte uguali: taglia in %d e somma i numeri sopra.", q);
            SAY(r->well, "Giusto! {%d/%d} + {%d/%d} = {%d/%d}", a, q, b, q, a + b, q);
        } else {
            a = 3 + rnd(q - 2); if (a > q) a = q; b = 1 + rnd(a - 1);
            make_serve(r, (Frac){a - b, q});
            SAY(r->ask, "Volevo {%d/%d} di pizza, ma ho meno fame: toglimi {%d/%d}.", a, q, b, q);
            SAY(r->hint, "Taglia in %d parti uguali e fai una sottrazione con i numeri sopra.", q);
            SAY(r->well, "Giusto! {%d/%d} − {%d/%d} = {%d/%d}", a, q, b, q, a - b, q);
        }
        break;
    case 8: {
        static const int S[12][5] = {{1, 2, 1, 4, 4}, {1, 3, 1, 6, 6}, {1, 2, 1, 3, 6}, {1, 2, 1, 6, 6}, {1, 4, 1, 8, 8}, {1, 2, 3, 8, 8}, {1, 5, 1, 2, 10}, {1, 3, 1, 4, 12}, {2, 3, 1, 6, 6}, {1, 4, 5, 8, 8}, {1, 5, 3, 10, 10}, {1, 4, 1, 6, 12}};
        const int *s = S[rnd(12)];
        q = s[4]; a = s[0] * q / s[1]; b = s[2] * q / s[3];
        make_serve(r, low(a + b, q));
        SAY(r->ask, "{%d/%d} per me e {%d/%d} per il mio amico, tutto in un piatto!", s[0], s[1], s[2], s[3]);
        SAY(r->hint, "Le fette devono essere tutte uguali: taglia in %d. Quante ne servono a me? E al mio amico?", q);
        SAY(r->well, "Bravissimo! {%d/%d} + {%d/%d} = {%d/%d}", a, q, b, q, a + b, q);
        break; }
    case 9:
        q = QM[rnd(5)]; r->np = 2 + rnd(2); a = 1 + rnd(q - 1); b = (r->np - 1) * q + a;
        r->type = TOPS; r->nt = 1; r->top[0] = rnd(NTOP); r->tf[0] = (Frac){b, q};
        if (rnd(3)) {
            SAY(r->ask, "Siamo in tanti: {%d/%d} di pizza %s!", b, q, TWITH[r->top[0]]);
            SAY(r->hint, "Ogni pizza tagliata in %d ha {%d/%d}. Riempi una pizza, poi continua con la prossima.", q, q, q);
        } else {
            SAY(r->ask, "Vorrei %s e {%d/%d} %s!", r->np == 2 ? "una pizza intera" : "due pizze intere", a, q, TWITH[r->top[0]]);
            SAY(r->hint, "Prima %s, poi {%d/%d} di quella dopo.", r->np == 2 ? "una pizza tutta piena" : "due pizze tutte piene", a, q);
        }
        SAY(r->well, "Giusto! {%d/%d} = %d + {%d/%d}", b, q, r->np - 1, a, q);
        break;
    default: {
        static const struct { const char *s; int n, d, c; } V[] = {{"0,5", 1, 2, 0}, {"0,25", 1, 4, 25}, {"0,75", 3, 4, 75}, {"0,1", 1, 10, 0}, {"0,2", 1, 5, 0}, {"0,3", 3, 10, 0}, {"0,7", 7, 10, 0}, {"0,9", 9, 10, 0}, {"0,4", 2, 5, 0}, {"0,8", 4, 5, 0},
            {"50%", 1, 2, 50}, {"25%", 1, 4, 25}, {"75%", 3, 4, 75}, {"10%", 1, 10, 10}, {"20%", 1, 5, 20}, {"30%", 3, 10, 30}, {"60%", 3, 5, 60}, {"100%", 1, 1, 100}};
        q = rnd(18); f = (Frac){V[q].n, V[q].d};
        make_serve(r, f);
        g = V[q].c ? (Frac){V[q].c, 100} : (Frac){f.n * (10 / f.d), 10};
        const char *art = q < 10 ? "" : "il ";
        SAY(r->ask, "Vorrei %s%s di pizza %s, per favore!", art, V[q].s, with(r->style));
        SAY(r->hint, V[q].c ? "%s vuol dire {%d/%d}: quanto è della pizza intera?" : "%s vuol dire {%d/%d}: in quante fette conviene tagliare?", V[q].s, g.n, g.d);
        if (f.d == 1) SAY(r->well, "100%% è la pizza intera: tutta per me!");
        else if (f.d == g.d) SAY(r->well, "Giusto! %s = {%d/%d}", V[q].s, g.n, g.d);
        else SAY(r->well, "Giusto! %s = {%d/%d} = {%d/%d}", V[q].s, g.n, g.d, f.n, f.d);
        break; }
    }
}
static void make_day(void)
{
    rs = seed;
    for (int i = 0; i < NORD; i++)
        for (int again = 1, n = 0; again && n < 60; n++) {
            make(&list[i], day); again = 0;
            for (int j = 0; j < i; j++) {       /* never the same question twice in a day */
                if (!strcmp(list[i].ask, list[j].ask) && memcmp(list[i].cf, list[j].cf, sizeof o.cf) == 0) again = 1;
                if (list[i].type == SERVE && list[i].f.n * list[j].f.d == list[j].f.n * list[i].f.d && list[j].type == SERVE && i - j < 3) again = 1;
            }
        }
}

/* ---------------------------------------------------------------- pizzas */
static void make_map(int z, int n)
{
    if (map_n[z] == n) return;
    int s = pizza[z]->w;
    double c = (s - 1) / 2.0;
    map_n[z] = n;
    for (int y = 0; y < s; y++) for (int x = 0; x < s; x++) {
        double dx = x - c, dy = y - c, r = hypot(dx, dy), a = atan2(dx, -dy);
        if (a < 0) a += 2 * M_PI;
        a = a * n / (2 * M_PI);
        int k = SDL_min(n - 1, (int)a);
        double t = a - k, d = n == 1 ? 9 : r * sin(SDL_min(M_PI / 2, SDL_min(t, 1 - t) * 2 * M_PI / n));
        d = (d - .9) * 255;
        map[z][y * s + x] = (Uint16)(k << 8 | (d < 0 ? 0 : d > 255 ? 255 : (int)d));
    }
}
static void slices(int z, int n, unsigned mask, int cx, int cy)
{
    SDL_Surface *p = pizza[z];
    int s = p->w, x0 = cx - s / 2, y0 = cy - s / 2;
    make_map(z, n);
    for (int y = 0; y < s; y++) {
        if (y + y0 < 0 || y + y0 >= scr->h) continue;
        Uint32 *q = (Uint32 *)((Uint8 *)p->pixels + y * p->pitch), *to = (Uint32 *)((Uint8 *)scr->pixels + (y + y0) * scr->pitch) + x0;
        Uint16 *m = map[z] + y * s;
        for (int x = 0; x < s; x++) {
            unsigned a = q[x] >> 24;
            if (!a || !(mask >> (m[x] >> 8) & 1) || x + x0 < 0 || x + x0 >= scr->w) continue;
            unsigned b = m[x] & 255;
            if (a == 255 && b == 255) to[x] = q[x]; else to[x] = mix(to[x], q[x], a * b / 255);
        }
    }
}
/* the topping of one slice: as many pieces as fit */
static void topping(int z, int n, int k, int t, int cx, int cy)
{
    SDL_Surface *s = top[t][z == 0 ? 0 : 1];
    double R = PR[z], w = 2 * M_PI / n;
    int out = SDL_max(1, (int)(12.0 / n + .5)), inn = n > 10 ? 0 : SDL_max(1, (int)(5.0 / n + .5));
    for (int i = 0; i < out; i++) { double a = w * (k + (i + .5) / out); put(s, scr, (int)(cx + sin(a) * R * .62 - s->w / 2.0), (int)(cy - cos(a) * R * .62 - s->h / 2.0)); }
    for (int i = 0; i < inn; i++) { double a = w * (k + (i + .5) / inn); double r = n > 6 ? .34 : .28; put(s, scr, (int)(cx + sin(a) * R * r - s->w / 2.0), (int)(cy - cos(a) * R * r - s->h / 2.0)); }
}
static int slice_at(int z, int n, int cx, int cy, int x, int y)
{
    double dx = x - cx, dy = y - cy, a = atan2(dx, -dy);
    if (hypot(dx, dy) > PR[z] + 4) return -1;
    if (a < 0) a += 2 * M_PI;
    return SDL_min(n - 1, (int)(a * n / (2 * M_PI)));
}

/* ---------------------------------------------------------------- words with fractions in them: "Vorrei {3/4} di pizza" */
static int word_w(TTF_Font *f, const char *w, Frac *q, char *tail, size_t nt)
{
    int a = 0, b = 0, c = 0, used = 0;
    if (sscanf(w, "{%d/%d}%n", &q->n, &q->d, &used) == 2 && used) {
        char s[12];
        snprintf(s, sizeof s, "%d", q->n); TTF_SizeUTF8(f, s, &a, NULL);
        snprintf(s, sizeof s, "%d", q->d); TTF_SizeUTF8(f, s, &b, NULL);
        snprintf(tail, nt, "%s", w + used);
        if (*tail) TTF_SizeUTF8(f, tail, &c, NULL);
        return SDL_max(a, b) + 8 + c;
    }
    q->d = 0;
    TTF_SizeUTF8(f, w, &a, NULL);
    return a;
}
static void frac(TTF_Font *f, Frac q, int cx, int cy, SDL_Color c)     /* cy: the line between the numbers */
{
    char s[12];
    int a, b, h = TTF_FontAscent(f), t = h > 30 ? 5 : 3;
    snprintf(s, sizeof s, "%d", q.n); TTF_SizeUTF8(f, s, &a, NULL); text(f, s, cx, cy - h - t / 2 + (h > 30 ? -3 : -1), c, 1, 0);
    snprintf(s, sizeof s, "%d", q.d); TTF_SizeUTF8(f, s, &b, NULL); text(f, s, cx, cy + t / 2 - (h > 30 ? 3 : 1), c, 1, 0);
    int w = SDL_max(a, b) + 6;
    box(scr, (SDL_Rect){cx - w / 2, cy - t / 2, w, t}, (Uint32)c.r << 16 | c.g << 8 | c.b);
}
/* centred on cy, from x to the right (or centred on x); up to three lines */
static void rich(TTF_Font *f, const char *str, int x, int cy, int maxw, SDL_Color c, int centre)
{
    char s[240], *w[60], *save = NULL, tail[40];
    int n = 0, line[60], lw[8] = {0}, lh[8] = {0}, nl = 0, sp;
    Frac q;
    snprintf(s, sizeof s, "%s", str);
    TTF_SizeUTF8(f, " ", &sp, NULL);
    for (char *p = strtok_r(s, " ", &save); p && n < 60; p = strtok_r(NULL, " ", &save)) {
        int ww = word_w(f, p, &q, tail, sizeof tail);
        if (lw[nl] && lw[nl] + sp + ww > maxw && nl < 7) nl++;
        lw[nl] += (lw[nl] ? sp : 0) + ww; lh[nl] = SDL_max(lh[nl], q.d ? 47 : 27);
        line[n] = nl; w[n++] = p;
    }
    int h = 0, i = 0;
    for (int l = 0; l <= nl; l++) h += lh[l];
    int y = cy - h / 2;
    for (int l = 0; l <= nl; y += lh[l++]) {
        int px = centre ? x - lw[l] / 2 : x, m = y + lh[l] / 2;
        for (; i < n && line[i] == l; i++) {
            int ww = word_w(f, w[i], &q, tail, sizeof tail);
            if (q.d) {
                int t = 0;
                if (*tail) TTF_SizeUTF8(f, tail, &t, NULL);
                frac(f, q, px + (ww - t) / 2, m, c);
                if (*tail) text(f, tail, px + ww - t, m - 12, c, 0, 0);
            } else text(f, w[i], px, m - 12, c, 0, 0);
            px += ww + sp;
        }
    }
}

/* ---------------------------------------------------------------- the table of an order */
static int pz(void) { return o.type == SERVE || (o.type == TOPS && o.np == 1) ? 0 : 1; }
static int px(int i) { return o.type == SERVE ? 344 : o.np == 1 ? 336 : o.np == 2 ? 390 + i * 210 : 298 + i * 198; }
static const int py = 290, plx = 648;
static int box_x(int i) { return o.nc == 2 ? 390 + i * 210 : 298 + i * 198; }

static void draw_box(int i)
{
    int x = box_x(i), on = hover == nitems || (keys && cursor == i);
    Frac f = o.cf[i];
    if (state == ASK) {
        put(box_c[on], scr, x - 93, py - 93);
        frac(f40, f, x, py + 6, DARK);
        add(K_BOX, i, (SDL_Rect){x - 90, py - 90, 180, 180});
        return;
    }
    int best = 0;
    for (int j = 1; j < o.nc; j++) { int d = o.cf[j].n * o.cf[best].d - o.cf[best].n * o.cf[j].d; if (o.small ? d < 0 : d > 0) best = j; }
    put(i == best ? box_ok : box_ap, scr, x - 93, py - 93);
    slices(2, f.d, (1u << f.n) - 1, x, py);
    disc(scr, x + 66, py + 62, 25, 0xffffff);
    frac(f16, f, x + 66, py + 62, DARK);
}
static void draw_count(void)
{
    SDL_Surface *s = top[o.thing][2], *g = top[o.thing][0];
    int grouped = bub == 2 || state == SHOWN || tries, q = o.f.d, each = o.total / q;
    put(tray, scr, 210, 182);
    for (int i = 0; i < o.total; i++) {
        int x, y;
        if (grouped) {                          /* one frame for each equal part */
            int k = i / each, j = i % each, cols = q > 4 ? 3 : 2, rows = (q + cols - 1) / cols, gw = 252 / cols, gh = 188 / rows, in_ = cols == 3 ? 3 : 4, x0 = 224 + k % cols * gw, y0 = 196 + k / cols * gh;
            if (q == 2 || q == 3) { cols = 1; rows = q; gw = 252; gh = 188 / rows; in_ = 8; x0 = 224; y0 = 196 + k * gh; }
            if (!j) { box(scr, (SDL_Rect){x0 + 2, y0 + 2, gw - 4, gh - 4}, 0x8b5cf0); box(scr, (SDL_Rect){x0 + 5, y0 + 5, gw - 10, gh - 10}, 0xeef1f9); }
            int nr = (each + in_ - 1) / in_;
            x = x0 + gw / 2 + (int)((j % in_ - (SDL_min(in_, each) - 1) / 2.0) * 28); y = y0 + gh / 2 + (int)((j / in_ - (nr - 1) / 2.0) * 28);
        } else { x = 246 + i % 6 * 42; y = 290 + (int)((i / 6 - ((o.total + 5) / 6 - 1) / 2.0) * 46); }
        SDL_Surface *p = grouped ? g : s;
        if (i < o.total - count_n) put(p, scr, x - p->w / 2, y - p->h / 2);
        else disc(scr, x, y, 4, 0x8b98b0);
    }
    put(board, scr, plx - 120, py - 119);
    slices(0, 1, 1, plx, py);
    for (int i = 0; i < count_n; i++) {
        double r = 78 * sqrt((i + .5) / 24), a = i * 2.39996;
        put(g, scr, (int)(plx + r * sin(a)) - 14, (int)(py - r * cos(a)) - 14);
    }
}
static void draw_table(void)                    /* the only part that moves */
{
    int n = cut_n ? cut_n : 1, z = pz();
    SDL_Rect clip = {TX, TY, TW, TH};
    SDL_SetClipRect(scr, &clip);
    put(table, scr, TX, TY);
    if (o.type == CMP) for (int i = 0; i < o.nc; i++) draw_box(i);
    else if (o.type == COUNT) draw_count();
    else if (o.type == SERVE) {
        unsigned a = 0, b = 0;
        for (int k = 0; k < n; k++) if (!mv.on || mv.k != k) { if (sl[0][k]) b |= 1u << k; else a |= 1u << k; }
        put(board, scr, px(0) - 120, py - 119); put(plate, scr, plx - 120, py - 119);
        slices(0, n, a, px(0), py); slices(0, n, b, plx, py);
        if (o.style != MARGH) for (int k = 0; k < n; k++) if (!mv.on || mv.k != k) topping(0, n, k, o.style, sl[0][k] ? plx : px(0), py);
        if (mv.on) {
            double t = SDL_min(1.0, (SDL_GetTicks() - mv.t0) / (double)MOVE_MS);
            t = t * t * (3 - 2 * t);
            int x = (int)(mv.to ? px(0) + (plx - px(0)) * t : plx + (px(0) - plx) * t), y = py - (int)(24 * sin(t * M_PI));
            slices(0, n, 1u << mv.k, x, y);
            if (o.style != MARGH) topping(0, n, mv.k, o.style, x, y);
        }
    } else {
        for (int i = 0; i < o.np; i++) {
            SDL_Surface *b = z ? board1 : board;
            put(b, scr, px(i) - b->w / 2, py - b->h / 2 + 1);
            slices(z, n, (1u << n) - 1, px(i), py);
            for (int k = 0; k < n; k++) if (sl[i][k]) topping(z, n, k, sl[i][k] - 1, px(i), py);
        }
        if (o.np == 1) for (int i = 0; i < NTOP; i++) {
            int x = 478 + i % 2 * 156, y = 178 + i / 2 * 57, on = cur_top == i ? 2 : hover == nitems;
            put(gusto[on], scr, x, y); put(top[i][2], scr, x + 8, y + 7);
            text(f16, TNAME[i], x + 52, y + 16, DARK, 0, 94);
            add(K_TOP, i, (SDL_Rect){x, y, 150, 52});
        }
    }
    if (keys && state == ASK && (o.type == SERVE || o.type == TOPS) && cut_n) {
        int i = cursor / n % o.np, k = cursor % n;
        double a = 2 * M_PI * (k + .5) / n, r = PR[z] * .84;
        int x = o.type == SERVE && sl[0][k] ? plx : px(i);
        disc(scr, x + sin(a) * r, py - cos(a) * r, 9, NIGHT); disc(scr, x + sin(a) * r, py - cos(a) * r, 6, SUN);
    }
    SDL_SetClipRect(scr, NULL);
}

/* ---------------------------------------------------------------- the screens */
static void coins_at(int right, int y)
{
    char s[20];
    int w;
    snprintf(s, sizeof s, "%d", coins);
    TTF_SizeUTF8(f20, s, &w, NULL);
    text(f20, s, right, y, WHITE, 2, 0);
    put(coin, scr, right - w - 34, y - 1);
}
static void draw_clock(void)
{
    char s[20];
    Uint32 t = SDL_GetTicks();
    int left = t >= rush_end ? 0 : (int)((rush_end - t + 999) / 1000);
    box(scr, (SDL_Rect){540, 8, 160, 48}, NIGHT);
    put(clock_p, scr, 546, 17);
    snprintf(s, sizeof s, "%d:%02d", left / 60, left % 60);
    text(f24, s, 584, 17, left <= 20 ? (SDL_Color){255, 212, 92, 255} : WHITE, 0, 0);
    snprintf(s, sizeof s, "%d", served);
    disc(scr, 676, 31.5, 17, SUN);
    text(f18, s, 676, 20, DARK, 1, 0);
}
static void draw_cuts(void)
{
    char s[8];
    text(f18, "Taglia in", 20, 435, WHITE, 0, 0);
    for (int i = 0; i < 8; i++) {
        int x = 112 + i * 53, on = cut_n == CUTS[i] ? 2 : hover == nitems;
        put(num[on], scr, x, 423);
        snprintf(s, sizeof s, "%d", CUTS[i]);
        text(f20, s, x + 23, 434, on == 2 ? DARK : WHITE, 1, 0);
        add(K_CUT, CUTS[i], (SDL_Rect){x, 420, 50, 52});
    }
}
static void draw_person(int dx)
{
    SDL_Rect clip = {0, 62, 194, 352};
    SDL_SetClipRect(scr, &clip);
    put(sala, scr, 0, 62);
    if (mode == FREE) put(chef, scr, 7, 106);
    else put(who[person][state == RIGHT ? 1 : bub == 1 && state == ASK ? 2 : 0], scr, 7 + dx, 106);
    put(banco, scr, 0, 342);
    SDL_SetClipRect(scr, NULL);
}
static void draw_play(void)
{
    char s[60];
    box(scr, (SDL_Rect){0, 0, W, H}, NIGHT);
    nitems = 0;
    button(B_INDIETRO, 20, 10);
    if (state == ASK) button(B_AIUTO, 200, 10);
    text(f20, DAY[day], 326, 20, WHITE, 0, 216);
    if (day == RUSH) draw_clock();
    else for (int i = 0; i < NORD; i++) disc(scr, 560 + i * 22, 31.5, i == idx ? 8 : 6, i < idx || (i == idx && state != ASK) ? SUN : i == idx ? 0xffffff : MAUVE);
    coins_at(780, 20);
    draw_person(0);
    put(cloud, scr, 194, 66);
    rich(f20, state != ASK ? (state == SHOWN ? fb : o.well) : bub == 1 ? fb : bub == 2 ? o.hint : o.ask, 230, 116, 540, DARK, 0);
    draw_table();
    if (state != ASK) {
        if (day != RUSH || state == SHOWN) button(B_AVANTI, 616, 425);
        if (state == RIGHT && taking) {
            snprintf(s, sizeof s, "+ %d", taking);
            put(bigcoin, scr, 330, 426); text(f28, s, 384, 431, WHITE, 0, 0);
        }
        return;
    }
    if (o.type == CMP) { text(f18, "Scegli una scatola.", W / 2, 435, LILAC, 1, 0); return; }
    if (o.type == COUNT) {
        static const char *ST[4] = {"− 5", "− 1", "+ 1", "+ 5"};
        static const int ADD[4] = {-5, -1, 1, 5};
        text(f18, "Sulla pizza", 20, 435, WHITE, 0, 0);
        for (int i = 0; i < 4; i++) {
            int x = 140 + i * 62 + (i > 1 ? 74 : 0), on = hover == nitems;
            put(num[on], scr, x, 423); text(f18, ST[i], x + 23, 435, WHITE, 1, 0);
            add(K_STEP, ADD[i], (SDL_Rect){x - 4, 418, 54, 56});
        }
        snprintf(s, sizeof s, "%d", count_n);
        text(f28, s, 295, 429, (SDL_Color){255, 212, 92, 255}, 1, 0);
    } else if (o.cut) text(f18, "Conta bene le fette!", 20, 435, LILAC, 0, 0);
    else draw_cuts();
    button(B_SERVI, 616, 425);
}
static int next_day(void) { for (int i = 0; i < NDAY; i++) if (!stars[i]) return i; return -1; }
static void draw_menu(void)
{
    char s[60];
    int nx = sday >= 0 ? sday : next_day();
    put(bg_plain, scr, 0, 0);
    nitems = 0;
    button(B_ESCI, 20, 10);
    text(f28, "Pizzeria", 204, 14, WHITE, 0, 0);
    coins_at(780, 20);
    for (int i = 0; i < NDAY; i++) {
        int x = 22 + i % 4 * 192, y = 72 + i / 4 * 106, on = hover == nitems || (keys && cursor == i) ? 1 : i == nx ? 2 : 0;
        put(day_p[on], scr, x, y);
        add(K_DAY, i, (SDL_Rect){x, y, 180, 92});
        if (i < RUSH && left[i].on) text(f13, "Continua", x + 14, y + 9, (SDL_Color){255, 212, 92, 255}, 0, 0);
        else if (i == RUSH && record) { snprintf(s, sizeof s, "Record: %d", record); text(f13, s, x + 14, y + 9, (SDL_Color){255, 212, 92, 255}, 0, 0); }
        else { snprintf(s, sizeof s, "Giorno %d", i + 1); text(f13, s, x + 14, y + 9, LILAC, 0, 0); }
        text(f16, DAY[i], x + 14, y + 29, WHITE, 0, 156);
        for (int k = 0; k < 3; k++) put(star[k < stars[i]], scr, x + 13 + k * 28, y + 58);
    }
    button(B_LOCALE, 172, 404); button(B_INVENTA, 402, 404);
}
static void draw_end(void)
{
    char s[120];
    put(bg_plain, scr, 0, 0);
    nitems = 0;
    button(B_INDIETRO, 20, 10);
    coins_at(780, 20);
    put(panel, scr, 120, 76);
    for (int k = 0; k < 3; k++) put(bigstar[k < newstars], scr, 238 + k * 116, 104 + (k == 1 ? -8 : 0));
    text(f28, newstars == 3 ? "Giornata perfetta!" : newstars ? "Bella giornata!" : "Pizzeria chiusa!", W / 2, 206, WHITE, 1, 0);
    if (day == RUSH) snprintf(s, sizeof s, served == 1 ? "Hai servito %d cliente%s" : "Hai servito %d clienti%s", served, newrecord ? ": è il tuo record!" : ".");
    else snprintf(s, sizeof s, mist == 0 ? "Tutti i clienti contenti al primo colpo." : mist == 1 ? "Un solo errore: riprova per avere tre stelle." : "%d errori: con l’Aiuto si impara prima.", mist);
    text(f18, s, W / 2, 250, LILAC, 1, 520);
    snprintf(s, sizeof s, "+ %d", earned);
    put(bigcoin, scr, 340, 282); text(f28, s, 394, 287, WHITE, 0, 0);
    button(B_ANCORA, 218, 344); button(B_GIORNI, 414, 344);
}
static struct Pizza { int n, t[12]; } old[30], next[30];        /* the free pizza: what it was before */
static int nold, nnext;
static void draw_free(void)
{
    char s[240] = "";
    int c[NTOP + 1] = {0}, n = 0, shown = 0;
    box(scr, (SDL_Rect){0, 0, W, H}, NIGHT);
    nitems = 0;
    button(B_INDIETRO, 20, 10);
    text(f20, "Inventa", 204, 20, WHITE, 0, 138);
    for (int i = 0; i < 5; i++) if (i != B_OPEN) { int on = i == B_UNDO ? nold > 0 : i == B_REDO ? nnext > 0 : 1; SDL_Rect r = barra_tasto(i, hover == nitems, on); if (on) add(K_BTN, i == B_UNDO ? B_ANNULLA : i == B_REDO ? B_RIFAI : i == B_NEW ? B_NUOVO : B_SALVA, r); }
    draw_person(0);
    put(cloud, scr, 194, 66);
    for (int k = 0; k < cut_n; k++) c[sl[0][k]]++;
    for (int i = 1; i <= NTOP; i++) if (c[i]) n++;
    for (int i = 1; i <= NTOP && shown < 4; i++) if (c[i]) {
        Frac f = low(c[i], cut_n);
        size_t l = strlen(s);
        if (f.d == 1) snprintf(s + l, sizeof s - l, "Tutta %s!", TWITH[i - 1]);
        else snprintf(s + l, sizeof s - l, "%s{%d/%d} %s", shown ? shown == SDL_min(n, 4) - 1 && n <= 4 ? " e " : " , " : "", f.n, f.d, TWITH[i - 1]);
        shown++;
    }
    for (char *p; (p = strstr(s, " , ")); ) memmove(p, p + 1, strlen(p));
    if (n > 4) snprintf(s, sizeof s, "Quanti gusti! Ce ne sono %d diversi su una pizza sola.", n);
    rich(f20, n ? s : "Taglia la pizza, scegli un gusto e clicca le fette. Io ti dico le frazioni!", 230, 116, 540, DARK, 0);
    draw_table();
    draw_cuts();
    draw_toast(600, 9);
}
static void draw_shop(void)
{
    char s[80];
    box(scr, (SDL_Rect){0, 0, W, 62}, NIGHT);
    nitems = 0;
    button(B_INDIETRO, 20, 10);
    text(f28, "La mia pizzeria", 204, 14, WHITE, 0, 0);
    coins_at(780, 20);
    put(room, scr, 0, 62);
    for (int i = 0; i < NOBJ; i++) if (owned >> i & 1) put(obj[i], scr, OBJ[i].x, OBJ[i].y + 62);
    for (int i = 0; i < NOBJ; i++) if (!(owned >> i & 1)) {
        int cx = OBJ[i].x + obj[i]->w / 2, cy = OBJ[i].y + 62 + obj[i]->h / 2, can = coins >= OBJ[i].price, on = hover == nitems || (keys && cursor == i);
        if (on) {                               /* a look at it before buying */
            SDL_SetSurfaceAlphaMod(obj[i], 150); put(obj[i], scr, OBJ[i].x, OBJ[i].y + 62); SDL_SetSurfaceAlphaMod(obj[i], 255);
        }
        Uint32 b = on ? 0xffffff : can ? SUN : 0xcdb8e4;
        disc(scr, cx - 22, cy, 17, b); disc(scr, cx + 22, cy, 17, b); box(scr, (SDL_Rect){cx - 22, cy - 17, 44, 35}, b);
        put(coin, scr, cx - 34, cy - 13);
        snprintf(s, sizeof s, "%d", OBJ[i].price);
        text(f18, s, cx + 12, cy - 11, DARK, 1, 0);
        add(K_OBJ, i, (SDL_Rect){cx - 44, cy - 22, 88, 44});
        if (on) snprintf(toast, sizeof toast, coins >= OBJ[i].price ? "%s: clicca per comprare" : "%s: ti mancano %d monete", OBJ[i].name, OBJ[i].price - coins), toast_end = SDL_GetTicks() + 1500;
    }
    draw_toast(W / 2, 430);
}
static void draw(void)
{
    Uint32 t = SDL_GetTicks();
    if (!(scr = SDL_GetWindowSurface(win))) return;
    if (mode == MENU) draw_menu(); else if (mode == PLAY) draw_play(); else if (mode == END) draw_end(); else if (mode == FREE) draw_free(); else draw_shop();
    SDL_UpdateWindowSurface(win);
    if (times) { printf("draw %d: %u ms\n", mode, SDL_GetTicks() - t); fflush(stdout); }
}

/* ---------------------------------------------------------------- the day */
static void new_order(void)
{
    if (day == RUSH) {
        char last[200];
        snprintf(last, sizeof last, "%s", o.ask);
        rs = seed + (unsigned)idx * 7919u; rnd(9);
        do make(&o, RUSH); while (!strcmp(last, o.ask) && o.type != CMP);
    } else o = list[idx];
    int p;
    do p = rnd(NWHO); while (p == person);
    person = p;
    memset(sl, 0, sizeof sl);
    cut_n = o.cut; count_n = tries = helped = bub = taking = cursor = 0; pick = -1; state = ASK; mv.on = 0; next_at = 0;
    cur_top = o.type == TOPS ? o.np > 1 ? o.top[0] : -1 : 0;
    enter_at = SDL_GetTicks();
    if (trace) { printf("ORDER %d %d type %d f %d/%d cut %d np %d tops %d:%d/%d %d:%d/%d nc %d small %d %d/%d %d/%d %d/%d total %d | %s\n", day, idx, o.type, o.f.n, o.f.d, o.cut, o.np, o.top[0], o.tf[0].n, o.tf[0].d, o.top[1], o.tf[1].n, o.tf[1].d, o.nc, o.small, o.cf[0].n, o.cf[0].d, o.cf[1].n, o.cf[1].d, o.cf[2].n, o.cf[2].d, o.total, o.ask); fflush(stdout); }
}
static void begin(int d)
{
    day = d; idx = mist = earned = served = 0; mode = PLAY;
    seed = (unsigned)rand() & 0xffffff;
    int on = d < RUSH && left[d].on;
    if (on) { seed = (unsigned)left[d].seed; idx = left[d].idx; mist = left[d].mist; earned = left[d].coins; }
    if (d == RUSH) rush_end = SDL_GetTicks() + RUSH_MS;
    else { make_day(); sday = d; if (!on) left[d].tries = left[d].helped = 0; left[d].on = 1; left[d].seed = (int)seed; left[d].idx = idx; left[d].mist = mist; left[d].coins = earned; save_all(); }
    new_order();
    if (d < RUSH) { tries = left[d].tries; helped = left[d].helped; }      /* the same customer: the help and the wrong tries still count */
}
static void finish(void)
{
    mode = END; end_at = SDL_GetTicks(); newrecord = 0;
    if (day == RUSH) {
        newstars = served >= 14 ? 3 : served >= 9 ? 2 : served >= 4 ? 1 : 0;
        if (served > record) { record = served; newrecord = 1; }
    } else { newstars = mist == 0 ? 3 : mist <= 2 ? 2 : 1; left[day].on = 0; if (sday == day) sday = -1; for (int i = 0; sday < 0 && i < RUSH; i++) if (left[i].on) sday = i; }
    if (newstars > stars[day]) stars[day] = newstars;
    if (trace) { printf("END day %d stars %d mist %d earned %d served %d\n", day, newstars, mist, earned, served); fflush(stdout); }
    hover = -1; keys = 0;
    fatto_bene("pizzeria", newstars == 3 && (day == RUSH || day >= 5)); suono(newstars ? SU_WIN : SU_STAR);
    save_all();
}
static void keep_day(int i) { left[day].idx = i; left[day].mist = mist; left[day].coins = earned; left[day].tries = left[day].helped = 0; }      /* the day goes on with a new customer */
static void go_on(void)
{
    idx++;
    if (day != RUSH && idx >= NORD) { finish(); return; }
    if (day != RUSH) keep_day(idx);
    new_order();
}
static void solve(void)                         /* puts the right answer on the table */
{
    int n;
    if (o.type == COUNT) { count_n = o.total / o.f.d * o.f.n; SAY(fb, "Guarda: %s", o.well); return; }
    if (o.type == SERVE) {
        n = o.cut ? o.cut : is_cut(o.f.d) ? o.f.d : 2;
        cut_n = n; memset(sl, 0, sizeof sl);
        for (int k = 0; k < n; k++) sl[0][k] = k < n * o.f.n / o.f.d;
        if (o.cut) SAY(fb, "Guarda: %d fette su %d sono {%d/%d} della pizza.", n * o.f.n / o.f.d, n, o.f.n, o.f.d);
        else if (o.f.n == o.f.d) SAY(fb, "Guarda: è la pizza intera!");
        else SAY(fb, "Guarda: %d parti uguali, %d sul piatto. Ecco {%d/%d}!", n, o.f.n, o.f.n, o.f.d);
        return;
    }
    n = o.tf[0].d;
    if (o.nt == 2) for (int i = 7; i >= 0; i--) if (CUTS[i] % o.tf[0].d == 0 && CUTS[i] % o.tf[1].d == 0) n = CUTS[i];
    cut_n = n; memset(sl, 0, sizeof sl);
    int k = 0;
    for (int i = 0; i < o.nt; i++) for (int c = n * o.tf[i].n / o.tf[i].d; c > 0; c--, k++) sl[k / n][k % n] = o.top[i] + 1;
    if (o.nt == 1) SAY(fb, "Guarda: %d fette in tutto. Ecco {%d/%d}!", o.tf[0].n, o.tf[0].n, o.tf[0].d);
    else SAY(fb, "Guarda: tagliata in %d, {%d/%d} sono %d e {%d/%d} sono %d.", n, o.tf[0].n, o.tf[0].d, n * o.tf[0].n / o.tf[0].d, o.tf[1].n, o.tf[1].d, n * o.tf[1].n / o.tf[1].d);
}
static void right(void)
{
    state = RIGHT; hover = -1; suono(SU_COIN);
    taking = tries ? 1 : helped ? 2 : 3;
    coins += taking; earned += taking; served++;
    if (day == RUSH) next_at = SDL_GetTicks() + 1300;
    else if (idx + 1 < NORD) keep_day(idx + 1);    /* closed now, the day goes on with the next customer */
    if (trace) { printf("RIGHT %d\n", taking); fflush(stdout); }
    save_all();
}
static void wrong(void)
{
    tries++; mist++; bub = 1; hover = -1; suono(SU_BAD);
    if (trace) { printf("WRONG %d: %s\n", tries, fb); fflush(stdout); }
    if (o.type == CMP) state = SHOWN;
    else if (tries >= 3) { state = SHOWN; solve(); }
    else if (tries == 2) bub = 2;
    if (day != RUSH) { if (state == SHOWN && idx + 1 < NORD) keep_day(idx + 1); else { left[day].mist = mist; left[day].tries = SDL_min(tries, 2); } save_all(); }
}
static void choose_box(int i)
{
    int best = 0;
    for (int j = 1; j < o.nc; j++) { int d = o.cf[j].n * o.cf[best].d - o.cf[best].n * o.cf[j].d; if (o.small ? d < 0 : d > 0) best = j; }
    pick = i;
    if (i == best) { right(); return; }
    SAY(fb, "No, era quella verde. %s", o.well);
    wrong();
}
static void serve(void)
{
    int n = cut_n;
    if (o.type == COUNT) {
        int want = o.total / o.f.d * o.f.n;
        if (!count_n) { SAY(fb, "Sulla pizza non c’è ancora niente!"); bub = 1; return; }
        if (count_n == want) { right(); return; }
        SAY(fb, count_n > want ? "Così sono troppi! Guarda i gruppi: sono %d, tutti uguali." : "Così sono pochi! Guarda i gruppi: sono %d, tutti uguali.", o.f.d);
        if (o.thing == 1 || o.thing == 2) SAY(fb, count_n > want ? "Così sono troppe! Guarda i gruppi: sono %d, tutti uguali." : "Così sono poche! Guarda i gruppi: sono %d, tutti uguali.", o.f.d);
        wrong();
        return;
    }
    if (!n) { SAY(fb, "La pizza è ancora da tagliare: scegli in quante parti!"); bub = 1; return; }
    if (o.type == SERVE) {
        int s = 0;
        for (int k = 0; k < n; k++) s += sl[0][k];
        if (!s) { SAY(fb, "Il mio piatto è vuoto! Clicca le fette da darmi."); bub = 1; return; }
        if (s * o.f.d == o.f.n * n) {
            if (s != o.f.n && !o.cut && (day < 2 || (day == RUSH && strstr(o.well, "parti uguali")))) SAY(o.well, "Giusto! {%d/%d} e {%d/%d} sono la stessa quantità.", s, n, o.f.n, o.f.d);
            right(); return;
        }
        if (s == n) SAY(fb, "Questa è la pizza intera: è troppo!");
        else SAY(fb, "Hmm, questa è {%d/%d} di pizza: è %s.", s, n, s * o.f.d > o.f.n * n ? "troppo" : "troppo poco");
        wrong();
        return;
    }
    int c[NTOP + 1] = {0}, any = 0;
    for (int i = 0; i < o.np; i++) for (int k = 0; k < n; k++) { c[sl[i][k]]++; any += sl[i][k] > 0; }
    if (!any) { SAY(fb, o.np > 1 ? "Mancano gli ingredienti: clicca le fette da riempire." : "Mancano i gusti: scegline uno e clicca le fette."); bub = 1; return; }
    for (int t = 0; t < NTOP; t++) {
        int j = -1;
        for (int i = 0; i < o.nt; i++) if (o.top[i] == t) j = i;
        if (j < 0) { if (c[t + 1]) { SAY(fb, "Non ho chiesto la pizza %s!", TWITH[t]); wrong(); return; } continue; }
        int d = c[t + 1] * o.tf[j].d - o.tf[j].n * n;
        if (d) {
            if (!c[t + 1]) SAY(fb, "E la parte %s? Non la vedo!", TWITH[t]);
            else SAY(fb, "Qui c’è {%d/%d} di pizza %s: è %s.", c[t + 1], n, TWITH[t], d > 0 ? "troppo" : "troppo poco");
            wrong(); return;
        }
    }
    right();
}
static struct Pizza pizza_now(void) { struct Pizza p = {free_n, {0}}; memcpy(p.t, free_t, sizeof p.t); return p; }
static void remember(void) { if (nold == 30) memmove(old, old + 1, sizeof old - sizeof *old), nold--; old[nold++] = pizza_now(); nnext = 0; }
static void put_pizza(struct Pizza p) { cut_n = free_n = p.n; memcpy(free_t, p.t, sizeof free_t); memset(sl, 0, sizeof sl); for (int k = 0; k < p.n; k++) sl[0][k] = p.t[k]; mv.on = 0; cursor = 0; }
static void touch(int i, int k)                 /* a slice was clicked */
{
    if (o.type == SERVE) {
        sl[0][k] = !sl[0][k];
        mv.on = 1; mv.k = k; mv.to = sl[0][k]; mv.t0 = SDL_GetTicks();
    } else if (cur_top < 0) { SAY(fb, "Prima scegli un gusto, poi clicca le fette."); bub = 1; return; }
    else sl[i][k] = sl[i][k] == cur_top + 1 ? 0 : cur_top + 1;
    suono(SU_POP);
    if (mode == FREE) { remember(); for (int j = 0; j < 12; j++) free_t[j] = j < cut_n ? sl[0][j] : 0; }
    bub = 0;
}
static void set_cut(int n)
{
    if (n == cut_n) return;
    cut_n = n; bub = 0; mv.on = 0; cursor = 0; suono(SU_WOOD);
    memset(sl, 0, sizeof sl);
    if (mode == FREE) { remember(); free_n = n; memset(free_t, 0, sizeof free_t); }
}
static void open_free(void)
{
    mode = FREE; memset(&o, 0, sizeof o);
    o.type = TOPS; o.np = 1; cut_n = free_n; state = ASK; bub = 0; mv.on = 0; cursor = 0; toast_end = 0;
    memset(sl, 0, sizeof sl);
    for (int k = 0; k < free_n; k++) sl[0][k] = free_t[k];
    cur_top = nold = nnext = 0;
}
static void save_free(void)
{
    char name[64], s[96];
    SDL_Surface *keep = scr, *p = SDL_CreateRGBSurfaceWithFormat(0, 480, 360, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!p) return;
    scr = p;
    box(p, (SDL_Rect){0, 0, 480, 360}, 0xdba062);
    for (int i = 0; i < 8; i++) box(p, (SDL_Rect){0, i * 48 + 46, 480, 2}, 0xb87c42);
    put(board, p, 120, 61);
    slices(0, cut_n, (1u << cut_n) - 1, 240, 180);
    for (int k = 0; k < cut_n; k++) if (sl[0][k]) topping(0, cut_n, k, sl[0][k] - 1, 240, 180);
    for (int i = 0; i < 480 * 360; i++) ((Uint32 *)p->pixels)[i] |= 0xff000000;
    free_name(name, sizeof name, "Pizza", "png");
    int ok = save_png(p, name);
    scr = keep;
    SDL_FreeSurface(p);
    if (ok) { *strrchr(name, '.') = 0; snprintf(s, sizeof s, "Salvata in I miei lavori: %s", name); say(s); }
    else say("Non riesco a salvare.");
    save_all();
}
static void menu(void) { mode = MENU; hover = -1; cursor = 0; keys = 0; toast_end = 0; mv.on = 0; save_all(); }

/* the last customer is served and nobody pressed Avanti: the day is over all the same */
static void close_day(void) { if (mode == PLAY && day == RUSH && served) finish(); else if (mode == PLAY && day != RUSH && state != ASK && idx == NORD - 1) finish(); }

static int press_btn(int b)                     /* 0: leave the app */
{
    switch (b) {
    case B_ESCI: save_all(); return 0;
    case B_INDIETRO: { int rush = mode == PLAY && day == RUSH && served; close_day(); if (!rush) menu(); break; }     /* the rush that was stopped shows its customers and record */
    case B_SERVI: serve(); break;
    case B_AVANTI: go_on(); break;
    case B_AIUTO: if (bub == 2) bub = 0; else { bub = 2; helped = 1; if (day != RUSH) { left[day].helped = 1; save_all(); } } break;
    case B_LOCALE: mode = SHOP; toast_end = 0; hover = -1; cursor = 0; keys = 0; break;
    case B_INVENTA: open_free(); break;
    case B_SALVA: save_free(); break;
    case B_ANNULLA: if (nold) { next[nnext++] = pizza_now(); put_pizza(old[--nold]); } break;
    case B_RIFAI: if (nnext) { old[nold++] = pizza_now(); put_pizza(next[--nnext]); } break;
    case B_NUOVO: remember(); put_pizza((struct Pizza){8, {0}}); break;
    case B_ANCORA: begin(day); break;
    case B_GIORNI: menu(); break;
    }
    return 1;
}
static void step_count(int d) { count_n = SDL_max(0, SDL_min(o.total, count_n + d)); bub = bub == 2 ? 2 : 0; }
static void buy(int i)
{
    char s[80];
    if (owned >> i & 1) return;
    if (coins < OBJ[i].price) { snprintf(s, sizeof s, "%s: ti mancano %d monete", OBJ[i].name, OBJ[i].price - coins); say(s); return; }
    coins -= OBJ[i].price; owned |= 1 << i; hover = -1; keys = 0;
    snprintf(s, sizeof s, "%s: che bella pizzeria!", OBJ[i].name); say(s);
    save_all();
}
static int press(int i)
{
    Item t = items[i];
    keys = 0;
    switch (t.kind) {
    case K_BTN: return press_btn(t.arg);
    case K_DAY: begin(t.arg); break;
    case K_CUT: set_cut(t.arg); break;
    case K_TOP: cur_top = t.arg; if (bub == 1) bub = 0; break;
    case K_BOX: choose_box(t.arg); break;
    case K_STEP: step_count(t.arg); break;
    case K_OBJ: buy(t.arg); break;
    }
    return 1;
}
static int click(int x, int y)
{
    int i = at(x, y);
    if (i >= 0) return press(i);
    if ((mode == PLAY && state == ASK) || mode == FREE) {
        if (o.type == SERVE && cut_n) {         /* the slices on the board, and those on the plate */
            int k = slice_at(0, cut_n, px(0), py, x, y), j = slice_at(0, cut_n, plx, py, x, y);
            keys = 0;
            if (k >= 0 && !sl[0][k]) touch(0, k); else if (j >= 0 && sl[0][j]) touch(0, j);
        } else if ((o.type == SERVE || o.type == TOPS) && !cut_n) {
            for (int p = 0; p < o.np; p++) if (slice_at(pz(), 1, px(p), py, x, y) >= 0) { SAY(fb, "La pizza è ancora da tagliare: scegli in quante parti!"); bub = 1; }
        } else if (o.type == TOPS) {
            for (int p = 0; p < o.np; p++) { int k = slice_at(pz(), cut_n, px(p), py, x, y); if (k >= 0) { keys = 0; touch(p, k); break; } }
        } else if (o.type == COUNT) {
            if (hypot(x - plx, y - py) < 116) step_count(-1);
            else if (x > 210 && x < 490 && y > 182 && y < 398) step_count(1);
        }
        if (mode == PLAY && y < TY && y > 62 && x > 194) bub = 0;        /* the words: back to the order */
    }
    return 1;
}
static int key(SDL_KeyboardEvent *k)
{
    SDL_Keycode s = k->keysym.sym;
    int enter = s == SDLK_RETURN || s == SDLK_KP_ENTER, space = s == SDLK_SPACE, dx = (s == SDLK_RIGHT) - (s == SDLK_LEFT), dy = (s == SDLK_DOWN) - (s == SDLK_UP);
    if (kit_key(k)) return 1;
    if ((enter || space) && k->repeat) return 1;
    if (s == SDLK_ESCAPE) return press_btn(mode == MENU ? B_ESCI : B_INDIETRO);
    if (mode == FREE && k->keysym.mod & KMOD_CTRL) return s == SDLK_y || (s == SDLK_z && k->keysym.mod & KMOD_SHIFT) ? press_btn(B_RIFAI) : s == SDLK_z ? press_btn(B_ANNULLA) : s == SDLK_s ? press_btn(B_SALVA) : s == SDLK_n ? press_btn(B_NUOVO) : 1;
    if (mode == MENU) {
        if (dx || dy) { cursor = keys ? (cursor + dx + dy * 4 + NDAY) % NDAY : 0; keys = 1; }
        else if (enter || space) { int d = keys ? cursor : sday >= 0 ? sday : next_day() >= 0 ? next_day() : 0; begin(d); }
    } else if (mode == END) {
        if ((enter || space) && SDL_TICKS_PASSED(SDL_GetTicks(), end_at + 800)) menu();
    } else if (mode == SHOP) {
        if (dx || dy) { int d = dx + dy < 0 ? NOBJ - 1 : 1; if (owned != (1 << NOBJ) - 1) { if (keys) cursor = (cursor + d) % NOBJ; while (owned >> cursor & 1) cursor = (cursor + d) % NOBJ; keys = 1; } }
        else if ((enter || space) && keys) buy(cursor);
    } else if (mode == PLAY && state != ASK) {
        if ((enter || space) && (day != RUSH || state == SHOWN)) go_on();
    } else if (o.type == CMP) {
        if (dx || dy) { cursor = keys ? (cursor + dx + dy + o.nc) % o.nc : 0; keys = 1; }
        else if ((enter || space) && keys) { keys = 0; choose_box(cursor); }
    } else if (o.type == COUNT) {
        if (dx || dy) step_count(dx - dy);
        else if (s >= SDLK_0 && s <= SDLK_9) { taking = count_n * 10 + (s - SDLK_0); if (taking > o.total) taking = s - SDLK_0; step_count(SDL_min(taking, o.total) - count_n); }
        else if (s == SDLK_BACKSPACE) step_count(count_n / 10 - count_n);
        else if (enter) serve();
    } else {
        if (dx && cut_n) { int n = cut_n * o.np; cursor = keys ? (cursor + dx + n) % n : 0; keys = 1; }
        else if (dy && !o.cut) { int i = 0; while (i < 8 && CUTS[i] != cut_n) i++; set_cut(i == 8 ? 2 : CUTS[SDL_max(0, SDL_min(7, i - dy))]); }
        else if (space && keys && cut_n) touch(cursor / cut_n, cursor % cut_n);
        else if (s == SDLK_TAB && o.type == TOPS && o.np == 1) cur_top = (cur_top + 1) % NTOP;
        else if (enter) { if (mode == PLAY) serve(); }
    }
    return 1;
}

#ifdef CHECK
/* every order that can come up: it must have an answer that serve() accepts, and its words must fit */
static int lines(const char *str, int maxw)
{
    char s[240], *save = NULL, tail[40]; int lw = 0, sp, h = 0, lh = 0; Frac q;
    snprintf(s, sizeof s, "%s", str); TTF_SizeUTF8(f20, " ", &sp, NULL);
    for (char *p = strtok_r(s, " ", &save); p; p = strtok_r(NULL, " ", &save)) {
        int w = word_w(f20, p, &q, tail, sizeof tail);
        if (lw && lw + sp + w > maxw) { h += lh; lw = lh = 0; }
        lw += (lw ? sp : 0) + w; lh = SDL_max(lh, q.d ? 47 : 27);
    }
    return h + lh;
}
static int check(void)
{
    int bad = 0, n = 0;
    for (day = 0; day < NDAY; day++) for (int i = 0; i < 20000; i++) {
        rs = (unsigned)i * 77777u + 5; rnd(3); make(&o, day); n++;
        const char *S[3] = {o.ask, o.hint, o.well};
        for (int j = 0; j < 3; j++) if (lines(S[j], 540) > 94 || strlen(S[j]) > 190) { if (bad++ < 20) printf("too long (%d): %s\n", lines(S[j], 540), S[j]); }
        state = ASK; tries = helped = 0; cut_n = o.cut; pick = -1; count_n = 0; idx = 0; memset(sl, 0, sizeof sl);
        if (o.type == CMP) {
            for (int a = 0; a < o.nc; a++) { if (o.cf[a].n < 1 || o.cf[a].n > o.cf[a].d || !is_cut(o.cf[a].d)) bad++, printf("box %s\n", o.ask); for (int b = 0; b < a; b++) if (o.cf[a].n * o.cf[b].d == o.cf[b].n * o.cf[a].d) bad++, printf("equal boxes\n"); }
            continue;
        }
        solve();
        if (lines(fb, 540) > 94) { if (bad++ < 20) printf("too long: %s\n", fb); }
        if (o.type == COUNT && (o.total > 24 || o.total / o.f.d > 8 || count_n < 1)) bad++, printf("count %d\n", o.total);
        if (o.type != COUNT && !is_cut(cut_n)) bad++, printf("cut %d\n", cut_n);
        serve();
        if (state != RIGHT) { if (bad++ < 20) printf("no answer: %s | %s\n", o.ask, fb); }
    }
    printf("%d orders, %d problems\n", n, bad);
    return bad > 0;
}
#endif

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
        case B_ANNULLA: return card_barra(r, "Annulla", NULL);
        case B_RIFAI: return card_barra(r, "Rifai", NULL);
        case B_NUOVO: return card_barra(r, "Nuovo", "Una pizza vuota");
        case B_SALVA: return card_barra(r, "Salva", "La ritrovi in I miei lavori");
        case B_AIUTO: aiuto_card(r, NULL, "Aiuto", "Spiega come si fa questa pizza", NULL); return 1;
        }
        break;
    }
    return 0;
}
static void help_tips(void)
{
    if (mode == MENU) {
        aiuto_example("esempio_pizzeria", "Una pizzeria tutta tua. I clienti chiedono le pizze con le frazioni.");
        aiuto_item(K_DAY, -1, "Dodici giorni di lavoro, dal più facile al più difficile. Puoi scegliere quello che vuoi.");
        aiuto_item(K_BTN, B_LOCALE, "Con le monete compri i mobili e gli oggetti per il locale.");
        aiuto_item(K_BTN, B_INVENTA, "Crea la pizza che ti piace, senza clienti.");
        aiuto_key("Clic", "apre un giorno");
        aiuto_key("Frecce", "scelgono il giorno");
        aiuto_key("Invio o Spazio", "comincia");
        aiuto_key("Esc", "chiude Pizzeria");
    } else if (mode == PLAY) {
        aiuto_first(o.type == CMP ? "scatole" : o.type == COUNT ? "conta" : o.type == SERVE ? "fette" : "gusti");
        aiuto_area(194, 66, 590, 110, "Leggi bene che cosa vuole il cliente.");
        if (o.type == CMP) aiuto_item(K_BOX, -1, "Guarda le scatole e clicca quella giusta.");
        aiuto_item(K_CUT, -1, "Scegli in quante fette tagliare la pizza: il numero sotto la linea della frazione.");
        aiuto_item(K_TOP, -1, "Scegli il gusto, poi clicca le fette dove metterlo.");
        aiuto_item(K_STEP, -1, "Cambia il numero con questi tasti.");
        if (state == ASK && o.type == SERVE) aiuto_say("Clicca le fette da dare al cliente: sono il numero sopra la linea della frazione.");
        aiuto_item(K_BTN, B_AIUTO, "Aiuto ti spiega come si fa questa pizza.");
        aiuto_item(K_BTN, B_SERVI, "Quando è pronta, servila.");
        aiuto_item(K_BTN, B_AVANTI, "Passa al prossimo cliente.");
        if (o.type == CMP) { aiuto_key("Clic", "sceglie una scatola"); aiuto_key("Frecce", "vanno da una scatola all’altra"); aiuto_key("Invio o Spazio", "sceglie"); }
        else if (o.type == COUNT) { aiuto_key("0 - 9", "scrivono il numero"); aiuto_key("Frecce", "uno in più o in meno"); aiuto_key("Invio", "serve"); }
        else {
            aiuto_key("Clic", o.type == SERVE ? "dà una fetta, o la riprende" : "mette il gusto su una fetta");
            aiuto_key("Destra, sinistra", "scelgono una fetta");
            aiuto_key("Spazio", "come un clic sulla fetta");
            if (!o.cut) aiuto_key("Su, giù", "più fette o meno fette");
            if (o.type == TOPS && o.np == 1) aiuto_key("Tab", "cambia gusto");
            aiuto_key("Invio", "serve, poi va avanti");
        }
    } else if (mode == FREE) {
        aiuto_first("inventa");
        aiuto_say("Inventa la tua pizza: taglia, scegli i gusti e salvala.");
        aiuto_item(K_CUT, -1, "In quante fette la vuoi?");
        aiuto_item(K_TOP, -1, "Scegli un gusto, poi clicca le fette.");
        aiuto_item(K_BTN, B_SALVA, "Ricordati di salvare! La pizza salvata la ritrovi in I miei lavori.");
        aiuto_key("Clic", "mette o toglie un gusto");
        aiuto_key("Destra, sinistra", "scelgono una fetta");
        aiuto_key("Spazio", "come un clic sulla fetta");
        aiuto_key("Su, giù", "più fette o meno fette");
        aiuto_key("Tab", "cambia gusto");
        aiuto_key("Ctrl + Z", "annulla");
        aiuto_key("Ctrl + Y", "rifà");
        aiuto_key("Ctrl + S", "salva");
        aiuto_key("Ctrl + N", "pizza nuova");
    } else if (mode == SHOP) {
        aiuto_first("locale");
        aiuto_say("Questa è la tua pizzeria. Con le monete dei clienti la fai diventare più bella.");
        aiuto_item(K_OBJ, -1, "Clicca un oggetto per comprarlo: sotto c’è scritto quanto costa.");
        aiuto_key("Clic", "compra un oggetto");
        aiuto_key("Frecce e Invio", "scegli e compri senza mouse");
    } else { aiuto_say("Tre stelle: tutto giusto al primo colpo. Le monete servono per il tuo locale."); aiuto_key("Invio", "torna ai giorni"); }
}

int main(void)
{
    char s[80];
    kit_start("Pizzeria");
    aiuto_tell = help_tips; aiuto_cards = my_cards;
    srand((unsigned)time(NULL) ^ (unsigned)getpid() << 8);
    trace = getenv("EEE_TRACE") != NULL; times = getenv("EEE_TIMES") != NULL;
    f40 = font("Rubik-Bold", 40); f24 = font("Rubik-Bold", 24); f13 = font("Rubik-Medium", 13);
#ifdef CHECK
    return check();
#endif
    for (int i = 0; i < NBTN; i++) { btn[i][0] = pic(BTN[i]); snprintf(s, sizeof s, "%s_f", BTN[i]); btn[i][1] = pic(s); }
    for (int i = 0; i < 3; i++) {
        static const char *ST[3] = {"", "_h", "_on"};
        snprintf(s, sizeof s, "pizzeria_pizza%d", i); pizza[i] = pic(s);
        if (!(map[i] = malloc(sizeof(Uint16) * (size_t)(pizza[i]->w * pizza[i]->h)))) return 1;
        for (int t = 0; t < NTOP; t++) { snprintf(s, sizeof s, "pizzeria_g%d_%d", t, i); top[t][i] = pic(s); }
        for (int c = 0; c < NWHO; c++) { snprintf(s, sizeof s, "pizzeria_c%d_%d", c, i); who[c][i] = pic(s); }
        snprintf(s, sizeof s, "pizzeria_giorno%s", ST[i]); day_p[i] = pic(s);
        snprintf(s, sizeof s, "pizzeria_gusto%s", ST[i]); gusto[i] = pic(s);
        snprintf(s, sizeof s, "pizzeria_num%s", ST[i]); num[i] = pic(s);
    }
    for (int i = 0; i < 2; i++) { snprintf(s, sizeof s, "pizzeria_stella%d", i); star[i] = pic(s); snprintf(s, sizeof s, "pizzeria_stellona%d", i); bigstar[i] = pic(s); }
    for (int i = 0; i < NOBJ; i++) { snprintf(s, sizeof s, "pizzeria_o_%s", OBJ[i].file); obj[i] = pic(s); }
    board = pic("pizzeria_tagliere"); board1 = pic("pizzeria_tagliere1"); plate = pic("pizzeria_piatto"); table = pic("pizzeria_tavolo"); tray = pic("pizzeria_vassoio");
    sala = pic("pizzeria_sala"); banco = pic("pizzeria_banco"); cloud = pic("pizzeria_nuvola"); chef = pic("pizzeria_cuoco"); panel = pic("pizzeria_pannello"); bg_plain = pic("bg_plain");
    box_c[0] = pic("pizzeria_scatola"); box_c[1] = pic("pizzeria_scatola_h"); box_ap = pic("pizzeria_scatola_ap"); box_ok = pic("pizzeria_scatola_ok");
    coin = pic("pizzeria_moneta"); bigcoin = pic("pizzeria_moneta_g"); room = pic("pizzeria_locale"); clock_p = pic("pizzeria_orologio");
    load_all();
    printf("pizzeria ready after %u ms\n", SDL_GetTicks()); fflush(stdout);
    draw();
    int sec = 0;
    for (;;) {
        SDL_Event ev;
        int again = 0, enter = mode == PLAY && enter_at, wait = mv.on || enter ? 20 : next_at || (mode == PLAY && day == RUSH) || toast_end ? 100 : 1000;
        if (SDL_WaitEventTimeout(&ev, wait)) do switch (ev.type) {
            case SDL_QUIT: close_day(); save_all(); return 0;
            case SDL_WINDOWEVENT: again = 1; break;
            case SDL_KEYDOWN: if (!key(&ev.key)) return 0; again = 1; break;
            case SDL_MOUSEMOTION: { int h = at(ev.motion.x, ev.motion.y); if (h != hover) { hover = h; again = 1; } break; }
            case SDL_MOUSEBUTTONDOWN:
                if (ev.button.button != SDL_BUTTON_LEFT) break;
                if (!click(ev.button.x, ev.button.y)) return 0;
                draw();                         /* a new screen has new buttons */
                { int h = at(ev.button.x, ev.button.y); again = h != hover; hover = h; }
                break;
        } while (SDL_PollEvent(&ev));
        Uint32 t = SDL_GetTicks();
        if (toast_end && t >= toast_end) { toast_end = 0; again = 1; }
        if (mode == PLAY && day == RUSH) {
            if (t >= rush_end && state != RIGHT) { finish(); again = 1; }
            else if (next_at && t >= next_at) { if (t >= rush_end) finish(); else go_on(); again = 1; }
            int n = (int)((rush_end - t) / 1000);
            if (mode == PLAY && n != sec && !again) { sec = n; draw_clock(); SDL_UpdateWindowSurfaceRects(win, &(SDL_Rect){540, 8, 160, 48}, 1); }
        }
        int moved = mv.on;
        if (mv.on && t - mv.t0 >= MOVE_MS) mv.on = 0;
        if (again) draw();
        else if (moved) {                       /* only the table; its buttons do not change */
            int keep = nitems;
            if ((scr = SDL_GetWindowSurface(win))) { draw_table(); nitems = keep; SDL_UpdateWindowSurfaceRects(win, &(SDL_Rect){TX, TY, TW, TH}, 1); }
            if (times) { printf("table: %u ms\n", SDL_GetTicks() - t); fflush(stdout); }
        }
        if (mode == PLAY && enter_at && (scr = SDL_GetWindowSurface(win))) {       /* the customer comes in from the left */
            double q = (t - enter_at) / 260.0;
            if (q >= 1) enter_at = 0;
            draw_person(q >= 1 ? 0 : (int)(-190 * (1 - q) * (1 - q)));
            SDL_UpdateWindowSurfaceRects(win, &(SDL_Rect){0, 62, 194, 352}, 1);
        }
    }
}
