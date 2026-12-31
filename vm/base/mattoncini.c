/* Mattoncini: building with toy bricks. Free building with 72 pieces, and models to copy one step at a time, from 6 pieces to about 90.
   Every brick is drawn here from its shape (no pictures): once per size, turn and colour, then kept.
   A piece stands on squares x, y and at height z, counted in plates; a brick is three plates high. */
#include "kit.h"
#include "premi.h"
#include "suoni.h"
#include "comune.h"

#define MAXN 20                                 /* squares along the base */
#define MAXZ 90
#define MAXP 900
#define SX 146                                  /* the building area while building freely */
#define SY 62
#define SW 546
#define SH 410
#define MX 246                                  /* the same area while copying a model */
#define NUNDO 60
#define MARK "EEEMATT1"
#define SKY (-32768)

enum { HOME, FREE, LIST, COPY, OPEN };
enum { K_BACK, K_FREE, K_MODELS, K_CAT, K_PART, K_COLOR, K_TOOL, K_TURN, K_VIEW, K_IN, K_OUT, K_UNDO, K_REDO, K_IDEA, K_WATCH, K_NEW, K_OPEN, K_SAVE, K_FILE, K_PAGE, K_GROUP, K_MODEL, K_NEED, K_HELP, K_MINE, K_LIST, K_RESTART };
enum { PUT, MOVE, PAINT, REMOVE };
enum { BRICK, TILE, SLOPE, RIDGE, CORNER, INVERSE, STEEP, PYRAMID, CURVE, ROUND, CONE, DOME, COLUMN, ARCH, WINDOW, DOOR, FENCE, GLASS, LAMP, STAIRS, FLAG, TABLE, CHAIR, BED, MAN, GIRL, CAT, TREE, FIR, FLOWER, BUSH, WHEELS, EYE, SCREEN, ROTOR };

typedef struct { Uint8 t, x, y, z, r, c; } Piece;
typedef struct { const char *name; Uint8 w, d, h, kind; } Part;
typedef struct { Uint8 step; Piece p; } Step;
typedef struct { const char *name; int level, base, n; const Step *s; } Model;
typedef struct { SDL_Rect r; int kind, arg; } Item;

/* the place in this list is saved in the files: only add at the end */
#define NPART 72
static const Part PART[NPART] = {
    {"Mattone 1×1", 1, 1, 3, BRICK}, {"Mattone 2×1", 2, 1, 3, BRICK}, {"Mattone 3×1", 3, 1, 3, BRICK}, {"Mattone 4×1", 4, 1, 3, BRICK},
    {"Mattone 6×1", 6, 1, 3, BRICK}, {"Mattone 8×1", 8, 1, 3, BRICK}, {"Mattone 2×2", 2, 2, 3, BRICK}, {"Mattone 3×2", 3, 2, 3, BRICK},
    {"Mattone 4×2", 4, 2, 3, BRICK}, {"Mattone 6×2", 6, 2, 3, BRICK}, {"Mattone 8×2", 8, 2, 3, BRICK}, {"Pilastro", 1, 1, 9, BRICK},
    {"Piastra 1×1", 1, 1, 1, BRICK}, {"Piastra 2×1", 2, 1, 1, BRICK}, {"Piastra 4×1", 4, 1, 1, BRICK}, {"Piastra 2×2", 2, 2, 1, BRICK},
    {"Piastra 4×2", 4, 2, 1, BRICK}, {"Piastra 6×2", 6, 2, 1, BRICK}, {"Piastra 4×4", 4, 4, 1, BRICK}, {"Piastra 6×6", 6, 6, 1, BRICK},
    {"Piastra 8×8", 8, 8, 1, BRICK}, {"Liscia 2×1", 2, 1, 1, TILE}, {"Liscia 2×2", 2, 2, 1, TILE}, {"Liscia 4×1", 4, 1, 1, TILE},
    {"Tetto 1", 1, 2, 3, SLOPE}, {"Tetto 2", 2, 2, 3, SLOPE}, {"Tetto 4", 4, 2, 3, SLOPE}, {"Punta del tetto 2", 2, 2, 3, RIDGE},
    {"Punta del tetto 4", 4, 2, 3, RIDGE}, {"Angolo del tetto", 2, 2, 3, CORNER}, {"Tetto rovescio 1", 1, 2, 3, INVERSE}, {"Tetto rovescio 2", 2, 2, 3, INVERSE},
    {"Scivolo 1", 1, 1, 3, STEEP}, {"Scivolo 2", 2, 1, 3, STEEP}, {"Piramide", 2, 2, 4, PYRAMID}, {"Curva", 2, 2, 3, CURVE},
    {"Tondo piccolo", 1, 1, 3, ROUND}, {"Tondo medio", 2, 2, 3, ROUND}, {"Tondo grande", 4, 4, 3, ROUND}, {"Dischetto", 1, 1, 1, ROUND},
    {"Disco", 2, 2, 1, ROUND}, {"Cono piccolo", 1, 1, 3, CONE}, {"Cono grande", 2, 2, 6, CONE}, {"Cupola piccola", 2, 2, 3, DOME},
    {"Cupola grande", 4, 4, 6, DOME}, {"Colonna", 1, 1, 9, COLUMN}, {"Arco 4", 4, 1, 3, ARCH}, {"Arco 6", 6, 1, 6, ARCH},
    {"Finestra", 2, 1, 6, WINDOW}, {"Finestra larga", 4, 1, 6, WINDOW}, {"Porta", 2, 1, 9, DOOR}, {"Staccionata", 4, 1, 3, FENCE},
    {"Vetro 2×1", 2, 1, 3, GLASS}, {"Vetro 4×1", 4, 1, 3, GLASS}, {"Lampione", 1, 1, 9, LAMP}, {"Scala", 2, 3, 3, STAIRS},
    {"Bandiera", 2, 1, 9, FLAG}, {"Tavolo", 2, 2, 3, TABLE}, {"Sedia", 1, 1, 4, CHAIR}, {"Letto", 2, 3, 3, BED},
    {"Omino", 1, 1, 6, MAN}, {"Omina", 1, 1, 6, GIRL}, {"Gatto", 1, 2, 4, CAT}, {"Albero", 2, 2, 9, TREE},
    {"Abete", 2, 2, 10, FIR}, {"Fiore", 1, 1, 3, FLOWER}, {"Cespuglio", 1, 1, 3, BUSH}, {"Ruote grandi", 2, 4, 5, WHEELS},
    {"Ruote piccole", 2, 4, 3, WHEELS}, {"Occhio", 1, 1, 3, EYE}, {"Parabrezza", 2, 1, 3, SCREEN}, {"Elica", 3, 3, 2, ROTOR},
};
static const char *CATNAME[6] = {"Mattoni", "Piastre", "Tetti", "Tondi", "Casa", "Mondo"}, *TOOL[4] = {"Metti", "Sposta", "Colora", "Togli"};
static const Uint8 CATPIC[6] = {6, 15, 25, 37, 50, 60}, CATCOL[6] = {0, 6, 1, 2, 7, 4};
#define NCOL 16
static const Uint32 COL[NCOL] = {0xe23b32, 0xf5892b, 0xffcb2e, 0xa9d13f, 0x36a852, 0x22b5a8, 0x6cc5f0, 0x2469cc, 0x8a4fc4, 0xf48db9, 0xf6f5f2, 0xb0b7bf, 0x666e79, 0x34343d, 0x8f5836, 0xe8d2a0};
static const char *IDEAS[] = {
    "una casa per un drago", "un ponte sopra un fiume", "un castello con due torri", "la tua cameretta", "un animale che non esiste", "un’astronave", "la torre più alta che riesci",
    "uno zoo con tre animali", "un treno lungo lungo", "un parco giochi", "una casa sull’albero", "un robot che ti aiuta a riordinare", "una pista per le macchinine", "un faro sul mare",
    "la tua iniziale, in piedi", "una torta di compleanno", "un labirinto per l’omino", "un tempio con le colonne", "una stazione dei treni", "un’isola del tesoro", "una casa di un colore solo", "un mercato con le bancarelle"};
#include "mattoncini_modelli.h"
#define NMODEL ((int)SDL_arraysize(MODEL))

static const SDL_Color YELLOW = {255, 212, 92, 255};
static SDL_Surface *plain, *out[2], *back[2], *b_undo[2], *b_redo[2], *b_new[2], *b_open[2], *b_save[2], *b_prev[2], *b_next[2], *tick, *ic_tool[4], *ic_turn, *ic_view, *modelpic[64];
static Item items[120];
static int silent, nitems, base_items, hover = -1, mode, mx = -1, my = -1, trace, times;

/* ---------------------------------------------------------------- what the pieces are */
/* is this little box inside the piece full? a, b = square, not turned; q = plate */
static int solid(int t, int a, int b, int q)
{
    const Part *p = &PART[t];
    switch (p->kind) {
    case ARCH: if (a == 0 || a == p->w - 1) return 1; return p->w == 4 ? q >= 1 : q >= (a == 1 || a == p->w - 2 ? 2 : 4);
    case INVERSE: return b == 0 || q >= 2;
    case SLOPE: return b == 0 || q < 2;
    case STAIRS: return q < 3 - b;
    case FLAG: return a == 0 || q >= 5;
    case ROTOR: return q == 1 || (a == 1 && b == 1);
    case CORNER: return (a == 0 && b == 0) || q < 2;
    }
    return 1;
}
/* can something stand on this square of the piece? */
static int stud(int t, int a, int b)
{
    const Part *p = &PART[t];
    switch (p->kind) {
    case BRICK: case ARCH: case INVERSE: case WINDOW: case DOOR: case GLASS: case COLUMN: case EYE: case TABLE: return 1;
    case FENCE: return 0;
    case ROUND: return p->w < 4 || !((a == 0 || a == 3) && (b == 0 || b == 3));
    case SLOPE: case STAIRS: return b == 0;
    case CORNER: return a == 0 && b == 0;
    case CONE: return p->w == 1;
    case WHEELS: return b == 1 || b == 2;
    }
    return 0;
}
static int wide(int t, int r) { return r & 1 ? PART[t].d : PART[t].w; }
static int deep(int t, int r) { return r & 1 ? PART[t].w : PART[t].d; }
/* square (a, b) of the turned piece: which square was it before turning? */
static void unturn(int t, int r, int *a, int *b)
{
    for (int i = r; i > 0; i--) { int w = wide(t, i), x = *a; *a = *b; *b = w - 1 - x; }
}

/* ---------------------------------------------------------------- drawing one piece */
typedef struct { int w, h, ox, oy; Uint32 *c; Sint16 *z; int key; Uint32 col; size_t size; } Sprite;    /* z = height * 64 * 2, last bit = the lamp shines on it */
#define NSPR 2048
static Sprite *spr[NSPR];
static size_t spr_bytes;
static struct { int w, h, ss, turn, id; float hw, ox, oy, pw, pd; float *z; Uint32 *c; Uint16 *f; Uint32 main; } g;
static float mid[3];                            /* a point inside the solid that is being drawn: faces look away from it */
enum { MAINC = 0x1000000, GLASSC = 0x2000000, SHINE = 0x3000000 };
#define TIRE 0x2f2f37
#define SKIN 0xffcf9f
#define HAIR 0x6b4226
#define LEAF 0x3f9e52
#define WOOD 0x9a6238

typedef struct { float x, y, z; } V3;
static void turned(float *x, float *y) { float w = g.pw, d = g.pd; for (int i = 0; i < g.turn; i++) { float t = *x; *x = d - *y; *y = t; t = w; w = d; d = t; } }
static Uint32 scale(Uint32 c, float k) { int r = (int)((c >> 16 & 255) * k), q = (int)((c >> 8 & 255) * k), b = (int)((c & 255) * k); return (Uint32)(SDL_min(r, 255) << 16 | SDL_min(q, 255) << 8 | SDL_min(b, 255)); }
/* a flat convex shape; n = its direction in squares */
static void face_n(int count, const V3 *v, float nx, float ny, float nz, Uint32 col, int id)
{
    float X[32], Y[32], Z[32];
    for (int i = 0; i < g.turn; i++) { float t = nx; nx = -ny; ny = t; }
    if (nx + ny + .8f * nz <= .01f) return;                    /* it looks away from us */
    Uint32 kind = col & 0xff000000, c = kind == MAINC || kind == GLASSC ? g.main : col & 0xffffff;
    float shade = kind == SHINE ? 1 : .77f + .23f * nz + .09f * ny - .12f * nx;
    Uint32 paint = scale(c, shade) | (Uint32)((kind == GLASSC ? 130 : 254) | (.9f * nz + .35f * ny - nx > .05f)) << 24;
    float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
    for (int i = 0; i < count; i++) {
        float x = v[i].x, y = v[i].y;
        turned(&x, &y);
        X[i] = (g.ox + (x - y) * g.hw) * g.ss; Y[i] = (g.oy + (x + y) * g.hw / 2 - v[i].z * g.hw / 2) * g.ss; Z[i] = v[i].z;
        x0 = SDL_min(x0, X[i]); x1 = SDL_max(x1, X[i]); y0 = SDL_min(y0, Y[i]); y1 = SDL_max(y1, Y[i]);
    }
    int gw = g.w * g.ss, gh = g.h * g.ss;
    for (int i = 1; i + 1 < count; i++) {
        float ax = X[0], ay = Y[0], bx = X[i] - ax, by = Y[i] - ay, cx = X[i + 1] - ax, cy = Y[i + 1] - ay, det = bx * cy - by * cx;
        if (fabsf(det) < 1e-4f) continue;
        float kx = ((Z[i] - Z[0]) * cy - (Z[i + 1] - Z[0]) * by) / det, ky = ((Z[i + 1] - Z[0]) * bx - (Z[i] - Z[0]) * cx) / det;
        float lo = SDL_min(ay, SDL_min(Y[i], Y[i + 1])), hi = SDL_max(ay, SDL_max(Y[i], Y[i + 1]));
        for (int y = SDL_max(0, (int)ceilf(lo - .5f)); y < gh && y + .5f <= hi; y++) {
            float p = y + .5f, l = 1e9f, r = -1e9f, ex[3] = {ax, X[i], X[i + 1]}, ey[3] = {ay, Y[i], Y[i + 1]};
            for (int e = 0; e < 3; e++) {
                int q = (e + 1) % 3;
                if ((ey[e] <= p) == (ey[q] <= p)) continue;
                float x = ex[e] + (p - ey[e]) * (ex[q] - ex[e]) / (ey[q] - ey[e]);
                l = SDL_min(l, x); r = SDL_max(r, x);
            }
            int a = SDL_max(0, (int)ceilf(l - .5f)), b = SDL_min(gw, (int)ceilf(r - .5f));
            float z = Z[0] + (a + .5f - ax) * kx + (p - ay) * ky;
            for (int o = y * gw + a; a < b; a++, o++, z += kx) if (z > g.z[o]) { g.z[o] = z; g.c[o] = paint; g.f[o] = (Uint16)id; }
        }
    }
}
static void face(int n, const V3 *v, Uint32 c, int id)
{
    V3 a = {v[1].x - v[0].x, v[1].y - v[0].y, (v[1].z - v[0].z) * .4f}, b = {v[n - 1].x - v[0].x, v[n - 1].y - v[0].y, (v[n - 1].z - v[0].z) * .4f};
    float x = a.y * b.z - a.z * b.y, y = a.z * b.x - a.x * b.z, z = a.x * b.y - a.y * b.x, l = sqrtf(x * x + y * y + z * z);
    if (l < 1e-6f) return;
    if (x * (v[0].x - mid[0]) + y * (v[0].y - mid[1]) + z * (v[0].z - mid[2]) * .4f < 0) l = -l;
    face_n(n, v, x / l, y / l, z / l, c, id ? id : ++g.id);
}
#define F(c, ...) do { V3 v_[] = {__VA_ARGS__}; face((int)SDL_arraysize(v_), v_, c, 0); } while (0)
static void block(float x0, float y0, float z0, float x1, float y1, float z1, Uint32 c)
{
    mid[0] = (x0 + x1) / 2; mid[1] = (y0 + y1) / 2; mid[2] = (z0 + z1) / 2;
    F(c, {x0, y0, z1}, {x1, y0, z1}, {x1, y1, z1}, {x0, y1, z1});
    F(c, {x0, y1, z0}, {x1, y1, z0}, {x1, y1, z1}, {x0, y1, z1});
    F(c, {x0, y0, z0}, {x1, y0, z0}, {x1, y0, z1}, {x0, y0, z1});
    F(c, {x1, y0, z0}, {x1, y1, z0}, {x1, y1, z1}, {x1, y0, z1});
    F(c, {x0, y0, z0}, {x0, y1, z0}, {x0, y1, z1}, {x0, y0, z1});
}
/* a shape seen from the side (y, z), as long as the piece; soft = its slanted sides are one bent surface */
static void profile(float x0, float x1, int n, const float (*p)[2], Uint32 c, int soft)
{
    V3 a[32], b[32];
    float sy = 0, sz = 0;
    int id = soft ? ++g.id : 0;
    for (int i = 0; i < n; i++) { a[i] = (V3){x0, p[i][0], p[i][1]}; b[i] = (V3){x1, p[i][0], p[i][1]}; sy += p[i][0]; sz += p[i][1]; }
    mid[0] = (x0 + x1) / 2; mid[1] = sy / n; mid[2] = sz / n;
    face(n, a, c, 0); face(n, b, c, 0);
    for (int i = 0; i < n; i++) { int j = (i + 1) % n; V3 q[4] = {a[i], a[j], b[j], b[i]}; face(4, q, c, soft && p[i][0] > 0 && p[j][1] > 0 && p[j][0] > 0 ? id : 0); }
}
/* a round shape around an upright line: radius and height, from the bottom up */
static void lathe(float x, float y, int n, const float (*p)[2], Uint32 c)
{
    int seg = p[0][0] * g.hw > 9 ? 32 : 18, id = ++g.id;
    float C[33], S[33];
    for (int i = 0; i <= seg; i++) { C[i] = cosf(i * 6.2831853f / seg); S[i] = sinf(i * 6.2831853f / seg); }
    for (int k = 0; k + 1 < n; k++) {
        float r0 = p[k][0], r1 = p[k + 1][0], z0 = p[k][1], z1 = p[k + 1][1], up = r0 - r1, side = (z1 - z0) * .4f, l = sqrtf(up * up + side * side);
        if (l < 1e-6f) continue;
        for (int i = 0; i < seg; i++) {
            V3 v[4] = {{x + r0 * C[i], y + r0 * S[i], z0}, {x + r0 * C[i + 1], y + r0 * S[i + 1], z0}, {x + r1 * C[i + 1], y + r1 * S[i + 1], z1}, {x + r1 * C[i], y + r1 * S[i], z1}};
            face_n(4, v, (C[i] + C[i + 1]) / 2 * side / l, (S[i] + S[i + 1]) / 2 * side / l, up / l, c, id);
        }
    }
    if (p[n - 1][0] > .01f) { V3 v[32]; for (int i = 0; i < seg; i++) v[i] = (V3){x + p[n - 1][0] * C[i], y + p[n - 1][0] * S[i], p[n - 1][1]}; face_n(seg, v, 0, 0, 1, c, ++g.id); }
}
static void tube(float x, float y, float z0, float z1, float r0, float r1, Uint32 c) { lathe(x, y, 2, (float[2][2]){{r0, z0}, {r1, z1}}, c); }
static void ball(float x, float y, float z, float r, float rz, Uint32 c)       /* rz in plates */
{
    float p[13][2];
    for (int i = 0; i < 13; i++) { float a = (i - 6) * 3.14159265f / 12; p[i][0] = r * cosf(a); p[i][1] = z + rz * sinf(a); }
    lathe(x, y, 13, p, c);
}
/* a round spot on the front (dir 1) or on the back (dir -1), looking along y */
static void spot(float x, float y, float z, float r, int dir, Uint32 c)
{
    V3 v[20];
    for (int i = 0; i < 20; i++) v[i] = (V3){x + r * cosf(i * .3141593f), y, z + r * sinf(i * .3141593f) * 2.5f};
    face_n(20, v, 0, (float)dir, 0, c, ++g.id);
}
static void wheel(float x, float z, float r, float y0, float y1)
{
    int id = ++g.id;
    for (int i = 0; i < 24; i++) {
        float a = i * .261799f, b = a + .261799f, m = a + .1309f;
        V3 v[4] = {{x + r * cosf(a), y0, z + r * sinf(a) * 2.5f}, {x + r * cosf(b), y0, z + r * sinf(b) * 2.5f}, {x + r * cosf(b), y1, z + r * sinf(b) * 2.5f}, {x + r * cosf(a), y1, z + r * sinf(a) * 2.5f}};
        face_n(4, v, cosf(m), 0, sinf(m), TIRE, id);
    }
    spot(x, y1, z, r, 1, TIRE); spot(x, y0, z, r, -1, TIRE);
    spot(x, y1 + .02f, z, r * .56f, 1, 0xd7dbe2); spot(x, y0 - .02f, z, r * .56f, -1, 0xd7dbe2);
    spot(x, y1 + .04f, z, r * .2f, 1, 0x8d939e); spot(x, y0 - .04f, z, r * .2f, -1, 0x8d939e);
}
static void studs(int t, float z, Uint32 c) { for (int b = 0; b < PART[t].d; b++) for (int a = 0; a < PART[t].w; a++) if (stud(t, a, b)) tube(a + .5f, b + .5f, z, z + .5f, .3f, .3f, c); }

