/* Memoria: pairs of cards (pictures, sums, flags), alone, against the robot Bip or two people, and a sequence of lights and sounds. */
#include "kit.h"
#include "premi.h"
#include "comune.h"
#include "art/mondo_dati.h"

#define GX 20                                   /* the table with the cards */
#define GY 68
#define GW 560
#define GH 402
#define PX 600                                  /* the panel */
#define PW 184
#define MAXC 30
#define RATE 22050

enum { MENU, PAIRS, LIGHTS, END };
enum { FIGURE, SUMS, FLAGS, ECHO, NKIND };
enum { ALONE, BIP, TWO };
enum { K_BACK, K_KIND, K_SIZE, K_WITH, K_START, K_GOON, K_CARD, K_PAD, K_AGAIN, K_MENU };
enum { FIRST, SECOND, LOOK };                   /* choosing the first card, the second, both are open */
enum { SHOWING, REPEAT, PAUSE };                /* the sequence: listen, repeat, a moment of rest */

typedef struct { SDL_Rect r; int kind, arg; } Item;
typedef struct { short id; Uint8 side, open, owner, seen; char s[24]; } Card;     /* side 1 = result or name; owner 0 = still on the table, 1 or 2 = taken; seen = Bip remembers it */

static const char *KNAME[NKIND] = {"Figure", "Conti", "Bandiere", "Luci e suoni"}, *SNAME[3] = {"Facile", "Medio", "Difficile"}, *WNAME[3] = {"Da solo", "Contro Bip", "Contro un amico"};
static const int COLS[3] = {4, 5, 6}, ROWS[3] = {3, 4, 5}, PCOLS[3] = {2, 3, 3}, PADS[3] = {4, 6, 9};
static const char *PIC[15] = {"albero", "auto", "casa", "corona", "cuore", "faccina", "farfalla", "fiore", "gatto", "nuvola", "pesce", "pianeta", "razzo", "sole", "stella"};
static const Uint32 PADC[9] = {0xf04438, 0x2f9be8, 0x3fb85f, 0xffb21e, 0x9a5cf5, 0xff7ac0, 0x21b8b0, 0xff8a2b, 0xb7e04a};
static const SDL_Color YELLOW = {255, 212, 92, 255};

static SDL_Surface *plain, *home[2], *back[2], *star[2], *figure[15], *fig[15], *mini[4], *flags, *bip[4], *moonpic;
static TTF_Font *f36;
static Item items[60];
static int nitems, hover = -1, mode, cur = -1;
/* kept between uses, with the game that was left */
static struct {
    char mark[8];
    int kind, size, with;                       /* the choice in the menu */
    int playing, gkind, gsize, gwith;           /* the game on the table */
    int phase, turn, tries, found[2], a, b;
    Card c[MAXC];
    int best[3][3], bestseq[3], wins;
} k = {.mark = "MEMORI1"};
static int ncards, newbest, ending;             /* ending: what the last page tells: 0 alone, 1 or 2 the winner, 3 nobody, 4 lights */
static char info[160];
static Uint32 due;                              /* when the next thing happens by itself (0 = never) */
static struct { int on, card, to; Uint32 t; } turnover[2];
static int seq[100], nseq, at_seq, lives, lit = -1, sphase, lsize;       /* the lights keep their own size: a game of pairs may be waiting */

/* ---------------------------------------------------------------- saving */
static void path(char *p, size_t n) { const char *h = getenv("HOME"); snprintf(p, n, "%s/.memoria", h ? h : "/tmp"); }
static void load(void)
{
    char p[700];
    typeof(k) t;
    path(p, sizeof p);
    FILE *f = fopen(p, "rb");
    if (!f) return;
    int ok = fread(&t, sizeof t, 1, f) == 1 && !memcmp(t.mark, k.mark, 8) && (unsigned)t.kind < NKIND && (unsigned)t.size < 3 && (unsigned)t.with < 3;
    fclose(f);
    if (!ok) return;
    if (t.playing) {
        ok = (unsigned)t.gkind < ECHO && (unsigned)t.gsize < 3 && (unsigned)t.gwith < 3 && (unsigned)t.turn < 2 && t.tries >= 0;
        for (int i = 0; ok && i < MAXC; i++) {
            Card *c = &t.c[i];
            ok = c->id >= 0 && c->id <= (t.gkind == FLAGS ? NC : t.gkind == FIGURE ? 14 : 9999) && c->owner < 3;
            c->s[sizeof c->s - 1] = 0;
        }
        int nc = ok ? COLS[t.gsize] * ROWS[t.gsize] : 0;        /* a damaged file has any size */
        if (ok && (t.phase == LOOK || t.phase == SECOND)) ok = t.a >= 0 && t.a < nc && (t.phase == SECOND || (t.b >= 0 && t.b < nc && t.b != t.a));
        if (!ok) t.playing = 0;
    }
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

/* ---------------------------------------------------------------- sound */
static void note(double hz, int ms, int fresh)  /* fresh = stop what still sounds */
{
    static SDL_AudioDeviceID dev;
    static int tried;
    static Sint16 w[RATE];
    if (!tried) {
        SDL_AudioSpec s = {.freq = RATE, .format = AUDIO_S16SYS, .channels = 1, .samples = 512};
        tried = 1;
        if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) dev = SDL_OpenAudioDevice(NULL, 0, &s, NULL, 0);
        if (dev) SDL_PauseAudioDevice(dev, 0); else fprintf(stderr, "sound: %s\n", SDL_GetError());
    }
    if (!dev) return;
    int n = SDL_min(RATE, RATE * ms / 1000);
    for (int i = 0; i < n; i++) {
        double t = (double)i / RATE, e = SDL_min(1.0, i / 120.0) * SDL_min(1.0, (n - i) / 400.0) * exp(-t * 3.2);
        w[i] = (Sint16)(8500 * e * (sin(2 * M_PI * hz * t) + .35 * sin(4 * M_PI * hz * t) + .12 * sin(6 * M_PI * hz * t)));
    }
    if (fresh) SDL_ClearQueuedAudio(dev);
    SDL_QueueAudio(dev, w, (Uint32)n * 2);
}
static void pad_sound(int p) { static const double HZ[9] = {261.6, 329.6, 392.0, 440.0, 523.3, 587.3, 659.3, 784.0, 880.0}; note(HZ[p], 420, 1); }
static void good_sound(void) { note(523.3, 110, 1); note(784.0, 260, 0); }
static void bad_sound(void) { note(196.0, 180, 1); note(164.8, 320, 0); }
static void win_sound(void) { note(523.3, 130, 1); note(659.3, 130, 0); note(784.0, 130, 0); note(1046.5, 420, 0); }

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
static void centred(SDL_Surface *s, int x, int y) { put(s, scr, x - s->w / 2, y - s->h / 2); }
static void header(const char *s, int inside)
{
    put((inside ? back : home)[is_hover()], scr, 12, 2);
    add(K_BACK, 0, (SDL_Rect){20, 10, 118, 44});
    text(f28, s, 204, 14, WHITE, 0, 420);
}
static void flag(int i, int cx, int cy) { SDL_BlitSurface(flags, &(SDL_Rect){(i - 1) % 14 * 72, (i - 1) / 14 * 54, 72, 54}, scr, &(SDL_Rect){cx - 36, cy - 27, 0, 0}); }

