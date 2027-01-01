/* Robot: first steps in programming. The kid puts blocks (go, turn, water, repeat, if, while, an own block) in a list and a small robot
   gardener follows them. "Impara" teaches every block in three steps: watch, build it together, do it alone. 30 challenges in 5 groups, some with several gardens that one program must solve, and free play with an own garden.
   Challenges are written as text below: "x y direction rows", rows split by /, gardens by |; directions 0 up right, 1 down right, 2 down left, 3 up left.
   Squares: . grass, space nothing, # rock, o sprout, B base, y yellow, b blue, Y and Z yellow and blue with a sprout.
   Programs as text: A go, S left, D right, W water, Pn plant, n(...) repeat, *(...) for ever, ?c(...) if, ?c(...:...) if-else, !c(...) while,
   F own block, its content after a "="; c is 0 sprout here, 1 free ahead, 2 blocked ahead, 3 on yellow, 4 on blue. */
#include "kit.h"
#include "suoni.h"
#include "premi.h"
#include "comune.h"
#include <stddef.h>

#define SAVEFILE ".robot"
#define MARK "EEEROBO1"
#define FULL "Non riesco a salvare: spazio pieno?"
#define MAXT 60
#define NLEV 30

enum { HOME, LIST, PLAY, FREE, OPEN, SCHOOL, LEARN };
enum { GO, LEFT, RIGHT, WATER, REP, IF, IFELSE, WHILE, EVER, OWN, PLANT, NBLOCK, ELSE = NBLOCK, END, NTOK };
enum { K_BACK, K_CARD, K_LEVEL, K_RUN, K_STEP, K_SPEED, K_PAL, K_TAB, K_UNDO, K_CLEAR, K_HELP, K_OK, K_SOL, K_NEXT, K_AGAIN, K_GARDEN, K_IDEA, K_OPEN, K_SAVE, K_EDIT, K_TOOL, K_FILE, K_MORE, K_LESSON, K_STAGE, K_SHOWME, K_NEW, K_REDO };
enum { IDLE, RUNNING, PAUSED, ENDED, WON };
enum { E_ACT, E_CTRL, E_END, E_BUMP, E_DRY, E_LOOP };
enum { GOOD = 0x4cc06a, BAD = 0xff7a8c, DEEP = 0x461a66, CARD = 0x6a3092 };
#define B(k) (1 << (k))
typedef struct { Uint8 k, v; } Tok;
typedef struct { int n; Tok t[MAXT]; } Sec;
typedef struct { Sec s[2]; } Prog;                      /* the program and the own block */
typedef struct { Uint8 w, h, x, y, d, ground[64], thing[64]; } Garden;      /* ground 0 nothing 1 grass 2 yellow 3 blue 4 base; thing 0 none 1 rock 2 sprout 3+ flower */
typedef struct { SDL_Rect r; int kind, arg; } Item;

static const char *BNAME[NTOK] = {"Avanti", "Sinistra", "Destra", "Annaffia", "Ripeti", "Se", "Se/altrim.", "Finché", "Sempre", "Blocco mio", "Pianta", "altrimenti", ""};
static const char *PNAME[NBLOCK] = {"Avanti", "Sinistra", "Destra", "Annaffia", "Ripeti", "Se", "Se / altro", "Finché", "Sempre", "Blocco", "Pianta"};      /* the narrow column */
static const Uint32 BCOL[NTOK] = {0x3f8ff0, 0x3f8ff0, 0x3f8ff0, 0x15a3a3, 0xe8801a, 0x3aa457, 0x3aa457, 0xe8801a, 0xe8801a, 0xd9559b, 0x9a6cf0, 0x3aa457, 0};
static const char *COND[5] = {"c’è un germoglio", "davanti è libero", "davanti è chiuso", "sono sul giallo", "sono sul blu"};
static const SDL_Color YELLOW = {255, 212, 92, 255};
static const int DX[4] = {0, 1, 0, -1}, DY[4] = {-1, 0, 1, 0};

/* ---------------------------------------------------------------- the challenges */
#define M0 B(GO)
#define M1 (M0 | B(LEFT) | B(RIGHT))
#define M2 (M1 | B(WATER))
#define M3 (M2 | B(REP))
#define M4 (M3 | B(IF) | B(EVER))
#define M5 (M4 | B(IFELSE))
#define M6 (M5 | B(WHILE))
#define M7 (M6 | B(OWN))
static const char *CHAPTER[5][2] = {{"Primi passi", "un comando dopo l’altro"}, {"Ripeti", "meno blocchi, più strada"}, {"Se...", "il robot sceglie"}, {"Blocco mio", "inventi un comando"}, {"Missioni", "tutto insieme"}};
typedef struct { const char *name, *goal, *hint, *sol, *gardens, *intro; int blocks, conds; } Level;
static const Level LEV[NLEV] = {
    {"Fino alla base", "Porta il robot sulla base rossa e bianca.", "Conta i passi: quante mattonelle ci sono fino alla base?", "AAAA", "0 1 1 ..#../....B/.#...",
        "Un programma è una lista di comandi. Clicca Avanti per aggiungerlo alla lista, poi premi Vai: il robot fa i comandi uno dopo l’altro, dall’alto in basso. La freccia gialla mostra dove guarda.", M0, 0},
    {"La curva", "Arriva alla base: ora il robot deve anche girare.", "Destra e Sinistra sono quelle del robot, non le tue! Mettiti al suo posto e guarda la freccia.", "AADAA", "0 0 1 ...#/#..#/#.B.",
        "Sinistra e Destra fanno girare il robot sul posto, senza camminare. Puoi trascinare i blocchi per spostarli, o portarli fuori dalla lista per toglierli.", M1, 0},
    {"Il primo fiore", "Vai sul germoglio e annaffialo.", "Prima arriva sopra il germoglio, poi usa Annaffia.", "AAW", "0 1 1 ..#./..o./#...",
        "Annaffia fa sbocciare il germoglio che sta sulla stessa mattonella del robot. Se lì non c’è niente da annaffiare, il robot si ferma.", M2, 0},
    {"Zig zag", "Raggiungi la base in fondo alla scala.", "Avanti, destra, avanti, sinistra... e poi ancora lo stesso.", "ADASADASA", "0 0 1 ..##/#..#/##.B", NULL, M2, 0},
    {"Due fiori", "Fai sbocciare tutti e due i germogli.", "Per tornare indietro il robot deve girare due volte dalla stessa parte.", "AAWDDAASAAW", "0 0 1 ..o/..#/o..", NULL, M2, 0},
    {"Dietro la siepe", "La strada diritta è chiusa: passaci attorno.", "Sali di una mattonella, supera i sassi, poi scendi.", "SADAAADAW", "0 1 1 ...../.##o./#....", NULL, M2, 0},

    {"Strada lunga", "Arriva alla base usando pochi blocchi.", "Metti un solo Avanti dentro Ripeti, e conta i passi.", "7(A)", "0 1 1 ..#...#./.......B/#...#...",
        "Ripeti rifà tante volte i blocchi che ha dentro. Clicca − e + per scegliere quante. Meno blocchi usi, più stelle prendi!", M3, 0},
    {"Il filare", "Annaffia tutto il filare di germogli.", "Che cosa si ripete per ogni germoglio? Un passo e poi l’acqua.", "5(AW)", "0 1 1 #..#../.ooooo/..#..#", NULL, M3, 0},
    {"Quattro angoli", "Un germoglio in ogni angolo: annaffiali tutti.", "Ogni lato è uguale: due passi, acqua, gira. Quanti lati ha un quadrato?", "4(AAWD)", "0 0 1 o.o/.#./o.o", NULL, M3, 0},
    {"La scala", "Sali fino alla base in cima.", "Trova il gradino: avanti, sinistra, avanti, destra. Poi ripetilo.", "4(ASAD)", "0 4 1     B/   ../  .. / ..  /..   ", NULL, M3, 0},
    {"Ripeti nel Ripeti", "Un quadrato più grande, con pochi blocchi.", "Metti un Ripeti dentro l’altro: quello di dentro fa un lato, quello di fuori i quattro lati.", "4(4(A)WD)", "0 0 1 o...o/.#.../..#../...#./o...o",
        "Dentro un Ripeti puoi mettere un altro Ripeti: quello di dentro ricomincia ogni volta da capo.", M3, 0},
    {"Il pettine", "Tre strade, tre germogli. Trova quello che si ripete.", "Per ogni dente: due passi, gira, tre passi, acqua, torna indietro e rimettiti in strada.", "3(AAD3(A)WDD3(A)D)", "0 0 1 ......./  . . ./  . . ./  o o o", NULL, M3, 0},

    {"Germogli nascosti", "Un programma solo per tre giardini diversi!", "A ogni passo chiedi: se c’è un germoglio, annaffia.", "6(A?0(W))", "0 1 1 .#..#../..o.o.o/#...#..|0 1 1 .#..#../.oo..o./#...#..|0 1 1 .#..#../...ooo./#...#..",
        "Se fa i blocchi che ha dentro solo quando la domanda è vera. Qui i germogli cambiano posto: il tuo programma deve andare bene in tutti e tre i giardini.", M3 | B(IF), B(0)},
    {"La mattonella gialla", "Sul giallo si gira a destra. Arriva alla base in tutti i giardini.", "Sempre: fai un passo, e se sei sul giallo gira a destra.", "*(A?3(D))", "0 0 1 ..y/##./B.y|0 0 1 ...y/#B#./#y.y|1 3 0 #y.y/#.#./..#B/#.#.",
        "Sempre ripete senza fermarsi mai: il robot smette quando la missione è riuscita. La domanda di Se può essere anche sul colore della mattonella.", M4, B(3)},
    {"Giallo e blu", "Giallo: a destra. Blu: a sinistra. Segui i colori!", "Ti servono due Se, uno dopo l’altro, dentro Sempre.", "*(A?3(D)?4(S))", "0 0 1 ..y#/##.#/##bB|0 3 1 .#.#./##y.B/##.##/..b##|0 0 1 .y###/#b.y#/#b.y#/#B###", NULL, M4, B(3) | B(4)},
    {"Gira quando è chiuso", "Segui il muro fino alla base. Ogni giardino è diverso.", "Se davanti è libero vai avanti, altrimenti gira a destra. E poi di nuovo, sempre.", "*(?1(A:D))", "0 0 1 ..../B##./....|0 0 1 ...../####./####./#B...|0 0 1 ...../####./..B#./.....",
        "Se... altrimenti ha due posti: il primo per quando la domanda è vera, il secondo per quando è falsa. Il robot sceglie sempre uno dei due.", M5, B(1) | B(2)},
    {"Finché si può", "Quanto è lunga la strada? Non si sa: arriva al germoglio.", "Finché davanti è libero, avanti. Poi gira, e fai la stessa cosa.", "2(!1(A)D)W", "0 0 1 ....#/###.#/###o#|0 0 1 ..#../#.#../#.#../#o###|0 0 1 ....../#####o",
        "Finché ripete i suoi blocchi mentre la risposta è sì, e smette quando diventa no. È utile quando non sai quante volte servono.", M6, B(1) | B(2)},
    {"Il giro dei fiori", "Gira lungo il muro e annaffia quello che trovi.", "Dentro Sempre servono due domande: c’è un germoglio? E davanti è libero?", "*(?0(W)?1(A:D))", "0 0 1 .o../o##o/..o.|0 0 1 ..o.o/####./####o/.o...|0 0 1 .o..o/####./oo.#./o.o..", NULL, M6, B(0) | B(1) | B(2)},

    {"Un comando nuovo", "Due passi e acqua: insegna al robot a farlo in un colpo solo.", "Nel Blocco mio metti Avanti, Avanti, Annaffia. Nel programma usa Blocco mio e le curve.", "FDFSFFDF=AAW", "0 0 1 ..o    /  .    /  o.o.o/      ./      o",
        "Con Blocco mio inventi un comando tutto tuo. Apri la scheda Blocco, in alto a destra, e riempila. Poi torna al Programma e usa Blocco mio tutte le volte che vuoi.", M7, 31},
    {"Fiori di lato", "I germogli sono a sinistra della strada.", "Blocco mio: gira a sinistra, vai, acqua, torna indietro e rimettiti in strada.", "AFAAFAF=SAWSSAS", "0 1 1 #o#oo#./......./#.#..#.", NULL, M7, 31},
    {"Scala, ponte, scala", "Due scale con un ponte in mezzo.", "Blocco mio fa un gradino. Il ponte sono tre passi diritti.", "2(F)3(A)2(F)=ASAD", "0 4 1        B/      ../  ..... / ..     /..     ", NULL, M7, 31},
    {"Tre stelle", "Tre stelle di germogli. Il robot parte al centro della prima.", "Blocco mio fa una stella intera: quattro volte avanti, acqua, torna, e gira.", "F3(A)FD3(A)F=4(AWSSAS)", "1 1 1  o  o /o.oo.o/ o  o /    o /   o.o/    o ", NULL, M7, 31},
    {"Tre filari", "I germogli cambiano posto, le file sono sempre tre.", "Blocco mio fa una fila: cinque volte un passo, e se c’è un germoglio, acqua.", "FDADFSASF=5(A?0(W))", "0 0 1 ..o.o./o.oo../.o..oo|0 0 1 .oo..o/..o.o./..oo.o", NULL, M7, 31},
    {"Il serpente", "Segui il serpente e fallo fiorire tutto.", "Blocco mio fa tre passi con l’acqua. Poi conta le curve: destra o sinistra?", "FDFDFSFSF=3(AW)", "0 0 1 .ooo/   o/   o/oooo/o   /o   /oooo", NULL, M7, 31},

    {"I fiori indicano la via", "Dove il germoglio manca, si gira a destra.", "A ogni passo: se c’è un germoglio acqua, altrimenti gira a destra.", "*(A?0(W:D))", "0 0 1 .ooo./....o/.o..o/..oo.|0 0 1 .o../..o./o.o./o.o./.o..", NULL, M7, 31},
    {"Colori e acqua", "Segui giallo e blu, e annaffia lungo la strada.", "Un passo, poi tre domande: germoglio? Giallo? Blu?", "*(A?0(W)?3(D)?4(S))", "0 0 1 ..oY#/###o#/###bo|0 3 1 #yo.y/#.##./#o##o/.b###", NULL, M7, 31},
    {"La spirale", "Percorri la spirale fino al centro.", "Se davanti è libero fai un passo e annaffia, altrimenti gira a destra.", "*(?1(AW:D))", "0 0 1 .oooooo/      o/ooooo o/o   o o/o ooo o/o     o/ooooooo", NULL, M7, 31},
    {"Il labirinto", "Trova la base in tutti i labirinti, con un programma solo.", "Tieni la mano destra sul muro: gira a destra, finché davanti è chiuso gira a sinistra, poi avanti.", "*(D!2(S)A)", "0 0 1 ....#../.##.#.#/.#...../.#.###./...#.../##.#.##/...#..B|0 0 1 ...#.../##.#.#./...#.#./.###.#./.....#./.#.###./.#....B", NULL, M7, 31},
    {"Labirinto fiorito", "Trova tutti i germogli, anche nei vicoli ciechi.", "È come il labirinto di prima, ma a ogni passo chiedi se c’è un germoglio.", "*(?0(W)D!2(S)A)", "0 0 1 ..o#.../##.#.#./o..#.#./.###.#o/.....#./.#.###./o#...o.|0 0 1 .#o..../.#.##.#/...#..o/.#.#.##/.#...#o/o###.#./..o#...", NULL, M7, 31},
    {"Tutto il prato", "Un prato intero, e i germogli sono dove capita.", "Blocco mio: un passo, e se c’è un germoglio acqua. Poi percorri il prato avanti e indietro, due righe alla volta.", "3(5(F)DFD5(F)SFS)=A?0(W)", "0 0 1 ..o..o/o..o../.oo..o/..o.o./o....o/.o.oo.|0 0 1 .o.o../..o..o/o...o./.o.o.o/...o../o.o..o", NULL, M7, 31},
};
/* the lessons. Three stages each: watch, together, alone. "goal" is what the robot says, "intro" the program that is already there */
#define NLES 10
static const struct { const char *name, *what; Level st[3]; } LES[NLES] = {
    {"Il programma", "Una lista di comandi", {
        {NULL, "Il robot non si muove da solo: legge la lista qui a destra, un blocco alla volta, dall’alto in basso. Tre blocchi Avanti, tre passi.", NULL, "AAA", "0 1 1 ..#./...B/#...", NULL, M0, 0},
        {NULL, "Tocca a te! Per arrivare alla base servono due passi.", NULL, "AA", "0 1 1 #../..B/..#", NULL, M0, 0},
        {NULL, "Quante mattonelle mancano alla base? Metti un Avanti per ognuna, poi premi Vai.", "Servono quattro blocchi Avanti.", "AAAA", "0 1 1 .#.../....B/#..#.", NULL, M0, 0}}},
    {"Girare", "Destra e Sinistra", {
        {NULL, "Destra e Sinistra fanno girare il robot sul posto, senza camminare. La freccia gialla sul prato mostra dove guarda.", NULL, "ADASA", "0 0 1 ..#/#.B", NULL, M1, 0},
        {NULL, "La strada fa una curva a destra.", NULL, "ADA", "0 0 1 ..#/#B.", NULL, M1, 0},
        {NULL, "Adesso la curva è dall’altra parte. Mettiti al posto del robot: da che parte deve girare?", "Due passi, poi gira a sinistra, poi un altro passo.", "AASA", "0 1 1 #.B/...", NULL, M1, 0}}},
    {"L’acqua", "Far sbocciare i fiori", {
        {NULL, "Annaffia fa sbocciare il germoglio che sta sotto il robot. Prima ci arriva sopra, poi lo annaffia.", NULL, "AWAW", "0 1 1 .#./.oo/#..", NULL, M2, 0},
        {NULL, "Porta il robot sul germoglio e fallo fiorire.", NULL, "AAW", "0 1 1 #../..o/.#.", NULL, M2, 0},
        {NULL, "Due germogli e una curva: annaffiali tutti e due.", "Vai sul primo e annaffia. Poi gira a destra, un passo, e annaffia ancora.", "AWDAW", "0 0 1 .o#/#o.", NULL, M2, 0}}},
    {"Ripeti", "Tante volte, pochi blocchi", {
        {NULL, "Ripeti rifà i blocchi che ha dentro. Qui dentro ci sono un passo e l’acqua, e li fa per tre volte. Guarda i giri che contano.", NULL, "3(AW)", "0 1 1 #..#/.ooo/..#.", NULL, M3, 0},
        {NULL, "Cinque passi con un blocco Avanti solo, e poi l’acqua.", NULL, "5(A)W", "0 1 1 .#..#./.....o/#...#.", NULL, M3, 0},
        {NULL, "Quattro germogli in fila. Che cosa si ripete per ognuno?", "Un passo e l’acqua: mettili tutti e due dentro Ripeti.", "4(AW)", "0 1 1 #..#./.oooo/.#..#", NULL, M3, 0}}},
    {"Se", "Il robot si fa una domanda", {
        {NULL, "Se è una domanda: c’è un germoglio qui? Se la risposta è sì, il robot fa quello che c’è dentro. Se è no, passa oltre.", NULL, "4(A?0(W))", "0 1 1 .#..#/.o..o/#..#.", NULL, M3 | B(IF), B(0)},
        {NULL, "Facciamolo insieme: a ogni passo, la domanda.", NULL, "4(A?0(W))", "0 1 1 #..#./..oo./.#..#", NULL, M3 | B(IF), B(0)},
        {NULL, "Due giardini, un programma solo! I germogli cambiano posto, ma la domanda va sempre bene.", "Ripeti 5 volte: un passo, e se c’è un germoglio annaffia.", "5(A?0(W))", "0 1 1 .#..#./..o.oo/#..#..|0 1 1 .#..#./.o.o.o/#..#..", NULL, M3 | B(IF), B(0)}}},
    {"Sempre", "Ricomincia da capo", {
        {NULL, "Sempre ripete senza contare: il robot si ferma quando la missione è riuscita. La domanda guarda il colore: sul giallo gira a destra.", NULL, "*(A?3(D))", "0 0 1 ..y/##./B.y", NULL, M4, B(3) | B(4)},
        {NULL, "Annaffia tutta la fila, senza contare i germogli.", NULL, "*(AW)", "0 1 1 #..#../.ooooo/..#..#", NULL, M4, B(3) | B(4)},
        {NULL, "Mattonelle blu: qui si gira a sinistra. Clicca la domanda per cambiarla.", "Dentro Sempre: un passo, e se sei sul blu gira a sinistra.", "*(A?4(S))", "0 2 1 B.b/##./..b", NULL, M4, B(3) | B(4)}}},
    {"Se... altrimenti", "Due strade possibili", {
        {NULL, "Questo blocco ha due posti: sopra quello che fa se è sì, sotto quello che fa se è no. Davanti è libero? Avanti! Altrimenti gira.", NULL, "*(?1(A:D))", "0 0 1 ..../B##./....", NULL, M5, B(1) | B(2)},
        {NULL, "Il robot segue il muro fino alla base.", NULL, "*(?1(A:D))", "0 0 1 .../##./B..", NULL, M5, B(1) | B(2)},
        {NULL, "Questa strada gira sempre a sinistra. Che cosa cambia?", "Come prima, ma sotto altrimenti metti Sinistra.", "*(?1(A:S))", "0 2 1 ..../B##./....", NULL, M5, B(1) | B(2)}}},
    {"Finché", "Quando non sai quanto è lungo", {
        {NULL, "Finché ripete mentre la risposta è sì. Quando davanti è chiuso smette, e il programma va avanti con il blocco dopo.", NULL, "!1(A)W", "0 1 1 #..#./...o#/.#...", NULL, M6, B(1) | B(2)},
        {NULL, "Cammina fino al sasso, poi gira e vai alla base.", NULL, "!1(A)DA", "0 0 1 ...#/##B.", NULL, M6, B(1) | B(2)},
        {NULL, "Due strade di lunghezza diversa, un programma solo. In fondo si gira a sinistra.", "Finché davanti è libero, avanti. Sinistra. Poi ancora: finché è libero, avanti. E acqua.", "!1(A)S!1(A)W", "0 2 1 ##o#/##.#/...#|0 2 1 #o##/#.##/..##", NULL, M6, B(1) | B(2)}}},
    {"Blocco mio", "Inventi un comando nuovo", {
        {NULL, "Blocco mio è un comando inventato. Che cosa fa è scritto nella scheda Blocco: due passi e acqua. Il robot va a leggerlo ogni volta.", NULL, "FDF=AAW", "0 0 1 ..o/##./..o", NULL, M7, 31},
        {NULL, "Il tuo comando nuovo: un passo con l’acqua. Prima lo insegniamo al robot, poi lo usiamo.", NULL, "FFSF=AW", "0 1 1 #.o/.oo", NULL, M7, 31},
        {NULL, "Tre volte due passi e acqua, con due curve in mezzo. Insegna il pezzo uguale a Blocco mio.", "Nella scheda Blocco: Avanti, Avanti, Annaffia. Nel Programma: Blocco, Destra, Blocco, Destra, Blocco.", "FDFDF=AAW", "0 0 1 ..o/##./o.o", NULL, M7, 31}}},
    {"Trovare l’errore", "Succede a tutti", {
        {NULL, "Il robot si è fermato: il blocco sbagliato ha il bordo rosso. Capita a tutti i programmatori! Guarda dove si è fermato e correggi lì.", NULL, "AAA", "0 1 1 ..#./..#B/....", NULL, M1, 0},
        {NULL, NULL, NULL, "", "0 0 1 .", NULL, 0, 0},
        {NULL, "Questo programma ha un errore. Premi Passo per vedere un comando alla volta, poi trascina fuori dalla lista il blocco di troppo.", "Il robot fa un passo di troppo: togli un Avanti.", "AAW", "0 1 1 #.../..o./.#..", "AAAW", M2, 0}}},
};
static const int LESSON_OF[NLEV] = {1, 2, 3, 0, 0, 0, 4, 0, 0, 0, 0, 0, 5, 6, 0, 7, 8, 0, 9};     /* the lesson (from 1) about what is new in a challenge */
static const struct { const char *name, *sol; } IDEA[5] = {{"La cornice", "4(7(P0A)D)"}, {"Quattro quadrati", "4(4(3(P2A)D)7(A)D)"}, {"Cornice con Blocco mio", "4(FD)=7(P1A)"}, {"In diagonale", "7(P3ADAS)P3"}, {"A strisce", "4(7(P0A)P0D?1(A)D7(P1A)P1S?1(A)S)"}};
static const char DEMO[] = "*(4(5(P0A)D)4(5(P1A)D)4(5(P2A)D)4(5(P3A)D))";

