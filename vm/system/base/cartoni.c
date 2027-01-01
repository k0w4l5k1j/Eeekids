/* Cartoni animati: small films, drawn one sheet at a time or made by moving a character.
   A sheet is a see-through layer (colours already times alpha) on a background that all sheets share.
   A film is saved as an animated PNG: browsers and phones play it, everything else shows its cover.
   The sheets themselves are kept at the end of the file (mark EEEFILM1); cartoni-gif.c reads them too, so change the two together. */
#include "kit.h"
#include "comune.h"
#include "premi.h"
#include "immagini.h"

#define CX 120
#define CY 64
#define CW 560
#define CH 328
#define NPIX (CW * CH)
#define TW 84
#define TH 49
#define MAXF 60
#define HIST 24
#define KEEP 170                                /* sheets kept in memory for "Annulla", 0.7 MB each */
#define PER 8
#define MARK "EEEFILM1"
#define FULL "Non riesco a salvare: forse il disco è pieno"

enum { PENNELLO, PASTELLO, GOMMA, SECCHIELLO, LINEA, FORME, SPOSTA, PERSONAGGI, SCRITTA, SFONDO, NTOOL };
enum { B_ESCI, B_ANNULLA, B_RIFAI, B_NUOVO, B_APRI, B_SALVA, B_INDIETRO, B_PRIMA, B_DOPO, NBTN };
enum { I_COPIA, I_VUOTO, I_CESTINO, I_VELINA0, I_VELINA1, I_GIRA, I_PLAY, I_PAUSA, I_REC, I_STOP, NICON };
enum { DRAW, PICK_SHAPE, PICK_HERO, WRITE, BACK, OPEN, CINEMA };
enum { K_NONE, K_BTN, K_TOOL, K_SIZE, K_COLOR, K_SHAPE, K_HERO, K_TAB, K_STYLE, K_PUT, K_BACK, K_WORK, K_FRAME, K_ACT, K_REC, K_FLIP, K_PLAY, K_SPEED, K_PAUSE, K_DEMO, K_MINE, K_OWN };

typedef struct { SDL_Rect r; int kind, arg; } Item;

static const char *TOOL[NTOOL] = {"t_pennello", "t_pastello", "t_gomma", "t_secchiello", "t_linea", "t_forme", "cartoni_t_sposta", "cartoni_t_personaggi", "cartoni_t_scritta", "cartoni_t_sfondo"};
static const char *TNAME[NTOOL] = {"Pennello", "Pastello", "Gomma", "Secchiello", "Linea", "Forme", "Sposta", "Personaggi", "Scritte", "Sfondo"};
static const char *BTN[NBTN] = {"b_esci", "b_annulla", "b_rifai", "b_nuovo", "b_apri", "b_salva", "b_indietro", "b_prima", "b_dopo"};
static const char *ICON[NICON] = {"i_copia", "i_vuoto", "i_cestino", "i_velina0", "i_velina1", "i_gira", "i_play", "i_pausa", "i_rec", "i_stop"};
static const char *AHINT[4] = {"Foglio uguale", "Foglio vuoto", "Togli il foglio", "Foglio di prima"};
static const char *SHAPE[5] = {"rett", "ovale", "triangolo", "stella", "cuore"};
#define NBACK 8
static const char *BACKS[NBACK] = {"bianco", "prato", "citta", "mare", "neve", "castello", "spazio", "palco"};
static const char *BNAME[NBACK] = {"Foglio bianco", "Prato", "Città", "Fondo del mare", "Montagna", "Castello", "Spazio", "Teatro"};
#define MAXPOSE 8
#define NHERO 25
#define TAB 14
static const struct { const char *name; int poses, side, size; } HERO[NHERO] = {        /* side: 1 when it has to look where it goes */
    {"bambino", 4, 1, 120}, {"bambina", 4, 1, 120}, {"cane", 4, 1, 96}, {"dino", 4, 1, 140}, {"uccello", 4, 1, 90}, {"pesce", 2, 1, 90}, {"farfalla", 2, 0, 70},
    {"robot", 2, 0, 120}, {"fantasma", 2, 0, 110}, {"ufo", 2, 0, 120}, {"razzo", 2, 0, 130}, {"auto", 2, 1, 130}, {"palla", 8, 0, 60}, {"botto", 4, 0, 120},
    {"stella", 0, 0, 80}, {"cuore", 0, 0, 80}, {"faccina", 0, 0, 80}, {"sole", 0, 0, 100}, {"nuvola", 0, 0, 110}, {"fiore", 0, 0, 80}, {"albero", 0, 0, 130},
    {"gatto", 0, 0, 90}, {"pianeta", 0, 0, 90}, {"casa", 0, 0, 130}, {"corona", 0, 0, 60}};
#define NCOL 14
static const Uint32 COL[NCOL] = {0x1d1d2b, 0xffffff, 0x8a5a2b, 0x9aa0b4, 0xe23c36, 0xff7a3d, 0xffc52b, 0x34b257, 0x6fd3ff, 0x2f6df4, 0x8b5cf0, 0xff8fd0, 0xf6c9a4, 0x12b8a6};
static const double RAD[3] = {2, 5, 13};
static const int FPS[3] = {4, 8, 12};
static const char *SPEED[3] = {"Lento", "Normale", "Veloce"};

/* ---------------------------------------------------------------- the film */
typedef struct { int refs, tback, pback; SDL_Surface *s, *thumb; Uint8 *png; size_t plen; Immagini im; } Frame;       /* a finished sheet never changes; im: its pictures that can still be moved */
typedef struct { Frame *f[MAXF], *own; int n, cur, back; } Film;        /* own: the picture behind, when it is a work of the child; back is then NBACK or more, another number for each */
static Film F, hist[HIST];                      /* the film now, and its earlier versions */
static int low, now, high, nsheets;
static SDL_Surface *paper, *under, *backs, *view;       /* the sheet being changed, the sheet before the change, the background, sheet + background */
static SDL_Surface *above, *clean;              /* what lies on top of the chosen picture; the pictures of the sheet without any drawing (for the rubber), or NULL */
static Immagini imm;                            /* the pictures of this sheet */

typedef struct { SDL_Surface *lev[4]; } Pic;    /* a picture in full size, 1/2, 1/4 and 1/8 */
/* the thing that can still be moved: a character, a stamp, some words, a cut out piece, or a picture that was brought in.
   f: it is a picture, number im of the sheet, which can be chosen again later; ground: it is the background */
static struct Thing { Foto *f; int im, ground, on, poses, pose, flip, side, w, h; double x, y, k, turn; Pic p[MAXPOSE]; } it;

static SDL_Surface *tools[NTOOL], *shapes[5][2], *btn[NBTN][2], *icon[NICON], *tile, *tile_h, *tile_on, *card, *card_f, *bg_plain, *minis[NBACK], *heroes[NHERO], *thumbs[PER], *sign;
static TTF_Font *f44;
static Item items[80];
static int nitems, hover = -1;
static Uint8 mask[NPIX], grain[128 * 128];
static int mode = BACK, tool, size = 1, shape = 3, filled = 1, tab, page, velina = 1, fps = 1, started, picking_new = 1, demo;
static int down, moved, rec, playing, shown;
static enum { D_NONE, D_PAINT, D_STRETCH, D_BOX, D_MOVE, D_REC } drag_is;
static Uint32 color = 0x1d1d2b, changed_at, next_at;
static double lx, ly, sx, sy, ox, oy;
static SDL_Rect last, dirty;
static int edited, saved = 1, drafted, thrown;  /* saved: in "I miei lavori"; drafted: in the hidden draft; thrown: the child said "Non salvare" but can still come back */
static char name[256], words[64];
static int balloon, times, only_play;

static Uint32 *row(SDL_Surface *s, int y) { return (Uint32 *)((Uint8 *)s->pixels + y * s->pitch); }
static SDL_Rect clip(SDL_Rect r)
{
    int x0 = SDL_max(0, r.x), y0 = SDL_max(0, r.y), x1 = SDL_min(CW, r.x + r.w), y1 = SDL_min(CH, r.y + r.h);
    return (SDL_Rect){x0, y0, SDL_max(0, x1 - x0), SDL_max(0, y1 - y0)};
}
static const SDL_Rect ALL = {0, 0, CW, CH};
static void touch(SDL_Rect r)
{
    r = clip(r);
    if (r.w && r.h) { if (dirty.w) SDL_UnionRect(&dirty, &r, &dirty); else dirty = r; }
}
static SDL_Surface *layer(int w, int h)
{
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!s) { fprintf(stderr, "no memory\n"); exit(1); }
    SDL_SetSurfaceBlendMode(s, SDL_BLENDMODE_NONE);
    SDL_FillRect(s, NULL, 0);
    return s;
}
static void copy(SDL_Surface *from, SDL_Surface *to) { memcpy(to->pixels, from->pixels, (size_t)from->pitch * CH); }

/* all four parts of the pixel: a = 0 gives b, a = 255 gives t */
static Uint32 mix4(Uint32 b, Uint32 t, unsigned a)
{
    a += a >> 7;
    return (((t & 0xff00ff) * a + (b & 0xff00ff) * (256 - a)) >> 8 & 0xff00ff) | (((t >> 8 & 0xff00ff) * a + (b >> 8 & 0xff00ff) * (256 - a)) & 0xff00ff00);
}
/* t (times its alpha) on top of b */
static Uint32 over(Uint32 b, Uint32 t)
{
    unsigned a = t >> 24, r = 256 - a - (a >> 7);
    if (a == 255) return t;
    if (!t) return b;
    return t + (((b & 0xff00ff) * r >> 8 & 0xff00ff) | ((b >> 8 & 0xff00ff) * r & 0xff00ff00));
}

static void drop(Frame *f)
{
    if (!f || --f->refs) return;
    SDL_FreeSurface(f->s); SDL_FreeSurface(f->thumb); SDL_free(f->png); imm_vuota(&f->im); free(f);
    nsheets--;
}
static Frame *frame_of(SDL_Surface *s)          /* a new sheet with this drawing */
{
    Frame *f = calloc(1, sizeof *f);
    if (!f) { fprintf(stderr, "no memory\n"); exit(1); }
    f->refs = 1; f->s = layer(CW, CH); f->tback = f->pback = -1;
    if (s) copy(s, f->s);
    if (s && s == paper) imm_prendi(&f->im, &imm);
    nsheets++;
    return f;
}
static void put_frame(int i, Frame *f) { if (i < F.n) drop(F.f[i]); else F.n = i + 1; F.f[i] = f; }
static void take(Film *to, const Film *from) { *to = *from; if (to->own) to->own->refs++; for (int i = 0; i < to->n; i++) to->f[i]->refs++; }
static void give_up(Film *a) { for (int i = 0; i < a->n; i++) drop(a->f[i]); a->n = 0; drop(a->own); a->own = NULL; }

static void changed(void) { edited = 1; saved = 0; drafted = 0; changed_at = SDL_GetTicks(); }
static void push(void)                          /* after every finished change of the film */
{
    while (high > now) give_up(&hist[high-- % HIST]);
    now = ++high;
    if (high - low >= HIST) give_up(&hist[low++ % HIST]);
    take(&hist[now % HIST], &F);
    while (nsheets > KEEP && low < now) give_up(&hist[low++ % HIST]);
    changed();
}
static void remember(void);
static void remember_same(void)                 /* wheel and arrows: many small changes are one step */
{
    static int at = -1;
    static Uint32 when;
    int one = at == now && now == high && now > low && !SDL_TICKS_PASSED(SDL_GetTicks(), when + 900);
    remember();
    if (one) {                                  /* the step before this one is no longer needed */
        give_up(&hist[(now - 1) % HIST]);
        hist[(now - 1) % HIST] = hist[now % HIST];
        memset(&hist[now % HIST], 0, sizeof *hist);
        high = --now;
    }
    at = now; when = SDL_GetTicks();
}

static void load_back(int b)
{
    char s[60];
    if (backs) SDL_FreeSurface(backs);
    if (b >= NBACK) { backs = layer(CW, CH); copy(F.own->s, backs); }
    else {
        snprintf(s, sizeof s, "cartoni_f_%s", BACKS[b]);
        backs = pic(s);
        drop(F.own); F.own = NULL;
    }
    F.back = b;
}
static void own_back(Frame *f)                  /* a picture of the child as background; the sheet f is ours from now on */
{
    static int id = NBACK;
    drop(F.own); F.own = f;
    load_back(id++);
}
static void go(int i)                           /* shows another sheet */
{
    F.cur = SDL_clamp(i, 0, F.n - 1);
    copy(F.f[F.cur]->s, paper); imm_prendi(&imm, &F.f[F.cur]->im);
    it.on = 0; rec = 0;
}
static void undo_step(int d)
{
    if (down || now + d < low || now + d > high) return;
    int where = hist[SDL_max(now, now + d) % HIST].cur, b = F.back;
    now += d;
    give_up(&F);
    take(&F, &hist[now % HIST]);
    if (F.back != b) load_back(F.back);
    go(where);
    changed();
}
static void blank(int b)
{
    for (int i = 0; i < HIST; i++) give_up(&hist[i]);
    give_up(&F);
    load_back(b);
    put_frame(0, frame_of(NULL));
    low = now = high = 0;
    take(&hist[0], &F);
    go(0);
    *name = 0; edited = 0; saved = 1; thrown = 0; started = 1;
}

/* background + sheet, w pixels from x of line y */
static void compose_row(Uint32 *o, SDL_Surface *s, int x, int y, int w)
{
    Uint32 *b = row(backs, y) + x, *t = row(s, y) + x;
    for (int i = 0; i < w; i++) o[i] = over(b[i], t[i]);
}

