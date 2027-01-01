/* Spazio: the home screen of the Eee PC. 800x480, software drawing, no window manager. */
#define _GNU_SOURCE
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_ttf.h>
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <X11/Xlib.h>
#include <qrencode.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "premi.h"
#include "aiuto.h"

#define W 800
#define H 480
#define MAXAPP 6                                /* five moons, and what stands on the ground (Mercato) */
#define NPL 8                                   /* planets; on the first page they are the items 0 to NPL - 1 */
#define MAXFILE 400

enum { HOME, PLANET, WORKS, PHONE, GUIDE, VIEW };
enum { B_LAVORI, B_SPEGNI, B_HOME, B_SI, B_NO, B_COPIA, B_PRIMA, B_DOPO, B_TELEFONO, B_USB, B_RETE, B_SPEGNIRETE, B_GENITORI, NBTN };
enum { K_PLANET, K_APP, K_CARD, K_BTN, K_LAST, K_DAILY, K_GUIDE, K_WIFI, K_SEL, K_VIEW, K_LAV, K_FOLD, K_FSEL, K_INTO };

typedef struct { SDL_Rect r; int kind, arg; } Item;
typedef struct { char icon[32], name[64], cmd[256], what[80]; SDL_Surface *pic, *small; int ready, fresh; } App;
typedef struct { char *name; time_t when; int sel; char kind; } Work;
typedef struct { SDL_Surface *pic; int cx, cy, y, dim; } Sprite;     /* cx,cy: centre; y: offset last drawn */

static const char *BTN[NBTN] = {"b_lavori", "b_spegni", "b_indietro", "b_si", "b_no", "b_usb_on", "b_prima", "b_dopo", "b_telefono", "b_usb", "b_rete", "b_spegnirete", "b_genitori"};
static const char *PNAME[NPL] = {"Creare", "Matematica", "Scienze", "Geografia", "Musica", "Giochi", "Computer", "Storie"};
static const SDL_Point PPOS[NPL] = {{103, 126}, {301, 148}, {499, 126}, {697, 148}, {103, 302}, {499, 302}, {301, 320}, {697, 320}};
static const Uint32 PCOL[NPL] = {0xff7a59, 0x6fd3ff, 0xffd45c, 0xb8f07a, 0xff8fd0, 0xb9a2ff, 0x5fe0c8, 0xffb25e};
static const SDL_Point MPOS[5][5] = {
    {{400, 148}}, {{220, 190}, {580, 190}}, {{160, 214}, {400, 146}, {640, 214}},
    {{116, 262}, {300, 148}, {500, 148}, {684, 262}},
    {{88, 306}, {214, 172}, {400, 138}, {586, 172}, {712, 306}}};
static const SDL_Color WHITE = {255, 255, 255, 255}, LILAC = {214, 196, 236, 255}, DARK = {53, 16, 79, 255}, YELLOW = {255, 212, 92, 255};

static SDL_Window *win;
static SDL_Surface *scr, *base, *bg_home, *bg_plain, *bg_sky, *ground[NPL], *planet[NPL], *btn[NBTN][2];
static SDL_Surface *ring, *battery, *card, *card_f, *tick, *dialog;
static TTF_Font *f28, *f20, *f18, *f16, *f15;
static App apps[NPL][MAXAPP];
static int napp[NPL];
static int moons(int p) { return napp[p] - (napp[p] && !strcmp(apps[p][napp[p] - 1].icon, "mercato")); }     /* the stall of Mercato is the last program of its planet, and no moon */
static Work works[MAXFILE];
static int nworks, page, screen = HOME, cur, asking, focus, want_btn = -1;
static Item items[48];
static int want_view = -1, want_card = -1;
static char work_kind(const char *name);
static void run(const char *cmd, App *a);
static int nitems;
static Sprite spr[NPL];
static int nspr;
static char dir[512], workdir[512], toast[96];
static Uint32 toast_end;
static int usb_ready, usb_checks;
static unsigned usb_sig;
static Uint32 usb_next;
static pid_t copying;
static const char *usb_title, *usb_text;        /* result of the last copy, or NULL */
static int clock_min = -1;
/* the parents' page: a helper program runs while the screen "Collega un telefono" is open */
static struct { pid_t pid; int in, out, seen; unsigned len; char buf[600], kind[8], v[4][200], answer[12]; int keys; } ph;
/* the parents' rules (minutes a day, evening, extra time) and the minutes used today */
static struct { int limit, night, sleep, people, home; long until; char hide[300]; struct timespec stamp; int used; char day[12]; Uint32 minute; } rules;
static SDL_Window *note;                        /* small message above a running program */

/* ---------------------------------------------------------------- small helpers */
static SDL_Surface *pic(const char *name, int must)
{
    char p[700];
    snprintf(p, sizeof p, "%s/art/%s.png", dir, name);
    SDL_Surface *s = IMG_Load(p), *c;
    if (!s) {
        fprintf(stderr, "picture %s: %s\n", p, IMG_GetError());
        if (must) exit(1);
        return NULL;
    }
    c = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ARGB8888, 0);
    SDL_FreeSurface(s);
    return c;
}

static SDL_Surface *opaque(const char *name)
{
    SDL_Surface *s = pic(name, 1);
    SDL_SetSurfaceBlendMode(s, SDL_BLENDMODE_NONE);
    return s;
}

static void put(SDL_Surface *s, SDL_Surface *to, int x, int y)
{
    SDL_Rect d = {x, y, 0, 0};
    SDL_BlitSurface(s, NULL, to, &d);
}

/* align 0 left, 1 centre, 2 right; text wider than max is cut with "..." */
static void text(TTF_Font *f, const char *str, int x, int y, SDL_Color c, int align, int max)
{
    char s[300];
    int w = 0, n;
    snprintf(s, sizeof s, "%s", str);
    if (!*s) return;
    TTF_SizeUTF8(f, s, &w, NULL);
    for (n = (int)strlen(s); max && w > max && n > 1; ) {
        do n--; while (n > 0 && (s[n] & 0xC0) == 0x80);
        while (n > 0 && s[n - 1] == ' ') n--;
        strcpy(s + n, "…");
        TTF_SizeUTF8(f, s, &w, NULL);
    }
    SDL_Surface *t = TTF_RenderUTF8_Blended(f, s, c);
    if (!t) return;
    put(t, base, align == 1 ? x - t->w / 2 : align == 2 ? x - t->w : x, y);
    SDL_FreeSurface(t);
}

static void disc(SDL_Surface *to, int cx, int cy, int r, Uint32 rgb)       /* with soft edges; every surface here has 32 bits a pixel */
{
    Uint32 c = SDL_MapRGB(to->format, rgb >> 16, (rgb >> 8) & 255, rgb & 255);
    for (int y = SDL_max(0, cy - r - 1); y <= SDL_min(to->h - 1, cy + r + 1); y++) {
        Uint32 *o = (Uint32 *)((Uint8 *)to->pixels + y * to->pitch);
        double dy = (double)(y - cy) * (y - cy), out = (r + .5) * (r + .5), in = r ? (r - .5) * (r - .5) : 0;
        for (int x = SDL_max(0, cx - r - 1); x <= SDL_min(to->w - 1, cx + r + 1); x++) {
            double d = (double)(x - cx) * (x - cx) + dy;
            if (d <= in) { o[x] = c; continue; }
            if (d >= out) continue;
            unsigned k = (unsigned)((r + .5 - sqrt(d)) * 256);
            o[x] = ((((o[x] & 0xff00ff) * (256 - k) + (c & 0xff00ff) * k) >> 8) & 0xff00ff) | ((((o[x] & 0xff00) * (256 - k) + (c & 0xff00) * k) >> 8) & 0xff00) | (c & 0xff000000);
        }
    }
}

static void add(int kind, int arg, SDL_Rect r)
{
    if (nitems < (int)SDL_arraysize(items)) items[nitems++] = (Item){r, kind, arg};
}

static void say(const char *s) { snprintf(toast, sizeof toast, "%s", s); toast_end = SDL_GetTicks() + 3000; }

/* ---------------------------------------------------------------- data */
static int hidden(const char *icon)
{
    char k[40], all[310];
    snprintf(k, sizeof k, ",%s,", icon);
    snprintf(all, sizeof all, ",%s,", rules.hide);
    return strstr(all, k) != NULL;
}

/* a challenge from the parents' phone that is still to do, in a program that is not hidden: its number */
static int sfida_seen = -1;
static int sfida_new(void)
{
    Sfida s[S_MAX];
    int n = sfide_apri(s), last = 0;
    for (int i = 0; i < n; i++) {
        char a[24];
        snprintf(a, sizeof a, "%s", s[i].word);
        a[strcspn(a, ":+")] = 0;
        if (s[i].done || hidden(a) || s[i].id <= last) continue;
        last = s[i].id;
    }
    return last;
}

/* the programs that were opened at least once; the others say "Nuovo!" */
static char seen[600] = "";
static void seen_path(char *p, size_t n) { const char *h = getenv("HOME"); snprintf(p, n, "%s/.provati", h ? h : "/tmp"); }
static void load_seen(void)
{
    char p[600];
    seen_path(p, sizeof p);
    FILE *f = fopen(p, "r");
    size_t n = f ? fread(seen, 1, sizeof seen - 1, f) : 0;
    if (f) fclose(f);
    seen[n] = 0;
    if (!n) strcpy(seen, "|disegno|casa|meteoriti|sistema|corpo|italia|mondo|tastiera|scacchi|");      /* there before this label was */
}
static int was_seen(const char *icon) { char w[40]; snprintf(w, sizeof w, "|%s|", icon); return strstr(seen, w) != NULL; }
static void now_seen(const char *icon)
{
    char p[600];
    size_t n = strlen(seen);
    if (was_seen(icon) || n + strlen(icon) + 2 > sizeof seen) return;
    snprintf(seen + n, sizeof seen - n, "%s|", icon);
    seen_path(p, sizeof p);
    FILE *f = fopen(p, "w");
    if (f) { fputs(seen, f); fclose(f); }
}
/* the program that was open last: one click on the first screen goes back to it */
static char last_app[32];
static void last_path(char *p, size_t n) { const char *h = getenv("HOME"); snprintf(p, n, "%s/.ultimo", h ? h : "/tmp"); }
static void load_last(void)
{
    char p[600];
    last_path(p, sizeof p);
    FILE *f = fopen(p, "r");
    if (!f) return;
    if (!fgets(last_app, sizeof last_app, f)) *last_app = 0;
    last_app[strcspn(last_app, "\r\n")] = 0;
    fclose(f);
}
static void now_last(const char *icon)
{
    char p[600];
    if (!strcmp(icon, last_app)) return;
    snprintf(last_app, sizeof last_app, "%s", icon);
    last_path(p, sizeof p);
    FILE *f = fopen(p, "w");
    if (f) { fputs(last_app, f); fclose(f); }
}
static App *find_last(int *planet_no)                       /* NULL when there is none, or the parents have hidden it */
{
    for (int i = 0; i < NPL; i++) for (int k = 0; k < napp[i]; k++) if (*last_app && apps[i][k].ready && !strcmp(apps[i][k].icon, last_app)) { *planet_no = i * MAXAPP + k; return &apps[i][k]; }
    return NULL;
}
static void load_apps(void)
{
    char p[600], line[512];
    if (!*seen) load_seen();
    for (int i = 0; i < NPL; i++) for (; napp[i]; napp[i]--) { App *a = &apps[i][napp[i] - 1]; SDL_FreeSurface(a->pic); SDL_FreeSurface(a->small); a->pic = a->small = NULL; }
    snprintf(p, sizeof p, "%s/apps.conf", dir);
    FILE *f = fopen(p, "r");
    App *last = NULL;
    while (f && fgets(line, sizeof line, f)) {
        char *v[4], *s = line;
        int i;
        line[strcspn(line, "\r\n")] = 0;
        if (*line == '#') {                                 /* "#=picture|words": what one does in the program of the line above */
            char *q = strchr(line, '|');
            if (line[1] == '=' && q && last && (*q = 0, !strcmp(line + 2, last->icon))) snprintf(last->what, sizeof last->what, "%s", q + 1);
            continue;
        }
        for (i = 0; i < 4 && s; i++) v[i] = strsep(&s, i < 3 ? "|" : "");
        if (i < 4) continue;
        int pl = atoi(v[0]);
        if (pl < 0 || pl >= NPL || napp[pl] == MAXAPP || moons(pl) < napp[pl] || (moons(pl) == 5 && strcmp(v[1], "mercato")) || hidden(v[1])) continue;
        App *a = last = &apps[pl][napp[pl]++];
        char pn[64], exe[256];
        snprintf(a->icon, sizeof a->icon, "%s", v[1]);
        snprintf(a->name, sizeof a->name, "%s", v[2]);
        snprintf(a->cmd, sizeof a->cmd, "%s", v[3]);
        *a->what = 0;
        snprintf(exe, sizeof exe, "%.*s", (int)strcspn(a->cmd, " "), a->cmd);
        a->ready = *exe && !access(exe, X_OK);
        a->fresh = a->ready && !was_seen(a->icon);
        snprintf(pn, sizeof pn, "moon_%s", a->icon);
        a->pic = pic(pn, 0);
    }
    if (f) fclose(f);
}

