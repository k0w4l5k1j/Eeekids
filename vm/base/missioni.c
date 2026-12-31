/* Missioni: three small missions a day and an album of stickers (planet-free: its button is on the home screen).
   A mission says "finish something" in one of our programs; the programs report it through premi.h. Every mission gives an envelope with a sticker,
   and all three give one more. Skipping a day costs nothing. A mission card starts its program in our place (exec), so the launcher sees one program.
   Kept in ~/.missioni. Self-test: "missioni check". */
#include "kit.h"
#include "suoni.h"
#include "premi.h"

enum { DAY, REVEAL, ALBUM, STICKER };
enum { K_BACK, K_GO, K_CHANGE, K_OPEN, K_ALBUM, K_PAGE, K_STICK, K_DAY };
#define NPAGE 4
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
    {"tastiera", "tastiera", "Tastiera", "Suona una canzone fino in fondo", 0, NULL, NULL},
    {"canzoni", "canzoni", "Canzoni", "Salva una canzone o completa una melodia", 0, NULL, I_CANZONI},
    {"ritmi", "ritmi", "Ritmi", "Risolvi una sfida o salva un ritmo", 0, "Vinci tre stelle in una sfida", NULL},
    {"meteoriti", "meteoriti", "Meteoriti", "Supera la prima ondata", 1, "Supera la prima ondata in Difficile o in Esperto", NULL},
    {"tabelline", "tabelline", "Tabelline", "Arriva alla fine di una gara", 1, "Arriva tra i primi tre in Difficile o in Esperto", NULL},
    {"geometria", "geometria", "Geometria", "Finisci una partita", 1, "Vinci due stelle in Difficile o in Esperto", NULL},
    {"robot", "robot", "Robot", "Porta a termine una sfida", 1, "Risolvi una sfida dalla 11 in poi", NULL},
    {"pizzeria", "pizzeria", "Pizzeria", "Finisci un giorno di lavoro", 1, "Vinci tre stelle dal giorno 6 in poi", NULL},
    {"sistema", "sistema", "Sistema solare", "Scopri un segreto dello spazio", 1, "Vinci tre stelle in un gioco", NULL},
    {"corpo", "corpo", "Corpo umano", "Scopri tre segreti del corpo", 1, "Vinci tre stelle in un gioco", NULL},
    {"animali", "animali", "Animali", "Scopri un animale o finisci un gioco", 1, "Vinci due stelle in Difficile o in Esperto", NULL},
    {"circuiti", "circuiti", "Circuiti", "Risolvi una sfida", 1, "Risolvi una sfida dalla 7 in poi", NULL},
    {"italia", "italia", "Italia", "Finisci un gioco con la mappa", 1, "Vinci tre stelle in un gioco", NULL},
    {"mondo", "mondo", "Mondo", "Finisci un gioco con la mappa", 1, "Vinci due stelle in Medio o in Difficile", NULL},
    {"bandiere", "bandiere", "Bandiere", "Finisci una partita o inventa una bandiera", 1, "Vinci due stelle in Difficile o in Esperto", NULL},
    {"computer", "computer", "Il computer", "Finisci una lezione", 1, NULL, NULL},
    {"scacchi", "scacchi", "Scacchi", "Fai una lezione o un problema", 2, "Risolvi da solo un matto in 2, o batti un robot", NULL},
    {"sudoku", "sudoku", "Sudoku", "Completa uno schema", 2, "6 × 6 o 9 × 9 in Difficile o in Esperto, con meno di 6 aiuti", NULL},
    {"memoria", "memoria", "Memoria", "Finisci una partita", 2, "Finisci una partita difficile, o ricorda 8 luci", NULL},
    {"labirinto", "labirinto", "Labirinto", "Arriva al razzo", 2, "Arriva al razzo nel buio o tra i robot", NULL},
    {"parole", "parole", "Parole", "Finisci una partita", 2, "Vinci in Difficile o in Esperto", NULL},
};
#define NTASK ((int)SDL_arraysize(TASK))
static const char *PAGE[NPAGE] = {"Spazio", "Natura", "Personaggi", "Tesori"};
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
};
static const SDL_Color YELLOW = {255, 212, 92, 255};

