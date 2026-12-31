/* tastiera_suono.h: how a song of Tastiera is kept and how its instruments sound. Used by tastiera.c and by eee-mp3.c. */
#ifndef TASTIERA_SUONO_H
#define TASTIERA_SUONO_H
#include <SDL.h>
#include <math.h>
#include <string.h>
#define RATE 22050
#define MAXNOTE 3000
#define MAXTAKE 15
#define MAXMS 300000
#define NINST 5
#define NVOICE 24
#define NPART 18
typedef struct { Uint32 at; Uint16 len; Uint8 note, how; } Note;            /* ms, ms, midi number, instrument + 16 * take */
typedef struct { Uint32 n, takes, shown, unused; Note note[MAXNOTE]; } Song; /* saved as it is at the end of the picture */
static int good_song(const Song *s)
{
    int ok = s->n <= MAXNOTE && s->takes <= MAXTAKE && s->shown <= s->takes;
    for (Uint32 i = 0; ok && i < s->n; i++) ok = s->note[i].at <= MAXMS + 1000 && s->note[i].note >= 24 && s->note[i].note <= 108 && (s->note[i].how & 15) < NINST;
    return ok;
}
static int by_time(const void *a, const void *b) { const Note *x = a, *y = b; return x->at < y->at ? -1 : x->at > y->at ? 1 : (int)x->note - y->note; }
static int in_order(const Song *s, Note *o, Uint32 *length)                      /* the parts not taken away, in order of time; how many notes */
{
    int n = 0;
    *length = 0;
    for (Uint32 i = 0; i < s->n; i++) if ((s->note[i].how >> 4) < s->shown) { o[n++] = s->note[i]; *length = SDL_max(*length, s->note[i].at + s->note[i].len); }
    qsort(o, (size_t)n, sizeof *o, by_time);
    return n;
}

typedef struct {
    int id, np, note, inst, off;                /* id 0 = free */
    float env, up, fall, noise;                 /* env rises by up, then falls by * fall once off */
    Uint32 stop;                                /* when playing a song: the moment to let go */
    float a[NPART], b[NPART], k[NPART], q[NPART];
} Voice;
typedef struct { Uint32 a, b; Uint8 note, inst; } Seq;

static int ids, late;
static Voice voice[NVOICE];
static Seq seq[MAXNOTE];
static int nseq, si, go, went;
static Uint32 clock_s, went_at;
static double busy, played;                     /* seconds spent making sound, seconds of sound */

/* one partial: a sine that dies away by itself, two multiplications for each sample */
static void partial(Voice *v, double f, double amp, double t60)
{
    if (f > RATE * .42 || v->np == NPART) return;
    double w = 2 * M_PI * f / RATE, r = t60 > 0 ? exp(-6.9 / (t60 * RATE)) : 1;
    int i = v->np++;
    v->a[i] = 0; v->b[i] = (float)(-amp * sin(w) / r);
    v->k[i] = (float)(2 * r * cos(w)); v->q[i] = (float)(r * r);
}
static int voice_on(int note, int in, Uint32 stop)
{
    Voice *v = NULL;
    for (int i = 0; i < NVOICE; i++) {
        Voice *o = &voice[i];
        if (!o->id) { if (!v || v->id) v = o; continue; }
        if (o->note == note && o->inst == in && !o->off) { o->off = 1; o->fall = .992f; }       /* the same string again */
        if (!v || (v->id && (o->off > v->off || (o->off == v->off && o->id < v->id)))) v = o;   /* full: take the oldest */
    }
    double f = 440 * pow(2, (note - 69) / 12.0), low = pow(2, (60 - note) / 18.0), sum = 0, g = .2;
    double rise = .002, fall = .22;
    *v = (Voice){.note = note, .inst = in, .stop = stop};
    v->id = ++ids;
    switch (in) {
    case 0:                                     /* piano: stiff strings, two for each low partial */
        for (int n = 1; n <= 12; n++) {
            double q = n * sqrt(1 + .0004 * n * n), a = pow(n, -1.25) * (n == 7 ? .4 : 1), t = 6.5 * low / (1 + .4 * (n - 1));
            partial(v, f * q, a, t);
            if (n <= 3) partial(v, f * q * 1.0009, a * .4, t * 1.7);
        }
        v->noise = .05f; g = .2;
        break;
    case 1: {                                   /* organ pipes: steady until you let go */
        static const double R[] = {1, 2, 3, 4, 6, 8}, A[] = {1, .7, .35, .4, .15, .12};
        for (int i = 0; i < 6; i++) partial(v, f * R[i], A[i], 0);
        rise = .02; fall = .12; g = .13;
        break; }
    case 2:                                     /* music box: a metal bar, one octave higher */
        partial(v, f * 2, 1, 2.6 * low); partial(v, f * 2.003, .35, 3.6 * low);
        partial(v, f * 5.52, .3, .7 * low); partial(v, f * 10.8, .14, .25);
        rise = .001; fall = 1.6; g = .17;
        break;
    case 3:                                     /* guitar: a string plucked near one end */
        for (int n = 1; n <= 14; n++) partial(v, f * n * sqrt(1 + .00008 * n * n), sin(n * M_PI * .19) / pow(n, 1.1), 3.6 * low / (1 + .32 * (n - 1)));
        v->noise = .03f; rise = .001; fall = .3; g = .2;
        break;
    default:                                    /* space: slow and shimmering */
        for (int n = 1; n <= 6; n++) { partial(v, f * n * .9975, pow(n, -1.5), 0); partial(v, f * n * 1.0025, pow(n, -1.5), 0); }
        rise = .14; fall = 1.3; g = .11;
    }
    for (int i = 0; i < v->np; i++) { double s = sin(2 * M_PI * SDL_min(.25, acos(SDL_clamp(v->k[i] / (2 * sqrt(v->q[i])), -1, 1)) / 2 / M_PI)); sum += v->b[i] * v->b[i] / (s * s); }
    if (note > 76) g *= 1 - (note - 76) * .012;
    for (int i = 0; i < v->np; i++) v->b[i] *= (float)(g * 1.414 / sqrt(sum));
    v->up = (float)(1 / (rise * RATE)); v->fall = (float)exp(-6.9 / (fall * RATE));
    return v->id;
}
static inline void voice_off(int id) { for (int i = 0; i < NVOICE; i++) if (voice[i].id == id && id) voice[i].off = 1; }

