/* aiuto.h: the "?" button, the same in every app and menu. A click on it, or F1, darkens the real screen and lights up
   one part at a time, with a few words in a bubble. It needs only SDL and SDL_ttf.
     aiuto_init(window, font28, font20, font18, "Name")   once at the start (kit_start does it)
     aiuto_tell = help;                                    help() says what there is to know on the screen of this moment:
         aiuto_say("The aim, in the middle");
         aiuto_area(x, y, w, h, "About this part");
         aiuto_item(K_LEVEL, -1, "About these buttons");   finds them in items[]; left out when they are not on the screen
     A screen where help() says nothing has no "?".
   The rest works by itself: SDL_UpdateWindowSurface draws the "?" on top, the waiting for events looks for a click on it,
   and after the help the app just gets "draw again" (SDL_WINDOWEVENT). SDL_GetTicks stands still meanwhile, so no game goes on. */
#ifndef AIUTO_H
#define AIUTO_H
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define AIUTO static __attribute__((unused))
typedef struct { SDL_Rect r; const char *say; } Tip;
#define AIUTO_MAX 14

static Uint32 aiuto_gone;                       /* how long the help has been open, all together */
static SDL_Window *aiuto_win;
static TTF_Font *aiuto_f28, *aiuto_f20, *aiuto_f18;
static const char *aiuto_name = "";
static Tip aiuto_tips[AIUTO_MAX];
static void (*aiuto_tell)(void);
static int aiuto_n, aiuto_x = 146, aiuto_y = 10, aiuto_over, aiuto_known = -1, aiuto_open;
static Uint32 aiuto_quiet;                      /* the launcher sets it: closes by itself after so many ms without a key or a click, so the parents' time limit goes on */
static void (*aiuto_before)(void);              /* set by an app that must stop its music first */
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

AIUTO Uint32 aiuto_colour(void) { return (aiuto_over ? aiuto_known : !aiuto_known) ? 0xffd45c : 0xffffff; }
AIUTO void aiuto_button(SDL_Surface *to)
{
    aiuto_box(to, aiuto_x, aiuto_y, 44, 44, 22, 0, aiuto_colour());
    aiuto_text(to, aiuto_f28, "?", aiuto_x + 22, aiuto_y + 22 - TTF_FontHeight(aiuto_f28) / 2, 0x35104f, 1);
}
AIUTO int aiuto_in(int x, int y) { return x >= aiuto_x - 2 && y >= aiuto_y - 2 && x < aiuto_x + 46 && y < aiuto_y + 46; }
AIUTO void aiuto_rect(SDL_Rect r, const char *say) { if (aiuto_n < AIUTO_MAX) aiuto_tips[aiuto_n++] = (Tip){r, say}; }
AIUTO void aiuto_say(const char *say) { aiuto_rect((SDL_Rect){0, 0, 0, 0}, say); }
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
    aiuto_n = 0;
    aiuto_tell();
    if (!aiuto_n) return 0;
    if (aiuto_known < 0) aiuto_file(0);
    SDL_GetMouseState(&x, &y);
    aiuto_over = aiuto_in(x, y);
    Uint32 now = ((Uint32 *)((Uint8 *)s->pixels + (aiuto_y + 4) * s->pitch))[aiuto_x + 22];
    if ((now & 0xffffff) == aiuto_colour()) return 0;
    aiuto_button(s);
    return 1;
}
AIUTO void aiuto_rects(SDL_Window *w, const SDL_Rect *r, int n)     /* a game that shows only what moved */
{
    if (aiuto_frame()) SDL_UpdateWindowSurfaceRects(w, &(SDL_Rect){aiuto_x, aiuto_y, 44, 44}, 1);
    SDL_UpdateWindowSurfaceRects(w, r, n);
}

