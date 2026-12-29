/* Mondo: the 197 countries of the world, one continent at a time, to explore and to play with.
   Maps: Natural Earth (public domain). Flags: flag-icons (MIT licence). */
#include "kit.h"
#include "art/mondo_dati.h"

#define VY 72
#define VW 456
#define VH 400
#define PW 308
#define GW 1140                                 /* the big maps, 2.5 times the small ones: for the lens and for the journey */
#define GH 1000
#define LR 84                                   /* the lens */
#define TW 776                                  /* the wide maps: the world and the journey */
#define WH 316
#define TH 282
#define SAVEFILE ".mondo"

enum { WORLD, EXPLORE, MENU, LIGHT, TRIP, SPY, END };
enum { G_LIGHT, G_TRIP, G_SPY, NGAME };
enum { K_BACK, K_TAB, K_CONT, K_WORLDGAME, K_LEVEL, K_GAME, K_PREV, K_NEXT, K_CARD, K_MORE, K_MINI, K_CLUE, K_GO, K_AGAIN, K_MENU };
typedef struct { SDL_Rect r; int kind, arg; } Item;

static const char *CNAME[7] = {"Tutto il mondo", "Europa", "Africa", "Asia", "Nord America", "Sud America", "Oceania"};
static const char *GNAME[NGAME] = {"Accendi", "Viaggio", "Il detective"};
static const char *GHELP[NGAME] = {"Trova i Paesi sulla mappa: veloce e senza errori!", "Passa da un Paese all’altro per la strada più corta.", "Scopri il Paese misterioso con pochi indizi."};
static const char *LEVEL[3] = {"Facile", "Medio", "Difficile"};
enum { SEA = 0x2c4fb8, LAND = 0x6b4a9a, GOOD = 0x4cc06a, BAD = 0xff7a8c, DEEP = 0x461a66, OFF = 0x43307a, LATE = 0xa294c8, PINK = 0xff8fd0, WAY = 0x8a74d6 };
static const Uint32 PAL[5] = {0xff8a5c, 0x4cc06a, 0xff8fd0, 0xb9a2ff, 0x5fd6c8};
static const Uint32 CCOL[7] = {0, 0xff8a5c, 0xffd873, 0xff8fd0, 0x4cc06a, 0x5fd6c8, 0xb9a2ff};
static const SDL_Color GOLD = {255, 212, 92, 255};
static const int CLABEL[7][2] = {{0, 0}, {409, 106}, {418, 226}, {548, 138}, {208, 130}, {258, 279}, {638, 314}};     /* names on the world map */

static SDL_Surface *map[7][2], *world, *view, *wide, *mini, *flags, *shapes, *back[2][2], *arrow[2][2], *icon[NGAME], *star[2], *star_s[2];
static TTF_Font *f13;
static int npix[7][NC + 1];                     /* how big each country is on its small map */
static int count[7], first[7];
static int mode, tab, cont, level, sel, over, over_cont, hover = -1, nitems;
static int vx = 12, px = 480;                   /* where the map and the panel are */
static Item items[48];
static int lens, lens_x, lens_y, ptr_x, ptr_y;  /* the lens and its centre on the small map */
static Uint32 moved_at;
/* games */
static int game, turn, total, errors, answer, tries, wrong, newbest, solved, score, gain;
static int order[NC], streak, last_found, seconds, picking;
static Uint32 started, asked_at;
static Uint8 lit[NC + 1];                       /* 1 found at once, 2 found after a mistake */
static int path[200], npath, target, shortest, best_way[NC], choice[40], bysea[40], nchoice, page_no, wx, wy;
static int guess[8], nguess, clue, worth;
/* kept between uses */
static struct { char mark[8]; Uint8 seen[200], stars[7][NGAME][3]; Uint32 best[7][3]; } keep = {.mark = "MONDO1"};

/* ---------------------------------------------------------------- shapes */
static Uint32 *row(SDL_Surface *s, int y) { return (Uint32 *)((Uint8 *)s->pixels + y * s->pitch); }
static void rbox(int x, int y, int w, int h, int r, Uint32 c)
{
    for (int v = 0; v < h; v++) {
        double dy = v < r ? r - v - .5 : v >= h - r ? v - (h - r) + .5 : 0, in = dy > 0 ? r - sqrt(SDL_max(0, r * r - dy * dy)) : 0;
        int a = (int)in, cov = (int)((1 - (in - a)) * 255);
        if (y + v < 0 || y + v >= H) continue;
        Uint32 *o = row(scr, y + v);
        if (in > 0) {
            if (x + a >= 0 && x + a < W) o[x + a] = mix(o[x + a], c, cov);
            if (x + w - 1 - a >= 0 && x + w - 1 - a < W) o[x + w - 1 - a] = mix(o[x + w - 1 - a], c, cov);
            a++;
        }
        box(scr, (SDL_Rect){x + a, y + v, w - 2 * a, 1}, c);
    }
}
static void add(int kind, int arg, SDL_Rect r) { if (nitems < (int)SDL_arraysize(items)) items[nitems++] = (Item){r, kind, arg}; }
static int is_hover(void) { return hover == nitems; }
static void pill(int x, int y, int w, int h, const char *s, int kind, int arg, Uint32 bg_c, SDL_Color fg)
{
    TTF_Font *f = h > 40 ? f18 : f16;
    if (is_hover()) { rbox(x - 5, y - 5, w + 10, h + 10, h / 2 + 5, SUN); rbox(x - 2, y - 2, w + 4, h + 4, h / 2 + 2, NIGHT); }
    rbox(x, y, w, h, h / 2, bg_c);
    text(f, s, x + w / 2, y + (h - TTF_FontHeight(f)) / 2, fg, 1, w - 16);
    add(kind, arg, (SDL_Rect){x, y, w, h});
}
/* text on more lines; returns the y below it */
static int para(TTF_Font *f, const char *s, int x, int y, int w, int lh, SDL_Color c, int align)
{
    char line[560] = "", word[120], trial[700];
    int tw;
    while (*s) {
        int n = (int)strcspn(s, " ");
        snprintf(word, sizeof word, "%.*s", n, s);
        s += n; while (*s == ' ') s++;
        snprintf(trial, sizeof trial, "%s%s%s", line, *line ? " " : "", word);
        TTF_SizeUTF8(f, trial, &tw, NULL);
        if (tw > w && *line) { text(f, line, align ? x + w / 2 : x, y, c, align, 0); y += lh; snprintf(line, sizeof line, "%s", word); }
        else snprintf(line, sizeof line, "%.*s", (int)sizeof line - 1, trial);
    }
    if (*line) { text(f, line, align ? x + w / 2 : x, y, c, align, 0); y += lh; }
    return y;
}
/* the text in the biggest letters that fit */
static void fit(const char *s, int x, int y, SDL_Color c, int align, int max)
{
    TTF_Font *f[4] = {f28, f20, f18, f16};
    int w = 0, i = 0;
    for (; i < 4; i++) { TTF_SizeUTF8(f[i], s, &w, NULL); if (w <= max) break; }
    if (i > 3) i = 3;
    text(f[i], s, x, y + (TTF_FontHeight(f28) - TTF_FontHeight(f[i])) / 2, c, align, max);
}
static void label(const char *s, int cx, int cy, int x0, int x1, int y0, int y1, Uint32 c, SDL_Color fg)
{
    int w = 0;
    TTF_SizeUTF8(f15, s, &w, NULL);
    cx = SDL_clamp(cx, x0 + w / 2 + 16, x1 - w / 2 - 16); cy = SDL_clamp(cy, y0 + 16, y1 - 16);
    rbox(cx - w / 2 - 12, cy - 14, w + 24, 28, 14, c);
    text(f15, s, cx, cy - 10, fg, 1, 0);
}
static void fact_box(int x, int y, int h, const char *title, const char *s, Uint32 c, SDL_Color fg)
{
    rbox(x + 12, y, PW - 24, h, 16, c);
    text(f16, title, x + 26, y + 8, fg, 0, PW - 52);
    para(f16, s, x + 26, y + 30, PW - 48, 19, fg, 0);
}
static void flag(int i, int x, int y, int w)
{
    SDL_Rect r = {(i - 1) % 14 * 72, (i - 1) / 14 * 54, 72, 54};
    if (w == 72) { SDL_BlitSurface(flags, &r, scr, &(SDL_Rect){x, y, 0, 0}); return; }
    static SDL_Surface *one;                    /* smaller flags */
    if (!one) { one = SDL_CreateRGBSurfaceWithFormat(0, 72, 54, 32, SDL_PIXELFORMAT_ARGB8888); SDL_SetSurfaceBlendMode(flags, SDL_BLENDMODE_NONE); }
    SDL_SetSurfaceBlendMode(flags, SDL_BLENDMODE_NONE);
    SDL_BlitSurface(flags, &r, one, NULL);
    SDL_SetSurfaceBlendMode(flags, SDL_BLENDMODE_BLEND);
    SDL_Surface *s = smaller(one, w, w * 3 / 4);
    if (s) { put(s, scr, x, y); SDL_FreeSurface(s); }
}
static void clock_text(char *s, size_t n, int sec) { snprintf(s, n, "%d:%02d", sec / 60, sec % 60); }
static void thousands(char *s, size_t n, unsigned v) { if (v > 999) snprintf(s, n, "%u.%03u", v / 1000, v % 1000); else snprintf(s, n, "%u", v); }

