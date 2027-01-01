/* Scacchi: chess against one of four robots, or two people at the same computer.
   The robot thinks in a second thread with the lowest priority, so the window always answers. */
#include "kit.h"
#include "suoni.h"
#include "premi.h"
#include "comune.h"
#include "scacchi_problemi.h"
#include "scacchi_aperture.h"
#include <stdint.h>

/* ================================================================ the rules
   The board has 16 squares a row; only the first 8 are real, so "square & 0x88" finds the edge at once.
   White moves up. Pieces: 1 pawn, 2 knight, 3 bishop, 4 rook, 5 queen, 6 king; black ones have 8 added. */
enum { P = 1, N, B, R, Q, KING };
#define MAXMOVES 256
#define MAXG 1200                               /* half moves in a game */
#define FROM(m) ((m) & 127)
#define TO(m) (((m) >> 7) & 127)
#define PROMO(m) ((m) >> 14)
#define MOVE(f, t, p) ((f) | (t) << 7 | (p) << 14)
#define EDGE(s) ((s) & 0x88)
#define MATE 30000
#define SURE 29000                              /* above this the score is a forced mate */

typedef struct { uint64_t key; int8_t b[128]; int8_t side, ep, castle, king[2]; short half; } Pos;

static const int KNIGHT[8] = {33, 31, 18, 14, -33, -31, -18, -14}, AROUND[8] = {1, -1, 16, -16, 17, 15, -17, -15};
static const int WORTH[7] = {0, 100, 320, 330, 500, 950, 20000};
static uint64_t zob[16][128], zcastle[16], zep[128], zside;
static int8_t rights[128];
static short pst[2][16][128];                   /* what a piece is worth on a square, early and late in the game */

static uint64_t next64(uint64_t *s) { uint64_t z = (*s += 0x9e3779b97f4a7c15ULL); z = (z ^ z >> 30) * 0xbf58476d1ce4e5b9ULL; z = (z ^ z >> 27) * 0x94d049bb133111ebULL; return z ^ z >> 31; }

static void chess_start(void)
{
    static const int MG[7] = {0, 90, 320, 330, 490, 950, 0}, EG[7] = {0, 110, 300, 320, 530, 960, 0};
    static const int PAWN_MG[8] = {0, 0, 2, 8, 16, 28, 50, 0}, PAWN_EG[8] = {0, 0, 5, 14, 28, 50, 80, 0};
    static const int KING_FILE[8] = {18, 26, 14, -8, 0, -10, 28, 18};
    uint64_t seed = 701;
    for (int p = 0; p < 16; p++) for (int s = 0; s < 128; s++) zob[p][s] = next64(&seed);
    for (int i = 0; i < 16; i++) zcastle[i] = next64(&seed);
    for (int i = 0; i < 128; i++) zep[i] = next64(&seed);
    zside = next64(&seed);
    memset(rights, 15, sizeof rights);
    rights[0x00] = 13; rights[0x07] = 14; rights[0x04] = 12; rights[0x70] = 7; rights[0x77] = 11; rights[0x74] = 3;
    for (int s = 0; s < 128; s++) for (int c = 0; c < 2 && !EDGE(s); c++) {
        int f = s & 7, r = c ? 7 - (s >> 4) : s >> 4, cf = SDL_min(f, 7 - f), mid = cf + SDL_min(r, 7 - r);
        for (int p = P; p <= KING; p++) {
            int m = MG[p], e = EG[p];
            if (p == P) { m += PAWN_MG[r] + (cf == 3 ? (r == 3 ? 22 : r == 1 ? -14 : r == 2 ? 6 : 0) : cf == 0 ? -6 : 0); e += PAWN_EG[r]; }
            if (p == N) { m += 9 * mid - 28 - (r == 0 ? 8 : 0); e += 7 * mid - 22; }
            if (p == B) { m += 5 * mid - 12 - (r == 0 ? 10 : 0); e += 4 * mid - 10; }
            if (p == R) { m += 3 * cf + (r == 6 ? 16 : 0) - 4; e += r == 6 ? 12 : 0; }
            if (p == Q) { m += 2 * mid - 6; e += 6 * mid - 18; }
            if (p == KING) { m = r == 0 ? KING_FILE[f] : -18 * r - 4 * cf; e = 11 * mid - 32; }
            pst[0][p | c << 3][s] = m; pst[1][p | c << 3][s] = e;
        }
    }
}

static int attacked(const Pos *p, int s, int by)
{
    int c = by << 3, d = by ? 16 : -16;         /* where a pawn of that side would stand */
    if (!EDGE(s + d - 1) && p->b[s + d - 1] == (P | c)) return 1;
    if (!EDGE(s + d + 1) && p->b[s + d + 1] == (P | c)) return 1;
    for (int i = 0; i < 8; i++) { int t = s + KNIGHT[i]; if (!EDGE(t) && p->b[t] == (N | c)) return 1; }
    for (int i = 0; i < 8; i++) {
        int t = s + AROUND[i];
        if (EDGE(t)) continue;
        if (p->b[t] == (KING | c)) return 1;
        while (!EDGE(t) && !p->b[t]) t += AROUND[i];
        if (!EDGE(t) && (p->b[t] == (Q | c) || p->b[t] == ((i < 4 ? R : B) | c))) return 1;
    }
    return 0;
}
static int in_check(const Pos *p) { return attacked(p, p->king[p->side], !p->side); }

/* all moves of the side to play; some may leave the king in check, make() finds those */
static int moves(const Pos *p, int *m, int loud)       /* loud = only captures and new queens */
{
    int n = 0, me = p->side, up = me ? -16 : 16, last = me ? 0 : 7, second = me ? 6 : 1;
    for (int s = 0; s < 120; s = (s & 7) == 7 ? s + 9 : s + 1) {
        int q = p->b[s];
        if (!q || q >> 3 != me) continue;
        switch (q & 7) {
        case P: {
            int t = s + up;
            for (int side = -1; side <= 1; side++) {
                int to = t + side, can;
                if (EDGE(to)) continue;
                if (side) can = (p->b[to] && p->b[to] >> 3 != me) || (to == p->ep); else can = !p->b[to];
                if (!can) continue;
                if (to >> 4 == last) { m[n++] = MOVE(s, to, Q); if (!loud) for (int x = R; x >= N; x--) m[n++] = MOVE(s, to, x); }
                else if (side || !loud) m[n++] = MOVE(s, to, 0);
            }
            if (!loud && s >> 4 == second && !p->b[t] && !p->b[t + up]) m[n++] = MOVE(s, t + up, 0);
            break;
        }
        case N: case KING:
            for (int i = 0; i < 8; i++) {
                int t = s + ((q & 7) == N ? KNIGHT : AROUND)[i];
                if (!EDGE(t) && (p->b[t] ? p->b[t] >> 3 != me : !loud)) m[n++] = MOVE(s, t, 0);
            }
            if ((q & 7) == KING && !loud) {
                int home = me ? 0x74 : 4, k = p->castle >> (me * 2);
                if ((k & 1) && !p->b[home + 1] && !p->b[home + 2] && !attacked(p, home, !me) && !attacked(p, home + 1, !me)) m[n++] = MOVE(home, home + 2, 0);
                if ((k & 2) && !p->b[home - 1] && !p->b[home - 2] && !p->b[home - 3] && !attacked(p, home, !me) && !attacked(p, home - 1, !me)) m[n++] = MOVE(home, home - 2, 0);
            }
            break;
        default:
            for (int i = (q & 7) == B ? 4 : 0; i < ((q & 7) == R ? 4 : 8); i++)
                for (int t = s + AROUND[i]; !EDGE(t); t += AROUND[i]) {
                    if (!p->b[t]) { if (!loud) m[n++] = MOVE(s, t, 0); continue; }
                    if (p->b[t] >> 3 != me) m[n++] = MOVE(s, t, 0);
                    break;
                }
        }
    }
    return n;
}

static void lift(Pos *p, int s) { p->key ^= zob[p->b[s]][s]; p->b[s] = 0; }
static void drop(Pos *p, int s, int q) { p->b[s] = q; p->key ^= zob[q][s]; }
/* plays a move; 0 = not allowed, the king would be in check (p is then ruined: always work on a copy) */
static int make(Pos *p, int m)
{
    int f = FROM(m), t = TO(m), q = p->b[f], me = p->side, kind = q & 7, up = me ? -16 : 16;
    p->half++;
    if (p->b[t]) { lift(p, t); p->half = 0; }
    lift(p, f);
    drop(p, t, PROMO(m) ? PROMO(m) | me << 3 : q);
    if (p->ep >= 0) p->key ^= zep[p->ep];
    if (kind == P) {
        p->half = 0;
        if (t == p->ep) lift(p, t - up);
    }
    p->ep = -1;
    if (kind == P && t - f == 2 * up) {         /* only when a pawn stands ready to take it */
        int foe = P | !me << 3;
        if ((!EDGE(t - 1) && p->b[t - 1] == foe) || (!EDGE(t + 1) && p->b[t + 1] == foe)) { p->ep = f + up; p->key ^= zep[p->ep]; }
    }
    if (kind == KING) {
        p->king[me] = t;
        if (t - f == 2) { lift(p, f + 3); drop(p, f + 1, R | me << 3); }
        if (t - f == -2) { lift(p, f - 4); drop(p, f - 1, R | me << 3); }
    }
    p->key ^= zcastle[p->castle] ^ zside;
    p->castle &= rights[f] & rights[t];
    p->key ^= zcastle[p->castle];
    p->side = !me;
    return !attacked(p, p->king[me], !me);
}
static int legal(const Pos *p, int *out)
{
    int m[MAXMOVES], n = moves(p, m, 0), k = 0;
    for (int i = 0; i < n; i++) { Pos q = *p; if (make(&q, m[i])) out[k++] = m[i]; }
    return k;
}
/* taking in passing may still be forbidden because of the king: then the position counts as the one without it */
static void settle(Pos *p)
{
    int m[MAXMOVES], n;
    if (p->ep < 0) return;
    n = legal(p, m);
    for (int i = 0; i < n; i++) if (TO(m[i]) == p->ep && (p->b[FROM(m[i])] & 7) == P) return;
    p->key ^= zep[p->ep]; p->ep = -1;
}
static void set_key(Pos *p)
{
    p->key = zcastle[p->castle] ^ (p->ep >= 0 ? zep[p->ep] : 0) ^ (p->side ? zside : 0);
    for (int s = 0; s < 128; s++) if (!EDGE(s) && p->b[s]) p->key ^= zob[p->b[s]][s];
}
static void first_position(Pos *p)
{
    static const int8_t ROW[8] = {R, N, B, Q, KING, B, N, R};
    memset(p, 0, sizeof *p);
    for (int f = 0; f < 8; f++) { p->b[f] = ROW[f]; p->b[16 + f] = P; p->b[0x60 + f] = P | 8; p->b[0x70 + f] = ROW[f] | 8; }
    p->castle = 15; p->ep = -1; p->king[0] = 4; p->king[1] = 0x74;
    set_key(p);
}
/* nobody could ever give mate: bare kings, one knight or bishop, or only bishops on squares of one colour */
static int too_few(const Pos *p)
{
    int knights = 0, bishops[2] = {0, 0};
    for (int s = 0; s < 128; s++) {
        int q = EDGE(s) ? 0 : p->b[s] & 7;
        if (q == P || q == R || q == Q) return 0;
        if (q == N) knights++;
        if (q == B) bishops[((s >> 4) + s) & 1]++;
    }
    return knights + bishops[0] + bishops[1] <= 1 || (!knights && (!bishops[0] || !bishops[1]));
}

/* ================================================================ how the robot thinks */
#define MAXPLY 40
#define TTSIZE (1 << 16)
typedef struct { uint64_t key; int move; short score; int8_t depth, kind; } Seen;
typedef struct { int kind, level, id, opening; Pos pos; int nkeys; uint64_t keys[128]; Uint32 not_before; } Job;       /* kind: 0 a move, 1 a hint */

static Seen *seen;
static int killer[MAXPLY + 2][2], history[16][128];
static uint64_t line[128 + MAXPLY + 4];         /* positions already met: in the game, then in this line of thought */
static int nline;
static SDL_atomic_t halt;                       /* the window asks the robot to stop */
static int out_of_time;
static Uint32 time_up;
static unsigned nodes;

static int judge(const Pos *p)                  /* for the side to play, in hundredths of a pawn */
{
    int mg = 0, eg = 0, phase = 0, bishops[2] = {0, 0}, wood[2] = {0, 0};
    int8_t low[2][10], high[2][10], many[2][10];        /* pawns on each file, seen from their own side */
    memset(low, 9, sizeof low); memset(high, 0, sizeof high); memset(many, 0, sizeof many);
    int list[32], n = 0;
    for (int s = 0; s < 120; s = (s & 7) == 7 ? s + 9 : s + 1) {
        int q = p->b[s];
        if (!q) continue;
        int c = q >> 3, k = q & 7, sign = c ? -1 : 1;
        mg += sign * pst[0][q][s]; eg += sign * pst[1][q][s];
        if (n < 32) list[n++] = s;
        if (k == P) {
            int f = (s & 7) + 1, r = c ? 7 - (s >> 4) : s >> 4;
            many[c][f]++; low[c][f] = SDL_min(low[c][f], r); high[c][f] = SDL_max(high[c][f], r);
        } else if (k != KING) { phase += k == Q ? 4 : k == R ? 2 : 1; wood[c] += WORTH[k]; bishops[c] += k == B; }
    }
    for (int i = 0; i < n; i++) {
        static const int PASSED[8] = {0, 5, 8, 18, 38, 68, 110, 0};
        int s = list[i], q = p->b[s], c = q >> 3, f = (s & 7) + 1, r = c ? 7 - (s >> 4) : s >> 4, sign = c ? -1 : 1;
        if ((q & 7) == P) {
            int o = !c, ahead = 7 - r, free_way = 1, bonus = 0;      /* an enemy pawn at its rank x stands at 7 - x for us */
            for (int g = f - 1; g <= f + 1; g++) if (many[o][g] && low[o][g] < ahead) free_way = 0;
            if (many[c][f] > 1) bonus -= 10;
            if (!many[c][f - 1] && !many[c][f + 1]) bonus -= 12;
            mg += sign * (bonus + (free_way ? PASSED[r] / 2 : 0)); eg += sign * (bonus + (free_way ? PASSED[r] : 0));
        } else if ((q & 7) == R && !many[c][f]) { mg += sign * (many[!c][f] ? 9 : 18); }
        else if ((q & 7) == KING && r < 2) {
            int guard = 0;
            for (int g = SDL_max(1, f - 1); g <= SDL_min(8, f + 1); g++) guard += many[c][g] && low[c][g] <= 2 ? 9 : many[c][g] ? 2 : -9;
            if (wood[!c] > 1200) mg += sign * guard;
        }
    }
    for (int c = 0; c < 2; c++) if (bishops[c] > 1) { mg += c ? -28 : 28; eg += c ? -40 : 40; }
    phase = SDL_min(24, phase);
    int v = (mg * phase + eg * (24 - phase)) / 24;
    if (phase < 12 && abs(eg) > 350) {          /* winning: push the lonely king to the edge and come closer */
        int w = eg < 0, k = p->king[!w], o = p->king[w], kf = k & 7, kr = k >> 4;
        if (!wood[!w]) {
            int edge = SDL_max(3 - kf, kf - 4) + SDL_max(3 - kr, kr - 4), far = abs(kf - (o & 7)) + abs(kr - (o >> 4));
            v += (w ? -1 : 1) * (12 * edge + 5 * (14 - far));
        }
    }
    return p->side ? -v : v;
}

