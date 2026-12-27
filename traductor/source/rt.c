/* Apoyo en C del codigo traducido: memoria, textos, conversiones de tipo y excepciones. */
#include "trad.h"
#include <math.h>
#include <setjmp.h>
#include "dnd_managed.h"
Marco *cadena; double k52 = 4503601774854144.0, k52u = 4503599627370496.0; float kcero;
void (*f_falla)(int), (*f_fallacon)(int, Texto *), (*f_noatrapada)(Obj *); Desc *d_prim[32], *d_texto, *d_bytes, *d_letras;
/* ---- memoria: el recolector propio del port (monton.py) ---- */
const DndType *dnd_text_type; DndManagedHeap monton __asm__("rt_monton"); u32 rt_usado; void *rt_pedir(DndManagedHeap *, const DndType *, u32);
void rt_empezar(void *mem, u32 n, u32 *raices_, u32 nr, void *base) {
    static DndRootSet r; static DndGcRootRegistration g; dnd_managed_heap_init(&monton, mem, n); memset(mem, 0, n); r.slots = (DndObject ***)raices_; r.count = r.capacity = nr; dnd_gc_register_roots(&g, &r); dnd_gc_stack_base(base); dnd_text_type = (DndType *)d_texto;
}
static void *reservar(const Desc *d, u32 n) { rt_usado += n; return rt_pedir(&monton, (const DndType *)d, n); }
u32 rt_recolecciones(void) { return monton.collections; } void rt_recolectar(void) { dnd_gc_collect(&monton, NULL); } void rt_apretar(void) { dnd_gc_set_stress(true); }
/* Para medir: junta lo que no se usa y muestra que tipos ocupan mas. */
void dnd_managed_heap_each(DndManagedHeap *h, void (*f)(void *, DndObject *, size_t), void *x);
typedef struct { const Desc *t; u32 n, b; } Cuenta;
static void contar_tipo(void *x, DndObject *o, size_t b) { Cuenta *c = x; u32 i = ((u32)(uintptr_t)o->type >> 2) * 2654435761u >> 19; while (c[i].t && c[i].t != (const Desc *)o->type) i = (i + 1) & 8191; c[i].t = (const Desc *)o->type; c[i].n++; c[i].b += b; }
static int por_bytes(const void *a, const void *b) { u32 x = ((const Cuenta *)a)->b, y = ((const Cuenta *)b)->b; return x < y ? 1 : x > y ? -1 : 0; }
static void mostrar_tipos(int cuantos);
long long rt_ocupado(int cuantos) {
    dnd_gc_collect(&monton, NULL); long long r = (long long)dnd_managed_heap_stats(&monton).live_bytes; if (cuantos) mostrar_tipos(cuantos); return r;
}
static void mostrar_tipos(int cuantos) {
    Cuenta *c = calloc(8192, sizeof *c); if (!c) return; dnd_managed_heap_each(&monton, contar_tipo, c); qsort(c, 8192, sizeof *c, por_bytes);
    for (int i = 0; i < cuantos && c[i].t; i++) printf("  %8u bytes %7u %s\n", (unsigned)c[i].b, (unsigned)c[i].n, c[i].t->nombre); free(c);
}
void rt_censo(void) __attribute__((weak)); long long dnd_heap_live(void) { if (rt_censo) rt_censo(); return (long long)dnd_managed_heap_stats(&monton).live_bytes; }
Obj *rt_nuevo(Desc *d) { return reservar(d, d->tam); }
static void falla(int q) { f_falla(q); __builtin_unreachable(); }
Arr *rt_arreglo(Desc *d, i32 n) { if (n < 0) falla(5); if ((u64)(u32)n * d->extra > 0x7f000000u) falla(4); Arr *a = reservar(d, 24 + n * d->extra); a->n = n; a->tam = d->extra; a->el = d->el; a->refs = d->z0; return a; }
Arr *rt_arreglo_md(Desc *d, u32 g, const i32 *dim) { u64 n = 1; for (u32 i = 0; i < g; i++) { if (dim[i] < 0) falla(5); n *= dim[i]; } if (n * d->extra > 0x7f000000u) falla(4); Arr *a = reservar(d, 24 + ALIN(g * 4, 8) + (u32)n * d->extra); a->n = n; a->tam = d->extra; a->el = d->el; a->refs = d->z0; a->rango = g; memcpy(a->d, dim, g * 4); return a; }
static u8 *datos(Arr *a) { return a->d + (a->rango ? ALIN(a->rango * 4, 8) : 0); }
void rt_llenar(Arr *a, const u8 *s) { u8 *o = datos(a); u32 t = a->el->marcas & D_ENUM ? a->el->el->extra : a->el->extra, n = a->n * a->tam; if (t > 8) t = 1; for (u32 i = 0; i + t <= n; i += t) for (u32 k = 0; k < t; k++) o[i + k] = s[i + t - 1 - k]; }
/* ---- tipos ---- */
static bool sirve(const Desc *t, const Desc *d) { if (t == d) return true; for (const Desc *b = t->base; b; b = b->base) if (b == d) return true; for (u32 i = 0; i < t->nifs; i++) if (t->ifs[i] == d) return true; return false; }
Obj *rt_es(Obj *o, Desc *d) { return o && sirve(o->tipo, d) ? o : NULL; }
Obj *rt_castear(Obj *o, Desc *d) { if (o && !sirve(o->tipo, d)) { char b[1024]; snprintf(b, sizeof b, "Unable to cast object of type '%s' to type '%s'.", o->tipo->nombre, d->nombre); f_fallacon(3, (Texto *)dnd_string_from_utf8(NULL, b)); } return o; }
void *rt_abrir(Obj *o, Desc *d) { if (!o) falla(0); const Desc *t = o->tipo; if (t != d) { const Desc *x = t->marcas & D_ENUM ? t->el : t, *y = d->marcas & D_ENUM ? d->el : d; if (x != y) falla(3); } return o + 1; }
void *rt_buscar(Desc *d, u32 id) { const u32 *t = d->itab; u32 p = (t[0] & id) / 4; while (t[2 + p] != id) { if (t[2 + p] == 0xffffffff) { dnd_exception_throw(DND_EXCEPTION_INVALID_CAST, "Esa clase no tiene la interfaz pedida."); break; } p += 2; } return (void *)(uintptr_t)t[3 + p]; }
void rt_abstracto(void) { rt_falta("metodo abstracto"); }
__asm__(".section .text\n.globl rt_salto_ifc\nrt_salto_ifc:\n lwz 12,48(12)\n lwz 0,0(12)\n and 0,0,11\n add 12,12,0\n1: lwzu 0,8(12)\n cmpw 0,11\n bne 1b\n lwz 12,4(12)\n mtctr 12\n bctr\n");
/* ---- excepciones ---- */
__asm__(".globl rt_ir\nrt_ir:\n mtlr 6\n mtctr 4\n mr 1,5\n li 0,0\n bctr\n");      /* rt_ir(objeto, destino, pila, vuelta) */
void rt_ir(Obj *, u32, u32, u32) __attribute__((noreturn));
static DndEhFrame *ehc; static Marco marcos_c[64]; static int nmc; static Obj *actual;
static bool en_final; static void contar(void); extern void (*al_morir)(const char *);
static void seguir(Obj *x, Marco *f, u32 k) {
    for (;;) {
        while (!k) { cadena = f->ant; f = cadena; if (!f) { en_final = true; f_noatrapada(x); if (al_morir) contar(); fflush(stdout); exit(1); } if (f->est < 0) { DndEhFrame *e = (void *)f->tab; actual = x; longjmp(e->environment, 1); } k = f->est; }
        const u32 *c = f->tab + 1 + 5 * (k - 1);
        if (c[0] == 0) { if (sirve(x->tipo, (Desc *)(uintptr_t)c[1])) { f->est = c[4]; rt_ir(x, c[2], f->sp, 0); } k = c[3]; continue; }
        f->est = c[4]; rt_ir(x, c[0] == 1 ? c[1] : c[2], f->sp, 0);
    }
}
const char *rt_avisar;      /* pruebas: cuenta cada excepcion cuyo tipo lleve este texto */
u32 rt_traza[16];      /* de donde salio la ultima excepcion */
extern void (*al_morir)(const char *); static bool en_final;
/* Para medir: que metodos estan corriendo. */
void SYS_Report(const char *, ...) __attribute__((weak));
void rt_quien(void) { if (!SYS_Report) return; char b[4096]; u32 *s = __builtin_frame_address(0); for (int i = 0; i < 26 && s && *s; i++) { s = (u32 *)(uintptr_t)*s; const char *n = rt_donde(s[1], b); if (*n != '?') SYS_Report("  quien %s\n", n); } }
static void contar(void) { char b[4096]; for (int i = 0; i < 16 && rt_traza[i]; i++) printf("  en %s %08x\n", rt_donde(rt_traza[i], b), (unsigned)rt_traza[i]); }
void rt_tirar(Obj *o) { if (!o) falla(0); u32 *q = __builtin_frame_address(0); int nt = 0; for (; nt < 15 && q && *q; nt++) { q = (u32 *)(uintptr_t)*q; rt_traza[nt] = q[1]; } rt_traza[nt] = 0; if (rt_avisar && strstr(o->tipo->nombre, rt_avisar)) { Texto *m = *(Texto **)(o + 1); printf("tirada %s ", o->tipo->nombre); for (int i = 0; m && i < m->n && i < 160; i++) putchar(m->c[i] < 128 ? m->c[i] : '?'); putchar('\n'); if (!strstr(o->tipo->nombre, "ContentLoad") && !strstr(o->tipo->nombre, "MissingMethod")) contar(); } Marco z = {cadena, 0, NULL, 0}; seguir(o, &z, 0); __builtin_unreachable(); }
void rt_seguir(Obj *o, u32 k) { seguir(o, cadena, cadena->tab[1 + 5 * (k - 1) + 3]); __builtin_unreachable(); }
/* Lo que el traductor no conoce: avisa una vez y tira la misma excepcion que el conversor de PC. */
bool rt_corta_falta;
void rt_falta(const char *n) {
    static const char *vistas[64]; static int nv; bool vista = false; for (int i = 0; i < nv; i++) vista |= vistas[i] == n;
    if (!vista) { if (nv < 64) vistas[nv++] = n; printf("SIN CONVERTIR: %s\n", n); char b[4096]; u32 *s = __builtin_frame_address(0); for (int i = 0; i < 6 && s && *s; i++) { s = (u32 *)(uintptr_t)*s; printf("  en %s\n", rt_donde(s[1], b)); } fflush(stdout); }
    if (rt_corta_falta) exit(4);
    char t[512]; snprintf(t, sizeof t, "Sin convertir: %s", n); dnd_exception_throw(DND_EXCEPTION_NOT_SUPPORTED, t); __builtin_unreachable();
}
void rt_falla_en(int q) { falla(q); }
/* Las funciones en C que atrapan (numeric.c) entran en la misma cadena. */
void dnd_eh_push(DndEhFrame *f) { Marco *m = &marcos_c[nmc++ & 63]; m->ant = cadena; m->est = -1; m->tab = (void *)f; f->previous = ehc; ehc = f; cadena = m; }
void dnd_eh_pop(DndEhFrame *f) { ehc = f->previous; if (cadena && cadena->est < 0) cadena = cadena->ant; nmc--; }
bool dnd_exception_pending(void) { return actual != NULL; } DndObject *dnd_exception_object(void) { return (DndObject *)actual; } void dnd_exception_clear(void) { actual = NULL; } void dnd_exception_rethrow(void) { Obj *o = actual; actual = NULL; rt_tirar(o); } void dnd_exception_rethrow_current(void) { dnd_exception_rethrow(); }
void dnd_exception_throw_object(DndObject *o) { rt_tirar((Obj *)o); }
void dnd_exception_throw(DndExceptionKind k, const char *m) {
    if (k == DND_EXCEPTION_NULL_REFERENCE) falla(0); if (k == DND_EXCEPTION_INDEX_OUT_OF_RANGE) falla(1); if (k == DND_EXCEPTION_DIVIDE_BY_ZERO) falla(2); if (k == DND_EXCEPTION_OUT_OF_MEMORY) falla(4);
    f_fallacon(k, m ? (Texto *)dnd_string_from_utf8(NULL, m) : NULL);
}
void dnd_null_reference(void) { falla(0); __builtin_unreachable(); }
/* ---- textos ---- */
static Texto *texto(u32 n) { Texto *t = reservar(d_texto, 12 + 2 * n + 2); t->n = n; return t; }
DndString *dnd_string_from_utf16(DndManagedHeap *h, const u16 *c, u32 n) { Texto *t = texto(n); if (c) memcpy(t->c, c, n * 2); return (DndString *)t; }
DndString *dnd_string_from_utf8(DndManagedHeap *h, const char *s) {
    u32 n = strlen(s), k = 0; Texto *t = texto(n); const u8 *p = (u8 *)s;
    while (*p) { u32 c = *p++; int m = c >= 0xf0 ? 3 : c >= 0xe0 ? 2 : c >= 0xc0 ? 1 : 0; if (m) c &= 0x3f >> m; while (m-- && (*p & 0xc0) == 0x80) c = c << 6 | (*p++ & 0x3f); if (c > 0xffff) { c -= 0x10000; t->c[k++] = 0xd800 | c >> 10; c = 0xdc00 | (c & 0x3ff); } t->c[k++] = c; } t->n = k; return (DndString *)t;
}
DndString *dnd_string_repeat(DndManagedHeap *h, int c, int n) { if (n < 0) f_fallacon(14, (Texto *)dnd_string_from_utf8(NULL, "count")); Texto *t = texto(n); for (int i = 0; i < n; i++) t->c[i] = c; return (DndString *)t; }
static Texto *ascii(const char *s) { return (Texto *)dnd_string_from_utf8(NULL, s); }
/* Arreglo de numeros de 4 bytes para uso interno. */
static Desc *palabras(void) { static union { Desc d; u8 b[D_VT]; } p; if (!p.d.tam) { memcpy(p.b, d_bytes, D_VT); p.d.nombre = "paginas de mapa"; p.d.nvt = 0; p.d.el = d_prim[E_U4]; p.d.extra = 4; } return &p.d; }
/* La casilla de un mapa: puede estar guardada como numero (ver managed_runtime.c). */
DndTileLayout dnd_tile_layout; const DndType *dnd_lazy_owner; u32 dnd_lazy_field; Desc *rt_que_perezoso; void *rt_hace_perezoso; DndManagedHeap *dnd_value_heap = &monton;
void *rt_casillero(DndArray *a, u32 i); void rt_llamar_simple(void *f, Obj *o);
void *rt_casilla(Arr *a, i32 i, i32 j) {
    if (!a) dnd_null_reference(); const u32 *n = (const u32 *)(void *)a->d; if ((u32)i >= n[0] || (u32)j >= n[1]) dnd_exception_throw(DND_EXCEPTION_INDEX_OUT_OF_RANGE, "Array index out of bounds.");
    if (a->el == (const Desc *)dnd_tile_layout.element) return rt_casillero((DndArray *)a, i * n[1] + j); return (Obj **)(void *)(a->d + 8) + i * n[1] + j;
}
/* Un campo que nace vacio y se crea al leerlo. */
Obj *rt_perezoso(Obj *o) {
    if (!o) dnd_null_reference(); Obj **c = (Obj **)(void *)((u8 *)o + dnd_lazy_field);
    if (!*c) { Obj *n = rt_nuevo(rt_que_perezoso); rt_llamar_simple(rt_hace_perezoso, n); *c = n; } return *c;
}
/* El objeto de un campo que nace en null (ver Vago en cambios.c). mirar: alcanza con uno vacio, comun a todos. */
Obj *rt_vago(Obj *o, const Vago *v, u32 mirar) {
    if (!o) dnd_null_reference(); Obj **c = (Obj **)(void *)((u8 *)o + v->off); if (*c) return *c; if (mirar) { c = (Obj **)(void *)v->comun; if (*c) return *c; }
    Obj *n = rt_nuevo(v->que); rt_llamar_simple(v->hace, n); *c = n; return n;
}
DndArray *dnd_managed_array_new_typed(DndManagedHeap *h, u32 n, u32 tam, const DndType *el, bool refs) { Desc *d = tam == 1 ? d_bytes : tam == 2 ? d_letras : tam == 4 ? palabras() : NULL; if (!d) morir("arreglo desde C de %u bytes", tam); return (DndArray *)rt_arreglo(d, n); }
DndArray *dnd_managed_array_new(DndManagedHeap *h, u32 n, u32 tam) { return dnd_managed_array_new_typed(h, n, tam, NULL, false); }
DndObject *dnd_object_new(DndManagedHeap *h, const DndType *t) { return (DndObject *)rt_nuevo((Desc *)t); }
Texto *in_textol(i64 v) { char b[24], *p = b + 23; *p = 0; u64 x = v < 0 ? -(u64)v : (u64)v; do *--p = '0' + x % 10; while (x /= 10); if (v < 0) *--p = '-'; return ascii(p); }
Texto *in_textou(u64 x) { char b[24], *p = b + 23; *p = 0; do *--p = '0' + x % 10; while (x /= 10); return ascii(p); }
DndString *dnd_string_from_i64(DndManagedHeap *h, i64 v) { return (DndString *)in_textol(v); } DndString *dnd_string_from_u64(DndManagedHeap *h, u64 v) { return (DndString *)in_textou(v); }
extern DndString *dnd_format_float(DndManagedHeap *, double, int, DndString *);
i64 in_bitsd(double v) { union { double d; i64 i; } u; u.d = v; return u.i; } double in_debitsd(i64 v) { union { double d; i64 i; } u; u.i = v; return u.d; } i32 in_bitsf(float v) { union { float d; i32 i; } u; u.d = v; return u.i; } float in_debitsf(i32 v) { union { float d; i32 i; } u; u.i = v; return u.d; }
Texto *in_textof(float v) { return (Texto *)dnd_format_float(NULL, v, 1, NULL); } Texto *in_textod(double v) { return (Texto *)dnd_format_float(NULL, v, 0, NULL); }
Texto *in_unir(Texto *a, Texto *b) { u32 n = a ? a->n : 0, m = b ? b->n : 0; if (!m && a) return a; if (!n && b) return b; Texto *t = texto(n + m); if (n) memcpy(t->c, a->c, n * 2); if (m) memcpy(t->c + n, b->c, m * 2); return t; }
Texto *in_unirvarios(Arr *v) { u32 n = 0; Texto **s = (Texto **)v->d; for (u32 i = 0; i < v->n; i++) if (s[i]) n += s[i]->n; Texto *t = texto(n); n = 0; for (u32 i = 0; i < v->n; i++) if (s[i]) { memcpy(t->c + n, s[i]->c, s[i]->n * 2); n += s[i]->n; } return t; }
i32 in_iguales(Texto *a, Texto *b) { return a == b || (a && b && a->n == b->n && !memcmp(a->c, b->c, a->n * 2)); } i32 in_orden(Texto *a, Texto *b) { if (a == b) return 0; if (!a) return -1; if (!b) return 1; u32 n = a->n < b->n ? a->n : b->n; for (u32 i = 0; i < n; i++) if (a->c[i] != b->c[i]) return a->c[i] < b->c[i] ? -1 : 1; return a->n < b->n ? -1 : a->n > b->n; }
i32 in_resumen(Texto *a) { u32 h = 2166136261u; for (u32 i = 0; i < a->n; i++) h = (h ^ a->c[i]) * 16777619u; return h; }
Texto *in_nt1(Arr *c) { return (Texto *)dnd_string_from_utf16(NULL, c ? (u16 *)c->d : NULL, c ? c->n : 0); }
Texto *in_nt3(Arr *c, i32 a, i32 n) { if (!c) dnd_exception_throw(DND_EXCEPTION_ARGUMENT_NULL, "value"); if (a < 0 || n < 0 || (u32)a + (u32)n > c->n) dnd_exception_throw(DND_EXCEPTION_ARGUMENT_OUT_OF_RANGE, "startIndex"); return (Texto *)dnd_string_from_utf16(NULL, (u16 *)c->d + a, n); }
Texto *in_nt2(u32 c, i32 n) { return (Texto *)dnd_string_repeat(NULL, c, n); }
void in_escribir(Texto *t) { if (en_final && al_morir) { char b[512]; u32 n = 0; for (; n < t->n && n < 500; n++) b[n] = t->c[n] < 128 ? t->c[n] : '?'; b[n] = 0; al_morir(b); } for (u32 i = 0; i < t->n; i++) { u32 c = t->c[i]; if (c >= 0xd800 && c < 0xdc00 && i + 1 < t->n) c = 0x10000 + ((c & 0x3ff) << 10 | (t->c[++i] & 0x3ff)); if (c < 0x80) putchar(c); else if (c < 0x800) { putchar(0xc0 | c >> 6); putchar(0x80 | (c & 0x3f)); } else if (c < 0x10000) { putchar(0xe0 | c >> 12); putchar(0x80 | (c >> 6 & 0x3f)); putchar(0x80 | (c & 0x3f)); } else { putchar(0xf0 | c >> 18); putchar(0x80 | (c >> 12 & 0x3f)); putchar(0x80 | (c >> 6 & 0x3f)); putchar(0x80 | (c & 0x3f)); } } }
/* ---- objetos ---- */
i32 in_lugar(Obj *o) { return (i32)((uintptr_t)o >> 3); } Texto *in_nombretipo(Obj *o) { return ascii(o->tipo->nombre); } i32 in_mismotipo(Obj *a, Obj *b) { return a->tipo == b->tipo; }
i32 in_refs(Obj *o) { return o->tipo->nrefs; } Obj *in_ref(Obj *o, i32 i) { return *(Obj **)((u8 *)o + o->tipo->refs[i]); }
i32 in_igualdato(Obj *a, Obj *b) { const Desc *d = a->tipo; u8 *p = (u8 *)a, *q = (u8 *)b; u32 k = 0; for (u32 i = 8; i < 8 + d->extra; i++) { if (k < d->nrefs && i == d->refs[k]) { i += 3; k++; continue; } if (p[i] != q[i]) return 0; } return 1; }
i32 in_resumendato(Obj *a) { const Desc *d = a->tipo; u8 *p = (u8 *)a; u32 k = 0, h = 17; for (u32 i = 8; i < 8 + d->extra; i++) { if (k < d->nrefs && i == d->refs[k]) { i += 3; k++; continue; } h = h * 31 + p[i]; } return h; }
Obj *in_copia(Obj *o) { u32 n = o->tipo->tam; if (o->tipo->marcas & D_ARREGLO) { Arr *a = (Arr *)o; n = 24 + (a->rango ? ALIN(a->rango * 4, 8) : 0) + a->n * a->tam; } else if (o->tipo == d_texto) return o; Obj *r = reservar(o->tipo, n); memcpy(r + 1, o + 1, n - 8); return r; }
i32 in_rango(Arr *a) { return a->rango ? a->rango : 1; } i32 in_largo(Arr *a, i32 d) { return a->rango ? ((i32 *)a->d)[d] : (i32)a->n; }
/* ---- avisos al recolector (ver gen.c) ---- */
u32 *rt_avisos[2];
void rt_marcando(bool si) {
    static u32 antes[2]; static bool ya; if (si == ya) return; ya = si;
    for (int k = 0; k < 2; k++) {
        u32 *p = rt_avisos[k], f = (u32)(uintptr_t)(k == AV_UNA ? rt_aviso_una : rt_aviso_varias); if (!p) continue;
        if (si) { antes[k] = *p; *p = 0x48000000 | (f - (u32)(uintptr_t)p & 0x3fffffc); } else *p = antes[k];
        __asm__ volatile("dcbst 0,%0; sync; icbi 0,%0; sync; isync" : : "r"(p) : "memory");
    }
}
/* Llegan desde el final comun con la direccion en r12 y el valor en r11, o la direccion en r11 y el largo en r0. El metodo que avisa
   no cuenta con que se le toque ningun otro registro. */