/* ---------------------------------------------------------------- saving */
static void keep_path(char *p, size_t n) { const char *h = getenv("HOME"); snprintf(p, n, "%s/" SAVEFILE, h ? h : "/tmp"); }
static void load_keep(void)
{
    char p[700];
    keep_path(p, sizeof p);
    FILE *f = fopen(p, "rb");
    if (!f) return;
    __typeof__(keep) k;
    if (fread(&k, sizeof k, 1, f) == 1 && !memcmp(k.mark, "MONDO1", 7)) {
        keep = k;
        for (int c = 0; c < 7; c++) for (int g = 0; g < NGAME; g++) for (int l = 0; l < 3; l++) keep.stars[c][g][l] = SDL_min(3, keep.stars[c][g][l]);
        for (int i = 0; i < 200; i++) keep.seen[i] = !!keep.seen[i];
    }
    fclose(f);
}
static void store_keep(void)
{
    char p[700], t[720];
    keep_path(p, sizeof p);
    snprintf(t, sizeof t, "%s.tmp", p);
    FILE *f = fopen(t, "wb");
    int ok = f && fwrite(&keep, sizeof keep, 1, f) == 1 && !fflush(f) && !fsync(fileno(f));
    if (f && fclose(f)) ok = 0;
    if (!ok || rename(t, p)) { fprintf(stderr, "saving %s failed\n", p); unlink(t); }
}
static int seen_count(int c) { int n = 0; for (int i = 1; i <= NC; i++) n += (!c || CO[i].cont == c) && keep.seen[i]; return n; }

/* ---------------------------------------------------------------- maps */
static void load_cont(int c)
{
    if (map[c][0]) return;
    char n[20];
    Uint32 t = SDL_GetTicks();
    snprintf(n, sizeof n, "mondo_%d", c); map[c][0] = pic(n);
    snprintf(n, sizeof n, "mondo_%dg", c); map[c][1] = pic(n);
    for (int y = 0; y < VH; y++) { Uint32 *z = row(map[c][0], y); for (int x = 0; x < VW; x++) { int r = (z[x] >> 16) & 255; if (r <= NC) npix[c][r]++; } }
    if (getenv("EEE_TIMES")) { printf("continent %d loaded in %u ms\n", c, SDL_GetTicks() - t); fflush(stdout); }
}
static Uint32 pixel(Uint32 q, const Uint32 *col, Uint32 border)
{
    unsigned g = (q >> 8) & 255, b = q & 255;
    Uint32 out = g == 255 ? col[(q >> 16) & 255] : g ? mix(SEA, col[(q >> 16) & 255], g) : SEA;
    return b ? mix(out, border, b) : out;
}
static void paint(SDL_Surface *to, SDL_Surface *from, int sx, int sy, const Uint32 *col, Uint32 border)
{
    Uint32 last = 0, out = SEA | 0xff000000;
    last = ~0u;
    for (int y = 0; y < to->h; y++) {
        Uint32 *z = row(from, y + sy) + sx, *o = row(to, y);
        for (int x = 0; x < to->w; x++) { if (z[x] != last) { last = z[x]; out = pixel(last, col, border); } o[x] = out; }
    }
}
/* the countries that are too small for the map are dots */
static void dots(SDL_Surface *to, int c, int big, int ox, int oy, const Uint32 *col)
{
    for (int i = first[c]; i < first[c] + count[c]; i++) {
        double r = CO[i].at[big].r;
        if (r <= 0) continue;
        disc(to, CO[i].at[big].x + ox, CO[i].at[big].y + oy, r + (big ? 1.2 : .8), 0xffffff);
        disc(to, CO[i].at[big].x + ox, CO[i].at[big].y + oy, r - (big ? .6 : .5), col[i]);
    }
}
/* the country at a point of the small or big map; 0 = none */
static int country_at(int c, int big, int x, int y)
{
    int w = big ? GW : VW, h = big ? GH : VH, best = 0;
    double bd = 1e9;
    if (x < 0 || y < 0 || x >= w || y >= h) return 0;
    for (int i = first[c]; i < first[c] + count[c]; i++) if (CO[i].at[big].r > 0) {
        double d = hypot(x - CO[i].at[big].x, y - CO[i].at[big].y);
        if (d <= CO[i].at[big].r + (big ? 5 : 2) && d < bd) { bd = d; best = i; }
    }
    if (best) return best;
    for (int d = 0; d < (big ? 9 : 5); d++) for (int k = 0; k < (d ? 8 : 1); k++) {
        static const int D[8][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {-1, 1}, {1, -1}, {-1, -1}};
        int u = x + D[k][0] * d, v = y + D[k][1] * d, r;
        if (u < 0 || v < 0 || u >= w || v >= h) continue;
        r = (row(map[c][big], v)[u] >> 16) & 255;
        if (r && r <= NC) return r;
        if (!d && r) return 0;                  /* on land of another continent */
    }
    return 0;
}
static int cont_of(int id) { return id >= 201 && id <= 206 ? id - 200 : id == 198 ? 3 : id && id <= NC ? CO[id].cont : 0; }
static int cont_at(int x, int y)
{
    x -= 12; y -= VY;
    if (x < 0 || y < 0 || x >= TW || y >= WH) return 0;
    for (int d = 0; d < 22; d++) for (int k = 0; k < (d ? 16 : 1); k++) {
        int u = x + (int)lround(cos(k * M_PI / 8) * d), v = y + (int)lround(sin(k * M_PI / 8) * d), c;
        if (u >= 0 && v >= 0 && u < TW && v < WH && (c = cont_of((row(world, v)[u] >> 16) & 255))) return c;
    }
    return 0;
}
static int has_lens(void) { return !picking && ((mode == EXPLORE) || mode == LIGHT || (mode == SPY && !solved)); }
static int in_map(int x, int y) { return x >= vx && y >= VY && x < vx + VW && y < VY + VH; }
static int in_lens(int x, int y) { return lens && hypot(x - vx - lens_x, y - VY - lens_y) <= LR; }
/* a small country near the pointer: worth a lens */
static int small_near(int x, int y)
{
    for (int i = first[cont]; i < first[cont] + count[cont]; i++)
        if ((CO[i].at[0].r > 0 || npix[cont][i] < 280) && hypot(x - CO[i].at[0].x, y - CO[i].at[0].y) < 34) return 1;
    return 0;
}
static int country_under(int x, int y)
{
    if (!in_map(x, y)) return 0;
    x -= vx; y -= VY;
    if (lens && hypot(x - lens_x, y - lens_y) <= LR) return country_at(cont, 1, (int)(lens_x * 2.5) + x - lens_x, (int)(lens_y * 2.5) + y - lens_y);
    return country_at(cont, 0, x, y);
}
static void draw_lens(const Uint32 *col)
{
    int cx = vx + lens_x, cy = VY + lens_y, gx = (int)(lens_x * 2.5), gy = (int)(lens_y * 2.5);
    static SDL_Surface *glass;
    if (!glass) glass = SDL_CreateRGBSurfaceWithFormat(0, 2 * LR + 1, 2 * LR + 1, 32, SDL_PIXELFORMAT_XRGB8888);
    if (!glass) return;
    for (int y = 0; y <= 2 * LR; y++) for (int x = 0; x <= 2 * LR; x++) {
        int u = gx + x - LR, v = gy + y - LR;
        row(glass, y)[x] = u >= 0 && v >= 0 && u < GW && v < GH ? pixel(row(map[cont][1], v)[u], col, 0xffffff) : SEA;
    }
    dots(glass, cont, 1, LR - gx, LR - gy, col);
    for (int y = -LR - 5; y <= LR + 5; y++) {
        if (cy + y < VY || cy + y >= VY + VH) continue;
        Uint32 *o = row(scr, cy + y);
        for (int x = -LR - 5; x <= LR + 5; x++) {
            if (cx + x < vx || cx + x >= vx + VW) continue;
            double d = sqrt(x * x + y * y);
            if (d <= LR - .5) o[cx + x] = row(glass, y + LR)[x + LR];
            else if (d < LR + 4) o[cx + x] = SUN;
            else if (d < LR + 5) o[cx + x] = mix(o[cx + x], SUN, (unsigned)((LR + 5 - d) * 255));
        }
    }
}
static void ring(int cx, int cy, int r, Uint32 c)
{
    for (int y = -r - 2; y <= r + 2; y++) for (int x = -r - 2; x <= r + 2; x++) {
        double a = 2.2 - fabs(sqrt(x * x + y * y) - r);
        if (a > 0 && cx + x >= 0 && cx + x < W && cy + y >= VY && cy + y < VY + VH) { Uint32 *o = row(scr, cy + y) + cx + x; *o = mix(*o, c, a >= 1 ? 255 : (unsigned)(a * 255)); }
    }
}
static void arrow_to(double x, double y, double X, double Y)
{
    double d = hypot(X - x, Y - y), n = SDL_min(46, d * .7), c = (X - x) / SDL_max(d, 1), s = (Y - y) / SDL_max(d, 1);
    for (int k = 0; k < 2; k++) {
        for (double t = 0; t < n; t += 1.5) disc(scr, x + c * t, y + s * t, k ? 1.4 : 3, k ? SUN : NIGHT);
        for (double t = 0; t < 11; t += 1) for (double q = -(11 - t) * .6; q <= (11 - t) * .6; q += 1) disc(scr, x + c * (n + t) - s * q, y + s * (n + t) + c * q, k ? .7 : 2, k ? SUN : NIGHT);
    }
    disc(scr, x, y, 4.5, NIGHT); disc(scr, x, y, 3, 0xffffff);
}
static const char *WIND[8] = {"nord", "nord-est", "est", "sud-est", "sud", "sud-ovest", "ovest", "nord-ovest"};
static int km(int a, int b)
{
    double r = M_PI / 180, p = CO[a].lat * r, q = CO[b].lat * r, l = (CO[b].lon - CO[a].lon) * r;
    return (int)(6371 * 2 * asin(SDL_min(1, sqrt(pow(sin((q - p) / 2), 2) + cos(p) * cos(q) * pow(sin(l / 2), 2)))));
}
static void guess_text(char *s, size_t n, int g)
{
    double l = CO[answer].lon - CO[g].lon, r = M_PI / 180;
    if (l > 180) l -= 360;
    if (l < -180) l += 360;
    double dy = (CO[answer].lat - CO[g].lat), dx = l * cos((CO[answer].lat + CO[g].lat) / 2 * r);
    int w = (int)lround(atan2(dx, dy) / (M_PI / 4) + 8) % 8, d = km(g, answer), step = d < 1000 ? 50 : 100;
    d = SDL_max(50, (d + step / 2) / step * step);
    char t[20];
    thousands(t, sizeof t, (unsigned)d);
    snprintf(s, n, "%s: %s km a %s", CO[g].name, t, WIND[w]);
}

