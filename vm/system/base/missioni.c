/* Missioni: three small missions a day and an album of stickers (planet-free: its button is on the home screen).
   A mission says "finish something" in one of our programs; the programs report it through premi.h. Every mission gives an envelope with a sticker,
   and all three give one more. Skipping a day costs nothing. A mission card starts its program in our place (exec), so the launcher sees one program.
   Kept in ~/.missioni. Self-test: "missioni check". */
#include <strings.h>
#include "kit.h"
#include "suoni.h"
#include "premi.h"

enum { DAY, REVEAL, ALBUM, STICKER, LETTER };
enum { K_BACK, K_GO, K_CHANGE, K_OPEN, K_ALBUM, K_PAGE, K_STICK, K_DAY, K_BOOK, K_RIPASSO, K_LETTER, K_OTHER, K_START };
#define NPAGE 8                                 /* two albums of four pages; the second comes when the first is full */
#define BOOK 40
#define ON_PAGE 10
#define NSTICK (NPAGE * ON_PAGE)
typedef struct { SDL_Rect r; int kind, arg; } Item;
/* group: 0 make something, 1 learn, 2 play. The three missions of a day come from the three groups. icon is also the name the parents hide it by. */
/* hard: a harder one for who has already done some (premi.h: fatto_bene); ideas: what to make, another one each day */
typedef struct { const char *icon, *app, *name, *what; int group; const char *hard; const char *const *ideas; } Task;
#define IDEAS 10
static const char *const I_DISEGNO[IDEAS + 1] = {"Disegna una città sott’acqua", "Disegna la tua stanza vista dall’alto", "Inventa un animale fatto da due animali", "Disegna una mappa del tesoro", "Disegna una macchina che ancora non esiste", "Fai un ritratto di qualcuno che conosci", "Disegna solo con forme geometriche", "Disegna la copertina del tuo libro preferito", "Disegna un paesaggio di notte", "Inventa la bandiera di un Paese che non c’è"};
static const char *const I_CARTONI[IDEAS + 1] = {"Fai rimbalzare una palla: in basso va più veloce", "Fai un film con una sorpresa alla fine", "Racconta un viaggio nello spazio", "Fai crescere un fiore da un seme", "Fai incontrare due personaggi", "Fai un film che ricomincia da capo senza che si veda", "Fai arrivare una tempesta", "Racconta una barzelletta senza parole"};
static const char *const I_CASA[IDEAS + 1] = {"Costruisci una scuola con due aule", "Costruisci una casa per sei persone", "Costruisci un castello con il fossato", "Costruisci una casa a due piani con il balcone", "Costruisci una casa di soli 40 quadretti", "Costruisci un bar con il giardino", "Costruisci la casa dei tuoi sogni", "Costruisci un castello con quattro porte"};
static const char *const I_FUMETTI[IDEAS + 1] = {"Racconta una storia in tre vignette", "Fai un fumetto con un finale a sorpresa", "Racconta la tua giornata, ma nello spazio", "Fai un fumetto senza parole", "Racconta di un robot che impara a ridere", "Fai parlare un oggetto di casa", "Racconta un mistero da risolvere", "Fai incontrare un pirata e un astronauta"};
static const char *const I_CANZONI[IDEAS + 1] = {"Fai una canzone allegra e veloce", "Fai una canzone triste e lenta", "Fai una canzone per un videogioco", "Fai una canzone che usa solo cinque note", "Fai una canzone per un film dell’orrore", "Fai una ninna nanna", "Fai una canzone con una parte che ritorna", "Fai la sigla di un programma"};
static const char *const I_MATTONCINI[IDEAS + 1] = {"Costruisci un ponte", "Costruisci un animale", "Costruisci una torre altissima", "Costruisci un veicolo mai visto", "Costruisci una casetta con il tetto", "Costruisci la lettera del tuo nome", "Costruisci qualcosa di simmetrico", "Costruisci un robot"};
static const char *const I_SCRIVI[IDEAS + 1] = {"Scrivi una lettera ai nonni", "Racconta il tuo sogno più strano", "Scrivi una storia che comincia con «Quella notte…»", "Scrivi le regole di un gioco inventato", "Scrivi una ricetta magica", "Racconta la giornata del tuo animale", "Scrivi una filastrocca con quattro rime", "Scrivi una notizia da giornale", "Descrivi un amico senza dire il nome", "Scrivi una storia e mettici un tuo disegno", NULL};
static const Task TASK[] = {
    {"disegno", "disegno", "Disegno", "Fai un disegno e salvalo", 0, NULL, I_DISEGNO},
    {"mattoncini", "mattoncini", "Mattoncini", "Finisci un modello o salva una costruzione", 0, NULL, I_MATTONCINI},
    {"cartoni", "cartoni", "Cartoni animati", "Crea un film e salvalo", 0, NULL, I_CARTONI},
    {"casa", "architetto", "Architetto", "Costruisci qualcosa e salva", 0, NULL, I_CASA},
    {"fumetti", "fumetti", "Fumetti", "Fai un fumetto e salvalo", 0, NULL, I_FUMETTI},
    {"scrivi", "scrivi", "Scrivi", "Scrivi qualcosa e salvalo", 0, NULL, I_SCRIVI},
    {"storia", "storia", "Crea una storia", "Arriva in fondo a una storia e sfoglia il libro", 0, "Fai un libro con testo, scene e musica", NULL},
    {"diario", "diario", "Il mio diario", "Scrivi la pagina di oggi e scegli una faccia", 0, NULL, NULL},
    {"tastiera", "tastiera", "Tastiera", "Suona una canzone fino in fondo", 0, NULL, NULL},
    {"canzoni", "canzoni", "Canzoni", "Salva una canzone o completa una melodia", 0, NULL, I_CANZONI},
    {"ritmi", "ritmi", "Ritmi", "Risolvi una sfida o salva un ritmo", 0, "Vinci tre stelle in una sfida", NULL},
    {"meteoriti", "meteoriti", "Meteoriti", "Supera la prima ondata", 1, "Supera la prima ondata in Difficile o in Esperto", NULL},
    {"tabelline", "tabelline", "Tabelline", "Arriva alla fine di una gara", 1, "Arriva tra i primi tre in Difficile o in Esperto", NULL},
    {"geometria", "geometria", "Geometria", "Finisci una partita", 1, "Vinci due stelle in Difficile o in Esperto", NULL},
    {"robot", "robot", "Robot", "Porta a termine una sfida", 1, "Risolvi una sfida dalla 11 in poi", NULL},
    {"pizzeria", "pizzeria", "Pizzeria", "Finisci un giorno di lavoro", 1, "Vinci tre stelle dal giorno 6 in poi", NULL},
    {"mercato", "mercato", "Mercato", "Finisci un giro in un posto", 1, "Vinci due stelle in Difficile o in Esperto", NULL},
    {"sistema", "sistema", "Sistema solare", "Scopri un segreto dello spazio", 1, "Vinci tre stelle in un gioco", NULL},
    {"corpo", "corpo", "Corpo umano", "Scopri tre segreti del corpo", 1, "Vinci tre stelle in un gioco", NULL},
    {"animali", "animali", "Animali", "Scopri un animale o finisci un gioco", 1, "Vinci due stelle in Difficile o in Esperto", NULL},
    {"circuiti", "circuiti", "Circuiti", "Risolvi una sfida", 1, "Risolvi una sfida dalla 7 in poi", NULL},
    {"italia", "italia", "Italia", "Finisci un gioco con la mappa", 1, "Vinci tre stelle in un gioco", NULL},
    {"mondo", "mondo", "Mondo", "Finisci un gioco con la mappa", 1, "Vinci due stelle in Medio o in Difficile", NULL},
    {"bandiere", "bandiere", "Bandiere", "Finisci una partita o inventa una bandiera", 1, "Vinci due stelle in Difficile o in Esperto", NULL},
    {"letture", "letture", "Letture", "Leggi una storia fino in fondo", 1, "Finisci una lettura Difficile o Esperto con due stelle", NULL},
    {"computer", "computer", "Il computer", "Finisci una lezione", 1, NULL, NULL},
    {"scacchi", "scacchi", "Scacchi", "Fai una lezione o un problema", 2, "Risolvi da solo un matto in 2, o batti Zeta, Orion o Nova", NULL},
    {"sudoku", "sudoku", "Sudoku", "Completa uno schema", 2, "6 × 6 o 9 × 9 in Difficile o in Esperto, con meno di 6 aiuti", NULL},
    {"memoria", "memoria", "Memoria", "Finisci una partita", 2, "Finisci una partita difficile, o ricorda 8 luci", NULL},
    {"labirinto", "labirinto", "Labirinto", "Arriva al razzo", 2, "Arriva al razzo nel buio o tra i robot", NULL},
    {"parole", "parole", "Parole", "Finisci una partita", 2, "Vinci in Difficile o in Esperto", NULL},
};
#define NTASK ((int)SDL_arraysize(TASK))
static const char *PAGE[NPAGE] = {"Spazio", "Natura", "Personaggi", "Tesori", "Mare", "Terra", "Invenzioni", "Cibi"};
/* round pictures cut from the maps of Sistema solare have no picture of their own size: "@4" is a ball made from sistema_t4 */
static const struct { const char *art, *name, *fact; } STICK[NSTICK] = {
    {"s_sole", "Sole", "È una stella! Dentro ci starebbe più di un milione di Terre."},
    {"@13", "Luna", "Lassù non c’è vento: le impronte degli astronauti ci sono ancora."},
    {"@4", "Marte", "È rosso perché la sua polvere contiene ruggine."},
    {"@5", "Giove", "È il pianeta più grande: è largo come 11 Terre in fila."},
    {"s_pianeta", "Pianeta con gli anelli", "Gli anelli di Saturno sono fatti di pezzi di ghiaccio e di roccia."},
    {"@3", "Terra", "Quasi tre quarti della sua superficie sono coperti d’acqua."},
    {"cartoni_p_razzo0", "Razzo", "Per girare attorno alla Terra deve volare a circa 28.000 chilometri all’ora."},
    {"fumetti_p_astronauta0", "Astronauta", "Nello spazio la schiena si allunga: si torna a casa più alti di qualche centimetro!"},
    {"cartoni_p_ufo0", "UFO", "Sono tre parole inglesi. Vogliono dire: oggetto volante non identificato."},
    {"s_stella", "Stella", "La nostra galassia, la Via Lattea, ha più di cento miliardi di stelle."},

    {"cartoni_p_cane0", "Cane", "Ogni cane ha un’impronta del naso diversa, come le nostre dita."},
    {"s_gatto", "Gatto", "È un gran dormiglione: dorme anche più di 12 ore al giorno."},
    {"cartoni_p_pesce0", "Pesce pagliaccio", "Vive tra i tentacoli dell’anemone, che pungono gli altri pesci ma non lui."},
    {"cartoni_p_uccello0", "Uccello", "Molte delle sue ossa sono vuote dentro: così è leggero e vola meglio."},
    {"cartoni_p_farfalla0", "Farfalla", "Sente i sapori con le zampe!"},
    {"cartoni_p_dino0", "Dinosauro", "Gli uccelli di oggi discendono dai dinosauri."},
    {"pizzeria_c7_0", "Polpo", "Ha otto braccia, tre cuori e il sangue blu."},
    {"s_fiore", "Fiore", "Con i colori e il profumo chiama le api, che portano il suo polline ad altri fiori."},
    {"s_albero", "Albero", "Nel tronco c’è un cerchio per ogni anno: contandoli si scopre la sua età."},
    {"pizzeria_o_pianta", "Pianta", "Con la luce del Sole le sue foglie fabbricano lo zucchero che la nutre."},

    {"fumetti_p_pirata0", "Pirata", "La bandiera dei pirati si chiama Jolly Roger: spesso aveva un teschio."},
    {"fumetti_p_maga0", "Maga", "La parola abracadabra è antica: ha più di 1.700 anni."},
    {"fumetti_p_eroina1", "Supereroina", "Il primo fumetto di Superman uscì nel 1938."},
    {"fumetti_p_drago0", "Drago", "Nelle storie europee sputa fuoco. In Cina, invece, porta pioggia e fortuna."},
    {"cartoni_p_fantasma0", "Fantasma", "In un videogioco famoso del 1980, Pac-Man, i fantasmi sono quattro."},
    {"fumetti_p_alieno0", "Alieno", "Nessuno ha ancora trovato vita su altri pianeti, ma gli scienziati la cercano."},
    {"fumetti_p_nonna0", "Nonna", "La nonna della tua nonna è la tua trisavola."},
    {"cartoni_p_robot0", "Robot", "La parola viene dalla lingua ceca: voleva dire lavoro faticoso."},
    {"pizzeria_cuoco", "Pizzaiolo", "L’arte dei pizzaioli di Napoli è patrimonio dell’umanità."},
    {"scacchi_robot3_1", "Nova", "Nel 1997 un computer vinse una sfida contro il campione del mondo di scacchi."},

    {"s_corona", "Corona", "L’ultimo re d’Italia regnò poco più di un mese: lo chiamarono re di maggio."},
    {"fumetti_o_forziere", "Forziere", "L’oro pesa tantissimo: un chilo è un cubetto di meno di 4 centimetri."},
    {"fumetti_o_chiave", "Chiave", "Nell’antico Egitto c’erano già serrature e chiavi, ma di legno."},
    {"fumetti_o_gelato", "Gelato", "È pieno d’aria: senza, sarebbe un blocco duro come il ghiaccio."},
    {"fumetti_o_torta", "Torta", "È il lievito che la gonfia: dentro si formano tante bollicine."},
    {"pizzeria_pizza1", "Pizza", "La margherita ha i colori della bandiera: pomodoro, mozzarella e basilico."},
    {"tabelline_coppona1", "Coppa", "La Coppa del Mondo di calcio è d’oro e pesa circa 6 chili."},
    {"cartoni_p_auto0", "Automobile", "Una delle prime auto a benzina, nel 1886, aveva solo tre ruote."},
    {"pizzeria_o_jukebox", "Jukebox", "Si metteva una moneta, si sceglieva una canzone e tutti la ascoltavano."},
    {"fumetti_o_libro", "Libro", "Per secoli i libri si copiavano a mano, una lettera alla volta."},

    {"animali_g_balena", "Balenottera azzurra", "È l’animale più grande mai esistito: solo il suo cuore pesa circa 180 chili."},
    {"animali_g_delfino", "Delfino", "Dorme con metà del cervello alla volta: l’altra metà resta sveglia."},
    {"animali_g_squalo", "Squalo bianco", "I denti che perde gli ricrescono: ne cambia migliaia in tutta la vita."},
    {"animali_g_orca", "Orca", "Non è una balena: è il delfino più grande del mondo."},
    {"animali_g_tricheco", "Tricheco", "Le zanne arrivano a un metro: le usa anche per salire sul ghiaccio."},
    {"animali_g_pinguino", "Pinguino imperatore", "Il papà tiene l’uovo sulle zampe per circa due mesi, senza mangiare."},
    {"animali_g_tartaruga", "Tartaruga marina", "Torna a fare le uova vicino alla spiaggia dove è nata."},
    {"animali_g_narvalo", "Narvalo", "Il suo corno è un dente: può superare i due metri."},
    {"animali_g_focaleopardo", "Foca leopardo", "Caccia i pinguini, ma mangia anche gamberetti piccolissimi."},
    {"animali_g_orsopolare", "Orso polare", "Sotto il pelo bianco la sua pelle è nera."},

    {"animali_g_leone", "Leone", "Il suo ruggito si sente fino a 8 chilometri di distanza."},
    {"animali_g_giraffa", "Giraffa", "Nel collo ha sette ossa, proprio come te."},
    {"animali_g_elefante", "Elefante africano", "La proboscide non ha ossa: è fatta quasi tutta di muscoli."},
    {"animali_g_zebra", "Zebra", "Non esistono due zebre con le strisce uguali."},
    {"animali_g_gufo", "Gufo reale", "Non può muovere gli occhi: per guardarsi intorno gira la testa."},
    {"animali_g_volpe", "Volpe", "D’inverno sente i topolini che si muovono sotto la neve."},
    {"animali_g_riccio", "Riccio", "Ha migliaia di aculei: quando ha paura si chiude a palla."},
    {"animali_g_bradipo", "Bradipo", "Scende dal suo albero circa una volta alla settimana, per fare la cacca."},
    {"animali_g_tirannosauro", "Tirannosauro", "I suoi denti più grandi erano lunghi come banane."},
    {"animali_g_stegosauro", "Stegosauro", "Era lungo circa 9 metri, ma aveva un cervello piccolissimo."},

    {"adesivo_chitarra", "Chitarra", "Di solito ha sei corde: la più spessa suona la nota più bassa."},
    {"adesivo_violino", "Violino", "L’archetto è fatto con i crini di cavallo: fanno vibrare le corde."},
    {"adesivo_tromba", "Tromba", "Ha solo tre pistoni: il resto lo fanno le labbra di chi suona."},
    {"adesivo_flauto", "Flauto", "Uno dei più antichi mai trovati ha circa 40.000 anni: è fatto di osso."},
    {"adesivo_piano", "Pianoforte", "Ha 88 tasti. Lo inventò un italiano, Bartolomeo Cristofori, intorno al 1700."},
    {"adesivo_xilofono", "Xilofono", "Il nome viene dal greco e vuol dire: suono del legno."},
    {"adesivo_carillon", "Carillon", "Dentro gira un cilindro pieno di puntine, che pizzicano un pettine di metallo."},
    {"fumetti_o_telefono", "Telefono", "L’italiano Antonio Meucci ne costruì uno più di 160 anni fa."},
    {"fumetti_o_lampadina", "Lampadina", "Nelle prime lampadine brillava un filo sottile di carbone."},
    {"mercato_orologio", "Orologio", "Nell’antico Egitto l’ora si leggeva guardando un’ombra: era la meridiana."},

    {"adesivo_pane", "Pane", "Gli Egizi lo facevano lievitare già più di 3.000 anni fa."},
    {"adesivo_formaggio", "Formaggio", "Per un chilo di parmigiano servono circa 14 litri di latte."},
    {"adesivo_latte", "Latte", "È il primo cibo di tutti i mammiferi, anche delle balene."},
    {"adesivo_miele", "Miele", "Per farne un chilo le api visitano milioni di fiori."},
    {"adesivo_mele", "Mele", "Galleggiano! Circa un quarto di una mela è aria."},
    {"adesivo_banane", "Banane", "Quelle selvatiche hanno grossi semi: nelle nostre restano solo puntini neri."},
    {"adesivo_pomodori", "Pomodori", "Vengono dall’America: in Italia sono arrivati nel Cinquecento."},
    {"adesivo_uova", "Uova", "Il guscio ha migliaia di forellini: da lì passa l’aria per il pulcino."},
    {"adesivo_carote", "Carote", "Un tempo erano quasi tutte viola o gialle."},
    {"adesivo_biscotti", "Biscotti", "Il nome vuol dire: cotto due volte."},
};
static const SDL_Color YELLOW = {255, 212, 92, 255};

