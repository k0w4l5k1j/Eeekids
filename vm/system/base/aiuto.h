/* aiuto.h: the "?" button, the same in every app and menu. A click on it, or F1, darkens the real screen and lights up
   one part at a time, with a few words in a bubble. It needs only SDL and SDL_ttf.
     aiuto_init(window, font28, font20, font18, "Name")   once at the start (kit_start does it)
     aiuto_tell = help;                                    help() says what there is to know on the screen of this moment:
         aiuto_say("The aim, in the middle");
         aiuto_area(x, y, w, h, "About this part");
         aiuto_item(K_LEVEL, -1, "About these buttons");   finds them in items[]; left out when they are not on the screen
         aiuto_example("esempio_x", "What one can make here");   a picture (art/esempio_x.png, up to 360 x 190) above the words; more names with spaces between: they change
         aiuto_key("Tasto destro", "elimina il pezzo");          a row of the last page: the action, and its key or what to do with the mouse; Esc and F1 come by themselves
         aiuto_first("gara");                                    this screen explains itself too, the first time that it is seen
     Words like "Metti|aggiunge un pezzo\nSposta|lo prende in mano" become a table: one function per line.
     A screen where help() says nothing has no "?".
     The first screen of an app opens its help by itself the first time (~/.visite); EEE_NOTOUR=1 stops that, for tests.
   The rest works by itself: SDL_UpdateWindowSurface draws the "?" on top, the waiting for events looks for a click on it,
   and after the help the app just gets "draw again" (SDL_WINDOWEVENT). SDL_GetTicks stands still meanwhile, so no game goes on. */
#ifndef AIUTO_H
#define AIUTO_H
#include <SDL_image.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define AIUTO static __attribute__((unused))
typedef struct { SDL_Rect r; const char *say, *pic; int keys; } Tip;
#define AIUTO_MAX 18
#define AIUTO_KEYS 22

static Uint32 aiuto_gone;                       /* how long the help has been open, all together */
static SDL_Window *aiuto_win;
static TTF_Font *aiuto_f28, *aiuto_f20, *aiuto_f18;
static const char *aiuto_name = "", *aiuto_title;     /* title: shown instead of the name, when a page has one */
static Tip aiuto_tips[AIUTO_MAX];
static void (*aiuto_tell)(void);
static int aiuto_n, aiuto_x = 146, aiuto_y = 10, aiuto_over, aiuto_known = -1, aiuto_open;
static Uint32 aiuto_quiet;                      /* the launcher sets it: closes by itself after so many ms without a key or a click, so the parents' time limit goes on */
static struct { const char *key, *say; } aiuto_keys[AIUTO_KEYS];
static int aiuto_nkeys, aiuto_begun, aiuto_due;
static const char *aiuto_page;                  /* the name of this screen, for the first time that it is seen */
static char aiuto_seen[6000];                   /* ~/.visite: "|Disegno/|Tabelline/gara|" */
static void (*aiuto_before)(void);              /* set by an app that must stop its music first */
static struct { SDL_Rect r, at; const char *pic, *name, *say, *key; SDL_Surface *below; int up, mixed; Uint32 since; int x, y; } card_;
AIUTO Uint32 aiuto_ticks(void) { return SDL_GetTicks() - aiuto_gone; }

AIUTO void aiuto_init(SDL_Window *w, TTF_Font *f28, TTF_Font *f20, TTF_Font *f18, const char *name) { aiuto_win = w; aiuto_f28 = f28; aiuto_f20 = f20; aiuto_f18 = f18; aiuto_name = name; }

/* which apps have already shown their help: ~/.aiuto. Until then the "?" is yellow */
AIUTO void aiuto_file(int write)
{
    char p[600], line[120];
    snprintf(p, sizeof p, "%s/.aiuto", getenv("HOME") ? getenv("HOME") : "");
    if (write) { FILE *f = fopen(p, "a"); if (f) { fprintf(f, "%s\n", aiuto_name); fclose(f); } aiuto_known = 1; return; }
    aiuto_known = 0;
    FILE *f = fopen(p, "r");
    while (f && fgets(line, sizeof line, f)) { line[strcspn(line, "\n")] = 0; if (!strcmp(line, aiuto_name)) aiuto_known = 1; }
    if (f) fclose(f);
}

/* which screens have already explained themselves: ~/.visite */
AIUTO int aiuto_visited(const char *page, int now)
{
    char p[600], k[120];
    snprintf(p, sizeof p, "%s/.visite", getenv("HOME") ? getenv("HOME") : "");
    if (!*aiuto_seen) {
        char line[120];
        FILE *f = fopen(p, "r");
        strcpy(aiuto_seen, "|");
        while (f && fgets(line, sizeof line, f)) { line[strcspn(line, "\n")] = 0; if (strlen(aiuto_seen) + strlen(line) + 2 < sizeof aiuto_seen) { strcat(aiuto_seen, line); strcat(aiuto_seen, "|"); } }
        if (f) fclose(f);
    }
    snprintf(k, sizeof k, "|%s/%s|", aiuto_name, page);
    if (strstr(aiuto_seen, k)) return 1;
    if (now) {
        if (strlen(aiuto_seen) + strlen(k) < sizeof aiuto_seen) strcat(aiuto_seen, k + 1);
        FILE *f = fopen(p, "a");
        if (f) { fprintf(f, "%s/%s\n", aiuto_name, page); fclose(f); }
    }
    return 0;
}

