/* Dibujo, tarjeta y conexion con el juego de la pantalla de botones. Lo incluye dnd_wii_pad.h en la Wii.
 * Memoria fija: 8 KB de letras (las que trae libogc) y menos de 1 KB de datos. */
#pragma once
#include <malloc.h>
#include <ogc/lwp_watchdog.h>
#include <stdio.h>
#define BOT_RUTA "sd:/svwii/botones.cfg"
#define BOT_PANTALLA "sd:/svwii/pantalla.cfg"
extern u8 console_font_8x16[];
extern bool dnd_wii_sd_mount(void) __attribute__((weak));
extern uint8_t dnd_jugando_solo(void) __attribute__((weak));

static uint32_t bot_ms(void) { return (uint32_t)ticks_to_millisecs(gettime()); }
static uint8_t bot_margen_antes[2] = {255, 255};
static void bot_recorte(int w, int h);
static bool bot_abierta(int p) { return bot_pantallas[p].open; }
static void bot_cargar(void) {
    static bool done; if (done) return; done = true;
    BotArchivo f; size_t n = 0;
    if (dnd_wii_sd_mount) dnd_wii_sd_mount();
    FILE *in = fopen(BOT_RUTA, "rb");
    if (in) { n = fread(&f, 1, sizeof f, in); if (n == sizeof f && fgetc(in) != EOF) n = 0; fclose(in); }
    bot_leer(bot_mapas, &f, n);
    int v, h; in = fopen(BOT_PANTALLA, "r"); if (!in) return;
    if (fscanf(in, "%d %d", &v, &h) == 2 && v >= 0 && v < BOT_MARGENES && h >= 0 && h < BOT_MARGENES) { bot_margen[0] = v; bot_margen[1] = h; }
    fclose(in); memcpy(bot_margen_antes, bot_margen, 2);
}
static void bot_guardar(void) {
    BotArchivo f; bot_armar(&f, bot_mapas);
    FILE *out = fopen(BOT_RUTA, "wb");
    if (!out) return;                       /* sin tarjeta vale igual hasta apagar */
    fwrite(&f, 1, sizeof f, out); fclose(out);
}
static void bot_cerrada(int p) {
    if (memcmp(bot_margen, bot_margen_antes, 2)) { FILE *out = fopen(BOT_PANTALLA, "w"); if (out) { fprintf(out, "%d %d\n", bot_margen[0], bot_margen[1]); fclose(out); memcpy(bot_margen_antes, bot_margen, 2); } }
    if (memcmp(&bot_pantallas[p].was, &bot_mapas[p], sizeof(BotMapa))) bot_guardar(); }
static uint32_t bot_mando(int p, int attached, uint32_t held, float stick) {
    bot_cargar();
    BotPantalla *s = &bot_pantallas[p];
    bool was = s->open;
    uint32_t seen = bot_paso(s, &bot_mapas[p], attached == PAD_NUNCHUK ? 1 : attached == PAD_SOLO ? 0 : 2, held, stick, bot_ms());
    if (was && !s->open) bot_cerrada(p);
    return seen;
}
static void bot_desconectado(int p) { if (bot_pantallas[p].open) { bot_cerrar(&bot_pantallas[p], 0); bot_cerrada(p); } }

