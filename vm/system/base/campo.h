/* campo.h: a place to write in, of one or more lines. Include it after kit.h (and aiuto.h, which comes with it).
       static Campo c = {.t = buffer, .max = sizeof buffer, .r = {x, y, w, h}, .ghost = "Scrivi qui…", .lh = 26};
       campo_draw(&c, is it the one in use)      on scr; the ghost words are there only while it is empty
       campo_click(&c, x, y, drag)               the mouse: puts the cursor there; with drag it chooses letters
       campo_text(&c, ev.text.text)              what was typed
       campo_key(&c, &ev.key)                    1 when the key was used. Enter is used only with .lines = 1
   Ctrl + A, C, X, V, Z, Y work as in Scrivi (C and V only with words, between the programs that use campo.h). */
#ifndef CAMPO_H
#define CAMPO_H
#include "kit.h"
typedef struct { char *t; int max; SDL_Rect r; const char *ghost; int lh, lines; TTF_Font *f; int car, anc, top; int changed; } Campo;
enum { CAMPO_L = 200, CAMPO_N = 120, CAMPO_U = 24 };      /* lines; line ends that can be typed; steps back */
static struct { Campo *c; char *t[CAMPO_U]; int car[CAMPO_U], n, at; Uint32 when; int kind; } campo_u;      /* the steps of the field in use */

