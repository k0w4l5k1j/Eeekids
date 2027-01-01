/* Il computer: eight short lessons about using any computer. Every step is one thing to do in a small practice window; nothing real is touched.
   ~/.computer keeps which lessons are finished. */
#include "kit.h"
#include "suoni.h"
#include "premi.h"
#include "comune.h"

enum { K_BACK, K_LESSON, K_GO, K_NEXT, K_AGAIN, K_AFTER, K_SIDE, K_SORT, K_NEWF, K_PUTBACK, K_FIND, K_ANSWER, K_TRAP, K_CLOSE, K_X, K_BACKS };
enum { MENU, STEP, END };
enum { MOUSE, KEYS, WINDOWS, FILES, COPY, WRITE, FIND, SAFE, NLES };
enum { PX = 20, PY = 118, PW = 760, PH = 352, MAXTH = 20 };
#define INK 0x35104f
#define SOFT 0x8b78a6
#define DEEP 0x2c0c45
#define GREEN 0x2fa866
typedef struct { SDL_Rect r; int kind, arg; } Item;
typedef struct { const char *say, *good; } Step;                /* what to do, and what is worth knowing afterwards */
typedef struct { const char *name, *sub; int icon, n; Step s[7]; struct { int icon; const char *what, *why; } learned[3]; const char *where; } Lesson;
static const Lesson L[NLES] = {
    {"Mouse", "clic, trascina, rotella", IC_MOUSE, 6, {
        {"Muovi la freccia sopra ogni stella, senza cliccare.", "La freccia va dove vai tu. Se ti fermi su un tasto, spesso compare una spiegazione."},
        {"Fai scoppiare i palloncini: un clic con il tasto sinistro.", "Il clic è il gesto più usato: premi i tasti, scegli le cose, apri i programmi."},
        {"Apri il regalo con il doppio clic: due clic veloci.", "In molti computer il doppio clic apre i file e i programmi."},
        {"Trascina ogni figura sulla sua ombra: premi, sposta, lascia.", "Così si spostano le cose: disegni, file, pezzi dei giochi."},
        {"Scendi in fondo al mare con la rotella, poi clicca il tesoro.", "La rotella scorre le pagine lunghe. Senza rotella vanno bene le frecce."},
        {"Clicca il gatto con il tasto destro e scegli «Fanne uno uguale».", "Il tasto destro mostra che cosa puoi fare con una cosa. Provalo dappertutto!"}},
        {{IC_MOUSE_SIN, "Tasto sinistro", "sceglie, apre, trascina"}, {IC_MOUSE_DES, "Tasto destro", "apre il menu"}, {IC_ROTELLA, "Rotella", "scorre la pagina"}}, "In Disegno e in Fumetti usi tutti questi gesti."},
    {"Tastiera", "lettere, Invio, Maiusc", IC_TASTIERA, 6, {
        {"Scrivi «gatto»: premi i tasti che si accendono.", "Guarda dove sono le lettere: dopo un po’ le dita le trovano da sole."},
        {"Scrivi «Luna»: per la L grande tieni premuto Maiusc.", "Maiusc fa le lettere grandi e i segni in alto sui tasti, come il punto esclamativo."},
        {"Scrivi «il mio gatto»: la barra lunga fa lo spazio.", "Uno spazio solo tra due parole, e uno dopo la virgola."},
        {"Scrivi «ciao», premi Invio e scrivi «come va».", "Invio va a capo. Nelle domande del computer, invece, vuol dire «sì, va bene»."},
        {"Troppe o! Toglile con Cancella, finché resta «gatto».", "Cancella toglie la lettera prima. Canc, in alto a destra, toglie quella dopo."},
        {"Porta il gatto alla torta con le quattro frecce.", "Le frecce spostano la lineetta quando scrivi, e il personaggio nei giochi."}},
        {{IC_MAIUSC, "Maiusc", "fa le lettere grandi"}, {IC_INVIO, "Invio", "va a capo, conferma"}, {IC_SINISTRA, "Cancella", "toglie la lettera prima"}}, "In Scrivi puoi inventare storie, in Parole giocare con le lettere."},
    {"Finestre", "apri, sposta, chiudi", IC_FINESTRA, 5, {
        {"Apri «Foto» con un doppio clic: compare una finestra.", "Ogni programma vive in una finestra. Se ne possono aprire tante."},
        {"Sposta la finestra nel posto tratteggiato: trascina la barra in alto.", "La barra in alto è la maniglia della finestra."},
        {"Falla più grande: trascina il pallino nell’angolo.", "Finestra più grande, più spazio per lavorare."},
        {"Il gatto è nascosto. Clicca la sua finestra per portarla davanti.", "Quella dietro non è chiusa: aspetta, con tutto quello che c’è dentro."},
        {"Chiudi tutte le finestre con la X rossa.", "Nei nostri programmi, che riempiono lo schermo, la X è il tasto Esci."}},
        {{IC_FINESTRA, "Barra in alto", "sposta la finestra"}, {IC_PIU, "Angolo", "cambia la grandezza"}, {IC_NO, "X", "chiude la finestra"}}, "Le finestre ci sono in quasi tutti i computer, anche a scuola."},
    {"File e cartelle", "metti in ordine", IC_APRI, 6, {
        {"Trascina il razzo nella cartella «Spazio».", "Un lavoro salvato si chiama file. La cartella ne tiene insieme tanti."},
        {"Apri la cartella «Spazio» e guarda se il razzo c’è.", "Il razzo non è sparito: ha solo cambiato posto."},
        {"Torna fuori: clicca «Tutti».", "Puoi sempre tornare indietro e guardare in un’altra cartella."},
        {"Fai una cartella nuova: clicca «Cartella».", "Un nome chiaro ti aiuta a ritrovarla fra un mese."},
        {"Butta lo scarabocchio: trascinalo sul Cestino.", "Nel cestino le cose aspettano: non sono ancora cancellate."},
        {"Ci hai ripensato! Apri il Cestino.", "Finché non svuoti il cestino, puoi sempre riprendere le cose."}},
        {{IC_IMMAGINE, "File", "un lavoro salvato, con un nome"}, {IC_APRI, "Cartella", "tiene insieme i file"}, {IC_TOGLI, "Cestino", "li tiene finché non lo svuoti"}}, "Fallo davvero in I miei lavori: funziona proprio così."},
    {"Copia e incolla", "tra i programmi", IC_COPIA, 7, {
        {"Clicca il razzo nel disegno, per sceglierlo.", "Prima si sceglie, poi si dice che cosa fare."},
        {"Copialo: tieni premuto Ctrl e premi C.", "La copia aspetta negli appunti, anche se non la vedi. Il razzo resta dov’era."},
        {"Clicca il fumetto e incolla: Ctrl e V.", "Ora i razzi sono due. Puoi incollare ancora, tutte le volte che vuoi."},
        {"Il pesce è nel posto sbagliato! Cliccalo e taglialo: Ctrl e X.", "Taglia è come Copia, ma toglie la cosa da dov’era."},
        {"Clicca il mare e incolla il pesce: Ctrl e V.", "Taglia e incolla sposta una cosa da un programma all’altro."},
        {"Oh no, è sparito tutto! Torna indietro con Ctrl e Z.", "Ctrl e Z annulla l’ultimo passo in tutti i programmi. Così puoi provare senza paura."},
        {"La tua casa può fare da sfondo! Clicca «Sfondo».", "Una foto di Architetto diventa lo sfondo di un disegno, di un cartone o di un fumetto."}},
        {{IC_COPIA, "Ctrl + C", "copia, Ctrl + X taglia"}, {IC_INCOLLA, "Ctrl + V", "incolla dove vuoi"}, {IC_ANNULLA, "Ctrl + Z", "torna indietro di un passo"}}, "Prova: fai una casa in Architetto e usala come sfondo in Disegno."},
    {"Scrivere", "una lettera, un racconto", IC_TESTO, 5, {
        {"Comincia la lettera: scrivi «Cara nonna,»", "Le lettere vanno dove lampeggia la lineetta rossa."},
        {"Vai a capo con Invio e scrivi «ti voglio bene!»", "Il punto esclamativo è sul tasto 1, insieme a Maiusc."},
        {"Scegli la parola «bene»: un doppio clic sopra.", "Puoi anche trascinare il mouse sopra le parole, come un evidenziatore."},
        {"Falla più scura: premi Ctrl e B.", "Si chiama grassetto. Si cambia solo quello che hai scelto."},
        {"Adesso salva la lettera: Ctrl e S.", "Salva spesso: se si spegne tutto, quello che hai salvato c’è ancora."}},
        {{IC_TESTO, "Doppio clic", "sceglie una parola"}, {IC_GRASSETTO, "Ctrl + B", "la fa più scura"}, {IC_SALVA, "Ctrl + S", "salva il lavoro"}}, "Apri Scrivi e fai una lettera vera."},
    {"Trovare le cose", "nome, data, ricerca", IC_LENTE, 5, {
        {"Dov’è il drago? Clicca «Cerca» e scrivi «drago».", "Bastano le prime lettere del nome. Perciò conviene dare nomi chiari."},
        {"Svuota la ricerca con il tasto Cancella: tornano tutti.", "Se una cartella sembra vuota, guarda se c’è una parola in Cerca."},
        {"Mettili in ordine di nome: clicca «Per data».", "Dalla A alla Z, come nel dizionario."},
        {"Qual è il più nuovo? Rimetti l’ordine di data e clicca il primo.", "Con la data ritrovi subito quello che hai fatto per ultimo."},
        {"Cerca solo la musica: clicca «Film e musica», poi la canzone.", "Meno cose da guardare, meno tempo per trovare."}},
        {{IC_LENTE, "Cerca", "scrivi un pezzo del nome"}, {IC_TESTO, "Per nome", "dalla A alla Z"}, {IC_STELLA, "Per data", "prima i più nuovi"}}, "Cerca e l’ordine ci sono anche in I miei lavori."},
    {"Al sicuro", "password e trucchi", IC_SCUDO, 6, {
        {"Quale password è più difficile da indovinare?", "Tre parole a caso e un numero: è lunga, ma si ricorda facilmente."},
        {"Un amico ti chiede la tua password. Che cosa fai?", "La password è come la chiave di casa: non si presta."},
        {"Leggi bene questa finestra. Che cosa fai?", "Giusto! Nessuno regala telefoni così. Vogliono il tuo nome o i tuoi soldi."},
        {"In un gioco uno sconosciuto ti chiede dove abiti.", "Nome, scuola, indirizzo e foto sono cose tue. Raccontarlo a un grande è sempre giusto."},
        {"Hai una foto buffa di un compagno. La mandi a tutti?", "Una foto mandata non torna più indietro. Prima si chiede."},
        {"Leggi su Internet: «I gatti hanno davvero sette vite». È vero?", "Una cosa può essere scritta bene e non essere vera. Controlla in due posti."}},
        {{IC_CHIUSO, "Password", "lunga, e non si dice"}, {IC_NO, "Finestre strane", "si chiudono"}, {IC_CASA, "Un dubbio?", "chiedi a un grande"}}, "Queste regole valgono dappertutto: computer, telefono e giochi."},
};
typedef struct { const char *a[3], *why[3]; const char *pic; } Quiz;    /* the first answer is the right one */
static const Quiz QUIZ[6] = {
    {{"zebra-pizza-luna-42", "123456", "Fido, il nome del cane"}, {"", "È la prima che provano tutti.", "Il nome del cane lo sanno in tanti."}, "fumetti_o_chiave"},
    {{"Non la dico: la sanno solo i grandi di casa", "Gliela dico, è un amico", "La scrivo sul banco, così la vede"}, {"", "Può scappargli detta, anche senza volere.", "Così la legge chiunque passa."}, "fumetti_p_gatto1"},
    {{""}, {""}, ""},
    {{"Non rispondo e lo racconto a un grande", "Gli dico solo la via", "Prima gli chiedo dove abita lui"}, {"", "Con la via si arriva a casa tua.", "Può inventare tutto: non sai chi è davvero."}, "fumetti_p_alieno0"},
    {{"No: prima chiedo a chi è nella foto", "Sì, fa ridere", "La mando solo a dieci amici"}, {"", "Chi è nella foto può restarci male.", "Ognuno può mandarla ad altri dieci."}, "fumetti_o_telefono"},
    {{"Controllo in un libro o con un grande", "Sì, perché c’è scritto", "Sì, piace a mille persone"}, {"", "Su Internet chiunque può scrivere tutto.", "Anche le cose false piacciono a molti."}, "fumetti_p_gatto5"},
};

