/* The daily missions, seen from the games: fatto("tabelline") when the child has finished something worth a mission (a race, a level, a saved
   work). It only writes one word in ~/.fatti, which holds the current day. missioni.c shows the missions and gives the stickers.
   premi_buste() tells the launcher how many envelopes wait to be opened. Needs nothing from kit.h. */
#ifndef PREMI_H
#define PREMI_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#define PREMI static __attribute__((unused))

typedef struct { int day; char m[3][16]; int taken, changed, envelopes, count[80]; } Premi;      /* taken, changed: one bit for each mission; taken & 8: also the gift for all three */

PREMI void p_path(char *p, size_t n, const char *file) { const char *h = getenv("HOME"); snprintf(p, n, "%s/%s", h ? h : "/tmp", file); }
PREMI int p_today(void) { time_t t = time(NULL); struct tm *d = localtime(&t); return d ? (d->tm_year + 1900) * 10000 + (d->tm_mon + 1) * 100 + d->tm_mday : 1; }
/* what was finished on that day, as "|tabelline|robot|" */
PREMI void p_done(char *out, size_t n, int day)
{
    char p[600], w[340];
    int d;
    snprintf(out, n, "|");
    p_path(p, sizeof p, ".fatti");
    FILE *f = fopen(p, "r");
    if (f) { if (fscanf(f, "%d %339s", &d, w) == 2 && d == day) snprintf(out, n, "%s", w); fclose(f); }
}
PREMI int p_has(const char *list, const char *app) { char w[40]; snprintf(w, sizeof w, "|%s|", app); return *app && strstr(list, w) != NULL; }
PREMI int p_load(Premi *s)
{
    char p[600];
    int v = 0;
    memset(s, 0, sizeof *s);
    p_path(p, sizeof p, ".missioni");
    FILE *f = fopen(p, "r");
    if (!f) return 0;
    int ok = fscanf(f, "%d %d %15s %15s %15s %d %d %d", &v, &s->day, s->m[0], s->m[1], s->m[2], &s->taken, &s->changed, &s->envelopes) == 8 && v == 1;
    for (int i = 0; ok && i < 80 && fscanf(f, "%d", &v) == 1; i++) s->count[i] = v < 0 ? 0 : v > 99 ? 99 : v;
    fclose(f);
    if (s->envelopes < 0 || s->envelopes > 200) s->envelopes = 0;
    if (!ok) memset(s, 0, sizeof *s);
    return ok;
}
PREMI void p_store(const Premi *s)
{
    char p[600], t[620];
    p_path(p, sizeof p, ".missioni");
    snprintf(t, sizeof t, "%s.tmp", p);
    FILE *f = fopen(t, "w");
    int ok = f && fprintf(f, "1 %d %s %s %s %d %d %d\n", s->day, s->m[0], s->m[1], s->m[2], s->taken, s->changed, s->envelopes) > 0;
    for (int i = 0; ok && i < 80; i++) ok = fprintf(f, "%d ", s->count[i]) > 0;
    ok = ok && !fflush(f) && !fsync(fileno(f));
    if (f && fclose(f)) ok = 0;
    if (!ok || rename(t, p)) { fprintf(stderr, "saving %s failed\n", p); unlink(t); }
}
/* gives the envelopes for what was finished on the day of these missions; returns how many are new */
PREMI int p_collect(Premi *s)
{
    char all[360];
    int n = 0, done = 0;
    p_done(all, sizeof all, s->day);
    for (int i = 0; i < 3; i++) if (p_has(all, s->m[i])) { done++; if (!(s->taken & 1 << i)) { s->taken |= 1 << i; n += strchr(s->m[i], '+') ? 2 : 1; } }
    if (done == 3 && !(s->taken & 8)) { s->taken |= 8; n++; }
    s->envelopes += n;
    return n;
}
PREMI void fatto(const char *app)
{
    char p[600], t[620], all[360];
    int day = p_today();
    p_done(all, sizeof all, day);
    Premi s;
    if (!strcmp(all, "|") && p_load(&s) && s.day != day && p_collect(&s)) p_store(&s);     /* the first thing of a new day: the envelopes of the last one come first, ~/.fatti forgets that day now */
    if (p_has(all, app) || strlen(all) + strlen(app) + 2 > sizeof all) return;
    p_path(p, sizeof p, ".fatti");
    snprintf(t, sizeof t, "%s.tmp", p);
    FILE *f = fopen(t, "w");
    if (!f) return;
    int ok = fprintf(f, "%d %s%s|\n", day, all, app) > 0 && !fflush(f) && !fsync(fileno(f));
    if (fclose(f) || !ok || rename(t, p)) unlink(t);
}
/* also the harder mission of a program, as "tabelline+": its name in ~/.missioni ends in a plus and it gives two envelopes */
PREMI void fatto_bene(const char *app, int hard) { char s[40]; fatto(app); if (hard) { snprintf(s, sizeof s, "%s+", app); fatto(s); } }
PREMI int premi_buste(void) { Premi s; if (!p_load(&s)) return 0; p_collect(&s); return s.envelopes; }
#endif
