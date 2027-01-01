/* passi.h: drawings to learn step by step, for Disegno. The paper is 584 x 400.
   A step is what to say (two short lines) and its lines, one after the other:
   o cx cy rx ry        a whole oval
   a cx cy rx ry d e    a piece of oval, from d to e degrees (0 right, 90 down)
   l x y x y ...        straight lines
   s x y x y ...        one soft line through the points
   * cx cy r            a star
   A line may touch an older one but should not cross it: there is no hidden part to rub out. */
#ifndef PASSI_H
#define PASSI_H
#define NGUIDE 12
#define NSTEP 6
typedef struct { const char *name; const char *step[NSTEP][2]; } Guide;
static const Guide GUIDE[NGUIDE] = {
{"Gelato", {
    {"Il cono: un triangolo con la punta in giù", "l 232 220 352 220 292 380 232 220"},
    {"La prima pallina di gelato", "a 292 220 70 75 180 360 l 222 220 232 220 l 352 220 362 220"},
    {"Un’altra pallina sopra", "a 292 150 60 62 160 380"},
    {"La ciliegia con il gambo", "o 292 74 16 14 s 292 60 300 38 322 26"},
    {"I quadretti della cialda", "l 262 220 322 300 l 322 220 262 300 l 292 220 337 260 l 292 220 247 260 l 247 260 307 340 l 337 260 277 340"},
    {"Zuccherini sulle palline", "l 262 122 272 130 l 300 112 310 106 l 322 140 326 152 l 282 142 290 152 l 252 192 262 200 l 290 182 300 176 l 326 190 334 198 l 304 202 312 208"}}},
{"Casa", {
    {"I muri: un rettangolo", "l 190 190 190 360 400 360 400 190 190 190"},
    {"Il tetto: un triangolo", "l 190 190 160 190 295 70 430 190 400 190"},
    {"La porta con la maniglia", "l 270 360 270 270 320 270 320 360 o 309 318 4 4"},
    {"Due finestre", "l 210 215 250 215 250 255 210 255 210 215 l 230 215 230 255 l 210 235 250 235 l 340 215 380 215 380 255 340 255 340 215 l 360 215 360 255 l 340 235 380 235"},
    {"Il camino con il fumo", "l 355 123 355 80 385 80 385 150 s 370 68 358 52 380 40 368 20"},
    {"Il prato e il sole", "l 20 360 190 360 l 400 360 564 360 o 90 90 34 34 l 90 44 90 24 l 90 136 90 156 l 44 90 24 90 l 136 90 156 90 l 57 57 43 43 l 123 57 137 43 l 57 123 43 137 l 123 123 137 137"}}},
{"Pesce", {
    {"Il corpo: un uovo sdraiato", "o 270 200 150 90"},
    {"La coda, come un ventaglio", "s 415 178 460 135 515 110 500 160 492 200 500 240 515 290 460 265 415 222"},
    {"Una pinna sopra e una sotto", "s 200 120 235 70 300 56 312 85 330 118 s 240 288 255 325 295 335 298 310 300 288"},
    {"L’occhio e la bocca", "o 190 172 20 20 o 186 174 8 8 s 124 219 150 226 172 212"},
    {"La linea della guancia", "a 200 200 45 72 -65 65"},
    {"Le squame e le bolle", "a 290 165 15 16 -90 90 a 335 165 15 16 -90 90 a 290 215 15 16 -90 90 a 335 215 15 16 -90 90 a 312 190 15 16 -90 90 a 358 190 15 16 -90 90 o 80 160 12 12 o 58 118 8 8 o 82 84 15 15"}}},
{"Razzo", {
    {"Il corpo, largo in mezzo", "s 240 300 226 200 243 118 292 40 341 118 358 200 344 300 l 344 300 240 300"},
    {"La riga della punta", "s 243 118 292 130 341 118"},
    {"L’oblò: due cerchi", "o 292 185 29 29 o 292 185 19 19"},
    {"Le due alette", "s 229 230 186 268 178 332 s 178 332 204 308 240 300 s 355 230 398 268 406 332 s 406 332 380 308 344 300"},
    {"Il fuoco del motore", "s 252 300 242 332 268 350 292 392 316 350 342 332 332 300 s 274 300 274 326 292 352 310 326 310 300"},
    {"Un pianeta e le stelle", "o 480 100 36 36 a 480 104 62 14 -35 215 * 90 80 22 * 150 200 13 * 470 230 16 * 80 300 16"}}},
{"Robot", {
    {"La testa quadrata", "l 222 60 362 60 362 160 222 160 222 60"},
    {"Gli occhi e la bocca", "o 262 100 16 16 o 322 100 16 16 l 256 128 328 128 328 146 256 146 256 128 l 274 128 274 146 l 292 128 292 146 l 310 128 310 146"},
    {"Il collo e il corpo", "l 276 160 276 180 l 308 160 308 180 l 202 180 382 180 382 310 202 310 202 180"},
    {"Le braccia", "l 202 200 150 235 150 280 l 382 200 434 235 434 280 a 150 300 20 20 -235 55 a 434 300 20 20 -235 55"},
    {"Le gambe e i piedi", "l 236 310 236 356 l 262 310 262 356 l 216 356 280 356 280 380 216 380 216 356 l 322 310 322 356 l 348 310 348 356 l 304 356 368 356 368 380 304 380 304 356"},
    {"L’antenna e i bottoni", "l 292 60 292 38 o 292 26 11 11 l 262 200 362 200 362 250 262 250 262 200 s 270 230 285 212 300 238 318 212 334 236 352 220 o 232 212 9 9 o 232 240 9 9 o 232 280 13 13 l 270 272 360 272 l 270 288 360 288"}}},
{"Gatto", {
    {"La testa: un grande cerchio", "o 292 215 130 110"},
    {"Le orecchie a punta", "l 186 152 178 50 248 112 l 398 152 406 50 336 112"},
    {"Gli occhi, alti e lucidi", "o 240 195 24 30 o 344 195 24 30 o 242 200 9 18 o 342 200 9 18"},
    {"Il naso e la bocca", "l 278 236 306 236 292 250 278 236 s 292 250 288 270 268 274 254 262 s 292 250 296 270 316 274 330 262"},
    {"Tre baffi per parte", "l 218 240 122 224 l 218 252 118 254 l 218 264 126 288 l 366 240 462 224 l 366 252 466 254 l 366 264 458 288"},
    {"Le strisce sulla fronte", "l 292 106 292 146 l 266 108 270 136 l 318 108 314 136"}}},
{"Tartaruga", {
    {"Il guscio: mezzo cerchio", "a 270 250 140 120 180 360 l 130 250 410 250"},
    {"Il collo e la testa", "s 407 228 440 188 492 180 522 210 505 245 460 256 410 250"},
    {"Le zampe e la codina", "s 165 250 156 298 180 314 206 304 212 250 s 330 250 336 304 362 314 386 298 377 250 s 130 250 102 262 84 284 118 278 150 250"},
    {"L’occhio e il sorriso", "o 482 208 6 9 a 484 218 20 16 20 120"},
    {"Il disegno del guscio", "l 230 170 310 170 340 210 310 250 l 230 170 200 210 230 250 l 230 170 215 140 l 310 170 325 140 l 200 210 138 208 l 340 210 402 208"},
    {"Il prato con un fiore", "s 30 316 150 322 292 318 440 322 556 316 o 510 88 13 13 o 510 62 13 13 o 534 80 13 13 o 526 108 13 13 o 494 108 13 13 o 486 80 13 13"}}},
{"Pinguino", {
    {"Il corpo: un uovo in piedi", "o 292 215 105 150"},
    {"Il muso e la pancia bianca", "s 292 134 262 108 226 128 224 190 216 260 240 322 292 346 344 322 368 260 360 190 358 128 322 108 292 134"},
    {"Gli occhi e il becco", "o 262 152 10 14 o 322 152 10 14 l 274 178 310 178 292 202 274 178"},
    {"Le ali aperte", "s 192 170 152 212 136 272 162 270 193 252 s 392 170 432 212 448 272 422 270 391 252"},
    {"I piedi", "s 234 338 206 358 214 378 250 378 278 374 276 364 s 350 338 378 358 370 378 334 378 306 374 308 364"},
    {"Il berretto con il pompon", "s 238 86 241 54 292 38 343 54 346 86 o 292 26 13 11"}}},
{"Auto", {
    {"Due ruote", "o 180 300 42 42 o 410 300 42 42 o 180 300 18 18 o 410 300 18 18"},
    {"Il fondo, davanti e dietro", "l 222 305 368 305 s 138 305 92 304 80 280 84 240 110 220 160 215 s 452 305 508 304 520 280 506 236 480 222 440 215"},
    {"Il tetto", "s 160 215 188 152 228 130 300 126 368 132 408 162 440 215 l 160 215 440 215"},
    {"I finestrini", "l 190 205 214 154 284 148 284 205 190 205 l 300 205 300 148 364 154 402 205 300 205"},
    {"La porta e i fari", "l 292 215 292 305 l 304 236 332 236 o 500 256 9 14 o 98 256 8 12"},
    {"La strada", "l 20 344 564 344 l 60 372 120 372 l 180 372 240 372 l 300 372 360 372 l 420 372 480 372"}}},
{"Coniglio", {
    {"La testa: un cerchio", "o 292 250 95 85"},
    {"Due orecchie lunghe", "s 236 181 206 105 214 34 246 36 272 96 278 166 s 348 181 378 105 370 34 338 36 312 96 306 166"},
    {"Gli occhi e il naso", "o 254 235 10 15 o 330 235 10 15 o 292 262 11 8"},
    {"La bocca e i dentoni", "s 292 270 286 288 262 284 s 292 270 298 288 322 284 l 282 289 282 308 302 308 302 289 l 292 290 292 308"},
    {"L’interno delle orecchie", "s 244 152 226 100 234 60 252 100 258 146 s 340 152 358 100 350 60 332 100 326 146"},
    {"I baffi e il fiocco", "l 236 262 166 250 l 236 274 166 280 l 348 262 418 250 l 348 274 418 280 o 292 350 13 13 s 280 344 236 326 226 350 236 376 280 356 s 304 344 348 326 358 350 348 376 304 356"}}},
{"Gufo", {
    {"Il corpo: un uovo in piedi", "o 292 220 110 140"},
    {"Due occhi grandissimi", "o 252 165 38 38 o 332 165 38 38"},
    {"Le pupille e il becco", "o 258 168 15 15 o 326 168 15 15 l 278 200 306 200 292 228 278 200"},
    {"I ciuffi sulla testa", "l 224 110 204 52 251 90 l 360 110 380 52 333 90"},
    {"Le ali", "s 186 190 148 250 166 312 214 318 s 398 190 436 250 418 312 370 318"},
    {"Le piume e il ramo", "a 262 255 15 13 0 180 a 292 255 15 13 0 180 a 322 255 15 13 0 180 a 277 285 15 13 0 180 a 307 285 15 13 0 180 s 60 366 170 362 292 360 414 362 524 366 s 60 388 170 384 292 382 414 384 524 388"}}},
{"Dinosauro", {
    {"La schiena e la coda", "s 215 215 270 168 340 168 400 215 460 280 545 312"},
    {"Il collo e la testa", "s 215 215 208 160 190 108 150 74 100 68 74 94 94 122 140 128 156 165 160 220 172 280"},
    {"La pancia e sotto la coda", "s 545 312 475 322 410 300 s 228 304 260 312 310 312 346 304"},
    {"Due zampe: le altre sono dietro", "s 172 280 178 320 176 366 l 176 366 226 366 l 226 366 228 304 l 346 304 350 366 l 350 366 402 366 s 402 366 406 330 410 300"},
    {"L’occhio, il naso e il sorriso", "o 122 90 6 8 o 88 88 3 3 s 82 106 106 114 132 102"},
    {"Le macchie sulla schiena", "o 285 215 16 12 o 330 245 20 14 o 262 258 11 9 o 372 225 13 10 o 312 200 8 6"}}},
};

