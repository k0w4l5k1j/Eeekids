/* Corpo umano: a child seen in five layers (skin, muscles, bones, organs, blood) with 48 parts to click, 10 close-ups with numbered points,
   and two puzzles: the skeleton and the organs. Every picture is ready made; for each layer a second, grey picture (corpo_h*) says which part is where. */
#include "kit.h"
#include <stddef.h>
#include "suoni.h"
#include "premi.h"
#include "art/corpo_dati.h"

#define SAVEFILE ".corpo"
#define BEAT 860                                /* ms from one heartbeat to the next: 70 a minute */
#define RATE 22050

enum { BODY, NEAR, MENU, GAME, END };
enum { SCHELETRO, ORGANI, NGAME };
enum { K_BACK, K_LAYER, K_FACT, K_ZOOM, K_POINT, K_OTHER, K_SOUND, K_LENS, K_GAMES, K_GAME, K_AGAIN, K_PIECE };
enum { GOOD = 0x4cc06a, BAD = 0xff7a8c, DEEP = 0x461a66 };
typedef struct { SDL_Rect r; int kind, arg; } Item;

static const char *GNAME[NGAME] = {"Rimonta lo scheletro", "Rimetti gli organi"};
static const char *GHELP[NGAME] = {"Trascina ogni osso al suo posto", "Trascina ogni organo al suo posto"};
static const SDL_Color YELLOW = {255, 212, 92, 255}, PINK = {255, 170, 182, 255};
static const SDL_Rect NEAR_AT = {14, 66, 472, 404}, HEAD = {560, 0, 240, 60}, TRAY = {456, 66, 330, 246};

static SDL_Surface *sky, *plain, *layer_pic[NLAYER], *hit[NLAYER], *near_pic, *lens[NZOOM], *beat_pic[3], *base, *piece_pic[2][NPIECE][2], *board[2], *home[2], *back[2], *icon[NGAME], *star[2], *star_s[2];
static int mode, hover = -1, nitems, layer, part = -1, over = -1, fact, zoom, point;
static Item items[40];
static SDL_Rect area[NPART];                    /* the part is somewhere inside, on the layer it belongs to */
/* the heart */
static SDL_AudioDeviceID dev;
static Sint16 *beat_wave;
static int beating, beat_frame;
static Uint32 beat_start;
/* puzzles */
static int game, slots[NPIECE], left_n, drag = -1, drag_slot, mx, my, tries[NPIECE], errors, score, last_piece, newbest, good_drop;
static Uint32 msec;
static SDL_Rect old_r;
/* kept between uses */
static struct { char mark[8]; Uint8 seen[NPART], near[8], stars[NGAME]; Uint32 points[NGAME]; Uint8 near2[NZOOM - 8]; } keep = {.mark = "CORPO_1"};
static int trace, times;
static Uint32 d_n, d_sum, d_max;

