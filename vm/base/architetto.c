/* Architetto: draw the plan of a house or a castle on a grid, then see it as a model from a fixed angle.
   Nothing moves by itself: the picture is made again only after a change, so a slow computer is enough. */
#include "kit.h"
#include "premi.h"
#include "comune.h"
#include <stddef.h>

#define VX 104                                  /* the drawing area in the window */
#define VY 72
#define VW 584
#define VH 400
#define GX 18                                   /* the land, in metres */
#define GY 12
#define GM 18
#define MAXIT 150
#define UNDO 60
#define MARK "EEECASA1"
#define WH 1.75f                                /* height of a wall, and of the slab above it */
#define SLAB .12f
#define THICK .14f

typedef struct { Uint8 type, level, x, y, rot; } Piece;     /* x,y in half metres; level 2 is on the roof */
typedef struct {
    Uint8 bal[GY][GX], shape[2], dir[2], rail, ctop, cstone, croof, cflag, moat, spare[6], tag[8];   /* balconies and roof shapes; TAG says that this part is there */
    Uint8 cell[2][GY][GX], paint[2][GY][GX];                /* floor (0 = no room) and wall colour */
    Uint8 h[2][GY + 1][GX], v[2][GY][GX + 1];               /* on the grid lines: 0, WALL, DOOR, WINDOW */
    Uint8 ext[2], roof[2], n;
    Piece it[MAXIT];
} House;                                                    /* only bytes: saved exactly as it is, so new things go in front: old houses start at "cell" */
#define TAG "CASA-03"
#define CTAG "CAST-02"                         /* the same block, but it holds a castle */
#define GX1 12                                  /* until version 0.2 the land was smaller: those works are put in the middle */
#define GY1 8
typedef struct {
    Uint8 bal[GY1][GX1], shape[2], dir[2], rail, ctop, cstone, croof, cflag, moat, spare[6], tag[8];
    Uint8 cell[2][GY1][GX1], paint[2][GY1][GX1], h[2][GY1 + 1][GX1], v[2][GY1][GX1 + 1], ext[2], roof[2], n;
    Piece it[MAXIT];
} House1;
#define TAG1 "CASA-02"
#define CTAG1 "CAST-01"
#define OLDPART offsetof(House1, cell)
enum { NONE, WALL, DOOR, WINDOW };

typedef struct {                                            /* the house as seen after turning it */
    int nx, ny;
    Uint8 bal[GM][GM], cell[2][GM][GM], paint[2][GM][GM], h[2][GM + 1][GM], v[2][GM][GM + 1];
    Uint32 cid[2][GM][GM], hid[2][GM + 1][GM], vid[2][GM][GM + 1];
    Piece it[MAXIT];
} View;

enum { STANZA, MURO, PORTA, FINESTRA, MOBILI, GIARDINO, PAVIMENTO, COLORE, TETTO, BALCONE, SPOSTA, GOMMA, CMURA, CTORRI, CPORTE, CFOSSATO, NTOOL };
enum { B_HOME, B_ANNULLA, B_RIFAI, B_APRI, B_SALVA, B_INDIETRO, B_PRIMA, B_DOPO, B_NUOVO, NBTN };
enum { K_NONE, K_BTN, K_TOOL, K_MODE, K_LEVEL, K_TURN, K_MORE, K_FLOOR, K_COLOR, K_ROOF, K_PICK, K_WORK, K_NEW, K_SPIN, K_TAB, K_SHAPE, K_RAIL, K_WHICH, K_ONROOF, K_TOP, K_ALLTOP, K_GATEK, K_MOAT, K_PAIR, K_PART, K_CCOL, K_ZOOM, K_FOTO, K_SHOOT, K_CHIP, K_OPEN, K_ALLBACK, K_SKY, K_AROUND, K_WALK, K_SHOTOK };
enum { ID_CELL = 1, ID_ITEM, ID_H, ID_V, ID_EXT, ID_ROOF, ID_NODE };
#define ID(k, l, i) ((Uint32)(k) << 24 | (Uint32)(l) << 16 | (Uint32)(i))

typedef struct { SDL_Rect r; int kind, arg; } Item;

static const char *TOOL[NTOOL] = {"Stanza", "Muro", "Porta", "Finestra", "Mobili", "Giardino", "Pavimento", "Colore", "Tetto", "Balcone", "Sposta", "Gomma", "Mura", "Torri", "Porte", "Fossato"};
static const char *ICON[NTOOL] = {"a_stanza", "a_muro", "a_porta", "a_finestra", "a_mobili", "a_giardino", "a_pavimento", "a_colore", "a_tetto", "a_balcone", "a_sposta", "a_gomma"};
static const char *HELP[NTOOL] = {"Trascina sul foglio per fare una stanza.", "Trascina lungo le righe per fare un muro.", "Clicca su un muro per mettere una porta.",
    "Clicca su un muro per mettere una finestra.", "", "", "Clicca su una stanza.", "Clicca su una stanza o sui muri fuori.", "", "Scegli la ringhiera.",
    "Clicca una cosa per girarla, trascinala per spostarla. Se è ingrandito, trascina il prato.", "Clicca su una cosa per toglierla."};
static const int INPLAN[] = {STANZA, MURO, PORTA, FINESTRA, BALCONE, MOBILI, GIARDINO, SPOSTA, GOMMA};
static const int INMODEL[] = {MOBILI, GIARDINO, PAVIMENTO, COLORE, TETTO, BALCONE, SPOSTA, GOMMA};
static const int CPLAN[] = {CMURA, CTORRI, CPORTE, CFOSSATO, MOBILI, GIARDINO, COLORE, SPOSTA, GOMMA};      /* the same for a castle; in the model without the first */
static const char *BTN[NBTN] = {"b_esci", "b_annulla", "b_rifai", "b_apri", "b_salva", "b_indietro", "b_prima", "b_dopo", "b_nuovo"};

#define NCOL 16
static const Uint32 COL[NCOL] = {0xffffff, 0xfff1d6, 0xffc52b, 0xffb36b, 0xe23c36, 0xff8fd0, 0xb9a2ff, 0x8b5cf0, 0x6fd3ff, 0x2f6df4, 0x9be05a, 0x34b257, 0xc98a3d, 0x8a5a2b, 0x9aa6c4, 0x4a4f6e};
#define NFLOOR 10
static const Uint32 FLO[NFLOOR + 1][2] = {{0, 0}, {0xf0c98a, 0xd9ab63}, {0xb87a45, 0x9c6334}, {0xffe9b8, 0xf0d596}, {0xb5e4f5, 0x8fd0ea}, {0xf4f1fa, 0xd8d0e6},
    {0xffc2dc, 0}, {0xc9b2f2, 0}, {0xb5e0a0, 0}, {0xb5552f, 0x9c4526}, {0x9aa6c4, 0x8792b3}};       /* two colours: planks (1, 2) or tiles */
#define NROOF 12
static const Uint32 ROO[NROOF] = {0xd9402f, 0x2f6df4, 0x8a5a2b, 0x34a05c, 0x5a6080, 0xe6dcf3, 0xf08a35, 0xf5c02e, 0x8b5cf0, 0xf078b4, 0x22a7a7, 0x3a3f5c};
enum { HIP, TERRACE, GABLE, SHED, FLATTOP, MANSARD, TENT, DOME, CASTLE, GREEN, NSHAPE };
static const char *SHAPE[NSHAPE] = {"Quattro lati", "Terrazza", "A capanna", "Pendenza", "Piatto", "Mansarda", "A punta", "Cupola", "Castello", "Giardino"};
#define LEVELROOF(s) ((s) == TERRACE || (s) == FLATTOP || (s) == CASTLE || (s) == GREEN || (s) == DOME)
#define WALKROOF(s) ((s) == TERRACE || (s) == CASTLE || (s) == GREEN)
#define TURNROOF(s) ((s) == GABLE || (s) == SHED)
#define NRAIL 4
static const char *RAIL[NRAIL] = {"Bianca", "Legno", "Ferro", "Vetro"};

/* ---------------------------------------------------------------- the pieces, made of boxes, balls and small roofs */
typedef struct { float x0, y0, z0, x1, y1, z1; Uint32 c; int ball; } Box;
#define MAXBOX 24
static Box *bx;
static int nb;
static void B(float x0, float y0, float z0, float x1, float y1, float z1, Uint32 c) { if (nb < MAXBOX) bx[nb++] = (Box){x0, y0, z0, x1, y1, z1, c, 0}; }
static void O(float x, float y, float z, float r, Uint32 c) { if (nb < MAXBOX) bx[nb++] = (Box){x - r, y - r, z - r, x + r, y + r, z + r, c, 1}; }
#define WOOD 0xc98a3d
static void P(int kind, float x0, float y0, float z0, float x1, float y1, float z1, Uint32 c) { if (nb < MAXBOX) bx[nb++] = (Box){x0, y0, z0, x1, y1, z1, c, kind}; }
enum { RIDGEX = 2, RIDGEY, POINT };             /* small roofs: ridge along x, ridge along y, or a pyramid */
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

#define STONE 0xb9b3c9
#define GREEN1 0x34b257
#define GREEN2 0x4cc05c
#define IRON 0x4a4f6e
static void tavolino(void) { legs(.06, .06, .94, .44, .26); B(.03, .03, .26, .97, .47, .33, 0xdba35a); B(.2, .15, .33, .45, .35, .36, 0xe23c36); }
static void camino(void) { B(.05, .04, 0, 1.45, .4, .95, STONE); B(.38, .4, .04, 1.12, .42, .66, 0x2a1d2b); B(.5, .42, .04, 1, .44, .14, DWOOD); B(.56, .43, .14, .94, .45, .36, 0xff8a2b); B(.66, .44, .14, .84, .46, .52, SUN); B(0, .02, .95, 1.5, .5, 1.04, WOOD); B(.35, .04, 1.04, 1.15, .28, 1.7, STONE); }
static void piano(void) { B(.05, .04, 0, 1.45, .28, 1.05, 0x4b2e63); B(.05, .28, .46, 1.45, .48, .55, 0x4b2e63); B(.12, .3, .55, 1.38, .47, .57, SNOW); for (int i = 0; i < 6; i++) B(.2 + i * .19, .3, .57, .28 + i * .19, .4, .59, 0x1d1d2b); B(.5, .28, .72, 1, .3, .95, SNOW); }
static void acquario(void) { B(.04, .04, 0, .96, .46, .5, DWOOD); B(.04, .04, .5, .96, .46, 1.05, 0x6fd3ff); B(.12, .46, .54, .2, .47, .85, GREEN1); B(.35, .46, .78, .52, .47, .88, 0xff8a2b); B(.62, .46, .64, .78, .47, .74, 0xffd45c); B(.03, .03, 1.05, .97, .47, 1.12, 0x4b2e63); }
static void orologio(void) { B(.08, .08, 0, .42, .42, 1.6, 0xa8642f); B(.14, .42, .3, .36, .43, 1, 0xffe9b8); B(.22, .43, .4, .28, .44, .85, SUN); B(.12, .42, 1.15, .38, .43, 1.48, SNOW); B(.24, .43, 1.3, .26, .44, 1.44, NIGHT); B(.24, .43, 1.3, .34, .44, 1.33, NIGHT); P(POINT, .04, .04, 1.6, .46, .46, 1.75, 0xa8642f); }
static void pouf(void) { B(.06, .06, 0, .44, .44, .26, 0xf078b4); B(.04, .04, .26, .46, .46, .34, 0xff9fcb); }
static void comodino(void) { B(.05, .05, 0, .45, .42, .4, WOOD); B(.09, .42, .08, .41, .44, .2, 0xdba35a); B(.09, .42, .23, .41, .44, .35, 0xdba35a); B(.22, .2, .4, .28, .26, .56, IRON); P(POINT, .1, .08, .56, .4, .38, .84, 0xffe07a); }
static void castello(void) { for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) B(.03 + i * .87, .03 + j * 1.87, 0, .1 + i * .87, .1 + j * 1.87, 1.55, 0x2f6df4);
    for (int i = 0; i < 2; i++) { float z = .15 + i * .85; B(.05, .05, z, .95, 1.95, z + .12, 0x2f6df4); B(.09, .1, z + .12, .91, .55, z + .25, SNOW); B(.07, .5, z + .12, .93, 1.9, z + .27, i ? 0xffc52b : 0x34b257); }
    B(.9, 1.3, 0, .95, 1.36, 1.4, SNOW); B(.9, 1.6, 0, .95, 1.66, 1.4, SNOW); for (int i = 0; i < 4; i++) B(.92, 1.3, .22 + i * .28, .96, 1.66, .27 + i * .28, SNOW); }
static void cassetti(void) { B(.03, .04, 0, .97, .44, .85, 0xf4f1fa); for (int i = 0; i < 3; i++) { B(.09, .44, .07 + i * .26, .91, .46, .28 + i * .26, 0xb9a2ff); B(.45, .46, .16 + i * .26, .55, .48, .2 + i * .26, SUN); } B(.6, .12, .85, .85, .3, .97, 0xf078b4); }
static void specchio(void) { B(.05, .15, 0, .45, .35, .08, WOOD); B(.03, .2, .08, .47, .28, 1.5, WOOD); B(.08, .28, .16, .42, .29, 1.42, 0xbfeaff); B(.14, .29, .9, .2, .3, 1.3, SNOW); }
static void orsetto(void) { O(.16, .3, .07, .08, 0xb8763a); O(.34, .3, .07, .08, 0xb8763a); O(.25, .25, .22, .17, 0xb8763a); O(.25, .27, .52, .14, 0xc98a4a); O(.14, .24, .66, .055, 0xb8763a); O(.36, .24, .66, .055, 0xb8763a); O(.25, .42, .5, .06, 0xffe0b0); O(.27, .47, .53, .022, NIGHT); }
static void tavolone(void) { legs(.1, .1, 1.9, .9, .5); B(.04, .04, .5, 1.96, .96, .6, 0xb8763a); B(.8, .35, .6, 1.2, .65, .63, SNOW); O(.92, .5, .7, .07, 0xe23c36); O(1.08, .5, .7, .07, 0x9be05a); }
static void sgabello(void) { B(.21, .21, 0, .29, .29, .5, IRON); B(.1, .1, 0, .4, .4, .04, IRON); B(.08, .08, .5, .42, .42, .6, 0xffc52b); }
static void isola(void) { B(.1, .1, 0, 1.9, .8, .6, 0x8fd0ea); B(.03, .03, .6, 1.97, .97, .68, 0xf4f1fa); B(.25, .2, .68, .75, .6, .69, 0x9aa6c4); B(.47, .12, .69, .53, .18, .92, 0xc3cbe2); B(1.2, .25, .68, 1.65, .6, .72, WOOD); O(1.42, .42, .78, .07, 0xff8a2b); }
static void credenza(void) { B(.03, .04, 0, .97, .46, .6, 0xc98a3d); B(.08, .46, .06, .48, .48, .54, 0xe8b45c); B(.52, .46, .06, .92, .48, .54, 0xe8b45c); B(.03, .04, .6, .97, .3, 1.4, 0xa8642f); B(.09, .3, .68, .91, .31, .98, 0xffe9b8); B(.09, .3, 1.04, .91, .31, 1.34, 0xffe9b8); B(.18, .31, .68, .34, .33, .86, 0x2f9df4); B(.5, .31, .68, .72, .33, .8, 0xe23c36); B(.3, .31, 1.04, .5, .33, 1.2, 0x34b257); }
static void lavapiatti(void) { B(.02, .03, 0, .48, .46, .6, 0xdfe6f2); B(.05, .46, .06, .45, .48, .46, 0xc3cbe2); B(.05, .46, .49, .45, .48, .57, IRON); B(.1, .48, .4, .4, .5, .43, SNOW); B(.02, .03, .6, .48, .5, .67, 0x8b5cf0); }
static void lavatrice(void) { B(.02, .03, 0, .48, .45, .72, SNOW); B(.08, .45, .12, .42, .46, .48, 0x9aa6c4); B(.13, .46, .17, .37, .47, .43, 0x3d9fe0); B(.17, .47, .3, .27, .48, .38, 0xbfeaff); B(.06, .45, .56, .2, .46, .66, 0xb9a2ff); B(.34, .45, .57, .42, .46, .65, SUN); }
static void bidet(void) { B(.14, .12, 0, .36, .66, .3, SNOW); B(.08, .06, .3, .42, .72, .4, SNOW); B(.14, .2, .4, .36, .62, .41, 0x9fe0ff); B(.22, .08, .4, .28, .14, .56, 0xc3cbe2); }
static void mobagno(void) { B(.03, .05, .1, .97, .44, .5, 0x22a7a7); B(.08, .44, .16, .48, .46, .44, 0x4cc4c4); B(.52, .44, .16, .92, .46, .44, 0x4cc4c4); B(0, .03, .5, 1, .48, .58, SNOW); B(.3, .14, .58, .7, .4, .59, 0x6fd3ff); B(.1, .03, .8, .9, .07, 1.5, 0xe6dcf3); B(.14, .07, .84, .86, .08, 1.46, 0xbfeaff); B(.2, .08, 1.1, .28, .09, 1.4, SNOW); }
static void asciugamani(void) { B(.06, .2, 0, .12, .3, 1, 0xc3cbe2); B(.88, .2, 0, .94, .3, 1, 0xc3cbe2); B(.06, .22, .95, .94, .28, 1, 0xc3cbe2); B(.16, .18, .35, .48, .32, 1.02, 0xff8fd0); B(.54, .18, .5, .84, .32, 1.02, 0x6fd3ff); }
static void chiocciola(void) { static const float X[8] = {.02, .34, .66, .66, .66, .34, .02, .02}, Y[8] = {.66, .66, .66, .34, .02, .02, .02, .34}; for (int i = 0; i < 8; i++) B(X[i], Y[i], .1 + i * .21, X[i] + .32, Y[i] + .32, .19 + i * .21, i % 2 ? 0xffd986 : 0xe8b45c); B(.45, .45, 0, .55, .55, 1.85, 0x8b5cf0); }
static void pingpong(void) { legs(.2, .2, 2.3, 1.3, .5); B(.05, .05, .5, 2.45, 1.45, .56, 0x2f6df4); B(.08, .73, .56, 2.42, .77, .565, SNOW); B(1.23, .02, .56, 1.27, 1.48, .7, SNOW); B(.4, .3, .565, .62, .5, .59, 0xe23c36); B(1.8, .95, .565, 2.02, 1.15, .59, 0x34b257); }
static void tenda(void) { P(POINT, .1, .1, 0, 1.4, 1.4, 1.5, 0xff8a5c); B(.72, .72, 1.42, .78, .78, 1.68, DWOOD); P(RIDGEY, .5, 1.1, 0, 1, 1.42, .62, 0xffd45c); }
static void baule(void) { B(.05, .06, 0, .95, .44, .38, 0xe23c36); B(.02, .04, .38, .98, .47, .48, 0xffc52b); B(.42, .44, .22, .58, .47, .4, SUN); O(.3, .22, .55, .08, 0x2f9df4); O(.62, .24, .56, .09, 0x34b257); }
static void robot(void) { B(.12, .16, 0, .22, .34, .22, IRON); B(.28, .16, 0, .38, .34, .22, IRON); B(.08, .12, .22, .42, .38, .62, 0x9aa6c4); B(.16, .38, .32, .34, .39, .5, 0x6fd3ff); B(.12, .14, .66, .38, .36, .92, 0xc3cbe2); B(.16, .36, .76, .22, .37, .84, NIGHT); B(.28, .36, .76, .34, .37, .84, NIGHT); B(.235, .23, .92, .265, .27, 1.02, IRON); O(.25, .25, 1.06, .05, 0xe23c36); }
static void batteria(void) { B(.4, .55, .05, 1.1, 1, .65, 0xe23c36); B(.46, 1, .11, 1.04, 1.02, .59, SNOW); B(.45, .5, .65, .75, .8, .85, 0xffc52b); B(.8, .5, .65, 1.1, .8, .85, 0xffc52b); B(.05, .75, .3, .35, 1.05, .52, 0x2f9df4); B(1.15, .7, 0, 1.45, 1.05, .5, 0x2f9df4); B(.16, .4, 0, .19, .43, 1.05, IRON); B(.02, .26, 1.05, .34, .58, 1.07, SUN); B(1.3, .4, 0, 1.33, .43, 1.1, IRON); B(1.15, .26, 1.1, 1.47, .58, 1.12, SUN); B(.6, .1, 0, .9, .38, .4, 0x4b2e63); }
static void cavalletto(void) { B(.1, .2, 0, .17, .27, 1.3, WOOD); B(.83, .2, 0, .9, .27, 1.3, WOOD); B(.47, .06, 0, .53, .12, 1.3, WOOD); B(.05, .27, .42, .95, .36, .48, WOOD); B(.08, .27, .48, .92, .3, 1.2, SNOW); B(.14, .3, .54, .86, .31, .72, 0x9be05a); B(.14, .3, .72, .86, .31, 1.14, 0x8fdcff); B(.62, .31, .92, .76, .32, 1.06, SUN); B(.28, .31, .62, .5, .32, .86, 0xe23c36); }
static void telescopio(void) { B(.08, .1, 0, .12, .14, .7, WOOD); B(.38, .1, 0, .42, .14, .7, WOOD); B(.23, .38, 0, .27, .42, .7, WOOD); B(.2, .2, .7, .3, .3, .8, IRON); B(.17, .02, .72, .33, .2, .9, 0x2f6df4); B(.17, .2, .82, .33, .36, 1, 0x2f6df4); B(.14, .36, .9, .36, .5, 1.12, 0x5cb6ff); }
static void palma(void) { for (int i = 0; i < 5; i++) B(.42 + i * .015, .42, i * .32, .56 + i * .015, .56, .32 + i * .32, i % 2 ? 0xb8864a : 0xa8742f); for (int i = 0; i < 4; i++) { float a = i * 1.571f, c = .55 + .3 * cosf(a), d = .5 + .3 * sinf(a); O(c, d, 1.62, .16, GREEN1); } O(.55, .5, 1.75, .22, GREEN2); O(.45, .62, 1.52, .06, 0x8a5a2b); O(.62, .62, 1.52, .06, 0x8a5a2b); }
static void melo(void) { B(.43, .43, 0, .57, .57, .7, DWOOD); O(.5, .5, 1.15, .46, GREEN1); O(.32, .74, 1.2, .06, 0xe23c36); O(.62, .8, 1, .06, 0xe23c36); O(.82, .6, 1.25, .06, 0xe23c36); O(.55, .72, 1.42, .06, 0xe23c36); O(.8, .66, .95, .06, 0xe23c36); }
static void ciliegio(void) { B(.43, .43, 0, .57, .57, .8, DWOOD); O(.5, .5, 1.2, .42, 0xff9fcb); O(.3, .55, 1.45, .25, 0xffb8da); O(.62, .42, 1.6, .28, 0xffc6e2); }
static void siepe(void) { B(.02, .06, 0, .98, .44, .55, 0x2f9a55); B(.1, .44, .1, .24, .46, .22, GREEN2); B(.45, .44, .28, .6, .46, .4, GREEN2); B(.74, .44, .12, .88, .46, .24, GREEN2); }
static void orto(void) { B(.03, .03, 0, 1.47, .97, .12, 0x8a5a2b); B(.1, .1, .12, 1.4, .9, .125, 0x6b4320); for (int i = 0; i < 5; i++) { float x = .24 + i * .26; O(x, .28, .2, .08, GREEN2); O(x, .72, .2, .07, i % 2 ? 0xe23c36 : 0xff8a2b); } }
static void girasoli(void) { static const float P_[3][3] = {{.14, .2, .85}, {.36, .16, 1.05}, {.27, .38, .7}}; B(.04, .04, 0, .46, .46, .06, 0x8a5a2b); for (int i = 0; i < 3; i++) { float x = P_[i][0], y = P_[i][1], z = P_[i][2]; B(x - .015, y - .015, .06, x + .015, y + .015, z, GREEN1); O(x, y, z, .1, SUN); O(x + .02, y + .03, z + .01, .045, 0x8a5a2b); } }
static void cactus(void) { B(.12, .12, 0, .38, .38, .22, 0xe07a3d); B(.19, .19, .22, .31, .31, .95, 0x2f9a55); B(.31, .21, .5, .44, .29, .58, 0x2f9a55); B(.37, .21, .58, .44, .29, .8, 0x2f9a55); B(.06, .21, .4, .19, .29, .48, 0x2f9a55); B(.06, .21, .48, .13, .29, .68, 0x2f9a55); O(.25, .25, .99, .06, 0xff8fd0); }
static void fioriera(void) { B(.04, .12, 0, .96, .4, .26, 0xe07a3d); B(.02, .1, .22, .98, .42, .28, 0xf09858); for (int i = 0; i < 4; i++) { O(.16 + i * .225, .24, .36, .1, GREEN1); O(.16 + i * .225, .3, .46, .065, i % 2 ? SUN : 0xff5fa8); } }
static void scivolo(void) { for (int i = 0; i < 2; i++) { B(.08, .2 + i * .52, 0, .15, .27 + i * .52, 1.5, 0xe23c36); B(.6, .2 + i * .52, 0, .67, .27 + i * .52, 1.5, 0xe23c36); } for (int i = 0; i < 4; i++) B(.03, .2, .2 + i * .22, .1, .8, .26 + i * .22, SUN); B(.08, .2, 1, .7, .8, 1.06, SUN); for (int i = 0; i < 9; i++) B(.7 + i * .19, .22, .92 - i * .1, .89 + i * .19, .78, 1 - i * .1, i % 2 ? 0x3fa7f5 : 0x5cb6ff); P(RIDGEY, .02, .12, 1.5, .73, .88, 1.85, 0x34b257); }
static void sabbiera(void) { B(.03, .03, 0, 1.47, .15, .18, WOOD); B(.03, .15, 0, .15, 1.35, .18, WOOD); B(.15, .15, 0, 1.35, 1.35, .1, 0xffe0a0); B(1.35, .15, 0, 1.47, 1.35, .18, WOOD); B(.03, 1.35, 0, 1.47, 1.47, .18, WOOD); P(POINT, .3, .35, .1, .85, .9, .45, 0xf5cd80); B(.95, .8, .1, 1.15, 1, .32, 0xe23c36); B(.55, 1, .1, .62, 1.3, .14, 0x2f9df4); }
static void canestro(void) { B(.42, .1, 0, .54, .22, 1.35, IRON); B(.1, .22, 1.05, .86, .27, 1.65, SNOW); B(.32, .27, 1.18, .64, .275, 1.42, 0xe23c36); B(.36, .275, 1.22, .6, .28, 1.38, SNOW); B(.33, .28, 1.16, .63, .58, 1.2, 0xff7a3d); O(.75, .8, .13, .12, 0xff8a2b); }
static void salterello(void) { for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) B(.25 + i * 1.42, .25 + j * 1.42, 0, .33 + i * 1.42, .33 + j * 1.42, .38, IRON); B(.1, .1, .38, 1.9, 1.9, .46, 0x2f6df4); B(.3, .3, .46, 1.7, 1.7, .47, 0x2a2d44); B(.85, .92, .47, 1.15, 1.08, .475, SUN); B(.92, .85, .475, 1.08, 1.15, .48, SUN); }
static void casetta(void) { B(.15, .15, 0, 1.35, 1.35, .95, 0xffc52b); B(.3, 1.35, 0, .72, 1.37, .7, 0x8b5cf0); B(.62, 1.37, .32, .67, 1.38, .37, SUN); B(.86, 1.35, .4, 1.2, 1.37, .72, SNOW); B(.9, 1.37, .44, 1.16, 1.38, .68, 0x8fdcff); B(1.35, .5, .4, 1.37, 1, .72, SNOW); B(1.37, .54, .44, 1.38, .96, .68, 0x6fc4ea); P(RIDGEY, .02, .05, .95, 1.48, 1.48, 1.55, 0xe23c36); }
static void porta_calcio(void) { B(.08, .1, 0, .13, .15, .9, 0xd8d0e6); B(1.87, .1, 0, 1.92, .15, .9, 0xd8d0e6); for (int i = 0; i < 6; i++) B(.35 + i * .27, .12, 0, .37 + i * .27, .14, .9, 0xe9e3f3); for (int i = 0; i < 3; i++) B(.13, .11, .22 + i * .24, 1.87, .13, .24 + i * .24, 0xe9e3f3); B(.08, .1, .9, 1.92, .7, .92, 0xf4f1fa); B(.06, .7, 0, .14, .78, .95, SNOW); B(1.86, .7, 0, 1.94, .78, .95, SNOW); B(.06, .7, .95, 1.94, .78, 1.03, SNOW); O(1.2, .85, .11, .1, SNOW); }
static void bici(void) { for (int i = 0; i < 2; i++) { float x = .08 + i * .86; B(x, .22, .16, x + .46, .26, .32, 0x2a2d44); B(x + .08, .22, .06, x + .38, .26, .42, 0x2a2d44); B(x + .12, .26, .14, x + .34, .27, .34, 0xc3cbe2); } B(.3, .22, .42, 1.14, .27, .5, 0xe23c36); B(.6, .22, .22, .72, .27, .62, 0xe23c36); B(.52, .18, .62, .8, .31, .68, NIGHT); B(1.08, .22, .42, 1.15, .27, .78, 0xe23c36); B(1.06, .08, .78, 1.13, .42, .83, IRON); }
static void cuccia(void) { B(.14, .14, 0, .86, .86, .5, 0xffb36b); B(.32, .86, 0, .68, .87, .38, 0x4b2e1a); P(RIDGEY, .05, .06, .5, .95, .96, .85, 0xe23c36); B(.42, .87, .4, .58, .88, .47, SNOW); }
static void laghetto(void) { B(.3, .06, 0, 1.7, 1.44, .03, STONE); B(.06, .3, 0, 1.94, 1.2, .031, STONE); B(.38, .16, .031, 1.62, 1.34, .034, 0x4fb8ea); B(.16, .38, .034, 1.84, 1.12, .035, 0x4fb8ea); B(.5, .4, .035, .8, .62, .038, GREEN1); B(1.15, .85, .035, 1.42, 1.05, .038, GREEN2); O(.65, .5, .06, .05, 0xff8fd0); B(1.2, .4, .035, 1.4, .46, .036, 0xff8a2b); }
static void muretto(void) { B(0, .12, 0, 1, .38, .5, STONE); B(0, .38, .16, 1, .385, .18, 0x958ea8); B(0, .38, .33, 1, .385, .35, 0x958ea8); B(.3, .38, 0, .32, .385, .16, 0x958ea8); B(.65, .38, .18, .67, .385, .33, 0x958ea8); B(0, .08, .5, 1, .42, .56, 0xd8d3e2); }
static void cancello(void) { for (int i = 0; i < 2; i++) { B(.02 + i * 1.7, .1, 0, .28 + i * 1.7, .4, .95, STONE); P(POINT, 0 + i * 1.7, .08, .95, .3 + i * 1.7, .42, 1.12, 0xe23c36); } B(.28, .22, .14, 1.72, .27, .2, IRON); B(.28, .22, .68, 1.72, .27, .74, IRON); for (int i = 0; i < 7; i++) B(.36 + i * .2, .22, .08, .41 + i * .2, .27, .85, IRON); }
static void tavolo_fuori(void) { B(.68, .68, 0, .82, .82, .5, SNOW); B(.35, .35, .5, 1.15, 1.15, .57, SNOW); static const float Q[4][2] = {{.6, .02}, {.02, .6}, {1.18, .6}, {.6, 1.18}}; for (int i = 0; i < 4; i++) B(Q[i][0], Q[i][1], 0, Q[i][0] + .3, Q[i][1] + .3, .32, i & 1 ? 0x34b257 : 0xffc52b); O(.75, .75, .65, .08, 0xe23c36); }
static void sdraio(void) { B(.05, .1, 0, .1, .16, .22, SNOW); B(.4, 1.3, 0, .45, 1.36, .22, SNOW); B(.05, 1.3, 0, .1, 1.36, .22, SNOW); B(.4, .1, 0, .45, .16, .22, SNOW); B(.04, .45, .22, .46, 1.46, .3, 0x3fa7f5); for (int i = 0; i < 3; i++) B(.04, .7 + i * .28, .3, .46, .8 + i * .28, .305, SNOW); for (int i = 0; i < 4; i++) B(.04, .36 - i * .1, .24 + i * .1, .46, .46 - i * .1, .4 + i * .1, i % 2 ? SNOW : 0x3fa7f5); }
static void ombrellone(void) { B(.6, .6, 0, .9, .9, .08, STONE); B(.72, .72, .08, .78, .78, 1.3, SNOW); P(POINT, .05, .05, 1.2, 1.45, 1.45, 1.62, 0xff5a4d); O(.75, .75, 1.63, .05, SUN); }
static void barbecue(void) { B(.12, .1, 0, .17, .15, .5, IRON); B(.83, .1, 0, .88, .15, .5, IRON); B(.12, .37, 0, .17, .42, .5, IRON); B(.83, .37, 0, .88, .42, .5, IRON); B(.08, .06, .5, .92, .46, .68, 0xe23c36); B(.13, .11, .68, .87, .41, .69, 0x2a2d44); B(.22, .17, .69, .42, .35, .73, 0xa8502f); B(.55, .2, .69, .8, .26, .74, 0xffb36b); B(.55, .3, .69, .8, .36, .74, 0xffb36b); }
static void fontana(void) { B(.1, .1, 0, 1.4, 1.4, .3, STONE); B(.22, .22, .3, 1.28, 1.28, .31, 0x5fc8f5); B(.65, .65, .31, .85, .85, .75, STONE); B(.45, .45, .75, 1.05, 1.05, .85, STONE); B(.52, .52, .85, .98, .98, .86, 0x5fc8f5); O(.75, .75, .98, .1, 0xbfeaff); O(.75, .75, 1.15, .06, 0xe6f8ff); }
static void lampione(void) { B(.15, .15, 0, .35, .35, .12, IRON); B(.225, .225, .12, .275, .275, 1.35, IRON); B(.14, .14, 1.35, .36, .36, 1.62, 0xffe07a); P(POINT, .08, .08, 1.62, .42, .42, 1.8, IRON); }
static void gazebo(void) { B(.1, .1, 0, 2.4, 2.4, .08, 0xe3b27a); B(.15, .15, .08, .27, .27, 1.35, SNOW); B(2.23, .15, .08, 2.35, .27, 1.35, SNOW); B(.15, 2.23, .08, .27, 2.35, 1.35, SNOW); B(.8, .35, .08, 1.7, .7, .4, WOOD); B(.8, 1, .08, 1.7, 1.6, .5, SNOW); B(2.23, 2.23, .08, 2.35, 2.35, 1.35, SNOW); P(POINT, 0, 0, 1.35, 2.5, 2.5, 2.05, 0x22a7a7); }
static void comignolo(void) { B(.1, .1, 0, .4, .4, .85, 0xc4623e); B(.05, .05, .85, .45, .45, .93, 0xe6dcf3); B(.15, .15, .93, .35, .35, 1.03, IRON); }
static void pannelli(void) { B(.03, .03, 0, 1.97, .97, .05, 0xdfe6f2); for (int i = 0; i < 4; i++) for (int j = 0; j < 2; j++) B(.07 + i * .48, .07 + j * .45, .05, .5 + i * .48, .48 + j * .45, .055, 0x2450b8); }
static void lucernario(void) { B(.05, .05, 0, .95, .95, .05, SNOW); B(.14, .14, .05, .86, .86, .055, 0x8fdcff); }
static void abbaino(void) { B(.1, 0, 0, .9, .86, .68, 0xfff1d6); B(.24, .86, .14, .76, .88, .6, SNOW); B(.29, .88, .19, .48, .89, .55, 0x8fdcff); B(.52, .88, .19, .71, .89, .55, 0x8fdcff); P(RIDGEY, 0, 0, .68, 1, .98, 1.05, 0xd9402f); }
static void antenna(void) { B(.225, .225, 0, .275, .275, 1.3, 0x9aa6c4); B(.02, .23, 1.18, .48, .27, 1.22, 0x9aa6c4); B(.08, .23, 1, .42, .27, 1.04, 0x9aa6c4); B(.14, .23, .82, .36, .27, .86, 0x9aa6c4); }
static void parabola(void) { B(.2, .2, 0, .28, .28, .5, IRON); O(.25, .25, .66, .22, 0xf4f1fa); O(.33, .36, .68, .05, 0xe23c36); }
static void bandiera(void) { B(.1, .23, 0, .15, .28, 1.5, SNOW); B(.15, .24, 1.1, .3, .27, 1.45, 0x34b257); B(.3, .24, 1.1, .45, .27, 1.45, SNOW); B(.45, .24, 1.1, .6, .27, 1.45, 0xe23c36); O(.125, .255, 1.54, .04, SUN); }
static void nido(void) { B(.15, .15, 0, .85, .85, .2, 0xa8742f); B(.27, .27, .2, .73, .73, .21, 0x6b4320); O(.4, .6, .3, .1, SNOW); O(.6, .5, .3, .1, SNOW); B(.44, .4, .2, .48, .44, .5, 0xff7a3d); O(.46, .42, .62, .16, SNOW); B(.5, .5, .6, .56, .56, .95, SNOW); O(.53, .53, 1, .08, SNOW); B(.52, .58, .96, .56, .78, 1, 0xff7a3d); }

