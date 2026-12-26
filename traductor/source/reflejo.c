/* Lo que un programa llega a pedir sin nombrarlo en su codigo: miembros por reflexion, constructores por tipo, partes de un XML y de un archivo de datos.
   Primero descubre (y pide traducir) esos metodos mientras se recorre el programa; al final arma las tablas que lee llamar.c. */
#include "trad.h"
#include "dnd_managed.h"

/* ---- ayudas ---- */
static Asm *programa(void) { return asms[nasm - 1]; }
static u32 en_dat(u32 n, u32 al) { u32 d = dato(n, al); memset((void *)(uintptr_t)d, 0, n); return d; }
static void *P(u32 d) { return (void *)(uintptr_t)d; }
static bool en_lista(const Lista *l, const void *x) { for (u32 i = 0; i < l->n; i++) if (l->v[i] == x) return true; return false; }
static bool empieza(const char *s, const char *c) { return !strncmp(s, c, strlen(c)); }
static bool termina(const char *s, const char *c) { size_t n = strlen(s), m = strlen(c); return n >= m && !strcmp(s + n - m, c); }
/* nombre de la definicion, sin los tipos que la cierran */
static char *nombre_abierto(Tipo *t, char *o) { nombre_tipo(t, o); if (t->nargs) { char *c = strchr(o, '['); if (c) *c = 0; } return o; }
static bool se_llama(Tipo *t, const char *n) { char b[4096]; return t->a && t->row && !strcmp(nombre_abierto(t, b), n); }
static bool abstracto(Tipo *t) { return td_flags(t->a, t->row) & 0x80; }
static bool publico(Metodo *m) { return (m->fl & 7) == 6; }
u32 dir_de(Metodo *m) { return m && m->est == 2 ? m->dir : 0; }
/* un valor leido por su descripcion se entrega en caja: hacen falta sus metodos virtuales */
static u32 usar_caja(Tipo *t) { if (t->vt) construir(t); return usar_desc(t); }
static u32 desc_o_objeto(Tipo *t) { return t->desc ? t->desc : usar_desc(prim[E_OBJ]); }
static void pedir_tipo(Tipo *t) { if (t->k != E_VOID && !t->abierto) usar_caja(t); }
/* Primer constructor sin datos del propio tipo. */
static Metodo *propio(Tipo *t, const char *n, int npar) {
    disponer(t); if (!t->a || !t->row) return NULL;
    for (u32 i = td_met(t->a, t->row), e = td_met(t->a, t->row + 1); i < e; i++) if (!strcmp(m_nombre(t->a, i), n) && !(m_fl(t->a, i) & MF_STATIC)) {
        const u8 *p = blob(t->a, m_sig(t->a, i), NULL); if (cu(&p) & 16) continue; if ((int)cu(&p) == npar) return metodo(t->a, i, t, NULL, 0, 0); }
    return NULL;
}

/* ---- propiedades y atributos en los metadatos ---- */
typedef struct { u32 row; const char *n; const u8 *sig; Metodo *lee, *pone; } Prop;
static u32 props(Tipo *t, Prop *v, u32 cap) {
    Asm *a = t->a; int w = ix(a, TDef), wp = ix(a, TPr), wm = ix(a, TMet); u32 n = 0;
    for (u32 r = 1; r <= a->rows[TPrM]; r++) if (g_(fila(a, TPrM, r), w) == t->row) {
        u32 i = g_(fila(a, TPrM, r) + w, wp), e = r < a->rows[TPrM] ? g_(fila(a, TPrM, r + 1) + w, wp) : a->rows[TPr] + 1;
        for (; i < e && n < cap; i++) {
            const u8 *p = fila(a, TPr, i); Prop *x = &v[n++]; memset(x, 0, sizeof *x); x->row = i; x->n = txt(a, g_(p + 2, a->hs)); x->sig = blob(a, g_(p + 2 + a->hs, a->hb), NULL);
            for (u32 s = fila_de(a, TSem, 2 + wm, a->cSem, i << 1 | 1); s && s <= a->rows[TSem] && g_(fila(a, TSem, s) + 2 + wm, a->cSem) == (i << 1 | 1); s++) { u32 k = L16(fila(a, TSem, s)); Metodo *m = metodo(a, g_(fila(a, TSem, s) + 2, wm), t, NULL, 0, 0); if (k & 2) x->lee = m; else if (k & 1) x->pone = m; }
        }
        break;
    }
    return n;
}
static int datos_de(Metodo *m) { const u8 *p = blob(m->a, m_sig(m->a, m->row), NULL); if (cu(&p) & 16) cu(&p); return cu(&p); }
enum { DE_METODO = 0, DE_CAMPO = 1, DE_TIPO = 3, DE_PROP = 9, DE_DLL = 14 };
/* Recorre los atributos de algo. f devuelve true para cortar. n: nombre corto si es de otra dll. */
typedef bool (*Ver)(Asm *a, u32 ctor, const char *n, const u8 *valor, void *x);
static void atributos(Asm *a, u32 row, int de, Ver f, void *x) {
    u32 v = row << 5 | de;
    for (u32 r = fila_de(a, TCus, 0, a->cHasA, v); r && r <= a->rows[TCus] && g_(fila(a, TCus, r), a->cHasA) == v; r++) {
        const u8 *p = fila(a, TCus, r); u32 c = g_(p + a->cHasA, a->cCusT); const u8 *b = blob(a, g_(p + a->cHasA + a->cCusT, a->hb), NULL); const char *n = NULL;
        if ((c & 7) == 3) { u32 pr = g_(fila(a, TMem, c >> 3), a->cMRP); if ((pr & 7) == 1) n = txt(a, g_(fila(a, TRef, pr >> 3) + a->cRes, a->hs)); }
        if (f(a, (c & 7) == 3 ? 0x0a000000 | c >> 3 : 0x06000000 | c >> 3, n, b + 2, x)) return;
    }
}
static const u8 *firma_ctor(Asm *a, u32 tok) { if (tok >> 24 == 6) return blob(a, m_sig(a, tok & 0xffffff), NULL); const u8 *r = fila(a, TMem, tok & 0xffffff); return blob(a, g_(r + a->cMRP + a->hs, a->hb), NULL); }
static const char *texto_md(const u8 **p) { if (**p == 0xff) { (*p)++; return NULL; } u32 n = cu(p); char *s = pedir(n + 1); memcpy(s, *p, n); *p += n; return s; }
typedef struct { const char *quiero, *texto; bool esta; } Busca;
static bool ver_nombre(Asm *a, u32 ct, const char *n, const u8 *v, void *x) {
    Busca *b = x; if (!n || strcmp(n, b->quiero)) return false; b->esta = true; const u8 *s = firma_ctor(a, ct); s++; if (cu(&s) && (s++, *s == E_STR)) b->texto = texto_md(&v); return true;
}
static bool marcado(Asm *a, u32 row, int de, const char *n) { Busca b = {n}; atributos(a, row, de, ver_nombre, &b); return b.esta; }
static const char *con_nombre(Asm *a, u32 row, int de, const char *n) { Busca b = {n}; atributos(a, row, de, ver_nombre, &b); return b.texto; }

