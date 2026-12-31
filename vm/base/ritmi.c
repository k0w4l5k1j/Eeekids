/* Ritmi: only the drums. A drum kit to play with the mouse or the keys 1-7; what is played can be recorded in a bar of 16 steps that
   goes round, or put together step by step in the grid ("Quadretti"). Challenges: hear a rhythm and build the same one.
   A saved rhythm can be used in Canzoni. */
#include "kit.h"
#include "premi.h"
#include "comune.h"
#include "batteria.h"

#define NS 16                                   /* steps */
#define GX 150
#define GY 122
#define SW 39
#define SH 42
#define NLEV 18
#define MARK "EEERITM1"

enum { KIT_, FREE, EXAMPLES, OPEN, LEVELS, GAME };
enum { K_BACK, K_PLAY, K_SLOW, K_FAST, K_STEP, K_HIT, K_EXAMPLES, K_OPEN, K_NEW, K_SAVE, K_LEVELS, K_PICK, K_FILE, K_PREV, K_NEXT, K_LEVEL, K_LISTEN, K_CHECK, K_WIPE, K_GONEXT, K_REC, K_GRID, K_ANOTHER, K_CHANGE, K_MAKE, K_UNDO, K_REDO };

typedef struct { SDL_Rect r; int kind, arg; } Item;
typedef struct { int tempo; Uint16 on[NI]; } Beat;                             /* bit 0 = the first step */
typedef struct { const char *name; int tempo; const char *p[NI]; } Text;

static const char *NAME[NI] = {"Cassa", "Rullante", "Charleston", "Battimani", "Tom", "Campana", "Piatto"};
static const Uint32 COL[NI] = {0xff5d6e, 0xffb21e, 0x4db8ff, 0xff7ac0, 0x9a7bff, 0x5fd08a, 0xffe27a};
/* order: Cassa, Rullante, Charleston, Battimani, Tom, Campanaccio, Piatto */
static const Text SHOW[8] = {
    {"Rock", 110, {"x.......x.x.....", "....x.......x...", "x.x.x.x.x.x.x.x."}},
    {"Disco", 120, {"x...x...x...x...", "", "..x...x...x...x.", "....x.......x..."}},
    {"Hip hop", 90, {"x..x......x.....", "....x.......x...", "x.x.x.x.x.x.xxx."}},
    {"Samba", 100, {"x..xx..xx..xx..x", "..x..x..x..x..x.", "xxxxxxxxxxxxxxxx", "", "", "x.x.xx.x.xx.x.x."}},
    {"Marcia", 100, {"x...x...x...x...", "x.xxx.x.x.xxxxx.", "", "", "", "", "x..............."}},
    {"Reggae", 80, {"........x.......", "........x.......", "x.x.x.x.x.x.x.x.", "", "..............xx", "...x..x....x..x."}},
    {"Giungla", 105, {"x.....x.x.......", "", "", "", "x.xx..x.x.xx..xx", "x...x...x...x..."}},
    {"Techno", 130, {"x...x...x...x...", "", "..x...x...x...xx", "....x.......x...", "", "...x...x..x....x", "x..............."}},
};
static const Text LEV[NLEV] = {
    {"Il cuore", 80, {"x...x...x...x..."}},
    {"Botta e risposta", 80, {"x.......x.......", "....x.......x..."}},
    {"Il treno", 90, {"x.......x.......", "", "x.x.x.x.x.x.x.x."}},
    {"Applausi", 85, {"x...x...x...x...", "", "", "....x.......x..."}},
    {"Batti le mani", 85, {"x.x.....x.x.....", "", "", "....x.......x..."}},
    {"Il primo rock", 90, {"x.......x.......", "....x.......x...", "x.x.x.x.x.x.x.x."}},
    {"In levare", 100, {"x...x...x...x...", "", "..x...x...x...x."}},
    {"Il doppio passo", 90, {"x.......x.x.....", "....x.......x..."}},
    {"Al pascolo", 90, {"x.......x.......", "", "", "", "", "x..x..x...x.x..."}},
    {"Tamburi lontani", 85, {"x.......x.......", "", "", "", "..x.x.....x.x.xx"}},
    {"Discoteca", 110, {"x...x...x...x...", "....x.......x...", "..x...x...x...x."}},
    {"Passo zoppo", 90, {"x..x....x..x....", "....x.......x..."}},
    {"La parata", 90, {"x...x...x...x...", "x.xxx...x.xxx..."}},
    {"Rock deciso", 100, {"x..x..x.x.x.....", "....x.......x...", "x.x.x.x.x.x.x.x."}},
    {"Isola", 90, {"x.....x.x.....x.", "", "x.x.x.x.x.x.x.x.", "", "", "..x..x....x..x.."}},
    {"Strada di notte", 85, {"x..x......x..x..", "....x.......x...", "x.x.x.x.x.x.xxx.", "", "", "", "x..............."}},
    {"Festa in piazza", 95, {"x..xx..xx..xx..x", "....x.......x.x.", "..x...x...x...x."}},
    {"Il gran finale", 100, {"x.....x.x.x.....", "....x..x.x..x...", "x.x.x.x.x.x.x.x.", "", "............x.xx", "", "x..............."}},
};
enum { WALL = 0x10293c, SLATE = 0x1f4d68, STEEL = 0x35779c };                    /* the colours of this app: a rehearsal room */
static const SDL_Color YELLOW = {255, 212, 92, 255}, SKY = {168, 214, 240, 255};

static TTF_Font *big;
static SDL_Surface *plain, *room, *piece[NI][2], *frog[2], *home[2], *back[2], *star[2];
static Item items[180];
static int nitems, hover = -1, mode, cur = -1, page;
static int demo = -1;                           /* the kit plays this example, not one's own rhythm */
/* without folder and ending */
static const char *short_name(const char *f) { static char n[300]; snprintf(n, sizeof n, "%s", f); nome_corto(n); return n; }
static int only_play;                           /* started by "I miei lavori" with the name of a rhythm: plays it, changes nothing */
static char play_name[80];
static Beat demo_b, base;                       /* base: how one's own rhythm was when it was opened, so nothing to save yet */
static struct { char mark[8]; Beat b; char name[80]; Uint8 stars[NLEV]; } k = {.mark = "RITMI01", .b = {100, {0}}};
static Beat mine, goal;                         /* the challenge: what is being built, what must be found */
static int level, checks, won, hearing, tries;  /* hearing = the goal is playing, not one's own */
static Uint16 bad[NI];
static char info[200];

static Beat *now(void) { return mode == GAME ? &mine : demo >= 0 ? &demo_b : &k.b; }
static int same(const Beat *a, const Beat *b) { return a->tempo == b->tempo && !memcmp(a->on, b->on, sizeof a->on); }
static int empty(const Beat *b) { int n = 0; for (int i = 0; i < NI; i++) n |= b->on[i]; return !n; }
static int dirty(void) { return !empty(&k.b) && !same(&k.b, &base); }
static Beat from_text(const Text *t)
{
    Beat b = {t->tempo, {0}};
    for (int i = 0; i < NI; i++) for (int s = 0; t->p[i] && t->p[i][s] && s < NS; s++) if (t->p[i][s] == 'x') b.on[i] |= (Uint16)(1 << s);
    return b;
}
static int good_beat(const Beat *b) { return b->tempo >= 60 && b->tempo <= 180; }

/* ---------------------------------------------------------------- saving */
static void path(char *p, size_t n) { const char *h = getenv("HOME"); snprintf(p, n, "%s/.ritmi", h ? h : "/tmp"); }
static void load(void)
{
    char p[700];
    typeof(k) t;
    path(p, sizeof p);
    FILE *f = fopen(p, "rb");
    if (!f) return;
    if (fread(&t, sizeof t, 1, f) == 1 && !memcmp(t.mark, k.mark, 8) && good_beat(&t.b)) { k = t; k.name[sizeof k.name - 1] = 0; for (int i = 0; i < NLEV; i++) k.stars[i] = SDL_min(3, k.stars[i]); }
    fclose(f);
}
static void store(void)
{
    char p[700], t[720];
    if (only_play) return;
    path(p, sizeof p);
    snprintf(t, sizeof t, "%s.tmp", p);
    FILE *f = fopen(t, "wb");
    int ok = f && fwrite(&k, sizeof k, 1, f) == 1 && !fflush(f) && !fsync(fileno(f));
    if (f && fclose(f)) ok = 0;
    if (!ok || rename(t, p)) { fprintf(stderr, "saving %s failed\n", p); unlink(t); }
}

