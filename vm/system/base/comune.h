/* comune.h: what the creative apps share. Include it after kit.h.
   1. "Vuoi salvare?"      chiedi_salva(NULL) shows the question over the page and gives SALVA, BUTTA or RESTA.
   2. The hidden draft     work that was not saved, kept in ~/.bozze/<app> for a power cut, the time limit or a sudden end. Never in "I miei lavori".
   3. Works of other apps  scegli_lavoro(...) shows them, prendi_immagine(name) loads one; che_lavoro(name) says which app made it.
   While one of these pages is open the clocks of the app stand still, and a request to close (SDL_QUIT) comes back to the app afterwards. */
#ifndef COMUNE_H
#define COMUNE_H
#include "kit.h"

enum { RESTA = -1, BUTTA = 0, SALVA = 1 };

/* ---------------------------------------------------------------- a question over the page
   Up to three buttons, the first is the main one (Invio). Gives the number of the button, or -1 for Esc and for SDL_QUIT. */
KIT int domanda(const char *title, const char *words, const char *const b[], int n)
{
    SDL_Surface *s = SDL_GetWindowSurface(win), *dark = s ? SDL_ConvertSurface(s, s->format, 0) : NULL;
    if (!dark) return -1;
    Uint32 from = SDL_GetTicks();
    int was = aiuto_open, on = -1, out = -2, again = 1, wide = 0, bw = 44, tw, w[3], ty;
    SDL_Rect r[3];
    aiuto_open = 1;
    if (n > 3) n = 3;
    for (int i = 0; i < n; i++) { TTF_SizeUTF8(f18, b[i], &tw, NULL); w[i] = SDL_max(110, tw + 44); bw += w[i] + (i ? 12 : 0); }
    int lines = aiuto_para(NULL, f18, words, 0, 0, 440, 25, 0, &wide);
    TTF_SizeUTF8(f28, title, &tw, NULL);
    bw = SDL_max(SDL_max(bw, wide + 60), tw + 60);
    int h = 30 + 40 + lines * 25 + 22 + 48 + 26, x = (W - bw) / 2, y = (H - h) / 2, bx = 0;
    for (int i = 0; i < n; i++) bx += w[i] + (i ? 12 : 0);
    bx = (W - bx) / 2;
    for (int i = n - 1; i >= 0; i--) { r[i] = (SDL_Rect){bx, y + h - 74, w[i], 48}; bx += w[i] + 12; }          /* the main one on the right */
    for (int v = 0; v < dark->h; v++) { Uint32 *o = (Uint32 *)((Uint8 *)dark->pixels + v * dark->pitch); for (int u = 0; u < dark->w; u++) o[u] = 0xff000000 | (o[u] >> 2 & 0x3f3f3f); }
    SDL_Cursor *cur = SDL_GetCursor(); SDL_SetCursor(SDL_GetDefaultCursor());
    while (out == -2) {
        SDL_Event ev;
        if (again && (s = SDL_GetWindowSurface(win))) {
            SDL_BlitSurface(dark, NULL, s, NULL);
            aiuto_box(s, x, y, bw, h, 22, 0, 0xffffff);
            aiuto_text(s, f28, title, W / 2, y + 26, 0x35104f, 1);
            ty = y + 70;
            aiuto_para(s, f18, words, (W - wide) / 2, ty, 440, 25, 0x59237c, NULL);
            for (int i = 0; i < n; i++) {
                if (on == i) aiuto_box(s, r[i].x - 4, r[i].y - 4, r[i].w + 8, r[i].h + 8, 28, 0, 0x35104f);
                aiuto_box(s, r[i].x, r[i].y, r[i].w, r[i].h, 24, 0, i ? 0xe6d9f4 : SUN);
                aiuto_text(s, f18, b[i], r[i].x + r[i].w / 2, r[i].y + 13, 0x35104f, 1);
            }
            SDL_UpdateWindowSurface(win);
        }
        again = 0;
        if (!SDL_WaitEventTimeout(&ev, 1000)) continue;
        if (ev.type == SDL_QUIT) { SDL_PushEvent(&ev); out = -1; }
        else if (ev.type == SDL_WINDOWEVENT) again = 1;
        else if (ev.type == SDL_KEYDOWN && !ev.key.repeat) {
            SDL_Keycode k = ev.key.keysym.sym;
            if (kit_key(&ev.key)) continue;
            if (k == SDLK_ESCAPE) out = -1;
            else if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) out = on < 0 ? 0 : on;
            else if (k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_TAB) { on = on < 0 ? 0 : (on + (k == SDLK_LEFT ? 1 : n - 1)) % n; again = 1; }
        } else if (ev.type == SDL_MOUSEMOTION || (ev.type == SDL_MOUSEBUTTONDOWN && ev.button.button == SDL_BUTTON_LEFT)) {
            int h_ = -1;
            for (int i = 0; i < n; i++) if (SDL_PointInRect(&(SDL_Point){ev.motion.x, ev.motion.y}, &r[i])) h_ = i;
            if (ev.type == SDL_MOUSEBUTTONDOWN) { if (h_ >= 0) out = h_; }
            else if (h_ != on) { on = h_; again = 1; }
        }
    }
    if ((s = SDL_GetWindowSurface(win))) SDL_BlitSurface(dark, NULL, s, NULL);
    SDL_FreeSurface(dark); SDL_SetCursor(cur);
    aiuto_open = was;
    aiuto_gone += SDL_GetTicks() - from;
    SDL_PushEvent(&(SDL_Event){.window = {.type = SDL_WINDOWEVENT, .event = SDL_WINDOWEVENT_EXPOSED}});            /* the app draws its page again */
    return out;
}
/* before leaving or replacing work that is not saved. words = NULL: the usual ones */
KIT int chiedi_salva(const char *words)
{
    static const char *const B[3] = {"Salva", "Non salvare", "Resta qui"};
    int a = domanda("Vuoi salvare?", words ? words : "Se salvi, lo ritrovi in I miei lavori.", B, 3);
    return a == 0 ? SALVA : a == 1 ? BUTTA : RESTA;
}

