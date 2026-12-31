/* Architetto, "Foto": the building seen by somebody who stands on the ground in front of it. One walks left and right, goes nearer,
   clicks a wall or a thing to take it away, and takes a photo. Every point has its distance, so nothing has to be put in order.
   Drawn with the same pieces as the model: at3() gives the place seen from the eyes, poly3() and ball3() paint it. Included by architetto.c. */
enum { S_DAY, S_SUNSET, S_NIGHT, S_WHITE, NSKY };
#define FONDO "EEEFONDO"                       /* says that the picture is a background; 4 bytes before it: version, kind */
#define FY 62                                   /* the view: 800 x 362, like the places in Animali */
#define FH 362
#define PHOTO_H 468                             /* the photo has some more sky and grass */
#define PHOTO_UP 74
#define GMAX (1600 * PHOTO_H * 2)
#define EYE 1.15f
#define FOCUS 640.f
#define FROOF 0
static Uint32 gpix[GMAX], gid[GMAX];
static float gnear[GMAX];
static int GW, GH;
static float gf, gcx, ghor;                     /* pixels for a metre at one metre, the middle, the horizon */
static int at(int x, int y);
static int foto, fdir, fsky, fshown, fgrab, fmoved, fk = 1, fold = -1;
static float fzoom = 1, fhor, fx, fx_to, fy_, fy_to, fdist;       /* fhor: the horizon in the view; fx: where one stands, fy_: how near */
static SDL_Surface *fview, *fshot;
static char fname[64];
static int fb[4];                               /* the building in the turned land: x0, y0, x1, y1 */
static float fhigh;

/* ---------------------------------------------------------------- painting with distances */
static void poly3(const P2 *p, int n, Uint32 c)
{
    typedef struct { float x, y, w; } V;
    const float NEAR_ = .35f;
    V q[24];
    int m = 0;
    c = ids ? cur : dimmed(c);
    for (int i = 0; i < n && m < 22; i++) {
        P2 a = p[i], b = p[i + 1 < n ? i + 1 : 0];
        if (a.d >= NEAR_) { float w = 1 / a.d; q[m++] = (V){gcx + gf * a.x * w, ghor - gf * a.y * w, w}; }
        if ((a.d >= NEAR_) != (b.d >= NEAR_)) { float t = (NEAR_ - a.d) / (b.d - a.d), w = 1 / NEAR_; q[m++] = (V){gcx + gf * (a.x + t * (b.x - a.x)) * w, ghor - gf * (a.y + t * (b.y - a.y)) * w, w}; }
    }
    if (m < 3) return;
    float lo = 1e9, hi = -1e9, l = 1e9, r = -1e9;
    for (int i = 0; i < m; i++) { lo = SDL_min(lo, q[i].y); hi = SDL_max(hi, q[i].y); l = SDL_min(l, q[i].x); r = SDL_max(r, q[i].x); }
    if (hi < 0 || lo > GH || r < 0 || l > GW) return;
    int y0 = lo <= 0 ? 0 : (int)ceilf(lo - .5f), y1 = hi >= GH ? GH - 1 : (int)ceilf(hi - .5f) - 1;
    for (int y = SDL_max(y0, 0); y <= y1; y++) {
        float v = y + .5f, a = 1e9, b = -1e9, wa = 0, wb = 0;
        for (int i = 0; i < m; i++) {
            V s = q[i], e = q[i + 1 < m ? i + 1 : 0];
            if ((s.y <= v) == (e.y <= v)) continue;
            if (s.y > e.y) { V t = s; s = e; e = t; }
            float t = (v - s.y) / (e.y - s.y), x = s.x + t * (e.x - s.x), w = s.w + t * (e.w - s.w);
            if (x < a) { a = x; wa = w; }
            if (x > b) { b = x; wb = w; }
        }
        if (b <= 0 || a >= GW) continue;
        int x0 = a <= 0 ? 0 : (int)ceilf(a - .5f), x1 = b >= GW ? GW : (int)ceilf(b - .5f);
        if (x0 >= x1) continue;
        float s = b - a > .01f ? (wb - wa) / (b - a) : 0, w = wa + (x0 + .5f - a) * s;
        Uint32 *o = gpix + y * GW, *g = gid + y * GW;
        float *z = gnear + y * GW;
        for (int x = x0; x < x1; x++, w += s) if (w * 1.0015f >= z[x]) { z[x] = w; o[x] = c; g[x] = cur; }     /* what is painted on a wall lies in it: the later one wins */
    }
}
static void ball3(float x, float y, float z, float r, Uint32 c, Uint32 d)
{
    float far = ey - y;
    if (far < r + .35f) return;
    float w = 1 / far, cx = gcx + gf * (x - ex) * w, cy = ghor - gf * (z - ez) * w, R = gf * r * w, k = w * r * w;
    if (cx + R < 0 || cx - R > GW || cy + R < 0 || cy - R > GH || R < .3f) return;
    c = dimmed(c); d = dimmed(d);
    for (int j = SDL_max(0, (int)(cy - R)); j <= SDL_min(GH - 1, (int)(cy + R)); j++) {
        float v = (j + .5f - cy) / R, u2 = 1 - v * v;
        if (u2 <= 0) continue;
        float u = sqrtf(u2) * R;
        for (int i = SDL_max(0, (int)ceilf(cx - u - .5f)); i < SDL_min(GW, (int)ceilf(cx + u - .5f)); i++) {
            float h = (i + .5f - cx) / R, n = w + k * (u2 - h * h);
            int q = j * GW + i;
            if (n * 1.0015f < gnear[q]) continue;
            float a = h + .34f, b = v + .34f;
            gnear[q] = n; gpix[q] = a * a + b * b > 1.25f ? d : c; gid[q] = cur;
        }
    }
}
static void spot(float x, float y, float r, Uint32 c)       /* in the sky, in pixels */
{
    for (int j = SDL_max(0, (int)(y - r)); j <= SDL_min(GH - 1, (int)(y + r)); j++) {
        float v = j + .5f - y, w = r * r - v * v;
        if (w <= 0) continue;
        w = sqrtf(w);
        for (int i = SDL_max(0, (int)ceilf(x - w - .5f)); i < SDL_min(GW, (int)ceilf(x + w - .5f)); i++) gpix[j * GW + i] = c;
    }
}