static void shape(int t)
{
    const Part *p = &PART[t];
    const float w = p->w, d = p->d, h = p->h, r = w / 2;
    const Uint32 c = MAINC;
    switch (p->kind) {
    case BRICK: case TILE: block(0, 0, 0, w, d, h, c); studs(t, h, c); break;
    case GLASS: block(0, 0, 0, w, d, h, GLASSC); studs(t, h, GLASSC); break;
    case SLOPE: profile(0, w, 5, (const float[][2]){{0, 0}, {0, 3}, {1, 3}, {2, .6f}, {2, 0}}, c, 0); studs(t, h, c); break;
    case RIDGE: profile(0, w, 5, (const float[][2]){{0, 0}, {0, .6f}, {1, 3}, {2, .6f}, {2, 0}}, c, 0); break;
    case INVERSE: profile(0, w, 5, (const float[][2]){{0, 0}, {0, 3}, {2, 3}, {2, 2.4f}, {1, 0}}, c, 0); studs(t, h, c); break;
    case STEEP: profile(0, w, 5, (const float[][2]){{0, 0}, {0, 3}, {.3f, 3}, {1, .5f}, {1, 0}}, c, 0); break;
    case SCREEN: profile(0, w, 5, (const float[][2]){{0, 0}, {0, 3}, {.3f, 3}, {1, .5f}, {1, 0}}, GLASSC, 0); break;
    case CURVE: {
        float q[12][2] = {{0, 0}, {0, 3}};
        for (int i = 0; i < 9; i++) { q[i + 2][0] = .3f + 1.7f * sinf(i * .19635f); q[i + 2][1] = .5f + 2.5f * cosf(i * .19635f); }
        q[11][0] = 2; q[11][1] = 0;
        profile(0, w, 12, (const float (*)[2])q, c, 1); break; }
    case CORNER:
        mid[0] = mid[1] = .8f; mid[2] = .5f;
        F(c, {0, 0, 3}, {1, 0, 3}, {1, 1, 3}, {0, 1, 3});
        F(c, {0, 1, 3}, {1, 1, 3}, {2, 2, .6f}, {0, 2, .6f}); F(c, {1, 0, 3}, {1, 1, 3}, {2, 2, .6f}, {2, 0, .6f});
        F(c, {0, 2, 0}, {2, 2, 0}, {2, 2, .6f}, {0, 2, .6f}); F(c, {2, 0, 0}, {2, 2, 0}, {2, 2, .6f}, {2, 0, .6f});
        F(c, {0, 0, 0}, {0, 0, 3}, {0, 1, 3}, {0, 2, .6f}, {0, 2, 0}); F(c, {0, 0, 0}, {0, 0, 3}, {1, 0, 3}, {2, 0, .6f}, {2, 0, 0});
        studs(t, h, c); break;
    case PYRAMID:
        block(0, 0, 0, 2, 2, .6f, c); mid[0] = mid[1] = 1; mid[2] = .7f;
        F(c, {0, 0, .6f}, {2, 0, .6f}, {1, 1, 4}); F(c, {2, 0, .6f}, {2, 2, .6f}, {1, 1, 4}); F(c, {2, 2, .6f}, {0, 2, .6f}, {1, 1, 4}); F(c, {0, 2, .6f}, {0, 0, .6f}, {1, 1, 4}); break;
    case ROUND: tube(r, r, 0, h, r - .03f, r - .03f, c); studs(t, h, c); break;
    case CONE: if (w < 2) { tube(r, r, 0, h, .47f, .3f, c); studs(t, h, c); } else { tube(1, 1, 0, .6f, .97f, .97f, c); lathe(1, 1, 3, (const float[][2]){{.92f, .6f}, {.1f, 5.7f}, {.02f, 6}}, c); } break;
    case DOME: {
        float q[14][2] = {{r - .03f, 0}};
        for (int i = 0; i < 13; i++) { q[i + 1][0] = (r - .03f) * cosf(i * .1309f); q[i + 1][1] = h * .1f + h * .9f * sinf(i * .1309f); }
        lathe(r, r, 14, (const float (*)[2])q, c); break; }
    case COLUMN: block(0, 0, 0, 1, 1, .8f, c); for (int i = 0; i < 8; i++) tube(.5f + .28f * cosf(i * .7854f + .39f), .5f + .28f * sinf(i * .7854f + .39f), .8f, 8.2f, .12f, .12f, c); tube(.5f, .5f, .8f, 8.2f, .32f, .32f, c); block(0, 0, 8.2f, 1, 1, 9, c); studs(t, h, c); break;
    case ARCH: {
        const int n = 16;
        const float x0 = 1, open = w - 2;
        mid[0] = w / 2; mid[1] = .5f; mid[2] = h * .8f;
        F(c, {0, 0, h}, {w, 0, h}, {w, 1, h}, {0, 1, h});
        F(c, {w, 0, 0}, {w, 1, 0}, {w, 1, h}, {w, 0, h}); F(c, {0, 0, 0}, {0, 1, 0}, {0, 1, h}, {0, 0, h});
        int front = ++g.id, rear = ++g.id, under = ++g.id;
        for (int s = 0; s < 2; s++) {
            V3 a[4] = {{0, (float)s, 0}, {1, (float)s, 0}, {1, (float)s, h}, {0, (float)s, h}}, b[4] = {{w - 1, (float)s, 0}, {w, (float)s, 0}, {w, (float)s, h}, {w - 1, (float)s, h}};
            face_n(4, a, 0, s ? 1 : -1, 0, c, s ? front : rear); face_n(4, b, 0, s ? 1 : -1, 0, c, s ? front : rear);
        }
        for (int i = 0; i < n; i++) {
            float u = -cosf(i * 3.14159265f / n), v = -cosf((i + 1) * 3.14159265f / n), xa = x0 + open * (u + 1) / 2, xb = x0 + open * (v + 1) / 2, za = (h - 1) * sqrtf(SDL_max(0, 1 - u * u)), zb = (h - 1) * sqrtf(SDL_max(0, 1 - v * v));
            for (int s = 0; s < 2; s++) { V3 q[4] = {{xa, (float)s, za}, {xb, (float)s, zb}, {xb, (float)s, h}, {xa, (float)s, h}}; face_n(4, q, 0, s ? 1 : -1, 0, c, s ? front : rear); }
            V3 q[4] = {{xa, 0, za}, {xb, 0, zb}, {xb, 1, zb}, {xa, 1, za}};
            float m = (u + v) / 2;
            face_n(4, q, -m, 0, -sqrtf(1 - m * m) * .8f, c, under);
        }
        studs(t, h, c); break; }
    case WINDOW:
        block(0, 0, 0, w, 1, .7f, c); block(0, 0, 0, .22f, 1, h, c); block(w - .22f, 0, 0, w, 1, h, c); block(0, 0, h - .7f, w, 1, h, c);
        block(.2f, .45f, .7f, w - .2f, .5f, h - .7f, 0xb8e6fb);
        for (int i = 1; i < w; i++) block(i - .06f, .4f, .7f, i + .06f, .6f, h - .7f, c);
        block(.2f, .4f, h / 2 - .15f, w - .2f, .6f, h / 2 + .15f, c); studs(t, h, c); break;
    case DOOR:
        block(0, 0, 0, .2f, 1, h, 0xf6f5f2); block(1.8f, 0, 0, 2, 1, h, 0xf6f5f2); block(0, 0, h - .6f, 2, 1, h, 0xf6f5f2);
        block(.2f, .35f, 0, 1.8f, .6f, h - .6f, c);
        block(.45f, .5f, 4.8f, 1.55f, .66f, 7.6f, 0xb8e6fb); block(.45f, .3f, 4.8f, 1.55f, .5f, 7.6f, 0xb8e6fb); block(.45f, .5f, 1, 1.55f, .66f, 3.7f, c); block(.45f, .3f, 1, 1.55f, .5f, 3.7f, c);
        ball(1.6f, .7f, 4.2f, .09f, .22f, 0xffcb2e); ball(1.6f, .25f, 4.2f, .09f, .22f, 0xffcb2e); studs(t, h, 0xf6f5f2); break;
    case FENCE: for (int i = 0; i < 8; i++) { float x = .1f + i * .5f; block(x, .38f, 0, x + .3f, .62f, 2.5f, c); mid[0] = x + .15f; mid[1] = .5f; mid[2] = 2.4f; F(c, {x, .62f, 2.5f}, {x + .3f, .62f, 2.5f}, {x + .15f, .62f, 3}); F(c, {x + .3f, .38f, 2.5f}, {x + .3f, .62f, 2.5f}, {x + .15f, .62f, 3}, {x + .15f, .38f, 3}); F(c, {x, .38f, 2.5f}, {x, .62f, 2.5f}, {x + .15f, .62f, 3}, {x + .15f, .38f, 3}); }
        block(0, .3f, .6f, 4, .7f, 1, c); block(0, .3f, 1.7f, 4, .7f, 2.1f, c); break;
    case LAMP: tube(.5f, .5f, 0, .6f, .42f, .3f, c); tube(.5f, .5f, .6f, 6.4f, .1f, .1f, c); tube(.5f, .5f, 6.2f, 6.6f, .2f, .3f, c); tube(.5f, .5f, 6.6f, 8.2f, .27f, .34f, SHINE | 0xffe48a); lathe(.5f, .5f, 3, (const float[][2]){{.42f, 8.2f}, {.1f, 8.8f}, {.02f, 9}}, c); break;
    case STAIRS: block(0, 0, 0, 2, 1, 3, c); block(0, 1, 0, 2, 2, 2, c); block(0, 2, 0, 2, 3, 1, c); studs(t, h, c); break;
    case FLAG: {
        tube(.5f, .5f, 0, .6f, .42f, .3f, 0xd7dbe2); tube(.5f, .5f, .6f, 8.7f, .08f, .08f, 0xd7dbe2); ball(.5f, .5f, 8.7f, .13f, .3f, 0xffcb2e);
        int a = ++g.id, b = ++g.id;
        for (int i = 0; i < 10; i++) {
            float x = .58f + i * .14f, e = x + .14f, y = .5f + .13f * sinf(i * .75f) * SDL_min(1, i / 3.f), z = .5f + .13f * sinf((i + 1) * .75f) * SDL_min(1, (i + 1) / 3.f), k = (z - y) / .14f, l = sqrtf(1 + k * k);
            V3 v[4] = {{x, y, 5.2f}, {e, z, 5.2f}, {e, z, 8.4f}, {x, y, 8.4f}};
            face_n(4, v, -k / l, 1 / l, 0, c, a); face_n(4, v, k / l, -1 / l, 0, c, b);
        }
        break; }
    case TABLE: for (int i = 0; i < 4; i++) { float x = i & 1 ? 1.6f : .15f, y = i & 2 ? 1.6f : .15f; block(x, y, 0, x + .25f, y + .25f, 2.2f, c); } block(0, 0, 2.2f, 2, 2, 3, c); studs(t, h, c); break;
    case CHAIR: for (int i = 0; i < 4; i++) { float x = i & 1 ? .75f : .1f, y = i & 2 ? .75f : .1f; block(x, y, 0, x + .15f, y + .15f, 1.5f, c); } block(.05f, .05f, 1.5f, .95f, .95f, 2, c); block(.05f, .05f, 2, .95f, .2f, 4, c); break;
    case BED: block(0, 0, 0, 2, .2f, 3, WOOD); block(0, 2.8f, 0, 2, 3, 1.8f, WOOD); block(.05f, .2f, .3f, 1.95f, 2.8f, 1.2f, 0xf6f5f2); block(0, 1, .5f, 2, 2.8f, 1.5f, c); block(.3f, .3f, 1.2f, 1.7f, .85f, 1.7f, 0xffffff); break;
    case MAN: case GIRL:
        if (p->kind == MAN) { tube(.34f, .5f, 0, 1.4f, .15f, .15f, 0x3f4a73); tube(.66f, .5f, 0, 1.4f, .15f, .15f, 0x3f4a73); lathe(.5f, .5f, 3, (const float[][2]){{.36f, 1.1f}, {.34f, 2.2f}, {.24f, 3.7f}}, c); }
        else { tube(.38f, .5f, 0, 1.2f, .1f, .1f, SKIN); tube(.62f, .5f, 0, 1.2f, .1f, .1f, SKIN); lathe(.5f, .5f, 3, (const float[][2]){{.45f, .9f}, {.27f, 2.6f}, {.23f, 3.7f}}, c); }
        ball(.12f, .5f, 2.5f, .1f, .25f, SKIN); ball(.88f, .5f, 2.5f, .1f, .25f, SKIN); tube(.12f, .5f, 2.6f, 3.3f, .1f, .1f, c); tube(.88f, .5f, 2.6f, 3.3f, .1f, .1f, c);
        ball(.5f, .5f, 4.6f, .36f, .95f, SKIN); ball(.5f, .45f, 4.95f, .38f, .98f, HAIR);
        if (p->kind == GIRL) { ball(.17f, .36f, 4.1f, .13f, .7f, HAIR); ball(.83f, .36f, 4.1f, .13f, .7f, HAIR); ball(.5f, .26f, 4.2f, .24f, .9f, HAIR); }
        ball(.36f, .82f, 4.45f, .05f, .16f, 0x2a1148); ball(.64f, .82f, 4.45f, .05f, .16f, 0x2a1148); break;
    case CAT:
        for (int i = 0; i < 4; i++) tube(i & 1 ? .68f : .32f, i & 2 ? 1.35f : .5f, 0, 1.2f, .1f, .1f, c);
        for (int i = 0; i < 6; i++) ball(.5f, .45f + i * .18f, 1.6f, .3f, .75f, c);
        for (int i = 0; i < 6; i++) ball(.5f + .02f * i, .2f - .02f * i, 1.8f + i * .36f, .08f, .22f, c);
        ball(.5f, 1.55f, 2.6f, .34f, .85f, c); tube(.3f, 1.5f, 3.1f, 4, .12f, .01f, c); tube(.7f, 1.5f, 3.1f, 4, .12f, .01f, c);
        ball(.37f, 1.85f, 2.75f, .055f, .17f, 0x2a1148); ball(.63f, 1.85f, 2.75f, .055f, .17f, 0x2a1148); ball(.5f, 1.89f, 2.4f, .045f, .1f, 0xf07a90); break;
    case TREE: tube(1, 1, 0, 4, .24f, .17f, WOOD); ball(.72f, 1.2f, 5, .62f, 1.6f, c); ball(1.3f, .75f, 5.1f, .62f, 1.6f, c); ball(1.22f, 1.25f, 5.3f, .6f, 1.5f, c); ball(1, 1, 7, .68f, 1.9f, c); break;
    case FIR: tube(1, 1, 0, 2, .2f, .2f, WOOD); tube(1, 1, 1.6f, 5.2f, .95f, .3f, c); tube(1, 1, 4, 7.6f, .75f, .2f, c); tube(1, 1, 6.4f, 10, .54f, .01f, c); break;
    case FLOWER: tube(.5f, .5f, 0, 2, .06f, .06f, LEAF); ball(.32f, .55f, .7f, .16f, .2f, LEAF); ball(.68f, .5f, .9f, .16f, .2f, LEAF); for (int i = 0; i < 5; i++) ball(.5f + .25f * cosf(i * 1.2566f), .5f + .25f * sinf(i * 1.2566f), 2.2f, .19f, .3f, c); ball(.5f, .5f, 2.5f, .15f, .35f, 0xffd45c); break;
    case BUSH: ball(.36f, .62f, 1, .34f, 1, c); ball(.66f, .4f, 1.1f, .33f, 1, c); ball(.6f, .66f, 1.2f, .32f, 1, c); ball(.48f, .48f, 1.9f, .32f, 1, c); break;
    case WHEELS: {
        float k = h == 5 ? 1 : .6f, cz = k * 2.5f;
        block(0, 1, h == 5 ? 1.5f : 1, 2, 3, h, c); wheel(1, cz, k, .12f, .92f); wheel(1, cz, k, 3.08f, 3.88f); studs(t, h, c); break; }
    case EYE: block(0, 0, 0, 1, 1, 3, c); spot(.5f, 1.02f, 1.5f, .4f, 1, 0xffffff); spot(.5f, 1.04f, 1.4f, .22f, 1, 0x26262e); spot(.43f, 1.06f, 1.8f, .08f, 1, 0xffffff); studs(t, h, c); break;
    case ROTOR: tube(1.5f, 1.5f, 0, 1.2f, .3f, .3f, 0x8d939e); block(0, 1.32f, 1.2f, 3, 1.68f, 1.5f, c); block(1.32f, 0, 1.2f, 1.68f, 3, 1.5f, c); ball(1.5f, 1.5f, 1.5f, .26f, .5f, 0xd7dbe2); break;
    }
}