/* ---------------------------------------------------------------- saving */
typedef struct { Uint8 *p; size_t n, max; int bad; } Buf;
static void add_bytes(Buf *b, const void *d, size_t n)
{
    if (b->bad) return;
    if (b->n + n > b->max) {
        size_t m = (b->n + n) * 3 / 2 + 4096;
        Uint8 *q = realloc(b->p, m);
        if (!q) { b->bad = 1; return; }
        b->p = q; b->max = m;
    }
    memcpy(b->p + b->n, d, n); b->n += n;
}
static void be32(Uint8 *p, Uint32 v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }
static Uint32 rd32(const Uint8 *p) { return (Uint32)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
static Uint32 crc(Uint32 c, const Uint8 *p, size_t n)
{
    static Uint32 t[256];
    if (!t[1]) for (Uint32 i = 0; i < 256; i++) { Uint32 v = i; for (int k = 0; k < 8; k++) v = v & 1 ? 0xedb88320u ^ v >> 1 : v >> 1; t[i] = v; }
    while (n--) c = t[(c ^ *p++) & 255] ^ c >> 8;
    return c;
}
/* one PNG chunk; seq >= 0 puts a frame number before the data */
static void chunk(Buf *b, const char *type, long seq, const Uint8 *d, size_t n)
{
    Uint8 h[12], e[4];
    size_t k = seq >= 0 ? 12 : 8;
    be32(h, (Uint32)(n + k - 8)); memcpy(h + 4, type, 4); be32(h + 8, (Uint32)seq);
    Uint32 c = crc(0xffffffffu, h + 4, k - 4);
    if (n) c = crc(c, d, n);
    be32(e, ~c);
    add_bytes(b, h, k); if (n) add_bytes(b, d, n); add_bytes(b, e, 4);
}
/* a 24-bit picture as a whole PNG file in memory */
static Uint8 *png_of(SDL_Surface *s, size_t *len)
{
    static Uint8 *room;
    size_t max = CW * CH * 3 + 65536;
    if (!room && !(room = malloc(max))) return NULL;
    SDL_RWops *w = SDL_RWFromMem(room, (int)max);
    if (!w) return NULL;
    int ok = !IMG_SavePNG_RW(s, w, 0);
    *len = (size_t)SDL_RWtell(w);
    SDL_RWclose(w);
    Uint8 *p = ok ? SDL_malloc(*len) : NULL;
    if (p) memcpy(p, room, *len);
    return p;
}
static SDL_Surface *flat;                       /* 24 bits: every picture of the file must be of one kind */
static void flatten(SDL_Surface *s, int with_sign)
{
    static Uint32 line[CW];
    if (!flat) flat = SDL_CreateRGBSurfaceWithFormat(0, CW, CH, 24, SDL_PIXELFORMAT_RGB24);
    for (int y = 0; flat && y < CH; y++) {
        Uint8 *o = (Uint8 *)flat->pixels + y * flat->pitch;
        compose_row(line, s, 0, y, CW);
        for (int x = 0; x < CW; x++, o += 3) { o[0] = line[x] >> 16; o[1] = line[x] >> 8; o[2] = line[x]; }
    }
    if (flat && with_sign) SDL_BlitSurface(sign, NULL, flat, &(SDL_Rect){14, CH - 134, 0, 0});
}
/* packs one more sheet for the browsers; returns 0 when all are ready. Done while nobody is drawing. */
static int pack_one(void)
{
    if (F.n < 2) return 0;
    for (int i = 0; i < F.n; i++) {
        Frame *f = F.f[i];
        if (f->pback == F.back) continue;
        Uint32 t = SDL_GetTicks();
        SDL_free(f->png); f->png = NULL; f->plen = 0;
        flatten(f->s, 0);
        if (flat) f->png = png_of(flat, &f->plen);
        f->pback = F.back;
        if (times) { printf("packed sheet %d in %u ms, %zu bytes\n", i, SDL_GetTicks() - t, f->plen); fflush(stdout); }
        return 1;
    }
    return 0;
}

/* the sheets for ourselves: runs of "as in the sheet before", "all one colour" and "as written" */
static void pack_runs(Buf *b, const Uint32 *p, const Uint32 *prev)
{
    int i = 0;
    while (i < NPIX) {
        int n = 0, kind;
        while (prev && i + n < NPIX && p[i + n] == prev[i + n]) n++;
        if (n >= 4 || (n && i + n == NPIX)) kind = 0;
        else {
            for (n = 1; i + n < NPIX && p[i + n] == p[i]; n++) { }
            kind = 1;
            if (n < 3) {
                kind = 2;
                for (n = 1; i + n < NPIX && !(i + n + 3 < NPIX && p[i + n] == p[i + n + 1] && p[i + n] == p[i + n + 2]) &&
                    !(prev && i + n + 3 < NPIX && p[i + n] == prev[i + n] && p[i + n + 1] == prev[i + n + 1] && p[i + n + 2] == prev[i + n + 2] && p[i + n + 3] == prev[i + n + 3]); n++) { }
            }
        }
        Uint32 h = (Uint32)n << 2 | kind;
        add_bytes(b, &h, 4);
        if (kind) add_bytes(b, p + i, kind == 1 ? 4 : (size_t)n * 4);
        i += n;
    }
}
static int unpack_runs(const Uint8 *d, size_t len, size_t *at, Uint32 *p, const Uint32 *prev)
{
    int i = 0;
    while (i < NPIX) {
        Uint32 h, c;
        if (*at + 4 > len) return 0;
        memcpy(&h, d + *at, 4); *at += 4;
        Uint32 n = h >> 2, kind = h & 3;
        if (!n || n > (Uint32)(NPIX - i) || kind > 2 || (!kind && !prev)) return 0;
        size_t need = !kind ? 0 : kind == 1 ? 4 : (size_t)n * 4;
        if (*at + need > len) return 0;
        if (!kind) memcpy(p + i, prev + i, n * 4);
        else if (kind == 2) memcpy(p + i, d + *at, need);
        else { memcpy(&c, d + *at, 4); for (Uint32 k = 0; k < n; k++) p[i + k] = c; }
        *at += need; i += (int)n;
    }
    return 1;
}
typedef struct { Uint32 version, w, h, n, cur, back, fps, len; } Head;

static int is_empty(void) { if (F.n > 1) return 0; for (int k = 0; F.n && k < NPIX; k++) if (((Uint32 *)F.f[0]->s->pixels)[k]) return 0; return 1; }

static int write_film(const char *to)           /* into workdir; returns 0 when it could not be saved */
{
    Buf b = {0};
    Uint32 t = SDL_GetTicks();
    int all = F.n > 1, first = 0;
    for (int i = 0; i < F.n; i++) if (!F.f[i]->png || F.f[i]->pback != F.back) all = 0;
    for (int i = 0; i < F.n && !first; i++) for (int k = 0; k < NPIX; k += 7) if (((Uint32 *)F.f[i]->s->pixels)[k]) { first = i + 1; break; }     /* the cover is the first sheet with something on it */
    flatten(F.f[SDL_max(0, first - 1)]->s, F.n > 1);
    size_t len = 0;
    Uint8 *cover = flat ? png_of(flat, &len) : NULL;
    if (!cover) return 0;
    if (all) {
        long seq = 0;
        Uint8 a[26] = {0};
        size_t at = 8;
        add_bytes(&b, cover, 8);
        while (at + 12 <= len) {
            size_t n = rd32(cover + at) + 12;
            if (at + n > len) break;
            if (!memcmp(cover + at + 4, "IEND", 4)) break;
            add_bytes(&b, cover + at, n);
            if (!memcmp(cover + at + 4, "IHDR", 4)) { be32(a, (Uint32)F.n); be32(a + 4, 0); chunk(&b, "acTL", -1, a, 8); }
            at += n;
        }
        for (int i = 0; i < F.n; i++) {
            Frame *f = F.f[i];
            memset(a, 0, sizeof a);
            be32(a, CW); be32(a + 4, CH); a[17] = 1; a[19] = (Uint8)FPS[fps];               /* shown for 1/fps of a second */
            chunk(&b, "fcTL", seq++, a, 22);
            for (at = 8; at + 12 <= f->plen; ) {
                size_t n = rd32(f->png + at);
                if (at + n + 12 > f->plen) break;
                if (!memcmp(f->png + at + 4, "IDAT", 4)) chunk(&b, "fdAT", seq++, f->png + at + 8, n);
                at += n + 12;
            }
        }
        chunk(&b, "IEND", -1, NULL, 0);
    } else add_bytes(&b, cover, len);
    SDL_free(cover);
    size_t start = b.n;
    for (int i = 0; i < F.n; i++) pack_runs(&b, F.f[i]->s->pixels, i ? F.f[i - 1]->s->pixels : NULL);
    if (F.own) pack_runs(&b, F.own->s->pixels, NULL);
    Immagini *l[MAXF + 1];                      /* after them the pictures that can still be moved; who doesn't know them stops before */
    SDL_Surface *sh[MAXF + 1];
    int nl = 0, any = 0;
    for (int i = 0; i < F.n; i++) { l[nl] = &F.f[i]->im; sh[nl++] = F.f[i]->s; any += F.f[i]->im.n; }
    if (F.own) { l[nl] = &F.own->im; sh[nl++] = F.own->s; any += F.own->im.n; }
    if (any) { ImmBuf e = {0}; imm_scrivi(&e, l, sh, nl); if (!e.bad) add_bytes(&b, e.p, e.n); free(e.p); }
    Head h = {1, CW, CH, (Uint32)F.n, (Uint32)F.cur, (Uint32)SDL_min(F.back, NBACK), (Uint32)fps, (Uint32)(b.n - start)};
    add_bytes(&b, &h, sizeof h);
    add_bytes(&b, MARK, 8);

    char tmp[1024], p[1024];
    mkdir(workdir, 0755);
    snprintf(tmp, sizeof tmp, "%s/.salvo.tmp", workdir);
    snprintf(p, sizeof p, "%s/%s", workdir, to);
    int fd = b.bad ? -1 : open(tmp, O_WRONLY | O_CREAT | O_TRUNC, 0644), ok = fd >= 0;
    for (size_t at = 0; ok && at < b.n; ) { ssize_t n = write(fd, b.p + at, b.n - at); if (n <= 0) ok = 0; else at += (size_t)n; }
    if (fd >= 0) { ok = !fsync(fd) && ok; ok = !close(fd) && ok; }
    ok = ok && !rename(tmp, p);
    if (!ok) { fprintf(stderr, "saving %s failed\n", p); unlink(tmp); changed_at = SDL_GetTicks() + 20000; }
    else if ((fd = open(workdir, O_RDONLY)) >= 0) { fsync(fd); close(fd); }
    printf("saved %d sheets, %zu bytes%s, in %u ms\n", F.n, b.n, all ? ", animated" : "", SDL_GetTicks() - t);
    fflush(stdout);
    free(b.p);
    return ok;
}
static int save(void)                           /* into "I miei lavori" */
{
    if (saved || !edited) return 1;
    if (!*name) free_name(name, sizeof name, "Cartone", "png");
    if (!write_film(name)) return 0;
    fatto("cartoni"); bozza_via(); saved = 1;
    return 1;
}
static int draft(void)                          /* into the hidden draft, for a power cut or the end of the time */
{
    const char *n = *name ? name : "-nuovo.png";
    if (saved || !edited || drafted || is_empty()) return 1;
    bozza_dentro();
    int ok = write_film(n);
    bozza_fuori();
    if (ok) { bozza_pulisci(n); drafted = 1; }
    return ok;
}
static int is_film(const char *n) { return is_picture(n) && work_data(n, NULL, 0, MARK); }

static int open_work(const char *n)
{
    char p[1024];
    Head h;
    Film g = {.n = 0};
    size_t at = 0;
    snprintf(p, sizeof p, "%s/%s", workdir, n);
    int ok = work_data(n, &h, sizeof h, MARK) && h.version == 1 && h.w == CW && h.h == CH && h.n >= 1 && h.n <= MAXF && h.back <= NBACK && h.len < 100u << 20;
    FILE *f = ok ? fopen(p, "rb") : NULL;
    Uint8 *d = f ? malloc(h.len + 1) : NULL;
    ok = d && !fseek(f, -8 - (long)sizeof h - (long)h.len, SEEK_END) && fread(d, 1, h.len, f) == h.len;
    if (f) fclose(f);
    for (Uint32 i = 0; ok && i < h.n; i++) {
        g.f[i] = frame_of(NULL); g.n = (int)i + 1;
        ok = unpack_runs(d, h.len, &at, g.f[i]->s->pixels, i ? g.f[i - 1]->s->pixels : NULL);
    }
    if (ok && h.back == NBACK) { g.own = frame_of(NULL); ok = unpack_runs(d, h.len, &at, g.own->s->pixels, NULL); }
    if (ok && at < h.len) {
        Immagini *l[MAXF + 1];
        SDL_Surface *sh[MAXF + 1];
        int nl = 0;
        for (; nl < g.n; nl++) { l[nl] = &g.f[nl]->im; sh[nl] = g.f[nl]->s; }
        if (g.own) { l[nl] = &g.own->im; sh[nl++] = g.own->s; }
        imm_leggi(d + at, h.len - at, l, sh, nl, g.own ? nl - 1 : -1);          /* damaged: the pictures are part of the drawing */
    }
    free(d);
    if (!ok) { give_up(&g); say("Non riesco ad aprire questo film"); return 0; }
    blank(h.back < NBACK ? (int)h.back : 0);
    give_up(&F); give_up(&hist[0]);
    Frame *own = g.own;
    g.own = NULL; g.back = (int)h.back;
    F = g;
    if (own) own_back(own);
    fps = SDL_clamp((int)h.fps, 0, 2);
    take(&hist[0], &F);
    go(SDL_clamp((int)h.cur, 0, F.n - 1));
    snprintf(name, sizeof name, "%s", n);
    mode = DRAW; toast_end = 0;
    return 1;
}

/* ---------------------------------------------------------------- drawing on the sheet */
static Uint32 ink(void) { return tool == GOMMA ? 0 : 0xff000000 | color; }
static double brush(void) { return tool == GOMMA ? RAD[size] * 1.5 + 3 : tool == PASTELLO ? RAD[size] + 2 : RAD[size]; }

/* one short piece of a thick round line; the mask keeps a stroke even where it crosses itself */
static void piece(double ax, double ay, double bx, double by, double r, Uint32 c, int rough)
{
    SDL_Rect q = clip((SDL_Rect){(int)floor(SDL_min(ax, bx) - r - 1), (int)floor(SDL_min(ay, by) - r - 1), (int)(fabs(ax - bx) + 2 * r + 4), (int)(fabs(ay - by) + 2 * r + 4)});
    float dx = (float)(bx - ax), dy = (float)(by - ay), l2 = dx * dx + dy * dy, il = l2 > 0 ? 1 / l2 : 0;
    float ro = (float)(r + .5), ri = (float)SDL_max(0.0, r - .5), ro2 = ro * ro, ri2 = r > .5 ? ri * ri : -1;
    for (int y = q.y; y < q.y + q.h; y++) {
        Uint8 *m = mask + y * CW;
        Uint32 *o = row(paper, y), *u = row(under, y), *p = tool == GOMMA && clean ? row(clean, y) : NULL;     /* the rubber leaves the pictures */
        for (int x = q.x; x < q.x + q.w; x++) {
            float px = (float)(x + .5 - ax), py = (float)(y + .5 - ay), t = (px * dx + py * dy) * il;
            t = t < 0 ? 0 : t > 1 ? 1 : t;
            px -= t * dx; py -= t * dy;
            float d = px * px + py * py;
            if (d >= ro2) continue;
            int a = d <= ri2 ? 255 : (int)((ro - sqrtf(d)) * 255);
            if (a > 255) a = 255;
            if (rough) a = a * grain[(y & 127) << 7 | (x & 127)] >> 8;
            if (a > m[x]) { m[x] = (Uint8)a; o[x] = mix4(u[x], p ? p[x] : c, (unsigned)a); }
        }
    }
    touch(q);
}
static void line(double ax, double ay, double bx, double by, double r)
{
    int n = 1 + (int)(hypot(bx - ax, by - ay) / 14);
    for (int i = 0; i < n; i++) piece(ax + (bx - ax) * i / n, ay + (by - ay) * i / n, ax + (bx - ax) * (i + 1) / n, ay + (by - ay) * (i + 1) / n, r, ink(), tool == PASTELLO);
}
static int points(double x, double y, double (*p)[2])           /* the outline of a shape inside the box from (sx,sy) to (x,y) */
{
    double x0 = SDL_min(sx, x), y0 = SDL_min(sy, y), w = fabs(x - sx), h = fabs(y - sy);
    int n = 0;
    if (shape == 0) { double q[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}}; memcpy(p, q, sizeof q); n = 4; }
    else if (shape == 1) for (; n < 72; n++) { p[n][0] = .5 + .5 * cos(n * M_PI / 36); p[n][1] = .5 + .5 * sin(n * M_PI / 36); }
    else if (shape == 2) { double q[3][2] = {{.5, 0}, {1, 1}, {0, 1}}; memcpy(p, q, sizeof q); n = 3; }
    else if (shape == 3) for (; n < 10; n++) {
        double r = n % 2 ? .21 : .5, a = n * M_PI / 5 - M_PI / 2;
        p[n][0] = .5 + r * cos(a) / .951; p[n][1] = (.5 + r * sin(a)) / .9045;
    }
    else for (; n < 60; n++) {
        double t = n * M_PI / 30, s = sin(t);
        p[n][0] = .5 + s * s * s / 2;
        p[n][1] = (11.93 - (13 * cos(t) - 5 * cos(2 * t) - 2 * cos(3 * t) - cos(4 * t))) / 28.93;
    }
    for (int i = 0; i < n; i++) { p[i][0] = x0 + p[i][0] * w; p[i][1] = y0 + p[i][1] * h; }
    return n;
}
static int upwards(const void *a, const void *b) { double d = *(const double *)a - *(const double *)b; return d > 0 ? 1 : d < 0 ? -1 : 0; }
static void restore(SDL_Rect r)
{
    r = clip(r);
    for (int y = r.y; y < r.y + r.h; y++) { memcpy(row(paper, y) + r.x, row(under, y) + r.x, r.w * 4); memset(mask + y * CW + r.x, 0, r.w); }
    touch(r);
}
static void stretch(double x, double y)         /* the line or shape from the first point to (x,y), in place of the last try */
{
    double p[80][2], r = tool == FORME && filled ? .7 : RAD[size];
    int n = 2, m = (int)r + 3;
    restore(last);
    if (tool == LINEA) { p[0][0] = sx; p[0][1] = sy; p[1][0] = x; p[1][1] = y; }
    else n = points(x, y, p);
    for (int i = 0; i < (tool == LINEA ? 1 : n); i++) line(p[i][0], p[i][1], p[(i + 1) % n][0], p[(i + 1) % n][1], r);
    if (tool == FORME && filled) for (int v = 0; v < CH; v++) {
        double c[16];
        int k = 0;
        for (int i = 0; i < n && k < 16; i++) {
            double *a = p[i], *b = p[(i + 1) % n], q = v + .5;
            if ((a[1] <= q) != (b[1] <= q)) c[k++] = a[0] + (q - a[1]) * (b[0] - a[0]) / (b[1] - a[1]);
        }
        qsort(c, k, sizeof *c, upwards);
        for (int i = 0; i + 1 < k; i += 2) for (int u = SDL_max(0, (int)ceil(c[i] - .5)); u + .5 <= c[i + 1] && u < CW; u++) { mask[v * CW + u] = 255; row(paper, v)[u] = ink(); }
    }
    last = (SDL_Rect){(int)SDL_min(sx, x) - m, (int)SDL_min(sy, y) - m, (int)fabs(x - sx) + 2 * m + 2, (int)fabs(y - sy) + 2 * m + 2};
    touch(last);
}