/* ---- for the castles. CS, CT and CF are "the colour of the stones, roofs and flags of this castle" */
#define CS 0x1000000
#define CT 0x2000000
#define CF 0x3000000
enum { TUBE = POINT + 1, CONE, BRICK, MERLI, WIN, GATE_, HOLE, FLAG_ };      /* round wall, pointed roof, stone block, block with battlements, then flat things on a wall: window, door, dark opening; flag */
#define SKIN 0xffd2a6
static void person(float x, float y, Uint32 c, Uint32 legs_)
{
    B(x - .09, y - .06, 0, x + .09, y + .06, .26, legs_); B(x - .12, y - .08, .26, x + .12, y + .08, .56, c);
    B(x - .17, y - .05, .3, x - .12, y + .05, .54, c); B(x + .12, y - .05, .3, x + .17, y + .05, .54, c); O(x, y, .67, .11, SKIN);
}
static void palazzo(void) { P(BRICK, .1, .1, 0, 2.9, 1.9, 1.7, CS); P(RIDGEX, 0, 0, 1.7, 3, 2, 2.65, CT); P(GATE_, 1.22, 1.9, 0, 1.78, 1.91, .82, WOOD); for (int i = 0; i < 4; i++) P(WIN, .3 + i * .67, 1.9, 1.05, .59 + i * .67, 1.91, 1.52, 0); P(WIN, .45, 1.9, .3, .74, 1.91, .75, 0); P(WIN, 2.26, 1.9, .3, 2.55, 1.91, .75, 0);
    for (int i = 0; i < 2; i++) { P(WIN, 2.9, .45 + i * .8, 1.05, 2.91, .75 + i * .8, 1.52, 0); P(WIN, 2.9, .45 + i * .8, .3, 2.91, .75 + i * .8, .75, 0); } P(FLAG_, .47, .97, 2.6, .53, 1.03, 3.2, CF); }
static void mastio(void) { P(BRICK, .15, .15, 0, 1.85, 1.85, 2.3, CS); P(MERLI, .06, .06, 2.3, 1.94, 1.94, 2.45, CS); P(GATE_, .75, 1.85, 0, 1.25, 1.86, .8, WOOD); for (int i = 0; i < 2; i++) { P(WIN, .42 + i * .86, 1.85, 1.4, .72 + i * .86, 1.86, 1.88, 0); P(WIN, 1.85, .42 + i * .86, 1.4, 1.86, .72 + i * .86, 1.88, 0); P(HOLE, 1.85, .5 + i * .86, .6, 1.86, .62 + i * .86, .95, 0); } P(FLAG_, .97, .97, 2.45, 1.03, 1.03, 3.2, CF); }
static void torrione(void) { P(TUBE, .15, .15, 0, 1.35, 1.35, 2.4, CS); P(TUBE, .06, .06, 2.4, 1.44, 1.44, 2.56, CS); P(CONE, 0, 0, 2.56, 1.5, 1.5, 3.9, CT); P(GATE_, .55, 1.35, 0, .95, 1.36, .7, WOOD); P(HOLE, .69, 1.35, 1.1, .81, 1.36, 1.5, 0); P(HOLE, 1.35, .69, 1.6, 1.36, .81, 2, 0); P(HOLE, .69, 1.35, 1.8, .81, 1.36, 2.2, 0); }
static void cappella(void) { P(BRICK, .5, .15, 0, 1.95, 1.35, 1.05, CS); P(RIDGEX, .45, .05, 1.05, 2, 1.45, 1.7, CT); P(BRICK, .05, .42, 0, .6, 1.08, 1.75, CS); P(POINT, 0, .37, 1.75, .65, 1.13, 2.6, CT); O(.325, .75, 2.64, .06, SUN); for (int i = 0; i < 3; i++) P(WIN, .7 + i * .42, 1.35, .35, .92 + i * .42, 1.36, .82, 0); P(GATE_, .19, 1.08, 0, .46, 1.09, .6, WOOD); P(HOLE, .25, 1.08, 1.2, .4, 1.09, 1.55, 0); P(WIN, 1.95, .55, .3, 1.96, .95, .9, 0); }
static void casaborgo(void) { B(.15, .15, 0, 1.35, 1.35, .95, 0xfff1d6); for (int i = 0; i < 3; i++) { B(.15 + i * .56, 1.35, 0, .23 + i * .56, 1.37, .95, DWOOD); B(1.35, .15 + i * .56, 0, 1.37, .23 + i * .56, .95, DWOOD); } B(.15, 1.35, .47, 1.35, 1.37, .54, DWOOD); B(1.35, .15, .47, 1.37, 1.35, .54, DWOOD); P(GATE_, .33, 1.37, 0, .63, 1.38, .66, WOOD); P(WIN, .92, 1.37, .56, 1.16, 1.38, .88, 0); P(WIN, 1.37, .35, .56, 1.38, .6, .88, 0); P(RIDGEX, .02, .02, .95, 1.48, 1.48, 1.75, 0xe0ac4c); B(.3, .5, 1.3, .5, .7, 1.9, STONE); }
static void stalla(void) { B(.1, .15, 0, 1.9, 1.35, .9, 0xb8763a); B(.12, 1.35, .42, .7, 1.36, .48, DWOOD); P(HOLE, .8, 1.35, 0, 1.5, 1.36, .78, 0); B(.86, 1.36, 0, 1.44, 1.37, .3, 0xffd45c); B(1.9, .4, .3, 1.91, 1.1, .36, DWOOD); P(RIDGEX, 0, 0, .9, 2, 1.5, 1.6, 0x8a5a2b); O(.35, 1.4, .1, .1, 0xffd45c); }
static void mulino(void) { P(TUBE, .3, .2, 0, 1.2, 1.1, 1.6, 0xfff1d6); P(CONE, .2, .1, 1.6, 1.3, 1.2, 2.3, CT); P(GATE_, .6, 1.1, 0, .9, 1.11, .6, WOOD); B(.72, 1.25, .75, .78, 1.28, 2.35, DWOOD); B(0, 1.25, 1.52, 1.5, 1.28, 1.58, DWOOD); B(.78, 1.26, 1.78, .98, 1.28, 2.33, SNOW); B(.52, 1.26, .78, .72, 1.28, 1.33, SNOW); B(.92, 1.26, 1.32, 1.47, 1.28, 1.52, SNOW); B(.03, 1.26, 1.58, .58, 1.28, 1.78, SNOW); B(.69, 1.1, 1.49, .81, 1.32, 1.61, IRON); }
static void vedetta(void) { for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) B(.12 + i * .66, .12 + j * .66, 0, .22 + i * .66, .22 + j * .66, 2.1, DWOOD); B(.05, .05, 1.3, .95, .95, 1.38, WOOD); B(.05, .05, 1.38, .95, .1, 1.62, WOOD); B(.05, .1, 1.38, .1, .95, 1.62, WOOD); B(.9, .1, 1.38, .95, .95, 1.62, WOOD); B(.1, .9, 1.38, .9, .95, 1.62, WOOD); P(POINT, 0, 0, 2.1, 1, 1, 2.6, CT); for (int i = 0; i < 5; i++) B(.32, .96, .12 + i * .25, .68, 1, .18 + i * .25, WOOD); P(FLAG_, .48, .48, 2.55, .52, .52, 3.1, CF); }
static void pozzo(void) { P(TUBE, .2, .2, 0, .8, .8, .34, STONE); P(TUBE, .28, .28, .34, .72, .72, .345, 0x2f6d9e); B(.16, .47, 0, .22, .53, .95, DWOOD); B(.78, .47, 0, .84, .53, .95, DWOOD); B(.22, .48, .78, .78, .52, .82, WOOD); B(.44, .44, .5, .56, .56, .62, WOOD); P(RIDGEX, .06, .16, .95, .94, .84, 1.25, 0xc4623e); }
static void mercato(void) { B(.1, .3, 0, 1.4, .85, .42, WOOD); B(.06, .26, .42, 1.44, .9, .48, 0xdba35a); static const Uint32 C[4] = {0xe23c36, 0xff8a2b, 0x9be05a, 0xffd45c}; for (int i = 0; i < 4; i++) O(.24 + i * .34, .6, .55, .09, C[i]); B(.08, .1, 0, .14, .16, 1.25, DWOOD); B(1.36, .1, 0, 1.42, .16, 1.25, DWOOD); B(.08, .84, .48, .14, .9, 1.1, DWOOD); B(1.36, .84, .48, 1.42, .9, 1.1, DWOOD); for (int i = 0; i < 5; i++) B(.02 + i * .292, .02, 1.2, .312 + i * .292, .98, 1.26, i & 1 ? SNOW : CF); }
static void statua(void) { B(.1, .1, 0, .9, .9, .14, STONE); B(.22, .22, .14, .78, .78, .5, 0xd8d3e2); B(.4, .42, .5, .6, .58, .8, STONE); B(.36, .4, .8, .64, .6, 1.14, STONE); O(.5, .5, 1.26, .13, STONE); B(.64, .46, .55, .69, .54, 1.5, 0xd8d3e2); B(.4, .78, .24, .6, .79, .4, SUN); }
static void trono(void) { B(.02, .02, 0, .48, .48, .1, STONE); B(.08, .06, .1, .42, .14, .95, SUN); B(.08, .14, .1, .42, .42, .36, SUN); B(.12, .14, .36, .38, .4, .42, 0xe23c36); B(.13, .14, .45, .37, .15, .85, 0xe23c36); O(.11, .1, .98, .045, 0xe23c36); O(.39, .1, .98, .045, 0xe23c36); }
static void falo(void) { B(.05, .2, 0, .45, .28, .1, DWOOD); B(.2, .05, .02, .28, .45, .12, 0x6b4320); P(CONE, .1, .1, .1, .4, .4, .62, 0xff7a2b); P(CONE, .16, .2, .1, .38, .42, .42, SUN); }
static void barili(void) { P(TUBE, .06, .06, 0, .46, .46, .5, WOOD); P(TUBE, .05, .05, .16, .47, .47, .2, DWOOD); P(TUBE, .54, .06, 0, .94, .46, .5, WOOD); P(TUBE, .53, .05, .16, .95, .47, .2, DWOOD); P(TUBE, .3, .06, .5, .7, .46, .95, 0xdba35a); }
static void carro(void) { B(.1, .2, .28, 1.2, .8, .36, WOOD); B(.1, .2, .36, 1.2, .25, .58, 0xdba35a); B(.1, .25, .36, .15, .8, .58, 0xdba35a); O(.45, .5, .55, .2, 0xffd45c); O(.8, .5, .52, .18, 0xf0bc48); B(.1, .75, .36, 1.2, .8, .52, 0xdba35a); B(1.2, .4, .3, 1.95, .45, .35, DWOOD); B(1.2, .58, .3, 1.95, .63, .35, DWOOD); O(.42, .88, .22, .2, DWOOD); O(.42, .9, .22, .13, WOOD); O(.95, .88, .22, .2, DWOOD); O(.95, .9, .22, .13, WOOD); }
static void torcia(void) { P(TUBE, .17, .17, 0, .33, .33, .85, IRON); P(TUBE, .1, .1, .85, .4, .4, .95, IRON); P(CONE, .12, .12, .95, .38, .38, 1.4, 0xff7a2b); }
static void fucina(void) { P(BRICK, .1, .1, 0, 1.4, .7, .5, 0x8f95ad); P(BRICK, .1, .1, .5, .7, .6, 1.5, 0x8f95ad); P(HOLE, .22, .7, .1, .58, .71, .44, 0); B(.8, .2, .5, 1.3, .6, .54, 0xff7a2b); P(TUBE, .85, .85, 0, 1.2, 1.2, .28, DWOOD); B(.8, .92, .28, 1.3, 1.12, .42, IRON); B(.2, 1, 0, .4, 1.2, .3, WOOD); }
static void cavaliere(void) { person(.25, .22, CF, IRON); O(.25, .22, .67, .125, 0xc3cbe2); B(.18, .32, .62, .32, .35, .68, NIGHT); B(.23, .2, .78, .27, .24, .92, CT); B(.4, .24, 0, .43, .27, 1.05, WOOD); P(CONE, .375, .215, 1.02, .455, .295, 1.2, 0xc3cbe2); B(.06, .3, .22, .24, .33, .5, 0xc3cbe2); }
static void arciere(void) { person(.25, .22, 0x34b257, 0x8a5a2b); P(CONE, .13, .1, .7, .37, .34, .92, 0x25834a); B(.42, .28, .2, .45, .31, .8, DWOOD); B(.38, .3, .2, .42, .32, .25, DWOOD); B(.38, .3, .75, .42, .32, .8, DWOOD); }
static void re(void) { person(.25, .22, 0xe23c36, 0x4b2e63); B(.11, .08, .05, .39, .14, .58, 0x8b5cf0); O(.25, .25, .6, .07, SNOW); P(MERLI, .15, .12, .76, .35, .32, .82, SUN); B(.41, .26, 0, .44, .29, .8, SUN); O(.425, .275, .84, .045, 0xe23c36); }
static void regina(void) { P(CONE, .05, .03, 0, .45, .43, .75, 0xf078b4); O(.25, .22, .67, .11, SKIN); B(.15, .08, .42, .35, .15, .78, 0x8a5a2b); P(CONE, .16, .12, .78, .34, .3, .98, SUN); }
static void mago(void) { P(CONE, .05, .03, 0, .45, .43, .85, 0x2f6df4); O(.25, .22, .67, .11, SKIN); O(.25, .3, .56, .08, SNOW); P(CONE, .08, .05, .72, .42, .39, 1.25, 0x2f6df4); B(.43, .3, 0, .46, .33, .95, DWOOD); O(.445, .315, .99, .05, SUN); }
static void giullare(void) { person(.25, .22, 0xffc52b, 0xe23c36); B(.25, .3, .26, .37, .305, .56, 0x34b257); P(CONE, .08, .12, .72, .26, .3, .98, 0xe23c36); P(CONE, .24, .12, .72, .42, .3, .98, 0x34b257); O(.12, .4, .72, .045, 0x2f9df4); O(.38, .4, .8, .045, 0xe23c36); }
static void horse(Uint32 c) { for (int i = 0; i < 4; i++) B(.2 + i / 2 * .42, .14 + i % 2 * .14, 0, .28 + i / 2 * .42, .22 + i % 2 * .14, .32, c == 0xf4f1fa ? 0xd8d0e6 : 0x9c6334); B(.16, .13, .3, .74, .37, .56, c); B(.66, .17, .5, .82, .33, .84, c); B(.76, .18, .7, .98, .32, .86, c); B(.6, .22, .56, .68, .28, .92, 0x4b2e1a); B(.08, .22, .2, .16, .28, .54, 0x4b2e1a); }
static void cavallo(void) { horse(0xb8763a); }
static void acavallo(void) { horse(0xf4f1fa); B(.3, .11, .34, .56, .39, .58, CF); B(.34, .15, .58, .52, .35, .92, CF); O(.43, .25, 1.03, .12, 0xc3cbe2); B(.41, .23, 1.13, .45, .27, 1.28, CT); B(.1, .4, .68, 1.2, .44, .72, SNOW); }
static void fantasma(void) { P(CONE, .03, .03, .06, .47, .47, .75, SNOW); O(.25, .25, .6, .15, SNOW); B(.02, .3, .32, .12, .38, .4, SNOW); B(.38, .3, .32, .48, .38, .4, SNOW); O(.2, .39, .64, .032, NIGHT); O(.31, .39, .64, .032, NIGHT); }
static void drago(void) { O(.25, .75, .12, .1, 0x34a05c); O(.42, .75, .18, .15, 0x34a05c); O(.62, .75, .28, .21, 0x34a05c); O(.95, .75, .42, .33, 0x3cb868); O(1.02, .86, .32, .22, 0xffe07a); O(1.3, .75, .72, .2, 0x3cb868); O(1.42, .75, 1, .17, 0x3cb868); O(1.62, .75, 1.08, .19, 0x3cb868); O(1.82, .78, 1.03, .12, 0x4cd07c); O(1.66, .92, 1.16, .045, NIGHT); P(CONE, 1.42, .62, 1.2, 1.54, .74, 1.42, SUN); P(CONE, 1.42, .8, 1.2, 1.54, .92, 1.42, SUN);
    B(.7, .02, .62, 1.05, .5, .68, 0xff8a2b); B(.6, .02, .68, .78, .4, 1.05, 0xffb36b); B(.7, 1, .62, 1.05, 1.48, .68, 0xff8a2b); B(.6, 1.1, .68, .78, 1.48, 1.05, 0xffb36b); B(.68, .95, 0, .9, 1.15, .18, 0x2f9a55); B(1.1, .95, 0, 1.32, 1.15, .18, 0x2f9a55); for (int i = 0; i < 3; i++) P(CONE, .56 + i * .25, .69, .5 + i * .16, .68 + i * .25, .81, .78 + i * .14, SUN); P(CONE, 1.9, .7, .94, 1.98, .84, 1.06, 0xff7a2b); }
static void catapulta(void) { for (int i = 0; i < 4; i++) O(.3 + i / 2 * .9, .14 + i % 2 * .72, .15, .14, DWOOD); B(.1, .2, .16, 1.4, .3, .26, WOOD); B(.1, .7, .16, 1.4, .8, .26, WOOD); B(.8, .22, .26, .88, .3, .8, WOOD); B(.8, .7, .26, .88, .78, .8, WOOD); B(.78, .22, .8, .9, .78, .88, DWOOD); for (int i = 0; i < 6; i++) B(1.12 - i * .19, .46, .32 + i * .14, 1.31 - i * .19, .54, .46 + i * .14, 0xdba35a); O(.2, .5, 1.18, .14, IRON); B(1.2, .3, .16, 1.3, .7, .3, DWOOD); }
static void cannone(void) { B(.1, .12, .1, .7, .38, .22, WOOD); O(.25, .08, .14, .12, DWOOD); O(.25, .42, .14, .12, DWOOD); O(.2, .25, .36, .13, IRON); for (int i = 0; i < 4; i++) B(.2 + i * .17, .15, .26 + i * .03, .39 + i * .17, .35, .46 + i * .03, i == 3 ? 0x6a6f8e : IRON); }
static void ariete(void) { for (int i = 0; i < 4; i++) O(.35 + i / 2 * 1.1, .12 + i % 2 * .76, .14, .13, DWOOD); B(.15, .15, .14, 1.7, .85, .22, WOOD); B(.05, .42, .4, 1.85, .58, .56, 0xb8763a); B(1.8, .38, .36, 2, .62, .6, IRON); for (int i = 0; i < 4; i++) B(.2 + i / 2 * 1.35, .15 + i % 2 * .64, .22, .28 + i / 2 * 1.35, .21 + i % 2 * .64, .85, DWOOD); P(RIDGEX, .08, .04, .85, 1.75, .96, 1.25, 0x8a5a2b); }
static void torremobile(void) { for (int i = 0; i < 4; i++) O(.25 + i / 2 * 1, .14 + i % 2 * 1.22, .14, .14, DWOOD); B(.12, .15, .12, 1.38, 1.35, 1.9, 0xb8763a); for (int i = 0; i < 4; i++) { B(.12, 1.35, .3 + i * .42, 1.38, 1.36, .35 + i * .42, DWOOD); B(1.38, .15, .3 + i * .42, 1.39, 1.35, .35 + i * .42, DWOOD); } P(HOLE, .55, 1.36, 1.2, .95, 1.37, 1.7, 0); P(MERLI, .06, .09, 1.9, 1.44, 1.41, 2.02, 0xb8763a); P(FLAG_, .72, .72, 2.02, .78, .78, 2.7, CF); }
static void campo(void) { P(TUBE, .12, .12, 0, .88, .88, .5, SNOW); P(CONE, .02, .02, .5, .98, .98, 1.2, CF); P(HOLE, .38, .88, 0, .62, .89, .42, 0); P(FLAG_, .48, .48, 1.15, .52, .52, 1.6, SUN); }
static void bersaglio(void) { B(.08, .12, 0, .14, .18, .9, WOOD); B(.36, .12, 0, .42, .18, .9, WOOD); O(.25, .2, .62, .23, SNOW); O(.25, .22, .62, .17, 0xe23c36); O(.25, .24, .62, .11, SNOW); O(.25, .26, .62, .055, 0xe23c36); }
static void armi(void) { B(.05, .15, 0, .12, .35, .6, DWOOD); B(.88, .15, 0, .95, .35, .6, DWOOD); B(.05, .22, .5, .95, .28, .56, WOOD); for (int i = 0; i < 3; i++) { float x = .22 + i * .1; B(x, .3, .05, x + .04, .33, i & 1 ? 1.05 : .95, WOOD); P(CONE, x - .02, .285, i & 1 ? 1.03 : .93, x + .06, .345, i & 1 ? 1.2 : 1.1, 0xc3cbe2); } B(.58, .3, .1, .82, .34, .46, CF); B(.68, .34, .1, .72, .345, .46, SUN); B(.58, .34, .28, .82, .345, .32, SUN); }
static void stendardo(void) { B(.2, .2, 0, .3, .3, .08, STONE); P(FLAG_, .23, .23, .08, .27, .27, 1.7, CF); }
static void palizzata(void) { for (int i = 0; i < 5; i++) { B(.02 + i * .2, .14, 0, .18 + i * .2, .3, .8, i & 1 ? WOOD : 0xb8763a); P(POINT, .02 + i * .2, .14, .8, .18 + i * .2, .3, 1, 0xdba35a); } B(0, .3, .4, 1, .34, .48, DWOOD); }
static void palle(void) { for (int i = 0; i < 4; i++) O(.14 + i % 2 * .22, .14 + i / 2 * .22, .11, .11, IRON); O(.25, .25, .29, .11, IRON); }
static void barca(void) { B(.15, .08, .02, 1.3, .42, .2, WOOD); B(1.3, .16, .1, 1.46, .34, .28, WOOD); B(.04, .16, .1, .15, .34, .3, WOOD); B(.25, .14, .2, 1.2, .36, .21, DWOOD); B(.7, .23, .2, .74, .27, 1.3, DWOOD); B(.74, .24, .5, 1.12, .26, 1.2, SNOW); B(.32, .24, .6, .7, .26, 1.1, SNOW); B(.86, .26, .72, 1, .265, .98, CF); }
static void cigno(void) { O(.2, .25, .1, .15, SNOW); O(.1, .25, .17, .08, 0xe9e3f3); B(.3, .21, .1, .36, .29, .46, SNOW); O(.34, .25, .5, .07, SNOW); B(.39, .22, .46, .49, .28, .5, 0xff8a2b); O(.36, .3, .52, .018, NIGHT); }
static void mostro(void) { O(.2, .25, .12, .13, 0x2f9a77); O(.58, .25, .12, .2, 0x2f9a77); O(1.02, .25, .1, .2, 0x2f9a77); B(1.24, .19, 0, 1.38, .31, .62, 0x3cb890); O(1.33, .25, .68, .14, 0x3cb890); O(1.44, .27, .64, .08, 0x57d6ab); O(1.36, .37, .73, .035, NIGHT); P(CONE, .52, .2, .3, .64, .3, .45, SUN); P(CONE, .96, .2, .28, 1.08, .3, .43, SUN); }
static void ninfee(void) { B(.05, .08, 0, .26, .26, .02, GREEN1); B(.24, .26, 0, .45, .44, .02, GREEN2); O(.16, .17, .06, .055, 0xff8fd0); }
static void coccodrillo(void) { B(.35, .14, .02, 1, .36, .16, 0x5f9a3a); B(.05, .2, .02, .35, .3, .1, 0x5f9a3a); B(1, .17, .02, 1.42, .33, .12, 0x6fb043); B(1.05, .33, .06, 1.4, .335, .09, SNOW); O(1.02, .2, .18, .05, SUN); O(1.02, .31, .18, .05, SUN); for (int i = 0; i < 4; i++) B(.4 + i * .15, .22, .16, .48 + i * .15, .28, .22, 0x47782a); }

