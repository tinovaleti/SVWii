/* Lo que la biblioteca pide por nombre o por tipo mientras el programa corre: campos, propiedades, constructores, partes de un XML.
   Reemplaza (rl_) a las funciones de reflection.c que dependen de como llama y guarda los datos el conversor de PC. */
#include "trad.h"
#include "dnd_managed.h"

/* ---- llamar a un metodo traducido con datos que se conocen recien ahora ---- */
typedef struct { u32 g[8]; double f[8], sale; } Registros;
u64 rt_llamar(void *donde, Registros *r);
__asm__(".section .text\n.globl rt_llamar\nrt_llamar:\n"
        " mflr 0\n stw 0,4(1)\n stwu 1,-32(1)\n stw 31,28(1)\n mr 31,4\n mtctr 3\n"
        " lfd 1,32(31)\n lfd 2,40(31)\n lfd 3,48(31)\n lfd 4,56(31)\n lfd 5,64(31)\n lfd 6,72(31)\n lfd 7,80(31)\n lfd 8,88(31)\n"
        " lwz 3,0(31)\n lwz 4,4(31)\n lwz 5,8(31)\n lwz 6,12(31)\n lwz 7,16(31)\n lwz 8,20(31)\n lwz 9,24(31)\n lwz 10,28(31)\n"
        " bctrl\n stfd 1,96(31)\n lwz 31,28(1)\n lwz 0,36(1)\n addi 1,1,32\n mtlr 0\n blr\n");
_Static_assert(__builtin_offsetof(Registros, f) == 32 && __builtin_offsetof(Registros, sale) == 96, "Registros");

typedef struct { Registros r; int g, f; } Llamada;
static bool es_valor(const Desc *d) { return d && d->marcas & D_VALOR; }
static u32 clase(const Desc *d) { return d->clase; }
static void lugar_g(Llamada *l, u32 v) { if (l->g >= 8) dnd_exception_throw(DND_EXCEPTION_NOT_SUPPORTED, "Demasiados datos."); l->r.g[l->g++] = v; }
/* agrega un dato guardado en p, del tipo d */
static void con_dato(Llamada *l, const Desc *d, const void *p) {
    if (!es_valor(d)) { lugar_g(l, *(u32 *)p); return; }
    switch (clase(d)) {
    case E_VT: lugar_g(l, (u32)(uintptr_t)p); break;
    case E_R4: l->r.f[l->f++] = *(float *)p; break;
    case E_R8: memcpy(&l->r.f[l->f++], p, 8); break;
    case E_I8: case E_U8: l->g += l->g & 1; lugar_g(l, ((u32 *)p)[0]); lugar_g(l, ((u32 *)p)[1]); break;
    case E_BOOL: case E_U1: lugar_g(l, *(u8 *)p); break;
    case E_I1: lugar_g(l, *(signed char *)p); break;
    case E_CHAR: case E_U2: lugar_g(l, *(u16 *)p); break;
    case E_I2: lugar_g(l, *(short *)p); break;
    default: lugar_g(l, *(u32 *)p);
    }
}
/* agrega un objeto: el mismo, o lo que lleva adentro si se espera un valor */
static void con_objeto(Llamada *l, const Desc *d, Obj *const *o) {
    if (es_valor(d)) { if (!*o) dnd_exception_throw(DND_EXCEPTION_ARGUMENT, "Falta un valor."); con_dato(l, d, *o + 1); } else lugar_g(l, (u32)(uintptr_t)*o);
}
static void con_este(Llamada *l, const Desc *dueno, Obj *o) { lugar_g(l, (u32)(uintptr_t)(es_valor(dueno) ? o + 1 : o)); }
/* escribe en p lo que devolvio una llamada; las estructuras ya las escribio el metodo */
static void sale(const Llamada *l, const Desc *d, u64 r, void *p) {
    u32 v = r >> 32; if (!es_valor(d)) { *(u32 *)p = v; return; }
    switch (clase(d)) { case E_VT: break; case E_R4: *(float *)p = l->r.sale; break; case E_R8: memcpy(p, &l->r.sale, 8); break; case E_I8: case E_U8: memcpy(p, &r, 8); break;
    default: if (d->extra == 1) *(u8 *)p = v; else if (d->extra == 2) *(u16 *)p = v; else *(u32 *)p = v; }
}
void rt_llamar_simple(void *f, Obj *o) { Llamada l = {.g = 0}; lugar_g(&l, (u32)(uintptr_t)o); rt_llamar(f, &l.r); }