static void map_colors(Uint32 *col)
{
    for (int i = 0; i < 256; i++) col[i] = LAND;
    for (int i = first[cont]; i < first[cont] + count[cont]; i++) {
        Uint32 c = PAL[CO[i].col];
        if (mode == EXPLORE) c = i == sel ? SUN : !keep.seen[i] ? OFF : c;
        else if (mode == LIGHT || (mode == END && game == G_LIGHT)) {
            c = lit[i] == 1 ? c : lit[i] ? LATE : OFF;
            if (mode == LIGHT && i == wrong) c = BAD;
            if (mode == LIGHT && tries > 1 && i == answer) c = SUN;
        } else if (mode == SPY || mode == END) {
            c = OFF;
            for (int k = 0; k < nguess; k++) if (guess[k] == i) c = BAD;
            if (solved && i == answer) c = solved == 1 ? GOOD : SUN;
        }
        if (i == over && mode != END && !solved && c != SUN) c = mix(c, 0xffffff, c == OFF ? 60 : 110);
        col[i] = c;
    }
}
static void draw_map(void)
{
    static Uint32 last[256];
    static int last_cont = -1;
    Uint32 col[256];
    char s[120];
    map_colors(col);
    if (last_cont != cont || memcmp(col, last, sizeof last)) {
        paint(view, map[cont][0], 0, 0, col, 0xffffff);
        dots(view, cont, 0, 0, 0, col);
        memcpy(last, col, sizeof last); last_cont = cont;
    }
    put(view, scr, vx, VY);
    int show = mode == EXPLORE ? over ? over : sel : mode == LIGHT ? lens ? 0 : last_found : mode == SPY && solved ? answer : 0;
    if (mode == SPY && !solved) for (int k = 0; k < nguess; k++) arrow_to(vx + CO[guess[k]].at[0].cx, VY + CO[guess[k]].at[0].cy, vx + CO[answer].at[0].cx, VY + CO[answer].at[0].cy);
    if ((mode == LIGHT && tries > 1) || (mode == SPY && solved)) if (CO[answer].at[0].r > 0 || npix[cont][answer] < 280) ring(vx + CO[answer].at[0].x, VY + CO[answer].at[0].y, 15, SUN);
    if (lens && has_lens()) draw_lens(col);
    if (mode == SPY && !solved && nguess) {
        int g = guess[nguess - 1], y = VY + CO[g].at[0].cy;
        guess_text(s, sizeof s, g);
        label(s, vx + CO[g].at[0].cx, CO[answer].at[0].cy > CO[g].at[0].cy ? y - 24 : y + 26, vx, vx + VW, VY, VY + VH, NIGHT, WHITE);
    }
    if (show) {
        int x = vx + CO[show].at[0].x, y = VY + CO[show].at[0].y - (CO[show].at[0].r > 0 ? 26 : 6);
        if (lens && mode == EXPLORE) { x = vx + lens_x; y = VY + lens_y - LR - 16; if (y < VY + 14) y = VY + lens_y + LR + 16; }
        else if (over && mode == EXPLORE) y -= 24;
        label(CO[show].name, x, y, vx, vx + VW, VY, VY + VH, show == sel && mode == EXPLORE ? SUN : NIGHT, show == sel && mode == EXPLORE ? DARK : WHITE);
    }
}

/* ---------------------------------------------------------------- the world */
static void draw_worldmap(void)
{
    static Uint32 last[256];
    static int drawn;
    Uint32 col[256];
    for (int i = 0; i < 256; i++) {
        int c = cont_of(i), id = i == 198 ? 0 : i, on = 0;
        if (i == 198) { for (int k = 1; k <= NC; k++) if (!strcmp(CO[k].code, "RUS")) id = k; }
        on = id && id <= NC && keep.seen[id];
        col[i] = !c ? LAND : on ? CCOL[c] : mix(CCOL[c], c == 2 ? 0x6b4a2a : NIGHT, c == 2 ? 130 : 110);
        if (c && c == over_cont) col[i] = mix(col[i], 0xffffff, 70);
    }
    if (!drawn || memcmp(col, last, sizeof last)) { paint(wide, world, 0, 0, col, NIGHT); memcpy(last, col, sizeof last); drawn = 1; }
    SDL_BlitSurface(wide, &(SDL_Rect){0, 0, TW, WH}, scr, &(SDL_Rect){12, VY, 0, 0});
    for (int c = 1; c <= 6; c++) {
        char s[30];
        int x = CLABEL[c][0], y = CLABEL[c][1], w, on = c == over_cont;
        TTF_SizeUTF8(f15, CNAME[c], &w, NULL);
        w = SDL_max(w, 62) + 24;
        rbox(x - w / 2, y - 21, w, 42, 15, on ? SUN : NIGHT);
        text(f15, CNAME[c], x, y - 20, on ? DARK : WHITE, 1, 0);
        snprintf(s, sizeof s, "%d di %d", seen_count(c), count[c]);
        text(f13, picking ? "clicca" : s, x, y - 1, on ? DARK : LILAC, 1, 0);
        add(K_CONT, c, (SDL_Rect){x - w / 2, y - 21, w, 42});
    }
}
static void draw_world(void)
{
    char s[60];
    draw_worldmap();
    rbox(12, 398, 776, 74, 18, PLUM);
    if (picking) {
        flag(answer, 30, 408, 72);
        fit(CO[answer].name, 116, 402, GOLD, 0, 300);
        text(f16, tries ? "No, prova un altro continente!" : last_found ? lit[last_found] == 2 ? "Trovato! E questo, in che continente è?" : "Giusto! E questo, in che continente è?" : "In che continente è?", 116, 438, WHITE, 0, 320);
        rbox(470, 409, 110, 52, 14, NIGHT); thousands(s, sizeof s, (unsigned)score); text(f20, s, 525, 412, WHITE, 1, 0); text(f13, "punti", 525, 438, LILAC, 1, 0);
        rbox(590, 409, 90, 52, 14, NIGHT); clock_text(s, sizeof s, seconds); text(f20, s, 635, 412, WHITE, 1, 0); text(f13, "tempo", 635, 438, LILAC, 1, 0);
        rbox(690, 409, 86, 52, 14, NIGHT); snprintf(s, sizeof s, "%d/%d", turn + 1, total); text(f20, s, 733, 412, WHITE, 1, 0); text(f13, "Paese", 733, 438, LILAC, 1, 0);
        return;
    }
    int n = seen_count(0);
    text(f20, tab ? "Dove vuoi giocare?" : "Scegli un continente", 32, 408, WHITE, 0, 290);
    text(f15, tab ? "Clicca un continente sulla mappa." : "Ogni Paese che scopri si accende.", 32, 437, LILAC, 0, 0);
    snprintf(s, sizeof s, "%d Paesi accesi su %d", n, NC);
    text(f16, s, 420, 412, GOLD, 1, 0);
    rbox(330, 442, 180, 12, 6, NIGHT);
    if (n) rbox(330, 442, SDL_max(12, 180 * n / NC), 12, 6, SUN);
    pill(540, 413, 232, 44, "Gioca con il mondo", K_WORLDGAME, 0, SUN, DARK);
}