static void when(time_t t, char *out, size_t n)
{
    static const char *D[] = {"domenica", "lunedì", "martedì", "mercoledì", "giovedì", "venerdì", "sabato"};
    static const char *M[] = {"gennaio", "febbraio", "marzo", "aprile", "maggio", "giugno", "luglio", "agosto", "settembre", "ottobre", "novembre", "dicembre"};
    time_t now = time(NULL);
    struct tm a = *localtime(&now), b = *localtime(&t);
    a.tm_hour = b.tm_hour = 12; a.tm_min = b.tm_min = a.tm_sec = b.tm_sec = 0;
    int days = (int)lround(difftime(mktime(&a), mktime(&b)) / 86400);
    if (days == 0) snprintf(out, n, "oggi");
    else if (days == 1) snprintf(out, n, "ieri");
    else if (days > 1 && days < 7) snprintf(out, n, "%s", D[b.tm_wday]);
    else if (a.tm_year == b.tm_year) snprintf(out, n, "%d %s", b.tm_mday, M[b.tm_mon]);
    else snprintf(out, n, "%d %s %d", b.tm_mday, M[b.tm_mon], b.tm_year + 1900);
}

/* average of the source pixels under each target pixel: clean small pictures */
static SDL_Surface *small(SDL_Surface *s, int bw, int bh)
{
    double k = SDL_min(1.0, SDL_min((double)bw / s->w, (double)bh / s->h));
    int w = SDL_max(1, (int)(s->w * k)), h = SDL_max(1, (int)(s->h * k));
    SDL_Surface *d = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!d) return NULL;
    for (int y = 0; y < h; y++) {
        int y0 = y * s->h / h, y1 = SDL_max(y0 + 1, (y + 1) * s->h / h);
        Uint32 *o = (Uint32 *)((Uint8 *)d->pixels + y * d->pitch);
        for (int x = 0; x < w; x++) {
            int x0 = x * s->w / w, x1 = SDL_max(x0 + 1, (x + 1) * s->w / w);
            unsigned a = 0, r = 0, g = 0, b = 0, n = (unsigned)((x1 - x0) * (y1 - y0));
            for (int v = y0; v < y1; v++) {
                Uint32 *q = (Uint32 *)((Uint8 *)s->pixels + v * s->pitch);
                for (int u = x0; u < x1; u++) { Uint32 c = q[u]; a += c >> 24; r += (c >> 16) & 255; g += (c >> 8) & 255; b += c & 255; }
            }
            o[x] = (a / n) << 24 | (r / n) << 16 | (g / n) << 8 | b / n;
        }
    }
    return d;
}
static void shrink_to(SDL_Surface *s, SDL_Rect box)
{
    SDL_Surface *d = small(s, box.w, box.h);
    if (d) put(d, base, box.x + (box.w - d->w) / 2, box.y + (box.h - d->h) / 2);
    SDL_FreeSurface(d);
}

/* small copies of the pictures are kept; a new page reads two at a time, so it is there at once */
static int thumb_wait;
static void thumb(const Work *w, SDL_Rect box)
{
    static struct { char name[300]; struct timespec when; off_t size; SDL_Surface *s; } cache[48];
    static int next;
    char p[1400];
    const char *name = w->name, *x = strrchr(name, '.');
    struct stat st = {0};
    int i = 0, n = (int)SDL_arraysize(cache);
    SDL_FillRect(base, &box, SDL_MapRGB(base->format, 241, 232, 251));
    if (x && strlen(name) < sizeof cache[0].name && (!strcasecmp(x, ".png") || !strcasecmp(x, ".bmp") || !strcasecmp(x, ".jpg") || !strcasecmp(x, ".jpeg"))) {
        snprintf(p, sizeof p, "%s/%s", workdir, name);
        stat(p, &st);
        /* the same name can hold a newer picture */
        while (i < n && (strcmp(cache[i].name, name) || cache[i].size != st.st_size || cache[i].when.tv_sec != st.st_mtim.tv_sec || cache[i].when.tv_nsec != st.st_mtim.tv_nsec)) i++;
        if (i == n) {
            if (thumb_wait >= 2) { thumb_wait++; return; }
            thumb_wait++;
            i = next++ % n;
            if (cache[i].s) SDL_FreeSurface(cache[i].s);
            cache[i].s = NULL; cache[i].when = st.st_mtim; cache[i].size = st.st_size;
            snprintf(cache[i].name, sizeof cache[i].name, "%s", name);
            SDL_Surface *s = IMG_Load(p), *c = s ? SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ARGB8888, 0) : NULL;
            SDL_FreeSurface(s);
            if (c) { cache[i].s = small(c, box.w, box.h); SDL_FreeSurface(c); }
        }
        if (cache[i].s) { put(cache[i].s, base, box.x + (box.w - cache[i].s->w) / 2, box.y + (box.h - cache[i].s->h) / 2); return; }
    }
    if (napp[0] && apps[0][0].pic) shrink_to(apps[0][0].pic, (SDL_Rect){box.x + box.w / 2 - 30, box.y + 4, 60, 60});
}

/* ---------------------------------------------------------------- the parents' rules */
static const char *rules_file(void) { const char *e = getenv("EEE_RULES"); return e ? e : "/var/lib/eee-parents/public"; }
static const char *used_file(void) { const char *e = getenv("EEE_USED"); return e ? e : "/var/lib/eee/usage"; }

static void today(char *out, size_t n) { time_t t = time(NULL); strftime(out, n, "%Y-%m-%d", localtime(&t)); }

/* returns 1 when the parents changed something */
static int read_rules(void)
{
    struct stat st;
    char l[400];
    if (stat(rules_file(), &st)) return 0;
    if (st.st_mtim.tv_sec == rules.stamp.tv_sec && st.st_mtim.tv_nsec == rules.stamp.tv_nsec) return 0;
    FILE *f = fopen(rules_file(), "r");
    if (!f) return 0;
    rules.stamp = st.st_mtim;
    rules.limit = 0; rules.until = 0; rules.night = -1; rules.sleep = rules.people = rules.home = 0; *rules.hide = 0;
    while (fgets(l, sizeof l, f)) {
        int h, m;
        l[strcspn(l, "\n")] = 0;
        if (!strncmp(l, "limit=", 6)) rules.limit = atoi(l + 6);
        else if (!strncmp(l, "until=", 6)) rules.until = atol(l + 6);
        else if (sscanf(l, "night=%d:%d", &h, &m) == 2) rules.night = h * 60 + m;
        else if (!strncmp(l, "people=", 7)) rules.people = atoi(l + 7);
        else if (!strncmp(l, "home=", 5)) rules.home = atoi(l + 5);
        else if (!strncmp(l, "sleep=", 6)) rules.sleep = atoi(l + 6);
        else if (!strncmp(l, "hide=", 5)) snprintf(rules.hide, sizeof rules.hide, "%.299s", l + 5);
    }
    fclose(f);
    return 1;
}

static void read_used(void)
{
    char d[12] = "";
    int n = 0;
    FILE *f = fopen(used_file(), "r");
    today(rules.day, sizeof rules.day);
    if (f) { if (fscanf(f, "%11s %d", d, &n) != 2) n = 0; fclose(f); }
    rules.used = strcmp(d, rules.day) ? 0 : n;
    rules.minute = SDL_GetTicks() + 60000;
}

/* counts the minutes the computer is on */
static char d_app[20];
static pid_t running;                                     /* the open program; Missioni and Ripasso become another one, so its name is asked each time */
static void count_time(void)
{
    char d[12], t[600];
    if (!SDL_TICKS_PASSED(SDL_GetTicks(), rules.minute)) return;
    if (running > 0) {
        snprintf(t, sizeof t, "/proc/%d/comm", (int)running);
        FILE *c = fopen(t, "r");
        if (c) { if (fscanf(c, "%19[a-z0-9-]", d_app) == 1) tempo_conta(d_app); fclose(c); }
    }
    rules.minute = SDL_GetTicks() + 60000;
    today(d, sizeof d);
    if (strcmp(d, rules.day)) { strcpy(rules.day, d); rules.used = 0; }
    if (screen != PHONE) rules.used++;
    snprintf(t, sizeof t, "%s.new", used_file());
    FILE *f = fopen(t, "w");
    if (!f) return;
    int ok = fprintf(f, "%s %d\n", rules.day, rules.used) > 0;
    if (!fclose(f) && ok) rename(t, used_file());
}

/* minutes left before it has to stop, 9999 = no rule; *evening says which rule it is */
static int time_left(int *evening)
{
    time_t now = time(NULL);
    struct tm *m = localtime(&now);
    int left = 9999, at = m->tm_hour * 60 + m->tm_min;
    *evening = 0;
    if (rules.limit > 0) left = rules.limit - rules.used;
    if (rules.night >= 0) {                                 /* from the evening until 6 in the morning */
        int n = at >= rules.night || at < 360 ? 0 : rules.night - at;
        if (n < left) { left = n; *evening = 1; }
    }
    if (rules.until > now && left < 9999) left = SDL_max(left, (int)((rules.until - now + 59) / 60));
    return SDL_max(left, 0);
}

/* ---------------------------------------------------------------- USB stick */
static const char *usb_tool(void) { const char *e = getenv("EEE_USB"); return e ? e : "/usr/local/lib/eee/eee-usb"; }

static unsigned blocks(void)
{
    unsigned h = 5381;
    DIR *d = opendir("/sys/block");
    struct dirent *e;
    while (d && (e = readdir(d))) {
        char p[300], v[32] = "";
        if (strncmp(e->d_name, "sd", 2)) continue;
        snprintf(p, sizeof p, "/sys/block/%s/size", e->d_name);
        FILE *f = fopen(p, "r");
        if (f) { if (!fgets(v, sizeof v, f)) *v = 0; fclose(f); }
        for (char *c = v; *c; c++) h = h * 33 + (unsigned char)*c;
        for (char *c = e->d_name; *c; c++) h = h * 33 + (unsigned char)*c;
    }
    if (d) closedir(d);
    return h;
}

/* returns 1 when the panel must be redrawn */
static int usb_poll(void)
{
    Uint32 now = SDL_GetTicks();
    if (copying) {
        int st;
        if (waitpid(copying, &st, WNOHANG) != copying) return 0;
        int c = WIFEXITED(st) ? WEXITSTATUS(st) : 4;
        copying = 0;
        if (c == 0) { usb_title = "Fatto!"; usb_text = "Ora puoi togliere la chiavetta."; for (int i = 0; i < nworks; i++) works[i].sel = 0; }
        else if (c == 2) { usb_title = "Chiavetta piena"; usb_text = "Prova con meno lavori."; }
        else if (c == 3) { usb_title = "Chiavetta tolta"; usb_text = "Rimettila e riprova."; }
        else { usb_title = "Non ci sono riuscito"; usb_text = "Prova con un'altra chiavetta."; }
        return 1;
    }
    if (!SDL_TICKS_PASSED(now, usb_next)) return 0;
    usb_next = now + 1000;
    unsigned s = blocks();
    if (s != usb_sig) { usb_sig = s; usb_checks = 4; }      /* the system needs a moment to read a new stick */
    if (!usb_checks) return 0;
    usb_checks--;
    char cmd[300], out[32] = "";
    snprintf(cmd, sizeof cmd, "%s status", usb_tool());
    FILE *f = popen(cmd, "r");
    if (f) { if (!fgets(out, sizeof out, f)) *out = 0; pclose(f); }
    int r = !strncmp(out, "ready", 5);
    if (r == usb_ready) return 0;
    usb_ready = r;
    if (r || !usb_title || strcmp(usb_title, "Fatto!")) usb_title = NULL;
    return 1;
}

static void start_copy(void)
{
    static char *argv[MAXFILE + 6];
    int n = 0;
    if (!getenv("EEE_USB")) { argv[n++] = "sudo"; argv[n++] = "-n"; }
    argv[n++] = (char *)usb_tool();
    argv[n++] = "copy";
    for (int i = 0; i < nworks; i++) if (works[i].sel) argv[n++] = works[i].name;
    argv[n] = NULL;
    copying = fork();
    if (!copying) { execvp(argv[0], argv); _exit(4); }
    if (copying < 0) copying = 0;
}

/* ---------------------------------------------------------------- drawing */
static void round_box(SDL_Rect q, int r, Uint32 c)
{
    disc(base, q.x + r, q.y + r, r, c); disc(base, q.x + q.w - r - 1, q.y + r, r, c);
    disc(base, q.x + r, q.y + q.h - r - 1, r, c); disc(base, q.x + q.w - r - 1, q.y + q.h - r - 1, r, c);
    Uint32 p = SDL_MapRGB(base->format, c >> 16, (c >> 8) & 255, c & 255);
    SDL_FillRect(base, &(SDL_Rect){q.x + r, q.y, q.w - 2 * r, q.h}, p);
    SDL_FillRect(base, &(SDL_Rect){q.x, q.y + r, q.w, q.h - 2 * r}, p);
}

static void put_button(int id, int x, int y)
{
    int f = nitems == focus;
    put(btn[id][f], base, x - 8, y - 8);
    add(K_BTN, id, (SDL_Rect){x, y, btn[id][0]->w - 16, btn[id][0]->h - 16});
}