static SDL_Surface *tile_pic[6], *rock_pic[3], *bud_pic, *flower[5], *small_flower[5], *drop, *rob[4], *glad[2], *arrow[4], *sign[NBLOCK], *play_pic, *stop_pic, *step_pic, *undo_pic, *redo_pic, *bin_pic, *speed_pic[2], *tool_pic[7];
static SDL_Surface *hand_pic, *home[2], *back[2], *star[2], *bigstar[2], *bg, *ground, *thumbs[6];
static int mode = HOME, hover = -1, nitems, level, garden_no, gardens, fpage, card, slow = 1, trace, times, editing, tool = 1, helped;
static Item items[90];
static Garden start_g, g;                               /* as it begins, and as it is now */
static Prog prog;
static struct Step { Prog p; Garden g; int help; } undo[30], redo[30];
static int nundo, nredo, tab, cur_at, sel = -1, scroll;
static char cur[128], msg[160];
static int msg_bad, win_stars, win_blocks;
static const Level *lv = &LEV[0];                       /* the challenge or the stage of a lesson on the screen */
static int lesson, stage, ret_level = -1;               /* ret_level: the challenge that sent the kid to a lesson */
/* dragging a block */
static int mx, my, down, down_x, down_y, down_tok = -1, dragging, drop_at = -1;
static Sec hand;
/* the run */
static struct { int state, sec, pc, nf, acts, idle, at_sec, at, err; struct { int at, left, sec; } f[24]; } r;
static int act_kind, old_x, old_y, old_d, ev_kind;
static Uint32 ev_start, ev_len, next_garden;
static struct { char mark[8]; Uint8 stars[NLEV], helped[NLEV], slow, pad[3]; Prog p[NLEV]; Garden fg; Prog fp; Uint8 learned[12]; char name[128]; Uint8 unsaved; } keep = {.mark = "ROBOT__1"};
static Uint32 d_n, d_sum, d_max, a_n, a_sum, a_max;

/* ---------------------------------------------------------------- programs */
static int opens(int k) { return k >= REP && k <= EVER; }
static int match(const Sec *s, int i, int want_else)    /* the "else" or the end that belongs to the block at i */
{
    int d = 0;
    for (int j = i + 1; j < s->n; j++) {
        if (opens(s->t[j].k)) d++;
        else if (s->t[j].k == END) { if (!d) return j; d--; }
        else if (s->t[j].k == ELSE && !d && want_else) return j;
    }
    return s->n - 1;
}
static int head_of(const Sec *s, int i)
{
    int d = 0;
    for (int j = i - 1; j >= 0; j--) { if (s->t[j].k == END) d++; else if (opens(s->t[j].k) && d-- == 0) return j; }
    return 0;
}
static int blocks_in(const Prog *p) { int n = 0; for (int k = 0; k < 2; k++) for (int i = 0; i < p->s[k].n; i++) n += p->s[k].t[i].k < NBLOCK; return n; }
static int depth_at(const Sec *s, int i) { int d = 0; for (int j = 0; j < i; j++) d += opens(s->t[j].k) - (s->t[j].k == END); return d; }
static int deepest(const Sec *s) { int d = 0, m = 0; for (int j = 0; j < s->n; j++) { d += opens(s->t[j].k) - (s->t[j].k == END); m = SDL_max(m, d); } return m; }
static void clean_sec(Sec *s, int own)                  /* never trust a file */
{
    int d = 0, el[8] = {0};
    if (s->n < 0 || s->n > MAXT) { s->n = 0; return; }
    for (int i = 0; i < s->n; i++) {
        Tok *t = &s->t[i];
        int bad = t->k >= NTOK || (own && t->k == OWN);
        if (!bad && opens(t->k)) { if (d >= 5) bad = 1; else el[d++] = t->k == IFELSE; }
        if (!bad && t->k == ELSE) { if (!d || el[d - 1] != 1) bad = 1; else el[d - 1] = 2; }
        if (!bad && t->k == END) { if (!d || el[d - 1] == 1) bad = 1; else d--; }
        if (bad) { s->n = 0; return; }
        t->v = t->k == REP ? SDL_clamp(t->v, 2, 20) : t->k == PLANT || t->k == IF || t->k == IFELSE || t->k == WHILE ? t->v % 5 : 0;
    }
    if (d) s->n = 0;
}
static void clean_garden(Garden *q)
{
    if (q->w < 1 || q->w > 8 || q->h < 1 || q->h > 8 || q->x >= q->w || q->y >= q->h || q->d > 3) { memset(q, 0, sizeof *q); q->w = q->h = 8; q->d = 1; memset(q->ground, 1, 64); return; }
    for (int i = 0; i < 64; i++) { if (q->ground[i] > 4) q->ground[i] = 1; if (q->thing[i] > 7) q->thing[i] = 0; }
    q->ground[q->y * 8 + q->x] |= !q->ground[q->y * 8 + q->x];
    if (q->thing[q->y * 8 + q->x] == 1) q->thing[q->y * 8 + q->x] = 0;
}
static void read_prog(const char *p, Prog *to)
{
    Sec *s = &to->s[0];
    memset(to, 0, sizeof *to);
    for (; *p; p++) {
        Tok t = {0, 0};
        if (*p == '=') { s = &to->s[1]; continue; }
        switch (*p) {
        case 'A': t.k = GO; break; case 'S': t.k = LEFT; break; case 'D': t.k = RIGHT; break; case 'W': t.k = WATER; break; case 'F': t.k = OWN; break;
        case 'P': t.k = PLANT; t.v = (Uint8)(*++p - '0'); break;
        case '*': t.k = EVER; p++; break;
        case '!': t.k = WHILE; t.v = (Uint8)(*++p - '0'); p++; break;
        case '?': { int d = 0; t.k = IF; t.v = (Uint8)(*++p - '0'); p++;
            for (const char *q = p + 1; *q && d >= 0; q++) { d += (*q == '(') - (*q == ')'); if (*q == ':' && !d) t.k = IFELSE; } break; }
        case ':': t.k = ELSE; break; case ')': t.k = END; break;
        default: t.k = REP; while (*p >= '0' && *p <= '9') t.v = (Uint8)(t.v * 10 + *p++ - '0');
        }
        if (s->n < MAXT) s->t[s->n++] = t;
    }
}
static int count_gardens(const char *p) { int n = 1; for (; *p; p++) n += *p == '|'; return n; }
static void read_garden(const char *p, int no, Garden *q)
{
    int x = 0, y = 0;
    while (no) no -= *p++ == '|';
    memset(q, 0, sizeof *q);
    q->x = (Uint8)(p[0] - '0'); q->y = (Uint8)(p[2] - '0'); q->d = (Uint8)(p[4] - '0');
    for (p += 6; *p && *p != '|'; p++) {
        if (*p == '/') { x = 0; y++; continue; }
        int i = y * 8 + x++;
        q->ground[i] = *p == ' ' ? 0 : strchr("yY", *p) ? 2 : strchr("bZ", *p) ? 3 : *p == 'B' ? 4 : 1;
        q->thing[i] = *p == '#' ? 1 : strchr("oYZ", *p) ? 2 : 0;
        q->w = SDL_max(q->w, x);
    }
    q->h = (Uint8)(y + 1);
}

