/* What the child still has to practise, and how each day went. A game calls ripasso(...) once for every question that got its answer:
     ripasso("tabelline", "7x8", good, R_NUMERO, "", "7 × 8 = ?", "56", NULL, NULL, NULL);
     ripasso("italia", "cap9", good, R_SCELTA, "", "Toscana: qual è il capoluogo?", "Firenze", "Bologna", "Perugia", "Genova");
   good: right at the first try. A question that went wrong is kept with its own words and answers, so the program "ripasso" can ask it again
   tomorrow without knowing the game; then after 3, 7 and 21 days. A question that is not kept and went well only counts for the day.
   Nothing is written while one plays: it is saved by ripasso_salva() at the end of a round, and by itself when the program ends.
   picture: a name from art/, or "italia#9" and "mondo#23": the map with that region or country lit.
   Files in the home folder, text, one line each, fields apart by tabs or spaces; the phone page (eee-parents) reads them too:
     ~/.ripasso   1 app key step due missed kind picture question answer wrong wrong wrong      step 4: learnt, due is then the day it was
     ~/.risposte  day app right wrong done (1: something was finished)          ~/.tempo (written by the launcher)  day app minutes
   Also here: the challenges that the parents send from the phone, see sfide_apri(). Needs nothing from kit.h. */
#ifndef RIPASSO_H
#define RIPASSO_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#define RIP static __attribute__((unused))
#ifndef R_MAX
#define R_MAX 200
#endif
#define R_KEEP 35                               /* days kept in ~/.risposte and ~/.tempo */
#define R_LEARNT 4
enum { R_NUMERO, R_SCELTA };
typedef struct { char app[14], key[24], pic[32], ask[200], ans[64], no[3][64]; int step, due, missed, kind; } Ripasso;
typedef struct { int day, right, wrong, done; char app[14]; } Giorno;
static const int R_DAYS[R_LEARNT] = {1, 3, 7, 21};           /* how long a question rests after each step */

RIP void r_path(char *p, size_t n, const char *file) { const char *h = getenv("HOME"); snprintf(p, n, "%s/%s", h ? h : "/tmp", file); }
/* days since 1970 of a date written as 20270101 */
RIP int r_number(int ymd) { int y = ymd / 10000, m = ymd / 100 % 100, d = ymd % 100; y -= m <= 2; int e = y / 400, a = y - e * 400, b = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1; return e * 146097 + a * 365 + a / 4 - a / 100 + b - 719468; }
RIP int r_date(void) { const char *e = getenv("EEE_OGGI"); if (e) return atoi(e); time_t t = time(NULL); struct tm *d = localtime(&t); return d ? (d->tm_year + 1900) * 10000 + (d->tm_mon + 1) * 100 + d->tm_mday : 20270101; }
RIP int r_today(void) { return r_number(r_date()); }
RIP void r_copy(char *to, size_t n, const char *s)            /* no tabs or line ends; never half a letter */
{
    size_t i = 0;
    for (; s && *s && i + 1 < n; s++) to[i++] = (unsigned char)*s < 32 ? ' ' : *s;
    if (s && *s) { while (i && ((unsigned char)to[i - 1] & 0xC0) == 0x80) i--; if (i && (unsigned char)to[i - 1] >= 0xC0) i--; }
    to[i] = 0;
}
RIP int r_swap(FILE *f, const char *t, const char *p)         /* the new file takes the place of the old one, whole or not at all */
{
    int ok = !ferror(f) && !fflush(f) && !fsync(fileno(f));
    if (fclose(f)) ok = 0;
    if (!ok || rename(t, p)) { fprintf(stderr, "saving %s failed\n", p); unlink(t); return 0; }
    return 1;
}