static SDL_Surface *plain, *home[2], *back[2], *big, *small[NSTICK], *moon[3], *sfida_moon;
static Item items[48];
static int nitems, hover = -1, mode, page, shown = -1, fresh, new_book;
static Uint32 pop_at;
static Premi s;
static char all[720];
static Sfida sfide[S_MAX];                      /* the challenges that the parents sent from the phone (ripasso.h) */
static int nsfide, sfida = -1, due;             /* sfida: the one on the page; due: questions for the Ripasso */

/* ---------------------------------------------------------------- shapes */
static Uint32 *row(SDL_Surface *d, int y) { return (Uint32 *)((Uint8 *)d->pixels + y * d->pitch); }
static void rbox(int x, int y, int w, int h, int r, Uint32 c)
{
    r = SDL_min(r, SDL_min(w, h) / 2);
    if (w < 2 || h < 2) return;
    for (int v = 0; v < h; v++) {
        double dy = v < r ? r - v - .5 : v >= h - r ? v - (h - r) + .5 : 0, in = dy > 0 ? r - sqrt(SDL_max(0, r * r - dy * dy)) : 0;
        int a = (int)in, cov = (int)((1 - (in - a)) * 255);
        if (y + v < 0 || y + v >= H) continue;
        Uint32 *o = row(scr, y + v);
        if (in > 0) { o[x + a] = mix(o[x + a], c, cov); o[x + w - 1 - a] = mix(o[x + w - 1 - a], c, cov); a++; }
        if (w > 2 * a) box(scr, (SDL_Rect){x + a, y + v, w - 2 * a, 1}, c);
    }
}
static void line(double x0, double y0, double x1, double y1, double r, Uint32 c)
{
    int n = SDL_max(1, (int)(hypot(x1 - x0, y1 - y0) / SDL_max(1, r * .6)));
    for (int i = 0; i <= n; i++) disc(scr, x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n, r, c);
}
static void tick(int x, int y, double k, Uint32 c) { line(x - 9 * k, y, x - 3 * k, y + 7 * k, 2.4 * k, c); line(x - 3 * k, y + 7 * k, x + 10 * k, y - 8 * k, 2.4 * k, c); }
static void envelope(int x, int y, int w, int h)
{
    rbox(x, y, w, h, 6, 0xffffff);
    line(x + 4, y + 5, x + w / 2.0, y + h * .58, w / 40.0, 0xb9a2ff);
    line(x + w - 5, y + 5, x + w / 2.0, y + h * .58, w / 40.0, 0xb9a2ff);
    disc(scr, x + w / 2.0, y + h * .58, h * .16, 0xff7a59);
}
static void add(int kind, int arg, SDL_Rect r) { if (nitems < (int)SDL_arraysize(items)) items[nitems++] = (Item){r, kind, arg}; }
static int is_hover(void) { return hover == nitems; }
static void pill(int x, int y, int w, int h, const char *t, int kind, int arg, Uint32 bg_c, SDL_Color fg)
{
    TTF_Font *f = h > 40 ? f18 : f16;
    if (is_hover()) { rbox(x - 6, y - 6, w + 12, h + 12, h / 2 + 6, bg_c == SUN ? 0xffffff : SUN); rbox(x - 3, y - 3, w + 6, h + 6, h / 2 + 3, NIGHT); }
    rbox(x, y, w, h, h / 2, bg_c);
    text(f, t, x + w / 2, y + (h - TTF_FontHeight(f)) / 2, fg, 1, w - 16);
    add(kind, arg, (SDL_Rect){x, y, w, h});
}
static int para(TTF_Font *f, const char *t, int cx, int y, int w, int lh, SDL_Color c)     /* centred lines; returns the end */
{
    char l[300] = "", trial[620];
    int tw;
    while (*t) {
        int n = (int)strcspn(t, " ");
        snprintf(trial, sizeof trial, "%s%s%.*s", l, *l ? " " : "", n, t);
        TTF_SizeUTF8(f, trial, &tw, NULL);
        if (tw > w && *l) { text(f, l, cx, y, c, 1, 0); y += lh; *l = 0; continue; }
        if (tw > w) {                           /* one word longer than the line: as much of it as fits */
            do do n--; while (n > 1 && ((unsigned char)t[n] & 0xC0) == 0x80); while (n > 1 && (snprintf(trial, sizeof trial, "%.*s", n, t), TTF_SizeUTF8(f, trial, &tw, NULL), tw > w));
            text(f, trial, cx, y, c, 1, 0); y += lh; t += n; continue;
        }
        snprintf(l, sizeof l, "%.299s", trial);
        t += n; while (*t == ' ') t++;
    }
    text(f, l, cx, y, c, 1, 0);
    return y + lh;
}
static void header(const char *t, int inside)
{
    put((inside ? back : home)[is_hover()], scr, 12, 2);
    add(K_BACK, 0, (SDL_Rect){20, 10, 118, 44});
    text(f28, t, 204, 14, WHITE, 0, 370);
}

