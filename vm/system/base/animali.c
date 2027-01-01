/* Animali: 36 animals in six places. The child looks for them in the landscapes, reads short facts, and plays six short games
   on four levels, all open from the start.
   What the app says is in animali_dati.h and animali_livelli.h, with the sources. Pictures: animali_*, made by launcher-design/art_animali.py. */
#include "kit.h"
#include "comune.h"
#include "premi.h"
#include "suoni.h"
#include "animali_dati.h"
#include "animali_livelli.h"
#ifdef CHECK
#define suono(x) ((void)0)
#endif

#define SAVEFILE ".animali"
#define VY 62                                   /* the landscape on the screen */
#define VH 362
#define LAND 1600
#define TX 204                                  /* titles, after Indietro and the "?" */
#define NQ 8                                    /* questions of a game */
#define ALLFOUND ((1ull << NAN_) - 1)

enum { MENU, GAMES, EXPLORE, CARD, QUIZ, END };
enum { PANEL = 0x68308e };                     /* lighter than the hills of bg_plain, so that the boxes keep their edges */
enum { K_ESCI, K_INDIETRO, K_HAB, K_GAMES, K_GAME, K_LEFT, K_RIGHT, K_SLOT, K_FACT, K_OPT, K_NEXT, K_AGAIN, K_OTHER, K_LEVEL, K_HARDER, K_PHOTO };
enum { G_WHERE, G_FOOD, G_TRACK, G_WEIGHT, G_WHO, G_CHAIN, NGAME };
enum { P_NONE, P_ANIMAL, P_SHADOW, P_SKIN, P_TRACK, P_HAB, P_FOOD, P_SAY, P_CHAIN };       /* the big picture of a question */
enum { O_ANIMAL, O_NAME, O_HAB, O_FOOD, O_THING, O_TEXT, O_LINK };         /* what the answers are. O_THING: all of them, in the right order */

typedef struct { SDL_Rect r; int kind, arg; } Item;
typedef struct { int prompt, subject, otype, n, opt[4], right, least, who[4]; const char *say, *txt[4]; char ask[200], why[200], num[4][40]; } Quest;

static const struct { const char *file, *name, *what[NLEV]; } GAME[NGAME] = {
    {"dove", "Dove vivo?", {"ogni animale al suo posto", "trova l’intruso", "continenti e fossili", "ambienti e periodi"}},
    {"cibo", "Cosa mangio?", {"erba, carne, pesce…", "erbivori e carnivori", "come trovano il cibo", "le parole della scienza"}},
    {"orme", "Impronte", {"chi è passato di qui?", "quattro possibilità", "riconoscile dalle parole", "come appoggiano il piede"}},
    {"peso", "Chi pesa di più?", {"leggeri e pesantissimi", "quattro animali", "mettili in ordine", "quante volte di più?"}},
    {"ombre", "Chi è?", {"ombre e pelli misteriose", "riconoscilo da un indizio", "a quale gruppo appartiene?", "i nomi scientifici"}},
    {"catena", "Chi mangia chi?", {"metti in ordine", "catene più lunghe", "produttori e consumatori", "energia ed equilibrio"}}};
static const Uint32 AIR[NHAB] = {0xffe6ae, 0xc4e9cf, 0x9adcf5, 0xd3e9f8, 0xa9dcb6, 0xfbe0c0};

static Item items[24];
static int nitems, hover = -1, mode, trace, times;
#define NRUN (NLEV * NGAME)                     /* every game on every level has its own stars and its own unfinished round */
static struct { char mark[8]; unsigned long long found; Uint8 stars[NRUN], on[NRUN], idx[NRUN], good[NRUN], missed[NRUN], hab, level; Uint32 seed[NRUN]; } keep = {.mark = "ANIMA_2"};
static SDL_Surface *bg_plain, *esci[2], *indietro[2], *star[2], *place[NHAB], *empty[NHAB], *gicon[NGAME], *food[NFOOD], *bite[NFOOD], *thing[NTHING], *kid, *hand, *cover[NCOVER];
static SDL_Surface *big[NAN_];
static TTF_Font *f24, *f13;
/* the landscape */
static int hab = -1, clue, drag, drag_x, drag_moved;
static double cam, cam_to, drag_cam;
static SDL_Surface *land, *spr[6][2][2];        /* animal, pose, 1 = looks left */
static SDL_Rect seen[6];                        /* where each animal is on the screen now */
static Uint32 t0, flash;
static int clean;                               /* the landscape without buttons, for a photo */
static SDL_Surface *shot;                       /* the last photo, small */
/* the card */
static int who, fact, card_from, fresh;
/* the games */
static int game, gone, answered, step, newstars, before, leaving; /* gone: answers already tried */
static Quest quest[NQ], *q;
#define RUN (keep.level * NGAME + game)
static char note[200];

/* ---------------------------------------------------------------- shapes */
static Uint32 *row(SDL_Surface *s, int y) { return (Uint32 *)((Uint8 *)s->pixels + y * s->pitch); }
static void rbox(int x, int y, int w, int h, int r, Uint32 c)      /* a filled box with smooth round corners */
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
static void ring(int x, int y, int w, int h, int r, Uint32 c) { rbox(x - 6, y - 6, w + 12, h + 12, r + 6, c); rbox(x - 3, y - 3, w + 6, h + 6, r + 3, NIGHT); }
static void pill(int x, int y, int w, int h, const char *s, int kind, int arg, Uint32 c, SDL_Color fg)
{
    TTF_Font *f = h > 40 ? f18 : f16;
    if (is_hover()) ring(x, y, w, h, h / 2, c == SUN ? 0xffffff : SUN);
    rbox(x, y, w, h, h / 2, c);
    text(f, s, x + w / 2, y + (h - TTF_FontHeight(f)) / 2, fg, 1, w - 16);
    add(kind, arg, (SDL_Rect){x, y, w, h});
}
static void photo_button(int x, int y)          /* a little camera and its name */
{
    pill(x, y, 104, 40, "", K_PHOTO, 0, 0xffffff, DARK);
    rbox(x + 16, y + 13, 26, 18, 5, NIGHT); rbox(x + 23, y + 9, 12, 8, 3, NIGHT);
    disc(scr, x + 29, y + 22, 6, 0xffffff); disc(scr, x + 29, y + 22, 3.5, NIGHT);
    text(f16, "Foto", x + 50, y + 20 - TTF_FontHeight(f16) / 2, DARK, 0, 0);
}
static void corner(int kind) { put((kind == K_ESCI ? esci : indietro)[is_hover()], scr, 12, 2); add(kind, 0, (SDL_Rect){20, 10, 118, 44}); }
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
        else snprintf(line, sizeof line, "%.550s", trial);
    }
    if (*line) { text(f, line, align ? x + w / 2 : x, y, c, align, 0); y += lh; }
    return y;
}
static void centred(TTF_Font *f, const char *s, int x, int cy, int w, int lh, SDL_Color c)  /* one or two lines around cy */
{
    int tw;
    TTF_SizeUTF8(f, s, &tw, NULL);
    para(f, s, x, cy - (tw > w ? lh : lh / 2) - 1, w, lh, c, 1);
}

/* a smaller copy with smooth edges, at most w x h: each new pixel is the exact average of the area it covers */
static SDL_Surface *fit(SDL_Surface *s, int mw, int mh)
{
    double k = SDL_min(1.0, SDL_min((double)mw / s->w, (double)mh / s->h));
    int w = SDL_max(1, (int)(s->w * k + .5)), h = SDL_max(1, (int)(s->h * k + .5));
    SDL_Surface *d = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!d) exit(1);
    float sx = (float)s->w / w, sy = (float)s->h / h;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        float a = 0, r = 0, g = 0, b = 0, y0 = y * sy, y1 = y0 + sy, x0 = x * sx, x1 = x0 + sx;
        for (int v = (int)y0; v < s->h && v < y1; v++) {
            float wy = SDL_min(y1, v + 1) - SDL_max(y0, v);
            Uint32 *o = row(s, v);
            for (int u = (int)x0; u < s->w && u < x1; u++) {
                float t = wy * (SDL_min(x1, u + 1) - SDL_max(x0, u)) * (o[u] >> 24);
                a += t; r += t * ((o[u] >> 16) & 255); g += t * ((o[u] >> 8) & 255); b += t * (o[u] & 255);
            }
        }
        row(d, y)[x] = a < .5f ? 0 : (Uint32)SDL_min(255, a / (sx * sy) + .5f) << 24 | (Uint32)SDL_min(255, r / a + .5f) << 16 | (Uint32)SDL_min(255, g / a + .5f) << 8 | (Uint32)SDL_min(255, b / a + .5f);
    }
    return d;
}

/* ---------------------------------------------------------------- saving */
static void save_path(char *p, size_t n, const char *x) { const char *h = getenv("HOME"); snprintf(p, n, "%s/" SAVEFILE "%s", h ? h : "/tmp", x); }
static void load_keep(void)
{
    char p[700];
    typeof(keep) k;
    save_path(p, sizeof p, "");
    FILE *f = fopen(p, "rb");
    if (!f) return;
    if (fread(&k, sizeof k, 1, f) == 1 && !memcmp(k.mark, keep.mark, 8)) {
        k.found &= ALLFOUND;
        if (k.hab >= NHAB) k.hab = 0;
        if (k.level >= NLEV) k.level = 0;
        for (int i = 0; i < NRUN; i++) { k.stars[i] = SDL_min(3, k.stars[i]); if (k.idx[i] >= NQ || k.good[i] > k.idx[i] || k.on[i] > 1) k.on[i] = k.idx[i] = k.good[i] = k.missed[i] = 0; }
        keep = k;
    }
    fclose(f);
}
static void store_keep(void)
{
#ifdef CHECK
    return;
#endif
    char p[700], t[700];
    save_path(p, sizeof p, ""); save_path(t, sizeof t, ".tmp");
    FILE *f = fopen(t, "wb");
    int ok = f && fwrite(&keep, sizeof keep, 1, f) == 1 && !fflush(f) && !fsync(fileno(f));
    if (f && fclose(f)) ok = 0;
    if (!ok || rename(t, p)) { fprintf(stderr, "saving %s failed\n", p); unlink(t); }
}
static int is_found(int i) { return (int)(keep.found >> i & 1); }
static int count(int from, int n) { int c = 0; for (int i = from; i < from + n; i++) c += is_found(i); return c; }

/* ---------------------------------------------------------------- pictures of animals in any size; the last ones are kept */
static SDL_Surface *big_pic(int i) { char s[60]; if (!big[i]) { snprintf(s, sizeof s, "animali_g_%s", A[i].file); big[i] = pic(s); } return big[i]; }
static SDL_Surface *sized(int i, int w, int h, int shadow)         /* shadow: 0, or the colour of the shape */
{
    static struct { int i, w, h, c; SDL_Surface *s; } kept[28];
    static int next;
    for (int k = 0; k < 28; k++) if (kept[k].s && kept[k].i == i && kept[k].w == w && kept[k].h == h && kept[k].c == shadow) return kept[k].s;
    SDL_Surface *s = fit(big_pic(i), w, h);
    if (shadow) for (int y = 0; y < s->h; y++) { Uint32 *o = row(s, y); for (int x = 0; x < s->w; x++) o[x] = (o[x] & 0xff000000) | (Uint32)shadow; }
    if (kept[next].s) SDL_FreeSurface(kept[next].s);
    kept[next].i = i; kept[next].w = w; kept[next].h = h; kept[next].c = shadow; kept[next].s = s;
    next = (next + 1) % 28;
    return s;
}
static void middle(SDL_Surface *s, int cx, int cy) { put(s, scr, cx - s->w / 2, cy - s->h / 2); }
static void stars_at(int n, int x, int y, int gap) { for (int i = 0; i < 3; i++) put(star[i < n], scr, x + i * gap, y); }