/* ---------------------------------------------------------------- the questions to repeat */
RIP int r_load(Ripasso *r)                      /* r has R_MAX places; gives how many there are */
{
    char p[600], l[1200];
    int n = 0, today = r_today();
    r_path(p, sizeof p, ".ripasso");
    FILE *f = fopen(p, "r");
    if (!f) return 0;
    while (n < R_MAX && fgets(l, sizeof l, f)) {
        char *v[13], *s = l;
        int k = 0;
        l[strcspn(l, "\n")] = 0;
        while (k < 13 && s) v[k++] = strsep(&s, "\t");
        if (k < 13 || strcmp(v[0], "1") || !*v[1] || !*v[2] || !*v[8] || !*v[9]) continue;
        Ripasso *q = &r[n];
        memset(q, 0, sizeof *q);
        r_copy(q->app, sizeof q->app, v[1]); r_copy(q->key, sizeof q->key, v[2]);
        q->step = atoi(v[3]); q->due = atoi(v[4]); q->missed = atoi(v[5]); q->kind = atoi(v[6]);
        r_copy(q->pic, sizeof q->pic, v[7]); r_copy(q->ask, sizeof q->ask, v[8]); r_copy(q->ans, sizeof q->ans, v[9]);
        for (int i = 0; i < 3; i++) r_copy(q->no[i], sizeof q->no[i], v[10 + i]);
        if (q->step < 0 || q->step > R_LEARNT || (q->kind != R_NUMERO && q->kind != R_SCELTA) || (q->kind == R_SCELTA && !*q->no[0]) || (q->kind == R_NUMERO && (!*q->ans || strspn(q->ans, "0123456789,") != strlen(q->ans)))) continue;
        if (q->missed < 0 || q->missed > 999) q->missed = 1;
        if (q->step == R_LEARNT ? q->due > today || today - q->due > 30 : q->due > today + 30) q->due = today;      /* the clock was wrong for a while */
        n++;
    }
    fclose(f);
    return n;
}
RIP int r_store(const Ripasso *r, int n)
{
    char p[600], t[620];
    r_path(p, sizeof p, ".ripasso"); snprintf(t, sizeof t, "%s.tmp", p);
    FILE *f = fopen(t, "w");
    if (!f) return 0;
    for (int i = 0; i < n; i++) fprintf(f, "1\t%s\t%s\t%d\t%d\t%d\t%d\t%s\t%s\t%s\t%s\t%s\t%s\n", r[i].app, r[i].key, r[i].step, r[i].due, r[i].missed, r[i].kind, r[i].pic, r[i].ask, r[i].ans, r[i].no[0], r[i].no[1], r[i].no[2]);
    return r_swap(f, t, p);
}
RIP int r_find(const Ripasso *r, int n, const char *app, const char *key) { for (int i = 0; i < n; i++) if (!strcmp(r[i].app, app) && !strcmp(r[i].key, key)) return i; return -1; }
RIP int r_is_due(const Ripasso *q, int today) { return q->step < R_LEARNT && q->due <= today; }
/* one answer to a question that is kept: a right one counts only when its day has come, so ten in a row are not ten steps */
RIP void r_answer(Ripasso *q, int good, int today)
{
    if (!good) { q->step = 0; q->due = today + R_DAYS[0]; if (q->missed < 999) q->missed++; }
    else if (r_is_due(q, today)) { q->step++; q->due = q->step < R_LEARNT ? today + R_DAYS[q->step] : today; }
}
RIP int ripasso_oggi(void)                      /* how many wait today */
{
    static Ripasso r[R_MAX];
    int n = r_load(r), k = 0, today = r_today();
    for (int i = 0; i < n; i++) k += r_is_due(&r[i], today);
    return k;
}

/* ---------------------------------------------------------------- the days */
RIP void giorno_conta(const char *app, int right, int wrong, int done)
{
    static Giorno g[R_KEEP * 40];
    char p[600], t[620], l[120];
    int n = 0, at = -1, day = r_date(), now = r_number(day);
    r_path(p, sizeof p, ".risposte"); snprintf(t, sizeof t, "%s.tmp", p);
    FILE *f = fopen(p, "r");
    while (f && n < R_KEEP * 40 - 1 && fgets(l, sizeof l, f)) {
        Giorno *x = &g[n];
        if (sscanf(l, "%d %13s %d %d %d", &x->day, x->app, &x->right, &x->wrong, &x->done) != 5 || x->day < 20000101 || x->day > 99991231) continue;
        int ago = now - r_number(x->day);
        if (ago < 0 || ago >= R_KEEP) continue;
        if (!ago && !strcmp(x->app, app)) at = n;
        n++;
    }
    if (f) fclose(f);
    if (at < 0) { at = n++; memset(&g[at], 0, sizeof *g); g[at].day = day; r_copy(g[at].app, sizeof g[at].app, app); }
    g[at].right += right; g[at].wrong += wrong; g[at].done += done;
    if (!(f = fopen(t, "w"))) return;
    for (int i = 0; i < n; i++) fprintf(f, "%d %s %d %d %d\n", g[i].day, g[i].app, g[i].right, g[i].wrong, g[i].done);
    r_swap(f, t, p);
}

