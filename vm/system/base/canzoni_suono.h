/* canzoni_suono.h: how a song of Canzoni is kept and how it sounds. Used by canzoni.c and by eee-mp3.c. */
#ifndef CANZONI_SUONO_H
#define CANZONI_SUONO_H
#include "batteria.h"
#include <string.h>
#define NR 10                                   /* rows: Do ... Mi, ten steps up */
#define NS 16                                   /* steps in a piece: two bars of eighths */
#define NP 8                                    /* pieces in a song */
#define NC 4                                    /* chords in a piece, one every 4 steps */
#define NINST 8
#define NVOICE 26
#define NPART 18
#define NFLY 40
#define NACC 4
typedef struct { Uint8 len[2][NR][NS], chord[NC]; char words[68]; } Piece;      /* len 0 = no note begins here */
typedef struct { Sint32 tempo, n; Uint8 inst[2], acc, beat; Uint16 on[NI]; Uint16 zero; char title[44]; Piece p[NP]; } Song;
static const int PITCH[NR] = {60, 62, 64, 65, 67, 69, 71, 72, 74, 76};
static const int ROOT[7] = {0, 0, 2, 4, 5, 7, 9}, MINOR[7] = {0, 0, 1, 1, 0, 0, 1};

/* order: Cassa, Rullante, Charleston, Battimani, Tom, Campanaccio, Piatto; two steps of the drums for each step of the grid */
#define NBEAT 8
static const struct { const char *name, *p[NI]; } BEAT[NBEAT + 1] = {
    {"Nessuno", {""}},
    {"Pop", {"x.......x.......", "....x.......x...", "x.x.x.x.x.x.x.x."}},
    {"Rock", {"x.......x.x.....", "....x.......x...", "x.x.x.x.x.x.x.x.", "", "", "", "x..............."}},
    {"Disco", {"x...x...x...x...", "", "..x...x...x...x.", "....x.......x..."}},
    {"Marcia", {"x...x...x...x...", "x.xxx.x.x.xxx.x."}},
    {"Samba", {"x..xx..xx..xx..x", "", "x.x.x.x.x.x.x.x.", "", "", "x..x..x...x.x..."}},
    {"Tamburi", {"x.......x.......", "", "", "", "..x.x.....x.x.x."}},
    {"Dolce", {"x.......x.......", "", "....x.......x..."}},
    {"Mani", {"x.......x.......", "", "", "....x.......x.x."}},
};
#define MYBEAT (NBEAT + 1)                      /* a rhythm made with the app Ritmi */
typedef struct { int tempo; Uint16 on[NI]; } Ritmo;                             /* as Ritmi keeps it, mark EEERITM1 */
static int utf_ok(const char *s, size_t n) { return memchr(s, 0, n) != NULL; }
static int good(const Song *s)
{
    if (s->tempo < 50 || s->tempo > 200 || s->n < 1 || s->n > NP || s->inst[0] >= NINST || s->inst[1] >= NINST || s->acc >= NACC || s->beat > MYBEAT || !utf_ok(s->title, sizeof s->title)) return 0;
    for (int i = 0; i < NP; i++) {
        const Piece *p = &s->p[i];
        if (!utf_ok(p->words, sizeof p->words)) return 0;
        for (int c = 0; c < NC; c++) if (p->chord[c] > 6) return 0;
        for (int v = 0; v < 2; v++) for (int r = 0; r < NR; r++) for (int t = 0; t < NS; t++) if (p->len[v][r][t] > NS - t) return 0;
    }
    return 1;
}

