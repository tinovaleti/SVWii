/* Lector de archivos XNB sin comprimir, para el programa traducido en la consola. No conoce ningun tipo: recorre las tablas de reflejo.c. */
#include "trad.h"
#include "dnd_managed.h"
void rt_con_plan(void *f, void *o, const Desc *const *d, void *const *p, int n); Obj *rt_con_dos(void *f, Obj *o, Obj *a, Obj *b); void rt_llamar_simple(void *f, Obj *o); extern Desc *d_bytes;
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const DndPlan *const *dnd_plans;
uint32_t dnd_plan_count;
#define HEADER ((uint32_t)sizeof(DndObject))
char ultimo_abierto[96]; uint32_t abiertos;      /* para el registro */
enum { BUFFER = 16384, MAX_READERS = 96, MAX_NAME = 512 };
typedef struct { char name[72]; const DndPlan *plan; } Reader;
typedef struct { FILE *file; DndManagedHeap *heap; uint32_t at, have; bool failed; int readers; uint8_t bytes[BUFFER]; Reader reader[MAX_READERS]; } Source;
typedef struct { _Alignas(8) uint8_t data[64]; int64_t i; double d; DndObject *o; } Value;
static Source source; /* un archivo por vez: un dato nunca pide otro mientras se lee */
static char problem[256];