/* is the charger in? */
static int plugged(void)
{
    const char *root = getenv("EEE_POWER") ? getenv("EEE_POWER") : "/sys/class/power_supply";
    int on = 0;
    DIR *d = opendir(root);
    struct dirent *e;
    while (d && (e = readdir(d))) {
        char p[600], v[32] = "";
        int bat = !strncmp(e->d_name, "BAT", 3);
        if (*e->d_name == '.') continue;
        snprintf(p, sizeof p, "%s/%s/%s", root, e->d_name, bat ? "status" : "online");
        FILE *f = fopen(p, "r");
        if (!f) continue;
        if (fgets(v, sizeof v, f)) on |= bat ? !strncmp(v, "Charging", 8) : *v == '1';
        fclose(f);
    }
    if (d) closedir(d);
    return on;
}

static void top_bar(const char *title, int x)
{
    char s[16];
    time_t t = time(NULL);
    struct tm *m = localtime(&t);
    clock_min = m->tm_min;
    text(f28, title, x, 14, WHITE, 0, 640 - x);
    snprintf(s, sizeof s, "%02d:%02d", m->tm_hour, m->tm_min);
    int right = 780, cap = -1, charging = plugged();
    const char *root = getenv("EEE_POWER") ? getenv("EEE_POWER") : "/sys/class/power_supply";
    DIR *d = opendir(root);
    struct dirent *e;
    while (d && (e = readdir(d))) {
        char p[600];
        if (strncmp(e->d_name, "BAT", 3)) continue;
        snprintf(p, sizeof p, "%s/%s/capacity", root, e->d_name);
        FILE *f = fopen(p, "r");
        if (f) { if (fscanf(f, "%d", &cap) != 1) cap = -1; fclose(f); }
    }
    if (d) closedir(d);
    if (cap >= 0) {
        cap = SDL_clamp(cap, 0, 100);
        put(battery, base, 746, 23);
        SDL_Rect r = {751, 28, SDL_max(2, 19 * cap / 100), 8};
        Uint32 c = charging ? SDL_MapRGB(base->format, 184, 240, 122) : cap < 15 ? SDL_MapRGB(base->format, 255, 122, 140) : SDL_MapRGB(base->format, 255, 255, 255);
        SDL_FillRect(base, &r, c);
        right = 734;
        if (charging) {                                     /* a small lightning beside the battery */
            static const char *BOLT[] = {"....###", "...###.", "...###.", "..###..", ".###...", ".######", "#######", "...###.", "..###..", "..###..", ".###...", ".##....", "##.....", "#......"};
            Uint32 y = SDL_MapRGB(base->format, 255, 212, 92);
            for (int r2 = 0; r2 < 14; r2++) for (int q = 0; q < 7; q++) if (BOLT[r2][q] == '#') SDL_FillRect(base, &(SDL_Rect){732 + q, 25 + r2, 1, 1}, y);
            right = 724;
        }
    }
    text(f20, s, right, 20, WHITE, 2, 0);
}

/* what a saved work is: the last 8 letters of the file, written by the app that made it. F: a film, C: a song, R: a rhythm, T: a song of Tastiera, P: a picture */
static char work_kind(const char *name)
{
    char p[1024], m[9] = "";
    snprintf(p, sizeof p, "%s/%s", workdir, name);
    FILE *f = fopen(p, "rb");
    if (!f || fseek(f, -8, SEEK_END) || fread(m, 1, 8, f) != 8) *m = 0;
    if (f) fclose(f);
    return !memcmp(m, "EEEFILM1", 8) ? 'F' : !memcmp(m, "EEECANZ1", 8) ? 'C' : !memcmp(m, "EEERITM1", 8) ? 'R' : !memcmp(m, "EEETAST1", 8) ? 'T' : 'P';
}
static void shrink(SDL_Surface *a, SDL_Surface *b)         /* the mean of the pixels under each new one, see-through ones count less */
{
    SDL_LockSurface(a); SDL_LockSurface(b);
    for (int y = 0; y < b->h; y++) for (int x = 0; x < b->w; x++) {
        unsigned n = 0, al = 0, c[3] = {0};
        for (int v = y * a->h / b->h; v < (y + 1) * a->h / b->h; v++) for (int u = x * a->w / b->w; u < (x + 1) * a->w / b->w; u++, n++) {
            Uint8 p[4];
            SDL_GetRGBA(((Uint32 *)((Uint8 *)a->pixels + v * a->pitch))[u], a->format, &p[0], &p[1], &p[2], &p[3]);
            al += p[3]; for (int i = 0; i < 3; i++) c[i] += p[i] * p[3];
        }
        ((Uint32 *)((Uint8 *)b->pixels + y * b->pitch))[x] = SDL_MapRGBA(b->format, (Uint8)(al ? c[0] / al : 0), (Uint8)(al ? c[1] / al : 0), (Uint8)(al ? c[2] / al : 0), (Uint8)(n ? al / n : 0));
    }
    SDL_UnlockSurface(a); SDL_UnlockSurface(b);
}

static void base_home(void)
{
    put(bg_home, base, 0, 0);
    for (int i = 0; i < NPL; i++) {
        int fresh = 0, w = 0, w2 = 0;
        for (int k = 0; k < napp[i]; k++) fresh |= apps[i][k].fresh;
        if (fresh) {
            TTF_SizeUTF8(f20, PNAME[i], &w, NULL); TTF_SizeUTF8(f16, "Nuovo!", &w2, NULL);
            text(f20, PNAME[i], PPOS[i].x - (w + 8 + w2) / 2, PPOS[i].y + 68, WHITE, 0, 0);
            text(f16, "Nuovo!", PPOS[i].x - (w + 8 + w2) / 2 + w + 8, PPOS[i].y + 71, YELLOW, 0, 0);
        } else text(f20, PNAME[i], PPOS[i].x, PPOS[i].y + 68, WHITE, 1, 0);
        add(K_PLANET, i, (SDL_Rect){PPOS[i].x - 64, PPOS[i].y - 64, 128, 158});
        spr[nspr++] = (Sprite){planet[i], PPOS[i].x, PPOS[i].y, 99, 0};
    }
    put_button(B_LAVORI, 20, 424);
    put_button(B_SPEGNI, 654, 424);
    int no, w;
    char daily[600];
    snprintf(daily, sizeof daily, "%s/missioni", dir);
    if (!access(daily, X_OK)) {                             /* three small missions a day and the sticker album */
        SDL_Rect r = {202, 424, 128, 44};
        if (nitems == focus) { round_box((SDL_Rect){r.x - 6, r.y - 6, r.w + 12, r.h + 12}, 27, 0xffd45c); round_box((SDL_Rect){r.x - 2, r.y - 2, r.w + 4, r.h + 4}, 23, 0x35104f); }
        round_box(r, 21, 0xffffff);
        text(f18, "Missioni", r.x + r.w / 2, 435, DARK, 1, 0);
        int gifts = premi_buste();
        if (gifts || sfida_new()) {                     /* envelopes to open, or a challenge from the parents */
            char q[8];
            snprintf(q, sizeof q, !gifts ? "!" : gifts > 9 ? "9+" : "%d", gifts);
            disc(base, r.x + r.w - 8, r.y + 1, 13, 0x35104f); disc(base, r.x + r.w - 8, r.y + 1, 11, 0xff7a8c);
            text(f15, q, r.x + r.w - 8, r.y - 8, DARK, 1, 0);
        }
        add(K_DAILY, 0, r);
    }
    App *l = find_last(&no);
    if (l) {                                                /* comes after the others: their numbers are used in go() and key() */
        char q[90];
        snprintf(q, sizeof q, "Torna a %s", l->name);
        TTF_SizeUTF8(f18, q, &w, NULL);
        w = SDL_min(w, 224) + 70;
        SDL_Rect r = {(access(daily, X_OK) ? 423 : 492) - w / 2, 424, w, 44}, to = {r.x + 8, 426, 40, 40};
        if (nitems == focus) { round_box((SDL_Rect){r.x - 6, r.y - 6, r.w + 12, r.h + 12}, 27, 0xffffff); round_box((SDL_Rect){r.x - 2, r.y - 2, r.w + 4, r.h + 4}, 23, 0x35104f); }
        round_box(r, 21, 0xffd45c);
        if (l->pic) { SDL_SetSurfaceAlphaMod(l->pic, 255); if (!l->small && (l->small = SDL_CreateRGBSurfaceWithFormat(0, 40, 40, 32, l->pic->format->format))) shrink(l->pic, l->small); if (l->small) SDL_BlitSurface(l->small, NULL, base, &to); }
        text(f18, q, r.x + 54, 435, DARK, 0, 224);
        add(K_LAST, no, r);
    }
    if (!rules.people || !rules.home) {                     /* the parents have not finished: easy to find again */
        SDL_Rect r = {376, 14, 250, 36};
        if (nitems == focus) { round_box((SDL_Rect){r.x - 5, r.y - 5, r.w + 10, r.h + 10}, 22, 0xffd45c); round_box((SDL_Rect){r.x - 2, r.y - 2, r.w + 4, r.h + 4}, 19, 0x35104f); }
        round_box(r, 17, 0xffffff);
        text(f16, rules.people ? "Genitori: manca il Wi-Fi" : "Genitori: iniziate da qui", r.x + r.w / 2, r.y + 8, DARK, 1, 0);
        add(K_GUIDE, 4, r);
    }
    top_bar("Scegli un pianeta", 76);
}

/* Mercato: a market stall that stands on the planet */
static void put_stall(SDL_Surface *to, const App *a, int lit)
{
    static SDL_Surface *p[2];
    if (!p[lit]) p[lit] = pic(lit ? "stall_mercato_f" : "stall_mercato", 0);
    if (!p[lit]) return;
    SDL_SetSurfaceAlphaMod(p[lit], a->ready ? 255 : 105);
    put(p[lit], to, 290, 254);
}
static void base_planet(void)
{
    char s[64];
    int n = moons(cur);
    put(bg_sky, base, 0, 0);
    put(ground[cur], base, 0, 230);
    for (int i = 0; i + 1 < n; i++) {                       /* dotted path between the moons */
        SDL_Point a = MPOS[n - 1][i], b = MPOS[n - 1][i + 1];
        double len = hypot(b.x - a.x, b.y - a.y);
        for (double q = 74; q < len - 74; q += 13) disc(base, (int)(a.x + (b.x - a.x) * q / len), (int)(a.y + (b.y - a.y) * q / len), 1, 0xe9d8ff);
    }
    for (int i = 0; i < n; i++) {
        SDL_Point p = MPOS[n - 1][i];
        App *a = &apps[cur][i];
        SDL_Rect clear = {p.x - 76, p.y + 66, 152, 46};     /* no stars behind the words or a dim moon */
        SDL_FillRect(base, &clear, SDL_MapRGB(base->format, 53, 16, 79));
        disc(base, p.x, p.y, 64, 0x35104f);
        text(f20, a->name, p.x, p.y + 68, a->ready ? WHITE : LILAC, 1, 0);
        if (!a->ready) text(f15, "in arrivo", p.x, p.y + 92, LILAC, 1, 0);
        else if (a->fresh) text(f16, "Nuovo!", p.x, p.y + 91, YELLOW, 1, 0);
        add(K_APP, i, (SDL_Rect){p.x - 64, p.y - 64, 128, 158});
        spr[nspr++] = (Sprite){a->pic, p.x, p.y, 99, !a->ready};
    }
    if (n < napp[cur]) {
        App *a = &apps[cur][n];
        put_stall(base, a, nitems == focus);
        if (a->fresh) { round_box((SDL_Rect){362, 402, 76, 26}, 13, 0x35104f); text(f16, "Nuovo!", 400, 405, YELLOW, 1, 0); }
        add(K_APP, n, (SDL_Rect){300, 262, 200, 136});
        n++;
    }
    if (!n) {
        text(f28, "Questo pianeta riposa", W / 2, 118, WHITE, 1, 0);
        text(f18, "Ora i suoi programmi sono nascosti.", W / 2, 164, LILAC, 1, 0);
        text(f18, "Prova un altro pianeta!", W / 2, 192, LILAC, 1, 0);
    }
    put_button(B_HOME, 20, 10);
    if (focus >= 0 && focus < n && *apps[cur][focus].what && apps[cur][focus].ready) {        /* what one does there */
        int w;
        TTF_SizeUTF8(f16, apps[cur][focus].what, &w, NULL);
        round_box((SDL_Rect){W / 2 - w / 2 - 18, 432, w + 36, 36}, 17, 0x35104f);
        text(f16, apps[cur][focus].what, W / 2, 440, WHITE, 1, 0);
    }
    snprintf(s, sizeof s, "Pianeta %s", PNAME[cur]);
    top_bar(s, 200);
}

static void go(int s);
static void press(int i);
static int at(int x, int y);
#include "lavori.h"