/* ---------------------------------------------------------------- shapes */
static Uint32 *row(SDL_Surface *s, int y) { return (Uint32 *)((Uint8 *)s->pixels + y * s->pitch); }
/* a filled box with round corners, smooth */
static void rbox(int x, int y, int w, int h, int r, Uint32 c)
{
    for (int v = 0; v < h; v++) {
        double dy = v < r ? r - v - .5 : v >= h - r ? v - (h - r) + .5 : 0, in = dy > 0 ? r - sqrt(SDL_max(0, r * r - dy * dy)) : 0;
        int a = (int)in, cov = (int)((1 - (in - a)) * 255);
        if (y + v < 0 || y + v >= H) continue;
        Uint32 *o = row(scr, y + v);
        if (in > 0) { o[x + a] = mix(o[x + a], c, cov); o[x + w - 1 - a] = mix(o[x + w - 1 - a], c, cov); a++; }
        box(scr, (SDL_Rect){x + a, y + v, w - 2 * a, 1}, c);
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
/* text on more lines; returns the y below it */
static int para(TTF_Font *f, const char *s, int x, int y, int w, int lh, SDL_Color c, int align)
{
    char line[560] = "", word[120], trial[560];
    int tw;
    while (*s) {
        int n = (int)strcspn(s, " ");
        snprintf(word, sizeof word, "%.*s", n, s);
        s += n; while (*s == ' ') s++;
        snprintf(trial, sizeof trial, "%s%s%.*s", line, *line ? " " : "", (int)sizeof word, word);
        TTF_SizeUTF8(f, trial, &tw, NULL);
        if (tw > w && *line) { text(f, line, align ? x + w / 2 : x, y, c, align, 0); y += lh; snprintf(line, sizeof line, "%s", word); }
        else snprintf(line, sizeof line, "%s", trial);
    }
    if (*line) { text(f, line, align ? x + w / 2 : x, y, c, align, 0); y += lh; }
    return y;
}
static void thousands(char *s, size_t n, unsigned v) { if (v > 999) snprintf(s, n, "%u.%03u", v / 1000, v % 1000); else snprintf(s, n, "%u", v); }
static void clock_text(char *s, size_t n) { snprintf(s, n, "%u:%02u", msec / 60000, msec / 1000 % 60); }

/* ---------------------------------------------------------------- saving */
static Uint8 *near_of(int z) { return z < 8 ? &keep.near[z] : &keep.near2[z - 8]; }        /* the last two came later: at the end, so that older files still open */
static void load_keep(void)
{
    char p[700];
    const char *h = getenv("HOME");
    snprintf(p, sizeof p, "%s/" SAVEFILE, h ? h : "/tmp");
    FILE *f = fopen(p, "rb");
    if (!f) return;
    typeof(keep) k;
    memset(&k, 0, sizeof k);
    if (fread(&k, 1, sizeof k, f) >= offsetof(typeof(keep), near2) && !memcmp(k.mark, keep.mark, 8)) {
        for (int i = 0; i < NPART; i++) k.seen[i] &= (1 << NFACT) - 1;
        for (int i = 0; i < 8; i++) k.near[i] &= (Uint8)((1 << ZOOM[i].n) - 1);
        for (int i = 8; i < NZOOM; i++) k.near2[i - 8] &= (Uint8)((1 << ZOOM[i].n) - 1);
        for (int i = 0; i < NGAME; i++) k.stars[i] = SDL_min(3, k.stars[i]);
        keep = k;
    }
    fclose(f);
}
static void store_keep(void)
{
    char p[700], t[720];
    const char *h = getenv("HOME");
    snprintf(p, sizeof p, "%s/" SAVEFILE, h ? h : "/tmp");
    snprintf(t, sizeof t, "%s.tmp", p);
    FILE *f = fopen(t, "wb");
    int ok = f && fwrite(&keep, sizeof keep, 1, f) == 1 && !fflush(f) && !fsync(fileno(f));
    if (f && fclose(f)) ok = 0;
    if (!ok || rename(t, p)) { fprintf(stderr, "saving %s failed\n", p); unlink(t); }
}
static int bits(int v) { int n = 0; for (; v; v &= v - 1) n++; return n; }
static int seen_count(void) { int n = 0; for (int i = 0; i < NPART; i++) n += bits(keep.seen[i]); for (int i = 0; i < BLOOD; i++) n += bits(*near_of(i)); return n; }
static int fact_count(void) { int n = NPART * NFACT; for (int i = 0; i < BLOOD; i++) n += ZOOM[i].n; return n; }
#define CELL (NPART - 4)                         /* the parts seen in the drop of blood: red cells, white cells, platelets, plasma */
static void see(Uint8 *v, int k)
{
    static int looked;
    if (++looked == 3) fatto("corpo");          /* also when everything is already discovered */
    if (*v >> k & 1) return;
    *v |= (Uint8)(1 << k);
    store_keep();
    if (seen_count() == fact_count()) say("Hai fatto tutte le scoperte!");
}

/* ---------------------------------------------------------------- the heartbeat */
static void open_sound(void)
{
    SDL_AudioSpec want = {.freq = RATE, .format = AUDIO_S16SYS, .channels = 1, .samples = 1024};
    if (dev || SDL_InitSubSystem(SDL_INIT_AUDIO)) return;
    dev = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);
    if (!dev) { fprintf(stderr, "sound: %s\n", SDL_GetError()); return; }
    int n = RATE * BEAT / 1000;
    if (!(beat_wave = calloc(n, sizeof *beat_wave))) return;
    for (int i = 0; i < n; i++) {               /* "lub" when the first valves close, "dub" when the others do; high enough for a small loudspeaker */
        double t = (double)i / RATE, u = t - .30, v = 0;
        v += sin(2 * M_PI * 120 * t) * SDL_min(1, t * 150) * exp(-t * 26) + .45 * sin(2 * M_PI * 240 * t) * SDL_min(1, t * 150) * exp(-t * 34);
        if (u > 0) v += .8 * sin(2 * M_PI * 165 * u) * SDL_min(1, u * 200) * exp(-u * 36) + .35 * sin(2 * M_PI * 330 * u) * SDL_min(1, u * 200) * exp(-u * 44);
        beat_wave[i] = (Sint16)(19000 * SDL_clamp(v, -1.6, 1.6));
    }
}
static void beat_on(int on)
{
    if (on) open_sound();
    if (dev) { SDL_PauseAudioDevice(dev, 1); SDL_ClearQueuedAudio(dev); }
    if (on && !dev) say("Non trovo l’audio: guarda i battiti!");
    beating = on; beat_frame = 0; beat_start = SDL_GetTicks();
    if (on && dev && beat_wave) { SDL_QueueAudio(dev, beat_wave, RATE * BEAT / 1000 * 2); SDL_QueueAudio(dev, beat_wave, RATE * BEAT / 1000 * 2); SDL_PauseAudioDevice(dev, 0); }
}

/* ---------------------------------------------------------------- the body */
static int in_layer(int p) { return p >= LAYER[layer].first && p < LAYER[layer].first + LAYER[layer].n; }
static int part_at(int x, int y)                /* thin things are easier to catch: looks a few pixels around */
{
    int b = -1, best = 1 << 20;
    SDL_Surface *h = hit[layer];
    if (x < 0 || y < 0 || x >= W || y >= H) return -1;
    if (((Uint8 *)h->pixels)[y * h->pitch + x]) return ((Uint8 *)h->pixels)[y * h->pitch + x] - 1;
    for (int v = SDL_max(0, y - 5); v <= SDL_min(H - 1, y + 5); v++) for (int u = SDL_max(0, x - 5); u <= SDL_min(W - 1, x + 5); u++) {
        int c = ((Uint8 *)h->pixels)[v * h->pitch + u], d = (u - x) * (u - x) + (v - y) * (v - y);
        if (c && d < best && d <= 26) { best = d; b = c - 1; }
    }
    return b;
}
static void measure(int l)                      /* where each part of a layer is */
{
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        int c = ((Uint8 *)hit[l]->pixels)[y * hit[l]->pitch + x] - 1;
        if (c < LAYER[l].first || c >= LAYER[l].first + LAYER[l].n) continue;
        SDL_Rect *a = &area[c];
        if (!a->w) { *a = (SDL_Rect){x, y, 1, 1}; continue; }
        if (x < a->x) { a->w += a->x - x; a->x = x; } else if (x >= a->x + a->w) a->w = x - a->x + 1;
        a->h = y - a->y + 1;
    }
}
static void glow(int p, Uint32 c)               /* a line around a part */
{
    static const signed char near_xy[20][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {-1, 1}, {1, -1}, {-1, -1}, {2, 0}, {-2, 0}, {0, 2}, {0, -2}, {2, 1}, {2, -1}, {-2, 1}, {-2, -1}, {1, 2}, {-1, 2}, {1, -2}, {-1, -2}};
    SDL_Surface *h = hit[layer];
    SDL_Rect a = in_layer(p) ? area[p] : (SDL_Rect){300, 180, 50, 50};      /* the heart is also shown with the blood */
    for (int y = SDL_max(2, a.y - 2); y < SDL_min(H - 2, a.y + a.h + 2); y++) {
        Uint8 *q = (Uint8 *)h->pixels + y * h->pitch;
        Uint32 *o = row(scr, y);
        for (int x = SDL_max(2, a.x - 2); x < SDL_min(W - 2, a.x + a.w + 2); x++) {
            if (q[x] == p + 1) continue;
            for (int k = 0; k < 20; k++) if (q[x + near_xy[k][0] + near_xy[k][1] * h->pitch] == p + 1) { o[x] = c; break; }
        }
    }
}
static void header(const char *title, const char *right, int first)
{
    put((first ? home : back)[is_hover()], scr, 12, 2);
    add(K_BACK, 0, (SDL_Rect){20, 10, 118, 44});
    text(f28, title, 204, 14, WHITE, 0, 400);
    if (right) text(f18, right, 780, 21, WHITE, 2, 0);
}
static void number(int x, int y, int r, int n, int on, int seen, int kind)
{
    char s[4];
    if (is_hover()) disc(scr, x, y, r + 5, on ? 0xffffff : SUN);
    disc(scr, x, y, r + 2, NIGHT);
    disc(scr, x, y, r, on ? SUN : seen ? 0xffffff : CREAM - 0x2a2a1e);
    snprintf(s, sizeof s, "%d", n + 1);
    text(f18, s, x, y - TTF_FontHeight(f18) / 2, DARK, 1, 0);
    add(kind, n, (SDL_Rect){x - r - 4, y - r - 4, 2 * r + 8, 2 * r + 8});
}
/* the round picture under the layers: a look inside, of the chosen part or else of the layer */
static int lens_of(void)
{
    static const Uint8 LENS[NLAYER] = {6, 8, 5, 0, BLOOD};
    return part >= 0 && PART[part].zoom >= 0 ? PART[part].zoom : LENS[layer];
}
static void draw_lens(void)
{
    int x = 95, y = 402;
    if (is_hover()) { disc(scr, x, y, 64, 0xffffff); disc(scr, x, y, 60, NIGHT); }
    put(lens[lens_of()], scr, x - 58, y - 58);
    rbox(x - 52, y + 40, 104, 28, 14, 0xffffff);
    text(f16, "Da vicino", x, y + 54 - TTF_FontHeight(f16) / 2, DARK, 1, 0);
    add(K_LENS, 0, (SDL_Rect){x - 58, y - 58, 116, 126});
}
static void draw_body(void)
{
    char s[80];
    const Layer *l = &LAYER[layer];
    put(layer_pic[layer], scr, 0, 0);
    if (over >= 0 && over != part) glow(over, 0xffffffff);
    if (part >= 0) glow(part, 0xff000000 | SUN);
    snprintf(s, sizeof s, "Scoperte: %d di %d", seen_count(), fact_count());
    header("Corpo umano", s, 1);
    for (int i = 0; i < NLAYER; i++) pill(20, 76 + i * 54, 150, 44, LAYER[i].name, K_LAYER, i, i == layer ? SUN : PLUM, i == layer ? DARK : WHITE);
    draw_lens();
    rbox(500, 66, 280, 334, 22, PLUM);
    if (part < 0) {
        int n = 0;
        text(f28, l->name, 520, 80, YELLOW, 0, 240);
        int y = para(f16, l->intro, 520, 124, 242, 22, WHITE, 0);
        para(f16, "Clicca una parte del corpo per scoprirla.", 520, y + 14, 242, 22, YELLOW, 0);
        for (int i = 0; i < l->n; i++) n += bits(keep.seen[l->first + i]) == NFACT;
        snprintf(s, sizeof s, "Parti complete: %d di %d", n, l->n);
        text(f15, s, 520, 368, LILAC, 0, 0);
    } else {
        const Part *p = &PART[part];
        int w;
        TTF_SizeUTF8(f28, p->name, &w, NULL);
        TTF_Font *f = w > 246 ? f20 : f28;
        text(f, p->name, 520, f == f28 ? 78 : 84, YELLOW, 0, 250);
        text(f15, p->what, 520, 114, LILAC, 0, 246);
        for (int k = 0; k < NFACT; k++) number(538 + k * 48, 164, 17, k, k == fact, keep.seen[part] >> k & 1, K_FACT);
        text(f18, p->fact[fact][0], 520, 198, WHITE, 0, 246);
        para(f16, p->fact[fact][1], 520, 228, 244, 22, WHITE, 0);
    }
    if (part >= 0 && PART[part].zoom >= 0) { pill(500, 414, 134, 48, "Da vicino", K_ZOOM, PART[part].zoom, 0xffffff, DARK); pill(646, 414, 134, 48, "Gioca", K_GAMES, 0, SUN, DARK); }
    else pill(500, 414, 280, 48, "Gioca", K_GAMES, 0, SUN, DARK);
    if (over >= 0 && over != part) {            /* its name, near the pointer */
        const char *n = PART[over].name;
        int w_over;
        TTF_SizeUTF8(f16, n, &w_over, NULL);
        int x = SDL_clamp(mx + 14, 180, 490 - w_over - 24), y = SDL_clamp(my - 40, 62, H - 34);
        rbox(x, y, w_over + 24, 30, 15, 0xffffff);
        text(f16, n, x + 12, y + 15 - TTF_FontHeight(f16) / 2, DARK, 0, 0);
    }
}
static void near_points(void)
{
    for (int i = 0; i < ZOOM[zoom].n; i++) number(NEAR_AT.x + ZOOM[zoom].pt[i].x, NEAR_AT.y + ZOOM[zoom].pt[i].y, 16, i, i == point, zoom == BLOOD ? keep.seen[CELL + i] != 0 : *near_of(zoom) >> i & 1, K_POINT);
}
static void draw_near(void)
{
    char s[60];
    const Zoom *z = &ZOOM[zoom];
    put(sky, scr, 0, 0);
    int found = bits(*near_of(zoom)), all = z->n;
    if (zoom == BLOOD) { found = 0; all = 4 * NFACT; for (int i = 0; i < 4; i++) found += bits(keep.seen[CELL + i]); }
    snprintf(s, sizeof s, "Scoperte: %d di %d", found, all);
    header("Da vicino", s, 0);
    put(beating && beat_frame ? beat_pic[beat_frame - 1] : near_pic, scr, NEAR_AT.x, NEAR_AT.y);
    near_points();
    rbox(500, 66, 286, 340, 22, PLUM);
    int wide;
    TTF_SizeUTF8(f28, z->name, &wide, NULL);
    text(wide > 250 ? f20 : f28, z->name, 520, wide > 250 ? 86 : 80, YELLOW, 0, 254);
    text(f15, z->what, 520, 118, LILAC, 0, 250);
    if (zoom == BLOOD) {                        /* the cells keep their three facts */
        const Part *p = &PART[part];
        text(f20, p->name, 520, 154, WHITE, 0, 250);
        text(f15, p->what, 520, 180, LILAC, 0, 250);
        for (int k = 0; k < NFACT; k++) number(538 + k * 48, 226, 17, k, k == fact, keep.seen[part] >> k & 1, K_FACT);
        int y = para(f18, p->fact[fact][0], 520, 258, 250, 24, WHITE, 0);
        para(f16, p->fact[fact][1], 520, y + 6, 250, 23, WHITE, 0);
    } else {
        int y = para(f18, z->pt[point].title, 520, 166, 250, 24, WHITE, 0);
        para(f16, z->pt[point].txt, 520, y + 8, 250, 23, WHITE, 0);
    }
    if (zoom == 0) { pill(500, 418, 164, 48, beating ? "Ferma" : "Senti il battito", K_SOUND, 0, SUN, DARK); pill(676, 418, 110, 48, "Un altro", K_OTHER, 0, 0xffffff, DARK); }
    else pill(500, 418, 286, 48, "Guarda un’altra parte", K_OTHER, 0, SUN, DARK);
}
static void draw_menu(void)
{
    char s[160], p[20];
    int n = 0;
    put(sky, scr, 0, 0);
    header("Giochi", NULL, 0);
    for (int i = 0; i < NGAME; i++) {
        int x = 100 + i * 310, y = 90, c = x + 145;
        if (is_hover()) { rbox(x - 7, y - 7, 304, 264, 26, SUN); rbox(x - 3, y - 3, 296, 256, 22, NIGHT); }
        rbox(x, y, 290, 250, 20, is_hover() ? MAUVE : PLUM);
        put(icon[i], scr, c - 42, y + 18);
        text(f20, GNAME[i], c, y + 114, WHITE, 1, 280);
        text(f15, GHELP[i], c, y + 144, LILAC, 1, 280);
        for (int k = 0; k < 3; k++) put(star_s[k < keep.stars[i]], scr, c - 45 + k * 32, y + 176);
        if (keep.points[i]) { thousands(p, sizeof p, keep.points[i]); snprintf(s, sizeof s, "Record: %s punti", p); } else snprintf(s, sizeof s, "Nessun record");
        text(f15, s, c, y + 212, WHITE, 1, 0);
        add(K_GAME, i, (SDL_Rect){x, y, 290, 250});
        n += keep.stars[i];
    }
    rbox(100, 366, 600, 84, 20, DEEP);
    text(f18, "Più sei veloce e meno sbagli, più punti fai.", W / 2, 380, WHITE, 1, 0);
    snprintf(s, sizeof s, "Stelle vinte: %d di 6.  Scoperte: %d di %d.", n, seen_count(), fact_count());
    text(f16, s, W / 2, 412, LILAC, 1, 0);
}