/* one more minute in this program: only the launcher calls it */
RIP void tempo_conta(const char *app)
{
    static struct { int day, min; char app[20]; } g[R_KEEP * 40];
    char p[600], t[620], l[120];
    int n = 0, at = -1, day = r_date(), now = r_number(day);
    r_path(p, sizeof p, ".tempo"); snprintf(t, sizeof t, "%s.tmp", p);
    FILE *f = fopen(p, "r");
    while (f && n < R_KEEP * 40 - 1 && fgets(l, sizeof l, f)) {
        if (sscanf(l, "%d %19s %d", &g[n].day, g[n].app, &g[n].min) != 3 || g[n].day < 20000101 || g[n].day > 99991231 || g[n].min < 0 || g[n].min > 1440) continue;
        int ago = now - r_number(g[n].day);
        if (ago < 0 || ago >= R_KEEP) continue;
        if (!ago && !strcmp(g[n].app, app)) at = n;
        n++;
    }
    if (f) fclose(f);
    if (at < 0) { at = n++; g[at].day = day; g[at].min = 0; r_copy(g[at].app, sizeof g[at].app, app); }
    g[at].min++;
    if (!(f = fopen(t, "w"))) return;
    for (int i = 0; i < n; i++) fprintf(f, "%d %s %d\n", g[i].day, g[i].app, g[i].min);
    int ok = !ferror(f);                        /* no fsync: a lost minute is no harm, the card is slow */
    if (fclose(f) || !ok || rename(t, p)) unlink(t);
}

/* ---------------------------------------------------------------- what a game says */
static struct { Ripasso q; int good; } r_wait[60];
static int r_nwait;
RIP void ripasso_salva(void)
{
    static Ripasso r[R_MAX];
    static int busy;
    if (!r_nwait || busy) return;
    busy = 1;
    int n = r_load(r), today = r_today(), right = 0, wrong = 0, changed = 0;
    char app[14] = "";
    for (int i = 0; i < r_nwait; i++) {
        Ripasso *q = &r_wait[i].q;
        int good = r_wait[i].good, at = r_find(r, n, q->app, q->key);
        if (strcmp(app, q->app)) { if (right + wrong) giorno_conta(app, right, wrong, 0); right = wrong = 0; strcpy(app, q->app); }
        if (good) right++; else wrong++;
        if (at < 0 && !good && *q->ask && *q->ans) {
            if (n == R_MAX) {                   /* full: away with a learnt one, else with the one that is known best */
                int out = 0;
                for (int k = 1; k < n; k++) if (r[k].step > r[out].step || (r[k].step == r[out].step && r[k].due < r[out].due)) out = k;
                r[out] = r[--n];
            }
            at = n++; r[at] = *q;
            r[at].missed = 0;
        }
        if (at >= 0) { r_answer(&r[at], good, today); changed = 1; }
    }
    if (right + wrong) giorno_conta(app, right, wrong, 0);
    r_nwait = 0;
    for (int i = 0; i < n; i++) if (r[i].step == R_LEARNT && today - r[i].due >= 30) { r[i--] = r[--n]; changed = 1; }
    if (changed) r_store(r, n);
    busy = 0;
}
RIP void ripasso(const char *app, const char *key, int good, int kind, const char *picture, const char *ask, const char *ans, const char *no1, const char *no2, const char *no3)
{
    static int first = 1;
    if (first) { first = 0; atexit(ripasso_salva); }
    if (r_nwait == (int)(sizeof r_wait / sizeof *r_wait)) ripasso_salva();
    Ripasso *q = &r_wait[r_nwait].q;
    memset(q, 0, sizeof *q);
    r_copy(q->app, sizeof q->app, app); r_copy(q->key, sizeof q->key, key);
    for (char *c = q->key; *c; c++) if (*c == ' ') *c = '_';
    r_copy(q->pic, sizeof q->pic, picture); r_copy(q->ask, sizeof q->ask, ask); r_copy(q->ans, sizeof q->ans, ans);
    r_copy(q->no[0], sizeof q->no[0], no1); r_copy(q->no[1], sizeof q->no[1], no2); r_copy(q->no[2], sizeof q->no[2], no3);
    q->kind = kind;
    r_wait[r_nwait++].good = good;
}

