/* Parole: three word games. The secret word (find it from the colours of the letters), mixed-up letters, and words hidden in a grid. */
#include "kit.h"
#include <stddef.h>
#include "suoni.h"
#include "premi.h"
#include "comune.h"

#define NT 8                                    /* themes; the ninth choice is all of them */
#define MAXW 30
#define MAXN 12                                 /* the biggest grid */
#define NMIX 8                                  /* words in a round of mixed letters */

enum { MENU, PLAY, PARTY, END };
enum { SECRET, MIX, HUNT, NGAME };
enum { K_BACK, K_GAME, K_LEVEL, K_THEME, K_START, K_GOON, K_KEY, K_ENTER, K_RUB, K_HELP, K_TAKE, K_PUT, K_SKIP, K_AGAIN, K_MENU };
enum { GREEN = 0x3fb85f, GREY = 0x8d7aa6 };

typedef struct { SDL_Rect r; int kind, arg; } Item;
typedef struct { const char *name, *hint, *w[MAXW]; } Theme;
static const Theme TH[NT] = {
    {"Animali", "È un animale.", {"CANE", "GATTO", "LEONE", "TIGRE", "ZEBRA", "GIRAFFA", "ELEFANTE", "LUPO", "ORSO", "VOLPE", "CERVO", "RANA", "PESCE", "SQUALO", "DELFINO", "BALENA", "FARFALLA", "FORMICA", "AQUILA", "GUFO", "PINGUINO", "CAVALLO", "MUCCA", "PECORA", "CAPRA", "CONIGLIO", "SCOIATTOLO", "TOPO", "SERPENTE"}},
    {"Cibo", "È una cosa da mangiare.", {"PANE", "PASTA", "PIZZA", "RISO", "LATTE", "BURRO", "UOVO", "MELA", "PERA", "BANANA", "FRAGOLA", "LIMONE", "ARANCIA", "CILIEGIA", "PATATA", "CAROTA", "POMODORO", "INSALATA", "ZUCCA", "MIELE", "GELATO", "TORTA", "BISCOTTO", "FORMAGGIO", "ZUCCHERO", "SPAGHETTI", "LASAGNE", "BISTECCA", "MARMELLATA", "POLPETTA"}},
    {"Spazio", "È una parola dello spazio.", {"SOLE", "LUNA", "STELLA", "PIANETA", "COMETA", "RAZZO", "TERRA", "MARTE", "GIOVE", "SATURNO", "VENERE", "URANO", "NETTUNO", "GALASSIA", "ORBITA", "METEORA", "SATELLITE", "ASTRONAUTA", "ECLISSI", "TELESCOPIO", "ROBOT", "MERCURIO", "CRATERE"}},
    {"Casa", "È una cosa della casa.", {"PORTA", "FINESTRA", "TAVOLO", "SEDIA", "LETTO", "DIVANO", "CUCINA", "BAGNO", "TETTO", "SCALA", "SPECCHIO", "LAMPADA", "TAPPETO", "ARMADIO", "CUSCINO", "FORNO", "CHIAVE", "MURO", "GIARDINO", "CAMINO", "TENDA", "LIBRERIA", "DOCCIA", "POLTRONA", "SOFFITTO", "PAVIMENTO", "LAVATRICE", "RUBINETTO", "CASSETTO"}},
    {"Scuola", "È una parola della scuola.", {"LIBRO", "PENNA", "MATITA", "GOMMA", "ZAINO", "BANCO", "LAVAGNA", "QUADERNO", "MAESTRA", "COMPITO", "RIGHELLO", "COLLA", "FORBICI", "ASTUCCIO", "LEZIONE", "NUMERO", "LETTERA", "STORIA", "SCIENZE", "GESSO", "CARTELLA", "CLASSE", "PAGINA", "CARTA", "TEMA"}},
    {"Natura", "È una cosa della natura.", {"ALBERO", "FIORE", "FOGLIA", "BOSCO", "MONTAGNA", "FIUME", "LAGO", "MARE", "SPIAGGIA", "SABBIA", "NEVE", "PIOGGIA", "VENTO", "NUVOLA", "TUONO", "LAMPO", "ISOLA", "VULCANO", "DESERTO", "PRATO", "ERBA", "ROCCIA", "CASCATA", "RADICE", "TEMPESTA", "ORIZZONTE", "ROSA", "ARCOBALENO"}},
    {"Sport", "È una parola dello sport o dei giochi.", {"CALCIO", "TENNIS", "NUOTO", "CORSA", "SALTO", "PALLA", "RETE", "SQUADRA", "GARA", "COPPA", "MEDAGLIA", "BICICLETTA", "PATTINI", "VELA", "JUDO", "RUGBY", "CANESTRO", "ARBITRO", "PORTIERE", "SCACCHI", "TROTTOLA", "ALTALENA", "SCIVOLO", "MAGLIA"}},
    {"Corpo", "È una parte del corpo.", {"TESTA", "MANO", "PIEDE", "BRACCIO", "GAMBA", "NASO", "BOCCA", "OCCHIO", "ORECCHIO", "DENTE", "LINGUA", "CUORE", "POLMONE", "OSSO", "MUSCOLO", "GINOCCHIO", "GOMITO", "DITO", "SPALLA", "SCHIENA", "COLLO", "PANCIA", "CERVELLO", "CAPELLO", "UNGHIA", "FRONTE", "SCHELETRO", "STOMACO", "CAVIGLIA", "POLPACCIO"}}
};
#include "parole_rare.h"
#define NLV 4                                   /* Esperto: rare words, with what they mean */
static const char *GNAME[NGAME] = {"Parola segreta", "Lettere mischiate", "Caccia alle parole"}, *GSUB[NGAME] = {"indovinala dai colori", "rimettile in ordine", "trovale nella griglia"};
static const char *LNAME[NLV] = {"Facile", "Medio", "Difficile", "Esperto"};
static const int SIDE[NLV] = {8, 10, 12, 12}, HIDE[NLV] = {6, 8, 10, 10}, LETTERS[NLV] = {4, 5, 6, 6};
static const SDL_Color YELLOW = {255, 212, 92, 255};

