/* El programa de la Wii: traduce la copia de cada persona la primera vez, guarda el resultado en su SD y despues lo carga de ahi.
   sd:/svwii/programa.txt nombra las DLL, una por linea; la ultima es el programa. Este ejecutable no trae nada de ninguna de ellas. */
#include "../../source/trad.h"
#include "../../source/programa.h"
#include <gccore.h>
#include <fat.h>
#include "svwii_mandos.h"
#include <unistd.h>
#include <stdarg.h>
#include <sys/stat.h>
#include <sys/iosupport.h>
#include <malloc.h>
#include <ogc/lwp_watchdog.h>
#include <ogc/lwp_threads.h>
#include <ogc/lwp_objmgr.h>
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
#define SD "sd:/svwii/"      /* lo convertido y las partidas se comparten; el codigo traducido y las piezas propias son de cada programa */
#define VERSION "0.2" SUFIJO
#ifndef LECTURA
#define LECTURA (12u << 20)      /* para no releer las DLL al traducir */
#endif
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
#ifdef VARIOS
void red_adios(void); bool red_suceso(char *, int); extern u32 red_cuenta[4];
#else
#define red_adios()
#endif
static void despedida(void) { static bool hecha; if (hecha) return; hecha = true; red_adios(); dnd_xna_sound_halt(); AUDIO_StopDMA(); fflush(NULL); dnd_gc_storage_unmount(2); }
void __wrap_exit(int r) { fflush(stdout); if (r) dnd_wii_message("El juego se detuvo.", *ultimo ? ultimo : "Sin detalle."); despedida(); __real_exit(r); for (;;); }
static u32 mezclar(u32 h, const void *p, u32 k) { const u8 *q = p; while (k--) h = (h ^ *q++) * 16777619u; return h; }
extern u8 __text_start[] __attribute__((weak)), __text_end[] __attribute__((weak));
static bool leer_lista(void) {
    FILE *f = fopen(SD "programa.txt", "r"); if (!f) return false; while (n < 24 && fgets(ln[n], 160, f)) { ln[n][strcspn(ln[n], "\r\n")] = 0; if (ln[n][0] && ln[n][0] != '#') { const char *q = strstr(ln[n], "/propio/"); if (q && !strncmp(ln[n], "sd:/apps/", 9)) { char b[160]; snprintf(b, sizeof b, PROPIO "%s", q + 7); strcpy(ln[n], b); } rutas[n] = ln[n]; n++; } } fclose(f);
    sello = mezclar(2166136261u, (void *)0x80004000, 0x40000); extern u8 __bss_start[]; sello = mezclar(sello, &(u32){(u32)__bss_start}, 4);      /* cambia con este ejecutable */
    for (int i = 0; i < n; i++) { f = fopen(rutas[i], "rb"); if (!f) { static char m[256]; snprintf(m, sizeof m, "No esta %s", rutas[i]); dnd_wii_message("Falta un archivo de tu copia.", m); } u8 b[512]; u32 k = fread(b, 1, 512, f); fseek(f, 0, SEEK_END); u32 t = ftell(f); fclose(f); sello = mezclar(mezclar(sello, b, k), &t, 4); }
    return n > 0;
}
/* todo lo que se escribe va tambien al registro del emulador */
static ssize_t al_registro(struct _reent *r, void *d, const char *p, size_t k) { static char b[256]; static u32 m; for (size_t i = 0; i < k; i++) { if (p[i] != '\n' && m < 255) b[m++] = p[i]; if (p[i] == '\n' || m == 255) { b[m] = 0; SYS_Report("%s\n", b); m = 0; } } return k; }
static void registro(void) { static devoptab_t d = {.name = "registro", .write_r = al_registro}; fflush(stdout); devoptab_list[STD_OUT] = &d; devoptab_list[STD_ERR] = &d; setvbuf(stdout, NULL, _IOLBF, 512); }
/* La consola de texto solo dibuja si la salida es la original: antes de mostrar algo hay que devolverla. */
static const devoptab_t *salida; static FILE *texto; void dnd_wii_console_ready(void) { fflush(stdout); if (salida) devoptab_list[STD_OUT] = salida; if (texto) stdout = texto; }
#define LISTA (256u << 10)      /* ordenes de la placa: FIFO_BYTES de xna_wii.c */
extern void *dnd_xna_low; extern u32 dnd_xna_low_bytes;
static void *cartel;      /* tiene que estar en la primera memoria: desde la segunda no se ve */
static void pantalla(void) { dnd_wii_console_ready(); VIDEO_Init(); GXRModeObj *m = VIDEO_GetPreferredMode(NULL); if (!cartel) cartel = dnd_xna_low_bytes > LISTA ? (u8 *)dnd_xna_low + LISTA : SYS_AllocateFramebuffer(m);      /* prestada: despues es una de las pantallas del juego */ void *x = MEM_K0_TO_K1(cartel); VIDEO_ClearFrameBuffer(m, x, COLOR_BLACK); CON_Init(x, 24, 32, m->fbWidth - 48, m->xfbHeight - 64, m->fbWidth * VI_DISPLAY_PIX_SZ); VIDEO_Configure(m); VIDEO_SetNextFramebuffer(x); VIDEO_SetBlack(false); VIDEO_Flush(); VIDEO_WaitVSync(); }
extern unsigned dnd_sd_reads, dnd_sd_kb; extern unsigned long long dnd_sd_ticks; static volatile bool listo;
/* Lo que pasa al preparar queda anotado en la SD, para saber donde se freno si algo sale mal. */
static void anotar(const char *f, ...) { FILE *q = fopen(SD "registro" SUFIJO ".txt", "a"); if (!q) return; va_list a; va_start(a, f); vfprintf(q, f, a); va_end(a); fputc('\n', q); fclose(q); }
/* Dibuja el avance directo en la consola: mientras se traduce, la salida normal va al registro del emulador. */
static void mostrar(const devoptab_t *con, u32 seg, u32 quieto) {
    static char l[700], d[4200]; const char *q = avance_tr.fase ? avance_tr.fase : "abriendo los archivos"; u32 h = avance_tr.hechos, t = avance_tr.total, todo = avance_tr.metodo ? (t > 73000 ? t : 73000) : t; *d = 0; if (quieto > 40) avance_donde(d, false);
    int k = snprintf(l, sizeof l, "\x1b[8;1H %3u%%  %-24s %u:%02u\x1b[K\n %u partes de %u, %u lecturas de la SD\x1b[K\n %.70s\x1b[K", (unsigned)(todo ? (u64)h * 100 / todo : 0), q, (unsigned)seg / 60, (unsigned)seg % 60, (unsigned)h, (unsigned)todo, (unsigned)lecturas, d);
    con->write_r(_REENT, NULL, l, k);
}
static void vigilar(const devoptab_t *con, u64 t0) {
    u32 antes = ~0u, quieto = 0, nota = 0; const char *fase = NULL; static char d[4200];
    while (!listo) {
        usleep(250000); u32 seg = ticks_to_millisecs(gettime() - t0) / 1000, h = avance_tr.hechos ^ lecturas << 20; quieto = h == antes && avance_tr.fase == fase ? quieto + 1 : 0; antes = h; mostrar(con, seg, quieto);
        if (avance_tr.fase != fase || seg >= nota || quieto == 40) { fase = avance_tr.fase; nota = seg + 15; avance_donde(d, false); anotar("%4u s  %s: %u de %u, lecturas %u (repetidas %u), codigo %u, datos %u, memoria %u, en %s", (unsigned)seg, fase ? fase : "abriendo", (unsigned)avance_tr.hechos, (unsigned)avance_tr.total, (unsigned)lecturas, (unsigned)vueltas, (unsigned)ncod, (unsigned)ndat, (unsigned)zona_usada(), d); }
        if (quieto == 60) { avance_donde(d, true); anotar("         sin avanzar hace 15 s en %.300s", d); }
    }
}
static void *traducir_(void *x) { (void)x; FILE *o = stdout, *e = stderr; SYS_STDIO_Report(true); programa_traducir(n, rutas, sello); fflush(stdout); stdout = o; stderr = e; /* si no, al terminar el hilo se cierra el registro */ listo = true; return NULL; }
static void preparar(void) {
    const char *previa = "no estaba";
    FILE *f = fopen(SD "codigo" SUFIJO ".bin", "rb"); u64 t = gettime(); if (f) { setvbuf(f, NULL, _IONBF, 0); bool ok = programa_leer(f, sello); fclose(f); if (!ok) { SYS_Report("lo guardado no sirve: %s\n", programa_queja); previa = programa_queja; memset(lugar, 0, sizeof lugar); } if (ok) { remove(SD "registro" SUFIJO "-anterior.txt"); rename(SD "registro" SUFIJO ".txt", SD "registro" SUFIJO "-anterior.txt"); anotar("version " VERSION ", codigo leido en %u ms", (unsigned)ticks_to_millisecs(gettime() - t)); SYS_Report("codigo leido: %u + %u bytes en %u ms\n", (unsigned)ncod, (unsigned)ndat, (unsigned)ticks_to_millisecs(gettime() - t)); return; } }
    pantalla(); printf("\n Paso 4 de 4: convertir el programa. Puede tardar varios minutos.\n No apagues la consola.\n"); const devoptab_t *con = devoptab_list[STD_OUT]; t = gettime(); u8 *z = alta + (1 << 20), *fz = (u8 *)SYS_GetArena2Hi() - (256 << 10);      /* todavia no hay monton ni imagenes: se usa toda la segunda memoria */
    u32 nb = 6u << 20; programa_borrador(z + PILA_T, nb); fz = (u8 *)((u32)(fz - LECTURA) & ~31u); lectura_memoria(fz, LECTURA); zona(z + PILA_T + nb, fz - z - PILA_T - nb);
    remove(SD "registro" SUFIJO "-anterior.txt"); rename(SD "registro" SUFIJO ".txt", SD "registro" SUFIJO "-anterior.txt"); anotar("codigo.bin: %s", previa); anotar("version " VERSION ", sello %08x, zona %u, lectura %u", (unsigned)sello, (unsigned)(fz - z - PILA_T - nb), LECTURA); for (int i = 0; i < n; i++) { struct stat e; anotar("  %s: %d bytes", rutas[i], stat(rutas[i], &e) ? -1 : (int)e.st_size); }

    lwp_t h; LWP_CreateThread(&h, traducir_, NULL, z, PILA_T, LWP_GetThreadPriority(LWP_GetSelf()) - 8); vigilar(con, t); LWP_JoinThread(h, NULL); anotar("traducido en %u ms, %u lecturas (repetidas %u), memoria %u, codigo %u, datos %u, faltan %u", (unsigned)ticks_to_millisecs(gettime() - t), (unsigned)lecturas, (unsigned)vueltas, (unsigned)zona_usada(), (unsigned)ncod, (unsigned)ndat, (unsigned)nfaltan); anotar("SD: %u lecturas, %u KB, %u ms", dnd_sd_reads, dnd_sd_kb, (unsigned)ticks_to_millisecs(dnd_sd_ticks)); SYS_Report("traducido en %u ms, memoria %u de %u\n", (unsigned)ticks_to_millisecs(gettime() - t), (unsigned)zona_usada(), (unsigned)(fz - z - PILA_T - nb)); SYS_STDIO_Report(true); informe(); dnd_wii_console_ready(); t = gettime();
    printf("\x1b[12;1H Guardando en la SD...\n"); f = fopen(SD "codigo" SUFIJO ".nuevo", "wb"); bool ok = f != NULL; if (f) { setvbuf(f, NULL, _IONBF, 0); ok = programa_guardar(f); ok = !fclose(f) && ok; } if (ok) { remove(SD "codigo" SUFIJO ".bin"); ok = !rename(SD "codigo" SUFIJO ".nuevo", SD "codigo" SUFIJO ".bin"); /* libfat recien escribe el cambio de nombre al cerrar otro archivo */ if ((f = fopen(SD "codigo.txt", "w"))) { fprintf(f, "%u bytes de codigo, %u de datos, faltan %u\n", (unsigned)ncod, (unsigned)ndat, (unsigned)nfaltan); fclose(f); } } SYS_Report("guardado %d en %u ms\n", ok, (unsigned)ticks_to_millisecs(gettime() - t)); anotar("guardado %d en %u ms", ok, (unsigned)ticks_to_millisecs(gettime() - t)); if (!ok) { remove(SD "codigo" SUFIJO ".nuevo"); printf(" No se pudo guardar: la proxima vez se convierte de nuevo.\n"); }
    /* en nombres.txt queda anotado donde quedo cada metodo, para poder leer un corte */
    if ((f = fopen(SD "nombres.txt", "w"))) { setvbuf(f, (char *)fz, _IOFBF, 1 << 20); /* las DLL ya no se leen */ nombres_guardar(f); fclose(f); }
    SYS_STDIO_Report(true); traduccion_soltar(); zona(NULL, 0); VIDEO_SetBlack(true); VIDEO_Flush(); VIDEO_WaitVSync(); VIDEO_WaitVSync(); if (cartel != (u8 *)dnd_xna_low + LISTA) free(cartel); cartel = NULL;
}
/* Mientras se juega, anota cada tanto por donde va; si deja de dibujar, anota donde se quedo. */
extern unsigned dnd_sd_reads, dnd_sd_kb, dnd_sd_writes; extern unsigned long long dnd_sd_ticks; extern char ultimo_abierto[96]; extern u32 abiertos; int dnd_xna_stat(int); extern lwp_objinfo _lwp_thr_objects;
static void donde_quedo(lwp_t h) {
    lwp_cntrl *q = (lwp_cntrl *)__lwp_objmgr_getnoprotection(&_lwp_thr_objects, h & 0xffff); if (!q) return; u32 d[24]; int k = 0; u32 *s = (u32 *)q->context.gpr[1]; d[k++] = q->context.lr;
    while (k < 24 && !((u32)s & 3) && (u32)s >= 0x80003000 && (u32)s < 0x93f00000 && (u32)s[0] > (u32)s) { s = (u32 *)s[0]; d[k++] = s[1]; }
    static char l[260]; int m = 0; for (int i = 0; i < k; i++) m += snprintf(l + m, sizeof l - m, " %08x", (unsigned)d[i]); anotar("   pila:%s", l);
    for (int i = 0, c = 0; i < k && c < 8; i++) if (d[i] >= (u32)lugar && d[i] < (u32)lugar + LUGAR_CODIGO) { static char b[4200]; anotar("   %08x %.200s", (unsigned)d[i], rt_donde(d[i], b)); c++; }
}
static void cuidar(lwp_t h) {
    u64 t0 = gettime(); int antes = -1, quieto = 0; u32 nota = 0; anotar("abriendo el juego");
    for (;;) {
        usleep(250000); u32 seg = ticks_to_millisecs(gettime() - t0) / 1000; int c = dnd_xna_stat(3);
#ifdef VARIOS
        { static int van; char s[160]; while (van < 200 && red_suceso(s, sizeof s)) { van++; anotar("  red: %s", s); } }
#endif
#ifndef SVWII_SIN_SUCESOS
        { static int van; char s[120]; while (van < 400 && WPAD_Suceso(s, sizeof s)) { van++; anotar("  mandos: %s", s); } }
#endif
 quieto = c == antes ? quieto + 1 : 0; antes = c;
        if (seg >= nota || quieto == 80 || quieto == 480) { nota = seg + (seg < 240 ? 10 : 60); if (seg < 3600 || quieto) anotar("%4u s  cuadro %d, abiertos %u, SD: %u lecturas, %u KB, %u escrituras, %u ms; ultimo %s", (unsigned)seg, c, (unsigned)abiertos, dnd_sd_reads, dnd_sd_kb, dnd_sd_writes, (unsigned)ticks_to_millisecs(dnd_sd_ticks), ultimo_abierto); 
#ifndef SVWII_SIN_SUCESOS
            if (seg < 3600) for (int i = 0; i < 4; i++) { u32 k, h; WPAD_Cuenta(i, &k, &h); if (k) anotar("        mando %d: %u informes, espera mas larga %u ms", i + 1, (unsigned)k, (unsigned)h); }
#endif
#ifdef VARIOS
            if (red_cuenta[1] | red_cuenta[3]) anotar("        red: entraron %u KB en %u paquetes, salieron %u KB en %u", red_cuenta[0] >> 10, red_cuenta[1], red_cuenta[2] >> 10, red_cuenta[3]);
#endif
        }
        if (quieto == 80 || quieto == 480) { anotar("   sin dibujar hace %d s", quieto / 4); donde_quedo(h); }
    }
}
static void *correr(void *x) { GX_SetCurrentGXThread(); (void)x; int r = programa_correr(alta, MONTON, __builtin_frame_address(0)); SYS_Report("FIN %d, pedido %u, recolecciones %u\n", r, (unsigned)rt_usado, (unsigned)rt_recolecciones()); exit(r); return NULL; }
#ifdef BOTONES_PRUEBA
/* Solo para probar: con carrito.txt en la SD, aprieta A de a ratos mientras dura la prueba del carrito de la mina. */
int dnd_host_pad(int p, int f) { static int hay = -1; if (p) return -1; if (hay < 0) { FILE *q = fopen(SD "carrito.txt", "r"); hay = q != NULL; if (q) fclose(q); } return hay && f > 330 && f < 5400 && f % 70 < 12 ? 4096 : 0; }
int dnd_host_pointer(float *o, int f) { (void)o; (void)f; return 0; }
#endif
extern void *dnd_xna_low; extern u32 dnd_xna_low_bytes;
void dnd_xna_hang(const char *t) { anotar("%s", t); }
/* La lista de ordenes de la placa y las dos pantallas, en la primera memoria, antes de que malloc la use. */
static void apartar(void) {
    VIDEO_Init(); u32 p = VIDEO_GetFrameBufferSize(VIDEO_GetPreferredMode(NULL)); if (p < 640 * 480 * 2) p = 640 * 480 * 2; p = (p + 64) & ~31;
    for (int i = 2; i >= 0; i--) {      /* al empezar, malloc entrega de la primera memoria mientras le quede */
        const u32 k = LISTA + i * p; void *m = memalign(32, k); if (m && (u32)m + k <= 0x81800000) { dnd_xna_low = m; dnd_xna_low_bytes = k; break; } free(m);
    }
    SYS_Report("primera memoria: %u KB en %p\n", (unsigned)dnd_xna_low_bytes >> 10, dnd_xna_low);
}
int main(void) {
    apartar();
    rt_nombres = SD "nombres.txt";
#ifdef DND_TRACE_THROW
    extern const char *rt_avisar; rt_avisar = "Exception";
#endif
    salida = devoptab_list[STD_OUT]; texto = stdout; al_morir = rt_parar; SYS_STDIO_Report(true); alta = (u8 *)(((u32)SYS_GetArena2Lo() + 31) & ~31); SYS_SetArena2Lo(alta + MONTON + PILA);
    programa_lugar(lugar, LUGAR_CODIGO, lugar + LUGAR_CODIGO, LUGAR_DATOS); trampas_poner();
    if (!dnd_wii_sd_mount()) dnd_wii_message("No encuentro la tarjeta SD.", ""); if (access(INSTALADO, F_OK)) { pantalla(); ins_memoria(alta + (1 << 20), (u8 *)SYS_GetArena2Hi() - (256 << 10) - alta - (1 << 20)); instalar(); }
    if (!leer_lista()) dnd_wii_message("Falta svwii/programa.txt en la SD.", "Corre primero el instalador.");
    WPAD_Init();      /* que el control se conecte mientras se lee el codigo, no en medio de la carga del juego */
    preparar(); stdout = texto; { GXRModeObj *v = VIDEO_GetPreferredMode(NULL); anotar("video: modo %u, %ux%u a %u lineas, ancho %u, %s, imagen %s", (unsigned)v->viTVMode, v->fbWidth, v->efbHeight, v->xfbHeight, v->viWidth, v->viTVMode & 3 ? "progresivo" : "entrelazado", CONF_GetAspectRatio() ? "16:9" : "4:3"); } anotar("ordenes de la placa en %p, apartados %u KB", dnd_xna_low, (unsigned)dnd_xna_low_bytes >> 10); registro(); DCFlushRange(lugar, sizeof lugar); ICInvalidateRange(cod, ncod); programa_tomar(); dnd_managed_fp_enter();
    lwp_t h; LWP_CreateThread(&h, correr, NULL, alta + MONTON, PILA, LWP_GetThreadPriority(LWP_GetSelf())); LWP_SetThreadPriority(LWP_GetSelf(), LWP_GetThreadPriority(LWP_GetSelf()) + 8); cuidar(h); return 0;
}
