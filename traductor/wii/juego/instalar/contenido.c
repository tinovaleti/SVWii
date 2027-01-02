/* Imagenes, mapas y datos: lee los .xnb de la copia de cada persona y escribe lo que lee el port en Wii.
 * Va de a un archivo. Mismo resultado que imagenes.c, el conversor de computadora. No incluye ningun archivo de juego. */
#include "comun.h"
#include <dirent.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32;
static int sin_memoria;

/* ---- LZX, con la ventana de 64 KB y los cuadros de 32 KB que usan los .xnb ---- */
#define FAST 9
typedef struct { u16 count[17], symbol[656], fast[1 << FAST]; } Tree;   /* fast: simbolo << 4 | largo, para codigos cortos */
typedef struct {
    const u8 *in; size_t pos, end; u32 bits; int have;
    u8 main_len[512], length_len[249]; Tree main, length, aligned;
    u32 r[3]; int started, type, bad; u32 left, size;
} Lzx;
static u32 bits(Lzx *z, int n) {
    if (!n) return 0;
    while (z->have < n) {
        u32 w = 0;
        if (z->pos + 1 < z->end) w = z->in[z->pos] | z->in[z->pos + 1] << 8; else if (z->pos > z->end + 8) { z->bad = 1; return 0; }
        z->pos += 2; z->bits = z->bits << 16 | w; z->have += 16;
    }
    z->have -= n;
    return z->bits >> z->have & ((1u << n) - 1);
}
static void build(Tree *t, const u8 *len, int n) {
    u16 at[18] = {0};
    memset(t->count, 0, sizeof t->count);
    for (int i = 0; i < n; i++) t->count[len[i]]++;
    t->count[0] = 0;
    for (int i = 1; i <= 16; i++) at[i + 1] = at[i] + t->count[i];
    for (int i = 0; i < n; i++) if (len[i]) t->symbol[at[len[i]]++] = i;
    memset(t->fast, 0, sizeof t->fast);
    for (int l = 1, code = 0, index = 0; l <= FAST; l++, code <<= 1) for (int c = 0; c < t->count[l]; c++, code++, index++) {
        if (code >> l) return;
        for (int k = 0; k < 1 << (FAST - l); k++) t->fast[code << (FAST - l) | k] = t->symbol[index] << 4 | l;
    }
}
static int symbol(Lzx *z, const Tree *t) {
    int code = 0, first = 0, index = 0;
    if (z->have < FAST && z->pos + 1 < z->end) { z->bits = z->bits << 16 | z->in[z->pos] | z->in[z->pos + 1] << 8; z->pos += 2; z->have += 16; }
    if (z->have >= FAST) { int f = t->fast[z->bits >> (z->have - FAST) & ((1 << FAST) - 1)]; if (f) { z->have -= f & 15; return f >> 4; } }
    for (int l = 1; l <= 16; l++) {
        code |= bits(z, 1);
        int c = t->count[l];
        if (code - first < c) return t->symbol[index + code - first];
        index += c; first = (first + c) << 1; code <<= 1;
    }
    z->bad = 1;
    return 0;
}
static void lengths(Lzx *z, u8 *len, int from, int to) {
    u8 pre[20]; Tree t;
    for (int i = 0; i < 20; i++) pre[i] = bits(z, 4);
    build(&t, pre, 20);
    while (from < to && !z->bad) {
        int s = symbol(z, &t), n = 1, v;
        if (s == 17) { n = 4 + bits(z, 4); v = 0; }
        else if (s == 18) { n = 20 + bits(z, 5); v = 0; }
        else if (s == 19) { n = 4 + bits(z, 1); int k = symbol(z, &t); if (k > 16) { z->bad = 1; return; } v = (len[from] - k + 17) % 17; }
        else v = (len[from] - s + 17) % 17;
        while (n-- && from < to) len[from++] = v;
    }
}
static int frame(Lzx *z, u8 *out, size_t *at, size_t total, u32 want) {
    static int extra[36]; static u32 base[36];
    if (!base[35]) for (int i = 0, b = 0; i < 36; i++) { extra[i] = i < 4 ? 0 : i / 2 - 1; base[i] = b; b += 1 << extra[i]; }
    if (!z->started) { if (bits(z, 1)) { bits(z, 16); bits(z, 16); } z->r[0] = z->r[1] = z->r[2] = 1; z->started = 1; }
    size_t stop = *at + want;
    if (stop > total) return 0;
    while (*at < stop && !z->bad) {
        if (!z->left) {
            if (z->type == 3 && z->size & 1) z->pos++;
            z->type = bits(z, 3); z->size = z->left = bits(z, 16) << 8; z->left |= bits(z, 8); z->size = z->left;
            if (z->type == 2) { u8 a[8]; for (int i = 0; i < 8; i++) a[i] = bits(z, 3); build(&z->aligned, a, 8); }
            if (z->type == 1 || z->type == 2) {
                lengths(z, z->main_len, 0, 256); lengths(z, z->main_len, 256, 512); build(&z->main, z->main_len, 512);
                lengths(z, z->length_len, 0, 249); build(&z->length, z->length_len, 249);
            } else if (z->type == 3) {
                if (z->have >= 16) { z->have -= 16; z->pos -= 2; }
                if (z->have == 0) bits(z, 16);
                z->have = 0;
                for (int i = 0; i < 3; i++) { if (z->pos + 4 > z->end) return 0; z->r[i] = z->in[z->pos] | z->in[z->pos + 1] << 8 | z->in[z->pos + 2] << 16 | (u32)z->in[z->pos + 3] << 24; z->pos += 4; }
            } else return 0;
        }
        if (z->type == 3) {
            u32 n = z->left; if (n > stop - *at) n = stop - *at;
            if (z->pos + n > z->end) return 0;
            memcpy(out + *at, z->in + z->pos, n); z->pos += n; *at += n; z->left -= n;
            continue;
        }
        int m = symbol(z, &z->main);
        if (m < 256) { out[(*at)++] = m; z->left--; continue; }
        m -= 256;
        u32 n = m & 7, slot = m >> 3, d;
        if (n == 7) n += symbol(z, &z->length);
        n += 2;
        if (slot < 3) { d = z->r[slot]; z->r[slot] = z->r[0]; z->r[0] = d; }
        else {
            int e = extra[slot];
            d = base[slot] - 2;
            if (z->type == 2 && e >= 3) { d += bits(z, e - 3) << 3; d += symbol(z, &z->aligned); } else d += bits(z, e);
            z->r[2] = z->r[1]; z->r[1] = z->r[0]; z->r[0] = d;
        }
        if (n > z->left || n > total - *at || !d) return 0;
        z->left -= n;
        for (; n; n--, (*at)++) out[*at] = d > *at ? 0 : out[*at - d];
    }
    return !z->bad;
}