/* ---- lo que se ve al traducir ---- */
enum { VE_METODOS = 1, VE_PROPS = 2 };
typedef struct { Metodo *en; Tipo *t; } Ficha;
static Lista fichas, serie, reflejados, conprops, miembros_; static Tipo *t_tipo, *t_xml, *t_crear, *t_planes; static bool crea_por_tipo, crea_con_datos, por_su_nombre;
static Lista enumeran, piden;      /* metodos que recorren los metodos o las propiedades de un tipo */
void ver_llamada(Metodo *en, Metodo *q) {
    if (!t_tipo) { t_tipo = por_nombre("Dolphin.Runtime.Type"); t_xml = por_nombre("System.Xml.Serialization.XmlSerializer"); t_crear = por_nombre("Dolphin.Runtime.ActivatorOps"); t_planes = por_nombre("Dolphin.Runtime.ContentPlans"); }
    Tipo *t = q->t;
    if (t == t_tipo && t) { const char *n = m_nombre(q->a, q->row); if (!strcmp(n, "GetMethods") || !strcmp(n, "GetMethod")) { if (!en_lista(&enumeran, en)) sumar(&enumeran, en); } else if (!strcmp(n, "GetProperties") || !strcmp(n, "GetProperty")) { if (!en_lista(&piden, en)) sumar(&piden, en); } else if (!strcmp(n, "GetType") && q->fl & MF_STATIC) por_su_nombre = true; }
    else if (t == t_xml && t && en->t != t_xml) { if (!en_lista(&serie, en->t)) sumar(&serie, en->t); }
    else if (t == t_crear && t) { crea_por_tipo = true; if (datos_de(q) == 2) crea_con_datos = true; }
}
void ver_ficha(Metodo *en, Tipo *t) { if (t->abierto) return; for (u32 i = fichas.n; i-- > 0 && ((Ficha *)fichas.v[i])->en == en;) if (((Ficha *)fichas.v[i])->t == t) return; Ficha *f = pedir(sizeof *f); f->en = en; f->t = t; sumar(&fichas, f); }
/* Un tipo del propio programa, con nombre comun y sin genericos: los unicos que se describen enteros. */
static bool descripto(Tipo *t) { if (t->a != programa() || !t->row || t->nargs) return false; char b[4096]; nombre_tipo(t, b); return !strpbrk(b, "<`"); }
static void pedir_miembro(Metodo *m) { if (en_lista(&miembros_, m)) return; sumar(&miembros_, m); pedir_met(m); Sig s; sig_met(m, &s); for (int i = 0; i < s.n; i++) pedir_tipo(s.par[i]); pedir_tipo(s.ret); }
/* Metodos publicos y estaticos de un tipo cuyos metodos alguien recorre. */
static bool reflejable(Asm *a, u32 i) { u32 f = m_fl(a, i); if ((f & 7) != 6 || !(f & MF_STATIC) || !m_rva(a, i) || !strcmp(m_nombre(a, i), ".cctor")) return false; const u8 *p = blob(a, m_sig(a, i), NULL); return !(cu(&p) & 16); }
static bool ctor_util(Metodo *m) {      /* publico, con uno o dos datos de tipos con nombre */
    int n = datos_de(m); if (!publico(m) || n < 1 || n > 2) return false; Sig s; sig_met(m, &s); for (int i = 0; i < n; i++) if (s.par[i]->nargs || s.par[i]->el && !s.par[i]->en || s.par[i]->abierto) return false; return true;
}
static void pedir_ctores(Tipo *t) { disponer(t); for (u32 i = td_met(t->a, t->row), e = td_met(t->a, t->row + 1); i < e; i++) if (!strcmp(m_nombre(t->a, i), ".ctor")) { Metodo *m = metodo(t->a, i, t, NULL, 0, 0); if (ctor_util(m)) pedir_miembro(m); } }
static bool ver_atributo(Asm *a, u32 ct, const char *n, const u8 *v, void *x) { Metodo *m = tok_met(a, ct, NULL, NULL); if (m && m->t->desc) { construir(m->t); pedir_miembro(m); } return false; }
static bool prop_util(const Prop *p) { return (p->lee || p->pone) && !(p->lee && datos_de(p->lee)) && !(p->pone && datos_de(p->pone) > 1) && !(p->lee && !m_rva(p->lee->a, p->lee->row)) && !(p->pone && !m_rva(p->pone->a, p->pone->row)); }
static u32 largo_op(const u8 *il, u32 i) {
    u8 o = il[i]; if (o == 0xfe) { o = il[i + 1]; if (o == 0x06 || o == 0x07 || o == 0x15 || o == 0x16 || o == 0x1c) return 6; if (o >= 0x09 && o <= 0x0e) return 4; return o == 0x12 || o == 0x19 ? 3 : 2; }
    if (o >= 0x0e && o <= 0x13 || o == 0x1f || o >= 0x2b && o <= 0x37 || o == 0xde) return 2; if (o == 0x21 || o == 0x23) return 9; if (o == 0x45) return 5 + 4 * L32(il + i + 1);
    if (o == 0x20 || o == 0x22 || o >= 0x27 && o <= 0x29 || o >= 0x38 && o <= 0x44 || o == 0xdd) return 5; if (o >= 0x6f && o <= 0x75 || o == 0x79 || o >= 0x7b && o <= 0x81 || o >= 0x8c && o <= 0x8d || o == 0x8f || o >= 0xa3 && o <= 0xa5 || o == 0xc2 || o == 0xc6 || o == 0xd0) return 5; return 1;
}
static bool llama_a_serie(Metodo *m) {      /* si llama a un metodo de una clase que arma XmlSerializer */
    if (!m->row || m->var == M_VARIOS || !m_rva(m->a, m->row)) return false; u8 *il; u32 n = leer_cuerpo(m, &il); Ctx c = ctx_m(m); bool si = false;
    for (u32 i = 0; i < n && !si; i += largo_op(il, i)) if (il[i] == 0x28 || il[i] == 0x6f || il[i] == 0x73) { char b[4096]; Metodo *q = tok_met(m->a, L32(il + i + 1), &c, b); if (q && en_lista(&serie, q->t)) si = true; }
    free(il); return si;
}

