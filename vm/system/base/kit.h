/* Shared by all our apps: window, pictures, letters, buttons, messages, and saving in "I miei lavori". */
#ifndef KIT_H
#define KIT_H
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_ttf.h>
#include <dirent.h>
#include <fcntl.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include "aiuto.h"       /* the "?" button; it also wraps SDL_PollEvent, SDL_WaitEventTimeout and SDL_GetTicks */

#define W 800
#define H 480
#define MAXFILE 400
#define KIT static __attribute__((unused))

enum { NIGHT = 0x35104f, PLUM = 0x59237c, MAUVE = 0x7d4fa3, SUN = 0xffd45c, CREAM = 0xf1e8fb };
static const SDL_Color WHITE = {255, 255, 255, 255}, LILAC = {214, 196, 236, 255}, DARK = {53, 16, 79, 255};

static SDL_Window *win;
static SDL_Surface *scr;                        /* the window: draw here, then show() */
static TTF_Font *f28, *f20, *f18, *f16, *f15;
static char dir[512], workdir[512], toast[96];
static Uint32 toast_end;

KIT SDL_Surface *pic(const char *name)
{
    char p[700];
    snprintf(p, sizeof p, "%s/art/%s.png", dir, name);
    SDL_Surface *s = IMG_Load(p), *c = s ? SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ARGB8888, 0) : NULL;
    if (!c) { fprintf(stderr, "picture %s: %s\n", p, SDL_GetError()); exit(1); }
    SDL_FreeSurface(s);
    return c;
}

KIT void put(SDL_Surface *s, SDL_Surface *to, int x, int y) { SDL_BlitSurface(s, NULL, to, &(SDL_Rect){x, y, 0, 0}); }
KIT Uint32 rgb(SDL_Surface *s, Uint32 c) { return SDL_MapRGB(s->format, c >> 16, (c >> 8) & 255, c & 255); }
KIT void box(SDL_Surface *to, SDL_Rect r, Uint32 c) { SDL_FillRect(to, &r, rgb(to, c)); }

/* a = 0 gives the colour below, a = 255 the colour on top */
KIT Uint32 mix(Uint32 below, Uint32 top, unsigned a)
{
    a += a >> 7;
    Uint32 rb = (((top & 0xff00ff) * a + (below & 0xff00ff) * (256 - a)) >> 8) & 0xff00ff;
    Uint32 g = (((top & 0xff00) * a + (below & 0xff00) * (256 - a)) >> 8) & 0xff00;
    return 0xff000000 | rb | g;
}

/* a smooth filled circle on a 32-bit surface */
KIT void disc(SDL_Surface *to, double cx, double cy, double r, Uint32 c)
{
    double out = (r + .5) * (r + .5), in = r > .5 ? (r - .5) * (r - .5) : -1;       /* soft only between the two */
    for (int y = SDL_max(0, (int)(cy - r - 1)); y <= SDL_min(to->h - 1, (int)(cy + r + 1)); y++) {
        Uint32 *o = (Uint32 *)((Uint8 *)to->pixels + y * to->pitch);
        double dy = (y - cy) * (y - cy);
        if (dy >= out) continue;
        double wide = sqrt(out - dy);
        for (int x = SDL_max(0, (int)ceil(cx - wide)); x <= SDL_min(to->w - 1, (int)floor(cx + wide)); x++) {
            double d = (x - cx) * (x - cx) + dy;
            if (d <= in) o[x] = 0xff000000 | c;
            else if (d < out) o[x] = mix(o[x], c, (unsigned)(int)((r + .5 - sqrt(d)) * 255));
        }
    }
}

/* align 0 left, 1 centre, 2 right; text wider than max is cut with "..." */
KIT void text(TTF_Font *f, const char *str, int x, int y, SDL_Color c, int align, int max)
{
    char s[300];
    int w = 0, n;
    snprintf(s, sizeof s - 4, "%s", str);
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
    put(t, scr, align == 1 ? x - t->w / 2 : align == 2 ? x - t->w : x, y);
    SDL_FreeSurface(t);
}

/* a smaller copy, at most w x h: the average of the pixels under each new pixel */
KIT SDL_Surface *smaller(SDL_Surface *s, int mw, int mh)
{
    double k = SDL_min(1.0, SDL_min((double)mw / s->w, (double)mh / s->h));
    int w = SDL_max(1, (int)(s->w * k)), h = SDL_max(1, (int)(s->h * k));
    SDL_Surface *d = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
    for (int y = 0; d && y < h; y++) {
        int y0 = y * s->h / h, y1 = SDL_max(y0 + 1, (y + 1) * s->h / h);
        Uint32 *o = (Uint32 *)((Uint8 *)d->pixels + y * d->pitch);
        for (int x = 0; x < w; x++) {
            int x0 = x * s->w / w, x1 = SDL_max(x0 + 1, (x + 1) * s->w / w);
            unsigned long long a = 0, r = 0, g = 0, b = 0;
            unsigned n = (unsigned)((x1 - x0) * (y1 - y0));
            for (int v = y0; v < y1; v++) {
                Uint32 *q = (Uint32 *)((Uint8 *)s->pixels + v * s->pitch);
                for (int u = x0; u < x1; u++) { Uint32 c = q[u], t = c >> 24; a += t; r += t * ((c >> 16) & 255); g += t * ((c >> 8) & 255); b += t * (c & 255); }
            }
            o[x] = a ? (Uint32)(a / n) << 24 | (Uint32)(r / a) << 16 | (Uint32)(g / a) << 8 | (Uint32)(b / a) : 0;
        }
    }
    return d;
}

