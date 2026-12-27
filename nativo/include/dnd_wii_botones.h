/* Botones a eleccion: que hace cada boton, por jugador y por esquema (Nunchuk o Wiimote solo), y la
 * pantalla para cambiarlo. Aca esta la logica, sin dibujo ni tarjeta, para poder probarla en una PC.
 *
 * Reglas que evitan que alguien quede trabado:
 *  - Toda accion tiene siempre al menos un boton. Si el elegido estaba ocupado, los dos se intercambian.
 *  - Caminar, HOME y la combinacion que abre la pantalla (- y + un segundo) no se pueden cambiar.
 *  - La pantalla se maneja siempre con los mismos botones, sin mirar lo configurado.
 *  - Con Nunchuk, en los menus del juego A acepta, C vuelve y la cruz mueve, pase lo que pase. */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

enum { BOT_NADA, BOT_HERRAMIENTA, BOT_ACCION, BOT_MENU, BOT_FABRICAR, BOT_DIARIO, BOT_ANTERIOR, BOT_SIGUIENTE, BOT_FILA_ANT, BOT_FILA_SIG, BOT_ACCIONES };
enum { BOT_RESTAURAR = BOT_ACCIONES - 1, BOT_ALTO, BOT_ANCHO, BOT_SALIR, BOT_FILAS };   /* filas de la pantalla: las acciones y cuatro mas */
#define BOT_MARGENES 8
static uint8_t bot_margen[2] = {3, 2};      /* negro arriba y abajo, y a los lados, de a 8 puntos de los 480 y 640 */
#define BOT_NUN 12
#define BOT_SOLO 5             /* y otros tantos con B apretado */
#define BOT_ABRIR_MS 1000
#define BOT_ESPERA_MS 5000
#define BOT_COMBO (WPAD_BUTTON_MINUS | WPAD_BUTTON_PLUS)
#define BOT_CRUZ (WPAD_BUTTON_UP | WPAD_BUTTON_DOWN | WPAD_BUTTON_LEFT | WPAD_BUTTON_RIGHT)

typedef struct { uint8_t solo[2 * BOT_SOLO], nun[BOT_NUN]; } BotMapa;

static const uint32_t bot_nun[BOT_NUN] = {
    WPAD_BUTTON_A, WPAD_BUTTON_B, WPAD_NUNCHUK_BUTTON_C, WPAD_NUNCHUK_BUTTON_Z, WPAD_BUTTON_MINUS, WPAD_BUTTON_PLUS,
    WPAD_BUTTON_1, WPAD_BUTTON_2, WPAD_BUTTON_UP, WPAD_BUTTON_DOWN, WPAD_BUTTON_LEFT, WPAD_BUTTON_RIGHT
};
static const uint32_t bot_solo[BOT_SOLO] = {WPAD_BUTTON_2, WPAD_BUTTON_1, WPAD_BUTTON_A, WPAD_BUTTON_MINUS, WPAD_BUTTON_PLUS};
static const BotMapa bot_fabrica = {
    {BOT_ACCION, BOT_HERRAMIENTA, BOT_MENU, BOT_ANTERIOR, BOT_SIGUIENTE, BOT_FABRICAR, BOT_DIARIO, BOT_MENU, BOT_FILA_ANT, BOT_FILA_SIG},
    {BOT_HERRAMIENTA, BOT_ACCION, BOT_MENU, BOT_FABRICAR, BOT_ANTERIOR, BOT_SIGUIENTE, BOT_NADA, BOT_NADA, BOT_FILA_ANT, BOT_FILA_SIG, BOT_DIARIO, BOT_DIARIO}
};
static const int bot_bits[BOT_ACCIONES] = {0, XB_X, XB_A, XB_B, XB_Y, XB_BACK, XB_LT, XB_RT, XB_LB, XB_RB};

static uint8_t *bot_tabla(BotMapa *m, bool nun, int *n) { *n = nun ? BOT_NUN : 2 * BOT_SOLO; return nun ? m->nun : m->solo; }
static bool bot_valida(const uint8_t *t, int n) {
    uint32_t seen = 0;
    for (int i = 0; i < n; i++) { if (t[i] >= BOT_ACCIONES) return false; seen |= 1u << t[i]; }
    return (seen | 1) == (1u << BOT_ACCIONES) - 1;
}

/* Que recibe el juego al apretar un boton. -1: no es de los que se configuran. */
static int bot_salida(const BotMapa *m, bool nun, uint32_t b, bool second) {
    if (!nun) {
        for (int i = 0; i < BOT_SOLO; i++) if (bot_solo[i] == b) return bot_bits[m->solo[i + (second ? BOT_SOLO : 0)]];
        return -1;
    }
    for (int i = 0; i < BOT_NUN; i++) if (bot_nun[i] == b) {
        int act = m->nun[i];
        if (second) switch (b) {                       /* dentro de un menu */
            case WPAD_BUTTON_A: return XB_A;
            case WPAD_NUNCHUK_BUTTON_C: return XB_B;
            case WPAD_BUTTON_UP: return XB_UP;
            case WPAD_BUTTON_DOWN: return XB_DOWN;
            case WPAD_BUTTON_LEFT: return XB_LEFT;
            case WPAD_BUTTON_RIGHT: return XB_RIGHT;
            case WPAD_BUTTON_B: return act == BOT_MENU ? XB_B : XB_X;   /* el que abre el menu tambien lo cierra */
        }
        return bot_bits[act];
    }
    return -1;
}

