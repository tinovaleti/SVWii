/* Reproduce los archivos que arma sonido.c. Un hilo mezcla y otro lee la SD; ninguno
 * toca objetos administrados. Toda la memoria es fija: ver SONIDO_* mas abajo. */
#include "xna_audio.h"
#include <fcntl.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#ifdef GEKKO
#include <gccore.h>
#include <malloc.h>
#include <ogc/lwp_watchdog.h>
#endif

#define RATE 32000
#define FRAMES 512                 /* 16 ms por tramo */
#define BLOCK 512
#define PER_BLOCK 1017
#define SLOTS 7
#define BIG_BLOCKS 72              /* 36 KB: 1,1 s de musica estereo */
#define SMALL_BLOCKS 12            /* 6 KB: medio segundo de un efecto */
#define INSTANCES 24
#define MAX_VARS 16
#define MIX_STACK 4096
#define READ_STACK 6144

typedef struct { uint32_t offset, samples; uint16_t rate; uint8_t ch, file; } Wave;
typedef struct { uint32_t hash; uint16_t var; uint8_t nvar, type, limit, behavior; uint16_t fadeout; } CueDef;
typedef struct { uint16_t id; uint8_t lo, hi; } Pick;
typedef struct { int16_t vol, pitch; uint16_t ev; uint8_t nev, cat, nrpc, rpc[3]; } Sound;
typedef struct { uint16_t time, rnd, trk; uint8_t ntrk, type, loop, pad; int16_t v0, v1, p0, p1; } Event;
typedef struct { uint32_t hash; int16_t vol, pad; } Category;
typedef struct { uint32_t hash; float init, lo, hi; } Variable;
typedef struct { uint8_t var, param, first, n; } Curve;
typedef struct { float x, y; } Point;

typedef struct { int pred, index; int16_t prev, cur; } Channel;
typedef struct { float b0, b1, b2, a1, a2; } Shelf;
typedef struct {
    uint8_t *ring; int cap;        /* en bloques */
    int wave, gen, inst;           /* wave -1: vacio; inst -1: sin uso */
    bool resident, stopping, ended, starved, open;
    uint32_t total, units;         /* unidades (un bloque por canal) hasta el final, y de la onda */
    uint32_t head, tail;           /* unidades leidas de la SD y ya sonadas */
    int pos; uint32_t left;        /* muestra dentro del bloque; muestras hasta el final */
    uint32_t frac; Channel ch[2];
    float gain; int vol, pitch, fd; uint32_t used;
    uint8_t filter, first, last; float cutoff, z[2][2][2]; Shelf shelf[2];    /* filter: 0 no, 1 graves, 2 medios, 3 agudos; z: etapa, canal */
} Slot;
typedef struct {
    int gen; uint8_t state, sound_done; int cue, sound;     /* state: 0 libre, 1 preparada, 2 sonando, 3 en pausa */
    float volume, pitch, fade, fade_step, time, var[MAX_VARS]; uint16_t at[8]; uint32_t born;
} Instance;

static struct {
    uint8_t *tables, *last; Wave *wave; CueDef *cue; Pick *pick, *track; Sound *sound; Event *event; Category *cat; Variable *var; Curve *curve; Point *point;
    int nw, nc, nv, ns, ne, nt, ncat, nvar, ncurve, npoint;
    uint32_t data; int fx, bytes;
    float catvol[64];
} B;
static Slot slots[SLOTS];
static Instance insts[INSTANCES];
static int state_ready;            /* 0 sin iniciar, 1 listo, -1 sin archivos */
static int st_starved, st_reads, st_dropped, st_worst;
static uint32_t clock_ticks, seed = 0x5a17c3e1;
static float gain_cb(float cb) { return cb <= -9600 ? 0 : powf(10, cb / 2000); }
static uint32_t rnd(void) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed; }

#ifdef GEKKO
#define ROOT "sd:/svwii/sonido"
static mutex_t lock_id; static sem_t need_mix, need_read; static lwp_t mix_thread, read_thread;
static uint8_t *mix_stack, *read_stack; static int16_t *dma[3]; static volatile int dma_at;
#define LOCK() LWP_MutexLock(lock_id)
#define UNLOCK() LWP_MutexUnlock(lock_id)
#define WAKE() LWP_SemPost(need_read)
#else
#define ROOT "sonido"
#define LOCK() ((void)0)
#define UNLOCK() ((void)0)
#define WAKE() ((void)0)
#endif