typedef struct { SDL_Surface *s; const char *name; int x, y, w, h, on, home; } Thing;      /* home: the number of its place or window */
typedef struct { const char *name, *pic; int kind, where, day; } File;                      /* kind 0 picture, 1 film or music; where: -1 at the top, a folder, or 9 the bin */
typedef struct { SDL_Rect r; const char *title; SDL_Surface *s; int open, icon; } Win;
static Item items[60];
static int nitems, hover = -1, mode, les, step, good, mask, sel_menu, again = 1;
static int phase, cnt, val, drag = -1, dx, dy, last_click = -1, wrong, order[3];
static Uint32 click_at, step_at, touched, good_at;
static Thing th[MAXTH];
static int nth;
static char typed[120], target[60], find_[24], folder4[28];
static SDL_Surface *plain, *home_[2], *back_[2], *page, *scenes[2], *folder_[2];
static TTF_Font *f12, *f36;
static int mx, my, ctrl_on;
static Uint8 lit[96];
static File fl[16];
static int nfl, side, in_ = -1, by_name, finding, asking, fsel;
static Win wn[3];
static int zo[3], nwn;
static struct { int kind, x0, y0, x1, y1; } gh;                  /* the little ghost pointer: 0 none, 1 click, 2 double click, 3 drag, 4 right click, 5 only moves */

static int in(int x, int y, SDL_Rect r) { return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h; }
static void rb(SDL_Surface *to, int x, int y, int w, int h, int r, Uint32 c)           /* a full box with round corners, quick also when big */
{
    if (r * 2 > h) r = h / 2;
    if (r * 2 > w) r = w / 2;
    Uint32 k = rgb(to, c);
    for (int v = 0; v < h; v++) {
        double d = v < r ? r - v - .5 : v >= h - r ? v - (h - r) + .5 : 0, e = d > 0 ? r - sqrt(SDL_max(0, r * r - d * d)) : 0;
        int i = (int)ceil(e);
        SDL_FillRect(to, &(SDL_Rect){x + i, y + v, w - 2 * i, 1}, k);
        if (i > 0 && y + v >= 0 && y + v < to->h) for (int q = 0; q < 2; q++) { int u = q ? x + w - i : x + i - 1; if (u >= 0 && u < to->w) { Uint32 *o = (Uint32 *)((Uint8 *)to->pixels + (y + v) * to->pitch) + u; *o = mix(*o, c, (unsigned)((i - e) * 255)); } }
    }
}
static void add(int kind, int arg, SDL_Rect r) { if (nitems < (int)SDL_arraysize(items)) items[nitems++] = (Item){r, kind, arg}; }
#define is_hover() (hover == nitems)
static SDL_Surface *art(const char *n, int w, int h) { SDL_Surface *s = pic(n), *t = s ? smaller(s, w, h) : NULL; if (t != s) SDL_FreeSurface(s); return t; }
static SDL_Surface *kept_art(const char *n, int w, int h)        /* the same small pictures are asked for again and again */
{
    static struct { char n[32]; int w; SDL_Surface *s; } k[40];
    for (int i = 0; i < 40; i++) { if (!*k[i].n) { snprintf(k[i].n, sizeof k[i].n, "%s", n); k[i].w = w; return k[i].s = art(n, w, h); } if (k[i].w == w && !strcmp(k[i].n, n)) return k[i].s; }
    return NULL;
}
static void thing(const char *n, int x, int y, int w, int home, const char *name) { if (nth < MAXTH) th[nth++] = (Thing){.s = art(n, w, w * 5 / 4), .name = name, .x = x, .y = y, .home = home}; Thing *t = &th[nth - 1]; if (t->s) { t->w = t->s->w; t->h = t->s->h; } }
static void drop_things(void) { for (int i = 0; i < nth; i++) SDL_FreeSurface(th[i].s); nth = 0; }
static int thing_at(int x, int y) { for (int i = nth - 1; i >= 0; i--) if (th[i].on != 9 && in(x, y, (SDL_Rect){th[i].x, th[i].y, th[i].w, th[i].h})) return i; return -1; }

/* ---------------------------------------------------------------- what is finished */
static void load_mask(void) { char p[600]; int v = 0, m = 0; p_path(p, sizeof p, ".computer"); FILE *f = fopen(p, "r"); if (f) { if (fscanf(f, "%d %d", &v, &m) == 2 && v == 1) mask = m & 255; fclose(f); } }
static void save_mask(void)
{
    char p[600], t[620];
    p_path(p, sizeof p, ".computer"); snprintf(t, sizeof t, "%s.tmp", p);
    FILE *f = fopen(t, "w");
    if (!f) return;
    int ok = fprintf(f, "1 %d\n", mask) > 0 && !fflush(f) && !fsync(fileno(f));
    if (fclose(f) || !ok || rename(t, p)) unlink(t);
}
static int ndone(void) { int n = 0; for (int i = 0; i < NLES; i++) n += mask >> i & 1; return n; }
static int next_les(void) { for (int i = 0; i < NLES; i++) if (!(mask >> i & 1)) return i; return -1; }

/* ---------------------------------------------------------------- the start of every step */
static void files(void)
{
    static const File A[] = {{"Razzo", "cartoni_p_razzo0", 0, -1, 9}, {"Farfalla", "cartoni_p_farfalla0", 0, -1, 8}, {"Scarabocchio", "", 0, -1, 7}, {"Dinosauro", "cartoni_p_dino0", 0, -1, 6}, {"Ufo", "cartoni_p_ufo0", 0, 0, 5}, {"Pianeti", "cartoni_f_spazio", 0, 0, 4}, {"Torta", "fumetti_o_torta", 0, 1, 3}};
    static const File B[] = {{"Pesce", "cartoni_p_pesce0", 0, -1, 7}, {"Drago", "fumetti_p_drago0", 0, -1, 3}, {"Auto", "cartoni_p_auto0", 0, -1, 10}, {"Ninna nanna", "", 1, -1, 5}, {"Gelato", "fumetti_o_gelato", 0, -1, 9}, {"Uccello", "cartoni_p_uccello0", 0, -1, 2},
        {"Castello", "cartoni_f_castello", 0, -1, 4}, {"Film del gatto", "fumetti_p_gatto4", 1, -1, 8}, {"Nonna", "fumetti_p_nonna0", 0, -1, 6}, {"Regalo", "fumetti_o_regalo", 0, -1, 1}, {"Mare", "cartoni_f_mare", 0, -1, 11}};
    if (les == FILES) { nfl = 7; memcpy(fl, A, sizeof A); if (step > 0) fl[0].where = 0; if (step == 5) fl[2].where = 9; side = in_ = 0; in_ = step == 2 ? 0 : -1; }
    else { nfl = 11; memcpy(fl, B, sizeof(File) * 11); side = 0; in_ = -1; by_name = step == 3; if (step != 1) *find_ = 0; else snprintf(find_, sizeof find_, "drago"); }
    finding = step == 1 && les == FIND; asking = 0; fsel = -1;
}
static void begin(int l, int s)
{
    les = l; step = s; mode = STEP; good = phase = cnt = val = wrong = 0; drag = last_click = -1; hover = -1; again = 1;
    step_at = touched = SDL_GetTicks();
    drop_things(); *typed = *target = 0; memset(lit, 0, sizeof lit); toast_end = 0; gh.kind = 0;
    if (l == MOUSE) {
        if (s == 0) { static const int X[5] = {90, 640, 330, 180, 560}, Y[5] = {160, 190, 260, 370, 380}; for (int i = 0; i < 5; i++) th[nth++] = (Thing){.x = X[i], .y = Y[i], .w = 60, .h = 60}; }
        if (s == 1) for (int i = 0; i < 6; i++) th[nth++] = (Thing){.x = 70 + i * 115, .y = 170 + i * 67 % 130, .w = 76, .h = 92, .home = i};
        if (s == 2) thing("fumetti_o_regalo", 300, 190, 200, 0, NULL), thing("fumetti_p_gatto2", 310, 170, 180, 1, NULL), th[1].on = 9;
        if (s == 3) { static const char *N[4] = {"cartoni_p_razzo0", "cartoni_p_pesce0", "cartoni_p_dino0", "cartoni_p_auto0"}; static const int S[4] = {2, 0, 3, 1}; for (int i = 0; i < 4; i++) thing(N[i], 60 + i * 180, 340, 118, S[i], NULL); }
        if (s == 5) thing("fumetti_p_gatto0", 230, 170, 190, 0, NULL);
    } else if (l == KEYS) {
        static const char *T[5] = {"gatto", "Luna", "il mio gatto", "ciao\ncome va", "gatto"};
        if (s < 5) snprintf(target, sizeof target, "%s", T[s]);
        if (s == 4) snprintf(typed, sizeof typed, "gattooooo");
        if (s == 5) val = 0;                    /* the place of the cat: 5 x 2 */
    } else if (l == WINDOWS) {
        SDL_Rect a = {210, 140, 270, 190};
        nwn = s == 3 ? 2 : s == 4 ? 3 : 1;
        for (int i = 0; i < 3; i++) zo[i] = i;
        wn[0] = (Win){a, "Foto", scenes[0], s > 0, IC_IMMAGINE};
        if (s == 2) wn[0].r = (SDL_Rect){170, 134, 240, 170};
        if (s >= 3) { wn[0] = (Win){{190, 136, 330, 230}, "Gatto", scenes[1], 1, IC_IMMAGINE}; wn[1] = (Win){{300, 190, 340, 240}, "Mare", scenes[0], 1, IC_IMMAGINE}; wn[2] = (Win){{420, 142, 260, 170}, "Musica", NULL, 1, IC_MUSICA}; }
    } else if (l == FILES || l == FIND) files();
    else if (l == COPY) {
        thing("cartoni_p_razzo0", 60, 200, 110, 0, "razzo"); thing("cartoni_p_pesce0", 230, 290, 110, 0, "pesce"); thing("cartoni_p_farfalla0", 230, 180, 80, 0, "farfalla");
        if (s >= 3 && s != 5) val = -1;
        if (s == 1) th[0].on = 1;
        if (s == 2) val = 1;                    /* what lies in the clipboard: 1 rocket, 2 fish */
        if (s == 4) { th[1].on = 9; val = 2; }
        if (s == 5) for (int i = 0; i < 3; i++) th[i].on = 9;
        if (s == 6) { drop_things(); thing("cartoni_p_dino0", 636, 180, 110, 0, NULL); thing("cartoni_p_farfalla0", 650, 330, 80, 0, NULL); }
    } else if (l == WRITE) {
        static const char *T[2] = {"Cara nonna,", "Cara nonna,\nti voglio bene!"};
        snprintf(target, sizeof target, "%s", T[SDL_min(s, 1)]);
        if (s == 1) snprintf(typed, sizeof typed, "%s", T[0]);
        if (s > 1) snprintf(typed, sizeof typed, "%s", T[1]);
        if (s == 2) val = -1;
        if (s == 3) val = 4;                    /* the chosen word: the fifth */
    } else if (l == SAFE) for (int i = 0; i < 3; i++) order[i] = (i + (s * 2 + 1)) % 3;
}
static void win_step(void)
{
    if (good) return;
    good = 1; good_at = SDL_GetTicks(); again = 1; toast_end = 0; drag = -1; suono(SU_GOOD);
    if (step == L[les].n - 1) { if (!(mask >> les & 1)) { mask |= 1 << les; save_mask(); } fatto("computer"); }
}
static void go_on(void) { if (step + 1 < L[les].n) begin(les, step + 1); else { mode = END; hover = -1; again = 1; drop_things(); suono(SU_WIN); } }