/* ---------------------------------------------------------------- the landscape */
static SDL_Surface *mirror(SDL_Surface *s)
{
    SDL_Surface *d = SDL_CreateRGBSurfaceWithFormat(0, s->w, s->h, 32, SDL_PIXELFORMAT_ARGB8888);
    for (int y = 0; d && y < s->h; y++) for (int x = 0; x < s->w; x++) row(d, y)[s->w - 1 - x] = row(s, y)[x];
    return d;
}
static void open_place(int h)
{
    char s[80];
    if (h != hab) {
        if (land) SDL_FreeSurface(land);
        for (int i = 0; i < 6; i++) for (int p = 0; p < 2; p++) for (int m = 0; m < 2; m++) { SDL_FreeSurface(spr[i][p][m]); spr[i][p][m] = NULL; }
        snprintf(s, sizeof s, "animali_fondo_%s", HAB[h].file);
        SDL_Surface *l = pic(s);
        land = SDL_ConvertSurface(l, scr->format, 0); SDL_FreeSurface(l);
        if (!land) exit(1);
        SDL_SetSurfaceBlendMode(land, SDL_BLENDMODE_NONE);
        for (int i = 0; i < 6; i++) for (int p = 0; p < 2; p++) {
            snprintf(s, sizeof s, "animali_s_%s%d", A[h * 6 + i].file, p);
            SDL_Surface *b = pic(s);
            spr[i][p][0] = b;
            if (!(spr[i][p][1] = mirror(spr[i][p][0]))) exit(1);
        }
        hab = h; cam = cam_to = 0; t0 = SDL_GetTicks();
        if (keep.hab != h) { keep.hab = (Uint8)h; store_keep(); }
    }
    mode = EXPLORE; hover = -1; drag = 0;
    for (clue = 0; clue < 6 && is_found(h * 6 + clue); ) clue++;
    clue %= 6;
}
static void draw_animal(int i, Uint32 t)
{
    const Animal *a = &A[hab * 6 + i];
    double s = t / 1000.0 + i * 1.7, x = a->x, y = a->y, lift = 0;
    int pose = (int)(s / .9) & 1, left = 0, cut = VH;
    SDL_Surface *c = a->cover >= 0 ? cover[a->cover] : NULL;
    if (a->move == WALK || a->move == SWIM || a->move == RISE) {   /* there and back, slowing down at the ends */
        double T = a->range / (a->move == WALK ? 7.0 : 9.0), u = 2 * M_PI * s / T;
        x += a->range * sin(u); left = cos(u) < 0;
        pose = (int)(s / (a->move == WALK ? .32 : .45)) & 1;
        if (a->move == WALK && fabs(cos(u)) < .25) pose = 0;
        if (a->move == SWIM) y += 7 * sin(s * 1.3);
    }
    if (a->move == PEEK) {
        double u = fmod(s, 5.2), k = u < .5 ? u / .5 : u < 3.4 ? 1 : u < 3.9 ? (3.9 - u) / .5 : 0;
        lift = k * k * (3 - 2 * k) * c->h * (a->h > c->h ? .62 : .95);
        cut = a->y;
    }
    if (a->move == RISE) { lift = -a->h * (.42 - .30 * sin(s * .9)); cut = a->y - 14; }
    SDL_Surface *p = spr[i][pose][left];
    SDL_Rect r = {(int)(x - cam) - p->w / 2, VY + (int)(y - lift) - p->h, p->w, p->h}, view = {0, VY, W, VH}, up = {0, VY, W, cut}, vis;
    if (!SDL_IntersectRect(&r, &up, &vis)) vis = (SDL_Rect){0, 0, 0, 0};
    seen[i] = vis;
    if (r.x < W && r.x + r.w > 0) {
        SDL_SetClipRect(scr, &up);
        put(p, scr, r.x, r.y);
        SDL_SetClipRect(scr, &view);
        if (a->move == RISE) { int w = p->w * 3 / 4; rbox(r.x + p->w / 2 - w / 2, VY + cut - 3, w, 6, 3, 0xa9d6f5); }
    }
    if (c) put(c, scr, (int)(a->x - cam) - c->w / 2, VY + SDL_min(VH, a->y + 6) - c->h);
}
static int animal_at(int x, int y)
{
    int best = -1;
    double bd = 1e9;
    if (y < VY || y >= VY + VH) return -1;
    for (int i = 0; i < 6; i++) {
        SDL_Rect r = seen[i];
        if (r.w < 4 || r.h < 8) continue;
        int pad = r.h < 90 ? 10 : 2;
        r.x -= pad; r.y -= pad; r.w += 2 * pad; r.h += 2 * pad;
        if (!SDL_PointInRect(&(SDL_Point){x, y}, &r)) continue;
        double d = hypot((x - r.x - r.w / 2.0) / r.w, (y - r.y - r.h / 2.0) / r.h);
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}
static int mouse_x = -1, mouse_y = -1;
static void bracket(SDL_Rect r)                 /* the viewfinder of the camera */
{
    r.x -= 8; r.y -= 8; r.w += 16; r.h += 16;
    for (int k = 0; k < 4; k++) {
        int x = k & 1 ? r.x + r.w - 26 : r.x, y = k & 2 ? r.y + r.h - 5 : r.y;
        box(scr, (SDL_Rect){x, y, 26, 5}, 0xffffff);
        box(scr, (SDL_Rect){k & 1 ? r.x + r.w - 5 : r.x, k & 2 ? r.y + r.h - 26 : r.y, 5, 26}, 0xffffff);
    }
}
static void arrow_button(int x, int kind)
{
    int cy = VY + VH / 2, h = is_hover(), d = kind == K_RIGHT ? 1 : -1;
    disc(scr, x, cy, h ? 27 : 24, SUN);
    for (int i = -9; i <= 9; i++) box(scr, (SDL_Rect){x + d * (5 - abs(i)) - 3, cy + i, 6, 1}, NIGHT);
    add(kind, 0, (SDL_Rect){x - 26, cy - 34, 52, 68});
}
static void draw_view(void)                     /* only the landscape: this part moves */
{
    SDL_Rect view = {0, VY, W, VH};
    Uint32 t = SDL_GetTicks() - t0;
    int n = nitems;
    SDL_SetClipRect(scr, &view);
    SDL_BlitSurface(land, &(SDL_Rect){(int)cam, 0, W, VH}, scr, &(SDL_Rect){0, VY, 0, 0});
    int order[6] = {0, 1, 2, 3, 4, 5};          /* those further away first */
    for (int i = 1; i < 6; i++) for (int j = i; j > 0 && A[hab * 6 + order[j]].y < A[hab * 6 + order[j - 1]].y; j--) { int k = order[j]; order[j] = order[j - 1]; order[j - 1] = k; }
    for (int i = 0; i < 6; i++) draw_animal(order[i], t);
    if (clean) { SDL_SetClipRect(scr, NULL); return; }
    nitems = 1;                                 /* the two arrows are always items 1 and 2 */
    if (cam_to > 1) arrow_button(32, K_LEFT); else add(K_LEFT, 0, (SDL_Rect){-9, -9, 1, 1});
    if (cam_to < LAND - W - 1) arrow_button(W - 32, K_RIGHT); else add(K_RIGHT, 0, (SDL_Rect){-9, -9, 1, 1});
    nitems = SDL_max(n, nitems);
    int i = hover < 0 && !drag_moved ? animal_at(mouse_x, mouse_y) : -1;
    if (i >= 0) bracket(seen[i]);
    if (trace) { SDL_Rect a = seen[clue]; printf("AT %d %d %d %d\n", clue, a.x + a.w / 2, a.y + a.h / 2, a.h); fflush(stdout); }
    draw_toast(W / 2, VY + VH - 54);
    if (shot && toast_end && !flash) { int x = W - shot->w - 72, y = VY + VH - shot->h - 74; rbox(x - 6, y - 6, shot->w + 12, shot->h + 12, 8, 0xffffff); put(shot, scr, x, y); }
    if (flash) box(scr, view, 0xffffff);
    SDL_SetClipRect(scr, NULL);
}
static void draw_explore(void)
{
    char s[160];
    box(scr, (SDL_Rect){0, 0, W, VY}, NIGHT); box(scr, (SDL_Rect){0, VY + VH, W, H - VY - VH}, NIGHT);
    corner(K_INDIETRO);
    text(f24, HAB[hab].name, TX, 17, WHITE, 0, 380);
    int n = count(hab * 6, 6);
    snprintf(s, sizeof s, "Trovati: %d di 6", n);
    text(f18, s, 780, 20, WHITE, 2, 0);
    draw_view();
    for (int i = 0; i < 6; i++) {
        int x = 16 + i * 56, y = 427, a = hab * 6 + i, f = is_found(a), on = n < 6 && i == clue;
        if (is_hover() || on) rbox(x - 1, y - 1, 52, 52, 15, is_hover() ? 0xffffff : SUN);
        rbox(x + 2, y + 2, 46, 46, 12, f ? AIR[hab] : PLUM);
        middle(sized(a, 38, 38, f ? 0 : 0xb79fd4), x + 25, y + 25);
        add(K_SLOT, i, (SDL_Rect){x, y, 50, 50});
    }
    if (n == 6) snprintf(s, sizeof s, "Bravo, li hai trovati tutti! Clicca su un animale per rivederlo.");
    else snprintf(s, sizeof s, "Cerca: %s", A[hab * 6 + clue].clue);
    centred(f16, s, 358, 452, 318, 21, WHITE);
    photo_button(684, 431);
}

/* ---------------------------------------------------------------- the card of an animal */
static void open_card(int i)
{
    fresh = !is_found(i);
    if (trace) { printf("CARD %d\n", i); fflush(stdout); }
    who = i; fact = 0; mode = CARD; hover = -1; toast_end = 0;
    if (fresh) {
        keep.found |= 1ull << i; store_keep(); fatto("animali");
        suono(count(hab * 6, 6) == 6 ? SU_WIN : SU_STAR);
        if (keep.found == ALLFOUND) say("Hai trovato tutti i 36 animali!");
        else if (count(hab * 6, 6) == 6) say("Posto completo: 6 su 6!");
    }
}
static void draw_card(void)
{
    const Animal *a = &A[who];
    static const char *N[3] = {"1", "2", "3"};
    put(bg_plain, scr, 0, 0);
    corner(K_INDIETRO);
    text(f24, fresh ? "Nuovo animale!" : HAB[who / 6].name, TX, 17, fresh ? (SDL_Color){255, 212, 92, 255} : WHITE, 0, 0);
    rbox(20, 68, 380, 280, 24, AIR[who / 6]);
    middle(big_pic(who), 210, 208);
    /* how big: next to a child of ten, or to a hand when the animal is small */
    rbox(20, 360, 380, 108, 24, PANEL);
    int small = a->m < .45f && a->tall ? 1 : a->m < .3f;
    SDL_Surface *g = big_pic(who), *ref = small ? hand : kid;
    double rm = small ? .16 : 1.4, aw = a->tall ? a->m * g->w / g->h : a->m, ah = a->tall ? a->m : a->m * g->h / g->w;
    double k = SDL_min(88 / SDL_max(rm, ah), 190 / (aw + rm * ref->w / ref->h));    /* pixels in a metre */
    static int kept = -1; static SDL_Surface *ks, *rs_;
    if (kept != who) {
        if (ks) { SDL_FreeSurface(ks); SDL_FreeSurface(rs_); }
        rs_ = fit(ref, 200, SDL_max(3, (int)(rm * k + .5))); ks = fit(g, SDL_max(3, (int)(aw * k + .5)), 200); kept = who;
        for (int y = 0; y < ks->h; y++) { Uint32 *o = row(ks, y); for (int x = 0; x < ks->w; x++) o[x] = (o[x] & 0xff000000) | SUN; }
    }
    put(rs_, scr, 34, 458 - rs_->h); put(ks, scr, 34 + rs_->w + 10, 458 - ks->h);
    para(f16, a->size, 256, 372, 136, 20, WHITE, 0);
    text(f13, small ? "vicino a una mano" : "vicino a un bambino", 256, 442, LILAC, 0, 136);
    /* the words */
    rbox(416, 68, 364, 400, 24, PANEL);
    text(f28, a->name, 436, 78, (SDL_Color){255, 212, 92, 255}, 0, 326);
    text(f16, "Mangia:", 436, 128, LILAC, 0, 0);
    int bits_ = a->food ? a->food : 0, x = 506;
    char eats[80] = "di tutto";
    if (bits_) for (int i = 0; i < NFOOD; i++) if (FOOD[i].bit == bits_) { snprintf(eats, sizeof eats, "%s", FOOD[i].name); middle(bite[i], x + 22, 138); x += 52; }
    if (!bits_ && !strcmp(a->file, "pagliaccio")) snprintf(eats, sizeof eats, "alghe e animaletti minuscoli");
    if (!bits_ && !strcmp(a->file, "focaleopardo")) snprintf(eats, sizeof eats, "pinguini, pesci e krill");
    if (*eats >= 'A' && *eats <= 'Z') *eats += 32;
    text(f16, eats, x, 128, WHITE, 0, 770 - x);
    for (int i = 0; i < NFACT; i++) {
        int cx = 460 + i * 58, h = is_hover();
        if (h) disc(scr, cx, 194, 25, 0xffffff);
        disc(scr, cx, 194, 21, i == fact ? SUN : MAUVE);
        text(f20, N[i], cx, 182, i == fact ? DARK : WHITE, 1, 0);
        add(K_FACT, i, (SDL_Rect){cx - 25, 169, 50, 50});
    }
    int y = para(f20, a->fact[fact][0], 436, 236, 324, 26, WHITE, 0);
    para(f18, a->fact[fact][1], 436, y + 8, 324, 28, (SDL_Color){241, 232, 251, 255}, 0);
    if (fact < NFACT - 1) pill(436, 412, 150, 40, "Un’altra!", K_FACT, fact + 1, SUN, DARK);
    photo_button(660, 412);
    draw_toast(610, 12);
}

/* ---------------------------------------------------------------- the camera: only a click on "Foto" saves something in "I miei lavori" */
static void take_photo(void)
{
    char name[120];
    int ok;
    if (mode == CARD) {                         /* the animal alone, on nothing: a sticker for Disegno, Fumetti and Cartoni. One for each animal */
        snprintf(name, sizeof name, "Foto %s.png", A[who].name);
        ok = save_work(big_pic(who), name, "", 0, FOTO_MARK);
    } else {
        SDL_Surface *p = SDL_CreateRGBSurfaceWithFormat(0, W, VH, 24, SDL_PIXELFORMAT_RGB24);
        char word[80];
        int n = nitems;
        if (!p) return;
        clean = 1; draw_view(); clean = 0; nitems = n;
        SDL_BlitSurface(scr, &(SDL_Rect){0, VY, W, VH}, p, NULL);
        snprintf(word, sizeof word, "Foto %s", HAB[hab].file);
        free_name(name, sizeof name, word, "png");
        ok = save_work(p, name, "", 0, FOTO_MARK);
        SDL_FreeSurface(shot);
        SDL_Surface *c = SDL_ConvertSurfaceFormat(p, SDL_PIXELFORMAT_ARGB8888, 0);
        shot = ok && c ? fit(c, 170, 80) : NULL;
        SDL_FreeSurface(c); SDL_FreeSurface(p);
        flash = SDL_GetTicks() + 110;
    }
    suono(ok ? SU_CLICK : SU_BAD);
    if (trace) { printf("PHOTO %d %s\n", ok, name); fflush(stdout); }
    say(ok ? "Foto salvata in I miei lavori" : "Non riesco a salvare la foto");
}

/* ---------------------------------------------------------------- questions. The same seed gives the same round, so it can go on later */
static unsigned rs;
static int rnd(int n) { rs = rs * 1103515245u + 12345u; return (int)((rs >> 16 & 0x7fff) % (unsigned)n); }
static void shuffle(int *v, int n) { for (int i = n - 1; i > 0; i--) { int j = rnd(i + 1), t = v[i]; v[i] = v[j]; v[j] = t; } }
static const char *lower(const char *with) { static char s[80]; snprintf(s, sizeof s, "%s", with); *s = (char)(*s | 32); return s; }
static int past(int i) { return i / 6 == DINOSAURI; }
static void weight(char *s, size_t n, int kg)
{
    if (kg >= 2000) snprintf(s, n, "%d tonnellate", kg / 1000);
    else if (kg >= 1000) snprintf(s, n, "%d.%03d chili", kg / 1000, kg % 1000);
    else snprintf(s, n, kg == 1 ? "1 chilo" : "%d chili", kg);
}
static void place_right(Quest *t, int good, const int *bad, int nbad) { t->n = nbad + 1; t->opt[0] = good; for (int i = 0; i < nbad; i++) t->opt[i + 1] = bad[i]; shuffle(t->opt, t->n); for (int i = 0; i < t->n; i++) if (t->opt[i] == good) t->right = i; }

static void ask_where(Quest *t, int a, int back)
{
    int bad[8], n = 0, h = a / 6;
    if (!back) {                                /* an animal: where does it live? */
        t->prompt = P_ANIMAL; t->subject = a; t->otype = O_HAB;
        for (int i = 0; i < NHAB; i++) if (i != h && !(A[a].notin & B(i))) bad[n++] = i;
        shuffle(bad, n); place_right(t, h, bad, 3);
        snprintf(t->ask, sizeof t->ask, past(a) ? "%s: dove viveva?" : "%s: dove vive?", A[a].name);
    } else {                                    /* a place: who lives there? */
        t->prompt = P_HAB; t->subject = h; t->otype = O_ANIMAL;
        while (n < 3) { int b = rnd(NAN_), no = b / 6 == h || (A[b].notin & B(h)); for (int i = 0; i < n; i++) no |= bad[i] / 6 == b / 6; if (!no) bad[n++] = b; }
        place_right(t, a, bad, 3);
        snprintf(t->ask, sizeof t->ask, "%s", HAB[h].ask);
    }
    snprintf(t->why, sizeof t->why, "%s %s %s.", A[a].with, past(a) ? "viveva" : "vive", HAB[h].in);
}
static void ask_food(Quest *t, int a, int back)
{
    int bad[NAN_], n = 0, f = 0;
    while (FOOD[f].bit != A[a].food) f++;
    if (!back) {
        t->prompt = P_ANIMAL; t->subject = a; t->otype = O_FOOD;
        for (int i = 0; i < NFOOD; i++) if (i != f && !(A[a].also & FOOD[i].bit)) bad[n++] = i;
        shuffle(bad, n); place_right(t, f, bad, SDL_min(3, n));
        snprintf(t->ask, sizeof t->ask, past(a) ? "%s: che cosa mangiava?" : "%s: che cosa mangia?", A[a].name);
    } else {
        t->prompt = P_FOOD; t->subject = f; t->otype = O_ANIMAL;
        for (int i = 0; i < NAN_; i++) if (A[i].food && !((A[i].food | A[i].also) & FOOD[f].bit)) bad[n++] = i;
        shuffle(bad, n); place_right(t, a, bad, 3);
        snprintf(t->ask, sizeof t->ask, "%s", FOOD[f].ask);
    }
    snprintf(t->why, sizeof t->why, "%s", A[a].eat);
}
static void ask_track(Quest *t, int k)
{
    int bad[3], n = 0;
    t->prompt = P_TRACK; t->subject = k; t->otype = O_ANIMAL;
    while (n < 2) { int b = TRACK[rnd(NTRACK)].who; if (b == TRACK[k].who || b == TRACK[k].not1 || b == TRACK[k].not2 || (n && b == bad[0])) continue; bad[n++] = b; }
    place_right(t, TRACK[k].who, bad, 2);
    snprintf(t->ask, sizeof t->ask, "Chi ha lasciato queste impronte?");
    snprintf(t->why, sizeof t->why, "%s", TRACK[k].why);
}
static void ask_weight(Quest *t, int k)
{
    int v[3];
    char s[60];
    for (;;) {                                  /* each at least twice as heavy as the one before */
        for (int i = 0; i < 3; i++) do v[i] = rnd(NAN_); while (!A[v[i]].kg);
        for (int i = 0; i < 2; i++) for (int j = 0; j < 2 - i; j++) if (A[v[j]].kg > A[v[j + 1]].kg) { int x = v[j]; v[j] = v[j + 1]; v[j + 1] = x; }
        if (A[v[1]].kg >= 2 * A[v[0]].kg && A[v[2]].kg >= 2 * A[v[1]].kg) break;
    }
    t->least = k % 3 == 2;
    int g = t->least ? v[0] : v[2], bad[2] = {v[1], t->least ? v[2] : v[0]};
    t->prompt = P_NONE; t->otype = O_ANIMAL;
    place_right(t, g, bad, 2);
    snprintf(t->ask, sizeof t->ask, t->least ? "Chi è il più leggero?" : "Chi è il più pesante?");
    weight(s, sizeof s, A[g].kg);
    snprintf(t->why, sizeof t->why, "%s %s circa %s.", A[g].with, past(g) ? "pesava" : "pesa", s);
}
static void ask_who(Quest *t, int k, int a)
{
    int bad[3], n = 0;
    t->subject = a;
    t->prompt = k % 2 ? P_SKIN : P_SHADOW;
    t->otype = k < 4 ? O_ANIMAL : O_NAME;       /* later only the names */
    while (n < 3) { int b = rnd(NAN_), no = b == a; for (int i = 0; i < n; i++) no |= bad[i] == b; if (!no) bad[n++] = b; }
    place_right(t, a, bad, 3);
    snprintf(t->ask, sizeof t->ask, t->prompt == P_SKIN ? "Guardalo da vicino: chi è?" : "Di chi è questa ombra?");
    snprintf(t->why, sizeof t->why, "Sì, è %s!", lower(A[a].with));
}
static void ask_chain(Quest *t, int k)
{
    t->subject = k; t->otype = O_THING; t->n = CHAIN[k].n; t->right = -1;
    for (int i = 0; i < t->n; i++) t->opt[i] = i;
    do shuffle(t->opt, t->n); while (t->opt[0] == 0);
    memcpy(t->who, CHAIN[k].who, sizeof t->who);
    snprintf(t->ask, sizeof t->ask, "Chi viene mangiato per primo?");
    snprintf(t->why, sizeof t->why, "%s", CHAIN[k].say);
}
/* ---- the levels above Facile */
static void text_answers(Quest *t, const char *const *all, int good, int half, int n)      /* up to four of the n texts; those in half would be half right */
{
    int bad[12], k = 0;
    for (int i = 0; i < n; i++) if (i != good && !(half >> i & 1)) bad[k++] = i;
    shuffle(bad, k); place_right(t, good, bad, SDL_min(3, k));
    t->otype = O_TEXT;
    for (int i = 0; i < t->n; i++) t->txt[i] = all[t->opt[i]];
}
static void ask_ready(Quest *t, const Ready *r)
{
    text_answers(t, r->a, 0, 0, 4);
    t->prompt = r->who < 0 ? P_SAY : P_ANIMAL; t->subject = r->who; t->say = r->ask;
    snprintf(t->ask, sizeof t->ask, "%s", r->who < 0 ? "Pensaci bene." : r->ask);
    snprintf(t->why, sizeof t->why, "%s", r->why);
}
static void ask_stranger(Quest *t, int a)       /* three live there, one does not */
{
    int h, v[6], bad[3], tries = 0, wet = a / 6 == MARE || a / 6 == GHIACCI;
    do h = rnd(DINOSAURI); while (h == a / 6 || A[a].notin & B(h) || (tries++ < 60 && wet != (h == MARE || h == GHIACCI)));       /* water with water, land with land */
    for (int i = 0; i < 6; i++) v[i] = h * 6 + i;
    shuffle(v, 6); memcpy(bad, v, sizeof bad);
    t->prompt = P_HAB; t->subject = h; t->otype = O_ANIMAL;
    place_right(t, a, bad, 3);
    snprintf(t->ask, sizeof t->ask, "Chi NON vive %s?", HAB[h].in);
    snprintf(t->why, sizeof t->why, "%s vive %s.", A[a].with, HAB[a / 6].in);
}
static void ask_continent(Quest *t, int a)
{
    text_answers(t, CONT, MORE[a].cont, MORE[a].half, NCONT);
    t->prompt = P_ANIMAL; t->subject = a;
    snprintf(t->ask, sizeof t->ask, past(a) ? "%s: dove si trovano i suoi fossili?" : "%s: dove vive in natura?", A[a].name);
    if (past(a)) snprintf(t->why, sizeof t->why, "I suoi fossili si trovano %s.", INCONT[MORE[a].cont]);
    else snprintf(t->why, sizeof t->why, "%s vive %s.", A[a].with, INCONT[MORE[a].cont]);
}
static void ask_diet(Quest *t, int a)
{
    text_answers(t, DIET, MORE[a].diet, MORE[a].diet == INSETTIVORO ? B(CARNIVORO) : 0, NDIET);
    t->prompt = P_ANIMAL; t->subject = a;
    snprintf(t->ask, sizeof t->ask, "%s: erbivoro, carnivoro o altro?", A[a].name);
    snprintf(t->why, sizeof t->why, "%s %s", A[a].with, (past(a) ? DIETWAS : DIETWHY)[MORE[a].diet]);
}
static void ask_track_more(Quest *t, int k, int words)
{
    int bad[3], n = 0;
    while (n < 3) { int b = rnd(NTRACK), no = b == k; int w = TRACK[b].who; for (int i = 0; i < n; i++) no |= bad[i] == w; if (!words) no |= w == TRACK[k].not1 || w == TRACK[k].not2; if (!no) bad[n++] = w; }
    t->prompt = words ? P_SAY : P_TRACK; t->subject = k; t->say = TRACKSAY[k]; t->otype = O_ANIMAL;
    place_right(t, TRACK[k].who, bad, 3);
    snprintf(t->ask, sizeof t->ask, words ? "Di chi sono queste impronte?" : "Chi ha lasciato queste impronte?");
    snprintf(t->why, sizeof t->why, "%s", TRACK[k].why);
}
static void ask_foot(Quest *t, int k)
{
    int a = TRACK[STEP[k].track].who;
    text_answers(t, FOOT, STEP[k].foot, STEP[k].half, NFOOT);
    t->prompt = P_TRACK; t->subject = STEP[k].track;
    snprintf(t->ask, sizeof t->ask, "%s: come %s il piede?", A[a].name, past(a) ? "appoggiava" : "appoggia");
    snprintf(t->why, sizeof t->why, "%s", FOOTWHY[STEP[k].foot]);
}
static void four_weights(int v[4])              /* from the lightest, each at least one and a half times the one before */
{
    for (int ok = 0; !ok; ) {
        for (int i = 0; i < 4; i++) do v[i] = rnd(NAN_); while (!A[v[i]].kg);
        for (int i = 0; i < 3; i++) for (int j = 0; j < 3 - i; j++) if (A[v[j]].kg > A[v[j + 1]].kg) { int x = v[j]; v[j] = v[j + 1]; v[j + 1] = x; }
        ok = 1;
        for (int i = 0; i < 3; i++) ok &= A[v[i + 1]].kg * 2 >= A[v[i]].kg * 3;
    }
}
static void ask_four(Quest *t, int k)
{
    int v[4], bad[3], n = 0;
    char s[60];
    four_weights(v);
    t->least = k % 3 == 2;
    int g = t->least ? v[0] : v[3];
    for (int i = 0; i < 4; i++) if (v[i] != g) bad[n++] = v[i];
    t->prompt = P_NONE; t->otype = O_ANIMAL;
    place_right(t, g, bad, 3);
    snprintf(t->ask, sizeof t->ask, t->least ? "Chi è il più leggero?" : "Chi è il più pesante?");
    weight(s, sizeof s, A[g].kg);
    snprintf(t->why, sizeof t->why, "%s %s circa %s.", A[g].with, past(g) ? "pesava" : "pesa", s);
}
static void number(char *s, size_t n, int v) { if (v >= 1000000) snprintf(s, n, "%d.%03d.%03d", v / 1000000, v / 1000 % 1000, v % 1000); else if (v >= 1000) snprintf(s, n, "%d.%03d", v / 1000, v % 1000); else snprintf(s, n, "%d", v); }
static int rounded(double v) { int p = 1; while (v / p >= 100) p *= 10; return (int)(v / p + .5) * p; }       /* two digits that count */
static void ask_order(Quest *t)
{
    char z[24];
    four_weights(t->who);
    t->otype = O_THING; t->n = 4; t->right = -1;
    for (int i = 0; i < 4; i++) t->opt[i] = i;
    do shuffle(t->opt, 4); while (t->opt[0] == 0);
    snprintf(t->ask, sizeof t->ask, "Dal più leggero al più pesante: chi è il primo?");
    number(z, sizeof z, rounded((double)A[t->who[3]].kg / A[t->who[0]].kg));
    snprintf(t->why, sizeof t->why, "L’ultimo pesa circa %s volte il primo.", z);
}
static void ask_times(Quest *t)
{
    int a, b, c[4], bad[4], n = 0, good;
    char x[60], y[60], z[24], u[24], w[24];
    double k;
    do { a = rnd(NAN_); b = rnd(NAN_); k = A[b].kg ? (double)A[a].kg / A[b].kg : 0; } while (k < 3 || k > 3000);
    good = rounded(k);
    c[0] = rounded(k * 10); c[1] = rounded(k / 10); c[2] = rounded(k * 3); c[3] = rounded(k / 3);
    for (int i = 0; i < 4; i++) if (c[i] >= 2 && c[i] != good) bad[n++] = c[i];
    shuffle(bad, n); place_right(t, good, bad, SDL_min(3, n));
    t->prompt = P_ANIMAL; t->subject = a; t->otype = O_TEXT;
    for (int i = 0; i < t->n; i++) { number(z, sizeof z, t->opt[i]); snprintf(t->num[i], sizeof t->num[i], "Circa %.12s volte", z); t->txt[i] = t->num[i]; }
    weight(x, sizeof x, A[a].kg); weight(y, sizeof y, A[b].kg);
    snprintf(t->ask, sizeof t->ask, "%s: circa %s. %s: circa %s. Quante volte pesa di più?", A[a].name, x, A[b].name, y);
    number(z, sizeof z, A[a].kg); number(u, sizeof u, A[b].kg); number(w, sizeof w, good);
    snprintf(t->why, sizeof t->why, "%s chili diviso %s fa circa %s.", z, u, w);
}
static void ask_clue(Quest *t, int a, int science)      /* a fact, or the scientific name: who is it? */
{
    int bad[3], n = 0;
    for (int tries = 0; n < 3; tries++) {       /* the others are near: the same place, or the same group */
        int b = rnd(NAN_), no = b == a;
        for (int i = 0; i < n; i++) no |= bad[i] == b;
        if (tries < 200) no |= science ? MORE[b].cls != MORE[a].cls : b / 6 != a / 6;
        if (science) no |= past(b);
        if (!no) bad[n++] = b;
    }
    t->prompt = P_SAY; t->subject = a; t->otype = O_ANIMAL; t->say = science ? MORE[a].sci : A[a].fact[MORE[a].clue][1];
    place_right(t, a, bad, 3);
    snprintf(t->ask, sizeof t->ask, science ? "A chi appartiene questo nome scientifico?" : "Chi è?");
    if (science) snprintf(t->why, sizeof t->why, "Sì: %s è %s.", MORE[a].sci, lower(A[a].with)); else snprintf(t->why, sizeof t->why, "Sì, è %s!", lower(A[a].with));
}
static void ask_class(Quest *t, int a)
{
    text_answers(t, CLASS, MORE[a].cls, a == 32 ? B(UCCELLO) : 0, NCLASS);      /* birds come from dinosaurs like the velociraptor */
    t->prompt = P_ANIMAL; t->subject = a;
    snprintf(t->ask, sizeof t->ask, "%s: a quale gruppo appartiene?", A[a].name);
    if (past(a)) snprintf(t->why, sizeof t->why, "%s era un rettile, anche se diverso da quelli di oggi.", A[a].with);
    else snprintf(t->why, sizeof t->why, "%s %s", A[a].with, CLASSWHY[MORE[a].cls]);
}
static void ask_role(Quest *t, int k)
{
    static const char *R[4] = {"il produttore", "il consumatore primario", "il consumatore secondario", "il consumatore terziario"};
    static const char *Y[4] = {"Il produttore si fabbrica il cibo con la luce: lo fanno le piante e le alghe.", "Il consumatore primario mangia il produttore.",
        "Il consumatore secondario mangia il consumatore primario.", "Il consumatore terziario mangia il consumatore secondario."};
    int bad[3], n = 0, c = CHAIN[k].n, role = rnd(c);
    for (int i = 0; i < c; i++) if (i != role) bad[n++] = CHAIN[k].who[i];
    t->prompt = P_CHAIN; t->subject = k; t->otype = O_LINK;
    place_right(t, CHAIN[k].who[role], bad, n);
    snprintf(t->ask, sizeof t->ask, "In questa catena, chi è %s?", R[role]);
    snprintf(t->why, sizeof t->why, "%s", Y[role]);
}
/* NQ of the animals in v, at most cap[kind] of each kind */
static void pick(int *v, int n, int cap_all, const int *cap, int what)
{
    int used[12] = {0}, out[NQ], k = 0;
    for (int i = 0; i < n && k < NQ; i++) {
        int a = v[i], c = what == 0 ? MORE[a].cont : what == 1 ? MORE[a].diet : MORE[a].cls;
        if (c < 0 || used[c] >= (cap ? cap[c] : cap_all)) continue;
        used[c]++; out[k++] = a;
    }
    memcpy(v, out, sizeof *out * (size_t)k);
    shuffle(v, k);
}
static void make_harder(int *v, int n)
{
    static const int DIETCAP[NDIET] = {3, 3, 1, 1};
    const Ready *ready = game == G_WHERE ? WHERE4 : game == G_FOOD ? (keep.level == DIFFICILE ? EAT3 : EAT4) : BALANCE;
    int w[NAN_], lv = keep.level, nw = game == G_TRACK ? (lv == ESPERTO ? NSTEP : NTRACK) : game == G_CHAIN ? (lv == MEDIO ? NCHAIN - NSHORT : lv == DIFFICILE ? NROLE : NBALANCE) : game == G_WHERE ? NWHERE : lv == DIFFICILE ? NEAT : NWORD;
    for (int i = 0; i < nw; i++) w[i] = i;
    shuffle(w, nw);
    if (game == G_WHERE && lv == MEDIO) { int k = 0; for (int i = 0; i < n; i++) if (!past(v[i])) v[k++] = v[i]; }
    if (game == G_WHERE && lv == DIFFICILE) pick(v, n, 2, NULL, 0);
    if (game == G_FOOD && lv == MEDIO) pick(v, n, 0, DIETCAP, 1);
    if (game == G_WHO && lv == DIFFICILE) pick(v, n, 2, NULL, 2);
    if (game == G_WHO && lv == ESPERTO) { int k = 0; for (int i = 0; i < n; i++) if (MORE[v[i]].sci) v[k++] = v[i]; }
    for (int i = 0; i < NQ; i++) {
        Quest *t = &quest[i];
        switch (game) {
        case G_WHERE: if (lv == MEDIO) ask_stranger(t, v[i]); else if (lv == DIFFICILE) ask_continent(t, v[i]); else ask_ready(t, &ready[w[i]]); break;
        case G_FOOD: if (lv == MEDIO) ask_diet(t, v[i]); else ask_ready(t, &ready[w[i]]); break;
        case G_TRACK: if (lv == ESPERTO) ask_foot(t, w[i]); else ask_track_more(t, w[i], lv == DIFFICILE); break;
        case G_WEIGHT: if (lv == MEDIO) ask_four(t, i); else if (lv == DIFFICILE) ask_order(t); else ask_times(t); break;
        case G_WHO: if (lv == DIFFICILE) ask_class(t, v[i]); else ask_clue(t, v[i], lv == ESPERTO); break;
        default: if (lv == MEDIO) ask_chain(t, NSHORT + w[i]); else if (lv == DIFFICILE) ask_role(t, ROLE[w[i]]); else ask_ready(t, &ready[w[i]]);
        }
    }
}
static void make_round(void)
{
    int v[NAN_], w[NAN_], n = 0;
    rs = keep.seed[RUN];
    memset(quest, 0, sizeof quest);
    for (int i = 0; i < NAN_; i++) if (game != G_FOOD || keep.level || A[i].food) v[n++] = i;
    shuffle(v, n);
    if (keep.level) { make_harder(v, n); return; }
    for (int i = 0; i < NAN_; i++) w[i] = i;
    if (game == G_TRACK) shuffle(w, NTRACK);
    if (game == G_CHAIN) { shuffle(w, NSHORT); w[7] = NSHORT + rnd(NCHAIN - NSHORT); }       /* a longer one at the end */
    if (game == G_WHO) shuffle(w, NSKIN);
    for (int i = 0; i < NQ; i++) {
        Quest *t = &quest[i];
        if (game == G_WHERE) ask_where(t, v[i], i % 2);
        else if (game == G_FOOD) ask_food(t, v[i], i % 2);
        else if (game == G_TRACK) ask_track(t, w[i]);
        else if (game == G_WEIGHT) { int again; do { ask_weight(t, i); again = 0; for (int j = 0; j < i; j++) again |= quest[j].opt[quest[j].right] == t->opt[t->right]; } while (again && rnd(20)); }
        else if (game == G_WHO) { int a = i % 2 ? SKIN[w[i]] : v[i + 10]; for (int j = 10; !(i % 2); j++) { int same = 0; a = v[(i + j) % NAN_]; for (int u = 0; u < NQ; u++) same |= (u % 2 && SKIN[w[u]] == a) || (u < i && quest[u].subject == a); if (!same) break; } ask_who(t, i, a); }
        else ask_chain(t, w[i]);
    }
}
static void ready_question(void) { q = &quest[keep.idx[RUN]]; gone = answered = step = 0; *note = 0; hover = -1; toast_end = 0;
    if (trace) { printf("ASK"); if (q->otype == O_THING) for (int s = 0; s < q->n; s++) { for (int o = 0; o < q->n; o++) if (q->opt[o] == s) printf(" %d", o + 1); } else printf(" %d", q->right + 1); puts(""); fflush(stdout); }
}
static void begin(int g)
{
    game = g; mode = QUIZ;
    if (!keep.on[RUN]) { keep.on[RUN] = 1; keep.idx[RUN] = keep.good[RUN] = keep.missed[RUN] = 0; keep.seed[RUN] = (Uint32)rand() ^ (Uint32)rand() << 12; store_keep(); }
    make_round(); ready_question();
}
static void next_question(void)
{
    if (keep.idx[RUN] < NQ - 1) { keep.idx[RUN]++; keep.missed[RUN] = 0; store_keep(); ready_question(); return; }
    int g = keep.good[RUN];
    before = keep.stars[RUN]; newstars = g == NQ ? 3 : g >= 6 ? 2 : g >= 3 ? 1 : 0;
    keep.stars[RUN] = (Uint8)SDL_max(before, newstars); keep.on[RUN] = 0; store_keep(); ripasso_salva(); fatto_bene("animali", keep.level >= 2 && newstars >= 2);
    if (!leaving) suono(newstars ? SU_WIN : SU_GOOD);
    if (trace) { printf("END %d good %d stars %d\n", game, g, newstars); fflush(stdout); }
    mode = END; hover = -1;
}
/* the question goes to the Ripasso: a missed one comes back on other days (ripasso.h). The chains only count for the day. */
static void remember(int good)
{
    char key[24], p[40] = "", s[330];
    const char *a = NULL, *no[3] = {NULL, NULL, NULL};
    int n = 0, words = q->otype == O_TEXT, who = words || q->otype == O_ANIMAL || q->otype == O_NAME;
    unsigned h = 5381;
    snprintf(s, sizeof s, "%s", q->ask);
    if (q->prompt == P_ANIMAL) snprintf(p, sizeof p, "animali_g_%s", A[q->subject].file);
    else if (q->prompt == P_TRACK) snprintf(p, sizeof p, "animali_orma_%s", A[TRACK[q->subject].who].file);
    else if (q->prompt == P_SKIN) snprintf(p, sizeof p, "animali_pelle_%s", A[q->subject].file);
    else if (q->prompt == P_SHADOW) who = 0;
    else if (q->prompt == P_SAY) snprintf(s, sizeof s, words ? "%s" : "%s Chi è?", q->say);
    if (strlen(s) > 190) who = 0;
    if (strlen(s) > 76) *p = 0;                 /* many words: they need the whole page */
    for (int i = 0; who && i < q->n; i++) { const char *t = words ? q->txt[i] : A[q->opt[i]].name; if (i == q->right) a = t; else if (n < 3) no[n++] = t; }
    for (const char *c = s; *c; c++) h = h * 33 + (unsigned char)*c;
    for (const char *c = a; c && *c; c++) h = h * 33 + (unsigned char)*c;
    snprintf(key, sizeof key, "q%08x", h);
    ripasso("animali", key, good, R_SCELTA, p, a ? s : NULL, a, no[0], no[1], no[2]);
}
/* leaving before "Avanti" goes on to the next question (back(), SDL_QUIT), so an answer never counts twice */
static void solved(void)
{
    answered = 1; hover = -1; suono(SU_GOOD);
    if (!keep.missed[RUN]) { keep.good[RUN]++; remember(1); }
    snprintf(note, sizeof note, "%s", q->why);
    if (trace) { printf("RIGHT %d/%d good %d\n", game, keep.idx[RUN], keep.good[RUN]); fflush(stdout); }
}
static void wrong(int o)
{
    gone |= 1 << o; hover = -1; suono(SU_BAD);
    if (!keep.missed[RUN]) { keep.missed[RUN] = 1; store_keep(); remember(0); }
}
static const char *chain_name(int k) { return k >= 100 ? THING[k - 100].name : A[k].name; }
static void choose(int o)
{
    char s[60];
    if (answered || o < 0 || o >= q->n || gone >> o & 1) return;
    if (q->otype == O_THING) {                  /* the next one of the chain */
        if (q->opt[o] == step) {
            gone |= 1 << o; hover = -1; *note = 0;
            if (++step == q->n) solved(); else suono(SU_POP);
        } else { suono(SU_BAD); snprintf(note, sizeof note, game == G_WEIGHT ? "%s? Non ancora: qualcuno pesa di meno!" : "%s? Non ancora: mangia un altro di questi!", chain_name(q->who[q->opt[o]])); if (!keep.missed[RUN]) { keep.missed[RUN] = 1; store_keep(); remember(0); } }
        return;
    }
    if (o == q->right) { solved(); return; }
    int v = q->opt[o];
    wrong(o);
    if (q->otype == O_TEXT || q->otype == O_LINK) snprintf(note, sizeof note, "Non è questa. Riprova!");
    else if (game == G_WHERE && keep.level) snprintf(note, sizeof note, "%s vive proprio %s. Riprova!", A[v].with, HAB[q->subject].in);
    else if (game == G_WHERE) snprintf(note, sizeof note, "%s non %s %s. Riprova!", A[q->prompt == P_HAB ? v : q->subject].with, past(q->prompt == P_HAB ? v : q->subject) ? "viveva" : "vive", HAB[q->prompt == P_HAB ? q->subject : v].in);
    else if (game == G_WEIGHT) { weight(s, sizeof s, A[v].kg); snprintf(note, sizeof note, "%s %s circa %s. Riprova!", A[v].with, past(v) ? "pesava" : "pesa", s); }
    else if (q->otype == O_FOOD) snprintf(note, sizeof note, "%s? No. Riprova!", FOOD[v].name);
    else if (game == G_FOOD) snprintf(note, sizeof note, "No. %s Riprova!", A[v].eat);
    else snprintf(note, sizeof note, "No, non è %s. Riprova!", lower(A[v].with));
}

/* ---------------------------------------------------------------- the screens of the games */
static SDL_Surface *link_pic(int k, int w, int h) { return k >= 100 ? thing[k - 100] : sized(k, w, h, 0); }
static void option(int i, int x, int y, int w, int h)
{
    int v = q->opt[i], off = gone >> i & 1, ok = answered && i == q->right, live = !answered && !off;
    char s[60];
    if (q->otype == O_LINK) v = 0;
    if (live && is_hover()) ring(x, y, w, h, 20, SUN);
    if (ok) ring(x, y, w, h, 20, 0x5fd38a);
    rbox(x, y, w, h, 20, off ? 0x4a2366 : 0xf1e8fb);
    if (q->otype == O_TEXT) { centred(f18, q->txt[i], x + 10, y + h / 2, w - 20, 24, off ? LILAC : DARK); if (live) add(K_OPT, i, (SDL_Rect){x, y, w, h}); return; }
    if (q->otype != O_NAME) {
        SDL_Surface *p = q->otype == O_LINK ? link_pic(q->opt[i], w - 24, h - 52) : q->otype == O_HAB ? empty[v] : q->otype == O_FOOD ? food[v] : sized(v, w - 24, h - 52, 0);
        SDL_SetSurfaceAlphaMod(p, off ? 70 : 255);
        if (q->otype == O_HAB) { SDL_Surface *t = p; static SDL_Surface *mini[NHAB]; if (!mini[v]) mini[v] = fit(t, 160, 82); SDL_SetSurfaceAlphaMod(mini[v], off ? 70 : 255); middle(mini[v], x + w / 2, y + 10 + mini[v]->h / 2); SDL_SetSurfaceAlphaMod(t, 255); }
        else middle(p, x + w / 2, y + (h - 34) / 2 + 2);
        SDL_SetSurfaceAlphaMod(p, 255);
    }
    const char *n = q->otype == O_LINK ? chain_name(q->opt[i]) : q->otype == O_HAB ? HAB[v].name : q->otype == O_FOOD ? FOOD[v].name : A[v].name;
    if (q->otype == O_NAME) centred(f18, n, x + 6, y + h / 2, w - 12, 24, off ? LILAC : DARK);
    else if (game == G_WEIGHT && (answered || off)) { weight(s, sizeof s, A[v].kg); text(f15, n, x + w / 2, y + h - 46, off ? LILAC : DARK, 1, w - 10); text(f16, s, x + w / 2, y + h - 25, off ? LILAC : DARK, 1, w - 10); }
    else centred(f15, n, x + 6, y + h - 21, w - 12, 17, off ? LILAC : DARK);
    if (live) add(K_OPT, i, (SDL_Rect){x, y, w, h});
}
static void chain_pic(int k, int cx, int cy, int w, int h) { middle(link_pic(k, w, h), cx, cy); }
static void draw_chain(void)
{
    const int n = q->n, w = 160, gap = 28, x0 = (W - n * w - (n - 1) * gap) / 2;
    for (int i = 0; i < n; i++) {
        int x = x0 + i * (w + gap), y = 116, off = gone >> i & 1, k = q->who[q->opt[i]];
        if (off) { rbox(x, y, w, 146, 20, 0x431a61); continue; }
        if (is_hover()) ring(x, y, w, 146, 20, SUN);
        rbox(x, y, w, 146, 20, 0xf1e8fb);
        chain_pic(k, x + w / 2, y + 56, w - 20, 92);
        centred(f15, chain_name(k), x + 6, y + 124, w - 12, 17, DARK);
        add(K_OPT, i, (SDL_Rect){x, y, w, 146});
    }
    for (int i = 0; i < n; i++) {               /* the places to fill, with an arrow to the one that eats */
        int x = x0 + i * (w + gap), y = 316;
        rbox(x, y, w, 146, 20, i < step ? 0xf1e8fb : i == step ? MAUVE : PANEL);
        if (i < step && game == G_WEIGHT) {
            char g[60];
            int k = q->who[i];
            weight(g, sizeof g, A[k].kg);
            chain_pic(k, x + w / 2, y + 50, w - 20, 84); text(f15, A[k].name, x + w / 2, y + 98, DARK, 1, w - 10); text(f16, g, x + w / 2, y + 118, DARK, 1, w - 10);
        } else if (i < step) { int k = q->who[i]; chain_pic(k, x + w / 2, y + 56, w - 20, 92); centred(f15, chain_name(k), x + 6, y + 124, w - 12, 17, DARK); }
        else { char s[12]; snprintf(s, sizeof s, "%d", i + 1); text(f28, s, x + w / 2, y + 54, WHITE, 1, 0); }
        if (i) for (int d = -9; d <= 9; d++) box(scr, (SDL_Rect){x - gap + 4 + (9 - abs(d)), y + 73 + d, abs(d) < 4 ? 10 : 8, 1}, SUN);
    }
}
static void draw_quiz(void)
{
    put(bg_plain, scr, 0, 0);
    corner(K_INDIETRO);
    { int w; text(f24, GAME[game].name, TX, 17, WHITE, 0, 380); TTF_SizeUTF8(f24, GAME[game].name, &w, NULL); text(f16, LNAME[keep.level], TX + w + 14, 24, LILAC, 0, 0); }
    for (int i = 0; i < NQ; i++) disc(scr, 606 + i * 23, 31.5, i == keep.idx[RUN] ? 8 : 6, i < keep.idx[RUN] + answered ? SUN : i == keep.idx[RUN] ? 0xffffff : MAUVE);
    int chain = q->otype == O_THING, big_opt = q->prompt == P_NONE;
    if (*note && (answered || !chain)) centred(f18, note, 30, 88, answered && chain ? 560 : 740, 23, answered ? (SDL_Color){255, 212, 92, 255} : (SDL_Color){255, 190, 170, 255});
    else { int w; TTF_SizeUTF8(f20, q->ask, &w, NULL); if (w <= 760) text(f20, q->ask, W / 2, 74, WHITE, 1, 0); else centred(f18, q->ask, 30, 87, 740, 23, WHITE); }
    if (chain) {
        draw_chain();
        if (*note && !answered) text(f16, note, W / 2, 278, (SDL_Color){255, 190, 170, 255}, 1, 760);
        else if (!answered) text(f15, game == G_WEIGHT ? "Cliccali uno alla volta, dal più leggero." : "La freccia vuol dire: viene mangiato da…", W / 2, 278, LILAC, 1, 0);
        if (answered) pill(620, 68, 150, 44, "Avanti", K_NEXT, 0, SUN, DARK);
        return;
    }
    if (!big_opt) {
        int w = q->prompt == P_CHAIN ? 560 : 360, x = q->prompt == P_CHAIN ? 30 : (W - w) / 2, y = 112;
        if (q->prompt == P_TRACK) { char s[80]; static int kept = -1; static SDL_Surface *p; if (kept != q->subject) { if (p) SDL_FreeSurface(p); snprintf(s, sizeof s, "animali_orma_%s", A[TRACK[q->subject].who].file); p = pic(s); kept = q->subject; } put(p, scr, x, y); }
        else {
            rbox(x, y, w, 176, 24, 0xf1e8fb);
            if (q->prompt == P_SAY) {
                TTF_Font *f = game == G_WHO && keep.level == ESPERTO ? f28 : f20;
                int lh = f == f28 ? 34 : 27, n = para(f, q->say, 0, -9000, w - 40, lh, DARK, 0) + 9000;
                para(f, q->say, x + 20, y + 88 - n / 2, w - 40, lh, DARK, 1);
            } else if (q->prompt == P_CHAIN) {
                int n = CHAIN[q->subject].n, cw = (w - 20) / n;
                for (int i = 0; i < n; i++) {
                    int cx = x + 10 + cw * i + cw / 2, k = CHAIN[q->subject].who[i];
                    SDL_Surface *p = link_pic(k, cw - 34, 90);
                    if (p->w > cw - 30) { static SDL_Surface *less[NTHING]; if (!less[k - 100]) less[k - 100] = fit(p, 100, 90); p = less[k - 100]; }
                    middle(p, cx, y + 70); centred(f15, chain_name(k), cx - cw / 2 + 4, y + 142, cw - 8, 17, DARK);
                    if (i) for (int d = -9; d <= 9; d++) box(scr, (SDL_Rect){cx - cw / 2 - 5 + (9 - abs(d)), y + 70 + d, 6, 1}, MAUVE);
                }
            } else if (q->prompt == P_ANIMAL || (q->prompt >= P_SHADOW && q->prompt <= P_SKIN && answered)) middle(sized(q->subject, 330, 160, 0), W / 2, y + 88);
            else if (q->prompt == P_SHADOW) middle(sized(q->subject, 330, 160, NIGHT), W / 2, y + 88);
            else if (q->prompt == P_SKIN) { char s[80]; static int kept = -1; static SDL_Surface *p; if (kept != q->subject) { if (p) SDL_FreeSurface(p); snprintf(s, sizeof s, "animali_pelle_%s", A[q->subject].file); p = pic(s); kept = q->subject; } SDL_BlitSurface(p, &(SDL_Rect){0, 8, 330, 156}, scr, &(SDL_Rect){x + 15, y + 10, 0, 0}); }
            else if (q->prompt == P_HAB) middle(empty[q->subject], W / 2, y + 88);
            else middle(food[q->subject], W / 2, y + 88);
        }
    }
    if (q->otype == O_TEXT) for (int i = 0; i < q->n; i++) option(i, 30 + i % 2 * 378, 304 + i / 2 * 84, 362, 70);
    else {
    int n = q->n, w = big_opt ? (q->n == 4 ? 178 : 240) : n == 4 ? 178 : 220, h = big_opt ? 230 : 156, gap = n == 4 ? 14 : 20, x0 = (W - n * w - (n - 1) * gap) / 2, y = big_opt ? 130 : 308;
    for (int i = 0; i < n; i++) option(i, x0 + i * (w + gap), y, w, h);
    }
    if (answered) { if (big_opt) pill(325, 396, 150, 48, "Avanti", K_NEXT, 0, SUN, DARK); else pill(610, 176, 150, 48, "Avanti", K_NEXT, 0, SUN, DARK); }
}
static int harder(void) { return newstars == 3 && keep.level < NLEV - 1; }
static void draw_end(void)
{
    static const char *T[4] = {"Bella partita!", "Bravo!", "Bravissimo!", "Perfetto!"};
    char s[80];
    put(bg_plain, scr, 0, 0);
    corner(K_INDIETRO);
    snprintf(s, sizeof s, "%s  %s", GAME[game].name, LNAME[keep.level]); text(f24, s, TX, 17, WHITE, 0, 560);
    rbox(180, 90, 440, 290, 30, PANEL);
    text(f28, T[newstars], W / 2, 116, (SDL_Color){255, 212, 92, 255}, 1, 0);
    for (int i = 0; i < 3; i++) { static SDL_Surface *b[2]; if (!b[0]) { b[0] = pic("pizzeria_stellona0"); b[1] = pic("pizzeria_stellona1"); } middle(b[i < newstars], W / 2 + (i - 1) * 90, 212); }
    snprintf(s, sizeof s, "%d giuste su %d al primo colpo", keep.good[RUN], NQ);
    text(f18, s, W / 2, 278, WHITE, 1, 0);
    text(f16, newstars == 3 ? "Conosci gli animali come un esploratore." : newstars > before ? "Hai vinto delle stelle nuove!" : "Gioca ancora per vincere più stelle.", W / 2, 316, LILAC, 1, 0);
    if (harder()) {
        snprintf(s, sizeof s, "Prova: %s", LNAME[keep.level + 1]);
        pill(105, 404, 190, 48, "Altri giochi", K_OTHER, 0, 0xffffff, DARK); pill(305, 404, 190, 48, "Gioca ancora", K_AGAIN, 0, 0xffffff, DARK); pill(505, 404, 190, 48, s, K_HARDER, 0, SUN, DARK);
    } else { pill(200, 404, 190, 48, "Altri giochi", K_OTHER, 0, 0xffffff, DARK); pill(410, 404, 190, 48, "Gioca ancora", K_AGAIN, 0, SUN, DARK); }
}
static void draw_games(void)
{
    put(bg_plain, scr, 0, 0);
    corner(K_INDIETRO);
    text(f28, "Giochi", TX, 14, WHITE, 0, 0);
    for (int l = 0; l < NLEV; l++) pill(86 + l * 160, 68, 148, 40, LNAME[l], K_LEVEL, l, l == keep.level ? SUN : MAUVE, l == keep.level ? DARK : WHITE);
    for (int i = 0; i < NGAME; i++) {
        int x = 22 + i % 3 * 256, y = 122 + i / 3 * 178, k = keep.level * NGAME + i, on = keep.on[k] && keep.idx[k] + keep.missed[k];
        if (is_hover()) ring(x, y, 244, 166, 22, SUN);
        rbox(x, y, 244, 166, 22, PANEL);
        middle(gicon[i], x + 122, y + 46);
        text(f18, GAME[i].name, x + 122, y + 87, WHITE, 1, 230);
        text(f15, on ? "continua la partita" : GAME[i].what[keep.level], x + 122, y + 110, on ? (SDL_Color){255, 212, 92, 255} : LILAC, 1, 230);
        stars_at(keep.stars[k], x + 122 - 28 - star[0]->w / 2, y + 132, 28);
        add(K_GAME, i, (SDL_Rect){x, y, 244, 166});
    }
}
static void draw_menu(void)
{
    char s[60];
    put(bg_plain, scr, 0, 0);
    corner(K_ESCI);
    text(f28, "Animali", TX, 14, WHITE, 0, 0);
    snprintf(s, sizeof s, "Trovati: %d di %d", count(0, NAN_), NAN_);
    text(f18, s, 780, 20, WHITE, 2, 0);
    for (int i = 0; i < NHAB; i++) {
        int x = 22 + i % 3 * 256, y = 72 + i / 3 * 168;
        if (is_hover()) ring(x, y, 244, 156, 22, SUN);
        rbox(x, y, 244, 156, 22, PANEL);
        put(place[i], scr, x + 8, y + 8);
        text(i == DINOSAURI ? f15 : f16, HAB[i].name, x + 14, y + 129, WHITE, 0, 152);
        for (int j = 0; j < 6; j++) disc(scr, x + 168 + j * 13, y + 140, 5, is_found(i * 6 + j) ? SUN : MAUVE);
        add(K_HAB, i, (SDL_Rect){x, y, 244, 156});
    }
    pill(290, 420, 220, 48, "Giochi", K_GAMES, 0, SUN, DARK);
}
static void draw(void)
{
    Uint32 t = SDL_GetTicks();
    if (!(scr = SDL_GetWindowSurface(win))) { fprintf(stderr, "window: %s\n", SDL_GetError()); exit(1); }
    nitems = 0;
    switch (mode) {
    case MENU: draw_menu(); break;
    case GAMES: draw_games(); break;
    case EXPLORE: draw_explore(); break;
    case CARD: draw_card(); break;
    case QUIZ: draw_quiz(); break;
    case END: draw_end(); break;
    }
    SDL_UpdateWindowSurface(win);
    if (times) { printf("screen %d: %u ms\n", mode, SDL_GetTicks() - t); fflush(stdout); }
}

/* ---------------------------------------------------------------- what the child does */
static void look_at(double x) { cam_to = SDL_max(0, SDL_min(LAND - W, x)); }
static int back(void)                           /* 0: leave the app */
{
    hover = -1; toast_end = 0;
    if (mode == MENU) return 0;
    if (mode == QUIZ && answered) next_question();      /* the answer already counted; the end shows its stars */
    if (mode == CARD) { mode = card_from; if (mode == EXPLORE) { for (int i = 0; i < 6 && is_found(hab * 6 + clue); i++) clue = (clue + 1) % 6; } }
    else if (mode == QUIZ || (mode == END && newstars >= 0)) { if (mode != END || newstars < 0) mode = GAMES; else mode = GAMES; }
    else mode = MENU;
    return 1;
}
static void slot(int i)
{
    int a = hab * 6 + i;
    if (is_found(a)) { card_from = EXPLORE; open_card(a); return; }
    if (clue == i) { look_at(A[a].x - W / 2); SDL_FreeSurface(shot), shot = NULL, say("Guarda bene da questa parte!"); }    /* the second time: go there */
    clue = i;
}
static int press(int i)
{
    Item t = items[i];
    switch (t.kind) {
    case K_ESCI: case K_INDIETRO: return back();
    case K_HAB: open_place(t.arg); break;
    case K_GAMES: case K_OTHER: mode = GAMES; hover = -1; break;
    case K_GAME: begin(t.arg); break;
    case K_LEFT: look_at(cam_to - 400); break;
    case K_RIGHT: look_at(cam_to + 400); break;
    case K_SLOT: slot(t.arg); break;
    case K_FACT: fact = t.arg; break;
    case K_OPT: choose(t.arg); break;
    case K_NEXT: next_question(); break;
    case K_PHOTO: take_photo(); break;
    case K_AGAIN: begin(game); break;
    case K_HARDER: keep.level++; begin(game); break;
    case K_LEVEL: keep.level = (Uint8)t.arg; store_keep(); suono(SU_CLICK); break;
    }
    return 1;
}
static int at(int x, int y) { for (int i = nitems - 1; i >= 0; i--) if (SDL_PointInRect(&(SDL_Point){x, y}, &items[i].r)) return i; return -1; }
static int key(SDL_KeyboardEvent *k)
{
    SDL_Keycode s = k->keysym.sym;
    int enter = s == SDLK_RETURN || s == SDLK_KP_ENTER || s == SDLK_SPACE, d = (s == SDLK_RIGHT || s == SDLK_DOWN) - (s == SDLK_LEFT || s == SDLK_UP);
    if (kit_key(k)) return 1;
    if (s == SDLK_ESCAPE) return k->repeat ? 1 : back();
    if (mode == EXPLORE && (s == SDLK_LEFT || s == SDLK_RIGHT)) { look_at(cam_to + d * 120); return 1; }
    if ((mode == EXPLORE || mode == CARD) && s == SDLK_f && !k->repeat) { take_photo(); return 1; }
    if (mode == QUIZ && s >= SDLK_1 && s <= SDLK_4 && !k->repeat) { choose(s - SDLK_1); return 1; }
    if (mode == CARD && s >= SDLK_1 && s <= SDLK_3) { fact = s - SDLK_1; return 1; }
    if (d && nitems > 1) {                      /* to the next thing that can be pressed */
        int best = hover < 0 ? 1 : hover;
        if (hover >= nitems) best = 0;
        else if (hover >= 0 && (s == SDLK_LEFT || s == SDLK_RIGHT)) best = (hover + d + nitems) % nitems;
        else if (hover >= 0) {                  /* the nearest one above or below */
            SDL_Rect a = items[hover].r;
            double bd = 1e9;
            for (int i = 0; i < nitems; i++) {
                SDL_Rect b = items[i].r;
                double dy = d * (b.y + b.h / 2.0 - a.y - a.h / 2.0), e = 2 * dy + fabs(b.x + b.w / 2.0 - a.x - a.w / 2.0);
                if (dy > 20 && e < bd) { bd = e; best = i; }
            }
        }
        hover = best;
        return 1;
    }
    if (enter && !k->repeat) {
        if (hover >= 0 && hover < nitems) return press(hover);
        if (mode == QUIZ && answered) next_question();
        else if (mode == CARD) { if (fact < NFACT - 1) fact++; else back(); }
        else if (mode == MENU) mode = GAMES;
        else if (mode == GAMES) { int g = 0; while (g < NGAME - 1 && keep.stars[keep.level * NGAME + g] == 3) g++; begin(g); }
        else if (mode == END) { if (harder()) keep.level++; begin(game); }
    }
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
    case K_ESCI: return card_barra(r, "Esci", NULL);
    case K_INDIETRO: return card_barra(r, "Indietro", NULL);
    case K_PHOTO: aiuto_card(r, NULL, "Foto", "La trovi in I miei lavori", "F"); return 1;
    }
    return 0;
}
static void help_tips(void)
{
    static const char *HOW[NGAME][NLEV] = {
        {"Scegli il posto giusto per l’animale, o l’animale giusto per il posto.", "Tre animali vivono qui e uno no: trova l’intruso.", "Scegli il continente dove vive l’animale, o dove si trovano i suoi fossili.", "Domande su ambienti, oceani e periodi della Terra. Se non lo sai, comincia da ciò che è impossibile."},
        {"Scegli che cosa mangia di più l’animale.", "Come si nutre questo animale?\n@animali_cibo_erba Erbivoro|mangia piante\n@animali_cibo_carne Carnivoro|mangia altri animali\n@animali_cibo_insetti Insettivoro|mangia insetti\n@animali_cibo_frutta Onnivoro|mangia piante e animali", "Domande su come gli animali trovano e mangiano il cibo.", "Qui trovi le parole degli scienziati. Spesso il nome fa capire il significato."},
        {"Guarda le impronte: conta le dita e cerca le unghie.", "Guarda le impronte: conta le dita e cerca le unghie.", "Leggi la descrizione e immagina l’impronta. Di chi può essere?", "Guarda quale parte del piede tocca terra: tutta la pianta, le dita o solo gli zoccoli."},
        {"Leggi bene la domanda: a volte cerca il più pesante, a volte il più leggero.", "Leggi bene la domanda: a volte cerca il più pesante, a volte il più leggero.", "Clicca gli animali uno alla volta, dal più leggero al più pesante.", "Dividi il peso grande per quello piccolo. Attento: una tonnellata è 1.000 chili."},
        {"Riconosci l’animale dalla sua ombra o da un pezzetto di pelle.", "Leggi l’indizio e scegli l’animale. Molti indizi sono nelle schede degli animali.", "Mammifero, uccello, rettile… Pensa a come nasce, com’è la sua pelle e come respira.", "Ogni animale ha un nome latino di due parole. Alcune assomigliano all’italiano, altre ingannano!"},
        {"Clicca prima chi viene mangiato, poi chi lo mangia, fino in cima alla catena.", "Clicca prima chi viene mangiato, poi chi lo mangia, fino in cima alla catena.", "Ogni anello della catena ha un nome.\nProduttore|una pianta o un’alga\nPrimario|mangia il produttore\nSecondario|mangia il primario\nTerziario|mangia il secondario", "Domande su energia ed equilibrio in natura. Pensa a che cosa succede a tutta la catena."}};
    if (mode == MENU) {
        aiuto_example("esempio_animali1 esempio_animali2 esempio_animali3 esempio_animali4", "Cerca 36 animali in sei posti, scopri come vivono, fotografali e mettiti alla prova con i giochi.");
        aiuto_item(K_HAB, -1, "Clicca un posto per entrare. I pallini gialli sono gli animali che hai già trovato.");
        aiuto_area(600, 12, 188, 36, "Qui vedi quanti animali hai trovato in tutto.");
        aiuto_item(K_GAMES, -1, "Qui ci sono sei giochi, ognuno con quattro livelli.");
        aiuto_key("Clic", "apre un posto o i giochi");
        aiuto_key("Frecce", "scelgono un posto");
        aiuto_key("Invio", "apre quello scelto, o i giochi");
        aiuto_key("Esc", "torna ai pianeti");
    } else if (mode == EXPLORE) {
        aiuto_first("posto");
        aiuto_say("Cerca i sei animali che vivono qui. Alcuni si nascondono, e ogni tanto spuntano fuori.");
        aiuto_area(352, 428, 322, 48, count(hab * 6, 6) == 6 ? "Li hai trovati tutti." : "Questo è l’indizio dell’animale da cercare.");
        aiuto_area(0, VY, W, VH, "Quando vedi un animale cliccalo: si apre la sua scheda.");
        aiuto_area(cam_to > 1 ? 6 : W - 58, VY + VH / 2 - 34, 52, 68, "Il posto è più grande dello schermo: con questa freccia vedi il resto.");
        aiuto_item(K_SLOT, -1, "Un clic|mostra l’indizio di quell’animale\nUn altro clic|ti porta vicino a lui\nA colori|sono quelli già trovati");
        aiuto_item(K_PHOTO, -1, "Foto salva il paesaggio che vedi. La trovi in I miei lavori, e puoi usarla in Disegno, Fumetti e Cartoni.");
        aiuto_key("Clic", "su un animale: apre la scheda");
        aiuto_key("Trascina", "sposta il paesaggio");
        aiuto_key("Rotella", "sposta il paesaggio");
        aiuto_key("Frecce", "sinistra e destra: spostano il paesaggio");
        aiuto_key("F", "scatta una foto");
    } else if (mode == CARD) {
        aiuto_say("Questa è la scheda dell’animale, con tre cose da sapere.");
        aiuto_area(434, 168, 168, 52, "Con questi pulsanti leggi le altre curiosità.");
        aiuto_area(20, 360, 380, 108, "Qui vedi quanto è grande, vicino a un bambino o a una mano.");
        aiuto_item(K_PHOTO, -1, "Foto ritaglia l’animale e lo salva in I miei lavori: poi puoi metterlo in Disegno, Fumetti e Cartoni.");
        aiuto_key("1 - 3", "leggono le tre curiosità");
        aiuto_key("Invio", fact < NFACT - 1 ? "legge la prossima curiosità" : "torna indietro");
        aiuto_key("F", "scatta una foto all’animale");
    } else if (mode == GAMES) {
        aiuto_say("Scegli un livello e un gioco. Ogni partita ha 8 domande.");
        aiuto_item(K_LEVEL, -1, "I livelli sono tutti aperti. Con Esperto servono le parole della scienza.");
        aiuto_item(K_GAME, -1, "Clicca un gioco per cominciare. Se una partita è rimasta a metà, continua da lì.");
        aiuto_area(22, 122 + 126, 244, 38, "Ogni livello ha le sue stelle. Per averne tre rispondi bene a tutte le domande al primo colpo.");
        aiuto_key("Clic", "sceglie il livello o apre un gioco");
        aiuto_key("Frecce", "scelgono un livello o un gioco");
        aiuto_key("Invio", "apre quello scelto");
    } else if (mode == QUIZ) {
        aiuto_first(GAME[game].file);
        aiuto_say(HOW[game][keep.level]);
        aiuto_item(K_OPT, -1, "Clicca la risposta. Se sbagli puoi riprovare.");
        aiuto_item(K_NEXT, -1, "Leggi la spiegazione in alto, poi vai avanti.");
        aiuto_area(594, 16, 186, 32, "Un pallino per ogni domanda. Se esci, la partita ti aspetta.");
        aiuto_key(q->n == 3 ? "1 - 3" : "1 - 4", "scelgono la risposta, in ordine");
        aiuto_key("Frecce", "passano da una risposta all’altra");
        aiuto_key("Invio", "conferma, o va avanti");
        aiuto_key("Esc", "torna ai giochi");
    } else {
        aiuto_say("Tre stelle|tutte giuste al primo colpo\nDue stelle|almeno 6\nUna stella|almeno 3");
        aiuto_item(K_HARDER, -1, "Hai fatto tutto giusto: prova il livello dopo.");
        aiuto_item(K_AGAIN, -1, "Un’altra partita, con domande diverse.");
        aiuto_item(K_OTHER, -1, "Torna ai giochi, dove puoi cambiare anche livello.");
        aiuto_key("Invio", harder() ? "prova il livello dopo" : "gioca ancora");
        aiuto_key("Frecce", "scelgono un pulsante");
    }
}