/* Le da el boton a la accion. La que lo tenia, si se queda sin ninguno, recibe el que la otra deja. */
static bool bot_asignar(uint8_t *t, int n, int action, int slot) {
    if (action <= BOT_NADA || action >= BOT_ACCIONES || slot < 0 || slot >= n || t[slot] == action) return false;
    int other = t[slot], left = -1;
    for (int i = 0; i < n; i++) if (t[i] == action) { if (left < 0) left = i; t[i] = BOT_NADA; }
    t[slot] = (uint8_t)action;
    bool has = other == BOT_NADA;
    for (int i = 0; i < n; i++) if (t[i] == other) has = true;
    if (!has && left >= 0) t[left] = (uint8_t)other;
    return true;
}

/* ---- La pantalla ---- */
enum { BOT_AVISO_NO, BOT_AVISO_LISTO, BOT_AVISO_CAMBIO, BOT_AVISO_FIJO, BOT_AVISO_TARDE, BOT_AVISO_SEGURO, BOT_AVISO_FABRICA, BOT_AVISO_MARGEN };
typedef struct {
    bool open, capture, combo, sure, nun;
    int row, notice, dir;
    uint32_t before, mute;         /* mute: apretados al cerrar, el juego no los ve hasta que se suelten */
    uint32_t since, repeat;        /* milisegundos */
    BotMapa was;                   /* como estaba al abrir: solo se escribe la tarjeta si cambio */
} BotPantalla;

static void bot_cerrar(BotPantalla *s, uint32_t held) { s->open = s->capture = s->combo = s->sure = false; s->mute = held; }

/* Un paso por cuadro, con los botones fisicos. `scheme`: 0 Wiimote solo, 1 Nunchuk, otro no se configura.
 * `stick` es la palanca hacia arriba o abajo. Devuelve lo que puede ver el juego. */
static uint32_t bot_paso(BotPantalla *s, BotMapa *map, int scheme, uint32_t held, float stick, uint32_t now) {
    uint32_t pressed = held & ~s->before;
    s->before = held;
    if (!s->open) {
        s->mute &= held;
        if (scheme > 1 || (held & BOT_COMBO) != BOT_COMBO) { s->combo = false; return held & ~s->mute; }
        if (!s->combo) { s->combo = true; s->since = now; }
        s->mute |= BOT_COMBO;                          /* juntos no cambian de objeto */
        if (now - s->since < BOT_ABRIR_MS) return held & ~s->mute;
        s->open = true; s->combo = s->capture = s->sure = false; s->row = 0; s->notice = BOT_AVISO_NO; s->dir = 0;
        s->nun = scheme == 1; s->was = *map;
        return 0;
    }
    if (scheme > 1) { bot_cerrar(s, held); return 0; }
    bool nun = scheme == 1;
    if (nun != s->nun) { s->nun = nun; s->capture = s->sure = false; s->notice = BOT_AVISO_NO; s->dir = 0; return 0; }
    int n; uint8_t *t = bot_tabla(map, nun, &n);

    if (s->capture) {
        if (now - s->since >= BOT_ESPERA_MS) { s->capture = false; s->notice = BOT_AVISO_TARDE; return 0; }
        if (pressed & (WPAD_BUTTON_HOME | (nun ? 0 : BOT_CRUZ))) s->notice = BOT_AVISO_FIJO;
        const uint32_t *b = nun ? bot_nun : bot_solo;
        for (int i = 0; i < (nun ? BOT_NUN : BOT_SOLO); i++) if (pressed & b[i]) {
            int slot = !nun && (held & WPAD_BUTTON_B) ? i + BOT_SOLO : i;
            s->notice = bot_asignar(t, n, s->row + 1, slot) ? BOT_AVISO_CAMBIO : BOT_AVISO_LISTO;
            s->capture = false; s->dir = 0;
            break;
        }
        return 0;
    }

    /* Acostado, la cruz esta girada. */
    uint32_t up = nun ? WPAD_BUTTON_UP : WPAD_BUTTON_RIGHT, down = nun ? WPAD_BUTTON_DOWN : WPAD_BUTTON_LEFT;
    int dir = held & up || stick > .5f ? -1 : held & down || stick < -.5f ? 1 : 0;
    /* Lo que ya estaba apretado al volver de elegir un boton no mueve hasta soltarlo. */
    bool move = dir && (dir != s->dir ? (stick > .5f || stick < -.5f || pressed & (up | down)) : (int32_t)(now - s->repeat) >= 0);
    if (move) {
        s->repeat = now + (dir == s->dir ? 130 : 400);
        s->row = (s->row + dir + BOT_FILAS) % BOT_FILAS; s->sure = false; s->notice = BOT_AVISO_NO;
        s->dir = dir;
    } else if (!dir) s->dir = 0;

    uint32_t accept = nun ? WPAD_BUTTON_A : WPAD_BUTTON_2, back = nun ? WPAD_BUTTON_B | WPAD_NUNCHUK_BUTTON_C : WPAD_BUTTON_1 | WPAD_BUTTON_A;
    if (pressed & back) {
        if (s->sure) { s->sure = false; s->notice = BOT_AVISO_NO; }
        else bot_cerrar(s, held);
    } else if (pressed & accept) {
        if (s->row == BOT_SALIR) bot_cerrar(s, held);
        else if (s->row == BOT_ALTO || s->row == BOT_ANCHO) { uint8_t *m = &bot_margen[s->row - BOT_ALTO]; *m = (*m + 1) % BOT_MARGENES; s->notice = BOT_AVISO_MARGEN; }
        else if (s->row != BOT_RESTAURAR) { s->capture = true; s->since = now; s->notice = BOT_AVISO_NO; }
        else if (!s->sure) { s->sure = true; s->notice = BOT_AVISO_SEGURO; }
        else { memcpy(t, nun ? bot_fabrica.nun : bot_fabrica.solo, n); s->sure = false; s->notice = BOT_AVISO_FABRICA; }
    }
    return 0;
}

