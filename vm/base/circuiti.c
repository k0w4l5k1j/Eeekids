/* Circuiti: an electric circuits lab. Parts lie on the lines between the dots of a board; the circuit is solved for real (node voltages),
   so bulbs in a row are weaker, side by side they are not, a short circuit is found, and so on.
   Free lab, 12 challenges checked for every position of the switches, 8 pages to try things, and a page on the dangers of mains sockets.
   Values: battery 1.5 V with 0.3 ohm inside, bulb 10 ohm (burns above 3.9 V), fan 15, buzzer 60, LED module 1.8 V + 50 ohm, pencil graphite 10.
   Simplified: a real bulb's resistance changes with heat, and a real LED needs its own resistor (here it is inside). */
#include "kit.h"
#include "suoni.h"
#include "premi.h"
#include "comune.h"

#define SAVEFILE ".circuiti"
#define MARK "EEECIRC1"
#define FULL "Non riesco a salvare: spazio pieno?"
#define NX 8
#define NY 5
#define CELL 72
#define NNODE (NX * NY)
#define NEDGE (NY * (NX - 1) + (NY - 1) * NX)   /* first the flat ones, row by row, then the upright ones */
#define FLAT (NY * (NX - 1))
#define RATE 22050

enum { HOME, LAB, LIST, PLAY, PAGE, SAFE, OPEN };
enum { NONE, WIRE, PILA, LUCE, INTER, TASTO, VENTO, CICA, LED, OGG, NKIND, GOMMA = NKIND };
enum { K_BACK, K_CARD, K_TOOL, K_UNDO, K_CLEAR, K_OPEN, K_SAVE, K_CHAL, K_NEXT, K_PAGE, K_OK, K_FILE, K_MORE, K_OBJ, K_REDO };
enum { GOOD = 0x4cc06a, BAD = 0xff7a8c, DEEP = 0x461a66 };
typedef struct { Uint8 kind, v; } Edge;         /* v: battery, fan, LED 1 = turned round; switch 1 = closed; button 1 = pressed; bulb 1 = burnt; object: which */
#define TURNS(k) ((k) == PILA || (k) == VENTO || (k) == LED)      /* parts with two different ends */
typedef struct { SDL_Rect r; int kind, arg; } Item;

static const char *TNAME[NKIND + 1] = {"", "Filo", "Pila", "Lampadina", "Interruttore", "Pulsante", "Ventilatore", "Cicalino", "LED", "Oggetto", "Gomma"};
static const char *TIP[NKIND + 1] = {"", "Filo: tieni premuto e trascina da un puntino all’altro.", "Pila: dà la spinta, 1,5 volt. Per girarla: freccia tonda o tasto R.", "Lampadina: con poca corrente fa poca luce, con troppa si brucia.",
    "Interruttore: cliccalo per aprire o chiudere il circuito.", "Pulsante: funziona solo mentre lo tieni premuto.", "Ventilatore: gira con la corrente. Per scambiare i fili: freccia tonda.", "Cicalino: suona quando passa la corrente.",
    "LED: passa solo nel verso del triangolo, e vuole 2 pile. Lo giri con la freccia tonda.", "Oggetto: mettilo nel giro e scopri se fa passare la corrente.", "Gomma: clicca quello che vuoi togliere."};
static const char *ONAME[8] = {"La chiave", "La moneta", "Il chiodo", "La mina", "Il righello", "La gomma", "Il legno", "Il vetro"};     /* the first four conduct */
#define CONDUCT 15
#define ASK "Fa passare la corrente?"
static const double OOHM[8] = {.05, .05, .05, 10, 0, 0, 0, 0};          /* 0 = does not conduct */
static const SDL_Color YELLOW = {255, 212, 92, 255};
static const SDL_Rect BOARD = {174, 62, 614, 344}, STRIP = {174, 412, 614, 60};

/* ---------------------------------------------------------------- what is written on challenges and pages
   A plan is a list of parts "kind x y direction value": direction h goes right from the dot, v goes down.
   Kinds: f wire, p battery, l bulb, i switch, t button, m fan, c buzzer, d LED, o object. */
typedef struct { const char *name, *goal, *plan, *win; Uint8 have[NKIND]; } Chal;       /* have: how many of each part in all; 99 = plenty */
enum { NCHAL = 12, NPAGE = 8 };
static const Chal CHAL[NCHAL] = {
    {"Prima luce", "Accendi la lampadina: trascina i fili dalle sue due punte alla pila.", "p3 3h0 l3 1h0", "La corrente esce dalla pila, passa nella lampadina e torna alla pila: è un giro completo, un circuito.", {0, 99, 1, 1}},
    {"Acceso e spento", "Aggiungi l’interruttore: deve accendere e spegnere la luce.", "p3 3h0 l3 1h0 f2 1h0 f2 1v0 f2 2v0 f2 3h0", "L’interruttore aperto taglia il giro, e la corrente si ferma dappertutto, subito.", {0, 99, 1, 1, 1}},
    {"Il campanello", "Il cicalino deve suonare solo mentre premi il pulsante.", "p2 3h0 c4 1h0", "I campanelli delle porte fanno proprio così: il pulsante chiude il giro solo finché lo premi.", {0, 99, 1, 0, 0, 1, 0, 1}},
    {"Più luce!", "Usa due pile e fai brillare la lampadina più forte.", "l3 1h0", "Pile in fila, il + di una verso il − dell’altra: le spinte si sommano, 1,5 + 1,5 = 3 volt.", {0, 99, 2, 1}},
    {"In fila", "Accendi due lampadine in modo che, se ne togli una, si spenga anche l’altra.", "p3 3h0 l2 1h0", "Si chiama circuito in serie: c’è una strada sola, e le due lampadine si dividono la spinta.", {0, 99, 1, 2}},
    {"Fianco a fianco", "Accendi due lampadine: se ne togli una, l’altra deve restare accesa.", "p3 4h0 l3 1h0", "Si chiama circuito in parallelo: ogni lampadina ha la sua strada. Così sono collegate le luci di casa.", {0, 99, 1, 2}},
    {"Due stanze", "Due lampadine e due interruttori: ognuno comanda soltanto la sua luce.", "p3 4h0 l2 1h0 l5 1h0", "Ogni strada ha il suo interruttore: per questo a casa puoi spegnere una stanza sola.", {0, 99, 1, 2, 2}},
    {"Vento al contrario", "Fai girare il ventilatore nell’altro verso, in senso antiorario.", "m3 1h0 p3 3h1 f2 1h0 f2 1v0 f2 2v0 f2 3h0 f4 1h0 f5 1v0 f5 2v0 f4 3h0", "Se scambi il + e il −, la corrente fa il giro al contrario, e il motorino gira al contrario.", {0, 99, 1, 0, 0, 0, 1}},
    {"Il LED testardo", "Accendi il LED. Attento al verso, e ricorda che gli servono due pile.", "d3 1h0 p3 3h0", "Il LED lascia passare la corrente in un verso solo. Fa molta luce e consuma poco.", {0, 99, 2, 0, 0, 0, 0, 0, 1}},
    {"Passa o non passa?", "Clicca l’oggetto nel giro: trova i 4 che fanno passare la corrente.", "p3 3h0 l3 1h0 o5 1v6 f2 1h0 f2 1v0 f2 2v0 f2 3h0 f4 1h0 f5 2v0 f4 3h0", "I metalli e la mina della matita sono conduttori. Plastica, gomma, legno asciutto e vetro sono isolanti.", {0, 12, 1, 1, 0, 0, 0, 0, 0, 1}},
    {"Trova il guasto", "La lampadina deve brillare forte. Qui ci sono due guasti: trovali!", "p2 3h0 p4 3h1 l3 1h1 f3 3h0 f2 1h0 f2 1v0 f2 2v0 f5 3v0 f5 4h0 f6 3v0 f5 3h0 f4 1h0 f5 1h0 f6 1v0 f6 2v0", "Una pila era girata, e la lampadina era bruciata. Chi ripara controlla una cosa alla volta!", {0, 99, 2, 1}},
    {"La casetta", "Un interruttore spegne tutto, l’altro solo il ventilatore. Accendi tutto!", "p3 4h0 l3 2h0 m3 0h0", "Hai costruito l’impianto di una casetta, con il suo interruttore generale!", {0, 99, 1, 1, 2, 0, 1}},
};
static const struct { const char *title, *plan, *txt[3], *tryit; } PAGES[NPAGE] = {
    {"Un giro completo", "p1 3h0 l1 1h0 i0 1v0 f0 1h0 f0 2v0 f0 3h0 f2 1h0 f3 1v0 f3 2v0 f2 3h0", {"La corrente elettrica è fatta di tantissime particelle piccolissime, gli elettroni, che si muovono insieme nei fili.", "Si muovono solo se la strada è un giro completo: dalla pila alla lampadina e di nuovo alla pila.", "Questo giro si chiama circuito."}, "Clicca l’interruttore: apre e chiude il giro."},
    {"La pila", "p1 3h0 m1 1h0 f0 1h0 f0 1v0 f0 2v0 f0 3h0 f2 1h0 f3 1v0 f3 2v0 f2 3h0", {"La pila ha due punte: il più (+) e il meno (−). Dentro, delle sostanze chimiche danno la spinta agli elettroni.", "La spinta si misura in volt: una pila stilo ha 1,5 volt.", "I puntini vanno dal + al −: gli scienziati hanno scelto così. Gli elettroni, in realtà, vanno al contrario!"}, "Gira la pila con la freccia tonda: che cosa succede?"},
    {"In serie", "p1 3h0 l0 1h0 l2 1h0 f1 1h0 f0 1v0 f0 2v0 f0 3h0 f3 1v0 f3 2v0 i2 3h1", {"In serie vuol dire in fila: la corrente ha una strada sola e attraversa tutte le lampadine.", "Le lampadine si dividono la spinta della pila, e fanno meno luce.", "Se una si brucia o la togli, il giro si apre e si spengono tutte."}, "Apri l’interruttore: si spengono insieme."},
    {"In parallelo", "p1 4h0 l1 1h0 l1 3h0 i0 1h1 i0 3h1 f0 1v0 f0 2v0 f0 3v0 f0 4h0 f2 1h0 f3 1v0 f3 2v0 f2 3h0 f3 3v0 f2 4h0", {"In parallelo ogni lampadina ha la sua strada, e riceve tutta la spinta della pila.", "Se ne spegni una, l’altra continua a brillare.", "A casa le luci e le prese sono collegate così. La pila però si scarica più in fretta."}, "Spegni una luce sola."},
    {"Conduce o no?", "p1 3h0 l1 1h0 o0 1v0 f0 1h0 f0 2v0 f0 3h0 f2 1h0 f3 1v0 f3 2v0 f2 3h0", {"Nei conduttori la corrente passa bene: ferro, rame, alluminio, e un po’ anche la mina della matita.", "Negli isolanti non passa: plastica, gomma, vetro, legno asciutto. Per questo i fili sono coperti di plastica.", "Anche il tuo corpo e l’acqua di casa conducono: ecco perché le prese sono pericolose."}, "Scegli un oggetto e provalo."},
    {"Corto circuito", "p1 3h0 l1 1h0 f0 1h0 f0 1v0 f0 2v0 f0 3h0 f2 1h0 f3 1v0 f3 2v0 f2 3h0 i1 2h0 f0 2h0 f2 2h0", {"Se un filo unisce le due punte della pila, la corrente passa quasi tutta di lì, perché è la strada più facile.", "La corrente diventa fortissima: fili e pila si scaldano, e possono bruciare.", "Non farlo mai con una pila vera! A casa, se succede, un interruttore di sicurezza toglie la corrente."}, "Qui è solo un gioco: chiudi l’interruttore."},
    {"Il LED", "p0 3h0 p1 3h0 d1 1h0 f0 1h0 f0 1v0 f0 2v0 f2 1h0 f3 1v0 f3 2v0 f2 3h0", {"Il LED non ha un filo che si scalda: la luce nasce dentro un minuscolo cristallo.", "Per questo resta quasi freddo e consuma molto meno di una lampadina a filo.", "La corrente può passare in un verso solo, quello della freccia."}, "Gira il LED con la freccia tonda."},
    {"Il motorino", "p1 3h0 m1 1h0 t0 1v0 f0 1h0 f0 2v0 f0 3h0 f2 1h0 f3 1v0 f3 2v0 f2 3h0", {"Quando la corrente passa in un filo arrotolato, il filo diventa una calamita.", "Nel motorino questa calamita spinge contro un’altra calamita, e l’asse gira.", "Ci sono motorini nel frullatore, nella lavatrice, nei treni e nelle auto elettriche."}, "Tieni premuto il pulsante."},
};

