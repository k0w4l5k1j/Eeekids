/* Sudoku: three sizes, three levels, numbers or space pictures. Every puzzle can be solved by looking, never by guessing,
   so "Aiuto" can always say where to look and why. */
#include "kit.h"
#include <stddef.h>
#define NLV 4
#include "suoni.h"
#include "premi.h"
#include "comune.h"

#define BX 24
#define BY 70
#define SIDE 396
#define PX 444
#define PW 336
#define NUNDO 300

enum { MENU, PLAY, PARTY, END };
enum { K_BACK, K_SIZE, K_LEVEL, K_LOOK, K_START, K_GOON, K_CELL, K_NUM, K_NOTES, K_ERASE, K_UNDO, K_HELP, K_CHECK, K_AGAIN, K_MENU, K_REDO };
enum { IN_BOX, IN_ROW, IN_COL, ALONE, THINK };
enum { RED = 0xd3203f, BLUE = 0x2459d6 };

typedef struct { SDL_Rect r; int kind, arg; } Item;
typedef struct { Uint8 val[81]; Uint16 note[81]; } Grid;

static const int SIZE[3] = {4, 6, 9};
static const char *SNAME[3] = {"Piccolo", "Medio", "Grande"}, *LNAME[NLV] = {"Facile", "Medio", "Difficile", "Esperto"};
static const int LEAVE[3][NLV] = {{8, 6, 4, 4}, {20, 15, 10, 8}, {44, 34, 26, 23}};       /* numbers that stay, more or less */
static const SDL_Color YELLOW = {255, 212, 92, 255};

static SDL_Surface *plain, *home[2], *back[2], *star[2], *sym[6], *sym_c[6], *sym_n[6], *sym_k[2][6];
static TTF_Font *f34, *f26, *f13, *f44;
static Item items[130];
static int nitems, hover = -1, mode;
/* kept between uses, with the puzzle that was left */
static struct {
    char mark[8];
    int size, level, look, playing, hints;
    Uint32 msec;
    Uint8 sol[81], given[81];
    Grid g;
    Uint32 best[3][3];
    Uint8 stars[3][3];
    int solved;
    Uint32 best4[3];                            /* Esperto: at the end, so that earlier files still open */
    Uint8 stars4[3];
} k = {.mark = "SUDOKU1", .size = 0};
static Uint32 *best_of(int s, int l) { return l < 3 ? &k.best[s][l] : &k.best4[s]; }
static Uint8 *stars_of(int s, int l) { return l < 3 ? &k.stars[s][l] : &k.stars4[s]; }
static Grid undo[NUNDO], redo[NUNDO];
static int nundo, nredo, sel, notes, bad[81], help_why, help_cell = -1, help_val, newbest;
static char info[220];
static Uint32 party_at;
static int msize = 0, mlevel;                   /* chosen in the menu; k.size and k.level belong to the puzzle that is being solved */

/* ---------------------------------------------------------------- the puzzle */
static int N, BW, BH;                           /* cells in a line, size of a box */
static void set_size(int s) { N = SIZE[s]; BW = s == 0 ? 2 : 3; BH = s == 2 ? 3 : 2; }
static int unit_cell(int kind, int u, int i)    /* cell i of a box, row or column */
{
    if (kind == IN_ROW) return u * N + i;
    if (kind == IN_COL) return i * N + u;
    return (u / BH * BH + i / BW) * N + u % BH * BW + i % BW;
}
static int unit_of(int kind, int c)
{
    int r = c / N, q = c % N;
    return kind == IN_ROW ? r : kind == IN_COL ? q : r / BH * BH + q / BW;
}
static int peers(int a, int b) { return a != b && (a / N == b / N || a % N == b % N || unit_of(IN_BOX, a) == unit_of(IN_BOX, b)); }
static int free_for(const Uint8 *v, int c)      /* bit n: n can stay in this cell */
{
    int m = (2 << N) - 2;
    for (int kind = IN_BOX; kind <= IN_COL; kind++) { int u = unit_of(kind, c); for (int i = 0; i < N; i++) m &= ~(1 << v[unit_cell(kind, u, i)]); }
    return m & ~1;
}
/* what can be ruled out by thinking: a number that fits only in one line of a box (or one box of a line) leaves the rest of that line,
   and two cells with the same two numbers keep them for themselves. Returns 1 when something went away. */