/* ---------------------------------------------------------------- the cards */
static SDL_Rect place(int i)
{
    int c = COLS[k.gsize], r = ROWS[k.gsize], w = GW / c, h = GH / r;
    return (SDL_Rect){GX + i % c * w + 4, GY + i / c * h + 4, w - 8, h - 8};
}
static void draw_card(int i, double wide, int face)     /* wide 0..1: how much it is turned towards us */
{
    SDL_Rect r = place(i);
    Card *c = &k.c[i];
    int w = SDL_max(4, (int)(r.w * wide)), x = r.x + (r.w - w) / 2, cx = r.x + r.w / 2, cy = r.y + r.h / 2, ring = cur == i;
    SDL_Rect all = {r.x - 4, r.y - 4, r.w + 8, r.h + 8};
    SDL_BlitSurface(plain, &all, scr, &(SDL_Rect){all.x, all.y, 0, 0});
    if (c->owner && !c->open) { if (ring) rbox(r.x, r.y, r.w, r.h, 14, MAUVE); return; }
    if (ring) rbox(x - 4, r.y - 4, w + 8, r.h + 8, 16, SUN);
    if (!face) {
        rbox(x, r.y, w, r.h, 13, is_hover() && k.phase != LOOK && !ring ? 0xb48ae0 : 0x9366c4);
        if (w > 16) rbox(x + 4, r.y + 4, w - 8, r.h - 8, 10, PLUM);
        if (wide > .8) centred(moonpic, cx, cy);
        return;
    }
    rbox(x, r.y, w, r.h, 13, c->owner == 1 ? 0xd9f5e0 : c->owner == 2 ? 0xffe9c9 : 0xffffff);
    if (wide < .8) return;
    if (k.gkind == FIGURE) centred(fig[c->id], cx, cy);
    else if (k.gkind == FLAGS && !c->side) { box(scr, (SDL_Rect){cx - 37, cy - 28, 74, 56}, 0xb9a6d3); flag(c->id, cx, cy); }
    else {
        TTF_Font *f = k.gkind == SUMS ? k.gsize ? f20 : f28 : k.gsize == 0 ? f20 : k.gsize == 1 ? f16 : f15;
        text(f, c->s, cx, cy - TTF_FontHeight(f) / 2, DARK, 1, 0);
    }
}
static void draw_now(int i)                     /* as it is at this moment, maybe half turned */
{
    for (int j = 0; j < 2; j++) if (turnover[j].on && turnover[j].card == i) {
        double p = SDL_min(1.0, (SDL_GetTicks() - turnover[j].t) / 200.0);
        draw_card(i, fabs(cos(M_PI * p)), p >= .5 ? turnover[j].to : !turnover[j].to);
        return;
    }
    draw_card(i, 1, k.c[i].open);
}
static int width(TTF_Font *f, const char *s) { int w = 0; TTF_SizeUTF8(f, s, &w, NULL); return w; }
static void deal(void)
{
    static const char *KNOWN[2] = {"ITA FRA DEU ESP GBR GRC CHE JPN BRA CHN CAN USA", "PRT AUT BEL NLD SWE NOR DNK FIN IRL POL TUR ARG MEX IND AUS EGY MAR ZAF KOR HRV UKR"};
    int pool[NC + 15], np = 0, pairs = COLS[k.gsize] * ROWS[k.gsize] / 2;
    Card deck[MAXC];
    memset(deck, 0, sizeof deck);
    if (k.gkind == FIGURE) for (int i = 0; i < 15; i++) pool[np++] = i;
    if (k.gkind == FLAGS) for (int i = 1; i <= NC; i++) {
        if (width(k.gsize == 0 ? f20 : k.gsize == 1 ? f16 : f15, CO[i].name) > place(0).w - 8 || strlen(CO[i].name) > 22) continue;
        if (!strcmp(CO[i].code, "TCD") || !strcmp(CO[i].code, "MCO") || !strcmp(CO[i].code, "LUX")) continue;     /* the same flags as Romania, Indonesia and the Netherlands */
        if (k.gsize == 2 || strstr(KNOWN[0], CO[i].code) || (k.gsize && strstr(KNOWN[1], CO[i].code))) pool[np++] = i;
    }
    for (int i = 0; i < pairs; i++) {
        Card *a = &deck[2 * i], *b = a + 1;
        if (k.gkind == SUMS) {
            int x, y, r, again;
            do {
                again = 0;
                if (k.gsize == 0) { x = 2 + rand() % 9; y = 2 + rand() % 9; r = x + y; snprintf(a->s, sizeof a->s, "%d + %d", x, y); }
                else if (k.gsize == 1 || i % 3) { x = 2 + rand() % 8; y = 3 + rand() % 7; r = x * y; snprintf(a->s, sizeof a->s, "%d × %d", x, y); }
                else { y = 2 + rand() % 8; r = 11 + rand() % 9; x = r * y; snprintf(a->s, sizeof a->s, "%d : %d", x, y); }
                for (int j = 0; j < i; j++) again |= deck[2 * j].id == r;
            } while (again);
            a->id = b->id = (short)r;
            snprintf(b->s, sizeof b->s, "%d", r);
        } else {
            int j = rand() % np, id = pool[j];
            pool[j] = pool[--np];
            a->id = b->id = (short)id;
            if (k.gkind == FLAGS) snprintf(b->s, sizeof b->s, "%s", CO[id].name);
        }
        b->side = 1;
    }
    for (int i = 2 * pairs - 1; i > 0; i--) { int j = rand() % (i + 1); Card t = deck[i]; deck[i] = deck[j]; deck[j] = t; }
    memcpy(k.c, deck, sizeof deck);
}
static void ready_table(void)
{
    ncards = COLS[k.gsize] * ROWS[k.gsize];
    SDL_Rect r = place(0);
    for (int i = 0; i < 15; i++) { SDL_FreeSurface(fig[i]); fig[i] = smaller(figure[i], r.w - 16, r.h - 10); }
    turnover[0].on = turnover[1].on = 0;
    due = 0; cur = -1; hover = -1; *info = 0; mode = PAIRS;
}
static void your_turn(void)
{
    k.phase = FIRST; k.a = k.b = -1;
    due = k.gwith == BIP && k.turn ? SDL_GetTicks() + 900 : 0;
    if (!*info) snprintf(info, sizeof info, "%s", k.gwith == ALONE ? "Gira due carte: devono andare insieme." : k.gwith == BIP ? k.turn ? "Tocca a me…" : "Tocca a te!" : k.turn ? "Tocca al giocatore 2" : "Tocca al giocatore 1");
}
static void start_pairs(void)
{
    k.gkind = k.kind; k.gsize = k.size; k.gwith = k.with;
    k.turn = k.tries = k.found[0] = k.found[1] = 0; k.playing = 1;
    deal();
    ready_table();
    your_turn();
    store();
}
static void flip(int i, int to)
{
    int j = turnover[0].on ? 1 : 0;
    k.c[i].open = (Uint8)to;
    turnover[j].on = 1; turnover[j].card = i; turnover[j].to = to; turnover[j].t = SDL_GetTicks();
}
static void open_card(int i)
{
    if (k.phase == LOOK || i < 0 || i >= ncards || k.c[i].open || k.c[i].owner) return;
    flip(i, 1);
    static const int GOOD[3] = {55, 70, 82};    /* how often Bip keeps a card in mind */
    if (rand() % 100 < GOOD[k.gsize]) k.c[i].seen = 1;
    if (k.phase == FIRST) { k.a = i; k.phase = SECOND; *info = 0; if (due) due = SDL_GetTicks() + 1000; return; }
    k.b = i; k.phase = LOOK; k.tries++;
    int ok = k.c[k.a].id == k.c[k.b].id;
    if (ok) good_sound();
    if (k.gwith == ALONE) snprintf(info, sizeof info, "%s", ok ? "Trovate!" : "Non vanno insieme. Ricordale!");
    else if (k.gwith == BIP) snprintf(info, sizeof info, "%s", ok ? k.turn ? "Le ho trovate! Gioco ancora." : "Bravo! Giochi ancora." : k.turn ? "Peccato, non le ricordavo." : "Non vanno insieme.");
    else snprintf(info, sizeof info, "%s", ok ? "Trovate! Gioca ancora." : "Non vanno insieme.");
    due = SDL_GetTicks() + (ok ? 900 : 1700);
}
static void close_cards(void)
{
    int ok = k.c[k.a].id == k.c[k.b].id;
    if (ok) {
        k.c[k.a].owner = k.c[k.b].owner = (Uint8)(k.turn + 1);
        k.c[k.a].open = k.c[k.b].open = 0;
        k.found[k.turn]++;
    } else { flip(k.a, 0); flip(k.b, 0); if (k.gwith != ALONE) k.turn = !k.turn; }
    if (k.found[0] + k.found[1] == ncards / 2) {
        int *b = &k.best[k.gkind][k.gsize];
        k.playing = 0; due = 0; newbest = 0;
        turnover[0].on = turnover[1].on = 0;
        if (k.gwith == ALONE) { ending = 0; if (!*b || k.tries < *b) { *b = k.tries; newbest = 1; } }
        else { ending = k.found[0] > k.found[1] ? 1 : k.found[0] < k.found[1] ? 2 : 3; if (k.gwith == BIP && ending == 1) k.wins++; }
        if (k.gwith == BIP && ending == 2) bad_sound(); else win_sound();
        fatto_bene("memoria", k.gsize == 2);
        mode = END; hover = cur = -1;
    } else { *info = 0; your_turn(); }
    store();
}
/* leaving in the middle of a turn: a look is a look, the turn counts and ends */
static void settle(void)
{
    if (!k.playing) return;
    if (k.phase == LOOK) close_cards();
    else if (k.phase == SECOND) { k.tries++; k.c[k.a].open = 0; if (k.gwith != ALONE) k.turn = !k.turn; k.phase = FIRST; k.a = k.b = -1; }
}
static void go_on(void)                         /* the game that was left */
{
    ready_table();
    settle();
    if (!k.playing) return;
    for (int i = 0; i < ncards; i++) k.c[i].open = 0;
    turnover[0].on = turnover[1].on = 0;
    k.kind = k.gkind; k.size = k.gsize; k.with = k.gwith;
    your_turn();
}
static void bip_plays(void)
{
    int pool[MAXC], n = 0, pick = -1;
    if (k.phase == SECOND) {
        for (int i = 0; i < ncards; i++) if (i != k.a && !k.c[i].owner && k.c[i].seen && k.c[i].id == k.c[k.a].id) pick = i;
    } else for (int i = 0; i < ncards && pick < 0; i++) for (int j = i + 1; j < ncards; j++)
        if (!k.c[i].owner && !k.c[j].owner && k.c[i].seen && k.c[j].seen && k.c[i].id == k.c[j].id) pick = i;
    for (int all = 0; all < 2 && pick < 0; all++) {         /* else a card that it does not remember */
        for (int i = n = 0; i < ncards; i++) if (i != (k.phase == SECOND ? k.a : -1) && !k.c[i].owner && (all || !k.c[i].seen)) pool[n++] = i;
        if (n) pick = pool[rand() % n];
    }
    open_card(pick);
}