static SDL_Surface *plain, *home[2], *back[2], *star[2];
static TTF_Font *f36, *f24;
static Item items[60];
static int nitems, hover = -1, mode;
/* kept between uses, with the game that was left */
static struct {
    char mark[8];
    int game, level, theme[2];                  /* the choice in the menu */
    int pgame, playing[NGAME], plevel[NGAME], ptheme[NGAME], helps[NGAME];     /* each game keeps its own */
    Uint32 msec[NGAME];
    char word[12];                              /* the secret word */
    int wtheme, told, row, len, hint_at, hint_row;      /* the letter that was given, and after how many tries */
    char tried[6][8], typed[8];
    char mix[NMIX][12]; int mtheme[NMIX], at, picked[12], npicked; char shuffled[12]; Uint8 done[NMIX];        /* done: 1 alone, 2 with help, 3 skipped */
    char grid[MAXN][MAXN]; char list[10][12]; int nlist; struct { signed char x, y, dx, dy, found; } where[10]; int shown;             /* the word whose first letter was given, or -1 */
    int stars[NGAME][3], solved[NGAME], best[3];
    int stars4[NGAME], best4;                   /* Esperto: at the end, so that earlier files still open */
} k = {.mark = "PAROLE2", .theme = {NT, NT}};
static int *best_of(int l) { return l < 3 ? &k.best[l] : &k.best4; }
static int *stars_of(int g, int l) { return l < 3 ? &k.stars[g][l] : &k.stars4[g]; }
static const char *meaning(const char *w) { for (int i = 0; i < NRARE; i++) if (!strcmp(RARE[i].w, w)) return RARE[i].what; return NULL; }
static const char *hint_of(int t, const char *w) { const char *m = k.plevel[k.pgame] == 3 ? meaning(w) : NULL; return m ? m : TH[t].hint; }
static const char *learned;                     /* what the last rare word that was found means */
static char info[200];
static int drag_on, dx0, dy0, dx1, dy1, won, newbest;
static Uint32 party_at;

/* ---------------------------------------------------------------- saving */
static void path(char *p, size_t n) { const char *h = getenv("HOME"); snprintf(p, n, "%s/.parole", h ? h : "/tmp"); }
static int letters(const char *s, int most) { int n = 0; for (; s[n]; n++) if (n >= most || s[n] < 'A' || s[n] > 'Z') return -1; return n; }
static int sound_game(typeof(k) *t)             /* a damaged file must not break anything */
{
    if ((unsigned)t->pgame >= NGAME || (unsigned)t->plevel[t->pgame] >= NLV || (unsigned)t->ptheme[t->pgame] > NT) return 0;
    if (t->pgame == SECRET) {
        if (t->len != LETTERS[t->plevel[t->pgame]] || letters(t->word, 7) != t->len || (unsigned)t->wtheme >= NT || (unsigned)t->hint_at > (unsigned)t->len || (unsigned)t->row > 5 || letters(t->typed, 6) < 0 || letters(t->typed, 6) > t->len) return 0;
        for (int i = 0; i < t->row; i++) if (letters(t->tried[i], 7) != t->len) return 0;
    } else if (t->pgame == MIX) {
        if ((unsigned)t->at >= NMIX || (unsigned)t->npicked > 11) return 0;
        for (int i = 0; i < NMIX; i++) if (letters(t->mix[i], 11) < 3 || (unsigned)t->mtheme[i] >= NT) return 0;
        int n = (int)strlen(t->mix[t->at]);
        if (letters(t->shuffled, 11) != n || t->npicked > n) return 0;
        for (int i = 0; i < t->npicked; i++) if ((unsigned)t->picked[i] >= (unsigned)n) return 0;
    } else {
        int s = SIDE[t->plevel[t->pgame]];
        if (t->nlist < 1 || t->nlist > 10) return 0;
        for (int y = 0; y < s; y++) for (int x = 0; x < s; x++) if (t->grid[y][x] < 'A' || t->grid[y][x] > 'Z') return 0;
        for (int i = 0; i < t->nlist; i++) {
            int n = letters(t->list[i], 11), x = t->where[i].x, y = t->where[i].y, a = t->where[i].dx, b = t->where[i].dy;
            if (n < 3 || abs(a) > 1 || abs(b) > 1 || x < 0 || y < 0 || x >= s || y >= s || x + a * (n - 1) < 0 || x + a * (n - 1) >= s || y + b * (n - 1) < 0 || y + b * (n - 1) >= s) return 0;
        }
    }
    return 1;
}
static void load(void)
{
    char p[700];
    static typeof(k) t;
    path(p, sizeof p);
    FILE *f = fopen(p, "rb");
    if (!f) return;
    int ok = fread(&t, 1, sizeof t, f) >= offsetof(typeof(k), stars4) && !memcmp(t.mark, k.mark, 8) && (unsigned)t.game < NGAME && (unsigned)t.level < NLV && (unsigned)t.theme[0] <= NT && (unsigned)t.theme[1] <= NT;
    fclose(f);
    if (!ok) return;
    if ((unsigned)t.pgame >= NGAME) t.pgame = 0;
    int now = t.pgame;
    for (t.pgame = 0; t.pgame < NGAME; t.pgame++) if (t.playing[t.pgame] && !sound_game(&t)) t.playing[t.pgame] = 0;
    t.pgame = now;
    k = t;
}
static void store(void)
{
    char p[700], t[720];
    path(p, sizeof p);
    snprintf(t, sizeof t, "%s.tmp", p);
    FILE *f = fopen(t, "wb");
    int ok = f && fwrite(&k, sizeof k, 1, f) == 1 && !fflush(f) && !fsync(fileno(f));
    if (f && fclose(f)) ok = 0;
    if (!ok || rename(t, p)) { fprintf(stderr, "saving %s failed\n", p); unlink(t); }
}

/* ---------------------------------------------------------------- shapes */
static Uint32 *row(SDL_Surface *s, int y) { return (Uint32 *)((Uint8 *)s->pixels + y * s->pitch); }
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
static void add(int kind, int arg, SDL_Rect r) { if (nitems < (int)SDL_arraysize(items)) items[nitems++] = (Item){r, kind, arg}; }
static int is_hover(void) { return hover == nitems; }
static void pill(int x, int y, int w, int h, const char *s, int kind, int arg, Uint32 bg_c, SDL_Color fg)
{
    TTF_Font *f = h > 40 ? f18 : f16;
    if (is_hover()) { rbox(x - 6, y - 6, w + 12, h + 12, h / 2 + 6, bg_c == SUN ? 0xffffff : SUN); rbox(x - 3, y - 3, w + 6, h + 6, h / 2 + 3, NIGHT); }
    rbox(x, y, w, h, h / 2, bg_c);
    text(f, s, x + w / 2, y + (h - TTF_FontHeight(f)) / 2, fg, 1, w - 16);
    add(kind, arg, (SDL_Rect){x, y, w, h});
}
static void para(TTF_Font *f, const char *s, int x, int y, int w, int lh, SDL_Color c)
{
    char line[300] = "", trial[300];
    int tw;
    while (*s) {
        int n = (int)strcspn(s, " ");
        snprintf(trial, sizeof trial, "%s%s%.*s", line, *line ? " " : "", n, s);
        TTF_SizeUTF8(f, trial, &tw, NULL);
        if (tw > w && *line) { text(f, line, x, y, c, 0, 0); y += lh; snprintf(line, sizeof line, "%.*s", n, s); }
        else strcpy(line, trial);
        s += n; while (*s == ' ') s++;
    }
    text(f, line, x, y, c, 0, 0);
}
static void header(const char *s, int inside)
{
    put((inside ? back : home)[is_hover()], scr, 12, 2);
    add(K_BACK, 0, (SDL_Rect){20, 10, 118, 44});
    text(f28, s, 204, 14, WHITE, 0, 420);
}