/* ---------------------------------------------------------------- stickers */
/* the picture without its empty edges */
static SDL_Surface *trim(SDL_Surface *p)
{
    int x0 = p->w, x1 = -1, y0 = p->h, y1 = -1;
    for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (row(p, y)[x] >> 24 > 40) { x0 = SDL_min(x0, x); x1 = SDL_max(x1, x); y0 = SDL_min(y0, y); y1 = SDL_max(y1, y); }
    if (x1 < 0) return p;
    SDL_Surface *d = SDL_CreateRGBSurfaceWithFormat(0, x1 - x0 + 1, y1 - y0 + 1, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!d) return p;
    SDL_SetSurfaceBlendMode(p, SDL_BLENDMODE_NONE);
    SDL_BlitSurface(p, &(SDL_Rect){x0, y0, d->w, d->h}, d, NULL);
    SDL_FreeSurface(p);
    return d;
}
static SDL_Surface *ball(const char *map)                   /* a planet seen from space, from its flat map */
{
    char n[40];
    int q = 200;
    snprintf(n, sizeof n, "sistema_t%s", map);
    SDL_Surface *m = pic(n), *d = SDL_CreateRGBSurfaceWithFormat(0, q, q, 32, SDL_PIXELFORMAT_ARGB8888);
    for (int y = 0; d && y < q; y++) for (int x = 0; x < q; x++) {
        double u = (x + .5 - q / 2.0) / (q / 2.0 - 1), v = (y + .5 - q / 2.0) / (q / 2.0 - 1), r2 = u * u + v * v, a = (1 - sqrt(r2)) * (q / 2.0 - 1) + .5;
        if (a <= 0) { row(d, y)[x] = 0; continue; }
        double z = sqrt(SDL_max(0, 1 - r2)), lon = atan2(u, z) + .5, lat = asin(SDL_max(-1, SDL_min(1, v)));
        Uint32 c = row(m, SDL_max(0, SDL_min(m->h - 1, (int)((lat / M_PI + .5) * m->h))))[((int)((lon / (2 * M_PI) + .5) * m->w) + m->w) % m->w];
        double light = SDL_max(.45, SDL_min(1, .75 + .5 * (-.5 * u - .5 * v + .7 * z - .3)));
        Uint32 R = (Uint32)((c >> 16 & 255) * light), G = (Uint32)((c >> 8 & 255) * light), B = (Uint32)((c & 255) * light);
        row(d, y)[x] = (Uint32)(SDL_min(1, a) * 255) << 24 | R << 16 | G << 8 | B;
    }
    SDL_FreeSurface(m);
    return d;
}
static SDL_Surface *art(int i) { return *STICK[i].art == '@' ? ball(STICK[i].art + 1) : trim(pic(STICK[i].art)); }
static void need_page(int p)
{
    for (int i = p * ON_PAGE; i < (p + 1) * ON_PAGE; i++) if (!small[i]) {
        SDL_Surface *a = art(i);
        small[i] = smaller(a, 92, 92);
        SDL_FreeSurface(a);
        if (!small[i]) exit(1);
        if (!s.count[i]) for (int y = 0; y < small[i]->h; y++) for (int x = 0; x < small[i]->w; x++) row(small[i], y)[x] = (row(small[i], y)[x] & 0xff000000) | NIGHT;       /* only its shadow */
    }
}
static int have(int p) { int n = 0; for (int i = 0; i < NSTICK; i++) n += s.count[i] > 0 && (p < 0 || i / ON_PAGE == p); return n; }
static int in_book(int b) { int n = 0; for (int i = b * BOOK; i < (b + 1) * BOOK; i++) n += s.count[i] > 0; return n; }
static int books(void) { return in_book(0) == BOOK || in_book(1) ? 2 : 1; }
static int my_book(void) { return books() == 2 && in_book(0) == BOOK; }      /* the one that is being filled */
static void show(int i)
{
    SDL_FreeSurface(big);
    SDL_Surface *a = art(i);
    big = smaller(a, 200, 180);
    if (big != a) SDL_FreeSurface(a);
    if (!big) exit(1);
    shown = i;
}