static void SDLCALL sound(void *u, Uint8 *stream, int bytes)
{
    (void)u;
    static Uint64 before;
    static Uint32 dice = 1;
    Uint64 t = SDL_GetPerformanceCounter(), hz = SDL_GetPerformanceFrequency();
    Sint16 *out = (Sint16 *)stream;
    int n = bytes / 2, live = 0;
    if (go) { go = 0; went = 1; clock_s = 0; si = 0; went_at = SDL_GetTicks() + (Uint32)(2 * n * 1000 / RATE); }
    for (int at = 0; at < n; at += 64) {
        float sum[64] = {0}, one[64];
        int m = SDL_min(64, n - at);
        if (went) {
            for (; si < nseq && seq[si].a < clock_s + m; si++) voice_on(seq[si].note, seq[si].inst, SDL_max(1, seq[si].b));
            for (int i = 0; i < NVOICE; i++) if (voice[i].stop && voice[i].stop <= clock_s) voice[i].off = 1;
            clock_s += m;
        }
        for (int j = 0; j < NVOICE; j++) {
            Voice *v = &voice[j];
            if (!v->id) continue;
            live = 1;
            memset(one, 0, sizeof one);
            for (int p = 0; p < v->np; p++) {
                float a = v->a[p], b = v->b[p], k = v->k[p], q = v->q[p];
                for (int i = 0; i < m; i++) { float y = k * a - q * b; b = a; a = y; one[i] += y; }
                v->a[p] = a; v->b[p] = b;
                if (fabsf(a) + fabsf(b) < 2e-5f) {      /* silent: forget it, tiny numbers are slow */
                    int l = --v->np;
                    v->a[p] = v->a[l]; v->b[p] = v->b[l]; v->k[p] = v->k[l]; v->q[p] = v->q[l];
                    p--;
                }
            }
            if (v->noise > .0005f) for (int i = 0; i < m; i++) { dice = dice * 1664525 + 1013904223; one[i] += v->noise * ((int)(dice >> 16) - 32768) / 32768; v->noise *= .985f; }
            float e = v->env;
            for (int i = 0; i < m; i++) {
                if (v->off) e *= v->fall; else if (e < 1) { e += v->up; if (e > 1) e = 1; }
                sum[i] += one[i] * e;
            }
            v->env = e;
            if (!v->np || (v->off && e < .001f)) v->id = 0;
        }
        for (int i = 0; i < m; i++) {                   /* many notes together: squeeze softly, never crackle */
            float y = sum[i], z = fabsf(y);
            if (z > .5f) { z = .5f + .45f * (z - .5f) / (z - .05f); y = y < 0 ? -z : z; }
            out[at + i] = (Sint16)(y * 32000);
        }
    }
    if (live && before && (double)(t - before) / hz > 2.5 * n / RATE) late++;
    before = live ? t : 0;
    if (live) { busy += (double)(SDL_GetPerformanceCounter() - t) / hz; played += (double)n / RATE; }
}
/* the song as the sound part wants it; go = 1 then starts it */
static void give_notes(const Note *l, int n)
{
    for (int i = 0; i < n; i++) seq[i] = (Seq){(Uint32)((Uint64)l[i].at * RATE / 1000), (Uint32)((Uint64)(l[i].at + l[i].len) * RATE / 1000), l[i].note, l[i].how & 15};
    nseq = n; went = 0; go = 1;
}
#endif