/* ---------------------------------------------------------------- the robot follows the program, one block at a time */
static int free_ahead(void)
{
    int x = g.x + DX[g.d], y = g.y + DY[g.d];
    return x >= 0 && y >= 0 && x < g.w && y < g.h && g.ground[y * 8 + x] && g.thing[y * 8 + x] != 1;
}
static int is_true(int c)
{
    int i = g.y * 8 + g.x;
    return c == 0 ? g.thing[i] == 2 : c == 1 ? free_ahead() : c == 2 ? !free_ahead() : g.ground[i] == (c == 3 ? 2 : 3);
}
static int buds(void) { int n = 0; for (int i = 0; i < 64; i++) n += g.thing[i] == 2; return n; }
static int has_base(void) { return memchr(g.ground, 4, 64) != NULL; }
static Prog good_prog; static unsigned good_mask;      /* the gardens that this very program has solved */
static int solved(void) { return !buds() && (!has_base() || g.ground[g.y * 8 + g.x] == 4); }
static void rewind_run(void) { memset(&r, 0, sizeof r); r.at = -1; g = start_g; next_garden = 0; }
static int step(void)
{
    for (int silent = 0; silent < 500; silent++) {
        const Sec *s = &prog.s[r.sec];
        if (r.pc >= s->n) {
            if (!r.sec) return E_END;
            r.sec = 0; r.pc = r.f[--r.nf].left;         /* back from the own block */
            if (++r.idle > 300) return E_LOOP;
            continue;
        }
        Tok t = s->t[r.pc];
        int at = r.pc;
        if (t.k == END) {
            int h = head_of(s, at), k = s->t[h].k;
            if (k == REP) { if (--r.f[r.nf - 1].left > 0) r.pc = h + 1; else { r.nf--; r.pc++; } }
            else if (k == EVER) r.pc = h + 1;
            else if (k == WHILE) r.pc = h;
            else r.pc++;
            if (++r.idle > 300) { r.at = h; r.at_sec = r.sec; return E_LOOP; }
            continue;
        }
        if (t.k == ELSE) { r.pc = match(s, at, 0) + 1; continue; }
        r.at = at; r.at_sec = r.sec; r.pc++;
        act_kind = t.k; old_x = g.x; old_y = g.y; old_d = g.d;
        if (t.k >= REP && t.k <= OWN) {
            if (t.k == REP) { r.f[r.nf].at = at; r.f[r.nf].sec = r.sec; r.f[r.nf++].left = t.v; }
            if ((t.k == IF || t.k == WHILE) && !is_true(t.v)) r.pc = match(s, at, 0) + 1;
            if (t.k == IFELSE && !is_true(t.v)) r.pc = match(s, at, 1) + 1;
            if (t.k == OWN) { r.f[r.nf].at = -1; r.f[r.nf++].left = r.pc; r.sec = 1; r.pc = 0; }
            return ++r.idle > 300 ? E_LOOP : E_CTRL;
        }
        r.idle = 0; r.acts++;
        if (t.k == GO) { if (!free_ahead()) return E_BUMP; g.x += DX[g.d]; g.y += DY[g.d]; }
        if (t.k == LEFT) g.d = (g.d + 3) & 3;
        if (t.k == RIGHT) g.d = (g.d + 1) & 3;
        if (t.k == WATER) { Uint8 *q = &g.thing[g.y * 8 + g.x]; if (*q != 2) { if (mode != FREE) return E_DRY; } else *q = 3 + (g.x * 3 + g.y * 5) % 5; }
        if (t.k == PLANT) g.thing[g.y * 8 + g.x] = 3 + t.v % 5;
        return mode != FREE && mode != HOME && r.acts > 600 ? E_LOOP : E_ACT;
    }
    return E_LOOP;
}
static int stars_for(int no, int n, int with_help)
{
    Prog p;
    read_prog(LEV[no].sol, &p);
    int best = blocks_in(&p);
    return with_help ? 1 : n <= best ? 3 : n <= best + SDL_max(2, best / 3) ? 2 : 1;
}

/* ---------------------------------------------------------------- saving */
static void file_name(char *p, size_t n) { const char *h = getenv("HOME"); snprintf(p, n, "%s/" SAVEFILE, h ? h : "/tmp"); }
static void load_keep(void)
{
    char p[700];
    static typeof(keep) k;
    file_name(p, sizeof p);
    FILE *f = fopen(p, "rb");
    clean_garden(&keep.fg); keep.slow = 1;
    if (!f) return;
    if (fread(&k, 1, sizeof k, f) >= offsetof(typeof(keep), learned) && !memcmp(k.mark, keep.mark, 8)) {
        for (int i = 0; i < NLEV; i++) { k.stars[i] = SDL_min(k.stars[i], 3); clean_sec(&k.p[i].s[0], 0); clean_sec(&k.p[i].s[1], 1); }
        clean_garden(&k.fg); clean_sec(&k.fp.s[0], 0); clean_sec(&k.fp.s[1], 1);
        k.slow = k.slow != 0; k.name[127] = 0;
        for (int i = 0; i < 12; i++) k.learned[i] = k.learned[i] != 0;
        keep = k;
    }
    fclose(f);
}
static void put_back(void);
/* the free garden: ~/.robot keeps what is on the table, so nothing is lost when the power goes; "I miei lavori" only gets what the kid saves */
static struct { Garden g; Prog p; } settled;            /* as it was saved or opened, or empty */
static int settled_ok = 1;                              /* 0: left unsaved the last time */
static int same_prog(const Prog *a, const Prog *b) { for (int k = 0; k < 2; k++) if (a->s[k].n != b->s[k].n || memcmp(a->s[k].t, b->s[k].t, (size_t)a->s[k].n * sizeof(Tok))) return 0; return 1; }
static int nothing_there(void) { Garden e = {0}; clean_garden(&e); return !prog.s[0].n && !prog.s[1].n && !memcmp(&e, &start_g, sizeof e); }
static int unsaved(void) { return !nothing_there() && (!settled_ok || !same_prog(&settled.p, &prog) || memcmp(&settled.g, &start_g, sizeof start_g)); }
static void settle(void) { settled.g = start_g; settled.p = prog; settled_ok = 1; }
static void make_ground(void);
static void rewind_run(void);
static void step_now(struct Step *s) { s->p = prog; s->g = start_g; s->help = helped; }
static void step_put(const struct Step *s) { prog = s->p; helped = s->help; if (mode == FREE && memcmp(&start_g, &s->g, sizeof start_g)) { start_g = s->g; rewind_run(); make_ground(); } }
static void take_back(void) { if (nundo) step_put(&undo[--nundo]); }                /* as if it had not happened */
static void drop_step(void) { struct Step s; if (!nundo) return; step_now(&s); if (same_prog(&s.p, &undo[nundo - 1].p) && !memcmp(&s.g, &undo[nundo - 1].g, sizeof s.g)) nundo--; }
static void step_back(void) { if (!nundo) return; step_now(&redo[nredo++]); take_back(); }
static void step_on(void) { if (!nredo) return; step_now(&undo[nundo++]); step_put(&redo[--nredo]); }
static void store_keep(void)
{
    char p[700], t[720];
    put_back();
    if (mode == PLAY) keep.p[level] = prog, keep.helped[level] = (Uint8)helped;
    if (mode == FREE) { keep.fp = prog; keep.fg = start_g; memcpy(keep.name, cur, sizeof cur); keep.unsaved = (Uint8)unsaved(); }
    keep.slow = (Uint8)slow;
    file_name(p, sizeof p);
    snprintf(t, sizeof t, "%s.tmp", p);
    FILE *f = fopen(t, "wb");
    int ok = f && fwrite(&keep, sizeof keep, 1, f) == 1 && !fflush(f) && !fsync(fileno(f));
    if (f && fclose(f)) ok = 0;
    if (!ok || rename(t, p)) { fprintf(stderr, "saving %s failed\n", p); unlink(t); }
}
typedef struct { Garden g; Prog p; } Work1;
static int is_garden(const char *n) { const char *x = strrchr(n, '.'); return *n != '.' && x && !strcasecmp(x, ".png") && work_data(n, NULL, 0, MARK); }
static void thumb_page(void)
{
    char p[1100];
    for (int i = 0; i < 6; i++) {
        SDL_FreeSurface(thumbs[i]); thumbs[i] = NULL;
        if (fpage * 6 + i >= nworks) continue;
        snprintf(p, sizeof p, "%s/%s", workdir, works[fpage * 6 + i].name);
        SDL_Surface *s = IMG_Load(p), *c = s ? SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ARGB8888, 0) : NULL;
        SDL_FreeSurface(s);
        if (c && c->w <= 2000 && c->h <= 2000) thumbs[i] = smaller(c, 200, 124);
        SDL_FreeSurface(c);
    }
}

/* ---------------------------------------------------------------- shapes */
static void rbox(int x, int y, int w, int h, int rr, Uint32 c)
{
    for (int v = 0; v < h; v++) {
        double dy = v < rr ? rr - v - .5 : v >= h - rr ? v - (h - rr) + .5 : 0, in = dy > 0 ? rr - sqrt(SDL_max(0, rr * rr - dy * dy)) : 0;
        int a = (int)in, cov = (int)((1 - (in - a)) * 255);
        if (y + v < 0 || y + v >= H || x < 0 || x + w > W) continue;
        SDL_Rect q; SDL_GetClipRect(scr, &q);
        if (y + v < q.y || y + v >= q.y + q.h || x < q.x || x + w > q.x + q.w) { box(scr, (SDL_Rect){x + a, y + v, w - 2 * a, 1}, c); continue; }
        Uint32 *o = (Uint32 *)((Uint8 *)scr->pixels + (y + v) * scr->pitch);
        if (in > 0) { o[x + a] = mix(o[x + a], c, cov); o[x + w - 1 - a] = mix(o[x + w - 1 - a], c, cov); a++; }
        box(scr, (SDL_Rect){x + a, y + v, w - 2 * a, 1}, c);
    }
}
static void add(int kind, int arg, SDL_Rect q) { if (nitems < (int)SDL_arraysize(items)) items[nitems++] = (Item){q, kind, arg}; }
static int is_hover(void) { return hover == nitems; }
static void centred(SDL_Surface *s, int x, int y) { put(s, scr, x - s->w / 2, y - s->h / 2); }
static void pill(int x, int y, int w, int h, const char *s, SDL_Surface *p, int kind, int arg, Uint32 c, SDL_Color fg)
{
    TTF_Font *f = h > 40 ? f18 : f16;
    int tw = 0, pw = p ? p->w : 0;
    if (is_hover()) { rbox(x - 4, y - 4, w + 8, h + 8, h / 2 + 4, c == SUN ? 0xffffff : SUN); rbox(x - 1, y - 1, w + 2, h + 2, h / 2 + 1, NIGHT); }
    rbox(x, y, w, h, h / 2, c);
    if (s) TTF_SizeUTF8(f, s, &tw, NULL);
    int l = x + (w - tw - pw - (s && p ? 4 : 0)) / 2;
    if (p) put(p, scr, l, y + (h - p->h) / 2);
    if (s) text(f, s, l + pw + (p ? 4 : 0), y + (h - TTF_FontHeight(f)) / 2, fg, 0, 0);
    add(kind, arg, (SDL_Rect){x, y, w, h});
}
static int para(TTF_Font *f, const char *s, int x, int y, int w, int lh, SDL_Color c, int show)
{
    char line[400] = "", word[80], trial[500];
    int tw;
    while (*s) {
        int n = (int)strcspn(s, " ");
        snprintf(word, sizeof word, "%.*s", n, s);
        s += n; while (*s == ' ') s++;
        snprintf(trial, sizeof trial, "%s%s%s", line, *line ? " " : "", word);
        TTF_SizeUTF8(f, trial, &tw, NULL);
        if (tw > w && *line) { if (show) text(f, line, x, y, c, 0, 0); y += lh; snprintf(line, sizeof line, "%s", word); }
        else snprintf(line, sizeof line, "%.*s", (int)sizeof line - 1, trial);
    }
    if (*line) { if (show) text(f, line, x, y, c, 0, 0); y += lh; }
    return y;
}

/* ---------------------------------------------------------------- the garden */
static SDL_Rect AREA = {4, 62, 436, 340};               /* smaller in a lesson, below the words of the robot */
static int gx(double x, double y) { return AREA.x + AREA.w / 2 + (int)lround((x - y) * 27 - (g.w - g.h) * 13.5); }
static int gy(double x, double y) { return AREA.y + (AREA.h - (g.w + g.h - 2) * 16 - 46) / 2 + 28 + (int)lround((x + y) * 16); }
static int cell_at(int px, int py)
{
    double u = (px - gx(0, 0)) / 27.0, v = (py - gy(0, 0)) / 16.0;
    int x = (int)floor((u + v) / 2 + .5), y = (int)floor((v - u) / 2 + .5);
    return x < 0 || y < 0 || x >= g.w || y >= g.h ? -1 : y * 8 + x;
}
static void make_ground(void)                           /* the squares never change while the robot moves, so they are drawn once */
{
    SDL_Surface *old = scr;
    AREA = mode == LEARN ? (SDL_Rect){4, 156, 436, 214} : (SDL_Rect){4, 62, 436, 340};
    scr = ground;
    put(bg, scr, 0, 0);
    for (int y = 0; y < g.h; y++) for (int x = 0; x < g.w; x++) {
        int k = g.ground[y * 8 + x];
        if (k) put(tile_pic[k == 1 ? (x + y) & 1 : k], scr, gx(x, y) - 28, gy(x, y) - 17);
        else if (editing) put(tile_pic[5], scr, gx(x, y) - 28, gy(x, y) - 17);
    }
    scr = old;
}
static double part(void) { return ev_len ? SDL_min(1.0, (SDL_GetTicks() - ev_start) / (double)ev_len) : 1; }
static SDL_Rect robot_box(void)
{
    SDL_Rect a = {gx(g.x, g.y) - 42, gy(g.x, g.y) - 78, 84, 108}, b = a, q;
    if (ev_len) { b.x = gx(old_x, old_y) - 42; b.y = gy(old_x, old_y) - 78; }
    SDL_UnionRect(&a, &b, &q);
    SDL_IntersectRect(&q, mode == LEARN ? &AREA : &(SDL_Rect){0, 60, 444, 344}, &q);
    return q;
}
static void draw_garden(SDL_Rect clip)
{
    double p = part(), rx = g.x, ry = g.y, hop = 0;
    int d = g.d, act = ev_len && p < 1 && ev_kind != E_CTRL ? act_kind : -1;
    if (act == GO) {
        if (ev_kind == E_BUMP) { double k = .3 * sin(p * M_PI); rx += DX[g.d] * k; ry += DY[g.d] * k; }
        else { rx = old_x + (g.x - old_x) * p; ry = old_y + (g.y - old_y) * p; hop = 5 * fabs(sin(p * M_PI * 2)); }
    }
    if ((act == LEFT || act == RIGHT) && p < .5) d = old_d;
    if (act == LEFT || act == RIGHT) hop = 7 * sin(p * M_PI);
    if (r.state == WON) hop = 12 * fabs(sin(SDL_GetTicks() / 170.0));
    int own = (int)floor(ry + .5) * 8 + (int)floor(rx + .5);
    SDL_SetClipRect(scr, &clip);
    SDL_BlitSurface(ground, &clip, scr, &(SDL_Rect){clip.x, clip.y, 0, 0});
    if (editing && hover < 0 && !down) { int c = cell_at(mx, my); if (c >= 0) put(tile_pic[5], scr, gx(c % 8, c / 8) - 28, gy(c % 8, c / 8) - 17); }
    for (int s = 0; s <= g.w + g.h - 2; s++) for (int y = 0; y < g.h; y++) {
        int x = s - y, i = y * 8 + x;
        if (x < 0 || x >= g.w) continue;
        int X = gx(x, y), Y = gy(x, y), t = g.thing[i];
        if (t == 1) put(rock_pic[(x * 7 + y * 3 + g.w) % 3], scr, X - 28, Y - 42);
        if (i == own) {
            int RX = gx(rx, ry), RY = gy(rx, ry);
            put(arrow[d], scr, RX - 28, RY - 17);
            put(r.state == WON && (d == 1 || d == 2) ? glad[d - 1] : rob[d], scr, RX - 30, RY - 58 - (int)hop);
            if (act == WATER) for (int k = 0; k < 4; k++) { double q = fmod(p * 2 + k * .25, 1); put(drop, scr, RX - 24 + k * 6, RY - 26 + (int)(q * 22)); }
        }
        if (t >= 2) {
            SDL_Surface *f = t == 2 ? bud_pic : flower[t - 3];
            if (i == own && act == WATER && ev_kind == E_ACT) f = p < .4 ? bud_pic : p < .75 ? small_flower[t - 3] : f;
            if (i == own && act == PLANT) f = p < .5 ? small_flower[t - 3] : f;
            put(f, scr, X - 12 - 22, Y + 4 - 38);
        }
    }
    SDL_SetClipRect(scr, NULL);
}