/* ---------------------------------------------------------------- missions */
static int same_app(const char *m, const char *icon) { size_t n = strcspn(m, "+"); return n == strcspn(icon, "+") && !strncmp(m, icon, n); }     /* "robot+" is a mission of "robot" */
static int task_of(const char *m) { for (int i = 0; i < NTASK; i++) if (same_app(m, TASK[i].icon)) return i; return -1; }
static int total(void) { int n = 0; for (int i = 0; i < NSTICK; i++) n += s.count[i]; return n; }
static const char *what_of(int slot)            /* the words of a mission */
{
    int k = task_of(s.m[slot]), n = 0;
    if (k < 0) return "";
    if (strchr(s.m[slot], '+') && TASK[k].hard) return TASK[k].hard;
    if (!TASK[k].ideas) return TASK[k].what;
    while (TASK[k].ideas[n]) n++;
    return TASK[k].ideas[(unsigned)(s.day + k) % (unsigned)n];
}
static int usable(int i)
{
    char p[600];
    const char *h = getenv("EEE_HIDE");
    char l[400], w[40];
    snprintf(l, sizeof l, ",%s,", h ? h : ""); snprintf(w, sizeof w, ",%s,", TASK[i].icon);
    snprintf(p, sizeof p, "%s/%s", dir, TASK[i].app);
    return !strstr(l, w) && !access(p, X_OK);
}
static void choose(int slot, int may_be_hard, const char *not1, const char *not2, const char *not3)      /* first from its own group, then from any other, at last even one of the others */
{
    for (int round = 0; round < 3; round++) {
        int can[NTASK], n = 0;
        for (int i = 0; i < NTASK; i++) {
            const char *c = TASK[i].icon;
            int twin = 0;
            for (int k = 0; k < 3; k++) twin |= k != slot && same_app(s.m[k], c);
            if (usable(i) && !twin && (round || TASK[i].group == slot) && (round == 2 || !(same_app(not1, c) || same_app(not2, c) || same_app(not3, c)))) can[n++] = i;
        }
        if (n) { int i = can[rand() % n]; snprintf(s.m[slot], sizeof s.m[slot], "%s%s", TASK[i].icon, may_be_hard && TASK[i].hard && total() >= 6 && rand() % 30 < SDL_min(20, total()) ? "+" : ""); return; }
    }
    strcpy(s.m[slot], "-");
}
static void store(void) { p_store(&s); }
static int task_or_ripasso(const char *word)    /* the program of a challenge: its row, -2 the Ripasso, -1 unknown or hidden */
{
    char w[24];
    snprintf(w, sizeof w, "%.*s", (int)strcspn(word, ":"), word);
    if (!strcmp(w, "ripasso")) return -2;
    int k = task_of(w);
    return k >= 0 && usable(k) ? k : -1;
}
static void look_sfide(void)                    /* the envelopes of the ones that were done, and which one is shown: an open one, or one done today */
{
    int given = 0;
    nsfide = sfide_apri(sfide); sfida = -1;
    for (int i = 0; i < nsfide; i++) if (sfide[i].done && !sfide[i].taken) { sfide[i].taken = 1; s.envelopes += 2; given = 1; }
    if (given) { store(); sfide_salva(sfide, nsfide); }
    for (int i = 0; i < nsfide; i++) if (sfide[i].done == p_today()) sfida = i;
    for (int i = nsfide - 1; i >= 0; i--) if (!sfide[i].done && task_or_ripasso(sfide[i].word) != -1) sfida = i;
    due = ripasso_oggi();
}
static const char *from_text(const Sfida *f, const char *before)
{
    static char t[90];
    static const char *OF[][2] = {{"Genitori", "dai genitori"}, {"Mamma", "dalla mamma"}, {"La mamma", "dalla mamma"}, {"Papà", "dal papà"}, {"Il papà", "dal papà"}, {"Babbo", "dal babbo"}, {"Nonna", "dalla nonna"}, {"Nonno", "dal nonno"}, {"Zia", "dalla zia"}, {"Zio", "dallo zio"}};
    for (int i = 0; i < 10; i++) if (!strcasecmp(f->from, OF[i][0])) { snprintf(t, sizeof t, "%s %s", before, OF[i][1]); return t; }
     snprintf(t, sizeof t, "%s da %s", before, f->from);
    return t;
}
static void look(void)                          /* reads what was done; on a new day chooses three new missions */
{
    if (p_load(&s)) p_collect(&s);
    int today = p_today();
    if (s.day != today) {
        char old[3][16];
        memcpy(old, s.m, sizeof old);
        for (int i = 0; i < 3; i++) *s.m[i] = 0;
        for (int i = 0; i < 3; i++) choose(i, 1, old[0], old[1], old[2]);
        s.day = today; s.taken = s.changed = 0;
        p_collect(&s);                          /* finished today before anyone looked here */
    }
    for (int i = 0; i < 3; i++) {               /* hidden by the parents, or gone, since this morning */
        int t = task_of(s.m[i]);
        if (!(s.taken & 1 << i) && (t < 0 || !usable(t))) { choose(i, 0, "", "", ""); p_collect(&s); }
    }
    p_done(all, sizeof all, s.day);
    store();
}
static void open_envelope(void)
{
    int least = 99, can[NSTICK], n = 0, all_of = in_book(0) < BOOK ? BOOK : NSTICK;      /* the second album waits for the first */
    if (s.envelopes < 1) return;
    for (int i = 0; i < all_of; i++) least = SDL_min(least, s.count[i]);
    for (int i = 0; i < all_of; i++) if (s.count[i] == least) can[n++] = i;      /* no doubles before the album is full */
    int i = can[rand() % n];
    s.envelopes--; s.count[i]++;
    fresh = s.count[i] == 1;
    store();
    SDL_FreeSurface(small[i]); small[i] = NULL;
    show(i);
    mode = REVEAL; pop_at = SDL_GetTicks();
    new_book = fresh && i < BOOK && in_book(0) == BOOK;
    suono(fresh && (new_book || have(-1) == NSTICK) ? SU_WIN : SU_STAR);
}

