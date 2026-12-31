/* Scrivi: a sheet of paper for stories and letters. Letters in three sizes, bold, colours, left / centre / right, and pictures from
   "I miei lavori" with the text beside them. The work is a picture of the sheet with the text and the pictures at its end. */
#include "kit.h"
#include "suoni.h"
#include "premi.h"
#include "comune.h"

#define MARK "EEESCRI1"
#define COPIED "EEESCRc1"
#define FULL "Non riesco a salvare: forse il disco è pieno"
#define MAXCH 6000
#define MAXPIC 24
#define NUNDO 40
#define MAXLINE 900
#define TW 494                                  /* the width of the text */
#define PIC 1                                   /* the letter that stands for a picture: st = its number, col = half its width */
enum { PX = 116, PY = 64, PW = 580, PH = 408, MX = 43, MY = 26, NCOL = 14, MAXH = 6000 };
enum { BOLD = 1, SIZE = 6, ALIGN = 24 };         /* bits of st: bold, size 0-2, align 0-2 */
enum { K_BACK, K_UNDO, K_REDO, K_NEW, K_OPEN, K_SAVE, K_SIZE, K_BOLD, K_ALIGN, K_PIC, K_IDEA, K_COL };
typedef struct { SDL_Rect r; int kind, arg; } Item;
typedef struct { Uint16 c; Uint8 st, col; } Ch;
typedef struct { int n; Ch t[MAXCH + 1]; } Doc;  /* t[n] is always an end of line: it holds the look of the last paragraph */
typedef struct { int a, b, x, y, w, h, base, pic; } Line;                       /* the letters a to b - 1 */
typedef struct { Uint32 version, n, npic, len; } Head;

static const Uint32 COL[NCOL] = {0x1d1d2b, 0x7a7f92, 0x8a5a2b, 0xd98f4e, 0xe23c36, 0xff7a3d, 0xe0a100, 0x2c9e4b, 0x16b5a8, 0x3aa7ea, 0x2f5fe0, 0x8a55f0, 0xf062b8, 0x7a1f4d};
static const char *CNAME[NCOL] = {"Nero", "Grigio", "Marrone", "Caramello", "Rosso", "Arancione", "Giallo scuro", "Verde", "Turchese", "Celeste", "Blu", "Viola", "Rosa", "Bordeaux"};
static const int PTS[3] = {16, 20, 32};
static const char *IDEA[] = {"Una lettera per la nonna o il nonno.", "Il giorno più bello delle vacanze.", "C’era una volta un gatto che voleva andare sulla Luna…", "Se fossi invisibile per un giorno…", "Il mio animale: com’è, che cosa mangia, che cosa combina.",
    "Le regole di un gioco inventato da me.", "Ho trovato una mappa in soffitta…", "Che cosa vorrei fare da grande, e perché.", "La ricetta del mio piatto preferito.", "Un robot arriva nella mia classe…", "Una notizia da giornale: inventa il titolo!", "Dieci cose che mi fanno ridere."};
static Item items[60];
static int nitems, hover = -1;
static Doc d, undo_[NUNDO], redo_[NUNDO];
static int nundo, nredo, car, anc, last_kind, saved = 1, drafted = 1, scroll, height, idea = -1, nline, goal_x = -1;
static Uint32 changed_at, last_at, blink_from;
static Line line[MAXLINE];
static SDL_Surface *plain, *home_[2];
static struct { SDL_Surface *full, *shown; int w; } pics[MAXPIC];
static TTF_Font *fn[3][2];
static Uint8 wide[3][2][0x250];
static char name[256];
static Ch now_ = {0, 1 << 1, 0};                /* the look of the next letter */
static int down, down_x, down_y, mx, my, moving_pic, sizing, size0;

static int size_of(Ch c) { return SDL_min(2, (c.st & SIZE) >> 1); }
static int align_of(Ch c) { return SDL_min(2, (c.st & ALIGN) >> 3); }
static TTF_Font *font_of(Ch c) { return fn[size_of(c)][c.st & BOLD]; }
static int adv(Ch c)
{
    int s = size_of(c), b = c.st & BOLD, a = 0;
    if (c.c < 32) return 0;
    if (c.c < 0x250) { if (!wide[s][b][c.c]) { TTF_GlyphMetrics(fn[s][b], c.c, NULL, NULL, NULL, NULL, &a); wide[s][b][c.c] = (Uint8)SDL_clamp(a, 1, 255); } return wide[s][b][c.c]; }
    TTF_GlyphMetrics(fn[s][b], c.c, NULL, NULL, NULL, NULL, &a);
    return a;
}
static int pic_w(Ch c) { return SDL_clamp(c.col * 2, 24, TW); }
static int pic_h(Ch c) { SDL_Surface *s = pics[c.st % MAXPIC].full; return s ? SDL_clamp(pic_w(c) * s->h / s->w, 8, 1500) : 40; }
static SDL_Surface *pic_shown(Ch c)
{
    int i = c.st % MAXPIC, w = pic_w(c);
    if (!pics[i].full) return NULL;
    if (pics[i].shown && pics[i].w == w) return pics[i].shown;
    SDL_FreeSurface(pics[i].shown); pics[i].w = w;
    if (w <= pics[i].full->w) pics[i].shown = smaller(pics[i].full, w, 5000);
    else if ((pics[i].shown = SDL_CreateRGBSurfaceWithFormat(0, w, pic_h(c), 32, SDL_PIXELFORMAT_ARGB8888))) { SDL_SetSurfaceBlendMode(pics[i].full, SDL_BLENDMODE_NONE); SDL_BlitScaled(pics[i].full, NULL, pics[i].shown, NULL); SDL_SetSurfaceBlendMode(pics[i].full, SDL_BLENDMODE_BLEND); }
    return pics[i].shown;
}