#ifdef CHECK
static int bad_, nq_;
static int width(TTF_Font *f, const char *s) { int w; TTF_SizeUTF8(f, s, &w, NULL); return w; }
static int lines(TTF_Font *f, const char *s, int w)
{
    static struct { const TTF_Font *f; int w, n; char s[200]; } seen_[4096];        /* the same sentences come back all the time */
    unsigned h = (unsigned)w * 31;
    for (const char *c = s; *c; c++) h = h * 33 ^ (unsigned char)*c;
    typeof(*seen_) *e = &seen_[h % 4096];
    if (e->f == f && e->w == w && !strcmp(e->s, s)) return e->n;
    SDL_Surface *k = scr;
    scr = SDL_CreateRGBSurfaceWithFormat(0, 8, 8, 32, SDL_PIXELFORMAT_ARGB8888);
    e->n = para(f, s, 0, 0, w, 1, WHITE, 0); e->f = f; e->w = w; snprintf(e->s, sizeof e->s, "%s", s);
    SDL_FreeSurface(scr); scr = k;
    return e->n;
}
#define BAD(...) do { if (bad_++ < 30) { printf(__VA_ARGS__); puts(""); } } while (0)
static int check(void)                          /* every text must fit, every question must have one answer */
{
    for (int i = 0; i < NAN_; i++) {
        const Animal *a = &A[i];
        if (width(f28, a->name) > 326) BAD("name %s", a->name);
        if (lines(f16, a->size, 136) > 3) BAD("size %s", a->size);
        char c[200]; snprintf(c, sizeof c, "Cerca: %s", a->clue);
        if (lines(f16, c, 318) > 2) BAD("clue %s", a->clue);
        for (int k = 0; k < NFACT; k++) if (lines(f20, a->fact[k][0], 324) > 1 || lines(f18, a->fact[k][1], 324) > 4) BAD("fact %s", a->fact[k][1]);
        if (a->x - a->range < 40 || a->x + a->range > LAND - 40) BAD("place %s", a->name);
        if ((a->food != 0) != (*a->eat != 0)) BAD("food %s", a->name);
    }
    int only = getenv("G") ? atoi(getenv("G")) : -1;
    for (int l = 0; l < NLEV; l++) for (game = 0; game < NGAME; game++) for (unsigned s = 1; s <= 1500 && (only < 0 || game == only); s++) {
        keep.level = (Uint8)l;
        keep.seed[RUN] = s * 7919u; make_round();
        for (int i = 0; i < NQ; i++, nq_++) {
            q = &quest[i];
            int need = !l && (game == G_TRACK || game == G_WEIGHT) ? 3 : l && game != G_TRACK && !(game == G_FOOD && l == MEDIO) && game != G_WEIGHT && game != G_CHAIN ? 4 : 0;
            for (int o = 0; o < q->n && q->otype == O_TEXT; o++) if (!q->txt[o] || lines(f18, q->txt[o], 342) > 2) BAD("text %d in %s", o, q->ask);
            if (q->prompt == P_SAY && lines(f20, q->say, 320) > 5) BAD("long %s", q->say);
            if (l == MEDIO && game == G_WHERE) for (int o = 0; o < 4; o++) if ((q->opt[o] / 6 == q->subject) == (o == q->right)) BAD("stranger");
            if (q->n < 2 || (need && q->n != need)) BAD("answers %d in %s", q->n, q->ask);
            for (int a = 0; a < q->n; a++) for (int b = 0; b < a; b++) if (q->opt[a] == q->opt[b]) BAD("twice in %s", q->ask);
            if (lines(f18, q->why, q->otype == O_THING ? 560 : 740) > 2) BAD("why %s", q->why);
            if (width(f20, q->ask) > 760 && lines(f18, q->ask, 740) > 2) BAD("ask %s", q->ask);
            if (q->otype != O_THING && (q->right < 0 || q->right >= q->n)) BAD("no answer %s", q->ask);
            for (int j = 0; j < i; j++) if (quest[j].subject == q->subject && quest[j].prompt == q->prompt && quest[j].otype == q->otype && q->subject >= 0 && game != G_WEIGHT && q->prompt != P_HAB && q->prompt != P_FOOD) BAD("again %s", q->why);
            if (game == G_FOOD && !l) for (int o = 0; o < q->n; o++) if (o != q->right) { int an = q->prompt == P_ANIMAL ? q->subject : q->opt[o], f = q->prompt == P_ANIMAL ? q->opt[o] : q->subject; if ((A[an].food | A[an].also) & FOOD[f].bit) BAD("also right %s", q->ask); }
            if (game == G_WHERE && !l) for (int o = 0; o < q->n; o++) if (o != q->right) { int an = q->prompt == P_ANIMAL ? q->subject : q->opt[o], h = q->prompt == P_ANIMAL ? q->opt[o] : q->subject; if (an / 6 == h || (A[an].notin & B(h))) BAD("also right %s", q->ask); }
            if (game == G_WHO) for (int o = 0; o < q->n; o++) if (q->prompt == P_SKIN && o != q->right && q->opt[o] == q->subject) BAD("skin");
            for (int o = 0; o < q->n; o++) if (q->otype != O_THING && o != q->right) { gone = answered = 0; choose(o); if (lines(f18, note, 740) > 2 || answered) BAD("note %s", note); }
            if (q->otype != O_THING) { gone = 0; choose(q->right); if (!answered) BAD("not solved %s", q->ask); }
            else { step = gone = answered = 0; for (int z = 0; z < q->n; z++) for (int o = 0; o < q->n; o++) if (q->opt[o] == z) choose(o); if (!answered) BAD("chain %s", q->why); }
        }
    }
    printf("%d questions, %d problems\n", nq_, bad_);
    return bad_ > 0;
}
#endif