/* ---------------------------------------------------------------- choosing words */
static int in_theme(int t) { int n = 0; while (n < MAXW && TH[t].w[n]) n++; return n; }
static const char *any_word(int theme, int lo, int hi, int *of)  /* a word of the theme (NT = any) with lo to hi letters */
{
    if (k.plevel[k.pgame] == 3) for (;;) {
        const char *w = RARE[rand() % NRARE].w;
        int n = (int)strlen(w);
        if (n >= lo && n <= hi) { *of = 0; return w; }
    }
    for (;;) {
        int t = theme < NT ? theme : rand() % NT;
        const char *w = TH[t].w[rand() % in_theme(t)];
        int n = (int)strlen(w);
        if (n >= lo && n <= hi) { *of = t; return w; }
    }
}
static void new_secret(void)
{
    static char last[12][12];
    static int nl;
    const char *w;
    int again;
    do { w = any_word(NT, LETTERS[k.plevel[k.pgame]], LETTERS[k.plevel[k.pgame]], &k.wtheme); again = 0; for (int i = 0; i < 12; i++) again |= !strcmp(w, last[i]); } while (again);
    snprintf(last[nl++ % 12], 12, "%s", w);
    snprintf(k.word, sizeof k.word, "%s", w);
    k.len = (int)strlen(w); k.row = k.told = k.hint_at = k.hint_row = 0; k.typed[0] = 0;
    memset(k.tried, 0, sizeof k.tried);
    snprintf(info, sizeof info, "Scrivi una parola di %d lettere e premi Invio.", k.len);
}
static void shuffle_word(void)
{
    const char *w = k.mix[k.at];
    int n = (int)strlen(w);
    snprintf(k.shuffled, sizeof k.shuffled, "%s", w);
    do for (int i = n - 1; i > 0; i--) { int j = rand() % (i + 1); char c = k.shuffled[i]; k.shuffled[i] = k.shuffled[j]; k.shuffled[j] = c; } while (!strcmp(k.shuffled, w));
    k.npicked = 0;
    snprintf(info, sizeof info, "%s", hint_of(k.mtheme[k.at], k.mix[k.at]));
}
static void new_mix(void)
{
    static const int LO[NLV] = {4, 5, 7, 6}, HI[NLV] = {5, 7, 10, 10};
    for (int i = 0; i < NMIX; i++) {
        int again;
        do {
            const char *w = any_word(k.ptheme[k.pgame], LO[k.plevel[k.pgame]], HI[k.plevel[k.pgame]], &k.mtheme[i]);
            again = 0;
            for (int j = 0; j < i; j++) again |= !strcmp(w, k.mix[j]);
            snprintf(k.mix[i], sizeof k.mix[i], "%s", w);
        } while (again);
    }
    memset(k.done, 0, sizeof k.done);
    k.at = 0;
    shuffle_word();
}
static void new_hunt(void)
{
    static const signed char DX[8] = {1, 0, 1, 1, -1, 0, -1, -1}, DY[8] = {0, 1, 1, -1, 0, -1, -1, 1};
    int s = SIDE[k.plevel[k.pgame]], dirs = k.plevel[k.pgame] == 0 ? 2 : k.plevel[k.pgame] == 1 ? 4 : 8, fails;
    do {
        memset(k.grid, 0, sizeof k.grid);
        k.nlist = fails = 0; k.shown = -1; learned = NULL;
        while (k.nlist < HIDE[k.plevel[k.pgame]] && fails < 400) {
            int t, n, bad = 0, d = rand() % dirs, x, y, crossed = 0;
            const char *w = any_word(k.ptheme[k.pgame], 4, SDL_min(s, 10), &t);
            n = (int)strlen(w);
            for (int i = 0; i < k.nlist; i++) bad |= strstr(w, k.list[i]) || strstr(k.list[i], w);     /* no word inside another */
            x = rand() % s; y = rand() % s;
            bad |= x + DX[d] * (n - 1) < 0 || x + DX[d] * (n - 1) >= s || y + DY[d] * (n - 1) < 0 || y + DY[d] * (n - 1) >= s;
            for (int i = 0; !bad && i < n; i++) { char c = k.grid[y + DY[d] * i][x + DX[d] * i]; if (c && c != w[i]) bad = 1; crossed += c == w[i]; }
            if (bad || crossed == n) { fails++; continue; }
            for (int i = 0; i < n; i++) k.grid[y + DY[d] * i][x + DX[d] * i] = w[i];
            snprintf(k.list[k.nlist], sizeof k.list[0], "%s", w);
            k.where[k.nlist].x = (signed char)x; k.where[k.nlist].y = (signed char)y; k.where[k.nlist].dx = DX[d]; k.where[k.nlist].dy = DY[d]; k.where[k.nlist].found = 0;
            k.nlist++;
        }
    } while (k.nlist < HIDE[k.plevel[k.pgame]]);
    for (int y = 0; y < s; y++) for (int x = 0; x < s; x++) if (!k.grid[y][x]) k.grid[y][x] = "AAABCCDEEEEFGGHIIILLMMNNOOOPPQRRRSSSTTTUUVZ"[rand() % 43];
    snprintf(info, sizeof info, "Tieni premuto e passa sopra una parola.");
}
static void ready(void) { drag_on = 0; hover = -1; mode = PLAY; won = 0; }
static void start(void)
{
    k.pgame = k.game; k.plevel[k.pgame] = k.level; k.ptheme[k.pgame] = k.game && k.level < 3 ? k.theme[k.game - 1] : NT;
    k.playing[k.pgame] = 1; k.helps[k.pgame] = 0; k.msec[k.pgame] = 0;
    if (k.pgame == SECRET) new_secret(); else if (k.pgame == MIX) new_mix(); else new_hunt();
    ready();
    store();
}
static int same_game(void) { return k.playing[k.game] && k.level == k.plevel[k.game] && (k.game == SECRET || k.level == 3 || k.theme[k.game - 1] == k.ptheme[k.game]); }     /* what is chosen is what was left */
static void choose(int g)
{
    k.game = g;
    if (!k.playing[g]) return;
    k.level = k.plevel[g];
    if (g) k.theme[g - 1] = k.ptheme[g];
}
static void go_on(void)
{
    k.pgame = k.game; k.level = k.plevel[k.pgame];
    if (k.game) k.theme[k.game - 1] = k.ptheme[k.pgame];
    if (k.pgame == SECRET) snprintf(info, sizeof info, "%s", k.told ? hint_of(k.wtheme, k.word) : "Eravamo qui. Continua!");
    else if (k.pgame == MIX) snprintf(info, sizeof info, "%s", hint_of(k.mtheme[k.at], k.mix[k.at]));
    else snprintf(info, sizeof info, "Tieni premuto e passa sopra una parola.");
    ready();
}
static int stars_now(void)
{
    if (!won) return 0;
    if (k.pgame == SECRET) { int s = k.row <= 3 ? 3 : k.row <= 5 ? 2 : 1; return SDL_max(1, s - k.helps[k.pgame]); }
    if (k.pgame == MIX) { int n = 0; for (int i = 0; i < NMIX; i++) n += k.done[i] == 1; return n == NMIX ? 3 : n >= NMIX - 2 ? 2 : n >= NMIX / 2; }
    return k.helps[k.pgame] ? k.helps[k.pgame] <= 2 ? 2 : 1 : 3;
}
static void finish(int good)
{
    toast_end = 0; won = good; k.playing[k.pgame] = 0; newbest = 0;
    int s = stars_now();
    if (s > *stars_of(k.pgame, k.plevel[k.pgame])) *stars_of(k.pgame, k.plevel[k.pgame]) = s;
    if (good) k.solved[k.pgame]++;
    if (good || k.pgame != MIX) fatto_bene("parole", good && k.plevel[k.pgame] >= 2);         /* skipping all the mixed words is not a game */
    suono(good ? SU_WIN : SU_LOSE);
    if (good && k.pgame == HUNT && !k.helps[k.pgame] && (!(*best_of(k.plevel[k.pgame])) || k.msec[k.pgame] < (Uint32)(*best_of(k.plevel[k.pgame])))) { *best_of(k.plevel[k.pgame]) = (int)SDL_max(1, k.msec[k.pgame]); newbest = 1; }
    store();
    mode = PARTY; party_at = SDL_GetTicks();
}