/* ---------------------------------------------------------------- exploring */
static void fact_line(int *y, const char *l, const char *v)
{
    text(f15, l, px + 18, *y, LILAC, 0, 0);
    *y = para(f16, v, px + 112, *y - 1, PW - 120, 18, WHITE, 0) + 4;
}
static void panel_explore(void)
{
    char s[300], t[200];
    int c = px + PW / 2;
    rbox(px, VY, PW, VH, 18, PLUM);
    if (!sel) {
        text(f28, CNAME[cont], c, VY + 24, WHITE, 1, 0);
        int y = para(f18, "Clicca su un Paese: si accende e scopri i suoi segreti!", px + 24, VY + 76, PW - 48, 25, WHITE, 1);
        para(f16, "Se ti fermi vicino a un Paese piccolo, si apre una lente.", px + 24, y + 16, PW - 48, 21, LILAC, 1);
        rbox(px + 54, VY + 226, 200, 92, 16, NIGHT);
        snprintf(s, sizeof s, "%d", seen_count(cont));
        text(f28, s, c, VY + 234, GOLD, 1, 0);
        snprintf(s, sizeof s, "Paesi accesi su %d", count[cont]);
        text(f15, s, c, VY + 276, WHITE, 1, 0);
        text(f13, "Mappe: Natural Earth", c, VY + 352, LILAC, 1, 0);
        text(f13, "Bandiere: flag-icons, licenza MIT", c, VY + 370, LILAC, 1, 0);
        return;
    }
    const Country *r = &CO[sel];
    int y = VY + 88, n = 0, k;
    flag(sel, px + 18, VY + 16, 72);
    fit(r->name, px + 102, VY + 10, WHITE, 0, PW - 112);
    snprintf(s, sizeof s, "Capitale: %s", r->capital);
    int w;
    TTF_SizeUTF8(f15, s, &w, NULL);
    text(w > PW - 110 ? f13 : f15, w > 235 ? r->capital : s, px + 102, VY + 48, LILAC, 0, PW - 106);
    fact_line(&y, "Abitanti", r->people);
    fact_line(&y, "Lingue", r->langs);
    fact_line(&y, "Moneta", r->money);
    while (NEXT[sel][n]) n++;
    *s = 0;
    for (k = 0; k < n && (k < 4 || n == 5); k++) { snprintf(t, sizeof t, "%s%s", k ? ", " : "", CO[NEXT[sel][k]].name); strncat(s, t, sizeof s - strlen(s) - 1); }
    if (k < n) { snprintf(t, sizeof t, " e altri %d", n - k); strncat(s, t, sizeof s - strlen(s) - 1); }
    fact_line(&y, "Confina con", n ? s : "nessuno: ha solo il mare intorno");
    y = SDL_max(y + 4, VY + 214);
    fact_box(px, y, VY + 340 - y, "Lo sapevi?", r->fact, NIGHT, WHITE);
    put(arrow[0][is_hover()], scr, px + 12 - 8, VY + 348 - 8); add(K_PREV, 0, (SDL_Rect){px + 12, VY + 348, 44, 44});
    put(arrow[1][is_hover()], scr, px + PW - 56 - 8, VY + 348 - 8); add(K_NEXT, 0, (SDL_Rect){px + PW - 56, VY + 348, 44, 44});
    snprintf(s, sizeof s, "Accesi: %d su %d", seen_count(cont), count[cont]);
    text(f16, s, c, VY + 359, GOLD, 1, 0);
}

/* ---------------------------------------------------------------- game A: light the countries */
static int world_game;                          /* the light game over all the continents */
static int limit_time(int st) { return total * (st == 3 ? 8 - level : 16 - 2 * level) + (world_game ? total * (st == 3 ? 5 : 10) : 0); }
static int limit_errors(int st) { return st == 3 ? total / 10 : total / 4 + 1; }
static SDL_Rect CLOCK = {0, VY + 100, 136, 62};
static void draw_clock(void)
{
    char s[20];
    clock_text(s, sizeof s, seconds);
    CLOCK.x = px + 160;
    if (picking) { rbox(590, 409, 90, 28, 14, NIGHT); text(f20, s, 635, 412, WHITE, 1, 0); return; }
    rbox(CLOCK.x, CLOCK.y, CLOCK.w, CLOCK.h, 14, NIGHT);
    text(f28, s, CLOCK.x + CLOCK.w / 2, CLOCK.y + 3, seconds < limit_time(3) ? WHITE : LILAC, 1, 0);
    text(f13, "tempo", CLOCK.x + CLOCK.w / 2, CLOCK.y + 39, LILAC, 1, 0);
}
static void panel_light(void)
{
    char s[120], t[20];
    int c = px + PW / 2;
    rbox(px, VY, PW, VH, 18, PLUM);
    text(f16, "Dov’è…", px + 104, VY + 14, LILAC, 0, 0);
    flag(answer, px + 18, VY + 22, 72);
    fit(CO[answer].name, px + 104, VY + 38, GOLD, 0, PW - 114);
    rbox(px + 12, VY + 100, 140, 62, 14, NIGHT);
    thousands(s, sizeof s, (unsigned)score);
    text(f28, s, px + 82, VY + 103, WHITE, 1, 0);
    text(f13, "punti", px + 82, VY + 139, LILAC, 1, 0);
    draw_clock();
    text(f16, "Serie", px + 18, VY + 178, LILAC, 0, 0);
    for (int i = 0; i < 5; i++) put(star_s[i < streak], scr, px + 72 + i * 32, VY + 175);
    snprintf(s, sizeof s, "x%d", SDL_clamp(streak + 1, 1, 5));
    text(f20, s, px + PW - 20, VY + 176, streak ? GOLD : LILAC, 2, 0);
    if (tries > 1) fact_box(px, VY + 214, 84, "Eccolo!", "È quello giallo: cliccalo.", SUN, DARK);
    else if (wrong) { snprintf(s, sizeof s, "Quello è: %s.", CO[wrong].name); fact_box(px, VY + 214, 84, "No, riprova!", s, BAD, DARK); }
    else if (last_found && !world_game) {
        thousands(t, sizeof t, (unsigned)gain); snprintf(s, sizeof s, "%s: +%s punti", CO[last_found].name, t);
        fact_box(px, VY + 214, 84, lit[last_found] == 2 ? "Trovato!" : gain >= 160 * SDL_clamp(streak, 1, 5) ? "Velocissimo!" : "Giusto!", s, lit[last_found] == 2 ? LATE : GOOD, DARK);
    } else fact_box(px, VY + 214, 84, "Via!", "Cliccalo sulla mappa. Se è piccolo, fermati lì: si apre la lente.", NIGHT, WHITE);
    snprintf(s, sizeof s, errors == 1 ? "%d di %d, %d errore" : "%d di %d, %d errori", turn, total, errors);
    text(f16, s, c, VY + 310, WHITE, 1, 0);
    for (int st = 3; st > 1; st--) {
        int e = limit_errors(st);
        clock_text(t, sizeof t, limit_time(st));
        snprintf(s, sizeof s, e == 1 ? "%d stelle: entro %s e al massimo %d errore" : "%d stelle: entro %s e al massimo %d errori", st, t, e);
        text(f13, s, c, VY + 344 + (3 - st) * 19, LILAC, 1, PW - 10);
    }
}