/* ---------------------------------------------------------------- what was taken away: a whole straight wall, a roof, a tower, a piece. A building of a castle first loses its front */
#define ID_BALC 8
#define ID_INSIDE 9                             /* a building of a castle without its front */
#define MAXGONE 200
typedef struct { Uint32 key; SDL_Surface *pic; } Gone;
static Gone gone[MAXGONE];
static int ngone;
static int is_gone(Uint32 k) { for (int i = 0; i < ngone; i++) if (gone[i].key == k) return 1; return 0; }
static int wall_at(int v, int l, int x, int y) { return x >= 0 && y >= 0 && (v ? x <= GX && y < GY && ho.v[l][y][x] : y <= GY && x < GX && ho.h[l][y][x]); }
static int wall_sides(int v, int l, int x, int y) { return (room(l, x, y) ? 1 : 0) | (room(l, x - v, y - !v) ? 2 : 0); }
static Uint32 wall_key(Uint32 id)               /* the first piece of this straight wall stands for all of it */
{
    int v = id >> 24 == ID_V, l = id >> 16 & 255, i = id & 0xffff, w = GX + v, x = i % w, y = i / w, c = castle(), s = c ? 0 : wall_sides(v, l, x, y);
    while (wall_at(v, l, x - !v, y - v) && (c ? !node_at(x, y) : wall_sides(v, l, x - !v, y - v) == s)) { x -= !v; y -= v; }
    return ID(v ? ID_V : ID_H, l, y * w + x);
}
static int can_open(int type) { void (*m)(void) = KIND[type].make; return m == palazzo || m == mastio || m == cappella || m == casaborgo || m == stalla || m == torrione || m == mulino; }
static void take_away(Uint32 k)
{
    if (!k || is_gone(k)) return;
    if (k >> 24 == ID_INSIDE) { for (int i = 0; i < ngone; i++) if (gone[i].key == ID(ID_ITEM, 0, k & 0xffff)) return; }
    if (k >> 24 == ID_ITEM) for (int i = 0; i < ngone; i++) if (gone[i].key == ID(ID_INSIDE, 0, k & 0xffff)) { gone[i].key = k; return; }
    if (ngone < MAXGONE) gone[ngone++] = (Gone){k, NULL};
}
static void put_back(int i) { SDL_FreeSurface(gone[i].pic); memmove(gone + i, gone + i + 1, (--ngone - i) * sizeof *gone); }
static void all_back(void) { while (ngone) put_back(ngone - 1); }
static const char *thing_name(Uint32 k)
{
    switch (k >> 24) {
    case ID_H: case ID_V: return castle() ? "Mura" : "Muro";
    case ID_ROOF: return "Tetto";
    case ID_BALC: return "Balcone";
    case ID_NODE: { int i = k & 0xffff, n = node_at(i % (GX + 1), i / (GX + 1)); return n >= GATE0 && n < BARE ? "Porta" : n == BARE ? "Angolo" : "Torre"; }
    default: return KIND[ho.it[k & 0xffff].type].name;
    }
}
static SDL_Surface *thing_pic(Uint32 k)
{
    SDL_Surface *s;
    int i = k & 0xffff;
    if (k >> 24 == ID_ITEM || k >> 24 == ID_INSIDE) s = small_pic(ho.it[i].type, 0);
    else if (k >> 24 == ID_NODE) { int n = node_at(i % (GX + 1), i / (GX + 1)); s = castle_pic(n >= GATE0 && n < BARE ? CP_GATE + n - GATE0 : n == BARE ? CP_WALL : CP_TOWER + n - 1, 60, 34); }
    else if (castle()) s = castle_pic(CP_WALL, 44, 27);
    else s = icon[k >> 24 == ID_ROOF ? TETTO : k >> 24 == ID_BALC ? BALCONE : MURO];
    return smaller(s, 38, 34);
}

/* ---------------------------------------------------------------- the land */
static Uint32 blend3(const Uint32 *c, float t) { return t < .5f ? mix(c[0], c[1], (unsigned)(t * 2 * 255)) & 0xffffff : mix(c[1], c[2], (unsigned)((t * 2 - 1) * 255)) & 0xffffff; }
static void backdrop(float k)
{
    static const Uint32 SKY[3][3] = {{0x5cb8fb, 0x9bd8ff, 0xdff4ff}, {0x6b4aa5, 0xff8f7a, 0xffd48a}, {0x141440, 0x2a2766, 0x5a4a92}};
    static const Uint32 HILL[3][3] = {{0xb9e3cf, 0xa3d9a5, 0x86cd86}, {0xb98aa8, 0xb07a86, 0x9d7a70}, {0x3a3b78, 0x33386c, 0x2c3a62}}, LAND[3][2] = {{0x9be27a, 0x74c458}, {0xc9b566, 0xa3934f}, {0x35586a, 0x27414f}};
    int hor = SDL_clamp((int)ghor, 0, GH), n = GW * GH;
    memset(gnear, 0, n * sizeof *gnear); memset(gid, 0, n * sizeof *gid);
    if (fsky == S_WHITE) { for (int i = 0; i < n; i++) gpix[i] = SNOW; return; }
    for (int y = 0; y < hor; y++) {
        Uint32 c = blend3(SKY[fsky], SDL_clamp((y - (ghor - 300 * k)) / (300 * k), 0, 1));
        for (Uint32 *o = gpix + y * GW, *e = o + GW; o < e; ) *o++ = c;
    }
    float far = -(ex - vw.nx / 2.f) * k;        /* what is far away moves only a little */
    if (fsky == S_NIGHT) {
        for (int i = 0; i < 90; i++) { unsigned h = hash3(i, 3, 5), g = hash3(i, 8, 1); float r = (.7f + (h >> 12 & 3) * .35f) * k, y = ghor - (30 + g % 330) * k; if (y > r) spot((h % 800) * k, y, r, 0xfff6d8); }
        float x = 660 * k + far, y = ghor - 205 * k; spot(x, y, 26 * k, 0xfff2c4); spot(x - 8 * k, y - 6 * k, 5 * k, 0xecd99c); spot(x + 9 * k, y + 7 * k, 4 * k, 0xecd99c);
    } else {
        if (fsky == S_DAY) spot(690 * k + far, ghor - 205 * k, 27 * k, SUN); else spot(560 * k + far, ghor - 44 * k, 38 * k, 0xfff0b0);
        for (int i = 0; i < 4; i++) {
            float x = (float[]){90, 330, 520, 700}[i] * k + far * 1.6f, y = ghor - (float[]){170, 214, 150, 296}[i] * k, q = (float[]){1.1f, .8f, .62f, .9f}[i] * k;
            Uint32 c = fsky == S_DAY ? SNOW : 0xffc9b4;
            spot(x, y, 15 * q, c); spot(x + 22 * q, y - 11 * q, 21 * q, c); spot(x + 46 * q, y, 16 * q, c);
            for (int j = SDL_max(0, (int)y); j < SDL_min(GH, (int)(y + 15 * q)); j++) for (int u = SDL_max(0, (int)x); u < SDL_min(GW, (int)(x + 46 * q)); u++) gpix[j * GW + u] = c;
        }
    }
    float z = sqrtf(fzoom);
    for (int j = 0; j < 3; j++) for (int x = 0; x < GW; x++) {
        float u = (x - gcx) / (k * z) + ex * (2 + j * 5) + fdir * 230.f + 400;
        float h = (float[]){38, 24, 10}[j] + (float[]){17, 11, 5}[j] * sinf(u * .0113f + j * 2) + (float[]){9, 6, 3}[j] * sinf(u * .027f + 1 + j);
        for (int y = SDL_max(0, (int)(ghor - h * k * z)); y < hor; y++) gpix[y * GW + x] = HILL[fsky][j];
    }
    for (int y = hor; y < GH; y++) {
        Uint32 c = mix(LAND[fsky][0], LAND[fsky][1], (unsigned)SDL_clamp((int)((y - ghor) * 255 / (120 * k * fzoom)), 0, 255)) & 0xffffff;
        for (Uint32 *o = gpix + y * GW, *e = o + GW; o < e; ) *o++ = c;
    }
}
static void lights(int on) { if (fsky == S_NIGHT) dim = on ? 0 : 2; }        /* somebody is at home */
static void tree3(float x, float y, float s, int k)
{
    if (k & 1) { tube(x, y, .09f * s, .09f * s, 0, .5f * s, DWOOD); for (int i = 0; i < 3; i++) tube(x, y, (.62f - i * .15f) * s, 0, (.4f + i * .55f) * s, (1.4f + i * .5f) * s, i & 1 ? 0x2f9a55 : 0x25834a); return; }
    tube(x, y, .1f * s, .08f * s, 0, 1.1f * s, DWOOD);
    ball3(x, y, 1.6f * s, .66f * s, 0x3fae5a, 0x34964c); ball3(x - .4f * s, y + .1f, 1.3f * s, .42f * s, 0x4cc05c, 0x3fae5a); ball3(x + .42f * s, y + .1f, 1.4f * s, .4f * s, 0x4cc05c, 0x3fae5a);
}
static int grass(float x, float y)              /* nothing was built here */
{
    int a = (int)floorf(x), b = (int)floorf(y);
    if (a < 0 || b < 0 || a >= vw.nx || b >= vw.ny) return 1;
    if (castle()) { float u = x, v = y; unturn_point(&u, &v, turn); a = SDL_clamp((int)u, 0, GX - 1); b = SDL_clamp((int)v, 0, GY - 1); if (in_[b][a] || wet[b][a]) return 0; }
    else if (vr(0, a, b)) return 0;
    for (int i = 0; i < ho.n; i++) { const Piece *p = &vw.it[i]; if (p->level == 0 && x > p->x / 2.f - .2f && x < (p->x + pw(p)) / 2.f + .2f && y > p->y / 2.f - .2f && y < (p->y + pl(p)) / 2.f + .3f) return 0; }
    return 1;
}
static void meadow(void)                        /* trees far behind, tufts of grass and flowers */
{
    cur = 0;
    if (fsky == S_WHITE) return;
    for (int i = 0; i < 26; i++) { unsigned h = hash3(i, fdir, 77); tree3(-16 + i * 2.1f + (h % 100) / 90.f, -5 - (h >> 8) % 90 / 10.f, 1.1f + (h >> 16) % 60 / 100.f, h >> 24); }
    for (int i = 0; i < 170; i++) {
        unsigned h = hash3(i, 5, fdir + 11), g = hash3(i, 9, fdir + 2);
        float x = -8 + h % 3400 / 100.f, y = -4 + g % 2900 / 100.f, s = .12f + (g >> 16) % 10 / 100.f;
        if (y > ey - 1.6f || !grass(x, y)) continue;
        if (h >> 20 & 3) for (int j = -1; j < 2; j++) poly((P2[3]){at3(x + j * .07f - .035f, y, 0), at3(x + j * .07f + .035f, y, 0), at3(x + j * .13f, y, s - abs(j) * .04f)}, 3, j ? 0x5fb348 : 0x6cc254);
        else { tube(x, y, .012f, .012f, 0, .16f, 0x4c9a3c); ball3(x, y, .19f, .05f, (Uint32[]){0xff8fd0, SNOW, SUN, 0xb79bff}[g >> 24 & 3], (Uint32[]){0xf07abf, 0xe6e0f0, 0xf2b01e, 0xa387f0}[g >> 24 & 3]); }
    }
}
static void shade(float x0, float y0, float x1, float y1) { cur = 0; if (fsky != S_WHITE) top(x0, y0, x1, y1, 0, 0x63b34a); }     /* a little shadow on the grass */