static int time_check(void)
{
    if ((++nodes & 511) == 0 && (SDL_AtomicGet(&halt) || (time_up && SDL_TICKS_PASSED(SDL_GetTicks(), time_up)))) out_of_time = 1;
    return out_of_time;
}
static int take_value(const Pos *p, int m) { int q = p->b[TO(m)] & 7; return (q ? WORTH[q] * 10 - WORTH[p->b[FROM(m)] & 7] / 10 : 0) + (PROMO(m) ? WORTH[PROMO(m)] * 10 : 0); }
static void best_first(int *m, int *v, int i, int n)
{
    int b = i;
    for (int k = i + 1; k < n; k++) if (v[k] > v[b]) b = k;
    int t = m[i]; m[i] = m[b]; m[b] = t;
    t = v[i]; v[i] = v[b]; v[b] = t;
}
/* only captures, until nothing is left hanging */
static int calm(const Pos *p, int a, int b, int ply)
{
    int m[MAXMOVES], v[MAXMOVES], best = judge(p);
    if (time_check() || best >= b || ply >= MAXPLY) return best;
    int stand = best, n = moves(p, m, 1);
    a = SDL_max(a, best);
    for (int i = 0; i < n; i++) v[i] = take_value(p, m[i]);
    for (int i = 0; i < n; i++) {
        best_first(m, v, i, n);
        if (stand + WORTH[p->b[TO(m[i])] & 7] + (PROMO(m[i]) ? 900 : 0) + 200 < a && TO(m[i]) != p->ep) continue;
        Pos q = *p;
        if (!make(&q, m[i])) continue;
        int s = -calm(&q, -b, -a, ply + 1);
        if (out_of_time) return best;
        if (s > best) best = s;
        if (s > a) a = s;
        if (a >= b) break;
    }
    return best;
}
static int look(const Pos *p, int depth, int a, int b, int ply, int may_pass)
{
    int m[MAXMOVES], v[MAXMOVES], a0 = a, best = -MATE, best_move = 0, played = 0, chk = in_check(p), hint = 0;
    if (p->half >= 100) { int l[MAXMOVES]; return chk && !legal(p, l) ? ply - MATE : 0; }
    for (int i = nline - 4, back = 4; i >= 0 && back <= p->half; i -= 2, back += 2) if (line[i] == p->key) return 0;
    if (chk) depth++;
    if (depth <= 0 || ply >= MAXPLY) return calm(p, a, b, ply);
    if (time_check()) return 0;
    if (too_few(p)) return 0;
    Seen *e = &seen[p->key & (TTSIZE - 1)];
    if (e->key == p->key) {
        int s = e->score;
        hint = e->move;
        if (s > SURE) s -= ply; else if (s < -SURE) s += ply;
        if (e->depth >= depth && (e->kind == 0 || (e->kind == 1 && s >= b) || (e->kind == 2 && s <= a))) return s;
    }
    if (may_pass && !chk && depth >= 3 && b < SURE && judge(p) >= b) {      /* even doing nothing is good enough */
        int big = 0;
        for (int s = 0; s < 120 && !big; s = (s & 7) == 7 ? s + 9 : s + 1) if (p->b[s] && p->b[s] >> 3 == p->side && (p->b[s] & 7) > P && (p->b[s] & 7) < KING) big = 1;
        if (big) {
            Pos q = *p;
            if (q.ep >= 0) { q.key ^= zep[q.ep]; q.ep = -1; }
            q.side = !q.side; q.key ^= zside; q.half = 0;
            line[nline++] = q.key;
            int s = -look(&q, depth - 3, -b, -b + 1, ply + 1, 0);
            nline--;
            if (out_of_time) return 0;
            if (s >= b) return s > SURE ? b : s;
        }
    }
    int n = moves(p, m, 0);
    for (int i = 0; i < n; i++) {
        int t = take_value(p, m[i]);
        v[i] = m[i] == hint ? 1 << 30 : t ? 1000000 + t : m[i] == killer[ply][0] ? 900000 : m[i] == killer[ply][1] ? 890000 : history[p->b[FROM(m[i])]][TO(m[i])];
    }
    for (int i = 0; i < n; i++) {
        best_first(m, v, i, n);
        Pos q = *p;
        if (!make(&q, m[i])) continue;
        int quiet = !p->b[TO(m[i])] && !PROMO(m[i]), s;
        line[nline++] = q.key;
        if (!played) s = -look(&q, depth - 1, -b, -a, ply + 1, 1);
        else {
            int less = depth >= 3 && played >= 4 && quiet && !chk && v[i] < 890000;
            s = -look(&q, depth - 1 - less, -a - 1, -a, ply + 1, 1);
            if (s > a && (less || s < b)) s = -look(&q, depth - 1, -b, -a, ply + 1, 1);
        }
        nline--; played++;
        if (out_of_time) return 0;
        if (s > best) { best = s; best_move = m[i]; }
        if (s > a) a = s;
        if (a >= b) {
            if (quiet) {
                if (killer[ply][0] != m[i]) { killer[ply][1] = killer[ply][0]; killer[ply][0] = m[i]; }
                int *h = &history[p->b[FROM(m[i])]][TO(m[i])];
                *h = SDL_min(800000, *h + depth * depth);
            }
            break;
        }
    }
    if (!played) return chk ? ply - MATE : 0;
    int keep = best > SURE ? best + ply : best < -SURE ? best - ply : best;
    *e = (Seen){p->key, best_move, keep, SDL_min(100, depth), best >= b ? 1 : best <= a0 ? 2 : 0};
    return best;
}

typedef struct { int depth, ms, noise, slip; } Level;   /* noise: how badly it judges; slip: how often, in 100, it looks at its own move only */
static const Level LEVELS[5] = {{1, 1000, 90, 50}, {2, 1500, 60, 25}, {3, 2000, 14, 0}, {30, 2500, 0, 0}, {30, 1300, 0, 0}};      /* the last is for hints */

static unsigned dice;                           /* the robot's own random numbers: rand() belongs to the window */
static int roll(int n) { dice = dice * 1103515245u + 12345u; return (int)((dice >> 16) % (unsigned)n); }

static int think(const Job *j)
{
    static int m[MAXMOVES], s[MAXMOVES];
    Level l = LEVELS[j->level];
    int n = legal(&j->pos, m), best = 0;
    if (n < 2) return n ? m[0] : 0;
    if (j->kind == 0 && j->opening && j->level > 1) l = (Level){3, l.ms, 25, 0};     /* not always the same opening */
    out_of_time = 0; nodes = 0;
    time_up = SDL_GetTicks() + l.ms; if (!time_up) time_up = 1;
    memset(killer, 0, sizeof killer); memset(history, 0, sizeof history);
    memset(seen, 0, TTSIZE * sizeof *seen);
    memcpy(line, j->keys, j->nkeys * sizeof *line); nline = j->nkeys;
    for (int i = 0; i < n; i++) { int k = roll(n), t = m[i]; m[i] = m[k]; m[k] = t; }
    int careless = roll(100) < l.slip;
    if (l.noise) {                              /* gives a mark to every move, then judges a little wrong */
        for (int d = careless ? 1 : l.depth > 2 ? 2 : l.depth; d <= l.depth && !out_of_time; d++) {
            int at = -MATE * 2, pick = m[0];
            for (int i = 0; i < n; i++) {
                Pos q = j->pos;
                int r[MAXMOVES], v;
                make(&q, m[i]);
                line[nline++] = q.key;
                if (!legal(&q, r)) v = in_check(&q) ? MATE - 1 : 0;
                else v = careless ? -judge(&q) : -look(&q, d - 1, -MATE, MATE, 1, 0);
                nline--;
                if (out_of_time) break;
                if (abs(v) < SURE) v += roll(2 * l.noise + 1) - l.noise;
                if (v > at) { at = v; pick = m[i]; }
            }
            if (!out_of_time || !best) best = pick;
            if (careless) break;
        }
        return best;
    }
    best = m[0];
    memset(s, 0, sizeof s);
    for (int d = 1; d <= l.depth; d++) {
        int a = -MATE, pick = 0;
        for (int i = 0; i < n; i++) {
            Pos q = j->pos;
            int v;
            make(&q, m[i]);
            line[nline++] = q.key;
            if (!i) v = -look(&q, d - 1, -MATE, -a, 1, 1);
            else { v = -look(&q, d - 1, -a - 1, -a, 1, 1); if (v > a && !out_of_time) v = -look(&q, d - 1, -MATE, -a, 1, 1); }
            nline--;
            if (out_of_time) break;
            if (v > a) { a = v; pick = i; }
        }
        if (pick) { int t = m[pick]; memmove(m + 1, m, pick * sizeof *m); m[0] = t; }     /* the best so far is looked at first */
        best = m[0];
        if (out_of_time || abs(a) > SURE) break;
        if (SDL_GetTicks() - (time_up - l.ms) > (Uint32)l.ms / 2) break;                  /* another round would not end in time */
    }
    return best;
}

/* the thread: takes the newest job, answers with an event */
static SDL_mutex *lock;
static SDL_cond *bell;
static Job waiting;
static int has_job, quitting, job_id, busy;     /* busy: 0 nothing, 1 the robot's move, 2 a hint */
static Uint32 answer_event;

static int robot_thread(void *x)
{
    static Job j;
    (void)x;
    SDL_SetThreadPriority(SDL_THREAD_PRIORITY_LOW);
    for (;;) {
        SDL_LockMutex(lock);
        while (!has_job && !quitting) SDL_CondWait(bell, lock);
        if (quitting) { SDL_UnlockMutex(lock); return 0; }
        j = waiting; has_job = 0;
        SDL_AtomicSet(&halt, 0);
        SDL_UnlockMutex(lock);
        Uint32 t = SDL_GetTicks();
        int m = think(&j);
        if (getenv("EEE_TIMES")) { printf("scacchi: level %d thought %u ms, %u positions\n", j.level, SDL_GetTicks() - t, nodes); fflush(stdout); }
        while (!SDL_AtomicGet(&halt) && !SDL_TICKS_PASSED(SDL_GetTicks(), j.not_before)) SDL_Delay(15);
        SDL_Event e;
        SDL_zero(e);
        e.type = answer_event; e.user.code = j.id; e.user.data1 = (void *)(intptr_t)m;
        SDL_PushEvent(&e);
    }
}
static void stop_thinking(void) { SDL_LockMutex(lock); has_job = 0; job_id++; SDL_AtomicSet(&halt, 1); SDL_UnlockMutex(lock); busy = 0; }

/* ================================================================ the game */
enum { B_HOME, B_NUOVA, B_AIUTO, B_ANNULLA, B_GIOCA, B_CONTINUA, B_ANCORA, B_PROBLEMI, B_PROSSIMO, B_BACK, NBTN };
enum { MENU, PLAY, LIST, LESSONS, OPENINGS };
enum { K_BTN, K_WHO, K_COLOUR, K_PROMO, K_PAGE, K_TILE, K_LESSONS, K_LESSON, K_OPENINGS, K_OPENING, K_MEMORY };
enum { GOING, WON_WHITE, WON_BLACK, STALE, THREE, FIFTY, FEW, LONG };
#define BX 20
#define BY 68
#define SQ 50
#define PX 440                                  /* the panel */
#define FRIEND 4
#define PUZZLE 5                                /* a chess problem instead of a game */

typedef struct { SDL_Rect r; int kind, arg; } Item;
static const char *BTN[NBTN] = {"b_esci", "scacchi_b_nuova", "scacchi_b_aiuto", "scacchi_b_annulla", "scacchi_b_gioca", "scacchi_b_continua", "scacchi_b_ancora", "scacchi_b_problemi", "scacchi_b_prossimo", "b_indietro"};
static const char *WHO[5] = {"Bip", "Zeta", "Orion", "Nova", "In due"};
static const char *HOW[5] = {"facilissimo", "facile", "medio", "difficile", "con un amico"};
static const char *NAME[7] = {"", "Pedone", "Cavallo", "Alfiere", "Torre", "Regina", "Re"};
static const char *THE[7] = {"", "il pedone", "il cavallo", "l’alfiere", "la torre", "la regina", "il re"};
static const char *YOUR[7] = {"", "il tuo pedone", "il tuo cavallo", "il tuo alfiere", "la tua torre", "la tua regina", "il tuo re"};
static const char *TELL[7] = {"",
    "Va avanti di una casella, la prima volta anche di due. Mangia in diagonale.",
    "Si muove a L: due caselle e poi una di lato. Salta gli altri pezzi.",
    "Si muove in diagonale quanto vuole.",
    "Si muove in linea retta quanto vuole.",
    "Va in tutte le direzioni quanto vuole. È il pezzo più forte.",
    "Si muove di una casella. Proteggilo: senza re la partita è persa!"};

static SDL_Surface *btn[NBTN][2], *piece[16], *small[16], *face[4][4], *two, *card[3], *strip[3], *panel, *dot, *ring, *cursor_pic, *frame_pic, *bg_plain, *tile[3], *star[2], *goal_pic;
static TTF_Font *f11;
static Item items[64];
static int nitems, hover = -1, mode = MENU;
static int who = 0, colour = 0;                 /* choices in the menu; colour: 0 white, 1 black, 2 by chance */
static int foe = -1, mine;                      /* the game on the table: robot or FRIEND (-1 = none), my colour */
static Pos past[MAXG + 2];                      /* every position of the game; now = past[n] */
static int played[MAXG + 2], taken[MAXG + 2], n, state, counted, wins[4];
static int can[MAXMOVES], ncan;                 /* what the side to play may do */
static int from = -1, want = -1, cur = -1;      /* chosen square, pawn waiting for its new piece, keyboard square */
static int hint, mood, trace;
static int dragging, again_on;                  /* 1 button down on a piece, 2 the piece follows the mouse; again_on: it was already chosen */
static SDL_Point grab;
static char speech[200];
static struct { int on, q, from, to; Uint32 t; } fly;    /* the piece that is travelling */
static SDL_Rect fly_was;