/* ---------------------------------------------------------------- where every line goes */
static void layout(void)
{
    int y = 0, i = 0, fb = 0, fw = 0, side = 0, al = align_of(d.t[0]), start = 1;       /* fb: down to here a picture stands beside the text */
    nline = 0;
    while (i <= d.n && nline < MAXLINE) {
        if (start) { int k = i; while (k < d.n && d.t[k].c == PIC) k++; al = align_of(d.t[k].c == PIC ? d.t[d.n] : d.t[k]); start = 0; }
        if (d.t[i].c == PIC) {
            int w = pic_w(d.t[i]), h = pic_h(d.t[i]);
            if (y < fb) y = fb;
            int alone = al == 1 || w > TW - 130;
            line[nline++] = (Line){i, i + 1, al == 1 ? (TW - w) / 2 : al == 2 ? TW - w : 0, y, w, h, h, 1};
            if (alone) y += h + 10; else { fb = y + h + 10; fw = w + 16; side = al == 2; }
            i++;
            continue;
        }
        int left = y < fb && !side ? fw : 0, room = TW - (y < fb ? fw : 0), w = 0, k = i, cut = -1, cw = 0, h = 0, base = 0;
        for (; k <= d.n; k++) {
            Ch c = d.t[k];
            if (c.c == PIC) break;
            if (c.c == '\n') { k++; break; }
            int a = adv(c);
            if (c.c == ' ') { cut = k + 1; cw = w; w += a; continue; }
            if (w + a > room && k > i) { if (cut > i) { k = cut; w = cw; } break; }
            w += a;
        }
        if (k > d.n + 1) k = d.n + 1;
        for (int j = i; j < k; j++) { TTF_Font *f = font_of(d.t[j]); if (d.t[j].c == '\n' && j > i) continue; h = SDL_max(h, TTF_FontHeight(f) + 3); base = SDL_max(base, TTF_FontAscent(f)); }
        line[nline++] = (Line){i, k, left + (al == 1 ? (room - w) / 2 : al == 2 ? room - w : 0), y, w, h, base, 0};
        y += h;
        start = d.t[k - 1].c == '\n';
        i = k;
    }
    height = SDL_max(y, fb) + 2 * MY;
}
static int line_of(int c) { for (int i = 0; i < nline; i++) if (c >= line[i].a && c < line[i].b) return i; return SDL_max(0, nline - 1); }
static int x_of(int l, int c) { int x = line[l].x; if (line[l].pic) return x; for (int i = line[l].a; i < c && i < line[l].b; i++) x += adv(d.t[i]); return x; }
static int in_line(int l, int x)                /* the place in this line nearest to x */
{
    int p = line[l].x, i = line[l].a;
    if (line[l].pic) return x > p + line[l].w / 2 ? line[l].b : line[l].a;
    for (; i < line[l].b - 1; i++) { int a = adv(d.t[i]); if (x < p + a / 2) break; p += a; }
    if (i == line[l].b - 1 && d.t[i].c != '\n' && d.t[i].c != ' ' && l + 1 < nline && x > p + adv(d.t[i]) / 2) i++;     /* a line that ends in the middle of a word, or before a picture */
    return SDL_min(i, d.n);
}
static int pic_at(int x, int y) { for (int i = 0; i < nline; i++) if (line[i].pic && SDL_PointInRect(&(SDL_Point){x, y}, &(SDL_Rect){line[i].x, line[i].y, line[i].w, line[i].h})) return i; return -1; }
static int place(int x, int y)                  /* from a point of the text to a place between the letters */
{
    int best = 0, far_ = 1 << 30;
    for (int i = 0; i < nline; i++) {
        if (line[i].pic) continue;
        int e = y < line[i].y ? line[i].y - y : y >= line[i].y + line[i].h ? y - line[i].y - line[i].h + 1 : 0;
        if (e < far_) { far_ = e; best = i; }
    }
    return in_line(best, x);
}

