/* Letture: stories and true facts to read, 16 for now, on four levels. Some let the reader choose what happens. Hard words explain themselves with
   a click and are collected in "Le mie parole". After a story a few questions, answered from memory first; whoever doesn't know goes back to the page.
   The texts are in letture_testi.h (made from letture.txt). Kept in ~/.letture, with the answers and their dates (for "Ripasso"). */
#include "kit.h"
#include "suoni.h"
#include "premi.h"
#include "comune.h"
#include "letture_testi.h"

enum { SHELF, READ, QUIZ, END, WORDS };
enum { K_BACK, K_BOOK, K_CHIP, K_PAGE, K_NEXT, K_PREV, K_GO, K_WORD, K_SIZE, K_OPT, K_REREAD, K_LIST, K_AGAIN };
enum { PER = 8, MAXREC = 80, MAXSEEN = 200, MAXLOG = 200, MAXTOK = 700, MAXDEF = 60, PX = 20, PY = 64, PW = 760, PH = 348, TX = 46, TWD = 408, TY = 82, TH = 316 };
#define RGB(c) ((SDL_Color){(c) >> 16, ((c) >> 8) & 255, (c) & 255, 255})
#define PAPER 0xfffaf0
#define INK 0x2b1a3d
#define SOFT 0x8b78a6
#define GREEN 0x1f8f4e
static const char *LNAME[4] = {"Facile", "Medio", "Difficile", "Esperto"}, *CHIP[4] = {"Tutte", "Storie", "Cose vere", "Scegli tu"}, *KIND[3] = {"Storia", "Cosa vera", "Scegli tu"};
static const Uint32 LCOL[4] = {0x58c26a, 0x3aa7ea, 0xff9d2e, 0xe85aa0};
typedef struct { SDL_Rect r; int kind, arg; } Item;
typedef struct { char id[16]; Uint8 stars, ends, times, at, open, quiz, hits, pad; int day; } Rec;      /* pad: the wrong tries at this question, 128 when the last one is answered; ends: one bit for each ending; at: the scene; open: reading it, quiz: the question */
typedef struct { char w[28], id[16]; int day; } Seen;
typedef struct { int day; char id[16]; Uint8 q, got; } Log;      /* got: 2 from memory, 1 after looking again */
static struct { char mark[8]; int big, chip, nrec, nseen, nlog; Rec rec[MAXREC]; Seen seen[MAXSEEN]; Log log[MAXLOG]; } k = {.mark = "LETTUR1"};

static SDL_Surface *plain, *back_[2][2], *star[2], *pale, *big_star[2], *prev_[2], *cover[NBOOK], *pict, *page_s, *bg_read;
static TTF_Font *fr[2], *fb[2];
static Item items[60];
static int nitems, hover = -1, mode, shelf_page, list_page, book, sec, part, parts, path_[40], npath, quest, review, newstars, newend, lay[5], wrong[5], order_at, answered, tries, word = -1, keys_on;
static struct { const char *s; int n, def, x, y, w, part; } tok[MAXTOK];
static int ntok;
static struct { char w[28]; const char *d; int dn; } def_[MAXDEF];
static int ndef;
static const Book *B;

/* ---------------------------------------------------------------- saving */
static void where(char *p, size_t n) { const char *h = getenv("HOME"); snprintf(p, n, "%s/.letture", h ? h : "/tmp"); }
static void load(void)
{
    char p[700];
    static typeof(k) t;
    where(p, sizeof p);
    FILE *f = fopen(p, "rb");
    if (!f) return;
    int ok = fread(&t, 1, sizeof t, f) == sizeof t && !memcmp(t.mark, k.mark, 8) && t.nrec >= 0 && t.nrec <= MAXREC && t.nseen >= 0 && t.nseen <= MAXSEEN && t.nlog >= 0 && t.nlog <= MAXLOG;
    fclose(f);
    if (!ok) return;
    for (int i = 0; i < t.nrec; i++) { t.rec[i].id[15] = 0; if (t.rec[i].stars > 3) t.rec[i].stars = 3; }
    for (int i = 0; i < t.nseen; i++) t.seen[i].w[27] = t.seen[i].id[15] = 0;
    t.big = !!t.big; if (t.chip < 0 || t.chip > 3) t.chip = 0;
    k = t;
}
static void store(void)
{
    char p[700], t[720];
    where(p, sizeof p); snprintf(t, sizeof t, "%s.tmp", p);
    FILE *f = fopen(t, "wb");
    int ok = f && fwrite(&k, sizeof k, 1, f) == 1 && !fflush(f) && !fsync(fileno(f));
    if (f && fclose(f)) ok = 0;
    if (!ok || rename(t, p)) { fprintf(stderr, "saving %s failed\n", p); unlink(t); }
}
static Rec *rec(int b)
{
    static Rec none;
    for (int i = 0; i < k.nrec; i++) if (!strcmp(k.rec[i].id, BOOK[b].id)) return &k.rec[i];
    if (k.nrec == MAXREC) { memset(&none, 0, sizeof none); return &none; }
    Rec *r = &k.rec[k.nrec++];
    memset(r, 0, sizeof *r); snprintf(r->id, sizeof r->id, "%s", BOOK[b].id);
    return r;
}
static int nends(const Book *b) { int n = 0; for (int i = 0; i < b->nsec; i++) n += b->sec[i].end != NULL; return n; }
static int bits(unsigned v) { int n = 0; for (; v; v &= v - 1) n++; return n; }
static int stars_of(int b) { Rec *r = rec(b); return BOOK[b].kind == 2 ? SDL_min(3, bits(r->ends)) : r->stars; }