#define GMAX 4000
static float gp[GMAX][2];                       /* points of the lines of one step, 2 apart */
static Uint8 gfirst[GMAX], gdone[GMAX];         /* first point of a line; already drawn over */
static int ngp;
static void g_point(double x, double y, int first)
{
    if (first || !ngp) { if (ngp < GMAX) { gp[ngp][0] = (float)x; gp[ngp][1] = (float)y; gdone[ngp] = 0; gfirst[ngp++] = 1; } return; }
    double ax = gp[ngp - 1][0], ay = gp[ngp - 1][1], l = hypot(x - ax, y - ay);
    int n = (int)ceil(l / 2);
    for (int i = 1; i <= n && ngp < GMAX; i++) { gp[ngp][0] = (float)(ax + (x - ax) * i / n); gp[ngp][1] = (float)(ay + (y - ay) * i / n); gdone[ngp] = 0; gfirst[ngp++] = 0; }
}
static void g_load(const char *s)
{
    ngp = 0;
    while (*s) {
        char kind = *s++, *e;
        double v[60];
        int n = 0;
        for (; n < 60; n++) { v[n] = strtod(s, &e); if (e == s) break; s = e; }
        while (*s == ' ') s++;
        if (kind == 'l') for (int i = 0; i + 1 < n; i += 2) g_point(v[i], v[i + 1], !i);
        else if (kind == 'o' || kind == 'a') {
            double a = kind == 'o' ? -90 : v[4], b = kind == 'o' ? 270 : v[5];
            for (int i = 0; i <= 90; i++) { double t = (a + (b - a) * i / 90) * M_PI / 180; g_point(v[0] + v[2] * cos(t), v[1] + v[3] * sin(t), !i); }
        }
        else if (kind == '*') for (int i = 0; i <= 10; i++) { double t = i * M_PI / 5 - M_PI / 2, r = i % 2 ? v[2] * .42 : v[2]; g_point(v[0] + r * cos(t), v[1] + r * sin(t), !i); }
        else if (kind == 's') for (int i = 0; i + 3 < n; i += 2) {
            double *b = v + i, *c = b + 2, *a = i ? b - 2 : b, *d = i + 5 < n ? c + 2 : c;
            for (int k = i ? 1 : 0; k <= 16; k++) {
                double t = k / 16., q[2];
                for (int j = 0; j < 2; j++) q[j] = .5 * (2 * b[j] + (c[j] - a[j]) * t + (2 * a[j] - 5 * b[j] + 4 * c[j] - d[j]) * t * t + (3 * b[j] - a[j] - 3 * c[j] + d[j]) * t * t * t);
                g_point(q[0], q[1], !i && !k);
            }
        }
    }
}
#endif