/* ---------------------------------------------------------------- drawing */
static void draw_day(void)
{
    char t[90];
    int done = 0, four = sfida >= 0, w = four ? 182 : 236, b = my_book();
    header("Missioni di oggi", 0);
    snprintf(t, sizeof t, b ? "Album 2: %d di %d" : "Album: %d di %d", in_book(b), BOOK);
    pill(606, 10, 174, 44, t, K_ALBUM, 0, 0xffffff, DARK);
    if (due) snprintf(t, sizeof t, "Ripasso: %d", due); else snprintf(t, sizeof t, "Ripasso");
    pill(458, 10, 138, 44, t, K_RIPASSO, 0, 0xffffff, DARK);
    for (int i = 0; i < 3 + four; i++) {
        int f = four && i == 0, m = i - four, x = four ? 22 + i * 191 : 28 + i * 254, y = 76, mid = x + w / 2, ok = f ? sfide[sfida].done : s.taken >> m & 1, k = f ? 0 : task_of(s.m[m]);
        SDL_Surface *p = f ? sfida_moon : moon[m];
        if (!f) done += ok;
        if (f) rbox(x - 4, y - 4, w + 8, 304, 28, SUN);
        rbox(x, y, w, 296, 24, ok ? MAUVE : PLUM);
        if (k < 0) { para(f18, "Oggi basta così!", mid, y + 130, w - 40, 24, WHITE); continue; }
        int big_r = four ? 50 : 61, cy = y + (four ? 64 : 76);
        disc(scr, mid, cy, big_r, NIGHT);
        if (p) { SDL_Rect to = {mid - (four ? 48 : p->w / 2), cy - (four ? 48 : p->h / 2), four ? 96 : p->w, four ? 96 : p->h}; if (four) { SDL_Surface *q = smaller(p, 96, 96); if (q) { put(q, scr, to.x, to.y); SDL_FreeSurface(q); } } else put(p, scr, to.x, to.y); }
        if (f) {
            para(f18, from_text(&sfide[sfida], "Una sfida"), mid, y + 122, w - 20, 22, YELLOW);
            if (!ok) { pill(x + 20, y + 240, w - 40, 40, *sfide[sfida].note ? "Leggi" : "Guarda", K_LETTER, 0, SUN, DARK); para(f16, "Vale due buste!", mid, y + 196, w - 20, 19, LILAC); }
        } else {
            const char *name = TASK[k].name;
            text(f20, name, mid, y + (four ? 120 : 142), WHITE, 1, w - 12);
            para(four ? f15 : f16, what_of(m), mid, y + (four ? 147 : 169), w - (four ? 16 : 26), four ? 18 : 19, LILAC);
            if (!ok && strchr(s.m[m], '+')) { envelope(x + w - 64, y + 14, 36, 25); envelope(x + w - 52, y + 24, 36, 25); }       /* a harder one: two envelopes */
        }
        if (ok) { int bw = four ? 140 : 160, by = y + (four ? 238 : 228); rbox(mid - bw / 2, by, bw, 44, 22, 0x6fd38b); tick(mid - bw / 2 + 34, by + 22, 1, NIGHT); text(f18, "Fatta!", mid + 16, by + 11, DARK, 1, 0); }
        else if (!f) {
            int once = s.changed >> m & 1, y0 = y + (four ? 240 : 228), h = four ? 40 : 44, half = four ? 80 : 96;
            pill(x + (four ? 9 : 18), y0, once ? w - (four ? 18 : 36) : half, h, "Vai", K_GO, m, SUN, DARK);
            if (!once) pill(x + w - half - (four ? 9 : 18), y0, half, h, "Cambia", K_CHANGE, m, NIGHT, WHITE);
        }
    }
    if (s.envelopes) {
        int bw = 330, x = W / 2 - bw / 2, y = 396;
        if (s.envelopes == 1) snprintf(t, sizeof t, "Hai una busta: aprila!"); else snprintf(t, sizeof t, "Hai %d buste: aprile!", s.envelopes);
        if (is_hover()) { rbox(x - 6, y - 6, bw + 12, 68, 34, 0xffffff); rbox(x - 3, y - 3, bw + 6, 62, 31, NIGHT); }
        rbox(x, y, bw, 56, 28, SUN);
        envelope(x + 26, y + 10, 52, 36);
        text(f20, t, x + 200, y + 16, DARK, 1, 0);
        add(K_OPEN, 0, (SDL_Rect){x, y, bw, 56});
    } else if (done == 3) text(f18, "Bravo, tutte e tre! Domani ne trovi altre.", W / 2, 408, WHITE, 1, 0);
    else {
        envelope(130, 402, 52, 36);
        text(f16, "Ogni missione ti regala una busta con un adesivo.", 200, 398, WHITE, 0, 0);
        text(f16, "Se le fai tutte e tre, ne ricevi una in più.", 200, 420, LILAC, 0, 0);
    }
}
static void draw_letter(void)                   /* a challenge, as a letter */
{
    const Sfida *f = &sfide[sfida];
    int k = task_or_ripasso(f->word), n = 0;
    put(back[is_hover()], scr, 12, 2); add(K_BACK, 0, (SDL_Rect){20, 10, 118, 44});
    text(f28, from_text(f, "Una sfida"), 204, 14, WHITE, 0, 580);
    for (int i = 0; i < nsfide; i++) n += !sfide[i].done && task_or_ripasso(sfide[i].word) != -1;
    rbox(110, 78, 580, 312, 26, 0xffffff);
    line(118, 90, 400, 150, 2, 0xe6dcf3); line(682, 90, 400, 150, 2, 0xe6dcf3);
    disc(scr, 400, 148, 58, NIGHT);
    if (sfida_moon) put(sfida_moon, scr, 400 - sfida_moon->w / 2, 148 - sfida_moon->h / 2);
    text(f20, k == -2 ? "Ripasso" : k >= 0 ? TASK[k].name : "", 400, 214, DARK, 1, 0);
    int y = para(f18, f->text, 400, 244, 520, 24, DARK);
    if (*f->note) { char t[150]; snprintf(t, sizeof t, "«%s»", f->note); para(f18, t, 400, y + 12, 520, 24, (SDL_Color){125, 79, 163, 255}); }
    pill(n > 1 ? 190 : 290, 410, n > 1 ? 200 : 220, 48, "Vai", K_START, 0, SUN, DARK);
    if (n > 1) pill(410, 410, 200, 48, "Un’altra sfida", K_OTHER, 0, 0xffffff, DARK);
}
static void draw_sticker(void)
{
    char t[90];
    double k = mode == REVEAL ? SDL_min(1, (SDL_GetTicks() - pop_at) / 380.0) : 1, z = k >= 1 ? 1 : 1.12 * sin(k * M_PI / 2 * 1.2);
    header(mode == REVEAL ? new_book ? "Primo album finito!" : "Un adesivo per te!" : PAGE[shown / ON_PAGE], 1);
    if (mode == REVEAL) for (int i = 0; i < 10; i++) {      /* rays on the two sides, away from the words */
        double a = (i % 5 - 2) * .36 + (i < 5 ? 0 : M_PI), r = 142 + 44 * z;
        line(400 + 142 * cos(a), 180 + 142 * sin(a), 400 + r * cos(a), 180 + r * sin(a), 3, i & 1 ? SUN : 0xff8fd0);
    }
    int w = SDL_max(2, (int)(big->w * z)), h = SDL_max(2, (int)(big->h * z));
    if (s.count[shown] > 1) { disc(scr, 400, 180, 112, SUN); disc(scr, 400, 180, 105, PLUM); }
    if (z == 1) put(big, scr, 400 - w / 2, 180 - h / 2); else SDL_BlitScaled(big, NULL, scr, &(SDL_Rect){400 - w / 2, 180 - h / 2, w, h});
    text(f28, STICK[shown].name, 400, 300, YELLOW, 1, 0);
    para(f18, STICK[shown].fact, 400, 338, 600, 24, WHITE);
    if (s.count[shown] > 1) text(f16, "Edizione d’oro!", 400, 384, YELLOW, 1, 0);
    else if (mode == REVEAL && new_book) text(f16, "E adesso ce n’è un altro, tutto da riempire!", 400, 384, YELLOW, 1, 0);
    if (mode == REVEAL) {
        if (s.envelopes) { snprintf(t, sizeof t, s.envelopes == 1 ? "Apri l’altra busta" : "Apri un’altra (%d)", s.envelopes); pill(170, 412, 220, 48, t, K_OPEN, 0, SUN, DARK); }
        else pill(170, 412, 220, 48, "Missioni", K_DAY, 0, SUN, DARK);
        pill(410, 412, 220, 48, "Vedi l’album", K_ALBUM, 1, 0xffffff, DARK);
    }
}
static void draw_album(void)
{
    char t[60];
    int b = page * ON_PAGE / BOOK;
    need_page(page);
    header("Il mio album", 1);
    if (books() == 2) for (int i = 0; i < 2; i++) pill(420 + i * 116, 10, 108, 44, i ? "Secondo" : "Primo", K_BOOK, i, i == b ? SUN : PLUM, i == b ? DARK : WHITE);
    snprintf(t, sizeof t, "%d di %d", in_book(b), BOOK);
    text(f20, t, 780, 20, WHITE, 2, 0);
    for (int i = 0; i < NPAGE / 2; i++) {
        int p = b * NPAGE / 2 + i;
        snprintf(t, sizeof t, "%s  %d", PAGE[p], have(p));
        pill(24 + i * 190, 68, 182, 38, t, K_PAGE, p, p == page ? SUN : PLUM, p == page ? DARK : WHITE);
    }
    for (int j = 0; j < ON_PAGE; j++) {
        int i = page * ON_PAGE + j, x = 24 + j % 5 * 152, y = 122 + j / 5 * 174, on = s.count[i] > 0;
        if (on && is_hover()) rbox(x - 4, y - 4, 152, 168, 22, SUN);
        else if (s.count[i] > 1) rbox(x - 3, y - 3, 150, 166, 21, SUN);
        rbox(x, y, 144, 160, 18, on ? 0xffffff : 0x6a3290);
        put(small[i], scr, x + 72 - small[i]->w / 2, y + 64 - small[i]->h / 2);
        if (on) { int tw; TTF_SizeUTF8(f15, STICK[i].name, &tw, NULL); if (tw > 136) para(f15, STICK[i].name, x + 72, y + 116, 136, 18, DARK); else text(f15, STICK[i].name, x + 72, y + 126, DARK, 1, 0); }
        else text(f18, "?", x + 72, y + 124, LILAC, 1, 0);
        if (on) add(K_STICK, i, (SDL_Rect){x, y, 144, 160});
    }
}
static void draw(void)
{
    if (!(scr = SDL_GetWindowSurface(win))) return;
    Uint32 t = SDL_GetTicks();
    put(plain, scr, 0, 0);
    nitems = 0;
    if (mode == DAY) draw_day(); else if (mode == ALBUM) draw_album(); else if (mode == LETTER) draw_letter(); else draw_sticker();
    SDL_UpdateWindowSurface(win);
    if (getenv("EEE_TIMES")) { printf("page %d drawn in %u ms\n", mode, SDL_GetTicks() - t); fflush(stdout); }
}

