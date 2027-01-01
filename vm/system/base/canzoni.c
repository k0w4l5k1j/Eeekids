/* Canzoni: the melody. Write a little song on a grid (two instruments, chords, words, a rhythm, also one made in Ritmi) and hear it played by a band of animals.
   The app opens with the band that puts a famous song together, one part at a time. How it sounds is in canzoni_suono.h. */
#include "kit.h"
#include "premi.h"
#include "comune.h"
#include "canzoni_suono.h"

#define GX 64
#define GY 104
#define SW 40
#define SH 24
#define CY 348                                  /* chords */
#define WY 380                                  /* words */
#define PX 178                                  /* the pieces, below */
#define PY 416
#define PW 66
#define NMIS 24
#define NLEV 24
#define NFAM 16
#define NUNDO 40
#define MARK "EEECANZ1"

enum { HOME, EDIT, STAGE, MISSIONS, LEVELS, FAMOUS, OPEN };
enum { FREE, MISSION, FILL };
enum { P_NONE, P_INST, P_BEAT, P_ACC, P_CHORD, P_WHY };                                /* the little window on top */
enum { F_NONE, F_WORDS, F_TITLE };                                              /* where the letters go */
enum { K_NONE, K_BACK, K_INVENT, K_MISSIONS, K_LEVELS, K_FAMOUS, K_OPEN, K_CELL, K_ROW, K_VOICE, K_SLOW, K_FAST, K_BEAT, K_ACC, K_CONCERT, K_IDEA, K_MAGIC, K_COPY, K_CUT, K_WIPE,
    K_PLAY, K_LOOP, K_PIECE, K_ADD, K_CHORD, K_WORDS, K_TITLE, K_UNDO, K_REDO, K_SAVE, K_NEW, K_PICKINST, K_PICKBEAT, K_PICKACC, K_PICKCHORD, K_AWAY, K_PANEL,
    K_TAB, K_MISSION, K_LEVEL, K_SONG, K_FILE, K_PREV, K_NEXT, K_AGAIN, K_CHANGE, K_CHECK, K_MINE, K_GONEXT, K_PART, K_OTHER, K_MYBEAT };
enum { I_PLAY, I_STOP, I_LOOP, I_DADO, I_MAGIA, I_COPIA, I_TOGLI, I_CESTINO, I_CONCERTO, I_LUMACA, I_CONIGLIO, I_TAMBURO, I_ACCORDI, I_MATITA, I_SI, I_NO, I_SOLE, I_PIOGGIA, I_FUMETTO, NICON };

typedef struct { SDL_Rect r; int kind, arg; } Item;
typedef struct { int t, row, len; } Note;

static const char *ROW[NR] = {"Do", "Re", "Mi", "Fa", "Sol", "La", "Si", "Do", "Re", "Mi"};
static const Uint32 COL[NR] = {0xff6b63, 0xff9d4d, 0xffd45c, 0x8fdc5a, 0x6fd3ff, 0xb9a2ff, 0xff8fd0, 0xff6b63, 0xff9d4d, 0xffd45c};
static const char *INST[NINST] = {"Piano", "Carillon", "Chitarra", "Flauto", "Tromba", "Violino", "Xilofono", "Gatto"};
static const char *IPIC[NINST] = {"piano", "carillon", "chitarra", "flauto", "tromba", "violino", "xilofono", "gatto"};
static const char *ICON[NICON] = {"play", "stop", "ripeti", "dado", "magia", "copia", "togli", "cestino", "concerto", "lumaca", "coniglio", "tamburo", "accordi", "matita", "si", "no", "sole", "pioggia", "fumetto"};
/* chords by number, 0 = none: Do Re- Mi- Fa Sol La- */
static const char *CHORD[7] = {"", "Do", "Re minore", "Mi minore", "Fa", "Sol", "La minore"};
static const Uint32 CCOL[7] = {PLUM, 0xff6b63, 0xff9d4d, 0xffd45c, 0x8fdc5a, 0x6fd3ff, 0xb9a2ff};
static const char *ACC[NACC] = {"Lungo", "Arpa", "Ballo", "Marcia"};
static const char *ACCT[NACC] = {"calmo, note tenute", "una nota alla volta", "um-pa, um-pa", "a passi decisi"};

/* Well known melodies, all in the public domain. c d e f g a b C D E are the ten rows, - is silence, then the length in steps.
   Chords: one letter every 4 steps, C d e F G a or a point. */
static const struct { const char *name, *who; int tempo, inst, inst2, acc, beat, canon /* pieces after which the second instrument repeats the first */; const char *notes, *chords; const char *words[NP]; } FAM[NFAM] = {
    {"Panini caldi", "Tradizionale inglese", 100, 6, 0, 2, 8, 0, "e4d4c8 e4d4c8 c2c2c2c2d2d2d2d2 e4d4c8", "CGCC CGCC CCGG CGCC", {0}},
    {"L’agnellino di Mary", "Tradizionale americana", 110, 3, 0, 2, 7, 0, "e2d2c2d2e2e2e4 d2d2d4e2g2g4 e2d2c2d2e2e2e2e2 d2d2e2d2c8", "CCCC GGCC CCCC GGCC", {0}},
    {"La fattoria di MacDonald", "Tradizionale americana", 130, 2, 0, 2, 1, 0, "f2f2f2c2d2d2c4 a2a2g2g2f8 f2f2f2c2d2d2c4 a2a2g2g2f6c1c1 f2f2f2c1c1f2f2f4 f1f1f2f1f1f2f1f1f1f1f2f2 f2f2f2c2d2d2c4 a2a2g2g2f8",
        "FFFF FCFF FFFF FCFF FFFF FFFF FFFF FCFF", {0}},
    {"Brilla stellina", "Melodia francese del 1761", 90, 1, 0, 1, 0, 0, "c2c2g2g2a2a2g4 f2f2e2e2d2d2c4 g2g2f2f2e2e2d4 g2g2f2f2e2e2d4 c2c2g2g2a2a2g4 f2f2e2e2d2d2c4", "CCFC FCGC CFCG CFCG CCFC FCGC",
        {"Stella, stella, brilla su,", "fai la luce anche quaggiù.", "Quando il sole se ne va,", "tu fai festa alla città.", "Stella, stella, brilla su,", "fai la luce anche quaggiù."}},
    {"Fra Martino", "Tradizionale francese", 110, 0, 3, 0, 0, 1, "g2a2b2g2g2a2b2g2 b2C2D4b2C2D4 D1E1D1C1b2g2D1E1D1C1b2g2 g2d2g4g2d2g4", "GGGG GGGG GGGG GGGG GGGG",
        {"Fra Martino, campanaro,", "dormi tu? Dormi tu?", "Suona le campane! Suona le campane!", "Din, don, dan! Din, don, dan!"}},
    {"Inno alla gioia", "Beethoven, 1824", 110, 5, 0, 0, 4, 0, "e2e2f2g2g2f2e2d2 c2c2d2e2e3d1d4 e2e2f2g2g2f2e2d2 c2c2d2e2d3c1c4", "CCCG CCCG CCCG CCGC", {0}},
    {"Il ponte di Londra", "Tradizionale inglese", 120, 4, 0, 3, 4, 0, "g3a1g2f2e2f2g4 d2e2f4e2f2g4 g3a1g2f2e2f2g4 d4g4e2c6", "CCCC GGCC CCCC GGCC", {0}},
    {"Al chiaro di luna", "Tradizionale francese", 95, 2, 0, 1, 0, 0, "f2f2f2g2a4g4 f2a2g2g2f8 f2f2f2g2a4g4 f2a2g2g2f8 g2g2g2g2d4d4 g2f2e2d2c8 f2f2f2g2a4g4 f2a2g2g2f8", "FFFC FCFF FFFC FCFF CCGG CCCC FFFC FCFF", {0}},
    {"Oh! Susanna", "Foster, 1848", 125, 2, 0, 2, 1, 0, "-6c1d1e2g2g3a1 g2e2c3d1e2e2d2c2 d6c1d1e2g2g3a1 g2e2c3d1e2e2d2d2 c8-8", "..CC CCCC GGCC CCCG CC..", {0}},
    {"Jingle Bells", "Pierpont, 1857", 150, 1, 0, 2, 1, 0, "e2e2e4e2e2e4 e2g2c3d1e8 f2f2f3f1f2e2e2e1e1 e2d2d2e2d4g4 e2e2e4e2e2e4 e2g2c3d1e8 f2f2f3f1f2e2e2e1e1 g2g2f2d2c8", "CCCC CCCC FFCC ddGG CCCC CCCC FFCC GGCC", {0}},
    {"Dal nuovo mondo", "Dvořák, 1893", 65, 3, 0, 0, 0, 0, "e3g1g4e3d1c4 d3e1g3e1d8 e3g1g4e3d1c4 d3e1d3c1c8", "CCCa GGGG CCCa GGCC", {0}},
    {"Can-can", "Offenbach, 1858", 165, 6, 0, 2, 3, 0, "c4d1f1e1d1g2g2g1a1e1f1 d2d2d1f1e1d1c1C1b1a1g1f1e1d1 c4d1f1e1d1g2g2g1a1e1f1 d2d2d1f1e1d1c2g2c4", "CGCC GGCG CGCC GGCC", {0}},
    {"Inno alla gioia, intero", "Beethoven, 1824", 115, 5, 0, 0, 4, 0, "b2b2C2D2D2C2b2a2 g2g2a2b2b3a1a4 b2b2C2D2D2C2b2a2 g2g2a2b2a3g1g4 a2a2b2g2a2b1C1b2g2 a2b1C1b2a2g2a2d4 b2b2C2D2D2C2b2a2 g2g2a2b2a3g1g4", "GGGG GGGG GGGG GGdG dGdG dGCG GGGG GGdG", {0}},
    {"Korobejniki", "Tradizionale russa, 1861", 140, 5, 0, 2, 4, 0, "E2b1C1D2C1b1a2a1C1E2D1C1 b3C1D2E2C2a2a4 E2b1C1D2C1b1a2a1C1E2D1C1 b3C1D2E2C2a2a4", "eeaa eeaa eeaa eeaa", {0}},
    {"Auld Lang Syne", "Tradizionale scozzese", 95, 3, 0, 1, 0, 0, "-6c2f3f1f2a2 g3f1g2a2f3f1a2C2 D6D2C3a1a2f2 g3f1g2a2f3d1d2c2 f6-8-2", "..FF CCFF ddFF CCdC FF..", {0}},
    {"Canone di Pachelbel", "Pachelbel, verso il 1690", 100, 5, 3, 1, 0, 2, "E4D4C4b4 a4g4a4b4 C4b4a4g4 f4e4f4d4 C8-8", "CGae FCFG CGae FCFG CGae FCFG CC..", {0}},
};
#define NLIV 4
static const char *LIV[NLIV] = {"Facile", "Medio", "Difficile", "Esperto"};                       /* six missions and six melodies each */
/* Complete the melody: a song, how many pieces of it, and the bars (half pieces) that are empty.
   In the last six it does not show where the notes begin: the rhythm must be found too. */
#define BLIND(l) ((l) >= 18)
static const struct { int song, n; unsigned holes; } LEV[NLEV] = {
    {0, 4, 0x0c}, {1, 4, 0x30}, {2, 2, 0x0c}, {3, 2, 0x0a}, {4, 4, 0x88}, {5, 4, 0xb0}, {6, 4, 0xc8}, {7, 4, 0x2c}, {8, 5, 0x118}, {9, 4, 0x4c}, {10, 4, 0xcc}, {11, 4, 0x8a},
    {13, 2, 0x0a}, {14, 5, 0x98}, {10, 4, 0xbc}, {15, 4, 0x3c}, {12, 8, 0xf00}, {11, 4, 0x0e},
    {5, 4, 0x88}, {9, 4, 0x4c}, {10, 4, 0xcc}, {14, 5, 0x98}, {13, 4, 0x5a}, {12, 8, 0xff00}};
static const struct { const char *name, *idea, *c[3], *why; } MIS[NMIS] = {
    {"La scala", "Le note salgono come i gradini", {"Metti almeno 8 note", "Ogni nota è più in alto di quella prima", "Vai dal Do basso al Do alto"}, "Una scala è una fila di note vicine, una dopo l’altra. Quella di Do usa tutte le note da Do a Do."},
    {"Lo scivolo", "Adesso si scende", {"Metti almeno 6 note", "Ogni nota è più in basso di quella prima", "L’ultima nota è lunga 4 caselle"}, "Una melodia che scende sembra riposarsi. Una nota lunga alla fine fa capire che è finita."},
    {"L’eco", "La musica ama ripetersi", {"Nel pezzo 1 metti almeno 4 note", "Il pezzo 2 è uguale al pezzo 1", "Il pezzo 3 è diverso"}, "Ripetere una frase aiuta a ricordarla. Se poi cambia, l’orecchio si sveglia: è il contrasto."},
    {"Ninna nanna", "Piano piano, è ora di dormire", {"Velocità 80 o più lenta", "Suona il carillon", "Metti almeno 3 note lunghe 4 caselle"}, "La velocità di una musica si chiama tempo. Un tempo lento e note lunghe rendono tutto più calmo."},
    {"Torna a casa", "Il Do è la casa della canzone", {"Metti almeno 6 note", "L’ultima nota è un Do", "Sotto l’ultima nota c’è l’accordo Do"}, "La nota da cui parte la scala si chiama tonica: qui è il Do. Finire sul Do fa sentire che la canzone è conclusa."},
    {"Domanda e risposta", "Due pezzi che si parlano", {"Due pezzi con almeno 3 note", "Il pezzo 1 finisce più in alto di come inizia", "Il pezzo 2 finisce su un Do"}, "Una frase che finisce in alto resta aperta, come una domanda. Se la seconda finisce sul Do, sembra la risposta."},
    {"Il canguro", "Una melodia piena di salti", {"Metti almeno 6 note", "Fai 4 salti di almeno 4 gradini", "Torna a terra: 3 volte sul Do basso"}, "La distanza tra due note si chiama intervallo. I gradini vicini sono dolci, i salti grandi danno energia."},
    {"Pausa!", "Anche il silenzio è musica", {"Metti almeno 5 note", "Lascia 3 silenzi in mezzo alle note", "Scegli un ritmo"}, "In musica anche le pause contano: fanno respirare la melodia e mettono in risalto la nota dopo."},
    {"In due", "Due strumenti, una canzone", {"Almeno 4 note per ogni strumento", "I due strumenti sono diversi", "4 volte iniziano una nota insieme"}, "Quando due strumenti suonano insieme note diverse, nasce l’armonia."},
    {"Festa da ballo", "Fai muovere i piedi", {"Velocità 120 o più veloce", "Scegli un ritmo", "Riempi un pezzo di note e di accordi"}, "La musica da ballo ha un tempo veloce e colpi regolari: così i piedi sanno quando muoversi."},
    {"Canta!", "Una canzone ha le parole", {"Scrivi le parole in due pezzi", "In quei pezzi ci sono almeno 4 note", "Metti almeno due accordi"}, "Di solito una sillaba va su una nota: più sillabe ci sono, più note servono."},
    {"Il gran concerto", "Tutta la banda insieme", {"Quattro pezzi con almeno 4 note", "Due strumenti, accordi e ritmo", "L’ultima nota è un Do"}, "Arrangiare una canzone vuol dire scegliere chi suona e che cosa: melodia, seconda voce, accordi e ritmo."},
    {"L’arpeggio", "Un accordo, una nota alla volta", {"Metti almeno 8 note", "Usa soltanto Do, Mi e Sol", "Metti l’accordo Do sotto a tutte le note"}, "Le note di un accordo suonate una dopo l’altra fanno un arpeggio. Quelle dell’accordo Do sono Do, Mi e Sol."},
    {"Per terze", "Due voci che si tengono per mano", {"Almeno 6 note per ogni strumento", "Iniziano sempre nello stesso momento", "Una sta sempre 2 gradini sopra l’altra"}, "Due note a due gradini di distanza, come Do e Mi, formano una terza. Molti cori cantano così."},
    {"In minore", "Un colore più malinconico", {"Metti almeno 8 note", "Comincia e finisci su un La", "Metti almeno 2 accordi minori"}, "Se la casa è il La invece del Do, le stesse note formano la scala di La minore, che suona più malinconica."},
    {"Cinque note", "La scala che sta bene ovunque", {"Metti almeno 10 note", "Non usare mai Fa e Si", "Usa Do, Re, Mi, Sol e La"}, "La scala pentatonica ha solo cinque note. Si trova nella musica cinese e scozzese, nel blues e nel rock."},
    {"La cadenza", "Come si chiude una frase", {"Metti almeno 6 note", "Gli ultimi due accordi sono Sol e poi Do", "L’ultima nota è un Do"}, "Una cadenza è il giro di accordi che chiude una frase. La più forte va dal Sol, che crea attesa, al Do, che la risolve."},
    {"Strofa e ritornello", "La forma di quasi tutte le canzoni", {"Quattro pezzi con almeno 4 note", "I pezzi 2 e 4 hanno la stessa melodia", "I pezzi 1 e 3 hanno parole diverse"}, "Nella strofa le parole cambiano e la storia va avanti. Il ritornello torna sempre uguale: è la parte che si ricorda."},
    {"Il canone", "Uno comincia, l’altro lo insegue", {"Il primo strumento suona in 3 pezzi", "Nel pezzo 1 il secondo strumento tace", "Poi ripete il primo, un pezzo dopo"}, "In un canone la seconda voce ripete la prima, ma parte più tardi. Fra Martino è un canone: ascoltalo tra le Famose."},
    {"La sincope", "Un accento dove non te lo aspetti", {"Metti almeno 8 note", "4 note lunghe partono da caselle pari", "Scegli un ritmo"}, "Una sincope comincia sul tempo debole e continua su quello forte. Qui: note lunghe almeno 2 che partono dalle caselle 2, 4, 6…"},
    {"Forma AABA", "Lo schema di mille canzoni", {"Quattro pezzi con almeno 4 note", "I pezzi 1, 2 e 4 hanno la stessa melodia", "Il pezzo 3 è diverso"}, "A è la frase principale, B è il ponte: una frase diversa che fa venire voglia di risentire la A. Tanti brani jazz e pop sono così."},
    {"Moto contrario", "Una sale, l’altra scende", {"Almeno 6 note per ogni strumento", "Iniziano sempre nello stesso momento", "Quando uno sale, l’altro scende"}, "Il contrappunto è l’arte di far andare insieme melodie indipendenti. Nel moto contrario si muovono in direzioni opposte."},
    {"L’ostinato", "Sempre uguale, sotto a tutto", {"La melodia cambia in 3 pezzi", "Il secondo strumento ripete le sue note", "I due strumenti sono diversi"}, "Un ostinato è una figura breve ripetuta senza cambiare, almeno 3 note qui, mentre la melodia sopra si muove libera."},
    {"Il compositore", "Un brano completo, tutto tuo", {"Otto pezzi con almeno 4 note", "Due strumenti, un ritmo e 4 accordi diversi", "Parole in 4 pezzi e finale su Do o La"}, "Usa tutto quello che sai: una forma con parti che tornano, accordi che creano attesa e una cadenza alla fine."},
};
static const SDL_Color YELLOW = {255, 212, 92, 255};