typedef struct {
    int id, np, note, inst, off, at;            /* id 0 = free; at: the place in the cat's voice */
    float env, up, fall, noise, gain, speed;
    Uint32 stop;
    float a[NPART], b[NPART], q1[NPART], q2[NPART];
    double pos;
} Voice;
enum { S_PAD = NINST, S_PLUCK, S_BASS };        /* the sounds of the chords */
static Voice voice[NVOICE];
static int ids, late;
static Uint32 clock_s;
static double busy, played;
static Sint16 *drum[NI];
static int dlen[NI];
static struct { int i, at; } dvoice[12];
static float *meow;
static int nmeow;
static Song heard;
static int running, tick, left, first, last, loop, ended, with_acc = 1;          /* tick: sixteenths from the start of the song */
static int build, seen;                         /* a song that is put together: after how many pieces it ends, how many have begun */
static Uint8 plan[4];                           /* who plays in the first, second, third piece, and from the fourth on */
static int parts = 15;                          /* who plays: 1 the melody, 2 the second instrument, 4 the chords, 8 the drums */
static struct { int who, row; Uint32 at; } fly[NFLY];                           /* the notes that rise from the band */
static int nfly;
static Uint32 beat_at[4];                       /* when each animal last played */

static void partial(Voice *v, double f, double amp, double t60)                 /* a sine that dies away, two multiplications a sample */
{
    if (f > RATE * .42 || v->np == NPART) return;
    double w = 2 * M_PI * f / RATE, r = t60 > 0 ? exp(-6.9 / (t60 * RATE)) : 1;
    int i = v->np++;
    v->a[i] = 0; v->b[i] = (float)(-amp * sin(w) / r);
    v->q1[i] = (float)(2 * r * cos(w)); v->q2[i] = (float)(r * r);
}
static void voice_on(int note, int in, double loud, Uint32 stop)
{
    Voice *v = NULL;
    for (int i = 0; i < NVOICE; i++) {
        Voice *o = &voice[i];
        if (!o->id) { if (!v || v->id) v = o; continue; }
        if (o->note == note && o->inst == in && !o->off) { o->off = 1; o->fall = .992f; }
        if (!v || (v->id && (o->off > v->off || (o->off == v->off && o->id < v->id)))) v = o;
    }
    double f = 440 * pow(2, (note - 69) / 12.0), low = pow(2, (60 - note) / 18.0), sum = 0, g = .2, rise = .002, fall = .22;
    *v = (Voice){.note = note, .inst = in, .stop = stop ? stop : 1, .id = ++ids};
    switch (in) {
    case 0:                                     /* piano */
        for (int n = 1; n <= 11; n++) {
            double q = n * sqrt(1 + .0004 * n * n), a = pow(n, -1.25) * (n == 7 ? .4 : 1), t = 6.5 * low / (1 + .4 * (n - 1));
            partial(v, f * q, a, t);
            if (n <= 3) partial(v, f * q * 1.0009, a * .4, t * 1.7);
        }
        v->noise = .05f; g = .17; break;
    case 1:                                     /* music box, an octave higher */
        partial(v, f * 2, 1, 2.6 * low); partial(v, f * 2.003, .35, 3.6 * low); partial(v, f * 5.52, .3, .7 * low); partial(v, f * 10.8, .14, .25);
        rise = .001; fall = 1.4; g = .17; break;
    case 2:                                     /* guitar */
        for (int n = 1; n <= 13; n++) partial(v, f * n * sqrt(1 + .00008 * n * n), sin(n * M_PI * .19) / pow(n, 1.1), 3.6 * low / (1 + .32 * (n - 1)));
        v->noise = .03f; rise = .001; fall = .3; break;
    case 3:                                     /* flute, an octave higher: almost only the first sound, two a little apart to shimmer */
        partial(v, f * 2, 1, 0); partial(v, f * 2 * 1.0022, .16, 0); partial(v, f * 4, .22, 0); partial(v, f * 6, .08, 0); partial(v, f * 8, .02, 0);
        v->noise = .02f; rise = .05; fall = .14; g = .12; break;
    case 4: {                                   /* trumpet: strong high partials */
        static const double A[] = {.6, .9, 1, .85, .65, .45, .3, .2, .13, .08};
        for (int n = 0; n < 10; n++) partial(v, f * (n + 1), A[n], 0);
        partial(v, f * 1.003, .12, 0);
        rise = .03; fall = .09; g = .13; break; }
    case 5:                                     /* violin: a saw, doubled */
        for (int n = 1; n <= 9; n++) { double a = pow(n, -1.05) * (n == 2 || n == 3 ? 1.3 : 1); partial(v, f * n, a, 0); if (n < 9) partial(v, f * n * 1.0035, a * .3, 0); }
        rise = .09; fall = .2; g = .12; break;
    case 6:                                     /* xylophone */
        partial(v, f * 2, 1, 1.1 * low); partial(v, f * 2 * 3.93, .35, .22 * low); partial(v, f * 2 * 9.2, .12, .08);
        v->noise = .09f; rise = .0006; fall = .4; g = .3; break;
    case 7:                                     /* the cat: one meow, played faster or slower */
        v->speed = (float)(f / 440); rise = .004; fall = .1; g = 1; break;
    case S_PAD:                                 /* long chords */
        partial(v, f, 1, 0); partial(v, f * 1.004, .5, 0); partial(v, f * 2, .4, 0); partial(v, f * 3, .18, 0); partial(v, f * 4, .08, 0);
        rise = .08; fall = .35; g = .12; break;
    case S_PLUCK:
        for (int n = 1; n <= 7; n++) partial(v, f * n, sin(n * M_PI * .23) / pow(n, 1.15), 2.2 * low / (1 + .4 * (n - 1)));
        rise = .001; fall = .2; g = .2; break;
    default:                                    /* bass: enough high partials for small loudspeakers */
        for (int n = 1; n <= 7; n++) partial(v, f * n, pow(n, -.8), 1.8 / (1 + .3 * (n - 1)));
        rise = .003; fall = .12; g = .2;
    }
    if (v->np) {
        for (int i = 0; i < v->np; i++) { double s = sin(acos(SDL_clamp(v->q1[i] / (2 * sqrt(v->q2[i])), -1, 1))); sum += v->b[i] * v->b[i] / (s * s); }
        for (int i = 0; i < v->np; i++) v->b[i] *= (float)(g * loud * 1.414 / sqrt(sum));
    }
    v->gain = (float)loud; v->noise *= (float)loud;
    v->up = (float)(1 / (rise * RATE)); v->fall = (float)exp(-6.9 / (fall * RATE));
}
static void strike(int i)
{
    int best = 0;
    for (int v = 0; v < (int)SDL_arraysize(dvoice); v++) { if (dvoice[v].i < 0) { best = v; break; } if (dvoice[v].at > dvoice[best].at) best = v; }
    dvoice[best].i = i; dvoice[best].at = 0;
}
static void flies(int who, int row, Uint32 now) { fly[nfly % NFLY].who = who; fly[nfly % NFLY].row = row; fly[nfly++ % NFLY].at = now; beat_at[who] = now; }
static void on_tick(int len)                    /* everything that begins at this sixteenth */
{
    const Piece *p = &heard.p[tick / 32];
    int s = tick % 32 / 2, half = tick % 2;
    Uint32 now = SDL_GetTicks();
    if (build && tick % 32 == 0) { parts = plan[SDL_min(seen, 3)]; seen++; }
    if (!half) for (int v = 0; v < 2; v++) if (parts >> v & 1) for (int r = 0; r < NR; r++) {
        int l = p->len[v][r][s];
        if (l) { voice_on(PITCH[r], heard.inst[v], v ? .75 : 1, clock_s + (Uint32)(l * 2 * len - len / 4)); flies(v, r, now); }
    }
    int c = p->chord[s / 4], q = s % 4;
    if (c && with_acc && parts & 4 && !half) {
        int root = ROOT[c] + 48, third = root + 4 - MINOR[c], fifth = root + 7, low = root > 54 ? root - 12 : root;
        int n[3] = {third < 55 ? third + 12 : third, fifth < 55 ? fifth + 12 : fifth, root + 12};
        Uint32 one = (Uint32)(2 * len);
        int same = q == 0 && s && p->chord[s / 4 - 1] == c;
        if (heard.acc == 0 && q == 0) {         /* the same chord goes on: it is not struck again in the middle of a bar */
            int held = s == 4 || s == 12 ? same : 0, l = (s == 0 || s == 8) && p->chord[s / 4 + 1] == c ? 8 : 4;
            if (!held) { voice_on(low, S_PAD, .5, clock_s + l * one - one / 4); for (int i = 0; i < 3; i++) voice_on(n[i], S_PAD, .34, clock_s + l * one - one / 4); beat_at[2] = now; }
        }
        if (heard.acc == 1) { int a[4] = {low, n[0], n[1], n[2]}; voice_on(a[q], S_PLUCK, q ? .5 : .6, clock_s + 4 * one); beat_at[2] = now; }
        if (heard.acc == 2) { if (q == 0) voice_on(s % 8 ? low + (fifth - root > 6 && low + 7 < 56 ? 7 : 0) : low, S_BASS, .6, clock_s + one * 3 / 2); if (q == 2) for (int i = 0; i < 3; i++) voice_on(n[i], S_PLUCK, .36, clock_s + one); if (q % 2 == 0) beat_at[2] = now; }
        if (heard.acc == 3) { if (q % 2 == 0) { voice_on(low, S_BASS, .5, clock_s + one); beat_at[2] = now; } if (q != 1) for (int i = 0; i < 3; i++) voice_on(n[i], S_PLUCK, q ? .24 : .34, clock_s + one * 3 / 4); }
    }
    if (heard.beat && with_acc && parts & 8) for (int i = 0; i < NI; i++) if (heard.on[i] >> tick % 16 & 1) { strike(i); beat_at[3] = now; }
}
static void SDLCALL sound(void *u, Uint8 *stream, int bytes)
{
    static Uint64 before;
    static Uint32 dice = 1;
    Uint64 t0 = SDL_GetPerformanceCounter(), hz = SDL_GetPerformanceFrequency();
    Sint16 *out = (Sint16 *)stream;
    int n = bytes / 2, live = running;
    (void)u;
    for (int at = 0, m; at < n; at += m) {
        float sum[64] = {0}, one[64];
        m = SDL_min(64, n - at);
        if (running && left <= 0) {
            int len = RATE * 15 / heard.tempo;
            if (++tick >= last * 32 || tick / 32 >= heard.n) { if (loop && !(build && seen >= build)) tick = first * 32; else { running = 0; ended = 1; } }
            if (running) { if (tick / 32 >= heard.n) tick = 0; left = len; on_tick(len); }
        }
        if (running) { m = SDL_min(m, left); left -= m; }
        for (int i = 0; i < NVOICE; i++) if (voice[i].id && (int)(clock_s - voice[i].stop) >= 0) voice[i].off = 1;
        clock_s += (Uint32)m;
        for (int j = 0; j < NVOICE; j++) {
            Voice *v = &voice[j];
            if (!v->id) continue;
            live = 1;
            memset(one, 0, sizeof one);
            for (int p = 0; p < v->np; p++) {
                float a = v->a[p], b = v->b[p], q1 = v->q1[p], q2 = v->q2[p];
                for (int i = 0; i < m; i++) { float y = q1 * a - q2 * b; b = a; a = y; one[i] += y; }
                v->a[p] = a; v->b[p] = b;
                if (fabsf(a) + fabsf(b) < 2e-5f) { int l = --v->np; v->a[p] = v->a[l]; v->b[p] = v->b[l]; v->q1[p] = v->q1[l]; v->q2[p] = v->q2[l]; p--; }
            }
            int cat = v->inst == 7;
            if (cat) for (int i = 0; i < m && v->pos < nmeow - 1; i++) { int x = (int)v->pos; float d = (float)(v->pos - x); one[i] = v->gain * (meow[x] * (1 - d) + meow[x + 1] * d); v->pos += v->speed; }
            if (v->noise > .0005f) for (int i = 0; i < m; i++) { dice = dice * 1664525 + 1013904223; one[i] += v->noise * ((int)(dice >> 16) - 32768) / 32768; v->noise *= .985f; }
            float e = v->env;
            for (int i = 0; i < m; i++) { if (v->off) e *= v->fall; else if (e < 1) { e += v->up; if (e > 1) e = 1; } sum[i] += one[i] * e; }
            v->env = e;
            if ((!v->np && !cat) || (cat && v->pos >= nmeow - 1) || (v->off && e < .001f)) v->id = 0;
        }
        for (int v = 0; v < (int)SDL_arraysize(dvoice); v++) if (dvoice[v].i >= 0) {
            int d = dvoice[v].i, p = dvoice[v].at;
            live = 1;
            for (int i = 0; i < m && p < dlen[d]; i++) sum[i] += drum[d][p++] / 32768.f;
            dvoice[v].at = p; if (p >= dlen[d]) dvoice[v].i = -1;
        }
        for (int i = 0; i < m; i++) {           /* many notes together: squeeze softly, never crackle */
            float y = sum[i], z = fabsf(y);
            if (z > .5f) { z = .5f + .45f * (z - .5f) / (z - .05f); y = y < 0 ? -z : z; }
            out[at + i] = (Sint16)(y * 32000);
        }
    }
    if (live && before && (double)(t0 - before) / hz > 2.5 * n / RATE) late++;
    before = live ? t0 : 0;
    if (live) { busy += (double)(SDL_GetPerformanceCounter() - t0) / hz; played += (double)n / RATE; }
}
static void make_drums(void)
{
    static const double LOUD[NI] = {1, .6, .6, .7, .9, .55, .6};
    for (int i = 0; i < NI; i++) drum[i] = drum_make(i, LOUD[i] * 7500, &dlen[i]);
    for (int v = 0; v < (int)SDL_arraysize(dvoice); v++) dvoice[v].i = -1;
}
static void make_meow(void)                     /* the note La: "m-i-a-o", a buzz through a mouth that opens and closes */
{
    double ph = 0, top = 0;
    int n = (int)(.75 * RATE);
    if (!(meow = calloc((size_t)n, sizeof *meow))) exit(1);
    for (int j = 0; j < n; j++) {
        double x = (double)j / n, open = sin(M_PI * pow(x, .8)), f = 440 * (.976 + .035 * sin(M_PI * SDL_min(1, x * 2.2)) - .05 * SDL_max(0, x - .7) / .3), f1 = 380 + 750 * open, f2 = 2500 - 1100 * pow(x, .7), y = 0;
        ph += 2 * M_PI * f / RATE;
        for (int h = 1; h <= 9; h++) {
            double w = h * f;
            y += sin(h * ph) / h * (.12 + 1.6 / (1 + pow((w - f1) / 260, 2)) + 1.1 / (1 + pow((w - f2) / 330, 2)));
        }
        meow[j] = (float)(y * SDL_min(1, x * 14) * pow(SDL_min(1, (1 - x) * 3), 1.3));
        top = SDL_max(top, fabs(meow[j]));
    }
    for (int j = 0; j < n; j++) meow[j] *= (float)(.34 / top);
    nmeow = n;
}
static void set_beat(Song *s, int b) { s->beat = (Uint8)b; if (b != MYBEAT) for (int i = 0; i < NI; i++) { s->on[i] = 0; for (int j = 0; BEAT[b].p[i] && BEAT[b].p[i][j]; j++) if (BEAT[b].p[i][j] == 'x') s->on[i] |= (Uint16)(1 << j); } }
#endif