/* ---------------------------------------------------------------- pieces of the pages */
static void tick(int cx, int cy, int r) { disc(scr, cx, cy, r, GREEN); if (r > 14) aiuto_icon(scr, IC_SI, cx - 12, cy - 12, 24, 0xffffff); else aiuto_icon(scr, IC_SI, cx - 12, cy - 12, 24, 0xffffff); }
static void pill(int kind, int arg, SDL_Rect r, int icon, const char *say, Uint32 c)
{
    int w;
    TTF_SizeUTF8(f18, say, &w, NULL);
    if (is_hover()) rb(scr, r.x - 3, r.y - 3, r.w + 6, r.h + 6, r.h / 2 + 3, c == 0xffffff ? SUN : 0xffffff);
    rb(scr, r.x, r.y, r.w, r.h, r.h / 2, c);
    int x = r.x + (r.w - w - (icon >= 0 ? 30 : 0)) / 2;
    if (icon >= 0) { aiuto_icon(scr, icon, x, r.y + r.h / 2 - 12, 24, INK); x += 30; }
    aiuto_text(scr, f18, say, x, r.y + r.h / 2 - 11, INK, 0);
    add(kind, arg, r);
}
static void dots(int x0, int y0, int x1, int y1, Uint32 c) { double l = hypot(x1 - x0, y1 - y0); for (double k = 0; k < l; k += 13) disc(scr, x0 + (x1 - x0) * k / l, y0 + (y1 - y0) * k / l, 2.6, c); }
static void dash_box(SDL_Rect r, Uint32 c) { for (int x = r.x; x < r.x + r.w; x += 16) { box(scr, (SDL_Rect){x, r.y, 9, 3}, c); box(scr, (SDL_Rect){x, r.y + r.h - 3, 9, 3}, c); } for (int y = r.y; y < r.y + r.h; y += 16) { box(scr, (SDL_Rect){r.x, y, 3, 9}, c); box(scr, (SDL_Rect){r.x + r.w - 3, y, 3, 9}, c); } }
static void hint(int kind, int x0, int y0, int x1, int y1) { gh.kind = kind; gh.x0 = x0; gh.y0 = y0; gh.x1 = x1; gh.y1 = y1; }
static void pointer(int x, int y)               /* an arrow, white with a dark border */
{
    for (int q = 0; q < 2; q++) {
        Uint32 c = q ? 0xffffff : 0x22093a;
        int o = q ? 0 : 2;
        for (int v = -o; v <= 22 + o; v++) { int w = v < 17 ? (int)(v * .72) + 1 + o : (int)((23 + o - v) * 1.6); if (v < 0) w = o; box(scr, (SDL_Rect){x - o, y + v, SDL_max(1, w + (q ? 0 : 1)), 1}, c); }
        for (int v = 14; v <= 27 + o; v++) box(scr, (SDL_Rect){x + 5 + (v - 14) / 2 - o, y + v, 5 + 2 * o, 1}, c);
    }
}
static void draw_ghost(void)
{
    Uint32 t = SDL_GetTicks();
    if (mode != STEP || !gh.kind || good || drag >= 0 || toast_end || t - touched < 3500) return;
    double p = (t - touched - 3500) % 3200 / 1000., k = SDL_clamp((p - .3) / 1.3, 0, 1);
    k = k * k * (3 - 2 * k);
    int x = gh.x0 + (int)((gh.x1 - gh.x0) * k), y = gh.y0 + (int)((gh.y1 - gh.y0) * k), press = gh.kind == 3 ? p > .2 && p < 1.8 : gh.kind == 5 ? 0 : (p > 1.8 && p < 2.05) || (gh.kind == 2 && p > 2.2 && p < 2.45);
    if (gh.kind == 3) dots(gh.x0, gh.y0, gh.x1, gh.y1, 0x2f7de0);
    if (press) { disc(scr, x, y, 17, 0x2f7de0); disc(scr, x, y, 13, 0xffffff); }
    pointer(x, y);
    if (gh.kind != 5) aiuto_mouse(scr, gh.kind == 4 ? 3 : 1, x + 20, y + 10, 36, 0x22093a, press ? 0xff7a3d : SUN);
}
static void caps(const char *a, const char *b, int icon, int down)                     /* the two keys of a shortcut, big */
{
    const char *k[2] = {a, b};
    int x = 588;
    for (int i = 0; i < 2; i++) {
        int w = i ? 46 : 66, on = down >> i & 1;
        rb(scr, x, 71, w, 36, 9, on ? 0xe09a1c : 0xb9a5d6); rb(scr, x, 71, w, 32, 9, on ? SUN : 0xffffff);
        aiuto_text(scr, f18, k[i], x + w / 2, 76, INK, 1);
        x += w + 8;
    }
    if (icon >= 0) { disc(scr, x + 26, 88, 18, 0xffffff); aiuto_icon(scr, icon, x + 14, 76, 24, INK); }
}
static void strip(void)
{
    const Step *s = &L[les].s[step];
    char n[8];
    const char *w = s->say;
    if (!good && les == FILES && step == 3 && asking) w = "Scrivi il nome, per esempio «Animali», e premi Invio.";
    if (!good && les == FILES && step == 5 && side == 3) w = fsel < 0 ? "Clicca lo scarabocchio per sceglierlo." : "Ora clicca «Rimetti a posto».";
    if (!good && les == COPY && step == 2 && phase) w = "Bene, sei nel fumetto. Ora Ctrl e V.";
    if (!good && les == COPY && step == 3 && phase) w = "Il pesce è scelto. Ora Ctrl e X.";
    if (!good && les == COPY && step == 4 && phase) w = "Bene, sei nel mare. Ora Ctrl e V.";
    if (!good && les == COPY && step == 6 && phase) w = phase == 1 ? "Scegli la tua casa." : "Ora decora: trascina il dinosauro o la farfalla sul disegno.";
    if (!good && les == FIND && step == 0 && finding) w = "Ora scrivi «drago» con la tastiera.";
    if (!good && les == FIND && step == 3 && !by_name) w = "Il più nuovo è il primo in alto a sinistra: cliccalo.";
    if (!good && les == FIND && step == 4 && side == 2) w = "Ecco: clicca la canzone.";
    rb(scr, 20, 64, 760, 46, 16, good ? 0x1f7a4b : DEEP);
    if (good) tick(43, 87, 16); else { disc(scr, 43, 87, 16, SUN); snprintf(n, sizeof n, "%d", step + 1); text(f20, n, 43, 75, DARK, 1, 0); }
    if (good) {
        int wide, l = aiuto_para(NULL, f16, s->good, 0, 0, 560, 19, 0, &wide);
        aiuto_para(scr, f16, s->good, 70, l > 1 ? 68 : 78, 560, 19, 0xffffff, NULL);
        pill(K_NEXT, 0, (SDL_Rect){650, 69, 122, 36}, IC_AVANTI, "Avanti", SUN);
        return;
    }
    static const struct { int l, s; const char *b; int icon; } C[] = {{COPY, 1, "C", IC_COPIA}, {COPY, 2, "V", IC_INCOLLA}, {COPY, 3, "X", IC_TAGLIA}, {COPY, 4, "V", IC_INCOLLA}, {COPY, 5, "Z", IC_ANNULLA}, {WRITE, 3, "B", IC_GRASSETTO}, {WRITE, 4, "S", IC_SALVA}};
    int room = 700;
    for (size_t i = 0; i < SDL_arraysize(C); i++) if (C[i].l == les && C[i].s == step) { room = 510; caps("Ctrl", C[i].b, C[i].icon, ctrl_on); }
    int tw;
    TTF_SizeUTF8(f20, w, &tw, NULL);
    if (tw <= room) text(f20, w, 70, 75, WHITE, 0, 0);
    else { TTF_SizeUTF8(f18, w, &tw, NULL); if (tw <= room) text(f18, w, 70, 77, WHITE, 0, 0); else aiuto_para(scr, f16, w, 70, 68, room, 19, 0xffffff, NULL); }
}
static SDL_Rect window_box(SDL_Rect r, const char *title, int icon, int front)          /* gives the place of its red X */
{
    rb(scr, r.x - 2, r.y - 2, r.w + 4, r.h + 6, 16, front ? 0x22093a : 0x5a3a78);
    rb(scr, r.x, r.y, r.w, r.h, 14, 0xffffff);
    rb(scr, r.x, r.y, r.w, 40, 14, front ? 0xd9c8f1 : 0xe9e2f2); box(scr, (SDL_Rect){r.x, r.y + 24, r.w, 14}, front ? 0xd9c8f1 : 0xe9e2f2); box(scr, (SDL_Rect){r.x, r.y + 38, r.w, 2}, 0xffffff);
    aiuto_icon(scr, icon, r.x + 12, r.y + 7, 24, INK);
    text(f18, title, r.x + 44, r.y + 9, DARK, 0, r.w - 90);
    SDL_Rect x = {r.x + r.w - 38, r.y + 5, 30, 30};
    disc(scr, x.x + 15, x.y + 15, 14, 0xe24a58); aiuto_icon(scr, IC_NO, x.x + 3, x.y + 3, 24, 0xffffff);
    return x;
}

/* ---------------------------------------------------------------- the keyboard of the Eee PC, as in "Prova i tasti" */
static int want_key(char c, int *shift)         /* the key for a letter of the target */
{
    *shift = (c >= 'A' && c <= 'Z') || c == '!';
    return tasto_code(c >= 'a' && c <= 'z' ? (SDL_Scancode)(SDL_SCANCODE_A + c - 'a') : c >= 'A' && c <= 'Z' ? (SDL_Scancode)(SDL_SCANCODE_A + c - 'A') : c == ' ' ? SDL_SCANCODE_SPACE : c == '\n' ? SDL_SCANCODE_RETURN : c == ',' ? SDL_SCANCODE_COMMA : SDL_SCANCODE_1);
}
static void keyboard(void)
{
    int ask = -1, sh = 0, n = (int)strlen(typed);
    if (!good) {
        if (les == KEYS && step == 4) ask = tasto_code(SDL_SCANCODE_BACKSPACE);
        else if (*target && !strncmp(typed, target, (size_t)n) && target[n]) ask = want_key(target[n], &sh);
        else if (*target && target[n]) ask = tasto_code(SDL_SCANCODE_BACKSPACE);
    }
    rb(scr, 20, 256, 760, 214, 18, DEEP);
    for (int i = 0; i < NTASTI; i++) {
        const Tasto *t = &TASTI[i];
        int x = 34 + t->x0 * 732 / 1500 + 2, w = 34 + t->x1 * 732 / 1500 - 2 - x, h = t->row ? 30 : 22, y = 265 + (t->row ? 26 + (t->row - 1) * 34 : 0);
        int a = i == ask || (sh && t->code == SDL_SCANCODE_LSHIFT) || (les == KEYS && step == 5 && !good && (t->code == SDL_SCANCODE_UP || t->code == SDL_SCANCODE_DOWN || t->code == SDL_SCANCODE_LEFT || t->code == SDL_SCANCODE_RIGHT));
        if (lit[i]) rb(scr, x - 3, y - 3, w + 6, h + 6, 9, 0xffffff); else if (a) rb(scr, x - 3, y - 3, w + 6, h + 6, 9, SUN);
        rb(scr, x, y, w, h, 6, lit[i] ? 0xe09a1c : 0xb9a5d6); rb(scr, x, y, w, h - 3, 6, lit[i] ? SUN : a ? 0xfff0c2 : 0xffffff);
        if (t->icon >= 0) aiuto_icon(scr, t->icon, x + w / 2 - 12, y + h / 2 - 13, 24, INK);
        else { TTF_Font *f = t->row && (!t->say[1] || (t->say[0] & 0x80)) ? f15 : f12; aiuto_text(scr, f, t->say, x + w / 2, y + (h - 3) / 2 - TTF_FontHeight(f) / 2, INK, 1); }
    }
}
static void type_line(TTF_Font *f, int x, int y, int lh, int bold)                     /* what is typed, and pale what is still missing */
{
    int n = (int)strlen(typed), x0 = x, w, wr = 0, word = 0, wx = x;
    char c[2] = "";
    int cx = x, cy = y, over = les == KEYS && step == 4, len = SDL_max(n, over ? 0 : (int)strlen(target));
    for (int i = 0; i <= len; i++) {
        if (i == n) { cx = x; cy = y; }
        if (i == len) break;
        char q = i < n ? typed[i] : target[i];
        if (i < n && !over && q != target[i]) wr = 1;
        if (q == '\n') { if (i >= n) aiuto_icon(scr, IC_INVIO, x + 4, y + 4, 24, 0xc9b6e2); x = x0; y += lh; word++; wx = x; continue; }
        c[0] = q; TTF_SizeUTF8(f, c, &w, NULL);
        if (q == ' ') { word++; }
        else if (i && (typed[i - 1] == ' ' || typed[i - 1] == '\n')) wx = x;
        if (les == WRITE && step >= 2 && i < n) {       /* the words can be chosen */
            if (q != ' ' && val == word && step < 4 && !(step == 3 && good)) box(scr, (SDL_Rect){x, y - 1, w, lh - 4}, 0xd9c3f5);
            if (q != ' ' && step == 2 && !good) { int k = -1; for (int j = 0; j < nitems; j++) if (items[j].kind == K_FIND && items[j].arg == word) k = j; if (k < 0) add(K_FIND, word, (SDL_Rect){wx, y - 2, w, lh}); else items[k].r.w = x + w - items[k].r.x; }
        }
        int b = bold && word == 4 && q != ' ';
        aiuto_text(scr, f, c, x, y, i >= n ? 0xcbbadd : wr || (over && i >= 5) ? 0xe23c36 : b ? 0x120418 : 0x2b1145, 0);
        if (b) aiuto_text(scr, f, c, x + 1, y, 0x120418, 0);
        x += w + b;
    }
    if (!good && !(les == WRITE && step >= 2) && SDL_GetTicks() / 530 % 2 == 0) box(scr, (SDL_Rect){cx, cy, 3, TTF_FontHeight(f)}, 0xe23c36);
}