AIUTO Uint32 aiuto_mix(Uint32 a, Uint32 b, int k)  /* k 0: a, 255: b */
{
    int r = (int)(a >> 16 & 255), g = (int)(a >> 8 & 255), l = (int)(a & 255);
    r += ((int)(b >> 16 & 255) - r) * k / 255; g += ((int)(b >> 8 & 255) - g) * k / 255; l += ((int)(b & 255) - l) * k / 255;
    return 0xff000000 | (Uint32)r << 16 | (Uint32)g << 8 | (Uint32)l;
}
/* a box with round corners; hole > 0: only its border, that thick */
AIUTO void aiuto_box(SDL_Surface *to, double x, double y, double w, double h, double r, double hole, Uint32 c)
{
    double cx = x + w / 2, cy = y + h / 2;
    for (int v = SDL_max(0, (int)y - 1); v < SDL_min(to->h, (int)(y + h) + 2); v++) {
        Uint32 *o = (Uint32 *)((Uint8 *)to->pixels + v * to->pitch);
        for (int u = SDL_max(0, (int)x - 1); u < SDL_min(to->w, (int)(x + w) + 2); u++) {
            double a = fabs(u + .5 - cx) - w / 2 + r, b = fabs(v + .5 - cy) - h / 2 + r;
            double d = (a > 0 && b > 0 ? sqrt(a * a + b * b) : SDL_max(a, b)) - r;
            if (hole > 0) d = fabs(d + hole / 2) - hole / 2;
            if (d >= .5) continue;
            o[u] = d <= -.5 ? 0xff000000 | c : aiuto_mix(o[u], c, (int)((.5 - d) * 255));
        }
    }
}
AIUTO void aiuto_text(SDL_Surface *to, TTF_Font *f, const char *s, int x, int y, Uint32 c, int centre)
{
    SDL_Surface *t = *s ? TTF_RenderUTF8_Blended(f, s, (SDL_Color){(Uint8)(c >> 16), (Uint8)(c >> 8), (Uint8)c, 255}) : NULL;
    if (!t) return;
    SDL_BlitSurface(t, NULL, to, &(SDL_Rect){centre ? x - t->w / 2 : x, y, 0, 0});
    SDL_FreeSurface(t);
}
/* words in lines at most w wide; to = NULL only counts the lines, *wide is the longest */
AIUTO int aiuto_para(SDL_Surface *to, TTF_Font *f, const char *s, int x, int y, int w, int lh, Uint32 c, int *wide)
{
    char line[300] = "", trial[300];
    int tw, n = 0, most = 0;
    for (;;) {
        int k = (int)strcspn(s, " \n");
        snprintf(trial, sizeof trial, "%s%s%.*s", line, *line ? " " : "", SDL_min(k, 200), s);
        TTF_SizeUTF8(f, trial, &tw, NULL);
        if (tw > w && *line) { if (to) aiuto_text(to, f, line, x, y + n * lh, c, 0); n++; snprintf(line, sizeof line, "%.*s", SDL_min(k, 200), s); TTF_SizeUTF8(f, line, &tw, NULL); }
        else memcpy(line, trial, sizeof line);
        most = SDL_max(most, tw);
        s += k;
        if (*s == '\n') { if (to) aiuto_text(to, f, line, x, y + n * lh, c, 0); n++; *line = 0; }
        if (!*s) break;
        s++;
    }
    if (to && *line) aiuto_text(to, f, line, x, y + n * lh, c, 0);
    if (wide) *wide = most;
    return n + (*line != 0);
}

#include "tasti.h"      /* the icons, and the page where the keys are tried */