/* one work on the whole screen: pictures here, films and music in the app that plays them */
static int view;                                /* its place among the works that are shown */
static int next_picture(int i, int step)       /* from this place on, or -1 */
{
    while (i >= 0 && i < nshown && work_kind(works[shown[i]].name) != 'P') i += step;
    return i >= 0 && i < nshown ? i : -1;
}
static void base_view(void)
{
    static SDL_Surface *big;
    static char was[600];
    char p[1024], id[600];
    struct stat st = {0};
    Work *w = &works[shown[view]];
    snprintf(p, sizeof p, "%s/%s", workdir, w->name);
    stat(p, &st);
    snprintf(id, sizeof id, "%s %ld", w->name, (long)st.st_mtime);
    if (strcmp(id, was)) {
        SDL_Surface *s = IMG_Load(p), *c = s ? SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ARGB8888, 0) : NULL;
        SDL_FreeSurface(s); SDL_FreeSurface(big); big = NULL;
        snprintf(was, sizeof was, "%s", id);
        if (c) {
            double k = SDL_min((double)W / c->w, (double)H / c->h);
            if (k > 1.001 && (big = SDL_CreateRGBSurfaceWithFormat(0, SDL_max(1, (int)(c->w * k)), SDL_max(1, (int)(c->h * k)), 32, SDL_PIXELFORMAT_ARGB8888))) { SDL_SoftStretchLinear(c, NULL, big, NULL); SDL_FreeSurface(c); }
            else big = c;
        }
    }
    SDL_FillRect(base, NULL, SDL_MapRGB(base->format, 241, 232, 251));
    if (big) shrink_to(big, (SDL_Rect){0, 0, W, H});
    else text(f28, "Non riesco ad aprire questo lavoro", W / 2, 220, DARK, 1, 0);
    put_button(B_HOME, 20, 10);
    for (int i = 0; i < 2; i++) {
        if (next_picture(i ? view + 1 : view - 1, i ? 1 : -1) < 0) continue;
        SDL_Rect r = {i ? 744 : 12, 218, 44, 44};
        disc(base, r.x + 22, 240, nitems == focus ? 26 : 23, 0x35104f); disc(base, r.x + 22, 240, 21, nitems == focus ? 0xffd45c : 0xffffff);
        for (int k = 0; k <= 14; k++) disc(base, r.x + (i ? 26 - abs(k - 7) : 18 + abs(k - 7)), 233 + k, 2, 0x35104f);
        add(K_VIEW, i, r);
    }
    char s[300];
    int tw;
    work_title(w->name, s, sizeof s);
    TTF_SizeUTF8(f18, s, &tw, NULL); tw = SDL_min(tw, 400);
    round_box((SDL_Rect){W / 2 - tw / 2 - 18, 438, tw + 36, 34}, 16, 0x35104f);
    text(f18, s, W / 2, 444, WHITE, 1, 400);
}
static void open_work(int i, int step)          /* step: from the arrows, only pictures one after the other */
{
    if (!step) { int k = 0; while (k < nshown && shown[k] != i) k++; i = k; }       /* from the page: the work itself; from the arrows: the next place */
    if (step) i = next_picture(i, step);
    if (i < 0 || i >= nshown) return;
    const char *name = works[shown[i]].name;
    char k = step ? 'P' : work_kind(name);
    if (k == 'P') { view = i; screen = VIEW; if (!step) focus = 0; return; }
    char c[1400], *o = c + snprintf(c, 600, "%s/%s '", dir, k == 'F' ? "cartoni" : k == 'C' ? "canzoni" : k == 'T' ? "tastiera" : "ritmi");
    for (const char *s = name; *s && o < c + sizeof c - 8; s++) if (*s == '\'') { memcpy(o, "'\\''", 4); o += 4; } else *o++ = *s;
    *o++ = '\''; *o = 0;
    toast_end = 0;
    run(c, NULL);
    if (toast_end) say("Non riesco ad aprire questo lavoro");
}

/* whole pixels for every dot, so any phone can read it */
static void draw_qr(const char *data, int cx, int cy, int size)
{
    QRcode *q = QRcode_encodeString8bit(data, 0, QR_ECLEVEL_M);
    if (!q) return;
    int c = size / q->width, x0 = cx - q->width * c / 2, y0 = cy - q->width * c / 2;
    for (int i = 0; i < q->width * q->width; i++)
        if (q->data[i] & 1) SDL_FillRect(base, &(SDL_Rect){x0 + i % q->width * c, y0 + i / q->width * c, c, c}, SDL_MapRGB(base->format, 53, 16, 79));
    QRcode_free(q);
}

static void code_card(int x, const char *n, const char *title, const char *data, const char *a, const char *b)
{
    round_box((SDL_Rect){x, 72, 368, 328}, 20, 0xffffff);
    if (n) { disc(base, x + 37, 107, 19, 0xffd45c); text(f20, n, x + 37, 95, DARK, 1, 0); }
    text(f20, title, n ? x + 68 : x + 184, 95, DARK, n ? 0 : 1, 280);
    draw_qr(data, x + 184, 236, 210);
    text(f16, a, x + 184, 346, DARK, 1, 340);
    text(f18, b, x + 184, 367, DARK, 1, 340);
}

static void why(int y)                          /* what the phone is good for: the first thing to read */
{
    static const char *W3[] = {"scelgono tempo, orari e giochi", "vedono e salvano i lavori", "ricevono gli aggiornamenti"};
    text(f20, "Con il telefono i genitori", 424, y, WHITE, 0, 350);
    for (int i = 0; i < 3; i++) { disc(base, 432, y + 41 + i * 26, 4, 0xffd45c); text(f18, W3[i], 446, y + 29 + i * 26, WHITE, 0, 330); }
}
/* the very first start, and after "as new": who this is for, then the parents' phone. Seen once (~/.benvenuto) */
static int guide_page;
static const char *welcome_file(void) { static char p[600]; p_path(p, sizeof p, ".benvenuto"); return p; }
static void guide_button(int id, SDL_Rect r, const char *s, Uint32 c, Uint32 ringc)
{
    if (nitems == focus) { round_box((SDL_Rect){r.x - 6, r.y - 6, r.w + 12, r.h + 12}, 31, ringc); round_box((SDL_Rect){r.x - 2, r.y - 2, r.w + 4, r.h + 4}, 27, 0x35104f); }
    round_box(r, 25, c);
    text(f20, s, r.x + r.w / 2, r.y + 14, DARK, 1, 0);
    add(K_GUIDE, id, r);
}
/* the first time: one step after the other, each one says why, and the ones that worked have a tick */
static int setup;                               /* the parents are doing it for the first time */
static void steps_bar(int n)
{
    for (int i = 1; i < 5; i++) {
        int x = 440 + (i - 1) * 74;
        if (i > 1) SDL_FillRect(base, &(SDL_Rect){x - 56, 92, 38, 4}, SDL_MapRGB(base->format, i <= n ? 184 : 107, i <= n ? 240 : 63, i <= n ? 122 : 142));
        disc(base, x, 94, 17, i < n ? 0xb8f07a : i == n ? 0xffd45c : 0x6b3f8e);
        if (i < n) for (int k = 0; k < 14; k++) disc(base, k < 5 ? x - 8 + k : x - 4 + k - 5, k < 5 ? 94 + k : 98 - (k - 5), 2, 0x35104f);
        else { char d[4]; snprintf(d, sizeof d, "%d", i); text(f20, d, x, 82, i == n ? DARK : WHITE, 1, 0); }
    }
}
#include "rete.h"
static int setup_step(void)
{
    int home = !strcmp(ph.kind, "home");
    if (home && (!rules.people || rete.by_hand)) return rules.people ? 8 : ph.seen ? 7 : 6;      /* the Wi-Fi was chosen here, so it came first */
    return home ? (ph.seen ? 5 : 4) : rules.people ? 3 : ph.seen ? 2 : 1;
}
static void setup_text(void)
{
    static const char *T[9][8] = {{"Riproviamo il Wi-Fi", "Inquadra di nuovo il codice. Poi,", "sul telefono, scegli la rete di", "casa e riscrivi la password.", "Le maiuscole contano. Di solito", "la password è scritta sotto il", "modem di casa.", 0},
        {"Apri la pagina", "Apri la fotocamera del telefono", "e inquadra il codice. Poi tocca", "Collega (o Connetti).", "Perché? Il telefono si collega a", "questo computer. Aspetta: la", "pagina si apre da sola.", 0},
        {"Crea il tuo profilo", "La pagina è aperta! Ora, sul", "telefono, scrivi il tuo nome e", "scegli un codice di 6 numeri.", "Perché? Così le impostazioni", "sono solo per i genitori.", "Non dirlo ai bambini.", 0},
        {"Wi-Fi di casa", "Il profilo è pronto! Ora, sul", "telefono, tocca Scegli la rete di", "casa e scrivi la sua password.", "Perché? Così il computer resta", "collegato al telefono e riceve", "gli aggiornamenti.", 0},
        {"Il telefono a casa", "Il Wi-Fi funziona! Collega anche", "il telefono a questa rete, poi", "inquadra il codice nuovo.", "Perché? D’ora in poi si parlano", "dal Wi-Fi di casa. Metti anche", "l’icona, te lo chiede la pagina.", 0},
        {"Fatto!", "Tutto funziona. Per cambiare", "tempo, orari e giochi apri la", "pagina sul telefono.", "Il computer cerca gli", "aggiornamenti da solo,", "una volta al giorno.", 0},
        {"Apri la pagina", "Il Wi-Fi funziona! Collega il", "telefono alla stessa rete, poi", "inquadra il codice.", "Perché? Le impostazioni sono", "solo sul telefono dei genitori.", "Serve la fotocamera.", 0},
        {"Crea il tuo profilo", "La pagina è aperta! Ora, sul", "telefono, scrivi il tuo nome e", "scegli un codice di 6 numeri.", "Perché? Così le impostazioni", "sono solo per i genitori.", "Non dirlo ai bambini.", 0},
        {"Metti l’icona", "Il profilo è pronto! Ora, sul", "telefono, tocca Fammi vedere", "come e segui i passi.", "Perché? La prossima volta tocchi", "l’icona e scrivi solo il codice.", "D’ora in poi si fa tutto da lì.", 0}};
    int n = setup_step();
    int t = n == 3 && *ph.v[3] ? 0 : n;         /* it went wrong and the phone has lost the page: how to try again */
    steps_bar(n > 5 ? n - 4 : n);
    text(f28, T[t][0], 424, 124, WHITE, 0, 360);
    for (int i = 0; i < 3; i++) { text(f20, T[t][1 + i], 424, 168 + i * 27, WHITE, 0, 366); text(f18, T[t][4 + i], 424, 264 + i * 24, LILAC, 0, 366); }
    if (n == 4 || n == 6) { text(f18, "Rete:", 424, 344, WHITE, 0, 0); text(f20, ph.v[0], 478, 343, YELLOW, 0, 300); }
    if (n == 1 || !t) { text(f16, "Non si apre? Scrivi nel browser:", 424, 350, YELLOW, 0, 350); text(f20, ph.v[2], 424, 371, WHITE, 0, 350); }
}
static void step(int n, int y, const char *s)
{
    char d[4];
    snprintf(d, sizeof d, "%d", n);
    disc(base, 436, y + 11, 12, 0xffd45c); text(f16, d, 436, y + 1, DARK, 1, 0);
    text(f18, s, 456, y, WHITE, 0, 322);
}
static void base_guide(void)
{
    put(guide_page ? bg_plain : bg_sky, base, 0, 0);
    if (guide_page == 0) {
        for (int i = 0; i < NPL; i++) if (planet[i]) { SDL_SetSurfaceAlphaMod(planet[i], 255); put(planet[i], base, 4 + i * 96, i % 2 ? 88 : 24); }
        text(f28, "Benvenuto nello Spazio!", W / 2, 210, WHITE, 1, 0);
        text(f20, "Otto pianeti pieni di giochi, disegni e scoperte.", W / 2, 258, WHITE, 1, 0);
        text(f18, "Se non sai come fare, clicca il punto di domanda giallo.", W / 2, 294, LILAC, 1, 0);
        guide_button(1, (SDL_Rect){280, 372, 240, 54}, rules.people && rules.home ? "Comincia" : "Avanti", 0xffd45c, 0xffffff);
    } else if (guide_page == 1) {
        static const char *L[] = {"Tempo al giorno, orari e giochi da mostrare", "Lavori da vedere, scaricare o cancellare", "Aggiornamenti con giochi e correzioni nuove"};
        text(f28, "Per i genitori: il telefono", W / 2, 66, WHITE, 1, 0);
        text(f20, "Le impostazioni sono solo lì. Qui non ci sono.", W / 2, 116, YELLOW, 1, 0);
        for (int i = 0; i < 3; i++) { disc(base, 190, 185 + i * 42, 6, 0xffd45c); text(f20, L[i], 208, 172 + i * 42, WHITE, 0, 560); }
        text(f18, "Entrano solo i genitori, con un codice segreto.", W / 2, 312, LILAC, 1, 0);
        guide_button(1, (SDL_Rect){280, 372, 240, 54}, "Avanti", 0xffd45c, 0xffffff);
    } else {
        static const char *L[] = {"Scegliete qui il Wi-Fi di casa", "Inquadrate un codice con la fotocamera del telefono", "Create il vostro profilo con un codice segreto", "Mettete l’icona sul telefono"};
        text(f28, "Si fa una volta sola, passo per passo", W / 2, 58, WHITE, 1, 0);
        for (int i = 0; i < 4; i++) { char d[4]; snprintf(d, sizeof d, "%d", i + 1); disc(base, 140, 128 + i * 40, 15, 0xffd45c); text(f20, d, 140, 116 + i * 40, DARK, 1, 0); text(f20, L[i], 170, 116 + i * 40, WHITE, 0, 600); }
        text(f18, "Tenete pronti il telefono e la password del Wi-Fi di casa:", W / 2, 290, YELLOW, 1, 0);
        text(f18, "di solito è scritta su un’etichetta sotto il modem.", W / 2, 314, YELLOW, 1, 0);
        guide_button(2, (SDL_Rect){150, 372, 280, 54}, "Cominciamo", 0xffd45c, 0xffffff);
        guide_button(3, (SDL_Rect){450, 372, 200, 54}, "Più tardi", 0xffffff, 0xffd45c);
        text(f16, "Più tardi: il pulsante \"Genitori\" resta in alto nella prima pagina.", W / 2, 442, LILAC, 1, 0);
    }
    top_bar("", 20);
}
static void base_phone(void)
{
    char wifi[500];
    int off = !strcmp(ph.kind, "restart"), own = !strcmp(ph.kind, "own");
    put(bg_plain, base, 0, 0);
    if (own) put_button(B_SPEGNIRETE, 20, 10);              /* leaving this screen turns our own network off */
    else if (!off && strcmp(ph.kind, "nets")) put_button(B_HOME, 20, 10);              /* the home Wi-Fi stays on */
    if (own) {
        snprintf(wifi, sizeof wifi, "WIFI:T:WPA;S:%s;P:%s;;", ph.v[0], ph.v[1]);
        code_card(24, NULL, "Inquadra con il telefono", wifi, "Rete EeeKids, password", ph.v[1]);
        if (setup) setup_text(); else {
        why(80);
        text(f20, "Come si fa", 424, 208, YELLOW, 0, 350);
        step(1, 240, "Apri la fotocamera e inquadra"); step(2, 272, "Tocca Collega (o Connetti)"); step(3, 304, "Crea il tuo codice segreto"); step(4, 336, "Scegli il Wi-Fi di casa");
        text(f16, "Non si apre? Scrivi nel browser:", 424, 374, LILAC, 0, 350);
        text(f20, ph.v[2], 424, 395, WHITE, 0, 350);
        }
        text(setup ? f18 : f16, *ph.v[3] ? ph.v[3] : ph.seen ? "Telefono collegato!" : "", 24, 428, *ph.v[3] ? YELLOW : WHITE, 0, 540);
    } else if (!strcmp(ph.kind, "home")) {
        code_card(24, NULL, "Apri la pagina", ph.v[1], "Oppure scrivi nel browser", ph.v[2]);
        if (setup) {
            setup_text();
            int n = setup_step(), ok = n == 5 || n == 8;
            guide_button(ok ? 3 : 5, (SDL_Rect){424, 386, rules.people ? 340 : 166, 54}, ok ? "Comincia a giocare" : "Finisco dopo", ok ? 0xffd45c : 0xffffff, ok ? 0xffffff : 0xffd45c);
            if (!rules.people) rete_button(R_CHANGE, (SDL_Rect){606, 386, 166, 54}, "Cambia Wi-Fi", 0xffffff);
        } else {
        why(80);
        text(f20, "Come si fa", 424, 200, YELLOW, 0, 350);
        step(1, 230, "Collega il telefono al Wi-Fi"); text(f18, ph.v[0], 456, 253, YELLOW, 0, 320);
        step(2, 282, "Inquadra con la fotocamera"); step(3, 312, "Scrivi il tuo codice");
        text(f16, "Non funziona?", 424, 356, LILAC, 0, 350);
        put_button(B_RETE, 424, 382);
        }
        if (ph.seen && !setup) text(f16, "Telefono collegato!", 24, 428, WHITE, 0, 540);
    } else if (!strcmp(ph.kind, "nets")) {
        if (rete.part) rete_write(); else rete_list();
        put_button(B_HOME, 20, 10);
    } else if (off) {
        text(f28, *ph.v[0] ? "Cancello i lavori e i progressi" : "Installo l'aggiornamento", W / 2, 200, WHITE, 1, 760);
        text(f18, "Il computer si riavvia da solo. Non spegnerlo!", W / 2, 246, LILAC, 1, 0);
    } else {
        int bad = !strcmp(ph.kind, "error");
        text(f28, bad ? ph.v[0] : *ph.v[0] ? ph.v[0] : "Un momento...", W / 2, 200, WHITE, 1, 760);
        text(f18, bad ? "Prova a spegnere e riaccendere il computer." : "Ci vuole meno di un minuto.", W / 2, 246, LILAC, 1, 0);
    }
    top_bar(off ? *ph.v[0] ? "Tutto come nuovo" : "Aggiornamento" : !strcmp(ph.kind, "nets") ? "Wi-Fi" : setup ? "Il telefono" : "Collega un telefono", off ? 20 : own ? 270 : 200);
}