static SDL_Surface *part_pic[NKIND][8][4], *lamp_pic[5][2], *blade[8], *halo[6], *dot[2], *node_pic[2], *icon[10], *card_pic[4], *socket_pic, *warn_pic, *turn_pic, *obj_pic[8], *mark_pic[2], *home[2], *back[2], *star[2], *base, *thumbs[8];
static int mode = HOME, hover = -1, nitems, tool = WIRE, chal, page, fpage, won, from_page;
static Item items[60];
static Edge brd[NEDGE], undo[40][NEDGE], redo[40][NEDGE];
static int nundo, nredo, tool_v;
static Edge saved[NEDGE];                      /* the board as it was opened or saved: any difference is unsaved work */
static int sel = -1, answer, tested, tool_rev;  /* the object being tried, 1 yes 2 no 0 not in a complete circuit; the tried ones; the next part is put turned */
static char cur[128];                           /* the saved circuit that is on the board */
/* pointer */
static int mx, my, down, down_x, down_y, trail = -1, grab = -1, carry_on, held = -1, over = -1;
static Edge carry;
/* the solved circuit */
static double amp[NEDGE], drop_v[NEDGE], volt[NNODE], pile_amp;
static int lit[NEDGE], shorted, burnt_now, n_on;
/* things that move */
static SDL_Rect dirty[2 * NEDGE + 8];
static int ndirty, frame;
static double phase, spin_a;
static SDL_AudioDeviceID dev;
static int buzzing;
static struct { char mark[8]; Edge lab[NEDGE]; Uint8 done[NCHAL], read[NPAGE], safe, pad; char cur[128]; } keep = {.mark = "CIRC__1"};
static int trace, times;
static Uint32 d_n, d_sum, d_max, a_n, a_sum, a_max;

/* ---------------------------------------------------------------- shapes */
static void rbox(int x, int y, int w, int h, int r, Uint32 c)
{
    for (int v = 0; v < h; v++) {
        double dy = v < r ? r - v - .5 : v >= h - r ? v - (h - r) + .5 : 0, in = dy > 0 ? r - sqrt(SDL_max(0, r * r - dy * dy)) : 0;
        int a = (int)in, cov = (int)((1 - (in - a)) * 255);
        if (y + v < 0 || y + v >= H) continue;
        Uint32 *o = (Uint32 *)((Uint8 *)scr->pixels + (y + v) * scr->pitch);
        if (in > 0) { o[x + a] = mix(o[x + a], c, cov); o[x + w - 1 - a] = mix(o[x + w - 1 - a], c, cov); a++; }
        box(scr, (SDL_Rect){x + a, y + v, w - 2 * a, 1}, c);
    }
}
static void add(int kind, int arg, SDL_Rect r) { if (nitems < (int)SDL_arraysize(items)) items[nitems++] = (Item){r, kind, arg}; }
static int is_hover(void) { return hover == nitems; }
static void pill(int x, int y, int w, int h, const char *s, int kind, int arg, Uint32 c, SDL_Color fg)
{
    TTF_Font *f = h > 40 ? f18 : f16;
    if (is_hover()) { rbox(x - 5, y - 5, w + 10, h + 10, h / 2 + 5, c == SUN ? 0xffffff : SUN); rbox(x - 2, y - 2, w + 4, h + 4, h / 2 + 2, NIGHT); }
    rbox(x, y, w, h, h / 2, c);
    text(f, s, x + w / 2, y + (h - TTF_FontHeight(f)) / 2, fg, 1, w - 12);
    add(kind, arg, (SDL_Rect){x, y, w, h});
}
static int para(TTF_Font *f, const char *s, int x, int y, int w, int lh, SDL_Color c)
{
    char line[400] = "", word[80], trial[500];
    int tw;
    while (*s) {
        int n = (int)strcspn(s, " ");
        snprintf(word, sizeof word, "%.*s", n, s);
        s += n; while (*s == ' ') s++;
        snprintf(trial, sizeof trial, "%s%s%s", line, *line ? " " : "", word);
        TTF_SizeUTF8(f, trial, &tw, NULL);
        if (tw > w && *line) { text(f, line, x, y, c, 0, 0); y += lh; snprintf(line, sizeof line, "%s", word); }
        else snprintf(line, sizeof line, "%.*s", (int)sizeof line - 1, trial);
    }
    if (*line) { text(f, line, x, y, c, 0, 0); y += lh; }
    return y;
}
static void header(const char *title, const char *right)
{
    put((mode == HOME ? home : back)[is_hover()], scr, 12, 2);
    add(K_BACK, 0, (SDL_Rect){20, 10, 118, 44});
    if (mode == PLAY) { char n[20]; snprintf(n, sizeof n, "Sfida %d", chal + 1); text(f18, n, 204, 10, WHITE, 0, 138); text(f15, title, 204, 34, LILAC, 0, 140); }
    else if (mode == LAB) text(f18, title, 204, 21, WHITE, 0, 138); else text(f28, title, 204, 14, WHITE, 0, 350);
    if (right) text(f18, right, 780, 21, WHITE, 2, 0);
}

/* ---------------------------------------------------------------- the board */
static int ox(void) { return mode == PAGE ? 52 : 229; }
static int oy(void) { return mode == PAGE ? 120 : 100; }
static int node_a(int e) { return e < FLAT ? e / (NX - 1) * NX + e % (NX - 1) : e - FLAT; }
static int node_b(int e) { return node_a(e) + (e < FLAT ? 1 : NX); }
static int nx(int n) { return ox() + n % NX * CELL; }
static int ny(int n) { return oy() + n / NX * CELL; }
static int cx(int e) { return (nx(node_a(e)) + nx(node_b(e))) / 2; }
static int cy(int e) { return (ny(node_a(e)) + ny(node_b(e))) / 2; }
static int edge_between(int a, int b)
{
    if (a > b) { int t = a; a = b; b = t; }
    return b == a + 1 && b % NX ? a / NX * (NX - 1) + a % NX : b == a + NX ? FLAT + a : -1;
}
static int node_at(int x, int y, int r)
{
    int i = (int)floor((x - ox()) / (double)CELL + .5), j = (int)floor((y - oy()) / (double)CELL + .5);
    if (i < 0 || j < 0 || i >= NX || j >= NY) return -1;
    return hypot(x - ox() - i * CELL, y - oy() - j * CELL) <= r ? j * NX + i : -1;
}
static int edge_at(int x, int y)                /* the line nearest to the pointer; parts are thick, so they win */
{
    int b = -1;
    double best = 1e9;
    for (int e = 0; e < NEDGE; e++) {
        int u = e < FLAT ? x - cx(e) : y - cy(e), v = e < FLAT ? y - cy(e) : x - cx(e);
        if (brd[e].kind == LUCE && !(e < FLAT ? v > 0 : v < 0)) v = abs(v) < 34 ? v / 3 : v;       /* its glass is on one side */
        double d = SDL_max(0, abs(u) - 24) * 1.5 + abs(v) - (brd[e].kind > WIRE ? 6 : 0);
        if (abs(u) <= CELL / 2 + 4 && abs(v) <= 30 && d < best) { best = d; b = e; }
    }
    return b;
}
static SDL_Rect turn_at(int e)                  /* the round arrow beside a part that can be turned */
{
    int y = cy(e) - 30;
    if (y < 78) y = cy(e) + 30;
    return (SDL_Rect){cx(e) + 16, y - 15, 30, 30};
}
static int on_turn(int e, int x, int y) { SDL_Rect r; if (e < 0 || !TURNS(brd[e].kind)) return 0; r = turn_at(e); return SDL_PointInRect(&(SDL_Point){x, y}, &r); }
static int spot(int x, int y) { return on_turn(over, x, y) ? over : edge_at(x, y); }
static void read_plan(const char *p, Edge *to)
{
    static const char K[] = " fplitmcdo";
    char k, d;
    int x, y, v, n;
    memset(to, 0, NEDGE * sizeof *to);
    while (sscanf(p, " %c%d %d%c%d%n", &k, &x, &y, &d, &v, &n) == 5) {
        int a = y * NX + x, e = edge_between(a, d == 'h' ? a + 1 : a + NX);
        if (e >= 0) to[e] = (Edge){(Uint8)(strchr(K, k) - K), (Uint8)v};
        p += n;
    }
}
static int count(int kind) { int n = 0; for (int e = 0; e < NEDGE; e++) n += brd[e].kind == kind; return n + (carry_on && carry.kind == kind); }
static int left_of(int kind) { return mode != PLAY || CHAL[chal].have[kind] == 99 ? 99 : CHAL[chal].have[kind] - count(kind); }

