#ifndef DND_XNA_H
#define DND_XNA_H
#include "dnd_managed.h"
/* Capa grafica y de controles que usa xna/MonoGame.Framework. */
void dnd_xna_init(int w, int h);
void dnd_xna_present(void);
void dnd_xna_clear(int abgr);
int dnd_xna_texture_create(int w, int h, int target);
int dnd_xna_texture_load(DndString *name);
int dnd_xna_texture_size(int id, int height);
void dnd_xna_texture_free(int id);
void dnd_xna_texture_set(int id, DndArray *pixels, int offset);
void dnd_xna_texture_get(int id, int x, int y, int w, int h, DndArray *out, int offset);
void dnd_xna_target(int id, int w, int h);
void dnd_xna_scissor(int x, int y, int w, int h);
void dnd_xna_viewport(int x, int y, int w, int h);
void dnd_xna_batch(DndArray *sprites, DndArray *info, int count, DndArray *matrix, int state);
int dnd_xna_pad(int player, DndArray *axes);
int dnd_xna_pointer(DndArray *position);
int dnd_xna_stat(int which);
#include "xna_audio.h"
#endif