static int in_face(const Piece *p) { return (p->y + pl(p)) / 2.f > ey - (tall[p->type] > 1 ? 2.6f : 1.2f); }     /* right in front of the eyes, where it would hide everything: one has walked past it */

/* ---------------------------------------------------------------- the house, wall by wall */
static void opening3(int v, float a, float at, float z, int w, int left_)
{
    Uint32 was = cur;
    oside = left_ ? -1 : 1;
    opening_on(v, a, at, z, w);
    oside = 1; cur = was;
}
static int wall_up3(int v, int l, int a, int b)
{
    if (a < 0 || b < 0 || (v ? a > vw.nx || b >= vw.ny || !vw.v[l][b][a] : a >= vw.nx || b > vw.ny || !vw.h[l][b][a])) return 0;
    return !is_gone(wall_key(v ? vw.vid[l][b][a] : vw.hid[l][b][a]));
}
static void wall3(int v, int l, int a, int b)
{
    int w = v ? vw.v[l][b][a] : vw.h[l][b][a];
    if (!w) return;
    int f = vr(l, a, b), k = v ? vr(l, a - 1, b) : vr(l, a, b - 1);        /* rooms on the side of larger and of smaller x or y */
    float z = base(l), z1 = z + WH, e = THICK / 2, p = v ? a : b, p0 = f && k ? p - e : f ? p : k ? p - 2 * e : p - e, p1 = f && k ? p + e : f ? p + 2 * e : k ? p : p + e;
    Uint32 out = COL[ho.ext[l]], cf = f ? COL[vw.paint[l][b][a]] : out, ck = !k ? out : COL[v ? vw.paint[l][b][a - 1] : vw.paint[l][b - 1][a]];
    #define EDGE_ 0xf3ecfb
    if (!f && !k) z1 = z + .9f;                 /* a low wall in the garden */
    Uint32 key = wall_key(v ? vw.vid[l][b][a] : vw.hid[l][b][a]);
    if (is_gone(key)) return;
    cur = key;
    if (v) {
        if (ex > p1) { lights(f); right(p1, b, b + 1, z, z1, sh(cf, .82f)); if (!f && !l) right(p1, b, b + 1, z, z + .16f, sh(cf, .66f)); if (z1 > z + 1) opening3(1, b, p1, z, w, 0); }
        if (ex < p0) { lights(k); right(p0, b, b + 1, z, z1, sh(ck, .88f)); if (!k && !l) right(p0, b, b + 1, z, z + .16f, sh(ck, .7f)); if (z1 > z + 1) opening3(1, b, p0, z, w, 1); }
        lights(0); if (!wall_up3(1, l, a, b + 1)) left(p0, p1, b + 1, z, z1, EDGE_);
        if (z1 < ez) top(p0, b, p1, b + 1, z1, EDGE_);
    } else {
        lights(f); left(a, a + 1, p1, z, z1, cf); if (!f && !l) left(a, a + 1, p1, z, z + .16f, sh(cf, .8f));
        if (z1 > z + 1) opening3(0, a, p1, z, w, 0);
        lights(0);
        if (ex < a && !wall_up3(0, l, a - 1, b)) right(a, p0, p1, z, z1, sh(EDGE_, .9f));
        if (ex > a + 1 && !wall_up3(0, l, a + 1, b)) right(a + 1, p0, p1, z, z1, sh(EDGE_, .85f));
        if (z1 < ez) top(a, p0, a + 1, p1, z1, EDGE_);
    }
}
static int bare[2];                             /* the roof of this floor was taken away */
static int slab_at(int l, int x, int y) { return vr(l, x, y) && !(bare[l] && roofed(l, x, y)); }
static void slab(int l, int x, int y, float z, int lit)     /* between two floors: what is seen from below, and its border */
{
    lights(lit); top(x, y, x + 1, y + 1, z, 0xf4ead9); lights(0);
    if (!slab_at(l, x, y + 1)) left(x, x + 1, y + 1, z, z + SLAB, 0xb9a2ff);
    if (ex > x + 1 && !slab_at(l, x + 1, y)) right(x + 1, y, y + 1, z, z + SLAB, sh(0xb9a2ff, .82f));
    if (ex < x && !slab_at(l, x - 1, y)) right(x, y, y + 1, z, z + SLAB, sh(0xb9a2ff, .88f));
}
static void roof_left(int l, int x, int y, float z)         /* the end of a roof on its left side: roof_cell draws the other two */
{
    if (ex > x || under(l, x - 1, y) || LEVELROOF(ho.shape[l])) return;
    for (int k = 0; k < 2; k++) {
        int i = 2 * x, j = 2 * y + k;
        float a = rr[l][j][i], b = rr[l][j + 1][i], h = z + rz[l][j][i], g = z + rz[l][j + 1][i];
        if (a > .03f || b > .03f) quad(x, j / 2.f, z, x, (j + 1) / 2.f, z, x, (j + 1) / 2.f, z + b, x, j / 2.f, z + a, sh(COL[ho.ext[l]], .88f));
        quad(rx_[l][j][i], ry_[l][j][i], h - .1f, rx_[l][j + 1][i], ry_[l][j + 1][i], g - .1f, rx_[l][j + 1][i], ry_[l][j + 1][i], g, rx_[l][j][i], ry_[l][j][i], h, sh(ROO[ho.roof[l]], .7f));
    }
}
static void house3(void)
{
    int *noroof = bare, nobal = is_gone(ID(ID_BALC, 0, 0));
    for (int l = 0; l < 2; l++) bare[l] = is_gone(ID(ID_ROOF, l, 0));
    for (int y = 0; y < vw.ny; y++) for (int x = 0; x < vw.nx; x++) if (vr(0, x, y)) shade(x - .3f, y - .3f, x + 1.3f, y + 1.35f);
    for (int l = 0; l < 2; l++) {
        float z = base(l), t = z + WH;
        nobj = 0;
        make_roof(l);
        for (int y = 0; y < vw.ny; y++) for (int x = 0; x < vw.nx; x++) {
            if (!vr(l, x, y)) continue;
            cur = 0;
            if (!l || z < ez) { lights(1); floor_cell(x, y, z, vw.cell[l][y][x]); lights(0); }
            if (l && !vr(0, x, y)) slab(l, x, y, z - SLAB, 0);
            int r = roofed(l, x, y);
            if (r && noroof[l]) continue;
            cur = r ? ID(ID_ROOF, l, 0) : 0;
            slab(l, x, y, t, 1);
            if (!r) continue;
            roof_cell(l, x, y, t + SLAB); roof_left(l, x, y, t + SLAB);
            if (LEVELROOF(ho.shape[l])) for (int k = 0; k < 4; k++) if (!vr(l, x + SX[k], y + SY[k]) && !(l == 0 && vb(x + SX[k], y + SY[k]))) add_edge(x, y, k, t + SLAB, l, ho.shape[l] == TERRACE ? ho.rail : ho.shape[l] == CASTLE ? 5 : 4);
        }
        if (ho.shape[l] == DOME && !noroof[l]) add_domes(l);
        cur = ID(ID_ROOF, l, 0);
        for (int i = 0; i < nobj; i++) { Obj *o = &obj[i]; if (o->what == O_DOME) dome((o->x0 + o->x1) / 2, (o->y0 + o->y1) / 2, o->z0, (o->x1 - o->x0) / 2, ROO[ho.roof[l]]); else railing(o->what == O_RAILV, o->b, o->x0, o->y0, o->z0, o->a); }
        for (int y = 0; y <= vw.ny; y++) for (int x = 0; x <= vw.nx; x++) { if (y < vw.ny) wall3(1, l, x, y); if (x < vw.nx) wall3(0, l, x, y); }
    }
    if (!nobal) {
        nobj = 0;
        add_balconies();
        for (int i = 0; i < nobj; i++) {
            Obj *o = &obj[i];
            cur = ID(ID_BALC, 0, 0);
            if (o->what == O_BAL) { boards(o->a, o->b, base(1)); if (!vr(0, o->a, o->b)) slab(1, o->a, o->b, base(1) - SLAB, 0); }
            else if (o->what == O_POST) box3(&(Box){0, 0, 0, .14f, .14f, base(1) - SLAB, 0xf4f1fa, 0}, o->x0, o->y0, 0);
            else railing(o->what == O_RAILV, o->b, o->x0, o->y0, o->z0, o->a);
        }
    }
    for (int i = 0; i < ho.n; i++) {
        Piece *p = &vw.it[i];
        int l = p->level, x = p->x / 2, y = p->y / 2;
        if (is_gone(ID(ID_ITEM, 0, i))) continue;
        if (l == 2) { int r = vr(1, x, y); if (noroof[r] || ho.shape[r] == DOME) continue; cur = ID(ID_ITEM, 0, i); draw_on_roof(p); continue; }
        if (l == 1 && !vr(1, x, y) && (nobal || !vb(x, y)) && !(vdeck(x, y) && !noroof[0])) continue;
        int in = vr(l, x, y);
        if (!l && !in && in_face(p)) continue;
        if (!in && !l && !(KIND[p->type].flags & FLAT)) shade(p->x / 2.f, p->y / 2.f, (p->x + pw(p)) / 2.f, (p->y + pl(p)) / 2.f + .08f);
        cur = ID(ID_ITEM, 0, i);
        lights(in); draw_piece(p, base(l) + .004f); lights(0);
    }
}