#define NOW (&past[n])
static int human(void) { return state == GOING && (foe == FRIEND || NOW->side == mine); }
static int turned(void) { return foe != FRIEND && mine == 1; }
static void spot(int s, int *x, int *y) { int f = s & 7, r = s >> 4; *x = BX + SQ * (turned() ? 7 - f : f); *y = BY + SQ * (turned() ? r : 7 - r); }
static int square_at(int x, int y)
{
    int f = (x - BX) / SQ, r = (y - BY) / SQ;
    if (x < BX || y < BY || f > 7 || r > 7) return -1;
    return turned() ? r << 4 | (7 - f) : (7 - r) << 4 | f;
}
static void talk(const char *s) { snprintf(speech, sizeof speech, "%s", s); }
static void square_name(char *s, int q) { s[0] = 'a' + (q & 7); s[1] = '1' + (q >> 4); s[2] = 0; }

/* the smallest piece of that colour that could take on s: its worth, 0 = none */
static int smallest(const Pos *p, int s, int by)
{
    int m[MAXMOVES], best = 0;
    Pos q = *p;
    if (q.side != by) q.side = by;
    q.ep = -1; q.castle = 0;
    if (!q.b[s] || q.b[s] >> 3 == by) q.b[s] = P | !by << 3;       /* so that every way of taking there counts */
    int k = moves(&q, m, 1);
    for (int i = 0; i < k; i++) if (TO(m[i]) == s) {
        Pos t = q;
        int w = WORTH[q.b[FROM(m[i])] & 7];
        if (make(&t, m[i]) && (!best || w < best)) best = w;
    }
    return best;
}
/* my most precious piece that the other side can win now; -1 = none */
static int danger(const Pos *p, int side)
{
    int worst = -1, loss = 0;
    for (int s = 0; s < 120; s = (s & 7) == 7 ? s + 9 : s + 1) {
        int q = p->b[s], k = q & 7;
        if (!q || q >> 3 != side || k == KING || k == P) continue;
        int a = smallest(p, s, !side);
        if (!a) continue;
        int guard = smallest(p, s, side), l = guard ? WORTH[k] - a : WORTH[k];
        if (l > 50 && l > loss) { loss = l; worst = s; }
    }
    return worst;
}

/* a problem borrows the board; the unfinished game waits here */
static struct { Pos past[MAXG + 2]; int played[MAXG + 2], taken[MAXG + 2], n, counted, foe, mine; } apart;
static int pz = -1, pz_step, pz_help, pz_wrong, pz_reply, pz_cur; /* problem on the board, moves already found, helps used, black's answer that is coming, chosen tile */
static Uint32 pz_at;
static char solved[96];                         /* 0 not yet, 1 with help, 2 alone */
#define MATE_IN (pz / 48 + 1)

/* a lesson: one piece and some stars to reach, or a small position with the kings. It borrows the board like a problem */
enum { REACH, CHECK, SAVE, CASTLE };
typedef struct { const char *board, *say; int kind; } Lesson;
#define NLES 24
static const struct { const char *name; int piece; } LCHAP[NLES / 3] = {{"Torre", R}, {"Alfiere", B}, {"Regina", Q}, {"Re", KING}, {"Cavallo", N}, {"Pedone", P}, {"Dai scacco", Q | 8}, {"Salva il re", KING | 8}};
static const Lesson LESSON[NLES] = {
    {"8/8/8/8/3*3*/8/8/3R4", "Porta la torre sulle stelle. Va sempre dritta.", REACH},
    {"*6*/8/8/P7/8/8/8/R6*", "Un tuo pedone chiude la strada: passa da un’altra parte!", REACH},
    {"4p3/8/8/1p2p3/8/8/8/1R6", "Mangia i tre pedoni neri: basta andare sulla loro casella.", REACH},
    {"8/8/3*4/8/5*2/8/8/2B5", "Porta l’alfiere sulle stelle. Va solo in diagonale.", REACH},
    {"8/8/7*/8/3*4/8/8/B5*1", "Guarda i colori: un alfiere resta sempre sullo stesso colore!", REACH},
    {"8/1p6/8/3p4/8/7p/8/5B2", "Mangia i tre pedoni neri con l’alfiere.", REACH},
    {"3*4/8/8/7*/8/8/8/3Q4", "La regina va dritta come la torre e in diagonale come l’alfiere.", REACH},
    {"7*/8/8/8/*7/8/8/3Q3*", "Prendi tutte le stelle. Cerca la strada più corta!", REACH},
    {"p6p/8/8/3p4/8/8/8/3Q4", "Mangia tutti e tre i pedoni con la regina.", REACH},
    {"8/8/8/8/8/4*3/8/4K3", "Il re fa un passo solo, in ogni direzione. Portalo sulla stella.", REACH},
    {"8/8/8/8/2*2*2/8/8/4K3", "Due stelle, un passo alla volta.", REACH},
    {"4k3/8/8/8/8/8/5PPP/4K2R", "Fai l’arrocco! Clicca il re, poi due caselle verso la torre.", CASTLE},
    {"8/8/8/8/4*3/2*5/8/1N6", "Il cavallo si muove a L: due caselle dritte e poi una di lato.", REACH},
    {"8/8/8/4*3/6*1/5*2/5PPP/6N1", "Il cavallo è l’unico che salta sopra gli altri pezzi!", REACH},
    {"8/8/2p1p3/8/3N4/1p6/8/8", "Mangia i tre pedoni con il cavallo.", REACH},
    {"8/8/8/4*3/4*3/8/4P3/8", "Il pedone va avanti di uno. La prima volta può farne due.", REACH},
    {"8/8/8/5p2/4p3/8/3P4/8", "Il pedone va dritto, ma mangia in diagonale. Prendili tutti e due!", REACH},
    {"*7/8/8/P7/8/8/8/7*", "Se il pedone arriva in fondo diventa una regina!", REACH},
    {"4k3/8/8/8/8/8/8/R5K1", "Dai scacco: muovi la torre dove può mangiare il re nero.", CHECK},
    {"6k1/8/8/8/8/8/8/4KB2", "Dai scacco al re nero con l’alfiere.", CHECK},
    {"4k3/8/8/8/4N3/8/8/4K3", "Dai scacco al re nero con il cavallo.", CHECK},
    {"4k3/8/8/8/8/8/8/K6r", "La torre nera dà scacco! Porta il re dove non può mangiarlo.", SAVE},
    {"4k3/8/B7/8/8/8/5PPP/r5K1", "Il re non può scappare. Metti un pezzo in mezzo!", SAVE},
    {"4k3/8/8/8/8/2N5/5PPP/3r2K1", "Questa volta mangia tu il pezzo che dà scacco!", SAVE},
};
static int ls = -1, ls_moves, ls_par, ls_done, ls_wrong;  /* the lesson on the board, moves made, the fewest possible */
static Uint8 goal[128];                         /* the stars still to reach */
static char learned[NLES];                      /* 0 not yet, 1 done, 2 in the fewest moves */

/* an opening: the child plays one side of a well-known start, first with the squares lit up, then by heart */
static int op = -1, op_heart, op_done, op_help, op_slips, op_cur;    /* the opening on the board, by heart or not, finished, helps used, wrong moves, the card chosen with the keys */
static char known[NOPEN];                       /* 0 not yet, 1 played with the lights, 2 by heart without a mistake */
static SDL_Surface *mini[16];                   /* the pieces of the little boards */

static void file_path(char *p, size_t len, const char *x) { const char *h = getenv("HOME"); snprintf(p, len, "%s/.scacchi%s", h ? h : "/tmp", x); }
static void save(int sure)                      /* sure = also wait until it is on the card */
{
    char p[600], t[600];
    if (pz >= 0 || ls >= 0 || op >= 0) return;  /* the game is apart and was saved before */
    file_path(p, sizeof p, ""); file_path(t, sizeof t, ".tmp");
    FILE *f = fopen(t, "w");
    if (!f) { fprintf(stderr, "game not saved\n"); return; }
    fprintf(f, "SCACCHI1 %d %d %d %d %d %d %d %d %d %d\n", who, colour, wins[0], wins[1], wins[2], wins[3], foe, mine, counted, n);
    for (int i = 1; i <= n; i++) fprintf(f, "%d ", played[i]);
    fprintf(f, "\n");
    int ok = !fflush(f) && (!sure || !fsync(fileno(f)));
    ok = !fclose(f) && ok;
    if (!ok || rename(t, p)) { fprintf(stderr, "game not saved\n"); unlink(t); }
}

static void judge_state(void)
{
    int same = 0;
    ncan = legal(NOW, can);
    for (int i = n; i >= 0; i -= 2) same += past[i].key == NOW->key;
    if (!ncan) state = !in_check(NOW) ? STALE : NOW->side ? WON_WHITE : WON_BLACK;
    else if (too_few(NOW)) state = FEW;
    else if (same >= 3) state = THREE;
    else if (NOW->half >= 100) state = FIFTY;
    else state = n >= MAXG ? LONG : GOING;
}
static int is_allowed(int m) { for (int i = 0; i < ncan; i++) if (can[i] == m) return 1; return 0; }
static void push_move(int m)
{
    int t = TO(m), q = NOW->b[t];
    if (!q && t == NOW->ep && (NOW->b[FROM(m)] & 7) == P) q = P | !NOW->side << 3;
    past[n + 1] = past[n]; n++;
    make(NOW, m); settle(NOW);
    played[n] = m; taken[n] = q;
    judge_state();
}
static void ask(int kind)
{
    SDL_LockMutex(lock);
    waiting.kind = kind; waiting.level = kind ? 4 : foe; waiting.id = ++job_id; waiting.pos = *NOW;
    waiting.nkeys = 0;
    for (int i = SDL_max(0, n - SDL_min(NOW->half, 127)); i <= n; i++) waiting.keys[waiting.nkeys++] = past[i].key;
    waiting.opening = n < 8;
    waiting.not_before = SDL_GetTicks() + (kind ? 0 : 600);
    has_job = 1; busy = kind ? 2 : 1;
    SDL_AtomicSet(&halt, 1);                    /* whatever it was doing is of no use now */
    SDL_CondSignal(bell);
    SDL_UnlockMutex(lock);
}
static void end_words(void)
{
    static const char *DRAW[8] = {"", "", "", "Stallo: chi deve muovere non può, ma il re non è sotto scacco. È patta!", "Patta: la stessa posizione è tornata tre volte.",
        "Patta: 50 mosse senza mangiare e senza muovere un pedone.", "Patta: con così pochi pezzi nessuno può dare matto.", "Che partita lunga! Finiamo in parità."};
    if (state >= STALE) { talk(DRAW[state]); mood = 0; return; }
    if (foe == FRIEND) { talk(state == WON_WHITE ? "Scacco matto! Vince il bianco." : "Scacco matto! Vince il nero."); return; }
    if ((state == WON_WHITE) == (mine == 0)) { talk("Scacco matto! Hai vinto tu, che bella partita!"); mood = 3; if (!counted) { wins[foe]++; counted = 1; } }
    else { talk("Scacco matto! Questa volta ho vinto io. Riproviamo?"); mood = 2; }
}
static void say_turn(void)                      /* what is said when the human is to play */
{
    int m = n ? played[n] : 0, k = m ? NOW->b[TO(m)] & 7 : 0, d;
    char s[200];
    mood = 0;
    if (foe == FRIEND) { talk(in_check(NOW) ? "Scacco! Il re è in pericolo." : NOW->side ? "Tocca al nero." : "Tocca al bianco."); return; }
    if (!m) talk(mine ? "Ciao! Comincio io, sono il bianco." : "Ciao! Comincia tu, sei il bianco.");
    else if (in_check(NOW)) talk("Scacco! Metti al sicuro il tuo re.");
    else if (taken[n]) { snprintf(s, sizeof s, "Ho mangiato %s!", YOUR[taken[n] & 7]); talk(s); mood = 2; }
    else if (foe < 2 && (d = danger(NOW, mine)) >= 0) { snprintf(s, sizeof s, "Attenzione, posso mangiare %s!", YOUR[NOW->b[d] & 7]); talk(s); }
    else if (PROMO(m)) talk("Il mio pedone è diventato un altro pezzo!");
    else if (k == KING && abs(TO(m) - FROM(m)) == 2) talk("Ho fatto l’arrocco: il mio re è al sicuro.");
    else { snprintf(s, sizeof s, "Ho mosso %s. Tocca a te!", THE[k]); talk(s); }
}
static void next_turn(void)
{
    from = want = -1; hint = 0; dragging = 0;
    if (state != GOING) end_words();
    else if (human()) say_turn();
    else { mood = 1; talk(n ? "Fammi pensare…" : "Ciao! Comincio io, sono il bianco."); ask(0); }
}
static void problem_move(int m, int travel);
static void lesson_move(int m, int travel);
static void opening_move(int m, int travel);
static void play(int m, int travel)
{
    if (pz >= 0) { problem_move(m, travel); return; }
    if (ls >= 0) { lesson_move(m, travel); return; }
    if (op >= 0) { opening_move(m, travel); return; }
    int q = NOW->b[FROM(m)];
    push_move(m);
    suono(state >= STALE ? SU_BELL : state == GOING ? taken[n] ? SU_TAKE : SU_WOOD : foe == FRIEND || (state == WON_WHITE) == (mine == 0) ? SU_WIN : SU_LOSE);
    if (state != GOING) fatto_bene("scacchi", foe != FRIEND && foe >= 1 && (state == WON_WHITE) == (mine == 0) && state != STALE);
    if (trace) { char a[3], b[3]; square_name(a, FROM(m)); square_name(b, TO(m)); printf("move %s%s%c state %d\n", a, b, " .nbrq"[PROMO(m)], state); fflush(stdout); }
    if (travel) { fly.on = 1; fly.q = q; fly.from = FROM(m); fly.to = TO(m); fly.t = SDL_GetTicks(); fly_was.w = 0; }
    next_turn();
    save(state != GOING);
}
static void begin(void)
{
    stop_thinking();
    foe = who; mine = foe == FRIEND ? 0 : colour == 2 ? rand() % 2 : colour;
    n = counted = 0; fly.on = 0; cur = -1; mode = PLAY; hover = -1;
    first_position(&past[0]); taken[0] = played[0] = 0;
    judge_state();
    next_turn();
}
static int can_undo(void)
{
    if (foe == FRIEND || !n) return n > 0;
    return n > (mine ? 1 : 0);
}
static void undo(void)
{
    if (pz >= 0 || ls >= 0 || op >= 0 || !can_undo()) return;
    stop_thinking();
    fly.on = 0;
    do n--; while (foe != FRIEND && n && NOW->side != mine);
    judge_state();
    next_turn();
    if (foe != FRIEND) talk(n && in_check(NOW) ? "Torniamo indietro. Attenzione: il tuo re è sotto scacco!" : "Va bene, torniamo indietro. Prova un’altra mossa!");
    save(0);
}
static void load(void)
{
    char p[600];
    int v[10], k = 0, m;
    file_path(p, sizeof p, "");
    first_position(&past[0]);
    FILE *f = fopen(p, "r");
    if (!f) return;
    if (fscanf(f, "SCACCHI1 %d %d %d %d %d %d %d %d %d %d", v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6, v + 7, v + 8, v + 9) == 10
        && v[0] >= 0 && v[0] < 5 && v[1] >= 0 && v[1] < 3 && v[6] >= -1 && v[6] < 5 && (v[7] | 1) == 1 && v[9] >= 0 && v[9] <= MAXG) {
        who = v[0]; colour = v[1];
        for (int i = 0; i < 4; i++) wins[i] = SDL_max(0, v[2 + i]);
        foe = v[6]; mine = v[7]; counted = v[8] != 0;
        judge_state();
        while (k < v[9] && state == GOING && fscanf(f, "%d", &m) == 1 && is_allowed(m)) { push_move(m); k++; }
        if (k < v[9]) { foe = -1; n = 0; }      /* a damaged file: keep the wins only */
    }
    fclose(f);
}

