/* The home Wi-Fi, chosen here on the computer the first time: a list, then the password with the keyboard. Only while no
   parent has a profile: eee-parents decides that, afterwards the Wi-Fi is changed from the phone. Part of launcher.c. */
#define MAXNET 20
enum { R_AGAIN = 100, R_OTHER, R_WITHOUT, R_GO, R_BACK, R_MORE, R_CHANGE };
static struct { char kind, bars; char name[100]; } nets[MAXNET];
static struct { int n, page, part, pick, by_hand; char name[33], pass[64]; } rete;      /* part 0: the list, 1: the name of another network, 2: the password */
static void phone_say(const char *s);

static void rete_forget(void) { memset(rete.pass, 0, sizeof rete.pass); memset(rete.name, 0, sizeof rete.name); rete.part = 0; }
static void rete_net(char *s)                   /* "psk<tab>3<tab>name" from the helper */
{
    char *k = strsep(&s, "\t"), *b = s ? strsep(&s, "\t") : NULL;
    if (!s || !*s || rete.n >= MAXNET) return;
    nets[rete.n].kind = !strcmp(k, "psk") ? 'p' : !strcmp(k, "open") ? 'o' : 'x';
    nets[rete.n].bars = (char)SDL_clamp(atoi(b), 1, 3);
    snprintf(nets[rete.n++].name, sizeof nets[0].name, "%s", s);
}
static void rete_new(int failed) { rete.n = 0; rete.page = 0; if (!failed) rete_forget(); focus = 0; }    /* after a mistake the password stays, to be corrected */
static char *rete_field(int *max) { *max = rete.part == 1 ? 32 : 63; return rete.part == 1 ? rete.name : rete.pass; }
static int rete_typing(void) { return screen == PHONE && !strcmp(ph.kind, "nets") && rete.part; }
static void rete_type(const char *s)
{
    int max; char *f = rete_field(&max);
    if ((unsigned char)*s >= 32 && (int)(strlen(f) + strlen(s)) <= max) { strcat(f, s); *ph.v[0] = 0; focus = 0; toast_end = 0; }
}
static void rete_erase(void)
{
    int max; char *f = rete_field(&max); size_t n = strlen(f);
    while (n > 0) { n--; if ((f[n] & 0xC0) != 0x80) break; }
    f[n] = 0;
}
static int rete_good(void) { return rete.part == 1 ? *rete.name != 0 : strlen(rete.pass) >= 8; }
static void rete_hex(char *to, const char *s) { for (; *s; s++, to += 2) sprintf(to, "%02x", (unsigned char)*s); *to = 0; }
static void rete_press(int a)
{
    toast_end = 0;
    if (a < MAXNET && a < rete.n) {
        if (nets[a].kind != 'p') { say(nets[a].kind == 'o' ? "Questa rete è senza password: non è sicura" : "Questo computer non può usare questa rete"); return; }
        rete_forget(); rete.pick = a; rete.part = 2; focus = 0; *ph.v[0] = 0;
    } else if (a == R_AGAIN || a == R_CHANGE) { rete_forget(); phone_say("wifi\n"); }
    else if (a == R_OTHER) { rete_forget(); rete.pick = -1; rete.part = 1; focus = 0; *ph.v[0] = 0; }
    else if (a == R_WITHOUT) { rete_forget(); rete.by_hand = 0; phone_say("own\n"); }
    else if (a == R_MORE) { rete.page = (rete.page + 1) * 5 < rete.n ? rete.page + 1 : 0; focus = 0; }
    else if (a == R_BACK) { rete.part = rete.part == 2 && rete.pick < 0 ? 1 : 0; focus = 0; *ph.v[0] = 0; }
    else if (a == R_GO) {
        if (!rete_good()) { say(rete.part == 1 ? "Scrivi il nome della rete" : "La password ha almeno 8 caratteri"); return; }
        if (rete.part == 1) { rete.part = 2; return; }
        char p[130], n[70], m[230];
        rete_hex(p, rete.pass); rete_hex(n, rete.name);
        if (rete.pick < 0) snprintf(m, sizeof m, "join x%s %s\n", n, p); else snprintf(m, sizeof m, "join %d %s\n", rete.pick, p);
        rete.by_hand = 1;
        phone_say(m);
        memset(p, 0, sizeof p); memset(m, 0, sizeof m);
    }
}

