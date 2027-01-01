/* Crea una storia: one story, made step by step with the other programs. Seven steps: the idea, the plan, the text (Scrivi), the scenes (Disegno,
   Mattoncini, Architetto), the comic or the film (Fumetti, Cartoni), the music (Canzoni, Ritmi, Tastiera), and the book that puts it all together.
   This program starts the others, waits, and adds to the story what was saved there. The works stay in "I miei lavori"; here are only their names.
   One file for each story in ~/.storie. The book can be saved as pictures in a folder of "I miei lavori". */
#include "kit.h"
#include <signal.h>
#include <stddef.h>
#include <sys/wait.h>
#include "suoni.h"
#include "premi.h"
#include "comune.h"
#include "campo.h"

enum { LIST, PATH, IDEA, PLAN, MAKE, BOOK };
enum { S_IDEA, S_PLAN, S_TEXT, S_SCENE, S_FILM, S_MUSIC, S_BOOK, NSTEP };
enum { K_BACK, K_NEW, K_STORY, K_STEP, K_NEXT, K_TURN, K_LUCKY, K_FIELD, K_APP, K_WORK, K_MINE, K_PAGE, K_LEFT, K_RIGHT, K_PLAY, K_SAVE, K_OFF };
enum { MAXST = 60, NW = 4, PER = 8, NHERO = 14, NPLACE = 14, NTROUBLE = 14, MAXPG = 60 };
#define RGB(c) ((SDL_Color){(c) >> 16, ((c) >> 8) & 255, (c) & 255, 255})
#define PAPER 0xfffaf0
#define SOFT 0x8b78a6
#define YELLOW_ RGB(0xffd45c)
#define GREEN 0x1f8f4e
typedef struct { SDL_Rect r; int kind, arg; } Item;
typedef struct { char mark[8]; int hero, place, trouble, done, made, changed, shown; char title[60], author[40], plan[4][240], work[4][NW][256], book[256]; } Story;     /* book: the folder it was saved in; done: one bit for each step; made, changed: days. New things only at the end */
typedef struct { const char *name, *sub; } StepName;
static const StepName STEP[NSTEP] = {{"Idea", "chi, dove, che cosa"}, {"Piano", "inizio, problema, fine"}, {"Testo", "con Scrivi"}, {"Scene", "i tuoi disegni"}, {"Fumetto o film", "come preferisci"}, {"Musica", "la tua colonna sonora"}, {"Libro", "mostralo a tutti"}};
static const char *HERO[NHERO] = {"bambina", "bambino", "amica", "amico", "nonna", "astronauta", "eroina", "pirata", "maga", "robot", "alieno", "drago", "gatto", "cane"};
static const char *HNAME[NHERO] = {"una bambina", "un bambino", "un’inventrice", "un esploratore", "una nonna", "un astronauta", "una supereroina", "un pirata", "una maga", "un robot", "un alieno", "un drago", "un gatto", "un cane"};
static const char *PLACE[NPLACE] = {"bosco", "castello", "citta", "spazio", "mare", "spiaggia", "neve", "caverna", "scuola", "camera", "astronave", "prato", "notte", "palco"};
static const char *PNAME[NPLACE] = {"in un bosco", "in un castello", "in città", "su un pianeta lontano", "in fondo al mare", "su una spiaggia", "tra la neve", "in una caverna", "a scuola", "in una camera", "su un’astronave", "su un prato", "in una città di notte", "a teatro"};
static const char *TROUBLE[NTROUBLE] = {"perde una cosa importante", "trova una mappa misteriosa", "sente un rumore strano", "deve mantenere un segreto", "diventa grande come una formica", "incontra qualcuno che ha paura", "deve arrivare prima del tramonto",
    "scopre una porta nascosta", "riceve una lettera senza firma", "non riesce più a tornare a casa", "trova un uovo che si muove", "fa una promessa difficile", "rompe una cosa che non è sua", "capisce la lingua degli animali"};
static const char *ASK[4] = {"Chi è, e che cosa vuole?", "Che cosa va storto?", "Che cosa prova a fare?", "Come finisce?"};
static const char *GHOST[4] = {"Com’è il protagonista? Che cosa desidera più di tutto?", "Qual è il problema? Chi o che cosa lo crea?", "Il primo tentativo va male… E poi? Chi lo aiuta?", "Il problema si risolve? Che cosa è cambiato?"};
typedef struct { const char *cmd, *name, *moon; int kinds; } Prog;
static const struct { Prog p[3]; int n, kinds; const char *say, *none, *tip[3]; } WORK[4] = {
    {{{"scrivi", "Scrivi", "moon_scrivi", L_TESTO}}, 1, L_TESTO, "Scrivi la tua storia", "Nel foglio trovi già il titolo e le frasi del piano. Allungale!",
        {"Che cosa vede, sente, pensa?", "Fai parlare i personaggi", "Rileggi a voce alta"}},
    {{{"disegno", "Disegno", "moon_disegno", L_DISEGNO}, {"mattoncini", "Mattoncini", "moon_mattoncini", L_MATTONCINI | L_FOTO}, {"architetto", "Architetto", "moon_casa", L_CASA | L_SFONDO | L_FOTO}}, 3, L_IMMAGINI, "Disegna o costruisci i posti", "Da una a quattro scene: l’inizio, il problema, il finale.",
        {"Dove succede?", "Chi c’è nella scena?", "Uguale al testo?"}},
    {{{"fumetti", "Fumetti", "moon_fumetti", L_FUMETTO}, {"cartoni", "Cartoni animati", "moon_cartoni", L_FILM}}, 2, L_FUMETTO | L_FILM, "Racconta una parte a fumetti, o in un film", "Basta il momento più bello. Puoi usare le tue scene come sfondo.",
        {"Scegli un momento", "Poche parole", "Si capisce senza testo?"}},
    {{{"canzoni", "Canzoni", "moon_canzoni", L_CANZONE}, {"ritmi", "Ritmi", "moon_ritmi", L_RITMO}, {"tastiera", "Tastiera", "moon_tastiera", L_TASTIERA}}, 3, L_CANZONE | L_RITMO | L_TASTIERA, "Componi la musica della storia", "Allegra, misteriosa o lenta? Pensa a come ti fa sentire la storia.",
        {"Che emozione è?", "Una musica breve", "Ascoltala guardando le scene"}}};

static SDL_Surface *plain, *back_[2][2], *prev_[2], *next_[2], *icon[NSTEP], *face, *hero_s, *big_bg, *moon[4][3], *thumb[NW], *cover[PER];
static TTF_Font *f36, *fr20;
static int hero_i = -1, bg_i = -1;
static Item items[60];
static int nitems, hover = -1, mode, cur_step, nst, list_page, page, npage, pick_row, stop, eat, focus = -1, dirty, drag_;
static char file_[MAXST][16], cur_file[16];
static Story st, list_[PER];
static Campo f_title = {.r = {204, 11, 400, 42}, .ghost = "Dai un titolo alla storia", .lh = 26}, f_plan[4], f_author = {.r = {470, 64, 300, 42}, .ghost = "Scritto da…", .lh = 26};
enum { P_COVER, P_TEXT, P_PIC, P_FILM, P_MUSIC, P_END };
static struct { int kind, y, h; char name[256]; } pg[MAXPG];
static SDL_Surface *page_pic; static char page_name[256];