/* ---- leer y escribir un lugar de memoria del tipo d ---- */
static u32 en_nulable(const Desc *d) { return d->al ? d->al : 1; }       /* donde empieza el valor dentro de un Nullable */
static Obj *leer_lugar(const u8 *p, const Desc *d, bool nulable) {
    if (nulable) { if (!*p) return NULL; p += en_nulable(d); }
    if (!es_valor(d)) return *(Obj **)p;
    Obj *o = rt_nuevo((Desc *)d); memcpy(o + 1, p, d->extra); return o;
}
static void poner_lugar(u8 *p, const Desc *d, bool nulable, Obj *o, int mal, const char *que) {
    if (dnd_gc_marking) dnd_gc_shade(p, es_valor(d) ? (nulable ? en_nulable(d) : 0) + d->extra : 4);
    if (nulable) { u32 e = en_nulable(d); if (!o) { memset(p, 0, e + d->extra); return; } *p = 1; p += e; }
    if (!es_valor(d)) { if (o && !rt_es(o, (Desc *)d)) dnd_exception_throw(mal, que); *(Obj **)p = o; return; }
    if (!o) { memset(p, 0, d->extra); return; }
    if (o->tipo != d) dnd_exception_throw(mal, que);
    memcpy(p, o + 1, d->extra);
}