/* ---- XML: que partes de cada clase se guardan, como XmlSerializer ---- */
enum { X_ANY, X_BOOL, X_BYTE, X_SBYTE, X_INT16, X_UINT16, X_CHAR, X_INT32, X_UINT32, X_INT64, X_UINT64, X_SINGLE, X_DOUBLE, X_STRING, X_ENUM, X_DATETIME, X_TIMESPAN, X_GUID, X_BYTES, X_CLASS, X_COLLECTION, X_ARRAY, X_CUSTOM };
enum { F_PLANO = 1, F_ATRIBUTO = 2, F_NULABLE = 4, F_SIN_SET = 8, F_TEXTO = 16 };
typedef struct Plan Plan;
typedef struct { const char *n, *item; Plan *p; Tipo *t; u32 off; Metodo *lee, *pone, *debe; u8 forma; bool campo, virt; } Parte;
struct Plan { Tipo *t, *arr; const char *n, *raiz; Plan *item, *base, *sig; Metodo *crea, *suma; Lista partes; u8 k; bool item_nulable, malo; u32 dir; };
static Plan *xml_, **xml_fin = &xml_; static u32 nxml;
static const char *const esquema[] = { [X_ANY] = "anyType", [X_BOOL] = "boolean", [X_BYTE] = "unsignedByte", [X_SBYTE] = "byte", [X_INT16] = "short", [X_UINT16] = "unsignedShort", [X_CHAR] = "char", [X_INT32] = "int", [X_UINT32] = "unsignedInt", [X_INT64] = "long", [X_UINT64] = "unsignedLong", [X_SINGLE] = "float", [X_DOUBLE] = "double", [X_STRING] = "string", [X_DATETIME] = "dateTime", [X_TIMESPAN] = "TimeSpan", [X_GUID] = "guid" };
static int simple(Tipo *t) {
    static const signed char k[32] = { [E_BOOL] = X_BOOL, [E_U1] = X_BYTE, [E_I1] = X_SBYTE, [E_I2] = X_INT16, [E_U2] = X_UINT16, [E_CHAR] = X_CHAR, [E_I4] = X_INT32, [E_U4] = X_UINT32, [E_I8] = X_INT64, [E_U8] = X_UINT64, [E_R4] = X_SINGLE, [E_R8] = X_DOUBLE, [E_STR] = X_STRING };
    if (t->k == E_OBJ) return X_ANY; if (t->k < 32 && k[t->k]) return k[t->k]; if (!t->vt || t->nargs) return -1;
    return se_llama(t, "Dolphin.Timing.DateTime") ? X_DATETIME : se_llama(t, "Dolphin.Timing.TimeSpan") ? X_TIMESPAN : se_llama(t, "Dolphin.Runtime.Guid") ? X_GUID : -1;
}
static void corto(Tipo *t, char *o) {      /* "ListaDe" + lo de adentro: nombre de esquema de un generico */
    if (t->k == E_SZ) { strcpy(o, "ArrayOf"); corto(t->el, o + 7); return; } char b[4096]; nombre_abierto(t, b); char *q = b; for (char *c = b; *c; c++) if (*c == '.' || *c == '+') q = c + 1; char *g = strchr(q, '`'); if (g) *g = 0; strcpy(o, q);
    if (t->nargs) { strcat(o, "Of"); for (int i = 0; i < t->nargs; i++) corto(t->args[i], o + strlen(o)); }
}
static char *guardar(const char *s) { char *r = pedir(strlen(s) + 1); strcpy(r, s); return r; }
static Plan *xml_de(Tipo *t);
static Plan *nuevo_plan(Tipo *t, int k, const char *n) { Plan *p = pedir(sizeof *p); p->t = t; p->k = k; p->n = n; *xml_fin = p; xml_fin = &p->sig; nxml++; return p; }
static bool nulable(Tipo **t) { if ((*t)->nargs == 1 && se_llama(*t, "System.Nullable`1")) { *t = (*t)->args[0]; return true; } return false; }
static Plan *con_item(Plan *p, Tipo *e) {
    p->item_nulable = nulable(&e); p->item = xml_de(e); if (!p->item) { p->malo = true; return NULL; } pedir_tipo(e); const char *n = p->item->n; char *s = pedir(strlen(n) + 8); sprintf(s, "ArrayOf%s", n); if (s[7] >= 'a' && s[7] <= 'z') s[7] -= 32; p->n = s; return p;
}
static bool ver_incluido(Asm *a, u32 ct, const char *n, const u8 *v, void *x) { if (!n || strcmp(n, "XmlIncludeAttribute")) return false; const char *s = texto_md(&v); if (s) { char *c = strchr(s, ','); if (c) *c = 0; Tipo *t = por_nombre(s); if (t && !t->itf && !t->abierto) xml_de(t); } return false; }
static bool tomado(Plan *p, const char *n) { for (; p; p = p->base) for (u32 i = 0; i < p->partes.n; i++) if (!strcmp(((Parte *)p->partes.v[i])->n, n)) return true; return false; }
static Metodo *debe_de(Tipo *t, const char *n) { char b[512]; snprintf(b, sizeof b, "ShouldSerialize%s", n); return propio(t, b, 0); }
static Parte *parte_nueva(Plan *p, const char *n, Tipo *t, u32 row, int de, bool pone) {
    Asm *a = p->t->a; if (marcado(a, row, de, "XmlIgnoreAttribute") || marcado(a, row, de, "ObsoleteAttribute")) return NULL;
    u8 f = nulable(&t) ? F_NULABLE : 0; if (t->deleg) return NULL; Plan *q = xml_de(t); if (!q || q->malo) { if (getenv("FALTAN")) { char b[4096]; printf("XML AFUERA %s.%s", nombre_tipo(p->t, b), n); printf(" : %s\n", nombre_tipo(t, b)); } return NULL; } bool col = q->k == X_COLLECTION || q->k == X_ARRAY;
    if (!pone) { if (!col) return NULL; f |= F_SIN_SET; }
    const char *el = con_nombre(a, row, de, "XmlElementAttribute"), *ar = con_nombre(a, row, de, "XmlArrayAttribute"), *it = con_nombre(a, row, de, "XmlArrayItemAttribute"), *at = con_nombre(a, row, de, "XmlAttributeAttribute");
    if (marcado(a, row, de, "XmlAttributeAttribute")) f |= F_ATRIBUTO; if (marcado(a, row, de, "XmlTextAttribute")) f |= F_TEXTO; if (col && marcado(a, row, de, "XmlElementAttribute")) f |= F_PLANO;
    const char *tit = el && *el ? el : ar && *ar ? ar : at && *at ? at : n; if (tomado(p, tit)) return NULL;
    Parte *x = pedir(sizeof *x); x->n = tit; x->item = it && *it ? it : NULL; x->p = q; x->t = t; x->forma = f; if ((x->debe = debe_de(p->t, n))) pedir_miembro(x->debe); pedir_tipo(t); sumar(&p->partes, x); return x;
}
static Plan *xml_de(Tipo *t) {
    for (Plan *p = xml_; p; p = p->sig) if (p->arr == t || p->t == t && !p->arr) return p->malo ? NULL : p;
    if (t->abierto || t->k == E_PTR || t->k == E_REF || t->k == E_FN || t->k == E_ARR) return NULL;
    if (t->k == E_SZ) { construir(t); usar_desc(t); Plan *p = nuevo_plan(NULL, t->el->k == E_U1 ? X_BYTES : X_ARRAY, "base64Binary"); p->arr = t; return p->k == X_BYTES ? p : con_item(p, t->el); }
    int s = simple(t); if (s >= 0) { usar_caja(t); return nuevo_plan(t, s, esquema[s]); }
    if (!t->a || !t->row || t->itf) return NULL; Asm *a = t->a; disponer(t); char b[4096]; corto(t, b); const char *n = con_nombre(a, t->row, DE_TIPO, "XmlTypeAttribute");
    Plan *p = nuevo_plan(t, X_CLASS, n ? n : guardar(b)); p->raiz = con_nombre(a, t->row, DE_TIPO, "XmlRootAttribute"); usar_caja(t); if (t->en) { p->k = X_ENUM; return p; }
    construir(t); if (!t->vt && !abstracto(t) && (p->crea = propio(t, ".ctor", 0))) pedir_miembro(p->crea);
    /* Quien escribe su propio XML manda, aunque ademas sea un diccionario: se busca primero, porque las interfaces de la clase de base pueden venir antes. */
    bool lista = false, propio_ = false; for (int i = 0; i < t->nifs; i++) { nombre_abierto(t->ifs[i], b); propio_ |= termina(b, "IXmlSerializable"); }
    for (int i = 0; i < t->nifs; i++) { nombre_abierto(t->ifs[i], b);
        if (propio_) { p->k = X_CUSTOM; for (int k = 0; k < t->nargs; k++) if (!t->args[k]->itf) xml_de(t->args[k]); return p; }
        if (termina(b, "Collections.IDictionary") || termina(b, "IDictionary`2")) { p->malo = true; return NULL; } if (termina(b, "Collections.IEnumerable") || termina(b, "IEnumerable`1")) lista = true; }
    if (lista) {
        Metodo *mejor = NULL; Tipo *da = NULL; Lista su = {0};
        for (Tipo *u = t; u && u->row; u = u->base) { for (u32 i = td_met(u->a, u->row), e = td_met(u->a, u->row + 1); i < e; i++) { Metodo *m = metodo(u->a, i, u, NULL, 0, 0); if (!publico(m) || m->fl & MF_STATIC) continue; const u8 *g = blob(u->a, m_sig(u->a, i), NULL); if (*g & 16) continue;
            if (!strcmp(m_nombre(u->a, i), "Add") && datos_de(m) == 1) sumar(&su, m); else if (!da && !strcmp(m_nombre(u->a, i), "GetEnumerator") && !datos_de(m)) { Sig q; sig_met(m, &q); if (q.ret->nargs) da = q.ret->args[0]; } } }
        for (u32 i = 0; i < su.n && !mejor; i++) { Sig q; sig_met(su.v[i], &q); if (q.par[0] == da) mejor = su.v[i]; } if (!mejor && su.n) mejor = su.v[0]; free(su.v);
        if (!mejor) { p->malo = true; return NULL; } p->k = X_COLLECTION; p->suma = mejor; pedir_miembro(mejor); Sig q; sig_met(mejor, &q); return con_item(p, q.par[0]);
    }
    atributos(a, t->row, DE_TIPO, ver_incluido, NULL);
    if (t->base && t->base->k == E_CLASS && !se_llama(t->base, "System.ValueType")) p->base = xml_de(t->base);
    for (u32 i = 0; i < t->nfld; i++) { u32 f = t->fld0 + i; if ((f_fl(a, f) & 0x17) != 6 || t->off[i] == SIN_LUGAR) continue; Parte *x = parte_nueva(p, f_nombre(a, f), tipo_campo(t, f), f, DE_CAMPO, !(f_fl(a, f) & 0x20)); if (x) { x->campo = true; x->off = t->off[i] + (t->vt ? 8 : 0); } }
    static Prop v0[1024]; u32 np = props(t, v0, 1024); Prop *v = malloc((np + 1) * sizeof *v); memcpy(v, v0, np * sizeof *v);
    for (u32 i = 0; i < np; i++) {
        Prop *q = &v[i]; if (!q->lee || q->lee->fl & MF_STATIC || !publico(q->lee) || datos_de(q->lee) || tomado(p, q->n)) continue; bool pone = q->pone && publico(q->pone); Sig g; sig_met(q->lee, &g);
        Parte *x = parte_nueva(p, q->n, g.ret, q->row, DE_PROP, pone); if (!x) continue; x->lee = q->lee; x->pone = pone ? q->pone : NULL; x->virt = q->lee->fl & MF_VIRTUAL && !t->vt;
        if (x->virt) { tabla_virtual(t); pedir_virtual(q->lee); if (pone) pedir_virtual(q->pone); } if (m_rva(q->lee->a, q->lee->row)) pedir_miembro(q->lee); if (pone && m_rva(q->pone->a, q->pone->row)) pedir_miembro(q->pone);
    }
    free(v); return p;
}