/* ---------------------------------------------------------------- the list of blocks */
enum { PALX = 446, PALW = 104, LX = 556, LY = 98, LW = 238, LH = 348 };
static int ypos[MAXT + 1], ytotal;
static void layout(void)
{
    const Sec *s = &prog.s[tab];
    int y = 0;
    for (int i = 0; i < s->n; i++) { ypos[i] = y; y += s->t[i].k == END ? 13 : s->t[i].k == ELSE ? 25 : 32; }
    ypos[s->n] = y; ytotal = y + 40;
    scroll = SDL_clamp(scroll, 0, SDL_max(0, ytotal - LH));
}
static void see(int i)                                  /* scrolls so that row i can be seen */
{
    layout();
    if (i < 0) return;
    if (ypos[i] < scroll) scroll = ypos[i];
    if (ypos[i] + 44 > scroll + LH) scroll = ypos[i] + 44 - LH;
    layout();
}
static int has_cond(int k) { return k == IF || k == IFELSE || k == WHILE; }
static void draw_block(Tok t, int x, int y, int w, int selected, int show_items, int at)
{
    Uint32 c = BCOL[t.k];
    int h = t.k == ELSE ? 23 : 30, now = r.state != IDLE && r.at == at && r.at_sec == tab && show_items, bad = now && r.err;
    if (selected || now) rbox(x - 2, y - 2, w + 4, h + 4, 9, bad ? BAD : now ? 0xffffff : SUN);
    if (now) { rbox(x, y, w, h, 7, NIGHT); rbox(x + 1, y + 1, w - 2, h - 2, 6, c); } else rbox(x, y, w, h, 7, c);
    if (t.k == ELSE) { text(f15, "altrimenti", x + 12, y + 2, WHITE, 0, 0); return; }
    if (t.k == IF || t.k == IFELSE || t.k == WHILE) text(f16, t.k == WHILE ? "Finché" : "Se", x + 8, y + 5, WHITE, 0, 0);
    else { put(sign[t.k], scr, x + 5, y + 3); text(f16, BNAME[t.k], x + 34, y + 5, WHITE, 0, 0); }
    SDL_Rect q = {0, y + 4, 0, 22};
    if (has_cond(t.k)) {
        int tw; TTF_SizeUTF8(f15, COND[t.v], &tw, NULL);
        q.x = x + (t.k == WHILE ? 63 : 32); q.w = tw + 12;
        rbox(q.x, q.y, q.w, q.h, 6, mix(c, 0, 90)); text(f15, COND[t.v], q.x + 6, y + 6, YELLOW, 0, 0);
    }
    if (t.k == REP) {
        char n[24];
        snprintf(n, sizeof n, "%d", t.v);
        q.x = x + 90; q.w = 76;
        for (int i = r.nf - 1; show_items && r.state != IDLE && i >= 0; i--) if (r.f[i].at == at && r.f[i].sec == tab) {       /* while it runs: which round this is */
            snprintf(n, sizeof n, "%d di %d", t.v - r.f[i].left + 1, t.v);
            rbox(q.x, q.y, 110, q.h, 6, YELLOW.r << 16 | YELLOW.g << 8 | YELLOW.b); text(f16, "giro", q.x + 8, y + 5, DARK, 0, 0); text(f16, n, q.x + 44, y + 5, DARK, 0, 0);
            return;
        }
        rbox(q.x, q.y, q.w, q.h, 6, mix(c, 0, 90));
        text(f18, "−", q.x + 12, y + 3, WHITE, 1, 0); text(f18, n, q.x + 38, y + 4, YELLOW, 1, 0); text(f18, "+", q.x + 64, y + 3, WHITE, 1, 0);
    }
    if (t.k == PLANT) { q.x = x + 96; q.w = 38; rbox(q.x, q.y - 1, q.w, 24, 6, mix(c, 0, 90)); SDL_BlitSurface(small_flower[t.v], &(SDL_Rect){8, 10, 28, 20}, scr, &(SDL_Rect){q.x + 5, q.y, 0, 0}); }
    if (selected && r.state == IDLE) text(f20, "×", x + w - 12, y + 2, WHITE, 1, 0);
}
static int row_w(int d) { return LW - 16 - d * 12; }
static void draw_panel(void)
{
    const Sec *s = &prog.s[tab];
    SDL_Rect clip = {LX, LY, LW, LH};
    int d = 0, stack[8], sd = 0;
    rbox(LX, LY - 4, LW, LH + 8, 12, DEEP);
    layout();
    SDL_SetClipRect(scr, &clip);
    if (!s->n && !dragging) para(f15, tab ? "Riempi il tuo blocco: clicca i comandi a sinistra." : "Clicca un blocco a sinistra: finisce qui.", LX + 18, LY + 30, LW - 36, 22, LILAC, 1);
    for (int i = 0; i < s->n; i++) {                    /* the frames of the blocks that hold others, below the rows */
        if (opens(s->t[i].k)) stack[sd++ & 7] = i;
        if (s->t[i].k == END && sd) { int h = stack[--sd & 7], x = LX + 8 + sd * 12, y = LY + ypos[h] - scroll; rbox(x, y + 10, 9, ypos[i] + 10 - ypos[h] - 10, 4, BCOL[s->t[h].k]); rbox(x, LY + ypos[i] - scroll, 70, 10, 5, BCOL[s->t[h].k]); }
    }
    for (int i = 0; i < s->n; i++) {
        int k = s->t[i].k, y = LY + ypos[i] - scroll;
        if (k == END) { d--; continue; }
        if (y > LY - 40 && y < LY + LH) draw_block(s->t[i], LX + 8 + (d - (k == ELSE)) * 12, y, k == ELSE ? 96 : row_w(d), i == sel, 1, i);
        if (opens(k)) d++;
    }
    int m = dragging ? drop_at : r.state == IDLE ? cur_at : -1;
    if (m >= 0 && (s->n || dragging)) { int x = LX + 8 + depth_at(s, m) * 12, y = LY + ypos[m] - scroll - 2; if (y < LY) y = LY; box(scr, (SDL_Rect){x, y, 110, 3}, SUN); disc(scr, x, y + 1, 4, SUN); }
    SDL_SetClipRect(scr, NULL);
    if (ytotal - 40 > LH) { int h = LH * LH / ytotal; rbox(LX + LW - 6, LY + (LH - h) * scroll / SDL_max(1, ytotal - LH), 4, h, 2, MAUVE); }
}
static int allowed(void) { return mode == PLAY || mode == LEARN ? lv->blocks : ~0; }
static int work(void) { return mode == PLAY || mode == FREE || mode == LEARN; }
static int watching(void) { return mode == LEARN && stage == 0; }
static int own_ok(void) { return (allowed() & B(OWN)) != 0; }
static int conds(void) { return mode == PLAY || mode == LEARN ? lv->conds : 31; }
static void draw_palette(void)
{
    int y = 62, bin = dragging && mx < LX;
    for (int k = 0; k < NBLOCK && !watching(); k++) {
        if (!(allowed() & B(k))) continue;
        int no = k == OWN && tab, h = 33;
        if (is_hover() && !no) rbox(PALX - 3, y - 3, PALW + 6, h + 6, 10, SUN);
        rbox(PALX, y, PALW, h, 8, no ? 0x6b4a80 : BCOL[k]);
        put(sign[k], scr, PALX + 3, y + 5);
        text(f15, PNAME[k], PALX + 28, y + 7, no ? LILAC : WHITE, 0, PALW - 29);
        add(K_PAL, k, (SDL_Rect){PALX, y, PALW, h});
        y += 37;
    }
    if (bin && down_tok >= 0) { rbox(PALX - 4, 60, PALW + 6, 412, 14, 0xb83a56); centred(bin_pic, PALX + PALW / 2, 240); text(f15, "Lascia qui", PALX + PALW / 2, 262, WHITE, 1, 0); text(f15, "per togliere", PALX + PALW / 2, 282, WHITE, 1, 0); }
}
static void draw_side(void)
{
    char s[80];
    put(bg, scr, 0, 0);
    draw_palette();
    int n = blocks_in(&prog);
    for (int k = 0; k <= own_ok(); k++) {
        int x = LX + k * 90, w = k ? 56 : 86;
        if (is_hover()) rbox(x - 2, 60, w + 4, 32, 12, SUN);
        rbox(x, 62, w, 28, 10, tab == k ? DEEP : PLUM);
        if (tab == k) box(scr, (SDL_Rect){x + 12, 87, w - 24, 3}, SUN);
        text(f15, k ? "Blocco" : "Programma", x + w / 2, 66, tab == k ? WHITE : LILAC, 1, 0);
        add(K_TAB, k, (SDL_Rect){x, 62, w, 28});
    }
    for (int k = mode == FREE ? 2 : 0; k < 3 && !watching(); k++) {     /* in the free game Annulla and Rifai are in the top bar */
        int x = LX + 151 + k * 30, on = k == 2 ? n > 0 : k ? nredo > 0 : nundo > 0;
        SDL_Surface *p = k == 2 ? bin_pic : k ? redo_pic : undo_pic;
        if (on && is_hover()) rbox(x - 2, 60, 31, 32, 12, SUN);
        rbox(x, 62, 27, 28, 10, PLUM);
        SDL_SetSurfaceAlphaMod(p, on ? 255 : 80); centred(p, x + 13, 76);
        if (on) add(k == 2 ? K_CLEAR : k ? K_REDO : K_UNDO, 0, (SDL_Rect){x, 62, 27, 28});
    }
    draw_panel();
    if (mode == PLAY) { Prog p; read_prog(lv->sol, &p); snprintf(s, sizeof s, "Blocchi: %d   (3 stelle: %d)", n, blocks_in(&p)); }
    else snprintf(s, sizeof s, "Blocchi: %d", n);
    text(f15, s, LX + LW / 2, 454, LILAC, 1, 0);
}

/* ---------------------------------------------------------------- "together": what the kid has to click next */
enum { G_NONE, G_ADD, G_VALUE, G_CURSOR, G_TAB, G_UNDO, G_RUN };
typedef struct { int kind, i, v; } Guide;
static int part_of(const Sec *s, int n, Sec *to, int *last)     /* the target with only its first n blocks; last: where block n is */
{
    int c = 0, open[8], d = 0;
    to->n = 0; *last = 0;
    for (int i = 0; i < s->n; i++) {
        Tok t = s->t[i];
        int in;
        if (t.k < NBLOCK) { in = c++ < n; if (opens(t.k)) open[d++ & 7] = in; if (in && c == n) *last = to->n; }
        else { in = d ? open[(d - 1) & 7] : 0; if (t.k == END && d) d--; }
        if (in) to->t[to->n++] = t;
    }
    return c;
}
static Guide guide(void)
{
    Prog goal;
    if (mode != LEARN || stage != 1) return (Guide){G_NONE, 0, 0};
    read_prog(lv->sol, &goal);
    for (int q = 0; q < 2; q++) {                       /* the own block first */
        int k = !q, all, at, j;
        const Sec *have = &prog.s[k], *want = &goal.s[k];
        Sec part;
        all = part_of(want, 0, &part, &at);
        for (j = all; j >= 0; j--) {
            part_of(want, j, &part, &at);
            int same = part.n == have->n;
            for (int i = 0; same && i < part.n; i++) same = part.t[i].k == have->t[i].k;
            if (same) break;
        }
        if (j < 0) return tab != k ? (Guide){G_TAB, k, 0} : (Guide){G_UNDO, 0, 0};
        for (int i = 0; i < part.n; i++) if (part.t[i].v != have->t[i].v) return tab != k ? (Guide){G_TAB, k, 0} : (Guide){G_VALUE, i, part.t[i].v};
        if (j == all) continue;
        part_of(want, j + 1, &part, &at);
        if (tab != k) return (Guide){G_TAB, k, 0};
        return cur_at != at ? (Guide){G_CURSOR, at, 0} : (Guide){G_ADD, part.t[at].k, 0};
    }
    return (Guide){G_RUN, 0, 0};
}
static void guide_words(Guide q, char *s, size_t n)
{
    const Sec *p = &prog.s[tab];
    *s = 0;
    switch (q.kind) {
    case G_ADD: snprintf(s, n, q.i == OWN ? "Clicca il blocco rosa, il tuo." : "Clicca il blocco %s.", PNAME[q.i]); break;
    case G_VALUE:
        if (p->t[q.i].k == REP) snprintf(s, n, "Clicca %s finché il numero è %d.", p->t[q.i].v < q.v ? "+" : "−", q.v);
        else snprintf(s, n, "Clicca la domanda finché dice: %s.", COND[q.v]);
        break;
    case G_CURSOR: snprintf(s, n, q.i > 0 && p->t[q.i - 1].k == ELSE ? "Clicca altrimenti: il blocco dopo va lì sotto." : q.i == p->n ? "Clicca qui sotto, fuori dal blocco: si continua lì." : "Clicca la riga con il bordo giallo."); break;
    case G_TAB: snprintf(s, n, q.i ? "Apri la scheda Blocco." : "Ora torna alla scheda Programma."); break;
    case G_UNDO: snprintf(s, n, "Questo pezzo non serve: clicca la freccia per tornare indietro."); break;
    case G_RUN: snprintf(s, n, "Il programma è pronto. Premi Vai!"); break;
    }
}
static SDL_Rect guide_rect(Guide q)
{
    const Sec *p = &prog.s[tab];
    SDL_Rect z = {0, 0, 0, 0};
    int kind = q.kind == G_ADD ? K_PAL : q.kind == G_TAB ? K_TAB : q.kind == G_UNDO ? K_UNDO : q.kind == G_RUN ? K_RUN : -1;
    for (int i = 0; i < nitems; i++) if (items[i].kind == kind && (kind == K_UNDO || kind == K_RUN || items[i].arg == q.i)) return items[i].r;
    layout();
    if (q.kind == G_VALUE) {
        int k = p->t[q.i].k, x = LX + 8 + depth_at(p, q.i) * 12, y = LY + ypos[q.i] - scroll;
        z = k == REP ? (SDL_Rect){x + (p->t[q.i].v < q.v ? 140 : 88), y + 2, 28, 26} : (SDL_Rect){x + (k == WHILE ? 60 : 30), y + 2, 140, 26};
    }
    if (q.kind == G_CURSOR) {
        int i = SDL_max(0, q.i - 1), els = q.i > 0 && p->t[i].k == ELSE;
        z = q.i == p->n ? (SDL_Rect){LX + 8, LY + ypos[p->n] - scroll + 4, LW - 16, 32} : (SDL_Rect){LX + 8 + SDL_max(0, depth_at(p, i) - (els || p->t[i].k == END)) * 12, LY + ypos[i] - scroll, 100, els ? 23 : p->t[i].k == END ? 11 : 30};
    }
    return z;
}
static void frame(SDL_Rect z, Uint32 c)                 /* a thick border, and the hand that points at it */
{
    SDL_Rect q = {z.x - 5, z.y - 5, z.w + 10, z.h + 10};
    aiuto_box(scr, q.x, q.y, q.w, q.h, SDL_min(12, q.h / 2), 4, c);
    int x = SDL_min(z.x + z.w - 14, W - 34), y = z.y + z.h - 8;
    if (y + 40 > H) { x = z.x + z.w - 6; y = H - 42; }
    put(hand_pic, scr, x - 6, y);
}