/* ================================================================ problems: mate in one or two moves */
static void save_solved(void)
{
    char p[600], t[600];
    file_path(p, sizeof p, ".problemi"); file_path(t, sizeof t, ".problemi.tmp");
    FILE *f = fopen(t, "w");
    if (!f) { fprintf(stderr, "problems not saved\n"); return; }
    fprintf(f, "PROBLEMI1 ");
    for (int i = 0; i < 96; i++) fputc('0' + solved[i], f);
    fputc('\n', f);
    int ok = !fflush(f) && !fsync(fileno(f));
    ok = !fclose(f) && ok;
    if (!ok || rename(t, p)) { fprintf(stderr, "problems not saved\n"); unlink(t); }
}
static void next_unsolved(int i)                /* the tile that is offered next, from i on */
{
    pz_cur = i % 96;
    for (int k = 0; k < 96; k++) if (!solved[(i + k) % 96]) { pz_cur = (i + k) % 96; return; }
}
static void load_solved(void)
{
    char p[600], s[100] = "";
    file_path(p, sizeof p, ".problemi");
    FILE *f = fopen(p, "r");
    if (f) {
        if (fscanf(f, "PROBLEMI1 %96[012]", s) == 1 && strlen(s) == 96) for (int i = 0; i < 96; i++) solved[i] = s[i] - '0';
        fclose(f);
    }
    next_unsolved(0);
}
static int read_problem(Pos *p, int i)          /* gives the right first move */
{
    static const char LETTER[] = " pnbrqk";
    const char *c = PROBLEM[i], *m = strchr(c, ' ') + 1;
    memset(p, 0, sizeof *p);
    for (int s = 0x70; *c != ' '; c++) {
        if (*c == '/') s = (s & 0x70) - 16;
        else if (*c <= '8') s += *c - '0';
        else { int black = *c >= 'a', k = (int)(strchr(LETTER, *c | 32) - LETTER); p->b[s] = k | black << 3; if (k == KING) p->king[black] = s; s++; }
    }
    p->ep = -1;
    set_key(p);
    return MOVE((m[1] - '1') << 4 | (m[0] - 'a'), (m[3] - '1') << 4 | (m[2] - 'a'), 0);
}
/* how many moves of the side to play give mate at once; *first = one of them */
static int mates(const Pos *p, int *first)
{
    int m[MAXMOVES], r[MAXMOVES], k = legal(p, m), hits = 0;
    for (int i = 0; i < k; i++) {
        Pos q = *p;
        make(&q, m[i]);
        if (in_check(&q) && !legal(&q, r)) { if (!hits++ && first) *first = m[i]; }
    }
    return hits;
}
/* black's best answer to white's move: 1 = black escapes with it, 0 = there is mate after every answer */
static int answer_to(const Pos *p, int left, int *best)
{
    int m[MAXMOVES], k = legal(p, m), fewest = 999;
    *best = k ? m[0] : 0;
    if (left < 1) return 1;
    if (!k) return 1;
    for (int i = 0; i < k; i++) {
        Pos q = *p;
        make(&q, m[i]); settle(&q);
        int h = mates(&q, NULL);
        if (h < fewest) { fewest = h; *best = m[i]; }
    }
    return !fewest;
}
static void open_problem(int i)
{
    stop_thinking();
    if (pz < 0) {
        memcpy(apart.past, past, sizeof past); memcpy(apart.played, played, sizeof played); memcpy(apart.taken, taken, sizeof taken);
        apart.n = n; apart.counted = counted; apart.foe = foe; apart.mine = mine;
    }
    pz = pz_cur = i; pz_step = pz_help = pz_wrong = pz_reply = 0;
    foe = PUZZLE; mine = n = counted = 0; played[0] = taken[0] = 0; fly.on = 0; dragging = 0;
    from = want = cur = hover = -1; hint = 0; mood = 0; mode = PLAY;
    read_problem(&past[0], i);
    judge_state();
    talk(MATE_IN == 1 ? "Tu sei il bianco. Dai scacco matto con una mossa sola!" : "Tu sei il bianco. Dai scacco matto in due mosse!");
}
static void close_problem(void)
{
    if (pz < 0) return;
    pz = -1; pz_reply = 0;
    memcpy(past, apart.past, sizeof past); memcpy(played, apart.played, sizeof played); memcpy(taken, apart.taken, sizeof taken);
    n = apart.n; counted = apart.counted; foe = apart.foe; mine = apart.mine;
    fly.on = 0; dragging = 0; from = want = cur = hover = -1; hint = 0;
    judge_state();
}
static void travel_to(int q, int a, int b) { fly.on = 1; fly.q = q; fly.from = a; fly.to = b; fly.t = SDL_GetTicks(); fly_was.w = 0; }
static void problem_move(int m, int travel)
{
    int q = NOW->b[FROM(m)], r, k, hit;
    char b[3], what[90];
    push_move(m);
    from = want = -1; hint = 0; dragging = 0; mood = 0;
    if (travel) travel_to(q, FROM(m), TO(m));
    if (state == WON_WHITE) {
        int now = pz_help || pz_wrong > 2 ? 1 : 2;      /* trying every move is not solving */
        if (now > solved[pz]) { solved[pz] = now; save_solved(); }
        mood = 2; fatto_bene("scacchi", MATE_IN == 2 && now == 2); suono(SU_WIN);
        talk(pz_help ? "Scacco matto! Prova a rifarlo da solo: la stella diventa piena." : now == 1 ? "Scacco matto! Con meno tentativi la stella diventa piena." : MATE_IN == 1 ? "Scacco matto! Bravissimo!" : "Scacco matto in due mosse! Bravissimo!");
    } else if (state == GOING && !answer_to(NOW, MATE_IN - 1 - pz_step, &r)) {
        suono(SU_GOOD); pz_reply = r; pz_at = SDL_GetTicks() + 900; mood = 1;
        talk("Giusto! Adesso muove il nero…");
    } else {                                    /* not the way: the piece goes back and the reason is told */
        if (state != GOING) talk("Così è patta, non è matto. Prova un’altra mossa!");
        else {
            answer_to(NOW, MATE_IN - 1 - pz_step, &r);
            square_name(b, TO(r)); k = NOW->b[FROM(r)] & 7; hit = NOW->b[TO(r)] & 7;
            if (hit) snprintf(what, sizeof what, "%s mangia %s", THE[k], THE[hit]);
            else if (k == KING) snprintf(what, sizeof what, "il re scappa in %s", b);
            else snprintf(what, sizeof what, "%s va in %s", THE[k], b);
            if (MATE_IN - pz_step == 1 && !in_check(NOW)) talk("Così il re nero non è sotto scacco. Prova un’altra mossa!");
            else if (MATE_IN - pz_step == 1) snprintf(speech, sizeof speech, "È scacco, ma non matto: %s.", what);
            else snprintf(speech, sizeof speech, "Così il nero si salva: %s. Prova un’altra mossa!", what);
        }
        pz_wrong++; suono(SU_BAD);
        n--; judge_state();
        travel_to(q, TO(m), FROM(m));
    }
    if (trace) { printf("problem %d state %d reply %d: %s\n", pz, state, pz_reply != 0, speech); fflush(stdout); }
}
static void black_answers(void)
{
    int m = pz_reply, q = NOW->b[FROM(m)];
    pz_reply = 0; pz_step++;
    push_move(m);
    travel_to(q, FROM(m), TO(m));
    mood = 0; talk(in_check(NOW) ? "Scacco al tuo re! Adesso dai matto lo stesso." : "Tocca a te: adesso dai scacco matto!");
}
static void problem_help(void)
{
    Pos p;
    int m;
    char b[3];
    if (!human()) return;
    if (pz_step || MATE_IN == 1) { if (!mates(NOW, &m)) return; } else m = read_problem(&p, pz);
    from = want = -1; mood = 0;
    if (++pz_help == 1) { hint = MOVE(FROM(m), FROM(m), 0); snprintf(speech, sizeof speech, "Guarda bene %s: è il pezzo da muovere.", THE[NOW->b[FROM(m)] & 7]); return; }
    hint = m; square_name(b, TO(m));
    snprintf(speech, sizeof speech, pz_step || MATE_IN == 1 ? "Muovi %s in %s: è scacco matto!" : "Muovi %s in %s: poi il matto arriva sempre.", THE[NOW->b[FROM(m)] & 7], b);
}

/* ================================================================ lessons */
static void save_learned(void)
{
    char p[600], t[600];
    file_path(p, sizeof p, ".lezioni"); file_path(t, sizeof t, ".lezioni.tmp");
    FILE *f = fopen(t, "w");
    if (!f) { fprintf(stderr, "lessons not saved\n"); return; }
    fprintf(f, "LEZIONI1 ");
    for (int i = 0; i < NLES; i++) fputc('0' + learned[i], f);
    fputc('\n', f);
    int ok = !fflush(f) && !fsync(fileno(f));
    ok = !fclose(f) && ok;
    if (!ok || rename(t, p)) { fprintf(stderr, "lessons not saved\n"); unlink(t); }
}
static void load_learned(void)
{
    char p[600], s[NLES + 1] = "";
    file_path(p, sizeof p, ".lezioni");
    FILE *f = fopen(p, "r");
    if (f) { if (fscanf(f, "LEZIONI1 %24[012]", s) == 1 && strlen(s) == NLES) for (int i = 0; i < NLES; i++) learned[i] = s[i] - '0'; fclose(f); }
}
static void read_lesson(Pos *p, Uint8 *g, int i)
{
    static const char LETTER[] = " pnbrqk";
    const char *c = LESSON[i].board;
    memset(p, 0, sizeof *p); memset(g, 0, 128);
    for (int s = 0x70; *c; c++) {
        if (*c == '/') s = (s & 0x70) - 16;
        else if (*c == '*') g[s++] = 1;
        else if (*c <= '8') s += *c - '0';
        else { int black = *c >= 'a', k = (int)(strchr(LETTER, *c | 32) - LETTER); p->b[s] = k | black << 3; if (k == KING) p->king[black] = s; s++; }
    }
    p->ep = -1;
    if (LESSON[i].kind == CASTLE) p->castle = 1;
    set_key(p);
}
/* the moves of the lesson's own piece, without looking at kings: there may be none on the board */
static int hero_moves(const Pos *p, int at_, int *m)
{
    int all[MAXMOVES], k = moves(p, all, 0), c = 0;
    for (int i = 0; i < k; i++) if (FROM(all[i]) == at_ && (!PROMO(all[i]) || PROMO(all[i]) == Q)) m[c++] = all[i];
    return c;
}
static int hero_at(int i)                       /* where that piece stands at the start: the one the chapter is about */
{
    Pos p; Uint8 g[128];
    read_lesson(&p, g, i);
    for (int s = 0; s < 120; s = (s & 7) == 7 ? s + 9 : s + 1) if (p.b[s] == LCHAP[i / 3].piece) return s;
    return -1;
}
static void step_piece(Pos *p, Uint8 *g, int m)
{
    int q = p->b[FROM(m)];
    p->b[FROM(m)] = 0; p->b[TO(m)] = PROMO(m) ? PROMO(m) : q; g[TO(m)] = 0;
}
static int nothing_left(const Pos *p, const Uint8 *g) { for (int s = 0; s < 128; s++) if (!EDGE(s) && (g[s] || p->b[s] >> 3 == 1)) return 0; return 1; }
/* the fewest moves for a "reach" lesson, or -1: breadth first over the piece's square, what is taken, and whether the pawn is a queen */
static int fewest(int i)
{
    static Uint8 been[128 * 64 * 2];
    static struct { Uint8 at, mask, queen, d; } line_[128 * 64 * 2];
    int list[6], nl = 0, a = 0, b = 0, m[MAXMOVES];
    Pos p0; Uint8 g0[128];
    read_lesson(&p0, g0, i);
    for (int s = 0; s < 128; s++) if (!EDGE(s) && (g0[s] || p0.b[s] >> 3 == 1) && nl < 6) list[nl++] = s;
    memset(been, 0, sizeof been);
    int h = hero_at(i);
    line_[b].at = (Uint8)h; line_[b].mask = 0; line_[b].queen = 0; line_[b++].d = 0;
    been[h * 128] = 1;
    while (a < b) {
        int at_ = line_[a].at, mask = line_[a].mask, qn = line_[a].queen, d = line_[a++].d;
        if (mask == (1 << nl) - 1) return d;
        Pos p = p0;
        int q = qn ? Q : p.b[h];
        p.b[h] = 0;
        for (int k = 0; k < nl; k++) if (mask >> k & 1) p.b[list[k]] = 0;
        p.b[at_] = q;
        int c = hero_moves(&p, at_, m);
        for (int k = 0; k < c; k++) {
            int to = TO(m[k]), mk = mask, qq = qn || PROMO(m[k]);
            for (int j = 0; j < nl; j++) if (list[j] == to) mk |= 1 << j;
            int id = (to * 64 + mk) * 2 + qq;
            if (been[id] || b >= (int)SDL_arraysize(line_)) continue;
            been[id] = 1; line_[b].at = (Uint8)to; line_[b].mask = (Uint8)mk; line_[b].queen = (Uint8)qq; line_[b++].d = (Uint8)(d + 1);
        }
    }
    return -1;
}
static void lesson_moves(void)                  /* what may be done now */
{
    if (LESSON[ls].kind == REACH) { ncan = 0; for (int s = 0; s < 120; s = (s & 7) == 7 ? s + 9 : s + 1) if (NOW->b[s] == LCHAP[ls / 3].piece || (LCHAP[ls / 3].piece == P && NOW->b[s] == Q)) ncan += hero_moves(NOW, s, can + ncan); }
    else ncan = legal(NOW, can);
    state = GOING;                              /* two kings and one piece would be a draw in a real game */
}
static void open_lesson(int i)
{
    stop_thinking();
    if (ls < 0) {
        memcpy(apart.past, past, sizeof past); memcpy(apart.played, played, sizeof played); memcpy(apart.taken, taken, sizeof taken);
        apart.n = n; apart.counted = counted; apart.foe = foe; apart.mine = mine;
    }
    ls = i; ls_moves = ls_done = ls_wrong = 0;
    foe = PUZZLE; mine = n = counted = 0; played[0] = taken[0] = 0; fly.on = 0; dragging = 0;
    from = want = cur = hover = -1; hint = 0; mood = 0; mode = PLAY;
    read_lesson(&past[0], goal, i);
    ls_par = LESSON[i].kind == REACH ? fewest(i) : 1;
    lesson_moves();
    talk(LESSON[i].say);
}
static void close_lesson(void)
{
    if (ls < 0) return;
    ls = -1;
    memcpy(past, apart.past, sizeof past); memcpy(played, apart.played, sizeof played); memcpy(taken, apart.taken, sizeof taken);
    n = apart.n; counted = apart.counted; foe = apart.foe; mine = apart.mine;
    fly.on = 0; dragging = 0; from = want = cur = hover = -1; hint = 0;
    judge_state();
}
static void lesson_won(void)
{
    int best = ls_moves <= ls_par && !ls_wrong && !hint;
    ls_done = 1; mood = 2;
    if (learned[ls] < 1 + best) { learned[ls] = (char)(1 + best); save_learned(); }
    fatto("scacchi"); suono(SU_WIN);
    if (LESSON[ls].kind == REACH) talk(best ? "Perfetto, meno mosse di così non si può!" : "Ce l’hai fatta! Con meno mosse la stella diventa piena.");
    else talk(LESSON[ls].kind == CHECK ? "Scacco! Se il re non può più scappare, è scacco matto e hai vinto." : LESSON[ls].kind == SAVE ? "Bravo, il re è al sicuro!" : "Ecco l’arrocco: il re è al riparo e la torre entra in gioco.");
    state = STALE; ncan = 0;                    /* nothing more to move */
    if (trace) { printf("lesson %d done in %d of %d\n", ls, ls_moves, ls_par); fflush(stdout); }
}
static void lesson_move(int m, int travel)
{
    int q = NOW->b[FROM(m)], ate = NOW->b[TO(m)], star_ = goal[TO(m)];
    from = want = -1; dragging = 0; mood = 0;
    ls_moves++;
    if (travel) travel_to(q, FROM(m), TO(m));
    if (LESSON[ls].kind == REACH) {
        step_piece(NOW, goal, m);
        if (nothing_left(NOW, goal)) { lesson_won(); return; }
        suono(star_ ? SU_STAR : ate ? SU_TAKE : SU_WOOD);
        lesson_moves();
        if (ncan) from = TO(m);                 /* the same piece again: it stays chosen */
        if (PROMO(m)) talk("È diventato una regina! Adesso va in tutte le direzioni: prendi quello che manca.");
        else if (!ncan) { talk("Il pedone non può più prenderle tutte: non torna mai indietro! Premi Ancora."); suono(SU_BAD); }
        return;
    }
    past[n + 1] = past[n]; n++; make(NOW, m); settle(NOW); played[n] = m; taken[n] = ate;
    if (LESSON[ls].kind == SAVE || (LESSON[ls].kind == CHECK && in_check(NOW)) || (LESSON[ls].kind == CASTLE && (q & 7) == KING && abs(TO(m) - FROM(m)) == 2)) { lesson_won(); return; }
    n--; ls_wrong++; suono(SU_BAD);
    lesson_moves();
    travel_to(q, TO(m), FROM(m));
    talk(LESSON[ls].kind == CHECK ? "Da lì non può mangiare il re. Prova un’altra casella!" : "Questo non è l’arrocco. Clicca il re: può saltare di due caselle verso la torre.");
}
static void lesson_help(void)                   /* the first move of one of the shortest ways from here */
{
    if (!human()) return;
    from = -1;
    for (int i = 0; i < ncan; i++) {
        Pos p = *NOW;
        int good = 0;
        if (LESSON[ls].kind == REACH) good = goal[TO(can[i])] || p.b[TO(can[i])] >> 3 == 1;
        else { make(&p, can[i]); settle(&p); good = LESSON[ls].kind == SAVE || (LESSON[ls].kind == CHECK ? in_check(&p) : (NOW->b[FROM(can[i])] & 7) == KING && abs(TO(can[i]) - FROM(can[i])) == 2); }
        if (good) { hint = can[i]; talk("Guarda le caselle azzurre: da qui a lì."); return; }
    }
    talk("Da qui non arrivi subito su una stella: ti serve una mossa in mezzo.");
}