/* ---------------------------------------------------------------- the secret word */
static void judge(const char *g, int *c)        /* 2 right place, 1 elsewhere, 0 not there; double letters counted once each */
{
    int left[26] = {0};
    for (int i = 0; i < k.len; i++) { c[i] = g[i] == k.word[i] ? 2 : 0; if (!c[i]) left[k.word[i] - 'A']++; }
    for (int i = 0; i < k.len; i++) if (!c[i] && left[g[i] - 'A'] > 0) { c[i] = 1; left[g[i] - 'A']--; }
}
static int known(char l)                        /* what is known of a letter: -1 nothing, else the best of its colours */
{
    int b = -1, c[8];
    for (int r = 0; r < k.row; r++) { judge(k.tried[r], c); for (int i = 0; i < k.len; i++) if (k.tried[r][i] == l) b = SDL_max(b, c[i]); }
    return b;
}
static void type(char c)
{
    size_t n = strlen(k.typed);
    if (mode == PLAY && k.pgame == SECRET && n < (size_t)k.len) { k.typed[n] = c; k.typed[n + 1] = 0; suono(SU_CLICK); }
}
static void rub(void)
{
    if (k.pgame == SECRET) { size_t n = strlen(k.typed); if (n) k.typed[n - 1] = 0; }
    else if (k.pgame == MIX && k.npicked) k.npicked--;
}
static void enter_word(void)
{
    if (mode != PLAY || k.pgame != SECRET) return;
    if ((int)strlen(k.typed) < k.len) { snprintf(info, sizeof info, "Mancano ancora delle lettere: ne servono %d.", k.len); return; }
    snprintf(k.tried[k.row++], sizeof k.tried[0], "%s", k.typed);
    k.typed[0] = 0;
    if (!strcmp(k.tried[k.row - 1], k.word)) finish(1);
    else if (k.row == 6) finish(0);
    else suono(SU_STEP), snprintf(info, sizeof info, "%s", k.row == 5 ? "Ultimo tentativo: guarda bene i colori!" : k.told ? hint_of(k.wtheme, k.word) : "Verde: al posto giusto. Giallo: c’è, ma in un altro posto.");
}

/* ---------------------------------------------------------------- mixed letters */
static int is_picked(int i) { for (int j = 0; j < k.npicked; j++) if (k.picked[j] == i) return 1; return 0; }
static void next_mix(int how)
{
    k.done[k.at] = (Uint8)how;
    if (k.at + 1 == NMIX) { int any = 0; for (int i = 0; i < NMIX; i++) any |= k.done[i] < 3; finish(any); return; }
    k.at++; k.helps[k.pgame] = 0;
    shuffle_word();
}
static void take(int i)
{
    int n = (int)strlen(k.shuffled);
    char w[12] = "";
    if (mode != PLAY || i < 0 || i >= n || is_picked(i)) return;
    k.picked[k.npicked++] = i;
    if (k.npicked < n) { suono(SU_CLICK); return; }
    for (int j = 0; j < n; j++) w[j] = k.shuffled[k.picked[j]];
    if (!strcmp(w, k.mix[k.at])) { char s[60]; snprintf(s, sizeof s, "Giusto: %s!", w); next_mix(k.helps[k.pgame] ? 2 : 1); if (mode == PLAY) { say(s); suono(SU_GOOD); } return; }
    suono(SU_BAD);
    snprintf(info, sizeof info, k.plevel[k.pgame] == 3 ? "%s" : "Non è la parola che cerco. %s", hint_of(k.mtheme[k.at], k.mix[k.at]));
}
static void take_letter(char c)
{
    for (int i = 0; k.shuffled[i]; i++) if (k.shuffled[i] == c && !is_picked(i)) { take(i); return; }
}