/* ---------------------------------------------------------------- the castle; its buildings are hollow when their front is away */
static void furnish(void (*m)(void), int r, float x, float y, float z, float s)     /* a piece of furniture, s times its size, its back to the wall at y */
{
    int k = 0;
    while (KIND[k].make != m) if (++k == NKIND) return;
    for (int i = 0; i < nbox[k]; i++) { Box b = boxes[k][r][i]; b.x0 *= s; b.x1 *= s; b.y0 *= s; b.y1 *= s; b.z0 *= s; b.z1 *= s; box3(&b, x, y, z); }
}
static void rooms3(const Box *b, float px, float py, int type)       /* the inside of one body of a building */
{
    float x0 = px + b->x0, x1 = px + b->x1, y0 = py + b->y0, y1 = py + b->y1, h = b->z1 - b->z0, t = .09f, xm = (x0 + x1) / 2, ym = (y0 + y1) / 2, r = (x1 - x0) / 2;
    int round = b->ball == TUBE, n = SDL_max(1, (int)lroundf(h / 1.2f)), barn = KIND[type].make == stalla, church = KIND[type].make == cappella;
    if (church) n = 1;
    float fh = h / n;
    Uint32 c = tint(b->c), in = barn ? 0xc98f55 : church ? 0xfbf3e2 : 0xf6e3c0;
    #define ROUND_(i) (i) * 2 * (float)M_PI / NS
    if (!round) {
        if (ex < x0) bricks(1, y0, y1, 0, h, x0, sh(c, 1.06f));
        if (ex > x1) bricks(1, y0, y1, 0, h, x1, c);
        left(x0, x0 + t, y1, 0, h, sh(c, 1.35f)); left(x1 - t, x1, y1, 0, h, sh(c, 1.35f));
    }
    lights(1);
    for (int l = 0; l < n; l++) {
        float z = l * fh, z1 = z + fh - .07f;
        Uint32 wall = l & 1 ? sh(in, .93f) : in;
        if (round) {
            for (int i = 0; i < NS; i++) {
                float a = ROUND_(i), e = ROUND_(i + 1), q = r - t;
                if (sinf((a + e) / 2) > .05f) continue;             /* the front half is away */
                quad(xm + q * cosf(a), ym + q * sinf(a), z, xm + q * cosf(e), ym + q * sinf(e), z, xm + q * cosf(e), ym + q * sinf(e), z1, xm + q * cosf(a), ym + q * sinf(a), z1, sh(wall, .8f + .2f * fabsf(sinf((a + e) / 2))));
            }
            for (int k = 0; k < 2; k++) {       /* half a disc: floor and ceiling */
                P2 p[NS];
                int m = 0;
                for (int i = NS / 2; i <= NS; i++) p[m++] = at3(xm + r * cosf(ROUND_(i)), ym + r * sinf(ROUND_(i)), k ? z1 : z + .01f);
                if (k ? z1 > ez : z < ez) poly(p, m, k ? 0xead9b8 : 0xc99a5c);
            }
            lights(0); left(x0, x1, ym, z1, z1 + .07f, sh(c, 1.35f)); left(x0, x0 + t, ym, z, z1, sh(c, 1.35f)); left(x1 - t, x1, ym, z, z1, sh(c, 1.35f)); lights(1);
            furnish(l == 0 ? barili : l + 1 == n ? letto : armi, l + 1 == n && l ? 1 : 0, xm - .45f, ym - r * .72f, z + .012f, l + 1 == n && l ? .6f : .8f);
            continue;
        }
        left(x0 + t, x1 - t, y0 + t, z, z1, wall);
        if (ex > x0 + t) right(x0 + t, y0, y1, z, z1, sh(wall, .86f));
        if (ex < x1 - t) right(x1 - t, y0, y1, z, z1, sh(wall, .9f));
        if (z < ez) { top(x0 + t, y0 + t, x1 - t, y1, z + .008f, barn ? 0xe6cf8f : church ? 0xe8ddf0 : 0xc99a5c); if (!barn) for (float q = y0 + t + .25f; q < y1; q += .3f) top(x0 + t, q, x1 - t, q + .03f, z + .009f, church ? 0xd3c4e2 : 0xad7f45); }
        if (z1 > ez) top(x0 + t, y0 + t, x1 - t, y1, z1, sh(in, .84f));
        lights(0); left(x0, x1, y1, z1, z1 + .07f, sh(c, 1.35f)); lights(1);
        float w = x1 - x0 - 2 * t, y = y0 + t + .02f, u = x0 + t, zz = z + .012f;
        if (barn) { furnish(cavallo, 0, u + .15f, y + .35f, zz, .9f); furnish(cavallo, 0, u + 1.15f, y + .3f, zz, .9f); continue; }
        if (church) { if (w > 1) { for (int i = 0; i < 3; i++) left(u + w * (.2f + .3f * i) - .1f, u + w * (.2f + .3f * i) + .1f, y - .015f, .45f, 1.05f, (Uint32[]){0x5fc8f5, 0xf078b4, 0xffc52b}[i] | LIT); furnish(panchina, 0, u + .1f, y + .45f, zz, .75f); furnish(torcia, 0, u + w - .45f, y + .1f, zz, .7f); } continue; }
        for (int i = 0; i < (int)(w / 1.1f); i++) if (l) { float q = u + (i + .5f) * w / (int)(w / 1.1f); left(q - .2f, q + .2f, y - .015f, z + .42f, z + .95f, DWOOD); left(q - .16f, q + .16f, y - .01f, z + .46f, z + .91f, 0x8fdcff | LIT); }
        if (l == 0 && w > 2) {                  /* the hall of the king */
            left(xm - .42f, xm + .42f, y - .015f, z + .1f, z1 - .06f, FLG); top(xm - .3f, y, xm + .3f, y1, z + .014f, 0xd8433c);
            furnish(trono, 0, xm - .25f, y + .05f, zz, 1); furnish(torcia, 0, xm - .95f, y + .02f, zz, .72f); furnish(torcia, 0, xm + .6f, y + .02f, zz, .72f);
            furnish(barili, 0, u + .05f, y + .1f, zz, .75f); furnish(armi, 0, u + w - .9f, y + .05f, zz, .8f);
        } else if (l == 0) { furnish(w > 1.4f ? armi : cassetti, 0, u + .1f, y + .03f, zz, .75f); if (w > 1.6f) furnish(barili, 0, u + w - .75f, y + .1f, zz, .65f); }
        else { furnish(letto, 0, u + .12f, y, zz, .68f); furnish(cassetti, 0, u + w - .85f, y, zz, .7f); if (w > 2.4f) furnish(comodino, 0, xm - .2f, y, zz, .9f); }
    }
    lights(0);
}
static void building3(int i)                    /* one of them, open at the front */
{
    const Piece *p = &vw.it[i];
    const Box *b = boxes[p->type][p->rot & 3];
    float x = p->x / 2.f, y = p->y / 2.f, back[4], x0[4], x1[4], hi[4];
    int body[4], n = 0;
    for (int j = 0; j < nbox[p->type] && n < 4; j++) if ((b[j].ball == BRICK || b[j].ball == TUBE || !b[j].ball) && b[j].z0 < .01f && b[j].z1 > .85f && b[j].x1 - b[j].x0 > .5f && b[j].y1 - b[j].y0 > .5f) { body[n] = j; back[n] = b[j].y1; x0[n] = b[j].x0; x1[n] = b[j].x1; hi[n++] = b[j].z1; }
    for (int j = 0; j < nbox[p->type]; j++) {
        int skip = 0;
        for (int k = 0; k < n; k++) skip |= j == body[k] || (b[j].y0 >= back[k] - .04f && b[j].y1 < back[k] + .12f && b[j].x1 > x0[k] && b[j].x0 < x1[k] && b[j].z0 < hi[k] - .01f);     /* doors and windows of the front */
        if (!skip) box3((Box *)&b[j], x, y, 0);
    }
    for (int k = 0; k < n; k++) rooms3(&b[body[k]], x, y, p->type);
}
static void castle3(void)
{
    castle_colours(); castle_ground();
    cur = 0;
    castle_land(turn, 0);
    for (int y = 0; y <= GY; y++) for (int x = 0; x <= GX; x++) for (int v = 0; v < 2; v++) if (cwall(v, x, y)) {
        Uint32 key = wall_key(ID(v ? ID_V : ID_H, 0, y * (GX + v) + x));
        if (is_gone(key) || key != ID(v ? ID_V : ID_H, 0, y * (GX + v) + x)) continue;        /* the whole wall at its first piece: no joints */
        int n = 1;
        while (wall_at(v, 0, x + n * !v, y + n * v) && !node_at(x + n * !v, y + n * v)) n++;
        float a = node_half(x, y) * .9f, b = node_half(x + n * !v, y + n * v) * .9f, r[4] = {v ? x - .25f : x + a, v ? y + a : y - .25f, v ? x + .25f : x + n - b, v ? y + n - b : y + .25f};
        turn_rect(r, turn);
        cur = key; wall_part(v ^ (turn & 1), r[0], r[1], r[2], r[3]);
    }
    for (int y = 1; y < GY; y++) for (int x = 1; x < GX; x++) {
        int n = node_at(x, y), v = cwall(1, x, y) ^ (turn & 1);
        float a = x, b = y;
        if (!n || is_gone(ID(ID_NODE, 0, y * (GX + 1) + x))) continue;
        turn_point(&a, &b, turn);
        cur = ID(ID_NODE, 0, y * (GX + 1) + x);
        if (n == BARE) block(a - .25f, b - .25f, a + .25f, b + .25f, 0, 1.6f, STO); else if (n >= GATE0) gate(a, b, v, n - GATE0); else tower(a, b, n - 1);
    }
    for (int i = 0; i < ho.n; i++) {
        if (is_gone(ID(ID_ITEM, 0, i)) || in_face(&vw.it[i])) continue;
        cur = ID(ID_ITEM, 0, i);
        if (is_gone(ID(ID_INSIDE, 0, i))) building3(i); else draw_piece(&vw.it[i], .004f);
    }
}

