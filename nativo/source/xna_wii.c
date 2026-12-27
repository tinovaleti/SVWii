/* Dibujo y controles para la capa compatible con XNA. En Wii usa GX; en PC
 * guarda las texturas y calcula los mismos vertices, para probar sin consola. */
#include "dnd_xna.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef GEKKO
#include <malloc.h>
#include <gccore.h>
#include <ogc/lwp_watchdog.h>
#include "svwii_mandos.h"
#include "dnd_wii_pad.h"
#endif

#ifdef GEKKO
#include <ogc/machine/processor.h>
#include <unistd.h>
#endif
#define MAX_PAGE 1024      /* tamano maximo de textura en GX */
#define EMPTY_PAGE 0       /* tipos de pagina de los .wtx: vacia, 16 colores, 256 colores, RGB5A3 */
#define CI4_PAGE 1
#define CI8_PAGE 2
#define RGB_PAGE 3
#define EFB_W 640
#define SPRITE_FLOATS 12
#define SPRITE_INTS 2
#define MAX_REPEATS 64

typedef struct {
    int w, h;              /* tamano que ve el juego */
    int pw, ph;            /* pixeles guardados (menor en un destino de dibujo grande) */
    int cols, rows, target, drawn, unread; /* unread: la placa la escribio y el procesador todavia no la miro */
    int side;              /* lado de cada pagina */
    uint16_t **page;       /* mosaicos; en un .wtx la paleta va antes */
    uint8_t *kind;         /* NULL: todas RGB5A3 */
    void *block;           /* .wtx entero, si las paginas apuntan ahi */
    int block_bytes, owned;
    char *name;            /* archivo de la SD del que salio: el bloque se puede soltar y volver a leer */
    int used;              /* ultimo cuadro en que hizo falta */
    int letters;           /* tipo de letra: se dibuja achicado y pide otro cuidado */
    int32_t *at, *seen;    /* por paginas: lugar de cada una en el archivo (y el final), y ultimo cuadro en que hizo falta */
} Tex;
#define PAGED_BYTES 65536u /* las imagenes de la SD mas grandes que esto se leen por paginas */
/* Las imagenes leidas de la SD no pasan de este total mientras haya alguna que el cuadro no use. */
#ifndef DND_IMAGE_BYTES
#define DND_IMAGE_BYTES (7680 * 1024)
#endif

static Tex *textures;
static int texture_cap, texture_bytes;
static int logical_w = 1280, logical_h = 720, target_id, wanted_id; /* target_id: donde esta la placa; wanted_id: donde quiere dibujar el juego */
static int view[4], clip[4];
static int last_loaded;
static int nquads;
static int stat_calls, stat_quads, last_calls, last_quads, frames;
static int efb_w = EFB_W, efb_h = 480;

static int align4(int v) { return (v + 3) & ~3; }
static void *image_memory(size_t bytes);
static void flush_quads(void);
#ifdef GEKKO
/* La tele recorta los bordes: en la pantalla se dibuja dentro de un margen negro, que se elige en la pantalla de botones. */
static int edge_x, edge_y;
static void gpu_wait(void);
#endif
static void forget_image(int id);
/* Un solo bloque para imagenes, pedido al empezar. La lista va ordenada por posicion. */
#define POOL_BLOCKS 1024
static struct { uint32_t at, size; bool file; } pool_used[POOL_BLOCKS];
static bool pool_low; /* las de la SD van desde abajo; las propias y lo prestado, desde arriba, para no partir el bloque */
static int pool_count; static uint8_t *pool; static bool pool_asked;
static void *pool_take(uint32_t bytes) {
    if (!pool_asked) { pool_asked = true; pool = aligned_alloc(32, DND_IMAGE_BYTES); }
    if (!pool || pool_count == POOL_BLOCKS) return NULL;
    bytes = (bytes + 31) & ~31u;
    int best = -1; uint32_t best_at = 0, best_room = UINT32_MAX;
    /* Las de la SD: el hueco mas justo. Las propias: solo por encima de todas las de la SD, asi al soltar esas queda un hueco entero. */
    for (int i = pool_count; i >= 0; i--) {
        uint32_t from = i ? pool_used[i - 1].at + pool_used[i - 1].size : 0, to = i < pool_count ? pool_used[i].at : DND_IMAGE_BYTES;
        if (to - from >= bytes) {
            if (!pool_low) { best = i; best_at = (to - bytes) & ~31u; break; }
            if (to - from <= best_room) { best = i; best_at = from; best_room = to - from; }
        }
        if (!pool_low && i && pool_used[i - 1].file) break;
    }
    if (best < 0) return NULL;
    memmove(pool_used + best + 1, pool_used + best, (pool_count - best) * sizeof *pool_used);
    pool_used[best].at = best_at; pool_used[best].size = bytes; pool_used[best].file = pool_low; pool_count++;
    return pool + best_at;
}
static void image_free(void *p) {
    if (!pool || (uint8_t *)p < pool || (uint8_t *)p >= pool + DND_IMAGE_BYTES) { free(p); return; }
    uint32_t at = (uint32_t)((uint8_t *)p - pool);
    for (int i = 0; i < pool_count; i++) if (pool_used[i].at == at) {
        memmove(pool_used + i, pool_used + i + 1, (--pool_count - i) * sizeof *pool_used); return;
    }
}
static Tex *wake(Tex *t);
static bool wake_page(Tex *t, int i);
static int page_w(const Tex *t, int c) { int w = t->pw - c * t->side; return w > t->side ? t->side : w; }
static int page_h(const Tex *t, int r) { int h = t->ph - r * t->side; return h > t->side ? t->side : h; }
static int page_bytes(const Tex *t, int c, int r) { return (align4(page_w(t, c)) * align4(page_h(t, r)) * 2 + 31) & ~31; }
static Tex *tex(int id) {
    if (id > 0 && id <= texture_cap && textures[id - 1].page) return &textures[id - 1];
    dnd_exception_throw(DND_EXCEPTION_INVALID_OPERATION, "Textura liberada o invalida.");
    return NULL;
}

/* RGB5A3: 555 opaco o 4443 con transparencia. Entrada: rojo en el byte bajo. */
static uint16_t encode(uint32_t c) {
    uint32_t r = c & 255, g = c >> 8 & 255, b = c >> 16 & 255, a = c >> 24;
    if (a >= 240) return 0x8000 | (r >> 3) << 10 | (g >> 3) << 5 | b >> 3;
    return (uint16_t)((a >> 5) << 12 | (r >> 4) << 8 | (g >> 4) << 4 | b >> 4);
}
static uint32_t decode(uint16_t p) {
    uint32_t r, g, b, a = 255;
    if (p & 0x8000) { r = p >> 10 & 31; g = p >> 5 & 31; b = p & 31; r = r << 3 | r >> 2; g = g << 3 | g >> 2; b = b << 3 | b >> 2; }
    else { a = p >> 12 & 7; a = a << 5 | a << 2 | a >> 1; r = (p >> 8 & 15) * 17; g = (p >> 4 & 15) * 17; b = (p & 15) * 17; }
    return r | g << 8 | b << 16 | a << 24;
}
static uint16_t *texel(const Tex *t, int x, int y) {
    int c = x / t->side, r = y / t->side, w = align4(page_w(t, c));
    x %= t->side; y %= t->side;
    return &t->page[r * t->cols + c][(y & ~3) * w + (x & ~3) * 4 + (y & 3) * 4 + (x & 3)];
}

static int palette_colors(int kind) { return kind == CI4_PAGE ? 16 : kind == CI8_PAGE ? 256 : 0; }
static uint32_t big16(const void *p) { const uint8_t *b = p; return b[0] << 8 | b[1]; }
/* Lee un pixel de cualquier tipo de pagina. */
static uint32_t pixel(const Tex *t, int x, int y) {
    if (!t->kind) return decode(*texel(t, x, y));
    int c = x / t->side, r = y / t->side, k = t->kind[r * t->cols + c], w = page_w(t, c), s;
    const uint8_t *p = (const uint8_t *)t->page[r * t->cols + c];
    x %= t->side; y %= t->side;
    if (k == EMPTY_PAGE) return 0;
    if (t->at) { if (!wake_page((Tex *)t, r * t->cols + c)) return 0; p = (const uint8_t *)t->page[r * t->cols + c]; }
    if (k == RGB_PAGE) return decode(big16(p + 2 * ((y & ~3) * align4(w) + (x & ~3) * 4 + (y & 3) * 4 + (x & 3))));
    w = (w + 7) & ~7;
    if (k == CI8_PAGE) s = p[(y & ~3) * w + (x & ~7) * 4 + (y & 3) * 8 + (x & 7)];
    else { int n = (y & ~7) * w + (x & ~7) * 8 + (y & 7) * 8 + (x & 7); s = n & 1 ? p[n / 2] & 15 : p[n / 2] >> 4; }
    return decode(big16(p - palette_colors(k) * 2 + s * 2));
}
static void drop_page(Tex *t, int i) {
    if (!t->page[i]) return;
    image_free((uint8_t *)t->page[i] - palette_colors(t->kind[i]) * 2); t->page[i] = NULL; texture_bytes -= t->at[i + 1] - t->at[i];
}
static void release_pages(Tex *t) {
    if (t->at) for (int i = 0; i < t->cols * t->rows; i++) drop_page(t, i);
    if (t->block) { if (t->owned) { texture_bytes -= t->block_bytes; image_free(t->block); } t->block = NULL; }
    else if (!t->kind) for (int r = 0; r < t->rows; r++)
        for (int c = 0; c < t->cols; c++)
            if (t->page[r * t->cols + c]) { texture_bytes -= page_bytes(t, c, r); image_free(t->page[r * t->cols + c]); }
    free(t->page); free(t->kind); free(t->name); free(t->at); free(t->seen);
    t->page = NULL; t->kind = NULL; t->name = NULL; t->at = t->seen = NULL;
}
static void settle(bool covered);
void dnd_xna_texture_free(int id) {
    if (id < 1 || id > texture_cap || !textures[id - 1].page) return;
    if (id == target_id && wanted_id != id) settle(false);
    Tex *t = &textures[id - 1];
#ifdef GEKKO
    gpu_wait();         /* GX puede estar leyendola */
#endif
    release_pages(t);
    memset(t, 0, sizeof *t);
    forget_image(id);   /* el numero se vuelve a usar para otra imagen */
}

