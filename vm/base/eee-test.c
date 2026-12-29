/* Full-screen test page for the Eee PC base system (800x480, software drawing). */
#include <SDL.h>
#include <SDL_ttf.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define W 800
#define H 480
#define FONT "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
#define RATE 22050

typedef struct { SDL_Rect r; const char *text; SDL_Color c; } Button;

static SDL_Window *win;
static SDL_Surface *scr;
static TTF_Font *big, *mid, *small;
static const SDL_Color INK = {35, 45, 75, 255}, WHITE = {255, 255, 255, 255}, GREY = {105, 115, 140, 255};
static const SDL_Color GREEN = {30, 150, 90, 255}, RED = {205, 55, 65, 255}, ORANGE = {205, 100, 20, 255};

static SDL_Rect dot[3] = {{40, 296, 60, 60}, {190, 296, 60, 60}, {340, 296, 60, 60}};
static int hit[3];
static Button sound = {{440, 296, 150, 60}, "Suono", {45, 105, 215, 255}};
static Button off = {{610, 296, 150, 60}, "Spegni", {205, 55, 65, 255}};
static Button yes = {{230, 270, 150, 60}, "Sì, spegni", {205, 55, 65, 255}};
static Button no = {{420, 270, 150, 60}, "No", {45, 105, 215, 255}};
static char typed[128], lastkey[64] = "-", soundmsg[128] = "premi il pulsante e ascolta", boots[32] = "?";
static char report[160] = "Questa è solo una pagina di prova. Premi Esc per tornare ai pianeti.";
static int asking, real_w, real_h;
static SDL_AudioDeviceID dev;

static void fill(SDL_Rect r, SDL_Color c) { SDL_FillRect(scr, &r, SDL_MapRGB(scr->format, c.r, c.g, c.b)); }

static void box(SDL_Rect r, SDL_Color c, int rad)
{
    for (int y = 0; y < r.h; y++) {
        int d = y < rad ? rad - y : (y >= r.h - rad ? y - (r.h - rad) + 1 : 0);
        int in = d ? rad - (int)sqrt((double)(rad * rad - d * d) + 0.5) : 0;
        fill((SDL_Rect){r.x + in, r.y + y, r.w - 2 * in, 1}, c);
    }
}

/* align: 0 = left at x, 1 = centred on x */
static void text(TTF_Font *f, const char *s, int x, int y, SDL_Color c, int align)
{
    if (!*s) return;
    SDL_Surface *t = TTF_RenderUTF8_Blended(f, s, c);
    if (!t) return;
    SDL_Rect d = {align ? x - t->w / 2 : x, y, t->w, t->h};
    SDL_BlitSurface(t, NULL, scr, &d);
    SDL_FreeSurface(t);
}

static void button(const Button *b)
{
    box(b->r, b->c, 14);
    text(mid, b->text, b->r.x + b->r.w / 2, b->r.y + (b->r.h - TTF_FontHeight(mid)) / 2, WHITE, 1);
}

static void draw(void)
{
    char s[200];
    scr = SDL_GetWindowSurface(win);
    if (!scr) return;
    fill((SDL_Rect){0, 0, scr->w, scr->h}, (SDL_Color){20, 25, 40, 255});
    fill((SDL_Rect){0, 0, W, H}, RED);                      /* 2 px red edge: all four sides must show */
    fill((SDL_Rect){2, 2, W - 4, H - 4}, (SDL_Color){238, 243, 252, 255});

    text(big, "Prova del sistema", 24, 16, INK, 0);
    snprintf(s, sizeof s, "Avvio n. %s", boots);
    text(mid, s, 610, 24, GREY, 0);

    int ok = real_w == W && real_h == H;
    snprintf(s, sizeof s, "Schermo: %d × %d %s", real_w, real_h, ok ? "OK" : "(dovrebbe essere 800 × 480)");
    text(mid, s, 24, 78, ok ? GREEN : RED, 0);
    text(small, "Il bordo rosso deve vedersi su tutti e quattro i lati.", 24, 108, GREY, 0);

    static const SDL_Color bars[] = {{220, 50, 50, 255}, {240, 150, 40, 255}, {245, 215, 60, 255}, {60, 175, 90, 255},
                                     {50, 120, 225, 255}, {140, 80, 200, 255}, {0, 0, 0, 255}, {255, 255, 255, 255}};
    for (int i = 0; i < 8; i++) fill((SDL_Rect){24 + i * 94, 134, 94, 20}, bars[i]);

    snprintf(s, sizeof s, "Tastiera: ultimo tasto %s", lastkey);
    text(mid, s, 24, 166, INK, 0);
    box((SDL_Rect){24, 196, 752, 44}, WHITE, 10);
    text(mid, *typed ? typed : "Scrivi qui: prova anche à è ì ò ù", 38, 206, *typed ? INK : GREY, 0);

    int all = hit[0] && hit[1] && hit[2];
    text(mid, all ? "Touchpad: OK" : "Touchpad: clicca i tre cerchi", 24, 256, all ? GREEN : INK, 0);
    for (int i = 0; i < 3; i++) box(dot[i], hit[i] ? GREEN : ORANGE, 30);
    button(&sound);
    button(&off);
    snprintf(s, sizeof s, "Suono: %s", soundmsg);
    text(mid, s, 24, 380, INK, 0);
    text(small, report, 24, 436, GREY, 0);

    if (asking) {
        box((SDL_Rect){190, 150, 420, 210}, INK, 20);
        box((SDL_Rect){193, 153, 414, 204}, WHITE, 18);
        text(mid, "Vuoi spegnere il computer?", W / 2, 195, INK, 1);
        button(&yes);
        button(&no);
    }
    SDL_UpdateWindowSurface(win);
}

