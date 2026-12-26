/* Ver svwii_wiimote.h. SPDX-License-Identifier: GPL-2.0-only
 *
 * Las respuestas del mando llegan por interrupcion y solo se anotan. WPAD_ScanPads, una vez por cuadro,
 * manda lo que sigue y traduce el ultimo informe. Nada espera: un mando tarda unos 15 cuadros en quedar listo. */
#include "svwii_wiimote.h"
#include <bte/bte.h>
#include <ogc/conf.h>
#include <ogc/lwp_watchdog.h>
#include <math.h>
#include <string.h>

#define MANDOS 4
#define REINTENTO 200               /* ms sin respuesta antes de repetir un pedido */
#define INTENTOS 5
#define BARRA 69                    /* la barra esta arriba o abajo del televisor: apuntando al medio se la ve corrida */
enum { PRENDER_IR = 0x13, PRENDER_IR2 = 0x1a, LUCES = 0x11, FORMATO = 0x12, ESTADO = 0x15, VIBRAR = 0x10, ESCRIBIR = 0x16, LEER = 0x17 };

/* Preparacion de un mando: cada paso manda un pedido y espera que el mando conteste. */
typedef struct { u8 informe, largo; u8 datos[21]; } Paso;
#define REG(d, n, ...) {ESCRIBIR, 21, {4, (d) >> 16 & 255, (d) >> 8 & 255, (d) & 255, n, __VA_ARGS__}}
static const Paso pasos[] = {
    {LUCES, 1, {0}},                                            /* las luces se completan al mandar */
    {PRENDER_IR, 1, {4}}, {PRENDER_IR2, 1, {4}}, REG(0xb00030, 1, 1),
    REG(0xb00000, 9, 0x02, 0, 0, 0x71, 0x01, 0, 0xaa, 0, 0x64), REG(0xb0001a, 2, 0x63, 0x03),   /* sensibilidad 3 */
    REG(0xb00033, 1, 1), REG(0xb00030, 1, 8),                   /* 1: cuatro puntos en 10 bytes */
    {ESTADO, 1, {0}},
    REG(0xa400f0, 1, 0x55), REG(0xa400fb, 1, 0), {LEER, 6, {4, 0xa4, 0, 0xfa, 0, 6}},
    {FORMATO, 2, {4, 0x37}}                                     /* botones, acelerometro, puntos y accesorio */
};
enum { P_ESTADO = 8, P_ACCESORIO = 9, P_QUIEN = 11, P_FORMATO = 12, P_LISTO = 13 };

typedef struct {
    struct bte_pcb *pcb;
    bool conectado;                                 /* lo de este bloque lo escribe la interrupcion */
    volatile bool cambio;                           /* llego un estado que nadie pidio: cambio el accesorio */
    volatile u8 contesto, error;                    /* informe contestado; 0 si ninguno */
    volatile u8 estado;
    u8 leido[16];
    u8 crudo[21]; volatile bool hay;
    u8 paso, intentos; bool mandado, listo, vibra, vibra_pedido, era_accesorio;
    u64 cuando;
    bool centrado; float cx, cy, rx, ry;            /* palanca del Nunchuk */
    float sx, sy; bool hubo;                        /* de un punto de la barra al otro, ya enderezado */
    float px, py; u8 perdido;
    u32 ancho, alto;
    WPADData d;
} Mando;

static Mando mandos[MANDOS];
static struct { struct bte_pcb *pcb; struct bd_addr dir; } conocidos[CONF_PAD_MAX_REGISTERED];
static struct linkkey_info claves[16];
static int cuantos;
static volatile int etapa;                          /* del Bluetooth: ver bluetooth() */
static volatile bool etapa_lista;
static bool iniciado, registrado;
static int motor = 1, barra_arriba = 1;

static Mando *de(struct bte_pcb *pcb) { for (int i = 0; i < MANDOS; i++) if (mandos[i].pcb == pcb) return &mandos[i]; return NULL; }
static bool vencio(u64 desde, u32 ms) { return ticks_to_millisecs(gettime() - desde) >= ms; }