static int new_slot(void) {
    int id = 0;
    while (id < texture_cap && textures[id].page) id++;
    if (id == texture_cap) {
        int cap = texture_cap ? texture_cap * 2 : 64;
        Tex *grown = realloc(textures, cap * sizeof *grown);
        if (!grown) return -1;
        memset(grown + texture_cap, 0, (cap - texture_cap) * sizeof *grown);
        textures = grown; texture_cap = cap;
    }
    memset(&textures[id], 0, sizeof *textures);
    return id;
}
static bool new_pages(Tex *t) {
    t->side = MAX_PAGE;
    t->cols = (t->pw + MAX_PAGE - 1) / MAX_PAGE; t->rows = (t->ph + MAX_PAGE - 1) / MAX_PAGE;
    t->page = calloc(t->cols * t->rows, sizeof *t->page);
    if (!t->page) return false;
    for (int r = 0; r < t->rows; r++)
        for (int c = 0; c < t->cols; c++) {
            int n = page_bytes(t, c, r);
            uint16_t *p = image_memory(n);
            if (!p) { release_pages(t); return false; }
            memset(p, 0, n);
#ifdef GEKKO
            DCFlushRange(p, n);
#endif
            t->page[r * t->cols + c] = p; texture_bytes += n;
        }
    return true;
}
/* El juego pinta a cada personaje en una imagen propia. Cuando descarta el personaje no la libera: en una PC lo hace el recolector.
   Aca se anota que objeto Texture2D tiene cada una; si el recolector ya no lo encuentra, nadie puede volver a dibujarla. */
#define OWNED 512
static struct { void *owner; int id, since; } owned_image[OWNED]; static int last_created; static bool owned_dead;
static void forget_image(int id) { for (int i = 0; i < OWNED; i++) if (owned_image[i].id == id) { owned_image[i].id = 0; owned_image[i].owner = NULL; } }
static bool reap_now; /* hace falta el lugar ya: no se esperan dos cuadros */
static void reap_images(void) {
    if (!owned_dead) return;
    owned_dead = false;
    for (int i = 0; i < OWNED; i++) if (owned_image[i].id && !owned_image[i].owner) {
        if (!owned_image[i].since) owned_image[i].since = frames + 1;
        if (!reap_now && frames < owned_image[i].since + 2) { owned_dead = true; continue; }
        flush_quads(); dnd_xna_texture_free(owned_image[i].id);
    }
}
static bool reap_all(void) { const bool some = owned_dead; reap_now = true; reap_images(); reap_now = false; return some; }
/* No entra una imagen: lo que el juego ya descarto (arreglos grandes prestados, imagenes de personajes) se suelta ahora mismo. */
static void make_room(void) {
#ifdef GEKKO
    extern DndManagedHeap *dnd_value_heap; void dnd_gc_collect(DndManagedHeap *, const DndRootSet *);
    dnd_gc_collect(dnd_value_heap, NULL); reap_all();
#endif
}
void dnd_xna_image_begin(void) { last_created = 0; }
void dnd_xna_image_owner(void *texture) {
    if (!last_created || !texture) return;
    for (int i = 0; i < OWNED; i++) if (!owned_image[i].id) { owned_image[i].owner = texture; owned_image[i].id = last_created; owned_image[i].since = 0; break; }
}
void dnd_xna_image_owners(bool (*alive)(void *)) { for (int i = 0; i < OWNED; i++) if (owned_image[i].owner && !alive(owned_image[i].owner)) { owned_image[i].owner = NULL; owned_dead = true; } }
int dnd_xna_texture_create(int w, int h, int target) {
    reap_images();
    int id = new_slot();
    if (id < 0) return 0;
    Tex *t = &textures[id];
    t->w = t->pw = w; t->h = t->ph = h; t->target = target;
    if (target) {          /* no puede superar la memoria de imagen de GX */
#ifdef GEKKO
        const int most_w = efb_w - 2 * edge_x, most_h = efb_h - 2 * edge_y;      /* igual que la pantalla: al pasarla no se vuelve a achicar */
#else
        const int most_w = efb_w, most_h = efb_h;
#endif
        if (t->pw > most_w) t->pw = most_w;
        if (t->ph > most_h) t->ph = most_h;
        t->pw = align4(t->pw); t->ph = align4(t->ph);
    }
    if (!new_pages(t)) { make_room(); t = &textures[id]; if (!new_pages(t)) return 0; }
    return last_created = id + 1;
}