KIT void say(const char *s) { snprintf(toast, sizeof toast, "%s", s); toast_end = SDL_GetTicks() + 2500; }

KIT void draw_toast(int cx, int y)
{
    int w = 0;
    if (!toast_end) return;
    TTF_SizeUTF8(f18, toast, &w, NULL);
    disc(scr, cx - w / 2 - 4, y + 21.5, 22, SUN); disc(scr, cx + w / 2 + 4, y + 21.5, 22, SUN);
    box(scr, (SDL_Rect){cx - w / 2 - 4, y, w + 8, 44}, SUN);
    text(f18, toast, cx, y + 11, DARK, 1, 0);
}

/* ---------------------------------------------------------------- "I miei lavori" */
typedef struct { char *name; time_t when; } Work;
static Work works[MAXFILE];
static int nworks;

KIT int is_picture(const char *n)
{
    const char *x = strrchr(n, '.');
    return *n != '.' && x && (!strcasecmp(x, ".png") || !strcasecmp(x, ".jpg") || !strcasecmp(x, ".jpeg") || !strcasecmp(x, ".bmp"));
}
KIT int newest(const void *a, const void *b)
{
    const Work *x = a, *y = b;
    return x->when < y->when ? 1 : x->when > y->when ? -1 : strcoll(x->name, y->name);
}
KIT void load_works(int (*want)(const char *))
{
    char p[1024];
    struct stat st;
    struct dirent *e;
    static char sub[40][256];                   /* the folders, one level: a work in one is called "Spazio/Razzo.png" */
    int nsub = 0;
    while (nworks) free(works[--nworks].name);
    for (int k = -1; k < nsub; k++) {
        char n[520];
        snprintf(p, sizeof p, "%s%s%s", workdir, k < 0 ? "" : "/", k < 0 ? "" : sub[k]);
        DIR *d = opendir(p);
        while (d && (e = readdir(d)) && nworks < MAXFILE) {
            if (*e->d_name == '.') continue;
            snprintf(n, sizeof n, "%s%s%s", k < 0 ? "" : sub[k], k < 0 ? "" : "/", e->d_name);
            snprintf(p, sizeof p, "%s/%s", workdir, n);
            if (lstat(p, &st)) continue;
            if (S_ISDIR(st.st_mode) && k < 0 && nsub < 40) snprintf(sub[nsub++], sizeof sub[0], "%s", e->d_name);
            else if (S_ISREG(st.st_mode) && strlen(n) < 256 && is_picture(e->d_name) && want(n)) works[nworks++] = (Work){strdup(n), st.st_mtime};
        }
        if (d) closedir(d);
    }
    qsort(works, nworks, sizeof *works, newest);
}
/* the work named when a program is started, "Film 1.png" or "Spazio/Film 1.png"; of a longer path only the last name */
KIT const char *nome_dato(const char *a)
{
    const char *b = strrchr(a, '/');
    if (*a == '/' || *a == '.' || strstr(a, "/.")) return b ? b + 1 : a;
    return b && strchr(a, '/') != b ? b + 1 : a;
}
/* "Spazio/Razzo.png" becomes "Razzo", to show it */
KIT void nome_corto(char *s)
{
    char *d = strrchr(s, '/');
    if (d) memmove(s, d + 1, strlen(d));
    if ((d = strrchr(s, '.'))) *d = 0;
}
/* a work goes into the bin, ".cestino/Spazio|Razzo.png"; "I miei lavori" can take it back. 1 = done */
KIT int nel_cestino(const char *name)
{
    char from[1024], to[1100], flat[300], *dot, end[20] = "";
    struct stat st;
    snprintf(from, sizeof from, "%s/.cestino", workdir); mkdir(from, 0755);
    snprintf(from, sizeof from, "%s/%s", workdir, name);
    snprintf(flat, sizeof flat, "%s%s", strchr(name, '/') ? "" : "|", name);
    for (char *c = flat; *c; c++) if (*c == '/') *c = '|';
    snprintf(to, sizeof to, "%s/.cestino/%s", workdir, flat);
    if ((dot = strrchr(flat, '.'))) { snprintf(end, sizeof end, "%s", dot); *dot = 0; }
    for (int i = 2; !lstat(to, &st) && i < 1000; i++) snprintf(to, sizeof to, "%s/.cestino/%s (%d)%s", workdir, flat, i, end);
    return !rename(from, to);
}
/* first free "Disegno 1", "Disegno 2"... */
KIT void free_name(char *out, size_t n, const char *word, const char *ext)
{
    char p[1024];
    struct stat st;
    int i = 0;
    do { snprintf(out, n, "%s %d.%s", word, ++i, ext); snprintf(p, sizeof p, "%s/%s", workdir, out); } while (!lstat(p, &st));
}
/* writes next to the old file and swaps at the end, so a power cut never ruins a saved work.
   An app can keep its own data (a house plan, a song) at the end of the picture, closed by an 8-letter mark. */