/* ---------------------------------------------------------------- the hidden draft
   One for each app, a file like the saved works, so the app opens it with its own function:
       bozza_salva(surface, name, data, len, MARK)     like save_work; name may be "" for work that has no name yet
       char file[256], name[256];
       if (bozza_c_e(file, name)) { bozza_dentro(); open_it(file); bozza_fuori(); ... name is "" when it never had one; it is still unsaved work }
       bozza_via()                                     after a real saving, and after "Non salvare"
   Between bozza_dentro() and bozza_fuori() workdir is the folder of the draft. */
static char bozza_vero[512];
KIT void bozza_dentro(void)
{
    if (*bozza_vero) return;
    const char *h = getenv("HOME");
    char p[400];
    snprintf(bozza_vero, sizeof bozza_vero, "%s", workdir);
    snprintf(p, sizeof p, "%s/.bozze", h ? h : "/tmp"); mkdir(p, 0755);
    snprintf(workdir, sizeof workdir, "%s/%s", p, aiuto_name); mkdir(workdir, 0755);
}
KIT void bozza_fuori(void) { if (*bozza_vero) { snprintf(workdir, sizeof workdir, "%s", bozza_vero); *bozza_vero = 0; } }
KIT void bozza_pulisci(const char *but)         /* takes away every draft except one */
{
    char p[1024];
    struct dirent *e;
    bozza_dentro();
    DIR *d = opendir(workdir);
    while (d && (e = readdir(d))) if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..") && (!but || strcmp(e->d_name, but))) { snprintf(p, sizeof p, "%s/%s", workdir, e->d_name); unlink(p); }
    if (d) closedir(d);
    bozza_fuori();
}
KIT void bozza_via(void) { bozza_pulisci(NULL); }
KIT int bozza_salva(SDL_Surface *s, const char *name, const void *data, size_t len, const char *mark)
{
    char n[256];                                /* a work of a folder: "Spazio|Razzo.png" */
    snprintf(n, sizeof n, "%s", name && *name ? name : "-nuovo.png");
    for (char *c = n; *c; c++) if (*c == '/') *c = '|';
    bozza_dentro();
    int ok = save_work(s, n, data, len, mark);
    bozza_fuori();
    if (ok) bozza_pulisci(n);
    return ok;
}
KIT int bozza_c_e(char file[256], char name[256])
{
    struct dirent *e;
    int found = 0;
    bozza_dentro();
    DIR *d = opendir(workdir);
    while (d && (e = readdir(d))) if (*e->d_name != '.') { snprintf(file, 256, "%s", e->d_name); snprintf(name, 256, "%s", *e->d_name == '-' ? "" : e->d_name); found = 1; for (char *c = name; *c; c++) if (*c == '|') *c = '/'; }
    if (d) closedir(d);
    bozza_fuori();
    return found;
}

/* ---------------------------------------------------------------- the menu of the right button, the same everywhere
       static const Voce M[] = {{IC_COPIA, "Copia", "Ctrl C", 1}, {IC_TOGLI, "Togli", "Canc", 1}, ...};
       int k = menu_destro(x, y, M, n);          the number of the line, -1 for nothing. on = 0: it can't be done now, so it is pale */
