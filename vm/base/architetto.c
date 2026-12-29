/* Architetto: draw the plan of a house on a grid, then see it as a model from a fixed angle.
   Nothing moves by itself: the picture is made again only after a change, so a slow computer is enough. */
#include "kit.h"

#define VX 104                                  /* the drawing area in the window */
#define VY 72
#define VW 584
#define VH 400
#define GX 12                                   /* the land, in metres */
#define GY 8
#define GM 12
#define MAXIT 150
#define UNDO 60
#define MARK "EEECASA1"
#define WH 1.75f                                /* height of a wall, and of the slab above it */
#define SLAB .12f
#define THICK .14f

typedef struct { Uint8 type, level, x, y, rot; } Piece;     /* x,y in half metres */
typedef struct {
    Uint8 cell[2][GY][GX], paint[2][GY][GX];                /* floor (0 = no room) and wall colour */
    Uint8 h[2][GY + 1][GX], v[2][GY][GX + 1];               /* on the grid lines: 0, WALL, DOOR, WINDOW */
    Uint8 ext[2], roof[2], n;
    Piece it[MAXIT];
} House;                                                    /* only bytes: saved exactly as it is */
enum { NONE, WALL, DOOR, WINDOW };

typedef struct {                                            /* the house as seen after turning it */
    int nx, ny;
    Uint8 cell[2][GM][GM], paint[2][GM][GM], h[2][GM + 1][GM], v[2][GM][GM + 1];
    Uint32 cid[2][GM][GM], hid[2][GM + 1][GM], vid[2][GM][GM + 1];
    Piece it[MAXIT];
} View;

enum { STANZA, MURO, PORTA, FINESTRA, MOBILI, GIARDINO, PAVIMENTO, COLORE, TETTO, SPOSTA, GOMMA, NTOOL };
enum { B_HOME, B_ANNULLA, B_RIFAI, B_APRI, B_SALVA, B_INDIETRO, B_PRIMA, B_DOPO, NBTN };
enum { K_NONE, K_BTN, K_TOOL, K_MODE, K_LEVEL, K_TURN, K_MORE, K_FLOOR, K_COLOR, K_ROOF, K_PICK, K_WORK, K_NEW, K_SPIN };
enum { ID_CELL = 1, ID_ITEM, ID_H, ID_V, ID_EXT, ID_ROOF };
#define ID(k, l, i) ((Uint32)(k) << 24 | (Uint32)(l) << 16 | (Uint32)(i))

typedef struct { SDL_Rect r; int kind, arg; } Item;

static const char *TOOL[NTOOL] = {"Stanza", "Muro", "Porta", "Finestra", "Mobili", "Giardino", "Pavimento", "Colore", "Tetto", "Sposta", "Gomma"};
static const char *ICON[NTOOL] = {"a_stanza", "a_muro", "a_porta", "a_finestra", "a_mobili", "a_giardino", "a_pavimento", "a_colore", "a_tetto", "a_sposta", "a_gomma"};
static const char *HELP[NTOOL] = {"Trascina sul foglio per fare una stanza.", "Trascina lungo le righe per fare un muro.", "Clicca su un muro per mettere una porta.",
    "Clicca su un muro per mettere una finestra.", "", "", "Clicca su una stanza.", "Clicca su una stanza o sui muri fuori.", "Clicca sulla casa.",
    "Clicca una cosa per girarla, trascinala per spostarla.", "Clicca su una cosa per toglierla."};
static const int INPLAN[] = {STANZA, MURO, PORTA, FINESTRA, MOBILI, GIARDINO, SPOSTA, GOMMA};
static const int INMODEL[] = {MOBILI, GIARDINO, PAVIMENTO, COLORE, TETTO, SPOSTA, GOMMA};
static const char *BTN[NBTN] = {"b_home", "b_annulla", "b_rifai", "b_apri", "b_salva", "b_indietro", "b_prima", "b_dopo"};

#define NCOL 16
static const Uint32 COL[NCOL] = {0xffffff, 0xfff1d6, 0xffc52b, 0xffb36b, 0xe23c36, 0xff8fd0, 0xb9a2ff, 0x8b5cf0, 0x6fd3ff, 0x2f6df4, 0x9be05a, 0x34b257, 0xc98a3d, 0x8a5a2b, 0x9aa6c4, 0x4a4f6e};
#define NFLOOR 10
static const Uint32 FLO[NFLOOR + 1][2] = {{0, 0}, {0xf0c98a, 0xd9ab63}, {0xb87a45, 0x9c6334}, {0xffe9b8, 0xf0d596}, {0xb5e4f5, 0x8fd0ea}, {0xf4f1fa, 0xd8d0e6},
    {0xffc2dc, 0}, {0xc9b2f2, 0}, {0xb5e0a0, 0}, {0xb5552f, 0x9c4526}, {0x9aa6c4, 0x8792b3}};       /* two colours: planks (1, 2) or tiles */
#define NROOF 6
static const Uint32 ROO[NROOF] = {0xd9402f, 0x2f6df4, 0x8a5a2b, 0x34a05c, 0x5a6080, 0};             /* the last one is a terrace */

/* ---------------------------------------------------------------- the pieces, made of boxes and balls */
typedef struct { float x0, y0, z0, x1, y1, z1; Uint32 c; int ball; } Box;
#define MAXBOX 24
static Box *bx;
static int nb;
static void B(float x0, float y0, float z0, float x1, float y1, float z1, Uint32 c) { if (nb < MAXBOX) bx[nb++] = (Box){x0, y0, z0, x1, y1, z1, c, 0}; }
static void O(float x, float y, float z, float r, Uint32 c) { if (nb < MAXBOX) bx[nb++] = (Box){x - r, y - r, z - r, x + r, y + r, z + r, c, 1}; }
#define WOOD 0xc98a3d
#define DWOOD 0x8a5a2b
#define SNOW 0xffffff

static void divano(void) { B(.05, .05, 0, 1.95, .3, .8, 0x2f9df4); B(.05, .3, 0, .27, .95, .58, 0x2f9df4); B(.27, .3, 0, 1.73, .95, .38, 0x5cb6ff); B(1.73, .3, 0, 1.95, .95, .58, 0x2f9df4); }
static void poltrona(void) { B(.1, .08, 0, .9, .3, .8, 0xff7a3d); B(.1, .3, 0, .28, .9, .55, 0xff7a3d); B(.28, .3, 0, .72, .9, .38, 0xffa070); B(.72, .3, 0, .9, .9, .55, 0xff7a3d); }
static void legs(float x0, float y0, float x1, float y1, float z) { B(x0, y0, 0, x0 + .09, y0 + .09, z, DWOOD); B(x1 - .09, y0, 0, x1, y0 + .09, z, DWOOD); B(x0, y1 - .09, 0, x0 + .09, y1, z, DWOOD); B(x1 - .09, y1 - .09, 0, x1, y1, z, DWOOD); }
static void tavolo(void) { legs(.1, .1, 1.4, .9, .5); B(.05, .05, .5, 1.45, .95, .6, WOOD); }
static void sedia(void) { B(.06, .06, 0, .44, .44, .32, 0xe23c36); B(.06, .06, .32, .44, .13, .7, 0xb92420); }
static void letto(void) { B(.05, .02, 0, .95, .1, .7, WOOD); B(.05, .1, 0, .95, 1.95, .25, WOOD); B(.08, .1, .25, .92, .62, .45, SNOW); B(.18, .16, .45, .82, .5, .56, 0xeaf4ff); B(.05, .62, .25, .95, 1.93, .5, 0xe23c36); }
static void lettone(void) { B(.05, .02, 0, 1.45, .1, .75, WOOD); B(.05, .1, 0, 1.45, 1.95, .25, WOOD); B(.08, .1, .25, 1.42, .62, .45, SNOW); B(.14, .16, .45, .7, .5, .56, 0xeaf4ff); B(.8, .16, .45, 1.36, .5, .56, 0xeaf4ff); B(.05, .62, .25, 1.45, 1.93, .5, 0x8b5cf0); }
static void armadio(void) { B(.03, .04, 0, .97, .44, 1.45, WOOD); B(.08, .44, .08, .48, .47, 1.38, 0xdba35a); B(.52, .44, .08, .92, .47, 1.38, 0xdba35a); B(.42, .47, .65, .46, .49, .85, 0xffd45c); B(.54, .47, .65, .58, .49, .85, 0xffd45c); }
static void libreria(void) { B(.03, .04, 0, .97, .4, 1.35, WOOD); B(.1, .4, .1, .5, .43, .38, 0xe23c36); B(.5, .4, .1, .85, .43, .34, 0x2f9df4); B(.1, .4, .5, .4, .43, .78, 0x34b257); B(.45, .4, .5, .9, .43, .75, 0xffc52b); B(.1, .4, .92, .65, .43, 1.2, 0x8b5cf0); B(.7, .4, .92, .88, .43, 1.16, 0xff8fd0); }
static void scrivania(void) { legs(.06, .06, 1.44, .92, .5); B(.03, .03, .5, 1.47, .95, .58, WOOD); B(.62, .3, .58, .88, .42, .66, 0x9aa6c4); B(.4, .3, .66, 1.1, .37, 1.1, 0x1d1d2b); B(.45, .37, .71, 1.05, .39, 1.05, 0x6fd3ff); B(.45, .6, .58, 1.05, .8, .61, 0xf1e8fb); }
static void tele(void) { B(.05, .05, 0, 1.45, .45, .35, DWOOD); B(.65, .2, .35, .85, .32, .42, 0x4a4f6e); B(.15, .22, .42, 1.35, .3, 1.1, 0x1d1d2b); B(.21, .3, .48, 1.29, .32, 1.04, 0x3d6f9e); }
static void cucina(void) { B(0, .03, 0, 1, .48, .6, SNOW); B(0, .03, .6, 1, .5, .67, 0x8b5cf0); B(.25, .12, .67, .75, .4, .68, 0x9aa6c4); B(.47, .06, .67, .53, .12, .9, 0xc3cbe2); }
static void fornelli(void) { B(0, .03, 0, 1, .48, .6, 0xc3cbe2); B(.15, .48, .1, .85, .5, .45, 0x4a4f6e); B(0, .03, .6, 1, .5, .67, 0x1d1d2b); B(.12, .14, .67, .4, .38, .69, 0xe23c36); B(.6, .14, .67, .88, .38, .69, 0x6a6f8e); }
static void frigo(void) { B(.04, .04, 0, .46, .46, 1.3, 0xdfe6f2); B(.05, .46, .5, .45, .48, 1.27, 0xf4f7fc); B(.05, .46, .04, .45, .48, .46, 0xf4f7fc); B(.09, .48, .6, .12, .5, .85, 0x9aa6c4); }
static void vasca(void) { B(.08, .06, 0, .92, 1.94, .5, SNOW); B(.2, .18, .5, .8, 1.82, .51, 0x6fd3ff); B(.44, .06, .5, .56, .14, .72, 0xc3cbe2); }
static void doccia(void) { B(.05, .05, 0, .95, .95, .1, SNOW); B(.12, .12, .1, .88, .88, .11, 0xb5e4f5); B(.46, .06, .1, .54, .13, 1.5, 0xc3cbe2); B(.36, .06, 1.5, .64, .4, 1.56, 0xc3cbe2); }
static void water(void) { B(.08, .04, 0, .42, .2, .75, SNOW); B(.12, .2, 0, .38, .62, .36, SNOW); B(.09, .2, .36, .41, .66, .42, 0xdfe6f2); }
static void lavandino(void) { B(.18, .1, 0, .32, .3, .5, 0xdfe6f2); B(.03, .03, .5, .47, .45, .62, SNOW); B(.1, .14, .62, .4, .39, .63, 0x6fd3ff); }
static void pianta(void) { B(.13, .13, 0, .37, .37, .3, 0xe07a3d); O(.25, .25, .55, .22, 0x34b257); O(.25, .25, .85, .15, 0x4cc05c); }
static void lampada(void) { B(.15, .15, 0, .35, .35, .05, 0x4a4f6e); B(.225, .225, .05, .275, .275, 1.05, 0x4a4f6e); B(.1, .1, 1.05, .4, .4, 1.35, 0xffe07a); }
static void tappeto(void) { B(.05, .05, 0, 1.95, 1.45, .01, 0xff8fa8); B(.18, .18, .01, 1.82, 1.32, .012, 0xffd1dc); }
static void scala(void) { for (int i = 0; i < 9; i++) B(.08, 2.9 - (i + 1) * .32, 0, .92, 2.9 - i * .32, .2 * (i + 1), i % 2 ? 0xffd986 : 0xe8b45c); }
static void albero(void) { B(.43, .43, 0, .57, .57, .8, DWOOD); O(.5, .5, 1.25, .45, 0x34b257); O(.46, .46, 1.8, .32, 0x4cc05c); }
static void abete(void) { B(.43, .43, 0, .57, .57, .35, DWOOD); for (int i = 0; i < 5; i++) { float r = .42f - i * .085f; B(.5f - r, .5f - r, .35f + i * .3f, .5f + r, .5f + r, .65f + i * .3f, i % 2 ? 0x2f9a55 : 0x25834a); } }
static void cespuglio(void) { O(.25, .25, .22, .22, 0x34b257); }
static void fiori(void) { B(.03, .03, 0, .47, .47, .1, 0x34b257); O(.14, .15, .2, .07, 0xff8fd0); O(.35, .13, .22, .07, 0xffc52b); O(.13, .36, .22, .07, 0xe23c36); O(.35, .36, .2, .07, SNOW); }
static void piscina(void) { B(.02, .02, 0, 2.98, 1.98, .04, 0xe6dcf3); B(.18, .18, .04, 2.82, 1.82, .042, 0x5fc8f5); B(.35, .35, .042, 1.6, .6, .044, 0xa4e2fc); }
static void steccato(void) { for (int i = 0; i < 4; i++) B(.06 + i * .25, .02, 0, .19 + i * .25, .06, .55, SNOW); B(0, .06, .15, 1, .09, .23, 0xe9e3f3); B(0, .06, .36, 1, .09, .44, 0xe9e3f3); }
static void vialetto(void) { B(0, 0, 0, 1, 1, .01, 0xe8d5b4); B(.08, .08, .01, .47, .47, .012, 0xd8c096); B(.53, .53, .01, .92, .92, .012, 0xd8c096); }
static void panchina(void) { B(.08, .1, 0, .16, .45, .28, 0x4a4f6e); B(1.34, .1, 0, 1.42, .45, .28, 0x4a4f6e); B(.02, .1, .28, 1.48, .47, .35, WOOD); B(.02, .05, .35, 1.48, .1, .72, WOOD); }
static void macchina(void) { B(.2, .05, 0, .55, .15, .25, 0x1d1d2b); B(1.45, .05, 0, 1.8, .15, .25, 0x1d1d2b); B(.05, .1, .12, 1.95, .9, .42, 0xe23c36); B(.2, .85, 0, .55, .95, .25, 0x1d1d2b); B(1.45, .85, 0, 1.8, .95, .25, 0x1d1d2b); B(.5, .15, .42, 1.45, .85, .72, 0x8fdcff); B(.48, .13, .72, 1.47, .87, .78, 0xe23c36); B(1.95, .2, .22, 1.97, .35, .34, 0xffe07a); B(1.95, .65, .22, 1.97, .8, .34, 0xffe07a); }
static void altalena(void) { B(.05, .1, 0, .13, .18, 1.2, 0xe23c36); B(.05, .82, 0, .13, .9, 1.2, 0xe23c36); B(1.87, .1, 0, 1.95, .18, 1.2, 0xe23c36); B(1.87, .82, 0, 1.95, .9, 1.2, 0xe23c36); B(.05, .1, 1.2, .13, .9, 1.27, 0xe23c36); B(1.87, .1, 1.2, 1.95, .9, 1.27, 0xe23c36); B(.05, .46, 1.27, 1.95, .54, 1.35, 0xffc52b);
    for (int i = 0; i < 2; i++) { float x = .4 + i * .7; B(x, .48, .34, x + .03, .52, 1.27, 0x6a6f8e); B(x + .42, .48, .34, x + .45, .52, 1.27, 0x6a6f8e); B(x - .02, .38, .28, x + .47, .62, .34, 0x2f9df4); } }

