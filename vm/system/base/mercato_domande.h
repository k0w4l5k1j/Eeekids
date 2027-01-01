/* The questions of Mercato. Every round of five is made from one number (the seed), so a round that was left can go on as it was.
   place: 0 Bancarella, 1 Stazione, 2 Cucina, 3 Giornale, 4 Luna park, 5 Il giro in città. "mercato_check" (-DCHECK) looks at many thousands of them. */
#include <stdarg.h>
#define NQ 5
enum { W_CASH, W_CLOCK, W_PAD, W_JUG, W_SCALE, W_BARS, W_PICK, W_WHEEL };       /* how one answers */
enum { P_NONE, P_BILL, P_BOARD, P_TABLE, P_CHART, P_BAG, P_DICE, P_CLOCK };     /* what one looks at */
enum { U_EURO, U_MIN, U_G, U_N, U_ML };
/* the kinds of question, kept with the date in the file of the app: never change the order, add at the end */
enum { Q_SUM, Q_CHANGE, Q_PAY, Q_TIMES, Q_KILO, Q_FEWEST, Q_DISCOUNT, Q_OFFER, Q_EXTRA, Q_READ, Q_SET, Q_ARRIVE, Q_LASTS, Q_LEAVE, Q_CONNECT, Q_LATE, Q_24,
       Q_POUR, Q_WEIGH, Q_RECIPE, Q_LEFT, Q_PEOPLE, Q_GLASSES, Q_BAR, Q_MOST, Q_DRAW, Q_DIFF, Q_TOTAL, Q_MEAN, Q_MISSING, Q_GROW,
       Q_CERTAIN, Q_LIKELY, Q_WHEELS, Q_EXPECT, Q_DICE, Q_CHANCE, Q_EVEN, NKIND };

typedef struct {
    int kind, wid, panel, unit;
    int ans, start, min;                        /* start: where the hands begin; min: also the smallest number of coins */
    char ask[2][110], hint[260], why[2][110], btn[20], tray[28];
    struct { char a[24], b[14], c[14]; int icon, on; } row[4];
    int nrow; char title[40], hb[12], hc[12];
    char lab[5][6]; int v[5], nbar, top, line, unit1;       /* chart: highest value, distance of the lines, smallest step */
    int lit, blank;                             /* bars with a colour of their own (bits), the bar with "?" */
    char opt[4][30]; int nopt, ocol[4];
    Uint8 wheel[2][12]; int nw[2], win, even;
    int mark[5], nmark, back;                   /* the jumps in time */
    int panel_t;                                /* time of the clock to be read */
    int bag[4];                                 /* balls of each colour */
} Q;

static Uint32 seed_;
static int rnd(int a, int b) { seed_ ^= seed_ << 13; seed_ ^= seed_ >> 17; seed_ ^= seed_ << 5; return a + (int)((seed_ >> 3) % (Uint32)(b - a + 1)); }
#define FMT(to, ...) snprintf(to, sizeof(to), __VA_ARGS__)
static const char *str(const char *f, ...)      /* a few short texts at a time */
{
    static char b[16][120];
    static int n;
    va_list v;
    n = (n + 1) % 16;
    va_start(v, f); vsnprintf(b[n], sizeof b[n], f, v); va_end(v);
    return b[n];
}
static const char *eur(int c) { return str("%d,%02d €", c / 100, c % 100); }
static const char *euros(int c)                 /* in a sentence */
{
    if (c < 100) return str("%d centesimi", c);
    return c % 100 ? str("%d,%02d euro", c / 100, c % 100) : str("%d euro", c / 100);
}
static const char *hm(int t) { t = ((t % 1440) + 1440) % 1440; return str("%d:%02d", t / 60, t % 60); }
static const char *lasts(int d)
{
    const char *h = d / 60 == 1 ? "1 ora" : str("%d ore", d / 60);
    if (!(d % 60)) return h;
    return d < 60 ? str("%d minuti", d) : str("%s e %d minuti", h, d % 60);
}
static const char *HOURS[12] = {"dodici", "una", "due", "tre", "quattro", "cinque", "sei", "sette", "otto", "nove", "dieci", "undici"};
static const char *spoken(int t)                /* "le quattro e mezza", "l’una meno dieci" */
{
    static const char *M[12] = {"", " e cinque", " e dieci", " e un quarto", " e venti", " e venticinque", " e mezza", " meno venticinque", " meno venti", " meno un quarto", " meno dieci", " meno cinque"};
    int m = t % 60 / 5, h = (t / 60 + (m > 6)) % 12;
    return str("%s%s%s", h == 1 ? "l’" : "le ", HOURS[h], M[m]);
}
static int is_one(int t) { return (t / 60 + (t % 60 > 34)) % 12 == 1; }       /* "è l’una", "sono le due" */
static const struct { const char *art, *name, *the, *many; int price, kilo; } GOOD[12] = {
    {"mele", "Mele", "le mele", NULL, 220, 1}, {"pane", "Pane", "il pane", "panini", 180, 0}, {"latte", "Latte", "il latte", "bottiglie di latte", 160, 0}, {"banane", "Banane", "le banane", NULL, 200, 1},
    {"uova", "Uova", "le uova", "scatole di uova", 260, 0}, {"formaggio", "Formaggio", "il formaggio", NULL, 390, 1}, {"arance", "Arance", "le arance", NULL, 240, 1}, {"carote", "Carote", "le carote", NULL, 150, 1},
    {"pomodori", "Pomodori", "i pomodori", NULL, 280, 1}, {"succo", "Succo", "il succo", "succhi", 120, 0}, {"biscotti", "Biscotti", "i biscotti", "pacchi di biscotti", 230, 0}, {"miele", "Miele", "il miele", "vasetti di miele", 480, 0}};
static const char *COLOUR[4] = {"giallo", "blu", "viola", "rosso"}, *BALL[4] = {"gialla", "blu", "viola", "rossa"};
static const int BAGCOL[4] = {0xffc52b, 0x2f9df4, 0x8b5cf0, 0xe23c36};
static const char *DAYS[5] = {"Lun", "Mar", "Mer", "Gio", "Ven"}, *DAY[5] = {"lunedì", "martedì", "mercoledì", "giovedì", "venerdì"};
static const char *CITY[6] = {"Bologna", "Firenze", "Venezia", "Milano", "Roma", "Torino"};

static int coins_for(int c) { static const int V[] = {1000, 500, 200, 100, 50, 20, 10, 5, 2, 1}; int n = 0; for (int i = 0; i < 10; i++) { n += c / V[i]; c %= V[i]; } return n; }
static void ask(Q *q, const char *a, const char *b) { FMT(q->ask[0], "%s", a); FMT(q->ask[1], "%s", b); }
static void why(Q *q, const char *a, const char *b) { FMT(q->why[0], "%s", a); FMT(q->why[1], "%s", b); }
static void rowof(Q *q, const char *a, const char *b, const char *c, int icon, int on)
{
    int i = q->nrow++;
    FMT(q->row[i].a, "%s", a); FMT(q->row[i].b, "%s", b); FMT(q->row[i].c, "%s", c); q->row[i].icon = icon; q->row[i].on = on;
}
static void option(Q *q, const char *s, int col) { q->ocol[q->nopt] = col; FMT(q->opt[q->nopt], "%s", s); q->nopt++; }
static void mix_options(Q *q)                   /* the right one, the first, goes somewhere */
{
    int j = rnd(0, q->nopt - 1), c = q->ocol[0];
    char t[30];
    memcpy(t, q->opt[0], 30); memcpy(q->opt[0], q->opt[j], 30); memcpy(q->opt[j], t, 30);
    q->ocol[0] = q->ocol[j]; q->ocol[j] = c;
    q->ans = j;
}