static int apart(Uint32 a, Uint32 b)
{
    int m = 0;
    for (int i = 0; i < 32; i += 8) m = SDL_max(m, abs((int)(a >> i & 255) - (int)(b >> i & 255)));
    return m;
}
static int stack[NPIX];
static int fill(int x, int y)                   /* returns 1 when something changed */
{
    Uint32 old = row(paper, y)[x], c = 0xff000000 | color;
    int n = 0, empty = old >> 24 < 40;
    if (old == c) return 0;
    copy(paper, under);
    memset(mask, 0, sizeof mask);
    #define TRY(i) if (!mask[i] && apart(row(under, (i) / CW)[(i) % CW], old) <= 40) { mask[i] = 1; stack[n++] = i; }
    TRY(y * CW + x)
    while (n) {
        int i = stack[--n], u = i % CW, v = i / CW;
        row(paper, v)[u] = empty ? over(c, row(under, v)[u]) : c;
        if (u) TRY(i - 1)
        if (u < CW - 1) TRY(i + 1)
        if (v) TRY(i - CW)
        if (v < CH - 1) TRY(i + CW)
    }
    /* the soft edge of a line keeps its softness, with the new colour below it */
    static const int D[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for (int v = 0; v < CH; v++) for (int u = 0; u < CW; u++) if (mask[v * CW + u] == 1) for (int d = 0; d < 4; d++) {
        int a = u + D[d][0], b = v + D[d][1], q = a + D[d][0], e = b + D[d][1];
        if (a < 0 || b < 0 || a >= CW || b >= CH || mask[b * CW + a]) continue;
        Uint32 edge = row(under, b)[a], solid = q < 0 || e < 0 || q >= CW || e >= CH ? edge : row(under, e)[q];
        if (empty) row(paper, b)[a] = over(c, edge);
        else {
            int all = apart(solid, old), part = apart(solid, edge);
            if (all < 24 || part >= all) continue;
            row(paper, b)[a] = mix4(solid, c, (unsigned)(part * 255 / all));
        }
        mask[b * CW + a] = 2;
    }
    touch(ALL);
    return 1;
}

/* ---------------------------------------------------------------- the thing that can be moved */
static void free_pics(void) { foto_lascia(it.f); it.f = NULL; for (int i = 0; i < MAXPOSE; i++) for (int l = 0; l < 4; l++) { SDL_FreeSurface(it.p[i].lev[l]); it.p[i].lev[l] = NULL; } }
static void times_alpha(SDL_Surface *s)
{
    for (int y = 0; y < s->h; y++) for (int x = 0; x < s->w; x++) {
        Uint32 *c = row(s, y) + x, a = *c >> 24;
        *c = a << 24 | (*c >> 16 & 255) * a / 255 << 16 | (*c >> 8 & 255) * a / 255 << 8 | (*c & 255) * a / 255;
    }
}
static void add_pose(int i, SDL_Surface *b)     /* b: normal colours, with an empty border; is freed */
{
    it.p[i].lev[0] = b;
    for (int l = 1; l < 4; l++) it.p[i].lev[l] = smaller(b, SDL_max(2, b->w >> l), SDL_max(2, b->h >> l));
    for (int l = 0; l < 4; l++) if (it.p[i].lev[l]) times_alpha(it.p[i].lev[l]);
    it.w = b->w; it.h = b->h;
}
static void stamp(void)                         /* draws it on the sheet */
{
    int l = 0;
    if (it.f) { imm_stampa(paper, &(Immagine){.f = it.f, .x = it.x, .y = it.y, .k = it.k, .turn = it.turn, .flip = it.flip}, ALL); return; }    /* to the very same points as in the list */
    while (l < 3 && it.p[it.pose].lev[l + 1] && it.p[it.pose].lev[l + 1]->w >= it.w * it.k) l++;
    SDL_Surface *s = it.p[it.pose].lev[l];
    double ku = s->w / (it.w * it.k), kv = s->h / (it.h * it.k), c = cos(it.turn), z = sin(it.turn), g = it.flip ? -1 : 1;
    double hx = (it.w * fabs(c) + it.h * fabs(z)) * it.k / 2 + 1, hy = (it.w * fabs(z) + it.h * fabs(c)) * it.k / 2 + 1;
    SDL_Rect q = clip((SDL_Rect){(int)floor(it.x - hx), (int)floor(it.y - hy), (int)(2 * hx) + 2, (int)(2 * hy) + 2});
    int du = (int)lround(c * ku * g * 65536), dv = (int)lround(-z * kv * 65536);
    for (int y = q.y; y < q.y + q.h; y++) {
        Uint32 *o = row(paper, y);
        double px = q.x + .5 - it.x, py = y + .5 - it.y;
        int u = (int)lround(((px * c + py * z) * ku * g + s->w / 2. - .5) * 65536), v = (int)lround(((py * c - px * z) * kv + s->h / 2. - .5) * 65536);
        for (int x = q.x; x < q.x + q.w; x++, u += du, v += dv) {
            int a = u >> 16, b = v >> 16;
            if (a < 0 || b < 0 || a >= s->w - 1 || b >= s->h - 1) continue;         /* the pictures have an empty border */
            unsigned f = (u >> 8) & 255, e = (v >> 8) & 255, w[4] = {(256 - f) * (256 - e) >> 8, f * (256 - e) >> 8, (256 - f) * e >> 8, f * e >> 8};
            Uint32 *t = row(s, b) + a, *t2 = row(s, b + 1) + a, p[4] = {t[0], t[1], t2[0], t2[1]}, rb = 0, ag = 0;
            if (!(p[0] | p[1] | p[2] | p[3])) continue;
            if (w[0] == 256) { o[x] = over(o[x], p[0]); continue; }
            for (int i = 0; i < 4; i++) { rb += (p[i] & 0xff00ff) * w[i] >> 8 & 0xff00ff; ag += (p[i] >> 8 & 0xff00ff) * w[i] >> 8 & 0xff00ff; }
            o[x] = over(o[x], rb | ag << 8);
        }
    }
}
static const SDL_Rect AREA = {CX, CY, CW, CH};
static Riquadro quad(void) { return (Riquadro){CX + it.x, CY + it.y, (it.w - 4) * it.k / 2, (it.h - 4) * it.k / 2, it.turn}; }
static double most(void) { return it.f ? 1300 : 330; }          /* the biggest half diagonal */
static void from_quad(const Riquadro *q, double k)
{
    double w = fabs(cos(q->turn)) * q->hw + fabs(sin(q->turn)) * q->hh, h = fabs(sin(q->turn)) * q->hw + fabs(cos(q->turn)) * q->hh;
    it.x = SDL_clamp(q->x - CX, 14 - w, CW - 14 + w); it.y = SDL_clamp(q->y - CY, 14 - h, CH - 14 + h);         /* a part of it always stays in sight */
    it.turn = q->turn; it.k = k;
}
static SDL_Rect it_box(void)                    /* with its frame and handles */
{
    double h = hypot(it.w, it.h) * it.k / 2 + 46;
    return it.ground ? ALL : (SDL_Rect){(int)(it.x - h), (int)(it.y - h), (int)(2 * h) + 2, (int)(2 * h) + 2};
}
static int handle_on(int mx, int my) { Riquadro q = quad(); return it.on ? mano_su(&q, AREA, mx, my) : MANO_NO; }
static void draw_frame(void) { Riquadro q = quad(); mano_disegna(&q, AREA, rec ? 0xe23c36 : PLUM, !rec); }
static void restore(SDL_Rect r);
static void look(SDL_Rect r)                    /* the thing at its new place; r: where it was */
{
    SDL_Rect b = it_box();
    SDL_UnionRect(&r, &b, &r);
    if (it.ground) {
        SDL_Surface *was = paper;
        SDL_FillRect(backs, NULL, 0xffffffff);
        paper = backs; stamp(); paper = was;
    } else { restore(r); stamp(); if (it.f) imm_posa(paper, above, r); }
    touch(r);
}
static void redo_it(void) { look(it_box()); }   /* after a change of side */

/* ---- the pictures that were brought in */
static Immagine it_now(void) { return (Immagine){.f = it.f, .x = it.x, .y = it.y, .k = it.k, .turn = it.turn, .flip = it.flip}; }
static void as_it(const Immagine *m)            /* it becomes this picture */
{
    Foto *f = m->f;
    f->refs++;
    free_pics();
    memset(&it, 0, sizeof it);
    it.f = f; it.w = f->w; it.h = f->h; it.poses = 1; it.on = 1; it.im = -1;
    for (int l = 0; l < 4; l++) { f->lev[l]->refcount++; it.p[0].lev[l] = f->lev[l]; }
    it.x = m->x; it.y = m->y; it.k = m->k; it.turn = m->turn; it.flip = m->flip;
}
static void choose(int i)                       /* picture i of this sheet can be moved now */
{
    as_it(&imm.i[i]);
    it.im = i;
    copy(imm.i[i].sotto, under);
    SDL_Surface *c = imm_con(&imm.i[i]);
    SDL_FreeSurface(above);
    above = imm_disegno(paper, c);
    SDL_FreeSurface(c);
    touch(ALL);
}
static void set_ground(const Immagine *m)       /* this picture is the background */
{
    Frame *f = frame_of(NULL);
    SDL_FillRect(f->s, NULL, 0xffffffff);
    imm_stampa(f->s, m, ALL);
    m->f->refs++;
    f->im.i[f->im.n++] = (Immagine){m->f, m->x, m->y, m->k, m->turn, m->flip, 1, NULL};
    own_back(f);
}
static int choose_ground(void)                  /* a picture of the child as background can be moved too */
{
    if (!F.own) return 0;
    if (!F.own->im.n) {                         /* from an older film: there is only what was in sight */
        SDL_Surface *s = layer(CW, CH);
        copy(F.own->s, s);
        Foto *p = foto_nuova(s);
        if (!p) return 0;
        F.own->im.i[F.own->im.n++] = (Immagine){.f = p, .x = CW / 2., .y = CH / 2., .k = 1, .fondo = 1};
    }
    as_it(&F.own->im.i[0]);
    it.ground = 1;
    touch(ALL);
    return 1;
}
static void remember(void)                      /* a finished change of this sheet, or of the background */
{
    if (it.on && it.ground) { Immagine m = it_now(); set_ground(&m); push(); return; }
    if (it.on && it.f) {
        const Immagine *o = &imm.i[it.im];
        if (o->x != it.x || o->y != it.y || o->k != it.k || o->turn != it.turn || o->flip != it.flip) {
            Immagine m = it_now();
            int i = it.im;
            copy(F.f[F.cur]->s, paper);
            imm_cambia(&imm, i, &m, paper);
            choose(i);
        }
    }
    put_frame(F.cur, frame_of(paper));
    push();
}
static void put_pic(const Immagine *m)          /* a new picture on top of this sheet */
{
    int i = imm_metti(&imm, m->f, m->x, m->y, m->k, m->turn, m->flip, paper);
    choose(i);
    remember();
}
static void free_clean(void) { SDL_FreeSurface(clean); clean = NULL; }
/* only what was drawn, without the pictures: freed by who asks. NULL when there are no pictures (then it is the sheet itself). "clean" has the pictures */
static SDL_Surface *drawn(void)
{
    free_clean();
    if (!imm.n) return NULL;
    clean = imm_pulito(&imm, imm.n, NULL);
    return imm_disegno(paper, clean);
}

static void bring(int h)                        /* a character or stamp comes on the sheet */
{
    char s[60];
    free_pics();
    memset(&it, 0, sizeof it);
    for (int i = 0; i < SDL_max(1, HERO[h].poses); i++) {
        if (HERO[h].poses) snprintf(s, sizeof s, "cartoni_p_%s%d", HERO[h].name, i); else snprintf(s, sizeof s, "s_%s", HERO[h].name);
        add_pose(i, pic(s));
    }
    it.poses = SDL_max(1, HERO[h].poses); it.side = HERO[h].side; it.k = HERO[h].size / 320.;
    it.x = CW / 2; it.y = CH * .6; it.on = 1;
    copy(paper, under);
}
/* the white paper around a drawing becomes see-through; what is white inside stays */
static void lose_paper(SDL_Surface *s)
{
    int w = s->w, h = s->h, n = 0, *todo = malloc((size_t)w * h * sizeof *todo);
    Uint8 *m = calloc((size_t)w, (size_t)h);
    #define PAPER(c) ((c) >> 24 < 8 || ((c >> 16 & 255) >= 244 && (c >> 8 & 255) >= 244 && (c & 255) >= 244))
    #define GO(x, y) if (!m[(y) * w + (x)]) { Uint32 c = row(s, y)[x]; if (PAPER(c)) { m[(y) * w + (x)] = 1; todo[n++] = (y) * w + (x); } }
    if (todo && m) {
        for (int x = 0; x < w; x++) { GO(x, 0) GO(x, h - 1) }
        for (int y = 0; y < h; y++) { GO(0, y) GO(w - 1, y) }
        while (n) { int i = todo[--n], x = i % w, y = i / w; row(s, y)[x] = 0; if (x) GO(x - 1, y) if (x < w - 1) GO(x + 1, y) if (y) GO(x, y - 1) if (y < h - 1) GO(x, y + 1) }
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {       /* the soft edge of the lines: take the white out of it */
            if (m[y * w + x] || !((x && m[y * w + x - 1] == 1) || (x < w - 1 && m[y * w + x + 1] == 1) || (y && m[(y - 1) * w + x] == 1) || (y < h - 1 && m[(y + 1) * w + x] == 1))) continue;
            Uint32 c = row(s, y)[x];
            int p[3] = {(int)(c >> 16 & 255), (int)(c >> 8 & 255), (int)(c & 255)}, a = 255 - SDL_min(p[0], SDL_min(p[1], p[2]));
            if (c >> 24 < 255) continue;
            for (int i = 0; i < 3; i++) p[i] = SDL_clamp((p[i] - 255 + a) * 255 / SDL_max(1, a), 0, 255);
            row(s, y)[x] = (Uint32)a << 24 | (Uint32)p[0] << 16 | (Uint32)p[1] << 8 | (Uint32)p[2];
        }
    }
    free(todo); free(m);
}
/* a work of another app comes on the sheet; returns 0 when there is nothing in it */
static int bring_pic(SDL_Surface *c, int paper_too, double x, double y)         /* c is freed */
{
    int x0 = 1 << 20, y0 = 1 << 20, x1 = -1, y1 = -1;
    if (!c) return 0;
    SDL_Surface *b = smaller(c, 800, 600);      /* pictures from elsewhere can be very big */
    SDL_FreeSurface(c);
    if (!b) return 0;
    if (paper_too) lose_paper(b);
    for (int v = 0; v < b->h; v++) for (int u = 0; u < b->w; u++) if (row(b, v)[u] >> 24 > 8) { x0 = SDL_min(x0, u); x1 = SDL_max(x1, u); y0 = SDL_min(y0, v); y1 = SDL_max(y1, v); }
    if (x1 < 0) { SDL_FreeSurface(b); return 0; }
    SDL_Surface *s = layer(x1 - x0 + 1, y1 - y0 + 1);
    for (int v = y0; v <= y1; v++) memcpy(row(s, v - y0), row(b, v) + x0, (size_t)(x1 - x0 + 1) * 4);
    SDL_FreeSurface(b);
    Foto *f = foto_nuova(s);
    if (!f) return 0;
    put_pic(&(Immagine){.f = f, .x = x, .y = y, .k = SDL_min(1, imm_k_dentro(f, 260, 170))});
    foto_lascia(f);
    return 1;
}
static int bring_work(const char *n) { return bring_pic(prendi_immagine(n), che_lavoro(n) != L_FOTO, CW / 2, CH / 2); }
static void fill_ground(Foto *f) { set_ground(&(Immagine){.f = f, .x = CW / 2., .y = CH / 2., .k = imm_k_pieno(f, CW, CH)}); }
/* cuts out the marked pixels (mask = 1) of the sheet, so that they can be moved; returns 0 when there are none */
static int cut_out(SDL_Rect r, SDL_Surface *from)       /* from: the drawing without the pictures, or NULL */
{
    int x0 = CW, y0 = CH, x1 = -1, y1 = -1;
    if (!from) from = paper;
    for (int y = r.y; y < r.y + r.h; y++) for (int x = r.x; x < r.x + r.w; x++) if (mask[y * CW + x] == 1 && row(from, y)[x] >> 24) { x0 = SDL_min(x0, x); x1 = SDL_max(x1, x); y0 = SDL_min(y0, y); y1 = SDL_max(y1, y); }
    if (x1 < 0) return 0;
    free_pics();
    memset(&it, 0, sizeof it);
    SDL_Surface *s = layer(x1 - x0 + 5, y1 - y0 + 5);
    copy(paper, under);
    for (int y = 0; y < CH; y++) for (int x = 0; x < CW; x++) {
        Uint8 *m = mask + y * CW + x;
        Uint32 c = row(from, y)[x], a = c >> 24;
        if (*m != 1 || !a) { *m = 0; continue; }
        *m = 255;
        row(s, y - y0 + 2)[x - x0 + 2] = a << 24 | SDL_min(255, (c >> 16 & 255) * 255 / a) << 16 | SDL_min(255, (c >> 8 & 255) * 255 / a) << 8 | SDL_min(255, (c & 255) * 255 / a);
        row(under, y)[x] = imm.n && clean ? row(clean, y)[x] : 0;
    }
    imm_gomma(&imm, mask, NULL);                /* a part of it may be below a picture */
    add_pose(0, s);
    it.poses = 1; it.k = 1; it.on = 1;
    it.x = x0 - 2 + it.w / 2.; it.y = y0 - 2 + it.h / 2.;
    touch(ALL);
    return 1;
}
static int ink_at(SDL_Surface *s, int x, int y, int far)        /* the point with something drawn nearest to here, -1 = none */
{
    for (int r = 0; r < far; r++) for (int v = SDL_max(0, y - r); v <= SDL_min(CH - 1, y + r); v++) for (int u = SDL_max(0, x - r); u <= SDL_min(CW - 1, x + r); u++) if (row(s, v)[u] >> 24 > 20) return v * CW + u;
    return -1;
}
static int pick_up(int x, int y)                /* a click with "Sposta": everything drawn that hangs together there, or a picture, or the background */
{
    SDL_Surface *d = drawn(), *s = d ? d : paper;
    int n = 0, p = imm_qui(&imm, x, y), at = ink_at(s, x, y, p >= 0 ? 4 : 9), ok = 0;
    if (at < 0) { SDL_FreeSurface(d); if (p >= 0) { choose(p); return 1; } return choose_ground(); }
    memset(mask, 0, sizeof mask);
    mask[at] = 1; stack[n++] = at;
    while (n) {                                 /* over small gaps too */
        int i = stack[--n], u = i % CW, v = i / CW;
        for (int b = SDL_max(0, v - 2); b <= SDL_min(CH - 1, v + 2); b++) for (int a = SDL_max(0, u - 2); a <= SDL_min(CW - 1, u + 2); a++) if (!mask[b * CW + a] && row(s, b)[a] >> 24) { mask[b * CW + a] = 1; stack[n++] = b * CW + a; }
    }
    ok = cut_out(ALL, d);
    SDL_FreeSurface(d);
    return ok;
}
static int pick_box(SDL_Rect r)                 /* the same with a box around it */
{
    SDL_Surface *d = drawn();
    memset(mask, 0, sizeof mask);
    for (int y = r.y; y < r.y + r.h; y++) memset(mask + y * CW + r.x, 1, (size_t)r.w);
    int ok = cut_out(r, d);
    SDL_FreeSurface(d);
    for (int i = imm.n - 1; !ok && i >= 0; i--) if (SDL_PointInRect(&(SDL_Point){(int)imm.i[i].x, (int)imm.i[i].y}, &r)) { choose(i); ok = 1; }
    return ok;
}

/* copy and paste: here with all its poses, in the other programs as a picture */
static struct { struct Thing t; int is; Sint32 stamp[2]; } kept;
static void keep_it(void)
{
    for (int i = 0; i < MAXPOSE; i++) for (int l = 0; l < 4; l++) { SDL_FreeSurface(kept.t.p[i].lev[l]); kept.t.p[i].lev[l] = NULL; }
    foto_lascia(kept.t.f);
    kept.t = it; kept.is = 1;
    if (it.f) it.f->refs++;
    for (int i = 0; i < MAXPOSE; i++) for (int l = 0; l < 4; l++) kept.t.p[i].lev[l] = it.p[i].lev[l] ? SDL_ConvertSurface(it.p[i].lev[l], it.p[i].lev[l]->format, 0) : NULL;
}
static int is_kept(void) { Sint32 t[2]; return kept.is && appunti_miei(t, sizeof t, "EEEFILc1") && t[0] == kept.stamp[0] && t[1] == kept.stamp[1]; }
static int copy_it(void)                        /* the chosen thing, or else the whole sheet without the background */
{
    static Sint32 count;
    SDL_Surface *c = layer(CW, CH);
    if (!c) return 0;
    if (it.on) {
        SDL_Surface *was = paper;
        keep_it();
        paper = c; stamp(); paper = was;        /* the thing alone */
        kept.stamp[0] = (Sint32)getpid(); kept.stamp[1] = ++count;
    } else memcpy(c->pixels, paper->pixels, (size_t)c->pitch * CH);
    int any = 0;
    for (int y = 0; y < CH && !any; y++) for (int x = 0; x < CW; x++) if (row(c, y)[x] >> 24 > 8) { any = 1; break; }
    colori_pieni(c);
    c = ritaglia(c, 0);
    int ok = any && (it.on ? appunti_metti(c, kept.stamp, sizeof kept.stamp, "EEEFILc1") : appunti_metti(c, NULL, 0, NULL));
    SDL_FreeSurface(c);
    return ok;
}
static void paste_it(double x, double y, int near)
{
    if (is_kept() && kept.t.f) {                /* a picture stays a picture */
        struct Thing *t = &kept.t;
        double k = t->ground ? imm_k_dentro(t->f, 260, 170) : t->k;
        if (near) { x = t->ground ? CW / 2 : t->x + (t->x > CW / 2 ? -34 : 34); y = t->ground ? CH / 2 : t->y + (t->y > CH * .7 ? -20 : 20); }
        rec = 0; tool = SPOSTA; mode = DRAW;
        put_pic(&(Immagine){.f = t->f, .x = SDL_clamp(x, 10, CW - 10), .y = SDL_clamp(y, 10, CH - 10), .k = k, .turn = t->turn, .flip = t->flip});
        return;
    }
    if (is_kept()) {
        free_pics();
        it = kept.t;
        for (int i = 0; i < MAXPOSE; i++) for (int l = 0; l < 4; l++) it.p[i].lev[l] = kept.t.p[i].lev[l] ? SDL_ConvertSurface(kept.t.p[i].lev[l], kept.t.p[i].lev[l]->format, 0) : NULL;
        if (near) { x = it.x + (it.x > CW / 2 ? -34 : 34); y = it.y + (it.y > CH * .7 ? -20 : 20); }
        it.on = 1;
        copy(paper, under);
    } else {
        SDL_Surface *c = appunti_prendi();
        if (!c) { say("Prima copia qualcosa con Ctrl + C"); return; }
        if (near) { x = CW / 2; y = CH / 2; }
        rec = 0;
        if (!bring_pic(c, 0, SDL_clamp(x, 10, CW - 10), SDL_clamp(y, 10, CH - 10))) { say("Non riesco a incollare questa immagine"); return; }
        tool = SPOSTA; mode = DRAW;
        return;
    }
    it.x = SDL_clamp(x, 10, CW - 10); it.y = SDL_clamp(y, 10, CH - 10);
    rec = 0; tool = SPOSTA; mode = DRAW;
    stamp(); remember(); touch(ALL);
}
static void take_away(void)
{
    int i = it.im, pic = it.f && !it.ground;
    it.on = 0; rec = 0;
    if (it.ground) { load_back(0); push(); touch(ALL); return; }
    if (pic) { copy(F.f[F.cur]->s, paper); imm_togli(&imm, i, paper); } else copy(under, paper);
    remember(); touch(ALL);
}
static void to_front(void)
{
    Immagine m = it_now();
    int i = it.im;
    m.f->refs++;
    it.on = 0;
    imm_togli(&imm, i, paper);
    put_pic(&m);
    foto_lascia(m.f);
}
static void to_ground(void)                     /* the picture of this sheet becomes the background of the film */
{
    Foto *f = it.f;
    int i = it.im;
    f->refs++;
    it.on = 0;
    imm_togli(&imm, i, paper);
    put_frame(F.cur, frame_of(paper));
    fill_ground(f);
    foto_lascia(f);
    push();
    choose_ground();
}

/* the words as a thing to move, plain or in a balloon */
static void make_words(void)
{
    int w = 0, h = 0, m = balloon ? 26 : 6;
    TTF_SizeUTF8(f44, words, &w, &h);
    SDL_Surface *s = layer(w + 2 * m, h + (balloon ? 62 : 12));
    if (balloon) {
        double r = h / 2. + 10, cy = r + 5;
        for (int k = 0; k < 2; k++) {
            double q = k ? r - 4 : r;
            Uint32 c = k ? 0xffffff : 0x1d1d2b;
            for (int y = 0; y < s->h; y++) for (int x = 0; x < s->w; x++) {
                double dx = x < r + 3 ? r + 3 - x : x > s->w - r - 4 ? x - (s->w - r - 4) : 0, d = q + .5 - hypot(dx, y - cy);
                double e = SDL_min(SDL_min(x - 44 + (y - cy) * .1 - 4 * k, 72 - (y - cy) * .55 - x - 6 * k), s->h - 4 - 9 * k - y);     /* the tail */
                if (y < cy) e = -1;
                d = SDL_max(d, e);
                if (d > 0) { Uint32 o = row(s, y)[x], a = (Uint32)(SDL_min(1, d) * 255); row(s, y)[x] = o >> 24 ? mix(o, c, a) : a << 24 | c; }
            }
        }
    }
    SDL_Color c = {(Uint8)(color >> 16), (Uint8)(color >> 8), (Uint8)color, 255};
    if (balloon && color == 0xffffff) c = DARK;
    SDL_Surface *t = TTF_RenderUTF8_Blended(f44, words, c), *u = t ? SDL_ConvertSurfaceFormat(t, SDL_PIXELFORMAT_ARGB8888, 0) : NULL;
    if (u) put(u, s, m, balloon ? 15 : 6);
    SDL_FreeSurface(t); SDL_FreeSurface(u);
    free_pics();
    memset(&it, 0, sizeof it);
    add_pose(0, s);
    it.poses = 1; it.k = SDL_min(1, 500. / it.w); it.x = CW / 2; it.y = CH * .3; it.on = 1;
    copy(paper, under);
}

/* "Registra": the thing follows the pointer, and every moment becomes a sheet */
static SDL_Surface *rec_base;
static int rec_beyond;
static void rec_start(void)
{
    if (!rec_base) rec_base = layer(CW, CH);
    copy(under, rec_base);
    rec_beyond = 0;
    next_at = SDL_GetTicks() + 1000 / FPS[fps];
}
static void rec_sheet(double x, double y)       /* the thing at its next place, on the next sheet */
{
    if (F.cur + 1 >= MAXF) return;
    int there = F.cur + 1 < F.n && !rec_beyond;
    if (there) { copy(F.f[F.cur + 1]->s, rec_base); imm_prendi(&imm, &F.f[F.cur + 1]->im); }       /* what is already there keeps moving */
    else rec_beyond = 1;
    if (it.side && fabs(x - it.x) > 1.5) it.flip = x < it.x;
    it.x = x; it.y = y;
    it.pose = (it.pose + 1) % it.poses;
    if (it.f && there) {
        copy(rec_base, paper);
        choose(imm_metti(&imm, it.f, it.x, it.y, it.k, it.turn, it.flip, paper));
    } else if (it.f && it.im == imm.n - 1) {    /* the sheet below it is the same for all the new sheets */
        copy(under, paper); stamp(); imm_posa(paper, above, ALL);
        imm.i[it.im].x = it.x; imm.i[it.im].y = it.y;
    } else if (it.f) {
        Immagine m = it_now();
        int i = it.im;
        copy(F.f[F.cur]->s, paper);
        imm_cambia(&imm, i, &m, paper);
        choose(i);
    } else { copy(rec_base, under); copy(rec_base, paper); stamp(); }
    put_frame(F.cur + 1, frame_of(paper));
    F.cur++;
    moved = 1;
}

static void make_demo(void)
{
    blank(1);
    fps = 1;
    copy(paper, under);
    bring(1);                                   /* a girl walks */
    it.x = 40; it.y = 238; stamp(); remember(); rec_start();
    for (int i = 1; i < 32; i++) rec_sheet(i < 20 ? 40 + i * 13 : 287, 238);
    go(0); bring(4); it.x = 540; it.y = 60; it.flip = 1; stamp(); put_frame(0, frame_of(paper)); rec_start();
    for (int i = 1; i < 32; i++) rec_sheet(540 - i * 15, 74 + 26 * sin(i * .5));
    go(0); bring(2); it.x = -70; it.y = 262; stamp(); put_frame(0, frame_of(paper)); rec_start();
    for (int i = 1; i < 32; i++) rec_sheet(i < 23 ? -70 + i * 13 : 216, 262);
    snprintf(words, sizeof words, "Ciao!"); balloon = 1;
    make_words();
    it.x = 372; it.y = 150; it.k = .8;
    for (int i = 22; i < 32; i++) { copy(F.f[i]->s, paper); stamp(); put_frame(i, frame_of(paper)); }
    *words = 0; balloon = 0;
    go(0);
    for (int i = 0; i < HIST; i++) give_up(&hist[i]);
    low = now = high = 0;
    take(&hist[0], &F);
    *name = 0; edited = 0; saved = 1;           /* kept only if the child changes it */
}

/* ---------------------------------------------------------------- the page around the sheet */
static void add(int kind, int arg, SDL_Rect r) { if (nitems < (int)SDL_arraysize(items)) items[nitems++] = (Item){r, kind, arg}; }
static int is_hover(void) { return hover == nitems; }
static void capsule(int x, int y, int w, int h, Uint32 c)
{
    double r = h / 2.;
    disc(scr, x + r - .5, y + r - .5, r, c); disc(scr, x + w - r - .5, y + r - .5, r, c);
    box(scr, (SDL_Rect){x + h / 2, y, w - h, h}, c);
}
static void button(int id, int x, int y, int on)
{
    SDL_SetSurfaceAlphaMod(btn[id][0], on ? 255 : 90);
    put(btn[id][on && is_hover()], scr, x - 8, y - 8);
    add(on ? K_BTN : K_NONE, id, (SDL_Rect){x, y, btn[id][0]->w - 16, 44});
}
/* a round button made here: a picture (or -1), a word, white or yellow */
static void pill(int x, int y, int w, int ic, const char *s, Uint32 c, int kind, int arg)
{
    int tw = 0;
    if (is_hover()) { capsule(x - 7, y - 7, w + 14, 58, c == SUN ? 0xffffff : SUN); capsule(x - 3, y - 3, w + 6, 50, NIGHT); }
    capsule(x, y, w, 44, c);
    TTF_SizeUTF8(f18, s, &tw, NULL);
    int full = tw + (ic >= 0 ? 34 + (*s ? 4 : 0) : 0), at = x + (w - full) / 2;
    if (ic >= 0) { put(icon[ic], scr, at, y + 5); at += 38; }
    text(f18, s, at, y + 11, c == PLUM ? WHITE : DARK, 0, 0);
    add(kind, arg, (SDL_Rect){x, y, w, 44});
}
static void small_tile(int x, int y, int on) { put(on ? tile_on : is_hover() ? tile_h : tile, scr, x, y); }

/* the changed part of the sheet: background, a pale copy of the sheet before, the sheet */
static SDL_Rect show_paper(SDL_Rect r)
{
    r = clip(r);
    SDL_Surface *before = velina && F.cur > 0 ? F.f[F.cur - 1]->s : NULL;
    for (int y = r.y; y < r.y + r.h; y++) {
        Uint32 *o = row(scr, CY + y) + CX + r.x, *b = row(backs, y) + r.x, *t = row(paper, y) + r.x, *p = before ? row(before, y) + r.x : NULL;
        for (int x = 0; x < r.w; x++) {
            Uint32 c = t[x];
            if (c >> 24 == 255) { o[x] = c; continue; }
            Uint32 g = b[x];
            if (p && p[x]) g = over(g, mix4(0, p[x], 76));
            o[x] = over(g, c);
        }
    }
    SDL_Rect clip_to = {CX, CY, CW, CH};
    SDL_SetClipRect(scr, &clip_to);
    if (it.on && drag_is != D_REC) draw_frame();
    if (drag_is == D_BOX && moved) {
        SDL_Rect q = {CX + (int)SDL_min(sx, lx), CY + (int)SDL_min(sy, ly), (int)fabs(lx - sx), (int)fabs(ly - sy)};
        for (int i = 0; i < 2; i++) for (int e = 0; e < 4; e++) for (int k = i * 6; k < (e < 2 ? q.w : q.h); k += 12)
            box(scr, e < 2 ? (SDL_Rect){q.x + k, q.y + e * q.h, SDL_min(6, q.w - k), 2} : (SDL_Rect){q.x + (e - 2) * q.w, q.y + k, 2, SDL_min(6, q.h - k)}, i ? 0xffffff : PLUM);
    }
    SDL_SetClipRect(scr, NULL);
    return (SDL_Rect){CX + r.x, CY + r.y, r.w, r.h};
}

static SDL_Surface *thumb(Frame *f)
{
    if (f->tback != F.back) {
        SDL_FreeSurface(f->thumb);
        for (int y = 0; y < CH; y++) compose_row(row(view, y), f->s, 0, y, CW);
        f->thumb = SDL_CreateRGBSurfaceWithFormat(0, TW, TH, 32, SDL_PIXELFORMAT_XRGB8888);
        for (int y = 0; f->thumb && y < TH; y++) {      /* a few points of each square are enough for a small picture */
            Uint32 *o = row(f->thumb, y);
            for (int x = 0; x < TW; x++) {
                unsigned a = 0, g = 0, b = 0;
                for (int k = 0; k < 9; k++) { Uint32 c = row(view, (y * 3 + k / 3) * CH / (TH * 3))[(x * 3 + k % 3) * CW / (TW * 3)]; a += c >> 16 & 255; g += c >> 8 & 255; b += c & 255; }
                o[x] = a / 9 << 16 | g / 9 << 8 | b / 9;
            }
        }
        f->tback = F.back;
    }
    return f->thumb;
}
static void strip(void)                         /* the film at the bottom */
{
    char s[20];
    box(scr, (SDL_Rect){0, 400, W, 80}, 0x210833);
    for (int x = 8; x < W; x += 20) { box(scr, (SDL_Rect){x, 404, 10, 5}, MAUVE); box(scr, (SDL_Rect){x, 471, 10, 5}, MAUVE); }
    pill(12, 418, 116, I_PLAY, "Guarda", SUN, K_PLAY, 0);
    int from = SDL_clamp(F.cur - 2, 0, SDL_max(0, F.n - 5));
    for (int i = 0; i < 5; i++) {
        int x = 144 + i * 90, n = from + i;
        if (n >= F.n) { box(scr, (SDL_Rect){x, 416, TW, TH}, 0x2f1147); continue; }
        if (n == F.cur) box(scr, (SDL_Rect){x - 4, 412, TW + 8, TH + 8}, SUN);
        else if (is_hover()) box(scr, (SDL_Rect){x - 3, 413, TW + 6, TH + 6}, 0xffffff);
        SDL_Surface *t = thumb(F.f[n]);
        if (t) put(t, scr, x, 416);
        snprintf(s, sizeof s, "%d", n + 1);
        box(scr, (SDL_Rect){x, 447, n > 8 ? 24 : 17, 18}, n == F.cur ? SUN : NIGHT);
        text(f15, s, x + (n > 8 ? 12 : 8), 447, n == F.cur ? DARK : WHITE, 1, 0);
        add(K_FRAME, n, (SDL_Rect){x - 3, 410, 90, 62});
    }
    static const int A[4] = {I_COPIA, I_VUOTO, I_CESTINO, I_VELINA0};
    for (int i = 0; i < 4; i++) {
        int x = 600 + i * 49;
        small_tile(x, 418, 0);
        put(icon[i == 3 ? A[i] + velina : A[i]], scr, x + 5, 423);
        add(K_ACT, i, (SDL_Rect){x - 2, 414, 49, 52});
    }
}
static void title(void)
{
    char s[256];
    box(scr, (SDL_Rect){196, 2, 151, 60}, NIGHT);
    if (mode == DRAW && it.on) {                /* what can be done with the thing on the sheet */
        if (it.ground) text(f18, "Lo sfondo", 200, 21, WHITE, 0, 0);
        else pill(196, 10, 98, -1, rec ? "Basta" : "Registra", rec ? SUN : 0xffffff, K_REC, 0);
        small_tile(299, 10, 0); put(icon[I_GIRA], scr, 304, 15); add(K_FLIP, 0, (SDL_Rect){297, 8, 49, 49});
        return;
    }
    snprintf(s, sizeof s, "%s", *name ? name : "Film nuovo");
    if (*name) nome_corto(s);
    text(f16, s, 200, 22, WHITE, 0, 142);
}

static void thumb_page(void)
{
    char p[1024];
    for (int i = 0; i < PER; i++) {
        SDL_FreeSurface(thumbs[i]); thumbs[i] = NULL;
        if (page * PER + i >= nworks) continue;
        snprintf(p, sizeof p, "%s/%s", workdir, works[page * PER + i].name);
        SDL_Surface *s = IMG_Load(p), *c = s ? SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ARGB8888, 0) : NULL;
        if (c) thumbs[i] = smaller(c, 156, 108);
        SDL_FreeSurface(c); SDL_FreeSurface(s);
    }
}
static void draw_cards(int open)
{
    char s[256];
    put(bg_plain, scr, 0, 0);
    if (!open && !started) button(B_ESCI, 20, 10, 1); else button(B_INDIETRO, 20, 10, 1);
    if (open || !picking_new) text(f28, open ? "I tuoi film" : "Scegli lo sfondo", 204, 14, WHITE, 0, 330);
    else text(f20, "Dove si gira?", 204, 20, WHITE, 0, 146);
    if (!open) pill(picking_new ? 352 : 612, 10, 168, -1, "I miei lavori", 0xffffff, K_OWN, 0);
    if (open && nworks > PER) {
        button(B_PRIMA, 600, 10, page > 0);
        button(B_DOPO, 736, 10, (page + 1) * PER < nworks);
        snprintf(s, sizeof s, "%d di %d", page + 1, (nworks + PER - 1) / PER);
        text(f18, s, 690, 21, WHITE, 1, 0);
    }
    if (!open && picking_new) { pill(532, 10, 132, I_PLAY, "Esempio", SUN, K_DEMO, 0); button(B_APRI, 684, 10, 1); }
    if (open && !nworks) text(f20, "Qui troverai i film che fai.", W / 2, 210, WHITE, 1, 0);
    for (int i = 0; i < PER && (open ? page * PER + i < nworks : i < NBACK); i++) {
        int x = 24 + i % 4 * 192, y = 78 + i / 4 * 200, n = open ? page * PER + i : i;
        SDL_Surface *t = open ? thumbs[i] : minis[i];
        put(card, scr, x, y);
        if (is_hover()) put(card_f, scr, x - 8, y - 8);
        box(scr, (SDL_Rect){x + 8, y + 10, 160, 112}, CREAM);
        if (t) put(t, scr, x + 88 - t->w / 2, y + 66 - t->h / 2);
        snprintf(s, sizeof s, "%s", open ? works[n].name : BNAME[n]);
        if (open) nome_corto(s);
        text(f18, s, x + 88, y + 136, DARK, 1, 160);
        add(open ? K_WORK : K_BACK, n, (SDL_Rect){x, y, 176, 180});
    }
}