/* Imagenes convertidas (.wtx). Primero busca las incluidas en el programa y despues en la SD. */
typedef struct { const char *name; const uint8_t *data; uint32_t size; } Embedded;
extern const Embedded dnd_xna_embedded[] __attribute__((weak));
static uint8_t *read_asset(const char *name, uint32_t *size, int *owned) {
    *owned = 0;
    if (dnd_xna_embedded) for (const Embedded *e = dnd_xna_embedded; e->name; e++) if (!strcmp(e->name, name)) { *size = e->size; return (uint8_t *)e->data; }
    char path[300];
#ifdef GEKKO
    bool dnd_wii_sd_mount(void);
    dnd_wii_sd_mount();
    snprintf(path, sizeof path, "sd:/svwii/%s", name);
#else
    snprintf(path, sizeof path, "%s", name);
#endif
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END); long n = ftell(f); rewind(f);
    const bool was = pool_low; pool_low = true; uint8_t *b = n > 32 ? image_memory((n + 31) & ~31) : NULL; if (!b && n > 32) { make_room(); b = image_memory((n + 31) & ~31); } pool_low = was;
    if (b && fread(b, 1, n, f) != (size_t)n) { image_free(b); b = NULL; }
    fclose(f);
    if (b) { *size = n; *owned = 1; }
    return b;
}
static int stat_reloads;
static void drop_wait(void) {
    flush_quads();
#ifdef GEKKO
    gpu_wait();
#endif
}
static void drop_found(Tex *t, int page) {
    drop_wait();
    if (page >= 0) { drop_page(t, page); return; }
    if (!t->block) return;
    texture_bytes -= t->block_bytes; image_free(t->block); t->block = NULL;
}
/* Suelta la imagen o pagina de archivo que hace mas que no se usa. Con `now`, tambien las de este cuadro. */
static bool drop_oldest(const Tex *keep, bool now) {
    Tex *oldest = NULL; int page = -1, when = 0;
    for (Tex *t = textures; t < textures + texture_cap; t++) {
        if (t == keep || !t->page || !t->name) continue;
        if (t->block && (now || t->used < frames - 2) && (!oldest || t->used < when)) { oldest = t; page = -1; when = t->used; }
        if (t->at) for (int i = 0; i < t->cols * t->rows; i++)
            if (t->page[i] && (now || t->seen[i] < frames - 2) && (!oldest || t->seen[i] < when)) { oldest = t; page = i; when = t->seen[i]; }
    }
    if (!oldest) return false;
    drop_found(oldest, page);
    return true;
}
/* Con todas en uso no conviene soltarlas todas, porque se releen en cada cuadro: se suelta la mas chica que deje un hueco suficiente. */
static bool drop_fitting(size_t bytes) {
    Tex *best = NULL; int page = -1; size_t size = 0;
    for (Tex *t = textures; t < textures + texture_cap; t++) {
        if (!t->page || !t->name) continue;
        if (t->block && (size_t)t->block_bytes >= bytes && (!best || (size_t)t->block_bytes < size)) { best = t; page = -1; size = t->block_bytes; }
        if (t->at) for (int i = 0; i < t->cols * t->rows; i++) { const size_t n = t->at[i + 1] - t->at[i]; if (t->page[i] && n >= bytes && (!best || n < size)) { best = t; page = i; size = n; } }
    }
    if (!best) return false;
    drop_found(best, page);
    return true;
}
static void *pool_make(size_t bytes) {
    void *p;
    while (!(p = pool_take((uint32_t)bytes)) && drop_oldest(NULL, false)) { }
    if (!p && drop_fitting(bytes + 64u)) p = pool_take((uint32_t)bytes);
    while (!p && drop_oldest(NULL, true)) p = pool_take((uint32_t)bytes);
    return p;
}
/* De la memoria comun solo si despues queda aire para el resto del programa. */
static void *spare_memory(size_t bytes) { void *p = aligned_alloc(32, bytes + 262144); if (!p) return NULL; free(p); return aligned_alloc(32, bytes); }
static void *image_memory(size_t bytes) {
    void *p;
    if (pool_low) while (!(p = pool_take((uint32_t)bytes)) && drop_oldest(NULL, false)) { }
    else p = pool_take((uint32_t)bytes);
    if (!p) p = spare_memory(bytes);
    /* Se suelta todo lo que se puede volver a leer: queda un solo hueco. */
    if (!p) p = pool_make(bytes);
    return p ? p : aligned_alloc(32, bytes);
}
/* Memoria prestada por un rato; las imagenes que se suelten se vuelven a leer. */
void *dnd_xna_lend(size_t bytes) {
    void *p = pool_take((uint32_t)bytes); if (!p) p = spare_memory(bytes);
    if (!p && reap_all()) p = pool_take((uint32_t)bytes);
    if (!p) p = pool_make(bytes);
    return p ? p : aligned_alloc(32, bytes);
}
void dnd_xna_lend_end(void *p) { if (p) image_free(p); }
#ifdef DND_GC_HISTOGRAM
void dnd_xna_report(void) {
    int own = 0, now = 0, idle = 0;
    for (Tex *t = textures; t < textures + texture_cap; t++) { if (!t->page) continue;
        int bytes = 0; if (t->at) { for (int i = 0; i < t->cols * t->rows; i++) if (t->page[i]) bytes += t->at[i + 1] - t->at[i]; } else if (t->block) bytes = t->block_bytes; else if (!t->name) for (int r = 0; r < t->rows; r++) for (int c = 0; c < t->cols; c++) if (t->page[r * t->cols + c]) bytes += page_bytes(t, c, r);
        if (t->name) { if (t->used >= frames - 1) now += bytes; else idle += bytes; } else own += bytes;
        if (t->name ? t->used >= frames - 1 && bytes > 100000 : bytes > 60000) SYS_Report("  IMG %s %dx%d %d KB usada hace %d\n", t->name ? t->name : "propia", t->w, t->h, (t->name ? bytes : bytes) >> 10, frames - t->used); }
    SYS_Report("IMAGENES propias %d KB, del cuadro %d KB, quietas %d KB\n", own >> 10, now >> 10, idle >> 10);
}
#endif
/* Deja lista una imagen para usarla: si se habia soltado, la vuelve a leer. */
static Tex *wake(Tex *t) {
    if (!t) return NULL;
    t->used = frames;
    if (!t->name || t->block || t->at) return t;
    uint32_t size = 0; int owned;
    uint8_t *b = read_asset(t->name, &size, &owned);
    if (!b || (int)size != t->block_bytes) { if (owned) image_free(b); dnd_exception_throw(b ? DND_EXCEPTION_INVALID_OPERATION : DND_EXCEPTION_OUT_OF_MEMORY, "No pude volver a leer una imagen."); return NULL; }
    uint32_t at = (16 + t->cols * t->rows * 4 + 31) & ~31u;
    for (int i = 0; i < t->cols * t->rows; i++) {
        int k = t->kind[i], x = page_w(t, i % t->cols), y = page_h(t, i / t->cols);
        uint32_t bytes = k == EMPTY_PAGE ? 0 : k == CI4_PAGE ? ((x + 7) & ~7) * ((y + 7) & ~7) / 2 : k == CI8_PAGE ? ((x + 7) & ~7) * align4(y) : align4(x) * align4(y) * 2;
        at += palette_colors(k) * 2; t->page[i] = (uint16_t *)(b + at); at = (at + bytes + 31) & ~31u;
    }
    t->block = b; texture_bytes += size; stat_reloads++;
#ifdef GEKKO
    DCFlushRange(b, size);
    GX_InvalidateTexAll();
#endif
    return t;
}
static FILE *open_asset(const char *name) {
    char path[300];
#ifdef GEKKO
    bool dnd_wii_sd_mount(void);
    dnd_wii_sd_mount();
    snprintf(path, sizeof path, "sd:/svwii/%s", name);
#else
    snprintf(path, sizeof path, "%s", name);
#endif
    return fopen(path, "rb");
}
static bool wake_page(Tex *t, int i) {
    if (!t->at) return true;
    t->seen[i] = frames;
    if (t->page[i] || t->kind[i] == EMPTY_PAGE) return true;
    const uint32_t bytes = t->at[i + 1] - t->at[i];
    const bool was = pool_low; pool_low = true; uint8_t *b = image_memory(bytes); if (!b) { make_room(); b = image_memory(bytes); } pool_low = was;
    FILE *f = b ? open_asset(t->name) : NULL;
    const bool ok = f && !fseek(f, t->at[i], SEEK_SET) && fread(b, 1, bytes, f) > (size_t)palette_colors(t->kind[i]) * 2;
    if (f) fclose(f);
    if (!ok) { if (b) image_free(b); dnd_exception_throw(b ? DND_EXCEPTION_INVALID_OPERATION : DND_EXCEPTION_OUT_OF_MEMORY, "No pude volver a leer una imagen."); return false; }
    t->page[i] = (uint16_t *)(b + palette_colors(t->kind[i]) * 2); texture_bytes += bytes; stat_reloads++;
#ifdef GEKKO
    DCFlushRange(b, bytes);
    GX_InvalidateTexAll();
#endif
    return true;
}
/* Deja anotado donde esta cada pagina de una imagen grande, sin leerlas. 0: no corresponde, se lee entera. */
static int load_paged(const char *name) {
    if (dnd_xna_embedded) for (const Embedded *e = dnd_xna_embedded; e->name; e++) if (!strcmp(e->name, name)) return 0;
    FILE *f = open_asset(name); if (!f) return 0;
    uint8_t head[16]; fseek(f, 0, SEEK_END); const uint32_t size = ftell(f); rewind(f);
    if (size <= PAGED_BYTES || fread(head, 1, 16, f) != 16 || memcmp(head, "WTX1", 4)) { fclose(f); return 0; }
    const int w = big16(head + 4), h = big16(head + 6), side = big16(head + 8), cols = big16(head + 10), rows = big16(head + 12), count = cols * rows;
    uint8_t *kinds = count > 1 && count < 4096 ? malloc(count * 4) : NULL;
    bool ok = kinds && w && h && side && side <= MAX_PAGE && !(side & 7) && cols == (w + side - 1) / side && rows == (h + side - 1) / side && fread(kinds, 4, count, f) == (size_t)count;
    fclose(f);
    int id = ok ? new_slot() : -1;
    if (id < 0) { free(kinds); return 0; }
    Tex *t = &textures[id];
    *t = (Tex){.w = w, .h = h, .pw = w, .ph = h, .cols = cols, .rows = rows, .side = side, .block_bytes = size, .owned = 1, .used = frames};
    t->page = calloc(count, sizeof *t->page); t->kind = malloc(count); t->at = malloc((count + 1) * sizeof *t->at); t->seen = calloc(count, sizeof *t->seen); t->name = strdup(name); t->letters = strstr(name, "Fonts/") != NULL;
    ok = t->page && t->kind && t->at && t->seen && t->name;
    uint32_t at = (16 + count * 4 + 31) & ~31u;
    for (int i = 0; ok && i < count; i++) {
        const int k = big16(kinds + i * 4), x = page_w(t, i % cols), y = page_h(t, i / cols);
        const uint32_t bytes = k == EMPTY_PAGE ? 0 : k == CI4_PAGE ? ((x + 7) & ~7) * ((y + 7) & ~7) / 2 : k == CI8_PAGE ? ((x + 7) & ~7) * align4(y) : align4(x) * align4(y) * 2;
        t->kind[i] = k; t->at[i] = at; at = (at + palette_colors(k) * 2 + bytes + 31) & ~31u; ok = k <= RGB_PAGE && at <= size;
    }
    free(kinds);
    if (!ok) { free(t->page); free(t->kind); free(t->at); free(t->seen); free(t->name); memset(t, 0, sizeof *t); return 0; }
    t->at[count] = at; last_loaded = 0;
    return id + 1;
}
int dnd_xna_texture_load(DndString *name) {
    char path[256]; uint32_t n = 0, size = 0; int owned;
    if (!name) return 0;
    for (; n < name->length && n < sizeof path - 5; n++) path[n] = name->chars[n] == '\\' ? '/' : (char)name->chars[n];
    strcpy(path + n, ".wtx");
    const int paged = load_paged(path); if (paged) return paged;
    uint8_t *b = read_asset(path, &size, &owned);
    if (!b) return 0;
    int w = big16(b + 4), h = big16(b + 6), side = big16(b + 8), cols = big16(b + 10), rows = big16(b + 12), count = cols * rows;
    uint32_t at = (16 + count * 4 + 31) & ~31u;
    int id = memcmp(b, "WTX1", 4) || !w || !h || !side || side > MAX_PAGE || side & 7 || cols != (w + side - 1) / side || rows != (h + side - 1) / side || at > size ? -1 : new_slot();
    if (id < 0) { if (owned) image_free(b); return 0; }
    Tex *t = &textures[id];
    *t = (Tex){.w = w, .h = h, .pw = w, .ph = h, .cols = cols, .rows = rows, .side = side, .block = b, .block_bytes = size, .owned = owned};
    t->page = calloc(count, sizeof *t->page); t->kind = malloc(count);
    bool ok = t->page && t->kind;
    if (owned) { texture_bytes += size; t->name = strdup(path); }
    t->letters = strstr(path, "Fonts/") != NULL;
    t->used = frames;
    last_loaded = size;
    for (int i = 0; ok && i < count; i++) {
        int k = big16(b + 16 + i * 4), x = page_w(t, i % cols), y = page_h(t, i / cols);
        uint32_t bytes = k == EMPTY_PAGE ? 0 : k == CI4_PAGE ? ((x + 7) & ~7) * ((y + 7) & ~7) / 2 : k == CI8_PAGE ? ((x + 7) & ~7) * align4(y) : align4(x) * align4(y) * 2;
        t->kind[i] = k; at += palette_colors(k) * 2;
        t->page[i] = (uint16_t *)(b + at);
        at = (at + bytes + 31) & ~31u;
        ok = k <= RGB_PAGE && at <= size;
    }
    if (!ok) { if (t->page) release_pages(t); else { if (owned) { texture_bytes -= size; image_free(b); } free(t->kind); free(t->name); } memset(t, 0, sizeof *t); return 0; }
#ifdef GEKKO
    DCFlushRange(b, size);
    GX_InvalidateTexAll();
#endif
    return id + 1;
}
int dnd_xna_texture_size(int id, int height) { Tex *t = tex(id); return t ? height ? t->h : t->w : 0; }

