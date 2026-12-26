/* Primera vez: prepara la copia del juego que cada persona pone en su SD y deja todo en sd:/svwii.
 * Codigo propio. No trae ni descarga ningun archivo de juego, y no toca los originales. */
#include "comun.h"
#include "instalar.h"
#include <dirent.h>
#include <gccore.h>
#include <ogc/lwp_watchdog.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>
#include "svwii_mandos.h"

#define SALIDA "sd:/svwii"
#define DIARIO SALIDA "/instalador.txt"
#define PROPIO "sd:/apps/svwii/propio"
#define VERSION 2
#define PROBADA "1.6.15"
char error_texto[256];
void fallo(const char *f, ...) { va_list a; va_start(a, f); vsnprintf(error_texto, sizeof error_texto, f, a); va_end(a); }

enum { SI = 1, SONIDO = 4, SALIR = 8 };
static volatile int apagar;
static void al_apagar(void) { apagar = 1; }
static void al_apagar_mando(s32 c) { (void)c; apagar = 1; }
static void al_reset(void) { apagar = 2; }
static int teclas(void) {
    int r = 0; WPAD_ScanPads(); PAD_ScanPads();
    for (int i = 0; i < 4; i++) {
        u32 w = WPAD_ButtonsDown(i), g = PAD_ButtonsDown(i);
        if (w & (WPAD_BUTTON_A | WPAD_BUTTON_2) || g & PAD_BUTTON_A) r |= SI;
        if (w & WPAD_BUTTON_1 || g & PAD_BUTTON_Y) r |= SONIDO;
        if (w & WPAD_BUTTON_HOME || g & PAD_BUTTON_START) r |= SALIR;
    }
    return apagar ? r | SALIR : r;
}
static int esperar(int cuales) { int t; fflush(stdout); while (!((t = teclas()) & (cuales | SALIR))) VIDEO_WaitVSync(); return t; }
static void titulo(void) { printf("\x1b[2J\x1b[1;0H\x1b[32;1m  Preparar tu copia para la Wii\x1b[37;1m   (programa no oficial)\n\n"); }

/* ---- Barra ---- */
static u64 empezo, ultima; static uint32_t primero; static int etapa = -1;
static int dibujar(const char *que, uint32_t hecho, uint32_t total) {
    u64 t = gettime();
    if (ultima && hecho < total && ticks_to_millisecs(t - ultima) < 200) return 1;
    ultima = t; if (etapa < 0) { etapa = 1; empezo = t; primero = hecho; }
    int p = total ? (int)((u64)hecho * 100 / total) : 0, n = p * 40 / 100; char barra[41];
    for (int i = 0; i < 40; i++) barra[i] = i < n ? '#' : '-';
    barra[40] = 0;
    size_t l = strlen(que); if (l > 60) que += l - 60;
    u32 seg = ticks_to_millisecs(t - empezo) / 1000; char falta[32] = "";
    if (seg > 15 && hecho > primero) { u32 r = (u64)seg * (total - hecho) / (hecho - primero); if (r < 36000) snprintf(falta, sizeof falta, "faltan %u:%02u", (unsigned)r / 60, (unsigned)r % 60); }
    printf("\x1b[12;2H[%s] %3d%%\x1b[14;2H%-60s\x1b[16;2H%-30s", barra, p, que, falta); fflush(stdout);
    return !(teclas() & SALIR);
}
Avance avance = dibujar;