/* ---------------------------------------------------------------- challenges from the phone
   The helper writes them in /var/lib/eee-parents/sfide, one line each:  number day word from message text   (apart by tabs)
   word is what a program says through fatto() in premi.h, as "tabelline" or "tabelline:7". When it says it, the number goes in ~/.sfide:
   number day taken (taken: the two envelopes were given). */
#define S_MAX 12
typedef struct { int id, day, done, taken; char word[24], from[44], note[130], text[130]; } Sfida;
RIP int sfide_apri(Sfida *s)                    /* s has S_MAX places */
{
    const char *e = getenv("EEE_SFIDE");
    char p[600], l[700];
    int n = 0, id, day, taken;
    FILE *f = fopen(e ? e : "/var/lib/eee-parents/sfide", "r");
    if (!f) return 0;
    while (n < S_MAX && fgets(l, sizeof l, f)) {
        char *v[6], *c = l;
        int k = 0;
        l[strcspn(l, "\n")] = 0;
        while (k < 6 && c) v[k++] = strsep(&c, "\t");
        if (k < 6 || atoi(v[0]) < 1 || !*v[2]) continue;
        memset(&s[n], 0, sizeof *s);
        s[n].id = atoi(v[0]); s[n].day = atoi(v[1]);
        r_copy(s[n].word, sizeof s[n].word, v[2]); r_copy(s[n].from, sizeof s[n].from, v[3]); r_copy(s[n].note, sizeof s[n].note, v[4]); r_copy(s[n].text, sizeof s[n].text, v[5]);
        n++;
    }
    fclose(f);
    r_path(p, sizeof p, ".sfide");
    if ((f = fopen(p, "r"))) {
        while (fgets(l, sizeof l, f)) if (sscanf(l, "%d %d %d", &id, &day, &taken) == 3) for (int i = 0; i < n; i++) if (s[i].id == id) { s[i].done = day; s[i].taken = taken; }
        fclose(f);
    }
    return n;
}
RIP void sfide_salva(const Sfida *s, int n)     /* only the ones that the phone still knows are kept */
{
    char p[600], t[620];
    r_path(p, sizeof p, ".sfide"); snprintf(t, sizeof t, "%s.tmp", p);
    FILE *f = fopen(t, "w");
    if (!f) return;
    for (int i = 0; i < n; i++) if (s[i].done) fprintf(f, "%d %d %d\n", s[i].id, s[i].done, s[i].taken);
    r_swap(f, t, p);
}
RIP void sfide_fatto(const char *word)
{
    Sfida s[S_MAX];
    int n = sfide_apri(s), new = 0;
    for (int i = 0; i < n; i++) if (!s[i].done && !strcmp(s[i].word, word)) { s[i].done = r_date(); new = 1; }
    if (new) sfide_salva(s, n);
}
RIP int sfide_buste(void) { Sfida s[S_MAX]; int n = sfide_apri(s), k = 0; for (int i = 0; i < n; i++) k += s[i].done && !s[i].taken ? 2 : 0; return k; }
RIP int sfide_aperte(void) { Sfida s[S_MAX]; int n = sfide_apri(s), k = 0; for (int i = 0; i < n; i++) k += !s[i].done; return k; }
#endif