static void play(void)
{
    static const double notes[] = {261.63, 329.63, 392.00, 523.25};
    static Sint16 buf[RATE * 2];
    int n = 0;
    SDL_AudioSpec want = {0};
    if (!dev) {
        want.freq = RATE; want.format = AUDIO_S16SYS; want.channels = 1; want.samples = 2048;
        dev = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);
        if (!dev) { snprintf(soundmsg, sizeof soundmsg, "ERRORE %.42s", SDL_GetError()); return; }
        SDL_PauseAudioDevice(dev, 0);
    }
    for (int k = 0; k < 4; k++)
        for (int i = 0; i < RATE * 2 / 5; i++) {
            double t = (double)i / RATE, env = exp(-4 * t) * (i < 200 ? i / 200.0 : 1);
            buf[n++] = (Sint16)(12000 * env * sin(2 * M_PI * notes[k] * t));
        }
    SDL_ClearQueuedAudio(dev);
    SDL_QueueAudio(dev, buf, n * sizeof *buf);
    snprintf(soundmsg, sizeof soundmsg, "hai sentito quattro note?");
}

static int in(SDL_Rect r, int x, int y) { return SDL_PointInRect(&(SDL_Point){x, y}, &r); }

static void click(int x, int y)
{
    if (asking) {
        if (in(yes.r, x, y) && system("sudo -n /usr/bin/systemctl poweroff")) { /* stays open if refused */ }
        if (in(yes.r, x, y) || in(no.r, x, y)) asking = 0;
        return;
    }
    for (int i = 0; i < 3; i++) if (in(dot[i], x, y)) hit[i] = 1;
    if (in(sound.r, x, y)) play();
    if (in(off.r, x, y)) asking = 1;
}

static void backspace(void)
{
    size_t n = strlen(typed);
    while (n && (typed[--n] & 0xC0) == 0x80) { }
    typed[n] = 0;
}

/* The hardware check writes one line for the user here; returns 1 when it changed. */
static int read_report(void)
{
    char s[160] = "";
    FILE *f = fopen("/run/eee-report", "r");
    if (!f) return 0;
    if (!fgets(s, sizeof s, f)) s[0] = 0;
    fclose(f);
    s[strcspn(s, "\n")] = 0;
    if (!*s || !strcmp(s, report)) return 0;
    strcpy(report, s);
    return 1;
}

int main(void)
{
    FILE *f = fopen("/var/lib/eee/boots", "r");
    if (f) { if (fscanf(f, "%31s", boots) != 1) strcpy(boots, "?"); fclose(f); }
    SDL_SetHint(SDL_HINT_FRAMEBUFFER_ACCELERATION, "0");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) && SDL_Init(SDL_INIT_VIDEO)) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
    if (TTF_Init()) { fprintf(stderr, "TTF: %s\n", TTF_GetError()); return 1; }
    big = TTF_OpenFont(FONT, 32); mid = TTF_OpenFont(FONT, 20); small = TTF_OpenFont(FONT, 14);
    if (!big || !mid || !small) { fprintf(stderr, "Font: %s\n", TTF_GetError()); return 1; }
    SDL_DisplayMode m;
    if (!SDL_GetCurrentDisplayMode(0, &m)) { real_w = m.w; real_h = m.h; }
    win = SDL_CreateWindow("eee-test", 0, 0, W, H, SDL_WINDOW_BORDERLESS);
    if (!win) { fprintf(stderr, "Window: %s\n", SDL_GetError()); return 1; }
    SDL_SetWindowInputFocus(win);       /* there is no window manager to do it */
    SDL_StartTextInput();
    printf("screen %dx%d video %s\n", real_w, real_h, SDL_GetCurrentVideoDriver());
    fflush(stdout);
    draw();

    SDL_Event e;
    for (;;) {
        int redraw = 0, got = SDL_WaitEventTimeout(&e, 2000);
        if (read_report()) redraw = 1;
        if (got) do {
            if (e.type == SDL_QUIT) return 0;
            if (e.type == SDL_WINDOWEVENT) redraw = 1;
            if (e.type == SDL_MOUSEBUTTONDOWN) { click(e.button.x, e.button.y); redraw = 1; }
            if (e.type == SDL_TEXTINPUT && strlen(typed) + strlen(e.text.text) < 56) { strcat(typed, e.text.text); redraw = 1; }
            if (e.type == SDL_KEYDOWN) {
                SDL_Keymod k = SDL_GetModState();
                snprintf(lastkey, sizeof lastkey, "%s", SDL_GetKeyName(e.key.keysym.sym));
                if (e.key.keysym.sym == SDLK_BACKSPACE) backspace();
                if (e.key.keysym.sym == SDLK_ESCAPE) return 0;           /* back to the launcher */
                /* hidden admin exit: a text console that asks for the admin's name and password */
                if (e.key.keysym.sym == SDLK_a && (k & KMOD_CTRL) && (k & KMOD_ALT) && !e.key.repeat)
                    if (system("sudo -n /usr/local/lib/eee/admin-console")) { }
                redraw = 1;
            }
        } while (SDL_PollEvent(&e));
        if (redraw) draw();
    }
    return 0;
}
