/* Labirinto: an astronaut looks for the way to the rocket. Four places with ten mazes each, a race for two,
   and a table to build one's own mazes. The mazes come from fixed numbers, so they are the same on every computer.
   Only the small parts of the window that move are drawn again, so a slow computer is enough. */
#include "kit.h"
#include "suoni.h"
#include "premi.h"
#include "comune.h"

#define TOP 62                                  /* the header is above, the maze below */
#define MW 23
#define MH 12
#define NLEV 10
#define MARK "EEELABI1"
#define EW 14                                   /* the building table */
#define EH 10
#define EC 40
#define EX 116
#define EY 70
#define MAXR 200
#define MAXROB 40
#define UNDO 60

enum { B_ESCI, B_INDIETRO, B_AIUTO, B_ANCORA, B_AVANTI, B_LIVELLI, B_CONTINUA, B_CASO, B_PROVA, B_MODIFICA, B_RIEMPI, B_SVUOTA, B_ANNULLA, B_APRI, B_SALVA, B_PRIMA, B_DOPO, NBTN, B_RIFAI };
enum { MENU, LEVELS, PLAY, LAUNCH, END, EDIT, OPEN };
enum { K_BTN, K_PLACE, K_BUILD, K_DUEL, K_LEVEL, K_TOOL, K_COLOR, K_LOOK, K_NEW, K_WORK };
enum { STORY, SURPRISE, OWN, DUEL };           /* where the maze being played comes from */
enum { FREE, WALL, DOOR };                      /* an edge between two cells; DOOR + colour 0..2 */
enum { NONE, STAR, KEY, LAMP = KEY + 3, PORTAL, ROBH = PORTAL + 2, ROBV };     /* a thing in a cell */
enum { T_WALL, T_ERASE, T_START, T_ROCKET, T_STAR, T_KEY, T_DOOR, T_ROBOT, T_PORTAL, NTOOL };

typedef struct {                                /* saved as it is: only bytes, never change the order */
    Uint8 w, h, sx, sy, ex, ey, look, spare;
    Uint8 right[MH][MW], down[MH][MW], item[MH][MW];
} Level;
typedef struct {                                /* a maze being played, kept in a file when one leaves */
    Uint32 size, seed;                          /* seed: makes the same surprise again */
    int from, place, n, x, y, keys, stars, lamps, helped, tenths;
    Level l;
    Uint8 seen[MH][MW], known[MH][MW];
} Game;
typedef struct { SDL_Rect r; int kind, arg; } Item;
typedef struct { int x, y, nx, ny, moving, dir, side, tap, npath, ipath, stamp[4]; double t, tap_until, safe_until; Uint8 path[MW * MH]; } Player;
typedef struct { int x, y, up, n; double at; } Robot;       /* walks n cells from x,y and back; up = 1 for a vertical way */

static const int DX[4] = {1, 0, -1, 0}, DY[4] = {0, 1, 0, -1};
static const char *BTN[NBTN] = {"b_esci", "b_indietro", "labirinto_b_aiuto", "labirinto_b_ancora", "labirinto_b_avanti", "labirinto_b_livelli", "labirinto_b_continua", "labirinto_b_caso", "labirinto_b_prova", "labirinto_b_modifica", "labirinto_b_riempi", "labirinto_b_svuota", "b_annulla", "b_apri", "b_salva", "b_prima", "b_dopo"};
static const char *PLACE[4] = {"Luna", "Marte", "Grotta", "Stazione"};
static const char *WHAT[4] = {"Stelle", "Chiavi e porte", "Al buio", "Robot e portali"};
static const char *RULE[4] = {
    "Raggiungi il razzo. Lungo la strada raccogli le 3 stelle.",
    "Le porte si aprono con la chiave dello stesso colore.",
    "Vedi solo vicino a te. Le lampade fanno più luce.",
    "Evita i robot. I portali uguali sono collegati."};
static const char *KNAME[3] = {"rossa", "blu", "verde"};
static const char *TOOL[NTOOL] = {"Muro", "Gomma", "Inizio", "Razzo", "Stella", "Chiave", "Porta", "Robot", "Portale"};
static const char *TPIC[NTOOL] = {"muro", "gomma", "astro0_giu0", "razzo", "stella", "chiave0", "segno0", "robot0", "portale0"};
static const char *THINT[NTOOL] = {"Trascina per fare un muro.", "Clicca su quello che vuoi togliere.", "Da dove parte l’astronauta?", "Dove aspetta il razzo?", "Metti fino a 3 stelle.", "Scegli il colore della chiave.", "Clicca sul bordo di una casella.", "Clicca ancora per girarlo.", "Mettine 2 uguali."};
/*                                  floor     floor 2   wall      its side */
static const Uint32 PAL[4][4] = {{0xded7ee, 0xd3cae6, 0x7d5bd0, 0x56389f}, {0xf6c19c, 0xefb38b, 0xb5482f, 0x7f2b1b}, {0x9ad6cf, 0x8bcac4, 0x1f6c78, 0x124650}, {0xe6ebf7, 0xd9e0f0, 0x2b78b8, 0x17507f}};
static const Uint8 SIZE[NLEV][2] = {{9, 5}, {11, 6}, {13, 7}, {13, 7}, {15, 8}, {17, 9}, {19, 10}, {19, 10}, {21, 11}, {23, 12}};

/* pictures made for the size of the cells in use */
enum { S_ASTRO, S_ROCKET = S_ASTRO + 16, S_FIRE, S_STAR, S_KEY, S_SIGN = S_KEY + 3, S_LAMP = S_SIGN + 3, S_PORTAL, S_ROBOT = S_PORTAL + 2, S_DOT = S_ROBOT + 2, S_NODE, S_SIDE, S_TRACE, S_SHADE, NSPR };
static SDL_Surface *big[NSPR], *spr[NSPR];
static int spr_cell, spr_look = -1;

static SDL_Surface *btn[NBTN][2], *fondo[4], *placepic[4], *carta[2], *largo[2], *tile[3], *toolbox[3], *lock, *panel, *bg_plain, *card, *card_f, *pic_build, *pic_two, *toolpic[NTOOL], *starpic[3][2], *keypic[3], *headpic[2], *colpic[3], *portpic[2], *thumbs[8], *lookpic[4];
static SDL_Surface *bg, *lit, *tmp;             /* what stands still; the same with all the lights on; a sheet for the light */
static TTF_Font *f40, *f24;
static Item items[48];
static int nitems, hover = -1, mode, place, trace, times;
static Uint8 best_stars[4][NLEV];               /* 0 = never finished, otherwise stars + 1 */
static int best_time[4][NLEV];                  /* tenths of a second */
static Game g;
static int has_game;                            /* g can be continued */
static Player pl[2];
static int npl, wins[2], winner, stamps, newbest;
static Robot rob[MAXROB];
static int nrob, C = 40, ox, oy;                /* the size of a cell and where the maze starts */
static double now, clock_t0, ready_at, help_until, msg_until, launch_at;
static char msg[120];
static Uint8 help[14];
static int nhelp, help_x, help_y;               /* the way starts where one was when asking */
static Uint8 *mask; static int mask_r, mask_c, mask_l;
static SDL_Rect dirty[2][MAXR];
static int nd[2];
static Uint32 f_n, f_sum, f_max;
/* building */
static struct { Uint32 size; char name[200]; int saved; Level l; } ed;
static Level undo[UNDO], redo[UNDO];
static int nundo, nredo, tool, color, drag, node_x, node_y, cur_x = -1, cur_y, page;

/* ---------------------------------------------------------------- mazes */
static Uint32 seed = 1;
static int rnd(int n) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return (int)(seed % (Uint32)n); }

static Uint8 *edge(Level *l, int x, int y, int d)
{
    static Uint8 out;
    int u = x - (d == 2), v = y - (d == 3);
    out = WALL;
    if (u < 0 || v < 0 || (!(d & 1) && u >= l->w - 1) || ((d & 1) && v >= l->h - 1)) return &out;
    return d & 1 ? &l->down[v][u] : &l->right[v][u];
}
static int id(int x, int y) { return y * MW + x; }
#define CELLS (MW * MH)

/* steps from one cell to all the others, walls and doors closed; -1 = cannot be reached */
static void flood(Level *l, int x, int y, int *dist, int *prev)
{
    int q[CELLS], a = 0, b = 0;
    for (int i = 0; i < CELLS; i++) dist[i] = -1;
    dist[q[b++] = id(x, y)] = 0;
    if (prev) prev[id(x, y)] = -1;
    while (a < b) {
        int c = q[a++], cx = c % MW, cy = c / MW;
        for (int d = 0; d < 4; d++) if (!*edge(l, cx, cy, d)) {
            int k = id(cx + DX[d], cy + DY[d]);
            if (dist[k] < 0) { dist[k] = dist[c] + 1; if (prev) prev[k] = c; q[b++] = k; }
        }
    }
}
static int twin(Level *l, int x, int y)         /* the other portal of the same colour, or -1 */
{
    int it = l->item[y][x];
    if (it < PORTAL || it >= PORTAL + 2) return -1;
    for (int v = 0; v < l->h; v++) for (int u = 0; u < l->w; u++) if (l->item[v][u] == it && (u != x || v != y)) return id(u, v);
    return -1;
}
static int find_robots(Level *l, Robot *r)
{
    int n = 0;
    for (int y = 0; y < l->h; y++) for (int x = 0; x < l->w; x++) if (l->item[y][x] >= ROBH && n < MAXROB) {
        int up = l->item[y][x] == ROBV, u = x, v = y, len = 0;
        while (!*edge(l, u, v, up ? 3 : 2)) { if (up) v--; else u--; }
        r[n] = (Robot){u, v, up, 0, up ? y - v : x - u};
        while (!*edge(l, u, v, up)) { if (up) v++; else u++; len++; }
        r[n++].n = len;
    }
    return n;
}
static void robot_at(const Robot *r, double t, double *x, double *y)       /* t in cells walked */
{
    double u = r->n ? fmod(r->at + t, 2.0 * r->n) : 0;
    if (u > r->n) u = 2.0 * r->n - u;
    *x = r->x + (r->up ? 0 : u); *y = r->y + (r->up ? u : 0);
}
/* the shortest way from x,y to the rocket, picking up the keys it needs. With robots = 1 it also looks at where they are:
   they take two steps of the astronaut for each cell, and come back to the same point every 48 steps.
   Returns the number of steps, -1 = no way; the directions go into way (4 = wait). */
static int solve(Level *l, int x, int y, int keys, int robots, Uint8 *way, int max)
{
    int phases = robots ? 48 : 1, all = CELLS * 8 * phases, n = -1, a = 0, b = 0;
    Robot r[MAXROB];
    int nr = robots ? find_robots(l, r) : 0;
    int *prev = malloc(all * sizeof *prev), *q = malloc(all * sizeof *q);
    if (!prev || !q) { free(prev); free(q); return -1; }
    memset(prev, -1, all * sizeof *prev);
    int s0 = id(x, y) + CELLS * keys;
    prev[s0] = s0; q[b++] = s0;
    while (a < b) {
        int s = q[a++], c = s % CELLS, m = s / CELLS % 8, p = s / CELLS / 8, cx = c % MW, cy = c / MW, np = (p + 1) % phases;
        if (cx == l->ex && cy == l->ey) {
            n = 0;
            for (int t = s; prev[t] != t; t = prev[t]) n++;
            int i = n;
            for (int t = s; prev[t] != t; t = prev[t]) {
                int o = prev[t] % CELLS, e = t % CELLS, d = 4;
                for (int k = 0; k < 4; k++) if (e != o && !(*edge(l, o % MW, o / MW, k) == WALL)) {
                    int u = o % MW + DX[k], v = o / MW + DY[k];
                    if (id(u, v) == e || twin(l, u, v) == e) d = k;
                }
                if (--i < max && way) way[i] = d;
            }
            break;
        }
        for (int d = 0; d < 4 + !!robots; d++) {
            int u = cx, v = cy, k = m;
            if (d < 4) {
                int e = *edge(l, cx, cy, d);
                if (e == WALL || (e >= DOOR && !(m >> (e - DOOR) & 1))) continue;
                u += DX[d]; v += DY[d];
            }
            int hit = 0;
            for (int i = 0; i < nr && !hit; i++) for (int h = 0; h < 2; h++) {
                double rx, ry;
                robot_at(&r[i], (p + h) / 2.0, &rx, &ry);
                if (fabs(rx - u) + fabs(ry - v) < .95) hit = 1;
            }
            if (hit) continue;
            int it = l->item[v][u], t = d < 4 ? twin(l, u, v) : -1;
            if (it >= KEY && it < KEY + 3) k |= 1 << (it - KEY);
            int s2 = (t >= 0 ? t : id(u, v)) + CELLS * (k + 8 * np);
            if (prev[s2] < 0) { prev[s2] = s; q[b++] = s2; }
        }
    }
    free(prev); free(q);
    return n;
}

