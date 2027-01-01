/* cartoni-gif: a film of "Cartoni animati" as an animated GIF, for phones and USB sticks.
       cartoni-gif "Cartone 1.png" "Cartone 1.gif"
   Ends with 0 when the GIF is there, 1 when it can't be written, 2 when the file is not a (whole) film. Opens no window.
   The GIF is written next to its place and moved there at the end, so it is never half a file.
   One table of 255 colours for the whole film; every picture holds only what changed since the one before. */
#include <SDL.h>
#include <SDL_image.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define CW 560                                  /* as in cartoni.c, with the head of the film and the names of the backgrounds */
#define CH 328
#define NPIX (CW * CH)
#define MARK "EEEFILM1"
#define NBACK 8
typedef struct { Uint32 version, w, h, n, cur, back, fps, len; } Head;
static const char *BACKS[NBACK] = {"bianco", "prato", "citta", "mare", "neve", "castello", "spazio", "palco"};
static const int FPS[3] = {4, 8, 12};

static Uint32 sheet[NPIX], back[NPIX];
static Uint8 now[NPIX], old[NPIX], out[NPIX], touched[NPIX];    /* colours by number */
static int fine;                                /* a photo or drawing as background: its shades need a grain */

static Uint32 over(Uint32 b, Uint32 t)          /* t (times its alpha) on top of b */
{
    unsigned a = t >> 24, r = 256 - a - (a >> 7);
    if (a == 255) return t;
    if (!t) return b;
    return t + (((b & 0xff00ff) * r >> 8 & 0xff00ff) | ((b >> 8 & 0xff00ff) * r & 0xff00ff00));
}

/* the next sheet: runs of "as in the sheet before", "all one colour" and "as written" (see pack_runs in cartoni.c) */
static int next_sheet(const Uint8 *d, size_t len, size_t *at, Uint32 *p, int first)
{
    int i = 0;
    memset(touched, 0, sizeof touched);
    while (i < NPIX) {
        Uint32 h, c;
        if (*at + 4 > len) return 0;
        memcpy(&h, d + *at, 4); *at += 4;
        Uint32 n = h >> 2, kind = h & 3;
        if (!n || n > (Uint32)(NPIX - i) || kind > 2 || (!kind && first)) return 0;
        size_t need = !kind ? 0 : kind == 1 ? 4 : (size_t)n * 4;
        if (*at + need > len) return 0;
        if (kind == 2) memcpy(p + i, d + *at, need);
        else if (kind) { memcpy(&c, d + *at, 4); for (Uint32 k = 0; k < n; k++) p[i + k] = c; }
        if (kind) memset(touched + i, 1, n);
        *at += need; i += (int)n;
    }
    return 1;
}

