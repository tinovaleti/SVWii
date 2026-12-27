/* Que hay que traducir y con que datos: metodos alcanzables, descripciones de tipos, tablas y estaticos. */
#include "trad.h"
#include <setjmp.h>
#include "dnd_managed.h"
#include "programa.h"
u8 *cod, *dat, *cod_mas; u32 capborr; u32 ncod, ndat, capcod, capdat; u32 *raices, nraices; static u32 capraices; u32 nfaltan;
u32 dato(u32 n, u32 al) { ndat = ALIN(ndat, al); if (ndat + n > capdat) morir("no alcanza el lugar para los datos"); u32 r = (u32)(uintptr_t)dat + ndat; ndat += n; return r; }
/* Lo que no se escribe despues se guarda una sola vez. */
typedef struct Unico { struct Unico *sig; u32 h, n, d; } Unico; static Unico **unicos; u32 gasto[8];
u32 dato_texto(const char *s);
u32 unico(const void *p, u32 n, u32 al) {
    if (!unicos) unicos = pedir(16384 * sizeof *unicos); u32 h = 2166136261u + n; for (u32 i = 0; i < n; i++) h = (h ^ ((const u8 *)p)[i]) * 16777619u; h ^= h >> 15;
    for (Unico *u = unicos[h & 16383]; u; u = u->sig) if (u->h == h && u->n == n && !(u->d & (al - 1)) && !memcmp((void *)(uintptr_t)u->d, p, n)) return u->d;
    Unico *u = pedir(sizeof *u); u->h = h; u->n = n; u->d = dato(n, al); memcpy((void *)(uintptr_t)u->d, p, n); u->sig = unicos[h & 16383]; unicos[h & 16383] = u; return u->d;
}
void sumar(Lista *l, void *x) { if (l->n == l->cap) { l->cap = l->cap ? l->cap * 2 : 8; l->v = realloc(l->v, l->cap * sizeof *l->v); if (!l->v) morir("sin memoria"); } l->v[l->n++] = x; }
/* lo que se sabe de cada tipo mientras se recorre el programa */
typedef struct Rel_ { Lista hijos, llamados; bool enlista; } Rel_;
static Rel_ *rel_(Tipo *t) { if (!t->rel) t->rel = pedir(sizeof(Rel_)); return t->rel; }
Lista cola, descs; static Lista armados, conref, variables_, apuntes; static u32 nifc;
void pedir_met(Metodo *m) { if (m->est) return; m->est = 1; sumar(&cola, m); }
u32 ref_met(Metodo *m) { if (!m->ref) { m->ref = dato(4, 4); sumar(&conref, m); pedir_met(m); } return m->ref; }
typedef struct { u32 at; Metodo *m; } Apunte;
void apuntar_dato(u32 at, Metodo *m) { Apunte *a = pedir(sizeof *a); a->at = at; a->m = m; sumar(&apuntes, a); pedir_met(m); }
u32 num_ifc(Metodo *m) { if (!m->ifc) m->ifc = ++nifc; return m->ifc; }
static Metodo *entrada(Tipo *t, Metodo *m) {      /* lo que va en la tabla de t para m */
    Metodo *q = impl_virtual(t, m); if (!q || q->fl & MF_ABSTRACT) return NULL;
    return q->t->vt ? metodo(q->a, q->row, q->t, q->ma, q->nma, M_CAJA) : q;
}
static void unir(Tipo *t, Metodo *m) { Metodo *q = entrada(t, m); if (q) pedir_met(q); }
static bool con_variantes(Tipo *i) { if (!i->nargs) return false; for (int k = 0; k < i->nargs; k++) if (es_ref(i->args[k])) return true; return false; }
static bool directa(Tipo *t, Tipo *i) { for (int k = 0; k < t->nifs; k++) if (t->ifs[k] == i) return true; return false; }
void pedir_virtual(Metodo *m) {
    if (m->llamado) return; m->llamado = 1; Tipo *t = m->t; disponer(t); if (!t->itf) tabla_virtual(t); Rel_ *r = rel_(t); sumar(&r->llamados, m); num_ifc(m);
    if (t->itf && con_variantes(t) && !r->enlista) { r->enlista = true; sumar(&variables_, t); }
    for (u32 i = 0; i < r->hijos.n; i++) unir(r->hijos.v[i], m);
    if (r->enlista) for (u32 i = 0; i < armados.n; i++) { Tipo *h = armados.v[i]; if (!directa(h, t) && es_sub(h, t)) unir(h, m); }
}
void construir(Tipo *t) {
    if (t->constr) return; t->constr = true; disponer(t); tabla_virtual(t); sumar(&armados, t);
    for (Tipo *u = t; u; u = u->base) { disponer(u); Rel_ *r = rel_(u); sumar(&r->hijos, t); for (u32 i = 0; i < r->llamados.n; i++) unir(t, r->llamados.v[i]); }
    for (int k = 0; k < t->nifs; k++) { Rel_ *r = rel_(t->ifs[k]); sumar(&r->hijos, t); for (u32 i = 0; i < r->llamados.n; i++) unir(t, r->llamados.v[i]); }
    for (u32 v = 0; v < variables_.n; v++) { Tipo *i = variables_.v[v]; if (!directa(t, i) && es_sub(t, i)) { Rel_ *r = rel_(i); for (u32 k = 0; k < r->llamados.n; k++) unir(t, r->llamados.v[k]); } }
    if (t->deleg) { Metodo *inv = met_nombre(t, "Invoke", -1); usar_desc(t); apuntar_dato(t->desc + D_EXTRA, metodo(inv->a, inv->row, t, NULL, 0, M_VARIOS)); }
}
u32 usar_desc(Tipo *t) {
    if (t->desc) return t->desc; gasto[4] += D_VT + 4 * t->nvt; disponer(t); if (!t->itf) tabla_virtual(t); t->desc = dato(D_VT + 4 * t->nvt, 4); sumar(&descs, t);
    Desc *d = (Desc *)(uintptr_t)t->desc; memset(d, 0, D_VT + 4 * t->nvt); char b[4096]; nombre_tipo(t, b); if (t->nargs && t->a && t == tipo_def(t->a, t->row)) *strchr(b, '[') = 0; u32 s = dato_texto(b); d->nombre = (char *)(uintptr_t)s; d->nvt = t->nvt;
    if (t->k == E_SZ || t->k == E_ARR) { d->tam = 24; d->marcas = D_ARREGLO | (t->k == E_ARR ? D_VARIOSDIM : 0); u32 e = usar_desc(t->el); d->el = (Desc *)(uintptr_t)e; Tipo *x = bajo(t->el); d->extra = es_ref(x) ? 4 : (disponer(x), x->size); d->z0 = es_ref(t->el); }
    else { d->tam = t->vt ? 8 + t->size : t->size; d->marcas = (t->vt ? D_VALOR : 0) | (t->en ? D_ENUM : 0); if (t->vt) d->extra = t->size, d->al = t->al ? t->al : 1, d->clase = es_prim(bajo(t)) ? bajo(t)->k : E_VT; if (t->en) d->el = (Desc *)(uintptr_t)usar_desc(t->el);
        int b0 = t->base && !t->vt ? t->base->nrefs : 0, nr = t->nrefs - b0; if (nr > 0) { u32 *q = malloc(4 * nr); for (int i = 0; i < nr; i++) q[i] = t->refs[b0 + i] + (t->vt ? 8 : 0); u32 r = unico(q, 4 * nr, 4); free(q); d->refs = (u32 *)(uintptr_t)r; d->nrefs = nr; } }
    if (t->base && !t->itf) d->base = (Desc *)(uintptr_t)usar_desc(t->base);
    return t->desc;
}
/* ---- textos ---- */
typedef struct Lit { struct Lit *sig; u32 h, dir; } Lit; static Lit *lits[1024];
u32 texto_fijo(const u16 *c, u32 n) {
    u32 h = 2166136261u; for (u32 i = 0; i < n; i++) h = (h ^ c[i]) * 16777619u;
    for (Lit *l = lits[h & 1023]; l; l = l->sig) if (l->h == h) { Texto *t = (Texto *)(uintptr_t)l->dir; if (t->n == n && !memcmp(t->c, c, n * 2)) return l->dir; }
    Lit *l = pedir(sizeof *l); l->h = h; l->sig = lits[h & 1023]; lits[h & 1023] = l; gasto[5] += 14 + 2 * n; l->dir = dato(12 + 2 * n + 2, 8); Texto *t = (Texto *)(uintptr_t)l->dir; construir(prim[E_STR]); t->o.tipo = (Desc *)(uintptr_t)usar_desc(prim[E_STR]); t->o.gc = 0; t->n = n; memcpy(t->c, c, n * 2); t->c[n] = 0; return l->dir;
}
u32 literal(Asm *a, u32 tok) { const u8 *p = a->us + (tok & 0xffffff); u32 n = cu(&p) / 2; u16 *c = malloc(n * 2 + 2); for (u32 i = 0; i < n; i++) c[i] = L16(p + 2 * i); u32 r = texto_fijo(c, n); free(c); return r; }
/* ---- estaticos ---- */
static void raiz(u32 d) { if (nraices == capraices) { capraices = capraices ? capraices * 2 : 1024; raices = realloc(raices, capraices * 4); } raices[nraices++] = d; }
static u32 rva_campo(Asm *a, u32 f) { int w = ix(a, TFld); for (u32 i = 1; i <= a->rows[TRva]; i++) { const u8 *p = fila(a, TRva, i); if (g_(p + 4, w) == f) return L32(p); } return 0; }
u32 estatico(Tipo *t, u32 campo, Tipo *ft) {
    if (!t->est) t->est = pedir((t->nfld + 1) * 4); if (t->est[campo]) return t->est[campo]; disponer(ft); u32 n = es_ref(ft) ? 4 : ft->size; if (!n) n = 4;
    gasto[6] += n; u32 d = t->est[campo] = dato(ALIN(n, 4), n >= 8 ? 8 : 4); memset((void *)(uintptr_t)d, 0, ALIN(n, 4)); u32 r = f_fl(t->a, t->fld0 + campo) & 0x100 ? rva_campo(t->a, t->fld0 + campo) : 0;
    if (r) leer_il(t->a, r, (void *)(uintptr_t)d, n); if (es_ref(ft)) raiz(d); else if (ft->k == E_VT) for (int i = 0; i < ft->nrefs; i++) raiz(d + ft->refs[i]); return d;
}
Metodo *guarda(Tipo *t) {
    if (!t->conguarda) { t->conguarda = true; for (u32 i = td_met(t->a, t->row), e = td_met(t->a, t->row + 1); i < e; i++) if (!strcmp(m_nombre(t->a, i), ".cctor")) t->mguarda = metodo(t->a, i, t, NULL, 0, M_GUARDA); } return t->mguarda;
}
/* ---- lo que falta ---- */
static Lista faltas;
void falta_aviso(const char *que, Metodo *en) { for (u32 i = 0; i < faltas.n; i++) if (!strcmp(faltas.v[i], que)) return; char b[4096]; char *s = pedir(strlen(que) + 1); strcpy(s, que); sumar(&faltas, s); nfaltan++; if (getenv("FALTAN")) printf("FALTA %s  (en %s)\n", que, en ? nombre_met(en, b) : "?"); }
bool es_nativo(Metodo *m) {      /* el cuerpo en C# solo avisa que lo hace el traductor */
    if (!m->row || !m->t->a || !m->t->row || m->t->a == asms[0]) return m->row && !m_rva(m->a, m->row) && !(m->fl & MF_ABSTRACT); if (!m_rva(m->a, m->row)) return !(m->fl & MF_ABSTRACT); if (!(m->fl & MF_STATIC)) return false;
    const char *n = td_nombre(m->t->a, m->t->row), *q = m_nombre(m->a, m->row); if (m->a->num > 2) return false; if (!strcmp(n, "BitConverter")) return !strcmp(q, "Int32BitsToSingle") || !strcmp(q, "SingleToInt32Bits"); return !strncmp(n, "Native", 6) && strcmp(n, "NativeComparison") && td_flags(m->t->a, m->t->row) & 0x80;
}
/* ---- cierre ---- */
static void tabla_ifc(Tipo *t) {
    static struct { u32 id, dir; } v[8192]; u32 n = 0; char b[4096];
    #define PONER(M) do { Metodo *m_ = (M), *q_ = entrada(t, m_); if (n >= 8000) morir("tabla de interfaces"); if (!q_) { nombre_tipo(t, b); strcat(b, " sin "); nombre_met(m_, b + strlen(b)); falta_aviso(b, NULL); break; } v[n].id = m_->ifc * 8; v[n++].dir = q_->dir; } while (0)
    for (int k = 0; k < t->nifs; k++) if (t->ifs[k]->rel) { Rel_ *r = t->ifs[k]->rel; for (u32 i = 0; i < r->llamados.n; i++) PONER(r->llamados.v[i]); }
    for (u32 z = 0; z < variables_.n; z++) { Tipo *i = variables_.v[z]; if (!directa(t, i) && es_sub(t, i)) { Rel_ *r = i->rel; for (u32 k = 0; k < r->llamados.n; k++) PONER(r->llamados.v[k]); } }
    for (Tipo *u = t; u; u = u->base) if (u->rel) for (u32 i = 0; i < u->rel->llamados.n; i++) { Metodo *m = u->rel->llamados.v[i]; if (m->nma) PONER(m); }
    if (!n) return; u32 cap = 4; while (cap < n + n / 4) cap *= 2; u32 *tb = calloc(2 * (cap + n + 2), 4); u32 *o = tb; tb += 2; u32 fin = 0; for (u32 i = 0; i < n; i++) { u32 p = v[i].id / 8 & (cap - 1); while (tb[2 * p]) p++; tb[2 * p] = v[i].id; tb[2 * p + 1] = v[i].dir; if (p + 1 > fin) fin = p + 1; }
    if (fin < cap) fin = cap; o[0] = cap * 8 - 8; o[1] = fin; o[2 + 2 * fin] = 0xffffffff; o[3 + 2 * fin] = 0; ((Desc *)(uintptr_t)t->desc)->itab = (void *)(uintptr_t)unico(o, 16 + 8 * fin, 4); free(o);
}
static void info_enum(Tipo *t);
extern jmp_buf *suave; bool rotos; u32 nrotos;
Avance avance_tr; void avance_donde(char *b, bool nombre) { Metodo *m = avance_tr.metodo; if (!m) *b = 0; else if (nombre) nombre_met(m, b); else sprintf(b, "%s, metodo %u", m->a ? m->a->nombre : "?", (unsigned)m->row); }
void traducir_todo(Metodo *ent) {
    avance_tr.fase = "traduciendo";
    u32 g0; pedir_met(ent); for (volatile u32 i = 0; i < cola.n; i++) { Metodo *volatile m = cola.v[i]; avance_tr.hechos = i; avance_tr.total = cola.n; avance_tr.metodo = m; if (m->est < 2) { if (rotos) { static jmp_buf j; suave = &j; if (setjmp(j)) { nrotos++; char b[4096]; printf("ROTO %s\n", nombre_met(m, b)); m->est = 2; m->dir = (u32)(uintptr_t)cod; } else traducir(m); suave = NULL; } else traducir(m); } if (i + 1 == cola.n) for (u32 k = 0; k < armados.n; k++) { usar_desc(armados.v[k]); } if (i + 1 == cola.n) reflejar(); }
    avance_tr.fase = "juntando lo repetido"; g0 = ndat; gasto[0] = g0; doblar(); avance_tr.fase = "uniendo las partes";
    if (ncod > capcod) morir("el codigo ocupa %u y hay lugar para %u", ncod, capcod);
    for (u32 i = 0; i < conref.n; i++) { Metodo *m = conref.v[i]; p32(m->ref, m->dir); } for (u32 i = 0; i < apuntes.n; i++) { Apunte *a = apuntes.v[i]; p32(a->at, a->m->dir); }
    for (u32 i = 0; i < armados.n; i++) { Tipo *t = armados.v[i]; if (t->vt && !t->rel) continue; Desc *d = (Desc *)(uintptr_t)t->desc; for (Tipo *u = t; u; u = u->base) if (u->rel) for (u32 k = 0; k < u->rel->llamados.n; k++) { Metodo *m = u->rel->llamados.v[k]; if (m->nma) continue; Metodo *q = entrada(t, m); d->v[m->slot] = q ? (void *)(uintptr_t)q->dir : (void *)rt_abstracto; } tabla_ifc(t); }
    gasto[1] = ndat - g0; g0 = ndat;
    /* con que otros tipos se puede usar cada uno: interfaces, y arreglos y delegados parecidos */
    avance_tr.fase = "comparando los tipos"; Lista bl = {0}; for (u32 i = 0; i < descs.n; i++) { Tipo *t = descs.v[i]; if (t->itf || t->k == E_SZ || t->k == E_ARR || t->deleg && t->nargs) sumar(&bl, t); }
    avance_tr.metodo = NULL; avance_tr.total = descs.n; for (u32 i = 0; i < descs.n; i++) { avance_tr.hechos = i; Tipo *t = descs.v[i]; if (t->itf || !t->constr) continue; const Desc *v[2048]; u32 n = 0; for (u32 k = 0; k < bl.n; k++) if (bl.v[k] != t && es_sub(t, bl.v[k]) && n < 2048) v[n++] = (Desc *)(uintptr_t)((Tipo *)bl.v[k])->desc; if (!n) continue; u32 x = unico(v, 4 * n, 4); Desc *d = (Desc *)(uintptr_t)t->desc; d->ifs = (void *)(uintptr_t)x; d->nifs = n; }
    avance_tr.fase = "anotando los nombres"; free(bl.v); gasto[2] = ndat - g0; g0 = ndat;
    for (u32 i = 0; i < descs.n; i++) if (((Tipo *)descs.v[i])->en) info_enum(descs.v[i]);
    reflejar_fin(); gasto[3] = ndat - g0;
}
/* Despues de traducir se suelta todo lo del traductor. Si hay una lista guardada (rt_nombres), los nombres salen de ahi. */
const char *rt_nombres;
void traduccion_soltar(void) { cola.n = 0; for (int i = 0; i < nasm; i++) if (asms[i]->f) { fclose(asms[i]->f); asms[i]->f = NULL; } lectura_memoria(NULL, 0); }
void nombres_guardar(FILE *f) { char b[4096]; for (u32 i = 0; i < cola.n; i++) { Metodo *m = cola.v[i]; fprintf(f, "%08x %s\n", (unsigned)m->dir, nombre_met(m, b)); } }
const char *rt_donde(u32 pc, char *b) {
    Metodo *q = NULL; u32 mejor = 0;
    for (u32 i = 0; i < cola.n; i++) { Metodo *m = cola.v[i]; if (m->dir <= pc && (!q || m->dir > q->dir)) q = m; }
    if (q) return pc - q->dir < 200000 ? nombre_met(q, b) : "?";
    FILE *f = rt_nombres ? fopen(rt_nombres, "r") : NULL; if (!f) return "?";
    static char l[600];
    while (fgets(l, sizeof l, f)) { u32 d = strtoul(l, NULL, 16); if (d <= pc && d > mejor && l[0] && strlen(l) > 9) { mejor = d; l[strcspn(l, "\n")] = 0; strcpy(b, l + 9); } }
    fclose(f); return mejor && pc - mejor < 200000 ? b : "?";
}
/* Lo que el programa puede preguntar de un tipo mientras corre (DndTypeInfo). Por ahora, los nombres de los enum. */
static bool con_banderas(Tipo *t) { Asm *a = t->a; u32 v = t->row << 5 | 3; char z[1024]; for (u32 r = fila_de(a, TCus, 0, a->cHasA, v); r && r <= a->rows[TCus] && g_(fila(a, TCus, r), a->cHasA) == v; r++) { u32 c = g_(fila(a, TCus, r) + a->cHasA, a->cCusT); if ((c & 7) == 3) { u32 pr = g_(fila(a, TMem, c >> 3), a->cMRP); if ((pr & 7) == 1 && ref_nombre(a, pr >> 3, z) && !strcmp(z, "System.FlagsAttribute")) return true; } } return false; }
static i64 constante(Asm *a, u32 r) {
    const u8 *p = fila(a, TCon, r), *q = blob(a, g_(p + 2 + a->cHasC, a->hb), NULL);
    switch (p[0]) { case E_I1: return (signed char)q[0]; case E_U1: case E_BOOL: return q[0]; case E_I2: return (short)L16(q); case E_U2: case E_CHAR: return L16(q); case E_I4: return (i32)L32(q); case E_U4: return L32(q); default: return (i64)((u64)L32(q) | (u64)L32(q + 4) << 32); }
}
u32 dato_texto(const char *s) { return unico(s, strlen(s) + 1, 1); }
static void info_enum(Tipo *t) {
    Asm *a = t->a; u32 n = 0, k = 0; for (u32 i = 0; i < t->nfld; i++) n += (f_fl(a, t->fld0 + i) & 0x50) == 0x50; u32 v = dato(8 * n + 8, 8), s = dato(4 * n + 4, 4), d = dato(sizeof(DndTypeInfo), 4); memset((void *)(uintptr_t)d, 0, sizeof(DndTypeInfo));
    for (u32 i = 0; i < t->nfld; i++) { u32 f = t->fld0 + i, r; if ((f_fl(a, f) & 0x50) != 0x50 || !(r = fila_de(a, TCon, 2, a->cHasC, f << 2))) continue; ((i64 *)(uintptr_t)v)[k] = constante(a, r); ((u32 *)(uintptr_t)s)[k++] = dato_texto(f_nombre(a, f)); }
    for (u32 i = 1; i < k; i++) for (u32 j = i; j && ((u64 *)(uintptr_t)v)[j - 1] > ((u64 *)(uintptr_t)v)[j]; j--) { u64 z = ((u64 *)(uintptr_t)v)[j]; ((u64 *)(uintptr_t)v)[j] = ((u64 *)(uintptr_t)v)[j - 1]; ((u64 *)(uintptr_t)v)[j - 1] = z; u32 *g = (u32 *)(uintptr_t)s, y = g[j]; g[j] = g[j - 1]; g[j - 1] = y; }
    DndTypeInfo *x = (DndTypeInfo *)(uintptr_t)d; u8 b = t->el->k; x->enum_values = (void *)(uintptr_t)v; x->enum_names = (void *)(uintptr_t)s; x->enum_count = k; x->flags = DND_INFO_ENUM | (con_banderas(t) ? DND_INFO_FLAGS : 0) | (b == E_U1 || b == E_U2 || b == E_U4 || b == E_U8 ? DND_INFO_UNSIGNED : 0); ((Desc *)(uintptr_t)t->desc)->info = x;
}
void informe_reflejo(void); void informe(void) { informe_reflejo(); informe_cambios(); printf("gasto: al traducir %u (tablas de clase %u, textos %u, estaticos %u), interfaces %u, asignables %u, reflexion %u\n", gasto[0], gasto[4], gasto[5], gasto[6], gasto[1], gasto[2], gasto[3]); printf("codigo repetido: %u metodos, %u bytes\n", doblados, doblado_bytes); u32 nm = 0; for (u32 i = 0; i < cola.n; i++) nm += ((Metodo *)cola.v[i])->dir >= (u32)(uintptr_t)cod; printf("traductor: %u metodos, %u tipos con datos, codigo %u, datos %u, memoria propia %u, faltan %u, rotos %u\n", nm, descs.n, ncod, ndat, (u32)pedido, nfaltan, nrotos); for (int k = 0; k < nasm; k++) { u32 n = 0, z = 0; for (u32 i = 0; i < cola.n; i++) { Metodo *m = cola.v[i]; if (m->a == asms[k] && m->dir >= (u32)(uintptr_t)cod) n++, z += m->tamcod; } printf("  dll %d: %u metodos, %u bytes\n", k, n, z); }; }
void listar(void) { char b[4096]; for (u32 i = 0; i < cola.n; i++) { Metodo *m = cola.v[i]; printf("%08x %s\n", m->dir, nombre_met(m, b)); } }