void dnd_xna_texture_set(int id, DndArray *pixels, int offset) {
    Tex *t = tex(id);
    if (!t) return;
    if (!pixels || offset < 0 || (int64_t)offset + (int64_t)t->w * t->h > pixels->length) {
        dnd_exception_throw(DND_EXCEPTION_ARGUMENT, "Faltan pixeles."); return;
    }
    const uint32_t *in = (const uint32_t *)pixels->data + offset;
#ifdef GEKKO
    gpu_wait();
#endif
    if (t->kind) {         /* venia de un .wtx: pasa a paginas comunes para poder escribirla */
        release_pages(t);
        if (!new_pages(t)) { dnd_exception_throw(DND_EXCEPTION_OUT_OF_MEMORY, "Sin memoria para la textura."); return; }
    }
    for (int y = 0; y < t->ph; y++)
        for (int x = 0; x < t->pw; x++) {
            int sx = x * t->w / t->pw, sy = y * t->h / t->ph;
            *texel(t, x, y) = encode(in[sy * t->w + sx]);
        }
#ifdef GEKKO
    for (int i = 0; i < t->cols * t->rows; i++) DCFlushRange(t->page[i], page_bytes(t, i % t->cols, i / t->cols));
    GX_InvalidateTexAll();
#endif
}

static void resolve_target(void);
void dnd_xna_texture_get(int id, int x, int y, int w, int h, DndArray *out, int offset) {
    Tex *t = tex(id);
    if (!t) return;
    if (!out || x < 0 || y < 0 || w < 0 || h < 0 || x + w > t->w || y + h > t->h || offset < 0 || (int64_t)offset + (int64_t)w * h > out->length) {
        dnd_exception_throw(DND_EXCEPTION_ARGUMENT, "Zona fuera de la textura."); return;
    }
    if (id == target_id) resolve_target();
    if (!wake(t)) return;
#ifdef GEKKO
    if (t->unread) { gpu_wait(); DCInvalidateRange(t->page[0], t->pw * t->ph * 2); t->unread = 0; }
#endif
    uint32_t *p = (uint32_t *)out->data + offset;
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++)
            *p++ = pixel(t, (x + i) * t->pw / t->w, (y + j) * t->ph / t->h);
}

/* ---- Salida: GX en la consola, contadores en PC ---- */
#ifdef GEKKO
static void *xfb[2];
void *dnd_xna_screen(void) { return xfb[0]; }
static int fb;
static GXRModeObj *mode;
static uint16_t *screen_copy;      /* pantalla a medio dibujar mientras se dibuja en una textura */
static int screen_drawn;
static bool ready;

/* Memoria que el programa apartaba para esto en la primera memoria (MEM1). La lista de ordenes de la placa va ahi: en la Wii real
   el procesador la escribe y la placa la lee casi a la vez, y con la lista en la segunda memoria la placa se colgaba. */
void *dnd_xna_low __attribute__((weak)); uint32_t dnd_xna_low_bytes __attribute__((weak));
static void *low_memory(uint32_t bytes) {
    bytes = (bytes + 31) & ~31u;
    if (dnd_xna_low_bytes < bytes) return memalign(32, bytes);
    void *p = dnd_xna_low; dnd_xna_low = (uint8_t *)p + bytes; dnd_xna_low_bytes -= bytes;
    return p;
}
/* La placa puede no contestar nunca. En vez de esperarla para siempre, a los dos segundos se la reinicia: se pierde ese cuadro y el juego sigue. */
void dnd_xna_hang(const char *report) __attribute__((weak));
static volatile bool gpu_done; static lwpq_t gpu_queue = LWP_TQUEUE_NULL; static uint8_t *gpu_fifo; static int gpu_hangs;
#define FIFO_BYTES (256 * 1024)      /* lo mismo aparta main.c */
static void set_size(int w, int h);
static void gpu_state(void);
static void gpu_finished(void) { gpu_done = true; LWP_ThreadBroadcast(gpu_queue); }
static void gpu_recover(void) {
    vu16 *cp = (vu16 *)0xCC000000; vu32 *pi = (vu32 *)0xCC003000; gpu_hangs++;
    #define PAIR(n) ((u32)cp[(n) + 1] << 16 | cp[n])
    const u32 status = cp[0], control = cp[1], space = PAIR(24), wrote = PAIR(26), at = PAIR(28), cpu = pi[5];
    if (dnd_xna_hang && gpu_hangs <= 20) {
        static char b[900]; int k = snprintf(b, sizeof b, "   placa colgada %d: cuadro %d, estado %04x control %04x, lista %p, faltan %u, escribe %08x (procesador %08x), lee %08x, dibujos %d, destino %d, ordenes:",
            gpu_hangs, frames, (unsigned)status, (unsigned)control, gpu_fifo, (unsigned)space, (unsigned)wrote, (unsigned)cpu, (unsigned)at, stat_quads, target_id);
        const u32 base = MEM_VIRTUAL_TO_PHYSICAL(gpu_fifo), off = (at & ~3u) - base;
        if (off < FIFO_BYTES) for (int i = -24; i < 16 && k < (int)sizeof b - 12; i++) k += snprintf(b + k, sizeof b - k, "%s%08x", i ? " " : " | ", (unsigned)((vu32 *)MEM_K0_TO_K1(gpu_fifo))[(off / 4 + i) & (FIFO_BYTES / 4 - 1)]);
        dnd_xna_hang(b);
    }
    GX_AbortFrame(); GX_SetDrawDoneCallback(gpu_finished); gpu_state();
    for (int i = 0; i < texture_cap; i++) textures[i].unread = 0;
}
static void gpu_wait(void) {
    u32 level;
    gpu_done = false; GX_SetDrawDone();
    const u64 since = gettime(); bool hung = false;
    _CPU_ISR_Disable(level);
    while (!gpu_done) {
        const struct timespec pause = {0, 250000000};
        LWP_ThreadTimedSleep(gpu_queue, &pause);
        if (!gpu_done && ticks_to_millisecs(gettime() - since) >= 2000) { hung = true; break; }
    }
    _CPU_ISR_Restore(level);
    if (hung) gpu_recover();
}

static int out_w(void) { return target_id ? textures[target_id - 1].pw : efb_w - 2 * edge_x; }
static int out_h(void) { return target_id ? textures[target_id - 1].ph : efb_h - 2 * edge_y; }
static void set_scissor(int x, int y, int w, int h) { GX_SetScissor(x + (target_id ? 0 : edge_x), y + (target_id ? 0 : edge_y), w, h); }
static void bot_recorte(int w, int h) { set_scissor(0, 0, w, h); }
static void set_size(int w, int h) {
    GX_SetViewport(target_id ? 0 : edge_x, target_id ? 0 : edge_y, w, h, 0, 1);
    Mtx44 proj;
    guOrtho(proj, 0, h, 0, w, 0, 1);
    GX_LoadProjectionMtx(proj, GX_ORTHOGRAPHIC);
}