/* ---------------------------------------------------------------- 255 colours out of all: the box with the most to gain is cut in two */
typedef struct { Uint32 n, r, g, b; } Bin;      /* a cell of 8 x 8 x 8 colours: how many pixels, and their sums */
static Bin bin[32768];
static Uint16 cell[32768];
static Uint8 table[768], near_[32768], known[32768];
static int ntable, axis;
static int channel(int c, int a) { return a == 0 ? c >> 10 : a == 1 ? c >> 5 & 31 : c & 31; }
static int by_axis(const void *a, const void *b) { int d = channel(*(const Uint16 *)a, axis) - channel(*(const Uint16 *)b, axis); return d ? d : *(const Uint16 *)a - *(const Uint16 *)b; }
static void count(Uint32 c)
{
    Bin *b = &bin[(c >> 9 & 0x7c00) | (c >> 6 & 0x3e0) | (c >> 3 & 31)];
    if (b->n > 8000000) return;                 /* the sums must fit */
    b->n++; b->r += c >> 16 & 255; b->g += c >> 8 & 255; b->b += c & 255;
}
typedef struct { int from, to, axis; double gain; } Box;
static void measure(Box *x)
{
    double n = 0, wide = 0;
    int lo[3] = {31, 31, 31}, hi[3] = {0, 0, 0};
    static const double W[3] = {1.2, 1.5, 1};   /* the eye sees green best */
    for (int i = x->from; i < x->to; i++) { n += bin[cell[i]].n; for (int a = 0; a < 3; a++) { int v = channel(cell[i], a); if (v < lo[a]) lo[a] = v; if (v > hi[a]) hi[a] = v; } }
    for (int a = 0; a < 3; a++) if ((hi[a] - lo[a]) * W[a] > wide) { wide = (hi[a] - lo[a]) * W[a]; x->axis = a; }
    x->gain = wide * wide * SDL_sqrt(n);
}
static void make_table(void)
{
    static Box box[255];
    int n = 0, nbox = 1;
    for (int i = 0; i < 32768; i++) if (bin[i].n) cell[n++] = (Uint16)i;
    box[0] = (Box){0, n, 0, 0}; measure(&box[0]);
    while (nbox < 255) {
        int k = 0, m;
        double half = 0, sum = 0;
        for (int i = 1; i < nbox; i++) if (box[i].gain > box[k].gain) k = i;
        if (box[k].gain <= 0) break;            /* every cell has its own colour */
        Box *b = &box[k];
        axis = b->axis;
        qsort(cell + b->from, (size_t)(b->to - b->from), sizeof *cell, by_axis);
        for (int i = b->from; i < b->to; i++) half += bin[cell[i]].n;
        for (m = b->from; m < b->to - 1 && sum + bin[cell[m]].n <= half / 2; m++) sum += bin[cell[m]].n;
        if (m == b->from) m++;
        box[nbox] = (Box){m, b->to, 0, 0}; b->to = m;
        measure(b); measure(&box[nbox++]);
    }
    for (int k = 0; k < nbox; k++) {
        double r = 0, g = 0, b = 0, t = 0;
        for (int i = box[k].from; i < box[k].to; i++) { Bin *c = &bin[cell[i]]; t += c->n; r += c->r; g += c->g; b += c->b; }
        if (t < 1) t = 1;
        table[k * 3] = (Uint8)(r / t + .5); table[k * 3 + 1] = (Uint8)(g / t + .5); table[k * 3 + 2] = (Uint8)(b / t + .5);
    }
    ntable = nbox;
}
static Uint8 number(Uint32 c)                   /* the nearest colour of the table */
{
    int i = (c >> 9 & 0x7c00) | (c >> 6 & 0x3e0) | (c >> 3 & 31);
    if (!known[i]) {
        int r = bin[i].n ? (int)(bin[i].r / bin[i].n) : (int)(c >> 16 & 255), g = bin[i].n ? (int)(bin[i].g / bin[i].n) : (int)(c >> 8 & 255), b = bin[i].n ? (int)(bin[i].b / bin[i].n) : (int)(c & 255), best = 1 << 30;
        for (int k = 0; k < ntable; k++) {
            int x = r - table[k * 3], y = g - table[k * 3 + 1], z = b - table[k * 3 + 2], d = 3 * x * x + 4 * y * y + 2 * z * z;
            if (d < best) { best = d; near_[i] = (Uint8)k; }
        }
        known[i] = 1;
    }
    return near_[i];
}
static Uint32 grain(Uint32 c, int i)            /* the same grain in every picture, so that nothing flickers */
{
    static const int D[16] = {-7, 1, -5, 3, 5, -3, 7, -1, -4, 4, -6, 2, 8, 0, 6, -2};
    int d = D[(i / CW & 3) << 2 | (i % CW & 3)], r = (int)(c >> 16 & 255) + d, g = (int)(c >> 8 & 255) + d, b = (int)(c & 255) + d;
    return (Uint32)SDL_clamp(r, 0, 255) << 16 | (Uint32)SDL_clamp(g, 0, 255) << 8 | (Uint32)SDL_clamp(b, 0, 255);
}

