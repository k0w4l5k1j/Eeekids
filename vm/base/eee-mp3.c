/* eee-mp3: turns a song of Canzoni or Tastiera or a rhythm of Ritmi, saved in "I miei lavori", into an MP3 that any phone or computer plays.
     eee-mp3 "La mia canzone.png" "La mia canzone.mp3"
   Exit code: 0 done, 1 could not write (stick full or taken away), 2 the picture holds no song and no rhythm, 3 used wrongly.
   It writes OUT.part and renames it at the end, so a half-written song never has the right name. It needs no screen, no sound card
   and nothing to install: the encoder is in mp3.h. While working it prints the per cent done, one number a line. */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>
#include "batteria.h"
#if defined(__i386__)
#pragma GCC push_options
#pragma GCC target("sse2,fpmath=sse")           /* the Eee PC has it, and the notes are computed faster this way */
#endif
#include "canzoni_suono.h"
/* the songs of Tastiera: both headers use the same names, so here those of the second one begin with t_ */
#undef NINST
#undef NVOICE
#undef NPART
#define Voice t_Voice
#define Song t_Song
#define voice t_voice
#define ids t_ids
#define late t_late
#define clock_s t_clock_s
#define busy t_busy
#define played t_played
#define partial t_partial
#define voice_on t_voice_on
#define voice_off t_voice_off
#define sound t_sound
#include "tastiera_suono.h"
#undef Voice
#undef Song
#undef voice
#undef ids
#undef late
#undef clock_s
#undef busy
#undef played
#undef partial
#undef voice_on
#undef voice_off
#undef sound
#if defined(__i386__)
#pragma GCC pop_options
#endif
#include "mp3.h"

#define KBIT 96                                 /* one minute is about 700 kB */
#define TURNS 8                                 /* a rhythm of Ritmi is one bar: so many times */

static int read_data(const char *name, void *data, size_t len, const char *mark)
{
    char m[8];
    FILE *f = fopen(name, "rb");
    int ok = f && !fseek(f, -8 - (long)len, SEEK_END) && fread(data, 1, len, f) == len && fread(m, 1, 8, f) == 8 && !memcmp(m, mark, 8);
    if (f) fclose(f);
    return ok;
}
static void base_name(char *o, size_t n, const char *path)
{
    const char *b = strrchr(path, '/');
    snprintf(o, n, "%s", b ? b + 1 : path);
    char *dot = strrchr(o, '.');
    if (dot && dot != o) *dot = 0;
}
/* the title, as players show it: an ID3v2.3 tag with the words in UTF-16 */
static int put_title(FILE *f, const char *s)
{
    unsigned char t[600] = {'I', 'D', '3', 3, 0, 0, 0, 0, 0, 0, 'T', 'I', 'T', '2', 0, 0, 0, 0, 0, 0, 1, 0xff, 0xfe};
    int n = 23;
    for (const unsigned char *c = (const unsigned char *)s; *c && n < 590; ) {
        unsigned u = *c++, more = u >= 0xf0 ? 3 : u >= 0xe0 ? 2 : u >= 0xc0 ? 1 : 0;
        u = more == 3 ? u & 7 : more == 2 ? u & 15 : more ? u & 31 : u;
        while (more-- && (*c & 0xc0) == 0x80) u = u << 6 | (*c++ & 63);
        if (u >= 0x10000) { unsigned h = 0xd800 | ((u - 0x10000) >> 10 & 0x3ff); t[n++] = (unsigned char)h; t[n++] = (unsigned char)(h >> 8); u = 0xdc00 | (u & 0x3ff); }
        t[n++] = (unsigned char)u; t[n++] = (unsigned char)(u >> 8);
    }
    t[17] = (unsigned char)(n - 20); t[16] = (unsigned char)((n - 20) >> 8);
    t[9] = (n - 10) & 127; t[8] = (unsigned char)((n - 10) >> 7 & 127);
    return fwrite(t, 1, (size_t)n, f) == (size_t)n;
}

/* a rhythm: the same bar again and again */
static Ritmo beat;
static int turn, pos = -1, wait_;
static void rhythm(Sint16 *o, int n)
{
    while (n--) {
        float s = 0;
        if (wait_-- <= 0 && turn < TURNS) {
            if (++pos == 16) { pos = 0; turn++; }
            wait_ = RATE * 15 / beat.tempo - 1;
            if (turn < TURNS) for (int i = 0; i < NI; i++) if (beat.on[i] >> pos & 1) strike(i);
        }
        for (int v = 0; v < (int)SDL_arraysize(dvoice); v++) if (dvoice[v].i >= 0) { s += drum[dvoice[v].i][dvoice[v].at]; if (++dvoice[v].at >= dlen[dvoice[v].i]) dvoice[v].i = -1; }
        *o++ = (Sint16)SDL_clamp(s * 1.2f, -32000.f, 32000.f);
    }
}