/* ---------------------------------------------------------------- where one stands */
static void foto_box(void)
{
    float x0 = 99, y0 = 99, x1 = -1, y1 = -1, hi = 2;
    for (int y = 0; y < vw.ny; y++) for (int x = 0; x < vw.nx; x++) if (vr(0, x, y) || vr(1, x, y) || vb(x, y)) {
        x0 = SDL_min(x0, x); y0 = SDL_min(y0, y); x1 = SDL_max(x1, x + 1); y1 = SDL_max(y1, y + 1);
        hi = SDL_max(hi, vr(1, x, y) ? 5 : 3.3f);
    }
    if (castle()) for (int y = 1; y < GY; y++) for (int x = 1; x < GX; x++) if (arms(x, y) || node_at(x, y)) {
        float a = x, b = y;
        turn_point(&a, &b, turn);
        x0 = SDL_min(x0, a); y0 = SDL_min(y0, b); x1 = SDL_max(x1, a); y1 = SDL_max(y1, b);
        hi = 4.9f;
    }
    if (x1 < 0) for (int i = 0; i < ho.n; i++) { Piece *p = &vw.it[i]; x0 = SDL_min(x0, p->x / 2.f); y0 = SDL_min(y0, p->y / 2.f); x1 = SDL_max(x1, (p->x + pw(p)) / 2.f); y1 = SDL_max(y1, (p->y + pl(p)) / 2.f); hi = SDL_max(hi, tall[p->type]); }
    if (x1 < 0) { x0 = 4; y0 = 4; x1 = 14; y1 = 9; }
    fb[0] = (int)floorf(x0); fb[1] = (int)floorf(y0); fb[2] = (int)ceilf(x1); fb[3] = (int)ceilf(y1);
    fhigh = hi;
}
#define HOR0 262.f                              /* the horizon in the view */
static void foto_stand(void)                    /* in front of the middle, so far that the roof is in the picture */
{
    int was = turn;
    turn = fdir; turn_house(&vw, turn); foto_box(); turn = was;
    fdist = SDL_max(8.6f, FOCUS * (fhigh - EYE) / (HOR0 - 14));
    fx = fx_to = (fb[0] + fb[2]) / 2.f; fy_ = fy_to = fb[3] + fdist; fzoom = 1; fhor = HOR0; dirty = 1;
}
static void foto_limit(void)
{
    fx_to = SDL_clamp(fx_to, fb[0] - 4.f, fb[2] + 4.f); fy_to = SDL_clamp(fy_to, fb[1] + 1.6f, fb[3] + fdist * 1.5f);
    fhor = SDL_clamp(fhor, FH * .3f, HOR0 + (HOR0 - 20) * (fzoom - 1) + 60);
}
static int foto_moving(void) { return foto && !fshown && (fabsf(fx - fx_to) > .004f || fabsf(fy_ - fy_to) > .004f || (fk == 1 && !fgrab)); }
static int foto_step(void)                      /* glides to where one wants to be; quick and rough on the way, fine when standing */
{
    static Uint32 last;
    Uint32 t = SDL_GetTicks();
    if (!foto || fshown) { last = t; return 0; }
    if (fabsf(fx - fx_to) > .004f || fabsf(fy_ - fy_to) > .004f) {
        float k = SDL_min(1.f, SDL_min(t - last, 60u) / 130.f);
        fx = fabsf(fx_to - fx) < .02f ? fx_to : fx + (fx_to - fx) * k; fy_ = fabsf(fy_to - fy_) < .02f ? fy_to : fy_ + (fy_to - fy_) * k;
        last = t; dirty = 1; fk = 1;
        return 1;
    }
    last = t;
    if (fk == 1 && !fgrab) { fk = 2; dirty = 1; return 1; }
    return 0;
}
static void foto_scene(int k, int h, int up)    /* k: twice as large for smooth edges; h: rows, up: how many of them above the view */
{
    int was = turn;
    turn = fdir; ids = 0; iso = 1;
    turn_house(&vw, turn);
    GW = W * k; GH = h * k; gf = FOCUS * fzoom * k; gcx = W / 2.f * k; ghor = (fhor + up) * k;
    ex = fx; ey = fy_; ez = EYE; T = 48;
    pro = 1; dim = 0;
    backdrop(k);
    dim = fsky == S_SUNSET ? 1 : fsky == S_NIGHT ? 2 : 0;
    if (castle()) castle_ground();
    meadow();
    if (castle()) castle3(); else house3();
    pro = dim = 0; turn = was;
}
static SDL_Surface *foto_pixels(SDL_Surface *s, int h, int k)
{
    if (s && s->h != h) { SDL_FreeSurface(s); s = NULL; }
    if (!s) s = SDL_CreateRGBSurfaceWithFormat(0, W, h, 32, SDL_PIXELFORMAT_ARGB8888);
    for (int y = 0; s && y < h; y++) {
        Uint32 *a = gpix + y * k * GW, *b = a + GW, *o = (Uint32 *)((Uint8 *)s->pixels + y * s->pitch);
        if (k == 1) for (int x = 0; x < W; x++) o[x] = a[x] | 0xff000000;
        else for (int x = 0; x < W; x++, a += 2, b += 2)
            o[x] = 0xff000000 | ((((a[0] & 0xff00ff) + (a[1] & 0xff00ff) + (b[0] & 0xff00ff) + (b[1] & 0xff00ff) + 0x20002) >> 2) & 0xff00ff)
                 | ((((a[0] & 0xff00) + (a[1] & 0xff00) + (b[0] & 0xff00) + (b[1] & 0xff00) + 0x200) >> 2) & 0xff00);
    }
    return s;
}
static int foto_take(void)
{
    static SDL_Surface *o;
    foto_scene(2, PHOTO_H, PHOTO_UP);
    if (!(o = foto_pixels(o, PHOTO_H, 2))) return 0;
    free_name(fname, sizeof fname, castle() ? "Foto castello" : "Foto casa", "png");
    int ok = save_work(o, fname, (Uint8[4]){1, (Uint8)castle(), 0, 0}, 4, FONDO);
    SDL_FreeSurface(fshot); fshot = ok ? smaller(o, 400, 240) : NULL;
    dirty = 1;
    return ok;
}
static void foto_open(int on)
{
    static House seen;
    if (on && empty()) { say(castle() ? "Prima disegna le mura!" : "Prima disegna una stanza!"); return; }
    foto = on; dirty = 1; fshown = fgrab = 0; sel = -1; inhand = picking = 0; fold = -1;
    if (!on) return;
    if (memcmp(&seen, &ho, sizeof ho)) { all_back(); seen = ho; fdir = 0; foto_stand(); }       /* another building: everything is there */
    fk = 1;
}
static void foto_turn(int d) { fdir = (fdir + d) & 3; foto_stand(); fk = 1; }
static void foto_zoom(float k, int here)        /* what is under the pointer stays there */
{
    float n = SDL_clamp(fzoom * k, 1, 6), u = here ? mx - W / 2.f : 0, v = here ? my - FY : FH * .45f, far = SDL_max(2, fy_ - fb[3]);
    if (n == fzoom) return;
    fx += u * far / FOCUS * (1 / fzoom - 1 / n); fx_to = fx;
    fhor = v - (v - fhor) * n / fzoom; fzoom = n;
    if (n == 1) fhor = HOR0;
    foto_limit(); fx = fx_to; dirty = 1; fk = 1;
}
static void foto_front(void)                    /* everything that stands in front, in one go */
{
    int was = turn;
    turn = fdir; turn_house(&vw, turn);
    if (!castle()) for (int l = 0; l < 2; l++) for (int x = 0; x < vw.nx; x++) for (int y = vw.ny; y; y--) if (vr(l, x, y - 1)) { if (vw.h[l][y][x]) take_away(wall_key(vw.hid[l][y][x])); break; }
    if (castle()) {
        int best[GM + 1], kx[GM + 1], ky[GM + 1], kv = turn & 1;
        for (int i = 0; i <= GM; i++) best[i] = -1;
        for (int y = 0; y <= GY; y++) for (int x = 0; x <= GX; x++) if (cwall(kv, x, y)) {       /* the walls that run from left to right as seen from here */
            float a = x + (kv ? 0 : .5f), b = y + (kv ? .5f : 0);
            turn_point(&a, &b, turn);
            int c = SDL_clamp((int)a, 0, GM), d = (int)lroundf(b);
            if (d > best[c]) { best[c] = d; kx[c] = x; ky[c] = y; }
        }
        for (int c = 0; c <= GM; c++) if (best[c] >= 0) {
            take_away(wall_key(ID(kv ? ID_V : ID_H, 0, ky[c] * (GX + kv) + kx[c])));
            for (int s = 0; s < 2; s++) { int x = kx[c] + (kv ? 0 : s), y = ky[c] + (kv ? s : 0), n = node_at(x, y); if (n >= GATE0 && n < BARE) take_away(ID(ID_NODE, 0, y * (GX + 1) + x)); }
        }
        for (int i = 0; i < ho.n; i++) if (can_open(ho.it[i].type)) take_away(ID(ID_INSIDE, 0, i));
    }
    turn = was; dirty = 1;
}
static Uint32 foto_under(void)                  /* the thing under the pointer */
{
    if (mx < 0 || mx >= W || my < FY || my >= FY + FH || !GW) return 0;
    int k = GW / W, x = mx * k, y = (my - FY) * k;
    return y < GH ? gid[y * GW + x] : 0;
}
static int foto_new_thing(int on)               /* the pointer went to another thing (on a button: to none) */
{
    static Uint32 last;
    Uint32 k = on >= 0 || fshown ? 0 : foto_under(), was = last;
    last = k;
    return k != was;
}
static void foto_click(Uint32 k)
{
    if (!k) return;
    int i = k & 0xffff;
    take_away(k >> 24 == ID_ITEM && castle() && can_open(ho.it[i].type) && !is_gone(ID(ID_INSIDE, 0, i)) ? ID(ID_INSIDE, 0, i) : k);
    dirty = 1;
}

