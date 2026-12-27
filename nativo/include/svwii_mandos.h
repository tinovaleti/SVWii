/* De donde salen los Wiimotes. Lo normal es el lector propio, svwii_wiimote.h, que se puede repartir compilado.
 * SVWII_WIIUSE usa wiiuse (parte de libogc2), que tiene archivos GPL-3.0 o posterior y no se puede repartir unida a
 * DolphinDotNet, que es GPL-2.0 sola. SVWII_SIN_WIIMOTE: solo controles de GameCube. Ver LICENCIAS.md. */
#pragma once
#ifdef SVWII_WIIUSE
#include <wiiuse/wpad.h>
#define SVWII_SIN_SUCESOS
#elif !defined SVWII_SIN_WIIMOTE
#include "svwii_wiimote.h"
#else
#include <gccore.h>
/* Valores propios: nunca salen de este programa, porque no hay ningun Wiimote que leer. */
enum {
    WPAD_BUTTON_A = 1 << 0, WPAD_BUTTON_B = 1 << 1, WPAD_BUTTON_1 = 1 << 2, WPAD_BUTTON_2 = 1 << 3, WPAD_BUTTON_MINUS = 1 << 4, WPAD_BUTTON_PLUS = 1 << 5,
    WPAD_BUTTON_HOME = 1 << 6, WPAD_BUTTON_UP = 1 << 7, WPAD_BUTTON_DOWN = 1 << 8, WPAD_BUTTON_LEFT = 1 << 9, WPAD_BUTTON_RIGHT = 1 << 10,
    WPAD_NUNCHUK_BUTTON_C = 1 << 11, WPAD_NUNCHUK_BUTTON_Z = 1 << 12,
    WPAD_CLASSIC_BUTTON_A = 1 << 13, WPAD_CLASSIC_BUTTON_B = 1 << 14, WPAD_CLASSIC_BUTTON_X = 1 << 15, WPAD_CLASSIC_BUTTON_Y = 1 << 16,
    WPAD_CLASSIC_BUTTON_MINUS = 1 << 17, WPAD_CLASSIC_BUTTON_PLUS = 1 << 18, WPAD_CLASSIC_BUTTON_HOME = 1 << 19,
    WPAD_CLASSIC_BUTTON_FULL_L = 1 << 20, WPAD_CLASSIC_BUTTON_FULL_R = 1 << 21, WPAD_CLASSIC_BUTTON_ZL = 1 << 22, WPAD_CLASSIC_BUTTON_ZR = 1 << 23,
    WPAD_CLASSIC_BUTTON_UP = 1 << 24, WPAD_CLASSIC_BUTTON_DOWN = 1 << 25, WPAD_CLASSIC_BUTTON_LEFT = 1 << 26, WPAD_CLASSIC_BUTTON_RIGHT = 1 << 27
};
enum { WPAD_CHAN_ALL = -1, WPAD_FMT_BTNS_ACC_IR = 0, WPAD_ERR_NONE = 0, WPAD_ERR_NO_CONTROLLER = -1, WPAD_EXP_NUNCHUK = 1, WPAD_EXP_CLASSIC = 2 };
typedef struct { float ang, mag; } SvPalanca;
typedef struct {
    u32 btns_h, btns_d, btns_u; struct { float x, y; int valid; } ir; struct { float roll, pitch, yaw; } orient;
    struct { int type; struct { SvPalanca js; } nunchuk; struct { SvPalanca ljs, rjs; float l_shoulder, r_shoulder; } classic; } exp;
} WPADData;
static inline s32 WPAD_Init(void) { return 0; }
static inline s32 WPAD_ScanPads(void) { return 0; }
static inline s32 WPAD_SetDataFormat(s32 c, s32 f) { (void)c; (void)f; return 0; }
static inline s32 WPAD_SetVRes(s32 c, u32 x, u32 y) { (void)c; (void)x; (void)y; return 0; }
static inline s32 WPAD_Probe(s32 c, u32 *t) { (void)c; if (t) *t = 0; return WPAD_ERR_NO_CONTROLLER; }
static inline s32 WPAD_Rumble(s32 c, int s) { (void)c; (void)s; return 0; }
static inline u32 WPAD_ButtonsDown(int c) { (void)c; return 0; }
static inline WPADData *WPAD_Data(int c) { (void)c; static WPADData d; return &d; }
static inline void WPAD_SetPowerButtonCallback(void (*f)(s32)) { (void)f; }
#define SVWII_SIN_SUCESOS
#endif
