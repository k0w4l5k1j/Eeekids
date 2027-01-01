/* Il mio diario: a page for each day. Words, one or more moods, and what was made that day (the works saved, the programs finished).
   Every page is a file of ~/.diario, named by its day; an empty page has no file. Nothing here goes to the parents' phone.
   Env for tests: EEE_TODAY=20270101 */
#include <math.h>
#include <stddef.h>
#include <sys/stat.h>
#include "kit.h"
#include "comune.h"
#include "suoni.h"
#include "premi.h"
#include "campo.h"

enum { K_BACK, K_CAL, K_PREV, K_NEXT, K_ASK, K_FIELD, K_MOOD, K_WORK, K_DAY, K_MPREV, K_MNEXT, K_TODAY };
enum { PAGE_, MONTH_ };
enum { NMOOD = 6, NW = 4, NAPP = 10, MAXPROG = 60 };
#define RGB(c) ((SDL_Color){(c) >> 16, ((c) >> 8) & 255, (c) & 255, 255})
#define YELLOW_ RGB(0xffd45c)
#define SOFT 0x8b78a6
#define CELL 0x67328c                           /* PLUM is the colour of the wave behind */
typedef struct { SDL_Rect r; int kind, arg; } Item;
typedef struct { char mark[8]; int day, mood, ask; char done[340], work[NW][256], text[1600]; } Page;      /* mood: one bit each. New things only at the end */
static const char *MOOD[NMOOD] = {"Gioia", "Calma", "Stanchezza", "Tristezza", "Rabbia", "Preoccupazione"};
static const char *MOODS[NMOOD] = {"Gioia", "Calma", "Stanchezza", "Tristezza", "Rabbia", "Ansia"};
static const char *ASK[] = {
    "Che cosa ti ha fatto ridere oggi?", "Che cosa hai imparato, anche piccola?", "Qual è stato il momento più bello?", "C’è qualcosa che vorresti rifare in un altro modo?",
    "A chi vorresti dire grazie, e perché?", "Che cosa è stato difficile? Come hai fatto?", "Se oggi fosse un film, che titolo avrebbe?", "Che cosa hai visto che gli altri non hanno notato?",
    "Di che cosa hai parlato con qualcuno a cui vuoi bene?", "Che cosa aspetti di più, in questi giorni?", "Quale suono, odore o sapore ti ricordi di oggi?", "Hai cambiato idea su qualcosa?",
    "Che cosa ti ha fatto arrabbiare? Che cosa ti ha calmato?", "Hai aiutato qualcuno, o qualcuno ha aiutato te?", "Se potessi fare una domanda a uno scienziato, quale sarebbe?", "Che cosa hai costruito, disegnato o inventato?",
    "Quale cosa fatta da te ti piace di più?", "Quale posto ti piacerebbe visitare, e perché?", "Che cosa ti preoccupa un po’? Scriverlo può aiutare.", "Racconta un gioco che hai fatto: com’è andato?",
    "Che cosa diresti a te, da grande?", "Quale libro, film o canzone hai in testa?", "Che cosa vorresti saper fare fra un anno?", "Un animale ti ha guardato oggi? Che cosa pensava?",
    "Che cosa hai mangiato di buono?", "Qual è la cosa più strana di oggi?", "Hai fatto qualcosa per la prima volta?", "Com’era il cielo?",
    "Chi ti ha sorpreso oggi?", "Se domani fosse tutto tuo, che cosa faresti?", "Che cosa ti è riuscito meglio di ieri?"};
enum { NASK = SDL_arraysize(ASK) };
static const char *MONTH[] = {"gennaio", "febbraio", "marzo", "aprile", "maggio", "giugno", "luglio", "agosto", "settembre", "ottobre", "novembre", "dicembre"};
static const char *WDAY[] = {"lunedì", "martedì", "mercoledì", "giovedì", "venerdì", "sabato", "domenica"};

static SDL_Surface *plain, *b_out[2], *b_in[2], *face[NMOOD], *small[NMOOD], *tiny[NMOOD], *thumb[NW], *moon[MAXPROG];
static struct { char icon[24], name[40]; } prog[MAXPROG];
static TTF_Font *f14;
static int nprog, nitems, hover = -1, mode, stop, eat, dirty, writing, drag_, today, last_, cal_y, cal_m;
static Item items[80];
static Page pg;
static int mmood[32], mtext[32], msum[NMOOD], mdays;
static Campo field = {.t = pg.text, .max = sizeof pg.text, .r = {20, 156, 476, 176}, .ghost = "Scrivi qui. Bastano poche parole.", .lh = 26, .lines = 1};