static int nhist, nredo;
static void blank(void) { nhist = nredo = 0; memset(&k.b, 0, sizeof k.b); k.b.tempo = 100; k.name[0] = 0; base = k.b; }

/* ---------------------------------------------------------------- sound: the steps are counted in samples, so the time is exact */
static Sint16 *wave[NI + 1];                    /* the last one is the tick that keeps the time while recording */
static int wlen[NI + 1];
static SDL_AudioDeviceID dev;
static struct { int i, at; } voice[14];
static Beat heard = {100, {0}};                              /* what the sound part plays */
static int running, step, left, rounds;         /* samples left in this step; rounds = times it was played whole */
static int rec, before_, skip[NI];              /* recording; steps still to wait; the step where this drum was just played by hand */
static Uint32 struck[NI + 1];                   /* when each drum was last hit, for the picture */
static Uint32 clock_ms;                         /* only without a sound card */

static void strike(int i)
{
    int best = 0;
    for (int v = 0; v < (int)SDL_arraysize(voice); v++) { if (voice[v].i < 0) { best = v; break; } if (voice[v].at > voice[best].at) best = v; }
    voice[best].i = i; voice[best].at = 0; struck[i] = SDL_GetTicks();
}
static void SDLCALL fill(void *u, Uint8 *out, int bytes)
{
    Sint16 *o = (Sint16 *)out;
    (void)u;
    for (int n = bytes / 2; n > 0; n--, o++) {
        if (running && left <= 0) {
            left = RATE * 15 / heard.tempo;     /* four steps make a beat */
            if (before_ > 0) { if (before_-- % 4 == 0) strike(NI); }
            else {
                if (++step >= NS) { step = 0; rounds++; }
                for (int i = 0; i < NI; i++) { if (heard.on[i] >> step & 1 && skip[i] != step) strike(i); skip[i] = -1; }
                if (rec && step % 4 == 0) strike(NI);
            }
        }
        left--;
        int s = 0;
        for (int v = 0; v < (int)SDL_arraysize(voice); v++) if (voice[v].i >= 0) { s += wave[voice[v].i][voice[v].at]; if (++voice[v].at >= wlen[voice[v].i]) voice[v].i = -1; }
        *o = (Sint16)SDL_clamp(s, -32000, 32000);
    }
}
static void make_sounds(void)
{
    for (int i = 0; i < NI; i++) wave[i] = drum_make(i, 9500, &wlen[i]);
    wlen[NI] = RATE / 40;
    if (!(wave[NI] = malloc((size_t)wlen[NI] * 2))) exit(1);
    for (int j = 0; j < wlen[NI]; j++) wave[NI][j] = (Sint16)(5000 * sin(j * 2 * M_PI * 1700 / RATE) * exp(-j / 90.0));
    for (int v = 0; v < (int)SDL_arraysize(voice); v++) voice[v].i = -1;
}
static void lock(void) { if (dev) SDL_LockAudioDevice(dev); }
static void unlock(void) { if (dev) SDL_UnlockAudioDevice(dev); }
static void need_sound(void)
{
    static int tried;
    if (tried) return;
    SDL_AudioSpec s = {.freq = RATE, .format = AUDIO_S16SYS, .channels = 1, .samples = 512, .callback = fill};
    tried = 1;
    make_sounds();
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) dev = SDL_OpenAudioDevice(NULL, 0, &s, NULL, 0);
    if (dev) SDL_PauseAudioDevice(dev, 0); else fprintf(stderr, "sound: %s\n", SDL_GetError());
    clock_ms = SDL_GetTicks();
}
static void heard_changed(void) { lock(); heard = hearing ? goal : *now(); unlock(); }
static void hit(int i)                          /* a stroke by hand; while recording it goes into the nearest step */
{
    need_sound();
    lock();
    strike(i);
    int len = RATE * 15 / heard.tempo, late = len - left - 700, next = late > len / 2, s = -1;       /* 700: what is heard comes a little after it is computed */
    if (rec && running && !before_ && (step >= 0 || next)) s = (step + next) % NS;
    if (s >= 0) { if (next) skip[i] = s; k.b.on[i] |= (Uint16)(1 << s); heard.on[i] = k.b.on[i]; }
    unlock();
}
static void stop(void) { lock(); running = rec = before_ = 0; unlock(); hearing = 0; }
static void start(int whose)
{
    need_sound(); hearing = whose;
    lock(); heard = hearing ? goal : *now(); step = -1; left = rounds = before_ = 0; running = 1;
    for (int i = 0; i < NI; i++) skip[i] = -1;
    unlock();
}
static void silent_clock(void)                  /* without a sound card the steps go on all the same */
{
    static Sint16 trash[RATE / 4];
    Uint32 t = SDL_GetTicks();
    int n = (int)SDL_min(250, t - clock_ms) * RATE / 1000;
    if (dev || !wave[0]) return;
    clock_ms = t;
    fill(NULL, (Uint8 *)trash, n * 2);
}
static void play_example(int i) { if (only_play) { start(0); return; } demo = i; demo_b = from_text(&SHOW[i]); start(0); }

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
    if (is_hover()) { rbox(x - 6, y - 6, w + 12, h + 12, h / 2 + 6, bg_c == SUN ? 0xffffff : SUN); rbox(x - 3, y - 3, w + 6, h + 6, h / 2 + 3, WALL); }
    rbox(x, y, w, h, h / 2, bg_c);
    text(f, s, x + w / 2, y + (h - TTF_FontHeight(f)) / 2, fg, 1, w - 16);
    add(kind, arg, (SDL_Rect){x, y, w, h});
}
static void header(const char *s, int inside)
{
    put((inside ? back : home)[is_hover()], scr, 12, 2);
    add(K_BACK, 0, (SDL_Rect){20, 10, 118, 44});
    text(f28, s, 204, 14, WHITE, 0, 420);
}