/* the cinema: 700 x 410, five pixels for every four */
#define SX 50
#define SY 66
#define SW 700
#define SH 410
static void show_film(int i)
{
    static Uint32 line[CW + 1], big[2][SW];
    static Uint16 px[SW], pf[SW];
    int have[2] = {-1, -1};
    if (!px[SW - 1]) for (int x = 0; x < SW; x++) { int u = x * (CW - 1) * 256 / (SW - 1); px[x] = (Uint16)(u >> 8); pf[x] = (Uint16)(u & 255); }
    for (int y = 0; y < SH; y++) {
        int v = y * (CH - 1) * 256 / (SH - 1), a = v >> 8, f = v & 255;
        for (int k = 0; k < 2; k++) {
            int n = SDL_min(a + k, CH - 1);
            if (have[n & 1] == n) continue;
            compose_row(line, F.f[i]->s, 0, n, CW);
            line[CW] = line[CW - 1];
            Uint32 *o = big[n & 1];
            for (int x = 0; x < SW; x++) { Uint32 c = line[px[x]], d = line[px[x] + 1]; o[x] = c == d ? c : mix4(c, d, pf[x]); }
            have[n & 1] = n;
        }
        Uint32 *o = row(scr, SY + y) + SX, *c = big[a & 1], *d = big[SDL_min(a + 1, CH - 1) & 1];
        if (f < 4) memcpy(o, c, SW * 4);
        else for (int x = 0; x < SW; x++) o[x] = c[x] == d[x] ? c[x] : mix4(c[x], d[x], f);
    }
    shown = i;
}
static void counter(void)
{
    char s[30];
    box(scr, (SDL_Rect){640, 6, 152, 52}, 0x140422);
    snprintf(s, sizeof s, "%d di %d", shown + 1, F.n);
    text(f18, s, 780, 21, WHITE, 2, 0);
}
static void draw_cinema(void)
{
    SDL_FillRect(scr, NULL, rgb(scr, 0x140422));
    button(B_INDIETRO, 20, 10, 1);
    pill(202, 10, 108, playing ? I_PAUSA : I_PLAY, playing ? "Pausa" : "Vai", SUN, K_PAUSE, 0);
    for (int i = 0; i < 3; i++) pill(320 + i * 106, 10, 100, -1, SPEED[i], i == fps ? 0xffffff : PLUM, K_SPEED, i);
    counter();
    show_film(shown);
}