/* ---------------------------------------------------------------- Bancarella */
static int price_of(int g, int step) { int p = GOOD[g].price * rnd(75, 130) / 100; return SDL_max(step, (p + step / 2) / step * step); }
static int goods(Q *q, int n, int step)         /* n things on the counter; gives the total */
{
    int g[4], sum = 0;
    const char *l = NULL;
    for (int i = 0; i < n; i++) {
        int again;
        do { again = 0; g[i] = rnd(0, 11); for (int j = 0; j < i; j++) again |= g[j] == g[i]; } while (again);
        int p = price_of(g[i], step);
        if (step == 1) p = p / 10 * 10 + 9 - rnd(0, 1) * 4;         /* 1,99 and 1,95, like in the shops */
        rowof(q, GOOD[g[i]].name, eur(p), "", g[i], 0);
        sum += p;
        l = !i ? GOOD[g[i]].the : str(i == n - 1 ? "%s e %s" : "%s, %s", l, GOOD[g[i]].the);
    }
    FMT(q->ask[0], "Prendo %s.", l);
    return sum;
}
static void q_sum(Q *q, int n, int step)
{
    q->kind = Q_SUM; q->wid = W_PAD; q->unit = U_EURO; q->panel = P_BILL;
    q->ans = goods(q, n, step);
    FMT(q->ask[1], "Quanto pago in tutto?");
    FMT(q->hint, "Somma prima gli euro interi.\nPoi i centesimi.\n100 centesimi fanno 1 euro in più.");
    int e = 0, c = 0;
    for (int i = 0; i < q->nrow; i++) { int a, b; sscanf(q->row[i].b, "%d,%d", &a, &b); e += a; c += b; }
    why(q, str("Gli euro: %d. I centesimi: %d.", e, c), str("In tutto %s.", euros(q->ans)));
}
static void change_of(Q *q, int total, int given)
{
    q->wid = W_CASH; q->unit = U_EURO; q->panel = P_BILL; q->ans = given - total;
    FMT(q->btn, "Ecco il resto"); FMT(q->tray, "Il vassoio del resto");
    int up = (total + 99) / 100 * 100;
    if (up == total) { FMT(q->hint, "Parti da %s e conta in avanti fino a %s.\nGli euro che aggiungi sono il resto.", euros(total), euros(given)); why(q, str("Da %s a %s", euros(total), euros(given)), str("mancano %s.", euros(q->ans))); }
    else {
        if (up == given) FMT(q->hint, "Conta in avanti da %s fino a %s.\nPrima arriva ai 10 centesimi più vicini, poi vai avanti di 10 in 10.", euros(total), euros(given));
        else FMT(q->hint, "Conta in avanti.\nPrima da %s fino a %s.\nPoi da lì fino a %s.\nMetti insieme i due pezzi.", euros(total), euros(up), euros(given));
        if (up == given) why(q, str("Da %s a %s", euros(total), euros(given)), str("mancano %s.", euros(q->ans)));
        else why(q, str("Da %s a %s: %s.", euros(total), euros(up), euros(up - total)), str("Fino a %s: %s. Il resto è %s.", euros(given), euros(given - up), eur(q->ans)));
    }
}
static int note_above(int total) { return total < 500 ? 500 : total < 1000 ? 1000 : total < 2000 ? 2000 : 5000; }
static void q_change(Q *q, int n, int step, int fewest)
{
    int total, given;
    do { q->nrow = 0; total = goods(q, n, step); given = note_above(total); } while (given - total > 2000);
    change_of(q, total, given);
    q->kind = fewest ? Q_FEWEST : Q_CHANGE;
    FMT(q->ask[1], fewest ? "Ecco %d euro. Mi dai il resto con meno monete possibile?" : "Ecco %d euro: quanto mi dai di resto?", given / 100);
    rowof(q, "Il cliente ti dà", eur(given), "", -1, 1);
    if (fewest) {
        q->min = coins_for(q->ans);
        FMT(q->hint, "Trova prima quanto è il resto: conta in avanti da %s a %s.\nPoi comincia dal pezzo più grande che ci sta, e così via.", euros(total), euros(given));
        why(q, str("Il resto è %s.", euros(q->ans)), str("%d pezzi, cominciando dal più grande.", q->min));
    }
}
static void q_pay(Q *q, int step)
{
    int g = rnd(0, 11), p = price_of(g, step);
    q->kind = Q_PAY; q->wid = W_CASH; q->unit = U_EURO; q->panel = P_BILL; q->ans = p;
    rowof(q, GOOD[g].name, eur(p), "", g, 0);
    ask(q, "Oggi al mercato compri tu!", str("Metti %s sul vassoio.", euros(p)));
    FMT(q->btn, "Pago!"); FMT(q->tray, "Paghi con questi soldi");
    FMT(q->hint, "Comincia dagli euro: prendi le monete più grandi.\nPoi aggiungi i centesimi, uno alla volta, e guarda il totale.");
    if (p % 100 && p > 100) why(q, str("%s vuol dire %d euro", euros(p), p / 100), str("e %d centesimi.", p % 100)); else why(q, str("Hai messo %s:", euros(p)), "il conto è giusto.");
}
static void q_times(Q *q, int step)
{
    int g, n = rnd(3, 6), p;
    do g = rnd(0, 11); while (!GOOD[g].many);
    p = g == 1 ? step * rnd(6, 9) : price_of(g, step);
    q->kind = Q_TIMES; q->wid = W_PAD; q->unit = U_EURO; q->panel = P_BILL; q->ans = n * p;
    ask(q, str("Prendo %d %s.", n, GOOD[g].many), "Quanto pago in tutto?");
    rowof(q, "Uno costa", eur(p), "", g, 0); rowof(q, "Quanti", str("× %d", n), "", -1, 0);
    FMT(q->hint, "Moltiplica prima gli euro per %d.\nPoi i centesimi per %d.\nMetti insieme: 100 centesimi sono 1 euro.", n, n);
    why(q, str("%d volte %s", n, euros(p)), str("fa %s.", euros(q->ans)));
}
static void q_kilo(Q *q, int hard)
{
    static const int GR[8] = {500, 1500, 2000, 2500, 250, 750, 1250, 1750};
    static const char *SAY[8] = {"mezzo chilo", "un chilo e mezzo", "due chili", "due chili e mezzo", "250 grammi", "750 grammi", "un chilo e 250 grammi", "un chilo e 750 grammi"};
    int g, w = hard ? rnd(4, 7) : rnd(0, 3), p;
    do g = rnd(0, 11); while (!GOOD[g].kilo);
    do p = price_of(g, hard ? 40 : 20); while (p < 100);
    q->kind = Q_KILO; q->wid = W_PAD; q->unit = U_EURO; q->panel = P_BILL; q->ans = p / 20 * GR[w] / 50;
    const char *of = str("%s", GOOD[g].name);
    ask(q, str("Vorrei %s di %c%s.", SAY[w], of[0] + 32, of + 1), "Quanto pago?");
    rowof(q, GOOD[g].name, eur(p), "al chilo", g, 0); rowof(q, "Sulla bilancia", str("%d g", GR[w]), "", -1, 1);
    int part = hard ? 250 : 500;
    if (GR[w] == part) FMT(q->hint, "Un chilo sono 1000 grammi.\n%d grammi sono %s di un chilo.\nDividi il prezzo.", part, hard ? "la quarta parte" : "la metà");
    else FMT(q->hint, "Un chilo sono 1000 grammi.\nTrova quanto costano %d grammi: dividi il prezzo per %d.\nPoi quante volte ci stanno?", part, 1000 / part);
    why(q, str("%d grammi costano %s.", part, euros(p * part / 1000)), GR[w] == part ? str("%s: 1 chilo diviso %d.", eur(q->ans), 1000 / part) : str("%d volte: %s.", GR[w] / part, euros(q->ans)));
}
static void q_discount(Q *q)
{
    static const int D[5] = {10, 20, 25, 50, 30};
    int g = rnd(0, 11), d = D[rnd(0, 4)], p;
    do p = rnd(4, 24) * (d == 25 ? 100 : 50); while (p * d % 500);
    q->kind = Q_DISCOUNT; q->wid = W_PAD; q->unit = U_EURO; q->panel = P_BILL; q->ans = p - p * d / 100;
    ask(q, str("Oggi c’è lo sconto del %d%% su questo cesto!", d), "Quanto pago?");
    rowof(q, str("Cesto con %s", GOOD[g].the), eur(p), "", g, 0); rowof(q, "Sconto", str("%d%%", d), "", -1, 1);
    if (d == 25 || d == 50) FMT(q->hint, "Il %d%% è la %s del prezzo.\nTrova quanto vale, poi toglilo dal prezzo.", d, d == 50 ? "metà" : "quarta parte");
    else FMT(q->hint, "Il 10%% è la decima parte del prezzo: dividi per 10.\n%sPoi togli lo sconto dal prezzo.", d == 10 ? "" : d == 20 ? "Il 20% è il doppio.\n" : "Il 30% è il triplo.\n");
    why(q, str("Lo sconto è %s.", euros(p * d / 100)), str("%s meno %s: %s.", eur(p), eur(p * d / 100), eur(q->ans)));
}
static void q_offer(Q *q)
{
    int g, a, b, c, na = rnd(2, 3), nb = rnd(4, 5), nc = 6;
    do g = rnd(0, 11); while (!GOOD[g].many);
    do { a = rnd(6, 16) * 10; b = rnd(6, 16) * 10; c = rnd(6, 16) * 10; } while (abs(a - b) < 10 || abs(a - c) < 10 || abs(b - c) < 10 || a < b || a > 140);
    int best = SDL_min(b, c), n0 = b < c ? nb : nc, p1 = b < c ? c : b;
    q->kind = Q_OFFER; q->wid = W_PICK; q->panel = P_BILL;
    ask(q, str("Ho tre offerte per %s %s.", g == 1 || g == 9 || g == 10 || g == 11 ? "i" : "le", GOOD[g].many), "In quale uno costa meno?");
    FMT(q->title, "Le tre offerte");
    int num[3] = {na, nb, nc}, pr[3] = {a * na, b * nb, c * nc};
    for (int i = 0; i < 3; i++) { rowof(q, str("%d per", num[i]), eur(pr[i]), "", g, 0); option(q, str("Quella da %d", num[i]), 0); if (num[i] == n0) q->ans = i; }
    FMT(q->hint, "Trova il prezzo di uno solo.\nDividi il prezzo dell’offerta per quanti sono.\nFallo per tutte e tre, poi confronta.");
    why(q, str("%d per %s: uno costa %s.", n0, eur(best * n0), eur(best)), str("Gli altri costano %s e %s.", eur(p1), eur(a)));
}
static void q_extra(Q *q)
{
    int total, given, c;
    do { q->nrow = 0; total = goods(q, 2, 10); c = total % 100; } while (!c || c > 80 || total > 1900);
    given = note_above(total) + c;
    change_of(q, total, given);
    q->kind = Q_EXTRA;
    FMT(q->ask[1], "Ecco %d euro e %d centesimi. Quanto mi dai?", given / 100, c);
    rowof(q, "Il cliente ti dà", eur(given), "", -1, 1);
    FMT(q->hint, "Guarda i %d centesimi in più: sono gli stessi del conto!\nTogli i centesimi da tutti e due i numeri.\nRestano solo euro interi.", c);
    why(q, str("Senza i %d centesimi: %d euro meno %d euro.", c, given / 100, total / 100), str("Il resto è %s, senza monetine.", euros(q->ans)));
}
static void bancarella(Q *q, int l, int i)
{
    switch (l * 10 + i) {
    case 0: case 3: q_pay(q, 10); break;
    case 1: q_sum(q, 2, 50); break;
    case 2: case 4: q_change(q, 1, 50, 0); break;
    case 10: q_sum(q, 2, 10); break;
    case 11: case 13: q_change(q, 2, 5, 0); break;
    case 12: q_times(q, 10); break;
    case 14: q_change(q, 1, 5, 0); break;
    case 20: q_change(q, 2, 5, 1); break;
    case 21: case 23: q_kilo(q, 0); break;
    case 22: q_sum(q, 3, 5); break;
    case 24: q_change(q, 2, 1, 0); break;
    case 30: case 33: q_discount(q); break;
    case 31: q_offer(q); break;
    case 32: q_extra(q); break;
    default: if (rnd(0, 1)) q_kilo(q, 1); else q_change(q, 3, 1, 1);
    }
}