/* ---------------------------------------------------------------- the sheet */
static void draw_text(SDL_Surface *to, int ox, int oy, int y0, int y1, int marks)      /* the lines between y0 and y1 of the text */
{
    int lo = SDL_min(car, anc), hi = SDL_max(car, anc);
    for (int l = 0; l < nline; l++) {
        Line q = line[l];
        if (q.y + q.h < y0 || q.y > y1) continue;
        if (q.pic) {
            SDL_Surface *s = pic_shown(d.t[q.a]);
            if (s) { if (marks && lo <= q.a && hi > q.a && hi - lo > 1) { SDL_SetSurfaceColorMod(s, 190, 170, 235); put(s, to, ox + q.x, oy + q.y); SDL_SetSurfaceColorMod(s, 255, 255, 255); } else put(s, to, ox + q.x, oy + q.y); }
            continue;
        }
        if (marks && lo < q.b && hi > q.a && lo != hi) {
            int x0 = x_of(l, SDL_max(lo, q.a)), x1 = hi >= q.b ? q.x + q.w + (d.t[q.b - 1].c == '\n' ? 6 : 0) : x_of(l, hi);
            box(to, (SDL_Rect){ox + x0, oy + q.y, SDL_max(3, x1 - x0), q.h}, 0xe0cdf7);
        }
        for (int i = q.a, x = ox + q.x; i < q.b; ) {
            char s[1300];
            int k = i, n = 0, w = 0;
            Ch c = d.t[i];
            for (; k < q.b && (d.t[k].st & 7) == (c.st & 7) && d.t[k].col == c.col && n < 1200; k++) {
                unsigned u = d.t[k].c;
                if (u < 32) continue;
                w += adv(d.t[k]);
                if (u < 0x80) s[n++] = (char)u; else if (u < 0x800) { s[n++] = (char)(0xC0 | u >> 6); s[n++] = (char)(0x80 | (u & 63)); } else { s[n++] = (char)(0xE0 | u >> 12); s[n++] = (char)(0x80 | (u >> 6 & 63)); s[n++] = (char)(0x80 | (u & 63)); }
            }
            s[n] = 0;
            if (n) {
                Uint32 v = COL[c.col % NCOL];
                SDL_Surface *t = TTF_RenderUTF8_Blended(font_of(c), s, (SDL_Color){(Uint8)(v >> 16), (Uint8)(v >> 8), (Uint8)v, 255});
                if (t) { put(t, to, x, oy + q.y + q.base - TTF_FontAscent(font_of(c))); SDL_FreeSurface(t); }
            }
            x += w; i = k;
        }
    }
}
static int one_pic(void) { int lo = SDL_min(car, anc), hi = SDL_max(car, anc); return hi - lo == 1 && d.t[lo].c == PIC ? line_of(lo) : -1; }
static void rbox(int x, int y, int w, int h, int r, Uint32 c) { aiuto_box(scr, x, y, w, h, r, 0, c); }
static void draw_page(void)
{
    SDL_Rect clip = {PX, PY, PW, PH};
    int ox = PX + MX, oy = PY + MY - scroll;
    box(scr, clip, 0xffffff);
    SDL_SetClipRect(scr, &clip);
    if (!d.n) {
        text(f20, "Scrivi qui…", ox + 6, PY + MY - 1, (SDL_Color){176, 165, 192, 255}, 0, 0);
        if (idea >= 0) aiuto_para(scr, f18, IDEA[idea], ox + 6, PY + MY + 34, TW, 26, 0x8b78a6, NULL);
    }
    draw_text(scr, ox, oy, scroll - MY, scroll + PH, 1);
    int p = one_pic();
    if (p >= 0) {                               /* a chosen picture: a frame, and the corner that changes its size */
        SDL_Rect q = {ox + line[p].x, oy + line[p].y, line[p].w, line[p].h};
        aiuto_box(scr, q.x - 3, q.y - 3, q.w + 6, q.h + 6, 5, 3, 0x2f7de0);
        disc(scr, q.x + q.w, q.y + q.h, 10, 0x2f7de0); disc(scr, q.x + q.w, q.y + q.h, 6, 0xffffff);
    }
    if (car == anc || moving_pic) if (moving_pic || (SDL_GetTicks() - blink_from) % 1060 < 560) {
        int c = moving_pic ? place(mx - ox, my - oy) : car, l = line_of(c);
        if (c == line[l].a && l && !line[l].pic && line[l - 1].pic && 0) l--;
        int x = ox + x_of(l, c), f = line[l].pic ? line[l].h : TTF_FontHeight(font_of(c > line[l].a ? d.t[c - 1] : now_));
        box(scr, (SDL_Rect){x - 1, oy + line[l].y + (line[l].pic ? 0 : SDL_max(0, line[l].h - f) / 2), moving_pic ? 3 : 2, SDL_min(f, line[l].h)}, moving_pic ? 0x2f7de0 : 0xe23c36);
    }
    if (height > PH) { int h = PH * PH / height; rbox(PX + PW - 9, PY + 2 + (PH - h - 4) * scroll / (height - PH), 6, h, 3, 0xc9b6e2); }
    SDL_SetClipRect(scr, NULL);
}
static int words(void) { int n = 0, in = 0; for (int i = 0; i < d.n; i++) { int c = d.t[i].c, l = c > 127 ? c != 0xAB && c != 0xBB && c != 0x2019 && c != 0x2026 : (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); if (l && !in) n++; in = l; } return n; }
static void add(int kind, int arg, SDL_Rect r) { if (nitems < (int)SDL_arraysize(items)) items[nitems++] = (Item){r, kind, arg}; }
#define is_hover() (hover == nitems)
static Ch look_now(void) { return car != anc && d.t[SDL_min(car, anc)].c != PIC ? d.t[SDL_min(car, anc)] : now_; }
static int align_now(void) { int i = SDL_min(car, anc); while (i < d.n && d.t[i].c == PIC) i++; return align_of(d.t[i]); }
static void draw(void)
{
    if (!(scr = SDL_GetWindowSurface(win))) return;
    static const int KD[5] = {K_UNDO, K_REDO, K_NEW, K_OPEN, K_SAVE};
    char s[300];
    Ch c = look_now();
    nitems = 0;
    put(plain, scr, 0, 0);
    put(home_[is_hover()], scr, 12, 2); add(K_BACK, 0, (SDL_Rect){20, 10, 118, 44});
    snprintf(s, sizeof s, "%s", *name ? name : "Foglio nuovo"); if (*name) nome_corto(s);
    text(f18, s, 204, 21, WHITE, 0, 138);
    for (int i = 0; i < 5; i++) { int on = i == B_UNDO ? nundo > 0 : i == B_REDO ? nredo > 0 : 1; SDL_Rect r = barra_tasto(i, is_hover(), on); if (on) add(KD[i], 0, r); }
    rbox(10, 66, 96, 50, 14, PLUM);
    for (int i = 0; i < 3; i++) {               /* small, middle, big */
        int x = 12 + i * 31, on = size_of(c) == i;
        if (on || is_hover()) rbox(x, 68, 30, 46, 11, on ? SUN : MAUVE);
        text(i == 0 ? f15 : i == 1 ? f20 : f28, "A", x + 15, i == 0 ? 85 : i == 1 ? 80 : 73, on ? DARK : WHITE, 1, 0);
        add(K_SIZE, i, (SDL_Rect){x, 66, 31, 50});
    }
    int b = c.st & BOLD;
    rbox(10, 124, 96, 66, 14, b ? SUN : is_hover() ? MAUVE : PLUM);
    aiuto_icon(scr, IC_GRASSETTO, 46, 134, 24, b ? NIGHT : 0xffffff);
    text(f15, "Grassetto", 58, 163, b ? DARK : WHITE, 1, 0); add(K_BOLD, 0, (SDL_Rect){10, 124, 96, 66});
    rbox(10, 198, 96, 46, 14, PLUM);
    for (int i = 0; i < 3; i++) {
        int x = 12 + i * 31, on = align_now() == i;
        if (on || is_hover()) rbox(x, 200, 30, 42, 11, on ? SUN : MAUVE);
        aiuto_icon(scr, IC_ALLINEA_SIN + i, x + 3, 209, 24, on ? NIGHT : 0xffffff);
        add(K_ALIGN, i, (SDL_Rect){x, 198, 31, 46});
    }
    for (int i = 0; i < 2; i++) {
        int y = 252 + i * 74;
        rbox(10, y, 96, 66, 14, is_hover() ? MAUVE : PLUM);
        aiuto_icon(scr, i ? IC_IDEA : IC_IMMAGINE, 46, y + 10, 24, 0xffffff);
        text(f15, i ? "Idee" : "Immagine", 58, y + 39, WHITE, 1, 0); add(i ? K_IDEA : K_PIC, 0, (SDL_Rect){10, y, 96, 66});
    }
    int n = words();
    snprintf(s, sizeof s, "%d", n);
    text(f20, s, 58, 412, WHITE, 1, 0); text(f15, n == 1 ? "parola" : "parole", 58, 438, LILAC, 1, 0);
    for (int i = 0; i < NCOL; i++) {
        int x = 724 + i % 2 * 48, y = 92 + i / 2 * 50;
        if (i == c.col % NCOL || is_hover()) disc(scr, x, y, 22, i == c.col % NCOL ? SUN : 0xffffff);
        if (i == c.col % NCOL || is_hover()) disc(scr, x, y, 19, NIGHT);
        disc(scr, x, y, 16.5, i ? COL[i] : 0x1d1d2b);
        if (!i || i == NCOL - 1) aiuto_box(scr, x - 17, y - 17, 34, 34, 17, 1.5, 0x8d72ac);
        add(K_COL, i, (SDL_Rect){x - 24, y - 25, 48, 50});
    }
    draw_page();
    draw_toast(PX + PW / 2, 420);
    SDL_UpdateWindowSurface(win);
}