static SDL_Surface *plain, *stage_bg, *home[2], *back[2], *undo_b[2], *redo_b[2], *star[2], *ico[NICON], *idark[NICON], *inst_i[NINST], *inst_big[NINST], *inst_st[NINST], *bass, *drums, *animal[4][3], *notepic;
static TTF_Font *f13;
static Item items[260];
static int nitems, hover = -1, mode, kind, pop, pop_arg, focus, page, need = 1, stage_from;
static int intro = -1, first_time;              /* the famous song of the first page */
static struct { char name[256]; Uint16 on[NI]; } mybeat[2];                    /* the newest rhythms saved by Ritmi */
static int nmybeat, allbeats;
/* without folder and ending */
static const char *short_name(const char *f) { static char n[300]; snprintf(n, sizeof n, "%s", f); nome_corto(n); return n; }
static int only_play;                           /* started by "I miei lavori" with the name of a song: plays it, changes nothing */
static int part, piece, cur_r = -1, cur_s;      /* the instrument and the piece on the screen; the place of the keyboard */
static struct { char mark[8]; Song s, m; char file[120]; int dirty, mission; Uint8 mstar[NMIS], lstar[NLEV]; } k = {.mark = "CANZ002"};
static Song fill_s, goal, shown;                /* complete the melody: mine and the right one; the song on the stage */
static Song *S = &k.s;
static int level, checks, won, unsaved;
static Uint8 bad[NP][NS];
static char info[200];
static Song hist[NUNDO];
static int nhist, ihist;                        /* hist[0..ihist) can be undone, hist[ihist..nhist) redone */

static void blank(Song *s) { memset(s, 0, sizeof *s); s->tempo = 100; s->n = 1; s->inst[1] = 3; s->acc = 2; }
static int count(const Song *s, int p, int v) { int n = 0; for (int r = 0; r < NR; r++) for (int t = 0; t < NS; t++) n += s->p[p].len[v][r][t] > 0; return n; }
static int count_all(const Song *s, int v) { int n = 0; for (int p = 0; p < s->n; p++) n += count(s, p, v); return n; }
static int any_chord(const Song *s) { for (int p = 0; p < s->n; p++) for (int c = 0; c < NC; c++) if (s->p[p].chord[c]) return 1; return 0; }
static int empty(const Song *s) { return !count_all(s, 0) && !count_all(s, 1) && !any_chord(s); }
static int list_notes(const Song *s, int v, int from, int to, Note *o)          /* in order of time; of a chord, the highest note last */
{
    int n = 0;
    for (int p = from; p < to; p++) for (int t = 0; t < NS; t++) for (int r = 0; r < NR; r++) if (s->p[p].len[v][r][t]) o[n++] = (Note){p * NS + t, r, s->p[p].len[v][r][t]};
    return n;
}

static void famous(int f, Song *s)
{
    int t = 0, c = 0;
    blank(s);
    s->tempo = FAM[f].tempo; s->inst[0] = (Uint8)FAM[f].inst; s->inst[1] = (Uint8)FAM[f].inst2; s->acc = (Uint8)FAM[f].acc; s->beat = (Uint8)FAM[f].beat;
    snprintf(s->title, sizeof s->title, "%s", FAM[f].name);
    for (const char *q = FAM[f].notes; *q; q++) {
        static const char L[] = "cdefgabCDE";
        if (*q == ' ') continue;
        const char *r = strchr(L, *q);
        int len = *++q - '0';
        if (r && t < NP * NS) {
            s->p[t / NS].len[0][r - L][t % NS] = (Uint8)len;
            if (FAM[f].canon && t / NS + FAM[f].canon < NP) s->p[t / NS + FAM[f].canon].len[1][r - L][t % NS] = (Uint8)len;
        }
        t += len;
    }
    s->n = SDL_min(NP, (t + NS - 1) / NS + FAM[f].canon);
    for (const char *q = FAM[f].chords; *q; q++) if (*q != ' ') { static const char L[] = ".CdeFGa"; if (c < s->n * NC) s->p[c / NC].chord[c % NC] = (Uint8)(strchr(L, *q) - L); c++; }
    for (int i = 0; i < NP; i++) if (FAM[f].words[i]) snprintf(s->p[i].words, sizeof s->p[i].words, "%s", FAM[f].words[i]);
}

/* ---------------------------------------------------------------- keeping everything in ~/.canzoni */
static void path(char *p, size_t n) { const char *h = getenv("HOME"); snprintf(p, n, "%s/.canzoni", h ? h : "/tmp"); }
static void load(void)
{
    static typeof(k) t;
    char p[700];
    blank(&k.s); blank(&k.m); k.mission = -1;
    path(p, sizeof p);
    FILE *f = fopen(p, "rb");
    if (!f) { first_time = 1; return; }
    if (fread(&t, sizeof t, 1, f) == 1 && !memcmp(t.mark, k.mark, 8) && good(&t.s) && good(&t.m) && utf_ok(t.file, sizeof t.file) && !strchr(t.file, '/') && t.mission >= -1 && t.mission < NMIS) {
        k = t;
        for (int i = 0; i < NMIS; i++) k.mstar[i] = SDL_min(3, k.mstar[i]);
        for (int i = 0; i < NLEV; i++) k.lstar[i] = SDL_min(3, k.lstar[i]);
    }
    fclose(f);
}
static void store(void)
{
    char p[700], t[720];
    if (only_play) return;
    path(p, sizeof p);
    snprintf(t, sizeof t, "%s.tmp", p);
    FILE *f = fopen(t, "wb");
    int ok = f && fwrite(&k, sizeof k, 1, f) == 1 && !fflush(f) && !fsync(fileno(f));
    if (f && fclose(f)) ok = 0;
    if (!ok || rename(t, p)) { fprintf(stderr, "saving %s failed\n", p); unlink(t); }
    unsaved = 0;
}

/* ---------------------------------------------------------------- sound: runs in its own thread, lock before touching it */
static SDL_AudioDeviceID dev;
static Uint32 clock_ms;
static void lock(void) { if (dev) SDL_LockAudioDevice(dev); }
static void unlock(void) { if (dev) SDL_UnlockAudioDevice(dev); }
static void need_sound(void)
{
    static int tried;
    if (tried) return;
    Uint32 t = SDL_GetTicks();
    SDL_AudioSpec s = {.freq = RATE, .format = AUDIO_S16SYS, .channels = 1, .samples = 1024, .callback = sound};
    tried = 1;
    make_drums(); make_meow();
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) dev = SDL_OpenAudioDevice(NULL, 0, &s, NULL, 0);
    if (dev) SDL_PauseAudioDevice(dev, 0); else fprintf(stderr, "sound: %s\n", SDL_GetError());
    clock_ms = SDL_GetTicks();
    printf("sound ready in %u ms\n", clock_ms - t); fflush(stdout);
}
static void silent_clock(void)                  /* without a sound card the song goes on all the same */
{
    static Sint16 trash[RATE / 4 + 1];
    Uint32 t = SDL_GetTicks();
    if (dev || !meow) return;
    int n = (int)SDL_min(250, t - clock_ms) * RATE / 1000;
    clock_ms = t;
    if (n) sound(NULL, (Uint8 *)trash, n * 2);
}
static void give(const Song *s) { lock(); heard = *s; if (heard.beat != MYBEAT) set_beat(&heard, heard.beat); unlock(); }
static void hush(void)
{
    lock();
    running = 0; ended = 0;
    for (int i = 0; i < NVOICE; i++) if (voice[i].id && !voice[i].off) { voice[i].off = 1; voice[i].fall = SDL_min(voice[i].fall, .9985f); }
    unlock();
    need = 1;
}
static void start(const Song *s, int from, int to, int again)
{
    need_sound(); hush(); give(s);
    lock(); build = seen = 0; parts = 15; first = from; last = to; loop = again; tick = from * 32 - 1; left = 0; ended = 0; nfly = 0; memset(fly, 0, sizeof fly); memset(beat_at, 0, sizeof beat_at); running = 1; unlock();
    need = 1;
}
static void hear_note(int row, int in) { need_sound(); lock(); voice_on(PITCH[row], in, 1, clock_s + RATE * 2 / 5); unlock(); }
static void hear_chord(int c)
{
    if (!c) return;
    need_sound(); lock();
    int root = ROOT[c] + 48;
    voice_on(root > 54 ? root - 12 : root, S_BASS, .5, clock_s + RATE);
    voice_on(root + 4 - MINOR[c] + 12 * (root + 4 - MINOR[c] < 55), S_PLUCK, .5, clock_s + RATE); voice_on(root + 7 + 12 * (root + 7 < 55), S_PLUCK, .5, clock_s + RATE); voice_on(root + 12, S_PLUCK, .5, clock_s + RATE);
    unlock();
}

/* ---------------------------------------------------------------- changing the song */
static void before(void)                        /* call it before every change */
{
    if (ihist && !memcmp(&hist[ihist - 1], S, sizeof *S)) { nhist = ihist; return; }
    if (ihist == NUNDO) memmove(hist, hist + 1, (size_t)--ihist * sizeof *hist);
    hist[ihist++] = *S; nhist = ihist;
}
static void changed(void) { if (S == &k.s) k.dirty = 1; if (kind != FILL) unsaved = 1; if (running && kind != FILL) give(S); need = 1; }
static void travel(int back_)
{
    if (back_ ? !ihist : ihist == nhist) return;
    Song now = *S;
    if (back_) { *S = hist[--ihist]; hist[ihist] = now; } else { *S = hist[ihist]; hist[ihist++] = now; }
    piece = SDL_min(piece, S->n - 1);
    changed();
}
static void forget(void) { nhist = ihist = 0; }
static int find(int v, int r, int s, int *from)                                 /* the note that covers this step */
{
    for (int t = s; t >= 0; t--) { int l = S->p[piece].len[v][r][t]; if (l) { if (t + l > s) { *from = t; return 1; } return 0; } }
    return 0;
}
static void put_note(int v, int r, int s, int len)                              /* what is below it in the same row gives way */
{
    Uint8 *q = S->p[piece].len[v][r];
    len = SDL_clamp(len, 1, NS - s);
    for (int t = 0; t < NS; t++) if (q[t]) { if (t < s && t + q[t] > s) q[t] = (Uint8)(s - t); else if (t >= s && t < s + len) q[t] = 0; }
    q[s] = (Uint8)len;
}
static int hole(int p, int s) { return LEV[level].holes >> (p * 2 + s / 8) & 1; }
static int goal_row(int p, int s) { for (int r = 0; r < NR; r++) if (goal.p[p].len[0][r][s]) return r; return -1; }

/* chords that go well with the tune: how much of the time its notes belong to the chord */
static void magic(void)
{
    int end = 0;
    Note l[NR * NS * NP];
    int n = list_notes(S, 0, 0, S->n, l);
    if (!n) { say("Prima metti qualche nota"); return; }
    before();
    for (int i = 0; i < n; i++) end = SDL_max(end, l[i].t + l[i].len);
    for (int c = 0, was = 0; c < S->n * NC; c++) {
        double best = -1e9; int b = 0, any = 0;
        for (int h = 1; h <= 6; h++) {
            double pts = h == 1 ? 2 : h == 5 || h == 4 ? 1.6 : 0;
            for (int i = 0; i < n; i++) {
                int x = SDL_max(l[i].t, c * 4), y = SDL_min(l[i].t + l[i].len, c * 4 + 4), d = (PITCH[l[i].row] - ROOT[h] + 60) % 12;
                if (y <= x) continue;
                any = 1;
                pts += (y - x + (l[i].t == c * 4)) * (d == 0 ? 1.1 : d == 4 - MINOR[h] ? 1 : d == 7 ? .9 : -1);
            }
            if (h == was) pts += c % 2 ? .6 : -.2;
            if (h == 1 && (c == 0 || c * 4 + 4 >= end)) pts += 1.2;
            if (pts > best) { best = pts; b = h; }
        }
        S->p[c / NC].chord[c % NC] = (Uint8)(any ? b : c * 4 < end && c % NC ? was : 0);
        was = S->p[c / NC].chord[c % NC];
    }
    changed();
    say("Ecco gli accordi adatti!");
}
static void idea(void)                          /* a new little tune for this piece: steps and small jumps, resting on notes of the chord */
{
    static const char *R[] = {"22224211", "22244.4.", "3122314.", "11222224", "22112244", "42422.2.", "2.22.224", "1111224.", "31314211", "4.2222.2"};
    static const int HOME_[4] = {0, 2, 4, 7};
    before();
    const char *q = R[rand() % 10];
    int last_one = piece == S->n - 1, r = HOME_[rand() % 4], t = 0, prev = 0, pt = 0;
    memset(S->p[piece].len[part], 0, sizeof S->p[piece].len[part]);
    for (; t < NS; q = *q ? q : R[rand() % 10]) {
        int l = 0;
        if (*q == '.') { t += 2; q++; continue; }
        l = *q++ - '0';
        if (t + l > NS) l = NS - t;
        S->p[piece].len[part][r][t] = (Uint8)l;
        prev = r; pt = t; t += l;
        int d = rand() % 10, up = r < 2 ? 1 : r > 7 ? -1 : rand() % 2 ? 1 : -1;
        r = SDL_clamp(r + up * (d < 6 ? 1 : d < 8 ? 2 : d < 9 ? 3 : 0), 0, NR - 1);
        int c = S->p[piece].chord[SDL_min(t, NS - 1) / 4];
        if (c && t % 4 == 0) for (int j = 0; j < 3; j++) { int x = r + (j == 2 ? -1 : j), dd = x < NR && x >= 0 ? (PITCH[x] - ROOT[c] + 60) % 12 : -1; if (dd == 0 || dd == 7 || dd == 4 - MINOR[c]) { r = x; break; } }
    }
    S->p[piece].len[part][prev][pt] = 0;        /* the end: Do in the last piece, else a note that wants to go on */
    int e = last_one ? (prev > 4 ? 7 : 0) : prev > 5 ? 6 : prev > 2 ? 4 : 1;
    pt = SDL_min(pt, 12); for (int x = 0; x < NR; x++) for (int s = 0; s < NS; s++) { int len = S->p[piece].len[part][x][s]; if (len && s >= pt) S->p[piece].len[part][x][s] = 0; else if (len && s + len > pt) S->p[piece].len[part][x][s] = (Uint8)(pt - s); }
    S->p[piece].len[part][e][pt] = (Uint8)SDL_min(4, NS - pt);
    changed();
    say("Ti piace? Cambiala come vuoi");
}