/* ---------------------------------------------------------------- input */
static void need_moons(void)
{
    for (int i = 0; i < 3; i++) {
        char n[60], p[700];
        SDL_FreeSurface(moon[i]); moon[i] = NULL;
        if (task_of(s.m[i]) < 0) continue;
        snprintf(n, sizeof n, "moon_%s", TASK[task_of(s.m[i])].icon); snprintf(p, sizeof p, "%s/art/%s.png", dir, n);
        if (!access(p, R_OK)) moon[i] = pic(n);
    }
    SDL_FreeSurface(sfida_moon); sfida_moon = NULL;
    if (sfida >= 0) {
        char n[60], p[700];
        int k = task_or_ripasso(sfide[sfida].word);
        snprintf(n, sizeof n, "moon_%s", k >= 0 ? TASK[k].icon : "ripasso"); snprintf(p, sizeof p, "%s/art/%s.png", dir, n);
        if (!access(p, R_OK)) sfida_moon = pic(n);
    }
}
/* another program in our place: the launcher sees one program, and offers it with "Torna a" (not the Ripasso, which has no planet) */
static void start(const char *app, const char *icon, const char *name, const char *what, SDL_Surface *m)
{
    char p[600], t[80], l[600];
    snprintf(p, sizeof p, "%s/%s", dir, app);
    put(plain, scr, 0, 0);
    snprintf(t, sizeof t, "Sto aprendo %s…", name);
    if (m) put(m, scr, W / 2 - m->w / 2, 120);
    text(f28, t, W / 2, 260, WHITE, 1, 0); text(f18, what, W / 2, 304, LILAC, 1, 0);
    SDL_UpdateWindowSurface(win);
    store();
    SDL_Quit();                                 /* lets the sound card go too */
    if (icon) {
        p_path(l, sizeof l, ".ultimo");
        FILE *f = fopen(l, "w");
        if (f) { fputs(icon, f); fclose(f); }
    }
    execl(p, p, (char *)NULL);
    fprintf(stderr, "cannot start %s\n", p);
    exit(1);
}
static int press(int kind, int arg)
{
    hover = -1;
    switch (kind) {
    case K_BACK: if (mode == DAY) return 0; if (mode == STICKER) mode = ALBUM; else { mode = DAY; } break;
    case K_DAY: mode = DAY; break;
    case K_ALBUM: if (arg && shown >= 0) page = shown / ON_PAGE; else page = my_book() * NPAGE / 2; mode = ALBUM; break;
    case K_BOOK: page = arg * NPAGE / 2; break;
    case K_PAGE: page = arg; break;
    case K_STICK: show(arg); mode = STICKER; suono(SU_POP); break;
    case K_OPEN: if (mode != REVEAL || SDL_GetTicks() - pop_at > 500) open_envelope(); break;
    case K_CHANGE: {
        char was[16];
        memcpy(was, s.m[arg], sizeof was);
        choose(arg, 0, was, "", ""); s.changed |= 1 << arg;
        p_collect(&s); store(); need_moons(); suono(SU_CLICK);
        break; }
    case K_GO: {
        int k = task_of(s.m[arg]);
        if (k >= 0) start(TASK[k].app, TASK[k].icon, TASK[k].name, what_of(arg), moon[arg]);
        break; }
    case K_RIPASSO: start("ripasso", NULL, "Ripasso", "Le domande da ripetere", NULL); break;
    case K_LETTER: mode = LETTER; suono(SU_POP); break;
    case K_OTHER: for (int i = 1; i <= nsfide; i++) { int j = (sfida + i) % nsfide; if (!sfide[j].done && task_or_ripasso(sfide[j].word) != -1) { sfida = j; break; } } need_moons(); suono(SU_CLICK); break;
    case K_START: {
        int k = task_or_ripasso(sfide[sfida].word);
        if (k == -2) start("ripasso", NULL, "Ripasso", sfide[sfida].text, sfida_moon);
        if (k >= 0) start(TASK[k].app, TASK[k].icon, TASK[k].name, sfide[sfida].text, sfida_moon);
        break; }
    }
    return 1;
}
static int at(int x, int y)
{
    for (int i = nitems - 1; i >= 0; i--) if (SDL_PointInRect(&(SDL_Point){x, y}, &items[i].r)) return i;
    return -1;
}
static int key(SDL_KeyboardEvent *e)
{
    SDL_Keycode c = e->keysym.sym;
    if (kit_key(e) || e->repeat) return 1;
    int enter = c == SDLK_RETURN || c == SDLK_KP_ENTER || c == SDLK_SPACE, dx = (c == SDLK_RIGHT || c == SDLK_DOWN) - (c == SDLK_LEFT || c == SDLK_UP);
    if (c == SDLK_ESCAPE) return press(K_BACK, 0);
    if (dx) { hover = hover < 0 ? (dx > 0 ? 0 : nitems - 1) : (hover + dx + nitems) % nitems; }
    if (enter && hover >= 0 && hover < nitems) return press(items[hover].kind, items[hover].arg);
    if (enter && mode == LETTER) return press(K_START, 0);
    if (enter && mode == DAY && s.envelopes) return press(K_OPEN, 0);
    if (enter && mode == REVEAL) return press(s.envelopes ? K_OPEN : K_DAY, 0);
    return 1;
}
static int check(void)                          /* all the pictures are there, the words fit, and many days in a row work */
{
    int bad = 0;
    for (int i = 0; i < NSTICK; i++) { SDL_Surface *a = art(i); int w; TTF_SizeUTF8(f28, STICK[i].name, &w, NULL); if (!a || a->w < 58 || w > 600) { printf("sticker %s: %d wide\n", STICK[i].name, a ? a->w : 0); bad++; } SDL_FreeSurface(a); TTF_SizeUTF8(f18, STICK[i].fact, &w, NULL); if (w > 1100) { printf("long: %s\n", STICK[i].fact); bad++; } }
    for (int i = 0; i < NTASK; i++) { char p[700]; int w; snprintf(p, sizeof p, "%s/art/moon_%s.png", dir, TASK[i].icon); if (access(p, R_OK)) { printf("no %s\n", p); bad++; } TTF_SizeUTF8(f16, TASK[i].what, &w, NULL); if (w > 390) { printf("long: %s\n", TASK[i].what); bad++; } for (int j = -1; j < IDEAS; j++) { const char *t = j < 0 ? TASK[i].hard : TASK[i].ideas ? TASK[i].ideas[j] : NULL; if (!t) { if (j < 0) continue; break; } TTF_SizeUTF8(f16, t, &w, NULL); if (w > 520) { printf("long (%d): %s\n", w, t); bad++; } } if (!usable(i)) { printf("not usable: %s\n", TASK[i].app); } }
    for (int d = 0; d < 1000; d++) {
        char old[3][16];
        memcpy(old, s.m, sizeof old);
        for (int i = 0; i < 3; i++) *s.m[i] = 0;
        for (int i = 0; i < 3; i++) choose(i, 1, old[0], old[1], old[2]);
        for (int i = 0; i < 3; i++) for (int k = 0; k < 3; k++) if ((i != k && same_app(s.m[i], s.m[k])) || same_app(s.m[i], old[k])) bad++;
    }
    printf("missioni check: %d wrong\n", bad);
    return bad != 0;
}

