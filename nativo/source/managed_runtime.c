/* Archivo de DolphinDotNet, modificado para SVWii en diciembre de 2026. Ver CREDITOS.md. */
#include <setjmp.h>
#include <stdlib.h>
#include <stdio.h>
#include "dnd_managed.h"
#include <string.h>

const DndType DND_TYPE_OBJECT = {"System.Object", NULL, sizeof(DndObject), 0, NULL, 0, NULL, 0, 0, NULL, 0, NULL};
const DndType DND_TYPE_STRING = {"System.String", &DND_TYPE_OBJECT, sizeof(DndString), 0, NULL, 0, NULL, 0, 0, NULL, 0, NULL};
const DndType DND_TYPE_ARRAY = {"System.Array", &DND_TYPE_OBJECT, sizeof(DndArray), 0, NULL, 0, NULL, DND_TYPE_FLAG_ARRAY, 0, NULL, 0, NULL};
static const uint32_t delegate_refs[] = {(uint32_t)offsetof(DndDelegate, target), (uint32_t)offsetof(DndDelegate, previous)};
const DndType DND_TYPE_DELEGATE = {"System.Delegate", &DND_TYPE_OBJECT, sizeof(DndDelegate), 0, NULL, 2, delegate_refs, 0, 0, NULL, 0, NULL};
typedef struct { DndObject object; int32_t value; } DndBoxedInt32;
const DndType DND_TYPE_BOXED_INT32 = {"System.Int32", &DND_TYPE_OBJECT, sizeof(DndBoxedInt32), 0, NULL, 0, NULL, DND_TYPE_FLAG_VALUE_TYPE, 0, NULL, 0, NULL};
#define DND_SCALAR_TYPE(symbol,name,size) const DndType symbol = {name, &DND_TYPE_OBJECT, sizeof(DndObject)+(size), 0, NULL, 0, NULL, DND_TYPE_FLAG_VALUE_TYPE, 0, NULL, 0, NULL}
DND_SCALAR_TYPE(DND_TYPE_BOOLEAN,"System.Boolean",1);
DND_SCALAR_TYPE(DND_TYPE_BYTE,"System.Byte",1);
DND_SCALAR_TYPE(DND_TYPE_SBYTE,"System.SByte",1);
DND_SCALAR_TYPE(DND_TYPE_CHAR,"System.Char",2);
DND_SCALAR_TYPE(DND_TYPE_INT16,"System.Int16",2);
DND_SCALAR_TYPE(DND_TYPE_UINT16,"System.UInt16",2);
DND_SCALAR_TYPE(DND_TYPE_UINT32,"System.UInt32",4);
DND_SCALAR_TYPE(DND_TYPE_INTPTR,"System.IntPtr",4);
DND_SCALAR_TYPE(DND_TYPE_UINTPTR,"System.UIntPtr",4);
DND_SCALAR_TYPE(DND_TYPE_INT64,"System.Int64",8);
DND_SCALAR_TYPE(DND_TYPE_UINT64,"System.UInt64",8);
DND_SCALAR_TYPE(DND_TYPE_SINGLE,"System.Single",4);
DND_SCALAR_TYPE(DND_TYPE_DOUBLE,"System.Double",8);

static const uint32_t exception_refs[] = {(uint32_t)offsetof(DndException, message)};
const DndType DND_TYPE_EXCEPTION = {"System.Exception", &DND_TYPE_OBJECT, sizeof(DndException), 0, NULL, 1, exception_refs, 0, 0, NULL, 0, NULL};
const DndType DND_TYPE_SYSTEM_EXCEPTION = {"System.SystemException", &DND_TYPE_EXCEPTION, sizeof(DndException), 0, NULL, 0, NULL, 0, 0, NULL, 0, NULL};
const DndType DND_TYPE_ARITHMETIC_EXCEPTION = {"System.ArithmeticException", &DND_TYPE_SYSTEM_EXCEPTION, sizeof(DndException), 0, NULL, 0, NULL, 0, 0, NULL, 0, NULL};
const DndType DND_TYPE_DIVIDE_BY_ZERO_EXCEPTION = {"System.DivideByZeroException", &DND_TYPE_ARITHMETIC_EXCEPTION, sizeof(DndException), 0, NULL, 0, NULL, 0, 0, NULL, 0, NULL};
const DndType DND_TYPE_FORMAT_EXCEPTION = {"System.FormatException", &DND_TYPE_SYSTEM_EXCEPTION, sizeof(DndException), 0, NULL, 0, NULL, 0, 0, NULL, 0, NULL};
const DndType DND_TYPE_TIMEOUT_EXCEPTION = {"System.TimeoutException", &DND_TYPE_SYSTEM_EXCEPTION, sizeof(DndException), 0, NULL, 0, NULL, 0, 0, NULL, 0, NULL};
const DndType DND_TYPE_OVERFLOW_EXCEPTION = {"System.OverflowException", &DND_TYPE_ARITHMETIC_EXCEPTION, sizeof(DndException), 0, NULL, 0, NULL, 0, 0, NULL, 0, NULL};
const DndType DND_TYPE_PLATFORM_NOT_SUPPORTED_EXCEPTION = {"System.PlatformNotSupportedException", &DND_TYPE_NOT_SUPPORTED_EXCEPTION, sizeof(DndException), 0, NULL, 0, NULL, 0, 0, NULL, 0, NULL};
const DndType DND_TYPE_INVALID_OPERATION_EXCEPTION = {"System.InvalidOperationException", &DND_TYPE_SYSTEM_EXCEPTION, sizeof(DndException), 0, NULL, 0, NULL, 0, 0, NULL, 0, NULL};
const DndType DND_TYPE_ARGUMENT_EXCEPTION = {"System.ArgumentException", &DND_TYPE_SYSTEM_EXCEPTION, sizeof(DndException), 0, NULL, 0, NULL, 0, 0, NULL, 0, NULL};
const DndType DND_TYPE_OPERATION_CANCELED_EXCEPTION = {"System.OperationCanceledException", &DND_TYPE_SYSTEM_EXCEPTION, sizeof(DndException), 0, NULL, 0, NULL, 0, 0, NULL, 0, NULL};
const DndType DND_TYPE_ENCODER_FALLBACK_EXCEPTION = {"System.Text.EncoderFallbackException", &DND_TYPE_ARGUMENT_EXCEPTION, sizeof(DndException), 0, NULL, 0, NULL, 0, 0, NULL, 0, NULL};
const DndType DND_TYPE_DECODER_FALLBACK_EXCEPTION = {"System.Text.DecoderFallbackException", &DND_TYPE_ARGUMENT_EXCEPTION, sizeof(DndException), 0, NULL, 0, NULL, 0, 0, NULL, 0, NULL};
const DndType DND_TYPE_ARGUMENT_NULL_EXCEPTION = {"System.ArgumentNullException", &DND_TYPE_ARGUMENT_EXCEPTION, sizeof(DndException), 0, NULL, 0, NULL, 0, 0, NULL, 0, NULL};
const DndType DND_TYPE_ARGUMENT_OUT_OF_RANGE_EXCEPTION = {"System.ArgumentOutOfRangeException", &DND_TYPE_ARGUMENT_EXCEPTION, sizeof(DndException), 0, NULL, 0, NULL, 0, 0, NULL, 0, NULL};
const DndType DND_TYPE_INDEX_OUT_OF_RANGE_EXCEPTION = {"System.IndexOutOfRangeException", &DND_TYPE_SYSTEM_EXCEPTION, sizeof(DndException), 0, NULL, 0, NULL, 0, 0, NULL, 0, NULL};
const DndType DND_TYPE_NULL_REFERENCE_EXCEPTION = {"System.NullReferenceException", &DND_TYPE_SYSTEM_EXCEPTION, sizeof(DndException), 0, NULL, 0, NULL, 0, 0, NULL, 0, NULL};
const DndType DND_TYPE_INVALID_CAST_EXCEPTION = {"System.InvalidCastException", &DND_TYPE_SYSTEM_EXCEPTION, sizeof(DndException), 0, NULL, 0, NULL, 0, 0, NULL, 0, NULL};
const DndType DND_TYPE_KEY_NOT_FOUND_EXCEPTION = {"System.Collections.Generic.KeyNotFoundException", &DND_TYPE_SYSTEM_EXCEPTION, sizeof(DndException), 0, NULL, 0, NULL, 0, 0, NULL, 0, NULL};
const DndType DND_TYPE_NOT_SUPPORTED_EXCEPTION = {"System.NotSupportedException", &DND_TYPE_SYSTEM_EXCEPTION, sizeof(DndException), 0, NULL, 0, NULL, 0, 0, NULL, 0, NULL};
const DndType DND_TYPE_OUT_OF_MEMORY_EXCEPTION = {"System.OutOfMemoryException", &DND_TYPE_SYSTEM_EXCEPTION, sizeof(DndException), 0, NULL, 0, NULL, 0, 0, NULL, 0, NULL};
const DndType DND_TYPE_IO_EXCEPTION = {"System.IO.IOException", &DND_TYPE_SYSTEM_EXCEPTION, sizeof(DndException), 0, NULL, 0, NULL, 0, 0, NULL, 0, NULL};
const DndType DND_TYPE_INVALID_DATA_EXCEPTION = {"System.IO.InvalidDataException", &DND_TYPE_SYSTEM_EXCEPTION, sizeof(DndException), 0, NULL, 0, NULL, 0, 0, NULL, 0, NULL};
const DndType DND_TYPE_END_OF_STREAM_EXCEPTION = {"System.IO.EndOfStreamException", &DND_TYPE_IO_EXCEPTION, sizeof(DndException), 0, NULL, 0, NULL, 0, 0, NULL, 0, NULL};
const DndType DND_TYPE_FILE_NOT_FOUND_EXCEPTION = {"System.IO.FileNotFoundException", &DND_TYPE_IO_EXCEPTION, sizeof(DndException), 0, NULL, 0, NULL, 0, 0, NULL, 0, NULL};
const DndType DND_TYPE_DIRECTORY_NOT_FOUND_EXCEPTION = {"System.IO.DirectoryNotFoundException", &DND_TYPE_IO_EXCEPTION, sizeof(DndException), 0, NULL, 0, NULL, 0, 0, NULL, 0, NULL};
const DndType DND_TYPE_UNAUTHORIZED_EXCEPTION = {"System.UnauthorizedAccessException", &DND_TYPE_SYSTEM_EXCEPTION, sizeof(DndException), 0, NULL, 0, NULL, 0, 0, NULL, 0, NULL};
const DndType DND_TYPE_DRIVE_NOT_FOUND_EXCEPTION = {"System.IO.DriveNotFoundException", &DND_TYPE_IO_EXCEPTION, sizeof(DndException), 0, NULL, 0, NULL, 0, 0, NULL, 0, NULL};
const DndType DND_TYPE_PATH_TOO_LONG_EXCEPTION = {"System.IO.PathTooLongException", &DND_TYPE_IO_EXCEPTION, sizeof(DndException), 0, NULL, 0, NULL, 0, 0, NULL, 0, NULL};
const DndType DND_TYPE_OBJECT_DISPOSED_EXCEPTION = {"System.ObjectDisposedException", &DND_TYPE_INVALID_OPERATION_EXCEPTION, sizeof(DndException), 0, NULL, 0, NULL, 0, 0, NULL, 0, NULL};
// Keep caught native exception types stable across errors raised by cleanup.
static DndException builtin_exceptions[DND_EXCEPTION_DIVIDE_BY_ZERO + 1];
/* Emergency diagnostics must also work when the managed and native heaps are
 * exhausted. Match the static-string layout used by generated literals, and
 * retain separate storage for each already-reused builtin exception kind. */
#define BUILTIN_MESSAGE_CAPACITY 192u
typedef struct {
    DndObject object;
    uint32_t length;
    uint16_t chars[BUILTIN_MESSAGE_CAPACITY];
} BuiltinExceptionMessage;
_Static_assert(offsetof(BuiltinExceptionMessage, chars) == offsetof(DndString, chars),
               "Builtin diagnostic must have the managed UTF-16 string layout");
static BuiltinExceptionMessage builtin_messages[DND_EXCEPTION_DIVIDE_BY_ZERO + 1];

/* Un bloque es el objeto mismo: su palabra `gc` lleva el tamano total y tres marcas, asi que no hay
   encabezado aparte. En la Wii un mapa tiene cientos de miles de casillas y cada byte por objeto cuenta.
   Un bloque libre tiene type NULL y, despues del encabezado, el siguiente de su lista. */
typedef DndObject DndHeapBlock;
#define MARKED 1u
#define SCANNED 2u
#define FREE 4u
static uint32_t block_size(const DndHeapBlock *block) { return block->gc & ~7u; }
static DndHeapBlock **block_link(DndHeapBlock *block) { return (DndHeapBlock **)(block + 1); }

static DndGcFrame *gc_frames;
static DndGcRootRegistration *registered_roots;
static DndExecutionContext *registered_contexts;
static bool gc_stress; bool dnd_gc_stress_parts;
static uintptr_t *stack_base;
uintptr_t *dnd_gc_stack_base(uintptr_t *base) { uintptr_t *previous = stack_base; stack_base = base; return previous; }
void dnd_null_reference(void) { (void)dnd_require_object(NULL); abort(); }
DndGcSafepointHook dnd_gc_safepoint_hook;
static void *gc_safepoint_context;

/* Hooks are installed during runtime startup, never concurrently with
   managed execution. The hook itself may block but must not allocate or
   raise a managed exception. */
void dnd_gc_set_safepoint_hook(DndGcSafepointHook hook, void *context) {
    gc_safepoint_context = context;
    dnd_gc_safepoint_hook = hook;
}

void dnd_gc_safepoint(void) {
    if (dnd_gc_safepoint_hook) dnd_gc_safepoint_hook(gc_safepoint_context);
}

static DndExceptionKind exception_kind;
static bool exception_is_pending;
static DndObject *exception_object;
static DndEhFrame *eh_frames;
static const char *exception_text;

void dnd_context_suspend(DndExecutionContext *context) {
    context->gc_frames = gc_frames;
    context->eh_frames = eh_frames;
    context->exception_object = exception_object;
    context->exception_text = exception_text;
    context->exception_kind = exception_kind;
    context->exception_pending = exception_is_pending;
    context->stack_base = stack_base;
    if (stack_base) (void)setjmp(context->registers);
    context->stack_top = (uintptr_t *)__builtin_frame_address(0);
    stack_base = NULL;
    gc_frames = NULL;
    eh_frames = NULL;
    exception_object = NULL;
    exception_text = NULL;
    exception_kind = DND_EXCEPTION_NONE;
    exception_is_pending = false;
    /* Only called with the execution gate held. The saved native stack is
       blocked and remains valid until this context resumes. */
    context->next_registered = registered_contexts;
    registered_contexts = context;
    context->registered = true;
}

void dnd_context_resume(DndExecutionContext *context) {
    dnd_context_unregister(context);
    stack_base = context->stack_base;
    gc_frames = context->gc_frames;
    eh_frames = context->eh_frames;
    exception_object = context->exception_object;
    exception_text = context->exception_text;
    exception_kind = context->exception_kind;
    exception_is_pending = context->exception_pending;
}

#ifdef GEKKO
#include <ogc/lwp_watchdog.h>
#define gc_clock() ((uint64_t)gettime())
#define GC_TICKS(us) ((uint64_t)microsecs_to_ticks((uint64_t)(us)))
#else
#include <time.h>
static uint64_t gc_clock(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (uint64_t)t.tv_sec * 1000000000u + (uint64_t)t.tv_nsec; }
#define GC_TICKS(us) ((uint64_t)(us) * 1000u)
#endif
static size_t align8(size_t n) { return (n + 7u) & ~(size_t)7u; }
/* El monton tiene dos zonas: los objetos chicos suben desde el principio y los bloques grandes bajan desde el
   final. Mezclados, los chicos que sobreviven parten los huecos y un mapa grande no entra aunque sobre lugar. */
#define LARGE 2048u
static size_t heap_end(const DndManagedHeap *heap) { return heap->capacity & ~(size_t)7; }
static DndHeapBlock *first_block(const DndManagedHeap *heap) {
    return heap->used ? (DndHeapBlock *)heap->start : heap->high < heap_end(heap) ? (DndHeapBlock *)(heap->start + heap->high) : NULL;
}
static DndHeapBlock *next_block(const DndManagedHeap *heap, const DndHeapBlock *block) {
    size_t next = (size_t)((const uint8_t *)block - heap->start) + block_size(block);
    if (next == heap->used) next = heap->high;
    return next < heap_end(heap) ? (DndHeapBlock *)(heap->start + next) : NULL;
}
/* Con el monton partido puede sobrar lugar sin que haya un hueco para un bloque grande. Como ultimo recurso ese bloque sale de la
   memoria comun (la de las imagenes, que se vuelven a leer). Es un objeto igual a los demas: se marca, y si nadie lo tiene se suelta. */
#define FAR_BLOCKS 128u
#define FAR_SMALLEST 2048u
void *dnd_xna_lend(size_t bytes) __attribute__((weak)); void dnd_xna_lend_end(void *block) __attribute__((weak));
static DndHeapBlock *far_block[FAR_BLOCKS]; static uint32_t far_count; static uintptr_t far_low, far_high;
static void far_limits(void) {
    far_low = far_high = 0;
    for (uint32_t i = 0; i < far_count; i++) {
        const uintptr_t at = (uintptr_t)far_block[i], end = at + block_size(far_block[i]);
        if (!i || at < far_low) far_low = at;
        if (end > far_high) far_high = end;
    }
}
static bool far_is(const void *p) {
    if ((uintptr_t)p < far_low || (uintptr_t)p >= far_high) return false;
    for (uint32_t i = 0; i < far_count; i++) if (far_block[i] == p) return true;
    return false;
}
extern void dnd_xna_report(void) __attribute__((weak)); void dnd_gc_histogram(DndManagedHeap *heap, int top);
bool dnd_gc_marking; static size_t live_bytes; /* lo marcado en esta recoleccion */
static size_t made_bytes; /* lo pedido desde la ultima */
static DndObject *far_allocate(const DndType *type, size_t bytes) {
    if (bytes < FAR_SMALLEST || far_count == FAR_BLOCKS) return NULL;
    DndHeapBlock *block = dnd_xna_lend ? dnd_xna_lend((bytes + 31u) & ~(size_t)31) : NULL;
    if (!block) return NULL;
    memset(block, 0, bytes); block->type = type; block->gc = (uint32_t)bytes; made_bytes += bytes;
    if (dnd_gc_marking) { block->gc |= MARKED | SCANNED; live_bytes += bytes; }
    far_block[far_count++] = block; far_limits();
#ifdef DND_GC_HISTOGRAM
    { extern void SYS_Report(const char *, ...) __attribute__((weak)); if (SYS_Report) SYS_Report("AFUERA %u bytes, van %u\n", (unsigned)bytes, (unsigned)far_count); }
#endif
    return block;
}
static void far_sweep(void) {
    uint32_t kept = 0;
    for (uint32_t i = 0; i < far_count; i++)
        if (far_block[i]->gc & 1u) { far_block[i]->gc &= ~3u; far_block[kept++] = far_block[i]; }
        else dnd_xna_lend_end(far_block[i]);
    if (kept != far_count) { far_count = kept; far_limits(); }
}
static void finish_sweep(DndManagedHeap *heap);
/* Termina de marcar y de liberar lo pendiente: lo necesita quien recorra el monton. */
static void finish_mark(DndManagedHeap *heap);
void dnd_gc_finish(DndManagedHeap *heap) { if (heap) { finish_mark(heap); finish_sweep(heap); } }
DndManagedHeapStats dnd_managed_heap_stats(const DndManagedHeap *heap) {
    DndManagedHeapStats stats = {0};
    if (!heap) return stats;
    dnd_gc_finish((DndManagedHeap *)heap);
    stats.tail_bytes = heap->high - heap->used;
    for (const DndHeapBlock *block = first_block(heap); block; block = next_block(heap, block)) {
        const size_t span = block_size(block);
        if (block->gc & FREE) {
            stats.hole_bytes += span;
            stats.hole_blocks++;
        } else {
            stats.live_bytes += span;
            stats.live_blocks++;
        }
    }
    return stats;
}

