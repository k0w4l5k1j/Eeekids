/* Italia: the 20 regions and their cities, to explore and to play with. Borders: ISTAT, CC BY 4.0. */
#include "kit.h"
#include "suoni.h"
#include "premi.h"
#include "art/italia_dati.h"

#define VX 12
#define VY 72
#define VW 456
#define VH 400
#define PX 480
#define PW 308
#define ROUND 10
#define SAVEFILE ".italia"

enum { EXPLORE, MENU, QUIZ, LIGHT, END };
enum { TROVA, NOME, CAPOLUOGO, CITTA, ACCENDI, NGAME };
enum { K_HOME, K_TAB, K_GAME, K_ZOOM, K_ALL, K_PREV, K_NEXT, K_REGION, K_CITY, K_ANSWER, K_GO, K_AGAIN, K_MENU, K_NONE };
typedef struct { SDL_Rect r; int kind, arg; } Item;

static const char *GNAME[NGAME] = {"Trova la regione", "Che regione è?", "Capoluoghi", "Dove sta la città?", "Accendi l’Italia"};
static const char *GHELP[NGAME] = {"Leggi il nome e cliccala", "Guarda la mappa e scegli", "La città più importante", "Clicca la regione giusta", "Veloce e senza errori!"};
enum { SEA = 0x2c4fb8, LAND = 0x6b4a9a, GOOD = 0x4cc06a, BAD = 0xff7a8c, DEEP = 0x461a66, OFF = 0x43307a };
static const Uint32 PAL[5] = {0xff8a5c, 0x4cc06a, 0xff8fd0, 0xb9a2ff, 0x5fd6c8};
/* no two neighbours have the same colour (checked at the start) */
static const Uint8 PALOF[21] = {0, 2, 4, 1, 3, 0, 2, 4, 3, 0, 1, 2, 4, 1, 3, 0, 2, 4, 1, 3, 0};

static SDL_Surface *view, *zone, *zone0, *home[2], *back[2], *arrow[2][2], *icon[NGAME], *star[2], *star_s[2];
static TTF_Font *f13;
static int zoned = -1;                          /* which map is in `zone` */
static int mode, sel, zoom, city = -1, over, over_city = -1;
static int hover = -1, nitems;
static Item items[48];
/* game */
static int game, turn, points, asked[ROUND], right[ROUND], order[NCITY], answer, tries, solved, option[4], gone[4], wrong;
static int newbest;
/* "Accendi l'Italia": all 20 regions against the clock */
static int errors, streak, score, gain, last_found, seconds;
static Uint32 started, asked_at;
static Uint8 lit[21];                           /* 1 found at once, 2 found after a mistake */
/* kept between uses */
static struct { char mark[8]; Uint8 stars[NGAME], best[NGAME], seen[NCITY]; Uint32 points, time; } keep = {.mark = "ITALIA2"};

static int seen_count(int r);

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
    if (is_hover()) { rbox(x - 6, y - 6, w + 12, h + 12, h / 2 + 6, SUN); rbox(x - 3, y - 3, w + 6, h + 6, h / 2 + 3, NIGHT); }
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
        snprintf(trial, sizeof trial, "%s%s%s", line, *line ? " " : "", word);
        TTF_SizeUTF8(f, trial, &tw, NULL);
        if (tw > w && *line) { text(f, line, align ? x + w / 2 : x, y, c, align, 0); y += lh; snprintf(line, sizeof line, "%s", word); }
        else snprintf(line, sizeof line, "%s", trial);
    }
    if (*line) { text(f, line, align ? x + w / 2 : x, y, c, align, 0); y += lh; }
    return y;
}