/* ---------------------------------------------------------------- changing the text */
static int pic_used(int i) { for (int k = 0; k < d.n; k++) if (d.t[k].c == PIC && d.t[k].st == i) return 1; for (int q = 0; q < 2; q++) for (int u = 0; u < (q ? nredo : nundo); u++) { Doc *e = q ? &redo_[u] : &undo_[u]; for (int k = 0; k < e->n; k++) if (e->t[k].c == PIC && e->t[k].st == i) return 1; } return 0; }
static int free_pic(void) { for (int i = 0; i < MAXPIC; i++) if (!pics[i].full || !pic_used(i)) { SDL_FreeSurface(pics[i].full); SDL_FreeSurface(pics[i].shown); memset(&pics[i], 0, sizeof pics[i]); return i; } return -1; }
static void copy_doc(Doc *to, const Doc *from) { to->n = from->n; memcpy(to->t, from->t, sizeof(Ch) * (size_t)(from->n + 1)); }
static void remember(int kind)                  /* before a change. The same kind again within a moment is one step: 1 letters, 2 taking away */
{
    Uint32 t = SDL_GetTicks();
    if (!(kind && kind == last_kind && nundo && t - last_at < 1500)) {
        if (nundo == NUNDO) { for (int i = 1; i < NUNDO; i++) copy_doc(&undo_[i - 1], &undo_[i]); nundo--; }
        copy_doc(&undo_[nundo++], &d);
    }
    nredo = 0; last_kind = kind; last_at = t;
    saved = drafted = 0; changed_at = t;
}
static void see(void)
{
    int l = line_of(car), y = line[l].y + MY, h = SDL_min(line[l].h, PH - 40);
    if (y < scroll + 8) scroll = y - 8;
    if (y + h > scroll + PH - 12) scroll = y + h - PH + 12;
    scroll = SDL_clamp(scroll, 0, SDL_max(0, height - PH));
    blink_from = SDL_GetTicks();
}
static void take_look(void) { Ch c = d.t[car > 0 && d.t[car - 1].c != '\n' && d.t[car - 1].c != PIC ? car - 1 : car]; if (c.c != PIC) { now_.st = c.st & (BOLD | SIZE); now_.col = c.col; } }
static void go(int to, int keep) { car = SDL_clamp(to, 0, d.n); if (!keep) anc = car; last_kind = 0; goal_x = -1; take_look(); see(); }
static void cut_out(int a, int b)
{
    Uint8 al = d.t[a].c == PIC ? 0 : d.t[a].st & ALIGN;
    memmove(d.t + a, d.t + b, sizeof(Ch) * (size_t)(d.n + 1 - b)); d.n -= b - a;
    if (a && d.t[a - 1].c != '\n' && d.t[a - 1].c != PIC) al = d.t[a - 1].st & ALIGN;
    for (int i = a; i <= d.n; i++) { if (d.t[i].c != PIC) d.t[i].st = (Uint8)((d.t[i].st & ~ALIGN) | al); if (d.t[i].c == '\n') break; }      /* two paragraphs that became one */
    car = anc = a;
}
static void drop_sel(void) { if (car != anc) cut_out(SDL_min(car, anc), SDL_max(car, anc)); }
static int put_in(const Ch *c, int n)           /* at the cursor; the paragraph keeps its side */
{
    if (d.n + n > MAXCH) { say("Il foglio è pieno: comincia un altro foglio"); return 0; }
    int k = car; while (k < d.n && d.t[k].c == PIC) k++;
    Uint8 al = d.t[k].c == PIC ? 0 : d.t[k].st & ALIGN;
    memmove(d.t + car + n, d.t + car, sizeof(Ch) * (size_t)(d.n + 1 - car));
    for (int i = 0; i < n; i++) { d.t[car + i] = c[i]; if (c[i].c != PIC) d.t[car + i].st = (Uint8)((c[i].st & 7) | al); }
    d.n += n; car += n; anc = car;
    return 1;
}
static void done(void) { layout(); if (height > MAXH && nundo) { copy_doc(&d, &undo_[--nundo]); car = anc = SDL_min(car, d.n); layout(); say("Il foglio è pieno: comincia un altro foglio"); } goal_x = -1; see(); }
static void typed(const char *u)
{
    Ch c[40];
    int n = 0;
    while (*u && n < 40) {
        const unsigned char *p = (const unsigned char *)u;
        unsigned v = *p < 0x80 ? *p : *p < 0xE0 ? (*p & 31u) << 6 | (p[1] & 63u) : *p < 0xF0 ? (*p & 15u) << 12 | (p[1] & 63u) << 6 | (p[2] & 63u) : 0;
        int l = *p < 0x80 ? 1 : *p < 0xE0 ? 2 : *p < 0xF0 ? 3 : 4;
        while (l-- && *u) u++;
        if (v == '\'') v = 0x2019;
        if (v >= 32 && v != 127) c[n++] = (Ch){(Uint16)v, now_.st, now_.col};
    }
    if (!n) return;
    remember(1); drop_sel();
    put_in(c, n);
    if (c[n - 1].c == ' ') last_at = 0;         /* a new step for every word */
    done();
}
static void enter(void) { Ch c = {'\n', now_.st, now_.col}; remember(0); drop_sel(); put_in(&c, 1); done(); }
static void rub(int ahead, int word)
{
    if (car == anc) { int to = car; do to += ahead ? 1 : -1; while (word && to > 0 && to < d.n && d.t[ahead ? to : to - 1].c > ' '); if (to < 0 || to > d.n) return; anc = to; }
    remember(2); drop_sel(); done();
}
static void step(int back)
{
    Doc *f = back ? undo_ : redo_, *t = back ? redo_ : undo_;
    int *nf = back ? &nundo : &nredo, *nt = back ? &nredo : &nundo;
    if (!*nf) return;
    copy_doc(&t[(*nt)++], &d); copy_doc(&d, &f[--*nf]);
    car = anc = SDL_min(car, d.n); last_kind = 0; saved = drafted = 0; changed_at = SDL_GetTicks();
    layout(); take_look(); see();
}
static void style(int kind, int v)              /* 0 bold, 1 size, 2 colour, 3 side */
{
    int a = SDL_min(car, anc), b = SDL_max(car, anc);
    if (kind == 3) {
        remember(0);
        while (a > 0 && d.t[a - 1].c != '\n') a--;
        if (b > a && d.t[b - 1].c == '\n' && car != anc) b--;
        while (b < d.n && d.t[b].c != '\n') b++;
        for (int i = a; i <= b; i++) if (d.t[i].c != PIC) d.t[i].st = (Uint8)((d.t[i].st & ~ALIGN) | v << 3);
        done(); return;
    }
    if (a == b) { if (kind == 0) now_.st ^= BOLD; else if (kind == 1) now_.st = (Uint8)((now_.st & ~SIZE) | v << 1); else now_.col = (Uint8)v; if (d.t[car].c == '\n' && (!car || d.t[car - 1].c == '\n')) { d.t[car].st = (Uint8)((d.t[car].st & ALIGN) | now_.st); d.t[car].col = now_.col; layout(); } blink_from = SDL_GetTicks(); return; }
    int on = kind == 0 && !(look_now().st & BOLD);
    remember(0);
    for (int i = a; i < b; i++) if (d.t[i].c != PIC) {
        if (kind == 0) d.t[i].st = (Uint8)((d.t[i].st & ~BOLD) | on); else if (kind == 1) d.t[i].st = (Uint8)((d.t[i].st & ~SIZE) | v << 1); else d.t[i].col = (Uint8)v;
    }
    layout(); take_look(); see();
}
static int put_picture(SDL_Surface *s)          /* takes the surface */
{
    int i = s ? free_pic() : -1;
    if (i < 0) { SDL_FreeSurface(s); say(s ? "Ci sono già tante immagini" : "Non riesco a prendere questa immagine"); return 0; }
    SDL_Surface *t = smaller(s, TW, 420);
    if (t != s) SDL_FreeSurface(s);
    if (!t) return 0;
    remember(0); drop_sel();
    pics[i].full = t;
    int w = SDL_min(t->w, t->h > t->w ? 170 : 220);
    if (put_in(&(Ch){PIC, (Uint8)i, (Uint8)(w / 2)}, 1)) anc = car - 1;
    done();
    return 1;
}
static void pick_picture(void)
{
    char f[256];
    if (scegli_lavoro(f, sizeof f, L_IMMAGINI | L_LABIRINTO | L_CIRCUITO | L_ROBOT, "Quale immagine?")) put_picture(prendi_ritagliato(f));
}