/* Todo lo que la placa tiene que saber antes de dibujar: al arrancar y despues de reiniciarla. */
static void gpu_state(void) {
    static bool again;
    if (again) {           /* lo que la biblioteca pone una sola vez y un reinicio puede haber dejado a medias */
        for (int i = 0; i < 2; i++) GX_SetTevSwapMode(GX_TEVSTAGE0 + i, GX_TEV_SWAP0, GX_TEV_SWAP0), GX_SetTevDirect(GX_TEVSTAGE0 + i);
        GX_SetNumIndStages(0); GX_SetCurrentMtx(GX_PNMTX0); GX_SetClipMode(GX_CLIP_ENABLE); GX_SetScissorBoxOffset(0, 0);
        GX_SetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0); GX_SetColorUpdate(GX_TRUE); GX_SetAlphaUpdate(GX_TRUE); GX_SetDstAlpha(GX_DISABLE, 0);
        GX_SetZTexture(GX_ZT_DISABLE, GX_TF_Z8, 0); GX_SetNumTevStages(1);
    }
    again = true;
    GX_SetCopyClear((GXColor){0, 0, 0, 255}, GX_MAX_Z24);
    u32 lines = GX_SetDispCopyYScale(GX_GetYScaleFactor(mode->efbHeight, mode->xfbHeight));
    GX_SetDispCopySrc(0, 0, mode->fbWidth, mode->efbHeight);
    GX_SetDispCopyDst(mode->fbWidth, lines);
    GX_SetCopyFilter(mode->aa, mode->sample_pattern, GX_TRUE, mode->vfilter);
    GX_SetFieldMode(mode->field_rendering, mode->viHeight == 2 * mode->xfbHeight ? GX_ENABLE : GX_DISABLE);
    GX_SetPixelFmt(target_id ? GX_PF_RGBA6_Z24 : GX_PF_RGB8_Z24, GX_ZC_LINEAR);
    GX_SetCullMode(GX_CULL_NONE);
    GX_SetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GX_ClearVtxDesc();
    GX_SetVtxDesc(GX_VA_POS, GX_DIRECT);
    GX_SetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GX_SetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_F32, 0);
    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GX_SetNumChans(1);
    GX_SetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_REG, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
    GX_SetNumTexGens(1);
    GX_SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GX_SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GX_SetTevOp(GX_TEVSTAGE0, GX_MODULATE);
    set_size(out_w(), out_h());
    GX_InvVtxCache();
    GX_InvalidateTexAll();
}
static void gx_setup(void) {
    gpu_fifo = low_memory(FIFO_BYTES);
    VIDEO_Init();
    mode = VIDEO_GetPreferredMode(NULL);
    efb_w = mode->fbWidth; efb_h = mode->efbHeight;
    for (int i = 0; i < 2; i++) {
        xfb[i] = low_memory(VIDEO_GetFrameBufferSize(mode)); DCInvalidateRange(xfb[i], VIDEO_GetFrameBufferSize(mode)); xfb[i] = MEM_K0_TO_K1(xfb[i]);
        VIDEO_ClearFrameBuffer(mode, xfb[i], COLOR_BLACK);
    }
    VIDEO_Configure(mode);
    VIDEO_SetNextFramebuffer(xfb[0]);
    VIDEO_SetBlack(false);
    VIDEO_Flush();
    VIDEO_WaitVSync();
    if (mode->viTVMode & VI_NON_INTERLACE) VIDEO_WaitVSync();
    LWP_InitQueue(&gpu_queue);
    void *fifo = gpu_fifo;
    memset(fifo, 0, FIFO_BYTES); DCFlushRange(fifo, FIFO_BYTES);      /* si quedara algo en la cache, despues pisaria ordenes */
    GX_Init(fifo, FIFO_BYTES); GX_SetDrawDoneCallback(gpu_finished);
    bot_cargar();
    edge_x = bot_margen[1] * 8; edge_y = bot_margen[0] * 8; gpu_state();
    screen_copy = memalign(32, efb_w * efb_h * 2); DCInvalidateRange(screen_copy, efb_w * efb_h * 2);
    WPAD_Init();
    WPAD_SetDataFormat(WPAD_CHAN_ALL, WPAD_FMT_BTNS_ACC_IR);
    ready = true;

}

/* Copia lo dibujado (memoria interna de GX) a una textura. */
static void copy_out(void *to, int w, int h, u32 format) {
    GX_SetTexCopySrc(target_id ? 0 : edge_x, target_id ? 0 : edge_y, w, h);
    GX_SetTexCopyDst(w, h, format, GX_FALSE);
    GX_SetCopyFilter(GX_FALSE, NULL, GX_FALSE, NULL);
    GX_CopyTex(to, GX_FALSE);
    GX_PixModeSync();
    GX_SetCopyFilter(mode->aa, mode->sample_pattern, GX_TRUE, mode->vfilter);
    GX_InvalidateTexAll();
}
static void plain_state(void) {
    Mtx id;
    guMtxIdentity(id);
    GX_LoadPosMtxImm(id, GX_PNMTX0);
    GX_SetNumTevStages(1);
    set_scissor(0, 0, out_w(), out_h());
}
static void quad(int w, int h, u32 rgba) {
    GX_Begin(GX_QUADS, GX_VTXFMT0, 4);
    GX_Position2f32(0, 0); GX_Color1u32(rgba); GX_TexCoord2f32(0, 0);
    GX_Position2f32(w, 0); GX_Color1u32(rgba); GX_TexCoord2f32(1, 0);
    GX_Position2f32(w, h); GX_Color1u32(rgba); GX_TexCoord2f32(1, 1);
    GX_Position2f32(0, h); GX_Color1u32(rgba); GX_TexCoord2f32(0, 1);
    GX_End();
}
static void copy_in(void *from, int w, int h, u32 format) {
    GXTexObj obj;
    GX_InitTexObj(&obj, from, w, h, format, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GX_InitTexObjFilterMode(&obj, GX_NEAR, GX_NEAR);
    GX_LoadTexObj(&obj, GX_TEXMAP0);
    GX_SetTevOp(GX_TEVSTAGE0, GX_REPLACE);
    GX_SetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_COPY);
    plain_state();
    quad(w, h, 0xffffffff);
    GX_SetTevOp(GX_TEVSTAGE0, GX_MODULATE);
}
static void resolve_target(void) {
    if (!target_id) return;
    Tex *t = &textures[target_id - 1];
    if (!t->drawn) return;
    copy_out(t->page[0], t->pw, t->ph, GX_TF_RGB5A3);
    t->unread = 1;
}
static void fill(uint32_t abgr) {
    GX_SetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    GX_SetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_COPY);
    plain_state();
    quad(out_w(), out_h(), __builtin_bswap32(abgr));
    GX_SetTevOp(GX_TEVSTAGE0, GX_MODULATE);
}
/* Pinta de negro el margen. Las texturas en las que dibuja el juego (la de las luces va en negativo) se arman desde la
 * esquina de la memoria de imagen y ahi quedaban restos, a la vista alrededor de la pantalla. */
static void margen_negro(void) {
    if (target_id || (!edge_x && !edge_y)) return;
    const int w = efb_w, h = efb_h, box[4][4] = {{0, 0, w, edge_y}, {0, h - edge_y, w, h}, {0, edge_y, edge_x, h - edge_y}, {w - edge_x, edge_y, w, h - edge_y}};
    Mtx44 proj; Mtx id;
    GX_SetTevOp(GX_TEVSTAGE0, GX_PASSCLR); GX_SetNumTevStages(1);
    GX_SetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_COPY);
    guMtxIdentity(id); GX_LoadPosMtxImm(id, GX_PNMTX0);
    GX_SetScissor(0, 0, w, h); GX_SetViewport(0, 0, w, h, 0, 1);
    guOrtho(proj, 0, h, 0, w, 0, 1); GX_LoadProjectionMtx(proj, GX_ORTHOGRAPHIC);
    GX_Begin(GX_QUADS, GX_VTXFMT0, 16);
    for (int i = 0; i < 4; i++) for (int k = 0; k < 4; k++) {
        GX_Position2f32(box[i][k == 1 || k == 2 ? 2 : 0], box[i][k >= 2 ? 3 : 1]); GX_Color1u32(0x000000ff); GX_TexCoord2f32(0, 0);
    }
    GX_End();
    GX_SetTevOp(GX_TEVSTAGE0, GX_MODULATE);
    set_size(out_w(), out_h()); set_scissor(0, 0, out_w(), out_h());
}
static void apply_scissor(int x0, int y0, int x1, int y1) { set_scissor(x0, y0, x1 - x0, y1 - y0); }