/* ---------------------------------------------------------------- saving */
static void keep_path(char *p, size_t n) { const char *h = getenv("HOME"); snprintf(p, n, "%s/" SAVEFILE, h ? h : "/tmp"); }
static void load_keep(void)
{
    char p[700];
    keep_path(p, sizeof p);
    FILE *f = fopen(p, "rb");
    if (!f) return;
    __typeof__(keep) k;
    memset(&k, 0, sizeof k);
    size_t n = fread(&k, 1, sizeof k, f);
    if (n == sizeof k && !memcmp(k.mark, "ITALIA2", 8)) keep = k;
    else if (n >= 8 + 2 * NGAME + NCITY && !memcmp(k.mark, "ITALIA1", 8)) {      /* the first version: its puzzle is gone */
        memcpy(keep.stars, k.stars, NGAME); memcpy(keep.best, k.best, NGAME); memcpy(keep.seen, k.seen, NCITY);
        keep.stars[ACCENDI] = keep.best[ACCENDI] = 0;
    }
    for (int i = 0; i < NGAME; i++) { keep.stars[i] = SDL_min(3, keep.stars[i]); }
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
static int seen_count(int r) { int n = 0; for (int i = 0; i < NCITY; i++) n += (!r || CITY[i].region == r) && keep.seen[i]; return n; }
static int city_count(int r) { int n = 0; for (int i = 0; i < NCITY; i++) n += !r || CITY[i].region == r; return n; }

/* ---------------------------------------------------------------- map */
static void use_map(int r)
{
    if (zoned == r) return;
    if (zone && zone != zone0) SDL_FreeSurface(zone);
    zone = zone0;
    if (r) { char n[20]; snprintf(n, sizeof n, "italia_%02d", r); zone = pic(n); }
    zoned = r;
}
static int region_at(int x, int y)
{
    if (x < 0 || y < 0 || x >= VW || y >= VH) return 0;
    int r = (row(zone, y)[x] >> 16) & 31;
    if (r) return r;
    for (int d = 1; d < 5; d++) for (int k = 0; k < 8; k++) {       /* small islands and thin coasts are hard to hit */
        static const int D[8][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {-1, 1}, {1, -1}, {-1, -1}};
        int u = x + D[k][0] * d, v = y + D[k][1] * d;
        if (u >= 0 && v >= 0 && u < VW && v < VH && (r = (row(zone, v)[u] >> 16) & 31)) return r;
    }
    return 0;
}
/* paints the map with one colour for each region */
static void paint(const Uint32 *col, Uint32 border)
{
    Uint32 base[8], last = 0xffffffff, out = 0;
    for (int i = 0; i < 8; i++) base[i] = mix(SEA, LAND, i * 255 / 7);
    for (int y = 0; y < VH; y++) {
        Uint32 *z = row(zone, y), *o = row(view, y);
        for (int x = 0; x < VW; x++) {
            Uint32 q = z[x];
            if (q != last) {
                last = q;
                unsigned r = (q >> 16) & 31, g = (q >> 8) & 255, b = q & 255;
                out = b ? mix(base[(q >> 21) & 7], border, b) : base[(q >> 21) & 7];
                if (g) out = mix(out, col[r], g);
            }
            o[x] = out;
        }
    }
}
static int want_dots(void) { return mode == EXPLORE && zoom; }
static void label(const char *s, int cx, int cy, Uint32 c, SDL_Color fg)
{
    int w = 0;
    TTF_SizeUTF8(f15, s, &w, NULL);
    cx = SDL_clamp(cx, VX + w / 2 + 16, VX + VW - w / 2 - 16); cy = SDL_clamp(cy, VY + 16, VY + VH - 16);
    rbox(cx - w / 2 - 12, cy - 14, w + 24, 28, 14, c);
    text(f15, s, cx, cy - 10, fg, 1, 0);
}
static void sea_name(const char *s, int x, int y) { text(f13, s, VX + x, VY + y, (SDL_Color){160, 184, 245, 255}, 1, 0); }

static void draw_map(void)
{
    Uint32 col[32];
    int tell = 0;                               /* the region whose name is shown */
    for (int i = 0; i < 32; i++) col[i] = i <= 20 ? PAL[PALOF[i]] : 0;
    if (mode == EXPLORE) for (int i = 1; i <= 20; i++) if (!seen_count(i)) col[i] = OFF;             /* a region lights up with its first city */
    use_map(want_dots() ? sel : 0);
    if (mode == EXPLORE && zoom) { for (int i = 1; i <= 20; i++) if (i != sel) col[i] = mix(col[i], PLUM, i == over ? 90 : 160); tell = over != sel ? over : 0; }
    else if (mode == EXPLORE) { if (over) col[over] = mix(col[over], 0xffffff, 110); if (sel) col[sel] = SUN; tell = over ? over : sel; }
    else if (mode == QUIZ) {
        for (int i = 1; i <= 20; i++) col[i] = mix(col[i], NIGHT, 60);
        if (game == NOME || game == CAPOLUOGO) { for (int i = 1; i <= 20; i++) col[i] = mix(col[i], PLUM, 140); col[answer] = solved ? GOOD : SUN; if (solved || game == CAPOLUOGO) tell = answer; }
        else {
            if (solved || wrong) for (int i = 1; i <= 20; i++) col[i] = mix(col[i], PLUM, solved ? 140 : 90);
            if (over && !solved) col[over] = mix(col[over], 0xffffff, 120);
            if (wrong) col[wrong] = BAD;
            if (solved) { col[answer] = GOOD; tell = answer; }
        }
    } else if (mode == LIGHT || mode == END) {
        for (int i = 1; i <= 20; i++) if (lit[i] != 1) col[i] = lit[i] ? 0xa294c8 : i == over ? 0x6a55a8 : OFF;
        if (mode == LIGHT && wrong) col[wrong] = BAD;
        if (mode == LIGHT && tries > 1) col[answer] = SUN;                      /* after two mistakes: here it is */
        if (mode == LIGHT) tell = last_found;
    }
    paint(col, 0xffffff);
    put(view, scr, VX, VY);
    if (!zoned) {
        SDL_Rect q = INSET;
        q.x += VX; q.y += VY;
        for (int i = 0; i < 2; i++) { box(scr, (SDL_Rect){q.x, q.y + i * (q.h - 1), q.w, 1}, 0xa0b8f5); box(scr, (SDL_Rect){q.x + i * (q.w - 1), q.y, 1, q.h}, 0xa0b8f5); }
        text(f13, "Lampedusa", q.x + 1, q.y - 17, (SDL_Color){160, 184, 245, 255}, 0, 0);
        sea_name("Mar Ligure", 98, 146); sea_name("Mar Tirreno", 200, 252); sea_name("Mare Adriatico", 322, 150); sea_name("Mar Ionio", 408, 330);
        sea_name("Mar di", 62, 240); sea_name("Sardegna", 62, 255);
    }
    if (mode == EXPLORE && !zoom) for (int i = 0; i < NCITY; i++) if (!i || CITY[i].region != CITY[i - 1].region) {
        double x = VX + CITY[i].bx, y = VY + CITY[i].by;
        disc(scr, x, y, 2.2, seen_count(CITY[i].region) || sel == CITY[i].region ? NIGHT : 0xd6c4ec);
    }
    if (want_dots()) for (int i = 0; i < NCITY; i++) if (CITY[i].region == sel) {
        int first = !strcmp(CITY[i].name, REG[sel].capital), x = VX + CITY[i].x, y = VY + CITY[i].y, w, on = i == city || i == over_city;
        TTF_SizeUTF8(f16, CITY[i].name, &w, NULL);
        if (on) disc(scr, x, y, 12, 0xffffff);
        disc(scr, x, y, first ? 9 : 7, NIGHT);
        disc(scr, x, y, first ? 6 : 4, keep.seen[i] ? SUN : 0xffffff);
        int tx = CITY[i].side == 0 ? x + 13 : CITY[i].side == 1 ? x - 13 - w : x - w / 2, ty = CITY[i].side < 2 ? y - 10 : CITY[i].side == 2 ? y - 31 : y + 11;
        rbox(tx - 4, ty - 1, w + 8, 22, 8, i == city ? SUN : 0xffffff);
        text(f16, CITY[i].name, tx, ty, DARK, 0, 0);
    }
    if (mode == QUIZ && solved && game == CITTA) {
        const City *c = &CITY[asked[turn]];
        disc(scr, VX + c->bx, VY + c->by, 7, NIGHT); disc(scr, VX + c->bx, VY + c->by, 4.5, SUN);
    }
    if (tell) {
        int x = VX + REG[tell].x, y = VY + REG[tell].y;
        if (zoned) SDL_GetMouseState(&x, &y);
        label(REG[tell].name, x, y - (mode == EXPLORE ? 26 : 38), tell == sel && mode == EXPLORE ? SUN : NIGHT, tell == sel && mode == EXPLORE ? DARK : WHITE);
    }
}

/* ---------------------------------------------------------------- right side */
static void fact_box(int y, int h, const char *title, const char *s, Uint32 c, SDL_Color fg)
{
    rbox(PX + 12, y, PW - 24, h, 16, c);
    text(f16, title, PX + 26, y + 9, fg, 0, PW - 52);
    para(f16, s, PX + 26, y + 32, PW - 52, 20, fg, 0);
}
static void fact_line(int *y, const char *l, const char *v)
{
    text(f15, l, PX + 18, *y, LILAC, 0, 0);
    *y = para(f16, v, PX + 118, *y - 1, PW - 130, 19, WHITE, 0) + 4;
}
static void panel_explore(void)
{
    char s[120];
    rbox(PX, VY, PW, VH, 18, PLUM);
    if (!sel) {
        text(f28, "Esplora l’Italia", PX + PW / 2, VY + 22, WHITE, 1, 0);
        int y = para(f18, "Clicca su una regione, poi scopri le sue città: la regione si accende!", PX + 24, VY + 74, PW - 48, 25, WHITE, 1);
        y = para(f16, "I puntini sulla mappa sono i capoluoghi, le città più importanti.", PX + 24, y + 16, PW - 48, 21, LILAC, 1);
        int on = 0;
        for (int i = 1; i <= 20; i++) on += seen_count(i) > 0;
        for (int i = 0; i < 2; i++) {
            int x = PX + 12 + i * 146;
            rbox(x, VY + 246, 138, 84, 16, NIGHT);
            snprintf(s, sizeof s, "%d", i ? seen_count(0) : on);
            text(f28, s, x + 69, VY + 252, (SDL_Color){255, 212, 92, 255}, 1, 0);
            snprintf(s, sizeof s, i ? "città su %d" : "regioni accese", NCITY);
            text(f15, s, x + 69, VY + 288, WHITE, 1, 0);
            if (!i) text(f13, "su 20", x + 69, VY + 306, LILAC, 1, 0); else text(f13, "scoperte", x + 69, VY + 306, LILAC, 1, 0);
        }
        text(f13, "Confini: ISTAT, licenza CC BY 4.0", PX + PW / 2, VY + 356, LILAC, 1, 0);
        text(f13, "Terre vicine e laghi: Natural Earth", PX + PW / 2, VY + 374, LILAC, 1, 0);
        return;
    }
    const Region *r = &REG[sel];
    int w, y = VY + 56;
    TTF_SizeUTF8(f28, r->name, &w, NULL);
    text(w <= PW - 32 ? f28 : f20, r->name, PX + 18, VY + (w <= PW - 32 ? 12 : 17), WHITE, 0, PW - 30);
    if (zoom) {
        snprintf(s, sizeof s, "Città scoperte: %d di %d", seen_count(sel), city_count(sel));
        text(f16, s, PX + 18, y, LILAC, 0, 0);
        if (city < 0) fact_box(VY + 92, 100, "Scopri le città", "Clicca sul puntino di una città. Quello più grande è il capoluogo.", NIGHT, WHITE);
        else {
            fact_box(VY + 92, 138, CITY[city].name, CITY[city].fact, SUN, DARK);
            if (!strcmp(CITY[city].name, r->capital)) text(f15, "Capoluogo della regione", PX + 26, VY + 204, DARK, 0, 0);
        }
        pill(PX + 60, VY + 288, PW - 120, 44, "Tutta l’Italia", K_ALL, 0, 0xffffff, DARK);
    } else {
        fact_line(&y, "Capoluogo", r->capital);
        fact_line(&y, "Abitanti", r->people);
        /* 25387 -> 25.387 */
        if (r->km2 > 999) snprintf(s, sizeof s, "%d.%03d km²", r->km2 / 1000, r->km2 % 1000);
        fact_line(&y, "Grandezza", s);
        fact_line(&y, "Mare", *r->sea ? r->sea : "non c’è");
        text(f15, "Confina con", PX + 18, y, LILAC, 0, 0);
        para(f15, *r->next ? r->next : "è un’isola", PX + 118, y, PW - 128, 17, WHITE, 0);
        fact_box(VY + 236, 100, "Lo sapevi?", r->fact, NIGHT, WHITE);
        pill(PX + 66, VY + 346, PW - 132, 44, "Vedi le città", K_ZOOM, 0, SUN, DARK);
    }
    int ay = zoom ? VY + 288 : VY + 346;
    put(arrow[0][is_hover()], scr, PX + 12 - 8, ay - 8); add(K_PREV, 0, (SDL_Rect){PX + 12, ay, 44, 44});
    put(arrow[1][is_hover()], scr, PX + PW - 56 - 8, ay - 8); add(K_NEXT, 0, (SDL_Rect){PX + PW - 56, ay, 44, 44});
    if (zoom) text(f13, "Cambia regione con le frecce", PX + PW / 2, VY + 350, LILAC, 1, 0);
}

static const char *option_name(int i) { return game == CAPOLUOGO ? REG[option[i]].capital : REG[option[i]].name; }
static void panel_quiz(void)
{
    char s[200];
    rbox(PX, VY, PW, VH, 18, PLUM);
    const char *q = game == TROVA ? "Dov’è questa regione?" : game == NOME ? "Che regione è quella gialla?" : game == CAPOLUOGO ? "Qual è il capoluogo di" : "In quale regione si trova";
    const char *big = game == TROVA || game == CAPOLUOGO ? REG[answer].name : game == CITTA ? CITY[asked[turn]].name : "";
    text(f18, q, PX + PW / 2, VY + 20, *big ? LILAC : WHITE, 1, PW - 20);
    int w, y = VY + 56;
    TTF_SizeUTF8(f28, big, &w, NULL);
    if (*big) { text(w <= PW - 24 ? f28 : f20, big, PX + PW / 2, VY + (w <= PW - 24 ? 48 : 53), (SDL_Color){255, 212, 92, 255}, 1, PW - 20); y = VY + 98; }
    if (game == NOME || game == CAPOLUOGO) {
        for (int i = 0; i < 4; i++) {
            int ok = option[i] == answer, x = PX + 20, yy = y + i * 46;
            if (solved || gone[i]) {
                Uint32 c = solved && ok ? GOOD : gone[i] ? BAD : DEEP;
                rbox(x, yy, PW - 40, 40, 20, c);
                text(f18, option_name(i), PX + PW / 2, yy + 9, c == DEEP ? LILAC : DARK, 1, PW - 60);
                add(K_NONE, 0, (SDL_Rect){x, yy, 1, 1});
            } else pill(x, yy, PW - 40, 40, option_name(i), K_ANSWER, i, 0xffffff, DARK);
        }
        y += 4 * 46 + 4;
    } else if (!solved) {
        y = VY + 120;
        if (!wrong) para(f16, "Cliccala sulla mappa.", PX + 24, y, PW - 48, 21, WHITE, 1);
        else { snprintf(s, sizeof s, "Quella è: %s. Prova ancora!", REG[wrong].name); fact_box(y, 84, "Quasi!", s, BAD, DARK); }
    }
    if (solved) {
        const char *t = solved == 1 ? tries ? "Giusto, al secondo tentativo!" : "Giusto!" : "Era questa!";
        const char *f = game == CITTA ? CITY[asked[turn]].fact : REG[answer].fact;
        if (game == CAPOLUOGO) for (int i = 0; i < NCITY; i++) if (CITY[i].region == answer && !strcmp(CITY[i].name, REG[answer].capital)) f = CITY[i].fact;
        int h = game == NOME || game == CAPOLUOGO ? 96 : 118;
        if (game == NOME || game == CAPOLUOGO) { rbox(PX + 12, y, PW - 24, VY + 344 - y, 16, solved == 1 ? GOOD : SUN); para(f15, f, PX + 26, y + 8, PW - 52, 18, DARK, 0); }
        else fact_box(VY + 120, h, t, f, solved == 1 ? GOOD : SUN, DARK);
        pill(PX + 60, VY + 350, PW - 120, 44, turn + 1 < ROUND ? "Avanti" : "Vedi le stelle", K_GO, 0, SUN, DARK);
    } else if (game == NOME || game == CAPOLUOGO) { if (tries) text(f16, "Non è quella. Prova ancora!", PX + PW / 2, y + 14, WHITE, 1, 0); }
}
static void clock_text(char *s, size_t n, int sec) { snprintf(s, n, "%d:%02d", sec / 60, sec % 60); }
static void thousands(char *s, size_t n, unsigned v) { if (v > 999) snprintf(s, n, "%u.%03u", v / 1000, v % 1000); else snprintf(s, n, "%u", v); }
static const SDL_Rect CLOCK = {PX + 160, VY + 100, 136, 62};
static void draw_clock(void)
{
    char s[20];
    clock_text(s, sizeof s, seconds);
    rbox(CLOCK.x, CLOCK.y, CLOCK.w, CLOCK.h, 14, NIGHT);
    text(f28, s, CLOCK.x + CLOCK.w / 2, CLOCK.y + 3, seconds < 120 ? WHITE : LILAC, 1, 0);
    text(f13, "tempo", CLOCK.x + CLOCK.w / 2, CLOCK.y + 39, LILAC, 1, 0);
}
static void panel_light(void)
{
    char s[120];
    int w, c = PX + PW / 2;
    rbox(PX, VY, PW, VH, 18, PLUM);
    text(f18, "Dov’è…", c, VY + 16, LILAC, 1, 0);
    TTF_SizeUTF8(f28, REG[answer].name, &w, NULL);
    text(w <= PW - 24 ? f28 : f20, REG[answer].name, c, VY + (w <= PW - 24 ? 44 : 49), (SDL_Color){255, 212, 92, 255}, 1, 0);
    rbox(PX + 12, VY + 100, 140, 62, 14, NIGHT);
    thousands(s, sizeof s, (unsigned)score);
    text(f28, s, PX + 82, VY + 103, WHITE, 1, 0);
    text(f13, "punti", PX + 82, VY + 139, LILAC, 1, 0);
    draw_clock();
    /* the series: every answer in a row without mistakes is worth more */
    text(f16, "Serie", PX + 18, VY + 178, LILAC, 0, 0);
    for (int i = 0; i < 5; i++) put(star_s[i < streak], scr, PX + 72 + i * 32, VY + 175);
    snprintf(s, sizeof s, "x%d", SDL_clamp(streak + 1, 1, 5));
    text(f20, s, PX + PW - 20, VY + 176, streak ? (SDL_Color){255, 212, 92, 255} : LILAC, 2, 0);
    if (tries > 1) fact_box(VY + 214, 84, "Eccola!", "È quella gialla: cliccala.", SUN, DARK);
    else if (wrong) { snprintf(s, sizeof s, "Quella è: %s.", REG[wrong].name); fact_box(VY + 214, 84, "No, riprova!", s, BAD, DARK); }
    else if (last_found) {
        char g[40];
        snprintf(g, sizeof g, "+%d punti", gain);
        fact_box(VY + 214, 84, lit[last_found] == 2 ? "Trovata!" : gain >= 160 * SDL_clamp(streak, 1, 5) ? "Velocissimo!" : "Giusto!", g, lit[last_found] == 2 ? 0xa294c8 : GOOD, DARK);
    } else fact_box(VY + 214, 84, "Via!", "Clicca la regione sulla mappa. Più sei veloce, più punti fai.", NIGHT, WHITE);
    snprintf(s, sizeof s, errors == 1 ? "%d di 20 accese, %d errore" : "%d di 20 accese, %d errori", turn, errors);
    text(f16, s, c, VY + 312, WHITE, 1, 0);
    text(f13, "3 stelle: entro 2:00 e al massimo 1 errore", c, VY + 348, LILAC, 1, 0);
    text(f13, "2 stelle: entro 3:00 e al massimo 4 errori", c, VY + 368, LILAC, 1, 0);
}

static int total_stars(void) { int n = 0; for (int i = 0; i < NGAME; i++) n += keep.stars[i]; return n; }
static void draw_menu(void)
{
    char s[80];
    for (int i = 0; i < 6; i++) {
        int x = 24 + i % 3 * 256, y = 82 + i / 3 * 198, c = x + 120;
        if (i == NGAME) {
            rbox(x, y, 240, 184, 20, DEEP);
            put(star[1], scr, c - 36, y + 14);
            snprintf(s, sizeof s, "%d di %d", total_stars(), NGAME * 3);
            text(f28, s, c, y + 92, WHITE, 1, 0);
            text(f16, "stelle vinte", c, y + 130, LILAC, 1, 0);
            break;
        }
        if (is_hover()) { rbox(x - 7, y - 7, 254, 198, 26, SUN); rbox(x - 3, y - 3, 246, 190, 22, NIGHT); }
        rbox(x, y, 240, 184, 20, is_hover() ? MAUVE : PLUM);
        put(icon[i], scr, c - 36, y + 12);
        text(f18, GNAME[i], c, y + 90, WHITE, 1, 228);
        if (i == ACCENDI && keep.points) { char p[20]; thousands(p, sizeof p, keep.points); snprintf(s, sizeof s, "Record: %s punti", p); }
        else snprintf(s, sizeof s, "%s", GHELP[i]);
        text(f15, s, c, y + 115, LILAC, 1, 230);
        for (int k = 0; k < 3; k++) put(star_s[k < keep.stars[i]], scr, c - 45 + k * 32, y + 144);
        add(K_GAME, i, (SDL_Rect){x, y, 240, 184});
    }
}
static int stars_now(void)
{
    if (game == ACCENDI) return errors <= 1 && seconds <= 120 ? 3 : errors <= 4 && seconds <= 180 ? 2 : 1;
    return points >= 9 ? 3 : points >= 7 ? 2 : points >= 4 ? 1 : 0;
}
static void panel_end(void)                     /* after "Accendi l'Italia", next to the map with all its lights on */
{
    char s[120], t[20];
    int n = stars_now(), c = PX + PW / 2;
    rbox(PX, VY, PW, VH, 18, PLUM);
    text(f28, !errors && n == 3 ? "Perfetto!" : n == 3 ? "Fantastico!" : n == 2 ? "Molto bene!" : "Italia accesa!", c, VY + 14, WHITE, 1, 0);
    for (int k = 0; k < 3; k++) put(star[k < n], scr, c - 124 + k * 88, VY + 58);
    thousands(s, sizeof s, (unsigned)score);
    text(f28, s, c, VY + 140, (SDL_Color){255, 212, 92, 255}, 1, 0);
    text(f16, newbest ? "punti: è il tuo nuovo record!" : "punti", c, VY + 176, newbest ? WHITE : LILAC, 1, 0);
    clock_text(t, sizeof t, seconds);
    snprintf(s, sizeof s, !errors ? "Tempo %s, nessun errore" : errors == 1 ? "Tempo %s, %d errore" : "Tempo %s, %d errori", t, errors);
    text(f18, s, c, VY + 210, WHITE, 1, 0);
    if (!newbest) { char p[20]; thousands(p, sizeof p, keep.points); snprintf(s, sizeof s, "Il tuo record: %s punti", p); text(f16, s, c, VY + 240, LILAC, 1, 0); }
    else text(f16, n == 3 ? "Riesci a essere ancora più veloce?" : "Meno errori e più velocità: più stelle!", c, VY + 240, LILAC, 1, PW - 16);
    pill(PX + 54, VY + 284, 200, 46, "Gioca ancora", K_AGAIN, 0, SUN, DARK);
    pill(PX + 54, VY + 342, 200, 46, "Altri giochi", K_MENU, 0, 0xffffff, DARK);
}
static void draw_end(void)
{
    char s[120];
    int n = stars_now();
    rbox(150, 86, 500, 370, 26, PLUM);
    text(f28, n == 3 ? "Fantastico!" : n == 2 ? "Molto bene!" : n == 1 ? "Bene!" : "Continua così!", W / 2, 106, WHITE, 1, 0);
    for (int k = 0; k < 3; k++) put(star[k < n], scr, W / 2 - 124 + k * 88, 160);
    snprintf(s, sizeof s, points == 1 ? "%d risposta giusta su %d al primo colpo" : "%d risposte giuste su %d al primo colpo", points, ROUND);
    text(f20, s, W / 2, 258, WHITE, 1, 480);
    text(f16, newbest ? "È il tuo nuovo record!" : n == 3 ? "Tutte le stelle: sei un esperto d’Italia." : "Gioca ancora per vincere più stelle.", W / 2, 294, LILAC, 1, 0);
    pill(190, 350, 200, 48, "Gioca ancora", K_AGAIN, 0, SUN, DARK);
    pill(410, 350, 200, 48, "Altri giochi", K_MENU, 0, 0xffffff, DARK);
}

static void draw(void)
{
    if (!(scr = SDL_GetWindowSurface(win))) return;
    Uint32 t = SDL_GetTicks();
    nitems = 0;
    SDL_FillRect(scr, NULL, rgb(scr, NIGHT));
    int inside = mode != EXPLORE && mode != MENU;      /* a game goes back to the games, the first screens end the program */
    put((inside ? back : home)[is_hover()], scr, 12, 2); add(inside ? K_MENU : K_HOME, 0, (SDL_Rect){20, 10, 118, 44});
    rbox(200, 10, 216, 44, 22, PLUM);
    for (int i = 0; i < 2; i++) {
        int on = (mode != EXPLORE) == i, x = 203 + i * 105;
        if (on || is_hover()) rbox(x, 13, 105, 38, 19, on ? SUN : MAUVE);
        text(f18, i ? "Gioca" : "Esplora", x + 52, 21, on ? DARK : WHITE, 1, 0);
        add(K_TAB, i, (SDL_Rect){x, 13, 105, 38});
    }
    if (mode == QUIZ) {
        int w; TTF_SizeUTF8(f18, GNAME[game], &w, NULL);
        text(w <= 134 ? f18 : f15, GNAME[game], 430, w <= 134 ? 21 : 23, WHITE, 0, 136);
        for (int i = 0; i < ROUND; i++) disc(scr, 576 + i * 22, 32, i == turn ? 9 : 7, i < turn || (i == turn && solved) ? (right[i] ? GOOD : BAD) : i == turn ? SUN : MAUVE);
    } else text(f20, mode == EXPLORE ? "Italia" : mode == LIGHT || (mode == END && game == ACCENDI) ? GNAME[game] : "Giochi con la mappa", 434, 20, WHITE, 0, 340);
    if (mode == MENU) draw_menu();
    else if (mode == END && game != ACCENDI) draw_end();
    else {
        draw_map();
        if (mode == EXPLORE) panel_explore(); else if (mode == QUIZ) panel_quiz(); else if (mode == LIGHT) panel_light(); else panel_end();
    }
    draw_toast(mode == MENU || mode == END ? W / 2 : VX + VW / 2, 418);
    SDL_UpdateWindowSurface(win);
    if (getenv("EEE_TIMES")) { printf("page %d drawn in %u ms\n", mode, SDL_GetTicks() - t); fflush(stdout); }
}
/* only the map, when the pointer moves over it */
static void draw_view(void)
{
    if (!(scr = SDL_GetWindowSurface(win))) return;
    Uint32 t = SDL_GetTicks();
    SDL_Rect r = {VX, VY, VW, VH};
    SDL_SetClipRect(scr, &r);
    draw_map();
    draw_toast(VX + VW / 2, 418);
    SDL_SetClipRect(scr, NULL);
    SDL_UpdateWindowSurfaceRects(win, &r, 1);
    if (getenv("EEE_TIMES")) { printf("map drawn in %u ms\n", SDL_GetTicks() - t); fflush(stdout); }
}

/* ---------------------------------------------------------------- games */
static void shuffle(int *a, int n) { for (int i = n - 1; i > 0; i--) { int j = rand() % (i + 1), t = a[i]; a[i] = a[j]; a[j] = t; } }
static void question(void)
{
    tries = solved = wrong = 0;
    over = 0;
    memset(gone, 0, sizeof gone);
    answer = game == CITTA ? CITY[asked[turn]].region : asked[turn];
    if (game == NOME || game == CAPOLUOGO) {
        int a[20], n = 0;
        for (int i = 1; i <= 20; i++) if (i != answer) a[n++] = i;
        shuffle(a, n);
        for (int i = 0, k = 0; i < n && k < 1; i++) if (REG[answer].near >> a[i] & 1) { int t = a[k]; a[k] = a[i]; a[i] = t; k++; }     /* one neighbour, to think a little */
        option[0] = answer; option[1] = a[0]; option[2] = a[1]; option[3] = a[2];
        shuffle(option, 4);
    }
    if (getenv("EEE_TIMES")) { printf("answer %d at %d %d option %d\n", answer, VX + REG[answer].x, VY + REG[answer].y, option[0] == answer ? 0 : option[1] == answer ? 1 : option[2] == answer ? 2 : 3); fflush(stdout); }
}
static void next_light(void)
{
    answer = order[turn];
    tries = wrong = 0;
    asked_at = SDL_GetTicks();
    if (getenv("EEE_TIMES")) { printf("light %d at %d %d\n", answer, VX + REG[answer].x, VY + REG[answer].y); fflush(stdout); }
}
static void start_game(int g)
{
    game = g; turn = points = newbest = 0;
    toast_end = 0; sel = over = 0; zoom = 0; city = -1;
    memset(right, 0, sizeof right);
    if (g == ACCENDI) {
        for (int i = 0; i < 20; i++) order[i] = i + 1;
        shuffle(order, 20);
        memset(lit, 0, sizeof lit);
        errors = streak = score = gain = last_found = seconds = 0;
        mode = LIGHT;
        next_light();
        started = asked_at;
        return;
    }
    int n = 0;
    if (g == CITTA) { for (int i = 0; i < NCITY; i++) order[n++] = i; }
    else for (int i = 1; i <= 20; i++) order[n++] = i;
    shuffle(order, n);
    for (int i = 0, k = 0; k < ROUND; i++) {
        int twice = 0;                          /* never the same region twice in one round */
        for (int j = 0; g == CITTA && j < k; j++) twice |= CITY[asked[j]].region == CITY[order[i]].region;
        if (!twice) asked[k++] = order[i];
    }
    mode = QUIZ;
    question();
}
static void finish(void)
{
    int n = stars_now();
    if (game == ACCENDI) {
        newbest = (Uint32)score > keep.points;
        if (newbest) { keep.points = (Uint32)score; keep.time = (Uint32)seconds; }
    } else {
        newbest = points > keep.best[game];
        if (newbest) keep.best[game] = (Uint8)points;
    }
    if (newbest || n > keep.stars[game]) { keep.stars[game] = (Uint8)SDL_max(n, keep.stars[game]); store_keep(); }
    ripasso_salva(); fatto_bene("italia", n == 3); suono(SU_WIN);
    mode = END;
}
/* the question goes to the Ripasso: a missed one comes back on other days (ripasso.h) */
static void remember(int good)
{
    char key[24], p[20], q[120];
    const char *no[3];
    int other[19], n = 0, cap = game == CAPOLUOGO, town = game == CITTA;
    for (int i = 1; i <= 20; i++) if (i != answer) other[n++] = i;
    shuffle(other, n);
    for (int i = 0; i < n; i++) if (REG[answer].near >> other[i] & 1) { int t = other[0]; other[0] = other[i]; other[i] = t; break; }      /* one neighbour */
    for (int i = 0; i < 3; i++) no[i] = cap ? REG[other[i]].capital : REG[other[i]].name;
    snprintf(key, sizeof key, "%s%d", cap ? "cap" : town ? "citta" : "reg", town ? asked[turn] : answer);
    snprintf(p, sizeof p, "italia#%d", answer);
    if (cap) snprintf(q, sizeof q, "%s: qual è il capoluogo?", REG[answer].name);
    else if (town) snprintf(q, sizeof q, "%s: in quale regione si trova?", CITY[asked[turn]].name);
    else snprintf(q, sizeof q, "Che regione è quella gialla?");
    ripasso("italia", key, good, R_SCELTA, town ? NULL : p, q, cap ? REG[answer].capital : REG[answer].name, no[0], no[1], no[2]);
}
static void try_answer(int r, int opt)
{
    if (solved) return;
    suono(r == answer ? SU_GOOD : SU_BAD);
    if (!tries) remember(r == answer);
    if (r == answer) { solved = 1; wrong = 0; if (!tries) { points++; right[turn] = 1; } }
    else {
        if (opt >= 0) gone[opt] = 1;
        wrong = r;
        if (++tries == 2) { solved = 2; }
    }
}
static void go_on(void)
{
    if (!solved) return;
    if (++turn == ROUND) { finish(); return; }
    question();
}
/* 100 points and up to 100 more for being quick, times the series; few points after a mistake */
static void try_light(int r)
{
    if (lit[r]) return;
    if (r != answer) { if (tries > 1) return; suono(SU_BAD); if (!tries) remember(0); wrong = r; tries++; errors++; streak = 0; last_found = 0; return; }
    int took = (int)(SDL_GetTicks() - asked_at) / 100;                          /* tenths of a second */
    if (!tries) remember(1);
    if (!tries) { streak++; gain = (100 + SDL_clamp(120 - took, 0, 100)) * SDL_min(streak, 5); }
    else gain = tries == 1 ? 20 : 0;
    score += gain; suono(tries ? SU_CLICK : streak % 5 ? SU_GOOD : SU_STAR);
    lit[r] = tries ? 2 : 1;
    last_found = r;
    seconds = (int)(SDL_GetTicks() - started) / 1000;
    if (++turn == 20) finish(); else next_light();
}

/* ---------------------------------------------------------------- pointer and keys */
static int at(int x, int y)
{
    for (int i = nitems - 1; i >= 0; i--) if (SDL_PointInRect(&(SDL_Point){x, y}, &items[i].r)) return i;
    return -1;
}
static int in_view(int x, int y) { return x >= VX && y >= VY && x < VX + VW && y < VY + VH; }
static int city_at(int x, int y)
{
    int best = -1, bd = 1 << 30;
    if (!want_dots()) return -1;
    for (int i = 0; i < NCITY; i++) if (CITY[i].region == sel) {
        int cx = VX + CITY[i].x, cy = VY + CITY[i].y, w;
        TTF_SizeUTF8(f16, CITY[i].name, &w, NULL);
        SDL_Rect n = {CITY[i].side == 0 ? cx + 9 : CITY[i].side == 1 ? cx - 17 - w : cx - w / 2 - 4, CITY[i].side < 2 ? cy - 12 : CITY[i].side == 2 ? cy - 33 : cy + 9, w + 8, 24};
        int d = (x - cx) * (x - cx) + (y - cy) * (y - cy);
        if (SDL_PointInRect(&(SDL_Point){x, y}, &n)) d = SDL_min(d, 60);
        if (d < 18 * 18 && d < bd) { bd = d; best = i; }
    }
    return best;
}
static void pick(int r) { sel = r; city = -1; over_city = -1; }
static void click_map(int x, int y)
{
    int r = region_at(x - VX, y - VY), c = city_at(x, y);
    if (mode == EXPLORE) {
        if (c >= 0) { city = c; if (!keep.seen[c]) { suono(SU_POP); keep.seen[c] = 1; store_keep(); if (seen_count(sel) == city_count(sel)) say("Hai scoperto tutte le città!"); } }
        else if (zoom) { if (r && r != sel) pick(r); }
        else if (r && r == sel) zoom = 1;
        else pick(r);
    } else if (mode == QUIZ && (game == TROVA || game == CITTA) && r) try_answer(r, -1);
    else if (mode == LIGHT && r) try_light(r);
}
/* returns 0 to leave the app */
static int press(int kind, int arg)
{
    switch (kind) {
    case K_HOME: return 0;
    case K_TAB: toast_end = 0; over = 0; mode = arg ? MENU : EXPLORE; if (!arg) { zoom = 0; pick(0); } break;
    case K_GAME: start_game(arg); break;
    case K_ZOOM: zoom = 1; break;
    case K_ALL: zoom = 0; city = -1; break;
    case K_PREV: pick(sel == 1 ? 20 : sel - 1); break;
    case K_NEXT: pick(sel == 20 ? 1 : sel + 1); break;
    case K_ANSWER: try_answer(option[arg], arg); break;
    case K_GO: go_on(); break;
    case K_AGAIN: start_game(game); break;
    case K_MENU: mode = MENU; break;
    }
    return 1;
}
static int key(SDL_KeyboardEvent *k)
{
    SDL_Keycode s = k->keysym.sym;
    if (kit_key(k)) return 1;
    if (k->repeat) return 1;
    if (s == SDLK_ESCAPE) {
        if (mode == EXPLORE && zoom) return press(K_ALL, 0);
        if (mode == EXPLORE && sel) { pick(0); return 1; }
        if (mode == EXPLORE) return 0;
        return mode == MENU ? press(K_TAB, 0) : press(K_MENU, 0);
    }
    if (s == SDLK_RETURN || s == SDLK_KP_ENTER || s == SDLK_SPACE) {
        if (mode == QUIZ) go_on();
        else if (mode == END) press(K_AGAIN, 0);
        else if (mode == EXPLORE && sel) zoom = 1;
    }
    if (mode == EXPLORE && sel && s == SDLK_LEFT) press(K_PREV, 0);
    if (mode == EXPLORE && sel && s == SDLK_RIGHT) press(K_NEXT, 0);
    if (mode == QUIZ && !solved && (game == NOME || game == CAPOLUOGO) && s >= SDLK_1 && s <= SDLK_4 && !gone[s - SDLK_1]) press(K_ANSWER, s - SDLK_1);
    return 1;
}
static void follow(int x, int y)                /* what is under the pointer */
{
    over = over_city = 0;
    over_city = in_view(x, y) ? city_at(x, y) : -1;
    if (in_view(x, y) && (mode == EXPLORE || mode == LIGHT || (mode == QUIZ && !solved && (game == TROVA || game == CITTA))) && over_city < 0) { use_map(want_dots() ? sel : 0); over = region_at(x - VX, y - VY); }
}

/* ---------------------------------------------------------------- the "?" */
static void help_tips(void)
{
    if (mode == EXPLORE) {
        aiuto_example("esempio_italia", "Una carta dell’Italia da esplorare: venti regioni e le loro città.");
        aiuto_area(VX, VY, VW, VH, zoom ? "Clicca i puntini per scoprire le città. Il puntino più grande è il capoluogo." : "Clicca una regione per conoscerla.");
        aiuto_area(PX, VY, PW, VH, "Qui leggi com’è fatta: abitanti, grandezza, mare e una curiosità.");
        aiuto_item(K_ZOOM, -1, "Avvicinati alla regione e vedi le sue città.");
        aiuto_item(K_ALL, -1, "Torna a tutta l’Italia.");
        aiuto_item(K_NEXT, -1, "Le frecce passano da una regione all’altra.");
        aiuto_item(K_TAB, 1, "Quando ti senti pronto, qui ci sono i giochi.");
        aiuto_key("Clic", "sceglie regione o città");
        aiuto_key("Destra, sinistra", "la regione dopo o prima");
        aiuto_key("Invio o Spazio", "vede le città della regione");
        aiuto_key("Esc", "torna indietro, poi chiude Italia");
    } else if (mode == MENU) {
        aiuto_say("Cinque giochi con la mappa.");
        aiuto_item(K_GAME, -1, "Clicca un gioco. Prima di giocare puoi ripassare in Esplora.");
        aiuto_key("Clic", "apre un gioco");
    } else if (mode == QUIZ) {
        aiuto_first(game == TROVA || game == CITTA ? "trova" : "quiz");
        aiuto_area(PX, VY, PW, VH, "Leggi la domanda qui.");
        if (game == TROVA || game == CITTA) aiuto_area(VX, VY, VW, VH, "Clicca il posto giusto sulla mappa.");
        aiuto_item(K_ANSWER, -1, "Clicca la risposta giusta.");
        aiuto_say("Sono dieci domande. Se sbagli non perdi niente: ti faccio vedere qual era.");
        aiuto_key("Clic", "risponde");
        if (game == NOME || game == CAPOLUOGO) aiuto_key("1 - 4", "rispondono con il numero");
        aiuto_key("Invio o Spazio", "alla prossima domanda");
    } else if (mode == LIGHT) {
        aiuto_first("accendi");
        aiuto_say("Accendi tutte le regioni: clicca quella che ti chiedo. Più sei veloce e meno sbagli, più punti fai.");
        aiuto_key("Clic", "accende una regione");
    } else { aiuto_say("Puoi rigiocare quando vuoi: resta sempre il risultato migliore."); aiuto_key("Invio", "gioca ancora"); }
}

int main(void)
{
    kit_start("Italia");
    aiuto_tell = help_tips;
    srand((unsigned)time(NULL) ^ (unsigned)getpid());
    const char *seed = getenv("EEE_SEED");
    if (seed) srand((unsigned)atoi(seed));
    f13 = font("Rubik-Medium", 13);
    for (int a = 1; a <= 20; a++) for (int b = 1; b <= 20; b++) if ((REG[a].near >> b & 1) && PALOF[a] == PALOF[b]) fprintf(stderr, "same colour: %s, %s\n", REG[a].name, REG[b].name);
    zone0 = pic("italia_00"); zone = zone0; zoned = 0;
    view = SDL_CreateRGBSurfaceWithFormat(0, VW, VH, 32, SDL_PIXELFORMAT_XRGB8888);
    home[0] = pic("b_esci"); home[1] = pic("b_esci_f"); back[0] = pic("b_indietro"); back[1] = pic("b_indietro_f");
    arrow[0][0] = pic("b_prima"); arrow[0][1] = pic("b_prima_f"); arrow[1][0] = pic("b_dopo"); arrow[1][1] = pic("b_dopo_f");
    star[0] = pic("italia_stella0"); star[1] = pic("italia_stella1");
    for (int i = 0; i < 2; i++) star_s[i] = smaller(star[i], 26, 26);
    for (int i = 0; i < NGAME; i++) { char s[20]; snprintf(s, sizeof s, "italia_g%d", i); icon[i] = pic(s); }
    load_keep();
    printf("italia ready after %u ms\n", SDL_GetTicks()); fflush(stdout);
    draw();
    for (;;) {
        SDL_Event ev;
        int again = 0, map = 0, moved = 0, mx = 0, my = 0;
        if (SDL_WaitEventTimeout(&ev, mode == LIGHT ? 200 : 400)) do switch (ev.type) {
            case SDL_QUIT: return 0;
            case SDL_WINDOWEVENT: again = 1; break;
            case SDL_KEYDOWN: if (!key(&ev.key)) return 0; again = 1; break;
            case SDL_MOUSEMOTION: moved = 1; mx = ev.motion.x; my = ev.motion.y; break;
            case SDL_MOUSEBUTTONDOWN: {
                if (ev.button.button != SDL_BUTTON_LEFT) break;
                int x = ev.button.x, y = ev.button.y, i = at(x, y);
                moved = 0;
                if (i >= 0) { if (!press(items[i].kind, items[i].arg)) return 0; }
                else if (in_view(x, y) && mode != MENU && mode != END) click_map(x, y);
                again = 1;
                draw();                         /* the buttons may have changed place */
                hover = at(x, y);
                if (mode != MENU && mode != END) follow(x, y);
                break; }
        } while (SDL_PollEvent(&ev));
        if (moved) {
            int h = at(mx, my), o = over, c = over_city;
            if (h != hover) { hover = h; again = 1; }
            if (mode != MENU && mode != END) { follow(mx, my); if (o != over || c != over_city) map = 1; }
        }
        if (toast_end && SDL_TICKS_PASSED(SDL_GetTicks(), toast_end)) { toast_end = 0; again = 1; }
        if (mode == LIGHT && (int)(SDL_GetTicks() - started) / 1000 != seconds) {
            seconds = (int)(SDL_GetTicks() - started) / 1000;
            if (!again && (scr = SDL_GetWindowSurface(win))) { draw_clock(); SDL_UpdateWindowSurfaceRects(win, &CLOCK, 1); }
        }
        if (again) draw(); else if (map) draw_view();
    }
}