/* Recorre los objetos ocupados, para medir. */
void dnd_managed_heap_each(DndManagedHeap *heap, void (*visit)(void *context, DndObject *object, size_t span), void *context) {
    dnd_gc_finish(heap);
    for (DndHeapBlock *block = first_block(heap); block; block = next_block(heap, block)) if (!(block->gc & FREE)) visit(context, (DndObject *)block, block_size(block));
}

static bool in_heap(const DndManagedHeap *heap, const DndObject *object) {
    const uint8_t *p = (const uint8_t *)object;
    if (!heap || p < heap->start) return false;
    size_t at = (size_t)(p - heap->start);
    return at < heap->used || (at >= heap->high && at < heap_end(heap));
}

/* Listas de bloques libres por tamano exacto (de 8 en 8) y una ultima para los grandes: con el monton
   casi lleno, recorrer una sola lista en cada reserva seria muy lento. */
#define BINS 32u
static DndHeapBlock *bins[BINS + 2];      /* las dos ultimas: huecos de la zona baja y de la alta */
static uint32_t bins_used;
static DndManagedHeap *bins_heap;
/* Lo que de verdad pueden usar los objetos chicos: huecos de la zona baja, sin contar los muy chicos. */
static size_t low_free; static uint64_t made_ever;
/* `mark_cost`: microsegundos que cuesta marcar todo. `unusable`: huecos que quedaban cuando igual falto lugar. */
static uint32_t mark_cost = 200000u, mark_spent; static size_t unusable;
#define COUNTS(size) ((size) >= 32u ? (size) : 0u)
static void add_free(DndHeapBlock *block) {
    uint32_t bin = block_size(block) / 8;
    if ((size_t)((uint8_t *)block - bins_heap->start) >= bins_heap->high) bin = BINS + 1; else { low_free += COUNTS(block_size(block)); if (bin >= BINS) bin = BINS; }
    block->type = NULL; *block_link(block) = bins[bin]; bins[bin] = block;
    if (bin < BINS) bins_used |= 1u << bin;
}
/* Donde empieza el primer bloque de cada tramo del monton (en unidades de 8 bytes; 0xFFFF: ninguno).
   Con esto, encontrar el objeto que contiene una direccion cuesta unos pocos pasos y no un recorrido entero. */
#ifndef DND_GC_STARTS
#ifdef GEKKO
#define DND_GC_STARTS 5120u
#else
#define DND_GC_STARTS 32768u
#endif
#endif
#define NO_START 0xFFFFu
static uint16_t starts[DND_GC_STARTS];
static uint32_t start_shift;
static void clear_starts(size_t from, size_t to) { /* borra los inicios anotados en [from, to) */
    if (from >= to) return;
    for (size_t p = from >> start_shift, last = (to - 1) >> start_shift; p <= last; p++) {
        if (starts[p] == NO_START) continue;
        size_t at = (p << start_shift) + ((size_t)starts[p] << 3);
        if (at >= from && at < to) starts[p] = NO_START;
    }
}
static inline void note_start(size_t at) {
    size_t p = at >> start_shift; uint32_t in = (uint32_t)((at & (((size_t)1 << start_shift) - 1)) >> 3);
    if (in < starts[p]) starts[p] = (uint16_t)in;
}
/* Bloque que contiene la posicion `at`, que tiene que caer en una zona usada. */
static DndHeapBlock *block_of(const DndManagedHeap *heap, size_t at) {
    size_t p = at >> start_shift, from = 0;
    for (;; p--) {
        if (starts[p] != NO_START && (from = (p << start_shift) + ((size_t)starts[p] << 3)) <= at) break;
        if (!p) { from = heap->used ? 0 : heap->high; break; }
    }
    DndHeapBlock *block = (DndHeapBlock *)(heap->start + from);
    for (;;) {
        size_t begin = (size_t)((uint8_t *)block - heap->start);
        if (at < begin) return NULL;
        if (at < begin + block_size(block)) return block;
        if (!(block = next_block(heap, block))) return NULL;
    }
}
static void use_heap(DndManagedHeap *heap) {
    if (bins_heap == heap) return;
    bins_heap = heap; memset(bins, 0, sizeof(bins)); bins_used = 0; low_free = 0; heap->free_list = NULL;
    for (start_shift = 13; (heap->capacity >> start_shift) >= DND_GC_STARTS; start_shift++) {}
    memset(starts, 0xFF, sizeof(starts));
    for (DndHeapBlock *block = first_block(heap); block; block = next_block(heap, block)) {
        note_start((size_t)((uint8_t *)block - heap->start));
        if (block->gc & FREE) { add_free(block); heap->free_list = block; }
    }
}
/* Despues de marcar, la zona baja se libera de a poco: cada vez que hace falta lugar se revisa un tramo.
   Lo que se reserva mientras tanto sale de tramos ya revisados o de despues de `end`, asi que no se confunde con lo viejo. */
static struct { size_t at, end; bool on; } sweeping;
#pragma GCC push_options
#pragma GCC optimize("O2")
static void sweep_range(DndManagedHeap *heap, size_t *cursor, const size_t end, uint32_t blocks) {
    size_t at = *cursor;
    while (at < end && blocks) {
        DndHeapBlock *block = (DndHeapBlock *)(heap->start + at); size_t size = block_size(block);
        if (block->gc & MARKED) {
            block->gc &= ~(MARKED | SCANNED); note_start(at); at += size; blocks--; continue;
        }
        while (at + size < end) {
            const DndHeapBlock *next = (const DndHeapBlock *)(heap->start + at + size);
            if (next->gc & MARKED) break;
            size += block_size(next); if (blocks > 1) blocks--;
        }
        block->gc = (uint32_t)size | FREE; block->type = NULL;
        /* En la prueba exigente, lo soltado queda ilegible: si alguien lo sigue usando se nota enseguida. */
        if (gc_stress) memset((uint8_t *)block + sizeof(DndObject), 0xDD, size - sizeof(DndObject));
        /* Lo libre que toca el centro vuelve a ser espacio comun. */
        if (at == heap->high) { clear_starts(at, at + size); heap->high += size; }
        else if (at + size == heap->used) { clear_starts(at, at + size); heap->used = at; }
        else { clear_starts(at + 8, at + size); note_start(at); add_free(block); heap->free_list = block; }
        at += size; blocks--;
    }
    *cursor = at;
}
static void sweep_some(DndManagedHeap *heap, uint32_t blocks) {
    sweep_range(heap, &sweeping.at, sweeping.end, blocks);
    if (sweeping.at >= sweeping.end) sweeping.on = false;
}
#pragma GCC pop_options
static void finish_sweep(DndManagedHeap *heap) {
    if (sweeping.on && bins_heap == heap) sweep_some(heap, UINT32_MAX);
}

static DndObject *prepare_block(DndHeapBlock *block, const DndType *type, size_t bytes) {
    memset(block, 0, bytes);
    block->gc = (uint32_t)bytes; if (dnd_gc_marking) { block->gc |= MARKED | SCANNED; live_bytes += bytes; }
    made_bytes += bytes; made_ever += bytes;
    block->type = type;
    return block;
}
#define SMALLEST (sizeof(DndObject) + 8u)
static DndObject *split_block(DndHeapBlock *block, const DndType *type, size_t bytes) {
    size_t left = block_size(block) - bytes;
    if (left >= SMALLEST) {
        DndHeapBlock *tail = (DndHeapBlock *)((uint8_t *)block + bytes);
        tail->gc = (uint32_t)left | FREE; note_start((size_t)((uint8_t *)tail - bins_heap->start));
        add_free(tail);
    } else bytes += left;
    return prepare_block(block, type, bytes);
}
static DndObject *from_list(DndHeapBlock **from, const DndType *type, size_t bytes) {
    for (; *from; from = block_link(*from))
        if (block_size(*from) >= bytes) {
            DndHeapBlock *block = *from; *from = *block_link(block); if ((size_t)((uint8_t *)block - bins_heap->start) < bins_heap->high) low_free -= COUNTS(block_size(block));
            return split_block(block, type, bytes);
        }
    return NULL;
}
static DndObject *allocate_from_free(DndManagedHeap *heap, const DndType *type, size_t bytes) {
    if (!heap->free_list) return NULL;
    if (bytes / 8 < BINS) {
        uint32_t fit = bins_used >> (bytes / 8);
        if (fit) {
            uint32_t bin = bytes / 8 + __builtin_ctz(fit); DndHeapBlock *block = bins[bin];
            if (!(bins[bin] = *block_link(block))) bins_used &= ~(1u << bin); low_free -= COUNTS(block_size(block));
            return split_block(block, type, bytes);
        }
    }
    return from_list(&bins[bytes < LARGE ? BINS : BINS + 1], type, bytes);
}
/* Cuanto crecio el monton desde la ultima recoleccion. Esperar a que se llene deja los objetos vivos
   repartidos entre basura, y esos huecos no se juntan mas. */
static size_t grown;
#ifdef DND_GC_HISTOGRAM
int dnd_gc_top; size_t dnd_gc_floor;
#endif
static DndObject *allocate_from_center(DndManagedHeap *heap, const DndType *type, size_t bytes) {
    if (bytes > heap->high - heap->used) return NULL;
    grown += bytes;
    size_t at = heap->used;
    if (bytes < LARGE) heap->used += bytes; else at = heap->high -= bytes;
    heap->blocks = heap->start; note_start(at);
    return prepare_block((DndHeapBlock *)(heap->start + at), type, bytes);
}

#ifdef DND_GC_HISTOGRAM
#ifdef GEKKO
void SYS_Report(const char *format, ...);
#define report SYS_Report
#else
#include <stdio.h>
#define report printf
#endif
/* Recorre el monton y avisa del primer bloque con la cabecera pisada. */
unsigned dnd_gc_check_every = 512;
bool dnd_gc_check(DndManagedHeap *heap, const char *when) {
    static bool told; if (told || !heap || sweeping.on) return false;
    const DndHeapBlock *before = NULL;
    for (const DndHeapBlock *block = first_block(heap); block; before = block, block = next_block(heap, block)) {
        size_t size = block_size(block), at = (size_t)((const uint8_t *)block - heap->start); bool bad = size < sizeof(DndObject) || size > heap->capacity - at;
#ifdef GEKKO
        if (!(block->gc & FREE)) { uintptr_t t = (uintptr_t)block->type; bad |= t < 0x80000000u || t > 0x81800000u || (t & 3); }
#endif
        if (!bad) continue;
        told = true; const uint32_t *w = (const uint32_t *)block;
        report("inicio %p bajo %x alto %x fin %x, recoleccion %u\n", (void *)heap->start, (unsigned)heap->used, (unsigned)heap->high, (unsigned)heap->capacity, (unsigned)heap->collections);
        report("PISADO %s: %p, datos %08x %08x %08x %08x %08x %08x; antes %p de %u bytes, %s\n", when, (const void *)block, (unsigned)w[0], (unsigned)w[1], (unsigned)w[2], (unsigned)w[3], (unsigned)w[4], (unsigned)w[5], (const void *)before, before ? (unsigned)block_size(before) : 0u, before && !(before->gc & FREE) && before->type ? before->type->name : "libre");
#ifdef GEKKO
        const uint32_t *sp = __builtin_frame_address(0); report("  ");
        for (int i = 0; i < 24 && sp && (uintptr_t)sp > 0x80000000u && !((uintptr_t)sp & 3); i++) { sp = (const uint32_t *)(uintptr_t)sp[0]; if (sp) report(" %08x", (unsigned)sp[1]); }
        report("\n");
#endif
        return true;
    }
    return false;
}
/* Cuanto llega a usar la pila: en consola un desborde pisa datos sin avisar. */
static void trace_stack(void) {
    static size_t most; if (!stack_base) return;
    size_t depth = (size_t)((uint8_t *)stack_base - (uint8_t *)__builtin_frame_address(0));
    if (depth > most + 2048 && depth < (8u << 20)) { most = depth; report("pila %u bytes, base %p\n", (unsigned)depth, (void *)stack_base); }
}
static void trace_request(const DndType *type, size_t bytes) { report("pide %u de %s\n", (unsigned)bytes, type->name); }
#endif
#ifdef DND_GC_HISTOGRAM
/* QUIEN_PIDE: cuanto se pide de cada tipo y desde donde, mientras dnd_ask_on vale 1. */
bool dnd_ask_on; static struct { const void *key; uint32_t bytes, count; } asked[2][512];
static void ask_note(int t, const void *key, uint32_t bytes) { uint32_t i = ((uintptr_t)key >> 2) * 2654435761u >> 23; for (int n = 0; n < 512; n++, i = (i + 1) & 511) { if (asked[t][i].key && asked[t][i].key != key) continue; asked[t][i].key = key; asked[t][i].bytes += bytes; asked[t][i].count++; return; } }
void dnd_ask_report(void) {
    for (int t = 0; t < 2; t++) { uint64_t all = 0; for (int i = 0; i < 512; i++) all += asked[t][i].bytes; report("PEDIDO %s total %u KB\n", t ? "por lugar" : "por tipo", (unsigned)(all >> 10));
        for (int n = 0; n < 24; n++) { int b = -1; for (int i = 0; i < 512; i++) if (asked[t][i].bytes && (b < 0 || asked[t][i].bytes > asked[t][b].bytes)) b = i; if (b < 0) break;
            if (t) report("PIDE %08x %u KB %u veces\n", (unsigned)(uintptr_t)asked[t][b].key, (unsigned)(asked[t][b].bytes >> 10), (unsigned)asked[t][b].count); else report("PIDE %s %u KB %u veces\n", ((const DndType *)asked[t][b].key)->name, (unsigned)(asked[t][b].bytes >> 10), (unsigned)asked[t][b].count);
            asked[t][b].bytes = 0; } }
    memset(asked, 0, sizeof asked);
}
#endif
unsigned dnd_gc_stress_every = 1;
static void random_step(DndManagedHeap *heap);
#ifdef DND_GC_TIMES
extern void SYS_Report(const char *, ...);
#endif
#define LENT_MOST (1u << 20)
static size_t lent_since; /* lo que salio asi desde la ultima recoleccion */
static DndObject *allocate(DndManagedHeap *heap, const DndType *type, size_t bytes) {
    if (!heap || !type) return NULL;
#ifdef DND_GC_HISTOGRAM
    trace_stack(); { static unsigned n; if (++n % dnd_gc_check_every == 0) dnd_gc_check(heap, type->name); }
#endif
    if (bytes > INT32_MAX) {
        dnd_exception_throw(DND_EXCEPTION_OUT_OF_MEMORY, "Managed allocation size overflow.");
        return NULL;
    }
    bytes = align8(bytes < SMALLEST ? SMALLEST : bytes);
    static unsigned since;
    if (gc_stress && heap->blocks && ++since >= dnd_gc_stress_every) { since = 0; if (dnd_gc_stress_parts) random_step(heap); else dnd_gc_collect(heap, NULL); }
    use_heap(heap);
#ifdef DND_GC_HISTOGRAM
    if (0) { ask_note(0, type, (uint32_t)bytes); uint32_t *f = __builtin_frame_address(0); for (int i = 0; i < 2 && f; i++) f = (uint32_t *)f[0]; if (f && (f = (uint32_t *)f[0])) ask_note(1, (void *)(uintptr_t)f[1], (uint32_t)bytes); }
#endif
    const bool began = dnd_gc_marking;
    for (int attempt = 0; attempt < (began ? 3 : 2); attempt++) {
        /* El ultimo tramo del centro queda para los bloques grandes: los chicos entran en cualquier hueco, y un arreglo de
           cientos de KB (guardar la partida los pide) solo entra ahi. */
        const bool scarce = bytes < LARGE && heap->high - heap->used < heap->capacity / 24;
        const bool center = attempt || (!scarce && grown < heap->capacity / (dnd_gc_marking ? 5 : 12));
        DndObject *made = allocate_from_free(heap, type, bytes);
        for (int part = 0; !made && (part < 4 || scarce) && sweeping.on && bytes < LARGE; part++) {
            sweep_some(heap, 256); made = allocate_from_free(heap, type, bytes);
        }
        if (!made && center) made = allocate_from_center(heap, type, bytes);
        if (!made && sweeping.on) {
            finish_sweep(heap); made = allocate_from_free(heap, type, bytes);
            if (!made && center) made = allocate_from_center(heap, type, bytes);
        }
        if (made) return made;
        /* Recolectar por cada objeto chico no sirve: si se recolecto hace poco, se usan los huecos de la zona de los grandes. */
        if (bytes < LARGE && (bytes >= 256u || dnd_gc_marking || made_bytes < heap->capacity / 24) && heap->free_list && (made = from_list(&bins[BINS + 1], type, bytes))) return made;
        /* Un arreglo de unos KB que no encuentra hueco seguido, cuando para lo chico todavia sobra: recolectar por eso no junta casi nada.
           Sale de la memoria de imagenes y espera a la recoleccion que venga; con un tope, para no quitarles lugar a las imagenes. */
        if (bytes >= LARGE && !gc_stress && low_free > unusable + heap->capacity / 64 && lent_since + bytes <= LENT_MOST && (made = far_allocate(type, bytes))) { lent_since += bytes; return made; }
#ifdef DND_GC_TIMES
        SYS_Report("FALTA %u de %s, hecho %u, crecio %u, centro %u, marcando %d, huecos %u, costo %u, llevaba %u\n", (unsigned)bytes, type->name, (unsigned)made_bytes, (unsigned)grown, (unsigned)(heap->high - heap->used), dnd_gc_marking, (unsigned)low_free, (unsigned)mark_cost, (unsigned)mark_spent);
#endif
        if (dnd_gc_marking) {
            if (low_free > unusable && bytes < 256u) unusable = low_free;
            const uint64_t begin = gc_clock(); finish_mark(heap);
            mark_cost = mark_spent + (uint32_t)((gc_clock() - begin) / GC_TICKS(1));
        } else if (attempt + 1 < (began ? 3 : 2)) dnd_gc_collect(heap, NULL);
    }
    /* Ultimo recurso: un hueco de la otra zona. */
    DndObject *made = heap->free_list ? from_list(&bins[bytes < LARGE ? BINS + 1 : BINS], type, bytes) : NULL;
    if (made) return made;
#ifdef DND_GC_HISTOGRAM
    { extern void dnd_gc_histogram(DndManagedHeap *heap, int top); static bool told; if (!told) { told = true; dnd_gc_histogram(heap, 28); trace_request(type, bytes); } }
#endif
    if ((made = far_allocate(type, bytes))) return made;
#ifdef DND_GC_HISTOGRAM
    { extern void SYS_Report(const char *, ...) __attribute__((weak)); if (SYS_Report) SYS_Report("SIN LUGAR %u de %s, afuera %u\n", (unsigned)bytes, type->name, (unsigned)far_count); if (dnd_xna_report) dnd_xna_report(); { extern void analiza(DndManagedHeap *); static int una; if (!una++) analiza(heap); } dnd_gc_histogram(heap, 6); }
#endif
    dnd_exception_throw(DND_EXCEPTION_OUT_OF_MEMORY, "Managed heap exhausted.");
    return NULL;
}