/* ---- Diario: por donde iba ---- */
static uint32_t hecho_c, hecho_s, marca; static int listo_c, listo_s;
static void guardar(void) {
    FILE *f = fopen(DIARIO, "wb"); if (!f) return;
    fprintf(f, "instalador %d\ncopia %u\ncontenido %u %d\nsonido %u %d\nfin\n", VERSION, (unsigned)marca, (unsigned)hecho_c, listo_c, (unsigned)hecho_s, listo_s); fclose(f);
}
static void leer(void) {
    unsigned v = 0, m = 0, c = 0, s = 0; int lc = 0, ls = 0, n; char fin[8] = ""; FILE *f = fopen(DIARIO, "rb"); if (!f) return;
    n = fscanf(f, "instalador %u copia %u contenido %u %d sonido %u %d %7s", &v, &m, &c, &lc, &s, &ls, fin); fclose(f);
    if (n == 7 && v == VERSION && m == marca && !strcmp(fin, "fin")) { hecho_c = c; hecho_s = s; listo_c = lc; listo_s = ls; }
}
static void nota_c(uint32_t n) { hecho_c = n; guardar(); }
static void nota_s(uint32_t n) { hecho_s = n; guardar(); }

/* ---- Buscar la copia: la carpeta del juego entera, de PC o de Mac, en la raiz de la SD o dentro de una carpeta ---- */
static const char *propias[] = { "Nucleo", "DolphinDotNet.Core", "MonoGame.Framework" };
static const char *suyas[] = { "BmFont", "CPExtBmFont", "GalaxyCSharp", "Lidgren.Network", "SkiaSharp", "StardewValley.GameData", "Steamworks.NET", "TextCopy", "xTile", "Stardew Valley" };
enum { SUYAS = sizeof suyas / sizeof *suyas };
static char copia[300], codigo[300], falta[80], parecida[300];
static long largo(const char *a, const char *b) { char t[400]; struct stat st; snprintf(t, sizeof t, "%s/%s", a, b); return stat(t, &st) ? -1 : (long)st.st_size; }
static int carpeta(const char *a) { struct stat st; return !stat(a, &st) && S_ISDIR(st.st_mode); }
static int probar(const char *base) {
    for (int mac = 0; mac < 2; mac++) {
        char c[300], d[300]; snprintf(c, sizeof c, mac ? "%s/Contents/Resources/Content" : "%s/Content", base); snprintf(d, sizeof d, mac ? "%s/Contents/MacOS" : "%s", base);
        if (!carpeta(c)) continue;
        snprintf(parecida, sizeof parecida, "%s", c); long n = largo(c, "ContentHashes.json"); falta[0] = 0;
        if (n <= 0 || largo(c, "Data") < 0 || largo(c, "Maps") < 0 || largo(c, "XACT") < 0) { snprintf(falta, sizeof falta, "la carpeta Content completa"); continue; }
        uint32_t m = (uint32_t)n;
        for (int i = 0; i < SUYAS && !falta[0]; i++) { char t[80]; snprintf(t, sizeof t, "%s.dll", suyas[i]); long k = largo(d, t); if (k <= 0) snprintf(falta, sizeof falta, "%s", t); m = m * 31 + (uint32_t)k; }
        if (falta[0]) continue;
        snprintf(copia, sizeof copia, "%s", c); snprintf(codigo, sizeof codigo, "%s", d); marca = m; return 1;
    }
    return 0;
}
static int buscar(void) {
    if (probar("sd:")) return 1;
    DIR *d = opendir("sd:/"); struct dirent *e; int hay = 0; if (!d) return 0;
    while (!hay && (e = readdir(d))) {
        char t[300]; if (e->d_name[0] == '.' || !strcasecmp(e->d_name, "svwii") || !strcasecmp(e->d_name, "apps")) continue;
        snprintf(t, sizeof t, "sd:/%s", e->d_name); if (carpeta(t)) hay = probar(t);
    }
    closedir(d); return hay;
}
/* La version que dice el archivo del programa ("1.6.15.x"), o vacio. */
static void version(char *v, size_t cap) {
    char t[400]; v[0] = 0; snprintf(t, sizeof t, "%s/Stardew Valley.dll", codigo); FILE *f = fopen(t, "rb"); if (!f) return;
    enum { COLA = 65536 }; u8 *b = malloc(COLA); fseek(f, 0, SEEK_END); long n = ftell(f), de = n > COLA ? n - COLA : 0; fseek(f, de, SEEK_SET); size_t k = b ? fread(b, 1, COLA, f) : 0; fclose(f);
    static const char clave[] = "FileVersion";
    for (size_t i = 0; b && i + 64 < k; i++) {
        size_t j = 0; while (j < sizeof clave && b[i + 2 * j] == (u8)clave[j] && !b[i + 2 * j + 1]) j++;
        if (j < sizeof clave) continue;
        size_t p = i + 2 * j, q = 0; while (p + 2 < k && !b[p]) p += 2;
        while (p + 2 < k && q + 1 < cap && (b[p] == '.' || (b[p] >= '0' && b[p] <= '9'))) { v[q++] = b[p]; p += 2; }
        v[q] = 0; break;
    }
    free(b);
}
static void salir_ya(void) { if (apagar == 1) SYS_ResetSystem(SYS_POWEROFF, 0, 0); exit(0); }
static void cerrar_con(const char *color, const char *texto) { printf("\x1b[19;0H\x1b[%sm  %s\x1b[37;1m\n\n  HOME: salir\n", color, texto); SYS_Report("instalador: %s %s\n", texto, error_texto); esperar(SALIR); salir_ya(); }