/* ---- archivos de datos (XNB): las partes de cada tipo, en el orden del lector de XNA ---- */
typedef struct Dato { Tipo *t; u8 k; u32 dir; struct Dato *uno, *dos, *base, *sig; Tipo *lector; Metodo *crea, *suma; Lista partes; } Dato;
typedef struct { const char *n; Dato *d; Metodo *pone; u32 off; } Trozo;
static Dato *datos_, **datos_fin = &datos_; static u32 ndatos;
typedef struct { Tipo *lee, *lector; Metodo *m; } Lector; static Lista lectores; static bool lectores_vistos;
static void buscar_lectores(void) {      /* clases que derivan de ContentTypeReader<T> */
    lectores_vistos = true;
    for (int z = 0; z < nasm; z++) for (u32 r = 2; r <= asms[z]->rows[TDef]; r++) {
        Asm *a = asms[z]; u32 x = td_ext(a, r); if ((x & 3) != 2) continue; Tipo *t = tipo_def(a, r); if (t->nargs || t->itf) continue; Ctx c = {0}; Tipo *b = tok_tipo(a, 0x1b000000 | x >> 2, &c);
        if (b->nargs != 1 || !se_llama(b, "Microsoft.Xna.Framework.Content.ContentTypeReader`1")) continue; Metodo *m = propio(t, "Read", 2); if (!m) continue; Lector *l = pedir(sizeof *l); l->lee = b->args[0]; l->lector = t; l->m = m; sumar(&lectores, l);
    }
}
static Dato *dato_de(Tipo *t);
static void derivados(Tipo *t) {
    for (int z = 0; z < nasm; z++) for (u32 r = 2; r <= asms[z]->rows[TDef]; r++) { Asm *a = asms[z]; u32 x = td_ext(a, r); if (!x || (x & 3) == 2 || (x & 3) == 0 && a != t->a) continue; if ((x & 3) == 0 ? x >> 2 != t->row : strcmp(txt(a, g_(fila(a, TRef, x >> 2) + a->cRes, a->hs)), td_nombre(t->a, t->row))) continue; Tipo *h = tipo_def(a, r); if (h->nargs) continue; disponer(h); if (h->base == t) dato_de(h); }
}
static void trozo(Dato *d, const char *n, Tipo *t, Metodo *pone, u32 off) { Trozo *x = pedir(sizeof *x); x->n = n; x->d = dato_de(t); x->pone = pone; x->off = off; if (pone) pedir_miembro(pone); sumar(&d->partes, x); }
static Dato *dato_de(Tipo *t) {
    for (Dato *d = datos_; d; d = d->sig) if (d->t == t) return d; Dato *d = pedir(sizeof *d); d->t = t; *datos_fin = d; datos_fin = &d->sig; ndatos++; disponer(t); usar_caja(t);
    if (t->k == E_SZ) { construir(t); d->k = DND_PLAN_ARRAY; d->uno = dato_de(t->el); return d; }
    static const u8 k[32] = { [E_BOOL] = 1 + DND_PLAN_BOOL, [E_U1] = 1 + DND_PLAN_BYTE, [E_I1] = 1 + DND_PLAN_SBYTE, [E_I2] = 1 + DND_PLAN_INT16, [E_U2] = 1 + DND_PLAN_UINT16, [E_CHAR] = 1 + DND_PLAN_CHAR, [E_I4] = 1 + DND_PLAN_INT32, [E_U4] = 1 + DND_PLAN_UINT32, [E_I8] = 1 + DND_PLAN_INT64, [E_U8] = 1 + DND_PLAN_UINT64, [E_R4] = 1 + DND_PLAN_SINGLE, [E_R8] = 1 + DND_PLAN_DOUBLE, [E_STR] = 1 + DND_PLAN_STRING, [E_OBJ] = 1 + DND_PLAN_ANY };
    if (t->k < 32 && k[t->k]) { d->k = k[t->k] - 1; return d; } if (se_llama(t, "Microsoft.Xna.Framework.Color")) { d->k = DND_PLAN_COLOR; return d; }
    if (t->nargs == 1 && se_llama(t, "System.Nullable`1")) { d->k = DND_PLAN_NULLABLE; d->uno = dato_de(t->args[0]); return d; } if (t->en) { d->k = DND_PLAN_ENUM; return d; }
    if (!t->a || !t->row || t->itf) { d->k = DND_PLAN_ANY; return d; } construir(t);
    bool dic = se_llama(t, "Dolphin.Collections.Dictionary`2"); if (dic || se_llama(t, "Dolphin.Collections.List`1") || se_llama(t, "Dolphin.Collections.HashSet`1")) {
        d->k = dic ? DND_PLAN_DICTIONARY : DND_PLAN_LIST; d->uno = dato_de(t->args[0]); if (dic) d->dos = dato_de(t->args[1]); if ((d->crea = propio(t, ".ctor", 0))) pedir_miembro(d->crea); if ((d->suma = propio(t, "Add", dic ? 2 : 1))) pedir_miembro(d->suma); return d; }
    if (!lectores_vistos) buscar_lectores();
    for (u32 i = 0; i < lectores.n; i++) { Lector *l = lectores.v[i]; if (l->lee != t) continue; d->k = DND_PLAN_CUSTOM; d->lector = l->lector; construir(l->lector); usar_desc(l->lector); if ((d->crea = propio(l->lector, ".ctor", 0))) pedir_miembro(d->crea); d->suma = l->m; pedir_miembro(l->m); return d; }
    Asm *a = t->a; d->k = t->vt ? DND_PLAN_STRUCT : DND_PLAN_CLASS; if (!t->vt && !abstracto(t) && (d->crea = propio(t, ".ctor", 0))) pedir_miembro(d->crea); if (!t->vt && t->base && t->base->k == E_CLASS) d->base = dato_de(t->base);
    char b[4096]; nombre_abierto(t, b);
    if (!empieza(b, "Microsoft.Xna.Framework.") || termina(b, "FontData")) {
        static Prop v0[1024]; u32 np = props(t, v0, 1024); Prop *v = malloc((np + 1) * sizeof *v); memcpy(v, v0, np * sizeof *v);
        for (u32 i = 0; i < np; i++) { Prop *q = &v[i]; if (!q->lee || q->lee->fl & MF_STATIC || datos_de(q->lee) || marcado(a, q->row, DE_PROP, "ContentSerializerIgnoreAttribute")) continue; if (!marcado(a, q->row, DE_PROP, "ContentSerializerAttribute") && (!publico(q->lee) || !q->pone || !publico(q->pone))) continue; if (!q->pone) { falta_aviso("dato sin set", q->lee); continue; } Sig g; sig_met(q->lee, &g); trozo(d, q->n, g.ret, q->pone, 0); }
        free(v);
    }
    for (u32 i = 0; i < t->nfld; i++) { u32 f = t->fld0 + i, fl = f_fl(a, f); if (fl & 0x10 || marcado(a, f, DE_CAMPO, "ContentSerializerIgnoreAttribute") || !marcado(a, f, DE_CAMPO, "ContentSerializerAttribute") && ((fl & 7) != 6 || fl & 0x20)) continue; trozo(d, f_nombre(a, f), tipo_campo(t, f), NULL, t->off[i]); }
    if (!t->vt && !t->nargs) derivados(t); return d;
}