/* ---------------------------------------------------------------- game B: the journey */
static int nexts(int i, int *out, int *sea)     /* the neighbours on the same continent, by land and by sea */
{
    int n = 0, k = 0;
    for (int s = 0; s < 2; s++, k++) for (; NEXT[i][k]; k++) if (CO[NEXT[i][k]].cont == CO[i].cont) { if (sea) sea[n] = s; out[n++] = NEXT[i][k]; }
    return n;
}
/* the steps from a to every country; -1 = no way */
static void steps_from(int a, int *d)
{
    int q[NC + 1], h = 0, t = 0, nb[40];
    for (int i = 0; i <= NC; i++) d[i] = -1;
    d[a] = 0; q[t++] = a;
    while (h < t) { int i = q[h++], n = nexts(i, nb, NULL); for (int k = 0; k < n; k++) if (d[nb[k]] < 0) { d[nb[k]] = d[i] + 1; q[t++] = nb[k]; } }
}
static void look_at(int x, int y) { wx = SDL_clamp(x - TW / 2, 0, GW - TW); wy = SDL_clamp(y - TH / 2, 0, GH - TH); }
static void arrive(int i)
{
    path[npath++] = i;
    keep.seen[i] = 1;
    nchoice = nexts(i, choice, bysea);
    page_no = 0;
    int x = CO[i].at[1].cx, y = CO[i].at[1].cy, X = CO[target].at[1].cx, Y = CO[target].at[1].cy;
    if (abs(X - x) < TW - 120 && abs(Y - y) < TH - 90) look_at((x + X) / 2, (y + Y) / 2); else look_at(x + (X > x ? 120 : -120), y + (Y > y ? 70 : -70));
    if (getenv("EEE_TIMES")) { printf("trip at %s, next", CO[i].code); int d[NC + 1]; steps_from(target, d); for (int k = 0; k < nchoice; k++) if (d[choice[k]] == d[i] - 1) { printf(" %d/%d", k, nchoice); break; } printf(" to %s\n", CO[target].code); fflush(stdout); }
}
static void draw_trip(void)
{
    Uint32 col[256];
    char s[120];
    int here = path[npath - 1];
    for (int i = 0; i < 256; i++) col[i] = i && i <= NC && CO[i].cont == cont ? OFF : LAND;
    for (int k = 0; k < npath; k++) col[path[k]] = WAY;
    col[target] = PINK;
    for (int k = 0; k < nchoice; k++) if (choice[k] != target) col[choice[k]] = col[choice[k]] == WAY ? mix(WAY, GOOD, 130) : GOOD;
    col[here] = SUN;
    if (over) col[over] = mix(col[over], 0xffffff, 110);
    static SDL_Surface *tv;
    if (!tv) tv = SDL_CreateRGBSurfaceWithFormat(0, TW, TH, 32, SDL_PIXELFORMAT_XRGB8888);
    paint(tv, map[cont][1], wx, wy, col, 0xffffff);
    dots(tv, cont, 1, -wx, -wy, col);
    /* the road */
    for (int pass = 0; pass < 2; pass++) for (int k = 1; k < npath; k++) {
        double x = CO[path[k - 1]].at[1].cx - wx, y = CO[path[k - 1]].at[1].cy - wy, X = CO[path[k]].at[1].cx - wx, Y = CO[path[k]].at[1].cy - wy, d = hypot(X - x, Y - y);
        for (double q = 0; q < d; q += 1.5) if (!pass || fmod(q, 14) < 8) disc(tv, x + (X - x) * q / d, y + (Y - y) * q / d, pass ? 1.4 : 3, pass ? SUN : NIGHT);
    }
    for (int k = 0; k < npath; k++) { disc(tv, CO[path[k]].at[1].cx - wx, CO[path[k]].at[1].cy - wy, 5.5, NIGHT); disc(tv, CO[path[k]].at[1].cx - wx, CO[path[k]].at[1].cy - wy, 3.4, 0xffffff); }
    put(tv, scr, 12, VY);
    int fx = 12 + CO[target].at[1].cx - wx, fy = VY + CO[target].at[1].cy - wy, out = fx < 12 || fx > 788 || fy < VY || fy > VY + TH;
    if (mode != END && !out && fy > VY + 34 && fx < 764) { box(scr, (SDL_Rect){fx - 1, fy - 32, 3, 32}, NIGHT); for (int q = 0; q < 20; q++) box(scr, (SDL_Rect){fx + 2, fy - 32 + q, 20 - 2 * abs(q - 10), 1}, BAD); }
    snprintf(s, sizeof s, "%sArrivo: %s%s", fx < 12 ? "« " : "", CO[target].name, fx > 788 ? " »" : "");
    if (mode != END) label(s, fx, fy + 18, 12, 788, VY, VY + TH, PINK, DARK);
    label(CO[here].name, 12 + CO[here].at[1].cx - wx, VY + CO[here].at[1].cy - wy - 22, 12, 788, VY, VY + TH, SUN, DARK);
    if (over && over != here && over != target) label(CO[over].name, 12 + CO[over].at[1].x - wx, VY + CO[over].at[1].y - wy - 22, 12, 788, VY, VY + TH, NIGHT, WHITE);
    /* below: where I am, the cards, the small map */
    rbox(12, 362, 776, 110, 18, PLUM);
    if (mode == END) return;
    text(f18, "Dove vai adesso?", 28, 370, WHITE, 0, 0);
    snprintf(s, sizeof s, "Sei qui: %s", CO[here].name); text(f15, s, 28, 397, WHITE, 0, 200);
    snprintf(s, sizeof s, "Tappe fatte: %d", npath - 1); text(f15, s, 28, 419, LILAC, 0, 200);
    snprintf(s, sizeof s, "Strada più corta: %d tappe", shortest); text(f15, s, 28, 441, GOLD, 0, 206);
    int many = nchoice > 4, per = many ? 3 : 4, from = page_no * per;
    for (int k = 0; k < per && from + k < nchoice; k++) {
        int i = choice[from + k], x = 236 + k * 102, h = is_hover() || over == i;
        rbox(x, 372, 96, 90, 14, h ? SUN : 0xffffff);
        flag(i, x + 20, 379, 56);
        int w, sea = bysea[from + k];
        TTF_SizeUTF8(f15, CO[i].name, &w, NULL);
        if (w <= 90) text(f15, CO[i].name, x + 48, sea ? 422 : 429, DARK, 1, 0);
        else para(f13, CO[i].name, x + 2, sea ? 418 : 424, 92, 14, DARK, 1);
        if (sea) text(f13, "per mare", x + 48, 444, (SDL_Color){44, 79, 184, 255}, 1, 0);
        add(K_CARD, i, (SDL_Rect){x, 372, 96, 90});
    }
    if (many) {
        int x = 236 + 3 * 102;
        rbox(x, 372, 96, 90, 14, is_hover() ? SUN : MAUVE);
        text(f18, "Altri", x + 48, 390, is_hover() ? DARK : WHITE, 1, 0);
        snprintf(s, sizeof s, "%d di %d", page_no + 1, (nchoice + 2) / 3);
        text(f15, s, x + 48, 418, is_hover() ? DARK : LILAC, 1, 0);
        add(K_MORE, 0, (SDL_Rect){x, 372, 96, 90});
    }
    /* the whole continent, small: click to look somewhere else */
    static SDL_Surface *all;
    if (!all) all = SDL_CreateRGBSurfaceWithFormat(0, VW, VH, 32, SDL_PIXELFORMAT_ARGB8888);
    static int m_cont, m_here, m_target;
    if (!mini || m_cont != cont || m_here != here || m_target != target) {
        if (over) col[over] = OFF;
        for (int i = 0; i < 256; i++) if (col[i] == GOOD) col[i] = OFF;
        col[here] = SUN;
        paint(all, map[cont][0], 0, 0, col, NIGHT);
        for (int y = 0; y < VH; y++) for (int x = 0; x < VW; x++) row(all, y)[x] |= 0xff000000;
        if (mini) SDL_FreeSurface(mini);
        mini = smaller(all, 114, 100); m_cont = cont; m_here = here; m_target = target;
    }
    int mx = 660, my = 367;
    if (is_hover()) box(scr, (SDL_Rect){mx - 2, my - 2, mini->w + 4, mini->h + 4}, SUN);
    put(mini, scr, mx, my);
    add(K_MINI, 0, (SDL_Rect){mx, my, mini->w, mini->h});
    disc(scr, mx + CO[target].at[0].cx / 4., my + CO[target].at[0].cy / 4., 3.5, PINK); disc(scr, mx + CO[here].at[0].cx / 4., my + CO[here].at[0].cy / 4., 3.5, SUN);
    SDL_Rect f = {mx + wx / 10, my + wy / 10, TW / 10, TH / 10};
    for (int i = 0; i < 2; i++) { box(scr, (SDL_Rect){f.x, f.y + i * (f.h - 1), f.w, 1}, 0xffffff); box(scr, (SDL_Rect){f.x + i * (f.w - 1), f.y, 1, f.h}, 0xffffff); }
}

/* ---------------------------------------------------------------- game C: the detective */
static const int PRICE[3] = {100, 150, 200};
static void clue_line(const char *t, const char *s, int y) { rbox(px + 12, y, PW - 24, 46, 14, NIGHT); text(f13, t, px + 26, y + 3, LILAC, 0, 0); text(f16, s, px + 26, y + 20, WHITE, 0, PW - 48); }
static void panel_spy(void)
{
    static const char *ASK[3] = {"La sua forma", "La bandiera", "La capitale"};
    const Country *a = &CO[answer];
    char s[200], t[20];
    int c = px + PW / 2;
    rbox(px, VY, PW, VH, 18, PLUM);
    if (solved) {
        flag(answer, px + 18, VY + 16, 72);
        text(f16, solved == 1 ? "Trovato!" : "Era questo:", px + 102, VY + 12, solved == 1 ? GOLD : LILAC, 0, 0);
        fit(a->name, px + 102, VY + 34, WHITE, 0, PW - 112);
        snprintf(s, sizeof s, "Capitale: %s", a->capital); text(f15, s, px + 18, VY + 84, LILAC, 0, PW - 30);
        snprintf(s, sizeof s, "Abitanti: %s", a->people); text(f15, s, px + 18, VY + 106, LILAC, 0, PW - 30);
        fact_box(px, VY + 136, 124, "Lo sapevi?", a->fact, solved == 1 ? GOOD : SUN, DARK);
        if (solved == 1) { thousands(t, sizeof t, (unsigned)worth); snprintf(s, sizeof s, "+%s punti", t); } else snprintf(s, sizeof s, "Nessun punto, stavolta");
        text(f20, s, c, VY + 278, GOLD, 1, 0);
        thousands(t, sizeof t, (unsigned)score); snprintf(s, sizeof s, "In tutto: %s punti", t); text(f15, s, c, VY + 308, LILAC, 1, 0);
        pill(px + 54, VY + 344, PW - 108, 44, turn + 1 < total ? "Avanti" : "Vedi le stelle", K_GO, 0, SUN, DARK);
        return;
    }
    text(f20, "Quale Paese è?", c, VY + 8, WHITE, 1, 0);
    if (!a->borders) snprintf(s, sizeof s, "Non confina con nessuno");
    else snprintf(s, sizeof s, a->sea == 2 ? "Si affaccia solo sul Mar Caspio" : a->sea ? "Ha il mare" : "Non ha il mare");
    clue_line("Indizio 1", s, VY + 38);
    if (!a->borders || !NEXT[answer][0]) { snprintf(s, sizeof s, "Abitanti: %s", a->people); }
    else if (a->borders == 255) snprintf(s, sizeof s, "Un suo vicino: %s", CO[NEXT[answer][0]].name);
    else snprintf(s, sizeof s, a->borders == 1 ? "Confina con %d solo Paese" : "Confina con %d Paesi", a->borders);
    clue_line("Indizio 2", s, VY + 88);
    static const int CY[3] = {VY + 138, VY + 206, VY + 274}, CH[3] = {64, 64, 46};
    for (int i = 0; i < 3; i++) {
        int y = CY[i], h = CH[i];
        if (clue >> i & 1) {
            rbox(px + 12, y, PW - 24, h, 14, NIGHT);
            if (i < 2) { text(f13, i ? "Indizio 4" : "Indizio 3", px + 26, y + 10, LILAC, 0, 0); text(f16, ASK[i], px + 26, y + 27, WHITE, 0, 0); }
            else { text(f13, "Indizio 5", px + 26, y + 3, LILAC, 0, 0); snprintf(s, sizeof s, "Capitale: %s", a->capital); text(f16, s, px + 26, y + 20, WHITE, 0, PW - 48); }
            if (i == 1) flag(answer, px + 200, y + 5, 72);
            if (!i) for (int v = 0; v < 60; v++) for (int u = 0; u < 96; u++) {
                unsigned g = row(shapes, (answer - 1) / 14 * 60 + v)[(answer - 1) % 14 * 96 + u] & 255;
                Uint32 *o = row(scr, y + 2 + v) + px + 188 + u;
                if (g) *o = mix(*o, SUN, g);
            }
        } else {
            int hh = 40, yy = y + (h - hh) / 2, on = is_hover();
            if (on) rbox(px + 9, yy - 3, PW - 18, hh + 6, 23, SUN);
            rbox(px + 12, yy, PW - 24, hh, 20, 0xffffff);
            text(f16, ASK[i], px + 30, yy + 10, DARK, 0, 0);
            rbox(px + PW - 88, yy + 6, 68, 28, 14, SUN);
            snprintf(s, sizeof s, "-%d", PRICE[i]); text(f16, s, px + PW - 54, yy + 10, DARK, 1, 0);
            add(K_CLUE, i, (SDL_Rect){px + 12, yy, PW - 24, hh});
        }
    }
    for (int i = 0; i < 2; i++) {
        int x = px + 12 + i * 146;
        rbox(x, VY + 328, 138, 62, 14, NIGHT);
        if (i) snprintf(s, sizeof s, "%d di %d", turn + 1, total); else thousands(s, sizeof s, (unsigned)worth);
        text(f20, s, x + 69, VY + 334, i ? WHITE : GOLD, 1, 0);
        text(f13, i ? "Paesi misteriosi" : "punti in palio", x + 69, VY + 364, LILAC, 1, 0);
    }
}