/* ---- Codigo: se copian tal cual los archivos del programa, para poder sacar despues la carpeta original ---- */
static int copiar(const char *de, const char *a) {
    enum { PEDAZO = 262144 }; FILE *f = fopen(de, "rb"), *g = f ? fopen(a, "wb") : NULL; u8 *b = malloc(PEDAZO); size_t k; int bien = f && g && b;
    if (f) setvbuf(f, NULL, _IONBF, 0);
    if (g) setvbuf(g, NULL, _IONBF, 0);
    while (bien && (k = fread(b, 1, PEDAZO, f)) > 0) bien = fwrite(b, 1, k, g) == k;
    if (f) { if (ferror(f)) bien = 0; fclose(f); }
    if (g && fclose(g)) bien = 0;
    free(b); return bien;
}
static int copiar_codigo(void) {
    char a[400], b[400]; mkdir(SALIDA "/dll", 0755);
    for (int i = 0; i < SUYAS; i++) {
        if (!avance(suyas[i], i, SUYAS)) return 2;
        snprintf(a, sizeof a, "%s/%s.dll", codigo, suyas[i]); snprintf(b, sizeof b, SALIDA "/dll/%s.dll", suyas[i]);
        if (!copiar(a, b)) { fallo("No pude copiar %s.dll: la SD puede estar llena", suyas[i]); return 1; }
    }
    avance("Listo", SUYAS, SUYAS); return 0;
}
/* La lista va al final de todo: que exista quiere decir que la copia ya esta preparada. */
static int escribir_lista(void) {
    FILE *f = fopen(SALIDA "/programa.nuevo", "wb"); if (!f) return 0;
    for (unsigned i = 0; i < sizeof propias / sizeof *propias; i++) fprintf(f, PROPIO "/%s.dll\n", propias[i]);
    for (int i = 0; i < SUYAS; i++) { if (i == SUYAS - 1) fprintf(f, PROPIO "/Cambios.dll\n"); fprintf(f, SALIDA "/dll/%s.dll\n", suyas[i]); }
    int bien = !ferror(f); if (fclose(f)) bien = 0;
    remove(INSTALADO); return bien && !rename(SALIDA "/programa.nuevo", INSTALADO);
}