/* ---- campos estaticos que en pantalla dividida tiene cada jugador ---- */
static bool ver_final(Asm *a, u32 ct, const char *n, const u8 *v, void *x) { Busca *b = x; if (!n) { u32 r = ct & 0xffffff; for (u32 i = 1; i <= a->rows[TDef]; i++) if (td_met(a, i) <= r && r < td_met(a, i + 1)) { n = td_nombre(a, i); break; } } if (n && !strcmp(n, b->quiero)) b->esta = true; return b->esta; }
static bool lleva(Asm *a, u32 row, int de, const char *n) { Busca b = {n}; atributos(a, row, de, ver_final, &b); return b.esta; }
static Lista jug_refs, jug_datos, jug_inicio; static bool por_jugador;
static void ver_jugador(void) {      /* junta los campos que ya tienen lugar; lo que falte iniciar se pide ahora */
    if (!por_jugador) return; jug_refs.n = jug_datos.n = jug_inicio.n = 0;
    for (int z = 1; z < nasm; z++) { Asm *a = asms[z]; for (u32 r = 2; r <= a->rows[TDef]; r++) {
        Tipo *t = a->def[r]; if (!t || !t->est || t->nargs || lleva(a, r, DE_TIPO, "CompilerGeneratedAttribute")) continue; bool todo = lleva(a, r, DE_TIPO, "InstanceStatics"); u32 n0 = jug_refs.n + jug_datos.n;
        for (u32 i = 0; i < t->nfld; i++) { u32 f = t->fld0 + i; if (!t->est[i] || (f_fl(a, f) & 0x70) != 0x10 || !todo && !lleva(a, f, DE_CAMPO, "InstancedStatic") || lleva(a, f, DE_CAMPO, "NonInstancedStatic")) continue; Tipo *q = tipo_campo(t, f);
            if (es_ref(q)) { sumar(&jug_refs, P(t->est[i])); continue; } sumar(&jug_datos, P(t->est[i])); sumar(&jug_datos, P(q->size)); if (q->k == E_VT && !q->en) for (int k = 0; k < q->nrefs; k++) sumar(&jug_refs, P(t->est[i] + q->refs[k])); }
        if (jug_refs.n + jug_datos.n > n0 && t->mguarda) sumar(&jug_inicio, t->mguarda); } }
}
extern u32 dnd_player_ref_count, dnd_player_raw_count, dnd_player_start_count;
static void tablas_jugador(void) {
    ver_jugador(); if (!por_jugador) return; u32 a = en_dat(4 * jug_refs.n + 4, 4), b = en_dat(4 * jug_datos.n + 4, 4), c = en_dat(4 * jug_inicio.n + 4, 4); memcpy(P(a), jug_refs.v, 4 * jug_refs.n); memcpy(P(b), jug_datos.v, 4 * jug_datos.n); for (u32 i = 0; i < jug_inicio.n; i++) ((u32 *)P(c))[i] = dir_de(jug_inicio.v[i]);
    dnd_player_refs = P(a); dnd_player_ref_count = jug_refs.n; dnd_player_raw = P(b); dnd_player_raw_count = jug_datos.n / 2; dnd_player_starts = P(c); dnd_player_start_count = jug_inicio.n;
}

