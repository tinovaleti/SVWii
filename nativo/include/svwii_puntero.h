/* El puntero del Wiimote: de lo que ve la camara y el acelerometro a un punto firme. Cuentas puras, para poder probarlas en cualquier maquina.
 * SPDX-License-Identifier: GPL-2.0-only */
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#ifndef SV_QUIETO
#define SV_QUIETO 1.5f          /* Hz que pasan con la mano quieta: menos es mas firme y mas lento */
#define SV_RAPIDO .06f          /* cuanto se suelta el filtro por cada punto por segundo de velocidad */
#define SV_JUEGO .6f            /* puntos de la camara que la mano puede moverse sin que el puntero cambie */
#endif
typedef struct {
    float ax, az, resto; bool pesado;               /* gravedad suavizada, y lo que le falta para el giro que marcan las luces */
    float ancho; bool hubo;                         /* distancia entre las dos luces */
    float x, y, vx, vy, crudo_x, crudo_y;           /* filtrado, velocidad y ultima lectura */
    float px, py; bool valido; float sin_ver;       /* lo que se muestra; segundos sin luces */
} SvPuntero;
static inline float sv_paso(float hz, float dt) { float r = 6.2831853f * hz * dt; return r / (r + 1); }
/* b: informe de 21 bytes (botones, acelerometro e infrarrojo). dt: segundos desde el anterior. */
static void sv_puntero(SvPuntero *p, const uint8_t *b, float dt) {
    const uint8_t *q = b + 5; float x[4], y[4]; int n = 0;
    if (dt < .002f) dt = .002f;
    if (dt > .1f) dt = .1f;
    /* El acelerometro salta de a unos dos grados: solo dice para que lado esta el mando. El giro fino sale de las luces. */
    float ax = b[2] - 128, az = b[4] - 128, k = p->pesado ? sv_paso(2, dt) : 1;
    p->ax += (ax - p->ax) * k; p->az += (az - p->az) * k; p->pesado = true;
    float l = hypotf(p->ax, p->az), giro = l > 8 ? atan2f(p->ax, p->az) : 0, s = sinf(giro), c = cosf(giro);
    for (int i = 0; i < 4; i++) {
        const uint8_t *t = q + i / 2 * 5; int j = i & 1 ? 3 : 0, alto = i & 1 ? t[2] & 15 : t[2] >> 4;
        int cx = t[j] | (alto & 3) << 8, cy = t[j + 1] | (alto >> 2) << 8;
        if (cy >= 768) continue;                    /* lugar vacio */
        float dx = 511.5f - cx, dy = cy - 383.5f;   /* visto desde la pantalla, con el centro en cero */
        x[n] = dx * c - dy * s; y[n] = dx * s + dy * c; n++;
    }
    float mx, my;
    if (n >= 2) {
        int i = 0, j = 1; float mejor = 1e9f;       /* con reflejos de mas, el par mas horizontal y separado */
        for (int u = 0; u < n; u++) for (int v = u + 1; v < n; v++) {
            float w = fabsf(y[u] - y[v]) * 4 - fabsf(x[u] - x[v]);
            if (w < mejor) { mejor = w; i = u; j = v; }
        }
        if (x[i] > x[j]) { int h = i; i = j; j = h; }
        p->resto = -atan2f(y[j] - y[i], x[j] - x[i]); p->ancho = hypotf(x[j] - x[i], y[j] - y[i]); p->hubo = true;
        float cs = cosf(p->resto), sn = sinf(p->resto), hx = (x[i] + x[j]) / 2, hy = (y[i] + y[j]) / 2;
        mx = hx * cs - hy * sn; my = hx * sn + hy * cs;
    } else if (n == 1 && p->hubo) {                 /* una sola luz: la otra se supone donde estaba respecto de ella */
        float cs = cosf(p->resto), sn = sinf(p->resto), hx = x[0] * cs - y[0] * sn, hy = x[0] * sn + y[0] * cs, w = p->ancho / 2;
        mx = fabsf(hx + w - p->crudo_x) < fabsf(hx - w - p->crudo_x) ? hx + w : hx - w; my = hy;
    } else {
        if ((p->sin_ver += dt) > .08f) p->valido = p->hubo = false;
        return;
    }
    p->sin_ver = 0;
    if (!p->valido) { p->x = p->px = p->crudo_x = mx; p->y = p->py = p->crudo_y = my; p->vx = p->vy = 0; p->valido = true; return; }
    /* Con la mano quieta filtra mucho; al apuntar rapido casi nada, para no quedarse atras. */
    float kv = sv_paso(2, dt); p->vx += ((mx - p->crudo_x) / dt - p->vx) * kv; p->vy += ((my - p->crudo_y) / dt - p->vy) * kv; p->crudo_x = mx; p->crudo_y = my;
    float kp = sv_paso(SV_QUIETO + SV_RAPIDO * hypotf(p->vx, p->vy), dt); p->x += (mx - p->x) * kp; p->y += (my - p->y) * kp;
    float ex = p->x - p->px, ey = p->y - p->py, e = hypotf(ex, ey);
    if (e > SV_JUEGO) { p->px += ex * (e - SV_JUEGO) / e; p->py += ey * (e - SV_JUEGO) / e; }
}