/* ---- Letras: del 32 al 126 y estas, en una imagen I4 de 128x128 ---- */
static const struct { uint16_t code; uint8_t glyph; } bot_extra[] = {
    {0xE1, 160}, {0xE9, 130}, {0xED, 161}, {0xF3, 162}, {0xFA, 163}, {0xF1, 164}, {0xBF, 168}, {0xA1, 173},
    {0x2191, 24}, {0x2193, 25}, {0x2192, 26}, {0x2190, 27}
};
#define BOT_EXTRAS (sizeof bot_extra / sizeof *bot_extra)
static u8 bot_letras[128 * 128 / 2] ATTRIBUTE_ALIGN(32);
static void bot_letras_armar(void) {
    static bool done; if (done) return; done = true;
    for (int i = 0; i < 95 + (int)BOT_EXTRAS; i++) {
        const u8 *g = &console_font_8x16[(i < 95 ? i + 32 : bot_extra[i - 95].glyph) * 16];
        int x0 = i % 16 * 8, y0 = i / 16 * 16;
        for (int y = 0; y < 16; y++) for (int x = 0; x < 8; x++) if (g[y] >> (7 - x) & 1) {
            int px = x0 + x, py = y0 + y;            /* bloques de 8x8, 32 bytes */
            bot_letras[(py / 8 * 16 + px / 8) * 32 + py % 8 * 4 + px % 8 / 2] |= px & 1 ? 0x0f : 0xf0;
        }
    }
    DCFlushRange(bot_letras, sizeof bot_letras);
}
static int bot_letra(const char **s) {
    unsigned char c = *(*s)++;
    if (c < 0x80) return c < 32 || c > 126 ? '?' - 32 : c - 32;
    int code = c & (c >= 0xE0 ? 0x0F : 0x1F);
    while ((**s & 0xC0) == 0x80) code = code << 6 | (*(*s)++ & 0x3F);
    for (int i = 0; i < (int)BOT_EXTRAS; i++) if (bot_extra[i].code == code) return 95 + i;
    return '?' - 32;
}
static void bot_punto(float x, float y, u32 rgba, float u, float v) { GX_Position2f32(x, y); GX_Color1u32(rgba); GX_TexCoord2f32(u, v); }
static void bot_caja(float x, float y, float w, float h, u32 rgba) {
    GX_SetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    GX_Begin(GX_QUADS, GX_VTXFMT0, 4);
    bot_punto(x, y, rgba, 0, 0); bot_punto(x + w, y, rgba, 0, 0); bot_punto(x + w, y + h, rgba, 0, 0); bot_punto(x, y + h, rgba, 0, 0);
    GX_End();
}
static void bot_texto(float x, float y, float sx, float sy, u32 rgba, const char *s) {
    GX_SetTevOp(GX_TEVSTAGE0, GX_MODULATE);
    for (; *s; x += 8 * sx) {
        int i = bot_letra(&s); if (!i) continue;
        float u = i % 16 / 16.f, v = i / 16 / 8.f;
        GX_Begin(GX_QUADS, GX_VTXFMT0, 4);
        bot_punto(x, y, rgba, u, v); bot_punto(x + 8 * sx, y, rgba, u + 1 / 16.f, v);
        bot_punto(x + 8 * sx, y + 16 * sy, rgba, u + 1 / 16.f, v + 1 / 8.f); bot_punto(x, y + 16 * sy, rgba, u, v + 1 / 8.f);
        GX_End();
    }
}
/* Tapa entera la parte de pantalla de ese jugador: (x, w) en pixeles, con 36 letras por renglon. */
static void bot_panel(int p, float x, float w, float h, bool side) {
    const BotPantalla *s = &bot_pantallas[p];
    float sx = side ? 1 : w > 600 ? 2 : (w - 24) / 288, line = h / 18.5f > 25 ? 25 : h / 18.5f, sy = line / 17, left = x + (w - 36 * 8 * sx) / 2, y = (h - 17.75f * line) / 2;
    char text[96];
    bot_caja(x, 0, w, h, 0x5ab4ffff); bot_caja(x + 3, 3, w - 6, h - 6, 0x18202cff);      /* el borde muestra si la tele recorta */
    snprintf(text, sizeof text, "BOTONES DEL JUGADOR %d", p + 1);
    bot_texto(left, y, sx, sy, 0xffd880ff, text); y += line;
    bot_texto(left, y, sx, sy, 0x9fb4ccff, s->nun ? "Con Wiimote y Nunchuk" : "Con el Wiimote solo, acostado"); y += line * 1.25f;
    for (int i = 0; i < BOT_FILAS; i++) {
        if (i == BOT_RESTAURAR) y += line * .25f;
        bool here = i == s->row;
        if (here) bot_caja(left - 4 * sx, y - 1, 36 * 8 * sx + 8 * sx, line, s->capture ? 0x7a4a12ff : 0x2f5d8cff);
        bot_texto(left, y, sx, sy, 0xffffffff, bot_nombre[i]);
        if (i < BOT_RESTAURAR) {
            if (here && s->capture) {
                int rest = (int)(BOT_ESPERA_MS - (bot_ms() - s->since) + 999) / 1000; if (rest < 0) rest = 0; if (rest > 5) rest = 5;
                snprintf(text, sizeof text, "Apretá uno... %d", rest);
            } else bot_valor(&bot_mapas[p], s->nun, i + 1, text, sizeof text);
            bot_texto(left + 19 * 8 * sx, y, sx, sy, here ? 0xffffffff : 0xffd880ff, text);
        }
        if (i == BOT_ALTO || i == BOT_ANCHO) { snprintf(text, sizeof text, "%d de %d", bot_margen[i - BOT_ALTO], BOT_MARGENES - 1); bot_texto(left + 23 * 8 * sx, y, sx, sy, here ? 0xffffffff : 0xffd880ff, text); }
        y += line;
    }
    y += line * .25f;
    bot_texto(left, y, sx, sy, 0x9be29bff, bot_aviso[s->notice]); y += line;
    const char *help = s->capture ? (s->nun ? "Cualquier botón, menos HOME" : "Uno solo, o B y otro a la vez") : s->nun ? "Cruz: elegir  A: cambiar  B: salir" : "Cruz: elegir  2: cambiar  1: salir";
    bot_texto(left, y, sx, sy, 0x9fb4ccff, help);
}
/* Despues de lo que dibujo el juego y antes de mostrar el cuadro. Deja la placa como la dejan los otros dibujos sueltos. */
static bool bot_dibujar(int w, int h) {
    bool any = false, full = dnd_jugando_solo && dnd_jugando_solo();
    for (int p = 0; p < 4; p++) {
        if (!bot_pantallas[p].open) continue;
        if (!any) {
            Mtx id; guMtxIdentity(id); GX_LoadPosMtxImm(id, GX_PNMTX0);
            GX_SetNumTevStages(1); bot_recorte(w, h);
            GX_SetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
            bot_letras_armar();
            GXTexObj obj; GX_InitTexObj(&obj, bot_letras, 128, 128, GX_TF_I4, GX_CLAMP, GX_CLAMP, GX_FALSE);
            GX_InitTexObjFilterMode(&obj, GX_LINEAR, GX_LINEAR); GX_LoadTexObj(&obj, GX_TEXMAP0);
        }
        any = true;
        if (full) { bot_panel(p, 0, w, h, false); break; }
        bot_panel(p, p & 1 ? w / 2 : 0, w / 2, h, true);
    }
    if (any) GX_SetTevOp(GX_TEVSTAGE0, GX_MODULATE);
    return any;
}
static int pad_read(int p, float *o);
/* Jugando solo, el juego espera aca mientras la pantalla esta abierta. De a dos no se puede frenar: el otro sigue. */
static bool bot_pausa(void) {
    if (!dnd_jugando_solo || !dnd_jugando_solo()) return false;
    WPAD_ScanPads();
    for (int p = 0; p < 4; p++) if (bot_pantallas[p].open) { float o[6] = {0}; pad_read(p, o); return bot_pantallas[p].open; }
    return false;
}