/* ---------------------------------------------------------------- choosing a game, and the end */
static void draw_menu(void)
{
    char s[80], t[20];
    for (int l = 0; l < 3; l++) pill(208 + l * 132, 70, 120, 38, LEVEL[l], K_LEVEL, l, l == level ? SUN : PLUM, l == level ? DARK : WHITE);
    static const char *WHAT[3] = {"i Paesi più grandi", "più Paesi", "tutti i Paesi"};
    text(f15, WHAT[level], W / 2, 114, LILAC, 1, 0);
    for (int i = 0; i < (cont ? NGAME : 1); i++) {
        int x = cont ? 28 + i * 252 : 280, y = 142, c = x + 120;
        if (is_hover()) { rbox(x - 7, y - 7, 254, 314, 26, SUN); rbox(x - 3, y - 3, 246, 306, 22, NIGHT); }
        rbox(x, y, 240, 300, 20, is_hover() ? MAUVE : PLUM);
        put(icon[i], scr, c - 36, y + 20);
        text(f20, cont ? GNAME[i] : "Giro del mondo", c, y + 104, WHITE, 1, 228);
        para(f16, cont ? GHELP[i] : "Trova il continente e poi il Paese, prima che puoi!", x + 18, y + 138, 204, 21, LILAC, 1);
        for (int k = 0; k < 3; k++) put(star_s[k < keep.stars[cont][i][level]], scr, c - 45 + k * 32, y + 220);
        if (i == G_LIGHT && keep.best[cont][level]) { thousands(t, sizeof t, keep.best[cont][level]); snprintf(s, sizeof s, "Record: %s punti", t); text(f15, s, c, y + 258, WHITE, 1, 0); }
        add(K_GAME, i, (SDL_Rect){x, y, 240, 300});
    }
}
static int stars_now(void)
{
    if (game == G_LIGHT) return errors <= limit_errors(3) && seconds <= limit_time(3) ? 3 : errors <= limit_errors(2) && seconds <= limit_time(2) ? 2 : 1;
    if (game == G_TRIP) return npath - 1 <= shortest ? 3 : npath - 1 <= shortest + 2 ? 2 : 1;
    return score >= total * 750 ? 3 : score >= total * 500 ? 2 : score > 0 ? 1 : 0;
}
static const char *praise(int n) { return n == 3 ? "Fantastico!" : n == 2 ? "Molto bene!" : n == 1 ? "Bene!" : "Continua così!"; }
static void panel_end(void)                     /* after "Accendi", next to the map with its lights on */
{
    char s[120], t[20];
    int n = stars_now(), c = px + PW / 2;
    rbox(px, VY, PW, VH, 18, PLUM);
    text(f28, !errors && n == 3 ? "Perfetto!" : praise(n), c, VY + 14, WHITE, 1, 0);
    for (int k = 0; k < 3; k++) put(star[k < n], scr, c - 124 + k * 88, VY + 58);
    thousands(s, sizeof s, (unsigned)score);
    text(f28, s, c, VY + 140, GOLD, 1, 0);
    text(f16, newbest ? "punti: è il tuo nuovo record!" : "punti", c, VY + 176, newbest ? WHITE : LILAC, 1, 0);
    clock_text(t, sizeof t, seconds);
    snprintf(s, sizeof s, !errors ? "Tempo %s, nessun errore" : errors == 1 ? "Tempo %s, %d errore" : "Tempo %s, %d errori", t, errors);
    text(f18, s, c, VY + 210, WHITE, 1, 0);
    if (!newbest) { thousands(t, sizeof t, keep.best[world_game ? 0 : cont][level]); snprintf(s, sizeof s, "Il tuo record: %s punti", t); text(f16, s, c, VY + 240, LILAC, 1, 0); }
    else text(f16, n == 3 ? "Riesci a essere più veloce?" : "Meno errori e più velocità: più stelle!", c, VY + 240, LILAC, 1, PW - 16);
    pill(px + 54, VY + 284, 200, 46, "Gioca ancora", K_AGAIN, 0, SUN, DARK);
    pill(px + 54, VY + 342, 200, 46, "Altri giochi", K_MENU, 0, 0xffffff, DARK);
}
static void end_trip(void)
{
    char s[400], t[80];
    int n = stars_now(), k = npath - 1;
    for (int i = 0; i < 3; i++) put(star_s[i < n], scr, 28 + i * 32, 372);
    text(f20, praise(n), 28, 402, WHITE, 0, 180);
    snprintf(s, sizeof s, "Arrivo in %d tappe", k); text(f15, s, 28, 434, LILAC, 0, 180);
    if (n == 3) snprintf(s, sizeof s, "Hai trovato la strada più corta!");
    else {
        snprintf(s, sizeof s, "Bastavano %d tappe: ", shortest);
        for (int i = 0; i <= shortest; i++) { snprintf(t, sizeof t, "%s%s", i ? ", " : "", CO[best_way[i]].name); strncat(s, t, sizeof s - strlen(s) - 1); }
        strncat(s, ".", sizeof s - strlen(s) - 1);
    }
    para(strlen(s) > 150 ? f13 : f15, s, 208, 374, 376, strlen(s) > 150 ? 17 : 21, WHITE, 0);
    pill(604, 370, 172, 42, "Altro viaggio", K_AGAIN, 0, SUN, DARK);
    pill(604, 422, 172, 42, "Altri giochi", K_MENU, 0, 0xffffff, DARK);
}
static void end_spy(void)
{
    char s[120], t[20];
    int n = stars_now(), k = 0;
    for (int i = 0; i < total; i++) k += lit[order[i]] == 1;
    rbox(150, 86, 500, 370, 26, PLUM);
    text(f28, praise(n), W / 2, 106, WHITE, 1, 0);
    for (int i = 0; i < 3; i++) put(star[i < n], scr, W / 2 - 124 + i * 88, 160);
    snprintf(s, sizeof s, k == 1 ? "%d Paese trovato su %d" : "%d Paesi trovati su %d", k, total);
    text(f20, s, W / 2, 252, WHITE, 1, 480);
    thousands(t, sizeof t, (unsigned)score); snprintf(s, sizeof s, "%s punti", t); text(f20, s, W / 2, 282, GOLD, 1, 0);
    text(f16, n == 3 ? "Sei un vero detective!" : "Meno indizi e meno errori: più punti!", W / 2, 316, LILAC, 1, 0);
    pill(190, 360, 200, 48, "Gioca ancora", K_AGAIN, 0, SUN, DARK);
    pill(410, 360, 200, 48, "Altri giochi", K_MENU, 0, 0xffffff, DARK);
}