void dnd_managed_heap_init(DndManagedHeap *heap, void *memory, size_t size) {
    heap->start = memory;
    heap->capacity = size;
    heap->used = 0;
    heap->high = size & ~(size_t)7;
    heap->blocks = NULL;
    heap->free_list = NULL;
    heap->collections = 0;
}

DndObject *dnd_object_new(DndManagedHeap *heap, const DndType *type) {
    if (!type) { dnd_exception_throw(DND_EXCEPTION_ARGUMENT, "Object type is null."); return NULL; }
    size_t size = type->instance_size < sizeof(DndObject) ? sizeof(DndObject) : type->instance_size;
    return allocate(heap, type, size);
}

/* Invalid UTF-8 sequences consume one byte and become U+FFFD. */
static uint32_t utf8_next(const unsigned char **cursor) {
    const unsigned char *p=*cursor;
    uint32_t c=*p++;
    if(c<0x80) { *cursor=p; return c; }
    uint32_t cp=0, min=0; int extra=0;
    if(c>=0xc2 && c<=0xdf) {cp=c&31u;min=0x80;extra=1;}
    else if(c>=0xe0 && c<=0xef) {cp=c&15u;min=0x800;extra=2;}
    else if(c>=0xf0 && c<=0xf4) {cp=c&7u;min=0x10000;extra=3;}
    else { *cursor=p;return 0xfffd; }
    const unsigned char *q=p;
    for(int i=0;i<extra;i++) {
        if(!*q || (*q&0xc0)!=0x80) { *cursor=p;return 0xfffd; }
        cp=(cp<<6)|(*q++&63u);
    }
    if(cp<min || cp>0x10ffff || (cp>=0xd800 && cp<=0xdfff)) { *cursor=p;return 0xfffd; }
    *cursor=q;return cp;
}
DndString *dnd_string_from_utf16(DndManagedHeap *heap,const uint16_t *chars,uint32_t length) {
    if(length>(UINT32_MAX-sizeof(DndString)-7u)/2u-1u){dnd_exception_throw(DND_EXCEPTION_OUT_OF_MEMORY,"String is too large.");return NULL;}
    DndString *s=(DndString*)allocate(heap,&DND_TYPE_STRING,sizeof(DndString)+((size_t)length+1)*2);
    if(s){s->length=length;if(length)memcpy(s->chars,chars,(size_t)length*2);s->chars[length]=0;}return s;
}
DndString *dnd_string_from_utf8(DndManagedHeap *heap, const char *text) {
    if(!text)return NULL;
    const unsigned char *p=(const unsigned char *)text;
    size_t units=0;
    while(*p) {uint32_t cp=utf8_next(&p);units+=cp>0xffff?2u:1u;}
    if (units > (UINT32_MAX - sizeof(DndString) - 7u) / sizeof(uint16_t) - 1u) {
        dnd_exception_throw(DND_EXCEPTION_OUT_OF_MEMORY, "UTF-16 string allocation size overflow.");
        return NULL;
    }
    DndString *result=(DndString *)allocate(heap,&DND_TYPE_STRING,sizeof(DndString)+(units+1)*sizeof(uint16_t));
    if(!result)return NULL;
    result->length=(uint32_t)units;
    p=(const unsigned char *)text;
    size_t i=0;
    while(*p) {
        uint32_t cp=utf8_next(&p);
        if(cp<=0xffff)result->chars[i++]=(uint16_t)cp;
        else {cp-=0x10000;result->chars[i++]=(uint16_t)(0xd800+(cp>>10));result->chars[i++]=(uint16_t)(0xdc00+(cp&1023));}
    }
    result->chars[i]=0;return result;
}

static DndString *string_from_ascii_buffer(DndManagedHeap *heap, const char *buffer, uint32_t length) {
    DndString *result=(DndString *)allocate(heap,&DND_TYPE_STRING,sizeof(DndString)+(size_t)(length+1)*sizeof(uint16_t));
    if (!result) return NULL;
    result->length=length;
    for(uint32_t i=0;i<length;i++) result->chars[i]=(uint8_t)buffer[i];
    result->chars[length]=0;
    return result;
}
DndString *dnd_string_from_u64(DndManagedHeap *heap, uint64_t value) {
    char buffer[21]; uint32_t p=21; do { buffer[--p]=(char)('0'+value%10); value/=10; } while(value);
    return string_from_ascii_buffer(heap,buffer+p,21-p);
}
DndString *dnd_string_from_i64(DndManagedHeap *heap, int64_t value) {
    char buffer[21]; uint32_t p=21; uint64_t magnitude=value<0?(uint64_t)(-(value+1))+1u:(uint64_t)value;
    do { buffer[--p]=(char)('0'+magnitude%10); magnitude/=10; } while(magnitude);
    if(value<0) buffer[--p]='-';
    return string_from_ascii_buffer(heap,buffer+p,21-p);
}
DndString *dnd_string_from_bool(DndManagedHeap *heap, bool value) {
    return string_from_ascii_buffer(heap,value?"True":"False",value?4u:5u);
}
DndString *dnd_string_from_char(DndManagedHeap *heap, uint16_t value) {
    DndString *result=(DndString *)allocate(heap,&DND_TYPE_STRING,sizeof(DndString)+2*sizeof(uint16_t));
    if (!result) return NULL;
    result->length=1;
    result->chars[0]=value;
    result->chars[1]=0;
    return result;
}

DndString *dnd_string_repeat(DndManagedHeap *heap,int character,int count) {
    if(count<0){dnd_exception_throw(DND_EXCEPTION_ARGUMENT_OUT_OF_RANGE,"Negative repeat count.");return NULL;}
    if((uint32_t)count>(UINT32_MAX-sizeof(DndString)-7u)/2u-1u){dnd_exception_throw(DND_EXCEPTION_OUT_OF_MEMORY,"String is too large.");return NULL;}
    DndString *s=(DndString*)allocate(heap,&DND_TYPE_STRING,sizeof(DndString)+((size_t)count+1)*2);
    if(s){s->length=(uint32_t)count;for(int i=0;i<count;i++)s->chars[i]=(uint16_t)character;s->chars[count]=0;}return s;
}

DndString *dnd_string_concat(DndManagedHeap *heap, const DndString *a, const DndString *b) {
    uint32_t a_length = a ? a->length : 0;
    uint32_t b_length = b ? b->length : 0;
    if (a_length > UINT32_MAX - b_length ||
        (uint64_t)a_length + b_length > (UINT32_MAX - sizeof(DndString) - 7u) / sizeof(uint16_t) - 1u) {
        dnd_exception_throw(DND_EXCEPTION_OUT_OF_MEMORY, "String concatenation size overflow.");
        return NULL;
    }
    /* Allocation may collect: keep both input strings alive while it runs. */
    DndObject *left_root = (DndObject *)a, *right_root = (DndObject *)b;
    DndObject **root_slots[] = { &left_root, &right_root };
    DndGcFrame roots;
    dnd_gc_frame_push(&roots, root_slots, 2);
    DndString *string = (DndString *)allocate(heap, &DND_TYPE_STRING,
        sizeof(DndString) + ((size_t)a_length + b_length + 1) * sizeof(uint16_t));
    dnd_gc_frame_pop(&roots);
    if (!string) return NULL;
    string->length = a_length + b_length;
    if (a) memcpy(string->chars, a->chars, (size_t)a_length * sizeof(uint16_t));
    if (b) memcpy(string->chars + a_length, b->chars, (size_t)b_length * sizeof(uint16_t));
    string->chars[string->length] = 0;
    return string;
}

bool dnd_string_equals(const DndString *a, const DndString *b) {
    if (a == b) return true;
    if (!a || !b || a->length != b->length) return false;
    return memcmp(a->chars, b->chars, (size_t)a->length * sizeof(uint16_t)) == 0;
}

uint16_t dnd_string_char_at(const DndString *value, int32_t index) {
    if (!value) { dnd_exception_throw(DND_EXCEPTION_NULL_REFERENCE, "String is null."); return 0; }
    if (index < 0 || (uint32_t)index >= value->length) { dnd_exception_throw(DND_EXCEPTION_INDEX_OUT_OF_RANGE, "String index out of range."); return 0; }
    return value->chars[index];
}

bool dnd_string_starts_with(const DndString *value, const DndString *prefix) {
    if (!value) { dnd_exception_throw(DND_EXCEPTION_NULL_REFERENCE, "String is null."); return false; }
    if (!prefix) { dnd_exception_throw(DND_EXCEPTION_ARGUMENT_NULL, "Prefix is null."); return false; }
    return prefix->length <= value->length && memcmp(value->chars, prefix->chars, (size_t)prefix->length * sizeof(uint16_t)) == 0;
}

bool dnd_string_ends_with(const DndString *value, const DndString *suffix) {
    if (!value) { dnd_exception_throw(DND_EXCEPTION_NULL_REFERENCE, "String is null."); return false; }
    if (!suffix) { dnd_exception_throw(DND_EXCEPTION_ARGUMENT_NULL, "Suffix is null."); return false; }
    return suffix->length <= value->length && memcmp(value->chars + value->length - suffix->length, suffix->chars, (size_t)suffix->length * sizeof(uint16_t)) == 0;
}

int32_t dnd_string_index_of(const DndString *value, const DndString *needle) {
    if (!value) { dnd_exception_throw(DND_EXCEPTION_NULL_REFERENCE, "String is null."); return -1; }
    if (!needle) { dnd_exception_throw(DND_EXCEPTION_ARGUMENT_NULL, "Search string is null."); return -1; }
    if (needle->length == 0) return 0;
    if (needle->length > value->length) return -1;
    uint32_t last = value->length - needle->length;
    const uint16_t first = needle->chars[0];
    for (uint32_t i = 0; i <= last; i++) {
        if (value->chars[i] != first) continue;
        if (needle->length == 1 || memcmp(value->chars + i + 1, needle->chars + 1,
            (size_t)(needle->length - 1) * sizeof(uint16_t)) == 0) return (int32_t)i;
    }
    return -1;
}

DndString *dnd_string_substring_from(DndManagedHeap *heap,const DndString *value,int32_t start){
    if(!value){dnd_exception_throw(DND_EXCEPTION_NULL_REFERENCE,"String is null.");return NULL;}
    if(start<0||(uint32_t)start>value->length){dnd_exception_throw(DND_EXCEPTION_ARGUMENT_OUT_OF_RANGE,"Substring range is invalid.");return NULL;}
    return dnd_string_substring(heap,value,start,(int32_t)(value->length-(uint32_t)start));
}

DndString *dnd_string_substring(DndManagedHeap *heap, const DndString *value, int32_t start, int32_t length) {
    if (!value) { dnd_exception_throw(DND_EXCEPTION_NULL_REFERENCE, "String is null."); return NULL; }
    if (start < 0 || length < 0 || (uint32_t)start > value->length || (uint32_t)length > value->length - (uint32_t)start) {
        dnd_exception_throw(DND_EXCEPTION_ARGUMENT_OUT_OF_RANGE, "Substring range is invalid."); return NULL;
    }
    /* Collection during allocation must not reclaim the source string. */
    DndObject *source_root = (DndObject *)value;
    DndObject **root_slots[] = { &source_root };
    DndGcFrame roots;
    dnd_gc_frame_push(&roots, root_slots, 1);
    DndString *result = (DndString *)allocate(heap, &DND_TYPE_STRING, sizeof(DndString) + ((size_t)length + 1) * sizeof(uint16_t));
    dnd_gc_frame_pop(&roots);
    if (!result) return NULL;
    result->length = (uint32_t)length;
    if (length) memcpy(result->chars, value->chars + start, (size_t)length * sizeof(uint16_t));
    result->chars[length] = 0;
    return result;
}

/* Leer un mapa o volver a pintar al personaje pide por un rato un bloque de cientos de KB, y con el monton casi lleno no hay
   un hueco asi de grande. Mientras esto esta pedido, ese arreglo sale de la memoria comun (de las imagenes si hace falta) y se
   suelta al terminar. Con size 4, un segundo pedido igual reusa el primero: quien lo pide ya no usa el anterior. */
void *dnd_xna_lend(size_t bytes) __attribute__((weak)); void dnd_xna_lend_end(void *block) __attribute__((weak));
static struct { DndArray *array; uint32_t size; } outside[4]; static int outside_depth;
void dnd_outside_begin(uint32_t size) { if (outside_depth++ < 4) { outside[outside_depth - 1].array = NULL; outside[outside_depth - 1].size = size; } }
void dnd_outside_end(void) { if (outside_depth-- <= 4) { if (dnd_xna_lend_end) dnd_xna_lend_end(outside[outside_depth].array); else free(outside[outside_depth].array); outside[outside_depth].array = NULL; } }
static DndArray *outside_array(uint32_t length, uint32_t size) {
    if (!outside_depth || outside_depth > 4 || outside[outside_depth - 1].size != size || (size_t)length * size < 32768) return NULL;
    DndArray *array = outside[outside_depth - 1].array; const size_t bytes = (sizeof(DndArray) + (size_t)length * size + 31) & ~(size_t)31;
    if (array && (size != 4 || array->length != length)) return NULL;
    if (!array) array = dnd_xna_lend ? dnd_xna_lend(bytes) : malloc(bytes);
    if (!array) return NULL;
    memset(array, 0, bytes); array->object.type = &DND_TYPE_ARRAY; return outside[outside_depth - 1].array = array;
}
DndArray *dnd_managed_array_new_typed(DndManagedHeap *heap, uint32_t length,
    uint32_t element_size, const DndType *element_type, bool references) {
    if (references && element_size != sizeof(DndObject *)) {
        dnd_exception_throw(DND_EXCEPTION_ARGUMENT, "Reference array element size must match pointer size.");
        return NULL;
    }
    if (element_size == 0 && length != 0) {
        dnd_exception_throw(DND_EXCEPTION_ARGUMENT, "Nonempty array requires a nonzero element size.");
        return NULL;
    }
    if (element_size && ((size_t)length > (SIZE_MAX - sizeof(DndArray)) / element_size ||
        (size_t)length > (UINT32_MAX - sizeof(DndArray) - 7u) / element_size)) {
        dnd_exception_throw(DND_EXCEPTION_OUT_OF_MEMORY, "Array size overflow.");
        return NULL;
    }
    /* Las listas y diccionarios vacios piden arreglos de largo cero por decenas de miles: comparten uno por tipo. */
    static DndArray empties[512];
    DndArray *array = NULL;
    if (!length && element_type)
        for (uint32_t n = 0, at = (uint32_t)((uintptr_t)element_type >> 3) * 31u; n < 8 && !array; n++) {
            DndArray *one = &empties[(at + n) & 511u];
            if (one->element_type == element_type && one->element_size == element_size) return one;
            if (!one->element_type) { array = one; array->object.type = &DND_TYPE_ARRAY; }
        }
    if (!array && !references) array = outside_array(length, element_size);
    if (!array) array = (DndArray *)allocate(heap, &DND_TYPE_ARRAY,
        sizeof(DndArray) + (size_t)length * element_size);
    if (!array) return NULL;
    array->length = length;
    array->element_size = element_size;
    array->element_type = element_type;
    array->elements_are_references = references ? 1 : 0;
    return array;
}

/* reserved[0]==0 denotes a vector. Shaped arrays append pairs of lower bound
 * and length after their aligned payload, keeping vectors' ABI/footprint intact. */
#define TILES_PACKED 0x5Au /* reserved[1]: el arreglo de casillas esta comprimido, ver tile_encode */
static int32_t *array_shape(DndArray *array) {
    if (array->reserved[1] == TILES_PACKED) return (int32_t *)(void *)(array->data + 16);
    size_t bytes=(size_t)array->length*array->element_size;
    return (int32_t*)(void*)(array->data+((bytes+3u)&~(size_t)3u));
}
int32_t dnd_array_rank(DndArray *array) {
    if(!array){dnd_exception_throw(DND_EXCEPTION_NULL_REFERENCE,"Array is null.");return 0;}
    return array->reserved[0]?array->reserved[0]:1;
}
DndArray *dnd_managed_array_new_shaped(DndManagedHeap *heap,uint32_t rank,const int32_t *dimensions,bool bounds,uint32_t element_size,const DndType *element_type,bool references) {
    if(!rank||rank>32||!dimensions||!element_size||(references&&element_size!=sizeof(DndObject*))) {
        dnd_exception_throw(DND_EXCEPTION_ARGUMENT,"Invalid array shape or element layout.");return NULL;
    }
    uint64_t length=1;
    for(uint32_t i=0;i<rank;i++){
        int32_t size=dimensions[bounds?i*2+1:i];int32_t lower=bounds?dimensions[i*2]:0;
        if(size<0){dnd_exception_throw(DND_EXCEPTION_OVERFLOW,"Negative array length.");return NULL;}
        if(size>0&&(int64_t)lower+size-1>INT32_MAX){dnd_exception_throw(DND_EXCEPTION_ARGUMENT,"Array upper bound overflow.");return NULL;}
        length*=(uint32_t)size;if(length>INT32_MAX){dnd_exception_throw(DND_EXCEPTION_OUT_OF_MEMORY,"Array size overflow.");return NULL;}
    }
    uint64_t bytes=(length*element_size+3u)&~UINT64_C(3);uint64_t total=sizeof(DndArray)+bytes+rank*8u;
    if(total>UINT32_MAX-7u||total>SIZE_MAX){dnd_exception_throw(DND_EXCEPTION_OUT_OF_MEMORY,"Array size overflow.");return NULL;}
    DndArray *array=(DndArray*)allocate(heap,&DND_TYPE_ARRAY,(size_t)total);if(!array)return NULL;
    array->length=(uint32_t)length;array->element_size=element_size;array->element_type=element_type;array->elements_are_references=references?1:0;array->reserved[0]=(uint8_t)rank;
    int32_t *shape=array_shape(array);for(uint32_t i=0;i<rank;i++){shape[i*2]=bounds?dimensions[i*2]:0;shape[i*2+1]=dimensions[bounds?i*2+1:i];}return array;
}
DndArray *dnd_array_type_test(DndObject *object, uint32_t rank, bool vector,
    uint32_t element_size, const DndType *element_type, bool references, bool throw_on_failure) {
    if (!object) return NULL;
    if (object->type == &DND_TYPE_ARRAY) {
        DndArray *array = (DndArray *)object;
        bool same_shape = (uint32_t)dnd_array_rank(array) == rank &&
            (array->reserved[0] == 0) == vector;
        bool same_element = array->element_size == element_size &&
            (array->elements_are_references != 0) == references &&
            (references ? dnd_type_is_assignable_from(element_type, array->element_type) :
                element_type == array->element_type);
        if (same_shape && same_element) return array;
    }
    if (throw_on_failure) dnd_exception_throw(DND_EXCEPTION_INVALID_CAST, "Invalid array cast.");
    return NULL;
}