static SDL_Surface *plain, *home[2], *back[2], *big, *small[NSTICK], *moon[3];
static Item items[40];
static int nitems, hover = -1, mode, page, shown = -1, fresh;
static Uint32 pop_at;
static Premi s;
static char all[360];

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
        if (tw > w && *l) { text(f, l, cx, y, c, 1, 0); y += lh; snprintf(l, sizeof l, "%.*s", n, t); }
        else snprintf(l, sizeof l, "%.299s", trial);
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
    int least = 99, can[NSTICK], n = 0;
    if (s.envelopes < 1) return;
    for (int i = 0; i < NSTICK; i++) least = SDL_min(least, s.count[i]);
    for (int i = 0; i < NSTICK; i++) if (s.count[i] == least) can[n++] = i;      /* no doubles before the album is full */
    int i = can[rand() % n];
    s.envelopes--; s.count[i]++;
    fresh = s.count[i] == 1;
    store();
    SDL_FreeSurface(small[i]); small[i] = NULL;
    show(i);
    mode = REVEAL; pop_at = SDL_GetTicks();
    suono(have(-1) == NSTICK && fresh ? SU_WIN : SU_STAR);
}

/* ---------------------------------------------------------------- drawing */
static void draw_day(void)
{
    char t[90];
    int done = 0;
    header("Missioni di oggi", 0);
    snprintf(t, sizeof t, "Album: %d di %d", have(-1), NSTICK);
    pill(590, 10, 190, 44, t, K_ALBUM, 0, 0xffffff, DARK);
    for (int i = 0; i < 3; i++) {
        int x = 28 + i * 254, y = 76, ok = s.taken >> i & 1, k = task_of(s.m[i]);
        done += ok;
        rbox(x, y, 236, 296, 24, ok ? MAUVE : PLUM);
        if (k < 0) { para(f18, "Oggi basta così!", x + 118, y + 130, 190, 24, WHITE); continue; }
        disc(scr, x + 118, y + 76, 61, NIGHT);
        if (moon[i]) put(moon[i], scr, x + 118 - moon[i]->w / 2, y + 76 - moon[i]->h / 2);
        text(f20, TASK[k].name, x + 118, y + 142, WHITE, 1, 220);
        para(f16, what_of(i), x + 118, y + 169, 210, 19, LILAC);
        if (!ok && strchr(s.m[i], '+')) { envelope(x + 172, y + 14, 36, 25); envelope(x + 184, y + 24, 36, 25); }       /* a harder one: two envelopes */
        if (ok) { rbox(x + 38, y + 228, 160, 44, 22, 0x6fd38b); tick(x + 72, y + 250, 1, NIGHT); text(f18, "Fatta!", x + 128, y + 239, DARK, 1, 0); }
        else {
            pill(x + 18, y + 228, s.changed >> i & 1 ? 200 : 96, 44, "Vai", K_GO, i, SUN, DARK);
            if (!(s.changed >> i & 1)) pill(x + 122, y + 228, 96, 44, "Cambia", K_CHANGE, i, NIGHT, WHITE);
        }
    }
    if (s.envelopes) {
        int w = 330, x = W / 2 - w / 2, y = 396;
        if (s.envelopes == 1) snprintf(t, sizeof t, "Hai una busta: aprila!"); else snprintf(t, sizeof t, "Hai %d buste: aprile!", s.envelopes);
        if (is_hover()) { rbox(x - 6, y - 6, w + 12, 68, 34, 0xffffff); rbox(x - 3, y - 3, w + 6, 62, 31, NIGHT); }
        rbox(x, y, w, 56, 28, SUN);
        envelope(x + 26, y + 10, 52, 36);
        text(f20, t, x + 200, y + 16, DARK, 1, 0);
        add(K_OPEN, 0, (SDL_Rect){x, y, w, 56});
    } else if (done == 3) text(f18, "Bravo, tutte e tre! Domani ne trovi altre.", W / 2, 408, WHITE, 1, 0);
    else {
        envelope(130, 402, 52, 36);
        text(f16, "Ogni missione ti regala una busta con un adesivo.", 200, 398, WHITE, 0, 0);
        text(f16, "Se le fai tutte e tre, ne ricevi una in più.", 200, 420, LILAC, 0, 0);
    }
}
static void draw_sticker(void)
{
    char t[90];
    double k = mode == REVEAL ? SDL_min(1, (SDL_GetTicks() - pop_at) / 380.0) : 1, z = k >= 1 ? 1 : 1.12 * sin(k * M_PI / 2 * 1.2);
    header(mode == REVEAL ? "Un adesivo per te!" : PAGE[shown / ON_PAGE], 1);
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
    if (mode == REVEAL) {
        if (s.envelopes) { snprintf(t, sizeof t, s.envelopes == 1 ? "Apri l’altra busta" : "Apri un’altra (%d)", s.envelopes); pill(170, 412, 220, 48, t, K_OPEN, 0, SUN, DARK); }
        else pill(170, 412, 220, 48, "Missioni", K_DAY, 0, SUN, DARK);
        pill(410, 412, 220, 48, "Vedi l’album", K_ALBUM, 1, 0xffffff, DARK);
    }
}
static void draw_album(void)
{
    char t[60];
    need_page(page);
    header("Il mio album", 1);
    snprintf(t, sizeof t, "%d di %d", have(-1), NSTICK);
    text(f20, t, 780, 20, WHITE, 2, 0);
    for (int i = 0; i < NPAGE; i++) {
        snprintf(t, sizeof t, "%s  %d", PAGE[i], have(i));
        pill(24 + i * 190, 68, 182, 38, t, K_PAGE, i, i == page ? SUN : PLUM, i == page ? DARK : WHITE);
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
    if (mode == DAY) draw_day(); else if (mode == ALBUM) draw_album(); else draw_sticker();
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
}
static int press(int kind, int arg)
{
    hover = -1;
    switch (kind) {
    case K_BACK: if (mode == DAY) return 0; if (mode == STICKER) mode = ALBUM; else { mode = DAY; } break;
    case K_DAY: mode = DAY; break;
    case K_ALBUM: if (arg && shown >= 0) page = shown / ON_PAGE; mode = ALBUM; break;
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
        char p[600];
        if (k < 0) break;
        snprintf(p, sizeof p, "%s/%s", dir, TASK[k].app);
        put(plain, scr, 0, 0);
        char t[80];
        snprintf(t, sizeof t, "Sto aprendo %s…", TASK[k].name);
        if (moon[arg]) put(moon[arg], scr, W / 2 - moon[arg]->w / 2, 120);
        text(f28, t, W / 2, 260, WHITE, 1, 0); text(f18, what_of(arg), W / 2, 304, LILAC, 1, 0);
        SDL_UpdateWindowSurface(win);
        store();
        SDL_Quit();                             /* lets the sound card go too */
        char l[600];                            /* the launcher offers this one with "Torna a" */
        p_path(l, sizeof l, ".ultimo");
        FILE *f = fopen(l, "w");
        if (f) { fputs(TASK[k].icon, f); fclose(f); }
        execl(p, p, (char *)NULL);
        fprintf(stderr, "cannot start %s\n", p);
        exit(1); }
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
        aiuto_key("Clic", "sceglie");
        aiuto_key("Frecce", "vanno da un bottone all’altro");
        aiuto_key("Invio o Spazio", "sceglie, o apre una busta");
        aiuto_key("Esc", "chiude Missioni");
    } else if (mode == ALBUM) {
        aiuto_first("album");
        aiuto_item(K_PAGE, -1, "L’album ha quattro pagine.");
        aiuto_item(K_STICK, -1, "Clicca un adesivo per vederlo grande e leggere una curiosità.");
        if (aiuto_n < 2) aiuto_say("Le ombre sono gli adesivi che mancano. Li trovi nelle buste delle missioni.");
        aiuto_key("Clic", "apre un adesivo");
        aiuto_key("Frecce e Invio", "scegli senza mouse");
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
    look();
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