static void draw(void)
{
    if (!(scr = SDL_GetWindowSurface(win))) return;
    Uint32 t = SDL_GetTicks();
    char s[120];
    nitems = 0;
    vx = mode == SPY ? 332 : 12; px = mode == SPY ? 12 : 480;
    SDL_FillRect(scr, NULL, rgb(scr, NIGHT));
    put(back[mode != WORLD][is_hover()], scr, 12, 2); add(K_BACK, 0, (SDL_Rect){20, 10, 118, 44});
    if (mode <= MENU) {
        int on = mode == MENU || (mode == WORLD && tab);
        rbox(150, 10, 216, 44, 22, PLUM);
        for (int i = 0; i < 2; i++) {
            int x = 153 + i * 105;
            if (on == i || is_hover()) rbox(x, 13, 105, 38, 19, on == i ? SUN : MAUVE);
            text(f18, i ? "Gioca" : "Esplora", x + 52, 21, on == i ? DARK : WHITE, 1, 0);
            add(K_TAB, i, (SDL_Rect){x, 13, 105, 38});
        }
        text(f20, mode == WORLD ? "Mondo" : CNAME[cont], 384, 20, WHITE, 0, 380);
    } else {
        if (game == G_TRIP) { snprintf(s, sizeof s, "%s » %s", CO[path[0]].name, CO[target].name); text(f20, s, 156, 20, WHITE, 0, 470); }
        else { snprintf(s, sizeof s, "%s: %s", world_game ? "Giro del mondo" : GNAME[game], world_game ? LEVEL[level] : CNAME[cont]); text(f20, s, 156, 20, WHITE, 0, 470); }
        if (!world_game) text(f16, LEVEL[level], 780, 22, LILAC, 2, 0);
    }
    if (mode == WORLD || (mode == LIGHT && picking)) draw_world();
    else if (mode == MENU) draw_menu();
    else if (mode == TRIP) draw_trip();
    else if (mode == END && game == G_TRIP) { draw_trip(); end_trip(); }
    else if (mode == END && game == G_SPY) end_spy();
    else {
        draw_map();
        if (mode == EXPLORE) panel_explore(); else if (mode == LIGHT) panel_light(); else if (mode == SPY) panel_spy(); else panel_end();
    }
    draw_toast(mode == WORLD || mode == TRIP || picking ? W / 2 : vx + VW / 2, mode == TRIP || mode == WORLD || picking ? 300 : 418);
    SDL_UpdateWindowSurface(win);
    if (getenv("EEE_TIMES")) { printf("page %d drawn in %u ms\n", mode, SDL_GetTicks() - t); fflush(stdout); }
}
/* only the map, when the pointer moves over it */
static void draw_view(void)
{
    if (mode == WORLD || mode == TRIP || picking) { draw(); return; }
    if (!(scr = SDL_GetWindowSurface(win))) return;
    Uint32 t = SDL_GetTicks();
    SDL_Rect r = {vx, VY, VW, VH};
    SDL_SetClipRect(scr, &r);
    draw_map();
    draw_toast(vx + VW / 2, 418);
    SDL_SetClipRect(scr, NULL);
    SDL_UpdateWindowSurfaceRects(win, &r, 1);
    if (getenv("EEE_TIMES")) { printf("map drawn in %u ms\n", SDL_GetTicks() - t); fflush(stdout); }
}

/* ---------------------------------------------------------------- playing */
static void shuffle(int *a, int n) { for (int i = n - 1; i > 0; i--) { int j = rand() % (i + 1), t = a[i]; a[i] = a[j]; a[j] = t; } }
static void ask(void)
{
    answer = order[turn];
    tries = wrong = solved = nguess = clue = 0; worth = 1000;
    over = over_cont = lens = 0;
    picking = world_game;
    if (!picking) load_cont(cont);
    asked_at = SDL_GetTicks();
    if (getenv("EEE_TIMES")) {
        const Country *a = &CO[answer];
        printf("ask %s %d cont %d at %d %d dot %.1f\n", a->code, answer, a->cont, (game == G_SPY ? 332 : 12) + a->at[0].x, VY + a->at[0].y, a->at[0].r); fflush(stdout);
    }
}
static void start_trip(void)
{
    static int pa[NC * 60], pb[NC * 60];
    static const int LO[3] = {3, 4, 6}, HI[3] = {3, 5, 99};
    int n = 0, lo = LO[level], hi = HI[level], d[NC + 1];
    for (; !n && lo > 0; lo--, hi = SDL_max(lo, hi - 1)) for (int a = first[cont]; a < first[cont] + count[cont]; a++) {
        steps_from(a, d);
        for (int b = first[cont]; b < first[cont] + count[cont]; b++)
            if (d[b] >= lo && d[b] <= hi && (level || (CO[a].rank < 28 && CO[b].rank < 28)) && n < (int)SDL_arraysize(pa)) { pa[n] = a; pb[n++] = b; }
    }
    int k = rand() % n, a = pa[k];
    target = pb[k];
    steps_from(target, d);
    shortest = d[a];
    for (int i = 0, x = a; i <= shortest; i++) {         /* one of the shortest ways, to show at the end */
        best_way[i] = x;
        int nb[40], m = nexts(x, nb, NULL);
        for (int q = 0; q < m; q++) if (d[nb[q]] == d[x] - 1) { x = nb[q]; break; }
    }
    npath = 0; over = 0;
    mode = TRIP;
    arrive(a);
}
static void start_game(int g)
{
    static const int MANY[2][3] = {{10, 20, 999}, {5, 8, 10}}, POOL[3] = {15, 30, 999};
    game = g; turn = errors = streak = score = gain = last_found = seconds = newbest = solved = 0;
    toast_end = 0; sel = over = lens = 0; picking = 0;
    memset(lit, 0, sizeof lit);
    if (!cont) world_game = 1;
    if (world_game) cont = 0; else load_cont(cont);
    if (g == G_TRIP) { start_trip(); return; }
    int n = 0;
    for (int i = 1; i <= NC; i++) if (world_game ? CO[i].rank < (level == 0 ? 6 : level == 1 ? 14 : 999) : CO[i].cont == cont && CO[i].rank < POOL[level]) order[n++] = i;
    shuffle(order, n);
    total = world_game ? 10 + 10 * level : SDL_min(n, MANY[g == G_SPY][level]);
    if (g == G_LIGHT && !world_game && !level) total = SDL_min(total, count[cont] * 2 / 3);
    mode = g == G_LIGHT ? LIGHT : SPY;
    ask();
    started = asked_at;
}
static void finish(void)
{
    int c = world_game ? 0 : cont, n = stars_now();
    if (game == G_LIGHT && (Uint32)score > keep.best[c][level]) { newbest = 1; keep.best[c][level] = (Uint32)score; }
    if (n > keep.stars[c][game][level]) keep.stars[c][game][level] = (Uint8)n;
    store_keep();
    picking = lens = over = 0;
    mode = END;
}
static int two_places(int i)                    /* countries on two continents */
{
    static const char *T = "RUS TUR CYP KAZ AZE GEO ARM EGY IDN";
    return strstr(T, CO[i].code) != NULL;
}
static void pick_cont(int c)
{
    if (c == CO[answer].cont) { cont = c; load_cont(c); picking = 0; tries = 0; over = 0; return; }
    if (two_places(answer) && (c == 1 || c == 3)) { char s[90]; snprintf(s, sizeof s, "Quasi! Qui lo trovi in: %s", CNAME[CO[answer].cont]); say(s); return; }
    if (!tries) errors++;
    tries++; streak = 0;
    if (tries > 2) { char s[90]; snprintf(s, sizeof s, "È in: %s", CNAME[CO[answer].cont]); say(s); }
}
/* 100 points and up to 100 more for being quick, times the series; few points after a mistake */
static void try_light(int r)
{
    if (lit[r]) return;
    if (r != answer) { if (tries > 1) return; wrong = r; tries++; errors++; streak = 0; last_found = 0; return; }
    int took = (int)(SDL_GetTicks() - asked_at) / 100 - (world_game ? 30 : 0);  /* tenths of a second */
    if (!tries) { streak++; gain = (100 + SDL_clamp(120 - took, 0, 100)) * SDL_min(streak, 5); }
    else gain = tries == 1 ? 20 : 0;
    score += gain;
    lit[r] = tries ? 2 : 1;
    last_found = r;
    keep.seen[r] = 1;
    seconds = (int)(SDL_GetTicks() - started) / 1000;
    if (++turn == total) finish(); else ask();
}
static void try_guess(int r)
{
    if (solved) return;
    for (int k = 0; k < nguess; k++) if (guess[k] == r) return;
    if (r == answer) { solved = 1; worth = SDL_max(100, worth); score += worth; lit[r] = 1; keep.seen[r] = 1; lens = 0; over = 0; return; }
    guess[nguess++] = r;
    worth = SDL_max(100, worth - 100);
    if (nguess == 6) { solved = 2; worth = 0; lens = over = 0; }
}
static void go_to(int i)
{
    if (i == path[npath - 1]) return;
    int ok = 0;
    for (int k = 0; k < nchoice; k++) ok |= choice[k] == i;
    if (!ok) { char s[90]; snprintf(s, sizeof s, "Troppo lontano: scegli un Paese verde"); say(s); return; }
    over = 0;
    arrive(i);
    if (i == target || npath == (int)SDL_arraysize(path)) { nchoice = 0; look_at((CO[path[0]].at[1].cx + CO[i].at[1].cx) / 2, (CO[path[0]].at[1].cy + CO[i].at[1].cy) / 2); finish(); }
}

