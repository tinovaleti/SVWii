/* Sonido: lee los bancos XACT de la copia de cada persona y escribe lo que lee el port en Wii.
 * Mismo resultado que sonido.c, el conversor de computadora, pero cada onda pasa de a pedazos: lee,
 * decodifica, cambia la frecuencia y comprime sin tenerla entera en memoria. */
#include "comun.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define BLOCK 512
#define PER_BLOCK 1017            /* muestras por bloque: 1 en la cabecera y 1016 de 4 bits */
#define LONG_SECONDS 20.0
#define SHORT_RATE 24000
#define LONG_RATE 32000
#define MAXN 8192

static jmp_buf salir;
#define MAL(...) do { fallo(__VA_ARGS__); longjmp(salir, 1); } while (0)
typedef struct { uint8_t *p; size_t n; } Buf;
static Buf load(const char *dir, const char *name) {
    char path[1024]; snprintf(path, sizeof path, "%s/%s", dir, name);
    FILE *f = fopen(path, "rb"); Buf b = {0};
    if (!f) MAL("Falta %s", name);
    fseek(f, 0, SEEK_END); b.n = ftell(f); rewind(f); b.p = malloc(b.n + 1);
    size_t k = b.p ? fread(b.p, 1, b.n, f) : 0; fclose(f);
    if (k != b.n || !b.p) MAL("No pude leer %s", name);
    b.p[b.n] = 0;      /* los nombres se leen hasta su cero final */
    return b;
}
static const uint8_t *at(const Buf *b, size_t o, size_t n) { if (o > b->n || n > b->n - o) MAL("Sonido cortado o de otra version"); return b->p + o; }
static unsigned u8(const Buf *b, size_t o) { return *at(b, o, 1); }
static unsigned u16(const Buf *b, size_t o) { const uint8_t *p = at(b, o, 2); return p[0] | p[1] << 8; }
static int s16(const Buf *b, size_t o) { return (int16_t)u16(b, o); }
static uint32_t u32(const Buf *b, size_t o) { return u16(b, o) | (uint32_t)u16(b, o + 2) << 16; }
static float f32(const Buf *b, size_t o) { uint32_t v = u32(b, o); float f; memcpy(&f, &v, 4); return f; }

/* El volumen de XACT es un byte sobre una curva de decibeles. Se guarda en centesimas de dB. */
static int volume_cb(unsigned v) {
    double db = (-96.0 - 67.7385212334047) / (1 + pow(v / 80.1748600297963, 0.432254984608615)) + 67.7385212334047;
    return (int)lround(db * 100);
}
static uint32_t hash(const char *s) { uint32_t h = 2166136261u; for (; *s; s++) h = (h ^ (uint8_t)*s) * 16777619u; return h; }

typedef struct { uint32_t offset, samples; uint16_t rate; uint8_t ch, file;      /* file: 0 = efectos.bin */
    uint32_t pos, len, frames; uint16_t align; uint8_t bank, tag, bits, sch; uint32_t from; } Wave;   /* lo que hace falta para leerla */
typedef struct { uint32_t hash; uint16_t var; uint8_t nvar, type, limit, behavior; uint16_t fadeout; } Cue;
typedef struct { uint16_t id; uint8_t lo, hi; } Pick;             /* sonido o pista, con su peso */
typedef struct { int16_t vol, pitch; uint16_t ev; uint8_t nev, cat, nrpc, rpc[3]; } Sound;
typedef struct { uint16_t time, rnd, trk; uint8_t ntrk, type, loop, pad; int16_t v0, v1, p0, p1; } Event;
/* Lo grande se pide solo mientras dura la instalacion: despues esa memoria es del juego. */
enum { IN = 65536, VENT = 8192 };
static struct { Wave waves[MAXN]; Cue cues[MAXN]; Pick vars[MAXN], tracks[MAXN]; Sound sounds[MAXN]; Event events[MAXN]; uint32_t sound_off[MAXN];
    float vent[2][VENT + 4096]; int16_t pcmbuf[8192]; uint8_t inbuf[IN], outbuf[65536]; } *G;