enum { R_LIV = 1, R_BED, R_KIT, R_BATH, R_STUDY };          /* what a piece says about its room */
enum { FLAT = 1, OUT = 2 };                                 /* lies on the floor; only outside */
typedef struct { const char *name; Uint8 w, l, flags, room; void (*make)(void); } Kind;
static const Kind KIND[] = {
    {"Divano", 4, 2, 0, R_LIV, divano}, {"Poltrona", 2, 2, 0, R_LIV, poltrona}, {"Tavolo", 3, 2, 0, 0, tavolo}, {"Sedia", 1, 1, 0, 0, sedia}, {"Tappeto", 4, 3, FLAT, 0, tappeto},
    {"Letto", 2, 4, 0, R_BED, letto}, {"Lettone", 3, 4, 0, R_BED, lettone}, {"Armadio", 2, 1, 0, 0, armadio}, {"Libreria", 2, 1, 0, 0, libreria}, {"Scrivania", 3, 2, 0, R_STUDY, scrivania},
    {"Cucina", 2, 1, 0, R_KIT, cucina}, {"Fornelli", 2, 1, 0, R_KIT, fornelli}, {"Frigo", 1, 1, 0, R_KIT, frigo}, {"Televisore", 3, 1, 0, R_LIV, tele}, {"Scala", 2, 6, 0, 0, scala},
    {"Vasca", 2, 4, 0, R_BATH, vasca}, {"Doccia", 2, 2, 0, R_BATH, doccia}, {"Water", 1, 2, 0, R_BATH, water}, {"Lavandino", 1, 1, 0, R_BATH, lavandino}, {"Lampada", 1, 1, 0, 0, lampada},
    {"Albero", 2, 2, OUT, 0, albero}, {"Abete", 2, 2, OUT, 0, abete}, {"Cespuglio", 1, 1, 0, 0, cespuglio}, {"Fiori", 1, 1, 0, 0, fiori}, {"Pianta", 1, 1, 0, 0, pianta},
    {"Piscina", 6, 4, OUT | FLAT, 0, piscina}, {"Vialetto", 2, 2, OUT | FLAT, 0, vialetto}, {"Steccato", 2, 1, OUT, 0, steccato}, {"Panchina", 3, 1, 0, 0, panchina}, {"Macchina", 4, 2, OUT, 0, macchina}, {"Altalena", 4, 2, OUT, 0, altalena}};
#define NKIND ((int)SDL_arraysize(KIND))
#define NHOME 20                                /* the first ones are furniture, the others for the garden */
#define STAIRS 14
static Box boxes[NKIND][4][MAXBOX];
static Uint8 nbox[NKIND];

/* ---------------------------------------------------------------- state */
static House ho, past[UNDO];
static int upos, ulow, uhigh;
static View vw;
static int model, lv, turn, tool = STANZA, kind, gkind = 20, rot, flo = 1, col = 1, roo, picking, opening, page;
static int hover = -1, down, mx, my, dirty = 1, saved = 1;
static float dx0, dy0;
static Piece held;
static int holding;                             /* moving a piece that is already in the house */
static int sel = -1, grab, gx, gy;              /* "Sposta": the chosen piece, and where the button went down on it */
static Uint32 changed_at;
static char name[256];
static Item items[64];
static int nitems;
static SDL_Surface *view, *sprite, *btn[NBTN][2], *icon[NTOOL], *thumbs[8], *card, *card_f, *bg_plain, *turn_pic, *spin[2];
static int sprite_key = -1, spx, spy;
static TTF_Font *f13;

/* ---------------------------------------------------------------- flat drawing, twice as large and then halved: smooth edges */
#define BW (VW * 2)
#define BH (VH * 2)
static Uint32 big[BW * BH];
static int ids;                                 /* draw "what is here" numbers instead of colours */
static Uint32 cur;
static float T = 48, OX, OY;
static int iso;

static Uint32 sh(Uint32 c, float k)
{
    int o = 0;
    for (int s = 16; s >= 0; s -= 8) { int v = (c >> s) & 255; v = k <= 1 ? (int)(v * k) : (int)(v + (255 - v) * (k - 1)); o = o << 8 | v; }
    return (Uint32)o;
}
typedef struct { float x, y; } P2;
static P2 at3(float x, float y, float z)
{
    if (!iso) return (P2){2 * (OX + x * T), 2 * (OY + y * T)};
    return (P2){2 * (OX + (x - y) * T / 2), 2 * (OY + (x + y) * T / 4 - z * T * .62f)};
}
static void poly(const P2 *p, int n, Uint32 c)  /* convex */
{
    float lo = 1e9, hi = -1e9;
    if (ids) c = cur;
    for (int i = 0; i < n; i++) { lo = SDL_min(lo, p[i].y); hi = SDL_max(hi, p[i].y); }
    int y0 = SDL_max(0, (int)ceilf(lo - .5f)), y1 = SDL_min(BH - 1, (int)ceilf(hi - .5f) - 1);
    for (int y = y0; y <= y1; y++) {
        float q = y + .5f, a = 1e9, b = -1e9;
        for (int i = 0; i < n; i++) {
            P2 s = p[i], e = p[i + 1 < n ? i + 1 : 0];
            if ((s.y <= q) == (e.y <= q)) continue;
            float x = s.x + (q - s.y) * (e.x - s.x) / (e.y - s.y);
            a = SDL_min(a, x); b = SDL_max(b, x);
        }
        int x0 = SDL_max(0, (int)ceilf(a - .5f)), x1 = SDL_min(BW, (int)ceilf(b - .5f));
        for (Uint32 *o = big + y * BW + x0, *e = big + y * BW + x1; o < e; ) *o++ = c;
    }
}
static void quad(float ax, float ay, float az, float bx_, float by, float bz, float cx, float cy, float cz, float dx, float dy, float dz, Uint32 c)
{
    P2 p[4] = {at3(ax, ay, az), at3(bx_, by, bz), at3(cx, cy, cz), at3(dx, dy, dz)};
    poly(p, 4, c);
}
static void top(float x0, float y0, float x1, float y1, float z, Uint32 c) { quad(x0, y0, z, x1, y0, z, x1, y1, z, x0, y1, z, c); }
static void left(float x0, float x1, float y, float z0, float z1, Uint32 c) { if (iso) quad(x0, y, z0, x1, y, z0, x1, y, z1, x0, y, z1, c); }
static void right(float x, float y0, float y1, float z0, float z1, Uint32 c) { if (iso) quad(x, y0, z0, x, y1, z0, x, y1, z1, x, y0, z1, c); }
static void round_(float cx, float cy, float r, Uint32 c, Uint32 d)
{
    if (ids) c = d = cur;
    for (int y = SDL_max(0, (int)(cy - r)); y <= SDL_min(BH - 1, (int)(cy + r)); y++) {
        float v = y + .5f - cy, w2 = r * r - v * v;
        if (w2 <= 0) continue;
        float w = sqrtf(w2);
        for (int x = SDL_max(0, (int)ceilf(cx - w - .5f)); x < SDL_min(BW, (int)ceilf(cx + w - .5f)); x++) {
            float a = x + .5f - cx + r * .34f, b = v + r * .34f;
            big[y * BW + x] = a * a + b * b > r * r * 1.25f ? d : c;
        }
    }
}
static void box3(Box *b, float x, float y, float z)
{
    if (b->ball) {
        P2 p = at3(x + (b->x0 + b->x1) / 2, y + (b->y0 + b->y1) / 2, z + (b->z0 + b->z1) / 2);
        round_(p.x, p.y, (b->x1 - b->x0) * T, b->c, sh(b->c, .8f));
        return;
    }
    top(x + b->x0, y + b->y0, x + b->x1, y + b->y1, z + b->z1, sh(b->c, iso ? 1.25f : 1));
    left(x + b->x0, x + b->x1, y + b->y1, z + b->z0, z + b->z1, b->c);
    right(x + b->x1, y + b->y0, y + b->y1, z + b->z0, z + b->z1, sh(b->c, .78f));
}
static SDL_Surface *halve(SDL_Surface *s)
{
    if (!s) s = SDL_CreateRGBSurfaceWithFormat(0, VW, VH, 32, SDL_PIXELFORMAT_XRGB8888);
    for (int y = 0; s && y < VH; y++) {
        Uint32 *a = big + 2 * y * BW, *b = a + BW, *o = (Uint32 *)((Uint8 *)s->pixels + y * s->pitch);
        for (int x = 0; x < VW; x++, a += 2, b += 2)
            o[x] = ((((a[0] & 0xff00ff) + (a[1] & 0xff00ff) + (b[0] & 0xff00ff) + (b[1] & 0xff00ff) + 0x20002) >> 2) & 0xff00ff)
                 | ((((a[0] & 0xff00) + (a[1] & 0xff00) + (b[0] & 0xff00) + (b[1] & 0xff00) + 0x200) >> 2) & 0xff00);
    }
    return s;
}