static void panel(void)
{
    SDL_Rect p = {CX + 6, CY + (mode == PICK_HERO ? 28 : 34), CW - 12, mode == PICK_HERO ? 272 : mode == WRITE ? 236 : 260};
    box(scr, p, NIGHT);
    for (int i = 0; i < 4; i++) box(scr, i < 2 ? (SDL_Rect){p.x, p.y + i * (p.h - 3), p.w, 3} : (SDL_Rect){p.x + (i - 2) * (p.w - 3), p.y, 3, p.h}, MAUVE);
    if (mode == PICK_SHAPE) {
        text(f20, "Scegli una forma", p.x + p.w / 2, p.y + 14, WHITE, 1, 0);
        for (int i = 0; i < 10; i++) {
            int x = p.x + 34 + i % 5 * 98, y = p.y + 54 + i / 5 * 98;
            box(scr, (SDL_Rect){x, y, 88, 88}, is_hover() ? MAUVE : PLUM);
            put(shapes[i % 5][i / 5], scr, x + 14, y + 14);
            add(K_SHAPE, i, (SDL_Rect){x, y, 88, 88});
        }
    } else if (mode == PICK_HERO) {
        pill(p.x + 14, p.y + 16, 160, -1, "Si muovono", tab ? PLUM : SUN, K_TAB, 0);
        pill(p.x + 184, p.y + 16, 160, -1, "Stanno fermi", tab ? SUN : PLUM, K_TAB, 1);
        pill(p.x + 366, p.y + 16, 168, -1, "I miei lavori", 0xffffff, K_MINE, 0);
        for (int i = tab * TAB; i < SDL_min(NHERO, (tab + 1) * TAB); i++) {
            int x = p.x + 14 + i % 7 * 75, y = p.y + 82 + (i - tab * TAB) / 7 * 88;
            box(scr, (SDL_Rect){x, y, 70, 80}, is_hover() ? MAUVE : PLUM);
            put(heroes[i], scr, x + 3, y + 8);
            add(K_HERO, i, (SDL_Rect){x, y, 74, 84});
        }
    } else {
        int w = 0;
        text(f20, "Scrivi con la tastiera", p.x + p.w / 2, p.y + 14, WHITE, 1, 0);
        box(scr, (SDL_Rect){p.x + 24, p.y + 50, p.w - 48, 64}, 0xffffff);
        TTF_SizeUTF8(f28, words, &w, NULL);
        text(f28, words, p.x + p.w / 2, p.y + 64, DARK, 1, 0);
        box(scr, (SDL_Rect){p.x + p.w / 2 + w / 2 + 3, p.y + 62, 3, 40}, 0xe23c36);
        pill(p.x + 24, p.y + 150, 128, -1, "Scritta", balloon ? PLUM : 0xffffff, K_STYLE, 0);
        pill(p.x + 164, p.y + 150, 128, -1, "Fumetto", balloon ? 0xffffff : PLUM, K_STYLE, 1);
        pill(p.x + 366, p.y + 150, 154, -1, "Mettila qui", SUN, K_PUT, 0);
    }
}