/* ---------------------------------------------------------------- days */
static int real_today(void) { const char *t = getenv("EEE_TODAY"); int v = t ? atoi(t) : 0; return v > 19700101 ? v : p_today(); }
static int shift(int d, int by)
{
    struct tm t = {.tm_year = d / 10000 - 1900, .tm_mon = d / 100 % 100 - 1, .tm_mday = d % 100 + by, .tm_hour = 12, .tm_isdst = -1};
    mktime(&t);
    return (t.tm_year + 1900) * 10000 + (t.tm_mon + 1) * 100 + t.tm_mday;
}
static int weekday(int d)                       /* 0 = Monday */
{
    struct tm t = {.tm_year = d / 10000 - 1900, .tm_mon = d / 100 % 100 - 1, .tm_mday = d % 100, .tm_hour = 12, .tm_isdst = -1};
    mktime(&t);
    return (t.tm_wday + 6) % 7;
}
static int good_day(int d) { return d >= 19700102 && d <= 20991231 && d / 100 % 100 >= 1 && d / 100 % 100 <= 12 && d % 100 >= 1 && d % 100 <= 31 && shift(d, 0) == d; }
static int day_of(time_t w) { struct tm *t = localtime(&w); return t ? (t->tm_year + 1900) * 10000 + (t->tm_mon + 1) * 100 + t->tm_mday : 0; }