/* ---------------------------------------------------------------- lights and sounds */
static SDL_Rect pad_place(int i)
{
    int c = PCOLS[lsize], r = PADS[lsize] / c, w = c == 2 ? 190 : 172, h = r == 3 ? 128 : 190;
    return (SDL_Rect){GX + (GW - c * w) / 2 + i % c * w + 6, GY + (GH - r * h) / 2 + i / c * h + 6, w - 12, h - 12};
}
static void draw_pad(int i)
{
    SDL_Rect r = pad_place(i);
    Uint32 c = PADC[i], dim = mix(NIGHT, c, 130) & 0xffffff;
    SDL_Rect all = {r.x - 5, r.y - 5, r.w + 10, r.h + 10};
    SDL_BlitSurface(plain, &all, scr, &(SDL_Rect){all.x, all.y, 0, 0});
    if (lit == i || cur == i) rbox(r.x - 5, r.y - 5, r.w + 10, r.h + 10, 27, lit == i ? 0xffffff : SUN);
    rbox(r.x, r.y, r.w, r.h, 22, lit == i ? mix(c, 0xffffff, 60) & 0xffffff : dim);
    char s[2] = {(char)('1' + i), 0};
    text(f20, s, r.x + 16, r.y + 10, lit == i ? DARK : WHITE, 0, 0);
}
static int step_time(void) { return SDL_max(330, 620 - nseq * 18); }
static void show_sequence(void) { sphase = SHOWING; at_seq = 0; lit = -1; due = SDL_GetTicks() + 700; snprintf(info, sizeof info, "Guarda e ascolta…"); }
static void start_lights(void)
{
    lsize = k.size;
    mode = LIGHTS; cur = hover = -1; lives = 2; nseq = 0;
    seq[nseq++] = rand() % PADS[lsize];
    show_sequence();
}
static void end_lights(void)
{
    int done = nseq - 1, *b = &k.bestseq[lsize];
    newbest = done > *b;
    if (newbest) *b = done;
    if (done) fatto_bene("memoria", done >= 8);
    ending = 4; mode = END; hover = cur = lit = -1; due = 0;
    store();
}
static void hit(int p)
{
    if (sphase != REPEAT || p < 0 || p >= PADS[lsize]) return;
    lit = p;
    if (p == seq[at_seq]) {
        pad_sound(p);
        if (++at_seq == nseq) {
            sphase = PAUSE; at_seq = 0;
            snprintf(info, sizeof info, nseq == 1 ? "Giusto! Adesso una in più." : nseq % 5 ? "Giusto!" : "Che memoria! %d di fila!", nseq);
            if (nseq < (int)SDL_arraysize(seq)) { int old = seq[nseq - 1], z; do z = rand() % PADS[lsize]; while (nseq > 1 && z == old && seq[nseq - 2] == old); seq[nseq++] = z; }
        }
        due = SDL_GetTicks() + (sphase == PAUSE ? 1000 : 300);
        return;
    }
    bad_sound();
    sphase = PAUSE; at_seq = 1;                 /* 1 = a mistake */
    lives--;
    snprintf(info, sizeof info, "%s", lives ? "Non era questa. Riguarda bene, hai ancora un cuore!" : "Non era questa.");
    due = SDL_GetTicks() + 1500;
}
static void lights_tick(void)
{
    Uint32 t = SDL_GetTicks();
    if (sphase == REPEAT) { lit = -1; due = 0; }
    else if (sphase == PAUSE) { if (!lives) { end_lights(); return; } show_sequence(); }
    else if (lit >= 0) { lit = -1; due = t + 130; if (++at_seq >= nseq) { sphase = REPEAT; at_seq = 0; due = 0; snprintf(info, sizeof info, nseq == 1 ? "Tocca a te: premi quella luce." : "Tocca a te: ripeti le %d luci.", nseq); } }
    else { lit = seq[at_seq]; pad_sound(lit); due = t + (Uint32)step_time(); }
}