/* ---- llamadas del Bluetooth, con las interrupciones cortadas ---- */
static s32 recibir(void *arg, void *datos, u16 n) {
    Mando *m = de(arg); const u8 *b = datos;
    if (!m || !n) return ERR_OK;
    if (b[0] == 0x20 && n >= 7) {
        m->estado = b[3];
        if (m->mandado && m->paso == P_ESTADO) { m->contesto = ESTADO; m->error = 0; } else m->cambio = true;
    } else if (b[0] == 0x21 && n >= 22) {
        if (m->mandado && m->paso == P_QUIEN && b[4] == 0 && b[5] == 0xfa) { memcpy(m->leido, b + 6, 16); m->error = b[3] & 15; m->contesto = LEER; }
    } else if (b[0] == 0x22 && n >= 5) {
        if (b[3] != LEER && b[3] != ESTADO) { m->error = b[4]; m->contesto = b[3]; }
    } else if (b[0] == 0x37 && n >= 22) {
        memcpy(m->crudo, b + 1, 21); m->hay = true;
    }
    return ERR_OK;
}
static s32 al_conectar(void *arg, struct bte_pcb *pcb, u8 err) {
    (void)arg;
    if (err != ERR_OK || de(pcb)) return ERR_OK;
    for (int i = 0; i < MANDOS; i++) if (!mandos[i].pcb) {
        Mando *m = &mandos[i]; u32 w = m->ancho, h = m->alto;
        memset(m, 0, sizeof *m); m->ancho = w; m->alto = h; m->pcb = pcb; m->conectado = true;
        return ERR_OK;
    }
    bte_disconnect(pcb);                            /* ya hay cuatro */
    return ERR_OK;
}
static s32 al_desconectar(void *arg, struct bte_pcb *pcb, u8 err) {
    (void)arg; (void)err; Mando *m = de(pcb);
    if (m) { m->pcb = NULL; m->conectado = m->listo = false; }
    return ERR_OK;
}
static s32 al_terminar(s32 r, void *u) { (void)u; if (r < 0) SYS_Report("mando: el Bluetooth contesto %d\n", (int)r); etapa_lista = true; return ERR_OK; }

/* La barra sensora tiene un interruptor en el chip principal (wiibrew.org/wiki/Hardware/Hollywood_GPIOs). */
static void barra(bool si) {
    volatile u32 *sale = (volatile u32 *)0xcd8000c0, *sentido = (volatile u32 *)0xcd8000c4; const u32 luz = 0x100;
    u32 l = IRQ_Disable(); *sentido |= luz; *sale = si ? *sale | luz : *sale & ~luz; IRQ_Restore(l);
}
/* ---- arranque del Bluetooth: un paso por vez ---- */
static void anotar_conocidos(void) {
    static conf_pads guardados;
    if (CONF_Init() < 0 || CONF_GetPadDevices(&guardados) < 0) { SYS_Report("mando: no pude leer los Wiimotes de la consola\n"); return; }
    motor = CONF_GetPadMotorMode() != 0; barra_arriba = CONF_GetSensorBarPosition() != 0;
    cuantos = guardados.num_registered > CONF_PAD_MAX_REGISTERED ? CONF_PAD_MAX_REGISTERED : guardados.num_registered;
    for (int i = 0; i < cuantos; i++) {
        for (int k = 0; k < 6; k++) conocidos[i].dir.addr[k] = guardados.registered[i].bdaddr[5 - k];   /* la consola la guarda al reves */
        struct bte_pcb *p = conocidos[i].pcb = bte_new();
        if (!p) continue;
        bte_arg(p, p); bte_received(p, recibir); bte_disconnected(p, al_desconectar);
        bte_registerdeviceasync(p, &conocidos[i].dir, al_conectar);
    }
}
static void bluetooth(void) {
    if (!etapa_lista || etapa > 3) return;
    etapa_lista = false;
    switch (etapa++) {
        case 0: BTE_InitCore(al_terminar); break;
        case 1: BTE_ReadStoredLinkKey(claves, 16, al_terminar); break;       /* con que se reconocen los mandos */
        case 2: anotar_conocidos(); registrado = true; BTE_InitSub(al_terminar); break;   /* recien ahora pueden llamar */
        case 3: SYS_Report("mando: Bluetooth listo, %d conocidos\n", cuantos); break;
    }
}
static s32 al_salir(s32 final) { if (!final) WPAD_Shutdown(); return 1; }
static sys_resetinfo salida = {{NULL, NULL}, al_salir, 127};