static void rete_button(int id, SDL_Rect r, const char *s, Uint32 c)
{
    if (nitems == focus) { round_box((SDL_Rect){r.x - 5, r.y - 5, r.w + 10, r.h + 10}, r.h / 2 + 4, c == 0xffd45c ? 0xffffff : 0xffd45c); round_box((SDL_Rect){r.x - 2, r.y - 2, r.w + 4, r.h + 4}, r.h / 2 + 1, 0x35104f); }
    round_box(r, r.h / 2 - 1, c);
    text(f18, s, r.x + r.w / 2, r.y + r.h / 2 - 11, DARK, 1, r.w - 24);
    add(K_WIFI, id, r);
}
static void rete_list(void)
{
    int from = rete.page * 5;
    for (int i = from; i < rete.n && i < from + 5; i++) {
        SDL_Rect r = {24, 74 + (i - from) * 58, 368, 50};
        int ok = nets[i].kind == 'p';
        if (nitems == focus) round_box((SDL_Rect){r.x - 5, r.y - 5, r.w + 10, r.h + 10}, 19, 0xffd45c);
        round_box(r, 15, ok ? 0xffffff : 0xb9a3cc);
        text(f20, nets[i].name, r.x + 18, r.y + (ok ? 13 : 5), DARK, 0, 280);
        if (!ok) text(f15, nets[i].kind == 'o' ? "Senza password: non è sicura" : "Non si può usare qui", r.x + 18, r.y + 28, DARK, 0, 280);
        for (int b = 0; b < 3; b++) SDL_FillRect(base, &(SDL_Rect){r.x + 322 + b * 9, r.y + 31 - b * 7, 6, 6 + b * 7}, b < nets[i].bars ? SDL_MapRGB(base->format, 53, 16, 79) : SDL_MapRGB(base->format, 214, 200, 226));
        add(K_WIFI, i, r);
    }
    if (!rete.n) { text(f20, "Non vedo nessuna rete.", 208, 160, WHITE, 1, 360); text(f18, "Avvicina il computer al modem", 208, 196, LILAC, 1, 360); text(f18, "e cerca di nuovo.", 208, 220, LILAC, 1, 360); }
    steps_bar(1);
    text(f28, "Il Wi-Fi di casa", 424, 124, WHITE, 0, 360);
    text(f20, "Scegli la tua rete dall’elenco.", 424, 168, WHITE, 0, 366);
    text(f18, "Perché? Così il computer parla", 424, 202, LILAC, 0, 366);
    text(f18, "con il telefono dei genitori e", 424, 226, LILAC, 0, 366);
    text(f18, "riceve gli aggiornamenti.", 424, 250, LILAC, 0, 366);
    text(f18, *ph.v[0] ? ph.v[0] : "", 424, 284, YELLOW, 0, 366);
    if (rete.n > 5) rete_button(R_MORE, (SDL_Rect){24, 374, 368, 44}, "Altre reti", 0xffffff);
    rete_button(R_AGAIN, (SDL_Rect){424, 318, 172, 44}, "Cerca di nuovo", 0xffffff);
    rete_button(R_OTHER, (SDL_Rect){608, 318, 172, 44}, "Un’altra rete", 0xffffff);
    rete_button(R_WITHOUT, (SDL_Rect){424, 374, 356, 44}, "Senza Wi-Fi per ora", 0xffffff);
}
static void rete_write(void)
{
    int max, w = 0; char *f = rete_field(&max); const char *s = f;
    steps_bar(1);
    text(f28, rete.part == 1 ? "Come si chiama la rete?" : "Scrivi la password", 40, 80, WHITE, 0, 380);
    if (rete.part == 2) { text(f18, "Rete:", 40, 128, WHITE, 0, 0); text(f20, rete.pick < 0 ? rete.name : nets[rete.pick].name, 94, 127, YELLOW, 0, 640); }
    else text(f18, "Scrivi il nome proprio come lo vedi sul telefono.", 40, 128, LILAC, 0, 700);
    round_box((SDL_Rect){36, 164, 728, 60}, 17, 0xffd45c); round_box((SDL_Rect){40, 168, 720, 52}, 14, 0xffffff);
    while (TTF_SizeUTF8(f28, s, &w, NULL), w > 680 && *s) do s++; while ((*s & 0xC0) == 0x80);       /* the end is what is being written */
    text(f28, s, 58, 177, DARK, 0, 0);
    SDL_FillRect(base, &(SDL_Rect){60 + (*s ? w : 0), 179, 3, 30}, SDL_MapRGB(base->format, 122, 53, 176));
    if (*ph.v[0]) { text(f20, ph.v[0], 40, 238, YELLOW, 0, 720); text(f18, "Controlla ogni lettera e riprova.", 40, 268, WHITE, 0, 720); }
    else if (rete.part == 2) {
        text(f18, "Usa la tastiera del computer. Maiuscole e minuscole contano.", 40, 238, WHITE, 0, 720);
        text(f18, "Dov’è? Di solito su un’etichetta sotto il modem, alla voce Password o Chiave.", 40, 266, LILAC, 0, 730);
    }
    rete_button(R_GO, (SDL_Rect){40, 318, 240, 52}, rete.part == 1 ? "Avanti" : "Collega", rete_good() ? 0xffd45c : 0xb9a3cc);
    rete_button(R_BACK, (SDL_Rect){300, 318, 240, 52}, rete.part == 2 && rete.pick >= 0 ? "Scegli un’altra rete" : "Indietro", 0xffffff);
}
static void rete_help(void)
{
    if (rete.part) {
        aiuto_say(rete.part == 1 ? "Qui scrivi il nome di una rete che non è nell’elenco.\nCopialo dal telefono: apri le impostazioni Wi-Fi e guarda il nome della tua rete." : "Passo 1: la password del Wi-Fi.\nÈ quella che usi per collegare a casa un telefono nuovo. Il computer la ricorda: si scrive una volta sola.");
        if (rete.part == 2) aiuto_area(36, 164, 728, 60, "1. Scrivi la password con la tastiera: qui la vedi, così la controlli.\n2. Per una maiuscola tieni premuto Maiusc.\n3. Premi Invio, oppure clicca Collega.");
        if (rete.part == 2) aiuto_say("Non va bene?\n1. Controlla la O e lo zero, la l e il numero 1.\n2. Guarda l’etichetta sotto il modem.\n3. Controlla che la rete scelta sia proprio la tua.");
        return;
    }
    aiuto_first("wifi");
    aiuto_say("Passo 1: il Wi-Fi di casa.\nChe cosa succede: il computer ha cercato le reti Wi-Fi vicine. Scegli quella di casa tua.");
    if (rete.n) aiuto_area(24, 72, 368, SDL_min(rete.n - rete.page * 5, 5) * 58, "1. Clicca il nome della tua rete. Più barrette ha, più è vicina.\n2. Nella pagina dopo scrivi la password.");
    aiuto_item(K_WIFI, R_AGAIN, "La tua rete non c’è? Avvicina il computer al modem e cerca di nuovo. Il computer vede solo le reti a 2,4 GHz, non quelle a 5 GHz.");
    aiuto_item(K_WIFI, R_OTHER, "Se la tua rete è nascosta, qui scrivi tu il suo nome.");
    aiuto_item(K_WIFI, R_WITHOUT, "Non hai il Wi-Fi o la password? Il telefono si collega lo stesso, con una piccola rete di questo computer. Il Wi-Fi si aggiunge dopo, dal telefono.");
}