/* ---------------------------------------------------------------- copy and paste */
typedef struct { int n; Ch t[MAXCH]; } Clip;
static Clip clip;
static SDL_Surface *text_picture(int a, int b)  /* some of the text as a picture, for the other programs */
{
    static Doc keep;
    int c = car, e = anc;
    copy_doc(&keep, &d);
    d.n = b - a; memmove(d.t, d.t + a, sizeof(Ch) * (size_t)(b - a)); d.t[d.n] = (Ch){'\n', b > a ? d.t[b - a - 1].st : 0, 0};
    if (b > a && d.t[b - a - 1].c == PIC) d.t[d.n].st = 0;
    car = anc = 0; layout();
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, TW + 8, SDL_clamp(height - 2 * MY + 8, 8, 1600), 32, SDL_PIXELFORMAT_ARGB8888);
    if (s) { draw_text(s, 4, 4, 0, 1600, 0); colori_pieni(s); s = ritaglia(s, 0); }
    copy_doc(&d, &keep); car = c; anc = e; layout();
    return s;
}
static void copy(int away)
{
    int a = SDL_min(car, anc), b = SDL_max(car, anc), ok;
    if (a == b) { say("Prima scegli le parole: trascina il mouse"); return; }
    if (one_pic() >= 0) ok = appunti_metti(pics[d.t[a].st % MAXPIC].full, NULL, 0, NULL);
    else {
        clip.n = 0;
        for (int i = a; i < b; i++) if (d.t[i].c != PIC) clip.t[clip.n++] = d.t[i];
        SDL_Surface *s = text_picture(a, b);
        ok = appunti_metti(s, &clip, sizeof clip, COPIED);
        SDL_FreeSurface(s);
    }
    if (!ok) { say(FULL); return; }
    if (away) { remember(0); drop_sel(); done(); }
    say(away ? "Tagliato. Ctrl + V lo rimette" : "Copiato. Ctrl + V lo incolla");
}
static void paste(void)
{
    if (appunti_miei(&clip, sizeof clip, COPIED)) {
        if (clip.n < 1 || clip.n > MAXCH) return;
        for (int i = 0; i < clip.n; i++) { clip.t[i].col %= NCOL; if (clip.t[i].c < 32) clip.t[i].c = '\n'; }
        remember(0); drop_sel(); put_in(clip.t, clip.n); done();
    } else if (appunti_c_e(NULL)) put_picture(appunti_prendi());
    else say("Prima copia qualcosa con Ctrl + C");
}
static void another(void)
{
    int a = SDL_min(car, anc), b = SDL_max(car, anc);
    if (a == b) return;
    clip.n = b - a; memcpy(clip.t, d.t + a, sizeof(Ch) * (size_t)(b - a));
    remember(0); car = anc = b;
    if (put_in(clip.t, clip.n)) anc = b;
    done();
}

/* ---------------------------------------------------------------- saving */
static SDL_Surface *picture(void)
{
    int c = car, e = anc;
    car = anc = 0;
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, PW, SDL_clamp(height, PH, MAXH), 32, SDL_PIXELFORMAT_ARGB8888);
    if (s) { SDL_FillRect(s, NULL, 0xffffffff); draw_text(s, MX, MY, 0, MAXH, 0); for (int i = 0; i < s->w * s->h; i++) ((Uint32 *)s->pixels)[i] |= 0xff000000; }
    car = c; anc = e;
    return s;
}
static Uint8 *pack(size_t *len)                 /* the letters, the pictures as png, and at the end the head */
{
    size_t room = sizeof(Ch) * (size_t)(d.n + 1) + sizeof(Head) + 16, at = sizeof(Ch) * (size_t)(d.n + 1);
    int used[MAXPIC] = {0}, n = 0;
    for (int i = 0; i < d.n; i++) if (d.t[i].c == PIC && d.t[i].st < MAXPIC) used[d.t[i].st] = 1;
    for (int i = 0; i < MAXPIC; i++) if (used[i] && pics[i].full) { room += (size_t)(pics[i].full->w * pics[i].full->h * 5 + 5000); n++; }
    Uint8 *b = malloc(room);
    if (!b) return NULL;
    memcpy(b, d.t, at);
    for (int i = 0; i < MAXPIC; i++) if (used[i] && pics[i].full) {
        SDL_RWops *f = SDL_RWFromMem(b + at + 8, (int)(room - at - 8));
        if (!f || IMG_SavePNG_RW(pics[i].full, f, 0)) { if (f) SDL_RWclose(f); free(b); return NULL; }
        Uint32 h[2] = {(Uint32)i, (Uint32)SDL_RWtell(f)};
        SDL_RWclose(f);
        memcpy(b + at, h, 8); at += 8 + h[1];
    }
    Head h = {1, (Uint32)d.n, (Uint32)n, (Uint32)at};
    memcpy(b + at, &h, sizeof h);
    *len = at + sizeof h;
    return b;
}
static void own_name(void)                      /* the first words are the name */
{
    char s[80] = "", p[1024];
    int n = 0, letters = 0;
    for (int i = 0; i < d.n && letters < 24; i++) {
        unsigned c = d.t[i].c;
        if (c == '\n' && letters) break;
        if (c < 32 || strchr("/\\|:*?\"<>", (int)(c < 128 ? c : 'a')) || (!letters && (c == ' ' || c == '.' || c == '-'))) continue;
        if (c < 0x80) s[n++] = (char)c; else if (c < 0x800) { s[n++] = (char)(0xC0 | c >> 6); s[n++] = (char)(0x80 | (c & 63)); } else { s[n++] = (char)(0xE0 | c >> 12); s[n++] = (char)(0x80 | (c >> 6 & 63)); s[n++] = (char)(0x80 | (c & 63)); }
        letters++;
    }
    s[n] = 0;
    if (letters == 24) { char *q = strrchr(s, ' '); if (q && q > s + 6) *q = 0; }            /* no half word */
    n = (int)strlen(s); while (n && (s[n - 1] == ' ' || s[n - 1] == '.' || s[n - 1] == ',')) s[--n] = 0;
    struct stat st;
    if (!n) { free_name(name, sizeof name, "Foglio", "png"); return; }
    snprintf(name, sizeof name, "%s.png", s); snprintf(p, sizeof p, "%s/%s", workdir, name);
    for (int i = 2; !lstat(p, &st); i++) { snprintf(name, sizeof name, "%s %d.png", s, i); snprintf(p, sizeof p, "%s/%s", workdir, name); }
}
static int save(void)
{
    if (saved) return 1;
    if (!*name && !d.n) return 1;
    size_t len;
    int fresh = !*name;
    if (fresh) own_name();
    SDL_Surface *s = picture();
    Uint8 *b = pack(&len);
    int ok = s && b && save_work(s, name, b, len, MARK);
    SDL_FreeSurface(s); free(b);
    if (!ok) { if (fresh) *name = 0; return 0; }
    saved = drafted = 1; bozza_via(); fatto("scrivi");
    return 1;
}
static int unsaved(void) { return !saved && (d.n || *name); }
static void draft(void)
{
    if (saved || drafted) return;
    drafted = 1;
    if (!unsaved()) { bozza_via(); return; }
    size_t len;
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 8, 8, 32, SDL_PIXELFORMAT_ARGB8888);
    Uint8 *b = pack(&len);
    if (!s || !b || !bozza_salva(s, name, b, len, MARK)) { drafted = 0; changed_at = SDL_GetTicks() + 20000; }
    SDL_FreeSurface(s); free(b);
}
static void blank(void) { d.n = 0; d.t[0] = (Ch){'\n', 1 << 1, 0}; now_ = (Ch){0, 1 << 1, 0}; car = anc = nundo = nredo = scroll = last_kind = 0; *name = 0; saved = drafted = 1; layout(); }
static int load(const char *n)
{
    Head h;
    if (!work_data(n, &h, sizeof h, MARK) || h.version != 1 || h.n > MAXCH || h.npic > MAXPIC || h.len > 24u << 20 || h.len < sizeof(Ch) * (h.n + 1)) return 0;
    size_t len = h.len + sizeof h, at = sizeof(Ch) * (h.n + 1);
    Uint8 *b = malloc(len);
    SDL_Surface *got[MAXPIC] = {NULL};
    int ok = b && work_data(n, b, len, MARK);
    for (Uint32 i = 0; ok && i < h.npic; i++) {
        Uint32 q[2];
        if (at + 8 > h.len) { ok = 0; break; }
        memcpy(q, b + at, 8); at += 8;
        if (q[0] >= MAXPIC || got[q[0]] || q[1] > h.len - at) { ok = 0; break; }
        SDL_RWops *f = SDL_RWFromConstMem(b + at, (int)q[1]);
        SDL_Surface *s = f ? IMG_Load_RW(f, 1) : NULL;
        if (s && s->w <= TW && s->h <= 1000) got[q[0]] = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ARGB8888, 0);
        SDL_FreeSurface(s); at += q[1];
        ok = got[q[0]] != NULL;
    }
    if (ok) {
        blank();
        for (int i = 0; i < MAXPIC; i++) { SDL_FreeSurface(pics[i].full); SDL_FreeSurface(pics[i].shown); memset(&pics[i], 0, sizeof pics[i]); pics[i].full = got[i]; got[i] = NULL; }
        d.n = (int)h.n; memcpy(d.t, b, sizeof(Ch) * (h.n + 1)); d.t[d.n].c = '\n';
        for (int i = 0; i <= d.n; i++) { Ch *c = &d.t[i]; if (c->c == PIC && (c->st >= MAXPIC || !pics[c->st].full)) *c = (Ch){' ', 2, 0}; else if (c->c != PIC) { c->col %= NCOL; if (c->c < 32) c->c = '\n'; } }
        snprintf(name, sizeof name, "%s", n);
        layout(); go(d.n, 0); scroll = 0;
    }
    for (int i = 0; i < MAXPIC; i++) SDL_FreeSurface(got[i]);
    free(b);
    return ok;
}
static int may_go(void)
{
    if (!unsaved()) { if (!saved) bozza_via(); return 1; }
    int a = chiedi_salva("Se salvi, ritrovi il foglio in I miei lavori.");
    if (a == RESTA) return 0;
    if (a == SALVA) { if (save()) return 1; say(FULL); return 0; }
    bozza_via(); saved = 1;
    return 1;
}
static void open_page(void)
{
    char f[256];
    if (!may_go()) return;
    if (scegli_lavoro(f, sizeof f, L_TESTO, "I tuoi fogli") && !load(f)) say("Non riesco ad aprire questo foglio");
}

