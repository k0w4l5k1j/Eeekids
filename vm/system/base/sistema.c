/* Sistema solare: fly a rocket among the planets, look at 22 places from the cabin to discover facts, and play three games against the clock.
   While flying, only the small parts of the window that move are drawn again, so a slow computer is enough. */
#include "kit.h"
#include "suoni.h"
#include "premi.h"
#include "art/sistema_dati.h"

#define TOP 62                                  /* the header is above, the sky below */
#define CX 400                                  /* the Sun */
#define CY 272
#define ROUND 10
#define MAXR 64
#define SHIP_SPEED 290
#define SAVEFILE ".sistema"

enum { FLY, CABIN, MENU, MISSION, QUIZ, ORDER, END };
enum { MISSIONE, QUIZZONE, ORDINE, NGAME };
enum { K_HOME, K_TAB, K_GAME, K_POINT, K_NEAR, K_CLOSER, K_FARTHER, K_LEAVE, K_ANSWER, K_CARD, K_GO, K_AGAIN, K_MENU };
enum { GOOD = 0x4cc06a, BAD = 0xff7a8c, DEEP = 0x461a66 };
typedef struct { SDL_Rect r; int kind, arg; } Item;
typedef struct { double x, y, vx, vy, hit; } Comet;

static const char *GNAME[NGAME] = {"Missione", "Quiz", "Tutti in ordine"};
static const char *GHELP[NGAME] = {"Leggi l’indizio e vola lì", "Dieci domande sullo spazio", "Metti in fila i pianeti"};
static const SDL_Color YELLOW = {255, 212, 92, 255};
/* the orbits as drawn in sistema_mappa.png; the years are the true ones, so near planets run and far ones creep */
static const short ORBX[NMAP] = {0, 60, 98, 138, 178, 232, 290, 338, 380, 204}, ORBY[NMAP] = {0, 33, 54, 76, 96, 122, 148, 170, 188, 109};
static const short FIXED[NMAP][2] = {{CX, CY}, [10] = {748, 104}, [11] = {770, 392}, [12] = {48, 106}};      /* too far away to see them move */
static const short RAD[NMAP] = {22, 8, 12, 13, 10, 27, 19, 16, 16, 8, 14, 8, 26};
static const double DAYS[NMAP] = {0, 88, 224.7, 365.2, 687, 4331, 10747, 30589, 59800, 1682};
#define DAYS_A_SECOND 4.5

static SDL_Surface *mappa, *sky, *bg, *small[NMAP], *tiny[NBODY], *face[9], *ships, *comet_pic[4], *dot, *home[2], *back[2], *icon[NGAME], *star[2], *star_s[2], *star_t[2];
static TTF_Font *f13;
static int mode, hover = -1, nitems, here = 3;      /* here: the planet we are on */
static Item items[32];
/* flight */
static double ang[NMAP], bx[NMAP], by[NMAP];
static double sx = 400, sy = 430, vx, vy, heading, now, stun_until, puff_at;
static int aim_body = -1, aiming, near = -1, over = -1, flying;
static double aim_x, aim_y;
static Comet comet[3];
static int ncomet;
static struct { double x, y, t; } puff[12];
static int npuff;
static SDL_Surface *banner, *name_pic;
static int name_of = -1;
static double banner_until;
static SDL_Rect dirty[2][MAXR];                 /* what was drawn in the last picture, and in this one */
static int nd[2];
static int point;                               /* the open fact, -1 = none */
/* games */
static int game, turn, errors, streak, score, gain, tries, solved, answer, newbest, right, clue;
static int asked[ROUND], option[4], gone[4], card[8], done, bad_card, sort_round;
static Uint32 msec, asked_ms;
/* kept between uses */
static struct { char mark[8]; Uint8 seen[NBODY], stars[NGAME]; Uint32 points[NGAME]; } keep = {.mark = "SISTEM2"};
static int trace, times;
static Uint32 f_n, f_sum, f_max, c_n, c_sum, c_max;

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
/* a yellow or pink label with words */
static SDL_Surface *label_pic(TTF_Font *f, const char *s, Uint32 c)
{
    SDL_Surface *t = TTF_RenderUTF8_Blended(f, s, DARK), *d;
    if (!t) return NULL;
    int h = t->h + 10;
    double r = h / 2.0;
    d = SDL_CreateRGBSurfaceWithFormat(0, t->w + h, h, 32, SDL_PIXELFORMAT_ARGB8888);
    if (d) {
        for (int y = 0; y < d->h; y++) for (int x = 0; x < d->w; x++) {
            double cx = SDL_max(r - .5, SDL_min(d->w - r - .5, x)), a = r - hypot(x - cx, y - r + .5);
            row(d, y)[x] = (Uint32)(255 * SDL_max(0, SDL_min(1, a))) << 24 | c;
        }
        put(t, d, h / 2, 5);
    }
    SDL_FreeSurface(t);
    return d;
}