/* ---------------------------------------------------------------- the pages of the lessons */
static void panel(Uint32 c) { rb(scr, PX, PY, PW, PH, 18, c); }
static void draw_mouse(void)
{
    if (step == 0) {
        panel(DEEP);
        int next = -1;
        for (int i = 0; i < nth; i++) { Thing *t = &th[i]; if (!t->on && next < 0) next = i; disc(scr, t->x + 30, t->y + 30, 30, t->on ? SUN : 0x59237c); aiuto_icon(scr, IC_STELLA, t->x + 12, t->y + 12, 36, t->on ? 0x9a5a00 : 0xb9a2ff); }
        if (next >= 0) hint(5, 400, 420, th[next].x + 30, th[next].y + 30);
    } else if (step == 1) {
        static const Uint32 C[6] = {0xe23c36, 0x3aa7ea, 0xffc93c, 0x2fa866, 0xf062b8, 0x8a55f0};
        panel(0xbfe6fb);
        int next = -1;
        for (int i = 0; i < nth; i++) { Thing *t = &th[i]; if (t->on == 9) continue; next = i; int cx = t->x + 38, cy = t->y + 40; for (int v = 0; v < 60; v++) box(scr, (SDL_Rect){cx + (int)(3 * sin(v * .12)), cy + 38 + v, 2, 1}, 0x6b7a94); disc(scr, cx, cy, 38, C[t->home]); disc(scr, cx, cy + 40, 6, C[t->home]); disc(scr, cx - 13, cy - 14, 8, 0xffffff); }
        if (next >= 0) hint(1, 400, 440, th[next].x + 38, th[next].y + 40);
    } else if (step == 2) {
        panel(0xf4ecfb);
        if (good) for (int i = 0; i < 26; i++) disc(scr, 60 + i * 137 % 690, 140 + i * 71 % 310, 5 + i % 4, (Uint32[]){0xe23c36, 0x3aa7ea, 0xffc93c, 0x2fa866, 0xf062b8}[i % 5]);
        put(th[good].s, scr, th[good].x, good ? 190 : th[0].y);
        hint(2, 600, 440, 400, 300);
    } else if (step == 3) {
        panel(0xf4ecfb);
        for (int i = 0; i < nth; i++) {         /* the shadows above */
            Thing *t = &th[i];
            int x = 60 + t->home * 180;
            if (!t->on) { SDL_SetSurfaceColorMod(t->s, 60, 20, 90); SDL_SetSurfaceAlphaMod(t->s, 90); put(t->s, scr, x, 150); SDL_SetSurfaceColorMod(t->s, 255, 255, 255); SDL_SetSurfaceAlphaMod(t->s, 255); }
        }
        for (int q = 0; q < 2; q++) for (int i = 0; i < nth; i++) if ((i == drag) == q) put(th[i].s, scr, th[i].x, th[i].y);
        for (int i = 0; i < nth; i++) if (!th[i].on) { hint(3, th[i].x + 59, th[i].y + 59, 60 + th[i].home * 180 + 59, 209); break; }
    } else if (step == 4) {
        SDL_Rect clip = {PX, PY, PW, PH};
        SDL_SetClipRect(scr, &clip);
        for (int y = 0; y < PH; y++) box(scr, (SDL_Rect){PX, PY + y, PW, 1}, mix(0x59c9f2, 0x0a2350, (unsigned)SDL_min(255, (val + y) * 255 / 1750)));
        int y = PY - val;
        static const char *F[3] = {"cartoni_p_pesce0", "cartoni_p_pesce1", "fumetti_o_forziere"};
        if (y > PY - 60) { box(scr, (SDL_Rect){PX, y - 20, PW, 50}, 0xffffff); text(f20, "Superficie", 400, y + 2, DARK, 1, 0); }
        for (int i = 0; i < 7; i++) { SDL_Surface *s = kept_art(F[i % 2], 70 + i % 3 * 30, 100); if (s) put(s, scr, PX + 60 + i * 271 % 600, y + 130 + i * 190); }
        for (int i = 0; i < 30; i++) if (y + 80 + i * 53 > PY + 8 && y + 80 + i * 53 < PY + PH - 8) disc(scr, PX + 20 + i * 173 % 720, y + 80 + i * 53, 3 + i % 4, 0xa9dcf7);
        box(scr, (SDL_Rect){PX, y + 1690, PW, 90}, 0xd9b26a);
        SDL_Surface *s = kept_art(F[2], 130, 140); if (s) put(s, scr, 335, y + 1590);
        char m[40]; snprintf(m, sizeof m, "%d metri", val / 14); rb(scr, 30, PY + 10, 96, 30, 15, 0x0a2350); text(f16, m, 78, PY + 15, WHITE, 1, 0);
        SDL_SetClipRect(scr, NULL);
        int top = PY + 8 + (PH - 76) * val / (1750 - PH); rb(scr, PX + PW - 14, top, 8, 60, 4, 0xffffff);
        gh.kind = 0; if (val >= 1750 - PH - 60) hint(1, 600, 400, 400, 420);
        else if (SDL_GetTicks() - touched > 3500) { aiuto_mouse(scr, 4, 700, PY + 150, 36, 0xffffff, SUN); aiuto_icon(scr, IC_GIU, 706, PY + 190, 24, 0xffffff); }
    } else {
        panel(0xf4ecfb);
        put(th[0].s, scr, th[0].x, th[0].y); if (nth > 1) put(th[1].s, scr, th[1].x, th[1].y);
        hint(4, 600, 440, th[0].x + 90, th[0].y + 120);
    }
}
static void draw_keys(void)
{
    rb(scr, 20, 118, 760, 130, 18, 0xffffff);
    if (step < 5) {
        SDL_Surface *s = kept_art(step == 1 ? "cartoni_f_spazio" : step == 3 ? "fumetti_p_drago1" : good ? "fumetti_p_gatto2" : "fumetti_p_gatto0", 140, 118);
        if (s) put(s, scr, 690 - s->w / 2, 183 - s->h / 2);
        if (step == 3) type_line(f36, 60, 134, 50, 0); else type_line(f36, 60, 160, 50, 0);
    } else {
        for (int i = 0; i < 10; i++) rb(scr, 150 + i % 5 * 100, 126 + i / 5 * 58, 94, 54, 10, i / 5 + i % 2 ? 0xf1e8fb : 0xe6d9f4);
        SDL_Surface *c = kept_art("fumetti_p_gatto0", 40, 50), *t = kept_art("fumetti_o_torta", 50, 50);
        if (t) put(t, scr, 150 + 4 * 100 + 22, 126 + 58 + 2);
        if (c) put(c, scr, 150 + val % 5 * 100 + 27 - (val == 9 ? 24 : 0), 126 + val / 5 * 58 + 2);
    }
    keyboard();
}
static const SDL_Rect GOAL = {430, 210, 270, 190};
static void draw_win(int i, int front)
{
    Win *w = &wn[i];
    SDL_Rect x = window_box(w->r, w->title, w->icon, front), in_r = {w->r.x + 8, w->r.y + 46, w->r.w - 16, w->r.h - 54};
    if (w->s) { SDL_Rect q = {0, 0, w->s->w, w->s->h}; if (q.w * in_r.h > q.h * in_r.w) { int k = q.h * in_r.w / in_r.h; q.x = (q.w - k) / 2; q.w = k; } else { int k = q.w * in_r.h / in_r.w; q.y = (q.h - k) / 2; q.h = k; } SDL_BlitScaled(w->s, &q, scr, &in_r); }
    else for (int k = 0; k < 5; k++) { rb(scr, in_r.x + 20 + k * 40, in_r.y + 40 - k * 37 % 30, 26, 60 + k * 37 % 30, 6, (Uint32[]){0xff7a59, 0xffd45c, 0x2fa866, 0x3aa7ea, 0x8a55f0}[k]); }
    if (step == 2) { disc(scr, w->r.x + w->r.w - 4, w->r.y + w->r.h - 4, 13, 0x2f7de0); disc(scr, w->r.x + w->r.w - 4, w->r.y + w->r.h - 4, 8, 0xffffff); }
    (void)x;
}
static void draw_windows(void)
{
    panel(0x3a7bb8);
    static const char *N[3] = {"Foto", "Musica", "Gioco"};
    static const int IC[3] = {IC_IMMAGINE, IC_MUSICA, IC_STELLA};
    for (int i = 0; i < 3; i++) {
        int y = 134 + i * 108;
        if (last_click == i && step == 0) rb(scr, 34, y - 6, 100, 100, 14, 0x6aa3d8);
        rb(scr, 54, y, 60, 60, 14, (Uint32[]){0xffd45c, 0xff8fd0, 0xb8f07a}[i]); aiuto_icon(scr, IC[i], 66, y + 12, 36, INK);
        text(f16, N[i], 84, y + 66, WHITE, 1, 0);
    }
    if (step == 1) { dash_box(GOAL, 0xffffff); }
    if (step == 2) dash_box((SDL_Rect){170, 134, 430, 306}, 0xffffff);
    for (int k = 0; k < nwn; k++) if (wn[zo[k]].open) { int top = 1; for (int j = k + 1; j < nwn; j++) if (wn[zo[j]].open) top = 0; draw_win(zo[k], top); }
    SDL_Rect r = wn[0].r;
    if (step == 0) hint(2, 300, 420, 84, 164);
    if (step == 1) hint(3, r.x + 130, r.y + 20, GOAL.x + 130, GOAL.y + 20);
    if (step == 2) hint(3, r.x + r.w - 4, r.y + r.h - 4, 596, 436);
    if (step == 3) hint(1, 600, 450, 230, 156);
    if (step == 4) { gh.kind = 0; for (int k = nwn - 1; k >= 0; k--) if (wn[zo[k]].open) { r = wn[zo[k]].r; hint(1, 560, 450, r.x + r.w - 23, r.y + 20); break; } }
}