/* ---------------------------------------------------------------- Stazione */
static void board(Q *q, int to, int t)          /* three trains, ours lit */
{
    int me = rnd(0, 2), used = to;
    FMT(q->title, "PARTENZE");
    for (int i = 0; i < 3; i++) {
        int c = to;
        if (i != me) { do c = rnd(0, 5); while (c == to || c == used); used = c; }
        rowof(q, CITY[c], hm(t + (i - me) * 15), "", -1, i == me);
    }
}
static void jumps(Q *q, int a, int d, int back) /* first the whole hours, then to the next full hour, then the rest */
{
    int t = a, n = 0, s = back ? -1 : 1, h = d / 60 * 60, m = d % 60;
    q->mark[n++] = t;
    if (h) q->mark[n++] = t += s * h;
    int left = back ? t % 60 : (60 - t % 60) % 60;
    if (m && left && m > left) { q->mark[n++] = t += s * left; m -= left; }
    if (m) q->mark[n++] = t + s * m;
    q->nmark = n; q->back = back;
}
static void q_read(Q *q, int step)
{
    int t = rnd(1, 11) * 60 + rnd(0, 60 / step - 1) * step, m = t % 60, w1, w2;
    q->kind = Q_READ; q->wid = W_PICK; q->panel = P_CLOCK; q->panel_t = t;
    ask(q, "Il mio orologio ha le lancette.", "Che ore sono?");
    w1 = m && m / 5 != t / 60 ? (m >= 5 ? m / 5 : 12) * 60 + t / 60 * 5 % 60 : t + 60;              /* the hands taken for each other */
    w2 = m > 30 ? t + 60 : m ? t - 60 : t + 30;
    while (w2 % 720 == t % 720 || w2 % 720 == w1 % 720 || w2 < 60) w2 += 30;
    if (w1 % 720 == t % 720) w1 = t + 90;
    option(q, hm(t), 0); option(q, hm(w1 >= 780 ? w1 - 720 : w1), 0); option(q, hm(w2 >= 780 ? w2 - 720 : w2), 0);
    mix_options(q);
    FMT(q->hint, "La lancetta corta dice le ore: guarda il numero che ha già passato.\nQuella lunga e rossa dice i minuti: da un numero all’altro sono 5 minuti.");
    why(q, str("La lancetta corta ha passato %s%d,", t / 60 == 1 || t / 60 == 8 || t / 60 == 11 ? "l’" : "il ", t / 60), m ? str("quella lunga segna %d minuti: %s.", m, hm(t)) : str("quella lunga è sul 12: %s in punto.", hm(t)));
}
static void q_set(Q *q, int step)
{
    int t = rnd(1, 11) * 60 + rnd(0, 60 / step - 1) * step, m = t % 60;
    q->kind = Q_SET; q->wid = W_CLOCK; q->ans = t; q->start = 720; q->unit1 = 5;
    ask(q, str("Il treno passa quando %s %s.", is_one(t) ? "è" : "sono", spoken(t)), "Mi metti le lancette al posto giusto?");
    FMT(q->btn, "Ecco l’ora");
    if (m > 30) FMT(q->hint, "«Meno» vuol dire che mancano minuti all’ora dopo.\nConta all’indietro dal 12: da un numero all’altro sono 5 minuti.\nUn quarto sono 15 minuti.");
    else FMT(q->hint, "La lancetta corta va sull’ora.\nQuella lunga e rossa va sui minuti: parti dal 12, ogni numero sono 5 minuti.\nMezza è 30, un quarto è 15.");
    why(q, str("%s %s:", is_one(t) ? "È" : "Sono", spoken(t)), str("sull’orologio digitale si scrive %s.", hm(t)));
}
static void q_24(Q *q)
{
    int t = rnd(13, 22) * 60 + rnd(0, 11) * 5;
    q->kind = Q_24; q->wid = W_CLOCK; q->ans = t; q->start = 720; q->unit1 = 5;
    ask(q, str("Sul cartello c’è scritto %s.", hm(t)), "Come sono le lancette a quell’ora?");
    FMT(q->btn, "Ecco l’ora");
    FMT(q->hint, "Dopo mezzogiorno il cartello continua a contare: 13, 14, 15…\nPer trovare l’ora sull’orologio togli 12.");
    why(q, str("%d meno 12 fa %d.", t / 60, t / 60 - 12), is_one(t) ? str("Alle %s è %s.", hm(t), spoken(t)) : str("Le %s sono %s.", hm(t), spoken(t)));
}
static void arrive(Q *q, int t, int d)
{
    q->kind = Q_ARRIVE; q->wid = W_CLOCK; q->ans = t + d; q->start = t;
    FMT(q->btn, "Arriva!");
    jumps(q, t, d, 0);
    FMT(q->hint, "Fai un salto alla volta, come nel disegno.\nPrima le ore intere, poi i minuti fino all’ora piena, poi quelli che restano.");
    if (q->nmark > 2) why(q, str("Dalle %s, un salto dopo l’altro:", hm(t)), str("%s, poi %s.", q->nmark > 3 ? str("%s, %s", hm(q->mark[1]), hm(q->mark[2])) : hm(q->mark[1]), hm(q->ans)));
    else why(q, str("Dalle %s, dopo %s,", hm(t), lasts(d)), str("sono le %s.", hm(q->ans)));
}
static void q_arrive(Q *q, int l)
{
    int c = rnd(0, 5), t, d;
    if (!l) { t = rnd(8, 11) * 60 + rnd(0, 1) * 30; d = rnd(1, 4) * 30; }
    else if (l == 1) { t = rnd(8, 11) * 60 + rnd(1, 11) * 5; d = rnd(3, 22) * 5; }
    else { t = rnd(9, 19) * 60 + rnd(1, 11) * 5; d = rnd(14, 38) * 5; }
    arrive(q, t, d); q->unit1 = 5; q->panel = P_BOARD; board(q, c, t);
    ask(q, str("Il treno per %s parte alle %s.", CITY[c], hm(t)), str("Viaggia %s. Quando arriva?", lasts(d)));
}
static void leave(Q *q, int a, int d)
{
    q->kind = Q_LEAVE; q->wid = W_CLOCK; q->ans = a - d; q->start = a;
    FMT(q->btn, "Parte!");
    jumps(q, a, d, 1);
    FMT(q->hint, "Torna indietro nel tempo, un salto alla volta.\nTogli prima le ore intere, poi i minuti fino all’ora piena, poi quelli che restano.");
    why(q, str("Dalle %s, indietro di %s:", hm(a), lasts(d)), str("sono le %s.", hm(q->ans)));
}
static void q_leave(Q *q, int l)
{
    int c = rnd(0, 5), step = l > 2 ? 1 : 5, a = rnd(11, 20) * 60 + rnd(1, 60 / step - 1) * step, d = rnd(60 / step, 170 / step) * step;
    leave(q, a, d); q->unit1 = step;
    ask(q, str("Il treno da %s è arrivato alle %s,", CITY[c], hm(a)), str("dopo un viaggio di %s. Quando è partito?", lasts(d)));
}
static void duration(Q *q, int t, int d)
{
    q->kind = Q_LASTS; q->wid = W_PAD; q->unit = U_MIN; q->ans = d; q->panel = P_TABLE;
    int up = (t + 59) / 60 * 60, down = (t + d) / 60 * 60;
    if (up <= down && up > t) FMT(q->hint, "Conta fino all’ora piena: dalle %s alle %s.\nPoi le ore intere: ognuna vale 60 minuti.\nPoi gli ultimi minuti. Somma tutto.", hm(t), hm(up));
    else FMT(q->hint, "Conta i minuti da un’ora all’altra.\nUn’ora intera vale 60 minuti.");
    if (up <= down && up > t) why(q, str("%d minuti fino alle %s, poi %d fino alle %s.", up - t, hm(up), t + d - up, hm(t + d)), str("In tutto %d minuti%s.", d, d > 60 ? str(": %s", lasts(d)) : ""));
    else why(q, str("Dalle %s alle %s", hm(t), hm(t + d)), str("passano %d minuti.", d));
}
static void q_lasts(Q *q, int l)
{
    int c = rnd(0, 5), step = l > 2 ? 1 : 5, t = rnd(9, 18) * 60 + rnd(1, 60 / step - 1) * step, d = rnd(35 / step, 150 / step) * step;
    duration(q, t, d);
    ask(q, str("Il treno parte alle %s e arriva a %s alle %s.", hm(t), CITY[c], hm(t + d)), "Quanti minuti dura il viaggio?");
    FMT(q->title, "Il viaggio");
    rowof(q, "Partenza", hm(t), "", -1, 0); rowof(q, str("Arrivo a %s", CITY[c]), hm(t + d), "", -1, 0); rowof(q, "1 ora", "60 min", "", -1, 0);
}
static void q_late(Q *q)
{
    int c = rnd(0, 5), t = rnd(9, 18) * 60 + rnd(1, 58), d = rnd(40, 130), late = rnd(2, 9) * 5;
    arrive(q, t, d + late);
    q->kind = Q_LATE; q->unit1 = 1; q->panel = P_BOARD; board(q, c, t);
    ask(q, str("Il treno delle %s per %s ha %d minuti di ritardo.", hm(t), CITY[c], late), str("Viaggia %s. Quando arriva?", lasts(d)));
    FMT(q->hint, "Somma il ritardo e il viaggio: tutto insieme sono %s.\nPoi fai un salto alla volta, come nel disegno.", lasts(d + late));
}
static void q_connect(Q *q)
{
    static const char *N[4] = {"Regionale", "Veloce", "Espresso", "Diretto"};
    int a = rnd(9, 17) * 60 + rnd(2, 9) * 5, ch = rnd(2, 4) * 5, c = rnd(0, 5), dep[4], arr[4], o[4] = {0, 1, 2, 3};
    dep[0] = a + ch - 5; arr[0] = dep[0] + rnd(8, 10) * 5;                       /* too early to catch */
    dep[1] = a + ch + rnd(0, 1) * 5; arr[1] = dep[1] + rnd(23, 26) * 5;         /* leaves first, but slow */
    dep[2] = dep[1] + rnd(3, 5) * 5; arr[2] = dep[2] + rnd(11, 14) * 5;         /* the right one */
    dep[3] = dep[2] + rnd(3, 5) * 5; arr[3] = SDL_max(arr[2] + 10, dep[3] + rnd(11, 14) * 5);
    for (int i = 3; i > 0; i--) { int j = rnd(0, i), x = o[i]; o[i] = o[j]; o[j] = x; }
    q->kind = Q_CONNECT; q->wid = W_PICK; q->panel = P_TABLE;
    ask(q, str("Arrivo alle %s e mi servono %d minuti per cambiare treno.", hm(a), ch), str("Quale prendo per arrivare prima a %s?", CITY[c]));
    FMT(q->title, "Per %s", CITY[c]); FMT(q->hb, "parte"); FMT(q->hc, "arriva");
    for (int i = 0; i < 4; i++) { rowof(q, N[i], hm(dep[o[i]]), hm(arr[o[i]]), -1, 0); option(q, N[i], 0); if (o[i] == 2) q->ans = i; }
    FMT(q->hint, "A che ora sei pronto? Somma i minuti del cambio.\nScarta i treni che partono prima.\nTra gli altri, guarda chi arriva per primo.");
    why(q, str("Sei pronto alle %s: chi parte prima è perso.", hm(a + ch)), str("Tra gli altri, %s arriva per primo, alle %s.", N[q->ans], hm(arr[2])));
}
static void stazione(Q *q, int l, int i)
{
    switch (l * 10 + i) {
    case 0: q_read(q, 30); break;
    case 1: q_set(q, 30); break;
    case 2: q_arrive(q, 0); break;
    case 3: q_read(q, 15); break;
    case 4: q_set(q, 15); break;
    case 10: q_read(q, 5); break;
    case 11: case 14: q_arrive(q, 1); break;
    case 12: q_set(q, 5); break;
    case 13: q_24(q); break;
    case 20: case 23: q_lasts(q, 2); break;
    case 21: case 24: q_arrive(q, 2); break;
    case 22: q_leave(q, 2); break;
    case 30: case 33: q_connect(q); break;
    case 31: q_late(q); break;
    case 32: q_leave(q, 3); break;
    default: q_lasts(q, 3);
    }
}