/* Array.Clone is shallow: copy the element layout, payload and shape, but
 * allocate a fresh object header so identity and GC state remain independent. */
DndArray *dnd_array_clone(DndManagedHeap *heap, DndArray *source) {
    if (!source) {
        dnd_exception_throw(DND_EXCEPTION_NULL_REFERENCE, "Array is null.");
        return NULL;
    }
    size_t payload = (size_t)source->length * source->element_size;
    if (source->reserved[0])
        payload = ((payload + 3u) & ~(size_t)3u) + source->reserved[0] * 8u;
    size_t bytes = sizeof(DndArray) + payload;
    DndObject *root = (DndObject *)source;
    DndObject **slots[] = { &root };
    /* This root lives for one synchronous allocation, like the other native
     * array helpers. Use the active frame stack rather than the persistent
     * registration list (which GCC diagnoses as an escaping local address). */
    DndGcFrame frame;
    dnd_gc_frame_push(&frame, slots, 1);
    DndArray *copy = (DndArray *)allocate(heap, &DND_TYPE_ARRAY, bytes);
    if (copy)
        memcpy((uint8_t *)copy + sizeof(DndObject),
            (uint8_t *)root + sizeof(DndObject), bytes - sizeof(DndObject));
    dnd_gc_frame_pop(&frame);
    return copy;
}

/* Los mapas tienen cientos de miles de casilleros fijos (xTile.StaticTile, 32 bytes en Wii) y casi todos solo dicen que dibujo va.
   Al recolectar, los que nadie mas tiene y no llevan propiedades pasan a ser un numero dentro del propio arreglo; cuando
   alguien pide el casillero se vuelve a armar el objeto y queda en su lugar, asi que el programa no nota la diferencia.
   Numero: bit 0 en 1, bit 1 mezcla, 13 bits de dibujo, 17 bits de grupo (capa, hoja, id). */
extern DndManagedHeap *dnd_value_heap __attribute__((weak));
typedef struct DndTileLayout { const DndType *tile, *element; uint32_t id, properties, layer, sheet, index, blend; } DndTileLayout;
extern const DndTileLayout dnd_tile_layout __attribute__((weak));
#define TILE_GROUPS 4096u
static struct { DndObject *layer, *sheet, *id; bool used; } tile_group[TILE_GROUPS];
static bool tile_array(const DndArray *array) {
    return &dnd_tile_layout && array->element_type == dnd_tile_layout.element && array->elements_are_references && array->reserved[0];
}
void dnd_ref_set(void *slot, intptr_t value) {
    if (dnd_gc_marking) dnd_gc_shade(slot, sizeof(value));
    memcpy(slot, &value, sizeof(value));
}
void dnd_struct_set(void *to, const void *from, size_t bytes) {
    if (dnd_gc_marking) dnd_gc_shade(to, bytes);
    memmove(to, from, bytes);
}
void dnd_struct_clear(void *to, size_t bytes) {
    if (dnd_gc_marking) dnd_gc_shade(to, bytes);
    memset(to, 0, bytes);
}
/* Casillas de los mapas que no se estan usando: data = [lugar][paginas][palabras aparte][lugar que falta], forma, tabla de paginas y despues palabras. Una palabra es
   un casillero numero (bit 0), un objeto (multiplo de 8) o una repeticion: veces << 3 | vacio << 2 | 2, seguida del valor si no es vacio.
   Al tocar un casillero se abre una copia de su pagina (menos de 2 KB); la recoleccion completa siguiente la vuelve a cerrar.
   Las ultimas abiertas no se cierran, para no abrir y cerrar sin fin cuando queda poco lugar. */
#define TILES_HEAD 8u
#define TILES_PAGE 496u
#define TILES_OPEN 48u
typedef struct { DndArray *open; uint32_t at; } TilePage; /* la tabla tiene una entrada mas, con el final */
static uint32_t tiles_turn;
static uint32_t *tile_words(DndArray *array) { return (uint32_t *)(void *)array->data; }
static TilePage *tile_pages(DndArray *array) { return (TilePage *)(void *)(tile_words(array) + TILES_HEAD); }
static DndArray *tile_apart(DndArray *array) { DndArray *apart; memcpy(&apart, tile_words(array) + 2, sizeof(apart)); return apart; }
static uint32_t *tile_codes(DndArray *array) { DndArray *apart = tile_apart(array); if (apart) return tile_words(apart); return (uint32_t *)(void *)(tile_pages(array) + tile_words(array)[1] + 1u); }
static uint32_t tile_page_count(const DndArray *array) { return (array->length + TILES_PAGE - 1u) / TILES_PAGE; }
static uint32_t tile_page_cells(const DndArray *array, uint32_t page) { const uint32_t left = array->length - page * TILES_PAGE; return left < TILES_PAGE ? left : TILES_PAGE; }
static uint32_t tile_encode(const uint32_t *from, uint32_t n, uint32_t *to) { /* to NULL: solo cuenta. Puede ser el mismo lugar. */
    uint32_t out = 0;
    for (uint32_t i = 0; i < n;) {
        const uint32_t value = from[i]; uint32_t end = i + 1; while (end < n && from[end] == value) end++;
        const uint32_t times = end - i; i = end;
        if (!value) { if (to) to[out] = times << 3 | 6u; out++; }
        else if (times > 2) { if (to) { to[out] = times << 3 | 2u; to[out + 1] = value; } out += 2; }
        else for (uint32_t t = 0; t < times; t++, out++) if (to) to[out] = value;
    }
    return out;
}
static void tile_decode(const uint32_t *from, uint32_t used, uint32_t *to, uint32_t n) {
    uint32_t at = 0;
    for (uint32_t i = 0; i < used && at < n; i++) {
        uint32_t value = from[i], times = 1;
        if ((value & 7u) == 2u) { times = value >> 3; value = from[++i]; } else if ((value & 7u) == 6u) { times = value >> 3; value = 0; }
        while (times-- && at < n) to[at++] = value;
    }
}
/* Lo que hay que recorrer de una pagina: su copia abierta o sus palabras comprimidas. Sin comprimir, la pagina 0 es todo el arreglo. */
static uint32_t *tile_content(DndArray *array, uint32_t page, uint32_t *count) {
    if (array->reserved[1] != TILES_PACKED) { *count = array->length; return tile_words(array); }
    TilePage *p = tile_pages(array) + page; if (p->open) { *count = tile_page_cells(array, page); return tile_words(p->open); }
    *count = p[1].at - p->at; return tile_codes(array) + p->at;
}
/* Un mapa que se cerro a medio cargar no tiene lugar para lo que se agrego despues: sus palabras pasan a un bloque mas grande.
   Al recolectar no se puede pedir memoria, asi que se anota y se hace al tocar la proxima casilla. */
#define TILES_TIGHT 64u
static DndArray *tiles_tight[TILES_TIGHT]; static uint32_t tiles_tight_count; uint32_t dnd_tiles_moved;
static void tile_widen(void) {
    DndArray *volatile array = tiles_tight[--tiles_tight_count]; const uint32_t room = tile_words(array)[3];
    if (room <= tile_words(array)[0]) return;
    DndArray *apart = dnd_managed_array_new(dnd_value_heap, room, 4u); if (!apart) return;
    memcpy(tile_words(apart), tile_codes(array), tile_pages(array)[tile_words(array)[1]].at * 4u);
    memcpy(tile_words(array) + 2, &apart, sizeof(apart)); tile_words(array)[0] = room; tile_words(array)[3] = 0; dnd_tiles_moved++;
}
static uint32_t *tile_cell(DndArray *array, uint32_t index) {
    if (tiles_tight_count) tile_widen();
    if (array->reserved[1] != TILES_PACKED) return tile_words(array) + index;
    const uint32_t page = index / TILES_PAGE; TilePage *p = tile_pages(array) + page;
    if (!p->open) {
        const uint32_t cells = tile_page_cells(array, page); DndArray *open = dnd_managed_array_new(dnd_value_heap, cells + 1u, 4u); if (!open) return NULL;
        tile_decode(tile_codes(array) + p->at, p[1].at - p->at, tile_words(open), cells); tile_words(open)[cells] = ++tiles_turn; p->open = open;
    }
    return tile_words(p->open) + index % TILES_PAGE;
}
static void *tile_slot(DndArray *array, uint32_t index) {
    uint32_t *cell = tile_cell(array, index); if (!cell || !(*cell & 1u)) return cell;
    DndObject *volatile made = dnd_object_new(dnd_value_heap, dnd_tile_layout.tile); if (!made) return NULL;
    cell = tile_cell(array, index); if (!cell) return NULL; /* pedir memoria pudo recolectar y cerrar la pagina */
    const uint32_t raw = *cell, group = raw >> 15; const int32_t tile = (int32_t)((raw >> 2) & 0x1FFFu), blend = (int32_t)((raw >> 1) & 1u);
    DndObject *object = made; uint8_t *to = (uint8_t *)object;
    memcpy(to + dnd_tile_layout.layer, &tile_group[group].layer, sizeof(void *)); memcpy(to + dnd_tile_layout.sheet, &tile_group[group].sheet, sizeof(void *));
    memcpy(to + dnd_tile_layout.id, &tile_group[group].id, sizeof(void *)); memcpy(to + dnd_tile_layout.index, &tile, 4); memcpy(to + dnd_tile_layout.blend, &blend, 4);
    memcpy(cell, &object, sizeof(object)); return cell;
}
void *dnd_array_shaped_at(DndArray *array,uint32_t rank,const int32_t *indices) {
    if(!array){dnd_exception_throw(DND_EXCEPTION_NULL_REFERENCE,"Array is null.");return NULL;}
    if(!indices||rank!=(uint32_t)dnd_array_rank(array)){dnd_exception_throw(DND_EXCEPTION_ARGUMENT,"Array rank mismatch.");return NULL;}
    uint32_t offset=0;int32_t *shape=array->reserved[0]?array_shape(array):NULL;
    for(uint32_t i=0;i<rank;i++){
        int64_t index=(int64_t)indices[i]-(shape?shape[i*2]:0);uint32_t length=shape?(uint32_t)shape[i*2+1]:array->length;
        if(index<0||(uint64_t)index>=length){dnd_exception_throw(DND_EXCEPTION_INDEX_OUT_OF_RANGE,"Array index out of bounds.");return NULL;}
        offset=offset*length+(uint32_t)index;
    }
    return tile_array(array)?tile_slot(array,offset):array->data+(size_t)offset*array->element_size;
}

void *dnd_array_shaped_reference_address(DndArray *array,uint32_t rank,const int32_t *indices,const DndType *exact_type) {
    void *address=dnd_array_shaped_at(array,rank,indices);if(!address)return NULL;
    if(!array->elements_are_references||array->element_type!=exact_type){dnd_exception_throw(DND_EXCEPTION_INVALID_CAST,"Writable array reference requires the exact element type.");return NULL;}
    return address;
}
bool dnd_array_shaped_store_ref(DndArray *array,uint32_t rank,const int32_t *indices,DndObject *value) {
    void *address=dnd_array_shaped_at(array,rank,indices);if(!address)return false;
    if(array->reserved[1]==TILES_PACKED){
        if(value&&!dnd_type_is_assignable_from(array->element_type,value->type)){dnd_exception_throw(DND_EXCEPTION_INVALID_CAST,"Array element type mismatch.");return false;}
        dnd_ref_set(address,(intptr_t)value);return true;
    }
    return dnd_array_store_ref(array,(uint32_t)(((uint8_t*)address-array->data)/array->element_size),value);
}

DndArray *dnd_managed_array_new(DndManagedHeap *heap, uint32_t length, uint32_t element_size) {
    return dnd_managed_array_new_typed(heap, length, element_size, NULL, false);
}

void *dnd_managed_array_at(DndArray *array, uint32_t index) {
    if (!array) {
        dnd_exception_throw(DND_EXCEPTION_NULL_REFERENCE, "Array is null.");
        return NULL;
    }
    if (index >= array->length) {
        dnd_exception_throw(DND_EXCEPTION_INDEX_OUT_OF_RANGE, "Array index out of range.");
        return NULL;
    }
    return array->reserved[0] && tile_array(array) ? tile_slot(array, index) : array->data + (size_t)index * array->element_size;
}

void *dnd_array_element_address(DndArray *array, uint32_t index) { return dnd_managed_array_at(array, index); }

uint32_t dnd_array_length(DndArray *array) {
    if (!array) {
        dnd_exception_throw(DND_EXCEPTION_NULL_REFERENCE, "Array is null.");
        return 0;
    }
    return array->length;
}

uint64_t dnd_array_load_scalar(DndArray *array, uint32_t index, uint32_t size, bool sign_extend) {
    if (array && array->elements_are_references) {
        dnd_exception_throw(DND_EXCEPTION_INVALID_CAST, "Cannot read object references as scalar values.");
        return 0;
    }
    void *address = dnd_managed_array_at(array, index);
    if (!address || size == 0 || size > 8 || size > array->element_size) return 0;
    switch (size) {
        case 1: { uint8_t v; memcpy(&v, address, 1); return sign_extend ? (uint64_t)(int64_t)(int8_t)v : v; }
        case 2: { uint16_t v; memcpy(&v, address, 2); return sign_extend ? (uint64_t)(int64_t)(int16_t)v : v; }
        case 4: { uint32_t v; memcpy(&v, address, 4); return sign_extend ? (uint64_t)(int64_t)(int32_t)v : v; }
        case 8: { uint64_t v; memcpy(&v, address, 8); return v; }
        default: return 0;
    }
}

int32_t dnd_array_load_i32(DndArray *array, uint32_t index) {
    return (int32_t)dnd_array_load_scalar(array, index, 4u, true);
}

DndObject *dnd_array_load_ref(DndArray *array, uint32_t index) {
    if (array && !array->elements_are_references) {
        dnd_exception_throw(DND_EXCEPTION_INVALID_CAST, "Cannot read scalar values as object references.");
        return NULL;
    }
    void *address = dnd_managed_array_at(array, index);
    return address ? *(DndObject **)address : NULL;
}

bool dnd_array_store_scalar(DndArray *array, uint32_t index, uint64_t value, uint32_t size) {
    if (array && array->elements_are_references) {
        dnd_exception_throw(DND_EXCEPTION_INVALID_CAST, "Cannot overwrite object references with scalar values.");
        return false;
    }
    void *address = dnd_managed_array_at(array, index);
    if (!address || size == 0 || size > 8 || size > array->element_size) return false;
    switch (size) {
        case 1: { uint8_t v = (uint8_t)value; memcpy(address, &v, 1); break; }
        case 2: { uint16_t v = (uint16_t)value; memcpy(address, &v, 2); break; }
        case 4: { uint32_t v = (uint32_t)value; memcpy(address, &v, 4); break; }
        case 8: { uint64_t v = value; memcpy(address, &v, 8); break; }
        default: return false;
    }
    return true;
}

bool dnd_array_store_i32(DndArray *array, uint32_t index, int32_t value) {
    return dnd_array_store_scalar(array, index, (uint32_t)value, 4u);
}

bool dnd_array_store_ref(DndArray *array, uint32_t index, DndObject *value) {
    if (array && !array->elements_are_references) {
        dnd_exception_throw(DND_EXCEPTION_INVALID_CAST, "Cannot store object reference in scalar array.");
        return false;
    }
    void *address = dnd_managed_array_at(array, index);
    if (!address) return false;
    if (value && array->element_type && !dnd_type_is_assignable_from(array->element_type, value->type)) {
        dnd_exception_throw(DND_EXCEPTION_INVALID_CAST, "Array element type mismatch.");
        return false;
    }
    dnd_ref_set(address, (intptr_t)value);
    return true;
}

int64_t dnd_array_long_length(DndArray *array) { return (int64_t)dnd_array_length(array); }

static bool dnd_array_dimension_ok(DndArray *array, int32_t dimension) {
    if (!array) { dnd_exception_throw(DND_EXCEPTION_NULL_REFERENCE, "Array is null."); return false; }
    if (dimension < 0 || dimension >= dnd_array_rank(array)) { dnd_exception_throw(DND_EXCEPTION_INDEX_OUT_OF_RANGE, "Array dimension out of range."); return false; }
    return true;
}

int32_t dnd_array_get_length(DndArray *array, int32_t dimension) {
    return dnd_array_dimension_ok(array, dimension) ? (array->reserved[0]?array_shape(array)[dimension*2+1]:(int32_t)array->length) : 0;
}

int32_t dnd_array_get_lower_bound(DndArray *array, int32_t dimension) {
    return dnd_array_dimension_ok(array, dimension) && array->reserved[0]?array_shape(array)[dimension*2]:0;
}

int32_t dnd_array_get_upper_bound(DndArray *array, int32_t dimension) {
    if(!dnd_array_dimension_ok(array,dimension))return -1;
    return (int32_t)((uint32_t)dnd_array_get_lower_bound(array,dimension)+(uint32_t)dnd_array_get_length(array,dimension)-1u);
}

static bool array_has_references(const DndArray *array) {
    return array->elements_are_references || !array->element_type || array->element_type->reference_count;
}
bool dnd_array_clear(DndArray *array, int32_t index, int32_t length) {
    if (!array) { dnd_exception_throw(DND_EXCEPTION_NULL_REFERENCE, "Array is null."); return false; }
    if (index < 0 || length < 0 || (uint32_t)index > array->length || (uint32_t)length > array->length - (uint32_t)index) {
        dnd_exception_throw(DND_EXCEPTION_ARGUMENT, "Array range out of bounds."); return false;
    }
    dnd_struct_clear(array->data + (size_t)(uint32_t)index * array->element_size, array_has_references(array) ? (size_t)(uint32_t)length * array->element_size : 0);
    memset(array->data + (size_t)(uint32_t)index * array->element_size, 0, (size_t)(uint32_t)length * array->element_size);
    return true;
}