/* the practice "I miei lavori", for the lessons Files and Finding */
static const char *FOLD[3] = {"Spazio", "Festa", folder4};
static int has(const char *name, const char *w) { for (; *name; name++) if (!strncasecmp(name, w, strlen(w))) return 1; return !*w; }
static int shown_files(int *out)                /* the files of this page, in order */
{
    int n = 0;
    for (int i = 0; i < nfl; i++) {
        File *f = &fl[i];
        if (side == 3 ? f->where != 9 : f->where == 9) continue;
        if (side == 0 && !*find_ && f->where != in_) continue;
        if (side == 1 && f->kind) continue;
        if (side == 2 && !f->kind) continue;
        if (*find_ && !has(f->name, find_)) continue;
        out[n++] = i;
    }
    for (int i = 1; i < n; i++) for (int k = i; k > 0 && (by_name ? strcmp(fl[out[k - 1]].name, fl[out[k]].name) > 0 : fl[out[k - 1]].day < fl[out[k]].day); k--) { int t = out[k]; out[k] = out[k - 1]; out[k - 1] = t; }
    return n;
}
static int nfolds(void) { return les == FILES && side == 0 && in_ < 0 && !*find_ ? *folder4 && step >= 3 ? 3 : 2 : 0; }
static SDL_Rect cell(int k) { return (SDL_Rect){192 + k % 5 * 117, 166 + k / 5 * 100, 108, 94}; }
static void draw_file(int i, int x, int y)
{
    static const char *DAY[12] = {"10 marzo", "2 aprile", "20 aprile", "5 maggio", "8 maggio", "12 maggio", "20 maggio", "3 giorni fa", "l’altro ieri", "ieri", "stamattina", "adesso"};
    File *f = &fl[i];
    if (fsel == i) rb(scr, x, y - 4, 108, 98, 12, 0xffe9ae);
    rb(scr, x + 13, y, 82, 58, 8, f->kind ? 0x59237c : 0xeef4ff); 
    if (f->kind) aiuto_icon(scr, *f->pic ? IC_FILM : IC_MUSICA, x + 36, y + 11, 36, SUN);
    else if (!*f->pic) for (int k = 0; k < 150; k++) { double a = k * .17; disc(scr, x + 54 + cos(a) * (8 + k * .17), y + 29 + sin(a * 1.3) * (6 + k * .11), 1.6, 0xe23c36); }
    else { SDL_Surface *s = kept_art(f->pic, 82, 54); if (s) put(s, scr, x + 54 - s->w / 2, y + 29 - s->h / 2); }
    text(f15, f->name, x + 54, y + 59, DARK, 1, 108);
    if (les == FIND) aiuto_text(scr, f12, DAY[f->day], x + 54, y + 77, SOFT, 1);
}
static void draw_files(void)
{
    static const char *S[4] = {"Tutti", "Disegni", "Film e musica", "Cestino"};
    static const int IC[4] = {IC_APRI, IC_IMMAGINE, IC_PLAY, IC_TOGLI};
    int f[16], n = shown_files(f), nf = nfolds();
    SDL_Rect w = {PX, PY, PW, PH};
    SDL_Rect x = window_box(w, in_ >= 0 && side == 0 ? FOLD[in_] : "I miei lavori", IC_APRI, 1);
    add(K_X, 0, x);
    if (les == FIND) {
        SDL_Rect s = {560, 123, 170, 30}, o = {410, 123, 140, 30};
        rb(scr, o.x - 2, o.y - 2, o.w + 4, o.h + 4, 17, is_hover() ? SUN : 0xffffff); rb(scr, o.x, o.y, o.w, o.h, 15, 0xffffff); aiuto_icon(scr, by_name ? IC_TESTO : IC_STELLA, o.x + 10, o.y + 3, 24, INK); text(f16, by_name ? "Per nome" : "Per data", o.x + 40, o.y + 5, DARK, 0, 0); add(K_SORT, 0, o);
        rb(scr, s.x - 2, s.y - 2, s.w + 4, s.h + 4, 17, finding || is_hover() ? SUN : 0xffffff); rb(scr, s.x, s.y, s.w, s.h, 15, 0xffffff); aiuto_icon(scr, IC_LENTE, s.x + 8, s.y + 3, 24, INK);
        text(f16, *find_ || finding ? find_ : "Cerca", s.x + 38, s.y + 5, *find_ ? DARK : (SDL_Color){139, 120, 166, 255}, 0, 120);
        if (finding && !good && SDL_GetTicks() / 530 % 2 == 0) { int tw = 0; if (*find_) TTF_SizeUTF8(f16, find_, &tw, NULL); box(scr, (SDL_Rect){s.x + 39 + tw, s.y + 5, 2, 20}, 0xe23c36); }
        add(K_FIND, 0, s);
    }
    box(scr, (SDL_Rect){PX, 158, 164, 298}, 0xf1e8fb); rb(scr, PX, 430, 164, 40, 14, 0xf1e8fb);
    for (int i = 0; i < 4; i++) {
        SDL_Rect r = {PX + 8, 166 + i * 42, 148, 36};
        int over = i == 3 && drag >= 0 && in(mx, my, r);
        if (side == i || is_hover() || over) rb(scr, r.x, r.y, r.w, r.h, 11, side == i || over ? SUN : 0xe0d0f3);
        aiuto_icon(scr, IC[i], r.x + 8, r.y + 6, 24, INK); text(f16, S[i], r.x + 38, r.y + 8, DARK, 0, 110);
        add(K_SIDE, i, r);
    }
    if (les == FILES && side == 0 && in_ < 0) pill(K_NEWF, 0, (SDL_Rect){PX + 12, 426, 140, 36}, IC_NUOVO, "Cartella", 0xffffff);
    for (int i = 0; i < nf; i++) {
        SDL_Rect r = cell(i);
        int over = drag >= 0 && in(mx, my, r), c = 0;
        for (int k = 0; k < nfl; k++) c += fl[k].where == i;
        if (over || is_hover()) rb(scr, r.x, r.y - 4, r.w, r.h + 4, 12, over ? 0xffe9ae : 0xf1e8fb);
        SDL_Surface *s = folder_[over]; if (s) put(s, scr, r.x + 54 - s->w / 2, r.y);
        text(f15, FOLD[i], r.x + 54, r.y + 59, DARK, 1, 108);
        char m[20]; snprintf(m, sizeof m, c == 1 ? "1 lavoro" : "%d lavori", c); aiuto_text(scr, f12, m, r.x + 54, r.y + 77, SOFT, 1);
        add(K_SIDE, 10 + i, r);
    }
    for (int k = 0; k < n; k++) {
        SDL_Rect r = cell(nf + k);
        if (f[k] == drag) continue;
        if (is_hover() && fsel != f[k]) rb(scr, r.x, r.y - 4, r.w, r.h + 4, 12, 0xf1e8fb);
        draw_file(f[k], r.x, r.y);
        add(K_ANSWER, f[k], r);
    }
    if (!n && !nf) text(f18, side == 3 ? "Il cestino è vuoto" : "Non trovo niente", 484, 290, DARK, 1, 0);
    if (side == 3 && fsel >= 0 && les == FILES) pill(K_PUTBACK, 0, (SDL_Rect){380, 416, 210, 42}, IC_INDIETRO, "Rimetti a posto", SUN);
    if (drag >= 0) { fsel = -1; draw_file(drag, mx - 54, my - 34); }
    gh.kind = 0;
    if (les == FILES) {
        SDL_Rect a = {0}, b = cell(0);
        for (int k = 0; k < n; k++) if (f[k] == (step == 0 ? 0 : 2)) a = cell(nf + k);
        if (step == 0 && a.w) hint(3, a.x + 54, a.y + 30, b.x + 54, b.y + 34);
        if (step == 1) hint(1, 600, 440, b.x + 54, b.y + 34);
        if (step == 2) hint(1, 400, 420, PX + 70, 186);
        if (step == 3 && !asking) hint(1, 400, 400, PX + 80, 446);
        if (step == 4 && a.w) hint(3, a.x + 54, a.y + 30, PX + 70, 312);
        if (step == 5) { if (side != 3) hint(1, 400, 420, PX + 70, 312); else if (fsel < 0) hint(1, 600, 420, 246, 200); else hint(1, 640, 340, 480, 440); }
    } else {
        if (step == 0 && !finding) hint(1, 500, 300, 640, 140);
        if (step == 2 || (step == 3 && by_name)) hint(1, 400, 300, 470, 140);
        if (step == 4) { if (side != 2) hint(1, 400, 420, PX + 70, 270); }
    }
    if (asking) {
        SDL_Rect r = {250, 220, 320, 130};
        rb(scr, r.x - 4, r.y - 4, r.w + 8, r.h + 8, 22, 0x22093a); rb(scr, r.x, r.y, r.w, r.h, 18, 0xffffff);
        text(f20, "Come si chiama la cartella?", 410, r.y + 18, DARK, 1, 0);
        rb(scr, r.x + 24, r.y + 60, r.w - 48, 44, 12, SUN); rb(scr, r.x + 27, r.y + 63, r.w - 54, 38, 10, 0xffffff);
        int tw = 0; if (*typed) { TTF_SizeUTF8(f20, typed, &tw, NULL); text(f20, typed, r.x + 38, r.y + 70, DARK, 0, 0); }
        if (SDL_GetTicks() / 530 % 2 == 0) box(scr, (SDL_Rect){r.x + 40 + tw, r.y + 70, 3, 24}, 0xe23c36);
        gh.kind = 0;
    }
}
/* the last step: a house from Architetto becomes the background. phase 0: the button, 1: choose the work, 2: put something on it */
static void draw_back(void)
{
    static const char *N[3] = {"Farfalla", "La mia casa", "Castello"}, *A[3] = {"cartoni_p_farfalla0", "esempio_architetto1", "esempio_mattoncini1"};
    window_box((SDL_Rect){PX, PY, PW, PH}, phase == 1 ? "Scegli lo sfondo" : "Disegno", phase == 1 ? IC_IMMAGINE : IC_MATITA, 1);
    if (phase == 1) {
        for (int i = 0; i < 3; i++) {
            SDL_Rect r = {60 + i * 234, 200, 212, 190};
            rb(scr, r.x, r.y, r.w, r.h, 16, is_hover() ? 0xffe9ae : 0xf1e8fb);
            SDL_Surface *s = kept_art(A[i], 188, 120); if (s) put(s, scr, r.x + 106 - s->w / 2, r.y + 74 - s->h / 2);
            text(f18, N[i], r.x + 106, r.y + 150, DARK, 1, 0); add(K_BACKS, i, r);
        }
        hint(1, 700, 440, 400, 290);
        return;
    }
    static const char *T[3] = {"Matita", "Timbri", "Sfondo"};
    static const int IC[3] = {IC_MATITA, IC_STELLA, IC_IMMAGINE};
    for (int i = 0; i < 3; i++) { SDL_Rect r = {34, 176 + i * 94, 84, 80}; rb(scr, r.x, r.y, r.w, r.h, 14, i == 2 && !phase && is_hover() ? SUN : 0xe6d9f4); aiuto_icon(scr, IC[i], r.x + 30, r.y + 14, 24, INK); text(f16, T[i], r.x + 42, r.y + 46, DARK, 1, 0); add(K_BACKS, 10 + i, r); }
    rb(scr, 134, 172, 480, 284, 12, 0xd9c8f1); box(scr, (SDL_Rect){138, 176, 472, 276}, 0xffffff);
    if (phase == 2) { SDL_Surface *s = kept_art("esempio_architetto1", 336, 200); if (s) SDL_BlitScaled(s, &(SDL_Rect){9, 0, 318, 186}, scr, &(SDL_Rect){138, 176, 472, 276}); }
    if (phase == 2) { for (int i = 0; i < nth; i++) put(th[i].s, scr, th[i].x, th[i].y); if (!good) hint(3, 690, 240, 420, 380); }
    else hint(1, 400, 320, 76, 404);
}
static void draw_copy(void)
{
    if (step == 6) { draw_back(); return; }
    SDL_Rect a = {20, 118, 340, 290}, b = {440, 118, 340, 290};
    int sea = step == 4;
    window_box(a, "Disegno", IC_MATITA, !phase || step == 3); window_box(b, sea ? "Il mio mare" : "Fumetto", sea ? IC_IMMAGINE : IC_FILM, phase && step != 3);
    SDL_Surface *s = scenes[sea ? 0 : 1];
    SDL_Rect q = {448, 164, 324, 236}; if (s) { SDL_Rect f = {(s->w - s->h * 324 / 236) / 2, 0, s->h * 324 / 236, s->h}; SDL_BlitScaled(s, &f, scr, &q); }
    for (int i = 0; i < nth; i++) {
        Thing *t = &th[i];
        if (t->on == 9) continue;
        if (t->on == 1) aiuto_box(scr, t->x - 5, t->y - 5, t->w + 10, t->h + 10, 10, 3, 0x2f7de0);
        put(t->s, scr, t->x, t->y);
    }
    if (step >= 1 && step != 5) {               /* the clipboard, drawn so that he sees it */
        rb(scr, 300, 416, 200, 54, 16, DEEP); aiuto_icon(scr, IC_INCOLLA, 312, 431, 24, LILAC.r << 16 | LILAC.g << 8 | LILAC.b); text(f16, "Appunti", 344, 433, LILAC, 0, 0);
        rb(scr, 424, 420, 66, 46, 10, 0x59237c);
        SDL_Surface *c = val > 0 ? kept_art(val == 1 ? "cartoni_p_razzo0" : "cartoni_p_pesce0", 42, 42) : NULL; if (c) put(c, scr, 457 - c->w / 2, 443 - c->h / 2); else text(f15, "vuoti", 457, 434, LILAC, 1, 0);
    }
    gh.kind = 0;
    if (step == 0) hint(1, 300, 380, th[0].x + 55, th[0].y + 60);
    if (step == 3 && !phase) hint(1, 100, 380, th[1].x + 55, th[1].y + 45);
    if ((step == 2 || step == 4) && !phase) hint(1, 300, 380, 610, 270);
}
static void draw_write(void)
{
    rb(scr, 130, 118, 540, step < 2 ? 130 : 352, 14, 0xffffff);
    int y = step < 2 ? 132 : 150;
    type_line(f28, 170, y, 46, step == 4 || (step == 3 && good));
    if (step < 2) keyboard();
    else { SDL_Surface *s = kept_art("fumetti_p_nonna0", 160, 200); if (s) put(s, scr, 460, 262); }
    gh.kind = 0;
    if (step == 2) for (int i = 0; i < nitems; i++) if (items[i].kind == K_FIND && items[i].arg == 4) hint(2, 330, 420, items[i].r.x + items[i].r.w / 2, items[i].r.y + 22);
    if (step == 4 && good) { rb(scr, 170, 300, 260, 60, 16, 0xe2f6ea); aiuto_icon(scr, IC_SALVA, 188, 318, 24, GREEN); text(f18, "Lettera alla nonna", 222, 319, DARK, 0, 200); }
}
static void draw_safe(void)
{
    if (step == 2) {
        SDL_Rect r = {130, 126, 540, 334};
        panel(0x3a7bb8);
        SDL_Rect x = window_box(r, "Premi!!!", IC_STELLA, 1);
        rb(scr, r.x + 8, r.y + 44, r.w - 16, r.h - 52, 12, 0xffe25c);
        aiuto_text(scr, f36, "HAI VINTO!", 330, 190, 0xd6304a, 1);
        text(f20, "Un telefono nuovo, gratis!", 330, 246, DARK, 1, 0);
        text(f16, "Solo per te, solo per 2 minuti.", 330, 280, DARK, 1, 0);
        SDL_Surface *s = kept_art("fumetti_o_telefono", 150, 170); if (s) put(s, scr, 490, 196);
        SDL_Rect t = {180, 330, 300, 60};
        rb(scr, t.x, t.y, t.w, t.h, 30, is_hover() ? 0xff5a4a : 0xe23c36); text(f20, "SCRIVI IL TUO NOME QUI", 330, 348, WHITE, 1, 0); add(K_TRAP, 0, t);
        if (wrong) { rb(scr, 150, 404, 500, 42, 12, 0xffffff); aiuto_text(scr, f16, "È un trucco! Se scrivi, prendono i tuoi dati. Cerca l’uscita.", 400, 415, 0xb0263c, 1); }
        add(K_CLOSE, 0, x);
        return;
    }
    const Quiz *q = &QUIZ[step];
    rb(scr, 20, 118, 220, 352, 18, 0xffffff);
    SDL_Surface *s = kept_art(q->pic, 180, 250); if (s) put(s, scr, 130 - s->w / 2, 294 - s->h / 2);
    for (int i = 0; i < 3; i++) {
        int k = order[i], bad = wrong >> k & 1, ok = good && !k;
        SDL_Rect r = {256, 118 + i * 120, 524, 112};
        if (is_hover() && !bad && !good) rb(scr, r.x - 3, r.y - 3, r.w + 6, r.h + 6, 20, SUN);
        rb(scr, r.x, r.y, r.w, r.h, 18, ok ? 0xe2f6ea : bad ? 0x59237c : 0xffffff);
        if (ok) tick(r.x + 36, r.y + 56, 18); else if (bad) { disc(scr, r.x + 36, r.y + 56, 18, 0xe24a58); aiuto_icon(scr, IC_NO, r.x + 24, r.y + 44, 24, 0xffffff); }
        else { char c[2] = {(char)('A' + i), 0}; disc(scr, r.x + 36, r.y + 56, 18, 0xe6d9f4); text(f18, c, r.x + 36, r.y + 45, DARK, 1, 0); }
        text(f20, q->a[k], r.x + 70, bad ? r.y + 28 : r.y + 44, bad ? LILAC : DARK, 0, 440);
        if (bad) text(f16, q->why[k], r.x + 70, r.y + 60, WHITE, 0, 440);
        add(K_ANSWER, k, r);
    }
}