/* ---- reflexion ---- */
#define DE(t) ((const Desc *)(uintptr_t)(t))
static const DndMember *miembro(i64 t, int i) {
    const DndTypeInfo *x = DE(t)->info; if (!x || i < 0 || i >= x->member_count) dnd_exception_throw(DND_EXCEPTION_ARGUMENT, "Miembro inexistente."); return &x->members[i];
}
/* call de un campo estatico: lo que prepara a su clase. */
static u8 *lugar_campo(const DndMember *m, const Desc *d, Obj *o) {
    if (m->flags & DND_MEMBER_STATIC) { if (m->call) ((void (*)(void))m->call)(); return m->address; }
    if (!o) dnd_null_reference(); if (!rt_es(o, (Desc *)d)) dnd_exception_throw(DND_EXCEPTION_ARGUMENT, "El objeto no tiene ese campo.");
    return (u8 *)o + m->offset;
}
Obj *rl_reflect_get(void *h, i64 t, int i, Obj *o) {
    const DndMember *m = miembro(t, i); if (!m->type || m->flags & DND_MEMBER_LITERAL) dnd_exception_throw(DND_EXCEPTION_NOT_SUPPORTED, "Este campo no se puede leer por reflexion.");
    const u8 *p = lugar_campo(m, DE(t), o); const Desc *d = (const Desc *)m->type;
    if (!es_valor(d) && !(m->flags & DND_MEMBER_REFERENCE)) return rt_nuevo((Desc *)d);     /* un valor de un tipo que el programa no usa por su nombre */
    return leer_lugar(p, d, m->flags & DND_MEMBER_NULLABLE);
}
void rl_reflect_set(i64 t, int i, Obj *o, Obj *v) {
    const DndMember *m = miembro(t, i); if (m->flags & DND_MEMBER_LITERAL) dnd_exception_throw(DND_EXCEPTION_ARGUMENT, "Es una constante.");
    u8 *p = lugar_campo(m, DE(t), o); const Desc *d = (const Desc *)m->type;
    if (!es_valor(d) && !(m->flags & DND_MEMBER_REFERENCE)) dnd_exception_throw(DND_EXCEPTION_NOT_SUPPORTED, "Este campo no se puede escribir por reflexion.");
    poner_lugar(p, d, m->flags & DND_MEMBER_NULLABLE, v, DND_EXCEPTION_ARGUMENT, "El valor no es del tipo del campo.");
}
Obj *rl_reflect_delegate(void *h, i64 t, int i, Obj *o, i64 tipo) {      /* address: la version que recibe un primer dato de sobra */
    const DndMember *m = miembro(t, i); if (!m->call || !tipo) dnd_exception_throw(DND_EXCEPTION_NOT_SUPPORTED, "Metodo sin convertir.");
    Obj *d = rt_nuevo((Desc *)DE(tipo)); ((Obj **)d)[2] = o; ((void **)d)[3] = o ? (void *)m->call : m->address; return d;
}
Obj *rl_reflect_create(void *h, i64 t) {
    const Desc *d = DE(t); const DndTypeInfo *x = d->info;
    if (!x || !x->create) { if (es_valor(d)) return rt_nuevo((Desc *)d); char b[200]; snprintf(b, sizeof b, "Sin constructor vacio: %s", d->nombre); dnd_exception_throw(100, b); }
    Obj *o = rt_nuevo((Desc *)d); rt_llamar_simple((void *)x->create, o); return o;
}
/* El tipo ya armado con esa definicion y esos parametros, o 0. */
const Desc *const *rt_genericos; u32 rt_ngenericos;
i64 rl_generic_make(i64 def, DndArray *args) {
    const i64 *a = (const i64 *)(const void *)args->data;
    for (u32 i = 0; i < rt_ngenericos; i++) {
        const DndTypeInfo *x = rt_genericos[i]->info; if (!x || (i64)(intptr_t)x->enum_names != def || x->argument_count != args->length) continue;
        u32 k = 0; while (k < args->length && (i64)(intptr_t)x->arguments[k] == a[k]) k++;
        if (k == args->length) return (i64)(intptr_t)rt_genericos[i];
    }
    return 0;
}
/* Por nombre: los del programa y los basicos. */
i64 rl_program_type_find(DndString *n) {
    i64 r = dnd_program_type_find(n); if (r) return r; extern Desc *d_prim[32]; u32 l = 0; while (l < n->length && n->chars[l] != ',') l++;
    for (int k = 0; k < 32; k++) if (d_prim[k]) { const char *c = d_prim[k]->nombre; u32 i = 0; while (i < l && (u8)c[i] == n->chars[i] && c[i]) i++; if (i == l && !c[i]) return (i64)(intptr_t)d_prim[k]; }
    /* de otras bibliotecas: los que aparecen dentro de algun generico armado */
    for (u32 g = 0; g < rt_ngenericos; g++) { const DndTypeInfo *x = rt_genericos[g]->info; if (x) for (u32 k = 0; k < x->argument_count; k++) { const char *c = x->arguments[k]->name; u32 i = 0; while (i < l && (u8)c[i] == n->chars[i] && c[i]) i++; if (i == l && !c[i]) return (i64)(intptr_t)x->arguments[k]; } }
#ifdef DND_TRACE_THROW
    char q[160]; u32 i = 0; for (; i < n->length && i < 159; i++) q[i] = (char)n->chars[i]; q[i] = 0; printf("tipo que no esta: %s\n", q);
#endif
    return 0;
}
i64 rl_reflect_definition(i64 t) { const DndTypeInfo *x = DE(t)->info; return x && x->argument_count && x->enum_names ? (i64)(intptr_t)x->enum_names : t; }
static Obj *leer_propiedad(void *f, const Desc *dueno, bool estatica, const Desc *d, bool nulable, Obj *o) {
    Llamada l = {.g = 0}; _Alignas(8) u8 b[256]; Obj *r = NULL; void *p = b;
    if (nulable) { if (d->extra > 200) dnd_exception_throw(DND_EXCEPTION_NOT_SUPPORTED, "Propiedad demasiado grande."); *b = 0; lugar_g(&l, (u32)(uintptr_t)b); }
    else if (es_valor(d)) { r = rt_nuevo((Desc *)d); p = r + 1; if (clase(d) == E_VT) lugar_g(&l, (u32)(uintptr_t)p); }
    if (!estatica) con_este(&l, dueno, o); u64 v = rt_llamar(f, &l.r); if (nulable) return leer_lugar(b, d, true); sale(&l, d, v, p); return r ? r : *(Obj **)b;
}
static void poner_propiedad(void *f, const Desc *dueno, bool estatica, const Desc *d, bool nulable, Obj *o, Obj *v) {
    Llamada l = {.g = 0}; _Alignas(8) u8 b[256]; if (!estatica) con_este(&l, dueno, o);
    if (nulable) { if (d->extra > 200) dnd_exception_throw(DND_EXCEPTION_NOT_SUPPORTED, "Propiedad demasiado grande."); poner_lugar(b, d, true, v, DND_EXCEPTION_INVALID_CAST, "El valor es de otro tipo."); lugar_g(&l, (u32)(uintptr_t)b); }
    else con_objeto(&l, d, &v);
    rt_llamar(f, &l.r);
}
Obj *rl_reflect_property_get(void *h, i64 t, int i, Obj *o) {
    const DndMember *m = miembro(t, i); bool e = m->flags & DND_MEMBER_STATIC; if (!m->call) dnd_exception_throw(DND_EXCEPTION_NOT_SUPPORTED, "Propiedad sin convertir."); if (!e && !o) dnd_null_reference();
    return leer_propiedad((void *)m->call, DE(t), e, (const Desc *)m->type, m->flags & DND_MEMBER_NULLABLE, o);
}
void rl_reflect_property_set(void *h, i64 t, int i, Obj *o, Obj *v) {
    const DndMember *m = miembro(t, i); bool e = m->flags & DND_MEMBER_STATIC; const Desc *d = (const Desc *)m->type; if (!m->address) dnd_exception_throw(DND_EXCEPTION_NOT_SUPPORTED, "Propiedad sin convertir."); if (!e && !o) dnd_null_reference();
    if (v && !rt_es(v, (Desc *)d)) dnd_exception_throw(DND_EXCEPTION_ARGUMENT, "El valor no es del tipo de la propiedad.");
    poner_propiedad(m->address, DE(t), e, d, m->flags & DND_MEMBER_NULLABLE, o, v);
}
Obj *rl_reflect_construct(void *h, i64 t, Arr *a) {
    const DndTypeInfo *x = DE(t)->info; int n = a ? a->n : 0; Obj **v = a ? (Obj **)a->d : NULL;
    for (int i = 0; x && i < x->member_count; i++) {
        const DndMember *m = &x->members[i]; bool ok = m->flags & DND_MEMBER_CONSTRUCTOR && m->parameter_count == n;
        for (int k = 0; ok && k < n; k++) { const Desc *p = (const Desc *)m->parameters[k]; ok = !v[k] ? !es_valor(p) : v[k]->tipo == p || !es_valor(p) && rt_es(v[k], (Desc *)p); }
        if (!ok) continue;
        Obj *o = rt_nuevo((Desc *)DE(t)); Llamada l = {.g = 0}; con_este(&l, DE(t), o); for (int k = 0; k < n; k++) con_objeto(&l, (const Desc *)m->parameters[k], &v[k]); rt_llamar((void *)m->call, &l.r); return o;
    }
    char b[200]; snprintf(b, sizeof b, "Sin constructor para esos datos: %s", DE(t)->nombre); dnd_exception_throw(100, b); return NULL;
}
typedef struct { Arr *a; i32 i, n; } Tramo;
Arr *rl_array_segment_copy(void *h, const Tramo *s) {      /* un ArraySegment llega por direccion */
    if (!s || !s->a) return NULL; Arr *r = rt_arreglo(s->a->o.tipo, s->n); memcpy(r->d, s->a->d + s->i * s->a->tam, s->n * s->a->tam); return r;
}