/* ---------------------------------------------------------------- drawing */
static int shown_step = -1;                     /* the column that is lit */
static int playing_row(int i) { return shown_step >= 0 && heard.on[i] >> shown_step & 1; }
static SDL_Rect cell(int i, int s) { return (SDL_Rect){GX + s * SW + 2, GY + i * SH + 2, SW - 4, SH - 4}; }
static void draw_cell(int i, int s)
{
    SDL_Rect r = cell(i, s);
    int on = now()->on[i] >> s & 1, lit = s == shown_step, c = cur == i * NS + s;
    box(scr, (SDL_Rect){r.x - 2, r.y - 2, SW, SH}, lit ? 0x7fd0ff : s / 4 % 2 ? 0x173a52 : WALL);
    if (c) rbox(r.x - 2, r.y - 2, r.w + 4, r.h + 4, 11, 0xffffff);
    if (bad[i] >> s & 1) { rbox(r.x, r.y, r.w, r.h, 9, 0xffffff); rbox(r.x + 3, r.y + 3, r.w - 6, r.h - 6, 7, 0xd3203f); return; }
    rbox(r.x, r.y, r.w, r.h, 9, on ? lit && !hearing ? mix(COL[i], 0xffffff, 150) & 0xffffff : COL[i] : is_hover() ? STEEL : s / 4 % 2 ? 0x2a6384 : SLATE);
}
static void draw_label(int i)
{
    int y = GY + i * SH, lit = playing_row(i);
    SDL_Rect r = {8, y, GX - 10, SH};
    SDL_BlitSurface(plain, &r, scr, &(SDL_Rect){r.x, r.y, 0, 0});
    rbox(12, y + 3, GX - 20, SH - 6, 12, lit ? COL[i] : is_hover() ? STEEL : SLATE);
    rbox(20, y + 13, 16, 16, 5, lit ? 0xffffff : COL[i]);
    text(f15, NAME[i], 44, y + 11, lit ? DARK : WHITE, 0, 92);
}
static void draw_grid(void)
{
    for (int i = 0; i < NI; i++) {
        draw_label(i); add(K_HIT, i, (SDL_Rect){12, GY + i * SH + 3, GX - 20, SH - 6});
        for (int s = 0; s < NS; s++) { draw_cell(i, s); add(K_STEP, i * NS + s, (SDL_Rect){GX + s * SW, GY + i * SH, SW, SH}); }
    }
}
static void draw_tempo(int x, int y)
{
    char s[20];
    pill(x, y, 44, 40, "−", K_SLOW, 0, 0xffffff, DARK);
    snprintf(s, sizeof s, "%d", now()->tempo);
    text(f20, s, x + 77, y, WHITE, 1, 0);
    text(f15, "velocità", x + 77, y + 21, SKY, 1, 0);
    pill(x + 110, y, 44, 40, "+", K_FAST, 0, 0xffffff, DARK);
}
static SDL_Surface *b_undo[2], *b_redo[2], *b_new[2], *b_open[2], *b_save[2];
static void ready(SDL_Surface **b, int x, int kd, int on)       /* a ready button of the top bar */
{
    SDL_SetSurfaceAlphaMod(b[0], on ? 255 : 90);
    put(b[on && is_hover()], scr, x - 8, 2);
    if (on) add(kd, 0, (SDL_Rect){x, 10, b[0]->w - 16, 44});
}
static int can_undo(void);
static const char *my_name(const char *none) { static char n[90]; if (!k.name[0]) return none; snprintf(n, sizeof n, "%s.png", k.name); nome_corto(n); return n; }
static void draw_free(void)                     /* the grid, "Quadretti" */
{
    header("", 1);
    text(f18, my_name("Ritmo nuovo"), 204, 21, WHITE, 0, 138);
    ready(b_undo, 348, K_UNDO, can_undo()); ready(b_redo, 400, K_REDO, nredo); ready(b_new, 452, K_NEW, 1); ready(b_open, 570, K_OPEN, 1); ready(b_save, 672, K_SAVE, 1);
    pill(696, 66, 88, 40, "Svuota", K_WIPE, 0, 0xffffff, DARK);
    pill(20, 66, 130, 40, running ? "Ferma" : "Suona", K_PLAY, 0, running ? 0xff7a8c : SUN, DARK);
    draw_tempo(172, 66);
    text(f15, "Una riga per tamburo: il ritmo gira e ricomincia.", 344, 78, SKY, 0, 346);
    draw_grid();
    if (!toast_end) text(f15, "Clicca le caselle per mettere i colpi. Tasti 1-7: i tamburi. Barra spaziatrice: suona e ferma.", W / 2, 432, SKY, 1, 0);
}