/* the picture of a piece, turned "turn" times as we see it, hw = half the width of a square. t = NPART: a square of the base */
static void render(Sprite *s, int t, int turn, Uint32 colour, int hw)
{
    memset(&g, 0, sizeof g);
    g.pw = t < NPART ? PART[t].w : 1; g.pd = t < NPART ? PART[t].d : 1;
    float h = t < NPART ? PART[t].h : 0;
    g.turn = turn; g.hw = (float)hw; g.main = colour;
    float vw = turn & 1 ? g.pd : g.pw, vd = turn & 1 ? g.pw : g.pd;
    g.w = (int)((vw + vd) * hw) + 4; g.h = (int)((vw + vd + h + .6f) * hw / 2) + 5;
    g.ox = vd * hw + 2; g.oy = ceilf((h + .6f) * hw / 2) + 2;
    g.ss = g.w * g.h > 30000 ? 2 : 3;
    int S = g.ss, gw = g.w * S, n = gw * g.h * S;
    g.z = malloc((size_t)n * sizeof *g.z); g.c = calloc((size_t)n, sizeof *g.c); g.f = calloc((size_t)n, sizeof *g.f);
    s->w = g.w; s->h = g.h; s->ox = (int)g.ox; s->oy = (int)g.oy;
    s->size = (size_t)(g.w * g.h) * 6;
    s->c = calloc((size_t)(g.w * g.h), 4); s->z = calloc((size_t)(g.w * g.h), 2);
    if (!g.z || !g.c || !g.f || !s->c || !s->z) { fprintf(stderr, "no memory\n"); exit(1); }
    for (int i = 0; i < n; i++) g.z[i] = -99;
    if (t < NPART) shape(t);
    else { block(-.02f, -.02f, -.1f, 1.02f, 1.02f, 0, MAINC); tube(.5f, .5f, 0, .5f, .3f, .3f, MAINC); }
    int lum = (int)((colour >> 16 & 255) * 3 + (colour >> 8 & 255) * 6 + (colour & 255)) / 10;
    for (int y = 0; y < g.h; y++) for (int x = 0; x < g.w; x++) {
        unsigned a = 0, r = 0, q = 0, b = 0, k = 0, lit = 0;
        float z = 0;
        for (int v = 0; v < S; v++) for (int u = 0; u < S; u++) {
            int X = x * S + u, Y = y * S + v, o = Y * gw + X, f = g.f[o];
            if (!f) continue;
            Uint32 c = g.c[o];
            int rgbv = (int)(c & 0xffffff);
            /* a fine line where two faces meet */
            int l = X ? g.f[o - 1] : 0, e = X < gw - 1 ? g.f[o + 1] : 0, n2 = Y ? g.f[o - gw] : 0, w2 = Y < g.h * S - 1 ? g.f[o + gw] : 0;
            if (t == NPART) l = n2 = f, e = e ? e : f, w2 = w2 ? w2 : f;
            if (!l || !e || !n2 || !w2) rgbv = (int)(lum < 70 ? (mix((Uint32)rgbv, 0xffffff, 45) & 0xffffff) : scale((Uint32)rgbv, .6f));
            else if (e != f || w2 != f) rgbv = (int)(lum < 70 ? (mix((Uint32)rgbv, 0xffffff, 40) & 0xffffff) : scale((Uint32)rgbv, t == NPART ? .84f : .74f));
            k++; a += c >> 24 & 254; lit += c >> 24 & 1; z += g.z[o];
            r += (unsigned)rgbv >> 16; q += (unsigned)rgbv >> 8 & 255; b += (unsigned)rgbv & 255;
        }
        if (!k) continue;
        int o = y * g.w + x;
        a = a * 255 / 254 / (unsigned)(S * S);
        s->c[o] = (Uint32)SDL_min(a, 255u) << 24 | (r / k) << 16 | (q / k) << 8 | (b / k);
        s->z[o] = (Sint16)(((int)floorf(z / k * 64 + .5f)) * 2 + (lit * 2 > k));
    }
    free(g.z); free(g.c); free(g.f);
}
static void forget_sprites(void)
{
    for (int i = 0; i < NSPR; i++) if (spr[i]) { free(spr[i]->c); free(spr[i]->z); free(spr[i]); spr[i] = NULL; }
    spr_bytes = 0;
}
static Sprite *sprite(int t, int turn, Uint32 colour, int hw)
{
    int key = t << 10 | turn << 8 | hw;
    unsigned i = ((unsigned)key * 2654435761u ^ colour * 40503u) >> 7 & (NSPR - 1), tries = 0;
    while (spr[i] && (spr[i]->key != key || spr[i]->col != colour)) { i = (i + 1) & (NSPR - 1); if (++tries > NSPR - 8) { fprintf(stderr, "too many pictures\n"); exit(1); } }
    if (!spr[i]) {
        spr[i] = calloc(1, sizeof **spr);
        if (!spr[i]) { fprintf(stderr, "no memory\n"); exit(1); }
        render(spr[i], t, turn, colour, hw);
        spr[i]->key = key; spr[i]->col = colour; spr_bytes += spr[i]->size;
    }
    return spr[i];
}
static int count_sprites(void) { int n = 0; for (int i = 0; i < NSPR; i++) n += !!spr[i]; return n; }

/* ---------------------------------------------------------------- a building */
typedef struct {
    int n, N, base;                             /* pieces, squares along the base, its colour */
    Piece p[MAXP];
} Build;
static Uint16 occ[MAXZ][MAXN][MAXN];            /* which piece is where (number + 1), for the building on the table */
static int occ_top;

static void fill(Uint16 o[MAXZ][MAXN][MAXN], const Piece *p, int id)
{
    int w = wide(p->t, p->r), d = deep(p->t, p->r);
    for (int b = 0; b < d; b++) for (int a = 0; a < w; a++) { int u = a, v = b; unturn(p->t, p->r, &u, &v); for (int q = 0; q < PART[p->t].h; q++) if (solid(p->t, u, v, q)) o[p->z + q][p->y + b][p->x + a] = (Uint16)id; }
}
static void refill(const Build *b)
{
    memset(occ, 0, sizeof occ);
    occ_top = 0;
    for (int i = 0; i < b->n; i++) { fill(occ, &b->p[i], i + 1); occ_top = SDL_max(occ_top, b->p[i].z + PART[b->p[i].t].h); }
}
static int is_free(const Piece *p, int x, int y, int z, int N)
{
    int w = wide(p->t, p->r), d = deep(p->t, p->r), h = PART[p->t].h;
    if (x < 0 || y < 0 || z < 0 || x + w > N || y + d > N || z + h > MAXZ) return 0;
    for (int b = 0; b < d; b++) for (int a = 0; a < w; a++) { int u = a, v = b; unturn(p->t, p->r, &u, &v); for (int q = 0; q < h; q++) if (occ[z + q][y + b][x + a] && solid(p->t, u, v, q)) return 0; }
    return 1;
}
/* do at least one knob and one hole meet? */
static int is_held(const Build *bd, const Piece *p, int x, int y, int z)
{
    int w = wide(p->t, p->r), d = deep(p->t, p->r), h = PART[p->t].h;
    for (int b = 0; b < d; b++) for (int a = 0; a < w; a++) {
        int u = a, v = b, id;
        unturn(p->t, p->r, &u, &v);
        if (solid(p->t, u, v, 0)) {
            if (z == 0) return 1;
            if ((id = occ[z - 1][y + b][x + a])) {
                const Piece *o = &bd->p[id - 1];
                int m = x + a - o->x, n = y + b - o->y;
                unturn(o->t, o->r, &m, &n);
                if (o->z + PART[o->t].h == z && stud(o->t, m, n)) return 1;
            }
        }
        if (stud(p->t, u, v) && z + h < MAXZ && (id = occ[z + h][y + b][x + a]) && bd->p[id - 1].z == z + h) return 1;
    }
    return 0;
}

/* does it lie across at least two pieces, like a roof on two walls? */
static int is_bridge(const Build *bd, const Piece *p, int x, int y, int z)
{
    int w = wide(p->t, p->r), d = deep(p->t, p->r), one = 0;
    if (!z) return 0;
    for (int b = 0; b < d; b++) for (int a = 0; a < w; a++) {
        int u = a, v = b, id = occ[z - 1][y + b][x + a];
        unturn(p->t, p->r, &u, &v);
        if (!id || id == one || !solid(p->t, u, v, 0)) continue;
        const Piece *o = &bd->p[id - 1];
        int m = x + a - o->x, n = y + b - o->y;
        unturn(o->t, o->r, &m, &n);
        if (o->z + PART[o->t].h != z || !stud(o->t, m, n)) continue;
        if (one) return 1;
        one = id;
    }
    return 0;
}

/* ---------------------------------------------------------------- the picture of a building */
typedef struct {
    int w, h, hw, view, ox, oy, N;
    Uint32 *c; Sint16 *z; Uint16 *id;           /* colour, height and piece of every point */
    Uint32 *gc; Sint16 *gz;                     /* the same for the empty base */
    Uint8 *lit;
} Scene;
static Scene S, T;                              /* the table; pictures of other buildings */
static Uint16 vocc[MAXZ][MAXN][MAXN];           /* occ, turned as we see it */
static int order[MAXP], norder, skip = -1, fresh_from = -1;    /* fresh_from: older pieces are drawn pale */