static void load_pictures(void)
{
    char s[80];
    static const char *E[2] = {"", "_f"};
    for (int i = 0; i < 2; i++) { snprintf(s, sizeof s, "b_esci%s", E[i]); esci[i] = pic(s); snprintf(s, sizeof s, "b_indietro%s", E[i]); indietro[i] = pic(s); snprintf(s, sizeof s, "sistema_stella%d", i); SDL_Surface *b = pic(s); star[i] = fit(b, 26, 26); SDL_FreeSurface(b); }
    for (int i = 0; i < NHAB; i++) { snprintf(s, sizeof s, "animali_luogo_%s", HAB[i].file); place[i] = pic(s); snprintf(s, sizeof s, "animali_vuoto_%s", HAB[i].file); empty[i] = pic(s); }
    for (int i = 0; i < NGAME; i++) { snprintf(s, sizeof s, "animali_gioco_%s", GAME[i].file); gicon[i] = pic(s); }
    for (int i = 0; i < NFOOD; i++) { snprintf(s, sizeof s, "animali_cibo_%s", FOOD[i].file); food[i] = pic(s); bite[i] = fit(food[i], 44, 38); }
    for (int i = 0; i < NTHING; i++) { snprintf(s, sizeof s, "animali_%s", THING[i].file); thing[i] = pic(s); }
    for (int i = 0; i < NCOVER; i++) { snprintf(s, sizeof s, "animali_davanti_%s", COVER[i]); cover[i] = pic(s); }
    kid = pic("animali_bimbo"); hand = pic("animali_mano"); bg_plain = pic("bg_plain");
}

