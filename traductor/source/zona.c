/* Mientras se traduce, toda la memoria del traductor sale de una zona prestada que despues se usa para otra cosa. Sin zona, usa la memoria comun.
   Cada bloque lleva delante su tamaño. Los que se sueltan quedan en listas segun el tamaño y se vuelven a usar. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
typedef struct Hueco { struct Hueco *sig; } Hueco;
enum { SUELTOS = 64, GRUPOS = SUELTOS + 32 };
static uint8_t *z0, *z, *zf; static uint32_t *ultimo; static Hueco *hueco[GRUPOS]; void morir(const char *f, ...);
void zona(void *p, size_t n) { z0 = z = p; zf = z0 ? z0 + n : NULL; ultimo = NULL; memset(hueco, 0, sizeof hueco); }
size_t zona_usada(void) { return z - z0; }
static uint32_t *cabeza(void *p) { return (uint32_t *)p - 2; }
/* hasta 512 bytes hay una lista por tamaño; despues, una por cada potencia de dos */
static int grupo(size_t n) { return n < SUELTOS * 8 ? (int)(n / 8) : SUELTOS + 31 - __builtin_clz((unsigned)n); }
static void soltar(void *p) { int g = grupo(*cabeza(p)); ((Hueco *)p)->sig = hueco[g]; hueco[g] = p; }
static void *reusar(size_t n) {
    for (int g = grupo(n); g < GRUPOS; g++) {
        if (g < SUELTOS && g != grupo(n)) g = SUELTOS;      /* partir bloques chicos solo deja sobras */
        int vistos = 0;
        for (Hueco **e = &hueco[g]; *e && vistos < 32; e = &(*e)->sig, vistos++) {
            uint32_t *c = cabeza(*e), hay = *c; if (hay < n) continue;
            uint8_t *p = (uint8_t *)*e; *e = (*e)->sig;
            if (hay - n >= 64) { *c = n; uint32_t *r = (uint32_t *)(p + n); *r = hay - n - 8; if (c == ultimo) ultimo = r; soltar(r + 2); }
            return p;
        }
    }
    return NULL;
}
void *z_calloc(size_t a, size_t b) {
    if (!z0) return calloc(a, b);
    size_t n = (a * b + 7) & ~(size_t)7; if (!n) n = 8;
    void *p = reusar(n);
    if (!p) {
        if (n + 8 > (size_t)(zf - z)) morir("no alcanza la memoria para traducir: %u de %u, falta un bloque de %u", (unsigned)(z - z0), (unsigned)(zf - z0), (unsigned)n);
        ultimo = (uint32_t *)z; *ultimo = n; z += n + 8; p = ultimo + 2;
    }
    return memset(p, 0, n);
}
void *z_malloc(size_t n) { return z0 ? z_calloc(1, n) : malloc(n); }
static int mia(void *p) { return z0 && (uint8_t *)p >= z0 && (uint8_t *)p < zf; }
void z_free(void *p) { if (!p) return; if (mia(p)) soltar(p); else free(p); }
void *z_realloc(void *p, size_t n) {
    if (!z0 || p && !mia(p)) return realloc(p, n);
    if (!p) return z_calloc(1, n);
    uint32_t *c = cabeza(p); n = (n + 7) & ~(size_t)7; if (n <= *c) return p;
    if (c == ultimo && n <= (size_t)(zf - (uint8_t *)p)) { memset((uint8_t *)p + *c, 0, n - *c); *c = n; z = (uint8_t *)p + n; return p; }
    void *q = z_calloc(1, n); memcpy(q, p, *c); soltar(p); return q;
}