/* the drum kit: the pieces in the order they are drawn, their middle, where their name is */
static const struct { int x, y, lx, ly; } AT[NI] = {{400, 286, 400, 352}, {222, 300, 222, 354}, {116, 252, 116, 152}, {712, 316, 712, 356}, {300, 206, 274, 142}, {504, 204, 528, 262}, {612, 238, 640, 188}};
static const int ORDER[NI] = {6, 2, 4, 5, 0, 1, 3};
static Uint32 lit_at[NI];                       /* the strokes that are on the screen now */
static int lit_now(int i) { return struck[i] && SDL_GetTicks() - struck[i] < 120; }
static int kit_changed(void)
{
    int c = 0;
    for (int i = 0; i < NI; i++) if ((lit_now(i) ? struck[i] : 0) != lit_at[i]) c = 1;
    return c;
}
static void strip_col(int s)                    /* the bar of 16 steps, small */
{
    SDL_Rect r = {150 + s * 40, 392, 36, 34};
    const Beat *b = now();
    box(scr, (SDL_Rect){r.x - 2, r.y - 2, 40, 38}, s == shown_step ? 0x7fd0ff : WALL);
    rbox(r.x, r.y, r.w, r.h, 6, s / 4 % 2 ? 0x2a6384 : SLATE);
    for (int i = 0; i < NI; i++) if (b->on[i] >> s & 1) box(scr, (SDL_Rect){r.x + 5, r.y + 3 + i * 4, 26, 3}, COL[i]);
}
static void draw_kit(void)                      /* the room with the drums, without the buttons */
{
    int up = 0;
    SDL_Rect r = {0, 64, W, 323};
    SDL_BlitSurface(room, &r, scr, &(SDL_Rect){0, 64, 0, 0});
    for (int i = 0; i < NI; i++) { lit_at[i] = lit_now(i) ? struck[i] : 0; if (lit_at[i]) up = 1; }
    put(frog[up], scr, 295, up ? 46 : 50);
    for (int o = 0; o < NI; o++) { int i = ORDER[o]; SDL_Surface *p = piece[i][lit_at[i] > 0]; put(p, scr, AT[i].x - p->w / 2, AT[i].y - p->h / 2 + (lit_at[i] && i != 3 ? 2 : 0)); }
    for (int i = 0; i < NI; i++) {
        int w;
        char n[4] = {(char)('1' + i), 0};
        TTF_SizeUTF8(f15, NAME[i], &w, NULL);
        int x = AT[i].lx - (w + 40) / 2;
        rbox(x, AT[i].ly, w + 40, 24, 12, lit_at[i] ? COL[i] : WALL);
        disc(scr, x + 13, AT[i].ly + 12, 9, lit_at[i] ? 0xffffff : COL[i]);
        text(f15, n, x + 13, AT[i].ly + 2, DARK, 1, 0);
        text(f15, NAME[i], x + 27, AT[i].ly + 2, lit_at[i] ? DARK : WHITE, 0, 0);
    }
    if (rec && before_) {                       /* four ticks before the recording begins */
        char n[12]; snprintf(n, sizeof n, "%d", 4 - before_ / 4);
        disc(scr, 400, 286, 52, SUN); text(big, n, 400, 286 - TTF_FontHeight(big) / 2, DARK, 1, 0);
    }
}
static int kit_at(int x, int y)                 /* which drum is under the mouse */
{
    for (int o = NI - 1; o >= 0; o--) {
        int i = ORDER[o];
        SDL_Surface *p = piece[i][0];
        int u = x - AT[i].x + p->w / 2, v = y - AT[i].y + p->h / 2;
        if (u >= 0 && v >= 0 && u < p->w && v < p->h && *(Uint32 *)((Uint8 *)p->pixels + v * p->pitch + u * 4) >> 24 > 60) return i;
        if (SDL_PointInRect(&(SDL_Point){x, y}, &(SDL_Rect){AT[i].lx - 60, AT[i].ly, 120, 24})) return i;
    }
    return -1;
}
static void draw_room(void)
{
    char s[60];
    put(room, scr, 0, 0);
    draw_kit();
    if (only_play) {
        int w;
        header("", 1);
        TTF_SizeUTF8(f28, play_name, &w, NULL);
        text(w > 446 ? f20 : f28, play_name, 426, w > 446 ? 20 : 14, WHITE, 1, 446);
        pill(660, 10, 122, 44, running ? "Ferma" : "Ancora", K_PLAY, 0, SUN, DARK);
        snprintf(s, sizeof s, "%d", demo_b.tempo);
        text(f15, "Velocità", 14, 390, SKY, 0, 0); text(f18, s, 14, 406, YELLOW, 0, 130);
        for (int i = 0; i < NS; i++) strip_col(i);
        text(f18, "Suona anche tu: clicca i tamburi, o premi i tasti da 1 a 7.", W / 2, 442, WHITE, 1, 780);
        return;
    }
    header("Ritmi", 0);
    if (demo >= 0) {
        pill(352, 10, 96, 44, "Sfide", K_LEVELS, 0, 0xffffff, DARK);
        pill(458, 10, 102, 44, "Esempi", K_EXAMPLES, 0, 0xffffff, DARK);
    } else { ready(b_undo, 348, K_UNDO, can_undo()); ready(b_redo, 400, K_REDO, nredo); ready(b_new, 452, K_NEW, 1); }
    ready(b_open, 570, K_OPEN, 1); ready(b_save, 672, K_SAVE, demo < 0);
    if (demo >= 0) { text(f15, "Esempio", 14, 390, SKY, 0, 0); text(f18, SHOW[demo].name, 14, 406, YELLOW, 0, 130); }
    else { text(f15, "Il tuo ritmo", 14, 390, SKY, 0, 0); text(f16, my_name("nuovo"), 14, 408, YELLOW, 0, 130); }
    for (int i = 0; i < NS; i++) strip_col(i);
    if (demo < 0) add(K_GRID, 0, (SDL_Rect){150, 392, 636, 34});
    if (demo >= 0) {
        pill(14, 434, 120, 40, running ? "Ferma" : "Suona", K_PLAY, 0, running ? 0xff7a8c : 0xffffff, DARK);
        pill(144, 434, 170, 40, "Un altro esempio", K_ANOTHER, 0, 0xffffff, DARK);
        pill(324, 434, 196, 40, "Cambia questo ritmo", K_CHANGE, 0, 0xffffff, DARK);
        pill(530, 434, 256, 40, "Crea il tuo ritmo", K_MAKE, 0, SUN, DARK);
    } else {
        pill(14, 434, 120, 40, running ? "Ferma" : "Suona", K_PLAY, 0, running ? 0xff7a8c : SUN, DARK);
        snprintf(s, sizeof s, "%s", rec ? "Basta così" : "Registra");
        if (rec) { pill(144, 434, 170, 40, s, K_REC, 0, 0xff7a8c, DARK); disc(scr, 170, 454, 8, 0xb0152c); }
        else { pill(144, 434, 170, 40, s, K_REC, 0, 0xffffff, DARK); disc(scr, 170, 454, 8, 0xe0304a); }
        draw_tempo(332, 434);
        pill(494, 434, 112, 40, "Quadretti", K_GRID, 0, 0xffffff, DARK);
        pill(612, 434, 78, 40, "Sfide", K_LEVELS, 0, 0xffffff, DARK);
        pill(696, 434, 90, 40, "Esempi", K_EXAMPLES, 0, 0xffffff, DARK);
    }
}
static void draw_game(void)
{
    char s[80];
    snprintf(s, sizeof s, "%d. %s", level + 1, LEV[level].name);
    header(s, 1);
    for (int i = 0; i < 3; i++) SDL_BlitScaled(star[i < k.stars[level]], NULL, scr, &(SDL_Rect){668 + i * 38, 14, 34, 34});
    pill(20, 66, 150, 40, running && hearing ? "Ferma" : "Ascolta", K_LISTEN, 0, running && hearing ? 0xff7a8c : won ? 0xffffff : SUN, DARK);
    pill(184, 66, 150, 40, running && !hearing ? "Ferma" : "Il mio", K_PLAY, 0, running && !hearing ? 0xff7a8c : 0xffffff, DARK);
    pill(348, 66, 110, 40, "Svuota", K_WIPE, 0, 0xffffff, DARK);
    if (won) pill(634, 66, 150, 40, level + 1 < NLEV ? "Prossima" : "Sfide", K_GONEXT, 0, SUN, DARK);
    else pill(634, 66, 150, 40, "Controlla", K_CHECK, 0, 0xffffff, DARK);
    draw_grid();
    text(f16, info, W / 2, 432, WHITE, 1, 770);
}
static void draw_examples(void)
{
    header("Esempi", 1);
    text(f18, "Scegli un ritmo, ascoltalo e cambialo come vuoi.", W / 2, 84, SKY, 1, 0);
    for (int i = 0; i < 8; i++) {
        SDL_Rect r = {40 + i % 4 * 184, 130 + i / 4 * 150, 168, 130};
        rbox(r.x, r.y, r.w, r.h, 20, is_hover() ? 0x7fd0ff : STEEL);
        rbox(r.x + 2, r.y + 2, r.w - 4, r.h - 4, 18, is_hover() ? STEEL : SLATE);
        Beat b = from_text(&SHOW[i]);
        for (int v = 0, y = 0; v < NI; v++) if (b.on[v]) { for (int s = 0; s < NS; s++) box(scr, (SDL_Rect){r.x + 14 + s * 9, r.y + 16 + y * 9, 7, 7}, b.on[v] >> s & 1 ? COL[v] : WALL); y++; }
        text(f20, SHOW[i].name, r.x + 84, r.y + 90, WHITE, 1, 0);
        add(K_PICK, i, r);
    }
}
static void draw_levels(void)
{
    char s[60];
    int sum = 0;
    header("Sfide", 1);
    for (int i = 0; i < NLEV; i++) sum += k.stars[i];
    snprintf(s, sizeof s, "Stelle: %d di %d", sum, NLEV * 3);
    text(f20, s, 780, 20, WHITE, 2, 0);
    text(f18, "Ascolta il ritmo e ricostruiscilo uguale.", W / 2, 68, SKY, 1, 0);
    for (int i = 0; i < NLEV; i++) {
        SDL_Rect r = {22 + i % 3 * 255, 102 + i / 3 * 61, 246, 53};
        rbox(r.x, r.y, r.w, r.h, 16, is_hover() || cur == i ? 0x7fd0ff : STEEL);
        rbox(r.x + 2, r.y + 2, r.w - 4, r.h - 4, 14, is_hover() || cur == i ? STEEL : SLATE);
        snprintf(s, sizeof s, "%d", i + 1);
        text(f20, s, r.x + 26, r.y + 15, YELLOW, 1, 0);
        text(f15, LEV[i].name, r.x + 48, r.y + 17, WHITE, 0, 128);
        for (int j = 0; j < 3; j++) disc(scr, r.x + 190 + j * 19, r.y + 26, 7, j < k.stars[i] ? SUN : WALL);
        add(K_LEVEL, i, r);
    }
}
static int is_beat(const char *n) { return is_picture(n) && work_data(n, NULL, 0, MARK); }
static void draw_open(void)
{
    char s[80];
    header("I miei ritmi", 1);
    if (!nworks) { text(f20, "Qui troverai i ritmi che salvi.", W / 2, 210, WHITE, 1, 0); return; }
    for (int i = page * 10; i < SDL_min(nworks, page * 10 + 10); i++) {
        SDL_Rect r = {40 + i % 2 * 366, 80 + i % 10 / 2 * 66, 354, 56};
        rbox(r.x, r.y, r.w, r.h, 18, is_hover() ? STEEL : SLATE);
        snprintf(s, sizeof s, "%.70s", short_name(works[i].name));
        text(f18, s, r.x + 24, r.y + 16, WHITE, 0, 306);
        add(K_FILE, i, r);
    }
    if (page) pill(40, 424, 130, 40, "Indietro", K_PREV, 0, 0xffffff, DARK);
    if (nworks > page * 10 + 10) pill(630, 424, 130, 40, "Altri", K_NEXT, 0, 0xffffff, DARK);
}
static void draw(void)
{
    if (!(scr = SDL_GetWindowSurface(win))) return;
    Uint32 t = SDL_GetTicks();
    put(plain, scr, 0, 0);
    nitems = 0;
    if (mode == KIT_) draw_room(); else if (mode == FREE) draw_free(); else if (mode == GAME) draw_game(); else if (mode == EXAMPLES) draw_examples(); else if (mode == LEVELS) draw_levels(); else draw_open();
    draw_toast(W / 2, mode == KIT_ ? 340 : 424);
    SDL_UpdateWindowSurface(win);
    if (getenv("EEE_TIMES")) { printf("page %d drawn in %u ms\n", mode, SDL_GetTicks() - t); fflush(stdout); }
}
static void draw_beat(int to)                   /* the room, while it plays: the drums and two columns of the bar */
{
    static Uint32 all, most, times;
    Uint32 t = SDL_GetTicks();
    int old = shown_step;
    if (!(scr = SDL_GetWindowSurface(win))) return;
    shown_step = to;
    draw_kit();
    if (toast_end) draw_toast(W / 2, 340);
    if (old >= 0) strip_col(old);
    if (to >= 0) strip_col(to);
    SDL_UpdateWindowSurfaceRects(win, (SDL_Rect[]){{0, 64, W, 366}}, 1);
    t = SDL_GetTicks() - t; all += t; times++; most = SDL_max(most, t);
    if (getenv("EEE_TIMES") && times % 50 == 0) { printf("kit drawn %u times, %.1f ms, slowest %u\n", times, (double)all / times, most); fflush(stdout); }
}
static void draw_step(int to)                   /* only the two columns and the names */
{
    int old = shown_step, kept = nitems, h = hover, hx = h >= 0 && items[h].kind == K_STEP ? items[h].arg : -1, hl = h >= 0 && items[h].kind == K_HIT ? items[h].arg : -1;
    if (!(scr = SDL_GetWindowSurface(win))) return;
    shown_step = to;
    for (int i = 0; i < NI; i++) {
        nitems = hl == i ? hover : -2; draw_label(i);
        if (old >= 0) { nitems = hx == i * NS + old ? hover : -2; draw_cell(i, old); }
        if (to >= 0) { nitems = hx == i * NS + to ? hover : -2; draw_cell(i, to); }
    }
    nitems = kept;
    SDL_Rect r[3] = {{8, GY, GX - 10, NI * SH}, {GX + SDL_max(0, old) * SW, GY, SW, NI * SH}, {GX + SDL_max(0, to) * SW, GY, SW, NI * SH}};
    SDL_UpdateWindowSurfaceRects(win, r, 3);
}