/* ---------------------------------------------------------------- screens */
static void message(const char *s, int bad) { snprintf(msg, sizeof msg, "%s", s); msg_bad = bad; }
static void draw_message(void)
{
    int w;
    if (!*msg) return;
    TTF_SizeUTF8(f16, msg, &w, NULL);
    w = SDL_min(w + 28, 432);
    rbox(222 - w / 2, 372, w, 30, 15, msg_bad ? BAD : SUN);
    text(f16, msg, 222, 378, DARK, 1, 420);
}
static void header(const char *title, const char *sub)
{
    put((mode == HOME ? home : back)[is_hover()], scr, 12, 2);
    add(K_BACK, 0, (SDL_Rect){20, 10, 118, 44});
    if (!sub) text(f28, title, 204, 14, WHITE, 0, 420); else text(f20, title, 204, 8, WHITE, 0, mode == LEARN ? 270 : mode == FREE ? 138 : 420);
    if (sub) text(f15, sub, 204, 34, LILAC, 0, mode == LEARN ? 270 : mode == FREE ? 138 : 480);
}
static void draw_lesson_controls(void)
{
    const char *last = ret_level >= 0 ? "Alla sfida" : lesson + 1 < NLES ? "Continua" : "Fine";
    int busy = r.state == RUNNING || r.state == PAUSED;
    if (stage == 0) {
        pill(8, 412, 126, 48, busy ? "Ferma" : "Rivedi", busy ? stop_pic : play_pic, K_RUN, 0, busy ? 0xd9486a : 0xffffff, busy ? WHITE : DARK);
        pill(144, 412, 112, 48, "Passo", step_pic, K_STEP, 0, MAUVE, WHITE);
        pill(310, 412, 126, 48, "Tocca a te", NULL, K_NEXT, 0, SUN, DARK);
        return;
    }
    if (r.state == WON) {
        text(f20, stage == 2 ? "Lezione imparata!" : "Hai fatto un programma!", 12, 424, WHITE, 0, 270);
        pill(310, 412, 126, 48, stage == 2 ? last : "Continua", NULL, K_NEXT, 0, SUN, DARK);
        return;
    }
    pill(8, 412, 116, 48, busy ? "Ferma" : "Vai", busy ? stop_pic : play_pic, K_RUN, 0, busy ? 0xd9486a : SUN, busy ? WHITE : DARK);
    if (stage == 1) return;
    pill(134, 412, 112, 48, "Passo", step_pic, K_STEP, 0, MAUVE, WHITE);
    pill(256, 412, 92, 48, "Aiuto", NULL, K_HELP, 0, 0x6fd38b, DARK);
}
static void draw_bubble(void)                           /* what the robot says in a lesson */
{
    char s[160];
    Guide q = guide();
    rbox(8, 62, 428, 88, 16, 0xffffff);
    for (int i = 0; i < 10; i++) box(scr, (SDL_Rect){210 + i, 150 + i, 20 - 2 * i, 1}, 0xffffff);
    if (r.state != IDLE) q.kind = G_NONE;
    int n = q.kind ? 1 : 0, y = 0;
    if (n) guide_words(q, s, sizeof s);
    int h = para(f16, lv->goal, 0, 0, 404, 20, DARK, 0) + (n ? para(f16, s, 0, 0, 404, 20, DARK, 0) + 4 : 0);
    y = para(f16, lv->goal, 20, 62 + (88 - h) / 2, 404, 20, DARK, 1);
    if (n) para(f16, s, 20, y + 4, 404, 20, (SDL_Color){0xb0, 0x3a, 0x9a, 255}, 1);
    if (n && !card) { SDL_Rect z = guide_rect(q); if (z.w) { frame(z, SUN); if (trace) printf("HAND %d %d\n", z.x + z.w / 2, z.y + z.h / 2), fflush(stdout); } }
}
static void draw_controls(void)
{
    char s[60];
    if (mode == LEARN) { draw_lesson_controls(); return; }
    if (r.state == WON) {
        for (int i = 0; i < 3; i++) put(bigstar[i < win_stars], scr, 8 + i * 42, 416);
        snprintf(s, sizeof s, win_blocks == 1 ? "%d blocco" : "%d blocchi", win_blocks);
        text(f18, s, 140, 425, WHITE, 0, 90);
        pill(236, 412, 88, 48, "Rifai", NULL, K_AGAIN, 0, 0xffffff, DARK);
        pill(334, 412, 102, 48, level + 1 < NLEV ? "Continua" : "Fine", NULL, K_NEXT, 0, SUN, DARK);
        return;
    }
    if (editing) {
        for (int i = 0; i < 7; i++) {
            int x = 6 + i * 49;
            if (is_hover() || tool == i) rbox(x - 1, 411, 48, 50, 12, tool == i ? SUN : 0xffffff);
            rbox(x + 2, 414, 42, 44, 9, MAUVE); centred(tool_pic[i], x + 23, 436);
            add(K_TOOL, i, (SDL_Rect){x, 412, 46, 48});
        }
        pill(354, 412, 82, 48, "Fatto", NULL, K_EDIT, 0, SUN, DARK);
        return;
    }
    int f = mode == FREE;
    if (r.state == IDLE || r.state == ENDED) pill(8, 412, f ? 88 : 116, 48, "Vai", play_pic, K_RUN, 0, 0x5fd67c, DARK);
    else pill(8, 412, f ? 88 : 116, 48, "Ferma", stop_pic, K_RUN, 0, 0xd9486a, WHITE);
    pill(f ? 104 : 134, 412, f ? 100 : 112, 48, "Passo", step_pic, K_STEP, 0, MAUVE, WHITE);
    pill(f ? 212 : 256, 412, f ? 48 : 110, 48, f ? NULL : slow ? "Piano" : "Veloce", speed_pic[!slow], K_SPEED, 0, MAUVE, WHITE);
    if (f) { pill(268, 412, 60, 48, "Idee", NULL, K_IDEA, 0, 0xffffff, DARK); pill(336, 412, 100, 48, "Giardino", NULL, K_EDIT, 0, 0xffffff, DARK); }
}
static void draw_card(void)                             /* a new block explained, or a hint */
{
    const char *s = card == 1 ? lv->intro : lv->hint;
    int h = para(f18, s, 0, 0, 500, 27, WHITE, 0), y = (480 - h - 150) / 2;
    nitems = 0;
    for (int v = 0; v < H; v++) { Uint32 *o = (Uint32 *)((Uint8 *)scr->pixels + v * scr->pitch); for (int x = 0; x < W; x++) o[x] = (o[x] >> 1) & 0x7f7f7f; }
    rbox(118, y - 2, 564, h + 154, 26, SUN); rbox(121, y + 1, 558, h + 148, 24, PLUM);
    centred(rob[1], 160, y + 34);
    text(f20, card == 1 ? "Una cosa nuova" : "Un aiuto", 200, y + 24, YELLOW, 0, 0);
    para(f18, s, 150, y + 68, 500, 27, WHITE, 1);
    if (card == 1 && LESSON_OF[level]) pill(150, y + h + 86, 210, 46, "Fammelo vedere", play_pic, K_SHOWME, 0, 0xffffff, DARK);
    pill(card == 1 && !LESSON_OF[level] ? 325 : 470, y + h + 86, 150, 46, "Ho capito", NULL, K_OK, 0, SUN, DARK);
    if (card == 2) pill(150, y + h + 86, 230, 46, "Mostra la soluzione", NULL, K_SOL, 0, MAUVE, WHITE);
}
static void garden_dots(int all)                        /* which garden this is; all = 0 while only the robot is drawn */
{
    char s[16];
    int y = AREA.y + 4;
    text(f15, "Giardino", 10, y + 4, LILAC, 0, 0);
    for (int i = 0; i < gardens; i++) {
        int x = 80 + i * 32;
        if (all && is_hover()) disc(scr, x + 13, y + 13.5, 15, 0xffffff);
        disc(scr, x + 13, y + 13.5, 13, i == garden_no ? SUN : r.state == WON || i < garden_no * (r.state != IDLE) ? GOOD : MAUVE);
        snprintf(s, sizeof s, "%d", i + 1);
        text(f16, s, x + 13, y + 4, i == garden_no ? DARK : WHITE, 1, 0);
        if (all) add(K_GARDEN, i, (SDL_Rect){x, y, 27, 27});
    }
}
static SDL_Rect last_robot;                             /* the piece of the screen where it was drawn last */
static int chapter_stars(int c) { int n = 0; for (int i = 0; i < 6; i++) n += keep.stars[c * 6 + i]; return n; }
static void draw(void)
{
    char s[200];
    Uint32 t0 = SDL_GetTicks();
    if (!(scr = SDL_GetWindowSurface(win))) return;
    nitems = 0;
    if (work()) draw_side(); else put(bg, scr, 0, 0);
    if (mode == HOME) {
        int all = 0;
        for (int i = 0; i < 5; i++) all += chapter_stars(i);
        header("Robot", NULL);
        draw_garden(AREA);
        int done = 0;
        for (int i = 0; i < NLES; i++) done += keep.learned[i];
        for (int k = 0; k < 3; k++) {                   /* 2 learn, 0 the challenges, 1 free play */
            int y = 72 + k * 110, i = k ? k - 1 : 2, first = i == 2 && !done && !all;
            if (is_hover() || first) rbox(456, y - 4, 320, 106, 22, is_hover() && first ? 0xffffff : SUN);
            rbox(460, y, 312, 98, 18, is_hover() ? MAUVE : CARD);
            text(f28, i == 2 ? "Impara" : i ? "Gioco libero" : "Le sfide", 484, y + 14, WHITE, 0, 0);
            if (i == 2) snprintf(s, sizeof s, first ? "Comincia da qui: un blocco alla volta" : "Lezioni fatte: %d su %d", done, NLES);
            else snprintf(s, sizeof s, i ? "Il tuo giardino, i tuoi programmi" : all ? "Stelle: %d su 90" : "30 giardini da far fiorire", all);
            text(f16, s, 484, y + 56, LILAC, 0, 280);
            if (!i) for (int q = 0; q < 3; q++) put(star[q < (all + 29) / 30], scr, 640 + q * 38, y + 14);
            add(K_CARD, i, (SDL_Rect){460, y, 312, 98});
        }
        para(f16, "Metti in fila i comandi: il robot giardiniere li esegue uno alla volta.", 484, 408, 290, 24, LILAC, 1);
    } else if (mode == LIST) {
        int next = 0;
        while (next < NLEV && keep.stars[next]) next++;
        header("Le sfide", NULL);
        for (int c = 0; c < 5; c++) {
            int y = 66 + c * 81;
            text(f18, CHAPTER[c][0], 22, y + 14, WHITE, 0, 200);
            text(f15, CHAPTER[c][1], 22, y + 38, LILAC, 0, 200);
            for (int i = 0; i < 6; i++) {
                int x = 222 + i * 94, n = c * 6 + i;
                if (is_hover() || n == next) rbox(x - 3, y - 3, 92, 76, 16, is_hover() ? 0xffffff : SUN);
                rbox(x, y, 86, 70, 13, is_hover() ? MAUVE : keep.stars[n] ? 0x7a3fa5 : CARD);
                snprintf(s, sizeof s, "%d", n + 1);
                text(f20, s, x + 43, y + 8, WHITE, 1, 0);
                for (int k = 0; k < 3; k++) put(star[k < keep.stars[n]], scr, x + 7 + k * 24, y + 38);
                add(K_LEVEL, n, (SDL_Rect){x, y, 86, 70});
            }
        }
    } else if (mode == SCHOOL) {
        int next = 0;
        while (next < NLES && keep.learned[next]) next++;
        header("Impara", NULL);
        for (int i = 0; i < NLES; i++) {
            int x = 22 + i / 5 * 384, y = 66 + i % 5 * 81;
            if (is_hover() || i == next) rbox(x - 3, y - 3, 378, 76, 18, is_hover() ? 0xffffff : SUN);
            rbox(x, y, 372, 70, 15, is_hover() ? MAUVE : keep.learned[i] ? 0x7a3fa5 : CARD);
            disc(scr, x + 36, y + 34.5, 21, keep.learned[i] ? SUN : NIGHT);
            snprintf(s, sizeof s, "%d", i + 1);
            text(f20, s, x + 36, y + 23, keep.learned[i] ? DARK : WHITE, 1, 0);
            text(f18, LES[i].name, x + 72, y + 12, WHITE, 0, 240); text(f15, LES[i].what, x + 72, y + 38, LILAC, 0, 240);
            put(star[keep.learned[i]], scr, x + 334, y + 23);
            add(K_LESSON, i, (SDL_Rect){x, y, 372, 70});
        }
    } else if (mode == OPEN) {
        header("I tuoi giardini", NULL);
        if (!nworks) text(f18, "Non hai ancora salvato nessun giardino.", 400, 220, LILAC, 1, 0);
        for (int i = 0; i < 6 && fpage * 6 + i < nworks; i++) {
            int x = 60 + i % 3 * 235, y = 76 + i / 3 * 184;
            if (is_hover()) rbox(x - 4, y - 4, 218, 174, 18, SUN);
            rbox(x, y, 210, 166, 14, CARD);
            if (thumbs[i]) centred(thumbs[i], x + 105, y + 68);
            snprintf(s, sizeof s, "%s", works[fpage * 6 + i].name); nome_corto(s);
            text(f16, s, x + 105, y + 138, WHITE, 1, 194);
            add(K_FILE, fpage * 6 + i, (SDL_Rect){x, y, 210, 166});
        }
        if (fpage) pill(500, 10, 130, 44, "Più nuovi", NULL, K_MORE, -1, 0xffffff, DARK);
        if ((fpage + 1) * 6 < nworks) pill(645, 10, 135, 44, "Più vecchi", NULL, K_MORE, 1, 0xffffff, DARK);
    } else {
        if (mode == PLAY) { snprintf(s, sizeof s, "%d. %s", level + 1, LEV[level].name); header(s, lv->goal); pill(696, 10, 92, 42, "Aiuto", NULL, K_HELP, 0, 0x6fd38b, DARK); }
        else if (mode == LEARN) {
            static const char *const N[3] = {"Guarda", "Insieme", "Da solo"};
            char t[80];
            snprintf(t, sizeof t, "Lezione %d di %d", lesson + 1, NLES);
            header(LES[lesson].name, t);
            for (int i = 0; i < 3; i++) if (LES[lesson].st[i].goal) pill(488 + i * 102, 14, 96, 36, N[i], NULL, K_STAGE, i, i == stage ? SUN : CARD, i == stage ? DARK : WHITE);
        } else {
            static const int KD[5] = {K_UNDO, K_REDO, K_NEW, K_OPEN, K_SAVE};
            char t[140];
            snprintf(t, sizeof t, "%s.png", cur); nome_corto(t);
            header("Gioco libero", *cur ? t : "Giardino nuovo");
            for (int i = 0; i < 5; i++) { int on = i == B_UNDO ? nundo > 0 : i == B_REDO ? nredo > 0 : 1; SDL_Rect q = barra_tasto(i, is_hover(), on); if (on) add(KD[i], 0, q); }
        }
        draw_garden(AREA);
        if (gardens > 1) garden_dots(1);
        draw_controls();
        if (mode == LEARN) draw_bubble();
        draw_message();
        if (dragging) { SDL_SetClipRect(scr, NULL); draw_block(hand.t[0], SDL_clamp(mx - 40, 0, W - 215), SDL_clamp(my - 15, 0, H - 32), 200, 0, 0, -1); }
        if (card) draw_card();
    }
    last_robot = robot_box();
    if (work()) draw_toast(222, 362); else draw_toast(400, 410);
    SDL_UpdateWindowSurface(win);
    t0 = SDL_GetTicks() - t0; d_n++; d_sum += t0; d_max = SDL_max(d_max, t0);
}
static void draw_robot(void)                            /* only the piece of the garden around the robot */
{
    if (!(scr = SDL_GetWindowSurface(win))) return;
    Uint32 t0 = SDL_GetTicks();
    SDL_Rect q = robot_box(), u;
    if (last_robot.w) SDL_UnionRect(&q, &last_robot, &u); else u = q;
    last_robot = q;
    if (u.w > 200 || u.h > 200) u = AREA;
    int dots = gardens > 1 && u.y < AREA.y + 34;
    if (dots) SDL_UnionRect(&u, &(SDL_Rect){AREA.x, AREA.y, 190, 34}, &u);
    draw_garden(u);
    if (dots) garden_dots(0);
    if (*msg && u.y + u.h > 370) { draw_message(); u.x = 0; u.w = 444; }
    SDL_UpdateWindowSurfaceRects(win, &u, 1);
    t0 = SDL_GetTicks() - t0; a_n++; a_sum += t0; a_max = SDL_max(a_max, t0);
}
static void draw_list_only(void)
{
    if (!(scr = SDL_GetWindowSurface(win))) return;
    SDL_Rect q = {LX - 2, LY - 4, LW + 4, LH + 8};
    SDL_BlitSurface(bg, &q, scr, &(SDL_Rect){q.x, q.y, 0, 0});
    draw_panel();
    SDL_UpdateWindowSurfaceRects(win, &q, 1);
}