static void draw_sprites(int all)
{
    static const double PHASE[NPL] = {0, 1.9, 3.7, 5.2, 2.8, 4.4, 1.1, 3.1};
    SDL_Rect up[NPL];
    int n = 0;
    double t = SDL_GetTicks() / 1000.0;
    for (int i = 0; i < nspr; i++) {
        Sprite *s = &spr[i];
        int y = asking ? 0 : (int)lround(3 * sin(t * 1.5 + PHASE[i]));
        if (!all && y == s->y) continue;
        s->y = y;
        SDL_Rect r = {s->cx - 68, s->cy - 71, 136, 142}, d = r;
        SDL_BlitSurface(base, &r, scr, &d);
        if (s->pic) {
            SDL_SetSurfaceAlphaMod(s->pic, s->dim ? 105 : 255);
            put(s->pic, scr, s->cx - 60, s->cy - 60 + y);
        }
        if (!asking && i == focus) put(ring, scr, s->cx - 68, s->cy - 68 + y);
        up[n++] = (SDL_Rect){SDL_max(0, r.x), r.y, r.w, r.h};
    }
    if (!all && n) SDL_UpdateWindowSurfaceRects(win, up, n);
}

static void draw_dialog(void)
{
    SDL_Surface *b = base;
    base = scr;                 /* the dialog goes straight on the window */
    put(dialog, scr, 170, 125);
    text(f20, "Vuoi spegnere il computer?", W / 2, 166, WHITE, 1, 0);
    text(f16, "I lavori salvati restano al sicuro.", W / 2, 200, LILAC, 1, 0);
    nitems = 0;
    put_button(B_SI, 210, 266);
    put_button(B_NO, 420, 266);
    base = b;
}

static int busy;                                /* flying, opening, switching off: no "?" */
/* the first time with the phone: the "?" is about the step on the screen */
static void help_setup(int n)
{
    static char addr[200];
    int retry = n == 3 && *ph.v[3], home = !strcmp(ph.kind, "home");
    const SDL_Rect code = {24, 72, 368, 328}, words = {418, 74, 362, 266};
    #define ON(r, t) aiuto_area(r.x, r.y, r.w, r.h, t)
    snprintf(addr, sizeof addr, "Se ancora non si apre:\n1. Apri Chrome o Safari.\n2. In alto, dove si scrivono gli indirizzi, scrivi %s e tocca Vai.\n3. Se non va, inquadra di nuovo il codice.", home ? "l’indirizzo che vedi sotto il codice" : *ph.v[2] ? ph.v[2] : "10.7.7.1");
    if (n == 1) {
        aiuto_say("Passo 1: apri la pagina.\nChe cosa succede: questo computer ha acceso una piccola rete Wi-Fi, che si chiama EeeKids. Il codice collega il telefono a questa rete. Non usa Internet.");
        ON(code, "1. Apri la fotocamera del telefono.\n2. Inquadra questo codice.\n3. Tocca la scritta che compare.\n4. Tocca Collega o Connetti.\n5. Aspetta: la pagina si apre da sola.");
    } else if (n == 2) {
        aiuto_say("Passo 2: crea il tuo profilo.\nChe cosa succede: il telefono è collegato e la pagina è aperta. Il profilo serve perché solo i genitori possano cambiare le impostazioni.");
        ON(words, "Sul telefono:\n1. Scrivi il tuo nome.\n2. Scegli un codice di 6 numeri che ricordi bene.\n3. Scrivilo un’altra volta e conferma.\nQui il numero 2 diventa una spunta verde.");
    } else if (retry) {
        aiuto_say("Passo 3: riproviamo il Wi-Fi.\nChe cosa succede: il computer non è riuscito a entrare nella rete di casa. Il tuo profilo è salvo: si rifà solo questo passo.");
        ON(code, "1. Inquadra di nuovo questo codice.\n2. Sulla pagina, tocca Scegli la rete di casa.\n3. Scegli la tua rete.\n4. Accendi Mostra la password e riscrivila con calma.");
    } else if (n == 3) {
        aiuto_say("Passo 3: il Wi-Fi di casa.\nChe cosa succede: il profilo è pronto. Ora il computer deve entrare nel Wi-Fi di casa, per ricevere gli aggiornamenti.");
        ON(words, "Sul telefono:\n1. Tocca Scegli la rete di casa.\n2. Tocca il nome della tua rete.\n3. Scrivi la password: di solito è sotto il modem.\n4. Tocca Collega e guarda qui: ci vuole circa mezzo minuto.");
        ON(words, "La tua rete non c’è nell’elenco? Il computer vede solo le reti a 2,4 GHz, non quelle a 5 GHz. Avvicinalo al modem e riprova.");
    } else if (n == 6) {
        aiuto_say("Passo 2: apri la pagina.\nChe cosa succede: il computer è nel Wi-Fi di casa. Ora anche il telefono deve usare la stessa rete, perché si parlano da lì.");
        ON(code, "1. Nelle impostazioni del telefono, scegli il Wi-Fi di casa.\n2. Apri la fotocamera e inquadra questo codice.\n3. Tocca la scritta che compare: si apre la pagina.");
        aiuto_say("Se la pagina non si apre:\n1. Controlla che il telefono sia nello stesso Wi-Fi, non in una rete per gli ospiti.\n2. Spegni per un momento i dati mobili.\n3. Inquadra di nuovo il codice.");
        aiuto_item(K_WIFI, R_CHANGE, "Hai scelto la rete sbagliata? Da qui torni all’elenco.");
    } else if (n == 7) {
        aiuto_say("Passo 3: crea il tuo profilo.\nChe cosa succede: la pagina è aperta sul telefono. Il profilo serve perché solo i genitori possano cambiare le impostazioni.");
        ON(words, "Sul telefono:\n1. Scrivi il tuo nome.\n2. Scegli un codice di 6 numeri che ricordi bene.\n3. Scrivilo un’altra volta e conferma.");
        aiuto_say("Se la pagina si è chiusa, inquadra di nuovo il codice con la fotocamera.");
    } else if (n == 8) {
        aiuto_say("Passo 4: metti l’icona.\nChe cosa succede: il profilo è pronto. L’icona apre la pagina con un tocco, senza inquadrare niente.");
        ON(words, "Sul telefono:\n1. Tocca Fammi vedere come.\n2. Segui i passi per il tuo telefono.\n3. Qui clicca Comincia a giocare.");
        aiuto_say("Da ora le impostazioni sono solo sul telefono, anche per cambiare il Wi-Fi.\nPer collegare un altro telefono: dalla prima pagina apri I miei lavori, poi Collega un telefono.");
    } else if (n == 4) {
        aiuto_say("Passo 4: il telefono a casa.\nChe cosa succede: il computer è nel Wi-Fi di casa e la rete EeeKids si è spenta. Ora il telefono deve usare lo stesso Wi-Fi.");
        ON(code, "1. Nelle impostazioni del telefono, scegli il Wi-Fi di casa.\n2. Inquadra questo codice nuovo.\n3. Tocca la scritta che compare.\n4. Sulla pagina, segui come mettere l’icona.");
        aiuto_say("Se la pagina non si apre:\n1. Controlla che il telefono sia nello stesso Wi-Fi di casa, non in una rete per gli ospiti.\n2. Spegni per un momento i dati mobili.\n3. Inquadra di nuovo il codice.");
    } else {
        aiuto_say("Fatto! Il computer e il telefono si parlano dal Wi-Fi di casa.\nPer le impostazioni, tocca l’icona sul telefono e scrivi il tuo codice.");
        aiuto_say("Per collegare un altro telefono: dalla prima pagina apri I miei lavori, poi Collega un telefono.");
    }
    if (n < 4) {
        aiuto_say(n == 1 || retry ? "Se la pagina non si apre da sola:\n1. Il telefono dice che non c’è Internet? È normale: resta collegato.\n2. Su Android, tocca l’avviso Accedi alla rete.\n3. Spegni per un momento i dati mobili." : "Se la pagina si è chiusa:\n1. Controlla che il telefono sia nella rete EeeKids. Se dice che non c’è Internet, è normale: resta collegato.\n2. Spegni per un momento i dati mobili.\n3. Inquadra di nuovo il codice.");
    }
    if (n < 5 || n == 6) aiuto_say(addr);
    if (n < 4) aiuto_item(K_BTN, B_SPEGNIRETE, "Vuoi finire dopo? Esci da qui. Nella prima pagina, in alto, trovi il pulsante dei genitori per riprendere.");
    #undef ON
}
static void help_tips(void)
{
    aiuto_quiet = screen == PHONE ? 300000 : 60000;        /* time to do it on the phone while reading */
    static char title[60];
    if (screen == PLANET) snprintf(title, sizeof title, "Pianeta %s", PNAME[cur]); else snprintf(title, sizeof title, "%s", screen == WORKS || screen == VIEW ? "I miei lavori" : screen == PHONE ? !strcmp(ph.kind, "nets") ? "Il Wi-Fi di casa" : "Il telefono" : "Spazio");
    aiuto_title = title;
    aiuto_x = screen == HOME ? 20 : screen == PHONE && !strcmp(ph.kind, "own") ? 216 : 146;
    if (busy || asking) return;
    if (screen == HOME) {
        aiuto_first("");
        aiuto_say("Da qui parte tutto. Ogni pianeta raccoglie i giochi su un argomento.");
        aiuto_area(170, 102, 236, 170, "Clicca un pianeta per scoprire che cosa contiene. La scritta \"Nuovo!\" dice che c’è un programma che non hai ancora provato.");
        aiuto_item(K_LAST, -1, "Con un clic torni all’ultimo programma che hai usato.");
        aiuto_item(K_DAILY, -1, "Tre missioni al giorno, facoltative: ognuna ti regala un adesivo per l’album.");
        aiuto_item(K_BTN, B_LAVORI, "Qui ritrovi tutto quello che hai salvato: disegni, case, film, canzoni…");
        aiuto_item(K_BTN, B_SPEGNI, "Quando hai finito, vieni qui. Per una pausa lascia che il computer si addormenti; per spegnerlo tieni premuto il pulsante rosso.");
        aiuto_item(K_GUIDE, 4, "Per i genitori: qui finite di collegare il telefono e il Wi-Fi di casa.");
        aiuto_key("Clic", "apre quello che indichi"); aiuto_key("Frecce", "scelgono un pianeta o un pulsante"); aiuto_key("Invio", "apre quello scelto"); aiuto_key("Tasto di accensione", "mette in pausa il computer"); aiuto_key("Esc", "in ogni pagina, torna indietro");
    } else if (screen == PLANET) {
        aiuto_first("pianeta");
        aiuto_say("Ogni luna è un gioco. Clicca per aprirlo: la prima volta ti spiega da solo come funziona.");
        if (moons(cur) < napp[cur]) aiuto_area(296, 260, 208, 140, "Anche questa bancarella si apre: è Mercato, con la matematica di tutti i giorni.");
        aiuto_key("Clic", "apre il gioco"); aiuto_key("Frecce", "scelgono un gioco"); aiuto_key("Invio", "apre il gioco scelto"); aiuto_key("Esc", "torna ai pianeti");
        if (napp[cur]) aiuto_area(220, 428, 360, 44, "Porta il mouse su una luna: qui leggi che cosa si fa.");
        aiuto_item(K_BTN, B_HOME, "Torna agli altri pianeti.");
    } else if (screen == WORKS) {
        lav_help();
    } else if (screen == VIEW) {
        aiuto_say("Il tuo lavoro a schermo intero.");
        aiuto_item(K_VIEW, -1, "Da qui passi agli altri disegni e alle altre immagini.");
        aiuto_key("Frecce", "l’immagine prima o dopo"); aiuto_key("Esc", "torna ai lavori");
    } else if (screen == PHONE && !strcmp(ph.kind, "nets")) {
        rete_help();
    } else if (screen == PHONE && setup && (!strcmp(ph.kind, "own") || !strcmp(ph.kind, "home"))) {
        help_setup(setup_step());
    } else if (screen == PHONE && (!strcmp(ph.kind, "own") || !strcmp(ph.kind, "home"))) {
        aiuto_say("Questa pagina è per i genitori. Le impostazioni sono solo sul telefono: tempo, orari, giochi, lavori e aggiornamenti. Si entra con un codice segreto.");
        aiuto_area(24, 72, 368, 328, "Aprite la fotocamera del telefono e inquadrate questo codice. Poi toccate la scritta che compare.");
        if (!strcmp(ph.kind, "home")) { aiuto_area(418, 78, 362, 194, "Il telefono deve usare lo stesso Wi-Fi di casa, quello con questo nome."); aiuto_item(K_BTN, B_RETE, "Se non funziona, il computer crea una rete Wi-Fi solo sua."); }
        else { aiuto_area(418, 198, 362, 124, "Se la pagina non si apre da sola, provate così."); aiuto_item(K_BTN, B_SPEGNIRETE, "Quando avete finito, uscite da qui: la rete si spegne."); }
    }
}

