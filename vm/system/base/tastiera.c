/* Tastiera: a piano played with the computer's keys or the mouse, with recording. */
#include "kit.h"
#include "premi.h"
#include "comune.h"
#include "tastiera_suono.h"

#define NKEY 29                         /* two octaves and a bit: Do ... Mi */
#define KX 9
#define KY 300
#define KW 46
#define KH 174
#define BW 30
#define BH 106
#define SKY 118
#define SKYH 182
#define SPEED .055f                     /* how fast the notes fly up, pixels per ms */
#define NBAR 160
#define PER 8
#define NLOG 200
#define SHY (SKY + 36)                  /* the sheet with the staff */
#define COLS 24
#define PICW 640                        /* not the size of a Disegno sheet: there it opens as a copy */
#define PICH 400
#define MARK "EEETAST1"
#define FULL "Non riesco a salvare: forse il disco è pieno"

enum { B_HOME, B_ANNULLA, B_RIFAI, B_NUOVO, B_APRI, B_SALVA, B_PRIMA, B_DOPO, B_INDIETRO, B_REG, B_FERMAREG, B_ASCOLTA, B_FERMA, B_IMPARA, B_CANZONE, B_SUONA, B_FERMASUONA, B_ANCORA, B_ALTRA, NBTN };
enum { K_BTN, K_INST, K_OCT, K_VIEW, K_WORK, K_TAB, K_LESSON, K_MENU, K_LEVEL, K_NONE };
enum { IDLE, PLAY, REC, GAME };
enum { WAITING, PERFETTO, BUONO, VELOCE, LENTO, OPS };                       /* how a note of the game was played */

typedef struct { SDL_Rect r; int kind, arg; } Item;
typedef struct { int note, voice, rec, bar; } Held;                          /* a key held down now; note 0 = none */
typedef struct { Uint32 a, b; int note, live; } Written;                     /* a note on the staff: from a to b, still held when live */
typedef struct { Uint32 a, b; int k, live, used; } Bar;                      /* a flying note: from a to b on the clock */

static const char *BTN[NBTN] = {"b_esci", "b_annulla", "b_rifai", "b_nuovo", "b_apri", "b_salva", "b_prima", "b_dopo", "b_indietro",
    "tastiera_registra", "tastiera_fermareg", "tastiera_ascolta", "tastiera_ferma", "tastiera_impara", "tastiera_impara_canzone", "tastiera_suona", "tastiera_fermasuona", "tastiera_ancora", "tastiera_altra"};
static const char *INST[NINST] = {"Piano", "Organo", "Carillon", "Chitarra", "Spazio"};
static const char *IPIC[NINST] = {"piano", "organo", "carillon", "chitarra", "spazio"};
static const char *OCT[3] = {"Grave", "Medio", "Acuto"};
static const char *NAME[12] = {"Do", "", "Re", "", "Mi", "Fa", "", "Sol", "", "La", "", "Si"};
static const Uint32 COL[12] = {0xff6b63, 0xff8658, 0xff9d4d, 0xffb954, 0xffd45c, 0x8fdc5a, 0x7fd7ac, 0x6fd3ff, 0x94baff, 0xb9a2ff, 0xdc98e8, 0xff8fd0};
static const char *SHARP[12] = {"", "Do#", "", "Re#", "", "", "Fa#", "", "Sol#", "", "La#", ""};
static const Uint8 BLACK[12] = {0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0};
/* Melodies to learn, all in the public domain. Each note is its key on the piano (as below) and its length; - is a pause. */
#define NLESSON 6
static const struct { const char *name; int unit; const char *notes; } LESSON[NLESSON] = {
    {"Fra Martino", 260, "Q2 W2 E2 Q2 Q2 W2 E2 Q2 E2 R2 T4 E2 R2 T4 T1 Y1 T1 R1 E2 Q2 T1 Y1 T1 R1 E2 Q2 Q2 B2 Q4 Q2 B2 Q4"},
    {"Brilla stellina", 260, "Q2 Q2 T2 T2 Y2 Y2 T4 R2 R2 E2 E2 W2 W2 Q4 T2 T2 R2 R2 E2 E2 W4 T2 T2 R2 R2 E2 E2 W4 Q2 Q2 T2 T2 Y2 Y2 T4 R2 R2 E2 E2 W2 W2 Q4"},
    {"Inno alla gioia", 240, "E2 E2 R2 T2 T2 R2 E2 W2 Q2 Q2 W2 E2 E3 W1 W4 E2 E2 R2 T2 T2 R2 E2 W2 Q2 Q2 W2 E2 W3 Q1 Q4 "
        "W2 W2 E2 Q2 W2 E1 R1 E2 Q2 W2 E1 R1 E2 W2 Q2 W2 B4 E2 E2 R2 T2 T2 R2 E2 W2 Q2 Q2 W2 E2 W3 Q1 Q4"},
    {"Jingle Bells", 240, "E2 E2 E4 E2 E2 E4 E2 T2 Q3 W1 E8 R2 R2 R3 R1 R2 E2 E2 E1 E1 E2 W2 W2 E2 W4 T4 "
        "E2 E2 E4 E2 E2 E4 E2 T2 Q3 W1 E8 R2 R2 R3 R1 R2 E2 E2 E1 E1 T2 T2 R2 W2 Q8"},
    {"Tanti auguri", 130, "B3 B1 N4 B4 Q4 M8 B3 B1 N4 B4 W4 Q8 B3 B1 T4 E4 Q4 M4 N4 R3 R1 E4 Q4 W4 Q8"},
    {"Per Elisa", 190, "E1 31 E1 31 E1 M1 W1 Q1 N2 -1 Z1 C1 N1 M2 -1 C1 H1 M1 Q2 -1 C1 E1 31 E1 31 E1 M1 W1 Q1 N2 -1 Z1 C1 N1 M2 -1 C1 Q1 M1 N4"},
};
static const char KEYS[] = "ZSXDCVGBHNJMQ2W3ER5T6Y7UI9O0P";

/* places on the keyboard, so every language works. The first 29 are written on the piano; the rest repeat its middle. */
static const struct { SDL_Scancode s; int k; } PLACE[] = {
    {SDL_SCANCODE_Z, 0}, {SDL_SCANCODE_S, 1}, {SDL_SCANCODE_X, 2}, {SDL_SCANCODE_D, 3}, {SDL_SCANCODE_C, 4}, {SDL_SCANCODE_V, 5},
    {SDL_SCANCODE_G, 6}, {SDL_SCANCODE_B, 7}, {SDL_SCANCODE_H, 8}, {SDL_SCANCODE_N, 9}, {SDL_SCANCODE_J, 10}, {SDL_SCANCODE_M, 11},
    {SDL_SCANCODE_Q, 12}, {SDL_SCANCODE_2, 13}, {SDL_SCANCODE_W, 14}, {SDL_SCANCODE_3, 15}, {SDL_SCANCODE_E, 16}, {SDL_SCANCODE_R, 17},
    {SDL_SCANCODE_5, 18}, {SDL_SCANCODE_T, 19}, {SDL_SCANCODE_6, 20}, {SDL_SCANCODE_Y, 21}, {SDL_SCANCODE_7, 22}, {SDL_SCANCODE_U, 23},
    {SDL_SCANCODE_I, 24}, {SDL_SCANCODE_9, 25}, {SDL_SCANCODE_O, 26}, {SDL_SCANCODE_0, 27}, {SDL_SCANCODE_P, 28},
    {SDL_SCANCODE_COMMA, 12}, {SDL_SCANCODE_L, 13}, {SDL_SCANCODE_PERIOD, 14}, {SDL_SCANCODE_SEMICOLON, 15}, {SDL_SCANCODE_SLASH, 16}};

static SDL_Surface *btn[NBTN][2], *icon[NINST], *bigicon[NINST], *star[2], *up[NKEY], *downp[NKEY], *sky, *leaf, *strip, *sheet, *clef, *sharp, *head[12][2], *viewpic[2], *card, *card_f, *bg_plain, *thumbs[PER];
static TTF_Font *f13;
static Item items[64];
static int nitems, hover = -1, opening, page;
static int inst, oct = 1, mode, armed, running, started_playing;
static Song so;
static Note list[MAXNOTE];                      /* what is playing now, in order of time */
static int nlist, li;
static Uint32 t0, length;                       /* clock time of the start of the song; its length in ms */
static Held held[SDL_NUM_SCANCODES], mouse;
static int mouse_down;
static Bar bars[NBAR];
static int only_play;                           /* started by "I miei lavori" with the name of a song: plays it, changes nothing */
static int nextbar, saved = 1, drafted;
static int staff;                               /* the middle shows 0 flying notes, 1 the staff */
static Written wrote[NLOG];                     /* what was played by hand or sounded while recording */
static int song_oct = 1;                        /* the octave that holds most notes of the song */
static int lesson, next_note, tab;              /* lesson: 1 + the melody being learnt, 0 for none; the note to play now */
static SDL_Surface *lesson_pic[NLESSON];
static int menu, result, choosing;              /* the instruments are shown; the marks of the last game; picking a song for the game */
static int level, gi;                           /* 0 easy, 1 medium, 2 hard (as written), 3 faster still; the first note of the game not yet gone */
static Uint8 mark[MAXNOTE];
static int marks[6], points, in_row, shift;      /* shift: how late all presses were together, for the log */
static int said, said_key;                      /* the last rating and its key */
static Uint32 said_at;
static int nwrote, turned;                      /* turned: the first note of the page of the song on the staff */
static Uint32 changed_at;
static char name[256];