static int missing(int m, int c)                /* is point c of mission m still to do? */
{
    static Note a[2][NR * NS * NP];
    Song *s = &k.m;
    int n = list_notes(s, 0, 0, s->n, a[0]), n1 = list_notes(s, 1, 0, s->n, a[1]), x = 0, y = 0;
    Note *l = a[0], end = n ? l[n - 1] : (Note){0, -1, 0};
    switch (m * 3 + c) {
    case 0: return n < 8;
    case 1: if (n < 4) return 1; for (int i = 1; i < n; i++) if (l[i].row <= l[i - 1].row || l[i].t == l[i - 1].t) return 1; return 0;
    case 2: return !n || l[0].row != 0 || end.row != 7;
    case 3: return n < 6;
    case 4: if (n < 4) return 1; for (int i = 1; i < n; i++) if (l[i].row >= l[i - 1].row || l[i].t == l[i - 1].t) return 1; return 0;
    case 5: return n < 2 || end.len < 4;
    case 6: return count(s, 0, 0) < 4;
    case 7: return s->n < 2 || !count(s, 0, 0) || memcmp(s->p[0].len[0], s->p[1].len[0], sizeof s->p[0].len[0]);
    case 8: return s->n < 3 || !count(s, 2, 0) || !memcmp(s->p[1].len[0], s->p[2].len[0], sizeof s->p[0].len[0]);
    case 9: return s->tempo > 80;
    case 10: return !((n && s->inst[0] == 1) || (n1 && s->inst[1] == 1));
    case 11: for (int i = 0; i < n; i++) x += l[i].len >= 4; for (int i = 0; i < n1; i++) x += a[1][i].len >= 4; return x < 3;
    case 12: return n < 6;
    case 13: case 35: return n < 2 || end.row % 7;
    case 14: return n < 2 || s->p[end.t / NS].chord[end.t % NS / 4] != 1;
    case 15: return s->n < 2 || count(s, 0, 0) < 3 || count(s, 1, 0) < 3;
    case 16: n = list_notes(s, 0, 0, 1, l); return n < 2 || l[n - 1].row <= l[0].row;
    case 17: if (s->n < 2) return 1; n = list_notes(s, 0, 1, 2, l); return !n || l[n - 1].row % 7;
    case 18: return n < 6;
    case 19: for (int i = 1; i < n; i++) x += abs(l[i].row - l[i - 1].row) >= 4 && l[i].t > l[i - 1].t; return x < 4;
    case 20: for (int i = 0; i < n; i++) x += l[i].row == 0; return x < 3;
    case 21: return n < 5;
    case 22: for (int i = 0; i < n; i++) { if (i && l[i].t > y) x++; y = SDL_max(y, l[i].t + l[i].len); } return x < 3;
    case 23: case 28: return !s->beat;
    case 24: return n < 4 || n1 < 4;
    case 25: return !n || !n1 || s->inst[0] == s->inst[1];
    case 26: for (int i = 0; i < n; i++) if (!i || l[i].t != l[i - 1].t) for (int j = 0; j < n1; j++) if (a[1][j].t == l[i].t) { x++; break; } return x < 4;
    case 27: return s->tempo < 120;
    case 29: for (int p = 0; p < s->n; p++) { int all = count(s, p, 0) >= 4; for (int i = 0; i < NC; i++) all = all && s->p[p].chord[i]; if (all) return 0; } return 1;
    case 30: for (int p = 0; p < s->n; p++) x += strlen(s->p[p].words) > 2; return x < 2;
    case 31: for (int p = 0; p < s->n; p++) if (strlen(s->p[p].words) > 2) { x++; if (count(s, p, 0) + count(s, p, 1) < 4) return 1; } return x < 2;
    case 32: for (int p = 0; p < s->n; p++) for (int i = 0; i < NC; i++) x += s->p[p].chord[i] > 0; return x < 2;
    case 33: for (int p = 0; p < s->n; p++) x += count(s, p, 0) >= 4; return x < 4;
    case 34: return !n || !n1 || !any_chord(s) || !s->beat;
    case 36: case 42: return n < 8;
    case 37: for (int i = 0; i < n; i++) if (l[i].row % 7 != 0 && l[i].row % 7 != 2 && l[i].row != 4) return 1; return n < 4;
    case 38: for (int i = 0; i < n; i++) for (int t = l[i].t / 4; t <= (l[i].t + l[i].len - 1) / 4; t++) if (s->p[t / NC].chord[t % NC] != 1) return 1; return n < 4;
    case 39: case 63: return n < 6 || n1 < 6;
    case 40: case 64: if (n < 4 || n != n1) return 1; for (int i = 0; i < n; i++) if (l[i].t != a[1][i].t || (i && l[i].t == l[i - 1].t)) return 1; return 0;
    case 41: if (n < 4 || n != n1) return 1; for (int i = 0; i < n; i++) if (l[i].t != a[1][i].t || abs(l[i].row - a[1][i].row) != 2) return 1; return 0;
    case 43: return n < 2 || l[0].row != 5 || end.row != 5;
    case 44: for (int p = 0; p < s->n; p++) for (int i = 0; i < NC; i++) x += MINOR[s->p[p].chord[i]]; return x < 2;
    case 45: return n < 10;
    case 46: for (int i = 0; i < n; i++) if (l[i].row == 3 || l[i].row == 6) return 1; return n < 5;
    case 47: for (int i = 0; i < n; i++) x |= 1 << l[i].row % 7; return (x & 0x37) != 0x37;
    case 48: return n < 6;
    case 49: for (int c2 = s->n * NC - 1; c2 >= 0; c2--) { int h = s->p[c2 / NC].chord[c2 % NC]; if (!h) continue; if (!x) { if (h != 1) return 1; x = 1; } else if (h != 1) return h != 5; } return 1;
    case 50: return n < 2 || end.row % 7;
    case 51: case 60: if (s->n < 4) return 1; for (int p = 0; p < 4; p++) x += count(s, p, 0) >= 4; return x < 4;
    case 52: return s->n < 4 || !count(s, 1, 0) || memcmp(s->p[1].len[0], s->p[3].len[0], sizeof s->p[0].len[0]);
    case 53: return s->n < 3 || strlen(s->p[0].words) < 3 || strlen(s->p[2].words) < 3 || !strcmp(s->p[0].words, s->p[2].words);
    case 54: for (int p = 0; p < s->n; p++) x += count(s, p, 0) > 0; return x < 3;
    case 55: return !n || !count(s, 0, 0) || !n1 || count(s, 0, 1);
    case 56: for (int p = 1; p < s->n; p++) { if (memcmp(s->p[p].len[1], s->p[p - 1].len[0], sizeof s->p[0].len[0])) return 1; x += count(s, p, 1) > 0; } return x < 2;
    case 57: return n < 8;
    case 58: for (int i = 0; i < n; i++) x += l[i].t % 2 && l[i].len >= 2; return x < 4;
    case 59: return !s->beat;
    case 61: return s->n < 4 || !count(s, 0, 0) || memcmp(s->p[0].len[0], s->p[1].len[0], sizeof s->p[0].len[0]) || memcmp(s->p[0].len[0], s->p[3].len[0], sizeof s->p[0].len[0]);
    case 62: return s->n < 3 || !count(s, 2, 0) || !memcmp(s->p[0].len[0], s->p[2].len[0], sizeof s->p[0].len[0]);
    case 65: if (n < 4 || n != n1) return 1; for (int i = 1; i < n; i++) if ((l[i].row - l[i - 1].row) * (a[1][i].row - a[1][i - 1].row) >= 0) return 1; return 0;
    case 66: for (int p = 0; p < s->n; p++) { int new_ = count(s, p, 0) > 0; for (int q = 0; q < p; q++) if (!memcmp(s->p[p].len[0], s->p[q].len[0], sizeof s->p[0].len[0])) new_ = 0; x += new_; } return x < 3;
    case 67: if (s->n < 3 || count(s, 0, 1) < 3) return 1; for (int p = 1; p < s->n; p++) if (memcmp(s->p[p].len[1], s->p[0].len[1], sizeof s->p[0].len[1])) return 1; return 0;
    case 68: return !n || !n1 || s->inst[0] == s->inst[1];
    case 69: for (int p = 0; p < s->n; p++) x += count(s, p, 0) >= 4; return x < 8;
    case 70: for (int p = 0; p < s->n; p++) for (int i = 0; i < NC; i++) x |= 1 << s->p[p].chord[i]; for (int i = 1; i <= 6; i++) y += x >> i & 1; return !n || !n1 || !s->beat || y < 4;
    case 71: for (int p = 0; p < s->n; p++) x += strlen(s->p[p].words) > 2; return x < 4 || n < 2 || (end.row % 7 && end.row != 5);
    }
    return 1;
}
static int mission_stars(void) { int n = 0; for (int c = 0; c < 3; c++) n += !missing(k.mission, c); return n; }

/* ---------------------------------------------------------------- shapes */
static void rbox(int x, int y, int w, int h, int r, Uint32 c)                   /* a box with round corners, inside the clip of scr */
{
    SDL_Rect q;
    SDL_GetClipRect(scr, &q);
    r = SDL_min(r, SDL_min(w, h) / 2);
    if (w < 2 || h < 2) return;
    for (int v = SDL_max(0, q.y - y); v < h && y + v < q.y + q.h; v++) {
        double dy = v < r ? r - v - .5 : v >= h - r ? v - (h - r) + .5 : 0, in = dy > 0 ? r - sqrt(SDL_max(0, r * r - dy * dy)) : 0;
        int a = (int)in, cov = (int)((1 - (in - a)) * 255), l = x + a, e = x + w - 1 - a;
        Uint32 *o = (Uint32 *)((Uint8 *)scr->pixels + (y + v) * scr->pitch);
        if (in > 0) { if (l >= q.x && l < q.x + q.w) o[l] = mix(o[l], c, cov); if (e >= q.x && e < q.x + q.w) o[e] = mix(o[e], c, cov); a++; }
        if (w > 2 * a) box(scr, (SDL_Rect){x + a, y + v, w - 2 * a, 1}, c);
    }
}
static Uint32 lighter(Uint32 c, int a) { return mix(c, 0xffffff, (unsigned)a) & 0xffffff; }
static void add(int kd, int arg, SDL_Rect r) { if (nitems < (int)SDL_arraysize(items)) items[nitems++] = (Item){r, kd, arg}; }
static int is_hover(void) { return hover == nitems; }
static void ring(int x, int y, int w, int h, int r, Uint32 c) { rbox(x - 5, y - 5, w + 10, h + 10, r + 5, c); rbox(x - 2, y - 2, w + 4, h + 4, r + 2, NIGHT); }
static void pill(int x, int y, int w, int h, SDL_Surface *ic, const char *s, int kd, int arg, Uint32 bg_c, SDL_Color fg)
{
    TTF_Font *f = h > 40 ? f18 : f16;
    int tw = 0, iw = ic ? ic->w + (*s ? 6 : 0) : 0;
    TTF_SizeUTF8(f, s, &tw, NULL);
    tw = SDL_min(tw, w - 16 - iw);
    if (is_hover()) ring(x, y, w, h, h / 2, bg_c == SUN ? 0xffffff : SUN);
    rbox(x, y, w, h, h / 2, bg_c);
    int l = x + (w - tw - iw) / 2;
    if (ic) put(ic, scr, l, y + (h - ic->h) / 2);
    text(f, s, l + iw, y + (h - TTF_FontHeight(f)) / 2, fg, 0, w - 14 - iw);
    add(kd, arg, (SDL_Rect){x, y, w, h});
}
static void header(const char *s, int inside)
{
    put((inside ? back : home)[is_hover()], scr, 12, 2);
    add(K_BACK, 0, (SDL_Rect){20, 10, 118, 44});
    text(f28, s, 204, 14, WHITE, 0, 440);
}
static void stars(int x, int y, int n) { for (int i = 0; i < 3; i++) { SDL_Rect r = {x + i * 24, y, 22, 22}; SDL_BlitScaled(star[i < n], NULL, scr, &r); } }

