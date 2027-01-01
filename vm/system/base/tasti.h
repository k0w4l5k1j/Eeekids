/* tasti.h: the last page of every "?": the list of actions and keys, and the page with the drawn keyboard, where the keys are tried (only when "Tastiera" is switched on). Only aiuto.h includes it.
   A drawing of the keyboard of the Eee PC 701 (Italian). The rows of aiuto_key() are the things to try: the page asks for one,
   the keys that he presses light up, and when they are the right ones the action lights up too. Nothing happens in the app.
   Also here: the small icons (art/icone24.png and icone36.png, white, made by tools/icone.py). */
#ifndef TASTI_H
#define TASTI_H
enum { IC_ANNULLA, IC_RIFAI, IC_COPIA, IC_INCOLLA, IC_TAGLIA, IC_UGUALE, IC_TOGLI, IC_GIRA, IC_SPECCHIO, IC_DAVANTI, IC_DIETRO, IC_SALVA, IC_APRI, IC_NUOVO, IC_PLAY, IC_STOP, IC_LENTE, IC_PIU, IC_MENO,
       IC_SI, IC_NO, IC_MOUSE, IC_MOUSE_SIN, IC_MOUSE_DES, IC_ROTELLA, IC_TASTIERA, IC_IMMAGINE, IC_MATITA, IC_IDEA, IC_CHIUSO, IC_SU, IC_GIU, IC_SINISTRA, IC_DESTRA, IC_CASA, IC_MENU, IC_SCUDO, IC_FINESTRA,
       IC_TESTO, IC_GRASSETTO, IC_CORSIVO, IC_SOTTO, IC_ALLINEA_SIN, IC_ALLINEA_CEN, IC_ALLINEA_DES, IC_MUSICA, IC_STELLA, IC_MAIUSC, IC_TAB, IC_INVIO, IC_FILM, IC_OCCHIO, IC_COLORE, IC_INDIETRO, IC_AVANTI };

AIUTO void aiuto_icon(SDL_Surface *to, int icon, int x, int y, int size, Uint32 c)      /* size 24 or 36 */
{
    static SDL_Surface *all[2];
    int k = size > 24;
    if (!all[k]) {
        char p[700];
        snprintf(p, sizeof p, "%s/art/icone%d.png", getenv("EEE_DIR") ? getenv("EEE_DIR") : "/usr/local/lib/eee", k ? 36 : 24);
        SDL_Surface *s = IMG_Load(p);
        all[k] = s ? SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ARGB8888, 0) : NULL;
        SDL_FreeSurface(s);
        if (!all[k]) return;
    }
    SDL_SetSurfaceColorMod(all[k], (Uint8)(c >> 16), (Uint8)(c >> 8), (Uint8)c);
    size = k ? 36 : 24;
    SDL_BlitSurface(all[k], &(SDL_Rect){icon * size, 0, size, size}, to, &(SDL_Rect){x, y, 0, 0});
}
/* a mouse with the part to use in yellow. which: 1 click, 2 drag, 3 right button, 4 wheel, 5 only moving */
AIUTO void aiuto_mouse(SDL_Surface *to, int which, int x, int y, int size, Uint32 body, Uint32 part)
{
    if (which == 1 || which == 2) aiuto_icon(to, IC_MOUSE_SIN, x, y, size, part);
    if (which == 3 || which == 6) aiuto_icon(to, IC_MOUSE_DES, x, y, size, part);
    aiuto_icon(to, IC_MOUSE, x, y, size, body);
    if (which == 4) aiuto_icon(to, IC_ROTELLA, x, y, size, part);
    if (which == 2 || which >= 5) aiuto_icon(to, IC_DESTRA, x + size * 3 / 4, y, size, part);
}

