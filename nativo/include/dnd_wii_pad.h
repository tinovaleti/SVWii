/* Mandos de Wii para la capa XNA. Cada Wiimote se lee por separado y elige solo su
 * esquema segun lo que tenga conectado: acostado (Wiimote solo), Nunchuk o Classic.
 * La salida usa los bits de Microsoft.Xna.Framework.Input.Buttons.
 *
 * Cada boton toma su significado al apretarlo y lo conserva hasta soltarlo. Por eso
 * conectar el Nunchuk, o apretar B, con un boton apretado no dispara otra accion. */
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

enum {
    XB_UP = 1, XB_DOWN = 2, XB_LEFT = 4, XB_RIGHT = 8, XB_START = 16, XB_BACK = 32, XB_LB = 256, XB_RB = 512,
    XB_BIG = 2048, XB_A = 4096, XB_B = 8192, XB_X = 16384, XB_Y = 32768, XB_RT = 4194304, XB_LT = 8388608
};
enum { PAD_SOLO, PAD_NUNCHUK, PAD_CLASSIC, PAD_SCHEMES };
#define PAD_SETTLE 10          /* cuadros seguidos con el mismo accesorio antes de cambiar */
#define PAD_DEAD 0.15f         /* centro de la palanca que se ignora */
#define PAD_POINTER_STEP 4.0f  /* temblor del puntero que se ignora, en pixeles del juego */

typedef struct {
    bool on;                   /* ya se leyo este mando */
    int scheme, wanted, wait;
    uint32_t held;             /* botones fisicos del cuadro anterior */
    int as[32];                /* que hace cada boton apretado */
    float px, py;              /* ultima posicion informada del puntero */
    bool aimed;
} PadState;

#include "dnd_wii_botones.h"
typedef struct { uint32_t button; int act; } PadMap;

/* Lo que no se configura. Wiimote solo: acostado, con la cruz a la izquierda; B es un segundo juego de funciones.
 * El resto de los botones sale de BotMapa. */
static const PadMap pad_solo[] = {
    {WPAD_BUTTON_RIGHT, XB_UP}, {WPAD_BUTTON_LEFT, XB_DOWN}, {WPAD_BUTTON_UP, XB_LEFT}, {WPAD_BUTTON_DOWN, XB_RIGHT},
    {WPAD_BUTTON_HOME, XB_START}, {0, 0}
};
static const PadMap pad_nunchuk[] = {{WPAD_BUTTON_HOME, XB_START}, {0, 0}};
/* En el Classic manda la posicion fisica: el boton de abajo es A, como en un mando de Xbox. */
static const PadMap pad_classic[] = {
    {WPAD_CLASSIC_BUTTON_B, XB_A}, {WPAD_CLASSIC_BUTTON_A, XB_B}, {WPAD_CLASSIC_BUTTON_Y, XB_X}, {WPAD_CLASSIC_BUTTON_X, XB_Y},
    {WPAD_CLASSIC_BUTTON_PLUS, XB_START}, {WPAD_CLASSIC_BUTTON_MINUS, XB_BACK}, {WPAD_CLASSIC_BUTTON_HOME, XB_BIG},
    {WPAD_CLASSIC_BUTTON_FULL_L, XB_LB}, {WPAD_CLASSIC_BUTTON_FULL_R, XB_RB}, {WPAD_CLASSIC_BUTTON_ZL, XB_LT}, {WPAD_CLASSIC_BUTTON_ZR, XB_RT},
    {WPAD_CLASSIC_BUTTON_UP, XB_UP}, {WPAD_CLASSIC_BUTTON_DOWN, XB_DOWN}, {WPAD_CLASSIC_BUTTON_LEFT, XB_LEFT}, {WPAD_CLASSIC_BUTTON_RIGHT, XB_RIGHT},
    {0, 0}
};
static const PadMap *const pad_maps[PAD_SCHEMES] = {pad_solo, pad_nunchuk, pad_classic};

/* Un paso por cuadro. `attached` es el esquema que pide el accesorio conectado ahora. */
static int pad_step(PadState *s, const BotMapa *map, int attached, uint32_t held, bool menu) {
    if (!s->on) { memset(s, 0, sizeof *s); s->on = true; s->scheme = s->wanted = attached; }
    if (attached != s->wanted) { s->wanted = attached; s->wait = 0; }
    if (s->wanted != s->scheme && ++s->wait >= PAD_SETTLE) { s->scheme = s->wanted; s->aimed = false; }

    bool second = s->scheme == PAD_SOLO ? (held & WPAD_BUTTON_B) != 0 : s->scheme == PAD_NUNCHUK && menu;
    int bits = 0;
    for (int i = 0; i < 32; i++) {
        uint32_t b = 1u << i;
        if (!(held & b)) { s->as[i] = 0; continue; }
        if (!(s->held & b)) {
            int act = s->scheme == PAD_CLASSIC ? -1 : bot_salida(map, s->scheme == PAD_NUNCHUK, b, second);
            if (act < 0) for (const PadMap *m = pad_maps[s->scheme]; m->button; m++) if (m->button == b) act = m->act;
            s->as[i] = act < 0 ? 0 : act;
        }
        bits |= s->as[i];
    }
    s->held = held;
    return bits;
}

/* Angulo en grados desde arriba, como lo da wiiuse. */
static void pad_stick(float ang, float mag, float *x, float *y) {
    if (!(mag > PAD_DEAD)) return;     /* tambien descarta NaN */
    if (mag > 1) mag = 1;
    ang *= 3.14159265f / 180;
    *x = sinf(ang) * mag; *y = cosf(ang) * mag;
}