/* ---- tablas ---- */
static const uint8_t *rd;
static unsigned g8(void) { return *rd++; }
static unsigned g16(void) { unsigned v = rd[0] << 8 | rd[1]; rd += 2; return v; }
static uint32_t g32(void) { uint32_t v = (uint32_t)g16() << 16; return v | g16(); }
static float gf(void) { uint32_t v = g32(); float f; memcpy(&f, &v, 4); return f; }
static bool read_all(int fd, void *p, int n) { for (int k; n; n -= k, p = (char *)p + k) if ((k = read(fd, p, n)) <= 0) return false; return true; }

/* Los registros tienen el mismo tamano en el archivo y en memoria: se corrigen en el lugar. */
static bool load_tables(void) {
    uint8_t h[32] __attribute__((aligned(32)));
    B.fx = open(ROOT "/efectos.bin", O_RDONLY);
    if (B.fx < 0 || !read_all(B.fx, h, 32)) return false;
    rd = h; if (g32() != 0x53575331) return false;
    uint32_t size = g32(); B.data = g32();
    int n[10]; for (int i = 0; i < 10; i++) n[i] = g16();
    if (size > 65536 || size < 32 || n[6] > 64 || n[7] > MAX_VARS || n[4] & 1 || n[9] > 255) return false;
    B.nw = n[0]; B.nc = n[1]; B.nv = n[2]; B.ns = n[3]; B.ne = n[4]; B.nt = n[5]; B.ncat = n[6]; B.nvar = n[7]; B.ncurve = n[8]; B.npoint = n[9];
    if (32 + 12u * B.nw + 12u * B.nc + 4u * B.nv + 12u * B.ns + 18u * B.ne + 4u * B.nt + 8u * B.ncat + 16u * B.nvar + 4u * B.ncurve + 8u * B.npoint != size) return false;
    size_t body = (size + 31) & ~31, total = body + B.nc + B.ne;
#ifdef GEKKO
    B.tables = memalign(32, total);
#else
    B.tables = malloc(total);
#endif
    if (!B.tables) return false;
    B.bytes += total; memcpy(B.tables, h, 32); B.last = B.tables + body; memset(B.last, 255, B.nc + B.ne);
    if (!read_all(B.fx, B.tables + 32, size - 32)) return false;
    rd = B.tables + 32;
#define TABLE(T, field, count, ...) { B.field = (T *)rd; for (int i = 0; i < count; i++) { T r; __VA_ARGS__; memcpy(&B.field[i], &r, sizeof r); } }
    TABLE(Wave, wave, B.nw, r.offset = g32(); r.samples = g32(); r.rate = g16(); r.ch = g8(); r.file = g8())
    TABLE(CueDef, cue, B.nc, r.hash = g32(); r.var = g16(); r.nvar = g8(); r.type = g8(); r.limit = g8(); r.behavior = g8(); r.fadeout = g16())
    TABLE(Pick, pick, B.nv, r.id = g16(); r.lo = g8(); r.hi = g8())
    TABLE(Sound, sound, B.ns, r.vol = g16(); r.pitch = g16(); r.ev = g16(); r.nev = g8(); r.cat = g8(); r.nrpc = g8(); r.rpc[0] = g8(); r.rpc[1] = g8(); r.rpc[2] = g8())
    TABLE(Event, event, B.ne, r.time = g16(); r.rnd = g16(); r.trk = g16(); r.ntrk = g8(); r.type = g8(); r.loop = g8(); r.pad = g8(); r.v0 = g16(); r.v1 = g16(); r.p0 = g16(); r.p1 = g16())
    TABLE(Pick, track, B.nt, r.id = g16(); r.lo = g8(); r.hi = g8())
    TABLE(Category, cat, B.ncat, r.hash = g32(); r.vol = g16(); r.pad = g16())
    TABLE(Variable, var, B.nvar, r.hash = g32(); r.init = gf(); r.lo = gf(); r.hi = gf())
    TABLE(Curve, curve, B.ncurve, r.var = g8(); r.param = g8(); r.first = g8(); r.n = g8())
    TABLE(Point, point, B.npoint, r.x = gf(); r.y = gf())
    for (int i = 0; i < B.nw; i++) if (B.wave[i].ch < 1 || B.wave[i].ch > 2 || !B.wave[i].samples || !B.wave[i].rate) return false;
    for (int i = 0; i < B.nc; i++) if (!B.cue[i].nvar || B.cue[i].var + B.cue[i].nvar > B.nv) return false;
    for (int i = 0; i < B.nv; i++) if (B.pick[i].id >= B.ns) return false;
    for (int i = 0; i < B.ns; i++) { Sound *s = &B.sound[i]; if (s->ev + s->nev > B.ne || s->nev > 8 || s->cat >= B.ncat || s->nrpc > 3) return false; for (int k = 0; k < s->nrpc; k++) if (s->rpc[k] >= B.ncurve) return false; }
    for (int i = 0; i < B.ne; i++) if (!B.event[i].ntrk || B.event[i].trk + B.event[i].ntrk > B.nt) return false;
    for (int i = 0; i < B.ncurve; i++) if (B.curve[i].var >= B.nvar || B.curve[i].first + B.curve[i].n > B.npoint) return false;
    for (int i = 0; i < B.ncat; i++) B.catvol[i] = gain_cb(B.cat[i].vol);
    return true;
}