bool dnd_array_copy(DndArray *source, int32_t source_index, DndArray *destination, int32_t destination_index, int32_t length) {
    if (!source || !destination) { dnd_exception_throw(DND_EXCEPTION_ARGUMENT, "Array is null."); return false; }
    if (source_index < 0 || destination_index < 0 || length < 0 ||
        (uint32_t)source_index > source->length || (uint32_t)length > source->length - (uint32_t)source_index ||
        (uint32_t)destination_index > destination->length || (uint32_t)length > destination->length - (uint32_t)destination_index ||
        source->element_size != destination->element_size) {
        dnd_exception_throw(DND_EXCEPTION_ARGUMENT, "Array copy range or element size mismatch."); return false;
    }
    if (source->elements_are_references && destination->elements_are_references && destination->element_type) {
        for (int32_t i = 0; i < length; i++) {
            DndObject *value = *(DndObject **)(source->data + (size_t)(source_index + i) * source->element_size);
            if (value && !dnd_type_is_assignable_from(destination->element_type, value->type)) {
                dnd_exception_throw(DND_EXCEPTION_INVALID_CAST, "Array element type mismatch."); return false;
            }
        }
    } else if (source->elements_are_references != destination->elements_are_references) {
        dnd_exception_throw(DND_EXCEPTION_INVALID_CAST, "Array element type mismatch."); return false;
    }
    if (dnd_gc_marking && array_has_references(destination)) dnd_gc_shade(destination->data + (size_t)(uint32_t)destination_index * destination->element_size, (size_t)(uint32_t)length * destination->element_size);
    memmove(destination->data + (size_t)(uint32_t)destination_index * destination->element_size,
            source->data + (size_t)(uint32_t)source_index * source->element_size,
            (size_t)(uint32_t)length * source->element_size);
    return true;
}

int32_t dnd_array_index_of(DndArray *array, uint64_t value, uint32_t size, bool reference, int32_t start, int32_t count) {
    if (!array) { dnd_exception_throw(DND_EXCEPTION_ARGUMENT, "Array is null."); return -1; }
    if (start < 0 || count < 0 || (uint32_t)start > array->length || (uint32_t)count > array->length - (uint32_t)start) {
        dnd_exception_throw(DND_EXCEPTION_ARGUMENT, "Array search range out of bounds."); return -1;
    }
    if (reference) {
        DndObject *needle = (DndObject *)(uintptr_t)value;
        for (int32_t i = 0; i < count; i++)
            if (*(DndObject **)(array->data + (size_t)(start + i) * array->element_size) == needle) return start + i;
        return -1;
    }
    if (size == 0 || size > 8 || size > array->element_size) return -1;
    uint8_t needle[8] = {0};
    switch (size) {
        case 1: { uint8_t v=(uint8_t)value; memcpy(needle,&v,1); break; }
        case 2: { uint16_t v=(uint16_t)value; memcpy(needle,&v,2); break; }
        case 4: { uint32_t v=(uint32_t)value; memcpy(needle,&v,4); break; }
        case 8: { uint64_t v=value; memcpy(needle,&v,8); break; }
        default: return -1;
    }
    for (int32_t i = 0; i < count; i++)
        if (memcmp(array->data + (size_t)(start + i) * array->element_size, needle, size) == 0) return start + i;
    return -1;
}

bool dnd_type_is_assignable_from(const DndType *target, const DndType *actual) {
    if (!target || !actual) return false;
    if (actual == &DND_TYPE_DELEGATE && target->base_type == actual) return true; /* los delegados no guardan su tipo exacto */
    for (const DndType *type = actual; type; type = type->base_type)
        if (type == target) return true;
    for (const DndType *type = actual; type; type = type->base_type)
        for (uint16_t i = 0; i < type->interface_count; i++)
            if (type->interfaces[i] == target) return true;
    return false;
}

DndObject *dnd_isinst(DndObject *object, const DndType *target) {
    return object && dnd_type_is_assignable_from(target, object->type) ? object : NULL;
}

bool dnd_require_object(const DndObject *object) {
    if (object) return true;
    dnd_exception_throw(DND_EXCEPTION_NULL_REFERENCE, "Object reference is null.");
    return false;
}

DndObject *dnd_cast(DndObject *object, const DndType *target) {
    if (!object) return NULL;
    if (dnd_type_is_assignable_from(target, object->type)) return object;
    static char text[200]; snprintf(text, sizeof(text), "%s no es %s", object->type->name, target->name);
    dnd_exception_throw(DND_EXCEPTION_INVALID_CAST, text);
    return NULL;
}

DndObject *dnd_box_i32(DndManagedHeap *heap, int32_t value) {
    DndBoxedInt32 *boxed = (DndBoxedInt32 *)dnd_object_new(heap, &DND_TYPE_BOXED_INT32);
    if (boxed) boxed->value = value;
    return (DndObject *)boxed;
}

int32_t dnd_unbox_i32(DndObject *object) {
    if (!object) {
        dnd_exception_throw(DND_EXCEPTION_NULL_REFERENCE, "Cannot unbox null.");
        return 0;
    }
    if (object->type != &DND_TYPE_BOXED_INT32) {
        dnd_exception_throw(DND_EXCEPTION_INVALID_CAST, "Boxed value is not System.Int32.");
        return 0;
    }
    return ((DndBoxedInt32 *)object)->value;
}

DndObject *dnd_box_scalar(DndManagedHeap *heap, const DndType *type, uint64_t value, uint32_t size) {
    if (!type || size == 0 || size > 8) { dnd_exception_throw(DND_EXCEPTION_ARGUMENT, "Unsupported scalar box size."); return NULL; }
    DndObject *object = allocate(heap, type, sizeof(DndObject) + size);
    if (!object) return NULL;
    void *payload=(uint8_t*)object+sizeof(DndObject);
    switch(size){case 1:{uint8_t v=(uint8_t)value;memcpy(payload,&v,1);break;}case 2:{uint16_t v=(uint16_t)value;memcpy(payload,&v,2);break;}case 4:{uint32_t v=(uint32_t)value;memcpy(payload,&v,4);break;}case 8:memcpy(payload,&value,8);break;default:dnd_exception_throw(DND_EXCEPTION_ARGUMENT,"Unsupported scalar size.");return NULL;}
    return object;
}

bool dnd_unbox_value(DndObject *object,const DndType *type,void *destination,uint32_t size) {
    if(!object){dnd_exception_throw(DND_EXCEPTION_NULL_REFERENCE,"Cannot unbox null.");return false;}
    if(!type||object->type!=type||!destination||size!=type->instance_size-sizeof(DndObject)) {
        dnd_exception_throw(DND_EXCEPTION_INVALID_CAST,"Boxed value has a different type.");return false;
    }
    memcpy(destination,(const unsigned char*)object+sizeof(DndObject),size);return true;
}
uint64_t dnd_unbox_scalar(DndObject *object, const DndType *type, uint32_t size) {
    uint64_t value = 0;
    if (!object) { dnd_exception_throw(DND_EXCEPTION_NULL_REFERENCE, "Cannot unbox null."); return 0; }
    if (object->type != type || size == 0 || size > 8) { dnd_exception_throw(DND_EXCEPTION_INVALID_CAST, "Boxed scalar type mismatch."); return 0; }
    const void *payload=(uint8_t*)object+sizeof(DndObject);
    switch(size){case 1:{uint8_t v;memcpy(&v,payload,1);return v;}case 2:{uint16_t v;memcpy(&v,payload,2);return v;}case 4:{uint32_t v;memcpy(&v,payload,4);return v;}case 8:memcpy(&value,payload,8);return value;default:dnd_exception_throw(DND_EXCEPTION_ARGUMENT,"Unsupported scalar size.");return 0;}
}

DndManagedMethod dnd_virtual_resolve(const DndObject *object, uint16_t slot) {
    if (!object) {
        dnd_exception_throw(DND_EXCEPTION_NULL_REFERENCE, "Virtual call target is null.");
        return NULL;
    }
    if (!object->type || slot >= object->type->vtable_count || !object->type->vtable) {
#ifdef DND_GC_HISTOGRAM
        { extern void SYS_Report(const char *, ...); const uint32_t *w = (const uint32_t *)object; for (int k = 2; k < 24; k += 2) { const DndObject *o = (const DndObject *)(w - k); if (((uintptr_t)o->type >> 24) == 0x81 && (o->gc & ~7u) == (uint32_t)k * 4u) SYS_Report("ANTES %s de %u bytes: %08x %08x %08x %08x\n", o->type->name, (unsigned)k * 4, w[-4], w[-3], w[-2], w[-1]); }
          SYS_Report("RANURA %u de %p tipo %p %s: %08x %08x %08x %08x %08x %08x\n", slot, object, object->type, object->type && ((uintptr_t)object->type >> 28) == 8 ? object->type->name : "?", w[0], w[1], w[2], w[3], w[4], w[5]); }
#endif
        dnd_exception_throw(DND_EXCEPTION_ARGUMENT, "Invalid virtual method slot.");
        return NULL;
    }
    /* Devolver cero en silencio esconde el error hasta mucho despues. */
    if (!object->type->vtable[slot]) {
        static char detail[320];
        snprintf(detail, sizeof(detail), "Metodo virtual %u sin convertir en %.200s", slot, object->type->name);
        dnd_exception_throw(DND_EXCEPTION_NOT_SUPPORTED, detail);
        return NULL;
    }
    return object->type->vtable[slot];
}

DndManagedMethod dnd_interface_resolve(const DndObject *object, const DndType *interface_type, uint16_t slot) {
    if (!object) {
        dnd_exception_throw(DND_EXCEPTION_NULL_REFERENCE, "Interface call target is null.");
        return NULL;
    }
    for (const DndType *type = object->type; type; type = type->base_type) {
        for (uint16_t i = 0; i < type->interface_map_count; i++) {
            const DndInterfaceEntry *entry = &type->interface_map[i];
            if (entry->interface_type == interface_type && slot < entry->method_count)
                return entry->methods[slot];
        }
    }
    static char detail[320];
    snprintf(detail, sizeof(detail), "%.140s no implementa %.140s, metodo %u", object->type ? object->type->name : "?", interface_type ? interface_type->name : "?", slot);
    dnd_exception_throw(DND_EXCEPTION_INVALID_CAST, detail);
    return NULL;
}

DndDelegate *dnd_delegate_new(DndManagedHeap *heap, void *target, DndDelegateFn method) {
    if (!method) {
        dnd_exception_throw(DND_EXCEPTION_ARGUMENT, "Delegate method is null.");
        return NULL;
    }
    DndDelegate *delegate = (DndDelegate *)allocate(heap, &DND_TYPE_DELEGATE, sizeof(DndDelegate));
    if (delegate) {
        delegate->target = target;
        delegate->method = method;
    }
    return delegate;
}

void dnd_delegate_invoke(DndDelegate *delegate, void *argument) {
    if (!delegate || !delegate->method || delegate->managed_method) {
        dnd_exception_throw(DND_EXCEPTION_NULL_REFERENCE, "Delegate is null.");
        return;
    }
    delegate->method(delegate->target, argument);
}

DndDelegate *dnd_managed_delegate_new(DndManagedHeap *heap, DndObject *target, DndManagedMethod method, bool has_target) {
    if (!method) { dnd_exception_throw(DND_EXCEPTION_ARGUMENT, "Delegate method is null."); return NULL; }
    DndDelegate *delegate = (DndDelegate *)allocate(heap, &DND_TYPE_DELEGATE, sizeof(DndDelegate));
    if (!delegate) return NULL;
    delegate->target = target; delegate->managed_method = method; delegate->method = has_target ? DND_DELEGATE_BOUND : NULL;
    return delegate;
}

static bool delegate_same_entry(const DndDelegate *a, const DndDelegate *b) {
    return a->target == b->target && a->method == b->method && a->managed_method == b->managed_method;
}

int dnd_delegate_equal(DndObject *left, DndObject *right) {
    const DndDelegate *a = (const DndDelegate *)left, *b = (const DndDelegate *)right;
    while (a && b) {
        if (a == b) return 1;
        if (!delegate_same_entry(a, b)) return 0;
        a = a->previous; b = b->previous;
    }
    return a == b;
}

/* Copia las primeras `skip_tail`.. entradas de `source` sobre `base`. La lista va del
   ultimo al primero, por eso se copia desde la entrada mas antigua. */
static DndDelegate *delegate_append(DndManagedHeap *heap, DndDelegate *base, DndDelegate *source, uint32_t count) {
    DndObject *result = (DndObject *)base, *from = (DndObject *)source;
    DndObject **slots[] = {&result, &from}; DndGcFrame frame;
    dnd_gc_frame_push(&frame, slots, 2);
    for (uint32_t index = count; index > 0; index--) {
        DndDelegate *entry = (DndDelegate *)from;
        for (uint32_t step = 1; step < index; step++) entry = entry->previous;
        DndDelegate *copy = (DndDelegate *)allocate(heap, &DND_TYPE_DELEGATE, sizeof(DndDelegate));
        if (!copy) { result = NULL; break; }
        copy->target = entry->target; copy->method = entry->method; copy->managed_method = entry->managed_method;
        copy->previous = (DndDelegate *)result;
        result = (DndObject *)copy;
    }
    dnd_gc_frame_pop(&frame);
    return (DndDelegate *)result;
}

static uint32_t delegate_count(const DndDelegate *delegate) {
    uint32_t count = 0; while (delegate) { count++; delegate = delegate->previous; } return count;
}

DndObject *dnd_delegate_combine(DndManagedHeap *heap, DndObject *a, DndObject *b) {
    if (!a) return b;
    if (!b) return a;
    return (DndObject *)delegate_append(heap, (DndDelegate *)a, (DndDelegate *)b, delegate_count((DndDelegate *)b));
}

DndObject *dnd_delegate_remove(DndManagedHeap *heap, DndObject *source, DndObject *value) {
    if (!source || !value) return source;
    uint32_t total = delegate_count((DndDelegate *)source), length = delegate_count((DndDelegate *)value), newer = 0;
    for (DndDelegate *at = (DndDelegate *)source; total - newer >= length; at = at->previous, newer++) {
        const DndDelegate *left = at, *right = (const DndDelegate *)value;
        while (right && delegate_same_entry(left, right)) { left = left->previous; right = right->previous; }
        if (!right) return (DndObject *)delegate_append(heap, (DndDelegate *)left, (DndDelegate *)source, newer);
        if (total - newer == length) break;
    }
    return source;
}

intptr_t dnd_managed_delegate_invoke(DndDelegate *delegate, intptr_t *arguments, uint16_t argument_count) {
    if (!delegate || !delegate->managed_method) { dnd_exception_throw(DND_EXCEPTION_NULL_REFERENCE, "Managed delegate is null."); return 0; }
    if (delegate->previous) {
        /* Los argumentos siguen vivos en el que llama; este delegado no, asi que se ancla. */
        DndObject *self = (DndObject *)delegate; DndObject **slots[] = {&self}; DndGcFrame frame;
        dnd_gc_frame_push(&frame, slots, 1);
        (void)dnd_managed_delegate_invoke(delegate->previous, arguments, argument_count);
        dnd_gc_frame_pop(&frame);
        if (dnd_exception_pending()) return 0;
        delegate = (DndDelegate *)self;
    }
    if (delegate->method != DND_DELEGATE_BOUND) return delegate->managed_method(arguments);
    intptr_t call_args[argument_count + 1u]; call_args[0] = (intptr_t)delegate->target;
    for (uint16_t i=0;i<argument_count;i++) call_args[i+1u]=arguments[i];
    return delegate->managed_method(call_args);
}

void dnd_roots_init(DndRootSet *roots, DndObject ***storage, size_t capacity) {
    roots->slots = storage;
    roots->count = 0;
    roots->capacity = capacity;
}

bool dnd_root_add(DndRootSet *roots, DndObject **slot) {
    if (!roots || !slot || roots->count == roots->capacity) return false;
    roots->slots[roots->count++] = slot;
    return true;
}

bool dnd_gc_register_roots(DndGcRootRegistration *registration, const DndRootSet *roots) {
    if (!registration || !roots || registration->registered) return false;
    registration->roots = roots;
    registration->next = registered_roots;
    registration->registered = true;
    registered_roots = registration;
    return true;
}

void dnd_gc_unregister_roots(DndGcRootRegistration *registration) {
    if (!registration || !registration->registered) return;
    DndGcRootRegistration **entry = &registered_roots;
    while (*entry && *entry != registration) entry = &(*entry)->next;
    if (*entry == registration) *entry = registration->next;
    registration->registered = false;
    registration->roots = NULL;
    registration->next = NULL;
}

bool dnd_context_register(DndExecutionContext *context) {
    /* A context whose frames are currently active must not be registered as
       suspended. In particular, a running context's frame stack will change
       while the collector traverses it. */
    if (!context || context->registered) return false;
    for (DndGcFrame *active = gc_frames; active; active = active->previous)
        for (DndGcFrame *saved = context->gc_frames; saved; saved = saved->previous)
            if (active == saved) return false;
    context->next_registered = registered_contexts;
    context->registered = true;
    registered_contexts = context;
    return true;
}

void dnd_context_unregister(DndExecutionContext *context) {
    if (!context || !context->registered) return;
    DndExecutionContext **cursor = &registered_contexts;
    while (*cursor && *cursor != context) cursor = &(*cursor)->next_registered;
    if (*cursor == context) *cursor = context->next_registered;
    context->next_registered = NULL;
    context->registered = false;
}

bool dnd_context_switch(DndExecutionContext *from, DndExecutionContext *to) {
    /* A live exception handler may longjmp into the wrong context. */
    if (!from || !to || from == to || eh_frames) return false;
    from->gc_frames = gc_frames;
    from->exception_object = exception_object;
    from->exception_text = exception_text;
    from->exception_kind = exception_kind;
    from->exception_pending = exception_is_pending;
    gc_frames = to->gc_frames;
    exception_object = to->exception_object;
    exception_text = to->exception_text;
    exception_kind = to->exception_kind;
    exception_is_pending = to->exception_pending;
    return true;
}

void dnd_gc_frame_push(DndGcFrame *frame, DndObject ***slots, size_t count) {
    frame->slots = slots;
    frame->count = count;
    frame->previous = gc_frames;
    gc_frames = frame;
}

void dnd_gc_frame_pop(DndGcFrame *frame) {
    if (gc_frames == frame) gc_frames = frame->previous;
}

#pragma GCC push_options
#pragma GCC optimize("O2")
/* Los objetos descubiertos esperan en una pila fija y se marcan recien al sacarlos. Antes pasan por una fila corta
   que le pide su encabezado a la memoria por adelantado. Si la pila se llena, quedan marcados sin revisar y se los
   busca despues recorriendo el monton: no hace falta reservar memoria ni usar recursion. */
#define PENDING 4096u
#define AHEAD 8u
/* Los arreglos largos se revisan por tramos, para que una parte no dure de mas. */
#define LONG_ARRAYS 256u
#define ARRAY_PART 256u
typedef struct { DndHeapBlock *item[PENDING], *ahead[AHEAD]; uint32_t count, turn; bool overflow, whole, walking; size_t walk; uint32_t arrays; struct { DndArray *array; uint32_t at; } part[LONG_ARRAYS]; } Pending;
static Pending pending;
static void visit(DndManagedHeap *heap, DndHeapBlock *block, Pending *pending);
static void push_overflow(DndObject *object, Pending *pending) {
    if (object->gc & (FREE | MARKED) || !object->type) return;
    object->gc |= MARKED; live_bytes += block_size(object); pending->overflow = true;
}
/* Para referencias guardadas en objetos: o apuntan a un bloque del monton o estan fuera de el. */
static inline void mark_inside(DndManagedHeap *heap, DndObject *object, Pending *pending) {
    if ((uintptr_t)object - (uintptr_t)heap->start >= heap->capacity && !far_is(object)) return;
    if (pending->count < PENDING) pending->item[pending->count++] = object; else push_overflow(object, pending);
}
static void mark_object(DndManagedHeap *heap, DndObject *object, Pending *pending) {
    if (object && (in_heap(heap, object) || far_is(object)) && !(object->gc & (MARKED | FREE))) mark_inside(heap, object, pending);
}