#define waves G->waves
#define cues G->cues
#define vars G->vars
#define tracks G->tracks
#define sounds G->sounds
#define events G->events
#define sound_off G->sound_off
#define vent G->vent
#define pcmbuf G->pcmbuf
#define inbuf G->inbuf
#define outbuf G->outbuf
static int nw, nc, nv, ns, ne, nt, bank_base[8], nbank, skipped[32], filters, unused;
static uint32_t rpc_off[256]; static int nrpc, rpc_param[256];

/* ---- XWB ---- */
static const int adapt[16] = {230,230,230,230,307,409,512,614,768,614,512,409,307,230,230,230};
static const int c1[7] = {256,512,0,192,240,460,392}, c2[7] = {0,-256,0,64,0,-208,-232};
static inline int clip16(int v) { return v < -32768 ? -32768 : v > 32767 ? 32767 : v; }
/* Una onda que se va decodificando. */
typedef struct {
    FILE *f; const Wave *w; uint32_t left, frames; int16_t *pcm; uint32_t have, got;   /* got: cuadros ya entregados */
    uint8_t *in; uint32_t ip, in_n;
} Onda;
static const uint8_t *tomar(Onda *o, uint32_t n) {
    if (o->in_n - o->ip < n) {
        memmove(inbuf, inbuf + o->ip, o->in_n - o->ip); o->in_n -= o->ip; o->ip = 0;
        uint32_t k = IN - o->in_n; if (k > o->left) k = o->left;
        if (k && fread(inbuf + o->in_n, 1, k, o->f) != k) MAL("No pude leer un banco de sonido");
        o->left -= k; o->in_n += k;
    }
    if (o->in_n - o->ip < n) return NULL;
    const uint8_t *p = inbuf + o->ip; o->ip += n; return p;
}
/* Decodifica el pedazo siguiente en pcmbuf; devuelve cuadros, 0 al final. */
static uint32_t pedazo(Onda *o) {
    const Wave *w = o->w; int ch = w->sch; uint32_t k = 0; int16_t *out = pcmbuf;
    if (w->tag == 0) {
        uint32_t fb = ch * (w->bits ? 2 : 1), quedan = (o->left + o->in_n - o->ip) / fb; k = 2048 < quedan ? 2048 : quedan;
        if (!k) return 0;
        const uint8_t *d = tomar(o, k * fb);
        for (uint32_t i = 0; i < k * ch; i++) out[i] = w->bits ? (int16_t)(d[2 * i] | d[2 * i + 1] << 8) : (d[i] - 128) << 8;
    } else {
        uint32_t ba = (w->align + 22) * ch, quedan = o->left + o->in_n - o->ip, len = quedan < ba ? quedan : ba;
        if (len < (uint32_t)7 * ch) return 0;
        const uint8_t *p = tomar(o, len); int pr[2], de[2], a[2], z[2];
        for (int c = 0; c < ch; c++) { pr[c] = p[c] > 6 ? 0 : p[c]; de[c] = (int16_t)(p[ch + 2 * c] | p[ch + 2 * c + 1] << 8); a[c] = (int16_t)(p[3 * ch + 2 * c] | p[3 * ch + 2 * c + 1] << 8); z[c] = (int16_t)(p[5 * ch + 2 * c] | p[5 * ch + 2 * c + 1] << 8); }
        for (int c = 0; c < ch; c++) { out[c] = z[c]; out[ch + c] = a[c]; }
        uint32_t i = 2 * ch; int c = 0;
        for (uint32_t q = 7 * ch; q < len; q++) for (int h = 1; h >= 0; h--, i++) {
            int nib = h ? p[q] >> 4 : p[q] & 15, s = nib > 7 ? nib - 16 : nib;
            int v = clip16((a[c] * c1[pr[c]] + z[c] * c2[pr[c]]) / 256 + s * de[c]);
            z[c] = a[c]; a[c] = v; de[c] = adapt[nib] * de[c] / 256; if (de[c] < 16) de[c] = 16;
            out[i] = v; if (++c == ch) c = 0;
        }
        k = i / ch;
    }
    if (k > w->frames - o->got) k = w->frames - o->got;
    o->got += k; return k;
}
/* Cuadros de una onda, sin decodificarla. */
static uint32_t contar(uint32_t n, int tag, int bits, int ch, int align) {
    if (tag == 0) return n / (ch * (bits ? 2 : 1));
    uint32_t ba = (align + 22) * ch, per = (ba - 7 * ch) * 2 / ch + 2, r = n % ba;
    return n / ba * per + (r >= (uint32_t)7 * ch ? (r - 7 * ch) * 2 / ch + 2 : 0);
}
static const int step_t[89] = {7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767};
static const int idx_t[8] = {-1,-1,-1,-1,2,4,6,8};
static size_t outn; static FILE *outf;
static void vaciar(void) { if (outn && fwrite(outbuf, 1, outn, outf) != outn) MAL("No pude escribir el sonido: la SD puede estar llena"); outn = 0; }
static void comprimir(const int16_t *s, int c, int *idx) {
    if (outn == sizeof outbuf) vaciar();
    uint8_t *o = outbuf + outn; outn += BLOCK; memset(o, 0, BLOCK);
    int pred = s[0], ix = idx[c]; o[0] = pred >> 8; o[1] = pred; o[2] = ix;
    for (int i = 1; i < PER_BLOCK; i++) {
        int d = s[i] - pred, st = step_t[ix], nib = 0, dq = st >> 3;
        if (d < 0) { nib = 8; d = -d; }
        if (d >= st) { nib |= 4; d -= st; dq += st; } if (d >= st >> 1) { nib |= 2; d -= st >> 1; dq += st >> 1; } if (d >= st >> 2) { nib |= 1; dq += st >> 2; }
        pred = clip16(nib & 8 ? pred - dq : pred + dq); ix += idx_t[nib & 7]; ix = ix < 0 ? 0 : ix > 88 ? 88 : ix;
        o[4 + (i - 1) / 2] |= (i - 1) & 1 ? nib : nib << 4;
    }
    idx[c] = ix;
}
/* Cambia la frecuencia con un filtro de seno cardinal con ventana, por canal, y comprime. */
enum { TAPS = 24, PH = 256 };
static float *filtro; static int half; static double f_from, f_to;
static int16_t sal[2][PER_BLOCK];
static void preparar(double from, double to) {
    if (filtro && f_from == from && f_to == to) return;
    double cut = to < from ? to / from * 0.95 : 0.97; half = (int)ceil(TAPS / 2 / (cut < 1 ? cut : 1)); f_from = from; f_to = to;
    if (half > 1000) MAL("Frecuencia de sonido no soportada");
    free(filtro); filtro = malloc((PH + 1) * 2 * half * sizeof *filtro); if (!filtro) MAL("No alcanza la memoria para el sonido");
    for (int p = 0; p <= PH; p++) {
        double sum = 0; float *k = filtro + p * 2 * half;
        for (int i = 0; i < 2 * half; i++) { double x = i - half + 1 - (double)p / PH, w = fabs(x) < half ? 0.5 + 0.5 * cos(M_PI * x / half) : 0, v = x == 0 ? cut : sin(M_PI * x * cut) / (M_PI * x); k[i] = v * w; sum += v * w; }
        for (int i = 0; i < 2 * half; i++) k[i] /= sum;
    }
}
static int una_onda(FILE *f, const Wave *w, FILE *out, const char *que, uint32_t hecho, uint32_t total) {
    Onda o = {.f = f, .w = w, .left = w->len}; int och = w->ch, ch = w->sch, idx[2] = {0, 0}, sn = 0;
    fseek(f, w->pos, SEEK_SET); outf = out; outn = 0; preparar(w->from, w->rate);
    /* vent guarda los cuadros [base, base + cuantos); antes de 0 y despues del final hay silencio */
    int64_t base = -(int64_t)half; int cuantos = half, fin = 0; memset(vent, 0, sizeof vent);
    for (uint32_t i = 0; i < w->samples; i++) {
        double t = i * (double)w->from / w->rate; int64_t b = (int64_t)t; const float *q = filtro + (int)((t - b) * PH + 0.5) * 2 * half;
        while (b + half + 1 > base + cuantos) {
            int tira = (int)(b - half + 1 - base); if (tira > cuantos) tira = cuantos;
            if (tira > 0) { for (int c = 0; c < och; c++) memmove(vent[c], vent[c] + tira, (cuantos - tira) * sizeof(float)); base += tira; cuantos -= tira; }
            uint32_t k = fin ? 0 : pedazo(&o);
            if (!k) { fin = 1; k = 1024; for (int c = 0; c < och; c++) memset(vent[c] + cuantos, 0, k * sizeof(float)); }
            else if (och == 1 && ch == 2) for (uint32_t j = 0; j < k; j++) vent[0][cuantos + j] = (pcmbuf[2 * j] + pcmbuf[2 * j + 1]) * 0.5f;
            else for (uint32_t j = 0; j < k; j++) for (int c = 0; c < och; c++) vent[c][cuantos + j] = pcmbuf[j * ch + c];
            cuantos += k;
        }
        int d = (int)(b - half + 1 - base);
        for (int c = 0; c < och; c++) { const float *s = vent[c] + d; float v = 0; for (int j = 0; j < 2 * half; j++) v += s[j] * q[j]; sal[c][sn] = clip16((int)lroundf(v)); }
        if (++sn == PER_BLOCK) { for (int c = 0; c < och; c++) comprimir(sal[c], c, idx); sn = 0; if (!(i & 63) && !avance(que, hecho, total)) return 0; }
    }
    if (sn) for (int c = 0; c < och; c++) { memset(sal[c] + sn, 0, (PER_BLOCK - sn) * 2); comprimir(sal[c], c, idx); }
    vaciar(); return 1;
}
static char bancos[8][80];
static void leer_banco(const char *dir, const char *name, uint32_t *fxpos, int *nlong) {
    char path[1024]; snprintf(path, sizeof path, "%s/%s", dir, name); FILE *f = fopen(path, "rb"); Buf b = {0}; uint8_t h[48];
    if (!f) MAL("Falta %s", name);
    if (fread(h, 1, 48, f) != 48 || memcmp(h, "WBND", 4)) { fclose(f); MAL("%s no es un banco de ondas", name); }
    b.p = h; b.n = 48; uint32_t data = u32(&b, 44); if (data > 1 << 20) { fclose(f); MAL("%s no es un banco de ondas", name); }
    b.p = malloc(data); b.n = data; rewind(f); if (!b.p || fread(b.p, 1, data, f) != data) { fclose(f); MAL("No pude leer %s", name); } 
    fseek(f, 0, SEEK_END); uint32_t largo = ftell(f); fclose(f);
    uint32_t info = u32(&b, 12), meta = u32(&b, 20), n = u32(&b, info + 4), esz = u32(&b, info + 72);
    snprintf(bancos[nbank], sizeof bancos[0], "%s", name); bank_base[nbank] = nw;
    for (uint32_t i = 0; i < n; i++) {
        uint32_t e = meta + i * esz, fmt = u32(&b, e + 4), off = u32(&b, e + 8), len = u32(&b, e + 12), fr;
        int tag = fmt & 3, ch = fmt >> 2 & 7, rate = fmt >> 5 & 0x3ffff, align = fmt >> 23 & 255, bits = fmt >> 31;
        if ((tag != 0 && tag != 2) || ch < 1 || ch > 2 || !rate || nw >= MAXN) MAL("Formato de onda no soportado (%u)", (unsigned)i);
        if (off > largo - data || len > largo - data - off) MAL("%s esta cortado: volve a copiarlo", name);
        fr = contar(len, tag, bits, ch, align); uint32_t dur = u32(&b, e) >> 4; if (dur && dur < fr) fr = dur;
        int big = (double)fr / rate > LONG_SECONDS; double to = big ? LONG_RATE : SHORT_RATE; uint32_t m = (uint32_t)floor(fr * to / rate); if (!m) m = 1;
        Wave *w = &waves[nw++]; *w = (Wave){.samples = m, .rate = to, .ch = big ? ch : 1, .file = big, .pos = data + off, .len = len, .frames = fr, .align = align, .bank = nbank, .tag = tag, .bits = bits, .sch = ch, .from = rate};
        if (big) w->offset = (*nlong)++; else { w->offset = *fxpos / BLOCK; *fxpos += (m + PER_BLOCK - 1) / PER_BLOCK * BLOCK; }
    }
    nbank++; free(b.p);
}