/* ================================================================ openings */
static void save_known(void)
{
    char p[600], t[600];
    file_path(p, sizeof p, ".aperture"); file_path(t, sizeof t, ".aperture.tmp");
    FILE *f = fopen(t, "w");
    if (!f) { fprintf(stderr, "openings not saved\n"); return; }
    fprintf(f, "APERTURE1 ");
    for (int i = 0; i < NOPEN; i++) fputc('0' + known[i], f);
    fputc('\n', f);
    int ok = !fflush(f) && !fsync(fileno(f));
    ok = !fclose(f) && ok;
    if (!ok || rename(t, p)) { fprintf(stderr, "openings not saved\n"); unlink(t); }
}
static void load_known(void)                    /* a shorter list, from before there were more openings, is fine */
{
    char p[600], s[41] = "";
    file_path(p, sizeof p, ".aperture");
    FILE *f = fopen(p, "r");
    if (f) { if (fscanf(f, "APERTURE1 %40[012]", s) == 1) for (int i = 0; i < NOPEN && s[i]; i++) known[i] = s[i] - '0'; fclose(f); }
    while (op_cur < NOPEN - 1 && known[op_cur]) op_cur++;
}
static int opening_length(int i) { return ((int)strlen(OPENING[i].moves) + 1) / 5; }
static int opening_at(int i, int k)             /* the k-th half move, or 0 after the last */
{
    const char *c = OPENING[i].moves + 5 * k;
    return k < opening_length(i) ? MOVE((c[1] - '1') << 4 | (c[0] - 'a'), (c[3] - '1') << 4 | (c[2] - 'a'), 0) : 0;
}
static void opening_answer_soon(void) { pz_reply = opening_at(op, n); pz_at = SDL_GetTicks() + (n ? 700 : 1200); }
static void open_opening(int i, int heart)
{
    stop_thinking();
    if (op < 0) {
        memcpy(apart.past, past, sizeof past); memcpy(apart.played, played, sizeof played); memcpy(apart.taken, taken, sizeof taken);
        apart.n = n; apart.counted = counted; apart.foe = foe; apart.mine = mine;
    }
    op = op_cur = i; op_heart = heart; op_done = op_help = op_slips = pz_reply = 0;
    foe = PUZZLE; mine = OPENING[i].side; n = counted = 0; played[0] = taken[0] = 0; fly.on = 0; dragging = 0;
    from = want = cur = hover = -1; hint = 0; mood = 0; mode = PLAY;
    first_position(&past[0]);
    judge_state();
    talk(heart ? "Adesso senza le caselle azzurre. Ti ricordi le mosse?" : OPENING[i].about);
    if (NOW->side != mine) opening_answer_soon(); else if (!heart) hint = opening_at(i, 0);
}
static void close_opening(void)
{
    if (op < 0) return;
    op = -1; pz_reply = 0;
    memcpy(past, apart.past, sizeof past); memcpy(played, apart.played, sizeof played); memcpy(taken, apart.taken, sizeof taken);
    n = apart.n; counted = apart.counted; foe = apart.foe; mine = apart.mine;
    fly.on = 0; dragging = 0; from = want = cur = hover = -1; hint = 0;
    judge_state();
}
static void opening_move(int m, int travel)
{
    int q = NOW->b[FROM(m)], right = opening_at(op, n);
    from = want = -1; dragging = 0; mood = 0;
    if (travel) travel_to(q, FROM(m), TO(m));
    if (m != right) {                           /* allowed, but another opening: the piece goes back */
        travel_to(q, TO(m), FROM(m));
        op_slips++; suono(SU_BAD);
        talk(op_heart ? "Si può fare, ma non è la mossa di questa apertura. Riprova!" : "Si può fare, ma qui la mossa è un’altra: guarda le caselle azzurre.");
        if (trace) { printf("opening %d wrong at %d\n", op, n); fflush(stdout); }
        return;
    }
    push_move(m); hint = 0;
    if (n < opening_length(op)) { suono(taken[n] ? SU_TAKE : SU_WOOD); talk(mine ? "Giusto! Adesso muove il bianco…" : "Giusto! Adesso muove il nero…"); opening_answer_soon(); return; }
    int now = op_heart && !op_help && !op_slips ? 2 : 1;
    op_done = 1; mood = 2; state = STALE; ncan = 0;     /* the lesson ends here, nothing more to move */
    if (known[op] < now) { known[op] = (char)now; save_known(); }
    fatto("scacchi"); suono(SU_WIN);
    talk(OPENING[op].end);
    if (trace) { printf("opening %d done, heart %d, star %d\n", op, op_heart, known[op]); fflush(stdout); }
}
static void opening_answers(void)               /* the other side plays its move */
{
    int m = pz_reply, q = NOW->b[FROM(m)], first = !n;
    char b[3];
    pz_reply = 0;
    push_move(m);
    travel_to(q, FROM(m), TO(m));
    square_name(b, TO(m));
    suono(taken[n] ? SU_TAKE : SU_WOOD);
    if (first && !op_heart) { }                 /* what the opening is about stays on show */
    else if ((q & 7) == KING && abs(TO(m) - FROM(m)) == 2) snprintf(speech, sizeof speech, "%s fa l’arrocco. E tu?", mine ? "Il bianco" : "Il nero");
    else snprintf(speech, sizeof speech, "%s %s %s in %s. E tu?", mine ? "Il bianco" : "Il nero", taken[n] ? "mangia con" : "muove", THE[q & 7], b);
    if (!op_heart) hint = opening_at(op, n);
}
static void opening_help(void)                  /* by heart: first the piece, then where it goes */
{
    if (!human() || pz_reply) return;
    int m = opening_at(op, n);
    from = -1; mood = 0; op_help++;
    if (hint && FROM(hint) == TO(hint)) { hint = m; talk(OPENING[op].why[n / 2]); }
    else if (!hint) { hint = MOVE(FROM(m), FROM(m), 0); snprintf(speech, sizeof speech, "Tocca a questo pezzo: %s. Clicca ancora Aiuto per vedere dove va.", THE[NOW->b[FROM(m)] & 7]); }
}
static void opening_order(char *s, size_t len, int m)       /* "Muovi il pedone in e4" */
{
    char b[3];
    int k = NOW->b[FROM(m)] & 7;
    square_name(b, TO(m));
    if (k == KING && abs(TO(m) - FROM(m)) == 2) snprintf(s, len, "Fai l’arrocco: re in %s", b);
    else if (NOW->b[TO(m)]) snprintf(s, len, "Mangia %s in %s", THE[NOW->b[TO(m)] & 7], b);
    else snprintf(s, len, "Muovi %s in %s", THE[k], b);
}

/* why the move is good, in words for a child */
static void explain(int m)
{
    char a[3], b[3], why[100] = "così i tuoi pezzi stanno meglio.";
    int q = NOW->b[FROM(m)] & 7, t = TO(m), hit = NOW->b[t] & 7, me = NOW->side, x, r[MAXMOVES];
    Pos p = *NOW;
    square_name(a, FROM(m)); square_name(b, t);
    make(&p, m);
    int left = legal(&p, r), chk = in_check(&p), risk = danger(NOW, me), threat = danger(&p, !me);
    if (!left && chk) strcpy(why, "è scacco matto!");
    else if (PROMO(m)) strcpy(why, "diventa una regina!");
    else if (t == NOW->ep && q == P) strcpy(why, "mangi il pedone al passaggio.");
    else if (hit) snprintf(why, sizeof why, "mangi %s.", THE[hit]);
    else if (in_check(NOW)) strcpy(why, "così pari lo scacco.");
    else if (q == KING && abs(t - FROM(m)) == 2) strcpy(why, "è l’arrocco, il re va al sicuro.");
    else if (chk) strcpy(why, "così dai scacco.");
    else if (risk == FROM(m) && smallest(NOW, risk, !me) && danger(&p, me) != t) strcpy(why, "lì dov’è può essere mangiato.");
    else if (risk >= 0 && (x = danger(&p, me)) < 0) snprintf(why, sizeof why, "così difendi %s.", THE[NOW->b[risk] & 7]);
    else if (threat >= 0 && danger(NOW, !me) != threat) snprintf(why, sizeof why, "così minacci %s.", THE[p.b[threat] & 7]);
    else if ((q == N || q == B) && FROM(m) >> 4 == (me ? 7 : 0)) strcpy(why, "così entra in gioco.");
    else if (q == P && ((t & 7) == 3 || (t & 7) == 4) && (t >> 4 == 3 || t >> 4 == 4)) strcpy(why, "così occupi il centro.");
    snprintf(speech, sizeof speech, "Muovi %s da %s a %s: %s", THE[q], a, b, why);
    mood = 0;
}