/* ---------------------------------------------------------------- the whole page */
static void draw_menu(void)
{
    char s[80];
    int nx = next_les();
    put(home_[is_hover()], scr, 12, 2); add(K_BACK, 0, (SDL_Rect){20, 10, 118, 44});
    text(f28, "Il computer", 204, 14, WHITE, 0, 0);
    snprintf(s, sizeof s, "%d di %d fatte", ndone(), NLES); text(f18, s, 780, 21, LILAC, 2, 0);
    for (int i = 0; i < NLES; i++) {
        SDL_Rect r = {20 + i % 4 * 193, 72 + i / 4 * 170, 181, 158};
        int now = i == nx, on = is_hover() || (sel_menu == i + 1);
        if (on) rb(scr, r.x - 4, r.y - 4, r.w + 8, r.h + 8, 22, 0xffffff);
        rb(scr, r.x, r.y, r.w, r.h, 18, now ? SUN : 0x59237c);
        disc(scr, r.x + 90, r.y + 48, 35, 0xffffff);
        if (i == MOUSE) aiuto_mouse(scr, 1, r.x + 72, r.y + 30, 36, INK, 0xffb020); else aiuto_icon(scr, L[i].icon, r.x + 72, r.y + 30, 36, INK);
        if (mask >> i & 1) { disc(scr, r.x + 121, r.y + 24, 16, now ? SUN : 0x59237c); tick(r.x + 121, r.y + 24, 14); }
        text(f18, L[i].name, r.x + 90, r.y + 94, now ? DARK : WHITE, 1, 175); text(f15, L[i].sub, r.x + 90, r.y + 121, now ? DARK : LILAC, 1, 176);
        add(K_LESSON, i, r);
    }
    snprintf(s, sizeof s, nx < 0 ? "Hai finito tutte le lezioni!" : ndone() ? "Continua: %s" : "Comincia: %s", nx < 0 ? "" : L[nx].name);
    int w; TTF_SizeUTF8(f18, s, &w, NULL);
    pill(K_GO, nx < 0 ? 0 : nx, (SDL_Rect){20, 416, w + 70, 46}, nx < 0 ? IC_STELLA : IC_PLAY, s, SUN);
    aiuto_para(scr, f16, "Ogni lezione usa gli stessi gesti del computer vero. Poi li ritrovi in tutti i programmi.", w + 114, 420, 660 - w, 20, 0xd6c4ec, NULL);
}
static void draw_end(void)
{
    const Lesson *l = &L[les];
    put(back_[is_hover()], scr, 12, 2); add(K_BACK, 0, (SDL_Rect){20, 10, 118, 44});
    text(f28, l->name, 204, 14, WHITE, 0, 0);
    rb(scr, 100, 74, 600, 318, 24, 0xffffff);
    disc(scr, 400, 80, 34, GREEN); aiuto_icon(scr, IC_SI, 382, 62, 36, 0xffffff);
    text(f28, "Lezione finita! Ora sai:", 400, 122, DARK, 1, 0);
    for (int i = 0; i < 3; i++) {
        int y = 168 + i * 54;
        rb(scr, 140, y, 520, 46, 14, 0xf1e8fb); aiuto_icon(scr, l->learned[i].icon, 156, y + 11, 24, INK);
        if (les == MOUSE) aiuto_icon(scr, IC_MOUSE, 156, y + 11, 24, INK);
        text(f18, l->learned[i].what, 196, y + 12, DARK, 0, 170); text(f16, l->learned[i].why, 366, y + 13, DARK, 0, 290);
    }
    text(f16, l->where, 400, 346, (SDL_Color){107, 74, 140, 255}, 1, 580);
    int nx = next_les();
    if (les + 1 < NLES || nx >= 0) {
        int to = les + 1 < NLES && !(mask >> (les + 1) & 1) ? les + 1 : nx >= 0 ? nx : les + 1; char s[60];
        snprintf(s, sizeof s, "Avanti: %s", L[to].name);
        pill(K_GO, to, (SDL_Rect){410, 410, 290, 48}, IC_AVANTI, s, SUN);
    } else pill(K_BACK, 0, (SDL_Rect){410, 410, 290, 48}, IC_STELLA, "Tutte le lezioni", SUN);
    pill(K_AGAIN, 0, (SDL_Rect){100, 410, 290, 48}, IC_GIRA, "Ancora una volta", 0xffffff);
}
static void draw_step(void)
{
    char s[40];
    put(back_[is_hover()], scr, 12, 2); add(K_BACK, 0, (SDL_Rect){20, 10, 118, 44});
    text(f28, L[les].name, 204, 14, WHITE, 0, 0);
    for (int i = 0; i < L[les].n; i++) disc(scr, 700 - (L[les].n - 1 - i) * 20, 32, i == step ? 7 : 5, i < step || (good && i == step) ? GREEN : i == step ? SUN : 0x7d5a9c);
    snprintf(s, sizeof s, "%d di %d", step + 1, L[les].n); text(f18, s, 780, 21, LILAC, 2, 0);
    strip();
    switch (les) { case MOUSE: draw_mouse(); break; case KEYS: draw_keys(); break; case WINDOWS: draw_windows(); break; case COPY: draw_copy(); break; case WRITE: draw_write(); break; case SAFE: draw_safe(); break; default: draw_files(); }
}
static void draw(void)
{
    SDL_Surface *w = SDL_GetWindowSurface(win);
    if (!w) return;
    if (again) {
        scr = page; nitems = 0; put(plain, scr, 0, 0);
        if (mode == MENU) draw_menu(); else if (mode == END) draw_end(); else draw_step();
        again = 0;
    }
    scr = w;
    SDL_BlitSurface(page, NULL, w, NULL);
    draw_ghost();
    draw_toast(400, 420);
    SDL_UpdateWindowSurface(win);
}