/* ---------------------------------------------------------------- files */
static void path_(char *p, size_t n, int day) { const char *h = getenv("HOME"); snprintf(p, n, "%s/.diario", h ? h : "/tmp"); if (!day) { mkdir(p, 0700); return; } size_t l = strlen(p); snprintf(p + l, n - l, "/%d", day); }
static int read_page(int day, Page *q)
{
    char p[700];
    path_(p, sizeof p, day);
    FILE *f = fopen(p, "rb");
    memset(q, 0, sizeof *q); q->day = day; q->ask = -1;
    if (!f) return 0;
    static Page t;
    memset(&t, 0, sizeof t);
    size_t n = fread(&t, 1, sizeof t, f);
    fclose(f);
    if (n < sizeof t || memcmp(t.mark, "DIARIO1", 8)) { fprintf(stderr, "diario: %s is damaged\n", p); return 0; }
    t.text[sizeof t.text - 1] = t.done[sizeof t.done - 1] = 0; t.day = day; t.mood &= (1 << NMOOD) - 1; if (t.ask < 0 || t.ask >= NASK) t.ask = -1;
    for (int i = 0; i < NW; i++) { char *w = t.work[i]; w[255] = 0; if (*w == '/' || *w == '.' || strstr(w, "/.")) *w = 0; }
    *q = t;
    return 1;
}
static int want_any(const char *n) { return is_picture(n) && !strstr(n, "/Pagina "); }
static void what_was_made(void)                 /* fills work[] and done; for today they are always fresh */
{
    if (pg.day != today && (*pg.work[0] || *pg.done)) return;
    int n = 0;
    memset(pg.work, 0, sizeof pg.work);
    load_works(want_any);
    for (int i = 0; i < nworks && n < NW; i++) if (day_of(works[i].when) == pg.day && strlen(works[i].name) < 256 && !strstr(works[i].name, " pag ")) snprintf(pg.work[n++], 256, "%s", works[i].name);
    p_done(pg.done, sizeof pg.done, pg.day);
}
static void keep(void)
{
    char p[700], t[720];
    int empty = !pg.mood && !pg.text[strspn(pg.text, " \n")];
    dirty = 0; path_(p, sizeof p, 0); path_(p, sizeof p, pg.day);
    if (empty) { unlink(p); return; }
    if (pg.day == today) what_was_made();
    memcpy(pg.mark, "DIARIO1", 8);
    snprintf(t, sizeof t, "%s.tmp", p);
    FILE *f = fopen(t, "wb");
    int ok = f && fwrite(&pg, sizeof pg, 1, f) == 1 && !fflush(f) && !fsync(fileno(f));
    if (f && fclose(f)) ok = 0;
    if (!ok || rename(t, p)) { unlink(t); dirty = 1; say("Non riesco a salvare: forse il disco è pieno"); return; }
    if (pg.day == today && pg.mood && strlen(pg.text) >= 12) fatto("diario");
}
static void load_thumbs(void)
{
    for (int i = 0; i < NW; i++) {
        SDL_FreeSurface(thumb[i]); thumb[i] = NULL;
        if (!*pg.work[i]) continue;
        SDL_Surface *s = prendi_immagine(pg.work[i]);
        if (s) { thumb[i] = smaller(s, 104, 70); if (thumb[i] != s) SDL_FreeSurface(s); }
    }
}
static void open_day(int d)
{
    if (dirty) keep();
    read_page(d, &pg);
    if (pg.ask < 0 && d == today) { unsigned n = 0; int x = d; while (x) { n = n * 31 + (unsigned)(x % 10); x /= 10; } pg.ask = (d % 100 + d / 100 % 100 * 3 + (int)(n & 1)) % NASK; }
    what_was_made(); load_thumbs();
    field.car = field.anc = (int)strlen(pg.text); field.top = 0; campo_u.c = NULL;
    writing = d == today; mode = PAGE_;
}
static void newest_page(void)                   /* the clock may have been wrong: a page later than today can still be opened */
{
    char p[700];
    struct dirent *e;
    today = real_today(); last_ = today;
    path_(p, sizeof p, 0);
    DIR *d = opendir(p);
    while (d && (e = readdir(d))) { int v, n = 0; if (sscanf(e->d_name, "%8d%n", &v, &n) == 1 && n == 8 && !e->d_name[8] && good_day(v) && v > last_) last_ = v; }
    if (d) closedir(d);
}
static void open_month(int y, int m)
{
    static Page q;
    if (dirty) keep();
    if (m < 1) { m = 12; y--; } if (m > 12) { m = 1; y++; }
    if (y < 1971 || y > 2099 || y * 100 + m > last_ / 100) return;
    cal_y = y; cal_m = m; mode = MONTH_; mdays = 0; writing = 0;
    memset(mmood, 0, sizeof mmood); memset(mtext, 0, sizeof mtext); memset(msum, 0, sizeof msum);
    for (int i = 1; i <= 31; i++) if (good_day(y * 10000 + m * 100 + i) && read_page(y * 10000 + m * 100 + i, &q)) { mmood[i] = q.mood; mtext[i] = 1; mdays++; for (int k = 0; k < NMOOD; k++) msum[k] += q.mood >> k & 1; }
}
static void load_progs(void)                    /* icon and name of every program, from the launcher's list */
{
    char p[700], l[400];
    const char *d = getenv("EEE_DIR");
    snprintf(p, sizeof p, "%s/apps.conf", d ? d : "/usr/local/lib/eee");
    FILE *f = fopen(p, "r");
    while (f && nprog < MAXPROG && fgets(l, sizeof l, f)) if (*l != '#' && sscanf(l, "%*d|%23[^|]|%39[^|]|", prog[nprog].icon, prog[nprog].name) == 2) nprog++;
    if (f) fclose(f);
}
static SDL_Surface *moon_of(int i) { if (!moon[i]) { char s[40]; snprintf(s, sizeof s, "moon_%s", prog[i].icon); SDL_Surface *m = pic(s); if (m) { moon[i] = smaller(m, 42, 42); if (moon[i] != m) SDL_FreeSurface(m); } } return moon[i]; }