/* ---------------------------------------------------------------- the editor */
static int lit = -1;                            /* the column that sounds now, on this piece */
static int row_y(int r) { return GY + (NR - 1 - r) * SH; }
static void draw_note(int v, int r, int s, int len)
{
    int x = GX + s * SW, y = row_y(r), on = lit >= s && lit < s + len, h = hover >= 0 && hover < nitems + NR * NS && items[hover].kind == K_CELL && NR - 1 - items[hover].arg / NS == r && items[hover].arg % NS >= s && items[hover].arg % NS < s + len;
    if (v != part) { rbox(x + 4, y + 8, len * SW - 8, 8, 4, on ? lighter(COL[r], 90) : mix(PLUM, COL[r], 150) & 0xffffff); return; }
    int wrong = kind == FILL && bad[piece][s], fixed = kind == FILL && !hole(piece, s);
    if (on || h) rbox(x + 1, y + 1, len * SW - 2, SH - 2, 9, 0xffffff);
    rbox(x + 3, y + 3, len * SW - 6, SH - 6, 7, wrong ? 0xd3203f : fixed ? mix(PLUM, COL[r], 170) & 0xffffff : on ? lighter(COL[r], 110) : COL[r]);
    text(f13, ROW[r], x + 9, y + 4, wrong ? WHITE : DARK, 0, 0);
    if (h && kind != FILL) { int e = x + len * SW - 9; box(scr, (SDL_Rect){e, y + 7, 2, SH - 14}, NIGHT); if (len > 1) box(scr, (SDL_Rect){e - 4, y + 7, 2, SH - 14}, NIGHT); }
}
static void draw_col(int s)                     /* one column of the grid with the notes that cross it */
{
    SDL_Rect c = {GX + s * SW, GY, SW, NR * SH};
    const Piece *p = &S->p[piece];
    int gap = kind == FILL && hole(piece, s), g = -1;
    if (gap) for (int t = s; t >= 0 && g < 0; t--) { int r = goal_row(piece, t); if (r >= 0) { g = t + goal.p[piece].len[0][r][t] > s ? t : -2; } }
    SDL_SetClipRect(scr, &c);
    box(scr, c, s == lit ? 0xb48ae0 : s / 4 % 2 ? 0x451a63 : NIGHT);
    for (int r = 0; r < NR; r++) {
        int y = row_y(r), cur = cur_r == r && cur_s == s, id = (NR - 1 - r) * NS + s;
        int h = hover >= 0 && hover < nitems + NR * NS && items[hover].kind == K_CELL && items[hover].arg == id;
        Uint32 k0 = s / 4 % 2 ? 0x673089 : PLUM;
        if (r % 7 == 0) k0 = lighter(k0, 22);   /* the two Do are the floor and the ceiling */
        if (gap) k0 = g >= 0 || BLIND(level) ? 0x8f63b8 : 0x4d2a66;
        if (gap && g >= 0 && !BLIND(level)) rbox(c.x + (g == s) * 6, y + 2, SW - (g == s) * 6, SH - 4, 3, h ? 0xc7a6ea : k0);
        else rbox(c.x + 2, y + 2, SW - 4, SH - 4, 5, cur ? 0xffffff : h ? MAUVE : k0);
        if (cur) rbox(c.x + 5, y + 5, SW - 10, SH - 10, 4, k0);
    }
    for (int v = 0; v < 2; v++) {
        int w = v ? part : !part;               /* the other instrument first, below */
        if (kind == FILL && w != part) continue;
        for (int r = 0; r < NR; r++) for (int t = 0; t <= s; t++) { int l = p->len[w][r][t]; if (l && t + l > s) draw_note(w, r, t, l); }
    }
    SDL_SetClipRect(scr, NULL);
}
static void draw_chord(int c)
{
    int h = S->p[piece].chord[c], x = GX + c * 160 + 2, on = lit >= c * 4 && lit < c * 4 + 4;
    rbox(x, CY, 156, 26, 9, h ? on ? lighter(CCOL[h], 110) : CCOL[h] : is_hover() ? MAUVE : on ? 0x6b3490 : 0x451a63);
    if (is_hover() && h) { rbox(x + 3, CY + 3, 150, 20, 7, lighter(CCOL[h], 90)); }
    if (h) { SDL_Surface *w = ico[MINOR[h] ? I_PIOGGIA : I_SOLE]; int tw = 0; TTF_SizeUTF8(f15, CHORD[h], &tw, NULL); put(w, scr, x + 78 - (tw + 26) / 2, CY + 13 - w->h / 2); text(f15, CHORD[h], x + 78 - (tw + 26) / 2 + 26, CY + 4, DARK, 0, 0); }
    else if (kind != FILL) text(f13, c || any_chord(S) ? "+" : "+ accordo", x + 78, CY + 5, LILAC, 1, 0);
}
static void side(int i, int ic, const char *s, int kd, Uint32 c)
{
    SDL_Rect r = {714, 62 + i * 58, 78, 52};
    int dark = c == 0xffffff;
    if (is_hover()) ring(r.x, r.y, r.w, r.h, 13, SUN);
    rbox(r.x, r.y, r.w, r.h, 13, c);
    SDL_Surface *p = (dark ? idark : ico)[ic];
    put(p, scr, r.x + 39 - p->w / 2, r.y + 4);
    text(f13, s, r.x + 39, r.y + 33, dark ? DARK : WHITE, 1, 76);
    add(kd, 0, r);
}
static int play_piece(void) { return running && tick >= 0 ? tick / 32 : -1; }
static void draw_pieces(void)
{
    int n = kind == FILL ? LEV[level].n : S->n, now = play_piece();
    for (int i = 0; i < n; i++) {
        SDL_Rect r = {PX + i * PW, PY, PW - 6, 54};
        int holes = kind == FILL && (LEV[level].holes >> (2 * i) & 3);
        if (i == piece || is_hover()) rbox(r.x - 3, r.y - 3, r.w + 6, r.h + 6, 12, i == piece ? SUN : 0xb48ae0);
        rbox(r.x, r.y, r.w, r.h, 9, i == now ? MAUVE : i == piece ? NIGHT : PLUM);
        for (int v = 1; v >= 0; v--) for (int a = 0; a < NR; a++) for (int t = 0; t < NS; t++) { int l = S->p[i].len[v][a][t]; if (l) box(scr, (SDL_Rect){r.x + 6 + t * 3, r.y + 5 + (NR - 1 - a) * 3, l * 3 - 1, 3}, v ? mix(PLUM, COL[a], 150) : COL[a]); }
        for (int c = 0; c < NC; c++) if (S->p[i].chord[c]) box(scr, (SDL_Rect){r.x + 6 + c * 12, r.y + 37, 11, 3}, CCOL[S->p[i].chord[c]]);
        char s[16]; snprintf(s, sizeof s, holes ? "%d ?" : "%d", i + 1);
        text(f13, s, r.x + 30, r.y + 38, holes ? YELLOW : WHITE, 1, 0);
        add(K_PIECE, i, r);
    }
    if (kind != FILL && n < NP) {
        SDL_Rect r = {PX + n * PW, PY, PW - 6, 54};
        rbox(r.x, r.y, r.w, r.h, 9, is_hover() ? MAUVE : 0x451a63);
        box(scr, (SDL_Rect){r.x + 20, r.y + 25, 20, 4}, 0xffffff); box(scr, (SDL_Rect){r.x + 28, r.y + 17, 4, 20}, 0xffffff);
        add(K_ADD, 0, r);
    }
}
static void draw_names(void)
{
    for (int r = NR - 1; r >= 0; r--) {
        int y = row_y(r);
        rbox(8, y + 2, 52, SH - 4, 8, is_hover() ? 0xffffff : COL[r]);
        text(f15, ROW[r], 34, y + 3, DARK, 1, 0);
        add(K_ROW, r, (SDL_Rect){8, y, 52, SH});
    }
}
static void field(SDL_Rect r, const char *s, const char *hint, int on, TTF_Font *f)
{
    int w = 0;
    rbox(r.x, r.y, r.w, r.h, 9, on ? 0xffffff : is_hover() ? MAUVE : 0x451a63);
    TTF_SizeUTF8(f, s, &w, NULL);
    if (*s || on) text(f, s, r.x + 12, r.y + (r.h - TTF_FontHeight(f)) / 2, on ? DARK : WHITE, 0, r.w - 20);
    else text(f13, hint, r.x + 12, r.y + (r.h - TTF_FontHeight(f13)) / 2, LILAC, 0, 0);
    if (on && SDL_GetTicks() / 500 % 2 == 0) box(scr, (SDL_Rect){r.x + 13 + (*s ? w : 0), r.y + 5, 2, r.h - 10}, NIGHT);
}
static int all_done;                            /* the open mission has its three points */
static SDL_Surface *b_new[2], *b_open[2], *b_save[2];
static void ready(SDL_Surface **b, int x, int kd) { put(b[is_hover()], scr, x - 8, 2); add(kd, 0, (SDL_Rect){x, 10, b[0]->w - 16, 44}); }     /* a ready button of the top bar */
static void undo_buttons(int x)
{
    int un = ihist > 0 && !(kind == FILL && won), re = ihist < nhist && !(kind == FILL && won);
    SDL_SetSurfaceAlphaMod(undo_b[0], un ? 255 : 80); SDL_SetSurfaceAlphaMod(redo_b[0], re ? 255 : 80);
    put(undo_b[is_hover() && un], scr, x - 8, 2); if (un) add(K_UNDO, 0, (SDL_Rect){x, 10, 44, 44});
    put(redo_b[is_hover() && re], scr, x + 44, 2); if (re) add(K_REDO, 0, (SDL_Rect){x + 52, 10, 44, 44});
}
static const char *tempo_name(int t) { return t <= 70 ? "Adagio" : t <= 100 ? "Andante" : t <= 120 ? "Moderato" : t <= 160 ? "Allegro" : "Presto"; }
static void draw_edit(void)
{
    char s[120];
    all_done = 0;
    if (kind == FILL) {
        snprintf(s, sizeof s, "%d. %s", level + 1, FAM[LEV[level].song].name);
        header(s, 1);
        undo_buttons(596); stars(714, 20, k.lstar[level]);
        text(f16, info, 14, 70, WHITE, 0, 690);
    } else {
        header("", 1);
        if (kind == FREE) {
            SDL_Rect r = {200, 14, focus == F_TITLE ? 580 : 142, 36};
            field(r, S->title, "Titolo", focus == F_TITLE, f18);
            if (!*S->title && focus != F_TITLE) put(ico[I_MATITA], scr, r.x + r.w - 32, r.y + 6);
            add(K_TITLE, 0, r);
            if (focus != F_TITLE) { ready(b_new, 452, K_NEW); ready(b_open, 570, K_OPEN); ready(b_save, 672, K_SAVE); }
        } else {
            all_done = 1;
            for (int c = 0; c < 3; c++) {
                int ok = !missing(k.mission, c);
                all_done &= ok;
                disc(scr, 210, 14 + c * 19, 8, ok ? 0x5fd08a : 0x6b3490);
                if (ok) { SDL_Rect r = {204, 8 + c * 19, 12, 12}; SDL_BlitScaled(ico[I_SI], NULL, scr, &r); }
                text(f15, MIS[k.mission].c[c], 224, 4 + c * 19, ok ? YELLOW : WHITE, 0, 322);
            }
            if (all_done) pill(672, 10, 120, 44, NULL, k.mission + 1 < NMIS ? "Prossima" : "Sfide", K_GONEXT, 0, SUN, DARK);
            else { stars(690, 20, k.mstar[k.mission]); }
        }
        if (kind != FREE) undo_buttons(560); else if (focus != F_TITLE) undo_buttons(348);
        for (int v = 0; v < 2; v++) {
            SDL_Rect r = {8 + v * 135, 64, 130, 34};
            if (is_hover()) ring(r.x, r.y, r.w, r.h, 17, part == v ? 0xffffff : SUN);
            rbox(r.x, r.y, r.w, r.h, 17, part == v ? SUN : PLUM);
            put(inst_i[S->inst[v]], scr, r.x + 8, r.y + 3);
            text(f16, INST[S->inst[v]], r.x + 42, r.y + 7, part == v ? DARK : WHITE, 0, 84);
            add(K_VOICE, v, r);
        }
        pill(280, 64, 38, 34, idark[I_LUMACA], "", K_SLOW, 0, 0xffffff, DARK);
        snprintf(s, sizeof s, "%d", S->tempo);
        text(f16, s, 353, 62, WHITE, 1, 0); text(f13, tempo_name(S->tempo), 353, 81, LILAC, 1, 0);
        pill(388, 64, 38, 34, idark[I_CONIGLIO], "", K_FAST, 0, 0xffffff, DARK);
        pill(430, 64, 134, 34, ico[I_TAMBURO], !S->beat ? "Ritmo" : S->beat == MYBEAT ? "Il mio" : BEAT[S->beat].name, K_BEAT, 0, S->beat ? MAUVE : PLUM, WHITE);
        pill(570, 64, 134, 34, ico[I_ACCORDI], ACC[S->acc], K_ACC, 0, any_chord(S) ? MAUVE : PLUM, WHITE);
        side(0, I_CONCERTO, "Concerto", K_CONCERT, 0xffffff);
        side(1, I_DADO, "Idea", K_IDEA, 0xffffff);
        side(2, I_MAGIA, "Accordi", K_MAGIC, 0xffffff);
        side(3, I_COPIA, "Uguale", K_COPY, 0xffffff);
        side(4, I_CESTINO, "Svuota", K_WIPE, 0xd3405e);
        side(5, I_TOGLI, "Togli", K_CUT, 0xd3405e);
    }
    draw_names();
    for (int t = 0; t < NS; t++) draw_col(t);
    for (int i = 0; i < NR * NS; i++) add(K_CELL, i, (SDL_Rect){GX + i % NS * SW, GY + i / NS * SH, SW, SH});
    for (int c = 0; c < NC; c++) { draw_chord(c); if (kind != FILL) add(K_CHORD, c, (SDL_Rect){GX + c * 160 + 2, CY, 156, 26}); }
    if (kind != FILL) {
        SDL_Rect r = {GX + 2, WY, 636, 28};
        put(ico[I_FUMETTO], scr, 23, WY + 2);
        field(r, S->p[piece].words, "Scrivi qui le parole da cantare in questo pezzo", focus == F_WORDS, f16);
        add(K_WORDS, 0, r);
        int all = running && !loop;
        pill(8, PY, 114, 54, idark[all ? I_STOP : I_PLAY], all ? "Ferma" : "Suona", K_PLAY, 0, all_done ? 0xffffff : SUN, DARK);
        pill(126, PY + 6, 44, 42, idark[running && loop ? I_STOP : I_LOOP], "", K_LOOP, 0, 0xffffff, DARK);
        SDL_Rect q = {714, PY, 78, 54};
        if (kind != FREE) {
        if (is_hover()) ring(q.x, q.y, q.w, q.h, 13, SUN);
        rbox(q.x, q.y, q.w, q.h, 13, 0xffffff);
        box(scr, (SDL_Rect){745, 429, 16, 4}, NIGHT); box(scr, (SDL_Rect){751, 423, 4, 16}, NIGHT);
        text(f13, "Da capo", 753, 449, DARK, 1, 0); add(K_NEW, 0, q); }
    } else {
        int g = running && heard.zero == 1, m = running && !heard.zero;
        pill(8, PY - 28, 160, 40, idark[g ? I_STOP : I_PLAY], g ? "Ferma" : "Ascolta", K_PLAY, 0, 0xffffff, DARK);
        pill(8, PY + 18, 160, 40, idark[m ? I_STOP : I_PLAY], m ? "Ferma" : "La mia", K_MINE, 0, 0xffffff, DARK);
        if (won) pill(620, PY + 4, 172, 48, NULL, level + 1 < NLEV ? "Prossima" : "Fine", K_GONEXT, 0, SUN, DARK);
        else pill(620, PY + 4, 172, 48, NULL, "Controlla", K_CHECK, 0, SUN, DARK);
    }
    draw_pieces();
}

static void draw_pop(void)
{
    SDL_Rect r = {100, 112, 600, 250};
    nitems = 0;
    add(K_AWAY, 0, (SDL_Rect){0, 0, W, H});
    rbox(r.x - 4, r.y - 4, r.w + 8, r.h + 8, 26, SUN);
    rbox(r.x, r.y, r.w, r.h, 22, NIGHT);
    add(K_PANEL, 0, r);
    text(f20, pop == P_INST ? "Chi suona?" : pop == P_BEAT ? "Che ritmo vuoi?" : pop == P_ACC ? "Come suonano gli accordi?" : "Che accordo vuoi?", W / 2, r.y + 12, WHITE, 1, 0);
    if (pop == P_WHY) {
        nitems = 1;
        box(scr, (SDL_Rect){r.x + 10, r.y + 6, r.w - 20, 40}, NIGHT);
        char s[80]; snprintf(s, sizeof s, "%d. %s", k.mission + 1, MIS[k.mission].name);
        text(f20, s, r.x + 26, r.y + 16, YELLOW, 0, 440); text(f15, LIV[k.mission / 6], r.x + r.w - 26, r.y + 20, LILAC, 2, 0);
        int n = aiuto_para(scr, f16, MIS[k.mission].why, r.x + 26, r.y + 48, 548, 22, 0xffffff, NULL);
        for (int c = 0; c < 3; c++) { int y = r.y + 62 + n * 22 + c * 24; disc(scr, r.x + 34, y + 9, 7, missing(k.mission, c) ? MAUVE : 0x5fd08a); text(f16, MIS[k.mission].c[c], r.x + 52, y, WHITE, 0, 0); }
        pill(r.x + r.w - 150, r.y + r.h - 58, 126, 44, NULL, "Gioca", K_AWAY, 0, SUN, DARK);
        return;
    }
    if (pop == P_INST) for (int i = 0; i < NINST; i++) {
        SDL_Rect c = {r.x + 18 + i % 4 * 143, r.y + 46 + i / 4 * 100, 135, 92};
        int on = S->inst[part] == i;
        rbox(c.x, c.y, c.w, c.h, 16, on ? SUN : is_hover() ? MAUVE : PLUM);
        put(inst_big[i], scr, c.x + 67 - inst_big[i]->w / 2, c.y + 4);
        text(f16, INST[i], c.x + 67, c.y + 68, on ? DARK : WHITE, 1, 0);
        add(K_PICKINST, i, c);
    }
    if (pop == P_BEAT) for (int i = 0; i <= NBEAT; i++) {
        SDL_Rect c = {r.x + 20 + i % 4 * 142, r.y + 48 + i / 4 * 60, 134, 50};
        int on = S->beat == i;
        rbox(c.x, c.y, c.w, c.h, 16, on ? SUN : is_hover() ? MAUVE : PLUM);
        text(f18, BEAT[i].name, c.x + c.w / 2, c.y + 14, on ? DARK : WHITE, 1, 0);
        add(K_PICKBEAT, i, c);
    }
    if (pop == P_BEAT) {                        /* the newest rhythms made with Ritmi, in the colour of that app */
        int n = nmybeat, more = !n || allbeats > n;
        for (int i = 0; i < n + more; i++) {
            SDL_Rect c = n ? (SDL_Rect){r.x + 162 + i * 142, r.y + 168, 134, 50} : (SDL_Rect){r.x + 162, r.y + 168, 418, 50};
            int on = i < n && S->beat == MYBEAT && !memcmp(S->on, mybeat[i].on, sizeof S->on);
            char s[60];
            rbox(c.x, c.y, c.w, c.h, 16, is_hover() ? 0xffffff : 0x4db8ff);
            rbox(c.x + 3, c.y + 3, c.w - 6, c.h - 6, 13, on ? SUN : 0x1f4d68);
            if (i < n) snprintf(s, sizeof s, "%.50s", short_name(mybeat[i].name)); else snprintf(s, sizeof s, n ? "Altri ritmi" : "Usa un ritmo fatto da te con Ritmi");
            text(f16, s, c.x + c.w / 2, c.y + 16, on ? DARK : WHITE, 1, c.w - 16);
            add(K_MYBEAT, i < n ? i : -1, c);
        }
        if (n) text(f15, "Fatti da te con Ritmi", r.x + 162, r.y + 222, LILAC, 0, 0);
    }
    if (pop == P_ACC) for (int i = 0; i < NACC; i++) {
        SDL_Rect c = {r.x + 24 + i % 2 * 280, r.y + 54 + i / 2 * 90, 272, 80};
        int on = S->acc == i;
        rbox(c.x, c.y, c.w, c.h, 16, on ? SUN : is_hover() ? MAUVE : PLUM);
        text(f20, ACC[i], c.x + 136, c.y + 14, on ? DARK : WHITE, 1, 0);
        text(f15, ACCT[i], c.x + 136, c.y + 44, on ? DARK : LILAC, 1, 0);
        add(K_PICKACC, i, c);
    }
    if (pop == P_CHORD) {
        static const int ORD[6] = {1, 4, 5, 2, 3, 6};
        for (int i = 0; i < 6; i++) {
            SDL_Rect c = {r.x + 24 + i % 3 * 186, r.y + 48 + i / 3 * 70, 180, 60};
            int h = ORD[i];
            rbox(c.x, c.y, c.w, c.h, 16, is_hover() || S->p[piece].chord[pop_arg] == h ? 0xffffff : CCOL[h]);
            rbox(c.x + 4, c.y + 4, c.w - 8, c.h - 8, 12, CCOL[h]);
            SDL_Surface *w = ico[MINOR[h] ? I_PIOGGIA : I_SOLE];
            put(w, scr, c.x + 14, c.y + 30 - w->h / 2);
            text(f18, CHORD[h], c.x + 46, c.y + 9, DARK, 0, 0);
            text(f13, MINOR[h] ? "minore, malinconico" : "maggiore, allegro", c.x + 46, c.y + 33, DARK, 0, 130);
            add(K_PICKCHORD, h, c);
        }
        pill(r.x + 220, r.y + 194, 160, 42, NULL, "Niente", K_PICKCHORD, 0, 0xffffff, DARK);
    }
}