/* ---------------------------------------------------------------- puzzles */
static int slot_x(int i, int side) { int x = PIECE[game][i].x; return side ? 2 * 236 - x - piece_pic[game][i][0]->w : x; }
static int pieces_of(int i) { return PIECE[game][i].pair ? 2 : 1; }
static int pieces_all(void) { int n = 0; for (int i = 0; i < NPIECE; i++) n += pieces_of(i); return n; }
static void ghost(int i, int side)              /* after two mistakes: the place, lighter */
{
    SDL_Surface *s = piece_pic[game][i][side];
    int x0 = slot_x(i, side), y0 = PIECE[game][i].y;
    for (int y = 0; y < s->h; y++) for (int x = 0; x < s->w; x++) if (row(s, y)[x] >> 24 > 100 && y0 + y < H) { Uint32 *o = &row(scr, y0 + y)[x0 + x]; *o = mix(*o, CREAM, 130); }
}
static void game_head(void)
{
    char s[60], t[20];
    SDL_BlitSurface(plain, &HEAD, scr, &(SDL_Rect){HEAD.x, HEAD.y, 0, 0});
    clock_text(t, sizeof t);
    snprintf(s, sizeof s, "%d di %d", pieces_all() - left_n, pieces_all());
    text(f18, t, 780, 21, YELLOW, 2, 0);
    text(f18, s, 712, 21, WHITE, 2, 0);
}
static void draw_game(void)                     /* everything but the piece in hand */
{
    put(board[game], scr, 0, 0);
    header(GNAME[game], NULL, 0);
    game_head();
    if (drag >= 0 && tries[drag] >= 2) for (int s = 0; s < pieces_of(drag); s++) if (!(slots[drag] >> s & 1)) ghost(drag, s);
    for (int k = 0; k < NPIECE; k++) { int i = ZORDER[game][k]; for (int s = 0; s < pieces_of(i); s++) if (slots[i] >> s & 1) put(piece_pic[game][i][s], scr, slot_x(i, s), PIECE[game][i].y); }
    rbox(TRAY.x, TRAY.y, TRAY.w, TRAY.h, 22, PLUM);
    for (int i = 0; i < NPIECE; i++) {
        int waiting = pieces_of(i) - bits(slots[i]);
        for (int s = 0; s < waiting; s++) {
            SDL_Surface *p = piece_pic[game][i][s];
            int x = PIECE[game][i].tx[s], y = PIECE[game][i].ty;
            if (drag == i && drag_slot == s) continue;
            add(K_PIECE, i * 2 + s, (SDL_Rect){x - 3, y - 3, p->w + 6, p->h + 6});
            put(p, scr, x, y);
        }
    }
    rbox(456, 324, 330, 142, 22, last_piece >= 0 && good_drop ? SUN : DEEP);
    if (last_piece < 0) { text(f20, "Come si gioca", 476, 336, YELLOW, 0, 0); para(f16, "Tieni premuto su un pezzo, trascinalo sul corpo e lascialo al posto giusto.", 476, 366, 294, 23, WHITE, 0); }
    else if (good_drop) { text(f20, PIECE[game][last_piece].name, 476, 336, DARK, 0, 290); para(f16, PIECE[game][last_piece].txt, 476, 366, 294, 23, DARK, 0); }
    else { text(f20, "Quasi! Non va lì", 476, 336, PINK, 0, 0); para(f16, tries[last_piece] >= 2 ? "Riprendi lo stesso pezzo: ora ti faccio vedere dove va." : "Prova in un altro punto del corpo.", 476, 366, 294, 23, WHITE, 0); }
}
static SDL_Surface *in_hand(int *x, int *y)     /* the piece turns by itself towards the side it is on */
{
    SDL_Surface *s = piece_pic[game][drag][PIECE[game][drag].pair && mx < 236];
    *x = mx - s->w / 2; *y = my - s->h / 2;
    return s;
}
static void show_drag(void)
{
    int x, y;
    if (!(scr = SDL_GetWindowSurface(win))) return;
    SDL_Surface *s = in_hand(&x, &y);
    SDL_Rect r = {x, y, s->w, s->h}, all = {0, 0, W, H}, u[2];
    int n = 0;
    if (old_r.w) { SDL_BlitSurface(base, &old_r, scr, &(SDL_Rect){old_r.x, old_r.y, 0, 0}); u[n++] = old_r; }
    put(s, scr, x, y);
    if (SDL_IntersectRect(&r, &all, &r)) { u[n++] = r; old_r = r; } else old_r.w = 0;
    if (n) SDL_UpdateWindowSurfaceRects(win, u, n);
}
static void start_game(int g)
{
    game = g; mode = GAME; errors = score = newbest = 0; msec = 0; drag = last_piece = -1; hover = -1; toast_end = 0;
    memset(slots, 0, sizeof slots); memset(tries, 0, sizeof tries);
    left_n = pieces_all();
}
static int stars_now(void) { return errors <= 1 && msec <= 90000 ? 3 : errors <= 5 && msec <= 180000 ? 2 : 1; }
static void finish(void)
{
    mode = END; hover = -1; fatto_bene("corpo", stars_now() == 3); suono(SU_WIN);
    score += SDL_max(0, 600 - (int)(msec / 1000) * 4);
    newbest = (Uint32)score > keep.points[game];
    if (newbest) keep.points[game] = (Uint32)score;
    if (stars_now() > keep.stars[game]) keep.stars[game] = (Uint8)stars_now();
    store_keep();
}
static void drop(void)
{
    int i = drag, side = -1, x, y;
    SDL_Surface *s = in_hand(&x, &y);
    double best = game == ORGANI ? 40 : 30;
    drag = -1; old_r.w = 0;
    for (int k = 0; k < pieces_of(i); k++) if (!(slots[i] >> k & 1)) { double d = hypot(x - slot_x(i, k), y - PIECE[game][i].y); if (d < best) { best = d; side = k; } }
    if (side >= 0) {
        slots[i] |= 1 << side; left_n--; last_piece = i; good_drop = 1;
        score += tries[i] ? 40 : 100;
        tries[i] = 0;
        if (!left_n) finish(); else suono(SU_GOOD);
    } else if (x + s->w / 2 < 440 && y + s->h / 2 > 60) { suono(SU_BAD); tries[i]++; errors++; last_piece = i; good_drop = 0; }     /* put back in the tray by itself: not a mistake */
    if (trace) { printf("drop %d side %d left %d errors %d\n", i, side, left_n, errors); fflush(stdout); }
}
static void draw_end(void)
{
    char s[120], t[20];
    int n = stars_now();
    put(sky, scr, 0, 0);
    header(GNAME[game], NULL, 0);
    rbox(150, 76, 500, 384, 26, PLUM);
    text(f28, !errors && n == 3 ? "Perfetto!" : n == 3 ? "Fantastico!" : n == 2 ? "Molto bene!" : "Ben fatto!", W / 2, 90, WHITE, 1, 0);
    for (int k = 0; k < 3; k++) put(star[k < n], scr, W / 2 - 124 + k * 88, 134);
    thousands(t, sizeof t, (unsigned)score); snprintf(s, sizeof s, "%s punti", t);
    text(f28, s, W / 2, 220, YELLOW, 1, 0);
    if (newbest) snprintf(s, sizeof s, "È il tuo nuovo record!");
    else { thousands(t, sizeof t, keep.points[game]); snprintf(s, sizeof s, "Il tuo record: %s punti", t); }
    text(f16, s, W / 2, 258, newbest ? WHITE : LILAC, 1, 0);
    clock_text(t, sizeof t);
    snprintf(s, sizeof s, !errors ? "Tempo %s, nessun errore" : errors == 1 ? "Tempo %s, %d errore" : "Tempo %s, %d errori", t, errors);
    text(f18, s, W / 2, 292, WHITE, 1, 0);
    text(f15, "3 stelle: entro 1:30 e al massimo 1 errore", W / 2, 326, LILAC, 1, 0);
    pill(190, 380, 200, 48, "Gioca ancora", K_AGAIN, 0, SUN, DARK);
    pill(410, 380, 200, 48, "Altri giochi", K_GAMES, 0, 0xffffff, DARK);
}
static void draw(void)
{
    if (!(scr = SDL_GetWindowSurface(win))) return;
    Uint32 t = SDL_GetTicks();
    nitems = 0;
    switch (mode) { case BODY: draw_body(); break; case NEAR: draw_near(); break; case MENU: draw_menu(); break; case GAME: draw_game(); break; default: draw_end(); }
    draw_toast(W / 2, 414);
    if (mode == GAME && drag >= 0) { SDL_BlitSurface(scr, NULL, base, NULL); old_r.w = 0; int x, y; SDL_Surface *s = in_hand(&x, &y); put(s, scr, x, y); SDL_Rect r = {x, y, s->w, s->h}, all = {0, 0, W, H}; if (SDL_IntersectRect(&r, &all, &r)) old_r = r; }
    SDL_UpdateWindowSurface(win);
    t = SDL_GetTicks() - t; d_n++; d_sum += t; d_max = SDL_max(d_max, t);
    if (trace) { printf("mode %d layer %d part %d fact %d zoom %d point %d\n", mode, layer, part, fact, zoom, point); fflush(stdout); }
}