/* one way between any two cells of the columns x0..x1: starts full of walls and opens them */
static void carve(Level *l, int x0, int x1)
{
    Uint8 in[CELLS] = {0};
    int st[CELLS], n = 0;
    for (int y = 0; y < l->h; y++) for (int x = x0; x <= x1; x++) { if (x < x1) l->right[y][x] = WALL; l->down[y][x] = WALL; }
    in[st[n++] = id(x0 + rnd(x1 - x0 + 1), rnd(l->h))] = 1;
    while (n) {
        int i = rnd(100) < 85 ? n - 1 : rnd(n), c = st[i], opt[4], k = 0;
        for (int d = 0; d < 4; d++) {
            int u = c % MW + DX[d], v = c / MW + DY[d];
            if (u >= x0 && u <= x1 && v >= 0 && v < l->h && !in[id(u, v)]) opt[k++] = d;
        }
        if (!k) { memmove(st + i, st + i + 1, (--n - i) * sizeof *st); continue; }
        int d = opt[rnd(k)];
        *edge(l, c % MW, c / MW, d) = FREE;
        in[st[n++] = id(c % MW + DX[d], c / MW + DY[d])] = 1;
    }
}
static int exits(Level *l, int c) { int n = 0; for (int d = 0; d < 4; d++) n += *edge(l, c % MW, c / MW, d) != WALL; return n; }
static int unused(Level *l, int c) { int x = c % MW, y = c / MW; return x < l->w && y < l->h && !l->item[y][x] && !(x == l->sx && y == l->sy) && !(x == l->ex && y == l->ey); }
static int apart(int a, int b) { return abs(a % MW - b % MW) + abs(a / MW - b / MW); }

/* a free cell of one part of the maze, better if it is a dead end far from the way; -1 = none */
static int hiding_place(Level *l, const int *part, int want, const int *off, int dead)
{
    int bestc = -1, bests = -1;
    for (int c = 0; c < CELLS; c++) {
        if (!unused(l, c) || (want >= 0 && part[c] != want) || (dead && exits(l, c) != 1)) continue;
        int s = off[c] * 3 + rnd(12) + (exits(l, c) == 1 ? 20 : 0), near = 0;
        for (int k = 0; k < CELLS; k++) if (k % MW < l->w && k / MW < l->h && l->item[k / MW][k % MW] && apart(k, c) < 4) near = 1;
        if (near) s -= 15;
        if (s < 0) s = 0;
        if (s > bests) { bests = s; bestc = c; }
    }
    return bestc;
}
static void set(Level *l, int c, int it) { l->item[c / MW][c % MW] = (Uint8)it; }

static int try_level(Level *l, int pc, int n)
{
    int dist[CELLS], prev[CELLS], way[CELLS], nw = 0, part[CELLS], off[CELLS], off2[CELLS];
    int si = pc == 0 ? n : pc == 3 ? SDL_max(2, SDL_min(n + 1, 7)) : SDL_max(1, n);
    int doors = pc == 1 ? (n < 3 ? 1 : n < 7 ? 2 : 3) : pc == 2 ? (n < 4 ? 0 : n < 8 ? 1 : 2) : 0;
    int portals = pc != 3 ? 0 : n < 2 ? 1 : n == 2 ? 2 : n < 6 ? 0 : n < 8 ? 1 : 2;
    int robots = pc != 3 || n < 3 ? 0 : n < 5 ? 2 : n < 7 ? 3 : n < 9 ? 4 : 5;
    int loops = pc == 0 ? SDL_max(0, n - 4) : pc == 1 ? n / 4 : pc == 2 ? 1 + n / 3 : robots ? 10 + n * 2 : 1;
    int cuts = doors + portals;
    memset(l, 0, sizeof *l);
    l->w = SIZE[si][0]; l->h = SIZE[si][1]; l->look = (Uint8)pc;
    carve(l, 0, l->w - 1);
    l->sx = 0; l->sy = (Uint8)rnd(l->h);
    flood(l, l->sx, l->sy, dist, prev);
    int e = id(l->w - 1, 0);
    for (int y = 0; y < l->h; y++) if (dist[id(l->w - 1, y)] > dist[e]) e = id(l->w - 1, y);
    l->ex = (Uint8)(e % MW); l->ey = (Uint8)(e / MW);
    for (int c = e; c >= 0; c = prev[c]) way[nw++] = c;
    for (int i = 0; i < nw / 2; i++) { int t = way[i]; way[i] = way[nw - 1 - i]; way[nw - 1 - i] = t; }
    if (nw < l->w + l->h || nw < 5 * (cuts + 1)) return 0;
    for (int c = 0; c < CELLS; c++) off[c] = 999;
    for (int i = 0; i < nw; i++) {              /* how far each cell is from the way */
        flood(l, way[i] % MW, way[i] / MW, off2, NULL);
        for (int c = 0; c < CELLS; c++) if (off2[c] >= 0 && off2[c] < off[c]) off[c] = off2[c];
    }
    /* the way is cut in pieces: by doors, or by walls that only a portal can pass */
    int col[3] = {0, 1, 2}, at[4] = {0};
    for (int i = 2; i > 0; i--) { int k = rnd(i + 1), t = col[i]; col[i] = col[k]; col[k] = t; }
    for (int i = 0; i < cuts; i++) {
        int k = nw * (i + 1) / (cuts + 1) + rnd(3) - 1, d = 0;
        while (d < 4 && id(way[k] % MW + DX[d], way[k] / MW + DY[d]) != way[k + 1]) d++;
        *edge(l, way[k] % MW, way[k] / MW, d) = (Uint8)(doors ? DOOR + col[i] : WALL);
        at[i + 1] = k + 1;
    }
    memset(part, -1, sizeof part);
    for (int i = 0; i <= cuts; i++) {
        flood(l, way[at[i]] % MW, way[at[i]] / MW, off2, NULL);
        for (int c = 0; c < CELLS; c++) if (off2[c] >= 0) part[c] = i;
    }
    for (int i = 0; i < doors; i++) {
        int c = hiding_place(l, part, i > 0 && rnd(3) == 0 ? i - 1 : i, off, 0);
        if (c < 0 || off[c] < 1) return 0;
        set(l, c, KEY + col[i]);
    }
    for (int i = 0; i < portals; i++) for (int k = 0; k < 2; k++) {
        int c = hiding_place(l, part, i + k, off, 1);
        if (c < 0) return 0;
        set(l, c, PORTAL + i);
    }
    for (int i = 0, t = 0; i < loops && t < 2000; t++) {
        int x = rnd(l->w), y = rnd(l->h), d = rnd(2);
        Uint8 *w = edge(l, x, y, d);
        int u = x + DX[d], v = y + DY[d];
        if (u >= l->w || v >= l->h || *w != WALL || part[id(x, y)] != part[id(u, v)] || l->item[y][x] >= PORTAL || l->item[v][u] >= PORTAL) continue;
        if (robots && exits(l, id(x, y)) > 1 && exits(l, id(u, v)) > 1 && rnd(4)) continue;     /* open the dead ends first */
        *w = FREE; i++;
    }
    for (int i = 0; i < 3; i++) { int c = hiding_place(l, part, -1, off, 0); if (c < 0) return 0; set(l, c, STAR); }
    for (int i = 0; pc == 2 && i < 1 + n / 4; i++) { int c = hiding_place(l, part, -1, off, 0); if (c < 0) return 0; set(l, c, LAMP); }
    if (robots) {
        Uint8 used[CELLS] = {0};
        int on_way = 0;
        flood(l, l->sx, l->sy, dist, NULL);
        for (int i = 0, t = 0; i < robots; ) {
            if (++t > 600) return 0;
            int x = rnd(l->w), y = rnd(l->h), up = rnd(2), len = 1, ok = 1, touch = 0;
            while (!*edge(l, x, y, up ? 3 : 2)) { if (up) y--; else x--; }
            for (int u = x, v = y; !*edge(l, u, v, up); len++) { if (up) v++; else u++; }
            if (len != 3 && len != 4 && len != 5 && len != 7) continue;
            for (int k = 0; k < len; k++) {
                int u = x + (up ? 0 : k), v = y + (up ? k : 0), c = id(u, v);
                ok &= !used[c] && l->item[v][u] < PORTAL && !(u == l->ex && v == l->ey) && (dist[c] < 0 || dist[c] > 3);
                for (int j = 0; j < nw; j++) touch |= way[j] == c;
            }
            if (!ok || (!touch && on_way * 2 < robots)) continue;
            int c = -1;
            for (int k = rnd(len), j = 0; j < len && c < 0; j++, k = (k + 1) % len) if (unused(l, id(x + (up ? 0 : k), y + (up ? k : 0)))) c = id(x + (up ? 0 : k), y + (up ? k : 0));
            if (c < 0) continue;
            for (int k = 0; k < len; k++) used[id(x + (up ? 0 : k), y + (up ? k : 0))] = 1;
            set(l, c, up ? ROBV : ROBH);
            on_way += touch; i++;
        }
    }
    if (solve(l, l->sx, l->sy, 0, robots > 0, NULL, 0) < l->w + l->h - 2) return 0;
    for (int c = 0; robots && c < CELLS; c++) if (l->item[c / MW][c % MW] == STAR) {        /* no robot stands in front of a star for ever */
        Level m = *l;
        m.ex = (Uint8)(c % MW); m.ey = (Uint8)(c / MW);
        if (solve(&m, m.sx, m.sy, 0, 1, NULL, 0) < 0) return 0;
    }
    return 1;
}
static void make_level(Level *l, int pc, int n, Uint32 s)
{
    seed = s * 2654435761u + 12345u;
    if (!seed) seed = 1;
    for (int i = 0; i < 8; i++) rnd(2);
    while (!try_level(l, pc, n)) { }
}
static void story_level(Level *l, int pc, int n) { make_level(l, pc, n, (Uint32)(1000 + pc * 100 + n)); }

/* for two: the right half is the left one in a mirror, the rocket is on the middle column */
static void make_duel(Level *l, int round)
{
    int half = 6 + SDL_min(round, 4), dist[CELLS], ybest = 0;
    memset(l, 0, sizeof *l);
    l->w = (Uint8)(half * 2 + 1); l->h = (Uint8)(7 + SDL_min(round, 4)); l->look = (Uint8)(round % 2 ? 1 : 0);
    if (l->w > 21) l->w = 21, half = 10;
    carve(l, 0, half - 1);
    int r = rnd(l->h);
    for (int i = 0; i < 2 + round; i++) *edge(l, rnd(half - 1), rnd(l->h), 0) = FREE;
    for (int y = 0; y < l->h; y++) {
        l->right[y][half - 1] = l->right[y][half] = y == r ? FREE : WALL;
        l->down[y][half] = FREE;
        for (int x = 0; x < half; x++) l->down[y][l->w - 1 - x] = l->down[y][x];
        for (int x = 0; x < half - 1; x++) l->right[y][l->w - 2 - x] = l->right[y][x];
    }
    l->ex = (Uint8)half; l->ey = (Uint8)(r >= l->h / 2 ? 0 : l->h - 1);
    flood(l, half, r, dist, NULL);
    for (int y = 0; y < l->h; y++) if (dist[id(0, y)] > dist[id(0, ybest)]) ybest = y;
    l->sx = 0; l->sy = (Uint8)ybest;
}

/* ---------------------------------------------------------------- files: small, swapped at the end */
static void home_path(char *p, size_t n, const char *x) { const char *h = getenv("HOME"); snprintf(p, n, "%s/.labirinto%s", h ? h : "/tmp", x); }
static int write_file(const char *name, const void *d, size_t n)
{
    char p[600], t[600], x[80];
    snprintf(x, sizeof x, "%s.tmp", name);
    home_path(p, sizeof p, name); home_path(t, sizeof t, x);
    FILE *f = fopen(t, "w");
    int ok = f && fwrite(d, 1, n, f) == n && !fflush(f) && !fsync(fileno(f));
    if (f) ok = !fclose(f) && ok;
    if (ok && !rename(t, p)) return 1;
    fprintf(stderr, "%s not saved\n", p); unlink(t);
    return 0;
}
static int read_file(const char *name, void *d, size_t n)
{
    char p[600];
    home_path(p, sizeof p, name);
    FILE *f = fopen(p, "r");
    int ok = f && fread(d, 1, n, f) == n && fgetc(f) == EOF;
    if (f) fclose(f);
    return ok;
}
static void save_progress(void)
{
    char s[1000];
    int n = 0;
    for (int i = 0; i < 4 * NLEV; i++) n += snprintf(s + n, sizeof s - n, "%d %d\n", best_stars[i / NLEV][i % NLEV], best_time[i / NLEV][i % NLEV]);
    write_file("", s, n);
}
static void load_progress(void)
{
    char p[600];
    int a, b;
    home_path(p, sizeof p, "");
    FILE *f = fopen(p, "r");
    for (int i = 0; f && i < 4 * NLEV && fscanf(f, "%d %d", &a, &b) == 2; i++) if (a >= 0 && a <= 4 && b >= 0) { best_stars[i / NLEV][i % NLEV] = (Uint8)a; best_time[i / NLEV][i % NLEV] = b; }
    if (f) fclose(f);
}
static int good_level(const Level *l)           /* a damaged file must not break the game */
{
    if (l->w < 2 || l->w > MW || l->h < 2 || l->h > MH || l->sx >= l->w || l->sy >= l->h || l->ex >= l->w || l->ey >= l->h || l->look > 3) return 0;
    for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) if (l->right[y][x] >= DOOR + 3 || l->down[y][x] >= DOOR + 3 || l->item[y][x] > ROBV) return 0;
    return 1;
}
static void keep_game(void)                     /* the maze being played, to go on another day */
{
    char p[600];
    g.size = sizeof g;
    if (has_game) write_file("-partita", &g, sizeof g);
    else { home_path(p, sizeof p, "-partita"); unlink(p); }
}
static void keep_table(void) { ed.size = sizeof ed; write_file("-disegno", &ed, sizeof ed); }