/* the keys, as they are on the real keyboard: 0-1500 from left to right */
typedef struct { const char *say; short x0, x1, row, icon; SDL_Scancode code; } Tasto;
static const Tasto TASTI[] = {
#define T0(n, s, c) {s, n * 1500 / 17, (n + 1) * 1500 / 17, 0, -1, SDL_SCANCODE_##c}
    T0(0, "Esc", ESCAPE), T0(1, "\\", GRAVE), T0(2, "F1", F1), T0(3, "F2", F2), T0(4, "F3", F3), T0(5, "F4", F4), T0(6, "F5", F5), T0(7, "F6", F6), T0(8, "F7", F7), T0(9, "F8", F8), T0(10, "F9", F9), T0(11, "F10", F10), T0(12, "F11", F11), T0(13, "F12", F12),
    T0(14, "Pausa", PAUSE), T0(15, "Canc", DELETE), T0(16, "Ins", INSERT),
#define T1(n, s, c) {s, n * 114, (n + 1) * 114, 1, -1, SDL_SCANCODE_##c}
    T1(0, "1", 1), T1(1, "2", 2), T1(2, "3", 3), T1(3, "4", 4), T1(4, "5", 5), T1(5, "6", 6), T1(6, "7", 7), T1(7, "8", 8), T1(8, "9", 9), T1(9, "0", 0), T1(10, "'", MINUS), T1(11, "ì", EQUALS), {"", 1368, 1500, 1, IC_SINISTRA, SDL_SCANCODE_BACKSPACE},
#define T2(n, s, c) {s, 104 + n * 114, 218 + n * 114, 2, -1, SDL_SCANCODE_##c}
    {"", 0, 104, 2, IC_TAB, SDL_SCANCODE_TAB}, T2(0, "Q", Q), T2(1, "W", W), T2(2, "E", E), T2(3, "R", R), T2(4, "T", T), T2(5, "Y", Y), T2(6, "U", U), T2(7, "I", I), T2(8, "O", O), T2(9, "P", P), {"è", 1244, 1330, 2, -1, SDL_SCANCODE_LEFTBRACKET}, {"+", 1330, 1416, 2, -1, SDL_SCANCODE_RIGHTBRACKET}, {"ù", 1416, 1500, 2, -1, SDL_SCANCODE_BACKSLASH},
#define T3(n, s, c) {s, 114 + n * 114, 228 + n * 114, 3, -1, SDL_SCANCODE_##c}
    {"", 0, 114, 3, IC_CHIUSO, SDL_SCANCODE_CAPSLOCK}, T3(0, "A", A), T3(1, "S", S), T3(2, "D", D), T3(3, "F", F), T3(4, "G", G), T3(5, "H", H), T3(6, "J", J), T3(7, "K", K), T3(8, "L", L), {"ò", 1140, 1232, 3, -1, SDL_SCANCODE_SEMICOLON}, {"à", 1232, 1322, 3, -1, SDL_SCANCODE_APOSTROPHE}, {"", 1322, 1500, 3, IC_INVIO, SDL_SCANCODE_RETURN},
#define T4(n, s, c) {s, 172 + n * 114, 286 + n * 114, 4, -1, SDL_SCANCODE_##c}
    {"", 0, 172, 4, IC_MAIUSC, SDL_SCANCODE_LSHIFT}, T4(0, "Z", Z), T4(1, "X", X), T4(2, "C", C), T4(3, "V", V), T4(4, "B", B), T4(5, "N", N), T4(6, "M", M), {",", 970, 1088, 4, -1, SDL_SCANCODE_COMMA}, {".", 1088, 1182, 4, -1, SDL_SCANCODE_PERIOD}, {"-", 1182, 1276, 4, -1, SDL_SCANCODE_SLASH}, {"", 1276, 1388, 4, IC_SU, SDL_SCANCODE_UP}, {"<", 1388, 1500, 4, -1, SDL_SCANCODE_NONUSBACKSLASH},
    {"Ctrl", 0, 118, 5, -1, SDL_SCANCODE_LCTRL}, {"Fn", 118, 232, 5, -1, SDL_SCANCODE_UNKNOWN}, {"", 232, 330, 5, IC_CASA, SDL_SCANCODE_LGUI}, {"Alt", 330, 442, 5, -1, SDL_SCANCODE_LALT}, {"Spazio", 442, 978, 5, -1, SDL_SCANCODE_SPACE}, {"AltGr", 978, 1070, 5, -1, SDL_SCANCODE_RALT}, {"", 1070, 1162, 5, IC_MENU, SDL_SCANCODE_APPLICATION},
    {"", 1162, 1276, 5, IC_SINISTRA, SDL_SCANCODE_LEFT}, {"", 1276, 1388, 5, IC_GIU, SDL_SCANCODE_DOWN}, {"", 1388, 1500, 5, IC_DESTRA, SDL_SCANCODE_RIGHT}
};
#define NTASTI ((int)SDL_arraysize(TASTI))
#define TASTO_FN 71
AIUTO int tasto_code(SDL_Scancode c)            /* the number of a key in the drawing; -1 when it is not there */
{
    c = c == SDL_SCANCODE_KP_ENTER ? SDL_SCANCODE_RETURN : c == SDL_SCANCODE_RSHIFT ? SDL_SCANCODE_LSHIFT : c == SDL_SCANCODE_RCTRL ? SDL_SCANCODE_LCTRL : c == SDL_SCANCODE_NONUSHASH ? SDL_SCANCODE_BACKSLASH
      : c == SDL_SCANCODE_KP_PLUS ? SDL_SCANCODE_RIGHTBRACKET : c == SDL_SCANCODE_KP_MINUS ? SDL_SCANCODE_SLASH : c == SDL_SCANCODE_PAGEUP ? SDL_SCANCODE_UP : c == SDL_SCANCODE_PAGEDOWN ? SDL_SCANCODE_DOWN
      : c >= SDL_SCANCODE_KP_1 && c <= SDL_SCANCODE_KP_0 ? (SDL_Scancode)(SDL_SCANCODE_1 + (c - SDL_SCANCODE_KP_1)) : c;
    for (int i = 0; i < NTASTI; i++) if (TASTI[i].code == c && c != SDL_SCANCODE_UNKNOWN) return i;
    return -1;
}

