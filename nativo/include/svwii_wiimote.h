/* Lector de Wiimote propio de SVWii: botones, Nunchuk, puntero, vibracion y hasta cuatro mandos.
 * Escrito desde la documentacion publica del protocolo (wiibrew.org/wiki/Wiimote y /wiki/Nunchuk).
 * No contiene ni adapta codigo de wiiuse. Debajo usa solo libbte y libogc.
 * SPDX-License-Identifier: GPL-2.0-only */
#pragma once
#include <gccore.h>

enum {
    WPAD_BUTTON_LEFT = 1 << 0, WPAD_BUTTON_RIGHT = 1 << 1, WPAD_BUTTON_DOWN = 1 << 2, WPAD_BUTTON_UP = 1 << 3, WPAD_BUTTON_PLUS = 1 << 4,
    WPAD_BUTTON_2 = 1 << 5, WPAD_BUTTON_1 = 1 << 6, WPAD_BUTTON_B = 1 << 7, WPAD_BUTTON_A = 1 << 8, WPAD_BUTTON_MINUS = 1 << 9, WPAD_BUTTON_HOME = 1 << 10,
    WPAD_NUNCHUK_BUTTON_C = 1 << 11, WPAD_NUNCHUK_BUTTON_Z = 1 << 12,
    /* El Classic Controller todavia no se lee: estos bits nunca llegan. */
    WPAD_CLASSIC_BUTTON_A = 1 << 13, WPAD_CLASSIC_BUTTON_B = 1 << 14, WPAD_CLASSIC_BUTTON_X = 1 << 15, WPAD_CLASSIC_BUTTON_Y = 1 << 16,
    WPAD_CLASSIC_BUTTON_MINUS = 1 << 17, WPAD_CLASSIC_BUTTON_PLUS = 1 << 18, WPAD_CLASSIC_BUTTON_HOME = 1 << 19,
    WPAD_CLASSIC_BUTTON_FULL_L = 1 << 20, WPAD_CLASSIC_BUTTON_FULL_R = 1 << 21, WPAD_CLASSIC_BUTTON_ZL = 1 << 22, WPAD_CLASSIC_BUTTON_ZR = 1 << 23,
    WPAD_CLASSIC_BUTTON_UP = 1 << 24, WPAD_CLASSIC_BUTTON_DOWN = 1 << 25, WPAD_CLASSIC_BUTTON_LEFT = 1 << 26, WPAD_CLASSIC_BUTTON_RIGHT = 1 << 27
};
enum { WPAD_CHAN_ALL = -1, WPAD_FMT_BTNS_ACC_IR = 0, WPAD_ERR_NONE = 0, WPAD_ERR_NO_CONTROLLER = -1, WPAD_ERR_NOT_READY = -2, WPAD_EXP_NONE = 0, WPAD_EXP_NUNCHUK = 1, WPAD_EXP_CLASSIC = 2 };
typedef struct { float ang, mag; } SvPalanca;      /* grados desde arriba, en sentido horario; 0 a 1 */
typedef struct {
    u32 btns_h, btns_d, btns_u;
    struct { float x, y; int valid; } ir;          /* en la resolucion pedida con WPAD_SetVRes */
    struct { int type; struct { SvPalanca js; } nunchuk; struct { SvPalanca ljs, rjs; float l_shoulder, r_shoulder; } classic; } exp;
} WPADData;

s32 WPAD_Init(void);                /* no espera: los mandos aparecen mientras se llama a WPAD_ScanPads */
s32 WPAD_ScanPads(void);            /* una vez por cuadro */
s32 WPAD_Probe(s32 mando, u32 *accesorio);
s32 WPAD_SetVRes(s32 mando, u32 ancho, u32 alto);
s32 WPAD_Rumble(s32 mando, int si);
u32 WPAD_ButtonsDown(int mando);
WPADData *WPAD_Data(int mando);
int WPAD_Suceso(char *texto, int largo);   /* saca un suceso para el registro; 0 si no hay */
void WPAD_Cuenta(s32 mando, u32 *informes, u32 *hueco);      /* informes desde la ultima vez y la espera mas larga, en ms */
void WPAD_Shutdown(void);           /* tambien se llama sola al salir del programa */
static inline s32 WPAD_SetDataFormat(s32 c, s32 f) { (void)c; (void)f; return 0; }            /* siempre manda todo */
static inline void WPAD_SetPowerButtonCallback(void (*f)(s32)) { (void)f; }                   /* falta: apagar la consola desde el mando */