/* ---------------------------------------------------------------- drawing */
static void mark(int which, SDL_Rect r)
{
    int x0 = SDL_max(0, r.x), y0 = SDL_max(0, r.y), x1 = SDL_min(W, r.x + r.w), y1 = SDL_min(H, r.y + r.h);
    if (x1 <= x0 || y1 <= y0) return;
    if (nd[which] >= MAXR) { nd[which] = 1; dirty[which][0] = (SDL_Rect){0, 0, W, H}; return; }
    dirty[which][nd[which]++] = (SDL_Rect){x0, y0, x1 - x0, y1 - y0};
}
static SDL_Surface *ball(double r, Uint32 c, int alpha)     /* a circle with soft, see-through edges */
{
    int n = (int)ceil(r) * 2 + 1;
    SDL_Surface *d = SDL_CreateRGBSurfaceWithFormat(0, n, n, 32, SDL_PIXELFORMAT_ARGB8888);
    for (int y = 0; d && y < n; y++) for (int x = 0; x < n; x++) {
        double a = r + .5 - hypot(x + .5 - n / 2.0, y + .5 - n / 2.0);
        ((Uint32 *)((Uint8 *)d->pixels + y * d->pitch))[x] = (Uint32)(alpha * SDL_max(0, SDL_min(1, a))) << 24 | c;
    }
    return d;
}
static SDL_Surface *mirror(SDL_Surface *s)
{
    SDL_Surface *d = SDL_CreateRGBSurfaceWithFormat(0, s->w, s->h, 32, SDL_PIXELFORMAT_ARGB8888);
    for (int y = 0; d && y < s->h; y++) for (int x = 0; x < s->w; x++)
        ((Uint32 *)((Uint8 *)d->pixels + y * d->pitch))[x] = ((Uint32 *)((Uint8 *)s->pixels + y * s->pitch))[s->w - 1 - x];
    return d;
}
static int thick(int c) { return SDL_max(5, c / 7) | 1; }
/* the pictures of the maze, made once for each size and place */
static void sizes(int c, int look)
{
    if (c == spr_cell && look == spr_look) return;
    for (int i = 0; i < NSPR; i++) {
        double k = i < S_ROCKET ? .96 : i <= S_FIRE ? 1 : i == S_STAR ? .62 : i < S_SIGN ? .72 : i < S_LAMP ? .5 : i == S_LAMP ? .72 : i < S_ROBOT ? .74 : .84;
        if (i < S_DOT && c == spr_cell) continue;
        SDL_FreeSurface(spr[i]);
        if (i < S_DOT) spr[i] = smaller(big[i], (int)(c * k), (int)(c * k));
        else spr[i] = i == S_DOT ? ball(SDL_max(4, c / 9), SUN, 255) : i == S_NODE ? ball(thick(c) / 2.0, PAL[look][2], 255) : i == S_SIDE ? ball(thick(c) / 2.0, PAL[look][3], 255)
                  : i == S_TRACE ? ball(SDL_max(2.5, c / 13.0), PAL[look][2], 110) : ball(c * .42, PAL[look][3], 70);
        if (!spr[i]) { fprintf(stderr, "no memory\n"); exit(1); }
    }
    spr_cell = c; spr_look = look;
}
static void mid(SDL_Surface *s, int x, int y) { put(s, scr, x - s->w / 2, y - s->h / 2); }
#define PX(x) (ox + (x) * C + C / 2)
#define PY(y) (oy + (y) * C + C / 2)

/* everything of a maze that stands still, drawn on scr; what is outside the clip is skipped */
static void draw_maze(Level *l, const Uint8 (*seen)[MW], int rocket, int dots)
{
    int t = thick(C), h = t / 2, deep = SDL_max(3, C / 9);
    const Uint32 *p = PAL[l->look];
    SDL_Rect cl;
    SDL_GetClipRect(scr, &cl);
    sizes(C, l->look);
    for (int y = 0; y < l->h; y++) for (int x = 0; x < l->w; x++) {
        SDL_Rect r = {ox + x * C, oy + y * C, C, C};
        if (!SDL_HasIntersection(&r, &cl)) continue;
        box(scr, r, p[(x + y) & 1]);
    }
    for (int y = 0; y < l->h; y++) for (int x = 0; x < l->w; x++) {
        int it = l->item[y][x];
        if (seen && seen[y][x] && !it) mid(spr[S_TRACE], PX(x), PY(y));
        if (dots && it >= ROBH) {               /* on the table one sees where a robot walks */
            Robot r[MAXROB];
            Level one = *l;
            memset(one.item, 0, sizeof one.item); one.item[y][x] = (Uint8)it;
            find_robots(&one, r);
            for (int k = 0; k <= r[0].n; k++) { int u = PX(r[0].x) + (r[0].up ? 0 : k * C), v = PY(r[0].y) + (r[0].up ? k * C : 0); box(scr, (SDL_Rect){u - 3, v - 3, 6, 6}, 0xe23c36); }
        }
    }
    mid(spr[S_SHADE], PX(l->sx), PY(l->sy)); mid(spr[S_SHADE], PX(l->ex), PY(l->ey));
    for (int pass = 0; pass < 2; pass++) {      /* the sides of the walls first, then their tops */
        int dy = pass ? 0 : deep;
        for (int y = 0; y <= l->h; y++) for (int x = 0; x <= l->w; x++) {
            SDL_Rect r = {ox + x * C - h, oy + y * C - h, C + t, C + t + deep};
            if (!SDL_HasIntersection(&r, &cl)) continue;
            int e = x < l->w && (y == 0 || y == l->h || l->down[y - 1][x] == WALL), s = y < l->h && (x == 0 || x == l->w || l->right[y][x - 1] == WALL);
            int west = x > 0 && (y == 0 || y == l->h || l->down[y - 1][x - 1] == WALL), n = y > 0 && (x == 0 || x == l->w || l->right[y - 1][x - 1] == WALL);
            int X = ox + x * C, Y = oy + y * C;
            if (e) box(scr, (SDL_Rect){X, Y - h + dy, C, t}, p[pass ? 2 : 3]);
            if (s) box(scr, (SDL_Rect){X - h, Y + dy, t, C}, p[pass ? 2 : 3]);
            if (e || s || west || n) put(spr[pass ? S_NODE : S_SIDE], scr, X - spr[S_NODE]->w / 2, Y - spr[S_NODE]->h / 2 + dy);
        }
    }
    for (int y = 0; y < l->h; y++) for (int x = 0; x < l->w; x++) for (int d = 0; d < 2; d++) {
        int e = d ? l->down[y][x] : l->right[y][x];
        static const Uint32 DC[3][2] = {{0xe23c36, 0x9c1f1c}, {0x2f6df4, 0x1c48ab}, {0x1f9a45, 0x126b2d}};
        if (e < DOOR || (d ? y == l->h - 1 : x == l->w - 1)) continue;
        int cx = d ? PX(x) : ox + (x + 1) * C, cy = d ? oy + (y + 1) * C : PY(y), b = h - 1;
        SDL_Rect a = d ? (SDL_Rect){cx - C / 2 + h, cy - b, C - t, b * 2 + 1} : (SDL_Rect){cx - b, cy - C / 2 + h, b * 2 + 1, C - t}, u = a;
        u.y += deep;
        box(scr, u, DC[e - DOOR][1]); box(scr, a, DC[e - DOOR][0]);
        mid(spr[S_SIGN + e - DOOR], cx, cy);
    }
    for (int y = 0; y < l->h; y++) for (int x = 0; x < l->w; x++) {
        int it = l->item[y][x];
        if (it && it < ROBH) mid(spr[it == STAR ? S_STAR : it < LAMP ? S_KEY + it - KEY : it == LAMP ? S_LAMP : S_PORTAL + it - PORTAL], PX(x), PY(y));
        else if (dots && it >= ROBH) mid(spr[S_ROBOT], PX(x), PY(y) - C / 14);
    }
    if (rocket) mid(spr[S_ROCKET], PX(l->ex), PY(l->ey) - C / 14);
}
static void add(int kind, int arg, SDL_Rect r) { if (nitems < (int)SDL_arraysize(items)) items[nitems++] = (Item){r, kind, arg}; }
static void button(int b, int x, int y)
{
    put(btn[b][hover == nitems], scr, x - 8, y - 8);
    add(K_BTN, b, (SDL_Rect){x, y, btn[b][0]->w - 16, 44});
}
static void ghost(int b, int x, int y) { SDL_SetSurfaceAlphaMod(btn[b][0], 90); put(btn[b][0], scr, x - 8, y - 8); SDL_SetSurfaceAlphaMod(btn[b][0], 255); }
/* words on more lines, each at most w wide; returns the lines */
static int lines(TTF_Font *f, const char *s, int x, int y, int w, int step, SDL_Color c, int align)
{
    char l[200] = "", t[400];
    int n = 0, tw;
    while (*s) {
        int k = (int)strcspn(s, " ");
        snprintf(t, sizeof t, "%s%s%.*s", l, *l ? " " : "", k, s);
        TTF_SizeUTF8(f, t, &tw, NULL);
        if (tw > w && *l) { text(f, l, x, y + n++ * step, c, align, 0); snprintf(l, sizeof l, "%.*s", k, s); }
        else snprintf(l, sizeof l, "%.190s", t);
        s += k; while (*s == ' ') s++;
    }
    if (*l) text(f, l, x, y + n++ * step, c, align, 0);
    return n;
}
static const SDL_Color GOLD = {255, 212, 92, 255};
static void time_text(char *s, size_t n, int tenths) { snprintf(s, n, "%d:%02d", tenths / 600, tenths / 10 % 60); }

static void still_header(void)
{
    char s[80];
    SDL_Rect r = {0, 0, W, TOP};
    SDL_BlitSurface(fondo[g.l.look], &r, scr, &(SDL_Rect){0, 0, 0, 0});
    nitems = 0;
    button(B_INDIETRO, 20, 10);
    if (g.from == DUEL) {
        put(headpic[0], scr, 200, 10); put(headpic[1], scr, 724, 10);
        text(f18, "Arancio", 250, 11, WHITE, 0, 0); text(f15, "tasti W A S D", 250, 33, LILAC, 0, 0);
        text(f18, "Azzurro", 716, 11, WHITE, 2, 0); text(f15, "tasti freccia", 716, 33, LILAC, 2, 0);
        if (now < msg_until) text(f24, msg, 460, 17, GOLD, 1, 0);
        else { snprintf(s, sizeof s, "%d – %d", wins[0], wins[1]); text(f28, s, 460, 14, WHITE, 1, 0); }
    } else {
        if (now < msg_until) {
            int w = 0;
            TTF_SizeUTF8(f16, msg, &w, NULL);
            lines(f16, msg, 204, w > 226 ? 12 : 22, 226, 20, GOLD, 0);
        } else {
            if (g.from == STORY) snprintf(s, sizeof s, "%s %d", PLACE[g.place], g.n + 1);
            else if (g.from == SURPRISE) snprintf(s, sizeof s, "%s a sorpresa", PLACE[g.place]);
            else { snprintf(s, sizeof s, "%.70s", *ed.name ? ed.name : "Il tuo labirinto"); nome_corto(s); }
            text(f20, s, 204, 20, WHITE, 0, 226);
        }
        for (int i = 0, k = 0; i < 3; i++) if (g.keys >> i & 1) put(keypic[i], scr, 438 + k++ * 36, 15);
        int total = 3;
        if (g.from == OWN) { total = g.stars; for (int i = 0; i < CELLS; i++) total += g.l.item[i / MW][i % MW] == STAR; }
        for (int i = 0; i < SDL_min(3, total); i++) put(starpic[0][i < g.stars], scr, 556 + i * 34, 16);
        button(B_AIUTO, 668, 10);
    }
    mark(0, r);
}
/* scr is set to another sheet for a moment, so the kit's functions draw there */
static void on(SDL_Surface *s, void (*f)(void)) { SDL_Surface *k = scr; scr = s; f(); scr = k; }
static int dark(void) { return g.l.look == 2 && mode == PLAY; }

static void darken(SDL_Rect r)                  /* from the lit maze: what one has seen stays a little visible */
{
    for (int y = SDL_max(TOP, r.y); y < SDL_min(H, r.y + r.h); y++) {
        Uint32 *o = (Uint32 *)((Uint8 *)bg->pixels + y * bg->pitch), *i = (Uint32 *)((Uint8 *)lit->pixels + y * lit->pitch), *f = (Uint32 *)((Uint8 *)fondo[2]->pixels + y * fondo[2]->pitch);
        int cy = y >= oy ? (y - oy) / C : -1;
        for (int x = SDL_max(0, r.x); x < SDL_min(W, r.x + r.w); x++) {
            int cx = x >= ox ? (x - ox) / C : -1, in = cx >= 0 && cy >= 0 && cx < g.l.w && cy < g.l.h;
            o[x] = !in ? f[x] : mix(i[x], 0x1a0a30, g.known[cy][cx] ? 165 : 255);
        }
    }
}
/* the maze again, inside a rectangle only (NULL = all) */
static void still_maze(SDL_Rect *r)
{
    SDL_Rect all = {0, TOP, W, H - TOP}, c = r ? *r : all;
    SDL_Surface *k = scr;
    if (r && !SDL_IntersectRect(r, &all, &c)) return;
    scr = g.l.look == 2 ? lit : bg;
    SDL_SetClipRect(scr, &c);
    SDL_BlitSurface(fondo[g.l.look], &c, scr, &(SDL_Rect){c.x, c.y, 0, 0});
    draw_maze(&g.l, g.seen, mode == PLAY, 0);
    SDL_SetClipRect(scr, NULL);
    if (g.l.look == 2) { if (dark()) darken(c); else SDL_BlitSurface(lit, &c, bg, &(SDL_Rect){c.x, c.y, 0, 0}); }
    scr = k;
    mark(0, c);
}
static void cell_again(int x, int y) { still_maze(&(SDL_Rect){ox + x * C - 2, oy + y * C - 2, C + 4, C + 4}); }

