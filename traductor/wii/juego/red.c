/* La red de la consola, para entrar por IP a la partida de una PC. Si el programa se corta o se cierra de golpe, avisa que se va para que del otro lado no quede el personaje parado. */
#include <gccore.h>
#include <ogc/lwp_watchdog.h>
#include <unistd.h>
#include "dnd_managed.h"
#include "dnd_network_platform.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
int __real_dnd_np_write(int, const void *, int, int, uint32_t, int); int __real_dnd_np_read(int, void *, int, int, uint32_t *, int *);
#ifdef DND_TRACE_THROW
#define VER(...) { static int v; if (v++ < 25) SYS_Report(__VA_ARGS__); }
#else
#define VER(...)
#endif
static int fd = -1, puerto; static uint32_t ip; u32 red_cuenta[4];
/* Lo que pasa con la red, para el registro: lo anota otro hilo, asi el juego no espera a la SD. */
static char sucesos[24][120]; static volatile int puestos, leidos;
static void suceso(const char *f, ...) { if (puestos - leidos >= 24) return; va_list a; va_start(a, f); vsnprintf(sucesos[puestos % 24], 120, f, a); va_end(a); __sync_synchronize(); puestos++; }
#define IP(a) (unsigned)((a) >> 24), (unsigned)((a) >> 16 & 255), (unsigned)((a) >> 8 & 255), (unsigned)((a) & 255)
extern volatile int dnd_np_tries, dnd_np_try_error;
bool red_suceso(char *b, int n) {
    static int van; if (van != dnd_np_tries && dnd_np_tries > 0) { van = dnd_np_tries; snprintf(b, n, "intento %d de encender la red: error %d", van, dnd_np_try_error); return true; }
    static int antes = -1; static u64 desde; uint32_t yo, m, g; int d, e = dnd_np_snapshot(&yo, &m, &g, &d);
    if (e != antes) { antes = e; u64 t = gettime(); if (!desde) desde = t;
        if (e == 0) { desde = t; snprintf(b, n, "encendiendo la red de la Wii"); return true; }
        if (e == 1) { snprintf(b, n, "la Wii tiene red: IP %u.%u.%u.%u, tardo %u ms", IP(yo), (unsigned)ticks_to_millisecs(t - desde)); return true; }
        if (e == -2) { snprintf(b, n, "la Wii no consiguio red: error %d, tardo %u ms", dnd_np_error(), (unsigned)ticks_to_millisecs(t - desde)); return true; } }
    if (leidos == puestos) return false; snprintf(b, n, "%s", sucesos[leidos % 24]); __sync_synchronize(); leidos++; return true;
}
static uint32_t ultima; static int entrados, error_m, error_r;
int __wrap_dnd_np_write(int f, const void *b, int n, int s, uint32_t a, int p) {
    int r = __real_dnd_np_write(f, b, n, s, a, p); VER("RED manda %d a %08x:%d = %d (%02x)\n", n, (unsigned)a, p, r, *(const u8 *)b);
    if (r > 0) { red_cuenta[2] += r; red_cuenta[3]++; if (!s && a != 0xffffffffu) { fd = f; ip = a; puerto = p; if (a != ultima) { ultima = a; entrados = 0; suceso("llamando a %u.%u.%u.%u, puerto %d", IP(a), p); } } }
    else if (r != -1) { int e = dnd_np_error(); if (e != error_m) { error_m = e; suceso("no pudo mandar a %u.%u.%u.%u: error %d", IP(a), e); } }
    return r;
}
int __wrap_dnd_np_read(int f, void *b, int n, int s, uint32_t *a, int *p) {
    int r = __real_dnd_np_read(f, b, n, s, a, p); if (r != -1) VER("RED llega %d de %08x:%d (%02x)\n", r, (unsigned)*a, *p, *(const u8 *)b);
    if (r > 0) { const u8 *c = b; red_cuenta[0] += r; red_cuenta[1]++;
        if (entrados++ < 4) suceso("respuesta de %u.%u.%u.%u, puerto %d: tipo %u, %d bytes", IP(*a), *p, c[0], r);
        if (c[0] == 135 && r > 5) suceso("la otra computadora corto: %.*s", c[5] < r - 6 ? c[5] : r - 6, (const char *)c + 6); }
    else if (r < -1) { int e = dnd_np_error(); if (e != error_r) { error_r = e; suceso("no pudo recibir: error %d", e); } }
    return r;
}
/* Aviso de desconexion de Lidgren: tipo 135, numero 0, 8 bits de datos, texto vacio. */
void red_adios(void) { static const uint8_t aviso[] ATTRIBUTE_ALIGN(32) = { 135, 0, 0, 8, 0, 0 }; if (fd < 0) return; for (int i = 0; i < 3; i++) { __real_dnd_np_write(fd, aviso, sizeof aviso, 0, ip, puerto); usleep(20000); } fd = -1; }
/* La biblioteca de la Wii no trae estas; solo las pide TCP, que aca no se usa. */
int net_getpeername(int s, void *a, void *l) { (void)s; (void)a; (void)l; return -1; }
int net_getsockopt(int s, int l, int o, void *v, void *n) { (void)s; (void)l; (void)o; (void)v; (void)n; return -1; }