/* ---------------------------------------------------------------- Cucina */
static void q_pour(Q *q, int l)
{
    static const struct { int ml; const char *s, *w; } P[4] = {{500, "mezzo litro", "1000 diviso 2"}, {250, "un quarto di litro", "1000 diviso 4"}, {200, "un quinto di litro", "1000 diviso 5"}, {100, "un decimo di litro", "1000 diviso 10"}};
    int i = rnd(0, 3);
    q->kind = Q_POUR; q->wid = W_JUG; q->unit = U_ML; q->unit1 = 50;
    FMT(q->title, "Versa il latte"); FMT(q->btn, "Pronto");
    if (!l) {
        q->ans = rnd(2, 9) * 50;
        ask(q, str("Mi servono %d millilitri di latte.", q->ans), "Li versi nella brocca?");
        FMT(q->hint, "Guarda i segni sulla brocca: da uno all’altro sono 100 ml.\nA metà tra due segni sono 50 ml in più.");
        why(q, str("%d millilitri:", q->ans), q->ans % 100 ? "a metà tra due segni della brocca." : "proprio su un segno della brocca.");
    } else {
        q->ans = P[i].ml;
        ask(q, str("Mi serve %s di latte.", P[i].s), "Quanti millilitri sono? Versali!");
        FMT(q->hint, "Un litro sono 1000 millilitri.\nMezzo litro è 1000 diviso 2, un quarto è 1000 diviso 4…");
        why(q, "Un litro sono 1000 millilitri.", str("%s fa %d.", P[i].w, P[i].ml));
    }
}
static void q_weigh(Q *q, int l)
{
    static const struct { int g; const char *s; } E[6] = {{100, "un etto"}, {150, "un etto e mezzo"}, {200, "due etti"}, {500, "mezzo chilo"}, {250, "un quarto di chilo"}, {300, "tre etti"}};
    int i = rnd(0, 5);
    q->kind = Q_WEIGH; q->wid = W_SCALE; q->unit = U_G; q->unit1 = 50;
    FMT(q->title, "Pesa la farina"); FMT(q->btn, "Pronto");
    if (!l) {
        q->ans = rnd(3, 13) * 50;
        ask(q, str("Per l’impasto servono %d grammi di farina.", q->ans), "Me li pesi?");
        FMT(q->hint, "Aggiungi prima 100 grammi alla volta, senza superare il peso.\nSe serve, finisci con 50.");
        why(q, str("%d grammi:", q->ans), str("%d volte 100%s.", q->ans / 100, q->ans % 100 ? " più 50" : ""));
    } else {
        q->ans = E[i].g;
        ask(q, str("Per l’impasto serve %s di farina.", E[i].s), "Quanti grammi sono? Pesali!");
        if (i == 2 || i == 5) FMT(q->ask[0], "Per l’impasto servono %s di farina.", E[i].s);
        FMT(q->hint, "Un etto sono 100 grammi.\nUn chilo sono 1000 grammi: mezzo chilo è la metà, un quarto è la metà della metà.");
        why(q, i == 3 || i == 4 ? "Un chilo sono 1000 grammi." : "Un etto sono 100 grammi.", str("Quindi %s: %d grammi.", E[i].s, E[i].g));
    }
}
static int gcd(int a, int b) { while (b) { int c = a % b; a = b; b = c; } return a; }
static const char *people(int n) { return n == 1 ? "1 persona" : str("%d persone", n); }
static void q_recipe(Q *q, int l)
{
    static const char *N[4] = {"Pancake", "Crêpes", "Frittelle", "Torta"}, *OF[4] = {"dei pancake", "delle crêpes", "delle frittelle", "della torta"};
    static const int F[4][2] = {{4, 8}, {2, 4}, {4, 2}, {2, 6}}, M[4][2] = {{2, 8}, {4, 2}, {3, 6}, {2, 6}}, D[5][2] = {{4, 6}, {6, 4}, {4, 10}, {6, 8}, {6, 9}}, E[5][2] = {{4, 5}, {5, 3}, {4, 7}, {3, 5}, {5, 8}};
    int r = rnd(0, 3), j = rnd(0, l < 2 ? 3 : 4), n = l == 0 ? F[j][0] : l == 1 ? M[j][0] : l == 2 ? D[j][0] : E[j][0], m = l == 0 ? F[j][1] : l == 1 ? M[j][1] : l == 2 ? D[j][1] : E[j][1];
    int u = gcd(n, m), a = n / u, b = m / u, big = SDL_max(a, b), what = rnd(0, l ? 2 : 1), v[3];
    int fs = big >= 4 ? 10 : 50, x;
    v[0] = (fs == 10 ? rnd(6, 12) * 10 : rnd(1, big > 2 ? 4 : 6) * 50);         /* for u people */
    v[1] = rnd(1, SDL_max(1, 500 / 50 / big)) * 50; v[2] = rnd(1, 2);
    x = v[what];
    q->kind = Q_RECIPE; q->panel = P_TABLE; q->ans = x * b;
    q->wid = what == 0 ? W_SCALE : what == 1 ? W_JUG : W_PAD; q->unit = what == 0 ? U_G : what == 1 ? U_ML : U_N; q->unit1 = what ? 50 : fs;
    static const char *UN[3] = {"%d g", "%d ml", "%d"}, *IN[3] = {"Farina", "Latte", "Uova"}, *DO[3] = {"Pesa la farina", "Versa il latte", "Quante uova?"};
    FMT(q->btn, "Pronto"); FMT(q->title, "%s", N[r]); FMT(q->hb, "per %d", n); FMT(q->hc, "per %d", m); FMT(q->tray, "%s", DO[what]);
    for (int i = 0; i < 3; i++) rowof(q, IN[i], str(UN[i], v[i] * a), i == (what ? 0 : 1) && l < 3 ? str(UN[i], v[i] * b) : "?", -1, i == what);
    ask(q, str("La ricetta %s è per %d persone,", OF[r], n), str("ma stasera siamo in %d. %s", m, what == 0 ? "Quanta farina serve?" : what == 1 ? "Quanto latte serve?" : "Quante uova servono?"));
    if (!(m % n)) { FMT(q->hint, "%d persone sono %d volte %d.\nAnche gli ingredienti diventano %d volte tanto.", m, m / n, n, m / n); why(q, str("%d persone sono %d volte %d.", m, m / n, n), str("%d volte %s fa %s.", m / n, str(UN[what], x * a), str(UN[what], q->ans))); }
    else if (b == 1) { FMT(q->hint, "%d persone sono %s di %d.\nAnche gli ingredienti: dividi per %d.", m, a == 2 ? "la metà" : "una parte", n, a); why(q, str("%d persone sono %d diviso %d.", m, n, a), str("%s diviso %d fa %s.", str(UN[what], x * a), a, str(UN[what], q->ans))); }
    else {
        FMT(q->hint, "Passa da un numero più piccolo.\nPer %s: dividi per %d.\nPoi %d persone sono %d volte %d: moltiplica.", people(u), a, m, b, u);
        why(q, str("Per %s: %s.", people(u), str(UN[what], x)), str("%d volte %s fa %s.", b, str(UN[what], x), str(UN[what], q->ans)));
    }
}
static void q_left(Q *q, int l)
{
    int kg = l ? rnd(1, 2) : 1, use = l == 0 ? rnd(2, 8) * 100 : l == 1 ? rnd(3, 17) * 50 : rnd(13, 86) * 10;
    q->kind = Q_LEFT; q->wid = W_PAD; q->unit = U_G; q->panel = P_TABLE; q->ans = kg * 1000 - use;
    ask(q, str("Nel sacco %s %d kg di farina. Ne uso %d grammi.", kg > 1 ? "ci sono" : "c’è", kg, use), "Quanti grammi restano?");
    FMT(q->title, "La farina"); rowof(q, "Nel sacco", str("%d kg", kg), "", -1, 0); rowof(q, "Uso", str("%d g", use), "", -1, 0); rowof(q, "Resta", "?", "", -1, 1);
    FMT(q->hint, "Prima metti tutto in grammi: 1 kg sono 1000 grammi.\nPoi togli quelli che usi.");
    why(q, str("%d kg %s %d grammi.", kg, kg > 1 ? "sono" : "è", kg * 1000), str("%d meno %d fa %d.", kg * 1000, use, q->ans));
}
static void q_people(Q *q)
{
    static const char *W_[3] = {"riso", "pasta", "farina"}, *D_[3] = {"di riso", "di pasta", "di farina"};
    int i = rnd(0, 2), one = rnd(4, 9) * 10, n = rnd(2, 5), m;
    do m = rnd(6, 12); while (m % n == 0);
    q->kind = Q_PEOPLE; q->wid = W_PAD; q->unit = U_N; q->panel = P_TABLE; q->ans = m;
    ask(q, str("Per %d persone servono %d g %s. Io ne ho %d g.", n, n * one, D_[i], m * one), "Per quante persone bastano?");
    FMT(q->title, "%c%s", W_[i][0] - 32, W_[i] + 1); FMT(q->hb, "persone"); FMT(q->hc, "grammi");
    rowof(q, "La ricetta", str("%d", n), str("%d", n * one), -1, 0); rowof(q, "Io ne ho", "?", str("%d", m * one), -1, 1);
    FMT(q->hint, "Quanti grammi per una persona sola?\nDividi quelli della ricetta per %d.\nPoi guarda quante volte ci stanno in quelli che ho.", n);
    why(q, str("Per una persona: %d diviso %d fa %d g.", n * one, n, one), str("%d diviso %d fa %d persone.", m * one, one, m));
}
static void q_glasses(Q *q, int l)
{
    static const int G[4] = {100, 200, 250, 125};
    int g = G[rnd(0, l > 2 ? 3 : 2)], n;
    do n = rnd(4, 12) * 500 / 2; while (n % g || n / g < 3 || n / g > 20 || n % 500);
    q->kind = Q_GLASSES; q->wid = W_PAD; q->unit = U_N; q->panel = P_TABLE; q->ans = n / g;
    const char *lit = n == 1000 ? "1 litro" : n == 1500 ? "un litro e mezzo" : n % 1000 ? str("%d litri e mezzo", n / 1000) : str("%d litri", n / 1000);
    ask(q, str("Ho preparato %s di succo.", lit), str("Quanti bicchieri da %d ml riempio?", g));
    FMT(q->title, "Il succo"); rowof(q, "In tutto", n % 1000 ? str("%d,5 l", n / 1000) : str("%d l", n / 1000), "", -1, 0); rowof(q, "Un bicchiere", str("%d ml", g), "", -1, 0); rowof(q, "Bicchieri", "?", "", -1, 1);
    FMT(q->hint, "Un litro sono 1000 millilitri: metti tutto in millilitri.\nQuanti bicchieri fanno un litro?");
    why(q, str("%s: %d millilitri.", lit, n), str("%d diviso %d fa %d.", n, g, q->ans));
}
static void cucina(Q *q, int l, int i)
{
    switch (l * 10 + i) {
    case 0: case 10: q_pour(q, l); break;
    case 1: case 12: q_weigh(q, l); break;
    case 3: case 14: q_left(q, l); break;
    case 21: q_glasses(q, 2); break;
    case 23: q_left(q, 2); break;
    case 31: case 34: q_people(q); break;
    case 33: q_glasses(q, 3); break;
    default: q_recipe(q, l);
    }
}