static void draw(void)
{
    int want = focus;
    scr = SDL_GetWindowSurface(win);
    if (!scr) return;
    if (asking) focus = -1;
    nitems = nspr = 0;
    if (screen == HOME) base_home();
    else if (screen == PLANET) base_planet();
    else if (screen == WORKS) base_works();
    else if (screen == GUIDE) base_guide();
    else if (screen == VIEW) base_view();
    else base_phone();
    if (want_view >= 0) { int v = want_view; want_view = -1; for (int i = 0; i < nitems; i++) if (items[i].kind == K_VIEW && items[i].arg == v && i != focus) { focus = i; draw(); return; } }
    if (want_card >= 0) { int v = want_card; want_card = -1; for (int i = 0; i < nitems; i++) if (items[i].kind == K_CARD && items[i].arg == v && i != focus) { focus = i; draw(); return; } }
    if (want_btn >= 0) {                /* keep the focus on a button that changed place */
        int b = want_btn;
        want_btn = -1;
        for (int i = 0; i < nitems; i++) if (items[i].kind == K_BTN && items[i].arg == b && i != focus) { focus = i; draw(); return; }
    }
    if (!asking && focus >= nitems) { focus = nitems - 1; draw(); return; }
    if (toast_end) {
        int w;
        TTF_SizeUTF8(f18, toast, &w, NULL);
        int up = screen == WORKS ? 74 : 0, cx = strstr(toast, "sfida") ? 498 : W / 2;      /* there the buttons below stay free; a new challenge leaves Missioni in sight */
        SDL_Rect r = {cx - w / 2 - 22, 424 - up, w + 44, 44};
        if (up) round_box((SDL_Rect){r.x - 24, r.y - 3, r.w + 48, 50}, 24, 0x35104f);
        disc(base, r.x, r.y + 22, 22, 0xffd45c); disc(base, r.x + r.w, r.y + 22, 22, 0xffd45c);
        SDL_FillRect(base, &r, SDL_MapRGB(base->format, 255, 212, 92));
        text(f18, toast, cx, 435 - up, DARK, 1, 0);
    }
    SDL_BlitSurface(base, NULL, scr, NULL);
    draw_sprites(1);
    if (asking) { focus = want; draw_dialog(); }
    SDL_UpdateWindowSurface(win);
}

/* ---------------------------------------------------------------- the phone helper: runs all the time, so the page is there without this screen */
static Uint32 phone_next = 8000;                /* not while the computer is still starting */
static void phone_say(const char *s) { if (ph.in > 0 && write(ph.in, s, strlen(s)) != (ssize_t)strlen(s)) printf("phone helper: no answer\n"); }
static void phone_stop(void)
{
    if (ph.in > 0) close(ph.in);                /* the helper sees this, turns the Wi-Fi off and ends */
    if (ph.out > 0) close(ph.out);
    ph.in = ph.out = ph.keys = 0;
}

static void phone_start(void)
{
    int a[2], b[2];
    phone_stop();
    *ph.kind = *ph.v[0] = ph.len = ph.seen = 0;
    phone_next = SDL_GetTicks() + 30000;        /* if it ends by itself, not again at once */
    if (pipe2(a, O_CLOEXEC)) return;
    if (pipe2(b, O_CLOEXEC)) { close(a[0]); close(a[1]); return; }
    ph.pid = fork();
    if (!ph.pid) {
        const char *e = getenv("EEE_PARENTS");
        dup2(a[0], 0); dup2(b[1], 1);
        setsid();
        if (e) execl(e, e, (char *)NULL);
        else execlp("sudo", "sudo", "-n", "/usr/local/lib/eee/eee-parents", (char *)NULL);
        _exit(127);
    }
    close(a[0]); close(b[1]);
    ph.in = a[1]; ph.out = b[0];
    fcntl(ph.out, F_SETFL, O_NONBLOCK);
}

static void phone_reap(void) { if (ph.pid > 0 && waitpid(ph.pid, NULL, WNOHANG) == ph.pid) ph.pid = 0; }

/* returns 1 when the screen must be redrawn, 2 when the helper asks to close it, 3 when the computer is about to restart */
static int phone_poll(void)
{
    int again = 0, close_it = 0;
    phone_reap();
    if (ph.out <= 0 && ph.pid <= 0 && strcmp(ph.kind, "restart") && SDL_TICKS_PASSED(SDL_GetTicks(), phone_next)) { phone_start(); if (screen == PHONE) phone_say("show\n"); }
    while (ph.out > 0) {
        if (ph.len >= sizeof ph.buf - 1) ph.len = 0;
        ssize_t n = read(ph.out, ph.buf + ph.len, (sizeof ph.buf - 1 - ph.len) & 1023);
        if (n < 0 && errno == EAGAIN) break;
        if (n <= 0) {
            phone_stop();
            if (strcmp(ph.kind, "error") && strcmp(ph.kind, "restart")) { strcpy(ph.kind, "error"); strcpy(ph.v[0], "Il Wi-Fi si è spento"); }
            return 1;
        }
        ph.len += n;
        ph.buf[ph.len] = 0;
        for (char *e; (e = strchr(ph.buf, '\n')); ) {
            char *s = ph.buf, *k;
            *e = 0;
            k = strsep(&s, " ");
            if (!strcmp(k, "phone")) ph.seen = 1;
            else if (!strcmp(k, "stop")) close_it = 1;
            else if (!strcmp(k, "net")) { if (s) rete_net(s); }
            else if (!strcmp(k, "keys")) { ph.keys = 1; again--; }          /* it took the power key and the lid away from the system */
            else if (!strcmp(k, "code")) { snprintf(ph.answer, sizeof ph.answer, "%s", s ? s : "no"); again--; }
            else {
                snprintf(ph.kind, sizeof ph.kind, "%s", k);
                for (int i = 0; i < 4; i++) { char *v = s ? strsep(&s, "\t") : NULL; snprintf(ph.v[i], sizeof ph.v[i], "%s", v ? v : ""); }
                ph.seen = 0;
                if (!strcmp(k, "nets")) rete_new(*ph.v[0] && rete.part); else if (!strcmp(k, "home")) { rete_forget(); focus = 0; }
            }
            ph.len -= (unsigned)(e + 1 - ph.buf);
            memmove(ph.buf, e + 1, ph.len + 1);
            again++;
        }
    }
    if (again && !strcmp(ph.kind, "restart")) return 3;
    return close_it ? 2 : again > 0;
}

/* ---------------------------------------------------------------- moving between screens */
static double ease(double x) { return x < .5 ? 4 * x * x * x : 1 - pow(-2 * x + 2, 3) / 2; }

/* the chosen planet grows and becomes the ground (dir 1), or goes back to its place (dir -1) */
static void fly_there(int p, int way);
static void fly(int p, int way) { busy = 1; fly_there(p, way); busy = 0; }
static void fly_there(int p, int way)
{
    Uint32 t0 = SDL_GetTicks(), len = way > 0 ? 450 : 330, t;
    int frames = 0;
    if (way > 0) draw();
    while ((t = SDL_GetTicks() - t0) < len) {
        double k = ease((double)t / len);
        if (way < 0) k = 1 - k;
        if (!(scr = SDL_GetWindowSurface(win))) return;
        SDL_BlitSurface(way > 0 ? bg_sky : bg_home, NULL, scr, NULL);
        disc(scr, (int)(PPOS[p].x + (400 - PPOS[p].x) * k), (int)(PPOS[p].y + (610 - PPOS[p].y) * k), (int)(58 + 192 * k), PCOL[p]);
        SDL_UpdateWindowSurface(win);
        SDL_PumpEvents();
        frames++;
    }
    if (way > 0) {                                          /* the moons come out of the planet */
        int n = moons(p);
        t0 = SDL_GetTicks();
        while ((t = SDL_GetTicks() - t0) < 380) {
            double k = 1 - pow(1 - (double)t / 380, 3);
            if (!(scr = SDL_GetWindowSurface(win))) return;
            SDL_BlitSurface(bg_sky, NULL, scr, NULL);
            for (int i = 0; i < n; i++) {
                App *a = &apps[p][i];
                if (!a->pic) continue;
                SDL_SetSurfaceAlphaMod(a->pic, a->ready ? 255 : 105);
                put(a->pic, scr, (int)(340 + (MPOS[n - 1][i].x - 400) * k), (int)(360 + (MPOS[n - 1][i].y - 420) * k));
            }
            put(ground[p], scr, 0, 230);
            if (n < napp[p]) put_stall(scr, &apps[p][n], 0);
            SDL_UpdateWindowSurface(win);
            SDL_PumpEvents();
            frames++;
        }
    }
    printf("fly %d: %d frames in %d ms\n", way, frames, way > 0 ? 830 : 330);
    fflush(stdout);
    SDL_FlushEvents(SDL_KEYDOWN, SDL_MOUSEWHEEL);
}