/* ---- XmlSerializer: recorre las tablas de reflejo.c ---- */
extern u32 dnd_xml_plan_count; extern Desc *d_bytes; enum { X_NULABLE = 4, X_BYTES = 18, X_CLASE = 19, X_COLECCION, X_ARREGLO };
#define PLAN(p) ((const DndXmlPlan *)(uintptr_t)(p))
/* En los arreglos y los bytes, create guarda la descripcion del arreglo. */
static const DndXmlPlan *plan_de(const Desc *d) { if (!d) return NULL; for (u32 i = 0; i < dnd_xml_plan_count; i++) { const DndXmlPlan *p = dnd_xml_plans[i]; if (p->kind == X_BYTES || p->kind == X_ARREGLO ? (const Desc *)p->create == d : (const Desc *)p->type == d) return p; } return NULL; }
i64 rl_xml_find(i64 t) {
    static struct { const Desc *d; const DndXmlPlan *p; } visto[256]; const Desc *d = DE(t); u32 k = (uintptr_t)d >> 2 & 255; if (d && visto[k].d == d) return (i64)(intptr_t)visto[k].p;
    const DndXmlPlan *p = plan_de(d); if (p) { visto[k].d = d; visto[k].p = p; } return (i64)(intptr_t)p;
}
i64 rl_xml_object(Obj *o) { return o ? rl_xml_find((i64)(intptr_t)o->tipo) : 0; }
static int partes(const DndXmlPlan *p) { int n = 0; for (; p; p = p->base) n += p->part_count; return n; }
static const DndXmlPart *parte(i64 plan, int i) { const DndXmlPlan *p = PLAN(plan); int a = partes(p->base); while (i < a) { p = p->base; a = partes(p->base); } return &p->parts[i - a]; }
static void *metodo_de(Obj *o, int lugar, const void *directo) { return lugar >= 0 ? o->tipo->v[lugar] : (void *)directo; }
int rl_xml_should(i64 plan, int i, Obj *o) { const DndXmlPart *x = parte(plan, i); if (!x->should) return 1; Llamada l = {.g = 0}; con_este(&l, o->tipo, o); return (rt_llamar((void *)x->should, &l.r) >> 32 & 255) != 0; }
Obj *rl_xml_get(void *h, i64 plan, int i, Obj *o) {
    const DndXmlPart *x = parte(plan, i); const DndMember *m = &x->at; const Desc *d = (const Desc *)m->type; bool nu = x->shape & X_NULABLE; if (!o) dnd_null_reference();
    if (!(m->flags & DND_MEMBER_PROPERTY)) return m->flags & DND_MEMBER_REFERENCE ? *(Obj **)((u8 *)o + m->offset) : leer_lugar((u8 *)o + m->offset, d, nu);
    void *f = metodo_de(o, x->get_slot, m->call); if (!f) dnd_exception_throw(DND_EXCEPTION_NOT_SUPPORTED, "Propiedad sin convertir."); return leer_propiedad(f, o->tipo, false, d, nu, o);
}
void rl_xml_set(i64 plan, int i, Obj *o, Obj *v) {
    const DndXmlPart *x = parte(plan, i); const DndMember *m = &x->at; const Desc *d = (const Desc *)m->type; bool nu = x->shape & X_NULABLE; if (!o) dnd_null_reference();
    if (v && d && !rt_es(v, (Desc *)d)) dnd_exception_throw(DND_EXCEPTION_INVALID_CAST, "El XML trae otro tipo.");
    if (!(m->flags & DND_MEMBER_PROPERTY)) { u8 *p = (u8 *)o + m->offset; if (m->flags & DND_MEMBER_REFERENCE) *(Obj **)p = v; else poner_lugar(p, d, nu, v, DND_EXCEPTION_INVALID_CAST, "El XML trae otro tipo."); return; }
    void *f = metodo_de(o, x->set_slot, m->address); if (!f) dnd_exception_throw(DND_EXCEPTION_NOT_SUPPORTED, "Propiedad sin convertir."); poner_propiedad(f, o->tipo, false, d, nu, o, v);
}
Obj *rl_xml_create(void *h, i64 plan) {
    const DndXmlPlan *p = PLAN(plan); const Desc *d = (const Desc *)p->type;
    if (!d || !p->create && !es_valor(d)) { char b[200]; snprintf(b, sizeof b, "XML: sin constructor vacio: %s", p->name); dnd_exception_throw(DND_EXCEPTION_INVALID_OPERATION, b); }
    Obj *o = rt_nuevo((Desc *)d); if (p->create) rt_llamar_simple((void *)p->create, o); return o;
}
void rl_xml_add(i64 plan, Obj *o, Obj *v) {
    const DndXmlPlan *p = PLAN(plan); const Desc *d = (const Desc *)p->item->type; if (!p->add) dnd_exception_throw(DND_EXCEPTION_NOT_SUPPORTED, "XML: coleccion sin Add.");
    if (v && d && !rt_es(v, (Desc *)d)) dnd_exception_throw(DND_EXCEPTION_INVALID_CAST, "El XML trae otro tipo."); poner_propiedad((void *)p->add, o->tipo, false, d, p->nullable_item, o, v);
}
Obj *rl_xml_at(void *h, i64 plan, Arr *a, int i) { const DndXmlPlan *p = PLAN(plan); return a->refs ? ((Obj **)a->d)[i] : leer_lugar(a->d + a->tam * i, p->nullable_item ? (const Desc *)p->item->type : a->el, p->nullable_item); }
Obj *rl_xml_array(void *h, i64 plan, Arr *v, int n) {
    const DndXmlPlan *p = PLAN(plan); Arr *a = rt_arreglo((Desc *)p->create, n); Obj **de = (Obj **)v->d;
    for (int i = 0; i < n; i++) if (a->refs) ((Obj **)a->d)[i] = de[i]; else poner_lugar(a->d + a->tam * i, p->nullable_item ? (const Desc *)p->item->type : a->el, p->nullable_item, de[i], DND_EXCEPTION_INVALID_CAST, "El XML trae otro tipo.");
    return &a->o;
}

/* ---- lo que necesita contenido.c ---- */
void rt_con_plan(void *f, void *o, const Desc *const *d, void *const *p, int n) {      /* datos en memoria, con su tipo */
    Llamada l = {.g = 0}; lugar_g(&l, (u32)(uintptr_t)o); for (int i = 0; i < n; i++) con_dato(&l, d[i], p[i]); rt_llamar(f, &l.r);
}
Obj *rt_con_dos(void *f, Obj *o, Obj *a, Obj *b) { Llamada l = {.g = 0}; lugar_g(&l, (u32)(uintptr_t)o); lugar_g(&l, (u32)(uintptr_t)a); lugar_g(&l, (u32)(uintptr_t)b); return (Obj *)(uintptr_t)(u32)(rt_llamar(f, &l.r) >> 32); }