/* what a row like "Ctrl + Z", "Frecce", "1 - 4" or "Tasto destro" asks for */
typedef struct { Uint8 any[96]; int ctrl, shift, fn, mouse, n; const char *name; int icon; } Prova;
AIUTO void prova_add(Prova *p, SDL_Scancode c) { int i = tasto_code(c); if (i >= 0 && !p->any[i]) { p->any[i] = 1; p->n++; } }
AIUTO void prova_read(Prova *p, const char *s)
{
    static const struct { const char *key; const char *name; int icon; } KNOWN[] = {
        {"Ctrl + Z", "Annulla", IC_ANNULLA}, {"Ctrl + Y", "Rifà", IC_RIFAI}, {"Ctrl + C", "Copia", IC_COPIA}, {"Ctrl + V", "Incolla", IC_INCOLLA}, {"Ctrl + X", "Taglia", IC_TAGLIA}, {"Ctrl + D", "Uguale", IC_UGUALE}, {"Canc", "Togli", IC_TOGLI},
        {"Ctrl + S", "Salva", IC_SALVA}, {"Ctrl + O", "Apri", IC_APRI}, {"Ctrl + N", "Nuovo", IC_NUOVO}, {"R", "Gira", IC_GIRA}, {"+ e −", "Più, meno", IC_LENTE}, {"Ctrl + G", "Grassetto", IC_GRASSETTO}, {"Ctrl + F", "Cerca", IC_LENTE}, {"Esc", "Indietro", IC_INDIETRO}, {"F1", "Guida", -2}};
    static const struct { const char *word; SDL_Scancode c[4]; } WORD[] = {
        {"Invio", {SDL_SCANCODE_RETURN}}, {"Esc", {SDL_SCANCODE_ESCAPE}}, {"Spazio", {SDL_SCANCODE_SPACE}}, {"Tab", {SDL_SCANCODE_TAB}}, {"F1", {SDL_SCANCODE_F1}}, {"Frecce", {SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT, SDL_SCANCODE_UP, SDL_SCANCODE_DOWN}},
        {"Destra", {SDL_SCANCODE_RIGHT}}, {"sinistra", {SDL_SCANCODE_LEFT}}, {"Su", {SDL_SCANCODE_UP}}, {"su,", {SDL_SCANCODE_UP}}, {"giù", {SDL_SCANCODE_DOWN}}, {"Giù", {SDL_SCANCODE_DOWN}}, {"Cancella", {SDL_SCANCODE_BACKSPACE}}, {"−", {SDL_SCANCODE_SLASH}}};
    int a, b;
    char one;
    memset(p, 0, sizeof *p); p->icon = -1; p->name = s;
    for (size_t i = 0; i < SDL_arraysize(KNOWN); i++) if (!strcmp(s, KNOWN[i].key)) { p->name = KNOWN[i].name; p->icon = KNOWN[i].icon; }
    p->ctrl = !strncmp(s, "Ctrl", 4); p->shift = !strncmp(s, "Maiusc", 6); p->fn = strstr(s, "Pag") != NULL;
    p->mouse = strstr(s, "Destro +") ? 6 : strstr(s, "estro") ? 3 : strstr(s, "Trascina") || strstr(s, "trascina") ? 2 : strstr(s, "Clic") ? 1 : strstr(s, "Rotella") ? 4 : strstr(s, "Muovi") || !strcmp(s, "Mouse") ? 5 : 0;
    if (strstr(s, "accensione")) return;
    if (sscanf(s, "%d - %d", &a, &b) == 2) { for (int i = a; i <= b; i++) prova_add(p, i ? (SDL_Scancode)(SDL_SCANCODE_1 + i - 1) : SDL_SCANCODE_0); return; }
    if (!strcmp(s, "Lettere")) { for (int i = 0; i < 26; i++) prova_add(p, (SDL_Scancode)(SDL_SCANCODE_A + i)); return; }
    if (strstr(s, "Canc") && !strstr(s, "Cancella")) prova_add(p, SDL_SCANCODE_DELETE);
    for (size_t i = 0; i < SDL_arraysize(WORD); i++) if (strstr(s, WORD[i].word)) for (int k = 0; k < 4; k++) prova_add(p, WORD[i].c[k]);
    for (const char *c = s; *c; c += strcspn(c, " ,"), c += strspn(c, " ,"))     /* single letters: "M S C T", "Ctrl + N, O", "+ e −" */
        if (sscanf(c, "%c", &one) == 1 && (!c[1] || c[1] == ' ' || c[1] == ',')) {
            if (one >= 'A' && one <= 'Z') prova_add(p, (SDL_Scancode)(SDL_SCANCODE_A + one - 'A'));
            else if (one >= '0' && one <= '9') prova_add(p, one == '0' ? SDL_SCANCODE_0 : (SDL_Scancode)(SDL_SCANCODE_1 + one - '1'));
            else if (one == '+' && !p->ctrl && !p->shift && !p->mouse) prova_add(p, SDL_SCANCODE_RIGHTBRACKET);
            else if (one == '+' && p->mouse == 4) prova_add(p, SDL_SCANCODE_RIGHTBRACKET);
            else if (one == '-' && c > s) prova_add(p, SDL_SCANCODE_SLASH);
        }
}