/* ---------------------------------------------------------------- Giornale */
static const char *SOLD[5] = {"gelati", "giornali", "biglietti", "panini", "palloncini"};
static int chart(Q *q, int l)                   /* five different days; gives what is sold */
{
    static const int TOP[4] = {10, 20, 40, 100}, LINE[4] = {2, 5, 10, 20}, U[4] = {1, 1, 5, 10};
    int w = rnd(0, 4);
    q->panel = P_CHART; q->nbar = 5; q->top = TOP[l]; q->line = LINE[l]; q->unit1 = U[l]; q->blank = -1; q->btn[0] = 0;
    FMT(q->btn, "Stampa!");
    FMT(q->title, "%c%s venduti questa settimana", SOLD[w][0] - 32, SOLD[w] + 1);
    for (int i = 0; i < 5; i++) {
        int again;
        FMT(q->lab[i], "%s", DAYS[i]);
        do { again = 0; q->v[i] = rnd(TOP[l] / U[l] / 5, TOP[l] / U[l]) * U[l]; for (int j = 0; j < i; j++) again |= q->v[i] == q->v[j]; } while (again);
    }
    return w;
}
static void q_bar(Q *q, int l)
{
    int w = chart(q, l), d = rnd(0, 4);
    q->kind = Q_BAR; q->wid = W_PAD; q->unit = U_N; q->ans = q->v[d]; q->lit = 1 << d;
    ask(q, "Aiutami a scrivere l’articolo.", str("Quanti %s abbiamo venduto %s?", SOLD[w], DAY[d]));
    FMT(q->hint, "Trova la colonna del giorno, in basso.\nVai fino in cima alla colonna, poi a sinistra fino ai numeri.");
    why(q, str("La colonna di %s arriva a %d.", DAY[d], q->ans), str("%d %s.", q->ans, SOLD[w]));
}
static void q_most(Q *q, int l)
{
    int w = chart(q, l), least = rnd(0, 1), b = 0;
    for (int i = 1; i < 5; i++) if (least ? q->v[i] < q->v[b] : q->v[i] > q->v[b]) b = i;
    q->kind = Q_MOST; q->wid = W_PICK;
    ask(q, "Mi serve un titolo per la prima pagina.", str("In quale giorno abbiamo venduto %s %s?", least ? "meno" : "più", SOLD[w]));
    int o[4], n = 0, out;
    do out = rnd(0, 4); while (out == b);        /* four of the five days */
    for (int i = 0; i < 5; i++) if (i != out) o[n++] = i;
    for (int i = 0; i < 4; i++) { option(q, str("%c%s", DAY[o[i]][0] - 32, DAY[o[i]] + 1), 0); if (o[i] == b) q->ans = i; }
    FMT(q->hint, "Guarda le cime delle colonne.\nCerca la colonna più %s, poi leggi il giorno sotto.", least ? "bassa" : "alta");
    why(q, str("La colonna più %s è quella di %s:", least ? "bassa" : "alta", DAY[b]), str("%d %s.", q->v[b], SOLD[w]));
}
static void q_draw(Q *q, int l)
{
    int w = chart(q, l);
    q->kind = Q_DRAW; q->wid = W_BARS;
    ask(q, "Il grafico di domani lo disegni tu!", "Alza ogni colonna fino al numero della tabella.");
    FMT(q->title, "%c%s venduti", SOLD[w][0] - 32, SOLD[w] + 1);
    FMT(q->hint, "Clicca o trascina la cima di ogni colonna.\nCerca il numero a sinistra: ogni riga sottile vale %d.", q->unit1);
    why(q, "Il grafico è pronto per la stampa.", "Adesso si vede subito il giorno migliore.");
}
static void q_diff(Q *q, int l)
{
    int w = chart(q, l), a, b;
    do { a = rnd(0, 4); b = rnd(0, 4); } while (q->v[a] <= q->v[b]);
    q->kind = Q_DIFF; q->wid = W_PAD; q->unit = U_N; q->ans = q->v[a] - q->v[b]; q->lit = 1 << a | 1 << b;
    ask(q, str("Quanti %s in più abbiamo venduto", SOLD[w]), str("%s rispetto a %s?", DAY[a], DAY[b]));
    FMT(q->hint, "Leggi le due colonne colorate.\nPoi togli il numero più piccolo da quello più grande.");
    why(q, str("%c%s %d, %s %d.", DAY[a][0] - 32, DAY[a] + 1, q->v[a], DAY[b], q->v[b]), str("%d meno %d fa %d.", q->v[a], q->v[b], q->ans));
}
static void total_of(Q *q, int w, int from, int to)
{
    const char *s = "";
    q->kind = Q_TOTAL; q->wid = W_PAD; q->unit = U_N; q->ans = 0; q->lit = 0;
    for (int i = from; i <= to; i++) { q->ans += q->v[i]; q->lit |= 1 << i; s = str(i == from ? "%s%d" : "%s + %d", s, q->v[i]); }
    ask(q, str("Quanti %s abbiamo venduto in tutto", SOLD[w]), str("da %s a %s?", DAY[from], DAY[to]));
    FMT(q->hint, "Leggi le colonne colorate, una alla volta.\nSomma prima due numeri che stanno bene insieme, poi gli altri.");
    why(q, str("%s", s), str("fa %d.", q->ans));
}
static void q_total(Q *q, int l) { int w = chart(q, l), f = rnd(0, 2); if (l > 1) total_of(q, w, 0, 4); else total_of(q, w, f, f + 2); }
static void q_mean(Q *q, int l)
{
    int w, s, from = l > 2 ? 0 : rnd(0, 2), n = l > 2 ? 5 : 3;
    do { w = chart(q, l); s = 0; q->lit = 0; for (int i = from; i < from + n; i++) { s += q->v[i]; q->lit |= 1 << i; } } while (s % n);
    q->kind = Q_MEAN; q->wid = W_PAD; q->unit = U_N; q->ans = s / n;
    ask(q, str("Da %s a %s, quanti %s", DAY[from], DAY[from + n - 1], SOLD[w]), "abbiamo venduto in media ogni giorno?");
    FMT(q->hint, "La media: quanti sarebbero se ogni giorno fosse uguale.\nSomma i %d giorni, poi dividi per %d.", n, n);
    why(q, str("In %d giorni sono %d.", n, s), str("%d diviso %d fa %d.", s, n, q->ans));
}
static void q_missing(Q *q)
{
    int w, s, b = rnd(0, 4);
    do { w = chart(q, 3); s = 0; for (int i = 0; i < 5; i++) s += q->v[i]; } while (s % 5);
    q->kind = Q_MISSING; q->wid = W_PAD; q->unit = U_N; q->ans = q->v[b]; q->blank = b;
    ask(q, str("In cinque giorni la media è %d %s al giorno.", s / 5, SOLD[w]), str("Ma %s si è cancellato! Quanti erano?", DAY[b]));
    FMT(q->hint, "Se la media è %d, in 5 giorni il totale è 5 volte %d.\nSomma i quattro giorni che vedi.\nQuanto manca al totale?", s / 5, s / 5);
    why(q, str("5 volte %d fa %d. Gli altri quattro fanno %d.", s / 5, s, s - q->ans), str("%d meno %d fa %d.", s, s - q->ans, q->ans));
}
static void q_grow(Q *q)
{
    int w, b, ok;
    do { w = chart(q, 3); b = 0; ok = 1; for (int i = 1; i < 4; i++) if (q->v[i + 1] - q->v[i] > q->v[b + 1] - q->v[b]) b = i;
         for (int i = 0; i < 4; i++) if (i != b && q->v[i + 1] - q->v[i] == q->v[b + 1] - q->v[b]) ok = 0; } while (!ok || q->v[b + 1] <= q->v[b]);
    q->kind = Q_GROW; q->wid = W_PICK; q->ans = b;
    ask(q, str("Tra quali due giorni le vendite di %s", SOLD[w]), "sono cresciute di più?");
    for (int i = 0; i < 4; i++) option(q, str("%s – %s", DAYS[i], DAYS[i + 1]), 0);
    FMT(q->hint, "Guarda ogni colonna e quella dopo.\nCerca il gradino in salita più alto: non conta la colonna più alta, conta il salto.");
    why(q, str("Da %s a %s: da %d a %d.", DAY[b], DAY[b + 1], q->v[b], q->v[b + 1]), str("Sono %d in più, il salto più grande.", q->v[b + 1] - q->v[b]));
}
static void giornale(Q *q, int l, int i)
{
    switch (l * 10 + i) {
    case 0: case 3: q_bar(q, 0); break;
    case 1: q_most(q, 0); break;
    case 4: case 10: case 13: q_diff(q, l); break;
    case 12: case 24: q_total(q, l); break;
    case 20: case 23: case 32: q_mean(q, l); break;
    case 22: q_diff(q, 2); break;
    case 30: case 33: q_missing(q); break;
    case 31: q_grow(q); break;
    default: q_draw(q, l);
    }
}