/* ---------------------------------------------------------------- the hidden words */
static int cell_size(void) { return 396 / SIDE[k.plevel[k.pgame]]; }
static void straight(int x, int y)              /* the end of the line: always along a row, a column or a diagonal */
{
    int ax = abs(x - dx0), ay = abs(y - dy0), s = SIDE[k.plevel[k.pgame]];
    int d = SDL_max(ax, ay), sx = x > dx0 ? 1 : -1, sy = y > dy0 ? 1 : -1;
    if (ax > 2 * ay) sy = 0; else if (ay > 2 * ax) sx = 0;
    while (d && (dx0 + sx * d < 0 || dx0 + sx * d >= s || dy0 + sy * d < 0 || dy0 + sy * d >= s)) d--;
    dx1 = dx0 + sx * d; dy1 = dy0 + sy * d;
}
static void let_go(void)
{
    int n = SDL_max(abs(dx1 - dx0), abs(dy1 - dy0)) + 1, sx = (dx1 > dx0) - (dx1 < dx0), sy = (dy1 > dy0) - (dy1 < dy0), left = 0;
    char a[MAXN + 1] = "", b[MAXN + 1] = "";
    drag_on = 0;
    if (n < 2) return;
    for (int i = 0; i < n; i++) a[i] = b[n - 1 - i] = k.grid[dy0 + sy * i][dx0 + sx * i];
    for (int i = 0; i < k.nlist; i++) if (!k.where[i].found && (!strcmp(a, k.list[i]) || !strcmp(b, k.list[i]))) {
        int turned = strcmp(a, k.list[i]) != 0;
        k.where[i].found = 1;
        k.where[i].x = (signed char)(turned ? dx1 : dx0); k.where[i].y = (signed char)(turned ? dy1 : dy0);
        k.where[i].dx = (signed char)(turned ? -sx : sx); k.where[i].dy = (signed char)(turned ? -sy : sy);
        snprintf(info, sizeof info, "Trovata: %s!", k.list[i]);
        learned = meaning(k.list[i]);
        for (int j = 0; j < k.nlist; j++) left += !k.where[j].found;
        if (!left) finish(1); else suono(SU_GOOD);
        return;
    }
    suono(SU_BAD);
    snprintf(info, sizeof info, "%s non è nella lista.", a);
}
static void help(void)
{
    if (mode != PLAY) return;
    if (k.pgame == SECRET) {
        if (!k.told) { k.told = 1; k.helps[k.pgame]++; snprintf(info, sizeof info, "%s", hint_of(k.wtheme, k.word)); return; }
        int sure[8] = {0}, c[8];
        for (int r = 0; r < k.row; r++) { judge(k.tried[r], c); for (int i = 0; i < k.len; i++) sure[i] |= c[i] == 2; }
        int i = 0;
        while (i < k.len && sure[i]) i++;
        if (k.hint_at && !sure[k.hint_at - 1]) {    /* the same letter until a try was made with it or without it */
            int j = k.hint_at;
            if (k.hint_row == k.row) i = j - 1; else { while (j < k.len && sure[j]) j++; if (j < k.len) i = j; }
        }
        if (i < k.len) { if (k.hint_at != i + 1) k.helps[k.pgame]++; k.hint_at = i + 1; k.hint_row = k.row; snprintf(info, sizeof info, "%s La lettera numero %d è %c.", hint_of(k.wtheme, k.word), i + 1, k.word[i]); return; }
        snprintf(info, sizeof info, "Le hai già tutte verdi: mettile insieme!");
    } else if (k.pgame == MIX) {                /* the letters put right so far stay, then the next one is put */
        const char *w = k.mix[k.at];
        int good = 0;
        k.helps[k.pgame]++;
        while (good < k.npicked && k.shuffled[k.picked[good]] == w[good]) good++;
        k.npicked = good;
        take_letter(w[good]);
    } else {
        for (int i = 0; i < k.nlist; i++) if (!k.where[i].found) { if (k.shown != i) k.helps[k.pgame]++; k.shown = i; snprintf(info, sizeof info, "%s comincia nella casella gialla.", k.list[i]); return; }
    }
}