static void draw_menu(void)
{
    char s[80];
    put(bg_plain, scr, 0, 0);
    nitems = 0;
    button(B_ESCI, 20, 10);
    text(f28, "Labirinto", 204, 14, WHITE, 0, 0);
    if (has_game) button(B_CONTINUA, 620, 10);
    for (int i = 0; i < 4; i++) {
        int x = 24 + i * 192, y = 84, n = 0;
        put(carta[hover == nitems], scr, x, y);
        put(placepic[i], scr, x + 48, y + 10);
        text(f20, PLACE[i], x + 88, y + 94, WHITE, 1, 0);
        text(f15, WHAT[i], x + 88, y + 118, LILAC, 1, 0);
        for (int k = 0; k < NLEV; k++) n += SDL_max(0, best_stars[i][k] - 1);
        snprintf(s, sizeof s, "%d di 30", n);
        put(starpic[2][n > 0], scr, x + 40, y + 139); text(f15, s, x + 66, y + 140, WHITE, 0, 0);
        add(K_PLACE, i, (SDL_Rect){x, y, 176, 170});
    }
    for (int i = 0; i < 2; i++) {
        int x = 24 + i * 387, y = 280;
        put(largo[hover == nitems], scr, x, y);
        put(i ? pic_two : pic_build, scr, x + 16, y + 12);
        text(f20, i ? "Contro un amico" : "Costruisci", x + 106, y + 24, WHITE, 0, 0);
        text(f15, i ? "Chi arriva prima al razzo?" : "Disegna i tuoi labirinti e provali", x + 106, y + 52, LILAC, 0, 0);
        add(i ? K_DUEL : K_BUILD, 0, (SDL_Rect){x, y, 365, 96});
    }
    text(f16, "Usa le frecce, oppure clicca dove vuoi andare. Per saperne di più clicca il punto interrogativo.", W / 2, 412, LILAC, 1, 0);
}
static int open_level(int pc, int n) { (void)pc; (void)n; return 1; }     /* nothing is locked: an older child may start where it gets interesting */
static void draw_levels(void)
{
    char s[80];
    put(fondo[place], scr, 0, 0);
    nitems = 0;
    button(B_INDIETRO, 20, 10);
    text(f28, PLACE[place], 204, 14, WHITE, 0, 0);
    text(f18, RULE[place], W / 2, 74, WHITE, 1, 0);
    for (int i = 0; i < NLEV; i++) {
        int x = 36 + i % 5 * 148, y = 112 + i / 5 * 124, ok = open_level(place, i);
        put(tile[!ok ? 2 : hover == nitems && ok], scr, x, y);
        if (!ok) { put(lock, scr, x + 68 - lock->w / 2, y + 56 - lock->h / 2); continue; }
        snprintf(s, sizeof s, "%d", i + 1);
        text(f40, s, x + 68, y + 12, WHITE, 1, 0);
        for (int k = 0; k < 3; k++) put(starpic[0][k < best_stars[place][i] - 1], scr, x + 19 + k * 34, y + 68);
        add(K_LEVEL, i, (SDL_Rect){x, y, 136, 112});
    }
    button(B_CASO, 310, 384);
}
static void draw_end(void)
{
    char s[100], a[20], b[20];
    put(bg, scr, 0, 0);
    nitems = 0;
    button(B_INDIETRO, 20, 10);
    put(panel, scr, 120, 84);
    if (g.from == DUEL) {
        int over = wins[winner] == 3;
        snprintf(s, sizeof s, over ? "Ha vinto %s!" : "Un punto per %s!", winner ? "Azzurro" : "Arancio");
        text(f28, s, W / 2, 108, over ? GOLD : WHITE, 1, 0);
        put(big[S_ASTRO + winner * 8 + 2], scr, W / 2 - 48, 158);
        snprintf(s, sizeof s, "Arancio %d – %d Azzurro", wins[0], wins[1]);
        text(f20, s, W / 2, 268, WHITE, 1, 0);
        text(f16, over ? "Facciamo un’altra sfida?" : "Vince chi arriva a 3 punti.", W / 2, 300, LILAC, 1, 0);
        button(over ? B_ANCORA : B_AVANTI, over ? 325 : 320, 350);
        return;
    }
    text(f28, g.stars == 3 ? "Bravissimo!" : "Sei arrivato al razzo!", W / 2, 108, g.stars == 3 ? GOLD : WHITE, 1, 0);
    for (int i = 0; i < 3; i++) put(starpic[1][i < g.stars], scr, W / 2 - 126 + i * 88, 156);
    time_text(a, sizeof a, g.tenths); time_text(b, sizeof b, g.from == STORY ? best_time[g.place][g.n] : 0);
    if (g.from == STORY && !newbest) snprintf(s, sizeof s, "Tempo %s   Il tuo migliore %s", a, b);
    else snprintf(s, sizeof s, newbest ? "Tempo %s: il tuo migliore!" : "Tempo %s", a);
    text(f20, s, W / 2, 252, WHITE, 1, 0);
    if (g.stars < 3 && g.from != OWN) text(f16, g.stars == 2 ? "Ti manca una stella." : "Cerca le stelle nei vicoli ciechi.", W / 2, 290, LILAC, 1, 0);
    if (g.from == OWN) { button(B_MODIFICA, 240, 350); button(B_ANCORA, 410, 350); }
    else { button(B_LIVELLI, 164, 350); button(B_ANCORA, 308, 350); button(B_AVANTI, 472, 350); }
}

/* ---------------------------------------------------------------- the table where mazes are built */
static void bar(int i, int b, int on) { SDL_Rect r = barra_tasto(i, hover == nitems, on); if (on) add(K_BTN, b, r); }
static void draw_edit(void)
{
    char s[220];
    put(bg_plain, scr, 0, 0);
    nitems = 0;
    button(B_INDIETRO, 20, 10);
    snprintf(s, sizeof s, "%s", *ed.name ? ed.name : "Labirinto nuovo"); if (*ed.name) nome_corto(s); text(*ed.name ? f18 : f16, s, 204, 21, WHITE, 0, 138);
    bar(B_UNDO, B_ANNULLA, nundo); bar(B_REDO, B_RIFAI, nredo); bar(B_NEW, B_SVUOTA, 1); bar(B_OPEN, B_APRI, 1); bar(B_SAVE, B_SALVA, 1);
    for (int i = 0; i < NTOOL; i++) {
        int x = 7, y = 68 + i * 45;
        put(toolbox[i == tool ? 2 : hover == nitems], scr, x, y);
        SDL_Surface *p = i == T_KEY ? keypic[color] : i == T_DOOR ? colpic[color] : i == T_PORTAL ? portpic[color & 1] : toolpic[i];
        put(p, scr, x + 17 - p->w / 2, y + 21 - p->h / 2);
        text(f15, TOOL[i], x + 34, y + 12, i == tool ? DARK : WHITE, 0, 0);
        add(K_TOOL, i, (SDL_Rect){x, y - 1, 98, 45});
    }
    lines(f15, THINT[tool], 738, 76, 108, 19, WHITE, 1);
    int nc = tool == T_KEY || tool == T_DOOR ? 3 : tool == T_PORTAL ? 2 : 0;
    for (int i = 0; i < nc; i++) {
        int cx = 738 + (i * 2 - nc + 1) * 18, cy = 186;
        if (i == (nc == 2 ? color & 1 : color)) disc(scr, cx - .5, cy - .5, 17, SUN); else if (hover == nitems) disc(scr, cx - .5, cy - .5, 17, MAUVE);
        SDL_Surface *p = tool == T_KEY ? keypic[i] : tool == T_DOOR ? colpic[i] : portpic[i];
        put(p, scr, cx - p->w / 2, cy - p->h / 2);
        add(K_COLOR, i, (SDL_Rect){cx - 18, cy - 18, 36, 36});
    }
    text(f15, "Dove siamo?", 738, 222, LILAC, 1, 0);
    for (int i = 0; i < 4; i++) {
        int cx = 712 + i % 2 * 52, cy = 268 + i / 2 * 52;
        if (i == ed.l.look) disc(scr, cx - .5, cy - .5, 24, SUN); else if (hover == nitems) disc(scr, cx - .5, cy - .5, 24, MAUVE);
        mid(lookpic[i], cx, cy);
        add(K_LOOK, i, (SDL_Rect){cx - 25, cy - 25, 50, 50});
    }
    button(B_RIEMPI, 692, 372); button(B_PROVA, 680, 424);
    C = EC; ox = EX; oy = EY;
    draw_maze(&ed.l, NULL, 1, 1);
    for (int y = 1; y < EH; y++) for (int x = 1; x < EW; x++) box(scr, (SDL_Rect){EX + x * EC - 1, EY + y * EC - 1, 3, 3}, PAL[ed.l.look][3]);
    mid(spr[S_ASTRO + 2], PX(ed.l.sx), PY(ed.l.sy) - C / 14);
    if (now < msg_until) {
        int w = 0, x = EX + EW * EC / 2;
        TTF_SizeUTF8(f18, msg, &w, NULL);
        aiuto_box(scr, x - w / 2 - 23, 415, w + 46, 48, 24, 0, NIGHT); aiuto_box(scr, x - w / 2 - 20, 418, w + 40, 42, 21, 0, SUN);
        text(f18, msg, x, 428, DARK, 1, 0);
    }
}
static int is_maze(const char *n) { return is_picture(n) && work_data(n, NULL, 0, MARK); }
static void thumb_page(void)
{
    char p[1024];
    for (int i = 0; i < 8; i++) {
        int k = page * 8 + i - 1;               /* the first card is the new one */
        SDL_FreeSurface(thumbs[i]); thumbs[i] = NULL;
        if (k < 0 || k >= nworks) continue;
        snprintf(p, sizeof p, "%s/%s", workdir, works[k].name);
        SDL_Surface *s = IMG_Load(p), *c = s ? SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ARGB8888, 0) : NULL;
        if (c) thumbs[i] = smaller(c, 156, 108);
        SDL_FreeSurface(s); SDL_FreeSurface(c);
    }
}
static void draw_open(void)
{
    char s[256];
    int pages = (nworks + 1 + 7) / 8;
    put(bg_plain, scr, 0, 0);
    nitems = 0;
    button(B_INDIETRO, 20, 10);
    text(f28, "I tuoi labirinti", 204, 14, WHITE, 0, 300);
    if (pages > 1) {
        if (page) button(B_PRIMA, 600, 10); else ghost(B_PRIMA, 600, 10);
        if (page + 1 < pages) button(B_DOPO, 736, 10); else ghost(B_DOPO, 736, 10);
        snprintf(s, sizeof s, "%d di %d", page + 1, pages); text(f18, s, 690, 21, WHITE, 1, 0);
    }
    for (int i = 0; i < 8 && page * 8 + i <= nworks; i++) {
        int x = 24 + i % 4 * 192, y = 78 + i / 4 * 200, k = page * 8 + i - 1;
        put(card, scr, x, y);
        if (hover == nitems) put(card_f, scr, x - 8, y - 8);
        if (k < 0) {
            disc(scr, x + 87.5, y + 65.5, 40, SUN); box(scr, (SDL_Rect){x + 66, y + 62, 44, 8}, NIGHT); box(scr, (SDL_Rect){x + 84, y + 44, 8, 44}, NIGHT);
            text(f18, "Nuovo", x + 88, y + 136, DARK, 1, 160);
            add(K_NEW, 0, (SDL_Rect){x, y, 176, 180});
            continue;
        }
        if (thumbs[i]) put(thumbs[i], scr, x + 88 - thumbs[i]->w / 2, y + 66 - thumbs[i]->h / 2);
        snprintf(s, sizeof s, "%s", works[k].name);
        nome_corto(s);
        text(f18, s, x + 88, y + 136, DARK, 1, 152);
        add(K_WORK, k, (SDL_Rect){x, y, 176, 180});
    }
}