static void scene_size(Scene *s, int w, int h)
{
    if (s->w == w && s->h == h) return;
    size_t n = (size_t)(w * h);
    free(s->c); free(s->z); free(s->id); free(s->gc); free(s->gz);
    s->w = w; s->h = h;
    s->c = malloc(n * 4); s->z = malloc(n * 2); s->id = malloc(n * 2); s->gc = malloc(n * 4); s->gz = malloc(n * 2);
    if (!s->c || !s->z || !s->id || !s->gc || !s->gz) { fprintf(stderr, "no memory\n"); exit(1); }
}
/* a rectangle of squares as we see it */
static void seen(int view, int N, int *x, int *y, int w, int d) { for (int i = 0; i < view; i++) { int t = *x; *x = N - *y - d; *y = t; t = w; w = d; d = t; } }
static void unseen(int view, int N, int *x, int *y, int w, int d) { for (int i = 0; i < view; i++) { int t = *y; *y = N - *x - w; *x = t; t = w; w = d; d = t; } }
static void at_screen(const Scene *s, const Piece *p, int *px, int *py)
{
    int x = p->x, y = p->y;
    seen(s->view, s->N, &x, &y, wide(p->t, p->r), deep(p->t, p->r));
    *px = s->ox + (x - y) * s->hw; *py = s->oy + (x + y - p->z) * s->hw / 2;
}
static void stamp(Scene *s, const Sprite *q, int px, int py, int z, int id, SDL_Rect clip, int pale, Uint32 *c, Sint16 *zb)
{
    int x0 = px - q->ox, y0 = py - q->oy, a0 = SDL_max(clip.x, x0), a1 = SDL_min(clip.x + clip.w, x0 + q->w), up = z * 128;
    for (int y = SDL_max(clip.y, y0); y < SDL_min(clip.y + clip.h, y0 + q->h); y++) {
        const Uint32 *f = q->c + (y - y0) * q->w - x0;
        const Sint16 *fz = q->z + (y - y0) * q->w - x0;
        int o = y * s->w;
        for (int x = a0; x < a1; x++) {
            Uint32 v = f[x];
            if (!v) continue;
            int d = fz[x] + up;
            if (d < zb[o + x] - 60) continue;              /* half a plate of tolerance: the drawing order is almost always right */
            if (pale) v = (v & 0xff000000) | (mix(v & 0xffffff, 0xf3effa, 150) & 0xffffff);
            c[o + x] = v >> 24 == 255 ? v : mix(c[o + x], v & 0xffffff, SDL_min(255u, (v >> 24) * 5 / 4));
            if (v >> 24 > 90) { zb[o + x] = (Sint16)d; if (id >= 0) s->id[o + x] = (Uint16)id; }
        }
    }
}
/* the base, and what is behind it: the sky, or the purple of the program (sky = 0, its corner on the window) */
static void ground(Scene *s, Uint32 colour, int sky, int wx, int wy)
{
    for (int y = 0; y < s->h; y++) {
        Uint32 *o = s->gc + y * s->w;
        Uint32 c = mix(0x7cc7f7, 0xe3f5ff, (unsigned)(y * 255 / s->h));
        if (sky == 1) for (int x = 0; x < s->w; x++) o[x] = c;
        else if (sky == 2) for (int x = 0; x < s->w; x++) o[x] = 0xff000000 | 0xf3effa;
        else memcpy(o, (Uint8 *)plain->pixels + (wy + y) * plain->pitch + wx * 4, (size_t)s->w * 4);
        for (int x = 0; x < s->w; x++) s->gz[y * s->w + x] = SKY;
    }
    if (sky != 2) {                                                                    /* the two sides of the base */
        int w = s->N * s->hw, e = SDL_max(3, s->hw / 2);
        for (int x = -w; x < w; x++) for (int v = 0; v < e; v++) {
            int px = s->ox + x, py = s->oy + s->N * s->hw - (abs(x) + (x >= 0)) / 2 + v;
            if (px >= 0 && py >= 0 && px < s->w && py < s->h) { s->gc[py * s->w + px] = 0xff000000 | scale(colour, x < 0 ? .72f : .58f); s->gz[py * s->w + px] = -127; }
        }
    }
    Sprite *q = sprite(NPART, 0, colour, s->hw);
    for (int k = 0; k < 2 * s->N - 1; k++) for (int x = SDL_max(0, k - s->N + 1); x <= SDL_min(k, s->N - 1); x++) stamp(s, q, s->ox + (2 * x - k) * s->hw, s->oy + k * s->hw / 2, 0, -1, (SDL_Rect){0, 0, s->w, s->h}, 0, s->gc, s->gz);
}
/* from the back to the front. Pieces are boxes: one is behind when a flat cut leaves it on the far side */
static void sort_pieces(const Scene *s, const Build *b)
{
    static struct { Sint16 a[6], x0, x1, y0, y1; } v[MAXP];
    static Uint16 before[MAXP];
    static int queue[MAXP];
    int n = b->n, m = 0, done = 0;
    for (int i = 0; i < n; i++) {
        const Piece *p = &b->p[i];
        int x = p->x, y = p->y, w = wide(p->t, p->r), d = deep(p->t, p->r), h = PART[p->t].h;
        seen(s->view, s->N, &x, &y, w, d);
        if (s->view & 1) { int t = w; w = d; d = t; }
        Sint16 a[6] = {(Sint16)x, (Sint16)y, p->z, (Sint16)(x + w), (Sint16)(y + d), (Sint16)(p->z + h)};
        memcpy(v[i].a, a, sizeof a);
        v[i].x0 = (Sint16)(x - y - d); v[i].x1 = (Sint16)(x + w - y); v[i].y0 = (Sint16)(x + y - p->z - h - 1); v[i].y1 = (Sint16)(x + w + y + d - p->z);
        before[i] = 0;
    }
#define NEAR(i, j) (v[i].x0 < v[j].x1 && v[j].x0 < v[i].x1 && v[i].y0 < v[j].y1 && v[j].y0 < v[i].y1)
#define BEHIND(i, j) (v[i].a[3] <= v[j].a[0] || v[i].a[4] <= v[j].a[1] || v[i].a[5] <= v[j].a[2])
    for (int i = 0; i < n; i++) for (int j = i + 1; j < n; j++) if (NEAR(i, j)) { int a = BEHIND(i, j), c = BEHIND(j, i); if (a && !c) before[j]++; else if (c && !a) before[i]++; }
    for (int i = 0; i < n; i++) if (!before[i]) { queue[m++] = i; before[i] = 0xffff; }
    while (done < n) {
        if (done == m) { int best = -1; for (int i = 0; i < n; i++) if (before[i] != 0xffff && (best < 0 || before[i] < before[best])) best = i; queue[m++] = best; before[best] = 0xffff; }     /* a ring of pieces: start anywhere */
        int i = queue[done++];
        for (int j = 0; j < n; j++) if (before[j] != 0xffff && NEAR(i, j) && BEHIND(i, j) && !BEHIND(j, i) && !--before[j]) { queue[m++] = j; before[j] = 0xffff; }
    }
    memcpy(order, queue, sizeof(int) * (size_t)n);
    norder = n;
}
/* the light comes from the left: go back towards it and see whether a piece is in the way */
static void shadows(Scene *s, SDL_Rect r)
{
    if (!occ_top) return;
    float hw = (float)s->hw;
    int N = s->N, top = occ_top * 256;
    for (int y = r.y; y < r.y + r.h; y++) {
        int o = y * s->w + r.x;
        for (int x = r.x; x < r.x + r.w; x++, o++) {
            int z = s->z[o], id = s->id[o];
            if (!(z & 1) || z <= -256) continue;
            if (z >> 1 >= occ_top * 64) continue;
            float h = (z >> 1) / 64.f, a = (x + .5f - s->ox) / hw, b = (y + .5f - s->oy) / (hw / 2) + h;
            int X = (int)((a + b) * 128), Y = (int)((b - a) * 128), Z = (int)(h * 256);             /* 256 = one square or one plate */
            for (int i = 0; i < 18; i++) {
                X -= 110; Y += 38; Z += 300;
                if (X < 0 || Y >= N * 256 || Z >= top) break;
                if (Y < 0 || X >= N * 256 || Z < 0) continue;
                int q = vocc[Z >> 8][Y >> 8][X >> 8];
                if (q && q != id && q != skip + 1) { s->c[o] = 0xff000000 | (mix(s->c[o], 0x2a1a55, 62) & 0xffffff); break; }
            }
        }
    }
}
static void compose(Scene *s, const Build *b, SDL_Rect r)
{
    if (!SDL_IntersectRect(&r, &(SDL_Rect){0, 0, s->w, s->h}, &r)) return;
    if (spr_bytes > 28u << 20 || count_sprites() > NSPR / 2) forget_sprites();
    for (int y = r.y; y < r.y + r.h; y++) { int o = y * s->w + r.x; memcpy(s->c + o, s->gc + o, (size_t)r.w * 4); memcpy(s->z + o, s->gz + o, (size_t)r.w * 2); memset(s->id + o, 0, (size_t)r.w * 2); }
    for (int i = 0; i < norder; i++) {
        const Piece *p = &b->p[order[i]];
        if (order[i] == skip) continue;
        int px, py;
        at_screen(s, p, &px, &py);
        int half = (PART[p->t].w + PART[p->t].d) * s->hw;
        if (px + half < r.x || px - half > r.x + r.w || py + half < r.y || py - (PART[p->t].h + 2) * s->hw / 2 - 4 > r.y + r.h) continue;
        stamp(s, sprite(p->t, (p->r + s->view) & 3, COL[p->c], s->hw), px, py, p->z, order[i] + 1, r, fresh_from >= 0 && order[i] < fresh_from, s->c, s->z);
    }
    shadows(s, r);
}
/* call when pieces or the point of view change; occ must be right for b */
static void arrange(Scene *s, const Build *b)
{
    sort_pieces(s, b);
    memset(vocc, 0, sizeof vocc);
    for (int z = 0; z < occ_top && z < MAXZ; z++) for (int y = 0; y < s->N; y++) for (int x = 0; x < s->N; x++) if (occ[z][y][x]) { int u = x, v = y; seen(s->view, s->N, &u, &v, 1, 1); vocc[z][v][u] = occ[z][y][x]; }
}
static void centre(Scene *s, int px, int py) { s->ox = s->w / 2 + px; s->oy = (s->h - s->N * s->hw) / 2 + py; }

/* a picture of a building, as large as it can be. sky: see ground() */
static void portrait(Scene *s, const Build *b, int w, int h, int view, int sky, int wx, int wy, int whole, int biggest)
{
    static const int SIZES[] = {24, 20, 18, 16, 14, 12, 10, 8, 6, 4};
    int old = skip;
    skip = -1;
    scene_size(s, w, h);
    s->view = view; s->N = b->N;
    refill(b);
    for (int i = 0; i < 10; i++) {
        float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
        s->hw = SIZES[i]; s->ox = s->oy = 0;
        if (whole || !b->n) { x0 = (float)-b->N * s->hw; x1 = -x0; y0 = 0; y1 = (float)b->N * s->hw + s->hw / 2.f; }
        for (int k = 0; k < b->n; k++) {
            int px, py, a = wide(b->p[k].t, b->p[k].r), d = deep(b->p[k].t, b->p[k].r);
            if (view & 1) { int t = a; a = d; d = t; }
            at_screen(s, &b->p[k], &px, &py);
            x0 = SDL_min(x0, px - d * s->hw); x1 = SDL_max(x1, px + a * s->hw); y0 = SDL_min(y0, py - (PART[b->p[k].t].h + 1) * s->hw / 2.f); y1 = SDL_max(y1, py + (a + d) * s->hw / 2.f);
        }
        if (s->hw > biggest || ((x1 - x0 > w - 8 || y1 - y0 > h - 8) && i < 9)) continue;
        s->ox = (int)((w - x0 - x1) / 2); s->oy = (int)((h - y0 - y1) / 2);
        break;
    }
    ground(s, COL[b->base], sky, wx, wy);
    arrange(s, b);
    compose(s, b, (SDL_Rect){0, 0, w, h});
    skip = old;
}
static SDL_Surface *surface(Scene *s) { return SDL_CreateRGBSurfaceWithFormatFrom(s->c, s->w, s->h, 32, s->w * 4, SDL_PIXELFORMAT_RGB888); }

/* ---------------------------------------------------------------- what is kept, and what is on the table */
static struct {
    char mark[8];
    Build b;                                    /* the free building */
    char name[100];                             /* its file, when it was saved */
    Uint8 done[64], placed[MAXP];
    int doing, part, col, cat, unused;          /* model in progress (-1 none), last choices */
} k = {.mark = "MATTON1", .b = {.N = MAXN, .base = 3}, .doing = -1, .part = 8};
static Build cb;                                /* the model that is being copied: only the pieces already placed */
static Build *cur = &k.b;                       /* what is on the table */
static Build undo[NUNDO], redo[NUNDO];
static int nundo, nredo, dirty_store;
static Uint32 changed_at;
static int tool, turn, zoom = 1, panx, pany, carrying;
static const int ZOOM[4] = {10, 14, 20, 28};
static struct { int ok, valid, x, y, z; } ghost;          /* where the piece in the hand would go */
static int still;                               /* a piece was just placed: no ghost until the pointer moves */
static int under;                               /* piece under the pointer + 1, -1 = the base */
static int falling = -1;                        /* the piece that is on its way down */
static Uint32 fall_at;
static int watching;                            /* pieces already shown while the building builds itself again */
static Uint32 watch_at;
static Build watched;
static const char *idea;
static int page, group, model, mstep, need[MAXP], nneed, held, misses, help_on;  /* copying */
static Uint32 finished_at;
static int finish_turn;
static SDL_Surface *step_pic, *thumbs[6];

static void path(char *p, size_t n) { const char *h = getenv("HOME"); snprintf(p, n, "%s/.mattoncini", h ? h : "/tmp"); }
static int good_build(const Build *b)
{
    if (b->n < 0 || b->n > MAXP || (b->N != 16 && b->N != MAXN) || b->base < 0 || b->base >= NCOL) return 0;
    for (int i = 0; i < b->n; i++) { const Piece *p = &b->p[i]; if (p->t >= NPART || p->r > 3 || p->c >= NCOL || p->x + wide(p->t, p->r) > b->N || p->y + deep(p->t, p->r) > b->N || p->z + PART[p->t].h > MAXZ) return 0; }
    return 1;
}
static void store(void)
{
    char p[700], t[720];
    path(p, sizeof p); snprintf(t, sizeof t, "%s.tmp", p);
    FILE *f = fopen(t, "wb");
    int ok = f && fwrite(&k, sizeof k, 1, f) == 1 && !fflush(f) && !fsync(fileno(f));
    if (f && fclose(f)) ok = 0;
    if (!ok || rename(t, p)) { fprintf(stderr, "saving %s failed\n", p); unlink(t); }
    dirty_store = 0;
}
static void load(void)
{
    char p[700];
    static typeof(k) t;
    path(p, sizeof p);
    FILE *f = fopen(p, "rb");
    if (!f) return;
    int ok = fread(&t, sizeof t, 1, f) == 1 && !memcmp(t.mark, k.mark, 8) && good_build(&t.b) && (unsigned)t.part < NPART && (unsigned)t.col < NCOL && (unsigned)t.cat < 6 && t.doing >= -1 && t.doing < NMODEL;
    fclose(f);
    t.name[sizeof t.name - 1] = 0;
    if (ok && !strchr(t.name, '/')) k = t;
}

/* a click, a "no", a small click, a tune */
static void sound(int kind) { static const int WHICH[4] = {SU_WOOD, SU_BAD, SU_CLICK, SU_WIN}; if (!silent) suono(WHICH[kind]); }

/* ---------------------------------------------------------------- shapes of the window */
static Uint32 *row(SDL_Surface *s, int y) { return (Uint32 *)((Uint8 *)s->pixels + y * s->pitch); }
static void rbox(int x, int y, int w, int h, int r, Uint32 c)
{
    for (int v = 0; v < h; v++) {
        double dy = v < r ? r - v - .5 : v >= h - r ? v - (h - r) + .5 : 0, in = dy > 0 ? r - sqrt(SDL_max(0, r * r - dy * dy)) : 0;
        int a = (int)in, cov = (int)((1 - (in - a)) * 255);
        if (y + v < 0 || y + v >= H) continue;
        Uint32 *o = row(scr, y + v);
        if (in > 0) { o[x + a] = mix(o[x + a], c, (unsigned)cov); o[x + w - 1 - a] = mix(o[x + w - 1 - a], c, (unsigned)cov); a++; }
        box(scr, (SDL_Rect){x + a, y + v, w - 2 * a, 1}, c);
    }
}
static void add(int kind, int arg, SDL_Rect r) { if (nitems < (int)SDL_arraysize(items)) items[nitems++] = (Item){r, kind, arg}; }
static int is_hover(void) { return hover == nitems; }
static void centred(SDL_Surface *s, int x, int y) { put(s, scr, x - s->w / 2, y - s->h / 2); }
static void pill(int x, int y, int w, int h, const char *s, SDL_Surface *icon, int kind, int arg, Uint32 bg, SDL_Color fg)
{
    TTF_Font *f = h > 40 && !icon ? f18 : f16;
    int tw = 0;
    if (is_hover()) { rbox(x - 3, y - 3, w + 6, h + 6, h / 2 + 3, bg == SUN ? 0xffffff : SUN); }
    rbox(x, y, w, h, h / 2, bg);
    TTF_SizeUTF8(f, s, &tw, NULL);
    int all = tw + (icon ? icon->w + (*s ? 5 : 0) : 0), at = x + (w - all) / 2;
    if (icon) { SDL_SetSurfaceColorMod(icon, fg.r, fg.g, fg.b); put(icon, scr, at, y + (h - icon->h) / 2); at += icon->w + 5; }
    text(f, s, at, y + (h - TTF_FontHeight(f)) / 2, fg, 0, 0);
    add(kind, arg, (SDL_Rect){x, y, w, h});
}
static void button(SDL_Surface **b, int x, int y, int kind, int arg, int on)    /* ready pictures: 8 points of air around */
{
    SDL_SetSurfaceAlphaMod(b[0], on ? 255 : 90);
    put(b[on && is_hover()], scr, x - 8, y - 8);
    if (on) add(kind, arg, (SDL_Rect){x, y, b[0]->w - 16, b[0]->h - 16});
}
static int para(TTF_Font *f, const char *s, int x, int y, int w, int lh, SDL_Color c, int align)
{
    char line[300] = "", trial[300];
    int tw;
    while (*s) {
        int n = (int)strcspn(s, " ");
        snprintf(trial, sizeof trial, "%s%s%.*s", line, *line ? " " : "", n, s);
        TTF_SizeUTF8(f, trial, &tw, NULL);
        if (tw > w && *line) { text(f, line, align == 1 ? x + w / 2 : x, y, c, align, 0); y += lh; snprintf(line, sizeof line, "%.*s", n, s); }
        else strcpy(line, trial);
        s += n; while (*s == ' ') s++;
    }
    text(f, line, align == 1 ? x + w / 2 : x, y, c, align, 0);
    return y + lh;
}
static void header(const char *s, int inside)
{
    put((inside ? back : out)[is_hover()], scr, 12, 2);
    add(K_BACK, 0, (SDL_Rect){20, 10, 118, 44});
    if (s) text(f28, s, 204, 14, WHITE, 0, 500);
}
/* one piece in a small space, on its own */
static void small_piece(int t, int r, Uint32 colour, int x, int y, int w, int h, int biggest)
{
    int a = PART[t].w + PART[t].d, hw = SDL_min(biggest, SDL_min((w - 4) / a, (int)((h - 5) * 2 / (a + PART[t].h + .6f))));
    Sprite *q = sprite(t, r, colour, SDL_max(2, hw));
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormatFrom(q->c, q->w, q->h, 32, q->w * 4, SDL_PIXELFORMAT_ARGB8888);
    if (s) { centred(s, x + w / 2, y + h / 2); SDL_FreeSurface(s); }
}