/* ---------------------------------------------------------------- sound (in tastiera_suono.h; runs in its own thread: lock before touching it) */
static SDL_AudioDeviceID dev;
static int samples = 512;
static void open_sound(void)
{
    SDL_AudioSpec want = {.freq = RATE, .format = AUDIO_S16SYS, .channels = 1, .samples = (Uint16)samples, .callback = sound};
    dev = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);
    if (dev) SDL_PauseAudioDevice(dev, 0); else fprintf(stderr, "sound: %s\n", SDL_GetError());
}
static void hush(void)                          /* stops the song, not what the fingers hold */
{
    SDL_LockAudioDevice(dev);
    went = go = 0;
    for (int i = 0; i < NVOICE; i++) if (voice[i].stop) { voice[i].stop = 0; voice[i].off = 1; voice[i].fall = SDL_min(voice[i].fall, .9985f); }
    SDL_UnlockAudioDevice(dev);
}

/* ---------------------------------------------------------------- the song */
static int fold(int k) { while (k < 0) k += 12; while (k >= NKEY) k -= 12; return k; }     /* a note outside the piano shows one octave away */

/* a drawing of the notes inside r: time to the right, pitch up */
static void paint_song(SDL_Surface *to, SDL_Rect r, int thick, int least)
{
    int lo = 127, hi = 0;
    for (int i = 0; i < nlist; i++) { lo = SDL_min(lo, list[i].note); hi = SDL_max(hi, list[i].note); }
    int mid = (lo + hi) / 2;
    if (hi - lo < 16) { lo = mid - 8; hi = lo + 16; }
    for (int i = 0; i < nlist; i++) {
        double s = (double)r.w / SDL_max(length, 4000);
        int x = r.x + (int)(list[i].at * s), w = SDL_max(least, (int)(list[i].len * s) - 1);
        w = SDL_min(w, r.x + r.w - x);
        int y = r.y + (hi - list[i].note) * (r.h - thick) / (hi - lo);
        Uint32 c = COL[list[i].note % 12];
        if (thick > 6 && w > 4) { box(to, (SDL_Rect){x + 2, y, w - 4, thick}, c); box(to, (SDL_Rect){x + 1, y + 1, w - 2, thick - 2}, c); box(to, (SDL_Rect){x, y + 2, w, thick - 4}, c); }
        else box(to, (SDL_Rect){x, y, w, thick}, c);
    }
}
static void arrange(void)                       /* after every change: the parts not taken away, in order */
{
    nlist = in_order(&so, list, &length);
    int in[3] = {0};
    for (int i = 0; i < nlist; i++) for (int o = 0; o < 3; o++) in[o] += fold(list[i].note - 48 - 12 * o) == list[i].note - 48 - 12 * o;
    song_oct = in[1] >= in[0] && in[1] >= in[2] ? 1 : in[0] >= in[2] ? 0 : 2;
    box(strip, (SDL_Rect){0, 0, strip->w, strip->h}, NIGHT);
    paint_song(strip, (SDL_Rect){6, 3, strip->w - 12, strip->h - 6}, 3, 2);
}
static void changed(void) { nwrote = turned = 0; arrange(); saved = drafted = 0; changed_at = SDL_GetTicks(); }

static SDL_Surface *picture(void)               /* the song as a picture for "I miei lavori" */
{
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, PICW, PICH, 32, SDL_PIXELFORMAT_XRGB8888);
    if (!s) return NULL;
    put(leaf, s, 0, 0);
    paint_song(s, (SDL_Rect){24, 24, PICW - 48, 280}, 12, 10);
    return s;
}
static int save(void)                           /* returns 0 when it could not be saved */
{
    if (saved || (!*name && !so.shown)) return 1;
    if (!*name) free_name(name, sizeof name, "Canzone", "png");
    SDL_Surface *s = picture();
    if (!s) return 0;
    Uint32 t = SDL_GetTicks();
    int ok = save_work(s, name, &so, sizeof so, MARK);
    SDL_FreeSurface(s);
    if (!ok) { changed_at = SDL_GetTicks() + 20000; return 0; }
    printf("saved in %u ms\n", SDL_GetTicks() - t); fflush(stdout);
    bozza_via();
    return saved = 1;
}
static int unsaved(void) { return !saved && (*name || so.shown); }
static int draft(void)                          /* not in "I miei lavori": only for a power cut or when the time is over */
{
    static SDL_Surface *s;                      /* nobody sees the picture of a draft: a tiny one is quick to make */
    if (saved || drafted) return 1;
    drafted = 1;
    if (!unsaved()) { bozza_via(); return 1; }
    if (!s) s = SDL_CreateRGBSurfaceWithFormat(0, 8, 8, 32, SDL_PIXELFORMAT_ARGB8888);
    if (s && bozza_salva(s, name, &so, sizeof so, MARK)) return 1;
    drafted = 0; changed_at = SDL_GetTicks() + 20000;
    return 0;
}
/* before another song takes its place; returns 0 to stay here */
static int may_go(void)
{
    if (!unsaved()) { if (!saved) bozza_via(); return 1; }
    int a = chiedi_salva("Se salvi, ritrovi la canzone in I miei lavori.");
    if (a == RESTA) return 0;
    if (a == SALVA) { if (save()) return 1; say(FULL); return 0; }
    bozza_via(); saved = 1;
    return 1;
}
static void blank(void) { nwrote = turned = lesson = next_note = result = 0; memset(&so, 0, sizeof so); *name = 0; saved = 1; arrange(); }
static int load(const char *n)
{
    static Song s;
    if (!work_data(n, &s, sizeof s, MARK) || !good_song(&s)) return 0;
    so = s; saved = 1; nwrote = turned = lesson = result = 0;
    snprintf(name, sizeof name, "%s", n);
    arrange();
    oct = song_oct;
    return 1;
}
static void open_lesson(int l)
{
    Uint32 at = 0;
    blank();
    for (const char *c = LESSON[l].notes; *c; c += c[2] ? 3 : 2) {
        Uint32 len = (Uint32)((c[1] - '0') * LESSON[l].unit);
        const char *k = strchr(KEYS, *c);
        if (k && *c != '-') so.note[so.n++] = (Note){at, (Uint16)(len * 9 / 10), (Uint8)(60 + (k - KEYS)), 0};
        at += len;
    }
    so.takes = so.shown = 1;                    /* saved stays 1: only what is recorded on top makes a new song */
    lesson = l + 1; inst = 0;
    arrange();
    oct = song_oct;
}
static int is_song(const char *n) { return is_picture(n) && work_data(n, NULL, 0, MARK); }

