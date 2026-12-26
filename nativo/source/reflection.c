/* Reflexion sobre las tablas que genera el conversor. */
#include "dnd_managed.h"
#include <string.h>
#include <stdio.h>

const DndType *const *dnd_program_types;
uint32_t dnd_program_type_count;
#define TYPE(h) ((const DndType *)(intptr_t)(h))
#define HEADER ((uint32_t)sizeof(DndObject))
/* El Int32 en caja tiene relleno en 64 bits: sus datos son siempre 4 bytes. */
#define PAYLOAD(t) ((t) == &DND_TYPE_BOXED_INT32 ? 4u : (t)->instance_size - HEADER)

static const DndMember *member(int64_t type, int index) {
    const DndTypeInfo *info = TYPE(type)->info;
    if (!info || index < 0 || index >= info->member_count) { dnd_exception_throw(DND_EXCEPTION_ARGUMENT, "Miembro inexistente."); return NULL; }
    return &info->members[index];
}
/* "Lista`1|g:..." -> "Lista`1"; si el programa nunca nombra la definicion, devuelve el mismo tipo. */
int64_t dnd_reflect_definition(int64_t type) {
    const char *name = TYPE(type)->name; size_t length = strcspn(name, "|");
    for (uint32_t i = 0; i < dnd_program_type_count; i++) if (!strncmp(dnd_program_types[i]->name, name, length) && !dnd_program_types[i]->name[length]) return (int64_t)(intptr_t)dnd_program_types[i];
    return type;
}
int dnd_reflect_generic_count(int64_t type) { return TYPE(type)->info ? TYPE(type)->info->argument_count : 0; }
int64_t dnd_reflect_generic(int64_t type, int index) { return (int64_t)(intptr_t)TYPE(type)->info->arguments[index]; }
int dnd_reflect_count(int64_t type) { return TYPE(type)->info ? TYPE(type)->info->member_count : 0; }
int dnd_reflect_kind(int64_t type) { return TYPE(type)->info ? TYPE(type)->info->flags : 0; }
DndString *dnd_reflect_name(DndManagedHeap *heap, int64_t type, int index) { return dnd_string_from_utf8(heap, member(type, index)->name); }
int dnd_reflect_flags(int64_t type, int index) { return member(type, index)->flags & (63 | DND_MEMBER_PROPERTY | DND_MEMBER_READ | DND_MEMBER_WRITE); }
int64_t dnd_reflect_type(int64_t type, int index) { return (int64_t)(intptr_t)member(type, index)->type; }
int dnd_reflect_parameter_count(int64_t type, int index) { return member(type, index)->parameter_count; }
int64_t dnd_reflect_parameter(int64_t type, int index, int at) { return (int64_t)(intptr_t)member(type, index)->parameters[at]; }

int dnd_reflect_attribute(int64_t type, int index, int64_t attribute) {
    const DndAttribute *list = member(type, index)->attributes;
    for (int i = 0; list && list[i].type; i++) if (!attribute || dnd_type_is_assignable_from(TYPE(attribute), list[i].type)) return i;
    return -1;
}
int dnd_reflect_attribute_count(int64_t type, int index, int at) { return member(type, index)->attributes[at].count; }
DndString *dnd_reflect_attribute_text(DndManagedHeap *heap, int64_t type, int index, int at, int text) { return dnd_string_from_utf8(heap, member(type, index)->attributes[at].texts[text]); }