/* ---------------------------------------------------------------- what is behind is drawn first */
typedef struct { float x0, y0, z0, x1, y1, z1; int what, level, a, b; } Obj;
#define MAXOBJ 800
static Obj obj[MAXOBJ];
static int nobj;
static int behind(const Obj *a, const Obj *b)
{
    const float e = .08f;
    int f = a->x1 <= b->x0 + e || a->y1 <= b->y0 + e || a->z1 <= b->z0 + .005f;
    int g = b->x1 <= a->x0 + e || b->y1 <= a->y0 + e || b->z1 <= a->z0 + .005f;
    return f && !g;
}
static void order(const Obj *o, int n, short *out)
{
    static Uint8 seen[MAXOBJ];
    static short stack[MAXOBJ], next[MAXOBJ];
    int k = 0;
    memset(seen, 0, n);
    for (int i = 0; i < n; i++) {
        if (seen[i]) continue;
        int d = 0;
        stack[0] = i; next[0] = 0; seen[i] = 1;
        while (d >= 0) {
            int c = stack[d], j = next[d];
            while (j < n && (seen[j] || !behind(&o[j], &o[c]))) j++;
            next[d] = j + 1;
            if (j < n) { seen[j] = 1; stack[++d] = j; next[d] = 0; }
            else { out[k++] = c; d--; }
        }
    }
}
static void make_pieces(void)                   /* every piece in its four directions, boxes already in order */
{
    for (int k = 0; k < NKIND; k++) for (int r = 0; r < 4; r++) {
        Box raw[MAXBOX];
        Obj o[MAXBOX];
        short s[MAXBOX];
        float w = KIND[k].w / 2.f, l = KIND[k].l / 2.f;
        bx = raw; nb = 0;
        KIND[k].make();
        for (int t = 0; t < r; t++) {
            for (int i = 0; i < nb; i++) { Box b = raw[i]; raw[i].x0 = l - b.y1; raw[i].x1 = l - b.y0; raw[i].y0 = b.x0; raw[i].y1 = b.x1; }
            float q = w; w = l; l = q;
        }
        for (int i = 0; i < nb; i++) { Box b = raw[i]; o[i] = (Obj){b.x0 + .04f, b.y0 + .04f, b.z0, b.x1 - .04f, b.y1 - .04f, b.z1, 0, 0, 0, 0}; }
        for (int i = 0; i < nb; i++) { if (o[i].x1 < o[i].x0) o[i].x0 = o[i].x1 = (raw[i].x0 + raw[i].x1) / 2; if (o[i].y1 < o[i].y0) o[i].y0 = o[i].y1 = (raw[i].y0 + raw[i].y1) / 2; }
        order(o, nb, s);
        for (int i = 0; i < nb; i++) boxes[k][r][i] = raw[s[i]];
        nbox[k] = nb;
    }
}
static int pw(const Piece *p) { return p->rot & 1 ? KIND[p->type].l : KIND[p->type].w; }
static int pl(const Piece *p) { return p->rot & 1 ? KIND[p->type].w : KIND[p->type].l; }
static void draw_piece(const Piece *p, float z) { for (int i = 0; i < nbox[p->type]; i++) box3(&boxes[p->type][p->rot & 3][i], p->x / 2.f, p->y / 2.f, z); }
static void draw_piece_plan(const Piece *p)     /* from above: low boxes first, each with a thin dark edge */
{
    const Box *b[MAXBOX];
    int n = nbox[p->type];
    float x = p->x / 2.f, y = p->y / 2.f, e = 1.2f / T;
    for (int i = 0; i < n; i++) { int j = i; for (; j && b[j - 1]->z1 > boxes[p->type][p->rot & 3][i].z1; j--) b[j] = b[j - 1]; b[j] = &boxes[p->type][p->rot & 3][i]; }
    for (int i = 0; i < n; i++) {
        const Box *q = b[i];
        if (q->ball) { P2 c = at3(x + (q->x0 + q->x1) / 2, y + (q->y0 + q->y1) / 2, 0); float r = (q->x1 - q->x0) * T; round_(c.x, c.y, r + 2, NIGHT, NIGHT); round_(c.x, c.y, r, q->c, sh(q->c, .85f)); continue; }
        if (q->z1 - q->z0 > .011f) top(x + q->x0 - e, y + q->y0 - e, x + q->x1 + e, y + q->y1 + e, 0, NIGHT);
        top(x + q->x0, y + q->y0, x + q->x1, y + q->y1, 0, q->c);
    }
}

/* ---------------------------------------------------------------- the house */
static int room(int l, int x, int y) { return x >= 0 && y >= 0 && x < GX && y < GY && ho.cell[l][y][x]; }
static int region(int l, int x, int y, Uint8 m[GY][GX])     /* the cells of one room; returns how many */
{
    int st[GX * GY * 4], n = 0, k = 0;
    memset(m, 0, GY * GX);
    if (!room(l, x, y)) return 0;
    m[y][x] = 1; st[n++] = y * GX + x;
    while (n) {
        int c = st[--n], u = c % GX, v = c / GX;
        k++;
        #define GO(a, b, wall) if (room(l, a, b) && !m[b][a] && !(wall)) { m[b][a] = 1; st[n++] = (b) * GX + (a); }
        GO(u - 1, v, ho.v[l][v][u]) GO(u + 1, v, ho.v[l][v][u + 1]) GO(u, v - 1, ho.h[l][v][u]) GO(u, v + 1, ho.h[l][v + 1][u])
    }
    return k;
}
static void turn_house(View *w, int k)
{
    memset(w, 0, sizeof *w);
    w->nx = GX; w->ny = GY;
    for (int l = 0; l < 2; l++) {
        for (int y = 0; y < GY; y++) for (int x = 0; x < GX; x++) { w->cell[l][y][x] = ho.cell[l][y][x]; w->paint[l][y][x] = ho.paint[l][y][x]; w->cid[l][y][x] = ID(ID_CELL, l, y * GX + x); }
        for (int y = 0; y <= GY; y++) for (int x = 0; x < GX; x++) { w->h[l][y][x] = ho.h[l][y][x]; w->hid[l][y][x] = ID(ID_H, l, y * GX + x); }
        for (int y = 0; y < GY; y++) for (int x = 0; x <= GX; x++) { w->v[l][y][x] = ho.v[l][y][x]; w->vid[l][y][x] = ID(ID_V, l, y * (GX + 1) + x); }
    }
    memcpy(w->it, ho.it, sizeof w->it);
    while (k--) {
        static View o;
        o = *w;
        int n = o.ny, m = o.nx;
        w->nx = n; w->ny = m;
        for (int l = 0; l < 2; l++) {
            for (int y = 0; y < n; y++) for (int x = 0; x < m; x++) { w->cell[l][x][n - 1 - y] = o.cell[l][y][x]; w->paint[l][x][n - 1 - y] = o.paint[l][y][x]; w->cid[l][x][n - 1 - y] = o.cid[l][y][x]; }
            for (int y = 0; y <= n; y++) for (int x = 0; x < m; x++) { w->v[l][x][n - y] = o.h[l][y][x]; w->vid[l][x][n - y] = o.hid[l][y][x]; }
            for (int y = 0; y < n; y++) for (int x = 0; x <= m; x++) { w->h[l][x][n - 1 - y] = o.v[l][y][x]; w->hid[l][x][n - 1 - y] = o.vid[l][y][x]; }
        }
        for (int i = 0; i < ho.n; i++) { Piece *p = &w->it[i], q = *p; p->x = 2 * n - q.y - pl(&q); p->y = q.x; p->rot = (q.rot + 1) & 3; }
    }
}

/* ---------------------------------------------------------------- the model */
enum { O_CUBE, O_FLOOR, O_H, O_V, O_ITEM, O_RAILH, O_RAILV };
static float base(int l) { return l * (WH + SLAB); }
static void addo(float x0, float y0, float z0, float x1, float y1, float z1, int what, int level, int a, int b) { if (nobj < MAXOBJ) obj[nobj++] = (Obj){x0, y0, z0, x1, y1, z1, what, level, a, b}; }
static int vr(int l, int x, int y) { return x >= 0 && y >= 0 && x < vw.nx && y < vw.ny && vw.cell[l][y][x]; }

static void floor_cell(float x, float y, float z, int f)
{
    top(x, y, x + 1, y + 1, z, FLO[f][0]);
    if (ids || !FLO[f][1]) return;
    if (f < 3) { for (int i = 1; i <= 2; i++) top(x, y + i / 2.f - .03f, x + 1, y + i / 2.f, z, FLO[f][1]); top(x + .3f, y, x + .33f, y + .5f, z, FLO[f][1]); top(x + .75f, y + .5f, x + .78f, y + 1, z, FLO[f][1]); }
    else { top(x, y, x + .5f, y + .5f, z, FLO[f][1]); top(x + .5f, y + .5f, x + 1, y + 1, z, FLO[f][1]); }
}
/* a window or a door painted on a wall: side 0 faces the lower left, 1 the lower right */
static void face(int side, float a, float b, float z0, float z1, float at, Uint32 c, float off)
{
    if (side) right(at + off, a, b, z0, z1, sh(c, .82f)); else left(a, b, at + off, z0, z1, c);
}
static void opening_on(int side, float a, float at, float z, int what)
{
    if (ids || what < DOOR) return;
    if (what == WINDOW) {
        face(side, a + .12f, a + .88f, z + .6f, z + 1.38f, at, SNOW, .01f);
        face(side, a + .19f, a + .47f, z + .67f, z + 1.31f, at, 0x8fdcff, .01f); face(side, a + .53f, a + .81f, z + .67f, z + 1.31f, at, 0x8fdcff, .01f);
    } else {
        face(side, a + .12f, a + .88f, z, z + 1.45f, at, SNOW, .01f); face(side, a + .19f, a + .81f, z, z + 1.38f, at, DWOOD, .01f);
        face(side, a + .28f, a + .72f, z + .75f, z + 1.25f, at, 0xa8742f, .01f); face(side, a + .28f, a + .72f, z + .15f, z + .6f, at, 0xa8742f, .01f);
        face(side, a + .72f, a + .78f, z + .62f, z + .7f, at, SUN, .01f);
    }
}
/* roof: the height of a point is its distance from the edge, so every shape of house gets its own slopes */
#define RN (2 * GM + 1)
static float rz[2][RN][RN], rx_[2][RN][RN], ry_[2][RN][RN];
static int roofed(int l, int x, int y) { return vr(l, x, y) && (l == 1 || !vr(1, x, y)); }
static void make_roof(int l)
{
    for (int j = 0; j <= 2 * vw.ny; j++) for (int i = 0; i <= 2 * vw.nx; i++) {
        float d = 99;
        for (int y = -1; y <= vw.ny; y++) for (int x = -1; x <= vw.nx; x++) {
            if (vr(l, x, y)) continue;                      /* the part under the upper floor does not count as edge */
            float a = SDL_max(SDL_max(x - i / 2.f, i / 2.f - x - 1), SDL_max(y - j / 2.f, j / 2.f - y - 1));
            d = SDL_min(d, SDL_max(a, 0));
        }
        int sx = 0, sy = 0;
        if (d == 0) for (int b = -1; b <= 1; b += 2) for (int a = -1; a <= 1; a += 2)
            if (!vr(l, (int)floorf((i + a * .5f) / 2), (int)floorf((j + b * .5f) / 2))) { sx += a; sy += b; }
        rx_[l][j][i] = i / 2.f + ((sx > 0) - (sx < 0)) * .22f; ry_[l][j][i] = j / 2.f + ((sy > 0) - (sy < 0)) * .22f;
        rz[l][j][i] = SDL_min(d, 3.f) * .5f - (d == 0 ? .1f : 0);
    }
}
static void roof_cell(int l, int x, int y, float z)
{
    Uint32 c = ROO[ho.roof[l]];
    for (int k = 0; k < 4; k++) {
        int i = 2 * x + (k & 1), j = 2 * y + (k >> 1);
        P2 p[4], t[3];
        float h[4];
        const int I[4] = {i, i + 1, i + 1, i}, J[4] = {j, j, j + 1, j + 1};
        for (int q = 0; q < 4; q++) { h[q] = rz[l][J[q]][I[q]]; p[q] = at3(rx_[l][J[q]][I[q]], ry_[l][J[q]][I[q]], z + h[q]); }
        int cut = fabsf(h[1] - h[3]) < .01f;                /* fold along 0-2, otherwise along 1-3 */
        const int A[2][2][3] = {{{0, 1, 3}, {1, 2, 3}}, {{0, 1, 2}, {0, 2, 3}}};
        for (int q = 0; q < 2; q++) {
            const int *v = A[cut][q];
            float gx, gy;                                   /* slope of this triangle */
            if (cut) { if (q == 0) { gx = h[1] - h[0]; gy = h[2] - h[1]; } else { gx = h[2] - h[3]; gy = h[3] - h[0]; } }
            else { if (q == 0) { gx = h[1] - h[0]; gy = h[3] - h[0]; } else { gx = h[2] - h[3]; gy = h[2] - h[1]; } }
            float s = gy < -.05f && gy <= gx ? 1.1f : gx < -.05f ? .78f : gx > .05f && gx >= gy ? 1.28f : gy > .05f ? 1.18f : 1.22f;
            for (int w = 0; w < 3; w++) t[w] = p[v[w]];
            poly(t, 3, sh(c, s));
        }
    }
}
static void draw_obj(const Obj *o)
{
    int l = o->level, a = o->a, b = o->b;
    float z = base(l);
    if (o->what == O_ITEM) { cur = ID(ID_ITEM, 0, a); draw_piece(&vw.it[a], z); return; }
    if (o->what == O_FLOOR) {
        cur = vw.cid[l][b][a];
        floor_cell(a, b, z, vw.cell[l][b][a]);
        return;
    }
    if (o->what == O_CUBE) {                                /* a closed piece of house */
        Uint32 c = COL[ho.ext[l]];
        for (int s = 0; s < 2; s++) {
            if (s ? vr(l, a + 1, b) : vr(l, a, b + 1)) continue;
            int w = s ? vw.v[l][b][a + 1] : vw.h[l][b + 1][a];
            float u = s ? b : a, at = s ? a + 1 : b + 1;
            cur = ID(ID_EXT, l, 0);
            face(s, u, u + 1, z, z + WH, at, w ? c : MAUVE, 0);
            if (!ids && w) { if (!l) face(s, u, u + 1, z, z + .16f, at, sh(c, .8f), 0); opening_on(s, u, at, z, w); }
            face(s, u, u + 1, z + WH, z + WH + SLAB, at, 0xb9a2ff, 0);
        }
        if (l == 0 && vr(1, a, b)) return;
        cur = ID(ID_ROOF, l, 0);
        if (ho.roof[l] == NROOF - 1) { top(a, b, a + 1, b + 1, z + WH + SLAB, 0xe6dcf3); if (!ids) { top(a + .04f, b + .04f, a + .96f, b + .96f, z + WH + SLAB, 0xd9ccec); } }
        else roof_cell(l, a, b, z + WH + SLAB);
        return;
    }
    if (o->what == O_RAILH || o->what == O_RAILV) {
        int v = o->what == O_RAILV;
        cur = ID(ID_ROOF, l, 0);
        z += WH + SLAB;
        for (int i = 0; i < 4; i++) { float q = i * .3f + .02f; Box k = v ? (Box){-.02f, q, 0, .04f, q + .06f, .5f, SNOW, 0} : (Box){q, -.02f, 0, q + .06f, .04f, .5f, SNOW, 0}; box3(&k, o->x0, o->y0, z); }
        Box k = v ? (Box){-.03f, 0, .5f, .05f, 1.02f, .57f, SNOW, 0} : (Box){0, -.03f, .5f, 1.02f, .05f, .57f, SNOW, 0};
        box3(&k, o->x0, o->y0, z);
        return;
    }
    /* walls of the open floor: high at the back, low in front so that the rooms can be seen */
    int v = o->what == O_V, w = v ? vw.v[l][b][a] : vw.h[l][b][a];
    int front = v ? vr(l, a, b) : vr(l, a, b), back = v ? vr(l, a - 1, b) : vr(l, a, b - 1);
    Uint32 out = COL[ho.ext[l]], c = front ? COL[vw.paint[l][b][a]] : out;
    float h = o->z1 - o->z0;
    cur = v ? vw.vid[l][b][a] : vw.hid[l][b][a];
    if (front && ids && tool == COLORE) cur = vw.cid[l][b][a];
    else if (!front && back && ids && tool == COLORE) cur = ID(ID_EXT, l, 0);
    if (w == DOOR && h < 1) { if (v) top(a - THICK / 2, b, a + THICK / 2, b + 1, z, 0xe6dcf3); else top(a, b - THICK / 2, a + 1, b + THICK / 2, z, 0xe6dcf3); return; }
    float x0 = o->x0, y0 = o->y0, x1 = o->x1, y1 = o->y1;
    top(x0, y0, x1, y1, z + h, h > 1 ? NIGHT : 0xfbf7ff);
    left(x0, x1, y1, z, z + h, v ? sh(out, .95f) : c);
    right(x1, y0, y1, z, z + h, sh(v ? c : out, .82f));
    if (h > 1) opening_on(v, v ? b : a, v ? x1 : y1, z, w);
    else if (w == WINDOW && !ids) { if (v) top(a - .03f, b + .1f, a + .03f, b + .9f, z + h, 0x6fd3ff); else top(a + .1f, b - .03f, a + .9f, b + .03f, z + h, 0x6fd3ff); }
}
static void sky(int day)
{
    for (int y = 0; y < BH; y++) {
        Uint32 c = ids ? 0 : day ? mix(0x6fc6ff, 0xd6f1ff, y * 255 / BH) & 0xffffff : mix(0x59237c, 0x7d4fa3, y * 255 / BH) & 0xffffff;
        for (Uint32 *o = big + y * BW, *e = o + BW; o < e; ) *o++ = c;
    }
    if (!day || ids) return;
    round_(1040, 100, 50, SUN, SUN);
    round_(830, 118, 34, SNOW, SNOW); round_(880, 92, 46, SNOW, SNOW); round_(930, 116, 36, SNOW, SNOW);
    P2 q[4] = {{830, 118}, {930, 118}, {930, 152}, {830, 152}};
    poly(q, 4, SNOW);
}
static void model_place(void) { iso = 1; T = 48; OX = VW / 2 - (vw.nx - vw.ny) * T / 4; OY = 138; }