/* ---------------------------------------------------------------- mouse and keys */
static int at(int x, int y) { for (int i = nitems - 1; i >= 0; i--) if (SDL_PointInRect(&(SDL_Point){x, y}, &items[i].r)) return i; return -1; }
static int press(int kind, int arg)             /* 0 = leave */
{
    switch (kind) {
    case K_BACK: if (may_go()) return 0; break;
    case K_UNDO: step(1); break;
    case K_REDO: step(0); break;
    case K_NEW: if (may_go()) blank(); break;
    case K_OPEN: open_page(); break;
    case K_SAVE: if (!d.n && !*name) say("Prima scrivi qualcosa!"); else { if (*name) saved = 0; say(save() ? "Salvato in I miei lavori" : FULL); } break;
    case K_SIZE: style(1, arg); break;
    case K_BOLD: style(0, 0); break;
    case K_ALIGN: style(3, arg); break;
    case K_COL: style(2, arg); break;
    case K_PIC: pick_picture(); break;
    case K_IDEA: idea = idea < 0 ? rand() % (int)SDL_arraysize(IDEA) : (idea + 1) % (int)SDL_arraysize(IDEA); if (d.n) say(IDEA[idea]); break;
    }
    return 1;
}
static void word_at(int c, int *a, int *b) { *a = *b = c; while (*a > 0 && d.t[*a - 1].c > ' ') --*a; while (*b < d.n && d.t[*b].c > ' ') ++*b; }
static void resize(int half) { int p = one_pic(); if (p < 0) return; d.t[line[p].a].col = (Uint8)SDL_clamp(half, 20, TW / 2); layout(); }
static void menu(int x, int y)
{
    int tx = x - PX - MX, ty = y - PY - MY + scroll, p = pic_at(tx, ty), c = place(tx, ty);
    if (p >= 0) { anc = line[p].a; car = anc + 1; }
    else if (c < SDL_min(car, anc) || c > SDL_max(car, anc) || car == anc) { int a, b; word_at(c, &a, &b); go(b, 0); anc = a; }          /* on a word: that word */
    hover = -1; toast_end = 0; draw();
    int some = car != anc, im = one_pic() >= 0;
    const Voce v[] = {{IC_COPIA, "Copia", "Ctrl C", some}, {IC_TAGLIA, "Taglia", "Ctrl X", some}, {IC_INCOLLA, "Incolla", "Ctrl V", appunti_c_e(NULL)}, {IC_UGUALE, "Fanne uno uguale", "Ctrl D", some},
        {im ? IC_PIU : IC_GRASSETTO, im ? "Più grande" : "Grassetto", im ? NULL : "Ctrl B", some}, {im ? IC_MENO : IC_TESTO, im ? "Più piccola" : "Scegli tutto", im ? NULL : "Ctrl A", im || d.n}, {IC_TOGLI, "Togli", "Canc", some}};
    switch (menu_destro(x, y, v, 7)) {
    case 0: copy(0); break;
    case 1: copy(1); break;
    case 2: if (!im && some) { car = anc = SDL_max(car, anc); } paste(); break;
    case 3: another(); break;
    case 4: if (im) { remember(0); resize(d.t[SDL_min(car, anc)].col * 5 / 4 + 1); } else style(0, 0); break;
    case 5: if (im) { remember(0); resize(d.t[SDL_min(car, anc)].col * 4 / 5); } else { anc = 0; car = d.n; } break;
    case 6: remember(0); drop_sel(); done(); break;
    }
}
static int key(SDL_KeyboardEvent *e)
{
    SDL_Keycode s = e->keysym.sym;
    int shift = (e->keysym.mod & KMOD_SHIFT) != 0, l = line_of(car);
    if (kit_key(e)) return 1;
    if (s == SDLK_ESCAPE) return e->repeat ? 1 : press(K_BACK, 0);
    if (down) return 1;
    if (e->keysym.mod & KMOD_CTRL) {
        int d_ = s == SDLK_RIGHT ? 1 : s == SDLK_LEFT ? -1 : 0;
        if (d_) { int c = car; do c += d_; while (c > 0 && c < d.n && !(d.t[c].c > ' ' && d.t[c - 1].c <= ' ')); go(c, shift); return 1; }
        if (s == SDLK_BACKSPACE || s == SDLK_DELETE) { rub(s == SDLK_DELETE, 1); return 1; }
        if (s == SDLK_HOME || s == SDLK_END) { go(s == SDLK_HOME ? 0 : d.n, shift); return 1; }
        if (e->repeat && s != SDLK_z && s != SDLK_y && s != SDLK_v) return 1;
        if (s == SDLK_z) step(!shift);
        else if (s == SDLK_y) step(0);
        else if (s == SDLK_c) copy(0);
        else if (s == SDLK_x) copy(1);
        else if (s == SDLK_v) paste();
        else if (s == SDLK_d) another();
        else if (s == SDLK_a) { anc = 0; car = d.n; }
        else if (s == SDLK_b) style(0, 0);
        else if (s == SDLK_s) press(K_SAVE, 0);
        else if (s == SDLK_o) press(K_OPEN, 0);
        else if (s == SDLK_n) press(K_NEW, 0);
        return 1;
    }
    switch (s) {
    case SDLK_LEFT: if (car != anc && !shift) go(SDL_min(car, anc), 0); else go(car - 1, shift); break;
    case SDLK_RIGHT: if (car != anc && !shift) go(SDL_max(car, anc), 0); else go(car + 1, shift); break;
    case SDLK_HOME: go(line[l].a, shift); break;
    case SDLK_END: go(line[l].pic ? line[l].b : SDL_min(d.n, line[l].b - 1), shift); break;
    case SDLK_UP: case SDLK_DOWN: case SDLK_PAGEUP: case SDLK_PAGEDOWN: {
        int x = goal_x >= 0 ? goal_x : x_of(l, car), up = s == SDLK_UP || s == SDLK_PAGEUP, page = s == SDLK_PAGEUP || s == SDLK_PAGEDOWN;
        if (page) go(place(x, line[l].y + (up ? -PH + 60 : PH - 60)), shift);
        else {
            int k = l;
            do k += up ? -1 : 1; while (k >= 0 && k < nline && line[k].pic);
            go(k < 0 ? 0 : k >= nline ? d.n : in_line(k, x), shift);
        }
        goal_x = x;
        break; }
    case SDLK_RETURN: case SDLK_KP_ENTER: enter(); break;
    case SDLK_BACKSPACE: rub(0, 0); break;
    case SDLK_DELETE: rub(1, 0); break;
    case SDLK_TAB: typed("    "); break;
    default: break;
    }
    return 1;
}
static void mouse_down(int x, int y, int clicks)
{
    int tx = x - PX - MX, ty = y - PY - MY + scroll, p = one_pic(), a, b;
    down = 1; down_x = x; down_y = y;
    if (p >= 0 && hypot(tx - line[p].x - line[p].w, ty - line[p].y - line[p].h) < 16) { sizing = 1; size0 = d.t[line[p].a].col; remember(0); return; }
    if ((p = pic_at(tx, ty)) >= 0) { go(line[p].a, 0); car = line[p].b; return; }
    int c = place(tx, ty);
    if (clicks == 2) { word_at(c, &a, &b); go(b, 0); anc = a; down = 0; return; }
    if (clicks >= 3) { for (a = c; a > 0 && d.t[a - 1].c != '\n'; ) a--; for (b = c; b < d.n && d.t[b].c != '\n'; ) b++; go(b, 0); anc = a; down = 0; return; }
    go(c, (SDL_GetModState() & KMOD_SHIFT) != 0);
}
static int mouse_drag(int x, int y)
{
    int tx = x - PX - MX, ty = y - PY - MY + scroll, p = one_pic();
    mx = x; my = y;
    if (sizing) { if (p >= 0) resize((tx - line[p].x) / 2); return 1; }
    if (p >= 0 && !moving_pic && hypot(x - down_x, y - down_y) > 8 && d.t[SDL_min(car, anc)].c == PIC) moving_pic = 1;
    if (y < PY + 10) scroll = SDL_max(0, scroll - 14);
    if (y > PY + PH - 10) scroll = SDL_min(SDL_max(0, height - PH), scroll + 14);
    if (moving_pic) return 1;
    car = place(tx, ty);
    return 1;
}
static void mouse_up(int x, int y)
{
    if (moving_pic) {                           /* the picture goes where the blue line is */
        int from = SDL_min(car, anc), to = place(x - PX - MX, y - PY - MY + scroll);
        Ch c = d.t[from];
        if (to != from && to != from + 1) {
            remember(0);
            memmove(d.t + from, d.t + from + 1, sizeof(Ch) * (size_t)(d.n - from)); d.n--;
            if (to > from) to--;
            car = anc = to; put_in(&c, 1); anc = car - 1; done();
        }
    }
    if (car != anc) take_look();
    down = sizing = moving_pic = 0;
    blink_from = SDL_GetTicks();
}