/* ---------------------------------------------------------------- the other screens */
static void row_card(SDL_Rect r, int i, int on) { rbox(r.x, r.y, r.w, r.h, 16, on || cur_s == i ? SUN : MAUVE); rbox(r.x + 2, r.y + 2, r.w - 4, r.h - 4, 14, on || cur_s == i ? MAUVE : PLUM); }
static int liv;                                 /* which six missions or melodies are shown */
static int first_open(const Uint8 *st) { for (int i = 0; i < NMIS; i++) if (!st[i]) return i / 6; return 0; }
static void draw_tabs(const Uint8 *st)
{
    for (int i = 0; i < NLIV; i++) {
        SDL_Rect r = {22 + i * 191, 72, 183, 40};
        int n = 0;
        for (int j = 0; j < 6; j++) n += st[i * 6 + j];
        if (is_hover() && liv != i) ring(r.x, r.y, r.w, r.h, 20, SUN);
        rbox(r.x, r.y, r.w, r.h, 20, liv == i ? SUN : PLUM);
        char s[40]; snprintf(s, sizeof s, "%d/18", n);
        text(f18, LIV[i], r.x + 20, r.y + 9, liv == i ? DARK : WHITE, 0, 0);
        text(f13, s, r.x + r.w - 18, r.y + 13, liv == i ? DARK : LILAC, 2, 0);
        add(K_TAB, i, r);
    }
}
static void draw_missions(void)
{
    char s[16];
    header("Sfide", 1);
    { int sum = 0; char t[40]; for (int i = 0; i < 24; i++) sum += k.mstar[i]; snprintf(t, sizeof t, "Stelle: %d di 72", sum); text(f18, t, 780, 21, YELLOW, 2, 0); }
    draw_tabs(k.mstar);
    for (int j = 0; j < 6; j++) {
        SDL_Rect r = {22 + j % 2 * 382, 130 + j / 2 * 98, 374, 86};
        int i = liv * 6 + j;
        row_card(r, j, is_hover());
        snprintf(s, sizeof s, "%d", i + 1);
        text(f28, s, r.x + 36, r.y + 26, YELLOW, 1, 0);
        text(f20, MIS[i].name, r.x + 68, r.y + 16, WHITE, 0, 216);
        text(f13, MIS[i].idea, r.x + 68, r.y + 48, LILAC, 0, 222);
        stars(r.x + 292, r.y + 32, k.mstar[i]);
        add(K_MISSION, i, r);
    }
}
static void draw_levels(void)
{
    char s[60];
    header("Completa la melodia", 1);
    { int sum = 0; char t[40]; for (int i = 0; i < 24; i++) sum += k.lstar[i]; snprintf(t, sizeof t, "Stelle: %d di 72", sum); text(f18, t, 780, 21, YELLOW, 2, 0); }
    draw_tabs(k.lstar);
    for (int j = 0; j < 6; j++) {
        SDL_Rect r = {22 + j % 2 * 382, 130 + j / 2 * 98, 374, 86};
        int i = liv * 6 + j, h = 0;
        row_card(r, j, is_hover());
        for (int b = 0; b < NP * 2; b++) h += LEV[i].holes >> b & 1;
        snprintf(s, sizeof s, "%d", i + 1);
        text(f28, s, r.x + 36, r.y + 26, YELLOW, 1, 0);
        text(f16, FAM[LEV[i].song].name, r.x + 68, r.y + 18, WHITE, 0, 222);
        snprintf(s, sizeof s, BLIND(i) ? "%d battute, trova anche il ritmo" : "%d battute da completare", h);
        text(f13, s, r.x + 68, r.y + 48, LILAC, 0, 222);
        stars(r.x + 292, r.y + 32, k.lstar[i]);
        add(K_LEVEL, i, r);
    }
}
static void draw_famous(void)
{
    header("Canzoni famose", 1);
    for (int i = 0; i < NFAM; i++) {
        SDL_Rect r = {22 + i % 2 * 382, 68 + i / 2 * 51, 374, 45};
        row_card(r, i, is_hover());
        put(inst_i[FAM[i].inst], scr, r.x + 14, r.y + 9);
        text(f16, FAM[i].name, r.x + 56, r.y + 3, WHITE, 0, 260);
        text(f13, FAM[i].who, r.x + 56, r.y + 24, LILAC, 0, 260);
        put(ico[I_PLAY], scr, r.x + 336, r.y + 10);
        add(K_SONG, i, r);
    }
}
static int is_song(const char *n) { return is_picture(n) && work_data(n, NULL, 0, MARK); }
static int is_ritmo(const char *n) { return is_picture(n) && work_data(n, NULL, 0, "EEERITM1"); }
static void draw_open(void)
{
    char s[100];
    header("Le mie canzoni", 1);
    if (!nworks) { text(f20, "Qui troverai le canzoni che salvi.", W / 2, 200, WHITE, 1, 0); return; }
    for (int i = page * 10; i < SDL_min(nworks, page * 10 + 10); i++) {
        SDL_Rect r = {40 + i % 2 * 366, 80 + i % 10 / 2 * 66, 354, 56};
        row_card(r, i % 10, is_hover());
        snprintf(s, sizeof s, "%.90s", short_name(works[i].name));
        text(f18, s, r.x + 24, r.y + 16, WHITE, 0, 306);
        add(K_FILE, i, r);
    }
    if (page) pill(40, 424, 130, 40, NULL, "Prima", K_PREV, 0, 0xffffff, DARK);
    if (nworks > page * 10 + 10) pill(630, 424, 130, 40, NULL, "Altre", K_NEXT, 0, 0xffffff, DARK);
}
static const int SX[4] = {118, 686, 306, 498};  /* on the stage: first instrument, second, chords, drums */
static const char *PART[4] = {"Melodia", "Seconda voce", "Accordi", "Ritmo"};
static void draw_band(void)                     /* the stage with the four animals; under each one its part, a click turns it off and on */
{
    int on[4] = {count_all(&shown, 0) > 0, count_all(&shown, 1) > 0, any_chord(&shown), shown.beat > 0}, all;
    Uint32 now = SDL_GetTicks(), when[4];
    typeof(fly[0]) f[NFLY];
    lock(); memcpy(f, fly, sizeof f); memcpy(when, beat_at, sizeof when); all = parts; unlock();
    put(stage_bg, scr, 0, 0);
    for (int j = 0; j < 4; j++) {
        static const int ORD[4] = {2, 3, 0, 1};
        int i = ORD[j], age = when[i] ? (int)(now - when[i]) : 9999, hop = on[i] && age < 240 ? (int)(9 * sin(M_PI * age / 240)) : 0, y = (i < 2 ? 196 : 176);
        put(animal[i][!on[i] ? 2 : age < 260 ? 1 : 0], scr, SX[i] - 85, y - hop);
        if (i == 2) put(bass, scr, SX[i] - 85, y); else if (i == 3) put(drums, scr, SX[i] - 85, y + (age < 80 ? 1 : 0));
        else if (on[i] && shown.inst[i] != 7) put(inst_st[shown.inst[i]], scr, SX[i] - 48, y + 88 - hop / 2);
    }
    for (int i = 0; i < NFLY; i++) if (f[i].at) {
        int age = (int)(now - f[i].at);
        if (age < 0 || age > 1500) continue;
        Uint32 c = COL[f[i].row];
        SDL_SetSurfaceColorMod(notepic, c >> 16, c >> 8 & 255, c & 255);
        SDL_SetSurfaceAlphaMod(notepic, (Uint8)(age < 900 ? 255 : 255 * (1500 - age) / 600));
        put(notepic, scr, SX[f[i].who] - 14 + (int)(26 * sin(age / 230.0 + i)) + (f[i].who ? -1 : 1) * age / 22, 190 - f[i].row * 5 - age / 16);
    }
    for (int i = 0; i < 4; i++) if (on[i]) {
        int w, yes = all >> i & 1, h = is_hover();
        TTF_SizeUTF8(f15, PART[i], &w, NULL);
        w += yes ? 28 : 48;
        SDL_Rect r = {SX[i] - w / 2, 369, w, 26};
        if (h) rbox(r.x - 3, r.y - 3, r.w + 6, r.h + 6, 16, 0xffffff);
        rbox(r.x, r.y, r.w, r.h, 13, yes ? SUN : NIGHT);
        text(f15, PART[i], r.x + (yes ? 14 : 34), r.y + 4, yes ? DARK : LILAC, 0, 0);
        if (!yes) { box(scr, (SDL_Rect){r.x + 13, r.y + 12, 13, 3}, 0xd6c4ec); box(scr, (SDL_Rect){r.x + 18, r.y + 7, 3, 13}, 0xd6c4ec); }
        add(K_PART, i, (SDL_Rect){SX[i] - 80, 186, 160, 212});
    }
}
static const char *caption(void)                /* the first page: what the band is doing */
{
    static const char *const S_[4] = {"La volpe suona la melodia: è la parte che si canta.", "Il coniglio suona una seconda voce. Tutto insieme è una canzone!", "L’orso aggiunge gli accordi: tre note insieme.", "La rana tiene il ritmo con la batteria."};
    if (!running) return "Una canzone è fatta di parti diverse, suonate insieme. Fanne una tua!";
    if (!build) return "Clicca un animale: smette di suonare, o ricomincia.";
    int k_ = SDL_clamp(seen - 1, 0, 4), p = plan[SDL_min(3, k_)], old = k_ ? plan[SDL_min(3, k_ - 1)] : 0;
    if (k_ > 3 || p == old) return "Tutto insieme è una canzone. Ora fanne una tua!";
    for (int i = 0; i < 4; i++) if ((p & ~old) >> i & 1) return S_[i];
    return "";
}
static void draw_home(void)
{
    int run = running;
    draw_band();
    header("Canzoni", 0);
    text(f13, "La banda suona", 446, 13, LILAC, 1, 0); { int w; TTF_SizeUTF8(f18, shown.title, &w, NULL); text(w > 200 ? f15 : f18, shown.title, 446, w > 200 ? 31 : 29, YELLOW, 1, 204); }
    pill(556, 10, 108, 44, idark[run ? I_STOP : I_PLAY], run ? "Ferma" : "Suona", K_AGAIN, 0, run ? 0xff7a8c : 0xffffff, DARK);
    pill(672, 10, 114, 44, NULL, "Un’altra", K_OTHER, 0, 0xffffff, DARK);
    text(f16, caption(), W / 2, 402, WHITE, 1, 780);
    pill(14, 428, 262, 46, idark[I_MATITA], "Crea la tua canzone", K_INVENT, 0, SUN, DARK);
    pill(286, 428, 118, 46, NULL, "Famose", K_FAMOUS, 0, 0xffffff, DARK);
    pill(414, 428, 100, 46, NULL, "Sfide", K_MISSIONS, 0, 0xffffff, DARK);
    pill(524, 428, 136, 46, NULL, "Completa", K_LEVELS, 0, 0xffffff, DARK);
    pill(670, 428, 116, 46, NULL, "Apri", K_OPEN, 0, 0xffffff, DARK);
}
static void draw_stage(void)
{
    int tk = tick, run = running;
    draw_band();
    header("", 1);
    { int w; const char *n = *shown.title ? shown.title : "La mia canzone"; TTF_SizeUTF8(f28, n, &w, NULL); int small = w > (stage_from == FAMOUS ? 316 : 446); text(small ? f20 : f28, n, (200 + (stage_from == FAMOUS ? 520 : 652)) / 2, small ? 20 : 14, WHITE, 1, stage_from == FAMOUS ? 316 : 446); }
    pill(stage_from == FAMOUS ? 528 : 660, 10, 122, 44, idark[run ? I_STOP : I_PLAY], run ? "Ferma" : "Ancora", K_AGAIN, 0, SUN, DARK);
    if (stage_from == FAMOUS) pill(658, 10, 128, 44, idark[I_MATITA], "Cambia", K_CHANGE, 0, 0xffffff, DARK);
    if (run && tk >= 0) {                       /* the words light up from left to right while they are sung */
        const char *w = shown.p[tk / 32].words;
        int a = -1, b = 1, tw = 0, th = 0;
        for (int v = 0; v < 2 && a < 0; v++) for (int t = 0; t < NS; t++) for (int r = 0; r < NR; r++) if (shown.p[tk / 32].len[v][r][t]) { if (a < 0) a = t; b = t + 1; }
        if (*w) {
            TTF_Font *q = f28;
            TTF_SizeUTF8(q, w, &tw, &th);
            if (tw > 740) { q = f20; TTF_SizeUTF8(q, w, &tw, &th); }
            int x = W / 2 - tw / 2, y = 428 - th / 2;
            double part_ = SDL_clamp((tk / 2.0 - tk / 32 * 16 + .5 - SDL_max(a, 0)) / SDL_max(1, b - SDL_max(a, 0)), 0, 1);
            text(q, w, x, y, WHITE, 0, 0);
            SDL_Rect c = {x, y, (int)(tw * part_), th};
            SDL_SetClipRect(scr, &c); text(q, w, x, y, YELLOW, 0, 0); SDL_SetClipRect(scr, NULL);
        }
    }
}
static void draw(void)
{
    static Uint32 all, most, times;
    if (!(scr = SDL_GetWindowSurface(win))) return;
    Uint32 t = SDL_GetTicks();
    int h = hover;
    nitems = 0; need = 0;
    if (mode != STAGE && mode != HOME) put(plain, scr, 0, 0);
    if (pop) hover = -1;
    lit = mode == EDIT && running && tick >= 0 && tick / 32 == piece ? tick % 32 / 2 : -1;
    switch (mode) {
    case HOME: draw_home(); break;
    case EDIT: draw_edit(); break;
    case STAGE: draw_stage(); break;
    case MISSIONS: draw_missions(); break;
    case LEVELS: draw_levels(); break;
    case FAMOUS: draw_famous(); break;
    default: draw_open();
    }
    hover = h;
    if (pop) draw_pop();
    draw_toast(384, 364);
    SDL_UpdateWindowSurface(win);
    t = SDL_GetTicks() - t;
    if (getenv("EEE_TIMES")) { all += t; times++; most = SDL_max(most, t); if (times % 100 == 0 || (mode != STAGE && mode != HOME)) { printf("page %d drawn in %u ms, all %.1f, slowest %u\n", mode, t, (double)all / times, most); fflush(stdout); } }
}
static void draw_step(int to)                   /* while playing only two columns, the chords and the pieces change */
{
    if (!(scr = SDL_GetWindowSurface(win))) return;
    int old = lit, kept = nitems, h = hover;
    SDL_Rect r[4]; int n = 0;
    lit = to;
    for (int t = 0; t < NS; t++) {
        int near_ = t == old || t == to;
        for (int v = 0; v < 2 && !near_; v++) for (int a = 0; a < NR && !near_; a++) for (int b = 0; b <= t; b++) { int l = S->p[piece].len[v][a][b]; if (l && b + l > t && ((old >= b && old < b + l) != (to >= b && to < b + l))) near_ = 1; }
        if (near_) draw_col(t);
    }
    hover = -1;
    if (old / 4 != to / 4 || old < 0 || to < 0) for (int c = 0; c < NC; c++) draw_chord(c);
    hover = h; nitems = kept;
    r[n++] = (SDL_Rect){GX, GY, NS * SW, CY + 26 - GY};
    SDL_UpdateWindowSurfaceRects(win, r, n);
}

