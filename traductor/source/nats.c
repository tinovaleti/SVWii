/* Que funcion en C atiende a cada metodo sin cuerpo propio. */
#include "md.h"
#define N(n, s, m) extern void s(void) __attribute__((weak));
#include "nativos.inc"
#include "internos.inc"
#undef N
static const struct { const char *n; void *f; u8 mon; } nats[] = {
#define N(n, s, m) {#n, s, m},
#include "nativos.inc"
}, ints[] = {
#include "internos.inc"
#undef N
};
void *nativo(const char *n, bool *mon) {      /* n: "Espacio.Clase::Metodo" */
    const char *p = strstr(n, "::"); if (!p) return NULL; const char *m = p + 2; *mon = false; char b[128]; u32 k = 0; while (m[k] && m[k] != '<' && m[k] != ' ' && k < 127) b[k] = m[k], k++; b[k] = 0;
    if (!strncmp(n, "System.Interno::", 16)) { for (u32 i = 0; i < sizeof ints / sizeof *ints; i++) if (!strcmp(ints[i].n, b)) return ints[i].f; return NULL; }
    for (u32 i = 0; i < sizeof nats / sizeof *nats; i++) if (!strcmp(nats[i].n, b)) { *mon = nats[i].mon; return nats[i].f; } return NULL;
}