/* ---------------------------------------------------------------- playing and recording */
static int now_ms(void)                         /* where we are in the song, as heard now */
{
    if (mode != IDLE && !running && !armed) {   /* the sound thread says when the song really starts */
        SDL_LockAudioDevice(dev);
        if (went) { t0 = went_at; running = 1; }
        SDL_UnlockAudioDevice(dev);
        if (!dev) { t0 = SDL_GetTicks(); running = 1; }
    }
    int t = (int)(SDL_GetTicks() - t0);
    return running ? SDL_max(0, t) : 0;
}
static void start_song(void)
{
    SDL_LockAudioDevice(dev);
    give_notes(list, nlist);
    SDL_UnlockAudioDevice(dev);
    li = 0; running = 0;
}
static void write_note(int note, Uint32 a, Uint32 b, int live)
{
    if (nwrote == NLOG) { nwrote = NLOG / 2; memmove(wrote, wrote + NLOG - nwrote, nwrote * sizeof *wrote); }
    wrote[nwrote++] = (Written){a, b, note, live};
}
static void let_go(Held *h)
{
    if (!h->note) return;
    SDL_LockAudioDevice(dev); voice_off(h->voice); SDL_UnlockAudioDevice(dev);
    Uint32 t = SDL_GetTicks();
    if (bars[h->bar].live == h->voice) { bars[h->bar].live = 0; bars[h->bar].b = t; }
    for (int i = 0; i < nwrote; i++) if (wrote[i].live == h->voice) { wrote[i].live = 0; wrote[i].b = t; }
    if (h->rec >= 0 && mode == REC) so.note[h->rec].len = (Uint16)SDL_clamp(now_ms() - (int)so.note[h->rec].at, 40, 65000);
    h->note = 0;
}
static void let_all_go(void)
{
    for (int i = 0; i < SDL_NUM_SCANCODES; i++) let_go(&held[i]);
    let_go(&mouse);
    mouse_down = 0;
}
static void stop(void)
{
    if (mode == IDLE) return;
    int was = mode, t = now_ms();
    if (started_playing || was == PLAY) nwrote = 0;     /* the staff goes back to the song */
    turned = 0;
    if (was == REC) {                           /* notes still held end here */
        for (int i = 0; i < SDL_NUM_SCANCODES; i++) if (held[i].note && held[i].rec >= 0) { so.note[held[i].rec].len = (Uint16)SDL_clamp(t - (int)so.note[held[i].rec].at, 40, 65000); held[i].rec = -1; }
        if (mouse.note && mouse.rec >= 0) { so.note[mouse.rec].len = (Uint16)SDL_clamp(t - (int)so.note[mouse.rec].at, 40, 65000); mouse.rec = -1; }
        if (started_playing) { lesson = 0; changed(); say(so.shown > 1 ? "Parte aggiunta! Premi Ascolta" : "Fatto! Premi Ascolta"); }
    }
    mode = IDLE; armed = running = started_playing = 0;
    hush();
    for (int i = 0; i < NBAR; i++) if (bars[i].used && !bars[i].live && (int)(bars[i].b - SDL_GetTicks()) > 0) bars[i].b = SDL_GetTicks();
}
static int new_bar(int k, Uint32 a, Uint32 b, int live)
{
    int i = nextbar;
    nextbar = (nextbar + 1) % NBAR;
    bars[i] = (Bar){a, b, k, live, 1};
    return i;
}
static void game_press(int k);
static void strike(Held *h, int k)
{
    int note = 48 + 12 * oct + k, i;
    let_go(h);
    if (mode == GAME) game_press(k);
    if (mode == REC && armed) { armed = 0; running = 1; t0 = SDL_GetTicks(); }
    h->rec = -1;
    if (mode == REC) {
        if (!started_playing) {                 /* the first note of a new part: parts taken away before are gone for good */
            Uint32 n = 0;
            for (Uint32 j = 0; j < so.n; j++) if ((so.note[j].how >> 4) < so.shown) so.note[n++] = so.note[j];
            so.n = n; so.takes = ++so.shown; started_playing = 1;
        }
        if (so.n < MAXNOTE) { h->rec = (int)so.n; so.note[so.n++] = (Note){(Uint32)now_ms(), 40, (Uint8)note, (Uint8)(inst | (so.shown - 1) << 4)}; }
    }
    SDL_LockAudioDevice(dev); i = voice_on(note, inst, 0); SDL_UnlockAudioDevice(dev);
    h->note = note; h->voice = i;
    h->bar = new_bar(k, SDL_GetTicks(), 0, i);
    if (lesson && mode == IDLE) {               /* learning: wait for the right key */
        if (k == fold(list[next_note].note - 48 - 12 * oct) && ++next_note == nlist) { next_note = turned = 0; fatto("tastiera"); say("Evviva! L'hai suonata tutta!"); }
    } else if (mode == IDLE || mode == REC) write_note(note, SDL_GetTicks(), 0, i);
}
static void record(void)
{
    if (so.shown == MAXTAKE) { say("Questa canzone ha già 15 parti"); return; }
    if (so.n >= MAXNOTE - 50) { say("Questa canzone è piena di note!"); return; }
    let_all_go();
    mode = REC; started_playing = 0; toast_end = 0; nwrote = 0;
    if (nlist) { armed = 0; start_song(); say("Suona sopra la tua canzone"); }
    else armed = 1;
}
static void play(void)
{
    if (!nlist) { say("Prima registra qualcosa!"); return; }
    mode = PLAY; armed = 0; toast_end = 0; nwrote = turned = 0;
    start_song();
}
/* ---------------------------------------------------------------- the game: notes fall on their key */
#define FALL 2200                               /* ms from the top to the keys */
#define NEAR 320                                /* further than this from its moment a key does not count */
static const float SLOWER[4] = {2, 1.4f, 1, .8f};
static const char *LEVEL[4] = {"Facile", "Medio", "Difficile", "Esperto"};
static const char *RATING[6] = {"", "Perfetto!", "Buono", "Veloce", "Lento", "Ops!"};
static const Uint32 RCOL[6] = {0, 0xffd45c, 0x8fdc5a, 0x6fd3ff, 0xff9d4d, 0xff8fd0};
static const int WORTH[6] = {0, 100, 70, 40, 40, 0};

static int game_ms(void) { return (int)(SDL_GetTicks() - t0); }         /* below 0 before the start */
static int game_at(int i) { return (int)(list[i].at * SLOWER[level]); }
static int key_of(int i) { return fold(list[i].note - 48 - 12 * oct); }
static void start_game(void)
{
    if (!nlist) { say("Questa canzone è vuota"); return; }
    let_all_go();
    memset(mark, 0, sizeof mark); memset(marks, 0, sizeof marks);
    points = in_row = shift = gi = said = result = menu = 0;
    toast_end = 0; nwrote = 0; next_note = turned = 0;
    oct = song_oct;
    mode = GAME; armed = running = started_playing = 0;
    t0 = SDL_GetTicks() + 3000;
}
static void rate(int i, int how, int k)         /* i = -1: a key that no note asked for */
{
    if (i >= 0) { mark[i] = (Uint8)how; marks[how]++; points += WORTH[how]; }
    in_row = how == OPS ? 0 : in_row + 1;
    said = how; said_key = k; said_at = SDL_GetTicks();
}
static void game_press(int k)
{
    int t = game_ms(), found = -1, off = NEAR + 1;
    for (int i = gi; i < nlist && game_at(i) <= t + NEAR; i++) {
        int d = abs(t - game_at(i));
        if (!mark[i] && key_of(i) == k && d < off) { found = i; off = d; }
    }
    if (found < 0) { if (t > -500) rate(-1, OPS, k); return; }
    shift += t - game_at(found);
    if (getenv("EEE_TIMES")) printf("%+d ", t - game_at(found));
    rate(found, off <= 90 ? PERFETTO : off <= 180 ? BUONO : t < game_at(found) ? VELOCE : LENTO, k);
}
static void game_follow(void)
{
    int t = game_ms();
    for (int i = gi; i < nlist && game_at(i) < t - NEAR; i++) if (!mark[i]) rate(i, OPS, key_of(i));
    while (gi < nlist && mark[gi]) gi++;
    if (gi == nlist && t > (int)(length * SLOWER[level]) + 900) {
        int hit = nlist - marks[OPS];
        stop(); result = 1; if (hit * 2 > nlist) fatto("tastiera");
        if (getenv("EEE_TIMES")) { printf("game: %d notes, %d played, %+d ms on average\n", nlist, hit, hit ? shift / hit : 0); fflush(stdout); }
    }
}
static void follow(void)                        /* sends up the notes of the song when their time comes */
{
    if (mode == GAME) { game_follow(); return; }
    if (mode == IDLE || armed) return;
    int t = now_ms();
    if (!running) return;
    for (; li < nlist && (int)list[li].at <= t; li++) {
        new_bar(fold(list[li].note - 48 - 12 * oct), t0 + list[li].at, t0 + list[li].at + list[li].len, 0);
        if (mode == REC) write_note(list[li].note, t0 + list[li].at, t0 + list[li].at + list[li].len, 0);
    }
    if (mode == PLAY && t > (int)length + 400) { stop(); return; }
    if (mode == REC && (t > MAXMS || so.n >= MAXNOTE)) { stop(); say("La canzone è lunghissima: mi fermo qui"); }
}

/* ---------------------------------------------------------------- the page */
static void add(int kind, int arg, SDL_Rect r) { if (nitems < (int)SDL_arraysize(items)) items[nitems++] = (Item){r, kind, arg}; }
static int is_hover(void) { return hover == nitems; }
static void rbox(int x, int y, int w, int h, int r, Uint32 c)
{
    disc(scr, x + r - .5, y + r - .5, r, c); disc(scr, x + w - r - .5, y + r - .5, r, c); disc(scr, x + r - .5, y + h - r - .5, r, c); disc(scr, x + w - r - .5, y + h - r - .5, r, c);
    box(scr, (SDL_Rect){x + r, y, w - 2 * r, h}, c); box(scr, (SDL_Rect){x, y + r, w, h - 2 * r}, c);
}
static void button(int id, int x, int y, int on)
{
    SDL_SetSurfaceAlphaMod(btn[id][0], on ? 255 : 90);
    put(btn[id][on && is_hover()], scr, x - 8, y - 8);
    add(on ? K_BTN : K_NONE, id, (SDL_Rect){x, y, btn[id][0]->w - 16, 44});
}
static int white_no(int k) { int n = 0; for (int i = 0; i < k; i++) n += !BLACK[i % 12]; return n; }
static SDL_Rect key_rect(int k)
{
    int n = white_no(k);
    return BLACK[k % 12] ? (SDL_Rect){KX + n * KW - BW / 2, KY, BW, BH} : (SDL_Rect){KX + n * KW, KY, KW, KH};
}
static void make_keys(void)                     /* every key with its letter, up and pressed */
{
    SDL_Surface *page_ = scr, *b = pic("tastiera_nero"), *w = pic("tastiera_bianco");
    for (int k = 0; k < NKEY; k++) for (int d = 0; d < 2; d++) {
        char s[40], letter[16];
        int blk = BLACK[k % 12];
        SDL_Rect r = key_rect(k);
        snprintf(s, sizeof s, "tastiera_giu%d", k % 12);
        SDL_Surface *p = d ? pic(s) : blk ? b : w;
        scr = SDL_CreateRGBSurfaceWithFormat(0, r.w, r.h, 32, SDL_PIXELFORMAT_ARGB8888);
        SDL_FillRect(scr, NULL, blk ? 0 : 0xff000000 | NIGHT);
        SDL_SetSurfaceBlendMode(p, blk ? SDL_BLENDMODE_NONE : SDL_BLENDMODE_BLEND);
        put(p, scr, 0, 0);
        if (d) SDL_FreeSurface(p);
        const char *n = SDL_GetKeyName(SDL_GetKeyFromScancode(PLACE[k].s));     /* as printed on this keyboard */
        snprintf(letter, sizeof letter, "%s", *n && TTF_FontHeight(f16) && SDL_utf8strlen(n) == 1 ? n : SDL_GetScancodeName(PLACE[k].s));
        if (blk) text(f16, letter, BW / 2, 70 + d * 4, d ? DARK : WHITE, 1, 0);
        else {
            int y = d * 5;
            rbox(10, 108 + y, 26, 26, 7, d ? 0xffffff : CREAM);
            text(f16, letter, KW / 2, 111 + y, DARK, 1, 0);
            text(f16, NAME[k % 12], KW / 2, 139 + y, DARK, 1, 0);
        }
        SDL_SetSurfaceBlendMode(scr, blk ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE);
        *(d ? &downp[k] : &up[k]) = scr;
    }
    SDL_FreeSurface(b); SDL_FreeSurface(w);
    scr = page_;
}
static int moving(void)
{
    if (mode == PLAY || mode == GAME || (mode == REC && !armed)) return 1;
    for (int i = 0; i < NBAR; i++) if (bars[i].used) return 1;
    return 0;
}
static int inviting(void) { return mode == IDLE && !menu && !staff && !nlist && !nwrote && !moving(); }
static void clock_text(char *s, size_t n, int ms) { snprintf(s, n, "%d:%02d", ms / 60000, ms / 1000 % 60); }