/* Apuntando a un menu, A es el clic izquierdo donde se apunta y B el derecho. Lo decide el momento de apretar,
 * y vale hasta soltar. Lo que se lleva el raton no llega como boton de mando. */
typedef struct { bool pointing; uint32_t before, mouse; } PadClick;
static uint32_t pad_click(PadClick *c, bool menu, uint32_t held) {
    uint32_t pressed = held & ~c->before & (WPAD_BUTTON_A | WPAD_BUTTON_B);
    c->before = held;
    if (menu && c->pointing) c->mouse |= pressed;
    c->mouse &= held;
    return held & ~c->mouse;
}

/* El puntero avisa solo cuando se mueve; quieto, deja que el juego acomode el cursor. */
static bool pad_aim(PadState *s, bool valid, float x, float y) {
    if (!valid || s->scheme == PAD_CLASSIC) { s->aimed = false; return false; }
    if (s->aimed && fabsf(x - s->px) < PAD_POINTER_STEP && fabsf(y - s->py) < PAD_POINTER_STEP) return false;
    s->aimed = true; s->px = x; s->py = y;
    return true;
}

#ifdef GEKKO
static PadState pads[4];
static BotMapa bot_mapas[4];
static BotPantalla bot_pantallas[4];
#include "dnd_wii_botones_gx.h"
static PadClick click;
extern int dnd_xna_wants_pointer(void) __attribute__((weak));  /* lo contesta el juego: hay algo para clickear */
extern int dnd_xna_active_player(void) __attribute__((weak));  /* de que jugador son los datos cargados ahora */
extern int dnd_xna_rumbling(void) __attribute__((weak));
static bool in_menu[4], shake[4], shaking[4];
/* Con pantalla dividida, player_statics.c la llama al guardar los datos de cada jugador. */
void dnd_xna_note_menu(void) {
    int p = dnd_xna_active_player ? dnd_xna_active_player() : 0;
    if (p < 0 || p > 3) return;
    in_menu[p] = dnd_xna_wants_pointer && dnd_xna_wants_pointer();
    shake[p] = dnd_xna_rumbling && dnd_xna_rumbling();
}
/* Lee un Wiimote. Devuelve -1 si no esta. o: palanca izquierda, derecha y gatillos. */
static int pad_read(int p, float *o) {
    u32 type;
    PadState *s = &pads[p];
    s32 r = WPAD_Probe(p, &type);
    if (r != WPAD_ERR_NONE) {
        if (r == WPAD_ERR_NO_CONTROLLER || !s->on) { s->on = false; shaking[p] = false; bot_desconectado(p); return -1; }
        return pad_step(s, &bot_mapas[p], s->scheme, 0, false);  /* sigue conectado pero ocupado: sin botones */
    }
    WPADData *d = WPAD_Data(p);
    int attached = d->exp.type == WPAD_EXP_NUNCHUK ? PAD_NUNCHUK : d->exp.type == WPAD_EXP_CLASSIC ? PAD_CLASSIC : PAD_SOLO;
    float up = 0, side = 0;
    if (attached == PAD_NUNCHUK) pad_stick(d->exp.nunchuk.js.ang, d->exp.nunchuk.js.mag, &side, &up);
    uint32_t held = bot_mando(p, attached, d->btns_h, up);
    if (!p) { dnd_xna_note_menu(); held = pad_click(&click, in_menu[0], held); }
    /* Con la pantalla de botones abierta no vibra: en pausa el juego no llegaria a frenarlo. */
    bool want = shake[p] && !bot_abierta(p);
    if (want != shaking[p]) WPAD_Rumble(p, shaking[p] = want);
    int bits = pad_step(s, &bot_mapas[p], attached, held, in_menu[p]);
    if (bot_abierta(p)) return bits;      /* el juego no ve ni la palanca */
    if (s->scheme == attached) {
        if (attached == PAD_NUNCHUK) { o[0] = side; o[1] = up; }
        if (attached == PAD_CLASSIC) {
            pad_stick(d->exp.classic.ljs.ang, d->exp.classic.ljs.mag, &o[0], &o[1]);
            pad_stick(d->exp.classic.rjs.ang, d->exp.classic.rjs.mag, &o[2], &o[3]);
        }
    }
    if (!p && (bits & (XB_UP | XB_DOWN | XB_LEFT | XB_RIGHT) || fabsf(o[0]) > .24f || fabsf(o[1]) > .24f)) click.pointing = false;
    if (bits & XB_LT) o[4] = 1;
    if (bits & XB_RT) o[5] = 1;
    return bits;
}
/* Puntero del primer mando, en la resolucion del juego. */
static int pad_pointer(float *o, int w, int h) {
    u32 type;
    if (bot_abierta(0) || !pads[0].on || WPAD_Probe(0, &type) != WPAD_ERR_NONE) return 0;
    WPAD_SetVRes(0, w, h);
    WPADData *d = WPAD_Data(0);
    bool seen = pads[0].aimed, moved = pad_aim(&pads[0], d->ir.valid, d->ir.x, d->ir.y);
    if (moved && seen) click.pointing = true;   /* aparecer no alcanza: en Dolphin el puntero esta siempre a la vista */
    if (!pads[0].aimed) click.pointing = false;
    int buttons = (click.mouse & WPAD_BUTTON_A ? 2 : 0) | (click.mouse & WPAD_BUTTON_B ? 4 : 0);
    if (!d->ir.valid || !(moved || buttons)) return buttons;
    o[0] = d->ir.x; o[1] = d->ir.y;
    return buttons | 1;
}
#endif
