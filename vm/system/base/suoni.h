/* Short sounds for the games, computed here (no files): suono(SU_GOOD). The first use opens the sound card and makes the sound.
   Up to eight sound at once. No sound card, or a file ~/.silenzio: the game stays silent. EEE_SUONI=1 writes their names in the log. */
#ifndef SUONI_H
#define SUONI_H
#include "kit.h"

enum { SU_CLICK, SU_GOOD, SU_BAD, SU_WIN, SU_LOSE, SU_STAR, SU_COIN, SU_STEP, SU_SHOT, SU_BOOM, SU_DOOR, SU_WOOD, SU_TAKE, SU_TURBO, SU_BEEP, SU_GO, SU_WATER, SU_BUMP, SU_BELL, SU_POP, NSOUND };
#define SU_RATE 22050
#define SU_VOICES 8

static struct { Sint16 *w; int n; } s_wave[NSOUND];
static struct { const Sint16 *w; int n, at; } s_voice[SU_VOICES];
static SDL_AudioDeviceID s_dev;
static int s_state;                             /* 0 not tried yet, 1 ready, -1 silent */

KIT void s_fill(void *u, Uint8 *out, int bytes)
{
    Sint16 *o = (Sint16 *)out;
    (void)u;
    for (int i = 0; i < bytes / 2; i++) {
        int v = 0;
        for (int k = 0; k < SU_VOICES; k++) if (s_voice[k].w) { v += s_voice[k].w[s_voice[k].at]; if (++s_voice[k].at >= s_voice[k].n) s_voice[k].w = NULL; }
        o[i] = (Sint16)SDL_max(-32000, SDL_min(32000, v));
    }
}
KIT int s_len(int ms) { return SU_RATE / 1000 * ms; }
/* one note, added from `from` ms on; hz slides to hz2; soft: how fast it dies away */
KIT void s_note(int s, int from, int ms, double hz, double hz2, double loud, double soft)
{
    int a = s_len(from), n = SDL_min(s_len(ms), s_wave[s].n - a);
    double ph = 0;
    for (int i = 0; i < n; i++) {
        double t = (double)i / SU_RATE, e = SDL_min(1, i / 90.0) * SDL_min(1, (n - i) / 300.0) * exp(-t * soft);
        ph += 2 * M_PI * (hz + (hz2 - hz) * i / n) / SU_RATE;
        s_wave[s].w[a + i] = (Sint16)SDL_max(-32000, SDL_min(32000, s_wave[s].w[a + i] + loud * e * (sin(ph) + .3 * sin(2 * ph) + .1 * sin(3 * ph))));
    }
}
/* a breath of noise; dark: 0 hiss ... 0.99 rumble */
KIT void s_noise(int s, int from, int ms, double loud, double dark, double soft)
{
    int a = s_len(from), n = SDL_min(s_len(ms), s_wave[s].n - a);
    unsigned r = 12345;
    double low = 0;
    for (int i = 0; i < n; i++) {
        r = r * 1103515245u + 12345u;
        low = low * dark + ((int)(r >> 16 & 0x7fff) - 16384) / 16384.0 * (1 - dark);
        double e = SDL_min(1, i / 60.0) * SDL_min(1, (n - i) / 300.0) * exp(-(double)i / SU_RATE * soft);
        s_wave[s].w[a + i] = (Sint16)SDL_max(-32000, SDL_min(32000, s_wave[s].w[a + i] + loud * e * low / sqrt(1 - dark)));
    }
}
KIT int s_make(int s)
{
    static const int MS[NSOUND] = {40, 330, 380, 900, 800, 420, 330, 60, 190, 520, 380, 90, 200, 520, 160, 420, 520, 190, 700, 110};
    if (s_wave[s].w) return 1;
    s_wave[s].n = s_len(MS[s]);
    if (!(s_wave[s].w = calloc(s_wave[s].n, 2))) return 0;
    switch (s) {
    case SU_CLICK: s_note(s, 0, 40, 900, 700, 3500, 60); break;
    case SU_GOOD: s_note(s, 0, 130, 523.3, 523.3, 7000, 6); s_note(s, 100, 230, 784, 784, 7000, 7); break;
    case SU_BAD: s_note(s, 0, 180, 220, 208, 7000, 5); s_note(s, 160, 220, 165, 150, 7000, 6); break;
    case SU_WIN: s_note(s, 0, 160, 523.3, 523.3, 6500, 5); s_note(s, 130, 160, 659.3, 659.3, 6500, 5); s_note(s, 260, 160, 784, 784, 6500, 5); s_note(s, 390, 510, 1046.5, 1046.5, 7000, 4); s_note(s, 390, 510, 659.3, 659.3, 3500, 4); break;
    case SU_LOSE: s_note(s, 0, 220, 392, 392, 6000, 4); s_note(s, 200, 220, 330, 330, 6000, 4); s_note(s, 400, 400, 262, 255, 6500, 4); break;
    case SU_STAR: s_note(s, 0, 120, 1046.5, 1046.5, 5000, 8); s_note(s, 80, 120, 1318.5, 1318.5, 5000, 8); s_note(s, 160, 260, 1568, 1568, 5000, 9); break;
    case SU_COIN: s_note(s, 0, 90, 988, 988, 5000, 6); s_note(s, 80, 250, 1318.5, 1318.5, 5500, 9); break;
    case SU_STEP: s_noise(s, 0, 60, 3500, .8, 50); break;
    case SU_SHOT: s_note(s, 0, 190, 1100, 260, 5000, 9); break;
    case SU_BOOM: s_noise(s, 0, 520, 15000, .95, 7); s_note(s, 0, 260, 130, 50, 7000, 9); break;
    case SU_DOOR: s_note(s, 0, 140, 330, 392, 5500, 6); s_note(s, 120, 260, 494, 659, 5500, 6); s_noise(s, 0, 90, 4000, .7, 30); break;
    case SU_WOOD: s_note(s, 0, 80, 420, 300, 7000, 55); s_noise(s, 0, 40, 5000, .7, 90); break;
    case SU_TAKE: s_note(s, 0, 80, 300, 200, 8000, 45); s_noise(s, 0, 60, 6000, .7, 60); s_note(s, 90, 100, 420, 300, 6000, 45); break;
    case SU_TURBO: s_note(s, 0, 520, 220, 880, 4500, 2); s_noise(s, 0, 520, 5000, .6, 4); break;
    case SU_BEEP: s_note(s, 0, 160, 440, 440, 6500, 8); break;
    case SU_GO: s_note(s, 0, 420, 880, 880, 6500, 5); break;
    case SU_WATER: for (int i = 0; i < 6; i++) s_note(s, i * 70, 90, 500 + 170 * (i * 5 % 4), 900 + 200 * (i * 3 % 4), 3500, 20); s_noise(s, 0, 480, 2500, .4, 4); break;
    case SU_BUMP: s_note(s, 0, 190, 150, 80, 9000, 14); s_noise(s, 0, 70, 5000, .85, 40); break;
    case SU_BELL: s_note(s, 0, 700, 1568, 1568, 5000, 6); s_note(s, 0, 700, 2100, 2100, 2000, 9); break;
    case SU_POP: s_note(s, 0, 110, 500, 1000, 5500, 20); break;
    }
    return 1;
}
KIT void suono(int s)
{
    if (!s_state) {
        const char *h = getenv("HOME");
        char p[600];
        SDL_AudioSpec want = {.freq = SU_RATE, .format = AUDIO_S16SYS, .channels = 1, .samples = 512, .callback = s_fill};
        snprintf(p, sizeof p, "%s/.silenzio", h ? h : "/tmp");
        s_state = -1;
        if (!access(p, F_OK)) return;
        if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) s_dev = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);
        if (s_dev) { SDL_PauseAudioDevice(s_dev, 0); s_state = 1; } else fprintf(stderr, "sound: %s\n", SDL_GetError());
    }
    if (getenv("EEE_SUONI")) fprintf(stderr, "suono %d\n", s);
    if (s_state < 0 || s < 0 || s >= NSOUND || !s_make(s)) return;
    int k = 0;
    SDL_LockAudioDevice(s_dev);
    for (int i = 0; i < SU_VOICES; i++) { if (!s_voice[i].w) { k = i; break; } if (s_voice[i].at > s_voice[k].at) k = i; }    /* a free place, or the oldest */
    s_voice[k].w = s_wave[s].w; s_voice[k].n = s_wave[s].n; s_voice[k].at = 0;
    SDL_UnlockAudioDevice(s_dev);
}
#endif