static void go(int s)
{
    if (screen == PLANET && s == HOME) { fly(cur, -1); focus = cur; }
    else if (s == HOME) focus = NPL;                          /* back from "I miei lavori" */
    if (screen == GUIDE && s != GUIDE) { FILE *f = fopen(welcome_file(), "w"); if (f) { fputs("1", f); fclose(f); } }
    if (screen == PHONE && s != PHONE) { phone_say("hide\n"); rete_forget(); rete.by_hand = 0; }
    screen = s;
    toast_end = 0;
    if (s != PHONE) setup = 0;
    if (s == PHONE) { focus = 0; if (!rules.people || !rules.home) setup = 1; *ph.kind = *ph.v[0] = ph.seen = 0; if (ph.out <= 0) { phone_next = 0; phone_poll(); } else phone_say("show\n"); }
    if (s == WORKS) { lav_start(); focus = 0; usb_title = NULL; usb_checks = 1; usb_next = 0; }
}

static int want_off;                 /* chosen on the lock screen above a program */
static int x_ignore(Display *d, XErrorEvent *e) { (void)d; (void)e; return 0; }
static void power_off(void);
static TTF_Font *font(const char *n, int size);
#define lk_test (getenv("EEE_LOCKTEST") != NULL)
#include "blocco.h"

/* a yellow strip above the program, which goes on running */
static void tell_time(int left)
{
    char s[80];
    Window f = 0;
    int back = 0;
    Display *x = XOpenDisplay(NULL);
    if (x) XGetInputFocus(x, &f, &back);
    note = SDL_CreateWindow("Tempo", 150, 8, 500, 44, SDL_WINDOW_BORDERLESS | SDL_WINDOW_TOOLTIP | SDL_WINDOW_ALWAYS_ON_TOP);
    SDL_PumpEvents();
    if (x) { if (f) XSetInputFocus(x, f, back, CurrentTime); XCloseDisplay(x); }     /* the keyboard stays with the program */
    SDL_Surface *w = note ? SDL_GetWindowSurface(note) : NULL, *b = base;
    if (!w) return;
    SDL_FillRect(w, NULL, SDL_MapRGB(w->format, 255, 212, 92));
    snprintf(s, sizeof s, left == 1 ? "Manca un minuto: finisci e salva!" : "Mancano %d minuti: finisci con calma.", left);
    base = w;
    text(f18, s, 250, 11, DARK, 1, 0);
    base = b;
    SDL_UpdateWindowSurface(note);
}

static void run_it(const char *cmd, App *a);
static void run(const char *cmd, App *a) { busy = 1; run_it(cmd, a); busy = 0; }
static void run_it(const char *cmd, App *a)
{
    char title[90] = "Sto aprendo…";
    put(bg_sky, base, 0, 0);
    if (a) {
        snprintf(title, sizeof title, "Sto aprendo %s…", a->name);
        disc(base, W / 2, 180, 64, 0x35104f);
        if (a->pic) { SDL_SetSurfaceAlphaMod(a->pic, 255); put(a->pic, base, W / 2 - 60, 120); }
        text(f18, a->what, W / 2, 304, LILAC, 1, 0);
    }
    text(f28, title, W / 2, a ? 260 : 220, WHITE, 1, 0);
    SDL_BlitSurface(base, NULL, scr, NULL);
    SDL_UpdateWindowSurface(win);
    pid_t p = fork();
    if (!p) { setsid(); setenv("EEE_HIDE", rules.hide, 1); char c[1500]; snprintf(c, sizeof c, "exec %s", cmd); execl("/bin/sh", "sh", "-c", c, (char *)NULL); _exit(127); }
    running = p;
    int st = 0, warned = 0, evening;
    Uint32 asked = 0, next = SDL_GetTicks() + 5000, hide = 0;       /* the program covers a message that comes too early */
    SDL_Event e;
    while (p > 0 && waitpid(p, &st, WNOHANG) != p) {
        Uint32 now = SDL_GetTicks();
        if (SDL_TICKS_PASSED(now, next)) {
            next = now + 2000;
            count_time();
            if (read_rules()) load_apps();
            int left = time_left(&evening);
            if (left > 5) warned = 0;
            if (left <= 5 && left > 0 && !warned) { warned = 1; hide = now + 8000; tell_time(left); }
            if (!left && !asked) { asked = now; kill(-p, SIGTERM); }                /* the program saves and closes */
            if (asked && now - asked > 15000) kill(-p, SIGKILL);
        }
        if (phone_poll() == 3 && !asked) { asked = now; kill(-p, SIGTERM); }                /* an update: the parents chose "now" */
        if (note && SDL_TICKS_PASSED(now, hide)) { SDL_DestroyWindow(note); note = NULL; }
        int kp = asked ? 0 : keys_poll();
        if (kp & (WK_DOWN | WK_SLEEP | WK_SHUT)) {              /* the program stops where it is */
            kill(-p, SIGSTOP);
            int o = lock_screen(0, !(kp & WK_DOWN) || kp & WK_UP, kp & WK_DOWN && !(kp & WK_UP));
            if (note) { SDL_DestroyWindow(note); note = NULL; }
            if (o == L_OFF) want_off = 1;
            if (o != L_IN) { asked = SDL_GetTicks(); kill(-p, SIGTERM); }
            kill(-p, SIGCONT);
            next = SDL_GetTicks() + 1000;
            continue;
        }
        if (SDL_WaitEventTimeout(&e, 150) && e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_EXPOSED && (scr = SDL_GetWindowSurface(win))) {
            SDL_BlitSurface(base, NULL, scr, NULL);
            SDL_UpdateWindowSurface(win);
        }
    }
    running = 0;
    SDL_RaiseWindow(win);
    SDL_SetWindowInputFocus(win);
    SDL_FlushEvents(SDL_KEYDOWN, SDL_MOUSEWHEEL);
    if (note) { SDL_DestroyWindow(note); note = NULL; }
    if (asked) return;                                      /* the main loop shows that the time is over */
    if (p < 0 || !WIFEXITED(st) || WEXITSTATUS(st)) say("Il programma si è chiuso da solo");
}

static void lock_now(int why, int dark, int by_key)
{
    int evening, o = lock_screen(why, dark, by_key);
    if (o == L_OFF) power_off();
    else if (o == L_PHONE) go(PHONE);
    else if (o == L_IN && why) {
        char m[80];
        int left = time_left(&evening);
        go(HOME); focus = 0;
        if (left > 0 && left < 600) { snprintf(m, sizeof m, left == 1 ? "Hai ancora un minuto!" : "Hai ancora %d minuti!", left); say(m); }
    }
}

static void power_off(void)
{
    busy = 1;
    put(bg_sky, base, 0, 0);
    text(f28, "Ciao, a presto!", W / 2, 215, WHITE, 1, 0);
    SDL_BlitSurface(base, NULL, scr, NULL);
    SDL_UpdateWindowSurface(win);
    if (system(getenv("EEE_USB") ? "true" : "sudo -n /usr/bin/systemctl poweroff")) say("Non riesco a spegnere");
    else SDL_Delay(getenv("EEE_USB") ? 300 : 20000);
    busy = 0;
}

static void shake(int i)
{
    if (i >= nspr) return;                      /* the stall does not move */
    static const int X[] = {-7, 7, -5, 5, -2, 0};
    int cx = spr[i].cx;
    for (int k = 0; k < 6; k++) {
        spr[i].cx = cx + X[k];
        SDL_BlitSurface(base, NULL, scr, NULL);
        draw_sprites(1);
        SDL_UpdateWindowSurface(win);
        SDL_Delay(35);
    }
    spr[i].cx = cx;
}

static void open_app(App *a) { App b = *a; now_seen(a->icon); now_last(a->icon); a->fresh = 0; run(b.cmd, a); }
static void from_missions(void)                             /* a mission may have started a program: it counts as opened */
{
    int no;
    load_last();
    App *a = find_last(&no);
    if (a) { now_seen(a->icon); a->fresh = 0; }
}
static void close_view(void) { screen = WORKS; page = (nfshown + view) / PER; focus = 0; want_card = shown[view]; }
static void press(int i)
{
    if (i < 0 || i >= nitems) return;
    Item it = items[i];
    focus = i;
    if (it.kind == K_DAILY) { char c[600]; snprintf(c, sizeof c, "%s/missioni", dir); run(c, NULL); from_missions(); }
    else if (it.kind == K_PLANET) { cur = it.arg; fly(cur, 1); screen = PLANET; focus = 0; toast_end = 0; }
    else if (it.kind == K_APP) {
        App *a = &apps[cur][it.arg];
        if (a->ready) { open_app(a); }
        else { shake(i); say("Questo programma arriva presto!"); }
    } else if (it.kind == K_GUIDE) {
        if (it.arg == 2) { setup = 1; go(PHONE); }
        else if (it.arg == 4 && rules.people) { setup = 1; go(PHONE); }
        else if (it.arg == 4) { screen = GUIDE; guide_page = 1; focus = 0; toast_end = 0; }
        else if (it.arg == 5) { go(HOME); focus = 0; }
        else if (it.arg == 3 || (!guide_page && rules.people && rules.home)) { go(HOME); focus = 0; }
        else { guide_page++; focus = 0; }
    } else if (it.kind == K_WIFI) rete_press(it.arg);
    else if (it.kind == K_LAST) open_app(&apps[it.arg / MAXAPP][it.arg % MAXAPP]);
    else if (it.kind == K_LAV) lav_press(it.arg);
    else if (it.kind == K_INTO) lav_into(it.arg);
    else if (it.kind == K_FOLD) open_folder(it.arg);
    else if (it.kind == K_CARD) { if (lav.where == L_BIN) select_it(K_SEL, it.arg); else open_work(it.arg, 0); }
    else if (it.kind == K_VIEW) { int d = it.arg ? 1 : -1, f = view; open_work(view + d, d); if (view != f) want_view = it.arg; }
    else if (it.kind == K_SEL || it.kind == K_FSEL) {
        select_it(it.kind, it.arg);
    } else switch (it.arg) {
        case B_LAVORI: go(WORKS); break;
        case B_SPEGNI: lock_now(0, 0, 0); break;
        case B_HOME: if (screen == VIEW) { close_view(); } else if (screen == PHONE && setup) { go(HOME); focus = 0; } else if (screen == PHONE) { go(WORKS); want_btn = B_TELEFONO; } else if (screen == WORKS && (*lav.in || lav.where != L_ALL || *lav.find)) { see(L_ALL); focus = 0; } else go(HOME); break;
        case B_NO: asking = 0; focus = NPL + 1; break;
        case B_SI: asking = 0; focus = NPL + 1; power_off(); break;
        case B_TELEFONO: case B_GENITORI: go(PHONE); break;
        case B_RETE: phone_say("own\n"); break;
        case B_SPEGNIRETE: go(WORKS); want_btn = B_TELEFONO; break;
        case B_PRIMA: lav_page(-1); want_btn = B_PRIMA; break;
        case B_DOPO: lav_page(1); want_btn = B_DOPO; break;
    }
}

/* nearest item in the direction of the arrow */
static void move(int dx, int dy)
{
    int best = -1, score = 1 << 30;
    if (focus < 0 || focus >= nitems) { focus = 0; return; }
    if (dx && screen == PLANET && items[focus].kind == K_APP && moons(cur) < napp[cur]) {        /* the stall lies between the moons: one after the other, it comes last */
        int i = focus + dx;
        if (i >= 0 && i < napp[cur]) focus = i;
        return;
    }
    SDL_Rect a = items[focus].r;
    for (int i = 0; i < nitems; i++) {
        SDL_Rect b = items[i].r;
        int x = b.x + b.w / 2 - a.x - a.w / 2, y = b.y + b.h / 2 - a.y - a.h / 2;
        int along = dx ? x * dx : y * dy, side = abs(dx ? y : x);
        if (i == focus || along < 12 || side > along * 4) continue;
        if (along + 2 * side < score) { score = along + 2 * side; best = i; }
    }
    if (best >= 0) focus = best;
}

static int at(int x, int y)
{
    for (int i = nitems - 1; i >= 0; i--) if (SDL_PointInRect(&(SDL_Point){x, y}, &items[i].r)) return i;       /* the last one lies on top */
    return -1;
}