typedef struct { int icon; const char *say, *key; int on; } Voce;
KIT int menu_destro(int mx, int my, const Voce *v, int n)
{
    enum { RH = 38 };
    SDL_Surface *s = SDL_GetWindowSurface(win), *keep = s ? SDL_ConvertSurface(s, s->format, 0) : NULL;
    if (!keep) return -1;
    Uint32 from = SDL_GetTicks();
    int was = aiuto_open, on = -1, out = -2, again = 1, w = 0, tw, kw, h = n * RH + 12;
    aiuto_open = 1;
    for (int i = 0; i < n; i++) { TTF_SizeUTF8(f18, v[i].say, &tw, NULL); kw = 0; if (v[i].key) TTF_SizeUTF8(f15, v[i].key, &kw, NULL); w = SDL_max(w, 50 + tw + (kw ? kw + 26 : 0) + 20); }
    int x = mx + w + 6 > W ? SDL_max(4, mx - w) : mx + 2, y = SDL_clamp(my, 4, H - h - 4);
    SDL_Cursor *cur = SDL_GetCursor(); SDL_SetCursor(SDL_GetDefaultCursor());
    while (out == -2) {
        SDL_Event ev;
        if (again && (s = SDL_GetWindowSurface(win))) {
            SDL_BlitSurface(keep, NULL, s, NULL);
            aiuto_box(s, x - 2, y - 2, w + 4, h + 6, 16, 0, 0x22093a);
            aiuto_box(s, x, y, w, h, 14, 0, 0xffffff);
            for (int i = 0; i < n; i++) {
                Uint32 c = !v[i].on ? 0xc4b6d4 : v[i].icon == IC_TOGLI ? 0xd6304a : 0x35104f;
                int ry = y + 6 + i * RH;
                if (on == i) aiuto_box(s, x + 6, ry, w - 12, RH, 9, 0, 0xeadcfa);
                aiuto_icon(s, v[i].icon, x + 16, ry + 7, 24, c);
                aiuto_text(s, f18, v[i].say, x + 50, ry + 8, c, 0);
                if (v[i].key) { TTF_SizeUTF8(f15, v[i].key, &kw, NULL); aiuto_text(s, f15, v[i].key, x + w - 18 - kw, ry + 10, v[i].on ? 0x8b78a6 : 0xc4b6d4, 0); }
            }
            SDL_UpdateWindowSurface(win);
        }
        again = 0;
        if (!SDL_WaitEventTimeout(&ev, 1000)) continue;
        int hit = -1;
        if (ev.type == SDL_QUIT) { SDL_PushEvent(&ev); out = -1; }
        else if (ev.type == SDL_WINDOWEVENT) again = 1;
        else if (ev.type == SDL_KEYDOWN) {
            SDL_Keycode k = ev.key.keysym.sym;
            if (kit_key(&ev.key)) continue;
            if (k == SDLK_ESCAPE) out = -1;
            else if (k == SDLK_DOWN || k == SDLK_TAB || k == SDLK_UP) { int d = k == SDLK_UP ? n - 1 : 1, t = 0; if (on < 0) on = k == SDLK_UP ? 0 : n - 1; do on = (on + d) % n; while (!v[on].on && ++t < n); again = 1; }
            else if ((k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) && !ev.key.repeat && on >= 0 && v[on].on) out = on;
        } else if (ev.type == SDL_MOUSEMOTION || ev.type == SDL_MOUSEBUTTONDOWN || ev.type == SDL_MOUSEBUTTONUP) {
            int ex = ev.type == SDL_MOUSEMOTION ? ev.motion.x : ev.button.x, ey = ev.type == SDL_MOUSEMOTION ? ev.motion.y : ev.button.y;
            if (ex >= x && ex < x + w && ey >= y + 6 && ey < y + 6 + n * RH) hit = (ey - y - 6) / RH;
            if (ev.type == SDL_MOUSEMOTION) { if (hit >= 0 && !v[hit].on) hit = -1; if (hit != on) { on = hit; again = 1; } }
            else if (ev.type == SDL_MOUSEBUTTONDOWN) { if (hit < 0) out = -1; }
            else if (hit >= 0 && v[hit].on && (ev.button.button == SDL_BUTTON_LEFT || abs(ex - mx) + abs(ey - my) > 12)) out = hit;       /* also: hold the right button, move, let go */
        }
    }
    if ((s = SDL_GetWindowSurface(win))) SDL_BlitSurface(keep, NULL, s, NULL);
    SDL_FreeSurface(keep); SDL_SetCursor(cur);
    aiuto_open = was;
    aiuto_gone += SDL_GetTicks() - from;
    SDL_PushEvent(&(SDL_Event){.window = {.type = SDL_WINDOWEVENT, .event = SDL_WINDOWEVENT_EXPOSED}});
    return out;
}