/* ---------------------------------------------------------------- pointer and keys */
static int at(int x, int y)
{
    for (int i = nitems - 1; i >= 0; i--) if (SDL_PointInRect(&(SDL_Point){x, y}, &items[i].r)) return i;
    return -1;
}
static void open_part(int p) { part = p; over = -1; fact = 0; see(&keep.seen[p], 0); }
static void open_point(int i)
{
    point = i;
    if (zoom == BLOOD) { part = CELL + i; fact = 0; see(&keep.seen[part], 0); } else see(near_of(zoom), i);
}
static void open_near(int z)
{
    char s[24];
    beat_on(0);
    if (near_pic) SDL_FreeSurface(near_pic);
    snprintf(s, sizeof s, "corpo_z%d", z);
    SDL_Surface *p = pic(s);
    near_pic = SDL_ConvertSurface(p, scr->format, 0); SDL_FreeSurface(p);
    if (!near_pic) exit(1);
    SDL_SetSurfaceBlendMode(near_pic, SDL_BLENDMODE_NONE);
    int first = z == BLOOD && part >= CELL ? part - CELL : 0;
    zoom = z; mode = NEAR; hover = -1; toast_end = 0;
    open_point(first);
}
/* returns 0 to leave the app */
static int press(int kind, int arg)
{
    switch (kind) {
    case K_BACK: if (mode == BODY) return 0; toast_end = 0; hover = over = -1; if (mode == NEAR) { beat_on(0); if (part >= CELL) layer = NLAYER - 1; } mode = mode == GAME || mode == END ? MENU : BODY; drag = -1; break;
    case K_LAYER: layer = arg; part = over = -1; break;
    case K_FACT: fact = arg; see(&keep.seen[part], arg); break;
    case K_ZOOM: open_near(arg); break;
    case K_POINT: open_point(arg); break;
    case K_LENS: open_near(lens_of()); break;
    case K_OTHER: open_near((zoom + 1) % NZOOM); break;
    case K_SOUND: beat_on(!beating); break;
    case K_GAMES: mode = MENU; hover = over = -1; toast_end = 0; break;
    case K_GAME: start_game(arg); break;
    case K_AGAIN: start_game(game); break;
    }
    return 1;
}
static int key(SDL_KeyboardEvent *k)
{
    SDL_Keycode s = k->keysym.sym;
    if (kit_key(k) || k->repeat || drag >= 0) return 1;
    int enter = s == SDLK_RETURN || s == SDLK_KP_ENTER || s == SDLK_SPACE, n = s >= SDLK_1 && s <= SDLK_9 ? s - SDLK_1 : s >= SDLK_KP_1 && s <= SDLK_KP_9 ? s - SDLK_KP_1 : -1;
    if (s == SDLK_ESCAPE) { if (!press(K_BACK, 0)) return 0; }
    else if (mode == BODY) {
        const Layer *l = &LAYER[layer];
        if (n >= 0 && n < NFACT && part >= 0) press(K_FACT, n);
        else if (s == SDLK_UP || s == SDLK_DOWN) press(K_LAYER, (layer + (s == SDLK_DOWN ? 1 : NLAYER - 1)) % NLAYER);
        else if (s == SDLK_RIGHT) open_part(in_layer(part) ? l->first + (part - l->first + 1) % l->n : l->first);
        else if (s == SDLK_LEFT) open_part(in_layer(part) ? l->first + (part - l->first + l->n - 1) % l->n : l->first + l->n - 1);
        else if (enter && part >= 0) press(K_FACT, (fact + 1) % NFACT);
        else return 1;
    } else if (mode == NEAR) {
        if (n >= 0 && n < ZOOM[zoom].n) press(K_POINT, n);
        else if (s == SDLK_RIGHT || enter) press(K_POINT, (point + 1) % ZOOM[zoom].n);
        else if (s == SDLK_LEFT) press(K_POINT, (point + ZOOM[zoom].n - 1) % ZOOM[zoom].n);
        else return 1;
    } else if (mode == END && (s == SDLK_RETURN || s == SDLK_KP_ENTER)) press(K_AGAIN, 0);
    else return 1;
    draw();
    return 1;
}
static void beat_step(void)
{
    Uint32 p = (SDL_GetTicks() - beat_start) % BEAT;
    int f = p < 70 ? 1 : p < 160 ? 2 : p < 230 ? 1 : p > 300 && p < 380 ? 3 : 0;
    int n = RATE * BEAT / 1000 * 2;
    if (dev && beat_wave && SDL_GetQueuedAudioSize(dev) < (Uint32)n) SDL_QueueAudio(dev, beat_wave, (Uint32)n);
    if (f == beat_frame || !(scr = SDL_GetWindowSurface(win))) return;
    beat_frame = f;
    int keep_n = nitems;
    put(f ? beat_pic[f - 1] : near_pic, scr, NEAR_AT.x, NEAR_AT.y);
    nitems = 1; near_points(); nitems = keep_n;                 /* the points come right after the button at the top */
    SDL_UpdateWindowSurfaceRects(win, &NEAR_AT, 1);
}
static SDL_Surface *mirror(SDL_Surface *s)
{
    SDL_Surface *d = SDL_CreateRGBSurfaceWithFormat(0, s->w, s->h, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!d) exit(1);
    for (int y = 0; y < s->h; y++) for (int x = 0; x < s->w; x++) row(d, y)[x] = row(s, y)[s->w - 1 - x];
    return d;
}
static SDL_Surface *solid(const char *n)        /* a picture without transparency, in the colours of the window */
{
    SDL_Surface *p = pic(n), *d = SDL_ConvertSurface(p, scr->format, 0);
    SDL_FreeSurface(p);
    if (!d) { fprintf(stderr, "no memory\n"); exit(1); }
    SDL_SetSurfaceBlendMode(d, SDL_BLENDMODE_NONE);
    return d;
}