static void key(SDL_KeyboardEvent *k)
{
    SDL_Keycode s = k->keysym.sym;
    int v = k->keysym.scancode == SDL_SCANCODE_VOLUMEUP ? 1 : k->keysym.scancode == SDL_SCANCODE_VOLUMEDOWN ? 2 : k->keysym.scancode == SDL_SCANCODE_MUTE || k->keysym.scancode == SDL_SCANCODE_AUDIOMUTE ? 3 : 0;
    if (v) {                                    /* the volume keys of the keyboard; amixer goes on by itself, nothing waits for it */
        if (!(v == 3 && k->repeat) && system(v == 1 ? "amixer -q sset Master 5%+ unmute 2>/dev/null &" : v == 2 ? "amixer -q sset Master 5%- 2>/dev/null &" : "amixer -q sset Master toggle 2>/dev/null &")) { }
        return;
    }
    if ((k->keysym.mod & KMOD_CTRL) && (k->keysym.mod & KMOD_ALT)) {
        if (k->repeat) return;
        if (s == SDLK_a && system("sudo -n /usr/local/lib/eee/admin-console")) { }      /* hidden admin exit */
        if (s == SDLK_p) { char c[600]; snprintf(c, sizeof c, "%s/eee-test", dir); run(c, NULL); }    /* hardware test page */
        return;
    }
    if (rete_typing()) {                        /* letters come as SDL_TEXTINPUT; the space is one of them */
        if (s == SDLK_BACKSPACE) { rete_erase(); return; }
        if (s == SDLK_SPACE) return;
        if (s == SDLK_ESCAPE) { if (!k->repeat) rete_press(R_BACK); return; }
    }
    if (screen == WORKS && !asking) {
        int it = focus >= 0 && focus < nitems ? items[focus].kind : -1, arg = it < 0 ? 0 : items[focus].arg;
        if (lav_typing()) {                     /* here too the letters come as SDL_TEXTINPUT */
            if (s == SDLK_BACKSPACE) { lav_erase(); return; }
            if (s == SDLK_SPACE) return;
            if (s == SDLK_RETURN || s == SDLK_KP_ENTER) { if (k->repeat) return; if (!lav.ask) { lav.typing = 0; if (nshown) want_card = shown[0]; } else if (it == K_LAV && arg == L_NO) lav_press(L_NO); else lav_press(L_YES); return; }
            if (lav.typing && (s == SDLK_UP || s == SDLK_DOWN)) lav.typing = 0;
        }
        if (!lav.ask && !copying && !k->repeat) {
            if (s == SDLK_f && k->keysym.mod & KMOD_CTRL) { lav_press(L_SEARCH); return; }
            if ((s == SDLK_DELETE || s == SDLK_F2) && lav.where != L_BIN) {
                if (it == K_FOLD && !selected()) { if (s == SDLK_F2) ask_name(-1, arg); else { drop_folder(arg); focus = 0; } return; }
                if (it == K_CARD && !selected()) works[arg].sel = 1;
                if (s == SDLK_F2) lav_press(L_NAME); else if (selected()) lav_press(L_DROP);
                return;
            }
        }
    }
    switch (s) {
    case SDLK_LEFT: if (screen == VIEW) open_work(view - 1, -1); else move(-1, 0); break;
    case SDLK_RIGHT: if (screen == VIEW) open_work(view + 1, 1); else move(1, 0); break;
    case SDLK_UP: move(0, -1); break;
    case SDLK_DOWN: move(0, 1); break;
    case SDLK_PAGEUP: if (screen == WORKS) lav_page(-1); break;
    case SDLK_PAGEDOWN: if (screen == WORKS) lav_page(1); break;
    case SDLK_SPACE:
        if (!k->repeat && screen == WORKS && focus >= 0 && focus < nitems && (items[focus].kind == K_CARD || items[focus].kind == K_FOLD)) { select_it(items[focus].kind, items[focus].arg); break; }
        /* fall through */
    case SDLK_RETURN: case SDLK_KP_ENTER: if (!k->repeat) press(focus); break;
    case SDLK_ESCAPE: case SDLK_BACKSPACE:
        if (k->repeat) break;
        if (asking) { asking = 0; focus = NPL + 1; }
        else if (screen == VIEW) close_view();
        else if (screen == PHONE && setup) { go(HOME); focus = 0; }
        else if (screen == PHONE) { go(WORKS); want_btn = B_TELEFONO; }
        else if (screen == GUIDE && guide_page) { guide_page--; focus = 0; }
        else if (screen == WORKS && lav_up()) break;
        else if (screen != HOME) go(HOME);
        break;
    default: break;
    }
}

static TTF_Font *font(const char *n, int size)
{
    char p[600];
    snprintf(p, sizeof p, "%s/art/%s.ttf", dir, n);
    TTF_Font *f = TTF_OpenFont(p, size);
    if (!f) { fprintf(stderr, "font: %s\n", TTF_GetError()); exit(1); }
    return f;
}

/* a launcher that broke while a program was stopped under the lock screen: the program goes on, saves and closes */
static void free_stopped(void)
{
    DIR *d = opendir("/proc");
    struct dirent *e;
    while (d && (e = readdir(d))) {
        char p[300], l[600], x[600], *q;
        int pid = atoi(e->d_name);
        if (pid <= 1) continue;
        snprintf(p, sizeof p, "/proc/%d/stat", pid);
        FILE *f = fopen(p, "r");
        if (!f) continue;
        if (!fgets(l, sizeof l, f)) *l = 0;
        fclose(f);
        if (!(q = strrchr(l, ')')) || strncmp(q, ") T", 3)) continue;
        snprintf(p, sizeof p, "/proc/%d/exe", pid);
        ssize_t n = readlink(p, x, sizeof x - 1);
        if (n <= 0) continue;
        x[n] = 0;
        if (!strstr(x, "/eee")) continue;
        printf("stopped program found: %s\n", x);
        kill(pid, SIGTERM); kill(pid, SIGCONT);
    }
    if (d) closedir(d);
}

int main(void)
{
    const char *e = getenv("EEE_DIR"), *h = getenv("HOME");
    snprintf(dir, sizeof dir, "%s", e ? e : "/usr/local/lib/eee");
    snprintf(workdir, sizeof workdir, "%s/I miei lavori", h ? h : "/tmp");
    SDL_SetHint(SDL_HINT_FRAMEBUFFER_ACCELERATION, "0");     /* plain memory copies, never the old graphics chip */
    if (SDL_Init(SDL_INIT_VIDEO) || TTF_Init()) { fprintf(stderr, "start: %s\n", SDL_GetError()); return 1; }
    win = SDL_CreateWindow("Spazio", 0, 0, W, H, SDL_WINDOW_BORDERLESS);
    if (!win) { fprintf(stderr, "window: %s\n", SDL_GetError()); return 1; }
    SDL_SetWindowInputFocus(win);
    base = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_XRGB8888);
    f28 = font("Rubik-Bold", 28); f20 = font("Rubik-Bold", 20); f18 = font("Rubik-Bold", 18);
    f16 = font("Rubik-Medium", 16); f15 = font("Rubik-Medium", 15);
    bg_home = opaque("bg_home"); bg_plain = opaque("bg_plain"); bg_sky = opaque("bg_sky");
    for (int i = 0; i < NPL; i++) {
        char s[32];
        snprintf(s, sizeof s, "planet%d", i); planet[i] = pic(s, 1);
        snprintf(s, sizeof s, "ground%d", i); ground[i] = pic(s, 1);
    }
    for (int i = 0; i < NBTN; i++) {
        char s[32];
        btn[i][0] = pic(BTN[i], 1);
        snprintf(s, sizeof s, "%s_f", BTN[i]); btn[i][1] = pic(s, 1);
    }
    ring = pic("ring", 1); battery = pic("battery", 1); card = pic("card", 1); card_f = pic("card_f", 1);
    tick = pic("tick", 1); dialog = pic("dialog", 1);
    signal(SIGPIPE, SIG_IGN);
    free_stopped();
    aiuto_init(win, f28, f20, f18, "Spazio"); aiuto_begun = 1; aiuto_tell = help_tips;   /* begun: only pages with a name of their own explain themselves */
    aiuto_quiet = 60000;
    rules.night = -1;
    read_rules();
    read_used();
    load_last();
    load_apps();
    usb_sig = blocks();
    printf("launcher ready after %u ms\n", SDL_GetTicks());
    fflush(stdout);
    if (access(welcome_file(), F_OK) && !getenv("EEE_NOTOUR")) screen = GUIDE;
    draw();
    FILE *id = fopen("/proc/sys/kernel/random/boot_id", "r"), *rd = fopen(getenv("EEE_READY") ? getenv("EEE_READY") : "/var/lib/eee/ready", "w");
    if (id && rd) { char s[64]; if (fgets(s, sizeof s, id)) fputs(s, rd); }          /* tells eee-guard that this version starts */
    if (id) fclose(id);
    if (rd) fclose(rd);

    Uint32 last_input = SDL_GetTicks(), rules_next = 0;
    int warned = 0;
    for (;;) {
        SDL_Event ev;
        int again = 0, resting = SDL_GetTicks() - last_input > 20000;  /* nobody there: stop moving, save battery */
        int got = SDL_WaitEventTimeout(&ev, thumb_wait > 2 ? 1 : resting ? 400 : 90);
        if (got && ev.type != SDL_WINDOWEVENT) last_input = SDL_GetTicks();
        if (got) do {
            int f = focus;
            switch (ev.type) {
            case SDL_QUIT: return 0;
            case SDL_WINDOWEVENT: again = 1; break;
            case SDL_KEYDOWN: key(&ev.key); again = 1; break;
            case SDL_TEXTINPUT: if (rete_typing()) { rete_type(ev.text.text); again = 1; } else if (lav_typing()) { lav_type(ev.text.text); again = 1; } break;
            case SDL_MOUSEMOTION: { int i = at(ev.motion.x, ev.motion.y); if (screen == WORKS && lav_moved(ev.motion.x, ev.motion.y)) { again = !SDL_HasEvent(SDL_MOUSEMOTION); break; } if (i >= 0) focus = i; if (focus != f) again = 1; break; }
            case SDL_MOUSEBUTTONUP: if (ev.button.button == 1 && screen == WORKS && lav_released(ev.button.x, ev.button.y)) again = 1; break;
            case SDL_MOUSEWHEEL: if (screen == WORKS && !asking) { lav_page(ev.wheel.y > 0 ? -1 : 1); again = 1; } break;
            case SDL_MOUSEBUTTONDOWN:
                if (screen == WORKS && !asking) {
                    int i = at(ev.button.x, ev.button.y), k = i >= 0 ? items[i].kind : -1;
                    if (ev.button.button == 1) { lav_down(i, ev.button.x, ev.button.y); again = 1; }
                    else if (ev.button.button == 3) { if (lav.ask == ASK_MENU) lav.ask = ASK_NONE; else if (!lav.ask && (k == K_CARD || k == K_SEL || k == K_FOLD || k == K_FSEL)) lav_menu(k, items[i].arg, ev.button.x, ev.button.y); again = 1; }
                    break;
                }
                if (ev.button.button == 1) { press(at(ev.button.x, ev.button.y)); again = 1; } break;
            }
            if (again) draw();
            again = 0;
        } while (SDL_PollEvent(&ev));
        int kp = keys_poll();
        if (want_off) { want_off = 0; power_off(); again = 1; }
        if (kp & (WK_DOWN | WK_SLEEP | WK_SHUT) && !copying) { lock_now(0, !(kp & WK_DOWN) || kp & WK_UP, kp & WK_DOWN && !(kp & WK_UP)); again = 1; last_input = SDL_GetTicks(); }
        time_t t = time(NULL);
        if (toast_end && SDL_TICKS_PASSED(SDL_GetTicks(), toast_end)) { toast_end = 0; again = 1; }
        if (localtime(&t)->tm_min != clock_min) again = 1;
        if (screen == WORKS && !asking && usb_poll()) again = 1;
        int r = phone_poll();
        if (screen == PHONE && r) {
            if (r == 2) { go(WORKS); want_btn = B_TELEFONO; }
            again = 1; last_input = SDL_GetTicks();
        }
        if (!strcmp(ph.kind, "restart") && !copying && ph.in > 0) {
            screen = PHONE; asking = 0; again = 1;
            phone_say("ready\n");                      /* every program is closed and saved */
            close(ph.in); ph.in = 0;
        }
        if (SDL_TICKS_PASSED(SDL_GetTicks(), rules_next)) {
            int evening, left;
            rules_next = SDL_GetTicks() + 1000;
            count_time();
            if (read_rules()) { load_apps(); again = 1; }
            char m[80];
            int sf = sfida_new();
            if (sf != sfida_seen) {                         /* sent just now, or taken back */
                if (sf > sfida_seen && sfida_seen >= 0 && screen != PHONE) say("Hai una nuova sfida!");
                sfida_seen = sf; again = 1;
            }
            left = time_left(&evening);
            if (left > 5) warned = 0;
            else if (left && !warned && screen != PHONE) {
                warned = 1;
                snprintf(m, sizeof m, left == 1 ? "Manca un minuto!" : "Mancano %d minuti!", left);
                say(m);
                again = 1;
            }
            if (!left && screen != PHONE && !copying) { lock_now(1, 0, 0); again = 1; last_input = SDL_GetTicks(); }
            static int plug = -1;
            if (plug != plugged()) { plug = plugged(); again = 1; }
        }
        if (again || (screen == WORKS && thumb_wait > 2)) draw();
        else if (!asking && !resting) draw_sprites(0);
    }
}