/* ---------------------------------------------------------------- files */
static void folder(char *p, size_t n, const char *f) { const char *h = getenv("HOME"); snprintf(p, n, "%s/.storie", h ? h : "/tmp"); if (!*f) { mkdir(p, 0755); return; } size_t l = strlen(p); snprintf(p + l, n - l, "/%s", f); }
static int read_story(const char *f, Story *s)
{
    char p[700];
    static Story t;
    folder(p, sizeof p, f);
    FILE *g = fopen(p, "rb");
    if (!g) return 0;
    memset(&t, 0, sizeof t);
    size_t n = fread(&t, 1, sizeof t, g);
    fclose(g);
    if (n < offsetof(Story, work) + sizeof t.work || memcmp(t.mark, "STORIA1", 8)) return 0;
    t.title[sizeof t.title - 1] = t.author[sizeof t.author - 1] = 0;
    for (int i = 0; i < 4; i++) { t.plan[i][sizeof t.plan[0] - 1] = 0; for (int j = 0; j < NW; j++) { char *w = t.work[i][j]; w[255] = 0; if (*w == '/' || *w == '.' || strstr(w, "/.")) *w = 0; } }
    t.hero = SDL_clamp(t.hero, 0, NHERO - 1); t.place = SDL_clamp(t.place, 0, NPLACE - 1); t.trouble = SDL_clamp(t.trouble, 0, NTROUBLE - 1);
    t.book[sizeof t.book - 1] = 0; if (strchr(t.book, '/') || *t.book == '.') *t.book = 0;
    *s = t;
    return 1;
}
static int keep(void)                           /* saves by itself, after every change */
{
    char p[700], t[720], d[700];
    if (!*cur_file) return 1;
    folder(d, sizeof d, ""); folder(p, sizeof p, cur_file); snprintf(t, sizeof t, "%s.tmp", p);
    memcpy(st.mark, "STORIA1", 8);
    static Story was;                           /* changed is the day of a real change: not of opening it, of a step passed over or of saving the book */
    if (!read_story(cur_file, &was) || memcmp(&was.hero, &st.hero, 3 * sizeof st.hero) || strcmp(was.title, st.title) || strcmp(was.author, st.author) || memcmp(was.plan, st.plan, sizeof st.plan) || memcmp(was.work, st.work, sizeof st.work)) st.changed = p_today();
    FILE *f = fopen(t, "wb");
    int ok = f && fwrite(&st, sizeof st, 1, f) == 1 && !fflush(f) && !fsync(fileno(f));
    if (f && fclose(f)) ok = 0;
    if (!ok || rename(t, p)) { fprintf(stderr, "saving %s failed\n", p); unlink(t); say("Non riesco a salvare: forse il disco è pieno"); return 0; }
    dirty = 0;
    return 1;
}
static int later(const void *a, const void *b)
{
    char p[700], q[700];
    struct stat s = {0}, t = {0};
    folder(p, sizeof p, a); folder(q, sizeof q, b);
    stat(p, &s); stat(q, &t);
    return s.st_mtime != t.st_mtime ? (s.st_mtime < t.st_mtime ? 1 : -1) : strcmp(b, a);
}
static SDL_Surface *scene_small(const Story *s, int w, int h);
static void load_list(void)
{
    char p[700];
    struct dirent *e;
    nst = 0;
    folder(p, sizeof p, "");
    DIR *d = opendir(p);
    while (d && (e = readdir(d)) && nst < MAXST) if (*e->d_name == 's' && strlen(e->d_name) < 15 && !strchr(e->d_name, '.')) strcpy(file_[nst++], e->d_name);
    if (d) closedir(d);
    qsort(file_, (size_t)nst, sizeof file_[0], later);
    int pages = (nst + 1 + PER - 1) / PER;
    list_page = SDL_clamp(list_page, 0, pages - 1);
    for (int i = 0; i < PER; i++) {
        int k = list_page * PER + i - 1;
        SDL_FreeSurface(cover[i]); cover[i] = NULL; memset(&list_[i], 0, sizeof list_[i]);
        if (k >= 0 && k < nst && read_story(file_[k], &list_[i])) cover[i] = scene_small(&list_[i], 166, 97);
    }
}
static int exists(const char *n) { char p[1024]; struct stat s; snprintf(p, sizeof p, "%s/%s", workdir, n); return *n && !stat(p, &s) && S_ISREG(s.st_mode); }
static int works_of(int k) { int n = 0; for (int i = 0; i < NW; i++) n += *st.work[k][i] && exists(st.work[k][i]); return n; }
static int ready(int s)                         /* has this step something in it? */
{
    if (s == S_IDEA) return st.done & 1;
    if (s == S_PLAN) { int n = 0; for (int i = 0; i < 4; i++) n += *st.plan[i] != 0; return n >= 3; }
    if (s == S_BOOK) return st.shown != 0;
    return works_of(s - S_TEXT) > 0;
}
static int next_step(void) { for (int i = 0; i < NSTEP; i++) if (!ready(i) && !(st.done & 1 << i)) return i; return S_BOOK; }

/* ---------------------------------------------------------------- pictures */
static void want_hero(int i, int pose, int look)
{
    static int p_ = -1, l_ = -1;
    static const double HEAD[6][2] = {{60, 43}, {60, 43}, {60, 44}, {58, 43}, {67, 43}, {54, 59}};
    char n[60];
    if (hero_i == i && p_ == pose && l_ == look) return;
    hero_i = i; p_ = pose; l_ = look;
    SDL_FreeSurface(hero_s);
    snprintf(n, sizeof n, "fumetti_p_%s%d", HERO[i], pose); hero_s = pic(n);
    snprintf(n, sizeof n, "fumetti_v%d", look); face = pic(n);
    put(face, hero_s, (int)lround((HEAD[pose][0] + 6) * 256 / 132.) - 64, (int)lround((HEAD[pose][1] + 14) * 256 / 132.) - 56);
    SDL_FreeSurface(face);
}
static void want_place(int i)                   /* 800 x 469 */
{
    char n[60];
    if (bg_i == i) return;
    bg_i = i; SDL_FreeSurface(big_bg); snprintf(n, sizeof n, "fumetti_f_%s", PLACE[i]); big_bg = pic(n);
    SDL_SetSurfaceBlendMode(big_bg, SDL_BLENDMODE_NONE);
}
static SDL_Surface *scene(const Story *s, int tall)      /* the place with the hero, 800 x 469: the hero tall high */
{
    want_place(s->place); want_hero(s->hero, 1, 0);
    SDL_Surface *a = SDL_ConvertSurface(big_bg, big_bg->format, 0);
    if (!a) return NULL;
    SDL_SetSurfaceBlendMode(a, SDL_BLENDMODE_NONE);
    SDL_Surface *h = smaller(hero_s, 999, tall);
    if (h) { put(h, a, 400 - h->w / 2, 452 - h->h); SDL_FreeSurface(h); }
    return a;
}
static SDL_Surface *scene_small(const Story *s, int w, int h) { SDL_Surface *a = scene(s, 300), *b = a ? smaller(a, w, h) : NULL; SDL_FreeSurface(a); return b; }
static void load_thumbs(int k)
{
    for (int i = 0; i < NW; i++) {
        SDL_FreeSurface(thumb[i]); thumb[i] = NULL;
        SDL_Surface *s = exists(st.work[k][i]) ? prendi_immagine(st.work[k][i]) : NULL;
        if (!s) continue;
        if (s->h > s->w * 2) { SDL_Surface *c = SDL_CreateRGBSurfaceWithFormat(0, s->w, s->w * 2 / 3, 32, SDL_PIXELFORMAT_ARGB8888); if (c) { SDL_SetSurfaceBlendMode(s, SDL_BLENDMODE_NONE); SDL_BlitSurface(s, NULL, c, NULL); SDL_FreeSurface(s); s = c; } }        /* a long text: its beginning */
        thumb[i] = smaller(s, 156, 104); if (thumb[i] != s) SDL_FreeSurface(s);
    }
}