/* the little picture in front of a line: "@t_gomma Gomma|cancella" takes art/t_gomma.png, and the words for the mouse get their mouse. Returns how wide it is */
AIUTO int aiuto_little(SDL_Surface *to, const char **say, int x, int y)
{
    static struct { char name[40]; SDL_Surface *s; } kept[24];
    static int nkept;
    char n[40];
    int m = !strncmp(*say, "Trascina", 8) ? 2 : !strncmp(*say, "Tasto destro", 12) ? 3 : !strncmp(*say, "Rotella", 7) ? 4 : !strncmp(*say, "Clic", 4) ? 1 : 0, i;
    if (m) { if (to) aiuto_mouse(to, m, x, y - 1, 24, 0x35104f, 0xf0a800); return m == 2 ? 50 : 32; }
    if (**say != '@') return 0;
    int k = (int)strcspn(*say + 1, " ");
    snprintf(n, sizeof n, "%.*s", SDL_min(k, 38), *say + 1);
    *say += 1 + k + ((*say)[1 + k] == ' ');
    if (!strncmp(n, "ic_", 3)) {                /* "@ic_gira Gira|...": a drawn icon; "@c_6fd38b Verde|...": a colour */
        static const struct { const char *n; int ic; } IC[] = {{"annulla", IC_ANNULLA}, {"rifai", IC_RIFAI}, {"copia", IC_COPIA}, {"incolla", IC_INCOLLA}, {"togli", IC_TOGLI}, {"gira", IC_GIRA}, {"specchio", IC_SPECCHIO}, {"matita", IC_MATITA}, {"idea", IC_IDEA}, {"lente", IC_LENTE}, {"colore", IC_COLORE}, {"immagine", IC_IMMAGINE},
            {"musica", IC_MUSICA}, {"piu", IC_PIU}, {"avanti", IC_AVANTI}, {"occhio", IC_OCCHIO}, {"stella", IC_STELLA}, {"tastiera", IC_TASTIERA}, {"mouse", IC_MOUSE}, {"casa", IC_CASA}, {"salva", IC_SALVA}, {"apri", IC_APRI}, {"si", IC_SI}, {"no", IC_NO}, {"testo", IC_TESTO}, {"play", IC_PLAY}, {"finestra", IC_FINESTRA}, {"scudo", IC_SCUDO}};
        for (size_t j = 0; to && j < SDL_arraysize(IC); j++) if (!strcmp(n + 3, IC[j].n)) aiuto_icon(to, IC[j].ic, x + 3, y - 1, 24, 0x7a35b0);
        return 36;
    }
    if (!strncmp(n, "c_", 2)) { if (to) aiuto_box(to, x + 3, y - 1, 24, 24, 6, 0, (Uint32)strtoul(n + 2, NULL, 16)); return 36; }
    for (i = 0; i < nkept && strcmp(kept[i].name, n); i++) { }
    if (i == nkept) {
        if (nkept == SDL_arraysize(kept)) return 0;
        char p[700];
        snprintf(p, sizeof p, "%s/art/%s.png", getenv("EEE_DIR") ? getenv("EEE_DIR") : "/usr/local/lib/eee", n);
        SDL_Surface *l = IMG_Load(p); strcpy(kept[i].name, n); kept[i].s = l ? SDL_ConvertSurfaceFormat(l, SDL_PIXELFORMAT_ARGB8888, 0) : NULL; SDL_FreeSurface(l); nkept++;
    }
    if (kept[i].s && to) { SDL_Rect r = {x, y - 5, 34, 34}; if (kept[i].s->w > kept[i].s->h) { r.h = 34 * kept[i].s->h / kept[i].s->w; r.y += (34 - r.h) / 2; } if (kept[i].s->w > 40) SDL_BlitScaled(kept[i].s, NULL, to, &r); else SDL_BlitSurface(kept[i].s, NULL, to, &r); }
    return 42;
}
/* like aiuto_para, but lines with a "|" are a table: the names on the left, what they do on the right. Gives the height in pixels */
AIUTO int aiuto_body(SDL_Surface *to, const char *s, int x, int y, int w, int *wide)
{
    int col = 0, tw, y0 = y, most = 0, little = 0;
    char a[80], b[300];
    if (!strchr(s, '|')) return aiuto_para(to, aiuto_f18, s, x, y, w, 25, 0x35104f, wide) * 25;
    for (const char *p = s; *p; ) {
        int n = (int)strcspn(p, "\n"), k = (int)strcspn(p, "|\n");
        if (p[k] == '|') { const char *q = a; snprintf(a, sizeof a, "%.*s", k, p); int l = aiuto_little(NULL, &q, 0, 0); little = SDL_max(little, l); TTF_SizeUTF8(aiuto_f18, q, &tw, NULL); col = SDL_max(col, tw); }
        p += n; if (*p) p++;
    }
    for (const char *p = s; *p; ) {
        int n = (int)strcspn(p, "\n"), k = (int)strcspn(p, "|\n");
        if (p[k] == '|') {
            snprintf(a, sizeof a, "%.*s", k, p); snprintf(b, sizeof b, "%.*s", n - k - 1, p + k + 1);
            const char *q = a;
            int all = little + col + 16;
            aiuto_little(to, &q, x, y);
            if (to) aiuto_text(to, aiuto_f18, q, x + little, y, 0x7a35b0, 0);
            y += SDL_max(little ? 29 : 0, aiuto_para(to, aiuto_f18, b, x + all, y, w - all, 23, 0x35104f, &tw) * 23) + 7;
            most = SDL_max(most, all + tw);
        } else { snprintf(b, sizeof b, "%.*s", n, p); y += aiuto_para(to, aiuto_f18, b, x, y, w, 25, 0x35104f, &tw) * 25 + 5; most = SDL_max(most, tw); }
        p += n; if (*p) p++;
    }
    if (wide) *wide = most;
    return y - y0;
}
/* the last page: every key and what it does */
AIUTO int aiuto_table(SDL_Surface *to, int x, int y)
{
    int two = aiuto_nkeys > 7, half = two ? (aiuto_nkeys + 1) / 2 : aiuto_nkeys, tw, cap = 0, y0 = y, low = y;
    for (int c = 0; c <= two; c++) {
        int cx = x + c * 342;
        y = y0; cap = 0;
        for (int i = c * half; i < SDL_min(aiuto_nkeys, (c + 1) * half); i++) { TTF_SizeUTF8(aiuto_f18, aiuto_keys[i].key, &tw, NULL); cap = SDL_max(cap, tw); }
        cap = SDL_min(cap + 22, 200);
        for (int i = c * half; i < SDL_min(aiuto_nkeys, (c + 1) * half); i++) {
            TTF_SizeUTF8(aiuto_f18, aiuto_keys[i].key, &tw, NULL);
            int n = aiuto_para(NULL, aiuto_f18, aiuto_keys[i].say, 0, 0, (two ? 330 : 540) - cap - 12, 21, 0, NULL), h = SDL_max(30, n * 21);
            if (to) {
                aiuto_box(to, cx, y + 2, tw + 22, 28, 8, 0, 0xc9b3e2); aiuto_box(to, cx, y, tw + 22, 27, 8, 0, 0xf1e8fb);
                aiuto_text(to, aiuto_f18, aiuto_keys[i].key, cx + 11, y + 2, 0x35104f, 0);
                aiuto_para(to, aiuto_f18, aiuto_keys[i].say, cx + cap + 12, y + (n == 1 ? 3 : 0), (two ? 330 : 540) - cap - 12, 21, 0x35104f, NULL);
            }
            y += h + 9;
        }
        low = SDL_max(low, y);
    }
    return low - y0;
}