/* ---------------------------------------------------------------- running */
static void show_garden(int n)
{
    garden_no = n;
    if (mode == PLAY || mode == LEARN) read_garden(lv->gardens, n, &start_g);
    rewind_run();
    make_ground();
}
static void halt(void) { if (r.state != IDLE) { if (mode != FREE && gardens > 1 && garden_no && r.state != ENDED) show_garden(0); else { rewind_run(); make_ground(); } ev_len = 0; } message("", 0); }
static void finish(int e)
{
    char s[160];
    int n = buds();
    r.state = ENDED; r.err = e != E_END;
    suono(e == E_BUMP ? SU_BUMP : mode == FREE && e == E_END ? SU_STAR : SU_BAD);
    if (e == E_BUMP) message("Ahi! Lì davanti non si passa.", 1);
    else if (e == E_DRY) message("Qui non c’è niente da annaffiare.", 1);
    else if (e == E_LOOP) message(r.acts > 600 ? "Non finisce più! Prova a cambiare qualcosa." : "Il robot gira a vuoto: manca un comando.", 1);
    else if (mode == FREE) { r.state = ENDED; message("Programma finito!", 0); }
    else if (n) { snprintf(s, sizeof s, n == 1 ? "Programma finito, ma manca 1 germoglio." : "Programma finito, ma mancano %d germogli.", n); message(s, 1); }
    else message("Programma finito, ma il robot non è sulla base.", 1);
    if (trace) printf("END %d %s\n", e, msg), fflush(stdout);
}
static void caption(void)                               /* what the robot is doing, in words: in a lesson, and with "Passo" */
{
    char s[160];
    const Tok *t = &prog.s[r.at_sec].t[r.at];
    int yes = r.pc == r.at + 1;
    *s = 0;
    switch (t->k) {
    case GO: snprintf(s, sizeof s, "Avanti: un passo dove guarda."); break;
    case LEFT: case RIGHT: snprintf(s, sizeof s, "%s: gira sul posto.", BNAME[t->k]); break;
    case WATER: snprintf(s, sizeof s, "Annaffia: il germoglio fiorisce."); break;
    case PLANT: snprintf(s, sizeof s, "Pianta un fiore."); break;
    case REP: snprintf(s, sizeof s, "Ripeti: %d volte quello che c’è dentro.", t->v); break;
    case EVER: snprintf(s, sizeof s, "Sempre: alla fine ricomincia da capo."); break;
    case OWN: snprintf(s, sizeof s, "Blocco mio: legge la scheda Blocco."); break;
    case IF: snprintf(s, sizeof s, "%s%s? %s", t->v == 0 ? "C’è" : t->v < 3 ? "Davanti" : "Sono", strchr(COND[t->v], ' '), yes ? "Sì: lo fa." : "No: passa oltre."); break;
    case IFELSE: snprintf(s, sizeof s, "%s%s? %s", t->v == 0 ? "C’è" : t->v < 3 ? "Davanti" : "Sono", strchr(COND[t->v], ' '), yes ? "Sì: fa la parte sopra." : "No: fa altrimenti."); break;
    case WHILE: snprintf(s, sizeof s, "%s%s? %s", t->v == 0 ? "C’è" : t->v < 3 ? "Davanti" : "Sono", strchr(COND[t->v], ' '), yes ? "Sì: ancora!" : "No: basta, va avanti."); break;
    }
    message(s, 0);
}
static int captioned;
static void one_block(void)
{
    int was = r.at_sec;
    ev_kind = step();
    if (mode != HOME && ev_kind == E_ACT && (act_kind == GO || act_kind == WATER || act_kind == PLANT)) suono(act_kind == GO ? SU_STEP : SU_WATER);
    ev_start = SDL_GetTicks();
    if (mode != HOME && (r.at_sec != was || tab != r.at_sec) && ev_kind != E_END) tab = r.at_sec;
    ev_len = ev_kind == E_CTRL ? (slow ? 260 : 30) : ev_kind == E_END ? 1 : slow ? 560 : 130;
    if (mode == HOME) ev_len = ev_kind == E_CTRL ? 1 : 330;
    if (mode == LEARN && stage < 2) ev_len = ev_kind == E_CTRL ? (stage ? 700 : 1300) : stage ? 650 : 1000;
    if (mode == LEARN && stage < 2 && r.acts > 6) ev_len /= 2;       /* the first round slowly, then it is known */
    if (mode != HOME) see(r.at);
    if (mode == LEARN ? stage < 2 || r.state == PAUSED : mode != HOME && r.state == PAUSED) { if (ev_kind == E_ACT || ev_kind == E_CTRL) caption(), captioned = 1; }
}
static void run_start(int paused)
{
    if (mode == LEARN && stage == 1 && guide().kind != G_RUN && guide().kind != G_NONE) { suono(SU_BUMP); say("Prima segui il bordo giallo."); return; }
    if (!prog.s[0].n) { toast_end = 0; message("Prima metti almeno un blocco nel programma.", 1); return; }
    if (r.state == ENDED && mode != FREE && gardens > 1 && !paused) show_garden(garden_no);
    rewind_run(); make_ground();
    message("", 0); sel = -1; tab = 0; toast_end = 0;
    if (good_mask == (1u << gardens) - 1) good_mask = 0;
    r.state = paused ? PAUSED : RUNNING;
    one_block();
}
static void won(void)
{
    char s[160];
    if (memcmp(&good_prog, &prog, sizeof prog)) { good_prog = prog; good_mask = 0; }
    good_mask |= 1u << garden_no;               /* whatever garden the run began with, this program must solve them all */
    if (good_mask != (1u << gardens) - 1) {
        snprintf(s, sizeof s, "Giardino %d riuscito! Ora un altro...", garden_no + 1);
        suono(SU_STAR); message(s, 0); next_garden = SDL_GetTicks() + 1100;
        return;
    }
    fatto_bene("robot", mode != LIST && level >= 10); suono(SU_WIN);
    r.state = WON; r.at = -1;
    if (mode == LEARN) {
        message(stage == 0 ? "Ecco fatto! Adesso prova tu." : stage == 1 ? "Il robot ha seguito il tuo programma." : "Bravissimo!", 0);
        if (stage == 2) keep.learned[lesson] = 1;
        if (trace) printf("LEARNT %d %d\n", lesson + 1, stage + 1), fflush(stdout);
        suono(stage ? SU_WIN : SU_STAR); store_keep();
        return;
    }
    win_blocks = blocks_in(&prog); win_stars = stars_for(level, win_blocks, helped);
    keep.stars[level] = SDL_max(keep.stars[level], win_stars);
    if (trace) printf("WON %d %d\n", level + 1, win_stars), fflush(stdout);
    if (helped) message("Riuscito! Ora prova a rifarlo da solo.", 0);
    else if (win_stars == 3) message("Bravissimo! Programma perfetto!", 0);
    else { Prog p; read_prog(lv->sol, &p); snprintf(s, sizeof s, "Riuscito! Sai farlo con %d blocchi?", blocks_in(&p)); message(s, 0); }
    store_keep();
}
static int tick(void)                                   /* 1 = draw all, 2 = the robot, 3 = the robot and the list */
{
    Uint32 now = SDL_GetTicks();
    if (next_garden) {
        if (now < next_garden) return 2;
        int st = r.state;
        next_garden = 0; { int n = garden_no; do n = (n + 1) % gardens; while (good_mask >> n & 1); show_garden(n); } message("", 0);
        if (st == PAUSED) { r.state = PAUSED; ev_len = 0; } else { r.state = RUNNING; one_block(); }
        return 1;
    }
    if (r.state == WON) return 2;
    if (r.state != RUNNING && !(r.state == PAUSED && ev_len)) return 0;
    if (now - ev_start < ev_len) return ev_kind == E_CTRL ? 0 : 2;
    ev_len = 0;
    if (mode == HOME) { if (ev_kind != E_ACT && ev_kind != E_CTRL) rewind_run(), r.state = RUNNING; one_block(); return 2; }
    if (ev_kind != E_ACT && ev_kind != E_CTRL) { finish(ev_kind); return 1; }
    if ((mode == PLAY || mode == LEARN) && solved()) { won(); return 1; }
    if (r.state == PAUSED) return 3;
    int was = tab;
    captioned = 0;
    one_block();
    return tab != was || captioned ? 1 : 3;
}

/* ---------------------------------------------------------------- changing the program */
static void remember(void)
{
    if (nundo == (int)SDL_arraysize(undo)) memmove(undo, undo + 1, sizeof undo - sizeof *undo), nundo--;
    step_now(&undo[nundo++]); nredo = 0;
}
static void cut(int i, int n) { Sec *s = &prog.s[tab]; memmove(s->t + i, s->t + i + n, (size_t)(s->n - i - n) * sizeof(Tok)); s->n -= n; }
static int fits(const Sec *c, int at)
{
    const Sec *s = &prog.s[tab];
    if (s->n + c->n > MAXT) { say("Il programma è pieno."); return 0; }
    if (depth_at(s, at) + deepest(c) > 4) { say("Troppi blocchi uno dentro l’altro."); return 0; }
    if (tab) for (int i = 0; i < c->n; i++) if (c->t[i].k == OWN) { say("Blocco mio non può contenere se stesso."); return 0; }
    return 1;
}
static void paste(const Sec *c, int at)
{
    Sec *s = &prog.s[tab];
    memmove(s->t + at + c->n, s->t + at, (size_t)(s->n - at) * sizeof(Tok));
    memcpy(s->t + at, c->t, (size_t)c->n * sizeof(Tok));
    s->n += c->n;
    sel = at; cur_at = at + (c->n > 1 && opens(c->t[0].k) ? 1 : c->n);
    see(cur_at);
}
static void new_block(int k, Sec *c)
{
    int m = conds(), v = 0;
    while (v < 4 && !(m & B(v))) v++;
    c->n = 0;
    c->t[c->n++] = (Tok){(Uint8)k, (Uint8)(k == REP ? 4 : has_cond(k) ? v : 0)};
    if (k == IFELSE) c->t[c->n++] = (Tok){ELSE, 0};
    if (opens(k)) c->t[c->n++] = (Tok){END, 0};
}
static void add_block(int k)
{
    Sec c;
    if (!(allowed() & B(k)) || watching()) return;
    halt();
    Guide q = guide();
    if (q.kind != G_NONE && (q.kind != G_ADD || q.i != k)) { suono(SU_BUMP); say(q.kind == G_ADD ? "Cerca il blocco con il bordo giallo." : "Prima segui il bordo giallo."); return; }
    new_block(k, &c);
    if (!fits(&c, cur_at)) return;
    remember(); paste(&c, cur_at);
}
static int span(int i) { return opens(prog.s[tab].t[i].k) ? match(&prog.s[tab], i, 0) - i + 1 : 1; }
static void remove_at(int i)
{
    if (i < 0 || i >= prog.s[tab].n) return;
    halt(); remember(); cut(i, span(i));
    cur_at = i; sel = -1;
    if (!blocks_in(&prog)) helped = 0;
    see(cur_at);
}
static void put_back(void) { if (dragging) { dragging = 0; if (down_tok >= 0 && nundo) take_back(); } down = 0; down_tok = -1; drop_at = -1; }     /* a drag that was interrupted */
static void fresh_edit(void) { tab = 0; sel = -1; nundo = nredo = 0; scroll = 0; cur_at = prog.s[0].n; editing = 0; card = 0; message("", 0); ev_len = 0; }
static int row_at(int y)
{
    const Sec *s = &prog.s[tab];
    layout();
    if (y < LY || y >= LY + LH) return -1;
    y += scroll - LY;
    for (int i = 0; i < s->n; i++) if (y >= ypos[i] && y < ypos[i + 1]) return i;
    return -1;
}
static int gap_at(int y)
{
    int b = 0;
    layout();
    y += scroll - LY;
    for (int i = 0; i <= prog.s[tab].n; i++) if (abs(ypos[i] - y) < abs(ypos[b] - y)) b = i;
    return b;
}
static void click_row(int i, int x)                     /* a click without dragging: choose the block, or change its value */
{
    Sec *s = &prog.s[tab];
    Tok *t = &s->t[i];
    int left = LX + 8 + depth_at(s, i) * 12, u = x - left, w = row_w(depth_at(s, i));
    halt();
    if (t->k == END || t->k == ELSE) { cur_at = i + 1; sel = -1; return; }
    if (sel == i && u > w - 24) { remove_at(i); return; }
    if (t->k == REP && u >= 88 && u <= 168) { remember(); t->v = (Uint8)(u < 128 ? (t->v > 2 ? t->v - 1 : 20) : (t->v < 20 ? t->v + 1 : 2)); }
    if (has_cond(t->k) && u >= (t->k == WHILE ? 60 : 30)) { remember(); do t->v = (t->v + 1) % 5; while (!(conds() & B(t->v))); }
    if (t->k == PLANT && u >= 94 && u <= 136) { remember(); t->v = (t->v + 1) % 5; }
    sel = i; cur_at = i + 1;
}