enum { R_LIV = 1, R_BED, R_KIT, R_BATH, R_STUDY };          /* what a piece says about its room */
enum { FLAT = 1, OUT = 2, ONROOF = 4, SLOPE = 8, WET = 16 };         /* lies on the floor; only outside; stands on the roof; lies on its slope; swims in the moat */
enum { C_LIV, C_BED, C_KIT, C_BATH, C_MORE, C_PLANT, C_PLAY, C_GARDEN, C_ROOF, C_CBUILD, C_COURT, C_PEOPLE, C_WAR, C_WATER, C_CPLANT, NCAT, C_OLD = 99 };     /* C_OLD: not in the menus any more */
static const char *CAT[NCAT] = {"Soggiorno", "Camera", "Cucina", "Bagno", "Altro", "Piante", "Giochi", "Giardino", "Sul tetto", "Edifici", "Cortile", "Gente", "Battaglia", "Acqua", "Piante"};
typedef struct { const char *name; Uint8 w, l, flags, room; void (*make)(void); Uint8 cat, pct; } Kind;
static const Kind KIND[] = {                    /* saved houses keep the number of a piece: new ones only at the end */
    {"Divano", 4, 2, 0, R_LIV, divano, C_LIV}, {"Poltrona", 2, 2, 0, R_LIV, poltrona, C_LIV}, {"Tavolo", 3, 2, 0, 0, tavolo, C_KIT}, {"Sedia", 1, 1, 0, 0, sedia, C_KIT}, {"Tappeto", 4, 3, FLAT, 0, tappeto, C_LIV},
    {"Letto", 2, 4, 0, R_BED, letto, C_BED}, {"Lettone", 3, 4, 0, R_BED, lettone, C_BED}, {"Armadio", 2, 1, 0, 0, armadio, C_BED}, {"Libreria", 2, 1, 0, 0, libreria, C_LIV}, {"Scrivania", 3, 2, 0, R_STUDY, scrivania, C_BED},
    {"Cucina", 2, 1, 0, R_KIT, cucina, C_KIT}, {"Fornelli", 2, 1, 0, R_KIT, fornelli, C_KIT}, {"Frigo", 1, 1, 0, R_KIT, frigo, C_KIT}, {"Televisore", 3, 1, 0, R_LIV, tele, C_LIV}, {"Scala", 2, 6, 0, 0, scala, C_MORE},
    {"Vasca", 2, 4, 0, R_BATH, vasca, C_BATH}, {"Doccia", 2, 2, 0, R_BATH, doccia, C_BATH}, {"Water", 1, 2, 0, R_BATH, water, C_BATH}, {"Lavandino", 1, 1, 0, R_BATH, lavandino, C_BATH}, {"Lampada", 1, 1, 0, 0, lampada, C_LIV},
    {"Albero", 2, 2, OUT, 0, albero, C_OLD}, {"Abete", 2, 2, OUT, 0, abete, C_OLD}, {"Cespuglio", 1, 1, 0, 0, cespuglio, C_PLANT}, {"Fiori", 1, 1, 0, 0, fiori, C_PLANT}, {"Pianta", 1, 1, 0, 0, pianta, C_PLANT},
    {"Piscina", 6, 4, OUT | FLAT, 0, piscina, C_OLD}, {"Vialetto", 2, 2, OUT | FLAT, 0, vialetto, C_GARDEN}, {"Steccato", 2, 1, OUT, 0, steccato, C_GARDEN}, {"Panchina", 3, 1, 0, 0, panchina, C_GARDEN}, {"Macchina", 4, 2, OUT, 0, macchina, C_OLD}, {"Altalena", 4, 2, OUT, 0, altalena, C_OLD},
    {"Tavolino", 2, 1, 0, 0, tavolino, C_LIV}, {"Camino", 3, 1, 0, R_LIV, camino, C_LIV}, {"Pianoforte", 3, 1, 0, 0, piano, C_LIV}, {"Acquario", 2, 1, 0, 0, acquario, C_LIV}, {"Orologio", 1, 1, 0, 0, orologio, C_LIV}, {"Pouf", 1, 1, 0, 0, pouf, C_LIV},
    {"Comodino", 1, 1, 0, R_BED, comodino, C_BED}, {"A castello", 2, 4, 0, R_BED, castello, C_BED}, {"Cassettiera", 2, 1, 0, 0, cassetti, C_BED}, {"Specchio", 1, 1, 0, 0, specchio, C_BED}, {"Orsetto", 1, 1, 0, 0, orsetto, C_BED},
    {"Tavolo grande", 4, 2, 0, 0, tavolone, C_KIT}, {"Sgabello", 1, 1, 0, 0, sgabello, C_KIT}, {"Isola", 4, 2, 0, R_KIT, isola, C_KIT}, {"Credenza", 2, 1, 0, 0, credenza, C_KIT}, {"Lavastoviglie", 1, 1, 0, R_KIT, lavapiatti, C_KIT},
    {"Lavatrice", 1, 1, 0, R_BATH, lavatrice, C_BATH}, {"Bidet", 1, 2, 0, R_BATH, bidet, C_BATH}, {"Mobile bagno", 2, 1, 0, R_BATH, mobagno, C_BATH}, {"Asciugamani", 2, 1, 0, R_BATH, asciugamani, C_BATH},
    {"Chiocciola", 2, 2, 0, 0, chiocciola, C_MORE}, {"Ping pong", 5, 3, 0, 0, pingpong, C_MORE}, {"Tenda", 3, 3, 0, 0, tenda, C_MORE}, {"Baule giochi", 2, 1, 0, 0, baule, C_MORE}, {"Robot", 1, 1, 0, 0, robot, C_MORE}, {"Batteria", 3, 3, 0, 0, batteria, C_MORE}, {"Cavalletto", 2, 1, 0, 0, cavalletto, C_MORE}, {"Telescopio", 1, 1, 0, 0, telescopio, C_MORE},
    {"Palma", 2, 2, OUT, 0, palma, C_OLD}, {"Melo", 2, 2, OUT, 0, melo, C_OLD}, {"Ciliegio", 2, 2, OUT, 0, ciliegio, C_OLD}, {"Siepe", 2, 1, 0, 0, siepe, C_PLANT}, {"Orto", 3, 2, OUT, 0, orto, C_PLANT}, {"Girasoli", 1, 1, 0, 0, girasoli, C_PLANT}, {"Cactus", 1, 1, 0, 0, cactus, C_PLANT}, {"Fioriera", 2, 1, 0, 0, fioriera, C_PLANT},
    {"Scivolo", 5, 2, OUT, 0, scivolo, C_PLAY}, {"Sabbiera", 3, 3, OUT, 0, sabbiera, C_PLAY}, {"Canestro", 2, 2, OUT, 0, canestro, C_OLD}, {"Trampolino", 4, 4, OUT, 0, salterello, C_PLAY}, {"Casetta", 3, 3, OUT, 0, casetta, C_PLAY}, {"Porta calcio", 4, 2, OUT, 0, porta_calcio, C_OLD}, {"Bicicletta", 3, 1, 0, 0, bici, C_PLAY}, {"Cuccia", 2, 2, OUT, 0, cuccia, C_PLAY},
    {"Laghetto", 4, 3, OUT | FLAT, 0, laghetto, C_OLD}, {"Muretto", 2, 1, OUT, 0, muretto, C_GARDEN}, {"Cancello", 4, 1, OUT, 0, cancello, C_GARDEN}, {"Tavolo fuori", 3, 3, 0, 0, tavolo_fuori, C_GARDEN}, {"Sdraio", 1, 3, 0, 0, sdraio, C_GARDEN}, {"Ombrellone", 3, 3, 0, 0, ombrellone, C_GARDEN}, {"Barbecue", 2, 1, 0, 0, barbecue, C_GARDEN}, {"Fontana", 3, 3, OUT, 0, fontana, C_GARDEN}, {"Lampione", 1, 1, OUT, 0, lampione, C_OLD}, {"Gazebo", 5, 5, OUT, 0, gazebo, C_GARDEN},
    {"Comignolo", 1, 1, ONROOF, 0, comignolo, C_ROOF}, {"Pannelli solari", 4, 2, ONROOF | SLOPE, 0, pannelli, C_ROOF}, {"Lucernario", 2, 2, ONROOF | SLOPE, 0, lucernario, C_ROOF}, {"Abbaino", 2, 2, ONROOF, 0, abbaino, C_ROOF}, {"Antenna", 1, 1, ONROOF, 0, antenna, C_ROOF}, {"Parabola", 1, 1, ONROOF, 0, parabola, C_ROOF}, {"Bandiera", 1, 1, ONROOF, 0, bandiera, C_ROOF}, {"Nido", 2, 2, ONROOF, 0, nido, C_ROOF},
    {"Palazzo", 6, 4, 0, 0, palazzo, C_OLD}, {"Mastio", 4, 4, 0, 0, mastio, C_OLD}, {"Torrione", 3, 3, 0, 0, torrione, C_OLD}, {"Cappella", 4, 3, 0, 0, cappella, C_OLD}, {"Casetta", 3, 3, 0, 0, casaborgo, C_CBUILD}, {"Stalla", 4, 3, 0, 0, stalla, C_OLD}, {"Mulino", 3, 3, 0, 0, mulino, C_OLD}, {"Vedetta", 2, 2, 0, 0, vedetta, C_OLD},
    {"Pozzo", 2, 2, 0, 0, pozzo, C_OLD}, {"Mercato", 3, 2, 0, 0, mercato, C_OLD}, {"Statua", 2, 2, 0, 0, statua, C_OLD}, {"Trono", 1, 1, 0, 0, trono, C_OLD}, {"Falò", 1, 1, 0, 0, falo, C_OLD}, {"Barili", 2, 1, 0, 0, barili, C_OLD}, {"Carro", 4, 2, 0, 0, carro, C_OLD}, {"Fontana", 3, 3, 0, 0, fontana, C_COURT}, {"Torcia", 1, 1, 0, 0, torcia, C_OLD}, {"Fucina", 3, 3, 0, 0, fucina, C_OLD},
    {"Cavaliere", 1, 1, 0, 0, cavaliere, C_OLD}, {"Arciere", 1, 1, 0, 0, arciere, C_OLD}, {"Re", 1, 1, 0, 0, re, C_OLD}, {"Regina", 1, 1, 0, 0, regina, C_OLD}, {"Mago", 1, 1, 0, 0, mago, C_OLD}, {"Giullare", 1, 1, 0, 0, giullare, C_OLD}, {"Cavallo", 2, 1, 0, 0, cavallo, C_OLD}, {"A cavallo", 2, 1, 0, 0, acavallo, C_OLD}, {"Fantasma", 1, 1, 0, 0, fantasma, C_OLD}, {"Drago", 4, 3, 0, 0, drago, C_OLD},
    {"Catapulta", 3, 2, 0, 0, catapulta, C_OLD}, {"Cannone", 2, 1, 0, 0, cannone, C_OLD}, {"Ariete", 4, 2, 0, 0, ariete, C_WAR}, {"Torre mobile", 3, 3, 0, 0, torremobile, C_OLD}, {"Tenda", 2, 2, 0, 0, campo, C_OLD}, {"Bersaglio", 1, 1, 0, 0, bersaglio, C_OLD}, {"Armi", 2, 1, 0, 0, armi, C_OLD}, {"Stendardo", 1, 1, 0, 0, stendardo, C_OLD}, {"Palizzata", 2, 1, 0, 0, palizzata, C_WAR}, {"Palle", 1, 1, 0, 0, palle, C_OLD},
    {"Barca", 3, 1, WET, 0, barca, C_WATER}, {"Cigno", 1, 1, WET, 0, cigno, C_OLD}, {"Mostro", 3, 1, WET, 0, mostro, C_WATER}, {"Coccodrillo", 3, 1, WET, 0, coccodrillo, C_OLD}, {"Ninfee", 1, 1, WET, 0, ninfee, C_OLD},
    /* the same things with better sizes, in percent; the old ones stay for the works that have them */
    {"Albero", 4, 4, OUT, 0, albero, C_PLANT, 200}, {"Abete", 4, 4, OUT, 0, abete, C_PLANT, 200}, {"Piscina", 9, 6, OUT | FLAT, 0, piscina, C_GARDEN, 150}, {"Macchina", 6, 3, OUT, 0, macchina, C_GARDEN, 150}, {"Altalena", 6, 3, OUT, 0, altalena, C_PLAY, 150},
    {"Palma", 3, 3, OUT, 0, palma, C_PLANT, 150}, {"Melo", 3, 3, OUT, 0, melo, C_PLANT, 150}, {"Ciliegio", 3, 3, OUT, 0, ciliegio, C_PLANT, 150}, {"Canestro", 3, 3, OUT, 0, canestro, C_PLAY, 150}, {"Porta calcio", 6, 3, OUT, 0, porta_calcio, C_PLAY, 150},
    {"Laghetto", 8, 6, OUT | FLAT, 0, laghetto, C_GARDEN, 200}, {"Lampione", 2, 2, OUT, 0, lampione, C_GARDEN, 130}, {"Palazzo", 9, 6, 0, 0, palazzo, C_CBUILD, 145}, {"Mastio", 6, 6, 0, 0, mastio, C_CBUILD, 145}, {"Torrione", 4, 4, 0, 0, torrione, C_CBUILD, 130},
    {"Cappella", 6, 4, 0, 0, cappella, C_CBUILD, 130}, {"Stalla", 5, 4, 0, 0, stalla, C_CBUILD, 120}, {"Mulino", 4, 4, 0, 0, mulino, C_CBUILD, 130}, {"Vedetta", 3, 3, 0, 0, vedetta, C_CBUILD, 110}, {"Pozzo", 2, 2, 0, 0, pozzo, C_COURT, 70},
    {"Mercato", 3, 2, 0, 0, mercato, C_COURT, 80}, {"Statua", 2, 2, 0, 0, statua, C_COURT, 80}, {"Trono", 1, 1, 0, 0, trono, C_COURT, 70}, {"Falò", 1, 1, 0, 0, falo, C_COURT, 80}, {"Barili", 2, 1, 0, 0, barili, C_COURT, 60},
    {"Carro", 3, 2, 0, 0, carro, C_COURT, 70}, {"Torcia", 1, 1, 0, 0, torcia, C_COURT, 70}, {"Fucina", 3, 3, 0, 0, fucina, C_COURT, 80}, {"Cavaliere", 1, 1, 0, 0, cavaliere, C_PEOPLE, 70}, {"Arciere", 1, 1, 0, 0, arciere, C_PEOPLE, 70},
    {"Re", 1, 1, 0, 0, re, C_PEOPLE, 70}, {"Regina", 1, 1, 0, 0, regina, C_PEOPLE, 70}, {"Mago", 1, 1, 0, 0, mago, C_PEOPLE, 70}, {"Giullare", 1, 1, 0, 0, giullare, C_PEOPLE, 70}, {"Cavallo", 2, 1, 0, 0, cavallo, C_PEOPLE, 80},
    {"A cavallo", 2, 1, 0, 0, acavallo, C_PEOPLE, 80}, {"Fantasma", 1, 1, 0, 0, fantasma, C_PEOPLE, 70}, {"Drago", 6, 4, 0, 0, drago, C_PEOPLE, 130}, {"Catapulta", 3, 2, 0, 0, catapulta, C_WAR, 95}, {"Cannone", 2, 1, 0, 0, cannone, C_WAR, 80},
    {"Torre mobile", 4, 4, 0, 0, torremobile, C_WAR, 130}, {"Tenda", 2, 2, 0, 0, campo, C_WAR, 95}, {"Bersaglio", 1, 1, 0, 0, bersaglio, C_WAR, 70}, {"Armi", 2, 1, 0, 0, armi, C_WAR, 70}, {"Stendardo", 1, 1, 0, 0, stendardo, C_WAR, 85},
    {"Palle", 1, 1, 0, 0, palle, C_WAR, 60}, {"Cigno", 1, 1, WET, 0, cigno, C_WATER, 60}, {"Coccodrillo", 3, 1, WET, 0, coccodrillo, C_WATER, 80}, {"Ninfee", 1, 1, WET, 0, ninfee, C_WATER, 80}};
#define NKIND ((int)SDL_arraysize(KIND))
#define ISSTAIRS(t) (KIND[t].make == scala || KIND[t].make == chiocciola)
static Box boxes[NKIND][4][MAXBOX];
static Uint8 nbox[NKIND];
static float tall[NKIND];

/* ---------------------------------------------------------------- state */
static House ho, past[UNDO];
static int upos, ulow, uhigh;
static View vw;
static int model, lv, turn, tool = STANZA, kind, gkind = 20, inhand, rot, tab[2] = {0, 5}, rsel = 1, flo = 1, col = 1, picking, opening, started, page;       /* opening: 1 all works, 2 the first page; started: something was chosen there */
static int hover = -1, down, mx, my, dirty = 1, saved = 1, drafted;
static float dx0, dy0;
static Piece held;
static int holding;                             /* moving a piece that is already in the house */
static int sel = -1, grab, gx, gy;              /* "Sposta": the chosen piece, and where the button went down on it */
static Uint32 changed_at;
static int ctower, cgate, cpart;               /* the chosen tower, gate, and what the colours are for */
static int castle(void) { return !memcmp(ho.tag, CTAG, 8); }
static int moving(void) { return tool == SPOSTA || ((tool == MOBILI || tool == GIARDINO) && !inhand); }     /* a click chooses a piece of the house */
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
static int pro, dim, oside = 1;                /* "Foto": seen by somebody who stands on the ground; sunset 1 or night 2; -1 while a wall is painted on its left side */
static float ex, ey, ez;                        /* the eyes; they look towards smaller y */
#define FACING(m) (pro ? (ex - x) * cosf(m) + (ey - y) * sinf(m) > 0 : cosf(m) + sinf(m) > 0)        /* can this side of a round thing at x, y be seen? */
#define LIT 0x40000000                          /* a window with the light on: the night does not make it dark */
static Uint32 dimmed(Uint32 c)
{
    if (c & LIT) return dim == 2 ? 0xffe08a : c & 0xffffff;
    static const Uint16 K[3][3] = {{256, 256, 256}, {262, 218, 200}, {138, 142, 200}};
    Uint32 r = ((c >> 16 & 255) * K[dim][0] >> 8), g = (c >> 8 & 255) * K[dim][1] >> 8, b = (c & 255) * K[dim][2] >> 8;
    return SDL_min(r, 255u) << 16 | g << 8 | b;
}