static u8 factor(int f, int source) {
    switch (f) {
        case 0: return GX_BL_ONE;
        case 1: return GX_BL_ZERO;
        case 2: return source ? GX_BL_ONE : GX_BL_SRCCLR;      /* como origen lo resuelve el TEV */
        case 3: return source ? GX_BL_ONE : GX_BL_INVSRCCLR;
        case 4: return GX_BL_SRCALPHA;
        case 5: return GX_BL_INVSRCALPHA;
        case 6: return source ? GX_BL_DSTCLR : GX_BL_ONE;
        case 7: return source ? GX_BL_INVDSTCLR : GX_BL_ONE;
        case 8: return GX_BL_DSTALPHA;
        case 9: return GX_BL_INVDSTALPHA;
        default: return GX_BL_ONE;
    }
}
static int linear, wrap_mode, squared;
static void apply_state(int state, const float *m) {
    int src = state & 15, dst = state >> 4 & 15, fn = state >> 8 & 3;
    linear = state >> 12 & 1;
    /* GX resta sin factores: destino menos origen. */
    if (fn == 2) GX_SetBlendMode(GX_BM_SUBTRACT, GX_BL_ONE, GX_BL_ONE, GX_LO_CLEAR);
    else GX_SetBlendMode(GX_BM_BLEND, factor(src, 1), factor(dst, 0), GX_LO_CLEAR);
    squared = src == 2;
    if (src == 2) {        /* origen multiplicado por si mismo */
        GX_SetNumTevStages(2);
        GX_SetTevOrder(GX_TEVSTAGE1, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLORNULL);
        GX_SetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_CPREV, GX_CC_CPREV, GX_CC_ZERO);
        GX_SetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GX_SetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
        GX_SetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    } else GX_SetNumTevStages(1);
    (void)m; Mtx p; guMtxIdentity(p);      /* sprite() ya entrega puntos de la pantalla */
    GX_LoadPosMtxImm(p, GX_PNMTX0);
}
static void bind(const Tex *t, int c, int r, int linear) {
    GXTexObj obj;
    int i = r * t->cols + c, kind = t->kind ? t->kind[i] : RGB_PAGE;
    if (kind == CI4_PAGE || kind == CI8_PAGE) {
        GXTlutObj pal;
        GX_InitTlutObj(&pal, (uint8_t *)t->page[i] - palette_colors(kind) * 2, GX_TL_RGB5A3, palette_colors(kind));
        GX_LoadTlut(&pal, GX_TLUT0);
        GX_InitTexObjCI(&obj, t->page[i], page_w(t, c), page_h(t, r), kind == CI4_PAGE ? GX_TF_CI4 : GX_TF_CI8, GX_CLAMP, GX_CLAMP, GX_FALSE, GX_TLUT0);
    } else GX_InitTexObj(&obj, t->page[i], page_w(t, c), page_h(t, r), GX_TF_RGB5A3, GX_CLAMP, GX_CLAMP, GX_FALSE);
    u8 f = linear ? GX_LINEAR : GX_NEAR;
    GX_InitTexObjFilterMode(&obj, f, f);
    GX_LoadTexObj(&obj, GX_TEXMAP0);
}
#else
static int linear, wrap_mode, screen_drawn;
static float host_box[4];
static void resolve_target(void) {}
static void fill(uint32_t abgr) {
    if (!target_id) return;
    Tex *t = &textures[target_id - 1];
    for (int y = 0; y < t->ph; y++) for (int x = 0; x < t->pw; x++) *texel(t, x, y) = encode(abgr);
}
static void apply_scissor(int x0, int y0, int x1, int y1) { (void)x0; (void)y0; (void)x1; (void)y1; }
static float host_m[6];
static void apply_state(int state, const float *m) { linear = state >> 12 & 1; memcpy(host_m, m, sizeof host_m); }
static void bind(const Tex *t, int c, int r, int linear) { (void)linear; (void)t; (void)c; (void)r; }
static int out_w(void) { return target_id ? textures[target_id - 1].pw : efb_w; }
static int out_h(void) { return target_id ? textures[target_id - 1].ph : efb_h; }
#endif

void dnd_xna_init(int w, int h) { dnd_xna_sound_start();
#ifdef GEKKO
    if (!ready) gx_setup();
#endif
    logical_w = w; logical_h = h;
}
void dnd_xna_viewport(int x, int y, int w, int h) { view[0] = x; view[1] = y; view[2] = w; view[3] = h; }
void dnd_xna_scissor(int x, int y, int w, int h) { clip[0] = x; clip[1] = y; clip[2] = w; clip[3] = h; }
void dnd_xna_clear(int abgr) {
    settle(true);
    fill((uint32_t)abgr);
    if (target_id) textures[target_id - 1].drawn = 1; else screen_drawn = 1;
}

void dnd_xna_target(int id, int w, int h) {
    Tex *next = id ? tex(id) : NULL;
    if (id && (!next || !next->target)) {
        if (next) dnd_exception_throw(DND_EXCEPTION_INVALID_OPERATION, "La textura no es un destino de dibujo.");
        return;
    }
    if (w > 0 && h > 0) { logical_w = w; logical_h = h; }
    wanted_id = id;
}
/* Lleva la placa al destino que pidio el juego. `covered`: enseguida se borra todo, no hace falta traer lo anterior. */
static void settle(bool covered) {
    int id = wanted_id;
    if (id == target_id) return;
#ifdef GEKKO
    Tex *next = id ? &textures[id - 1] : NULL;
    if (target_id && textures[target_id - 1].page) resolve_target();
    else if (!target_id && screen_drawn) copy_out(screen_copy, out_w(), out_h(), GX_TF_RGB565);
    GX_PixModeSync();
    /* Solo RGBA6 guarda transparencia; la pantalla usa todos los bits en color. */
    GX_SetPixelFmt(id ? GX_PF_RGBA6_Z24 : GX_PF_RGB8_Z24, GX_ZC_LINEAR);
    target_id = id;
    set_size(out_w(), out_h());
    if (covered) { }
    else if (id) {
        if (next->drawn) copy_in(next->page[0], next->pw, next->ph, GX_TF_RGB5A3);
        else fill(0);
    } else if (screen_drawn) copy_in(screen_copy, out_w(), out_h(), GX_TF_RGB565);
    else fill(0xff000000u);          /* si no, quedaba a la vista lo ultimo dibujado en la textura */
#endif
    target_id = id;
}

#ifndef DND_GC_FRAME_US
#define DND_GC_FRAME_US 3000
#endif
extern uint32_t dnd_camino_adentro __attribute__((weak));
void dnd_xna_present(void) {
    if (&dnd_camino_adentro) dnd_camino_adentro = 0;
    dnd_gc_step(DND_GC_FRAME_US);
    wanted_id = 0; settle(false);
#ifdef GEKKO
#ifdef DND_TRACE_THROW
    /* Solo para pruebas: cuanto trabajo hubo en cada cuadro, sin contar la espera de la pantalla. */
    static u64 awake; static u32 worst, total;
    if (awake) { u32 us = (u32)ticks_to_microsecs(gettime() - awake); total += us; if (us > worst) worst = us; if (us > 50000) SYS_Report("LENTO cuadro %d: %u us\n", frames, us); }
#ifdef DND_GC_HISTOGRAM
    if (frames % 120 == 119) SYS_Report("SONIDO memoria %d, cortes %d, lecturas %d, sonando %d, peor lectura %d, perdidos %d\n", dnd_xna_sound_stat(0), dnd_xna_sound_stat(1), dnd_xna_sound_stat(2), dnd_xna_sound_stat(3), dnd_xna_sound_stat(6), dnd_xna_sound_stat(7));
#endif
#ifdef DND_GC_HISTOGRAM
    if (frames % 120 == 119) { static int seen, told; if (stat_reloads - seen > 400 && told < 6) { told++; SYS_Report("RELEE %d\n", stat_reloads - seen); dnd_xna_report(); } seen = stat_reloads; }
#endif
    if (frames % 120 == 119) { SYS_Report("cuadros %d: promedio %u us, peor %u us, %d dibujos, imagenes %d KB, releidas %d, libre %u KB\n", frames + 1, total / 120, worst, stat_quads, texture_bytes >> 10, stat_reloads, (unsigned)((SYS_GetArena1Size() + SYS_GetArena2Size()) >> 10)); worst = total = 0; }
#endif
    bool bot_sigue;
    do {
    if (edge_x != bot_margen[1] * 8 || edge_y != bot_margen[0] * 8) { edge_x = bot_margen[1] * 8; edge_y = bot_margen[0] * 8; set_size(out_w(), out_h()); }
    bot_sigue = bot_dibujar(out_w(), out_h());
    fb ^= 1;
    GX_SetColorUpdate(GX_TRUE);
    margen_negro();
    GX_CopyDisp(xfb[fb], GX_TRUE);
    gpu_wait();
    VIDEO_SetNextFramebuffer(xfb[fb]);
    VIDEO_Flush();
    VIDEO_WaitVSync();
    } while (bot_sigue && bot_pausa());
#ifdef DND_TRACE_THROW
    awake = gettime();
#endif
#endif
    screen_drawn = 0; frames++;
    last_calls = stat_calls; last_quads = stat_quads; stat_calls = stat_quads = 0;
}

#ifdef GEKKO
/* Letras achicadas: cada punto de la tele promedia cuatro lecturas filtradas, para que un trazo de un punto pese lo mismo caiga donde caiga.
   Suma 3/8 de cada una en vez de 1/4: a la mitad de tamano, lo fino necesita algo mas de fuerza para leerse. */
static void soft_on(int w, int h) {
    static const float at[4][2] = {{-.5f, -.35f}, {.5f, -.35f}, {-.5f, .35f}, {.5f, .35f}};
    GX_SetNumTexGens(4); GX_SetNumTevStages(5);
    for (int i = 0; i < 4; i++) {
        Mtx m; guMtxIdentity(m); m[0][3] = at[i][0] / w; m[1][3] = at[i][1] / h; GX_LoadTexMtxImm(m, GX_TEXMTX0 + 3 * i, GX_MTX2x4);
        GX_SetTexCoordGen(GX_TEXCOORD0 + i, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0 + 3 * i);
        GX_SetTevOrder(GX_TEVSTAGE0 + i, GX_TEXCOORD0 + i, GX_TEXMAP0, GX_COLOR0A0);
        GX_SetTevKColorSel(GX_TEVSTAGE0 + i, GX_TEV_KCSEL_3_8); GX_SetTevKAlphaSel(GX_TEVSTAGE0 + i, GX_TEV_KASEL_3_8);
        GX_SetTevColorIn(GX_TEVSTAGE0 + i, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, i ? GX_CC_CPREV : GX_CC_ZERO);
        GX_SetTevAlphaIn(GX_TEVSTAGE0 + i, GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST, i ? GX_CA_APREV : GX_CA_ZERO);
    }
    GX_SetTevOrder(GX_TEVSTAGE4, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GX_SetTevColorIn(GX_TEVSTAGE4, GX_CC_ZERO, GX_CC_CPREV, GX_CC_RASC, GX_CC_ZERO);
    GX_SetTevAlphaIn(GX_TEVSTAGE4, GX_CA_ZERO, GX_CA_APREV, GX_CA_RASA, GX_CA_ZERO);
    for (int i = 0; i < 5; i++) { GX_SetTevColorOp(GX_TEVSTAGE0 + i, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV); GX_SetTevAlphaOp(GX_TEVSTAGE0 + i, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV); }
}
static void soft_off(void) {
    GX_SetNumTexGens(1); GX_SetNumTevStages(1); GX_SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GX_SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0); GX_SetTevOp(GX_TEVSTAGE0, GX_MODULATE);
}
#endif
typedef struct { float x, y, u, v; } Corner;
typedef struct { int tex, page, linear; uint32_t rgba; Corner c[4]; } Quad;
#define QUADS 1024
static Quad quads[QUADS];