/* Los campos estaticos de 4 bytes se guardan con el ancho de un registro; los demas, con el suyo. */
static uint8_t *place(const DndMember *m, const DndType *owner, DndObject *target) {
    if (m->flags & DND_MEMBER_STATIC) return (uint8_t *)m->address;
    if (!target) { dnd_exception_throw(DND_EXCEPTION_NULL_REFERENCE, "Object reference is null."); return NULL; }
    if (!dnd_type_is_assignable_from(owner, target->type)) { dnd_exception_throw(DND_EXCEPTION_ARGUMENT, "El objeto no tiene ese campo."); return NULL; }
    return (uint8_t *)target + HEADER + m->offset;
}
static int wide(const DndMember *m) { return (m->flags & DND_MEMBER_STATIC) && !(m->flags & (DND_MEMBER_FLOAT | DND_MEMBER_STRUCT)) && m->size == 4; }
/* Un Nullable: un byte que dice si hay valor y el valor desde el cuarto byte. */
static DndObject *box_nullable(DndManagedHeap *heap, const DndType *type, const uint8_t *at) {
    if (!at[0]) return NULL;
    DndObject *box = dnd_object_new(heap, type); if (box) memcpy((uint8_t *)box + HEADER, at + 4, PAYLOAD(type)); return box;
}
static DndObject *read_field(DndManagedHeap *heap, const DndMember *m, const uint8_t *at) {
    if (m->flags & DND_MEMBER_REFERENCE) { DndObject *value; memcpy(&value, at, sizeof(value)); return value; }
    if (m->flags & DND_MEMBER_NULLABLE) return box_nullable(heap, m->type, at);
    /* Un tipo que el programa no usa por su nombre: se sabe que hay un valor, pero su caja no alcanza para copiarlo. */
    if (m->type == &DND_TYPE_OBJECT) return dnd_object_new(heap, m->type);
    if (wide(m)) { intptr_t value; memcpy(&value, at, sizeof(value)); return dnd_box_scalar(heap, m->type, (uint64_t)value, PAYLOAD(m->type)); }
    if (!(m->flags & DND_MEMBER_STRUCT)) {
        uint64_t value = 0;
        if (m->size == 1) value = *at; else if (m->size == 2) { uint16_t v; memcpy(&v, at, 2); value = v; } else if (m->size == 4) { uint32_t v; memcpy(&v, at, 4); value = v; } else memcpy(&value, at, 8);
        return dnd_box_scalar(heap, m->type, value, PAYLOAD(m->type));
    }
    DndObject *box = dnd_object_new(heap, m->type);
    if (box) memcpy((uint8_t *)box + HEADER, at, m->size);
    return box;
}
DndObject *dnd_reflect_get(DndManagedHeap *heap, int64_t type, int index, DndObject *target) {
    const DndMember *m = member(type, index);
    if ((m->flags & DND_MEMBER_LITERAL) || !m->type) { dnd_exception_throw(DND_EXCEPTION_NOT_SUPPORTED, "Este campo no se puede leer por reflexion."); return NULL; }
    uint8_t *at = place(m, TYPE(type), target);
    return read_field(heap, m, at);
}
static void write_field(const DndMember *m, uint8_t *at, DndObject *value) {
    if (dnd_gc_marking) dnd_gc_shade(at, m->flags & DND_MEMBER_REFERENCE ? sizeof(value) : m->flags & DND_MEMBER_NULLABLE ? 4 + PAYLOAD(m->type) : m->size);
    if (m->flags & DND_MEMBER_REFERENCE) {
        if (value && m->type && value->type != &DND_TYPE_DELEGATE && !dnd_type_is_assignable_from(m->type, value->type)) { dnd_exception_throw(DND_EXCEPTION_ARGUMENT, "El valor no es del tipo del campo."); return; }
        memcpy(at, &value, sizeof(value)); return;
    }
    if (!value) { memset(at, 0, wide(m) ? sizeof(intptr_t) : m->size); return; }
    if (value->type != m->type || m->type == &DND_TYPE_OBJECT) { dnd_exception_throw(DND_EXCEPTION_ARGUMENT, "El valor no es del tipo del campo."); return; }
    if (m->flags & DND_MEMBER_NULLABLE) { memset(at, 0, m->size); at[0] = 1; memcpy(at + 4, (uint8_t *)value + HEADER, PAYLOAD(m->type)); return; }
    if (wide(m)) { intptr_t v = (intptr_t)dnd_unbox_scalar(value, value->type, m->size); if (m->size == 4) v = (int32_t)v; memcpy(at, &v, sizeof(v)); return; }
    if (!(m->flags & (DND_MEMBER_STRUCT | DND_MEMBER_FLOAT)) && PAYLOAD(m->type) != m->size) {
        /* Los enums cortos ocupan 4 bytes como campo y menos en una caja. */
        int64_t whole = dnd_boxed_integer(value);
        if (m->size == 4) { int32_t v = (int32_t)whole; memcpy(at, &v, 4); } else if (m->size == 2) { int16_t v = (int16_t)whole; memcpy(at, &v, 2); } else if (m->size == 1) *at = (uint8_t)whole; else memcpy(at, &whole, 8);
        return;
    }
    memcpy(at, (uint8_t *)value + HEADER, m->size);
}
void dnd_reflect_set(int64_t type, int index, DndObject *target, DndObject *value) {
    const DndMember *m = member(type, index);
    if (m->flags & DND_MEMBER_LITERAL) { dnd_exception_throw(DND_EXCEPTION_ARGUMENT, "Es una constante."); return; }
    uint8_t *at = place(m, TYPE(type), target);
    write_field(m, at, value);
}
DndObject *dnd_reflect_delegate(DndManagedHeap *heap, int64_t type, int index, DndObject *target) {
    const DndMember *m = member(type, index);
    if (!m->call) { dnd_exception_throw(DND_EXCEPTION_NOT_SUPPORTED, "Metodo sin convertir."); return NULL; }
    return (DndObject *)dnd_managed_delegate_new(heap, target, m->call, !(m->flags & DND_MEMBER_STATIC));
}
DndObject *dnd_reflect_create(DndManagedHeap *heap, int64_t type) {
    const DndTypeInfo *info = TYPE(type)->info;
    if (!info || !info->create) {
        char text[160]; snprintf(text, sizeof(text), "Sin constructor vacio: %s", TYPE(type)->name);
        static char kept[160]; memcpy(kept, text, sizeof(kept)); dnd_exception_throw(DND_EXCEPTION_NOT_SUPPORTED, kept); return NULL;
    }
    DndObject *made = dnd_object_new(heap, TYPE(type)), **slots[] = { &made }; DndGcFrame frame;
    dnd_gc_frame_push(&frame, slots, 1);
    intptr_t arguments[1] = { (intptr_t)made }; info->create(arguments);
    dnd_gc_frame_pop(&frame);
    return made;
}
int dnd_program_types_length(void) { return (int)dnd_program_type_count; }
int64_t dnd_program_type_at(int index) { return (int64_t)(intptr_t)dnd_program_types[index]; }
int64_t dnd_program_type_find(DndString *name) {
    /* "Espacio.Tipo, Ensamblado" y "Espacio.Tipo" son lo mismo aca. */
    uint32_t length = 0; while (length < name->length && name->chars[length] != ',') length++;
    for (uint32_t i = 0; i < dnd_program_type_count; i++) {
        const char *at = dnd_program_types[i]->name; uint32_t n = 0;
        while (n < length && at[n] && (uint8_t)at[n] == name->chars[n]) n++;
        if (n == length && !at[n]) return (int64_t)(intptr_t)dnd_program_types[i];
    }
    return 0;
}
int dnd_reflect_enum_count(int64_t type) { return TYPE(type)->info ? TYPE(type)->info->enum_count : 0; }
DndString *dnd_reflect_enum_name(DndManagedHeap *heap, int64_t type, int index) { return dnd_string_from_utf8(heap, TYPE(type)->info->enum_names[index]); }
int64_t dnd_reflect_enum_value(int64_t type, int index) { return TYPE(type)->info->enum_values[index]; }
DndObject *dnd_reflect_enum_box(DndManagedHeap *heap, int64_t type, int64_t value) { return dnd_box_scalar(heap, TYPE(type), (uint64_t)value, TYPE(type)->instance_size - HEADER); }
static int is_type(const DndObject *box, const char *name) { return box->type->name && !strcmp(box->type->name, name); }
/* Entero dentro de una caja, con su signo; sirve para enums y para numeros. */
/* Los objetos no se mudan: la direccion sirve de identidad. */
int dnd_identity_hash(DndObject *object) { return (int)(((uintptr_t)object >> 3) * 2654435761u); }
int64_t dnd_boxed_integer(DndObject *box) {
    if (!box) { dnd_exception_throw(DND_EXCEPTION_NULL_REFERENCE, "Cannot unbox null."); return 0; }
    uint32_t size = PAYLOAD(box->type); const uint8_t *at = (const uint8_t *)box + HEADER;
    if (box->type->info && (box->type->info->flags & DND_INFO_UNSIGNED)) {
        if (size == 1) return *at;
        if (size == 2) { uint16_t v; memcpy(&v, at, 2); return v; }
        if (size == 4) { uint32_t v; memcpy(&v, at, 4); return (int64_t)v; }
    }
    if (is_type(box, "System.Byte") || is_type(box, "System.Boolean")) return *at;
    if (is_type(box, "System.Single")) { float v; memcpy(&v, at, 4); return (int64_t)v; }
    if (is_type(box, "System.Double")) { double v; memcpy(&v, at, 8); return (int64_t)v; }
    if (size == 1) return *(const int8_t *)at;
    if (size == 2) { int16_t v; memcpy(&v, at, 2); return is_type(box, "System.UInt16") || is_type(box, "System.Char") ? (uint16_t)v : v; }
    if (size == 4) { int32_t v; memcpy(&v, at, 4); return is_type(box, "System.UInt32") ? (int64_t)(uint32_t)v : v; }
    int64_t v = 0; if (size == 8) memcpy(&v, at, 8); else dnd_exception_throw(DND_EXCEPTION_INVALID_CAST, "No es un numero."); return v;
}
void dnd_array_block_copy(DndArray *from, int from_offset, DndArray *to, int to_offset, int count) {
    if (!from || !to) { dnd_exception_throw(DND_EXCEPTION_ARGUMENT_NULL, "Array is null."); return; }
    if (from_offset < 0 || to_offset < 0 || count < 0 || (uint64_t)from_offset + count > (uint64_t)from->length * from->element_size || (uint64_t)to_offset + count > (uint64_t)to->length * to->element_size) { dnd_exception_throw(DND_EXCEPTION_ARGUMENT, "Fuera del arreglo."); return; }
#if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
    /* El programa cuenta los bytes como en una PC: el primero de cada numero es el menos significativo. */
    if (from->element_size != to->element_size || ((from_offset | to_offset | count) & (from->element_size - 1))) {
        uint32_t f = from->element_size - 1, t = to->element_size - 1;
        for (int i = 0; i < count; i++) to->data[(uint32_t)(to_offset + i) ^ t] = from->data[(uint32_t)(from_offset + i) ^ f];
        return;
    }
#endif
    memmove(to->data + to_offset, from->data + from_offset, (size_t)count);
}