/* Embedded reference slots in packed values need not have host pointer alignment. */
static DndObject *read_reference(const void *slot){DndObject *value;memcpy(&value,slot,sizeof(value));return value;}
/* Textos repetidos: al recolectar, las referencias a textos iguales pasan a uno solo y los demas se liberan.
   Un texto no cambia nunca, asi que el programa no lo nota. */
#define DND_TEXT_SLOTS 65536u
/* Buscar textos iguales es lo mas caro de marcar, y con el juego andando casi no aparecen nuevos: solo se hace cuando lo
   vivo crecio. La tabla usa el espacio libre del centro; si no alcanza, una propia mas chica. */
#define DND_TEXT_SMALL 4096u
#ifndef DND_GC_TEXT_GROWTH
#define DND_GC_TEXT_GROWTH (512u << 10)
#endif
static DndString *own_table[DND_TEXT_SMALL], **known_text; static uint32_t text_slots;
/* Con la tabla chica no entran todos: cada recoleccion mira una parte distinta, segun el hash, hasta dar la vuelta. */
#define DND_TEXT_PARTS 16u
static uint32_t text_parts = 1, text_part, text_left;
static size_t live_at_texts, live_before;
static void choose_texts(DndManagedHeap *heap) {
    known_text = NULL;
    if (!text_left && live_before && live_before < live_at_texts + DND_GC_TEXT_GROWTH && !gc_stress) return;
    /* De noche o guardando hay varias recolecciones enteras por segundo: con la tabla chica alcanza con mirar textos en una de ellas. */
    static uint64_t looked; const uint64_t now = gc_clock(); const size_t near_end = (heap->used + 7u) & ~(size_t)7u;
    if (!gc_stress && looked && now - looked < GC_TICKS(2000000u) && live_before < heap->capacity - heap->capacity / 8 && (heap->high < near_end || heap->high - near_end < DND_TEXT_SMALL * 2u * sizeof(*known_text))) return;
    looked = now;
    known_text = own_table; text_slots = DND_TEXT_SMALL; text_parts = DND_TEXT_PARTS;
    const size_t from = (heap->used + 7u) & ~(size_t)7u, room = heap->high > from ? heap->high - from : 0;
    for (uint32_t slots = DND_TEXT_SLOTS; slots > DND_TEXT_SMALL; slots /= 2)
        if (slots * sizeof(*known_text) <= room) { known_text = (DndString **)(void *)(heap->start + from); text_slots = slots; text_parts = 1; text_left = 0; break; }
    if (text_parts > 1) { if (!text_left) text_left = DND_TEXT_PARTS; text_left--; text_part = (text_part + 1) % DND_TEXT_PARTS; }
    memset(known_text, 0, text_slots * sizeof(*known_text));
}
static DndObject *same_text(DndManagedHeap *heap, void *slot) {
    DndObject *object = read_reference(slot);
    if (!object || !in_heap(heap, object) || object->type != &DND_TYPE_STRING) return object;
    DndString *text = (DndString *)object;
    if (text->length > 256) return object;
    uint32_t hash = 2166136261u;
    for (uint32_t i = 0; i < text->length; i++) hash = (hash ^ text->chars[i]) * 16777619u;
    if (text_parts > 1 && (hash >> 24) % text_parts != text_part) return object;
    DndString **known = NULL;
    for (uint32_t probe = 0; ; probe++) {
        if (probe == 4) return object;
        known = &known_text[((hash ^ hash >> 15) + probe) & (text_slots - 1)];
        if (!*known) { *known = text; return object; }
        if (*known == text) return object;
        if ((*known)->length == text->length && !memcmp((*known)->chars, text->chars, text->length * 2u)) break;
    }
    object = (DndObject *)*known;
    memcpy(slot, &object, sizeof(object));
    return object;
}
/* El conversor puede marcar un campo que se crea a pedido (las propiedades de xTile): si la coleccion
   esta vacia y nadie mas la tiene, se suelta, y se vuelve a crear cuando alguien la pida. */
extern const DndType *const dnd_lazy_owner __attribute__((weak));
extern const uint32_t dnd_lazy_field __attribute__((weak));
#define NOTED 512u
typedef struct { DndObject *item[NOTED]; uint32_t count; } Noted; /* count > NOTED: no entraron, hay que recorrer */
static void note_object(Noted *noted, DndObject *object) { if (noted->count < NOTED) noted->item[noted->count] = object; if (noted->count <= NOTED) noted->count++; }
static Noted lazy_owners, tile_arrays;
static bool lazy_empty(DndManagedHeap *heap, const DndObject *object, uint32_t offset) {
    DndObject *value = read_reference((const uint8_t *)object + offset); void *content;
    if (!value || !in_heap(heap, value) || value->gc & MARKED) return false;
    memcpy(&content, (const uint8_t *)value + sizeof(DndObject), sizeof(content));
    return content == NULL;
}
static void drop_lazy_one(DndManagedHeap *heap, DndObject *object) {
    DndObject *value = read_reference((uint8_t *)object + dnd_lazy_field), *none = NULL;
    if (value && in_heap(heap, value) && !(value->gc & MARKED)) memcpy((uint8_t *)object + dnd_lazy_field, &none, sizeof(none));
}
static void drop_lazy(DndManagedHeap *heap) {
    if (lazy_owners.count <= NOTED) for (uint32_t i = 0; i < lazy_owners.count; i++) drop_lazy_one(heap, lazy_owners.item[i]);
    else for (DndHeapBlock *block = first_block(heap); block; block = next_block(heap, block)) {
        if (block->gc & FREE || !(block->gc & MARKED)) continue;
        const DndType *type = block->type;
        while (type && type != dnd_lazy_owner) type = type->base_type;
        if (type) drop_lazy_one(heap, block);
    }
    lazy_owners.count = 0;
}
static void scan_tiles(DndManagedHeap *heap, DndArray *array, Pending *pending) {
    const DndTileLayout *l = &dnd_tile_layout; const bool packed = array->reserved[1] == TILES_PACKED;
    uint32_t last = TILE_GROUPS; bool waiting = !dnd_gc_marking && !packed;
    if (packed) mark_object(heap, (DndObject *)tile_apart(array), pending);
    for (uint32_t page = 0, pages = packed ? tile_words(array)[1] : 1u; page < pages; page++) {
    uint32_t count; void **slots = (void **)(void *)tile_content(array, page, &count);
    if (packed && tile_pages(array)[page].open) { mark_object(heap, (DndObject *)tile_pages(array)[page].open, pending); waiting = !dnd_gc_marking; }
    for (uint32_t i = 0; i < count; i++) {
        uintptr_t raw = (uintptr_t)slots[i]; if (!raw || (raw & 3u) == 2u) continue;
        if (raw & 1u) {
            const uint32_t g = (uint32_t)raw >> 15; if (g == last) continue; last = g; if (tile_group[g].used) continue; tile_group[g].used = true;
            mark_object(heap, tile_group[g].layer, pending); mark_object(heap, tile_group[g].sheet, pending); mark_object(heap, tile_group[g].id, pending); continue;
        }
        DndObject *tile = (DndObject *)raw; int32_t index, blend;
        if (dnd_gc_marking) { mark_inside(heap, tile, pending); continue; }
        if (tile->type != l->tile || !in_heap(heap, tile)) { mark_object(heap, tile, pending); continue; }
        memcpy(&index, (uint8_t *)tile + l->index, 4); memcpy(&blend, (uint8_t *)tile + l->blend, 4);
        if (index < 0 || index > 0x1FFF || (blend & ~1) || (read_reference((uint8_t *)tile + l->properties) && !lazy_empty(heap, tile, l->properties))) { mark_object(heap, tile, pending); continue; }
        if (tile->gc & MARKED) continue;
        /* Lo que usa sigue vivo aunque el casillero pase a numero. */
        mark_object(heap, read_reference((uint8_t *)tile + l->layer), pending); mark_object(heap, read_reference((uint8_t *)tile + l->sheet), pending); mark_object(heap, read_reference((uint8_t *)tile + l->id), pending);
        waiting = true;
    }
    }
    if (waiting) note_object(&tile_arrays, (DndObject *)array);
}
/* Para medir: cuantos grupos hay y cuantos casilleros quedaron sin lugar. */
uint32_t dnd_tile_groups_used, dnd_tile_groups_missed;
static uint32_t tile_group_of(DndObject *layer, DndObject *sheet, DndObject *id) {
    static uint32_t last; if (tile_group[last].layer == layer && tile_group[last].sheet == sheet && tile_group[last].id == id) { tile_group[last].used = true; return last; }
    uint32_t at = (uint32_t)(((uintptr_t)layer >> 3) * 31u + ((uintptr_t)sheet >> 3)) & (TILE_GROUPS - 1u);
    for (uint32_t n = 0; n < TILE_GROUPS; n++, at = (at + 1u) & (TILE_GROUPS - 1u)) {
        if (tile_group[at].layer && (tile_group[at].layer != layer || tile_group[at].sheet != sheet || tile_group[at].id != id)) continue;
        /* Un hueco puede estar antes que el mismo grupo ya anotado: repetirlo no rompe nada, solo ocupa otro lugar. */
        tile_group[at].layer = layer; tile_group[at].sheet = sheet; tile_group[at].id = id; tile_group[at].used = true; return last = at;
    }
    return TILE_GROUPS;
}
uint32_t dnd_tiles_closed, dnd_tiles_kept;
static void tile_close(DndManagedHeap *heap, DndArray *array) {
    uint32_t *words = tile_words(array);
    if (array->reserved[1] == TILES_PACKED) {
        const uint32_t pages = words[1]; TilePage *p = tile_pages(array); uint32_t *codes = tile_codes(array), missing = 0;
        for (uint32_t page = 0; page < pages; page++) {
            DndArray *open = p[page].open; if (!open) continue;
            const uint32_t cells = tile_page_cells(array, page); if (tiles_turn - tile_words(open)[cells] < TILES_OPEN) continue;
            const uint32_t need = tile_encode(tile_words(open), cells, NULL), had = p[page + 1u].at - p[page].at, all = p[pages].at;
            if (need != had) { /* correr lo que sigue */
                if (all - had + need > words[0]) { dnd_tiles_kept++; missing += need - had; continue; }
                memmove(codes + p[page].at + need, codes + p[page + 1u].at, (all - p[page + 1u].at) * 4u);
                for (uint32_t next = page + 1u; next <= pages; next++) p[next].at = p[next].at + need - had;
            }
            tile_encode(tile_words(open), cells, codes + p[page].at); p[page].open = NULL; dnd_tiles_closed++;
            if (open->object.gc & MARKED) { open->object.gc &= ~(MARKED | SCANNED); live_bytes -= block_size((DndHeapBlock *)open); }
        }
        if (missing) { words[3] = (p[pages].at + missing) * 9u / 8u + 16u; if (tiles_tight_count < TILES_TIGHT) tiles_tight[tiles_tight_count++] = array; }
        return;
    }
    if (array->reserved[0] != 2 || !in_heap(heap, (DndObject *)array)) return;
    const uint32_t pages = tile_page_count(array), size = block_size((DndHeapBlock *)array); uint32_t need = 0;
    if (!pages) return;
    for (uint32_t page = 0; page < pages; page++) need += tile_encode(words + page * TILES_PAGE, tile_page_cells(array, page), NULL);
    const uint32_t head = TILES_HEAD + (pages + 1u) * 2u, room = need + need / 16u + 8u, left = (uint32_t)align8(sizeof(DndArray) + (head + room) * 4u);
    if (left + 64u > size) return;
    int32_t shape[4]; memcpy(shape, array_shape(array), sizeof(shape));
    uint32_t used = 0; /* cada pagina ocupa a lo sumo sus casilleros, asi que se puede escribir en el mismo lugar */
    for (uint32_t page = 0; page < pages; page++) used += tile_encode(words + page * TILES_PAGE, tile_page_cells(array, page), words + used);
    memmove(words + head, words, used * 4u);
    words[0] = room; words[1] = pages; words[2] = words[3] = 0; memcpy(words + 4, shape, sizeof(shape));
    TilePage *p = tile_pages(array); uint32_t at = 0;
    for (uint32_t page = 0; page < pages; page++) {
        p[page].open = NULL; p[page].at = at;
        for (uint32_t cells = 0, total = tile_page_cells(array, page); cells < total;) {
            const uint32_t code = words[head + at++]; if ((code & 3u) == 2u) { cells += code >> 3; if (!(code & 4u)) at++; } else cells++;
        }
    }
    p[pages].open = NULL; p[pages].at = at; array->reserved[1] = TILES_PACKED;
    /* Lo que sobra queda como un bloque sin marcar, que se libera al barrer. */
    DndHeapBlock *rest = (DndHeapBlock *)(void *)((uint8_t *)array + left); memset(rest, 0, sizeof(DndArray)); rest->type = &DND_TYPE_OBJECT; rest->gc = size - left;
    array->object.gc = left | (array->object.gc & 7u); live_bytes -= size - left; dnd_tiles_closed++;
}
/* Con todo marcado: los casilleros que nadie mas tiene pasan a numero y su objeto se suelta. */
static void pack_tile_array(DndManagedHeap *heap, DndArray *array) {
    const DndTileLayout *l = &dnd_tile_layout; const uint32_t pages = array->reserved[1] == TILES_PACKED ? tile_words(array)[1] : 1u;
    for (uint32_t page = 0; page < pages; page++) {
    uint32_t count; void **slots = (void **)(void *)tile_content(array, page, &count);
    for (uint32_t i = 0; i < count; i++) {
        uintptr_t raw = (uintptr_t)slots[i]; if (!raw || raw & 3u) continue;
        DndObject *tile = (DndObject *)raw; if (!in_heap(heap, tile) || tile->gc & MARKED) continue;
        int32_t index, blend; memcpy(&index, (uint8_t *)tile + l->index, 4); memcpy(&blend, (uint8_t *)tile + l->blend, 4);
        DndObject *layer = read_reference((uint8_t *)tile + l->layer), *none = NULL;
        uint32_t g = layer ? tile_group_of(layer, read_reference((uint8_t *)tile + l->sheet), read_reference((uint8_t *)tile + l->id)) : TILE_GROUPS;
        if (g == TILE_GROUPS) { dnd_tile_groups_missed++; tile->gc |= MARKED | SCANNED; live_bytes += block_size(tile); memcpy((uint8_t *)tile + l->properties, &none, sizeof(none)); continue; }
        slots[i] = (void *)(uintptr_t)(g << 15 | (uint32_t)index << 2 | (uint32_t)blend << 1 | 1u);
    }
    }
    tile_close(heap, array);
}
static void pack_tiles(DndManagedHeap *heap) {
    dnd_tile_groups_used = dnd_tile_groups_missed = 0;
    for (uint32_t g = 0; g < TILE_GROUPS; g++) if (!tile_group[g].used) tile_group[g].layer = tile_group[g].sheet = tile_group[g].id = NULL;
    if (tile_arrays.count <= NOTED) for (uint32_t i = 0; i < tile_arrays.count; i++) pack_tile_array(heap, (DndArray *)tile_arrays.item[i]);
    else for (DndHeapBlock *block = first_block(heap); block; block = next_block(heap, block))
        if (!(block->gc & FREE) && block->gc & MARKED && block->type == &DND_TYPE_ARRAY && tile_array((DndArray *)block)) pack_tile_array(heap, (DndArray *)block);
    if (tile_arrays.count > NOTED) for (uint32_t i = 0; i < far_count; i++)
        if (far_block[i]->gc & MARKED && far_block[i]->type == &DND_TYPE_ARRAY && tile_array((DndArray *)far_block[i])) pack_tile_array(heap, (DndArray *)far_block[i]);
    for (uint32_t g = 0; g < TILE_GROUPS; g++) { if (tile_group[g].layer) dnd_tile_groups_used++; tile_group[g].used = false; }
    tile_arrays.count = 0;
}
/* Las casillas animadas del mismo dibujo repiten sus cuadros: con todo quieto pasan a compartir los iguales. */
#define FRAMES 2048u
static DndObject *known_frame[FRAMES]; static bool sharing_frames;
static bool lazy_empty(DndManagedHeap *heap, const DndObject *object, uint32_t offset);
static void share_frame(DndManagedHeap *heap, void *slot) {
    const DndTileLayout *l = &dnd_tile_layout; DndObject *tile = read_reference(slot);
    if (!tile || tile->type != l->tile || !in_heap(heap, tile)) return;
    if (read_reference((uint8_t *)tile + l->properties) && !lazy_empty(heap, tile, l->properties)) return;
    const uint32_t field[5] = { l->layer, l->sheet, l->id, l->index, l->blend }; uint32_t mine[5], hash = 2166136261u;
    for (int i = 0; i < 5; i++) { memcpy(&mine[i], (uint8_t *)tile + field[i], 4); hash = (hash ^ mine[i] ^ mine[i] >> 13) * 16777619u; }
    hash ^= hash >> 15;
    for (uint32_t probe = 0; probe < 8; probe++) {
        DndObject **known = &known_frame[(hash + probe) & (FRAMES - 1u)];
        if (!*known) { *known = tile; return; }
        if (*known == tile) return;
        bool same = true; for (int i = 0; same && i < 5; i++) same = !memcmp((uint8_t *)*known + field[i], &mine[i], 4);
        if (same) { memcpy(slot, known, sizeof(*known)); return; }
    }
}
static void scan_elements(DndManagedHeap *heap, DndArray *array, uint32_t from, uint32_t to, Pending *pending) {
    const uint8_t *at = array->data + (size_t)from * array->element_size; const uint32_t step = array->element_size;
    if (array->elements_are_references) {
        if (sharing_frames && &dnd_tile_layout && array->element_type == dnd_tile_layout.tile) for (uint32_t i = from; i < to; i++) share_frame(heap, (void *)(at + i * step - from * step));
        if (known_text) for (uint32_t i = from; i < to; i++, at += step) mark_inside(heap, same_text(heap, (void *)at), pending);
        else for (uint32_t i = from; i < to; i++, at += step) mark_inside(heap, read_reference(at), pending);
        return;
    }
    const uint32_t count = array->element_type->reference_count; const uint32_t *offsets = array->element_type->reference_offsets;
    for (uint32_t i = from; i < to; i++, at += step)
        for (uint32_t r = 0; r < count; r++) {
            const uint32_t offset = offsets[r] - (uint32_t)sizeof(DndObject);
            if (offsets[r] >= sizeof(DndObject) && offset <= step && sizeof(void *) <= step - offset) mark_inside(heap, read_reference(at + offset), pending);
        }
}
static void scan_object_references(DndManagedHeap *heap, DndHeapBlock *block, Pending *pending) {
    DndObject *object = block; const uint32_t size = block_size(block);
    const DndType *type = object->type; block->gc |= SCANNED;
    for (const DndType *current = type; current; current = current->base_type) {
        for (uint16_t i = 0; i < current->reference_count; i++) {
            uint32_t offset = current->reference_offsets[i];
            if (&dnd_lazy_owner && !dnd_gc_marking && current == dnd_lazy_owner && offset == dnd_lazy_field && lazy_empty(heap, object, offset)) { note_object(&lazy_owners, object); continue; }
            if ((size_t)offset <= size && sizeof(void *) <= size - offset)
                mark_inside(heap, known_text ? same_text(heap, (uint8_t *)object + offset) : read_reference((uint8_t *)object + offset), pending);
        }
    }
    if (type == &DND_TYPE_ARRAY) {
        DndArray *array = (DndArray *)object;
        if (tile_array(array)) scan_tiles(heap, array, pending);
        else if (array->elements_are_references || (array->element_type && array->element_type->reference_count)) {
            if (array->length > ARRAY_PART && !pending->whole && pending->arrays < LONG_ARRAYS) {
                pending->part[pending->arrays].array = array; pending->part[pending->arrays++].at = 0;
            } else scan_elements(heap, array, 0, array->length, pending);
        }
    }
}