/* ---------------------------------------------------------------- doing */
static void leave_text(void) { if (focus) { focus = F_NONE; need = 1; } }
static int save_song(void)
{
    char n[120], w[60];
    int j = 0, per = k.s.n <= 2 ? k.s.n : 4, sw = 600 / per / NS, rh = k.s.n <= 4 ? 16 : 13;
    SDL_Surface *old = scr, *s = SDL_CreateRGBSurfaceWithFormat(0, 640, 400, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!s) return 0;
    for (const unsigned char *c = (unsigned char *)k.s.title; *c && j < 50; c++) if (*c >= 0x80 || (*c >= '0' && *c <= '9') || (*c >= 'A' && *c <= 'Z') || (*c >= 'a' && *c <= 'z') || (*c == ' ' && j)) w[j++] = (char)*c;
    while (j && w[j - 1] == ' ') j--;
    w[j] = 0;
    if (*k.file) snprintf(n, sizeof n, "%s", k.file);
    else {
        struct stat st;
        char p[1024];
        snprintf(n, sizeof n, "%s.png", w); snprintf(p, sizeof p, "%s/%s", workdir, n);
        if (!j || !lstat(p, &st)) free_name(n, sizeof n, j ? w : "La mia canzone", "png");
    }
    scr = s;
    box(s, (SDL_Rect){0, 0, 640, 400}, NIGHT);
    text(f28, *k.s.title ? k.s.title : "La mia canzone", 320, 14, WHITE, 1, 600);
    for (int i = 0; i < k.s.n; i++) {
        int x = 20 + i % per * (600 / per), y = (k.s.n <= 4 ? 110 : 62) + i / per * (NR * rh + 34);
        rbox(x + 2, y, 600 / per - 4, NR * rh + 8, 8, PLUM);
        for (int v = 1; v >= 0; v--) for (int r = 0; r < NR; r++) for (int t = 0; t < NS; t++) { int l = k.s.p[i].len[v][r][t]; if (l) rbox(x + 3 + t * sw, y + 4 + (NR - 1 - r) * rh + v * 3, l * sw - 1, rh - 1 - v * 6, 4, v ? mix(PLUM, COL[r], 150) & 0xffffff : COL[r]); }
        for (int c = 0; c < NC; c++) if (k.s.p[i].chord[c]) rbox(x + 3 + c * 4 * sw, y + NR * rh + 12, 4 * sw - 2, 10, 4, CCOL[k.s.p[i].chord[c]]);
    }
    scr = old;
    int ok = save_work(s, n, &k.s, sizeof k.s, MARK);
    if (ok) { snprintf(k.file, sizeof k.file, "%s", n); k.dirty = 0; store(); }
    SDL_FreeSurface(s);
    return ok;
}
static void put_away(void) { blank(&k.s); *k.file = 0; k.dirty = 0; store(); }
static int may_go(void)                         /* before one's own song is closed or replaced: save it? 0 = stay here */
{
    hush();
    if (k.dirty && !empty(&k.s)) {
        int a = chiedi_salva("Se salvi, ritrovi la canzone in Apri e in I miei lavori.");
        if (a == RESTA) return 0;
        if (a == SALVA) { if (!save_song()) { say("Non riesco a salvare: forse il disco è pieno"); return 0; } fatto("canzoni"); }
    }
    put_away();
    return 1;
}
static void play_intro(void)                    /* the band puts a famous song together: the melody, then who else plays in it, one a piece */
{
    static const int ADD[3] = {4, 8, 2};
    int m = 1, n = 1;
    famous(intro, &shown);
    if (!shown.beat) set_beat(&shown, 7);
    start(&shown, 0, shown.n, 1);
    int has = (count_all(&shown, 1) ? 2 : 0) | (any_chord(&shown) ? 4 : 0) | 8;
    lock();
    plan[0] = 1;
    for (int i = 0; i < 3; i++) if (has & ADD[i]) plan[n++] = (Uint8)(m |= ADD[i]);
    while (n < 4) plan[n++] = (Uint8)m;
    build = shown.n * (shown.n < 4 ? 3 : shown.n < 6 ? 2 : 1);
    unlock();
}
static int want_intro = 1;
static void go_home(void) { mode = HOME; cur_s = -1; pop = focus = 0; want_intro = 0; famous(intro, &shown); if (!shown.beat) set_beat(&shown, 7); need = 1; }
static void edit(int kd, Song *s) { mode = EDIT; kind = kd; S = s; piece = part = 0; cur_r = -1; pop = focus = 0; forget(); need = 1; }
static void open_level(int l)
{
    level = l; won = checks = 0;
    famous(LEV[l].song, &goal);
    goal.n = LEV[l].n; memset(goal.p[0].len[1], 0, 1);
    for (int i = 0; i < NP; i++) memset(goal.p[i].len[1], 0, sizeof goal.p[i].len[1]);
    goal.beat = 0; goal.zero = 1;
    fill_s = goal; fill_s.zero = 0;
    memset(bad, 0, sizeof bad);
    edit(FILL, &fill_s);
    for (int p = goal.n - 1; p >= 0; p--) for (int t = 0; t < NS; t++) if (hole(p, t)) { piece = p; for (int r = 0; r < NR; r++) fill_s.p[p].len[0][r][t] = 0; }
    snprintf(info, sizeof info, BLIND(l) ? "Ascolta, poi trova le note e il punto in cui cominciano." : "Ascolta, poi clicca nelle caselle chiare per mettere le note.");
}
static void check(void)
{
    int empty_ = 0, wrong = 0, up = 0, fp = -1, out = 0, first_empty = -1;
    memset(bad, 0, sizeof bad);
    for (int p = 0; p < goal.n; p++) for (int t = 0; t < NS; t++) {
        int g = goal_row(p, t), m = -1;
        if (!hole(p, t)) continue;
        for (int r = 0; r < NR; r++) if (fill_s.p[p].len[0][r][t]) m = r;
        if (g < 0 && m < 0) continue;
        if (m < 0) { if (!empty_++) first_empty = p; }
        else if (m != g) { bad[p][t] = 1; if (!wrong++) { up = g > m; out = g < 0; fp = p; } }
    }
    if (empty_ && !BLIND(level)) { piece = first_empty; memset(bad, 0, sizeof bad); snprintf(info, sizeof info, empty_ == 1 ? "Manca ancora una nota: metti anche quella, poi controlla." : "Mancano ancora %d note: mettile, poi controlla.", empty_); return; }
    if (empty_ && !wrong) { piece = first_empty; snprintf(info, sizeof info, empty_ == 1 ? "Finora è giusto, ma manca una nota." : "Finora è giusto, ma mancano %d note.", empty_); return; }
    if (out) { checks++; piece = fp; snprintf(info, sizeof info, "La prima nota rossa non comincia lì: ascolta bene il ritmo."); return; }
    checks++;
    if (wrong) { piece = fp; snprintf(info, sizeof info, wrong == 1 ? "Quasi! La nota rossa va più in %s." : "Le note rosse (%2$d) sono da spostare. La prima va più in %1$s.", up ? "alto" : "basso", wrong); return; }
    int st = checks == 1 ? 3 : checks <= 3 ? 2 : 1;
    won = 1; memcpy(fill_s.p, goal.p, sizeof goal.p);      /* now with their right lengths */
    fatto("canzoni");
    if (st > k.lstar[level]) { k.lstar[level] = (Uint8)st; store(); }
    snprintf(info, sizeof info, "%s", st == 3 ? "Perfetto al primo colpo! Senti com’è bella." : "Giusto! Senti com’è bella.");
    start(&fill_s, 0, fill_s.n, 0);
    piece = 0;
}
static void on_stage(const Song *s, int from) { shown = *s; stage_from = from; mode = STAGE; pop = focus = 0; start(&shown, 0, shown.n, 0); }
static void put_piece(int from, int to)         /* drag a piece to another place */
{
    Piece p = S->p[from];
    if (from == to) return;
    before();
    for (int i = from; i < to; i++) S->p[i] = S->p[i + 1];
    for (int i = from; i > to; i--) S->p[i] = S->p[i - 1];
    S->p[to] = p; piece = to;
    changed();
}
static void add_piece(int copy)
{
    if (S->n == NP) { say("Una canzone ha al massimo 8 pezzi"); return; }
    before();
    int at_ = copy ? piece + 1 : S->n;
    for (int i = S->n; i > at_; i--) S->p[i] = S->p[i - 1];
    if (copy) S->p[at_] = S->p[piece]; else memset(&S->p[at_], 0, sizeof S->p[at_]);
    S->n++; piece = at_;
    changed();
}
static void look_mission(void)                  /* after a change: a new star? */
{
    if (mode != EDIT || kind != MISSION) return;
    int n = mission_stars();
    if (n <= k.mstar[k.mission]) return;
    k.mstar[k.mission] = (Uint8)n;
    if (n == 3) fatto("canzoni");
    say(n == 3 ? "Sfida vinta! Premi Suona" : n == 2 ? "Due stelle!" : "Una stella!");
    store();
}
static int press(int kd, int arg)               /* returns 0 to leave the app */
{
    if (kd != K_CELL && kd != K_ROW) toast_end = 0;
    if (kd != K_WORDS && kd != K_TITLE) leave_text();
    if (kd != K_CELL) cur_r = -1;
    need = 1;
    switch (kd) {
    case K_BACK:
        cur_s = -1;
        if (mode == HOME || only_play) { hush(); return 0; }
        if (mode == EDIT && kind == FREE && !may_go()) break;
        hush();
        if (mode == STAGE) { mode = stage_from; if (mode == EDIT) need = 1; }
        else if (mode == EDIT && kind != FREE) mode = kind == MISSION ? MISSIONS : LEVELS;
        else go_home();
        if (unsaved) store();
        break;
    case K_INVENT: hush(); edit(FREE, &k.s); if (empty(S)) say("Clicca le caselle, oppure premi Idea"); break;
    case K_MISSIONS: hush(); liv = first_open(k.mstar); mode = MISSIONS; cur_s = -1; break;
    case K_LEVELS: hush(); liv = first_open(k.lstar); mode = LEVELS; cur_s = -1; break;
    case K_FAMOUS: hush(); mode = FAMOUS; cur_s = -1; break;
    case K_OPEN: hush(); load_works(is_song); page = 0; mode = OPEN; cur_s = -1; break;
    case K_ROW: hear_note(arg, S->inst[part]); break;
    case K_VOICE: if (part == arg) { pop = P_INST; } else part = arg; break;
    case K_SLOW: case K_FAST: before(); S->tempo = SDL_clamp(S->tempo + (kd == K_FAST ? 10 : -10), 60, 180); changed(); break;
    case K_BEAT:
        pop = P_BEAT; nmybeat = 0;
        load_works(is_ritmo); allbeats = nworks;
        for (int i = 0; i < nworks && nmybeat < 2; i++) {
            Ritmo r;
            if (!work_data(works[i].name, &r, sizeof r, "EEERITM1") || strlen(works[i].name) > 250) continue;
            snprintf(mybeat[nmybeat].name, sizeof mybeat->name, "%s", works[i].name); memcpy(mybeat[nmybeat++].on, r.on, sizeof r.on);
        }
        break;
    case K_ACC: pop = P_ACC; break;
    case K_CONCERT: if (empty(S)) say("Prima metti qualche nota"); else { if (unsaved) store(); on_stage(S, EDIT); } break;
    case K_IDEA: idea(); if (!running) start(S, piece, piece + 1, 0); break;
    case K_MAGIC: magic(); if (!running && any_chord(S)) start(S, piece, piece + 1, 0); break;
    case K_COPY: add_piece(1); break;
    case K_WIPE: before(); memset(S->p[piece].len, 0, sizeof S->p[piece].len); memset(S->p[piece].chord, 0, sizeof S->p[piece].chord); changed(); say("Pezzo svuotato"); break;
    case K_CUT:
        if (S->n == 1) { say("Una canzone ha almeno un pezzo"); break; }
        before();
        for (int i = piece; i < S->n - 1; i++) S->p[i] = S->p[i + 1];
        S->n--; memset(&S->p[S->n], 0, sizeof(Piece)); piece = SDL_min(piece, S->n - 1);
        if (running) hush();
        changed(); break;
    case K_PLAY:
        if (kind == FILL) { if (running && heard.zero == 1) hush(); else { start(&goal, 0, goal.n, 0); piece = 0; } break; }
        if (running && !loop) { hush(); break; }
        if (empty(S) && !S->beat) { say("Prima metti qualche nota"); break; }
        start(S, 0, S->n, 0); piece = 0; break;
    case K_MINE: if (running && !heard.zero) hush(); else { start(&fill_s, 0, fill_s.n, 0); piece = 0; } break;
    case K_LOOP: if (running && loop) hush(); else start(S, piece, piece + 1, 1); break;
    case K_PIECE: piece = arg; if (running && loop) start(S, piece, piece + 1, 1); else if (running) hush(); break;
    case K_ADD: add_piece(0); break;
    case K_CHORD: pop = P_CHORD; pop_arg = arg; break;
    case K_WORDS: case K_TITLE: if (focus != (kd == K_WORDS ? F_WORDS : F_TITLE)) { before(); focus = kd == K_WORDS ? F_WORDS : F_TITLE; } break;
    case K_UNDO: case K_REDO: if (kind == FILL) { if (won) break; if (running) hush(); memset(bad, 0, sizeof bad); } travel(kd == K_UNDO); break;
    case K_SAVE:
        if (empty(S)) { say("Prima metti qualche nota"); break; }
        if (save_song()) { char s[96]; fatto("canzoni"); snprintf(s, sizeof s, "Salvata: %.60s", short_name(k.file)); say(s); } else say("Non riesco a salvare: forse il disco è pieno");
        break;
    case K_NEW:
        hush();
        if (kind == MISSION) { before(); blank(S); piece = 0; changed(); break; }
        if (empty(S) && !*S->title) { say("Questa canzone è già nuova"); break; }
        if (may_go()) { edit(FREE, &k.s); say("Pronti: canzone nuova"); }
        break;
    case K_PICKINST: if (S->inst[part] != arg) { before(); S->inst[part] = (Uint8)arg; changed(); } pop = 0; if (!running) hear_note(4, arg); break;
    case K_PICKBEAT:
        before(); set_beat(S, arg); changed(); pop = 0;
        if (!running && arg) start(S, piece, piece + 1, 0);
        break;
    case K_PICKACC: before(); S->acc = (Uint8)arg; changed(); pop = 0; if (!running && any_chord(S)) start(S, piece, piece + 1, 0); break;
    case K_PICKCHORD: if (S->p[piece].chord[pop_arg] != arg) { before(); S->p[piece].chord[pop_arg] = (Uint8)arg; changed(); } pop = 0; if (!running) hear_chord(arg); break;
    case K_AWAY: pop = 0; break;
    case K_TAB: liv = arg; cur_s = -1; break;
    case K_MISSION: if (k.mission != arg) { blank(&k.m); k.mission = arg; unsaved = 1; } liv = arg / 6; edit(MISSION, &k.m); if (mission_stars() < 3) pop = P_WHY; break;
    case K_LEVEL: open_level(arg); break;
    case K_SONG: famous(arg, &goal); on_stage(&goal, FAMOUS); break;
    case K_CHANGE: if (may_go()) { k.s = shown; set_beat(&k.s, k.s.beat); *k.file = 0; k.dirty = 0; edit(FREE, &k.s); store(); say("È tua: cambia le note come vuoi"); } break;
    case K_FILE:
        {
            static Song s;
            if (!work_data(works[arg].name, &s, sizeof s, MARK) || !good(&s) || strlen(works[arg].name) >= sizeof k.file) { say("Non riesco ad aprire questa canzone"); break; }
            if (!may_go()) break;
            k.s = s; snprintf(k.file, sizeof k.file, "%s", works[arg].name); k.dirty = 0; edit(FREE, &k.s); store();
        }
        break;
    case K_PREV: page--; break;
    case K_NEXT: page++; break;
    case K_PART: if (!running) { if (mode == HOME) play_intro(); else start(&shown, 0, shown.n, 0); } lock(); if (build) { build = 0; loop = 0; if (mode == HOME) parts = plan[3]; } parts ^= 1 << arg; unlock(); break;
    case K_OTHER: hush(); intro = (intro + 1) % NFAM; play_intro(); break;
    case K_MYBEAT: {
        Ritmo r;
        char n[256];
        hush();
        if (arg >= 0) snprintf(n, sizeof n, "%s", mybeat[arg].name); else if (!scegli_lavoro(n, sizeof n, L_RITMO, "Scegli un ritmo")) break;
        pop = 0;
        if (!work_data(n, &r, sizeof r, "EEERITM1") || r.tempo < 60 || r.tempo > 180) { say("Non riesco ad aprire questo ritmo"); break; }
        before(); S->beat = MYBEAT; memcpy(S->on, r.on, sizeof S->on); S->tempo = r.tempo; changed(); start(S, piece, piece + 1, 0);
        break; }
    case K_AGAIN: if (!running && mode == HOME) play_intro(); else if (running) hush(); else start(&shown, 0, shown.n, 0); break;
    case K_CHECK: hush(); check(); break;
    case K_GONEXT:
        hush();
        if (kind == FILL) { if (level + 1 < NLEV) open_level(level + 1); else mode = LEVELS; }
        else if (k.mission + 1 < NMIS) press(K_MISSION, k.mission + 1); else mode = MISSIONS;
        break;
    }
    look_mission();
    return 1;
}