/* ---------------------------------------------------------------- drawing */
static void small_card(int x, int y, const char *s, SDL_Surface *p, int f)
{
    rbox(x, y, 62, 54, 9, 0xffffff);
    if (p) centred(p, x + 31, y + 27);
    else if (f) SDL_BlitScaled(flags, &(SDL_Rect){(f - 1) % 14 * 72, (f - 1) / 14 * 54, 72, 54}, scr, &(SDL_Rect){x + 7, y + 9, 48, 36});
    else text(width(f18, s) > 56 ? f15 : f18, s, x + 31, y + 27 - TTF_FontHeight(width(f18, s) > 56 ? f15 : f18) / 2, DARK, 1, 0);
}
static void draw_menu(void)
{
    static const char *UNDER[NKIND] = {"due uguali", "il conto e il risultato", "la bandiera e il Paese", "ripeti la sequenza"};
    static int it;
    char s[120];
    for (int i = 1; !it && i <= NC; i++) if (!strcmp(CO[i].code, "ITA")) it = i;
    put(plain, scr, 0, 0);
    nitems = 0;
    header("Memoria", 0);
    for (int i = 0; i < NKIND; i++) {
        int x = 24 + i * 191, y = 70, on = i == k.kind;
        if (on || is_hover()) rbox(x - 4, y - 4, 187, 158, 24, on ? SUN : MAUVE);
        rbox(x, y, 179, 150, 20, on ? MAUVE : PLUM);
        if (i == FIGURE) { small_card(x + 22, y + 18, "", mini[0], 0); small_card(x + 95, y + 18, "", mini[0], 0); }
        if (i == SUMS) { small_card(x + 22, y + 18, "3 × 4", NULL, 0); small_card(x + 95, y + 18, "12", NULL, 0); }
        if (i == FLAGS) { small_card(x + 22, y + 18, "", NULL, it); small_card(x + 95, y + 18, "Italia", NULL, 0); }
        if (i == ECHO) for (int j = 0; j < 4; j++) rbox(x + 24 + j * 34, y + 30, 29, 29, 8, PADC[j]);
        text(f20, KNAME[i], x + 89, y + 88, WHITE, 1, 170);
        text(f15, UNDER[i], x + 89, y + 116, on ? WHITE : LILAC, 1, 172);
        add(K_KIND, i, (SDL_Rect){x, y, 179, 150});
    }
    for (int i = 0; i < 3; i++) pill(28 + i * 254, 242, 236, 46, SNAME[i], K_SIZE, i, i == k.size ? SUN : PLUM, i == k.size ? DARK : WHITE);
    if (k.kind != ECHO) for (int i = 0; i < 3; i++) pill(146 + i * 172, 306, 164, 40, WNAME[i], K_WITH, i, i == k.with ? 0xffffff : PLUM, i == k.with ? DARK : WHITE);
    else { snprintf(s, sizeof s, "%d luci. Ogni volta ce n’è una in più da ricordare.", PADS[k.size]); text(f16, s, W / 2, 316, WHITE, 1, 0); }
    int b = k.kind == ECHO ? k.bestseq[k.size] : k.best[k.kind][k.size];
    if (k.kind == ECHO) snprintf(s, sizeof s, b ? "Il tuo record: %d di fila" : "Qui non hai ancora un record", b);
    else if (k.with == ALONE) snprintf(s, sizeof s, b ? "Il tuo record: %d tentativi per %d coppie" : "Qui non hai ancora un record", b, COLS[k.size] * ROWS[k.size] / 2);
    else if (k.with == BIP) snprintf(s, sizeof s, k.wins == 1 ? "Hai battuto Bip una volta" : k.wins ? "Hai battuto Bip %d volte" : "Non hai ancora battuto Bip", k.wins);
    else snprintf(s, sizeof s, "Una volta per uno, sullo stesso computer. Chi trova una coppia gioca ancora.");
    text(f16, s, W / 2, 366, LILAC, 1, 0);
    if (k.playing && k.kind != ECHO) { pill(190, 404, 200, 48, "Nuova partita", K_START, 0, 0xffffff, DARK); pill(410, 404, 200, 48, "Continua", K_GOON, 0, SUN, DARK); }
    else pill(300, 404, 200, 48, "Gioca", K_START, 0, SUN, DARK);
}
static void score(int y, const char *who, int n, int on, Uint32 c)
{
    char s[12];
    if (on) rbox(PX - 3, y - 3, PW + 6, 66, 19, SUN);
    rbox(PX, y, PW, 60, 16, on ? MAUVE : PLUM);
    rbox(PX + 12, y + 18, 24, 24, 7, c);
    text(f18, who, PX + 46, y + 19, WHITE, 0, 84);
    snprintf(s, sizeof s, "%d", n);
    text(f28, s, PX + PW - 16, y + 13, WHITE, 2, 0);
}
static void draw_info(int y, int h) { rbox(PX, y, PW, h, 16, NIGHT); para(f16, info, PX + 14, y + 12, PW - 24, 21, WHITE); }
static void draw_pairs(void)
{
    char s[60];
    put(plain, scr, 0, 0);
    nitems = 0;
    header(KNAME[k.gkind], 1);
    snprintf(s, sizeof s, "Coppie: %d di %d", k.found[0] + k.found[1], ncards / 2);
    text(f20, s, 780, 20, WHITE, 2, 0);
    for (int i = 0; i < ncards; i++) {
        draw_now(i);
        if (!k.c[i].open && !k.c[i].owner) add(K_CARD, i, place(i));
    }
    if (k.gwith == ALONE) {
        rbox(PX, 76, PW, 112, 18, PLUM);
        text(f16, "Tentativi", PX + PW / 2, 90, LILAC, 1, 0);
        snprintf(s, sizeof s, "%d", k.tries);
        text(f36, s, PX + PW / 2, 112, WHITE, 1, 0);
        if (k.best[k.gkind][k.gsize]) { snprintf(s, sizeof s, "Record: %d", k.best[k.gkind][k.gsize]); text(f15, s, PX + PW / 2, 160, LILAC, 1, 0); }
        draw_info(204, 110);
    } else {
        score(76, k.gwith == BIP ? "Tu" : "Gioc. 1", k.found[0], !k.turn, 0x6fd38b);
        score(148, k.gwith == BIP ? "Bip" : "Gioc. 2", k.found[1], k.turn, 0xffb04a);
        if (k.gwith == BIP) centred(bip[k.phase == LOOK && k.turn && k.c[k.a].id == k.c[k.b].id ? 2 : k.turn ? 1 : 0], PX + PW / 2, 262);
        draw_info(k.gwith == BIP ? 314 : 224, 84);
    }
    pill(PX, 424, PW, 40, "Ricomincia", K_AGAIN, 0, 0xffffff, DARK);
}
static void heart(int x, int y, Uint32 c) { disc(scr, x - 6, y, 7, c); disc(scr, x + 6, y, 7, c); for (int i = 0; i < 14; i++) box(scr, (SDL_Rect){x - 13 + i, y + 2 + i, 27 - 2 * i, 1}, c); }
static void draw_lights(void)
{
    char s[60];
    put(plain, scr, 0, 0);
    nitems = 0;
    header(KNAME[ECHO], 1);
    for (int i = 0; i < PADS[lsize]; i++) { draw_pad(i); add(K_PAD, i, pad_place(i)); }
    rbox(PX, 76, PW, 112, 18, PLUM);
    text(f16, "Di fila", PX + PW / 2, 90, LILAC, 1, 0);
    snprintf(s, sizeof s, "%d", nseq - 1);
    text(f36, s, PX + PW / 2, 112, WHITE, 1, 0);
    if (k.bestseq[lsize]) { snprintf(s, sizeof s, "Record: %d", k.bestseq[lsize]); text(f15, s, PX + PW / 2, 160, LILAC, 1, 0); }
    draw_info(204, 110);
    for (int i = 0; i < 2; i++) heart(PX + PW / 2 - 20 + i * 40, 340, i < lives ? 0xff5d7a : MAUVE);
    if (sphase == REPEAT) for (int i = 0; i < SDL_min(nseq, 20); i++) disc(scr, PX + 14 + i % 10 * 17, 376 + i / 10 * 18, 5, i < at_seq ? SUN : MAUVE);
    pill(PX, 424, PW, 40, "Ricomincia", K_AGAIN, 0, 0xffffff, DARK);
}
static void draw_end(void)
{
    char s[120];
    const char *t;
    int pairs = COLS[k.gsize] * ROWS[k.gsize] / 2, n = ending == 4 ? (nseq > 10 ? 3 : nseq > 7 ? 2 : nseq > 4) : k.tries * 10 <= pairs * 17 ? 3 : k.tries * 10 <= pairs * 24 ? 2 : 1;
    put(plain, scr, 0, 0);
    nitems = 0;
    header("Memoria", 1);
    rbox(150, 80, 500, 376, 26, PLUM);
    t = ending == 0 ? n == 3 ? "Che memoria!" : n == 2 ? "Molto bene!" : "Tutte trovate!" : ending == 4 ? n == 3 ? "Che memoria!" : n == 2 ? "Molto bene!" : n ? "Bene!" : "Riproviamo?"
        : k.gwith == BIP ? ending == 1 ? "Hai vinto tu!" : ending == 2 ? "Questa volta vince Bip" : "Parità!" : ending == 1 ? "Vince il giocatore 1!" : ending == 2 ? "Vince il giocatore 2!" : "Parità!";
    text(f28, t, W / 2, 98, WHITE, 1, 0);
    if (ending == 0 || ending == 4) for (int i = 0; i < 3; i++) put(star[i < n], scr, W / 2 - 124 + i * 88, 146);
    else if (k.gwith == BIP) centred(bip[ending == 1 ? 3 : ending == 2 ? 2 : 0], W / 2, 190);
    else { centred(fig[3], W / 2, 190); }
    if (ending == 0) snprintf(s, sizeof s, "%d coppie in %d tentativi", pairs, k.tries);
    else if (ending == 4) snprintf(s, sizeof s, "%d di fila", nseq - 1);
    else snprintf(s, sizeof s, "%d a %d", k.found[0], k.found[1]);
    text(f28, s, W / 2, 246, YELLOW, 1, 0);
    text(f16, newbest && (ending == 0 || ending == 4) ? "È il tuo nuovo record!" : "", W / 2, 290, WHITE, 1, 0);
    text(f16, ending == 0 ? n < 3 ? "Un trucco: ripeti a voce bassa dove stanno le carte." : "Le ricordavi quasi tutte." : ending == 4 ? "Un trucco: dai un nome a ogni luce e ripetilo." : k.gwith == BIP ? "Attento: Bip ricorda anche le carte che giri tu." : "Volete la rivincita?", W / 2, 320, LILAC, 1, 0);
    pill(190, 386, 200, 48, "Ancora", K_AGAIN, 0, SUN, DARK);
    pill(410, 386, 200, 48, "Scegli", K_MENU, 0, 0xffffff, DARK);
}
static void draw(void)
{
    if (!(scr = SDL_GetWindowSurface(win))) return;
    Uint32 t = SDL_GetTicks();
    if (mode == MENU) draw_menu(); else if (mode == PAIRS) draw_pairs(); else if (mode == LIGHTS) draw_lights(); else draw_end();
    SDL_UpdateWindowSurface(win);
    if (getenv("EEE_TIMES")) { printf("page %d drawn in %u ms\n", mode, SDL_GetTicks() - t); fflush(stdout); }
}
static void draw_turning(void)                  /* only the cards that are being turned */
{
    SDL_Rect r[2];
    int n = 0, kept = nitems;
    if (!(scr = SDL_GetWindowSurface(win))) return;
    nitems = -2;                                /* no card counts as pointed at */
    for (int i = 0; i < 2; i++) if (turnover[i].on) {
        draw_now(turnover[i].card);
        if (SDL_GetTicks() - turnover[i].t >= 200) { turnover[i].on = 0; draw_now(turnover[i].card); }
        SDL_Rect q = place(turnover[i].card);
        r[n++] = (SDL_Rect){q.x - 4, q.y - 4, q.w + 8, q.h + 8};
    }
    nitems = kept;
    if (n) SDL_UpdateWindowSurfaceRects(win, r, n);
}