/* ---------------------------------------------------------------- drawing */
static void tile(int x, int y, int q, char l, Uint32 c, SDL_Color fg)
{
    char s[2] = {l, 0};
    TTF_Font *f = q >= 50 ? f36 : q >= 38 ? f24 : f18;
    rbox(x, y, q, q, q / 5, c);
    if (l) text(f, s, x + q / 2, y + (q - TTF_FontHeight(f)) / 2, fg, 1, 0);
}
static void draw_menu(void)
{
    static const char *A = "LUNA", *C = "GATTOSOLELUPOMARE";
    char s[120], t[20];
    put(plain, scr, 0, 0);
    nitems = 0;
    header("Parole", 0);
    for (int i = 0; i < NGAME; i++) {
        int x = 24 + i * 256, y = 70, on = i == k.game;
        if (on || is_hover()) rbox(x - 4, y - 4, 248, 158, 24, on ? SUN : MAUVE);
        rbox(x, y, 240, 150, 20, on ? MAUVE : PLUM);
        if (i == SECRET) for (int j = 0; j < 4; j++) tile(x + 30 + j * 46, y + 22, 42, A[j], j == 0 || j == 3 ? GREEN : j == 1 ? SUN : GREY, j == 1 ? DARK : WHITE);
        if (i == MIX) for (int j = 0; j < 5; j++) tile(x + 14 + j * 43, y + 18 + j % 2 * 8, 39, "TGOAT"[j], 0xffffff, DARK);
        if (i == HUNT) for (int j = 0; j < 16; j++) tile(x + 40 + j % 8 * 20, y + 24 + j / 8 * 20, 18, C[j], j < 5 ? GREEN : 0xffffff, j < 5 ? WHITE : DARK);
        text(f20, GNAME[i], x + 120, y + 88, WHITE, 1, 0);
        text(f15, GSUB[i], x + 120, y + 116, on ? WHITE : LILAC, 1, 0);
        add(K_GAME, i, (SDL_Rect){x, y, 240, 150});
    }
    for (int i = 0; i < NLV; i++) pill(24 + i * 191, 242, 179, 46, LNAME[i], K_LEVEL, i, i == k.level ? SUN : PLUM, i == k.level ? DARK : WHITE);
    if (k.level == 3) text(f16, k.game == SECRET ? "Sei lettere, sei tentativi, parole rare: alla fine scopri che cosa vogliono dire." : k.game == MIX ? "Parole rare: leggi la spiegazione e trova la parola." : "Parole rare: quando ne trovi una, scopri che cosa vuol dire.", W / 2, 314, WHITE, 1, 0);
    else if (k.game != SECRET) for (int i = 0; i <= NT; i++) { int t2 = k.theme[k.game - 1]; pill(24 + i * 84, 306, 80, 36, i == NT ? "Tutte" : TH[i].name, K_THEME, i, i == t2 ? 0xffffff : PLUM, i == t2 ? DARK : WHITE); }
    else { snprintf(s, sizeof s, "%d lettere, sei tentativi.", LETTERS[k.level]); text(f16, s, W / 2, 314, WHITE, 1, 0); }
    if (same_game()) snprintf(s, sizeof s, "Questa partita è a metà: puoi continuarla");
    else if (k.playing[k.game]) snprintf(s, sizeof s, "Se giochi qui, si chiude la partita lasciata a metà: %s", LNAME[k.plevel[k.game]]);
    else if (k.game == HUNT && (*best_of(k.level))) { Uint32 m = (Uint32)(*best_of(k.level)) / 1000; snprintf(t, sizeof t, "%u:%02u", m / 60, m % 60); snprintf(s, sizeof s, "Il tuo tempo migliore: %s", t); }
    else if (k.solved[k.game]) snprintf(s, sizeof s, k.game == SECRET ? "Parole indovinate: %d" : "Partite finite: %d", k.solved[k.game]);
    else snprintf(s, sizeof s, "Qui non hai ancora giocato");
    text(f16, s, W / 2, 362, LILAC, 1, 0);
    if (same_game()) { pill(190, 404, 200, 48, "Nuova partita", K_START, 0, 0xffffff, DARK); pill(410, 404, 200, 48, "Continua", K_GOON, 0, SUN, DARK); }
    else pill(300, 404, 200, 48, "Gioca", K_START, 0, SUN, DARK);
}
static void draw_secret(void)
{
    static const char *ROW[3] = {"QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM"};
    int q = 56, x0 = 20 + (372 - k.len * 62) / 2, c[8];
    for (int r = 0; r < 6; r++) {
        if (r < k.row) judge(k.tried[r], c);
        for (int i = 0; i < k.len; i++) {
            int x = x0 + i * 62, y = 74 + r * 62;
            if (r < k.row) tile(x, y, q, k.tried[r][i], c[i] == 2 ? GREEN : c[i] ? SUN : GREY, c[i] == 1 ? DARK : WHITE);
            else {
                int now = r == k.row && mode == PLAY, n = (int)strlen(k.typed);
                rbox(x, y, q, q, 11, now ? i == n ? SUN : 0xb48ae0 : MAUVE);
                rbox(x + 3, y + 3, q - 6, q - 6, 9, PLUM);
                if (now && i < n) { char s[2] = {k.typed[i], 0}; text(f36, s, x + q / 2, y + (q - TTF_FontHeight(f36)) / 2, WHITE, 1, 0); }
            }
        }
    }
    rbox(412, 74, 372, 92, 18, NIGHT);
    para(f16, info, 430, 88, 338, 22, WHITE);
    for (int r = 0; r < 3; r++) for (int i = 0; ROW[r][i]; i++) {
        int x = 412 + r * 18 + i * 37, y = 186 + r * 46, w = known(ROW[r][i]);
        char s[2] = {ROW[r][i], 0};
        if (is_hover()) rbox(x - 3, y - 3, 39, 46, 11, 0xffffff);
        rbox(x, y, 33, 40, 9, w == 2 ? GREEN : w == 1 ? SUN : w == 0 ? 0x4a2a63 : 0xffffff);
        text(f18, s, x + 16, y + 9, w == 2 ? WHITE : w == 0 ? (SDL_Color){140, 118, 165, 255} : DARK, 1, 0);
        add(K_KEY, ROW[r][i], (SDL_Rect){x, y, 35, 43});
    }
    pill(412, 340, 180, 46, "Cancella", K_RUB, 0, 0xffffff, DARK);
    pill(604, 340, 180, 46, "Invio", K_ENTER, 0, SUN, DARK);
    pill(508, 400, 180, 46, "Aiuto", K_HELP, 0, 0x6fd38b, DARK);
}
static void draw_mix(void)
{
    char s[60];
    const char *w = k.mix[k.at];
    int n = (int)strlen(w), q = n > 9 ? 62 : 68, st = q + 8, x0 = (W - n * st + 8) / 2;
    for (int i = 0; i < NMIX; i++) disc(scr, W / 2 - 98 + i * 28, 86, i == k.at ? 10 : 8, k.done[i] == 1 ? GREEN : k.done[i] ? SUN : i == k.at ? 0xffffff : MAUVE);
    text(f18, info, W / 2, 116, YELLOW, 1, 760);
    for (int i = 0; i < n; i++) {
        int x = x0 + i * st;
        rbox(x, 164, q, q, 13, MAUVE); rbox(x + 3, 167, q - 6, q - 6, 11, NIGHT);
        if (i < k.npicked) { if (is_hover()) rbox(x - 4, 160, q + 8, q + 8, 16, SUN); tile(x, 164, q, k.shuffled[k.picked[i]], 0x6fd38b, DARK); add(K_PUT, i, (SDL_Rect){x, 164, q, q}); }
    }
    for (int i = 0; i < n; i++) if (!is_picked(i)) {
        int x = x0 + i * st;
        if (is_hover()) rbox(x - 4, 276, q + 8, q + 8, 16, SUN);
        tile(x, 280, q, k.shuffled[i], 0xffffff, DARK);
        add(K_TAKE, i, (SDL_Rect){x, 280, q, q});
    }
    snprintf(s, sizeof s, "Parola %d di %d", k.at + 1, NMIX);
    text(f20, s, 780, 20, WHITE, 2, 0);
    pill(130, 390, 170, 46, "Cancella", K_RUB, 0, 0xffffff, DARK);
    pill(315, 390, 170, 46, "Aiuto", K_HELP, 0, 0x6fd38b, DARK);
    pill(500, 390, 170, 46, "Salta", K_SKIP, 0, 0xffffff, DARK);
}
static void band(int xa, int ya, int xb, int yb, Uint32 c)      /* a thick line over the letters */
{
    int q = cell_size(), n = SDL_max(abs(xb - xa), abs(yb - ya)) * 6;
    for (int i = 0; i <= n; i++) disc(scr, 20 + (xa + (double)(xb - xa) * i / SDL_max(1, n) + .5) * q, 70 + (ya + (double)(yb - ya) * i / SDL_max(1, n) + .5) * q, q * .42, c);
}
static void draw_hunt(void)
{
    static const Uint32 PASTEL[10] = {0xffc9c9, 0xc9e6ff, 0xccf2d0, 0xffe3a8, 0xe2d2ff, 0xffd0ea, 0xbdf0ec, 0xffd8b8, 0xe6f0b0, 0xd6dcea};
    int q = cell_size(), s = SIDE[k.plevel[k.pgame]], left = 0;
    char t[60];
    rbox(16, 66, q * s + 8, q * s + 8, 16, 0xffffff);
    for (int i = 0; i < k.nlist; i++) if (k.where[i].found) { int n = (int)strlen(k.list[i]) - 1; band(k.where[i].x, k.where[i].y, k.where[i].x + k.where[i].dx * n, k.where[i].y + k.where[i].dy * n, PASTEL[i]); }
    if (k.shown >= 0 && k.shown < k.nlist && !k.where[k.shown].found) band(k.where[k.shown].x, k.where[k.shown].y, k.where[k.shown].x, k.where[k.shown].y, SUN);
    if (drag_on) band(dx0, dy0, dx1, dy1, SUN);
    TTF_Font *f = k.plevel[k.pgame] ? f20 : f24;
    for (int y = 0; y < s; y++) for (int x = 0; x < s; x++) { char l[2] = {k.grid[y][x], 0}; text(f, l, 20 + x * q + q / 2, 70 + y * q + (q - TTF_FontHeight(f)) / 2, DARK, 1, 0); }
    rbox(440, 66, 344, 290, 18, PLUM);
    for (int i = 0; i < k.nlist; i++) {
        int x = 460 + i % 2 * 164, y = 82 + i / 2 * 42;
        left += !k.where[i].found;
        if (k.where[i].found) rbox(x - 6, y - 4, 158, 34, 12, PASTEL[i]);
        text(f18, k.list[i], x + 4, y + 2, k.where[i].found ? DARK : WHITE, 0, 146);
    }
    if (learned && k.plevel[k.pgame] == 3) para(f15, learned, 460, 298, 310, 19, YELLOW);
    snprintf(t, sizeof t, left == 1 ? "Ne manca una" : "Ne mancano %d", left);
    text(f20, t, 780, 20, WHITE, 2, 0);
    rbox(440, 366, 344, 44, 14, NIGHT);
    text(f16, info, 612, 378, WHITE, 1, 328);
    pill(522, 422, 180, 44, "Aiuto", K_HELP, 0, 0x6fd38b, DARK);
}
static void draw_end(void)
{
    char s[120];
    int n = stars_now(), alone = 0;
    put(plain, scr, 0, 0);
    nitems = 0;
    header(GNAME[k.pgame], 1);
    rbox(150, 80, 500, 376, 26, PLUM);
    text(f28, n == 3 ? "Fantastico!" : n == 2 ? "Molto bene!" : won ? "Ce l’hai fatta!" : "Non questa volta", W / 2, 98, WHITE, 1, 0);
    for (int i = 0; i < 3; i++) put(star[i < n], scr, W / 2 - 124 + i * 88, 146);
    if (k.pgame == SECRET) { for (int i = 0; i < k.len; i++) tile(W / 2 - k.len * 30 + i * 60 + 2, 240, 56, k.word[i], GREEN, WHITE); snprintf(s, sizeof s, won ? k.row == 1 ? "Al primo tentativo!" : "Indovinata in %d tentativi" : "La parola era questa. Riproviamo?", k.row); }
    else if (k.pgame == MIX) { for (int i = 0; i < NMIX; i++) alone += k.done[i] == 1; snprintf(s, sizeof s, alone == 1 ? "%d parola su %d tutta da solo" : "%d parole su %d tutte da solo", alone, NMIX); }
    else if (k.helps[k.pgame]) snprintf(s, sizeof s, k.helps[k.pgame] == 1 ? "Tutte trovate, con un aiuto" : "Tutte trovate, con %d aiuti", k.helps[k.pgame]);
    else snprintf(s, sizeof s, "Tutte trovate in %u:%02u", k.msec[k.pgame] / 60000, k.msec[k.pgame] / 1000 % 60);
    text(f20, s, W / 2, k.pgame == SECRET ? 316 : 256, YELLOW, 1, 480);
    if (k.pgame == SECRET && k.plevel[k.pgame] == 3 && meaning(k.word)) para(f16, meaning(k.word), 170, 343, 460, 20, WHITE);
    if (newbest) text(f16, "È il tuo nuovo record!", W / 2, 300, WHITE, 1, 0);
    pill(190, 386, 200, 48, "Ancora", K_AGAIN, 0, SUN, DARK);
    pill(410, 386, 200, 48, "Scegli", K_MENU, 0, 0xffffff, DARK);
}
static void draw(void)
{
    if (!(scr = SDL_GetWindowSurface(win))) return;
    Uint32 t = SDL_GetTicks();
    if (mode == MENU) draw_menu();
    else if (mode == END) draw_end();
    else {
        put(plain, scr, 0, 0);
        nitems = 0;
        header(GNAME[k.pgame], 1);
        if (k.pgame == SECRET) draw_secret(); else if (k.pgame == MIX) draw_mix(); else draw_hunt();
    }
    draw_toast(W / 2, k.pgame == MIX ? 235 : 424);
    SDL_UpdateWindowSurface(win);
    if (getenv("EEE_TIMES")) { printf("page %d drawn in %u ms\n", mode, SDL_GetTicks() - t); fflush(stdout); }
}