/* ---------------------------------------------------------------- what he does */
static int at(int x, int y) { for (int i = nitems - 1; i >= 0; i--) if (in(x, y, items[i].r)) return i; return -1; }
static void bad(const char *s) { say(s); suono(SU_BUMP); again = 1; }
static int press(int kind, int arg)             /* 0 = leave the program */
{
    again = 1;
    switch (kind) {
    case K_BACK: if (mode == MENU) return 0; mode = MENU; hover = -1; drop_things(); toast_end = 0; break;
    case K_LESSON: case K_GO: suono(SU_CLICK); begin(arg, 0); break;
    case K_AGAIN: begin(les, 0); break;
    case K_NEXT: suono(SU_CLICK); go_on(); break;
    }
    if (mode != STEP || good) return 1;
    switch (kind) {
    case K_X: bad("Questa finestra ci serve ancora!"); break;
    case K_SIDE:
        if (asking) break;
        if (les == FILES) {
            if (arg >= 10) { if (step == 1 && arg == 10) { in_ = 0; win_step(); } else bad(step == 1 ? "Questa è un’altra: cerca «Spazio»" : "Guarda l’istruzione in alto"); }
            else if (step == 2 && arg == 0) { in_ = -1; win_step(); }
            else if (step == 5 && arg == 3) { side = 3; fsel = -1; suono(SU_CLICK); }
            else bad("Guarda l’istruzione in alto");
        } else if (step == 4 && arg == 2) { side = 2; finding = 0; suono(SU_CLICK); } else bad(arg == 3 ? "Il cestino non serve adesso" : "Guarda l’istruzione in alto");
        break;
    case K_NEWF: if (step == 3 && !asking) { asking = 1; *typed = 0; suono(SU_CLICK); } else if (!asking) bad("Guarda l’istruzione in alto"); break;
    case K_PUTBACK: if (fsel >= 0) { fl[fsel].where = -1; side = 0; fsel = 2; win_step(); } break;
    case K_SORT: if (step == 2) { by_name = 1; win_step(); } else if (step == 3) { by_name = !by_name; suono(SU_CLICK); } else bad("Guarda l’istruzione in alto"); break;
    case K_FIND: if (les == FIND) { if (step == 0) { finding = 1; suono(SU_CLICK); } else if (step != 1) bad("Guarda l’istruzione in alto"); } break;
    case K_BACKS:
        if (arg == 12 && !phase) { phase = 1; hover = -1; suono(SU_CLICK); }
        else if (arg == 1) { phase = 2; hover = -1; suono(SU_STAR); }
        else if (arg < 3) bad("Cerca la casa");
        else if (!phase) bad("Cerca «Sfondo»");
        break;
    case K_TRAP: wrong = 1; suono(SU_BAD); break;
    case K_CLOSE: win_step(); break;
    case K_ANSWER:
        if (les == SAFE) { if (!arg) win_step(); else if (!(wrong >> arg & 1)) { wrong |= 1 << arg; suono(SU_BAD); } }
        else if (les == FIND) {
            if (step == 3 && !by_name) { if (fl[arg].day == 11) { fsel = arg; win_step(); } else bad("Il più nuovo è il primo"); }
            else if (step == 4 && side == 2) { if (!*fl[arg].pic) { fsel = arg; win_step(); } else bad("Questo è un film: cerca la nota"); }
            else bad("Guarda l’istruzione in alto");
        }
        break;
    }
    return 1;
}
static void copy_step(int what)                 /* 1 copy, 2 cut, 3 paste, 4 undo */
{
    if (good) return;
    static const char *K[5] = {"", "Questo copia. Adesso serve un altro tasto", "Questo taglia. Adesso serve un altro tasto", "Questo incolla. Adesso serve un altro tasto", "Questo annulla. Adesso serve un altro tasto"};
    if (step == 0) { bad("Prima clicca il razzo"); return; }
    if (step == 1 && what == 1) { val = 1; win_step(); }
    else if (step == 3 && what == 2) { if (th[1].on == 1) { val = 2; th[1].on = 9; win_step(); } else bad("Prima clicca il pesce"); }
    else if ((step == 2 || step == 4) && what == 3) {
        if (!phase) { bad(step == 2 ? "Prima clicca il fumetto" : "Prima clicca il mare"); return; }
        thing(step == 2 ? "cartoni_p_razzo0" : "cartoni_p_pesce0", SDL_clamp(cnt - 55, 450, 655), SDL_clamp(phase - 60, 170, 285), 110, 1, NULL); win_step();
    } else if (step == 5 && what == 4) { for (int i = 0; i < 3; i++) th[i].on = 0; win_step(); }
    else bad(K[what]);
}
static void typing(const char *u)
{
    if (mode != STEP || good) return;
    if (les == FILES && asking) {
        if ((int)strlen(typed) + (int)strlen(u) < 24 && (unsigned char)*u >= 32 && !strpbrk(u, "/\\|:*?\"<>") && (*typed || (*u != ' ' && *u != '.'))) { snprintf(typed + strlen(typed), sizeof typed - strlen(typed), "%s", u); int w; TTF_SizeUTF8(f20, typed, &w, NULL); if (w > 236) { int n = (int)strlen(typed); do typed[--n] = 0; while (n && (typed[n] & 0xC0) == 0x80); } }
        again = 1; return;
    }
    if (les == FIND && step == 0) {
        if (!finding) { bad("Prima clicca «Cerca»"); return; }
        if (strlen(find_) + strlen(u) < 14 && *u != ' ') strcat(find_, u);
        int f[16], n = shown_files(f);
        again = 1;
        if (strlen(find_) >= 3 && n == 1 && fl[f[0]].name[0] == 'D') { fsel = f[0]; win_step(); } else if (!n) bad("Non trovo niente: togli una lettera con Cancella");
        return;
    }
    if (!((les == KEYS && step < 4) || (les == WRITE && step < 2)) || (unsigned char)*u >= 128 || u[1]) return;
    int n = (int)strlen(typed);
    char want = target[n];
    if (!want) return;
    if (*u == want) { typed[n] = *u; typed[n + 1] = 0; suono(SU_CLICK); if (!target[n + 1]) win_step(); }
    else if (want >= 'a' && want <= 'z' && *u == want - 32) bad((SDL_GetModState() & KMOD_CAPS) ? "È grande! Premi una volta il tasto con il lucchetto" : "Questa è grande: lascia il tasto Maiusc");
    else if (want >= 'A' && want <= 'Z' && *u == want + 32) bad("Serve grande: tieni premuto Maiusc");
    else if (want == '!') bad("Tieni premuto Maiusc e premi 1");
    else bad("Cerca il tasto che si accende");
    again = 1;
}
static void put_word(void) { char *p = strrchr(typed, ' '); while (p && !p[1]) { *p = 0; p = strrchr(typed, ' '); } }
static int key(SDL_KeyboardEvent *e)
{
    SDL_Keycode s = e->keysym.sym;
    int i = tasto_code(e->keysym.scancode), ctrl = (e->keysym.mod & KMOD_CTRL) != 0;
    if (kit_key(e)) return 1;
    if (i >= 0) lit[i] = 1;
    again = 1; touched = SDL_GetTicks();
    if (s == SDLK_LCTRL || s == SDLK_RCTRL) ctrl_on |= 1;
    if (s == SDLK_ESCAPE) { if (e->repeat) return 1; if (asking && mode == STEP) { asking = 0; return 1; } return press(K_BACK, 0); }
    if (mode == MENU) {
        int d = s == SDLK_LEFT ? -1 : s == SDLK_RIGHT ? 1 : s == SDLK_UP ? -4 : s == SDLK_DOWN ? 4 : 0;
        if (d) { if (!sel_menu) sel_menu = next_les() + 1 > 0 ? next_les() + 1 : 1; else if (sel_menu + d >= 1 && sel_menu + d <= NLES) sel_menu += d; }
        else if ((s == SDLK_RETURN || s == SDLK_KP_ENTER) && !e->repeat) { int n = next_les(); begin(sel_menu ? sel_menu - 1 : n < 0 ? 0 : n, 0); }
        return 1;
    }
    if (mode == END) { if ((s == SDLK_RETURN || s == SDLK_KP_ENTER) && !e->repeat) for (int k = 0; k < nitems; k++) if (items[k].kind == K_GO || (items[k].kind == K_BACK && k)) return press(items[k].kind, items[k].arg); return 1; }
    if (good) { if ((s == SDLK_RETURN || s == SDLK_KP_ENTER) && !e->repeat && SDL_GetTicks() - good_at > 500) press(K_NEXT, 0); return 1; }
    if (ctrl && les == COPY && !e->repeat) { int w = s == SDLK_c ? 1 : s == SDLK_x ? 2 : s == SDLK_v ? 3 : s == SDLK_z ? 4 : 0; if (w) { ctrl_on |= 2; copy_step(w); } return 1; }
    if (ctrl && les == WRITE && !e->repeat) {
        if (step == 3) { if (s == SDLK_b) win_step(); else if (s >= SDLK_a && s <= SDLK_z) bad("Questo fa un’altra cosa: serve la B"); }
        else if (step == 4) { if (s == SDLK_s) win_step(); else if (s >= SDLK_a && s <= SDLK_z) bad("Questo fa un’altra cosa: serve la S"); }
        return 1;
    }
    if (ctrl) return 1;
    int enter = s == SDLK_RETURN || s == SDLK_KP_ENTER, rub = s == SDLK_BACKSPACE;
    if (les == FILES && asking) {
        if (rub && *typed) { int n = (int)strlen(typed); do typed[--n] = 0; while (n && (typed[n] & 0xC0) == 0x80); }
        if (enter && !e->repeat) { put_word(); if (!*typed) bad("Prima scrivi un nome"); else if (!strcasecmp(typed, "Spazio") || !strcasecmp(typed, "Festa")) bad("C’è già: scegli un altro nome"); else { snprintf(folder4, sizeof folder4, "%s", typed); asking = 0; win_step(); } }
    } else if (les == FIND && step < 2 && rub) {
        int n = (int)strlen(find_);
        if (n) { do find_[--n] = 0; while (n && (find_[n] & 0xC0) == 0x80); }
        if (step == 1 && !n) { fsel = -1; win_step(); }
    } else if ((les == KEYS && step < 4) || (les == WRITE && step < 2)) {
        if (enter && !e->repeat) { int n = (int)strlen(typed); if (target[n] == '\n') { typed[n] = '\n'; typed[n + 1] = 0; suono(SU_CLICK); } else bad("Invio serve per andare a capo"); }
    } else if (les == KEYS && step == 4 && rub) {
        int n = (int)strlen(typed); if (n > 5) { typed[n - 1] = 0; suono(SU_CLICK); if (n == 6) win_step(); }
    } else if (les == KEYS && step == 5) {
        int x = val % 5, y = val / 5;
        if (s == SDLK_LEFT) x--; else if (s == SDLK_RIGHT) x++; else if (s == SDLK_UP) y--; else if (s == SDLK_DOWN) y++; else return 1;
        if (x < 0 || x > 4 || y < 0 || y > 1) { suono(SU_BUMP); return 1; }
        val = y * 5 + x; suono(SU_STEP); if (val == 9) win_step();
    } else if (les == MOUSE && step == 4) {
        int d = s == SDLK_DOWN ? 60 : s == SDLK_UP ? -60 : s == SDLK_PAGEDOWN || s == SDLK_SPACE ? 280 : s == SDLK_PAGEUP ? -280 : 0;
        val = SDL_clamp(val + d, 0, 1750 - PH);
    } else if (les == WRITE && step == 2 && e->keysym.sym == SDLK_DELETE) bad("Guarda l’istruzione in alto");
    else if (les == FILES && step == 4 && s == SDLK_DELETE && fsel == 2) { fl[2].where = 9; win_step(); }
    return 1;
}
static int twice(int what) { Uint32 t = SDL_GetTicks(); int two = last_click == what && t - click_at < 600; last_click = what; click_at = t; if (two) last_click = -1; return two; }
static void down(int x, int y, int right)
{
    if (mode != STEP || good) return;
    int t = thing_at(x, y);
    again = 1;
    if (les == MOUSE) {
        if (right) {
            if (step == 5 && t >= 0) {
                hint(0, 0, 0, 0, 0); draw();
                static const Voce M[] = {{IC_COPIA, "Copia", "Ctrl C", 1}, {IC_UGUALE, "Fanne uno uguale", "Ctrl D", 1}, {IC_GIRA, "Gira", "R", 1}, {IC_TOGLI, "Togli", "Canc", 1}};
                int k = menu_destro(x, y, M, 4);
                scr = page; touched = SDL_GetTicks(); again = 1;
                if (k == 1) { thing("fumetti_p_gatto0", 430, 170, 190, 0, NULL); win_step(); } else if (k >= 0) bad("Scegli «Fanne uno uguale»");
            } else if (step != 5) bad("Questo è il tasto destro: usa il sinistro");
            return;
        }
        if (step == 1 && t >= 0) { th[t].on = 9; suono(SU_POP); if (++cnt == nth) win_step(); }
        if (step == 2 && t >= 0) { if (twice(1)) win_step(); else { suono(SU_WOOD); } }
        if (step == 3 && t >= 0 && !th[t].on) { drag = t; dx = x - th[t].x; dy = y - th[t].y; }
        if (step == 4 && in(x, y, (SDL_Rect){335, PY - val + 1590, 130, 130})) win_step();
        if (step == 4 && x > PX + PW - 30) val = SDL_clamp((y - PY - 30) * (1750 - PH) / (PH - 60), 0, 1750 - PH);
        if (step == 5) bad("Questo è il tasto sinistro: usa il destro");
        return;
    }
    if (les == WINDOWS && !right) {
        if (step == 0) { for (int i = 0; i < 3; i++) if (in(x, y, (SDL_Rect){34, 128 + i * 108, 100, 100})) { if (twice(i)) { if (!i) { wn[0].open = 1; win_step(); } else bad("Questa è un’altra: apri «Foto»"); } return; } last_click = -1; return; }
        for (int k = nwn - 1; k >= 0; k--) {
            int i = zo[k];
            SDL_Rect r = wn[i].r;
            if (!wn[i].open) continue;
            if (step == 2 && hypot(x - r.x - r.w + 4, y - r.y - r.h + 4) < 20) { drag = 100; dx = x - r.w; dy = y - r.h; return; }
            if (!in(x, y, r)) continue;
            if (step >= 3) { for (int j = k; j < nwn - 1; j++) zo[j] = zo[j + 1]; zo[nwn - 1] = i; }
            if (in(x, y, (SDL_Rect){r.x + r.w - 38, r.y + 5, 30, 30})) { if (step == 4) { wn[i].open = 0; suono(SU_POP); if (++cnt == nwn) win_step(); } else bad("Non chiuderla ancora!"); return; }
            if (step == 3) { if (i == 0) win_step(); return; }
            if (step == 1 && y < r.y + 40) { drag = i; dx = x - r.x; dy = y - r.y; }
            else if (step == 1) bad("Prendila dalla barra in alto, dove c’è il nome");
            return;
        }
        return;
    }
    if (les == FILES && !right && !asking) {
        int f[16], n = shown_files(f), nf = nfolds();
        for (int k = 0; k < n; k++) if (in(x, y, cell(nf + k))) {
            if (side == 3) { fsel = f[k]; suono(SU_CLICK); return; }
            if ((step == 0 && f[k] == 0) || (step == 4 && f[k] == 2)) { fsel = f[k]; val = f[k]; phase = 1; dx = x; dy = y; }
            else bad(step == 0 ? "Cerca il razzo" : step == 4 ? "Cerca lo scarabocchio" : "Guarda l’istruzione in alto");
        }
        return;
    }
    if (les == COPY && step == 6) { if (phase == 2 && t >= 0 && !right) { drag = t; dx = x - th[t].x; dy = y - th[t].y; } return; }
    if (les == COPY) {
        if (right) {
            draw();
            const Voce M[] = {{IC_COPIA, "Copia", "Ctrl C", x < 400 && t >= 0}, {IC_TAGLIA, "Taglia", "Ctrl X", x < 400 && t >= 0}, {IC_INCOLLA, "Incolla", "Ctrl V", val > 0 && x > 440}};
            if (t >= 0 && x < 400) { for (int i = 0; i < nth; i++) if (th[i].on != 9) th[i].on = i == t; if (step == 0 && !t) { win_step(); return; } }
            if (x > 440 && y < 408) { cnt = x; phase = y; }
            int k = menu_destro(x, y, M, 3);
            scr = page; touched = SDL_GetTicks(); again = 1;
            if (k >= 0) { if (k == 0 && step == 1 && t != 0) bad("Scegli il razzo"); else copy_step(k + 1); }
            return;
        }
        if (in(x, y, (SDL_Rect){440, 118, 340, 290})) { if (step == 2 || step == 4) { cnt = x; phase = y; suono(SU_CLICK); } return; }
        if (step == 0 || step == 3) {
            for (int i = 0; i < nth; i++) if (th[i].on != 9) th[i].on = i == t;
            if (step == 3) phase = t == 1;
            if (t >= 0) { suono(SU_CLICK); if (step == 0) { if (!t) win_step(); else bad("Bene, ma serve il razzo"); } else if (t != 1) bad("Serve il pesce"); }
        }
        return;
    }
    if (les == WRITE && step == 2 && !right) {
        for (int i = 0; i < nitems; i++) if (items[i].kind == K_FIND && in(x, y, items[i].r)) { int w = items[i].arg; if (twice(w)) { val = w; if (w == 4) win_step(); else bad("Questa è un’altra parola: cerca «bene»"); } return; }
    }
}
static void move(int x, int y, int held)
{
    mx = x; my = y;
    int h = at(x, y);
    if (h != hover) { hover = h; again = 1; }
    if (mode != STEP || good) return;
    if (les == MOUSE && step == 0) for (int i = 0; i < nth; i++) if (!th[i].on && hypot(x - th[i].x - 30, y - th[i].y - 30) < 31) { th[i].on = 1; again = 1; suono(SU_STAR); if (++cnt == nth) win_step(); }
    if (!held) return;
    if (((les == MOUSE && step == 3) || (les == COPY && step == 6)) && drag >= 0) { th[drag].x = x - dx; th[drag].y = y - dy; again = 1; }
    if (les == MOUSE && step == 4 && x > PX + PW - 40) { val = SDL_clamp((y - PY - 30) * (1750 - PH) / (PH - 60), 0, 1750 - PH); again = 1; }
    if (les == WINDOWS && drag == 0) { wn[0].r.x = SDL_clamp(x - dx, 24, 776 - wn[0].r.w); wn[0].r.y = SDL_clamp(y - dy, 122, 466 - wn[0].r.h); again = 1; }
    if (les == WINDOWS && drag == 100) { wn[0].r.w = SDL_clamp(x - dx, 200, 600); wn[0].r.h = SDL_clamp(y - dy, 140, 330); again = 1; }
    if (les == FILES && phase && (drag >= 0 || hypot(x - dx, y - dy) > 8)) { drag = val; again = 1; }
}
static void up(int x, int y)
{
    if (mode != STEP) return;
    int d = drag;
    drag = -1; again = 1;
    if (good) return;
    if (les == MOUSE && step == 3 && d >= 0) {
        Thing *t = &th[d];
        int gx = 60 + t->home * 180;
        if (hypot(t->x - gx, t->y - 150) < 55) { t->x = gx; t->y = 150; t->on = 1; suono(SU_WOOD); if (++cnt == nth) win_step(); }
        else { t->x = 60 + d * 180; t->y = 340; if (y < 320) bad("Questa non è la sua ombra"); }
    }
    if (les == COPY && step == 6 && d >= 0) { if (in(x, y, (SDL_Rect){138, 176, 472, 276})) win_step(); else say("Lascialo sul disegno"); }
    if (les == WINDOWS && d == 0 && step == 1) { if (abs(wn[0].r.x - GOAL.x) < 36 && abs(wn[0].r.y - GOAL.y) < 36) { wn[0].r.x = GOAL.x; wn[0].r.y = GOAL.y; win_step(); } else say("Ancora un po’: mettila nel posto tratteggiato"); }
    if (les == WINDOWS && d == 100) { if (wn[0].r.w > 380 && wn[0].r.h > 265) { wn[0].r.w = 430; wn[0].r.h = 306; win_step(); } else say("Ancora più grande!"); }
    if (les == FILES && phase) {
        phase = 0;
        if (d < 0) { if (step == 0) say("Tieni premuto il tasto e sposta il mouse"); return; }
        if (step == 0) { if (in(x, y, cell(0))) { fl[0].where = 0; win_step(); } else bad(in(x, y, cell(1)) ? "Questa è «Festa»: cerca «Spazio»" : "Lascialo sopra la cartella «Spazio»"); }
        else if (step == 4) { if (in(x, y, (SDL_Rect){PX, 286, 164, 50})) { fl[2].where = 9; win_step(); } else bad("Lascialo sopra la parola «Cestino»"); }
    }
}