/* ---------------------------------------------------------------- pointer and keys */
static int at(int x, int y)
{
    for (int i = nitems - 1; i >= 0; i--) if (SDL_PointInRect(&(SDL_Point){x, y}, &items[i].r)) return i;
    return -1;
}
static int trip_under(int x, int y) { return x >= 12 && x < 12 + TW && y >= VY && y < VY + TH ? country_at(cont, 1, x - 12 + wx, y - VY + wy) : 0; }
static void choose(int i)
{
    sel = i;
    if (i && !keep.seen[i]) {
        keep.seen[i] = 1; store_keep();
        if (seen_count(cont) == count[cont]) say("Hai acceso tutto il continente!");
    }
}
static int step_sel(int by)                     /* the next country by name order in the data */
{
    int n = count[cont];
    return first[cont] + (sel - first[cont] + by + n) % n;
}
static void go_back(void)
{
    lens = over = over_cont = 0; toast_end = 0;
    if (mode > MENU) { if (world_game) cont = 0; world_game = picking = solved = 0; if (game != G_LIGHT || turn) store_keep(); mode = MENU; tab = 1; }
    else { mode = WORLD; sel = 0; }
}
/* returns 0 to leave the app */
static int press(int kind, int arg)
{
    switch (kind) {
    case K_BACK: if (mode == WORLD) return 0; tab = mode == MENU || mode > MENU; go_back(); break;
    case K_TAB:
        toast_end = 0; lens = over = 0; tab = arg;
        if (mode == EXPLORE && arg) { mode = MENU; sel = 0; }
        else if (mode == MENU && !arg) { mode = cont ? EXPLORE : WORLD; }
        break;
    case K_CONT:
        if (picking) { pick_cont(arg); break; }
        cont = arg; load_cont(cont); over_cont = 0; sel = over = lens = 0;
        mode = tab ? MENU : EXPLORE;
        break;
    case K_WORLDGAME: cont = 0; mode = MENU; tab = 1; break;
    case K_LEVEL: level = arg; break;
    case K_GAME: start_game(arg); break;
    case K_PREV: lens = 0; choose(step_sel(-1)); break;
    case K_NEXT: lens = 0; choose(step_sel(1)); break;
    case K_CARD: go_to(arg); break;
    case K_MORE: page_no = (page_no + 1) % ((nchoice + 2) / 3); break;
    case K_MINI: look_at((ptr_x - 660) * 10, (ptr_y - 367) * 10); break;
    case K_CLUE: if (!(clue >> arg & 1)) { clue |= 1 << arg; worth = SDL_max(100, worth - PRICE[arg]); } break;
    case K_GO: if (solved) { if (++turn == total) finish(); else ask(); } break;
    case K_AGAIN: start_game(game); break;
    case K_MENU: go_back(); break;
    }
    return 1;
}
static void click_map(int x, int y)
{
    int c, r;
    if (mode == WORLD || picking) { if ((c = cont_at(x, y))) press(K_CONT, c); return; }
    if (mode == TRIP) { if ((r = trip_under(x, y))) go_to(r); return; }
    if (!in_map(x, y) || !(r = country_under(x, y))) return;
    if (mode == EXPLORE) choose(r); else if (mode == LIGHT) try_light(r); else if (mode == SPY) try_guess(r);
}
static int key(SDL_KeyboardEvent *k)
{
    SDL_Keycode s = k->keysym.sym;
    if (kit_key(k)) return 1;
    if (k->repeat) return 1;
    if (s == SDLK_ESCAPE) { if (mode == EXPLORE && sel) { sel = 0; lens = 0; return 1; } return press(K_BACK, 0); }
    if (s == SDLK_RETURN || s == SDLK_KP_ENTER || s == SDLK_SPACE) {
        if (mode == SPY && solved) press(K_GO, 0);
        else if (mode == END) press(K_AGAIN, 0);
    }
    if (mode == EXPLORE && sel && s == SDLK_LEFT) press(K_PREV, 0);
    if (mode == EXPLORE && sel && s == SDLK_RIGHT) press(K_NEXT, 0);
    return 1;
}
/* what is under the pointer; returns 1 when the picture changes */
static int follow(int x, int y)
{
    int o = over, c = over_cont, l = lens;
    over = over_cont = 0;
    if (mode == WORLD || picking) over_cont = hover >= 0 && items[hover].kind == K_CONT ? items[hover].arg : hover < 0 ? cont_at(x, y) : 0;
    else if (mode == TRIP) { int r = trip_under(x, y); for (int k = 0; k < nchoice; k++) if (choice[k] == r) over = r; }
    else if (has_lens()) { if (lens && !in_lens(x, y)) lens = 0; over = country_under(x, y); }
    return o != over || c != over_cont || l != lens;
}
static int waiting(void) { return has_lens() && !lens && moved_at && in_map(ptr_x, ptr_y); }

/* EEE_CHECK=1: does every text fit? */
static void check(void)
{
    for (int i = 1; i <= NC; i++) {
        int w, y;
        SDL_Surface *keep_scr = scr;
        y = para(f16, CO[i].fact, 0, 0, PW - 48, 19, WHITE, 0) / 19;
        if (y > 4) printf("%s: fact on %d lines\n", CO[i].code, y);
        TTF_SizeUTF8(f16, CO[i].name, &w, NULL); if (w > PW - 114) printf("%s: name %d wide\n", CO[i].code, w);
        char s[90]; snprintf(s, sizeof s, "Capitale: %s", CO[i].capital);
        TTF_SizeUTF8(f13, s, &w, NULL); if (w > PW - 108) printf("%s: capital %d wide\n", CO[i].code, w);
        TTF_SizeUTF8(f13, CO[i].name, &w, NULL); if (w > 92) printf("%s: card %d wide\n", CO[i].code, w);
        int nb[40], d[NC + 1], n = nexts(i, nb, NULL); steps_from(i, d);
        for (int k = 0; k < n; k++) if (CO[nb[k]].col == CO[i].col && k < n) { int land = 0; for (int q = 0; NEXT[i][q]; q++) land |= NEXT[i][q] == nb[k]; if (land) printf("same colour %s %s\n", CO[i].code, CO[nb[k]].code); }
        for (int k = first[CO[i].cont]; k < first[CO[i].cont] + count[CO[i].cont]; k++) if (d[k] < 0) { printf("no way %s %s\n", CO[i].code, CO[k].code); break; }
        load_cont(CO[i].cont);
        if (country_at(CO[i].cont, 0, CO[i].at[0].x, CO[i].at[0].y) != i) printf("%s: small map gives %s\n", CO[i].code, CO[country_at(CO[i].cont, 0, CO[i].at[0].x, CO[i].at[0].y)].code);
        if (country_at(CO[i].cont, 1, CO[i].at[1].x, CO[i].at[1].y) != i) printf("%s: big map wrong\n", CO[i].code);
        scr = keep_scr;
    }
    printf("checked\n");
}

int main(void)
{
    kit_start("Mondo");
    srand((unsigned)time(NULL) ^ (unsigned)getpid());
    const char *seed = getenv("EEE_SEED");
    if (seed) srand((unsigned)atoi(seed));
    f13 = font("Rubik-Medium", 13);
    for (int i = NC; i >= 1; i--) { count[CO[i].cont]++; first[CO[i].cont] = i; }
    view = SDL_CreateRGBSurfaceWithFormat(0, VW, VH, 32, SDL_PIXELFORMAT_XRGB8888);
    wide = SDL_CreateRGBSurfaceWithFormat(0, TW, WH, 32, SDL_PIXELFORMAT_XRGB8888);
    world = pic("mondo_0"); flags = pic("mondo_bandiere"); shapes = pic("mondo_forme");
    back[0][0] = pic("b_esci"); back[0][1] = pic("b_esci_f"); back[1][0] = pic("b_indietro"); back[1][1] = pic("b_indietro_f");
    arrow[0][0] = pic("b_prima"); arrow[0][1] = pic("b_prima_f"); arrow[1][0] = pic("b_dopo"); arrow[1][1] = pic("b_dopo_f");
    star[0] = pic("mondo_stella0"); star[1] = pic("mondo_stella1");
    for (int i = 0; i < 2; i++) star_s[i] = smaller(star[i], 26, 26);
    for (int i = 0; i < NGAME; i++) { char s[20]; snprintf(s, sizeof s, "mondo_g%d", i); icon[i] = pic(s); }
    load_keep();
    if (getenv("EEE_CHECK")) { check(); return 0; }
    printf("mondo ready after %u ms\n", SDL_GetTicks()); fflush(stdout);
    draw();
    for (;;) {
        SDL_Event ev;
        int again = 0, some = 0, moved = 0;
        if (SDL_WaitEventTimeout(&ev, waiting() ? 60 : mode == LIGHT ? 200 : 400)) do switch (ev.type) {
            case SDL_QUIT: return 0;
            case SDL_WINDOWEVENT: again = 1; break;
            case SDL_KEYDOWN: if (!key(&ev.key)) return 0; again = 1; break;
            case SDL_MOUSEMOTION: moved = 1; ptr_x = ev.motion.x; ptr_y = ev.motion.y; moved_at = SDL_GetTicks(); break;
            case SDL_MOUSEBUTTONDOWN: {
                if (ev.button.button != SDL_BUTTON_LEFT) break;
                int x = ptr_x = ev.button.x, y = ptr_y = ev.button.y, i = at(x, y), old = mode;
                moved = 0;
                if (i >= 0) { if (!press(items[i].kind, items[i].arg)) return 0; }
                else if (mode != MENU && mode != END) click_map(x, y);
                if (mode != old) moved_at = 0;
                draw();                         /* the buttons may have changed place */
                hover = at(x, y);
                follow(x, y);
                again = 1;
                break; }
        } while (SDL_PollEvent(&ev));
        if (moved) {
            int h = at(ptr_x, ptr_y);
            if (h != hover) { hover = h; again = 1; }
            if (follow(ptr_x, ptr_y)) some = 1;
        }
        if (waiting() && SDL_GetTicks() - moved_at > 300) {
            moved_at = 0;
            if (small_near(ptr_x - vx, ptr_y - VY)) { lens = 1; lens_x = ptr_x - vx; lens_y = ptr_y - VY; follow(ptr_x, ptr_y); some = 1; }
        }
        if (toast_end && SDL_TICKS_PASSED(SDL_GetTicks(), toast_end)) { toast_end = 0; again = 1; }
        if (mode == LIGHT && (int)(SDL_GetTicks() - started) / 1000 != seconds) {
            seconds = (int)(SDL_GetTicks() - started) / 1000;
            if (!again && (scr = SDL_GetWindowSurface(win))) { draw_clock(); SDL_UpdateWindowSurfaceRects(win, picking ? &(SDL_Rect){590, 409, 90, 28} : &CLOCK, 1); }
        }
        if (again) draw(); else if (some) draw_view();
    }
}
