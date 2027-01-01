/* batteria.h: the seven sounds of the drums, computed here. The same for Ritmi, for the band of Canzoni and for the MP3s.
   Order: Cassa, Rullante, Charleston, Battimani, Tom, Campana, Piatto */
#ifndef BATTERIA_H
#define BATTERIA_H
#include <SDL.h>
#include <math.h>
#include <stdlib.h>
#define NI 7
#define RATE 22050

static Sint16 *drum_make(int i, double loud, int *len)
{
    static const double LONG[NI] = {.32, .22, .07, .2, .34, .26, 1.1};
    int n = *len = (int)(LONG[i] * RATE);
    unsigned d = 7u + 7919u * (unsigned)i;
    double ph = 0, ph2 = 0, was = 0, low = 0;
    Sint16 *o = malloc((size_t)n * 2);
    if (!o) exit(1);
    for (int j = 0; j < n; j++) {
        double t = (double)j / RATE, z, v = 0, hp, end = SDL_min(1.0, (n - j) / 150.0);
        d = d * 1103515245u + 12345u;
        z = (int)(d >> 16 & 0x7fff) / 16384.0 - 1;
        hp = z - was; was = z; low += (z - low) * .35;                          /* hp: only the high part of the noise */
        if (i == 0) { ph += 2 * M_PI * (48 + 130 * exp(-t * 32)) / RATE; v = sin(ph) * exp(-t * 11) * 1.25; }
        if (i == 1) { ph += 2 * M_PI * 185 / RATE; v = sin(ph) * exp(-t * 26) * .6 + z * exp(-t * 20) * .55; }
        if (i == 2) v = hp * exp(-t * 65) * .4;
        if (i == 3) { double e = t < .033 ? exp(-fmod(t, .011) * 260) : exp(-(t - .033) * 24); v = (z - low) * e * .85; }
        if (i == 4) { ph += 2 * M_PI * (105 + 85 * exp(-t * 18)) / RATE; v = sin(ph) * exp(-t * 10); }
        if (i == 5) { ph += 545.0 / RATE; ph2 += 815.0 / RATE; v = ((fmod(ph, 1) < .5 ? 1 : -1) + (fmod(ph2, 1) < .5 ? 1 : -1)) * exp(-t * 15) * .28; }
        if (i == 6) v = hp * exp(-t * 4) * .33 + (z - low) * exp(-t * 7) * .12;
        o[j] = (Sint16)(SDL_clamp(v, -1.6, 1.6) * end * loud);
    }
    return o;
}
#endif