/* ---------------------------------------------------------------- moving between screens */
static void go_home(void)
{
    mode = HOME; editing = 0; gardens = 1; card = 0; msg[0] = 0;
    memset(&start_g, 0, sizeof start_g);
    start_g.w = start_g.h = 6; start_g.d = 1;
    memset(start_g.ground, 1, 64);
    start_g.thing[2 * 8 + 2] = start_g.thing[3 * 8 + 3] = 1;
    read_prog(DEMO, &prog);
    rewind_run(); make_ground();
    r.state = RUNNING; tab = 0; one_block();
}
static void open_level(int n)
{
    good_mask = 0; toast_end = 0;
    level = n; lv = &LEV[n]; mode = PLAY; ret_level = -1; gardens = count_gardens(lv->gardens);
    prog = keep.p[n]; helped = keep.helped[n];
    fresh_edit();
    show_garden(0);
    if (LEV[n].intro && !keep.stars[n] && !blocks_in(&prog)) card = 1;
    if (trace) printf("LEVEL %d\n", n + 1), fflush(stdout);
}
static void open_stage(int l, int st)
{
    if (!LES[l].st[st].goal) st++;
    lesson = l; stage = st; lv = &LES[l].st[st]; mode = LEARN; helped = 0; gardens = count_gardens(lv->gardens);
    if (!st || lv->intro) read_prog(st ? lv->intro : lv->sol, &prog); else memset(&prog, 0, sizeof prog);
    fresh_edit();
    show_garden(0);
    if (trace) printf("LESSON %d %d\n", l + 1, st + 1), fflush(stdout);
    if (!st) { r.state = RUNNING; r.at_sec = 0; ev_kind = E_ACT; act_kind = NTOK; old_x = g.x; old_y = g.y; ev_start = SDL_GetTicks(); ev_len = 1500; }    /* a moment to read, then it starts */
}
static void open_free(void) { mode = FREE; gardens = 1; garden_no = 0; prog = keep.fp; start_g = keep.fg; fresh_edit(); rewind_run(); make_ground();
    static int before;
    if (!before++) { memcpy(cur, keep.name, sizeof cur); settle(); if (keep.unsaved) { settled_ok = 0; say("Ecco il lavoro che avevi lasciato"); } }
}
static int save_garden(void)
{
    int ok = 0;
    char name[140];
    static Work1 w;
    SDL_Surface *big = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ARGB8888), *out = SDL_CreateRGBSurfaceWithFormat(0, AREA.w, AREA.h, 32, SDL_PIXELFORMAT_ARGB8888), *old = scr;
    if (!big || !out) { SDL_FreeSurface(big); SDL_FreeSurface(out); say(FULL); return 0; }
    scr = big; draw_garden(AREA); scr = old;
    SDL_SetSurfaceBlendMode(big, SDL_BLENDMODE_NONE);
    SDL_BlitSurface(big, &AREA, out, NULL);
    if (*cur) snprintf(name, sizeof name, "%s.png", cur); else free_name(name, sizeof name, "Robot", "png");
    w.g = start_g; w.p = prog;
    if (save_work(out, name, &w, sizeof w, MARK)) { snprintf(cur, sizeof cur, "%.*s", (int)strlen(name) - 4, name); say("Salvato in I miei lavori"); settle(); ok = 1; } else say(FULL);
    SDL_FreeSurface(big); SDL_FreeSurface(out);
    return ok;
}
static void empty_garden(void) { memset(&prog, 0, sizeof prog); memset(&start_g, 0, sizeof start_g); clean_garden(&start_g); *cur = 0; settle(); fresh_edit(); rewind_run(); make_ground(); }
static int may_go(void)                                 /* before the garden on the table is put away: 0 = stay */
{
    halt();
    if (!unsaved()) return 1;
    int a = chiedi_salva("Se salvi, ritrovi il giardino e il programma in I miei lavori.");
    if (a == SALVA) return save_garden();
    if (a == BUTTA) empty_garden();
    return a != RESTA;
}
static void paint(int c, int first)
{
    static int wipe;
    if (c < 0 || c >= 64) return;
    if (first) remember();
    int here = c == start_g.y * 8 + start_g.x;
    Uint8 *gr = &start_g.ground[c], *th = &start_g.thing[c];
    if (tool == 6) { if (first && here) start_g.d = (start_g.d + 1) & 3; else { start_g.x = c % 8; start_g.y = c / 8; if (!*gr) *gr = 1; if (*th == 1) *th = 0; } }
    else if (tool == 0 || tool == 1) {
        if (first) wipe = *th == tool + 1;
        if (tool == 0 && here) { if (first) say("Qui c’è il robot."); return; }
        if (!*gr) *gr = 1;
        *th = wipe ? 0 : tool + 1;
    } else if (tool == 5) { if (here) { if (first) say("Qui c’è il robot."); return; } *gr = 0; *th = 0; }
    else { *gr = tool == 2 ? 2 : tool == 3 ? 3 : 1; if (tool == 4) *th = 0; }
    rewind_run(); make_ground();
}
static int leave(void)                                  /* 0 = close the program */
{
    if (card) { card = 0; return 1; }
    if (mode == FREE && !may_go()) return 1;
    toast_end = 0;
    if (mode == PLAY || mode == FREE) store_keep();
    if (mode == LEARN) { if (ret_level >= 0) open_level(ret_level); else mode = SCHOOL; return 1; }
    if (mode == HOME) return 0;
    if (mode == PLAY) mode = LIST;
    else if (mode == OPEN) open_free();
    else go_home();
    return 1;
}
static int press(int kind, int a)
{
    static int idea;
    switch (kind) {
    case K_BACK: return leave();
    case K_CARD: toast_end = 0; if (a == 2) mode = SCHOOL; else if (a) open_free(); else mode = LIST; break;
    case K_LESSON: ret_level = -1; open_stage(a, 0); break;
    case K_STAGE: open_stage(lesson, a); break;
    case K_SHOWME: { int back_to = level; card = 0; store_keep(); open_stage(LESSON_OF[level] - 1, 0); ret_level = back_to; break; }
    case K_LEVEL: open_level(a); break;
    case K_RUN: if (r.state == RUNNING || r.state == PAUSED) halt(); else run_start(0); break;
    case K_STEP:
        if (next_garden) break;
        if (r.state == RUNNING) { r.state = PAUSED; break; }
        if (r.state == PAUSED) { if (!ev_len) one_block(); } else run_start(1);
        break;
    case K_SPEED: slow = !slow; break;
    case K_PAL: add_block(a); break;
    case K_TAB: halt(); tab = a; sel = -1; cur_at = prog.s[a].n; scroll = 0; see(cur_at); break;
    case K_UNDO: halt(); step_back(); sel = -1; cur_at = prog.s[tab].n; see(cur_at); break;
    case K_REDO: halt(); step_on(); sel = -1; cur_at = prog.s[tab].n; see(cur_at); break;
    case K_CLEAR: halt(); if (blocks_in(&prog)) { remember(); memset(&prog, 0, sizeof prog); sel = -1; cur_at = scroll = helped = 0; say("Svuotato. Con Annulla torna tutto."); } break;
    case K_HELP: halt(); card = 2; break;
    case K_OK: card = 0; break;
    case K_SOL: card = 0; halt(); remember(); read_prog(lv->sol, &prog); helped = 1; tab = 0; sel = -1; scroll = 0; cur_at = prog.s[0].n; break;
    case K_NEXT:
        if (mode == LEARN) {
            if (stage < 2) open_stage(lesson, stage + 1);
            else if (ret_level >= 0) open_level(ret_level);
            else if (lesson + 1 < NLES) open_stage(lesson + 1, 0);
            else { mode = SCHOOL; say("Sai già programmare! Prova le sfide."); }
            break;
        }
        store_keep(); if (level + 1 < NLEV) open_level(level + 1); else mode = LIST; break;
    case K_AGAIN: show_garden(0); message("", 0); break;
    case K_GARDEN: if (r.state == RUNNING || r.state == PAUSED) halt(); message("", 0); show_garden(a); break;
    case K_IDEA:
        halt();
        int calm = !unsaved();
        remember(); editing = 0;
        read_prog(IDEA[idea].sol, &prog); say(IDEA[idea].name); idea = (idea + 1) % (int)SDL_arraysize(IDEA);
        if (calm) settle();                             /* only looking at an idea is not work to save */
        tab = 0; sel = -1; scroll = 0; cur_at = prog.s[0].n; make_ground(); break;
    case K_NEW: if (may_go()) { empty_garden(); store_keep(); } break;
    case K_OPEN: if (!may_go()) break; toast_end = 0; store_keep(); load_works(is_garden); fpage = 0; thumb_page(); mode = OPEN; break;
    case K_SAVE: if (r.state == RUNNING || r.state == PAUSED) halt(); save_garden(); break;
    case K_EDIT: halt(); editing = !editing; make_ground(); break;
    case K_TOOL: tool = a; if (a == 6) say("Clicca dove parte il robot. Cliccalo per girarlo."); break;
    case K_MORE: fpage += a; thumb_page(); break;
    case K_FILE: {
        static Work1 w;
        if (!work_data(works[a].name, &w, sizeof w, MARK)) { say("Questo giardino non si apre."); break; }
        clean_garden(&w.g); clean_sec(&w.p.s[0], 0); clean_sec(&w.p.s[1], 1);
        keep.fg = w.g; keep.fp = w.p;
        snprintf(cur, sizeof cur, "%.*s", (int)strlen(works[a].name) - 4, works[a].name);
        settled_ok = 1; keep.unsaved = 0; open_free(); settle(); break; }
    }
    return 1;
}
/* copy and paste: blocks of the program, or (none chosen) the picture of the garden */
#define COPIED "EEEROBc1"
static int block_here(int row) { return row >= 0 && row < prog.s[tab].n ? prog.s[tab].t[row].k == END || prog.s[tab].t[row].k == ELSE ? head_of(&prog.s[tab], row) : row : -1; }
static SDL_Surface *garden_picture(int block)           /* the garden, or the blocks from "block" on as they look */
{
    SDL_Surface *big = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ARGB8888), *out, *old = scr;
    SDL_Rect a = AREA;
    if (!big) return NULL;
    scr = big;
    if (block < 0) draw_garden(AREA);
    else {
        int d = 0, y = 4, n = 0;
        for (int i = block; i < block + span(block); i++) {
            Tok t = prog.s[tab].t[i];
            if (t.k == END) { d--; continue; }
            if (y < H - 40) { draw_block(t, 4 + (d - (t.k == ELSE)) * 12, y, t.k == ELSE ? 96 : 200, 0, 0, -1); y += t.k == ELSE ? 26 : 33; n = SDL_max(n, d); }
            if (opens(t.k)) d++;
        }
        a = (SDL_Rect){0, 0, 208 + n * 12, y + 1};
    }
    scr = old;
    if ((out = SDL_CreateRGBSurfaceWithFormat(0, a.w, a.h, 32, SDL_PIXELFORMAT_ARGB8888))) { SDL_SetSurfaceBlendMode(big, SDL_BLENDMODE_NONE); SDL_BlitSurface(big, &a, out, NULL); if (block >= 0) colori_pieni(out); }
    SDL_FreeSurface(big);
    return out;
}
static void copy(int i, int away)
{
    static Sec c;
    i = block_here(i);
    halt();
    if (i < 0 && away) return;
    SDL_Surface *s = garden_picture(i);
    int ok;
    if (i >= 0) { memset(&c, 0, sizeof c); c.n = span(i); memcpy(c.t, prog.s[tab].t + i, (size_t)c.n * sizeof(Tok)); ok = appunti_metti(s, &c, sizeof c, COPIED); }
    else ok = appunti_metti(s, NULL, 0, NULL);
    SDL_FreeSurface(s);
    if (!ok) { say(FULL); return; }
    if (away) remove_at(i);
    say(i < 0 ? "Copiata l’immagine del giardino" : away ? "Tagliato. Ctrl + V lo rimette" : "Copiato. Ctrl + V lo incolla");
}
static void put_in(const Sec *c, int at)
{
    for (int i = 0; i < c->n; i++) if (!(allowed() & B(c->t[i].k)) && c->t[i].k < NBLOCK) { say("In questa sfida quel blocco non si usa."); return; }
    if (guide().kind != G_NONE) { say("Prima segui il bordo giallo."); return; }
    halt();
    if (!fits(c, at)) return;
    remember(); paste(c, at);
}
static void paste_in(int at)
{
    static Sec c;
    if (!appunti_miei(&c, sizeof c, COPIED) || c.n < 1 || c.n > MAXT) { say(appunti_c_e(NULL) ? "Qui si incollano solo i blocchi." : "Prima copia un blocco con Ctrl + C"); return; }
    clean_sec(&c, tab);
    if (c.n) put_in(&c, at);
}
static void another(int i)
{
    static Sec c;
    if ((i = block_here(i)) < 0) return;
    c.n = span(i); memcpy(c.t, prog.s[tab].t + i, (size_t)c.n * sizeof(Tok));
    put_in(&c, i + c.n);
}
static void menu(int x, int y, int row)
{
    int i = block_here(row), one = i >= 0, at = one ? i + span(i) : prog.s[tab].n;
    halt();
    hover = -1; sel = i; draw();
    const Voce v[] = {{IC_COPIA, "Copia", "Ctrl C", one}, {IC_TAGLIA, "Taglia", "Ctrl X", one}, {IC_INCOLLA, "Incolla", "Ctrl V", appunti_c_e(COPIED)}, {IC_UGUALE, "Fanne uno uguale", "Ctrl D", one}, {IC_TOGLI, "Togli", "Canc", one}};
    switch (menu_destro(x, y, v, 5)) {
    case 0: copy(i, 0); break;
    case 1: copy(i, 1); break;
    case 2: paste_in(at); break;
    case 3: another(i); break;
    case 4: remove_at(i); break;
    }
}
static int row_at(int y);
static int key(SDL_KeyboardEvent *k)
{
    int s = k->keysym.sym;
    if (kit_key(k)) return 1;
    if (s == SDLK_ESCAPE) { if (k->repeat) return 1; if (dragging) { put_back(); return 1; } return leave(); }
    if (card) { if (s == SDLK_RETURN || s == SDLK_SPACE || s == SDLK_KP_ENTER) card = 0; return 1; }
    if (!work()) return 1;
    if (dragging) return 1;
    if (k->keysym.mod & KMOD_CTRL) {
        int i = sel >= 0 ? sel : mx >= LX ? row_at(my) : -1;
        if (watching() || k->repeat) return 1;
        if (s == SDLK_z) return press(k->keysym.mod & KMOD_SHIFT ? K_REDO : K_UNDO, 0);
        if (s == SDLK_y) return press(K_REDO, 0);
        if (mode == FREE && (s == SDLK_s || s == SDLK_o || s == SDLK_n)) return press(s == SDLK_s ? K_SAVE : s == SDLK_o ? K_OPEN : K_NEW, 0);
        if (r.state == WON) return 1;
        if (s == SDLK_c) copy(editing ? -1 : i, 0);
        else if (editing) return 1;
        else if (s == SDLK_x) copy(i, 1);
        else if (s == SDLK_v) paste_in(cur_at);
        else if (s == SDLK_d) another(i);
        return 1;
    }
    if (r.state == WON && !(watching() && s == SDLK_SPACE)) { if (!k->repeat && (s == SDLK_RETURN || s == SDLK_SPACE || s == SDLK_KP_ENTER)) press(K_NEXT, 0); return 1; }
    if (editing) return 1;
    if (watching() && s != SDLK_SPACE && s != SDLK_RETURN && s != SDLK_KP_ENTER) return 1;
    if (s == SDLK_SPACE && !k->repeat) return press(K_RUN, 0);
    if ((s == SDLK_RETURN || s == SDLK_KP_ENTER) && !k->repeat) return press(K_STEP, 0);
    if (s == SDLK_UP || s == SDLK_DOWN) { halt(); cur_at = SDL_clamp(cur_at + (s == SDLK_UP ? -1 : 1), 0, prog.s[tab].n); sel = -1; see(cur_at); }
    if (s == SDLK_DELETE || s == SDLK_BACKSPACE) {
        int i = sel >= 0 ? sel : cur_at - 1;
        if (i >= 0 && i < prog.s[tab].n) { int q = prog.s[tab].t[i].k; remove_at(q == END || q == ELSE ? head_of(&prog.s[tab], i) : i); }
    }
    if (s >= SDLK_1 && s <= SDLK_9 && !(k->keysym.mod & (KMOD_CTRL | KMOD_ALT))) { int n = s - SDLK_1; for (int b = 0; b < NBLOCK; b++) if ((allowed() & B(b)) && !n--) { if (b == OWN && tab) say("Blocco mio non può contenere se stesso."); else add_block(b); break; } }
    return 1;
}
static int at(int x, int y) { for (int i = nitems - 1; i >= 0; i--) if (SDL_PointInRect(&(SDL_Point){x, y}, &items[i].r)) return i; return -1; }

/* ---------------------------------------------------------------- the pointer */
static int drag_move(void)                              /* 1 = something changed */
{
    if (editing && down == 2) { static int last = -1; int c = cell_at(mx, my); if (c != last) { paint(c, 0); last = c; return 1; } return 0; }
    if (down == 1 && !dragging && abs(mx - down_x) + abs(my - down_y) > 6) {
        if (down_tok >= 0) {
            Sec *s = &prog.s[tab];
            int k = s->t[down_tok].k, n;
            if (k == END || k == ELSE) down_tok = head_of(s, down_tok);
            halt(); n = span(down_tok); remember();
            hand.n = n; memcpy(hand.t, s->t + down_tok, (size_t)n * sizeof(Tok));
            cut(down_tok, n);
        }
        dragging = 1; sel = -1;
    }
    if (!dragging) return 0;
    if (mx >= LX - 6) {
        layout();
        if (my < LY + 16) scroll -= 8;
        if (my > LY + LH - 16) scroll += 8;
        drop_at = gap_at(my);
    } else drop_at = -1;
    return 1;
}
static void drag_end(void)
{
    if (dragging && down_tok < 0 && guide().kind != G_NONE) { dragging = 0; if (drop_at >= 0) add_block(hand.t[0].k); }    /* in "together" a new block goes to its place */
    else if (dragging) {
        int old = down_tok >= 0;
        dragging = 0;
        if (drop_at >= 0 && !fits(&hand, drop_at)) { if (old && nundo) take_back(); cur_at = prog.s[tab].n; }
        else if (drop_at >= 0) { if (!old) remember(); paste(&hand, drop_at); }
        else { cur_at = SDL_min(cur_at, prog.s[tab].n); if (!blocks_in(&prog)) helped = 0; }
        cur_at = SDL_min(cur_at, prog.s[tab].n);
    } else if (down == 1 && down_tok >= 0) click_row(down_tok, down_x);
    else if (down == 1) add_block(hand.t[0].k);
    down = 0; down_tok = -1; drop_at = -1;
}
static SDL_Surface *turned(SDL_Surface *s)              /* seen in a mirror */
{
    SDL_Surface *a = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ARGB8888, 0), *b = a ? SDL_CreateRGBSurfaceWithFormat(0, a->w, a->h, 32, SDL_PIXELFORMAT_ARGB8888) : NULL;
    if (!b) return s;
    for (int y = 0; y < a->h; y++) for (int x = 0; x < a->w; x++) ((Uint32 *)((Uint8 *)b->pixels + y * b->pitch))[x] = ((Uint32 *)((Uint8 *)a->pixels + y * a->pitch))[a->w - 1 - x];
    SDL_FreeSurface(a);
    return b;
}
static SDL_Surface *art(const char *f, int a) { char s[40], t[60]; snprintf(s, sizeof s, f, a); snprintf(t, sizeof t, "robot_%s", s); return pic(t); }