KIT int campo_back(const char *t, int i) { if (i > 0) do i--; while (i > 0 && (t[i] & 0xC0) == 0x80); return i; }
KIT int campo_on(const char *t, int i) { if (t[i]) do i++; while ((t[i] & 0xC0) == 0x80); return i; }
KIT int campo_w(Campo *c, int a, int b) { char s[700]; int w = 0; b = SDL_min(b, a + (int)sizeof s - 1); if (b <= a) return 0; memcpy(s, c->t + a, (size_t)(b - a)); s[b - a] = 0; TTF_SizeUTF8(c->f, s, &w, NULL); return w; }
/* the lines: a[i] is the first letter of line i, a[n] the end */
KIT int campo_lines(Campo *c, int a[CAMPO_L + 1])
{
    int n = 0, i = 0, w = c->r.w - 24;
    if (!c->f) c->f = f18;
    a[0] = 0;
    while (c->t[i] && n < CAMPO_L - 1) {
        int start = i, cut = -1, run = 0;
        while (c->t[i] && c->t[i] != '\n') {
            int j = campo_on(c->t, i);
            run += campo_w(c, i, j);              /* letter by letter: a long text stays quick */
            if (c->t[i] == ' ') cut = j;
            else if (c->lh && run > w && i > start) { i = cut > start ? cut : i; goto next; }
            i = j;
        }
        if (!c->t[i]) break;
        i++;
next:   a[++n] = i;
    }
    a[n + 1] = (int)strlen(c->t);
    return n + 1;
}
KIT int campo_line_of(Campo *c, int a[], int n, int p) { int l = 0; (void)c; while (l + 1 < n && p >= a[l + 1]) l++; return l; }
KIT void campo_draw(Campo *c, int on)
{
    int a[CAMPO_L + 2], n = campo_lines(c, a), fit = SDL_max(1, (c->r.h - 16) / c->lh), l = campo_line_of(c, a, n, c->car), lo = SDL_min(c->car, c->anc), hi = SDL_max(c->car, c->anc);
    char s[700];
    if (on) { if (l < c->top) c->top = l; if (l >= c->top + fit) c->top = l - fit + 1; }
    c->top = SDL_clamp(c->top, 0, SDL_max(0, n - fit));
    aiuto_box(scr, c->r.x - 3, c->r.y - 3, c->r.w + 6, c->r.h + 6, 15, 0, on ? 0x8a55f0 : 0xdccff0);
    aiuto_box(scr, c->r.x, c->r.y, c->r.w, c->r.h, 12, 0, 0xffffff);
    int y0 = c->r.y + (fit == 1 ? (c->r.h - c->lh) / 2 : 8);
    if (!*c->t && c->ghost) aiuto_para(scr, c->f, c->ghost, c->r.x + 12, y0, c->r.w - 24, c->lh, 0xa99abf, NULL);
    for (int i = c->top; i < n && i < c->top + fit; i++) {
        int y = y0 + (i - c->top) * c->lh, e = a[i + 1];
        while (e > a[i] && c->t[e - 1] == '\n') e--;
        if (on && lo < a[i + 1] && hi > a[i] && lo != hi) { int x0 = campo_w(c, a[i], SDL_max(lo, a[i])), x1 = campo_w(c, a[i], SDL_min(hi, e)); box(scr, (SDL_Rect){c->r.x + 12 + x0, y, SDL_max(4, x1 - x0), c->lh - 2}, 0xe0cdf7); }
        snprintf(s, sizeof s, "%.*s", SDL_min(e - a[i], (int)sizeof s - 1), c->t + a[i]);
        aiuto_text(scr, c->f, s, c->r.x + 12, y, 0x35104f, 0);
    }
    if (on && lo == hi) box(scr, (SDL_Rect){c->r.x + 12 + campo_w(c, a[l], c->car), y0 + (l - c->top) * c->lh, 2, c->lh - 3}, 0xe23c36);
}
KIT void campo_click(Campo *c, int x, int y, int drag)
{
    int a[CAMPO_L + 2], n = campo_lines(c, a), l = SDL_clamp(c->top + (y - c->r.y - 8) / c->lh, 0, n - 1), e = a[l + 1], i = a[l];
    if (l + 1 < n && e > a[l]) e = campo_back(c->t, e);
    for (; i < e; ) { int j = campo_on(c->t, i); if (c->r.x + 12 + (campo_w(c, a[l], i) + campo_w(c, a[l], j)) / 2 > x) break; i = j; }
    c->car = i; if (!drag) c->anc = i;
}
KIT void campo_step(Campo *c, int kind)         /* before a change; letters typed one after the other are one step */
{
    Uint32 t = SDL_GetTicks();
    if (campo_u.c != c) { for (int i = 0; i < CAMPO_U; i++) { free(campo_u.t[i]); campo_u.t[i] = NULL; } campo_u.c = c; campo_u.n = campo_u.at = 0; }
    c->changed = 1;
    if (kind && kind == campo_u.kind && campo_u.n && campo_u.at == campo_u.n && t - campo_u.when < 1200) { campo_u.when = t; return; }
    for (int i = campo_u.at; i < campo_u.n; i++) { free(campo_u.t[i]); campo_u.t[i] = NULL; }
    campo_u.n = campo_u.at;
    if (campo_u.n == CAMPO_U - 1) { free(campo_u.t[0]); memmove(campo_u.t, campo_u.t + 1, sizeof campo_u.t[0] * (CAMPO_U - 1)); memmove(campo_u.car, campo_u.car + 1, sizeof campo_u.car[0] * (CAMPO_U - 1)); campo_u.t[CAMPO_U - 1] = NULL; campo_u.n--; }
    campo_u.t[campo_u.n] = strdup(c->t); campo_u.car[campo_u.n++] = c->car; campo_u.at = campo_u.n;
    campo_u.when = t; campo_u.kind = kind;
}
KIT void campo_undo(Campo *c, int back)
{
    if (campo_u.c != c) return;
    if (back) {
        if (!campo_u.at) return;
        if (campo_u.at == campo_u.n) { free(campo_u.t[campo_u.n]); campo_u.t[campo_u.n] = strdup(c->t); campo_u.car[campo_u.n] = c->car; }
        campo_u.at--;
    } else { if (campo_u.at >= campo_u.n || !campo_u.t[campo_u.at + 1]) return; campo_u.at++; }
    if (campo_u.t[campo_u.at]) snprintf(c->t, (size_t)c->max, "%s", campo_u.t[campo_u.at]);
    c->car = c->anc = SDL_min(campo_u.car[campo_u.at], (int)strlen(c->t)); campo_u.kind = 0; c->changed = 1;
}
KIT void campo_cut(Campo *c) { int a = SDL_min(c->car, c->anc), b = SDL_max(c->car, c->anc); memmove(c->t + a, c->t + b, strlen(c->t + b) + 1); c->car = c->anc = a; }
KIT void campo_put(Campo *c, const char *s)     /* cleaned: no strange signs, straight apostrophes become curly, nothing that does not fit */
{
    campo_cut(c);
    for (const char *p = s; *p; ) {
        int n = campo_on(p, 0);
        char u[5] = "";
        memcpy(u, p, (size_t)SDL_min(n, 4)); p += n;
        if (*u == '\'') strcpy(u, "’");
        if (*u == '\r' || (*u == '\n' && !c->lines)) continue;
        if (((Uint8)*u < 32 && *u != '\n') || (Uint8)*u == 127 || (Uint8)*u >= 0xF0) continue;
        n = (int)strlen(u);
        if (*u == '\n') { int k = 0; for (const char *q = c->t; *q; q++) k += *q == '\n'; if (k >= CAMPO_N) continue; }
        int a[CAMPO_L + 2];
        if ((int)strlen(c->t) + n + 1 > c->max) break;
        memmove(c->t + c->car + n, c->t + c->car, strlen(c->t + c->car) + 1); memcpy(c->t + c->car, u, (size_t)n);
        if (c->lines == 0 && campo_lines(c, a) > SDL_max(1, (c->r.h - 16) / c->lh)) { memmove(c->t + c->car, c->t + c->car + n, strlen(c->t + c->car + n) + 1); break; }
        c->car += n;
    }
    c->anc = c->car;
}
KIT void campo_text(Campo *c, const char *s) { campo_step(c, *s == ' ' ? 3 : 1); campo_put(c, s); }
KIT int campo_key(Campo *c, SDL_KeyboardEvent *e)
{
    SDL_Keycode s = e->keysym.sym;
    int shift = (e->keysym.mod & KMOD_SHIFT) != 0, to = -1, a[CAMPO_L + 2], n, l, len = (int)strlen(c->t);
    if (e->keysym.mod & KMOD_CTRL) {
        if (s == SDLK_a) { c->anc = 0; c->car = len; return 1; }
        if (s == SDLK_c || s == SDLK_x) { int lo = SDL_min(c->car, c->anc), hi = SDL_max(c->car, c->anc); char *q = hi > lo ? strndup(c->t + lo, (size_t)(hi - lo)) : NULL; if (q) { SDL_SetClipboardText(q); free(q); if (s == SDLK_x) { campo_step(c, 0); campo_cut(c); } } return 1; }
        if (s == SDLK_v) { char *q = SDL_GetClipboardText(); if (q && *q) { campo_step(c, 0); campo_put(c, q); } SDL_free(q); return 1; }
        if (s == SDLK_z || s == SDLK_y) { campo_undo(c, s == SDLK_z && !shift); return 1; }
        return 0;
    }
    n = campo_lines(c, a); l = campo_line_of(c, a, n, c->car);
    switch (s) {
    case SDLK_LEFT: to = c->car != c->anc && !shift ? SDL_min(c->car, c->anc) : campo_back(c->t, c->car); break;
    case SDLK_RIGHT: to = c->car != c->anc && !shift ? SDL_max(c->car, c->anc) : campo_on(c->t, c->car); break;
    case SDLK_HOME: to = a[l]; break;
    case SDLK_END: to = l + 1 < n ? campo_back(c->t, a[l + 1]) : len; break;
    case SDLK_UP: case SDLK_DOWN: {
        int k = l + (s == SDLK_UP ? -1 : 1), x = campo_w(c, a[l], c->car), old = c->anc;
        if (k < 0 || k >= n) { if (n == 1) return 0; to = k < 0 ? 0 : len; break; }
        campo_click(c, c->r.x + 12 + x, c->r.y + 8 + (k - c->top) * c->lh + (k < c->top ? -c->lh + 1 : 1), 0);
        if (k < c->top) { c->top = k; campo_click(c, c->r.x + 12 + x, c->r.y + 9, 0); }
        if (shift) c->anc = old;
        return 1; }
    case SDLK_BACKSPACE: case SDLK_DELETE:
        if (c->car == c->anc) { c->anc = s == SDLK_DELETE ? campo_on(c->t, c->car) : campo_back(c->t, c->car); if (c->anc == c->car) return 1; }
        campo_step(c, 2); campo_cut(c); return 1;
    case SDLK_RETURN: case SDLK_KP_ENTER: if (!c->lines) return 0; campo_step(c, 0); campo_put(c, "\n"); return 1;
    default: return 0;
    }
    c->car = to; if (!shift) c->anc = to;
    return 1;
}
#endif