static void visit(DndManagedHeap *heap, DndHeapBlock *block, Pending *pending) {
    const uint32_t word = block->gc; if (word & (FREE | MARKED) || !block->type) return;
    live_bytes += word & ~7u;
    if (block->type == &DND_TYPE_STRING) { block->gc = word | MARKED | SCANNED; return; }
    block->gc = word | MARKED; scan_object_references(heap, block, pending);
}
/* Devuelve true cuando no queda nada por revisar. Con `until` distinto de cero, para al llegar esa hora. */
static bool drain_until(DndManagedHeap *heap, Pending *pending, uint64_t until) {
    for (uint32_t turns = 0;;) {
        while (pending->count) {
            if (until && !(++turns & 31u) && gc_clock() >= until) return false;
            DndHeapBlock *next = pending->item[--pending->count]; __builtin_prefetch(next, 1);
            const uint32_t turn = pending->turn++ % AHEAD; DndHeapBlock *ready = pending->ahead[turn]; pending->ahead[turn] = next;
            if (ready) visit(heap, ready, pending);
        }
        bool any = false;
        for (uint32_t i = 0; i < AHEAD; i++) {
            const uint32_t turn = pending->turn++ % AHEAD; DndHeapBlock *ready = pending->ahead[turn]; pending->ahead[turn] = NULL;
            if (ready) { any = true; visit(heap, ready, pending); }
        }
        if (any || pending->count) continue;
        if (!pending->arrays) {
            /* Si la pila se lleno, lo que quedo marcado sin revisar se busca recorriendo el monton, tambien por partes. */
            if (!pending->walking) { if (!pending->overflow) return true; pending->overflow = false; pending->walking = true; pending->walk = 0; }
            for (uint32_t blocks = 0; pending->walking && !pending->count; blocks++) {
                if (pending->walk == heap->used) pending->walk = heap->high;
                if (pending->walk >= heap_end(heap)) {
                    pending->walking = false;
                    for (uint32_t i = 0; i < far_count; i++) if ((far_block[i]->gc & (MARKED | SCANNED | FREE)) == MARKED) scan_object_references(heap, far_block[i], pending);
                    break;
                }
                DndHeapBlock *block = (DndHeapBlock *)(heap->start + pending->walk); pending->walk += block_size(block);
                if ((block->gc & (MARKED | SCANNED | FREE)) == MARKED) { scan_object_references(heap, block, pending); break; }
                if (until && !(blocks & 63u) && gc_clock() >= until) return false;
            }
            continue;
        }
        const uint32_t top = pending->arrays - 1; DndArray *array = pending->part[top].array; const uint32_t from = pending->part[top].at;
        const uint32_t to = array->length - from > ARRAY_PART ? from + ARRAY_PART : array->length;
        if (to == array->length) pending->arrays--; else pending->part[top].at = to;
        scan_elements(heap, array, from, to, pending);
        if (until && gc_clock() >= until) return false;
    }
}
static void drain(DndManagedHeap *heap, Pending *pending) { (void)drain_until(heap, pending, 0); }

/* Candidatos: palabras de la pila que caen dentro del monton. Cada una se busca
   desde el inicio anotado mas cercano; sirve tambien si solo queda un puntero al interior. */
#define DND_CANDIDATES 1024u
static uintptr_t candidates[DND_CANDIDATES];
static uint32_t candidate_count;
static int compare_candidates(const void *a, const void *b) {
    uintptr_t x = *(const uintptr_t *)a, y = *(const uintptr_t *)b;
    return x < y ? -1 : x > y;
}
static void flush_candidates(DndManagedHeap *heap, Pending *pending) {
    if (!candidate_count) return;
    qsort(candidates, candidate_count, sizeof(candidates[0]), compare_candidates);
    const DndHeapBlock *last = NULL;
    for (uint32_t i = 0; i < candidate_count; i++) {
        if (i && candidates[i] == candidates[i - 1]) continue;
        size_t at = candidates[i] - (uintptr_t)heap->start;
        /* El fin del bloque cuenta: un puntero recien pasado el ultimo elemento tambien lo sostiene. */
        for (int before = 0; before < 2; before++) {
            if (before && !at--) break;
            if (!(at < heap->used || (at >= heap->high && at < heap_end(heap)))) continue;
            if (last && at >= (size_t)((const uint8_t *)last - heap->start) && at < (size_t)((const uint8_t *)last - heap->start) + block_size(last)) { if (!before) break; continue; }
            DndHeapBlock *block = block_of(heap, at); if (!block) continue;
            mark_inside(heap, block, pending); last = block;
            if (at != (size_t)((uint8_t *)block - heap->start)) break;
        }
    }
    candidate_count = 0;
}
__attribute__((noinline)) static void scan_words(DndManagedHeap *heap, const uintptr_t *from, const uintptr_t *to, Pending *pending) {
    uintptr_t low = (uintptr_t)heap->start, high = low + heap->capacity;
    for (from = (const uintptr_t *)(((uintptr_t)from + sizeof(uintptr_t) - 1) & ~(uintptr_t)(sizeof(uintptr_t) - 1)); from < to; from++) {
        if (*from < low || *from > high) {
            if (*from >= far_low && *from <= far_high) for (uint32_t i = 0; i < far_count; i++)   /* el fin del bloque tambien cuenta */
                if (*from - (uintptr_t)far_block[i] <= block_size(far_block[i])) mark_inside(heap, far_block[i], pending);
            continue;
        }
        if (candidate_count == DND_CANDIDATES) flush_candidates(heap, pending);
        candidates[candidate_count++] = *from;
    }
}

/* DND_GC_TIMES: solo para medir en Dolphin, cuanto tarda cada parte de la pausa. */
#ifdef DND_GC_TIMES
#include <ogc/lwp_watchdog.h>
void SYS_Report(const char *format, ...);
static u64 gc_time[6], gc_last;
#define FASE(n) gc_time[n] = gettime()
#else
#define FASE(n) ((void)0)
#endif
void dnd_gc_set_stress(bool enabled) { gc_stress = enabled; }

void dnd_xna_image_owners(bool (*alive)(void *)) __attribute__((weak));
static bool object_marked(void *object) { return (((DndHeapBlock *)object)->gc & MARKED) != 0; }
static void mark_roots(DndManagedHeap *heap, const DndRootSet *roots) {
    if (roots)
        for (size_t i = 0; i < roots->count; i++)
            if (roots->slots[i]) mark_object(heap, read_reference(roots->slots[i]), &pending);
    /* Explicitly registered roots can outlive the immediate call stack.
       Future per-thread contexts will register their root sets here. */
    for (DndGcRootRegistration *registration = registered_roots;
         registration; registration = registration->next)
        if (registration->roots)
            for (size_t i = 0; i < registration->roots->count; ++i)
                if (registration->roots->slots[i])
                    mark_object(heap, read_reference(registration->roots->slots[i]), &pending);
    /* Inactive sequential contexts retain live frames and exception objects.
       The owner must unregister them before frame storage goes out of scope.
       Concurrent mutation is NOT supported without stop-the-world locking. */
    for (DndExecutionContext *context = registered_contexts;
         context; context = context->next_registered) {
        if (context->exception_pending) mark_object(heap, context->exception_object, &pending);
        for (DndGcFrame *frame = context->gc_frames; frame; frame = frame->previous)
            for (size_t i = 0; i < frame->count; ++i)
                if (frame->slots[i]) mark_object(heap, read_reference(frame->slots[i]), &pending);
    }
    if (stack_base) {
        jmp_buf registers;
        (void)setjmp(registers);
        scan_words(heap, (const uintptr_t *)&registers, (const uintptr_t *)(&registers + 1), &pending);
        scan_words(heap, (const uintptr_t *)__builtin_frame_address(0), stack_base, &pending);
    }
    for (DndExecutionContext *context = registered_contexts; context; context = context->next_registered)
        if (context->stack_base) {
            scan_words(heap, (const uintptr_t *)&context->registers, (const uintptr_t *)(&context->registers + 1), &pending);
            scan_words(heap, context->stack_top, context->stack_base, &pending);
        }
    flush_candidates(heap, &pending);
    /* A pending managed exception is a live root during stack unwinding. */
    if (exception_is_pending) mark_object(heap, exception_object, &pending);
    for (DndGcFrame *frame = gc_frames; frame; frame = frame->previous)
        for (size_t i = 0; i < frame->count; i++)
            if (frame->slots[i]) mark_object(heap, read_reference(frame->slots[i]), &pending);
}
static void mark_rest(DndManagedHeap *heap) {
    drain(heap, &pending);
}
static void begin_sweep(DndManagedHeap *heap) {
    memset(bins, 0, sizeof(bins)); bins_used = 0; low_free = 0; heap->free_list = NULL;
    /* Los bloques grandes son pocos: se liberan ahora. Los chicos, de a poco. */
    size_t high = heap->high; sweep_range(heap, &high, heap_end(heap), UINT32_MAX);
    sweeping.at = 0; sweeping.end = heap->used; sweeping.on = heap->used != 0;
    if (gc_stress) finish_sweep(heap);
    grown = 0; made_bytes = 0; lent_since = 0;
}
/* Primera parte: anota las raices (la pila y los datos fijos) de una sola vez. */
static void begin_mark(DndManagedHeap *heap) {
    finish_sweep(heap); heap->collections++; tiles_tight_count = 0;
    pending.count = 0; pending.overflow = pending.walking = false; pending.arrays = 0; live_bytes = 0; known_text = NULL;
    dnd_gc_marking = true;
    for (uint32_t g = 0; &dnd_tile_layout && g < TILE_GROUPS; g++) if (tile_group[g].layer) {
        mark_object(heap, tile_group[g].layer, &pending); mark_object(heap, tile_group[g].sheet, &pending); mark_object(heap, tile_group[g].id, &pending);
    }
    mark_roots(heap, NULL);
}
#ifdef DND_GC_VERIFY
/* Solo para pruebas: nada marcado puede apuntar a algo sin marcar. */
unsigned dnd_gc_missed;
static void verify_mark(DndManagedHeap *heap) {
    static Pending found; unsigned told = 0; found.whole = true;
    uint32_t far = 0;
    for (DndHeapBlock *block = first_block(heap); block || far < far_count; block = block ? next_block(heap, block) : NULL) {
        if (!block) { while (far < far_count && !(far_block[far]->gc & MARKED)) far++; if (far == far_count) break; }
        DndHeapBlock *const inside = block; if (!block) block = far_block[far++];
        if (block->gc & FREE || !(block->gc & MARKED)) continue;
        const uint32_t word = block->gc; found.count = 0; scan_object_references(heap, block, &found); block->gc = word;
        while (found.count) {
            DndObject *child = found.item[--found.count];
            if (child->gc & (MARKED | FREE)) { if (!(child->gc & FREE)) continue; }
            dnd_gc_missed++; if (told++ < 6) report("SIN MARCAR: %s dentro de %s\n", child->type ? child->type->name : "(libre)", block->type ? block->type->name : "?");
        }
        block = inside;
    }
    found.overflow = false;
}
#endif
static uint32_t parts, longest;
static void finish_mark(DndManagedHeap *heap) {
    if (!dnd_gc_marking) return;
    /* Las raices se miran otra vez: es barato y cubre lo que este solo en la pila. */
    mark_roots(heap, NULL); mark_rest(heap);
#ifdef DND_GC_VERIFY
    verify_mark(heap);
#endif
    /* Que la recoleccion entera que venga despues vuelva a marcar lo que usan los casilleros. */
    for (uint32_t g = 0; &dnd_tile_layout && g < TILE_GROUPS; g++) tile_group[g].used = false;
    tile_arrays.count = 0;
    if (dnd_xna_image_owners) dnd_xna_image_owners(object_marked);
    far_sweep();
    dnd_gc_marking = false; live_before = live_bytes;
    begin_sweep(heap);
}
/* La marca de cada palabra pisada que parezca una referencia. El destino puede estar fuera del monton (la pila) o tener
   numeros: solo se acepta lo que tiene el aspecto de un bloque en uso. */
void dnd_gc_shade(const void *slots, size_t bytes) {
    DndManagedHeap *heap = bins_heap;
    if (!heap || ((uintptr_t)slots - (uintptr_t)heap->start >= heap->capacity && ((uintptr_t)slots < far_low || (uintptr_t)slots >= far_high))) return;
    for (const uint8_t *at = slots, *end = at + bytes; at + sizeof(void *) <= end; at += sizeof(uint32_t)) {
        DndObject *old = read_reference(at);
        if (!old || (uintptr_t)old & 7u) continue;
        if (far_is(old)) { if (!(old->gc & MARKED)) mark_inside(heap, old, &pending); continue; }
        if (!in_heap(heap, old) || old->gc & (MARKED | FREE)) continue;
#ifdef GEKKO
        const uintptr_t type = (uintptr_t)old->type;
        if (type < 0x80003000u || type >= 0x81800000u || type & 3u || block_size(old) < sizeof(DndObject) || block_size(old) > heap->capacity) continue;
#else
        if (block_of(heap, (size_t)((uint8_t *)old - heap->start)) != old) continue;
#endif
        mark_inside(heap, old, &pending);
    }
}
void dnd_gc_step(uint32_t microseconds) {
    DndManagedHeap *heap = bins_heap; if (!heap) return;
    /* `cycle` es lo que costo marcar todo la vez pasada y `rate` lo que se pide por cuadro. Con eso se elige cuando empezar
       y cuanto marcar en cada cuadro, para terminar antes de que se acabe el lugar que queda para objetos chicos. */
    static uint64_t ever, started; static float rate = 32768.0f;
    float now = (float)(made_ever - ever); ever = made_ever; if (now > 262144.0f) now = 262144.0f;
    rate += (now - rate) * (now > rate ? 0.1f : 0.02f); if (rate < 4096.0f) rate = 4096.0f;
    const size_t center = heap->high - heap->used, kept = heap->capacity / 24;
    const size_t grow = grown < heap->capacity / 12 ? heap->capacity / 12 - grown : 0, extra = center > kept ? center - kept : 0;
    const float room = (float)(low_free > unusable ? low_free - unusable : 0) * 0.9f + (float)(extra < grow ? extra : grow);
    if (dnd_gc_marking) {
        float left = 1.05f - (live_before ? ((float)live_bytes - (float)(made_ever - started)) / (float)live_before : 0.0f); if (left < 0.1f) left = 0.1f;
        float times = (room - 131072.0f) / rate; if (times < 1.0f) times = 1.0f;
        const float each = left * (float)mark_cost * 1.2f / times;
        if (each > (float)microseconds) microseconds = each > 16000.0f ? 16000u : (uint32_t)each;
    } else if (sweeping.on) microseconds *= 2u;
    const uint64_t begin = gc_clock(), until = begin + GC_TICKS(microseconds);
    if (!dnd_gc_marking) {
        while (sweeping.on) { sweep_some(heap, 64); if (gc_clock() >= until) return; }
        /* Se empieza antes de que haga falta, para llegar a terminar sin apuro. Si lo vivo crecio mucho (una carga),
           conviene la recoleccion entera, que ademas junta los textos repetidos. */
        if (live_before && room > rate * (float)mark_cost / 3500.0f + 524288.0f) return;
        if (!live_before && grown < heap->capacity / 24) return;
        parts = 0; longest = 0; mark_spent = 0; started = made_ever; begin_mark(heap);
    }
    parts++;
    const bool done = drain_until(heap, &pending, until);
    if (done) finish_mark(heap);
    const uint32_t spent = (uint32_t)((gc_clock() - begin) / GC_TICKS(1)); if (spent > longest) longest = spent;
    mark_spent += spent; if (done) { mark_cost = mark_spent; unusable -= unusable / 16; }
#ifdef DND_GC_TIMES
    if (done) SYS_Report("GCP %u en %u partes, la mas larga %u us, usado %u KB, vivo %u KB, lugar %u KB, por cuadro %u\n", (unsigned)heap->collections, (unsigned)parts, (unsigned)longest, (unsigned)((heap->used + heap_end(heap) - heap->high) >> 10), (unsigned)(live_bytes >> 10), (unsigned)room >> 10, (unsigned)rate);
#endif
}
/* Para la prueba exigente: partes minimas en cualquier momento. */
static void random_step(DndManagedHeap *heap) {
    use_heap(heap);
    if (!dnd_gc_marking) { begin_mark(heap); return; }
    if (drain_until(heap, &pending, 1)) finish_mark(heap);
}
void dnd_gc_collect(DndManagedHeap *heap, const DndRootSet *roots) {
    if (!heap) return;
    if (dnd_gc_marking) finish_mark(heap);
    heap->collections++; FASE(0);
    pending.count = 0; pending.overflow = pending.walking = false; pending.arrays = 0;
    use_heap(heap); finish_sweep(heap); live_bytes = 0; /* al liberar ya se borraron las marcas anteriores */
    FASE(1);
    choose_texts(heap); memset(known_frame, 0, sizeof(known_frame)); sharing_frames = true; tiles_tight_count = 0;
    const uint64_t begun = gc_clock();
    mark_roots(heap, roots);
    FASE(2);
    mark_rest(heap);
    { const uint32_t whole = (uint32_t)((gc_clock() - begun) / GC_TICKS(1)); if (whole > mark_cost) mark_cost = whole; }
    FASE(3);
    sharing_frames = false;
    if (dnd_xna_image_owners) dnd_xna_image_owners(object_marked);
    if (&dnd_tile_layout) pack_tiles(heap);
    if (lazy_owners.count) drop_lazy(heap);
    far_sweep();
    if (known_text && !text_left) live_at_texts = live_bytes;
    live_before = live_bytes; known_text = NULL;
    FASE(4);

    begin_sweep(heap);
    FASE(5);
#ifdef DND_GC_TIMES
#define US(a, b) (unsigned)ticks_to_microsecs(gc_time[b] - gc_time[a])
    SYS_Report("GCT %u total %u us: terminar %u raices %u marcar %u mapas %u grandes %u%s; desde la anterior %u ms, usado %u KB, vivo %u KB\n", (unsigned)heap->collections, US(0, 5), US(0, 1), US(1, 2), US(2, 3), US(3, 4), US(4, 5),
        live_at_texts == live_bytes ? " con textos" : "", gc_last ? (unsigned)ticks_to_millisecs(gc_time[0] - gc_last) : 0u, (unsigned)((heap->used + heap_end(heap) - heap->high) >> 10), (unsigned)(live_bytes >> 10));
    gc_last = gc_time[5];
#undef US
#endif
#ifdef DND_GC_HISTOGRAM
    { size_t live = live_bytes;
      static size_t most; static unsigned rows; extern void dnd_gc_histogram(DndManagedHeap *heap, int top);
      report("tras recoleccion %u: vivo %u KB\n", (unsigned)heap->collections, (unsigned)(live >> 10));
      if (dnd_gc_top && live > (most > dnd_gc_floor ? most : dnd_gc_floor) + (2u << 20) && rows < 4) { rows++; most = live; dnd_gc_histogram(heap, dnd_gc_top); } }
#endif
}
#pragma GCC pop_options