/* ---- XSB ---- */
/* El lugar que sigue en una de las listas, si queda. */
static int mas(int *n) { if (*n >= MAXN) MAL("Archivo de sonidos no soportado: trae demasiadas entradas"); return (*n)++; }
static int wave_id(unsigned track, unsigned bank) { return bank < (unsigned)nbank ? bank_base[bank] + track : 0xffff; }
static void add_track(int id, int lo, int hi) { tracks[mas(&nt)] = (Pick){id, lo, hi}; }
static int find_sound(const Buf *b, uint32_t off) {
    for (int i = 0; i < ns; i++) if (sound_off[i] == off) return i;
    int id = mas(&ns); sound_off[id] = off; Sound *s = &sounds[id]; unsigned fl = u8(b, off); uint32_t p = off + 9;
    s->cat = u16(b, off + 1); s->vol = volume_cb(u8(b, off + 3)); s->pitch = s16(b, off + 4); s->ev = ne;
    int clips = 0; unsigned tr = 0, bk = 0;
    if (fl & 1) { clips = u8(b, p); p++; } else { tr = u16(b, p); bk = u8(b, p + 2); p += 3; }
    if (fl & 0x0e) {
        uint32_t end = p + u16(b, p), q = p + 2;
        while (q < end) { int k = u8(b, q++); while (k-- && q < end) { uint32_t code = u32(b, q); q += 4; for (int i = 0; i < nrpc; i++) if (rpc_off[i] == code) { if (rpc_param[i] != 0 && rpc_param[i] != 1 && rpc_param[i] != 3) unused++; else if (s->nrpc < 3) s->rpc[s->nrpc++] = i; else ; } } }
        p = end;
    }
    if (fl & 0x10) p += u16(b, p);
    if (!clips) { events[mas(&ne)] = (Event){.trk = nt, .ntrk = 1}; add_track(wave_id(tr, bk), 0, 255); s->nev = 1; return id; }
    for (int c = 0; c < clips; c++, p += 9) {
        int cv = volume_cb(u8(b, p)); uint32_t q = u32(b, p + 1); int n = u8(b, q++), fq = u16(b, p + 5), fmode = fq & 1 ? (fq >> 1 & 3) + 1 : 0, ffreq = u16(b, p + 7);
        /* el filtro va en lo que sobra del evento: tipo en los bits altos y frecuencia como raiz, en 8 bits */
        if (ffreq > 20000) ffreq = 20000;
        for (int i = 0; i < n; i++) {
            uint32_t inf = u32(b, q); int id2 = inf & 31; Event e = {0}; e.time = inf >> 5 & 0xffff; e.rnd = u16(b, q + 4); q += 6; e.trk = nt; e.v0 = e.v1 = cv;
            int list = 0;
            if (id2 == 1 || id2 == 4) { q += 2; add_track(wave_id(u16(b, q), u8(b, q + 2)), 0, 255); e.ntrk = 1; e.loop = u8(b, q + 3); q += 8; }
            else if (id2 == 3 || id2 == 6) { e.loop = u8(b, q + 2); q += 7; list = 1; }
            else { skipped[id2]++; break; }
            if (id2 == 4 || id2 == 6) { e.p0 = s16(b, q); e.p1 = s16(b, q + 2); int fl2 = u8(b, q + 23), a = volume_cb(u8(b, q + 4)), z = volume_cb(u8(b, q + 5));
                if (fl2 & 0x10) { } else e.p0 = e.p1 = 0;
                if (fl2 & 0x20) { e.v0 += a; e.v1 += z; }
                q += 24; }
            if (list) { int k = u16(b, q); e.type = u8(b, q + 2) & 15; q += 8; e.ntrk = k; for (int j = 0; j < k; j++, q += 5) add_track(wave_id(u16(b, q), u8(b, q + 2)), u8(b, q + 3), u8(b, q + 4)); }
            if (fmode) { e.type |= fmode << 4; e.pad = (uint8_t)lround(255 * sqrt(ffreq / 20000.0)); filters++; }
            events[mas(&ne)] = e; s->nev++;
        }
    }
    return id;
}
static void read_cue(const Buf *b, uint32_t p, int complex, const char *name) {
    Cue *c = &cues[mas(&nc)]; c->hash = hash(name); c->var = nv; c->limit = 255;
    if (!complex) { vars[mas(&nv)] = (Pick){find_sound(b, u32(b, p + 1)), 0, 255}; c->nvar = 1; return; }
    if (u8(b, p) & 4) { vars[mas(&nv)] = (Pick){find_sound(b, u32(b, p + 1)), 0, 255}; c->nvar = 1; }
    else {
        uint32_t q = u32(b, p + 1); int n = u16(b, q), fl = u16(b, q + 2), t = fl >> 3 & 7; q += 8; c->type = fl & 7; c->nvar = n;
        for (int i = 0; i < n; i++) {
            Pick v = {0, 0, 255};
            if (t == 0 || t == 4) { int id = mas(&ns); sound_off[id] = 0xffffffffu; sounds[id] = (Sound){.ev = ne, .nev = 1, .cat = 1}; events[mas(&ne)] = (Event){.trk = nt, .ntrk = 1}; add_track(wave_id(u16(b, q), u8(b, q + 2)), 0, 255); v.id = id; if (t == 0) { v.lo = u8(b, q + 3); v.hi = u8(b, q + 4); } q += t ? 3 : 5; }
            else if (t == 1) { v.id = find_sound(b, u32(b, q)); v.lo = u8(b, q + 4); v.hi = u8(b, q + 5); q += 6; }
            else if (t == 3) { v.id = find_sound(b, u32(b, q)); v.lo = (uint8_t)f32(b, q + 4); v.hi = (uint8_t)f32(b, q + 8); q += 16; }
            else MAL("Tabla de variantes desconocida en %s", name);
            vars[mas(&nv)] = v;
        }
    }
    c->limit = u8(b, p + 9); c->fadeout = u16(b, p + 12); c->behavior = u8(b, p + 14) >> 3;
}