/* ---------------------------------------------------------------- the staff */
typedef struct { int first, n, w; char names[40]; } Column;             /* notes struck together stand above each other */

static int high;                                /* the octave the staff is written in: the song has its own */
static Written song_note(int i) { return (Written){list[i].at, list[i].at + list[i].len, list[i].note, 0}; }
static Written on_staff(int song, int i) { return song ? song_note(i) : wrote[i]; }
static Column column(int song, int first, int total)
{
    Column c = {first, 0, 0, ""};
    Uint32 a = on_staff(song, first).a;
    int here[NKEY] = {0}, seen[12] = {0}, w = 0;
    while (first + c.n < total && on_staff(song, first + c.n).a - a < 60) here[fold(on_staff(song, first + c.n++).note - 48 - 12 * high)] = 1;
    for (int k = 0, shown = 0; k < NKEY && shown < 4; k++) {           /* from low to high, each name once */
        if (!here[k] || seen[k % 12]++) continue;
        size_t l = strlen(c.names);
        snprintf(c.names + l, sizeof c.names - l, "%s%s", l ? " " : "", BLACK[k % 12] ? SHARP[k % 12] : NAME[k % 12]);
        shown++;
    }
    TTF_SizeUTF8(f13, c.names, &w, NULL);
    c.w = SDL_max(43, w + 12);
    return c;
}
static int step_y(int step) { return SHY + 108 - 6 * step; }            /* step 0 is the Do under the staff, 1 the Re... */

static void draw_column(int song, Column *c, int x, Uint32 now)
{
    int lo = 99, hi = -1, before = -9, side = 0, longest = 0, y;
    for (int i = 0; i < c->n; i++) {
        int st = white_no(fold(on_staff(song, c->first + i).note - 48 - 12 * high) + 1) - 1;
        lo = SDL_min(lo, st); hi = SDL_max(hi, st);
    }
    if (lo == 0) box(scr, (SDL_Rect){x - 14, step_y(0) - 1, 28, 2}, 0xb7a3cc);
    for (int l = 12; l <= hi; l += 2) box(scr, (SDL_Rect){x - 14, step_y(l) - 1, 28, 2}, 0xb7a3cc);
    int stem_up = lo + hi < 12, sx = stem_up ? x + 7 : x - 8;
    for (int i = 0; i < c->n; i++) { Written q = on_staff(song, c->first + i); longest = SDL_max(longest, (int)((q.live ? now : q.b) - q.a)); }
    if (longest < 1600) {                       /* like real music: short notes are full, long ones empty, the longest have no stem */
        int top = step_y(hi), end = step_y(lo);
        if (stem_up) top -= 32; else end += 32;
        box(scr, (SDL_Rect){sx, top, 2, end - top}, NIGHT);
    }
    for (int k = 0; k < NKEY; k++) for (int i = 0; i < c->n; i++) {     /* from low to high; neighbours stand side by side */
        Written q = on_staff(song, c->first + i);
        if (fold(q.note - 48 - 12 * high) != k) continue;
        int st = white_no(k + 1) - 1;
        side = st - before <= 1 && !side;
        before = st; y = step_y(st);
        put(head[k % 12][longest >= 800], scr, x - 10 + side * 15, y - 8);
        if (BLACK[k % 12]) put(sharp, scr, x - 22, y - 11);
        break;
    }
    text(f13, c->names, x, SHY + 121, DARK, 1, 0);
}
static void draw_staff(Uint32 now)
{
    Column c[COLS];
    int song = mode == PLAY || (mode == IDLE && !nwrote), total = song ? nlist : nwrote, room = song ? 610 : 600, n = 0, w = 0, lit = -1;
    high = song && nlist ? song_oct : oct;
    put(sheet, scr, KX, SHY);
    put(clef, scr, KX + 12, SHY + 12);
    if (high != 1) text(f13, "8", KX + 36, high ? SHY + 6 : SHY + 104, DARK, 1, 0);      /* the little 8 of a higher or lower clef */
    if (!total) return;
    if (song) {
        int t = mode == PLAY ? now_ms() : 0, at_ = 0, learn = lesson && mode == IDLE;
        if (learn) at_ = next_note;
        else while (at_ + 1 < nlist && (int)list[at_ + 1].at <= t) at_++;
        for (;;) {                              /* turn the page before the last note, so there is always something to read ahead */
            for (n = 0, w = 0; n < COLS; n++) {
                int i = n ? c[n - 1].first + c[n - 1].n : turned;
                if (i >= total) break;
                c[n] = column(1, i, total);
                if (w + c[n].w > room) break;
                w += c[n].w;
            }
            int more = n && c[n - 1].first + c[n - 1].n < total;
            if (n < 3 || !more || at_ < c[n - 1].first) break;
            turned = c[n - 1].first;
        }
        for (int i = 0; learn && i < n; i++) if (at_ >= c[i].first) lit = i;
        if (mode == PLAY && running) for (int i = 0; i < n; i++) if (at_ >= c[i].first && (int)list[c[i].first].at <= t) lit = i;
    } else {                                    /* the last notes that fit */
        static int start[NLOG];
        int m = 0;
        for (int i = SDL_max(0, total - 72); i < total; m++) { start[m] = i; i += column(0, i, total).n; }
        while (n < m && n < COLS) {
            Column k = column(0, start[m - 1 - n], total);
            if (w + k.w > room) break;
            memmove(c + 1, c, n * sizeof *c);
            c[0] = k; w += k.w; n++;
        }
        for (int j = 0; n && j < c[n - 1].n; j++) if (wrote[c[n - 1].first + j].live) lit = n - 1;
    }
    for (int i = 0, x = KX + 66; i < n; x += c[i++].w) {
        if (i == lit) box(scr, (SDL_Rect){x + 1, SHY + 4, c[i].w - 2, 134}, 0xffe39a);
        if (i == lit) for (int l = 0; l < 5; l++) box(scr, (SDL_Rect){x + 1, SHY + 95 - 12 * l, c[i].w - 2, 2}, 0xb7a3cc);
        draw_column(song, &c[i], x + c[i].w / 2, now);
    }
}

/* ---------------------------------------------------------------- the game and the windows over the sky */
static void draw_note(int k, int y, int h, Uint32 c)
{
    SDL_Rect q = key_rect(k);
    int wide = BLACK[k % 12] ? 20 : 32, x = q.x + (q.w - wide) / 2;
    box(scr, (SDL_Rect){x, y + 4, wide, h - 8}, c);
    box(scr, (SDL_Rect){x + 1, y + 2, wide - 2, h - 4}, c);
    box(scr, (SDL_Rect){x + 3, y, wide - 6, h}, c);
}
static void draw_game(int *hint)
{
    char s[60];
    int t = game_ms();
    for (int pass = 0; pass < 2; pass++) for (int i = gi; i < nlist && game_at(i) < t + FALL; i++) {
        int k = key_of(i), left = game_at(i) - t;
        if (BLACK[k % 12] != pass || mark[i]) continue;                 /* played notes disappear */
        int h = SDL_clamp((int)(list[i].len * SLOWER[level] * SKYH / FALL) - 3, 10, 120);
        draw_note(k, KY - left * SKYH / FALL - h, h, COL[k % 12]);
        if (left < 450) hint[k] = 1;
    }
    box(scr, (SDL_Rect){KX, KY - 4, 782, 4}, SUN);                      /* where the notes must be when you press */
    snprintf(s, sizeof s, "%d punti", points);
    text(f20, s, 14, SKY + 6, WHITE, 0, 0);
    if (in_row > 2) { snprintf(s, sizeof s, "%d di fila", in_row); text(f20, s, 786, SKY + 6, (SDL_Color){255, 212, 92, 255}, 2, 0); }
    if (t < 0) { snprintf(s, sizeof s, "%d", -t / 1000 + 1); disc(scr, W / 2 - .5, SKY + 84.5, 34, SUN); text(f28, s, W / 2, SKY + 67, DARK, 1, 0); }
    Uint32 ago = SDL_GetTicks() - said_at;
    if (said && ago < 650) {
        SDL_Rect q = key_rect(said_key);
        int w = 0;
        box(scr, (SDL_Rect){q.x + 2, KY - 12, q.w - 4, 12}, RCOL[said]);        /* a flash on the key, the word up where it hides nothing near */
        TTF_SizeUTF8(f28, RATING[said], &w, NULL);
        w += 36;
        rbox(W / 2 - w / 2, SKY + 3, w, 42, 21, RCOL[said]);
        text(f28, RATING[said], W / 2, SKY + 7, DARK, 1, 0);
    }
}
static int over(int kind, int arg) { return hover >= 0 && hover < nitems && items[hover].kind == kind && items[hover].arg == arg; }
static SDL_Rect menu_rect(int i) { return (SDL_Rect){147 + i * 102, SKY + 44, 98, 126}; }
static void draw_menu(void)
{
    rbox(133, SKY + 2, 534, 178, 18, MAUVE); rbox(136, SKY + 5, 528, 172, 16, NIGHT);
    text(f18, "Scegli uno strumento", W / 2, SKY + 14, WHITE, 1, 0);
    for (int i = 0; i < NINST; i++) {
        SDL_Rect r = menu_rect(i);
        rbox(r.x, r.y, r.w, r.h, 14, i == inst ? SUN : over(K_INST, i) ? MAUVE : PLUM);
        put(bigicon[i], scr, r.x + 21, r.y + 18);
        text(f16, INST[i], r.x + r.w / 2, r.y + 90, i == inst ? DARK : WHITE, 1, 0);
    }
}
static void draw_result(void)
{
    char s[100];
    int full = SDL_max(1, nlist * 100), won = points >= full * 85 / 100 ? 3 : points >= full * 6 / 10 ? 2 : points >= full * 3 / 10 ? 1 : 0;
    static const char *CHEER[4] = {"Riprova: ce la fai!", "Buon inizio!", "Molto bene!", "Fantastico!"};
    rbox(103, SKY + 2, 594, 178, 18, MAUVE); rbox(106, SKY + 5, 588, 172, 16, NIGHT);
    for (int i = 0; i < 3; i++) put(star[i < won], scr, 126 + i * 50, SKY + 14);
    text(f20, CHEER[won], 292, SKY + 24, WHITE, 0, 0);
    snprintf(s, sizeof s, "%d punti", points);
    text(f20, s, 676, SKY + 24, (SDL_Color){255, 212, 92, 255}, 2, 0);
    for (int i = PERFETTO; i <= OPS; i++) {
        int x = 126 + (i - 1) * 111;
        rbox(x, SKY + 66, 105, 48, 11, PLUM);
        snprintf(s, sizeof s, "%d", marks[i]);
        SDL_Color c = {(Uint8)(RCOL[i] >> 16), (Uint8)(RCOL[i] >> 8), (Uint8)RCOL[i], 255};
        text(f20, s, x + 52, SKY + 67, c, 1, 0);
        text(f13, i == PERFETTO ? "Perfetto" : i == OPS ? "Mancate" : RATING[i], x + 52, SKY + 92, WHITE, 1, 0);
    }
}