static void draw(void)
{
    if (!(scr = SDL_GetWindowSurface(win))) return;
    Uint32 t0 = SDL_GetTicks();
    nitems = 0;
    if (mode == BACK || mode == OPEN || mode == CINEMA) {
        if (mode == CINEMA) draw_cinema(); else draw_cards(mode == OPEN);
        draw_toast(W / 2, 424);
        SDL_UpdateWindowSurface(win);
        return;
    }
    SDL_FillRect(scr, NULL, rgb(scr, NIGHT));
    button(B_ESCI, 20, 10, 1);
    button(B_ANNULLA, 348, 10, now > low);
    button(B_RIFAI, 400, 10, now < high);
    button(B_NUOVO, 452, 10, 1);
    button(B_APRI, 570, 10, 1);
    button(B_SALVA, 672, 10, 1);
    for (int i = 0; i <= NTOOL; i++) {          /* first Sposta and a picture from outside, as in Disegno and Fumetti */
        int x = 10 + i % 2 * 52, y = CY - 2 + i / 2 * 47, t = i == 0 ? SPOSTA : i - 2 < SPOSTA ? i - 2 : i - 1;
        small_tile(x, y, i != 1 && t == tool);
        if (i == 1) aiuto_icon(scr, IC_IMMAGINE, x + 7, y + 7, 30, 0xffffff); else put(tools[t], scr, x + 5, y + 5);
        add(i == 1 ? K_MINE : K_TOOL, i == 1 ? 1 : t, (SDL_Rect){x - 4, y - 1, 52, 47});
    }
    for (int i = 0; i < 3; i++) {
        int x = 10 + i * 33;
        box(scr, (SDL_Rect){x, 350, 30, 40}, i == size ? SUN : is_hover() ? MAUVE : PLUM);
        disc(scr, x + 14.5, 369.5, 3 + i * 4, i == size ? NIGHT : 0xffffff);
        add(K_SIZE, i, (SDL_Rect){x - 1, 346, 33, 48});
    }
    for (int i = 0; i < NCOL; i++) {
        double x = 716 + i % 2 * 50, y = CY + 22 + i / 2 * 47;
        if (COL[i] == color) { disc(scr, x, y, 22, SUN); disc(scr, x, y, 19, NIGHT); }
        else if (is_hover()) disc(scr, x, y, 20, 0xffffff);
        disc(scr, x, y, COL[i] == color ? 16 : 17.5, COL[i]);
        add(K_COLOR, i, (SDL_Rect){(int)x - 25, (int)y - 23, 50, 47});
    }
    show_paper(ALL);
    strip();
    title();
    if (mode != DRAW) panel();
    draw_toast(CX + CW / 2, it.on && it.y > CH / 2 ? CY + 10 : 340);
    dirty = (SDL_Rect){0, 0, 0, 0};
    SDL_UpdateWindowSurface(win);
    if (times) { printf("draw %u ms\n", SDL_GetTicks() - t0); fflush(stdout); }
}
static void flush(void)                         /* only the changed part of the sheet: quick on a slow computer */
{
    if (mode != DRAW || !dirty.w || !(scr = SDL_GetWindowSurface(win))) return;
    SDL_Rect r = show_paper(dirty);
    if (toast_end) { draw_toast(CX + CW / 2, it.on && it.y > CH / 2 ? CY + 10 : 340); r = (SDL_Rect){CX, CY, CW, CH}; }
    dirty = (SDL_Rect){0, 0, 0, 0};
    SDL_UpdateWindowSurfaceRects(win, &r, 1);
}

/* ---------------------------------------------------------------- pointer */
static SDL_Cursor *arrow;
static SDL_Cursor *ring(double r)
{
    int n = (int)(2 * r) + 7, c = n / 2;
    SDL_Surface *s = layer(n, n);
    for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
        double d = hypot(x - c, y - c) - r;
        if (d > -.5 && d <= .7) row(s, y)[x] = 0xff000000;
        else if (d > .7 && d < 2) row(s, y)[x] = 0xffffffff;
        else if (x == c && y == c) row(s, y)[x] = 0xff808080;
    }
    SDL_Cursor *k = SDL_CreateColorCursor(s, c, c);
    SDL_FreeSurface(s);
    return k;
}
static int on_paper(int x, int y) { return mode == DRAW && x >= CX && y >= CY && x < CX + CW && y < CY + CH; }
static void pointer(int x, int y)
{
    static SDL_Cursor *cur, *mine;
    static double had = -1;
    SDL_Cursor *want = arrow;
    if (on_paper(x, y) && !it.on && tool < SPOSTA) {
        double r = tool == SECCHIELLO || (tool == FORME && filled) ? 4 : SDL_max(2.5, brush());
        if (r != had || !mine) { SDL_Cursor *k = ring(r); if (k) { SDL_SetCursor(k); if (mine) SDL_FreeCursor(mine); mine = cur = k; had = r; } }
        if (mine) want = mine;
    }
    if (want && want != cur) { SDL_SetCursor(want); cur = want; }
}
static int at(int x, int y)
{
    for (int i = nitems - 1; i >= 0; i--) if (SDL_PointInRect(&(SDL_Point){x, y}, &items[i].r)) return i;
    return -1;
}

static void press_paper(int mx, int my)
{
    double x = mx - CX + .5, y = my - CY + .5;
    int h = handle_on(mx, my);
    down = 1; moved = 0;
    lx = sx = x; ly = sy = y;
    if (it.on && rec) { ox = it.x - x; oy = it.y - y; drag_is = D_REC; return; }
    if (h == MANO_MUOVI && it.ground) {         /* the background is everywhere: what lies on it comes first */
        SDL_Surface *d = drawn();
        int some = imm_qui(&imm, x, y) >= 0 || ink_at(d ? d : paper, (int)x, (int)y, 4) >= 0;
        SDL_FreeSurface(d);
        if (some) h = MANO_NO;
    }
    if (!h && tool == SPOSTA) {                 /* a picture can be pulled at once */
        int p = imm_qui(&imm, x, y);
        SDL_Surface *d = p >= 0 ? drawn() : NULL;
        if (d && ink_at(d, (int)x, (int)y, 4) < 0) { choose(p); h = MANO_MUOVI; draw(); }
        SDL_FreeSurface(d);
    }
    if (h) { Riquadro q = quad(); mano_prendi(&q, h, AREA, mx, my); ox = it.k; drag_is = D_MOVE; return; }
    if (it.on) { it.on = 0; draw(); if (tool > SPOSTA) { down = 0; drag_is = D_NONE; return; } }        /* a click next to it leaves it there */
    if (tool == SPOSTA) { drag_is = D_BOX; return; }
    if (tool > SPOSTA) { down = 0; drag_is = D_NONE; mode = tool == SCRITTA ? WRITE : tool == PERSONAGGI ? PICK_HERO : DRAW; draw(); return; }
    if (tool == SECCHIELLO) { down = 0; if (fill(mx - CX, my - CY)) { if (imm.n) { for (int i = 0; i < NPIX; i++) if (mask[i]) mask[i] = 255; imm_segna(&imm, mask, paper); } remember(); draw(); } return; }
    copy(paper, under);
    memset(mask, 0, sizeof mask);
    free_clean();
    if (tool == GOMMA && imm.n) clean = imm_pulito(&imm, imm.n, NULL);
    last = (SDL_Rect){0, 0, 0, 0};
    drag_is = tool == LINEA || tool == FORME ? D_STRETCH : D_PAINT;
    if (drag_is == D_PAINT) { line(x, y, x, y, brush()); moved = 1; }
}
static void drag(int mx, int my)
{
    double x = mx - CX + .5, y = my - CY + .5;
    switch (drag_is) {
    case D_PAINT: line(lx, ly, x, y, brush()); break;
    case D_STRETCH: if (moved || hypot(x - sx, y - sy) > 3) { stretch(x, y); moved = 1; } break;
    case D_BOX: {
        x = SDL_clamp(x, 0, CW - 2); y = SDL_clamp(y, 0, CH - 2);
        SDL_Rect a = {(int)SDL_min(sx, lx) - 3, (int)SDL_min(sy, ly) - 3, (int)fabs(lx - sx) + 8, (int)fabs(ly - sy) + 8}, b = {(int)SDL_min(sx, x) - 3, (int)SDL_min(sy, y) - 3, (int)fabs(x - sx) + 8, (int)fabs(y - sy) + 8};
        touch(a); touch(b);
        if (hypot(x - sx, y - sy) > 5) moved = 1;
    } break;
    case D_MOVE: {
        SDL_Rect was = it_box();
        Riquadro q;
        if (!moved && hypot(x - sx, y - sy) < 4) return;
        double k = mano_tira(&q, mx, my, 16, most());
        from_quad(&q, ox * k);
        look(was); moved = 1;
    } break;
    default: break;
    }
    lx = x; ly = y;
}
static void rec_tick(void)                      /* while recording: one more sheet when its time has come */
{
    if (!moved) { if (hypot(lx - sx, ly - sy) < 4) return; rec_start(); }
    else if (!SDL_TICKS_PASSED(SDL_GetTicks(), next_at)) return;
    next_at += 1000 / FPS[fps];
    if (SDL_TICKS_PASSED(SDL_GetTicks(), next_at)) next_at = SDL_GetTicks() + 1000 / FPS[fps];
    if (F.cur + 1 >= MAXF) return;
    rec_sheet(lx + ox, ly + oy);
    if (!(scr = SDL_GetWindowSurface(win))) return;
    char s[40];
    show_paper(ALL);
    dirty = (SDL_Rect){0, 0, 0, 0};
    box(scr, (SDL_Rect){196, 2, 151, 60}, NIGHT);
    disc(scr, 166, 31, 10, F.cur % 2 ? 0xe23c36 : 0xff9d9a);
    snprintf(s, sizeof s, F.cur + 1 >= MAXF ? "Film pieno!" : "Foglio %d", F.cur + 1);
    text(f20, s, 186, 19, WHITE, 0, 0);
    SDL_Rect r[2] = {{CX, CY, CW, CH}, {140, 2, 200, 60}};
    SDL_UpdateWindowSurfaceRects(win, r, 2);
}
static void release(void)
{
    if (!down) return;
    int was = drag_is;
    down = 0; drag_is = D_NONE;
    if (was == D_BOX) {
        if (moved) {
            SDL_Rect r = clip((SDL_Rect){(int)SDL_min(sx, lx), (int)SDL_min(sy, ly), (int)fabs(lx - sx) + 1, (int)fabs(ly - sy) + 1});
            if (!pick_box(r)) say("Qui non c'è niente da spostare");
        } else if (!pick_up((int)sx, (int)sy)) say("Clicca una cosa, o fai un riquadro");
    } else if (was == D_REC) {
        rec = 0;
        if (moved) { push(); say(F.cur + 1 >= MAXF ? "Il film è pieno: 60 fogli" : "Fatto! Premi Guarda"); }
    } else if (moved) {
        if (was == D_PAINT && tool == GOMMA) imm_gomma(&imm, mask, NULL);
        else if (was == D_PAINT || was == D_STRETCH) imm_segna(&imm, mask, paper);
        remember();
    } else if (was == D_MOVE && it.f && !it.ground && tool == SPOSTA) {         /* only a click: something else at this point, or the next picture below */
        SDL_Surface *d = drawn();
        int ink = ink_at(d ? d : paper, (int)sx, (int)sy, 4) >= 0, p = imm_qui(&imm, sx, sy);
        SDL_FreeSurface(d);
        if (ink || (p >= 0 && p != it.im)) { it.on = 0; pick_up((int)sx, (int)sy); }
    }
    draw();
}