/* ---------------------------------------------------------------- the electricity */
static double ohm(const Edge *e)                /* 0 = open */
{
    switch (e->kind) {
    case WIRE: return .01;
    case PILA: return .3;
    case LUCE: return e->v ? 0 : 10;
    case INTER: case TASTO: return e->v ? .01 : 0;
    case VENTO: return 15;
    case CICA: return 60;
    case OGG: return OOHM[e->v & 7];
    case LED: return 50;
    }
    return 0;
}
static void solve_board(const Edge *b)          /* fills volt, amp, drop_v; amp is positive from the first dot to the second */
{
    static double m[NNODE][NNODE + 1];
    Uint8 on[NEDGE] = {0};
    for (int turn = 0; turn < 60; turn++) {
        memset(m, 0, sizeof m);
        for (int n = 0; n < NNODE; n++) m[n][n] = 1e-9;
        for (int e = 0; e < NEDGE; e++) {
            double r = ohm(&b[e]), g, i = 0;
            int p = node_a(e), q = node_b(e);
            if (!r || (b[e].kind == LED && !on[e])) continue;
            g = 1 / r;
            if (b[e].kind == PILA) i = (b[e].v ? 1.5 : -1.5) * g;            /* not turned: the + is at the second dot */
            if (b[e].kind == LED) i = (b[e].v ? 1.8 : -1.8) * g;             /* turned: lets the current go from the second dot to the first */
            m[p][p] += g; m[q][q] += g; m[p][q] -= g; m[q][p] -= g;
            if (b[e].kind == PILA) { m[p][NNODE] += i; m[q][NNODE] -= i; }
            else { m[p][NNODE] -= i; m[q][NNODE] += i; }
        }
        for (int c = 0; c < NNODE; c++) {
            int best = c;
            for (int r = c + 1; r < NNODE; r++) if (fabs(m[r][c]) > fabs(m[best][c])) best = r;
            if (best != c) for (int k = c; k <= NNODE; k++) { double t = m[c][k]; m[c][k] = m[best][k]; m[best][k] = t; }
            for (int r = c + 1; r < NNODE; r++) if (m[r][c]) { double f = m[r][c] / m[c][c]; for (int k = c; k <= NNODE; k++) if (m[c][k]) m[r][k] -= f * m[c][k]; }
        }
        for (int r = NNODE - 1; r >= 0; r--) { double s = m[r][NNODE]; for (int k = r + 1; k < NNODE; k++) s -= m[r][k] * volt[k]; volt[r] = s / m[r][r]; }
        int worst = -1;                         /* one LED at a time changes between "lets through" and "does not" */
        double bad = 1e-6;
        for (int e = 0; e < NEDGE; e++) if (b[e].kind == LED) {
            double v = (volt[node_a(e)] - volt[node_b(e)]) * (b[e].v ? -1 : 1) - 1.8;
            if (on[e] ? -v > bad : v > bad) { bad = fabs(v); worst = e; }
        }
        if (worst < 0) break;
        on[worst] ^= 1;
    }
    for (int e = 0; e < NEDGE; e++) {
        double r = ohm(&b[e]), v = volt[node_a(e)] - volt[node_b(e)];
        drop_v[e] = v;
        amp[e] = !r ? 0 : b[e].kind == PILA ? (v + (b[e].v ? -1.5 : 1.5)) / r : b[e].kind == LED ? (on[e] ? (v + (b[e].v ? 1.8 : -1.8)) / r : 0) : v / r;
        if (fabs(amp[e]) < 1e-5) amp[e] = 0;
    }
}
static int power(const Edge *b, int e)          /* how well a part works now: 0 not, 1-3 for a bulb, 4 too much; the fan's sign is its direction */
{
    double v = fabs(drop_v[e]);
    switch (b[e].kind) {
    case LUCE: return b[e].v || v < .3 ? 0 : v < 1 ? 1 : v < 2 ? 2 : v <= 3.9 ? 3 : 4;
    case VENTO: return v < .55 ? 0 : (amp[e] > 0) != b[e].v ? 1 : -1;
    case CICA: return v >= .9;
    case LED: return fabs(amp[e]) > .002;
    }
    return 0;
}
static void sound(void);
static void work_out(void)                      /* after every change */
{
    burnt_now = 0;
    for (int again = 1; again; ) {
        again = 0;
        solve_board(brd);
        for (int e = 0; e < NEDGE; e++) if (power(brd, e) == 4) { brd[e].v = 1; burnt_now++; again = 1; break; }    /* one at a time, as it would happen */
    }
    shorted = n_on = 0; pile_amp = 0;
    for (int e = 0; e < NEDGE; e++) {
        lit[e] = power(brd, e);
        n_on += lit[e] != 0;
        if (brd[e].kind == PILA) { pile_amp = SDL_max(pile_amp, fabs(amp[e])); if (fabs(amp[e]) > 3.5) shorted = 1; }
    }
    if (burnt_now) say("Troppa spinta: la lampadina si è bruciata!");
    sound();
}

/* does the object let the current through? Only a circuit that would be complete with a wire in its place can tell */
static void try_object(void)
{
    Edge b[NEDGE];
    answer = 0;
    if (sel < 0 || brd[sel].kind != OGG) { sel = -1; return; }
    memcpy(b, brd, sizeof b);
    b[sel] = (Edge){WIRE, 0};
    solve_board(b);
    if (fabs(amp[sel]) > 1e-3) { answer = OOHM[brd[sel].v] ? 1 : 2; tested |= 1 << brd[sel].v; }
    solve_board(brd);
}

/* ---------------------------------------------------------------- challenges: tried for every position of the switches */
static int same(int kind, int *e) { int n = 0; for (int i = 0; i < NEDGE; i++) if (brd[i].kind == kind && n < 4) e[n++] = i; return n; }
static int short_in(const Edge *b) { for (int e = 0; e < NEDGE; e++) if (b[e].kind == PILA && fabs(amp[e]) > 3.5) return 1; return 0; }
static int check(void)
{
    int l[4], s[4], w[4], nl = same(LUCE, l), ns = same(INTER, s), nw = same(VENTO, w), ok = 0;
    int c[4], t[4], nc = same(CICA, c), nt = same(TASTO, t), bad = 0;
    Edge b[NEDGE];
    if (shorted || carry_on) return 0;
    memcpy(b, brd, sizeof b);
    switch (chal) {
    case 0: return nl == 1 && lit[l[0]] > 0;
    case 9: { int o[4], no = same(OGG, o); return nl == 1 && no == 1 && lit[l[0]] > 0 && fabs(amp[o[0]]) > .01 && (tested & CONDUCT) == CONDUCT; }     /* through the thing, not through a wire in its place */
    case 1:
        if (nl != 1 || ns != 1 || !lit[l[0]]) return 0;
        b[s[0]].v = 0; solve_board(b); ok = !power(b, l[0]) && !short_in(b); break;
    case 2:
        if (nc != 1 || nt != 1 || !lit[c[0]] || !brd[t[0]].v) return 0;
        b[t[0]].v = 0; solve_board(b); ok = !power(b, c[0]) && !short_in(b); break;
    case 3: case 10: return nl == 1 && lit[l[0]] == 3;
    case 4: case 5:
        if (nl != 2 || !lit[l[0]] || !lit[l[1]]) return 0;
        ok = 1;
        for (int k = 0; k < 2; k++) { memcpy(b, brd, sizeof b); b[l[k]].kind = NONE; solve_board(b); if ((power(b, l[!k]) > 0) != (chal == 5)) ok = 0; }
        break;
    case 6: {                                   /* bulb 0 follows one switch, bulb 1 the other */
        int as = 1, cross = 1;
        if (nl != 2 || ns != 2 || !lit[l[0]] || !lit[l[1]]) return 0;
        for (int k = 0; k < 4; k++) {
            b[s[0]].v = k & 1; b[s[1]].v = k >> 1; solve_board(b); bad |= short_in(b);
            int x = power(b, l[0]) > 0, y = power(b, l[1]) > 0;
            if (x != (k & 1) || y != k >> 1) as = 0;
            if (y != (k & 1) || x != k >> 1) cross = 0;
        }
        ok = !bad && (as || cross); break; }
    case 7: return nw == 1 && lit[w[0]] == -1;
    case 8: { int d[4], nd = same(LED, d); return nd == 1 && lit[d[0]]; }
    case 11: {
        int one = 1, two = 1;                   /* the main switch is the first or the second */
        if (nl != 1 || nw != 1 || ns != 2 || !lit[l[0]] || !lit[w[0]]) return 0;
        for (int k = 0; k < 4; k++) {
            int p = k & 1, q = k >> 1;
            b[s[0]].v = p; b[s[1]].v = q; solve_board(b); bad |= short_in(b);
            int x = power(b, l[0]) > 0, y = power(b, w[0]) != 0;
            if (x != p || y != (p && q)) one = 0;
            if (x != q || y != (p && q)) two = 0;
        }
        ok = !bad && (one || two); break; }
    }
    solve_board(brd);
    return ok;
}

/* ---------------------------------------------------------------- saving */
static void file_name(char *p, size_t n) { const char *h = getenv("HOME"); snprintf(p, n, "%s/" SAVEFILE, h ? h : "/tmp"); }
static void clean(Edge *b)                      /* never trust a file */
{
    for (int e = 0; e < NEDGE; e++) {
        if (b[e].kind >= NKIND) b[e] = (Edge){0, 0};
        b[e].v = b[e].kind == WIRE || b[e].kind == TASTO ? 0 : b[e].kind == OGG ? b[e].v & 7 : b[e].v & 1;
    }
}
static void load_keep(void)
{
    char p[700];
    typeof(keep) k;
    file_name(p, sizeof p);
    FILE *f = fopen(p, "rb");
    if (!f) return;
    memset(&k, 0, sizeof k);
    if (fread(&k, 1, sizeof k, f) >= offsetof(typeof(keep), cur) && !memcmp(k.mark, keep.mark, 8)) {
        k.cur[sizeof k.cur - 1] = 0;
        if (strchr(k.cur, '/')) *k.cur = 0;
        clean(k.lab); keep = k; }
    fclose(f);
}
static int unsaved(void)                        /* opening a switch is not work */
{
    int any = carry_on, diff = carry_on;
    for (int e = 0; e < NEDGE; e++) {
        any |= brd[e].kind != NONE;
        diff |= brd[e].kind != saved[e].kind || (brd[e].v != saved[e].v && brd[e].kind != INTER && brd[e].kind != TASTO && brd[e].kind != LUCE);
    }
    return any && diff;
}
static void store_keep(void)
{
    char p[700], t[720];
    if (mode == LAB) {                          /* the lab in the file is the hidden draft: only work that was not saved */
        if (unsaved()) { memcpy(keep.lab, brd, sizeof brd); if (carry_on && grab >= 0) keep.lab[grab] = carry; snprintf(keep.cur, sizeof keep.cur, "%s", cur); }
        else { memset(keep.lab, 0, sizeof keep.lab); *keep.cur = 0; }
    }
    file_name(p, sizeof p);
    snprintf(t, sizeof t, "%s.tmp", p);
    FILE *f = fopen(t, "wb");
    int ok = f && fwrite(&keep, sizeof keep, 1, f) == 1 && !fflush(f) && !fsync(fileno(f));
    if (f && fclose(f)) ok = 0;
    if (!ok || rename(t, p)) { fprintf(stderr, "saving %s failed\n", p); unlink(t); }
}
static int is_circuit(const char *n) { const char *x = strrchr(n, '.'); return *n != '.' && x && !strcasecmp(x, ".png") && work_data(n, NULL, 0, MARK); }
static void remember(void)
{
    if (nundo == (int)SDL_arraysize(undo)) memmove(undo, undo + 1, sizeof undo - sizeof *undo), nundo--;
    memcpy(undo[nundo++], brd, sizeof brd); nredo = 0;
}
static void thumb_page(void)
{
    char p[1100];
    for (int i = 0; i < 6; i++) {
        SDL_FreeSurface(thumbs[i]); thumbs[i] = NULL;
        if (fpage * 6 + i >= nworks) continue;
        snprintf(p, sizeof p, "%s/%s", workdir, works[fpage * 6 + i].name);
        SDL_Surface *s = IMG_Load(p), *c = s ? SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ARGB8888, 0) : NULL;
        SDL_FreeSurface(s);
        if (c && c->w <= 2000 && c->h <= 2000) thumbs[i] = smaller(c, 200, 112);
        SDL_FreeSurface(c);
    }
}