/* new object(): lo usa el codigo como llave de lock. */
DndObject *dnd_plain_object_new(DndManagedHeap *heap) { return dnd_object_new(heap, &DND_TYPE_OBJECT); }
/* unbox: direccion del valor guardado en la caja. */
intptr_t dnd_box_payload(DndObject *box) {
    if (!box) dnd_null_reference();
    return (intptr_t)box + HEADER;
}

/* Llamadas por reflexion: los datos viajan en cajas y cada metodo los espera segun su tipo. */
enum { MAX_ARGUMENTS = 4, MAX_RESULT = 64 };
static int is_named(const DndType *t, const char *name) { return t && t->name && !strcmp(t->name, name); }
static int is_float(const DndType *t) { return is_named(t, "System.Single") || is_named(t, "System.Double"); }
static int is_wide(const DndType *t) { return is_named(t, "System.Int64") || is_named(t, "System.UInt64"); }
static int is_enum(const DndType *t) { return t && t->info && (t->info->flags & DND_INFO_ENUM); }
static int is_value(const DndType *t) { return t && ((t->flags & DND_TYPE_FLAG_VALUE_TYPE) || is_enum(t)); }
static int is_scalar(const DndType *t) {
    static const char *const names[] = { "System.Boolean", "System.Byte", "System.SByte", "System.Char", "System.Int16", "System.UInt16", "System.Int32", "System.UInt32", "System.IntPtr", "System.UIntPtr" };
    if (is_enum(t)) return 1;
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) if (is_named(t, names[i])) return 1;
    return 0;
}
static intptr_t invoke(DndManagedMethod call, DndObject *target, int has_target, const DndType *const *types, DndObject *const *values, int count, void *result) {
    intptr_t arguments[MAX_ARGUMENTS + 2]; int64_t wide[MAX_ARGUMENTS]; double real[MAX_ARGUMENTS]; int at = 0;
    if (has_target) arguments[at++] = (intptr_t)target;
    for (int i = 0; i < count; i++, at++) {
        const DndType *t = types[i]; DndObject *value = values[i];
        if (!is_value(t)) { arguments[at] = (intptr_t)value; continue; }
        if (!value) { dnd_exception_throw(DND_EXCEPTION_ARGUMENT, "Falta un valor."); return 0; }
        if (is_float(t)) {
            if (is_named(t, "System.Single")) { float v; memcpy(&v, (uint8_t *)value + HEADER, 4); real[i] = v; } else memcpy(&real[i], (uint8_t *)value + HEADER, 8);
            arguments[at] = (intptr_t)&real[i];
        } else if (is_wide(t)) { wide[i] = dnd_boxed_integer(value); arguments[at] = (intptr_t)&wide[i]; }
        else if (is_scalar(t)) arguments[at] = (intptr_t)dnd_boxed_integer(value);
        else arguments[at] = (intptr_t)value + HEADER;
    }
    arguments[at] = (intptr_t)result;
    return call(arguments);
}
static DndObject *box_result(DndManagedHeap *heap, const DndMember *m, intptr_t value, uint8_t *result) {
    if (!is_value(m->type)) return (DndObject *)value;
    uint32_t size = PAYLOAD(m->type);
    if (is_scalar(m->type)) return dnd_box_scalar(heap, m->type, (uint64_t)value, size);
    if (is_named(m->type, "System.Single")) { double wide; memcpy(&wide, result, 8); float v = (float)wide; memcpy(result, &v, 4); }
    DndObject *box = dnd_object_new(heap, m->type);
    if (box) memcpy((uint8_t *)box + HEADER, result, size);
    return box;
}
DndObject *dnd_reflect_property_get(DndManagedHeap *heap, int64_t type, int index, DndObject *target) {
    const DndMember *m = member(type, index); _Alignas(8) uint8_t result[MAX_RESULT] = { 0 };
    if (!m || !m->call) { dnd_exception_throw(DND_EXCEPTION_NOT_SUPPORTED, "Propiedad sin convertir."); return NULL; }
    if (!(m->flags & DND_MEMBER_STATIC) && !target) { dnd_null_reference(); return NULL; }
    if (is_value(m->type) && PAYLOAD(m->type) > MAX_RESULT) { dnd_exception_throw(DND_EXCEPTION_NOT_SUPPORTED, "Propiedad demasiado grande."); return NULL; }
    intptr_t value = invoke(m->call, target, !(m->flags & DND_MEMBER_STATIC), NULL, NULL, 0, result);
    if (dnd_exception_pending()) return NULL;
    return box_result(heap, m, value, result);
}
void dnd_reflect_property_set(DndManagedHeap *heap, int64_t type, int index, DndObject *target, DndObject *value) {
    const DndMember *m = member(type, index); (void)heap;
    if (!m || !m->address) { dnd_exception_throw(DND_EXCEPTION_NOT_SUPPORTED, "Propiedad sin convertir."); return; }
    if (!(m->flags & DND_MEMBER_STATIC) && !target) { dnd_null_reference(); return; }
    if (value && !dnd_type_is_assignable_from(m->type, value->type)) { dnd_exception_throw(DND_EXCEPTION_ARGUMENT, "El valor no es del tipo de la propiedad."); return; }
    invoke((DndManagedMethod)m->address, target, !(m->flags & DND_MEMBER_STATIC), &m->type, &value, 1, NULL);
}
static int accepts(const DndType *t, const DndObject *value) {
    if (!value) return !is_value(t);
    return value->type == t || (!is_value(t) && dnd_type_is_assignable_from(t, value->type));
}
DndObject *dnd_reflect_construct(DndManagedHeap *heap, int64_t type, DndArray *arguments) {
    const DndTypeInfo *info = TYPE(type)->info; int count = arguments ? (int)arguments->length : 0;
    DndObject *const *values = arguments ? (DndObject *const *)(const void *)arguments->data : NULL;
    for (int i = 0; info && i < info->member_count; i++) {
        const DndMember *m = &info->members[i]; int fits = (m->flags & DND_MEMBER_CONSTRUCTOR) && m->parameter_count == count && count <= MAX_ARGUMENTS;
        for (int n = 0; fits && n < count; n++) fits = accepts(m->parameters[n], values[n]);
        if (!fits) continue;
        DndObject *made = dnd_object_new(heap, TYPE(type)), *given = (DndObject *)arguments, **slots[] = { &made, &given }; DndGcFrame frame;
        dnd_gc_frame_push(&frame, slots, 2); invoke(m->call, made, 1, m->parameters, values, count, NULL); dnd_gc_frame_pop(&frame);
        return made;
    }
    static char kept[160]; snprintf(kept, sizeof(kept), "Sin constructor para esos datos: %s", TYPE(type)->name);
    dnd_exception_throw(DND_EXCEPTION_NOT_SUPPORTED, kept); return NULL;
}
/* Lista de los metodos de un evento, del primero al ultimo. */
DndArray *dnd_delegate_list(DndManagedHeap *heap, DndObject *value) {
    if (!value) { dnd_null_reference(); return NULL; }
    int count = 0; for (DndDelegate *at = (DndDelegate *)value; at; at = at->previous) count++;
    DndObject *list = (DndObject *)dnd_managed_array_new_typed(heap, (uint32_t)count, sizeof(DndObject *), &DND_TYPE_DELEGATE, true), **slots[] = { &list, &value }; DndGcFrame frame;
    dnd_gc_frame_push(&frame, slots, 2);
    DndDelegate *at = (DndDelegate *)value;
    for (int i = count - 1; list && i >= 0; i--, at = at->previous) {
        DndDelegate *copy = (DndDelegate *)dnd_managed_delegate_new(heap, at->target, at->managed_method, at->method == DND_DELEGATE_BOUND);
        if (!copy) break;
        copy->method = at->method; memcpy(((DndArray *)list)->data + i * sizeof(DndObject *), &copy, sizeof(copy));
    }
    dnd_gc_frame_pop(&frame); return (DndArray *)list;
}
/* ArraySegment: { arreglo, desde (byte 8), cuantos (byte 12) }. */
DndArray *dnd_array_segment_copy(DndManagedHeap *heap, intptr_t segment) {
    DndArray *from = *(DndArray **)segment; int32_t start, count; memcpy(&start, (uint8_t *)segment + 8, 4); memcpy(&count, (uint8_t *)segment + 12, 4);
    if (!from) { dnd_null_reference(); return NULL; }
    DndObject *kept = (DndObject *)from, **slots[] = { &kept }; DndGcFrame frame; dnd_gc_frame_push(&frame, slots, 1);
    DndArray *made = dnd_managed_array_new_typed(heap, (uint32_t)count, from->element_size, from->element_type, from->elements_are_references);
    dnd_gc_frame_pop(&frame);
    if (made) memcpy(made->data, ((DndArray *)kept)->data + (size_t)start * from->element_size, (size_t)count * from->element_size);
    return made;
}