static int rule_out(int *can)
{
    int gone = 0;
    for (int kind = IN_BOX; kind <= IN_COL; kind++) for (int u = 0; u < N; u++) {
        int cell[9];
        for (int i = 0; i < N; i++) cell[i] = unit_cell(kind, u, i);
        for (int n = 1; n <= N; n++) {
            int at[9], m = 0;
            for (int i = 0; i < N; i++) if (can[cell[i]] >> n & 1) at[m++] = cell[i];
            if (m < 2) continue;
            for (int other = IN_BOX; other <= IN_COL; other++) {
                int same = other != kind;
                for (int i = 1; i < m; i++) same &= unit_of(other, at[i]) == unit_of(other, at[0]);
                if (!same) continue;
                for (int i = 0, o = unit_of(other, at[0]); i < N; i++) { int c = unit_cell(other, o, i); if (unit_of(kind, c) != u && can[c] >> n & 1) { can[c] &= ~(1 << n); gone = 1; } }
            }
        }
        for (int i = 0; i < N; i++) for (int j = i + 1; j < N; j++) {
            int m = can[cell[i]];
            if (!m || m != can[cell[j]] || !(m & (m - 1)) || (m & (m - 1) & ((m & (m - 1)) - 1))) continue;       /* exactly two numbers */
            for (int q = 0; q < N; q++) if (q != i && q != j && can[cell[q]] & m) { can[cell[q]] &= ~m; gone = 1; }
        }
    }
    return gone;
}
/* a number that can be found by looking; "most" says which ways are allowed; thought: it needed rule_out */
static int thought;
static int find_step(const Uint8 *v, int most, int *cell, int *val, int *why)
{
    int can[81];
    for (int c = 0; c < N * N; c++) can[c] = v[c] ? 0 : free_for(v, c);
    thought = 0;
    do {
    for (int kind = IN_BOX; kind <= IN_COL && kind <= most; kind++) for (int u = 0; u < N; u++) for (int n = 1; n <= N; n++) {
        int at = -1, k2 = 0;
        for (int i = 0; i < N; i++) { int c = unit_cell(kind, u, i); if (can[c] >> n & 1) { at = c; k2++; } }
        if (k2 == 1) { *cell = at; *val = n; *why = kind; return 1; }
    }
    if (most >= ALONE || N == 4) for (int c = 0; c < N * N; c++) if (can[c] && !(can[c] & (can[c] - 1))) {
        *cell = c; *why = ALONE;
        for (*val = 1; can[c] >> *val != 1; ) ++*val;
        return 1;
    }
    thought = 1;
    } while (most >= THINK && rule_out(can));
    return 0;
}
static int solvable(const Uint8 *v, int most)
{
    Uint8 t[81];
    int c, n, w, left = 0;
    memcpy(t, v, 81);
    for (int i = 0; i < N * N; i++) left += !t[i];
    while (left && find_step(t, most, &c, &n, &w)) { t[c] = (Uint8)n; left--; }
    return !left;
}
static int fill_all(Uint8 *v)                   /* a whole random grid */
{
    int c = -1, few = 99, m = 0;
    for (int i = 0; i < N * N; i++) if (!v[i]) {
        int f = free_for(v, i), q = 0;
        for (int b = f; b; b &= b - 1) q++;
        if (q < few) { few = q; c = i; m = f; }
    }
    if (c < 0) return 1;
    int first = rand() % N;
    for (int i = 0; i < N; i++) {
        int n = 1 + (first + i) % N;
        if (m >> n & 1) { v[c] = (Uint8)n; if (fill_all(v)) return 1; }
    }
    v[c] = 0;
    return 0;
}
static void make(int size, int level)
{
    static const int MOST[NLV] = {IN_BOX, IN_COL, ALONE, THINK};
    int order[81], bestn = 99;
    Uint8 v[81];
    set_size(size);
    for (int turn = 0; turn < (level >= 2 ? 4 : 1); turn++) {       /* the hard ones: the emptiest of some */
        int count = N * N;
        Uint8 sol[81] = {0};
        fill_all(sol);
        memcpy(v, sol, 81);
        for (int i = 0; i < N * N; i++) order[i] = i;
        for (int i = N * N - 1; i > 0; i--) { int j = rand() % (i + 1), t = order[i]; order[i] = order[j]; order[j] = t; }
        for (int i = 0; i < N * N && count > LEAVE[size][level]; i++) {
            Uint8 old = v[order[i]];
            v[order[i]] = 0;
            if (solvable(v, MOST[level])) count--; else v[order[i]] = old;
        }
        if (count < bestn) { bestn = count; memcpy(k.sol, sol, 81); memcpy(k.given, v, 81); }
    }
    memset(&k.g, 0, sizeof k.g);
    memcpy(k.g.val, k.given, 81);
    if (getenv("EEE_TIMES")) { printf("%d numbers given, made after %u ms\n", bestn, SDL_GetTicks()); fflush(stdout); }
}