/* ---------------------------------------------------------------- drawing */
static void add(int kind, int arg, SDL_Rect r) { if (nitems < (int)SDL_arraysize(items)) items[nitems++] = (Item){r, kind, arg}; }
#define is_hover() (hover == nitems)
static void rbox(int x, int y, int w, int h, int r, Uint32 c) { aiuto_box(scr, x, y, w, h, r, 0, c); }
static void button(int kind, int x, int y, int w, const char *s)
{
    if (is_hover()) { rbox(x - 4, y - 4, w + 8, 52, 26, SUN); rbox(x - 1, y - 1, w + 2, 46, 23, NIGHT); }
    rbox(x, y, w, 44, 22, 0xffffff);
    text(f18, s, x + w / 2, y + 22 - TTF_FontHeight(f18) / 2, DARK, 1, 0);
    add(kind, 0, (SDL_Rect){x, y, w, 44});
}
static void arrow(int kind, int x, int y, int right, int ok)
{
    disc(scr, x + 20, y + 20, 20, !ok ? PLUM : is_hover() ? SUN : 0xffffff); aiuto_icon(scr, right ? IC_DESTRA : IC_SINISTRA, x + 8, y + 8, 24, ok ? NIGHT : MAUVE);
    if (ok) add(kind, 0, (SDL_Rect){x, y, 40, 40});
}
static void cap(char *s) { if (*s >= 'a' && *s <= 'z') *s -= 32; }
static void draw_page(void)
{
    char s[200];
    const char *ask = pg.ask < 0 ? "Che cosa ti ricordi di quel giorno?" : ASK[pg.ask];
    put(b_out[is_hover()], scr, 12, 2); add(K_BACK, 0, (SDL_Rect){20, 10, 118, 44});
    text(f28, "Il mio diario", 204, 14, WHITE, 0, 0);
    button(K_CAL, 640, 10, 140, "Calendario");
    arrow(K_PREV, 20, 66, 0, pg.day > 19710102);
    snprintf(s, sizeof s, "%s %d %s", WDAY[weekday(pg.day)], pg.day % 100, MONTH[pg.day / 100 % 100 - 1]); cap(s);
    if (pg.day / 10000 != today / 10000) { char y[16]; snprintf(y, sizeof y, " %d", pg.day / 10000); strcat(s, y); };
    text(f20, s, 258, 64, WHITE, 1, 380);
    text(f15, pg.day == today ? "oggi" : pg.day == shift(today, -1) ? "ieri" : pg.day > today ? "l’orologio dice che non è ancora arrivato" : "un giorno passato", 258, 89, LILAC, 1, 380);
    arrow(K_NEXT, 456, 66, 1, pg.day < last_);
    /* the question: only an idea */
    aiuto_icon(scr, IC_IDEA, 22, 118, 24, 0xffd45c);
    int l = aiuto_para(NULL, f16, ask, 0, 0, 396, 20, 0, NULL);
    aiuto_para(scr, f16, ask, 54, 130 - l * 10, 396, 20, 0xffffff, NULL);
    if (pg.day == today) { disc(scr, 476, 130, 18, is_hover() ? SUN : 0xffffff); aiuto_icon(scr, IC_GIRA, 464, 118, 24, NIGHT); add(K_ASK, 0, (SDL_Rect){456, 110, 40, 40}); }
    campo_draw(&field, writing); add(K_FIELD, 0, field.r);
    text(f16, pg.day == today ? "Come ti senti? Puoi scegliere più facce." : "Come ti sentivi?", 20, 344, LILAC, 0, 476);
    for (int i = 0; i < NMOOD; i++) {
        int x = 20 + i * 81, on = pg.mood >> i & 1;
        if (on) disc(scr, x + 35, 400, 34, SUN); else if (is_hover()) disc(scr, x + 35, 400, 34, 0xffffff);
        if (on || is_hover()) disc(scr, x + 35, 400, 30, NIGHT);
        put(small[i], scr, x + 35 - small[i]->w / 2, 400 - small[i]->h / 2);
        text(f14, MOODS[i], x + 35, 439, on ? YELLOW_ : WHITE, 1, 0);
        add(K_MOOD, i, (SDL_Rect){x - 2, 366, 76, 92});
    }
    /* what was made */
    rbox(516, 66, 264, 394, 18, CELL);
    text(f18, pg.day == today ? "Oggi hai creato" : "Avevi creato", 534, 78, WHITE, 0, 230);
    for (int i = 0; i < NW; i++) {
        int x = 530 + i % 2 * 122, y = 110 + i / 2 * 92;
        if (!*pg.work[i] || !thumb[i]) { rbox(x, y, 114, 80, 12, 0x4a1b69); aiuto_icon(scr, IC_IMMAGINE, x + 45, y + 28, 24, MAUVE); continue; }
        if (is_hover()) rbox(x - 4, y - 4, 122, 88, 15, SUN);
        rbox(x, y, 114, 80, 12, 0xffffff); put(thumb[i], scr, x + 57 - thumb[i]->w / 2, y + 40 - thumb[i]->h / 2);
        add(K_WORK, i, (SDL_Rect){x, y, 114, 80});
    }
    text(f18, pg.day == today ? "Oggi hai finito" : "Avevi finito", 534, 302, WHITE, 0, 230);
    int c = 0;
    for (int i = 0; i < nprog && c < NAPP; i++) if (p_has(pg.done, prog[i].icon) && strcmp(prog[i].icon, "diario") && moon_of(i)) { put(moon[i], scr, 530 + c % 5 * 48, 334 + c / 5 * 50); c++; }
    if (!c) aiuto_para(scr, f15, pg.day == today ? "Una missione, un livello o un lavoro: le lune dei programmi compaiono qui." : "Di questo giorno non lo so.", 534, 334, 230, 20, 0xcfc0e6, NULL);
}
static void draw_month(void)
{
    char s[100];
    put(b_in[is_hover()], scr, 12, 2); add(K_BACK, 0, (SDL_Rect){20, 10, 118, 44});
    snprintf(s, sizeof s, "%s %d", MONTH[cal_m - 1], cal_y); cap(s);
    text(f28, s, 204, 14, WHITE, 0, 300);
    arrow(K_MPREV, 520, 12, 0, cal_y > 1971);
    arrow(K_MNEXT, 568, 12, 1, cal_y * 100 + cal_m < last_ / 100);
    button(K_TODAY, 660, 10, 120, "Oggi");
    int first = weekday(cal_y * 10000 + cal_m * 100 + 1);
    for (int i = 0; i < 7; i++) { snprintf(s, sizeof s, "%.3s", WDAY[i]); cap(s); text(f15, s, 20 + i * 74 + 34, 64, LILAC, 1, 0); }
    for (int d = 1; d <= 31; d++) {
        int day = cal_y * 10000 + cal_m * 100 + d, k = first + d - 1, x = 20 + k % 7 * 74, y = 86 + k / 7 * 63;
        if (!good_day(day)) break;
        int ok = day <= last_;
        if (day == today) rbox(x - 3, y - 3, 74, 63, 14, SUN); else if (ok && is_hover()) rbox(x - 3, y - 3, 74, 63, 14, 0xffffff);
        rbox(x, y, 68, 57, 11, !ok ? 0x4c1d6c : mtext[d] ? 0xffffff : CELL);
        snprintf(s, sizeof s, "%d", d);
        text(f15, s, x + 8, y + 3, mtext[d] ? DARK : ok ? WHITE : RGB(0x8a6aa8), 0, 0);
        int n = 0, all = 0;
        for (int i = 0; i < NMOOD; i++) all += mmood[d] >> i & 1;
        all = SDL_min(all, 3);
        for (int i = 0; i < NMOOD && n < all; i++) if (mmood[d] >> i & 1) { put(tiny[i], scr, x + 34 - all * 11 + n * 22 + 11 - tiny[i]->w / 2, y + 38 - tiny[i]->h / 2); n++; }
        if (mtext[d] && !n) aiuto_icon(scr, IC_MATITA, x + 22, y + 24, 24, 0x8a55f0);
        if (ok) add(K_DAY, day, (SDL_Rect){x, y, 68, 57});
    }
    rbox(556, 72, 224, 390, 18, CELL);
    text(f18, "Questo mese", 574, 84, WHITE, 0, 0);
    if (!mdays) { aiuto_para(scr, f16, "Qui vedrai com’è andato il mese, una faccia alla volta. Ogni emozione va bene: servono tutte.", 574, 118, 190, 22, 0xe6dcf5, NULL); return; }
    snprintf(s, sizeof s, mdays == 1 ? "una pagina scritta" : "%d pagine scritte", mdays); text(f16, s, 574, 110, LILAC, 0, 0);
    for (int i = 0; i < NMOOD; i++) {
        int y = 142 + i * 43;
        put(tiny[i], scr, 574, y + 4);
        text(f15, MOOD[i], 606, y - 1, WHITE, 0, 124);
        rbox(606, y + 20, 130, 8, 4, 0x4a1b69); if (msum[i]) rbox(606, y + 20, SDL_max(8, 130 * msum[i] / mdays), 8, 4, SUN);
        snprintf(s, sizeof s, "%d", msum[i]); text(f16, s, 764, y + 8, WHITE, 2, 0);
    }
    aiuto_para(scr, f15, "Ogni emozione va bene: servono tutte.", 574, 408, 190, 20, 0xcfc0e6, NULL);
}
static void draw(void)
{
    if (!(scr = SDL_GetWindowSurface(win))) return;
    nitems = 0;
    put(plain, scr, 0, 0);
    if (mode == PAGE_) draw_page(); else draw_month();
    draw_toast(W / 2, 300);
    SDL_UpdateWindowSurface(win);
}