#ifdef DND_GC_HISTOGRAM
#include <stdio.h>
/* Solo para pruebas en PC: que tipos ocupan el monton. */
#ifdef GEKKO
void SYS_Report(const char *format, ...);
#define printf SYS_Report
#endif
void dnd_gc_histogram(DndManagedHeap *heap, int top) {
    dnd_gc_finish(heap);
    size_t live = 0, count = 0;
    for (DndHeapBlock *block = first_block(heap); block; block = next_block(heap, block)) if (!(block->gc & FREE)) { live += block_size(block); count++; }
    size_t biggest = heap->high - heap->used, holes = 0; for (DndHeapBlock *block = first_block(heap); block; block = next_block(heap, block)) if (block->gc & FREE) { holes += block_size(block); if (block_size(block) > biggest) biggest = block_size(block); }
    printf("huecos %u KB, el mas grande %u KB\n", (unsigned)(holes >> 10), (unsigned)(biggest >> 10));
    printf("vivo %u KB en %u objetos, monton %u de %u KB\n", (unsigned)(live >> 10), (unsigned)count, (unsigned)((heap->used + heap_end(heap) - heap->high) >> 10), (unsigned)(heap->capacity >> 10));
    static struct { const DndType *type; const DndType *element; size_t bytes, count; } rows[8192]; int used = 0; memset(rows, 0, sizeof(rows));
    for (DndHeapBlock *block = first_block(heap); block; block = next_block(heap, block)) {
        if (block->gc & FREE) continue;
        DndObject *object = block; const DndType *element = object->type == &DND_TYPE_ARRAY ? ((DndArray *)object)->element_type : NULL; int i = 0;
        while (i < used && (rows[i].type != object->type || rows[i].element != element)) i++;
        if (i == used) { if (used == 8192) continue; rows[used++].type = object->type; rows[i].element = element; }
        rows[i].bytes += block_size(block); rows[i].count++;
    }
    for (int n = 0; n < top && n < used; n++) {
        int best = n; for (int i = n + 1; i < used; i++) if (rows[i].bytes > rows[best].bytes) best = i;
        __typeof__(rows[0]) t = rows[n]; rows[n] = rows[best]; rows[best] = t;
        printf("%8u KB %8u  %s%s%s\n", (unsigned)(rows[n].bytes >> 10), (unsigned)rows[n].count, rows[n].type ? rows[n].type->name : "?", rows[n].element ? " de " : "", rows[n].element ? rows[n].element->name : "");
    }
}
#undef printf
#endif
void dnd_eh_push(DndEhFrame *frame) {
    frame->previous = eh_frames;
    frame->gc_snapshot = gc_frames;
    eh_frames = frame;
}

void dnd_eh_pop(DndEhFrame *frame) {
    if (eh_frames == frame) eh_frames = frame->previous;
}

bool dnd_exception_pending(void) { return exception_is_pending; }
DndObject *dnd_exception_object(void) { return exception_object; }
DndException *dnd_exception_new(DndManagedHeap *heap, const DndType *type, DndString *message) {
    /* The message is a managed allocation input and must survive GC stress. */
    DndObject *message_root = (DndObject *)message;
    DndObject **root_slots[] = { &message_root };
    DndGcFrame roots;
    dnd_gc_frame_push(&roots, root_slots, 1);
    DndException *exception=(DndException *)allocate(heap,type?type:&DND_TYPE_EXCEPTION,type&&type->instance_size>sizeof(DndException)?type->instance_size:sizeof(DndException));
    if(exception) exception->message=message;
    dnd_gc_frame_pop(&roots);
    return exception;
}
DndObject *dnd_exception_init(DndObject *exception, DndObject *message) { if(exception) ((DndException *)exception)->message=(DndString *)message; return exception; }
DndString *dnd_exception_get_message(DndException *exception) { return exception?exception->message:NULL; }
bool dnd_exception_matches(const DndType *type) { return exception_object && type && dnd_type_is_assignable_from(type, exception_object->type); }
void dnd_exception_begin_catch(void) { exception_is_pending = false; }

void dnd_exception_clear(void) { exception_kind = DND_EXCEPTION_NONE; exception_text = NULL; exception_object = NULL; exception_is_pending = false; }

void dnd_exception_rethrow(void) {
    if (exception_kind == DND_EXCEPTION_NONE) return;
    exception_is_pending = true;
    if (!eh_frames) return;
    DndEhFrame *target = eh_frames;
    eh_frames = target->previous;
    gc_frames = target->gc_snapshot;
    longjmp(target->environment, 1);
}

void dnd_exception_rethrow_current(void) { dnd_exception_rethrow(); }

#ifdef DND_TRACE_THROW
#include <gccore.h>
/* Solo para pruebas en Dolphin: que se lanza y desde donde. */
static char last_throw[4][400]; static unsigned last_turn;
static void trace_throw(const char *what, const char *more) {
    static int count; static unsigned turn; char *text = last_throw[turn++ % 4]; size_t room = sizeof(last_throw[0]); size_t at = 0; at += snprintf(text, room, "## %.60s %.100s\n  ", what ? what : "", more ? more : "");
    uint32_t *frame = __builtin_frame_address(0);
    for (int i = 0; i < 14 && frame && at < room - 12; i++, frame = (uint32_t *)frame[0]) at += snprintf(text + at, room - at, " %08x", (unsigned)frame[1]);
    last_turn = turn; if (count++ <= 60) SYS_Report("%s\n", text);
}
/* Los ultimos errores, del mas viejo al mas nuevo: a veces el que se ve es consecuencia de otro. */
const char *dnd_last_throw(unsigned i) { return last_throw[(last_turn + i) % 4]; }
#else
#define trace_throw(what, more) ((void)0)
#endif
void dnd_exception_throw_object(DndObject *exception) {
#ifdef DND_TRACE_THROW
    if (exception && exception->type) { char m[100]; DndString *t = ((DndException *)exception)->message; unsigned n = 0; for (; t && n < t->length && n < 99; n++) m[n] = (char)t->chars[n]; m[n] = 0; trace_throw(exception->type->name, m); }
#endif
    if (!exception) { dnd_exception_throw(DND_EXCEPTION_NULL_REFERENCE, "Cannot throw null."); return; }
    exception_kind = DND_EXCEPTION_ARGUMENT;
    exception_text = exception->type ? exception->type->name : "System.Exception";
    exception_object = exception;
    exception_is_pending = true;
    dnd_exception_rethrow();
}

void dnd_exception_throw(DndExceptionKind kind, const char *message) {
    trace_throw(message, NULL);
    exception_kind = kind;
    exception_text = message;
    const DndType *type = kind==DND_EXCEPTION_NULL_REFERENCE?&DND_TYPE_NULL_REFERENCE_EXCEPTION:
        kind==DND_EXCEPTION_INDEX_OUT_OF_RANGE?&DND_TYPE_INDEX_OUT_OF_RANGE_EXCEPTION:
        kind==DND_EXCEPTION_INVALID_CAST?&DND_TYPE_INVALID_CAST_EXCEPTION:
        kind==DND_EXCEPTION_OUT_OF_MEMORY?&DND_TYPE_OUT_OF_MEMORY_EXCEPTION:
        kind==DND_EXCEPTION_ARGUMENT?&DND_TYPE_ARGUMENT_EXCEPTION:
        kind==DND_EXCEPTION_INVALID_OPERATION?&DND_TYPE_INVALID_OPERATION_EXCEPTION:
        kind==DND_EXCEPTION_IO?&DND_TYPE_IO_EXCEPTION:
        kind==DND_EXCEPTION_FILE_NOT_FOUND?&DND_TYPE_FILE_NOT_FOUND_EXCEPTION:
        kind==DND_EXCEPTION_DIRECTORY_NOT_FOUND?&DND_TYPE_DIRECTORY_NOT_FOUND_EXCEPTION:
        kind==DND_EXCEPTION_UNAUTHORIZED?&DND_TYPE_UNAUTHORIZED_EXCEPTION:
        kind==DND_EXCEPTION_DRIVE_NOT_FOUND?&DND_TYPE_DRIVE_NOT_FOUND_EXCEPTION:
        kind==DND_EXCEPTION_PATH_TOO_LONG?&DND_TYPE_PATH_TOO_LONG_EXCEPTION:
        kind==DND_EXCEPTION_ARGUMENT_NULL?&DND_TYPE_ARGUMENT_NULL_EXCEPTION:
        kind==DND_EXCEPTION_ARGUMENT_OUT_OF_RANGE?&DND_TYPE_ARGUMENT_OUT_OF_RANGE_EXCEPTION:
        kind==DND_EXCEPTION_OBJECT_DISPOSED?&DND_TYPE_OBJECT_DISPOSED_EXCEPTION:
        kind==DND_EXCEPTION_OPERATION_CANCELED?&DND_TYPE_OPERATION_CANCELED_EXCEPTION:
        kind==DND_EXCEPTION_ENCODER_FALLBACK?&DND_TYPE_ENCODER_FALLBACK_EXCEPTION:
        kind==DND_EXCEPTION_DECODER_FALLBACK?&DND_TYPE_DECODER_FALLBACK_EXCEPTION:
        kind==DND_EXCEPTION_FORMAT?&DND_TYPE_FORMAT_EXCEPTION:
        kind==DND_EXCEPTION_OVERFLOW?&DND_TYPE_OVERFLOW_EXCEPTION:
        kind==DND_EXCEPTION_ARITHMETIC?&DND_TYPE_ARITHMETIC_EXCEPTION:
        kind==DND_EXCEPTION_DIVIDE_BY_ZERO?&DND_TYPE_DIVIDE_BY_ZERO_EXCEPTION:
        kind==DND_EXCEPTION_NOT_SUPPORTED?&DND_TYPE_NOT_SUPPORTED_EXCEPTION:
        &DND_TYPE_EXCEPTION;
    unsigned slot = (unsigned)kind <= DND_EXCEPTION_DIVIDE_BY_ZERO ? (unsigned)kind : 0;
    DndException *builtin = &builtin_exceptions[slot];
    BuiltinExceptionMessage *text = &builtin_messages[slot];
    text->object.type = &DND_TYPE_STRING;
    text->object.gc = 0;
    uint32_t length = 0;
    const unsigned char *cursor = (const unsigned char *)(message ? message : "");
    while (*cursor && length + 1 < BUILTIN_MESSAGE_CAPACITY) {
        uint32_t cp = utf8_next(&cursor);
        if (cp > 0xffff) {
            if (length + 2 >= BUILTIN_MESSAGE_CAPACITY) break;
            cp -= 0x10000;
            text->chars[length++] = (uint16_t)(0xd800 + (cp >> 10));
            text->chars[length++] = (uint16_t)(0xdc00 + (cp & 1023));
        } else text->chars[length++] = (uint16_t)cp;
    }
    text->length = length;
    text->chars[length] = 0;
    builtin->object.type = type;
    builtin->message = (DndString *)text;
    exception_object = (DndObject *)builtin;
    exception_is_pending = true;
    dnd_exception_rethrow();
}
DndExceptionKind dnd_exception_kind(void) { return exception_kind; }
const char *dnd_exception_message(void) { return exception_text ? exception_text : ""; }

int64_t dnd_type_of_object(DndObject *object) {
    if (!object) { dnd_exception_throw(DND_EXCEPTION_NULL_REFERENCE, "Object reference is null."); return 0; }
    return (int64_t)(intptr_t)object->type;
}

/* Los nombres generados llevan los argumentos genericos despues de "|g:". */
DndString *dnd_type_display_name(DndManagedHeap *heap, int64_t handle, int full) {
    const char *name = ((const DndType *)(intptr_t)handle)->name, *end = strstr(name, "|g:"), *start = name;
    if (!end) end = name + strlen(name);
    if (!full) for (const char *at = name; at < end; at++) if (*at == '.' || *at == '+') start = at + 1;
    char text[256]; size_t length = (size_t)(end - start); if (length > sizeof(text) - 1) length = sizeof(text) - 1;
    memcpy(text, start, length); text[length] = 0;
    return dnd_string_from_utf8(heap, text);
}

int64_t dnd_type_base(int64_t handle) { return (int64_t)(intptr_t)((const DndType *)(intptr_t)handle)->base_type; }
int dnd_type_flag_bits(int64_t handle) {
    uint16_t flags = ((const DndType *)(intptr_t)handle)->flags;
    return ((flags & DND_TYPE_FLAG_ARRAY) ? 1 : 0) | ((flags & DND_TYPE_FLAG_VALUE_TYPE) ? 2 : 0);
}
int dnd_type_assignable(int64_t target, int64_t actual) {
    return dnd_type_is_assignable_from((const DndType *)(intptr_t)target, (const DndType *)(intptr_t)actual);
}

int dnd_enum_has_flag(DndObject *value, DndObject *flag) {
    if (!value || !flag) { dnd_exception_throw(DND_EXCEPTION_NULL_REFERENCE, "Object reference is null."); return 0; }
    uint32_t size = value->type->instance_size;
    size = size > sizeof(DndObject) ? size - (uint32_t)sizeof(DndObject) : 4;
    if (size > 8) size = 8;
    uint64_t a = dnd_unbox_scalar(value, value->type, size), b = dnd_unbox_scalar(flag, value->type, size);
    return (a & b) == b;
}

DndString *dnd_enum_text(DndManagedHeap *heap, int64_t value, const char *const *names, const int64_t *values, uint32_t count, bool flags) {
    for (uint32_t i = 0; i < count; i++) if (values[i] == value) return dnd_string_from_utf8(heap, names[i]);
    if (flags && value) {
        /* .NET escribe las banderas de menor a mayor, tomando primero las mas grandes. */
        uint64_t rest = (uint64_t)value; const char *used[64]; uint32_t n = 0;
        uint64_t limit = UINT64_MAX;
        while (rest && n < 64) {
            uint32_t best = count;
            for (uint32_t i = 0; i < count; i++) {
                uint64_t v = (uint64_t)values[i];
                if (v && v < limit && (rest & v) == v && (best == count || v > (uint64_t)values[best])) best = i;
            }
            if (best == count) break;
            used[n++] = names[best]; rest &= ~(uint64_t)values[best]; limit = (uint64_t)values[best];
        }
        if (!rest) {
            char text[512]; size_t at = 0; text[0] = 0;
            for (uint32_t i = n; i-- > 0;) {
                int wrote = snprintf(text + at, sizeof(text) - at, "%s%s", at ? ", " : "", used[i]);
                if (wrote < 0 || (size_t)wrote >= sizeof(text) - at) break;
                at += (size_t)wrote;
            }
            return dnd_string_from_utf8(heap, text);
        }
    }
    return dnd_string_from_i64(heap, value);
}

#ifdef DND_GC_HISTOGRAM
/* Solo pruebas: cuanto hay repetido o reservado de mas. */
void analiza(DndManagedHeap *heap) {
    static DndString *seen[16384]; memset(seen, 0, sizeof seen);
    uint32_t sn = 0, sb = 0, dn = 0, db = 0, size_b[8] = {0}, size_n[8] = {0};
    struct { const DndType *t; uint32_t n, len, bytes, zero, tail; } a[24] = {{0}}; struct { const DndType *t; uint32_t n; } loc[90] = {{0}};
    for (const DndHeapBlock *b = first_block(heap); b; b = next_block(heap, b)) {
        if (b->gc & FREE || !b->type) continue; const DndType *t = b->type; const uint32_t bytes = (uint32_t)block_size(b);
        if (!strcmp(t->name, "System.String")) {
            DndString *x = (DndString *)(uintptr_t)b; int k = 0; while (k < 7 && bytes > (32u << k)) k++; size_b[k] += bytes; size_n[k]++;
            uint32_t h = 2166136261u; for (uint32_t i = 0; i < x->length; i++) h = (h ^ x->chars[i]) * 16777619u; h ^= h >> 15;
            if (h & 7) continue; sn++; sb += bytes;
            for (uint32_t i = h >> 3 & 16383;; i = (i + 1) & 16383) { if (!seen[i]) { seen[i] = x; break; } if (seen[i]->length == x->length && !memcmp(seen[i]->chars, x->chars, x->length * 2)) { dn++; db += bytes; break; } }
        } else if (!strncmp(t->name, "System.Array", 12)) {
            const DndArray *x = (const DndArray *)(const void *)b; int k = 0; while (k < 23 && a[k].t && a[k].t != t) k++; a[k].t = t; a[k].n++; a[k].len += x->length; a[k].bytes += bytes;
            const uint8_t *d = (const uint8_t *)(const void *)x->data; uint32_t all = x->length * x->element_size, tail = 0; while (tail < all && !d[all - 1 - tail]) tail++; a[k].tail += tail; if (tail == all) a[k].zero += bytes;
        } else if (!strncmp(t->name, "StardewValley.Locations.", 24) || !strcmp(t->name, "StardewValley.GameLocation") || !strncmp(t->name, "xTile.Map", 9) || !strncmp(t->name, "xTile.Layers", 12) || !strcmp(t->name, "StardewValley.Farmer") || !strcmp(t->name, "StardewValley.FarmerTeam")|| !strcmp(t->name, "StardewValley.NPC")) {
            int k = 0; while (k < 89 && loc[k].t && loc[k].t != t) k++; loc[k].t = t; loc[k].n++; }
    }
    report("CADENAS muestra %u, %u KB; repetidas %u, %u KB (x8)\n", (unsigned)sn, (unsigned)(sb >> 10), (unsigned)dn, (unsigned)(db >> 10));
    for (int k = 0; k < 8; k++) report("CADENAS hasta %u: %u, %u KB\n", 32u << k, (unsigned)size_n[k], (unsigned)(size_b[k] >> 10));
    for (int k = 0; k < 24; k++) if (a[k].t && a[k].bytes > 60000) report("ARREGLO %s: %u, %u KB, cola en cero %u KB, enteros en cero %u KB\n", ((const DndArray *)0, a[k].t->name), (unsigned)a[k].n, (unsigned)(a[k].bytes >> 10), (unsigned)(a[k].tail >> 10), (unsigned)(a[k].zero >> 10));
    for (int k = 0; k < 90; k++) if (loc[k].t && loc[k].n) report("LUGAR %s %u\n", loc[k].t->name, (unsigned)loc[k].n);
}
#endif