/* ---- lectura ---- */
static int unit_blocks(const Slot *s) { return B.wave[s->wave].ch; }
static int cap_units(const Slot *s) { return s->cap / unit_blocks(s); }
/* Lee un tramo para la voz mas apurada. Devuelve 0 si no hacia falta nada. */
static volatile int halted, reading;
int dnd_xna_sound_pump(void) {
    if (halted) return 0;
    Slot *s = NULL; float worst = 1e9f;
    LOCK();
    for (int i = 0; i < SLOTS; i++) {
        Slot *v = &slots[i];
        if (v->wave < 0 || v->inst < 0 || v->stopping) continue;
        uint32_t goal = v->resident ? v->units : v->total, cap = cap_units(v), full = v->head - v->tail;
        if (v->head >= goal || (!v->resident && full + (cap >= 8 ? cap / 4 : 1) > cap)) continue;
        float secs = (float)full * PER_BLOCK / B.wave[v->wave].rate; if (secs < worst) { worst = secs; s = v; }
    }
    if (!s) { UNLOCK(); return 0; }
    const Wave *w = &B.wave[s->wave]; int gen = s->gen, ub = w->ch, cap = cap_units(s); bool fresh = !s->open; int old = s->fd; s->open = true;
    uint32_t at = s->head % cap, unit = s->head % s->units, n = 8 / ub, goal = s->resident ? s->units : s->total;
    if (!s->resident && n > cap - (s->head - s->tail)) n = cap - (s->head - s->tail);
    if (n > cap - at) n = cap - at;
    if (n > s->units - unit) n = s->units - unit;
    if (n > goal - s->head) n = goal - s->head;
    uint8_t *to = s->ring + at * ub * BLOCK; if (fresh) s->fd = -1;
    UNLOCK();
    int fd = B.fx, mine = old;
    if (fresh) { if (old >= 0) close(old); mine = -1; if (w->file) { char p[48]; snprintf(p, sizeof p, ROOT "/musica/%03u.bin", (unsigned)w->offset); mine = open(p, O_RDONLY); } }
    if (w->file) fd = mine;
    off_t where = (off_t)unit * ub * BLOCK + (w->file ? 0 : (off_t)(B.data + w->offset) * BLOCK);
    bool ok = fd >= 0 && lseek(fd, where, SEEK_SET) == where && read_all(fd, to, n * ub * BLOCK);
    LOCK(); st_reads++;
    if (s->gen == gen) { s->fd = mine; if (ok) s->head += n; else { s->total = s->head; s->resident = false; if (!s->head || s->head == s->tail) s->ended = true; } }
    else if (mine >= 0) { if (s->fd < 0 && !s->open) s->fd = mine; else close(mine); }
    UNLOCK();
    return 1;
}