/* ---------------------------------------------------------------- the buzzer */
static void feed(void)
{
    static double t;
    Sint16 w[RATE / 10];
    if (!dev || !buzzing) return;
    while (SDL_GetQueuedAudioSize(dev) < sizeof w * 2) {
        for (int i = 0; i < RATE / 10; i++, t += 1.0 / RATE) w[i] = (Sint16)(5200 * (sin(2 * M_PI * 880 * t) + .5 * sin(2 * M_PI * 1760 * t) + .3 * sin(2 * M_PI * 2640 * t)));
        SDL_QueueAudio(dev, w, sizeof w);
    }
}
static void sound(void)
{
    static int tried;
    int want = 0;
    for (int e = 0; e < NEDGE; e++) want |= brd[e].kind == CICA && lit[e];
    if (want == buzzing) return;
    if (want && !tried) {
        SDL_AudioSpec s = {.freq = RATE, .format = AUDIO_S16SYS, .channels = 1, .samples = 1024};
        tried = 1;
        if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) dev = SDL_OpenAudioDevice(NULL, 0, &s, NULL, 0);
        if (!dev) fprintf(stderr, "sound: %s\n", SDL_GetError());
    }
    buzzing = want;
    if (!dev) return;
    SDL_ClearQueuedAudio(dev);
    feed();
    SDL_PauseAudioDevice(dev, !want);
}
static void quiet(void) { buzzing = 0; if (dev) { SDL_PauseAudioDevice(dev, 1); SDL_ClearQueuedAudio(dev); } }

/* ---------------------------------------------------------------- drawing the board */
static SDL_Surface *look(const Edge *e, int upright, int l)
{
    switch (e->kind) {
    case LUCE: return lamp_pic[e->v ? 4 : l][upright];
    case PILA: return part_pic[PILA][0][upright + 2 * e->v];
    case VENTO: return part_pic[VENTO][0][upright + 2 * e->v];
    case LED: return part_pic[LED][l != 0][upright + 2 * e->v];
    case CICA: return part_pic[CICA][l != 0][upright];
    default: return part_pic[e->kind][e->v & 7][upright];
    }
}
static void centred(SDL_Surface *s, int x, int y) { put(s, scr, x - s->w / 2, y - s->h / 2); }
static void draw_board(SDL_Rect clip)
{
    int cols = mode == PAGE ? 4 : NX;
    SDL_SetClipRect(scr, &clip);
    for (int e = 0; e < NEDGE; e++) {           /* the light first, below everything */
        int up = e >= FLAT, x = cx(e), y = cy(e);
        if (brd[e].kind == LUCE && lit[e]) centred(halo[lit[e]], x + (up ? 20 : 0), y - (up ? 0 : 20));
        if (brd[e].kind == LED && lit[e]) centred(halo[4], x, y);
        if (brd[e].kind == PILA && fabs(amp[e]) > 3.5) centred(halo[5], x, y);
    }
    for (int n = 0; n < NNODE; n++) if (n % NX < cols) centred(node_pic[0], nx(n), ny(n));
    for (int e = 0; e < NEDGE; e++) if (brd[e].kind == WIRE) {
        SDL_Rect a = e < FLAT ? (SDL_Rect){nx(node_a(e)), cy(e) - 4, CELL, 9} : (SDL_Rect){cx(e) - 4, ny(node_a(e)), 9, CELL}, b = a;
        if (e < FLAT) { b.y += 2; b.h = 5; } else { b.x += 2; b.w = 5; }
        box(scr, a, 0x2a86d0); box(scr, b, 0x4db2ff);
    }
    for (int e = 0; e < NEDGE; e++) if (brd[e].kind > WIRE) centred(look(&brd[e], e >= FLAT, brd[e].kind == VENTO ? 0 : lit[e]), cx(e), cy(e));
    for (int n = 0; n < NNODE; n++) {           /* where something is joined */
        int j = 0;
        for (int e = 0; e < NEDGE && !j; e++) j = brd[e].kind && (node_a(e) == n || node_b(e) == n);
        if (j) centred(node_pic[1], nx(n), ny(n));
    }
    SDL_SetClipRect(scr, NULL);
}
static void mark_dirty(SDL_Rect r)
{
    SDL_Rect all = {0, 0, W, H};
    if (ndirty < (int)SDL_arraysize(dirty) && SDL_IntersectRect(&r, &all, &r)) dirty[ndirty++] = r;
}
static int with_board(void) { return mode == LAB || mode == PLAY || mode == PAGE; }
static int moving(void)
{
    if (!with_board()) return 0;
    for (int e = 0; e < NEDGE; e++) if ((brd[e].kind == WIRE && fabs(amp[e]) > 1e-3) || (brd[e].kind == VENTO && lit[e])) return 1;
    return 0;
}
/* everything that moves goes over the finished picture, which is kept in "base"; only those small pieces are sent to the screen */
static void live(int all)
{
    static SDL_Rect sent[SDL_arraysize(dirty) * 2];
    int n = 0;
    if (!(scr = SDL_GetWindowSurface(win))) return;
    Uint32 t0 = SDL_GetTicks();
    for (int i = 0; i < ndirty; i++) { SDL_BlitSurface(base, &dirty[i], scr, &(SDL_Rect){dirty[i].x, dirty[i].y, 0, 0}); sent[n++] = dirty[i]; }
    ndirty = 0;
    for (int e = 0; e < NEDGE; e++) {
        int up = e >= FLAT, x = cx(e), y = cy(e);
        if (brd[e].kind == WIRE && fabs(amp[e]) > 1e-3) {
            double k = shorted && fabs(amp[e]) > 3 ? 3 : SDL_clamp(fabs(amp[e]) / .14, .5, 2), p = fmod(phase * k, 1);
            if (amp[e] < 0) p = 1 - p;
            mark_dirty(up ? (SDL_Rect){x - 6, y - CELL / 2 - 6, 12, CELL + 12} : (SDL_Rect){x - CELL / 2 - 6, y - 6, CELL + 12, 12});
            for (int i = 0; i < 3; i++) {
                int u = (int)((i + p) * CELL / 3) - CELL / 2;
                put(dot[fabs(amp[e]) > 3], scr, x + (up ? 0 : u) - 6, y + (up ? u : 0) - 6);
            }
        }
        if (brd[e].kind == VENTO) {
            double a = lit[e] ? fmod(spin_a * lit[e] * SDL_clamp(fabs(drop_v[e]) / 1.4, .5, 1.8), 8) : 2;
            mark_dirty((SDL_Rect){x - 25, y - 25, 50, 50});
            centred(blade[(int)(a < 0 ? a + 8 : a) & 7], x, y);
        }
    }
    if (carry_on) {                             /* the part in hand, and where it would go */
        int e = SDL_PointInRect(&(SDL_Point){mx, my}, &BOARD) ? edge_at(mx, my) : -1, up = e >= FLAT;
        SDL_Surface *s = look(&carry, up, 0);
        if (e >= 0) {
            SDL_Rect r = up ? (SDL_Rect){cx(e) - 5, ny(node_a(e)) + 8, 10, CELL - 16} : (SDL_Rect){nx(node_a(e)) + 8, cy(e) - 5, CELL - 16, 10};
            box(scr, r, brd[e].kind <= WIRE ? SUN : BAD); mark_dirty(r);
        }
        centred(s, mx, my);
        mark_dirty((SDL_Rect){mx - s->w / 2, my - s->h / 2, s->w, s->h});
    } else if (over >= 0 && !down && mode != PAGE) {
        int up = over >= FLAT;
        if (tool == GOMMA || brd[over].kind > WIRE) {
            Uint32 c = tool == GOMMA ? BAD : SUN;
            int glass = brd[over].kind == LUCE ? 12 : 0;
            SDL_Rect r = {cx(over) - 39 + (up ? glass : 0), cy(over) - 39 - (up ? 0 : glass), 78, 78};
            for (int i = 0; i < 4; i++) { SDL_Rect q = i < 2 ? (SDL_Rect){r.x + 6, r.y + i * 75, 66, 3} : (SDL_Rect){r.x + (i - 2) * 75, r.y + 6, 3, 66}; box(scr, q, c); mark_dirty(q); }
        } else if (tool != WIRE && left_of(tool) > 0) {
            Edge g = {(Uint8)tool, (Uint8)(tool == OGG ? tool_v : tool_rev && TURNS(tool))};
            SDL_Surface *s = look(&g, up, 0);
            SDL_SetSurfaceAlphaMod(s, 130); centred(s, cx(over), cy(over)); SDL_SetSurfaceAlphaMod(s, 255);
            mark_dirty((SDL_Rect){cx(over) - 40, cy(over) - 40, 80, 80});
        } else if (tool == WIRE && brd[over].kind == NONE) {
            SDL_Rect r = up ? (SDL_Rect){cx(over) - 3, ny(node_a(over)) + 8, 6, CELL - 16} : (SDL_Rect){nx(node_a(over)) + 8, cy(over) - 3, CELL - 16, 6};
            box(scr, r, 0x2a86d0); mark_dirty(r);
        }
    }
    if (over >= 0 && !down && TURNS(brd[over].kind) && tool != GOMMA) { SDL_Rect r = turn_at(over); put(turn_pic, scr, r.x, r.y); mark_dirty(r); }
    if (all) return;
    for (int i = 0; i < ndirty; i++) sent[n++] = dirty[i];
    if (n) SDL_UpdateWindowSurfaceRects(win, sent, n);
    t0 = SDL_GetTicks() - t0; a_n++; a_sum += t0; a_max = SDL_max(a_max, t0);
}