const char *dnd_program_version = "";
DndString *dnd_program_version_text(DndManagedHeap *heap) { return dnd_string_from_utf8(heap, dnd_program_version); }

/* Las letras de un texto, para recorrerlo como IEnumerable<char>. */
DndArray *dnd_string_letters(DndManagedHeap *heap, DndString *text) {
    DndArray *made = dnd_managed_array_new_typed(heap, text->length, sizeof(text->chars[0]), &DND_TYPE_CHAR, false);
    if (made) memcpy(made->data, text->chars, text->length * sizeof(text->chars[0]));
    return made;
}

/* XmlSerializer: recorre las tablas de XmlPlans.cs. Las partes de las clases base van primero. */
const DndXmlPlan *const *dnd_xml_plans; uint32_t dnd_xml_plan_count;
enum { XML_NULLABLE = 4, XML_BYTES = 18, XML_CLASS = 19, XML_ARRAY = 21 };
#define PLAN(p) ((const DndXmlPlan *)(intptr_t)(p))
static int all_parts(const DndXmlPlan *p) { int n = 0; for (; p; p = p->base) n += p->part_count; return n; }
static const DndXmlPart *xml_part(const DndXmlPlan *p, int index) {
    int above = all_parts(p->base);
    while (index < above) { p = p->base; above = all_parts(p->base); }
    return &p->parts[index - above];
}
int64_t dnd_xml_find(int64_t type) {
    static struct { const DndType *type; const DndXmlPlan *plan; } seen[256];
    const DndType *t = TYPE(type); unsigned at = (unsigned)((uintptr_t)t >> 4) & 255;
    if (seen[at].type == t && t) return (int64_t)(intptr_t)seen[at].plan;
    for (uint32_t i = 0; i < dnd_xml_plan_count; i++) if (dnd_xml_plans[i]->type == t && t) { seen[at].type = t; seen[at].plan = dnd_xml_plans[i]; return (int64_t)(intptr_t)dnd_xml_plans[i]; }
    return 0;
}
/* Los arreglos comparten un solo tipo: su tabla se busca por el tipo de los elementos. */
int64_t dnd_xml_object(DndObject *value) {
    if (!value) return 0;
    if (!(value->type->flags & DND_TYPE_FLAG_ARRAY)) return dnd_xml_find((int64_t)(intptr_t)value->type);
    const DndType *element = ((DndArray *)value)->element_type;
    for (uint32_t i = 0; i < dnd_xml_plan_count; i++) { const DndXmlPlan *p = dnd_xml_plans[i]; if (element && (p->kind == XML_BYTES ? element == &DND_TYPE_BYTE : p->kind == XML_ARRAY && p->item->type == element)) return (int64_t)(intptr_t)p; }
    return 0;
}
static int same(const char *a, const DndString *b) {
    uint32_t i = 0; for (; i < b->length; i++) if (!a[i] || (uint8_t)a[i] != b->chars[i]) return 0;
    return !a[i];
}
/* El tipo que nombra xsi:type: tiene que servir donde se espera el declarado. */
int64_t dnd_xml_named(int64_t declared, DndString *name) {
    const DndXmlPlan *want = PLAN(declared);
    if (want->kind == 0) for (uint32_t i = 0; i < dnd_xml_plan_count; i++) if (dnd_xml_plans[i]->kind == XML_ARRAY && same(dnd_xml_plans[i]->name, name)) return (int64_t)(intptr_t)dnd_xml_plans[i];
    for (uint32_t i = 0; i < dnd_xml_plan_count; i++) { const DndXmlPlan *p = dnd_xml_plans[i]; if (p->type && p->kind >= XML_CLASS && same(p->name, name) && (!want->type || want->kind == 0 || dnd_type_is_assignable_from(want->type, p->type))) return (int64_t)(intptr_t)p; }
    return 0;
}
int dnd_xml_info(int64_t plan, int what) { const DndXmlPlan *p = PLAN(plan); return what == 0 ? p->kind : what == 1 ? all_parts(p) : p->nullable_item; }
int64_t dnd_xml_item(int64_t plan) { return (int64_t)(intptr_t)PLAN(plan)->item; }
int64_t dnd_xml_type(int64_t plan) { return (int64_t)(intptr_t)PLAN(plan)->type; }
int dnd_xml_shape(int64_t plan, int index) { return xml_part(PLAN(plan), index)->shape; }
int64_t dnd_xml_part_plan(int64_t plan, int index) { return (int64_t)(intptr_t)xml_part(PLAN(plan), index)->plan; }
/* index -1: el tipo, -2: la raiz; lista: el nombre de cada elemento. */
static const char *xml_name(const DndXmlPlan *p, int index, int item) {
    if (index == -1) return p->name;
    if (index == -2) return p->root ? p->root : p->name;
    const DndXmlPart *part = xml_part(p, index);
    return !item ? part->name : part->item ? part->item : part->plan->item->name;
}
DndString *dnd_xml_text(DndManagedHeap *heap, int64_t plan, int index, int item) { return dnd_string_from_utf8(heap, xml_name(PLAN(plan), index, item)); }
int dnd_xml_put(int64_t plan, int index, int item, DndArray *into, int at) {
    const char *text = xml_name(PLAN(plan), index, item); size_t n = strlen(text);
    if ((uint32_t)at + n > into->length) { dnd_exception_throw(DND_EXCEPTION_INDEX_OUT_OF_RANGE, "Nombre XML demasiado largo."); return at; }
    memcpy(into->data + at, text, n); return at + (int)n;
}
/* Los elementos suelen venir en el mismo orden: se busca desde el que sigue al anterior. */
int dnd_xml_part_named(int64_t plan, DndString *name, int after) {
    const DndXmlPlan *p = PLAN(plan); int n = all_parts(p);
    for (int k = 0; k < n; k++) { int i = (after + 1 + k) % n; if (same(xml_part(p, i)->name, name)) return i; }
    return -1;
}
static DndManagedMethod xml_call(DndObject *target, int slot, DndManagedMethod direct) { return slot >= 0 ? dnd_virtual_resolve(target, (uint32_t)slot) : direct; }
int dnd_xml_should(int64_t plan, int index, DndObject *target) {
    const DndXmlPart *part = xml_part(PLAN(plan), index); if (!part->should) return 1;
    intptr_t arguments[2] = { (intptr_t)target, 0 }; return part->should(arguments) != 0;
}
DndObject *dnd_xml_get(DndManagedHeap *heap, int64_t plan, int index, DndObject *target) {
    const DndXmlPart *part = xml_part(PLAN(plan), index); const DndMember *m = &part->at;
    if (!target) { dnd_null_reference(); return NULL; }
    if (!(m->flags & DND_MEMBER_PROPERTY)) {
        const uint8_t *at = (const uint8_t *)target + HEADER + m->offset;
        return part->shape & XML_NULLABLE ? box_nullable(heap, m->type, at) : read_field(heap, m, at);
    }
    _Alignas(8) uint8_t result[MAX_RESULT] = { 0 }; DndManagedMethod call = xml_call(target, part->get_slot, m->call);
    if (!call) { dnd_exception_throw(DND_EXCEPTION_NOT_SUPPORTED, "Propiedad sin convertir."); return NULL; }
    intptr_t value = invoke(call, target, 1, NULL, NULL, 0, result);
    if (dnd_exception_pending()) return NULL;
    return part->shape & XML_NULLABLE ? box_nullable(heap, m->type, value && value != (intptr_t)result ? (const uint8_t *)value : result) : box_result(heap, m, value, result);
}
void dnd_xml_set(int64_t plan, int index, DndObject *target, DndObject *value) {
    const DndXmlPart *part = xml_part(PLAN(plan), index); const DndMember *m = &part->at; _Alignas(8) uint8_t made[MAX_RESULT] = { 0 };
    if (!target) { dnd_null_reference(); return; }
    if (value && m->type && !dnd_type_is_assignable_from(m->type, value->type)) { dnd_exception_throw(DND_EXCEPTION_INVALID_CAST, "El XML trae otro tipo."); return; }
    if ((part->shape & XML_NULLABLE) && value) { made[0] = 1; memcpy(made + 4, (uint8_t *)value + HEADER, PAYLOAD(m->type)); }
    if (!(m->flags & DND_MEMBER_PROPERTY)) {
        uint8_t *at = (uint8_t *)target + HEADER + m->offset;
        if (part->shape & XML_NULLABLE) dnd_struct_set(at, made, 4 + PAYLOAD(m->type)); else write_field(m, at, value);
        return;
    }
    DndManagedMethod call = xml_call(target, part->set_slot, (DndManagedMethod)m->address);
    if (!call) { dnd_exception_throw(DND_EXCEPTION_NOT_SUPPORTED, "Propiedad sin convertir."); return; }
    if (part->shape & XML_NULLABLE) { intptr_t arguments[2] = { (intptr_t)target, (intptr_t)made }; call(arguments); return; }
    invoke(call, target, 1, &m->type, &value, 1, NULL);
}
DndObject *dnd_xml_create(DndManagedHeap *heap, int64_t plan) {
    const DndXmlPlan *p = PLAN(plan);
    if (!p->type || (!p->create && !(p->type->flags & DND_TYPE_FLAG_VALUE_TYPE))) {
        static char text[160]; snprintf(text, sizeof(text), "XML: sin constructor vacio: %s", p->name); dnd_exception_throw(DND_EXCEPTION_INVALID_OPERATION, text); return NULL;
    }
    DndObject *made = dnd_object_new(heap, p->type), **slots[] = { &made }; if (!made || !p->create) return made;
    DndGcFrame frame; dnd_gc_frame_push(&frame, slots, 1);
    intptr_t arguments[1] = { (intptr_t)made }; p->create(arguments);
    dnd_gc_frame_pop(&frame); return made;
}
void dnd_xml_add(int64_t plan, DndObject *target, DndObject *value) {
    const DndXmlPlan *p = PLAN(plan);
    if (!p->add) { static char text[160]; snprintf(text, sizeof(text), "XML: coleccion sin Add: %s", p->name); dnd_exception_throw(DND_EXCEPTION_NOT_SUPPORTED, text); return; }
    if (value && p->item->type && !dnd_type_is_assignable_from(p->item->type, value->type)) { dnd_exception_throw(DND_EXCEPTION_INVALID_CAST, "El XML trae otro tipo."); return; }
    if (p->nullable_item) {
        /* Add(T?): el valor viaja como estructura { HasValue, Value }, igual que en dnd_xml_set. */
        _Alignas(8) uint8_t made[MAX_RESULT] = { 0 };
        if (value) { made[0] = 1; memcpy(made + 4, (uint8_t *)value + HEADER, PAYLOAD(p->item->type)); }
        intptr_t arguments[2] = { (intptr_t)target, (intptr_t)made }; p->add(arguments); return;
    }
    invoke(p->add, target, 1, &p->item->type, &value, 1, NULL);
}
_Alignas(8) uint8_t dnd_omitted_zero[64], dnd_omitted_version[64];
/* Solo baja la cuenta: el bloque conserva su tamano para el recolector. */
void dnd_array_shorten(DndObject *array, int length) { DndArray *a = (DndArray *)array; if (length >= 0 && (uint32_t)length < a->length) a->length = (uint32_t)length; }
int dnd_xml_length(DndObject *array) { return (int)((DndArray *)array)->length; }
DndObject *dnd_xml_at(DndManagedHeap *heap, int64_t plan, DndObject *array, int index) {
    const DndType *t = PLAN(plan)->item->type; uint8_t *data = (uint8_t *)((DndArray *)array)->data;
    if (!is_value(t)) return ((DndObject **)data)[index];
    uint32_t size = PAYLOAD(t); DndObject *box = dnd_object_new(heap, t); if (box) memcpy((uint8_t *)box + HEADER, data + size * (uint32_t)index, size); return box;
}
DndObject *dnd_xml_array(DndManagedHeap *heap, int64_t plan, DndArray *values, int count) {
    const DndType *t = PLAN(plan)->item->type; int refs = !is_value(t); uint32_t size = refs ? (uint32_t)sizeof(DndObject *) : PAYLOAD(t);
    DndArray *made = dnd_managed_array_new_typed(heap, (uint32_t)count, size, t ? t : &DND_TYPE_OBJECT, refs); if (!made) return NULL;
    DndObject **from = (DndObject **)(void *)values->data; uint8_t *to = (uint8_t *)made->data;
    for (int i = 0; i < count; i++) if (refs) ((DndObject **)to)[i] = from[i]; else if (from[i]) memcpy(to + size * (uint32_t)i, (uint8_t *)from[i] + HEADER, size);
    return (DndObject *)made;
}