/* the mouse on the grid */
enum { D_NONE, D_NEW, D_MOVE, D_SIZE, D_PIECE };
static struct { int what, r, s, len, dx, moved, x, y, from; } d;
static int col_at(int x) { return SDL_clamp((x - GX) / SW, 0, NS - 1); }
static int row_at(int y) { return SDL_clamp(NR - 1 - (y - GY) / SH, 0, NR - 1); }
static void fill_note(int r, int s)
{
    int hear_later = 0;
    if (won) return;
    if (!hole(piece, s)) { hear_note(r, S->inst[0]); say("Queste note sono già giuste"); return; }
    if (BLIND(level)) {                         /* one note at a time; each lasts until the next one */
        int had = fill_s.p[piece].len[0][r][s];
        before();
        for (int q = 0; q < NR; q++) fill_s.p[piece].len[0][q][s] = 0;
        if (!had) { fill_s.p[piece].len[0][r][s] = 1; hear_later = 1; }
        for (int t = 0; t < NS; t++) for (int q = 0; q < NR; q++) if (hole(piece, t) && fill_s.p[piece].len[0][q][t]) {
            int e = t + 1;
            for (; e < NS && hole(piece, e); e++) { int any = 0; for (int z = 0; z < NR; z++) any |= fill_s.p[piece].len[0][z][e]; if (any) break; }
            fill_s.p[piece].len[0][q][t] = (Uint8)(e - t);
        }
        memset(bad[piece], 0, sizeof bad[piece]);
        if (running) hush();
        if (hear_later) hear_note(r, S->inst[0]);
        need = 1;
        return;
    }
    for (int t = s; t >= 0; t--) {
        int g = goal_row(piece, t);
        if (g < 0) continue;
        int l = goal.p[piece].len[0][g][t];
        if (t + l <= s) break;
        int had = fill_s.p[piece].len[0][r][t];
        before();
        if (hole(piece, t)) { for (int q = 0; q < NR; q++) fill_s.p[piece].len[0][q][t] = 0; if (!had) fill_s.p[piece].len[0][r][t] = (Uint8)l; }
        bad[piece][t] = 0;
        if (running) hush();
        if (!had) hear_note(r, S->inst[0]);
        need = 1;
        return;
    }
    say("Qui c’è silenzio");
}
static void grid_down(int x, int y)
{
    int r = row_at(y), s = col_at(x), t;
    if (kind == FILL) { fill_note(r, s); return; }
    if (running && !loop && play_piece() != piece) hush();
    before();
    if (find(part, r, s, &t)) {
        int l = S->p[piece].len[part][r][t], end = GX + (t + l) * SW;
        d = (typeof(d)){.what = x > end - 12 ? D_SIZE : D_MOVE, .r = r, .s = t, .len = l, .dx = s - t, .x = x, .y = y};
    } else {
        put_note(part, r, s, 1);
        d = (typeof(d)){.what = D_NEW, .r = r, .s = s, .len = 1, .x = x, .y = y};
        if (!running) hear_note(r, S->inst[part]);
        changed();
    }
}
static void grid_drag(int x, int y)
{
    if (abs(x - d.x) + abs(y - d.y) > 6) d.moved = 1;
    if (!d.moved) return;
    if (d.what == D_PIECE) { need = 1; return; }
    int r = d.r, s = d.s, len = d.len;
    if (d.what == D_MOVE) { r = row_at(y); s = SDL_clamp(col_at(x) - d.dx, 0, NS - d.len); }
    else len = SDL_clamp((x - GX) / SW - d.s + 1, 1, NS - d.s);
    if (r == d.r && s == d.s && len == d.len) return;
    *S = hist[ihist - 1];                       /* always from the song as it was before the drag */
    if (d.what != D_NEW) { int f = 0; for (int t = 0; t < NS; t++) for (int q = 0; q < NR; q++) if (hist[ihist - 1].p[piece].len[part][q][t] && t == d.from % NS && q == d.from / NS) f = 1; if (f) S->p[piece].len[part][d.from / NS][d.from % NS] = 0; }
    put_note(part, r, s, len);
    if (r != d.r && !running) hear_note(r, S->inst[part]);
    d.r = r; d.s = s; d.len = len;
    changed();
}
static void grid_up(int x)
{
    int was = d.what;
    d.what = D_NONE;
    if (was == D_PIECE) { if (d.moved) put_piece(d.from, SDL_clamp((x - PX) / PW, 0, S->n - 1)); need = 1; return; }
    if (was == D_MOVE && !d.moved) { S->p[piece].len[part][d.r][d.s] = 0; changed(); }
    if (ihist && !memcmp(&hist[ihist - 1], S, sizeof *S)) nhist = --ihist;      /* nothing changed after all */
    look_mission();
}
/* copy and paste of whole pieces, also into another song; the other programs get a picture of the notes */
#define COPIED "EEECANc1"
enum { DO_COPY, DO_CUT, DO_PASTE, DO_MORE, DO_NOTE };
static int note_r, note_s;                      /* the note the right button clicked */
static int copy_piece(void)
{
    SDL_Rect r = {GX, GY, NS * SW, NR * SH};
    SDL_Surface *c = SDL_CreateRGBSurfaceWithFormat(0, r.w, r.h, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!c || !(scr = SDL_GetWindowSurface(win))) return 0;
    SDL_BlitSurface(scr, &r, c, NULL);
    for (int y = 0; y < c->h; y++) for (int x = 0; x < c->w; x++) ((Uint32 *)((Uint8 *)c->pixels + y * c->pitch))[x] |= 0xff000000;
    int ok = appunti_metti(c, &S->p[piece], sizeof(Piece), COPIED);
    SDL_FreeSurface(c);
    return ok;
}
static void doing(int k)
{
    int t;
    leave_text(); need = 1;
    if (kind == FILL) { say("Qui copi e incolli solo nelle tue canzoni"); return; }
    if (k == DO_COPY || k == DO_CUT) {
        if (!copy_piece()) return;
        if (k == DO_CUT) press(K_CUT, 0);
        say(k == DO_CUT ? "Pezzo tagliato! Con Ctrl + V lo rimetti" : "Pezzo copiato! Con Ctrl + V lo incolli dopo questo");
    } else if (k == DO_PASTE) {
        Piece q;
        Song t_ = *S;
        Ritmo b;
        if (appunti_miei(&b, sizeof b, "EEERITc1") && b.tempo >= 60 && b.tempo <= 180) {       /* a rhythm copied in Ritmi becomes the drums */
            before(); S->beat = MYBEAT; memcpy(S->on, b.on, sizeof S->on); S->tempo = b.tempo; changed(); say("Il ritmo di Ritmi ora suona nella tua canzone");
            return;
        }
        if (!appunti_miei(&q, sizeof q, COPIED)) { say(appunti_c_e(NULL) ? "Qui si incollano solo i pezzi di canzone" : "Prima copia un pezzo con Ctrl + C"); return; }
        t_.p[0] = q; t_.n = 1;
        if (!good(&t_)) return;
        int bare = 1;
        for (size_t i = 0; i < sizeof S->p[piece].len; i++) bare &= !((Uint8 *)S->p[piece].len)[i];
        before();
        if (!bare) { int n = S->n; add_piece(0); if (S->n == n) return; }         /* an empty piece is filled, otherwise a new one comes after it */
        S->p[piece] = q; changed(); look_mission(); say("Pezzo incollato");
    } else if (k == DO_MORE) press(K_COPY, 0);
    else if (k == DO_NOTE && find(part, note_r, note_s, &t)) { before(); S->p[piece].len[part][note_r][t] = 0; changed(); look_mission(); }
}
static void draw(void);
static void right_button(int x, int y, int i)
{
    int t, kd = i < 0 ? -1 : items[i].kind;
    if (mode != EDIT || kind == FILL || pop || (kd != K_CELL && kd != K_PIECE)) return;
    if (kd == K_PIECE) press(K_PIECE, items[i].arg);
    note_r = row_at(y); note_s = col_at(x);
    int note = kd == K_CELL && find(part, note_r, note_s, &t);
    draw();
    const Voce v[] = {{IC_COPIA, "Copia il pezzo", "Ctrl C", 1}, {IC_TAGLIA, "Taglia il pezzo", "Ctrl X", S->n > 1}, {IC_INCOLLA, "Incolla", "Ctrl V", appunti_c_e(COPIED) || appunti_c_e("EEERITc1")}, {IC_UGUALE, "Fanne uno uguale", "Ctrl D", 1}, {IC_TOGLI, "Togli la nota", "Canc", note}};
    int k = menu_destro(x, y, v, 5);
    if (k >= 0) doing(k);
}
static int at(int x, int y);
static int my_cards(int x, int y)
{
    int i = at(x, y);
    if (i < 0 || mode != EDIT || pop) return 0;
    Item t = items[i];
    switch (t.kind) {
    case K_BACK: return card_barra(t.r, "Indietro", NULL);
    case K_UNDO: return card_barra(t.r, "Annulla", NULL);
    case K_REDO: return card_barra(t.r, "Rifai", NULL);
    case K_NEW: if (kind != FREE) { aiuto_card(t.r, NULL, "Da capo", "Svuota tutto e ricomincia", NULL); return 1; } return card_barra(t.r, "Nuovo", "Una canzone nuova");
    case K_OPEN: return card_barra(t.r, "Apri", "Riprende una canzone salvata");
    case K_SAVE: return card_barra(t.r, "Salva", NULL);
    case K_VOICE: aiuto_card(t.r, NULL, INST[S->inst[t.arg]], part == t.arg ? "Clicca di nuovo per cambiarlo" : "Scrivi le note di questo strumento", NULL); return 1;
    case K_SLOW: case K_FAST: aiuto_card(t.r, NULL, t.kind == K_FAST ? "Più veloce" : "Più lenta", "La velocità della canzone", NULL); return 1;
    case K_BEAT: aiuto_card(t.r, NULL, "Ritmo", "La batteria, anche uno fatto da te", NULL); return 1;
    case K_ACC: aiuto_card(t.r, NULL, "Accompagnamento", "Come si suonano gli accordi", NULL); return 1;
    case K_CONCERT: aiuto_card(t.r, NULL, "Concerto", "La banda suona la tua canzone", NULL); return 1;
    case K_IDEA: aiuto_card(t.r, NULL, "Idea", "Inventa una melodia per te", NULL); return 1;
    case K_MAGIC: aiuto_card(t.r, NULL, "Accordi", "Trova quelli adatti alle tue note", NULL); return 1;
    case K_COPY: aiuto_card(t.r, NULL, "Uguale", "Un altro pezzo uguale a questo", "Ctrl D"); return 1;
    case K_WIPE: aiuto_card(t.r, NULL, "Svuota", "Toglie le note di questo pezzo", NULL); return 1;
    case K_CUT: aiuto_card(t.r, NULL, "Togli", "Toglie questo pezzo", NULL); return 1;
    case K_PLAY: aiuto_card(t.r, NULL, "Suona", kind == FILL ? "La melodia giusta" : "Tutta la canzone", "Spazio"); return 1;
    case K_LOOP: aiuto_card(t.r, NULL, "Ripeti", "Suona solo questo pezzo", NULL); return 1;
    case K_ADD: aiuto_card(t.r, NULL, "Un pezzo in più", "Lo mette dopo questo", NULL); return 1;
    }
    return 0;
}
static void typed(const char *t)
{
    char *w = focus == F_TITLE ? S->title : S->p[piece].words;
    size_t max = focus == F_TITLE ? sizeof S->title : sizeof S->p[0].words, n = strlen(w);
    int px = 0;
    if (!focus || n + strlen(t) >= max || (unsigned char)*t < 32) return;
    strcat(w, t);
    TTF_SizeUTF8(focus == F_TITLE ? f18 : f16, w, &px, NULL);
    if (px > (focus == F_TITLE ? 330 : 604)) { w[n] = 0; return; }
    changed(); look_mission();
}
static int key(SDL_KeyboardEvent *e)
{
    SDL_Keycode s = e->keysym.sym;
    if (kit_key(e)) return 1;
    int enter = !e->repeat && (s == SDLK_RETURN || s == SDLK_KP_ENTER), dx = (s == SDLK_RIGHT) - (s == SDLK_LEFT), dy = (s == SDLK_DOWN) - (s == SDLK_UP);
    if (d.what) return 1;
    if (focus) {
        char *w = focus == F_TITLE ? S->title : S->p[piece].words;
        size_t n = strlen(w);
        if (s == SDLK_BACKSPACE && n) { do n--; while (n && (w[n] & 0xC0) == 0x80); memset(w + n, 0, strlen(w + n)); changed(); }
        else if (s == SDLK_ESCAPE) leave_text();
        else if (enter || s == SDLK_TAB) { if (focus == F_WORDS && piece + 1 < S->n) { piece++; before(); need = 1; } else leave_text(); }
        return 1;
    }
    if (s == SDLK_ESCAPE) { if (e->repeat) return 1; if (pop) { pop = 0; need = 1; return 1; } return press(K_BACK, 0); }
    if (pop) { if (pop == P_WHY && (enter || s == SDLK_SPACE)) press(K_AWAY, 0); return 1; }
    if (mode == EDIT) {
        if (e->keysym.mod & KMOD_CTRL) {
            if (s == SDLK_z) press(e->keysym.mod & KMOD_SHIFT ? K_REDO : K_UNDO, 0);
            if (s == SDLK_y) press(K_REDO, 0);
            if (e->repeat) return 1;
            if (s == SDLK_s && kind == FREE) press(K_SAVE, 0);
            if (s == SDLK_n && kind == FREE) press(K_NEW, 0);
            if (s == SDLK_o && kind == FREE) press(K_OPEN, 0);
            if (s == SDLK_c || s == SDLK_x || s == SDLK_v || s == SDLK_d) doing(s == SDLK_c ? DO_COPY : s == SDLK_x ? DO_CUT : s == SDLK_v ? DO_PASTE : DO_MORE);
            return 1;
        }
        if (s == SDLK_SPACE && !e->repeat) return press(kind == FILL ? running && !heard.zero ? K_MINE : K_PLAY : running && loop ? K_LOOP : K_PLAY, 0);
        if ((s == SDLK_PAGEDOWN && piece + 1 < S->n) || (s == SDLK_PAGEUP && piece)) return press(K_PIECE, piece + (s == SDLK_PAGEDOWN ? 1 : -1));
        if (dx || dy) { if (cur_r < 0) { cur_r = 0; cur_s = 0; } else { cur_r = SDL_clamp(cur_r - dy, 0, NR - 1); cur_s = SDL_clamp(cur_s + dx, 0, NS - 1); } need = 1; }
        if (s == SDLK_DELETE && kind != FILL && !e->repeat) {
            if (cur_r >= 0) { note_r = cur_r; note_s = cur_s; } else if (hover >= 0 && hover < nitems && items[hover].kind == K_CELL) { note_r = NR - 1 - items[hover].arg / NS; note_s = items[hover].arg % NS; } else return 1;
            doing(DO_NOTE); return 1;
        }
        int t, on = cur_r >= 0 && find(part, cur_r, cur_s, &t);
        if (enter && cur_r < 0) return press(kind == FILL ? won ? K_GONEXT : K_CHECK : all_done ? K_GONEXT : K_PLAY, 0);
        if (enter) {
            if (kind == FILL) fill_note(cur_r, cur_s);
            else { before(); if (on) S->p[piece].len[part][cur_r][t] = 0; else { put_note(part, cur_r, cur_s, 1); if (!running) hear_note(cur_r, S->inst[part]); } changed(); look_mission(); }
        }
        if (on && kind != FILL && (s == SDLK_PLUS || s == SDLK_KP_PLUS || s == SDLK_MINUS || s == SDLK_KP_MINUS)) { before(); put_note(part, cur_r, t, S->p[piece].len[part][cur_r][t] + (s == SDLK_PLUS || s == SDLK_KP_PLUS ? 1 : -1)); changed(); look_mission(); }
        return 1;
    }
    if (mode == STAGE || mode == HOME) {
        int a = s >= SDLK_1 && s <= SDLK_4 ? (int[]){0, 2, 3, 1}[s - SDLK_1] : -1;                    /* as they stand, from the left */
        if (e->repeat) return 1;
        if (a >= 0) { int has = a == 0 ? count_all(&shown, 0) : a == 1 ? count_all(&shown, 1) : a == 2 ? any_chord(&shown) : shown.beat; if (has) press(K_PART, a); }
        if (s == SDLK_SPACE || (enter && mode == STAGE)) press(K_AGAIN, 0);
        else if (enter) press(K_INVENT, 0);
        return 1;
    }
    int n = mode == OPEN ? SDL_min(10, nworks - page * 10) : mode == FAMOUS ? NFAM : 6;
    if ((dx || dy) && n > 0) { cur_s = cur_s < 0 ? 0 : SDL_clamp(cur_s + dx + 2 * dy, 0, n - 1); need = 1; }
    if (enter && cur_s >= 0 && cur_s < n) return press(mode == MISSIONS ? K_MISSION : mode == LEVELS ? K_LEVEL : mode == FAMOUS ? K_SONG : K_FILE, mode == OPEN ? page * 10 + cur_s : mode == MISSIONS || mode == LEVELS ? liv * 6 + cur_s : cur_s);
    if ((mode == MISSIONS || mode == LEVELS) && (s == SDLK_PAGEDOWN || s == SDLK_PAGEUP || s == SDLK_TAB)) return press(K_TAB, (liv + (s == SDLK_PAGEUP ? NLIV - 1 : 1)) % NLIV);
    return 1;
}
static int at(int x, int y)
{
    for (int i = nitems - 1; i >= 0; i--) if (SDL_PointInRect(&(SDL_Point){x, y}, &items[i].r)) return i;
    return -1;
}
static SDL_Surface *dark_copy(SDL_Surface *s)   /* the same sign in dark, for light buttons */
{
    SDL_Surface *c = SDL_ConvertSurface(s, s->format, 0);
    for (int y = 0; c && y < c->h; y++) { Uint32 *o = (Uint32 *)((Uint8 *)c->pixels + y * c->pitch); for (int x = 0; x < c->w; x++) o[x] = (o[x] & 0xff000000) | ((o[x] >> 8 & 255) > 140 || !(o[x] >> 24) ? NIGHT : 0xffffff); }
    return c;
}
static SDL_Surface *flat(const char *n) { SDL_Surface *b = pic(n), *s = SDL_ConvertSurface(b, scr->format, 0); if (!s) exit(1); SDL_FreeSurface(b); SDL_SetSurfaceBlendMode(s, SDL_BLENDMODE_NONE); return s; }