static void flush_quads(void) {
    static bool flushing; if (flushing) return; /* soltar una imagen mientras se dibuja: lo ya mandado alcanza */
    flushing = true;
    for (int i = 0; i < nquads;) {
        int j = i;
        while (j < nquads && quads[j].tex == quads[i].tex && quads[j].page == quads[i].page && quads[j].linear == quads[i].linear) j++;
        Tex *t = wake(&textures[quads[i].tex - 1]);
        if (!t || !wake_page(t, quads[i].page)) { i = j; continue; }
        bind(t, quads[i].page % t->cols, quads[i].page / t->cols, quads[i].linear);
#ifdef GEKKO
        const bool soft = quads[i].linear == 2; if (soft) soft_on(page_w(t, quads[i].page % t->cols), page_h(t, quads[i].page / t->cols));
        GX_Begin(GX_QUADS, GX_VTXFMT0, (j - i) * 4);
        for (; i < j; i++)
            for (int k = 0; k < 4; k++) {
                GX_Position2f32(quads[i].c[k].x, quads[i].c[k].y);
                GX_Color1u32(quads[i].rgba);
                GX_TexCoord2f32(quads[i].c[k].u, quads[i].c[k].v);
            }
        GX_End();
        if (soft) soft_off();
#else
        const float *m = host_m; const Corner *a = &quads[j - 1].c[0], *b = &quads[j - 1].c[2];
        host_box[0] = a->x * m[0] + a->y * m[2] + m[4]; host_box[1] = a->x * m[1] + a->y * m[3] + m[5];
        host_box[2] = b->x * m[0] + b->y * m[2] + m[4]; host_box[3] = b->x * m[1] + b->y * m[3] + m[5];
        i = j;
#endif
        stat_calls++;
    }
    stat_quads += nquads;
    nquads = 0; flushing = false;
}

/* Parte un tramo de la imagen en los limites de pagina y, si se repite, en cada repeticion. */
typedef struct { float a, b, base; int page; } Span;
static int split(float from, float to, int size, int side, int pages, Span *out, int max) {
    int n = 0;
    float at = from;
    while (at < to && n < max) {
        float base = wrap_mode ? floorf(at / size) * size : 0, local = at - base, end;
        int page = local < 0 ? 0 : (int)(local / side);
        if (page >= pages) page = pages - 1;
        end = page == pages - 1 ? (wrap_mode ? base + size : to) : base + (page + 1) * side;
        if (end > to) end = to;
        if (end <= at) break;
        out[n++] = (Span){at, end, base + page * side, page};
        at = end;
    }
    return n;
}

static float place[6];      /* lleva del juego a la pantalla, en puntos de la tele */
#ifdef GEKKO
/* El juego dibuja en 1280x720 y la tele tiene la mitad de puntos a lo ancho. Lleva el cuadrado a puntos de la tele y evita dos fallas:
   - un cuadrado agrandado que termina en medio de un punto lee a veces la imagen vecina, y al moverse se ven lineas entre las baldosas: se lo apoya en puntos enteros.
   - uno achicado se saltea columnas enteras, y las letras finas desaparecen: se promedia, sin salir del recorte (las letras, con soft_on). `w` y `h`: pagina; `uw` y `vh`: recorte. */
static void fit(Quad *q, bool letters, int w, int h, float uw, float vh) {
    for (int k = 0; k < 4; k++) {
        const float x = q->c[k].x, y = q->c[k].y;
        q->c[k].x = x * place[0] + y * place[2] + place[4]; q->c[k].y = x * place[1] + y * place[3] + place[5];
    }
    /* derecho: el lado de arriba es horizontal y el de la izquierda, vertical */
    if (fabsf(q->c[0].y - q->c[1].y) > .01f || fabsf(q->c[0].x - q->c[3].x) > .01f) return;
    const float sx = fabsf(q->c[1].x - q->c[0].x), sy = fabsf(q->c[3].y - q->c[0].y);
    if (!(sx < 1e6f && sy < 1e6f)) return;
    const bool small_x = sx < uw * .95f && uw > 1.01f, small_y = sy < vh * .95f && vh > 1.01f;
    if (!small_x) {
        float a = floorf(q->c[0].x + .5f), b = floorf(q->c[1].x + .5f); if (a == b && sx > 0) b = q->c[1].x > q->c[0].x ? a + 1 : a - 1;
        q->c[0].x = q->c[3].x = a; q->c[1].x = q->c[2].x = b;
    }
    if (!small_y) {
        float a = floorf(q->c[0].y + .5f), b = floorf(q->c[3].y + .5f); if (a == b && sy > 0) b = q->c[3].y > q->c[0].y ? a + 1 : a - 1;
        q->c[0].y = q->c[1].y = a; q->c[2].y = q->c[3].y = b;
    }
    if (!small_x && !small_y) return;
    q->linear = letters && !squared ? 2 : 1; if (letters) return;      /* las letras traen un borde vacio alrededor: no hace falta achicar el recorte */
    const float iu = (uw > 1 ? .5f : uw * .5f) / w, iv = (vh > 1 ? .5f : vh * .5f) / h;
    q->c[0].u += iu; q->c[3].u += iu; q->c[1].u -= iu; q->c[2].u -= iu;
    q->c[0].v += iv; q->c[1].v += iv; q->c[2].v -= iv; q->c[3].v -= iv;
}
#endif
static void sprite(const float *s, int packed, uint32_t color) {
    int id = packed & 0xffffff, effects = packed >> 24 & 3;
    Tex *t = wake(tex(id));
    if (!t) return;
    if (id == target_id) { dnd_exception_throw(DND_EXCEPTION_INVALID_OPERATION, "Se dibuja una textura sobre si misma."); return; }
    float px = (float)t->pw / t->w, py = (float)t->ph / t->h;
    float sx = s[2], sy = s[3], sw = s[4], sh = s[5];
    if (sw <= 0 || sh <= 0) return;
    float co = 1, si = 0;
    if (s[10] != 0) { co = cosf(s[10]); si = sinf(s[10]); }
    Span xs[MAX_REPEATS], ys[MAX_REPEATS];
    int nx = split(sx * px, (sx + sw) * px, t->pw, t->side, t->cols, xs, MAX_REPEATS), ny = split(sy * py, (sy + sh) * py, t->ph, t->side, t->rows, ys, MAX_REPEATS);
    for (int j = 0; j < ny; j++)
        for (int i = 0; i < nx; i++) {
            if (t->kind && !t->kind[ys[j].page * t->cols + xs[i].page]) continue;
            if (nquads == QUADS) flush_quads();
            Quad *q = &quads[nquads++];
            q->tex = id; q->page = ys[j].page * t->cols + xs[i].page; q->rgba = __builtin_bswap32(color);
            float iw = 1.0f / page_w(t, xs[i].page), ih = 1.0f / page_h(t, ys[j].page);
            for (int k = 0; k < 4; k++) {
                float u = k == 1 || k == 2 ? xs[i].b : xs[i].a, v = k >= 2 ? ys[j].b : ys[j].a;
                /* Posicion dentro del recorte, espejada si hace falta, y despues origen, escala y giro. */
                float lx = u / px - sx, ly = v / py - sy;
                if (effects & 1) lx = sw - lx;
                if (effects & 2) ly = sh - ly;
                lx = (lx - s[6]) * s[8]; ly = (ly - s[7]) * s[9];
                q->c[k] = (Corner){s[0] + lx * co - ly * si, s[1] + lx * si + ly * co, (u - xs[i].base) * iw, (v - ys[j].base) * ih};
            }
            q->linear = linear;
#ifdef GEKKO
            fit(q, t->letters, page_w(t, xs[i].page), page_h(t, ys[j].page), xs[i].b - xs[i].a, ys[j].b - ys[j].a);
            /* Al cambiar de lugar el juego manda mapas enteros a miles de pasos de la vista: lo que no toca la pantalla no se dibuja (tampoco si una cuenta dio NaN). */
            float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
            for (int k = 0; k < 4; k++) {
                const float x = q->c[k].x, y = q->c[k].y;
                if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y;
            }
            if (!(x1 >= 0 && y1 >= 0 && x0 <= out_w() && y0 <= out_h() && x1 < 1e6f && y1 < 1e6f && x0 > -1e6f && y0 > -1e6f)) nquads--;
#endif
        }
}