/* ---- mezcla ---- */
static const int16_t step_t[89] = {7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767};
static const int8_t idx_t[8] = {-1,-1,-1,-1,2,4,6,8};
/* Avanza una muestra; false si termino o si todavia no llegaron los datos. */
static bool next_sample(Slot *s, int ch) {
    if (s->ended) return false;
    if (s->tail >= s->total) { s->ended = true; return false; }
    if (s->resident ? (s->tail % s->units) >= s->head : s->tail >= s->head) { if (!s->starved) { s->starved = true; if (s->head) st_starved++; } return false; }
    s->starved = false;
    uint32_t place = s->resident ? s->tail % s->units : s->tail % cap_units(s);
    const uint8_t *b = s->ring + place * ch * BLOCK; int pos = s->pos;
    if (!pos && !(s->tail % s->units)) s->left = B.wave[s->wave].samples;
    for (int c = 0; c < ch; c++, b += BLOCK) {
        Channel *k = &s->ch[c]; k->prev = k->cur;
        if (!pos) { k->pred = (int16_t)(b[0] << 8 | b[1]); k->index = b[2] > 88 ? 88 : b[2]; }
        else {
            int nib = b[4 + ((pos - 1) >> 1)], st = step_t[k->index]; nib = (pos - 1) & 1 ? nib & 15 : nib >> 4;
            int d = st >> 3; if (nib & 4) d += st; if (nib & 2) d += st >> 1; if (nib & 1) d += st >> 2;
            int v = nib & 8 ? k->pred - d : k->pred + d; k->pred = v < -32768 ? -32768 : v > 32767 ? 32767 : v;
            int ix = k->index + idx_t[nib & 7]; k->index = ix < 0 ? 0 : ix > 88 ? 88 : ix;
        }
        k->cur = k->pred;
    }
    s->left--;
    if (++s->pos == PER_BLOCK || !s->left) { s->pos = 0; s->tail++; }
    return true;
}
static void release_slot(Slot *s) { s->inst = -1; s->stopping = false; s->used = ++clock_ticks; s->gen++; if (!s->resident || s->head < s->units) { s->wave = -1; s->resident = false; } }
/* Los filtros de XACT, como los hace el juego en computadora: bajan los agudos (referencia 5 kHz) o los
 * graves (250 Hz) segun la frecuencia pedida sobre 20 kHz. La resonancia no se usa. */