static void render_model(int level)             /* level 2: closed, with the roof */
{
    static short s[MAXOBJ];
    turn_house(&vw, turn);
    model_place();
    sky(level == 2);
    cur = 0;
    top(-.4f, -.4f, vw.nx + .4f, vw.ny + .4f, 0, 0x8fdc6f);
    left(-.4f, vw.nx + .4f, vw.ny + .4f, -.25f, 0, 0x6fb653); right(vw.nx + .4f, -.4f, vw.ny + .4f, -.25f, 0, 0x5a9a43);
    nobj = 0;
    for (int l = 0; l < 2; l++) {
        int closed = level > l;
        if (l > level) break;
        if (closed) make_roof(l);
        for (int y = 0; y < vw.ny; y++) for (int x = 0; x < vw.nx; x++) {
            if (!vr(l, x, y)) continue;
            float z = base(l);
            if (closed) {
                addo(x, y, z, x + 1, y + 1, z + WH, O_CUBE, l, x, y);
                if (ho.roof[l] == NROOF - 1 && roofed(l, x, y)) {
                    float r = z + WH + SLAB;
                    if (!vr(l, x, y - 1)) addo(x, y, r, x + 1, y + .04f, r + .5f, O_RAILH, l, 0, 0);
                    if (!vr(l, x - 1, y)) addo(x, y, r, x + .04f, y + 1, r + .5f, O_RAILV, l, 0, 0);
                    if (!vr(l, x, y + 1)) addo(x, y + .96f, r, x + 1, y + 1, r + .5f, O_RAILH, l, 0, 0);
                    if (!vr(l, x + 1, y)) addo(x + .96f, y, r, x + 1, y + 1, r + .5f, O_RAILV, l, 0, 0);
                }
            } else if (l) addo(x, y, z, x + 1, y + 1, z, O_FLOOR, l, x, y);
            else { cur = vw.cid[0][y][x]; floor_cell(x, y, 0, vw.cell[0][y][x]); }
        }
        for (int y = 0; y <= vw.ny; y++) for (int x = 0; x <= vw.nx; x++) for (int v = 0; v < 2; v++) {
            if (v ? y == vw.ny : x == vw.nx) continue;
            if (!(v ? vw.v[l][y][x] : vw.h[l][y][x])) continue;
            int f = vr(l, x, y), b = v ? vr(l, x - 1, y) : vr(l, x, y - 1);
            if (closed && (f || b)) continue;               /* part of a closed cube */
            float z = base(l), h = f && !b ? WH : !f && !b ? .8f : .42f, e = THICK / 2;
            if (h == WH) { if (v) addo(x - THICK, y, z, x, y + 1, z + h, O_V, l, x, y); else addo(x, y - THICK, z, x + 1, y, z + h, O_H, l, x, y); }
            else if (v) addo(x - e, y - e, z, x + e, y + 1 + e, z + h, O_V, l, x, y);
            else addo(x - e, y - e, z, x + 1 + e, y + e, z + h, O_H, l, x, y);
        }
    }
    for (int pass = 0; pass < 2; pass++) for (int i = 0; i < ho.n; i++) {
        Piece *p = &vw.it[i];
        int l = p->level, x = p->x / 2, y = p->y / 2;
        if (l > level || (l == 0 && level > 0 && vr(0, x, y))) continue;            /* inside a closed floor */
        if (l == 1 && level == 2 && vr(1, x, y)) continue;
        if (l == 1 && !vr(1, x, y) && ho.roof[0] != NROOF - 1) continue;            /* on a terrace that is now a roof */
        if (KIND[p->type].flags & FLAT && l == 0) { if (!pass) { cur = ID(ID_ITEM, 0, i); draw_piece(p, 0); } continue; }
        if (!pass) continue;
        float z = base(l) + .006f, hi = 0;
        for (int k = 0; k < nbox[p->type]; k++) hi = SDL_max(hi, boxes[p->type][0][k].z1);
        addo(p->x / 2.f, p->y / 2.f, z, (p->x + pw(p)) / 2.f, (p->y + pl(p)) / 2.f, z + hi, O_ITEM, l, i, 0);
    }
    if (level == 1) for (int i = 0; i < ho.n; i++) if (vw.it[i].type == STAIRS && vw.it[i].level == 0) {    /* the stairs come up through the floor */
        Piece *p = &vw.it[i];
        if (vr(1, p->x / 2, p->y / 2)) addo(p->x / 2.f, p->y / 2.f, base(1) + .006f, (p->x + pw(p)) / 2.f, (p->y + pl(p)) / 2.f, base(1) + .007f, O_ITEM, 9, i, 0);
    }
    order(obj, nobj, s);
    for (int i = 0; i < nobj; i++) {
        Obj *o = &obj[s[i]];
        if (o->what == O_ITEM && o->level == 9) {
            float z = base(1);
            cur = ID(ID_CELL, 1, 0);
            top(o->x0 + .04f, o->y0 + .04f, o->x1 - .04f, o->y1 - .04f, z, WOOD); top(o->x0 + .1f, o->y0 + .1f, o->x1 - .1f, o->y1 - .1f, z, 0x59401f);
            continue;
        }
        draw_obj(o);
    }
}