static uint8_t *head; static size_t hn, hcap;
static void w8(unsigned v) { if (hn == hcap && !(head = realloc(head, hcap += 65536))) MAL("No alcanza la memoria para el sonido"); head[hn++] = v; }
static void w16(unsigned v) { w8(v >> 8 & 255); w8(v & 255); }
static void w32(uint32_t v) { w16(v >> 16); w16(v & 0xffff); }
static void wf(float f) { uint32_t v; memcpy(&v, &f, 4); w32(v); }

/* Para seguir, efectos.bin tiene que empezar con estas tablas y llegar hasta la ultima onda anotada. */
static int sirve(FILE *f, uint32_t desde) {
    long fin = hn; uint8_t t[BLOCK];
    for (uint32_t i = 0; i < desde; i++) if (!waves[i].file) fin = hn + (long)(waves[i].offset + (waves[i].samples + PER_BLOCK - 1) / PER_BLOCK) * BLOCK;
    if (fseek(f, 0, SEEK_END) || ftell(f) < fin) return 0;
    rewind(f); for (size_t o = 0; o < hn; o += BLOCK) if (fread(t, 1, BLOCK, f) != BLOCK || memcmp(t, head + o, BLOCK)) return 0;
    return 1;
}

int convertir_sonido(const char *xact, const char *salida, uint32_t desde, void (*anotar)(uint32_t)) {
    static FILE *volatile fx, *volatile largo, *volatile banco; static Buf g, s; char path[1024];
    if (!G && !(G = calloc(1, sizeof *G))) { fallo("No alcanza la memoria para el sonido"); return 1; }
    free(head); head = NULL; hn = hcap = 0; nw = nc = nv = ns = ne = nt = nbank = nrpc = filters = unused = 0; memset(sounds, 0, sizeof sounds); memset(cues, 0, sizeof cues);
    if (setjmp(salir)) { if (fx) fclose(fx); if (largo) fclose(largo); if (banco) fclose(banco); fx = largo = banco = NULL; return 1; }
    avance("Sonido: leyendo tablas", 0, 1);
    mkdir(salida, 0755); snprintf(path, sizeof path, "%s/musica", salida); mkdir(path, 0755);
    g = load(xact, "FarmerSounds.xgs"); s = load(xact, "Sound Bank.xsb");
    if (memcmp(at(&g, 0, 4), "XGSF", 4) || u16(&g, 6) != 42 || memcmp(at(&s, 0, 4), "SDBK", 4) || u16(&s, 6) != 43) MAL("Version de sonido no soportada");
    int ncat = u16(&g, 19), nvar = u16(&g, 21); nrpc = u16(&g, 27);
    uint32_t co = u32(&g, 33), vo = u32(&g, 37), cn = u32(&g, 57), vn = u32(&g, 61), ro = u32(&g, 65);
    if (ncat > 64 || nvar > 64 || nrpc > 255) MAL("Archivo de motor de sonido no soportado");
    for (int i = 0; i < nrpc; i++) { rpc_off[i] = ro; rpc_param[i] = u16(&g, ro + 3); ro += 5 + 9 * u8(&g, ro + 2); }

    /* Primero las tablas: el largo de cada onda se sabe sin decodificarla. */
    uint32_t fxpos = 0; int nlong = 0, nb = u8(&s, 27); uint32_t bn = u32(&s, 58);
    if (nb > 8) MAL("Demasiados bancos de sonido");
    for (int i = 0; i < nb; i++) { char want[65], file[80]; memcpy(want, at(&s, bn + 64 * i, 64), 64); want[64] = 0; snprintf(file, sizeof file, "%s.xwb", want); leer_banco(xact, file, &fxpos, &nlong); }
    int simple = u16(&s, 19), complex = u16(&s, 21); uint32_t so = u32(&s, 34), xo = u32(&s, 38), no = u32(&s, 42);
    for (int i = 0; i < simple + complex; i++) {
        const char *name = (const char *)at(&s, no, 1); size_t l = strnlen(name, s.n - no); at(&s, no, l + 1); no += l + 1;
        if (i < simple) read_cue(&s, so + 5 * i, 0, name); else read_cue(&s, xo + 15 * (i - simple), 1, name);
    }
    /* por hash, para buscar rapido */
    for (int i = 1; i < nc; i++) { Cue c = cues[i]; int j = i; while (j && cues[j - 1].hash > c.hash) { cues[j] = cues[j - 1]; j--; } cues[j] = c; if (j && cues[j - 1].hash == c.hash) MAL("Dos sonidos con la misma clave"); }
    for (int i = 0; i < nt; i++) if (tracks[i].id >= nw) tracks[i].id = 0xffff;

    if (ne & 1) events[mas(&ne)] = (Event){.ntrk = 1};      /* deja alineadas las tablas que siguen */
    /* cabecera: "SWS1", tamano, cantidades, tablas */
    int np = 0; for (int i = 0; i < nrpc; i++) np += u8(&g, rpc_off[i] + 2);
    w32(0x53575331); w32(0); w32(0);
    w16(nw); w16(nc); w16(nv); w16(ns); w16(ne); w16(nt); w16(ncat); w16(nvar); w16(nrpc); w16(np);
    for (int i = 0; i < nw; i++) { Wave *w = &waves[i]; w32(w->offset); w32(w->samples); w16(w->rate); w8(w->ch); w8(w->file); }
    for (int i = 0; i < nc; i++) { Cue *c = &cues[i]; w32(c->hash); w16(c->var); w8(c->nvar); w8(c->type); w8(c->limit); w8(c->behavior); w16(c->fadeout); }
    for (int i = 0; i < nv; i++) { w16(vars[i].id); w8(vars[i].lo); w8(vars[i].hi); }
    for (int i = 0; i < ns; i++) { Sound *x = &sounds[i]; w16(x->vol); w16(x->pitch); w16(x->ev); w8(x->nev); w8(x->cat); w8(x->nrpc); w8(x->rpc[0]); w8(x->rpc[1]); w8(x->rpc[2]); }
    for (int i = 0; i < ne; i++) { Event *e = &events[i]; w16(e->time); w16(e->rnd); w16(e->trk); w8(e->ntrk); w8(e->type); w8(e->loop); w8(e->pad); w16(e->v0); w16(e->v1); w16(e->p0); w16(e->p1); }
    for (int i = 0; i < nt; i++) { w16(tracks[i].id); w8(tracks[i].lo); w8(tracks[i].hi); }
    for (int i = 0; i < ncat; i++) { const char *n = (const char *)at(&g, cn, 1); w32(hash(n)); w16(volume_cb(u8(&g, co + 10 * i + 8))); w16(0); cn += strlen(n) + 1; }
    for (int i = 0; i < nvar; i++) { const char *n = (const char *)at(&g, vn, 1); w32(hash(n)); for (int k = 0; k < 3; k++) wf(f32(&g, vo + 13 * i + 1 + 4 * k)); vn += strlen(n) + 1; }
    for (int i = 0, pt = 0; i < nrpc; i++) { w8(u16(&g, rpc_off[i])); w8(rpc_param[i]); w8(pt); w8(u8(&g, rpc_off[i] + 2)); pt += u8(&g, rpc_off[i] + 2); }
    for (int i = 0; i < nrpc; i++) for (int k = 0, n = u8(&g, rpc_off[i] + 2); k < n; k++) { wf(f32(&g, rpc_off[i] + 5 + 9 * k)); wf(f32(&g, rpc_off[i] + 9 + 9 * k)); }
    size_t tables = hn; while (hn % BLOCK) w8(0);
    head[4] = tables >> 24; head[5] = tables >> 16; head[6] = tables >> 8; head[7] = tables; head[8] = hn / BLOCK >> 24; head[9] = hn / BLOCK >> 16; head[10] = hn / BLOCK >> 8; head[11] = hn / BLOCK;
    if ((uint32_t)nw < desde) desde = 0;
    snprintf(path, sizeof path, "%s/efectos.bin", salida);
    fx = desde ? fopen(path, "r+b") : NULL;
    if (fx && !sirve(fx, desde)) { fclose(fx); fx = NULL; }      /* corte de golpe: no quedo lo que dice el diario */
    if (!fx) { desde = 0; fx = fopen(path, "wb"); }
    if (!fx) MAL("No pude escribir en la SD");
    setvbuf(fx, NULL, _IONBF, 0);
    if (!desde && fwrite(head, 1, hn, fx) != hn) MAL("No pude escribir en la SD");
    uint64_t total = 0, hecho = 0; for (int i = 0; i < nw; i++) total += waves[i].len; int abierto = -1;
    for (int i = 0; i < nw; i++) {
        Wave *w = &waves[i]; hecho += w->len; if ((uint32_t)i < desde) continue;
        if (w->bank != abierto) { if (banco) fclose(banco); snprintf(path, sizeof path, "%s/%s", xact, bancos[w->bank]); banco = fopen(path, "rb"); if (!banco) MAL("No pude leer un banco de sonido"); setvbuf(banco, NULL, _IONBF, 0); abierto = w->bank; }
        char que[64]; snprintf(que, sizeof que, "Sonido %d de %d", i + 1, nw); uint32_t kb = (hecho - w->len) >> 10, tk = total >> 10; int sigue = avance(que, kb, tk);
        if (sigue && w->file) { snprintf(path, sizeof path, "%s/musica/%03d.bin", salida, (int)w->offset); largo = fopen(path, "wb"); if (!largo) MAL("No pude escribir en la SD"); setvbuf(largo, NULL, _IONBF, 0); sigue = una_onda(banco, w, largo, que, kb, tk); FILE *l = largo; largo = NULL; if (fclose(l)) MAL("No pude escribir en la SD: puede estar llena"); }
        else if (sigue) { fseek(fx, hn + (long)w->offset * BLOCK, SEEK_SET); sigue = una_onda(banco, w, fx, que, kb, tk); }
        if (!sigue) { fclose(fx); fclose(banco); fx = banco = NULL; anotar(i); free(g.p); free(s.p); g.p = s.p = NULL; return 2; }
        if (i % 10 == 9) { if (fflush(fx) || fsync(fileno(fx))) MAL("No pude escribir en la SD: puede estar llena"); anotar(i + 1); }
    }
    FILE *l = fx; fx = NULL; if (banco) fclose(banco); banco = NULL; if (fclose(l)) MAL("No pude escribir en la SD: puede estar llena");
    free(g.p); free(s.p); g.p = s.p = NULL; anotar(nw); avance("Sonido listo", 1, 1); return 0;
}