/* ---------------------------------------------------------------- the "?" */
static void before_help(void) { if (mode == HOME && running) want_intro = 1; hush(); }
static void help_tips(void)
{
    if (d.what) return;
    if (pop) {
        if (pop == P_INST) aiuto_say("Ogni strumento ha il suo timbro, cioè il colore del suono. Provane due molto diversi: si distinguono meglio.");
        if (pop == P_BEAT) { aiuto_say("La batteria tiene il tempo di tutta la canzone."); aiuto_item(K_MYBEAT, -1, "Qui c’è la batteria fatta da te: i ritmi che hai creato e salvato con Ritmi."); }
        if (pop == P_ACC) aiuto_say("L’accompagnamento è il modo di suonare gli accordi sotto la melodia. Serve almeno un accordo per sentirlo.");
        if (pop == P_CHORD) aiuto_say("Un accordo è un gruppo di tre note suonate insieme. Quelli maggiori sono allegri, quelli minori più malinconici.");
        return;
    }
    switch (mode) {
    case HOME:
        aiuto_example("canzoni_es1 canzoni_es2", "Qui scrivi una melodia, scegli chi la suona e aggiungi parole, accordi e ritmo. Poi la suona una banda di animali.");
        aiuto_area(30, 180, 740, 218, "Volpe|suona la melodia\nOrso|suona gli accordi\nRana|suona la batteria\nConiglio|suona la seconda voce");
        aiuto_item(K_OTHER, -1, "Quando apri Canzoni la banda ti suona una canzone famosa. Qui ne ascolti un’altra.");
        aiuto_item(K_INVENT, -1, "La tua canzone, da zero o con qualche aiuto.");
        aiuto_item(K_FAMOUS, -1, "Melodie famose da ascoltare, aprire e cambiare.");
        aiuto_item(K_MISSIONS, -1, "Ogni sfida spiega un’idea dei compositori e te la fa provare.");
        aiuto_item(K_LEVELS, -1, "Mancano delle note a una melodia famosa: trovale a orecchio.");
        aiuto_item(K_OPEN, -1, "Le canzoni che hai salvato.");
        aiuto_key("Clic", "su un animale: smette di suonare, o ricomincia");
        aiuto_key("1 - 4", "lo stesso, con la tastiera");
        aiuto_key("Spazio", "fa suonare e ferma la banda");
        aiuto_key("Invio", "crea la tua canzone");
        aiuto_key("Esc", "esce da Canzoni");
        break;
    case EDIT:
        if (kind == FILL) {
            aiuto_first("completa");
            aiuto_say(BLIND(level) ? "Rimetti le note che mancano. Qui devi trovare anche il ritmo, cioè dove comincia ogni nota." : "Rimetti le note che mancano nella melodia.");
            aiuto_item(K_PLAY, -1, "Ascolta la melodia giusta, tutte le volte che vuoi.");
            aiuto_item(K_CELL, -1, BLIND(level) ? "Clicca una casella chiara per mettere una nota. Dura fino alla nota dopo." : "Ogni spazio chiaro aspetta una nota. Più in alto clicchi, più il suono è acuto.");
            aiuto_item(K_PIECE, -1, "La melodia è divisa in pezzi. Il punto di domanda dice dove manca qualcosa.");
            aiuto_item(K_MINE, -1, "Ascolta la tua versione e confrontala.");
            aiuto_item(K_CHECK, -1, "Controlla segna in rosso le note sbagliate. Al primo colpo vinci tre stelle.");
            aiuto_key("Clic", "mette una nota"); aiuto_key("Frecce", "scelgono una casella"); aiuto_key("Invio", "mette la nota, o controlla");
            aiuto_key("Spazio", "suona e ferma"); aiuto_key("Pag su, Pag giù", "cambiano pezzo"); aiuto_key("Ctrl + Z", "annulla"); aiuto_key("Esc", "torna alle melodie");
            break;
        }
        aiuto_first(kind == MISSION ? "sfida" : "editor");
        if (kind == MISSION) { aiuto_say(MIS[k.mission].why); aiuto_area(200, 4, 350, 56, "I tre obiettivi: ognuno vale una stella e si accende quando ci riesci."); }
        else aiuto_say("Scrivi una melodia, aggiungi accordi e ritmo, poi falla suonare alla banda.");
        aiuto_item(K_CELL, -1, "Clic|mette una nota, un altro clic la toglie\nBordo destro|trascinalo: la nota si allunga\nIn alto|i suoni acuti\nIn basso|i suoni gravi");
        if (kind == MISSION) aiuto_area(8, 62, 696, 38, "A sinistra i due strumenti: clicca di nuovo quello giallo per cambiarlo. Poi velocità, ritmo e accompagnamento.");
        else {
            aiuto_item(K_VOICE, -1, "Due strumenti, due melodie. Clicca di nuovo quello giallo per cambiarlo.");
            aiuto_area(280, 62, 424, 38, "Lumaca|più lenta\nConiglio|più veloce\nTamburo|il ritmo della batteria, anche uno fatto da te con Ritmi\nNota|come si suonano gli accordi, che scegli sotto la griglia");
        }
        aiuto_area(714, 62, 78, 168, "Concerto|porta la canzone sul palco\nIdea|inventa una melodia\nAccordi|trova quelli adatti alle tue note");
        aiuto_item(K_PIECE, -1, "La canzone è fatta di pezzi di due battute. Con + ne aggiungi, trascinandoli cambi l’ordine.");
        aiuto_item(K_PLAY, -1, "Suona tutta la canzone. Il pulsante accanto ripete solo questo pezzo. Premi Spazio per suonare e fermare.");
        if (kind == FREE) aiuto_item(K_SAVE, -1, "Ricordati di salvare: la canzone la ritrovi in Apri e in I miei lavori.");
        aiuto_key("Clic", "mette una nota; sulla nota, la toglie"); aiuto_key("Trascina", "la nota: la sposta. Il bordo destro: la allunga"); aiuto_key("Frecce", "scelgono una casella"); aiuto_key("Invio", "mette o toglie la nota");
        aiuto_key("+  e  -", "allungano e accorciano la nota scelta"); aiuto_key("Canc", "toglie la nota"); aiuto_key("Tasto destro", "apre il menu: copia, incolla, togli"); aiuto_key("Rotella", "cambia pezzo"); aiuto_key("Spazio", "suona e ferma");
        aiuto_key("Ctrl + C", "copia il pezzo"); aiuto_key("Ctrl + X", "taglia il pezzo"); aiuto_key("Ctrl + V", "incolla il pezzo, anche in un’altra canzone"); aiuto_key("Ctrl + D", "fa un pezzo uguale");
        aiuto_key("Ctrl + Z", "annulla"); aiuto_key("Ctrl + Y", "rifà");
        if (kind == FREE) { aiuto_key("Ctrl + S", "salva"); aiuto_key("Ctrl + N", "canzone nuova"); aiuto_key("Ctrl + O", "apre una canzone"); }
        aiuto_key("Esc", kind == FREE ? "chiude la canzone" : "torna alle sfide");
        break;
    case STAGE:
        if (only_play) aiuto_first("ascolta");
        aiuto_say("La banda suona la canzone. Le parole si illuminano quando è il momento di cantarle.");
        aiuto_area(30, 180, 176, 205, "La volpe suona la melodia. Chi non ha una parte dorme.");
        aiuto_area(218, 164, 366, 205, "L’orso suona gli accordi, la rana la batteria. Clicca un animale per farlo smettere: senti che cosa cambia.");
        aiuto_area(600, 180, 172, 205, "Il coniglio suona il secondo strumento.");
        aiuto_item(K_CHANGE, -1, "Con Cambia la canzone diventa tua: puoi modificare tutto.");
        aiuto_key("Clic", "su un animale: smette di suonare, o ricomincia"); aiuto_key("1 - 4", "lo stesso, con la tastiera"); aiuto_key("Spazio", "suona e ferma");
        if (only_play) aiuto_key("Esc", "torna a I miei lavori");
        break;
    case MISSIONS:
        aiuto_say("Ogni sfida ti fa usare un’idea dei compositori: la spiega e ti dà tre obiettivi.");
        aiuto_item(K_TAB, -1, "Quattro livelli, tutti aperti: comincia da quello che vuoi.");
        aiuto_item(K_MISSION, -1, "Un obiettivo raggiunto vale una stella.");
        break;
    case LEVELS:
        aiuto_say("Ascolta una melodia famosa e rimetti le note che mancano: è un allenamento per l’orecchio.");
        aiuto_item(K_TAB, -1, "Quattro livelli, tutti aperti. In Esperto devi trovare anche il ritmo.");
        aiuto_item(K_LEVEL, -1, "Senza errori vinci tre stelle. Una battuta è un gruppo di quattro tempi.");
        break;
    case FAMOUS:
        aiuto_say("Melodie di tanti paesi e di grandi compositori. Clicca una canzone per ascoltarla.");
        aiuto_item(K_SONG, 4, "Fra Martino è un canone: il secondo strumento insegue il primo.");
        aiuto_item(K_SONG, 15, "Anche questo è un canone. I suoi accordi si ripetono sempre uguali.");
        break;
    default:
        aiuto_say(nworks ? "Clicca una canzone per continuarla." : "Qui troverai le canzoni che salvi.");
    }
}

#ifdef TEST
#include "test.h"
#else
int main(int argc, char **argv)
{
    char n[40];
    static Song given;
    only_play = argc > 1;
    if (only_play) setenv("EEE_NOTOUR", "1", 1);
    kit_start("Canzoni");
    aiuto_tell = help_tips; aiuto_cards = my_cards; aiuto_before = before_help;
    f13 = font("Rubik-Medium", 13);
    plain = flat("bg_plain"); stage_bg = flat("canzoni_palco");
    home[0] = pic("b_esci"); home[1] = pic("b_esci_f"); back[0] = pic("b_indietro"); back[1] = pic("b_indietro_f");
    b_new[0] = pic("b_nuovo"); b_new[1] = pic("b_nuovo_f"); b_open[0] = pic("b_apri"); b_open[1] = pic("b_apri_f"); b_save[0] = pic("b_salva"); b_save[1] = pic("b_salva_f");
    undo_b[0] = pic("b_annulla"); undo_b[1] = pic("b_annulla_f"); redo_b[0] = pic("b_rifai"); redo_b[1] = pic("b_rifai_f");
    star[0] = pic("sistema_stella0"); star[1] = pic("sistema_stella1");
    for (int i = 0; i < NICON; i++) { snprintf(n, sizeof n, "canzoni_i_%s", ICON[i]); ico[i] = pic(n); idark[i] = dark_copy(ico[i]); }
    for (int i = 0; i < NINST; i++) { snprintf(n, sizeof n, "canzoni_s_%s", IPIC[i]); inst_big[i] = pic(n); inst_i[i] = smaller(inst_big[i], 28, 28); snprintf(n, sizeof n, "canzoni_g_%s", IPIC[i]); if (i != 7) inst_st[i] = pic(n); }
    for (int i = 0; i < 4; i++) for (int j = 0; j < 3; j++) { snprintf(n, sizeof n, "canzoni_a%d%d", i, j); animal[i][j] = pic(n); }
    bass = pic("canzoni_basso"); drums = pic("canzoni_batteria"); notepic = pic("canzoni_nota");
    if (only_play) {
        const char *b = nome_dato(argv[1]);
        if (!is_song(b) || !work_data(b, &given, sizeof given, MARK) || !good(&given)) { fprintf(stderr, "canzoni: cannot open this song\n"); return 2; }
        if (!*given.title) { char t[300]; snprintf(t, sizeof t, "%s", b); nome_corto(t); snprintf(given.title, sizeof given.title, "%s", t); if (!utf_ok(given.title, sizeof given.title)) *given.title = 0; }
    } else load();
    srand((unsigned)time(NULL));
    cur_s = -1;
    intro = first_time ? 4 : rand() % NFAM;                                     /* the first time Fra Martino, that has all four parts */
    go_home();
    if (only_play) { on_stage(&given, HOME); cur_s = -1; }
    else if (k.dirty && !empty(&k.s)) { edit(FREE, &k.s); say("Ecco la canzone che avevi lasciato"); } else { blank(&k.s); *k.file = 0; k.dirty = 0; want_intro = 1; }
    printf("canzoni ready after %u ms\n", SDL_GetTicks()); fflush(stdout);
    SDL_StartTextInput();
    for (int run = 1; run; ) {
        SDL_Event ev;
        int playing = running;
        if (need) draw();
        if (SDL_WaitEventTimeout(&ev, playing ? mode == STAGE || mode == HOME ? 40 : 12 : want_intro ? 100 : focus ? 250 : toast_end ? 100 : 500)) do switch (ev.type) {
            case SDL_QUIT: run = 0; break;
            case SDL_WINDOWEVENT: need = 1; break;
            case SDL_KEYDOWN: run = key(&ev.key) && run; break;
            case SDL_TEXTINPUT: if (focus && !(SDL_GetModState() & KMOD_CTRL)) typed(ev.text.text); break;
            case SDL_MOUSEMOTION: {
                if (d.what) { if (ev.motion.state & SDL_BUTTON_LMASK) grid_drag(ev.motion.x, ev.motion.y); else grid_up(ev.motion.x); break; }
                int h = at(ev.motion.x, ev.motion.y);
                if (cur_r >= 0) { cur_r = -1; need = 1; }
                if (h != hover) { hover = h; need = 1; }
                break; }
            case SDL_MOUSEBUTTONDOWN: {
                if (ev.button.button == SDL_BUTTON_RIGHT && !d.what) { right_button(ev.button.x, ev.button.y, at(ev.button.x, ev.button.y)); break; }
                if (ev.button.button != SDL_BUTTON_LEFT || d.what) break;
                if (need) draw();               /* so that the buttons are where they are seen */
                int i = at(ev.button.x, ev.button.y);
                if (i < 0) { leave_text(); break; }
                Item it = items[i];
                if (it.kind == K_CELL) { leave_text(); toast_end = 0; need = 1; grid_down(ev.button.x, ev.button.y); d.from = d.r * NS + d.s; }
                else { if (it.kind == K_PIECE && kind != FILL) d = (typeof(d)){.what = D_PIECE, .from = it.arg, .x = ev.button.x, .y = ev.button.y}; run = press(it.kind, it.arg) && run; }
                break; }
            case SDL_MOUSEWHEEL: {
                int w = ev.wheel.y > 0 ? -1 : 1;
                if (!ev.wheel.y || d.what || pop || focus) break;
                if (mode == EDIT && piece + w >= 0 && piece + w < S->n) press(K_PIECE, piece + w);
                if (mode == OPEN && page + w >= 0 && (page + w) * 10 < nworks) { page += w; need = 1; }
                if ((mode == MISSIONS || mode == LEVELS) && liv + w >= 0 && liv + w < NLIV) press(K_TAB, liv + w);
                break; }
            case SDL_MOUSEBUTTONUP: if (ev.button.button == SDL_BUTTON_LEFT && d.what) grid_up(ev.button.x); break;
        } while (run && SDL_PollEvent(&ev));
        silent_clock();
        if (want_intro && mode == HOME && SDL_GetTicks() > 500) { want_intro = 0; play_intro(); }
        if (toast_end && SDL_TICKS_PASSED(SDL_GetTicks(), toast_end)) { toast_end = 0; need = 1; }
        static Uint32 kept_at, blink;           /* if the battery dies, only some seconds are lost */
        if (unsaved && SDL_GetTicks() - kept_at > 8000) { kept_at = SDL_GetTicks(); store(); }
        if (focus && SDL_GetTicks() / 500 != blink) { blink = SDL_GetTicks() / 500; need = 1; }
        lock(); int e = ended; ended = 0; unlock();
        if (e) need = 1;
        if (mode == STAGE || mode == HOME) { static Uint32 till; if (running) till = SDL_GetTicks() + 1600; if (!SDL_TICKS_PASSED(SDL_GetTicks(), till)) need = 1; }
        else if (mode == EDIT && !need && !pop) {
            int t = tick, p = running && t >= 0 ? t / 32 : -1;
            if (p >= 0 && !loop && p != piece && p < S->n && !d.what && !focus) { piece = p; need = 1; }     /* the page turns with the song */
            else if (p != piece) p = -1;
            int now = p >= 0 ? t % 32 / 2 : -1;
            if (!need && now != lit && !toast_end) draw_step(now); else if (now != lit) need = 1;
        }
        if (need && !d.what) { int x, y; draw(); SDL_GetMouseState(&x, &y); int h = at(x, y); if (h != hover) { hover = h; need = 1; } }
    }
    hush();
    store();
    if (played > 0) printf("sound: %.0f s, %.1f%% of the time, %d late\n", played, 100 * busy / played, late);
    return 0;
}
#endif
