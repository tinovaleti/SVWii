"""monton.py managed_runtime.c salida.c: adapta el recolector propio del port a los tipos que arma el traductor."""
import re, sys
s = open(sys.argv[1]).read()
s = re.sub(r'([\w\[\]]+(?:->type)?) == &DND_TYPE_ARRAY\b', lambda m: f'(({m[1]})->flags & DND_TYPE_FLAG_ARRAY)', s)
s = s.replace('!= &DND_TYPE_STRING', '!= dnd_text_type')
# Los arreglos de varias dimensiones llevan sus medidas al principio de los datos.
a = s.index('static void scan_elements'); b = s.index('\n}\n', a)
s = s[:a] + '#define ARRAY_START(a) ((a)->data + ((a)->reserved[0] ? (((a)->reserved[0] * 4u + 7u) & ~7u) : 0))\n' + s[a:b].replace('array->data', 'ARRAY_START(array)') + s[b:]
def cambiar(a, b):
    global s
    if s.count(a) != 1: sys.exit(f'{s.count(a)} veces: {a[:60]}')
    s = s.replace(a, b)
cambiar('static uint32_t *tile_words(DndArray *array) { return (uint32_t *)(void *)array->data; }', 'static uint32_t *tile_words(DndArray *array) { return (uint32_t *)(void *)(array->data + (array->reserved[0] ? 8 : 0)); }')
cambiar('align8(sizeof(DndArray) + (head + room) * 4u)', 'align8(sizeof(DndArray) + 8u + (head + room) * 4u)')
cambiar('int32_t shape[4]; memcpy(shape, array_shape(array), sizeof(shape));\n    uint32_t used', 'int32_t shape[4] = {0};\n    uint32_t used')
cambiar('extern const DndTileLayout dnd_tile_layout __attribute__((weak));', 'extern DndTileLayout dnd_tile_layout;')
cambiar('extern const DndType *const dnd_lazy_owner __attribute__((weak));', 'extern const DndType *dnd_lazy_owner;')
cambiar('extern const uint32_t dnd_lazy_field __attribute__((weak));', 'extern uint32_t dnd_lazy_field;')
cambiar('return &dnd_tile_layout && array->element_type', 'return dnd_tile_layout.element && array->element_type')
cambiar('    dnd_exception_throw(DND_EXCEPTION_OUT_OF_MEMORY, "Managed heap exhausted.");','    { size_t mayor = heap->high - heap->used, suma = mayor; for (DndHeapBlock *b = first_block(heap); b; b = next_block(heap, b)) if (b->gc & FREE) { suma += block_size(b); if (block_size(b) > mayor) mayor = block_size(b); } rt_sin_lugar(type->name, bytes, live_bytes, suma, mayor, far_count); }\n    dnd_exception_throw(DND_EXCEPTION_OUT_OF_MEMORY, "Managed heap exhausted.");')
cambiar('(unsigned)mark_cost, (unsigned)mark_spent);\n', '(unsigned)mark_cost, (unsigned)mark_spent); { extern void rt_quien(void); static unsigned cada; if (++cada % 20 == 0) rt_quien(); }\n')
# Al empezar y al terminar de marcar cambia el final comun de los avisos del codigo traducido (rt.c).
for v in ('true', 'false'): cambiar(f'    dnd_gc_marking = {v};', f'    dnd_gc_marking = {v}; rt_marcando({v});')
# Las que rehace rt.c quedan aca con otro nombre; quien las llama va a rt.c.
for f in '''null_reference string_from_utf16 string_from_utf8 string_repeat string_from_i64 string_from_u64 managed_array_new_typed managed_array_new object_new eh_push eh_pop exception_pending exception_object
exception_clear exception_rethrow exception_rethrow_current exception_throw_object exception_throw type_display_name type_is_assignable_from array_rank'''.split():
    s, n = re.subn(r'^((?:DND_COLD )?\w+ \*?)dnd_' + f + r'(\([^;]*?\)\s*\{)', r'\1viejo_' + f + r'\2', s, flags=re.M)
    if n != 1: sys.exit(f'{f}: {n} definiciones')
CENSO = r'''
#ifdef CENSO
/* Para medir: que tipos ocupan el monton (se pide con GC.GetTotalMemory). */
extern void SYS_Report(const char *, ...);
typedef struct { const DndType *t, *e; uint32_t b, n; } Fila;
void rt_censo(void) {
    static int va; va++; if (va != 2 && va != 6) return; DndManagedHeap *h = bins_heap; dnd_gc_collect(h, NULL); dnd_gc_finish(h); static Fila f[4096]; memset(f, 0, sizeof f); uint32_t todo = 0, hueco = 0;
    for (DndHeapBlock *b = first_block(h); b; b = next_block(h, b)) {
        if (b->gc & FREE) { hueco += block_size(b); continue; } todo += block_size(b); const DndType *t = b->type, *e = t->flags & DND_TYPE_FLAG_ARRAY ? ((DndArray *)(void *)b)->element_type : NULL;
        uint32_t i = ((uintptr_t)t >> 2) * 2654435761u >> 20; for (int k = 0; k < 4096 && f[i].t && f[i].t != t; k++) i = (i + 1) & 4095; f[i].t = t; f[i].e = e; f[i].b += block_size(b); f[i].n++; }
    SYS_Report("CENSO ocupado %u KB, huecos %u KB\\n", (unsigned)(todo >> 10), (unsigned)(hueco >> 10));
    for (int n = 0; n < 60; n++) { int m = 0; for (int i = 1; i < 4096; i++) if (f[i].b > f[m].b) m = i; if (!f[m].b) break; SYS_Report("CENSO %u KB %u %s\\n", (unsigned)(f[m].b >> 10), (unsigned)f[m].n, f[m].t->name); f[m].b = 0; }
}
#endif
'''.replace('\\\\n', '\\n')
open(sys.argv[2], 'w').write('#include "dnd_managed.h"\nextern const DndType *dnd_text_type; void rt_marcando(bool); void rt_sin_lugar(const char *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);\n' + s + '\nvoid *rt_pedir(DndManagedHeap *h, const DndType *t, uint32_t n) { return allocate(h, t, n); }\nvoid *rt_casillero(DndArray *a, uint32_t i) { return tile_slot(a, i); }\n' + CENSO)