/* ---------------------------------------------------------------- the other programs */
static int hidden(const char *icon)             /* by the parents: EEE_HIDE is "disegno,robot" */
{
    const char *h = getenv("EEE_HIDE");
    char l[400], w[40];
    snprintf(l, sizeof l, ",%s,", h ? h : ""); snprintf(w, sizeof w, ",%s,", icon);
    return strstr(l, w) != NULL;
}
/* starts a program and waits for its end. This window stands still below it */
static void run(const char *cmd, const char *arg)
{
    char p[700];
    int code = 0, tell = 1;
    snprintf(p, sizeof p, "%s/%s", dir, cmd);
    put(plain, scr, 0, 0); text(f28, "Un momento…", W / 2, 220, WHITE, 1, 0); SDL_UpdateWindowSurface(win);
    pid_t c = fork();                           /* in the same group: the launcher closes both when the time is over */
    if (!c) { signal(SIGTERM, SIG_DFL); execl(p, p, arg, (char *)NULL); _exit(127); }
    if (c < 0) { say("Non riesco ad aprire il programma"); return; }
    printf("start %s %s\n", cmd, arg ? arg : ""); fflush(stdout);
    while (waitpid(c, &code, WNOHANG) != c) {
        SDL_Event ev;
        if (SDL_WaitEventTimeout(&ev, 100) && ev.type == SDL_QUIT) { stop = 1; if (tell) { tell = 0; kill(c, SIGTERM); } }
    }
    SDL_RaiseWindow(win); SDL_SetWindowInputFocus(win); SDL_FlushEvents(SDL_KEYDOWN, SDL_MOUSEWHEEL); aiuto_card_off();
    if (!WIFEXITED(code) || WEXITSTATUS(code)) say("Il programma si è chiuso da solo");
}
static int kinds_now;
static int want_kind(const char *n) { return (che_lavoro(n) & kinds_now) != 0; }
static int has_work(int k, const char *n) { for (int i = 0; i < NW; i++) if (!strcmp(st.work[k][i], n)) return 1; return 0; }
static int add_work(int k, const char *n)
{
    if (has_work(k, n)) return 0;
    for (int i = 0; i < NW; i++) if (!*st.work[k][i] || !exists(st.work[k][i])) { snprintf(st.work[k][i], sizeof st.work[0][0], "%s", n); return 1; }
    return -1;
}
/* opens a program for step k, then adds what was saved in it */
static void work_in(int k, const Prog *p, const char *arg)
{
    static char was[MAXFILE][256]; static time_t when[MAXFILE];
    int n = 0, got = 0, full = 0;
    kinds_now = p->kinds; load_works(want_kind);
    for (; n < nworks; n++) { snprintf(was[n], sizeof was[0], "%s", works[n].name); when[n] = works[n].when; }
    run(p->cmd, arg);
    kinds_now = p->kinds; load_works(want_kind);
    for (int i = nworks - 1; i >= 0; i--) {
        int old = 0;
        for (int j = 0; j < n; j++) if (!strcmp(was[j], works[i].name) && when[j] == works[i].when) old = 1;
        if (old) continue;
        int a = add_work(k, works[i].name);
        got += a == 1; full |= a < 0; if (!a) st.changed = p_today();          /* a work that was there, gone on with */
    }
    keep(); load_thumbs(k);
    if (full) say("Qui ci stanno quattro lavori: prima togline uno"); else if (got) { say(got > 1 ? "Lavori aggiunti alla storia!" : "Aggiunto alla storia!"); suono(SU_GOOD); }
}
/* a sheet for Scrivi with the title and the plan. The form is the one of scrivi.c: letters, then how many; 1 when done */
static int first_sheet(char *name, size_t len)
{
    typedef struct { Uint16 c; Uint8 st, col; } Ch;
    struct { Uint32 version, n, npic, len; } h = {1, 0, 0, 0};
    static Ch t[1400];
    char b[100] = "", p[1024], all[1200];
    struct stat s;
    int n = 0, line = 0;
    snprintf(all, sizeof all, "%s", *st.title ? st.title : "La mia storia");
    for (int i = 0; i < 4; i++) if (*st.plan[i]) { size_t l = strlen(all); snprintf(all + l, sizeof all - l, "\n%s", st.plan[i]); }
    if (!strchr(all, '\n')) strcat(all, "\n");
    for (const char *q = all; *q && n < 1390; ) {
        const Uint8 *u = (const Uint8 *)q;
        unsigned v = *u < 0x80 ? *u : *u < 0xE0 ? (*u & 31u) << 6 | (u[1] & 63u) : (*u & 15u) << 12 | (u[1] & 63u) << 6 | (u[2] & 63u);
        q += campo_on(q, 0);
        t[n++] = (Ch){(Uint16)v, line ? 1 << 1 : 1 | 2 << 1 | 1 << 3, line ? 0 : 11};
        if (v == '\n') { if (*q) t[n++] = (Ch){'\n', 1 << 1, 0}; line++; }       /* an empty line between the parts, to fill in */
    }
    t[n] = (Ch){'\n', 1 << 1, 0}; h.n = (Uint32)n; h.len = (Uint32)(sizeof(Ch) * (size_t)(n + 1));
    for (const char *q = *st.title ? st.title : "La mia storia"; *q && strlen(b) < 60; ) { int k = campo_on(q, 0); if (!strchr("/\\|:*?\"<>", *q) && !(*q == '.' && !*b)) strncat(b, q, (size_t)k); q += k; }
    while (*b && b[strlen(b) - 1] == ' ') b[strlen(b) - 1] = 0;
    if (!*b) strcpy(b, "La mia storia");
    snprintf(name, len, "%s.png", b); snprintf(p, sizeof p, "%s/%s", workdir, name);
    for (int i = 2; !lstat(p, &s); i++) { snprintf(name, len, "%s %d.png", b, i); snprintf(p, sizeof p, "%s/%s", workdir, name); }
    SDL_Surface *a = SDL_CreateRGBSurfaceWithFormat(0, 580, 408, 32, SDL_PIXELFORMAT_ARGB8888), *keep_ = scr;
    if (!a) return 0;
    SDL_FillRect(a, NULL, 0xffffffff);
    scr = a; text(f28, *st.title ? st.title : "La mia storia", 290, 28, RGB(0x8a55f0), 1, 500); scr = keep_;
    int y = 88;
    for (int i = 0; i < 4 && y < 360; i++) if (*st.plan[i]) { int l = aiuto_para(NULL, fr20, st.plan[i], 0, 0, 494, 27, 0, NULL); if (y + l * 27 < 400) aiuto_para(a, fr20, st.plan[i], 43, y, 494, 27, 0x1d1d2b, NULL); y += (l + 1) * 27; }
    Uint8 *d = malloc(h.len + sizeof h);
    if (d) { memcpy(d, t, h.len); memcpy(d + h.len, &h, sizeof h); }
    int ok = d && save_work(a, name, d, h.len + sizeof h, "EEESCRI1");
    free(d); SDL_FreeSurface(a);
    return ok;
}
static void start_prog(int i)
{
    int k = cur_step - S_TEXT;
    char n[256];
    const char *arg = NULL;
    if (cur_step == S_TEXT) {
        for (int j = 0; j < NW && !arg; j++) if (exists(st.work[0][j])) arg = st.work[0][j];
        if (!arg) { if (!first_sheet(n, sizeof n)) { say("Non riesco a salvare: forse il disco è pieno"); return; } add_work(0, n); keep(); arg = n; }
    }
    work_in(k, &WORK[k].p[i], arg);
}
static void open_work(int k, int i)             /* a click on a work: a text to go on writing, a film or a music to play; a picture is shown by the book */
{
    int t = che_lavoro(st.work[k][i]);
    if (t == L_TESTO) work_in(k, &WORK[0].p[0], st.work[k][i]);
    else if (t & (L_FILM | L_CANZONE | L_RITMO | L_TASTIERA)) run(t == L_FILM ? "cartoni" : t == L_CANZONE ? "canzoni" : t == L_RITMO ? "ritmi" : "tastiera", st.work[k][i]);
    else {                                      /* big, until a key or a click */
        SDL_Surface *s = prendi_immagine(st.work[k][i]), *b = s ? smaller(s, W, H) : NULL;
        if (b) { box(scr, (SDL_Rect){0, 0, W, H}, 0x1b0730); put(b, scr, (W - b->w) / 2, (H - b->h) / 2); int was = aiuto_open; aiuto_open = 1; SDL_UpdateWindowSurface(win);
            for (;;) { SDL_Event ev; if (!SDL_WaitEventTimeout(&ev, 1000)) continue; if (ev.type == SDL_QUIT) { SDL_PushEvent(&ev); break; } if (ev.type == SDL_KEYDOWN || ev.type == SDL_MOUSEBUTTONDOWN) break; if (ev.type == SDL_WINDOWEVENT) { scr = SDL_GetWindowSurface(win); box(scr, (SDL_Rect){0, 0, W, H}, 0x1b0730); put(b, scr, (W - b->w) / 2, (H - b->h) / 2); SDL_UpdateWindowSurface(win); } }
            aiuto_open = was; }
        if (b != s) SDL_FreeSurface(b);
        SDL_FreeSurface(s);
    }
}