/* ================================================================ drawing */
static void add(int kind, int arg, SDL_Rect r) { if (nitems < (int)SDL_arraysize(items)) items[nitems++] = (Item){r, kind, arg}; }
static void button(int id, int x, int y)
{
    put(btn[id][hover == nitems], scr, x - 8, y - 8);
    add(K_BTN, id, (SDL_Rect){x, y, btn[id][0]->w - 16, 44});
}
static void wrapped(TTF_Font *f, const char *s, int x, int y, int w, int step, SDL_Color c)
{
    char l[200] = "", t[200];
    while (*s) {
        int k = (int)strcspn(s, " "), wide = 0;
        snprintf(t, sizeof t, "%s%s%.*s", l, *l ? " " : "", k, s);
        TTF_SizeUTF8(f, t, &wide, NULL);
        if (wide > w && *l) { text(f, l, x, y, c, 0, 0); y += step; snprintf(l, sizeof l, "%.*s", k, s); }
        else strcpy(l, t);
        s += k; while (*s == ' ') s++;
    }
    text(f, l, x, y, c, 0, 0);
}
static void draw_board(void)
{
    static const Uint32 PLAIN[2] = {0x9a76c2, 0xe6daf5}, LAST[2] = {0xf0bd3c, 0xffd45c}, HINT[2] = {0x3f9be8, 0x74c0ff};
    int bad = state != STALE && (ls < 0 || LESSON[ls].kind != REACH) && in_check(NOW) ? NOW->king[NOW->side] : -1, m = n ? played[n] : 0;
    for (int s = 0; s < 120; s = (s & 7) == 7 ? s + 9 : s + 1) {
        int x, y, light = ((s >> 4) + s) & 1, q = NOW->b[s];
        Uint32 c = PLAIN[light];
        spot(s, &x, &y);
        if (m && (s == FROM(m) || s == TO(m))) c = LAST[light];
        if (hint && (s == FROM(hint) || s == TO(hint))) c = HINT[light];
        if (s == bad) c = 0xff7a8c;
        if (s == from) c = 0x6fd38b;
        box(scr, (SDL_Rect){x, y, SQ, SQ}, c);
        char t[2] = {0, 0};
        if (y == BY + 7 * SQ) { t[0] = 'a' + (s & 7); text(f11, t, x + SQ - 3, y + SQ - 15, DARK, 2, 0); }
        if (x == BX) { t[0] = '1' + (s >> 4); text(f11, t, x + 3, y + 1, DARK, 0, 0); }
        if (ls >= 0 && goal[s]) put(goal_pic, scr, x + (SQ - goal_pic->w) / 2, y + (SQ - goal_pic->h) / 2);
        if (q && !(fly.on && s == fly.to) && !(dragging == 2 && s == from) && !(want >= 0 && (s == FROM(want) || s == TO(want)))) put(piece[q], scr, x, y);
        if (want >= 0 && s == TO(want)) put(piece[P | NOW->side << 3], scr, x, y);
        if (s == cur) put(cursor_pic, scr, x, y);
    }
    if (from >= 0 && want < 0) for (int i = 0; i < ncan; i++) if (FROM(can[i]) == from && (!PROMO(can[i]) || PROMO(can[i]) == Q)) {
        int x, y, t = TO(can[i]);
        spot(t, &x, &y);
        if (NOW->b[t] || (ls >= 0 && goal[t]) || (t == NOW->ep && (NOW->b[from] & 7) == P)) put(ring, scr, x, y); else put(dot, scr, x + 15, y + 15);
    }
}
static void draw_taken(int colour_of, int x)    /* pawns first, then the others */
{
    int list[32], k = 0;
    for (int kind = P; kind <= Q; kind++) for (int i = 1; i <= n; i++) if (k < 32 && taken[i] == (kind | colour_of << 3)) list[k++] = taken[i];
    int step = k > 1 ? SDL_min(24, 118 * 256 / (k - 1) / 256) : 0;
    for (int i = 0; i < k; i++) put(small[list[i]], scr, x + i * step, 245);
}
static void lesson_pill(const char *s, int x, int y, int w, Uint32 c, int kind, int arg)     /* a round button without a picture */
{
    int on = hover == nitems;
    if (on) { disc(scr, x + 21.5, y + 21.5, 26, 0xffffff); disc(scr, x + w - 22.5, y + 21.5, 26, 0xffffff); box(scr, (SDL_Rect){x + 22, y - 4, w - 44, 52}, 0xffffff); }
    disc(scr, x + 21.5, y + 21.5, 22, c); disc(scr, x + w - 22.5, y + 21.5, 22, c); box(scr, (SDL_Rect){x + 22, y, w - 44, 44}, c);
    text(f18, s, x + w / 2, y + 11, DARK, 1, 0);
    add(kind, arg, (SDL_Rect){x, y, w, 44});
}
static void draw_play(void)
{
    char s[200];
    put(bg_plain, scr, 0, 0);
    nitems = 0;
    if (foe == PUZZLE) button(B_BACK, 20, 10); else { button(B_HOME, 20, 10); button(B_NUOVA, 200, 10); }
    if (op >= 0) text(f20, OPENING[op].name, 786, 20, WHITE, 2, 0);
    else if (ls >= 0) { snprintf(s, sizeof s, "%s, lezione %d di 3", LCHAP[ls / 3].name, ls % 3 + 1); text(f20, s, 786, 20, WHITE, 2, 0); }
    else if (pz >= 0) text(f20, MATE_IN == 1 ? "Matto in 1 mossa" : "Matto in 2 mosse", 786, 20, WHITE, 2, 0);
    else text(f20, state != GOING ? "Partita finita" : foe == FRIEND ? NOW->side ? "Tocca al nero" : "Tocca al bianco" : human() ? "Tocca a te" : "Tocca al robot", 786, 20, WHITE, 2, 0);
    put(frame_pic, scr, BX - 6, BY - 6);
    draw_board();
    put(panel, scr, PX, 68);
    put(foe == FRIEND ? two : face[op >= 0 ? 1 : pz >= 0 ? 2 : ls >= 0 ? 0 : foe][mood], scr, 454, 82);
    text(f18, foe == FRIEND ? "In due" : WHO[op >= 0 ? 1 : pz >= 0 ? 2 : ls >= 0 ? 0 : foe], 498, 174, WHITE, 1, 0);
    wrapped(f16, speech, 575, 88, 188, 22, DARK);
    if (op >= 0) {
        int all = (opening_length(op) + 1 - mine) / 2, k = (n + 1 - mine) / 2;       /* only the child's own moves count */
        snprintf(s, sizeof s, "Mossa %d di %d", SDL_min(all, k + !op_done), all); text(f20, s, 456, 236, WHITE, 0, 0);
        if (known[op]) put(star[known[op] - 1], scr, 738, 234);
        text(f15, op_heart ? "A memoria" : "Con le caselle", known[op] ? 730 : 768, 240, LILAC, 2, 0);
    } else if (ls >= 0) {
        if (LESSON[ls].kind == REACH) { snprintf(s, sizeof s, "Mosse: %d", ls_moves); text(f20, s, 456, 236, WHITE, 0, 0); snprintf(s, sizeof s, ls_par == 1 ? "ne basta 1" : "ne bastano %d", ls_par); text(f15, s, 768, 240, LILAC, 2, 0); }
    } else if (pz >= 0) {
        snprintf(s, sizeof s, "Problema %d", pz % 48 + 1);
        text(f20, s, 456, 236, WHITE, 0, 0);
        if (solved[pz]) { put(star[solved[pz] - 1], scr, 738, 234); text(f15, "Risolto", 730, 240, LILAC, 2, 0); }
        else text(f15, "Non ancora risolto", 768, 240, LILAC, 2, 0);
    } else {
    text(f15, foe == FRIEND ? "Presi dal bianco" : "Hai preso", 456, 222, LILAC, 0, 0);
    text(f15, foe == FRIEND ? "Presi dal nero" : "Ha preso", 620, 222, LILAC, 0, 0);
    draw_taken(foe == FRIEND ? 1 : !mine, 454);
    draw_taken(foe == FRIEND ? 0 : mine, 618);
    }
    if (want >= 0) {
        text(f18, "In che cosa si trasforma?", 613, 290, (SDL_Color){255, 212, 92, 255}, 1, 0);
        for (int i = 0; i < 4; i++) {
            SDL_Rect r = {482 + i * 68, 322, 58, 58};
            box(scr, r, hover == nitems ? SUN : MAUVE);
            put(piece[(Q - i) | NOW->side << 3], scr, r.x + 4, r.y + 4);
            add(K_PROMO, Q - i, r);
        }
    } else {
        const char *t = "Che cosa faccio?", *b = "Scegli un pezzo: ti mostro dove può andare. Se non sai che cosa fare, premi Aiuto.";
        if (pz >= 0) {
            t = MATE_IN - pz_step == 1 ? "Trova il matto" : "Trova la prima mossa";
            b = MATE_IN - pz_step == 1 ? "Il re nero deve essere sotto scacco e non avere nessuna via di fuga." : "Dopo la tua mossa giusta il nero può fare quello che vuole: il matto arriva lo stesso.";
        }
        if (op >= 0 && op_done) {
            t = op_heart ? "La sai!" : "Fatto!";
            b = !op_heart ? "Adesso prova a memoria: le caselle azzurre non ci sono più." : op_help || op_slips ? "Senza aiuti e senza errori la stella diventa piena." : "Tutta a memoria, senza errori: la stella è piena.";
        } else if (op >= 0 && (NOW->side != mine || pz_reply)) { t = mine ? "Muove il bianco" : "Muove il nero"; b = "Guarda che cosa fa, poi tocca a te."; }
        else if (op >= 0 && op_heart) { t = "Che mossa viene adesso?"; b = "Clicca il pezzo e poi la casella. Se non te la ricordi, clicca Aiuto."; }
        else if (op >= 0) { opening_order(s, sizeof s, opening_at(op, n)); t = s; b = OPENING[op].why[n / 2]; }
        else if (ls >= 0 && ls_done) { t = "Fatto!"; b = ls + 1 < NLES ? "Premi Prossimo per la lezione che viene dopo." : "Hai finito le lezioni! Adesso prova una partita con Bip."; }
        else if (ls >= 0 && from < 0) { t = NAME[LCHAP[ls / 3].piece & 7]; b = LESSON[ls].kind == CHECK ? "Scacco vuol dire: alla prossima mossa potrei mangiare il re." : LESSON[ls].kind == SAVE ? "Sotto scacco si può scappare, mettere un pezzo in mezzo o mangiare chi attacca." : TELL[LCHAP[ls / 3].piece & 7]; if (LESSON[ls].kind == CHECK) t = "Scacco!"; else if (LESSON[ls].kind == SAVE) t = "Tre modi per salvarsi"; }
        else if (pz >= 0 && state != GOING) { t = "Risolto!"; b = pz_help ? "Con un aiuto. Lo puoi rifare quando vuoi." : pz_wrong > 2 ? "Prova a pensare bene prima di muovere, poi rifallo." : "Tutto da solo: la stella è piena."; }
        else if (state != GOING) {
            t = state >= STALE ? "Patta" : foe == FRIEND ? "Scacco matto!" : (state == WON_WHITE) == !mine ? "Hai vinto!" : "Hai perso";
            if (state < STALE && foe != FRIEND && (state == WON_WHITE) == !mine) { snprintf(s, sizeof s, wins[foe] == 1 ? "È la tua prima vittoria contro %s." : "Hai battuto %s %d volte.", WHO[foe], wins[foe]); b = s; }
            else b = "Premi Annulla per provare un’altra mossa, o Ancora per ricominciare.";
        } else if (from >= 0) {
            int k = NOW->b[from] & 7, any = 0;
            t = NAME[k]; b = TELL[k];
            for (int i = 0; i < ncan; i++) if (FROM(can[i]) == from) {
                any = 1;
                if (k == KING && abs(TO(can[i]) - from) == 2) b = "Può fare l’arrocco: va di due caselle verso la torre, e la torre gli passa accanto.";
                if (k == P && TO(can[i]) == NOW->ep) b = "Può mangiare al passaggio il pedone che ha appena fatto due passi.";
            }
            if (!any) b = in_check(NOW) ? "Non può aiutare il re, che è sotto scacco. Scegli un altro pezzo." : "Adesso non si può muovere. Scegli un altro pezzo.";
        } else if (pz < 0 && human() && in_check(NOW)) { t = "Scacco!"; b = "Sposta il re, metti un pezzo in mezzo, o mangia chi lo minaccia."; }
        text(f20, t, 472, 291, (SDL_Color){255, 212, 92, 255}, 0, 0);
        wrapped(f16, b, 472, 318, 284, 21, WHITE);
    }
    if (op >= 0) {
        if (op_done && !op_heart) lesson_pill("A memoria", 456, 406, 150, SUN, K_MEMORY, 0);
        else button(op_heart && !op_done ? B_AIUTO : B_ANCORA, 456, 406);
        if (op + 1 < NOPEN) button(B_PROSSIMO, 620, 406);
        return;
    }
    button(ls >= 0 && (ls_done || !ncan || ls_moves > ls_par) ? B_ANCORA : state == GOING ? B_AIUTO : B_ANCORA, 456, 406);
    if (ls < 0 || ls + 1 < NLES) button(pz >= 0 || ls >= 0 ? B_PROSSIMO : B_ANNULLA, 620, 406);
}
static void draw_list(void)
{
    static const char *PAGE[2] = {"Matto in 1", "Matto in 2"};
    char s[60];
    int page = pz_cur / 48, done = 0;
    put(bg_plain, scr, 0, 0);
    nitems = 0;
    button(B_BACK, 20, 10);
    text(f28, "Problemi", 204, 14, WHITE, 0, 0);
    for (int i = 0; i < 48; i++) done += solved[page * 48 + i] > 0;
    snprintf(s, sizeof s, "Risolti %d di 48", done);
    text(f20, s, 760, 20, WHITE, 2, 0);
    for (int i = 0; i < 2; i++) {
        SDL_Rect r = {190 + i * 220, 64, 200, 60};
        put(strip[i == page ? 2 : hover == nitems], scr, r.x, r.y);
        text(f20, PAGE[i], r.x + 100, r.y + 18, i == page ? DARK : WHITE, 1, 0);
        add(K_PAGE, i, r);
    }
    for (int i = 0; i < 48; i++) {
        SDL_Rect r = {40 + i % 8 * 91, 138 + i / 8 * 55, 82, 47};
        int k = page * 48 + i;
        put(tile[k == pz_cur ? 2 : hover == nitems], scr, r.x, r.y);
        snprintf(s, sizeof s, "%d", i + 1);
        text(f20, s, r.x + (solved[k] ? 26 : 41), r.y + 12, WHITE, 1, 0);
        if (solved[k]) put(star[solved[k] - 1], scr, r.x + 44, r.y + 9);
        add(K_TILE, k, r);
    }
}
static void draw_lessons(void)
{
    char s[60];
    int done = 0, next = 0;
    put(bg_plain, scr, 0, 0);
    nitems = 0;
    button(B_BACK, 20, 10);
    text(f28, "Impara a giocare", 204, 14, WHITE, 0, 0);
    for (int i = 0; i < NLES; i++) done += learned[i] > 0;
    while (next < NLES && learned[next]) next++;
    snprintf(s, sizeof s, "%d di %d", done, NLES);
    text(f20, s, 780, 20, WHITE, 2, 0);
    for (int c = 0; c < NLES / 3; c++) {
        int x = 20 + c % 4 * 192, y = 72 + c / 4 * 200;
        box(scr, (SDL_Rect){x + 8, y, 168, 190}, PLUM); box(scr, (SDL_Rect){x, y + 8, 184, 174}, PLUM);
        for (int k = 0; k < 4; k++) disc(scr, x + 7.5 + k % 2 * 168, y + 7.5 + k / 2 * 174, 8, PLUM);
        box(scr, (SDL_Rect){x + 62, y + 12, 60, 60}, 0x9a76c2);
        put(piece[LCHAP[c].piece], scr, x + 67, y + 17);
        text(f20, LCHAP[c].name, x + 92, y + 80, WHITE, 1, 0);
        for (int k = 0; k < 3; k++) {
            int i = c * 3 + k, bx = x + 10 + k * 56, by = y + 118;
            SDL_Rect r = {bx, by, 52, 60};
            if (hover == nitems || i == next) box(scr, (SDL_Rect){bx - 3, by - 3, 58, 66}, hover == nitems ? 0xffffff : SUN);
            box(scr, r, hover == nitems ? 0x9a76c2 : MAUVE);
            snprintf(s, sizeof s, "%d", k + 1);
            text(f20, s, bx + 26, by + 5, WHITE, 1, 0);
            if (learned[i]) put(star[learned[i] - 1], scr, bx + 26 - star[0]->w / 2, by + 30);
            add(K_LESSON, i, r);
        }
    }
}
static void draw_openings(void)                 /* each card shows the position one arrives at */
{
    put(bg_plain, scr, 0, 0);
    nitems = 0;
    button(B_BACK, 20, 10);
    text(f28, "Aperture", 204, 14, WHITE, 0, 0);
    text(f18, "Le prime mosse dei campioni", 780, 21, LILAC, 2, 0);
    for (int i = 0; i < NOPEN; i++) {
        int x = 20 + i % 3 * 258, y = 72 + i / 3 * 200, on = hover == nitems, bx = x + 12, by = y + 48;
        Pos p;
        aiuto_box(scr, x, y, 244, 190, 16, 0, i == op_cur ? SUN : on ? MAUVE : PLUM);
        if (i == op_cur) aiuto_box(scr, x + 4, y + 4, 236, 182, 12, 0, MAUVE);
        text(f18, OPENING[i].name, x + 14, y + 13, WHITE, 0, 220);
        first_position(&p);
        for (int k = 0; k < opening_length(i); k++) make(&p, opening_at(i, k));
        for (int q = 0; q < 120; q = (q & 7) == 7 ? q + 9 : q + 1) {
            int f = q & 7, r = q >> 4, dark = OPENING[i].side;
            SDL_Rect sq = {bx + 16 * (dark ? 7 - f : f), by + 16 * (dark ? r : 7 - r), 16, 16};
            box(scr, sq, (f + r) & 1 ? 0xe6daf5 : 0x9a76c2);
            if (p.b[q]) put(mini[p.b[q]], scr, sq.x, sq.y);
        }
        put(piece[KING | OPENING[i].side << 3], scr, x + 167, by - 2);
        text(f15, "Tu sei", x + 192, by + 50, LILAC, 1, 0);
        text(f16, OPENING[i].side ? "il nero" : "il bianco", x + 192, by + 69, WHITE, 1, 0);
        if (known[i]) put(star[known[i] - 1], scr, x + 192 - star[0]->w / 2, by + 98);
        add(K_OPENING, i, (SDL_Rect){x, y, 244, 190});
    }
}
static void draw_menu(void)
{
    static const char *COL[3] = {"Bianchi", "Neri", "A caso"};
    char s[100];
    put(bg_plain, scr, 0, 0);
    nitems = 0;
    button(B_HOME, 20, 10);
    text(f28, "Scacchi", 204, 14, WHITE, 0, 0);
    button(B_PROBLEMI, 610, 10);
    int any = 0;
    for (int i = 0; i < NLES; i++) any |= learned[i];
    lesson_pill("Impara i pezzi", 332, 10, 150, any ? 0xffffff : 0x6fd38b, K_LESSONS, 0);
    lesson_pill("Aperture", 492, 10, 108, 0xffffff, K_OPENINGS, 0);
    text(f18, "Con chi vuoi giocare?", W / 2, 74, WHITE, 1, 0);
    for (int i = 0; i < 5; i++) {
        int x = 28 + i * 152, y = 108;
        put(card[i == who ? 2 : hover == nitems], scr, x, y);
        put(i == FRIEND ? two : face[i][i == who ? 2 : 0], scr, x + 24, y + 8);
        text(f20, WHO[i], x + 68, y + 97, WHITE, 1, 0);
        text(f15, HOW[i], x + 68, y + 121, i == who ? WHITE : LILAC, 1, 0);
        add(K_WHO, i, (SDL_Rect){x, y, 136, 150});
    }
    if (who != FRIEND) {
        for (int i = 0; i < 3; i++) {
            int x = 78 + i * 222, y = 282, on = i == colour;
            put(strip[on ? 2 : hover == nitems], scr, x, y);
            if (i != 1) put(piece[KING], scr, x + (i ? 6 : 16), y + 5);
            if (i) put(piece[KING | 8], scr, x + (i == 1 ? 16 : 36), y + 5);
            text(f20, COL[i], x + (i == 2 ? 138 : 122), y + 18, on ? DARK : WHITE, 1, 0);
            add(K_COLOUR, i, (SDL_Rect){x, y, 200, 60});
        }
        if (!any && !wins[0] && !wins[1] && !wins[2] && !wins[3]) snprintf(s, sizeof s, "È la prima volta? Comincia da Impara i pezzi.");
        else if (!wins[who]) snprintf(s, sizeof s, "Non hai ancora battuto %s", WHO[who]);
        else snprintf(s, sizeof s, wins[who] == 1 ? "Hai battuto %s una volta" : "Hai battuto %s %d volte", WHO[who], wins[who]);
        text(f18, s, W / 2, 360, WHITE, 1, 0);
    } else text(f18, "Si gioca in due su questo computer, una mossa a testa.", W / 2, 300, WHITE, 1, 0);
    if (foe >= 0 && state == GOING && n) { button(B_NUOVA, 235, 406); button(B_CONTINUA, 401, 406); }
    else button(B_GIOCA, 315, 406);
}
static void draw(void)
{
    if (!(scr = SDL_GetWindowSurface(win))) return;
    if (mode == MENU) draw_menu(); else if (mode == LIST) draw_list(); else if (mode == LESSONS) draw_lessons(); else if (mode == OPENINGS) draw_openings(); else draw_play();
    fly_was.w = 0;
    SDL_UpdateWindowSurface(win);
}
/* moves one piece over the board: only the squares under it are drawn again */
static void float_piece(int q, int x, int y)
{
    SDL_Rect now = {x, y, SQ, SQ}, all;
    if (!(scr = SDL_GetWindowSurface(win))) return;
    if (fly_was.w) SDL_UnionRect(&now, &fly_was, &all); else all = now;
    SDL_IntersectRect(&all, &(SDL_Rect){BX, BY, 8 * SQ, 8 * SQ}, &all);
    SDL_SetClipRect(scr, &all);
    draw_board();
    if (q) put(piece[q], scr, x, y);
    SDL_SetClipRect(scr, NULL);
    SDL_UpdateWindowSurfaceRects(win, &all, 1);
    fly_was = now;
}