/* ---------------------------------------------------------------- moving pictures */
static void sprite(SDL_Surface *s, double cx, double cy)
{
    int x = (int)lround(cx) - s->w / 2, y = (int)lround(cy) - s->h / 2, y0 = SDL_max(TOP, y);
    put(s, scr, x, y);
    mark(1, (SDL_Rect){x, y0, s->w, y + s->h - y0});
}
static void where(const Player *p, double *x, double *y) { *x = p->x + (p->nx - p->x) * p->t; *y = p->y + (p->ny - p->y) * p->t; }
static double robot_time(void) { return clock_t0 * 2.75; }      /* half the pace of the astronaut */
static void draw_robots(void)
{
    for (int i = 0; i < nrob; i++) { double x, y; robot_at(&rob[i], robot_time(), &x, &y); sprite(spr[S_ROBOT + ((int)(now * 4) & 1)], ox + x * C + C / 2., oy + y * C + C / 2. - C / 14.); }
}
static void draw_players(void)
{
    for (int i = 0; i < npl; i++) {
        double x, y;
        Player *p = &pl[i];
        if (mode != PLAY && i == winner) continue;
        if (now < p->safe_until && ((int)(now * 10) & 1)) continue;
        where(p, &x, &y);
        /* pictures: right, down, left, up; two steps each */
        int step = p->moving ? (int)(now * 8) & 1 : 0;
        sprite(spr[S_ASTRO + p->side * 8 + p->dir * 2 + step], ox + x * C + C / 2., oy + y * C + C / 2. - C / 12.);
    }
}
static void light(void)                         /* a round light that goes with the astronaut */
{
    double x, y;
    int r = (int)(C * (2.1 + .7 * SDL_min(3, g.lamps))), n = r * 2;
    if (mask_r != r || mask_c != C || mask_l != g.lamps) {
        free(mask); mask = malloc((size_t)n * n);
        if (!mask) exit(1);
        for (int v = 0; v < n; v++) for (int u = 0; u < n; u++) { double a = (r - hypot(u + .5 - r, v + .5 - r)) / (r * .32); mask[v * n + u] = (Uint8)(255 * SDL_max(0, SDL_min(1, a))); }
        mask_r = r; mask_c = C; mask_l = g.lamps;
    }
    where(&pl[0], &x, &y);
    int cx = (int)(ox + x * C + C / 2.), cy = (int)(oy + y * C + C / 2.);
    SDL_Rect q = {cx - r, cy - r, n, n}, all = {0, TOP, W, H - TOP}, c;
    if (!SDL_IntersectRect(&q, &all, &c)) return;
    SDL_BlitSurface(lit, &c, tmp, &(SDL_Rect){c.x, c.y, 0, 0});
    SDL_Surface *k = scr;
    scr = tmp;
    draw_robots(); draw_players();
    scr = k;
    for (int v = c.y; v < c.y + c.h; v++) {
        Uint32 *o = (Uint32 *)((Uint8 *)scr->pixels + v * scr->pitch), *i = (Uint32 *)((Uint8 *)tmp->pixels + v * tmp->pitch);
        Uint8 *m = mask + (v - q.y) * n - q.x;
        for (int u = c.x; u < c.x + c.w; u++) if (m[u]) o[u] = m[u] == 255 ? i[u] : mix(o[u], i[u], m[u]);
    }
    nd[1] = 0;
    mark(1, c);
}
static void overlay(void);
static void frame(void)
{
    Uint32 t = SDL_GetTicks();
    if (!(scr = SDL_GetWindowSurface(win))) return;
    nd[1] = 0;
    for (int i = 0; i < nd[0]; i++) { SDL_Rect r = dirty[0][i], d = r; SDL_BlitSurface(bg, &r, scr, &d); }
    SDL_SetClipRect(scr, &(SDL_Rect){0, TOP, W, H - TOP});
    if (mode == EDIT) overlay();
    else {
        if (dark()) light(); else { draw_robots(); draw_players(); }
        if (mode == PLAY && now < help_until) {
            int x = help_x, y = help_y;
            for (int i = 0; i < nhelp; i++) {
                sprite(spr[S_DOT], PX(x) + DX[help[i]] * C / 2, PY(y) + DY[help[i]] * C / 2);
                x += DX[help[i]]; y += DY[help[i]];
                sprite(spr[S_DOT], PX(x), PY(y));
                int k = twin(&g.l, x, y);
                if (k >= 0) { x = k % MW; y = k / MW; sprite(spr[S_DOT], PX(x), PY(y)); }
            }
        }
        if (mode == LAUNCH) {
            double a = now - launch_at, up = a < .35 ? 0 : (a - .35) * (a - .35) * 700, y = PY(g.l.ey) - C / 14. - up;
            sprite(spr[S_FIRE], PX(g.l.ex) + ((int)(now * 20) & 1), y + C * .86);
            sprite(spr[S_ROCKET], PX(g.l.ex) + (a < .35 ? ((int)(now * 20) & 1) * 2 - 1 : 0), y);
        }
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
static void draw(void)                          /* the whole window */
{
    if (!(scr = SDL_GetWindowSurface(win))) return;
    if (mode == PLAY || mode == LAUNCH) { on(bg, still_header); still_maze(NULL); nd[0] = 0; mark(0, (SDL_Rect){0, 0, W, H}); frame(); return; }
    if (mode == EDIT) { on(bg, draw_edit); nd[0] = 0; mark(0, (SDL_Rect){0, 0, W, H}); frame(); return; }
    if (mode == MENU) draw_menu(); else if (mode == LEVELS) draw_levels(); else if (mode == END) draw_end(); else draw_open();
    SDL_UpdateWindowSurface(win);
}
static void header(void) { if (mode == EDIT) draw(); else if (mode == PLAY || mode == LAUNCH) on(bg, still_header); }
static void tell(const char *s, double secs) { snprintf(msg, sizeof msg, "%s", s); msg_until = now + secs; header(); }

/* ---------------------------------------------------------------- the game */
static void know(void)                          /* in the dark: remember the cells around */
{
    int r = 2 + (g.lamps > 1);
    for (int y = SDL_max(0, g.y - r); y <= SDL_min(g.l.h - 1, g.y + r); y++) for (int x = SDL_max(0, g.x - r); x <= SDL_min(g.l.w - 1, g.x + r); x++)
        if (abs(x - g.x) + abs(y - g.y) <= r && !g.known[y][x]) {
            g.known[y][x] = 1;
            SDL_Rect c = {ox + x * C, oy + y * C, C, C};
            if (dark()) { darken(c); mark(0, c); }
        }
}
/* shows g and starts to play; new = 0 goes on from where it was */
static void enter_game(int new)
{
    if (new) {
        g.x = g.l.sx; g.y = g.l.sy;
        g.keys = g.stars = g.lamps = g.helped = g.tenths = 0;
        memset(g.seen, 0, sizeof g.seen); memset(g.known, 0, sizeof g.known);
        g.seen[g.y][g.x] = g.known[g.l.ey][g.l.ex] = 1;      /* also in the dark one sees where the rocket is */
    }
    C = SDL_min(72, SDL_min((W - 20) / g.l.w, (H - TOP - 16) / g.l.h));
    ox = (W - C * g.l.w) / 2; oy = TOP + 1 + (H - TOP - 6 - C * g.l.h) / 2;
    npl = 1 + (g.from == DUEL);
    memset(pl, 0, sizeof pl);
    for (int i = 0; i < npl; i++) {
        pl[i].x = pl[i].nx = i ? g.l.w - 1 - g.x : g.x; pl[i].y = pl[i].ny = g.y;
        pl[i].dir = 1; pl[i].side = i; pl[i].tap = -1;
    }
    nrob = find_robots(&g.l, rob);
    mode = PLAY; hover = -1; winner = -1;
    now = 1; clock_t0 = 0; help_until = msg_until = ready_at = 0; nhelp = 0;
    f_n = f_sum = f_max = 0;
    has_game = g.from != DUEL && g.from != OWN;
    know();
    if (g.from == DUEL) { ready_at = now + 1.5; snprintf(msg, sizeof msg, "Pronti…"); msg_until = ready_at; }
    else if (new && g.from == STORY && g.n == 0) { snprintf(msg, sizeof msg, "%s", RULE[g.place]); msg_until = now + 6; }
    if (trace) {
        Uint8 w[600];
        int n = solve(&g.l, g.x, g.y, g.keys, nrob > 0, w, 600);
        printf("maze %d %d %d cell %d at %d %d way ", g.from, g.place, g.n, C, ox, oy);
        for (int i = 0; i < n && i < 600; i++) putchar("RDLUw"[w[i]]);
        printf("\n"); fflush(stdout);
    }
    draw();
}
static void start_story(int pc, int n) { g.from = STORY; g.place = place = pc; g.n = n; story_level(&g.l, pc, n); enter_game(1); }
static void start_surprise(void) { g.from = SURPRISE; g.place = place; g.n = 3 + rand() % 7; g.seed = (Uint32)rand() + 5000; make_level(&g.l, place, g.n, g.seed); enter_game(1); }
static void start_duel(void) { g.from = DUEL; g.place = 0; g.n = wins[0] + wins[1]; seed = (Uint32)rand() | 1; make_duel(&g.l, g.n); enter_game(1); }
static void start_own(void) { g.from = OWN; g.place = ed.l.look; g.n = 0; g.l = ed.l; enter_game(1); }

static void finish(int who)
{
    winner = who; mode = LAUNCH; launch_at = now; has_game = 0; newbest = 0; help_until = msg_until = 0;
    if (g.from == DUEL) wins[who]++;
    fatto_bene("labirinto", g.from != DUEL && g.from != OWN && g.place >= 2); suono(SU_TURBO); suono(SU_WIN);
    if (g.from == STORY) {
        Uint8 *s = &best_stars[g.place][g.n];
        int *t = &best_time[g.place][g.n];
        newbest = !*s || g.tenths < *t;
        if (newbest) *t = g.tenths;
        if (g.stars + 1 > *s) *s = (Uint8)(g.stars + 1);
        save_progress();
    }
    if (g.from != OWN && g.from != DUEL) keep_game();
    if (trace) { printf("rocket who %d stars %d time %d\n", who, g.stars, g.tenths); fflush(stdout); }
    if (times) { printf("labirinto: %u pictures, %.1f ms each, slowest %u ms\n", f_n, f_n ? (double)f_sum / f_n : 0, f_max); fflush(stdout); }
    header(); still_maze(NULL);
}
/* a player has reached a cell */
static void arrive(Player *p, int solo)
{
    char s[80];
    int x = p->x, y = p->y, it = g.l.item[y][x];
    if (solo) {
        int fresh = !g.seen[y][x];
        g.x = x; g.y = y; g.seen[y][x] = 1;
        if (it == STAR || (it >= KEY && it < PORTAL)) {
            g.l.item[y][x] = NONE; fresh = 1;
            suono(it == STAR ? SU_STAR : SU_COIN);
            if (it == STAR) { g.stars++; if (g.stars == 3) tell("Hai tutte le stelle! Ora al razzo.", 3); }
            else if (it == LAMP) { g.lamps++; tell("Ora vedi più lontano!", 2.5); }
            else { g.keys |= 1 << (it - KEY); snprintf(s, sizeof s, "Hai la chiave %s!", KNAME[it - KEY]); tell(s, 2.5); }
            on(bg, still_header);
            if (trace) { printf("take %d at %d %d\n", it, x, y); fflush(stdout); }
        }
        if (fresh) cell_again(x, y);
    }
    int k = twin(&g.l, x, y);
    if (k >= 0) { suono(SU_POP); p->x = k % MW; p->y = k / MW; p->npath = 0; if (solo) { g.x = p->x; g.y = p->y; g.seen[g.y][g.x] = 1; } }
    p->nx = p->x; p->ny = p->y;
    if (solo) know();
    if (p->x == g.l.ex && p->y == g.l.ey) finish((int)(p - pl));
}
static int can_go(Player *p, int d, int speak)
{
    char s[80];
    Uint8 *e = edge(&g.l, p->x, p->y, d);
    if (*e == FREE) return 1;
    if (*e == WALL) return 0;
    if (g.keys >> (*e - DOOR) & 1) {
        *e = FREE; suono(SU_DOOR);
        still_maze(&(SDL_Rect){ox + p->x * C - C, oy + p->y * C - C, C * 3, C * 3 + 8});
        return 1;
    }
    if (speak) { snprintf(s, sizeof s, "Ti serve la chiave %s.", KNAME[*e - DOOR]); if (strcmp(s, msg) || now > msg_until - 1) tell(s, 2.5); }
    return 0;
}
static int pressed(int side, int d)             /* the arrows for the blue one, the letters for the orange one, both when alone */
{
    static const SDL_Scancode A[4] = {SDL_SCANCODE_RIGHT, SDL_SCANCODE_DOWN, SDL_SCANCODE_LEFT, SDL_SCANCODE_UP}, B[4] = {SDL_SCANCODE_D, SDL_SCANCODE_S, SDL_SCANCODE_A, SDL_SCANCODE_W};
    const Uint8 *k = SDL_GetKeyboardState(NULL);
    return npl == 1 ? k[A[d]] || k[B[d]] : k[side ? A[d] : B[d]];
}
static int choose(Player *p)                    /* the next direction, or -1: the last key pressed first, then the others still down */
{
    if (p->tap >= 0 && can_go(p, p->tap, 1)) { int d = p->tap; p->tap = -1; return d; }    /* one press is one step; a key still down goes on below */
    int bestd = -1;
    for (int d = 0; d < 4; d++) if (d != p->tap && pressed(p->side, d) && can_go(p, d, 1) && (bestd < 0 || p->stamp[d] > p->stamp[bestd])) bestd = d;
    if (bestd >= 0) return bestd;
    if (p->ipath < p->npath) { int d = p->path[p->ipath++]; if (can_go(p, d, 1)) return d; p->npath = 0; }
    return -1;
}
static void walk(Player *p, double dt)
{
    double go = dt * 5.5;
    if (p->tap >= 0 && now > p->tap_until && !pressed(p->side, p->tap)) p->tap = -1;
    while (go > 0 && mode == PLAY) {
        if (!p->moving) {
            int d = choose(p);
            if (d < 0) return;
            p->dir = d; p->nx = p->x + DX[d]; p->ny = p->y + DY[d]; p->t = 0; p->moving = 1;
        } else if (p->dir == ((p->tap >= 0 ? p->tap : -9) + 2) % 4 && pressed(p->side, p->tap)) {      /* turn back at once */
            int x = p->x, y = p->y;
            p->x = p->nx; p->y = p->ny; p->nx = x; p->ny = y; p->t = 1 - p->t; p->dir = p->tap; p->tap = -1; p->npath = 0;
        }
        double k = SDL_min(go, 1 - p->t);
        p->t += k; go -= k;
        if (p->t > .9999) { p->x = p->nx; p->y = p->ny; p->t = 0; p->moving = 0; arrive(p, npl == 1); }
    }
}
static void step(double dt)
{
    int showing = now < msg_until;
    now += dt;
    if (showing && now >= msg_until) {
        if (g.from == DUEL && now < ready_at + .5) tell("Via!", .7); else header();
    }
    if (mode == LAUNCH) { if (now > launch_at + 1.25) { mode = END; hover = -1; draw(); } return; }
    if (now < ready_at) return;
    clock_t0 += dt;
    static double rest;
    rest += dt * 10;
    while (rest >= 1) { rest -= 1; g.tenths++; }
    for (int i = 0; i < npl && mode == PLAY; i++) walk(&pl[i], dt);
    if (mode != PLAY || npl > 1 || now < pl[0].safe_until) return;
    double x, y, rx, ry;
    where(&pl[0], &x, &y);
    for (int i = 0; i < nrob; i++) {
        robot_at(&rob[i], robot_time(), &rx, &ry);
        if (hypot(rx - x, ry - y) > .62) continue;
        Player *p = &pl[0];
        p->x = p->nx = g.x = g.l.sx; p->y = p->ny = g.y = g.l.sy; p->moving = p->npath = 0; p->t = 0; p->tap = -1; p->dir = 1;
        p->safe_until = now + 1.2; help_until = 0;
        if (trace) { printf("caught\n"); fflush(stdout); }
        suono(SU_BAD);
        tell("Il robot ti ha preso! Riparti dall’inizio.", 3);
        break;
    }
}
/* click in the maze: goes there if it is near or straight ahead, so the way is still found by the child */
static void go_to(int mx, int my, int speak)
{
    if (mx < ox || my < oy) return;
    int x = (mx - ox) / C, y = (my - oy) / C, dist[CELLS], prev[CELLS];
    Player *p = &pl[0];
    if (x >= g.l.w || y >= g.l.h) return;
    static Level l;
    l = g.l;
    for (int i = 0; i < CELLS; i++) {           /* doors one has the key of count as open */
        Uint8 *e = &l.right[i / MW][i % MW]; if (*e >= DOOR && g.keys >> (*e - DOOR) & 1) *e = FREE;
        e = &l.down[i / MW][i % MW]; if (*e >= DOOR && g.keys >> (*e - DOOR) & 1) *e = FREE;
    }
    flood(&l, p->nx, p->ny, dist, prev);
    int c = id(x, y), n = dist[c], straight = x == p->nx || y == p->ny;
    if (straight && n != abs(x - p->nx) + abs(y - p->ny)) straight = 0;
    if (n < 0 || (n > 7 && !straight)) { if (speak) tell(n < 0 ? "Di qui non ci arrivi." : "È lontano: clicca un po’ più vicino.", 2); return; }
    p->npath = n; p->ipath = 0; p->tap = -1;
    for (int k = n; k-- > 0; c = prev[c]) for (int d = 0; d < 4; d++) if (id(prev[c] % MW + DX[d], prev[c] / MW + DY[d]) == c && !*edge(&l, prev[c] % MW, prev[c] / MW, d)) p->path[k] = (Uint8)d;
}
static void ask_help(void)
{
    nhelp = SDL_min(10, solve(&g.l, g.x, g.y, g.keys, 0, help, 10));
    if (nhelp < 0) nhelp = 0;
    help_x = g.x; help_y = g.y;
    g.helped++; help_until = now + 4;
    tell("Segui i punti gialli.", 3);
}

/* ---------------------------------------------------------------- building */
static void push_undo(void)
{
    if (nundo == UNDO) memmove(undo, undo + 1, (UNDO - 1) * sizeof *undo), nundo--;
    undo[nundo++] = ed.l; nredo = 0;
}
static void changed(void) { if (!memcmp(&undo[nundo - 1], &ed.l, sizeof ed.l)) nundo--; else ed.saved = 0; }
static void new_table(void)
{
    memset(&ed, 0, sizeof ed);
    ed.l.w = EW; ed.l.h = EH; ed.l.sy = EH / 2; ed.l.ex = EW - 1; ed.l.ey = EH / 2 - 1;
    ed.saved = 1; nundo = nredo = 0;
}
static int nothing(void) { for (int i = 0; i < CELLS; i++) if (ed.l.right[i / MW][i % MW] || ed.l.down[i / MW][i % MW] || ed.l.item[i / MW][i % MW]) return 0; return 1; }
static const char *FULL = "Non riesco a salvare: la memoria è piena.";
static SDL_Surface *maze_picture(void)
{
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, EW * EC + 40, EH * EC + 40, 32, SDL_PIXELFORMAT_ARGB8888), *k = scr;
    if (!s) return NULL;
    scr = s; C = EC; ox = oy = 20;
    box(s, (SDL_Rect){0, 0, s->w, s->h}, NIGHT);
    draw_maze(&ed.l, NULL, 1, 1);
    mid(spr[S_ASTRO + 2], PX(ed.l.sx), PY(ed.l.sy) - C / 14);
    ox = EX; oy = EY; scr = k;
    return s;
}
static int save_maze(void)
{
    if (ed.saved || (!*ed.name && nothing())) return 1;
    if (!*ed.name) free_name(ed.name, sizeof ed.name, "Labirinto", "png");
    SDL_Surface *s = maze_picture();
    if (!s) return 0;
    ed.saved = save_work(s, ed.name, &ed.l, sizeof ed.l, MARK);
    SDL_FreeSurface(s);
    keep_table();
    return ed.saved;
}
/* before another maze takes its place, or the table is left. Until then it stays in ~/.labirinto-disegno, also in a power cut */
static int let_go(void)
{
    if (ed.saved || nothing()) return 1;
    int a = chiedi_salva("Se salvi, ritrovi il labirinto in I miei lavori.");
    if (a == RESTA) return 0;
    if (a == SALVA) { if (save_maze()) return 1; tell(FULL, 4); return 0; }
    new_table(); keep_table();
    return 1;
}
static int near_edge(int mx, int my, int *x, int *y, int *d, double most)       /* the wall place nearest to the pointer */
{
    double fx = (mx - EX) / (double)EC, fy = (my - EY) / (double)EC;
    if (fx < 0 || fy < 0 || fx >= EW || fy >= EH) return 0;
    int vx = (int)floor(fx + .5), hy = (int)floor(fy + .5);
    double a = vx < 1 || vx >= EW ? 9 : fabs(fx - vx), b = hy < 1 || hy >= EH ? 9 : fabs(fy - hy);
    if (SDL_min(a, b) > most) return 0;
    if (a <= b) { *d = 0; *x = vx - 1; *y = (int)fy; } else { *d = 1; *x = (int)fx; *y = hy - 1; }
    return 1;
}
static void wall_line(int mx, int my, int *x, int *y, int *n, int *d)          /* from the first point to the pointer, straight */
{
    int u = SDL_max(0, SDL_min(EW, (int)floor((mx - EX) / (double)EC + .5))), v = SDL_max(0, SDL_min(EH, (int)floor((my - EY) / (double)EC + .5)));
    if (abs(u - node_x) >= abs(v - node_y)) { *d = 1; *x = SDL_min(u, node_x); *y = node_y; *n = abs(u - node_x); }
    else { *d = 0; *x = node_x; *y = SDL_min(v, node_y); *n = abs(v - node_y); }
}
static int edge_tool(void) { return tool == T_WALL || tool == T_DOOR; }
static void yellow(SDL_Rect r) { SDL_IntersectRect(&r, &(SDL_Rect){0, TOP, W, H - TOP}, &r); box(scr, r, SUN); mark(1, r); }
static void overlay(void)                       /* what a click would do, in yellow */
{
    int x, y, d, n;
    if (cur_x < EX - 12 || cur_x > EX + EW * EC + 12 || cur_y < EY - 8 || cur_y > EY + EH * EC + 8) return;
    if (drag && tool == T_WALL) {
        wall_line(cur_x, cur_y, &x, &y, &n, &d);
        if (n) { yellow(d ? (SDL_Rect){EX + x * EC, EY + y * EC - 3, n * EC, 7} : (SDL_Rect){EX + x * EC - 3, EY + y * EC, 7, n * EC}); return; }
    }
    if (edge_tool() || (tool == T_ERASE && near_edge(cur_x, cur_y, &x, &y, &d, .25) && *edge(&ed.l, x, y, d))) {
        if (near_edge(cur_x, cur_y, &x, &y, &d, 1)) yellow(d ? (SDL_Rect){EX + x * EC + 4, EY + (y + 1) * EC - 3, EC - 8, 7} : (SDL_Rect){EX + (x + 1) * EC - 3, EY + y * EC + 4, 7, EC - 8});
        return;
    }
    x = (cur_x - EX) / EC; y = (cur_y - EY) / EC;
    if (cur_x < EX || cur_y < EY || x >= EW || y >= EH) return;
    int X = EX + x * EC + 3, Y = EY + y * EC + 3, s = EC - 6;
    yellow((SDL_Rect){X, Y, s, 3}); yellow((SDL_Rect){X, Y + s - 3, s, 3}); yellow((SDL_Rect){X, Y, 3, s}); yellow((SDL_Rect){X + s - 3, Y, 3, s});
}
static void rub(int mx, int my)
{
    int x, y, d;
    if (near_edge(mx, my, &x, &y, &d, .25) && *edge(&ed.l, x, y, d)) { *edge(&ed.l, x, y, d) = FREE; return; }
    if (mx < EX || my < EY) return;
    x = (mx - EX) / EC; y = (my - EY) / EC;
    if (x < EW && y < EH) ed.l.item[y][x] = NONE;
}
static void place_thing(int mx, int my)
{
    int x, y, d, n = 0, old;
    Level *l = &ed.l;
    if (tool == T_DOOR) { if (near_edge(mx, my, &x, &y, &d, 1)) *edge(l, x, y, d) = (Uint8)(DOOR + color); return; }
    if (mx < EX || my < EY || (x = (mx - EX) / EC) >= EW || (y = (my - EY) / EC) >= EH) return;
    int start = x == l->sx && y == l->sy, end = x == l->ex && y == l->ey;
    if (tool == T_START) { if (!end) { l->sx = (Uint8)x; l->sy = (Uint8)y; l->item[y][x] = NONE; } return; }
    if (tool == T_ROCKET) { if (!start) { l->ex = (Uint8)x; l->ey = (Uint8)y; l->item[y][x] = NONE; } return; }
    if (start || end) return;
    old = l->item[y][x];
    int it = tool == T_STAR ? STAR : tool == T_KEY ? KEY + color : tool == T_PORTAL ? PORTAL + (color & 1) : old == ROBH ? ROBV : ROBH;
    int most = tool == T_STAR ? 3 : tool == T_KEY ? 1 : tool == T_PORTAL ? 2 : 8;
    for (int i = 0; i < CELLS; i++) n += l->item[i / MW][i % MW] == it || (tool == T_ROBOT && l->item[i / MW][i % MW] >= ROBH);
    if (old == it) return;
    if (tool == T_ROBOT && old >= ROBH) n--;
    if (n >= most) {
        if (tool == T_ROBOT || tool == T_STAR) { tell(tool == T_STAR ? "Ci sono già 3 stelle." : "Ci sono già 8 robot.", 2.5); return; }
        for (int i = 0; i < CELLS; i++) if (l->item[i / MW][i % MW] == it) { l->item[i / MW][i % MW] = NONE; break; }      /* it moves here */
    }
    l->item[y][x] = (Uint8)it;
}
static void table_down(int mx, int my)
{
    if (mx < EX - 12 || mx > EX + EW * EC + 12 || my < EY - 8 || my > EY + EH * EC + 8) return;
    push_undo();
    drag = 1;
    node_x = SDL_max(0, SDL_min(EW, (int)floor((mx - EX) / (double)EC + .5))); node_y = SDL_max(0, SDL_min(EH, (int)floor((my - EY) / (double)EC + .5)));
    if (tool == T_ERASE) rub(mx, my);
    else if (tool != T_WALL) { place_thing(mx, my); drag = 0; changed(); }
    draw();
}
static void table_move(int mx, int my)
{
    int px = cur_x, py = cur_y;
    cur_x = mx; cur_y = my;
    if (!drag || tool != T_ERASE) return;
    int n = SDL_max(1, (int)(hypot(mx - px, my - py) / 8));
    Level k = ed.l;
    for (int i = 1; i <= n; i++) rub(px + (mx - px) * i / n, py + (my - py) * i / n);
    if (memcmp(&k, &ed.l, sizeof k)) draw();
}
static void table_up(void)
{
    int x, y, n, d;
    if (!drag) return;
    drag = 0;
    if (tool == T_WALL) {
        wall_line(cur_x, cur_y, &x, &y, &n, &d);
        if (n) { for (int i = 0; i < n; i++) if (d ? y > 0 && y < EH : x > 0 && x < EW) *(d ? &ed.l.down[y - 1][x + i] : &ed.l.right[y + i][x - 1]) = WALL; }
        else if (near_edge(cur_x, cur_y, &x, &y, &d, 1)) *edge(&ed.l, x, y, d) = WALL;
    }
    changed();
    draw();
}
static void edit_mode(void) { mode = EDIT; hover = -1; drag = 0; cur_x = -1; msg_until = 0; draw(); }

/* ---------------------------------------------------------------- input */
static int at(int x, int y)
{
    for (int i = nitems - 1; i >= 0; i--) if (SDL_PointInRect(&(SDL_Point){x, y}, &items[i].r)) return i;
    return -1;
}
static void leave(void)                         /* nothing is lost when one stops, or when the time for today is over */
{
    if (mode == PLAY && has_game) keep_game();
    if (mode == EDIT || mode == OPEN || (mode >= PLAY && mode <= END && g.from == OWN)) { if (drag) table_up(); keep_table(); }
}
static void go(int m) { mode = m; hover = -1; msg_until = 0; draw(); }
static int press_btn(int b)                     /* returns 0 to leave the app */
{
    switch (b) {
    case B_ESCI: leave(); return 0;
    case B_INDIETRO:
        if (mode == EDIT) { if (drag) table_up(); if (!let_go()) { draw(); break; } }
        leave();
        if (mode == OPEN || ((mode == PLAY || mode == LAUNCH || mode == END) && g.from == OWN)) edit_mode();
        else if ((mode == PLAY || mode == LAUNCH || mode == END) && g.from != DUEL) { place = g.place; go(LEVELS); }
        else go(MENU);
        break;
    case B_LIVELLI: place = g.place; go(LEVELS); break;
    case B_CONTINUA: place = g.place; enter_game(0); break;
    case B_CASO: start_surprise(); break;
    case B_AIUTO: ask_help(); break;
    case B_ANCORA:
        if (g.from == STORY) start_story(g.place, g.n);
        else if (g.from == OWN) start_own();
        else if (g.from == DUEL) { wins[0] = wins[1] = 0; start_duel(); }
        else { make_level(&g.l, g.place, g.n, g.seed); enter_game(1); }      /* the same surprise again */
        break;
    case B_AVANTI:
        if (g.from == DUEL) start_duel();
        else if (g.from == SURPRISE) start_surprise();
        else if (g.n + 1 < NLEV) start_story(g.place, g.n + 1);
        else go(MENU);
        break;
    case B_PROVA:
        if (solve(&ed.l, ed.l.sx, ed.l.sy, 0, 0, NULL, 0) < 0) { tell("Nessuna strada porta al razzo! Togli un muro.", 4); break; }
        keep_table(); start_own(); break;
    case B_MODIFICA: edit_mode(); break;
    case B_ANNULLA: if (nundo && !drag) { redo[nredo++] = ed.l; ed.l = undo[--nundo]; ed.saved = 0; draw(); } break;
    case B_RIFAI: if (nredo && !drag) { undo[nundo++] = ed.l; ed.l = redo[--nredo]; ed.saved = 0; draw(); } break;
    case B_SVUOTA: if (!drag && let_go()) { new_table(); keep_table(); } draw(); break;         /* Nuovo */
    case B_RIEMPI: push_undo(); {
        Level old = ed.l;
        seed = (Uint32)rand() | 1; carve(&ed.l, 0, EW - 1);
        for (int i = 0; i < CELLS; i++) {       /* the doors stay where they are */
            int x = i % MW, y = i / MW;
            if (old.right[y][x] >= DOOR) ed.l.right[y][x] = old.right[y][x];
            if (old.down[y][x] >= DOOR) ed.l.down[y][x] = old.down[y][x];
        }
        changed(); draw(); break; }
    case B_SALVA:
        if (nothing()) { tell("Prima disegna qualche muro.", 2.5); break; }
        ed.saved = ed.saved && *ed.name;
        tell(save_maze() ? "Salvato in I miei lavori!" : FULL, 3);
        break;
    case B_APRI:
        load_works(is_maze); page = 0; mode = OPEN; thumb_page(); go(OPEN); break;
    case B_PRIMA: case B_DOPO: page += b == B_DOPO ? 1 : -1; thumb_page(); go(OPEN); break;
    }
    return 1;
}
static int press(int i)
{
    if (i < 0 || i >= nitems) return 1;
    int a = items[i].arg;
    switch (items[i].kind) {
    case K_BTN: return press_btn(a);
    case K_PLACE: place = a; go(LEVELS); break;
    case K_LEVEL: start_story(place, a); break;
    case K_DUEL: wins[0] = wins[1] = 0; if (mode == MENU && has_game) keep_game(); start_duel(); break;
    case K_BUILD: edit_mode(); break;
    case K_TOOL: tool = a; draw(); break;
    case K_COLOR: color = a; draw(); break;
    case K_LOOK: push_undo(); ed.l.look = (Uint8)a; changed(); draw(); break;
    case K_NEW: if (!let_go()) break;
        new_table(); edit_mode(); break;
    case K_WORK: {
        static Level l;
        if (!let_go()) break;
        if (work_data(works[a].name, &l, sizeof l, MARK) && good_level(&l) && l.w == EW && l.h == EH) {
            new_table();
            ed.l = l; snprintf(ed.name, sizeof ed.name, "%s", works[a].name);
            edit_mode();
        }
        break; }
    }
    return 1;
}
/* copy and paste: a whole maze, its picture for the other programs */
#define COPIED "EEELABc1"
static void copy_maze(void)
{
    SDL_Surface *s = maze_picture();
    int ok = appunti_metti(s, &ed.l, sizeof ed.l, COPIED);
    SDL_FreeSurface(s);
    tell(ok ? "Copiato! Puoi incollarlo anche in Disegno" : FULL, 3);
}
static void paste_maze(void)
{
    static Level l;
    if (!appunti_miei(&l, sizeof l, COPIED) || !good_level(&l) || l.w != EW || l.h != EH) { tell(appunti_c_e(NULL) ? "Qui si incollano solo i labirinti" : "Prima copia un labirinto con Ctrl + C", 3); return; }
    push_undo(); ed.l = l; changed(); draw();
}
static int something(int x, int y) { Level k = ed.l; rub(x, y); int is = memcmp(&k, &ed.l, sizeof k) != 0; ed.l = k; return is; }
static void take_away(int x, int y) { if (!something(x, y)) return; push_undo(); rub(x, y); changed(); draw(); }
static void menu(int x, int y)
{
    msg_until = 0; draw();
    const Voce v[] = {{IC_COPIA, "Copia il labirinto", "Ctrl C", !nothing()}, {IC_INCOLLA, "Incolla", "Ctrl V", appunti_c_e(COPIED)}, {IC_TOGLI, "Togli", "Canc", something(x, y)}};
    switch (menu_destro(x, y, v, 3)) { case 0: copy_maze(); break; case 1: paste_maze(); break; case 2: take_away(x, y); break; }
}
static void move_focus(int d)                   /* the arrows go to the nearest thing in that direction */
{
    int bestk = -1;
    double bests = 1e9;
    if (hover < 0 || hover >= nitems) { hover = nitems > 1 && mode != END ? 1 : 0; if (mode == END) hover = nitems - 1; draw(); return; }
    SDL_Rect a = items[hover].r;
    for (int i = 0; i < nitems; i++) {
        SDL_Rect b = items[i].r;
        double x = b.x + b.w / 2. - a.x - a.w / 2., y = b.y + b.h / 2. - a.y - a.h / 2., along = x * DX[d] + y * DY[d], side = fabs(x * DY[d]) + fabs(y * DX[d]);
        if (i != hover && along > 8 && along + side * 2.2 < bests) { bests = along + side * 2.2; bestk = i; }
    }
    if (bestk >= 0) { hover = bestk; draw(); }
}
static int key(SDL_KeyboardEvent *k)
{
    SDL_Keycode s = k->keysym.sym;
    SDL_Scancode c = k->keysym.scancode;
    if (kit_key(k)) return 1;
    int arrow = s == SDLK_RIGHT ? 0 : s == SDLK_DOWN ? 1 : s == SDLK_LEFT ? 2 : s == SDLK_UP ? 3 : -1;
    int letter = c == SDL_SCANCODE_D ? 0 : c == SDL_SCANCODE_S ? 1 : c == SDL_SCANCODE_A ? 2 : c == SDL_SCANCODE_W ? 3 : -1;
    if (mode == PLAY && !(k->keysym.mod & KMOD_CTRL) && (arrow >= 0 || letter >= 0)) {
        if (k->repeat) return 1;
        Player *p = &pl[npl == 2 && arrow >= 0];
        int d = arrow >= 0 ? arrow : letter;
        p->tap = d; p->tap_until = now + .35; p->stamp[d] = ++stamps; p->npath = 0;
        return 1;
    }
    if (k->repeat) return 1;
    if (s == SDLK_ESCAPE) return press_btn(mode == MENU ? B_ESCI : B_INDIETRO);
    if (mode == PLAY || mode == LAUNCH) return 1;
    if (mode == EDIT) {
        if (drag) return 1;
        if (k->keysym.mod & KMOD_CTRL) {
            if (s == SDLK_c) { if (!nothing()) copy_maze(); }
            else if (s == SDLK_v) paste_maze();
            else return s == SDLK_y || (s == SDLK_z && k->keysym.mod & KMOD_SHIFT) ? press_btn(B_RIFAI) : s == SDLK_z ? press_btn(B_ANNULLA) : s == SDLK_s ? press_btn(B_SALVA) : s == SDLK_o ? press_btn(B_APRI) : s == SDLK_n ? press_btn(B_SVUOTA) : 1;
        } else if (s == SDLK_DELETE || s == SDLK_BACKSPACE) take_away(cur_x, cur_y);
        else if (s >= SDLK_1 && s < SDLK_1 + NTOOL && s <= SDLK_9) { tool = s - SDLK_1; draw(); }
        return 1;
    }
    if (arrow >= 0) move_focus(arrow);
    else if (s == SDLK_RETURN || s == SDLK_KP_ENTER || s == SDLK_SPACE) {
        if (hover >= 0) return press(hover);
        if (mode == END) return press(nitems - 1);
    }
    return 1;
}

/* ---------------------------------------------------------------- the "?" */
static int my_cards(int x, int y)                       /* the pointer cards */
{
    static const char *const SAY[NTOOL] = {[T_WALL] = "Trascina per farlo lungo", [T_ERASE] = "Toglie quello che tocchi", [T_START] = "Da qui si parte", [T_ROCKET] = "È l’arrivo", [T_STAR] = "Mettine fino a tre", [T_KEY] = "Apre la porta del suo colore", [T_DOOR] = "Si apre con la chiave uguale", [T_PORTAL] = "Entri in uno, esci dall’altro", [T_ROBOT] = "Va avanti e indietro. Riclicca: su e giù"};
    static char k_[4];
    int i = at(x, y);
    if (i < 0) return 0;
    SDL_Rect r = items[i].r;
    int a = items[i].arg;
    if (items[i].kind == K_TOOL) { snprintf(k_, sizeof k_, "%d", (a + 1) % 100); aiuto_card(r, NULL, TOOL[a], SAY[a], k_); return 1; }
    if (items[i].kind != K_BTN) return 0;
    switch (a) {
    case B_ESCI: return card_barra(r, "Esci", NULL);
    case B_INDIETRO: return card_barra(r, "Indietro", NULL);
    case B_ANNULLA: return card_barra(r, "Annulla", NULL);
    case B_RIFAI: return card_barra(r, "Rifai", NULL);
    case B_SVUOTA: return card_barra(r, "Nuovo", "Un foglio vuoto");
    case B_APRI: return card_barra(r, "Apri", "Riprende un labirinto salvato");
    case B_SALVA: return card_barra(r, "Salva", NULL);
    case B_PROVA: aiuto_card(r, NULL, "Prova", "Gioca con il tuo labirinto", NULL); return 1;
    case B_RIEMPI: aiuto_card(r, NULL, "Riempi", "Disegna muri a caso dappertutto", NULL); return 1;
    case B_AIUTO: aiuto_card(r, NULL, "Aiuto", "Mostra un pezzo di strada", NULL); return 1;
    }
    return 0;
}
static void help_tips(void)
{
    if (mode == MENU) {
        aiuto_example("esempio_labirinto1 esempio_labirinto2 esempio_labirinto3", "Porta l’astronauta al razzo e raccogli le stelle.");
        aiuto_item(K_PLACE, -1, "Quattro mondi, dal più facile al più difficile:\nLuna|le stelle\nMarte|chiavi e porte\nGrotta|al buio\nStazione|robot e portali");
        aiuto_item(K_BUILD, -1, "Disegna i tuoi labirinti, provali e salvali.");
        aiuto_item(K_DUEL, -1, "In due sulla stessa tastiera: vince chi arriva prima al razzo.");
        aiuto_item(K_BTN, B_CONTINUA, "Riprende il labirinto lasciato a metà.");
        aiuto_key("Frecce", "muovono l’astronauta");
        aiuto_key("W A S D", "anche queste");
        aiuto_key("Clic", "ci va da solo, se è vicino");
        aiuto_key("Trascina", "l’astronauta segue il mouse");
        aiuto_key("Esc", "chiude Labirinto");
    } else if (mode == LEVELS) {
        aiuto_item(K_LEVEL, -1, "Dieci labirinti, sempre più grandi. Sotto c’è quante stelle hai trovato.");
        aiuto_item(K_BTN, B_CASO, "Un labirinto nuovo ogni volta, inventato dal computer.");
        aiuto_key("Clic", "apre un labirinto");
        aiuto_key("Frecce e Invio", "scegli senza mouse");
    } else if ((mode == PLAY || mode == LAUNCH) && g.from == DUEL) {
        aiuto_first("sfida");
        aiuto_say("Due astronauti, una tastiera:\nArancio|usa i tasti W A S D\nAzzurro|usa le frecce\nVince|chi arriva primo al razzo\nSfida|finisce a 3 punti");
        aiuto_key("W A S D", "muovono Arancio");
        aiuto_key("Frecce", "muovono Azzurro");
        aiuto_key("Esc", "ferma la sfida");
    } else if (mode == PLAY || mode == LAUNCH) {
        aiuto_first(g.place == 1 ? "marte" : g.place == 2 ? "grotta" : g.place == 3 ? "stazione" : "luna");
        aiuto_say("Come ti muovi:\nFrecce|tienile premute e l’astronauta cammina\nClic|ci va da solo, se la strada è libera e corta\nTrascina|ti segue mentre muovi il mouse");
        aiuto_say("Si può passare dove non c’è il muro. I muri non si saltano e non si rompono.");
        if (g.place == 1) aiuto_say("Una porta si apre con la chiave dello stesso colore: prima passa a prenderla.");
        if (g.place == 2) aiuto_say("È buio: vedi solo vicino a te. Le lampade fanno più luce.");
        if (g.place == 3) aiuto_say("Ancora due cose:\nRobot|se ti toccano torni alla partenza\nPortali|entri in uno ed esci dall’altro uguale");
        aiuto_area(550, 12, 108, 42, "Raccogli le tre stelle prima di salire sul razzo: con il razzo il labirinto finisce.");
        aiuto_item(K_BTN, B_AIUTO, "Aiuto ti fa vedere un pezzo di strada.");
        aiuto_key("Frecce", "muovono l’astronauta");
        aiuto_key("W A S D", "anche queste");
        aiuto_key("Clic", "va fin lì, se è vicino");
        aiuto_key("Trascina", "l’astronauta segue il mouse");
        aiuto_key("Esc", "torna indietro. La partita resta");
    } else if (mode == EDIT) {
        aiuto_first("costruisci");
        aiuto_say("Costruisci il tuo labirinto. Devono esserci un inizio, un razzo e una strada per arrivarci.");
        aiuto_item(K_TOOL, -1, "Scegli che cosa mettere:\nMuro|trascina sul foglio per farlo lungo\nGomma|toglie quello che tocchi\nLe altre cose|clicca dove le vuoi");
        aiuto_item(K_COLOR, -1, "Il colore di chiavi, porte e portali.");
        aiuto_item(K_LOOK, -1, "Scegli dove siamo.");
        aiuto_item(K_BTN, B_RIEMPI, "Riempi disegna un labirinto intero, da cambiare come vuoi.");
        aiuto_item(K_BTN, B_PROVA, "Prova se si riesce ad arrivare al razzo.");
        aiuto_item(K_BTN, B_SALVA, "Ricordati di salvare! Il labirinto lo ritrovi con Apri e in I miei lavori.");
        aiuto_key("Clic", "mette un pezzo");
        aiuto_key("Trascina", "fa un muro lungo");
        aiuto_key("Tasto destro", "apre il menu: copia, incolla, togli");
        aiuto_key("Rotella", "cambia lo strumento");
        aiuto_key("1 - 9", "scelgono lo strumento");
        aiuto_key("Canc", "toglie quello che c’è sotto il mouse");
        aiuto_key("Ctrl + C", "copia il labirinto");
        aiuto_key("Ctrl + V", "incolla un labirinto");
        aiuto_key("Ctrl + Z", "annulla");
        aiuto_key("Ctrl + Y", "rifà");
        aiuto_key("Ctrl + S", "salva");
        aiuto_key("Ctrl + N", "labirinto nuovo");
        aiuto_key("Ctrl + O", "apre un labirinto");
    } else if (mode == OPEN) aiuto_say("Questi sono i tuoi labirinti. Clicca per aprirne uno.");
    else aiuto_say("Le stelle nascoste sono spesso nei vicoli ciechi. Puoi riprovare quando vuoi.");
}

int main(void)
{
    char s[60];
    kit_start("Labirinto");
    aiuto_tell = help_tips; aiuto_cards = my_cards;
    srand((unsigned)time(NULL) ^ (unsigned)getpid() << 8);
    trace = getenv("EEE_TRACE") != NULL; times = getenv("EEE_TIMES") != NULL;
    f40 = font("Rubik-Bold", 40); f24 = font("Rubik-Bold", 24);
    for (int i = 0; i < NBTN; i++) { btn[i][0] = pic(BTN[i]); snprintf(s, sizeof s, "%s_f", BTN[i]); btn[i][1] = pic(s); }
#define P(...) (snprintf(s, sizeof s, "labirinto_" __VA_ARGS__), pic(s))
    static const char *DIR[4] = {"lato", "giu", "lato", "su"};
    for (int i = 0; i < 16; i++) {
        SDL_Surface *p = P("astro%d_%s%d", i / 8, DIR[i / 2 % 4], i % 2);
        big[S_ASTRO + i] = i / 2 % 4 == 2 ? mirror(p) : p;
    }
    big[S_ROCKET] = P("razzo"); big[S_FIRE] = P("fuoco"); big[S_STAR] = P("stella"); big[S_LAMP] = P("lampada");
    for (int i = 0; i < 3; i++) { big[S_KEY + i] = P("chiave%d", i); big[S_SIGN + i] = P("segno%d", i); keypic[i] = smaller(big[S_KEY + i], 30, 30); colpic[i] = smaller(big[S_SIGN + i], 28, 28); }
    for (int i = 0; i < 2; i++) { big[S_PORTAL + i] = P("portale%d", i); big[S_ROBOT + i] = P("robot%d", i); portpic[i] = smaller(big[S_PORTAL + i], 28, 28); headpic[i] = smaller(big[S_ASTRO + i * 8 + 2], 44, 44); }
    SDL_Surface *no = P("stella_no");
    static const int SS[3] = {30, 76, 20};
    for (int i = 0; i < 3; i++) { starpic[i][0] = smaller(no, SS[i], SS[i]); starpic[i][1] = smaller(big[S_STAR], SS[i], SS[i]); }
    for (int i = 0; i < 4; i++) {
        SDL_Surface *f = P("fondo%d", i);
        fondo[i] = SDL_ConvertSurface(f, scr->format, 0); SDL_FreeSurface(f);
        placepic[i] = smaller(P("mondo%d", i), 80, 80); lookpic[i] = smaller(placepic[i], 40, 40);
    }
    for (int i = 0; i < NTOOL; i++) toolpic[i] = smaller(P("%s", TPIC[i]), 28, 28);
    static const char *ST[3] = {"", "_h", "_on"};
    for (int i = 0; i < 2; i++) { carta[i] = P("carta%s", ST[i]); largo[i] = P("largo%s", ST[i]); tile[i] = P("livello%s", ST[i]); }
    for (int i = 0; i < 3; i++) toolbox[i] = P("attrezzo%s", ST[i]);
    tile[2] = P("livello_no"); lock = smaller(P("lucchetto"), 60, 60); panel = P("pannello");
    pic_build = smaller(P("costruisci"), 72, 72); pic_two = smaller(P("indue"), 78, 78);
    bg_plain = pic("bg_plain"); card = pic("card"); card_f = pic("card_f");
    bg = SDL_ConvertSurface(fondo[0], scr->format, 0); lit = SDL_ConvertSurface(fondo[0], scr->format, 0); tmp = SDL_ConvertSurface(fondo[0], scr->format, 0);
    if (!bg || !lit || !tmp) { fprintf(stderr, "no memory\n"); return 1; }
    for (int i = 0; i < 4; i++) SDL_SetSurfaceBlendMode(fondo[i], SDL_BLENDMODE_NONE);
    SDL_SetSurfaceBlendMode(bg, SDL_BLENDMODE_NONE); SDL_SetSurfaceBlendMode(lit, SDL_BLENDMODE_NONE);
    load_progress();
    has_game = read_file("-partita", &g, sizeof g) && g.size == sizeof g && good_level(&g.l) && (g.from == STORY || g.from == SURPRISE) && g.place >= 0 && g.place < 4 && g.n >= 0 && g.n < NLEV && g.x >= 0 && g.x < g.l.w && g.y >= 0 && g.y < g.l.h && g.stars >= 0 && g.stars <= 3 && g.lamps >= 0 && g.lamps < 9 && g.tenths >= 0;
    if (!has_game) memset(&g, 0, sizeof g);
    if (!read_file("-disegno", &ed, sizeof ed) || ed.size != sizeof ed || !good_level(&ed.l) || ed.l.w != EW || ed.l.h != EH || !memchr(ed.name, 0, sizeof ed.name)) new_table();
    printf("labirinto ready after %u ms\n", SDL_GetTicks()); fflush(stdout);
    draw();
    Uint32 last = SDL_GetTicks();
    for (;;) {
        SDL_Event ev;
        int moving = mode == PLAY || mode == LAUNCH, again = 0, wait = moving ? SDL_max(1, 33 - (int)(SDL_GetTicks() - last)) : 200;
        if (SDL_WaitEventTimeout(&ev, wait)) do switch (ev.type) {
            case SDL_QUIT: leave(); return 0;
            case SDL_WINDOWEVENT: again = 1; break;
            case SDL_KEYDOWN: if (!key(&ev.key)) return 0; break;
            case SDL_MOUSEMOTION: {
                int h = at(ev.motion.x, ev.motion.y);
                if (h != hover) { hover = h; if (mode == PLAY || mode == LAUNCH) header(); else again = 1; }
                if (mode == PLAY && npl == 1 && ev.motion.state & SDL_BUTTON_LMASK && ev.motion.y > TOP) go_to(ev.motion.x, ev.motion.y, 0);
                if (mode == EDIT) { table_move(ev.motion.x, ev.motion.y); if (!again) frame(); }
                break; }
            case SDL_MOUSEWHEEL: {
                int d = ev.wheel.y > 0 ? -1 : 1;
                static Uint32 lastw;
                if (!ev.wheel.y || SDL_GetTicks() - lastw < 120) break;
                lastw = SDL_GetTicks();
                if (mode == EDIT && !drag) { tool = (tool + d + NTOOL) % NTOOL; again = 1; }
                else if (mode == OPEN) for (int i = 0; i < nitems; i++) if (items[i].kind == K_BTN && items[i].arg == (d > 0 ? B_DOPO : B_PRIMA)) { press(i); break; }
                break; }
            case SDL_MOUSEBUTTONDOWN: {
                if (ev.button.button == SDL_BUTTON_RIGHT && mode == EDIT && !drag && at(ev.button.x, ev.button.y) < 0 && ev.button.x > EX - 12 && ev.button.x < EX + EW * EC + 12) { cur_x = ev.button.x; cur_y = ev.button.y; menu(cur_x, cur_y); break; }
                if (ev.button.button != SDL_BUTTON_LEFT) break;
                int h = at(ev.button.x, ev.button.y);
                cur_x = ev.button.x; cur_y = ev.button.y;
                if (h >= 0) { if (!press(h)) return 0; h = at(ev.button.x, ev.button.y); if (h != hover) { hover = h; again = 1; } }
                else if (mode == PLAY && npl == 1) go_to(cur_x, cur_y, 1);
                else if (mode == EDIT) table_down(cur_x, cur_y);
                break; }
            case SDL_MOUSEBUTTONUP: if (ev.button.button == SDL_BUTTON_LEFT && mode == EDIT) { cur_x = ev.button.x; cur_y = ev.button.y; table_up(); } break;
        } while (SDL_PollEvent(&ev));
        if (again) draw();
        Uint32 t = SDL_GetTicks();
        if (mode == PLAY || mode == LAUNCH) {
            if (!moving) last = t;
            if (t - last >= 30) {               /* about 30 pictures a second; on a slower computer the game waits for it */
                double dt = SDL_min(100, t - last) / 1000.0;
                last = t;
                step(dt);
                if (mode == PLAY || mode == LAUNCH) frame();
            }
        } else {
            now += (t - last) / 1000.0; last = t;
            if (msg_until && now >= msg_until) { msg_until = 0; draw(); }
        }
        static Uint32 kept_at;                  /* if the battery dies, only some seconds are lost */
        if (mode != PLAY) kept_at = SDL_GetTicks();
        else if (has_game && g.from != OWN && g.from != DUEL && SDL_GetTicks() - kept_at > 10000) { keep_game(); kept_at = SDL_GetTicks(); }
    }
}