/* ---------------------------------------------------------------- input */
static int press(int kind, int arg)
{
    switch (kind) {
    case K_BACK: if (mode == MENU) return 0; if (mode == PAIRS) settle(); mode = MENU; due = 0; lit = -1; turnover[0].on = turnover[1].on = 0; store(); break;
    case K_KIND: k.kind = arg; break;
    case K_SIZE: k.size = arg; break;
    case K_WITH: k.with = arg; break;
    case K_START: if (k.kind == ECHO) start_lights(); else start_pairs(); break;
    case K_AGAIN: if (mode == LIGHTS || (mode == END && ending == 4)) { k.kind = ECHO; k.size = lsize; start_lights(); } else { k.kind = k.gkind; k.size = k.gsize; k.with = k.gwith; start_pairs(); } break;
    case K_GOON: go_on(); break;
    case K_MENU: mode = MENU; break;
    case K_CARD: if (k.gwith != BIP || !k.turn) open_card(arg); return 1;
    case K_PAD: hit(arg); return 1;
    }
    hover = -1;
    return 1;
}
static void walk(int dx, int dy, int cols, int n)
{
    if (cur < 0) { cur = 0; return; }
    int x = (cur % cols + dx + cols) % cols, rows = n / cols, y = (cur / cols + dy + rows) % rows;
    cur = y * cols + x;
}
static int key(SDL_KeyboardEvent *e)
{
    SDL_Keycode s = e->keysym.sym;
    if (kit_key(e)) return 1;
    int enter = !e->repeat && (s == SDLK_RETURN || s == SDLK_KP_ENTER || s == SDLK_SPACE), dx = (s == SDLK_RIGHT) - (s == SDLK_LEFT), dy = (s == SDLK_DOWN) - (s == SDLK_UP);
    if (s == SDLK_ESCAPE) return e->repeat ? 1 : press(K_BACK, 0);
    if (mode == MENU) {
        if (dx) k.kind = (k.kind + dx + NKIND) % NKIND;
        if (dy) k.size = (k.size + dy + 3) % 3;
        if (s == SDLK_TAB) k.with = (k.with + 1) % 3;
        if (enter) press(k.playing && k.kind != ECHO ? K_GOON : K_START, 0);
    } else if (mode == END) { if (enter) press(K_AGAIN, 0); }
    else if (mode == PAIRS) { if (dx || dy) walk(dx, dy, COLS[k.gsize], ncards); else if (enter && cur >= 0) press(K_CARD, cur); }
    else {
        int n = s >= SDLK_KP_1 && s <= SDLK_KP_9 ? s - SDLK_KP_1 : e->keysym.scancode >= SDL_SCANCODE_1 && e->keysym.scancode <= SDL_SCANCODE_9 ? (int)e->keysym.scancode - SDL_SCANCODE_1 : -1;
        if (dx || dy) walk(dx, dy, PCOLS[lsize], PADS[lsize]); else if (n >= 0 && !e->repeat) hit(n); else if (enter && cur >= 0) hit(cur);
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
    }
    return 0;
}
static void help_tips(void)
{
    if (mode == MENU) {
        aiuto_example("esempio_memoria1 esempio_memoria2", "Giochi per allenare la memoria: ricorda dove sono le carte, o in che ordine si accendono le luci.");
        aiuto_item(K_KIND, -1, "Che cosa ricordare:\n@ic_immagine Figure|trova le due uguali\n@ic_piu Conti|un conto e il suo risultato\n@bandiere_ITA Bandiere|la bandiera e il suo Paese\n@ic_musica Luci e suoni|ripeti la sequenza");
        aiuto_item(K_SIZE, -1, "Più è difficile, più cose ci sono da ricordare.");
        aiuto_item(K_WITH, -1, "Con chi giochi:\nDa solo|prova a battere il tuo record\nContro Bip|una volta tu, una volta il robot\nContro un amico|una volta per uno, sullo stesso computer");
        aiuto_item(K_GOON, -1, "Riprende la partita lasciata a metà.");
        aiuto_item(K_START, -1, "Comincia una partita nuova.");
        aiuto_key("Clic", "sceglie");
        aiuto_key("Destra, sinistra", "che cosa ricordare");
        aiuto_key("Su, giù", "quanto è difficile");
        aiuto_key("Tab", "con chi giochi");
        aiuto_key("Invio", "comincia o continua");
        aiuto_key("Esc", "chiude Memoria");
    } else if (mode == PAIRS) {
        aiuto_first("carte");
        aiuto_item(K_CARD, -1, k.gkind == FIGURE ? "Clicca due carte. Se sono uguali restano scoperte, se no si girano di nuovo: ricorda dov’erano!" : k.gkind == SUMS ? "Clicca due carte: un conto e il suo risultato. Se non vanno insieme si girano di nuovo: ricorda dov’erano!" : "Clicca due carte: una bandiera e il suo Paese. Se non vanno insieme si girano di nuovo: ricorda dov’erano!");
        if (k.gwith == ALONE) aiuto_area(PX, 76, PW, 112, "Meno tentativi fai, meglio è. Qui sotto c’è il tuo record.");
        else aiuto_area(PX, 76, PW, 134, "Chi trova una coppia fa un punto e gioca ancora.");
        aiuto_item(K_AGAIN, -1, "Mischia le carte e ricomincia.");
        aiuto_key("Clic", "gira una carta");
        aiuto_key("Frecce", "vanno da una carta all’altra");
        aiuto_key("Invio o Spazio", "gira la carta scelta");
    } else if (mode == LIGHTS) {
        aiuto_first("luci");
        aiuto_say("Le luci si accendono una dopo l’altra. Guarda, ascolta e poi rifallo uguale.");
        aiuto_item(K_PAD, -1, "Clicca le luci nello stesso ordine. Ogni volta ce n’è una in più.");
        aiuto_area(PX, 322, PW, 40, "I cuori sono gli errori che puoi ancora fare.");
        aiuto_item(K_AGAIN, -1, "Ricomincia da una luce sola.");
        aiuto_key("Clic", "accende una luce");
        aiuto_key("1 - 9", "accendono la luce con quel numero");
        aiuto_key("Frecce", "vanno da una luce all’altra");
        aiuto_key("Invio o Spazio", "accende la luce scelta");
    } else {
        aiuto_say("Il risultato migliore resta scritto nel menu.");
        aiuto_key("Invio", "gioca ancora");
    }
}

