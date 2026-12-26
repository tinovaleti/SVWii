/* El programa de la Wii: traduce la copia de cada persona la primera vez, guarda el resultado en su SD y despues lo carga de ahi.
   sd:/svwii/programa.txt nombra las DLL, una por linea; la ultima es el programa. Este ejecutable no trae nada de ninguna de ellas. */
#include "../../source/trad.h"
#include "../../source/programa.h"
#include <gccore.h>
#include <fat.h>
#include <unistd.h>
#include <sys/iosupport.h>
#include <ogc/lwp_watchdog.h>
#include "dnd_managed.h"
#include "instalar/instalar.h"
#undef malloc
#undef free
#ifndef LUGAR_CODIGO
#define LUGAR_CODIGO (15400u << 10)
#endif
#ifndef LUGAR_DATOS
#define LUGAR_DATOS (4250u << 10)
#endif
#ifndef MONTON
#define MONTON (40u << 20)
#endif
#define PILA (256u << 10)
#define PILA_T (2u << 20)      /* para traducir */
#define SD "sd:/svwii/"
static u8 lugar[LUGAR_CODIGO + LUGAR_DATOS] __attribute__((aligned(32))); static u8 *alta; static char ln[24][160], *rutas[24]; static int n; static u32 sello;
bool dnd_wii_sd_mount(void); void dnd_wii_message(const char *, const char *); void trampas_poner(void); void *dnd_xna_screen(void);
void __real_exit(int); extern u32 rt_usado; u32 rt_recolecciones(void);
static char ultimo[600]; void rt_parar(const char *t) { SYS_Report("PARO: %s\n", t); snprintf(ultimo, sizeof ultimo, "%.590s", t); }
extern void (*al_morir)(const char *);
void trampa_mala(u32 w, u32 pc) { char b[4096], c[256]; snprintf(c, sizeof c, "Instruccion mala %08x en %.150s", (unsigned)w, rt_donde(pc, b)); dnd_wii_message("El juego se detuvo.", c); }
/* Al cerrar, libogc2 desarma los hilos despiertos mientras recorre su lista. Si uno habia quedado a mitad de pedir memoria, soltar la de otro
   mueve la lista y el recorrido sigue por cualquier lado. A esa altura ya no corre ningun otro hilo y toda la memoria se abandona: no hace falta desarmar nada. */