__asm__(".text\n"
    ".globl rt_aviso_una\n"
    "rt_aviso_una:\n"
    " lwz 0,0(12)\n"
    " cmpwi 0,0\n"
    " beq 1f\n"
    " mflr 0\n"
    " stw 0,4(1)\n"
    " stwu 1,-64(1)\n"
    " stw 3,8(1)\n"
    " stw 4,12(1)\n"
    " stw 5,16(1)\n"
    " stw 6,20(1)\n"
    " stw 7,24(1)\n"
    " stw 8,28(1)\n"
    " stw 9,32(1)\n"
    " stw 10,36(1)\n"
    " stw 11,40(1)\n"
    " stw 12,44(1)\n"
    " mr 3,12\n"
    " li 4,4\n"
    " bl dnd_gc_shade\n"
    " lwz 0,68(1)\n"
    " mtlr 0\n"
    " lwz 3,8(1)\n"
    " lwz 4,12(1)\n"
    " lwz 5,16(1)\n"
    " lwz 6,20(1)\n"
    " lwz 7,24(1)\n"
    " lwz 8,28(1)\n"
    " lwz 9,32(1)\n"
    " lwz 10,36(1)\n"
    " lwz 11,40(1)\n"
    " lwz 12,44(1)\n"
    " addi 1,1,64\n"
    "1:\n"
    " stw 11,0(12)\n"
    " blr\n"
    ".globl rt_aviso_varias\n"
    "rt_aviso_varias:\n"
    " mtctr 0\n"
    " mflr 0\n"
    " stw 0,4(1)\n"
    " stwu 1,-64(1)\n"
    " stw 3,8(1)\n"
    " stw 4,12(1)\n"
    " stw 5,16(1)\n"
    " stw 6,20(1)\n"
    " stw 7,24(1)\n"
    " stw 8,28(1)\n"
    " stw 9,32(1)\n"
    " stw 10,36(1)\n"
    " stw 11,40(1)\n"
    " stw 12,44(1)\n"
    " mr 3,11\n"
    " mfctr 4\n"
    " bl dnd_gc_shade\n"
    " lwz 0,68(1)\n"
    " mtlr 0\n"
    " lwz 3,8(1)\n"
    " lwz 4,12(1)\n"
    " lwz 5,16(1)\n"
    " lwz 6,20(1)\n"
    " lwz 7,24(1)\n"
    " lwz 8,28(1)\n"
    " lwz 9,32(1)\n"
    " lwz 10,36(1)\n"
    " lwz 11,40(1)\n"
    " lwz 12,44(1)\n"
    " addi 1,1,64\n"
    " blr\n");