s32 WPAD_Init(void) {
    if (iniciado) return WPAD_ERR_NONE;
    iniciado = true; etapa = 0; etapa_lista = true; registrado = false;
    for (int i = 0; i < MANDOS; i++) { memset(&mandos[i], 0, sizeof mandos[i]); mandos[i].ancho = 640; mandos[i].alto = 480; }
    barra(true); BTE_Init();
    static bool anotada; if (!anotada) { SYS_RegisterResetFunc(&salida); anotada = true; }
    bluetooth();
    return WPAD_ERR_NONE;
}
void WPAD_Shutdown(void) {
    if (!iniciado) return;
    iniciado = false;
    for (int i = 0; i < MANDOS; i++) if (mandos[i].pcb) bte_disconnect(mandos[i].pcb);
    u64 t = gettime();
    for (;;) {
        bool queda = false; for (int i = 0; i < MANDOS; i++) queda |= mandos[i].pcb != NULL;
        if (!queda || vencio(t, 1000)) break;
        LWP_YieldThread();
    }
    BTE_Shutdown(); barra(false);
}

/* ---- conversacion con un mando ---- */
static void mandar(Mando *m, u8 informe, const u8 *datos, int n) {
    u8 b[22] = {informe}; memcpy(b + 1, datos, n);
    b[1] = (b[1] & ~1) | m->vibra;                  /* en todos los informes este bit es el motor */
    u32 l = IRQ_Disable(); if (m->pcb) bte_senddata(m->pcb, b, n + 1); IRQ_Restore(l);
}
static void ir_a(Mando *m, int paso) { m->paso = paso; m->mandado = false; m->intentos = 0; m->contesto = 0; }

static void contestado(Mando *m) {
    int p = m->paso;
    if (p == P_ESTADO) {
        m->era_accesorio = m->estado & 2;
        if (!m->era_accesorio) { m->d.exp.type = WPAD_EXP_NONE; ir_a(m, P_FORMATO); return; }
    }
    if (p >= P_ACCESORIO && p <= P_QUIEN) {
        if (m->error) {                             /* recien enchufado puede fallar el contacto */
            if (++m->intentos > INTENTOS) { m->d.exp.type = WPAD_EXP_NONE; ir_a(m, P_FORMATO); }
            else { int k = m->intentos; ir_a(m, P_ACCESORIO); m->intentos = k; }
            return;
        }
        if (p == P_QUIEN) {
            static const u8 nunchuk[4] = {0xa4, 0x20, 0, 0};
            m->d.exp.type = memcmp(m->leido + 2, nunchuk, 4) ? WPAD_EXP_NONE : WPAD_EXP_NUNCHUK;
            m->centrado = false;
        }
    }
    if (p == P_FORMATO) { m->listo = true; m->hay = false; }
    int k = p >= P_ACCESORIO && p < P_QUIEN ? m->intentos : 0;
    ir_a(m, p + 1); m->intentos = k;
}
static void conversar(Mando *m, int cual) {
    if (m->paso == P_LISTO) {
        if (m->cambio) { m->cambio = false; ir_a(m, m->estado & 8 ? P_ESTADO : 1); }   /* sin camara, prepararla de nuevo */
        else {
            if (m->vibra != m->vibra_pedido) { m->vibra = m->vibra_pedido; mandar(m, VIBRAR, (u8[]){0}, 1); }
            return;
        }
    }
    const Paso *p = &pasos[m->paso];
    if (m->mandado) {
        if (m->contesto == p->informe) { contestado(m); if (m->paso == P_LISTO) return; p = &pasos[m->paso]; }
        else if (!vencio(m->cuando, REINTENTO)) return;
        else if (++m->intentos > INTENTOS) { if (m->paso == P_FORMATO || m->paso == P_ESTADO) ir_a(m, 0); else { ir_a(m, m->paso < P_ESTADO ? m->paso + 1 : P_FORMATO); } p = &pasos[m->paso]; }
    }
    u8 b[21]; memcpy(b, p->datos, sizeof b);
    if (p->informe == LUCES) b[0] = 0x10 << cual;
    if (p->informe != LEER && p->informe != ESTADO) b[0] |= 2;     /* que avise que lo recibio */
    if (p->informe == ESTADO) m->cambio = false;
    m->contesto = 0; m->mandado = true; m->cuando = gettime();
    mandar(m, p->informe, b, p->largo);
}