/* ---------------------------------------------------------------- input */
static int press(int kind, int arg)
{
    if (mode == PARTY && kind != K_BACK) return 1;
    switch (kind) {
    case K_BACK: if (mode == MENU) return 0; store(); toast_end = 0; mode = MENU; hover = -1; break;
    case K_GAME: choose(arg); break;
    case K_LEVEL: k.level = arg; break;
    case K_THEME: k.theme[k.game - 1] = arg; break;
    case K_START: start(); break;
    case K_AGAIN: k.game = k.pgame; k.level = k.plevel[k.pgame]; start(); break;
    case K_GOON: go_on(); break;
    case K_MENU: mode = MENU; break;
    case K_KEY: type((char)arg); break;
    case K_ENTER: enter_word(); break;
    case K_RUB: rub(); break;
    case K_HELP: help(); break;
    case K_TAKE: take(arg); break;
    case K_PUT: k.npicked = arg; break;         /* from this letter on, all go back */
    case K_SKIP: { char s[60]; snprintf(s, sizeof s, "Era %s", k.mix[k.at]); next_mix(3); if (mode == PLAY) say(s); else snprintf(info, sizeof info, "%s", s); break; }
    }
    return 1;
}
static int key(SDL_KeyboardEvent *e)
{
    SDL_Keycode s = e->keysym.sym;
    if (kit_key(e)) return 1;
    int enter = !e->repeat && (s == SDLK_RETURN || s == SDLK_KP_ENTER), dx = (s == SDLK_RIGHT) - (s == SDLK_LEFT), dy = (s == SDLK_DOWN) - (s == SDLK_UP);
    if (s == SDLK_ESCAPE) return e->repeat ? 1 : press(K_BACK, 0);
    if (mode == MENU) {
        if (dx) choose((k.game + dx + NGAME) % NGAME);
        if (dy) k.level = (k.level + dy + NLV) % NLV;
        if (enter) press(same_game() ? K_GOON : K_START, 0);
    } else if (mode == END) { if (enter) press(K_AGAIN, 0); }
    else if (mode == PLAY) {
        if (s == SDLK_BACKSPACE) rub();
        if (enter) enter_word();
        if (s >= SDLK_a && s <= SDLK_z && !e->repeat && !(e->keysym.mod & (KMOD_CTRL | KMOD_ALT))) { char c = (char)(s - SDLK_a + 'A'); if (k.pgame == SECRET) type(c); else if (k.pgame == MIX) take_letter(c); }
    }
    return 1;
}
static int at(int x, int y)
{
    for (int i = nitems - 1; i >= 0; i--) if (SDL_PointInRect(&(SDL_Point){x, y}, &items[i].r)) return i;
    return -1;
}
static int in_grid(int px, int py, int *x, int *y)
{
    int q = cell_size(), s = SIDE[k.plevel[k.pgame]];
    *x = SDL_clamp((px - 20) / q, 0, s - 1); *y = SDL_clamp((py - 70) / q, 0, s - 1);
    return px >= 20 && py >= 70 && px < 20 + q * s && py < 70 + q * s;
}