/* ---------------------------------------------------------------- saving */
static void load_keep(void)
{
    char p[700];
    const char *h = getenv("HOME");
    snprintf(p, sizeof p, "%s/" SAVEFILE, h ? h : "/tmp");
    FILE *f = fopen(p, "rb");
    if (!f) return;
    typeof(keep) k;
    if (fread(&k, sizeof k, 1, f) == 1 && !memcmp(k.mark, keep.mark, 8)) {
        for (int i = 0; i < NBODY; i++) k.seen[i] &= (Uint8)((1 << BODY[i].nfact) - 1);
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
static int seen_of(int b) { int n = 0; for (int k = 0; k < BODY[b].nfact; k++) n += keep.seen[b] >> k & 1; return n; }
static int seen_count(void) { int n = 0; for (int i = 0; i < NBODY; i++) n += seen_of(i); return n; }
static int fact_count(void) { int n = 0; for (int i = 0; i < NBODY; i++) n += BODY[i].nfact; return n; }

/* ---------------------------------------------------------------- still parts */
static void mark(int which, SDL_Rect r)
{
    int x0 = SDL_max(0, r.x), y0 = SDL_max(0, r.y), x1 = SDL_min(W, r.x + r.w), y1 = SDL_min(H, r.y + r.h);
    if (x1 <= x0 || y1 <= y0) return;
    if (nd[which] >= MAXR) { nd[which] = 1; dirty[which][0] = (SDL_Rect){0, 0, W, H}; return; }
    dirty[which][nd[which]++] = (SDL_Rect){x0, y0, x1 - x0, y1 - y0};
}
static void home_button(void)                     /* the cabin and the games go back, the first screens end the program */
{
    int inside = mode != FLY && mode != MENU;
    put((inside ? back : home)[is_hover()], scr, 12, 2);
    add(!inside ? K_HOME : mode == CABIN ? K_LEAVE : K_MENU, 0, (SDL_Rect){20, 10, 118, 44});
}
static void tabs(void)
{
    rbox(200, 10, 216, 44, 22, PLUM);
    for (int i = 0; i < 2; i++) {
        int on = (mode != FLY && mode != CABIN) == i, x = 203 + i * 105;
        if (on || is_hover()) rbox(x, 13, 105, 38, 19, on ? SUN : MAUVE);
        text(f18, i ? "Gioca" : "Esplora", x + 52, 21, on ? DARK : WHITE, 1, 0);
        add(K_TAB, i, (SDL_Rect){x, 13, 105, 38});
    }
}
static void series(int x, int y)
{
    char s[8];
    for (int i = 0; i < 5; i++) put(star_t[i < streak], scr, x + i * 22, y);
    snprintf(s, sizeof s, "x%d", SDL_clamp(streak + 1, 1, 5));
    text(f18, s, x + 118, y - 1, streak ? YELLOW : LILAC, 0, 0);
}
static void still_header(void)
{
    char s[160];
    SDL_Rect r = {0, 0, W, TOP};
    SDL_BlitSurface(mappa, &r, scr, &(SDL_Rect){0, 0, 0, 0});
    nitems = 0;
    home_button();
    if (mode == FLY) { tabs(); text(f20, "Sistema solare", 434, 20, WHITE, 0, 0); }
    else {
        rbox(200, 8, 580, 48, 24, tries ? BAD : SUN);
        snprintf(s, sizeof s, "%d di %d", turn + 1, ROUND);
        text(f16, s, 218, 22, DARK, 0, 0);
        if (tries > 1) snprintf(s, sizeof s, "%s: vola nel cerchio giallo", BODY[answer].name);
        else snprintf(s, sizeof s, "%s", CLUE[answer][clue]);
        int w; TTF_SizeUTF8(f20, s, &w, NULL);
        text(w <= 480 ? f20 : f16, s, 528, w <= 480 ? 20 : 22, DARK, 1, 490);
    }
    mark(0, r);
}
static void still_bottom(void)
{
    char s[80], t[20];
    SDL_Rect r = {0, 424, 220, 44}, q = {560, 424, 240, 44};
    SDL_BlitSurface(mappa, &r, scr, &(SDL_Rect){r.x, r.y, 0, 0});
    SDL_BlitSurface(mappa, &q, scr, &(SDL_Rect){q.x, q.y, 0, 0});
    if (mode == FLY) {
        rbox(20, 424, 180, 44, 22, PLUM);
        text(f13, "Frecce e spazio,", 110, 429, LILAC, 1, 0); text(f13, "oppure il mouse", 110, 446, LILAC, 1, 0);
        rbox(580, 424, 200, 44, 22, PLUM);
        snprintf(s, sizeof s, "Scoperte: %d di %d", seen_count(), fact_count());
        text(f16, s, 680, 436, WHITE, 1, 0);
    } else {
        rbox(20, 424, 190, 44, 22, PLUM);
        series(38, 437);
        rbox(570, 424, 210, 44, 22, PLUM);
        clock_text(t, sizeof t);
        text(f18, t, 588, 435, LILAC, 0, 0);
        thousands(t, sizeof t, (unsigned)score); snprintf(s, sizeof s, "%s punti", t);
        text(f18, s, 764, 435, WHITE, 2, 0);
    }
    mark(0, r); mark(0, q);
}
static void on_bg(void (*f)(void)) { SDL_Surface *k = scr; scr = bg; f(); scr = k; }
static void still_all(void) { put(mappa, scr, 0, 0); still_header(); still_bottom(); nd[0] = 0; mark(0, (SDL_Rect){0, 0, W, H}); }

/* ---------------------------------------------------------------- moving parts */
static void sprite(SDL_Surface *s, double cx, double cy)
{
    if (!s) return;
    int x = (int)lround(cx) - s->w / 2, y = (int)lround(cy) - s->h / 2;
    put(s, scr, x, y);
    int y0 = SDL_max(TOP, y);
    mark(1, (SDL_Rect){x, y0, s->w, y + s->h - y0});
}
static void ring(double cx, double cy, double r, Uint32 c)
{
    for (int y = SDL_max(TOP, (int)(cy - r - 3)); y <= SDL_min(H - 1, (int)(cy + r + 3)); y++) {
        Uint32 *o = row(scr, y);
        double dy = y - cy, out = (r + 3) * (r + 3) - dy * dy, in = (r - 3) * (r - 3) - dy * dy;
        if (out <= 0) continue;
        double a = sqrt(out), b = in > 0 ? sqrt(in) : 0;
        for (int side = -1; side < 2; side += 2)
            for (int x = (int)(cx + side * (side < 0 ? a : b)); x <= (int)(cx + side * (side < 0 ? b : a)); x++) if (x >= 0 && x < W) {
                double k = 2.5 - fabs(hypot(x - cx, dy) - r);
                if (k > 0) o[x] = mix(o[x], c, k >= 1 ? 255 : (unsigned)(k * 255));
            }
    }
    mark(1, (SDL_Rect){(int)(cx - r - 4), SDL_max(TOP, (int)(cy - r - 4)), (int)(2 * r + 9), (int)(2 * r + 9)});
}
static int reach(int b) { return RAD[b] + (b == 0 || b == 6 ? 14 : b == 12 ? 8 : 6); }
/* one picture of the flight: put back what was under the moving things, draw them again, show those parts */
static void frame(void)
{
    Uint32 t = SDL_GetTicks();
    if (!(scr = SDL_GetWindowSurface(win))) return;
    nd[1] = 0;
    for (int i = 0; i < nd[0]; i++) { SDL_Rect r = dirty[0][i], d = r; SDL_BlitSurface(bg, &r, scr, &d); }
    SDL_SetClipRect(scr, &(SDL_Rect){0, TOP, W, H - TOP});
    int show = aim_body >= 0 ? aim_body : near >= 0 ? near : over;
    if (mode == MISSION && tries > 1) ring(bx[answer], by[answer], reach(answer) + 4 + 3 * sin(now * 6), SUN);
    else if (show >= 0) ring(bx[show], by[show], reach(show), near == show || aim_body == show ? SUN : 0xffffff);
    for (int i = NMAP - 1; i >= 0; i--) sprite(small[i], bx[i], by[i]);
    if (mode == FLY) for (int i = 0; i < NMAP; i++) if (seen_of(i) == BODY[i].nfact) sprite(star_t[1], bx[i] + RAD[i] * .8 + 4, by[i] - RAD[i] * .8 - 4);
    if (mode == FLY && show >= 0) {
        if (name_of != show) { if (name_pic) SDL_FreeSurface(name_pic); name_pic = label_pic(f16, BODY[show].name, SUN); name_of = show; }
        double y = by[show] - reach(show) - 20;
        if (name_pic) sprite(name_pic, SDL_clamp(bx[show], name_pic->w / 2 + 4, W - name_pic->w / 2 - 4), y < TOP + 16 ? by[show] + reach(show) + 20 : y);
    }
    for (int i = 0; i < npuff; i++) sprite(dot, puff[i].x, puff[i].y);
    for (int i = 0; i < ncomet; i++) sprite(comet_pic[(comet[i].x > CX) | (comet[i].y > CY) << 1], comet[i].x, comet[i].y);      /* a tail points away from the Sun */
    int a = ((int)lround(heading / (M_PI / 12)) % 24 + 24) % 24, fl = flying ? 1 + ((int)(now * 10) & 1) : 0;
    if (now < stun_until) a = (int)(now * 40) % 24;
    SDL_Rect from = {a * 56, fl * 56, 56, 56}, to = {(int)lround(sx) - 28, (int)lround(sy) - 28, 0, 0};
    SDL_BlitSurface(ships, &from, scr, &to);
    mark(1, (SDL_Rect){(int)lround(sx) - 28, SDL_max(TOP, (int)lround(sy) - 28), 56, 56});
    if (banner && now < banner_until) {
        double y = sy < 150 ? sy + 48 : sy - 46;
        sprite(banner, SDL_clamp(sx, banner->w / 2 + 6, W - banner->w / 2 - 6), y);
    }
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
static void announce(const char *s, Uint32 c, double secs)
{
    if (banner) SDL_FreeSurface(banner);
    banner = label_pic(f20, s, c);
    banner_until = now + secs;
}

/* ---------------------------------------------------------------- pages */
/* ---------------------------------------------------------------- the cabin */
#define VX 14                                   /* the window */
#define VY 66
#define VW 500
#define VH 290
static const SDL_Rect VIEW = {VX, VY, VW, VH};
enum { TS = 512, NSHADE = 8 };
static SDL_Surface *view, *stars_view, *frame_pic, *flat, *flat_now;     /* flat: what is not a globe */
static Uint32 *turn_of;                         /* for each point of a disc of 512x512: where it is on the flat map */
static Uint8 *skin;                             /* the flat map, 1024x512 */
static Uint32 shades[NSHADE][256];
static int skin_of = -1, flat_of = -1, flat_size;
static double zoom, zoom_to, spin, drift;       /* zoom: radius of the globe */
static int leaving, dragging;
static const short TILT[NBODY] = {7, 0, 3, 23, 25, 3, -14, 98, 28, 4, 0, 12, 0, 7, 23, 0, 0, 0, 0, 0, 0, 0};
static const signed char SPIN[NBODY] = {5, 3, -2, 10, 10, 16, 15, 10, 11, 9, 0, 4, 0, 4, 9, 0, 6, 6, 6, 5, 6, 6};      /* degrees a second: the way round is the true one, the speed is not */
static const short START[NBODY] = {[2] = 0, [3] = 12, [4] = -110, [5] = -75, [9] = -118, [14] = 12, [16] = -100};      /* the side that is seen first */

static int is_flat(int b) { return b == 10 || b == 12 || b == 14 || b == 15; }
static double normal_zoom(int b) { return b == 6 ? 72 : b == 7 ? 68 : 116; }
static void make_globe(void)
{
    turn_of = malloc(TS * TS * sizeof *turn_of); skin = malloc(1024 * 512);
    if (!turn_of || !skin) { fprintf(stderr, "no memory\n"); exit(1); }
    for (int y = 0; y < TS; y++) {
        double v = (y + .5) * 2 / TS - 1, c = sqrt(1 - v * v);
        Uint32 lat = (Uint32)SDL_min(511, (asin(v) / M_PI + .5) * 512) << 10;
        for (int x = 0; x < TS; x++) {
            double u = ((x + .5) * 2 / TS - 1) / c;
            turn_of[y * TS + x] = lat | (Uint32)(asin(SDL_clamp(u, -1, 1)) / (2 * M_PI) * 1024 + 512);
        }
    }
}
static void load_skin(int b)
{
    char p[700];
    if (skin_of == b) return;
    snprintf(p, sizeof p, "%s/art/sistema_t%d.png", dir, b);
    SDL_Surface *t = IMG_Load(p);
    if (!t || !t->format->palette || t->w != 1024 || t->h != 512) { fprintf(stderr, "map %s: %s\n", p, SDL_GetError()); exit(1); }
    for (int y = 0; y < 512; y++) memcpy(skin + y * 1024, (Uint8 *)t->pixels + y * t->pitch, 1024);
    for (int k = 0; k < NSHADE; k++) for (int i = 0; i < 256; i++) {
        SDL_Color c = i < t->format->palette->ncolors ? t->format->palette->colors[i] : (SDL_Color){0, 0, 0, 255};
        shades[k][i] = mix((Uint32)c.r << 16 | c.g << 8 | c.b, NIGHT, b ? (unsigned)k * 105 / (NSHADE - 1) : 0);
    }
    SDL_FreeSurface(t);
    skin_of = b;
}
/* a turning globe, with the shadow at the lower right like in all our pictures */
static void globe(double cx, double cy, double R, double tilt, double lon)
{
    double ct = cos(tilt * M_PI / 180), st = sin(tilt * M_PI / 180), k = TS / 2 / R * 65536;
    int turn = ((int)floor(lon / 360 * 1024) % 1024 + 1024) % 1024;
    Sint32 du = (Sint32)(ct * k), dv = (Sint32)(-st * k);
    float s0 = (float)(1.11 * R * 1.11 * R), s1 = (float)((NSHADE - 1) / (1.15 * R * 1.15 * R - s0)), off = (float)(.42 * R);
    for (int y = SDL_max(0, (int)(cy - R)); y <= SDL_min(VH - 1, (int)(cy + R + 1)); y++) {
        double dy = y - cy, half = R * R - dy * dy;
        if (half <= 0) continue;
        half = sqrt(half);
        double left = cx - half, right = cx + half;
        int x0 = SDL_max(0, (int)ceil(left)), x1 = SDL_min(VW - 1, (int)floor(right));
        Uint32 *o = row(view, y);
        double dx = x0 - cx;
        Sint32 u = (Sint32)((dx * ct + dy * st) * k) + (TS / 2 << 16), v = (Sint32)((-dx * st + dy * ct) * k) + (TS / 2 << 16);
        float sx_ = (float)dx + off, sy2 = (float)(dy + off) * (float)(dy + off);
        int px = x0;
        for (; px <= x1; px++, u += du, v += dv, sx_ += 1) {
            int iu = u >> 16, iv = v >> 16;
            if ((unsigned)iu > TS - 1) iu = iu < 0 ? 0 : TS - 1;
            if ((unsigned)iv > TS - 1) iv = iv < 0 ? 0 : TS - 1;
            Uint32 t = turn_of[iv * TS + iu];
            float d = (sx_ * sx_ + sy2 - s0) * s1;
            int q = d <= 0 ? 0 : d >= NSHADE - 1 ? NSHADE - 1 : (int)d;
            Uint32 c = shades[q][skin[(t & ~1023u) | ((t + (Uint32)turn) & 1023)]];
            o[px] = c;
            if (px == x0 && x0 > 0) o[px - 1] = mix(o[px - 1], c, (unsigned)((x0 - left) * 255));       /* a soft edge */
            if (px == x1 && x1 < VW - 1) o[px + 1] = mix(o[px + 1], c, (unsigned)((right - x1) * 255));
        }
    }
}
/* rings with their true widths, for a globe of radius 1. The half behind the globe is hidden. */
static void rings(int b, double cx, double cy, double R, double tilt)
{
    static const struct { float from, to; Uint32 c; } SAT[] = {{1.24f, 1.52f, 0x8a7049}, {1.525f, 1.95f, 0xecd6ae}, {2.03f, 2.27f, 0xc99b5a}}, URA[] = {{1.97f, 2.02f, 0xd6f4f6}, {1.72f, 1.735f, 0x9ad4dc}};
    double ct = cos(tilt * M_PI / 180), st = sin(tilt * M_PI / 180), flatness = b == 6 ? .3 : .24, big = R * (b == 6 ? 2.27 : 2.02) + 2;
    double soft = R;                            /* pixels for one radius */
    for (int y = SDL_max(0, (int)(cy - big)); y <= SDL_min(VH - 1, (int)(cy + big)); y++) {
        Uint32 *o = row(view, y);
        double dy = y - cy;
        for (int x = SDL_max(0, (int)(cx - big)); x <= SDL_min(VW - 1, (int)(cx + big)); x++) {
            double dx = x - cx, u = (dx * ct + dy * st) / R, v = (-dx * st + dy * ct) / R;
            if (fabs(v) > 2.3 * flatness) continue;
            double q = u * u + v * v / (flatness * flatness);
            if (q < 1.44 || q > 5.3 || (v < 0 && dx * dx + dy * dy < R * R)) continue;
            q = sqrt(q);
            for (int i = 0; i < (b == 6 ? 3 : 2); i++) {
                double f = b == 6 ? SAT[i].from : URA[i].from, t = b == 6 ? SAT[i].to : URA[i].to, a = SDL_min(q - f, t - q) * soft + .5;
                if (a > 0) o[x] = mix(o[x], b == 6 ? SAT[i].c : URA[i].c, a >= 1 ? 255 : (unsigned)(a * 255));
            }
        }
    }
}
static void still_thing(int b, double cx, double cy, double R)
{
    int size = SDL_max(8, (int)(R * 2.2)) & ~1;
    if (flat_of != b) {
        char s[40];
        if (flat) SDL_FreeSurface(flat);
        snprintf(s, sizeof s, "sistema_v%d", b);
        flat = pic(s); flat_of = b; flat_size = 0;
    }
    if (flat_size != size) {
        if (flat_now) SDL_FreeSurface(flat_now);
        flat_now = size < flat->w / 2 ? smaller(flat, size, size) : SDL_CreateRGBSurfaceWithFormat(0, size, size, 32, SDL_PIXELFORMAT_ARGB8888);
        if (flat_now && size >= flat->w / 2) SDL_SoftStretchLinear(flat, NULL, flat_now, NULL);
        flat_size = size;
    }
    if (flat_now) put(flat_now, view, (int)lround(cx) - size / 2, (int)lround(cy) - size / 2);
}
static void window(void)
{
    double cx = VW / 2, cy = VH / 2 - 2, lon = START[here] - spin;
    SDL_BlitSurface(stars_view, NULL, view, NULL);
    if (here == 14) {                           /* the station has the Earth below */
        load_skin(3);
        globe(cx - 30, cy + 330 + (116 - zoom) * .2, 300, 23, lon);
    }
    if (is_flat(here)) still_thing(here, cx + 5 * sin(drift * .7), cy + 6 * sin(drift), zoom * (here == 12 ? 1.35 : 1));
    else {
        load_skin(here);
        globe(cx, cy, zoom, TILT[here], lon);
        if (here == 6 || here == 7) rings(here, cx, cy, zoom, TILT[here]);
    }
    SDL_BlitSurface(frame_pic, NULL, view, NULL);
}
static void show_window(void)
{
    Uint32 t = SDL_GetTicks();
    if (!(scr = SDL_GetWindowSurface(win))) return;
    window();
    SDL_BlitSurface(view, NULL, scr, &(SDL_Rect){VX, VY, 0, 0});
    draw_toast(VX + VW / 2, 296);
    SDL_UpdateWindowSurfaceRects(win, &VIEW, 1);
    t = SDL_GetTicks() - t;
    c_n++; c_sum += t; if (t > c_max) c_max = t;
}
static const char *short_name(int b) { return b == 10 ? "Halley" : b == 14 ? "Stazione" : BODY[b].name; }
static void draw_cabin(void)
{
    char s[60];
    const Body *b = &BODY[here];
    int n = seen_of(here), x, y, w;
    SDL_FillRect(scr, NULL, rgb(scr, NIGHT));
    home_button();
    text(f28, "Cabina", 204, 14, WHITE, 0, 0);
    snprintf(s, sizeof s, "Scoperte: %d di %d", seen_count(), fact_count());
    text(f18, s, 780, 21, WHITE, 2, 0);
    window();
    SDL_BlitSurface(view, NULL, scr, &(SDL_Rect){VX, VY, 0, 0});
    /* what we are looking at */
    rbox(524, 66, 262, 290, 18, PLUM);
    TTF_SizeUTF8(f28, b->name, &w, NULL);
    text(w <= 232 ? f28 : f20, b->name, 540, w <= 232 ? 70 : 76, YELLOW, 0, 0);
    text(f15, b->what, 540, 104, WHITE, 0, 236);
    for (int i = 0; i < NROW; i++) { text(f15, b->row[i][0], 540, 130 + i * 21, LILAC, 0, 0); text(f15, b->row[i][1], 772, 130 + i * 21, WHITE, 2, 0); }
    text(f13, "Vai a vedere", 540, 239, LILAC, 0, 0);
    for (int i = 0, k = 0; i < 4; i++) if (b->next[i] >= 0) {
        int q = b->next[i];
        x = 534 + k % 2 * 124; y = 258 + k / 2 * 47; k++;
        if (is_hover()) { rbox(x - 3, y - 3, 124, 47, 23, SUN); }
        rbox(x, y, 118, 41, 20, is_hover() ? MAUVE : NIGHT);
        put(tiny[q], scr, x + 21 - tiny[q]->w / 2, y + 20 - tiny[q]->h / 2);
        text(f13, short_name(q), x + 41, y + 12, WHITE, 0, 74);
        add(K_NEAR, q, (SDL_Rect){x, y, 118, 41});
    }
    /* the console: one button for each discovery */
    rbox(14, 364, 772, 108, 18, PLUM);
    for (int k = 0; k < b->nfact; k++) {
        int on = point == k, known = keep.seen[here] >> k & 1;
        x = 46 + k * 46; y = 389;
        if (is_hover()) disc(scr, x, y, 20.5, 0xffffff);
        disc(scr, x, y, 17.5, on ? 0xffffff : known ? SUN : NIGHT);
        snprintf(s, sizeof s, "%d", k + 1);
        text(f18, s, x, y - 11, on || known ? DARK : WHITE, 1, 0);
        add(K_POINT, k, (SDL_Rect){x - 21, y - 21, 42, 42});
    }
    x = 46 + b->nfact * 46;
    if (point >= 0) { text(f20, b->fact[point][0], x, 377, YELLOW, 0, 672 - x); para(f18, b->fact[point][1], 30, 414, 744, 25, WHITE, 0); }
    else {
        snprintf(s, sizeof s, n == b->nfact ? "Qui sai già tutto!" : "%d scoperte da fare", b->nfact - n);
        text(f20, s, x, 377, YELLOW, 0, 0);
        para(f18, "Premi i numeri per scoprire i segreti di questo posto. Trascina il mouse nel finestrino per girarlo, e usa + e − per avvicinarti.", 30, 414, 744, 25, LILAC, 0);
    }
    for (int i = 0; i < 2; i++) {
        x = 706 + i * 50; y = 389;
        if (is_hover()) disc(scr, x, y, 22.5, SUN);
        disc(scr, x, y, 19.5, 0xffffff);
        box(scr, (SDL_Rect){x - 8, y - 2, 17, 5}, NIGHT);
        if (i) box(scr, (SDL_Rect){x - 2, y - 8, 5, 17}, NIGHT);
        add(i ? K_CLOSER : K_FARTHER, 0, (SDL_Rect){x - 21, y - 21, 43, 43});
    }
}
static void look_at(int b) { here = b; point = -1; leaving = 0; zoom = 14; zoom_to = normal_zoom(b); spin = 0; drift = 0; dragging = 0; toast_end = 0; hover = -1; mode = CABIN; }
static void draw_menu(void)
{
    char s[160], p[20];
    int n = 0;
    put(sky, scr, 0, 0);
    home_button(); tabs();
    text(f20, "Giochi nello spazio", 780, 20, WHITE, 2, 0);
    for (int i = 0; i < NGAME; i++) {
        int x = 24 + i * 256, y = 90, c = x + 120;
        if (is_hover()) { rbox(x - 7, y - 7, 254, 254, 26, SUN); rbox(x - 3, y - 3, 246, 246, 22, NIGHT); }
        rbox(x, y, 240, 240, 20, is_hover() ? MAUVE : PLUM);
        put(icon[i], scr, c - 42, y + 18);
        text(f20, GNAME[i], c, y + 112, WHITE, 1, 228);
        text(f15, GHELP[i], c, y + 142, LILAC, 1, 230);
        for (int k = 0; k < 3; k++) put(star_s[k < keep.stars[i]], scr, c - 45 + k * 32, y + 172);
        if (keep.points[i]) { thousands(p, sizeof p, keep.points[i]); snprintf(s, sizeof s, "Record: %s punti", p); } else snprintf(s, sizeof s, "Nessun record");
        text(f15, s, c, y + 206, WHITE, 1, 0);
        add(K_GAME, i, (SDL_Rect){x, y, 240, 240});
        n += keep.stars[i];
    }
    rbox(24, 356, 752, 92, 20, DEEP);
    text(f18, "Più sei veloce e meno sbagli, più punti fai.", W / 2, 370, WHITE, 1, 0);
    snprintf(s, sizeof s, "Stelle vinte: %d di 9.  Scoperte dalla cabina: %d di %d.", n, seen_count(), fact_count());
    text(f16, s, W / 2, 404, LILAC, 1, 0);
}
static void score_line(void)                    /* series, time and points in the header of Quiz and Tutti in ordine */
{
    char s[60], t[20];
    rbox(330, 10, 450, 44, 22, PLUM);
    series(348, 23);
    clock_text(t, sizeof t);
    text(f18, t, 560, 21, LILAC, 1, 0);
    thousands(t, sizeof t, (unsigned)score); snprintf(s, sizeof s, "%s punti", t);
    text(f18, s, 762, 21, WHITE, 2, 0);
}
static const SDL_Rect HEAD = {330, 10, 450, 44};
static void draw_quiz(void)
{
    char s[80];
    const Question *q = &QUEST[asked[turn]];
    int w;
    put(sky, scr, 0, 0);
    home_button();
    snprintf(s, sizeof s, "Quiz: %d di %d", turn + 1, ROUND);
    text(f20, s, 204, 20, WHITE, 0, 0);
    score_line();
    rbox(40, 76, 720, 76, 20, PLUM);
    TTF_SizeUTF8(f28, q->q, &w, NULL);
    text(w <= 690 ? f28 : f20, q->q, W / 2, w <= 690 ? 97 : 102, WHITE, 1, 700);
    for (int i = 0; i < 4; i++) {
        int x = 40 + i % 2 * 368, y = 172 + i / 2 * 76, ok = option[i] == 0;
        if (solved || gone[i]) {
            Uint32 c = solved && ok ? GOOD : gone[i] ? BAD : DEEP;
            rbox(x, y, 352, 60, 30, c);
            text(f20, q->a[option[i]], x + 176, y + 18, c == DEEP ? LILAC : DARK, 1, 330);
            continue;
        }
        if (is_hover()) { rbox(x - 6, y - 6, 364, 72, 36, SUN); rbox(x - 3, y - 3, 358, 66, 33, NIGHT); }
        rbox(x, y, 352, 60, 30, 0xffffff);
        text(f20, q->a[option[i]], x + 176, y + 18, DARK, 1, 330);
        add(K_ANSWER, i, (SDL_Rect){x, y, 352, 60});
    }
    if (solved) {
        rbox(40, 326, 720, 68, 20, solved == 1 && !tries ? GOOD : SUN);
        if (solved == 2) snprintf(s, sizeof s, "Era quella verde.");
        else snprintf(s, sizeof s, "Giusto! +%d punti", gain);
        text(f18, s, W / 2, 334, DARK, 1, 0);
        text(f16, q->why, W / 2, 362, DARK, 1, 700);
        pill(290, 414, 220, 46, turn + 1 < ROUND ? "Avanti" : "Vedi le stelle", K_GO, 0, SUN, DARK);
    } else text(f16, tries ? "Non è quella. Prova ancora!" : "Clicca la risposta, oppure premi 1, 2, 3 o 4.", W / 2, 342, tries ? WHITE : LILAC, 1, 0);
}
static void draw_order(void)
{
    char s[80];
    put(sky, scr, 0, 0);
    home_button();
    snprintf(s, sizeof s, "Fila %d di 3", sort_round + 1);
    text(f20, s, 204, 20, WHITE, 0, 0);
    score_line();
    rbox(40, 68, 720, 40, 20, SUN);
    text(f20, SORT[sort_round].title, W / 2, 76, DARK, 1, 700);
    for (int i = 0; i < 8; i++) {
        int x = 20 + i * 96, b = SORT[sort_round].order[i];
        rbox(x, 118, 88, 100, 16, i < done ? PLUM : DEEP);
        if (i < done) { put(face[b], scr, x + 44 - face[b]->w / 2, 154 - face[b]->h / 2); text(f13, SORT[sort_round].value[b], x + 44, 193, WHITE, 1, 88); }
        else { snprintf(s, sizeof s, "%d", i + 1); text(f28, s, x + 44, 150, i == done ? YELLOW : LILAC, 1, 0); }
    }
    if (done == 8) {
        rbox(150, 256, 500, 112, 24, PLUM);
        text(f28, "Fila completa!", W / 2, 272, WHITE, 1, 0);
        text(f16, sort_round == 2 ? "Sono le temperature medie di ogni pianeta." : sort_round ? "Adesso conosci anche le grandezze." : "Così sono disposti davvero nello spazio.", W / 2, 322, LILAC, 1, 480);
        pill(290, 396, 220, 46, sort_round < 2 ? "Prossima fila" : "Vedi le stelle", K_GO, 0, SUN, DARK);
        return;
    }
    for (int i = 0; i < 8; i++) {
        int x = 40 + i % 4 * 184, y = 232 + i / 4 * 120, b = card[i];
        if (!b) { rbox(x, y, 168, 108, 18, DEEP); continue; }
        if (is_hover()) { rbox(x - 6, y - 6, 180, 120, 24, SUN); rbox(x - 3, y - 3, 174, 114, 21, NIGHT); }
        rbox(x, y, 168, 108, 18, bad_card == b ? BAD : tries > 1 && b == SORT[sort_round].order[done] ? SUN : is_hover() ? MAUVE : PLUM);
        put(face[b], scr, x + 84 - face[b]->w / 2, y + 40 - face[b]->h / 2);
        text(f18, BODY[b].name, x + 84, y + 78, bad_card == b || (tries > 1 && b == SORT[sort_round].order[done]) ? DARK : WHITE, 1, 0);
        add(K_CARD, i, (SDL_Rect){x, y, 168, 108});
    }
}
static int stars_now(void)
{
    static const struct { Uint32 ms3, ms2; int e3, e2; } GOAL[NGAME] = {{110000, 170000, 1, 4}, {90000, 180000, 1, 4}, {80000, 140000, 2, 6}};
    return errors <= GOAL[game].e3 && msec <= GOAL[game].ms3 ? 3 : errors <= GOAL[game].e2 && msec <= GOAL[game].ms2 ? 2 : 1;
}
static void draw_end(void)
{
    static const char *GOAL3[NGAME] = {"3 stelle: entro 1:50 e al massimo 1 errore", "3 stelle: entro 1:30 e al massimo 1 errore", "3 stelle: entro 1:20 e al massimo 2 errori"};
    char s[120], t[20];
    int n = stars_now();
    put(sky, scr, 0, 0);
    home_button();
    text(f28, GNAME[game], 204, 14, WHITE, 0, 0);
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
    text(f15, GOAL3[game], W / 2, 326, LILAC, 1, 0);
    pill(190, 380, 200, 48, "Gioca ancora", K_AGAIN, 0, SUN, DARK);
    pill(410, 380, 200, 48, "Altri giochi", K_MENU, 0, 0xffffff, DARK);
}
static int moving(void) { return mode == FLY || mode == MISSION; }
static void draw(void)                          /* the whole window */
{
    if (!(scr = SDL_GetWindowSurface(win))) return;
    if (moving()) { on_bg(still_all); return; }
    Uint32 t = SDL_GetTicks();
    nitems = 0;
    if (mode == CABIN) draw_cabin(); else if (mode == MENU) draw_menu(); else if (mode == QUIZ) draw_quiz(); else if (mode == ORDER) draw_order(); else draw_end();
    draw_toast(mode == CABIN ? VX + VW / 2 : W / 2, mode == CABIN ? 296 : 430);
    SDL_UpdateWindowSurface(win);
    if (times) { printf("page %d drawn in %u ms\n", mode, SDL_GetTicks() - t); fflush(stdout); }
}

/* ---------------------------------------------------------------- games */
static void shuffle(int *a, int n) { for (int i = n - 1; i > 0; i--) { int j = rand() % (i + 1), t = a[i]; a[i] = a[j]; a[j] = t; } }
static void tell(void)                          /* for the tests */
{
    if (!trace) return;
    if (mode == MISSION) printf("mission %d answer %d at %d %d\n", turn, answer, (int)bx[answer], (int)by[answer]);
    if (mode == QUIZ) printf("quiz %d option %d\n", turn, option[0] == 0 ? 0 : option[1] == 0 ? 1 : option[2] == 0 ? 2 : 3);
    if (mode == ORDER && done < 8) for (int i = 0; i < 8; i++) if (card[i] == SORT[sort_round].order[done]) printf("order %d %d card %d\n", sort_round, done, i);
    fflush(stdout);
}
static void next_mission(void) { answer = asked[turn]; clue = rand() % 3; tries = 0; asked_ms = msec; tell(); }
static void next_quiz(void) { for (int i = 0; i < 4; i++) { option[i] = i; gone[i] = 0; } shuffle(option, 4); tries = solved = 0; asked_ms = msec; tell(); }
static void next_order(void) { for (int i = 0; i < 8; i++) card[i] = i + 1; shuffle(card, 8); done = tries = bad_card = 0; asked_ms = msec; tell(); }
static void new_comet(Comet *c, int first)
{
    int dx = rand() % 2 ? 1 : -1, dy = rand() % 2 ? 1 : -1;
    double v = 70 + rand() % 60;
    c->vx = dx * v; c->vy = dy * v * .55; c->hit = 0;
    c->x = dx > 0 ? -40 - (first ? rand() % 200 : 0) : W + 40 + (first ? rand() % 200 : 0);
    c->y = dy > 0 ? TOP + rand() % 160 : H - rand() % 160;
}
static void start_game(int g)
{
    game = g; turn = errors = streak = score = gain = newbest = right = 0;
    msec = 0; toast_end = 0; hover = -1; aiming = 0; aim_body = -1;
    if (g == MISSIONE) {
        int a[NMAP];
        for (int i = 0; i < NMAP; i++) a[i] = i;
        shuffle(a, NMAP);
        if (a[0] == here) { a[0] = a[4]; a[4] = here; }                          /* never the place we are already at */
        memcpy(asked, a, sizeof asked);
        mode = MISSION; ncomet = 3;
        for (int i = 0; i < ncomet; i++) new_comet(&comet[i], 1);
        next_mission();
    } else if (g == QUIZZONE) {
        int a[NQUEST];
        for (int i = 0; i < NQUEST; i++) a[i] = i;
        shuffle(a, NQUEST);
        memcpy(asked, a, sizeof asked);
        mode = QUIZ; next_quiz();
    } else { sort_round = 0; mode = ORDER; next_order(); }
}
static void finish(void)
{
    int n = stars_now();
    newbest = (Uint32)score > keep.points[game];
    if (newbest) keep.points[game] = (Uint32)score;
    if (n > keep.stars[game]) keep.stars[game] = (Uint8)n;
    store_keep(); ripasso_salva(); fatto_bene("sistema", n == 3); suono(SU_WIN);
    mode = END; hover = -1; ncomet = 0; aiming = 0; aim_body = -1;
    if (trace) { printf("end score %d errors %d ms %u stars %d\n", score, errors, msec, n); fflush(stdout); }
}
/* full points and as many again for being quick, times the series; few points after a mistake */
static void win_points(int full, Uint32 quick, Uint32 slow)
{
    Uint32 took = msec - asked_ms;
    if (!tries) { streak++; gain = (full + (took <= quick ? full : took >= slow ? 0 : (int)(full * (slow - took) / (slow - quick)))) * SDL_min(streak, 5); right++; }
    else gain = tries == 1 ? full / 5 : 0;
    score += gain;
    suono(SU_GOOD);
}
static void mistake(void) { suono(SU_BAD); tries++; errors++; streak = 0; }

static void land(int b)
{
    char s[80];
    here = b;
    aiming = 0; aim_body = -1;
    if (mode == FLY) { look_at(b); draw(); return; }
    if (b == answer) {
        win_points(100, 5000, 15000);
        snprintf(s, sizeof s, gain ? "%s! +%d" : "%s!", BODY[b].name, gain);
        announce(s, GOOD, 1.4);
        if (++turn == ROUND) { finish(); draw(); return; }
        next_mission();
    } else {
        if (tries > 1) return;
        mistake();
        snprintf(s, sizeof s, "%s%s%s", b == 3 || b == 10 || b == 12 ? "Questa è la " : b == 0 ? "Questo è il " : "Questo è ", BODY[b].name, tries > 1 ? "" : ": riprova!");
        announce(s, BAD, 1.8);
    }
    on_bg(still_header); on_bg(still_bottom);
}
static void answer_quiz(int i)
{
    if (solved || gone[i]) return;
    if (!tries) {                               /* the question goes to the Ripasso: a missed one comes back on other days (ripasso.h) */
        const Question *q = &QUEST[asked[turn]];
        char key[24];
        snprintf(key, sizeof key, "quiz%d", asked[turn]);
        ripasso("sistema", key, option[i] == 0, R_SCELTA, NULL, q->q, q->a[0], q->a[1], q->a[2], q->a[3]);
    }
    if (option[i] == 0) { win_points(100, 3000, 12000); solved = 1; }
    else { gone[i] = 1; mistake(); if (tries == 2) solved = 2; }
}
static void answer_card(int i)
{
    int b = card[i];
    if (!b || done == 8) return;
    if (b != SORT[sort_round].order[done]) { if (tries < 2) mistake(); bad_card = b; return; }
    win_points(40, 1500, 6000);
    card[i] = 0; done++; tries = bad_card = 0; asked_ms = msec;
    tell();
}
static void go_on(void)
{
    if (mode == QUIZ && solved) { if (++turn == ROUND) finish(); else next_quiz(); }
    else if (mode == ORDER && done == 8) { if (++sort_round == 3) finish(); else next_order(); }
}

/* ---------------------------------------------------------------- flight */
static void place(void)
{
    for (int i = 0; i < NMAP; i++) if (!ORBX[i]) { bx[i] = FIXED[i][0]; by[i] = FIXED[i][1]; } else { bx[i] = CX + ORBX[i] * cos(ang[i]); by[i] = CY + ORBY[i] * sin(ang[i]); }
}
static void step(double dt)
{
    now += dt;
    if (mode == MISSION) {
        Uint32 old = msec / 1000;
        msec += (Uint32)lround(dt * 1000);
        if (msec / 1000 != old) on_bg(still_bottom);
    }
    for (int i = 0; i < NMAP; i++) if (ORBX[i]) ang[i] -= 2 * M_PI * DAYS_A_SECOND * dt / DAYS[i];
    place();
    for (int i = npuff - 1; i >= 0; i--) if (now - puff[i].t > .35) puff[i] = puff[--npuff];
    const Uint8 *k = SDL_GetKeyboardState(NULL);
    double ax = (k[SDL_SCANCODE_RIGHT] || k[SDL_SCANCODE_D]) - (k[SDL_SCANCODE_LEFT] || k[SDL_SCANCODE_A]);
    double ay = (k[SDL_SCANCODE_DOWN] || k[SDL_SCANCODE_S]) - (k[SDL_SCANCODE_UP] || k[SDL_SCANCODE_W]), wx = 0, wy = 0;
    if (now < stun_until) ax = ay = 0;
    else if (ax || ay) { double l = hypot(ax, ay); wx = ax / l * SHIP_SPEED; wy = ay / l * SHIP_SPEED; aiming = 0; aim_body = -1; }
    else if (aiming || aim_body >= 0) {
        if (aim_body >= 0) { aim_x = bx[aim_body]; aim_y = by[aim_body]; }
        double dx = aim_x - sx, dy = aim_y - sy, l = hypot(dx, dy), v = SDL_min(SHIP_SPEED, l * 5 + 30);
        if (aim_body >= 0 && l < RAD[aim_body] + 10) { int b = aim_body; vx = vy = 0; flying = 0; land(b); return; }
        if (l < 4) aiming = 0; else { wx = dx / l * v; wy = dy / l * v; }
    }
    double q = SDL_min(1, dt * 9);
    vx += (wx - vx) * q; vy += (wy - vy) * q;
    sx = SDL_clamp(sx + vx * dt, 24, W - 24); sy = SDL_clamp(sy + vy * dt, TOP + 24, H - 24);
    flying = wx || wy;
    if (flying) {
        double want = atan2(wx, -wy), d = remainder(want - heading, 2 * M_PI);
        heading = remainder(heading + d * SDL_min(1, dt * 12), 2 * M_PI);
        if (now > puff_at && npuff < (int)SDL_arraysize(puff)) { puff[npuff].x = sx - sin(heading) * 26; puff[npuff].y = sy + cos(heading) * 26; puff[npuff++].t = now; puff_at = now + .07; }
    }
    near = -1;
    double best = 1e9;
    for (int i = 0; i < NMAP; i++) { double l = hypot(bx[i] - sx, by[i] - sy) - RAD[i]; if (l < 26 && l < best) { best = l; near = i; } }
    for (int i = 0; i < ncomet; i++) {
        Comet *c = &comet[i];
        c->x += c->vx * dt; c->y += c->vy * dt;
        if (c->x < -260 || c->x > W + 260 || c->y < TOP - 40 || c->y > H + 40) new_comet(c, 0);
        else if (!c->hit && now > stun_until + 1 && hypot(c->x - sx, c->y - sy) < 26) {
            c->hit = 1; suono(SU_BUMP); stun_until = now + 1; aiming = 0; aim_body = -1;
            announce("Ahi, una cometa!", BAD, 1.2);
            if (trace) { printf("comet\n"); fflush(stdout); }
        }
    }
}

/* ---------------------------------------------------------------- pointer and keys */
static int at(int x, int y)
{
    for (int i = nitems - 1; i >= 0; i--) if (SDL_PointInRect(&(SDL_Point){x, y}, &items[i].r)) return i;
    return -1;
}
static int body_at(int x, int y)
{
    int b = -1;
    double best = 1e9;
    for (int i = 0; i < NMAP; i++) { double l = hypot(bx[i] - x, by[i] - y) - RAD[i]; if (l < 10 && l < best) { best = l; b = i; } }
    return b;
}
static void open_point(int k)
{
    point = k; fatto("sistema"); suono(SU_POP);
    if (keep.seen[here] >> k & 1) return;
    keep.seen[here] |= (Uint8)(1 << k);
    store_keep();
    if (seen_count() == fact_count()) say("Hai fatto tutte le scoperte!");
    else if (seen_of(here) == BODY[here].nfact) say("Qui sai già tutto!");
}
/* the place on the map: a moon is at its planet */
static int on_map(int b) { while (b >= NMAP) b = BODY[b].next[0]; return b; }
static void leave_cabin(void) { here = on_map(here); mode = FLY; hover = -1; ncomet = 0; aiming = 0; aim_body = -1; sx = SDL_clamp(bx[here] + RAD[here] + 34, 24, W - 24); sy = SDL_clamp(by[here], TOP + 24, H - 24); vx = vy = 0; heading = M_PI / 2; }
/* returns 0 to leave the app */
static int press(int kind, int arg)
{
    switch (kind) {
    case K_HOME: return 0;
    case K_TAB: toast_end = 0; hover = -1; ncomet = 0; aiming = 0; aim_body = -1; if (arg) mode = MENU; else mode = FLY; break;
    case K_GAME: start_game(arg); break;
    case K_POINT: open_point(arg); break;
    case K_NEAR: look_at(arg); break;
    case K_CLOSER: zoom_to = SDL_min(270, zoom_to * 1.25); break;
    case K_FARTHER: zoom_to = SDL_max(40, zoom_to / 1.25); break;
    case K_LEAVE: toast_end = 0; leaving = 1; zoom_to = 8; break;
    case K_ANSWER: answer_quiz(arg); break;
    case K_CARD: answer_card(arg); break;
    case K_GO: go_on(); break;
    case K_AGAIN: start_game(game); break;
    case K_MENU: mode = MENU; hover = -1; break;
    }
    return 1;
}
static int key(SDL_KeyboardEvent *k)
{
    SDL_Keycode s = k->keysym.sym;
    if (kit_key(k) || k->repeat) return 1;
    int enter = s == SDLK_RETURN || s == SDLK_KP_ENTER || s == SDLK_SPACE, n = s >= SDLK_1 && s <= SDLK_9 ? s - SDLK_1 : s >= SDLK_KP_1 && s <= SDLK_KP_9 ? s - SDLK_KP_1 : -1;
    if (s == SDLK_ESCAPE) {
        if (mode == FLY) return 0;
        if (mode == CABIN) press(K_LEAVE, 0); else if (mode == MENU) press(K_TAB, 0); else press(K_MENU, 0);
        draw();
        return 1;
    }
    if (moving()) { if (enter && near >= 0 && now > stun_until) land(near); return 1; }
    if (mode == CABIN) {
        if (n >= 0 && n < BODY[here].nfact) press(K_POINT, n);
        else if (s == SDLK_LEFT) spin -= 20;
        else if (s == SDLK_RIGHT) spin += 20;
        else if (s == SDLK_UP || s == SDLK_PLUS || s == SDLK_KP_PLUS) { press(K_CLOSER, 0); return 1; }
        else if (s == SDLK_DOWN || s == SDLK_MINUS || s == SDLK_KP_MINUS) { press(K_FARTHER, 0); return 1; }
        else if (enter) {                       /* the next discovery */
            int i = 0;
            while (i < BODY[here].nfact && keep.seen[here] >> i & 1) i++;
            press(K_POINT, i < BODY[here].nfact ? i : (point + 1) % BODY[here].nfact);
        }
    } else if (mode == QUIZ) { if (enter) go_on(); else if (n >= 0 && n < 4) answer_quiz(n); }
    else if (mode == ORDER) { if (enter) go_on(); else if (n >= 0 && n < 8) answer_card(n); }
    else if (mode == END && (s == SDLK_RETURN || s == SDLK_KP_ENTER)) press(K_AGAIN, 0);
    draw();
    return 1;
}
static SDL_Surface *flip(SDL_Surface *s, int fx, int fy)
{
    SDL_Surface *d = SDL_CreateRGBSurfaceWithFormat(0, s->w, s->h, 32, SDL_PIXELFORMAT_ARGB8888);
    for (int y = 0; d && y < s->h; y++) for (int x = 0; x < s->w; x++) row(d, y)[x] = row(s, fy ? s->h - 1 - y : y)[fx ? s->w - 1 - x : x];
    return d;
}

/* ---------------------------------------------------------------- the "?" */
static void help_tips(void)
{
    if (mode == FLY) {
        aiuto_example("esempio_sistema", "Vola nel sistema solare. Le orbite sono i sentieri che i pianeti seguono intorno al Sole.");
        aiuto_say("Come si vola:\n@ic_tastiera Frecce|guidano l’astronave\nClic|ci va da sola\n@sistema_nave Spazio|vicino a un pianeta, ti fermi a guardarlo");
        aiuto_area(580, 424, 200, 44, "Qui vedi quante scoperte hai fatto.");
        aiuto_item(K_TAB, 1, "Qui ci sono i giochi nello spazio.");
        aiuto_key("Frecce", "guidano l’astronave");
        aiuto_key("W A S D", "anche queste");
        aiuto_key("Clic", "va fin lì, o si ferma al pianeta");
        aiuto_key("Spazio o Invio", "entra nel pianeta vicino");
        aiuto_key("Esc", "chiude Sistema solare");
    } else if (mode == CABIN) {
        aiuto_first("cabina");
        aiuto_area(VX, VY, VW, VH, "Questo è il finestrino. Trascina il mouse per girare il pianeta.");
        aiuto_item(K_POINT, -1, "Ogni numero è una scoperta da leggere. Quelli gialli li hai già letti.");
        aiuto_area(524, 66, 262, 166, "I dati più importanti: grandezza, giorno, anno, temperatura.");
        aiuto_item(K_NEAR, -1, "Da qui passi direttamente ai suoi vicini.");
        aiuto_area(684, 366, 96, 46, "Avvicinati o allontanati.");
        aiuto_key("Trascina", "gira il pianeta");
        aiuto_key("Destra, sinistra", "girano il pianeta");
        aiuto_key("Rotella", "avvicina e allontana");
        aiuto_key("Su, giù", "avvicinano e allontanano");
        aiuto_key("1 - 9", "aprono una scoperta");
        aiuto_key("Invio o Spazio", "la scoperta dopo");
        aiuto_key("Esc", "torna a volare");
    } else if (mode == MENU) { aiuto_say("Tre giochi. Le risposte si trovano tutte volando ed esplorando."); aiuto_item(K_GAME, -1, "Clicca un gioco. Le stelle sono il tuo risultato migliore."); aiuto_key("Clic", "apre un gioco"); }
    else if (mode == MISSION) {
        aiuto_first("missione");
        aiuto_area(200, 8, 580, 48, "Leggi l’indizio: quale posto è?");
        aiuto_say("Volaci dentro con l’astronave. Se sbagli, arriva un altro indizio.");
        aiuto_key("Frecce", "guidano l’astronave"); aiuto_key("Clic", "ci va da sola"); aiuto_key("Spazio o Invio", "sceglie il pianeta vicino");
    } else if (mode == QUIZ) {
        aiuto_first("quiz");
        aiuto_item(K_ANSWER, -1, "Clicca la risposta giusta.");
        aiuto_area(330, 10, 450, 44, "Tante risposte giuste di fila fanno valere di più i punti.");
        aiuto_item(K_GO, -1, "Leggi la spiegazione, poi vai avanti.");
        aiuto_key("Clic", "risponde"); aiuto_key("1 - 4", "rispondono con il numero"); aiuto_key("Invio o Spazio", "va avanti");
    } else if (mode == ORDER) {
        aiuto_first("ordine");
        aiuto_area(40, 68, 720, 40, "Leggi in che ordine vanno messi.");
        aiuto_item(K_CARD, -1, "Clicca i pianeti uno dopo l’altro, cominciando dal primo.");
        aiuto_item(K_GO, -1, "Passa alla prossima fila.");
        aiuto_key("Clic", "sceglie un pianeta"); aiuto_key("1 - 8", "scelgono con il numero"); aiuto_key("Invio o Spazio", "va avanti");
    }
    if (!aiuto_n) aiuto_say("Puoi rigiocare quando vuoi: resta sempre il risultato migliore.");
}

int main(void)
{
    char s[40];
    kit_start("Sistema solare");
    aiuto_tell = help_tips;
    trace = getenv("EEE_TRACE") != NULL; times = getenv("EEE_TIMES") != NULL;
    const char *seed = getenv("EEE_SEED");
    srand(seed ? (unsigned)atoi(seed) : (unsigned)time(NULL) ^ (unsigned)getpid() << 8);
    f13 = font("Rubik-Medium", 13);
    SDL_Surface *m = pic("sistema_mappa");
    mappa = SDL_ConvertSurface(m, scr->format, 0); bg = SDL_ConvertSurface(m, scr->format, 0);
    SDL_FreeSurface(m);
    if (!mappa || !bg) { fprintf(stderr, "no memory\n"); return 1; }
    SDL_SetSurfaceBlendMode(mappa, SDL_BLENDMODE_NONE); SDL_SetSurfaceBlendMode(bg, SDL_BLENDMODE_NONE);
    sky = pic("bg_sky");
    for (int i = 0; i < NMAP; i++) { snprintf(s, sizeof s, "sistema_m%d", i); small[i] = pic(s); }
    for (int i = 0; i < 9; i++) { snprintf(s, sizeof s, "sistema_c%d", i); face[i] = pic(s); }
    for (int i = 0; i < NBODY; i++) { snprintf(s, sizeof s, "sistema_i%d", i); tiny[i] = pic(s); }
    frame_pic = pic("sistema_cabina"); SDL_SetSurfaceRLE(frame_pic, 1);
    view = SDL_CreateRGBSurfaceWithFormat(0, VW, VH, 32, SDL_PIXELFORMAT_XRGB8888); stars_view = SDL_CreateRGBSurfaceWithFormat(0, VW, VH, 32, SDL_PIXELFORMAT_XRGB8888);
    if (!view || !stars_view) { fprintf(stderr, "no memory\n"); return 1; }
    SDL_FillRect(stars_view, NULL, 0x200a33);
    for (int i = 0; i < 110; i++) disc(stars_view, rand() % VW, rand() % VH, i % 5 ? .7 : 1.4, 0xe9d8ff);
    make_globe();
    ships = pic("sistema_nave"); dot = pic("sistema_scia");
    comet_pic[0] = pic("sistema_cometa");
    for (int i = 1; i < 4; i++) comet_pic[i] = flip(comet_pic[0], i & 1, i >> 1);
    home[0] = pic("b_esci"); home[1] = pic("b_esci_f"); back[0] = pic("b_indietro"); back[1] = pic("b_indietro_f");
    icon[0] = pic("sistema_g_missione"); icon[1] = pic("sistema_g_quiz"); icon[2] = pic("sistema_g_ordine");
    star[0] = pic("sistema_stella0"); star[1] = pic("sistema_stella1");
    for (int i = 0; i < 2; i++) { star_s[i] = smaller(star[i], 26, 26); star_t[i] = smaller(star[i], 20, 20); }
    load_keep();
    for (int i = 1; i < 10; i++) ang[i] = i * 2.4 + (rand() % 100) / 100.0;    /* spread all around */
    for (int i = 6; i < 9; i++) while (sin(ang[i]) > .7 && fabs(cos(ang[i])) > .3) ang[i] += .1;     /* not over the two labels at the bottom: the far planets stay there for hours */
    place();
    leave_cabin();
    printf("sistema ready after %u ms\n", SDL_GetTicks()); fflush(stdout);
    draw();
    Uint32 last = SDL_GetTicks();
    for (;;) {
        SDL_Event ev;
        int again = 0, wait = moving() || mode == CABIN ? SDL_max(1, (moving() ? 33 : 50) - (int)(SDL_GetTicks() - last)) : 200;
        if (SDL_WaitEventTimeout(&ev, wait)) do switch (ev.type) {
            case SDL_QUIT: if (times) printf("sistema: flight %u pictures, %.1f ms each, slowest %u ms; cabin %u pictures, %.1f ms each, slowest %u ms\n", f_n, f_n ? (double)f_sum / f_n : 0, f_max, c_n, c_n ? (double)c_sum / c_n : 0, c_max); return 0;
            case SDL_WINDOWEVENT: again = 1; break;
            case SDL_KEYDOWN: if (!key(&ev.key)) return 0; break;
            case SDL_MOUSEMOTION: {
                if (dragging) { spin += ev.motion.xrel * 57.3 / SDL_max(40, zoom); break; }
                int h = at(ev.motion.x, ev.motion.y);
                over = moving() && h < 0 ? body_at(ev.motion.x, ev.motion.y) : -1;
                if (h != hover) { hover = h; if (moving()) on_bg(still_header); else again = 1; }
                break; }
            case SDL_MOUSEBUTTONUP: dragging = 0; break;
            case SDL_MOUSEWHEEL: if (mode == CABIN) press(ev.wheel.y > 0 ? K_CLOSER : K_FARTHER, 0); break;
            case SDL_MOUSEBUTTONDOWN: {
                if (ev.button.button != SDL_BUTTON_LEFT) break;
                int x = ev.button.x, y = ev.button.y, i = at(x, y);
                if (i >= 0) { if (!press(items[i].kind, items[i].arg)) return 0; draw(); hover = at(x, y); again = 1; }
                else if (mode == CABIN) dragging = SDL_PointInRect(&(SDL_Point){x, y}, &VIEW);
                else if (moving() && y > TOP && now > stun_until) { aim_body = body_at(x, y); aiming = aim_body < 0; aim_x = x; aim_y = y; }
                break; }
        } while (SDL_PollEvent(&ev));
        Uint32 t = SDL_GetTicks();
        if (toast_end && SDL_TICKS_PASSED(t, toast_end)) { toast_end = 0; again = 1; }
        if (again) draw();
        if (moving()) {
            if (t - last < 30) continue;        /* about 30 pictures a second; if the computer is slower everything waits for it */
            double dt = SDL_min(100, t - last) / 1000.0;
            last = t;
            step(dt);
            if (moving()) frame();
        } else if (mode == CABIN) {             /* 20 pictures a second */
            if (t - last < 48) continue;
            double dt = SDL_min(150, t - last) / 1000.0;
            last = t;
            drift += dt;
            if (!dragging) spin += SPIN[here] * dt;
            zoom += (zoom_to - zoom) * SDL_min(1, dt * (leaving ? 7 : 3.5));
            if (fabs(zoom_to - zoom) < .4) zoom = zoom_to;
            if (leaving && zoom < 14) { leave_cabin(); draw(); } else show_window();
        } else {
            if ((mode == QUIZ && !solved) || (mode == ORDER && done < 8)) {
                Uint32 old = msec / 1000;
                msec += SDL_min(1000, t - last);
                if (msec / 1000 != old && (scr = SDL_GetWindowSurface(win))) { score_line(); SDL_UpdateWindowSurfaceRects(win, &HEAD, 1); }
            }
            last = t;
        }
    }
}