/* ---- traduccion de un informe ---- */
static void palanca(Mando *m, const u8 *e) {
    if (!m->centrado) {                             /* al enchufarlo se toma como centro donde este, si es razonable */
        m->cx = e[0] > 96 && e[0] < 160 ? e[0] : 128; m->cy = e[1] > 96 && e[1] < 160 ? e[1] : 128;
        m->rx = m->ry = 80; m->centrado = true;
    }
    float x = e[0] - m->cx, y = e[1] - m->cy;
    if (fabsf(x) > m->rx) m->rx = fabsf(x);         /* cada palanca llega hasta donde llega: se aprende con el uso */
    if (fabsf(y) > m->ry) m->ry = fabsf(y);
    x /= m->rx; y /= m->ry;
    float g = atan2f(x, y) * (180 / (float)M_PI), l = sqrtf(x * x + y * y);
    m->d.exp.nunchuk.js.ang = g < 0 ? g + 360 : g; m->d.exp.nunchuk.js.mag = l > 1 ? 1 : l;
}
/* La camara ve las dos luces de la barra; el puntero sale del punto medio. El giro del mando se corrige con la
 * inclinacion que mide el acelerometro. Si se ve una sola luz, la otra se supone donde estaba respecto de ella. */
static void puntero(Mando *m, const u8 *b) {
    const u8 *q = b + 5; float x[4], y[4]; int n = 0;
    float ax = b[2] - 128, az = b[4] - 128, l = sqrtf(ax * ax + az * az), s = 0, c = 1;
    if (l > 8) { s = ax / l; c = az / l; }
    for (int i = 0; i < 4; i++) {
        const u8 *t = q + i / 2 * 5; int k = i & 1 ? 3 : 0, alto = i & 1 ? t[2] & 15 : t[2] >> 4;
        int px = t[k] | (alto & 3) << 8, py = t[k + 1] | (alto >> 2) << 8;
        if (py >= 768) continue;                    /* lugar vacio */
        float dx = 511.5f - px, dy = py - 383.5f;   /* visto desde la pantalla, con el centro en cero */
        x[n] = dx * c - dy * s; y[n] = dx * s + dy * c; n++;
    }
    float mx, my;
    if (n >= 2) {
        int i = 0, j = 1; float mejor = 1e9f;       /* con reflejos de mas, el par mas horizontal y separado */
        for (int u = 0; u < n; u++) for (int v = u + 1; v < n; v++) {
            float w = fabsf(y[u] - y[v]) * 4 - fabsf(x[u] - x[v]);
            if (w < mejor) { mejor = w; i = u; j = v; }
        }
        if (x[i] > x[j]) { int k = i; i = j; j = k; }
        m->sx = x[j] - x[i]; m->sy = y[j] - y[i]; m->hubo = true;
        mx = (x[i] + x[j]) / 2; my = (y[i] + y[j]) / 2;
    } else if (n == 1 && m->hubo) {
        float ix = x[0] + m->sx / 2, iy = y[0] + m->sy / 2, dx = x[0] - m->sx / 2, dy = y[0] - m->sy / 2;
        bool izq = hypotf(ix - m->px, iy - m->py) < hypotf(dx - m->px, dy - m->py);
        mx = izq ? ix : dx; my = izq ? iy : dy;
    } else {
        if (++m->perdido > 5) { m->perdido = 5; m->d.ir.valid = 0; m->hubo = false; }
        return;
    }
    m->perdido = 0;
    if (!m->d.ir.valid) { m->px = mx; m->py = my; }
    float d = hypotf(mx - m->px, my - m->py), k = d > 24 ? 1 : .35f + d * .027f;    /* quieto, suaviza el temblor */
    m->px += (mx - m->px) * k; m->py += (my - m->py) * k;
    m->d.ir.valid = 1;
}
static void traducir(Mando *m) {
    u8 b[21]; u32 l = IRQ_Disable(); bool hay = m->hay; memcpy(b, m->crudo, sizeof b); m->hay = false; IRQ_Restore(l);
    u32 antes = m->d.btns_h;
    if (hay) {
        u32 h = (b[0] & 0x1f) | (b[1] & 1 ? WPAD_BUTTON_2 : 0) | (b[1] & 2 ? WPAD_BUTTON_1 : 0) | (b[1] & 4 ? WPAD_BUTTON_B : 0)
              | (b[1] & 8 ? WPAD_BUTTON_A : 0) | (b[1] & 16 ? WPAD_BUTTON_MINUS : 0) | (b[1] & 128 ? WPAD_BUTTON_HOME : 0);
        if (m->d.exp.type == WPAD_EXP_NUNCHUK) {
            const u8 *e = b + 15;
            if (e[0] != 0xff || e[1] != 0xff) {     /* todo en 255: el accesorio no contesto */
                palanca(m, e);
                h |= (e[5] & 1 ? 0 : WPAD_NUNCHUK_BUTTON_Z) | (e[5] & 2 ? 0 : WPAD_NUNCHUK_BUTTON_C);
            } else h |= antes & (WPAD_NUNCHUK_BUTTON_Z | WPAD_NUNCHUK_BUTTON_C);
        }
        m->d.btns_h = h; puntero(m, b);
    }
    if (m->d.exp.type != WPAD_EXP_NUNCHUK) { m->d.btns_h &= ~(WPAD_NUNCHUK_BUTTON_Z | WPAD_NUNCHUK_BUTTON_C); m->d.exp.nunchuk.js = (SvPalanca){0, 0}; }
    m->d.btns_d = m->d.btns_h & ~antes; m->d.btns_u = antes & ~m->d.btns_h;
    /* Se usa la parte central de lo que ve la camara, para llegar a los bordes sin perder las luces. */
    m->d.ir.x = (m->px / 640 + .5f) * m->ancho; m->d.ir.y = ((m->py + (barra_arriba ? -BARRA : BARRA)) / 480 + .5f) * m->alto;
}
s32 WPAD_ScanPads(void) {
    if (!iniciado) return 0;
    bluetooth();
    int n = 0;
    for (int i = 0; i < MANDOS; i++) {
        Mando *m = &mandos[i];
        if (!m->pcb) { memset(&m->d, 0, sizeof m->d); continue; }
        conversar(m, i);
        if (m->listo) { traducir(m); n++; }
    }
    return n;
}

s32 WPAD_Probe(s32 i, u32 *t) {
    if (t) *t = WPAD_EXP_NONE;
    if (i < 0 || i >= MANDOS || !mandos[i].pcb) return WPAD_ERR_NO_CONTROLLER;
    if (!mandos[i].listo) return WPAD_ERR_NOT_READY;
    if (t) *t = mandos[i].d.exp.type;
    return WPAD_ERR_NONE;
}
s32 WPAD_SetVRes(s32 c, u32 w, u32 h) { for (int i = 0; i < MANDOS; i++) if (c == i || c == WPAD_CHAN_ALL) { mandos[i].ancho = w; mandos[i].alto = h; } return 0; }
s32 WPAD_Rumble(s32 i, int si) { if (i < 0 || i >= MANDOS || !mandos[i].pcb) return WPAD_ERR_NO_CONTROLLER; mandos[i].vibra_pedido = si && motor; return 0; }
u32 WPAD_ButtonsDown(int i) { return i < 0 || i >= MANDOS ? 0 : mandos[i].d.btns_d; }
WPADData *WPAD_Data(int i) { return &mandos[i < 0 || i >= MANDOS ? 0 : i].d; }