/* ---------------------------------------------------------------- doing */
static int save_beat(void)
{
    int ok;
    char n[80];
    SDL_Surface *old = scr, *s = SDL_CreateRGBSurfaceWithFormat(0, 608, 288, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!s) return 0;
    if (k.name[0]) snprintf(n, sizeof n, "%s", k.name); else free_name(n, sizeof n, "Ritmo", "png");
    if (!strstr(n, ".png")) strncat(n, ".png", sizeof n - strlen(n) - 1);
    scr = s;
    box(s, (SDL_Rect){0, 0, 608, 288}, WALL);
    for (int i = 0; i < NI; i++) for (int c = 0; c < NS; c++) rbox(18 + c * 36, 20 + i * 36, 30, 30, 8, k.b.on[i] >> c & 1 ? COL[i] : c / 4 % 2 ? 0x2a6384 : SLATE);
    scr = old;
    if ((ok = save_work(s, n, &k.b, sizeof k.b, MARK))) { fatto("ritmi"); n[strlen(n) - 4] = 0; snprintf(k.name, sizeof k.name, "%s", n); snprintf(info, sizeof info, "Salvato: %s. Puoi usarlo in Canzoni!", my_name(n)); say(info); base = k.b; } else say("Non sono riuscito a salvare");
    SDL_FreeSurface(s);
    if (ok) store();
    return ok;
}
static int may_go(void)                         /* before one's own rhythm is left or replaced: save it? 0 = stay here */
{
    if (!dirty()) return 1;
    stop();
    int a = chiedi_salva("Se salvi, lo ritrovi in Apri, e puoi usarlo in Canzoni.");
    if (a == SALVA) return save_beat();
    if (a == BUTTA) { blank(); store(); }
    return a != RESTA;
}
static void open_level(int l)
{
    stop();
    level = l; checks = won = 0; tries = 0;
    goal = from_text(&LEV[l]);
    memset(&mine, 0, sizeof mine); mine.tempo = goal.tempo;
    memset(bad, 0, sizeof bad);
    mode = GAME; cur = -1;
    int n = 0;
    for (int i = 0; i < NI; i++) n += goal.on[i] > 0;
    snprintf(info, sizeof info, n == 1 ? "Premi Ascolta. Suona uno strumento solo: guarda quale si accende." : "Premi Ascolta. Gli strumenti sono %d: guarda quali si accendono.", n);
}
static void check(void)
{
    int extra = 0, miss = 0;
    memset(bad, 0, sizeof bad);
    for (int i = 0; i < NI; i++) for (int s = 0; s < NS; s++) {
        int a = mine.on[i] >> s & 1, b = goal.on[i] >> s & 1;
        if (a && !b) { extra++; bad[i] |= (Uint16)(1 << s); }
        miss += b && !a;
    }
    checks++;
    if (!extra && !miss) {
        int st = checks == 1 ? 3 : checks <= 3 ? 2 : 1;
        won = 1; fatto_bene("ritmi", st == 3);
        if (st > k.stars[level]) { k.stars[level] = (Uint8)st; store(); }
        snprintf(info, sizeof info, "%s", st == 3 ? "Perfetto al primo colpo! È proprio questo ritmo." : st == 2 ? "Giusto! È proprio questo ritmo." : "Ce l’hai fatta! È proprio questo ritmo.");
        start(0);
    } else if (!extra) snprintf(info, sizeof info, miss == 1 ? "Finora è giusto, ma manca un colpo." : "Finora è giusto, ma mancano %d colpi.", miss);
    else {
        char m[50] = "";
        if (miss) snprintf(m, sizeof m, miss == 1 ? " e ne manca uno" : " e ne mancano %d", miss);
        if (extra == 1) snprintf(info, sizeof info, "Il colpo rosso non c’è nel ritmo%s.", m);
        else snprintf(info, sizeof info, "I %d colpi rossi non ci sono nel ritmo%s.", extra, m);
    }
}
static Beat hist[40], future[40];
static void keep(void)                          /* call it before every change of one's own rhythm */
{
    if (nhist && same(&hist[nhist - 1], &k.b)) return;
    if (nhist == (int)SDL_arraysize(hist)) memmove(hist, hist + 1, sizeof hist - sizeof *hist), nhist--;
    hist[nhist++] = k.b;
    nredo = 0;
}
static int can_undo(void) { int n = nhist; while (n && same(&hist[n - 1], &k.b)) n--; return n; }
static void undo(void)
{
    while (nhist && same(&hist[nhist - 1], &k.b)) nhist--;
    if (!nhist) return;
    future[nredo++] = k.b;
    lock(); k.b = hist[--nhist]; unlock();
    heard_changed();
}
static void redo(void)
{
    if (!nredo) return;
    if (nhist < (int)SDL_arraysize(hist)) hist[nhist++] = k.b;
    lock(); k.b = future[--nredo]; unlock();
    heard_changed();
}
static void toggle(int c)
{
    int i = c / NS, s = c % NS;
    if (mode == GAME && won) return;
    if (mode == FREE) keep();
    now()->on[i] ^= (Uint16)(1 << s);
    bad[i] &= (Uint16)~(1 << s);
    if (now()->on[i] >> s & 1 && !running) hit(i);
    if (!hearing) heard_changed();
}
static int press(int kind, int arg)
{
    if (kind != K_STEP && kind != K_HIT) toast_end = 0;
    switch (kind) {
    case K_UNDO: undo(); break;
    case K_REDO: redo(); break;
    case K_BACK:
        stop(); shown_step = -1;
        if (only_play) return 0;
        if (mode == KIT_) { if (!may_go()) break; blank(); return 0; }
        mode = mode == GAME ? LEVELS : KIT_; cur = -1; memset(bad, 0, sizeof bad);
        break;
    case K_PLAY: if (running && !hearing) stop(); else start(0); break;
    case K_LISTEN: if (running && hearing) stop(); else start(1); break;
    case K_SLOW: case K_FAST: if (demo >= 0) break; keep(); k.b.tempo = SDL_clamp(k.b.tempo + (kind == K_FAST ? 5 : -5), 60, 180); heard_changed(); break;
    case K_STEP: toggle(arg); break;
    case K_HIT: hit(arg); break;
    case K_EXAMPLES: stop(); mode = EXAMPLES; break;
    case K_OPEN: stop(); load_works(is_beat); page = 0; mode = OPEN; break;
    case K_NEW: stop(); if (empty(&k.b) && !k.name[0]) { say("Questo ritmo è già nuovo"); break; } if (may_go()) { blank(); demo = -1; say("Ritmo nuovo: premi Registra e suona"); } break;
    case K_MAKE: stop(); if (may_go()) { blank(); demo = -1; say("Premi Registra e suona, oppure usa i Quadretti"); } break;
    case K_ANOTHER: stop(); play_example((demo + 1) % 8); break;
    case K_CHANGE: stop(); if (may_go()) { nhist = nredo = 0; k.b = base = demo_b; k.name[0] = 0; demo = -1; mode = FREE; start(0); } break;
    case K_GRID: rec = 0; mode = FREE; break;
    case K_REC:
        if (!rec) keep();
        if (rec) { rec = 0; if (!running) stop(); break; }
        if (!running) { start(0); lock(); before_ = 16; rec = 1; unlock(); } else rec = 1;
        say("Suona a tempo con il tic: il ritmo tiene i tuoi colpi");
        break;
    case K_SAVE: if (demo >= 0) say("Questo è un esempio: prima cambialo o crea il tuo"); else if (!empty(&k.b)) save_beat(); else say("Prima metti qualche colpo"); break;
    case K_LEVELS: stop(); mode = LEVELS; cur = -1; break;
    case K_PICK: mode = KIT_; play_example(arg); break;
    case K_FILE: { Beat b; if (!may_go()) break; if (work_data(works[arg].name, &b, sizeof b, MARK) && good_beat(&b)) { nhist = nredo = 0; k.b = base = b; demo = -1; snprintf(k.name, sizeof k.name, "%.*s", (int)SDL_min(75, strlen(works[arg].name) - 4), works[arg].name); mode = KIT_; start(0); } else say("Non riesco ad aprire questo ritmo"); break; }
    case K_PREV: page--; break;
    case K_NEXT: page++; break;
    case K_LEVEL: open_level(arg); break;
    case K_CHECK: check(); break;
    case K_WIPE: if (mode == FREE) { keep(); memset(k.b.on, 0, sizeof k.b.on); heard_changed(); } else if (!won) { memset(mine.on, 0, sizeof mine.on); memset(bad, 0, sizeof bad); if (!hearing) heard_changed(); } break;
    case K_GONEXT: if (level + 1 < NLEV) open_level(level + 1); else { stop(); mode = LEVELS; } break;
    }
    if (!running) shown_step = -1;
    return 1;
}
/* copy and paste of a whole rhythm: also into Canzoni; the other programs get its picture */
#define COPIED "EEERITc1"
static int step_r = -1;                         /* the stroke the right button clicked, or the whole drum (step_s < 0) */
static int step_s = -1;
enum { DO_COPY, DO_CUT, DO_PASTE, DO_AWAY };
static void doing(int what)
{
    char m[90];
    if (what == DO_COPY || what == DO_CUT) {
        const Beat *b = demo >= 0 ? &demo_b : &k.b;
        if (empty(b)) { say("Prima metti qualche colpo"); return; }
        SDL_Surface *old = scr, *s = SDL_CreateRGBSurfaceWithFormat(0, 608, 288, 32, SDL_PIXELFORMAT_ARGB8888);
        if (!s) return;
        scr = s;
        box(s, (SDL_Rect){0, 0, 608, 288}, WALL);
        for (int i = 0; i < NI; i++) for (int c = 0; c < NS; c++) rbox(18 + c * 36, 20 + i * 36, 30, 30, 8, b->on[i] >> c & 1 ? COL[i] : c / 4 % 2 ? 0x2a6384 : SLATE);
        scr = old;
        int ok = appunti_metti(s, b, sizeof *b, COPIED);
        SDL_FreeSurface(s);
        if (!ok) { say("Non riesco a copiare"); return; }
        if (what == DO_CUT && demo < 0) { keep(); lock(); memset(k.b.on, 0, sizeof k.b.on); unlock(); heard_changed(); }
        say("Ritmo copiato! Con Ctrl + V lo incolli, anche in Canzoni");
    } else if (what == DO_PASTE) {
        Beat b;
        if (demo >= 0) { say("Prima premi Crea il tuo ritmo"); return; }
        if (!appunti_miei(&b, sizeof b, COPIED) || !good_beat(&b)) { say(appunti_c_e(NULL) ? "Qui si incollano solo i ritmi" : "Prima copia un ritmo con Ctrl + C"); return; }
        keep(); lock(); k.b = b; unlock(); heard_changed(); say("Ritmo incollato");
    } else if (step_r >= 0 && demo < 0) {
        keep(); lock(); if (step_s >= 0) k.b.on[step_r] &= (Uint16)~(1 << step_s); else k.b.on[step_r] = 0; unlock(); heard_changed();
        if (step_s < 0) { snprintf(m, sizeof m, "Tolto dal ritmo: %s", NAME[step_r]); say(m); }
    }
}
static void right_button(int x, int y, int i, int drum)
{
    char away[60] = "Togli";
    if (only_play || (mode != KIT_ && mode != FREE)) return;
    step_r = drum; step_s = -1;
    if (mode == FREE && i >= 0 && items[i].kind == K_STEP) { step_r = items[i].arg / NS; step_s = items[i].arg % NS; }
    if (mode == FREE && i >= 0 && items[i].kind == K_HIT) step_r = items[i].arg;
    int can = demo < 0 && step_r >= 0 && (step_s >= 0 ? k.b.on[step_r] >> step_s & 1 : k.b.on[step_r]);
    if (step_s >= 0) snprintf(away, sizeof away, "Togli il colpo"); else if (step_r >= 0) snprintf(away, sizeof away, "Togli %s", NAME[step_r]);
    draw();
    const Voce v[] = {{IC_COPIA, "Copia il ritmo", "Ctrl C", !empty(demo >= 0 ? &demo_b : &k.b)}, {IC_TAGLIA, "Taglia il ritmo", "Ctrl X", demo < 0 && !empty(&k.b)}, {IC_INCOLLA, "Incolla", "Ctrl V", demo < 0 && appunti_c_e(COPIED)}, {IC_TOGLI, away, NULL, can}};
    int what = menu_destro(x, y, v, 4);
    if (what >= 0) doing(what);
}
static int at(int x, int y);
static int my_cards(int x, int y)
{
    int i = at(x, y);
    if (i < 0) return 0;
    Item t = items[i];
    switch (t.kind) {
    case K_BACK: return card_barra(t.r, mode == KIT_ && !only_play ? "Esci" : "Indietro", mode == KIT_ && !only_play ? NULL : "Torna alla pagina di prima");
    case K_UNDO: return card_barra(t.r, "Annulla", NULL);
    case K_REDO: return card_barra(t.r, "Rifai", NULL);
    case K_NEW: return card_barra(t.r, "Nuovo", "Un ritmo vuoto");
    case K_OPEN: return card_barra(t.r, "Apri", "Riprende un ritmo salvato");
    case K_SAVE: return card_barra(t.r, "Salva", NULL);
    case K_REC: aiuto_card(t.r, NULL, "Registra", "Suona a tempo: i colpi restano", "R"); return 1;
    case K_GRID: aiuto_card(t.r, NULL, "Quadretti", "Metti e togli i colpi uno per uno", NULL); return 1;
    case K_LEVELS: aiuto_card(t.r, NULL, "Sfide", "Ascolta e ricostruisci il ritmo", NULL); return 1;
    case K_EXAMPLES: aiuto_card(t.r, NULL, "Esempi", "Otto ritmi pronti, da cambiare", NULL); return 1;
    case K_PLAY: aiuto_card(t.r, NULL, "Suona", "Lo fa partire e lo ferma", "Spazio"); return 1;
    case K_WIPE: aiuto_card(t.r, NULL, "Svuota", "Toglie tutti i colpi", NULL); return 1;
    }
    return 0;
}
static int key(SDL_KeyboardEvent *e)
{
    SDL_Keycode s = e->keysym.sym;
    if (kit_key(e)) return 1;
    int grid = mode == FREE || mode == GAME, room_ = mode == KIT_, enter = !e->repeat && (s == SDLK_RETURN || s == SDLK_KP_ENTER), dx = (s == SDLK_RIGHT) - (s == SDLK_LEFT), dy = (s == SDLK_DOWN) - (s == SDLK_UP);
    int n = e->keysym.scancode >= SDL_SCANCODE_1 && e->keysym.scancode <= SDL_SCANCODE_7 ? (int)e->keysym.scancode - SDL_SCANCODE_1 : -1;
    if (s == SDLK_ESCAPE) return e->repeat ? 1 : press(K_BACK, 0);
    if ((e->keysym.mod & KMOD_CTRL) && s == SDLK_s && !e->repeat && (room_ || mode == FREE)) return press(K_SAVE, 0);
    if ((e->keysym.mod & KMOD_CTRL) && s == SDLK_z && ((room_ && demo < 0) || mode == FREE)) { if (e->keysym.mod & KMOD_SHIFT) redo(); else undo(); return 1; }
    if ((e->keysym.mod & KMOD_CTRL) && (room_ || mode == FREE) && !only_play) {
        if (e->repeat) return 1;
        if (s == SDLK_y && demo < 0) redo();
        if (s == SDLK_n) return press(K_NEW, 0);
        if (s == SDLK_o) return press(K_OPEN, 0);
        if (s == SDLK_c || s == SDLK_x || s == SDLK_v) doing(s == SDLK_c ? DO_COPY : s == SDLK_x ? DO_CUT : DO_PASTE);
        return 1;
    }
    if (room_) {
        if (s == SDLK_SPACE && !e->repeat) return press(K_PLAY, 0);
        if (n >= 0 && !e->repeat) hit(n);
        if (s == SDLK_r && !e->repeat && demo < 0) return press(K_REC, 0);
        if (enter) return press(demo >= 0 && !only_play ? K_MAKE : K_PLAY, 0);
    } else if (grid) {
        if (s == SDLK_SPACE && !e->repeat) press(K_PLAY, 0);
        if (n >= 0 && !e->repeat) hit(n);
        if (dx || dy) { if (cur < 0) cur = 0; else cur = (cur / NS + dy + NI) % NI * NS + (cur % NS + dx + NS) % NS; }
        if (enter && cur >= 0) toggle(cur);
    } else if (mode == LEVELS) {
        if (dx || dy) { if (cur < 0) cur = 0; else cur = SDL_clamp(cur + dx + 3 * dy, 0, NLEV - 1); }
        if (enter && cur >= 0) press(K_LEVEL, cur);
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
    if (only_play) {
        aiuto_first("ascolta");
        aiuto_say("Questo è un ritmo che hai salvato. Per cambiarlo, aprilo con Ritmi.");
        aiuto_area(14, 392, 772, 34, "I colori dicono quali tamburi suonano, uno dopo l’altro.");
        aiuto_area(20, 130, 760, 252, "Clicca un tamburo per suonare insieme al ritmo, oppure premi il suo numero sulla tastiera.");
        aiuto_key("1 - 7", "suonano i tamburi");
        aiuto_key("Clic", "su un tamburo: lo suona");
        aiuto_key("Spazio", "fa partire e ferma il ritmo");
        aiuto_key("Esc", "torna a I miei lavori");
    } else if (mode == KIT_) {
        if (demo >= 0) {
            aiuto_example("ritmi_es1 ritmi_es2", "Qui c’è solo la batteria. Suoni i tamburi, registri il tuo ritmo e poi lo usi in una canzone, con il programma Canzoni.");
            aiuto_area(14, 392, 772, 34, "Questo è un ritmo d’esempio. I colori dicono quali tamburi suonano, uno dopo l’altro.");
        } else { aiuto_first("tuo"); aiuto_say("Suona i tamburi e registra il tuo ritmo. Poi puoi usarlo in Canzoni."); }
        aiuto_area(20, 130, 760, 252, "Clicca un tamburo per suonarlo, oppure premi il suo numero sulla tastiera.");
        aiuto_item(K_MAKE, -1, "Comincia da qui per fare un ritmo tutto tuo.");
        aiuto_item(K_CHANGE, -1, "Prende questo esempio e te lo lascia cambiare.");
        aiuto_item(K_REC, -1, "Dopo quattro tic, suona a tempo: i tuoi colpi restano nel ritmo, che gira sempre. Aggiungi un tamburo alla volta.");
        aiuto_item(K_GRID, -1, "I Quadretti servono a mettere e togliere i colpi uno per uno, con calma.");
        aiuto_item(K_LEVELS, -1, "Nelle sfide ascolti un ritmo e lo ricostruisci a orecchio.");
        if (demo < 0) aiuto_item(K_SAVE, -1, "Ricordati di salvare. Il ritmo salvato lo trovi in Apri, e in Canzoni quando scegli la batteria.");
        aiuto_key("1 - 7", "suonano i tamburi");
        aiuto_key("Clic", "su un tamburo: lo suona");
        if (demo < 0) aiuto_key("Tasto destro", "apre il menu: copia, incolla, togli");
        aiuto_key("Spazio", "fa partire e ferma il ritmo");
        if (demo < 0) { aiuto_key("R", "registra, o smette"); aiuto_key("Ctrl + C", "copia il ritmo"); aiuto_key("Ctrl + V", "incolla, anche in Canzoni"); aiuto_key("Ctrl + Z", "annulla"); aiuto_key("Ctrl + Y", "rifà"); aiuto_key("Ctrl + S", "salva"); aiuto_key("Ctrl + N", "ritmo nuovo"); aiuto_key("Ctrl + O", "apre un ritmo"); }
        else aiuto_key("Invio", "crea il tuo ritmo");
        aiuto_key("Esc", "esce da Ritmi");
    } else if (mode == FREE) {
        aiuto_say("Lo stesso ritmo, visto a quadretti: ogni riga è un tamburo, ogni colonna un istante.");
        aiuto_item(K_STEP, -1, "Clicca una casella per metterci un colpo. Un altro clic lo toglie.");
        aiuto_item(K_HIT, -1, "Clicca il nome per sentire il tamburo.");
        aiuto_area(166, 62, 160, 48, "Più lento o più veloce: il numero dice quanti battiti ci sono in un minuto.");
        aiuto_item(K_SAVE, -1, "Ricordati di salvare: poi puoi usare il ritmo in Canzoni.");
        aiuto_key("Clic", "mette o toglie un colpo");
        aiuto_key("Trascina", "mette o toglie tanti colpi");
        aiuto_key("1 - 7", "fanno sentire i tamburi");
        aiuto_key("Frecce", "scelgono una casella");
        aiuto_key("Invio", "mette o toglie il colpo scelto");
        aiuto_key("Spazio", "fa partire e ferma il ritmo");
        aiuto_key("Tasto destro", "apre il menu: copia, incolla, togli");
        aiuto_key("Ctrl + C", "copia il ritmo");
        aiuto_key("Ctrl + V", "incolla, anche in Canzoni");
        aiuto_key("Ctrl + Z", "annulla");
        aiuto_key("Ctrl + Y", "rifà");
        aiuto_key("Ctrl + S", "salva");
        aiuto_key("Esc", "torna alla batteria");
    } else if (mode == GAME) {
        aiuto_first("sfida");
        aiuto_say("Ascolta il ritmo nascosto e ricostruiscilo nella griglia.");
        aiuto_item(K_LISTEN, -1, "Ascolta quante volte vuoi. Segui un solo tamburo alla volta: è più facile.");
        aiuto_item(K_STEP, -1, "Metti i colpi dove li senti.");
        aiuto_item(K_PLAY, -1, "Il mio fa sentire quello che hai fatto tu.");
        aiuto_item(K_CHECK, -1, "Controlla dice che cosa manca e segna in rosso i colpi di troppo. Meno controlli, più stelle.");
        aiuto_item(K_GONEXT, -1, "Bravo! Passa alla prossima sfida.");
        aiuto_key("Clic", "mette o toglie un colpo");
        aiuto_key("1 - 7", "fanno sentire i tamburi");
        aiuto_key("Frecce", "scelgono una casella");
        aiuto_key("Invio", "mette o toglie il colpo scelto");
        aiuto_key("Spazio", "fa sentire il tuo ritmo");
        aiuto_key("Esc", "torna alle sfide");
    } else if (mode == LEVELS) {
        aiuto_say("Le sfide vanno dalla più facile alla più difficile, ma puoi scegliere quella che vuoi.");
        aiuto_item(K_LEVEL, -1, "Le stelle dicono quanto sei andato bene: tre se indovini al primo controllo.");
        aiuto_key("Clic", "apre una sfida"); aiuto_key("Frecce", "scelgono una sfida"); aiuto_key("Invio", "apre la sfida scelta"); aiuto_key("Esc", "torna alla batteria");
    } else if (mode == EXAMPLES) aiuto_item(K_PICK, -1, "Clicca un ritmo per ascoltarlo. Poi puoi cambiarlo come vuoi.");
    else { aiuto_item(K_FILE, -1, "Questi sono i ritmi che hai salvato. Clicca per aprirne uno."); if (!aiuto_n) aiuto_say("Qui troverai i ritmi che salvi."); }
}

static int want_example = 1;                    /* the kit plays by itself when the app opens, after the tour too */
static void before_help(void) { if (mode == KIT_ && demo >= 0 && running) want_example = 1; stop(); }

int main(int argc, char **argv)
{
    char n[40];
    only_play = argc > 1;
    if (only_play) setenv("EEE_NOTOUR", "1", 1);
    kit_start("Ritmi");
    aiuto_tell = help_tips; aiuto_cards = my_cards;
    b_undo[0] = pic("b_annulla"); b_undo[1] = pic("b_annulla_f"); b_redo[0] = pic("b_rifai"); b_redo[1] = pic("b_rifai_f"); b_new[0] = pic("b_nuovo"); b_new[1] = pic("b_nuovo_f"); b_open[0] = pic("b_apri"); b_open[1] = pic("b_apri_f"); b_save[0] = pic("b_salva"); b_save[1] = pic("b_salva_f"); aiuto_before = before_help;
    SDL_Surface **bg[2] = {&plain, &room};
    for (int i = 0; i < 2; i++) {
        SDL_Surface *b = pic(i ? "ritmi_sala" : "ritmi_muro");
        if (!(*bg[i] = SDL_ConvertSurface(b, scr->format, 0))) return 1;
        SDL_FreeSurface(b);
        SDL_SetSurfaceBlendMode(*bg[i], SDL_BLENDMODE_NONE);
    }
    for (int i = 0; i < NI; i++) for (int j = 0; j < 2; j++) { snprintf(n, sizeof n, "ritmi_%c%d", j ? 'h' : 'p', i); piece[i][j] = pic(n); }
    frog[0] = pic("ritmi_rana0"); frog[1] = pic("ritmi_rana1");
    big = font("Rubik-Bold", 60);
    home[0] = pic("b_esci"); home[1] = pic("b_esci_f"); back[0] = pic("b_indietro"); back[1] = pic("b_indietro_f");
    star[0] = pic("sistema_stella0"); star[1] = pic("sistema_stella1");
    base.tempo = 100;
    if (only_play) {
        const char *b = nome_dato(argv[1]);
        char t[300];
        if (!is_beat(b) || !work_data(b, &demo_b, sizeof demo_b, MARK) || !good_beat(&demo_b)) { fprintf(stderr, "ritmi: cannot open this rhythm\n"); return 2; }
        snprintf(t, sizeof t, "%s", b); nome_corto(t); snprintf(play_name, sizeof play_name, "%s", t);
        demo = 0;
    } else load();
    if (!only_play) {                                           /* what was saved is in "I miei lavori"; what was not saved is still here */
        Beat b;
        char f[100];
        snprintf(f, sizeof f, "%s.png", k.name);
        if (empty(&k.b) || (k.name[0] && work_data(f, &b, sizeof b, MARK) && same(&b, &k.b))) blank();
        else { want_example = 0; say("Ecco il ritmo che avevi lasciato"); }
    }
    if (want_example && !only_play) { demo = (int)(time(NULL) / 60 % 8); demo_b = from_text(&SHOW[demo]); }
    printf("ritmi ready after %u ms\n", SDL_GetTicks());
    fflush(stdout);
    draw();
    int paint = -1;                             /* dragging over the steps: 1 puts, 0 takes away */
    for (;;) {
        SDL_Event ev;
        int again = 0, lit = 0;
        for (int i = 0; i < NI; i++) lit |= lit_at[i] > 0;
        if (SDL_WaitEventTimeout(&ev, running || (mode == KIT_ && lit) ? 12 : want_example ? 100 : 400)) do switch (ev.type) {
            case SDL_QUIT: stop(); store(); return 0;
            case SDL_WINDOWEVENT: again = 1; break;
            case SDL_KEYDOWN: { int drum = mode == KIT_ && ev.key.keysym.scancode >= SDL_SCANCODE_1 && ev.key.keysym.scancode <= SDL_SCANCODE_7; if (!key(&ev.key)) { store(); return 0; } if (!drum) again = 1; break; }
            case SDL_MOUSEMOTION: {
                int h = at(ev.motion.x, ev.motion.y);
                if (cur >= 0 && (mode == FREE || mode == GAME)) { cur = -1; again = 1; }
                if (!(ev.motion.state & SDL_BUTTON_LMASK)) paint = -1;
                if (h != hover) { hover = h; again = 1; if (paint >= 0 && h >= 0 && items[h].kind == K_STEP) { int c = items[h].arg; if ((now()->on[c / NS] >> c % NS & 1) != paint) toggle(c); } }
                break; }
            case SDL_MOUSEBUTTONDOWN: {
                int i = at(ev.button.x, ev.button.y), p = mode == KIT_ && i < 0 ? kit_at(ev.button.x, ev.button.y) : -1;
                if (ev.button.button == SDL_BUTTON_RIGHT) { right_button(ev.button.x, ev.button.y, i, p); again = 1; break; }
                if (ev.button.button != SDL_BUTTON_LEFT) break;
                if (p >= 0) { hit(p); break; }
                if (i >= 0 && items[i].kind == K_STEP) paint = !(now()->on[items[i].arg / NS] >> items[i].arg % NS & 1);
                if (i >= 0 && !press(items[i].kind, items[i].arg)) { store(); return 0; }
                again = 1;
                break; }
            case SDL_MOUSEWHEEL: if (mode == OPEN && ev.wheel.y && (ev.wheel.y > 0 ? page > 0 : (page + 1) * 10 < nworks)) { page += ev.wheel.y > 0 ? -1 : 1; again = 1; } break;
            case SDL_MOUSEBUTTONUP: paint = -1; break;
        } while (SDL_PollEvent(&ev));
        silent_clock();
        static Beat kept;                       /* if the battery dies, only some seconds are lost */
        static Uint32 kept_at;
        if (dirty() && SDL_GetTicks() - kept_at > 8000 && memcmp(&kept, &k.b, sizeof kept)) { store(); kept = k.b; kept_at = SDL_GetTicks(); }
        if (want_example && mode == KIT_ && SDL_GetTicks() > 500) { want_example = 0; if (demo >= 0) { play_example(demo); again = 1; } }
        if (toast_end && SDL_TICKS_PASSED(SDL_GetTicks(), toast_end)) { toast_end = 0; again = 1; }
        if (running && ((mode == GAME && hearing && rounds >= 2) || (mode == KIT_ && demo >= 0 && rounds >= 8))) { stop(); shown_step = -1; again = 1; }      /* long enough */
        int s = running && !before_ ? step : -1;
        if (again) {
            int x, y;
            if (mode == KIT_ || mode == FREE || mode == GAME) shown_step = s;
            draw();
            SDL_GetMouseState(&x, &y);
            int h = at(x, y);
            if (h != hover) { hover = h; draw(); }
        } else if (mode == KIT_) { static int waited; if (s != shown_step || kit_changed() || before_ / 4 != waited) { waited = before_ / 4; draw_beat(s); } }
        else if (s != shown_step && (mode == FREE || mode == GAME)) draw_step(s);
    }
}