/* ---------------------------------------------------------------- the book */
static int row_empty(SDL_Surface *s, int y) { Uint32 *q = (Uint32 *)((Uint8 *)s->pixels + y * s->pitch); for (int x = 20; x < s->w - 20; x++) if ((q[x] & 0xf0f0f0) != 0xf0f0f0) return 0; return 1; }
static void add_page(int kind, const char *n, int y, int h) { if (npage < MAXPG - 1) { pg[npage].kind = kind; pg[npage].y = y; pg[npage].h = h; snprintf(pg[npage].name, sizeof pg[0].name, "%s", n); npage++; } }
static void make_book(void)
{
    char n[256];
    npage = 0; *page_name = 0;
    add_page(P_COVER, "", 0, 0);
    for (int i = 0; i < NW; i++) if (exists(st.work[0][i])) {       /* the text, cut between the lines; after each page a scene */
        snprintf(n, sizeof n, "%s", st.work[0][i]);
        SDL_Surface *s = prendi_immagine(n);
        if (!s) continue;
        int end = s->h; while (end > 1 && row_empty(s, end - 1)) end--;
        for (int y = 0; y < end; ) {
            while (y < end && row_empty(s, y)) y++;
            int e = SDL_min(end, y + 372);
            if (e < end) { int z = e; while (z > y + 120 && !row_empty(s, z)) z--; if (z > y + 120) e = z; }
            if (e > y) add_page(P_TEXT, n, y, e - y);
            y = e;
        }
        SDL_FreeSurface(s);
    }
    int texts = npage - 1, sc = 0;
    char w[NW][256];
    for (int i = 0; i < NW; i++) if (exists(st.work[1][i])) snprintf(w[sc++], 256, "%s", st.work[1][i]);
    for (int i = 0; i < sc; i++) {              /* the scenes stand between the pages of the text, evenly */
        int at = texts ? 1 + i + (int)ceil((i + 1) * texts / (double)(sc + 0)) : npage;
        at = SDL_min(at, npage);
        if (npage >= MAXPG - 1) break;
        memmove(&pg[at + 1], &pg[at], sizeof pg[0] * (size_t)(npage - at)); npage++;
        pg[at].kind = P_PIC; pg[at].y = pg[at].h = 0; snprintf(pg[at].name, sizeof pg[0].name, "%s", w[i]);
    }
    for (int i = 0; i < NW; i++) if (exists(st.work[2][i])) {
        const char *w2 = st.work[2][i];
        int film = che_lavoro(w2) == L_FILM;
        add_page(film ? P_FILM : P_PIC, w2, 0, 0);
        for (int g = 2; !film && g <= 8; g++) {      /* Fumetti keeps the other pages beside the first: "Fumetto 1 pag 2.png" */
            snprintf(n, sizeof n, "%.*s pag %d.png", (int)SDL_min(230, strlen(w2) - 4), w2, g);
            if (!exists(n)) break;
            add_page(P_PIC, n, 0, 0);
        }
    }
    for (int i = 0; i < NW; i++) if (exists(st.work[3][i])) add_page(P_MUSIC, st.work[3][i], 0, 0);
    add_page(P_END, "", 0, 0);
}
static void centre_lines(TTF_Font *f, const char *s, int x, int y, int w, int lh, Uint32 c)      /* each line in the middle */
{
    char line[300] = "", t[300];
    int tw;
    while (*s) {
        int k = (int)strcspn(s, " ");
        snprintf(t, sizeof t, "%s%s%.*s", line, *line ? " " : "", SDL_min(k, 120), s);
        TTF_SizeUTF8(f, t, &tw, NULL);
        if (tw > w && *line) { aiuto_text(scr, f, line, x, y, c, 1); y += lh; snprintf(line, sizeof line, "%.*s", SDL_min(k, 120), s); } else memcpy(line, t, sizeof line);
        s += k; if (*s) s++;
    }
    if (*line) aiuto_text(scr, f, line, x, y, c, 1);
}
static const char *day_words(int d, char *b, size_t n)
{
    static const char *M[] = {"gennaio", "febbraio", "marzo", "aprile", "maggio", "giugno", "luglio", "agosto", "settembre", "ottobre", "novembre", "dicembre"};
    snprintf(b, n, "%d %s %d", d % 100, M[SDL_clamp(d / 100 % 100, 1, 12) - 1], d / 10000);
    return b;
}
static int live;                                /* on the screen: leaves room for the buttons. 0 in the saved pages */
static void draw_sheet(int i)
{
    char s[300];
    SDL_Rect paper = {0, 0, W, H};
    if (pg[i].kind != P_COVER && pg[i].kind != P_END && strcmp(page_name, pg[i].name)) { SDL_FreeSurface(page_pic); page_pic = prendi_immagine(pg[i].name); snprintf(page_name, sizeof page_name, "%s", pg[i].name); }
    switch (pg[i].kind) {
    case P_COVER: {
        SDL_Surface *a = scene(&st, 250);
        box(scr, paper, 0x35104f);
        if (a) { put(a, scr, 0, 11); SDL_FreeSurface(a); }
        int l = aiuto_para(NULL, f36, *st.title ? st.title : "La mia storia", 0, 0, 660, 44, 0, NULL), h = l * 44 + 40 + (*st.author ? 26 : 0);
        int top_ = live ? 64 : 30;
        aiuto_box(scr, 46, top_, 708, h, 24, 0, 0xffffff); aiuto_box(scr, 54, top_ + 8, 692, h - 16, 18, 3, SUN);
        centre_lines(f36, *st.title ? st.title : "La mia storia", 400, top_ + 18, 660, 44, NIGHT);
        if (*st.author) { snprintf(s, sizeof s, "di %s", st.author); text(f18, s, 400, top_ + 16 + l * 44, RGB(SOFT), 1, 640); }
        break; }
    case P_TEXT:
        box(scr, paper, PAPER);
        if (page_pic) { SDL_Rect r = {0, pg[i].y, page_pic->w, pg[i].h}; SDL_Surface *c = SDL_CreateRGBSurfaceWithFormat(0, r.w, r.h, 32, SDL_PIXELFORMAT_ARGB8888);
            if (c) { SDL_SetSurfaceBlendMode(page_pic, SDL_BLENDMODE_NONE); SDL_BlitSurface(page_pic, &r, c, NULL);
                for (int k = 0; k < c->w * c->h; k++) { Uint32 *q = (Uint32 *)c->pixels + k, v = *q; *q = 0xff000000 | (v >> 16 & 255) * 255 / 255 << 16 | (v >> 8 & 255) * 250 / 255 << 8 | (v & 255) * 240 / 255; }     /* white becomes the paper */
                SDL_SetSurfaceBlendMode(c, SDL_BLENDMODE_NONE); put(c, scr, (W - c->w) / 2, live ? 62 : 46); SDL_FreeSurface(c); } }
        break;
    case P_PIC: {
        box(scr, paper, 0x22093a);
        SDL_Surface *b = page_pic ? smaller(page_pic, 740, live ? 344 : 440) : NULL;
        if (b) { int x = (W - b->w) / 2, y = live ? 70 + (344 - b->h) / 2 : (H - b->h) / 2; aiuto_box(scr, x - 8, y - 8, b->w + 16, b->h + 16, 12, 0, 0xffffff); put(b, scr, x, y); if (b != page_pic) SDL_FreeSurface(b); }
        break; }
    case P_FILM: case P_MUSIC: {
        box(scr, paper, 0x22093a);
        SDL_Surface *b = page_pic ? smaller(page_pic, 520, 300) : NULL;
        if (b) { int x = (W - b->w) / 2; aiuto_box(scr, x - 8, 64, b->w + 16, b->h + 16, 12, 0, 0xffffff); put(b, scr, x, 72); if (b != page_pic) SDL_FreeSurface(b); }
        snprintf(s, sizeof s, "%s", pg[i].name); nome_corto(s);
        text(f20, s, 400, 22, WHITE, 1, 380);
        break; }
    case P_END:
        put(plain, scr, 0, 0);
        want_hero(st.hero, 2, 1);
        put(hero_s, scr, 60, 110);
        text(f36, "Fine", 560, 130, WHITE, 1, 0);
        snprintf(s, sizeof s, "%s", *st.title ? st.title : "La mia storia"); text(f20, s, 560, 184, YELLOW_, 1, 440);
        if (*st.author) { snprintf(s, sizeof s, "di %s", st.author); text(f18, s, 560, 214, WHITE, 1, 440); }
        day_words(st.shown ? st.shown : p_today(), s, sizeof s); text(f16, s, 560, 242, LILAC, 1, 0);
        text(f18, "Chiedi a chi ti ascolta:", 560, 300, LILAC, 1, 0);
        text(f18, "qual è il momento più bello?", 560, 326, WHITE, 1, 0);
        break;
    }
}
static int book_taken(const char *n, int folder_too)      /* by another story, or (folder_too) by any folder */
{
    char p[1024];
    static Story o;
    struct stat s;
    snprintf(p, sizeof p, "%s/%s", workdir, n);
    if (folder_too && !lstat(p, &s)) return 1;
    for (int i = 0; i < nst; i++) if (strcmp(file_[i], cur_file) && read_story(file_[i], &o) && !strcmp(o.book, n)) return 1;
    return 0;
}
static int save_book(void)                      /* every page as a picture, in a folder of "I miei lavori" */
{
    char d[200] = "", p[1024], n[300];
    struct dirent *e;
    int ok = 1, k = 0;
    for (const char *q = *st.title ? st.title : "La mia storia"; *q && strlen(d) < 50; ) { int l = campo_on(q, 0); if (!strchr("/\\|:*?\"<>", *q) && !(*q == '.' && !*d)) strncat(d, q, (size_t)l); q += l; }
    while (*d && d[strlen(d) - 1] == ' ') d[strlen(d) - 1] = 0;
    snprintf(p, sizeof p, "Libro %s", *d ? d : "La mia storia"); snprintf(d, sizeof d, "%.190s", p);
    size_t l = strlen(d);                       /* the same story goes in its own folder again; two with the same title never share one */
    if (!strncmp(st.book, d, l) && (!st.book[l] || (st.book[l] == ' ' && strspn(st.book + l + 1, "0123456789") == strlen(st.book + l + 1))) && strlen(st.book) < sizeof d && !book_taken(st.book, 0)) snprintf(d, sizeof d, "%s", st.book);
    else { for (int i = 2; book_taken(d, 1) && i < 1000; i++) snprintf(d + l, sizeof d - l, " %d", i); snprintf(st.book, sizeof st.book, "%s", d); keep(); }
    mkdir(workdir, 0755); snprintf(p, sizeof p, "%s/%s", workdir, d); mkdir(p, 0755);
    DIR *o = opendir(p);                        /* the pages of the last time */
    if (!o) return 0;
    while ((e = readdir(o))) { int v, z = 0; if (sscanf(e->d_name, "Pagina %d.png%n", &v, &z) == 1 && z && !e->d_name[z]) { snprintf(n, sizeof n, "%s/%.200s", d, e->d_name); snprintf(p, sizeof p, "%s/%s", workdir, n); unlink(p); } }
    closedir(o);
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ARGB8888), *was = scr;
    if (!s) return 0;
    for (int i = 0; i < npage && ok; i++) {
        if (pg[i].kind == P_MUSIC || pg[i].kind == P_FILM) continue;
        scr = s; draw_sheet(i); scr = was;
        for (int q = 0; q < W * H; q++) ((Uint32 *)s->pixels)[q] |= 0xff000000;
        snprintf(n, sizeof n, "%s/Pagina %02d.png", d, ++k);
        ok = save_work(s, n, "", 0, FOTO_MARK);
    }
    SDL_FreeSurface(s);
    if (ok) { snprintf(p, sizeof p, "Salvato in I miei lavori: %s", d); say(p); }
    return ok;
}