void instalar(void) {
    WPAD_Init(); PAD_Init(); SYS_SetPowerCallback(al_apagar); WPAD_SetPowerButtonCallback(al_apagar_mando); SYS_SetResetCallback(al_reset);
    titulo(); printf("  Revisando la tarjeta SD...\n"); fflush(stdout);
    if (largo(PROPIO, "Cambios.dll") <= 0 || largo(PROPIO, "Nucleo.dll") <= 0) { titulo(); printf("  Falta la carpeta apps/svwii/propio, que viene con este programa.\n"); cerrar_con("31;1", "Copia de nuevo la carpeta apps/svwii entera a la SD."); }
    if (!buscar()) {
        titulo();
        if (parecida[0]) printf("  Encontre %s,\n  pero falta: %s\n\n", parecida, falta);
        printf("  Falta tu copia de Stardew Valley. En la computadora:\n\n"
               "  1. Abri la carpeta donde esta instalado el juego.\n"
               "     Steam: Administrar > Ver archivos locales.\n"
               "  2. Copia esa carpeta entera a la tarjeta SD.\n"
               "     En Mac alcanza con la carpeta Contents.\n"
               "  3. Volve a abrir este programa.\n");
        cerrar_con("33;1", "Este programa no trae archivos del juego.");
    }
    char v[24]; version(v, sizeof v); mkdir(SALIDA, 0755); leer(); SYS_Report("instalador: copia %s, codigo %s, version %s\n", copia, codigo, v);
    int sonido = 1, seguir = hecho_c || hecho_s; struct statvfs vf; unsigned libres = statvfs("sd:/", &vf) ? 0 : (unsigned)((u64)vf.f_bfree * vf.f_frsize >> 20);
    for (;;) {
        titulo(); printf("  Copia encontrada: %s\n  Version: %s\n  Espacio libre en la SD: %u MB%s\n\n", copia, v[0] ? v : "no la pude leer", libres, !seguir && libres && libres < 500 ? "   (se recomiendan 500)" : "");
        if (strncmp(v, PROBADA, strlen(PROBADA))) printf("\x1b[33;1m  Esto se probo solo con la version " PROBADA ": con otra puede fallar.\x1b[37;1m\n\n");
        printf("  Sonido y musica: %s   (1 cambia)\n\n  A: %s     HOME: salir\n\n", sonido ? "SI" : "NO", seguir ? "seguir donde quedo" : "empezar");
        printf("  Tarda varios minutos y se hace una sola vez.\n  Tus archivos originales no se tocan.\n");
        int t = esperar(SI | SONIDO); if (t & SALIR) salir_ya();
        if (t & SONIDO) { sonido = !sonido; continue; }
        break;
    }
    titulo(); printf("  HOME: parar. Despues sigue desde ahi.\n"); guardar(); u64 t0 = gettime(); int r = 0;
    if (!listo_c) {
        Cuenta c; printf("\x1b[8;2H%-50s", "Paso 1 de 4: imagenes, mapas y datos"); etapa = -1; ultima = 0;
        r = convertir_contenido(copia, SALIDA "/Content", hecho_c, nota_c, &c); if (!r) { listo_c = 1; guardar(); SYS_Report("instalador: contenido en %u s\n", (unsigned)(ticks_to_millisecs(gettime() - t0) / 1000)); }
    }
    if (!r && sonido && !listo_s) {
        char x[320]; snprintf(x, sizeof x, "%s/XACT", copia); printf("\x1b[8;2H%-50s", "Paso 2 de 4: sonido y musica"); etapa = -1; ultima = 0;
        r = convertir_sonido(x, SALIDA "/sonido", hecho_s, nota_s); if (!r) { listo_s = 1; guardar(); }
    }
    if (!r) { printf("\x1b[8;2H%-50s", "Paso 3 de 4: archivos del programa"); etapa = -1; ultima = 0; r = copiar_codigo(); }
    if (!r && !escribir_lista()) { fallo("No pude escribir en la SD: puede estar llena"); r = 1; }
    if (r == 2) salir_ya();
    if (r == 1) { printf("\x1b[18;2H%s\n", error_texto); cerrar_con("31;1", "No pude terminar. Lo hecho hasta aca queda guardado."); }
    SYS_Report("instalador: listo en %u s\n", (unsigned)(ticks_to_millisecs(gettime() - t0) / 1000));
    SYS_SetPowerCallback(NULL); WPAD_SetPowerButtonCallback(NULL); SYS_SetResetCallback(NULL);
}
