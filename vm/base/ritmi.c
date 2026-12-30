/* Ritmi: a drum machine with 7 instruments and 16 steps, and challenges: hear a rhythm and build the same one. */
#include "kit.h"
#include "premi.h"

#define NI 7                                    /* instruments */
#define NS 16                                   /* steps */
#define GX 150
#define GY 122
#define SW 39
#define SH 42
#define RATE 22050
#define NLEV 18
#define MARK "EEERITM1"

enum { FREE, EXAMPLES, OPEN, LEVELS, GAME };
enum { K_BACK, K_PLAY, K_SLOW, K_FAST, K_STEP, K_HIT, K_EXAMPLES, K_OPEN, K_NEW, K_SAVE, K_LEVELS, K_PICK, K_FILE, K_PREV, K_NEXT, K_LEVEL, K_LISTEN, K_CHECK, K_WIPE, K_GONEXT };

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
static const SDL_Color YELLOW = {255, 212, 92, 255};

static SDL_Surface *plain, *home[2], *back[2], *star[2];
static Item items[180];
static int nitems, hover = -1, mode, cur = -1, page;
static struct { char mark[8]; Beat b; char name[80]; Uint8 stars[NLEV]; } k = {.mark = "RITMI01", .b = {100, {0}}};
static Beat mine, goal;                         /* the challenge: what is being built, what must be found */
static int level, checks, won, hearing, tries;  /* hearing = the goal is playing, not one's own */
static Uint16 bad[NI];
static char info[200];

static Beat *now(void) { return mode == GAME ? &mine : &k.b; }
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
    path(p, sizeof p);
    snprintf(t, sizeof t, "%s.tmp", p);
    FILE *f = fopen(t, "wb");
    int ok = f && fwrite(&k, sizeof k, 1, f) == 1 && !fflush(f) && !fsync(fileno(f));
    if (f && fclose(f)) ok = 0;
    if (!ok || rename(t, p)) { fprintf(stderr, "saving %s failed\n", p); unlink(t); }
}

/* ---------------------------------------------------------------- sound: the steps are counted in samples, so the time is exact */
static Sint16 *wave[NI];
static int wlen[NI];
static SDL_AudioDeviceID dev;
static struct { int i, at; } voice[14];
static Beat heard;                              /* what the sound part plays */
static int running, step, left, rounds;         /* samples left in this step; rounds = times it was played whole */
static Uint32 clock_ms;                         /* only without a sound card */