/* the part that moves: sky, flying notes and keys */
static void stage(void)
{
    Uint32 now = SDL_GetTicks();
    char s[64], t[20];
    int lit[NKEY] = {0}, hint[NKEY] = {0}, plain = mode == GAME || result;
    SDL_Rect r = {0, SKY, W, SKYH};
    put(sky, scr, 0, SKY);
    SDL_SetClipRect(scr, &r);
    for (int pass = 0; pass < 2; pass++) for (int i = 0; i < NBAR; i++) {
        Bar *b = &bars[i];
        if (!b->used || BLACK[b->k % 12] != pass) continue;
        int on = b->live || (int)(b->b - now) > 0, wide = pass ? 20 : 32;
        if ((int)(now - b->a) < 0) continue;
        int y0 = KY - (int)((now - b->a) * SPEED) - 4, y1 = on ? KY : KY - (int)((now - b->b) * SPEED);
        if (on) lit[b->k] = 1;
        if (y1 < SKY) { b->used = 0; continue; }
        if (staff || plain) continue;
        SDL_Rect q = key_rect(b->k);
        int x = q.x + (q.w - wide) / 2, h = y1 - y0;
        if (y0 < SKY - 10) { y0 = SKY - 10; h = y1 - y0; }
        Uint32 c = COL[b->k % 12];
        if (h < 8) { box(scr, (SDL_Rect){x + 2, y0, wide - 4, h}, c); continue; }
        box(scr, (SDL_Rect){x, y0 + 4, wide, h - 8}, c);
        box(scr, (SDL_Rect){x + 1, y0 + 2, wide - 2, h - 4}, c);
        box(scr, (SDL_Rect){x + 3, y0, wide - 6, h}, c);
    }
    if (mode == GAME) draw_game(hint);
    if (staff && !plain) draw_staff(now);
    if (nlist && !plain) {                                /* the whole song, small, with a line where we are */
        put(strip, scr, KX, SKY + 6);
        if (mode != IDLE) box(scr, (SDL_Rect){KX + 5 + (int)((double)(strip->w - 12) * SDL_min((Uint32)now_ms(), length) / SDL_max(length, 4000)), SKY + 6, 3, strip->h}, 0xffffff);
    }
    int tx = staff ? 696 : 38, ty = staff ? SHY + 8 : SKY + 40;
    SDL_Color ink = staff ? DARK : WHITE;
    if (mode == REC) { disc(scr, tx - 16, ty + 9, 7, 0xe2263c); clock_text(t, sizeof t, now_ms()); text(f16, t, tx, ty, ink, 0, 0); }
    else if (nlist && !plain) {
        clock_text(t, sizeof t, (int)length);
        if (mode == PLAY) { char u[20]; clock_text(u, sizeof u, SDL_min(now_ms(), (int)length)); snprintf(s, sizeof s, "%s di %s", u, t); } else snprintf(s, sizeof s, "%s", t);
        text(f16, s, staff ? 782 : 14, ty, ink, staff ? 2 : 0, 0);
    }
    int ny = staff ? SKY + 2 : SKY + 70;                                   /* messages leave the staff free */
    if (armed) { rbox(W / 2 - 190, ny, 380, 44, 22, 0xff7a8c); text(f18, "Suona la prima nota e io registro", W / 2, ny + 11, DARK, 1, 0); }
    else if (toast_end) draw_toast(W / 2, ny);
    else if (mode == IDLE && !menu && !nlist && !nwrote && !moving()) text(f18, "Suona con i tasti del computer o con il mouse", W / 2 + staff * 20, staff ? SHY + 114 : SKY + 78, staff ? DARK : WHITE, 1, 0);
    if (result) draw_result();
    if (menu) draw_menu();
    SDL_SetClipRect(scr, NULL);
    for (int pass = 0; pass < 2; pass++) for (int k = 0; k < NKEY; k++) if (BLACK[k % 12] == pass) { r = key_rect(k); put(lit[k] ? downp[k] : up[k], scr, r.x, r.y); }
    if (lesson && mode == IDLE && nlist && !result) hint[key_of(next_note)] = 1;
    for (int k = 0; k < NKEY; k++) if (hint[k] && !lit[k]) {            /* a key to play now has its colour, below the black keys */
        r = key_rect(k);
        if (!BLACK[k % 12]) SDL_SetClipRect(scr, &(SDL_Rect){r.x, KY + BH, KW, KH - BH});
        put(downp[k], scr, r.x, r.y);
        SDL_SetClipRect(scr, NULL);
    }
}
static void thumb_page(void)
{
    char p[1024];
    for (int i = 0; i < PER; i++) {
        if (thumbs[i]) SDL_FreeSurface(thumbs[i]);
        thumbs[i] = NULL;
        if (page * PER + i >= nworks) continue;
        snprintf(p, sizeof p, "%s/%s", workdir, works[page * PER + i].name);
        SDL_Surface *s = IMG_Load(p), *c = s ? SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ARGB8888, 0) : NULL;
        if (c) thumbs[i] = smaller(c, 160, 112);
        SDL_FreeSurface(s); SDL_FreeSurface(c);
    }
}
static void show_card(int i, SDL_Surface *p, const char *title, int kind, int arg)
{
    int x = 24 + i % 4 * 192, y = 78 + i / 4 * 200;
    put(card, scr, x, y);
    if (is_hover()) put(card_f, scr, x - 8, y - 8);
    box(scr, (SDL_Rect){x + 8, y + 10, 160, 112}, NIGHT);
    if (p) put(p, scr, x + 88 - p->w / 2, y + 66 - p->h / 2);
    text(f18, title, x + 88, y + 136, DARK, 1, 152);
    add(kind, arg, (SDL_Rect){x, y, 176, 180});
}
static void lesson_pics(void)                   /* made once, when the page is first seen; the open song comes back after */
{
    static Song mine;
    char n[sizeof name];
    int l = lesson, nn = next_note, i_ = inst, o = oct;
    if (lesson_pic[0]) return;
    mine = so; strcpy(n, name);
    for (int i = 0; i < NLESSON; i++) {
        open_lesson(i);
        SDL_Surface *s = picture(), *c = s ? SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ARGB8888, 0) : NULL;
        if (c) lesson_pic[i] = smaller(c, 160, 112);
        SDL_FreeSurface(s); SDL_FreeSurface(c);
    }
    so = mine; strcpy(name, n); lesson = l; next_note = nn; inst = i_; oct = o; nwrote = 0;
    arrange();
}
static void draw_open(void)
{
    static const char *TAB[2] = {"Le tue", "Da imparare"};
    char s[256];
    put(bg_plain, scr, 0, 0);
    button(B_INDIETRO, 20, 10, 1);
    rbox(200, 10, 222, 44, 22, PLUM);
    for (int i = 0; i < 2; i++) {
        int x = 203 + i * 82, w = i ? 134 : 82;
        if (i == tab || is_hover()) rbox(x, 13, w, 38, 19, i == tab ? SUN : MAUVE);
        text(f18, TAB[i], x + w / 2, 21, i == tab ? DARK : WHITE, 1, 0);
        add(K_TAB, i, (SDL_Rect){x, 10, w, 44});
    }
    if (choosing) {                             /* how hard the game is */
        rbox(424, 10, 262, 44, 22, PLUM);
        for (int i = 0; i < 4; i++) {
            int x = 427 + i * 64;
            if (i == level || is_hover()) rbox(x, 13, 64, 38, 19, i == level ? SUN : MAUVE);
            text(f13, LEVEL[i], x + 32, 24, i == level ? DARK : WHITE, 1, 0);
            add(K_LEVEL, i, (SDL_Rect){x, 10, 64, 44});
        }
    }
    if (tab) { lesson_pics(); for (int i = 0; i < NLESSON; i++) show_card(i, lesson_pic[i], LESSON[i].name, K_LESSON, i); return; }
    if (nworks > PER) {
        button(B_PRIMA, choosing ? 688 : 600, 10, page > 0);
        button(B_DOPO, 736, 10, (page + 1) * PER < nworks);
        snprintf(s, sizeof s, "%d di %d", page + 1, (nworks + PER - 1) / PER);
        if (!choosing) text(f18, s, 690, 21, WHITE, 1, 0);
    }
    if (!nworks) text(f20, "Qui troverai le canzoni che registri.", W / 2, 210, WHITE, 1, 0);
    for (int i = 0; i < PER && page * PER + i < nworks; i++) {
        snprintf(s, sizeof s, "%s", works[page * PER + i].name);
        nome_corto(s);
        show_card(i, thumbs[i], s, K_WORK, page * PER + i);
    }
}
static void name_in(const char *s, int x, int cy, int w, TTF_Font *one, TTF_Font *two)          /* a name in one line, or in two smaller ones */
{
    int tw, cut = 0;
    char a[256];
    TTF_SizeUTF8(one, s, &tw, NULL);
    if (tw <= w) { text(one, s, x, cy - TTF_FontHeight(one) / 2, WHITE, 0, w); return; }
    for (int i = 0; s[i] && i < 255; i++) if (s[i] == ' ') { snprintf(a, sizeof a, "%.*s", i, s); TTF_SizeUTF8(two, a, &tw, NULL); if (tw <= w) cut = i; }
    if (!cut) { text(two, s, x, cy - TTF_FontHeight(two) / 2, WHITE, 0, w); return; }
    snprintf(a, sizeof a, "%.*s", cut, s);
    text(two, a, x, cy - 16, WHITE, 0, w); text(two, s + cut + 1, x, cy, WHITE, 0, w);
}
/* the name given by "I miei lavori": "Canzone 1.png", or in a folder "Spazio/Canzone 1.png". Of anything else only the last part counts */
static const char *given_name(const char *a)
{
    const char *s = strrchr(a, '/');
    if (!s) return a;
    return s != a && *a != '.' && s[1] != '.' && strchr(a, '/') == s ? a : s + 1;
}
static const char *leaf_of(const char *n) { const char *s = strrchr(n, '/'); return s ? s + 1 : n; }