/* ---------------------------------------------------------------- screens */
static void comma(char *s) { for (; *s; s++) if (*s == '.' && s[1] >= '0' && s[1] <= '9') *s = ','; }
static const char *status(void)
{
    static char s[160];
    int l[4] = {0}, burnt = 0, led_back = 0, np = count(PILA), loads = 0;
    for (int e = 0; e < NEDGE; e++) {
        if (brd[e].kind == LUCE) { l[SDL_clamp(lit[e], 0, 3)]++; burnt += brd[e].v; }
        if (brd[e].kind == LED && !lit[e] && drop_v[e] * (brd[e].v ? -1 : 1) < -.5) led_back = 1;
        loads += brd[e].kind == LUCE || brd[e].kind == VENTO || brd[e].kind == CICA || brd[e].kind == LED;
    }
    if (shorted) return "Corto circuito! La corrente torna subito alla pila, che si scalda. Pericolo!";
    if (mode == PLAY && chal == 10 && !n_on) return "Niente corrente: controlla un pezzo alla volta.";
    if (burnt) return "Una lampadina è bruciata. Cliccala per cambiarla, e usa meno pile.";
    if (led_back) return "Il LED è al contrario: la corrente non passa. Cliccalo per girarlo.";
    if (n_on) {
        int on = l[1] + l[2] + l[3];
        if (on && on < n_on) return "Funziona! La corrente fa il giro completo.";
        if (on > 1) { snprintf(s, sizeof s, l[1] == on ? "%d lampadine accese, ma si dividono la spinta: poca luce." : "%d lampadine accese!", on); return s; }
        if (on) return l[3] ? "La lampadina brilla forte!" : l[2] ? "La lampadina è accesa: la corrente fa il giro completo." : "La lampadina fa poca luce: arriva poca spinta.";
        return "Funziona! La corrente fa il giro completo.";
    }
    if (!np) return loads ? "Manca la pila: senza spinta la corrente non parte." : "Metti una pila, una lampadina e i fili per collegarle.";
    if (!loads) return "Ora metti qualcosa da far funzionare: una lampadina, per esempio.";
    if (count(LED) && pile_amp < 1e-3 && np == 1) return "Niente corrente. Al LED servono 2 pile, e un giro completo.";
    if (pile_amp > 1e-3) return "Passa un po’ di corrente, ma troppo poca.";
    if (np > 1) return "Niente corrente: il giro è aperto, oppure le pile spingono l’una contro l’altra.";
    return "Niente corrente: il giro non è completo. Segui i fili con lo sguardo.";
}
static const char *object_words(void)
{
    static char s[120];
    if (!answer) return mode == PLAY ? "Prima completa il giro." : "Completa il giro e lo scopri.";
    if (mode == PLAY && chal == 9) { int n = 0; for (int i = 0; i < 4; i++) n += tested >> i & 1; snprintf(s, sizeof s, "%s: %s Trovati: %d di 4", ONAME[brd[sel].v], answer == 1 ? "sì!" : "no.", n); }
    else snprintf(s, sizeof s, answer == 1 ? "%s: sì, passa!" : "%s: no, si ferma.", ONAME[brd[sel].v]);
    return s;
}
static void draw_objects(int x, int y, int w)   /* the question, and the eight things to try */
{
    if (mode != PAGE) {
        rbox(STRIP.x, STRIP.y, STRIP.w, STRIP.h, 18, PLUM);
        text(f18, ASK, STRIP.x + 14, STRIP.y + 7, YELLOW, 0, 218);
        text(f15, object_words(), STRIP.x + 14, STRIP.y + 33, answer == 1 ? (SDL_Color){140, 235, 165, 255} : answer ? (SDL_Color){255, 170, 182, 255} : WHITE, 0, 220);
    }
    for (int i = 0; i < 8; i++, x += w) {
        rbox(x, y, w - 4, 46, 11, brd[sel].v == i ? SUN : is_hover() ? MAUVE : NIGHT);
        put(obj_pic[i], scr, x + (w - 4 - 40) / 2, y + 3);
        if (tested >> i & 1) put(mark_pic[OOHM[i] == 0], scr, x + w - 20, y + 30);
        add(K_OBJ, i, (SDL_Rect){x, y, w - 4, 46});
    }
}
static void draw_strip(void)
{
    char s[200];
    if (mode == PLAY && won) {
        rbox(STRIP.x, STRIP.y, STRIP.w, STRIP.h, 18, SUN);
        para(f15, CHAL[chal].win, STRIP.x + 16, STRIP.y + 11, 440, 19, DARK);
        pill(STRIP.x + 468, STRIP.y + 10, 134, 40, chal + 1 < NCHAL ? "Avanti" : "Alle sfide", K_NEXT, 0, NIGHT, WHITE);
        return;
    }
    if (sel >= 0 && !toast_end && !shorted) { draw_objects(STRIP.x + 236, STRIP.y + 7, 46); return; }
    if (toast_end) {                            /* messages go here, so that they never cover the circuit */
        rbox(STRIP.x, STRIP.y, STRIP.w, STRIP.h, 18, SUN);
        text(f18, toast, STRIP.x + STRIP.w / 2, STRIP.y + 19, DARK, 1, STRIP.w - 24);
        return;
    }
    rbox(STRIP.x, STRIP.y, STRIP.w, STRIP.h, 18, shorted ? 0xa3263c : PLUM);
    const char *top = mode == PLAY ? CHAL[chal].goal : TIP[tool], *low = status();
    if (over >= 0 && brd[over].kind > WIRE && mode == LAB) {
        const Edge *e = &brd[over];
        double v = e->kind == PILA || !ohm(e) ? 0 : fabs(drop_v[over]);
        if (e->kind == OGG) snprintf(s, sizeof s, "%s. Cliccalo, poi scegli che cosa provare.", ONAME[e->v & 7]);
        else if (lit[over] || (v > .05 && e->kind != INTER && e->kind != TASTO)) { snprintf(s, sizeof s, "%s: riceve %.1f volt, passano %.0f milliampere.", TNAME[e->kind], v, fabs(amp[over]) * 1000); comma(s); }
        else snprintf(s, sizeof s, "%s", TIP[e->kind]);
        top = s;
    }
    if (mode == PLAY && over >= 0 && !lit[over] && TURNS(brd[over].kind)) low = "Per girarlo clicca la freccia tonda, oppure premi R.";
    int w;
    TTF_SizeUTF8(f16, top, &w, NULL);
    text(w > STRIP.w - 28 ? f15 : f16, top, STRIP.x + 16, STRIP.y + 9, YELLOW, 0, STRIP.w - 26);
    text(f15, low, STRIP.x + 16, STRIP.y + 33, WHITE, 0, STRIP.w - 26);
}
static void bar(int i, int kind, int on) { SDL_Rect r = barra_tasto(i, is_hover(), on); if (on) add(kind, 0, r); }
static void draw_bench(void)
{
    char s[40];
    box(scr, (SDL_Rect){0, 0, W, H}, NIGHT);
    char t[140];
    snprintf(t, sizeof t, "%s", mode == PLAY ? CHAL[chal].name : *cur ? cur : "Laboratorio");
    if (mode == LAB && *cur) nome_corto(t);
    header(t, NULL);
    bar(B_UNDO, K_UNDO, nundo); bar(B_REDO, K_REDO, nredo);
    if (mode == LAB) { bar(B_NEW, K_CLEAR, 1); bar(B_OPEN, K_OPEN, 1); bar(B_SAVE, K_SAVE, 1); }
    else pill(652, 10, 134, 44, "Ricomincia", K_CLEAR, 0, 0xffffff, DARK);
    int y = 62;
    for (int k = WIRE; k <= GOMMA; k++) {
        int have = k == GOMMA ? 99 : left_of(k);
        if (mode == PLAY && k < GOMMA && !CHAL[chal].have[k]) continue;
        rbox(12, y, 154, 38, 14, tool == k ? SUN : is_hover() ? MAUVE : PLUM);
        put(icon[k - 1], scr, 14, y + 2);
        text(f15, TNAME[k], 59, y + 9, tool == k ? DARK : have > 0 ? WHITE : (SDL_Color){150, 120, 178, 255}, 0, have < 99 ? 90 : 104);
        if (have < 99) { snprintf(s, sizeof s, "%d", have); text(f16, s, 160, y + 9, tool == k ? DARK : YELLOW, 2, 0); }
        add(K_TOOL, k, (SDL_Rect){12, y, 154, 38});
        y += 41;
    }
    rbox(BOARD.x, BOARD.y, BOARD.w, BOARD.h, 22, DEEP);
    draw_board(BOARD);
    draw_strip();
}
static void draw_home(void)
{
    static const char *N[4] = {"Laboratorio", "Sfide", "Scopri", "Attenti alle prese!"}, *S[4] = {"Costruisci quello che vuoi", NULL, NULL, "Regole che salvano la vita"};
    char s[60];
    int d = 0, r = 0;
    for (int i = 0; i < NCHAL; i++) d += keep.done[i] != 0;
    for (int i = 0; i < NPAGE; i++) r += keep.read[i] != 0;
    box(scr, (SDL_Rect){0, 0, W, H}, NIGHT);
    header("Circuiti", NULL);
    for (int i = 0; i < 4; i++) {
        int x = 60 + i % 2 * 350, y = 76 + i / 2 * 196;
        if (is_hover()) { rbox(x - 6, y - 6, 342, 192, 28, SUN); rbox(x - 2, y - 2, 334, 184, 24, NIGHT); }
        rbox(x, y, 330, 180, 22, is_hover() ? MAUVE : PLUM);
        put(card_pic[i], scr, x + 110, y + 12);
        text(f20, N[i], x + 165, y + 108, WHITE, 1, 310);
        if (i == 1) snprintf(s, sizeof s, "Risolte: %d di %d", d, NCHAL);
        if (i == 2) snprintf(s, sizeof s, "Pagine lette: %d di %d", r, NPAGE);
        text(f16, S[i] ? S[i] : s, x + 165, y + 140, LILAC, 1, 310);
        add(K_CARD, i, (SDL_Rect){x, y, 330, 180});
    }
}
static void draw_list(void)
{
    char s[20];
    int d = 0;
    for (int i = 0; i < NCHAL; i++) d += keep.done[i] != 0;
    box(scr, (SDL_Rect){0, 0, W, H}, NIGHT);
    snprintf(s, sizeof s, "%d di %d", d, NCHAL);
    header("Sfide", s);
    for (int i = 0; i < NCHAL; i++) {
        int x = 20 + i % 4 * 192, y = 74 + i / 4 * 132;
        if (is_hover()) { rbox(x - 5, y - 5, 194, 130, 23, SUN); rbox(x - 2, y - 2, 188, 124, 20, NIGHT); }
        rbox(x, y, 184, 120, 18, is_hover() ? MAUVE : PLUM);
        snprintf(s, sizeof s, "%d", i + 1);
        text(f28, s, x + 18, y + 20, YELLOW, 0, 0);
        put(star[keep.done[i] != 0], scr, x + 126, y + 16);
        text(f16, CHAL[i].name, x + 92, y + 82, WHITE, 1, 176);
        add(K_CHAL, i, (SDL_Rect){x, y, 184, 120});
    }
}
static void draw_page(void)
{
    char s[20], tr[120];
    box(scr, (SDL_Rect){0, 0, W, H}, NIGHT);
    snprintf(s, sizeof s, "%d di %d", page + 1, NPAGE);
    header("Scopri", s);
    rbox(14, 66, 292, 400, 22, DEEP);
    draw_board((SDL_Rect){14, 66, 292, 400});
    rbox(318, 66, 468, 340, 22, PLUM);
    text(f28, PAGES[page].title, 340, 76, YELLOW, 0, 0);
    int y = 118;
    for (int i = 0; i < 3; i++) y = para(f16, PAGES[page].txt[i], 340, y, 428, 21, WHITE) + 8;
    rbox(332, 354, 440, 42, 16, shorted ? 0xa3263c : NIGHT);
    const char *tip = PAGES[page].tryit;
    if (sel >= 0) {
        text(f18, ASK, 340, 274, YELLOW, 0, 0);
        draw_objects(338, 300, 54);
        if (answer) { snprintf(tr, sizeof tr, "%s Provane un altro.", object_words()); tip = tr; }
    }
    text(f16, tip, 552, 364, YELLOW, 1, 428);
    if (page) pill(318, 418, 150, 46, "Prima", K_PAGE, -1, 0xffffff, DARK);
    pill(636, 418, 150, 46, page + 1 < NPAGE ? "Dopo" : "Fine", K_PAGE, 1, SUN, DARK);
}
static void draw_safe(void)
{
    static const char *R[6] = {"Non infilare mai niente nelle prese, nemmeno le dita.", "Niente apparecchi elettrici vicino all’acqua o con le mani bagnate.", "Filo rotto o spina rovinata? Non toccare: chiama un adulto.", "Per staccare la spina tira la spina, mai il filo.",
        "Se qualcuno prende la scossa non toccarlo: chiama un adulto e il 112.", "I tuoi esperimenti: solo con le pile, mai con le prese."};
    box(scr, (SDL_Rect){0, 0, W, H}, NIGHT);
    header("Attenti alle prese!", NULL);
    rbox(14, 66, 772, 120, 22, SUN);
    put(socket_pic, scr, 24, 71);
    text(f28, "Con le prese non si gioca", 190, 78, DARK, 0, 0);
    para(f16, "Una pila ha 1,5 volt. La presa di casa ne ha 230: oltre 150 volte di più! La corrente può attraversare il corpo, bruciare e anche uccidere.", 190, 114, 480, 21, DARK);
    put(warn_pic, scr, 684, 86);
    for (int i = 0; i < 6; i++) {
        char s[4];
        int y = 196 + i * 36;
        disc(scr, 38, y + 15, 14, i == 5 ? GOOD : BAD);
        snprintf(s, sizeof s, "%d", i + 1);
        text(f16, s, 38, y + 5, DARK, 1, 0);
        text(f16, R[i], 64, y + 5, WHITE, 0, 716);
    }
    pill(300, 420, 200, 48, "Ho capito", K_OK, 0, SUN, DARK);
}
static void draw_open(void)
{
    char s[140];
    box(scr, (SDL_Rect){0, 0, W, H}, NIGHT);
    header("I miei circuiti", NULL);
    if (!nworks) text(f20, "Qui trovi i circuiti che salvi.", W / 2, 220, LILAC, 1, 0);
    for (int i = 0; i < 6 && fpage * 6 + i < nworks; i++) {
        int x = 40 + i % 3 * 246, y = 76 + i / 3 * 166;
        rbox(x, y, 228, 156, 18, is_hover() ? SUN : PLUM);
        SDL_Color c = is_hover() ? DARK : WHITE;
        if (thumbs[i]) put(thumbs[i], scr, x + 114 - thumbs[i]->w / 2, y + 10);
        snprintf(s, sizeof s, "%s", works[fpage * 6 + i].name);
        nome_corto(s);
        text(f15, s, x + 114, y + 128, c, 1, 210);
        add(K_FILE, i, (SDL_Rect){x, y, 228, 156});
    }
    if (fpage) pill(230, 420, 150, 46, "Prima", K_MORE, -1, 0xffffff, DARK);
    if ((fpage + 1) * 6 < nworks) pill(420, 420, 150, 46, "Dopo", K_MORE, 1, 0xffffff, DARK);
}
static void draw(void)
{
    if (!(scr = SDL_GetWindowSurface(win))) return;
    Uint32 t = SDL_GetTicks();
    nitems = 0;
    switch (mode) { case HOME: draw_home(); break; case LIST: draw_list(); break; case PAGE: draw_page(); break; case SAFE: draw_safe(); break; case OPEN: draw_open(); break; default: draw_bench(); }
    if (mode != LAB && mode != PLAY) draw_toast(W / 2, mode == PAGE ? 420 : 414);
    ndirty = 0;
    if (with_board()) { SDL_BlitSurface(scr, NULL, base, NULL); live(1); }
    SDL_UpdateWindowSurface(win);
    t = SDL_GetTicks() - t; d_n++; d_sum += t; d_max = SDL_max(d_max, t);
    if (trace) { printf("mode %d tool %d chal %d page %d on %d short %d won %d\n", mode, tool, chal, page, n_on, shorted, won); fflush(stdout); }
}