/* ---------------------------------------------------------------- the plan */
static void plan_place(void) { iso = 0; T = 44; OX = 36; OY = 36; }
static void line_h(float x0, float x1, float y, float w, Uint32 c) { top(x0 - w, y - w, x1 + w, y + w, 0, c); }
static void line_v(float x, float y0, float y1, float w, Uint32 c) { top(x - w, y0 - w, x + w, y1 + w, 0, c); }
static void door_plan(int v, int l, int x, int y)           /* the open door and the curve it makes */
{
    int in = v ? (room(l, x, y) ? 1 : -1) : (room(l, x, y) && !room(l, x, y - 1) ? 1 : -1);
    P2 p[14];
    float r = .8f, hx = v ? x : x + .1f, hy = v ? y + .1f : y;
    p[0] = at3(hx, hy, 0);
    for (int i = 0; i <= 12; i++) { float a = i * (float)M_PI / 24, c = r * cosf(a), s = r * sinf(a) * in; p[i + 1] = v ? at3(hx + s, hy + c, 0) : at3(hx + c, hy + s, 0); }
    poly(p, 14, DWOOD);
    r -= .06f;
    p[0] = v ? at3(hx + .05f * in, hy, 0) : at3(hx, hy + .05f * in, 0);
    for (int i = 0; i <= 12; i++) { float a = i * (float)M_PI / 24, c = r * cosf(a), s = r * sinf(a) * in; p[i + 1] = v ? at3(hx + s, hy + c, 0) : at3(hx + c, hy + s, 0); }
    if (v) p[13].y += 6; else p[13].x += 6;
    poly(p, 14, 0xfffaf0);
}
static void render_plan(int l)
{
    plan_place();
    for (int i = 0; i < BW * BH; i++) big[i] = 0xf6f1ff;
    for (int x = 0; x <= GX; x++) top(x - .015f, 0, x + .015f, GY, 0, 0xd9caee);
    for (int y = 0; y <= GY; y++) top(0, y - .015f, GX, y + .015f, 0, 0xd9caee);
    if (l) for (int y = 0; y < GY; y++) for (int x = 0; x < GX; x++) if (room(0, x, y)) top(x, y, x + 1, y + 1, 0, (x + y) & 1 ? 0xe6dbf5 : 0xeae1f8);
    for (int y = 0; y < GY; y++) for (int x = 0; x < GX; x++) if (room(l, x, y)) floor_cell(x, y, 0, ho.cell[l][y][x]);
    if (l) for (int i = 0; i < ho.n; i++) if (ho.it[i].type == STAIRS && !ho.it[i].level) draw_piece_plan(&ho.it[i]);
    for (int pass = 0; pass < 2; pass++) for (int i = 0; i < ho.n; i++) if (ho.it[i].level == l && pass == !(KIND[ho.it[i].type].flags & FLAT)) draw_piece_plan(&ho.it[i]);
    for (int d = 0; d < 2; d++) for (int y = 0; y <= GY; y++) for (int x = 0; x <= GX; x++) {     /* doors first, walls on top */
        for (int v = 0; v < 2; v++) {
            if (v ? y == GY : x == GX) continue;
            int w = v ? ho.v[l][y][x] : ho.h[l][y][x];
            if (!w || (w == DOOR) == d) continue;
            if (w == DOOR) { door_plan(v, l, x, y); continue; }
            if (v) line_v(x, y, y + 1, .085f, NIGHT); else line_h(x, x + 1, y, .085f, NIGHT);
        }
    }
    for (int y = 0; y <= GY; y++) for (int x = 0; x <= GX; x++) for (int v = 0; v < 2; v++) {
        if (v ? y == GY : x == GX) continue;
        int w = v ? ho.v[l][y][x] : ho.h[l][y][x];
        if (w == WINDOW) { if (v) { top(x - .085f, y + .1f, x + .085f, y + .9f, 0, SNOW); top(x - .035f, y + .1f, x + .035f, y + .9f, 0, 0x2f9df4); } else { top(x + .1f, y - .085f, x + .9f, y + .085f, 0, SNOW); top(x + .1f, y - .035f, x + .9f, y + .035f, 0, 0x2f9df4); } }
        if (w == DOOR) { if (v) { top(x - .085f, y, x + .085f, y + .1f, 0, NIGHT); top(x - .085f, y + .9f, x + .085f, y + 1, 0, NIGHT); } else { top(x, y - .085f, x + .1f, y + .085f, 0, NIGHT); top(x + .9f, y - .085f, x + 1, y + .085f, 0, NIGHT); } }
    }
}
/* names, sizes and measures: written on the finished plan */
static void plan_words(int l)
{
    static const char *RN_[] = {"Stanza", "Soggiorno", "Camera", "Cucina", "Bagno", "Studio"};
    Uint8 done[GY][GX] = {{0}}, m[GY][GX];
    int x0 = GX, x1 = -1, y0 = GY, y1 = -1;
    char s[64];
    for (int y = 0; y < GY; y++) for (int x = 0; x < GX; x++) {
        if (!room(l, x, y)) continue;
        x0 = SDL_min(x0, x); x1 = SDL_max(x1, x); y0 = SDL_min(y0, y); y1 = SDL_max(y1, y);
        if (done[y][x]) continue;
        int n = region(l, x, y, m), votes[6] = {0}, best = 0, w1, w2;
        for (int v = 0; v < GY; v++) for (int u = 0; u < GX; u++) done[v][u] |= m[v][u];
        for (int i = 0; i < ho.n; i++) if (ho.it[i].level == l && m[ho.it[i].y / 2][ho.it[i].x / 2]) votes[KIND[ho.it[i].type].room]++;
        for (int i = 1; i < 6; i++) if (votes[i] > (best ? votes[best] : 0)) best = i;
        if (n < 2) continue;
        snprintf(s, sizeof s, "%d m²", n);
        TTF_SizeUTF8(f15, RN_[best], &w1, NULL); TTF_SizeUTF8(f13, s, &w2, NULL);
        float ww = (SDL_max(w1, w2) + 8) / T, hh = 34 / T, bs = 1e9, bxx = x, byy = y;
        for (float v = 0; v + hh <= GY; v += .25f) for (float u = 0; u + ww <= GX; u += .25f) {      /* the emptiest place in the room */
            float sc = 0;
            for (int b = (int)v; b <= (int)(v + hh); b++) for (int a = (int)u; a <= (int)(u + ww); a++) if (b >= GY || a >= GX || !m[b][a]) sc += 50;
            for (int i = 0; i < ho.n; i++) {
                Piece *p = &ho.it[i];
                if (p->level != l || KIND[p->type].flags & FLAT) continue;
                float ox = SDL_min(u + ww, (p->x + pw(p)) / 2.f) - SDL_max(u, p->x / 2.f), oy = SDL_min(v + hh, (p->y + pl(p)) / 2.f) - SDL_max(v, p->y / 2.f);
                if (ox > 0 && oy > 0) sc += 10 * ox * oy;
            }
            for (int j = 0; j <= GY; j++) for (int i = 0; i <= GX; i++) {       /* keep clear of open doors */
                if (i < GX && ho.h[l][j][i] == DOOR && u < i + 1 && u + ww > i && v < j + .85f && v + hh > j - .85f) sc += 4;
                if (j < GY && ho.v[l][j][i] == DOOR && v < j + 1 && v + hh > j && u < i + .85f && u + ww > i - .85f) sc += 4;
            }
            float cx = 0, cy = 0;
            for (int b = 0; b < GY; b++) for (int a = 0; a < GX; a++) if (m[b][a]) { cx += a + .5f; cy += b + .5f; }
            sc += .1f * (fabsf(u + ww / 2 - cx / n) + fabsf(v + hh / 2 - cy / n));
            if (sc < bs) { bs = sc; bxx = u; byy = v; }
        }
        if (bs >= 50) { text(f13, s, VX + (int)(OX + (x + .5f) * T), VY + (int)(OY + (y + n / 2.f) * T) - 8, DARK, 1, 0); continue; }        /* very narrow room: only its size */
        int px = VX + (int)(OX + (bxx + ww / 2) * T), py = VY + (int)(OY + byy * T);
        text(f15, RN_[best], px, py - 1, DARK, 1, 0); text(f13, s, px, py + 16, DARK, 1, 0);
    }
    if (x1 < 0) return;
    const SDL_Color blue = {47, 109, 244, 255};
    int a = VX + (int)(OX + x0 * T), b = VX + (int)(OX + (x1 + 1) * T), c = VY + (int)(OY + y0 * T), d = VY + (int)(OY + (y1 + 1) * T), w;
    box(scr, (SDL_Rect){a, VY + 16, b - a, 2}, 0x2f6df4); box(scr, (SDL_Rect){a, VY + 11, 2, 12}, 0x2f6df4); box(scr, (SDL_Rect){b - 2, VY + 11, 2, 12}, 0x2f6df4);
    box(scr, (SDL_Rect){VX + 15, c, 2, d - c}, 0x2f6df4); box(scr, (SDL_Rect){VX + 10, c, 12, 2}, 0x2f6df4); box(scr, (SDL_Rect){VX + 10, d - 2, 12, 2}, 0x2f6df4);
    snprintf(s, sizeof s, "%d m", x1 - x0 + 1); TTF_SizeUTF8(f13, s, &w, NULL);
    box(scr, (SDL_Rect){(a + b) / 2 - w / 2 - 4, VY + 8, w + 8, 18}, 0xf6f1ff); text(f13, s, (a + b) / 2, VY + 9, blue, 1, 0);
    snprintf(s, sizeof s, "%d m", y1 - y0 + 1);
    box(scr, (SDL_Rect){VX + 2, (c + d) / 2 - 10, 30, 20}, 0xf6f1ff); text(f13, s, VX + 17, (c + d) / 2 - 8, blue, 1, 0);
}

/* ---------------------------------------------------------------- changes */
static void remember(void)
{
    upos++;
    past[upos % UNDO] = ho;
    uhigh = upos;
    if (uhigh - ulow >= UNDO) ulow = uhigh - UNDO + 1;
    dirty = 1; saved = 0; changed_at = SDL_GetTicks();
}
static void step(int d)
{
    if (upos + d < ulow || upos + d > uhigh) return;
    upos += d; sel = -1;
    ho = past[upos % UNDO];
    dirty = 1; saved = !*name && upos == 0; changed_at = SDL_GetTicks();
}
static void begin(void) { sel = -1; upos = ulow = uhigh = 0; past[0] = ho; dirty = 1; saved = 1; }
static void blank(void) { memset(&ho, 0, sizeof ho); ho.ext[0] = 1; ho.ext[1] = 3; *name = 0; lv = 0; turn = 0; begin(); }

static int empty(void) { if (ho.n) return 0; for (int y = 0; y <= GY; y++) for (int x = 0; x < GX; x++) if (ho.h[0][y][x] || (y < GY && (ho.cell[0][y][x] || ho.v[0][y][x]))) return 0; return 1; }
static int save(void)
{
    if (saved || (!*name && empty())) return 1;
    static SDL_Surface *s;
    Uint32 t = SDL_GetTicks();
    if (!*name) free_name(name, sizeof name, "Casa", "png");
    ids = 0;
    render_model(2);
    s = halve(s);
    if (!save_work(s, name, &ho, sizeof ho, MARK)) { changed_at = SDL_GetTicks() + 20000; return 0; }
    printf("saved in %u ms\n", SDL_GetTicks() - t); fflush(stdout);
    saved = 1;
    return 1;
}
#define FULL "Non riesco a salvare: forse il disco è pieno"

static int load(const char *n)
{
    House h;
    if (!work_data(n, &h, sizeof h, MARK)) return 0;
    int bad = h.n > MAXIT || h.ext[0] >= NCOL || h.ext[1] >= NCOL || h.roof[0] >= NROOF || h.roof[1] >= NROOF;
    for (int i = 0; i < 2 * GY * GX; i++) bad |= (&h.cell[0][0][0])[i] > NFLOOR || (&h.paint[0][0][0])[i] >= NCOL;
    for (int i = 0; i < 2 * (GY + 1) * GX; i++) bad |= (&h.h[0][0][0])[i] > WINDOW;
    for (int i = 0; i < 2 * GY * (GX + 1); i++) bad |= (&h.v[0][0][0])[i] > WINDOW;
    for (int i = 0; !bad && i < h.n; i++) { Piece *p = &h.it[i]; bad |= p->type >= NKIND || p->level > 1 || p->rot > 3; if (!bad) bad |= p->x + pw(p) > 2 * GX || p->y + pl(p) > 2 * GY; }
    if (bad) return 0;
    ho = h;
    snprintf(name, sizeof name, "%s", n);
    lv = model ? 2 : 0; turn = 0;
    begin();
    return 1;
}
static int is_house(const char *n) { return is_picture(n) && work_data(n, NULL, 0, MARK); }

static void remove_piece(int i) { memmove(ho.it + i, ho.it + i + 1, (size_t)(ho.n - i - 1) * sizeof *ho.it); ho.n--; }
static int inside(const Piece *p, int l, int all)           /* does it stand in a room? all: completely */
{
    int n = 0, k = 0;
    for (int y = p->y / 2; y <= (p->y + pl(p) - 1) / 2; y++) for (int x = p->x / 2; x <= (p->x + pw(p) - 1) / 2; x++) { k++; n += room(l, x, y); }
    return all ? n == k : n > 0;
}
static int fits(const Piece *p)
{
    int l = p->level, x0 = p->x, y0 = p->y, x1 = x0 + pw(p), y1 = y0 + pl(p), f = KIND[p->type].flags;
    if (x1 > 2 * GX || y1 > 2 * GY) return 0;
    if (f & OUT && (l || inside(p, 0, 0))) return 0;
    if (l && !inside(p, 0, 1)) return 0;
    if (l && !inside(p, 1, 1) && ho.roof[0] != NROOF - 1) return 0;                 /* outside, upstairs: only on a terrace */
    if (p->type == STAIRS && (l || !inside(p, 0, 1))) return 0;
    for (int y = y0 / 2; y <= (y1 - 1) / 2; y++) for (int x = x0 / 2; x <= (x1 - 1) / 2; x++) {     /* never through a wall */
        if (2 * x > x0 && ho.v[l][y][x]) return 0;
        if (2 * y > y0 && ho.h[l][y][x]) return 0;
        if (2 * x > x0 && l && room(1, x, y) != room(1, x - 1, y)) return 0;
        if (2 * y > y0 && l && room(1, x, y) != room(1, x, y - 1)) return 0;
    }
    for (int i = 0; i < ho.n; i++) {
        Piece *q = &ho.it[i];
        if (!(q->level == l || (l == 1 && q->type == STAIRS)) || (KIND[q->type].flags & FLAT) != (f & FLAT)) continue;
        if (q->x < x1 && q->x + pw(q) > x0 && q->y < y1 && q->y + pl(q) > y0) return 0;
    }
    return 1;
}
static void tidy(void)                          /* after rooms changed: nothing hangs in the air */
{
    for (int y = 0; y < GY; y++) for (int x = 0; x < GX; x++) if (!ho.cell[0][y][x] && ho.cell[1][y][x]) {
        ho.cell[1][y][x] = 0;
        #define SHUT(e, a, b) if (room(1, a, b) && room(0, a, b) && !e) e = WALL;      /* the part that stays gets a wall */
        SHUT(ho.h[1][y][x], x, y - 1) SHUT(ho.h[1][y + 1][x], x, y + 1) SHUT(ho.v[1][y][x], x - 1, y) SHUT(ho.v[1][y][x + 1], x + 1, y)
    }
    for (int y = 0; y <= GY; y++) for (int x = 0; x <= GX; x++) {
        if (x < GX && !room(0, x, y) && !room(0, x, y - 1)) ho.h[1][y][x] = 0;
        if (y < GY && !room(0, x, y) && !room(0, x - 1, y)) ho.v[1][y][x] = 0;
    }
    for (int i = ho.n - 1; i >= 0; i--) {
        Piece *p = &ho.it[i];
        if ((KIND[p->type].flags & OUT && inside(p, 0, 0)) || (p->level && !inside(p, 0, 1)) || (p->type == STAIRS && !inside(p, 0, 1))) remove_piece(i);
    }
}
static void make_room(int l, int x0, int y0, int x1, int y1)
{
    static const Uint8 F[] = {1, 3, 7, 4, 6, 8, 5}, C[] = {1, 0, 6, 8, 5, 10, 1};
    int n = 0, ok = 0;
    Uint8 done[GY][GX] = {{0}}, m[GY][GX];
    for (int k = 0; k < 2; k++) for (int y = 0; y < GY; y++) for (int x = 0; x < GX; x++) if (room(k, x, y) && !done[y][x] && k <= l) { region(k, x, y, m); n++; for (int v = 0; v < GY; v++) for (int u = 0; u < GX; u++) done[v][u] |= m[v][u]; }
    if (l) for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) ok += room(0, x, y);
    if (l && !ok) { say("Prima serve una stanza al piano 1"); return; }
    #define IN(a, b) ((a) >= x0 && (a) <= x1 && (b) >= y0 && (b) <= y1 && (!l || room(0, a, b)))
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        if (!IN(x, y)) continue;
        ho.cell[l][y][x] = F[n % 7]; ho.paint[l][y][x] = C[n % 7];
        /* walls all around, nothing inside; doors and windows already on the edge stay */
        #define EDGE(e, a, b) if (IN(a, b)) e = NONE; else if (!e) e = WALL;
        EDGE(ho.h[l][y][x], x, y - 1) EDGE(ho.h[l][y + 1][x], x, y + 1) EDGE(ho.v[l][y][x], x - 1, y) EDGE(ho.v[l][y][x + 1], x + 1, y)
    }
    tidy();
    remember();
}
static void erase_room(int l, int x, int y)
{
    Uint8 m[GY][GX];
    if (!region(l, x, y, m)) return;
    for (int v = 0; v < GY; v++) for (int u = 0; u < GX; u++) if (m[v][u]) ho.cell[l][v][u] = 0;
    for (int v = 0; v < GY; v++) for (int u = 0; u < GX; u++) if (m[v][u]) {
        if (!room(l, u, v - 1)) ho.h[l][v][u] = 0;
        if (!room(l, u, v + 1)) ho.h[l][v + 1][u] = 0;
        if (!room(l, u - 1, v)) ho.v[l][v][u] = 0;
        if (!room(l, u + 1, v)) ho.v[l][v][u + 1] = 0;
    }
    for (int i = ho.n - 1; i >= 0; i--) if (ho.it[i].level == l && m[ho.it[i].y / 2][ho.it[i].x / 2]) remove_piece(i);
    tidy();
    remember();
}
static int nearest(float x, float y, int l, float reach, int *v, int *ex, int *ey)    /* the wall closest to a point of the plan */
{
    float b = reach;
    int ok = 0;
    for (int j = 0; j <= GY; j++) for (int i = 0; i <= GX; i++) {
        if (i < GX && ho.h[l][j][i] && x >= i && x <= i + 1 && fabsf(y - j) < b) { b = fabsf(y - j); *v = 0; *ex = i; *ey = j; ok = 1; }
        if (j < GY && ho.v[l][j][i] && y >= j && y <= j + 1 && fabsf(x - i) < b) { b = fabsf(x - i); *v = 1; *ex = i; *ey = j; ok = 1; }
    }
    return ok;
}