/* ================================================================ input */
static int at(int x, int y)
{
    for (int i = nitems - 1; i >= 0; i--) if (SDL_PointInRect(&(SDL_Point){x, y}, &items[i].r)) return i;
    return -1;
}
static void go_menu(void) { stop_thinking(); fly.on = 0; from = want = -1; dragging = 0; hint = 0; mode = MENU; hover = -1; save(0); }
static int press_btn(int b)                     /* returns 0 to leave the app */
{
    switch (b) {
    case B_HOME: return 0;
    case B_NUOVA: if (mode == PLAY) go_menu(); else begin(); break;
    case B_GIOCA: begin(); break;
    case B_ANCORA: if (op >= 0) { open_opening(op, op_heart); break; } if (pz >= 0) { open_problem(pz); break; } if (ls >= 0) { open_lesson(ls); break; } who = foe; begin(); break;
    case B_PROBLEMI: mode = LIST; hover = -1; break;
    case B_PROSSIMO: if (op >= 0) { if (op + 1 < NOPEN) open_opening(op + 1, 0); break; } if (ls >= 0) { if (ls + 1 < NLES) open_lesson(ls + 1); break; } { int i = (pz + 1) % 96; if (state != GOING) { next_unsolved(i); i = pz_cur; } open_problem(i); break; }
    case B_BACK: hover = -1; if (op >= 0) { close_opening(); mode = OPENINGS; } else if (ls >= 0) { close_lesson(); mode = LESSONS; } else if (pz >= 0) { close_problem(); mode = LIST; } else mode = MENU; break;
    case B_CONTINUA: mode = PLAY; hover = -1; next_turn(); break;
    case B_ANNULLA: undo(); break;
    case B_AIUTO:
        if (pz >= 0) { problem_help(); break; }
        if (ls >= 0) { lesson_help(); break; }
        if (op >= 0) { if (op_heart) opening_help(); break; }
        if (!human() || busy) break;
        from = want = -1; hint = 0;
        talk("Fammi pensare…"); mood = 1; ask(1);
        break;
    }
    draw();
    return 1;
}
static int press(int i)
{
    if (i < 0) return 1;
    int a = items[i].arg;
    switch (items[i].kind) {
    case K_BTN: return press_btn(a);
    case K_WHO: who = a; break;
    case K_COLOUR: colour = a; break;
    case K_PAGE: if (pz_cur / 48 != a) { int k = a * 48; while (k < a * 48 + 47 && solved[k]) k++; pz_cur = k; } break;
    case K_TILE: open_problem(a); break;
    case K_LESSONS: mode = LESSONS; hover = -1; break;
    case K_LESSON: open_lesson(a); break;
    case K_OPENINGS: mode = OPENINGS; hover = -1; break;
    case K_OPENING: open_opening(a, 0); break;
    case K_MEMORY: open_opening(op, 1); break;
    case K_PROMO: { int m = MOVE(FROM(want), TO(want), a); want = -1; if (is_allowed(m)) play(m, 0); hover = -1; break; }
    }
    draw();
    return 1;
}
/* tries to go from the chosen square to t */
static int try_move(int t, int travel)
{
    if (from < 0 || !human()) return 0;
    for (int i = 0; i < ncan; i++) if (FROM(can[i]) == from && TO(can[i]) == t) {
        if (busy) stop_thinking();
        if (PROMO(can[i]) && ls < 0) { want = MOVE(from, t, 0); from = -1; hint = 0; }
        else play(can[i], travel);
        return 1;
    }
    return 0;
}
static void touch(int s)                        /* a click, or Enter, on a square */
{
    if (s < 0 || !human()) return;
    if (want >= 0) want = -1;
    if (from >= 0 && s != from && try_move(s, 1)) return;
    int q = NOW->b[s];
    from = q && q >> 3 == NOW->side && s != from ? s : -1;
}
static int key(SDL_KeyboardEvent *k)
{
    SDL_Keycode s = k->keysym.sym;
    if (kit_key(k)) return 1;
    int enter = s == SDLK_RETURN || s == SDLK_KP_ENTER || s == SDLK_SPACE;
    int dx = (s == SDLK_RIGHT) - (s == SDLK_LEFT), dy = (s == SDLK_UP) - (s == SDLK_DOWN);
    if (mode == MENU) {
        if (k->repeat) return 1;
        if (s == SDLK_ESCAPE) return press_btn(B_HOME);
        if (enter) return press_btn(foe >= 0 && state == GOING && n ? B_CONTINUA : B_GIOCA);
        if (dx) who = (who + dx + 5) % 5;
        else if (dy && who != FRIEND) colour = (colour - dy + 3) % 3;
        else return 1;
        draw();
        return 1;
    }
    if (mode == LESSONS) {
        if (s == SDLK_ESCAPE && !k->repeat) return press_btn(B_BACK);
        if (enter && !k->repeat) { int i = 0; while (i < NLES - 1 && learned[i]) i++; open_lesson(i); draw(); }
        return 1;
    }
    if (mode == OPENINGS) {
        if (s == SDLK_ESCAPE && !k->repeat) return press_btn(B_BACK);
        if (enter && !k->repeat) open_opening(op_cur, 0);
        else if (dx || dy) { int i = op_cur + dx - 3 * dy; if (i >= 0 && i < NOPEN) op_cur = i; }
        else return 1;
        draw();
        return 1;
    }
    if (mode == LIST) {
        if (s == SDLK_ESCAPE && !k->repeat) return press_btn(B_BACK);
        if (enter && !k->repeat) open_problem(pz_cur);
        else if (dx) pz_cur = SDL_max(0, SDL_min(95, pz_cur + dx));
        else if (dy && pz_cur - 8 * dy >= 0 && pz_cur - 8 * dy < 96) pz_cur -= 8 * dy;
        else return 1;
        draw();
        return 1;
    }
    if (dx || dy) {
        if (dragging) return 1;
        if (cur < 0) cur = from >= 0 ? from : turned() ? 0x64 : 0x14;
        else { if (turned()) dx = -dx, dy = -dy; int t = cur + dx + 16 * dy; if (!EDGE(t)) cur = t; }
        draw();
        return 1;
    }
    if (k->repeat) return 1;
    if (want >= 0) {
        int p = s == SDLK_r || enter ? Q : s == SDLK_t ? R : s == SDLK_a ? B : s == SDLK_c ? N : 0;
        if (s == SDLK_ESCAPE) want = -1;
        else if (p) { int m = MOVE(FROM(want), TO(want), p); want = -1; if (is_allowed(m)) play(m, 0); }
        draw();
        return 1;
    }
    if (enter && op >= 0 && op_done) { if (!op_heart) open_opening(op, 1); else if (op + 1 < NOPEN) open_opening(op + 1, 0); draw(); return 1; }
    if (enter) { if (cur >= 0) { touch(cur); draw(); } return 1; }
    if (s == SDLK_BACKSPACE || s == SDLK_z) return press_btn(B_ANNULLA);
    if (s == SDLK_a || s == SDLK_h) return press_btn(B_AIUTO);
    if (s == SDLK_ESCAPE) { if (from >= 0) { from = -1; dragging = 0; draw(); return 1; } return press_btn(foe == PUZZLE ? B_BACK : B_NUOVA); }
    return 1;
}
static void answered(int id, int m)
{
    if (id != job_id || !busy) return;
    int was = busy;
    busy = 0;
    if (!m || !is_allowed(m)) { fprintf(stderr, "the robot found no move\n"); if (was == 1 && ncan) m = can[0]; else return; }
    if (was == 1) { play(m, 1); return; }
    if (mode != PLAY || !human() || want >= 0) return;
    hint = m; from = -1; explain(m);
    if (trace) { printf("hint %s\n", speech); fflush(stdout); }
}