/* ---------------------------------------------------------------- the "?" */
static void help_tips(void)
{
    if (mode == BODY) {
        aiuto_example("esempio_corpo1 esempio_corpo2", "Guarda com’è fatto il corpo umano, uno strato alla volta, e poi da vicino.");
        aiuto_item(K_LAYER, -1, "Pelle|quello che vedi allo specchio\nMuscoli|ti fanno muovere\nOssa|tengono su il corpo\nOrgani|cuore, polmoni e gli altri\nSangue|i tubi in cui viaggia");
        aiuto_area(180, 64, 300, 408, "Clicca una parte del corpo per scoprire a che cosa serve.");
        aiuto_item(K_FACT, -1, "Ogni parte ha tre scoperte: clicca 1, 2 e 3 per leggerle.");
        aiuto_item(K_LENS, -1, "Clicca il cerchio per guardare dentro, da vicino.");
        aiuto_item(K_GAMES, -1, "Qui ci sono due giochi: rimonta lo scheletro e rimetti gli organi.");
        aiuto_key("Clic", "apre la parte o il pulsante");
        aiuto_key("Su e giù", "cambiano lo strato");
        aiuto_key("Destra, sinistra", "passano a un’altra parte");
        aiuto_key("1 - 3", "aprono una scoperta");
        aiuto_key("Invio", "apre la scoperta dopo");
    } else if (mode == NEAR) {
        aiuto_say("Una parte del corpo vista da vicino: ecco com’è fatta dentro.");
        aiuto_item(K_POINT, -1, "Clicca i numeri per sapere a che cosa serve ogni pezzo.");
        aiuto_item(K_FACT, -1, "Ognuno ha tre scoperte da leggere.");
        aiuto_item(K_SOUND, -1, "Fai battere il cuore e ascoltalo.");
        aiuto_item(K_OTHER, -1, "Passa a un’altra parte.");
        aiuto_key("Clic", "apre un numero");
        aiuto_key(ZOOM[zoom].n == 4 ? "1 - 4" : ZOOM[zoom].n == 5 ? "1 - 5" : "1 - 6", "aprono un numero");
        aiuto_key("Destra, sinistra", "numero dopo o prima");
        aiuto_key("Invio", "numero dopo");
    } else if (mode == MENU) {
        aiuto_say("Due giochi: rimonta lo scheletro o rimetti gli organi al loro posto.");
        aiuto_item(K_GAME, -1, "Clicca un gioco. Le stelle sono il tuo risultato migliore.");
        aiuto_key("Clic", "sceglie un gioco");
    } else if (mode == GAME) {
        aiuto_first("gioco");
        aiuto_say("Rimetti ogni pezzo al suo posto nel corpo.");
        aiuto_item(K_PIECE, -1, "Tieni premuto su un pezzo, trascinalo sul corpo e lascialo.");
        aiuto_say("Posto giusto|il pezzo resta lì\nPosto sbagliato|torna indietro\nDopo due errori|ti faccio vedere dove va");
        aiuto_area(456, 324, 330, 142, "Qui leggi che cosa hai messo e a che cosa serve.");
        aiuto_key("Trascina", "sposta un pezzo sul corpo");
    } else { aiuto_say("Più sei veloce e meno sbagli, più punti fai."); aiuto_key("Invio", "gioca ancora"); }
}