/* ---------------------------------------------------------------- the "?" */
/* the pointer cards */
static int my_cards(int x, int y)
{
    int i = at(x, y);
    if (i < 0) return 0;
    SDL_Rect r = items[i].r;
    switch (items[i].kind) {
    case K_BACK: return card_barra(r, mode == MENU ? "Esci" : "Indietro", mode == MENU ? NULL : "La partita resta com’è");
    case K_HELP: aiuto_card(r, NULL, "Aiuto", "Un indizio, o una lettera", NULL); return 1;
    case K_SKIP: aiuto_card(r, NULL, "Salta", "Passa a un’altra parola", NULL); return 1;
    }
    return 0;
}
static void help_tips(void)
{
    if (mode == MENU) {
        aiuto_example("esempio_parole", "Tre giochi con le parole italiane.");
        aiuto_item(K_GAME, -1, "Scegli il gioco:\n@ic_scudo Parola segreta|la indovini dai colori\n@ic_gira Lettere mischiate|le rimetti in ordine\n@ic_lente Caccia alle parole|le trovi nella griglia");
        aiuto_item(K_LEVEL, -1, "Più è difficile, più le parole sono lunghe. In Esperto sono rare, e impari che cosa vogliono dire.");
        aiuto_item(K_THEME, -1, "Scegli di che cosa parlano le parole. Tutte mescola gli argomenti.");
        aiuto_item(K_GOON, -1, "Riprende la partita lasciata a metà.");
        aiuto_item(K_START, -1, "Comincia una partita nuova.");
        aiuto_key("Clic", "sceglie");
        aiuto_key("Destra, sinistra", "cambiano gioco");
        aiuto_key("Su, giù", "cambiano livello");
        aiuto_key("Invio", "comincia o continua");
        aiuto_key("Esc", "chiude Parole");
    } else if (k.pgame == SECRET && mode != END) {
        aiuto_first("segreta");
        aiuto_say("C’è una parola segreta. Scrivi una parola: i colori ti dicono quanto ci sei vicino.\n@c_4cc06a Verde|la lettera è al posto giusto\n@c_ffd45c Giallo|la lettera c’è, ma in un altro posto\n@c_9a8bb0 Grigio|la lettera non c’è");
        aiuto_item(K_KEY, -1, "Scrivi con la tastiera, o clicca le lettere qui. Anche loro cambiano colore.");
        aiuto_item(K_ENTER, -1, "Prova la parola. Hai sei tentativi.");
        aiuto_item(K_HELP, -1, "Aiuto ti dà un indizio, e se serve una lettera.");
        aiuto_key("Lettere", "scrivono la parola");
        aiuto_key("Cancella", "toglie l’ultima lettera");
        aiuto_key("Invio", "prova la parola");
        aiuto_key("Clic", "sulle lettere, come i tasti");
    } else if (k.pgame == MIX && mode != END) {
        aiuto_first("mischiate");
        aiuto_say("Le lettere di una parola si sono mischiate: rimettile in ordine.");
        aiuto_item(K_TAKE, -1, "Clicca le lettere una dopo l’altra, o scrivile con la tastiera.");
        aiuto_item(K_PUT, -1, "Clicca una lettera già messa per toglierla.");
        aiuto_item(K_HELP, -1, "Aiuto mette al suo posto la prossima lettera.");
        aiuto_item(K_SKIP, -1, "Salta e passa a un’altra parola.");
        aiuto_key("Lettere", "le mettono in fila");
        aiuto_key("Cancella", "toglie l’ultima lettera");
        aiuto_key("Clic", "mette o toglie una lettera");
    } else if (mode != END) {
        aiuto_first("caccia");
        aiuto_say("Le parole dell’elenco sono nascoste tra le lettere.");
        aiuto_area(20, 70, 400, 400, "Trascina dalla prima all’ultima lettera della parola. Può essere in orizzontale, in verticale o in diagonale.");
        aiuto_area(440, 66, 344, 290, "Quando ne trovi una, qui si colora.");
        aiuto_item(K_HELP, -1, "Aiuto ti mostra da dove comincia una parola.");
        aiuto_key("Trascina", "dalla prima all’ultima lettera");
    } else { aiuto_say("Ancora comincia un’altra partita uguale, Scegli torna al menu."); aiuto_key("Invio", "gioca ancora"); }
}

int main(void)
{
    kit_start("Parole");
    aiuto_tell = help_tips; aiuto_cards = my_cards;
    srand((unsigned)time(NULL) ^ (unsigned)getpid() << 8);
    SDL_Surface *b = pic("bg_plain");
    plain = SDL_ConvertSurface(b, scr->format, 0);
    if (!plain) return 1;
    SDL_FreeSurface(b);
    SDL_SetSurfaceBlendMode(plain, SDL_BLENDMODE_NONE);
    f36 = font("Rubik-Bold", 36); f24 = font("Rubik-Bold", 24);
    home[0] = pic("b_esci"); home[1] = pic("b_esci_f"); back[0] = pic("b_indietro"); back[1] = pic("b_indietro_f");
    star[0] = pic("sistema_stella0"); star[1] = pic("sistema_stella1");
    load();
    printf("parole ready after %u ms\n", SDL_GetTicks());
    fflush(stdout);
    draw();
    Uint32 last = SDL_GetTicks(), kept_at = 0;
    for (;;) {
        SDL_Event ev;
        int again = 0, x, y;
        if (SDL_WaitEventTimeout(&ev, mode == PARTY ? 100 : 400)) do switch (ev.type) {
            case SDL_QUIT: store(); return 0;
            case SDL_WINDOWEVENT: again = 1; break;
            case SDL_KEYDOWN: if (!key(&ev.key)) { store(); return 0; } again = 1; break;
            case SDL_MOUSEMOTION: {
                if (drag_on) {
                    int ox = dx1, oy = dy1;
                    if (!(ev.motion.state & SDL_BUTTON_LMASK)) { drag_on = 0; again = 1; break; }
                    in_grid(ev.motion.x, ev.motion.y, &x, &y); straight(x, y);
                    again |= ox != dx1 || oy != dy1;
                    break;
                }
                int h = at(ev.motion.x, ev.motion.y);
                if (h != hover) { hover = h; again = 1; }
                break; }
            case SDL_MOUSEBUTTONDOWN: {
                if (ev.button.button != SDL_BUTTON_LEFT) break;
                if (mode == PLAY && k.pgame == HUNT && in_grid(ev.button.x, ev.button.y, &x, &y)) { drag_on = 1; dx0 = dx1 = x; dy0 = dy1 = y; again = 1; break; }
                int i = at(ev.button.x, ev.button.y);
                if (i >= 0 && !press(items[i].kind, items[i].arg)) { store(); return 0; }
                again = 1;
                break; }
            case SDL_MOUSEBUTTONUP: if (ev.button.button == SDL_BUTTON_LEFT && drag_on) { if (mode == PLAY) let_go(); drag_on = 0; again = 1; } break;
        } while (SDL_PollEvent(&ev));
        Uint32 t = SDL_GetTicks();
        if (mode == PLAY) k.msec[k.pgame] += SDL_min(1000, t - last);
        last = t;
        if (mode == PLAY && t - kept_at > 8000) { store(); kept_at = t; }       /* if the battery dies, only some seconds are lost */
        if (mode == PARTY && t - party_at > 1500) { mode = END; again = 1; }
        if (toast_end && SDL_TICKS_PASSED(t, toast_end)) { toast_end = 0; again = 1; }
        if (again) {
            draw();
            SDL_GetMouseState(&x, &y);
            int h = at(x, y);
            if (h != hover && !drag_on) { hover = h; draw(); }
        }
    }
}