/* ---------------------------------------------------------------- the text: words in lines, lines in pages */
static void set_page(void)
{
    SDL_FreeSurface(page_s);
    page_s = SDL_CreateRGBSurfaceWithFormat(0, TWD + 8, TH + 10, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!page_s) return;
    SDL_FillRect(page_s, NULL, 0xff000000 | PAPER);
    for (int i = 0; i < ntok; i++) if (tok[i].part == part) {
        char s[120];
        snprintf(s, sizeof s, "%.*s", tok[i].n, tok[i].s);
        SDL_Surface *t = TTF_RenderUTF8_Blended(tok[i].def ? fb[k.big] : fr[k.big], s, RGB(tok[i].def ? 0x6a2bb0 : INK));
        if (!t) continue;
        put(t, page_s, tok[i].x, tok[i].y);
        if (tok[i].def) for (int x = tok[i].x + 1; x < tok[i].x + tok[i].w - 2; x += 6) box(page_s, (SDL_Rect){x, tok[i].y + TTF_FontAscent(fr[k.big]) + 4, 3, 2}, 0xb48ae0);
        SDL_FreeSurface(t);
    }
}
static void add_tok(const char *s, int n, int d, int w) { if (ntok < MAXTOK && n > 0) { tok[ntok].s = s; tok[ntok].n = n; tok[ntok].def = d; tok[ntok].w = w; ntok++; } }
static void flow(int cap)                       /* the text of this scene in pages at most cap high */
{
    const char *s = B->sec[sec].text;
    int lh = k.big ? 35 : 28, x = 0, y = 0, p = 0, space, ln = 0;
    ntok = ndef = 0; word = -1;
    TTF_SizeUTF8(fr[k.big], " ", &space, NULL);
    while (*s) {
        int first = ntok, w = 0, tw;
        char b[160];
        while (*s && *s != ' ' && *s != '\n') {             /* one word, maybe with an explained part: «[ciurma|tutti i marinai]?» */
            if (*s == '[') {
                const char *bar = strchr(s, '|'), *e = strchr(s, ']');
                int n = (int)(bar - s - 1);
                if (ndef < MAXDEF - 1) { ndef++; snprintf(def_[ndef].w, sizeof def_[0].w, "%.*s", n, s + 1); def_[ndef].d = bar + 1; def_[ndef].dn = (int)(e - bar - 1); }
                snprintf(b, sizeof b, "%.*s", n, s + 1); TTF_SizeUTF8(fb[k.big], b, &tw, NULL);
                add_tok(s + 1, n, ndef, tw); w += tw; s = e + 1;
            } else {
                int n = (int)strcspn(s, " \n[");
                snprintf(b, sizeof b, "%.*s", n, s); TTF_SizeUTF8(fr[k.big], b, &tw, NULL);
                add_tok(s, n, 0, tw); w += tw; s += n;
            }
        }
        if (x && x + w > TWD) { x = 0; ln++; }
        if ((ln + 1) * lh + y > cap) { ln = 0; p++; y = 0; }
        for (int i = first, u = x; i < ntok; i++) { tok[i].x = u; tok[i].y = ln * lh + y; tok[i].part = p; u += tok[i].w; }
        x += w + space;
        if (*s == '\n') { x = 0; ln++; y += 8; s++; }
        else if (*s) s++;
    }
    parts = ntok ? tok[ntok - 1].part + 1 : 1;
}
static void set_text(void)
{
    int cap = TH + 8, n;
    flow(cap); n = parts;
    if (n > 1) { while (cap > 100) { flow(cap - 14); if (parts > n) break; cap -= 14; } flow(cap); }       /* pages of about the same length, no last page with one line */
    part = SDL_clamp(part, 0, parts - 1);
    set_page();
    char f[80];
    snprintf(f, sizeof f, "letture_%s", B->sec[sec].pic);
    SDL_FreeSurface(pict); pict = pic(f);
    for (int v = 0; v < pict->h; v++) for (int u = pict->w - 20; u < pict->w; u++) if (v < 20 || v >= pict->h - 20) {      /* the round corners of the sheet */
        double dx = u + .5 - (pict->w - 20), dy = v < 20 ? 20 - v - .5 : v + .5 - (pict->h - 20), d = sqrt(dx * dx + dy * dy) - 20;
        Uint32 *q = (Uint32 *)((Uint8 *)pict->pixels + v * pict->pitch) + u;
        if (d > -.5) *q = (*q & 0xffffff) | (Uint32)(SDL_clamp(.5 - d, 0, 1) * 255) << 24;
    }
}
static void to_scene(int s, int last) { sec = s; part = last ? 99 : 0; set_text(); if (!review) { Rec *r = rec(book); r->at = (Uint8)s; r->open = 1; r->quiz = r->pad = 0; store(); } }
static void shuffle(void);
static void finish(void);
static void open_book(int b, int again)
{
    Rec *r = rec(b);
    book = b; B = &BOOK[b]; npath = 0; review = 0; mode = READ;
    if (r->open && !again && r->at < B->nsec) {
        if (r->quiz && r->quiz <= B->nq) { quest = r->quiz - 1; answered = r->hits; }
        int q = r->quiz, h = r->hits;
        sec = r->at; part = 0; set_text();
        if (q && q <= B->nq) { mode = QUIZ; quest = q - 1; answered = h; if (r->pad & 128) { finish(); return; } tries = r->pad & 3; order_at = 0; memset(wrong, 0, sizeof wrong); shuffle(); }
        if (B->kind != 2) for (int i = 0; i < sec; i++) path_[npath++] = i;
        return;
    }
    answered = 0;
    to_scene(0, 0);
}
static void shuffle(void)                       /* the answers of this question in a new order */
{
    int n = 0;
    while (n < 5 && B->q[quest].o[n]) { lay[n] = n; n++; }
    for (int t = 0; t < 20; t++) {
        for (int i = n - 1; i > 0; i--) { int j = rand() % (i + 1), a = lay[i]; lay[i] = lay[j]; lay[j] = a; }
        int same = 1; for (int i = 0; i < n; i++) same &= lay[i] == i;
        if (!same || !B->q[quest].order) break;
    }
}
static void ask(int q) { quest = q; tries = order_at = 0; memset(wrong, 0, sizeof wrong); shuffle(); mode = QUIZ; review = 0; Rec *r = rec(book); r->quiz = (Uint8)(q + 1); r->hits = (Uint8)answered; r->pad = 0; store(); }
static void finish(void)
{
    Rec *r = rec(book);
    int before = stars_of(book);
    if (B->kind == 2) {
        int n = 0;
        for (int i = 0; i < sec; i++) n += B->sec[i].end != NULL;
        newend = !(r->ends & 1 << n); r->ends |= (Uint8)(1 << n);
    } else r->stars = (Uint8)SDL_max(r->stars, answered >= B->nq ? 3 : answered * 2 >= B->nq ? 2 : 1);
    newstars = stars_of(book) - before;
    r->open = r->quiz = r->hits = r->pad = 0; if (r->times < 250) r->times++;
    r->day = p_today(); store();
#ifdef RIPASSO_H
    ripasso_salva();
#endif
    fatto_bene("letture", B->lv >= 2 && (B->kind == 2 ? bits(r->ends) >= 2 : answered * 2 >= B->nq));
    mode = END; suono(SU_WIN);
}
static void log_answer(int got)
{
    if (k.nlog == MAXLOG) { memmove(k.log, k.log + 1, sizeof k.log[0] * (MAXLOG - 1)); k.nlog--; }
    Log *l = &k.log[k.nlog++];
    memset(l, 0, sizeof *l); l->day = p_today(); snprintf(l->id, sizeof l->id, "%s", B->id); l->q = (Uint8)quest; l->got = (Uint8)got;
#ifdef RIPASSO_H                                /* 0.7.0 on: what is true is worth knowing later too; the details of a tale are not */
    const Quest *q = &B->q[quest];
    char key[24], ask_[300];
    if (B->kind != 1 || q->order || !q->o[1]) return;
    snprintf(key, sizeof key, "%.16s%d", B->id, quest + 1); snprintf(ask_, sizeof ask_, "«%s». %s", B->title, q->t);
    for (int i = 0; i < 4 && q->o[i]; i++) { int w; TTF_SizeUTF8(f15, q->o[i], &w, NULL); if (w > 300 || strlen(q->o[i]) > 63) return; }
    if (strlen(ask_) < 200) ripasso("letture", key, got == 2, R_SCELTA, "", ask_, q->o[0], q->o[1], q->o[2], q->o[2] ? q->o[3] : NULL);
#endif
}
static void learn(int d)                        /* this word goes into "Le mie parole" */
{
    for (int i = 0; i < k.nseen; i++) if (!strcmp(k.seen[i].w, def_[d].w)) return;
    if (k.nseen == MAXSEEN) { memmove(k.seen, k.seen + 1, sizeof k.seen[0] * (MAXSEEN - 1)); k.nseen--; }
    Seen *s = &k.seen[k.nseen++];
    memset(s, 0, sizeof *s); snprintf(s->w, sizeof s->w, "%s", def_[d].w); snprintf(s->id, sizeof s->id, "%s", B->id); s->day = p_today();
    store();
}
static int meaning(const Seen *s, char *out, size_t n)      /* the explanation of a collected word, from its text */
{
    char w[40];
    snprintf(w, sizeof w, "[%s|", s->w);
    for (int b = 0; b < NBOOK; b++) for (int i = 0; i < BOOK[b].nsec; i++) { const char *q = strcmp(BOOK[b].id, s->id) ? NULL : strstr(BOOK[b].sec[i].text, w); if (q) { q += strlen(w); snprintf(out, n, "%.*s", (int)strcspn(q, "]"), q); return 1; } }
    return 0;
}