/* ---------------------------------------------------------------- the table */
static int table_x(void) { return mode == COPY ? MX : SX; }
/* do we show where this missing piece goes? Always in the easy models and on the bare base, where there is nothing to compare with */
static int shown_spot(int i)
{
    const Piece *q = &MODEL[model].s[need[i]].p, *p = &MODEL[model].s[need[held]].p;
    return (help_on || MODEL[model].level == 0 || (q->z == 0 && (MODEL[model].level < 3 || mstep == 1))) && q->t == p->t && q->c == p->c;
}
static Piece in_hand(void)
{
    Piece p = {(Uint8)k.part, 0, 0, 0, (Uint8)turn, (Uint8)k.col};
    if (mode == COPY && held < nneed) { p = MODEL[model].s[need[held]].p; p.r = (Uint8)turn; }
    return p;
}
static void whole_table(void)                   /* everything again */
{
    Uint32 t = SDL_GetTicks();
    scene_size(&S, SW, SH);
    S.N = cur->N; S.hw = ZOOM[zoom];
    refill(cur);
    int lim = S.N * S.hw, side = SDL_max(60, lim - SW / 2 + 90), down = SDL_max(40, lim / 2 - SH / 2 + 90);
    panx = SDL_clamp(panx, -side, side); pany = SDL_clamp(pany, -down, down + occ_top * S.hw / 2);       /* the building never gets lost out of the window */
    centre(&S, panx, pany + (zoom < 2 ? 56 : 30));
    ground(&S, COL[cur->base], 1, 0, 0);
    arrange(&S, cur);
    compose(&S, cur, (SDL_Rect){0, 0, SW, SH});
    if (times) { printf("table %d pieces, %u ms\n", cur->n, SDL_GetTicks() - t); fflush(stdout); }
}
static SDL_Rect room(const Piece *p)            /* what changes when this piece comes or goes, its shadow too */
{
    int px, py, half = (PART[p->t].w + PART[p->t].d) * S.hw, h = PART[p->t].h;
    at_screen(&S, p, &px, &py);
    int reach = SDL_min(18, (p->z + h) * 256 / 300 + 1);
    return (SDL_Rect){px - half, py - (h + 2) * S.hw / 2, 2 * half + reach * S.hw * 6 / 10, half + (h + 2) * S.hw / 2 + reach * (S.hw * 6 / 10 + S.hw / 5) + 6};
}
static void one_piece(const Piece *p) { Uint32 t = SDL_GetTicks(); refill(cur); arrange(&S, cur); compose(&S, cur, room(p)); if (times) { printf("one piece of %d, %u ms\n", cur->n, SDL_GetTicks() - t); fflush(stdout); } }
static void land(void) { if (falling < 0) return; Piece p = cur->p[falling]; falling = skip = -1; one_piece(&p); }

static void remember(void)
{
    if (nundo == NUNDO) memmove(undo, undo + 1, sizeof *undo * (size_t)--nundo);
    undo[nundo++] = *cur; nredo = 0;
}
static void touched(void) { if (!dirty_store) changed_at = SDL_GetTicks(); dirty_store = 1; }

/* where does the piece in the hand go? The best place near the pointer where it fits and holds */
static void aim(void)
{
    int sx = mx - table_x(), sy = my - SY;
    ghost.ok = 0; under = 0;
    if (sx < 0 || sy < 0 || sx >= SW || sy >= SH || falling >= 0 || watching || finished_at) return;
    int o = sy * SW + sx, z2 = S.z[o], id = S.id[o];
    under = id ? id : z2 > SKY ? -1 : 0;
    if (mode == FREE && tool != PUT && !carrying) return;
    if (mode == COPY && !nneed) return;
    Piece p = in_hand();
    if (mode == COPY) for (int i = 0; i < nneed; i++) if (shown_spot(i)) {      /* the pointer is on a spot that blinks */
        const Piece *q = &MODEL[model].s[need[i]].p;
        const Sprite *f = sprite(q->t, (q->r + S.view) & 3, COL[q->c], S.hw);
        int px, py;
        at_screen(&S, q, &px, &py);
        px = sx - px + f->ox; py = sy - py + f->oy;
        if (px >= 0 && py >= 0 && px < f->w && py < f->h && f->c[py * f->w + px] && is_free(&p, q->x, q->y, q->z, S.N)) { ghost.ok = ghost.valid = 1; ghost.x = q->x; ghost.y = q->y; ghost.z = q->z; return; }
    }
    int w = wide(p.t, p.r), d = deep(p.t, p.r), vw = S.view & 1 ? d : w, vd = S.view & 1 ? w : d, side = 0, z = 0, x, y;
    float h = z2 > -256 ? (z2 >> 1) / 64.f : 0, a = (sx + .5f - S.ox) / S.hw, b = (sy + .5f - S.oy) / (S.hw / 2.f) + h, fx = (a + b) / 2, fy = (b - a) / 2;
    if (fx < -1.5f || fy < -1.5f || fx > S.N + 1.5f || fy > S.N + 1.5f) return;
    if (id) {
        const Piece *q = &cur->p[id - 1];
        int qx = q->x, qy = q->y, qw = wide(q->t, q->r), qd = deep(q->t, q->r);
        seen(S.view, S.N, &qx, &qy, qw, qd);
        if (S.view & 1) { int t = qw; qw = qd; qd = t; }
        z = q->z + PART[q->t].h;
        if (h < z - .12f) {                     /* on a side: next to it, not on top of it */
            if (qx + qw - fx < qy + qd - fy) { side = 1; fx = (float)(qx + qw); } else { side = 2; fy = (float)(qy + qd); }
            z = q->z;
        }
    }
    x = side == 1 ? (int)fx : (int)floorf(fx - vw / 2.f + .5f); y = side == 2 ? (int)fy : (int)floorf(fy - vd / 2.f + .5f);
    x = SDL_clamp(x, 0, S.N - vw); y = SDL_clamp(y, 0, S.N - vd);
    int best = 9999, bx = x, by = y, bz = z;
    for (int m = 0; m < 25; m++) {
        static const signed char NEARBY[5] = {0, 1, -1, 2, -2};
        int u = NEARBY[m % 5], v = NEARBY[m / 5], cost0 = 2 * (abs(u) + abs(v)) + (abs(u) == 2) + (abs(v) == 2);
        for (int q = 0; q < 80; q++) {
            int up = q & 1 ? -(q + 1) / 2 : q / 2, cost = cost0 + abs(up) + (up < 0 && !side);
            if (cost >= best) { if (abs(up) + cost0 >= best) break; continue; }
            int X = x + u, Y = y + v;
            unseen(S.view, S.N, &X, &Y, vw, vd);
            if (z + up >= 0 && is_free(&p, X, Y, z + up, S.N) && is_held(cur, &p, X, Y, z + up)) { best = cost; bx = X; by = Y; bz = z + up; }
        }
    }
    if (best > 0) for (int q = SDL_min(occ_top, MAXZ - 1); q > h + .5f; q--) {        /* the pointer looks into a gap where it does not fit: lay it across the top */
        float B = (sy + .5f - S.oy) / (S.hw / 2.f) + q;
        int X = (int)floorf((a + B) / 2 - vw / 2.f + .5f), Y = (int)floorf((B - a) / 2 - vd / 2.f + .5f);
        if (X < 0 || Y < 0 || X + vw > S.N || Y + vd > S.N) continue;
        unseen(S.view, S.N, &X, &Y, vw, vd);
        if (is_free(&p, X, Y, q, S.N) && is_bridge(cur, &p, X, Y, q)) { best = 0; bx = X; by = Y; bz = q; break; }
    }
    ghost.ok = 1; ghost.valid = best < 9999;
    if (!ghost.valid) { unseen(S.view, S.N, &x, &y, vw, vd); bx = x; by = y; bz = SDL_min(z, MAXZ - PART[p.t].h); }
    ghost.x = bx; ghost.y = by; ghost.z = bz;
}
/* a see-through piece over the table: only where nothing is in front of it. blink = a spot to fill */
static void draw_ghost(const Piece *p, int lift, unsigned alpha, Uint32 tint, unsigned tinted, int over)
{
    int px, py, X0 = table_x();
    at_screen(&S, p, &px, &py);
    const Sprite *q = sprite(p->t, (p->r + S.view) & 3, COL[p->c], S.hw);
    int x0 = px - q->ox, y0 = py - q->oy - lift;
    for (int y = SDL_max(0, y0); y < SDL_min(SH, y0 + q->h); y++) {
        Uint32 *o = row(scr, y + SY) + X0;
        for (int x = SDL_max(0, x0); x < SDL_min(SW, x0 + q->w); x++) {
            Uint32 v = q->c[(y - y0) * q->w + x - x0];
            if (!v) continue;
            unsigned a = SDL_min(255u, (v >> 24) * alpha / 255);
            if (!lift && !over && q->z[(y - y0) * q->w + x - x0] + p->z * 128 < S.z[y * SW + x] - 60) a /= 6;
            o[x] = mix(o[x], tinted ? mix(v & 0xffffff, tint, tinted) & 0xffffff : v & 0xffffff, a);
        }
    }
}
static void draw_table(void)
{
    int X0 = table_x(), blink = (int)(SDL_GetTicks() / 350 % 2);
    for (int y = 0; y < SH; y++) memcpy(row(scr, y + SY) + X0, S.c + y * SW, SW * 4);
    nitems = base_items;
    if (mode == COPY && falling < 0 && !finished_at && held < nneed) for (int i = 0; i < nneed; i++) if (shown_spot(i)) draw_ghost(&MODEL[model].s[need[i]].p, 0, blink ? 215 : 120, blink ? SUN : 0xffffff, blink ? 150 : 110, 1);
    if (falling >= 0) {
        float t = SDL_min(1, (SDL_GetTicks() - fall_at) / 110.f);
        draw_ghost(&cur->p[falling], 1 + (int)((1 - t * t) * 22), 255, 0, 0, 1);
    } else if (ghost.ok && hover < 0 && !still) {
        Piece p = in_hand();
        p.x = (Uint8)ghost.x; p.y = (Uint8)ghost.y; p.z = (Uint8)ghost.z;
        draw_ghost(&p, 0, 205, 0xff2040, ghost.valid ? 0 : 150, !ghost.valid);
    } else if (mode == FREE && tool != PUT && under > 0 && under <= cur->n && hover < 0) {
        static const Uint32 GLOW[4] = {0, 0xffffff, 0, 0xff2040};
        for (int i = 0; i < SW * SH; i++) if (S.id[i] == under) { Uint32 *o = row(scr, SY + i / SW) + X0 + i % SW; *o = mix(*o, tool == PAINT ? COL[k.col] : GLOW[tool], 130); }
    }
    if (!finished_at && !watching) {
        int y = SY + SH - 46;
        for (int i = 0; i < 2; i++) {
            int x = X0 + 10 + i * 46, on = i ? zoom < 3 : zoom > 0;
            if (is_hover()) disc(scr, x + 18, y + 18, 21, SUN);
            disc(scr, x + 18, y + 18, 18, on ? PLUM : 0xa793bd);
            box(scr, (SDL_Rect){x + 10, y + 16, 16, 4}, 0xffffff); if (i) box(scr, (SDL_Rect){x + 16, y + 10, 4, 16}, 0xffffff);
            add(i ? K_IN : K_OUT, 0, (SDL_Rect){x, y, 36, 36});
        }
        int v = X0 + SW - 90;
        pill(v, y, 80, 36, "Vista", ic_view, K_VIEW, 0, PLUM, WHITE);
        if (mode == COPY || tool == PUT || carrying) pill(v - 84, y, 76, 36, "Gira", ic_turn, K_TURN, 0, mode == COPY ? SUN : 0xffffff, DARK);
    }
    if (idea && mode == FREE && !toast_end) {
        char s[160];
        int tw;
        snprintf(s, sizeof s, "Prova a costruire %s!", idea);
        TTF_SizeUTF8(f18, s, &tw, NULL);
        rbox(X0 + (SW - tw) / 2 - 22, SY + 12, tw + 44, 44, 22, 0xffffff);
        text(f18, s, X0 + SW / 2, SY + 23, DARK, 1, 0);
    }
    draw_toast(X0 + SW / 2, SY + 12);
}
static void show_table(void)                    /* only the table, not the whole window */
{
    draw_table();
    SDL_UpdateWindowSurfaceRects(win, &(SDL_Rect){table_x(), SY, SW, SH}, 1);
}