/* ---------------------------------------------------------------- actions */
static void new_sheet(int same)
{
    if (F.n >= MAXF) { say("Il film è pieno: 60 fogli"); return; }
    if (same) {
        if (it.on && it.poses > 1) { it.pose = (it.pose + 1) % it.poses; copy(under, paper); stamp(); }     /* one more step of the walk */
    } else { SDL_FillRect(paper, NULL, 0); imm_vuota(&imm); it.on = 0; }
    memmove(&F.f[F.cur + 2], &F.f[F.cur + 1], (size_t)(F.n - F.cur - 1) * sizeof *F.f);
    F.n++; F.cur++;
    F.f[F.cur] = frame_of(paper);
    push();
}
static void remove_sheet(void)
{
    if (F.n < 2) { SDL_FillRect(paper, NULL, 0); imm_vuota(&imm); it.on = 0; remember(); return; }
    drop(F.f[F.cur]);
    memmove(&F.f[F.cur], &F.f[F.cur + 1], (size_t)(F.n - F.cur - 1) * sizeof *F.f);
    F.n--;
    go(SDL_min(F.cur, F.n - 1));
    push();
}
static void play(void)
{
    if (F.n < 2) { say("Aggiungi un altro foglio col segno +"); return; }
    it.on = 0; rec = 0; mode = CINEMA; playing = 1; shown = 0; toast_end = 0;
    next_at = SDL_GetTicks() + 1000 / FPS[fps];
}
static void set_tool(int t)
{
    tool = t; it.on = 0; rec = 0; toast_end = 0;
    mode = t == FORME ? PICK_SHAPE : t == PERSONAGGI ? PICK_HERO : t == SCRITTA ? WRITE : t == SFONDO ? BACK : DRAW;
    if (t == SFONDO) { picking_new = 0; tool = PENNELLO; }
    if (t == SPOSTA) say("Clicca una cosa, o fai un riquadro");
    if (t == SCRITTA) SDL_StartTextInput();
}
static int keep(void)                           /* "Salva": also packs the sheets that are still missing */
{
    int left = 0;
    for (int i = 0; i < F.n; i++) left += F.f[i]->pback != F.back;
    if (edited && !saved && F.n > 1) {
        if (left > 2) { say("Salvo il tuo film…"); draw(); }
        while (pack_one()) { }
    }
    return save();
}
static int may_leave(void)                      /* before closing, and before another film takes the place of this one */
{
    if (!started || saved || !edited || is_empty()) return 1;
    int a = chiedi_salva("Se salvi, ritrovi il film in I miei lavori.");
    if (a == SALVA) { if (keep()) return 1; say(FULL); }
    if (a == BUTTA) { bozza_via(); saved = 1; thrown = 1; }
    return a == BUTTA;
}
enum { DO_COPY, DO_CUT, DO_PASTE, DO_MORE, DO_TURN, DO_FLIP, DO_AWAY, DO_FRONT, DO_GROUND };
static void doing(int k, double x, double y, int near)
{
    int one = it.on;
    static const char *NONE = "Prima scegli una cosa con Sposta";
    rec = 0;
    if (k == DO_COPY) say(!copy_it() ? "Il foglio è vuoto" : one ? "Copiato! Con Ctrl + V lo incolli, anche su un altro foglio" : "Disegno copiato! Con Ctrl + V lo incolli");
    else if (k == DO_PASTE) paste_it(x, y, near);
    else if (!one) { if (k == DO_MORE) new_sheet(1); else say(NONE); }
    else if (k == DO_CUT) { if (copy_it()) { take_away(); say("Tagliato! Con Ctrl + V lo incolli"); } }
    else if (k == DO_MORE) { if (copy_it()) paste_it(0, 0, 1); }
    else if (k == DO_TURN) { SDL_Rect was = it_box(); it.turn = remainder(it.turn + M_PI / 4, 2 * M_PI); look(was); remember(); }
    else if (k == DO_FLIP) { it.flip = !it.flip; redo_it(); remember(); }
    else if (k == DO_AWAY) take_away();
    else if (it.f && !it.ground && k == DO_FRONT) to_front();
    else if (it.f && !it.ground && k == DO_GROUND) { to_ground(); say("Ora è lo sfondo di tutto il film"); }
}
static void right_button(int mx, int my)
{
    double x = mx - CX + .5, y = my - CY + .5;
    int i = at(mx, my);
    if (mode != DRAW) return;
    if (!on_paper(mx, my)) {
        if (i < 0 || items[i].kind != K_FRAME) return;
        if (items[i].arg != F.cur) go(items[i].arg);
        draw();
        const Voce v[] = {{IC_UGUALE, "Foglio uguale", "Ctrl D", 1}, {IC_NUOVO, "Foglio vuoto", NULL, 1}, {IC_TOGLI, "Togli il foglio", NULL, 1}};
        int k = menu_destro(mx, my, v, 3);
        if (k == 2) remove_sheet(); else if (k >= 0) { if (k == 0) it.on = 0; new_sheet(!k); }
        return;
    }
    rec = 0;
    if (!handle_on(mx, my) || it.ground) { it.on = 0; if (pick_up((int)x, (int)y)) tool = SPOSTA; }
    draw();
    int one = it.on;
    if (one && it.f) {
        static const int DO[] = {DO_COPY, DO_CUT, DO_PASTE, DO_MORE, DO_TURN, DO_FLIP, DO_FRONT, DO_GROUND, DO_AWAY};
        const Voce v[] = {{IC_COPIA, "Copia", "Ctrl C", 1}, {IC_TAGLIA, "Taglia", "Ctrl X", 1}, {IC_INCOLLA, "Incolla", "Ctrl V", appunti_c_e(NULL)}, {IC_UGUALE, "Fanne uno uguale", "Ctrl D", 1}, {IC_GIRA, "Gira", "R", 1}, {IC_SPECCHIO, "Dall’altra parte", NULL, 1},
            {IC_DAVANTI, "Mettila davanti", NULL, !it.ground}, {IC_DIETRO, "Usala come sfondo", NULL, !it.ground}, {IC_TOGLI, it.ground ? "Togli lo sfondo" : "Togli", "Canc", 1}};
        int k = menu_destro(mx, my, v, 9);
        if (k >= 0) doing(DO[k], x, y, 0);
        return;
    }
    const Voce v[] = {{IC_COPIA, one ? "Copia" : "Copia il disegno", "Ctrl C", one || !is_empty()}, {IC_TAGLIA, "Taglia", "Ctrl X", one}, {IC_INCOLLA, "Incolla", "Ctrl V", appunti_c_e(NULL)}, {IC_UGUALE, "Fanne uno uguale", "Ctrl D", one}, {IC_GIRA, "Gira", "R", one},
        {IC_SPECCHIO, "Dall’altra parte", NULL, one}, {IC_TOGLI, "Togli", "Canc", one}};
    int k = menu_destro(mx, my, v, 7);
    if (k >= 0) doing(k, x, y, 0);
}
static int my_cards(int x, int y)
{
    static const char *SAY[NTOOL] = {"Tieni premuto e muovi", "Come un pastello vero", "Cancella dove passi", "Riempie lo spazio che clicchi", "Trascina da un punto all’altro", "Scegline una, poi trascina", "Clicca una cosa: spostala, ingrandiscila, girala", "Si muovono da soli mentre registri", "Le parole, anche nel fumetto", "Resta uguale in tutto il film"};
    static const char *ASAY[4] = {"Copia il foglio, poi cambia qualcosa", "Aggiunge un foglio nuovo", "Annulla lo fa tornare", "Lo vedi sotto, chiaro"}, *AK[4] = {"+", NULL, NULL, NULL}, *BN[NBTN] = {"Esci", "Annulla", "Rifai", "Nuovo", "Apri", "Salva", "", "", ""};
    int i = at(x, y);
    if (i < 0 || mode != DRAW) return 0;
    Item t = items[i];
    if (t.kind == K_TOOL) aiuto_card(t.r, TOOL[t.arg], TNAME[t.arg], SAY[t.arg], NULL);
    else if (t.kind == K_MINE) aiuto_card(t.r, NULL, "Metti un’immagine", "Una foto, o un tuo lavoro", NULL);
    else if (t.kind == K_BTN) return card_barra(t.r, BN[t.arg], NULL);
    else if (t.kind == K_ACT) aiuto_card(t.r, NULL, AHINT[t.arg], ASAY[t.arg], AK[t.arg]);
    else if (t.kind == K_SIZE) aiuto_card(t.r, NULL, "Quanto è grosso", "Il tratto e la gomma", NULL);
    else if (t.kind == K_PLAY) aiuto_card(t.r, NULL, "Guarda", "Fa partire il tuo film", "Spazio");
    else if (t.kind == K_REC) aiuto_card(t.r, NULL, "Registra", "Poi trascina: il film si fa da solo", NULL);
    else if (t.kind == K_FLIP) aiuto_card(t.r, NULL, "Specchio", "Si gira dall’altra parte", NULL);
    else return 0;
    return 1;
}
static int press(int i)                         /* returns 0 to leave the app */
{
    int pick = mode == PICK_SHAPE || mode == PICK_HERO || mode == WRITE;
    if (i < 0 || i >= nitems) { if (pick) mode = DRAW; return 1; }
    Item a = items[i];
    if (pick && a.kind != K_SHAPE && a.kind != K_HERO && a.kind != K_TAB && a.kind != K_MINE && a.kind != K_STYLE && a.kind != K_PUT) mode = DRAW;
    if (a.kind != K_REC) rec = 0;
    switch (a.kind) {
    case K_TOOL: set_tool(a.arg); break;
    case K_SIZE: size = a.arg; it.on = 0; if (tool >= SPOSTA) tool = PENNELLO; break;
    case K_COLOR: color = COL[a.arg]; it.on = 0; if (tool == GOMMA || tool == SPOSTA || tool == PERSONAGGI) tool = PENNELLO; break;
    case K_SHAPE: shape = a.arg % 5; filled = a.arg / 5; mode = DRAW; break;
    case K_TAB: tab = a.arg; break;
    case K_HERO: bring(a.arg); mode = DRAW; stamp(); remember(); say(HERO[a.arg].poses ? "Premi Registra e trascinalo!" : "Trascinalo dove vuoi"); break;
    case K_STYLE: balloon = a.arg; break;
    case K_PUT: if (!*words) say("Prima scrivi qualcosa!"); else { mode = DRAW; make_words(); stamp(); remember(); *words = 0; } break;
    case K_BACK:
        if (picking_new) { blank(a.arg); say("Disegna, o scegli un personaggio"); }
        else if (a.arg != F.back) { load_back(a.arg); push(); }
        mode = DRAW;
        break;
    case K_MINE: case K_OWN: {
        char n[256];
        int ok = 0;
        it.on = 0;
        if (!scegli_lavoro(n, sizeof n, a.kind == K_MINE ? L_IMMAGINI : L_IMMAGINI | L_PRIMA, a.kind == K_MINE ? "Da mettere nel film" : "Scegli lo sfondo")) break;
        if (a.kind == K_MINE) { if ((ok = bring_work(n))) { mode = DRAW; tool = SPOSTA; say(MANO_DETTO); } }
        else {
            SDL_Surface *c = prendi_immagine(n);
            Foto *f = c ? foto_nuova(c) : NULL;
            if (f) { ok = 1; if (picking_new) blank(0); fill_ground(f); foto_lascia(f); push(); mode = DRAW; tool = SPOSTA; choose_ground(); say(MANO_DETTO); }
        }
        if (!ok) say("Qui dentro non c’è niente da usare");
    } break;
    case K_DEMO: make_demo(); demo = 1; mode = DRAW; play(); break;
    case K_WORK: open_work(works[a.arg].name); break;
    case K_FRAME: go(a.arg); break;
    case K_ACT:
        if (a.arg == 0) new_sheet(1);
        else if (a.arg == 1) new_sheet(0);
        else if (a.arg == 2) remove_sheet();
        else { velina = !velina; say(velina ? "Vedi il foglio di prima, chiaro" : "Il foglio di prima è nascosto"); }
        break;
    case K_REC:
        rec = !rec;
        if (rec && F.cur + 1 >= MAXF) { rec = 0; say("Il film è pieno: 60 fogli"); }
        else if (rec) say("Ora trascinalo: ogni passo è un foglio");
        break;
    case K_FLIP: it.flip = !it.flip; redo_it(); remember(); break;
    case K_PLAY: play(); break;
    case K_PAUSE: playing = !playing; next_at = SDL_GetTicks(); break;
    case K_SPEED: if (fps != a.arg) { fps = a.arg; if (!only_play && (edited || *name)) changed(); } break;
    case K_BTN: switch (a.arg) {
        case B_ESCI: if (may_leave()) return 0; break;
        case B_ANNULLA: undo_step(-1); break;
        case B_RIFAI: undo_step(1); break;
        case B_NUOVO: if (!may_leave()) break; picking_new = 1; mode = BACK; toast_end = 0; break;
        case B_APRI: if (!may_leave()) break; load_works(is_film); page = 0; mode = OPEN; toast_end = 0; thumb_page(); break;
        case B_SALVA: if (!edited && !*name) say("Prima disegna qualcosa!"); else say(keep() ? "Salvato in I miei lavori" : FULL); break;
        case B_INDIETRO: if (thrown) { changed(); thrown = 0; }     /* back to the film after all */
            if (only_play) return 0;
            if (mode == CINEMA) go(playing ? F.cur : shown);
            mode = started ? DRAW : BACK;
            if (demo) { demo = 0; say("Cambialo come vuoi!"); } break;
        case B_PRIMA: page--; thumb_page(); break;
        case B_DOPO: page++; thumb_page(); break;
    } break;
    }
    if (mode != WRITE) SDL_StopTextInput();
    return 1;
}
static int press_kind(int kind, int arg)
{
    for (int i = 0; i < nitems; i++) if (items[i].kind == kind && items[i].arg == arg) return press(i);
    return 1;
}
static int key(SDL_KeyboardEvent *k)
{
    SDL_Keycode s = k->keysym.sym;
    if (kit_key(k)) return 1;
    if (down) return 1;
    int ctrl = k->keysym.mod & KMOD_CTRL;
    if (s == SDLK_ESCAPE && !k->repeat) {
        if (mode == DRAW && it.on) { it.on = 0; rec = 0; return 1; }
        if (mode == PICK_SHAPE || mode == PICK_HERO || mode == WRITE) { mode = DRAW; SDL_StopTextInput(); return 1; }
        return press_kind(K_BTN, mode == DRAW || (mode == BACK && !started) ? B_ESCI : B_INDIETRO);
    }
    if (mode == WRITE) {
        size_t n = strlen(words);
        if (s == SDLK_BACKSPACE && n) { do n--; while (n && (words[n] & 0xC0) == 0x80); words[n] = 0; }
        if (s == SDLK_RETURN || s == SDLK_KP_ENTER) return press_kind(K_PUT, 0);
        return 1;
    }
    if (mode == CINEMA) {
        if (s == SDLK_SPACE && !k->repeat) press_kind(K_PAUSE, 0);
        if ((s == SDLK_LEFT || s == SDLK_RIGHT) && !playing) shown = (shown + (s == SDLK_LEFT ? F.n - 1 : 1)) % F.n;
        return 1;
    }
    if (mode != DRAW) return 1;
    if (ctrl) switch (s) {
        case SDLK_z: undo_step(k->keysym.mod & KMOD_SHIFT ? 1 : -1); return 1;
        case SDLK_y: undo_step(1); return 1;
        case SDLK_s: return press_kind(K_BTN, B_SALVA);
        case SDLK_n: return k->repeat ? 1 : press_kind(K_BTN, B_NUOVO);
        case SDLK_o: return k->repeat ? 1 : press_kind(K_BTN, B_APRI);
        case SDLK_c: case SDLK_x: case SDLK_v: case SDLK_d: if (!k->repeat) doing(s == SDLK_c ? DO_COPY : s == SDLK_x ? DO_CUT : s == SDLK_v ? DO_PASTE : DO_MORE, 0, 0, 1); return 1;
        default: return 1;
    }
    int dx = s == SDLK_RIGHT ? 1 : s == SDLK_LEFT ? -1 : 0, dy = s == SDLK_DOWN ? 1 : s == SDLK_UP ? -1 : 0;
    if (it.on && (dx || dy)) { SDL_Rect was = it_box(); Riquadro q = quad(); q.x += dx * 4; q.y += dy * 4; from_quad(&q, it.k); look(was); remember_same(); }
    else if (dx) go(F.cur + dx);
    if (s == SDLK_SPACE && !k->repeat) play();
    if (s == SDLK_PLUS || s == SDLK_KP_PLUS) new_sheet(1);
    if (s == SDLK_DELETE && it.on) take_away();
    if (s == SDLK_r && !k->repeat) doing(DO_TURN, 0, 0, 1);
    return 1;
}