static void set_shelf(Shelf *f, bool high, float g) {
    if (g < 0.001f) g = 0.001f; if (g > 1) g = 1;
    float w = 2 * (float)M_PI * (high ? 5000.f : 250.f) / RATE, c = cosf(w) * (high ? 1 : -1), k = 2 * sqrtf(g) * sinf(w) * 0.70710678f, sg = high ? 1 : -1;
    float a0 = (g + 1) - (g - 1) * c + k;
    f->b0 = g * ((g + 1) + (g - 1) * c + k) / a0; f->b1 = -2 * sg * g * ((g - 1) + (g + 1) * c) / a0; f->b2 = g * ((g + 1) + (g - 1) * c - k) / a0;
    f->a1 = 2 * sg * ((g - 1) - (g + 1) * c) / a0; f->a2 = ((g + 1) - (g - 1) * c - k) / a0;
}
static void set_filter(Slot *s, float hz) {
    float f = hz <= 0 ? 0 : hz >= 20000 ? 1 : hz / 20000; if (f == s->cutoff) return;
    s->cutoff = f; s->first = s->filter == 3; s->last = s->filter != 1;     /* etapa 0: agudos; etapa 1: graves */
    if (s->filter != 3) set_shelf(&s->shelf[0], true, f);
    if (s->filter != 1) set_shelf(&s->shelf[1], false, s->filter == 3 ? f : 1 - f);
}
static int filtered(Slot *s, int c, int in) {
    float x = in;
    for (int k = s->first; k <= s->last; k++) { const Shelf *f = &s->shelf[k]; float *z = s->z[k][c], y = x * f->b0 + z[0]; z[0] = x * f->b1 - y * f->a1 + z[1]; z[1] = x * f->b2 - y * f->a2; x = y; }
    return (int)x;
}
static void mix_slot(Slot *s, int32_t *acc, int frames, float target, float ratio) {
    int ch = B.wave[s->wave].ch; uint32_t step = (uint32_t)(ratio * 65536), frac = s->frac;
    if (step > 8 * 65536) step = 8 * 65536;
    if (target > 4) target = 4;
    int g = (int)(s->gain * 4096 * 256), to = (int)(target * 4096 * 256), dg = (to - g) / frames; s->gain = target;
    for (int i = 0; i < frames; i++, g += dg) {
        while (frac >= 65536) { if (!next_sample(s, ch)) { if (s->ended) return; goto done; } frac -= 65536; }
        int f = frac >> 2, v = g >> 8, l = s->ch[0].prev + ((s->ch[0].cur - s->ch[0].prev) * f >> 14), r = ch == 2 ? s->ch[1].prev + ((s->ch[1].cur - s->ch[1].prev) * f >> 14) : l;
        if (s->filter) { l = filtered(s, 0, l); r = ch == 2 ? filtered(s, 1, r) : l; }
        acc[2 * i] += l * v >> 12; acc[2 * i + 1] += r * v >> 12; frac += step;
    }
done:
    s->frac = frac;
}
static float curve_at(const Curve *c, float x) {
    const Point *p = &B.point[c->first]; if (!c->n) return 0;
    if (x <= p[0].x) return p[0].y;
    for (int i = 1; i < c->n; i++) if (x <= p[i].x) { float d = p[i].x - p[i - 1].x; return d > 0 ? p[i - 1].y + (p[i].y - p[i - 1].y) * (x - p[i - 1].x) / d : p[i].y; }
    return p[c->n - 1].y;
}
static int choose(const Pick *p, int n, int type, uint8_t *last) {
    if (n < 2) return 0;
    int k = 0, prev = *last < n ? *last : -1;
    if (type == 0) k = (prev + 1) % n;
    else if (type == 1) k = prev < 0 ? (int)(rnd() % n) : (prev + 1) % n;
    else for (int turn = 0; turn < 4; turn++) {
        int sum = 0; for (int i = 0; i < n; i++) sum += p[i].hi > p[i].lo ? p[i].hi - p[i].lo : 0;
        if (!sum) k = rnd() % n; else { int r = rnd() % sum; for (k = 0; k < n - 1; k++) { r -= p[k].hi > p[k].lo ? p[k].hi - p[k].lo : 0; if (r < 0) break; } }
        if (type == 2 || k != prev) break;
    }
    *last = k; return k;
}
static bool looping(const Slot *s) { return s->total == UINT32_MAX; }
static void start_voice(int inst, int ev) {
    const Event *e = &B.event[ev]; int wave = B.track[e->trk + choose(&B.track[e->trk], e->ntrk, e->type & 15, &B.last[B.nc + ev])].id;
    if (wave >= B.nw) return;
    const Wave *w = &B.wave[wave]; Slot *best = NULL; int score = -1;
    for (int i = 0; i < SLOTS; i++) {
        Slot *s = &slots[i]; int p;
        if (s->inst < 0) p = s->wave == wave && s->resident ? 1000000 : (w->ch == 2) == (s->cap == BIG_BLOCKS) ? 800000 : 600000;
        else if (s->stopping) p = 400000; else if (!looping(s) && looping(s) == 0) p = 100000 + (int)((1 - (s->gain > 1 ? 1 : s->gain)) * 1000); else p = -1;
        if (s->inst < 0 && p < 1000000) { uint32_t age = clock_ticks - s->used; p += age > 100000 ? 100000 : age; }
        if (s->cap == BIG_BLOCKS && w->ch == 1 && p < 1000000) p -= 300000;     /* el lugar grande es para la musica */
        if (p > score) { score = p; best = s; }
    }
    if (!best) { st_dropped++; return; }
    Slot *s = best; bool keep = s->inst < 0 && s->wave == wave && s->resident;
    if (s->inst >= 0) st_dropped++;
    s->gen++; s->inst = inst; s->wave = wave; s->stopping = s->ended = s->starved = false; s->used = ++clock_ticks;
    s->units = (w->samples + PER_BLOCK - 1) / PER_BLOCK; s->total = e->loop == 255 ? UINT32_MAX : s->units * (e->loop + 1u);
    if (!keep) { s->head = 0; s->open = false; s->resident = s->units <= (uint32_t)cap_units(s); }
    s->tail = 0; s->pos = 0; s->frac = 2 * 65536; memset(s->ch, 0, sizeof s->ch); memset(s->z, 0, sizeof s->z);
    s->filter = e->type >> 4 & 3; s->cutoff = -1; if (s->filter) set_filter(s, e->pad * e->pad * (20000.f / 65025));
    s->gain = -1; s->vol = e->v0 + (e->v1 > e->v0 ? (int)(rnd() % (e->v1 - e->v0 + 1)) : 0); s->pitch = e->p0 + (e->p1 > e->p0 ? (int)(rnd() % (e->p1 - e->p0 + 1)) : 0);
}
void dnd_xna_sound_render(int16_t *out, int frames) {
    static int32_t acc[FRAMES * 2]; memset(acc, 0, sizeof acc);
    LOCK();
    for (int i = 0; i < INSTANCES; i++) {
        Instance *n = &insts[i]; if (n->state != 2) continue;
        const Sound *d = &B.sound[n->sound]; n->time += frames * (1000.f / RATE);
        for (int k = 0; k < d->nev; k++) if (!(n->sound_done >> k & 1) && n->time >= n->at[k]) { n->sound_done |= 1 << k; if (n->fade_step == 0) start_voice(i, d->ev + k); }
        if (n->fade_step > 0) { n->fade -= n->fade_step * frames; if (n->fade < 0) n->fade = 0; }
        float cb = d->vol, oct = d->pitch, hz = -1;
        for (int k = 0; k < d->nrpc; k++) { const Curve *c = &B.curve[d->rpc[k]]; float v = curve_at(c, n->var[c->var]); if (c->param == 0) cb += v; else if (c->param == 1) oct += v; else if (c->param == 3) hz = v; }
        float base = gain_cb(cb) * n->volume * n->fade * B.catvol[d->cat]; bool any = false;
        for (int k = 0; k < SLOTS; k++) {
            Slot *s = &slots[k]; if (s->inst != i) continue;
            float o = (oct + s->pitch) / 1200 + n->pitch; o = o < -3 ? -3 : o > 3 ? 3 : o;
            float g = base * gain_cb(s->vol); bool stop = s->stopping || (n->fade_step > 0 && n->fade <= 0); if (stop) g = 0;
            if (s->filter && hz >= 0) set_filter(s, hz);
            if (s->gain < 0) s->gain = g;
            mix_slot(s, acc, frames, g, B.wave[s->wave].rate * exp2f(o) / RATE);
            if (stop || s->ended) release_slot(s); else any = true;
        }
        if (!any && (n->fade_step > 0 || n->sound_done == (1 << d->nev) - 1)) n->state = 0;
    }
    UNLOCK();
    for (int i = 0; i < frames * 2; i++) out[i] = acc[i] < -32768 ? -32768 : acc[i] > 32767 ? 32767 : acc[i];
    WAKE();
}