static void strike(int i)
{
    int best = 0;
    for (int v = 0; v < (int)SDL_arraysize(voice); v++) { if (voice[v].i < 0) { best = v; break; } if (voice[v].at > voice[best].at) best = v; }
    voice[best].i = i; voice[best].at = 0;
}
static void SDLCALL fill(void *u, Uint8 *out, int bytes)
{
    Sint16 *o = (Sint16 *)out;
    (void)u;
    for (int n = bytes / 2; n > 0; n--, o++) {
        if (running && left <= 0) {
            if (++step >= NS) { step = 0; rounds++; }
            left = RATE * 15 / heard.tempo;     /* four steps make a beat */
            for (int i = 0; i < NI; i++) if (heard.on[i] >> step & 1) strike(i);
        }
        left--;
        int s = 0;
        for (int v = 0; v < (int)SDL_arraysize(voice); v++) if (voice[v].i >= 0) { s += wave[voice[v].i][voice[v].at]; if (++voice[v].at >= wlen[voice[v].i]) voice[v].i = -1; }
        *o = (Sint16)SDL_clamp(s, -32000, 32000);
    }
}
static void make_sounds(void)
{
    static const double LONG[NI] = {.32, .22, .07, .2, .34, .26, 1.1};
    unsigned d = 7;
    for (int i = 0; i < NI; i++) {
        int n = wlen[i] = (int)(LONG[i] * RATE);
        double ph = 0, ph2 = 0, last = 0, low = 0;
        if (!(wave[i] = malloc((size_t)n * 2))) exit(1);
        for (int j = 0; j < n; j++) {
            double t = (double)j / RATE, z, v = 0, hp, end = SDL_min(1.0, (n - j) / 150.0);
            d = d * 1103515245u + 12345u;
            z = (int)(d >> 16 & 0x7fff) / 16384.0 - 1;
            hp = z - last; last = z;            /* only the high part of the noise */
            low += (z - low) * .35;
            if (i == 0) { ph += 2 * M_PI * (48 + 130 * exp(-t * 32)) / RATE; v = sin(ph) * exp(-t * 11) * 1.25; }
            if (i == 1) { ph += 2 * M_PI * 185 / RATE; v = sin(ph) * exp(-t * 26) * .6 + z * exp(-t * 20) * .55; }
            if (i == 2) v = hp * exp(-t * 65) * .4;
            if (i == 3) { double e = t < .033 ? exp(-fmod(t, .011) * 260) : exp(-(t - .033) * 24); v = (z - low) * e * .85; }
            if (i == 4) { ph += 2 * M_PI * (105 + 85 * exp(-t * 18)) / RATE; v = sin(ph) * exp(-t * 10); }
            if (i == 5) { ph += 545.0 / RATE; ph2 += 815.0 / RATE; v = ((fmod(ph, 1) < .5 ? 1 : -1) + (fmod(ph2, 1) < .5 ? 1 : -1)) * exp(-t * 15) * .28; }
            if (i == 6) v = hp * exp(-t * 4) * .33 + (z - low) * exp(-t * 7) * .12;
            wave[i][j] = (Sint16)(SDL_clamp(v, -1.6, 1.6) * end * 9500);
        }
    }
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
static void hit(int i) { need_sound(); lock(); strike(i); unlock(); }
static void heard_changed(void) { lock(); heard = hearing ? goal : *now(); unlock(); }
static void stop(void) { lock(); running = 0; unlock(); hearing = 0; }
static void start(int whose) { need_sound(); hearing = whose; lock(); heard = hearing ? goal : *now(); step = -1; left = rounds = 0; running = 1; unlock(); }
static void silent_clock(void)                  /* without a sound card the steps go on all the same */
{
    static Sint16 trash[RATE / 4];
    Uint32 t = SDL_GetTicks();
    int n = (int)SDL_min(250, t - clock_ms) * RATE / 1000;
    if (dev || !wave[0]) return;
    clock_ms = t;
    fill(NULL, (Uint8 *)trash, n * 2);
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
    box(scr, (SDL_Rect){r.x - 2, r.y - 2, SW, SH}, lit ? 0xb48ae0 : s / 4 % 2 ? 0x451a63 : NIGHT);
    if (c) rbox(r.x - 2, r.y - 2, r.w + 4, r.h + 4, 11, 0xffffff);
    if (bad[i] >> s & 1) { rbox(r.x, r.y, r.w, r.h, 9, 0xffffff); rbox(r.x + 3, r.y + 3, r.w - 6, r.h - 6, 7, 0xd3203f); return; }
    rbox(r.x, r.y, r.w, r.h, 9, on ? lit && !hearing ? mix(COL[i], 0xffffff, 150) & 0xffffff : COL[i] : is_hover() ? MAUVE : s / 4 % 2 ? 0x6b3490 : PLUM);
}
static void draw_label(int i)
{
    int y = GY + i * SH, lit = playing_row(i);
    SDL_Rect r = {8, y, GX - 10, SH};
    SDL_BlitSurface(plain, &r, scr, &(SDL_Rect){r.x, r.y, 0, 0});
    rbox(12, y + 3, GX - 20, SH - 6, 12, lit ? COL[i] : is_hover() ? MAUVE : PLUM);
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
static void draw_tempo(int x)
{
    char s[20];
    pill(x, 66, 44, 40, "−", K_SLOW, 0, 0xffffff, DARK);
    snprintf(s, sizeof s, "%d", now()->tempo);
    text(f20, s, x + 77, 66, WHITE, 1, 0);
    text(f15, "velocità", x + 77, 87, LILAC, 1, 0);
    pill(x + 110, 66, 44, 40, "+", K_FAST, 0, 0xffffff, DARK);
}
static void draw_free(void)
{
    header("Ritmi", 0);
    pill(392, 10, 100, 44, "Esempi", K_EXAMPLES, 0, 0xffffff, DARK);
    pill(502, 10, 84, 44, "Apri", K_OPEN, 0, 0xffffff, DARK);
    pill(596, 10, 90, 44, "Nuovo", K_NEW, 0, 0xffffff, DARK);
    pill(696, 10, 88, 44, "Salva", K_SAVE, 0, SUN, DARK);
    pill(20, 66, 130, 40, running ? "Ferma" : "Suona", K_PLAY, 0, running ? 0xff7a8c : 0x6fd38b, DARK);
    draw_tempo(172);
    text(f16, k.name[0] ? k.name : "Ritmo nuovo", 474, 76, WHITE, 1, 210);
    pill(654, 66, 130, 40, "Sfide", K_LEVELS, 0, 0xffffff, DARK);
    draw_grid();
    if (!toast_end) text(f15, "Clicca le caselle per mettere i colpi. Barra spaziatrice: suona e ferma. Tasti 1-7: i tamburi.", W / 2, 432, LILAC, 1, 0);
}
static void draw_game(void)
{
    char s[80];
    snprintf(s, sizeof s, "%d. %s", level + 1, LEV[level].name);
    header(s, 1);
    for (int i = 0; i < 3; i++) SDL_BlitScaled(star[i < k.stars[level]], NULL, scr, &(SDL_Rect){668 + i * 38, 14, 34, 34});
    pill(20, 66, 150, 40, running && hearing ? "Ferma" : "Ascolta", K_LISTEN, 0, running && hearing ? 0xff7a8c : SUN, DARK);
    pill(184, 66, 150, 40, running && !hearing ? "Ferma" : "Il mio", K_PLAY, 0, running && !hearing ? 0xff7a8c : 0x6fd38b, DARK);
    pill(348, 66, 110, 40, "Svuota", K_WIPE, 0, 0xffffff, DARK);
    if (won) pill(634, 66, 150, 40, level + 1 < NLEV ? "Prossima" : "Sfide", K_GONEXT, 0, SUN, DARK);
    else pill(634, 66, 150, 40, "Controlla", K_CHECK, 0, 0xffffff, DARK);
    draw_grid();
    text(f16, info, W / 2, 432, WHITE, 1, 770);
}
static void draw_examples(void)
{
    header("Esempi", 1);
    text(f18, "Scegli un ritmo, ascoltalo e cambialo come vuoi.", W / 2, 84, LILAC, 1, 0);
    for (int i = 0; i < 8; i++) {
        SDL_Rect r = {40 + i % 4 * 184, 130 + i / 4 * 150, 168, 130};
        rbox(r.x, r.y, r.w, r.h, 20, is_hover() ? 0xb48ae0 : MAUVE);
        rbox(r.x + 2, r.y + 2, r.w - 4, r.h - 4, 18, is_hover() ? MAUVE : PLUM);
        Beat b = from_text(&SHOW[i]);
        for (int v = 0, y = 0; v < NI; v++) if (b.on[v]) { for (int s = 0; s < NS; s++) box(scr, (SDL_Rect){r.x + 14 + s * 9, r.y + 16 + y * 9, 7, 7}, b.on[v] >> s & 1 ? COL[v] : NIGHT); y++; }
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
    text(f18, "Ascolta il ritmo e ricostruiscilo uguale.", W / 2, 68, LILAC, 1, 0);
    for (int i = 0; i < NLEV; i++) {
        SDL_Rect r = {22 + i % 3 * 255, 102 + i / 3 * 61, 246, 53};
        rbox(r.x, r.y, r.w, r.h, 16, is_hover() || cur == i ? 0xb48ae0 : MAUVE);
        rbox(r.x + 2, r.y + 2, r.w - 4, r.h - 4, 14, is_hover() || cur == i ? MAUVE : PLUM);
        snprintf(s, sizeof s, "%d", i + 1);
        text(f20, s, r.x + 26, r.y + 15, YELLOW, 1, 0);
        text(f15, LEV[i].name, r.x + 48, r.y + 17, WHITE, 0, 128);
        for (int j = 0; j < 3; j++) disc(scr, r.x + 190 + j * 19, r.y + 26, 7, j < k.stars[i] ? SUN : NIGHT);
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
        rbox(r.x, r.y, r.w, r.h, 18, is_hover() ? MAUVE : PLUM);
        snprintf(s, sizeof s, "%.*s", (int)SDL_min(70, strlen(works[i].name) - 4), works[i].name);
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
    if (mode == FREE) draw_free(); else if (mode == GAME) draw_game(); else if (mode == EXAMPLES) draw_examples(); else if (mode == LEVELS) draw_levels(); else draw_open();
    draw_toast(W / 2, 424);
    SDL_UpdateWindowSurface(win);
    if (getenv("EEE_TIMES")) { printf("page %d drawn in %u ms\n", mode, SDL_GetTicks() - t); fflush(stdout); }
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
static void save_beat(void)
{
    char n[80];
    SDL_Surface *old = scr, *s = SDL_CreateRGBSurfaceWithFormat(0, 608, 288, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!s) return;
    if (k.name[0]) snprintf(n, sizeof n, "%s", k.name); else free_name(n, sizeof n, "Ritmo", "png");
    if (!strstr(n, ".png")) strncat(n, ".png", sizeof n - strlen(n) - 1);
    scr = s;
    box(s, (SDL_Rect){0, 0, 608, 288}, NIGHT);
    for (int i = 0; i < NI; i++) for (int c = 0; c < NS; c++) rbox(18 + c * 36, 20 + i * 36, 30, 30, 8, k.b.on[i] >> c & 1 ? COL[i] : c / 4 % 2 ? 0x6b3490 : PLUM);
    scr = old;
    if (save_work(s, n, &k.b, sizeof k.b, MARK)) { fatto("ritmi"); n[strlen(n) - 4] = 0; snprintf(k.name, sizeof k.name, "%s", n); snprintf(info, sizeof info, "Salvato: %s", n); say(info); } else say("Non sono riuscito a salvare");
    SDL_FreeSurface(s);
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
static void toggle(int c)
{
    int i = c / NS, s = c % NS;
    if (mode == GAME && won) return;
    now()->on[i] ^= (Uint16)(1 << s);
    bad[i] &= (Uint16)~(1 << s);
    if (now()->on[i] >> s & 1 && !running) hit(i);
    if (!hearing) heard_changed();
}
static int press(int kind, int arg)
{
    if (kind != K_STEP && kind != K_HIT) toast_end = 0;
    switch (kind) {
    case K_BACK:
        stop(); shown_step = -1;
        if (mode == FREE) return 0;
        mode = mode == GAME ? LEVELS : FREE; cur = -1; memset(bad, 0, sizeof bad);
        break;
    case K_PLAY: if (running && !hearing) stop(); else start(0); break;
    case K_LISTEN: if (running && hearing) stop(); else start(1); break;
    case K_SLOW: case K_FAST: k.b.tempo = SDL_clamp(k.b.tempo + (kind == K_FAST ? 5 : -5), 60, 180); heard_changed(); break;
    case K_STEP: toggle(arg); break;
    case K_HIT: hit(arg); break;
    case K_EXAMPLES: stop(); mode = EXAMPLES; break;
    case K_OPEN: stop(); load_works(is_beat); page = 0; mode = OPEN; break;
    case K_NEW: stop(); memset(k.b.on, 0, sizeof k.b.on); k.name[0] = 0; break;
    case K_SAVE: { int any = 0; for (int i = 0; i < NI; i++) any |= k.b.on[i]; if (any) save_beat(); else say("Prima metti qualche colpo"); break; }
    case K_LEVELS: stop(); mode = LEVELS; cur = -1; break;
    case K_PICK: k.b = from_text(&SHOW[arg]); k.name[0] = 0; mode = FREE; start(0); break;
    case K_FILE: { Beat b; if (work_data(works[arg].name, &b, sizeof b, MARK) && good_beat(&b)) { k.b = b; snprintf(k.name, sizeof k.name, "%.*s", (int)SDL_min(75, strlen(works[arg].name) - 4), works[arg].name); mode = FREE; } else say("Non riesco ad aprire questo ritmo"); break; }
    case K_PREV: page--; break;
    case K_NEXT: page++; break;
    case K_LEVEL: open_level(arg); break;
    case K_CHECK: check(); break;
    case K_WIPE: if (!won) { memset(mine.on, 0, sizeof mine.on); memset(bad, 0, sizeof bad); if (!hearing) heard_changed(); } break;
    case K_GONEXT: if (level + 1 < NLEV) open_level(level + 1); else { stop(); mode = LEVELS; } break;
    }
    if (!running) shown_step = -1;
    return 1;
}
static int key(SDL_KeyboardEvent *e)
{
    SDL_Keycode s = e->keysym.sym;
    if (kit_key(e)) return 1;
    int grid = mode == FREE || mode == GAME, enter = !e->repeat && (s == SDLK_RETURN || s == SDLK_KP_ENTER), dx = (s == SDLK_RIGHT) - (s == SDLK_LEFT), dy = (s == SDLK_DOWN) - (s == SDLK_UP);
    int n = e->keysym.scancode >= SDL_SCANCODE_1 && e->keysym.scancode <= SDL_SCANCODE_7 ? (int)e->keysym.scancode - SDL_SCANCODE_1 : -1;
    if (s == SDLK_ESCAPE) return e->repeat ? 1 : press(K_BACK, 0);
    if (grid) {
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
    if (mode == FREE) {
        aiuto_say("Qui crei un ritmo di batteria. Ogni riga è uno strumento, ogni colonna un istante.");
        aiuto_item(K_HIT, -1, "Clicca il nome per sentire lo strumento, o premi i tasti da 1 a 7.");
        aiuto_item(K_STEP, -1, "Clicca una casella per metterci un colpo. Un altro clic lo toglie.");
        aiuto_item(K_PLAY, -1, "Fa partire e ferma il ritmo. Va bene anche la barra spaziatrice.");
        aiuto_area(166, 62, 160, 48, "Più lento o più veloce: il numero dice quanti battiti ci sono in un minuto.");
        aiuto_item(K_EXAMPLES, -1, "Ritmi già pronti, da ascoltare e da cambiare come vuoi.");
        aiuto_item(K_LEVELS, -1, "Nelle sfide ascolti un ritmo e lo ricostruisci a orecchio.");
        aiuto_item(K_SAVE, -1, "Salva il ritmo. Lo ritrovi con Apri.");
    } else if (mode == GAME) {
        aiuto_say("Ascolta il ritmo nascosto e ricostruiscilo nella griglia.");
        aiuto_item(K_LISTEN, -1, "Ascolta quante volte vuoi. Segui un solo strumento alla volta: è più facile.");
        aiuto_item(K_STEP, -1, "Metti i colpi dove li senti.");
        aiuto_item(K_PLAY, -1, "Il mio fa sentire quello che hai fatto tu.");
        aiuto_item(K_CHECK, -1, "Controlla dice che cosa manca e segna in rosso i colpi di troppo. Meno controlli, più stelle.");
        aiuto_item(K_GONEXT, -1, "Bravo! Passa alla prossima sfida.");
    } else if (mode == LEVELS) { aiuto_say("Le sfide vanno dalla più facile alla più difficile, ma puoi scegliere quella che vuoi."); aiuto_item(K_LEVEL, -1, "Le stelle dicono quanto sei andato bene: tre se indovini al primo controllo."); }
    else if (mode == EXAMPLES) aiuto_item(K_PICK, -1, "Clicca un ritmo per ascoltarlo. Poi cambialo come vuoi: diventa tuo.");
    else aiuto_item(K_FILE, -1, "Questi sono i ritmi che hai salvato. Clicca per aprirne uno.");
    if (!aiuto_n) aiuto_say("Qui troverai i ritmi che salvi.");
}

int main(void)
{
    kit_start("Ritmi");
    aiuto_tell = help_tips; aiuto_before = stop;
    SDL_Surface *b = pic("bg_plain");
    plain = SDL_ConvertSurface(b, scr->format, 0);
    if (!plain) return 1;
    SDL_FreeSurface(b);
    SDL_SetSurfaceBlendMode(plain, SDL_BLENDMODE_NONE);
    home[0] = pic("b_esci"); home[1] = pic("b_esci_f"); back[0] = pic("b_indietro"); back[1] = pic("b_indietro_f");
    star[0] = pic("sistema_stella0"); star[1] = pic("sistema_stella1");
    load();
    printf("ritmi ready after %u ms\n", SDL_GetTicks());
    fflush(stdout);
    draw();
    int paint = -1;                             /* dragging over the steps: 1 puts, 0 takes away */
    for (;;) {
        SDL_Event ev;
        int again = 0;
        if (SDL_WaitEventTimeout(&ev, running ? 12 : 400)) do switch (ev.type) {
            case SDL_QUIT: stop(); store(); return 0;
            case SDL_WINDOWEVENT: again = 1; break;
            case SDL_KEYDOWN: if (!key(&ev.key)) { store(); return 0; } again = 1; break;
            case SDL_MOUSEMOTION: {
                int h = at(ev.motion.x, ev.motion.y);
                if (cur >= 0 && (mode == FREE || mode == GAME)) { cur = -1; again = 1; }
                if (!(ev.motion.state & SDL_BUTTON_LMASK)) paint = -1;
                if (h != hover) { hover = h; again = 1; if (paint >= 0 && h >= 0 && items[h].kind == K_STEP) { int c = items[h].arg; if ((now()->on[c / NS] >> c % NS & 1) != paint) toggle(c); } }
                break; }
            case SDL_MOUSEBUTTONDOWN: {
                if (ev.button.button != SDL_BUTTON_LEFT) break;
                int i = at(ev.button.x, ev.button.y);
                if (i >= 0 && items[i].kind == K_STEP) paint = !(now()->on[items[i].arg / NS] >> items[i].arg % NS & 1);
                if (i >= 0 && !press(items[i].kind, items[i].arg)) { store(); return 0; }
                again = 1;
                break; }
            case SDL_MOUSEBUTTONUP: paint = -1; break;
        } while (SDL_PollEvent(&ev));
        silent_clock();
        static Beat kept;                       /* if the battery dies, only some seconds are lost */
        static Uint32 kept_at;
        if (mode == FREE && SDL_GetTicks() - kept_at > 8000 && memcmp(&kept, &k.b, sizeof kept)) { store(); kept = k.b; kept_at = SDL_GetTicks(); }
        if (toast_end && SDL_TICKS_PASSED(SDL_GetTicks(), toast_end)) { toast_end = 0; again = 1; }
        if (running && mode == GAME && hearing && rounds >= 2) { stop(); shown_step = -1; again = 1; }      /* twice is enough */
        int s = running ? step : -1;
        if (again) {
            int x, y;
            if (mode == FREE || mode == GAME) shown_step = s;
            draw();
            SDL_GetMouseState(&x, &y);
            int h = at(x, y);
            if (h != hover) { hover = h; draw(); }
        } else if (s != shown_step && (mode == FREE || mode == GAME)) draw_step(s);
    }
}