/* ---------------------------------------------------------------- the pages */
static void draw_free(void)
{
    put(plain, scr, 0, 0);
    header(NULL, 1);
    button(b_undo, 348, 10, K_UNDO, 0, nundo > 0); button(b_redo, 400, 10, K_REDO, 0, nredo > 0);
    pill(196, 10, 60, 44, "Idea", NULL, K_IDEA, 0, 0xffffff, DARK);
    pill(261, 10, 82, 44, watching ? "Basta" : "Guarda", NULL, K_WATCH, 0, 0xffffff, DARK);
    button(b_new, 452, 10, K_NEW, 0, 1); button(b_open, 570, 10, K_OPEN, 0, 1); button(b_save, 672, 10, K_SAVE, 0, 1);
    for (int i = 0; i < 6; i++) {               /* the drawers */
        int x = 8 + i % 3 * 44, y = 62 + i / 3 * 42;
        if (is_hover()) rbox(x - 2, y - 2, 46, 44, 12, SUN);
        rbox(x, y, 42, 40, 10, i == k.cat ? SUN : PLUM);
        small_piece(CATPIC[i], 0, COL[CATCOL[i]], x, y, 42, 40, 9);
        add(K_CAT, i, (SDL_Rect){x, y, 42, 40});
    }
    text(f15, CATNAME[k.cat], 73, 146, WHITE, 1, 130);
    for (int i = 0; i < 12; i++) {
        int t = k.cat * 12 + i, x = 8 + i % 2 * 66, y = 167 + i / 2 * 51, on = t == k.part && (tool == PUT || carrying);
        if (on || is_hover()) rbox(x - 2, y - 2, 68, 53, 11, on ? SUN : MAUVE);
        rbox(x, y, 64, 49, 9, on ? 0xfff0b8 : 0xe9ddf6);
        small_piece(t, (turn + S.view) & 3, COL[k.col], x, y, 64, 49, 11);
        add(K_PART, t, (SDL_Rect){x, y, 64, 49});
    }
    for (int i = 0; i < NCOL; i++) {
        int x = 701 + i % 2 * 47, y = 62 + i / 2 * 28;
        if (i == k.col || is_hover()) rbox(x - 2, y - 2, 47, 29, 10, i == k.col ? 0xffffff : MAUVE);
        if (i == k.col) rbox(x, y, 43, 25, 8, NIGHT);
        rbox(x + 2 * (i == k.col), y + 2 * (i == k.col), 43 - 4 * (i == k.col), 25 - 4 * (i == k.col), 7, COL[i]);
        add(K_COLOR, i, (SDL_Rect){x, y, 43, 26});
    }
    for (int i = 0; i < 4; i++) pill(700, 291 + i * 46, 92, 40, TOOL[i], ic_tool[i], K_TOOL, i, tool == i ? SUN : PLUM, tool == i ? DARK : WHITE);
    base_items = nitems;
    draw_table();
}
static int steps_of(int m) { return MODEL[m].s[MODEL[m].n - 1].step; }
/* the picture to copy: this step's pieces are bright, the older ones pale */
static void make_step_pic(void)
{
    static Build b;
    const Model *m = &MODEL[model];
    int n = 0, first = 0;
    for (; n < m->n && m->s[n].step <= mstep; n++) { b.p[n] = m->s[n].p; if (m->s[n].step < mstep) first = n + 1; }
    b.n = n; b.N = cur->N; b.base = m->base;
    fresh_from = mstep <= steps_of(model) ? first : -1;
    portrait(&T, &b, 226, 190, S.view, 2, 0, 0, 0, 14);
    fresh_from = -1;
    refill(cur); arrange(&S, cur);
    SDL_FreeSurface(step_pic);
    SDL_Surface *s = surface(&T);
    step_pic = s ? SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ARGB8888, 0) : NULL;
    SDL_FreeSurface(s);
}
static int same_need(int a, int b) { const Piece *p = &MODEL[model].s[need[a]].p, *q = &MODEL[model].s[need[b]].p; return p->t == q->t && p->c == q->c; }
static void draw_copy(void)
{
    char s[80];
    const Model *m = &MODEL[model];
    int all = steps_of(model);
    put(plain, scr, 0, 0);
    header(m->name, 1);
    if (!finished_at) {
        pill(684, 10, 108, 44, "Aiuto", NULL, K_HELP, 0, 0x6fd38b, DARK);
        snprintf(s, sizeof s, "Passo %d di %d", mstep, all);
        text(f18, s, 668, 21, WHITE, 2, 0);
    }
    rbox(8, 62, 230, 194, 5, 0xf3effa);
    if (step_pic) put(step_pic, scr, 10, 64);
    if (finished_at) {
        text(f28, "Finito!", 123, 268, YELLOW, 1, 0);
        snprintf(s, sizeof s, "Hai usato %d pezzi.", m->n);
        text(f16, s, 123, 304, WHITE, 1, 0);
        pill(18, 334, 210, 40, "Un altro modello", NULL, K_LIST, 0, SUN, DARK);
        pill(18, 382, 210, 40, "Cambialo a modo tuo", NULL, K_MINE, 0, 0xffffff, DARK);
        pill(18, 430, 210, 40, "Rifallo", NULL, K_RESTART, 0, 0xffffff, DARK);
    } else {
        text(f16, "Pezzi di questo passo", 14, 264, LILAC, 0, 0);
        int shown = 0;
        for (int i = 0; i < nneed; i++) {
            int first = 1, count = 0;
            for (int j = 0; j < nneed; j++) if (same_need(i, j)) { if (j < i) first = 0; count++; }
            if (!first || shown >= 6) continue;
            int x = 8 + shown % 3 * 77, y = 288 + shown / 3 * 76, on = held < nneed && same_need(i, held);
            if (on || is_hover()) rbox(x - 2, y - 2, 78, 74, 13, on ? SUN : MAUVE);
            rbox(x, y, 74, 70, 11, on ? 0xfff0b8 : 0xe9ddf6);
            small_piece(m->s[need[i]].p.t, (turn + S.view) & 3, COL[m->s[need[i]].p.c], x, y, 74, 62, 13);
            if (count > 1) { snprintf(s, sizeof s, "×%d", count); text(f16, s, x + 70, y + 50, DARK, 2, 0); }
            add(K_NEED, i, (SDL_Rect){x, y, 74, 70});
            shown++;
        }
        text(f15, m->level == 0 ? "Metti i pezzi dove lampeggia." : "Guarda il disegno e copia.", 123, 448, LILAC, 1, 232);
    }
    base_items = nitems;
    draw_table();
}
static void draw_home(void)
{
    static const char *T1[2] = {"Costruisci", "Modelli"};
    char s[100];
    int n = 0;
    put(plain, scr, 0, 0);
    header("Mattoncini", 0);
    SDL_Surface *q = surface(&T);
    if (q) { put(q, scr, 10, 70); SDL_FreeSurface(q); }
    for (int i = 0; i < NMODEL; i++) n += !!k.done[i];
    for (int i = 0; i < 2; i++) {
        int y = 96 + i * 150;
        if (is_hover()) rbox(456, y - 4, 320, 134, 24, SUN);
        rbox(460, y, 312, 126, 20, 0x6b3392);
        text(f28, T1[i], 484, y + 20, WHITE, 0, 0);
        if (!i) text(f16, k.b.n ? "Continua la tua costruzione" : "Quello che vuoi, con 72 pezzi", 484, y + 66, LILAC, 0, 270);
        else { snprintf(s, sizeof s, n ? "%d costruzioni, %d già fatte" : "%d costruzioni da copiare", NMODEL, n); text(f16, s, 484, y + 66, LILAC, 0, 270); }
        add(i ? K_MODELS : K_FREE, 0, (SDL_Rect){460, y, 312, 126});
    }
    para(f16, "Clic: metti un pezzo. R: lo giri. Tasto destro: lo togli.", 484, 398, 280, 24, LILAC, 0);
}
static void draw_list(void)
{
    static const char *G[4] = {"Facile", "Medio", "Difficile", "Esperto"};
    int n = 0;
    put(plain, scr, 0, 0);
    header("Modelli", 1);
    for (int i = 0; i < 4; i++) pill(332 + i * 114, 12, 108, 40, G[i], NULL, K_GROUP, i, i == group ? SUN : PLUM, i == group ? DARK : WHITE);
    for (int i = 0; i < NMODEL; i++) if (MODEL[i].level == group) {
        int x = 20 + n % 4 * 193, y = 70 + n / 4 * 200;
        if (is_hover()) rbox(x - 4, y - 4, 189, 196, 22, SUN);
        rbox(x, y, 181, 188, 18, 0x6b3392);
        if (modelpic[i]) put(modelpic[i], scr, x + 6, y + 4);
        text(f16, MODEL[i].name, x + 90, y + 138, WHITE, 1, 172);
        char s[60];
        if (k.doing == i) snprintf(s, sizeof s, "da finire"); else snprintf(s, sizeof s, "%d pezzi", MODEL[i].n);
        text(f15, s, x + 90, y + 160, k.doing == i ? YELLOW : LILAC, 1, 0);
        if (k.done[i]) put(tick, scr, x + 140, y + 6);
        add(K_MODEL, i, (SDL_Rect){x, y, 181, 188});
        n++;
    }
}
static int is_mine(const char *n) { const char *x = strrchr(n, '.'); return *n != '.' && x && !strcasecmp(x, ".png") && work_data(n, NULL, 0, MARK); }
static void thumb_page(void)
{
    char p[1024];
    for (int i = 0; i < 6; i++) {
        SDL_FreeSurface(thumbs[i]); thumbs[i] = NULL;
        if (page * 6 + i >= nworks) continue;
        snprintf(p, sizeof p, "%s/%s", workdir, works[page * 6 + i].name);
        SDL_Surface *a = IMG_Load(p), *b = a ? SDL_ConvertSurfaceFormat(a, SDL_PIXELFORMAT_ARGB8888, 0) : NULL;
        if (b) thumbs[i] = smaller(b, 228, 150);
        SDL_FreeSurface(a); SDL_FreeSurface(b);
    }
}
static void draw_open(void)
{
    put(plain, scr, 0, 0);
    header("Le tue costruzioni", 1);
    if (!nworks) { text(f20, "Qui non c’è ancora niente", W / 2, 200, WHITE, 1, 0); text(f16, "Costruisci qualcosa e clicca Salva.", W / 2, 236, LILAC, 1, 0); }
    for (int i = 0; i < 6 && page * 6 + i < nworks; i++) {
        int x = 26 + i % 3 * 254, y = 70 + i / 3 * 200;
        char s[120];
        if (is_hover()) rbox(x - 4, y - 4, 248, 192, 18, SUN);
        rbox(x, y, 240, 184, 14, 0x6b3392);
        if (thumbs[i]) centred(thumbs[i], x + 120, y + 78);
        snprintf(s, sizeof s, "%s", works[page * 6 + i].name);
        nome_corto(s);
        text(f16, s, x + 120, y + 158, WHITE, 1, 220);
        add(K_FILE, page * 6 + i, (SDL_Rect){x, y, 240, 184});
    }
    if (page) button(b_prev, 680, 10, K_PAGE, -1, 1);
    if ((page + 1) * 6 < nworks) button(b_next, 734, 10, K_PAGE, 1, 1);
}
static void draw(void)
{
    if (!(scr = SDL_GetWindowSurface(win))) return;
    Uint32 t = SDL_GetTicks();
    nitems = 0;
    if (mode == HOME) draw_home(); else if (mode == FREE) draw_free(); else if (mode == COPY) draw_copy(); else if (mode == LIST) draw_list(); else draw_open();
    if (mode != FREE && mode != COPY) draw_toast(mode == HOME ? 225 : W / 2, 424);
    SDL_UpdateWindowSurface(win);
    if (times) { printf("page %d drawn in %u ms\n", mode, SDL_GetTicks() - t); fflush(stdout); }
}