/* Contenido sin cabecera ni compresion. Lo comprimido se lee de a un cuadro, asi en memoria queda solo el resultado. */
/* Lo grande se pide solo mientras dura la instalacion: despues esa memoria es del juego. */
static struct { u8 cuadro[65536 + 16], obuf[65536]; u16 slot_of[65536]; u32 stamp[65536]; Lzx lz; } *G;
#define cuadro G->cuadro
#define obuf G->obuf
#define slot_of G->slot_of
#define stamp G->stamp
#define TOPE (64u << 20)      /* ningun archivo del juego se acerca; en la consola no entraria */
static u8 *abrir(const char *ruta, size_t *tam) {
    FILE *f = fopen(ruta, "rb"); u8 h[14], *out = NULL;
    if (!f) return NULL;
    setvbuf(f, NULL, _IOFBF, 32768);
    if (fread(h, 1, 10, f) != 10 || memcmp(h, "XNB", 3)) goto mal;
    if (!(h[5] & 0x80)) {
        fseek(f, 0, SEEK_END); long n = ftell(f) - 10; fseek(f, 10, SEEK_SET);
        if (h[5] & 0x40 || n <= 0 || n > (long)TOPE) goto mal;
        if (!(out = malloc(n + 16))) { sin_memoria = 1; goto mal; }
        if (fread(out, 1, n, f) != (size_t)n) goto mal;
        fclose(f); *tam = n; return out;
    }
    if (fread(h + 10, 1, 4, f) != 4) goto mal;
    size_t total = h[10] | h[11] << 8 | h[12] << 16 | (u32)h[13] << 24, at = 0;
    Lzx *z = &G->lz; memset(z, 0, sizeof *z);
    if (total > TOPE) goto mal;
    if (!(out = malloc(total + 16))) { sin_memoria = 1; goto mal; }
    while (at < total) {
        u32 want = 0x8000, len; u8 p[3];
        if (fread(p, 1, 2, f) != 2) break;
        if (p[0] == 0xff) { if (fread(p + 2, 1, 1, f) != 1) break; want = p[1] << 8 | p[2]; if (fread(p, 1, 2, f) != 2) break; }
        len = p[0] << 8 | p[1];
        if (!len || fread(cuadro, 1, len, f) != len) break;
        if (want > total - at) want = total - at;
        z->in = cuadro; z->pos = 0; z->end = len; z->have = 0; z->bits = 0;
        if (!frame(z, out, &at, total, want)) break;
    }
    if (at != total) goto mal;
    fclose(f); *tam = total; return out;
mal:
    free(out); fclose(f); return NULL;
}