static void draw(void)
{
    char s[256];
    if (!(scr = SDL_GetWindowSurface(win))) return;
    nitems = 0;
    if (opening) { draw_open(); draw_toast(W / 2, 424); SDL_UpdateWindowSurface(win); return; }
    SDL_FillRect(scr, NULL, rgb(scr, NIGHT));
    if (only_play) {
        int w;
        snprintf(s, sizeof s, "%s", leaf_of(name));
        *strrchr(s, '.') = 0;
        TTF_SizeUTF8(f28, s, &w, NULL);
        button(B_INDIETRO, 20, 10, 1);
        text(w > 446 ? f20 : f28, s, 426, w > 446 ? 20 : 14, WHITE, 1, 446);
        if (is_hover()) rbox(657, 7, 128, 50, 25, 0xffffff);
        rbox(660, 10, 122, 44, 22, SUN);
        text(f18, mode == PLAY ? "Ferma" : "Ancora", 721, 21, DARK, 1, 0);
        add(K_BTN, mode == PLAY ? B_FERMA : B_ASCOLTA, (SDL_Rect){660, 10, 122, 44});
        text(f18, "Suona anche tu: clicca i tasti, o premi le lettere.", 20, 75, WHITE, 0, 690);
        rbox(733, 62, 58, 48, 11, is_hover() ? 0xffffff : CREAM);
        put(viewpic[!staff], scr, 748, 64);
        text(f13, staff ? "Volano" : "Spartito", 762, 92, DARK, 1, 0);
        add(K_VIEW, 0, (SDL_Rect){732, 61, 60, 50});
        stage();
        SDL_UpdateWindowSurface(win);
        return;
    }
    int free_ = mode == IDLE;
    button(B_HOME, 20, 10, 1);
    button(B_ANNULLA, 348, 10, free_ && so.shown > (Uint32)!!lesson);
    button(B_RIFAI, 400, 10, free_ && so.shown < so.takes);
    button(B_NUOVO, 452, 10, mode != REC);
    button(B_APRI, 570, 10, mode != REC);
    button(B_SALVA, 672, 10, mode != REC);
    button(mode == REC ? B_FERMAREG : B_REG, 9, 64, free_ || mode == REC);
    button(mode == PLAY ? B_FERMA : B_ASCOLTA, 149, 64, mode == PLAY || (free_ && nlist));
    button(mode == GAME ? B_FERMASUONA : B_SUONA, 281, 64, free_ || mode == GAME);
    button(B_IMPARA, 411, 64, mode != REC);
    rbox(539, 62, 50, 48, 11, menu ? SUN : is_hover() ? MAUVE : PLUM);          /* the instrument; a little arrow says that there are others */
    put(icon[inst], scr, 564 - icon[inst]->w / 2, 82 - icon[inst]->h / 2);
    for (int i = 0; i < 5; i++) box(scr, (SDL_Rect){559 + i, 101 + i, 10 - 2 * i, 1}, menu ? NIGHT : 0xffffff);
    add(mode == GAME ? K_NONE : K_MENU, 0, (SDL_Rect){539, 62, 50, 48});
    rbox(594, 62, 135, 48, 11, PLUM);
    for (int i = 0; i < 3; i++) {
        int x = 596 + i * 44;
        if (i == oct || is_hover()) rbox(x, 65, 43, 42, 9, i == oct ? SUN : MAUVE);
        text(f13, OCT[i], x + 21, 78, i == oct ? DARK : WHITE, 1, 0);
        add(K_OCT, i, (SDL_Rect){x, 62, 44, 48});
    }
    rbox(733, 62, 58, 48, 11, is_hover() ? 0xffffff : CREAM);        /* what the middle would become */
    put(viewpic[!staff], scr, 748, 64);
    text(f13, staff ? "Volano" : "Spartito", 762, 92, DARK, 1, 0);
    add(K_VIEW, 0, (SDL_Rect){732, 61, 60, 50});
    snprintf(s, sizeof s, "%s", *name ? name : lesson ? LESSON[lesson - 1].name : "Canzone nuova");
    if (*name) nome_corto(s);
    name_in(s, 204, 32, 138, f18, f15);
    stage();
    if (menu) for (int i = 0; i < NINST; i++) add(K_INST, i, menu_rect(i));
    else if (result) { button(B_ANCORA, 236, SKY + 124, 1); button(B_ALTRA, 380, SKY + 124, 1); }
    if (inviting()) button(B_CANZONE, 275, SKY + 120, 1);
    SDL_UpdateWindowSurface(win);
}
static Uint32 frames, frame_ms, frame_max;
static void frame(void)
{
    Uint32 t = SDL_GetTicks();
    if (!(scr = SDL_GetWindowSurface(win))) return;
    if (result) { draw(); return; }             /* its buttons too */
    stage();
    SDL_UpdateWindowSurfaceRects(win, &(SDL_Rect){0, SKY, W, H - SKY}, 1);
    t = SDL_GetTicks() - t;
    frames++; frame_ms += t; frame_max = SDL_max(frame_max, t);
}