int main(int n, char **a)
{
    static Song song;
    static t_Song keys;                         /* a song of Tastiera */
    static Note list[MAXNOTE];
    Uint32 length = 0;
    int nlist = 0;
    static Sint16 pcm[1152];
    char part[4200], title[200];
    int is_song, made, total, done = 0, shown = -1, ok, fd;
    if (n != 3 || strlen(a[2]) > 4000) { fprintf(stderr, "eee-mp3 FILE.png FILE.mp3\n"); return 3; }
    is_song = read_data(a[1], &song, sizeof song, "EEECANZ1") && good(&song);
    if (!is_song && read_data(a[1], &keys, sizeof keys, "EEETAST1") && good_song(&keys)) nlist = in_order(&keys, list, &length);
    if (!is_song && !nlist && !(read_data(a[1], &beat, sizeof beat, "EEERITM1") && beat.tempo >= 60 && beat.tempo <= 180)) { fprintf(stderr, "%s: no song and no rhythm in it\n", a[1]); return 2; }
    base_name(title, sizeof title, a[1]);
    if (is_song && *song.title) snprintf(title, sizeof title, "%s", song.title);

    if (nlist) give_notes(list, nlist); else make_drums();
    if (is_song) {
        make_meow();
        heard = song;
        if (heard.beat != MYBEAT) set_beat(&heard, heard.beat);
        last = heard.n; tick = -1; running = 1;
    }
    total = nlist ? (int)((Uint64)length * RATE / 1000) + RATE * 2 : (is_song ? song.n * 32 : TURNS * 16) * (RATE * 15 / (is_song ? song.tempo : beat.tempo)) + RATE * 3 / 2;    /* and a moment to die away */

    shine_config_t c;
    shine_set_config_mpeg_defaults(&c.mpeg);
    c.mpeg.bitr = KBIT; c.mpeg.mode = MONO; c.wave.channels = PCM_MONO; c.wave.samplerate = RATE;
    shine_t e = shine_initialise(&c);
    if (!e) return 1;
    snprintf(part, sizeof part, "%s.part", a[2]);
    FILE *f = fopen(part, "wb");
    ok = f && put_title(f, title);
    int step = shine_samples_per_pass(e);
    while (ok && done < total + 2 * step) {     /* the encoder is a little behind: two empty pieces push the end out */
        if (done < total) { if (is_song) sound(NULL, (Uint8 *)pcm, step * 2); else if (nlist) t_sound(NULL, (Uint8 *)pcm, step * 2); else rhythm(pcm, step); } else memset(pcm, 0, sizeof pcm);
        for (int i = 0; i < step; i++) { int left_ = total - done - i; if (left_ < RATE / 2) pcm[i] = (Sint16)(left_ > 0 ? pcm[i] * (double)left_ / (RATE / 2) : 0); }
        for (int i = 0; i < step; i++) pcm[i] = (Sint16)(pcm[i] * 7 / 8);        /* the encoder makes everything 1.12 times louder */
        unsigned char *b = shine_encode_buffer_interleaved(e, pcm, &made);
        ok = b && fwrite(b, 1, (size_t)made, f) == (size_t)made;
        done += step;
        int per = (int)SDL_min(100, done * 100LL / total);
        if (per / 5 != shown) { shown = per / 5; printf("%d\n", per); fflush(stdout); }
    }
    for (int i = 0; ok && i < (32 - e->bs.cache_bits) / 8; i++) ok = fputc((int)(e->bs.cache >> (24 - 8 * i) & 255), f) != EOF;      /* the last bytes, that shine keeps */
    shine_close(e);
    if (f) { ok = !fflush(f) && !fsync(fileno(f)) && ok; ok = !fclose(f) && ok; }
    ok = ok && !rename(part, a[2]);
    if (!ok) { fprintf(stderr, "%s: %s\n", a[2], strerror(errno)); unlink(part); return 1; }
    char d[4200]; snprintf(d, sizeof d, "%s", a[2]);
    char *s = strrchr(d, '/');
    if (s) *s = 0;
    if ((fd = open(s ? *d ? d : "/" : ".", O_RDONLY)) >= 0) { fsync(fd); close(fd); }
    return 0;
}