/* ---------------------------------------------------------------- pointer to house */
static int in_view(void) { return mx >= VX && my >= VY && mx < VX + VW && my < VY + VH; }
static int level_now(void) { return tool == GIARDINO ? 0 : SDL_min(lv, 1); }
static void ground(int l, float *x, float *y)               /* metres on the floor of a level, not turned */
{
    float px = mx - VX + .5f, py = my - VY + .5f;
    if (!model) { *x = (px - 36) / 44; *y = (py - 36) / 44; return; }
    int nx = turn & 1 ? GY : GX, ny = turn & 1 ? GX : GY;
    float t = 48, ox = VW / 2 - (nx - ny) * t / 4, a = (px - ox) / (t / 2), b = (py - 138 + base(l) * t * .62f) / (t / 4), u = (a + b) / 2, v = (b - a) / 2;
    for (int k = 0; k < turn; k++) { float q = u; u = v; v = nx - q; int n = nx; nx = ny; ny = n; }
    *x = u; *y = v;
}
static Uint32 what_is_here(void)
{
    if (!model) return 0;
    ids = 1; render_model(lv); ids = 0;
    return big[(2 * (my - VY) + 1) * BW + 2 * (mx - VX) + 1];
}
static int piece_here(void)                     /* index, or -1 */
{
    if (model) { Uint32 i = what_is_here(); return i >> 24 == ID_ITEM ? (int)(i & 0xffff) : -1; }
    float x, y;
    int l = SDL_min(lv, 1);
    ground(l, &x, &y);
    for (int flat = 0; flat < 2; flat++) for (int i = ho.n - 1; i >= 0; i--) {
        Piece *p = &ho.it[i];
        if (p->level == l && !!(KIND[p->type].flags & FLAT) == flat && x >= p->x / 2.f && y >= p->y / 2.f && x < (p->x + pw(p)) / 2.f && y < (p->y + pl(p)) / 2.f) return i;
    }
    return -1;
}
static Piece candidate(void)                    /* the piece in hand, at the pointer */
{
    Piece p = holding ? held : (Piece){(Uint8)(tool == GIARDINO ? gkind : kind), (Uint8)level_now(), 0, 0, (Uint8)rot};
    float x, y;
    ground(p.level, &x, &y);
    p.x = (Uint8)SDL_clamp((int)lroundf(2 * x - pw(&p) / 2.f), 0, 2 * GX - pw(&p));
    p.y = (Uint8)SDL_clamp((int)lroundf(2 * y - pl(&p) / 2.f), 0, 2 * GY - pl(&p));
    return p;
}
/* turns the chosen piece on the spot: 1 right, 3 left. Near a wall it may move a little to have room */
static void spin_piece(int by)
{
    if (sel < 0 || sel >= ho.n) return;
    Piece old = ho.it[sel], p = old, best = old;
    int n = sel, cx = 2 * old.x + pw(&old), cy = 2 * old.y + pl(&old), score = 99;
    remove_piece(n);
    p.rot = (Uint8)((old.rot + by) & 3);
    for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) {
        int x = (cx - pw(&p) + (by == 1)) / 2 + i, y = (cy - pl(&p) + (by == 1)) / 2 + j, d = i * i + j * j;
        if (x < 0 || y < 0 || d >= score) continue;
        p.x = (Uint8)x; p.y = (Uint8)y;
        if (fits(&p)) { best = p; score = d; }
    }
    memmove(ho.it + n + 1, ho.it + n, (size_t)(ho.n - n) * sizeof *ho.it);
    ho.it[n] = best; ho.n++;
    if (score == 99) { say("Qui non c'è posto per girarlo"); return; }
    remember();
}
/* a small picture of one piece, with a clear background */
static SDL_Surface *picture(int type, int r, int flat, float t, int *ax, int *ay)
{
    Piece p = {(Uint8)type, 0, 0, 0, (Uint8)r};
    const Uint32 KEY = 0x010203;
    for (int i = 0; i < BW * BH; i++) big[i] = KEY;
    iso = !flat; T = t; OX = VW / 2; OY = 200;
    if (flat) draw_piece_plan(&p); else draw_piece(&p, 0);
    int x0 = VW, y0 = VH, x1 = 0, y1 = 0;
    for (int y = 0; y < VH; y++) for (int x = 0; x < VW; x++) {
        Uint32 *q = big + 2 * y * BW + 2 * x;
        if (q[0] != KEY || q[1] != KEY || q[BW] != KEY || q[BW + 1] != KEY) { x0 = SDL_min(x0, x); x1 = SDL_max(x1, x); y0 = SDL_min(y0, y); y1 = SDL_max(y1, y); }
    }
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, x1 - x0 + 1, y1 - y0 + 1, 32, SDL_PIXELFORMAT_ARGB8888);
    for (int y = y0; s && y <= y1; y++) for (int x = x0; x <= x1; x++) {
        unsigned n = 0, a = 0, b = 0, c = 0;
        for (int k = 0; k < 4; k++) { Uint32 q = big[(2 * y + k / 2) * BW + 2 * x + k % 2]; if (q != KEY) { n++; a += q >> 16; b += (q >> 8) & 255; c += q & 255; } }
        ((Uint32 *)((Uint8 *)s->pixels + (y - y0) * s->pitch))[x - x0] = n ? n * 255 / 4 << 24 | a / n << 16 | b / n << 8 | c / n : 0;
    }
    if (ax) { *ax = x0 - (int)OX; *ay = y0 - (int)OY; }
    return s;
}