AIUTO Uint32 aiuto_colour(void) { return (aiuto_over ? aiuto_known : !aiuto_known) ? 0xffd45c : 0xffffff; }
AIUTO void aiuto_button(SDL_Surface *to)
{
    aiuto_box(to, aiuto_x, aiuto_y, 44, 44, 22, 0, aiuto_colour());
    aiuto_text(to, aiuto_f28, "?", aiuto_x + 22, aiuto_y + 22 - TTF_FontHeight(aiuto_f28) / 2, 0x35104f, 1);
}
AIUTO int aiuto_in(int x, int y) { return x >= aiuto_x - 2 && y >= aiuto_y - 2 && x < aiuto_x + 46 && y < aiuto_y + 46; }
AIUTO void aiuto_rect(SDL_Rect r, const char *say) { if (aiuto_n < AIUTO_MAX) aiuto_tips[aiuto_n++] = (Tip){r, say, NULL, 0}; }
AIUTO void aiuto_key(const char *key, const char *say) { if (aiuto_nkeys < AIUTO_KEYS - 2) { aiuto_keys[aiuto_nkeys].key = key; aiuto_keys[aiuto_nkeys++].say = say; } }
AIUTO void aiuto_first(const char *page) { aiuto_page = page; }
AIUTO void aiuto_say(const char *say) { aiuto_rect((SDL_Rect){0, 0, 0, 0}, say); }
AIUTO void aiuto_example(const char *pics, const char *say) { aiuto_say(say); if (aiuto_n) aiuto_tips[aiuto_n - 1].pic = pics; }
AIUTO void aiuto_area(int x, int y, int w, int h, const char *say) { aiuto_rect((SDL_Rect){x, y, w, h}, say); }
#define aiuto_item(k, a, s) do { SDL_Rect u_ = {0, 0, 0, 0}; \
    for (int i_ = 0; i_ < nitems; i_++) if ((int)items[i_].kind == (int)(k) && ((a) < 0 || (int)items[i_].arg == (a))) { if (u_.w) SDL_UnionRect(&u_, &items[i_].r, &u_); else u_ = items[i_].r; } \
    if (u_.w) aiuto_rect(u_, s); } while (0)
/* before a finished picture goes to the screen. Returns 1 when the button had to be drawn (it was covered, or has a new colour) */
AIUTO int aiuto_frame(void)
{
    int x, y;
    SDL_Surface *s = aiuto_win ? SDL_GetWindowSurface(aiuto_win) : NULL;
    if (!aiuto_tell || aiuto_open || !s) return 0;
    aiuto_n = aiuto_nkeys = aiuto_due = 0; aiuto_page = NULL;
    aiuto_tell();
    if (!aiuto_n && !aiuto_nkeys) return 0;
    if (!aiuto_begun && !aiuto_page) aiuto_page = "";
    aiuto_begun = 1;
    aiuto_due = aiuto_page && !(getenv("EEE_NOTOUR") && *getenv("EEE_NOTOUR")) && !aiuto_visited(aiuto_page, 0);
    if (aiuto_known < 0) aiuto_file(0);
    SDL_GetMouseState(&x, &y);
    aiuto_over = aiuto_in(x, y);
    Uint32 now = ((Uint32 *)((Uint8 *)s->pixels + (aiuto_y + 4) * s->pitch))[aiuto_x + 22];
    if ((now & 0xffffff) == aiuto_colour()) return 0;
    aiuto_button(s);
    return 1;
}
AIUTO void aiuto_card_draw(SDL_Surface *s);
AIUTO void aiuto_rects(SDL_Window *w, const SDL_Rect *r, int n)     /* a game that shows only what moved */
{
    if (aiuto_frame()) SDL_UpdateWindowSurfaceRects(w, &(SDL_Rect){aiuto_x, aiuto_y, 44, 44}, 1);
    SDL_UpdateWindowSurfaceRects(w, r, n);
    if (card_.up && !aiuto_open && w == aiuto_win && card_.below) {     /* the pointer card stays on top of what moves behind it */
        SDL_Surface *s = SDL_GetWindowSurface(w);
        SDL_Rect q, at = card_.at;
        int hit = 0;
        for (int i = 0; s && i < n; i++) if (SDL_IntersectRect(&r[i], &card_.at, &q)) { SDL_BlitSurface(s, &q, card_.below, &(SDL_Rect){q.x - at.x, q.y - at.y, 0, 0}); hit = 1; }
        if (hit) { SDL_BlitSurface(card_.below, NULL, s, &at); aiuto_card_draw(s); card_.mixed = 1; SDL_UpdateWindowSurfaceRects(w, &card_.at, 1); }
    }
}