/* ---------------------------------------------------------------- drawing */
static void add(int kind, int arg, SDL_Rect r) { if (nitems < (int)SDL_arraysize(items)) items[nitems++] = (Item){r, kind, arg}; }
#define is_hover() (hover == nitems)
static void rbox(int x, int y, int w, int h, int r, Uint32 c) { aiuto_box(scr, x, y, w, h, r, 0, c); }
static void button(int kind, int arg, int x, int y, int w, int h, const char *s, int yellow, int ic)
{
    int tw;
    if (is_hover()) { rbox(x - 4, y - 4, w + 8, h + 8, h / 2 + 4, yellow ? 0xffffff : SUN); rbox(x - 1, y - 1, w + 2, h + 2, h / 2 + 1, NIGHT); }
    rbox(x, y, w, h, h / 2, yellow ? SUN : 0xffffff);
    TTF_SizeUTF8(f18, s, &tw, NULL);
    int x0 = x + (w - tw - (ic >= 0 ? 32 : 0)) / 2;
    if (ic >= 0) { aiuto_icon(scr, ic, x0, y + h / 2 - 12, 24, NIGHT); x0 += 32; }
    text(f18, s, x0, y + (h - TTF_FontHeight(f18)) / 2, DARK, 0, 0);
    add(kind, arg, (SDL_Rect){x, y, w, h});
}
static void round_key(int kind, int x, int y, SDL_Surface *p[2]) { put(p[is_hover()], scr, x - 8, y - 8); add(kind, 0, (SDL_Rect){x, y, 44, 44}); }
static void top(const char *title, int inner)
{
    put(plain, scr, 0, 0);
    put(back_[inner][is_hover()], scr, 12, 2); add(K_BACK, 0, (SDL_Rect){20, 10, 118, 44});
    if (title) text(f28, title, 204, 14, WHITE, 0, 560);
}
static void tick(int cx, int cy) { disc(scr, cx, cy, 15, 0xffffff); disc(scr, cx, cy, 12.5, GREEN); aiuto_icon(scr, IC_SI, cx - 12, cy - 12, 24, 0xffffff); }
static void idea_words(const Story *s, char *b, size_t n) { snprintf(b, n, "%s, %s %s…", PNAME[s->place], HNAME[s->hero], TROUBLE[s->trouble]); if (*b >= 'a' && *b <= 'z') *b -= 32; }
static void draw_list(void)
{
    char s[100];
    int pages = (nst + 1 + PER - 1) / PER;
    top("Crea una storia", 0);
    text(f16, nst ? "Le tue storie: continua, oppure comincia da capo." : "Un’idea, un piano, un testo, i disegni, la musica… e alla fine un libro tutto tuo.", 24, 76, LILAC, 0, pages > 1 ? 560 : 752);
    if (pages > 1) {
        for (int i = 0; i < 2; i++) { int ok = i ? list_page + 1 < pages : list_page > 0, x = i ? 740 : 640; rbox(x, 65, 40, 40, 20, ok ? is_hover() ? SUN : 0xffffff : PLUM); aiuto_icon(scr, i ? IC_DESTRA : IC_SINISTRA, x + 8, 73, 24, ok ? NIGHT : MAUVE); if (ok) add(K_PAGE, i ? 1 : -1, (SDL_Rect){x, 65, 40, 40}); }
        snprintf(s, sizeof s, "%d di %d", list_page + 1, pages); text(f16, s, 710, 75, WHITE, 1, 0);
    }
    for (int i = 0; i < PER; i++) {
        int k = list_page * PER + i - 1, x = 20 + i % 4 * 194, y = 116 + i / 4 * 180;
        if (k >= nst) break;
        if (k < 0) {
            if (is_hover()) rbox(x - 5, y - 5, 188, 180, 23, 0xffffff);
            rbox(x, y, 178, 170, 18, SUN);
            disc(scr, x + 89, y + 72, 36, 0xffffff); aiuto_icon(scr, IC_PIU, x + 71, y + 54, 36, NIGHT);
            text(f18, "Nuova storia", x + 89, y + 128, DARK, 1, 0); add(K_NEW, 0, (SDL_Rect){x, y, 178, 170});
            continue;
        }
        if (is_hover()) rbox(x - 5, y - 5, 188, 180, 23, SUN);
        rbox(x, y, 178, 170, 18, 0xffffff);
        if (cover[i]) put(cover[i], scr, x + 6, y + 6);
        text(f16, *list_[i].title ? list_[i].title : "Senza titolo", x + 89, y + 112, DARK, 1, 164);
        Story was = st; st = list_[i];
        for (int j = 0; j < NSTEP; j++) disc(scr, x + 29 + j * 20, y + 150, 6, ready(j) ? GREEN : 0xdccff0);
        st = was;
        add(K_STORY, k, (SDL_Rect){x, y, 178, 170});
    }
}
static const SDL_Point SP[NSTEP] = {{110, 128}, {303, 128}, {497, 128}, {690, 128}, {593, 290}, {400, 290}, {207, 290}};
static void draw_path(void)
{
    char s[100];
    int nx = next_step();
    top(NULL, 1);
    campo_draw(&f_title, focus == 0); add(K_FIELD, 0, f_title.r);
    for (int i = 0; i + 1 < NSTEP; i++) {
        double dx = SP[i + 1].x - SP[i].x, dy = SP[i + 1].y - SP[i].y, l = hypot(dx, dy);
        for (double q = 60; q < l - 54; q += 13) if (i != 3) disc(scr, SP[i].x + dx * q / l, SP[i].y + dy * q / l, 2, ready(i) ? 0xffd45c : 0xb79bd8);
    }
    for (int i = 0; i <= 14; i++) {     /* the bend from the first row to the second */
        double t = i / 14.0, u = 1 - t, a = u * u * u, b = 3 * u * u * t, c = 3 * u * t * t, d = t * t * t;
        disc(scr, a * 746 + b * 792 + c * 788 + d * 654, a * 142 + b * 190 + c * 290 + d * 290, 2, ready(3) ? 0xffd45c : 0xb79bd8);
    }
    for (int i = 0; i < NSTEP; i++) {
        int x = SP[i].x, y = SP[i].y;
        if (is_hover()) disc(scr, x, y, 51, 0xffffff); else if (i == nx) disc(scr, x, y, 51, SUN);
        if (is_hover() || i == nx) disc(scr, x, y, 46, NIGHT);
        put(icon[i], scr, x - 44, y - 44);
        if (ready(i)) tick(x + 33, y - 32);
        text(f18, STEP[i].name, x, y + 52, WHITE, 1, 0);
        text(f15, STEP[i].sub, x, y + 74, LILAC, 1, 0);
        add(K_STEP, i, (SDL_Rect){x - 60, y - 50, 120, 146});
    }
    f_author.r = (SDL_Rect){20, 424, 300, 42};
    campo_draw(&f_author, focus == 1); add(K_FIELD, 1, f_author.r);
    snprintf(s, sizeof s, ready(S_BOOK) && nx == S_BOOK ? "Apri il libro" : nx == S_IDEA ? "Comincia dall’idea" : "Adesso: %s", STEP[nx].name);
    int tw; TTF_SizeUTF8(f18, s, &tw, NULL);
    button(K_NEXT, 0, 780 - tw - 48, 422, tw + 48, 46, s, 1, -1);
}
static void draw_idea(void)
{
    static const char *Q[3] = {"Chi?", "Dove?", "Che cosa succede?"};
    char s[300];
    top("L’idea", 1);
    SDL_Surface *a = scene_small(&st, 440, 258);
    rbox(16, 66, a ? a->w + 8 : 448, 266, 12, 0xffffff);
    if (a) { put(a, scr, 20, 70); SDL_FreeSurface(a); }
    idea_words(&st, s, sizeof s);
    aiuto_para(scr, f18, s, 22, 346, 436, 25, 0xffffff, NULL);
    for (int i = 0; i < 3; i++) {
        int y = 70 + i * 90;
        const char *v = i == 0 ? HNAME[st.hero] : i == 1 ? PNAME[st.place] : TROUBLE[st.trouble];
        text(f16, Q[i], 484, y, LILAC, 0, 0);
        rbox(480, y + 24, 300, 56, 16, pick_row == i ? MAUVE : PLUM);
        for (int j = 0; j < 2; j++) { int x = j ? 738 : 486; disc(scr, x + 18, y + 52, 18, is_hover() ? SUN : 0xffffff); aiuto_icon(scr, j ? IC_DESTRA : IC_SINISTRA, x + 6, y + 40, 24, NIGHT); add(K_TURN, i * 2 + j, (SDL_Rect){x - 4, y + 30, 44, 44}); }
        int l = aiuto_para(NULL, f16, v, 0, 0, 200, 20, 0, NULL);
        centre_lines(f16, v, 630, y + 52 - l * 10, 200, 20, 0xffffff);
    }
    button(K_LUCKY, 0, 480, 422, 148, 46, "Sorpresa!", 0, -1);
    button(K_NEXT, 0, 640, 422, 140, 46, "Va bene", 1, -1);
}
static void draw_plan(void)
{
    char s[300];
    static char g[2][200];
    top("Il piano", 1);
    idea_words(&st, s, sizeof s);
    text(f16, s, 24, 66, LILAC, 0, 752);
    snprintf(g[0], sizeof g[0], "Per esempio: è %s. Vuole…", HNAME[st.hero]); snprintf(g[1], sizeof g[1], "Per esempio: %s. Allora…", TROUBLE[st.trouble]);
    for (int i = 0; i < 4; i++) {
        int x = i % 2 ? 406 : 20, y = 94 + i / 2 * 162;
        disc(scr, x + 13, y + 12, 13, *st.plan[i] ? GREEN : MAUVE);
        if (*st.plan[i]) aiuto_icon(scr, IC_SI, x + 1, y, 24, 0xffffff); else { char d[3]; snprintf(d, sizeof d, "%d", i + 1); text(f16, d, x + 13, y + 3, WHITE, 1, 0); }
        text(f18, ASK[i], x + 34, y + 1, WHITE, 0, 0);
        f_plan[i].r = (SDL_Rect){x, y + 32, 374, 116}; f_plan[i].ghost = i < 2 && !*st.plan[i] && focus == 2 + i ? g[i] : GHOST[i];
        campo_draw(&f_plan[i], focus == 2 + i); add(K_FIELD, 2 + i, f_plan[i].r);
    }
    text(f15, "Bastano una o due frasi: il resto viene dopo.", 24, 436, LILAC, 0, 0);
    button(K_NEXT, 0, 640, 424, 140, 46, "Va bene", 1, -1);
}
static void draw_make(void)
{
    int k = cur_step - S_TEXT, n = works_of(k), c = 0;
    char s[300];
    top(STEP[cur_step].name, 1);
    text(f20, WORK[k].say, 24, 68, WHITE, 0, 752);
    text(f16, WORK[k].none, 24, 97, LILAC, 0, 752);
    for (int i = 0; i < WORK[k].n; i++) {
        const Prog *p = &WORK[k].p[i];
        int x = 20 + c * 160, main_ = !n && !c;
        if (hidden(p->moon + 5)) continue;
        if (is_hover()) rbox(x - 4, 124, 156, 154, 21, main_ ? 0xffffff : SUN);
        rbox(x, 128, 148, 146, 18, main_ ? SUN : 0xffffff);
        if (moon[k][i]) put(moon[k][i], scr, x + 74 - moon[k][i]->w / 2, 136);
        int tw; TTF_SizeUTF8(f18, p->name, &tw, NULL);
        text(tw > 136 ? f16 : f18, p->name, x + 74, 240, DARK, 1, 0);
        add(K_APP, i, (SDL_Rect){x, 128, 148, 146}); c++;
    }
    if (!c) text(f16, "Questi programmi ora sono nascosti.", 24, 180, WHITE, 0, 0);
    rbox(512, 128, 268, 146, 18, 0x67328c);
    text(f16, "Prima di finire, controlla", 530, 138, YELLOW_, 0, 0);
    for (int i = 0, ty = 166; i < 3; i++) { aiuto_icon(scr, IC_OCCHIO, 528, ty - 2, 24, 0xffffff); ty += aiuto_para(scr, f16, WORK[k].tip[i], 560, ty, 214, 19, 0xffffff, NULL) * 19 + 9; }
    text(f16, n ? "Nella tua storia" : "Qui arrivano i lavori che salvi. Ne bastano uno o due.", 24, 284, LILAC, 0, 0);
    for (int i = 0; i < NW; i++) {
        int x = 20 + i * 194, have = *st.work[k][i] != 0;
        if (have && is_hover()) rbox(x - 4, 304, 186, 114, 17, SUN);
        rbox(x, 308, 178, 106, 14, have ? 0xffffff : 0x67328c);
        if (!have) { aiuto_icon(scr, k == 0 ? IC_TESTO : k == 3 ? IC_MUSICA : k == 2 ? IC_FILM : IC_IMMAGINE, x + 71, 343, 36, 0x8d5bb0); continue; }
        if (thumb[i]) put(thumb[i], scr, x + 89 - thumb[i]->w / 2, 361 - thumb[i]->h / 2);
        else { text(f15, "Non c’è più", x + 89, 346, RGB(SOFT), 1, 0); snprintf(s, sizeof s, "%s", st.work[k][i]); nome_corto(s); text(f15, s, x + 89, 366, RGB(SOFT), 1, 164); }
        add(K_WORK, i, (SDL_Rect){x, 308, 178, 106});
        int on = is_hover(); disc(scr, x + 168, 318, 14, on ? 0xe23c36 : NIGHT); aiuto_icon(scr, IC_NO, x + 156, 306, 24, 0xffffff); add(K_OFF, i, (SDL_Rect){x + 152, 302, 32, 32});
    }
    button(K_MINE, 0, 20, 426, 180, 44, "I miei lavori", 0, IC_APRI);
    button(K_NEXT, 0, 640, 426, 140, 44, n ? "Avanti" : "Dopo", n > 0, -1);
}
static void draw_book(void)
{
    char s[60];
    int paper = pg[page].kind == P_TEXT;
    live = 1; draw_sheet(page); live = 0;
    if (paper) { rbox(18, 8, 122, 48, 24, 0xd9c8f0); rbox(18, 422, 48, 48, 24, 0xd9c8f0); if (page + 1 < npage) rbox(734, 422, 48, 48, 24, 0xd9c8f0); }
    put(back_[1][is_hover()], scr, 12, 2); add(K_BACK, 0, (SDL_Rect){20, 10, 118, 44});
    if (page > 0) round_key(K_LEFT, 20, 424, prev_);
    if (page + 1 < npage) round_key(K_RIGHT, 736, 424, next_);
    if (pg[page].kind == P_FILM || pg[page].kind == P_MUSIC) button(K_PLAY, 0, 310, 422, 180, 46, pg[page].kind == P_FILM ? "Guarda il film" : "Ascolta", 1, IC_PLAY);
    else if (pg[page].kind == P_END) button(K_SAVE, 0, 460, 372, 200, 46, "Salva il libro", 1, IC_SALVA);
    else if (pg[page].kind != P_COVER) { snprintf(s, sizeof s, "%d", page + 1); text(f16, s, 400, 446, paper ? RGB(SOFT) : LILAC, 1, 0); }
}
static void draw(void)
{
    if (!(scr = SDL_GetWindowSurface(win))) return;
    nitems = 0;
    
    switch (mode) { case LIST: draw_list(); break; case PATH: draw_path(); break; case IDEA: draw_idea(); break; case PLAN: draw_plan(); break; case MAKE: draw_make(); break; default: draw_book(); }
    draw_toast(W / 2, mode == PLAN ? 200 : mode == BOOK ? 84 : 372);
    SDL_UpdateWindowSurface(win);
}