/* ---------------------------------------------------------------- the "?" */
static void help_tips(void)
{
    if (mode == DAY) {
        aiuto_example("esempio_missioni", "Ogni giorno ci sono tre missioni nuove. Falle tutte, una sola o nessuna: scegli tu.");
        aiuto_item(K_GO, 0, "Vai apre il programma. Quando hai finito torna qui.");
        aiuto_say("Con il tempo arrivano anche missioni più difficili, con due buste invece di una.");
        aiuto_item(K_CHANGE, 0, "Non ti va? Cambia ne propone un’altra, una volta sola.");
        aiuto_item(K_OPEN, -1, "Clicca la busta per aprirla: c’è un adesivo.");
        aiuto_item(K_ALBUM, -1, "Nell’album ci sono tutti gli adesivi che hai trovato.");
        aiuto_item(K_RIPASSO, -1, "Nel Ripasso tornano le domande che hai sbagliato nei giochi. Il numero dice quante ti aspettano oggi.");
        aiuto_say("I tuoi genitori possono vedere dal telefono che cosa usi e che cosa stai ripassando.");
        if (sfida >= 0) aiuto_item(K_LETTER, -1, "Questa sfida te l’ha mandata un genitore dal telefono. Vale due buste.");
        aiuto_key("Clic", "sceglie");
        aiuto_key("Frecce", "vanno da un bottone all’altro");
        aiuto_key("Invio o Spazio", "sceglie, o apre una busta");
        aiuto_key("Esc", "chiude Missioni");
    } else if (mode == ALBUM) {
        aiuto_first("album");
        aiuto_item(K_PAGE, -1, "L’album ha quattro pagine. Quando è pieno, ne arriva un altro.");
        aiuto_item(K_STICK, -1, "Clicca un adesivo per vederlo grande e leggere una curiosità.");
        if (aiuto_n < 2) aiuto_say("Le ombre sono gli adesivi che mancano. Li trovi nelle buste delle missioni.");
        aiuto_key("Clic", "apre un adesivo");
        aiuto_key("Frecce e Invio", "scegli senza mouse");
    } else if (mode == LETTER) {
        aiuto_say("Un genitore ti ha mandato una sfida dal telefono. Puoi farla quando vuoi.");
        aiuto_item(K_START, -1, "Vai apre il programma.");
        aiuto_item(K_OTHER, -1, "Ne hai più di una: qui vedi la prossima.");
        aiuto_say("Quando la finisci ricevi due buste, e il genitore lo vede sul telefono.");
        aiuto_key("Invio", "apre il programma"); aiuto_key("Esc", "torna alle missioni");
    } else aiuto_say("Ogni adesivo ha una curiosità da leggere.");
}