/* ---------------------------------------------------------------- doing things */
static void changed(void)
{
    work_out();
    try_object();
    if (mode == PLAY && !won && check()) {
        won = 1; keep.done[chal] = 1; store_keep(); fatto_bene("circuiti", chal >= 6); suono(SU_WIN);
        if (trace) { printf("WON %d\n", chal); fflush(stdout); }
    }
}
static void open_board(const char *plan)
{
    nundo = nredo = won = 0; over = trail = grab = held = -1; carry_on = down = 0; toast_end = 0; sel = -1; tested = tool_rev = tool_v = 0;
    read_plan(plan, brd);
    if (mode != LAB) for (int e = 0; e < NEDGE; e++) if (brd[e].kind == OGG) sel = e;
    work_out(); try_object();
}
static void open_page(int p) { page = p; mode = PAGE; open_board(PAGES[p].plan); if (!keep.read[p]) { keep.read[p] = 1; store_keep(); } }
static void open_chal(int c) { chal = c; mode = PLAY; tool = WIRE; open_board(CHAL[c].plan); }
static void open_lab(void)
{
    mode = LAB; open_board("");
    memset(saved, 0, sizeof saved);
    memcpy(brd, keep.lab, sizeof brd); snprintf(cur, sizeof cur, "%s", keep.cur);
    work_out();
    if (unsaved()) say("Ecco il circuito che avevi lasciato.");
}
static void let_go(void)                        /* a held button comes up, a part in hand goes back */
{
    if (held >= 0) { if (brd[held].kind == TASTO) brd[held].v = 0; held = -1; }
    if (carry_on && grab >= 0) brd[grab] = carry;
    carry_on = down = 0; grab = trail = -1;
}
static SDL_Surface *board_picture(void)         /* the board as it is, nothing chosen */
{
    SDL_Surface *b;
    hover = over = sel = -1; toast_end = 0; let_go(); changed(); draw();
    if (!(b = SDL_CreateRGBSurfaceWithFormat(0, BOARD.w, BOARD.h, 32, SDL_PIXELFORMAT_ARGB8888))) return NULL;
    SDL_SetSurfaceBlendMode(scr, SDL_BLENDMODE_NONE);
    box(b, (SDL_Rect){0, 0, b->w, b->h}, DEEP);
    SDL_BlitSurface(scr, &BOARD, b, NULL);
    return b;
}
static int save(void)
{
    char n[128];
    snprintf(n, sizeof n, "%s", cur);
    if (!*n) free_name(n, sizeof n, "Circuito", "png");
    SDL_Surface *b = board_picture();
    if (!b) return 0;
    int ok = save_work(b, n, brd, sizeof brd, MARK);
    SDL_FreeSurface(b);
    if (ok) { snprintf(cur, sizeof cur, "%s", n); memcpy(saved, brd, sizeof saved); }
    store_keep();
    return ok;
}
static int may_go(void)                         /* before the board is left or replaced: 1 = go on */
{
    let_go(); changed();
    if (!unsaved()) return 1;
    quiet();
    switch (chiedi_salva(NULL)) {
    case SALVA: if (save()) return 1; say(FULL); return 0;
    case BUTTA: return 1;
    default: work_out(); return 0;
    }
}
static void empty_lab(void) { memset(brd, 0, sizeof brd); memset(saved, 0, sizeof saved); *cur = 0; nundo = nredo = 0; sel = -1; work_out(); }
static void turn(int e, int step)               /* the round arrow, the wheel, R */
{
    if (carry_on) { if (TURNS(carry.kind)) carry.v ^= 1; return; }
    if (e >= 0 && TURNS(brd[e].kind)) { remember(); brd[e].v ^= 1; won = 0; changed(); }
    else if (e >= 0 && brd[e].kind == OGG) { remember(); sel = e; brd[e].v = (Uint8)((brd[e].v + step) & 7); won = 0; changed(); }
    else if (e >= 0 && brd[e].kind > WIRE) say("Per metterlo in piedi, trascinalo tra due puntini in verticale.");
    else if (TURNS(tool)) tool_rev ^= 1;
}
static void step_back(Edge (*from)[NEDGE], int *nf, Edge (*to)[NEDGE], int *nt)
{
    if (!*nf) return;
    let_go();
    memcpy(to[(*nt)++], brd, sizeof brd); memcpy(brd, from[--*nf], sizeof brd);
    for (int e = 0; e < NEDGE; e++) if (brd[e].kind == TASTO) brd[e].v = 0;
    if (sel >= 0 && brd[sel].kind != OGG) sel = -1;
    won = 0; changed();
}
/* returns 0 to leave the app */
static int press(int kind, int arg)
{
    char s[190];
    hover = over = -1;
    switch (kind) {
    case K_BACK:
        if (mode == LAB) { if (!may_go()) break; empty_lab(); store_keep(); }
        let_go(); quiet(); toast_end = 0; sel = -1;
        if (mode == HOME) return 0;
        if (mode == OPEN) { mode = LAB; over = -1; work_out(); break; }
        mode = mode == PLAY ? LIST : HOME;
        break;
    case K_CARD:
        if (arg == 0 && !keep.safe) { mode = SAFE; from_page = 1; }
        else if (arg == 0) open_lab();
        else if (arg == 1) mode = LIST;
        else if (arg == 2) open_page(0);
        else { mode = SAFE; from_page = 0; }
        break;
    case K_OK: if (!keep.safe) { keep.safe = 1; store_keep(); } if (from_page) open_lab(); else mode = HOME; from_page = 0; break;
    case K_TOOL: tool = arg; sel = -1; tool_rev = tool_v = 0; break;
    case K_OBJ: if (sel >= 0) { if (mode == LAB || mode == PLAY) remember(); brd[sel].v = (Uint8)arg; won = 0; changed(); } break;
    case K_UNDO: step_back(undo, &nundo, redo, &nredo); break;
    case K_REDO: step_back(redo, &nredo, undo, &nundo); break;
    case K_CLEAR:
        if (mode == LAB) { if (may_go()) { empty_lab(); store_keep(); } break; }
        let_go(); remember(); won = 0;
        read_plan(CHAL[chal].plan, brd);
        if (chal == 9) tested = 0;
        for (int e = 0; e < NEDGE; e++) if (brd[e].kind == OGG) sel = e;
        changed();
        break;
    case K_SAVE:
        if (!count(WIRE) && !count(PILA)) { say("Prima costruisci qualcosa!"); break; }
        if (!save()) { say(FULL); break; }
        { char t[128]; snprintf(t, sizeof t, "%s", cur); nome_corto(t); snprintf(s, sizeof s, "Salvato in I miei lavori: %s", t); say(s); } break;
    case K_OPEN: let_go(); store_keep(); quiet(); load_works(is_circuit); fpage = 0; thumb_page(); toast_end = 0; mode = OPEN; break;
    case K_MORE: fpage += arg; thumb_page(); break;
    case K_FILE: {
        Edge b[NEDGE];
        char n[128];
        snprintf(n, sizeof n, "%s", works[fpage * 6 + arg].name);
        if (!work_data(n, b, sizeof b, MARK)) { say("Non riesco ad aprire questo circuito."); break; }
        clean(b); mode = LAB;
        if (!may_go()) break;
        nundo = nredo = 0; sel = -1; toast_end = 0; memcpy(brd, b, sizeof brd); memcpy(saved, b, sizeof saved); snprintf(cur, sizeof cur, "%s", n); work_out(); store_keep(); break; }
    case K_CHAL: open_chal(arg); break;
    case K_NEXT: quiet(); if (chal + 1 < NCHAL) open_chal(chal + 1); else mode = LIST; break;
    case K_PAGE: quiet(); if (page + arg >= NPAGE) mode = HOME; else if (page + arg >= 0) open_page(page + arg); break;
    }
    return 1;
}
static int operate(int e)                       /* a click on a part */
{
    switch (brd[e].kind) {
    case PILA: case VENTO: case LED: remember(); brd[e].v ^= 1; break;
    case INTER: brd[e].v ^= 1; break;
    case OGG: sel = e; try_object(); return 1;       /* the things to try show up below */
    case LUCE: if (!brd[e].v) return 0; brd[e].v = 0; break;
    default: return 0;
    }
    won = 0;
    changed();
    return 1;
}
static void wire_to(int n)                      /* from the last dot to this one, one step at a time */
{
    while (trail != n) {
        int dx = n % NX - trail % NX, dy = n / NX - trail / NX, m = trail + (abs(dx) >= abs(dy) ? SDL_clamp(dx, -1, 1) : NX * SDL_clamp(dy, -1, 1)), e = edge_between(trail, m);
        if (e >= 0 && brd[e].kind == NONE && left_of(WIRE) > 0) brd[e] = (Edge){WIRE, 0};
        trail = m;
    }
}
static int board_down(int x, int y)
{
    int e = spot(x, y), n = node_at(x, y, 20), arrow = on_turn(over, x, y);
    if (mode != PAGE && !SDL_PointInRect(&(SDL_Point){x, y}, &BOARD)) return 0;
    down = 1; down_x = x; down_y = y; grab = trail = -1;
    if (arrow && tool != GOMMA) { down = 0; turn(e, 1); if (mode == PAGE) nundo = nredo = 0; return 1; }
    if (mode != PAGE) sel = -1;
    if (mode == PAGE) {
        if (e < 0 || e % (e < FLAT ? NX - 1 : NX) > 3) { down = 0; return 0; }
        if (brd[e].kind == TASTO) { brd[e].v = 1; held = e; changed(); } else operate(e);
        nundo = 0;
        return 1;
    }
    if (tool == GOMMA) {
        if (e < 0 || !brd[e].kind) return 0;
        remember(); brd[e] = (Edge){0, 0}; won = 0; changed();
        return 1;
    }
    if (tool == WIRE && n >= 0 && !(e >= 0 && brd[e].kind > WIRE && node_at(x, y, 12) < 0)) { remember(); trail = n; return 1; }
    if (e < 0) return 0;
    if (brd[e].kind > WIRE) {
        grab = e;
        if (brd[e].kind == TASTO) { brd[e].v = 1; held = e; changed(); }
        return 1;
    }
    if (tool == WIRE) {
        if (brd[e].kind == NONE && left_of(WIRE) > 0) { remember(); brd[e] = (Edge){WIRE, 0}; won = 0; changed(); } else remember();
        int a = node_a(e), b = node_b(e);
        trail = hypot(x - nx(a), y - ny(a)) < hypot(x - nx(b), y - ny(b)) ? a : b;
        return 1;
    }
    if (left_of(tool) <= 0) { say("Questo pezzo è finito: usa quelli che hai."); return 1; }
    remember(); brd[e] = (Edge){(Uint8)tool, (Uint8)(tool == OGG ? tool_v : tool_rev && TURNS(tool))}; won = 0; if (tool == OGG) sel = e;
    changed();
    return 1;
}
static int board_move(int x, int y)             /* 1 = draw all again */
{
    if (trail >= 0) {
        int n = node_at(x, y, 24), old = trail;
        if (n < 0 || n == trail) return 0;
        wire_to(n);
        if (old != trail) { won = 0; changed(); }
        return 1;
    }
    if (grab >= 0 && !carry_on && hypot(x - down_x, y - down_y) > 12) {
        if (held >= 0) { brd[held].v = 0; held = -1; }
        remember();
        carry = brd[grab]; brd[grab] = (Edge){0, 0}; carry_on = 1; won = 0;
        work_out();
        return 1;
    }
    return 0;
}
static int board_up(int x, int y)
{
    int again = 0;
    if (!down) return 0;
    if (held >= 0) { brd[held].v = 0; held = -1; changed(); again = 1; grab = -1; }
    else if (carry_on) {
        int in = SDL_PointInRect(&(SDL_Point){x, y}, &BOARD), e = in ? edge_at(x, y) : -1;
        if (e >= 0 && brd[e].kind <= WIRE) brd[e] = carry;
        else if (in) brd[grab] = carry;         /* no room there: back where it was; outside the board: taken away */
        carry_on = 0; changed(); again = 1;
    } else if (grab >= 0) again = operate(grab);
    else if (trail >= 0 && nundo && !memcmp(undo[nundo - 1], brd, sizeof brd)) nundo--;       /* nothing was added */
    down = 0; grab = trail = -1;
    return again;
}
static void take_away(int e) { if (e >= 0 && brd[e].kind) { remember(); brd[e] = (Edge){0, 0}; if (sel == e) sel = -1; won = 0; changed(); } }
/* copy and paste: a part of the circuit, or (nothing under the pointer) the picture of the whole circuit */
#define COPIED "EEECIRc1"
static void in_hand(Edge c) { tool = c.kind; tool_rev = TURNS(c.kind) && c.v; tool_v = c.kind == OGG ? c.v & 7 : 0; sel = -1; say("Clicca tra due puntini per metterlo."); }
static void copy(int e, int away)
{
    if (e >= 0 && brd[e].kind) {
        Edge c = brd[e];
        SDL_Surface *s = c.kind == WIRE ? icon[WIRE - 1] : look(&c, 0, 0);
        if (c.kind == TASTO || c.kind == INTER || c.kind == LUCE) c.v = 0;
        if (!appunti_metti(s, &c, sizeof c, COPIED)) { say(FULL); return; }
        if (away) take_away(e);
        say(away ? "Tagliato. Ctrl + V lo rimette." : "Copiato. Ctrl + V lo mette dove vuoi.");
    } else if (!away) {
        SDL_Surface *b = board_picture();
        say(b && appunti_metti(b, NULL, 0, NULL) ? "Copiata l’immagine del circuito: puoi incollarla in Disegno o Fumetti." : FULL);
        SDL_FreeSurface(b);
    }
}
static void paste(int e)
{
    Edge c;
    if (!appunti_miei(&c, sizeof c, COPIED) || c.kind < WIRE || c.kind >= NKIND) { say(appunti_c_e(NULL) ? "Qui si incollano solo i pezzi dei circuiti." : "Prima copia un pezzo con Ctrl + C."); return; }
    if (c.kind == OGG) c.v &= 7; else c.v = TURNS(c.kind) && c.v;
    if (left_of(c.kind) <= 0) { say("Questo pezzo è finito: usa quelli che hai."); return; }
    if (e >= 0 && brd[e].kind == NONE) { remember(); brd[e] = c; won = 0; if (c.kind == OGG) sel = e; changed(); }
    else in_hand(c);
}
static void another(int e)                      /* one more of the same */
{
    if (e < 0 || !brd[e].kind) return;
    Edge c = brd[e];
    if (!TURNS(c.kind) && c.kind != OGG) c.v = 0;
    if (left_of(c.kind) <= 0) say("Questo pezzo è finito: usa quelli che hai."); else in_hand(c);
}
static void menu(int x, int y)
{
    int e = edge_at(x, y), part = e >= 0 && brd[e].kind;
    toast_end = 0; hover = -1; over = e; draw();
    const Voce v[] = {{IC_COPIA, part ? "Copia" : "Copia il circuito", "Ctrl C", 1}, {IC_TAGLIA, "Taglia", "Ctrl X", part}, {IC_INCOLLA, "Incolla", "Ctrl V", appunti_c_e(COPIED)}, {IC_UGUALE, "Fanne uno uguale", "Ctrl D", part}, {IC_GIRA, "Gira", "R", part && TURNS(brd[e].kind)}, {IC_TOGLI, "Togli", "Canc", part}};
    switch (menu_destro(x, y, v, 6)) {
    case 0: copy(e, 0); break;
    case 1: copy(e, 1); break;
    case 2: paste(e); break;
    case 3: another(e); break;
    case 4: turn(e, 1); break;
    case 5: take_away(e); break;
    }
}
static void next_tool(int d) { int t = tool; do t = t + d < WIRE ? GOMMA : t + d > GOMMA ? WIRE : t + d; while (mode == PLAY && t < GOMMA && !CHAL[chal].have[t]); press(K_TOOL, t); }
static int key(SDL_KeyboardEvent *k)
{
    SDL_Keycode s = k->keysym.sym;
    if (kit_key(k) || k->repeat) return 1;
    if (carry_on && s == SDLK_r) { turn(-1, 1); draw(); return 1; }
    if (down) return 1;
    int n = s >= SDLK_1 && s <= SDLK_9 ? s - SDLK_0 : s == SDLK_0 ? 10 : 0, enter = s == SDLK_RETURN || s == SDLK_KP_ENTER;
    if (s == SDLK_ESCAPE) { if (!press(K_BACK, 0)) return 0; }
    else if (mode == LAB || mode == PLAY) {
        if (k->keysym.mod & KMOD_CTRL) {
            if (s == SDLK_z) press(k->keysym.mod & KMOD_SHIFT ? K_REDO : K_UNDO, 0);
            else if (s == SDLK_y) press(K_REDO, 0);
            else if (s == SDLK_c) copy(over, 0);
            else if (s == SDLK_x) copy(over, 1);
            else if (s == SDLK_v) paste(over);
            else if (s == SDLK_d) another(over);
            else if (mode == LAB && s == SDLK_s) press(K_SAVE, 0);
            else if (mode == LAB && s == SDLK_o) press(K_OPEN, 0);
            else if (mode == LAB && s == SDLK_n) press(K_CLEAR, 0);
            else return 1;
        } else if (n && (mode == LAB || n == GOMMA || CHAL[chal].have[n])) press(K_TOOL, n);
        else if ((s == SDLK_DELETE || s == SDLK_BACKSPACE) && over >= 0) take_away(over);
        else if (s == SDLK_SPACE && over >= 0) operate(over);
        else if (s == SDLK_r) turn(over, 1);
        else if (enter && won) press(K_NEXT, 0);
        else return 1;
    } else if (mode == PAGE && s == SDLK_r) { turn(over, 1); nundo = nredo = 0; }
    else if (mode == PAGE && (s == SDLK_RIGHT || s == SDLK_LEFT || enter)) { if (s == SDLK_LEFT && !page) return 1; press(K_PAGE, s == SDLK_LEFT ? -1 : 1); }
    else if (mode == SAFE && enter) press(K_OK, 0);
    else if (mode == HOME && n >= 1 && n <= 4) press(K_CARD, n - 1);
    else return 1;
    draw();
    return 1;
}
static int at(int x, int y)
{
    for (int i = nitems - 1; i >= 0; i--) if (SDL_PointInRect(&(SDL_Point){x, y}, &items[i].r)) return i;
    return -1;
}
static SDL_Surface *art(const char *f, int a, int b)
{
    char s[60], n[70];
    snprintf(s, sizeof s, f, a, b);
    snprintf(n, sizeof n, "circuiti_%s", s);
    return pic(n);
}
static void load_art(void)
{
    for (int r = 0; r < 4; r++) {
        part_pic[PILA][0][r] = art("pila_%d", r, 0); part_pic[VENTO][0][r] = art("fan_%d", r, 0);
        for (int i = 0; i < 2; i++) part_pic[LED][i][r] = art("led%d_%d", i, r);
    }
    for (int r = 0; r < 2; r++) {
        for (int i = 0; i < 5; i++) lamp_pic[i][r] = art("luce%d_%d", i, r);
        for (int i = 0; i < 2; i++) { part_pic[INTER][i][r] = art("int%d_%d", i, r); part_pic[TASTO][i][r] = art("tasto%d_%d", i, r); part_pic[CICA][i][r] = art("cic%d_%d", i, r); }
        for (int i = 0; i < 8; i++) part_pic[OGG][i][r] = art("ogg%d_%d", i, r);
    }
    for (int i = 0; i < 8; i++) blade[i] = art("pale%d", i, 0);
    for (int i = 1; i < 6; i++) halo[i] = art("alone%d", i, 0);
    for (int i = 0; i < 10; i++) icon[i] = art("i%d", i, 0);
    for (int i = 0; i < 4; i++) card_pic[i] = art("m%d", i, 0);
    dot[0] = art("punto", 0, 0); dot[1] = art("punto_r", 0, 0); node_pic[0] = art("nodo", 0, 0); node_pic[1] = art("nodo_f", 0, 0);
    turn_pic = art("gira", 0, 0); mark_pic[0] = art("si", 0, 0); mark_pic[1] = art("no", 0, 0);
    for (int i = 0; i < 8; i++) obj_pic[i] = art("cosa%d", i, 0);
    socket_pic = art("presa", 0, 0); warn_pic = art("attento", 0, 0);
    home[0] = pic("b_esci"); home[1] = pic("b_esci_f"); back[0] = pic("b_indietro"); back[1] = pic("b_indietro_f");
    for (int i = 0; i < 2; i++) { SDL_Surface *s = pic(i ? "sistema_stella1" : "sistema_stella0"); star[i] = smaller(s, 42, 42); SDL_FreeSurface(s); }
    base = SDL_ConvertSurface(scr, scr->format, 0);
    if (!base) { fprintf(stderr, "no memory\n"); exit(1); }
    SDL_SetSurfaceBlendMode(base, SDL_BLENDMODE_NONE);
}
#if defined TEST || defined SHOTS
#include "test.h"
#endif

