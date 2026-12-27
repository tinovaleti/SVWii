/* Mensaje a pantalla completa con la consola de texto de la Wii: no usa GX, asi que sirve aunque el dibujo haya quedado a medias. */
#include "dnd_managed.h"
#include <gccore.h>
#include "svwii_mandos.h"
#include <fat.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>

bool dnd_wii_sd_mount(void);
void *dnd_xna_screen(void);
const char *dnd_last_throw(unsigned i) __attribute__((weak));
void dnd_wii_message(const char *title, const char *body) {
    { extern void dnd_xna_sound_halt(void) __attribute__((weak)); if (dnd_xna_sound_halt) dnd_xna_sound_halt(); }
    { extern void dnd_wii_console_ready(void) __attribute__((weak)); if (dnd_wii_console_ready) dnd_wii_console_ready(); }
    VIDEO_Init();
    GXRModeObj *mode = VIDEO_GetPreferredMode(NULL);
    /* Si el juego ya tenia su pantalla se usa esa: puede no quedar memoria para otra. */
    void *screen = dnd_xna_screen();
    extern void *dnd_xna_low __attribute__((weak)); extern u32 dnd_xna_low_bytes __attribute__((weak));
    if (!screen && &dnd_xna_low && dnd_xna_low && dnd_xna_low_bytes > (256 << 10)) screen = MEM_K0_TO_K1((char *)dnd_xna_low + (256 << 10));      /* apartada en la primera memoria */
    if (!screen) screen = MEM_K0_TO_K1(SYS_AllocateFramebuffer(mode));
    VIDEO_ClearFrameBuffer(mode, screen, COLOR_BLACK);
    CON_Init(screen, 24, 32, mode->fbWidth - 48, mode->xfbHeight - 64, mode->fbWidth * VI_DISPLAY_PIX_SZ);
    VIDEO_Configure(mode); VIDEO_SetNextFramebuffer(screen); VIDEO_SetBlack(false); VIDEO_Flush();
    VIDEO_WaitVSync(); VIDEO_WaitVSync();
    struct stat info; bool card = dnd_wii_sd_mount(), content = card && !stat("sd:/svwii/Content", &info);
    /* Con el detalle en la tarjeta se puede buscar la causa sin repetir la falla. */
    FILE *log = card && dnd_last_throw ? fopen("sd:/svwii/error.txt", "w") : NULL;
    if (log) {
        fprintf(log, "%s\n%s\n\n", title, body);
        for (unsigned i = 0; i < 4; i++) fprintf(log, "%s\n", dnd_last_throw(i));
        fclose(log);
    }
    /* Sin esto, lo ultimo escrito puede quedar sin anotar en la tarjeta. */
    if (card) { extern bool dnd_gc_storage_unmount(int device); dnd_gc_storage_unmount(2); }
    printf("\n %s\n\n %s\n\n Tarjeta SD: %s\n Carpeta svwii/Content: %s\n\n START o HOME: salir\n", title, body, card ? "abierta" : "NO se encontro", content ? "esta" : "NO esta");
    if (log) printf("\n El detalle quedo en la tarjeta: svwii/error.txt\n\n%s\n", dnd_last_throw(3));
    SYS_Report("%s\n%s\nSD %d, contenido %d\n", title, body, card, content);
    PAD_Init(); WPAD_Init();
    for (;;) {
        PAD_ScanPads(); WPAD_ScanPads();
        if ((PAD_ButtonsDown(0) & PAD_BUTTON_START) || (WPAD_ButtonsDown(0) & WPAD_BUTTON_HOME)) exit(0);
        VIDEO_WaitVSync();
    }
}
/* Antes de empezar: sin los archivos convertidos el juego no puede arrancar. */
void dnd_wii_check_content(void) {
    struct stat info;
    if (!dnd_wii_sd_mount()) dnd_wii_message("No encuentro la tarjeta SD.", "");
    if (stat("sd:/svwii/Content/ContentHashes.json", &info)) dnd_wii_message("La tarjeta SD no tiene los archivos convertidos.", "");
}