static void aviso(const Arr *a, void *p, u32 n) { if (dnd_gc_marking && (a->refs || a->el->nrefs)) dnd_gc_shade(p, n); }
void in_vaciar(Arr *a, i32 i, i32 n) { aviso(a, datos(a) + i * a->tam, n * a->tam); memset(datos(a) + i * a->tam, 0, n * a->tam); }
Obj *in_leer(Arr *a, i32 i) { u8 *p = datos(a) + i * a->tam; if (a->refs) return *(Obj **)p; Obj *o = rt_nuevo((Desc *)a->el); memcpy(o + 1, p, a->tam); return o; }
void in_poner(Arr *a, i32 i, Obj *o) { u8 *p = datos(a) + i * a->tam; aviso(a, p, a->tam); if (a->refs) { if (o && !sirve(o->tipo, a->el)) falla(3); *(Obj **)p = o; } else if (!o) memset(p, 0, a->tam); else memcpy(p, rt_abrir(o, (Desc *)a->el), a->tam); }
void in_copiar(Arr *a, i32 i, Arr *b, i32 j, i32 n) { if (a->refs == b->refs && a->tam == b->tam) { if (a->refs && !sirve(a->el, b->el)) { for (i32 k = 0; k < n; k++) in_poner(b, j + k, in_leer(a, i + k)); return; } aviso(b, datos(b) + j * b->tam, n * a->tam); memmove(datos(b) + j * b->tam, datos(a) + i * a->tam, n * a->tam); } else for (i32 k = 0; k < n; k++) in_poner(b, j + k, in_leer(a, i + k)); }
static bool con_signo(const Desc *u) { return strcmp(u->nombre, "System.Byte") && strncmp(u->nombre, "System.U", 8); }
static i64 entero(Obj *o, bool sg) { void *p = o + 1; switch (o->tipo->extra) { case 1: return sg ? *(signed char *)p : *(u8 *)p; case 2: return sg ? *(short *)p : *(u16 *)p; case 4: return sg ? *(i32 *)p : (i64)*(u32 *)p; default: return *(i64 *)p; } }
i32 in_conbandera(Obj *a, Obj *b) { u64 x = entero(a, false), y = entero(b, false); return (x & y) == y; } i32 in_ordenenum(Obj *a, Obj *b) { if (!b) return 1; bool s = con_signo(a->tipo->el); i64 x = entero(a, s), y = entero(b, s); return s ? (x > y) - (x < y) : ((u64)x > (u64)y) - ((u64)x < (u64)y); }
Texto *in_parte(Texto *t, i32 a, i32 n) { return (Texto *)dnd_string_from_utf16(NULL, t->c + a, n); }
Texto *in_textoenum(Obj *o); extern DndString *dnd_format_integer(DndManagedHeap *, i64, int, DndString *);
Texto *in_conformato(Obj *o, Texto *f, Obj *p) {
    const Desc *d = o->tipo; if (d->marcas & D_ENUM) { if (!f || !f->n || f->c[0] == 'G' || f->c[0] == 'g' || f->c[0] == 'F' || f->c[0] == 'f') return in_textoenum(o); d = d->el; }
    if (!strcmp(d->nombre, "System.Single")) return (Texto *)dnd_format_float(NULL, *(float *)(o + 1), 1, (DndString *)f); if (!strcmp(d->nombre, "System.Double")) return (Texto *)dnd_format_float(NULL, in_debitsd(*(i64 *)(o + 1)), 0, (DndString *)f);
    bool s = con_signo(d); return (Texto *)dnd_format_integer(NULL, entero(o, s), d->extra * 16 | !s, (DndString *)f);
}
Texto *in_textoenum(Obj *o) { const DndTypeInfo *x = o->tipo->info; bool s = !(x->flags & DND_INFO_UNSIGNED); i64 v = entero(o, s); for (u32 i = 0; i < x->enum_count; i++) if (x->enum_values[i] == v) return ascii(x->enum_names[i]); if (x->flags & DND_INFO_FLAGS && v) { Texto *t = (Texto *)dnd_enum_text(NULL, v, x->enum_names, x->enum_values, x->enum_count, true); if (t && t->n && t->c[0] != '-' && (t->c[0] < '0' || t->c[0] > '9')) return t; } return s ? in_textol(v) : in_textou(v); }
/* ---- cuentas de 64 bits y conversiones ---- */
i64 rt_div(i64 a, i64 b) { return b == -1 ? -(u64)a : a / b; } i64 rt_mod(i64 a, i64 b) { return b == -1 ? 0 : a % b; } u64 rt_divu(u64 a, u64 b) { return a / b; } u64 rt_modu(u64 a, u64 b) { return a % b; }
i64 rt_shl(i64 a, i32 n) { return (u64)a << (n & 63); } i64 rt_shr(i64 a, i32 n) { return a >> (n & 63); } i64 rt_shru(i64 a, i32 n) { return (u64)a >> (n & 63); }
double rt_l2d(i64 a) { return a; } double rt_ul2d(u64 a) { return a; } float rt_l2f(i64 a) { return a; } double rt_fmod(double a, double b) { return fmod(a, b); }
i64 rt_d2l(double d) { return d != d ? 0 : d >= 9223372036854775807.0 ? INT64_MIN : d <= -9223372036854775808.0 ? INT64_MIN : (i64)d; } u64 rt_d2ul(double d) { return d != d ? 0 : d >= 18446744073709551615.0 ? UINT64_MAX : d < 0 ? (u64)(i64)d : (u64)d; } u32 rt_d2u(double d) { return d != d ? 0 : (u32)rt_d2l(d); }
_Static_assert(__builtin_offsetof(Desc, itab) == D_ITAB && __builtin_offsetof(Desc, v) == D_VT, "Desc");