/* ---------------------------------------------------------------- saving */
static void path(char *p, size_t n) { const char *h = getenv("HOME"); snprintf(p, n, "%s/.sudoku", h ? h : "/tmp"); }
static void load(void)
{
    char p[700];
    static typeof(k) t;
    path(p, sizeof p);
    FILE *f = fopen(p, "rb");
    if (!f) return;
    int ok = fread(&t, 1, sizeof t, f) >= offsetof(typeof(k), best4) && !memcmp(t.mark, k.mark, 8) && t.size >= 0 && t.size < 3 && t.level >= 0 && t.level < NLV;
    fclose(f);
    for (int i = 0; ok && i < 81; i++) ok = t.sol[i] <= SIZE[t.size] && t.given[i] <= SIZE[t.size] && t.g.val[i] <= SIZE[t.size];
    if (!ok) return;
    k = t;
    k.look = !!k.look;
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

/* ---------------------------------------------------------------- shapes */
static Uint32 *row(SDL_Surface *s, int y) { return (Uint32 *)((Uint8 *)s->pixels + y * s->pitch); }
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
static void clock_text(char *s, size_t n, Uint32 ms) { ms /= 1000; if (ms >= 3600) snprintf(s, n, "%u:%02u:%02u", ms / 3600, ms / 60 % 60, ms % 60); else snprintf(s, n, "%u:%02u", ms / 60, ms % 60); }
static int pictures(void) { return k.look && k.size < 2; }
/* what a number is called in the sentences */
static const char *called(int n)
{
    static const char *P[6] = {"il sole", "la luna", "il razzo", "il pianeta", "la stella", "l’alieno"};
    static char s[20];
    if (pictures()) return P[n - 1];
    snprintf(s, sizeof s, n == 1 || n == 8 ? "l’%d" : "il %d", n);
    return s;
}
static void centred(SDL_Surface *s, int x, int y) { put(s, scr, x - s->w / 2, y - s->h / 2); }

/* ---------------------------------------------------------------- drawing */
static void header(const char *s, int inside)
{
    put((inside ? back : home)[is_hover()], scr, 12, 2);
    add(K_BACK, 0, (SDL_Rect){20, 10, 118, 44});
    text(f28, s, 204, 14, WHITE, 0, 420);
}
static void draw_clock(void)
{
    char t[20];
    SDL_Rect r = {690, 12, 100, 40};
    SDL_BlitSurface(plain, &r, scr, &(SDL_Rect){r.x, r.y, 0, 0});
    clock_text(t, sizeof t, k.msec);
    text(f20, t, 780, 20, WHITE, 2, 0);
}
static void draw_cell(int c)
{
    int q = SIDE / N, x = BX + c % N * q, y = BY + c / N * q, v = k.g.val[c], same = k.g.val[sel];
    Uint32 bg = 0xffffff;
    int in_help = help_cell >= 0 && help_why != ALONE && unit_of(help_why, c) == unit_of(help_why, help_cell);
    if (mode == PLAY) {
        if (peers(c, sel)) bg = 0xf0e6fb;
        if (v && v == same) bg = 0xd8c0f4;
        if (in_help) bg = 0xc9f0d4;
        if (c == help_cell && help_why == ALONE) bg = 0x8fe0a6;
        if (is_hover() && c != sel) bg = mix(bg, SUN, 110);
        if (c == sel) bg = SUN;
    } else if (mode == PARTY) {
        int t = (int)(SDL_GetTicks() - party_at) - (c % N + c / N) * 60;
        bg = t < 0 ? 0xffffff : t < 260 ? SUN : 0xd6f5de;
    }
    if (bad[c]) bg = c == sel ? 0xffb03c : 0xffc9d0;
    box(scr, (SDL_Rect){x + 1, y + 1, q - 1, q - 1}, bg);
    if (v) {
        if (pictures()) {
            centred(sym_c[v - 1], x + q / 2, y + q / 2);
            if (k.given[c]) disc(scr, x + 9, y + 9, 3.5, 0xa58cc4);       /* it was there from the start */
        } else {
            char s[12];
            TTF_Font *f = N == 9 ? f26 : N == 6 ? f34 : f44;
            int clash = 0;
            for (int i = 0; i < N * N; i++) clash |= k.g.val[i] == v && peers(i, c);
            snprintf(s, sizeof s, "%d", v);
            Uint32 col = clash || bad[c] ? RED : k.given[c] ? NIGHT : BLUE;
            text(f, s, x + q / 2 + 1, y + (q - TTF_FontHeight(f)) / 2 + 1, (SDL_Color){(Uint8)(col >> 16), (Uint8)(col >> 8), (Uint8)col, 255}, 1, 0);
        }
        if (pictures()) for (int i = 0; i < N * N; i++) if (k.g.val[i] == v && peers(i, c)) {
            for (int e = 0; e < 3; e++) { box(scr, (SDL_Rect){x + 1 + e, y + 1 + e, q - 1 - 2 * e, 1}, RED); box(scr, (SDL_Rect){x + 1 + e, y + q - 1 - e, q - 1 - 2 * e, 1}, RED); box(scr, (SDL_Rect){x + 1 + e, y + 1 + e, 1, q - 1 - 2 * e}, RED); box(scr, (SDL_Rect){x + q - 1 - e, y + 1 + e, 1, q - 1 - 2 * e}, RED); }
            break;
        }
    } else for (int n = 1; n <= N; n++) if (k.g.note[c] >> n & 1) {
        int cols = N == 4 ? 2 : 3, rows = N == 9 ? 3 : 2, nx = x + q * (2 * ((n - 1) % cols) + 1) / (2 * cols), ny = y + q * (2 * ((n - 1) / cols) + 1) / (2 * rows);
        char s[12];
        if (pictures()) { centred(sym_n[n - 1], nx, ny); continue; }
        snprintf(s, sizeof s, "%d", n);
        TTF_Font *f = N == 9 ? f13 : f18;
        text(f, s, nx + 1, ny - TTF_FontHeight(f) / 2 + 1, (SDL_Color){105, 80, 140, 255}, 1, 0);
    }
    add(K_CELL, c, (SDL_Rect){x, y, q, q});
}
static void draw_board(void)
{
    int q = SIDE / N;
    rbox(BX - 5, BY - 5, SIDE + 11, SIDE + 11, 8, PLUM);
    box(scr, (SDL_Rect){BX, BY, SIDE + 1, SIDE + 1}, 0xb9a6d3);
    for (int c = 0; c < N * N; c++) draw_cell(c);
    for (int i = 0; i <= N; i++) {
        if (i % BW == 0) box(scr, (SDL_Rect){BX + i * q - 1, BY - 1, 3, SIDE + 3}, NIGHT);
        if (i % BH == 0) box(scr, (SDL_Rect){BX - 1, BY + i * q - 1, SIDE + 3, 3}, NIGHT);
    }
}
static void draw_play(void)
{
    char s[80];
    int cols = N == 4 ? 2 : 3, kw = N == 4 ? 112 : 72, kh = N == 9 ? 56 : 88;
    put(plain, scr, 0, 0);
    nitems = 0;
    snprintf(s, sizeof s, "Sudoku %d × %d, %s", N, N, LNAME[k.level]);
    header(s, 1);
    draw_clock();
    draw_board();
    for (int n = 1; n <= N; n++) {
        int x = PX + (n - 1) % cols * (kw + 8), y = BY - 4 + (n - 1) / cols * (kh + 8), left = N;
        for (int c = 0; c < N * N; c++) left -= k.g.val[c] == n;
        if (is_hover()) rbox(x - 3, y - 3, kw + 6, kh + 6, 17, SUN);
        rbox(x, y, kw, kh, 14, left <= 0 ? PLUM : is_hover() ? 0xffffff : CREAM);
        if (pictures()) {  SDL_Surface *p = kh > 80 && kw > 100 ? sym_k[0][n - 1] : sym_k[1][n - 1]; SDL_SetSurfaceAlphaMod(p, left <= 0 ? 80 : 255); put(p, scr, x + (kw - p->w) / 2, y + (kh - p->h) / 2); }
        else {
            snprintf(s, sizeof s, "%d", n);
            TTF_Font *f = kh > 60 ? f34 : f28;
            text(f, s, x + kw / 2, y + (kh - TTF_FontHeight(f)) / 2 + (kh > 60 ? 0 : 1), left <= 0 ? LILAC : DARK, 1, 0);
        }
        add(K_NUM, n, (SDL_Rect){x, y, kw, kh});
    }
    int bx = PX + 248, bw = 88;
    pill(bx, BY - 4, bw, 56, notes ? "Note sì" : "Note", K_NOTES, 0, notes ? SUN : MAUVE, notes ? DARK : WHITE);
    pill(bx, BY + 60, bw, 56, "Gomma", K_ERASE, 0, MAUVE, WHITE);
    for (int i = 0; i < 2; i++) {               /* undo and redo, the arrows of every program */
        int x = bx + i * 46, on = i ? nredo > 0 : nundo > 0;
        if (on && is_hover()) rbox(x - 3, BY + 121, 48, 62, 17, SUN);
        rbox(x, BY + 124, 42, 56, 14, on ? MAUVE : PLUM);
        aiuto_icon(scr, i ? IC_RIFAI : IC_ANNULLA, x + 9, BY + 140, 24, on ? 0xffffff : 0x8d72ac);
        if (on) add(i ? K_REDO : K_UNDO, 0, (SDL_Rect){x, BY + 124, 42, 56});
    }
    rbox(PX, 262, PW, 134, 18, PLUM);
    para(f18, *info ? info : notes ? "Con le note segni in piccolo i numeri possibili in una casella." : "Ogni riga, ogni colonna e ogni riquadro deve avere tutto, senza ripetizioni.", PX + 16, 274, PW - 32, 24, WHITE);
    pill(PX, 412, 160, 48, "Aiuto", K_HELP, 0, 0x6fd38b, DARK);
    pill(PX + 176, 412, 160, 48, "Controlla", K_CHECK, 0, 0xffffff, DARK);
}
static void draw_menu(void)
{
    static const char SHOW[3][37] = {"1240340223010130", "120050006021030064540010200306061200", ""};
    char s[120], t[32];
    put(plain, scr, 0, 0);
    nitems = 0;
    header("Sudoku", 0);
    for (int i = 0; i < 3; i++) {
        int x = 28 + i * 254, y = 70, on = i == msize;
        if (on || is_hover()) rbox(x - 4, y - 4, 244, 178, 24, on ? SUN : MAUVE);
        rbox(x, y, 236, 170, 20, on ? MAUVE : PLUM);
        int n = SIZE[i], q = 108 / n, bw = i ? 3 : 2, bh = i == 2 ? 3 : 2;
        box(scr, (SDL_Rect){x + 14, y + 16, 109, 109}, 0xb9a6d3);
        for (int c = 0; c < n * n; c++) {
            int cx = x + 14 + c % n * q, cy = y + 16 + c / n * q, v = i < 2 ? SHOW[i][c] - '0' : (c * 7 + c / 9 * 5) % 5 < 2 ? 1 + (c % 9 * 1 + c / 9 * 3 + c / 27) % 9 : 0;
            box(scr, (SDL_Rect){cx + 1, cy + 1, q - 1, q - 1}, 0xffffff);
            if (!v) continue;
            if (k.look && i < 2) { static SDL_Surface *mini[2][6]; if (!mini[i][v - 1]) mini[i][v - 1] = smaller(sym[v - 1], q - 3, q - 3); centred(mini[i][v - 1], cx + q / 2 + 1, cy + q / 2 + 1); }
            else { TTF_Font *f = i == 2 ? f13 : f16; snprintf(t, sizeof t, "%d", v); text(f, t, cx + q / 2 + 1, cy + (q - TTF_FontHeight(f)) / 2 + 1, DARK, 1, 0); }
        }
        for (int e = 0; e <= n; e++) { if (e % bw == 0) box(scr, (SDL_Rect){x + 13 + e * q, y + 15, 2, 111}, NIGHT); if (e % bh == 0) box(scr, (SDL_Rect){x + 13, y + 15 + e * q, 111, 2}, NIGHT); }
        text(f20, SNAME[i], x + 180, y + 34, WHITE, 1, 104);
        snprintf(t, sizeof t, "%d × %d", n, n);
        text(f18, t, x + 180, y + 62, on ? WHITE : LILAC, 1, 0);
        text(f15, i == 0 ? "per iniziare" : i == 1 ? "un passo in più" : "quello classico", x + 118, y + 138, on ? WHITE : LILAC, 1, 0);
        add(K_SIZE, i, (SDL_Rect){x, y, 236, 170});
    }
    for (int i = 0; i < NLV; i++) pill(28 + i * 190, 258, 174, 46, LNAME[i], K_LEVEL, i, i == mlevel ? SUN : PLUM, i == mlevel ? DARK : WHITE);
    if (msize < 2) for (int i = 0; i < 2; i++) pill(232 + i * 172, 320, 164, 40, i ? "Disegni" : "Numeri", K_LOOK, i, i == k.look ? 0xffffff : PLUM, i == k.look ? DARK : WHITE);
    if (*best_of(msize, mlevel)) { clock_text(t, sizeof t, *best_of(msize, mlevel)); snprintf(s, sizeof s, "Il tuo tempo migliore: %s", t); }
    else snprintf(s, sizeof s, "Qui non hai ancora un record");
    text(f16, s, W / 2, 376, LILAC, 1, 0);
    if (k.playing) {
        pill(190, 410, 200, 48, "Nuova partita", K_START, 0, 0xffffff, DARK);
        pill(410, 410, 200, 48, "Continua", K_GOON, 0, SUN, DARK);
    } else pill(300, 410, 200, 48, "Gioca", K_START, 0, SUN, DARK);
}
static int stars_now(void) { return !k.hints ? 3 : k.hints <= 5 ? 2 : 1; }
static void draw_end(void)
{
    char s[120], t[20];
    int n = stars_now();
    put(plain, scr, 0, 0);
    nitems = 0;
    header("Sudoku", 1);
    rbox(150, 80, 500, 376, 26, PLUM);
    text(f28, n == 3 ? "Fantastico!" : n == 2 ? "Molto bene!" : "Ce l’hai fatta!", W / 2, 98, WHITE, 1, 0);
    for (int i = 0; i < 3; i++) put(star[i < n], scr, W / 2 - 124 + i * 88, 146);
    clock_text(t, sizeof t, k.msec);
    snprintf(s, sizeof s, "Tempo %s", t);
    text(f28, s, W / 2, 238, YELLOW, 1, 0);
    text(f16, newbest ? "È il tuo nuovo record!" : "", W / 2, 278, WHITE, 1, 0);
    if (!k.hints) snprintf(s, sizeof s, "Tutto da solo, senza aiuti!"); else snprintf(s, sizeof s, k.hints == 1 ? "Con %d aiuto. Senza aiuti vinci 3 stelle." : "Con %d aiuti. Senza aiuti vinci 3 stelle.", k.hints);
    text(f16, s, W / 2, 308, LILAC, 1, 0);
    snprintf(s, sizeof s, k.solved == 1 ? "È il tuo primo sudoku risolto" : "Sudoku risolti finora: %d", k.solved);
    text(f16, s, W / 2, 334, LILAC, 1, 0);
    pill(190, 386, 200, 48, "Un altro", K_AGAIN, 0, SUN, DARK);
    pill(410, 386, 200, 48, "Scegli", K_MENU, 0, 0xffffff, DARK);
}
static void draw(void)
{
    if (!(scr = SDL_GetWindowSurface(win))) return;
    Uint32 t = SDL_GetTicks();
    if (mode == MENU) draw_menu(); else if (mode == END) draw_end(); else draw_play();
    draw_toast(W / 2, 414);
    SDL_UpdateWindowSurface(win);
    if (getenv("EEE_TIMES")) { printf("page %d drawn in %u ms\n", mode, SDL_GetTicks() - t); fflush(stdout); }
}

/* ---------------------------------------------------------------- playing */
static void ready_to_play(void)
{
    int q = SIDE / SIZE[k.size];
    set_size(k.size);
    for (int i = 0; i < 6; i++) {
        SDL_FreeSurface(sym_c[i]); SDL_FreeSurface(sym_n[i]);
        sym_c[i] = smaller(sym[i], q - 12, q - 12);
        sym_n[i] = smaller(sym[i], q / 3 - 2, q / 3 - 2);
    }
    nundo = nredo = notes = 0; *info = 0; help_cell = -1;
    memset(bad, 0, sizeof bad);
    for (sel = 0; sel < N * N - 1 && k.g.val[sel]; ) sel++;
    mode = PLAY;
}
static void start(void)
{
    make(k.size, k.level);
    k.playing = 1; k.hints = 0; k.msec = 0;
    ready_to_play();
    store();
}
static void remember(void)
{
    if (nundo == NUNDO) memmove(undo, undo + 1, sizeof *undo * (size_t)--nundo);
    undo[nundo++] = k.g; nredo = 0;
}
static void place(int c, int n)
{
    k.g.val[c] = (Uint8)n;
    k.g.note[c] = 0;
    bad[c] = 0;
    for (int i = 0; n && i < N * N; i++) if (peers(i, c)) k.g.note[i] &= (Uint16)~(1 << n);
    help_cell = -1; *info = 0;
    int full = 1;
    for (int i = 0; i < N * N; i++) full &= k.g.val[i] > 0;
    if (!full) { suono(n ? SU_WOOD : SU_CLICK); return; }
    if (memcmp(k.g.val, k.sol, (size_t)(N * N))) { suono(SU_BAD); snprintf(info, sizeof info, "È tutto pieno, ma qualcosa non va. Premi Controlla."); return; }
    int st = stars_now();
    Uint32 *b = best_of(k.size, k.level);
    newbest = !*b || k.msec < *b;
    if (newbest) *b = SDL_max(1, k.msec);
    *stars_of(k.size, k.level) = (Uint8)SDL_max(st, *stars_of(k.size, k.level));
    k.solved++; k.playing = 0; fatto_bene("sudoku", k.size > 0 && k.level >= 2 && k.hints <= 5); suono(SU_WIN);
    store();
    mode = PARTY; party_at = SDL_GetTicks();
}
static void type(int n)                         /* n = 0 rubs out */
{
    if (mode != PLAY || n > N) return;
    if (k.given[sel]) { snprintf(info, sizeof info, "Questa casella c’era già: scegline una vuota."); return; }
    if (n && notes && !k.g.val[sel]) { remember(); k.g.note[sel] ^= (Uint16)(1 << n); *info = 0; return; }
    if (k.g.val[sel] == n && !k.g.note[sel]) { if (!n) return; n = 0; }       /* the same number again takes it away */
    remember();
    place(sel, n);
}
static int find_wrong(void)
{
    int n = 0;
    for (int c = 0; c < N * N; c++) { bad[c] = k.g.val[c] && k.g.val[c] != k.sol[c]; n += bad[c]; }
    return n;
}
static void help(void)
{
    int c, n, w;
    if (help_cell >= 0) {                       /* asked twice: the answer */
        c = help_cell; n = help_val;
        k.hints++;
        remember();
        sel = c;
        place(c, n);
        if (mode == PLAY) { if (pictures()) snprintf(info, sizeof info, "Ecco: qui va %s.", called(n)); else snprintf(info, sizeof info, "Ecco: qui va %s.", called(n)); }
        return;
    }
    if (find_wrong()) { snprintf(info, sizeof info, "Prima correggi le caselle rosse: lì c’è qualcosa di sbagliato."); return; }
    if (!find_step(k.g.val, THINK, &c, &n, &w)) return;
    help_cell = c; help_val = n; help_why = w;
    k.hints++;                                  /* looking for the mistakes counts as a help too: see K_CHECK */
    static const char *WHERE[3] = {"nel riquadro verde", "nella riga verde", "nella colonna verde"};
    if (thought) snprintf(info, sizeof info, "Qui serve un ragionamento. Nella casella verde segna i numeri possibili, poi cerca due caselle con gli stessi due numeri. Premi ancora Aiuto per la risposta.");
    else if (w == ALONE) snprintf(info, sizeof info, "Guarda la casella verde: riga, colonna e riquadro lasciano una sola possibilità. Quale? Premi ancora Aiuto per la risposta.");
    else snprintf(info, sizeof info, "Guarda %s: %s può stare in un posto solo. Dove? Premi ancora Aiuto per la risposta.", WHERE[w], called(n));
}
static int press(int kind, int arg)
{
    switch (kind) {
    case K_BACK: if (mode == MENU) return 0; if (k.playing) store(); mode = MENU; break;
    case K_SIZE: msize = arg; break;
    case K_LEVEL: mlevel = arg; break;
    case K_LOOK: k.look = arg; break;
    case K_START: case K_AGAIN: k.size = msize; k.level = mlevel; start(); break;
    case K_GOON: msize = k.size; mlevel = k.level; ready_to_play(); break;
    case K_MENU: mode = MENU; break;
    case K_CELL: sel = arg; break;
    case K_NUM: type(arg); break;
    case K_NOTES: notes = !notes; *info = 0; break;
    case K_ERASE: type(0); break;
    case K_REDO: if (nredo) { undo[nundo++] = k.g; k.g = redo[--nredo]; memset(bad, 0, sizeof bad); help_cell = -1; *info = 0; } break;
    case K_UNDO: if (nundo) { redo[nredo++] = k.g; k.g = undo[--nundo]; memset(bad, 0, sizeof bad); help_cell = -1; *info = 0; } break;
    case K_HELP: help(); break;
    case K_CHECK: { int n = find_wrong(), some = memcmp(k.g.val, k.given, 81);
        k.hints += n > 0;
        snprintf(info, sizeof info, n == 1 ? "C’è una casella sbagliata, quella rossa." : n ? "Ci sono %d caselle sbagliate, quelle rosse." : some ? "Finora è tutto giusto. Continua così!" : "Non hai ancora scritto niente.", n);
        break; }
    }
    hover = -1;
    return 1;
}
static int key(SDL_KeyboardEvent *e)
{
    SDL_Keycode s = e->keysym.sym;
    if (kit_key(e)) return 1;
    if (s == SDLK_ESCAPE) return e->repeat ? 1 : press(K_BACK, 0);
    if (mode == MENU) {
        if (s == SDLK_LEFT || s == SDLK_RIGHT) press(K_SIZE, (msize + (s == SDLK_LEFT ? 2 : 1)) % 3);
        if (s == SDLK_UP || s == SDLK_DOWN) press(K_LEVEL, (mlevel + (s == SDLK_UP ? NLV - 1 : 1)) % NLV);
        if (s == SDLK_RETURN || s == SDLK_KP_ENTER) press(k.playing ? K_GOON : K_START, 0);
        return 1;
    }
    if (mode == END) { if (s == SDLK_RETURN || s == SDLK_KP_ENTER) press(K_AGAIN, 0); return 1; }
    if (mode != PLAY) return 1;
    if (s == SDLK_LEFT) sel = sel % N ? sel - 1 : sel + N - 1;
    if (s == SDLK_RIGHT) sel = sel % N < N - 1 ? sel + 1 : sel - N + 1;
    if (s == SDLK_UP) sel = (sel + N * N - N) % (N * N);
    if (s == SDLK_DOWN) sel = (sel + N) % (N * N);
    int n = s >= SDLK_1 && s <= SDLK_9 ? s - SDLK_0 : s >= SDLK_KP_1 && s <= SDLK_KP_9 ? s - SDLK_KP_1 + 1 : 0;
    if (!n && e->keysym.scancode >= SDL_SCANCODE_1 && e->keysym.scancode <= SDL_SCANCODE_9) n = e->keysym.scancode - SDL_SCANCODE_1 + 1;
    if (n) type(n);
    if (s == SDLK_BACKSPACE || s == SDLK_DELETE || s == SDLK_0) type(0);
    if (e->keysym.mod & KMOD_CTRL) { if (s == SDLK_y || (s == SDLK_z && e->keysym.mod & KMOD_SHIFT)) press(K_REDO, 0); else if (s == SDLK_z) press(K_UNDO, 0); }
    else if (!e->repeat && s == SDLK_n) press(K_NOTES, 0);
    else if (!e->repeat && s == SDLK_a) press(K_HELP, 0);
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
    case K_BACK: return card_barra(r, mode == MENU ? "Esci" : "Indietro", mode == PLAY ? "La partita resta com’è" : NULL);
    case K_UNDO: return card_barra(r, "Annulla", "Torna indietro di una mossa");
    case K_REDO: return card_barra(r, "Rifai", "Rimette la mossa");
    case K_NOTES: aiuto_card(r, NULL, "Note", "Scrivi in piccolo i numeri possibili", "N"); return 1;
    case K_ERASE: aiuto_card(r, NULL, "Gomma", "Svuota la casella scelta", "Canc"); return 1;
    case K_HELP: aiuto_card(r, NULL, "Aiuto", "Mostra dove guardare", "A"); return 1;
    case K_CHECK: aiuto_card(r, NULL, "Controlla", "Segna in rosso gli errori", NULL); return 1;
    }
    return 0;
}
static void help_tips(void)
{
    if (mode == MENU) {
        aiuto_example("esempio_sudoku", "Riempi la griglia: ogni riga, ogni colonna e ogni riquadro deve avere tutti i numeri, ognuno una volta sola.");
        aiuto_item(K_SIZE, -1, "Scegli la griglia. Se è la prima volta comincia dalla piccola: ha solo 4 numeri.");
        aiuto_item(K_LEVEL, -1, "Più è difficile, meno numeri trovi già scritti.");
        aiuto_item(K_LOOK, -1, "Puoi giocare con i numeri o con i disegni: le regole sono le stesse. La griglia grande ha solo i numeri.");
        aiuto_item(K_GOON, -1, "Riprende la partita dove l’avevi lasciata.");
        aiuto_item(K_START, -1, "Poi si gioca!");
        aiuto_key("Clic", "sceglie");
        aiuto_key("Destra, sinistra", "cambiano griglia");
        aiuto_key("Su, giù", "cambiano livello");
        aiuto_key("Invio", "comincia o continua");
        aiuto_key("Esc", "chiude Sudoku");
    } else if (mode == PLAY) {
        aiuto_first("griglia");
        aiuto_item(K_CELL, -1, "Primo: clicca una casella vuota.\n@c_2b1240 Neri|c’erano già\n@c_2f6fd0 Blu|li hai messi tu\n@c_d6304a Rossi|sono ripetuti");
        aiuto_item(K_NUM, -1, pictures() ? "Secondo: clicca il disegno da mettere." : "Secondo: clicca il numero da mettere.");
        aiuto_item(K_NOTES, -1, "Gli altri bottoni:\n@ic_matita Note|scrivi in piccolo tutti i numeri possibili\n@ic_togli Gomma|svuota la casella scelta\n@ic_annulla Annulla|torna indietro di una mossa\n@ic_rifai Rifai|rimette la mossa");
        aiuto_item(K_HELP, -1, "Aiuto ti mostra dove guardare. Se lo clicchi ancora, ti dice che cosa mettere.");
        aiuto_item(K_CHECK, -1, "Controlla segna in rosso le caselle sbagliate. Senza aiuti vinci tre stelle.");
        aiuto_key("Clic", "sceglie una casella");
        aiuto_key("Frecce", "cambiano casella");
        aiuto_key(N == 4 ? "1 - 4" : N == 6 ? "1 - 6" : "1 - 9", pictures() ? "mettono un disegno" : "mettono un numero");
        aiuto_key("Canc", "svuota la casella");
        aiuto_key("N", "note");
        aiuto_key("A", "aiuto");
        aiuto_key("Ctrl + Z", "annulla");
        aiuto_key("Ctrl + Y", "rifà");
        aiuto_key("Esc", "torna indietro. La partita resta");
    } else if (mode == END) { aiuto_say("Tre stelle: senza aiuti. Due stelle: pochi aiuti. Il tempo migliore resta scritto nel menu."); aiuto_key("Invio", "gioca ancora"); }
}