int main(void)
{
    char s[40];
    kit_start("Memoria");
    aiuto_tell = help_tips; aiuto_cards = my_cards;
    srand((unsigned)time(NULL) ^ (unsigned)getpid() << 8);
    SDL_Surface *b = pic("bg_plain");
    plain = SDL_ConvertSurface(b, scr->format, 0);
    if (!plain) return 1;
    SDL_FreeSurface(b);
    SDL_SetSurfaceBlendMode(plain, SDL_BLENDMODE_NONE);
    f36 = font("Rubik-Bold", 36);
    for (int i = 0; i < 15; i++) { snprintf(s, sizeof s, "s_%s", PIC[i]); b = pic(s); figure[i] = smaller(b, 130, 120); fig[i] = smaller(figure[i], 90, 80); SDL_FreeSurface(b); }
    mini[0] = smaller(figure[8], 50, 46);
    moonpic = smaller(figure[11], 46, 46);
    flags = pic("mondo_bandiere");
    for (int i = 0; i < 4; i++) { snprintf(s, sizeof s, "scacchi_robot0_%d", i); bip[i] = pic(s); }
    home[0] = pic("b_esci"); home[1] = pic("b_esci_f"); back[0] = pic("b_indietro"); back[1] = pic("b_indietro_f");
    star[0] = pic("sistema_stella0"); star[1] = pic("sistema_stella1");
    load();
    printf("memoria ready after %u ms\n", SDL_GetTicks());
    fflush(stdout);
    draw();
    for (;;) {
        SDL_Event ev;
        int again = 0, moving = turnover[0].on || turnover[1].on;
        Uint32 t = SDL_GetTicks();
        int wait = moving ? 15 : due ? SDL_max(1, SDL_min(250, (int)(due - t))) : 500;
        if (SDL_WaitEventTimeout(&ev, wait)) do switch (ev.type) {
            case SDL_QUIT: store(); return 0;
            case SDL_WINDOWEVENT: again = 1; break;
            case SDL_KEYDOWN: if (!key(&ev.key)) { store(); return 0; } again = 1; break;
            case SDL_MOUSEMOTION: { int h = at(ev.motion.x, ev.motion.y); if (cur >= 0) { cur = -1; again = 1; } if (h != hover) { hover = h; again = 1; } break; }
            case SDL_MOUSEBUTTONDOWN: {
                if (ev.button.button != SDL_BUTTON_LEFT) break;
                int i = at(ev.button.x, ev.button.y);
                if (mode == PAIRS && k.phase == LOOK && due && !turnover[0].on && !turnover[1].on && (k.gwith != BIP || !k.turn) && (i < 0 || items[i].kind == K_CARD)) { due = t; break; }     /* seen: go on */
                if (i >= 0 && !press(items[i].kind, items[i].arg)) { store(); return 0; }
                again = 1;
                break; }
        } while (SDL_PollEvent(&ev));
        t = SDL_GetTicks();
        moving = turnover[0].on || turnover[1].on;
        if (due && !moving && SDL_TICKS_PASSED(t, due)) {
            if (mode == LIGHTS) lights_tick();
            else if (mode != PAIRS) due = 0;
            else if (k.phase == LOOK) close_cards();
            else if (k.gwith == BIP && k.turn) bip_plays();
            else due = 0;
            again = 1;
        }
        moving = turnover[0].on || turnover[1].on;
        if (again) {
            draw();
            int x, y;
            SDL_GetMouseState(&x, &y);
            int h = at(x, y);
            if (h != hover) { hover = h; draw(); }
        }
        if (moving) { draw_turning(); if (!turnover[0].on && !turnover[1].on) draw(); }
    }
}