/* ---------------------------------------------------------------- the pointer cards and the "?" */
static int my_cards(int x, int y) { int i = at(x, y); return i >= 0 && items[i].kind == K_BACK && y < 60 && card_barra(items[i].r, mode == MENU ? "Esci" : "Indietro", mode == MENU ? "Le lezioni finite restano segnate" : "Torna alle lezioni"); }
static void help_tips(void)
{
    if (mode == MENU) {
        aiuto_say("Otto lezioni corte per usare bene il computer: questo, quello di scuola e tutti gli altri.\n@ic_mouse Si fa, non si legge|ogni passo è una cosa da provare\n@ic_scudo Niente si rompe|le finestre delle lezioni sono di prova");
        aiuto_item(K_LESSON, 0, "Clicca una lezione per cominciare. Puoi farle nell’ordine che vuoi, anche più volte.");
        aiuto_item(K_GO, -1, "Questo ti porta alla prossima lezione che non hai ancora fatto.");
        aiuto_key("Frecce", "scelgono la lezione");
        aiuto_key("Invio", "comincia");
        aiuto_key("Esc", "esce");
        return;
    }
    if (mode == END) { aiuto_say("Qui c’è quello che hai imparato. Puoi rifare la lezione o andare avanti."); aiuto_key("Invio", "va avanti"); aiuto_key("Esc", "torna alle lezioni"); return; }
    aiuto_area(20, 64, 760, 46, "Qui c’è scritto che cosa fare. Quando ci riesci, la striscia diventa verde e ti spiega a che cosa serve.");
    aiuto_area(PX, PY, PW, PH, "Prova qui dentro. Se ti fermi un momento, una freccia ti fa vedere il gesto.");
    aiuto_key("Invio", "va avanti, quando hai finito il passo");
    aiuto_key("Esc", "torna alle lezioni");
}

int main(int argc, char **argv)
{
    (void)argc; (void)argv;
    kit_start("Il computer");
    aiuto_tell = help_tips; aiuto_cards = my_cards;
    SDL_Surface *b = pic("bg_plain");
    plain = SDL_ConvertSurface(b, scr->format, 0); SDL_FreeSurface(b);
    page = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, scr->format->format);
    if (!plain || !page) return 1;
    SDL_SetSurfaceBlendMode(plain, SDL_BLENDMODE_NONE); SDL_SetSurfaceBlendMode(page, SDL_BLENDMODE_NONE);
    home_[0] = pic("b_esci"); home_[1] = pic("b_esci_f"); back_[0] = pic("b_indietro"); back_[1] = pic("b_indietro_f");
    f12 = font("Rubik-Bold", 12); f36 = font("Rubik-Bold", 36);
    SDL_Surface *s = pic("cartoni_f_mare"); scenes[0] = s ? SDL_ConvertSurface(s, scr->format, 0) : NULL; SDL_FreeSurface(s);
    s = pic("cartoni_f_spazio"); scenes[1] = s ? SDL_ConvertSurface(s, scr->format, 0) : NULL; SDL_FreeSurface(s);
    if (scenes[1]) { s = art("fumetti_p_gatto2", 200, 230); if (s) { put(s, scenes[1], 190, 70); SDL_FreeSurface(s); } }
    folder_[0] = pic("lv_cartella"); folder_[1] = pic("lv_cartella_f");
    for (int i = 0; i < 2; i++) if (folder_[i]) { s = smaller(folder_[i], 74, 58); if (s != folder_[i]) SDL_FreeSurface(folder_[i]); folder_[i] = s; }
    load_mask();
    if (getenv("EEE_LEZIONE")) { int l = 0, k = 0; sscanf(getenv("EEE_LEZIONE"), "%d %d", &l, &k); if (l >= 0 && l < NLES && k >= 0 && k < L[l].n) begin(l, k); }       /* for tests */
    SDL_StartTextInput();
    printf("computer ready after %u ms\n", SDL_GetTicks()); fflush(stdout);
    draw();
    int run = 1, blink = 0;
    while (run) {
        SDL_Event ev;
        int moving = mode == STEP && gh.kind && !good && drag < 0 && !toast_end && SDL_GetTicks() - touched > 3300;
        int ch = 0;
        if (SDL_WaitEventTimeout(&ev, moving ? 50 : 150)) do switch (ev.type) {
            case SDL_QUIT: run = 0; break;
            case SDL_WINDOWEVENT: again = 1; break;
            case SDL_KEYDOWN: run = key(&ev.key); break;
            case SDL_KEYUP: { int i = tasto_code(ev.key.keysym.scancode); if (i >= 0) lit[i] = 0; if (ev.key.keysym.sym == SDLK_LCTRL || ev.key.keysym.sym == SDLK_RCTRL) ctrl_on &= ~1; else ctrl_on &= ~2; again = 1; break; }
            case SDL_TEXTINPUT: if (!(SDL_GetModState() & (KMOD_CTRL | KMOD_LALT))) typing(ev.text.text); break;
            case SDL_MOUSEWHEEL: touched = SDL_GetTicks(); if (mode == STEP && les == MOUSE && step == 4 && !good) { val = SDL_clamp(val - ev.wheel.y * 70, 0, 1750 - PH); again = 1; } break;
            case SDL_MOUSEMOTION: touched = SDL_GetTicks(); sel_menu = 0; ch = 1; move(ev.motion.x, ev.motion.y, ev.motion.state & SDL_BUTTON_LMASK); break;
            case SDL_MOUSEBUTTONUP: if (ev.button.button == SDL_BUTTON_LEFT) up(ev.button.x, ev.button.y); break;
            case SDL_MOUSEBUTTONDOWN: {
                int x = ev.button.x, y = ev.button.y, l = ev.button.button == SDL_BUTTON_LEFT, i = at(x, y), was = step, wl = les, wm = mode;
                touched = SDL_GetTicks(); mx = x; my = y;
                if (l && i >= 0) run = press(items[i].kind, items[i].arg);
                if (run && was == step && wl == les && wm == mode && (l || ev.button.button == SDL_BUTTON_RIGHT)) down(x, y, !l);
                break; }
        } while (run && SDL_PollEvent(&ev));
        if (!run) break;
        Uint32 t = SDL_GetTicks();
        if (toast_end && t > toast_end) { toast_end = 0; ch = 1; }
        int bl = t / 530 % 2, cursor = mode == STEP && !good && (les == KEYS || les == WRITE || asking || finding);
        if (cursor && bl != blink) again = 1;
        if (mode == STEP && les == MOUSE && step == 4 && !good && t - touched > 3500 && t - touched < 3800) again = 1;
        blink = bl;
        if (again || moving || (ch && gh.kind)) draw();
    }
    SDL_Quit();
    return 0;
}