extern const Desc *const *rt_genericos; extern u32 rt_ngenericos;
/* ---- mapas: casillas guardadas como numero y propiedades que se crean al pedirlas (managed_runtime.c) ---- */
static Tipo *m_comp, *m_tile, *m_fija, *m_props; static Metodo *m_hace; extern DndTileLayout dnd_tile_layout; extern const DndType *dnd_lazy_owner; extern u32 dnd_lazy_field; extern Desc *rt_que_perezoso; extern void *rt_hace_perezoso;
static int campo_de(Tipo *t, const char *n) { for (u32 i = 0; t && i < t->nfld; i++) if (!strcmp(f_nombre(t->a, t->fld0 + i), n)) return (int)i; return -1; }
static void ver_mapas(void) {
    static bool visto; if (visto) return; visto = true; m_comp = por_nombre("xTile.ObjectModel.Component"); m_tile = por_nombre("xTile.Tiles.Tile"); m_fija = por_nombre("xTile.Tiles.StaticTile"); m_props = por_nombre("xTile.ObjectModel.PropertyCollection");
    if (m_comp) disponer(m_comp); if (m_tile) disponer(m_tile);
    if (!m_comp || !m_tile || !m_fija || !m_props || campo_de(m_comp, "m_propertyCollection") < 0) { m_comp = m_tile = NULL; return; }
    construir(m_props); pedir_met(m_hace = propio(m_props, ".ctor", 0)); disponer(m_fija);
}
bool es_casilla(Tipo *t) { ver_mapas(); return m_tile && t == m_tile; }
bool es_perezoso(Tipo *t, u32 campo) { ver_mapas(); return m_comp && t == m_comp && (int)campo == campo_de(m_comp, "m_propertyCollection"); }
static void tablas_mapas(void) {
    vagos_fin(); dnd_lazy_owner = NULL; memset(&dnd_tile_layout, 0, sizeof dnd_tile_layout); if (!m_comp || !m_comp->desc) return;
    #define OF(t, n) (t)->off[campo_de(t, n)]
    dnd_lazy_owner = P(m_comp->desc); dnd_lazy_field = OF(m_comp, "m_propertyCollection"); rt_que_perezoso = P(usar_desc(m_props)); rt_hace_perezoso = P(dir_de(m_hace));
    if (m_fija->desc && m_tile->desc) dnd_tile_layout = (DndTileLayout){P(m_fija->desc), P(m_tile->desc), OF(m_comp, "m_id"), dnd_lazy_field, OF(m_tile, "m_layer"), OF(m_fija, "m_tileSheet"), OF(m_fija, "m_tileIndex"), OF(m_fija, "m_blendMode")};
}
/* ---- descubrir ---- */
static bool usa_genericos;
bool reflejar(void) {
    static u32 vf, vm, vd, vs, vj; static bool antes_datos; u32 n0 = cola.n, d0 = descs.n;
    static Tipo *cambio; if (!cambio) cambio = por_nombre("Dolphin.Runtime.StaticSwitch");
    static u32 vg; static Tipo *tipo; if (!tipo) tipo = por_nombre("Dolphin.Runtime.Type"); for (; vg < cola.n && !usa_genericos; vg++) { Metodo *m = cola.v[vg]; if (m->t == tipo && m->row && !strcmp(m_nombre(m->a, m->row), "MakeGenericType")) usa_genericos = true; }
    for (; vj < cola.n && !por_jugador; vj++) if (((Metodo *)cola.v[vj])->t == cambio && cambio) { por_jugador = true; Tipo *t = por_nombre("StardewValley.LocalMultiplayer"); if (t) { construir(t); usar_desc(t); for (u32 i = 0; i < t->nfld; i++) if ((f_fl(t->a, t->fld0 + i) & 0x50) == 0x10) estatico(t, i, tipo_campo(t, t->fld0 + i)); } }
    for (u32 i = 0; i < enumeran.n; i++) for (u32 k = 0; k < fichas.n; k++) { Ficha *f = fichas.v[k]; Tipo *t = f->t; if (f->en != enumeran.v[i] || !t->a || !t->row || t->nargs || t->a == asms[0] || en_lista(&reflejados, t)) continue;
        sumar(&reflejados, t); usar_desc(t); for (u32 r = td_met(t->a, t->row), e = td_met(t->a, t->row + 1); r < e; r++) if (reflejable(t->a, r)) { Metodo *m = metodo(t->a, r, t, NULL, 0, 0); pedir_miembro(m); pedir_met(metodo(t->a, r, t, NULL, 0, M_LIBRE)); atributos(t->a, r, DE_METODO, ver_atributo, NULL); } }
    for (u32 i = 0; i < piden.n; i++) for (u32 k = 0; k < fichas.n; k++) { Ficha *f = fichas.v[k]; Tipo *t = f->t; if (f->en != piden.v[i] || !t->a || !t->row || t->nargs || t->itf || en_lista(&conprops, t)) continue;
        sumar(&conprops, t); usar_desc(t); static Prop v[1024]; u32 np = props(t, v, 1024); for (u32 j = 0; j < np; j++) if (prop_util(&v[j])) { if (v[j].lee) pedir_miembro(v[j].lee); if (v[j].pone) pedir_miembro(v[j].pone); atributos(t->a, v[j].row, DE_PROP, ver_atributo, NULL); } }
    /* Activator.CreateInstance(tipo): cualquier clase del programa que este en uso */
    if (crea_por_tipo) {
        if (crea_con_datos && !antes_datos) { antes_datos = true; vd = 0; }
        for (; vd < descs.n; vd++) { Tipo *t = descs.v[vd]; if (!descripto(t) || t->itf || t->vt || t->deleg) continue; Metodo *c = propio(t, ".ctor", 0); if (c && !abstracto(t)) { construir(t); pedir_met(c); } if (crea_con_datos && !abstracto(t)) { construir(t); pedir_ctores(t); } }
        if (crea_con_datos && por_su_nombre) { Asm *a = programa(); for (u32 r = 2; r <= a->rows[TDef]; r++) { if ((td_flags(a, r) & 0x87) != 1) continue; Tipo *t = tipo_def(a, r); if (t->desc || t->vt || t->nargs || !descripto(t)) continue; disponer(t); if (!t->base || !t->base->desc || !descripto(t->base)) continue; bool si = false; for (u32 i = td_met(a, r), e = td_met(a, r + 1); i < e && !si; i++) si = !strcmp(m_nombre(a, i), ".ctor") && ctor_util(metodo(a, i, t, NULL, 0, 0)); if (si) usar_desc(t); } }
    }
    for (; vm < cola.n; vm++) { Metodo *m = cola.v[vm]; if (m->t == t_planes && t_planes && m->nma == 1) { Tipo *t = m->ma[0]; if (!se_llama(t, "Microsoft.Xna.Framework.Graphics.Texture2D") && !se_llama(t, "Microsoft.Xna.Framework.Graphics.Effect") && !se_llama(t, "Microsoft.Xna.Framework.Content.SpriteFont")) dato_de(t); } }
    if (serie.n) {
        if (vs != serie.n) { vs = serie.n; vf = 0; }
        Metodo *u = NULL; bool si = false; for (; vf < fichas.n; vf++) { Ficha *f = fichas.v[vf]; if (f->en != u) { u = f->en; si = en_lista(&serie, u->t) || u->t != t_xml && llama_a_serie(u); } if (si && !f->t->itf && f->t->k != E_SZ) xml_de(f->t); }
        static u32 vg, vgs; if (vgs != serie.n) { vgs = serie.n; vg = 0; } for (; vg < cola.n; vg++) { Metodo *m = cola.v[vg]; if (m->nma && en_lista(&serie, m->t)) for (int i = 0; i < m->nma; i++) if (!m->ma[i]->itf) xml_de(m->ma[i]); }
    }
    return cola.n != n0 || descs.n != d0;
}