/* ---------------------------------------------------------------- drawing */
static void add(int kind, int arg, SDL_Rect r) { if (nitems < (int)SDL_arraysize(items)) items[nitems++] = (Item){r, kind, arg}; }
#define is_hover() (hover == nitems)
static void rbox(int x, int y, int w, int h, int r, Uint32 c) { aiuto_box(scr, x, y, w, h, r, 0, c); }
static void button(int kind, int arg, int x, int y, int w, int h, const char *say, int look)     /* look: 0 white, 1 yellow, 2 purple */
{
    int on = is_hover(), tw;
    int rr = look == 2 ? 16 : h / 2;
    if (on) { rbox(x - 4, y - 4, w + 8, h + 8, rr + 4, look == 1 ? 0xffffff : SUN); rbox(x - 1, y - 1, w + 2, h + 2, rr + 1, NIGHT); }
    rbox(x, y, w, h, rr, look == 1 ? SUN : look == 2 ? MAUVE : 0xffffff);
    TTF_Font *f = look == 2 ? f16 : f18;
    TTF_SizeUTF8(f, say, &tw, NULL);
    SDL_Color c = look == 2 ? WHITE : DARK;
    if (tw > w - 24) { int l = aiuto_para(NULL, f, say, 0, 0, w - 28, 20, 0, NULL); aiuto_para(scr, f, say, x + 16, y + (h - l * 20) / 2, w - 28, 20, look == 2 ? 0xffffff : NIGHT, NULL); }
    else text(f, say, look == 2 ? x + 18 : x + w / 2, y + (h - TTF_FontHeight(f)) / 2, c, look == 2 ? 0 : 1, 0);
    add(kind, arg, (SDL_Rect){x, y, w, h});
}
static void stars(int n, int x, int y, int big) { for (int i = 0; i < 3; i++) put(big ? big_star[i < n] : i < n ? star[1] : pale, scr, x + i * (big ? big_star[0]->w + 8 : star[0]->w + 2), y); }
static void bar(const char *title, int inner)
{
    put(mode == READ && !review ? bg_read : plain, scr, 0, 0);
    put(back_[inner][is_hover()], scr, 12, 2); add(K_BACK, 0, (SDL_Rect){20, 10, 118, 44});
    text(f20, title, 204, 20, WHITE, 0, 420);
}
static int wanted(int b) { return !k.chip || BOOK[b].kind == k.chip - 1; }
static void draw_shelf(void)
{
    int shown[NBOOK], n = 0, done = 0;
    char s[200];
    put(plain, scr, 0, 0);
    put(back_[0][is_hover()], scr, 12, 2); add(K_BACK, 0, (SDL_Rect){20, 10, 118, 44});
    text(f28, "Letture", 204, 14, WHITE, 0, 0);
    for (int i = 0; i < NBOOK; i++) { if (wanted(i)) shown[n++] = i; done += rec(i)->times > 0; }
    snprintf(s, sizeof s, "Ne hai lette %d su %d", done, NBOOK);
    text(f16, s, 780, 23, LILAC, 2, 0);
    for (int i = 0, x = 24; i < 4; i++) {
        int tw, sel = k.chip == i;
        TTF_SizeUTF8(f16, CHIP[i], &tw, NULL);
        rbox(x, 66, tw + 32, 38, 19, sel ? SUN : is_hover() ? MAUVE : PLUM);
        text(f16, CHIP[i], x + 16, 75, sel ? DARK : WHITE, 0, 0);
        add(K_CHIP, i, (SDL_Rect){x, 66, tw + 32, 38}); x += tw + 42;
    }
    int pages = (n + PER - 1) / PER;
    shelf_page = SDL_clamp(shelf_page, 0, pages - 1);
    rbox(446, 66, 168, 38, 19, is_hover() ? MAUVE : PLUM);
    snprintf(s, sizeof s, "Le mie parole: %d", k.nseen); text(f16, s, 530, 75, WHITE, 1, 0); add(K_LIST, 0, (SDL_Rect){446, 66, 168, 38});
    if (pages > 1) {
        for (int i = 0; i < 2; i++) {
            int ok = i ? shelf_page + 1 < pages : shelf_page > 0, x = i ? 740 : 640;
            rbox(x, 65, 40, 40, 20, ok ? is_hover() ? SUN : 0xffffff : PLUM);
            aiuto_icon(scr, i ? IC_DESTRA : IC_SINISTRA, x + 8, 73, 24, ok ? NIGHT : MAUVE);
            if (ok) add(K_PAGE, i ? 1 : -1, (SDL_Rect){x, 65, 40, 40});
        }
        snprintf(s, sizeof s, "%d di %d", shelf_page + 1, pages); text(f16, s, 710, 75, WHITE, 1, 0);
    }
    for (int i = 0; i < PER && shelf_page * PER + i < n; i++) {
        int b = shown[shelf_page * PER + i], x = 20 + i % 4 * 194, y = 116 + i / 4 * 180, st = stars_of(b), l;
        if (is_hover()) rbox(x - 5, y - 5, 188, 180, 23, SUN);
        rbox(x, y, 178, 170, 18, 0xffffff);
        put(cover[b], scr, x + 6, y + 6);
        if (BOOK[b].kind) { int tw; TTF_SizeUTF8(f15, KIND[BOOK[b].kind], &tw, NULL); rbox(x + 12, y + 12, tw + 18, 24, 12, NIGHT); text(f15, KIND[BOOK[b].kind], x + 21, y + 15, WHITE, 0, 0); }
        if (rec(b)->open) { rbox(x + 70, y + 84, 98, 24, 12, SUN); text(f15, "Continua", x + 119, y + 87, DARK, 1, 0); }
        l = aiuto_para(NULL, f15, BOOK[b].title, 0, 0, 160, 17, 0, NULL);
        if (l == 1) text(f15, BOOK[b].title, x + 89, y + 118, DARK, 1, 166);
        else { char *c; snprintf(s, sizeof s, "%s", BOOK[b].title); int best = 999; char *cut = NULL; for (c = s; (c = strchr(c, ' ')); c++) { int a, e; *c = 0; TTF_SizeUTF8(f15, s, &a, NULL); TTF_SizeUTF8(f15, c + 1, &e, NULL); *c = ' '; if (abs(a - e) < best) { best = abs(a - e); cut = c; } } if (cut) { *cut = 0; text(f15, cut + 1, x + 89, y + 128, DARK, 1, 170); } text(f15, s, x + 89, y + 111, DARK, 1, 170); }
        for (int j = 0; j < 4; j++) disc(scr, x + 17 + j * 12, y + 157, 4.2, j <= BOOK[b].lv ? LCOL[BOOK[b].lv] : 0xdccff0);
        for (int j = 0; j < 3; j++) put(j < st ? star[1] : pale, scr, x + 172 - (3 - j) * 21, y + 147);
        add(K_BOOK, b, (SDL_Rect){x, y, 178, 170});
    }
}
static void draw_bubble(void)
{
    if (word < 0) return;
    int d = tok[word].def, wide;
    char s[300];
    snprintf(s, sizeof s, "%.*s", def_[d].dn, def_[d].d);
    int l = aiuto_para(NULL, f16, s, 0, 0, 290, 22, 0, &wide), tw;
    TTF_SizeUTF8(f18, def_[d].w, &tw, NULL);
    int w = SDL_max(wide, tw) + 32, h = l * 22 + 52, x = SDL_clamp(TX + tok[word].x + tok[word].w / 2 - w / 2, 26, 478 - w), y = TY + tok[word].y + 32;
    if (y + h > 410) y = TY + tok[word].y - h - 6;
    rbox(x - 3, y - 3, w + 6, h + 6, 18, 0x6a2bb0);
    rbox(x, y, w, h, 15, 0xf3eafd);
    text(f18, def_[d].w, x + 16, y + 10, (SDL_Color){106, 43, 176, 255}, 0, 0);
    aiuto_para(scr, f16, s, x + 16, y + 38, 290, 22, NIGHT, NULL);
}
static int last_page(void) { return part == parts - 1 && (B->kind == 2 ? 1 : sec == B->nsec - 1); }
static void draw_read(void)
{
    bar(B->title, 1);
    rbox(PX, PY, PW, PH, 20, PAPER);
    put(pict, scr, PX + PW - 300, PY);
    if (page_s) put(page_s, scr, TX, TY);
    { int x = 660; rbox(x, 10, 120, 44, 22, is_hover() ? MAUVE : PLUM); rbox(k.big ? x + 60 : x + 4, 14, 56, 36, 18, SUN); text(f16, "A", x + 32, 22, k.big ? WHITE : DARK, 1, 0); text(f28, "A", x + 88, 14, k.big ? DARK : WHITE, 1, 0); add(K_SIZE, 0, (SDL_Rect){x, 10, 120, 44}); }
    for (int i = 0; i < ntok; i++) if (tok[i].def && tok[i].part == part) {
        SDL_Rect r = {TX + tok[i].x - 3, TY + tok[i].y - 3, tok[i].w + 6, TTF_FontHeight(fr[k.big]) + 8};
        if (is_hover() || word == i) aiuto_box(scr, r.x - 2, r.y, r.w + 4, r.h, 8, 2.5, 0xb48ae0);
        add(K_WORD, i, r);
    }
    int first = !sec && !part;
    if (review) { button(K_GO, 0, 290, 422, 220, 46, "Torna alla domanda", 1); }
    if (!first || review) {
        int ok = part > 0 || (B->kind != 2 && sec > 0) || (B->kind == 2 && npath > 0);
        if (ok) { put(prev_[is_hover()], scr, 12, 415); add(K_PREV, 0, (SDL_Rect){20, 423, 44, 44}); }
    }
    const Sec *s = &B->sec[sec];
    if (B->kind == 2 && part == parts - 1 && !s->end) { for (int i = 0; i < 2; i++) button(K_GO, s->go[i], 76 + i * 356, 420, 344, 50, s->say[i], 2); }
    else if (!review || part < parts - 1 || sec < B->nsec - 1) {
        int end = last_page();
        if (!(review && end)) button(K_NEXT, 0, end && !review ? 600 : 640, 422, end && !review ? 180 : 140, 46, !end || review ? "Avanti" : B->kind == 2 ? "Il finale" : "Alle domande", review ? 0 : 1);
    }
    if (B->kind != 2 && !review) {              /* how far */
        int n = B->nsec;
        for (int i = 0; i < n; i++) { int x = 400 - (n - 1) * 15 + i * 30; if (i == sec) rbox(x - 11, 440, 22, 10, 5, SUN); else disc(scr, x, 445, 5, i < sec ? 0xd6c4ec : MAUVE); }
    }
    draw_bubble();
}
static void draw_quiz(void)
{
    const Quest *q = &B->q[quest];
    char s[200];
    int n = 0;
    bar(B->title, 1);
    while (n < 5 && q->o[n]) n++;
    snprintf(s, sizeof s, "Domanda %d di %d", quest + 1, B->nq);
    text(f16, s, 780, 23, LILAC, 2, 0);
    rbox(PX, PY, PW, PH, 20, PAPER);
    int l = aiuto_para(scr, f20, q->t, 50, 82, 700, 27, NIGHT, NULL), y = 82 + l * 27 + 14, right = 0, hh = q->order ? 46 : 58;
    for (int i = 0; i < n; i++) {
        int a = lay[i], on = is_hover(), ok = q->order ? a < order_at : wrong[i] == 2, no = !q->order && wrong[i] == 1;
        right |= !q->order && wrong[i] == 2;
        Uint32 c = ok ? 0xd8f5e0 : no ? 0xf1ebf7 : on ? 0xe0cdf7 : 0xeee4fa;
        if (on && !ok && !no) rbox(46, y - 4, 708, hh + 8, 18, 0x8a55f0);
        rbox(50, y, 700, hh, 15, c);
        disc(scr, 80, y + hh / 2, 16, ok ? GREEN : no ? 0xd9cce8 : MAUVE);
        if (ok && !q->order) aiuto_icon(scr, IC_SI, 68, y + hh / 2 - 12, 24, 0xffffff);
        else if (no) aiuto_icon(scr, IC_NO, 68, y + hh / 2 - 12, 24, 0xffffff);
        else { if (q->order) snprintf(s, sizeof s, ok ? "%d" : "?", a + 1); else snprintf(s, sizeof s, "%d", i + 1); text(f18, s, 80, y + hh / 2 - 11, WHITE, 1, 0); }
        text(f18, q->o[a], 110, y + hh / 2 - 11, no ? RGB(0xa796be) : DARK, 0, 630);
        if (!ok && !no && !right) add(K_OPT, i, (SDL_Rect){50, y, 700, hh});
        y += hh + 9;
    }
    if (q->order && order_at >= n) right = 1;
    if (right) { text(f18, tries ? "Giusto! Hai cercato bene." : "Giusto, e a memoria!", 50, 434, WHITE, 0, 0); button(K_NEXT, 0, 620, 422, 160, 46, "Avanti", 1); }
    else if (tries) {
        if (q->order) snprintf(s, sizeof s, "No: prima è successa un’altra cosa."); else snprintf(s, sizeof s, "Non è questa. La risposta è nel testo.");
        text(f18, s, 50, 434, WHITE, 0, 0); button(K_REREAD, 0, 620, 422, 160, 46, "Rileggi", 1);
    } else text(f16, q->order ? "Clicca le frasi una dopo l’altra, dalla prima all’ultima." : "Prova a memoria: poi, se serve, puoi rileggere.", 50, 436, LILAC, 0, 0);
    right |= 0;
}
static void draw_end(void)
{
    char s[300];
    int st = stars_of(book), y = 82;
    bar(B->title, 1);
    rbox(PX, PY, PW, PH, 20, PAPER);
    stars(st, 400 - (big_star[0]->w * 3 + 16) / 2, y, 1); y += big_star[0]->h + 10;
    if (B->kind == 2) {
        int all = nends(B), got = bits(rec(book)->ends);
        snprintf(s, sizeof s, "Finale: %s", B->sec[sec].end ? B->sec[sec].end : ""); text(f28, s, 400, y, DARK, 1, 720);
        snprintf(s, sizeof s, got == all ? "Hai trovato tutti i %d finali!" : newend ? "È un finale nuovo! Ne hai trovati %d su %d." : "Questo lo conoscevi. Ne hai trovati %d su %d.", got == all ? all : got, all);
        text(f18, s, 400, y + 40, RGB(SOFT), 1, 0);
    } else {
        text(f28, answered >= B->nq ? "Hai una memoria di ferro!" : "Lettura finita!", 400, y, DARK, 1, 0);
        snprintf(s, sizeof s, "Risposte giuste a memoria: %d su %d", answered, B->nq); text(f18, s, 400, y + 40, RGB(SOFT), 1, 0);
    }
    y += 82;
    int l = aiuto_para(NULL, f18, B->talk, 0, 0, 560, 26, 0, NULL), h = l * 26 + 56;
    rbox(70, y, 660, h, 18, 0xe9ddf8);
    aiuto_icon(scr, IC_IDEA, 90, y + 16, 24, 0x6a2bb0);
    text(f16, "Parlane con qualcuno", 126, y + 17, RGB(0x6a2bb0), 0, 0);
    aiuto_para(scr, f18, B->talk, 126, y + 42, 560, 26, NIGHT, NULL);
    int more = B->kind == 2 && bits(rec(book)->ends) < nends(B);
    button(K_AGAIN, 0, more ? 560 : 20, 422, more ? 220 : 180, 46, more ? "Cerca un altro finale" : "Rileggi", more);
    button(K_BACK, 0, more ? 20 : 580, 422, 200, 46, "Altre letture", !more);
}
static void draw_words(void)
{
    enum { PG = 6 };
    char s[300];
    int pages = SDL_max(1, (k.nseen + PG - 1) / PG);
    list_page = SDL_clamp(list_page, 0, pages - 1);
    bar("Le mie parole", 1);
    rbox(PX, PY, PW, 400, 20, PAPER);
    if (!k.nseen) { text(f20, "Qui arrivano le parole che scopri leggendo.", 400, 200, DARK, 1, 0); text(f18, "Nelle storie clicca le parole viola: ti dicono che cosa vogliono dire.", 400, 240, RGB(SOFT), 1, 0); }
    for (int i = 0; i < PG && list_page * PG + i < k.nseen; i++) {
        const Seen *w = &k.seen[k.nseen - 1 - list_page * PG - i];
        int y = 76 + i * 62;
        if (i) box(scr, (SDL_Rect){44, y - 3, 712, 1}, 0xe3d8f0);
        text(f18, w->w, 46, y + 16, RGB(0x6a2bb0), 0, 190);
        if (meaning(w, s, sizeof s)) { int l = aiuto_para(NULL, f16, s, 0, 0, 500, 21, 0, NULL); aiuto_para(scr, f16, s, 246, y + 28 - l * 21 / 2, 500, 21, NIGHT, NULL); }
    }
    if (pages > 1) {
        for (int i = 0; i < 2; i++) { int ok = i ? list_page + 1 < pages : list_page > 0, x = i ? 736 : 612; rbox(x, 10, 44, 44, 22, ok ? is_hover() ? SUN : 0xffffff : PLUM); aiuto_icon(scr, i ? IC_DESTRA : IC_SINISTRA, x + 10, 20, 24, ok ? NIGHT : MAUVE); if (ok) add(K_PAGE, i ? 1 : -1, (SDL_Rect){x, 10, 44, 44}); }
        snprintf(s, sizeof s, "%d di %d", list_page + 1, pages); text(f18, s, 696, 21, WHITE, 1, 0);
    }
}
static void draw(void)
{
    if (!(scr = SDL_GetWindowSurface(win))) return;
    nitems = 0;
    if (mode == SHELF) draw_shelf(); else if (mode == READ) draw_read(); else if (mode == QUIZ) draw_quiz(); else if (mode == WORDS) draw_words(); else draw_end();
    draw_toast(W / 2, 424);
    SDL_UpdateWindowSurface(win);
}