/* ---------------------------------------------------------------- Luna park */
static void q_certain(Q *q, int l)
{
    int what = rnd(0, 2), c = rnd(0, 3), d = (c + rnd(1, 3)) % 4;            /* 0 certain, 1 possible, 2 impossible */
    static const char *O[3] = {"Certo", "Possibile", "Impossibile"};
    q->kind = Q_CERTAIN; q->wid = W_PICK; q->panel = P_BAG;
    int no = l && !what && rnd(0, 1);           /* "that it is NOT blue": certain when there is none */
    if (what == 0) { if (no) { q->bag[d] = rnd(3, 6); q->bag[(d + 1) % 4 == c ? (d + 2) % 4 : (d + 1) % 4] = rnd(2, 4); } else q->bag[c] = rnd(5, 9); }
    else if (what == 1) { q->bag[c] = l ? rnd(1, 2) : rnd(3, 5); q->bag[d] = rnd(4, 8); }
    else { q->bag[d] = rnd(4, 7); if (l) q->bag[(d + 1) % 4 == c ? (d + 2) % 4 : (d + 1) % 4] = rnd(2, 4); }
    ask(q, "Pesco una pallina dal barattolo senza guardare.", str("Che %s %s è…", no ? "non sia" : "esca", BALL[c]));
    for (int i = 0; i < 3; i++) option(q, O[i], 0);
    q->ans = what;
    FMT(q->hint, "Certo: succede di sicuro.\nImpossibile: non può succedere mai.\nPossibile: può succedere, ma non si sa.\nGuarda che palline ci sono.");
    why(q, what == 1 ? str("Di palline %s ce n%s %d,", c == 0 ? "gialle" : c == 3 ? "rosse" : BALL[c], q->bag[c] == 1 ? "’è" : "e sono", q->bag[c]) : what == 0 && !no ? "Le palline sono tutte di quel colore:" : "Di quel colore non c’è nessuna pallina:",
        what == 0 ? "succede di sicuro." : what == 1 ? "ma ce ne sono anche altre: è possibile." : "non può uscire.");
}
static void q_likely(Q *q)
{
    int a = rnd(5, 7), b = rnd(2, 4), c = rnd(1, 4), x = rnd(0, 3), y = (x + 1) % 4, z = (x + 2) % 4;
    q->kind = Q_LIKELY; q->wid = W_PICK; q->panel = P_BAG;
    q->bag[x] = a; q->bag[y] = b; q->bag[z] = c;
    ask(q, "Pesco una pallina dal barattolo senza guardare.", "Quale colore è più probabile?");
    option(q, str("%c%s", COLOUR[x][0] - 32, COLOUR[x] + 1), BAGCOL[x]); option(q, str("%c%s", COLOUR[y][0] - 32, COLOUR[y] + 1), BAGCOL[y]); option(q, str("%c%s", COLOUR[z][0] - 32, COLOUR[z] + 1), BAGCOL[z]);
    mix_options(q);
    FMT(q->hint, "Conta le palline di ogni colore.\nPiù sono, più è facile pescarne una.\nMa non è sicuro!");
    why(q, str("Ci sono %d palline di quel colore,", a), str("contro %d e %d degli altri due.", b, c));
}
static void fill_wheel(Q *q, int w, int n, int good, int win)
{
    q->nw[w] = n;
    for (int i = 0; i < n; i++) q->wheel[w][i] = (Uint8)win;
    for (int bad = n - good, turn = rnd(0, 1); bad > 0; ) {                     /* spread, and never the winning colour */
        int i = rnd(0, n - 1);
        if (q->wheel[w][i] == win) { q->wheel[w][i] = (Uint8)((win + 1 + turn) % 3); turn ^= 1; bad--; }
    }
}
static int wins(const Q *q, int w) { int n = 0; for (int i = 0; i < q->nw[w]; i++) n += q->wheel[w][i] == q->win; return n; }
static void q_wheels(Q *q, int l)
{
    int na, nb, a, b, c = rnd(0, 2);
    static const int N[6] = {4, 6, 8, 10, 12, 5};
    for (;;) {
        if (!l) { na = nb = N[rnd(1, 3)]; } else { na = N[rnd(0, l > 2 ? 5 : l > 1 ? 4 : 2)]; nb = N[rnd(0, l > 2 ? 5 : l > 1 ? 4 : 2)]; if (na == nb) continue; }
        a = rnd(1, na - 1); b = rnd(1, nb - 1);
        int x = a * nb, y = b * na, m = na * nb;
        if (l < 2 && (x == y || abs(x - y) * 8 < m)) continue;
        if (l >= 1 && abs(x - y) * (l > 2 ? 5 : l > 1 ? 3 : 2) > m) continue;     /* nor too easy */
        if (l >= 2 && x != y && abs(x - y) * (l > 2 ? 20 : 12) < m) continue;
        if (l >= 2 && x != y && rnd(0, 3) == 0) { if (na * a % nb) continue; b = a * nb / na; if (a * nb != b * na || b < 1) continue; }        /* sometimes the same chance */
        break;
    }
    q->kind = Q_WHEELS; q->wid = W_WHEEL; q->win = c; q->even = l >= 2;
    fill_wheel(q, 0, na, a, c); fill_wheel(q, 1, nb, b, c);
    q->ans = a * nb > b * na ? 0 : a * nb < b * na ? 1 : 2;
    ask(q, str("Vinci se esce il %s.", COLOUR[c]), "Quale ruota ti conviene girare?");
    if (na == nb) FMT(q->hint, "Le ruote hanno gli stessi spicchi.\nConta quanti sono quelli del %s.", COLOUR[c]);
    else FMT(q->hint, "Non basta contare: gli spicchi non sono grandi uguali.\nQuanta parte della ruota è del colore che vince? Più di metà? Meno? Prova anche i 100 giri.");
    int m = na * nb / gcd(na, nb);
    const char *A = str("%d su %d", a, na), *B = str("%d su %d", b, nb);
    if (na == nb) why(q, str("Ruota A: %s. Ruota B: %s.", A, B), "Gli spicchi sono uguali: basta contarli.");
    else why(q, str("A: %s, cioè %d su %d.", A, a * m / na, m), str("B: %s, cioè %d su %d.%s", B, b * m / nb, m, q->ans == 2 ? " Sono uguali!" : ""));
}
static void q_expect(Q *q, int l)
{
    static const int N[5] = {4, 5, 10, 8, 2};
    int n = N[rnd(0, l > 2 ? 3 : 1)], g = rnd(1, n - 1), c = rnd(0, 3), d = (c + rnd(1, 3)) % 4, t;
    do t = rnd(2, 10) * 10; while (t % n);
    q->kind = Q_EXPECT; q->wid = W_PAD; q->unit = U_N; q->panel = P_BAG; q->ans = t / n * g; q->bag[c] = g; q->bag[d] = n - g;
    ask(q, str("Pesco una pallina e la rimetto nel barattolo, %d volte.", t), str("In media, quante volte esce %s?", BALL[c]));
    FMT(q->hint, "Le palline sono %d.\nIn %d pescate, in media, ognuna esce una volta.\nQuante volte %d ci sta in %d?", n, n, n, t);
    why(q, str("%d pallin%s su %d. In %d pescate ci sono %d volte %d.", g, g > 1 ? "e" : "a", n, t, t / n, n), str("%d per %d fa %d, più o meno: il caso cambia sempre.", g, t / n, q->ans));
}
static int ways(int s) { return s <= 7 ? s - 1 : 13 - s; }
static void q_dice(Q *q, int l)
{
    int a, b, c;
    do { a = rnd(5, 9); b = rnd(2, 12); c = rnd(2, 12); } while (b == c || ways(b) + (l > 2 ? 1 : 2) > ways(a) || ways(c) + (l > 2 ? 1 : 2) > ways(a));
    q->kind = Q_DICE; q->wid = W_PICK; q->panel = P_DICE;
    ask(q, "Lancio due dadi e sommo i punti.", "Quale somma è più probabile?");
    option(q, str("%d", a), 0); option(q, str("%d", b), 0); option(q, str("%d", c), 0); mix_options(q);
    FMT(q->hint, "Conta in quanti modi si può fare ogni somma.\nIl 12 si fa solo con 6 + 6.\nIl 4 con 1 + 3, 3 + 1 e 2 + 2.");
    #define ART(n) ((n) == 8 || (n) == 11 ? "l’" : "il ")
    why(q, str("In %d modi si fa %s%d.", ways(a), ART(a), a), str("%s%d in %d, %s%d in %d.", (b == 8 || b == 11) ? "L’" : "Il ", b, ways(b), ART(c), c, ways(c)));
}
static void q_chance(Q *q, int l)
{
    int n = l > 1 ? rnd(8, 12) : rnd(5, 9), g = rnd(2, n - 2), c = rnd(0, 3), d = (c + rnd(1, 3)) % 4;
    if (2 * g == n) g++;
    q->kind = Q_CHANCE; q->wid = W_PICK; q->panel = P_BAG; q->bag[c] = g; q->bag[d] = n - g;
    ask(q, "Pesco una pallina dal barattolo senza guardare.", str("Qual è la probabilità che esca %s?", BALL[c]));
    option(q, str("%d su %d", g, n), 0); option(q, str("%d su %d", g, n - g), 0); option(q, str("%d su %d", n - g, n), 0); mix_options(q);
    FMT(q->hint, "Il primo numero: quante palline vanno bene.\nIl secondo: quante sono in tutto, contando anche quelle che vanno bene.");
    why(q, str("Ne vanno bene %d,", g), str("e in tutto le palline sono %d: %d su %d.", n, g, n));
}
static void q_even(Q *q)
{
    int a = rnd(5, 9), b = rnd(1, a - 2), x = rnd(0, 3), y = (x + rnd(1, 3)) % 4;
    q->kind = Q_EVEN; q->wid = W_PAD; q->unit = U_N; q->panel = P_BAG; q->bag[x] = a; q->bag[y] = b; q->ans = a - b;
    ask(q, str("Voglio che %s e %s siano ugualmente probabili.", BALL[x], BALL[y]), str("Quante palline %s aggiungo?", y == 0 ? "gialle" : y == 3 ? "rosse" : BALL[y]));
    FMT(q->hint, "Due colori sono ugualmente probabili quando le palline sono tante uguali.\nContale: quante ne mancano?");
    why(q, str("Sono %d contro %d.", a, b), str("Ne servono altre %d per fare pari.", q->ans));
}
static void lunapark(Q *q, int l, int i)
{
    switch (l * 10 + i) {
    case 0: case 2: case 12: q_certain(q, l); break;
    case 1: case 4: q_likely(q); break;
    case 11: case 21: q_chance(q, l); break;
    case 14: q_even(q); break;
    case 22: case 32: q_expect(q, l); break;
    case 24: case 30: case 33: q_dice(q, l); break;
    default: q_wheels(q, l);
    }
}