/* ---------------------------------------------------------------- the "?" */
static void help_tips(void)
{
    if (mode == HOME) {
        aiuto_example("circuiti_es0 circuiti_es1 circuiti_es2", "Qui costruisci circuiti: luci, ventilatori e campanelli che funzionano davvero. E senza pericolo!");
        aiuto_item(K_CARD, 1, "Se è la prima volta, comincia da qui: la sfida 1 è facile, poi crescono piano piano.");
        aiuto_item(K_CARD, 0, "Nel laboratorio costruisci quello che vuoi.");
        aiuto_item(K_CARD, 2, "Qui scopri come funziona la corrente, con circuiti da provare.");
        aiuto_item(K_CARD, 3, "Leggi questa pagina: la corrente di casa è pericolosa.");
        aiuto_key("Clic", "apre una parte"); aiuto_key("1 - 4", "apre una parte");
    } else if (mode == LAB || mode == PLAY) {
        aiuto_first(mode == LAB ? "laboratorio" : "sfida");
        if (mode == PLAY) aiuto_area(STRIP.x, STRIP.y, STRIP.w, STRIP.h, "In giallo c’è che cosa devi ottenere, sotto che cosa succede adesso.");
        else aiuto_say("La corrente gira solo se il giro è completo: dalla pila, attraverso i fili, e di nuovo alla pila.");
        aiuto_item(K_TOOL, -1, mode == LAB ? "Prima scegli un pezzo qui." : "Prima scegli un pezzo qui. Il numero dice quanti ne hai ancora.");
        aiuto_area(BOARD.x, BOARD.y, BOARD.w, BOARD.h, "Filo|trascina da un puntino all’altro\nAltri pezzi|clicca tra due puntini\nSposta|trascina il pezzo\nButta|trascinalo fuori da qui");
        aiuto_example("circuiti_girare", "Pila, ventilatore e LED hanno due punte diverse. Vai sul pezzo e clicca la freccia tonda: si gira.");
        if (mode == LAB) aiuto_area(STRIP.x, STRIP.y, STRIP.w, STRIP.h, "Qui leggi che cosa succede. Vai con il mouse su un pezzo per sapere quanta corrente riceve.");
        aiuto_item(K_SAVE, -1, "Ricordati di salvare! Il circuito va in I miei lavori, e lo riapri con Apri.");
        aiuto_item(K_NEXT, -1, "Riuscita! Passa alla prossima sfida.");
        aiuto_key("Clic", "mette, gira o accende"); aiuto_key("Trascina", "fili, o sposta un pezzo");
        aiuto_key("Tasto destro", "apre il menu del pezzo"); aiuto_key("Rotella", "cambia il pezzo scelto"); aiuto_key("R", "gira il pezzo"); aiuto_key("Spazio", "usa il pezzo"); aiuto_key("Canc", "toglie il pezzo");
        aiuto_key("1 - 9", "sceglie un pezzo"); aiuto_key("0", "sceglie la gomma");
        aiuto_key("Ctrl + C", "copia il pezzo"); aiuto_key("Ctrl + X", "taglia il pezzo"); aiuto_key("Ctrl + V", "incolla"); aiuto_key("Ctrl + D", "ne prende uno uguale");
        aiuto_key("Ctrl + Z", "annulla"); aiuto_key("Ctrl + Y", "rifà");
        if (mode == LAB) { aiuto_key("Ctrl + S", "salva"); aiuto_key("Ctrl + N", "circuito nuovo"); aiuto_key("Ctrl + O", "apre un circuito"); } else if (won) aiuto_key("Invio", "prossima sfida");
    } else if (mode == LIST) aiuto_item(K_CHAL, -1, "Scegli la sfida che vuoi: ognuna insegna una cosa nuova. La stella dice che l’hai risolta.");
    else if (mode == PAGE) {
        aiuto_first("scopri");
        aiuto_area(14, 66, 292, 400, "Questo circuito funziona: provalo! Il testo a destra ti dice che cosa cliccare.");
        aiuto_item(K_PAGE, -1, "Otto pagine corte. Vai avanti e indietro da qui.");
        aiuto_key("Clic", "usa un pezzo del circuito"); aiuto_key("R", "gira il pezzo"); aiuto_key("Rotella", "cambia pagina"); aiuto_key("Frecce", "cambiano pagina"); aiuto_key("Invio", "pagina dopo");
    } else if (mode == SAFE) { aiuto_say("Le pile sono sicure, le prese no. Queste regole valgono per tutti, anche per i grandi."); aiuto_key("Invio", "ho capito"); }
    else aiuto_item(K_FILE, -1, "Questi sono i circuiti che hai salvato. Clicca per aprirne uno.");
    if (!aiuto_n) aiuto_say("Qui troverai i circuiti che salvi.");
}
/* the pointer cards */
static int my_cards(int x, int y)
{
    static const char *const SAY[GOMMA + 1] = {"", "Trascina da un puntino all’altro", "Dà la spinta alla corrente", "Fa luce quando passa la corrente", "Un clic apre o chiude il giro", "Chiude il giro finché lo tieni premuto", "Gira quando passa la corrente", "Suona quando passa la corrente", "Fa luce, ma solo da un verso", "Una cosa da provare: conduce o no?", "Toglie il pezzo che clicchi"};
    static char key_[4];
    int i = at(x, y);
    if (i < 0) return 0;
    Item t = items[i];
    switch (t.kind) {
    case K_BACK: return card_barra(t.r, mode == HOME ? "Esci" : "Indietro", NULL);
    case K_UNDO: return card_barra(t.r, "Annulla", NULL);
    case K_REDO: return card_barra(t.r, "Rifai", NULL);
    case K_OPEN: return card_barra(t.r, "Apri", "Riprende un circuito salvato");
    case K_SAVE: return card_barra(t.r, "Salva", NULL);
    case K_CLEAR: if (mode == LAB) return card_barra(t.r, "Nuovo", "Un circuito vuoto"); aiuto_card(t.r, NULL, "Ricomincia", "Rimette la sfida come all’inizio", NULL); return 1;
    case K_TOOL: snprintf(key_, sizeof key_, "%d", t.arg == GOMMA ? 0 : t.arg); aiuto_card(t.r, NULL, TNAME[t.arg], SAY[t.arg], key_); return 1;
    }
    return 0;
}