/* ---------------------------------------------------------------- copy and paste, also from one program to another
   One thing at a time, in ~/.appunti/copia.png: a picture, and at its end the data of the program that made it.
       appunti_metti(picture, data, len, MARK)   copies (data NULL: only the picture)
       appunti_miei(data, len, MARK)             1 and the data, when what was copied is of this program
       appunti_prendi()                          the picture, for every other program; free it. NULL when there is none
       appunti_c_e(MARK or NULL)                 is there something (of this kind)? */
static char appunti_vero[512];
KIT void appunti_dentro(void)
{
    const char *h = getenv("HOME");
    snprintf(appunti_vero, sizeof appunti_vero, "%s", workdir);
    snprintf(workdir, sizeof workdir, "%s/.appunti", h ? h : "/tmp"); mkdir(workdir, 0755);
}
KIT void appunti_fuori(void) { snprintf(workdir, sizeof workdir, "%s", appunti_vero); }
KIT int appunti_metti(SDL_Surface *s, const void *data, size_t len, const char *mark)
{
    appunti_dentro();
    int ok = s && save_work(s, "copia.png", data ? data : "", data ? len : 0, mark ? mark : "IMMAGINE");
    appunti_fuori();
    return ok;
}
KIT int appunti_miei(void *data, size_t len, const char *mark) { appunti_dentro(); int ok = work_data("copia.png", data, len, mark); appunti_fuori(); return ok; }
KIT int appunti_c_e(const char *mark)
{
    struct stat st;
    char p[600];
    appunti_dentro();
    snprintf(p, sizeof p, "%s/copia.png", workdir);
    int ok = mark ? work_data("copia.png", NULL, 0, mark) : !stat(p, &st);
    appunti_fuori();
    return ok;
}
KIT SDL_Surface *prendi_immagine(const char *name);
KIT SDL_Surface *appunti_prendi(void) { appunti_dentro(); SDL_Surface *s = prendi_immagine("copia.png"); appunti_fuori(); return s; }

/* ---------------------------------------------------------------- the works of the other apps */
enum { L_DISEGNO = 1, L_FOTO = 2, L_FUMETTO = 4, L_FILM = 8, L_CASA = 16, L_MATTONCINI = 32, L_BANDIERA = 64, L_LABIRINTO = 128, L_CIRCUITO = 256, L_ROBOT = 512, L_CANZONE = 1024, L_RITMO = 2048, L_TASTIERA = 4096, L_TESTO = 8192, L_SFONDO = 16384,
       L_PRIMA = 1 << 20,                       /* with scegli_lavoro: the backgrounds come first */
       L_IMMAGINI = L_SFONDO | L_DISEGNO | L_FOTO | L_FUMETTO | L_CASA | L_MATTONCINI | L_BANDIERA };              /* one still picture */
#define FOTO_MARK "EEEFOTO1"                    /* a photo taken in an app: save_work(s, name, "", 0, FOTO_MARK) */
static const struct { const char *mark, *app; int kind; } LAVORI[] = {
    {"EEEFONDO", "Sfondi", L_SFONDO}, {"EEEDIS01", "Disegno", L_DISEGNO}, {FOTO_MARK, "Foto", L_FOTO}, {"EEEFUM01", "Fumetti", L_FUMETTO}, {"EEEFILM1", "Cartoni", L_FILM}, {"EEECASA1", "Architetto", L_CASA},
    {"EEEMATT1", "Mattoncini", L_MATTONCINI}, {"EEEBAND1", "Bandiere", L_BANDIERA}, {"EEELABI1", "Labirinto", L_LABIRINTO}, {"EEECIRC1", "Circuiti", L_CIRCUITO}, {"EEEROBO1", "Robot", L_ROBOT},
    {"EEECANZ1", "Canzoni", L_CANZONE}, {"EEERITM1", "Ritmi", L_RITMO}, {"EEETAST1", "Tastiera", L_TASTIERA}, {"EEESCRI1", "Scrivi", L_TESTO}};