AIUTO void aiuto_show(SDL_Surface *clear, SDL_Surface *dark, int k, SDL_Rect hit[3], int on, SDL_Surface *pic)
{
    SDL_Surface *s = SDL_GetWindowSurface(aiuto_win);
    const Tip *t = &aiuto_tips[k];
    char n[40];
    int wide = 0, bw, first = !k, x, y, h, ph = pic ? pic->h + 14 : 0, body;
    if (!s) return;
    SDL_BlitSurface(dark, NULL, s, NULL);
    if (t->r.w) {
        SDL_Rect r = t->r;
        SDL_BlitSurface(clear, &r, s, &(SDL_Rect){t->r.x, t->r.y, 0, 0});
        aiuto_box(s, t->r.x - 5, t->r.y - 5, t->r.w + 10, t->r.h + 10, SDL_min(18, (SDL_min(t->r.w, t->r.h) + 10) / 2.), 4, 0xffd45c);
    }
    if (t->keys) { body = 34 + aiuto_table(NULL, 0, 0); wide = aiuto_nkeys > 7 ? 672 : 540; first = 0; }
    else body = aiuto_body(NULL, t->say, 0, 0, strchr(t->say, '|') ? 440 : 380, &wide);
    bw = SDL_max(SDL_max(wide, 300), pic ? pic->w : 0) + 44;
    h = 18 + (first ? 34 : 0) + ph + body + 12 + 40 + 14;
    x = t->r.w ? t->r.x + t->r.w / 2 - bw / 2 : (s->w - bw) / 2;
    y = t->r.w ? t->r.y + t->r.h + 14 : (s->h - h) / 2;
    if (y + h > s->h - 6) y = t->r.y - h - 14;            /* below, above, or beside what it is about */
    if (y < 6) {
        y = SDL_clamp(t->r.y + t->r.h / 2 - h / 2, 8, s->h - h - 8);
        if (t->r.x + t->r.w + 14 + bw <= s->w - 6) x = t->r.x + t->r.w + 14;
        else if (t->r.x - 14 - bw >= 6) x = t->r.x - 14 - bw;
        else { x = t->r.x + t->r.w / 2 < s->w / 2 ? s->w - bw - 8 : 8; y = s->h - h - 8; }      /* a big part: the bubble goes over its edge */
    }
    x = SDL_clamp(x, 8, s->w - bw - 8);
    if (y < 62 && x + bw > s->w - 66) x = s->w - 66 - bw;       /* not under the cross */
    aiuto_box(s, x, y, bw, h, 18, 0, 0xffffff);
    int ty = y + 18;
    if (first) { aiuto_text(s, aiuto_f20, aiuto_title ? aiuto_title : aiuto_name, x + 22, ty - 2, 0x7a35b0, 0); ty += 34; }
    if (pic) SDL_BlitSurface(pic, NULL, s, &(SDL_Rect){x + (bw - pic->w) / 2, ty, 0, 0});
    if (t->keys) { aiuto_text(s, aiuto_f20, "Tasti e mouse", x + 22, ty - 2, 0x7a35b0, 0); aiuto_table(s, x + 22, ty + 34); }
    else aiuto_body(s, t->say, x + 22, ty + ph, strchr(t->say, '|') ? 440 : 380, NULL);
    int by = y + h - 54;
    hit[0] = (SDL_Rect){x + bw - 22 - 116, by, 116, 40};                /* go on */
    hit[1] = k ? (SDL_Rect){hit[0].x - 52, by, 40, 40} : (SDL_Rect){0, 0, 0, 0};    /* back */
    hit[2] = (SDL_Rect){s->w - 56, 12, 44, 44};                         /* close */
    if (t->r.w && t->r.x + t->r.w > hit[2].x - 8 && t->r.y < 60) hit[2].x = t->r.x > 200 ? 12 : hit[2].x;
    if (hit[2].x < 100 && t->r.x < 62) hit[2].y = s->h - 56;
    aiuto_box(s, hit[0].x, by, 116, 40, 20, 0, on == 0 ? 0x35104f : 0xffd45c);
    aiuto_text(s, aiuto_f18, k == aiuto_n - 1 ? "Ho capito" : "Avanti", hit[0].x + 58, by + 9, on == 0 ? 0xffffff : 0x35104f, 1);
    if (k) {
        aiuto_box(s, hit[1].x, by, 40, 40, 20, 0, on == 1 ? 0xffd45c : 0xf1e8fb);
        for (int i = 0; i <= 14; i++) aiuto_box(s, hit[1].x + 15 + abs(i - 7), by + 12 + i, 3, 3, 1.5, 0, 0x35104f);
    }
    if (aiuto_n > 1) { snprintf(n, sizeof n, "%d di %d", k + 1, aiuto_n); aiuto_text(s, aiuto_f18, n, x + 22, by + 9, 0x8a6aa8, 0); }
    if (k < aiuto_n - 1) {
        aiuto_box(s, hit[2].x, hit[2].y, 44, 44, 22, 0, on == 2 ? 0xffd45c : 0xffffff);
        for (int i = 0; i <= 28; i++) { aiuto_box(s, hit[2].x + 13 + i * .55, hit[2].y + 13 + i * .55, 3, 3, 1.5, 0, 0x35104f); aiuto_box(s, hit[2].x + 28.4 - i * .55, hit[2].y + 13 + i * .55, 3, 3, 1.5, 0, 0x35104f); }
    } else hit[2].w = 0;
    SDL_UpdateWindowSurface(aiuto_win);
}