int main(int argc, char **argv)
{
    kit_start("Missioni");
    aiuto_tell = help_tips;
    srand((unsigned)time(NULL) ^ (unsigned)getpid() << 8);
    if (argc > 1 && !strcmp(argv[1], "check")) return check();
    SDL_Surface *b = pic("bg_plain");
    plain = SDL_ConvertSurface(b, scr->format, 0);
    if (!plain) return 1;
    SDL_FreeSurface(b);
    SDL_SetSurfaceBlendMode(plain, SDL_BLENDMODE_NONE);
    home[0] = pic("b_esci"); home[1] = pic("b_esci_f"); back[0] = pic("b_indietro"); back[1] = pic("b_indietro_f");
    look(); look_sfide();
    need_moons();
    draw();
    printf("missioni ready after %u ms\n", SDL_GetTicks());
    fflush(stdout);
    for (;;) {
        SDL_Event ev;
        int again = mode == REVEAL && SDL_GetTicks() - pop_at < 450;
        if (SDL_WaitEventTimeout(&ev, again ? 30 : 500)) do switch (ev.type) {
            case SDL_QUIT: return 0;
            case SDL_WINDOWEVENT: again = 1; break;
            case SDL_KEYDOWN: if (!key(&ev.key)) return 0; again = 1; draw(); break;
            case SDL_MOUSEMOTION: { int h = at(ev.motion.x, ev.motion.y); if (h != hover) { hover = h; again = 1; } break; }
            case SDL_MOUSEBUTTONDOWN: {
                if (ev.button.button != SDL_BUTTON_LEFT) break;
                int i = at(ev.button.x, ev.button.y);
                if (i >= 0 && !press(items[i].kind, items[i].arg)) return 0;
                again = 1;
                draw();                         /* later clicks must find the new buttons */
                break; }
        } while (SDL_PollEvent(&ev));
        if (again) draw();
    }
}