static const float *sort_sprites;
static const int32_t *sort_info;
static int sort_mode;
static int compare(const void *pa, const void *pb) {
    int a = *(const int *)pa, b = *(const int *)pb;
    if (sort_mode == 2) {
        int x = sort_info[a * SPRITE_INTS] & 0xffffff, y = sort_info[b * SPRITE_INTS] & 0xffffff;
        if (x != y) return x < y ? -1 : 1;
    } else {
        float x = sort_sprites[a * SPRITE_FLOATS + 11], y = sort_sprites[b * SPRITE_FLOATS + 11];
        if (x != y) return (x < y) == (sort_mode == 4) ? -1 : 1;
    }
    return a < b ? -1 : 1;
}

void dnd_xna_batch(DndArray *sprites, DndArray *info, int count, DndArray *matrix, int state) {
    static int *order, order_cap;
    const float *s = (const float *)sprites->data;
    const int32_t *n = (const int32_t *)info->data;
    int mode_bits = state >> 16 & 7, x0 = clip[0], y0 = clip[1], x1 = clip[0] + clip[2], y1 = clip[1] + clip[3];
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > logical_w) x1 = logical_w;
    if (y1 > logical_h) y1 = logical_h;
    if (x1 <= x0 || y1 <= y0) return;
    settle(false);
    apply_scissor(x0 * out_w() / logical_w, y0 * out_h() / logical_h, (x1 * out_w() + logical_w - 1) / logical_w, (y1 * out_h() + logical_h - 1) / logical_h);
    apply_state(state, (const float *)matrix->data);
    wrap_mode = state >> 13 & 1;
    { const float *m = (const float *)matrix->data, kx = (float)out_w() / logical_w, ky = (float)out_h() / logical_h;
      place[0] = m[0] * kx; place[1] = m[1] * ky; place[2] = m[2] * kx; place[3] = m[3] * ky; place[4] = (m[4] + view[0]) * kx; place[5] = (m[5] + view[1]) * ky; }
    if (target_id) textures[target_id - 1].drawn = 1; else screen_drawn = 1;
    if (mode_bits >= 2) {
        if (count > order_cap) {
            int *grown = realloc(order, count * sizeof *grown);
            if (!grown) { dnd_exception_throw(DND_EXCEPTION_OUT_OF_MEMORY, "Sin memoria para ordenar."); return; }
            order = grown; order_cap = count;
        }
        for (int i = 0; i < count; i++) order[i] = i;
        sort_sprites = s; sort_info = n; sort_mode = mode_bits;
        qsort(order, count, sizeof *order, compare);
    }
    for (int i = 0; i < count && !dnd_exception_pending(); i++) {
        int k = mode_bits >= 2 ? order[i] : i;
        sprite(s + k * SPRITE_FLOATS, n[k * SPRITE_INTS], (uint32_t)n[k * SPRITE_INTS + 1]);
    }
    flush_quads();
}

int dnd_xna_stat(int which) {
    switch (which) {
        case 0: return last_calls;
        case 1: return last_quads;
        case 2: return texture_bytes;
        case 3: return frames;
        case 5: return last_loaded;
#ifdef GEKKO
        case 4: return (int)(SYS_GetArena1Size() + SYS_GetArena2Size());
#else
        case 6: case 7: case 8: case 9: return (int)lroundf(host_box[which - 6]);
#endif
        default: return 0;
    }
}

extern int dnd_host_pad(int p, int frame) __attribute__((weak));
extern int dnd_host_pointer(float *position, int frame) __attribute__((weak));
/* ---- Controles. Los bits son los de Microsoft.Xna.Framework.Input.Buttons ---- */
enum { UP = 1, DOWN = 2, LEFT = 4, RIGHT = 8, START = 16, BACK = 32, LS = 64, RS = 128, LB = 256, RB = 512, BIG = 2048, A = 4096, B = 8192, X = 16384, Y = 32768 };
#ifdef GEKKO
static u32 gc_connected;
static float stick(int v, int max) { float f = (float)v / max; return f > 1 ? 1 : f < -1 ? -1 : f; }
#ifdef DND_REAL_INPUT
static int real_pad(int p, DndArray *axes);
int dnd_xna_pad(int p, DndArray *axes) { int b = real_pad(p, axes); static int was; float *q = (float *)axes->data; int now = b ^ (q[0] > .5f) << 1 ^ (q[0] < -.5f) << 2 ^ (q[1] > .5f) << 5 ^ (q[1] < -.5f) << 6; if (!p && now != was) { was = now; SYS_Report("MANDO %x palanca %d %d gatillos %d %d\n", b, (int)(q[0] * 100), (int)(q[1] * 100), (int)(q[4] * 100), (int)(q[5] * 100)); } return b; }
static int real_pad(int p, DndArray *axes) {
#else
int dnd_xna_pad(int p, DndArray *axes) {
#endif
    float *o = (float *)axes->data;
    int bits = 0;
    if (p == 0) { WPAD_ScanPads(); gc_connected = PAD_ScanPads(); }
#ifdef DND_REAL_INPUT
    if (p < 2) dnd_host_pad(p, frames);
#elif defined DND_TEST_INPUT
    if (p == 1) { memset(axes->data, 0, 24); return dnd_host_pad(p, frames); }
    if (p == 0) { extern float dnd_host_stick __attribute__((weak)); memset(axes->data, 0, 24); int b = dnd_host_pad(p, frames); if (&dnd_host_stick) o[1] = dnd_host_stick; return b; }
#endif
    memset(o, 0, 6 * sizeof *o);
    #define MAP(held, from, to) if ((held) & (from)) bits |= (to)
    bool gc = gc_connected >> p & 1;
    if (gc) {
        u32 h = PAD_ButtonsHeld(p);
        MAP(h, PAD_BUTTON_A, A); MAP(h, PAD_BUTTON_B, B); MAP(h, PAD_BUTTON_X, X); MAP(h, PAD_BUTTON_Y, Y);
        MAP(h, PAD_BUTTON_START, START); MAP(h, PAD_TRIGGER_Z, BACK); if (h & PAD_TRIGGER_L) o[4] = 1; if (h & PAD_TRIGGER_R) o[5] = 1;   /* objeto anterior y siguiente */
        MAP(h, PAD_BUTTON_UP, UP); MAP(h, PAD_BUTTON_DOWN, DOWN); MAP(h, PAD_BUTTON_LEFT, LEFT); MAP(h, PAD_BUTTON_RIGHT, RIGHT);
        o[0] = stick(PAD_StickX(p), 72); o[1] = stick(PAD_StickY(p), 72);
        o[2] = stick(PAD_SubStickX(p), 60); o[3] = stick(PAD_SubStickY(p), 60);
    }
    #undef MAP
    float w[6] = {0};
    int wii = pad_read(p, w);
    if (wii < 0) return gc ? bits : -1;
    if (bot_abierta(p)) { memset(o, 0, 6 * sizeof *o); return 0; }
    if (gc) {
        /* Hay dos mandos conectados y en Dolphin las mismas teclas mueven los dos: vale uno solo, el ultimo que se uso solo.
           La palanca de GameCube manda siempre. A y B del Wiimote (el clic) pasan igual: no comparten teclas. */
        static bool wii_owns[4];
        bool gc_stick = fabsf(o[0]) > .24f || fabsf(o[1]) > .24f;
        bool gc_any = bits || gc_stick || o[2] || o[3] || o[4] || o[5];
        bool wii_any = pads[p].held & ~(WPAD_BUTTON_A | WPAD_BUTTON_B) || w[0] || w[1];
        if (gc_stick && !p) click.pointing = false;   /* eligio con la palanca: A acepta lo elegido */
        if (gc_stick || (gc_any && !wii_any)) wii_owns[p] = false;
        else if (wii_any && !gc_any) wii_owns[p] = true;
        if (!wii_owns[p]) {
            if (!(pads[p].held & ~(WPAD_BUTTON_A | WPAD_BUTTON_B))) bits |= wii;
            return bits;
        }
    }
    memcpy(o, w, sizeof w);
    return wii;
}
int dnd_xna_pointer(DndArray *position) {
#ifdef DND_REAL_INPUT
    { int r = pad_pointer((float *)position->data, logical_w, logical_h); static int was; float *q = (float *)position->data; static int n; if ((r & 6) != was || (r & 1 && ++n)) SYS_Report("PUNTERO %d %d %d\n", r, (int)q[0], (int)q[1]); was = r & 6; return r; }
#elif defined DND_TEST_INPUT
    return dnd_host_pointer((float *)position->data, frames);
#endif
    return pad_pointer((float *)position->data, logical_w, logical_h);
}
#else
/* En las pruebas de PC un guion externo puede apretar botones. */
int dnd_xna_pad(int p, DndArray *axes) { memset(axes->data, 0, 24); if (dnd_host_pad) return dnd_host_pad(p, frames); return p ? -1 : (frames == 3 ? A : 0); }
int dnd_xna_pointer(DndArray *position) { return dnd_host_pointer ? dnd_host_pointer((float *)position->data, frames) : 0; }
#endif