AIUTO SDL_Surface *aiuto_picture(const char *pics, int which)       /* the picture number "which" of a list of names */
{
    char p[700], n[60];
    int all = 1, k = 0;
    for (const char *c = pics; *c; c++) all += *c == ' ';
    for (const char *c = pics; k < which % all; c++) if (*c == ' ') { k++; pics = c + 1; }
    snprintf(n, sizeof n, "%.*s", (int)strcspn(pics, " "), pics);
    snprintf(p, sizeof p, "%s/art/%s.png", getenv("EEE_DIR") ? getenv("EEE_DIR") : "/usr/local/lib/eee", n);
    return IMG_Load(p);
}
AIUTO void aiuto_run(int alone)                 /* alone: it opens by itself, the first time */
{
    SDL_Surface *s = SDL_GetWindowSurface(aiuto_win), *clear, *dark;
    Uint32 from = SDL_GetTicks(), touched = from;
    SDL_Event ev;
    SDL_Rect hit[3] = {{0, 0, 0, 0}};
    int k = 0, on = -1, go = 1, again = 1;
    if (!s || (!aiuto_n && !aiuto_nkeys) || aiuto_open) return;
    card_.up = 0; card_.since = 0;
    if (alone) aiuto_visited(aiuto_page, 1);
    alone = alone && !*aiuto_page;
    aiuto_due = 0;
    if (aiuto_before) { aiuto_before(); aiuto_due = 0; }
    if (aiuto_nkeys) {
        int esc = 0;
        for (int i = 0; i < aiuto_nkeys; i++) esc |= !strcmp(aiuto_keys[i].key, "Esc");
        if (!esc && aiuto_nkeys < AIUTO_KEYS) { aiuto_keys[aiuto_nkeys].key = "Esc"; aiuto_keys[aiuto_nkeys++].say = "torna indietro"; }
        if (aiuto_nkeys < AIUTO_KEYS) { aiuto_keys[aiuto_nkeys].key = "F1"; aiuto_keys[aiuto_nkeys++].say = "apre questa guida"; }
        if (aiuto_n < AIUTO_MAX) aiuto_tips[aiuto_n++] = (Tip){{0, 0, 0, 0}, "", NULL, 1};
    }
    if (alone) aiuto_area(aiuto_x, aiuto_y, 44, 44, "Ti serve ancora aiuto? Clicca qui quando vuoi: ogni pagina ha la sua guida.");
    SDL_Surface *pic = NULL;
    int shown = -1, turn = 0;
    aiuto_open = 1;
    if (!aiuto_known) aiuto_file(1);
    clear = SDL_ConvertSurface(s, s->format, 0); dark = SDL_ConvertSurface(s, s->format, 0);
    SDL_Cursor *was = SDL_GetCursor(); SDL_SetCursor(SDL_GetDefaultCursor());
    if (clear && dark) {
        for (int y = 0; y < dark->h; y++) { Uint32 *o = (Uint32 *)((Uint8 *)dark->pixels + y * dark->pitch); for (int x = 0; x < dark->w; x++) o[x] = 0xff000000 | (o[x] >> 2 & 0x3f3f3f); }
        while (go) {
            if (aiuto_tips[k].keys) {                               /* the list of actions and keys */
                int to = aiuto_prova(k > 0);
                k += to; again = 1; on = -1;
                if (k >= aiuto_n) break;
                continue;
            }
            if (shown != k) { turn = 0; shown = k; SDL_FreeSurface(pic); pic = aiuto_tips[k].pic ? aiuto_picture(aiuto_tips[k].pic, 0) : NULL; }
            if (again) aiuto_show(clear, dark, k, hit, on, pic);
            again = 0;
            if (aiuto_quiet && SDL_GetTicks() - touched > aiuto_quiet) break;
            if (!SDL_WaitEventTimeout(&ev, 1000)) {
                const char *l = aiuto_tips[k].pic;
                if (l && strchr(l, ' ')) { SDL_FreeSurface(pic); pic = aiuto_picture(l, ++turn); again = 1; }
                continue;
            }
            if (ev.type == SDL_KEYDOWN || ev.type == SDL_MOUSEBUTTONDOWN) touched = SDL_GetTicks();
            int step = 0, h = -1;
            switch (ev.type) {
                case SDL_QUIT: SDL_PushEvent(&ev); go = 0; break;
                case SDL_WINDOWEVENT: again = 1; break;
                case SDL_KEYDOWN: switch (ev.key.keysym.sym) {
                    case SDLK_ESCAPE: case SDLK_F1: go = 0; break;
                    case SDLK_RIGHT: case SDLK_SPACE: case SDLK_RETURN: case SDLK_KP_ENTER: step = 1; break;
                    case SDLK_LEFT: case SDLK_BACKSPACE: step = -1; break;
                } break;
                case SDL_MOUSEMOTION: case SDL_MOUSEBUTTONDOWN:
                    for (int i = 0; i < 3; i++) if (hit[i].w && SDL_PointInRect(&(SDL_Point){ev.motion.x, ev.motion.y}, &hit[i])) h = i;
                    if (ev.type == SDL_MOUSEMOTION) { if (h != on) { on = h; again = 1; } }
                    else if (ev.button.button == SDL_BUTTON_LEFT) { if (h == 2) go = 0; else step = h == 1 ? -1 : 1; }     /* a click anywhere goes on */
            }
            if (step) { k = SDL_max(0, k + step); again = 1; on = -1; if (k >= aiuto_n) go = 0; }
        }
        if ((s = SDL_GetWindowSurface(aiuto_win))) { SDL_BlitSurface(clear, NULL, s, NULL); SDL_UpdateWindowSurface(aiuto_win); }
    }
    SDL_FreeSurface(pic);
    SDL_SetCursor(was);
    SDL_FreeSurface(clear); SDL_FreeSurface(dark);
    aiuto_gone += SDL_GetTicks() - from;
    aiuto_open = 0;
}
/* ---- the card: the pointer rests on a tool and a card says what it is.
   aiuto_cards = my_cards;   int my_cards(int x, int y)  calls aiuto_card(rect, picture or NULL, "Secchiello", "Riempie lo spazio che clicchi", "Ctrl + Z" or NULL) for the tool under the pointer and returns 1 */