KIT int save_work(SDL_Surface *s, const char *name, const void *data, size_t len, const char *mark)
{
    char t[1024], p[1024];
    mkdir(workdir, 0755);
    snprintf(t, sizeof t, "%s/.salvo.tmp", workdir);
    snprintf(p, sizeof p, "%s/%s", workdir, name);
    int ok = !IMG_SavePNG(s, t), fd = ok ? open(t, O_WRONLY | O_APPEND) : -1;
    if (fd >= 0) {
        ok = !data || (write(fd, data, len) == (ssize_t)len && write(fd, mark, 8) == 8);
        ok = !fsync(fd) && ok;
        close(fd);
    }
    ok = ok && fd >= 0 && !rename(t, p);
    if (!ok) { fprintf(stderr, "saving %s failed\n", p); unlink(t); return 0; }
    if ((fd = open(workdir, O_RDONLY)) >= 0) { fsync(fd); close(fd); }
    return 1;
}
KIT int save_png(SDL_Surface *s, const char *name) { return save_work(s, name, NULL, 0, NULL); }
/* reads the data an app left in a picture; with data = NULL only says whether the mark is there */
KIT int work_data(const char *name, void *data, size_t len, const char *mark)
{
    char p[1024], m[8];
    snprintf(p, sizeof p, "%s/%s", workdir, name);
    FILE *f = fopen(p, "rb");
    int ok = f && !fseek(f, -8, SEEK_END) && fread(m, 1, 8, f) == 8 && !memcmp(m, mark, 8);
    if (ok && data) ok = !fseek(f, -8 - (long)len, SEEK_END) && fread(data, 1, len, f) == len;
    if (f) fclose(f);
    return ok;
}

/* ---------------------------------------------------------------- start */
KIT TTF_Font *font(const char *n, int size)
{
    char p[600];
    snprintf(p, sizeof p, "%s/art/%s.ttf", dir, n);
    TTF_Font *f = TTF_OpenFont(p, size);
    if (!f) { fprintf(stderr, "font: %s\n", TTF_GetError()); exit(1); }
    return f;
}
KIT void kit_start(const char *title)
{
    const char *e = getenv("EEE_DIR"), *h = getenv("HOME");
    snprintf(dir, sizeof dir, "%s", e ? e : "/usr/local/lib/eee");
    snprintf(workdir, sizeof workdir, "%s/I miei lavori", h ? h : "/tmp");
    SDL_SetHint(SDL_HINT_FRAMEBUFFER_ACCELERATION, "0");     /* plain memory copies, never the old graphics chip */
    if (SDL_Init(SDL_INIT_VIDEO) || TTF_Init()) { fprintf(stderr, "start: %s\n", SDL_GetError()); exit(1); }
    win = SDL_CreateWindow(title, 0, 0, W, H, SDL_WINDOW_BORDERLESS);
    if (!win || !(scr = SDL_GetWindowSurface(win))) { fprintf(stderr, "window: %s\n", SDL_GetError()); exit(1); }
    if (scr->format->BytesPerPixel != 4) { fprintf(stderr, "this screen does not have 32-bit colour\n"); exit(1); }
    SDL_RaiseWindow(win);
    SDL_SetWindowInputFocus(win);
    f28 = font("Rubik-Bold", 28); f20 = font("Rubik-Bold", 20); f18 = font("Rubik-Bold", 18);
    f16 = font("Rubik-Medium", 16); f15 = font("Rubik-Medium", 15);
    aiuto_init(win, f28, f20, f18, title);
}
/* keys that work in every app; returns 1 when used */
KIT int kit_key(SDL_KeyboardEvent *k)
{
    int v = k->keysym.scancode == SDL_SCANCODE_VOLUMEUP ? 1 : k->keysym.scancode == SDL_SCANCODE_VOLUMEDOWN ? 2 : k->keysym.scancode == SDL_SCANCODE_MUTE || k->keysym.scancode == SDL_SCANCODE_AUDIOMUTE ? 3 : 0;
    if (v) {                                    /* the volume keys of the keyboard; amixer goes on by itself, nothing waits for it */
        if (!(v == 3 && k->repeat) && system(v == 1 ? "amixer -q sset Master 5%+ unmute 2>/dev/null &" : v == 2 ? "amixer -q sset Master 5%- 2>/dev/null &" : "amixer -q sset Master toggle 2>/dev/null &")) { }
        return 1;
    }
    if (!(k->keysym.mod & KMOD_CTRL) || !(k->keysym.mod & KMOD_ALT)) return 0;
    if (k->keysym.sym == SDLK_a && !k->repeat && system("sudo -n /usr/local/lib/eee/admin-console")) { }
    return 1;
}
#endif