/* ---------------------------------------------------------------- the window */
static void add(int k, int arg, SDL_Rect r) { if (nitems < (int)SDL_arraysize(items)) items[nitems++] = (Item){r, k, arg}; }
static int is_hover(void) { return hover == nitems; }
static void button(int id, int x, int y, int on)
{
    SDL_SetSurfaceAlphaMod(btn[id][0], on ? 255 : 90);
    put(btn[id][on && is_hover()], scr, x - 8, y - 8);
    add(on ? K_BTN : K_NONE, id, (SDL_Rect){x, y, btn[id][0]->w - 16, 44});
}
static void rbox(int x, int y, int w, int h, int r, Uint32 c)
{
    disc(scr, x + r - .5, y + r - .5, r, c); disc(scr, x + w - r - .5, y + r - .5, r, c); disc(scr, x + r - .5, y + h - r - .5, r, c); disc(scr, x + w - r - .5, y + h - r - .5, r, c);
    box(scr, (SDL_Rect){x + r, y, w - 2 * r, h}, c); box(scr, (SDL_Rect){x, y + r, w, h - 2 * r}, c);
}
static void pill(int x, int y, int w, int h, const char *t, int on, int kind_, int arg, Uint32 off)
{
    int hov = is_hover() && !on;
    rbox(x, y, w, h, h / 2, on ? SUN : hov ? MAUVE : off);
    text(h > 34 ? f18 : f15, t, x + w / 2, y + h / 2 - (h > 34 ? 11 : 9), on ? DARK : WHITE, 1, 0);
    add(kind_, arg, (SDL_Rect){x, y, w, h});
}
static void words(const char *t, int x, int y, int w)       /* small text on several lines, centred */
{
    char line[100] = "", word[40], tryit[150];
    int n, tw;
    while (sscanf(t, "%39s%n", word, &n) == 1) {
        t += n;
        snprintf(tryit, sizeof tryit, "%s%s%s", line, *line ? " " : "", word);
        TTF_SizeUTF8(f13, tryit, &tw, NULL);
        if (tw > w && *line) { text(f13, line, x, y, WHITE, 1, 0); y += 18; snprintf(line, sizeof line, "%s", word); }
        else snprintf(line, sizeof line, "%.99s", tryit);
    }
    text(f13, line, x, y, WHITE, 1, 0);
}
static SDL_Surface *small_pic(int k, int r)
{
    static SDL_Surface *s[NKIND][4];
    if (!s[k][r]) { SDL_Surface *b = picture(k, r, 0, 90, NULL, NULL); s[k][r] = smaller(b, 80, 56); SDL_FreeSurface(b); }
    return s[k][r];
}
static void spin_buttons(int x, int y)
{
    for (int i = 0; i < 2; i++) {
        rbox(x + i * 50, y, 46, 46, 14, is_hover() ? 0xffffff : SUN);
        put(spin[i], scr, x + i * 50 + 5, y + 5);
        add(K_SPIN, i ? 1 : 3, (SDL_Rect){x + i * 50, y, 46, 46});
    }
}
static void panel(void)                         /* right side: what the tool needs */
{
    int x = 696;
    if (tool == MOBILI || tool == GIARDINO) {
        int k = tool == GIARDINO ? gkind : kind;
        rbox(x, VY, 96, 92, 12, is_hover() ? MAUVE : PLUM);
        SDL_Surface *s = small_pic(k, (rot + (model ? turn : 0)) & 3);        /* as it will stand in the house */
        put(s, scr, x + 48 - s->w / 2, VY + 36 - s->h / 2);
        text(f13, KIND[k].name, x + 48, VY + 71, WHITE, 1, 92);
        add(K_MORE, 0, (SDL_Rect){x, VY, 96, 92});
        pill(x, VY + 100, 96, 40, "Altri", 0, K_MORE, 0, PLUM);
        spin_buttons(x, VY + 150);
        words("Clicca dove vuoi metterlo.", x + 48, VY + 210, 96);
        return;
    }
    if (tool == SPOSTA && (sel >= 0 || holding)) {
        Piece *p = holding ? &held : &ho.it[sel];
        rbox(x, VY, 96, 92, 12, PLUM);
        SDL_Surface *s = small_pic(p->type, (p->rot + (model ? turn : 0)) & 3);
        put(s, scr, x + 48 - s->w / 2, VY + 36 - s->h / 2);
        text(f13, KIND[p->type].name, x + 48, VY + 71, WHITE, 1, 92);
        if (!holding) { spin_buttons(x, VY + 102); words("Giralo con le frecce o trascinalo.", x + 48, VY + 162, 96); }
        return;
    }
    int n = tool == PAVIMENTO ? NFLOOR : tool == COLORE ? NCOL : tool == TETTO ? NROOF : 0;
    int now = tool == PAVIMENTO ? flo - 1 : tool == COLORE ? col : roo;
    for (int i = 0; i < n; i++) {
        int cx = x + 24 + i % 2 * 48, cy = VY + 22 + i / 2 * 43;
        if (i == now) { disc(scr, cx - .5, cy - .5, 21, SUN); disc(scr, cx - .5, cy - .5, 18, NIGHT); }
        else if (is_hover()) disc(scr, cx - .5, cy - .5, 19, 0xffffff);
        Uint32 c = tool == PAVIMENTO ? FLO[i + 1][0] : tool == COLORE ? COL[i] : i == NROOF - 1 ? 0xd9ccec : ROO[i];
        disc(scr, cx - .5, cy - .5, 16, c);
        if (tool == PAVIMENTO && FLO[i + 1][1]) for (int k = 0; k < 2; k++) { if (i < 2) box(scr, (SDL_Rect){cx - 14, cy - 6 + k * 10, 28, 2}, FLO[i + 1][1]); else box(scr, (SDL_Rect){cx - 10 + k * 10, cy - 10 + k * 10, 10, 10}, FLO[i + 1][1]); }
        if (tool == TETTO && i == NROOF - 1) for (int k = 0; k < 4; k++) box(scr, (SDL_Rect){cx - 11 + k * 7, cy - 6, 2, 12}, NIGHT);
        if (tool == TETTO && i == NROOF - 1) box(scr, (SDL_Rect){cx - 13, cy - 8, 26, 3}, NIGHT);
        add(tool == PAVIMENTO ? K_FLOOR : tool == COLORE ? K_COLOR : K_ROOF, i, (SDL_Rect){cx - 24, cy - 21, 48, 43});
    }
    if (n < NCOL) words(HELP[tool], x + 48, VY + 12 + (n + 1) / 2 * 43, 96);
}
static void outline(float x0, float y0, float x1, float y1, int l, Uint32 c)     /* a rectangle on the floor, straight on the window */
{
    float X[5] = {x0, x1, x1, x0, x0}, Y[5] = {y0, y0, y1, y1, y0};
    P2 p[5];
    if (model) model_place(); else plan_place();
    for (int i = 0; i < 5; i++) {
        float u = X[i], v = Y[i];
        int nx = GX, ny = GY;
        if (model) for (int k = 0; k < turn; k++) { float q = u; u = ny - v; v = q; int n = nx; nx = ny; ny = n; }
        p[i] = at3(u, v, base(model ? l : 0));
    }
    for (int i = 0; i < 4; i++) {
        float n = hypotf(p[i + 1].x - p[i].x, p[i + 1].y - p[i].y) / 2;
        for (float k = 0; k <= n; k++) box(scr, (SDL_Rect){VX - 1 + (int)((p[i].x + (p[i + 1].x - p[i].x) * k / n) / 2), VY - 1 + (int)((p[i].y + (p[i + 1].y - p[i].y) * k / n) / 2), 3, 3}, c);
    }
}
static void overlay(void)                       /* what would happen with a click here */
{
    char s[40];
    float x, y;
    int l = level_now();
    SDL_Rect clip = {VX, VY, VW, VH};
    if (picking) return;
    SDL_SetClipRect(scr, &clip);
    if (sel >= 0 && !holding) { Piece *p = &ho.it[sel]; outline(p->x / 2.f, p->y / 2.f, (p->x + pw(p)) / 2.f, (p->y + pl(p)) / 2.f, p->level, 0xff9d00); }
    if (!in_view() && !down) { SDL_SetClipRect(scr, NULL); return; }
    ground(l, &x, &y);
    if (tool == MOBILI || tool == GIARDINO || holding) {
        Piece p = candidate();
        int key = p.type << 8 | (p.rot + (model ? turn : 0)) % 4 << 4 | model, ok = fits(&p);
        if (key != sprite_key) { if (sprite) SDL_FreeSurface(sprite); sprite = picture(p.type, (p.rot + (model ? turn : 0)) % 4, !model, model ? 48 : 44, &spx, &spy); sprite_key = key; }
        outline(p.x / 2.f, p.y / 2.f, (p.x + pw(&p)) / 2.f, (p.y + pl(&p)) / 2.f, p.level, ok ? 0x34e07a : 0xff3b5c);
        /* the corner of the piece that is at the back of the picture */
        float u = p.x / 2.f, v = p.y / 2.f, w = pw(&p) / 2.f, h = pl(&p) / 2.f;
        int nx = GX, ny = GY;
        if (model) for (int k = 0; k < turn; k++) { float q = u; u = ny - v - h; v = q; q = w; w = h; h = q; int n = nx; nx = ny; ny = n; }
        P2 c = at3(u, v, base(model ? p.level : 0));
        SDL_SetSurfaceAlphaMod(sprite, ok ? 235 : 110);
        put(sprite, scr, VX + (int)lroundf(c.x / 2) + spx, VY + (int)lroundf(c.y / 2) + spy);
    } else if (tool == STANZA && !model) {
        int a = SDL_clamp((int)floorf(down ? dx0 : x), 0, GX - 1), b = SDL_clamp((int)floorf(down ? dy0 : y), 0, GY - 1), c = SDL_clamp((int)floorf(x), 0, GX - 1), d = SDL_clamp((int)floorf(y), 0, GY - 1);
        outline(SDL_min(a, c), SDL_min(b, d), SDL_max(a, c) + 1, SDL_max(b, d) + 1, l, 0x2f6df4);
        if (down) {
            int px, py;
            snprintf(s, sizeof s, "%d × %d m", abs(a - c) + 1, abs(b - d) + 1);
            px = VX + (int)(36 + (a + c + 1) * 22); py = VY + (int)(36 + (b + d + 1) * 22);
            rbox(px - 40, py - 14, 80, 28, 14, 0x2f6df4); text(f15, s, px, py - 9, WHITE, 1, 0);
        }
    } else if (tool == MURO && !model) {
        int a = SDL_clamp((int)lroundf(down ? dx0 : x), 0, GX), b = SDL_clamp((int)lroundf(down ? dy0 : y), 0, GY), c = SDL_clamp((int)lroundf(x), 0, GX), d = SDL_clamp((int)lroundf(y), 0, GY);
        if (abs(c - a) >= abs(d - b)) d = b; else c = a;
        outline(SDL_min(a, c) - .05f, SDL_min(b, d) - .05f, SDL_max(a, c) + .05f, SDL_max(b, d) + .05f, l, 0x2f6df4);
    } else if ((tool == PORTA || tool == FINESTRA || tool == GOMMA) && !model) {
        int v, i, j;
        if (nearest(x, y, l, tool == GOMMA ? .2f : .45f, &v, &i, &j) && !(tool == GOMMA && piece_here() >= 0))
            outline(v ? i - .08f : i, v ? j : j - .08f, v ? i + .08f : i + 1, v ? j + 1 : j + .08f, l, tool == GOMMA ? 0xff3b5c : 0x34b257);
        else if (tool == GOMMA) { int q = piece_here(); if (q >= 0) { Piece *p = &ho.it[q]; outline(p->x / 2.f, p->y / 2.f, (p->x + pw(p)) / 2.f, (p->y + pl(p)) / 2.f, l, 0xff3b5c); } }
    }
    SDL_SetClipRect(scr, NULL);
}