/* ---------------------------------------------------------------- the "?" */
static void help_tips(void)
{
    if (mode == CINEMA) {
        aiuto_say("Ecco il tuo film.");
        aiuto_item(K_PAUSE, -1, "Ferma il film e lo fa ripartire.");
        aiuto_item(K_SPEED, -1, "Quanto è veloce il film.");
        aiuto_key("Spazio", "ferma e riparte");
        aiuto_key("Frecce", "a film fermo, un foglio avanti o indietro");
    } else if (mode == OPEN) { aiuto_say("Clicca un film per riaprirlo e continuarlo."); aiuto_key("Clic", "apre il film"); }
    else if (mode == BACK) {
        aiuto_example("cartoni_esempio0 cartoni_esempio1 cartoni_esempio2 cartoni_esempio3", "Qui fai i tuoi cartoni animati: tanti fogli quasi uguali, uno dopo l’altro.");
        aiuto_say("Prima scegli lo sfondo. Resta uguale in tutto il film.");
        aiuto_item(K_OWN, -1, "Un tuo lavoro come sfondo:\n@ic_casa La tua casa|fai la foto in Architetto\n@ic_matita Un tuo disegno|o una foto, anche dal telefono");
        aiuto_item(K_DEMO, -1, "Guarda un film già pronto, e poi cambialo come vuoi.");
        if (picking_new) aiuto_item(K_BTN, B_APRI, "Riapre un film che hai salvato.");
        aiuto_key("Clic", "sceglie lo sfondo");
    } else if (mode == DRAW || mode == PICK_HERO) {
        aiuto_first("fogli");
        if (mode == PICK_HERO) {
            aiuto_item(K_TAB, 0, "Questi muovono le gambe, le ali o le ruote mentre registri.");
            aiuto_item(K_MINE, 0, "Mette nel film un tuo disegno, o una foto.");
            return;
        }
        aiuto_item(K_FRAME, -1, "Questi sono i fogli del film, in ordine.");
        aiuto_item(K_TOOL, PERSONAGGI, "Scegli un personaggio, o un disegno fatto da te. Poi premi Registra in alto e trascinalo: il film si fa da solo!");
        aiuto_item(K_ACT, 0, "Oppure fallo a mano: copia il foglio e cambia qualcosa, un poco alla volta.");
        aiuto_item(K_ACT, -1, "Uguale|copia il foglio\nVuoto|aggiunge un foglio nuovo\nCestino|toglie il foglio\nVelina|mostra, chiaro, il foglio di prima");
        aiuto_item(K_TOOL, -1, "Per disegnare:\n@t_pennello Pennello|e pastello, gomma, secchiello\n@t_forme Forme|e linee dritte\n@cartoni_t_sposta Sposta|clicca una cosa e trascinala\n@cartoni_t_scritta Scritte|anche nel fumetto\n@cartoni_t_sfondo Sfondo|un posto pronto, o la tua casa: anche lei si sposta");
        aiuto_item(K_MINE, 1, "Mette sul foglio un’immagine:\n@ic_immagine Una foto|anche quella mandata dal telefono\n@ic_matita Un tuo lavoro|disegni, case, bandiere\n@cartoni_t_sposta Poi Sposta|trascinala, i punti gialli cambiano misura, il punto verde la gira");
        aiuto_item(K_PLAY, -1, "Guarda il film.");
        aiuto_item(K_BTN, B_SALVA, "Ricordati di salvare! Poi trovi il film in I miei lavori.");
        aiuto_key("Trascina", "disegna o sposta");
        aiuto_key("Tasto destro", "apre il menu: copia, incolla, gira, togli");
        aiuto_key("Rotella", "cambia foglio, o ingrandisce la cosa scelta");
        aiuto_key("Frecce", "cambiano foglio, o spostano la cosa scelta");
        aiuto_key("Spazio", "guarda il film");
        aiuto_key("+", "copia il foglio");
        aiuto_key("Ctrl + C", "copia");
        aiuto_key("Ctrl + X", "taglia");
        aiuto_key("Ctrl + V", "incolla, anche da altri programmi");
        aiuto_key("Ctrl + D", "ne fa uno uguale");
        aiuto_key("R", "gira la cosa scelta");
        aiuto_key("Canc", "toglie la cosa scelta");
        aiuto_key("Ctrl + Z", "annulla");
        aiuto_key("Ctrl + Y", "rifà");
        aiuto_key("Ctrl + S", "salva");
        aiuto_key("Ctrl + N", "film nuovo");
        aiuto_key("Ctrl + O", "apre un film");
        aiuto_key("Esc", "lascia la cosa scelta, poi chiude");
    }
}

/* cartoni                     the app
   cartoni "Cartone 1.png"     only plays this film of "I miei lavori"; Indietro ends the program. Ends with 2 when it can't be opened. */
int main(int argc, char **argv)
{
    char s[60];
    only_play = argc > 1;
    if (only_play) setenv("EEE_NOTOUR", "1", 1);
    kit_start("Cartoni animati");
    aiuto_tell = help_tips; aiuto_cards = my_cards;
    times = getenv("EEE_TIMES") != NULL;
    paper = layer(CW, CH); under = layer(CW, CH); view = layer(CW, CH);
    f44 = font("Rubik-Bold", 44);
    for (int i = 0; i < NTOOL; i++) tools[i] = pic(TOOL[i]);
    for (int i = 0; i < 10; i++) { snprintf(s, sizeof s, "t_f_%s_%d", SHAPE[i % 5], i / 5); shapes[i % 5][i / 5] = pic(s); }
    for (int i = 0; i < NBTN; i++) { btn[i][0] = pic(BTN[i]); snprintf(s, sizeof s, "%s_f", BTN[i]); btn[i][1] = pic(s); }
    for (int i = 0; i < NICON; i++) { snprintf(s, sizeof s, "cartoni_%s", ICON[i]); icon[i] = pic(s); }
    for (int i = 0; i < NBACK; i++) { snprintf(s, sizeof s, "cartoni_f_%s_s", BACKS[i]); minis[i] = pic(s); }
    for (int i = 0; i < NHERO; i++) {
        snprintf(s, sizeof s, HERO[i].poses ? "cartoni_p_%s%d" : "s_%s", HERO[i].name, i == 13 ? 2 : i == 7 ? 1 : 0);
        SDL_Surface *b = pic(s);
        heroes[i] = smaller(b, 64, 64);
        SDL_FreeSurface(b);
    }
    tile = pic("tile"); tile_h = pic("tile_h"); tile_on = pic("tile_on"); sign = pic("cartoni_cartello");
    card = pic("card"); card_f = pic("card_f"); bg_plain = pic("bg_plain");
    for (int i = 0; i < 128 * 128; i++) { int v = 70 + rand() % 330; grain[i] = (Uint8)SDL_min(255, v); }     /* paper grain for the crayon */
    arrow = SDL_GetDefaultCursor();
    SDL_StopTextInput();
    printf("cartoni ready after %u ms\n", SDL_GetTicks());
    fflush(stdout);
    char file[256], had[256];
    if (only_play) {
        if (!open_work(nome_dato(argv[1]))) return 2;
        mode = CINEMA; playing = F.n > 1; shown = 0; next_at = SDL_GetTicks() + 1000 / FPS[fps];
    } else if (bozza_c_e(file, had)) {                 /* the film that was open when the light went out */
        bozza_dentro();
        int ok = open_work(file);
        bozza_fuori();
        if (ok) { snprintf(name, sizeof name, "%s", had); changed(); drafted = 1; say("Ecco il film che avevi lasciato"); }
        else bozza_via();
    }
    draw();
    for (;;) {
        SDL_Event ev;
        int again = 0, wait = 400;
        Uint32 t = SDL_GetTicks();
        if ((mode == CINEMA && playing) || drag_is == D_REC) wait = drag_is == D_REC && !moved ? 20 : SDL_TICKS_PASSED(t, next_at) ? 0 : (int)(next_at - t);
        int got = SDL_WaitEventTimeout(&ev, wait);
        if (got) do switch (ev.type) {
            case SDL_QUIT:                      /* the time is over: no questions, the hidden draft keeps the film */
                if (down) { int m = moved; down = 0; if (m && drag_is == D_REC) push(); else if (m && drag_is != D_BOX) remember(); }
                draft();
                return 0;
            case SDL_WINDOWEVENT: again = 1; break;
            case SDL_KEYDOWN: if (!key(&ev.key)) return 0; again = 1; break;
            case SDL_TEXTINPUT:
                if (mode == WRITE) {
                    int w = 0;
                    size_t n = strlen(words);
                    if (n + strlen(ev.text.text) < sizeof words) strcat(words, ev.text.text);
                    TTF_SizeUTF8(f28, words, &w, NULL);
                    if (w > 470) words[n] = 0;
                    again = 1;
                }
                break;
            case SDL_MOUSEMOTION:
                if (down) { drag(ev.motion.x, ev.motion.y); break; }
                pointer(ev.motion.x, ev.motion.y);
                { int h = at(ev.motion.x, ev.motion.y); if (h != hover) { hover = h; again = 1; } }
                break;
            case SDL_MOUSEWHEEL:
                if (mode != DRAW || down || !ev.wheel.y) break;
                int mx, my;
                SDL_GetMouseState(&mx, &my);
                if (it.on && !rec && on_paper(mx, my)) {        /* the chosen thing gets bigger or smaller */
                    SDL_Rect was = it_box();
                    Riquadro q = quad();
                    double k = mano_zoom(&q, ev.wheel.y, 16, most());
                    from_quad(&q, it.k * k); look(was); remember_same();
                } else go(F.cur + (ev.wheel.y < 0 ? 1 : -1));
                again = 1;
                break;
            case SDL_MOUSEBUTTONDOWN:
                if (ev.button.button == SDL_BUTTON_RIGHT && !down) { right_button(ev.button.x, ev.button.y); draw(); hover = at(ev.button.x, ev.button.y); again = 1; break; }
                if (ev.button.button != SDL_BUTTON_LEFT || down) break;
                if (on_paper(ev.button.x, ev.button.y)) press_paper(ev.button.x, ev.button.y);
                else {
                    if (!press(at(ev.button.x, ev.button.y))) return 0;
                    draw();                     /* the buttons may have changed place */
                    hover = at(ev.button.x, ev.button.y);
                    pointer(ev.button.x, ev.button.y);
                    again = 1;
                }
                break;
            case SDL_MOUSEBUTTONUP: if (ev.button.button == SDL_BUTTON_LEFT) release(); break;
        } while (SDL_PollEvent(&ev));
        if (drag_is == D_REC) { rec_tick(); continue; }
        if (toast_end && SDL_TICKS_PASSED(SDL_GetTicks(), toast_end)) { toast_end = 0; again = 1; }
        if (mode == CINEMA && playing && !again && SDL_TICKS_PASSED(SDL_GetTicks(), next_at)) {
            t = SDL_GetTicks();
            if ((scr = SDL_GetWindowSurface(win))) {
                show_film((shown + 1) % F.n);
                counter();
                if (toast_end) draw_toast(W / 2, 424);
                SDL_Rect r[2] = {{SX, SY, SW, SH}, {640, 6, 152, 52}};
                SDL_UpdateWindowSurfaceRects(win, r, 2);
            }
            next_at += 1000 / FPS[fps];
            if (SDL_TICKS_PASSED(SDL_GetTicks(), next_at)) next_at = SDL_GetTicks() + 5;
            if (times && !shown) { printf("film picture %u ms\n", SDL_GetTicks() - t); fflush(stdout); }
        }
        if (!got && !down && !playing && edited && !saved && SDL_TICKS_PASSED(SDL_GetTicks(), changed_at + 3000)) {      /* nobody is drawing: a sheet at a time for the file, so that "Salva" is quick */
            if (!drafted && SDL_TICKS_PASSED(SDL_GetTicks(), changed_at + 6000)) { if (!draft()) { say(FULL); again = 1; } }
            else pack_one();
        }
        if (mode != CINEMA) playing = 0;
        if (again && !down) draw(); else flush();
    }
}