/* ---------------------------------------------------------------- Il giro in città: one day, five steps that belong together */
static void story(Q q[NQ], int l)
{
    int t, d, n, p, w, step = l > 1 ? 5 : l ? 5 : 30;
    switch (rnd(0, 2)) {
    case 0:                                     /* the birthday party */
        t = rnd(15, 17) * 60 + (l ? rnd(0, 5) * 10 : rnd(0, 1) * 30); d = l == 0 ? 30 * rnd(1, 2) : l == 1 ? rnd(3, 11) * 5 : rnd(13, 23) * 5;
        leave(&q[0], t, d); q[0].unit1 = 5; FMT(q[0].btn, "Si parte!");
        ask(&q[0], str("Oggi c’è la festa di Leo! Comincia alle %s.", hm(t)), str("La strada dura %s. Quando partiamo?", lasts(d)));
        q_recipe(&q[1], l); FMT(q[1].ask[0], "Prima facciamo il dolce. La ricetta è per %s persone,", q[1].hb + 4);
        FMT(q[1].ask[1], "noi siamo in %s. %s", q[1].hc + 4, q[1].wid == W_SCALE ? "Quanta farina serve?" : q[1].wid == W_JUG ? "Quanto latte serve?" : "Quante uova servono?");
        q_sum(&q[2], l > 1 ? 3 : 2, l == 0 ? 50 : l == 1 ? 10 : 5); FMT(q[2].ask[1], "%s", "È per la festa! Quanto pago in tutto?");
        p = q[2].ans; n = note_above(p);
        change_of(&q[3], p, n); q[3].kind = Q_CHANGE; rowof(&q[3], "La spesa", eur(p), "", -1, 0); rowof(&q[3], "Tu dai", eur(n), "", -1, 1);
        ask(&q[3], str("La spesa costa %s e tu dai %d euro.", euros(p), n / 100), "Quanto resto ti devono dare?"); FMT(q[3].btn, "Questo!");
        q_wheels(&q[4], l); FMT(q[4].ask[0], "Alla festa c’è un gioco: vinci se esce il %s.", COLOUR[q[4].win]);
        break;
    case 1:                                     /* a day at the sea */
        t = 480 + rnd(0, 3) * 30 + (l ? rnd(0, 5) * 5 : 0); d = l == 0 ? 30 * rnd(1, 3) : rnd(10, 23) * 5;
        arrive(&q[0], t, d); q[0].unit1 = 5; q[0].panel = P_NONE;
        ask(&q[0], str("Oggi si va al mare! Il treno parte alle %s", hm(t)), str("e viaggia %s. Quando arriviamo?", lasts(d)));
        n = rnd(3, 5); p = l == 0 ? rnd(2, 5) * 100 : l == 1 ? rnd(5, 9) * 50 : rnd(25, 49) * 10;
        q[1].kind = Q_TIMES; q[1].wid = W_PAD; q[1].unit = U_EURO; q[1].panel = P_BILL; q[1].ans = n * p;
        ask(&q[1], str("Siamo in %d. Un biglietto del treno costa %s.", n, euros(p)), "Quanto spendiamo per tutti?");
        rowof(&q[1], "Un biglietto", eur(p), "", -1, 0); rowof(&q[1], "Quanti", str("× %d", n), "", -1, 0);
        FMT(q[1].hint, "Moltiplica prima gli euro per %d, poi i centesimi.\nMetti insieme: 100 centesimi sono 1 euro.", n);
        why(&q[1], str("%d volte %s", n, euros(p)), str("fa %s.", euros(n * p)));
        p *= n; n = note_above(p);
        change_of(&q[2], p, n); q[2].kind = Q_CHANGE; rowof(&q[2], "I biglietti", eur(p), "", -1, 0); rowof(&q[2], "Tu dai", eur(n), "", -1, 1);
        ask(&q[2], str("I biglietti costano %s. Paghi con %d euro.", euros(p), n / 100), "Quanto resto ti devono dare?"); FMT(q[2].btn, "Questo!");
        w = l > 1; do { memset(&q[3], 0, sizeof q[3]); if (w) q_mean(&q[3], l); else q_diff(&q[3], l); } while (strncmp(q[3].title, "Gelati", 6));
        FMT(q[3].btn, "Rispondi");
        if (w) FMT(q[3].ask[1], "%s", "ha venduto in media ogni giorno il bar?"); else FMT(q[3].ask[0], "Quanti gelati in più ha venduto il bar");
        t = rnd(16, 18) * 60 + rnd(1, 59 / step) * step; d = l == 0 ? 60 : rnd(9, 26) * 5; if (l == 0) t = t / 60 * 60;
        duration(&q[4], t, d); ask(&q[4], str("Si torna a casa: partiamo alle %s e arriviamo alle %s.", hm(t), hm(t + d)), "Quanti minuti dura il viaggio?");
        FMT(q[4].title, "Il ritorno"); rowof(&q[4], "Partenza", hm(t), "", -1, 0); rowof(&q[4], "Arrivo", hm(t + d), "", -1, 0); rowof(&q[4], "1 ora", "60 min", "", -1, 0);
        break;
    default:                                    /* the school fair */
        n = rnd(3, 6); d = l == 0 ? 60 * rnd(1, 2) : rnd(15, 28) * 5; t = 14 * 60 + (l ? rnd(0, 11) * 5 : rnd(0, 1) * 30);
        do { memset(&q[0], 0, sizeof q[0]); w = chart(&q[0], SDL_min(l, 2)); } while (w != 3);
        if (l > 1) total_of(&q[0], w, 0, 4); else total_of(&q[0], w, 0, 1 + l);
        FMT(q[0].btn, "Rispondi"); FMT(q[0].ask[0], "La scuola fa un mercatino! Quanti panini ha venduto il bar");
        q_recipe(&q[1], l); FMT(q[1].ask[0], "Vendiamo anche i dolci! La ricetta è per %s persone,", q[1].hb + 4);
        FMT(q[1].ask[1], "ma saremo in %s. %s", q[1].hc + 4, q[1].wid == W_SCALE ? "Quanta farina serve?" : q[1].wid == W_JUG ? "Quanto latte serve?" : "Quante uova servono?");
        p = l == 0 ? 50 * rnd(1, 3) : l == 1 ? 10 * rnd(6, 14) : 5 * rnd(13, 35); n = rnd(3, 6);
        q[2].kind = Q_TIMES; q[2].wid = W_PAD; q[2].unit = U_EURO; q[2].panel = P_BILL; q[2].ans = n * p;
        ask(&q[2], str("Un sacchetto di biscotti costa %s.", euros(p)), str("Una mamma ne prende %d. Quanto paga?", n));
        rowof(&q[2], "Un sacchetto", eur(p), "", 10, 0); rowof(&q[2], "Quanti", str("× %d", n), "", -1, 0);
        FMT(q[2].hint, "Moltiplica prima gli euro per %d, poi i centesimi.\nMetti insieme: 100 centesimi sono 1 euro.", n);
        why(&q[2], str("%d volte %s", n, euros(p)), str("fa %s.", euros(n * p)));
        p *= n; n = note_above(p);
        change_of(&q[3], p, n); q[3].kind = Q_CHANGE; rowof(&q[3], "I biscotti", eur(p), "", 10, 0); rowof(&q[3], "Ti dà", eur(n), "", -1, 1);
        ask(&q[3], str("La mamma deve pagare %s e ti dà %d euro.", euros(p), n / 100), "Quanto le dai di resto?");
        arrive(&q[4], t, d); q[4].unit1 = 5; q[4].panel = P_NONE; FMT(q[4].btn, "Si chiude!");
        ask(&q[4], str("Il mercatino ha aperto alle %s", hm(t)), str("e resta aperto %s. Quando chiude?", lasts(d)));
    }
}