/* ---------------------------------------------------------------- doing */
static void model_build(int m, Build *b) { b->n = 0; b->N = 16; b->base = MODEL[m].base; for (int i = 0; i < MODEL[m].n; i++) b->p[b->n++] = MODEL[m].s[i].p; }
static void go_home(void)
{
    static Build b;
    static int last = -1;
    int m;
    do m = rand() % NMODEL; while (m == last && NMODEL > 1);
    last = m;
    if (k.b.n) b = k.b; else model_build(m, &b);
    mode = HOME; toast_end = 0;
    portrait(&T, &b, 430, 390, 0, 0, 10, 70, 1, 16);
}
static void open_table(void) { panx = pany = 0; zoom = 1; tool = PUT; carrying = 0; falling = skip = -1; watching = 0; idea = NULL; finished_at = 0; toast_end = 0; ghost.ok = 0; under = 0; whole_table(); }
static int left;                                /* at the start there was a building that was never saved */
static void to_free(void) { cur = &k.b; mode = FREE; nundo = nredo = 0; S.view = 0; open_table(); if (left) say("Ecco il lavoro che avevi lasciato"); left = 0; }
static void put_back(void)                      /* a piece picked up and not placed returns where it was */
{
    if (!carrying) return;
    carrying = 0; if (nundo) *cur = undo[--nundo];
    whole_table();
}
/* what is still missing in this step; when nothing is, the next step */
static void look_step(void)
{
    const Model *m = &MODEL[model];
    int keep_t = -1, keep_c = -1, all = steps_of(model), was = mstep;
    if (nneed && held < nneed) { keep_t = m->s[need[held]].p.t; keep_c = m->s[need[held]].p.c; }
    for (;;) {
        nneed = 0;
        for (int i = 0; i < m->n; i++) if (m->s[i].step == mstep && !k.placed[i]) need[nneed++] = i;
        if (nneed || mstep > all) break;
        mstep++;
    }
    held = 0;
    for (int i = 0; i < nneed; i++) if (m->s[need[i]].p.t == keep_t && m->s[need[i]].p.c == keep_c) { held = i; break; }
    if (mstep != was) { misses = help_on = 0; }
    if (mstep > all && !finished_at) {
        finished_at = SDL_GetTicks() | 1; finish_turn = 0; k.done[model] = 1; fatto("mattoncini"); k.doing = -1; toast_end = 0;
        sound(3); store();
    }
}
static void start_model(int m, int again)
{
    model = m;
    if (k.doing != m || again) { memset(k.placed, 0, sizeof k.placed); k.doing = m; }
    cur = &cb; cb.n = 0; cb.N = 16; cb.base = MODEL[m].base;
    for (int i = 0; i < MODEL[m].n; i++) if (k.placed[i]) cb.p[cb.n++] = MODEL[m].s[i].p;
    mode = COPY; mstep = 1; nneed = 0; turn = 0; S.view = 0;
    open_table();
    look_step();
    misses = help_on = 0;
    { int top = 0; for (int i = 0; i < MODEL[m].n; i++) top = SDL_max(top, MODEL[m].s[i].p.z); if (top > 24) { zoom = 0; pany = top > 36 ? 40 : 0; whole_table(); } }
    make_step_pic();
    dirty_store = 1;
}
static void drop(Piece p) { cur->p[cur->n++] = p; falling = skip = cur->n - 1; fall_at = SDL_GetTicks(); refill(cur); arrange(&S, cur); touched(); }
/* turned another way, is it the same thing? */
static int same_turn(int t, int a, int b)
{
    static const Uint8 ANY[] = {CONE, DOME, COLUMN, ROUND, LAMP, PYRAMID, TREE, FIR, FLOWER, BUSH, TABLE, ROTOR};
    int kind = PART[t].kind;
    if (a == b) return 1;
    if (kind == BRICK || kind == TILE || kind == GLASS) return PART[t].w == PART[t].d || !((a ^ b) & 1);
    if (kind == ARCH || kind == WINDOW || kind == FENCE || kind == RIDGE || kind == WHEELS) return !((a ^ b) & 1);
    for (int i = 0; i < (int)sizeof ANY; i++) if (ANY[i] == kind) return 1;
    return 0;
}
static void place(void)
{
    Piece p = in_hand();
    if (!ghost.ok) return;
    p.x = (Uint8)ghost.x; p.y = (Uint8)ghost.y; p.z = (Uint8)ghost.z;
    if (mode == COPY) {
        const Model *m = &MODEL[model];
        int turn_only = 0;
        for (int i = 0; i < nneed; i++) {
            const Piece *q = &m->s[need[i]].p;
            if (q->t != p.t || q->c != p.c || q->x != p.x || q->y != p.y || q->z != p.z) continue;
            if (!same_turn(p.t, q->r, p.r)) { turn_only = 1; continue; }
            k.placed[need[i]] = 1;
            Piece real = *q;
            drop(real);
            look_step();
            return;
        }
        sound(1);
        misses++;
        if (misses >= 3 && !help_on) { help_on = 1; say("Guarda dove lampeggia."); }
        else say(turn_only ? "Il posto è giusto: gira il pezzo." : "Non va lì. Guarda bene il disegno.");
        return;
    }
    if (!ghost.valid) { sound(1); say("Qui non si attacca."); return; }
    if (cur->n >= MAXP) { say("I mattoncini sono finiti!"); return; }
    if (carrying) { carrying = 0; nredo = 0; } else remember();
    idea = NULL;
    drop(p);
}
static void take_away(int lift)                 /* the piece under the pointer; lift = it stays in the hand */
{
    if (under <= 0 || under > cur->n) return;
    Piece p = cur->p[under - 1];
    remember();
    memmove(&cur->p[under - 1], &cur->p[under], sizeof(Piece) * (size_t)(cur->n - under));
    cur->n--;
    one_piece(&p);
    for (int i = 0; i < SW * SH; i++) if (S.id[i] > under) S.id[i]--;          /* the others have moved up by one */
    compose(&S, cur, room(&p));
    if (lift) { carrying = 1; k.part = p.t; k.cat = p.t / 12; k.col = p.c; turn = p.r; }
    sound(2);
    touched();
}
/* the right button: away with the piece under the pointer, whatever the tool */
static void right_click(void)
{
    if (mode == COPY) { say("Per girare il pezzo premi R o Spazio."); return; }
    if (carrying) { put_back(); return; }
    land();
    aim();
    idea = NULL;
    take_away(0);
    ghost.ok = 0; still = 1;
}
static void use_tool(void)
{
    if (under < 0 && tool == PAINT) { if (cur->base != k.col) { remember(); cur->base = k.col; touched(); whole_table(); sound(2); } return; }
    if (under <= 0 || under > cur->n) return;
    Piece p = cur->p[under - 1];
    if (tool == PAINT) {
        if (p.c == k.col) return;
        remember(); cur->p[under - 1].c = (Uint8)k.col; one_piece(&p); sound(2);
        touched();
    } else take_away(tool == MOVE);
}
static void say_saved(void)
{
    char m[96];
    snprintf(m, sizeof m, "Salvato: %.80s", k.name);
    nome_corto(m);
    say(m);
}
static int save(void)
{
    if (!k.b.n) { say("Metti prima qualche mattoncino."); return 0; }
    if (!*k.name) free_name(k.name, sizeof k.name, "Mattoncini", "png");
    static Build b;
    b = k.b;
    portrait(&T, &b, 640, 440, S.view, 1, 0, 0, 1, 16);
    refill(cur); arrange(&S, cur);
    SDL_Surface *q = surface(&T);
    int ok = q && save_work(q, k.name, &b, sizeof b, MARK);
    SDL_FreeSurface(q);
    if (ok) { say_saved(); store(); fatto("mattoncini"); } else { say("Non riesco a salvare."); }
    return ok;
}
/* the free building is not (or no longer) the same in I miei lavori. Looks at the file, so it is right also after Annulla, after a restart and when the file was deleted */
static int unsaved(void)
{
    static Build b;
    if (!k.b.n) return 0;
    return !*k.name || !work_data(k.name, &b, sizeof b, MARK) || b.n != k.b.n || b.N != k.b.N || b.base != k.b.base || memcmp(b.p, k.b.p, sizeof(Piece) * (size_t)b.n);
}
/* before the free building goes away: 1 = go on. It is only thrown away by whoever asks. *no = "Non salvare" */
static int may_go(const char *words, int *no)
{
    if (no) *no = 0;
    if (!unsaved()) return 1;
    draw();
    int a = chiedi_salva(words ? words : "Se salvi, la ritrovi con Apri e in I miei lavori.");
    if (a == BUTTA && no) *no = 1;
    return a == SALVA ? save() : a == BUTTA;
}
static void clear_free(void) { k.b.n = 0; k.b.N = MAXN; k.b.base = 3; *k.name = 0; dirty_store = 1; }
static void turn_view(void)
{
    S.view = (S.view + 1) & 3;
    if (zoom > 1) { int a = panx; panx = -2 * pany; pany = a / 2; }      /* seen from near: keep the same place in the middle */
    whole_table();
    if (mode == COPY) make_step_pic();
}
static int copy_picture(void)                   /* the building without the sky, for the other programs */
{
    static Build b;
    b = k.b;
    portrait(&T, &b, 640, 440, S.view, 0, 0, 0, 1, 24);
    SDL_Surface *q = SDL_CreateRGBSurfaceWithFormat(0, T.w, T.h, 32, SDL_PIXELFORMAT_ARGB8888);
    if (q) for (int y = 0; y < T.h; y++) for (int x = 0; x < T.w; x++) row(q, y)[x] = T.z[y * T.w + x] > SKY ? 0xff000000 | T.c[y * T.w + x] : 0;
    refill(cur); arrange(&S, cur);
    if (q) q = ritaglia(q, 0);
    int ok = q && appunti_metti(q, NULL, 0, NULL);
    SDL_FreeSurface(q);
    return ok;
}
static int press(int kind, int arg)
{
    if (kind != K_BACK && watching && kind != K_WATCH) return 1;
    switch (kind) {
    case K_BACK:
        land();
        if (watching) { watching = 0; cur = &k.b; whole_table(); }
        if (mode == HOME) return 0;
        if (mode == FREE) { 
            int no;
            if (carrying) { put_back(); break; }
            int unsaved_before = unsaved();
            if (!may_go(NULL, &no)) break;
            if (no) clear_free();
            int told = unsaved_before && !no;
            go_home(); if (told) say_saved();   /* can still be read */
        }
        else if (mode == COPY) { mode = LIST; toast_end = 0; }
        else if (mode == OPEN) { mode = FREE; toast_end = 0; }
        else go_home();
        if (dirty_store) store();
        break;
    case K_FREE: to_free(); break;
    case K_MODELS: mode = LIST; toast_end = 0; break;
    case K_LIST: mode = LIST; break;
    case K_GROUP: group = arg; break;
    case K_MODEL: start_model(arg, 0); break;
    case K_RESTART: start_model(model, 1); break;
    case K_NEED: held = arg; sound(2); break;
    case K_HELP: help_on = 1; toast_end = 0; break;
    case K_MINE:                                /* the model becomes a free building, in the middle of the larger base */
        if (!may_go("In Costruisci c’è una costruzione che non hai salvato.", NULL)) break;
        cur = &k.b; mode = FREE; nundo = nredo = 0;
        remember();
        model_build(model, &k.b); k.b.N = MAXN; k.b.base = MODEL[model].base; *k.name = 0;
        for (int i = 0; i < k.b.n; i++) { k.b.p[i].x += 2; k.b.p[i].y += 2; }
        S.view = 0; open_table();
        if (undo[0].n) say("Annulla fa tornare la costruzione di prima.");
        touched();
        break;
    case K_CAT: k.cat = arg; break;
    case K_PART: put_back(); k.part = arg; tool = PUT; sound(2); break;
    case K_COLOR: k.col = arg; if (tool == MOVE && !carrying) tool = PUT; break;
    case K_TOOL: put_back(); tool = arg; break;
    case K_TURN: turn = (turn + 1) & 3; break;
    case K_VIEW: land(); turn_view(); break;
    case K_IN: case K_OUT: {
        int z = SDL_clamp(zoom + (kind == K_IN ? 1 : -1), 0, 3);
        if (z == zoom) break;
        land(); panx = panx * ZOOM[z] / ZOOM[zoom]; pany = pany * ZOOM[z] / ZOOM[zoom]; zoom = z; whole_table(); break; }
    case K_UNDO: if (carrying) { put_back(); break; } if (nundo) { land(); redo[nredo++] = *cur; *cur = undo[--nundo]; touched(); whole_table(); } break;
    case K_REDO: if (nredo && !carrying) { land(); undo[nundo++] = *cur; *cur = redo[--nredo]; touched(); whole_table(); } break;
    case K_IDEA: { const char *old = idea; do idea = IDEAS[rand() % (int)SDL_arraysize(IDEAS)]; while (idea == old); toast_end = 0; break; }
    case K_WATCH:
        land(); put_back(); idea = NULL;
        if (watching) { watching = 0; cur = &k.b; whole_table(); break; }
        if (k.b.n < 2) { say("Metti prima qualche mattoncino."); break; }
        watched = k.b; watched.n = 0; cur = &watched; watching = 1; watch_at = SDL_GetTicks(); whole_table(); break;
    case K_NEW:
        put_back(); land();
        if (!cur->n || !may_go(NULL, NULL)) break;
        remember(); cur->n = 0; *k.name = 0; idea = NULL; touched(); whole_table(); say("Base vuota. Annulla fa tornare tutto."); break;
    case K_OPEN:                                /* after "Non salvare" it stays until another one is opened */
        land(); put_back(); toast_end = 0;
        if (!may_go(NULL, NULL)) break;
        if (dirty_store) store();
        load_works(is_mine); page = 0; thumb_page(); mode = OPEN; break;
    case K_PAGE: page += arg; thumb_page(); break;
    case K_SAVE: land(); put_back(); save(); break;
    case K_FILE: {
        static Build b;
        if (arg >= nworks) break;
        if (!work_data(works[arg].name, &b, sizeof b, MARK) || !good_build(&b)) { say("Questa costruzione non si apre."); break; }
        cur = &k.b; mode = FREE; nundo = nredo = 0;          /* no Annulla to the one before: it would have the name of this one */
        k.b = b; snprintf(k.name, sizeof k.name, "%s", works[arg].name);
        S.view = 0; open_table(); touched(); break; }
    }
    return 1;
}
static int key(SDL_KeyboardEvent *e)
{
    SDL_Keycode s = e->keysym.sym;
    int ctrl = e->keysym.mod & KMOD_CTRL, on_table = mode == FREE || (mode == COPY && !finished_at);
    if (kit_key(e)) return 1;
    if (s == SDLK_ESCAPE) return e->repeat ? 1 : press(K_BACK, 0);
    if (mode == HOME && (s == SDLK_RETURN || s == SDLK_KP_ENTER)) return press(K_FREE, 0);
    int enter = !e->repeat && (s == SDLK_RETURN || s == SDLK_KP_ENTER);
    if (mode == LIST && enter) {                /* the model left half way, or the first one still to do */
        int to = k.doing >= 0 && MODEL[k.doing].level == group ? k.doing : -1;
        for (int i = 0; to < 0 && i < NMODEL; i++) if (MODEL[i].level == group && !k.done[i]) to = i;
        return to < 0 ? 1 : press(K_MODEL, to);
    }
    if (mode == LIST && (s == SDLK_LEFT || s == SDLK_RIGHT)) return press(K_GROUP, (group + (s == SDLK_LEFT ? 3 : 1)) % 4);
    if (mode == COPY && finished_at && enter) return press(K_LIST, 0);
    if (!on_table || watching) return 1;
    if (enter) return press(mode == COPY ? K_TURN : K_SAVE, 0);
    if (ctrl && mode == FREE) { if (s == SDLK_z) press(K_UNDO, 0); if (s == SDLK_y) press(K_REDO, 0); if (s == SDLK_s && !e->repeat) press(K_SAVE, 0);
        if (e->repeat) return 1;
        if (s == SDLK_n) press(K_NEW, 0);
        if (s == SDLK_o) press(K_OPEN, 0);
        if (s == SDLK_c) { land(); put_back(); say(!k.b.n ? "Metti prima qualche mattoncino." : copy_picture() ? "Copiata! In Disegno o Fumetti incollala con Ctrl + V." : "Non riesco a copiare."); }
        if (s == SDLK_x || s == SDLK_v) say("Qui prendi un pezzo uguale con Ctrl + D.");
        if (s == SDLK_d && !carrying) {         /* the same piece as the one under the pointer comes in the hand */
            land(); aim();
            if (under > 0 && under <= cur->n) { Piece p = cur->p[under - 1]; k.part = p.t; k.cat = p.t / 12; k.col = p.c; turn = p.r; tool = PUT; idea = NULL; sound(2); }
            else say("Metti il mouse sul pezzo che vuoi uguale.");
        }
        return 1; }
    if (s == SDLK_LEFT || s == SDLK_RIGHT || s == SDLK_UP || s == SDLK_DOWN) { land(); panx += s == SDLK_LEFT ? 40 : s == SDLK_RIGHT ? -40 : 0; pany += s == SDLK_UP ? 40 : s == SDLK_DOWN ? -40 : 0; whole_table(); }
    if (e->repeat) return 1;
    if (s == SDLK_SPACE || s == SDLK_r || s == SDLK_g) press(K_TURN, 0);
    if (s == SDLK_v || s == SDLK_TAB) press(K_VIEW, 0);
    if (s == SDLK_PLUS || s == SDLK_KP_PLUS) press(K_IN, 0);
    if (s == SDLK_MINUS || s == SDLK_KP_MINUS) press(K_OUT, 0);
    if (mode == FREE && (s == SDLK_DELETE || s == SDLK_BACKSPACE)) { if (carrying) carrying = 0, touched(); else { land(); aim(); if (under > 0) right_click(); else say("Metti il mouse sul pezzo da togliere."); } }
    if (mode == FREE && !ctrl) { static const SDL_Keycode T[4] = {SDLK_m, SDLK_s, SDLK_c, SDLK_t}; for (int i = 0; i < 4; i++) if (s == T[i]) press(K_TOOL, i); }
    if (mode == FREE && s >= SDLK_1 && s <= SDLK_6) press(K_CAT, s - SDLK_1);
    return 1;
}
static int at(int x, int y)
{
    for (int i = nitems - 1; i >= 0; i--) if (SDL_PointInRect(&(SDL_Point){x, y}, &items[i].r)) return i;
    return -1;
}

/* what the "?" tells, on the screen of this moment */
static int my_cards(int x, int y)
{
    static const char *TS[4] = {"Aggiunge un pezzo", "Lo prende in mano, poi clicca dove va", "Dipinge un pezzo o la base", "Leva un pezzo. Puoi anche usare il tasto destro"}, *TK[4] = {"M", "S", "C", "T"};
    int i = at(x, y);
    if (i < 0 || (mode != FREE && mode != COPY) || watching) return 0;
    Item t = items[i];
    switch (t.kind) {
    case K_BACK: return card_barra(t.r, "Indietro", NULL);
    case K_UNDO: return card_barra(t.r, "Annulla", NULL);
    case K_REDO: return card_barra(t.r, "Rifai", NULL);
    case K_NEW: return card_barra(t.r, "Nuovo", "Una base vuota");
    case K_OPEN: return card_barra(t.r, "Apri", NULL);
    case K_SAVE: return card_barra(t.r, "Salva", NULL);
    case K_IDEA: aiuto_card(t.r, NULL, "Idea", "Che cosa puoi costruire", NULL); return 1;
    case K_WATCH: aiuto_card(t.r, NULL, "Guarda", "Rifà tutto, pezzo dopo pezzo", NULL); return 1;
    case K_TOOL: { static char n[4][20]; snprintf(n[t.arg], 20, "mattoncini_t%d", t.arg); aiuto_card(t.r, n[t.arg], TOOL[t.arg], TS[t.arg], TK[t.arg]); return 1; }
    case K_TURN: aiuto_card(t.r, NULL, "Gira", "Volta il pezzo che stai per mettere", "R"); return 1;
    case K_VIEW: aiuto_card(t.r, NULL, "Vista", "Mostra un altro lato", "V"); return 1;
    case K_IN: aiuto_card(t.r, NULL, "Più vicino", "Va bene anche la rotella", "+"); return 1;
    case K_OUT: aiuto_card(t.r, NULL, "Più lontano", "Va bene anche la rotella", "−"); return 1;
    case K_PART: aiuto_card(t.r, NULL, PART[t.arg].name, "Clicca, poi clicca dove va", NULL); return 1;
    case K_HELP: aiuto_card(t.r, NULL, "Aiuto", "Fa lampeggiare il posto giusto", NULL); return 1;
    }
    return 0;
}
static void help_tips(void)
{
    if (mode == HOME) {
        aiuto_example("esempio_mattoncini1 esempio_mattoncini2 esempio_mattoncini3", "Un mattoncino alla volta puoi costruire castelli, ville, draghi e tutto quello che ti viene in mente.");
        aiuto_item(K_FREE, -1, "Costruisci quello che vuoi, con 72 pezzi e 16 colori.");
        aiuto_item(K_MODELS, -1, "Oppure copia un modello seguendo i disegni, un passo alla volta.");
        aiuto_key("Invio", "apre Costruisci");
        aiuto_key("Esc", "chiude Mattoncini");
    } else if (mode == LIST) {
        aiuto_say("Scegli che cosa costruire. Il disegno ti mostra come sarà alla fine.");
        aiuto_item(K_GROUP, -1, "Quattro livelli, tutti aperti. In Facile il posto giusto lampeggia, in Esperto ci sono anche novanta pezzi.");
        aiuto_item(K_MODEL, -1, "Clicca un modello per cominciare. Se lo lasci a metà, dopo riparti da lì.");
        aiuto_key("Frecce", "cambiano livello");
        aiuto_key("Invio", "apre il prossimo modello da fare");
    } else if (mode == OPEN) {
        aiuto_say("Qui ci sono le costruzioni che hai salvato.");
        aiuto_item(K_FILE, -1, "Clicca quella che vuoi continuare.");
        aiuto_item(K_PAGE, -1, "Con le frecce vedi le altre.");
    } else if (mode == FREE && !watching) {
        aiuto_first("costruisci");
        aiuto_area(SX, SY, SW, SH, "Costruisci quello che vuoi. Clicca sulla base per mettere un pezzo: si attacca da solo a quello che c’è sotto.");
        aiuto_area(8, 62, 130, 410, "Scegli un cassetto in alto, poi il pezzo che ti serve.");
        aiuto_item(K_COLOR, -1, "Scegli il colore.");
        aiuto_item(K_TOOL, -1, "@mattoncini_t0 Metti|aggiunge un pezzo\n@mattoncini_t1 Sposta|lo prende in mano\n@mattoncini_t2 Colora|dipinge un pezzo o la base\n@mattoncini_t3 Togli|leva un pezzo");
        if (tool == PUT) aiuto_area(SX + SW - 174, SY + SH - 46, 164, 36, "Gira|volta il pezzo che stai per mettere\nVista|mostra un altro lato");
        else aiuto_item(K_VIEW, -1, "Vista ti mostra la costruzione da un altro lato.");
        aiuto_area(196, 10, 148, 44, "Idea|ti dice che cosa puoi costruire\nGuarda|rifà tutto pezzo dopo pezzo");
        aiuto_item(K_SAVE, -1, "Ricordati di salvare! Così la costruzione va in I miei lavori e la ritrovi con Apri.");
        aiuto_key("Clic", "usa l’attrezzo scelto");
        aiuto_key("Tasto destro", "toglie il pezzo");
        aiuto_key("Rotella", "più vicino, più lontano");
        aiuto_key("Trascina", "col tasto destro sposta la vista");
        aiuto_key("Frecce", "spostano la vista");
        aiuto_key("R", "gira il pezzo, come Spazio");
        aiuto_key("Canc", "toglie il pezzo sotto il mouse");
        aiuto_key("Ctrl + D", "prende un pezzo uguale a quello sotto il mouse");
        aiuto_key("Ctrl + C", "copia la costruzione, per incollarla in un disegno");
        aiuto_key("M S C T", "Metti, Sposta, Colora, Togli");
        aiuto_key("1 - 6", "cambiano cassetto");
        aiuto_key("V", "mostra un altro lato");
        aiuto_key("Ctrl + Z", "annulla");
        aiuto_key("Ctrl + Y", "rifà");
        aiuto_key("Ctrl + S", "salva");
        aiuto_key("Ctrl + N", "base vuota");
        aiuto_key("Ctrl + O", "apre una costruzione");
        aiuto_key("Esc", "torna indietro");
    } else if (mode == COPY && !finished_at) {
        aiuto_first("modelli");
        aiuto_area(8, 62, 230, 194, "Rifai la costruzione del disegno. I pezzi di questo passo sono colorati, quelli già messi sono chiari.");
        aiuto_item(K_NEED, -1, "Questi sono i pezzi da mettere adesso. Clicca quello che vuoi prendere.");
        aiuto_area(MX, SY, SW, SH, "Clicca qui per metterlo nello stesso posto del disegno. Se un punto lampeggia, va lì.");
        aiuto_item(K_TURN, -1, "Se il pezzo è girato male, giralo.");
        aiuto_item(K_VIEW, -1, "Guarda da un altro lato. Gira anche il disegno.");
        aiuto_item(K_HELP, -1, "Non trovi il posto? Aiuto lo fa lampeggiare.");
        aiuto_key("Clic", "mette il pezzo");
        aiuto_key("R", "gira il pezzo, come Spazio");
        aiuto_key("Rotella", "più vicino, più lontano");
        aiuto_key("Trascina", "col tasto destro sposta la vista");
        aiuto_key("Frecce", "spostano la vista");
        aiuto_key("V", "mostra un altro lato");
    } else if (mode == COPY) {
        aiuto_say("Hai finito il modello! È segnato nella lista.");
        aiuto_item(K_MINE, -1, "Il modello diventa tuo: puoi aggiungere, togliere e colorare quello che vuoi.");
        aiuto_item(K_RESTART, -1, "Oppure ricomincialo da capo.");
        aiuto_key("Invio", "torna alla lista");
    }
}