/* ---------------------------------------------------------------- writing */
static FILE *f;
static Uint8 block[256];
static int nblock, nbits;
static Uint32 bits;
static void put16(int v) { fputc(v & 255, f); fputc(v >> 8 & 255, f); }
static void code(int c, int size)
{
    bits |= (Uint32)c << nbits; nbits += size;
    while (nbits >= 8) {
        block[++nblock] = (Uint8)bits; bits >>= 8; nbits -= 8;
        if (nblock == 255) { block[0] = 255; fwrite(block, 1, 256, f); nblock = 0; }
    }
}
static void squeeze(const Uint8 *p, int n)      /* LZW */
{
    enum { CLEAR = 256, END = 257, SIZE = 8192 };
    static Uint32 key[SIZE];
    static Uint16 val[SIZE];
    int size = 9, next = 258, had = p[0];
    fputc(8, f);
    nblock = nbits = 0; bits = 0;
    memset(key, 255, sizeof key);
    code(CLEAR, size);
    for (int i = 1; i < n; i++) {
        Uint32 k = (Uint32)had << 8 | p[i], h = (k * 2654435761u) >> 19;
        while (key[h] != 0xffffffffu && key[h] != k) h = (h + 1) & (SIZE - 1);
        if (key[h] == k) { had = val[h]; continue; }
        code(had, size);
        had = p[i];
        if (next < 4096) {
            if (next == 1 << size) size++;
            key[h] = k; val[h] = (Uint16)next++;
        } else { code(CLEAR, size); size = 9; next = 258; memset(key, 255, sizeof key); }
    }
    code(had, size);
    if (next == 1 << size && size < 12) size++;     /* the reader has made one more by now */
    code(END, size);
    if (nbits) code(0, 8 - nbits);
    if (nblock) { block[0] = (Uint8)nblock; fwrite(block, 1, (size_t)nblock + 1, f); }
    fputc(0, f);
}
/* one picture: p is w wide from (x,y); 255 is "as before" */
static void picture(int x, int y, int w, int h, int time)
{
    fwrite("\x21\xf9\x04\x05", 1, 4, f); put16(time); fputc(255, f); fputc(0, f);
    fputc(0x2c, f); put16(x); put16(y); put16(w); put16(h); fputc(0, f);
    squeeze(out, w * h);
}