static void make_round(Q q[NQ], int place, int level, Uint32 seed)
{
    static void (*const F[5])(Q *, int, int) = {bancarella, stazione, cucina, giornale, lunapark};
    seed_ = seed * 2654435761u ^ (Uint32)(place * 7 + level + 1) * 97003u;
    if (!seed_) seed_ = 1;
    for (int i = 0; i < 24; i++) rnd(0, 1);
    memset(q, 0, sizeof(Q) * NQ);
    if (place == 5) story(q, level);
    else for (int i = 0; i < NQ; i++) {
        int again, tries = 0;
        do {                                    /* never the same question twice */
            memset(&q[i], 0, sizeof q[i]);
            F[place](&q[i], level, i);
            again = 0;
            for (int j = 0; j < i; j++) again |= q[j].kind == q[i].kind && q[j].ans == q[i].ans && !strcmp(q[j].ask[0], q[i].ask[0]) && !strcmp(q[j].ask[1], q[i].ask[1]) && !memcmp(q[j].bag, q[i].bag, sizeof q[i].bag) && !memcmp(q[j].v, q[i].v, sizeof q[i].v);
        } while (again && ++tries < 50);
    }
    for (int i = 0; i < NQ; i++) if (!*q[i].btn) FMT(q[i].btn, "Rispondi");
}