int main(void)
{
    kit_start("Animali");
    aiuto_tell = help_tips; aiuto_cards = my_cards;
    srand((unsigned)time(NULL) ^ (unsigned)getpid() << 8);
    trace = getenv("EEE_TRACE") != NULL; times = getenv("EEE_TIMES") != NULL;
    f24 = font("Rubik-Bold", 24); f13 = font("Rubik-Medium", 13);
#ifdef CHECK
    return check();
#endif
    load_pictures(); load_keep();
    printf("animali ready after %u ms\n", SDL_GetTicks()); fflush(stdout);
    draw();
    int photo = -1;
    Uint32 last = 0, n = 0, sum = 0, most = 0;
    for (;;) {
        SDL_Event ev;
        int again = 0, moving = mode == EXPLORE && fabs(cam - cam_to) > .5, wait = moving || flash ? 25 : mode == EXPLORE ? 90 : toast_end ? 100 : 1000;
        if (mode == EXPLORE) { int left = (int)(last + (Uint32)wait - SDL_GetTicks()); wait = SDL_max(1, SDL_min(wait, left)); }
        if (SDL_WaitEventTimeout(&ev, wait)) do switch (ev.type) {
            case SDL_QUIT: leaving = 1; if (mode == QUIZ && answered) next_question(); store_keep(); return 0;
            case SDL_WINDOWEVENT: again = 1; break;
            case SDL_KEYDOWN: if (photo < 0) { if (!key(&ev.key)) return 0; again = 1; } break;
            case SDL_MOUSEMOTION: {
                mouse_x = ev.motion.x; mouse_y = ev.motion.y;
                if (drag && (abs(mouse_x - drag_x) > 8 || drag_moved)) { drag_moved = 1; look_at(drag_cam + drag_x - mouse_x); cam = cam_to; }
                int h = at(mouse_x, mouse_y);
                if (h != hover) { hover = h; again = 1; }
                break; }
            case SDL_MOUSEWHEEL: if (mode == EXPLORE && photo < 0 && !drag) { look_at(cam_to - 120 * (ev.wheel.y + ev.wheel.x)); again = 1; } break;
            case SDL_MOUSEBUTTONUP:
                if (ev.button.button != SDL_BUTTON_LEFT || !drag) break;
                drag = 0;
                if (!drag_moved && photo < 0) { int i = animal_at(ev.button.x, ev.button.y); if (i >= 0) { photo = i; flash = SDL_GetTicks() + 110; } }
                drag_moved = 0;
                break;
            case SDL_MOUSEBUTTONDOWN: {
                if (ev.button.button != SDL_BUTTON_LEFT || photo >= 0) break;
                mouse_x = ev.button.x; mouse_y = ev.button.y;
                int i = at(mouse_x, mouse_y);
                if (i >= 0) {
                    if (!press(i)) return 0;
                    draw();                     /* a new screen has new buttons */
                    int h = at(mouse_x, mouse_y); again = h != hover; hover = h;
                } else if (mode == EXPLORE && mouse_y >= VY && mouse_y < VY + VH) { drag = 1; drag_x = mouse_x; drag_cam = cam; drag_moved = 0; cam_to = cam; }
                break; }
        } while (SDL_PollEvent(&ev));
        Uint32 t = SDL_GetTicks();
        if (toast_end && t >= toast_end) { toast_end = 0; again = 1; }
        if (flash && t >= flash) { flash = 0; card_from = EXPLORE; if (photo >= 0) open_card(hab * 6 + photo); photo = -1; again = 1; }
        if (again) { draw(); if (mode == EXPLORE) last = t; }
        else if (mode == EXPLORE && t - last >= (Uint32)(moving || flash ? 25 : 90)) {
            if (moving) { double d = (cam_to - cam) * SDL_min(1, (t - last) / 130.0); cam = fabs(cam_to - cam) < 1.5 ? cam_to : cam + d; }
            last = t;
            int k = nitems;
            if ((scr = SDL_GetWindowSurface(win))) { draw_view(); nitems = k; SDL_UpdateWindowSurfaceRects(win, &(SDL_Rect){0, VY, W, VH}, 1); }
            Uint32 u = SDL_GetTicks() - t;
            n++; sum += u; most = SDL_max(most, u);
            if (times && n % 40 == 0) { printf("landscape: %.1f ms, at most %u\n", sum / 40.0, most); fflush(stdout); sum = most = 0; }
        }
    }
}