#ifdef GEKKO
static void on_dma(void) { int next = (dma_at + 1) % 3; AUDIO_InitDMA((u32)dma[next], FRAMES * 4); dma_at = next; LWP_SemPost(need_mix); }
static void *mixer(void *arg) {
    (void)arg;
    for (;;) {
        LWP_SemWait(need_mix);
        int16_t *b = dma[(dma_at + 1) % 3]; u64 t = gettime();
        dnd_xna_sound_render(b, FRAMES);
        for (int i = 0; i < FRAMES * 2; i += 2) { int16_t l = b[i]; b[i] = b[i + 1]; b[i + 1] = l; }     /* la consola espera primero el derecho */
        DCFlushRange(b, FRAMES * 4);
        int us = ticks_to_microsecs(gettime() - t); if (us > st_worst) st_worst = us;
    }
    return NULL;
}
static void *reader(void *arg) { (void)arg; for (;;) { LWP_SemWait(need_read); reading = 1; while (dnd_xna_sound_pump()) {} reading = 0; } return NULL; }
static int stack_free(const uint8_t *p, int size) { int n = 64; while (p && n < size && p[n] == 0xa5) n++; return p ? n : 0; }   /* el sistema marca el fondo */
#endif

static bool start(void) {
    if (state_ready) return state_ready > 0;
    state_ready = -1;
#ifdef GEKKO
    bool dnd_wii_sd_mount(void); if (!dnd_wii_sd_mount()) return false;
#endif
    if (!load_tables()) { if (B.fx >= 0) close(B.fx); free(B.tables); memset(&B, 0, sizeof B); B.fx = -1; return false; }
    int ring = (BIG_BLOCKS + (SLOTS - 1) * SMALL_BLOCKS) * BLOCK, extra = 0;
#ifdef GEKKO
    extra = MIX_STACK + READ_STACK + 3 * FRAMES * 4; uint8_t *m = memalign(32, ring + extra);
#else
    uint8_t *m = malloc(ring);
#endif
    if (!m) { close(B.fx); B.fx = -1; return false; }
    B.bytes += ring + extra + sizeof slots + sizeof insts + sizeof(int32_t) * FRAMES * 2;
    for (int i = 0; i < SLOTS; i++) { slots[i] = (Slot){.ring = m, .cap = i ? SMALL_BLOCKS : BIG_BLOCKS, .wave = -1, .inst = -1, .fd = -1}; m += slots[i].cap * BLOCK; }
#ifdef GEKKO
    mix_stack = m; read_stack = m + MIX_STACK; memset(m, 0xa5, MIX_STACK + READ_STACK); m += MIX_STACK + READ_STACK;
    for (int i = 0; i < 3; i++) { dma[i] = (int16_t *)(m + i * FRAMES * 4); memset(dma[i], 0, FRAMES * 4); DCFlushRange(dma[i], FRAMES * 4); }
    LWP_MutexInit(&lock_id, false); LWP_SemInit(&need_mix, 0, 3); LWP_SemInit(&need_read, 0, 1);
    LWP_CreateThread(&mix_thread, mixer, NULL, mix_stack, MIX_STACK, 110); LWP_CreateThread(&read_thread, reader, NULL, read_stack, READ_STACK, 100);
    AUDIO_Init(NULL); AUDIO_SetDSPSampleRate(AI_SAMPLERATE_32KHZ); AUDIO_RegisterDMACallback(on_dma); AUDIO_InitDMA((u32)dma[0], FRAMES * 4); AUDIO_StartDMA();
#endif
    state_ready = 1; return true;
}

