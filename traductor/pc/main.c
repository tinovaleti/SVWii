/* Traduce un programa y lo corre ahi mismo (qemu-ppc). Uso: trad nucleo.dll [mas.dll...] programa.dll */
#include "../source/trad.h"
#include <signal.h>
#include <ucontext.h>
#include <unistd.h>
#include <sys/mman.h>
#include <time.h>
#include "../source/programa.h"
void rt_falla_en(int); extern u32 rt_usado; u32 rt_recolecciones(void); void rt_apretar(void);
static void trampa(int s, siginfo_t *i, void *u) {
    ucontext_t *c = u; u32 pc = c->uc_mcontext.regs->nip; char b[4096]; if (s != SIGTRAP && s != SIGILL) { printf("cayo con senal %d en %08x (%s) dir %p lr %s\n", s, pc, rt_donde(pc, b), i->si_addr, rt_donde(c->uc_mcontext.regs->link, b + 2000)); for (u32 *q = (u32 *)(uintptr_t)c->uc_mcontext.regs->gpr[1], k = 0; k < 9 && q && *q; k++) { q = (u32 *)(uintptr_t)*q; printf("  desde %s %08x\n", rt_donde(q[1], b), q[1]); } fflush(stdout); _exit(5); }
    u32 w = *(u32 *)(uintptr_t)pc, op = w >> 26, to = w >> 21 & 31; if (op != 3 && !(op == 31 && (w >> 1 & 1023) == 4)) { printf("instruccion mala %08x en %08x (%s)\n", w, pc, rt_donde(pc, b)); fflush(stdout); _exit(5); }
    c->uc_mcontext.regs->gpr[3] = op == 31 ? 1 : to == 4 ? 2 : 0; c->uc_mcontext.regs->nip = (u32)(uintptr_t)rt_falla_en; c->uc_mcontext.regs->link = pc;
}
void listar(void); static double reloj(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }
int dnd_xna_stat(int); static void tiempo(int s, siginfo_t *i, void *u) { ucontext_t *c = u; char b[4096]; printf("tiempo: cuadros %d, llamadas %d, recolecciones %u\n  en %s\n", dnd_xna_stat(3), dnd_xna_stat(0), rt_recolecciones(), rt_donde(c->uc_mcontext.regs->nip, b)); for (u32 *q = (u32 *)(uintptr_t)c->uc_mcontext.regs->gpr[1], k = 0; k < 14 && q && *q; k++) { q = (u32 *)(uintptr_t)*q; printf("  en %s\n", rt_donde(q[1], b)); } fflush(stdout); _exit(0); }
static void aviso(const char *t) { (void)t; }
/* BOTONES="cuadro:bits,...": mando de las pruebas, cada uno durante tres cuadros */
int dnd_host_pad(int p, int cuadro) { if (p) return -1; const char *q = getenv("BOTONES"); while (q && *q) { char *e; long c = strtol(q, &e, 10); long b = strtol(e + 1, &e, 0); if (cuadro >= c && cuadro < c + 3) return (int)b; q = *e ? e + 1 : e; } return 0; }
/* BUSCAR=Tipo,Tipo: nombres de miembros y firmas, para escribir los reemplazos */
static void buscar(char *l) {
    for (char *q = strtok(l, ","); q; q = strtok(NULL, ",")) { Tipo *t = por_nombre(q); char b[4096]; if (!t) { printf("%s no esta\n", q); continue; } disponer(t); printf("== %s : %s\n", q, t->base ? nombre_tipo(t->base, b) : "");
        for (u32 i = 0; i < t->nfld; i++) { printf("  campo%s %s", f_fl(t->a, t->fld0 + i) & 0x10 ? " estatico" : "", f_nombre(t->a, t->fld0 + i)); printf(" : %s\n", nombre_tipo(tipo_campo(t, t->fld0 + i), b)); }
        for (u32 r = td_met(t->a, t->row), e = td_met(t->a, t->row + 1); r < e; r++) { Metodo *m = metodo(t->a, r, t, NULL, 0, 0); Sig s; sig_met(m, &s); printf("  %s%s(", m->fl & MF_STATIC ? "static " : "", m_nombre(t->a, r)); for (u32 i = 0; i < s.n; i++) printf("%s%s", i ? ", " : "", nombre_tipo(s.par[i], b)); printf(") : %s\n", nombre_tipo(s.ret, b)); } }
}
/* LUGAR=KB: cuanto hay para el codigo. ZONA=KB: la memoria del traductor sale de una zona de ese tamaño, como en la Wii. GUARDAR=archivo: traduce y lo deja ahi. LEER=archivo: corre lo guardado, sin mirar las DLL. */
int main(int n, char **v) {
    extern bool dnd_storage_mount(int); if (getenv("DND_STORAGE_ROOT")) dnd_storage_mount(2);      /* la "SD" de las pruebas: una carpeta sd */
    bool solo = getenv("SOLO"); extern bool rotos; rotos = solo; u32 nc = getenv("LUGAR") ? atoi(getenv("LUGAR")) << 10 : (solo ? 128 : 24) << 20, nd = (solo ? 64 : 24) << 20; u8 *z = mmap((void *)0x10800000, nc + nd, 7, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0); if (z == MAP_FAILED) morir("mmap"); programa_lugar(z, nc, z + nc, nd);
    stack_t p = {.ss_sp = malloc(65536), .ss_size = 65536}; sigaltstack(&p, NULL); struct sigaction s = {.sa_sigaction = trampa, .sa_flags = SA_SIGINFO | SA_NODEFER | SA_ONSTACK}; sigaction(SIGTRAP, &s, NULL); sigaction(SIGILL, &s, NULL); sigaction(SIGSEGV, &s, NULL); sigaction(SIGBUS, &s, NULL);
    setlinebuf(stdout); extern void (*al_morir)(const char *); extern const char *rt_avisar; rt_avisar = getenv("AVISAR"); if (getenv("TRAZA")) al_morir = aviso;      /* cuenta de donde salio una excepcion sin atrapar */
    double t0 = reloj(), t1; FILE *f;
    if (getenv("LEER")) { f = fopen(getenv("LEER"), "rb"); if (!f || !programa_leer(f, 1)) morir("lo guardado no sirve"); fclose(f); t1 = reloj(); if (getenv("INFORME")) printf("leer: %.2f s\n", t1 - t0); }
    else { programa_borrador(malloc(8 << 20), 8 << 20); void zona(void *, size_t); size_t zona_usada(void); if (getenv("ZONA")) { u32 k = atoi(getenv("ZONA")) << 10; zona(malloc(k), k); } programa_traducir(n - 1, v + 1, 1); t1 = reloj(); if (getenv("INFORME")) { informe(); printf("traducir: %.2f s, zona %u\n", t1 - t0, (unsigned)zona_usada()); } }
    if (getenv("VOLCAR")) { listar(); f = fopen(getenv("VOLCAR"), "wb"); fwrite(cod, 1, ncod, f); fclose(f); } if (getenv("GUARDAR")) { f = fopen(getenv("GUARDAR"), "wb"); if (!f || !programa_guardar(f) || fclose(f)) morir("no se pudo guardar"); }
    if (getenv("BUSCAR")) { buscar(getenv("BUSCAR")); solo = true; }
    fflush(stdout); if (solo || getenv("GUARDAR")) return 0;
    __builtin___clear_cache((char *)cod, (char *)cod + ncod); programa_tomar(); u32 mb = getenv("MONTON") ? atoi(getenv("MONTON")) : 16; if (getenv("APRETAR")) rt_apretar(); if (getenv("PARTES")) { extern bool dnd_gc_stress_parts; extern unsigned dnd_gc_stress_every; dnd_gc_stress_parts = true; dnd_gc_stress_every = atoi(getenv("PARTES")); rt_apretar(); }
    if (getenv("SEGUNDOS")) { struct sigaction q = {.sa_sigaction = tiempo, .sa_flags = SA_SIGINFO | SA_ONSTACK}; sigaction(SIGALRM, &q, NULL); alarm(atoi(getenv("SEGUNDOS"))); }
    int r = programa_correr(malloc(mb << 20), mb << 20, __builtin_frame_address(0)); fflush(stdout); extern u32 dnd_tiles_closed, dnd_tiles_kept, dnd_tile_groups_used, dnd_tile_groups_missed; if (getenv("INFORME")) printf("mapas: %u cerrados, %u abiertos, %u grupos, %u sin lugar\n", dnd_tiles_closed, dnd_tiles_kept, dnd_tile_groups_used, dnd_tile_groups_missed);
    if (getenv("INFORME")) printf("correr: %.2f s, memoria pedida %u, recolecciones %u\n", reloj() - t1, rt_usado, rt_recolecciones()); return r;
}