/* ---- Imagen ---- */
typedef struct { int w, h; u8 *px; const u8 *after; u8 *own; const u8 *body; u16 *c; } Image;
static u32 varint(const u8 **p) { u32 v = 0; int s = 0; u8 c; do { c = *(*p)++; v |= (u32)(c & 127) << s; s += 7; } while (c & 128 && s < 35); return v; }
static u32 le(const u8 **p) { u32 v = (*p)[0] | (*p)[1] << 8 | (*p)[2] << 16 | (u32)(*p)[3] << 24; *p += 4; return v; }
/* DXT1, DXT3 y DXT5 (formatos 4, 5 y 6) a RGBA. */
static u8 *expand(const u8 *b, int w, int h, int format) {
    u8 *out = malloc((size_t)w * h * 4);
    if (!out) { sin_memoria = 1; return NULL; }
    for (int y = 0; out && y < h; y += 4) for (int x = 0; x < w; x += 4) {
        u8 alpha[16]; memset(alpha, 255, 16);
        if (format == 5) { for (int i = 0; i < 16; i++) alpha[i] = (b[i / 2] >> (i & 1) * 4 & 15) * 17; b += 8; }
        if (format == 6) {
            int a[8] = { b[0], b[1] }; uint64_t v = 0;
            for (int i = 2; i < 8; i++) a[i] = a[0] > a[1] ? ((8 - i) * a[0] + (i - 1) * a[1]) / 7 : i < 6 ? ((6 - i) * a[0] + (i - 1) * a[1]) / 5 : i == 6 ? 0 : 255;
            for (int i = 0; i < 6; i++) v |= (uint64_t)b[2 + i] << 8 * i;
            for (int i = 0; i < 16; i++) alpha[i] = a[v >> 3 * i & 7];
            b += 8;
        }
        int c0 = b[0] | b[1] << 8, c1 = b[2] | b[3] << 8, c[4][3], clear = format == 4 && c0 <= c1; u32 v = b[4] | b[5] << 8 | b[6] << 16 | (u32)b[7] << 24; b += 8;
        for (int k = 0; k < 2; k++) { int q = k ? c1 : c0; c[k][0] = (q >> 11) * 255 / 31; c[k][1] = (q >> 5 & 63) * 255 / 63; c[k][2] = (q & 31) * 255 / 31; }
        for (int k = 0; k < 3; k++) { c[2][k] = clear ? (c[0][k] + c[1][k]) / 2 : (2 * c[0][k] + c[1][k]) / 3; c[3][k] = clear ? 0 : (c[0][k] + 2 * c[1][k]) / 3; }
        for (int i = 0; i < 16; i++) {
            int px = x + i % 4, py = y + i / 4, k = v >> 2 * i & 3; if (px >= w || py >= h) continue;
            u8 *o = out + ((size_t)py * w + px) * 4; o[0] = c[k][0]; o[1] = c[k][1]; o[2] = c[k][2]; o[3] = clear && k == 3 ? 0 : alpha[i];
        }
    }
    return out;
}
/* 1: Texture2D; 2: la textura de una SpriteFont; 0: otra cosa */
static int find_image(const u8 *b, size_t n, Image *im) {
    /* Despues de los n bytes hay 16 mas pedidos: alcanzan para un numero que empiece antes del final. */
    const u8 *p = b, *end = b + n; u32 readers = varint(&p); int texture = -1, font = -1;
    if (readers > 64) return 0;
    for (u32 i = 0; i < readers; i++) {
        if (p >= end) return 0;
        u32 l = varint(&p);
        if (p >= end || end - p < 4 || l > (size_t)(end - p) - 4) return 0;
        if (l > 45 && !memcmp(p, "Microsoft.Xna.Framework.Content.Texture2DReader", 47)) texture = i;
        if (l > 45 && !memcmp(p, "Microsoft.Xna.Framework.Content.SpriteFontReade", 47)) font = i;
        p += l + 4;
    }
    if (p >= end) return 0;
    varint(&p); im->own = NULL;
    if (p >= end) return 0;
    int kind = (int)varint(&p) - 1, out = 1;
    if (kind == font && font >= 0) { out = 2; im->body = p; if (p >= end) return 0; kind = (int)varint(&p) - 1; }
    if (kind != texture || texture < 0) return 0;
    if (p > end || end - p < 20) return 0;
    u32 format = le(&p), w = le(&p), h = le(&p); le(&p); u32 size = le(&p);
    if (size > (size_t)(end - p) || !w || !h || w > 65535 || h > 65535 || (uint64_t)w * h * 4 > TOPE) return 0;      /* en el .wtx las medidas van en 16 bits */
    im->w = w; im->h = h;
    im->after = p + size;
    if (format >= 4 && format <= 6 && size == (w + 3) / 4 * ((h + 3) / 4) * (format == 4 ? 8 : 16)) im->px = im->own = expand(p, im->w, im->h, format);
    else if (format == 0 && size == w * h * 4) im->px = (u8 *)p;
    else return 0;
    return out;
}
/* RGB5A3, el mismo redondeo que xna_wii.c */
static u16 encode(const u8 *c) {
    if (!c[3]) return 0;
    if (c[3] >= 240) return 0x8000 | (c[0] >> 3) << 10 | (c[1] >> 3) << 5 | c[2] >> 3;
    return (c[3] >> 5) << 12 | (c[0] >> 4) << 8 | (c[1] >> 4) << 4 | c[2] >> 4;
}
enum { EMPTY, CI4, CI8, RGB };
static u32 now;
/* Colores distintos de una pagina (corta en 257). */
static int palette(const Image *im, int x0, int y0, int w, int h, u16 *pal) {
    int n = 0; now++;
    for (int y = y0; y < y0 + h; y++) for (int x = x0; x < x0 + w; x++) {
        u16 c = im->c[(size_t)y * im->w + x];
        if (stamp[c] != now) { if (n == 256) return 257; stamp[c] = now; slot_of[c] = n; pal[n++] = c; }
    }
    return n;
}
static int kind_of(int colors, const u16 *pal) { return colors == 1 && !pal[0] ? EMPTY : colors <= 16 ? CI4 : colors <= 256 ? CI8 : RGB; }