void __wrap___lwp_thread_closeall(void) { }
bool dnd_gc_storage_unmount(int device); void dnd_xna_sound_halt(void);
/* Primero se calla el sonido, que lee de la SD por su cuenta, y despues se cierra la SD para que quede todo escrito. */
static void despedida(void) { static bool hecha; if (hecha) return; hecha = true; dnd_xna_sound_halt(); AUDIO_StopDMA(); fflush(NULL); dnd_gc_storage_unmount(2); }
void __wrap_exit(int r) { fflush(stdout); if (r) dnd_wii_message("El juego se detuvo.", *ultimo ? ultimo : "Sin detalle."); despedida(); __real_exit(r); for (;;); }
static u32 mezclar(u32 h, const void *p, u32 k) { const u8 *q = p; while (k--) h = (h ^ *q++) * 16777619u; return h; }
extern u8 __text_start[] __attribute__((weak)), __text_end[] __attribute__((weak));
static bool leer_lista(void) {
    FILE *f = fopen(SD "programa.txt", "r"); if (!f) return false; while (n < 24 && fgets(ln[n], 160, f)) { ln[n][strcspn(ln[n], "\r\n")] = 0; if (ln[n][0] && ln[n][0] != '#') { rutas[n] = ln[n]; n++; } } fclose(f);
    sello = mezclar(2166136261u, (void *)0x80004000, 0x40000); extern u8 __bss_start[]; sello = mezclar(sello, &(u32){(u32)__bss_start}, 4);      /* cambia con este ejecutable */
    for (int i = 0; i < n; i++) { f = fopen(rutas[i], "rb"); if (!f) { static char m[256]; snprintf(m, sizeof m, "No esta %s", rutas[i]); dnd_wii_message("Falta un archivo de tu copia.", m); } u8 b[512]; u32 k = fread(b, 1, 512, f); fseek(f, 0, SEEK_END); u32 t = ftell(f); fclose(f); sello = mezclar(mezclar(sello, b, k), &t, 4); }
    return n > 0;
}
/* todo lo que se escribe va tambien al registro del emulador */
static ssize_t al_registro(struct _reent *r, void *d, const char *p, size_t k) { static char b[256]; static u32 m; for (size_t i = 0; i < k; i++) { if (p[i] != '\n' && m < 255) b[m++] = p[i]; if (p[i] == '\n' || m == 255) { b[m] = 0; SYS_Report("%s\n", b); m = 0; } } return k; }
static void registro(void) { static devoptab_t d = {.name = "registro", .write_r = al_registro}; fflush(stdout); devoptab_list[STD_OUT] = &d; devoptab_list[STD_ERR] = &d; setvbuf(stdout, NULL, _IOLBF, 512); }
/* La consola de texto solo dibuja si la salida es la original: antes de mostrar algo hay que devolverla. */
static const devoptab_t *salida; static FILE *texto; void dnd_wii_console_ready(void) { fflush(stdout); if (salida) devoptab_list[STD_OUT] = salida; if (texto) stdout = texto; }
static void *cartel;      /* tiene que estar en la primera memoria: desde la segunda no se ve */
static void pantalla(void) { dnd_wii_console_ready(); VIDEO_Init(); GXRModeObj *m = VIDEO_GetPreferredMode(NULL); if (!cartel) cartel = SYS_AllocateFramebuffer(m); void *x = MEM_K0_TO_K1(cartel); VIDEO_ClearFrameBuffer(m, x, COLOR_BLACK); CON_Init(x, 24, 32, m->fbWidth - 48, m->xfbHeight - 64, m->fbWidth * VI_DISPLAY_PIX_SZ); VIDEO_Configure(m); VIDEO_SetNextFramebuffer(x); VIDEO_SetBlack(false); VIDEO_Flush(); VIDEO_WaitVSync(); }
static void *traducir_(void *x) { (void)x; FILE *o = stdout, *e = stderr; SYS_STDIO_Report(true); programa_traducir(n, rutas, sello); fflush(stdout); stdout = o; stderr = e; /* si no, al terminar el hilo se cierra el registro */ return NULL; }
static void preparar(void) {
    FILE *f = fopen(SD "codigo.bin", "rb"); u64 t = gettime(); if (f) { setvbuf(f, NULL, _IONBF, 0); bool ok = programa_leer(f, sello); fclose(f); if (!ok) SYS_Report("lo guardado no sirve: %08x %08x %08x %08x\n", (unsigned)sello, (unsigned)ncod, (unsigned)ndat, (unsigned)n); if (ok) { SYS_Report("codigo leido: %u + %u bytes en %u ms\n", (unsigned)ncod, (unsigned)ndat, (unsigned)ticks_to_millisecs(gettime() - t)); return; } }
    pantalla(); printf("\n Paso 4 de 4: convertir el programa. Tarda cerca de un minuto.\n No apagues la consola.\n\n Convirtiendo...\n"); t = gettime(); u8 *z = alta + (1 << 20), *fz = (u8 *)SYS_GetArena2Hi() - (256 << 10);      /* todavia no hay monton ni imagenes: se usa toda la segunda memoria */
    u32 nb = 6u << 20; programa_borrador(z + PILA_T, nb); zona(z + PILA_T + nb, fz - z - PILA_T - nb);
    lwp_t h; LWP_CreateThread(&h, traducir_, NULL, z, PILA_T, LWP_GetThreadPriority(LWP_GetSelf())); LWP_JoinThread(h, NULL); SYS_Report("traducido en %u ms, memoria %u de %u\n", (unsigned)ticks_to_millisecs(gettime() - t), (unsigned)zona_usada(), (unsigned)(fz - z - PILA_T - nb)); SYS_STDIO_Report(true); informe(); dnd_wii_console_ready(); t = gettime();
    printf(" Guardando en la SD...\n"); f = fopen(SD "codigo.nuevo", "wb"); bool ok = f != NULL; if (f) { setvbuf(f, NULL, _IONBF, 0); ok = programa_guardar(f); ok = !fclose(f) && ok; } if (ok) { remove(SD "codigo.bin"); ok = !rename(SD "codigo.nuevo", SD "codigo.bin"); /* libfat recien escribe el cambio de nombre al cerrar otro archivo */ if ((f = fopen(SD "codigo.txt", "w"))) { fprintf(f, "%u bytes de codigo, %u de datos, faltan %u\n", (unsigned)ncod, (unsigned)ndat, (unsigned)nfaltan); fclose(f); } } SYS_Report("guardado %d en %u ms\n", ok, (unsigned)ticks_to_millisecs(gettime() - t)); if (!ok) { remove(SD "codigo.nuevo"); printf(" No se pudo guardar: la proxima vez se convierte de nuevo.\n"); }
    /* con un nombres.txt en la SD se anota ahi donde quedo cada metodo, para poder leer un corte */
    if ((f = fopen(SD "nombres.txt", "r"))) { fclose(f); if ((f = fopen(SD "nombres.txt", "w"))) { nombres_guardar(f); fclose(f); } }
    SYS_STDIO_Report(true); traduccion_soltar(); zona(NULL, 0); VIDEO_SetBlack(true); VIDEO_Flush(); VIDEO_WaitVSync(); VIDEO_WaitVSync(); free(cartel); cartel = NULL;
}
static void *correr(void *x) { GX_SetCurrentGXThread(); (void)x; int r = programa_correr(alta, MONTON, __builtin_frame_address(0)); SYS_Report("FIN %d, pedido %u, recolecciones %u\n", r, (unsigned)rt_usado, (unsigned)rt_recolecciones()); exit(r); return NULL; }
#ifdef BOTONES_PRUEBA
/* Solo para probar: con carrito.txt en la SD, aprieta A de a ratos mientras dura la prueba del carrito de la mina. */
int dnd_host_pad(int p, int f) { static int hay = -1; if (p) return -1; if (hay < 0) { FILE *q = fopen(SD "carrito.txt", "r"); hay = q != NULL; if (q) fclose(q); } return hay && f > 330 && f < 5400 && f % 70 < 12 ? 4096 : 0; }
int dnd_host_pointer(float *o, int f) { (void)o; (void)f; return 0; }
#endif
int main(void) {
    rt_nombres = SD "nombres.txt";
#ifdef DND_TRACE_THROW
    extern const char *rt_avisar; rt_avisar = "OutOfMemory";
#endif
    salida = devoptab_list[STD_OUT]; texto = stdout; al_morir = rt_parar; SYS_STDIO_Report(true); alta = (u8 *)(((u32)SYS_GetArena2Lo() + 31) & ~31); SYS_SetArena2Lo(alta + MONTON + PILA); programa_lugar(lugar, LUGAR_CODIGO, lugar + LUGAR_CODIGO, LUGAR_DATOS); trampas_poner();
    if (!dnd_wii_sd_mount()) dnd_wii_message("No encuentro la tarjeta SD.", ""); if (access(INSTALADO, F_OK)) { pantalla(); ins_memoria(alta + (1 << 20), (u8 *)SYS_GetArena2Hi() - (256 << 10) - alta - (1 << 20)); instalar(); }
    if (!leer_lista()) dnd_wii_message("Falta svwii/programa.txt en la SD.", "Corre primero el instalador.");
    preparar(); stdout = texto; registro(); DCFlushRange(lugar, sizeof lugar); ICInvalidateRange(cod, ncod); programa_tomar(); dnd_managed_fp_enter();
    lwp_t h; LWP_CreateThread(&h, correr, NULL, alta + MONTON, PILA, LWP_GetThreadPriority(LWP_GetSelf())); LWP_JoinThread(h, NULL); return 0;
}
