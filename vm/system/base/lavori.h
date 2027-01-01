/* "I miei lavori": the works in real folders (one level), search, order, and the bin. Part of launcher.c.
   "I miei lavori/Spazio/Razzo.png" lies in the folder Spazio. The bin is "I miei lavori/.cestino": "Spazio|Razzo.png" came from Spazio, "|Razzo.png" from the top. */
#define PER 8
#define MAXFOLD 40
#define BIN ".cestino"
enum { L_ALL, L_PICS, L_PLAYS, L_BIN, L_NEW, L_SEARCH, L_CLEAR, L_SORT, L_COPY, L_INTO, L_NAME, L_DROP, L_NONE, L_BACK, L_EMPTY, L_OPEN, L_YES, L_NO, L_TOP, L_CRUMB };
enum { ASK_NONE, ASK_NEW, ASK_NAME, ASK_INTO, ASK_EMPTY, ASK_MENU };
typedef struct { char name[100]; int n; } Fold;
static Fold folds[MAXFOLD];
static int nfolds, shown[MAXFILE], nshown, fshown[MAXFOLD], nfshown;
static struct {
    int where, by_name, typing, ask, ask_page, menu_x, menu_y, fold;     /* where: L_ALL, L_PICS, L_PLAYS or L_BIN; fold: a folder that is renamed or has the menu, or -1 */
    char in[100], find[40], word[60], file[256];                    /* in: the open folder; file: the work that is renamed */
    int press, press_kind, x0, y0, x, y, drag;                      /* the mouse button is down on this item */
    int music, film;                                                /* what is being copied */
} lav = {.fold = -1, .press = -1};

static const char *work_file(const char *n) { const char *s = strrchr(n, '/'); return s ? s + 1 : n; }
static int items_into;
static int in_bin(const char *n) { return !strncmp(n, BIN "/", sizeof BIN); }
static void work_title(const char *n, char *out, size_t len)         /* without folder and ending */
{
    const char *f = work_file(n), *b = in_bin(n) ? strchr(f, '|') : NULL;
    snprintf(out, len, "%s", b ? b + 1 : f);
    char *dot = strrchr(out, '.');
    if (dot && dot != out) *dot = 0;
}
static void plain(const char *s, char *o, size_t len)               /* small letters without accents, to search and to put in order */
{
    size_t k = 0;
    for (; *s && k + 1 < len; s++) {
        unsigned char c = (unsigned char)*s, d = (unsigned char)s[1];
        if (c == 0xC3 && d) {
            s++; d |= 0x20;
            o[k++] = d <= 0xA5 ? 'a' : d == 0xA7 ? 'c' : d >= 0xA8 && d <= 0xAB ? 'e' : d >= 0xAC && d <= 0xAF ? 'i' : d == 0xB1 ? 'n' : d >= 0xB2 && d <= 0xB6 ? 'o' : d >= 0xB9 && d <= 0xBC ? 'u' : '?';
        } else o[k++] = (char)(c >= 'A' && c <= 'Z' ? c + 32 : c);
    }
    o[k] = 0;
}
static int by_order(const void *a, const void *b)
{
    const Work *x = &works[*(const int *)a], *y = &works[*(const int *)b];
    char s[256], t[256], u[256], v[256];
    if (!lav.by_name && x->when != y->when) return x->when < y->when ? 1 : -1;
    work_title(x->name, s, sizeof s); work_title(y->name, t, sizeof t);
    plain(s, u, sizeof u); plain(t, v, sizeof v);
    int r = strverscmp(u, v);
    return r ? r : strcmp(x->name, y->name);
}
static int by_folder(const void *a, const void *b)
{
    char u[100], v[100];
    plain(((const Fold *)a)->name, u, sizeof u); plain(((const Fold *)b)->name, v, sizeof v);
    int r = strverscmp(u, v);
    return r ? r : strcmp(((const Fold *)a)->name, ((const Fold *)b)->name);
}