/* ---- tablas finales ---- */
typedef struct { DndAttribute v[32]; int n; } Atrs;
static bool sumar_atributo(Asm *a, u32 ct, const char *n, const u8 *v, void *x) {
    Atrs *q = x; Metodo *m = tok_met(a, ct, NULL, NULL); if (!m || !m->t->desc || q->n >= 31) return false; const u8 *s = firma_ctor(a, ct); s++; u32 np = cu(&s); DndAttribute *o = &q->v[q->n];
    if (!np) { o->type = P(m->t->desc); o->texts = NULL; o->count = -1; q->n++; return false; } s++; if (np != 1 || s[0] != E_SZ || s[1] != E_STR) return false; i32 c = L32(v); v += 4; if (c < 1) return false;
    u32 l = en_dat(4 * c, 4); for (i32 i = 0; i < c; i++) { const char *z = texto_md(&v); ((u32 *)P(l))[i] = dato_texto(z ? z : ""); } o->type = P(m->t->desc); o->texts = P(l); o->count = c; q->n++; return false;
}
static const DndAttribute *lista_atributos(Asm *a, u32 row, int de) { Atrs q = {.n = 0}; atributos(a, row, de, sumar_atributo, &q); if (!q.n) return NULL; u32 d = en_dat((q.n + 1) * sizeof(DndAttribute), 4); memcpy(P(d), q.v, q.n * sizeof(DndAttribute)); return P(d); }
static const DndType *const *lista_tipos(Tipo **v, int n) { if (!n) return NULL; u32 d = en_dat(4 * n, 4); for (int i = 0; i < n; i++) ((u32 *)P(d))[i] = desc_o_objeto(v[i]); return P(d); }
static void info_clase(Tipo *t) {
    u32 argo[32];
    Asm *a = t->a; Desc *d = P(t->desc); DndTypeInfo x = {0}; if (abstracto(t)) x.flags |= DND_INFO_ABSTRACT; if (t->itf) x.flags |= DND_INFO_INTERFACE; Metodo *c = t->itf || t->vt ? NULL : propio(t, ".ctor", 0);
    if (t->nargs) {
        if (t->abierto && t != tipo_def(a, t->row)) return; if (t->abierto) { for (int i = 0; i < t->nargs; i++) argo[i] = usar_desc(prim[E_OBJ]); u32 q = en_dat(4 * t->nargs, 4); memcpy(P(q), argo, 4 * t->nargs); x.argument_count = t->nargs; x.arguments = P(q); q = en_dat(sizeof x, 4); memcpy(P(q), &x, sizeof x); d->info = P(q); return; }
        x.flags &= DND_INFO_INTERFACE; x.argument_count = t->nargs; x.arguments = lista_tipos(t->args, t->nargs); if (c && a == programa() && !abstracto(t)) x.create = P(dir_de(c)); Tipo *g = tipo_def(a, t->row); if (g->desc) x.enum_names = P(g->desc);
        u32 q = en_dat(sizeof x, 4); memcpy(P(q), &x, sizeof x); d->info = P(q); return;
    }
    bool pr = en_lista(&conprops, t), des = descripto(t) || se_llama(t, "Dolphin.Runtime.StaticSwitch+Holder"), re = en_lista(&reflejados, t); static DndMember v[4096]; int n = 0;
    if ((des || pr || re) && !t->itf) {
        #define MAS (n < 4095 ? memset(&v[n], 0, sizeof *v), &v[n++] : (morir("clase con demasiados miembros"), v))
        if (des || pr) for (u32 i = 0; i < t->nfld; i++) {
            u32 f = t->fld0 + i, fl = f_fl(a, f); const char *z = f_nombre(a, f); if (fl & 0x40 || strchr(z, '<')) continue; Tipo *ft = tipo_campo(t, f); bool est = fl & 0x10, nu = false; if (est && !(t->est && t->est[i])) continue; Tipo *q = ft; if (nulable(&q)) { if (q->desc) { ft = q; nu = true; } else q = ft; }
            DndMember *m = MAS; m->name = P(dato_texto(z)); m->type = P(desc_o_objeto(ft)); m->flags = (est ? DND_MEMBER_STATIC : 0) | ((fl & 7) == 6 ? DND_MEMBER_PUBLIC : 0) | (fl & 0x20 ? DND_MEMBER_READONLY : 0) | (nu ? DND_MEMBER_NULLABLE : es_ref(ft) ? DND_MEMBER_REFERENCE : 0);
            if (!est && t->off[i] == SIN_LUGAR) { n--; continue; } m->size = es_ref(ft) ? 4 : ft->size; if (est) { m->address = P(t->est[i]); if (t->mguarda) m->call = P(dir_de(t->mguarda)); } else m->offset = t->off[i] + (t->vt ? 8 : 0); if (pr) m->attributes = lista_atributos(a, f, DE_CAMPO);
        }
        if (re) for (u32 r = td_met(a, t->row), e = td_met(a, t->row + 1); r < e; r++) if (reflejable(a, r)) { Metodo *q = metodo(a, r, t, NULL, 0, 0); Sig s; sig_met(q, &s); DndMember *m = MAS; m->name = P(dato_texto(m_nombre(a, r))); m->type = s.ret->k == E_VOID ? NULL : P(desc_o_objeto(s.ret)); m->call = P(dir_de(q)); m->address = P(dir_de(metodo(a, r, t, NULL, 0, M_LIBRE))); m->parameters = lista_tipos(s.par, s.n); m->parameter_count = s.n; m->flags = DND_MEMBER_METHOD | DND_MEMBER_STATIC | DND_MEMBER_PUBLIC; m->attributes = lista_atributos(a, r, DE_METODO); }
        if (pr) { static Prop w[1024]; u32 np = props(t, w, 1024); for (u32 i = 0; i < np; i++) { Prop *q = &w[i]; if (!prop_util(q)) continue; Metodo *p = q->lee ? q->lee : q->pone; Sig s; sig_met(p, &s); Tipo *z = q->lee ? s.ret : s.par[0]; bool nu = nulable(&z);
            DndMember *m = MAS; m->name = P(dato_texto(q->n)); m->type = P(desc_o_objeto(z)); m->call = P(dir_de(q->lee)); m->address = P(dir_de(q->pone)); m->flags = DND_MEMBER_PROPERTY | (p->fl & MF_STATIC ? DND_MEMBER_STATIC : 0) | (publico(p) ? DND_MEMBER_PUBLIC : 0) | (q->pone && !publico(q->pone) ? DND_MEMBER_READONLY : 0) | (m->call ? DND_MEMBER_READ : 0) | (m->address ? DND_MEMBER_WRITE : 0) | (nu ? DND_MEMBER_NULLABLE : 0); m->attributes = lista_atributos(a, q->row, DE_PROP); } }
        for (u32 r = td_met(a, t->row), e = td_met(a, t->row + 1); r < e; r++) if (!strcmp(m_nombre(a, r), ".ctor")) { Metodo *q = metodo(a, r, t, NULL, 0, 0); if (!en_lista(&miembros_, q) || !datos_de(q)) continue; Sig s; sig_met(q, &s); DndMember *m = MAS; m->name = P(dato_texto(".ctor")); m->call = P(dir_de(q)); m->parameters = lista_tipos(s.par, s.n); m->parameter_count = s.n; m->flags = DND_MEMBER_CONSTRUCTOR | (publico(q) ? DND_MEMBER_PUBLIC : 0); }
        if (c && !abstracto(t)) x.create = P(dir_de(c));
    } else if (c && !abstracto(t) && en_lista(&miembros_, c)) x.create = P(dir_de(c)); else if (!x.flags) return;
    if (n) { u32 q = en_dat(n * sizeof *v, 4); memcpy(P(q), v, n * sizeof *v); x.members = P(q); x.member_count = n; } u32 q = en_dat(sizeof x, 4); memcpy(P(q), &x, sizeof x); d->info = P(q);
}
extern const char *dnd_program_version; extern u32 dnd_xml_plan_count; extern const DndXmlPlan *const *dnd_xml_plans;
static bool ver_version(Asm *a, u32 ct, const char *n, const u8 *v, void *x) { if (!n || strcmp(n, "AssemblyInformationalVersionAttribute")) return false; const char *s = texto_md(&v); if (s) *(const char **)x = P(dato_texto(s)); return true; }
static void tablas_xml(void) {
    for (Plan *p = xml_; p; p = p->sig) for (u32 i = 0; i < p->partes.n;) if (((Parte *)p->partes.v[i])->p->malo || p->base && tomado(p->base, ((Parte *)p->partes.v[i])->n)) { memmove(p->partes.v + i, p->partes.v + i + 1, (p->partes.n - i - 1) * sizeof(void *)); p->partes.n--; } else i++;
    u32 l = en_dat(4 * nxml + 4, 4), n = 0; for (Plan *p = xml_; p; p = p->sig) if (!p->malo) { p->dir = en_dat(sizeof(DndXmlPlan), 4); ((u32 *)P(l))[n++] = p->dir; }
    for (Plan *p = xml_; p; p = p->sig) if (!p->malo) {
        DndXmlPlan *x = P(p->dir); x->name = P(dato_texto(p->n ? p->n : "")); if (p->raiz) x->root = P(dato_texto(p->raiz)); x->kind = p->k; x->nullable_item = p->item_nulable; if (p->t) x->type = P(p->t->desc); if (p->item) x->item = P(p->item->dir); if (p->base) x->base = P(p->base->dir); x->create = P(p->arr ? p->arr->desc : dir_de(p->crea)); x->add = P(dir_de(p->suma)); x->part_count = p->partes.n; if (!p->partes.n) continue;
        DndXmlPart *v = P(en_dat(p->partes.n * sizeof *v, 4)); x->parts = v;
        for (u32 i = 0; i < p->partes.n; i++) { Parte *q = p->partes.v[i]; DndXmlPart *y = &v[i]; y->name = y->at.name = P(dato_texto(q->n)); if (q->item) y->item = P(dato_texto(q->item)); y->plan = P(q->p->dir); y->at.type = P(desc_o_objeto(q->t)); y->shape = q->forma; y->should = P(dir_de(q->debe)); y->get_slot = y->set_slot = -1;
            if (q->campo) { y->at.offset = q->off; y->at.size = es_ref(q->t) ? 4 : q->t->size; if (es_ref(q->t)) y->at.flags = DND_MEMBER_REFERENCE; } else { y->at.flags = DND_MEMBER_PROPERTY; y->at.call = P(dir_de(q->lee)); y->at.address = P(dir_de(q->pone)); if (q->virt) { y->get_slot = q->lee->slot; if (q->pone) y->set_slot = q->pone->slot; } } }
    }
    dnd_xml_plans = P(l); dnd_xml_plan_count = n;
}
static void tablas_datos(void) {
    u32 l = en_dat(4 * ndatos + 4, 4), n = 0; for (Dato *d = datos_; d; d = d->sig) { d->dir = en_dat(sizeof(DndPlan), 4); ((u32 *)P(l))[n++] = d->dir; }
    for (Dato *d = datos_; d; d = d->sig) {      /* type lleva siempre el tipo; el del lector propio va en base */
        DndPlan *x = P(d->dir); x->name = ((Desc *)P(d->t->desc))->nombre; x->type = P(d->t->desc); x->kind = d->k; x->size = es_ref(d->t) ? 4 : d->t->size; if (d->uno) x->first = P(d->uno->dir); if (d->dos) x->second = P(d->dos->dir); x->base = d->lector ? P(d->lector->desc) : d->base ? P(d->base->dir) : NULL; x->create = P(dir_de(d->crea)); x->add = P(dir_de(d->suma)); x->member_count = d->partes.n; if (!d->partes.n) continue;
        DndPlanMember *v = P(en_dat(d->partes.n * sizeof *v, 4)); x->members = v; for (u32 i = 0; i < d->partes.n; i++) { Trozo *q = d->partes.v[i]; v[i].name = P(dato_texto(q->n)); v[i].plan = P(q->d->dir); v[i].set = P(dir_de(q->pone)); v[i].offset = q->off; v[i].size = es_ref(q->d->t) ? 4 : q->d->t->size; }
    }
    dnd_plans = P(l); dnd_plan_count = n;
}
void reflejar_fin(void) {
    usar_desc(prim[E_OBJ]); u32 n = 0; Lista pr = {0}, ge = {0};
    /* Type.MakeGenericType busca entre los tipos ya armados: solo si el programa lo usa */
    if (usa_genericos) { u32 n0 = descs.n; for (u32 i = 0; i < n0; i++) { Tipo *t = descs.v[i]; if (!t->nargs || t->abierto || !t->constr || t->a != programa() || strchr(td_nombre(t->a, t->row), '<')) continue; usar_desc(tipo_def(t->a, t->row)); sumar(&ge, t); } }
    for (u32 i = 0; i < descs.n; i++) { Tipo *t = descs.v[i]; if (t->a && t->row && !t->en && !es_prim(t)) info_clase(t); if (descripto(t) || t->nargs && t->abierto && t == tipo_def(t->a, t->row)) sumar(&pr, t); }
    if (ge.n) { u32 l = en_dat(4 * ge.n, 4); for (u32 i = 0; i < ge.n; i++) ((u32 *)P(l))[i] = ((Tipo *)ge.v[i])->desc; rt_genericos = P(l); rt_ngenericos = ge.n; free(ge.v); }
    u32 l = en_dat(4 * pr.n + 4, 4); for (u32 i = 0; i < pr.n; i++) ((u32 *)P(l))[n++] = ((Tipo *)pr.v[i])->desc; dnd_program_types = P(l); dnd_program_type_count = n; free(pr.v);
    const char *v = P(dato_texto("")); atributos(programa(), 1, DE_DLL, ver_version, &v); dnd_program_version = v; tablas_xml(); tablas_datos(); tablas_jugador(); tablas_mapas();
}
void informe_reflejo(void) { printf("reflexion: %u tipos por nombre, %u tablas de XML, %u de datos\n", dnd_program_type_count, dnd_xml_plan_count, dnd_plan_count); }
