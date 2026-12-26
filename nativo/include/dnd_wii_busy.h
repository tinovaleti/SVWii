/* Aviso de espera: si el juego pasa un rato sin mostrar un cuadro nuevo, dibuja un molino que gira
 * sobre la imagen que ya esta en pantalla. Lo mueve la interrupcion de video, asi que anda aunque
 * el programa este ocupado leyendo la SD o creando la partida. No usa GX, ni monton, ni decimales. */
#ifndef DND_WII_BUSY_H
#define DND_WII_BUSY_H
#include <stdint.h>
#include "dnd_wii_busy_art.h"

#ifndef DND_BUSY_WAIT
#define DND_BUSY_WAIT 60        /* barridos sin cuadro nuevo antes de mostrarlo: 1 s a 60 Hz */
#endif
#define BUSY_STEP 6             /* barridos por paso de giro */
#define BUSY_W 88               /* recuadro en puntos dobles: 176x92 en pantalla */
#define BUSY_H 92

/* Dos pixeles por palabra: Y Cb Y Cr. Fondo, aspa, aspa en sombra, poste y texto. */
static const uint32_t busy_color[4] = {0x20862079, 0xdc78dc88, 0xa07ca086, 0x8a608aa8};
#define BUSY_EDGE 0x8a608aa8

static void busy_mill_draw(uint32_t *box, int stride, int step) {
    uint32_t *to = box + 10 * stride + (BUSY_W - BUSY_N) / 2;
    for (int y = 0; y < BUSY_N * 2; y++, to += stride)
        for (int x = 0; x < BUSY_N; x++) to[x] = busy_color[busy_mill[step & 3][y >> 1][x >> 4] >> (30 - 2 * (x & 15)) & 3];
}
static void busy_box_draw(uint32_t *box, int stride) {
    for (int y = 0; y < BUSY_H; y++)
        for (int x = 0; x < BUSY_W; x++)
            box[y * stride + x] = y < 2 || y >= BUSY_H - 2 || !x || x == BUSY_W - 1 ? BUSY_EDGE : busy_color[0];
    uint32_t *to = box + 72 * stride + (BUSY_W - BUSY_TEXT_W) / 2;
    for (int y = 0; y < 14; y++, to += stride)
        for (int x = 0; x < BUSY_TEXT_W; x++) if (busy_text[y >> 1][x >> 5] >> (31 - (x & 31)) & 1) to[x] = busy_color[1];
}

#ifdef GEKKO
#include <gccore.h>
static volatile uint32_t busy_quiet;      /* barridos desde el ultimo cuadro */
static uint32_t *volatile busy_screen;    /* imagen que se esta viendo; NULL: no dibujar */
static int busy_width, busy_height;
static void busy_tick(u32 retrace) {
    (void)retrace;
    uint32_t *screen = busy_screen;
    if (!screen) return;
    uint32_t n = busy_quiet++;
    if (n < DND_BUSY_WAIT || (n - DND_BUSY_WAIT) % BUSY_STEP) return;
    uint32_t step = (n - DND_BUSY_WAIT) / BUSY_STEP;
    int stride = busy_width / 2;
    uint32_t *box = screen + (busy_height - BUSY_H) / 2 * stride + (stride - BUSY_W) / 2;
    if (!step) busy_box_draw(box, stride);
    busy_mill_draw(box, stride, step);
}
/* Antes de tocar las pantallas, y para siempre en un mensaje de error. */
static void busy_stop(void) { busy_screen = NULL; }
/* Cuando "screen" es lo que se ve. */
static void busy_shown(void *screen, int width, int height) {
    busy_width = width; busy_height = height; busy_quiet = 0; busy_screen = screen;
}
static void busy_init(void) { VIDEO_SetPostRetraceCallback(busy_tick); }
#endif
#endif