#ifdef TEST
#include "test.h"
#endif
/* ---------------------------------------------------------------- the "?" */
static void help_tips(void)
{
    if (mode == HOME) {
        aiuto_example("robot_esempio0 robot_esempio1", "Tu metti in fila i comandi, il robot li esegue e fa fiorire il giardino. Questo è programmare!");
        aiuto_item(K_CARD, 2, "Impara: comincia da qui. Ogni blocco spiegato piano: guardi, lo facciamo insieme, poi provi da solo.");
        aiuto_item(K_CARD, 0, "Le sfide: 30 giardini, dal più facile al più difficile.");
        aiuto_item(K_CARD, 1, "Gioco libero: costruisci un giardino tuo e provi i tuoi programmi.");
        aiuto_key("Clic", "sceglie");
        aiuto_key("Esc", "esce dal gioco");
    } else if (mode == SCHOOL) {
        aiuto_say("Dieci lezioni brevi, una per ogni idea. Puoi rifarle quando vuoi.");
        aiuto_item(K_LESSON, -1, "Clicca una lezione. La stella si accende quando fai da solo l’ultima prova.");
        aiuto_key("Clic", "apre una lezione");
    } else if (mode == LEARN) {
        aiuto_item(K_STAGE, -1, "Guarda|il robot ti mostra come si fa\nInsieme|ti dico io che cosa cliccare\nDa solo|tocca a te");
        aiuto_area(8, 62, 428, 88, "Qui il robot ti spiega che cosa fare.");
        aiuto_area(LX, LY, LW, LH, "Il programma. Il blocco con il bordo bianco è quello che il robot sta facendo.");
        aiuto_item(K_PAL, -1, "I blocchi che puoi usare. Nella parte Insieme, quello giusto ha il bordo giallo.");
        aiuto_item(K_RUN, -1, "Fa partire o ferma il robot.");
        aiuto_item(K_STEP, -1, "Passo fa un comando solo, e ti dice che cosa succede.");
        if (stage) { aiuto_key("Clic", "aggiunge un blocco"); aiuto_key("Trascina", "sposta un blocco, o lo toglie se lo porti fuori"); aiuto_key("Tasto destro", "apre il menu del blocco"); aiuto_key("Ctrl + Z", "annulla"); aiuto_key("Ctrl + Y", "rifà"); }
        aiuto_key("Spazio", "fa partire o ferma il robot"); aiuto_key("Invio", "un comando alla volta");
    } else if (mode == LIST) {
        aiuto_say("Trenta sfide in cinque gruppi. Ogni gruppo usa un’idea nuova: se non la conosci, prima guardala in Impara.");
        aiuto_item(K_LEVEL, -1, "Le stelle dicono quanto è corto il tuo programma: meno blocchi usi, più stelle vinci.");
        aiuto_key("Clic", "apre una sfida");
    } else if (mode == OPEN) { aiuto_say("Questi sono i giardini che hai salvato. Clicca per aprirne uno."); aiuto_key("Clic", "apre il giardino"); }
    else if (editing) {
        aiuto_item(K_TOOL, -1, "Scegli che cosa mettere, poi clicca le caselle del prato. Con l’ultimo strumento sposti il robot; cliccalo per girarlo.");
        aiuto_item(K_EDIT, -1, "Quando hai finito torni al programma.");
        aiuto_key("Clic", "mette, o toglie se c’è già"); aiuto_key("Trascina", "riempie più caselle"); aiuto_key("Ctrl + C", "copia l’immagine del giardino"); aiuto_key("Ctrl + Z", "annulla"); aiuto_key("Ctrl + Y", "rifà"); aiuto_key("Ctrl + S", "salva");
    } else if (!card) {
        aiuto_first(mode == PLAY ? "sfida" : "libero");
        aiuto_say(mode == PLAY ? "La missione è scritta in alto: annaffia tutti i germogli, o porta il robot alla base." : "Prova i programmi che vuoi: qui non si sbaglia.");
        aiuto_item(K_PAL, -1, "I comandi. Clicca un blocco per aggiungerlo, o trascinalo al suo posto.");
        aiuto_area(LX, LY, LW, LH, "Il programma: si legge dall’alto in basso. Trascina i blocchi per spostarli, portali fuori per toglierli.");
        if (own_ok()) aiuto_item(K_TAB, -1, "Programma|quello che fa il robot\nBlocco|il comando inventato da te");
        aiuto_item(K_RUN, -1, "Fa partire o ferma il robot.");
        aiuto_item(K_STEP, -1, "Passo fa un comando solo e ti dice che cosa succede: così trovi l’errore.");
        aiuto_item(K_SPEED, -1, "Cambia la velocità del robot.");
        aiuto_item(K_HELP, -1, "Se sei bloccato, qui c’è un aiuto.");
        aiuto_item(K_EDIT, -1, "Cambia il giardino: sassi, germogli, colori e buche.");
        aiuto_item(K_IDEA, -1, "Idee ti dà un programma già pronto da provare e cambiare.");
        aiuto_item(K_SAVE, -1, "Ricordati di salvare! Ritrovi il giardino in I miei lavori.");
        aiuto_key("Clic", "aggiunge o sceglie un blocco"); aiuto_key("Trascina", "sposta un blocco, o lo toglie se lo porti fuori"); aiuto_key("Tasto destro", "apre il menu del blocco"); aiuto_key("Rotella", "scorre il programma");
        aiuto_key("Spazio", "fa partire o ferma il robot"); aiuto_key("Invio", "un comando alla volta"); aiuto_key("1 - 9", "aggiunge un blocco della colonna"); aiuto_key("Su, Giù", "sposta il segno giallo"); aiuto_key("Canc", "toglie il blocco scelto");
        aiuto_key("Ctrl + C", "copia il blocco"); aiuto_key("Ctrl + X", "taglia il blocco"); aiuto_key("Ctrl + V", "incolla"); aiuto_key("Ctrl + D", "fa un blocco uguale"); aiuto_key("Ctrl + Z", "annulla"); aiuto_key("Ctrl + Y", "rifà");
        if (mode == FREE) { aiuto_key("Ctrl + S", "salva"); aiuto_key("Ctrl + N", "giardino nuovo"); aiuto_key("Ctrl + O", "apre un giardino"); }
    }
}
/* the pointer cards */
static int my_cards(int x, int y)
{
    static const char *const SAY[NBLOCK] = {"Va avanti di una casella", "Gira a sinistra sul posto", "Gira a destra sul posto", "Bagna il germoglio che ha sotto", "Rifà i blocchi dentro tante volte", "Fa i blocchi dentro solo se è vero", "Se è vero fa una cosa, altrimenti l’altra", "Rifà i blocchi dentro finché è vero", "Rifà i blocchi dentro senza fermarsi", "Fa tutto quello che c’è in Blocco", "Pianta un fiore del colore scelto"};
    int i = at(x, y);
    if (i < 0) return 0;
    Item t = items[i];
    switch (t.kind) {
    case K_PAL: aiuto_card(t.r, NULL, PNAME[t.arg], SAY[t.arg], NULL); return 1;
    case K_BACK: return card_barra(t.r, mode == HOME ? "Esci" : "Indietro", NULL);
    case K_UNDO: return card_barra(t.r, "Annulla", NULL);
    case K_REDO: return card_barra(t.r, "Rifai", NULL);
    case K_NEW: return card_barra(t.r, "Nuovo", "Un giardino e un programma vuoti");
    case K_OPEN: return card_barra(t.r, "Apri", "Riprende un giardino salvato");
    case K_SAVE: return card_barra(t.r, "Salva", NULL);
    case K_CLEAR: aiuto_card(t.r, NULL, "Svuota", "Toglie tutti i blocchi", NULL); return 1;
    case K_RUN: aiuto_card(t.r, NULL, r.state == RUNNING ? "Ferma" : "Vai", r.state == RUNNING ? "Ferma il robot" : "Il robot esegue il programma", "Spazio"); return 1;
    case K_STEP: aiuto_card(t.r, NULL, "Passo", "Un comando solo, e dice che cosa fa", "Invio"); return 1;
    case K_SPEED: aiuto_card(t.r, NULL, slow ? "Piano" : "Veloce", "Cambia la velocità del robot", NULL); return 1;
    case K_IDEA: aiuto_card(t.r, NULL, "Idee", "Un programma pronto, da cambiare", NULL); return 1;
    case K_EDIT: aiuto_card(t.r, NULL, editing ? "Fatto" : "Giardino", editing ? "Torna al programma" : "Cambia sassi, germogli e colori", NULL); return 1;
    case K_HELP: aiuto_card(t.r, NULL, "Aiuto", "Un consiglio, se sei bloccato", NULL); return 1;
    }
    return 0;
}

int main(void)
{
#ifdef TEST
    return self_test();
#endif
    kit_start("Robot");
    aiuto_tell = help_tips; aiuto_cards = my_cards;
    trace = getenv("EEE_TRACE") != NULL; times = getenv("EEE_TIMES") != NULL;
    for (int i = 0; i < 4; i++) { tile_pic[i] = art("t%d", i); rob[i] = art("r%d", i); arrow[i] = art("freccia%d", i); }
    tile_pic[4] = pic("robot_casa"); tile_pic[5] = pic("robot_traccia"); bud_pic = pic("robot_germoglio"); drop = pic("robot_goccia");
    for (int i = 0; i < 3; i++) rock_pic[i] = art("ostacolo%d", i);
    for (int i = 0; i < 5; i++) { flower[i] = art("fiore%d", i); small_flower[i] = art("fiorino%d", i); }
    for (int i = 0; i < NBLOCK; i++) sign[i] = art("i%d", i == IFELSE ? 6 : i);
    for (int i = 0; i < 7; i++) tool_pic[i] = art("a%d", i);
    glad[0] = pic("robot_felice1"); glad[1] = pic("robot_felice2");
    play_pic = pic("robot_play"); stop_pic = pic("robot_stop"); step_pic = pic("robot_passo"); undo_pic = pic("robot_annulla"); hand_pic = pic("robot_dito"); bin_pic = pic("robot_cestino"); speed_pic[0] = pic("robot_lento"); speed_pic[1] = pic("robot_veloce");
    SDL_Surface *u = undo_pic, *b = bin_pic;
    undo_pic = smaller(u, 24, 24); redo_pic = turned(undo_pic); bin_pic = smaller(b, 24, 24); SDL_FreeSurface(u); SDL_FreeSurface(b);
    home[0] = pic("b_esci"); home[1] = pic("b_esci_f"); back[0] = pic("b_indietro"); back[1] = pic("b_indietro_f");
    for (int i = 0; i < 2; i++) { SDL_Surface *s = pic(i ? "sistema_stella1" : "sistema_stella0"); star[i] = smaller(s, 24, 24); bigstar[i] = smaller(s, 40, 40); SDL_FreeSurface(s); }
    SDL_Surface *s = pic("bg_plain");
    bg = SDL_ConvertSurface(s, scr->format, 0); SDL_FreeSurface(s);
    ground = SDL_ConvertSurface(scr, scr->format, 0);
    if (!bg || !ground) { fprintf(stderr, "no memory\n"); return 1; }
    SDL_SetSurfaceBlendMode(bg, SDL_BLENDMODE_NONE); SDL_SetSurfaceBlendMode(ground, SDL_BLENDMODE_NONE);
    load_keep(); slow = keep.slow;
    go_home();
    printf("robot ready after %u ms\n", SDL_GetTicks()); fflush(stdout);
    draw();
    Uint32 last = 0, kept_at = 0;
    for (;;) {
        SDL_Event ev;
        int again = 0, busy = !card && (r.state == RUNNING || r.state == WON || ev_len) && mode != LIST && mode != OPEN && mode != SCHOOL;
        if (SDL_WaitEventTimeout(&ev, busy ? 15 : 150)) do switch (ev.type) {
            case SDL_QUIT:
                put_back();
                if (mode == PLAY || mode == FREE) store_keep();
                if (times) printf("robot: %u pictures, %.1f ms each, slowest %u ms; %u small ones, %.1f ms each, slowest %u ms\n", d_n, d_n ? (double)d_sum / d_n : 0, d_max, a_n, a_n ? (double)a_sum / a_n : 0, a_max);
                return 0;
            case SDL_WINDOWEVENT: again = 1; break;
            case SDL_KEYDOWN: if (!key(&ev.key)) return 0; again = 1; break;
            case SDL_MOUSEWHEEL:
                if (work() && !card) { scroll -= ev.wheel.y * 40; again = 1; }
                else if (mode == OPEN && ev.wheel.y) { int d = ev.wheel.y > 0 ? -1 : 1; if (fpage + d >= 0 && (fpage + d) * 6 < nworks) press(K_MORE, d); again = 1; }
                break;
            case SDL_MOUSEMOTION: {
                mx = ev.motion.x; my = ev.motion.y;
                if (down) { again |= drag_move(); break; }
                int h = at(mx, my);
                if (h != hover) { hover = h; again = 1; }
                if (editing && mx < 444) { static int c0 = -1; int c = cell_at(mx, my); if (c != c0) { c0 = c; again = 1; } }
                break; }
            case SDL_MOUSEBUTTONUP: if (ev.button.button == SDL_BUTTON_LEFT && down) { mx = ev.button.x; my = ev.button.y; drag_move(); if (down == 2) drop_step(); drag_end(); again = 1; } break;
            case SDL_MOUSEBUTTONDOWN: {
                mx = ev.button.x; my = ev.button.y;
                if (down) break;
                int i = at(mx, my), can = work() && !card && !watching(), row = can && mx >= LX ? row_at(my) : -1;
                if (ev.button.button == SDL_BUTTON_RIGHT && can && !editing && r.state != WON && mx >= LX && my >= LY && my < LY + LH) { menu(mx, my, row); again = 1; break; }
                if (ev.button.button != SDL_BUTTON_LEFT) break;
                if (i >= 0) {
                    if (items[i].kind == K_PAL) {       /* a click adds the block, dragging puts it where you like */
                        if (items[i].arg == OWN && tab) { say("Blocco mio non può contenere se stesso."); again = 1; break; }
                        halt(); new_block(items[i].arg, &hand); down = 1; down_x = mx; down_y = my; down_tok = -1; again = 1;
                        break;
                    }
                    if (!press(items[i].kind, items[i].arg)) return 0;
                    draw(); hover = at(mx, my); again = 1;
                } else if (row >= 0) { down = 1; down_x = mx; down_y = my; down_tok = row; }
                else if (can && mx >= LX && my >= LY) { halt(); cur_at = prog.s[tab].n; sel = -1; again = 1; }
                else if (can && editing && mx < 444 && my > 62 && my < 404) { down = 2; paint(cell_at(mx, my), 1); again = 1; }
                break; }
        } while (SDL_PollEvent(&ev));
        Uint32 now = SDL_GetTicks();
        if (toast_end && now > toast_end) { toast_end = 0; again = 1; }
        if (busy && !dragging && now - last >= 33) {
            last = now;
            int t = tick();
            if (t == 1) again = 1;
            else if (!again && t >= 2) { draw_robot(); if (t == 3) draw_list_only(); }
        }
        if (again) draw();
        if ((mode == PLAY || mode == FREE) && !dragging && now - kept_at > 10000) {      /* if the battery dies, only some seconds are lost */
            Prog *k = mode == PLAY ? &keep.p[level] : &keep.fp;
            kept_at = now;
            if (memcmp(k, &prog, sizeof prog) || (mode == FREE && memcmp(&keep.fg, &start_g, sizeof start_g))) store_keep();
        }
    }
}