int main(void)
{
#ifdef TEST
    return self_test();
#endif
    kit_start("Circuiti");
    aiuto_tell = help_tips; aiuto_cards = my_cards;
    trace = getenv("EEE_TRACE") != NULL; times = getenv("EEE_TIMES") != NULL;
    load_art();
#ifdef SHOTS
    return shots();
#endif
    load_keep();
    printf("circuiti ready after %u ms\n", SDL_GetTicks()); fflush(stdout);
    draw();
    Uint32 last = SDL_GetTicks(), stored = last;
    for (;;) {
        SDL_Event ev;
        int again = 0, moved = 0;
        if (SDL_WaitEventTimeout(&ev, moving() ? 30 : 150)) do switch (ev.type) {
            case SDL_QUIT:
                let_go();
                if (mode == LAB) store_keep();
                if (times) printf("circuiti: %u pictures, %.1f ms each, slowest %u ms; %u small ones, %.1f ms each, slowest %u ms\n", d_n, d_n ? (double)d_sum / d_n : 0, d_max, a_n, a_n ? (double)a_sum / a_n : 0, a_max);
                if (dev) SDL_CloseAudioDevice(dev);
                return 0;
            case SDL_WINDOWEVENT: again = 1; break;
            case SDL_KEYDOWN: if (!key(&ev.key)) return 0; break;
            case SDL_MOUSEMOTION: {
                mx = ev.motion.x; my = ev.motion.y;
                if (down) { if (board_move(mx, my)) again = 1; moved |= carry_on; break; }
                int h = at(mx, my), o = h < 0 && with_board() && (mode == PAGE || SDL_PointInRect(&(SDL_Point){mx, my}, &BOARD)) ? spot(mx, my) : -1;
                if (h != hover) { hover = h; again = 1; }
                if (o != over) {
                    int t = (o >= 0 && brd[o].kind > WIRE) || (over >= 0 && brd[over].kind > WIRE);
                    over = o; if (t && mode != PAGE) again = 1; else moved = 1;
                }
                break; }
            case SDL_MOUSEWHEEL: {              /* a touchpad sends many of these */
                static Uint32 lastw;
                if (!ev.wheel.y || (!with_board() && mode != OPEN) || down || SDL_GetTicks() - lastw < 180) break;
                int d = ev.wheel.y > 0 ? -1 : 1;
                lastw = SDL_GetTicks(); again = 1;
                if (mode == OPEN) { if (fpage + d >= 0 && (fpage + d) * 6 < nworks) press(K_MORE, d); }
                else if (mode != PAGE) next_tool(d); else if (page + d >= 0 && page + d < NPAGE) press(K_PAGE, d);
                break; }
            case SDL_MOUSEBUTTONUP: if (ev.button.button == SDL_BUTTON_LEFT && board_up(ev.button.x, ev.button.y)) again = 1; break;
            case SDL_MOUSEBUTTONDOWN: {
                mx = ev.button.x; my = ev.button.y;
                if (down) break;
                if (ev.button.button == SDL_BUTTON_RIGHT && (mode == LAB || mode == PLAY) && SDL_PointInRect(&(SDL_Point){mx, my}, &BOARD)) { menu(mx, my); again = 1; break; }
                if (ev.button.button != SDL_BUTTON_LEFT) break;
                int i = at(mx, my);
                if (i >= 0) { if (!press(items[i].kind, items[i].arg)) return 0; draw(); hover = at(mx, my); again = 1; }
                else if (with_board() && board_down(mx, my)) again = 1;
                break; }
        } while (SDL_PollEvent(&ev));
        Uint32 now = SDL_GetTicks();
        if (toast_end && now > toast_end) { toast_end = 0; again = 1; }
        feed();
        if (mode == LAB && !down && now - stored > 8000) { stored = now; if (memcmp(keep.lab, brd, sizeof brd) && (unsaved() || *keep.cur)) store_keep(); }
        if (again) draw();
        if (moved || (moving() && now - last >= 60)) {
            if (now - last >= 60) { double dt = SDL_min(200, now - last) / 1000.0; phase = fmod(phase + dt * 1.1, 1000); spin_a = fmod(spin_a + dt * 14, 8000); last = now; frame++; }
            if (!again || moving()) live(0);
        }
        static Edge kept[NEDGE];                /* if the battery dies, only some seconds are lost */
        static Uint32 kept_at;
        if (mode == LAB && !carry_on && SDL_GetTicks() - kept_at > 8000 && memcmp(kept, brd, sizeof kept)) { store_keep(); memcpy(kept, brd, sizeof kept); kept_at = SDL_GetTicks(); }
    }
}