AIUTO void aiuto_show(SDL_Surface *clear, SDL_Surface *dark, int k, SDL_Rect hit[3], int on)
{
    SDL_Surface *s = SDL_GetWindowSurface(aiuto_win);
    const Tip *t = &aiuto_tips[k];
    char n[40];
    int wide, bw, lines, first = !k, x, y, h;
    if (!s) return;
    SDL_BlitSurface(dark, NULL, s, NULL);
    if (t->r.w) {
        SDL_Rect r = t->r;
        SDL_BlitSurface(clear, &r, s, &(SDL_Rect){t->r.x, t->r.y, 0, 0});
        aiuto_box(s, t->r.x - 5, t->r.y - 5, t->r.w + 10, t->r.h + 10, SDL_min(18, (SDL_min(t->r.w, t->r.h) + 10) / 2.), 4, 0xffd45c);
    }
    lines = aiuto_para(NULL, aiuto_f18, t->say, 0, 0, 380, 25, 0, &wide);
    bw = SDL_max(wide, 300) + 44;
    h = 18 + (first ? 34 : 0) + lines * 25 + 12 + 40 + 14;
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
    if (first) { aiuto_text(s, aiuto_f20, aiuto_name, x + 22, ty - 2, 0x7a35b0, 0); ty += 34; }
    aiuto_para(s, aiuto_f18, t->say, x + 22, ty, 380, 25, 0x35104f, NULL);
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

AIUTO void aiuto_run(void)
{
    SDL_Surface *s = SDL_GetWindowSurface(aiuto_win), *clear, *dark;
    Uint32 from = SDL_GetTicks(), touched = from;
    SDL_Event ev;
    SDL_Rect hit[3] = {{0, 0, 0, 0}};
    int k = 0, on = -1, go = 1, again = 1;
    if (!s || !aiuto_n || aiuto_open) return;
    if (aiuto_before) aiuto_before();
    aiuto_open = 1;
    if (!aiuto_known) aiuto_file(1);
    clear = SDL_ConvertSurface(s, s->format, 0); dark = SDL_ConvertSurface(s, s->format, 0);
    SDL_Cursor *was = SDL_GetCursor(); SDL_SetCursor(SDL_GetDefaultCursor());
    if (clear && dark) {
        for (int y = 0; y < dark->h; y++) { Uint32 *o = (Uint32 *)((Uint8 *)dark->pixels + y * dark->pitch); for (int x = 0; x < dark->w; x++) o[x] = 0xff000000 | (o[x] >> 2 & 0x3f3f3f); }
        while (go) {
            if (again) aiuto_show(clear, dark, k, hit, on);
            again = 0;
            if (aiuto_quiet && SDL_GetTicks() - touched > aiuto_quiet) break;
            if (!SDL_WaitEventTimeout(&ev, 1000)) continue;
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
    SDL_SetCursor(was);
    SDL_FreeSurface(clear); SDL_FreeSurface(dark);
    aiuto_gone += SDL_GetTicks() - from;
    aiuto_open = 0;
}
/* looks at every event before the app does */
AIUTO int aiuto_look(SDL_Event *ev)
{
    int open = 0;
    if (!aiuto_n) return 1;
    if (ev->type == SDL_KEYDOWN && ev->key.keysym.sym == SDLK_F1) open = !ev->key.repeat && !SDL_GetMouseState(NULL, NULL);
    else if (ev->type == SDL_MOUSEBUTTONDOWN && ev->button.button == SDL_BUTTON_LEFT) open = aiuto_in(ev->button.x, ev->button.y);
    else if (ev->type == SDL_MOUSEMOTION && !ev->motion.state && aiuto_in(ev->motion.x, ev->motion.y) != aiuto_over) {
        SDL_Surface *s = SDL_GetWindowSurface(aiuto_win);
        aiuto_over = !aiuto_over;
        if (s) { aiuto_button(s); SDL_UpdateWindowSurfaceRects(aiuto_win, &(SDL_Rect){aiuto_x, aiuto_y, 44, 44}, 1); }
    }
    if (!open) return 1;
    aiuto_run();
    ev->type = SDL_WINDOWEVENT; ev->window.event = SDL_WINDOWEVENT_EXPOSED;
    return 1;
}
AIUTO int aiuto_poll(SDL_Event *ev) { return SDL_PollEvent(ev) && aiuto_look(ev); }
AIUTO int aiuto_wait(SDL_Event *ev, int ms) { return SDL_WaitEventTimeout(ev, ms) && aiuto_look(ev); }
#define SDL_PollEvent(e) aiuto_poll(e)
#define SDL_WaitEventTimeout(e, ms) aiuto_wait(e, ms)
#define SDL_UpdateWindowSurfaceRects(...) aiuto_rects(__VA_ARGS__)
#define SDL_UpdateWindowSurface(w) (aiuto_frame(), SDL_UpdateWindowSurface(w))
#define SDL_GetTicks() aiuto_ticks()
#endif