/* ---------------------------------------------------------------- the page */
static void camera(int x, int y, Uint32 c, Uint32 back)         /* 24 x 18 */
{
    rbox(x, y + 3, 24, 16, 4, c); box(scr, (SDL_Rect){x + 8, y, 8, 4}, c);
    disc(scr, x + 11.5, y + 10.5, 5, back); disc(scr, x + 11.5, y + 10.5, 2.4, c);
}
static void walk_arrow(int d)
{
    int x = d > 0 ? W - 32 : 32, cy = FY + FH / 2, h = is_hover();
    disc(scr, x, cy, h ? 27 : 24, SUN);
    for (int i = -9; i <= 9; i++) box(scr, (SDL_Rect){x + d * (5 - abs(i)) - 3, cy + i, 6, 1}, NIGHT);
    add(K_WALK, d, (SDL_Rect){x - 26, cy - 34, 52, 68});
}
static void frame_thing(Uint32 k)               /* white corners around it, as around an animal in Animali, and its name */
{
    int x0 = W, y0 = FH, x1 = -1, y1 = -1, s = GW / W;
    for (int y = 0; y < FH; y += 2) for (int x = 0; x < W; x += 2) if (gid[y * s * GW + x * s] == k) { x0 = SDL_min(x0, x); x1 = SDL_max(x1, x); y0 = SDL_min(y0, y); y1 = SDL_max(y1, y); }
    if (x1 < 0) return;
    for (int y = y0; y <= SDL_min(y1 + 1, FH - 1); y++) {
        Uint32 *o = (Uint32 *)((Uint8 *)scr->pixels + (y + FY) * scr->pitch), *g = gid + y * s * GW;
        if (scr->format->BytesPerPixel == 4) for (int x = x0; x <= SDL_min(x1 + 1, W - 1); x++) if (g[x * s] == k) { Uint32 c = o[x]; o[x] = c + (((0xffffff - (c & 0xffffff)) >> 2) & 0x3f3f3f); }
    }
    x0 = SDL_max(x0 - 5, 2); y0 = SDL_max(y0 - 5, 2) + FY; x1 = SDL_min(x1 + 6, W - 3); y1 = SDL_min(y1 + 6, FH - 3) + FY;
    int q = SDL_min(22, SDL_min(x1 - x0, y1 - y0) / 3 + 3);
    for (int i = 0; i < 4; i++) { int x = i & 1 ? x1 : x0, y = i & 2 ? y1 : y0; box(scr, (SDL_Rect){i & 1 ? x - q : x, i & 2 ? y - 4 : y, q, 4}, 0xffffff); box(scr, (SDL_Rect){i & 1 ? x - 4 : x, i & 2 ? y - q : y, 4, q}, 0xffffff); }
    char line[80];
    int w, open = k >> 24 == ID_ITEM && castle() && can_open(ho.it[k & 0xffff].type) && !is_gone(ID(ID_INSIDE, 0, k & 0xffff));
    snprintf(line, sizeof line, "%s: clicca per %s", thing_name(k), open ? "aprire" : "togliere");
    TTF_SizeUTF8(f15, line, &w, NULL);
    int x = SDL_clamp((x0 + x1) / 2 - w / 2 - 12, 66, W - 90 - w), y = y0 > FY + 40 ? y0 - 32 : y0 + 10;
    rbox(x, y, w + 24, 27, 13, NIGHT); text(f15, line, x + 12, y + 4, WHITE, 0, 0);
}
static const char *foto_side(void) { return (const char *[]){"Davanti", "Lato destro", "Dietro", "Lato sinistro"}[fdir]; }
#define CHIPX 452
static void draw_foto(void)
{
    if (dirty) {
        Uint32 t = SDL_GetTicks();
        foto_scene(fk, FH, 0);
        fview = foto_pixels(fview, FH, fk);
        dirty = 0;
        t = SDL_GetTicks() - t;
        if (getenv("EEE_TIMES")) { printf("photo drawn in %u ms, %s\n", t, fk > 1 ? "fine" : "moving"); fflush(stdout); }
    }
    SDL_FillRect(scr, NULL, rgb(scr, NIGHT));
    button(B_INDIETRO, 20, 10, 1);
    text(f28, "Foto", 204, 14, WHITE, 0, 0);
    for (int i = 0; i < NSKY; i++) {            /* the sky */
        static const Uint32 C[NSKY][2] = {{0x7cc8ff, 0x8fdc6f}, {0xff9f7a, 0xc9b566}, {0x232058, 0x35586a}, {0xffffff, 0xffffff}};
        int x = 336 + i * 54, y = 11;
        if (fsky == i || is_hover()) rbox(x - 3, y - 3, 50, 46, 13, fsky == i ? SUN : MAUVE);
        rbox(x, y, 44, 40, 10, C[i][0]);
        if (i < 3) { rbox(x, y + 22, 44, 18, 10, C[i][1]); box(scr, (SDL_Rect){x, y + 22, 44, 8}, C[i][1]); disc(scr, x + 30, y + 11, 5, i == 1 ? 0xfff0b0 : i ? 0xfff2c4 : SUN); if (i == 2) disc(scr, x + 27, y + 9, 4, C[2][0]); }
        add(K_SKY, i, (SDL_Rect){x - 2, y - 2, 48, 44});
    }
    if (is_hover()) rbox(599, 7, 186, 50, 25, 0xffffff);
    rbox(602, 10, 180, 44, 22, SUN); camera(620, 22, NIGHT, SUN); text(f18, "Fai la foto", 654, 21, DARK, 0, 0);
    add(K_SHOOT, 0, (SDL_Rect){602, 10, 180, 44});
    SDL_BlitSurface(fview, NULL, scr, &(SDL_Rect){0, FY, 0, 0});
    if (!fshown) {
        int h = at(mx, my);
        if (fx_to > fb[0] - 3.9f) walk_arrow(-1); else add(K_WALK, -1, (SDL_Rect){-9, -9, 1, 1});
        if (fx_to < fb[2] + 3.9f) walk_arrow(1); else add(K_WALK, 1, (SDL_Rect){-9, -9, 1, 1});
        Uint32 k = fgrab || h >= 0 || at(mx, my) >= 0 ? 0 : foto_under();
        if (k) { frame_thing(k); walk_arrow(-1); walk_arrow(1); }
        else if (!ngone && !fmoved) { const char *s = "Clicca su un muro o su una cosa per toglierla dalla foto."; int w; TTF_SizeUTF8(f15, s, &w, NULL); rbox(W / 2 - w / 2 - 14, FY + FH - 36, w + 28, 28, 14, NIGHT); text(f15, s, W / 2, FY + FH - 31, WHITE, 1, 0); }
    }
    int y = FY + FH + 7;                        /* under the picture: which side, how near, what was taken away */
    rbox(8, y, 200, 42, 21, PLUM);
    for (int i = 0; i < 2; i++) { int u = i ? 166 : 8; disc(scr, u + 20.5, y + 20.5, 21, is_hover() ? 0xffffff : 0xe6dcf3); put(spin[i], scr, u + 3, y + 3); add(K_AROUND, i ? 1 : -1, (SDL_Rect){u, y, 42, 42}); }
    text(f15, foto_side(), 108, y + 12, WHITE, 1, 112);
    for (int i = 0; i < 2; i++) {
        int cx = 236 + i * 44, cy = y + 21, on = i ? fzoom < 5.99f : fzoom > 1.001f;
        disc(scr, cx - .5, cy - .5, 19, on && is_hover() ? MAUVE : PLUM);
        box(scr, (SDL_Rect){cx - 8, cy - 2, 16, 4}, on ? 0xffffff : 0x8a68a8);
        if (i) box(scr, (SDL_Rect){cx - 2, cy - 8, 4, 16}, on ? 0xffffff : 0x8a68a8);
        add(on ? K_ZOOM : K_NONE, i ? 1 : -1, (SDL_Rect){cx - 21, cy - 21, 42, 42});
    }
    pill(312, y + 1, 126, 40, "Apri davanti", 0, K_OPEN, 0, PLUM);
    if (!ngone) text(f13, "Qui restano le cose che togli.", CHIPX + 8, y + 13, LILAC, 0, 0);
    else {
        int room_ = 5, from = SDL_max(0, ngone - room_);
        for (int i = from, x = CHIPX; i < ngone; i++, x += 47) {
            if (!gone[i].pic) gone[i].pic = thing_pic(gone[i].key);
            rbox(x, y - 1, 44, 44, 10, is_hover() ? 0xffffff : 0xfde3c8);
            if (gone[i].pic) put(gone[i].pic, scr, x + 22 - gone[i].pic->w / 2, y + 21 - gone[i].pic->h / 2);
            add(K_CHIP, i, (SDL_Rect){x, y - 1, 44, 44});
        }
        pill(CHIPX + 240, y + 1, 102, 40, "Rimetti", 0, K_ALLBACK, 0, PLUM);
    }
    if (fshown) {                               /* the photo that was just taken */
        box(scr, (SDL_Rect){0, FY, W, H - FY}, NIGHT);
        nitems = 0;
        rbox(W / 2 - 212, FY + 8, 424, 258, 16, 0xffffff);
        if (fshot) put(fshot, scr, W / 2 - fshot->w / 2, FY + 20);
        char s[80]; snprintf(s, sizeof s, "%s", fname); nome_corto(s);
        text(f20, s, W / 2, FY + 274, WHITE, 1, 0);
        text(f15, "È in I miei lavori. Vuoi farne lo sfondo di una storia?", W / 2, FY + 303, LILAC, 1, 0);
        text(f15, "Apri Disegno, Cartoni o Fumetti: Sfondo, poi I miei lavori.", W / 2, FY + 324, LILAC, 1, 0);
        pill(W / 2 - 60, FY + 354, 120, 40, "Va bene", 1, K_SHOTOK, 0, SUN);
    }
    draw_toast(W / 2, 380);
    SDL_UpdateWindowSurface(win);
}
static void foto_walk(float m) { fx_to += m / fzoom; foto_limit(); fmoved = 1; }
static void foto_press(Item it)
{
    switch (it.kind) {
    case K_SHOOT:
        box(scr, (SDL_Rect){0, FY, W, FH}, 0xffffff); SDL_UpdateWindowSurface(win);       /* the flash */
        if (foto_take()) fshown = 1; else say(FULL);
        break;
    case K_CHIP: put_back(it.arg); dirty = 1; break;
    case K_ALLBACK: all_back(); dirty = 1; break;
    case K_OPEN: foto_front(); break;
    case K_SKY: fsky = it.arg; dirty = 1; break;
    case K_AROUND: foto_turn(it.arg); break;
    case K_ZOOM: foto_zoom(it.arg > 0 ? 1.35f : 1 / 1.35f, 0); break;
    case K_WALK: foto_walk(it.arg * 3); break;
    case K_SHOTOK: fshown = 0; break;
    case K_BTN: if (it.arg == B_INDIETRO) { if (fshown) fshown = 0; else foto_open(0); } break;
    }
}
static int foto_key(SDL_KeyboardEvent *k)
{
    SDL_Keycode s = k->keysym.sym;
    int u = (s == SDLK_RIGHT) - (s == SDLK_LEFT), v = (s == SDLK_DOWN) - (s == SDLK_UP);
    if (fshown) { if ((s == SDLK_ESCAPE || s == SDLK_RETURN || s == SDLK_KP_ENTER) && !k->repeat) fshown = 0; return 1; }
    if (u) foto_walk(u);
    else if (v) { fy_to += v * .6f; foto_limit(); fmoved = 1; }
    else if (s == SDLK_PLUS || s == SDLK_KP_PLUS) foto_zoom(1.35f, 0);
    else if (s == SDLK_MINUS || s == SDLK_KP_MINUS) foto_zoom(1 / 1.35f, 0);
    else if (k->repeat) return 1;
    else if (s == SDLK_ESCAPE) foto_open(0);
    else if (s == SDLK_r) foto_turn(k->keysym.mod & KMOD_SHIFT ? -1 : 1);
    else if (s == SDLK_t) foto_front();
    else if (s == SDLK_z && k->keysym.mod & KMOD_CTRL) { if (ngone) put_back(ngone - 1); dirty = 1; }
    else if (s == SDLK_RETURN || s == SDLK_KP_ENTER) foto_press((Item){{0, 0, 0, 0}, K_SHOOT, 0});
    return 1;
}
static void foto_mouse(SDL_Event *e, int i)     /* i: what is under the pointer */
{
    static int x_, y_;
    static float ax, ah;
    static Uint32 what;
    if (e->type == SDL_MOUSEBUTTONDOWN && !fgrab) {
        if (i >= 0) { if (e->button.button == SDL_BUTTON_LEFT) foto_press(items[i]); return; }
        if (!fshown && (e->button.button == SDL_BUTTON_LEFT || e->button.button == SDL_BUTTON_RIGHT) && my >= FY && my < FY + FH) { fgrab = e->button.button; x_ = mx; y_ = my; ax = fx; ah = fhor; what = fgrab == SDL_BUTTON_LEFT ? foto_under() : 0; }
    } else if (e->type == SDL_MOUSEBUTTONUP && e->button.button == fgrab) { if (what && fgrab == SDL_BUTTON_LEFT) foto_click(what); fgrab = 0; what = 0; }
    else if (e->type == SDL_MOUSEMOTION && fgrab) {
        if (abs(mx - x_) + abs(my - y_) > 8) { what = 0; fmoved = 1; }
        if (what || (abs(mx - x_) + abs(my - y_) <= 8 && fx == ax)) return;
        fx_to = ax - (mx - x_) * SDL_max(2, fy_ - fb[3]) / (FOCUS * fzoom);
        if (fzoom > 1) fhor = ah + my - y_;
        foto_limit(); fx = fx_to; dirty = 1; fk = 1;
    }
    else if (e->type == SDL_MOUSEWHEEL && !fshown && !fgrab && e->wheel.y) foto_zoom(e->wheel.y > 0 ? 1.2f : 1 / 1.2f, 1);
}
static void foto_help(void)
{
    if (fshown) { aiuto_say("La tua foto è salvata. Per usarla apri Disegno, Cartoni o Fumetti: Sfondo, poi I miei lavori."); return; }
    aiuto_first("foto");
    aiuto_say(castle() ? "Sei davanti al tuo castello. Prepara la scena e fai una foto." : "Sei davanti alla tua casa. Prepara la scena e fai una foto.");
    aiuto_item(K_WALK, 1, "Cammina a destra e a sinistra, oppure trascina la scena.");
    aiuto_area(140, FY + 40, 520, 250, castle() ? "Clicca su un muro, una torre o una persona per toglierli. I palazzi prima si aprono: così vedi le stanze." : "Clicca su un muro, sul tetto o su un mobile per toglierlo: così vedi dentro.");
    aiuto_item(K_OPEN, 0, "Con un clic toglie tutti i muri davanti.");
    aiuto_area(CHIPX, FY + FH + 4, 340, 50, "Qui trovi le cose che hai tolto: clicca per rimetterle.");
    aiuto_item(K_AROUND, -1, "Guarda da un altro lato.");
    aiuto_item(K_SKY, -1, "Scegli il cielo: giorno, tramonto o notte. Il bianco serve per ritagliare.");
    aiuto_item(K_SHOOT, 0, "Fai la foto! Poi aprila in Disegno, Cartoni o Fumetti: Sfondo, poi I miei lavori.");
    aiuto_key("Frecce", "cammini: di lato, avanti e indietro"); aiuto_key("Trascina", "sposta quello che vedi"); aiuto_key("Rotella, + e −", "più vicino o più lontano");
    aiuto_key("T", "apre davanti"); aiuto_key("R", "un altro lato"); aiuto_key("Ctrl + Z", "rimette l'ultima cosa"); aiuto_key("Invio", "fa la foto"); aiuto_key("Esc", "torna a costruire");
}
static int foto_cards(Item t)
{
    static const char *SK[NSKY] = {"Giorno", "Tramonto", "Notte", "Bianco"};
    if (t.kind == K_OPEN) aiuto_card(t.r, NULL, "Apri davanti", "Toglie tutti i muri davanti e vedi dentro", "T");
    else if (t.kind == K_AROUND) aiuto_card(t.r, NULL, "Un altro lato", "Davanti, di lato, dietro", "R");
    else if (t.kind == K_SHOOT) aiuto_card(t.r, NULL, "Fai la foto", "La salva in I miei lavori", "Invio");
    else if (t.kind == K_SKY) aiuto_card(t.r, NULL, SK[t.arg], t.arg == S_WHITE ? "Per ritagliare la costruzione" : t.arg == S_NIGHT ? "Con le finestre accese" : "Lo sfondo della foto", NULL);
    else if (t.kind == K_CHIP) aiuto_card(t.r, NULL, thing_name(gone[t.arg].key), "Clicca per rimettere", NULL);
    else if (t.kind == K_ALLBACK) aiuto_card(t.r, NULL, "Rimetti", "Rimette tutto quello che hai tolto", NULL);
    else if (t.kind == K_ZOOM) aiuto_card(t.r, NULL, t.arg > 0 ? "Più vicino" : "Più lontano", "Va bene anche la rotella", t.arg > 0 ? "+" : "−");
    else return 0;
    return 1;
}