/* the list: every action with its keys, or what to do with the mouse. The drawn keyboard comes only when he switches it on; ~/.vedi_tasti keeps that for every program */
AIUTO int tasti_accesa(int put)                 /* put: 1 on, 0 off, -1 only ask */
{
    char p[600];
    snprintf(p, sizeof p, "%s/.vedi_tasti", getenv("HOME") ? getenv("HOME") : "");
    if (put == 1) { FILE *f = fopen(p, "w"); if (f) fclose(f); return 1; }
    if (put == 0) { remove(p); return 0; }
    FILE *f = fopen(p, "r");
    if (f) fclose(f);
    return f != NULL;
}
AIUTO void tasti_leva(SDL_Surface *s, TTF_Font *f, SDL_Rect r, int yes, int hover, Uint32 words)        /* the switch "Tastiera", 134 x 44 */
{
    aiuto_text(s, f, "Tastiera", r.x + 4, r.y + 22 - TTF_FontHeight(f) / 2, words, 0);
    if (hover) aiuto_box(s, r.x + r.w - 57, r.y + 7, 56, 30, 15, 0, words);
    aiuto_box(s, r.x + r.w - 54, r.y + 10, 50, 24, 12, 0, yes ? 0x2fa866 : 0x9a86b4);
    aiuto_box(s, r.x + r.w - (yes ? 26 : 52), r.y + 12, 20, 20, 10, 0, 0xffffff);
}
/* the keys of a row as small keys, ending at x; to NULL: only how wide */
AIUTO int tasti_tappi(SDL_Surface *to, TTF_Font *f, const char *key, const Prova *q, int x, int y, int lit, Uint32 c)
{
    char a[60];
    int w = 0, tw;
    const char *from[6];
    int len[6], n = 0;
    for (const char *c = key; n < 6; ) {        /* "Ctrl + Z" has two; "+" and "+ e -" are one */
        const char *p = strstr(c, " + ");
        from[n] = c; len[n++] = p ? (int)(p - c) : (int)strlen(c);
        if (!p) break;
        c = p + 3;
    }
    for (int i = 0; i < n; i++) { snprintf(a, sizeof a, "%.*s", len[i], from[i]); TTF_SizeUTF8(f, a, &tw, NULL); w += SDL_max(28, tw + 16) + (i ? 18 : 0); }
    if (!to) return w;
    x -= w;
    for (int i = 0; i < n; i++) {
        snprintf(a, sizeof a, "%.*s", len[i], from[i]); TTF_SizeUTF8(f, a, &tw, NULL);
        int kw = SDL_max(28, tw + 16);
        if (i) { aiuto_box(to, x + 5, y + 11, 8, 2, 1, 0, 0x9a86b4); aiuto_box(to, x + 8, y + 8, 2, 8, 1, 0, 0x9a86b4); x += 18; }
        aiuto_box(to, x, y, kw, 26, 7, 0, lit ? 0xe09a1c : 0xb9a5d6); aiuto_box(to, x, y, kw, 23, 7, 0, lit ? 0xffd45c : q->mouse ? 0xe6d9f5 : c);
        aiuto_text(to, f, a, x + (kw - tw) / 2, y + 11 - TTF_FontHeight(f) / 2, 0x35104f, 0);
        x += kw;
    }
    return w;
}
/* all the rows in two columns, with a title for each kind. white: on a white card. Gives how high it is */
AIUTO int tasti_lista(SDL_Surface *to, TTF_Font *f, const Prova *pr, int n, int x, int y, int w, int most, int white, int lit)
{
    static const char *HEAD[3] = {"Con il mouse", "Con la tastiera", "Tieni premuto Ctrl"};
    int order[AIUTO_KEYS], kind[AIUTO_KEYS], h[AIUTO_KEYS], m = 0, gap = 28, cw = (w - gap) / 2, lh = TTF_FontHeight(f) > 19 ? 21 : 17, best = 1 << 20, cut = n, pad = n <= 8 ? 20 : 12;
    for (int g = 0; g < 3; g++) for (int i = 0; i < n; i++) if ((pr[i].mouse ? 0 : pr[i].ctrl ? 2 : 1) == g) { order[m] = i; kind[m++] = g; }
    for (int i = 0; i < n; i++) { int o = order[i], k = tasti_tappi(NULL, f, aiuto_keys[o].key, &pr[o], 0, 0, 0, 0); h[i] = SDL_max(26, aiuto_para(NULL, f, aiuto_keys[o].say, 0, 0, cw - k - 46, lh, 0, NULL) * lh); }
#define ALTO(a, b) ({ int t_ = 0; for (int i_ = a; i_ < b; i_++) t_ += h[i_] + pad + (i_ == a || kind[i_] != kind[i_ - 1] ? 30 : 0); t_; })
    for (;;) {
        best = 1 << 20;
        for (int c = 1; c <= n; c++) { int t = SDL_max(ALTO(0, c), ALTO(c, n)) + (c < n && kind[c] == kind[c - 1] ? 70 : 0); if (t < best) { best = t; cut = c; } }        /* better a cut between two kinds */
        if (SDL_max(ALTO(0, cut), ALTO(cut, n)) <= most || pad <= 2) break;
        pad--;
    }
    for (int c = 0; to && c < 2; c++) {
        int cx = x + c * (cw + gap), v = y;
        for (int i = c ? cut : 0; i < (c ? n : cut); i++) {
            int o = order[i], on = o == lit;
            const Prova *q = &pr[o];
            char say[300];
            if (i == (c ? cut : 0) || kind[i] != kind[i - 1]) { aiuto_text(to, f, HEAD[kind[i]], cx, v + 4, white ? 0x8a5cc0 : 0xffd45c, 0); v += 30; }
            if (on) aiuto_box(to, cx - 6, v - SDL_min(pad / 2, 5), cw + 12, h[i] + 2 * SDL_min(pad / 2, 5), 10, 0, white ? 0xfff0c2 : 0x7d4fa3);
            else if (i + 1 < (c ? n : cut) && kind[i + 1] == kind[i]) aiuto_box(to, cx + 34, v + h[i] + pad / 2, cw - 34, 1, 0, 0, white ? 0xe9dff4 : 0x5b2a82);
            Uint32 ink = white ? 0x35104f : 0xffffff;
            if (q->mouse) aiuto_mouse(to, q->mouse == 2 ? 1 : q->mouse == 6 ? 3 : q->mouse == 5 ? 0 : q->mouse, cx, v + h[i] / 2 - 12, 24, ink, white ? 0xf0a800 : 0xffd45c);
            else if (q->icon == -2) aiuto_text(to, aiuto_f20, "?", cx + 12, v + h[i] / 2 - 13, ink, 1);
            else aiuto_icon(to, q->icon >= 0 ? q->icon : strstr(aiuto_keys[o].key, "Frecce") ? IC_DESTRA : strstr(aiuto_keys[o].key, "Spazio") ? IC_PLAY : IC_TASTIERA, cx, v + h[i] / 2 - 12, 24, ink);
            snprintf(say, sizeof say, "%s", aiuto_keys[o].say);
            if (say[0] >= 'a' && say[0] <= 'z') say[0] = (char)(say[0] - 32);
            int k = tasti_tappi(to, f, aiuto_keys[o].key, q, cx + cw, v + (h[i] - 26) / 2, on, white ? 0xf8f4fd : 0xffffff), nl = aiuto_para(NULL, f, say, 0, 0, cw - k - 46, lh, 0, NULL);
            aiuto_para(to, f, say, cx + 34, v + (h[i] - nl * lh) / 2 - 1, cw - k - 46, lh, ink, NULL);
            v += h[i] + pad;
        }
    }
    return SDL_max(ALTO(0, cut), ALTO(cut, n));
#undef ALTO
}