/* the kind of a file of "I miei lavori"; 0 = not a picture, or made by an app that is not in the list. A picture without a mark is a drawing or a photo. */
KIT int che_lavoro(const char *name)
{
    char p[1024], m[9] = "";
    if (!is_picture(name)) return 0;
    snprintf(p, sizeof p, "%s/%s", workdir, name);
    FILE *f = fopen(p, "rb");
    int ok = f && !fseek(f, -8, SEEK_END) && fread(m, 1, 8, f) == 8;
    if (f) fclose(f);
    if (!ok) return 0;
    for (size_t i = 0; i < SDL_arraysize(LAVORI); i++) if (!memcmp(m, LAVORI[i].mark, 8)) return LAVORI[i].kind;
    if (!memcmp(m, "EEE", 3)) return 0;
    /* no mark: a drawing has the size of the sheet of Disegno or its name; the rest are photos, above all those sent from the phone (they keep their white) */
    Uint8 h[24] = {0};
    const char *l = strrchr(name, '/');
    if (!strncasecmp(l ? l + 1 : name, "Disegno", 7)) return L_DISEGNO;
    if ((f = fopen(p, "rb"))) { ok = fread(h, 1, 24, f) == 24; fclose(f); }
    return ok && !memcmp(h + 1, "PNG", 3) && (h[18] << 8 | h[19]) == 584 && (h[22] << 8 | h[23]) == 400 ? L_DISEGNO : L_FOTO;
}
KIT const char *nome_app(int kind) { for (size_t i = 0; i < SDL_arraysize(LAVORI); i++) if (LAVORI[i].kind == kind) return LAVORI[i].app; return ""; }
KIT SDL_Surface *prendi_immagine(const char *name)      /* 32 bit with transparency, or NULL; free it */
{
    char p[1024];
    snprintf(p, sizeof p, "%s/%s", workdir, name);
    SDL_Surface *s = IMG_Load(p), *c = s ? SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_ARGB8888, 0) : NULL;
    SDL_FreeSurface(s);
    return c;
}
/* the white that touches the border becomes see-through (32 bit with alpha) */
#define RIGA(y) ((Uint32 *)((Uint8 *)s->pixels + (y) * s->pitch))
KIT void senza_carta(SDL_Surface *s)
{
    int w = s->w, h = s->h, n = 0;
    int *st = malloc(sizeof *st * (size_t)(w * h));
#define BIANCO(c) (((c) >> 24) > 8 && ((c) >> 16 & 255) > 236 && ((c) >> 8 & 255) > 236 && ((c) & 255) > 236)
#define VUOTA(X, Y) do { Uint32 *q_ = RIGA(Y) + (X); if (BIANCO(*q_)) { *q_ = 0; st[n++] = (Y) * w + (X); } } while (0)
    if (st) {
        for (int x = 0; x < w; x++) { VUOTA(x, 0); VUOTA(x, h - 1); }
        for (int y = 0; y < h; y++) { VUOTA(0, y); VUOTA(w - 1, y); }
        while (n) {
            int i = st[--n], x = i % w, y = i / w;
            if (x) VUOTA(x - 1, y);
            if (x < w - 1) VUOTA(x + 1, y);
            if (y) VUOTA(x, y - 1);
            if (y < h - 1) VUOTA(x, y + 1);
        }
        for (int y = 1; y < h - 1; y++) for (int x = 1; x < w - 1; x++) {      /* the pale edge of a line: as see-through as it is pale */
            Uint32 *q = RIGA(y) + x, c = *q;
            if (c >> 24 != 255 || (q[-1] && q[1] && RIGA(y - 1)[x] && RIGA(y + 1)[x])) continue;
            int lo = SDL_min((int)(c >> 16 & 255), SDL_min((int)(c >> 8 & 255), (int)(c & 255))), a = SDL_max(1, 255 - lo), r = ((int)(c >> 16 & 255) - lo) * 255 / a, g = ((int)(c >> 8 & 255) - lo) * 255 / a, b = ((int)(c & 255) - lo) * 255 / a;
            if (a < 200) *q = (Uint32)a << 24 | (Uint32)r << 16 | (Uint32)g << 8 | (Uint32)b;
        }
        free(st);
    }
#undef BIANCO
#undef VUOTA
}
/* a drawing on white paper without its paper: the white that touches the border becomes see-through, then the empty border goes away.
   A picture that is see-through already, or that fills its whole sheet, keeps everything but the empty border. */
KIT SDL_Surface *ritaglia(SDL_Surface *s, int paper)
{
    int w = s->w, h = s->h, x0 = w, y0 = h, x1 = -1, y1 = -1;
    if (paper) senza_carta(s);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) if (RIGA(y)[x] >> 24 > 8) { x0 = SDL_min(x0, x); x1 = SDL_max(x1, x); y0 = SDL_min(y0, y); y1 = SDL_max(y1, y); }
