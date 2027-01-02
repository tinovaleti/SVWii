/* malloc del instalador: usa la segunda memoria, que en ese momento todavia no tiene nada del juego. */
#include <gccore.h>
#include <ogc/lwp_heap.h>
#include <string.h>
#include "instalar.h"
static heap_cntrl monton; static u32 total;
void ins_memoria(void *p, unsigned long n) { total = n; __lwp_heap_init(&monton, p, n, 32); }
void *ins_malloc(size_t n) { if (n > total) return NULL; u32 *p = __lwp_heap_allocate(&monton, n + 32); if (!p) return NULL; *p = n; return p + 8; }
void ins_free(void *p) { if (p) __lwp_heap_free(&monton, (u32 *)p - 8); }
void *ins_calloc(size_t a, size_t b) { if (b && a > total / b) return NULL; void *p = ins_malloc(a * b); if (p) memset(p, 0, a * b); return p; }
void *ins_realloc(void *v, size_t n) { if (!v) return ins_malloc(n); u32 k = ((u32 *)v)[-8]; if (n <= k) return v; void *p = ins_malloc(n); if (p) { memcpy(p, v, k); ins_free(v); } return p; }