/* ---------------------------------------------------------------- actions */
static int at(int x, int y)
{
    for (int i = nitems - 1; i >= 0; i--) if (SDL_PointInRect(&(SDL_Point){x, y}, &items[i].r)) return i;
    return -1;
}
static int key_at(int x, int y)
{
    if (opening || y < KY || y >= KY + KH) return -1;
    for (int pass = 1; pass >= 0; pass--) for (int k = 0; k < NKEY; k++) {
        SDL_Rect r = key_rect(k);
        if (BLACK[k % 12] == pass && SDL_PointInRect(&(SDL_Point){x, y}, &r)) return k;
    }
    return -1;
}
/* returns 0 to leave the app */
static int button_press(int b)
{
    if (only_play && b == B_INDIETRO) { stop(); return 0; }
    switch (b) {
    case B_HOME: stop(); if (may_go()) return 0; break;
    case B_ANNULLA: if (mode == IDLE && so.shown > (Uint32)!!lesson) { so.shown--; changed(); } break;
    case B_RIFAI: if (mode == IDLE && so.shown < so.takes) { so.shown++; changed(); } break;
    case B_NUOVO: if (mode == REC) break; stop(); if (may_go()) blank(); break;
    case B_APRI: case B_IMPARA: case B_CANZONE: case B_SUONA: case B_ALTRA: if (mode == REC) break; stop(); let_all_go(); load_works(is_song); page = 0; opening = 1; menu = 0; tab = b != B_APRI; choosing = b == B_SUONA || b == B_ALTRA; toast_end = 0; thumb_page(); break;
    case B_SALVA: if (mode == REC) break; if (lesson) say("Registra qualcosa sopra, poi salva"); else if (!*name && !so.shown) say("Prima registra qualcosa!"); else say(save() ? "Salvata in I miei lavori" : FULL); break;
    case B_INDIETRO: opening = 0; break;
    case B_PRIMA: page--; thumb_page(); break;
    case B_DOPO: page++; thumb_page(); break;
    case B_REG: result = menu = 0; record(); break;
    case B_ASCOLTA: result = menu = 0; play(); break;
    case B_ANCORA: start_game(); break;
    case B_FERMA: case B_FERMASUONA: case B_FERMAREG: stop(); break;
    }
    return 1;
}
static int press(int i)
{
    int was_menu = menu;
    menu = 0;
    if (i < 0 || i >= nitems) return 1;
    Item it = items[i];
    if (it.kind == K_MENU) menu = !was_menu;
    if (it.kind == K_LEVEL) level = it.arg;
    if (it.kind == K_INST) inst = it.arg;
    if (it.kind == K_OCT) oct = it.arg;
    if (it.kind == K_VIEW) staff = !staff;
    if (it.kind == K_TAB) tab = it.arg;
    if (it.kind == K_LESSON && may_go()) { open_lesson(it.arg); opening = 0; if (choosing) start_game(); else { staff = 1; say("Suona il tasto colorato"); } }
    if (it.kind == K_WORK && may_go()) { if (load(works[it.arg].name)) { opening = 0; if (choosing) start_game(); } else say("Non riesco ad aprire questa canzone"); }
    return it.kind == K_BTN ? button_press(it.arg) : 1;
}
/* copy and paste: the whole song. Pasted into another one it plays together with it, as one more part */
#define COPIED "EEETASc1"
static void copy_song(void)
{
    if (!nlist) { say("Prima registra qualcosa!"); return; }
    SDL_Surface *s = picture();
    int ok = appunti_metti(s, &so, sizeof so, COPIED);
    SDL_FreeSurface(s);
    say(ok ? "Copiata! Ctrl + V la aggiunge a un’altra canzone" : FULL);
}
static void paste_song(void)
{
    static Song c;
    if (!appunti_miei(&c, sizeof c, COPIED) || !good_song(&c)) { say(appunti_c_e(NULL) ? "Qui si incollano solo le canzoni" : "Prima copia una canzone con Ctrl + C"); return; }
    if (!nlist && !lesson) { so = c; changed(); oct = song_oct; return; }
    Uint32 n = 0, more = 0;
    for (Uint32 i = 0; i < c.n; i++) more += (c.note[i].how >> 4) < c.shown;
    for (Uint32 i = 0; i < so.n; i++) if ((so.note[i].how >> 4) < so.shown) so.note[n++] = so.note[i];         /* the parts taken away are gone now, as when one records */
    so.n = n; so.takes = so.shown;
    if (so.shown == MAXTAKE || n + more > MAXNOTE) { say("Questa canzone è già piena"); changed(); return; }
    for (Uint32 i = 0; i < c.n; i++) if ((c.note[i].how >> 4) < c.shown) { so.note[so.n] = c.note[i]; so.note[so.n++].how = (Uint8)((c.note[i].how & 15) | so.shown << 4); }
    so.takes = ++so.shown;
    changed(); say("Aggiunta: ora suonano insieme");
}
static void menu_here(int x, int y)
{
    let_all_go(); if (mode != IDLE) stop();
    menu = result = 0; hover = -1; toast_end = 0; draw();
    const Voce v[] = {{IC_COPIA, "Copia la canzone", "Ctrl C", nlist > 0}, {IC_INCOLLA, "Incolla", "Ctrl V", appunti_c_e(COPIED)}, {IC_ANNULLA, "Annulla", "Ctrl Z", so.shown > (Uint32)!!lesson}, {IC_RIFAI, "Rifai", "Ctrl Y", so.shown < so.takes}};
    switch (menu_destro(x, y, v, 4)) { case 0: copy_song(); break; case 1: paste_song(); break; case 2: button_press(B_ANNULLA); break; case 3: button_press(B_RIFAI); break; }
}
/* returns 0 to leave, 1 nothing to draw, 2 redraw all, 3 a note */
static int key(SDL_KeyboardEvent *k)
{
    SDL_Keycode s = k->keysym.sym;
    if (kit_key(k)) return 2;
    if (k->repeat) return 1;
    if (only_play) {
        if (s == SDLK_ESCAPE) return button_press(B_INDIETRO);
        if (s == SDLK_SPACE || s == SDLK_RETURN || s == SDLK_KP_ENTER) { button_press(mode == IDLE ? B_ASCOLTA : B_FERMA); return 2; }
        if (k->keysym.mod & KMOD_CTRL || s == SDLK_LEFT || s == SDLK_RIGHT || s == SDLK_UP || s == SDLK_DOWN) return 1;
    }
    if (s == SDLK_ESCAPE) {
        if (opening) { opening = 0; return 2; }
        if (menu || result) { menu = result = 0; return 2; }
        if (mode != IDLE) { stop(); return 2; }
        return button_press(B_HOME) * 2;
    }
    if (opening) {
        if ((s == SDLK_RIGHT || s == SDLK_PAGEDOWN) && !tab && (page + 1) * PER < nworks) { button_press(B_DOPO); return 2; }
        if ((s == SDLK_LEFT || s == SDLK_PAGEUP) && !tab && page) { button_press(B_PRIMA); return 2; }
        return 1;
    }
    if (k->keysym.mod & KMOD_CTRL) {
        int b = s == SDLK_z ? (k->keysym.mod & KMOD_SHIFT ? B_RIFAI : B_ANNULLA) : s == SDLK_y ? B_RIFAI : s == SDLK_s ? B_SALVA : s == SDLK_n ? B_NUOVO : s == SDLK_o ? B_APRI : -1;
        if (b >= 0) button_press(b);
        else if (mode == IDLE && s == SDLK_c) copy_song();
        else if (mode == IDLE && s == SDLK_v) paste_song();
        return 2;
    }
    if (s == SDLK_SPACE) { button_press(mode == IDLE ? B_ASCOLTA : B_FERMA); return 2; }
    if (s == SDLK_RETURN || s == SDLK_KP_ENTER) { button_press(mode == IDLE ? B_REG : B_FERMA); return 2; }
    if (s == SDLK_TAB) { staff = !staff; return 2; }
    if (s == SDLK_LEFT || s == SDLK_RIGHT) { oct = SDL_clamp(oct + (s == SDLK_RIGHT ? 1 : -1), 0, 2); return 2; }
    if (s == SDLK_UP || s == SDLK_DOWN) { inst = (inst + (s == SDLK_DOWN ? 1 : NINST - 1)) % NINST; return 2; }
    for (int i = 0; i < (int)SDL_arraysize(PLACE); i++) if (PLACE[i].s == k->keysym.scancode) { strike(&held[PLACE[i].s], PLACE[i].k); return 3; }
    return 1;
}

/* ---------------------------------------------------------------- the "?" */
static void quiet_now(void) { let_all_go(); if (mode != IDLE) stop(); }
static void help_tips(void)
{
    if (only_play) {
        aiuto_first("ascolta");
        aiuto_say("Questa è una canzone che hai registrato. Per cambiarla, aprila con Tastiera.");
        aiuto_area(0, KY, W, KH, "Suona anche tu: clicca i tasti, oppure premi le lettere scritte sopra.");
        aiuto_item(K_VIEW, -1, "Vedi le note volare, oppure scritte sullo spartito come i musicisti.");
        aiuto_key("Spazio", "ferma, o suona da capo");
        aiuto_key("Lettere", "suonano: guarda i tasti");
        aiuto_key("Tab", "note che volano o spartito");
        aiuto_key("Esc", "torna a I miei lavori");
        return;
    }
    if (opening) {
        aiuto_say(choosing ? "Scegli una canzone da suonare nel gioco." : "Clicca una canzone per aprirla.");
        aiuto_item(K_TAB, -1, "Le tue canzoni, oppure quelle famose da imparare.");
        aiuto_item(K_LEVEL, -1, "La velocità del gioco:\nFacile|la metà di quella vera\nMedio|un po’ più piano\nDifficile|quella vera\nEsperto|ancora più veloce");
    } else if (result) aiuto_say("Più suoni al momento giusto, più punti fai. Prova la stessa canzone a un livello più alto.");
    else {
        aiuto_example("esempio_tastiera1 esempio_tastiera2", "Un pianoforte con tanti strumenti: suoni, impari canzoni famose e registri le tue.");
        aiuto_area(0, KY, W, KH, "Suona cliccando i tasti, oppure con le lettere scritte sopra.");
        aiuto_item(K_BTN, B_IMPARA, "Impara una canzone: suona il tasto colorato.");
        aiuto_item(K_BTN, B_REG, "Registra quello che suoni. Se registri ancora, si aggiunge sopra: così fai un’orchestra.");
        aiuto_item(K_BTN, B_ASCOLTA, "Ascolta la canzone.");
        aiuto_item(K_BTN, B_SUONA, "Il gioco: le note cadono, suonale quando arrivano sul tasto.");
        aiuto_item(K_MENU, -1, "Cambia strumento.");
        aiuto_item(K_OCT, -1, "Suoni più bassi o più alti.");
        aiuto_item(K_VIEW, -1, "Vedi le note volare, oppure scritte sullo spartito come i musicisti.");
        aiuto_item(K_BTN, B_SALVA, "Ricordati di salvare! Quello che salvi lo ritrovi in I miei lavori.");
        aiuto_key("Lettere", "suonano: guarda i tasti");
        aiuto_key("Clic", "suona; trascina e scivoli");
        aiuto_key("Tasto destro", "apre il menu: copia, incolla");
        aiuto_key("Rotella", "suoni più alti o più bassi");
        aiuto_key("Spazio", "ascolta o ferma");
        aiuto_key("Invio", "registra o ferma");
        aiuto_key("Destra, sinistra", "suoni alti o bassi");
        aiuto_key("Su, giù", "cambiano strumento");
        aiuto_key("Tab", "note che volano o spartito");
        aiuto_key("Ctrl + C", "copia la canzone");
        aiuto_key("Ctrl + V", "la aggiunge a questa");
        aiuto_key("Ctrl + Z", "toglie l’ultima parte");
        aiuto_key("Ctrl + Y", "la rimette");
        aiuto_key("Ctrl + S", "salva");
        aiuto_key("Ctrl + N", "canzone nuova");
        aiuto_key("Ctrl + O", "apre una canzone");
        aiuto_key("Esc", "ferma o chiude");
    }
}
static int my_cards(int x, int y)                       /* the pointer cards */
{
    int i = at(x, y);
    if (i < 0) return 0;
    SDL_Rect r = items[i].r;
    switch (items[i].kind) {
    case K_MENU: aiuto_card(r, NULL, "Strumenti", "Piano, organo, chitarra e altri", "Su Giù"); return 1;
    case K_OCT: aiuto_card(r, NULL, OCT[items[i].arg], "Suoni più bassi o più alti", NULL); return 1;
    case K_VIEW: aiuto_card(r, NULL, staff ? "Volano" : "Spartito", staff ? "Le note volano nel cielo" : "Le note come le scrivono i musicisti", "Tab"); return 1;
    case K_BTN: break;
    default: return 0;
    }
    switch (items[i].arg) {
    case B_HOME: return card_barra(r, "Esci", NULL);
    case B_INDIETRO: return card_barra(r, "Indietro", only_play ? "Torna a I miei lavori" : NULL);
    case B_ANNULLA: return card_barra(r, "Annulla", "Toglie l’ultima parte registrata");
    case B_RIFAI: return card_barra(r, "Rifai", "Rimette la parte tolta");
    case B_NUOVO: return card_barra(r, "Nuovo", "Una canzone vuota");
    case B_APRI: return card_barra(r, "Apri", "Le tue canzoni e quelle famose");
    case B_SALVA: return card_barra(r, "Salva", "La ritrovi in I miei lavori");
    case B_REG: aiuto_card(r, NULL, "Registra", "Tiene tutto quello che suoni", "Invio"); return 1;
    case B_ASCOLTA: if (only_play) return 0; aiuto_card(r, NULL, "Ascolta", "Fa sentire la canzone", "Spazio"); return 1;
    case B_IMPARA: aiuto_card(r, NULL, "Impara", "Una canzone famosa, tasto per tasto", NULL); return 1;
    case B_SUONA: aiuto_card(r, NULL, "Suona", "Il gioco: suona le note che cadono", NULL); return 1;
    }
    return 0;
}