/* ---- lo que pide la biblioteca sobre los tipos ---- */
bool dnd_type_is_assignable_from(const DndType *t, const DndType *a) { return a && t && sirve((const Desc *)a, (const Desc *)t); }
int32_t dnd_array_rank(DndArray *a) { return in_rango((Arr *)a); }
DndString *dnd_type_display_name(DndManagedHeap *h, i64 t, int todo) { const char *n = ((Desc *)(uintptr_t)t)->nombre, *p = n; if (!todo) for (const char *q = n; *q && *q != '['; q++) if (*q == '.' || *q == '+') p = q + 1; return dnd_string_from_utf8(NULL, p); }
void rt_poner(Arr *a, Obj **p, Obj *o) { if (o && o->tipo != a->el && !sirve(o->tipo, a->el)) falla(6); aviso(a, p + 6, 4); p[6] = o; }
i64 rt_cuenta_ov(i64 a, i64 b, u32 que) {
    u32 op = que & 255; bool un = que & 256, l = que & 512, mal; i64 r; u64 u;
    if (l && un) { mal = op == 0x58 ? __builtin_add_overflow((u64)a, (u64)b, &u) : op == 0x59 ? __builtin_sub_overflow((u64)a, (u64)b, &u) : __builtin_mul_overflow((u64)a, (u64)b, &u); r = u; }
    else { mal = op == 0x58 ? __builtin_add_overflow(a, b, &r) : op == 0x59 ? __builtin_sub_overflow(a, b, &r) : __builtin_mul_overflow(a, b, &r); if (!l) mal = un ? op == 0x5a ? (u64)a * (u64)b > 0xffffffffu : r != (i64)(u32)r : r != (i32)r; }
    if (mal) falla(5); return r;
}
i64 rt_conv_ov(i64 v, u32 que) {
    u32 k = que & 255; bool un = que & 256, ok;
    switch (k) { case E_I1: ok = v == (signed char)v; break; case E_U1: ok = v == (u8)v; break; case E_I2: ok = v == (short)v; break; case E_U2: ok = v == (u16)v; break; case E_I4: case E_I: ok = v == (i32)v; break; case E_U4: case E_U: ok = v == (i64)(u32)v; break; case E_I8: ok = !un || v >= 0; break; default: ok = un || v >= 0; }
    if (!ok) falla(5); return v;
}
i64 rt_conv_ovd(double v, u32 k) { if (v != v || (k == E_U8 ? !(v > -1 && v < 18446744073709551616.0) : !(v >= -9223372036854775808.0 && v < 9223372036854775808.0))) falla(5); if (k == E_U8) return (u64)v; return rt_conv_ov((i64)v, k); }