/* Escritura con un bloque propio: en la SD conviene escribir de a mucho. */
static size_t on, ototal; static FILE *of; static int omal;
static void vaciar(void) { if (on && fwrite(obuf, 1, on, of) != on) omal = 1; on = 0; }
static inline void o8(int v) { if (on == sizeof obuf) vaciar(); obuf[on++] = v; ototal++; }
static inline void o16(int v) { o8(v >> 8 & 255); o8(v & 255); }
static void obloque(const void *p, size_t n) { vaciar(); if (n && fwrite(p, 1, n, of) != n) omal = 1; ototal += n; }
static int abrir_salida(const char *ruta) { of = fopen(ruta, "wb"); if (!of) return 0; setvbuf(of, NULL, _IONBF, 0); on = ototal = 0; omal = 0; return 1; }
static size_t cerrar(void) { vaciar(); if (fclose(of)) omal = 1; return omal ? 0 : ototal; }
/* .wtx: "WTX1", ancho, alto, pagina, columnas, filas, y por pagina: tipo, colores, paleta y mosaicos.
 * Todo en big-endian y alineado a 32 bytes, para leerlo directo a memoria. */
static size_t escribir_wtx(const Image *im, const char *ruta, int page) {
    u16 pal[257];
    if (!abrir_salida(ruta)) return 0;
    int cols = (im->w + page - 1) / page, rows = (im->h + page - 1) / page;
    o8('W'); o8('T'); o8('X'); o8('1'); o16(im->w); o16(im->h); o16(page); o16(cols); o16(rows); o16(0);
    for (int i = 0; i < cols * rows; i++) {
        int x = i % cols * page, y = i / cols * page, w = im->w - x < page ? im->w - x : page, h = im->h - y < page ? im->h - y : page;
        int n = palette(im, x, y, w, h, pal); o16(kind_of(n, pal)); o16(n > 256 ? 0 : n);
    }
    while (ototal & 31) o8(0);
    for (int i = 0; i < cols * rows; i++) {
        int x0 = i % cols * page, y0 = i / cols * page, w = im->w - x0 < page ? im->w - x0 : page, h = im->h - y0 < page ? im->h - y0 : page;
        int n = palette(im, x0, y0, w, h, pal), kind = kind_of(n, pal), bw = kind == RGB ? 4 : 8, bh = kind == CI4 ? 8 : 4;
        if (kind == EMPTY) continue;
        if (kind != RGB) for (int k = 0; k < (kind == CI4 ? 16 : 256); k++) o16(k < n ? pal[k] : 0);
        for (int y = 0; y < h; y += bh) for (int x = 0; x < w; x += bw)
            for (int j = 0; j < bh; j++) for (int k = 0, half = 0; k < bw; k++) {
                u16 c = x + k < w && y + j < h ? im->c[(size_t)(y0 + y + j) * im->w + x0 + x + k] : 0;
                int s = stamp[c] == now ? slot_of[c] : 0;
                if (kind == RGB) o16(c); else if (kind == CI8) o8(s); else if (k & 1) o8(half << 4 | s); else half = s;
            }
        while (ototal & 31) o8(0);
    }
    return cerrar();
}
static char hecha[1024];      /* ultima carpeta creada: no se vuelve a pedir */
static void carpetas(const char *ruta) {
    char t[1024]; snprintf(t, sizeof t, "%s", ruta); char *fin = strrchr(t, '/'); if (!fin) return;
    *fin = 0; if (!strcmp(t, hecha)) return;
    snprintf(hecha, sizeof hecha, "%s", t); *fin = '/';
    for (char *c = t + 1; *c; c++) if (*c == '/' && c[-1] != ':') { *c = 0; mkdir(t, 0755); *c = '/'; }
}
/* Un archivo de datos: lo mismo sin comprimir. De una fuente se guardan las medidas sin la imagen. */
static size_t escribir_datos(const u8 *b, size_t n, const u8 *cut, const u8 *resume, const char *ruta) {
    size_t first = cut ? (size_t)(cut - b) : n, second = cut ? n - (size_t)(resume - b) : 0, total = first + second + 10;
    u8 head[10] = { 'X', 'N', 'B', 'w', 5, 0, total, total >> 8, total >> 16, total >> 24 };
    if (!abrir_salida(ruta)) return 0;
    for (int i = 0; i < 10; i++) o8(head[i]);
    obloque(b, first); if (second) obloque(resume, second);
    return cerrar();
}
/* Traducciones: el port usa solo los textos en ingles. */
static int traducida(const char *ruta) {
    const char *name = strrchr(ruta, '/') ? strrchr(ruta, '/') + 1 : ruta, *dot = strchr(name, '.');
    return (dot && strcmp(dot, ".xnb")) || !strncmp(name, "Chinese", 7) || !strncmp(name, "Japanese", 8) || !strncmp(name, "Korean", 6);
}
static int uno(const char *ruta, const char *salida, Cuenta *c) {
    size_t n; u8 *b = abrir(ruta, &n); Image im; char t[1024]; int bien = 0, kind;
    if (!b) return 0;
    snprintf(t, sizeof t, "%s", salida); carpetas(t); char *ext = strrchr(t, '.');
    if ((kind = find_image(b, n, &im)) && im.px) {
        im.c = (u16 *)im.px; size_t k = (size_t)im.w * im.h;
        if ((uintptr_t)im.px & 1) { memmove(im.px - 1, im.px, k * 4); im.c = (u16 *)(im.px - 1); }   /* el byte de antes ya se leyo */
        u8 *px = (u8 *)im.c;
        for (size_t i = 0; i < k; i++) { u8 q[4] = { px[i * 4], px[i * 4 + 1], px[i * 4 + 2], px[i * 4 + 3] }; im.c[i] = encode(q); }
        strcpy(ext, ".wtx"); size_t s = escribir_wtx(&im, t, 256); c->escrito += s; bien = s != 0;
        if (kind == 1) c->imagenes++;
        else {
            c->fuentes++; strcpy(ext, ".xnb");
            s = escribir_datos(b, n, im.body, im.after, t); c->escrito += s; c->datos++; bien &= s != 0;
        }
        free(im.own);
    } else if (!kind) { strcpy(ext, ".xnb"); size_t s = escribir_datos(b, n, NULL, NULL, t); c->escrito += s; c->datos++; bien = s != 0; }
    free(b);
    return bien;
}