int main(int argc, char **argv)
{
    char s[60];
    only_play = argc > 1;
    if (only_play) setenv("EEE_NOTOUR", "1", 1);
    kit_start("Tastiera");
    aiuto_tell = help_tips; aiuto_cards = my_cards; aiuto_before = quiet_now;
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) open_sound();
    f13 = font("Rubik-Bold", 13);
    for (int i = 0; i < NBTN; i++) { btn[i][0] = pic(BTN[i]); snprintf(s, sizeof s, "%s_f", BTN[i]); btn[i][1] = pic(s); }
    star[0] = pic("tastiera_stella_no"); star[1] = pic("tastiera_stella");
    for (int i = 0; i < NINST; i++) { snprintf(s, sizeof s, "tastiera_g_%s", IPIC[i]); bigicon[i] = pic(s); }
    for (int i = 0; i < NINST; i++) { snprintf(s, sizeof s, "tastiera_i_%s", IPIC[i]); icon[i] = pic(s); }
    sky = pic("tastiera_cielo"); leaf = pic("tastiera_foglio"); card = pic("card"); card_f = pic("card_f"); bg_plain = pic("bg_plain");
    SDL_SetSurfaceBlendMode(sky, SDL_BLENDMODE_NONE);
    sheet = pic("tastiera_rigo"); clef = pic("tastiera_chiave"); sharp = pic("tastiera_diesis"); viewpic[0] = pic("tastiera_v_volano"); viewpic[1] = pic("tastiera_v_spartito");
    for (int i = 0; i < 24; i++) { snprintf(s, sizeof s, "tastiera_nota%d%s", i / 2, i % 2 ? "v" : ""); head[i / 2][i % 2] = pic(s); }
    strip = SDL_CreateRGBSurfaceWithFormat(0, 782, 26, 32, SDL_PIXELFORMAT_XRGB8888);
    make_keys();
    blank();
    char file[256], was_name[256];
    if (only_play) {
        const char *b = given_name(argv[1]);
        if (!is_song(b) || strlen(b) >= sizeof name || !load(b) || !nlist) { fprintf(stderr, "tastiera: cannot open this song\n"); return 2; }
        inst = list[0].how & 15;                /* who plays along has the same instrument */
        play();
    } else if (bozza_c_e(file, was_name)) {
        bozza_dentro();
        int ok = load(file);
        bozza_fuori();
        if (ok) { snprintf(name, sizeof name, "%s", was_name); saved = 0; drafted = 1; say("Ecco la canzone che avevi lasciato"); }
        else { blank(); bozza_via(); }
    }
    if (!dev) say("Non trovo l'audio: suono senza farmi sentire");
    printf("tastiera ready after %u ms\n", SDL_GetTicks()); fflush(stdout);
    draw();
    Uint32 last = 0;
    int was = 0, leave = 0;
    while (!leave) {
        SDL_Event ev;
        int again = 0, quick = 0, before = mode, wait = 400;
        if (was) wait = SDL_clamp(33 - (int)(SDL_GetTicks() - last), 1, 33);
        if (SDL_WaitEventTimeout(&ev, wait)) do switch (ev.type) {
            case SDL_QUIT: leave = 1; break;
            case SDL_WINDOWEVENT: if (ev.window.event == SDL_WINDOWEVENT_FOCUS_LOST) let_all_go(); again = 1; break;
            case SDL_KEYDOWN: { int r = key(&ev.key); if (!r) leave = 1; if (r == 2) again = 1; if (r == 3) quick = 1; break; }
            case SDL_KEYUP: if (held[ev.key.keysym.scancode].note) { let_go(&held[ev.key.keysym.scancode]); quick = 1; } break;
            case SDL_MOUSEMOTION: {
                if (mouse_down) {               /* sliding along the piano */
                    int k = key_at(ev.motion.x, ev.motion.y);
                    if (k < 0) { if (mouse.note) { let_go(&mouse); quick = 1; } }
                    else if (!mouse.note || bars[mouse.bar].k != k) { strike(&mouse, k); quick = 1; }
                    break;
                }
                int h = at(ev.motion.x, ev.motion.y);
                if (h != hover) { hover = h; again = 1; }
                break; }
            case SDL_MOUSEWHEEL: {
                static Uint32 lastw;
                int d = ev.wheel.y > 0 ? 1 : -1;
                if (!ev.wheel.y || mouse_down || SDL_GetTicks() - lastw < 150) break;
                lastw = SDL_GetTicks(); again = 1;
                if (!opening) { if (mode != GAME) oct = SDL_clamp(oct + d, 0, 2); }
                else if (!tab && d < 0 && (page + 1) * PER < nworks) button_press(B_DOPO);
                else if (!tab && d > 0 && page) button_press(B_PRIMA);
                break; }
            case SDL_MOUSEBUTTONDOWN: {
                if (ev.button.button == SDL_BUTTON_RIGHT && !opening && !only_play && !mouse_down && mode != REC && mode != GAME && ev.button.y > 112) { menu_here(ev.button.x, ev.button.y); again = 1; break; }
                if (ev.button.button != SDL_BUTTON_LEFT) break;
                int k = key_at(ev.button.x, ev.button.y);
                if (k >= 0) { mouse_down = 1; strike(&mouse, k); quick = 1; break; }
                if (!press(at(ev.button.x, ev.button.y))) { leave = 1; break; }
                draw();                         /* the buttons may have changed place */
                hover = at(ev.button.x, ev.button.y);
                again = 1;
                break; }
            case SDL_MOUSEBUTTONUP: if (ev.button.button == SDL_BUTTON_LEFT) { mouse_down = 0; let_go(&mouse); quick = 1; } break;
        } while (!leave && SDL_PollEvent(&ev));
        if (leave) break;
        follow();
        if (before != mode) again = 1;
        if (toast_end && SDL_TICKS_PASSED(SDL_GetTicks(), toast_end)) { toast_end = 0; again = 1; }
        int m = !opening && moving();
        if (!saved && !drafted && !m && mode == IDLE && SDL_TICKS_PASSED(SDL_GetTicks(), changed_at + 4000)) draft();
        if (late >= 3 && samples < 2048 && !m && mode == IDLE) {        /* the computer can't keep up: use longer steps */
            SDL_CloseAudioDevice(dev);
            samples *= 2; late = 0;
            memset(voice, 0, sizeof voice);
            open_sound();
            printf("sound steps now %d\n", samples); fflush(stdout);
        }
        if (again) { draw(); last = SDL_GetTicks(); }
        else if (!opening && (m || was) && (quick || SDL_GetTicks() - last >= 33)) { last = SDL_GetTicks(); frame(); }
        was = m;
    }
    let_all_go(); stop(); draft();
    if (getenv("EEE_TIMES")) printf("tastiera: %u frames, %.1f ms each, slowest %u ms; sound %.1f%% of the time, steps %d, late %d\n",
        frames, frames ? (double)frame_ms / frames : 0, frame_max, played > 0 ? 100 * busy / played : 0, samples, late);
    if (dev) SDL_CloseAudioDevice(dev);
    SDL_Quit();
    return 0;
}