int main(int argc, char **argv)
{
    static char tmp[4096], art[1024];
    Uint8 mark[8];
    Head h;
    if (argc != 3 || snprintf(tmp, sizeof tmp, "%s.%d.tmp", argv[2], (int)getpid()) >= (int)sizeof tmp) { fprintf(stderr, "cartoni-gif film.png film.gif\n"); return 2; }
    FILE *in = fopen(argv[1], "rb");
    int ok = in && !fseek(in, -8 - (long)sizeof h, SEEK_END) && fread(&h, sizeof h, 1, in) == 1 && fread(mark, 1, 8, in) == 8 && !memcmp(mark, MARK, 8);
    ok = ok && h.version == 1 && h.w == CW && h.h == CH && h.n >= 1 && h.n <= 60 && h.back <= NBACK && h.fps < 3 && h.len < 100u << 20;
    Uint8 *d = ok ? malloc((size_t)h.len + 1) : NULL;
    ok = d && !fseek(in, -8 - (long)sizeof h - (long)h.len, SEEK_END) && fread(d, 1, h.len, in) == h.len;
    if (in) fclose(in);
    if (!ok) { fprintf(stderr, "%s is not a film\n", argv[1]); return 2; }

    /* first the background, which may be at the end of the film, and all the colours */
    size_t at = 0;
    if (h.back == NBACK) {
        fine = 1;
        for (Uint32 i = 0; i < h.n; i++) if (!next_sheet(d, h.len, &at, sheet, !i)) ok = 0;
        ok = ok && next_sheet(d, h.len, &at, back, 1);
    } else {
        const char *e = getenv("EEE_DIR");
        snprintf(art, sizeof art, "%s/art/cartoni_f_%s.png", e ? e : "/usr/local/lib/eee", BACKS[h.back]);
        SDL_Surface *s = IMG_Load(art), *c = s ? SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ARGB8888, 0) : NULL;
        if (!c || c->w != CW || c->h != CH) { fprintf(stderr, "%s: %s\n", art, SDL_GetError()); return 1; }
        for (int y = 0; y < CH; y++) memcpy(back + y * CW, (Uint8 *)c->pixels + y * c->pitch, CW * 4);
        SDL_FreeSurface(s); SDL_FreeSurface(c);
    }
    if (ok) for (int i = 0; i < NPIX; i++) { if (fine) back[i] = grain(back[i], i); count(back[i]); }
    at = 0;
    for (Uint32 i = 0; ok && i < h.n; i++) {
        ok = next_sheet(d, h.len, &at, sheet, !i);
        for (int k = 0; ok && k < NPIX; k++) if (touched[k] && sheet[k]) count(over(back[k], sheet[k]));
    }
    if (!ok) { fprintf(stderr, "%s is damaged\n", argv[1]); return 2; }
    make_table();

    f = fopen(tmp, "wb");
    if (!f) { fprintf(stderr, "%s: %s\n", tmp, strerror(errno)); return 1; }
    fwrite("GIF89a", 1, 6, f); put16(CW); put16(CH); fputc(0xf7, f); fputc(0, f); fputc(0, f);
    fwrite(table, 1, 768, f);
    fwrite("\x21\xff\x0bNETSCAPE2.0\x03\x01\x00\x00\x00", 1, 19, f);      /* again and again */
    int x0 = 0, y0 = 0, x1 = CW - 1, y1 = CH - 1, waiting = 0, begun = 0, gone = 0;
    at = 0;
    for (Uint32 i = 0; i <= h.n; i++) {
        int a = CW, b = CH, c = -1, e = -1;
        if (i < h.n) {
            next_sheet(d, h.len, &at, sheet, !i);
            for (int k = 0; k < NPIX; k++) if (touched[k]) now[k] = number(over(back[k], sheet[k]));
            for (int y = 0; y < CH; y++) if (!i || memcmp(now + y * CW, old + y * CW, CW)) {
                int l = 0, r = CW - 1;
                if (i) { while (now[y * CW + l] == old[y * CW + l]) l++; while (now[y * CW + r] == old[y * CW + r]) r--; }
                if (l < a) a = l;
                if (r > c) c = r;
                if (y < b) b = y;
                e = y;
            }
        }
        if (i && (c >= 0 || i == h.n)) {        /* the picture that was waiting is complete: now its time is known */
            int end = (int)((i * 200 + FPS[h.fps]) / (2 * FPS[h.fps]));       /* hundredths of a second from the start */
            picture(x0, y0, x1 - x0 + 1, y1 - y0 + 1, end - gone);
            gone = end; begun++;
        }
        if (c < 0) continue;                    /* nothing has moved: the last picture stays longer */
        x0 = a; y0 = b; x1 = c; y1 = e; waiting = 0;
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { int k = y * CW + x; out[waiting++] = i && now[k] == old[k] ? 255 : now[k]; }
        memcpy(old, now, NPIX);
    }
    fputc(0x3b, f);
    ok = !ferror(f) && !fflush(f) && !fsync(fileno(f));
    ok = !fclose(f) && ok && !rename(tmp, argv[2]);
    if (!ok) { fprintf(stderr, "%s: %s\n", argv[2], strerror(errno)); unlink(tmp); return 1; }
    free(d);
    if (getenv("EEE_TIMES")) fprintf(stderr, "%u sheets, %d pictures, %d colours\n", h.n, begun, ntable);
    return 0;
}