static int (*aiuto_cards)(int x, int y);
AIUTO void aiuto_card(SDL_Rect r, const char *pic, const char *name, const char *say, const char *key) { card_.r = r; card_.pic = pic; card_.name = name; card_.say = say; card_.key = key; }
AIUTO void aiuto_card_draw(SDL_Surface *s)      /* over a page that has just been drawn */
{
    int wide = 0, tw, lines = card_.say ? aiuto_para(NULL, aiuto_f18, card_.say, 0, 0, 280, 22, 0, &wide) : 0, left = card_.pic ? 50 : 0, kw = 0, x, y, w, h;
    TTF_SizeUTF8(aiuto_f20, card_.name, &tw, NULL);
    if (card_.key) { TTF_SizeUTF8(aiuto_f18, card_.key, &kw, NULL); kw += 32; }
    w = SDL_max(wide, tw + kw) + left + 30; h = 24 + 24 + lines * 22;
    x = card_.r.x + card_.r.w + 8; y = card_.r.y + card_.r.h / 2 - h / 2;                    /* beside a tool of the left side, under the bar, or left of the right side */
    if (card_.r.y < 60) { x = card_.r.x + card_.r.w / 2 - w / 2; y = card_.r.y + card_.r.h + 8; }
    else if (x + w > s->w - 6 && card_.r.y < 116) { x = card_.r.x + card_.r.w / 2 - w / 2; y = card_.r.y + card_.r.h + 8; }
    else if (x + w > s->w - 6) x = card_.r.x - w - 8;
    x = SDL_clamp(x, 6, s->w - w - 6); y = SDL_clamp(y, 6, s->h - h - 6);
    card_.at = (SDL_Rect){x - 3, y - 3, w + 6, h + 6};
    SDL_FreeSurface(card_.below);
    card_.below = SDL_CreateRGBSurfaceWithFormat(0, w + 6, h + 6, 32, s->format->format);
    if (card_.below) SDL_BlitSurface(s, &card_.at, card_.below, NULL);
    aiuto_box(s, x - 3, y - 3, w + 6, h + 6, 17, 0, 0xffd45c);
    aiuto_box(s, x, y, w, h, 14, 0, 0x22093a);
    if (card_.pic) { char n[60]; const char *q = n; snprintf(n, sizeof n, "@%s ", card_.pic); aiuto_little(s, &q, x + 12, y + h / 2 - 12); }
    aiuto_text(s, aiuto_f20, card_.name, x + 14 + left, y + 11, 0xffd45c, 0);
    if (card_.key) { aiuto_box(s, x + w - kw - 2, y + 11, kw - 8, 25, 7, 0, 0xffffff); aiuto_text(s, aiuto_f18, card_.key, x + w - kw + 6, y + 12, 0x35104f, 0); }
    if (lines) aiuto_para(s, aiuto_f18, card_.say, x + 14 + left, y + 38, 280, 22, 0xffffff, NULL);
}
AIUTO void aiuto_card_off(void)
{
    SDL_Surface *s = card_.up ? SDL_GetWindowSurface(aiuto_win) : NULL;
    if (s && card_.below) { SDL_Rect r = card_.at; SDL_BlitSurface(card_.below, NULL, s, &r); SDL_UpdateWindowSurfaceRects(aiuto_win, &card_.at, 1); }
    if (card_.up && card_.mixed) SDL_PushEvent(&(SDL_Event){.window = {.type = SDL_WINDOWEVENT, .event = SDL_WINDOWEVENT_EXPOSED}});         /* a whole new page, to be sure */
    card_.mixed = 0;
    card_.up = 0;
}
AIUTO void aiuto_card_look(const SDL_Event *ev) /* any event: the card goes away, or its clock starts again */
{
    if (!aiuto_cards) return;
    if (ev->type == SDL_MOUSEMOTION) {
        card_.x = ev->motion.x; card_.y = ev->motion.y;
        if (card_.up && SDL_PointInRect(&(SDL_Point){card_.x, card_.y}, &card_.r)) return;
        aiuto_card_off();
        card_.since = ev->motion.state ? 0 : SDL_GetTicks();
    } else if (ev->type == SDL_MOUSEBUTTONDOWN || ev->type == SDL_KEYDOWN || ev->type == SDL_MOUSEWHEEL) { aiuto_card_off(); card_.since = 0; }
}
AIUTO void aiuto_card_due(void)
{
    SDL_Surface *s;
    if (!aiuto_cards || card_.up || aiuto_open || !card_.since || SDL_GetTicks() - card_.since < 650) return;
    card_.since = 0;
    if (aiuto_cards(card_.x, card_.y) && (s = SDL_GetWindowSurface(aiuto_win))) { aiuto_card_draw(s); card_.up = 1; SDL_UpdateWindowSurfaceRects(aiuto_win, &card_.at, 1); }
}
/* looks at every event before the app does */
AIUTO int aiuto_look(SDL_Event *ev)
{
    int open = 0;
    if ((!aiuto_n && !aiuto_nkeys) || aiuto_open) return 1;
    if (ev->type == SDL_KEYDOWN && ev->key.keysym.sym == SDLK_F1) open = !ev->key.repeat && !SDL_GetMouseState(NULL, NULL);
    else if (ev->type == SDL_MOUSEBUTTONDOWN && ev->button.button == SDL_BUTTON_LEFT) open = aiuto_in(ev->button.x, ev->button.y);
    else if (ev->type == SDL_MOUSEMOTION && !ev->motion.state && aiuto_in(ev->motion.x, ev->motion.y) != aiuto_over) {
        SDL_Surface *s = SDL_GetWindowSurface(aiuto_win);
        aiuto_over = !aiuto_over;
        if (s) { aiuto_button(s); SDL_UpdateWindowSurfaceRects(aiuto_win, &(SDL_Rect){aiuto_x, aiuto_y, 44, 44}, 1); }
    }
    if (!open) return 1;
    aiuto_run(0);
    ev->type = SDL_WINDOWEVENT; ev->window.event = SDL_WINDOWEVENT_EXPOSED;
    return 1;
}
AIUTO int aiuto_alone(SDL_Event *ev)            /* a screen that is seen for the first time */
{
    if (!aiuto_due || aiuto_open) return 0;
    aiuto_run(1);
    memset(ev, 0, sizeof *ev);
    ev->type = SDL_WINDOWEVENT; ev->window.event = SDL_WINDOWEVENT_EXPOSED;
    return 1;
}
AIUTO int aiuto_poll(SDL_Event *ev)
{
    if (ev && aiuto_alone(ev)) return 1;
    if (!SDL_PollEvent(ev)) { aiuto_card_due(); return 0; }
    aiuto_card_look(ev);
    return aiuto_look(ev);
}
AIUTO int aiuto_wait(SDL_Event *ev, int ms)
{
    if (aiuto_alone(ev)) return 1;
    int got = 0, first = aiuto_cards && card_.since && !card_.up && !aiuto_open ? SDL_clamp(660 - (int)(SDL_GetTicks() - card_.since), 1, 660) : 0;
    if (first && first < ms) { got = SDL_WaitEventTimeout(ev, first); ms -= first; if (!got) aiuto_card_due(); }
    else if (first) aiuto_card_due();
    if (!got) got = SDL_WaitEventTimeout(ev, ms);
    if (!got) return 0;
    aiuto_card_look(ev);
    return aiuto_look(ev);
}
#define SDL_PollEvent(e) aiuto_poll(e)
#define SDL_WaitEventTimeout(e, ms) aiuto_wait(e, ms)
#define SDL_UpdateWindowSurfaceRects(...) aiuto_rects(__VA_ARGS__)
AIUTO void aiuto_all(SDL_Window *w)             /* a whole new page: the card stays on top of it */
{
    aiuto_frame();
    if (card_.up && !aiuto_open && w == aiuto_win) { SDL_Surface *s = SDL_GetWindowSurface(w); if (s && aiuto_cards && aiuto_cards(card_.x, card_.y)) aiuto_card_draw(s); else card_.up = 0; }
    SDL_UpdateWindowSurface(w);
}
#define SDL_UpdateWindowSurface(w) aiuto_all(w)
#define SDL_GetTicks() aiuto_ticks()
#endif