#undef RIGA
    if (x1 < 0) return s;
    SDL_Surface *d = SDL_CreateRGBSurfaceWithFormat(0, x1 - x0 + 1, y1 - y0 + 1, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!d) return s;
    SDL_SetSurfaceBlendMode(s, SDL_BLENDMODE_NONE);
    SDL_BlitSurface(s, &(SDL_Rect){x0, y0, d->w, d->h}, d, NULL);
    SDL_SetSurfaceBlendMode(d, SDL_BLENDMODE_BLEND);
    SDL_FreeSurface(s);
    return d;
}
/* what one puts into another work: a drawing without its paper, everything else as it is. NULL when it can't be read */
KIT SDL_Surface *prendi_ritagliato(const char *name)
{
    int k = che_lavoro(name);
    SDL_Surface *s = prendi_immagine(name);
    return s ? ritaglia(s, k == L_DISEGNO) : NULL;
}
/* a work as a background of this size: it fills everything, what is left over at the sides is cut. Frees c, gives a full 32 bit picture */
KIT SDL_Surface *riempi_sfondo(SDL_Surface *c, int w, int h)
{
    SDL_Surface *d = c ? SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888) : NULL;
    if (!d) { SDL_FreeSurface(c); return NULL; }
    double k = SDL_max((double)w / c->w, (double)h / c->h);
    if (k < .5) { SDL_Surface *b = smaller(c, (int)(c->w * k * 2), (int)(c->h * k * 2)); if (b && b != c) { SDL_FreeSurface(c); c = b; k = SDL_max((double)w / c->w, (double)h / c->h); } }
#define FILA(s, y) ((Uint32 *)((Uint8 *)(s)->pixels + (y) * (s)->pitch))
    for (int y = 0; y < c->h; y++) for (int x = 0; x < c->w; x++) { Uint32 *p = FILA(c, y) + x; *p = mix(0xffffff, *p, *p >> 24); }
    for (int y = 0; y < h; y++) {
        double v = SDL_clamp((y + .5 - h / 2.) / k + c->h / 2. - .5, 0, c->h - 1.);
        int b = (int)v, e = SDL_min(b + 1, c->h - 1);
        unsigned q = (unsigned)((v - b) * 255);
        for (int x = 0; x < w; x++) {
            double u = SDL_clamp((x + .5 - w / 2.) / k + c->w / 2. - .5, 0, c->w - 1.);
            int a = (int)u, f = SDL_min(a + 1, c->w - 1);
            unsigned g = (unsigned)((u - a) * 255);
            FILA(d, y)[x] = 0xff000000 | mix(mix(FILA(c, b)[a], FILA(c, b)[f], g), mix(FILA(c, e)[a], FILA(c, e)[f], g), q);
        }
    }
#undef FILA
    SDL_FreeSurface(c);
    return d;
}
/* the pointer card of a button of the top bar, the same words everywhere: card_barra(rect, "Annulla"). say: other words than the usual ones, or NULL */
KIT int card_barra(SDL_Rect r, const char *name, const char *say)
{
    static const char *B[][3] = {{"Esci", "Se non hai salvato, te lo chiede", "Esc"}, {"Indietro", "Torna alla pagina di prima", "Esc"}, {"Annulla", "Torna indietro di un passo", "Ctrl Z"}, {"Rifai", "Rimette quello che hai annullato", "Ctrl Y"},
        {"Nuovo", "Ne comincia uno nuovo", "Ctrl N"}, {"Apri", "Riprende un lavoro salvato", "Ctrl O"}, {"Salva", "Lo ritrovi in I miei lavori", "Ctrl S"}};
    for (size_t i = 0; i < SDL_arraysize(B); i++) if (!strcmp(B[i][0], name)) { aiuto_card(r, NULL, name, say ? say : B[i][1], B[i][2]); return 1; }
    return 0;
}
/* a picture with colours times alpha becomes a usual one */
KIT void colori_pieni(SDL_Surface *s)
{
    for (int y = 0; y < s->h; y++) { Uint32 *q = (Uint32 *)((Uint8 *)s->pixels + y * s->pitch); for (int x = 0; x < s->w; x++) { Uint32 a = q[x] >> 24, o = a << 24; if (!a) { q[x] = 0; continue; } for (int k = 0; k < 24; k += 8) o |= SDL_min(255u, ((q[x] >> k & 255) * 255 + a / 2) / a) << k; q[x] = o; } }
}
/* the ready buttons of the top bar at their places: barra_tasto(B_UNDO, is it under the pointer, can it be used) draws it and gives its place */
enum { B_UNDO, B_REDO, B_NEW, B_OPEN, B_SAVE };
KIT SDL_Rect barra_tasto(int i, int hover, int on)
{
    static const char *const F[5] = {"b_annulla", "b_rifai", "b_nuovo", "b_apri", "b_salva"};
    static const int X[5] = {348, 400, 452, 570, 672};
    static SDL_Surface *p[5][2];
    char s[24];
    if (!p[i][0]) { p[i][0] = pic(F[i]); snprintf(s, sizeof s, "%s_f", F[i]); p[i][1] = pic(s); }
    SDL_SetSurfaceAlphaMod(p[i][0], on ? 255 : 90);
    put(p[i][on && hover], scr, X[i] - 8, 2);
    return (SDL_Rect){X[i], 10, p[i][0]->w - 16, 44};
}
static int scegli_kinds;
KIT int scegli_want(const char *n) { return *n != '.' && (che_lavoro(n) & scegli_kinds); }
/* a whole page with the works of these kinds, the newest first. Gives 1 and the file name in out (at least 256 letters), 0 when nothing was chosen.
   It uses works[] and nworks: load_works() again if you still need yours. */