/* ---- Archivo: 96 bytes, con suma de control. Si algo no cierra valen los de fabrica. ---- */
typedef struct { char mark[4]; BotMapa player[4]; uint8_t sum[4]; } BotArchivo;
_Static_assert(sizeof(BotArchivo) == 96, "el archivo cambio de tamano");
static void bot_suma(const BotArchivo *f, uint8_t *out) {
    uint32_t h = 2166136261u; const uint8_t *p = (const uint8_t *)f;
    for (size_t i = 0; i < offsetof(BotArchivo, sum); i++) h = (h ^ p[i]) * 16777619u;
    for (int i = 0; i < 4; i++) out[i] = (uint8_t)(h >> 8 * i);
}
static void bot_armar(BotArchivo *f, const BotMapa *maps) { memcpy(f->mark, "BOT1", 4); memcpy(f->player, maps, sizeof f->player); bot_suma(f, f->sum); }
static void bot_leer(BotMapa *maps, const BotArchivo *f, size_t bytes) {
    uint8_t sum[4]; for (int p = 0; p < 4; p++) maps[p] = bot_fabrica;
    if (bytes != sizeof *f || memcmp(f->mark, "BOT1", 4)) return;
    bot_suma(f, sum); if (memcmp(sum, f->sum, 4)) return;
    for (int p = 0; p < 4; p++) {
        if (bot_valida(f->player[p].solo, 2 * BOT_SOLO)) memcpy(maps[p].solo, f->player[p].solo, 2 * BOT_SOLO);
        if (bot_valida(f->player[p].nun, BOT_NUN)) memcpy(maps[p].nun, f->player[p].nun, BOT_NUN);
    }
}

/* ---- Textos: 36 letras por renglon ---- */
static const char *const bot_nombre[BOT_FILAS] = {
    "Usar herramienta", "Acción / aceptar", "Menú / volver", "Fabricar", "Diario", "Objeto anterior", "Objeto siguiente",
    "Fila anterior", "Fila siguiente", "Volver a los de fábrica", "Margen arriba y abajo", "Margen a los lados", "Guardar y salir"
};
static const char *const bot_nombre_nun[BOT_NUN] = {"A", "B", "C", "Z", "-", "+", "1", "2", "Cruz ↑", "Cruz ↓", "Cruz ←", "Cruz →"};
static const char *const bot_nombre_solo[2 * BOT_SOLO] = {"2", "1", "A", "-", "+", "B con 2", "B con 1", "B con A", "B con -", "B con +"};
static const char *const bot_aviso[] = {
    "", "Ese ya era su botón.", "Listo, cambiado.", "Ese botón es fijo. Probá con otro.", "No cambié nada.",
    "¿Seguro? Aceptá de nuevo.", "Volvieron los de fábrica.", "Que se vea el borde celeste."
};
static void bot_valor(const BotMapa *m, bool nun, int action, char *out, size_t room) {
    const uint8_t *t = nun ? m->nun : m->solo; int n = nun ? BOT_NUN : 2 * BOT_SOLO; out[0] = 0;
    for (int i = 0; i < n; i++) if (t[i] == action) {
        const char *name = nun ? bot_nombre_nun[i] : bot_nombre_solo[i];
        if (strlen(out) + strlen(name) + 3 > room) return;
        if (out[0]) strcat(out, ", ");
        strcat(out, name);
    }
}