/* ---------------------------------------------------------------- what happens */
static void next_page(void)
{
    if (part < parts - 1) { part++; word = -1; set_page(); }
    else if (B->kind == 2) { if (B->sec[sec].end) finish(); return; }
    else if (sec < B->nsec - 1) to_scene(sec + 1, 0);
    else if (!review) { answered = 0; ask(0); }
    suono(SU_CLICK);
}
static void prev_page(void)
{
    if (part > 0) { part--; word = -1; set_page(); }
    else if (B->kind == 2) { if (npath > 0) to_scene(path_[--npath], 1); }
    else if (sec > 0) to_scene(sec - 1, 1);
}
static void to_question(void) { review = 0; mode = QUIZ; }
static void leave(void)
{
    if (mode == READ && review) { to_question(); return; }
    mode = SHELF; word = -1; store();
}
static int press(Item t)                        /* 0 = leave the program */
{
    if (t.kind != K_WORD && word >= 0) word = -1;
    switch (t.kind) {
    case K_BACK: if (mode == SHELF) return 0; leave(); break;
    case K_BOOK: open_book(t.arg, 0); suono(SU_CLICK); break;
    case K_CHIP: k.chip = t.arg; shelf_page = 0; break;
    case K_PAGE: if (mode == WORDS) list_page += t.arg; else shelf_page += t.arg; break;
    case K_LIST: mode = WORDS; list_page = 0; break;
    case K_SIZE: k.big = !k.big; { int f = 0; for (int i = 0; i < ntok; i++) if (tok[i].part == part) { f = i; break; } part = 0; set_text(); part = tok[SDL_min(f, ntok - 1)].part; set_page(); } store(); break;
    case K_WORD: if (word == t.arg) word = -1; else { word = t.arg; learn(tok[word].def); suono(SU_POP); } break;
    case K_PREV: prev_page(); break;
    case K_NEXT:
        if (mode == READ) next_page();
        else if (quest + 1 < B->nq) ask(quest + 1); else finish();
        break;
    case K_GO: if (review) { to_question(); break; } if (npath < 40) path_[npath++] = sec; to_scene(t.arg, 0); suono(SU_CLICK); break;
    case K_REREAD: review = 1; mode = READ; sec = B->q[quest].at; part = 0; if (B->q[quest].order) sec = 0; set_text(); break;
    case K_AGAIN: open_book(book, 1); break;
    case K_OPT: {
        const Quest *q = &B->q[quest];
        int a = lay[t.arg], n = 0;
        while (n < 5 && q->o[n]) n++;
        if (q->order ? a == order_at : a == 0) {
            if (q->order) { order_at++; if (order_at < n) { suono(SU_CLICK); break; } } else wrong[t.arg] = 2;
            suono(SU_GOOD); if (!tries) { answered++; } log_answer(tries ? 1 : 2);
            { Rec *r = rec(book); r->quiz = (Uint8)(quest + 2); r->hits = (Uint8)answered; r->pad = 0; if (quest + 1 >= B->nq) { r->quiz = (Uint8)(quest + 1); r->pad = 128; } store(); }
        } else { tries++; if (!q->order) wrong[t.arg] = 1; rec(book)->pad = (Uint8)SDL_min(tries, 3); store(); suono(SU_BAD); }
        break; }
    }
    return 1;
}
static int at(int x, int y) { for (int i = nitems - 1; i >= 0; i--) if (SDL_PointInRect(&(SDL_Point){x, y}, &items[i].r)) return i; return -1; }
static int find(int kind) { for (int i = 0; i < nitems; i++) if (items[i].kind == kind) return i; return -1; }
static void move(int dx, int dy)                /* the arrows go to the nearest thing on that side */
{
    if (hover < 0 || hover >= nitems) { hover = mode == SHELF ? find(K_BOOK) : mode == QUIZ ? find(K_OPT) : find(K_GO) >= 0 ? find(K_GO) : 0; return; }
    SDL_Rect a = items[hover].r;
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
    int go = s == SDLK_RETURN || s == SDLK_KP_ENTER || s == SDLK_SPACE, n = s >= SDLK_1 && s <= SDLK_9 ? s - SDLK_1 : s >= SDLK_KP_1 && s <= SDLK_KP_9 ? s - SDLK_KP_1 : -1;
    if (kit_key(e)) return 1;
    if (s == SDLK_ESCAPE) { if (e->repeat) return 1; if (word >= 0) { word = -1; return 1; } return press((Item){.kind = K_BACK}); }
    if (go && e->repeat) return 1;
    if (mode == READ) {
        int fork_ = B->kind == 2 && part == parts - 1 && !B->sec[sec].end;
        if (s == SDLK_TAB) {                    /* the next violet word of this page */
            int from = word < 0 ? -1 : word, w = -1;
            for (int i = from + 1; i < ntok; i++) if (tok[i].def && tok[i].part == part) { w = i; break; }
            word = w; if (w >= 0) learn(tok[w].def);
            return 1;
        }
        if (s == SDLK_PLUS || s == SDLK_KP_PLUS || s == SDLK_MINUS || s == SDLK_KP_MINUS) { if (k.big == (s == SDLK_MINUS || s == SDLK_KP_MINUS)) press((Item){.kind = K_SIZE}); return 1; }
        if (fork_ && (n == 0 || n == 1)) return press((Item){.kind = K_GO, .arg = B->sec[sec].go[n]});
        if (s == SDLK_LEFT || s == SDLK_PAGEUP) { word = -1; prev_page(); return 1; }
        if (s == SDLK_UP || s == SDLK_DOWN) { move(0, s == SDLK_UP ? -1 : 1); return 1; }
        if (go && hover >= 0 && hover < nitems && keys_on) return press(items[hover]);
        if (go && review) { to_question(); return 1; }
        if (!fork_ && (s == SDLK_RIGHT || s == SDLK_PAGEDOWN || go)) { word = -1; if (!(review && last_page())) next_page(); return 1; }
        return 1;
    }
    if (mode == QUIZ && n >= 0) { for (int i = 0; i < nitems; i++) if (items[i].kind == K_OPT && items[i].arg == n) return press(items[i]); return 1; }
    if (s == SDLK_LEFT || s == SDLK_RIGHT || s == SDLK_UP || s == SDLK_DOWN) { move(s == SDLK_LEFT ? -1 : s == SDLK_RIGHT, s == SDLK_UP ? -1 : s == SDLK_DOWN); keys_on = 1; return 1; }
    if (s == SDLK_PAGEUP || s == SDLK_PAGEDOWN) { int d = s == SDLK_PAGEUP ? -1 : 1; if (mode == WORDS) list_page += d; else shelf_page += d; return 1; }
    if (go) {
        int i = find(K_NEXT);
        if (mode == QUIZ && i >= 0) return press(items[i]);
        if (hover >= 0 && hover < nitems) return press(items[hover]);
        if (mode == END) leave();
    }
    return 1;
}
static int my_cards(int x, int y)
{
    int i = at(x, y);
    if (i < 0) return 0;
    Item t = items[i];
    switch (t.kind) {
    case K_BACK: if (mode == END && t.r.y > 100) return 0; return card_barra(t.r, mode == SHELF ? "Esci" : "Indietro", mode == SHELF ? "Torna ai pianeti" : review ? "Torna alla domanda" : "Torna allo scaffale: resta il segno");
    case K_SIZE: aiuto_card(t.r, NULL, "Lettere", "Normali o grandi", "+ -"); return 1;
    case K_LIST: aiuto_card(t.r, NULL, "Le mie parole", "Le parole che hai scoperto leggendo", NULL); return 1;
    case K_BOOK: { static char s[120]; const Book *b = &BOOK[t.arg]; snprintf(s, sizeof s, "%s, %s", LNAME[b->lv], b->kind == 2 ? "decidi tu come va" : b->lv == 0 ? "circa 2 minuti" : b->lv == 1 ? "circa 3 minuti" : "circa 5 minuti"); aiuto_card(t.r, NULL, b->title, s, NULL); return 1; }
    case K_PREV: aiuto_card(t.r, NULL, "Pagina prima", "Torna indietro di una pagina", "Freccia a sinistra"); return 1;
    }
    return 0;
}
static void help_tips(void)
{
    if (mode == SHELF) {
        aiuto_example("esempio_letture", "Storie da leggere, cose vere da scoprire e avventure in cui decidi tu.");
        aiuto_item(K_BOOK, -1, "Scegli una lettura. I pallini colorati dicono quanto è difficile, da uno a quattro.");
        aiuto_item(K_CHIP, -1, "Storie|inventate\nCose vere|animali, scienza, storia\nScegli tu|la storia cambia con te");
        aiuto_item(K_LIST, -1, "Qui trovi le parole difficili che hai scoperto.");
        aiuto_key("Frecce", "scelgono una lettura"); aiuto_key("Invio", "la apre"); aiuto_key("Pag su, Pag giù", "cambiano scaffale"); aiuto_key("Clic", "apre la lettura");
        aiuto_key("Rotella", "cambia scaffale");
    } else if (mode == READ) {
        aiuto_first("pagina");
        aiuto_area(PX, PY, 460, PH, "Leggi con calma: qui non c’è nessun orologio.");
        aiuto_item(K_WORD, -1, "Clicca una parola viola e leggi che cosa vuol dire.");
        aiuto_item(K_SIZE, -1, "Lettere normali o grandi.");
        if (B->kind == 2) aiuto_item(K_GO, -1, "Qui decidi tu! Ogni scelta porta a un finale diverso.");
        aiuto_item(K_NEXT, -1, "Gira la pagina. Se esci, il segno resta dove sei.");
        aiuto_key("Freccia a destra", "pagina dopo"); aiuto_key("Freccia a sinistra", "pagina prima"); aiuto_key("Tab", "spiega la parola viola"); aiuto_key("+ -", "lettere grandi o normali");
        if (B->kind == 2) aiuto_key("1 - 2", "scelgono che cosa fare");
        aiuto_key("Rotella", "gira le pagine"); aiuto_key("Clic", "spiega la parola viola");
    } else if (mode == QUIZ) {
        aiuto_first("domande");
        aiuto_say("Rispondi a memoria. Cercare nella testa aiuta a ricordare, anche quando non ci riesci.");
        aiuto_item(K_OPT, -1, B->q[quest].order ? "Clicca che cosa succede prima, poi che cosa succede dopo." : "Clicca la risposta. Se sbagli, puoi rileggere la pagina giusta.");
        aiuto_key("1 - 5", "scelgono la risposta"); aiuto_key("Frecce", "cambiano risposta"); aiuto_key("Invio", "conferma"); aiuto_key("Clic", "sceglie la risposta");
    } else if (mode == END) {
        aiuto_say("Le stelle dicono quanto hai ricordato, o quanti finali hai trovato. Puoi rileggere quando vuoi.");
        aiuto_area(70, 230, 660, 130, "Una domanda senza risposta giusta: parlane con qualcuno.");
        aiuto_key("Invio", "torna allo scaffale"); aiuto_key("Frecce", "scelgono un tasto");
    } else { aiuto_say("Le parole viola che hai cliccato nelle storie, con quello che vogliono dire."); aiuto_key("Pag su, Pag giù", "cambiano pagina"); aiuto_key("Rotella", "cambia pagina"); }
}