/* Lo que la parte de la consola quiere saber del programa: si hay algo para apuntar, de que jugador son los datos, si vibra y si juega solo.
   Lo avisa cambios/Juego.cs en cada vuelta. */
static int e_apunta, e_jugador, e_vibra, e_solo;
void dnd_xna_note_menu(void) __attribute__((weak));
void rt_estado(int apunta, int jugador, int vibra, int solo) { e_apunta = apunta; e_jugador = jugador; e_vibra = vibra; e_solo = solo; if (dnd_xna_note_menu) dnd_xna_note_menu(); }
int dnd_xna_wants_pointer(void) { return e_apunta; }
int dnd_xna_active_player(void) { return e_jugador; }
int dnd_xna_rumbling(void) { return e_vibra; }
uint8_t dnd_jugando_solo(void) { return e_solo; }
void rt_salir(int codigo) { fflush(stdout); exit(codigo); }
/* No entra un objeto: queda anotado cuanto se pidio y como estaba el monton. */
void rt_sin_lugar(const char *tipo, uint32_t n, uint32_t vivo, uint32_t libre, uint32_t mayor, uint32_t afuera) { printf("sin lugar para %u bytes de %.100s: vivo %u, libre %u, el hueco mas grande %u, afuera %u\n", (unsigned)n, tipo, (unsigned)vivo, (unsigned)libre, (unsigned)mayor, (unsigned)afuera); static bool visto; if (rt_avisar && !visto) { visto = true; mostrar_tipos(60); } }