static Uint32 sh(Uint32 c, float k)
{
    int o = 0;
    for (int s = 16; s >= 0; s -= 8) { int v = (c >> s) & 255; v = k <= 1 ? (int)(v * k) : (int)(v + (255 - v) * (k - 1)); o = o << 8 | v; }
    return (Uint32)o | (c & 0x40000000);
}
typedef struct { float x, y, d; } P2;           /* d: how far, only for the photos */
static P2 at3(float x, float y, float z)
{
    if (!iso) return (P2){2 * (OX + x * T), 2 * (OY + y * T)};
    if (pro) return (P2){x - ex, z - ez, ey - y};
    return (P2){2 * (OX + (x - y) * T / 2), 2 * (OY + (x + y) * T / 4 - z * T * .62f)};
}
static void poly3(const P2 *p, int n, Uint32 c);
static void ball3(float x, float y, float z, float r, Uint32 c, Uint32 d);
static void poly(const P2 *p, int n, Uint32 c)  /* convex */
{
    if (pro) { poly3(p, n, c); return; }
    float lo = 1e9, hi = -1e9;
    if (ids) c = cur; else if (c & LIT) c = dimmed(c);
    for (int i = 0; i < n; i++) { lo = SDL_min(lo, p[i].y); hi = SDL_max(hi, p[i].y); }
    int y0 = SDL_max(0, (int)ceilf(lo - .5f)), y1 = SDL_min(BH - 1, (int)ceilf(hi - .5f) - 1);
    for (int y = y0; y <= y1; y++) {
        float q = y + .5f, a = 1e9, b = -1e9;
        for (int i = 0; i < n; i++) {
            P2 s = p[i], e = p[i + 1 < n ? i + 1 : 0];
            if ((s.y <= q) == (e.y <= q)) continue;
            if (s.y > e.y) { P2 w = s; s = e; e = w; }      /* the same way for both neighbours: no gaps */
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
/* ---------------------------------------------------------------- shapes for the castles */
static Uint32 STO, TET, FLG;                    /* the colours of this castle */
static void box3(Box *b, float x, float y, float z);
static void face(int side, float a, float b, float z0, float z1, float at, Uint32 c, float off);
static void dome(float x, float y, float z, float r, Uint32 c);
static Uint32 tint(Uint32 c) { return c >> 24 == 1 ? STO : c >> 24 == 2 ? TET : c >> 24 == 3 ? FLG : c; }
#define VOID_ 0x3a2a55
static unsigned hash3(int a, int b, int c) { unsigned h = a * 73856093u ^ b * 19349663u ^ c * 83492791u; h ^= h >> 13; h *= 0x5bd1e995; return h ^ h >> 15; }
static void bricks(int s, float a, float b, float z0, float z1, float at, Uint32 c)     /* a face with a few stones that can be seen */
{
    int k = 0;
    face(s, a, b, z0, z1, at, c, 0);
    if (ids) return;
    for (float z = z0 + .08f; z + .12f < z1; z += .2f, k++) for (int i = 0; a + i * .34f + .38f < b; i++) {
        unsigned h = hash3(i, k, (int)(a * 7 + at * 13) + s);
        if (h % 100 > 26) continue;
        float x = a + .04f + i * .34f + (k & 1) * .1f;
        face(s, x, x + .2f, z, z + .11f, at, sh(c, h % 3 ? .88f : 1.35f), 0);
    }
}
static void block(float x0, float y0, float x1, float y1, float z0, float z1, Uint32 c) { top(x0, y0, x1, y1, z1, sh(c, 1.25f)); bricks(0, x0, x1, z0, z1, y1, c); if (pro && ex < x0) bricks(1, y0, y1, z0, z1, x0, sh(c, 1.06f)); bricks(1, y0, y1, z0, z1, x1, c); }
static void cube(float x0, float y0, float z0, float x1, float y1, float z1, Uint32 c, int kind_) { box3(&(Box){x0, y0, z0, x1, y1, z1, c, kind_}, 0, 0, 0); }
static void teeth(int v, float a, float b, float t0, float t1, float z, Uint32 c)       /* one row of battlements */
{
    int n = SDL_max(1, (int)lroundf((b - a) / .36f));
    float w = (b - a) / n;
    for (int i = 0; i < n; i++) { float p = a + i * w + w * .2f, q = p + w * .6f; if (v) cube(t0, p, z, t1, q, z + .2f, c, 0); else cube(p, t0, z, q, t1, z + .2f, c, 0); }
}
static void merli(float x0, float y0, float x1, float y1, float z, Uint32 c)
{
    float t = SDL_min(.13f, (x1 - x0) / 4);
    teeth(0, x0, x1, y0, y0 + t, z, c); teeth(1, y0, y1, x0, x0 + t, z, c); teeth(1, y0, y1, x1 - t, x1, z, c); teeth(0, x0, x1, y1 - t, y1, z, c);
}
static void arch(int s, float a, float at, float z, float w, float h, Uint32 c)     /* round at the top; a is the middle, w half its width */
{
    P2 p[12];
    int n = 0;
    for (int i = -2; i <= 8; i++) {
        float q = i * (float)M_PI / 8, u = a + (i == -2 ? -w : i == -1 ? w : w * cosf(q)), t = z + (i < 0 ? 0 : h - w + w * sinf(q));
        p[n++] = s ? at3(at, u, t) : at3(u, at, t);
    }
    poly(p, n, s ? sh(c, .85f) : c);
}
static void flag(float x, float y, float z, float h, Uint32 c)
{
    cube(x - .02f, y - .02f, z, x + .02f, y + .02f, z + h, 0xf4f1fa, 0);
    P2 p[3] = {at3(x, y, z + h), at3(x + .28f, y - .28f, z + h - .13f), at3(x, y, z + h - .28f)};
    poly(p, 3, c);
}
#define NS 18
static float round_light(float a) { return .89f + .11f * (sinf(a) - cosf(a)); }
static void tube(float x, float y, float r, float r2, float z0, float z1, Uint32 c)      /* round, r at the bottom and r2 at the top */
{
    static float C[NS + 1], S[NS + 1];
    if (C[0] < 1) for (int i = 0; i <= NS; i++) { C[i] = cosf(i * 2 * (float)M_PI / NS); S[i] = sinf(i * 2 * (float)M_PI / NS); }
    for (int pass = 0; pass < 2; pass++) for (int i = 0; i < NS; i++) {
        float m = (i + .5f) * 2 * (float)M_PI / NS;
        if (FACING(m) != pass || (!pass && r2 > .01f && r2 >= r)) continue;
        quad(x + r * C[i], y + r * S[i], z0, x + r * C[i + 1], y + r * S[i + 1], z0, x + r2 * C[i + 1], y + r2 * S[i + 1], z1, x + r2 * C[i], y + r2 * S[i], z1, sh(c, round_light(m) + (r2 < .01f && !pass ? .1f : 0)));
        if (ids || !pass || r != r2 || c != STO) continue;
        for (int k = 0; z0 + .12f + k * .2f < z1 - .1f; k++) {
            unsigned h = hash3(i, k, (int)(x * 9 + y * 5));
            if (h % 100 > 19) continue;
            float z = z0 + .08f + k * .2f, a = m - .12f, b = m + .12f, q = r * .985f;
            quad(x + q * cosf(a), y + q * sinf(a), z, x + q * cosf(b), y + q * sinf(b), z, x + q * cosf(b), y + q * sinf(b), z + .11f, x + q * cosf(a), y + q * sinf(a), z + .11f, sh(c, round_light(m) * (h % 3 ? .88f : 1.12f)));
        }
    }
    if (r2 < .01f) return;
    P2 p[NS];
    for (int i = 0; i < NS; i++) p[i] = at3(x + r2 * C[i], y + r2 * S[i], z1);
    poly(p, NS, sh(c, 1.25f));
}
static void shape3(const Box *b, float x, float y, float z)     /* the special kinds of Box */
{
    float x0 = x + b->x0, y0 = y + b->y0, x1 = x + b->x1, y1 = y + b->y1, z0 = z + b->z0, z1 = z + b->z1, xm = (x0 + x1) / 2, ym = (y0 + y1) / 2, r = (x1 - x0) / 2;
    int s = x1 - x0 < y1 - y0;
    float a = s ? ym : xm, at = s ? x1 : y1, w = (s ? y1 - y0 : x1 - x0) / 2;
    switch (b->ball) {
    case TUBE: tube(xm, ym, r, r, z0, z1, b->c); break;
    case CONE: tube(xm, ym, r, 0, z0, z1, b->c); break;
    case BRICK: block(x0, y0, x1, y1, z0, z1, b->c); break;
    case MERLI: block(x0, y0, x1, y1, z0, z1, b->c); merli(x0, y0, x1, y1, z1, b->c); break;
    case WIN: arch(s, a, at, z0, w, z1 - z0, SNOW); arch(s, a, at, z0 + .04f, w - .04f, z1 - z0 - .08f, 0x4fa8dc | LIT); break;
    case GATE_: arch(s, a, at, z0, w, z1 - z0, SUN); arch(s, a, at, z0, w - .05f, z1 - z0 - .05f, b->c); break;
    case HOLE: arch(s, a, at, z0, w, z1 - z0, VOID_); break;
    default: flag(xm, ym, z0, z1 - z0, b->c);
    }
}
/* the towers on the walls */
enum { T_CONE, T_ROUND, T_POINT, T_SQUARE, T_DOME, T_HIGH, NTOP };
static const char *TOP[NTOP] = {"A cono", "Merli", "Quadrata", "Fortino", "Cupola", "Alta"};
#define TR .52f                                 /* half the width of a tower */
static void tower(float x, float y, int kind_)
{
    int square = kind_ == T_POINT || kind_ == T_SQUARE;
    float r = TR, h = kind_ == T_HIGH ? 3.9f : 2.6f;
    if (square) {
        block(x - r, y - r, x + r, y + r, 0, h, STO);
        if (!ids) for (int s = 0; s < 2; s++) { arch(s, s ? y : x, (s ? x : y) + r, h * .5f - .04f, .1f, .46f, sh(STO, 1.5f)); arch(s, s ? y : x, (s ? x : y) + r, h * .5f, .055f, .37f, VOID_); }
        float q = r + .07f;
        block(x - q, y - q, x + q, y + q, h, h + .14f, STO);
        if (kind_ == T_POINT) { cube(x - q - .07f, y - q - .07f, h + .14f, x + q + .07f, y + q + .07f, h + 1.5f, TET, POINT); flag(x, y, h + 1.45f, .55f, FLG); }
        else { merli(x - q, y - q, x + q, y + q, h + .14f, STO); flag(x, y, h + .14f, .75f, FLG); }
        return;
    }
    tube(x, y, r, r, 0, h, STO);
    if (!ids) for (int i = 0; i < 2; i++) for (int k = 0; k < 2; k++) {        /* two narrow windows */
        float a = i ? .35f : 1.25f, z = h * (i ? .42f : .6f), q = k ? .07f : .15f, u = z - !k * .04f, t = z + .34f + !k * .05f;
        quad(x + r * cosf(a - q), y + r * sinf(a - q), u, x + r * cosf(a + q), y + r * sinf(a + q), u, x + r * cosf(a + q), y + r * sinf(a + q), t, x + r * cosf(a - q), y + r * sinf(a - q), t, k ? VOID_ : sh(STO, 1.5f));
    }
    float R = r + .08f;
    tube(x, y, r, R, h - .16f, h, sh(STO, .9f)); tube(x, y, R, R, h, h + .12f, STO);
    if (kind_ == T_CONE || kind_ == T_HIGH) { tube(x, y, R + .09f, 0, h + .12f, h + 1.7f, TET); flag(x, y, h + 1.63f, .5f, FLG); return; }
    if (kind_ == T_DOME) { dome(x, y, h + .08f, r * .95f, TET); return; }
    for (int pass = 0; pass < 2; pass++) for (int i = 0; i < 9; i++) {
        float a = (i + .2f) * 2 * (float)M_PI / 9, b = a + .42f, m = (a + b) / 2, q = R - .12f, z = h + .12f, u = z + .2f;
        if (FACING(m) != pass) continue;
        #define ON(rr_, an) x + (rr_) * cosf(an), y + (rr_) * sinf(an)
        if (!pass) quad(ON(q, a), z, ON(q, b), z, ON(q, b), u, ON(q, a), u, sh(STO, .84f)); else quad(ON(R, a), z, ON(R, b), z, ON(R, b), u, ON(R, a), u, sh(STO, round_light(m)));
        quad(ON(R, a), z, ON(q, a), z, ON(q, a), u, ON(R, a), u, sh(STO, .8f)); quad(ON(q, a), u, ON(q, b), u, ON(R, b), u, ON(R, a), u, sh(STO, 1.3f));
    }
    flag(x, y, h + .12f, .75f, FLG);
}
enum { G_IRON, G_WOOD, G_OPEN, NGATE };
static const char *GATES[NGATE] = {"Grata", "Portone", "Arco"};
static void gate(float x, float y, int v, int kind_)            /* v: in a wall along y */
{
    float a = .55f, d = .4f, h = 2.05f, x0 = x - (v ? d : a), x1 = x + (v ? d : a), y0 = y - (v ? a : d), y1 = y + (v ? a : d), m = v ? y : x, at = v ? x1 : y1;
    block(x0, y0, x1, y1, 0, h, STO); merli(x0, y0, x1, y1, h, STO);
    if (ids) return;
    arch(v, m, at, 0, .39f, 1.36f, sh(STO, 1.5f)); arch(v, m, at, 0, .32f, 1.28f, kind_ == G_WOOD ? DWOOD : kind_ == G_OPEN ? 0xf0dcb0 : VOID_);
    if (kind_ == G_IRON) { for (int i = -2; i <= 2; i++) face(v, m + i * .11f - .018f, m + i * .11f + .018f, .55f, i ? i & 1 ? 1.2f : 1.08f : 1.26f, at, WOOD, 0); face(v, m - .28f, m + .28f, .66f, .7f, at, WOOD, 0); face(v, m - .28f, m + .28f, .9f, .94f, at, WOOD, 0); }
    if (kind_ == G_WOOD) { for (int i = -1; i <= 1; i++) face(v, m + i * .14f - .012f, m + i * .14f + .012f, 0, 1.05f, at, i ? 0x6b4320 : NIGHT, 0); face(v, m - .29f, m + .29f, .28f, .35f, at, IRON, 0); face(v, m - .29f, m + .29f, .8f, .87f, at, IRON, 0); }
    if (kind_ == G_OPEN) { face(v, m - .29f, m - .2f, 0, .9f, at, 0x9a8f86, 0); }
    for (int i = -1; i <= 1; i += 2) face(v, m + i * .47f - .06f, m + i * .47f + .06f, h - .75f, h - .16f, at, FLG, 0);
}
static void planks(float x0, float y0, float x1, float y1, int v)       /* the bridge: v along x */
{
    for (int i = 0; i < 6; i++) {
        float a = i / 6.f, b = a + .9f / 6;
        Uint32 c = i & 1 ? WOOD : 0xb67a32;
        #define MIXT(p, q, t) ((p) + ((q) - (p)) * (t))
        if (v) cube(MIXT(x0, x1, a), y0, .02f, MIXT(x0, x1, b), y1, iso ? .07f : 0, c, 0); else cube(x0, MIXT(y0, y1, a), .02f, x1, MIXT(y0, y1, b), iso ? .07f : 0, c, 0);
    }
}
static void box3(Box *b, float x, float y, float z)
{
    Box q;
    if (b->c >> 24) { q = *b; q.c = tint(b->c); b = &q; }
    if (b->ball >= TUBE) { shape3(b, x, y, z); return; }
    if (b->ball == 1 && pro) { ball3(x + (b->x0 + b->x1) / 2, y + (b->y0 + b->y1) / 2, z + (b->z0 + b->z1) / 2, (b->x1 - b->x0) / 2, b->c, sh(b->c, .8f)); return; }
    if (b->ball == 1) {
        P2 p = at3(x + (b->x0 + b->x1) / 2, y + (b->y0 + b->y1) / 2, z + (b->z0 + b->z1) / 2);
        round_(p.x, p.y, (b->x1 - b->x0) * T, b->c, sh(b->c, .8f));
        return;
    }
    if (b->ball) {
        float x0 = x + b->x0, y0 = y + b->y0, x1 = x + b->x1, y1 = y + b->y1, xm = (x0 + x1) / 2, ym = (y0 + y1) / 2, lo = z + b->z0, hi = z + b->z1;
        float ax = b->ball == RIDGEX ? x0 : xm, bx2 = b->ball == RIDGEX ? x1 : xm, ay = b->ball == RIDGEY ? y0 : ym, by = b->ball == RIDGEY ? y1 : ym;
        quad(x0, y0, lo, x1, y0, lo, bx2, ay, hi, ax, ay, hi, sh(b->c, iso ? 1.22f : 1.15f)); quad(x0, y0, lo, x0, y1, lo, ax, by, hi, ax, ay, hi, sh(b->c, 1.3f));
        quad(x0, y1, lo, x1, y1, lo, bx2, by, hi, ax, by, hi, sh(b->c, iso ? 1.05f : .92f)); quad(x1, y0, lo, x1, y1, lo, bx2, by, hi, bx2, ay, hi, sh(b->c, .8f));
        return;
    }
    if (pro) {                                  /* from the ground one can see the left side and from below, too */
        float u = x + b->x0, v = x + b->x1;
        if (z + b->z0 > ez) top(u, y + b->y0, v, y + b->y1, z + b->z0, sh(b->c, .7f));
        if (ex < u) right(u, y + b->y0, y + b->y1, z + b->z0, z + b->z1, sh(b->c, .86f));
        if (z + b->z1 < ez) top(u, y + b->y0, v, y + b->y1, z + b->z1, sh(b->c, 1.25f));
        left(u, v, y + b->y1, z + b->z0, z + b->z1, b->c);
        if (ex > v) right(v, y + b->y0, y + b->y1, z + b->z0, z + b->z1, sh(b->c, .78f));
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
#define MAXOBJ 3000
enum { O_CUBE, O_FLOOR, O_H, O_V, O_ITEM, O_RAILH, O_RAILV, O_ROOF, O_BAL, O_POST, O_DOME, O_CWALL, O_NODE, O_NONE };
static Obj obj[MAXOBJ];
static int nobj;
static int behind(const Obj *a, const Obj *b)
{
    const float e = .08f;
    int f = a->x1 <= b->x0 + e || a->y1 <= b->y0 + e || a->z1 <= b->z0 + .005f;
    int g = b->x1 <= a->x0 + e || b->y1 <= a->y0 + e || b->z1 <= a->z0 + .005f;
    if (!f && !g) return a->what == O_ROOF && b->what == O_ITEM;     /* a chimney stands on its piece of roof */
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
        if (KIND[k].pct) {                      /* the first one with this shape has the size it was drawn for */
            int o_ = 0;
            while (KIND[o_].make != KIND[k].make) o_++;
            float f = KIND[k].pct / 100.f, dx = (w - KIND[o_].w * f / 2) / 2, dy = (l - KIND[o_].l * f / 2) / 2;
            for (int i = 0; i < nb; i++) { Box *b = &raw[i]; b->x0 = b->x0 * f + dx; b->x1 = b->x1 * f + dx; b->y0 = b->y0 * f + dy; b->y1 = b->y1 * f + dy; b->z0 *= f; b->z1 *= f; }
        }
        for (int t = 0; t < r; t++) {
            for (int i = 0; i < nb; i++) { Box b = raw[i]; raw[i].x0 = l - b.y1; raw[i].x1 = l - b.y0; raw[i].y0 = b.x0; raw[i].y1 = b.x1; if (b.ball == RIDGEX || b.ball == RIDGEY) raw[i].ball = RIDGEX + RIDGEY - b.ball; }
            float q = w; w = l; l = q;
        }
        for (int i = 0; i < nb; i++) { Box b = raw[i]; o[i] = (Obj){b.x0 + .04f, b.y0 + .04f, b.z0, b.x1 - .04f, b.y1 - .04f, b.z1, O_NONE, 0, 0, 0}; tall[k] = SDL_max(tall[k], b.z1); }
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
        if (q->ball == 1) { P2 c = at3(x + (q->x0 + q->x1) / 2, y + (q->y0 + q->y1) / 2, 0); float r = (q->x1 - q->x0) * T; round_(c.x, c.y, r + 2, NIGHT, NIGHT); round_(c.x, c.y, r, q->c, sh(q->c, .85f)); continue; }
        Uint32 c_ = tint(q->c);
        if (q->ball >= WIN) continue;
        if (q->ball == TUBE || q->ball == CONE) { P2 c = at3(x + (q->x0 + q->x1) / 2, y + (q->y0 + q->y1) / 2, 0); float r = (q->x1 - q->x0) * T; round_(c.x, c.y, r + 2, NIGHT, NIGHT); round_(c.x, c.y, r, sh(c_, 1.15f), sh(c_, q->ball == CONE ? .85f : 1)); continue; }
        if (q->z1 - q->z0 > .011f) top(x + q->x0 - e, y + q->y0 - e, x + q->x1 + e, y + q->y1 + e, 0, NIGHT);
        if (q->ball && q->ball < TUBE) box3(&(Box){q->x0, q->y0, 0, q->x1, q->y1, 0, c_, q->ball}, x, y, 0);
        else top(x + q->x0, y + q->y0, x + q->x1, y + q->y1, 0, c_);
        if (q->ball == MERLI) top(x + q->x0 + .13f, y + q->y0 + .13f, x + q->x1 - .13f, y + q->y1 - .13f, 0, sh(c_, 1.4f));
    }
}

/* ---------------------------------------------------------------- the house */
static int room(int l, int x, int y) { return x >= 0 && y >= 0 && x < GX && y < GY && ho.cell[l][y][x]; }
static int balcony(int x, int y) { return x >= 0 && y >= 0 && x < GX && y < GY && ho.bal[y][x]; }
static int deck(int x, int y) { return balcony(x, y) || (room(0, x, y) && !room(1, x, y) && WALKROOF(ho.shape[0])); }     /* outside, upstairs */
static int roof_over(int x, int y) { return room(1, x, y) ? 2 : room(0, x, y) && !balcony(x, y) ? 1 : 0; }      /* which roof: 1 low, 2 high */
static int has_roof(int l) { for (int y = 0; y < GY; y++) for (int x = 0; x < GX; x++) if (roof_over(x, y) == l + 1) return 1; return 0; }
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
static Piece turned(Piece q, int k)
{
    for (int n = GY; k--; n = GX + GY - n) { Piece p = q; p.x = 2 * n - q.y - pl(&q); p.y = q.x; p.rot = (q.rot + 1) & 3; q = p; }
    return q;
}
static void turn_house(View *w, int k)
{
    memset(w, 0, sizeof *w);
    w->nx = GX; w->ny = GY;
    memcpy(w->it, ho.it, sizeof w->it);
    for (int i = 0; i < ho.n; i++) w->it[i] = turned(ho.it[i], k);
    for (int y = 0; y < GY; y++) for (int x = 0; x < GX; x++) w->bal[y][x] = ho.bal[y][x];
    for (int l = 0; l < 2; l++) {
        for (int y = 0; y < GY; y++) for (int x = 0; x < GX; x++) { w->cell[l][y][x] = ho.cell[l][y][x]; w->paint[l][y][x] = ho.paint[l][y][x]; w->cid[l][y][x] = ID(ID_CELL, l, y * GX + x); }
        for (int y = 0; y <= GY; y++) for (int x = 0; x < GX; x++) { w->h[l][y][x] = ho.h[l][y][x]; w->hid[l][y][x] = ID(ID_H, l, y * GX + x); }
        for (int y = 0; y < GY; y++) for (int x = 0; x <= GX; x++) { w->v[l][y][x] = ho.v[l][y][x]; w->vid[l][y][x] = ID(ID_V, l, y * (GX + 1) + x); }
    }
    while (k--) {
        static View o;
        o = *w;
        int n = o.ny, m = o.nx;
        w->nx = n; w->ny = m;
        for (int y = 0; y < n; y++) for (int x = 0; x < m; x++) w->bal[x][n - 1 - y] = o.bal[y][x];
        for (int l = 0; l < 2; l++) {
            for (int y = 0; y < n; y++) for (int x = 0; x < m; x++) { w->cell[l][x][n - 1 - y] = o.cell[l][y][x]; w->paint[l][x][n - 1 - y] = o.paint[l][y][x]; w->cid[l][x][n - 1 - y] = o.cid[l][y][x]; }
            for (int y = 0; y <= n; y++) for (int x = 0; x < m; x++) { w->v[l][x][n - y] = o.h[l][y][x]; w->vid[l][x][n - y] = o.hid[l][y][x]; }
            for (int y = 0; y < n; y++) for (int x = 0; x <= m; x++) { w->h[l][x][n - 1 - y] = o.v[l][y][x]; w->hid[l][x][n - 1 - y] = o.vid[l][y][x]; }
        }
    }
}

/* ---------------------------------------------------------------- the model */
static float base(int l) { return l * (WH + SLAB); }
static void addo(float x0, float y0, float z0, float x1, float y1, float z1, int what, int level, int a, int b) { if (nobj < MAXOBJ) obj[nobj++] = (Obj){x0, y0, z0, x1, y1, z1, what, level, a, b}; }
static int vr(int l, int x, int y) { return x >= 0 && y >= 0 && x < vw.nx && y < vw.ny && vw.cell[l][y][x]; }

static int vb(int x, int y) { return x >= 0 && y >= 0 && x < vw.nx && y < vw.ny && vw.bal[y][x]; }
static int vdeck(int x, int y) { return vb(x, y) || (vr(0, x, y) && !vr(1, x, y) && WALKROOF(ho.shape[0])); }
static void boards(float x, float y, float z)              /* the floor of a balcony */
{
    top(x, y, x + 1, y + 1, z, 0xe3b27a);
    if (!ids) for (int i = 1; i <= 4; i++) top(x, y + i / 4.f - .035f, x + 1, y + i / 4.f, z, 0xc08c52);
}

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
    if (side) right(at + off * oside, a, b, z0, z1, sh(c, .82f)); else left(a, b, at + off, z0, z1, c);
}
static void opening_on(int side, float a, float at, float z, int what)
{
    if (ids || what < DOOR) return;
    if (what == WINDOW) {
        face(side, a + .12f, a + .88f, z + .6f, z + 1.38f, at, SNOW, .01f);
        face(side, a + .19f, a + .47f, z + .67f, z + 1.31f, at, 0x8fdcff | LIT, .01f); face(side, a + .53f, a + .81f, z + .67f, z + 1.31f, at, 0x8fdcff | LIT, .01f);
    } else {
        face(side, a + .12f, a + .88f, z, z + 1.45f, at, SNOW, .01f); face(side, a + .19f, a + .81f, z, z + 1.38f, at, DWOOD, .01f);
        face(side, a + .28f, a + .72f, z + .75f, z + 1.25f, at, 0xa8742f, .01f); face(side, a + .28f, a + .72f, z + .15f, z + .6f, at, 0xa8742f, .01f);
        face(side, a + .72f, a + .78f, z + .62f, z + .7f, at, SUN, .01f);
    }
}
/* roof: a height for every half metre of the grid, made from the shape of the house itself */
#define RN (2 * GM + 1)
static float rz[2][RN][RN], rx_[2][RN][RN], ry_[2][RN][RN], rr[2][RN][RN], flatter[2] = {1, 1};     /* where the roof passes, and rr: without its edge hanging out */
static int roofed(int l, int x, int y) { return vr(l, x, y) && (l == 1 || (!vr(1, x, y) && !vb(x, y))); }
static int under(int l, int x, int y) { return vr(l, x, y) && !(l == 0 && vb(x, y)); }     /* the part under the upper floor counts, a balcony is a hole in the roof */
static void gables(int l)                       /* a ridge over every rectangle that fits in the house: the highest one wins */
{
    typedef struct { Uint8 x0, y0, x1, y1; } Rect4;
    static Rect4 r[1024];
    int n = 0, sum[GM + 1][GM + 1] = {{0}};
    float wide = 0;
    for (int y = 0; y < vw.ny; y++) for (int x = 0; x < vw.nx; x++) sum[y + 1][x + 1] = under(l, x, y) + sum[y][x + 1] + sum[y + 1][x] - sum[y][x];
    #define FULL_(a, b, c, d) ((a) >= 0 && (b) >= 0 && (c) <= vw.nx && (d) <= vw.ny && sum[d][c] - sum[b][c] - sum[d][a] + sum[b][a] == ((c) - (a)) * ((d) - (b)))
    for (int y0 = 0; y0 < vw.ny; y0++) for (int x0 = 0; x0 < vw.nx; x0++) for (int y1 = y0 + 1; y1 <= vw.ny; y1++) for (int x1 = x0 + 1; x1 <= vw.nx; x1++) {
        if (!FULL_(x0, y0, x1, y1)) break;
        if (n < 1024 && !FULL_(x0 - 1, y0, x1, y1) && !FULL_(x0, y0 - 1, x1, y1) && !FULL_(x0, y0, x1 + 1, y1) && !FULL_(x0, y0, x1, y1 + 1)) r[n++] = (Rect4){x0, y0, x1, y1};
    }
    #define ALONGX(q) (((q).x1 - (q).x0 == (q).y1 - (q).y0 ? !(turn & 1) : (q).x1 - (q).x0 > (q).y1 - (q).y0) != (ho.dir[l] & 1))
    for (int i = 0; i < n; i++) wide = SDL_max(wide, (ALONGX(r[i]) ? r[i].y1 - r[i].y0 : r[i].x1 - r[i].x0) / 2.f);
    float k = SDL_min(.6f, 1.7f / SDL_max(wide, 1));
    for (int i = 0; i < n; i++) for (int b = 2 * r[i].y0; b <= 2 * r[i].y1; b++) for (int a = 2 * r[i].x0; a <= 2 * r[i].x1; a++) {
        float d = ALONGX(r[i]) ? SDL_min(b / 2.f - r[i].y0, r[i].y1 - b / 2.f) : SDL_min(a / 2.f - r[i].x0, r[i].x1 - a / 2.f);
        rr[l][b][a] = SDL_max(rr[l][b][a], d * k);
    }
}
static void masses(int l)                       /* one slope over each separate part of the house */
{
    Uint8 done[GM][GM] = {{0}};
    for (int sy = 0; sy < vw.ny; sy++) for (int sx = 0; sx < vw.nx; sx++) {
        if (done[sy][sx] || !under(l, sx, sy)) continue;
        short st[GM * GM]; Uint8 in[GM][GM] = {{0}};
        int n = 0, x0 = sx, x1 = sx, y0 = sy, y1 = sy;
        st[n++] = (short)(sy * GM + sx); done[sy][sx] = 1;
        while (n) {
            int x = st[n - 1] % GM, y = st[n - 1] / GM;
            n--; in[y][x] = 1;
            x0 = SDL_min(x0, x); x1 = SDL_max(x1, x); y0 = SDL_min(y0, y); y1 = SDL_max(y1, y);
            for (int k = 0; k < 4; k++) { int a = x + (k == 0) - (k == 1), b = y + (k == 2) - (k == 3); if (under(l, a, b) && !done[b][a]) { done[b][a] = 1; st[n++] = (short)(b * GM + a); } }
        }
        x1++; y1++;
        int way = (ho.dir[l] + turn) & 3;       /* the high side: 0 back right, then clockwise */
        float len = way & 1 ? x1 - x0 : y1 - y0, k = SDL_min(.36f, 1.4f / len);
        for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) if (in[y][x]) for (int q = 0; q < 9; q++) {
            int i = 2 * x + q % 3, j = 2 * y + q / 3;
            float a = i / 2.f, b = j / 2.f;
            rr[l][j][i] = SDL_max(k * (way == 0 ? y1 - b : way == 1 ? a - x0 : way == 2 ? b - y0 : x1 - a), .02f);
        }
    }
}
static void make_roof(int l)
{
    int s = ho.shape[l];
    if (s == GABLE && !l) for (int y = 0; y < vw.ny; y++) for (int x = 0; x < vw.nx; x++) if (vb(x, y) && vr(0, x, y)) s = HIP;      /* what is left around a balcony is too narrow for a ridge */
    memset(rr[l], 0, sizeof rr[l]); memset(rz[l], 0, sizeof rz[l]);
    if (s == GABLE) gables(l);
    else if (!LEVELROOF(s) && s != SHED) for (int j = 0; j <= 2 * vw.ny; j++) for (int i = 0; i <= 2 * vw.nx; i++) {      /* distance from the edge */
        float d = 99;
        for (int y = -1; y <= vw.ny; y++) for (int x = -1; x <= vw.nx; x++) {
            if (under(l, x, y)) continue;
            float a = SDL_max(SDL_max(x - i / 2.f, i / 2.f - x - 1), SDL_max(y - j / 2.f, j / 2.f - y - 1));
            d = SDL_min(d, SDL_max(a, 0));
        }
        rr[l][j][i] = s == HIP ? SDL_min(d, 3.f) * .5f : s == TENT ? SDL_min(d, 2.2f) * 1.25f : s == MANSARD ? (d > .4f ? .8f + SDL_min(d - .5f, 2) * .16f : 0) : 0;
    }
    if (s == SHED) masses(l);
    float top_ = 0;
    if (!l) for (int y = 0; y < vw.ny; y++) for (int x = 0; x < vw.nx; x++) if (roofed(0, x, y)) for (int q = 0; q < 9; q++) {     /* it must stay below the windows upstairs */
        int i = 2 * x + q % 3, j = 2 * y + q / 3;
        if (vr(1, x - 1, y) * (q % 3 == 0) + vr(1, x + 1, y) * (q % 3 == 2) + vr(1, x, y - 1) * (q / 3 == 0) + vr(1, x, y + 1) * (q / 3 == 2)) top_ = SDL_max(top_, rr[l][j][i]);
    }
    flatter[l] = top_ > .5f ? .5f / top_ : 1;
    for (int j = 0; j < RN; j++) for (int i = 0; i < RN; i++) rr[l][j][i] *= flatter[l];
    for (int j = 0; j <= 2 * vw.ny; j++) for (int i = 0; i <= 2 * vw.nx; i++) {     /* the edge hangs out a little, but not over a balcony */
        int sx = 0, sy = 0;
        if (!LEVELROOF(s)) for (int b = -1; b <= 1; b += 2) for (int a = -1; a <= 1; a += 2) {
            int x = (int)floorf((i + a * .5f) / 2), y = (int)floorf((j + b * .5f) / 2);
            if (!under(l, x, y) && !(l == 0 && vb(x, y))) { sx += a; sy += b; }
        }
        rx_[l][j][i] = i / 2.f + ((sx > 0) - (sx < 0)) * .22f; ry_[l][j][i] = j / 2.f + ((sy > 0) - (sy < 0)) * .22f;
        rz[l][j][i] = rr[l][j][i] - ((sx || sy) && rr[l][j][i] < .01f ? .1f : 0);
    }
}
static float slope_light(float gx, float gy)    /* from the slope over half a metre */
{
    float x = SDL_clamp(gx / .25f, -1.3f, 1.3f), y = SDL_clamp(gy / .25f, -1.3f, 1.3f);
    return SDL_clamp(1.22f + (x < 0 ? .44f * x : .06f * x) + (y < 0 ? .12f * y : -.04f * y), .66f, 1.32f);
}
static void roof_quarter(int l, int i, int j, float z)
{
    Uint32 c = ROO[ho.roof[l]];
    P2 p[4], t[3];
    float h[4], g[4], k = flatter[l];
    const int I[4] = {i, i + 1, i + 1, i}, J[4] = {j, j, j + 1, j + 1};
    for (int q = 0; q < 4; q++) { g[q] = rr[l][J[q]][I[q]] / k; h[q] = rz[l][J[q]][I[q]]; p[q] = at3(rx_[l][J[q]][I[q]], ry_[l][J[q]][I[q]], z + h[q]); }
    int fold = fabsf(rr[l][j][i + 1] - rr[l][j + 1][i]) < .01f;                   /* fold along 0-2, otherwise along 1-3 */
    const int A[2][2][3] = {{{0, 1, 3}, {1, 2, 3}}, {{0, 1, 2}, {0, 2, 3}}};
    for (int q = 0; q < 2; q++) {
        const int *v = A[fold][q];
        float gx, gy;                                       /* slope of this triangle */
        if (fold) { if (q == 0) { gx = g[1] - g[0]; gy = g[2] - g[1]; } else { gx = g[2] - g[3]; gy = g[3] - g[0]; } }
        else { if (q == 0) { gx = g[1] - g[0]; gy = g[3] - g[0]; } else { gx = g[2] - g[3]; gy = g[2] - g[1]; } }
        for (int w = 0; w < 3; w++) t[w] = p[v[w]];
        poly(t, 3, sh(c, slope_light(gx, gy)));
    }
}
static void roof_cell(int l, int x, int y, float z)
{
    Uint32 c = ROO[ho.roof[l]];
    int s = ho.shape[l];
    cur = ID(ID_ROOF, l, 0);
    if (LEVELROOF(s)) {
        Uint32 f = s == GREEN ? 0x8fdc6f : s == TERRACE && ho.roof[l] == 5 ? c : sh(c, 1.35f);
        top(x, y, x + 1, y + 1, z, f);
        if (ids) return;
        if (s == GREEN) { top(x + .15f, y + .3f, x + .3f, y + .42f, z, 0x6fc653); top(x + .6f, y + .65f, x + .78f, y + .76f, z, 0x6fc653); top(x + .7f, y + .2f, x + .78f, y + .26f, z, SNOW); top(x + .25f, y + .75f, x + .33f, y + .81f, z, SUN); }
        else if (s != FLATTOP && s != DOME) top(x + .04f, y + .04f, x + .96f, y + .96f, z, sh(f, .945f));
        return;
    }
    for (int k = 0; k < 4; k++) roof_quarter(l, 2 * x + (k & 1), 2 * y + (k >> 1), z);
    for (int v = 0; v < 2; v++) if (!under(l, x + v, y + !v)) {            /* the wall under a high edge, then the border of the roof */
        cur = ID(ID_EXT, l, 0);
        for (int k = 0; k < 2; k++) {
            int i = v ? 2 * x + 2 : 2 * x + k, j = v ? 2 * y + k : 2 * y + 2, i2 = i + !v, j2 = j + v;
            float a = rr[l][j][i], b = rr[l][j2][i2];
            if (a > .03f || b > .03f) quad(i / 2.f, j / 2.f, z, i2 / 2.f, j2 / 2.f, z, i2 / 2.f, j2 / 2.f, z + b, i / 2.f, j / 2.f, z + a, sh(COL[ho.ext[l]], v ? .82f : 1));
        }
        cur = ID(ID_ROOF, l, 0);
        int back = v ? roofed(l, x, y - 1) && !under(l, x + 1, y - 1) : roofed(l, x - 1, y) && !under(l, x - 1, y + 1);     /* this wall went over the border of the piece behind: once more */
        for (int k = -back; k < 2; k++) {
            int i = v ? 2 * x + 2 : 2 * x + k, j = v ? 2 * y + k : 2 * y + 2, i2 = i + !v, j2 = j + v;
            float a = z + rz[l][j][i], b = z + rz[l][j2][i2], q = flatter[l];
            float gx = v ? rr[l][j][i] - rr[l][j][i - 1] : rr[l][j][i2] - rr[l][j][i], gy = v ? rr[l][j2][i] - rr[l][j][i] : rr[l][j][i] - rr[l][j - 1][i];
            if (rr[l][j][i] > .03f || rr[l][j2][i2] > .03f) quad(i / 2.f, j / 2.f, z + rr[l][j][i], i2 / 2.f, j2 / 2.f, z + rr[l][j2][i2], rx_[l][j2][i2], ry_[l][j2][i2], b, rx_[l][j][i], ry_[l][j][i], a, sh(c, slope_light(gx / q, gy / q)));
            quad(rx_[l][j][i], ry_[l][j][i], a - .1f, rx_[l][j2][i2], ry_[l][j2][i2], b - .1f, rx_[l][j2][i2], ry_[l][j2][i2], b, rx_[l][j][i], ry_[l][j][i], a, sh(c, v ? .62f : .84f));
        }
    }
}
static void dome(float x, float y, float z, float r, Uint32 c)      /* rings of small faces, the ones at the back first */
{
    enum { N = 20, M = 7 };
    box3(&(Box){-r * .72f, -r * .72f, 0, r * .72f, r * .72f, .001f, c, 0}, x, y, z);
    for (int m = 0; m < M; m++) for (int k = 0; k < N; k++) {
        int q = k & 1 ? N - 1 - k / 2 : k / 2;              /* from behind to the front on both sides */
        float a, b, u = m * (float)M_PI / 2 / M, w = u + (float)M_PI / 2 / M;
        a = -(float)M_PI * .75f + q * 2 * (float)M_PI / N; b = a + 2 * (float)M_PI / N;
        float p = r * cosf(u), g = r * cosf(w), h = z + .12f + r * .95f * sinf(u), t = z + .12f + r * .95f * sinf(w), e = (a + b) / 2, s = cosf((u + w) / 2) * .3f;
        quad(x + p * cosf(a), y + p * sinf(a), h, x + p * cosf(b), y + p * sinf(b), h, x + g * cosf(b), y + g * sinf(b), t, x + g * cosf(a), y + g * sinf(a), t, sh(c, slope_light(-cosf(e) * s, -sinf(e) * s)));
        if (!m) quad(x + r * cosf(a), y + r * sinf(a), z, x + r * cosf(b), y + r * sinf(b), z, x + r * cosf(b), y + r * sinf(b), z + .13f, x + r * cosf(a), y + r * sinf(a), z + .13f, sh(SNOW, cosf(e) > sinf(e) ? .8f : .93f));
    }
    box3(&(Box){-.03f, -.03f, 0, .03f, .03f, .4f, SUN, 0}, x, y, z + .1f + r * .95f);
    box3(&(Box){-.09f, -.09f, 0, .09f, .09f, .18f, SUN, 1}, x, y, z + .45f + r * .95f);
}
/* railings and low walls along an edge. kind 0-3: ho.rail, 4 low wall, 5 battlements */
static void rail_box(int v, float a, float b, float t0, float t1, float z0, float z1, float x, float y, float z, Uint32 c)
{
    box3(&(Box){v ? t0 : a, v ? a : t0, z0, v ? t1 : b, v ? b : t1, z1, c, 0}, x, y, z);
}
static void railing(int v, int kind, float x, float y, float z, int l)
{
    #define RB(a, b, t0, t1, z0, z1, c) rail_box(v, a, b, t0, t1, z0, z1, x, y, z, c)
    Uint32 e = COL[ho.ext[l]], r = ROO[ho.roof[l]];
    switch (kind) {
    case 0: for (int i = 0; i < 4; i++) RB(i * .3f + .02f, i * .3f + .08f, -.02f, .04f, 0, .5f, SNOW); RB(0, 1.02f, -.03f, .05f, .5f, .57f, SNOW); break;
    case 1: for (int i = 0; i < 2; i++) RB(i * .92f, i * .92f + .09f, -.03f, .05f, 0, .55f, DWOOD); for (int i = 0; i < 2; i++) RB(0, 1.01f, -.01f, .04f, .12f + i * .2f, .25f + i * .2f, WOOD); RB(0, 1.02f, -.03f, .05f, .55f, .61f, DWOOD); break;
    case 2: for (int i = 0; i < 6; i++) RB(i * .19f + .01f, i * .19f + .045f, 0, .03f, 0, .52f, 0x3a3f5c); RB(0, 1.01f, -.02f, .04f, .52f, .57f, 0x3a3f5c); break;
    case 3: RB(0, 1.01f, 0, .03f, .03f, .5f, 0xa9e6fb); RB(.2f, .3f, .03f, .031f, .08f, .45f, 0xdff7ff); RB(0, 1.01f, -.02f, .05f, .5f, .55f, 0x9aa6c4); break;
    case 4: RB(0, 1, -.02f, .1f, 0, .2f, e); RB(0, 1, -.05f, .13f, .2f, .27f, r); break;
    default: RB(0, 1, -.02f, .12f, 0, .28f, e); for (int i = 0; i < 2; i++) RB(.1f + i * .5f, .4f + i * .5f, -.02f, .12f, .28f, .58f, e);
    }
}
static float roof_z(int l, float x, float y)    /* height above the ground of a point of roof l, on the half metre grid of the turned house */
{
    return base(l) + WH + SLAB + SDL_max(0, rr[l][SDL_clamp((int)lroundf(2 * y), 0, RN - 1)][SDL_clamp((int)lroundf(2 * x), 0, RN - 1)]);
}
static float roof_low(Piece p)                  /* the lowest corner under a piece of the turned house */
{
    int l = vr(1, p.x / 2, p.y / 2);
    float z = 99;
    for (int j = 0; j <= pl(&p); j++) for (int i = 0; i <= pw(&p); i++) z = SDL_min(z, roof_z(l, (p.x + i) / 2.f, (p.y + j) / 2.f));
    return z;
}
static void draw_on_roof(const Piece *p)
{
    int l = vr(1, p->x / 2, p->y / 2), x0 = p->x, y0 = p->y, x1 = x0 + pw(p), y1 = y0 + pl(p);
    float z = base(l) + WH + SLAB;
    if (!(KIND[p->type].flags & SLOPE)) draw_piece(p, roof_low(*p));
    else for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) {      /* follows the slope */
        float h[4] = {rr[l][j][i], rr[l][j][i + 1], rr[l][j + 1][i + 1], rr[l][j + 1][i]};
        int sun = KIND[p->type].make == pannelli;
        for (int k = 0; k < 2; k++) {
            float a = k ? sun || i == x0 ? .08f : 0 : 0, b = k ? sun || j == y0 ? .08f : 0 : 0, c = k ? sun || i == x1 - 1 ? .92f : 1 : 1, d = k ? sun || j == y1 - 1 ? .92f : 1 : 1;
            #define HERE(u, w) (i + (u)) / 2, (j + (w)) / 2, z + .05f + (h[0] * (1 - (u)) + h[1] * (u)) * (1 - (w)) + (h[3] * (1 - (u)) + h[2] * (u)) * (w)
            quad(HERE(a, b), HERE(c, b), HERE(c, d), HERE(a, d), sh(k ? sun ? 0x2450b8 : 0x8fdcff : 0xf4f7fc, SDL_min(1.f, slope_light(h[1] - h[0], h[3] - h[0]) - .15f)));
        }
    }
    if (LEVELROOF(ho.shape[l])) return;
    for (int y = y0 / 2; y <= (y1 - 1) / 2; y++) for (int x = x0 / 2; x <= (x1 - 1) / 2; x++) for (int k = 0; k < 4; k++) {     /* the roof in front of it again */
        int i = 2 * x + (k & 1), j = 2 * y + (k >> 1);
        if (i >= x1 || j >= y1) { Uint32 was = cur; cur = ID(ID_ROOF, l, 0); roof_quarter(l, i, j, z); cur = was; }
    }
}
static void draw_obj(const Obj *o)
{
    int l = o->level, a = o->a, b = o->b;
    float z = base(l);
    if (o->what == O_ITEM) { cur = ID(ID_ITEM, 0, a); if (l == 2) draw_on_roof(&vw.it[a]); else draw_piece(&vw.it[a], z); return; }
    if (o->what == O_ROOF) { roof_cell(l, a, b, z + WH + SLAB); return; }
    if (o->what == O_DOME) { cur = ID(ID_ROOF, l, 0); dome((o->x0 + o->x1) / 2, (o->y0 + o->y1) / 2, o->z0, (o->x1 - o->x0) / 2, ROO[ho.roof[l]]); return; }
    if (o->what == O_POST) { cur = 0; box3(&(Box){0, 0, 0, .14f, .14f, z - SLAB, 0xf4f1fa, 0}, o->x0, o->y0, 0); return; }
    if (o->what == O_BAL) {
        cur = 0;
        boards(a, b, z);
        if (!vr(0, a, b)) { if (!vb(a, b + 1)) left(a, a + 1, b + 1, z - SLAB, z, 0xb9a2ff); if (!vb(a + 1, b)) right(a + 1, b, b + 1, z - SLAB, z, sh(0xb9a2ff, .82f)); }
        return;
    }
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
        return;
    }
    if (o->what == O_RAILH || o->what == O_RAILV) { cur = l ? 0 : ID(ID_ROOF, a, 0); railing(o->what == O_RAILV, b, o->x0, o->y0, o->z0, a); return; }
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
static void add_edge(int x, int y, int side, float z, int l, int kind)     /* side 0 back right, 1 back left, 2 front left, 3 front right */
{
    if (side == 0) addo(x, y, z, x + 1, y + .04f, z + .5f, O_RAILH, 0, l, kind);
    if (side == 1) addo(x, y, z, x + .04f, y + 1, z + .5f, O_RAILV, 0, l, kind);
    if (side == 2) addo(x, y + (kind > 3 ? .9f : .96f), z, x + 1, y + 1, z + .5f, O_RAILH, 0, l, kind);
    if (side == 3) addo(x + (kind > 3 ? .9f : .96f), y, z, x + 1, y + 1, z + .5f, O_RAILV, 0, l, kind);
}
static const int SX[4] = {0, -1, 0, 1}, SY[4] = {-1, 0, 1, 0};
static void add_closed(int l, int x, int y)     /* a piece of a closed floor, with its roof */
{
    float z = base(l), r = z + WH + SLAB, hi = 0;
    int s = ho.shape[l];
    addo(x, y, z, x + 1, y + 1, z + WH, O_CUBE, l, x, y);
    if (!roofed(l, x, y)) return;
    for (int k = 0; k < 9; k++) hi = SDL_max(hi, rr[l][2 * y + k / 3][2 * x + k % 3]);
    addo(x, y, r, x + 1, y + 1, r + hi, O_ROOF, l, x, y);
    if (LEVELROOF(s)) for (int k = 0; k < 4; k++) if (!vr(l, x + SX[k], y + SY[k]) && !(l == 0 && vb(x + SX[k], y + SY[k]))) add_edge(x, y, k, r, l, s == TERRACE ? ho.rail : s == CASTLE ? 5 : 4);
}
static void add_domes(int l)                    /* one or more round domes over the largest free rectangle */
{
    int best = 0, bx0 = 0, by0 = 0, bw = 0, bh = 0;
    for (int y = 0; y < vw.ny; y++) for (int x = 0; x < vw.nx; x++) {
        int w = vw.nx - x;
        for (int h = 1; y + h <= vw.ny && w; h++) {
            int k = 0;
            while (k < w && roofed(l, x + k, y + h - 1)) k++;
            w = k;
            int v = w * h + 20 * SDL_min(w, h);             /* rather wide than long */
            if (w && v > best) { best = v; bx0 = x; by0 = y; bw = w; bh = h; }
        }
    }
    int d = SDL_min(bw, bh), n = d > 1 ? SDL_max(bw, bh) / d : 0;
    float r = SDL_min(d / 2.f - .15f, 2.4f), z = base(l) + WH + SLAB;
    for (int i = 0; i < n; i++) {
        float x = bx0 + (bw >= bh ? (i + .5f) * bw / n : bw / 2.f), y = by0 + (bw >= bh ? bh / 2.f : (i + .5f) * bh / n);
        addo(x - r, y - r, z + .006f, x + r, y + r, z + r + .6f, O_DOME, l, 0, 0);
    }
}
static void add_balconies(void)
{
    float z = base(1);
    for (int y = 0; y < vw.ny; y++) for (int x = 0; x < vw.nx; x++) {
        if (!vb(x, y)) continue;
        int air = !vr(0, x, y), far = air;
        addo(x, y, air ? z - SLAB : z, x + 1, y + 1, z, O_BAL, 1, x, y);
        for (int k = 0; k < 4; k++) {
            int a = x + SX[k], b = y + SY[k];
            if (vr(0, a, b)) far = 0;
            if (!vr(1, a, b) && !vdeck(a, b)) { add_edge(x, y, k, z, 0, ho.rail); obj[nobj - 1].level = 1; }
        }
        if (air && !ids) { cur = 0; top(x, y, x + 1, y + 1, 0, 0x78c25a); }                 /* its shadow */
        #define EMPTY_(a, b) (!vb(a, b) && !vr(0, a, b))
        if (far) for (int k = 0; k < 4; k++) if (EMPTY_(x + (k & 1 ? 1 : -1), y) && EMPTY_(x, y + (k & 2 ? 1 : -1))) {      /* far from the house it needs posts */
            float px = x + (k & 1 ? .84f : .02f), py = y + (k & 2 ? .84f : .02f);
            addo(px, py, 0, px + .14f, py + .14f, z - SLAB, O_POST, 1, 0, 0);
        }
    }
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
/* ---------------------------------------------------------------- which part of the land is seen, for the plan [0] and the model [1] */
static const float ZOOM[] = {1, 1.2f, 1.45f, 1.75f, 2.1f, 2.5f};
#define NZOOM 6
static int zi[2];
static float vcx[2] = {GX / 2.f, GX / 2.f}, vcy[2] = {GY / 2.f, GY / 2.f};     /* the metre of the land in the middle */
static void turn_point(float *x, float *y, int k) { for (int n = GY; k--; n = GX + GY - n) { float q = *x; *x = n - *y; *y = q; } }
static void unturn_point(float *x, float *y, int k) { for (; k < 4; k++) { float q = *x; *x = (k & 1 ? GX : GY) - *y; *y = q; } }
static void model_place(void)
{
    float u = vcx[1], v = vcy[1];
    iso = 1; T = 35 * ZOOM[zi[1]];
    if (!zi[1]) { u = GX / 2.f; v = GY / 2.f; }
    turn_point(&u, &v, turn);
    OX = VW / 2 - (u - v) * T / 2; OY = (zi[1] ? VH * .64f : 122 + (GX + GY) * T / 8) - (u + v) * T / 4;
}
static void plan_place(void)
{
    iso = 0; T = 29.5f * ZOOM[zi[0]]; OX = OY = 36;
    if (!zi[0]) return;
    OX = SDL_clamp(VW / 2 - vcx[0] * T, VW - 24 - GX * T, 36); OY = SDL_clamp(VH / 2 - vcy[0] * T, VH - 54 - GY * T, 36);
}


/* ---------------------------------------------------------------- the castle: walls on the grid lines, and on every crossing a tower, a gate or nothing.
   It lives in the same House: walls in h[0] and v[0], crossings in v[1] (NODE), a mark in the tag. Pieces are the same as in a house. */
#define NSTONE 12
static const Uint32 STONES[NSTONE] = {0xb9c0d6, 0xe9cf9c, 0xf1eef8, 0x8f95ad, 0xd99a7a, 0xc4604e, 0xf3b8d2, 0xc3aef0, 0xa9d8c0, 0xa8dcf5, 0xf5d66b, 0x5d5878};
#define NPAIR 6
static const Uint8 PAIR[NPAIR][3] = {{0, 0, 7}, {1, 1, 1}, {2, 8, 9}, {3, 3, 7}, {6, 9, 8}, {11, 6, 0}};        /* stones, roofs, flags that look good together */
enum { AUTO = 0, GATE0 = 20, BARE = 30 };        /* NODE: a tower where the walls turn or end; 1 + kind of tower; GATE0 + kind of gate; no tower */
#define NODE(x, y) ho.v[1][y][x]
static Uint8 in_[GY][GX], wet[GY][GX];          /* closed in by walls; moat */
static int cwall(int v, int x, int y) { return v ? x >= 0 && x <= GX && y >= 0 && y < GY && ho.v[0][y][x] : y >= 0 && y <= GY && x >= 0 && x < GX && ho.h[0][y][x]; }
static int arms(int x, int y) { return cwall(0, x, y) | cwall(0, x - 1, y) << 1 | cwall(1, x, y) << 2 | cwall(1, x, y - 1) << 3; }     /* right, left, down, up */
static int node_at(int x, int y)                /* what stands here: 0 nothing, 1 + tower, GATE0 + gate, BARE a plain corner */
{
    int n = NODE(x, y), a = arms(x, y);
    if (n) return n;
    return !a || a == 3 || a == 12 ? 0 : 1 + ho.ctop;
}
static float node_half(int x, int y) { int n = node_at(x, y); return !n ? 0 : n == BARE ? .25f : n >= GATE0 ? .55f : TR; }     /* along the wall */
static void castle_ground(void)
{
    int st[GX * GY * 4], n = 0;
    memset(in_, 1, sizeof in_); memset(wet, 0, sizeof wet);
    in_[0][0] = 0; st[n++] = 0;                 /* walls never reach the border of the land, so this one is outside */
    while (n) {
        int c = st[--n], x = c % GX, y = c / GX;
        #define FLOW(a, b, w) if ((a) >= 0 && (b) >= 0 && (a) < GX && (b) < GY && in_[b][a] && !(w)) { in_[b][a] = 0; st[n++] = (b) * GX + (a); }
        FLOW(x - 1, y, cwall(1, x, y)) FLOW(x + 1, y, cwall(1, x + 1, y)) FLOW(x, y - 1, cwall(0, x, y)) FLOW(x, y + 1, cwall(0, x, y + 1))
    }
    if (ho.moat) for (int y = 0; y < GY; y++) for (int x = 0; x < GX; x++) if (!in_[y][x])
        for (int b = SDL_max(0, y - 1); b <= SDL_min(GY - 1, y + 1); b++) for (int a = SDL_max(0, x - 1); a <= SDL_min(GX - 1, x + 1); a++) wet[y][x] |= in_[b][a];
}
static int bridge(int x, int y, int side, float *r)     /* over the moat in front of a gate; side 0 up or left, 1 down or right */
{
    int n = NODE(x, y), v = cwall(1, x, y);
    if (n < GATE0 || n >= BARE) return 0;
    if (v) { int a = x - !side; if (!wet[y][a] || !wet[y - 1][a]) return 0; r[0] = side ? x + .38f : x - 1.12f; r[1] = y - .4f; r[2] = side ? x + 1.12f : x - .38f; r[3] = y + .4f; }
    else { int b = y - !side; if (!wet[b][x] || !wet[b][x - 1]) return 0; r[0] = x - .4f; r[1] = side ? y + .38f : y - 1.12f; r[2] = x + .4f; r[3] = side ? y + 1.12f : y - .38f; }
    r[0] = SDL_max(r[0], 0); r[1] = SDL_max(r[1], 0); r[2] = SDL_min(r[2], GX); r[3] = SDL_min(r[3], GY);
    return 1 + v;
}
static void castle_colours(void)
{
    STO = STONES[ho.cstone]; TET = ROO[ho.croof]; FLG = ROO[ho.cflag];
}
static void turn_rect(float *r, int k)
{
    turn_point(r, r + 1, k); turn_point(r + 2, r + 3, k);
    if (r[0] > r[2]) { float q = r[0]; r[0] = r[2]; r[2] = q; }
    if (r[1] > r[3]) { float q = r[1]; r[1] = r[3]; r[3] = q; }
}
static void ground_rect(float x0, float y0, float x1, float y1, int k, Uint32 c) { float r[4] = {x0, y0, x1, y1}; turn_rect(r, k); top(r[0], r[1], r[2], r[3], 0, c); }
static void castle_land(int k, int plan)        /* courtyard, moat and bridges, lying on the ground */
{
    int lava = ho.moat == 2;
    float r[4];
    for (int y = 0; y < GY; y++) for (int x = 0; x < GX; x++) if (in_[y][x]) ground_rect(x, y, x + 1, y + 1, k, plan ? 0xfbeccb : 0xf0dcb0);
    for (int y = 0; y < GY; y++) for (int x = 0; x < GX; x++) if (wet[y][x]) ground_rect(SDL_max(x - .13f, 0), SDL_max(y - .13f, 0), SDL_min(x + 1.13f, GX), SDL_min(y + 1.13f, GY), k, lava ? 0x7a5a4a : 0xd8c39a);
    for (int y = 0; y < GY; y++) for (int x = 0; x < GX; x++) if (in_[y][x]) ground_rect(x, y, x + 1, y + 1, k, plan ? 0xfbeccb : 0xf0dcb0);
    for (int y = 0; y < GY; y++) for (int x = 0; x < GX; x++) if (wet[y][x]) ground_rect(x, y, x + 1, y + 1, k, lava ? 0xff7a2b : plan ? 0x8fdaf8 : 0x5fc8f5);
    if (!ids) for (int y = 0; y < GY; y++) for (int x = 0; x < GX; x++) if (wet[y][x]) for (int i = 0; i < 2; i++) {     /* little waves */
        float c[4] = {x + .5f, y + .5f, 0, 0}, a = ((int)(hash3(x, y, i) % 40) - 20) / 100.f, b = ((int)(hash3(x, y, i + 9) % 80) - 40) / 100.f;
        turn_point(c, c + 1, k);
        top(c[0] + a - .18f, c[1] + b, c[0] + a + .18f, c[1] + b + .05f, 0, lava ? 0xffd45c : 0xb9eafd);
    }
    for (int y = 1; y < GY; y++) for (int x = 1; x < GX; x++) for (int s = 0; s < 2; s++) if (bridge(x, y, s, r)) { int v = cwall(1, x, y); turn_rect(r, k); planks(r[0], r[1], r[2], r[3], v ^ (k & 1)); }
}
static void wall_part(int v, float x0, float y0, float x1, float y1)
{
    const float h = 1.45f;
    block(x0, y0, x1, y1, 0, h, STO);
    if (v) { teeth(1, y0, y1, x0, x0 + .12f, h, STO); teeth(1, y0, y1, x1 - .12f, x1, h, STO); }
    else { teeth(0, x0, x1, y0, y0 + .12f, h, STO); teeth(0, x0, x1, y1 - .12f, y1, h, STO); }
}
static void render_castle(void)
{
    static short s[MAXOBJ];
    castle_colours(); castle_ground();
    turn_house(&vw, turn);
    model_place();
    sky(1);
    cur = 0;
    top(-.4f, -.4f, vw.nx + .4f, vw.ny + .4f, 0, 0x8fdc6f);
    left(-.4f, vw.nx + .4f, vw.ny + .4f, -.25f, 0, 0x6fb653); right(vw.nx + .4f, -.4f, vw.ny + .4f, -.25f, 0, 0x5a9a43);
    castle_land(turn, 0);
    nobj = 0;
    for (int y = 0; y <= GY; y++) for (int x = 0; x <= GX; x++) for (int v = 0; v < 2; v++) if (cwall(v, x, y)) {
        float a = node_half(x, y) * .9f, b = node_half(x + !v, y + v) * .9f, r[4] = {v ? x - .25f : x + a, v ? y + a : y - .25f, v ? x + .25f : x + 1 - b, v ? y + 1 - b : y + .25f};
        turn_rect(r, turn);
        addo(r[0], r[1], 0, r[2], r[3], 1.65f, O_CWALL, v ^ (turn & 1), v, y * (GX + 1) + x);
    }
    for (int y = 1; y < GY; y++) for (int x = 1; x < GX; x++) {
        int n = node_at(x, y), v = cwall(1, x, y) ^ (turn & 1);
        float a = x, b = y, w = n == BARE ? .25f : TR, l = w;
        if (!n) continue;
        turn_point(&a, &b, turn);
        if (n >= GATE0 && n < BARE) { w = v ? .38f : .55f; l = v ? .55f : .38f; }
        addo(a - w, b - l, 0, a + w, b + l, n == BARE ? 1.65f : n >= GATE0 ? 2.25f : 5.9f, O_NODE, v, n, y * (GX + 1) + x);
    }
    for (int i = 0; i < ho.n; i++) { Piece *p = &vw.it[i]; addo(p->x / 2.f, p->y / 2.f, .006f, (p->x + pw(p)) / 2.f, (p->y + pl(p)) / 2.f, tall[p->type], O_ITEM, 0, i, 0); }
    order(obj, nobj, s);
    for (int i = 0; i < nobj; i++) {
        Obj *o = &obj[s[i]];
        if (o->what == O_ITEM) { cur = ID(ID_ITEM, 0, o->a); draw_piece(&vw.it[o->a], 0); }
        else if (o->what == O_CWALL) { cur = ID(o->a ? ID_V : ID_H, 0, o->b); wall_part(o->level, o->x0, o->y0, o->x1, o->y1); }
        else {
            float x = (o->x0 + o->x1) / 2, y = (o->y0 + o->y1) / 2;
            cur = ID(ID_NODE, 0, o->b);
            if (o->a == BARE) block(o->x0, o->y0, o->x1, o->y1, 0, 1.6f, STO);
            else if (o->a >= GATE0) gate(x, y, o->level, o->a - GATE0);
            else tower(x, y, o->a - 1);
        }
    }
}
static void node_plan(int x, int y)
{
    int n = node_at(x, y), v = cwall(1, x, y);
    P2 p = at3(x, y, 0);
    const Uint32 e = 0x5b5680;
    if (!n) return;
    if (n == BARE) { top(x - .2f, y - .2f, x + .2f, y + .2f, 0, e); top(x - .13f, y - .13f, x + .13f, y + .13f, 0, STO); return; }
    if (n >= GATE0) {
        float w = v ? .32f : .55f, l = v ? .55f : .32f;
        top(x - w, y - l, x + w, y + l, 0, e); top(x - w + .07f, y - l + .07f, x + w - .07f, y + l - .07f, 0, STO);
        if (v) top(x - .32f, y - .3f, x + .32f, y + .3f, 0, n == GATE0 + G_OPEN ? 0xfbeccb : DWOOD); else top(x - .3f, y - .32f, x + .3f, y + .32f, 0, n == GATE0 + G_OPEN ? 0xfbeccb : DWOOD);
        return;
    }
    float r = TR * 2 * T;
    if (n - 1 == T_POINT || n - 1 == T_SQUARE) {
        top(x - TR, y - TR, x + TR, y + TR, 0, e);
        if (n - 1 == T_POINT) cube(x - TR + .07f, y - TR + .07f, 0, x + TR - .07f, y + TR - .07f, 0, TET, POINT);
        else { top(x - TR + .07f, y - TR + .07f, x + TR - .07f, y + TR - .07f, 0, STO); top(x - TR + .18f, y - TR + .18f, x + TR - .18f, y + TR - .18f, 0, sh(STO, 1.4f)); }
        return;
    }
    round_(p.x, p.y, r, e, e); r -= 6;
    if (n - 1 == T_ROUND) { round_(p.x, p.y, r, STO, STO); round_(p.x, p.y, r - 10, sh(STO, 1.4f), sh(STO, 1.4f)); return; }
    round_(p.x, p.y, r, sh(TET, 1.15f), sh(TET, .85f));
    if (n - 1 == T_HIGH) round_(p.x, p.y, r * .55f, sh(TET, 1.35f), TET);
    round_(p.x, p.y, 6, SUN, SUN);
}
static void render_castle_plan(void)
{
    castle_colours(); castle_ground();
    plan_place();
    for (int i = 0; i < BW * BH; i++) big[i] = 0xf6f1ff;
    castle_land(0, 1);
    for (int x = 0; x <= GX; x++) top(x - .015f, 0, x + .015f, GY, 0, 0xd9caee);
    for (int y = 0; y <= GY; y++) top(0, y - .015f, GX, y + .015f, 0, 0xd9caee);
    for (int i = 0; i < ho.n; i++) draw_piece_plan(&ho.it[i]);
    for (int k = 0; k < 2; k++) for (int y = 0; y <= GY; y++) for (int x = 0; x <= GX; x++) for (int v = 0; v < 2; v++) if (cwall(v, x, y)) {
        float w = k ? .11f : .18f;
        if (v) top(x - w, y - w, x + w, y + 1 + w, 0, k ? STO : 0x5b5680); else top(x - w, y - w, x + 1 + w, y + w, 0, k ? STO : 0x5b5680);
    }
    for (int y = 1; y < GY; y++) for (int x = 1; x < GX; x++) node_plan(x, y);
}
static void plan_measure(int x0, int y0, int x1, int y1)    /* how wide and how deep, in blue */
{
    const SDL_Color blue = {47, 109, 244, 255};
    int a = VX + (int)(OX + x0 * T), b = VX + (int)(OX + x1 * T), c = VY + (int)(OY + y0 * T), d = VY + (int)(OY + y1 * T), w;
    char s[16];
    int across = a >= VX && b <= VX + VW && c > VY + 28, along = c >= VY && d <= VY + VH && a > VX + 34;      /* not over the drawing when it is large */
    if (!across) goto depth;
    box(scr, (SDL_Rect){a, VY + 16, b - a, 2}, 0x2f6df4); box(scr, (SDL_Rect){a, VY + 11, 2, 12}, 0x2f6df4); box(scr, (SDL_Rect){b - 2, VY + 11, 2, 12}, 0x2f6df4);
    snprintf(s, sizeof s, "%d m", x1 - x0); TTF_SizeUTF8(f13, s, &w, NULL);
    box(scr, (SDL_Rect){(a + b) / 2 - w / 2 - 4, VY + 8, w + 8, 18}, 0xf6f1ff); text(f13, s, (a + b) / 2, VY + 9, blue, 1, 0);
depth:
    if (!along) return;
    box(scr, (SDL_Rect){VX + 15, c, 2, d - c}, 0x2f6df4); box(scr, (SDL_Rect){VX + 10, c, 12, 2}, 0x2f6df4); box(scr, (SDL_Rect){VX + 10, d - 2, 12, 2}, 0x2f6df4);
    snprintf(s, sizeof s, "%d m", y1 - y0);
    box(scr, (SDL_Rect){VX + 2, (c + d) / 2 - 10, 30, 20}, 0xf6f1ff); text(f13, s, VX + 17, (c + d) / 2 - 8, blue, 1, 0);
}
static void castle_words(void)
{
    int x0 = 99, y0 = 99, x1 = -1, y1 = -1;
    for (int y = 1; y < GY; y++) for (int x = 1; x < GX; x++) if (arms(x, y)) { x0 = SDL_min(x0, x); x1 = SDL_max(x1, x); y0 = SDL_min(y0, y); y1 = SDL_max(y1, y); }
    if (x1 > x0 && y1 > y0) plan_measure(x0, y0, x1, y1);
}

static void render_model(int level)             /* level 2: closed, with the roof */
{
    static short s[MAXOBJ];
    if (castle()) { render_castle(); return; }
    turn_house(&vw, turn);
    model_place();
    sky(level == 2);
    cur = 0;
    top(-.4f, -.4f, vw.nx + .4f, vw.ny + .4f, 0, 0x8fdc6f);
    left(-.4f, vw.nx + .4f, vw.ny + .4f, -.25f, 0, 0x6fb653); right(vw.nx + .4f, -.4f, vw.ny + .4f, -.25f, 0, 0x5a9a43);
    nobj = 0;
    if (level) add_balconies();
    for (int l = 0; l < 2; l++) {
        int closed = level > l;
        if (l > level) break;
        if (closed) { make_roof(l); if (ho.shape[l] == DOME) add_domes(l); }
        for (int y = 0; y < vw.ny; y++) for (int x = 0; x < vw.nx; x++) {
            if (!vr(l, x, y)) continue;
            float z = base(l);
            if (closed) {
                add_closed(l, x, y);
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
        if (l == 2) {
            if (level < 2 || ho.shape[vr(1, x, y)] == DOME) continue;
            float z = base(vr(1, x, y)) + WH + SLAB;
            addo(p->x / 2.f, p->y / 2.f, z, (p->x + pw(p)) / 2.f, (p->y + pl(p)) / 2.f, z + tall[p->type] + 1, O_ITEM, 2, i, 0);
            continue;
        }
        if (l > level || (l == 0 && level > 0 && vr(0, x, y))) continue;            /* inside a closed floor */
        if (l == 1 && level == 2 && vr(1, x, y)) continue;
        if (l == 1 && !vr(1, x, y) && !vdeck(x, y)) continue;            /* on a terrace that is now a roof */
        if (KIND[p->type].flags & FLAT && l == 0) { if (!pass) { cur = ID(ID_ITEM, 0, i); draw_piece(p, 0); } continue; }
        if (!pass) continue;
        float z = base(l) + .006f, hi = tall[p->type];
        addo(p->x / 2.f, p->y / 2.f, z, (p->x + pw(p)) / 2.f, (p->y + pl(p)) / 2.f, z + hi, O_ITEM, l, i, 0);
    }
    if (level == 1) for (int i = 0; i < ho.n; i++) if (ISSTAIRS(vw.it[i].type) && vw.it[i].level == 0) {    /* the stairs come up through the floor */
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
    if (castle()) { render_castle_plan(); return; }
    plan_place();
    for (int i = 0; i < BW * BH; i++) big[i] = 0xf6f1ff;
    for (int x = 0; x <= GX; x++) top(x - .015f, 0, x + .015f, GY, 0, 0xd9caee);
    for (int y = 0; y <= GY; y++) top(0, y - .015f, GX, y + .015f, 0, 0xd9caee);
    if (l) for (int y = 0; y < GY; y++) for (int x = 0; x < GX; x++) if (room(0, x, y)) top(x, y, x + 1, y + 1, 0, (x + y) & 1 ? 0xe6dbf5 : 0xeae1f8);
    for (int y = 0; y < GY; y++) for (int x = 0; x < GX; x++) if (room(l, x, y)) floor_cell(x, y, 0, ho.cell[l][y][x]);
    for (int y = 0; y < GY; y++) for (int x = 0; x < GX; x++) if (balcony(x, y)) {
        if (!l) { if (!room(0, x, y)) for (int k = 0; k < 4; k++) top(x + k / 4.f, y + .03f, x + k / 4.f + .1f, y + .97f, 0, 0xe3d8f2); continue; }     /* it is above */
        boards(x, y, 0);
    }
    if (l) for (int i = 0; i < ho.n; i++) if (ISSTAIRS(ho.it[i].type) && !ho.it[i].level) draw_piece_plan(&ho.it[i]);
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
    if (l) for (int y = 0; y < GY; y++) for (int x = 0; x < GX; x++) if (balcony(x, y)) {
        const Uint32 c = 0x8b5cf0;
        #define OPENTO(a, b) (room(1, a, b) || deck(a, b))
        if (!OPENTO(x, y - 1)) { line_h(x, x + 1, y + .05f, .03f, c); line_h(x, x + 1, y + .17f, .03f, c); }
        if (!OPENTO(x, y + 1)) { line_h(x, x + 1, y + .95f, .03f, c); line_h(x, x + 1, y + .83f, .03f, c); }
        if (!OPENTO(x - 1, y)) { line_v(x + .05f, y, y + 1, .03f, c); line_v(x + .17f, y, y + 1, .03f, c); }
        if (!OPENTO(x + 1, y)) { line_v(x + .95f, y, y + 1, .03f, c); line_v(x + .83f, y, y + 1, .03f, c); }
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
    if (castle()) { castle_words(); return; }
    static const char *RN_[] = {"Stanza", "Soggiorno", "Camera", "Cucina", "Bagno", "Studio"};
    static struct { float u, v, score; } memo[GX * GY];
    static House seen;
    static float seen_t;
    static int seen_l;
    int same = seen_t == T && seen_l == l && !memcmp(&seen, &ho, sizeof ho), nth = 0;
    seen = ho; seen_t = T; seen_l = l;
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
        if (same) { bxx = memo[nth].u; byy = memo[nth].v; bs = memo[nth].score; }
        else for (float v = 0; v + hh <= GY; v += .25f) for (float u = 0; u + ww <= GX; u += .25f) {      /* the emptiest place in the room */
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
        memo[nth].u = bxx; memo[nth].v = byy; memo[nth++].score = bs;
        if (bs >= 50) { text(f13, s, VX + (int)(OX + (x + .5f) * T), VY + (int)(OY + (y + n / 2.f) * T) - 8, DARK, 1, 0); continue; }        /* very narrow room: only its size */
        int px = VX + (int)(OX + (bxx + ww / 2) * T), py = VY + (int)(OY + byy * T);
        text(f15, RN_[best], px, py - 1, DARK, 1, 0); text(f13, s, px, py + 16, DARK, 1, 0);
    }
    if (x1 < 0) return;
    plan_measure(x0, y0, x1 + 1, y1 + 1);
}

/* ---------------------------------------------------------------- changes */
static void remember(void)
{
    upos++;
    past[upos % UNDO] = ho;
    uhigh = upos;
    if (uhigh - ulow >= UNDO) ulow = uhigh - UNDO + 1;
    dirty = 1; saved = drafted = 0; changed_at = SDL_GetTicks();
}
static void step(int d)
{
    if (upos + d < ulow || upos + d > uhigh) return;
    upos += d; sel = -1;
    ho = past[upos % UNDO];
    dirty = 1; saved = !*name && upos == 0; drafted = 0; changed_at = SDL_GetTicks();
}
static void begin(void) { sel = -1; upos = ulow = uhigh = 0; past[0] = ho; dirty = 1; saved = 1; }
static void blank(int as_castle)
{
    memset(&ho, 0, sizeof ho);
    memcpy(ho.tag, as_castle ? CTAG : TAG, 8);
    if (as_castle) { ho.ext[0] = 255; ho.cflag = 7; }       /* an older Architetto does not know castles: with this colour it says no */
    else { ho.ext[0] = 1; ho.ext[1] = 3; }
    inhand = 0; *name = 0; lv = 0; turn = 0; zi[0] = zi[1] = 0;
    begin();
}
static void other_kind(void)                    /* after a house was opened instead of a castle, or the opposite */
{
    int c = castle();
    model = 0; tool = c ? CMURA : STANZA;
    tab[0] = c ? C_CBUILD : C_LIV; tab[1] = c ? C_PEOPLE : C_PLANT;
}

static int empty(void) { if (ho.n) return 0; for (int y = 0; y <= GY; y++) for (int x = 0; x < GX; x++) if (ho.h[0][y][x] || (y < GY && (ho.cell[0][y][x] || ho.v[0][y][x] || (castle() && ho.v[1][y][x])))) return 0; return 1; }
#define OLDNO 128                                /* added to a colour in the file: an older Architetto then says no */
static void frame(int m);
static int save(void)
{
    if (saved || (!*name && empty())) return 1;
    static SDL_Surface *s;
    Uint32 t = SDL_GetTicks();
    if (!*name) free_name(name, sizeof name, castle() ? "Castello" : "Casa", "png");
    static House copy;
    int z = zi[1];
    float x = vcx[1], y = vcy[1];
    ids = 0;
    frame(1);
    render_model(2);
    zi[1] = z; vcx[1] = x; vcy[1] = y;
    s = halve(s);
    copy = ho; copy.ext[0] ^= OLDNO;
    if (!save_work(s, name, &copy, sizeof copy, MARK)) { changed_at = SDL_GetTicks() + 20000; return 0; }
    printf("saved in %u ms\n", SDL_GetTicks() - t); fflush(stdout);
    saved = 1; fatto("casa"); bozza_via();
    return 1;
}
#define FULL "Non riesco a salvare: forse il disco è pieno"
static int unsaved(void) { return !saved && (*name || !empty()); }
static int draft(void)                          /* not in "I miei lavori": only for a power cut or when the time is over */
{
    static SDL_Surface *s;                      /* nobody sees the picture of a draft: a tiny one is quick to make */
    if (saved || drafted) return 1;
    drafted = 1;
    if (!unsaved()) { bozza_via(); return 1; }
    if (!s) s = SDL_CreateRGBSurfaceWithFormat(0, 8, 8, 32, SDL_PIXELFORMAT_ARGB8888);
    static House copy;
    copy = ho; copy.ext[0] ^= OLDNO;
    if (s && bozza_salva(s, name, &copy, sizeof copy, MARK)) return 1;
    drafted = 0; changed_at = SDL_GetTicks() + 20000;
    return 0;
}
/* before another building takes its place; returns 0 to stay here */
static int let_go(void)
{
    if (!unsaved()) { if (!saved) bozza_via(); return 1; }
    int a = chiedi_salva(castle() ? "Se salvi, ritrovi il castello in I miei lavori." : "Se salvi, ritrovi la casa in I miei lavori.");
    if (a == RESTA) return 0;
    if (a == SALVA) { if (save()) return 1; say(FULL); return 0; }
    bozza_via(); saved = 1;
    return 1;
}

static int bad_castle(const House *h)
{
    int bad = h->n > MAXIT || h->ctop >= NTOP || h->cstone >= NSTONE || h->croof >= NROOF || h->cflag >= NROOF || h->moat > 2;
    for (int y = 0; y <= GY; y++) for (int x = 0; x < GX; x++) bad |= h->h[0][y][x] > WALL || (h->h[0][y][x] && (!x || !y || x == GX - 1 || y == GY));
    for (int y = 0; y < GY; y++) for (int x = 0; x <= GX; x++) {
        int n = h->v[1][y][x];
        bad |= h->v[0][y][x] > WALL || (h->v[0][y][x] && (!x || !y || x == GX || y == GY - 1));
        bad |= n && (!x || !y || x == GX || !(n <= NTOP || (n >= GATE0 && n < GATE0 + NGATE) || n == BARE));
    }
    for (int i = 0; !bad && i < h->n; i++) { const Piece *p = &h->it[i]; bad = p->type >= NKIND || p->level || p->rot > 3 || p->x + pw(p) > 2 * GX || p->y + pl(p) > 2 * GY; }
    return bad;
}
static int read_house(const char *n, House *h)
{
    static House1 o;
    if (work_data(n, h, sizeof *h, MARK) && (!memcmp(h->tag, TAG, 8) || !memcmp(h->tag, CTAG, 8))) { h->ext[0] ^= OLDNO; return 1; }
    int c = 0, k = work_data(n, &o, sizeof o, MARK);
    if (k) c = !memcmp(o.tag, CTAG1, 8);
    if (!k || (!c && memcmp(o.tag, TAG1, 8))) {             /* made before there were balconies */
        memset(&o, 0, sizeof o);
        if (!work_data(n, o.cell, sizeof o - OLDPART, MARK)) return 0;
        for (int l = 0; l < 2; l++) o.shape[l] = o.roof[l] == 5 ? TERRACE : HIP;
    }
    const int dx = (GX - GX1) / 2, dy = (GY - GY1) / 2;
    memset(h, 0, sizeof *h);
    memcpy(h->tag, c ? CTAG : TAG, 8);
    #define SAME(f) memcpy(&h->f, &o.f, sizeof o.f);
    SAME(shape) SAME(dir) SAME(rail) SAME(ctop) SAME(cstone) SAME(croof) SAME(cflag) SAME(moat) SAME(ext) SAME(roof) SAME(n)
    for (int l = 0; l < 2; l++) {
        for (int y = 0; y < GY1; y++) for (int x = 0; x < GX1; x++) { h->cell[l][y + dy][x + dx] = o.cell[l][y][x]; h->paint[l][y + dy][x + dx] = o.paint[l][y][x]; if (!l) h->bal[y + dy][x + dx] = o.bal[y][x]; }
        for (int y = 0; y <= GY1; y++) for (int x = 0; x < GX1; x++) h->h[l][y + dy][x + dx] = o.h[l][y][x];
        for (int y = 0; y < GY1; y++) for (int x = 0; x <= GX1; x++) h->v[l][y + dy][x + dx] = o.v[l][y][x];
    }
    for (int i = 0; i < SDL_min(o.n, MAXIT); i++) { h->it[i] = o.it[i]; if (o.it[i].x > 2 * GX1 || o.it[i].y > 2 * GY1) return 0; h->it[i].x += 2 * dx; h->it[i].y += 2 * dy; }
    return 1;
}
static int load(const char *n)
{
    House h;
    int was = castle();
    if (!read_house(n, &h)) return 0;
    if (!memcmp(h.tag, CTAG, 8)) {
        if (bad_castle(&h)) return 0;
        ho = h; inhand = 0; lv = turn = 0;
        snprintf(name, sizeof name, "%s", n);
        begin();
        if (!was) other_kind();
        frame(0); frame(1);
        return 1;
    }
    int bad = h.n > MAXIT || h.ext[0] >= NCOL || h.ext[1] >= NCOL || h.roof[0] >= NROOF || h.roof[1] >= NROOF || h.shape[0] >= NSHAPE || h.shape[1] >= NSHAPE || h.dir[0] > 3 || h.dir[1] > 3 || h.rail >= NRAIL;
    for (int i = 0; i < 2 * GY * GX; i++) bad |= (&h.cell[0][0][0])[i] > NFLOOR || (&h.paint[0][0][0])[i] >= NCOL;
    for (int i = 0; i < 2 * (GY + 1) * GX; i++) bad |= (&h.h[0][0][0])[i] > WINDOW;
    for (int i = 0; i < 2 * GY * (GX + 1); i++) bad |= (&h.v[0][0][0])[i] > WINDOW;
    for (int i = 0; !bad && i < h.n; i++) { Piece *p = &h.it[i]; bad |= p->type >= NKIND || p->level > 2 || p->rot > 3 || (p->type < NKIND && !!(KIND[p->type].flags & ONROOF) != (p->level == 2)); if (!bad) bad |= p->x + pw(p) > 2 * GX || p->y + pl(p) > 2 * GY; }
    if (bad) return 0;
    ho = h; inhand = 0;
    snprintf(name, sizeof name, "%s", n);
    if (was) other_kind();
    lv = model ? 2 : 0; turn = 0;
    begin();
    frame(0); frame(1);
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
static int castle_fits(const Piece *p);
static int fits(const Piece *p)
{
    if (castle()) return castle_fits(p);
    int l = p->level, x0 = p->x, y0 = p->y, x1 = x0 + pw(p), y1 = y0 + pl(p), f = KIND[p->type].flags;
    if (x1 > 2 * GX || y1 > 2 * GY) return 0;
    if (!!(f & ONROOF) != (l == 2) || l > 2) return 0;
    if (f & OUT && (l || inside(p, 0, 0))) return 0;
    for (int y = y0 / 2; y <= (y1 - 1) / 2; y++) for (int x = x0 / 2; x <= (x1 - 1) / 2; x++) {
        if (l == 1 && !room(1, x, y) && !deck(x, y)) return 0;                      /* outside, upstairs: only on a balcony or terrace */
        if (l == 2 && roof_over(x, y) && ho.shape[roof_over(x, y) - 1] == DOME) return 0;             /* it would roll down */
        if (l == 2 && (!roof_over(x, y) || roof_over(x, y) != roof_over(x0 / 2, y0 / 2))) return 0;
        if (l == 0 && balcony(x, y) && !room(0, x, y) && tall[p->type] > WH) return 0;      /* a tree does not fit under a balcony */
    }
    if (ISSTAIRS(p->type) && (l || !inside(p, 0, 1))) return 0;
    if (l < 2) for (int y = y0 / 2; y <= (y1 - 1) / 2; y++) for (int x = x0 / 2; x <= (x1 - 1) / 2; x++) {     /* never through a wall */
        if (2 * x > x0 && ho.v[l][y][x]) return 0;
        if (2 * y > y0 && ho.h[l][y][x]) return 0;
        if (2 * x > x0 && l && room(1, x, y) != room(1, x - 1, y)) return 0;
        if (2 * y > y0 && l && room(1, x, y) != room(1, x, y - 1)) return 0;
    }
    for (int i = 0; i < ho.n; i++) {
        Piece *q = &ho.it[i];
        if (!(q->level == l || (l == 1 && ISSTAIRS(q->type))) || (KIND[q->type].flags & FLAT) != (f & FLAT)) continue;
        if (q->x < x1 && q->x + pw(q) > x0 && q->y < y1 && q->y + pl(q) > y0) return 0;
    }
    return 1;
}
static void loose_balconies(void)               /* a balcony stays only while it touches a room upstairs */
{
    Uint8 ok[GY][GX] = {{0}};
    for (int again = 1; again; ) {
        again = 0;
        for (int y = 0; y < GY; y++) for (int x = 0; x < GX; x++) {
            if (!ho.bal[y][x] || ok[y][x]) continue;
            #define HOLDS(a, b) (room(1, a, b) || (balcony(a, b) && ok[b][a]))
            if (HOLDS(x - 1, y) || HOLDS(x + 1, y) || HOLDS(x, y - 1) || HOLDS(x, y + 1)) ok[y][x] = again = 1;
        }
    }
    for (int y = 0; y < GY; y++) for (int x = 0; x < GX; x++) if (!ok[y][x]) ho.bal[y][x] = 0;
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
    loose_balconies();
    for (int i = ho.n - 1; i >= 0; i--) {
        Piece *p = &ho.it[i];
        int bad = KIND[p->type].flags & OUT && inside(p, 0, 0), r = roof_over(p->x / 2, p->y / 2);
        for (int y = p->y / 2; y <= (p->y + pl(p) - 1) / 2; y++) for (int x = p->x / 2; x <= (p->x + pw(p) - 1) / 2; x++) {
            bad |= p->level == 1 && !room(1, x, y) && !deck(x, y);
            bad |= p->level == 2 && (!r || roof_over(x, y) != r);
        }
        if (bad || (ISSTAIRS(p->type) && !inside(p, 0, 1))) remove_piece(i);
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
        if (l) ho.bal[y][x] = 0;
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
static void balcony_door(int x0, int y0, int x1, int y1)    /* a way out, if there is none */
{
    struct { Uint8 *e; float d; } best = {NULL, 1e9};
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        if (!balcony(x, y)) continue;
        Uint8 *e[4] = {&ho.h[1][y][x], &ho.v[1][y][x], &ho.h[1][y + 1][x], &ho.v[1][y][x + 1]};
        const int X[4] = {x, x - 1, x, x + 1}, Y[4] = {y - 1, y, y + 1, y};
        for (int k = 0; k < 4; k++) {
            if (!room(1, X[k], Y[k])) continue;
            if (*e[k] == DOOR || *e[k] == NONE) return;
            float d = fabsf(x - (x0 + x1) / 2.f) + fabsf(y - (y0 + y1) / 2.f) + (*e[k] == WINDOW ? .3f : 0);
            if (d < best.d) { best.e = e[k]; best.d = d; }
        }
    }
    if (best.e) *best.e = DOOR;
}
static void make_balcony(int l, int x0, int y0, int x1, int y1)
{
    int n = 0, up = 0;
    (void)l;
    for (int y = 0; y < GY; y++) for (int x = 0; x < GX; x++) up += room(1, x, y);
    if (!up) { say("Prima serve una stanza al piano 2"); return; }
    for (int i = 0; i < ho.n; i++) {
        Piece *p = &ho.it[i];
        if (p->level || tall[p->type] <= WH) continue;
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++)
            if (!room(0, x, y) && 2 * x < p->x + pw(p) && 2 * x + 2 > p->x && 2 * y < p->y + pl(p) && 2 * y + 2 > p->y) { char s[90]; snprintf(s, sizeof s, "Qui sotto è troppo alto: %s", KIND[p->type].name); say(s); return; }
    }
    House was = ho;
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) if (!room(1, x, y)) ho.bal[y][x] = 1;
    tidy();
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) n += ho.bal[y][x] && !was.bal[y][x];
    if (!n) { ho = was; say("Il balcone va accanto a una stanza"); return; }
    balcony_door(x0, y0, x1, y1);
    remember();
}
static void erase_balcony(int x, int y)
{
    if (!balcony(x, y)) return;
    ho.bal[y][x] = 0;
    Uint8 st[GX * GY * 4];
    int n = 0;
    st[n++] = (Uint8)(y * GX + x);
    while (n) {
        int c = st[--n], u = c % GX, v = c / GX;
        for (int k = 0; k < 4; k++) { int a = u + (k == 0) - (k == 1), b = v + (k == 2) - (k == 3); if (balcony(a, b)) { ho.bal[b][a] = 0; st[n++] = (Uint8)(b * GX + a); } }
    }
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
static int in_view(void) { return (mx > VX + 96 || my < VY + VH - 48 || down) && mx >= VX && my >= VY && mx < VX + VW && my < VY + VH; }
static int level_now(void) { return castle() ? 0 : tool == GIARDINO && lv == 2 ? 0 : SDL_min(lv, 1); }
static void ground(int l, float *x, float *y)               /* metres on the floor of a level, not turned */
{
    float px = mx - VX + .5f, py = my - VY + .5f;
    if (!model) { plan_place(); *x = (px - OX) / T; *y = (py - OY) / T; return; }
    model_place();
    int nx = turn & 1 ? GY : GX, ny = turn & 1 ? GX : GY;
    float a = (px - OX) / (T / 2), b = (py - OY + base(l) * T * .62f) / (T / 4), u = (a + b) / 2, v = (b - a) / 2;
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
static int one_slope(const Piece *q)            /* solar panels do not bend over the top of a roof */
{
    int l = vr(1, q->x / 2, q->y / 2), x = q->x, y = q->y;
    float gx = rr[l][y][x + 1] - rr[l][y][x], gy = rr[l][y + 1][x] - rr[l][y][x];
    for (int j = 0; j <= pl(q); j++) for (int i = 0; i <= pw(q); i++) if (fabsf(rr[l][y + j][x + i] - rr[l][y][x] - i * gx - j * gy) > .02f) return 0;
    return 1;
}
static Piece on_roof(Piece p)                   /* the place on the roofs closest to the pointer; level 3: none */
{
    Piece best = p;
    float d = 45 * 45;
    p.level = 2; best.level = 3;
    model_place();
    for (int y = 0; y + pl(&p) <= 2 * GY; y++) for (int x = 0; x + pw(&p) <= 2 * GX; x++) {
        p.x = (Uint8)x; p.y = (Uint8)y;
        if (!fits(&p)) continue;
        Piece q = turned(p, turn);
        if (KIND[p.type].flags & SLOPE && !one_slope(&q)) continue;
        P2 c = at3(q.x / 2.f + pw(&q) / 4.f, q.y / 2.f + pl(&q) / 4.f, roof_low(q));
        float u = c.x / 2 + VX - mx, v = c.y / 2 + VY - my, e = u * u + v * v - (q.x + q.y) * 9;       /* the front of the roof wins over its hidden back */
        if (e < d) { d = e; best = p; }
    }
    return best;
}
static Piece candidate(void)                    /* the piece in hand, at the pointer */
{
    Piece p = holding ? held : (Piece){(Uint8)(tool == GIARDINO ? gkind : kind), (Uint8)level_now(), 0, 0, (Uint8)rot};
    int f = KIND[p.type].flags, up = !castle() && model && lv == 2 && !(f & OUT);        /* seen from outside: first the balconies, then the garden */
    if (f & ONROOF) return on_roof(p);
    if (f & OUT && model) p.level = 0;
    if (up) p.level = 1;
    for (;;) {
        float x, y;
        ground(p.level, &x, &y);
        p.x = (Uint8)SDL_clamp((int)lroundf(2 * x - pw(&p) / 2.f), 0, 2 * GX - pw(&p));
        p.y = (Uint8)SDL_clamp((int)lroundf(2 * y - pl(&p) / 2.f), 0, 2 * GY - pl(&p));
        if (!up) return p;
        int cx = (int)floorf(x), cy = (int)floorf(y);
        if (deck(cx, cy)) return p;
        up = 0; p.level = 0;
    }
}
static int height_code(const Piece *p) { return p->level < 2 ? p->level : 1 + SDL_max(1, roof_over(p->x / 2, p->y / 2)); }     /* for outline() */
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
static void place(Piece p);
static int pan, pan_x, pan_y, panned;            /* the land is being dragged: 1 with the left button, 2 with the right one */
static float pan_gx, pan_gy;
/* ---------------------------------------------------------------- moving the view */
static void keep_view(int m) { vcx[m] = SDL_clamp(vcx[m], 1.f, GX - 1.f); vcy[m] = SDL_clamp(vcy[m], 1.f, GY - 1.f); }
static void frame(int m)                        /* as large as the whole work fits, seen from the middle of it */
{
    float x0 = GX, y0 = GY, x1 = 0, y1 = 0, hi = 0;
    #define REACH(a, b, c, d) { x0 = SDL_min(x0, a); y0 = SDL_min(y0, b); x1 = SDL_max(x1, c); y1 = SDL_max(y1, d); }
    for (int y = 0; y < GY; y++) for (int x = 0; x < GX; x++) {
        if (ho.cell[0][y][x] || ho.bal[y][x]) { REACH(x, y, x + 1, y + 1) hi = SDL_max(hi, ho.cell[1][y][x] ? 5.f : 3.2f); }
        if (castle() && x && y && node_at(x, y)) { REACH(x - 1, y - 1, x + 1, y + 1) hi = 4.8f; }
    }
    for (int i = 0; i < ho.n; i++) { Piece *p = &ho.it[i]; REACH(p->x / 2.f, p->y / 2.f, (p->x + pw(p)) / 2.f, (p->y + pl(p)) / 2.f) hi = SDL_max(hi, tall[p->type]); }
    zi[m] = 0; vcx[m] = GX / 2.f; vcy[m] = GY / 2.f;
    if (x1 <= x0) return;
    vcx[m] = (x0 + x1) / 2; vcy[m] = (y0 + y1) / 2;
    for (zi[m] = m ? 3 : 2; zi[m]; zi[m]--) {
        if (!m) { plan_place(); if ((x1 - x0) * T < VW - 84 && (y1 - y0) * T < VH - 84) return; continue; }
        float a0 = 1e9, b0 = 1e9, a1 = -1e9, b1 = -1e9;
        model_place();
        for (int k = 0; k < 8; k++) { float u = k & 1 ? x0 : x1, v = k & 2 ? y0 : y1; turn_point(&u, &v, turn); P2 p = at3(u, v, k & 4 ? hi : 0); a0 = SDL_min(a0, p.x / 2); a1 = SDL_max(a1, p.x / 2); b0 = SDL_min(b0, p.y / 2); b1 = SDL_max(b1, p.y / 2); }
        if (a1 - a0 > VW - 16 || b1 - b0 > VH - 16) continue;
        float u = vcx[m], v = vcy[m], a = (a0 + a1 - VW) / 2 / T, b = (b0 + b1 - VH) / T;
        turn_point(&u, &v, turn); u += a + b; v += b - a; unturn_point(&u, &v, turn);
        vcx[m] = u; vcy[m] = v;
        return;
    }
}
static void zoom_by(int d, int at_pointer)
{
    int m = model, n = SDL_clamp(zi[m] + d, 0, NZOOM - 1);
    float x, y, x2, y2;
    if (n == zi[m]) return;
    if (!at_pointer) { int px = mx, py = my; mx = VX + VW / 2; my = VY + VH / 2; ground(0, &x, &y); mx = px; my = py; if (zi[m]) { x = vcx[m]; y = vcy[m]; } else { frame(m); x = vcx[m]; y = vcy[m]; } zi[m] = n; vcx[m] = x; vcy[m] = y; }
    else { ground(0, &x, &y); if (!zi[m]) { vcx[m] = GX / 2.f; vcy[m] = GY / 2.f; } zi[m] = n; ground(0, &x2, &y2); vcx[m] += x - x2; vcy[m] += y - y2; }
    keep_view(m);
    dirty = 1;
}
static void pan_start(int how) { pan = how; pan_x = mx; pan_y = my; panned = 0; ground(0, &pan_gx, &pan_gy); }
static void pan_move(void)
{
    float x, y;
    if (hypot(mx - pan_x, my - pan_y) > 6) panned = 1;
    if (!panned || !zi[model]) return;
    ground(0, &x, &y);
    vcx[model] += pan_gx - x; vcy[model] += pan_gy - y;
    keep_view(model);
    dirty = 1;
}
static void pan_key(int dx, int dy)
{
    float x = 0, y = 0, a, b;
    int px = mx, py = my;
    if (!zi[model]) return;
    mx = my = 300; ground(0, &x, &y); mx += dx * 60; my += dy * 40; ground(0, &a, &b); mx = px; my = py;
    vcx[model] += a - x; vcy[model] += b - y;
    keep_view(model);
    dirty = 1;
}
/* ---------------------------------------------------------------- building the castle */
static int touches(const Piece *p, float x0, float y0, float x1, float y1) { return p->x / 2.f < x1 - .06f && (p->x + pw(p)) / 2.f > x0 + .06f && p->y / 2.f < y1 - .06f && (p->y + pl(p)) / 2.f > y0 + .06f; }
static int on_walls(const Piece *p)
{
    for (int y = 0; y <= GY; y++) for (int x = 0; x <= GX; x++) {
        if (cwall(0, x, y) && touches(p, x, y - .25f, x + 1, y + .25f)) return 1;
        if (cwall(1, x, y) && touches(p, x - .25f, y, x + .25f, y + 1)) return 1;
        if (x && y && x < GX && y < GY) {
            int n = node_at(x, y), v = cwall(1, x, y);
            float w = n >= GATE0 && n < BARE ? v ? .38f : .55f : TR, l = n >= GATE0 && n < BARE ? v ? .55f : .38f : TR;
            if (n && n != BARE && touches(p, x - w, y - l, x + w, y + l)) return 1;
        }
    }
    return 0;
}
static int castle_fits(const Piece *p)          /* castle_ground() first */
{
    int x1 = p->x + pw(p), y1 = p->y + pl(p), f = KIND[p->type].flags;
    float r[4];
    if (p->level || x1 > 2 * GX || y1 > 2 * GY || f & ONROOF) return 0;
    for (int y = p->y / 2; y <= (y1 - 1) / 2; y++) for (int x = p->x / 2; x <= (x1 - 1) / 2; x++) if (!wet[y][x] != !(f & WET)) return 0;
    if (f & WET) for (int y = 1; y < GY; y++) for (int x = 1; x < GX; x++) for (int s = 0; s < 2; s++) if (bridge(x, y, s, r) && touches(p, r[0], r[1], r[2], r[3])) return 0;
    if (on_walls(p)) return 0;
    for (int i = 0; i < ho.n; i++) { Piece *q = &ho.it[i]; if (q->x < x1 && q->x + pw(q) > p->x && q->y < y1 && q->y + pl(q) > p->y) return 0; }
    return 1;
}
static void castle_done(void)                   /* after the walls or the moat changed */
{
    int gone = 0;
    for (int y = 1; y < GY; y++) for (int x = 1; x < GX; x++) {
        int a = arms(x, y), n = NODE(x, y);
        if ((n >= GATE0 && n < BARE && a != 3 && a != 12) || (n == BARE && (!a || a == 3 || a == 12))) NODE(x, y) = AUTO;
    }
    castle_ground();
    for (int i = ho.n - 1; i >= 0; i--) {
        Piece p = ho.it[i];
        memmove(ho.it + i, ho.it + i + 1, (size_t)(ho.n - i - 1) * sizeof p); ho.n--;
        if (!castle_fits(&p)) { gone++; continue; }
        memmove(ho.it + i + 1, ho.it + i, (size_t)(ho.n - i) * sizeof p); ho.it[i] = p; ho.n++;
    }
    if (gone) say(gone == 1 ? "Ho tolto una cosa che non ci stava più" : "Ho tolto le cose che non ci stavano più");
    if (memcmp(&ho, &past[upos % UNDO], sizeof ho)) remember();
}
static void wall_drag(float x, float y, int *r)     /* from where the button went down: one straight wall, or all four */
{
    r[0] = SDL_clamp((int)lroundf(down ? dx0 : x), 1, GX - 1); r[1] = SDL_clamp((int)lroundf(down ? dy0 : y), 1, GY - 1); r[2] = SDL_clamp((int)lroundf(x), 1, GX - 1); r[3] = SDL_clamp((int)lroundf(y), 1, GY - 1);
    for (int i = 0; i < 2; i++) if (r[i] > r[i + 2]) { int q = r[i]; r[i] = r[i + 2]; r[i + 2] = q; }
}
static void make_walls(const int *r)
{
    for (int x = r[0]; x < r[2]; x++) ho.h[0][r[1]][x] = ho.h[0][r[3]][x] = WALL;
    for (int y = r[1]; y < r[3]; y++) ho.v[0][y][r[0]] = ho.v[0][y][r[2]] = WALL;
    castle_done();
}
/* the crossing the pointer means. In the model a tower can be clicked anywhere on it */
static int node_here(int *nx, int *ny)
{
    float x, y, best = model ? 26 : .5f;
    int ok = 0;
    if (!model) ground(0, &x, &y); else model_place();
    for (int j = 1; j < GY; j++) for (int i = 1; i < GX; i++) {
        float d = 1e9;
        if (!model) d = hypotf(x - i, y - j);
        else {
            float a = i, b = j, hi = arms(i, j) || node_at(i, j) ? node_at(i, j) ? 3.1f : 1.4f : 0;
            turn_point(&a, &b, turn);
            for (float z = 0; z <= hi; z += .55f) { P2 p = at3(a, b, z); d = SDL_min(d, hypotf(p.x / 2 + VX - mx, p.y / 2 + VY - my)); }
            if (hi > 0) d *= .8f;
            d -= (a + b) * .15f;                /* the one in front */
        }
        if (d < best) { best = d; *nx = i; *ny = j; ok = 1; }
    }
    return ok;
}
static const char *put_node(int x, int y, int n)    /* NULL, or why not */
{
    int a = arms(x, y), was = NODE(x, y);
    if (n >= GATE0 && a != 3 && a != 12) return a ? "La porta va dove il muro è dritto" : "La porta va su un muro";
    if (!a) for (int k = 0; k < 4; k++) if (wet[y - (k & 1)][x - (k >> 1)]) return "Qui c'è il fossato";
    NODE(x, y) = (Uint8)n;
    for (int i = 0; i < ho.n; i++) if (on_walls(&ho.it[i])) { NODE(x, y) = (Uint8)was; return "Qui non c'è posto"; }
    return NULL;
}
/* one straight wall, up to the next towers or gates: its two ends */
static int wall_here(int *r)
{
    float x, y;
    int v, i, j;
    ground(0, &x, &y);
    if (model) { Uint32 q = what_is_here(); if (q >> 24 != ID_H && q >> 24 != ID_V) return 0; v = q >> 24 == ID_V; i = (q & 0xffff) % (GX + 1); j = (q & 0xffff) / (GX + 1); }
    else if (!nearest(x, y, 0, .3f, &v, &i, &j)) return 0;
    r[0] = r[2] = i; r[1] = r[3] = j;
    while (!node_at(r[0], r[1]) && cwall(v, r[0] - !v, r[1] - v)) { r[0] -= !v; r[1] -= v; }
    do { r[2] += !v; r[3] += v; } while (!node_at(r[2], r[3]) && cwall(v, r[2], r[3]));
    return 1;
}
static int node_to_erase(int *x, int *y)        /* a gate or a tower right under the pointer */
{
    if (model) { Uint32 q = what_is_here(); if (q >> 24 != ID_NODE) return 0; *x = (q & 0xffff) % (GX + 1); *y = (q & 0xffff) / (GX + 1); return 1; }
    float a, b;
    ground(0, &a, &b);
    return node_here(x, y) && node_at(*x, *y) && node_at(*x, *y) != BARE && hypotf(a - *x, b - *y) < .45f;
}
static void castle_click(void)
{
    int x, y, r[4], i;
    const char *no = NULL;
    switch (moving() ? SPOSTA : tool) {
    case CMURA: down = 1; ground(0, &dx0, &dy0); break;
    case CTORRI: case CPORTE:
        if (!node_here(&x, &y)) { if (tool == CPORTE) say("Clicca su un muro"); break; }
        castle_ground();
        if (tool == CTORRI && NODE(x, y) >= GATE0 && NODE(x, y) < BARE) no = "Qui c'è una porta"; else no = put_node(x, y, tool == CTORRI ? 1 + ctower : GATE0 + cgate);
        if (no) say(no); else if (memcmp(&ho, &past[upos % UNDO], sizeof ho)) castle_done();
        break;
    case CFOSSATO: say("Scegli il fossato qui a destra"); break;
    case COLORE: say("Scegli i colori qui a destra"); break;
    case MOBILI: case GIARDINO: place(candidate()); break;
    case SPOSTA:
        i = piece_here();
        if (i < 0 && zi[model]) pan_start(1);
        else if (i < 0 && sel < 0) say(tool == SPOSTA ? "Clicca su un edificio o un personaggio" : "Premi Scegli per prendere una cosa");
        sel = grab = i;
        if (i >= 0) { down = 1; gx = mx; gy = my; }
        break;
    case GOMMA:
        if ((i = piece_here()) >= 0) { remove_piece(i); remember(); break; }
        if (node_to_erase(&x, &y)) { int a = arms(x, y); NODE(x, y) = !a || a == 3 || a == 12 ? AUTO : BARE; castle_done(); break; }
        if (wall_here(r)) {
            for (x = r[0]; x < r[2]; x++) ho.h[0][r[1]][x] = 0;
            for (y = r[1]; y < r[3]; y++) ho.v[0][y][r[0]] = 0;
            castle_done();
        }
        break;
    }
}

/* small pictures with a clear background: first wipe a part of the drawing area, draw, then cut out what is there */
#define KEY 0x010203
static SDL_Rect wiped;
static void wipe(int x0, int y0, int x1, int y1)
{
    x0 = SDL_max(x0, 0); y0 = SDL_max(y0, 0); x1 = SDL_min(x1, VW); y1 = SDL_min(y1, VH);
    wiped = (SDL_Rect){x0, y0, x1 - x0, y1 - y0};
    for (int y = 2 * y0; y < 2 * y1; y++) for (int x = 2 * x0; x < 2 * x1; x++) big[y * BW + x] = KEY;
}
static SDL_Surface *cut_out(int *ax, int *ay)
{
    int x0 = VW, y0 = VH, x1 = 0, y1 = 0;
    for (int y = wiped.y; y < wiped.y + wiped.h; y++) for (int x = wiped.x; x < wiped.x + wiped.w; x++) {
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
static SDL_Surface *picture(int type, int r, int flat, float t, int *ax, int *ay)
{
    Piece p = {(Uint8)type, 0, 0, 0, (Uint8)r};
    float w = pw(&p) / 2.f, l = pl(&p) / 2.f;
    iso = !flat; T = t; OX = flat ? 24 : VW / 2 - (w - l) * T / 4; OY = flat ? 24 : VH - 24 - (w + l) * T / 4;
    if (flat) wipe((int)OX - 12, (int)OY - 12, (int)(OX + w * T) + 12, (int)(OY + l * T) + 12);
    else wipe((int)(OX - l * T / 2) - 30, (int)(OY - tall[type] * T * .62f) - 30, (int)(OX + w * T / 2) + 30, (int)(OY + (w + l) * T / 4) + 12);
    if (flat) draw_piece_plan(&p); else draw_piece(&p, 0);
    return cut_out(ax, ay);
}
static SDL_Surface *roof_pic(int shape, int colour, int dir)       /* a little house with this roof */
{
    static SDL_Surface *s[NSHAPE];
    static int key[NSHAPE];
    static short list[MAXOBJ];
    int k = 1 + colour * 4 + dir, t = turn;
    if (key[shape] == k) return s[shape];
    static House was;
    was = ho;
    ho.shape[0] = (Uint8)shape; ho.roof[0] = (Uint8)colour; ho.dir[0] = (Uint8)dir; ho.ext[0] = 1; ho.rail = 0; turn = 0;
    memset(&vw, 0, sizeof vw);
    vw.nx = 4; vw.ny = 3;
    for (int y = 0; y < 3; y++) for (int x = 0; x < 4; x++) vw.cell[0][y][x] = 1;
    for (int x = 0; x < 4; x++) vw.h[0][3][x] = x == 1 ? DOOR : WALL;
    for (int y = 0; y < 3; y++) vw.v[0][y][4] = y == 1 ? WINDOW : WALL;
    make_roof(0);
    iso = 1; T = 19; OX = VW / 2; OY = 200;
    wipe((int)OX - 90, 90, (int)OX + 90, 260);
    nobj = 0;
    if (shape == DOME) add_domes(0);
    for (int y = 0; y < 3; y++) for (int x = 0; x < 4; x++) add_closed(0, x, y);
    order(obj, nobj, list);
    for (int i = 0; i < nobj; i++) draw_obj(&obj[list[i]]);
    if (s[shape]) SDL_FreeSurface(s[shape]);
    s[shape] = cut_out(NULL, NULL); key[shape] = k;
    ho = was; turn = t;                         /* back to the real house */
    turn_house(&vw, turn); make_roof(0); make_roof(1);
    return s[shape];
}

static SDL_Surface *rail_pic(int kind)
{
    static SDL_Surface *s[NRAIL];
    if (s[kind]) return s[kind];
    iso = 1; T = 40; OX = VW / 2; OY = 200;
    wipe((int)OX - 20, 150, (int)OX + 80, 260);
    railing(0, kind, 0, 0, 0, 0); railing(0, kind, 1, 0, 0, 0);
    return s[kind] = cut_out(NULL, NULL);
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
    text(h > 34 && w > 80 ? f18 : f15, t, x + w / 2, y + h / 2 - (h > 34 && w > 80 ? 11 : 9), on ? DARK : WHITE, 1, 0);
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
    static int colours;
    int now = ho.cstone + ho.croof * 16 + ho.cflag * 256;
    if (castle() && now != colours) { colours = now; sprite_key = -1; for (int i = 0; i < NKIND; i++) if (KIND[i].cat >= C_CBUILD) for (int j = 0; j < 4; j++) { SDL_FreeSurface(s[i][j]); s[i][j] = NULL; } }
    castle_colours();
    if (!s[k][r]) { float w = (KIND[k].w + KIND[k].l) / 2.f; SDL_Surface *b = picture(k, r, 0, SDL_min(90, SDL_min(160 / w, 56 / (w / 4 + tall[k] * .62f))), NULL, NULL); s[k][r] = smaller(b, 80, 56); SDL_FreeSurface(b); }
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
/* little pictures for the castle tools, made again when the colours change */
enum { CP_WALL, CP_MOAT = 1, CP_NOMOAT, CP_LAVA, CP_TOWER = 4, CP_GATE = 12, CP_PAIR = 16, CP_KEEP = 24, CP_CAMP, NCP };
static SDL_Surface *castle_pic(int k, int w, int h)
{
    static SDL_Surface *s[NCP];
    static int key_[NCP], colours;
    int now = 1 + ho.cstone + ho.croof * 16 + ho.cflag * 256;
    castle_colours();
    if (now != colours) { for (int i = 0; i < NCP; i++) key_[i] = 0; colours = now; sprite_key = -1; }
    if (key_[k] == w) return s[k];
    if (k >= CP_PAIR && k < CP_PAIR + NPAIR) { const Uint8 *p = PAIR[k - CP_PAIR]; STO = STONES[p[0]]; TET = ROO[p[1]]; FLG = ROO[p[2]]; }
    iso = 1; T = 50; OX = VW / 2; OY = 260;
    wipe(60, 0, 530, 400);
    if (k == CP_WALL) wall_part(0, -1, -.25f, 1, .25f);
    else if (k < CP_TOWER) { top(-1, -1, 1, 1, 0, k == CP_LAVA ? 0x7a5a4a : 0xd8c39a); top(-.85f, -.85f, .85f, .85f, 0, k == CP_LAVA ? 0xff7a2b : k == CP_MOAT ? 0x5fc8f5 : 0x8fdc6f); if (k != CP_NOMOAT) { top(-.5f, -.2f, .1f, -.1f, 0, k == CP_LAVA ? 0xffd45c : 0xb9eafd); top(0, .3f, .5f, .4f, 0, k == CP_LAVA ? 0xffd45c : 0xb9eafd); } }
    else if (k < CP_GATE) tower(0, 0, k - CP_TOWER);
    else if (k < CP_PAIR) { gate(0, 0, 0, k - CP_GATE); }
    else if (k < CP_KEEP) tower(0, 0, T_CONE);
    else for (int i = 0; i < NKIND; i++) if (KIND[i].make == (k == CP_KEEP ? palazzo : cavaliere)) { draw_piece(&(Piece){(Uint8)i, 0, 0, 0, 0}, 0); break; }
    if (s[k]) SDL_FreeSurface(s[k]);
    SDL_Surface *b = cut_out(NULL, NULL);
    s[k] = smaller(b, w, h); key_[k] = w;
    SDL_FreeSurface(b);
    castle_colours();
    return s[k];
}
static SDL_Surface *tool_pic(int t)
{
    if (!castle() || t == SPOSTA || t == GOMMA || t == COLORE) return icon[t];
    return castle_pic(t == CMURA ? CP_WALL : t == CTORRI ? CP_TOWER : t == CPORTE ? CP_GATE : t == CFOSSATO ? CP_MOAT : t == MOBILI ? CP_KEEP : CP_CAMP, 44, 27);
}
static const char *tool_name(int t) { return castle() && t == MOBILI ? "Edifici" : castle() && t == GIARDINO ? "Fuori" : TOOL[t]; }
static void pic_card(int x, int y, int h, SDL_Surface *s, const char *t, int on, int k, int arg)
{
    rbox(x, y, 96, h, 12, on ? SUN : is_hover() ? MAUVE : PLUM);
    put(s, scr, x + 48 - s->w / 2, y + (h - 18) / 2 - s->h / 2 + 1);
    text(f13, t, x + 48, y + h - 19, on ? DARK : WHITE, 1, 94);
    add(k, arg, (SDL_Rect){x, y, 96, h});
}
static void castle_panel(void)
{
    int x = 696;
    if (tool == CMURA) { words("Trascina per fare un muro.", x + 48, VY, 96); words("Di traverso fai le mura tutto intorno.", x + 48, VY + 66, 96); words("Le torri nascono da sole negli angoli.", x + 48, VY + 150, 96); }
    if (tool == CTORRI) {
        for (int i = 0; i < NTOP; i++) pic_card(x, VY + i * 56, 53, castle_pic(CP_TOWER + i, 60, 34), TOP[i], i == ctower, K_TOP, i);
        pill(x, VY + 338, 96, 30, "Tutte così", 0, K_ALLTOP, 0, 0x2f6df4);
        words("o clicca una", x + 48, VY + 372, 110);
    }
    if (tool == CPORTE) { for (int i = 0; i < NGATE; i++) pic_card(x, VY + i * 88, 84, castle_pic(CP_GATE + i, 84, 60), GATES[i], i == cgate, K_GATEK, i); words("Clicca su un muro dritto.", x + 48, VY + 272, 96); }
    if (tool == CFOSSATO) {
        static const char *M[3] = {"Niente", "Acqua", "Lava"};
        for (int i = 0; i < 3; i++) pic_card(x, VY + i * 78, 74, castle_pic(i == 0 ? CP_NOMOAT : i == 1 ? CP_MOAT : CP_LAVA, 84, 48), M[i], i == ho.moat, K_MOAT, i);
        words("Gira intorno alle mura chiuse. Il ponte arriva con la porta.", x + 48, VY + 244, 96);
    }
    if (tool == COLORE) {
        for (int i = 0; i < NPAIR; i++) {
            int a = x + i % 2 * 50, b = VY + i / 2 * 62, on = ho.cstone == PAIR[i][0] && ho.croof == PAIR[i][1] && ho.cflag == PAIR[i][2];
            SDL_Surface *s = castle_pic(CP_PAIR + i, 40, 50);
            rbox(a, b, 46, 58, 12, on ? SUN : is_hover() ? MAUVE : PLUM);
            put(s, scr, a + 23 - s->w / 2, b + 29 - s->h / 2);
            add(K_PAIR, i, (SDL_Rect){a, b, 48, 60});
        }
        static const char *P_[3] = {"Pietre", "Tetti", "Bandiere"};
        for (int i = 0; i < 3; i++) pill(x, VY + 190 + i * 27, 96, 24, P_[i], i == cpart, K_PART, i, PLUM);
        int now = cpart == 0 ? ho.cstone : cpart == 1 ? ho.croof : ho.cflag;
        for (int i = 0; i < 12; i++) {
            int cx = x + 16 + i % 3 * 32, cy = VY + 288 + i / 3 * 32;
            if (i == now) { disc(scr, cx - .5, cy - .5, 15, SUN); disc(scr, cx - .5, cy - .5, 13, NIGHT); }
            else if (is_hover()) disc(scr, cx - .5, cy - .5, 14, 0xffffff);
            disc(scr, cx - .5, cy - .5, 11, cpart ? ROO[i] : STONES[i]);
            add(K_CCOL, i, (SDL_Rect){cx - 16, cy - 16, 32, 32});
        }
    }
}
static void panel(void)                         /* right side: what the tool needs */
{
    int x = 696;
    if (tool == MOBILI || tool == GIARDINO || (tool == SPOSTA && (sel >= 0 || holding))) {
        Piece *p = holding ? &held : sel >= 0 && !inhand ? &ho.it[sel] : NULL;
        int menu = tool != SPOSTA, k = p ? p->type : inhand ? (tool == GIARDINO ? gkind : kind) : -1, r = p ? p->rot : rot;
        if (k >= 0) {
            rbox(x, VY, 96, 92, 12, PLUM);
            SDL_Surface *s = small_pic(k, (r + (model ? turn : 0)) & 3);     /* as it will stand in the house */
            put(s, scr, x + 48 - s->w / 2, VY + 36 - s->h / 2);
            text(f13, KIND[k].name, x + 48, VY + 71, WHITE, 1, 92);
            if (!holding) spin_buttons(x, VY + 102);
        }
        int y = k < 0 ? VY : VY + 162;
        if (menu) { pill(x, y, 96, 40, "Scegli", 0, K_MORE, 0, k < 0 ? 0x2f6df4 : PLUM); y += 52; }
        words(inhand ? "Clicca dove vuoi metterlo." : k < 0 ? "Prendi una cosa dal menu." : menu ? "Giralo o trascinalo. Per un altro premi Scegli." : "Giralo con le frecce o trascinalo.", x + 48, y, 96);
        return;
    }
    if (castle()) { if (tool == SPOSTA) words(HELP[SPOSTA], x + 48, VY, 96); else if (tool == GOMMA) words("Clicca su un muro, una torre o una cosa per toglierla.", x + 48, VY, 96); else castle_panel(); return; }
    if (tool == TETTO) {
        int two = has_roof(0) && has_roof(1), y = VY;
        if (!has_roof(rsel)) rsel = !rsel;
        if (!has_roof(rsel)) { words("Prima disegna la casa nella Pianta.", x + 48, y, 96); return; }
        if (two) { pill(x, y, 46, 30, "Giù", !rsel, K_WHICH, 0, PLUM); pill(x + 50, y, 46, 30, "Su", rsel, K_WHICH, 1, PLUM); y += 35; }
        rbox(x, y, 96, 78, 12, is_hover() ? MAUVE : PLUM);
        SDL_Surface *s = roof_pic(ho.shape[rsel], ho.roof[rsel], ho.dir[rsel]);
        put(s, scr, x + 48 - s->w / 2, y + 30 - s->h / 2);
        text(f13, SHAPE[ho.shape[rsel]], x + 48, y + 59, WHITE, 1, 92);
        add(K_MORE, 0, (SDL_Rect){x, y, 96, 78});
        y += 82;
        for (int i = 0; i < NROOF; i++) {
            int cx = x + 16 + i % 3 * 32, cy = y + 17 + i / 3 * 34;
            if (i == ho.roof[rsel]) { disc(scr, cx - .5, cy - .5, 16, SUN); disc(scr, cx - .5, cy - .5, 14, NIGHT); }
            else if (is_hover()) disc(scr, cx - .5, cy - .5, 15, 0xffffff);
            disc(scr, cx - .5, cy - .5, 12, ROO[i]);
            add(K_ROOF, i, (SDL_Rect){cx - 16, cy - 17, 32, 34});
        }
        y += 142;
        if (TURNROOF(ho.shape[rsel])) spin_buttons(x, y);
        pill(x, VY + VH - 92, 96, 34, "Aggiungi", 0, K_ONROOF, 0, 0x2f6df4);
        words("camini, antenne e altro", x + 48, VY + VH - 54, 96);
        return;
    }
    if (tool == BALCONE) {
        words("Ringhiera", x + 48, VY, 96);
        for (int i = 0; i < NRAIL; i++) {
            int y = VY + 22 + i * 62;
            rbox(x, y, 96, 58, 12, i == ho.rail ? SUN : is_hover() ? MAUVE : PLUM);
            SDL_Surface *s = rail_pic(i);
            put(s, scr, x + 48 - s->w / 2, y + 19 - s->h / 2);
            text(f13, RAIL[i], x + 48, y + 39, i == ho.rail ? DARK : WHITE, 1, 0);
            add(K_RAIL, i, (SDL_Rect){x, y, 96, 60});
        }
        words(model ? "I balconi si disegnano nella Pianta." : "Trascina accanto a una stanza del piano 2.", x + 48, VY + 280, 96);
        return;
    }
    int n = tool == PAVIMENTO ? NFLOOR : tool == COLORE ? NCOL : 0;
    int now = tool == PAVIMENTO ? flo - 1 : col;
    for (int i = 0; i < n; i++) {
        int cx = x + 24 + i % 2 * 48, cy = VY + 22 + i / 2 * 43;
        if (i == now) { disc(scr, cx - .5, cy - .5, 21, SUN); disc(scr, cx - .5, cy - .5, 18, NIGHT); }
        else if (is_hover()) disc(scr, cx - .5, cy - .5, 19, 0xffffff);
        Uint32 c = tool == PAVIMENTO ? FLO[i + 1][0] : COL[i];
        disc(scr, cx - .5, cy - .5, 16, c);
        if (tool == PAVIMENTO && FLO[i + 1][1]) for (int k = 0; k < 2; k++) { if (i < 2) box(scr, (SDL_Rect){cx - 14, cy - 6 + k * 10, 28, 2}, FLO[i + 1][1]); else box(scr, (SDL_Rect){cx - 10 + k * 10, cy - 10 + k * 10, 10, 10}, FLO[i + 1][1]); }
        add(tool == PAVIMENTO ? K_FLOOR : K_COLOR, i, (SDL_Rect){cx - 24, cy - 21, 48, 43});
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
        p[i] = at3(u, v, !model ? 0 : l >= 2 ? roof_z(l - 2, u, v) : base(l));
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
    if (sel >= 0 && !holding) { Piece *p = &ho.it[sel]; outline(p->x / 2.f, p->y / 2.f, (p->x + pw(p)) / 2.f, (p->y + pl(p)) / 2.f, height_code(p), 0xff9d00); }
    if (!in_view() && !down) { SDL_SetClipRect(scr, NULL); return; }
    ground(l, &x, &y);
    if (inhand || holding) {
        Piece p = candidate();
        int key = p.type << 8 | (p.rot + (model ? turn : 0)) % 4 << 4 | model | zi[model] << 16, ok = fits(&p);
        if (key != sprite_key) { if (sprite) SDL_FreeSurface(sprite); sprite = picture(p.type, (p.rot + (model ? turn : 0)) % 4, !model, T, &spx, &spy); sprite_key = key; }
        if (p.level == 3) { SDL_SetSurfaceAlphaMod(sprite, 110); put(sprite, scr, mx - sprite->w / 2, my - sprite->h / 2); SDL_SetClipRect(scr, NULL); return; }
        outline(p.x / 2.f, p.y / 2.f, (p.x + pw(&p)) / 2.f, (p.y + pl(&p)) / 2.f, height_code(&p), ok ? 0x34e07a : 0xff3b5c);
        /* the corner of the piece that is at the back of the picture */
        float u = p.x / 2.f, v = p.y / 2.f, w = pw(&p) / 2.f, h = pl(&p) / 2.f;
        int nx = GX, ny = GY;
        if (model) for (int k = 0; k < turn; k++) { float q = u; u = ny - v - h; v = q; q = w; w = h; h = q; int n = nx; nx = ny; ny = n; }
        P2 c = at3(u, v, !model ? 0 : p.level == 2 ? roof_low(turned(p, turn)) : base(p.level));
        SDL_SetSurfaceAlphaMod(sprite, ok ? 235 : 110);
        put(sprite, scr, VX + (int)lroundf(c.x / 2) + spx, VY + (int)lroundf(c.y / 2) + spy);
    } else if (castle()) {
        int r[4], i, j;
        if (tool == CMURA && !model) {
            wall_drag(x, y, r);
            outline(r[0] - .12f, r[1] - .12f, r[2] + .12f, r[3] + .12f, 0, 0x2f6df4);
            if (down && (r[2] > r[0] || r[3] > r[1])) {
                if (r[2] > r[0] && r[3] > r[1]) { outline(r[0] + .12f, r[1] + .12f, r[2] - .12f, r[3] - .12f, 0, 0x2f6df4); snprintf(s, sizeof s, "%d × %d m", r[2] - r[0], r[3] - r[1]); } else snprintf(s, sizeof s, "%d m", r[2] - r[0] + r[3] - r[1]);
                plan_place();
                int px = VX + (int)(OX + (r[0] + r[2]) * T / 2), py = VY + (int)(OY + (r[1] + r[3]) * T / 2) + (r[3] == r[1] ? 28 : 0);
                rbox(px - 40, py - 14, 80, 28, 14, 0x2f6df4); text(f15, s, px, py - 9, WHITE, 1, 0);
            }
        } else if (tool == CTORRI || tool == CPORTE) {
            if (node_here(&i, &j)) { int a = arms(i, j), ok = tool == CTORRI ? node_at(i, j) < GATE0 || node_at(i, j) == BARE : a == 3 || a == 12; if (ok || tool == CTORRI) outline(i - .5f, j - .5f, i + .5f, j + .5f, 0, ok ? 0x34e07a : 0xff3b5c); }
        } else if (tool == GOMMA && !model) {
            if ((i = piece_here()) >= 0) { Piece *p = &ho.it[i]; outline(p->x / 2.f, p->y / 2.f, (p->x + pw(p)) / 2.f, (p->y + pl(p)) / 2.f, 0, 0xff3b5c); }
            else if (node_to_erase(&i, &j)) outline(i - .5f, j - .5f, i + .5f, j + .5f, 0, 0xff3b5c);
            else if (wall_here(r)) outline(r[0] - .2f, r[1] - .2f, r[2] + .2f, r[3] + .2f, 0, 0xff3b5c);
        }
    } else if ((tool == STANZA || tool == BALCONE) && !model) {
        int a = SDL_clamp((int)floorf(down ? dx0 : x), 0, GX - 1), b = SDL_clamp((int)floorf(down ? dy0 : y), 0, GY - 1), c = SDL_clamp((int)floorf(x), 0, GX - 1), d = SDL_clamp((int)floorf(y), 0, GY - 1);
        outline(SDL_min(a, c), SDL_min(b, d), SDL_max(a, c) + 1, SDL_max(b, d) + 1, l, tool == BALCONE ? 0x8b5cf0 : 0x2f6df4);
        if (down) {
            int px, py;
            snprintf(s, sizeof s, "%d × %d m", abs(a - c) + 1, abs(b - d) + 1);
            plan_place(); px = VX + (int)(OX + (a + c + 1) * T / 2); py = VY + (int)(OY + (b + d + 1) * T / 2);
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
        int k = opening == 2 ? i : page * 8 + i - 2;           /* the first cards are "Casa nuova" and "Castello nuovo" */
        SDL_FreeSurface(thumbs[i]); thumbs[i] = NULL;
        if (k < 0 || k >= nworks) continue;
        snprintf(p, sizeof p, "%s/%s", workdir, works[k].name);
        SDL_Surface *s = IMG_Load(p), *c = s ? SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ARGB8888, 0) : NULL;
        if (c) thumbs[i] = opening == 2 ? smaller(c, 156, 76) : smaller(c, 156, 108);
        SDL_FreeSurface(s); SDL_FreeSurface(c);
    }
}
static void draw_start(void)                    /* the first page: what to build, or one of the last works */
{
    static const char *NM[2] = {"Una casa", "Un castello"}, *SUB[2] = {"stanze, mobili, tetto e giardino", "mura, torri, fossato e cavalieri"};
    static SDL_Surface *pic_[2];
    char s[256];
    if (!pic_[0]) { pic_[0] = pic("a_casa"); pic_[1] = pic("a_castello"); }
    put(bg_plain, scr, 0, 0);
    button(B_HOME, 20, 10, 1);
    text(f28, "Che cosa vuoi costruire?", W / 2 + 40, 14, WHITE, 1, 0);
    int y = nworks ? 70 : 118;
    for (int i = 0; i < 2; i++) {
        int x = 52 + i * 360;
        if (is_hover()) rbox(x - 5, y - 5, 346, 258, 25, SUN);
        rbox(x, y, 336, 248, 20, 0xffffff);
        put(pic_[i], scr, x + 12, y + 12);
        text(f20, NM[i], x + 168, y + 194, DARK, 1, 0); text(f15, SUB[i], x + 168, y + 219, DARK, 1, 320);
        add(K_NEW, i, (SDL_Rect){x, y, 336, 248});
    }
    if (!nworks) return;
    text(f18, "Oppure continua", 52, 330, WHITE, 0, 0);
    if (nworks > 4) pill(628, 326, 120, 32, "Tutti", 0, K_BTN, B_APRI, 0x2f6df4);
    for (int i = 0; i < 4 && i < nworks; i++) {
        int x = 52 + i * 176;
        rbox(x, 364, 168, 106, 14, is_hover() ? SUN : 0xffffff);
        if (thumbs[i]) put(thumbs[i], scr, x + 84 - thumbs[i]->w / 2, 370);
        snprintf(s, sizeof s, "%s", works[i].name);
        nome_corto(s);
        text(f15, s, x + 84, 448, DARK, 1, 156);
        add(K_WORK, i, (SDL_Rect){x, 364, 168, 106});
    }
}
static void draw_open(void)
{
    char s[256];
    int pages = (nworks + 2 + 7) / 8;
    put(bg_plain, scr, 0, 0);
    button(B_INDIETRO, 20, 10, 1);
    text(f28, "Case e castelli", 204, 14, WHITE, 0, 260);
    if (pages > 1) {
        button(B_PRIMA, 600, 10, page > 0); button(B_DOPO, 736, 10, page + 1 < pages);
        snprintf(s, sizeof s, "%d di %d", page + 1, pages); text(f18, s, 690, 21, WHITE, 1, 0);
    }
    for (int i = 0; i < 8 && page * 8 + i <= nworks + 1; i++) {
        int x = 24 + i % 4 * 192, y = 78 + i / 4 * 200, k = page * 8 + i - 2;
        put(card, scr, x, y);
        if (is_hover()) put(card_f, scr, x - 8, y - 8);
        if (k < 0) {
            disc(scr, x + 87.5, y + 65.5, 40, SUN); box(scr, (SDL_Rect){x + 66, y + 62, 44, 8}, NIGHT); box(scr, (SDL_Rect){x + 84, y + 44, 8, 44}, NIGHT);
            text(f18, k == -1 ? "Castello nuovo" : "Casa nuova", x + 88, y + 136, DARK, 1, 160);
            add(K_NEW, k == -1, (SDL_Rect){x, y, 176, 180});
            continue;
        }
        if (thumbs[i]) put(thumbs[i], scr, x + 88 - thumbs[i]->w / 2, y + 66 - thumbs[i]->h / 2);
        snprintf(s, sizeof s, "%s", works[k].name);
        nome_corto(s);
        text(f18, s, x + 88, y + 136, DARK, 1, 152);
        add(K_WORK, k, (SDL_Rect){x, y, 176, 180});
    }
}
#include "architetto_foto.h"
static void draw(void)
{
    if (!(scr = SDL_GetWindowSurface(win))) return;
    nitems = 0;
    if (foto) { draw_foto(); return; }
    if (castle()) lv = 0;
    if (opening) { if (opening == 2) draw_start(); else draw_open(); draw_toast(W / 2, 424); SDL_UpdateWindowSurface(win); return; }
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
    rbox(194, 10, 150, 44, 22, PLUM);
    pill(197, 13, 68, 38, "Pianta", !model, K_MODE, 0, PLUM);
    pill(265, 13, 76, 38, "Modello", model, K_MODE, 1, PLUM);
    button(B_ANNULLA, 348, 10, upos > ulow); button(B_RIFAI, 400, 10, upos < uhigh); button(B_NUOVO, 452, 10, 1);
    button(B_APRI, 570, 10, 1); button(B_SALVA, 672, 10, 1);
    int n = castle() ? (int)SDL_arraysize(CPLAN) - model : (int)(model ? SDL_arraysize(INMODEL) : SDL_arraysize(INPLAN));
    int step_ = SDL_min(50, VH / n);
    for (int i = 0; i < n; i++) {
        int t = castle() ? CPLAN[i + model] : model ? INMODEL[i] : INPLAN[i], y = VY + i * step_;
        rbox(8, y, 88, step_ - 3, 11, t == tool ? SUN : is_hover() ? MAUVE : PLUM);
        SDL_Surface *ic = tool_pic(t);
        put(ic, scr, 52 - ic->w / 2, y + (step_ < 50 ? 0 : 2) + (ic == icon[t] ? 0 : 14 - ic->h / 2));
        text(f13, tool_name(t), 52, y + step_ - 20, t == tool ? DARK : WHITE, 1, 0);
        add(K_TOOL, t, (SDL_Rect){8, y - 1, 88, step_ - 1});
    }
    panel();
    put(view, scr, VX, VY);
    if (!model) { SDL_Rect c = {VX, VY, VW, VH}; plan_place(); SDL_SetClipRect(scr, &c); plan_words(SDL_min(lv, 1)); SDL_SetClipRect(scr, NULL); }
    overlay();
    if (empty() && !down && !inhand) {
        const char *t = castle() ? model ? "Prima disegna le mura nella Pianta" : "Trascina qui per fare le mura" : model ? "Prima disegna la casa nella Pianta" : "Trascina qui per fare una stanza";
        rbox(VX + 112, VY + 150, 360, 60, 30, 0x2f6df4); text(f18, t, VX + VW / 2, VY + 169, WHITE, 1, 0);
    }
    static const char *LN[] = {"Piano 1", "Piano 2", "Tetto"};
    if (castle()) ;
    else if (model) for (int i = 2; i >= 0; i--) pill(VX + 10, VY + 10 + (2 - i) * 37, 82, 32, LN[i], lv == i, K_LEVEL, i, NIGHT);
    else for (int i = 0; i < 2; i++) pill(VX + 396 + i * 90, VY + VH - 0 - 1 * 34 + 4 - 2, 84, 30, LN[i], SDL_min(lv, 1) == i, K_LEVEL, i, PLUM);
    if (model) { if (is_hover()) disc(scr, VX + 545.5, VY + 361.5, 27, SUN); put(turn_pic, scr, VX + 522, VY + 338); add(K_TURN, 0, (SDL_Rect){VX + 520, VY + 336, 52, 52}); }
    for (int i = 0; i < 2; i++) {               /* larger and smaller */
        int cx = VX + 30 + i * 44, cy = VY + VH - 26, on = i ? zi[model] < NZOOM - 1 : zi[model] > 0;
        disc(scr, cx - .5, cy - .5, 19, on && is_hover() ? MAUVE : PLUM);
        box(scr, (SDL_Rect){cx - 8, cy - 2, 16, 4}, on ? 0xffffff : 0x8a68a8);
        if (i) box(scr, (SDL_Rect){cx - 2, cy - 8, 4, 16}, on ? 0xffffff : 0x8a68a8);
        add(on ? K_ZOOM : K_NONE, i ? 1 : -1, (SDL_Rect){cx - 21, cy - 21, 42, 42});
    }
    {                                           /* to the photos */
        int x = VX + VW - 104, hot = is_hover();
        rbox(x, VY + 10, 94, 40, 20, hot ? SUN : 0xffffff); camera(x + 13, VY + 20, NIGHT, hot ? SUN : 0xffffff); text(f16, "Foto", x + 43, VY + 20, DARK, 0, 0);
        add(K_FOTO, 0, (SDL_Rect){x, VY + 10, 94, 40});
    }
    if (picking && tool == TETTO) {
        SDL_Rect r = {VX + 22, VY + 76, 540, 234};
        box(scr, (SDL_Rect){VX, VY, VW, VH}, NIGHT);
        text(f20, "Scegli la forma del tetto", r.x + 270, r.y + 10, WHITE, 1, 0);
        nitems = 0;
        for (int i = 0; i < NSHAPE; i++) {
            int x = r.x + 12 + i % 5 * 104, y = r.y + 44 + i / 5 * 92, on = i == ho.shape[rsel];
            SDL_Surface *p = roof_pic(i, ho.roof[rsel], TURNROOF(i) ? ho.dir[rsel] : 0);
            rbox(x, y, 100, 88, 12, on ? SUN : is_hover() ? MAUVE : PLUM);
            put(p, scr, x + 50 - p->w / 2, y + 35 - p->h / 2);
            text(f13, SHAPE[i], x + 50, y + 68, on ? DARK : WHITE, 1, 96);
            add(K_SHAPE, i, (SDL_Rect){x, y, 100, 88});
        }
    } else if (picking) {
        int c_ = castle(), out = tool == GIARDINO, from = c_ ? out ? C_PEOPLE : C_CBUILD : out ? C_PLANT : C_LIV, to = c_ ? out ? NCAT : C_PEOPLE : out ? C_CBUILD : C_PLANT, i = 0, w = 516 / (to - from);
        SDL_Rect r = {VX + 22, VY + 42, 540, 316};
        box(scr, (SDL_Rect){VX, VY, VW, VH}, NIGHT);
        nitems = 0;                             /* only the pieces can be clicked */
        for (int c = from; c < to; c++) pill(r.x + 12 + (c - from) * w, r.y + 9, w - 4, 32, CAT[c], c == tab[out], K_TAB, c, PLUM);
        for (int k = 0; k < NKIND; k++) {
            if (KIND[k].cat != (tab[out] == C_CPLANT ? C_PLANT : tab[out])) continue;
            int x = r.x + 12 + i % 5 * 104, y = r.y + 48 + i / 5 * 88;
            SDL_Surface *p = small_pic(k, 0);
            i++;
            rbox(x, y, 100, 84, 12, is_hover() ? MAUVE : PLUM);
            put(p, scr, x + 50 - p->w / 2, y + 33 - p->h / 2);
            text(f13, KIND[k].name, x + 50, y + 64, WHITE, 1, 98);
            add(K_PICK, k, (SDL_Rect){x, y, 100, 84});
        }
    }
    draw_toast(VX + VW / 2, 418);
    SDL_UpdateWindowSurface(win);
}

/* ---------------------------------------------------------------- actions */
static void set_tool(int t)
{
    tool = t; picking = 0; sel = -1; inhand = 0;
    if (castle()) return;
    int l = lv;
    if (t == GIARDINO && model) lv = 2;
    if (t == BALCONE) lv = model ? 2 : 1;
    if ((t == MOBILI || t == PAVIMENTO) && lv == 2) lv = 0;
    if (t == TETTO) { lv = 2; rsel = has_roof(1); }
    if (l != lv) dirty = 1;
}
static void set_mode(int m)
{
    if (m == model) return;
    model = m; dirty = 1; picking = 0;
    if (m) frame(1);
    if (castle()) { lv = 0; if (m && tool == CMURA) set_tool(SPOSTA); return; }
    if (!m && KIND[gkind].flags & ONROOF && tool == GIARDINO) inhand = 0;
    lv = m ? (lv == 1 ? 1 : 0) : SDL_min(lv, 1);
    int ok = 0;
    for (int i = 0; i < (int)(m ? SDL_arraysize(INMODEL) : SDL_arraysize(INPLAN)); i++) ok |= (m ? INMODEL[i] : INPLAN[i]) == tool;
    if (!ok) set_tool(m ? SPOSTA : STANZA);
    if (m && (tool == BALCONE || tool == GIARDINO)) lv = 2;
    if (sel >= 0 && ho.it[sel].level != lv) sel = -1;
}
static void place(Piece p)
{
    if (ho.n == MAXIT) { say("Non c'è più posto!"); return; }
    if (!fits(&p)) {
        if (KIND[p.type].flags & WET) say(ho.moat ? "Questo va nel fossato" : "Prima fai il fossato: questo va nell'acqua");
        else if (castle()) say("Qui non c'è posto");
        else if (KIND[p.type].flags & ONROOF) say("Questo va sul tetto, dove c'è posto");
        else if (KIND[p.type].flags & OUT) say("Questo va in giardino, dove c'è posto");
        else if (ISSTAIRS(p.type)) say("La scala va dentro una stanza del piano 1");
        else say("Qui non c'è posto");
        return;
    }
    ho.it[ho.n++] = p;
    remember();
    inhand = 0; sel = ho.n - 1;                 /* one at a time: the next one is chosen again */
}
static void click_view(void)
{
    if (castle()) { castle_click(); return; }
    float x, y;
    int l = level_now(), v, i, j;
    ground(l, &x, &y);
    int cx = (int)floorf(x), cy = (int)floorf(y);
    Uint8 m[GY][GX];
    switch (moving() ? SPOSTA : tool) {
    case BALCONE:
        if (model) { say("I balconi si disegnano nella Pianta"); break; }
        /* fall through */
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
        if (k == ID_ITEM && ho.it[n].level == 2) k = ID_ROOF;
        if (k == ID_ITEM) { ql = ho.it[n].level; k = ID_CELL; n = ho.it[n].y / 2 * GX + ho.it[n].x / 2; }
        if (k == ID_EXT) ho.ext[ql] = (Uint8)col;
        else if (k == ID_CELL && region(ql, n % GX, n / GX, m)) { for (j = 0; j < GY; j++) for (i = 0; i < GX; i++) if (m[j][i]) ho.paint[ql][j][i] = (Uint8)col; }
        else { say(k == ID_ROOF ? "Per il tetto usa Tetto" : "Clicca su una stanza o su un muro"); break; }
        remember();
        break; }
    case TETTO: {
        Uint32 q = what_is_here();
        int k = q >> 24;
        if (k == ID_ITEM && ho.it[q & 0xffff].level == 2) { Piece *p = &ho.it[q & 0xffff]; k = ID_ROOF; q = ID(k, roof_over(p->x / 2, p->y / 2) - 1, 0); }
        if ((k == ID_ROOF || k == ID_EXT) && has_roof((q >> 16) & 255)) rsel = (q >> 16) & 255; else say("Clicca su un tetto");
        break; }
    case SPOSTA:
        i = piece_here();
        if (i < 0 && zi[model]) pan_start(1);
        else if (i < 0 && sel < 0) say(tool == SPOSTA ? "Clicca su un mobile o una pianta" : "Premi Scegli per prendere una cosa");
        sel = grab = i;                         /* a click chooses it, dragging moves it */
        if (i >= 0) { down = 1; gx = mx; gy = my; }
        break;
    case GOMMA:
        if ((i = piece_here()) >= 0) { remove_piece(i); remember(); break; }
        if (model) { say("Muri e stanze si tolgono nella Pianta"); break; }
        if (nearest(x, y, l, .2f, &v, &i, &j)) { Uint8 *e = v ? &ho.v[l][j][i] : &ho.h[l][j][i]; *e = *e == WALL ? NONE : WALL; remember(); break; }
        if (room(l, cx, cy)) erase_room(l, cx, cy);
        else if (l && balcony(cx, cy)) erase_balcony(cx, cy);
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
    if (tool == CMURA) { int r[4]; down = 1; wall_drag(x, y, r); down = 0; make_walls(r); return; }
    if (tool == STANZA || tool == BALCONE) {
        int a = SDL_clamp((int)floorf(dx0), 0, GX - 1), b = SDL_clamp((int)floorf(dy0), 0, GY - 1), c = SDL_clamp((int)floorf(x), 0, GX - 1), d = SDL_clamp((int)floorf(y), 0, GY - 1);
        (tool == BALCONE ? make_balcony : make_room)(l, SDL_min(a, c), SDL_min(b, d), SDL_max(a, c), SDL_max(b, d));
    } else if (tool == MURO) {
        int a = SDL_clamp((int)lroundf(dx0), 0, GX), b = SDL_clamp((int)lroundf(dy0), 0, GY), c = SDL_clamp((int)lroundf(x), 0, GX), d = SDL_clamp((int)lroundf(y), 0, GY), n = 0;
        if (abs(c - a) >= abs(d - b)) { for (int i = SDL_min(a, c); i < SDL_max(a, c); i++) if (!ho.h[l][b][i]) { ho.h[l][b][i] = WALL; n++; } }
        else for (int j = SDL_min(b, d); j < SDL_max(b, d); j++) if (!ho.v[l][j][a]) { ho.v[l][j][a] = WALL; n++; }
        if (n) { tidy(); if (memcmp(&ho, &past[upos % UNDO], sizeof ho)) remember(); }
    }
}
static void go_back(void) { picking = 0; opening = opening == 1 && !started ? 2 : 0; if (opening) { page = 0; thumb_page(); } }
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
        if (tool == BALCONE && !model && !lv) set_tool(STANZA);
        if ((tool == MOBILI || tool == PAVIMENTO) && lv == 2) { tool = COLORE; inhand = 0; }
        if (tool == TETTO && lv != 2) tool = COLORE;
        break;
    case K_TURN: turn = (turn + 1) & 3; dirty = 1; break;
    case K_SPIN:
        if (tool == TETTO) { ho.dir[rsel] = (ho.dir[rsel] + it.arg) & 3; remember(); break; }
        if (moving()) spin_piece(it.arg); else rot = (rot + it.arg) & 3; break;
    case K_MORE: picking = 1; break;
    case K_TAB: tab[tool == GIARDINO] = it.arg; break;
    case K_PICK:
        picking = 0; rot = 0; inhand = 1; sel = -1;
        if (tool != GIARDINO) { kind = it.arg; break; }
        gkind = it.arg;
        if (castle()) break;
        if (KIND[gkind].flags & ONROOF) { model = 1; lv = 2; dirty = 1; }
        else if (KIND[gkind].flags & OUT && lv != (model ? 2 : 0)) { lv = model ? 2 : 0; dirty = 1; }
        break;
    case K_ONROOF: set_tool(GIARDINO); tab[1] = 8; picking = 1; break;
    case K_SHAPE: picking = 0; if (ho.shape[rsel] != it.arg) { ho.shape[rsel] = (Uint8)it.arg; remember(); } break;
    case K_WHICH: rsel = it.arg; break;
    case K_RAIL: if (ho.rail != it.arg) { ho.rail = (Uint8)it.arg; remember(); } break;
    case K_FLOOR: flo = it.arg + 1; break;
    case K_COLOR: col = it.arg; break;
    case K_ROOF: if (ho.roof[rsel] != it.arg) { ho.roof[rsel] = (Uint8)it.arg; remember(); } break;
    case K_NEW: if (!let_go()) break;
        blank(it.arg); opening = 0; started = 1; other_kind(); break;
    case K_TOP: ctower = it.arg; break;
    case K_ALLTOP:
        ho.ctop = (Uint8)ctower;
        for (int y = 1; y < GY; y++) for (int x = 1; x < GX; x++) if (NODE(x, y) && NODE(x, y) <= NTOP) { int a = arms(x, y); NODE(x, y) = a && a != 3 && a != 12 ? AUTO : (Uint8)(1 + ctower); }
        if (memcmp(&ho, &past[upos % UNDO], sizeof ho)) remember();
        break;
    case K_GATEK: cgate = it.arg; break;
    case K_MOAT: {
        int any = 0;
        castle_ground();
        for (int i_ = 0; i_ < GX * GY; i_++) any |= in_[i_ / GX][i_ % GX];
        if (it.arg && !any) { say("Prima chiudi le mura tutto intorno"); break; }
        if (ho.moat != it.arg) { ho.moat = (Uint8)it.arg; castle_done(); }
        break; }
    case K_PAIR: { const Uint8 *p = PAIR[it.arg]; ho.cstone = p[0]; ho.croof = p[1]; ho.cflag = p[2]; if (memcmp(&ho, &past[upos % UNDO], sizeof ho)) remember(); break; }
    case K_PART: cpart = it.arg; break;
    case K_ZOOM: zoom_by(it.arg, 0); break;
    case K_FOTO: foto_open(1); break;
    case K_CCOL: { Uint8 *c = cpart == 0 ? &ho.cstone : cpart == 1 ? &ho.croof : &ho.cflag; if (*c != it.arg) { *c = (Uint8)it.arg; remember(); } break; }
    case K_WORK: if (!let_go()) break;
        if (load(works[it.arg].name)) { opening = 0; started = 1; } else say("Non riesco ad aprire questo lavoro"); break;
    case K_BTN: switch (it.arg) {
        case B_HOME: if (let_go()) return 0; break;
        case B_ANNULLA: step(-1); break;
        case B_RIFAI: step(1); break;
        case B_NUOVO: if (let_go()) { load_works(is_house); page = 0; opening = 2; toast_end = 0; thumb_page(); } break;
        case B_APRI: load_works(is_house); page = 0; opening = 1; toast_end = 0; thumb_page(); break;
        case B_SALVA: if (!*name && empty()) say(castle() ? "Prima disegna le mura!" : "Prima disegna una stanza!"); else say(save() ? castle() ? "Salvato in I miei lavori" : "Salvata in I miei lavori" : FULL); break;
        case B_INDIETRO: go_back(); break;
        case B_PRIMA: page--; thumb_page(); break;
        case B_DOPO: page++; thumb_page(); break;
    } break;
    }
    return 1;
}
/* copy and paste: a piece goes in the hand again, here or in another house; the other programs get its picture */
typedef struct { Sint32 type, rot, castle; } Kept;
#define COPIED "EEEARCc1"
static int whole_picture(void)                  /* the finished building without sky and grass */
{
    static SDL_Surface *s;
    int z = zi[1], n = 0;
    float x = vcx[1], y = vcy[1];
    SDL_Surface *c = SDL_CreateRGBSurfaceWithFormat(0, VW, VH, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!c) return 0;
    frame(1); ids = 0; render_model(2); s = halve(s);
    ids = 1; render_model(2); ids = 0;
    for (int v = 0; s && v < VH; v++) for (int u = 0; u < VW; u++) {
        int k = 0;
        for (int q = 0; q < 4; q++) k += big[(2 * v + q / 2) * BW + 2 * u + q % 2] >> 24 != 0;
        n += k;
        ((Uint32 *)((Uint8 *)c->pixels + v * c->pitch))[u] = (Uint32)(k * 255 / 4) << 24 | (((Uint32 *)((Uint8 *)s->pixels + v * s->pitch))[u] & 0xffffff);
    }
    zi[1] = z; vcx[1] = x; vcy[1] = y; dirty = 1;
    c = ritaglia(c, 0);
    int ok = n && appunti_metti(c, NULL, 0, NULL);
    SDL_FreeSurface(c);
    return ok;
}
static int copy_piece(int i)
{
    Kept q = {ho.it[i].type, ho.it[i].rot, castle()};
    castle_colours();
    SDL_Surface *s = picture(q.type, q.rot & 3, 0, 90, NULL, NULL);
    dirty = 1; sprite_key = -1;
    int ok = s && appunti_metti(s, &q, sizeof q, COPIED);
    SDL_FreeSurface(s);
    return ok;
}
static void in_the_hand(int type, int r)
{
    int out = KIND[type].cat >= (castle() ? C_PEOPLE : C_PLANT) || (castle() && KIND[type].cat < C_CBUILD);
    set_tool(out ? GIARDINO : MOBILI);
    if (out) gkind = type; else kind = type;
    rot = r & 3; inhand = 1; sel = -1; picking = 0;
    if (!castle() && KIND[type].flags & ONROOF) { model = 1; lv = 2; dirty = 1; }
    else if (!castle() && KIND[type].flags & OUT && lv != (model ? 2 : 0)) { lv = model ? 2 : 0; dirty = 1; }
}
enum { DO_COPY, DO_CUT, DO_PASTE, DO_MORE, DO_TURN, DO_AWAY };
static int chosen(void) { return sel >= 0 && sel < ho.n ? sel : in_view() ? piece_here() : -1; }        /* the chosen piece, or the one under the pointer */
static void doing(int k)
{
    int i = holding ? -1 : chosen();
    if (k == DO_PASTE) {
        Kept q;
        if (!appunti_miei(&q, sizeof q, COPIED)) { say(appunti_c_e(NULL) ? "Qui si incollano solo le cose di Architetto" : "Prima copia qualcosa con Ctrl + C"); return; }
        if (q.type < 0 || q.type >= NKIND) return;
        if (!!q.castle != castle()) { say(q.castle ? "Questa cosa va in un castello" : "Questa cosa va in una casa"); return; }
        in_the_hand(q.type, q.rot); say("Clicca dove lo vuoi");
        return;
    }
    if (i < 0) {
        if (k == DO_COPY) { if (empty()) say("Prima disegna qualcosa!"); else say(whole_picture() ? "Copiata tutta! Incollala in Disegno o in Fumetti" : "Non riesco a copiare"); }
        else if (k != DO_TURN) say("Metti il mouse sulla cosa che vuoi");
        return;
    }
    sel = i;
    if (k == DO_COPY || k == DO_CUT) { if (!copy_piece(i)) return; if (k == DO_CUT) { remove_piece(i); sel = -1; remember(); } say(k == DO_CUT ? "Tagliato! Con Ctrl + V lo rimetti" : "Copiato! Con Ctrl + V ne metti un altro"); }
    else if (k == DO_MORE) { in_the_hand(ho.it[i].type, ho.it[i].rot); say("Clicca dove lo vuoi"); }
    else if (k == DO_TURN) spin_piece(1);
    else if (k == DO_AWAY) { remove_piece(i); sel = -1; remember(); }
}
static void right_button(void)
{
    int bx = mx, by = my;
    if (inhand) {
        const Voce v[] = {{IC_GIRA, "Gira", "R", 1}, {IC_NO, "Lascia", "Esc", 1}};
        int k = menu_destro(bx, by, v, 2);
        if (k == 0) rot = (rot + 1) & 3; else if (k == 1) inhand = 0;
        return;
    }
    int one = (sel = piece_here()) >= 0;
    if (one && tool != SPOSTA && tool != MOBILI && tool != GIARDINO) { int k = sel; set_tool(SPOSTA); sel = k; }
    draw();
    const Voce v[] = {{IC_COPIA, one ? "Copia" : castle() ? "Copia il castello" : "Copia la casa", "Ctrl C", one || !empty()}, {IC_TAGLIA, "Taglia", "Ctrl X", one}, {IC_INCOLLA, "Incolla", "Ctrl V", appunti_c_e(COPIED)}, {IC_UGUALE, "Fanne uno uguale", "Ctrl D", one}, {IC_GIRA, "Gira", "R", one}, {IC_TOGLI, "Togli", "Canc", one}};
    int k = menu_destro(bx, by, v, 6);
    if (k >= 0) doing(k);
}
static int at(int x, int y);
static int my_cards(int x, int y)
{
    static const char *SAY[NTOOL] = {"Trascina sul foglio per farla", "Trascina lungo le righe", "Clicca su un muro", "Clicca su un muro", "Scegli, poi clicca dove lo vuoi", "Alberi, giochi e cose per fuori", "Clicca su una stanza", "Le stanze e i muri fuori", "La forma, i colori e le tegole", "Trascina accanto a una stanza", "Clicca una cosa, poi trascinala", "Toglie quello che clicchi", "Trascina sul foglio per farle", "Clicca sulle mura", "Clicca sulle mura", "L’acqua intorno alle mura"};
    static const char *BN[NBTN] = {"Esci", "Annulla", "Rifai", "Apri", "Salva", "", "", "", "Nuovo"};
    int i = at(x, y);
    if (i < 0 || opening || picking) return 0;
    Item t = items[i];
    if (foto) return foto_cards(t);
    if (t.kind == K_FOTO) { aiuto_card(t.r, NULL, "Foto", "Cammina davanti, togli i muri, fai la foto", "F"); return 1; }
    if (t.kind == K_TOOL) aiuto_card(t.r, t.arg < CMURA ? ICON[t.arg] : NULL, tool_name(t.arg), t.arg == MOBILI && castle() ? "Case, torri e tende" : t.arg == GIARDINO && castle() ? "Persone, piante e cose da guerra" : SAY[t.arg], NULL);
    else if (t.kind == K_BTN) return card_barra(t.r, BN[t.arg], NULL);
    else if (t.kind == K_MODE) aiuto_card(t.r, NULL, t.arg ? "Modello" : "Pianta", t.arg ? "La costruzione finita" : "Vista dall’alto, qui si disegna", "Tab");
    else if (t.kind == K_ZOOM) aiuto_card(t.r, NULL, t.arg > 0 ? "Più vicino" : "Più lontano", "Va bene anche la rotella", t.arg > 0 ? "+" : "−");
    else if (t.kind == K_TURN) aiuto_card(t.r, NULL, "Gira intorno", "La vedi da un altro lato", NULL);
    else if (t.kind == K_SPIN) aiuto_card(t.r, NULL, "Gira", "Volta la cosa scelta", "R");
    else return 0;
    return 1;
}
static void turn_one(void) { if (holding) held.rot = (held.rot + 1) & 3; else if (moving()) { if (!down) spin_piece(1); } else rot = (rot + 1) & 3; }
static int key(SDL_KeyboardEvent *k)
{
    SDL_Keycode s = k->keysym.sym;
    int b = -1, ctrl = k->keysym.mod & KMOD_CTRL;
    if (kit_key(k)) return 1;
    if (foto) return foto_key(k);
    if (s == SDLK_r && !ctrl && !k->repeat) { turn_one(); return 1; }
    if (down || pan) return 1;
    if (!picking && !opening) {
        if (s == SDLK_LEFT || s == SDLK_RIGHT || s == SDLK_UP || s == SDLK_DOWN) { pan_key((s == SDLK_RIGHT) - (s == SDLK_LEFT), (s == SDLK_DOWN) - (s == SDLK_UP)); return 1; }
        if (s == SDLK_PLUS || s == SDLK_KP_PLUS) { zoom_by(1, 0); return 1; }
        if (s == SDLK_MINUS || s == SDLK_KP_MINUS) { zoom_by(-1, 0); return 1; }
    }
    if (s == SDLK_ESCAPE && !k->repeat) { if (picking || opening == 1) { go_back(); return 1; } if (inhand || sel >= 0) { inhand = 0; sel = -1; return 1; } b = B_HOME; }
    if (picking || (opening && b < 0)) return 1;
    if (ctrl && s == SDLK_z) b = k->keysym.mod & KMOD_SHIFT ? B_RIFAI : B_ANNULLA;
    if (ctrl && s == SDLK_y) b = B_RIFAI;
    if (ctrl && s == SDLK_s) b = B_SALVA;
    if (ctrl && s == SDLK_o && !k->repeat) b = B_APRI;
    if (ctrl && s == SDLK_n && !k->repeat) b = B_NUOVO;
    if (!opening && !k->repeat && ctrl && (s == SDLK_c || s == SDLK_x || s == SDLK_v || s == SDLK_d)) { doing(s == SDLK_c ? DO_COPY : s == SDLK_x ? DO_CUT : s == SDLK_v ? DO_PASTE : DO_MORE); return 1; }
    if (!opening && !k->repeat && s == SDLK_DELETE) { if (inhand) inhand = 0; else doing(DO_AWAY); return 1; }
    if (s == SDLK_TAB && !k->repeat) set_mode(!model);
    if (s == SDLK_f && !ctrl && !k->repeat) foto_open(1);
    for (int i = 0; b >= 0 && i < nitems; i++) if (items[i].kind == K_BTN && items[i].arg == b) return press(i);
    return 1;
}
static int at(int x, int y)
{
    for (int i = nitems - 1; i >= 0; i--) if (SDL_PointInRect(&(SDL_Point){x, y}, &items[i].r)) return i;
    return -1;
}

/* ---------------------------------------------------------------- the "?" */
static void help_tips(void)
{
    if (foto) foto_help();
    else if (opening == 2) {
        aiuto_example("esempio_architetto1 esempio_architetto2", "Disegna una casa o un castello visto dall’alto, poi guardalo costruito.");
        aiuto_item(K_NEW, -1, "Scegli che cosa vuoi costruire: una casa o un castello.");
        aiuto_item(K_WORK, -1, "Oppure continua uno degli ultimi lavori.");
        aiuto_key("Clic", "sceglie");
        aiuto_key("Esc", "chiude Architetto");
    } else if (opening) aiuto_say("Clicca un lavoro per riaprirlo e continuarlo.");
    else if (picking) {
        aiuto_say(tool == TETTO ? "Scegli la forma del tetto." : "Scegli che cosa mettere, poi clicca dove lo vuoi.");
        aiuto_item(K_TAB, -1, "Le cose sono divise per tipo.");
    } else {
        aiuto_first(castle() ? "castello" : "casa");
        aiuto_area(194, 10, 150, 44, "Due modi di guardare:\nPianta|vista dall’alto, come disegna un architetto\nModello|la costruzione finita");
        if (castle()) {
            aiuto_item(K_TOOL, CMURA, "Trascina sul foglio per fare le mura. Le torri vengono agli angoli.");
            aiuto_item(K_TOOL, CPORTE, "Metti la porta e il ponte.");
            aiuto_item(K_TOOL, CFOSSATO, "Scava il fossato intorno alle mura.");
        } else if (!model) {
            aiuto_item(K_TOOL, STANZA, "Trascina sul foglio per fare una stanza. Un quadretto è largo un metro.");
            aiuto_item(K_TOOL, PORTA, "Metti le porte e le finestre cliccando sui muri.");
        }
        aiuto_item(K_TOOL, MOBILI, castle() ? "Case, torri e tende: scegli qui a destra, poi clicca dove le vuoi." : "Mobili e oggetti: scegli qui a destra, poi clicca dove li vuoi.");
        aiuto_item(K_TOOL, -1, castle() ? "@a_sposta Sposta|clicca una cosa, poi trascinala\n@a_colore Colore|pietre, tetti e bandiere\n@a_gomma Gomma|toglie quello che clicchi" : model ? "@a_sposta Sposta|clicca una cosa, poi trascinala\n@a_colore Colore|stanze e muri\n@a_tetto Tetto|la forma e le tegole\n@a_gomma Gomma|toglie quello che clicchi" : "@a_muro Muro|divide una stanza\n@a_balcone Balcone|al piano 2\n@a_sposta Sposta|clicca una cosa, poi trascinala\n@a_gomma Gomma|toglie quello che clicchi");
        if (!castle()) aiuto_item(K_LEVEL, -1, "Il piano che stai guardando.");
        aiuto_item(K_TURN, -1, "Gira intorno alla costruzione.");
        aiuto_item(K_FOTO, 0, castle() ? "Vai davanti al castello, togli quello che vuoi e fagli una foto." : "Vai davanti alla casa, togli quello che vuoi e falle una foto.");
        aiuto_item(K_BTN, B_SALVA, "Ricordati di salvare! Quello che salvi lo ritrovi in I miei lavori.");
        aiuto_key("Clic", "mette o sceglie una cosa");
        aiuto_key("Trascina", castle() ? "fa le mura, o sposta" : "fa una stanza, o sposta");
        aiuto_key("Tasto destro", "apre il menu: copia, incolla, gira, togli");
        aiuto_key("Destro + trascina", "sposta il foglio");
        aiuto_key("Rotella, + e −", "più grande o più piccolo");
        aiuto_key("Frecce", "spostano il foglio");
        aiuto_key("R", "gira la cosa scelta");
        aiuto_key("Tab", "Pianta o Modello");
        aiuto_key("F", "Foto");
        aiuto_key("Ctrl + C", "copia la cosa scelta, o tutta la costruzione");
        aiuto_key("Ctrl + X", "taglia");
        aiuto_key("Ctrl + V", "incolla: poi clicca dove la vuoi");
        aiuto_key("Ctrl + D", "ne prende una uguale");
        aiuto_key("Canc", "toglie la cosa scelta");
        aiuto_key("Ctrl + Z", "annulla");
        aiuto_key("Ctrl + Y", "rifà");
        aiuto_key("Ctrl + S", "salva");
        aiuto_key("Ctrl + N", "nuova costruzione");
        aiuto_key("Ctrl + O", "apre");
        aiuto_key("Esc", "lascia, poi esce");
    }
}

int main(void)
{
    char s[40];
    kit_start("Architetto");
    aiuto_tell = help_tips; aiuto_cards = my_cards;
    f13 = font("Rubik-Bold", 13);
    make_pieces();
    for (int i = 0; i < CMURA; i++) icon[i] = pic(ICON[i]);
    for (int i = 0; i < NBTN; i++) { btn[i][0] = pic(BTN[i]); snprintf(s, sizeof s, "%s_f", BTN[i]); btn[i][1] = pic(s); }
    card = pic("card"); card_f = pic("card_f"); bg_plain = pic("bg_plain"); turn_pic = pic("a_gira"); spin[0] = pic("a_sinistra"); spin[1] = pic("a_destra");
    blank(0);
    load_works(is_house);
    opening = 2; thumb_page();
    char file[256], was[256];
    if (bozza_c_e(file, was)) {
        bozza_dentro();
        int ok = load(file);
        bozza_fuori();
        if (ok) { snprintf(name, sizeof name, "%s", was); saved = 0; drafted = started = 1; opening = 0; say("Ecco il lavoro che avevi lasciato"); }
        else { *name = 0; bozza_via(); }
    }
    printf("architetto ready after %u ms\n", SDL_GetTicks()); fflush(stdout);
    draw();
    int seen = -1;
    for (;;) {
        SDL_Event ev;
        int again = 0;
        if (SDL_WaitEventTimeout(&ev, foto_moving() ? 15 : 400)) do switch (ev.type) {
            case SDL_QUIT: if (holding) { ho = past[upos % UNDO]; holding = 0; } draft(); return 0;
            case SDL_WINDOWEVENT: again = 1; break;
            case SDL_KEYDOWN: if (!key(&ev.key)) return 0; again = 1; break;
            case SDL_MOUSEMOTION: {
                mx = ev.motion.x; my = ev.motion.y;
                if (foto) { int h = at(mx, my); if (fgrab) foto_mouse(&ev, h); if (fgrab || h != hover || foto_new_thing(h)) again = 1; hover = h; break; }
                if (down && moving() && !holding && hypot(mx - gx, my - gy) > 7) { held = ho.it[grab]; holding = 1; sel = -1; remove_piece(grab); dirty = again = 1; }
                if (pan) { pan_move(); again = 1; break; }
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
                if (foto) { foto_mouse(&ev, at(mx, my)); hover = -1; draw(); hover = at(mx, my); again = 1; break; }
                if (pan) break;
                if (ev.button.button == SDL_BUTTON_RIGHT) { if (in_view() && !picking && !opening && !down) pan_start(2); else turn_one(); again = 1; break; }
                if (ev.button.button != SDL_BUTTON_LEFT || down) break;
                if (at(mx, my) < 0 && in_view() && !picking && !opening) click_view();
                else { if (!press(at(mx, my))) return 0; hover = -1; draw(); hover = at(mx, my); }
                again = 1;
                break;
            case SDL_MOUSEWHEEL: if (foto) { foto_mouse(&ev, -1); again = 1; break; }
                if (!opening && !picking && in_view() && !down && !pan && ev.wheel.y) { zoom_by(ev.wheel.y > 0 ? 1 : -1, 1); again = 1; } break;
            case SDL_MOUSEBUTTONUP: mx = ev.button.x; my = ev.button.y;
                if (foto || fgrab) { foto_mouse(&ev, at(mx, my)); again = 1; break; }
                if (pan) { if (ev.button.button != (pan == 2 ? SDL_BUTTON_RIGHT : SDL_BUTTON_LEFT)) break; int menu = pan == 2 && !panned; pan = 0; if (menu) { right_button(); hover = -1; draw(); hover = at(mx, my); } again = 1; break; } if (ev.button.button == SDL_BUTTON_LEFT) { release(); again = 1; } break;
        } while (SDL_PollEvent(&ev));
        if (toast_end && SDL_TICKS_PASSED(SDL_GetTicks(), toast_end)) { toast_end = 0; again = 1; }
        if (!saved && !drafted && !down && SDL_TICKS_PASSED(SDL_GetTicks(), changed_at + 8000)) draft();
        if (foto_step()) again = 1;
        if (again) draw();
    }
}
