#ifndef DND_XNA_AUDIO_H
#define DND_XNA_AUDIO_H
#include "dnd_managed.h"
/* Sonido para la capa compatible con XNA. Todo sale de sd:/svwii/sonido, de a poco. */
void dnd_xna_sound_start(void);                /* abre los archivos y reserva la memoria; se puede repetir */
int dnd_xna_sound_cue(DndString *name);        /* numero de clave (bit 16: el tono lo maneja una curva) o -1 */
int dnd_xna_sound_category(DndString *name);   /* numero de categoria o -1 */
int dnd_xna_sound_open(int cue);               /* prepara una reproduccion; 0 si no hay lugar */
void dnd_xna_sound_set(int handle, DndString *name, float value);
void dnd_xna_sound_control(int handle, int op, float value);
int dnd_xna_sound_state(int handle);           /* 0 terminado, 1 sonando, 3 en pausa */
enum { SOUND_START, SOUND_PAUSE, SOUND_RESUME, SOUND_STOP, SOUND_CUT, SOUND_VOLUME, SOUND_PITCH, SOUND_CATEGORY };
/* Para pruebas */
#include <stdint.h>
int dnd_xna_sound_stat(int which);             /* 0 bytes propios, 1 cortes por falta de datos, 2 lecturas, 3 voces activas, 4 pila libre lector, 5 pila libre mezclador, 6 microsegundos maximos por mezcla, 7 sonidos descartados */
void dnd_xna_sound_render(int16_t *out, int frames);
int dnd_xna_sound_pump(void);
#endif