/* ---------------------------------------------------------------- what happens */
static void show_big(const char *n)
{
    SDL_Surface *s = prendi_immagine(n), *b = s ? smaller(s, W, H) : NULL;
    if (!b) { SDL_FreeSurface(s); return; }
    int was = aiuto_open; aiuto_open = 1;
    for (int again = 1;;) {
        SDL_Event ev;
        if (again) { scr = SDL_GetWindowSurface(win); box(scr, (SDL_Rect){0, 0, W, H}, 0x1b0730); put(b, scr, (W - b->w) / 2, (H - b->h) / 2); SDL_UpdateWindowSurface(win); again = 0; }
        if (!SDL_WaitEventTimeout(&ev, 1000)) continue;
        if (ev.type == SDL_QUIT) { SDL_PushEvent(&ev); break; }
        if (ev.type == SDL_KEYDOWN || ev.type == SDL_MOUSEBUTTONDOWN) break;
        again = ev.type == SDL_WINDOWEVENT;
    }
    aiuto_open = was;
    if (b != s) SDL_FreeSurface(b);
    SDL_FreeSurface(s);
}
static int press(Item t)                        /* 0 = leave the program */
{
    switch (t.kind) {
    case K_BACK: if (mode == PAGE_) return 0; open_day(pg.day); suono(SU_CLICK); break;
    case K_CAL: open_month(pg.day / 10000, pg.day / 100 % 100); suono(SU_CLICK); break;
    case K_PREV: if (pg.day > 19710102) open_day(shift(pg.day, -1)); break;
    case K_NEXT: if (pg.day < last_) open_day(shift(pg.day, 1)); break;
    case K_TODAY: newest_page(); open_day(today); suono(SU_CLICK); break;
    case K_ASK: pg.ask = (pg.ask + 1) % NASK; if (*pg.text || pg.mood) dirty = 1; suono(SU_CLICK); break;
    case K_MOOD: pg.mood ^= 1 << t.arg; keep(); suono(SU_POP); break;
    case K_WORK: show_big(pg.work[t.arg]); break;
    case K_DAY: open_day(t.arg); suono(SU_CLICK); break;
    case K_MPREV: open_month(cal_y, cal_m - 1); break;
    case K_MNEXT: open_month(cal_y, cal_m + 1); break;
    case K_FIELD: writing = 1; break;
    }
    return 1;
}
static int at(int x, int y) { for (int i = nitems - 1; i >= 0; i--) if (SDL_PointInRect(&(SDL_Point){x, y}, &items[i].r)) return i; return -1; }
static void move(int dx, int dy)
{
    SDL_Rect a = hover >= 0 && hover < nitems ? items[hover].r : mode == MONTH_ ? (SDL_Rect){20, 60, 2, 2} : (SDL_Rect){20, 340, 2, 2};
    int ax = a.x + a.w / 2, ay = a.y + a.h / 2, best = -1, far_ = 1 << 30;
    for (int i = 0; i < nitems; i++) {
        SDL_Rect r = items[i].r;
        int x = r.x + r.w / 2 - ax, y = r.y + r.h / 2 - ay, f = dx ? x * dx : y * dy, s = abs(dx ? y : x);
        if (i != hover && f > 8 && f + 3 * s < far_) { far_ = f + 3 * s; best = i; }
    }
    if (best >= 0) hover = best;
}
static int key(SDL_KeyboardEvent *e)
{
    SDL_Keycode s = e->keysym.sym;
    int go = s == SDLK_RETURN || s == SDLK_KP_ENTER || s == SDLK_SPACE;
    if (kit_key(e)) return 1;
    if (s == SDLK_ESCAPE) { if (e->repeat) return 1; if (writing && pg.day != today) { writing = 0; return 1; } return press((Item){.kind = K_BACK}); }
    if (s == SDLK_PAGEUP) return press((Item){.kind = mode == PAGE_ ? K_PREV : K_MPREV});
    if (s == SDLK_PAGEDOWN) return press((Item){.kind = mode == PAGE_ ? K_NEXT : K_MNEXT});
    if (mode == PAGE_ && e->keysym.mod & KMOD_CTRL && s == SDLK_s && !e->repeat) { int was = dirty; if (was) keep(); if (!dirty) say("Il diario si salva da solo"); return 1; }
    if (s == SDLK_TAB && mode == PAGE_) { writing = !writing; if (!writing) hover = -1; return 1; }
    if (mode == PAGE_ && writing) { if (campo_key(&field, e)) { dirty |= field.changed; field.changed = 0; } return 1; }
    if (mode == PAGE_ && s >= SDLK_1 && s < SDLK_1 + NMOOD && !e->repeat) return press((Item){.kind = K_MOOD, .arg = s - SDLK_1});
    if (s == SDLK_LEFT || s == SDLK_RIGHT || s == SDLK_UP || s == SDLK_DOWN) { move(s == SDLK_LEFT ? -1 : s == SDLK_RIGHT, s == SDLK_UP ? -1 : s == SDLK_DOWN); return 1; }
    if (go && !e->repeat) { if (hover >= 0 && hover < nitems) return press(items[hover]); if (mode == MONTH_) return press((Item){.kind = K_TODAY}); writing = 1; }
    return 1;
}
static int my_cards(int x, int y)
{
    static char s[300];
    int i = at(x, y);
    if (i < 0) return 0;
    Item t = items[i];
    switch (t.kind) {
    case K_BACK: return card_barra(t.r, mode == PAGE_ ? "Esci" : "Indietro", mode == PAGE_ ? "Il diario è già salvato" : "Torna alla pagina");
    case K_CAL: aiuto_card(t.r, NULL, "Calendario", "Tutte le pagine del mese", NULL); return 1;
    case K_ASK: aiuto_card(t.r, NULL, "Un’altra domanda", "Serve solo per cominciare", NULL); return 1;
    case K_PREV: aiuto_card(t.r, NULL, "Il giorno prima", NULL, "Pag su"); return 1;
    case K_NEXT: aiuto_card(t.r, NULL, "Il giorno dopo", NULL, "Pag giù"); return 1;
    case K_MPREV: aiuto_card(t.r, NULL, "Il mese prima", NULL, "Pag su"); return 1;
    case K_MNEXT: aiuto_card(t.r, NULL, "Il mese dopo", NULL, "Pag giù"); return 1;
    case K_MOOD: aiuto_card(t.r, NULL, MOOD[t.arg], pg.mood >> t.arg & 1 ? "Clicca per toglierla" : "Clicca per sceglierla", NULL); return 1;
    case K_WORK: snprintf(s, sizeof s, "%s", pg.work[t.arg]); nome_corto(s); aiuto_card(t.r, NULL, s, "Clicca per vederlo grande", NULL); return 1;
    }
    return 0;
}
static void help_tips(void)
{
    if (mode == PAGE_) {
        aiuto_example("esempio_diario", "Una pagina per ogni giorno. Il diario si salva da solo.");
        aiuto_item(K_FIELD, -1, "Scrivi quello che vuoi: un pensiero, un ricordo, una lista. Nessuno ti dà un voto.");
        aiuto_item(K_ASK, -1, "Non sai da dove cominciare? C’è una domanda. Qui la cambi, ma puoi anche ignorarla.");
        aiuto_area(16, 340, 484, 122, "Come ti senti? Si può provare più di una cosa insieme. Dare un nome alle emozioni aiuta a capirle.");
        aiuto_area(516, 66, 264, 394, "I lavori che hai salvato e i programmi in cui hai finito qualcosa: ci pensa il computer.");
        aiuto_item(K_CAL, -1, "Il calendario, per rileggere gli altri giorni.");
        aiuto_say("Quello che scrivi qui non si vede sul telefono dei genitori. Ma chi usa questo computer può aprirlo: i segreti grandi è meglio dirli a qualcuno di cui ti fidi.");
        aiuto_key("Tab", "passa dal foglio alle facce"); aiuto_key("Pag su, Pag giù", "il giorno prima, il giorno dopo"); aiuto_key("1 - 6", "scelgono le facce, fuori dal foglio"); aiuto_key("Ctrl + Z", "annulla"); aiuto_key("Ctrl + Y", "rifà"); aiuto_key("Ctrl + C", "copia"); aiuto_key("Ctrl + V", "incolla"); aiuto_key("Rotella", "scorre il testo");
    } else {
        aiuto_first("mese");
        aiuto_item(K_DAY, -1, "I giorni bianchi hanno una pagina: clicca per rileggerla. Puoi scrivere anche nei giorni saltati.");
        aiuto_area(556, 72, 224, 390, "Quante volte hai scelto ogni faccia. Non c’è un numero giusto.");
        aiuto_item(K_TODAY, -1, "Torna alla pagina di oggi.");
        aiuto_key("Frecce", "scelgono un giorno"); aiuto_key("Invio", "apre la pagina"); aiuto_key("Pag su, Pag giù", "il mese prima, il mese dopo");
    }
}
int main(void)
{
    char s[40];
    kit_start("Il mio diario");
    aiuto_tell = help_tips; aiuto_cards = my_cards;
    plain = pic("bg_plain");
    b_out[0] = pic("b_esci"); b_out[1] = pic("b_esci_f"); b_in[0] = pic("b_indietro"); b_in[1] = pic("b_indietro_f");
    for (int i = 0; i < NMOOD; i++) { snprintf(s, sizeof s, "diario_f%d", i); face[i] = pic(s); small[i] = smaller(face[i], 54, 54); tiny[i] = smaller(face[i], 24, 24); }
    field.f = f18; f14 = font("Rubik-Medium", 14);
    load_progs(); newest_page(); open_day(today);
    SDL_StartTextInput();
    printf("diario ready after %u ms\n", SDL_GetTicks()); fflush(stdout);
    draw();
    while (!stop) {
        SDL_Event ev;
        int again = 0;
        if (SDL_WaitEventTimeout(&ev, dirty ? 2000 : 1000)) do switch (ev.type) {
            case SDL_QUIT: stop = 1; break;
            case SDL_WINDOWEVENT: again = 1; break;
            case SDL_KEYDOWN: { int w_ = writing; if (!key(&ev.key)) stop = 1; eat = writing != w_; }     /* the letter of the key that opened the sheet is not for the sheet */ draw(); if (hover >= nitems) hover = -1; again = 1; break;
            case SDL_TEXTINPUT: if (!eat && writing && mode == PAGE_ && !(SDL_GetModState() & (KMOD_CTRL | KMOD_LALT))) { campo_text(&field, ev.text.text); dirty = 1; again = 1; } break;
            case SDL_MOUSEMOTION:
                if (drag_ && writing) { campo_click(&field, ev.motion.x, ev.motion.y, 1); again = 1; break; }
                { int h = at(ev.motion.x, ev.motion.y); if (h != hover) { hover = h; again = 1; } } break;
            case SDL_MOUSEBUTTONUP: drag_ = 0; break;
            case SDL_MOUSEWHEEL: if (!ev.wheel.y) break; if (mode == MONTH_) open_month(cal_y, cal_m + (ev.wheel.y > 0 ? -1 : 1)); else { field.top = SDL_max(0, field.top + (ev.wheel.y > 0 ? -1 : 1)); writing = 0; } again = 1; break;
            case SDL_MOUSEBUTTONDOWN: {
                int i = at(ev.button.x, ev.button.y);
                if (ev.button.button != SDL_BUTTON_LEFT) break;
                if (i < 0) { if (dirty) keep(); }
                else if (items[i].kind == K_FIELD) { writing = 1; campo_click(&field, ev.button.x, ev.button.y, 0); drag_ = 1; }
                else if (!press(items[i])) stop = 1;
                draw(); hover = at(ev.button.x, ev.button.y); again = 1;
                break; }
        } while (!stop && SDL_PollEvent(&ev));
        else if (dirty) { keep(); again = 1; }
        if (toast_end && SDL_GetTicks() >= toast_end) { toast_end = 0; again = 1; }
        if (again && !stop) draw();
    }
    if (dirty) keep();
    SDL_Quit();
    return 0;
}