#ifdef CHECK
static int check(void)                          /* every page of every reading, in both sizes: nothing may be cut or lost */
{
    int bad = 0, pages = 0;
    for (int big = 0; big < 2; big++) for (int b = 0; b < NBOOK; b++) {
        k.big = big; B = &BOOK[b];
        for (sec = 0; sec < B->nsec; sec++) {
            part = 0; set_text(); pages += parts;
            int lh = k.big ? 35 : 28, rows[9] = {0};
            for (int i = 0; i < ntok; i++) { if (tok[i].x + tok[i].w > TWD + 1 || tok[i].y + lh > TH + 14) { printf("out: %s %d part %d at %d,%d '%.*s'\n", B->id, sec, tok[i].part, tok[i].x, tok[i].y, tok[i].n, tok[i].s); bad++; } if (tok[i].part < 9) rows[tok[i].part] = SDL_max(rows[tok[i].part], tok[i].y / lh + 1); }
            if (ntok >= MAXTOK) { printf("too long\n"); bad++; }
            if (parts > 1 && rows[parts - 1] < 3) printf("short last page: %s %d big %d (%d lines)\n", B->id, sec, big, rows[parts - 1]);
            for (int i = 0; i < 2; i++) if (B->sec[sec].say[i] && aiuto_para(NULL, f16, B->sec[sec].say[i], 0, 0, 316, 20, 0, NULL) > 2) { printf("long choice\n"); bad++; }
        }
        for (int i = 0; i < B->nq; i++) for (int j = 0; j < 5 && B->q[i].o[j]; j++) { int w; TTF_SizeUTF8(f18, B->q[i].o[j], &w, NULL); if (w > 630) { printf("long answer: %s\n", B->q[i].o[j]); bad++; } }
    }
    printf("%d books, %d pages, %d problems\n", NBOOK, pages, bad);
    return bad != 0;
}
#endif
int main(void)
{
    char s[80];
    kit_start("Letture");
    aiuto_tell = help_tips; aiuto_cards = my_cards;
    srand((unsigned)time(NULL) ^ (unsigned)getpid() << 8);
    fr[0] = font("Rubik-Regular", 19); fr[1] = font("Rubik-Regular", 25); fb[0] = font("Rubik-Medium", 19); fb[1] = font("Rubik-Medium", 25);
#ifdef CHECK
    return check();
#endif
    plain = pic("bg_plain"); bg_read = plain;
    back_[0][0] = pic("b_esci"); back_[0][1] = pic("b_esci_f"); back_[1][0] = pic("b_indietro"); back_[1][1] = pic("b_indietro_f"); prev_[0] = pic("b_prima"); prev_[1] = pic("b_prima_f");
    for (int i = 0; i < 2; i++) { snprintf(s, sizeof s, "pizzeria_stella%d", i); star[i] = pic(s); snprintf(s, sizeof s, "pizzeria_stellona%d", i); big_star[i] = pic(s); }
    { SDL_Surface *a; for (int i = 0; i < 2; i++) { a = smaller(star[i], 20, 20); if (a && a != star[i]) { SDL_FreeSurface(star[i]); star[i] = a; } } }
    pale = SDL_ConvertSurface(star[0], star[0]->format, 0); SDL_SetSurfaceAlphaMod(pale, 60); SDL_SetSurfaceAlphaMod(big_star[0], 60);
    for (int i = 0; i < NBOOK; i++) { snprintf(s, sizeof s, "letture_c_%s", BOOK[i].id); cover[i] = pic(s); }
    load();
    printf("letture ready after %u ms\n", SDL_GetTicks()); fflush(stdout);
    draw();
    for (;;) {
        SDL_Event ev;
        int again = 0;
        if (SDL_WaitEventTimeout(&ev, 1000)) do switch (ev.type) {
            case SDL_QUIT: store(); return 0;
            case SDL_WINDOWEVENT: again = 1; break;
            case SDL_KEYDOWN: if (!key(&ev.key)) { store(); return 0; } if (ev.key.keysym.sym == SDLK_UP || ev.key.keysym.sym == SDLK_DOWN) keys_on = 1; draw(); if (hover >= nitems) hover = -1; again = 1; break;
            case SDL_MOUSEMOTION: { int h = at(ev.motion.x, ev.motion.y); keys_on = 0; if (h != hover) { hover = h; again = 1; } break; }
            case SDL_MOUSEWHEEL: if (ev.wheel.y) {
                int d = ev.wheel.y > 0 ? -1 : 1;
                if (mode == SHELF) shelf_page += d; else if (mode == WORDS) list_page += d;
                else if (mode == READ) { word = -1; if (d < 0) prev_page(); else if (part < parts - 1 || (B->kind != 2 && sec < B->nsec - 1)) next_page(); }
                draw(); again = 1; } break;
            case SDL_MOUSEBUTTONDOWN:
                if (ev.button.button != SDL_BUTTON_LEFT) break;
                { int i = at(ev.button.x, ev.button.y); if (i < 0) word = -1; else if (!press(items[i])) { store(); return 0; } }
                keys_on = 0; draw(); hover = at(ev.button.x, ev.button.y); again = 1;
                break;
        } while (SDL_PollEvent(&ev));
        if (toast_end && SDL_GetTicks() >= toast_end) { toast_end = 0; again = 1; }
        if (again) draw();
    }
}