/* ---------------------------------------------------------------- the pointer cards and the "?" */
static int my_cards(int x, int y)
{
    static const char *SZ[3] = {"Piccolo", "Normale", "Grande"}, *SS[3] = {"Per le cose lunghe", "Per scrivere", "Per i titoli"}, *AL[3] = {"A sinistra", "Al centro", "A destra"};
    int i = at(x, y);
    if (i < 0) return 0;
    Item t = items[i];
    switch (t.kind) {
    case K_BACK: return card_barra(t.r, "Esci", NULL);
    case K_UNDO: return card_barra(t.r, "Annulla", NULL);
    case K_REDO: return card_barra(t.r, "Rifai", NULL);
    case K_NEW: return card_barra(t.r, "Nuovo", "Un foglio bianco");
    case K_OPEN: return card_barra(t.r, "Apri", "Riprende un foglio salvato");
    case K_SAVE: return card_barra(t.r, "Salva", "Il nome sono le prime parole");
    case K_SIZE: aiuto_card(t.r, NULL, SZ[t.arg], SS[t.arg], NULL); return 1;
    case K_BOLD: aiuto_card(t.r, NULL, "Grassetto", "Lettere più scure, per le parole importanti", "Ctrl B"); return 1;
    case K_ALIGN: aiuto_card(t.r, NULL, AL[t.arg], t.arg == 1 ? "Va bene per i titoli" : t.arg ? "Va bene per la data e la firma" : "Come nei libri", NULL); return 1;
    case K_PIC: aiuto_card(t.r, NULL, "Immagine", "Un disegno o una foto da I miei lavori", NULL); return 1;
    case K_IDEA: aiuto_card(t.r, NULL, "Idee", "Non sai che cosa scrivere? Clicca", NULL); return 1;
    case K_COL: aiuto_card(t.r, NULL, CNAME[t.arg], "Il colore delle lettere", NULL); return 1;
    }
    return 0;
}
static void help_tips(void)
{
    aiuto_example("esempio_scrivi", "Un foglio per racconti, lettere e ricerche, anche con i tuoi disegni.");
    aiuto_area(PX, PY, PW, PH, "Scrivi con la tastiera. La lineetta rossa dice dove finisce la prossima lettera: spostala con un clic o con le frecce.");
    aiuto_say("Per cambiare parole già scritte, prima sceglile:\nTrascina|sopra le parole\nClic|due volte: sceglie una parola\n@ic_tastiera Maiusc e frecce|una lettera alla volta");
    aiuto_area(10, 66, 96, 178, "Poi cambia le parole scelte:\nA A A|piccole, normali, grandi\n@ic_testo Grassetto|più scure\nLe righe|a sinistra, al centro, a destra");
    aiuto_item(K_COL, -1, "Il colore delle lettere.");
    aiuto_item(K_PIC, -1, "Metti un disegno o una foto. Cliccalo: con il pallino blu cambi la grandezza, trascinandolo lo sposti.");
    aiuto_item(K_IDEA, -1, "Non sai che cosa scrivere? Qui trovi un’idea.");
    aiuto_item(K_SAVE, -1, "Ricordati di salvare! Le prime parole diventano il nome del foglio.");
    aiuto_key("Lettere", "scrivono sul foglio");
    aiuto_key("Invio", "va a capo");
    aiuto_key("Cancella", "toglie la lettera prima");
    aiuto_key("Canc", "toglie la lettera dopo");
    aiuto_key("Frecce", "spostano la lineetta");
    aiuto_key("Maiusc + Frecce", "scelgono le lettere");
    aiuto_key("Trascina", "sceglie le parole");
    aiuto_key("Tasto destro", "apre il menu");
    aiuto_key("Rotella", "scorre il foglio");
    aiuto_key("Ctrl + A", "sceglie tutto");
    aiuto_key("Ctrl + B", "grassetto");
    aiuto_key("Ctrl + C", "copia");
    aiuto_key("Ctrl + X", "taglia");
    aiuto_key("Ctrl + V", "incolla, anche un disegno");
    aiuto_key("Ctrl + Z", "annulla");
    aiuto_key("Ctrl + Y", "rifà");
    aiuto_key("Ctrl + S", "salva");
    aiuto_key("Ctrl + N", "foglio nuovo");
    aiuto_key("Ctrl + O", "apre un foglio");
}