/* ---------------------------------------------------------------- the "?" */
/* the pointer cards */
static int my_cards(int x, int y)
{
    int i = at(x, y);
    if (i < 0) return 0;
    SDL_Rect r = items[i].r;
    switch (items[i].kind) {
    case K_BTN:
        switch (items[i].arg) {
        case B_HOME: return card_barra(r, "Esci", NULL);
        case B_BACK: return card_barra(r, "Indietro", NULL);
        case B_ANNULLA: return card_barra(r, "Annulla", "Torna indietro di una mossa");
        case B_AIUTO: aiuto_card(r, NULL, "Aiuto", "Mostra una buona mossa", "A"); return 1;
        }
        break;
    }
    return 0;
}
static void help_tips(void)
{
    if (mode == MENU) {
        aiuto_example("esempio_scacchi1 esempio_scacchi2", "Due eserciti si sfidano: vince chi mette in trappola il re dell’altro. È lo scacco matto!");
        aiuto_item(K_LESSONS, -1, "Non sai come si muovono i pezzi? Comincia da qui: sono lezioni corte.");
        aiuto_item(K_OPENINGS, -1, "Le aperture sono modi famosi di cominciare: provane una mossa per mossa.");
        aiuto_item(K_WHO, -1, "@scacchi_robot0_0 Bip|sbaglia spesso, comincia da lui\n@scacchi_robot1_0 Zeta|vede le mosse facili\n@scacchi_robot2_0 Orion|pensa più avanti\n@scacchi_robot3_0 Nova|sbaglia poco\n@scacchi_due In due|giochi con un amico");
        aiuto_item(K_COLOUR, -1, "Il bianco muove per primo.");
        aiuto_item(K_BTN, B_PROBLEMI, "Nei problemi devi trovare lo scacco matto: 96 posizioni da risolvere.");
        aiuto_item(K_BTN, B_CONTINUA, "Riprende la partita lasciata a metà.");
        aiuto_key("Clic", "sceglie e preme i pulsanti");
        aiuto_key("Frecce", "scelgono l’avversario e il colore");
        aiuto_key("Invio", "comincia o continua la partita");
        aiuto_key("Esc", "esce dagli scacchi");
    } else if (mode == LESSONS) { aiuto_say("Tre lezioni per ogni pezzo, poi lo scacco e come difendersi."); aiuto_item(K_LESSON, -1, "Clicca una lezione. La stella piena vuol dire: fatta con meno mosse possibili."); aiuto_key("Clic", "apre la lezione"); aiuto_key("Invio", "apre la prima lezione da fare"); }
    else if (mode == OPENINGS) {
        aiuto_say("Un’apertura sono le prime mosse della partita. Tutte cercano tre cose: il centro, i pezzi in gioco e il re al sicuro.");
        aiuto_item(K_OPENING, 0, "Clicca un’apertura per provarla. Il disegno mostra la posizione a cui arrivi.");
        aiuto_say("La prima volta le caselle azzurre ti guidano. Poi rifalla a memoria: senza errori la stella diventa piena.");
        aiuto_key("Clic", "apre l’apertura");
        aiuto_key("Frecce", "scelgono un’apertura");
        aiuto_key("Invio", "apre quella scelta");
    }
    else if (mode == LIST) { aiuto_item(K_PAGE, -1, "Matto in 1 mossa, oppure in 2: più difficile."); aiuto_item(K_TILE, -1, "Clicca un problema. Puoi farli nell’ordine che vuoi."); aiuto_key("Clic", "apre il problema"); aiuto_key("Frecce", "scelgono un problema"); aiuto_key("Invio", "apre quello scelto"); }
    else {
        aiuto_first(op >= 0 ? "apertura" : ls >= 0 ? "lezione" : pz >= 0 ? "problema" : "partita");
        aiuto_area(BX, BY, 400, 400, op >= 0 ? op_heart ? "Fai le mosse dell’apertura: clicca il pezzo, poi la casella." : "Clicca il pezzo sulla casella azzurra, poi l’altra casella azzurra." : ls >= 0 ? "Clicca il tuo pezzo, poi la casella dove vuoi andare." : "Clicca un pezzo: i segni mostrano dove può andare. Poi clicca la casella, o trascina il pezzo.");
        aiuto_area(570, 78, 200, 116, op >= 0 ? "Qui leggi che cosa ha fatto l’altro giocatore." : pz >= 0 || ls >= 0 ? "Qui leggi che cosa devi fare." : foe == FRIEND ? "Qui leggi a chi tocca." : "Qui parla il robot e ti dice a chi tocca.");
        if (op >= 0) aiuto_area(456, 284, 314, 104, op_heart ? "Qui vedi a che punto sei." : "Qui leggi la mossa da fare e perché è buona.");
        aiuto_item(K_MEMORY, -1, "Rifai la stessa apertura senza le caselle azzurre.");
        aiuto_item(K_PROMO, -1, "Il pedone è arrivato in fondo: scegli in che cosa si trasforma. Di solito conviene la regina.");
        aiuto_item(K_BTN, B_AIUTO, op >= 0 ? "Aiuto ti ricorda la mossa." : "Aiuto ti suggerisce una mossa.");
        aiuto_item(K_BTN, B_ANNULLA, "Annulla torna indietro, così puoi provare un’altra mossa.");
        aiuto_item(K_BTN, B_PROSSIMO, op >= 0 ? "Passa alla prossima apertura." : ls >= 0 ? "Passa alla prossima lezione." : "Passa al prossimo problema.");
        aiuto_key("Clic", "sceglie il pezzo, poi la casella");
        aiuto_key("Trascina", "porta il pezzo sulla casella");
        aiuto_key("Frecce", "spostano il riquadro blu");
        aiuto_key("Invio", op >= 0 && op_done ? "va avanti" : "prende il pezzo e lo posa");
        if (state == GOING && !(op >= 0 && !op_heart)) aiuto_key("A", "chiede un aiuto");
        if (foe != PUZZLE) aiuto_key("Ctrl + Z", "annulla la mossa");
        if (want >= 0) aiuto_key("R T A C", "regina, torre, alfiere, cavallo");
        if (want >= 0 || from >= 0) aiuto_key("Esc", "lascia il pezzo");
    }
}

int main(int argc, char **argv)
{
    char s[60];
    if (argc > 1 && !strcmp(argv[1], "problemi")) {      /* checks every problem without a window */
        int bad = 0;
        chess_start();
        for (int i = 0; i < 96; i++) {
            Pos p, q; int m[MAXMOVES], right = read_problem(&p, i), k = legal(&p, m), good = 0, seen_right = 0, r;
            for (int j = 0; j < k; j++) {
                q = p; make(&q, m[j]); settle(&q);
                int mate = in_check(&q) && !legal(&q, (int[MAXMOVES]){0});
                if (i < 48 ? mate : !mate && !answer_to(&q, 1, &r)) { good++; seen_right |= m[j] == right; }
                if (i >= 48 && mate) good = 99;
            }
            if (good != 1 || !seen_right) { bad++; printf("problem %d: %d right moves\n", i, good); }
        }
        printf("96 problems, %d wrong\n", bad);
        return bad != 0;
    }
    if (argc > 1 && !strcmp(argv[1], "lezioni")) {       /* every lesson can be done */
        int bad = 0;
        chess_start();
        for (int i = 0; i < NLES; i++) {
            Pos p, q; Uint8 g[128]; int m[MAXMOVES], good = 0, k;
            if (LESSON[i].kind == REACH) { good = fewest(i); printf("lesson %d: %d moves\n", i, good); bad += good < 1 || hero_at(i) < 0; continue; }
            read_lesson(&p, g, i); k = legal(&p, m);
            for (int j = 0; j < k; j++) { q = p; make(&q, m[j]); settle(&q); good += LESSON[i].kind == SAVE || (LESSON[i].kind == CHECK ? in_check(&q) : (p.b[FROM(m[j])] & 7) == KING && abs(TO(m[j]) - FROM(m[j])) == 2); }
            printf("lesson %d: %d of %d moves are right, in check %d\n", i, good, k, in_check(&p));
            bad += !good || (LESSON[i].kind == SAVE) != in_check(&p);
        }
        printf("%d lessons, %d wrong\n", NLES, bad);
        return bad != 0;
    }
    if (argc > 1 && !strcmp(argv[1], "aperture")) {      /* every move of every opening is allowed and explained */
        int bad = 0;
        chess_start();
        for (int i = 0; i < NOPEN; i++) {
            int len = opening_length(i), mine_ = OPENING[i].side, own = 0, said = 0;
            first_position(&past[0]); n = 0; judge_state();
            for (int k = 0; k < len; k++) {
                int m = opening_at(i, k);
                if (!is_allowed(m)) { printf("%s: move %d is not allowed\n", OPENING[i].name, k + 1); bad++; break; }
                own += NOW->side == mine_; push_move(m);
            }
            while (said < MAXOWN && OPENING[i].why[said]) said++;
            if (said != own || NOW->side == mine_) { printf("%s: %d moves, %d reasons\n", OPENING[i].name, own, said); bad++; }
        }
        printf("%d openings, %d wrong\n", NOPEN, bad);
        return bad != 0;
    }
    kit_start("Scacchi");
    aiuto_tell = help_tips; aiuto_cards = my_cards;
    srand((unsigned)time(NULL) ^ (unsigned)getpid() << 8);
    dice = (unsigned)rand();
    trace = getenv("EEE_TRACE") != NULL;
    chess_start();
    f11 = font("Rubik-Medium", 11);
    for (int i = 0; i < NBTN; i++) { btn[i][0] = pic(BTN[i]); snprintf(s, sizeof s, "%s_f", BTN[i]); btn[i][1] = pic(s); }
    for (int c = 0; c < 2; c++) for (int p = P; p <= KING; p++) {
        snprintf(s, sizeof s, "scacchi_%c%c", "wb"[c], " pnbrqk"[p]); piece[p | c << 3] = pic(s);
        strcat(s, "_s"); small[p | c << 3] = pic(s);
        if (!(mini[p | c << 3] = smaller(piece[p | c << 3], 16, 16))) return 1;
    }
    for (int i = 0; i < 4; i++) for (int m = 0; m < 4; m++) { snprintf(s, sizeof s, "scacchi_robot%d_%d", i, m); face[i][m] = pic(s); }
    static const char *ST[3] = {"", "_h", "_on"};
    for (int i = 0; i < 3; i++) { snprintf(s, sizeof s, "scacchi_carta%s", ST[i]); card[i] = pic(s); snprintf(s, sizeof s, "scacchi_colore%s", ST[i]); strip[i] = pic(s); }
    two = pic("scacchi_due"); panel = pic("scacchi_pannello"); dot = pic("scacchi_punto"); ring = pic("scacchi_presa");
    cursor_pic = pic("scacchi_cursore"); frame_pic = pic("scacchi_cornice"); bg_plain = pic("bg_plain");
    for (int i = 0; i < 3; i++) { snprintf(s, sizeof s, "scacchi_casella%s", ST[i]); tile[i] = pic(s); }
    star[0] = pic("scacchi_stella_0"); star[1] = pic("scacchi_stella_1");
    { SDL_Surface *g = pic("labirinto_stella"); goal_pic = smaller(g, 38, 38); SDL_FreeSurface(g); if (!goal_pic) return 1; }
    SDL_Surface *b = SDL_ConvertSurface(bg_plain, scr->format, 0);
    if (b) { SDL_FreeSurface(bg_plain); bg_plain = b; SDL_SetSurfaceBlendMode(b, SDL_BLENDMODE_NONE); }
    seen = malloc(TTSIZE * sizeof *seen);
    lock = SDL_CreateMutex(); bell = SDL_CreateCond(); answer_event = SDL_RegisterEvents(1);
    SDL_Thread *robot = seen && lock && bell ? SDL_CreateThread(robot_thread, "robot", NULL) : NULL;
    if (!robot) { fprintf(stderr, "no memory\n"); return 1; }
    load(); load_solved(); load_learned(); load_known();
    printf("scacchi ready after %u ms\n", SDL_GetTicks()); fflush(stdout);
    draw();
    for (int on = 1; on; ) {
        SDL_Event ev;
        int again = 0;
        if (SDL_WaitEventTimeout(&ev, fly.on ? 15 : pz_reply ? 60 : 500)) do {
            if (ev.type == answer_event) { answered(ev.user.code, (int)(intptr_t)ev.user.data1); again = 1; continue; }
            switch (ev.type) {
            case SDL_QUIT: on = 0; break;
            case SDL_WINDOWEVENT: again = 1; break;
            case SDL_KEYDOWN: on = key(&ev.key) && on; break;
            case SDL_MOUSEMOTION: {
                int x = ev.motion.x, y = ev.motion.y, h = at(x, y);
                if (dragging && !(ev.motion.state & SDL_BUTTON_LMASK)) { dragging = 0; again = 1; }
                if (dragging == 1 && abs(x - grab.x) + abs(y - grab.y) > 8) { dragging = 2; again = 1; }
                if (h != hover && !dragging) { hover = h; again = 1; }
                break;
            }
            case SDL_MOUSEBUTTONDOWN: {
                if (ev.button.button != SDL_BUTTON_LEFT) break;
                int q = mode == PLAY ? square_at(ev.button.x, ev.button.y) : -1;
                if (q >= 0) {
                    int same = q == from;
                    cur = -1;
                    if (!same) touch(q);
                    if (from == q) { dragging = 1; again_on = same; grab = (SDL_Point){ev.button.x, ev.button.y}; }
                    again = 1;
                    break;
                }
                on = press(at(ev.button.x, ev.button.y)) && on;
                again = on;
                hover = at(ev.button.x, ev.button.y);
                break;
            }
            case SDL_MOUSEBUTTONUP:
                if (ev.button.button != SDL_BUTTON_LEFT || !dragging) break;
                if (dragging == 2) { int q = square_at(ev.button.x, ev.button.y); if (q != from && !try_move(q, 0)) from = -1; }
                else if (again_on) from = -1;            /* a second click on the same piece puts it down */
                dragging = 0; hover = at(ev.button.x, ev.button.y);
                again = 1;
                break;
            }
        } while (on && SDL_PollEvent(&ev));
        if (!on) break;
        if (pz_reply && !fly.on && SDL_TICKS_PASSED(SDL_GetTicks(), pz_at)) { if (op >= 0) opening_answers(); else black_answers(); again = 1; }
        if (again) draw();
        if (mode == PLAY && fly.on) {
            int x0, y0, x1, y1;
            Uint32 t = SDL_GetTicks() - fly.t;
            spot(fly.from, &x0, &y0); spot(fly.to, &x1, &y1);
            if (t >= 260) { fly.on = 0; draw(); }
            else { double k = t / 260.0; k = k * k * (3 - 2 * k); float_piece(fly.q, (int)lround(x0 + (x1 - x0) * k), (int)lround(y0 + (y1 - y0) * k)); }
        } else if (mode == PLAY && dragging == 2 && from >= 0) {
            int x, y;
            SDL_GetMouseState(&x, &y);
            float_piece(NOW->b[from], SDL_max(BX, SDL_min(BX + 7 * SQ, x - 25)), SDL_max(BY, SDL_min(BY + 7 * SQ, y - 25)));
        }
    }
    stop_thinking();
    close_problem(); close_lesson(); close_opening();
    save(1);
    SDL_LockMutex(lock); quitting = 1; SDL_CondSignal(bell); SDL_UnlockMutex(lock);
    SDL_WaitThread(robot, NULL);
    return 0;
}