/* ---------------------------------------------------------------- what happens */
static Campo *field(void) { return focus == 0 ? &f_title : focus == 1 ? &f_author : focus >= 2 && focus < 6 ? &f_plan[focus - 2] : NULL; }
static void leave_field(void) { if (dirty) keep(); focus = -1; }
static void fields_to(Story *s)
{
    f_title.t = s->title; f_title.max = sizeof s->title; f_author.t = s->author; f_author.max = sizeof s->author; f_title.f = f_author.f = f20;
    f_title.car = f_title.anc = (int)strlen(s->title); f_author.car = f_author.anc = (int)strlen(s->author); f_title.top = f_author.top = 0;
    for (int i = 0; i < 4; i++) { f_plan[i] = (Campo){.t = s->plan[i], .max = sizeof s->plan[i], .lh = 25, .f = f18}; f_plan[i].car = f_plan[i].anc = (int)strlen(s->plan[i]); }
    campo_u.c = NULL; for (int i = 0; i < CAMPO_U; i++) { free(campo_u.t[i]); campo_u.t[i] = NULL; } campo_u.n = campo_u.at = 0;
}
static void lucky(void)
{
    int h = st.hero, p = st.place, t = st.trouble;
    while (st.hero == h) st.hero = rand() % NHERO;
    while (st.place == p) st.place = rand() % NPLACE;
    while (st.trouble == t) st.trouble = rand() % NTROUBLE;
}
static void new_story(void)
{
    char a[40] = "", p[700];
    struct stat s;
    Story last;
    if (nst >= MAXST) { say("Hai già tantissime storie: prima togline una"); return; }
    if (nst && read_story(file_[0], &last)) snprintf(a, sizeof a, "%s", last.author);
    memset(&st, 0, sizeof st); st.hero = st.place = st.trouble = -1; lucky(); st.made = p_today(); snprintf(st.author, sizeof st.author, "%s", a);
    for (int i = 1; i < 10000; i++) { snprintf(cur_file, sizeof cur_file, "s%04d", i); folder(p, sizeof p, cur_file); if (lstat(p, &s)) break; }
    fields_to(&st); keep(); mode = IDEA; pick_row = 0;
}
static void to_step(int i)
{
    leave_field(); cur_step = i;
    if (i == S_IDEA) { mode = IDEA; pick_row = 0; }
    else if (i == S_PLAN) { mode = PLAN; focus = 2; for (int k = 3; k >= 0; k--) if (!*st.plan[k]) focus = 2 + k; }
    else if (i == S_BOOK) {
        if (!works_of(0) && !works_of(1) && !works_of(2)) { say("Prima scrivi o disegna qualcosa per la storia"); suono(SU_BAD); return; }
        make_book(); page = 0; mode = BOOK;
    } else { mode = MAKE; load_thumbs(i - S_TEXT); }
}
static void turn(int i, int by)
{
    if (i == 0) st.hero = (st.hero + by + NHERO) % NHERO; else if (i == 1) st.place = (st.place + by + NPLACE) % NPLACE; else st.trouble = (st.trouble + by + NTROUBLE) % NTROUBLE;
    pick_row = i; dirty = 1;
}
static void to_page(int p)
{
    if (p < 0 || p >= npage) return;
    page = p; suono(SU_CLICK);
    if (pg[page].kind == P_END) {
        if (!st.shown) { st.shown = p_today(); keep(); suono(SU_WIN); }
        int n = 0; for (int i = 0; i < 4; i++) n += works_of(i) > 0;
        if (st.changed == p_today() || st.shown == p_today()) fatto_bene("storia", n >= 3);      /* looking at an old book again is nice, but not a new book */
    }
}
static void back(void)
{
    leave_field();
    if (mode == PATH) { mode = LIST; *cur_file = 0; load_list(); }
    else { keep(); mode = PATH; }
}
static void remove_story(int k)
{
    static const char *const B[2] = {"No, resta", "Sì, togli"};
    char p[700];
    if (domanda("Togliere questa storia?", "Il testo, i disegni e la musica restano in I miei lavori.", B, 2) != 1) return;
    folder(p, sizeof p, file_[k]); unlink(p); load_list(); suono(SU_DOOR);
}
static int press(Item t)                        /* 0 = leave the program */
{
    int k = cur_step - S_TEXT;
    if (t.kind != K_FIELD && focus >= 0 && mode != PLAN) leave_field();
    switch (t.kind) {
    case K_BACK: if (mode == LIST) return 0; back(); break;
    case K_NEW: new_story(); suono(SU_CLICK); break;
    case K_STORY: if (read_story(file_[t.arg], &st)) { snprintf(cur_file, sizeof cur_file, "%s", file_[t.arg]); fields_to(&st); mode = PATH; suono(SU_CLICK); } else say("Non riesco ad aprire questa storia"); break;
    case K_PAGE: list_page += t.arg; load_list(); break;
    case K_STEP: to_step(t.arg); if (mode != PATH) suono(SU_CLICK); break;
    case K_NEXT:
        if (mode == PATH) { to_step(next_step()); break; }
        if (mode == IDEA) { st.done |= 1; }
        if (mode == MAKE && !works_of(k)) st.done |= 1 << cur_step;             /* "Dopo": the path goes on, without a tick */
        suono(SU_CLICK); back();
        break;
    case K_TURN: turn(t.arg / 2, t.arg % 2 ? 1 : -1); break;
    case K_LUCKY: lucky(); dirty = 1; suono(SU_POP); break;
    case K_FIELD: focus = t.arg; break;
    case K_APP: start_prog(t.arg); break;
    case K_WORK: if (exists(st.work[k][t.arg])) { open_work(k, t.arg); load_thumbs(k); } else say("Questo lavoro non c’è più in I miei lavori"); break;
    case K_OFF: memmove(st.work[k][t.arg], st.work[k][t.arg + 1 < NW ? t.arg + 1 : t.arg], sizeof st.work[0][0] * (size_t)(NW - 1 - t.arg)); *st.work[k][NW - 1] = 0; keep(); load_thumbs(k); say("Tolto dalla storia. Resta in I miei lavori"); break;
    case K_MINE: { char n[256]; if (scegli_lavoro(n, sizeof n, WORK[k].kinds, "Scegli un lavoro")) { int a = add_work(k, n); if (a > 0) { suono(SU_GOOD); keep(); } else say(a ? "Qui ci stanno quattro lavori: prima togline uno" : "Questo c’è già"); } load_thumbs(k); break; }
    case K_LEFT: to_page(page - 1); break;
    case K_RIGHT: to_page(page + 1); break;
    case K_PLAY: { int q = che_lavoro(pg[page].name); run(q == L_FILM ? "cartoni" : q == L_CANZONE ? "canzoni" : q == L_RITMO ? "ritmi" : "tastiera", pg[page].name); break; }
    case K_SAVE: if (save_book()) suono(SU_GOOD); else say("Non riesco a salvare: forse il disco è pieno"); break;
    }
    return 1;
}
static int at(int x, int y) { for (int i = nitems - 1; i >= 0; i--) if (SDL_PointInRect(&(SDL_Point){x, y}, &items[i].r)) return i; return -1; }
static int find(int kind) { for (int i = 0; i < nitems; i++) if (items[i].kind == kind) return i; return -1; }
static void move(int dx, int dy)
{
    if (hover < 0 || hover >= nitems) { hover = mode == LIST ? find(K_NEW) >= 0 ? find(K_NEW) : find(K_STORY) : mode == PATH ? find(K_STEP) : mode == MAKE ? find(K_APP) >= 0 ? find(K_APP) : find(K_MINE) : 0; return; }
    SDL_Rect a = items[hover].r;
    int ax = a.x + a.w / 2, ay = a.y + a.h / 2, best = -1, far_ = 1 << 30;
    for (int i = 0; i < nitems; i++) {
        SDL_Rect r = items[i].r;
        int x = r.x + r.w / 2 - ax, y = r.y + r.h / 2 - ay, f = dx ? x * dx : y * dy, s = abs(dx ? y : x);
        if (i != hover && f > 8 && f + 3 * s < far_) { far_ = f + 3 * s; best = i; }
    }
    if (best >= 0) hover = best;
}
static void menu(int x, int y)
{
    int i = at(x, y);
    if (i < 0) return;
    Item t = items[i];
    if (t.kind == K_STORY) {
        const Voce v[] = {{IC_APRI, "Apri", "Invio", 1}, {IC_TOGLI, "Togli", "Canc", 1}};
        int a = menu_destro(x, y, v, 2);
        if (a == 0) press(t); else if (a == 1) remove_story(t.arg);
    } else if (t.kind == K_WORK || t.kind == K_OFF) {
        int k = che_lavoro(st.work[cur_step - S_TEXT][t.arg]);
        const Voce v[] = {{k == L_TESTO ? IC_MATITA : k & (L_FILM | L_CANZONE | L_RITMO | L_TASTIERA) ? IC_PLAY : IC_OCCHIO, k == L_TESTO ? "Continua a scrivere" : k == L_FILM ? "Guarda" : k & (L_CANZONE | L_RITMO | L_TASTIERA) ? "Ascolta" : "Guarda", NULL, k != 0}, {IC_TOGLI, "Togli dalla storia", "Canc", 1}};
        int a = menu_destro(x, y, v, 2);
        if (a == 0) press((Item){.kind = K_WORK, .arg = t.arg}); else if (a == 1) press((Item){.kind = K_OFF, .arg = t.arg});
    }
}
static int key(SDL_KeyboardEvent *e)
{
    SDL_Keycode s = e->keysym.sym;
    int go = s == SDLK_RETURN || s == SDLK_KP_ENTER || s == SDLK_SPACE, d;
    Campo *c = field();
    if (kit_key(e)) return 1;
    if (s == SDLK_ESCAPE) { if (e->repeat) return 1; if (c && mode == PATH) { leave_field(); return 1; } return press((Item){.kind = K_BACK}); }
    if (s == SDLK_TAB && (mode == PLAN || mode == PATH)) { int n = mode == PLAN ? 4 : 2, b = mode == PLAN ? 2 : 0; d = e->keysym.mod & KMOD_SHIFT ? n - 1 : 1; focus = focus < b ? b : b + (focus - b + d) % n; Campo *q = field(); q->anc = 0; q->car = (int)strlen(q->t); if (mode == PLAN) q->anc = q->car; return 1; }
    if (c) {
        if (campo_key(c, e)) { dirty |= c->changed; c->changed = 0; return 1; }
        if (s == SDLK_RETURN || s == SDLK_KP_ENTER) { if (e->repeat) return 1; if (mode == PLAN) { if (focus < 5) focus++; else return press((Item){.kind = K_NEXT}); } else leave_field(); return 1; }
        if (mode == PLAN && (s == SDLK_UP || s == SDLK_DOWN)) focus = SDL_clamp(focus + (s == SDLK_UP ? -2 : 2), 2, 5);
        return 1;
    }
    if (go && e->repeat) return 1;
    d = s == SDLK_LEFT || s == SDLK_UP ? -1 : s == SDLK_RIGHT || s == SDLK_DOWN ? 1 : 0;
    if (mode == BOOK) {
        if (d || s == SDLK_PAGEUP || s == SDLK_PAGEDOWN) to_page(page + (d ? d : s == SDLK_PAGEUP ? -1 : 1));
        else if (go) { if (pg[page].kind == P_FILM || pg[page].kind == P_MUSIC) press((Item){.kind = K_PLAY}); else to_page(page + 1); }
        else if (s == SDLK_s && e->keysym.mod & KMOD_CTRL && !e->repeat) press((Item){.kind = K_SAVE});
        return 1;
    }
    if (mode == IDEA) {
        if (s == SDLK_LEFT || s == SDLK_RIGHT) turn(pick_row, d); else if (s == SDLK_UP || s == SDLK_DOWN) pick_row = (pick_row + d + 3) % 3;
        else if (s == SDLK_r && !e->repeat) press((Item){.kind = K_LUCKY}); else if (go) press((Item){.kind = K_NEXT});
        return 1;
    }
    if (mode == PATH && s >= SDLK_1 && s < SDLK_1 + NSTEP && !e->repeat) return press((Item){.kind = K_STEP, .arg = s - SDLK_1});
    if (d) { move(s == SDLK_LEFT ? -1 : s == SDLK_RIGHT, s == SDLK_UP ? -1 : s == SDLK_DOWN); return 1; }
    if (s == SDLK_DELETE && hover >= 0 && hover < nitems && !e->repeat) { if (items[hover].kind == K_STORY) remove_story(items[hover].arg); else if (items[hover].kind == K_WORK) press((Item){.kind = K_OFF, .arg = items[hover].arg}); return 1; }
    if (s == SDLK_n && e->keysym.mod & KMOD_CTRL && mode == LIST && !e->repeat) return press((Item){.kind = K_NEW});
    if (go) { if (hover >= 0 && hover < nitems) return press(items[hover]); if (mode == LIST) return press((Item){.kind = K_NEW}); return press((Item){.kind = K_NEXT}); }
    return 1;
}
static int my_cards(int x, int y)
{
    int i = at(x, y), k = cur_step - S_TEXT;
    static char s[300];
    if (i < 0) return 0;
    Item t = items[i];
    switch (t.kind) {
    case K_BACK: return card_barra(t.r, mode == LIST ? "Esci" : "Indietro", mode == LIST ? "Le storie sono già salvate" : mode == PATH ? "Torna alle tue storie" : "Torna al percorso");
    case K_STEP: { static const char *SAY[NSTEP] = {"Scegli chi, dove e che cosa succede", "Pensa prima all’inizio e alla fine", "Scrivi il racconto in Scrivi", "Disegna o costruisci i posti", "Fai parlare i personaggi, o falli muovere", "Componi la colonna sonora", "Sfoglia tutto insieme, poi salvalo"}; aiuto_card(t.r, NULL, STEP[t.arg].name, SAY[t.arg], NULL); return 1; }
    case K_LUCKY: aiuto_card(t.r, NULL, "Sorpresa", "Un’idea a caso", "R"); return 1;
    case K_MINE: aiuto_card(t.r, NULL, "I miei lavori", "Aggiunge un lavoro già fatto", NULL); return 1;
    case K_WORK: snprintf(s, sizeof s, "%s", st.work[k][t.arg]); nome_corto(s); aiuto_card(t.r, NULL, s, "Clicca per aprirlo", NULL); return 1;
    case K_OFF: aiuto_card(t.r, NULL, "Togli", "Resta in I miei lavori", "Canc"); return 1;
    case K_SAVE: aiuto_card(t.r, NULL, "Salva il libro", "Le pagine come immagini, da portare su chiavetta", "Ctrl S"); return 1;
    case K_FIELD: if (mode == PATH) { aiuto_card(t.r, NULL, t.arg ? "Autore" : "Titolo", t.arg ? "Il nome sulla copertina" : "Puoi cambiarlo quando vuoi", NULL); return 1; } return 0;
    }
    return 0;
}
static void help_tips(void)
{
    if (mode == LIST) {
        aiuto_example("esempio_storia", "Un libro tutto tuo: lo scrivi, lo disegni, gli dai una musica e lo fai vedere.");
        aiuto_item(K_NEW, -1, "Comincia qui. Una storia può durare tanti giorni: trovi sempre tutto.");
        aiuto_item(K_STORY, -1, "Le tue storie. I pallini verdi sono i passi già fatti.");
        aiuto_key("Ctrl + N", "storia nuova"); aiuto_key("Frecce", "scelgono una storia"); aiuto_key("Invio", "la apre"); aiuto_key("Canc", "la toglie"); aiuto_key("Tasto destro", "apre il menu");
    } else if (mode == PATH) {
        aiuto_first("percorso");
        aiuto_item(K_STEP, -1, "Sette passi, dall’idea al libro. Quello con il bordo giallo è il prossimo, ma puoi saltare e tornare indietro.");
        aiuto_item(K_FIELD, 0, "Il titolo: puoi cambiarlo quando vuoi.");
        aiuto_item(K_FIELD, 1, "Chi l’ha scritta? Il nome va sulla copertina.");
        aiuto_item(K_NEXT, -1, "Questo tasto apre il passo che manca.");
        aiuto_key("1 - 7", "aprono un passo"); aiuto_key("Tab", "scrive titolo e autore"); aiuto_key("Invio", "va al prossimo passo"); aiuto_key("Frecce", "scelgono un passo");
    } else if (mode == IDEA) {
        aiuto_area(480, 70, 300, 264, "Con le frecce cambi il personaggio, il posto e quello che succede.");
        aiuto_item(K_LUCKY, -1, "Non sai scegliere? Lascia fare al caso.");
        aiuto_say("È solo un punto di partenza: la storia può andare dove vuoi tu.");
        aiuto_key("Frecce", "cambiano l’idea"); aiuto_key("R", "un’idea a caso"); aiuto_key("Invio", "va bene così");
    } else if (mode == PLAN) {
        aiuto_first("piano");
        aiuto_say("Chi scrive libri fa quasi sempre un piano prima. Così non ci si perde a metà.");
        aiuto_item(K_FIELD, -1, "Rispondi con una o due frasi. Le ritrovi nel foglio, quando scrivi la storia.");
        aiuto_key("Tab", "va alla domanda dopo"); aiuto_key("Invio", "va alla domanda dopo"); aiuto_key("Ctrl + Z", "annulla"); aiuto_key("Ctrl + Y", "rifà"); aiuto_key("Ctrl + C", "copia"); aiuto_key("Ctrl + V", "incolla"); aiuto_key("Trascina", "sceglie le parole");
    } else if (mode == MAKE) {
        aiuto_first("lavori");
        aiuto_item(K_APP, -1, "Apri un programma, crea e salva. Quando esci torni qui, e il lavoro è già nella storia.");
        aiuto_area(20, 304, 760, 114, "I lavori di questo passo, al massimo quattro. Un clic li apre, la crocetta li toglie dalla storia.");
        aiuto_item(K_MINE, -1, "Hai già qualcosa di pronto? Aggiungilo da qui.");
        aiuto_area(512, 128, 268, 146, "Tre cose da guardare prima di dire: finito!");
        aiuto_key("Frecce", "scelgono"); aiuto_key("Invio", "apre"); aiuto_key("Canc", "toglie dalla storia"); aiuto_key("Tasto destro", "apre il menu");
    } else {
        aiuto_say("Il tuo libro! Sfoglialo con le frecce e leggilo a voce alta a qualcuno.");
        aiuto_item(K_RIGHT, -1, "La pagina dopo.");
        aiuto_item(K_SAVE, -1, "Salva le pagine come immagini: le puoi portare su una chiavetta o guardare sul telefono.");
        aiuto_key("Frecce", "girano le pagine"); aiuto_key("Invio", "pagina dopo, o film e musica"); aiuto_key("Ctrl + S", "salva il libro"); aiuto_key("Rotella", "gira le pagine");
    }
}
int main(void)
{
    char s[80];
    kit_start("Crea una storia");
    aiuto_tell = help_tips; aiuto_cards = my_cards;
    srand((unsigned)time(NULL) ^ (unsigned)getpid() << 8);
    f36 = font("Rubik-Bold", 36); fr20 = font("Rubik-Medium", 20);
    plain = pic("bg_plain");
    back_[0][0] = pic("b_esci"); back_[0][1] = pic("b_esci_f"); back_[1][0] = pic("b_indietro"); back_[1][1] = pic("b_indietro_f");
    prev_[0] = pic("b_prima"); prev_[1] = pic("b_prima_f"); next_[0] = pic("b_dopo"); next_[1] = pic("b_dopo_f");
    for (int i = 0; i < NSTEP; i++) { snprintf(s, sizeof s, "storia_passo%d", i); icon[i] = pic(s); }
    for (int k = 0; k < 4; k++) for (int i = 0; i < WORK[k].n; i++) { SDL_Surface *m = pic(WORK[k].p[i].moon); moon[k][i] = smaller(m, 100, 100); SDL_FreeSurface(m); }
    fields_to(&st);
    load_list();
    SDL_StartTextInput();
    printf("storia ready after %u ms\n", SDL_GetTicks()); fflush(stdout);
    draw();
    while (!stop) {
        SDL_Event ev;
        int again = 0;
        if (SDL_WaitEventTimeout(&ev, dirty ? 2000 : 1000)) do switch (ev.type) {
            case SDL_QUIT: stop = 1; break;
            case SDL_WINDOWEVENT: again = 1; break;
            case SDL_KEYDOWN: { Campo *w_ = field(); if (!key(&ev.key)) stop = 1; eat = field() != w_; }      /* the letter of the key that opened a field is not for the field */ draw(); if (hover >= nitems) hover = -1; again = 1; break;
            case SDL_TEXTINPUT: if (!eat && field() && !(SDL_GetModState() & (KMOD_CTRL | KMOD_LALT))) { campo_text(field(), ev.text.text); dirty = 1; again = 1; } break;
            case SDL_MOUSEMOTION:
                if (drag_ && field()) { campo_click(field(), ev.motion.x, ev.motion.y, 1); again = 1; break; }
                { int h = at(ev.motion.x, ev.motion.y); if (h != hover) { hover = h; again = 1; } } break;
            case SDL_MOUSEBUTTONUP: drag_ = 0; break;
            case SDL_MOUSEWHEEL: if (ev.wheel.y) { int d = ev.wheel.y > 0 ? -1 : 1; if (mode == BOOK) to_page(page + d); else if (mode == LIST) { list_page += d; load_list(); } else if (mode == IDEA) turn(pick_row, d); again = 1; } break;
            case SDL_MOUSEBUTTONDOWN: {
                int i = at(ev.button.x, ev.button.y);
                if (ev.button.button == SDL_BUTTON_RIGHT) { menu(ev.button.x, ev.button.y); again = 1; break; }
                if (ev.button.button != SDL_BUTTON_LEFT) break;
                if (i < 0) { if (mode != PLAN) leave_field(); }
                else if (items[i].kind == K_FIELD) { if (dirty) keep(); focus = items[i].arg; Campo *c = field(); if (ev.button.clicks >= 2) { c->anc = 0; c->car = (int)strlen(c->t); } else { campo_click(c, ev.button.x, ev.button.y, 0); drag_ = 1; } }
                else if (!press(items[i])) stop = 1;
                draw(); hover = at(ev.button.x, ev.button.y); again = 1;
                break; }
        } while (!stop && SDL_PollEvent(&ev));
        else if (dirty) keep();
        if (toast_end && SDL_GetTicks() >= toast_end) { toast_end = 0; again = 1; }
        if (again && !stop) draw();
    }
    if (*cur_file && dirty) keep();
    SDL_Quit();
    return 0;
}
