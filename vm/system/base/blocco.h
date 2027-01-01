/* Sleep and the lock screen, part of launcher.c.
   The power key, the sleep key, the lid and "Spegni" lead here. A window above everything else; a program that was open is stopped and goes on later.
   "Dark" is the screen switched off. Unless the parents turned it off ("sleep" in the rules) the computer then really sleeps (the phone helper, which is root, does it); only the power key wakes it.
   Switching off needs a hold of two seconds. When the parents' time is over only their code, or their phone, opens it again. */
#include <linux/input.h>
#include <sys/ioctl.h>
enum { L_IN, L_OFF, L_RESTART, L_PHONE };                       /* how the lock screen ended */
enum { WK_DOWN = 1, WK_UP = 2, WK_SLEEP = 4, WK_SHUT = 8, WK_OPEN = 16 };
enum { V_LOCK, V_CODE, V_TIME };                                /* what it shows */
enum { I_IN, I_OFF, I_CODE, I_PHONE, I_BACK, I_DEL, I_DIGIT = 10, I_MORE = 30 };
#define HOLD 2000

static int wk_fd[12], wk_n = -1;
static double wk_down;
static int keys_poll(void)                                      /* reads the keys of the case itself: they must work above every program */
{
    static Uint32 last = 0;
    int got = 0;
    if (wk_n < 0) {
        wk_n = 0;
        for (int i = 0; i < 32 && wk_n < 12; i++) {
            char p[300];
            const char *test = getenv("EEE_INPUT");
            unsigned long k[KEY_MAX / (8 * sizeof(long)) + 1] = {0}, s[1] = {0};
            snprintf(p, sizeof p, "%s%d", test ? test : "/dev/input/event", i);
            int f = open(p, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
            if (f < 0) continue;
            ioctl(f, EVIOCGBIT(EV_KEY, sizeof k), k); ioctl(f, EVIOCGBIT(EV_SW, sizeof s), s);
#define BIT(b) (k[(b) / (8 * sizeof(long))] >> (b) % (8 * sizeof(long)) & 1)
            if (test || BIT(KEY_POWER) || BIT(KEY_SLEEP) || BIT(KEY_SUSPEND) || (s[0] >> SW_LID & 1)) wk_fd[wk_n++] = f; else close(f);
        }
        printf("case keys: %d devices\n", wk_n); fflush(stdout);
    }
    for (int i = 0; i < wk_n; i++) {
        struct input_event e;
        while (read(wk_fd[i], &e, sizeof e) == sizeof e) {
            double t = (double)e.input_event_sec + (double)e.input_event_usec / 1e6;
            if (e.type == EV_SW && e.code == SW_LID) { got |= e.value ? WK_SHUT : WK_OPEN; printf("lid %s\n", e.value ? "closed" : "open"); }
            if (e.type != EV_KEY || e.value == 2) continue;
            if (e.code == KEY_POWER) {
                if (e.value) { wk_down = t; if (!last || SDL_GetTicks() - last > 700) { got |= WK_DOWN; last = SDL_GetTicks(); } }
                else { got |= WK_UP; printf("power key: held for %d ms\n", (int)((t - wk_down) * 1000)); }
            } else if ((e.code == KEY_SLEEP || e.code == KEY_SUSPEND) && e.value) { got |= WK_SLEEP; printf("sleep key\n"); }
        }
    }
    if (got) fflush(stdout);
    return ph.keys ? got : 0;                                   /* without the helper the system itself still handles them */
}

static double slept(void)                                       /* seconds asleep since the start */
{
    struct timespec a, b;
    clock_gettime(CLOCK_BOOTTIME, &a); clock_gettime(CLOCK_MONOTONIC, &b);
    return (double)(a.tv_sec - b.tv_sec) + (double)(a.tv_nsec - b.tv_nsec) / 1e9;
}
static void light(int on)
{
    if (system(on ? "xset dpms force on 2>/dev/null; xset -dpms 2>/dev/null" : "xset +dpms 2>/dev/null; xset dpms 0 0 0 2>/dev/null; xset dpms force off 2>/dev/null")) { }
}

static struct { SDL_Rect r; int id; } lk[20];
static int nlk, lk_focus, lk_view, lk_why;
static char lk_code[12], lk_hint[90];
static SDL_Surface *hold_a, *hold_b;
static TTF_Font *f64;
static const SDL_Rect HOLDR = {260, 408, 280, 52};

static void lk_button(int id, SDL_Rect r, const char *s, Uint32 c, Uint32 ringc)
{
    if (nlk == lk_focus) { round_box((SDL_Rect){r.x - 6, r.y - 6, r.w + 12, r.h + 12}, (r.h + 12) / 2 - 1, ringc); round_box((SDL_Rect){r.x - 2, r.y - 2, r.w + 4, r.h + 4}, (r.h + 4) / 2 - 1, 0x35104f); }
    round_box(r, r.h / 2 - 1, c);
    text(f20, s, r.x + r.w / 2, r.y + r.h / 2 - 12, DARK, 1, 0);
    lk[nlk].r = r; lk[nlk++].id = id;
}
static SDL_Surface *hold_pic(Uint32 c, SDL_Color ink)
{
    SDL_Surface *b = base, *s = SDL_CreateRGBSurfaceWithFormat(0, HOLDR.w, HOLDR.h, 32, SDL_PIXELFORMAT_XRGB8888);
    if (!s) return NULL;
    base = s;
    SDL_FillRect(s, NULL, SDL_MapRGB(s->format, 1, 2, 3)); SDL_SetColorKey(s, SDL_TRUE, SDL_MapRGB(s->format, 1, 2, 3));
    round_box((SDL_Rect){0, 0, HOLDR.w, HOLDR.h}, 25, c);
    text(f20, "Tieni premuto: spegni", HOLDR.w / 2, 14, ink, 1, 0);
    base = b;
    return s;
}
static void lk_bar(SDL_Surface *to, double k)                   /* fills from left to right */
{
    SDL_Rect a = {0, 0, (int)(HOLDR.w * SDL_clamp(k, 0, 1)), HOLDR.h}, p = HOLDR;
    if (hold_a) SDL_BlitSurface(hold_a, NULL, to, &p);
    p = HOLDR;
    if (hold_b && a.w > 0) SDL_BlitSurface(hold_b, &a, to, &p);
}
static void lk_draw(SDL_Window *w, double k)
{
    static const char *DAY[] = {"domenica", "lunedì", "martedì", "mercoledì", "giovedì", "venerdì", "sabato"};
    static const char *MON[] = {"gennaio", "febbraio", "marzo", "aprile", "maggio", "giugno", "luglio", "agosto", "settembre", "ottobre", "novembre", "dicembre"};
    static const struct { const char *s; int m; } MORE[4] = {{"15 minuti", 15}, {"30 minuti", 30}, {"1 ora", 60}, {"2 ore", 120}};
    SDL_Surface *s = SDL_GetWindowSurface(w);
    time_t t = time(NULL);
    struct tm *m = localtime(&t);
    char q[90];
    int evening;
    if (!s) return;
    time_left(&evening);
    put(bg_plain, base, 0, 0);
    nlk = 0;
    if (lk_view == V_LOCK) {
        snprintf(q, sizeof q, "%02d:%02d", m->tm_hour, m->tm_min);
        text(f64, q, W / 2, 62, WHITE, 1, 0);
        snprintf(q, sizeof q, "%s %d %s", DAY[m->tm_wday], m->tm_mday, MON[m->tm_mon]);
        text(f18, q, W / 2, 144, LILAC, 1, 0);
        if (lk_why) {
            text(f28, evening ? "È ora di dormire!" : "Tempo scaduto!", W / 2, 192, WHITE, 1, 0);
            text(f18, "I tuoi lavori sono al sicuro.", W / 2, 232, LILAC, 1, 0);
            lk_button(I_CODE, (SDL_Rect){170, 282, 220, 52}, "Codice genitori", 0xffd45c, 0xffffff);
            lk_button(I_PHONE, (SDL_Rect){410, 282, 220, 52}, "Dal telefono", 0xffffff, 0xffd45c);
        } else lk_button(I_IN, (SDL_Rect){280, 234, 240, 68}, "Entra", 0xffd45c, 0xffffff);
        if (*lk_hint) text(f18, lk_hint, W / 2, 366, YELLOW, 1, 0);
        if (nlk == lk_focus) { round_box((SDL_Rect){HOLDR.x - 6, HOLDR.y - 6, HOLDR.w + 12, HOLDR.h + 12}, 31, 0xffd45c); round_box((SDL_Rect){HOLDR.x - 2, HOLDR.y - 2, HOLDR.w + 4, HOLDR.h + 4}, 27, 0x35104f); }
        lk[nlk].r = HOLDR; lk[nlk++].id = I_OFF;
        lk_bar(base, k);
    } else if (lk_view == V_CODE) {
        text(f28, "Codice dei genitori", W / 2, 84, WHITE, 1, 0);
        text(f18, *lk_hint ? lk_hint : "È quello che usate sul telefono.", W / 2, 126, *lk_hint ? YELLOW : LILAC, 1, 0);
        for (int i = 0; i < 6; i++) { disc(base, 300 + i * 40, 190, 13, 0xffffff); if (i >= (int)strlen(lk_code)) disc(base, 300 + i * 40, 190, 10, 0x4b1d6e); }
        for (int i = 0; i < 10; i++) { char d[2] = {(char)('0' + (i + 1) % 10), 0}; lk_button(I_DIGIT + (i + 1) % 10, (SDL_Rect){230 + i % 5 * 72, 236 + i / 5 * 66, 52, 52}, d, 0xffffff, 0xffd45c); }
        lk_button(I_BACK, (SDL_Rect){230, 386, 160, 48}, "Indietro", 0xffffff, 0xffd45c);
        lk_button(I_DEL, (SDL_Rect){410, 386, 160, 48}, "Cancella", 0xffffff, 0xffd45c);
    } else {
        text(f28, "Ancora quanto tempo?", W / 2, 120, WHITE, 1, 0);
        text(f18, "Poi il computer si blocca di nuovo.", W / 2, 164, LILAC, 1, 0);
        for (int i = 0; i < 4; i++) lk_button(I_MORE + i, (SDL_Rect){210 + i % 2 * 200, 220 + i / 2 * 76, 180, 56}, MORE[i].s, i == 1 ? 0xffd45c : 0xffffff, i == 1 ? 0xffffff : 0xffd45c);
        lk_button(I_BACK, (SDL_Rect){320, 390, 160, 48}, "Indietro", 0xffffff, 0xffd45c);
    }
    top_bar("", 20);
    SDL_BlitSurface(base, NULL, s, NULL);
    SDL_UpdateWindowSurface(w);
}
static void lk_go(int v) { lk_view = v; lk_focus = v == V_TIME ? 1 : 0; *lk_code = *lk_hint = 0; }
static void lk_digit(char c)
{
    size_t n = strlen(lk_code);
    if (n >= 6 || ph.answer[0] == '?') return;
    *lk_hint = 0;
    lk_code[n] = c; lk_code[n + 1] = 0;
}
static void lk_send(void)
{
    char s[40];
    if (strlen(lk_code) < 4 || ph.answer[0] == '?') return;
    if (ph.in <= 0) { snprintf(lk_hint, sizeof lk_hint, "Un momento, il computer si sta preparando."); *lk_code = 0; return; }
    snprintf(s, sizeof s, "code %s\n", lk_code);
    strcpy(ph.answer, "?");
    phone_say(s);
}

/* why: 0 = put to sleep, 1 = the parents' time is over; dark: starts with the screen off; by_key: the power key brought us here */
static int lock_screen(int why, int dark, int by_key)
{
    Window had = 0;
    int back = 0, out = -1, again = 1, by = 0, hold_id = 0, minute = -1, asked_sleep = 0, plug = -1;
    double k = 0, was = slept();
    Uint32 hold = 0, last = SDL_GetTicks(), dark_at = 0, tick_at = last, woke = 0, rules_at = 0, sent = 0;
    SDL_Surface *home = base;
    int rest = (int)(rules.minute - SDL_GetTicks());            /* the time in here is not playing time, but the minute that was begun goes on after */
    Display *x = XOpenDisplay(NULL);
    if (x) XGetInputFocus(x, &had, &back);
    if (note) { SDL_DestroyWindow(note); note = NULL; }
    if (!f64) f64 = font("Rubik-Bold", 64);
    if (!hold_a) { hold_a = hold_pic(0xff7a8c, DARK); hold_b = hold_pic(0xb3203c, WHITE); }
    SDL_Window *w = SDL_CreateWindow("Blocco", 0, 0, W, H, SDL_WINDOW_BORDERLESS);
    if (!w) { fprintf(stderr, "lock window: %s\n", SDL_GetError()); if (x) XCloseDisplay(x); return why ? L_OFF : L_IN; }
    SDL_RaiseWindow(w); SDL_SetWindowInputFocus(w);
    base = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_XRGB8888);
    busy++;
    lk_why = why; lk_go(V_LOCK); *ph.answer = 0;
    SDL_FlushEvents(SDL_KEYDOWN, SDL_MOUSEWHEEL);
    if (by_key) { hold = SDL_GetTicks(); hold_id = 3; }          /* maybe it is still held */
    int want_dark = dark;
    printf("lock: %s\n", why ? "time over" : "asleep"); fflush(stdout);
    while (out < 0) {
        SDL_Event e;
        int is_dark = dark_at != 0, wake = 0, press = -1;
        int got = SDL_WaitEventTimeout(&e, hold_id || k > 0 ? 30 : is_dark ? 200 : 100);
        Uint32 now = SDL_GetTicks();
        int keys = keys_poll();
        if (slept() - was > 1.5) {                              /* it really slept and is awake again */
            printf("slept %.0f s\n", slept() - was); fflush(stdout);
            was = slept(); wake = 1; keys = 0;
        }
        if (now - woke < 2500 && woke) keys &= ~(WK_DOWN | WK_UP | WK_SLEEP);        /* the key that woke it */
        for (; got; got = SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) { SDL_PushEvent(&e); out = why ? L_OFF : L_IN; break; }
            if (e.type == SDL_WINDOWEVENT) { again |= e.window.event == SDL_WINDOWEVENT_EXPOSED; continue; }
            if (e.type < SDL_KEYDOWN || e.type > SDL_MOUSEWHEEL || (e.type >= SDL_TEXTEDITING && e.type < SDL_MOUSEMOTION)) continue;
            if (e.type == SDL_KEYDOWN && (e.key.keysym.scancode == SDL_SCANCODE_POWER || e.key.keysym.scancode == SDL_SCANCODE_SLEEP)) continue;
            if (is_dark) { if (now - dark_at > 600 && e.type != SDL_KEYUP && e.type != SDL_MOUSEBUTTONUP) wake = 1; continue; }
            if (woke && now - woke < 400) continue;             /* what woke it does nothing else */
            last = now;
            if (e.type == SDL_MOUSEMOTION) { for (int i = 0; i < nlk; i++) if (SDL_PointInRect(&(SDL_Point){e.motion.x, e.motion.y}, &lk[i].r) && lk_focus != i) { lk_focus = i; again = 1; } }
            else if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == 1) { for (int i = 0; i < nlk; i++) if (SDL_PointInRect(&(SDL_Point){e.button.x, e.button.y}, &lk[i].r)) { press = lk[i].id; lk_focus = i; by = 1; } }
            else if ((e.type == SDL_MOUSEBUTTONUP && hold_id == 1) || (e.type == SDL_KEYUP && hold_id == 2)) { hold_id = 0; if (now - hold < HOLD) snprintf(lk_hint, sizeof lk_hint, "Per spegnere tieni premuto finché la barra è piena."); again = 1; }
            else if (e.type == SDL_KEYDOWN && !e.key.repeat) {
                SDL_Keycode s = e.key.keysym.sym;
                int d = s >= SDLK_0 && s <= SDLK_9 ? s - SDLK_0 : s == SDLK_KP_0 ? 0 : s >= SDLK_KP_1 && s <= SDLK_KP_9 ? s - SDLK_KP_1 + 1 : -1;
                if (lk_view == V_CODE && d >= 0) press = I_DIGIT + d;
                else if (lk_view == V_CODE && s == SDLK_BACKSPACE) press = I_DEL;
                else if (s == SDLK_RETURN || s == SDLK_KP_ENTER || s == SDLK_SPACE) {
                    if (lk_view == V_CODE && strlen(lk_code) >= 4 && s != SDLK_SPACE) lk_send();
                    else if (lk_focus < nlk) { press = lk[lk_focus].id; by = 2; }
                } else if (s == SDLK_ESCAPE && lk_view != V_LOCK) press = I_BACK;
                else if (s == SDLK_LEFT || s == SDLK_UP) lk_focus = (lk_focus + nlk - 1) % nlk;
                else if (s == SDLK_RIGHT || s == SDLK_DOWN) lk_focus = (lk_focus + 1) % nlk;
                again = 1;
            }
            if (press >= 0) {
                again = 1;
                if (press == I_IN) out = L_IN;
                else if (press == I_PHONE) out = L_PHONE;
                else if (press == I_OFF) { hold_id = by; hold = now; *lk_hint = 0; }
                else if (press == I_CODE) lk_go(V_CODE);
                else if (press == I_BACK) lk_go(V_LOCK);
                else if (press == I_DEL) { if (*lk_code && ph.answer[0] != '?') lk_code[strlen(lk_code) - 1] = 0; }
                else if (press >= I_MORE) { char q[24]; static const int M[4] = {15, 30, 60, 120}; snprintf(q, sizeof q, "more %d\n", M[press - I_MORE]); phone_say(q); rules_at = 0; }
                else if (press >= I_DIGIT) { lk_digit((char)('0' + press - I_DIGIT)); if (strlen(lk_code) == 6) { lk_draw(w, k); lk_send(); sent = now; } }
                press = -1;
                if (out >= 0) break;
            }
        }
        if (out >= 0) break;
        /* the keys of the case */
        if (is_dark) { if (keys & (WK_DOWN | WK_SLEEP | WK_OPEN)) wake = 1; }
        else {
            if (keys & WK_DOWN) { hold_id = 3; hold = now; last = now; }
            if (keys & WK_UP && hold_id == 3) {
                hold_id = 0;
                if (by_key) want_dark = 1;                      /* a short press: sleep */
                else { snprintf(lk_hint, sizeof lk_hint, "Per spegnere tieni premuto il pulsante rosso qui sotto."); again = 1; }
                by_key = 0;
            }
            if (keys & (WK_SHUT | WK_SLEEP)) want_dark = 1;
        }
        /* the bar */
        double kk = k;
        if (hold_id && !is_dark) { k = (double)(now - hold) / HOLD; if (now - hold > 400) by_key = 0; }
        else if (k > 0) {
            k = SDL_max(0, k - (double)(now - tick_at) / 350);
        }
        tick_at = now;
        if (k >= 1) { k = 1; out = L_OFF; }
        if (kk != k && !again && lk_view == V_LOCK && !is_dark) {
            SDL_Surface *s = SDL_GetWindowSurface(w);
            if (s) { lk_bar(s, k); SDL_UpdateWindowSurfaceRects(w, &HOLDR, 1); }
        }
        /* the helper and the parents' rules */
        int r = phone_poll();
        if (r == 3 || !strcmp(ph.kind, "restart")) out = L_RESTART;
        if (*ph.answer && ph.answer[0] != '?') {
            if (!strcmp(ph.answer, "ok")) lk_go(V_TIME);
            else { *lk_code = 0; snprintf(lk_hint, sizeof lk_hint, !strcmp(ph.answer, "no") ? "Codice sbagliato. Riprova." : "Troppi tentativi. Aspetta %d secondi.", atoi(ph.answer)); }
            *ph.answer = 0; again = 1; last = now;
        } else if (*ph.answer && now - sent > 15000) { *ph.answer = 0; *lk_code = 0; snprintf(lk_hint, sizeof lk_hint, "Non ha risposto. Riprova."); again = 1; }
        if (SDL_TICKS_PASSED(now, rules_at)) {
            int evening, p = plugged();
            rules_at = now + 1000;
            if (read_rules()) load_apps();
            if (p != plug) { plug = p; again |= !is_dark; }
            if (why && time_left(&evening)) { out = L_IN; wake = is_dark; }        /* the parents gave more time */
        }
        /* light and dark */
        if (wake && is_dark) { light(1); dark_at = 0; asked_sleep = 0; woke = last = now; again = 1; lk_go(V_LOCK); hold_id = 0; k = 0; want_dark = 0; SDL_RaiseWindow(w); SDL_SetWindowInputFocus(w); is_dark = 0; }
        if (out >= 0) break;
        if (!is_dark && !hold_id && k <= 0 && (want_dark || now - last > (why ? 300000u : 60000u))) {
            SDL_Surface *s = SDL_GetWindowSurface(w);
            want_dark = 0;
            if (s) {
                SDL_FillRect(s, NULL, 0);
                if (rules.sleep) {
                    SDL_Surface *b = base;
                    base = s;
                    text(f28, "Il computer dorme", W / 2, 180, WHITE, 1, 0);
                    text(f20, "Per svegliarlo premi il pulsante di accensione.", W / 2, 232, LILAC, 1, 0);
                    base = b;
                }
                SDL_UpdateWindowSurface(w);
                if (rules.sleep) SDL_Delay(1800);
            }
            sync();
            SDL_Delay(500);                                     /* the release of the key would switch the screen on again */
            SDL_PumpEvents(); SDL_FlushEvents(SDL_KEYDOWN, SDL_MOUSEWHEEL); keys_poll();
            light(0);
            dark_at = SDL_GetTicks(); was = slept();
            continue;
        }
        if (is_dark) {
            if (rules.sleep && !asked_sleep && now - dark_at > 1000) { asked_sleep = 1; phone_say("sleep\n"); }
            if ((!rules.sleep || now - dark_at > 60000) && now - dark_at > (lk_test ? 20000u : 1800000u)) { printf("dark for a long time: off\n"); light(1); out = L_OFF; }        /* not really asleep: the battery would run down */
            continue;
        }
        if (minute != time(NULL) / 60) { minute = (int)(time(NULL) / 60); again = 1; }
        if (again) { lk_draw(w, k); again = 0; }
    }
    printf("lock ended: %d\n", out); fflush(stdout);
    SDL_FreeSurface(base); base = home;
    SDL_DestroyWindow(w); SDL_PumpEvents();
    if (x) { if (had) { XSetErrorHandler(x_ignore); XSetInputFocus(x, had, back, CurrentTime); XSync(x, False); } XCloseDisplay(x); }
    SDL_FlushEvents(SDL_KEYDOWN, SDL_MOUSEWHEEL);
    rules.minute = SDL_GetTicks() + (Uint32)SDL_clamp(rest, 0, 60000);
    busy--;
    return out;
}