int main(void)
{
    char s[40];
    kit_start("Corpo umano");
    aiuto_tell = help_tips;
    trace = getenv("EEE_TRACE") != NULL; times = getenv("EEE_TIMES") != NULL;
    plain = solid("corpo_bg"); sky = plain;
    for (int i = 0; i < NLAYER; i++) {
        snprintf(s, sizeof s, "corpo_s%d", i); layer_pic[i] = solid(s);
        char p[700];
        snprintf(p, sizeof p, "%s/art/corpo_h%d.png", dir, i);
        hit[i] = IMG_Load(p);
        if (!hit[i] || hit[i]->format->BytesPerPixel != 1 || hit[i]->w != W || hit[i]->h != H) { fprintf(stderr, "picture %s is not usable\n", p); return 1; }
        measure(i);
    }
    for (int i = 0; i < 3; i++) { snprintf(s, sizeof s, "corpo_zb%d", i); beat_pic[i] = solid(s); }
    for (int i = 0; i < NZOOM; i++) { snprintf(s, sizeof s, "corpo_v%d", i); lens[i] = pic(s); }
    for (int g = 0; g < 2; g++) {
        snprintf(s, sizeof s, "corpo_b%d", g); board[g] = solid(s);
        snprintf(s, sizeof s, "corpo_g%d", g); icon[g] = pic(s);
        for (int i = 0; i < NPIECE; i++) { snprintf(s, sizeof s, "corpo_p%d_%d", g, i); piece_pic[g][i][0] = pic(s); if (PIECE[g][i].pair) piece_pic[g][i][1] = mirror(piece_pic[g][i][0]); }
    }
    base = SDL_ConvertSurface(plain, scr->format, 0);
    if (!base) { fprintf(stderr, "no memory\n"); return 1; }
    SDL_SetSurfaceBlendMode(base, SDL_BLENDMODE_NONE);
    home[0] = pic("b_esci"); home[1] = pic("b_esci_f"); back[0] = pic("b_indietro"); back[1] = pic("b_indietro_f");
    star[0] = pic("sistema_stella0"); star[1] = pic("sistema_stella1");
    for (int i = 0; i < 2; i++) star_s[i] = smaller(star[i], 26, 26);
    load_keep();
    printf("corpo ready after %u ms\n", SDL_GetTicks()); fflush(stdout);
    draw();
    Uint32 last = SDL_GetTicks();
    for (;;) {
        SDL_Event ev;
        int again = 0, moved = 0;
        if (SDL_WaitEventTimeout(&ev, beating ? 20 : 200)) do switch (ev.type) {
            case SDL_QUIT: if (times) printf("corpo: %u pictures, %.1f ms each, slowest %u ms\n", d_n, d_n ? (double)d_sum / d_n : 0, d_max); if (dev) SDL_CloseAudioDevice(dev); return 0;
            case SDL_WINDOWEVENT: again = 1; break;
            case SDL_KEYDOWN: if (!key(&ev.key)) return 0; break;
            case SDL_MOUSEMOTION: {
                mx = ev.motion.x; my = ev.motion.y;
                if (drag >= 0) { moved = 1; break; }
                int h = at(mx, my), o = mode == BODY && h < 0 ? part_at(mx, my) : -1;
                if (h != hover || o != over) { hover = h; over = o; if (mode != GAME) again = 1; else if (h < 1) again = 1; }
                break; }
            case SDL_MOUSEBUTTONUP:
                if (ev.button.button == SDL_BUTTON_LEFT && drag >= 0) { mx = ev.button.x; my = ev.button.y; drop(); hover = -1; again = 1; moved = 0; }
                break;
            case SDL_MOUSEBUTTONDOWN: {
                if (ev.button.button != SDL_BUTTON_LEFT || drag >= 0) break;
                mx = ev.button.x; my = ev.button.y;
                int i = at(mx, my), p;
                if (i >= 0 && items[i].kind == K_PIECE) { drag = items[i].arg / 2; drag_slot = items[i].arg % 2; hover = -1; again = 1; }
                else if (i >= 0) { if (!press(items[i].kind, items[i].arg)) return 0; draw(); hover = at(mx, my); again = 1; }
                else if (mode == BODY && (p = part_at(mx, my)) >= 0) { open_part(p); again = 1; }
                break; }
        } while (SDL_PollEvent(&ev));
        Uint32 t = SDL_GetTicks();
        if (toast_end && SDL_TICKS_PASSED(t, toast_end)) { toast_end = 0; again = 1; }
        if (mode == GAME) {
            Uint32 old = msec / 1000;
            msec += SDL_min(1000, t - last);
            if (msec / 1000 != old && !again && (scr = SDL_GetWindowSurface(win))) {
                game_head();
                if (drag >= 0) { SDL_BlitSurface(scr, &HEAD, base, &(SDL_Rect){HEAD.x, HEAD.y, 0, 0}); moved = 1; }
                SDL_UpdateWindowSurfaceRects(win, &HEAD, 1);
            }
        }
        last = t;
        if (again) draw(); else if (moved && drag >= 0) show_drag();
        if (beating) beat_step();
    }
}