static void fail(Source *s, const char *text) {
    if (!s->failed && !dnd_exception_pending()) { snprintf(problem, sizeof(problem), "%s", text); dnd_exception_throw(DND_EXCEPTION_IO, problem); }
    s->failed = true;
}
static bool stopped(Source *s) { return s->failed || dnd_exception_pending(); }
static uint8_t byte(Source *s) {
    if (s->at == s->have) { s->have = (uint32_t)fread(s->bytes, 1, BUFFER, s->file); s->at = 0; if (!s->have) { fail(s, "Archivo cortado."); return 0; } }
    return s->bytes[s->at++];
}
static uint32_t word(Source *s, int size) { uint32_t v = 0; for (int i = 0; i < size; i++) v |= (uint32_t)byte(s) << (8 * i); return v; }
static uint64_t wide(Source *s) { uint64_t low = word(s, 4); return low | (uint64_t)word(s, 4) << 32; }
static uint32_t packed(Source *s) { uint32_t v = 0; for (int shift = 0; shift < 35; shift += 7) { uint8_t b = byte(s); v |= (uint32_t)(b & 127) << shift; if (!(b & 128)) return v; } fail(s, "Numero invalido."); return 0; }
static uint32_t letter(Source *s) {
    uint32_t c = byte(s); int more = c < 0x80 ? 0 : c < 0xe0 ? 1 : c < 0xf0 ? 2 : 3;
    if (more) c &= 0x3f >> more;
    while (more--) c = c << 6 | (byte(s) & 0x3f);
    return c;
}
static DndString *text(Source *s) {
    static char small[4096]; uint32_t length = packed(s); if (length > 16u << 20) { fail(s, "Texto demasiado largo."); return NULL; } char *at = length < sizeof(small) ? small : malloc(length + 1);
    if (!at) { fail(s, "Texto demasiado largo."); return NULL; }
    for (uint32_t i = 0; i < length && !stopped(s); i++) at[i] = (char)byte(s);
    at[length] = 0; DndString *made = stopped(s) ? NULL : dnd_string_from_utf8(s->heap, at);
    if (at != small) free(at);
    return made;
}
static const DndPlan *find(const char *name, size_t length, int kind) {
    for (uint32_t i = 0; i < dnd_plan_count; i++) if (dnd_plans[i]->kind == kind && !strncmp(dnd_plans[i]->name, name, length) && !dnd_plans[i]->name[length]) return dnd_plans[i];
    return NULL;
}
static bool is_reference(const DndPlan *p) { switch (p->kind) { case DND_PLAN_STRING: case DND_PLAN_CLASS: case DND_PLAN_LIST: case DND_PLAN_DICTIONARY: case DND_PLAN_ARRAY: case DND_PLAN_ANY: case DND_PLAN_CUSTOM: return true; default: return false; } }
static bool is_block(const DndPlan *p) { return p->kind == DND_PLAN_STRUCT || p->kind == DND_PLAN_NULLABLE || p->kind == DND_PLAN_COLOR; }
/* deja el valor como en memoria y dice donde quedo */
static void store(const DndPlan *p, const Value *v, uint8_t *to, uint32_t size);
static void *lugar(const DndPlan *p, Value *v, uint8_t *b) { if (is_block(p)) return v->data; store(p, v, b, is_reference(p) ? 4 : p->size); return b; }
static void dar(DndManagedMethod f, void *o, const DndPlan *p, Value *v, const DndPlan *q, Value *w) { _Alignas(8) uint8_t b[8], c[8]; const Desc *d[2] = { (const Desc *)p->type, q ? (const Desc *)q->type : NULL }; void *x[2] = { lugar(p, v, b), q ? lugar(q, w, c) : NULL }; rt_con_plan((void *)f, o, d, x, q ? 2 : 1); }
static void store(const DndPlan *p, const Value *v, uint8_t *to, uint32_t size) {
    if (is_reference(p)) { memcpy(to, &v->o, sizeof(v->o)); return; }
    if (is_block(p)) { memcpy(to, v->data, p->size); return; }
    if (p->kind == DND_PLAN_SINGLE) { float f = (float)v->d; memcpy(to, &f, 4); return; }
    if (p->kind == DND_PLAN_DOUBLE) { memcpy(to, &v->d, 8); return; }
    if (size == 1) *to = (uint8_t)v->i; else if (size == 2) { uint16_t n = (uint16_t)v->i; memcpy(to, &n, 2); } else if (size == 4) { uint32_t n = (uint32_t)v->i; memcpy(to, &n, 4); } else memcpy(to, &v->i, 8);
}
static DndObject *object(Source *s, const DndPlan *p);
static void value(Source *s, const DndPlan *p, Value *v) {
    memset(v, 0, sizeof(*v));
    switch (p->kind) {
        case DND_PLAN_BOOL: v->i = byte(s) != 0; break;
        case DND_PLAN_BYTE: v->i = byte(s); break;
        case DND_PLAN_SBYTE: v->i = (int8_t)byte(s); break;
        case DND_PLAN_INT16: v->i = (int16_t)word(s, 2); break;
        case DND_PLAN_UINT16: v->i = word(s, 2); break;
        case DND_PLAN_CHAR: v->i = letter(s); break;
        case DND_PLAN_INT32: v->i = (int32_t)word(s, 4); break;
        case DND_PLAN_UINT32: v->i = word(s, 4); break;
        case DND_PLAN_ENUM: v->i = p->size == 1 ? (int64_t)byte(s) : p->size == 2 ? (int64_t)(int16_t)word(s, 2) : p->size == 8 ? (int64_t)wide(s) : (int64_t)(int32_t)word(s, 4); break;
        case DND_PLAN_INT64: case DND_PLAN_UINT64: v->i = (int64_t)wide(s); break;
        case DND_PLAN_SINGLE: { uint32_t raw = word(s, 4); float f; memcpy(&f, &raw, 4); v->d = f; break; }
        case DND_PLAN_DOUBLE: { uint64_t raw = wide(s); memcpy(&v->d, &raw, 8); break; }
        case DND_PLAN_COLOR: { uint32_t raw = word(s, 4); memcpy(v->data, &raw, 4); break; }
        case DND_PLAN_NULLABLE: {
            bool has = byte(s) != 0; if (p->size > sizeof(v->data)) { fail(s, "Dato demasiado grande."); break; }
            if (has) { Value inner; value(s, p->first, &inner); store(p->first, &inner, v->data + p->size - ALIN(p->first->size, ((const Desc *)p->first->type)->al), p->first->size); v->data[0] = 1; }
            break;
        }
        case DND_PLAN_STRUCT:
            if (p->size > sizeof(v->data)) { fail(s, "Dato demasiado grande."); break; }
            for (int i = 0; i < p->member_count && !stopped(s); i++) {
                Value part; value(s, p->members[i].plan, &part);
                if (p->members[i].set) { dar(p->members[i].set, v->data, p->members[i].plan, &part, NULL, NULL); }
                else store(p->members[i].plan, &part, v->data + p->members[i].offset, p->members[i].size);
            }
            break;
        default: v->o = object(s, p);
    }
}
static void members(Source *s, const DndPlan *p, DndObject *made) {
    if (p->base) members(s, p->base, made);
    for (int i = 0; i < p->member_count && !stopped(s); i++) {
        const DndPlanMember *m = &p->members[i]; Value part; value(s, m->plan, &part);
        if (stopped(s)) return;
        if (m->set) { dar(m->set, made, m->plan, &part, NULL, NULL); }
        else store(m->plan, &part, (uint8_t *)made + m->offset, m->size);
    }
}
extern Desc *d_prim[32];
static DndObject *caja(int k, uint32_t v) { Obj *o = rt_nuevo(d_prim[k]); if (k == E_BOOL) *(u8 *)(o + 1) = v != 0; else *(u32 *)(o + 1) = v; return (DndObject *)o; }
static DndObject *object(Source *s, const DndPlan *p) {
    uint32_t id = packed(s); if (!id || stopped(s)) return NULL;
    if (id > (uint32_t)s->readers) { fail(s, "Lector desconocido."); return NULL; }
    const Reader *reader = &s->reader[id - 1];
    if (p->kind == DND_PLAN_ANY) {
        if (!strcmp(reader->name, "StringReader")) return (DndObject *)text(s);
        if (!strcmp(reader->name, "Int32Reader")) return caja(E_I4, word(s, 4));
        if (!strcmp(reader->name, "BooleanReader")) return caja(E_BOOL, byte(s));
        if (!reader->plan) { static char what[128]; snprintf(what, sizeof(what), "Dato sin tipo conocido: %s", reader->name); fail(s, what); return NULL; }
        p = reader->plan;
    }
    if (p->kind == DND_PLAN_CLASS && reader->plan) p = reader->plan;
    switch (p->kind) {
        case DND_PLAN_STRING: return (DndObject *)text(s);
        case DND_PLAN_ARRAY: {
            uint32_t count = word(s, 4); const DndPlan *e = p->first; uint32_t size = is_reference(e) ? sizeof(DndObject *) : e->size;
            DndArray *made = stopped(s) ? NULL : (DndArray *)rt_arreglo((Desc *)p->type, count);
            for (uint32_t i = 0; made && i < count && !stopped(s); i++) { Value v; value(s, e, &v); store(e, &v, made->data + (size_t)i * size, size); }
            return (DndObject *)made;
        }
        case DND_PLAN_CLASS: case DND_PLAN_LIST: case DND_PLAN_DICTIONARY: {
            if (!p->create) { fail(s, "Clase sin constructor vacio."); return NULL; }
            DndObject *volatile made = dnd_object_new(s->heap, p->type); if (!made) return NULL;
            rt_llamar_simple((void *)p->create, (Obj *)made);
            if (p->kind == DND_PLAN_CLASS) { members(s, p, made); return made; }
            uint32_t count = word(s, 4);
            for (uint32_t i = 0; i < count && !stopped(s); i++) {
                Value key, item; value(s, p->first, &key); if (p->second) value(s, p->second, &item);
                if (stopped(s)) break;
                dar(p->add, made, p->first, &key, p->second, &item);
            }
            return made;
        }
        default: fail(s, "Dato que no se puede leer aca."); return NULL;
    }
}
static const DndPlan *plan_of(int64_t type) {
    const char *name = ((const DndType *)(intptr_t)type)->name;
    for (uint32_t i = 0; i < dnd_plan_count; i++) if (!strcmp(dnd_plans[i]->name, name)) return dnd_plans[i];
    static char what[256]; snprintf(what, sizeof(what), "Sin plan de lectura: %s", name); dnd_exception_throw(DND_EXCEPTION_NOT_SUPPORTED, what); return NULL;
}
bool dnd_wii_sd_mount(void);
static FILE *open_file(const DndString *path) {
#ifdef GEKKO
    dnd_wii_sd_mount();
    char name[MAX_NAME] = "sd:/svwii/"; size_t at = 10;
#else
    char name[MAX_NAME] = ""; size_t at = 0;
#endif
    for (uint32_t i = 0; path && i < path->length && at < sizeof(name) - 1; i++) name[at++] = path->chars[i] == '\\' ? '/' : (char)path->chars[i];
    name[at] = 0; { uint32_t k = strlen(name); strcpy(ultimo_abierto, name + (k > 95 ? k - 95 : 0)); abiertos++; } return fopen(name, "rb");
}
int dnd_content_custom(int64_t type) { const DndPlan *p = plan_of(type); return p && p->kind == DND_PLAN_CUSTOM; }
int dnd_content_exists(DndString *path) { FILE *f = open_file(path); if (f) fclose(f); return f != NULL; }
/* Un lector propio del programa: se crea y se le pasa la entrada ya ubicada en los datos. */
DndObject *dnd_content_run(DndManagedHeap *heap, int64_t type, DndObject *input) {
    const DndPlan *p = plan_of(type); if (!p) return NULL;
    DndObject *volatile reader = (DndObject *)rt_nuevo((Desc *)p->base); if (p->create) rt_llamar_simple((void *)p->create, (Obj *)reader);
    return (DndObject *)rt_con_dos((void *)p->add, (Obj *)reader, (Obj *)input, NULL);
}
/* Abre un archivo y pasa la cabecera y la lista de lectores. */
static Source *open_source(DndManagedHeap *heap, const DndString *path) {
    Source *s = &source; s->file = open_file(path); s->heap = heap; s->at = s->have = 0; s->failed = false; s->readers = 0;
    if (!s->file) return NULL;
    setvbuf(s->file, NULL, _IONBF, 0);
    uint32_t mark = word(s, 3); (void)byte(s); (void)byte(s); uint8_t flags = byte(s); (void)word(s, 4);
    if (mark != 0x424e58 || (flags & 0xc0)) fail(s, "No es un XNB sin comprimir.");
    uint32_t count = packed(s); if (count > MAX_READERS) fail(s, "Demasiados lectores.");
    for (uint32_t i = 0; i < count && !stopped(s); i++) {
        char full[MAX_NAME]; uint32_t length = packed(s); Reader *r = &s->reader[i]; r->plan = NULL;
        for (uint32_t n = 0; n < length; n++) { char c = (char)byte(s); if (n < sizeof(full) - 1) full[n] = c; }
        full[length < sizeof(full) - 1 ? length : sizeof(full) - 1] = 0; (void)word(s, 4);
        const char *at = strncmp(full, "Microsoft.Xna.Framework.Content.", 32) ? full : full + 32; size_t end = strcspn(at, ",[");
        if (end >= sizeof(r->name)) end = sizeof(r->name) - 1;
        memcpy(r->name, at, end); r->name[end] = 0;
        if (!strcmp(r->name, "ReflectiveReader`1")) { const char *inner = strstr(at, "[["); if (inner) { inner += 2; r->plan = find(inner, strcspn(inner, ",]"), DND_PLAN_CLASS); } }
    }
    s->readers = (int)count; (void)packed(s);
    return s;
}
static void close_source(Source *s) { fclose(s->file); s->file = NULL; }
/* Lo que queda despues de la cabecera, para los lectores propios del programa. */
DndArray *dnd_content_bytes(DndManagedHeap *heap, DndString *path) {
    Source *s = open_source(heap, path); if (!s) return NULL;
    (void)packed(s);
    long here = stopped(s) ? 0 : ftell(s->file) - (long)(s->have - s->at); DndArray *made = NULL;
    if (!stopped(s) && !fseek(s->file, 0, SEEK_END)) {
        long size = ftell(s->file) - here; fseek(s->file, here, SEEK_SET);
        made = (DndArray *)rt_arreglo(d_bytes, (i32)size);
        if (made && fread(made->data, 1, (size_t)size, s->file) != (size_t)size) fail(s, "Archivo cortado.");
    }
    close_source(s); return dnd_exception_pending() ? NULL : made;
}
DndObject *dnd_content_read(DndManagedHeap *heap, int64_t type, DndString *path) {
    const DndPlan *p = plan_of(type); if (!p) return NULL;
    Source *s = open_source(heap, path); if (!s) return NULL;
    DndObject *made = stopped(s) ? NULL : object(s, p);
    close_source(s); return dnd_exception_pending() ? NULL : made;
}