int main(int argc, char **argv)
{
    char file[256], was[256];
    kit_start("Scrivi");
    aiuto_tell = help_tips; aiuto_cards = my_cards;
    srand((unsigned)time(NULL));
    SDL_Surface *b = pic("bg_plain");
    plain = SDL_ConvertSurface(b, scr->format, 0); SDL_FreeSurface(b);
    if (!plain) return 1;
    SDL_SetSurfaceBlendMode(plain, SDL_BLENDMODE_NONE);
    home_[0] = pic("b_esci"); home_[1] = pic("b_esci_f");
    for (int i = 0; i < 3; i++) for (int k = 0; k < 2; k++) { fn[i][k] = font(k ? "Rubik-Bold" : "Rubik-Medium", PTS[i]); TTF_SetFontKerning(fn[i][k], 0); }
    blank();
    if (argc > 1) { if (!load(nome_dato(argv[1]))) say("Non riesco ad aprire questo foglio"); }
    else if (bozza_c_e(file, was)) {
        bozza_dentro(); int ok = load(file); bozza_fuori();
        if (ok) { snprintf(name, sizeof name, "%s", was); saved = 0; drafted = 1; say("Ecco il foglio che avevi lasciato"); } else { blank(); bozza_via(); }
    }
    SDL_StartTextInput();
    printf("scrivi ready after %u ms\n", SDL_GetTicks()); fflush(stdout);
    draw();
    int run = 1, blink = 1;
    while (run) {
        SDL_Event ev;
        int again = 0;
        if (SDL_WaitEventTimeout(&ev, 120)) do switch (ev.type) {
            case SDL_QUIT: draft(); run = 0; break;
            case SDL_WINDOWEVENT: again = 1; break;
            case SDL_KEYDOWN: run = key(&ev.key); again = 1; break;
            case SDL_TEXTINPUT: if (!down && !(SDL_GetModState() & (KMOD_CTRL | KMOD_LALT))) { typed(ev.text.text); again = 1; } break;
            case SDL_MOUSEWHEEL: { int to = SDL_clamp(scroll - ev.wheel.y * 60, 0, SDL_max(0, height - PH)); if (to != scroll) { scroll = to; again = 1; } break; }
            case SDL_MOUSEMOTION: {
                if (down) { again |= mouse_drag(ev.motion.x, ev.motion.y); break; }
                int h = at(ev.motion.x, ev.motion.y);
                if (h != hover) { hover = h; again = 1; }
                break; }
            case SDL_MOUSEBUTTONUP: if (ev.button.button == SDL_BUTTON_LEFT && down) { mouse_up(ev.button.x, ev.button.y); again = 1; } break;
            case SDL_MOUSEBUTTONDOWN: {
                int x = ev.button.x, y = ev.button.y, i = at(x, y), in = SDL_PointInRect(&(SDL_Point){x, y}, &(SDL_Rect){PX, PY, PW, PH});
                if (down) break;
                again = 1;
                if (ev.button.button == SDL_BUTTON_RIGHT && in) { menu(x, y); break; }
                if (ev.button.button != SDL_BUTTON_LEFT) break;
                if (i >= 0) { run = press(items[i].kind, items[i].arg); if (run) { draw(); hover = at(x, y); } }
                else if (in) mouse_down(x, y, ev.button.clicks);
                break; }
        } while (run && SDL_PollEvent(&ev));
        if (!run) break;
        Uint32 t = SDL_GetTicks();
        if (toast_end && t > toast_end) { toast_end = 0; again = 1; }
        if (down && !again && !sizing && (my < PY + 10 || my > PY + PH - 10) && height > PH) { mouse_drag(mx, my); again = 1; }
        if (!saved && !drafted && !down && SDL_TICKS_PASSED(t, changed_at + 4000)) draft();
        int bl = car != anc || (t - blink_from) % 1060 < 560;
        if (again) { blink = bl; draw(); }
        else if (bl != blink && !down) { blink = bl; if ((scr = SDL_GetWindowSurface(win))) { draw_page(); draw_toast(PX + PW / 2, 420); SDL_UpdateWindowSurfaceRects(win, &(SDL_Rect){PX, PY, PW, PH}, 1); } }
    }
    SDL_Quit();
    return 0;
}
