/* Pantalla dividida: guardar, reponer y copiar los campos estaticos que cada jugador tiene por separado.
   Es player_statics.c con los objetos como los arma el traductor; las listas salen de reflejo.c. */
#include "trad.h"
#include "dnd_managed.h"
Obj *in_copia(Obj *o); extern Desc *d_texto;
#include <stdlib.h>
#include <string.h>
#define HEADER sizeof(DndObject)
DndObject **const *dnd_player_refs; const DndPlayerRaw *dnd_player_raw; void (*const *dnd_player_starts)(void);
uint32_t dnd_player_ref_count, dnd_player_raw_count, dnd_player_start_count;
/* Con el recolector por partes, la version de managed_runtime.c avisa cada escritura. */
__attribute__((weak)) void dnd_ref_set(void *slot, intptr_t value) { memcpy(slot, &value, sizeof(value)); }
int dnd_player_starts_length(void) { return (int)dnd_player_start_count; }
int dnd_player_start(int index) { if ((uint32_t)index < dnd_player_start_count) dnd_player_starts[index](); return 0; }
int dnd_player_refs_length(void) { return (int)dnd_player_ref_count; }
int dnd_player_bytes_length(void) { uint32_t all = 0; for (uint32_t i = 0; i < dnd_player_raw_count; i++) all += dnd_player_raw[i].size; return (int)all; }
static int fits(const DndArray *refs, const DndArray *raw) {
    if (refs && refs->length == dnd_player_ref_count && raw && raw->length == (uint32_t)dnd_player_bytes_length()) return 1;
    dnd_exception_throw(DND_EXCEPTION_ARGUMENT, "Los datos del jugador no coinciden."); return 0;
}
int dnd_player_save(DndArray *refs, DndArray *raw) {
    if (!fits(refs, raw)) return 0;
    DndObject **to = (DndObject **)(void *)refs->data; uint8_t *bytes = raw->data;
    for (uint32_t i = 0; i < dnd_player_ref_count; i++) if (to[i] != *dnd_player_refs[i]) dnd_ref_set(&to[i], (intptr_t)*dnd_player_refs[i]);
    for (uint32_t i = 0; i < dnd_player_raw_count; i++) { memcpy(bytes, dnd_player_raw[i].address, dnd_player_raw[i].size); bytes += dnd_player_raw[i].size; }
    return 1;
}
int dnd_player_load(DndArray *refs, DndArray *raw) {
    if (!fits(refs, raw)) return 0;
    DndObject *const *from = (DndObject *const *)(const void *)refs->data; const uint8_t *bytes = raw->data;
    for (uint32_t i = 0; i < dnd_player_raw_count; i++) { memcpy(dnd_player_raw[i].address, bytes, dnd_player_raw[i].size); bytes += dnd_player_raw[i].size; }
    for (uint32_t i = 0; i < dnd_player_ref_count; i++) *dnd_player_refs[i] = from[i];
    return 1;
}
/* Copia de todo lo que cuelga de una lista. Los textos, tipos y delegados se comparten: no cambian. */
typedef struct { DndObject *old; uint32_t index; } Seen;
typedef struct { Seen *table; uint32_t size; DndObject **found; uint32_t count, room; int failed; } Walk;
static int shared(const DndObject *o) {
    const DndType *t = o->type;
    if ((const Desc *)t == d_texto) return 1;
    for (; t; t = t->base_type) if (!strcmp(t->name, "System.Delegate") || !strcmp(t->name, "System.Exception") || !strcmp(t->name, "Dolphin.Runtime.Type") || !strncmp(t->name, "System.Reflection.", 18)) return 1;
    return 0;
}
static uint32_t place(const Walk *w, const DndObject *o) {
    uint32_t at = (uint32_t)(((uintptr_t)o >> 3) * 2654435761u) & (w->size - 1);
    while (w->table[at].old && w->table[at].old != o) at = (at + 1) & (w->size - 1);
    return at;
}
static void visit(Walk *w, DndObject *o) {
    if (!o || w->failed || shared(o)) return;
    if ((w->count + 1) * 2 > w->size) {
        Walk bigger = *w; bigger.size = w->size * 2; bigger.table = calloc(bigger.size, sizeof(Seen)); if (!bigger.table) { w->failed = 1; return; }
        for (uint32_t i = 0; i < w->size; i++) if (w->table[i].old) bigger.table[place(&bigger, w->table[i].old)] = w->table[i];
        free(w->table); w->table = bigger.table; w->size = bigger.size;
    }
    uint32_t at = place(w, o); if (w->table[at].old) return;
    if (w->count == w->room) { uint32_t room = w->room * 2; DndObject **more = realloc(w->found, room * sizeof(*more)); if (!more) { w->failed = 1; return; } w->found = more; w->room = room; }
    w->table[at].old = o; w->table[at].index = w->count; w->found[w->count++] = o;
}
typedef void (*Each)(void *context, DndObject **slot);
static void each_reference(DndObject *o, Each each, void *context) {
    if (o->type->flags & DND_TYPE_FLAG_ARRAY) {
        extern DndTileLayout dnd_tile_layout; Arr *a = (Arr *)o; if (a->rango && a->el == (const Desc *)dnd_tile_layout.element && a->el) return; u8 *d = a->d + (a->rango ? ALIN(a->rango * 4, 8) : 0);
        if (a->refs) { for (u32 i = 0; i < a->n; i++) each(context, &((DndObject **)(void *)d)[i]); return; }
        if (!(a->el->marcas & D_VALOR)) return;
        for (u32 i = 0; i < a->n; i++) for (u32 r = 0; r < a->el->nrefs; r++) each(context, (DndObject **)(void *)(d + i * a->tam + a->el->refs[r] - HEADER));
        return;
    }
    for (const DndType *t = o->type; t; t = t->base_type) for (uint32_t r = 0; r < t->reference_count; r++) each(context, (DndObject **)(void *)((uint8_t *)o + t->reference_offsets[r]));
}
static void add(void *context, DndObject **slot) { DndObject *o; memcpy(&o, slot, sizeof(o)); visit(context, o); }
typedef struct { const Walk *w; DndObject **made; } Fix;
static void fix(void *context, DndObject **slot) {
    Fix *f = context; DndObject *o; memcpy(&o, slot, sizeof(o)); if (!o) return;
    const Seen *s = &f->w->table[place(f->w, o)]; if (s->old) dnd_ref_set(slot, (intptr_t)f->made[s->index]);
}
DndArray *dnd_player_clone(DndManagedHeap *heap, DndArray *refs) {
    if (!refs) return NULL;
    Walk w = { calloc(1024, sizeof(Seen)), 1024, malloc(512 * sizeof(DndObject *)), 0, 512, 0 }; if (!w.table || !w.found) w.failed = 1;
    visit(&w, (DndObject *)refs); for (uint32_t i = 0; i < w.count && !w.failed; i++) each_reference(w.found[i], add, &w);
    DndObject *kept = NULL, *source = (DndObject *)refs, **slots[] = { &kept, &source }; DndGcFrame frame; dnd_gc_frame_push(&frame, slots, 2);
    if (!w.failed) kept = (DndObject *)rt_arreglo(((Obj *)refs)->tipo, w.count);
    DndObject *result = NULL;
    if (kept) {
        DndObject **made = (DndObject **)(void *)((DndArray *)kept)->data; uint32_t i = 0;
        for (; i < w.count; i++) {
            DndObject *n = (DndObject *)in_copia((Obj *)w.found[i]); if (!n) break;
            dnd_ref_set(&made[i], (intptr_t)n);
        }
        if (i == w.count) { Fix f = { &w, made }; for (i = 0; i < w.count; i++) each_reference(made[i], fix, &f); result = made[0]; }
    }
    dnd_gc_frame_pop(&frame); int failed = w.failed; free(w.table); free(w.found);
    if (failed) dnd_exception_throw(DND_EXCEPTION_INVALID_OPERATION, "No hay memoria para los datos del segundo jugador.");
    return (DndArray *)result;
}