KIT int scegli_lavoro(char *out, size_t len, int kinds, const char *title)
{
    enum { PG = 8 };
    static SDL_Surface *back[2], *bg;
    SDL_Surface *th[PG] = {NULL};
    int was = aiuto_open, on = -1, res = -1, again = 1, page = 0, load = 1, only = 0, present = 0, nchip = 0, chip[8];
    Uint32 from = SDL_GetTicks();
    SDL_Rect r[PG + 12];
    int id[PG + 12], n = 0;
    aiuto_open = 1;
    if (!bg) { bg = pic("bg_plain"); back[0] = pic("b_indietro"); back[1] = pic("b_indietro_f"); }
    scegli_kinds = kinds;
    load_works(scegli_want);
    if (kinds & L_PRIMA) for (int i = 0, k = 0; i < nworks; i++) if (che_lavoro(works[i].name) == L_SFONDO) { Work w = works[i]; memmove(&works[k + 1], &works[k], (size_t)(i - k) * sizeof w); works[k++] = w; }
    for (int i = 0; i < nworks; i++) present |= che_lavoro(works[i].name);
    for (size_t i = 0; i < SDL_arraysize(LAVORI) && nchip < 6; i++) if (present & LAVORI[i].kind) chip[nchip++] = LAVORI[i].kind;
    while (res < 0) {
        SDL_Event ev;
        if (load) for (int i = 0; i < PG; i++) {
            SDL_FreeSurface(th[i]); th[i] = NULL;
            SDL_Surface *s = page * PG + i < nworks ? prendi_immagine(works[page * PG + i].name) : NULL;
            if (s) { th[i] = smaller(s, 160, 108); if (th[i] != s) SDL_FreeSurface(s); }
        }
        load = 0;
        if (again && (scr = SDL_GetWindowSurface(win))) {
            int top = nchip > 1 ? 116 : 76, pages = (nworks + PG - 1) / PG;
            char s[300];
            n = 0;
            put(bg, scr, 0, 0);
            put(back[on == 0], scr, 12, 2);
            r[n] = (SDL_Rect){20, 10, 118, 44}; id[n++] = -1;
            text(f28, title ? title : "Scegli un lavoro", 154, 14, WHITE, 0, 430);
            if (pages > 1) for (int i = 0; i < 2; i++) {
                int ok = i ? page + 1 < pages : page > 0, x = i ? 736 : 612;
                aiuto_box(scr, x, 10, 44, 44, 22, 0, ok ? on == n ? SUN : 0xffffff : MAUVE);
                for (int k = 0; k <= 14; k++) aiuto_box(scr, x + (i ? 24 - abs(k - 7) : 17 + abs(k - 7)), 24 + k, 3, 3, 1.5, 0, NIGHT);
                if (ok) { r[n] = (SDL_Rect){x, 10, 44, 44}; id[n++] = i ? -3 : -2; }
            }
            if (pages > 1) { snprintf(s, sizeof s, "%d di %d", page + 1, pages); text(f18, s, 696, 21, WHITE, 1, 0); }
            if (nchip > 1) for (int i = 0, x = 24; i <= nchip; i++) {
                const char *t = i ? nome_app(chip[i - 1]) : "Tutti";
                int tw, sel = only == (i ? chip[i - 1] : 0);
                TTF_SizeUTF8(f16, t, &tw, NULL);
                aiuto_box(scr, x, 66, tw + 32, 38, 19, 0, sel ? SUN : on == n ? MAUVE : PLUM);
                text(f16, t, x + 16, 75, sel ? DARK : WHITE, 0, 0);
                r[n] = (SDL_Rect){x, 66, tw + 32, 38}; id[n++] = 100 + i; x += tw + 42;
            }
            if (!nworks) {
                text(f20, "Qui non c’è ancora niente.", W / 2, 200, WHITE, 1, 0);
                *s = 0;
                for (size_t i = 0; i < SDL_arraysize(LAVORI); i++) if (kinds & LAVORI[i].kind && LAVORI[i].kind != L_FOTO && LAVORI[i].kind != L_SFONDO && strlen(s) < 200) { if (*s) strcat(s, ", "); strcat(s, LAVORI[i].app); }
                text(f16, "Salva un lavoro in uno di questi programmi, poi torna qui:", W / 2, 244, LILAC, 1, 0);
                text(f16, s, W / 2, 272, WHITE, 1, 760);
            }
            for (int i = 0; i < PG && page * PG + i < nworks; i++) {
                int x = 20 + i % 4 * 194, y = top + i / 4 * 180;
                if (on == n) aiuto_box(scr, x - 5, y - 5, 188, 180, 23, 0, SUN);
                aiuto_box(scr, x, y, 178, 170, 18, 0, 0xffffff);
                aiuto_box(scr, x + 6, y + 6, 166, 114, 13, 0, 0xe6d9f4);
                if (th[i]) put(th[i], scr, x + 89 - th[i]->w / 2, y + 63 - th[i]->h / 2);
                snprintf(s, sizeof s, "%s", works[page * PG + i].name);
                nome_corto(s);
                text(f16, s, x + 89, y + 123, DARK, 1, 164);
                text(f15, nome_app(che_lavoro(works[page * PG + i].name)), x + 89, y + 145, (SDL_Color){138, 106, 168, 255}, 1, 164);
                r[n] = (SDL_Rect){x, y, 178, 170}; id[n++] = i;
            }
            SDL_UpdateWindowSurface(win);
        }
        again = 0;
        if (!SDL_WaitEventTimeout(&ev, 1000)) continue;
        int hit = -1, go = 0;
        if (ev.type == SDL_QUIT) { SDL_PushEvent(&ev); res = 0; }
        else if (ev.type == SDL_WINDOWEVENT) again = 1;
        else if (ev.type == SDL_KEYDOWN) {
            SDL_Keycode k = ev.key.keysym.sym;
            if (kit_key(&ev.key)) continue;
            if (k == SDLK_ESCAPE && !ev.key.repeat) res = 0;
            else if (k == SDLK_RIGHT || k == SDLK_DOWN || k == SDLK_TAB) { on = (on + 1) % SDL_max(1, n); again = 1; }
            else if (k == SDLK_LEFT || k == SDLK_UP) { on = on <= 0 ? n - 1 : on - 1; again = 1; }
            else if ((k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) && !ev.key.repeat) { hit = on; go = 1; }
        } else if (ev.type == SDL_MOUSEMOTION || (ev.type == SDL_MOUSEBUTTONDOWN && ev.button.button == SDL_BUTTON_LEFT)) {
            for (int i = 0; i < n; i++) if (SDL_PointInRect(&(SDL_Point){ev.motion.x, ev.motion.y}, &r[i])) hit = i;
            if (ev.type == SDL_MOUSEBUTTONDOWN) go = 1; else if (hit != on) { on = hit; again = 1; }
        }
        if (go && hit >= 0 && hit < n) {
            int k = id[hit];
            again = 1;
            if (k == -1) res = 0;
            else if (k == -2 || k == -3) { page += k == -3 ? 1 : -1; load = 1; }
            else if (k >= 100) { only = k == 100 ? 0 : chip[k - 101]; scegli_kinds = only ? only : kinds; load_works(scegli_want); page = 0; load = 1; }
            else { snprintf(out, len, "%s", works[page * PG + k].name); res = 1; }
        }
    }
    for (int i = 0; i < PG; i++) SDL_FreeSurface(th[i]);
    aiuto_open = was;
    aiuto_gone += SDL_GetTicks() - from;
    SDL_PushEvent(&(SDL_Event){.window = {.type = SDL_WINDOWEVENT, .event = SDL_WINDOWEVENT_EXPOSED}});
    return res;
}
#endif