static void thumb_page(void)
{
    char p[1024];
    for (int i = 0; i < 8; i++) {
        int k = page * 8 + i - 1;               /* the first card is "Casa nuova" */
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
    button(B_INDIETRO, 20, 10, 1);
    text(f28, "Le tue case", 246, 14, WHITE, 0, 260);
    if (pages > 1) {
        button(B_PRIMA, 600, 10, page > 0); button(B_DOPO, 736, 10, page + 1 < pages);
        snprintf(s, sizeof s, "%d di %d", page + 1, pages); text(f18, s, 690, 21, WHITE, 1, 0);
    }
    for (int i = 0; i < 8 && page * 8 + i <= nworks; i++) {
        int x = 24 + i % 4 * 192, y = 78 + i / 4 * 200, k = page * 8 + i - 1;
        put(card, scr, x, y);
        if (is_hover()) put(card_f, scr, x - 8, y - 8);
        if (k < 0) {
            disc(scr, x + 87.5, y + 65.5, 40, SUN); box(scr, (SDL_Rect){x + 66, y + 62, 44, 8}, NIGHT); box(scr, (SDL_Rect){x + 84, y + 44, 8, 44}, NIGHT);
            text(f18, "Casa nuova", x + 88, y + 136, DARK, 1, 152);
            add(K_NEW, 0, (SDL_Rect){x, y, 176, 180});
            continue;
        }
        if (thumbs[i]) put(thumbs[i], scr, x + 88 - thumbs[i]->w / 2, y + 66 - thumbs[i]->h / 2);
        snprintf(s, sizeof s, "%s", works[k].name);
        if (strrchr(s, '.')) *strrchr(s, '.') = 0;
        text(f18, s, x + 88, y + 136, DARK, 1, 152);
        add(K_WORK, k, (SDL_Rect){x, y, 176, 180});
    }
}
static void draw(void)
{
    char s[256];
    if (!(scr = SDL_GetWindowSurface(win))) return;
    nitems = 0;
    if (opening) { draw_open(); draw_toast(W / 2, 424); SDL_UpdateWindowSurface(win); return; }
    if (dirty) {
        Uint32 t = SDL_GetTicks();
        ids = 0;
        if (model) render_model(lv); else render_plan(SDL_min(lv, 1));
        view = halve(view);
        dirty = 0;
        t = SDL_GetTicks() - t;
        if (getenv("EEE_TIMES")) { printf("%s drawn in %u ms, %d parts\n", model ? "model" : "plan", t, model ? nobj : 0); fflush(stdout); }
    }
    SDL_FillRect(scr, NULL, rgb(scr, NIGHT));
    button(B_HOME, 20, 10, 1);
    snprintf(s, sizeof s, "%s", *name ? name : "Casa nuova");
    if (strrchr(s, '.')) *strrchr(s, '.') = 0;
    text(*name ? f20 : f15, s, 150, *name ? 20 : 23, WHITE, 0, 86);
    rbox(240, 10, 216, 44, 22, PLUM);
    pill(243, 13, 105, 38, "Pianta", !model, K_MODE, 0, PLUM);
    pill(348, 13, 105, 38, "Modello", model, K_MODE, 1, PLUM);
    button(B_ANNULLA, 466, 10, upos > ulow); button(B_RIFAI, 518, 10, upos < uhigh);
    button(B_APRI, 570, 10, 1); button(B_SALVA, 672, 10, 1);
    int n = model ? SDL_arraysize(INMODEL) : SDL_arraysize(INPLAN);
    for (int i = 0; i < n; i++) {
        int t = model ? INMODEL[i] : INPLAN[i], y = VY + i * 50;
        rbox(8, y, 88, 47, 11, t == tool ? SUN : is_hover() ? MAUVE : PLUM);
        put(icon[t], scr, 52 - icon[t]->w / 2, y + 2);
        text(f13, TOOL[t], 52, y + 29, t == tool ? DARK : WHITE, 1, 0);
        add(K_TOOL, t, (SDL_Rect){8, y - 1, 88, 49});
    }
    panel();
    put(view, scr, VX, VY);
    if (!model) { plan_place(); plan_words(SDL_min(lv, 1)); }
    overlay();
    if (empty() && !down) { rbox(VX + 112, VY + 170, 360, 60, 30, 0x2f6df4); text(f18, model ? "Prima disegna la casa nella Pianta" : "Trascina qui per fare una stanza", VX + VW / 2, VY + 189, WHITE, 1, 0); }
    static const char *LN[] = {"Piano 1", "Piano 2", "Tetto"};
    if (model) for (int i = 2; i >= 0; i--) pill(VX + 10, VY + 10 + (2 - i) * 37, 82, 32, LN[i], lv == i, K_LEVEL, i, NIGHT);
    else for (int i = 0; i < 2; i++) pill(VX + 396 + i * 90, VY + VH - 0 - 1 * 34 + 4 - 2, 84, 30, LN[i], SDL_min(lv, 1) == i, K_LEVEL, i, PLUM);
    if (model) { if (is_hover()) disc(scr, VX + 545.5, VY + 361.5, 27, SUN); put(turn_pic, scr, VX + 522, VY + 338); add(K_TURN, 0, (SDL_Rect){VX + 520, VY + 336, 52, 52}); }
    if (picking) {
        int from = tool == GIARDINO ? NHOME : 0, to = tool == GIARDINO ? NKIND : NHOME, rows = (to - from + 4) / 5;
        SDL_Rect r = {VX + 22, VY + (VH - 46 - rows * 88) / 2, 540, 46 + rows * 88};
        box(scr, r, NIGHT);
        text(f20, tool == GIARDINO ? "Scegli per il giardino" : "Scegli un mobile", r.x + 270, r.y + 10, WHITE, 1, 0);
        nitems = 0;                             /* only the pieces can be clicked */
        for (int k = from; k < to; k++) {
            int i = k - from, x = r.x + 12 + i % 5 * 104, y = r.y + 40 + i / 5 * 88;
            SDL_Surface *p = small_pic(k, 0);
            rbox(x, y, 100, 84, 12, is_hover() ? MAUVE : PLUM);
            put(p, scr, x + 50 - p->w / 2, y + 33 - p->h / 2);
            text(f13, KIND[k].name, x + 50, y + 64, WHITE, 1, 0);
            add(K_PICK, k, (SDL_Rect){x, y, 100, 84});
        }
    }
    draw_toast(VX + VW / 2, 418);
    SDL_UpdateWindowSurface(win);
}

/* ---------------------------------------------------------------- actions */
static void set_tool(int t)
{
    tool = t; picking = 0; sel = -1;
    int l = lv;
    if (t == GIARDINO) lv = model ? 2 : 0;
    if ((t == MOBILI || t == PAVIMENTO) && lv == 2) lv = 0;
    if (t == TETTO) lv = 2;
    if (l != lv) dirty = 1;
}
static void set_mode(int m)
{
    if (m == model) return;
    model = m; dirty = 1; picking = 0;
    lv = m ? (lv == 1 ? 1 : 0) : SDL_min(lv, 1);
    int ok = 0;
    for (int i = 0; i < (int)(m ? SDL_arraysize(INMODEL) : SDL_arraysize(INPLAN)); i++) ok |= (m ? INMODEL[i] : INPLAN[i]) == tool;
    if (!ok) set_tool(m ? MOBILI : STANZA);
    if (sel >= 0 && ho.it[sel].level != lv) sel = -1;
}
static void place(Piece p)
{
    if (ho.n == MAXIT) { say("La casa è piena!"); return; }
    if (!fits(&p)) {
        if (KIND[p.type].flags & OUT) say("Questo va in giardino, dove c'è posto");
        else if (p.type == STAIRS) say("La scala va dentro una stanza del piano 1");
        else say("Qui non c'è posto");
        return;
    }
    ho.it[ho.n++] = p;
    remember();
}
static void click_view(void)
{
    float x, y;
    int l = level_now(), v, i, j;
    ground(l, &x, &y);
    int cx = (int)floorf(x), cy = (int)floorf(y);
    Uint8 m[GY][GX];
    switch (tool) {
    case STANZA: case MURO: down = 1; dx0 = x; dy0 = y; break;
    case PORTA: case FINESTRA:
        if (!nearest(x, y, l, .45f, &v, &i, &j)) { say("Clicca su un muro"); break; }
        { Uint8 *e = v ? &ho.v[l][j][i] : &ho.h[l][j][i], w = tool == PORTA ? DOOR : WINDOW; *e = *e == w ? WALL : w; }
        remember();
        break;
    case MOBILI: case GIARDINO: place(candidate()); break;
    case PAVIMENTO:
        if (!region(l, cx, cy, m)) { say("Clicca dentro una stanza"); break; }
        for (j = 0; j < GY; j++) for (i = 0; i < GX; i++) if (m[j][i]) ho.cell[l][j][i] = (Uint8)flo;
        remember();
        break;
    case COLORE: {
        Uint32 q = what_is_here();
        int k = q >> 24, ql = (q >> 16) & 255, n = q & 0xffff;
        if (k == ID_ITEM) { ql = ho.it[n].level; k = ID_CELL; n = ho.it[n].y / 2 * GX + ho.it[n].x / 2; }
        if (k == ID_EXT) ho.ext[ql] = (Uint8)col;
        else if (k == ID_CELL && region(ql, n % GX, n / GX, m)) { for (j = 0; j < GY; j++) for (i = 0; i < GX; i++) if (m[j][i]) ho.paint[ql][j][i] = (Uint8)col; }
        else { say(k == ID_ROOF ? "Per il tetto usa Tetto" : "Clicca su una stanza o su un muro"); break; }
        remember();
        break; }
    case TETTO: {
        Uint32 q = what_is_here();
        int k = q >> 24;
        if (k != ID_ROOF && k != ID_EXT) { say("Clicca sulla casa"); break; }
        ho.roof[(q >> 16) & 255] = (Uint8)roo;
        remember();
        break; }
    case SPOSTA:
        i = piece_here();
        if (i < 0 && sel < 0) say("Clicca su un mobile o una pianta");
        sel = grab = i;                         /* a click chooses it, dragging moves it */
        if (i >= 0) { down = 1; gx = mx; gy = my; }
        break;
    case GOMMA:
        if ((i = piece_here()) >= 0) { remove_piece(i); remember(); break; }
        if (model) { say("Muri e stanze si tolgono nella Pianta"); break; }
        if (nearest(x, y, l, .2f, &v, &i, &j)) { Uint8 *e = v ? &ho.v[l][j][i] : &ho.h[l][j][i]; *e = *e == WALL ? NONE : WALL; remember(); break; }
        if (room(l, cx, cy)) erase_room(l, cx, cy);
        break;
    }
}
static void release(void)
{
    float x, y;
    int l = level_now();
    if (!down) return;
    down = 0;
    ground(l, &x, &y);
    if (holding) {
        Piece p = candidate();
        holding = 0;
        if (in_view() && fits(&p)) { ho.it[ho.n++] = p; sel = ho.n - 1; if (memcmp(&p, &past[upos % UNDO].it[grab], sizeof p)) remember(); else { ho = past[upos % UNDO]; sel = grab; dirty = 1; } }
        else { ho = past[upos % UNDO]; sel = grab; dirty = 1; say("Qui non c'è posto"); }
        return;
    }
    if (tool == STANZA) {
        int a = SDL_clamp((int)floorf(dx0), 0, GX - 1), b = SDL_clamp((int)floorf(dy0), 0, GY - 1), c = SDL_clamp((int)floorf(x), 0, GX - 1), d = SDL_clamp((int)floorf(y), 0, GY - 1);
        make_room(l, SDL_min(a, c), SDL_min(b, d), SDL_max(a, c), SDL_max(b, d));
    } else if (tool == MURO) {
        int a = SDL_clamp((int)lroundf(dx0), 0, GX), b = SDL_clamp((int)lroundf(dy0), 0, GY), c = SDL_clamp((int)lroundf(x), 0, GX), d = SDL_clamp((int)lroundf(y), 0, GY), n = 0;
        if (abs(c - a) >= abs(d - b)) { for (int i = SDL_min(a, c); i < SDL_max(a, c); i++) if (!ho.h[l][b][i]) { ho.h[l][b][i] = WALL; n++; } }
        else for (int j = SDL_min(b, d); j < SDL_max(b, d); j++) if (!ho.v[l][j][a]) { ho.v[l][j][a] = WALL; n++; }
        if (n) { tidy(); if (memcmp(&ho, &past[upos % UNDO], sizeof ho)) remember(); }
    }
}
/* returns 0 to leave the app */
static int press(int i)
{
    if (i < 0 || i >= nitems) { picking = 0; return 1; }
    Item it = items[i];
    switch (it.kind) {
    case K_TOOL: set_tool(it.arg); if (it.arg == MOBILI || it.arg == GIARDINO) picking = 1; break;
    case K_MODE: set_mode(it.arg); break;
    case K_LEVEL:
        lv = it.arg; dirty = 1; sel = -1;
        if (tool == GIARDINO && lv == 1) tool = MOBILI;
        if ((tool == MOBILI || tool == PAVIMENTO) && lv == 2) tool = COLORE;
        if (tool == TETTO && lv != 2) tool = COLORE;
        break;
    case K_TURN: turn = (turn + 1) & 3; dirty = 1; break;
    case K_SPIN: if (tool == SPOSTA) spin_piece(it.arg); else rot = (rot + it.arg) & 3; break;
    case K_MORE: picking = 1; break;
    case K_PICK: if (it.arg < NHOME) kind = it.arg; else gkind = it.arg; rot = 0; picking = 0; break;
    case K_FLOOR: flo = it.arg + 1; break;
    case K_COLOR: col = it.arg; break;
    case K_ROOF: roo = it.arg; break;
    case K_NEW: blank(); opening = 0; model = 0; tool = STANZA; break;
    case K_WORK: if (load(works[it.arg].name)) opening = 0; else say("Non riesco ad aprire questa casa"); break;
    case K_BTN: switch (it.arg) {
        case B_HOME: if (save()) return 0; say(FULL); break;
        case B_ANNULLA: step(-1); break;
        case B_RIFAI: step(1); break;
        case B_APRI: if (!save()) { say(FULL); break; } load_works(is_house); page = 0; opening = 1; toast_end = 0; thumb_page(); break;
        case B_SALVA: if (!*name && empty()) say("Prima disegna una stanza!"); else say(save() ? "Salvata in I miei lavori" : FULL); break;
        case B_INDIETRO: opening = 0; break;
        case B_PRIMA: page--; thumb_page(); break;
        case B_DOPO: page++; thumb_page(); break;
    } break;
    }
    return 1;
}
static void turn_one(void) { if (holding) held.rot = (held.rot + 1) & 3; else if (tool == SPOSTA) { if (!down) spin_piece(1); } else rot = (rot + 1) & 3; }
static int key(SDL_KeyboardEvent *k)
{
    SDL_Keycode s = k->keysym.sym;
    int b = -1, ctrl = k->keysym.mod & KMOD_CTRL;
    if (kit_key(k)) return 1;
    if (s == SDLK_r && !ctrl && !k->repeat) { turn_one(); return 1; }
    if (down) return 1;
    if (s == SDLK_ESCAPE && !k->repeat) { if (picking || opening) { picking = opening = 0; return 1; } b = B_HOME; }
    if (picking || opening) return 1;
    if (ctrl && s == SDLK_z) b = k->keysym.mod & KMOD_SHIFT ? B_RIFAI : B_ANNULLA;
    if (ctrl && s == SDLK_y) b = B_RIFAI;
    if (ctrl && s == SDLK_s) b = B_SALVA;
    if (ctrl && s == SDLK_o && !k->repeat) b = B_APRI;
    if (s == SDLK_TAB && !k->repeat) set_mode(!model);
    for (int i = 0; b >= 0 && i < nitems; i++) if (items[i].kind == K_BTN && items[i].arg == b) return press(i);
    return 1;
}
static int at(int x, int y)
{
    for (int i = nitems - 1; i >= 0; i--) if (SDL_PointInRect(&(SDL_Point){x, y}, &items[i].r)) return i;
    return -1;
}

int main(void)
{
    char s[40];
    kit_start("Architetto");
    f13 = font("Rubik-Bold", 13);
    make_pieces();
    for (int i = 0; i < NTOOL; i++) icon[i] = pic(ICON[i]);
    for (int i = 0; i < NBTN; i++) { btn[i][0] = pic(BTN[i]); snprintf(s, sizeof s, "%s_f", BTN[i]); btn[i][1] = pic(s); }
    card = pic("card"); card_f = pic("card_f"); bg_plain = pic("bg_plain"); turn_pic = pic("a_gira"); spin[0] = pic("a_sinistra"); spin[1] = pic("a_destra");
    blank();
    load_works(is_house);
    if (nworks) load(works[0].name);            /* go on with the last house */
    printf("architetto ready after %u ms\n", SDL_GetTicks()); fflush(stdout);
    draw();
    int seen = -1;
    for (;;) {
        SDL_Event ev;
        int again = 0;
        if (SDL_WaitEventTimeout(&ev, 400)) do switch (ev.type) {
            case SDL_QUIT: if (holding) { ho = past[upos % UNDO]; holding = 0; } save(); return 0;
            case SDL_WINDOWEVENT: again = 1; break;
            case SDL_KEYDOWN: if (!key(&ev.key)) return 0; again = 1; break;
            case SDL_MOUSEMOTION: {
                mx = ev.motion.x; my = ev.motion.y;
                if (down && tool == SPOSTA && !holding && hypot(mx - gx, my - gy) > 7) { held = ho.it[grab]; holding = 1; sel = -1; remove_piece(grab); dirty = again = 1; }
                int h = down ? hover : at(mx, my), now = 0;
                if (h != hover) { hover = h; again = 1; }
                if (!opening && !picking && (in_view() || down)) {          /* redraw only when the pointer reaches a new square */
                    float x, y;
                    ground(level_now(), &x, &y);
                    now = 1 + (int)floorf(x * 4 + 40) + 1000 * (int)floorf(y * 4 + 40);
                }
                if (now != seen) { seen = now; if (tool != PAVIMENTO && tool != COLORE && tool != TETTO) again = 1; }
                break; }
            case SDL_MOUSEBUTTONDOWN:
                mx = ev.button.x; my = ev.button.y;
                if (ev.button.button == SDL_BUTTON_RIGHT) { turn_one(); again = 1; break; }
                if (ev.button.button != SDL_BUTTON_LEFT || down) break;
                if (at(mx, my) < 0 && in_view() && !picking && !opening) click_view();
                else { if (!press(at(mx, my))) return 0; hover = -1; draw(); hover = at(mx, my); }
                again = 1;
                break;
            case SDL_MOUSEBUTTONUP: mx = ev.button.x; my = ev.button.y; if (ev.button.button == SDL_BUTTON_LEFT) { release(); again = 1; } break;
        } while (SDL_PollEvent(&ev));
        if (toast_end && SDL_TICKS_PASSED(SDL_GetTicks(), toast_end)) { toast_end = 0; again = 1; }
        if (!saved && !down && SDL_TICKS_PASSED(SDL_GetTicks(), changed_at + 8000)) { if (!save()) say(FULL); again = 1; }
        if (again) draw();
    }
}