/* ---- Lista de archivos: rutas dentro de Content, todas en un bloque ---- */
static char *nombres; static size_t nn, ncap; static u32 *lista, nl, lcap;
static int agregar(const char *r) {
    size_t l = strlen(r) + 1;
    if (nn + l > ncap) { char *p = realloc(nombres, ncap + 65536); if (!p) return 0; nombres = p; ncap += 65536; }
    if (nl == lcap) { u32 *p = realloc(lista, (lcap + 1024) * sizeof *p); if (!p) return 0; lista = p; lcap += 1024; }
    lista[nl++] = nn; memcpy(nombres + nn, r, l); nn += l; return 1;
}
static int recorrer(const char *base, const char *sub, Cuenta *c) {
    char a[1024], r[1024]; snprintf(a, sizeof a, "%s%s%s", base, *sub ? "/" : "", sub);
    DIR *d = opendir(a); struct dirent *e; int bien = 1;
    if (!d) return 1;
    while (bien && (e = readdir(d))) {
        if (e->d_name[0] == '.') continue;
        snprintf(r, sizeof r, "%s%s%s", sub, *sub ? "/" : "", e->d_name);
        int dir = e->d_type == DT_DIR;
        if (e->d_type == DT_UNKNOWN) { struct stat st; snprintf(a, sizeof a, "%s/%s", base, r); dir = !stat(a, &st) && S_ISDIR(st.st_mode); }
        if (dir) { bien = recorrer(base, r, c); continue; }
        char *dot = strrchr(r, '.');
        if (!dot || strcmp(dot, ".xnb")) continue;
        if (traducida(r)) { c->saltados++; continue; }
        bien = agregar(r);
    }
    closedir(d); return bien;
}
static int comparar(const void *a, const void *b) { return strcmp(nombres + *(const u32 *)a, nombres + *(const u32 *)b); }
/* La lista del juego, solo con lo que se convirtio: asi no busca traducciones que no estan. */
static int manifiesto(const char *content, const char *salida) {
    char t[1024]; snprintf(t, sizeof t, "%s/ContentHashes.json", content); FILE *f = fopen(t, "rb");
    if (!f) { fallo("Falta ContentHashes.json: hace falta la version 1.6 del juego"); return 0; }
    fseek(f, 0, SEEK_END); long n = ftell(f); rewind(f); char *b = malloc(n + 1);
    if (!b || fread(b, 1, n, f) != (size_t)n) { free(b); fclose(f); fallo("No pude leer ContentHashes.json"); return 0; }
    fclose(f); b[n] = 0; snprintf(t, sizeof t, "%s/ContentHashes.json", salida);
    if (!abrir_salida(t)) { free(b); fallo("No pude escribir en la SD"); return 0; }
    o8('{'); int kept = 0;
    for (char *p = b; (p = strchr(p, '"'));) {
        char *key = p + 1, *end = strchr(key, '"'), *value = end ? strchr(end + 1, '"') : NULL, *stop = value ? strchr(value + 1, '"') : NULL; if (!stop) break;
        *end = 0; u32 lo = 0, hi = nl; int found = 0;
        while (lo < hi && !found) { u32 m = (lo + hi) / 2; int k = strcmp(key, nombres + lista[m]); if (!k) found = 1; else if (k < 0) hi = m; else lo = m + 1; }
        if (found) { if (kept++) o8(','); o8('"'); for (char *q = key; *q; q++) o8(*q); o8('"'); o8(':'); o8('"'); o8('"'); }
        p = stop + 1;
    }
    o8('}'); free(b);
    if (!cerrar()) { fallo("No pude escribir en la SD: puede estar llena"); return 0; }
    return 1;
}
int convertir_contenido(const char *content, const char *salida, uint32_t desde, void (*anotar)(uint32_t), Cuenta *c) {
    memset(c, 0, sizeof *c); if (!G && !(G = calloc(1, sizeof *G))) { fallo("No alcanza la memoria"); return 1; }
    nn = nl = 0; sin_memoria = 0; hecha[0] = 0;
    avance("Buscando archivos", 0, 1);
    if (!recorrer(content, "", c)) { fallo("No alcanza la memoria para la lista de archivos"); return 1; }
    if (nl < 100) { fallo("La carpeta Content esta incompleta (%u archivos)", (unsigned)nl); return 1; }
    qsort(lista, nl, sizeof *lista, comparar); c->archivos = nl;
    char a[1024], b[1024];
    for (u32 i = desde < nl ? desde : nl; i < nl; i++) {
        const char *r = nombres + lista[i];
        if (!avance(r, i, nl)) { anotar(i); return 2; }
        if (i % 50 == 0) anotar(i);
        snprintf(a, sizeof a, "%s/%s", content, r); snprintf(b, sizeof b, "%s/%s", salida, r);
        if (!uno(a, b, c)) { anotar(i); fallo(sin_memoria ? "No alcanza la memoria para %s" : omal ? "No pude escribir %s: la SD puede estar llena" : "No pude leer %s", r); return 1; }
    }
    if (!manifiesto(content, salida)) return 1;
    anotar(nl); avance("Listo", nl, nl);
    return 0;
}