int main(int argc, char **argv)
{
    char s[40];
    if (argc > 1 && !strcmp(argv[1], "check")) {                /* many puzzles without a window */
        for (int z = 0; z < 3; z++) for (int l = 0; l < NLV; l++) {
            int lo = 99, hi = 0;
            for (int i = 0; i < 200; i++) {
                int c, n, w, q = 0;
                Uint8 t[81];
                make(z, l);
                memcpy(t, k.given, 81);
                for (int j = 0; j < N * N; j++) q += t[j] > 0;
                while (find_step(t, THINK, &c, &n, &w)) { if (n != k.sol[c]) { printf("WRONG STEP\n"); return 1; } t[c] = (Uint8)n; }
                if (memcmp(t, k.sol, (size_t)(N * N))) { printf("NOT SOLVED\n"); return 1; }
                lo = SDL_min(lo, q); hi = SDL_max(hi, q);
            }
            printf("%s %s: %d-%d numbers given\n", SNAME[z], LNAME[l], lo, hi);
        }
        return 0;
    }
    kit_start("Sudoku");
    aiuto_tell = help_tips; aiuto_cards = my_cards;
    srand((unsigned)time(NULL) ^ (unsigned)getpid());
    plain = pic("bg_plain");
    SDL_SetSurfaceBlendMode(plain, SDL_BLENDMODE_NONE);
    f44 = font("Rubik-Bold", 48); f34 = font("Rubik-Bold", 36); f26 = font("Rubik-Bold", 26); f13 = font("Rubik-Medium", 12);
    for (int i = 0; i < 6; i++) { snprintf(s, sizeof s, "sudoku_%d", i + 1); sym[i] = pic(s); sym_k[0][i] = smaller(sym[i], 74, 74); sym_k[1][i] = smaller(sym[i], 56, 56); }
    home[0] = pic("b_esci"); home[1] = pic("b_esci_f"); back[0] = pic("b_indietro"); back[1] = pic("b_indietro_f");
    star[0] = pic("sistema_stella0"); star[1] = pic("sistema_stella1");
    load();
    msize = k.size; mlevel = k.level;
    printf("sudoku ready after %u ms\n", SDL_GetTicks());
    fflush(stdout);
    draw();
    Uint32 last = SDL_GetTicks();
    for (;;) {
        SDL_Event ev;
        int again = 0;
        if (SDL_WaitEventTimeout(&ev, mode == PARTY ? 30 : 250)) do switch (ev.type) {
            case SDL_QUIT: store(); return 0;
            case SDL_WINDOWEVENT: again = 1; break;
            case SDL_KEYDOWN: if (!key(&ev.key)) { store(); return 0; } again = 1; break;
            case SDL_MOUSEMOTION: { int h = at(ev.motion.x, ev.motion.y); if (h != hover) { hover = h; again = 1; } break; }
            case SDL_MOUSEBUTTONDOWN: {
                if (ev.button.button != SDL_BUTTON_LEFT) break;
                int i = at(ev.button.x, ev.button.y);
                if (i >= 0 && mode != PARTY && !press(items[i].kind, items[i].arg)) { store(); return 0; }
                draw(); hover = at(ev.button.x, ev.button.y); again = 1;
                break; }
        } while (SDL_PollEvent(&ev));
        Uint32 t = SDL_GetTicks();
        if (mode == PLAY) {
            Uint32 old = k.msec / 1000;
            k.msec += SDL_min(1000, t - last);
            if (k.msec / 1000 != old && !again && (scr = SDL_GetWindowSurface(win))) { draw_clock(); SDL_UpdateWindowSurfaceRects(win, &(SDL_Rect){690, 12, 100, 40}, 1); }
        }
        last = t;
        static Grid kept;                       /* if the battery dies, only some seconds are lost */
        static Uint32 kept_at;
        if (mode == PLAY && t - kept_at > 8000 && memcmp(&kept, &k.g, sizeof kept)) { store(); kept = k.g; kept_at = t; }
        if (mode == PARTY) { if (t - party_at > 2000) mode = END; again = 1; }
        if (toast_end && SDL_TICKS_PASSED(t, toast_end)) { toast_end = 0; again = 1; }
        if (again) draw();
    }
}