/* what is on the page now */
static void choose(void)
{
    char what[80], s[256], t[256];
    plain(lav.find, what, sizeof what);
    nshown = nfshown = 0;
    int top = lav.where == L_ALL && !*lav.in;
    for (int i = 0; top && i < nfolds; i++) { plain(folds[i].name, t, sizeof t); if (!*what || strstr(t, what)) fshown[nfshown++] = i; }
    for (int i = 0; i < nworks; i++) {
        const char *n = works[i].name, *slash = strchr(n, '/');
        if (lav.where == L_ALL && !*what && *lav.in ? !slash || strncmp(n, lav.in, (size_t)(slash - n)) || lav.in[slash - n] : lav.where == L_ALL && !*what && slash) continue;
        if (lav.where == L_PICS || lav.where == L_PLAYS) {
            if (!works[i].kind) works[i].kind = work_kind(n);
            if ((works[i].kind == 'P') != (lav.where == L_PICS)) continue;
        }
        if (*what) { work_title(n, s, sizeof s); plain(s, t, sizeof t); if (!strstr(t, what)) continue; }       /* searches in every folder */
        shown[nshown++] = i;
    }
    qsort(shown, (size_t)nshown, sizeof *shown, by_order);
    int all = nshown + nfshown;
    if (page * PER >= all) page = SDL_max(0, (all - 1) / PER);
}
static void read_folder(const char *sub)
{
    char p[1400];
    struct dirent *e;
    struct stat st;
    snprintf(p, sizeof p, "%s%s%s", workdir, *sub ? "/" : "", sub);
    int fd = open(p, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
    DIR *d = fd >= 0 ? fdopendir(fd) : NULL;
    while (d && (e = readdir(d))) {
        if (*e->d_name == '.' || fstatat(dirfd(d), e->d_name, &st, AT_SYMLINK_NOFOLLOW)) continue;
        if (S_ISDIR(st.st_mode) && !*sub && nfolds < MAXFOLD && strlen(e->d_name) < sizeof folds[0].name) { snprintf(folds[nfolds].name, sizeof folds[0].name, "%s", e->d_name); folds[nfolds++].n = 0; }
        if (!S_ISREG(st.st_mode) || nworks >= MAXFILE) continue;
        snprintf(p, sizeof p, "%s%s%s", sub, *sub ? "/" : "", e->d_name);
        works[nworks++] = (Work){strdup(p), st.st_mtime, 0, 0};
    }
    if (d) closedir(d);
}
static void load_works(void)
{
    for (int i = 0; i < nworks; i++) free(works[i].name);
    nworks = nfolds = 0;
    mkdir(workdir, 0755);
    if (lav.where == L_BIN) read_folder(BIN);
    else {
        read_folder("");
        qsort(folds, (size_t)nfolds, sizeof *folds, by_folder);
        for (int i = 0; i < nfolds; i++) { int was = nworks; read_folder(folds[i].name); folds[i].n = nworks - was; }
        if (*lav.in) { int i = 0; while (i < nfolds && strcmp(folds[i].name, lav.in)) i++; if (i == nfolds) *lav.in = 0; }
    }
    choose();
}
static int selected(void) { int n = 0; for (int i = 0; i < nworks; i++) n += works[i].sel; return n; }
static int one_selected(void) { for (int i = 0; i < nworks; i++) if (works[i].sel) return i; return -1; }
static void select_none(void) { for (int i = 0; i < nworks; i++) works[i].sel = 0; }
static int in_fold(int i, int f) { size_t n = strlen(folds[f].name); return !strncmp(works[i].name, folds[f].name, n) && works[i].name[n] == '/'; }
static int fold_selected(int f) { int n = 0, s = 0; for (int i = 0; i < nworks; i++) if (in_fold(i, f)) { n++; s += works[i].sel; } return n && n == s; }

/* ---------------------------------------------------------------- moving. Everything stays on the card's same file system: a rename, so a power cut never loses a work */
static void to_disk(void) { int fd = open(workdir, O_RDONLY | O_DIRECTORY); if (fd >= 0) { syncfs(fd); close(fd); } }
/* from: a path below the works; into: a folder, BIN or "" for the top; name: how the file is to be called there */
static int move_file(const char *from, const char *into, const char *name)
{
    char a[1400], b[1400], base_[300];
    struct stat st;
    snprintf(a, sizeof a, "%s/%s", workdir, from);
    if (*into) { snprintf(b, sizeof b, "%s/%s", workdir, into); mkdir(b, 0755); if (lstat(b, &st) || !S_ISDIR(st.st_mode)) return 0; }
    snprintf(base_, sizeof base_, "%s", name);
    char *dot = strrchr(base_, '.'); const char *ext = "";
    if (dot && dot != base_) { *dot = 0; ext = strrchr(name, '.'); }
    for (int i = 1; i < 1000; i++) {
        if (i == 1) snprintf(b, sizeof b, "%s%s%s/%s", workdir, *into ? "/" : "", into, name);
        else snprintf(b, sizeof b, "%s%s%s/%s (%d)%s", workdir, *into ? "/" : "", into, base_, i, ext);
        if (!strcmp(a, b)) return 1;
        if (lstat(b, &st)) return !rename(a, b);
    }
    return 0;
}
static int drop_file(const char *n)             /* into the bin */
{
    char t[600];
    const char *f = work_file(n);
    if (f == n) snprintf(t, sizeof t, "|%s", n); else snprintf(t, sizeof t, "%.*s|%s", (int)(f - n - 1), n, f);
    return move_file(n, BIN, t);
}
static int take_back(const char *n)
{
    char into[300] = "";
    const char *f = work_file(n), *b = strchr(f, '|');
    if (b && b - f < (int)sizeof into) snprintf(into, sizeof into, "%.*s", (int)(b - f), f);
    if (*into == '.') *into = 0;
    return move_file(n, into, b ? b + 1 : f);
}
static void done(int ok, int n, const char *one, const char *many)
{
    char s[96];
    to_disk(); load_works();
    if (!ok) say("Non ci sono riuscito");
    else if (n == 1) say(one);
    else { snprintf(s, sizeof s, many, n); say(s); }
}
static void drop_selected(void)
{
    int n = 0, ok = 1;
    for (int i = 0; i < nworks; i++) if (works[i].sel) { ok &= drop_file(works[i].name); n++; }
    if (n) done(ok, n, "È nel cestino", "%d lavori nel cestino");
}
static void back_selected(void)
{
    int n = 0, ok = 1;
    for (int i = 0; i < nworks; i++) if (works[i].sel) { ok &= take_back(works[i].name); n++; }
    if (n) done(ok, n, "È tornato al suo posto", "%d lavori tornati al loro posto");
}
static void put_selected(const char *into)
{
    int n = 0, ok = 1;
    for (int i = 0; i < nworks; i++) if (works[i].sel) { ok &= move_file(works[i].name, into, work_file(works[i].name)); n++; }
    char a[96]; snprintf(a, sizeof a, "Spostato in %.60s", *into ? into : "I miei lavori");
    if (n) done(ok, n, a, "%d lavori spostati");
}
static void drop_folder(int f)                  /* its works go into the bin and remember where they were */
{
    char p[1400];
    int ok = 1;
    for (int i = 0; i < nworks; i++) if (in_fold(i, f)) ok &= drop_file(works[i].name);
    snprintf(p, sizeof p, "%s/%s", workdir, folds[f].name);
    ok &= !rmdir(p);
    done(ok, 1, "La cartella è nel cestino", "");
}
static void empty_bin(void)
{
    char p[1400];
    int ok = 1;
    for (int i = 0; i < nworks; i++) if (in_bin(works[i].name)) { snprintf(p, sizeof p, "%s/%s", workdir, works[i].name); ok &= !unlink(p); }
    done(ok, 1, "Il cestino è vuoto", "");
}

/* ---------------------------------------------------------------- the letters: search, name of a folder, name of a work */
static char *lav_field(size_t *n) { if (lav.ask == ASK_NEW || lav.ask == ASK_NAME) { *n = 24; return lav.word; } if (lav.typing) { *n = 20; return lav.find; } return NULL; }
static int letters(const char *s) { int n = 0; for (; *s; s++) n += (*s & 0xC0) != 0x80; return n; }
static int lav_typing(void) { size_t n; return screen == WORKS && lav_field(&n); }
static void lav_type(const char *s)
{
    size_t max; char *f = lav_field(&max);
    if (!f || (unsigned char)*s < 32 || (unsigned char)*s == 127 || (*s == ' ' && !*f)) return;
    if (lav.ask && (strpbrk(s, "/\\|:*?\"<>") || (*s == '.' && !*f))) { say("Questo segno non va bene in un nome"); return; }
    size_t cap = f == lav.word ? sizeof lav.word : sizeof lav.find;
    if (letters(f) + letters(s) > (int)max || strlen(f) + strlen(s) + 1 > cap) return;
    strcat(f, s);
    if (f == lav.find) { page = 0; choose(); }
}
static void lav_erase(void)
{
    size_t max; char *f = lav_field(&max); size_t n = f ? strlen(f) : 0;
    while (n > 0) { n--; if ((f[n] & 0xC0) != 0x80) break; }
    if (f) f[n] = 0;
    if (f == lav.find) { page = 0; choose(); }
}
static void ask(int what) { lav.ask = what; lav.typing = 0; lav.ask_page = 0; focus = 0; toast_end = 0; }
static void ask_name(int work, int f)           /* a new name for a work or a folder */
{
    ask(ASK_NAME); lav.fold = f; *lav.file = 0;
    if (f >= 0) snprintf(lav.word, sizeof lav.word, "%.59s", folds[f].name);
    else { snprintf(lav.file, sizeof lav.file, "%s", works[work].name); char t[256]; work_title(works[work].name, t, sizeof t); snprintf(lav.word, sizeof lav.word, "%.59s", t); }
    while (*lav.word && (lav.word[strlen(lav.word) - 1] & 0xC0) == 0x80 && letters(lav.word) > 24) lav_erase();
}
static void name_ok(void)
{
    char a[1400], b[1400];
    struct stat st;
    for (size_t n = strlen(lav.word); n && (lav.word[n - 1] == ' ' || lav.word[n - 1] == '.'); ) lav.word[--n] = 0;
    if (!*lav.word) { say("Scrivi un nome"); return; }
    if (lav.ask == ASK_NEW) {
        if (nfolds >= MAXFOLD) { say("Ci sono già tante cartelle"); return; }
        snprintf(b, sizeof b, "%s/%s", workdir, lav.word);
        if (!lstat(b, &st)) { say("C’è già una cartella con questo nome"); return; }
        if (mkdir(b, 0755)) { say("Non ci sono riuscito"); return; }
        lav.ask = ASK_NONE;
        if (selected()) put_selected(lav.word); else { to_disk(); load_works(); say("Cartella pronta: trascina qui i tuoi lavori"); }
        return;
    }
    if (lav.fold >= 0) { snprintf(a, sizeof a, "%s/%s", workdir, folds[lav.fold].name); snprintf(b, sizeof b, "%s/%s", workdir, lav.word); }
    else {
        const char *f = work_file(lav.file), *dot = strrchr(f, '.');
        snprintf(a, sizeof a, "%s/%s", workdir, lav.file);
        snprintf(b, sizeof b, "%s/%.*s%s%s", workdir, (int)(f - lav.file), lav.file, lav.word, dot && dot != f ? dot : "");
    }
    if (strcmp(a, b)) {
        if (!lstat(b, &st)) { say(lav.fold >= 0 ? "C’è già una cartella con questo nome" : "C’è già un lavoro con questo nome"); return; }
        if (rename(a, b)) { say("Non ci sono riuscito"); return; }
    }
    lav.ask = ASK_NONE; focus = 0;
    to_disk(); load_works();
}

/* ---------------------------------------------------------------- drawing */
static SDL_Surface *icon(const char *n)
{
    static struct { char n[20]; SDL_Surface *s; } c[20];
    int i = 0;
    while (i < 20 && *c[i].n && strcmp(c[i].n, n)) i++;
    if (i == 20) return NULL;
    if (!*c[i].n) { char p[32]; snprintf(c[i].n, sizeof c[i].n, "%s", n); snprintf(p, sizeof p, "lv_%s", n); c[i].s = pic(p, 1); }
    return c[i].s;
}
static void ringed(SDL_Rect r, int rad, Uint32 c)       /* a box with the yellow ring when it is chosen; call before add() */
{
    if (nitems == focus) { round_box((SDL_Rect){r.x - 4, r.y - 4, r.w + 8, r.h + 8}, rad + 4, c == 0xffd45c ? 0xffffff : 0xffb52e); round_box((SDL_Rect){r.x - 2, r.y - 2, r.w + 4, r.h + 4}, rad + 2, 0x35104f); }
    round_box(r, rad, c);
}
static void pill(int id, SDL_Rect r, const char *pic_, const char *s, Uint32 c)
{
    int w = 0, i = pic_ ? 26 : 0;
    ringed(r, r.h / 2 - 1, c);
    TTF_SizeUTF8(f16, s, &w, NULL);
    w = SDL_min(w, r.w - 20 - i);
    int x = r.x + (r.w - w - i) / 2;
    if (pic_) put(icon(pic_), base, x, r.y + r.h / 2 - 10);
    text(f16, s, x + i, r.y + r.h / 2 - 10, DARK, 0, r.w - 18 - i);
    add(K_LAV, id, r);
}
static int over(SDL_Rect r) { return lav.drag && SDL_PointInRect(&(SDL_Point){lav.x, lav.y}, &r); }
static void side(int id, int y, const char *pic_, const char *s)
{
    SDL_Rect r = {20, y, 146, 38};
    int hot = over(r) && (id == L_BIN || id == L_ALL), on = lav.where == id;
    if (nitems == focus || on || hot) ringed(r, 11, hot ? 0xffb52e : on ? 0xffd45c : 0xffffff);
    put(icon(pic_), base, 30, y + 9);
    text(f16, s, 58, y + 9, DARK, 0, 106);
    add(K_LAV, id, r);
}
static SDL_Rect cell(int k) { return (SDL_Rect){178 + k % 4 * 151, 108 + k / 4 * 128, 145, 122}; }
static void circle(int kind, int arg, int x, int y, int on)
{
    if (nitems == focus) disc(base, x, y, 17, 0xffb52e);
    if (on) { disc(base, x, y, 13, 0x2fa866); for (int i = 0; i < 5; i++) disc(base, x - 6 + i, y - 1 + i, 1, 0xffffff); for (int i = 0; i < 8; i++) disc(base, x - 2 + i, y + 3 - i, 1, 0xffffff); }
    else { disc(base, x, y, 13, 0x35104f); disc(base, x, y, 11, 0xffffff); }
    add(kind, arg, (SDL_Rect){x - 19, y - 19, 38, 38});
}
static void draw_ask(void);
static void base_works(void)
{
    char s[160];
    int all = nshown + nfshown, bin = lav.where == L_BIN, n = selected(), from = page * PER;
    static const SDL_Color GREY = {110, 86, 138, 255};
    if (lav.ask) focus = SDL_max(focus, 0);
    int keep = focus;
    if (lav.ask) focus = -1;                                    /* the window behind a question shows no ring */
    thumb_wait = 0;
    put(bg_plain, base, 0, 0);
    put_button(B_HOME, 20, 10);
    top_bar("I miei lavori", 200);
    round_box((SDL_Rect){12, 64, 776, 338}, 15, 0xffffff);
    round_box((SDL_Rect){12, 64, 776, 40}, 15, 0xdccdf2);
    SDL_FillRect(base, &(SDL_Rect){12, 84, 776, 20}, SDL_MapRGB(base->format, 220, 205, 242));
    round_box((SDL_Rect){12, 104, 160, 298}, 15, 0xf1e9fb);
    SDL_FillRect(base, &(SDL_Rect){12, 104, 160, 30}, SDL_MapRGB(base->format, 241, 233, 251)); SDL_FillRect(base, &(SDL_Rect){150, 104, 22, 298}, SDL_MapRGB(base->format, 241, 233, 251));
    /* where we are */
    if (lav.where == L_ALL && *lav.in) {
        int w;
        SDL_Rect r = {20, 68, 146, 32};
        if (nitems == focus || over(r)) ringed(r, 11, over(r) ? 0xffb52e : 0xffffff);
        put(icon("tutti"), base, 28, 74); text(f16, "I miei lavori", 54, 74, DARK, 0, 110);
        add(K_LAV, L_CRUMB, r);
        for (int i = 0; i <= 10; i++) disc(base, 178 + (i < 5 ? i : 10 - i), 79 + i, 1, 0x35104f);
        TTF_SizeUTF8(f18, lav.in, &w, NULL);
        text(f18, lav.in, 196, 73, DARK, 0, 250);
    } else {
        static const char *I[] = {"tutti", "disegni", "film", "cestino"}, *T[] = {"Tutti i lavori", "Disegni e foto", "Film e musica", "Cestino"};
        put(icon(I[lav.where]), base, 28, 74);
        text(f18, *lav.find ? "Risultati" : T[lav.where], 54, 73, DARK, 0, 380);
    }
    pill(L_SORT, (SDL_Rect){456, 69, 128, 30}, "ordine", lav.by_name ? "Per nome" : "Per data", 0xffffff);
    {
        SDL_Rect r = {592, 69, 186, 30};
        ringed(r, 14, lav.typing ? 0xfff1c9 : 0xffffff);
        put(icon("cerca"), base, 602, 74);
        text(f16, *lav.find || lav.typing ? lav.find : "Cerca", 628, 74, *lav.find ? DARK : GREY, 0, 118);
        if (lav.typing) { int w = 0; TTF_SizeUTF8(f16, lav.find, &w, NULL); SDL_FillRect(base, &(SDL_Rect){629 + SDL_min(w, 118), 74, 2, 20}, SDL_MapRGB(base->format, 224, 69, 92)); }
        add(K_LAV, L_SEARCH, r);
        if (*lav.find) { if (nitems == focus) disc(base, 763, 84, 15, 0xffb52e); put(icon("via"), base, 753, 74); add(K_LAV, L_CLEAR, (SDL_Rect){748, 69, 30, 30}); }
    }
    side(L_ALL, 112, "tutti", "Tutti"); side(L_PICS, 154, "disegni", "Disegni"); side(L_PLAYS, 196, "film", "Film e musica"); side(L_BIN, 238, "cestino", "Cestino");
    if (!bin) pill(L_NEW, (SDL_Rect){20, 358, 146, 36}, "piu", "Cartella", 0xffffff);
    if (!all) {
        const char *a = *lav.find ? "Non trovo niente" : bin ? "Il cestino è vuoto" : *lav.in ? "La cartella è vuota" : "Qui troverai i tuoi lavori";
        const char *b = *lav.find ? "Prova con meno lettere." : bin ? "Quello che butti resta qui finché non lo svuoti." : *lav.in ? "Trascina qui dentro i lavori da “Tutti”." : "Quando salvi qualcosa in un programma, compare qui.";
        text(f20, a, 480, 210, DARK, 1, 590); text(f16, b, 480, 244, GREY, 1, 590);
    }
    for (int k = 0; k < PER && from + k < all; k++) {
        SDL_Rect r = cell(k);
        if (from + k < nfshown) {
            int f = fshown[from + k], hot = over(r);
            if (nitems == focus || hot) { round_box((SDL_Rect){r.x - 2, r.y - 2, r.w + 4, r.h + 4}, 13, 0xffb52e); round_box((SDL_Rect){r.x + 1, r.y + 1, r.w - 2, r.h - 2}, 11, 0xfff1c9); }
            put(icon(hot ? "cartella_f" : "cartella"), base, r.x + 32, r.y + 10);
            text(f16, folds[f].name, r.x + r.w / 2, r.y + 76, DARK, 1, r.w - 10);
            snprintf(s, sizeof s, folds[f].n == 1 ? "1 lavoro" : folds[f].n ? "%d lavori" : "vuota", folds[f].n);
            text(f15, s, r.x + r.w / 2, r.y + 97, GREY, 1, r.w - 10);
            add(K_FOLD, f, r);
            continue;
        }
        int i = shown[from + k - nfshown];
        Work *w = &works[i];
        if (nitems == focus || w->sel) { round_box((SDL_Rect){r.x - 2, r.y - 2, r.w + 4, r.h + 4}, 13, nitems == focus ? 0xffb52e : 0x2fa866); round_box((SDL_Rect){r.x + 1, r.y + 1, r.w - 2, r.h - 2}, 11, nitems == focus ? 0xfff1c9 : 0xe4f6ea); }
        thumb(w, (SDL_Rect){r.x + 16, r.y + 5, 113, 69});
        if (!w->kind) w->kind = work_kind(w->name);
        if (w->kind != 'P') {                                   /* it plays */
            int x = r.x + 72, y = r.y + 39;
            disc(base, x, y, 18, 0x35104f); disc(base, x, y, 16, 0xffd45c);
            for (int j = 0; j < 14; j++) SDL_FillRect(base, &(SDL_Rect){x - 5 + j, y - (14 - j) * 8 / 14, 1, (14 - j) * 16 / 14}, SDL_MapRGB(base->format, 53, 16, 79));
        }
        work_title(w->name, s, sizeof s);
        text(f16, s, r.x + r.w / 2, r.y + 76, DARK, 1, r.w - 10);
        const char *slash = strrchr(w->name, '/');
        if (slash && !*lav.in && !bin) snprintf(s, sizeof s, "in %.*s", (int)(slash - w->name), w->name); else when(w->when, s, sizeof s);
        text(f15, s, r.x + r.w / 2, r.y + 97, GREY, 1, r.w - 10);
        add(K_CARD, i, r);
    }
    for (int k = 0; k < PER && from + k < all; k++) {           /* the circles lie above the cards */
        SDL_Rect r = cell(k);
        if (from + k >= nfshown) { int i = shown[from + k - nfshown]; circle(K_SEL, i, r.x + 124, r.y + 13, works[i].sel); }
        else if (folds[fshown[from + k]].n) circle(K_FSEL, fshown[from + k], r.x + 124, r.y + 13, fold_selected(fshown[from + k]));
    }
    if (all > PER) {
        snprintf(s, sizeof s, "%d di %d", page + 1, (all + PER - 1) / PER);
        text(f16, s, 480, 371, DARK, 1, 0);
        for (int i = 0; i < 2; i++) {
            int x = i ? 540 : 420, on = i ? (page + 1) * PER < all : page > 0;
            if (nitems == focus) disc(base, x, 380, 18, 0xffb52e);
            disc(base, x, 380, 15, on ? 0x35104f : 0xd9cde8);
            for (int k = 0; k <= 10; k++) disc(base, x + (i ? 3 - abs(k - 5) : abs(k - 5) - 3), 375 + k, 1, 0xffffff);
            add(K_BTN, i ? B_DOPO : B_PRIMA, (SDL_Rect){x - 20, 361, 40, 38});
        }
    }
    /* what can be done now */
    if (copying) {
        text(f20, lav.music ? "Preparo la musica..." : lav.film ? "Preparo i cartoni..." : "Sto copiando...", 24, 428, WHITE, 0, 0);
        text(f16, "Non togliere la chiavetta!", 776, 431, YELLOW, 2, 0);
    } else if (bin) {
        if (n) { snprintf(s, sizeof s, n == 1 ? "1 scelto" : "%d scelti", n); text(f18, s, 24, 430, WHITE, 0, 110); pill(L_BACK, (SDL_Rect){140, 418, 200, 44}, "indietro", "Rimetti a posto", 0xffd45c); }
        else if (all) text(f16, "Scegli che cosa rimettere a posto.", 24, 431, WHITE, 0, 420);
        if (nworks) pill(L_EMPTY, (SDL_Rect){568, 418, 208, 44}, "cestino", "Svuota il cestino", 0xffffff);
    } else if (n) {
        snprintf(s, sizeof s, n == 1 ? "1 scelto" : "%d scelti", n);
        text(f18, s, 24, 430, WHITE, 0, 100);
        pill(L_COPY, (SDL_Rect){122, 418, 172, 44}, "usb", "Sulla chiavetta", usb_ready ? 0xffd45c : 0xcbb8dc);
        pill(L_INTO, (SDL_Rect){304, 418, 160, 44}, "tutti", "In una cartella", 0xffffff);
        if (n == 1) pill(L_NAME, (SDL_Rect){474, 418, 112, 44}, "nome", "Nome", 0xffffff);
        pill(L_DROP, (SDL_Rect){n == 1 ? 596 : 474, 418, 112, 44}, "cestino", "Butta", 0xffffff);
        pill(L_NONE, (SDL_Rect){728, 418, 48, 44}, "via", "", 0xffffff);
    } else {
        pill(0, (SDL_Rect){24, 418, 236, 44}, "telefono", "Collega un telefono", 0xffffff);
        items[nitems - 1].kind = K_BTN; items[nitems - 1].arg = B_TELEFONO;
        const char *a = usb_title ? usb_title : usb_ready ? "Chiavetta pronta" : "Chiavetta USB", *b = usb_title ? usb_text : usb_ready ? "Scegli i lavori con il cerchio." : "Inseriscila per copiare i lavori.";
        text(f18, a, 776, 416, usb_title ? YELLOW : WHITE, 2, 480); text(f16, b, 776, 440, LILAC, 2, 480);
    }
    if (lav.drag && lav.press >= 0 && lav.press < nworks) {
        int k = works[lav.press].sel ? n : 1;
        round_box((SDL_Rect){lav.x - 60, lav.y - 40, 121, 77}, 8, 0xffb52e);
        thumb(&works[lav.press], (SDL_Rect){lav.x - 56, lav.y - 36, 113, 69});
        if (k > 1) { snprintf(s, sizeof s, "%d", k); disc(base, lav.x + 56, lav.y - 36, 15, 0xe0455c); text(f16, s, lav.x + 56, lav.y - 46, WHITE, 1, 0); }
    }
    if (lav.ask) { focus = keep; draw_ask(); }
}
static void shade(void)
{
    for (int y = 0; y < H; y++) { Uint32 *o = (Uint32 *)((Uint8 *)base->pixels + y * base->pitch); for (int x = 0; x < W; x++) o[x] = ((o[x] >> 1) & 0x7f7f7f); }
}
static void row(int id, SDL_Rect r, const char *pic_, const char *s)
{
    if (nitems == focus) round_box(r, 9, 0xefe0ff);
    put(icon(pic_), base, r.x + 10, r.y + r.h / 2 - 10);
    text(f16, s, r.x + 40, r.y + r.h / 2 - 10, DARK, 0, r.w - 50);
    add(K_LAV, id, r);
}
static void draw_ask(void)
{
    nitems = 0;
    if (lav.ask == ASK_MENU) {
        int fold = lav.fold >= 0, bin = lav.where == L_BIN, n = bin ? 1 : fold ? 3 : 4;
        int x = SDL_min(lav.menu_x, W - 216), y = SDL_min(lav.menu_y, H - 20 - n * 38);
        round_box((SDL_Rect){x - 2, y - 2, 208, n * 38 + 16}, 13, 0x35104f);
        round_box((SDL_Rect){x, y, 204, n * 38 + 12}, 11, 0xffffff);
        SDL_Rect r = {x + 6, y + 6, 192, 36};
        if (bin) { row(L_BACK, r, "indietro", "Rimetti a posto"); return; }
        row(L_OPEN, r, fold ? "tutti" : "disegni", "Apri"); r.y += 38;
        row(L_NAME, r, "nome", "Cambia nome"); r.y += 38;
        if (!fold) { row(L_INTO, r, "tutti", "In una cartella"); r.y += 38; }
        row(L_DROP, r, "cestino", "Butta nel cestino");
        return;
    }
    shade();
    int h = lav.ask == ASK_INTO ? 300 : 210;
    SDL_Rect b = {W / 2 - 230, H / 2 - h / 2, 460, h};
    round_box((SDL_Rect){b.x - 4, b.y - 4, b.w + 8, b.h + 8}, 23, 0xffd45c);
    round_box(b, 20, 0x4a1c70);
    if (lav.ask == ASK_EMPTY) {
        char s[100];
        text(f20, "Vuoi svuotare il cestino?", W / 2, b.y + 34, WHITE, 1, 420);
        snprintf(s, sizeof s, nworks == 1 ? "C’è 1 lavoro. Non si può più riprendere." : "Ci sono %d lavori. Non si possono più riprendere.", nworks);
        text(f16, s, W / 2, b.y + 68, LILAC, 1, 430);
        pill(L_NO, (SDL_Rect){b.x + 30, b.y + 136, 190, 46}, NULL, "No, tienili", 0xffd45c);
        pill(L_YES, (SDL_Rect){b.x + 240, b.y + 136, 190, 46}, "cestino", "Sì, svuota", 0xffffff);
        return;
    }
    if (lav.ask == ASK_INTO) {
        text(f20, "In quale cartella?", W / 2, b.y + 18, WHITE, 1, 420);
        int inside = 0, k = 0;                  /* first a new folder, then the top when a chosen work is in a folder, then the folders */
        for (int i = 0; i < nworks; i++) if (works[i].sel && strchr(works[i].name, '/')) inside = 1;
        int any = nfolds + 1 + inside;
        for (int i = lav.ask_page * 6; i < any && k < 6; i++, k++) {
            SDL_Rect r = {b.x + 20 + k % 2 * 214, b.y + 54 + k / 2 * 50, 206, 42};
            if (i == 0) pill(L_NEW, r, "piu", "Nuova cartella", 0xffffff);
            else if (i == inside) pill(L_TOP, r, "indietro", "Fuori dalle cartelle", 0xffffff);
            else { ringed(r, 14, 0xffffff); put(icon("tutti"), base, r.x + 12, r.y + 11); text(f16, folds[i - 1 - inside].name, r.x + 40, r.y + 11, DARK, 0, 156); add(K_INTO, i - 1 - inside, r); }
        }
        pill(L_NO, (SDL_Rect){b.x + 20, b.y + 236, 206, 44}, NULL, "Annulla", 0xffd45c);
        items_into = any;
        if (any > 6) pill(L_SORT, (SDL_Rect){b.x + 234, b.y + 236, 206, 44}, NULL, "Altre cartelle", 0xffffff);
        return;
    }
    int w = 0;
    text(f20, lav.ask == ASK_NEW ? "Come si chiama la cartella?" : "Come si chiama?", W / 2, b.y + 22, WHITE, 1, 420);
    round_box((SDL_Rect){b.x + 30, b.y + 62, 400, 46}, 14, 0xffffff);
    TTF_SizeUTF8(f20, lav.word, &w, NULL);
    text(f20, lav.word, b.x + 46, b.y + 73, DARK, 0, 368);
    SDL_FillRect(base, &(SDL_Rect){b.x + 48 + SDL_min(w, 368), b.y + 73, 2, 24}, SDL_MapRGB(base->format, 224, 69, 92));
    pill(L_YES, (SDL_Rect){b.x + 240, b.y + 138, 190, 46}, NULL, "Va bene", 0xffd45c);
    pill(L_NO, (SDL_Rect){b.x + 30, b.y + 138, 190, 46}, NULL, "Annulla", 0xffffff);
}

/* ---------------------------------------------------------------- what the clicks and keys do */
static void open_work(int i, int step);
static void see(int where) { toast_end = 0; lav.where = where; *lav.in = *lav.find = 0; lav.typing = 0; page = 0; usb_title = NULL; load_works(); }
static void open_folder(int f) { snprintf(lav.in, sizeof lav.in, "%s", folds[f].name); lav.where = L_ALL; *lav.find = 0; lav.typing = 0; page = 0; choose(); focus = 0; }
static void lav_start(void) { lav.where = L_ALL; *lav.in = *lav.find = 0; lav.typing = lav.ask = lav.drag = 0; lav.press = lav.fold = -1; page = 0; load_works(); }
static void copy_selected(void)
{
    if (!usb_ready) { say("Inserisci una chiavetta USB"); return; }
    lav.music = lav.film = 0;
    for (int i = 0; i < nworks; i++) if (works[i].sel) { char k = work_kind(works[i].name); lav.music |= k == 'C' || k == 'R' || k == 'T'; lav.film |= k == 'F'; }
    usb_title = NULL;
    start_copy();
}
static void select_it(int kind, int arg)
{
    if (copying) return;
    usb_title = NULL;
    if (kind == K_FSEL || kind == K_FOLD) { int on = !fold_selected(arg); for (int i = 0; i < nworks; i++) if (in_fold(i, arg)) works[i].sel = on; }
    else works[arg].sel ^= 1;
}
static void lav_menu(int kind, int arg, int x, int y)            /* right click */
{
    if (copying) return;
    select_none();
    lav.fold = kind == K_FOLD || kind == K_FSEL ? arg : -1;
    if (lav.fold < 0) works[arg].sel = 1;
    ask(ASK_MENU); lav.menu_x = x; lav.menu_y = y;
}
static void lav_press(int a)
{
    int menu = lav.ask == ASK_MENU;
    if (copying && a > L_CLEAR) return;
    if (copying && (a == L_NEW || a == L_BIN)) return;
    lav.typing = 0;
    switch (a) {
    case L_ALL: case L_PICS: case L_PLAYS: case L_BIN: see(a); break;
    case L_CRUMB: see(L_ALL); break;
    case L_NEW: ask(ASK_NEW); *lav.word = 0; break;
    case L_SEARCH: lav.typing = 1; toast_end = 0; break;
    case L_CLEAR: *lav.find = 0; page = 0; choose(); break;
    case L_SORT: if (lav.ask == ASK_INTO) { lav.ask_page = (lav.ask_page + 1) * 6 < items_into ? lav.ask_page + 1 : 0; focus = 0; } else { lav.by_name ^= 1; page = 0; choose(); } break;
    case L_COPY: copy_selected(); break;
    case L_INTO: ask(ASK_INTO); break;
    case L_NAME: if (menu && lav.fold >= 0) ask_name(-1, lav.fold); else if (selected() == 1) ask_name(one_selected(), -1); break;
    case L_DROP: lav.ask = ASK_NONE; if (menu && lav.fold >= 0) drop_folder(lav.fold); else drop_selected(); lav.fold = -1; focus = 0; break;
    case L_NONE: select_none(); break;
    case L_BACK: lav.ask = ASK_NONE; back_selected(); break;
    case L_EMPTY: ask(ASK_EMPTY); break;
    case L_OPEN: { int f = lav.fold, i = one_selected(); lav.ask = ASK_NONE; lav.fold = -1; select_none(); if (f >= 0) open_folder(f); else open_work(i, 0); break; }
    case L_TOP: lav.ask = ASK_NONE; put_selected(""); break;
    case L_YES: if (lav.ask == ASK_EMPTY) { lav.ask = ASK_NONE; empty_bin(); } else name_ok(); break;
    case L_NO: lav.ask = ASK_NONE; lav.fold = -1; toast_end = 0; break;
    }
}
static void lav_into(int f) { char n[100]; snprintf(n, sizeof n, "%s", folds[f].name); lav.ask = ASK_NONE; put_selected(n); }
static int lav_up(void)                         /* Esc: one step back; 0 = leave the works */
{
    if (lav.ask) { lav_press(L_NO); return 1; }
    if (lav.typing || *lav.find) { lav.typing = 0; *lav.find = 0; page = 0; choose(); return 1; }
    if (selected() && !copying) { select_none(); return 1; }
    if (*lav.in || lav.where != L_ALL) { see(L_ALL); focus = 0; return 1; }
    return 0;
}
/* the button of the mouse: a click opens when it goes up, dragging a work moves it */
static void lav_down(int i, int x, int y)
{
    lav.press = -1; lav.drag = 0;
    if (i < 0) { if (lav.ask == ASK_MENU) lav.ask = ASK_NONE; lav.typing = 0; return; }
    if (items[i].kind != K_CARD) { press(i); return; }
    focus = i; lav.typing = 0; toast_end = 0; lav.press = items[i].arg; lav.x0 = lav.x = x; lav.y0 = lav.y = y;
}
static int lav_moved(int x, int y)
{
    if (lav.press < 0) return 0;
    lav.x = x; lav.y = y;
    if (!lav.drag && !copying && abs(x - lav.x0) + abs(y - lav.y0) > 10) lav.drag = 1;
    return lav.drag;
}
static int lav_released(int x, int y)
{
    int w = lav.press, d = lav.drag, i = at(x, y);
    lav.press = -1; lav.drag = 0;
    if (w < 0 || w >= nworks) return 0;
    if (!d) { if (i >= 0 && items[i].kind == K_CARD && items[i].arg == w) press(i); return 1; }
    int k = i < 0 ? -1 : items[i].kind, a = i < 0 ? -1 : items[i].arg;
    if (k == K_FSEL) k = K_FOLD;
    if (k != K_FOLD && (k != K_LAV || (a != L_BIN && a != L_ALL && a != L_CRUMB))) return 1;
    if (!works[w].sel) { select_none(); works[w].sel = 1; }
    if (k == K_FOLD) lav_into(a);
    else if (a == L_BIN) { if (lav.where != L_BIN) drop_selected(); else select_none(); }
    else if (lav.where == L_BIN) back_selected();
    else put_selected("");
    return 1;
}
static void lav_page(int d) { int all = nshown + nfshown; if (lav.ask) return; if (d < 0 && page > 0) page--; else if (d > 0 && (page + 1) * PER < all) page++; }
static void lav_help(void)
{
    if (nworks) aiuto_first("lavori");
    aiuto_say(lav.where == L_BIN ? "Nel cestino c’è quello che hai buttato. Finché non lo svuoti, puoi rimettere tutto a posto." : nworks ? "Qui ci sono i lavori che hai salvato. Per continuarne uno, apri il gioco con cui l’hai fatto e clicca Apri." : "Qui compariranno i lavori che salvi nei giochi.");
    if (lav.where != L_BIN) aiuto_item(K_CARD, -1, "Clicca un lavoro per vederlo a schermo intero. Le canzoni suonano e i cartoni si muovono.");
    aiuto_item(K_SEL, -1, "Clicca il cerchio per scegliere un lavoro. Sotto compare che cosa puoi farne.");
    aiuto_item(K_LAV, L_NEW, "Le cartelle tengono in ordine: fanne una, dalle un nome, poi trascinaci dentro i lavori.");
    aiuto_item(K_FOLD, -1, "Clicca una cartella per aprirla. Puoi trascinarci sopra un lavoro.");
    aiuto_item(K_LAV, L_SEARCH, "Non trovi un lavoro? Clicca qui e scrivi il suo nome.");
    aiuto_item(K_LAV, L_SORT, "In ordine di data: prima i più nuovi. In ordine di nome: dalla A alla Z.");
    if (lav.where != L_BIN) aiuto_item(K_LAV, L_BIN, "Quello che butti finisce qui. Se ci ripensi, lo rimetti a posto.");
    aiuto_item(K_LAV, L_EMPTY, "Questo cancella per sempre: prima te lo chiede.");
    aiuto_item(K_LAV, L_COPY, "Copia i lavori scelti sulla chiavetta USB. I cartoni diventano GIF e le canzoni MP3, così si aprono dappertutto.");
    aiuto_item(K_BTN, B_TELEFONO, "Per i genitori: con il telefono vedono e scaricano i lavori e cambiano le impostazioni.");
    if (nworks) { aiuto_key("Clic", "apre"); aiuto_key("Trascina", "mette in una cartella"); aiuto_key("Tasto destro", "che cosa posso farne"); aiuto_key("Rotella", "gira pagina"); aiuto_key("Spazio", "sceglie un lavoro"); aiuto_key("Canc", "butta nel cestino"); aiuto_key("F2", "cambia nome"); aiuto_key("Ctrl + F", "cerca"); aiuto_key("Esc", "torna indietro"); }
}