/* the page. Gives 1: finished, -1: back to the page before */
AIUTO int aiuto_prova(int can_back)
{
    enum { KX = 34, KW = 732, KY = 252 };
    SDL_Surface *s = SDL_GetWindowSurface(aiuto_win), *bg = NULL;
    TTF_Font *f12, *f15;
    char p[700], head[200], sub[300];
    const char *dir_ = getenv("EEE_DIR") ? getenv("EEE_DIR") : "/usr/local/lib/eee";
    Prova pr[AIUTO_KEYS];
    Uint8 done[AIUTO_KEYS] = {0}, lit[96] = {0};
    int n = aiuto_nkeys, now = 0, ok = -1, on = -1, out = 0, again = 1, ndone = 0, all = 0, mlit = 0, dx = 0, dy = 0, held = 0, tw;
    Uint32 when = 0, mwhen = 0, touched = SDL_GetTicks();
    SDL_Rect r[AIUTO_KEYS + 3];
    int keyb = tasti_accesa(-1);
    if (!s || !n) return 1;
    snprintf(p, sizeof p, "%s/art/Rubik-Bold.ttf", dir_);
    f12 = TTF_OpenFont(p, 12); f15 = TTF_OpenFont(p, 15);
    if (!f12 || !f15) { if (f12) TTF_CloseFont(f12); if (f15) TTF_CloseFont(f15); return 1; }
    for (int i = 0; i < n; i++) prova_read(&pr[i], aiuto_keys[i].key);
    int rows = n > 16 ? 3 : n > 6 ? 2 : 1, cols = (n + rows - 1) / rows, cw = SDL_min(190, (760 - 6 * (cols - 1)) / cols), ch = rows == 3 ? 29 : rows == 2 ? 41 : 56, cx = 20 + (760 - cols * cw - 6 * (cols - 1)) / 2;
    for (int i = 0; i < n; i++) r[i] = (SDL_Rect){cx + i % cols * (cw + 6), (rows == 3 ? 66 : rows == 2 ? 68 : 82) + i / cols * (rows == 3 ? 33 : 47), cw, ch};
    r[n] = (SDL_Rect){20, 10, 118, 44}; r[n + 1] = (SDL_Rect){640, 10, 140, 44}; r[n + 2] = (SDL_Rect){484, 10, 138, 44};
    for (int i = 0; i < n; i++) if (pr[i].ctrl) { now = i; break; }             /* begins with a real shortcut, when there is one */
    bg = SDL_CreateRGBSurfaceWithFormat(0, s->w, s->h, 32, s->format->format);
    if (bg) for (int y = 0; y < bg->h; y++) { Uint32 c = aiuto_mix(0x35104f, 0x4a1c70, y * 255 / bg->h), *o = (Uint32 *)((Uint8 *)bg->pixels + y * bg->pitch); for (int x = 0; x < bg->w; x++) o[x] = c; }
    while (!out) {
        SDL_Event ev;
        if (again && (s = SDL_GetWindowSurface(aiuto_win))) {
            const Prova *q = &pr[now];
            const char *k = aiuto_keys[now].key;
            SDL_BlitSurface(bg, NULL, s, NULL);
            aiuto_box(s, r[n].x, 10, 118, 44, 22, 0, on == n ? 0xffd45c : 0xffffff);
            aiuto_icon(s, IC_INDIETRO, 26, 20, 24, 0x35104f); aiuto_text(s, aiuto_f18, "Indietro", 50, 21, 0x35104f, 0);
            aiuto_text(s, aiuto_f28, keyb ? "Prova i tasti" : "Azioni e tasti", 154, 14, 0xffffff, 0);
            tasti_leva(s, aiuto_f18, r[n + 2], keyb, on == n + 2, 0xffffff);
            aiuto_box(s, r[n + 1].x, 10, 140, 44, 22, 0, on == n + 1 ? 0xffffff : 0xffd45c);
            aiuto_text(s, aiuto_f18, "Ho capito", 710, 21, 0x35104f, 1);
            if (!keyb) { tasti_lista(s, n <= 9 ? aiuto_f18 : f15, pr, n, 26, n <= 9 ? 84 : 66, 748, 404 - (n <= 9 ? 18 : 0), 0, ok); SDL_UpdateWindowSurface(aiuto_win); }
            for (int i = 0; keyb && i < n; i++) {
                int bright = i == ok, x = r[i].x, y = r[i].y;
                Uint32 c = bright ? 0x35104f : 0xffffff;
                if (bright) aiuto_box(s, x - 3, y - 3, cw + 6, ch + 6, 15, 0, 0xffffff);
                else if (i == now && !all) aiuto_box(s, x - 3, y - 3, cw + 6, ch + 6, 15, 0, 0xffd45c);
                aiuto_box(s, x, y, cw, ch, 12, 0, bright ? 0xffd45c : on == i ? 0x7d4fa3 : 0x5f2a8a);
                int ic = pr[i].icon >= 0 || (pr[i].mouse && !pr[i].n) || pr[i].icon == -2, room = cw - (ic ? 40 : 12);
                TTF_Font *f = aiuto_f18;
                TTF_SizeUTF8(f, pr[i].name, &tw, NULL);
                if (tw > room) { f = f15; TTF_SizeUTF8(f, pr[i].name, &tw, NULL); }
                if (tw > room) { f = f12; TTF_SizeUTF8(f, pr[i].name, &tw, NULL); }
                if (tw > room) ic = 0;
                int bx = x + (cw - tw - (ic ? 30 : 0)) / 2;
                if (ic && pr[i].icon >= 0) aiuto_icon(s, pr[i].icon, bx, y + ch / 2 - 12, 24, c);
                else if (ic && pr[i].icon == -2) aiuto_text(s, aiuto_f20, "?", bx + 10, y + ch / 2 - 12, c, 1);
                else if (ic) aiuto_mouse(s, pr[i].mouse == 2 ? 1 : pr[i].mouse == 6 ? 3 : pr[i].mouse, bx, y + ch / 2 - 12, 24, c, bright ? 0x9a5a00 : 0xffd45c);
                aiuto_text(s, f, pr[i].name, bx + (ic ? 30 : 0), y + ch / 2 - TTF_FontHeight(f) / 2, c, 0);
                if (done[i]) { aiuto_box(s, x + cw - 14, y - 6, 20, 20, 10, 0, 0x2fa866); for (int j = 0; j <= 10; j++) aiuto_box(s, x + cw - 9 + j - (j > 3 ? 0 : 0), y + 4 + (j < 4 ? j : 6 - j), 2.6, 2.6, 1.3, 0, 0xffffff); }
            }
            if (keyb) {
            int good = ok >= 0;
            if (all && !good) { snprintf(head, sizeof head, "Bravo, le hai provate tutte!"); snprintf(sub, sizeof sub, "Ora usale: ritrovi questa pagina quando vuoi, con il punto interrogativo."); }
            else if (good) {
                snprintf(head, sizeof head, "Ecco: %s", pr[ok].icon >= 0 || pr[ok].icon == -2 ? pr[ok].name : aiuto_keys[ok].key);
                const char *w = aiuto_keys[ok].say;
                if (!strcmp(w, "annulla")) w = "Torna indietro di un passo, in tutti i programmi";
                else if (!strcmp(w, "rifà")) w = "Rimette quello che hai annullato, in tutti i programmi";
                else if (!strcmp(w, "salva")) w = "Mette il lavoro in I miei lavori, in tutti i programmi";
                else if (!strcmp(w, "copia")) w = "Poi con Ctrl + V la incolli, anche in un altro programma";
                else if (!strcmp(w, "incolla")) w = "Mette qui quello che hai copiato, anche da un altro programma";
                snprintf(sub, sizeof sub, "%s%s", w, !strcmp(aiuto_keys[ok].key, "Esc") ? ". Premilo ancora per uscire da qui" : "");
                if (sub[0] >= 'a' && sub[0] <= 'z') sub[0] = (char)(sub[0] - 32);
            } else {
                int one = q->n == 1;
                snprintf(sub, sizeof sub, "Serve a questo: %s", aiuto_keys[now].say);
                if (q->ctrl || q->shift) {
                    const char *m = q->ctrl ? "Ctrl" : "Maiusc", *b = strchr(k, '+');
                    b = b ? b + 2 : "";
                    if (held) snprintf(head, sizeof head, "Bene, %s è giù. Ora premi %s", m, b);
                    else snprintf(head, sizeof head, "Provaci: tieni premuto %s e premi %s", m, b);
                } else if (q->fn) snprintf(head, sizeof head, held ? "Fn è giù. Ora premi la freccia su o giù" : "Provaci: tieni premuto Fn e premi la freccia su o giù");
                else if (q->mouse && !q->n) snprintf(head, sizeof head, "Provaci qui: %s", q->mouse == 1 ? "clicca sulla tastiera disegnata" : q->mouse == 2 ? "tieni premuto e muovi il mouse" : q->mouse == 3 ? "clicca con il tasto destro" : q->mouse == 4 ? "gira la rotella" : q->mouse == 6 ? "tieni premuto il tasto destro e muovi" : "muovi il mouse");
                else if (!q->n) snprintf(head, sizeof head, "%s", k);
                else snprintf(head, sizeof head, one ? "Provaci: premi %s" : "Provaci: premi uno di questi tasti: %s", !strcmp(k, "Canc") ? "Canc, in alto a destra" : k);
            }
            aiuto_box(s, 20, 168, 760, 66, 16, 0, good ? 0x1f7a4b : 0x2c0c45);
            aiuto_box(s, 32, 179, 44, 44, 22, 0, good || all ? 0x2fa866 : 0xffffff);
            if (good || all) aiuto_icon(s, all && !good ? IC_STELLA : IC_SI, 42, 189, 24, 0xffffff);
            else if (q->icon >= 0) aiuto_icon(s, q->icon, 42, 189, 24, 0x35104f);
            else aiuto_icon(s, IC_TASTIERA, 42, 189, 24, 0x35104f);
            aiuto_text(s, aiuto_f20, head, 90, 176, 0xffffff, 0);
            aiuto_text(s, f15, sub, 90, 205, good ? 0xffffff : 0xd6c4ec, 0);
            if (good ? pr[ok].mouse || mlit : q->mouse) aiuto_mouse(s, good ? pr[ok].mouse : q->mouse, 716, 183, 36, 0xffffff, 0xffd45c);
            aiuto_box(s, 20, 242, 760, 230, 18, 0, 0x2c0c45);
            for (int i = 0; i < NTASTI; i++) {
                const Tasto *t = &TASTI[i];
                int x = KX + t->x0 * KW / 1500 + 2, w = KX + t->x1 * KW / 1500 - 2 - x, h = t->row ? 33 : 24, y = KY + (t->row ? 28 + (t->row - 1) * 37 : 0);
                int ask = !good && !all && (q->any[i] || (q->ctrl && t->code == SDL_SCANCODE_LCTRL) || (q->shift && t->code == SDL_SCANCODE_LSHIFT) || (q->fn && i == TASTO_FN) || (q->fn && (t->code == SDL_SCANCODE_UP || t->code == SDL_SCANCODE_DOWN)));
                if (lit[i]) aiuto_box(s, x - 3, y - 3, w + 6, h + 6, 9, 0, 0xffffff);
                else if (ask) aiuto_box(s, x - 3, y - 3, w + 6, h + 6, 9, 0, 0xffd45c);
                aiuto_box(s, x, y, w, h, 6, 0, lit[i] ? 0xe09a1c : 0xb9a5d6);
                aiuto_box(s, x, y, w, h - 3, 6, 0, lit[i] ? 0xffd45c : 0xffffff);
                if (t->icon >= 0) aiuto_icon(s, t->icon, x + w / 2 - 12, y + h / 2 - 13, 24, 0x35104f);
                else { TTF_Font *f = t->row && (!t->say[1] || (t->say[0] & 0x80)) ? f15 : f12; aiuto_text(s, f, t->say, x + w / 2, y + (h - 3) / 2 - TTF_FontHeight(f) / 2, 0x35104f, 1); }
            }
            SDL_UpdateWindowSurface(aiuto_win);
            }
        }
        again = 0;
        int next = 0, hit = -1, fits = -1;
        if (aiuto_quiet && SDL_GetTicks() - touched > aiuto_quiet) { out = 1; break; }
        if (!SDL_WaitEventTimeout(&ev, 200)) {
            if (mlit && SDL_GetTicks() - mwhen > 600) { mlit = 0; again = 1; }
            int down = 0;
            for (int i = 0; i < NTASTI; i++) down |= lit[i];
            if (ok >= 0 && !down && SDL_GetTicks() - when > 1700 && !(ndone == n && !strcmp(aiuto_keys[ok].key, "Esc"))) next = 1;
        } else switch (ev.type) {
            case SDL_QUIT: SDL_PushEvent(&ev); out = 1; break;
            case SDL_WINDOWEVENT:
                if (ev.window.event == SDL_WINDOWEVENT_FOCUS_LOST) memset(lit, 0, sizeof lit);
                again = 1; break;
            case SDL_KEYUP: { int i = tasto_code(ev.key.keysym.scancode); if (i >= 0) lit[i] = 0; if (ev.key.keysym.scancode == SDL_SCANCODE_PAGEUP || ev.key.keysym.scancode == SDL_SCANCODE_PAGEDOWN) lit[TASTO_FN] = 0; again = 1; break; }
            case SDL_KEYDOWN: {
                int i = tasto_code(ev.key.keysym.scancode), ctrl = (ev.key.keysym.mod & KMOD_CTRL) != 0, shift = (ev.key.keysym.mod & KMOD_SHIFT) != 0, pag = ev.key.keysym.scancode == SDL_SCANCODE_PAGEUP || ev.key.keysym.scancode == SDL_SCANCODE_PAGEDOWN;
                touched = SDL_GetTicks();
                if (ev.key.repeat) break;
                if (ev.key.keysym.sym == SDLK_ESCAPE && !keyb) { out = 1; break; }
                if (ev.key.keysym.sym == SDLK_ESCAPE && ok >= 0 && !strcmp(aiuto_keys[ok].key, "Esc")) { out = 1; break; }
                if (i >= 0) lit[i] = 1;
                if (pag) lit[TASTO_FN] = 1;
                again = 1;
                for (int j = 0; j < n && i >= 0; j++) {
                    int w = j ? j <= now ? j - 1 : j : now;                 /* the one that is asked for comes first */
                    const Prova *q = &pr[w];
                    if (q->ctrl == ctrl && (!q->shift || shift) && (q->fn ? pag : !pag && q->any[i])) { fits = w; break; }
                }
                break;
            }
            case SDL_MOUSEWHEEL: fits = -2 - 4; break;
            case SDL_MOUSEMOTION:
                for (int i = keyb ? 0 : n; i < n + 3; i++) if (SDL_PointInRect(&(SDL_Point){ev.motion.x, ev.motion.y}, &r[i])) hit = i;
                if (hit != on) { on = hit; again = 1; }
                if (dx && abs(ev.motion.x - dx) + abs(ev.motion.y - dy) > 40) { fits = ev.motion.state & SDL_BUTTON_RMASK ? -2 - 6 : -2 - 2; dx = 0; }
                else if (!ev.motion.state && ok < 0 && pr[now].mouse == 5 && hit < 0) fits = -2 - 5;
                break;
            case SDL_MOUSEBUTTONDOWN:
                touched = SDL_GetTicks();
                for (int i = keyb ? 0 : n; i < n + 3; i++) if (SDL_PointInRect(&(SDL_Point){ev.button.x, ev.button.y}, &r[i])) hit = i;
                if (hit >= 0 && ev.button.button == SDL_BUTTON_LEFT) {
                    again = 1;
                    if (hit == n) out = can_back ? -1 : 1; else if (hit == n + 1) out = 1; else if (hit == n + 2) { keyb = tasti_accesa(!keyb); ok = -1; } else { now = hit; ok = -1; all = 0; }
                } else { dx = ev.button.x; dy = ev.button.y; }
                break;
            case SDL_MOUSEBUTTONUP:
                if (dx) fits = ev.button.button == SDL_BUTTON_RIGHT ? -2 - 3 : ev.button.button == SDL_BUTTON_LEFT ? -2 - 1 : -1;
                dx = 0; break;
        }
        if (fits < -1) {                        /* something done with the mouse: which row is it? */
            int m = -2 - fits;
            fits = -1;
            for (int j = 0; j < n; j++) { int w = j ? j <= now ? j - 1 : j : now; if (pr[w].mouse == m) { fits = w; mlit = 1; mwhen = SDL_GetTicks(); break; } }
        }
        if (fits >= 0) { ok = now = fits; ndone += !done[fits]; done[fits] = 1; when = SDL_GetTicks(); again = 1; }
        if (next) {
            ok = -1; again = 1; all = 1;
            for (int j = 1; j <= n && all; j++) if (!done[(now + j) % n]) { now = (now + j) % n; all = 0; }
        }
        int h_ = pr[now].ctrl ? lit[tasto_code(SDL_SCANCODE_LCTRL)] : pr[now].shift ? lit[tasto_code(SDL_SCANCODE_LSHIFT)] : lit[TASTO_FN];
        if (h_ != held) { held = h_; again = 1; }
    }
    SDL_FreeSurface(bg);
    TTF_CloseFont(f12); TTF_CloseFont(f15);
    return out;
}
#endif