void dnd_xna_sound_start(void) { start(); }

/* ---- lo que llama la capa ---- */
static uint32_t name_hash(DndString *s) { uint32_t h = 2166136261u; for (uint32_t i = 0; s && i < s->length; i++) h = (h ^ (uint8_t)s->chars[i]) * 16777619u; return h; }
int dnd_xna_sound_cue(DndString *name) {
    if (!name || !start()) return -1;
    uint32_t h = name_hash(name); int a = 0, b = B.nc;
    while (a < b) { int m = (a + b) / 2; if (B.cue[m].hash < h) a = m + 1; else b = m; }
    if (a >= B.nc || B.cue[a].hash != h) return -1;
    const Sound *s = &B.sound[B.pick[B.cue[a].var].id]; for (int i = 0; i < s->nrpc; i++) if (B.curve[s->rpc[i]].param == 1) return a | 0x10000;
    return a;
}
int dnd_xna_sound_category(DndString *name) { if (!name || !start()) return -1; uint32_t h = name_hash(name); for (int i = 0; i < B.ncat; i++) if (B.cat[i].hash == h) return i; return -1; }
static Instance *inst_of(int handle) { int i = (handle & 255) - 1; return handle > 0 && i < INSTANCES && insts[i].state && insts[i].gen == handle >> 8 ? &insts[i] : NULL; }
static void cut(Instance *n) {                        /* baja en un tramo, para que no haga un chasquido */
    if (n->state == 2) { n->fade_step = 1; return; }
    for (int k = 0; k < SLOTS; k++) if (slots[k].inst == n - insts) release_slot(&slots[k]);
    n->state = 0;
}
int dnd_xna_sound_open(int cue) {
    if (state_ready <= 0) return 0;
    cue &= 0xffff; if (cue >= B.nc) return 0;
    LOCK(); const CueDef *c = &B.cue[cue]; int alive = 0, slot = -1; Instance *old = NULL;
    for (int i = 0; i < INSTANCES; i++) { Instance *n = &insts[i]; if (!n->state) { if (slot < 0) slot = i; } else if (n->state >= 2 && n->cue == cue && n->fade_step == 0) { alive++; if (!old || n->born < old->born) old = n; } }
    if (c->limit != 255 && alive >= c->limit) { if (c->behavior == 0 || !old) { UNLOCK(); return 0; } cut(old); }
    if (slot < 0) { st_dropped++; UNLOCK(); return 0; }
    Instance *n = &insts[slot]; int gen = (n->gen + 1) & 0x7fffff; memset(n, 0, sizeof *n); n->gen = gen; n->state = 1; n->cue = cue; n->born = ++clock_ticks; n->volume = n->fade = 1;
    n->sound = B.pick[c->var + choose(&B.pick[c->var], c->nvar, c->type, &B.last[cue])].id;
    for (int i = 0; i < B.nvar; i++) n->var[i] = B.var[i].init;
    const Sound *s = &B.sound[n->sound]; for (int k = 0; k < s->nev; k++) { const Event *e = &B.event[s->ev + k]; int t = e->time + (e->rnd ? (int)(rnd() % (e->rnd + 1u)) : 0); n->at[k] = t > 65535 ? 65535 : t; }
    UNLOCK(); return gen << 8 | (slot + 1);
}
void dnd_xna_sound_set(int handle, DndString *name, float value) {
    if (state_ready <= 0) return;
    uint32_t h = name_hash(name); LOCK(); Instance *n = inst_of(handle);
    if (n) for (int i = 0; i < B.nvar; i++) if (B.var[i].hash == h) n->var[i] = value < B.var[i].lo ? B.var[i].lo : value > B.var[i].hi ? B.var[i].hi : value;
    UNLOCK();
}
void dnd_xna_sound_control(int handle, int op, float value) {
    if (state_ready <= 0) return;
    LOCK();
    if (op == SOUND_CATEGORY) { if (handle >= 0 && handle < B.ncat) B.catvol[handle] = value < 0 ? 0 : value; UNLOCK(); return; }
    Instance *n = inst_of(handle);
    if (n) switch (op) {
        case SOUND_START: if (n->state == 1) n->state = 2; break;
        case SOUND_PAUSE: if (n->state == 2) n->state = 3; break;
        case SOUND_RESUME: if (n->state == 3) n->state = 2; break;
        case SOUND_STOP: { int ms = B.cue[n->cue].fadeout; if (n->state == 2 && ms) { if (n->fade_step == 0) n->fade_step = 1000.f / ms / RATE; } else cut(n); break; }
        case SOUND_CUT: cut(n); break;
        case SOUND_VOLUME: n->volume = value < 0 ? 0 : value; break;
        case SOUND_PITCH: n->pitch = value; break;
    }
    UNLOCK();
}
int dnd_xna_sound_state(int handle) { if (state_ready <= 0) return 0; LOCK(); Instance *n = inst_of(handle); int r = n && n->state >= 2 && n->fade_step == 0 ? n->state == 3 ? 3 : 1 : 0; UNLOCK(); return r; }
int dnd_xna_sound_stat(int which) {
    switch (which) {
        case 0: return B.bytes; case 1: return st_starved; case 2: return st_reads; case 6: return st_worst; case 7: return st_dropped;
        case 3: { int n = 0; for (int i = 0; i < SLOTS; i++) n += slots[i].inst >= 0; return n; }
#ifdef GEKKO
        case 4: return stack_free(read_stack, READ_STACK); case 5: return stack_free(mix_stack, MIX_STACK);
#endif
    }
    return 0;
}
#ifdef DND_TEST_INPUT
float dnd_xna_sound_category_volume(int c) { return state_ready > 0 && c < B.ncat ? B.catvol[c] : -1; }
#endif

/* Antes de cerrar la tarjeta: espera a que termine la lectura en curso y no hace mas. */
void dnd_xna_sound_halt(void) {
    halted = 1;
#ifdef GEKKO
    for (int i = 0; reading && i < 200; i++) usleep(1000);
#endif
}