/* ---------------------------------------------------------------- without a window: checking and photographing the models */
static int check(void)
{
    static Build b;
    int bad = 0;
    for (int m = 0; m < NMODEL; m++) {
        b.n = 0; b.N = 16;
        int step = 0, kinds;
        for (int i = 0; i < MODEL[m].n; i++) {
            const Piece *p = &MODEL[m].s[i].p;
            int s = MODEL[m].s[i].step;
            if (s != step && s != step + 1) { printf("%s: piece %d jumps to step %d\n", MODEL[m].name, i, s); bad++; }
            step = s;
            refill(&b);
            if (p->t >= NPART || p->c >= NCOL || p->r > 3) { printf("%s: piece %d is wrong\n", MODEL[m].name, i); bad++; continue; }
            if (!is_free(p, p->x, p->y, p->z, 16)) { printf("%s: piece %d (step %d, %s at %d %d %d) does not fit\n", MODEL[m].name, i, s, PART[p->t].name, p->x, p->y, p->z); bad++; }
            else if (!is_held(&b, p, p->x, p->y, p->z)) { printf("%s: piece %d (step %d, %s at %d %d %d) hangs in the air\n", MODEL[m].name, i, s, PART[p->t].name, p->x, p->y, p->z); bad++; }
            b.p[b.n++] = *p;
        }
        for (int s = 1; s <= step; s++) {       /* at most 6 kinds of piece in a step */
            int seen_[MAXP], n = 0;
            for (int i = 0; i < MODEL[m].n; i++) if (MODEL[m].s[i].step == s) { int id = MODEL[m].s[i].p.t * 100 + MODEL[m].s[i].p.c, j = 0; while (j < n && seen_[j] != id) j++; if (j == n) seen_[n++] = id; }
            kinds = n;
            if (kinds > 6) { printf("%s: step %d has %d kinds of piece\n", MODEL[m].name, s, kinds); bad++; }
        }
        printf("%d %-22s level %d, %3d pieces, %2d steps\n", m, MODEL[m].name, MODEL[m].level, MODEL[m].n, step);
    }
    for (int t = 0; t < NPART; t++) for (int r = 0; r < 4; r++) for (int b2 = 0; b2 < deep(t, r); b2++) for (int a = 0; a < wide(t, r); a++) { int u = a, v = b2; unturn(t, r, &u, &v); if (u < 0 || v < 0 || u >= PART[t].w || v >= PART[t].d) { printf("%s: turning is wrong\n", PART[t].name); bad++; } }
    printf(bad ? "%d MISTAKES\n" : "all good\n", bad);
    return bad > 0;
}
/* can every piece of every model really be placed with the pointer? Tries the points around its spot, from the four sides. ONE = only this model */
static int reach(void)
{
    int bad = 0, turned_view = 0, total = 0;
    for (int m = 0; m < NMODEL; m++) {
        if (getenv("ONE") && atoi(getenv("ONE")) != m) continue;
        start_model(m, 1);
        while (nneed) {
            int found = 0, first = S.view;
            Piece q = MODEL[m].s[need[held]].p;
            turn = q.r;
            for (int v = 0; v < 4 && !found; v++) {
                if (v) { S.view = (first + v) & 3; whole_table(); }
                int px, py, half = (PART[q.t].w + PART[q.t].d + 1) * S.hw;
                at_screen(&S, &q, &px, &py);
                for (int y = py - (PART[q.t].h + 2) * S.hw / 2; y < py + half && !found; y += 2) for (int x = px - half; x < px + half; x += 3) {
                    mx = x + MX; my = y + SY;
                    aim();
                    if (!ghost.ok || !ghost.valid) continue;
                    for (int i = 0; i < nneed; i++) { const Piece *o = &MODEL[m].s[need[i]].p; if (o->t == q.t && o->c == q.c && o->x == ghost.x && o->y == ghost.y && o->z == ghost.z) { turn = o->r; aim(); found = ghost.ok && ghost.x == o->x && ghost.y == o->y && ghost.z == o->z; if (found) break; } }
                    if (found) break;
                }
                turned_view += found && v;
            }
            total++;
            if (!found) { printf("%s, step %d: %s at %d %d %d can't be placed\n", MODEL[m].name, mstep, PART[q.t].name, q.x, q.y, q.z); bad++; k.placed[need[held]] = 1; cur->p[cur->n++] = q; whole_table(); look_step(); continue; }
            place();
            if (falling < 0) { printf("%s, step %d: refused\n", MODEL[m].name, mstep); return 1; }
            land();
        }
        if (!finished_at || cur->n != MODEL[m].n) { printf("%s: not finished\n", MODEL[m].name); bad++; }
    }
    printf("%d pieces placed, %d after turning the view, %d impossible\n", total, turned_view, bad);
    return bad > 0;
}
static SDL_Surface *rounded(const Build *b, int w, int h, int view, int biggest)      /* a building in a picture with round corners */
{
    portrait(&T, b, w, h, view, 2, 0, 0, 0, biggest);
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        double cx = SDL_max(0, SDL_max(14 - x - .5, x + .5 - (w - 14))), cy = SDL_max(0, SDL_max(14 - y - .5, y + .5 - (h - 14))), d = 14.5 - sqrt(cx * cx + cy * cy);
        row(s, y)[x] = (T.c[y * w + x] & 0xffffff) | (Uint32)(SDL_clamp(d, 0, 1) * 255) << 24;
    }
    return s;
}
static int photos(const char *to)               /* mattoncini foto FOLDER */
{
    char p[900];
    static Build b;
    /* three bricks, for the picture in the launcher */
    static const Piece THREE[3] = {{8, 0, 0, 0, 0, 7}, {6, 0, 0, 3, 0, 2}, {6, 2, 0, 3, 0, 0}};
    SDL_Surface *moon = SDL_CreateRGBSurfaceWithFormat(0, 120, 120, 32, SDL_PIXELFORMAT_ARGB8888);
    for (int i = 0; i < 3; i++) {
        const Piece *q = &THREE[i];
        Sprite *r = sprite(q->t, 0, COL[q->c], 11);
        SDL_Surface *a = SDL_CreateRGBSurfaceWithFormatFrom(r->c, r->w, r->h, 32, r->w * 4, SDL_PIXELFORMAT_ARGB8888);
        put(a, moon, 49 + (q->x - q->y) * 11 - r->ox, 51 + (q->x + q->y - q->z) * 11 / 2 - r->oy);
        SDL_FreeSurface(a);
    }
    snprintf(p, sizeof p, "%s/moon_pezzi.png", to);
    IMG_SavePNG(moon, p);
    for (int i = 0; i < 3; i++) {               /* what one can make, for the first page of the "?" */
        static const char *EX[3] = {"Castello", "Villa moderna", "Drago"};
        for (int m = 0; m < NMODEL; m++) if (!strcmp(MODEL[m].name, EX[i])) {
            model_build(m, &b);
            SDL_Surface *s = rounded(&b, 360, 190, 0, 20);
            snprintf(p, sizeof p, "%s/esempio_mattoncini%d.png", to, i + 1);
            if (IMG_SavePNG(s, p)) return 1;
            SDL_FreeSurface(s);
        }
    }
    for (int m = 0; m < NMODEL; m++) {
        model_build(m, &b);
        SDL_Surface *s = rounded(&b, 169, 130, 0, 16);
        snprintf(p, sizeof p, "%s/mattoncini_m%d.png", to, m);
        if (IMG_SavePNG(s, p)) return 1;
        SDL_FreeSurface(s);
        if (getenv("BIG")) { portrait(&T, &b, 380, 300, atoi(getenv("BIG")) & 3, 2, 0, 0, 0, 20); s = surface(&T); snprintf(p, sizeof p, "%s/big%d.png", to, m); IMG_SavePNG(s, p); SDL_FreeSurface(s); }
    }
    return 0;
}

int main(int argc, char **argv)
{
    char s[60];
    if (argc > 1 && !strcmp(argv[1], "check")) return check();
    if (argc > 1 && !strcmp(argv[1], "prova")) { silent = 1; return reach(); }
    if (argc > 2 && !strcmp(argv[1], "foto")) return photos(argv[2]);
    times = getenv("EEE_TIMES") != NULL; trace = getenv("EEE_TRACE") != NULL;
    kit_start("Mattoncini");
    aiuto_tell = help_tips; aiuto_cards = my_cards;
    srand(getenv("EEE_SEED") ? (unsigned)atoi(getenv("EEE_SEED")) : (unsigned)time(NULL) ^ (unsigned)getpid());
    plain = pic("bg_plain");
    SDL_SetSurfaceBlendMode(plain, SDL_BLENDMODE_NONE);
    out[0] = pic("b_esci"); out[1] = pic("b_esci_f"); back[0] = pic("b_indietro"); back[1] = pic("b_indietro_f");
    b_undo[0] = pic("b_annulla"); b_undo[1] = pic("b_annulla_f"); b_redo[0] = pic("b_rifai"); b_redo[1] = pic("b_rifai_f");
    b_new[0] = pic("b_nuovo"); b_new[1] = pic("b_nuovo_f"); b_open[0] = pic("b_apri"); b_open[1] = pic("b_apri_f"); b_save[0] = pic("b_salva"); b_save[1] = pic("b_salva_f");
    b_prev[0] = pic("b_prima"); b_prev[1] = pic("b_prima_f"); b_next[0] = pic("b_dopo"); b_next[1] = pic("b_dopo_f"); tick = pic("tick");
    for (int i = 0; i < 4; i++) { snprintf(s, sizeof s, "mattoncini_t%d", i); ic_tool[i] = pic(s); }
    ic_turn = pic("mattoncini_gira"); ic_view = pic("mattoncini_vista");
    for (int i = 0; i < NMODEL && i < 64; i++) { snprintf(s, sizeof s, "mattoncini_m%d", i); modelpic[i] = pic(s); }
    load();
    left = unsaved();
    go_home();
    printf("mattoncini ready after %u ms\n", SDL_GetTicks());
    fflush(stdout);
    draw();
    int grab = 0, gx = 0, gy = 0, gpx = 0, gpy = 0, moved = 0;         /* pulling the table: 1 left button on the sky, 2 right button */
    for (;;) {
        SDL_Event ev;
        int again = 0, some = 0;
        int busy = falling >= 0 || watching || (finished_at && mode == COPY), blinking = mode == COPY && !finished_at && nneed;
        if (SDL_WaitEventTimeout(&ev, busy ? 15 : blinking ? 175 : 250)) do switch (ev.type) {
            case SDL_QUIT: put_back(); store(); return 0;
            case SDL_WINDOWEVENT: again = 1; break;
            case SDL_KEYDOWN: if (!key(&ev.key)) { store(); return 0; } again = 1; break;
            case SDL_MOUSEMOTION: {
                if (abs(ev.motion.x - mx) + abs(ev.motion.y - my) > 0) still = 0;
                mx = ev.motion.x; my = ev.motion.y;
                if (grab) {
                    if (!moved && abs(mx - gx) + abs(my - gy) < 8) break;
                    moved = 1; land(); panx = gpx + mx - gx; pany = gpy + my - gy; some = 2; break;
                }
                int h = at(mx, my);
                if (h != hover) { int o = hover; hover = h; if (SDL_max(h, o) >= base_items && SDL_min(h, o) < 0 && (mode == FREE || mode == COPY)) some |= 1; else again = 1; }
                some |= 1; break; }
            case SDL_MOUSEBUTTONUP:
                if (grab == 2 && !moved && ev.button.button == SDL_BUTTON_RIGHT) { mx = ev.button.x; my = ev.button.y; right_click(); again = 1; }
                grab = 0; break;
            case SDL_MOUSEWHEEL:                /* closer and farther, as in every program; turning is R */
                if (!ev.wheel.y) break;
                if ((mode == FREE || mode == COPY) && !finished_at && !watching) press(ev.wheel.y > 0 ? K_IN : K_OUT, 0);
                else if (mode == OPEN && (ev.wheel.y > 0 ? page > 0 : (page + 1) * 6 < nworks)) press(K_PAGE, ev.wheel.y > 0 ? -1 : 1);
                again = 1; break;
            case SDL_MOUSEBUTTONDOWN: {
                mx = ev.button.x; my = ev.button.y;
                int i = at(mx, my), on = (mode == FREE || mode == COPY) && !finished_at && !watching && mx >= table_x() && mx < table_x() + SW && my >= SY && my < SY + SH;
                if (ev.button.button == SDL_BUTTON_RIGHT && on && i < 0) { grab = 2; moved = 0; gx = mx; gy = my; gpx = panx; gpy = pany; break; }
                if (ev.button.button != SDL_BUTTON_LEFT) break;
                if (i >= 0) { if (!press(items[i].kind, items[i].arg)) { store(); return 0; } hover = -1; draw(); hover = at(mx, my); again = 1; break; }
                if (!on) break;
                land();
                aim();
                if (!under && !ghost.ok) { grab = 1; moved = 0; gx = mx; gy = my; gpx = panx; gpy = pany; break; }
                if (mode == COPY || tool == PUT || carrying) place(); else use_tool();
                still = falling >= 0; ghost.ok = 0; again = 1; break; }
        } while (SDL_PollEvent(&ev));
        Uint32 t = SDL_GetTicks();
        if (some == 2) whole_table();
        if (falling >= 0) {
            some |= 1;
            if (t - fall_at >= 110) {
                land(); sound(0); again = 1;
                if (mode == COPY) { static int shown_step, shown_model; if (shown_step != mstep || shown_model != model || finished_at) { make_step_pic(); shown_step = mstep; shown_model = model; } if (finished_at) { sound(3); ghost.ok = 0; } }
            }
        }
        if (watching && t - watch_at >= (Uint32)SDL_clamp(6000 / k.b.n, 20, 260)) {
            watch_at = t;
            if (watched.n < k.b.n) { Piece p = k.b.p[watched.n]; watched.p[watched.n++] = p; one_piece(&p); sound(0); some |= 1; }
            else if (watching++ > 3) { watching = 0; cur = &k.b; whole_table(); again = 1; }
        }
        if (mode == COPY && finished_at && falling < 0 && finish_turn < 4 && t - finished_at > (Uint32)(1200 + finish_turn * 900)) { finish_turn++; S.view = (S.view + 1) & 3; whole_table(); some |= 1; }
        if (toast_end && SDL_TICKS_PASSED(t, toast_end)) { toast_end = 0; again = 1; }
        if (mode == COPY && blinking) { static Uint32 b; if (t / 350 != b) { b = t / 350; some |= 1; } }
        if (dirty_store && t - changed_at > 8000 && !carrying && falling < 0) store();
        if (mode == FREE || mode == COPY) {
            typeof(ghost) g0 = ghost;
            int u0 = under;
            if ((again || some) && !grab) aim();
            if (again) draw(); else if (some && (falling >= 0 || watching || some == 2 || blinking || finished_at || u0 != under || memcmp(&g0, &ghost, sizeof ghost) || hover >= base_items || nitems != base_items)) { if ((scr = SDL_GetWindowSurface(win))) show_table(); }
        } else if (again) draw();
        if (trace) { static int n0 = -1, m0 = -1, s0 = -1; if (n0 != cur->n || m0 != mode || s0 != mstep) { printf("mode %d pieces %d step %d needed %d\n", n0 = cur->n, (m0 = mode, cur->n), s0 = mstep, nneed); fflush(stdout); } }
    }
}
