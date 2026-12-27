#include "md.h"
#include <stdarg.h>
#include <setjmp.h>
Asm *asms[32]; int nasm; Tipo *prim[32]; u32 ntipos; size_t pedido;
jmp_buf *suave;      /* para medir: si hay, un metodo que no se puede traducir no corta todo */
void (*al_morir)(const char *);
void morir(const char *f, ...) { va_list a; va_start(a, f); char b[512]; vsnprintf(b, sizeof b, f, a); printf("traductor: %s\n", b); if (al_morir && !suave) al_morir(b); fflush(stdout); if (suave) longjmp(*suave, 1); exit(3); }
static u8 *arena; static size_t queda;
void *pedir(size_t n) {
    n = ALIN(n, 8); pedido += n;
    if (n > 32768) { void *p = calloc(1, n); if (!p) morir("sin memoria (%u)", (u32)n); return p; }
    if (n > queda) { queda = 65536; arena = calloc(1, queda); if (!arena) morir("sin memoria"); }
    void *p = arena; arena += n; queda -= n; return p;
}
/* ---- archivo ---- */
/* Traducir salta mucho dentro de las DLL y en una SD de verdad cada lectura tarda milisegundos: los trozos leidos se guardan y se suelta el que hace mas que no se usa. */
#define TROZO 16384u
typedef struct { Asm *a; u32 at, n, uso; } Trozo;
static u8 vent[4 * TROZO] __attribute__((aligned(32))), *lugar_trozos = vent; static Trozo trozos0[4], *trozos = trozos0, *va; static u32 ntrozos = 4, reloj; u32 lecturas, vueltas; void (*lectura_prueba)(u32);
void lectura_memoria(void *p, u32 n) { va = NULL; if (!p) { lugar_trozos = vent; trozos = trozos0; ntrozos = 4; memset(trozos0, 0, sizeof trozos0); return; } ntrozos = (n - 32) / (TROZO + sizeof(Trozo)); lugar_trozos = p; trozos = (Trozo *)((u8 *)p + ntrozos * TROZO); memset(trozos, 0, ntrozos * sizeof(Trozo)); }
static Trozo *trozo(Asm *a, u32 at) {
    at &= ~(TROZO - 1); if (va && va->a == a && va->at == at) return va; Trozo *v = trozos; reloj++;
    for (u32 i = 0; i < ntrozos; i++) { Trozo *t = trozos + i; if (t->a == a && t->at == at) { t->uso = reloj; return va = t; } if (t->uso < v->uso) v = t; }
    if (v->a) vueltas++; lecturas++; v->a = a; v->at = at; v->uso = reloj; fseek(a->f, at, SEEK_SET); v->n = fread(lugar_trozos + (v - trozos) * TROZO, 1, TROZO, a->f); if (lectura_prueba) lectura_prueba(v->n); return va = v;
}
static void leer(Asm *a, u32 at, void *to, u32 n) {
    u8 *o = to;
    while (n) {
        Trozo *t = trozo(a, at); if (at >= t->at + t->n) { memset(o, 0, n); return; }
        u32 k = t->at + t->n - at; if (k > n) k = n; memcpy(o, lugar_trozos + (t - trozos) * TROZO + at - t->at, k); o += k; at += k; n -= k;
    }
}
static u32 rva(Asm *a, u32 r) { for (int i = 0; i < a->nsec; i++) if (r >= a->sec[i].va && r < a->sec[i].va + a->sec[i].sz) return r - a->sec[i].va + a->sec[i].raw; return 0; }
void leer_il(Asm *a, u32 r, void *to, u32 n) { leer(a, rva(a, r), to, n); }
/* ---- tablas ---- */
static int cx(Asm *a, int bits, int n, const int *t) { u32 m = 0; for (int i = 0; i < n; i++) if (a->rows[t[i]] > m) m = a->rows[t[i]]; return m >= (1u << (16 - bits)) ? 4 : 2; }
#define CX(b, ...) cx(a, b, sizeof((int[]){__VA_ARGS__}) / sizeof(int), (int[]){__VA_ARGS__})
static void anchos(Asm *a) {
    int hs = a->hs, hg = a->hg, hb = a->hb; u32 s[64] = {0};
    a->cTDR = CX(2, TDef, TRef, TSpec); a->cRes = CX(2, TMod, TModR, 0x23, TRef); a->cMRP = CX(3, TDef, TRef, TModR, TMet, TSpec); a->cHasC = CX(2, TFld, TPar, TPr);
    a->cHasA = CX(5, TMet, TFld, TRef, TDef, TPar, TIfc, TMem, TMod, TSec, TPr, TEv, TSig, TModR, TSpec, 0x20, 0x23, 0x26, 0x27, 0x28, TGPar, TGCon, TMSpec); a->cCusT = CX(3, TMet, TMem);
    a->cMar = CX(1, TFld, TPar); a->cDecl = CX(2, TDef, TMet, 0x20); a->cSem = CX(1, TEv, TPr); a->cMDR = CX(1, TMet, TMem); a->cFwd = CX(1, TFld, TMet); a->cImpl = CX(2, 0x26, 0x23, 0x27); a->cTM = CX(1, TDef, TMet);
#define IX(t) ix(a, t)
    s[TMod] = 2 + hs + 3 * hg; s[TRef] = a->cRes + 2 * hs; s[TDef] = 4 + 2 * hs + a->cTDR + IX(TFld) + IX(TMet); s[TFldP] = IX(TFld); s[TFld] = 2 + hs + hb; s[TMetP] = IX(TMet); s[TMet] = 8 + hs + hb + IX(TPar); s[TParP] = IX(TPar);
    s[TPar] = 4 + hs; s[TIfc] = IX(TDef) + a->cTDR; s[TMem] = a->cMRP + hs + hb; s[TCon] = 2 + a->cHasC + hb; s[TCus] = a->cHasA + a->cCusT + hb; s[TMar] = a->cMar + hb; s[TSec] = 2 + a->cDecl + hb; s[TLay] = 6 + IX(TDef); s[TFLay] = 4 + IX(TFld); s[TSig] = hb;
    s[TEvM] = IX(TDef) + IX(TEv); s[TEvP] = IX(TEv); s[TEv] = 2 + hs + a->cTDR; s[TPrM] = IX(TDef) + IX(TPr); s[TPrP] = IX(TPr); s[TPr] = 2 + hs + hb; s[TSem] = 2 + IX(TMet) + a->cSem; s[TImp] = IX(TDef) + 2 * a->cMDR; s[TModR] = hs; s[TSpec] = hb;
    s[TIMap] = 2 + a->cFwd + hs + IX(TModR); s[TRva] = 4 + IX(TFld); s[0x20] = 16 + hb + 2 * hs; s[0x23] = 12 + 2 * hb + 2 * hs; s[0x26] = 4 + hs + hb; s[0x27] = 8 + 2 * hs + a->cImpl; s[0x28] = 8 + hs + a->cImpl; s[TNest] = 2 * IX(TDef); s[TGPar] = 4 + a->cTM + hs; s[TMSpec] = a->cMDR + hb; s[TGCon] = IX(TGPar) + a->cTDR;
    for (int i = 0; i < 64; i++) a->rsz[i] = s[i];
}
u32 cu(const u8 **p) { u32 a = *(*p)++; if (!(a & 0x80)) return a; if (!(a & 0x40)) return (a & 0x3f) << 8 | *(*p)++; u32 v = (a & 0x1f) << 24 | (*p)[0] << 16 | (*p)[1] << 8 | (*p)[2]; *p += 3; return v; }
const u8 *blob(Asm *a, u32 o, u32 *n) { const u8 *p = a->blob + o; u32 k = cu(&p); if (n) *n = k; return p; }
/* primera fila de una tabla ordenada cuya columna vale v; 0 si no hay */
u32 fila_de(Asm *a, int t, int col, int w, u32 v) {
    u32 lo = 1, hi = a->rows[t] + 1;
    while (lo < hi) { u32 m = (lo + hi) / 2; if (g_(fila(a, t, m) + col, w) < v) lo = m + 1; else hi = m; }
    return lo <= a->rows[t] && g_(fila(a, t, lo) + col, w) == v ? lo : 0;
}
static u32 dueno(Asm *a, u32 i, u32 (*f)(Asm *, u32)) { u32 lo = 1, hi = a->rows[TDef]; while (lo < hi) { u32 m = (lo + hi + 1) / 2; if (f(a, m) <= i) lo = m; else hi = m - 1; } return lo; }
/* ---- nombres ---- */
static u32 hs_(const char *s) { u32 h = 2166136261u; for (; *s; s++) h = (h ^ (u8)*s) * 16777619u; return h; }
static void nombre_def(Asm *a, u32 row, char *o) {
    u32 p = a->padre[row]; if (p) { nombre_def(a, p, o); o += strlen(o); sprintf(o, "+%s", td_nombre(a, row)); return; }
    const char *n = td_ns(a, row); sprintf(o, "%s%s%s", n, *n ? "." : "", td_nombre(a, row));
}
typedef struct Nom { u32 h; u32 a, row; struct Nom *sig; } Nom; static Nom *noms[4096];
static bool hallar(const char *full, u32 *a, u32 *row) {
    char t[1024]; u32 h = hs_(full);
    for (Nom *n = noms[h & 4095]; n; n = n->sig) if (n->h == h) { nombre_def(asms[n->a], n->row, t); if (!strcmp(t, full)) { *a = n->a; *row = n->row; return true; } }
    return false;
}
static const struct { const char *de, *a; } alias[] = {
#include "alias.inc"
};
static u32 alias_h[sizeof alias / sizeof *alias];
static const char *cambiar(const char *n) { if (!*alias_h) for (u32 i = 0; i < sizeof alias / sizeof *alias; i++) alias_h[i] = hs_(alias[i].de); u32 h = hs_(n); for (u32 i = 0; i < sizeof alias / sizeof *alias; i++) if (alias_h[i] == h && !strcmp(alias[i].de, n)) return alias[i].a; return NULL; }
static void ref_simple(Asm *a, u32 row, char *o) {
    const u8 *p = fila(a, TRef, row); u32 s = g_(p, a->cRes); const char *n = txt(a, g_(p + a->cRes, a->hs)), *ns = txt(a, g_(p + a->cRes + a->hs, a->hs));
    if ((s & 3) == 3) { ref_simple(a, s >> 2, o); o += strlen(o); sprintf(o, "+%s", n); } else sprintf(o, "%s%s%s", ns, *ns ? "." : "", n);
}
bool ref_nombre(Asm *a, u32 row, char *o) { u32 x, y; ref_simple(a, row, o); const char *c = cambiar(o); if (c && hallar(c, &x, &y)) { strcpy(o, c); return true; } return hallar(o, &x, &y); }
Tipo *por_nombre(const char *full) { u32 a, r; const char *c = cambiar(full); if (c && hallar(c, &a, &r) || hallar(full, &a, &r)) return tipo_def(asms[a], r); return NULL; }

static const char *const pnom[32] = { [E_VOID] = "Void", [E_BOOL] = "Boolean", [E_CHAR] = "Char", [E_I1] = "SByte", [E_U1] = "Byte", [E_I2] = "Int16", [E_U2] = "UInt16", [E_I4] = "Int32", [E_U4] = "UInt32", [E_I8] = "Int64", [E_U8] = "UInt64", [E_R4] = "Single", [E_R8] = "Double", [E_STR] = "String", [E_TR] = "TypedReference", [E_I] = "IntPtr", [E_U] = "UIntPtr", [E_OBJ] = "Object" };
static const u8 ptam[32] = { [E_BOOL] = 1, [E_CHAR] = 2, [E_I1] = 1, [E_U1] = 1, [E_I2] = 2, [E_U2] = 2, [E_I4] = 4, [E_U4] = 4, [E_I8] = 8, [E_U8] = 8, [E_R4] = 4, [E_R8] = 8, [E_STR] = 4, [E_PTR] = 4, [E_REF] = 4, [E_I] = 4, [E_U] = 4, [E_FN] = 4, [E_OBJ] = 4, [E_CLASS] = 4, [E_SZ] = 4, [E_ARR] = 4, [E_VAR] = 4, [E_MVAR] = 4 };
Asm *cargar(const char *ruta) {
    Asm *a = pedir(sizeof *a); u8 h[4096]; a->f = fopen(ruta, "rb"); if (!a->f) morir("no puedo abrir %s", ruta); setvbuf(a->f, NULL, _IONBF, 0);
    a->num = nasm; leer(a, 0, h, sizeof h); u32 pe = L32(h + 0x3c), opt = pe + 24; a->nsec = L16(h + pe + 6); if (a->nsec > 16) morir("%s: secciones", ruta);
    bool p64 = L16(h + opt) == 0x20b; u32 so = opt + L16(h + pe + 20);
    for (int i = 0; i < a->nsec; i++) { const u8 *s = h + so + 40 * i; a->sec[i].va = L32(s + 12); a->sec[i].sz = L32(s + 16); a->sec[i].raw = L32(s + 20); }
    u8 c[72]; leer(a, rva(a, L32(h + opt + (p64 ? 112 : 96) + 14 * 8)), c, 72); a->entrada = L32(c + 20); u32 mo = rva(a, L32(c + 8)), mn = L32(c + 12); if (!mo) morir("%s no es de .NET", ruta);
    a->md = pedir(mn + 8); leer(a, mo, a->md, mn); u8 *t = NULL; u32 q = 16 + L32(a->md + 12); int ns = L16(a->md + q + 2); q += 4;
    while (ns--) { u32 o = L32(a->md + q); const char *n = (char *)a->md + q + 8; u8 *d = a->md + o; if (!strcmp(n, "#~")) t = d; else if (!strcmp(n, "#Strings")) a->strs = d; else if (!strcmp(n, "#Blob")) a->blob = d; else if (!strcmp(n, "#US")) a->us = d; q += 8 + ALIN(strlen(n) + 1, 4); }
    if (!t) morir("%s: metadatos rotos (en %u, %u bytes; %02x%02x%02x%02x)", ruta, mo, mn, a->md[0], a->md[1], a->md[2], a->md[3]);
    a->hs = t[6] & 1 ? 4 : 2; a->hg = t[6] & 2 ? 4 : 2; a->hb = t[6] & 4 ? 4 : 2; u32 v0 = L32(t + 8), v1 = L32(t + 12); const u8 *r = t + 24;
    for (int i = 0; i < 64; i++) if ((i < 32 ? v0 >> i : v1 >> (i - 32)) & 1) { a->rows[i] = L32(r); r += 4; }
    anchos(a); for (int i = 0; i < 64; i++) { a->tab[i] = (u8 *)r; r += a->rows[i] * a->rsz[i]; }
    snprintf(a->nombre, 64, "%s", txt(a, g_(fila(a, TMod, 1) + 2, a->hs)));
    u32 nt = a->rows[TDef]; a->def = pedir((nt + 1) * sizeof *a->def); a->padre = pedir((nt + 1) * 4); a->ref = pedir((a->rows[TRef] + 1) * 4); a->mref = pedir((a->rows[TMem] + 1) * 4);
    for (u32 i = 1; i <= a->rows[TNest]; i++) { const u8 *p = fila(a, TNest, i); a->padre[g_(p, ix(a, TDef))] = g_(p + ix(a, TDef), ix(a, TDef)); }
    const char *nb = ruta; for (const char *q = ruta; *q; q++) if (*q == '/') nb = q + 1; snprintf(a->nombre, sizeof a->nombre, "%s", nb); { char *q = strrchr(a->nombre, '.'); if (q) *q = 0; }
    asms[nasm++] = a; char b[1024], pn[64];
    for (u32 i = 2; i <= nt; i++) { nombre_def(a, i, b); u32 ha = hs_(b), x, y; if (hallar(b, &x, &y)) continue; Nom *n = pedir(sizeof *n); n->h = ha; n->a = a->num; n->row = i; Nom **e = &noms[ha & 4095]; while (*e) e = &(*e)->sig; *e = n; }
    if (nasm == 1) for (int k = 1; k < 32; k++) if (pnom[k]) {
        sprintf(pn, "System.%s", pnom[k]); u32 x, y = 0; hallar(pn, &x, &y); Tipo *z = prim[k] = pedir(sizeof *z); z->k = k; z->a = a; z->row = y; z->id = ++ntipos; z->hash = k * 7919; z->size = ptam[k]; z->al = ptam[k] ? ptam[k] : 1; z->vt = ptam[k] && k != E_STR && k != E_OBJ; if (y) a->def[y] = z;
    }
    return a;
}
/* ---- tipos: uno solo por cada tipo distinto ---- */
static Tipo **mesa; static u32 ncap;
static Tipo *unico(Tipo *m) {
    u32 h = m->k * 31 + m->rank; if (m->a) h = (h ^ (m->a->num << 20 | m->row)) * 16777619u; else h ^= (u32)(uintptr_t)m->extra; if (m->el) h = (h ^ m->el->id) * 16777619u; h = (h ^ m->rank) * 16777619u; for (int i = 0; i < m->nargs; i++) h = (h ^ m->args[i]->id) * 16777619u; h ^= h >> 15;
    if (!mesa) { ncap = 16384; mesa = pedir(ncap * sizeof *mesa); }
    for (Tipo *t = mesa[h & (ncap - 1)]; t; t = t->sig) if (t->hash == h && t->k == m->k && t->rank == m->rank && t->a == m->a && t->row == m->row && t->el == m->el && t->nargs == m->nargs && t->extra == m->extra && !memcmp(t->args, m->args, m->nargs * sizeof *m->args)) return t;
    Tipo *t = pedir(sizeof *t); *t = *m; t->hash = h; t->id = ++ntipos; if (m->nargs) { t->args = pedir(m->nargs * sizeof *t->args); memcpy(t->args, m->args, m->nargs * sizeof *t->args); }
    for (int i = 0; i < t->nargs; i++) t->abierto |= t->args[i]->abierto; if (t->el) t->abierto |= t->el->abierto; if (t->k == E_VAR || t->k == E_MVAR) t->abierto = 1;
    t->sig = mesa[h & (ncap - 1)]; mesa[h & (ncap - 1)] = t; return t;
}
Tipo *tipo_de(int k, Tipo *el, int rank) { Tipo m = {.k = k, .el = el, .rank = rank, .size = 4, .al = 4}; if (k == E_PTR || k == E_REF || k == E_FN) m.vt = k != E_REF; return unico(&m); }
static int gen_de(Asm *a, u32 row, int met) { u32 v = row << 1 | met, r = fila_de(a, TGPar, 4, a->cTM, v); int n = 0; while (r && r <= a->rows[TGPar] && g_(fila(a, TGPar, r) + 4, a->cTM) == v) n++, r++; return n; }
static void clase_de(Asm *a, u32 row, Tipo *m) {      /* lo que se sabe sin disponerlo */
    u32 f = td_flags(a, row), x = td_ext(a, row); m->itf = f >> 5 & 1; m->bfi = f >> 20 & 1; m->k = E_CLASS; char b[1024] = "";
    if (x && (x & 3) == 0) nombre_def(a, x >> 2, b); else if ((x & 3) == 1) ref_simple(a, x >> 2, b);
    if (!strcmp(b, "System.ValueType") && !(a->num == 0 && !strcmp(td_nombre(a, row), "Enum"))) { m->vt = 1; m->k = E_VT; }
    else if (!strcmp(b, "System.Enum")) { m->vt = m->en = 1; m->k = E_VT; const u8 *p; for (u32 i = td_fld(a, row); i < td_fld(a, row + 1); i++) if (!(f_fl(a, i) & 0x10)) { p = blob(a, f_sig(a, i), NULL) + 1; m->el = prim[*p]; } }
    else if (!strcmp(b, "System.MulticastDelegate")) m->deleg = 1;
}
Tipo *tipo_def(Asm *a, u32 row) {
    if (a->def[row]) return a->def[row];
    Tipo m = {.a = a, .row = row}; clase_de(a, row, &m); if (m.en) { Tipo *u = m.el; m.size = u->size; m.al = u->al; } Tipo *v[32]; m.nargs = gen_de(a, row, 0); m.args = v; for (int i = 0; i < m.nargs; i++) v[i] = tipo_de(E_VAR, NULL, i);
    return a->def[row] = unico(&m);
}
Tipo *tipo_inst(Tipo *d, Tipo **args, int n) { if (!n || !d->nargs) return d; Tipo m = {.a = d->a, .row = d->row, .k = d->k, .itf = d->itf, .vt = d->vt, .en = d->en, .el = d->el, .deleg = d->deleg, .bfi = d->bfi, .size = d->en ? d->size : 0, .al = d->en ? d->al : 0, .extra = d->a ? NULL : d->extra, .nargs = n, .args = args}; return unico(&m); }
static Tipo *falta_tipo(const char *n) { static struct F { struct F *s; char n[]; } *l; struct F *f = l; while (f && strcmp(f->n, n)) f = f->s; if (!f) { f = pedir(sizeof *f + strlen(n) + 1); strcpy(f->n, n); f->s = l; l = f; } Tipo m = {.k = E_CLASS, .extra = f->n}; return unico(&m); }
static Tipo *tdr(Asm *a, u32 tk, Ctx *c) {
    u32 i = tk >> 2; if ((tk & 3) == 0) return tipo_def(a, i);
    if ((tk & 3) == 1) { u32 r = a->ref[i]; if (r) return tipo_def(asms[r >> 24], r & 0xffffff); char b[1024]; if (!ref_nombre(a, i, b)) return falta_tipo(b); u32 x, y; hallar(b, &x, &y); a->ref[i] = x << 24 | y; return tipo_def(asms[x], y); }
    const u8 *p = blob(a, g_(fila(a, TSpec, i), a->hb), NULL); return leer_tipo(a, &p, c);
}
Tipo *leer_tipo(Asm *a, const u8 **p, Ctx *c) {
    for (;;) {
        u32 e = cu(p);
        switch (e) {
        case E_PTR: case E_REF: case E_SZ: return tipo_de(e, leer_tipo(a, p, c), 0);
        case E_VT: case E_CLASS: return tdr(a, cu(p), c);
        case E_VAR: { u32 i = cu(p); return c && i < c->nt ? c->t[i] : tipo_de(E_VAR, NULL, i); }
        case E_MVAR: { u32 i = cu(p); return c && i < c->nm ? c->m[i] : tipo_de(E_MVAR, NULL, i); }
        case E_ARR: { Tipo *el = leer_tipo(a, p, c); int r = cu(p); u32 n = cu(p); while (n--) cu(p); n = cu(p); while (n--) cu(p); return tipo_de(E_ARR, el, r); }
        case E_GI: { (*p)++; Tipo *d = tdr(a, cu(p), c); int n = cu(p); Tipo *v[32]; for (int i = 0; i < n; i++) v[i] = leer_tipo(a, p, c); if (!d->a) d->nargs = n; return tipo_inst(d, v, n); }
        case E_FN: { u32 cc = cu(p); if (cc & 16) cu(p); u32 n = cu(p); leer_tipo(a, p, c); while (n--) leer_tipo(a, p, c); return tipo_de(E_FN, NULL, 0); }
        case 0x1f: case 0x20: cu(p); continue; case 0x41: case 0x45: continue;
        default: if (e < 32 && prim[e]) return prim[e]; morir("%s: tipo %x en una firma", a->nombre, (unsigned)e);
        }
    }
}
Tipo *cerrar(Tipo *t, Ctx *c) {
    if (!t || !t->abierto) return t; Tipo *v[32];
    if (t->k == E_VAR) return t->rank < c->nt ? c->t[t->rank] : t; if (t->k == E_MVAR) return t->rank < c->nm ? c->m[t->rank] : t;
    if (t->nargs) { for (int i = 0; i < t->nargs; i++) v[i] = cerrar(t->args[i], c); return tipo_inst(t, v, t->nargs); }
    return tipo_de(t->k, cerrar(t->el, c), t->rank);
}
Tipo *tok_tipo(Asm *a, u32 tok, Ctx *c) { u32 i = tok & 0xffffff; switch (tok >> 24) { case 2: return tdr(a, i << 2, c); case 1: return tdr(a, i << 2 | 1, c); case 0x1b: return tdr(a, i << 2 | 2, c); } morir("token de tipo %x", (unsigned)tok); }
Ctx ctx_t(Tipo *t) { Ctx c = {t->args, NULL, t->nargs, 0}; return c; }
Ctx ctx_m(Metodo *m) { Ctx c = {m->t->args, m->ma, m->t->nargs, m->nma}; return c; }
char *nombre_tipo(Tipo *t, char *o) {
    char *s = o; *o = 0;
    if (t->el && !t->en) { nombre_tipo(t->el, o); o += strlen(o); strcpy(o, t->k == E_SZ ? "[]" : t->k == E_ARR ? "[,]" : t->k == E_REF ? "&" : "*"); return s; }
    if (t->k == E_VAR || t->k == E_MVAR) { sprintf(o, "%s%d", t->k == E_VAR ? "!" : "!!", t->rank); return s; }
    if (!t->a) strcpy(o, t->extra ? (char *)t->extra : "?"); else if (t->row) nombre_def(t->a, t->row, o); else strcpy(o, t->k < 32 && pnom[t->k] ? pnom[t->k] : "?");
    if (t->nargs) { o += strlen(o); *o++ = '['; for (int i = 0; i < t->nargs; i++) { if (i) *o++ = ','; nombre_tipo(t->args[i], o); o += strlen(o); if (o - s > 600) break; } strcpy(o, "]"); }
    return s;
}
char *nombre_met(Metodo *m, char *o) { char *s = o; nombre_tipo(m->t, o); o += strlen(o); o += sprintf(o, "::%s", m->row ? m_nombre(m->a, m->row) : "?"); if (m->nma) { *o++ = '<'; for (int i = 0; i < m->nma; i++) { if (i) *o++ = ','; nombre_tipo(m->ma[i], o); o += strlen(o); } strcpy(o, ">"); } if (m->var) sprintf(o + strlen(o), " {%d}", m->var); return s; }
/* ---- disposicion ---- */
static void sumar_ifc(Tipo **v, int *n, Tipo *i) { for (int k = 0; k < *n; k++) if (v[k] == i) return; if (*n >= 250) morir("demasiadas interfaces"); v[(*n)++] = i; disponer(i); for (int k = 0; k < i->nifs; k++) sumar_ifc(v, n, i->ifs[k]); }
Tipo *tipo_campo(Tipo *t, u32 i) { const u8 *p = blob(t->a, f_sig(t->a, i), NULL) + 1; Ctx c = ctx_t(t); return leer_tipo(t->a, &p, &c); }
static void refs_de(Tipo *t, u32 at, u16 *v, int *n) { if (es_ref(t)) { if (*n < 4096) v[(*n)++] = at; } else if (t->k == E_VT && !t->en) { disponer(t); for (int i = 0; i < t->nrefs; i++) if (*n < 4096) v[(*n)++] = at + t->refs[i]; } }
void disponer(Tipo *t) {
    if (t->lay) return; t->lay = 1; if (t->abierto && t->k != E_CLASS && t->k != E_VT) return;
    Ctx c = ctx_t(t); int n = 0; Tipo *v[256]; Asm *a = t->a;
    if (t->k == E_SZ || t->k == E_ARR) {
        t->base = por_nombre("System.Array"); disponer(t->base); t->size = 24; for (int i = 0; i < t->base->nifs; i++) sumar_ifc(v, &n, t->base->ifs[i]);
        if (t->k == E_SZ && t->el->k != E_PTR && t->el->k != E_FN) { t->ar = tipo_inst(por_nombre("System.Arreglo`1"), &t->el, 1); disponer(t->ar); for (int i = 0; i < t->ar->nifs; i++) sumar_ifc(v, &n, t->ar->ifs[i]); }
        t->ifs = pedir(n * sizeof *v); memcpy(t->ifs, v, n * sizeof *v); t->nifs = n; return;
    }
    if (!a || !t->row) return;
    u32 x = td_ext(a, t->row), off = 0; if (x) { Tipo *b = t->base = tdr(a, x, &c); disponer(b); for (int i = 0; i < b->nifs; i++) sumar_ifc(v, &n, b->ifs[i]); if (!t->vt) off = b->size; }
    if (!t->vt && !t->itf && off < 8) off = 8;
    for (u32 r = fila_de(a, TIfc, 0, ix(a, TDef), t->row); r && r <= a->rows[TIfc] && g_(fila(a, TIfc, r), ix(a, TDef)) == t->row; r++) sumar_ifc(v, &n, tdr(a, g_(fila(a, TIfc, r) + ix(a, TDef), a->cTDR), &c));
    t->ifs = pedir(n * sizeof *v); memcpy(t->ifs, v, n * sizeof *v); t->nifs = n;
    t->fld0 = td_fld(a, t->row); t->nfld = td_fld(a, t->row + 1) - t->fld0; t->off = pedir((t->nfld + 1) * 4); u32 fl = td_flags(a, t->row);
    if (t->en) { for (u32 i = 0; i < t->nfld; i++) t->off[i] = 0; return; }
    if (es_prim(t) || t->k == E_STR) return;
    int orden = fl >> 3 & 3; u32 fijo = 0, pack = 8, al = 1; u16 rf[4096]; int nr = 0; u32 r = fila_de(a, TLay, 6, ix(a, TDef), t->row); if (r) { pack = L16(fila(a, TLay, r)); if (!pack) pack = 8; fijo = L32(fila(a, TLay, r) + 2); }
    if (!t->vt && x) { for (int i = 0; i < t->base->nrefs; i++) rf[nr++] = t->base->refs[i]; al = 4; }
    Tipo **ft = malloc((t->nfld + 1) * sizeof *ft); for (u32 i = 0; i < t->nfld; i++) { ft[i] = tipo_campo(t, t->fld0 + i); if (f_fl(a, t->fld0 + i) & 0x10) { if (ft[i]->abierto) continue; } else if (ft[i]->k == E_VT) disponer(ft[i]); }
    /* Las clases del programa aprovechan lo que sobra al final de la clase base: primero lo que entra sin dejar hueco. Los campos que Cambios.dll da por sobrantes no ocupan lugar. */
    u32 ini = off, fin = off; bool justo = orden == 0 && !t->vt && con_cambios(a), sobra = false; int *otro = calloc(t->nfld + 1, sizeof *otro);
    if (!t->vt && con_cambios(a)) for (u32 i = 0; i < t->nfld; i++) if (!(f_fl(a, t->fld0 + i) & 0x10) && (otro[i] = campo_sin(t, i))) { sobra = true; t->off[i] = SIN_LUGAR; }
    if (justo) {
        bool *ya = calloc(t->nfld + 1, 1);
        for (;;) {
            int mejor = -1; u32 ml = 0; bool mj = false;
            for (u32 i = 0; i < t->nfld; i++) {
                if (ya[i] || otro[i] || f_fl(a, t->fld0 + i) & 0x10) continue; u32 l = es_prim(ft[i]) || ft[i]->k == E_VT ? ft[i]->al : 4; if (!l) l = 1; if (l > pack) l = pack; bool j = off % l == 0;
                if (mejor < 0 || j > mj || j == mj && l > ml) mejor = i, ml = l, mj = j;
            }
            if (mejor < 0) break; ya[mejor] = true; u32 s = es_prim(ft[mejor]) || ft[mejor]->k == E_VT ? ft[mejor]->size : 4; if (!s) s = 1; off = ALIN(off, ml);
            t->off[mejor] = off; if (ml > al) al = ml; refs_de(ft[mejor], off, rf, &nr); off += s; fin = off;
        }
        free(ya);
    }
    for (int pasada = 8; pasada; pasada >>= 1) {
        for (u32 i = 0; i < t->nfld; i++) {
            if (f_fl(a, t->fld0 + i) & 0x10) continue; u32 s = ft[i]->size, l = ft[i]->al; if (!es_prim(ft[i]) && ft[i]->k != E_VT) s = l = 4; if (!s) s = 1; if (!l) l = 1; if (l > pack) l = pack;
            if (orden == 0 && !t->vt && l != (u32)pasada || justo || otro[i]) continue;
            if (orden == 2) { u32 q = fila_de(a, TFLay, 4, ix(a, TFld), t->fld0 + i); off = ini + (q ? L32(fila(a, TFLay, q)) : 0); } else off = ALIN(off, l);
            t->off[i] = off; if (l > al) al = l; refs_de(ft[i], off, rf, &nr); off += s; if (off > fin) fin = off;
        }
        if (!(orden == 0 && !t->vt)) break;
    }
    if (fijo && fin < ini + fijo) fin = ini + fijo; if (t->vt) { fin = ALIN(fin, al); if (!fin) fin = 1; }
    t->size = fin; t->al = al; t->nrefs = nr; t->refs = pedir(nr * 2 + 2); memcpy(t->refs, rf, nr * 2);
    if (sobra) for (u32 i = 0; i < t->nfld; i++) if (otro[i] > 0) t->off[i] = t->off[otro[i] - 1];
    free(otro); free(ft);
}
/* ---- metodos ---- */
static Metodo **mmesa; static u32 nmets;
Metodo *metodo(Asm *a, u32 row, Tipo *t, Tipo **ma, int nma, int var) {
    u32 h = ((a->num << 24 | row) * 16777619u ^ t->id * 2654435761u) + var; for (int i = 0; i < nma; i++) h = (h ^ ma[i]->id) * 16777619u; h ^= h >> 16;
    if (!mmesa) mmesa = pedir(65536 * sizeof *mmesa);
    for (Metodo *m = mmesa[h & 65535]; m; m = m->sig) if (m->row == row && m->t == t && m->a == a && m->var == var && m->nma == nma && !memcmp(m->ma, ma, nma * sizeof *ma)) return m;
    Metodo *m = pedir(sizeof *m); m->a = a; m->row = row; m->t = t; m->nma = nma; m->var = var; m->id = ++nmets; m->fl = row ? m_fl(a, row) : 0; m->slot = 0xffff; if (nma) { m->ma = pedir(nma * sizeof *ma); memcpy(m->ma, ma, nma * sizeof *ma); }
    m->sig = mmesa[h & 65535]; mmesa[h & 65535] = m; return m;
}
void leer_sig(Asm *a, const u8 *p, Ctx *c, Sig *s) { u32 cc = cu(&p); s->ngen = cc & 16 ? cu(&p) : 0; s->th = (cc & 0x20) && !(cc & 0x40); s->n = cu(&p); if (s->n > 64) morir("demasiados parametros"); s->ret = leer_tipo(a, &p, c); for (int i = 0; i < s->n; i++) s->par[i] = leer_tipo(a, &p, c); }
void sig_met(Metodo *m, Sig *s) { Ctx c = ctx_m(m); leer_sig(m->a, blob(m->a, m_sig(m->a, m->row), NULL), &c, s); }
static bool flojo;      /* true: vale aunque devuelva otra clase */
static bool igual_sig(const Sig *x, const Sig *y) { if (x->n != y->n || x->th != y->th || x->ngen != y->ngen || x->ret != y->ret && !(flojo && es_ref(x->ret) && es_ref(y->ret))) return false; for (int i = 0; i < x->n; i++) if (x->par[i] != y->par[i]) return false; return true; }
Metodo *buscar_met(Tipo *t, const char *n, Asm *sa, const u8 *sig, Ctx *sc, bool bases) {
    Sig q, s; bool primero = true;
    for (Tipo *u = t; u; u = u->base) {
        disponer(u); if (!u->a || !u->row) { if (!bases) break; continue; }
        Ctx c = ctx_t(u); Ctx *cc = primero ? NULL : &c; bool leida = false;
        for (u32 i = td_met(u->a, u->row), e = td_met(u->a, u->row + 1); i < e; i++) if (!strcmp(m_nombre(u->a, i), n)) {
            if (!leida) { leer_sig(sa, sig, primero ? NULL : sc, &q); leida = true; }
            leer_sig(u->a, blob(u->a, m_sig(u->a, i), NULL), cc, &s); if (igual_sig(&q, &s)) return metodo(u->a, i, u, NULL, 0, 0);
        }
        primero = false; if (!bases) break;
    }
    return NULL;
}
Metodo *met_nombre(Tipo *t, const char *n, int npar) { for (; t; t = t->base) { disponer(t); if (t->a && t->row) for (u32 i = td_met(t->a, t->row), e = td_met(t->a, t->row + 1); i < e; i++) if (!strcmp(m_nombre(t->a, i), n)) { const u8 *p = blob(t->a, m_sig(t->a, i), NULL); if (cu(&p) & 16) cu(&p); if (npar < 0 || (int)cu(&p) == npar) return metodo(t->a, i, t, NULL, 0, 0); } } return NULL; }
static Metodo *mdr(Asm *a, u32 v, Ctx *c) { return tok_met(a, (v & 1 ? 0x0a000000 : 0x06000000) | v >> 1, c, NULL); }
static bool misma_firma(Metodo *x, Metodo *y) { Sig p, q; sig_met(x, &p); sig_met(y, &q); return igual_sig(&p, &q); }
void tabla_virtual(Tipo *t) {
    if (t->vtl) return; t->vtl = 1; disponer(t); int n = 0; Metodo *v[1024]; if (t->k == E_SZ || t->k == E_ARR) { tabla_virtual(t->base); t->vt_ = t->base->vt_; t->nvt = t->base->nvt; return; }
    if (t->base && !t->itf) { tabla_virtual(t->base); n = t->base->nvt; memcpy(v, t->base->vt_, n * sizeof *v); }
    if (!t->a || !t->row) return; Asm *a = t->a; Ctx c = ctx_t(t); int nb = n;
    for (u32 i = td_met(a, t->row), e = td_met(a, t->row + 1); i < e; i++) {
        u32 f = m_fl(a, i); if (!(f & MF_VIRTUAL)) continue; Metodo *m = metodo(a, i, t, NULL, 0, 0); int s = -1;
        if (!(f & MF_NEWSLOT)) for (int k = nb - 1; k >= 0 && s < 0; k--) if (!strcmp(m_nombre(v[k]->a, v[k]->row), m_nombre(a, i)) && misma_firma(v[k], m)) s = k;
        if (s < 0) { if (n >= 1024) morir("demasiados metodos virtuales"); s = n++; } v[s] = m; m->slot = s;
    }
    int w = ix(a, TDef);
    if (!t->itf) for (u32 r = fila_de(a, TImp, 0, w, t->row); r && r <= a->rows[TImp] && g_(fila(a, TImp, r), w) == t->row; r++) {
        Metodo *d = mdr(a, g_(fila(a, TImp, r) + w + a->cMDR, a->cMDR), &c); if (!d || d->t->itf) continue; tabla_virtual(d->t); Metodo *b = mdr(a, g_(fila(a, TImp, r) + w, a->cMDR), &c); if (b && d->slot < n) v[d->slot] = b;
    }
    t->vt_ = pedir(n * sizeof *v); memcpy(t->vt_, v, n * sizeof *v); t->nvt = n;
}
static Metodo *con_args(Metodo *m, Metodo *de) { return de->nma ? metodo(m->a, m->row, m->t, de->ma, de->nma, 0) : m; }
Metodo *impl_virtual(Tipo *t, Metodo *m) { Metodo *b = m->nma ? metodo(m->a, m->row, m->t, NULL, 0, 0) : m; tabla_virtual(m->t); if (m->t->itf) return impl_ifc(t, m); tabla_virtual(t); if (b->slot >= t->nvt) return NULL; return con_args(t->vt_[b->slot], m); }
static bool variante(Tipo *de, Tipo *a);
static int var_de(Tipo *t, int i) { u32 r = fila_de(t->a, TGPar, 4, t->a->cTM, t->row << 1); return r ? L16(fila(t->a, TGPar, r + i) + 2) & 3 : 0; }
static bool variante(Tipo *de, Tipo *a) {      /* interfaz (o delegado) `de` sirve como `a` */
    if (de == a) return true; if (!de->a || de->a != a->a || de->row != a->row || de->nargs != a->nargs) return false;
    for (int i = 0; i < de->nargs; i++) { Tipo *x = de->args[i], *y = a->args[i]; if (x == y) continue; int v = var_de(de, i); if (!v || !es_ref(x) || !es_ref(y)) return false; if (v == 1 ? !es_sub(x, y) : !es_sub(y, x)) return false; }
    return true;
}
bool es_sub(Tipo *t, Tipo *de) {
    if (t == de || de->k == E_OBJ) return true; disponer(t);
    if (de->itf) { if (variante(t, de)) return true; for (int i = 0; i < t->nifs; i++) if (variante(t->ifs[i], de)) return true;
        if (t->k == E_SZ && de->nargs == 1 && es_ref(t->el) && es_ref(de->args[0]) && es_sub(t->el, de->args[0])) { Tipo *q = tipo_de(E_SZ, de->args[0], 0); if (q != t) { disponer(q); for (int i = 0; i < q->nifs; i++) if (q->ifs[i] == de) return true; } }
        return false; }
    if ((t->k == E_SZ || t->k == E_ARR) && de->k == t->k && t->rank == de->rank) return es_ref(t->el) && es_ref(de->el) ? es_sub(t->el, de->el) : bajo(t->el)->size == bajo(de->el)->size && es_prim(bajo(t->el)) && es_prim(bajo(de->el)) && bajo(t->el)->k < E_R4 && bajo(de->el)->k < E_R4 && (bajo(t->el)->k | 1) == (bajo(de->el)->k | 1);
    if (t->deleg && de->deleg) return variante(t, de);
    for (Tipo *u = t->base; u; u = u->base) { disponer(u); if (u == de) return true; } return false;
}
Metodo *impl_ifc(Tipo *t, Metodo *im) {
    Tipo *it = im->t; disponer(t); Tipo *en = t->k == E_ARR ? t->base : t; if (t->k == E_SZ && t->ar) { Tipo *x = t->ar; bool si = false; for (int i = 0; i < x->nifs; i++) si |= variante(x->ifs[i], it); if (!si && it->nargs == 1 && es_ref(t->el)) { x = tipo_inst(t->ar, it->args, 1); disponer(x); } en = si || x != t->ar ? x : t->base; }
    /* la clase mas derivada que nombra la interfaz */
    Tipo *ex = NULL, *c0 = NULL; for (int pas = 0; pas < 2 && !ex; pas++) for (int i = 0; i < en->nifs; i++) if (pas ? variante(en->ifs[i], it) : en->ifs[i] == it) { ex = en->ifs[i]; break; }
    if (!ex) return NULL;
    for (Tipo *c = en; c && !c0; c = c->base) { if (!c->a || !c->row) break; Ctx cx_ = ctx_t(c); int w = ix(c->a, TDef); for (u32 r = fila_de(c->a, TIfc, 0, w, c->row); r && r <= c->a->rows[TIfc] && g_(fila(c->a, TIfc, r), w) == c->row; r++) { Tipo *q = tdr(c->a, g_(fila(c->a, TIfc, r) + w, c->a->cTDR), &cx_); disponer(q); if (q == ex) c0 = c; for (int i = 0; i < q->nifs; i++) if (q->ifs[i] == ex) c0 = c; } }
    if (!c0) c0 = en; Metodo *d = metodo(im->a, im->row, ex, NULL, 0, 0); const char *n = m_nombre(im->a, im->row); Metodo *r = NULL;
    for (Tipo *c = c0; c && !r; c = c->base) {
        if (!c->a || !c->row) break; Asm *a = c->a; Ctx cc = ctx_t(c); int w = ix(a, TDef);
        for (u32 q = fila_de(a, TImp, 0, w, c->row); q && q <= a->rows[TImp] && g_(fila(a, TImp, q), w) == c->row && !r; q++) { u32 dv = g_(fila(a, TImp, q) + w + a->cMDR, a->cMDR); if (mdr(a, dv, &cc) == d) r = mdr(a, g_(fila(a, TImp, q) + w, a->cMDR), &cc); }
        for (u32 i = td_met(a, c->row), e = td_met(a, c->row + 1); i < e && !r; i++) if ((m_fl(a, i) & 0x47) == 0x46 && !strcmp(m_nombre(a, i), n)) { Metodo *m = metodo(a, i, c, NULL, 0, 0); if (misma_firma(m, d)) r = m; }
    }
    if (!r) { if (m_rva(im->a, im->row)) return metodo(im->a, im->row, ex, im->ma, im->nma, 0); return NULL; }
    if (r->fl & MF_VIRTUAL && !r->t->itf && en == t) { tabla_virtual(r->t); if (r->slot != 0xffff) { tabla_virtual(t); r = t->vt_[r->slot]; } }
    return con_args(r, im);
}
/* ---- tokens ---- */
/* Metodos de .NET que la biblioteca propia tiene como estaticos en otra clase. */
static const struct { const char *t, *f; } fachadas[] = { {"System.String", "Dolphin.Text.StringOps"}, {"System.Array", "Dolphin.Collections.ArrayOps"}, {"System.Char", "Dolphin.Text.CharOps"}, {"System.BitConverter", "Dolphin.Runtime.ByteOps"}, {"System.Runtime.CompilerServices.RuntimeHelpers", "Dolphin.Runtime.HelperOps"}, {"System.Enum", "Dolphin.Runtime.EnumOps"}, {"System.Activator", "Dolphin.Runtime.ActivatorOps"}, {"System.IntPtr", "Dolphin.Runtime.IntPtrOps"}, {"System.UIntPtr", "Dolphin.Runtime.IntPtrOps"}, {"System.Object", "Dolphin.Runtime.Type"}, {"System.Exception", "Dolphin.Runtime.ExceptionOps"}, {"System.Nullable", "Dolphin.Collections.Nullable"}, {"System.Delegate", "Dolphin.Runtime.DelegateOps"}, {"System.MulticastDelegate", "Dolphin.Runtime.DelegateOps"}, {"System.Threading.Tasks.Task", "Dolphin.Timing.Time"} };
static Metodo *en_fachada(Tipo *f, const char *n, const Sig *q, Tipo *este) {
    if (!f) return NULL; disponer(f); Sig s;
    for (u32 i = td_met(f->a, f->row), e = td_met(f->a, f->row + 1); i < e; i++) if (!strcmp(m_nombre(f->a, i), n)) {
        leer_sig(f->a, blob(f->a, m_sig(f->a, i), NULL), NULL, &s); int d = q->th ? 1 : 0; if (s.th || s.n != q->n + d || s.ngen != q->ngen || s.ret != q->ret && bajo(s.ret) != bajo(q->ret)) continue;
        if (d && s.par[0] != este && !(s.par[0]->k == E_REF && s.par[0]->el == este) && s.par[0]->k != E_OBJ) continue;
        bool ok = true; for (int k = 0; k < q->n; k++) if (s.par[k + d] != q->par[k]) ok = false; if (ok) return metodo(f->a, i, f, NULL, 0, 0);
    }
    return NULL;
}
static Metodo *otra_clase(Tipo *t, const char *n, const Sig *q) {
    char b[1024], c[1100]; if (!t->a || t->nargs && strcmp(n, "GetType")) return NULL; nombre_tipo(t, b); Metodo *m = NULL; const char *n2 = n;
    if (!strcmp(n, "GenerateDynamicMethodsForStatics") && !strcmp(b, "StardewValley.LocalMultiplayer")) return met_nombre(por_nombre("Dolphin.Runtime.StaticSwitch"), "Generate", 0);      /* arma codigo mientras corre: aca hay una version fija */
    if (!strcmp(b, "System.String")) n2 = q->th && !strcmp(n, "Equals") ? "InstanceEquals" : q->th && !strcmp(n, "ToString") ? "Identity" : n;
    if (!strcmp(n, "GetType") && q->th && !q->n) return en_fachada(por_nombre("Dolphin.Runtime.Type"), "Of", q, prim[E_OBJ]);
    if (!strcmp(n, "GetTypeInfo") && !strcmp(b, "System.Reflection.IntrospectionExtensions")) return met_nombre(por_nombre("Dolphin.Runtime.Type"), "Same", 1);
    if (!strcmp(n, "Delay") && !strcmp(b, "Dolphin.Threading.Tasks.Task")) return en_fachada(por_nombre("Dolphin.Timing.Time"), "DelayAsync", q, t);
    if (!strcmp(n, "GetTypeFromHandle")) return met_nombre(por_nombre("Dolphin.Runtime.Type"), "FromHandle", 1);
    if (!strcmp(b, "Dolphin.Text.StringBuilder") && (!strcmp(n, "get_Chars") || !strcmp(n, "set_Chars"))) return met_nombre(t, *n == 'g' ? "get_Item" : "set_Item", -1);
    for (u32 i = 0; i < sizeof fachadas / sizeof *fachadas && !m; i++) if (!strcmp(fachadas[i].t, b)) m = en_fachada(por_nombre(fachadas[i].f), n2, q, t);
    if (!m && !strncmp(b, "System.", 7)) { sprintf(c, "%s%s", b + 7, n); m = en_fachada(por_nombre("Dolphin.Runtime.MiscOps"), c, q, t);
        if (!m && !strcmp(n, "GetHashCode")) { sprintf(c, "Hash%s", b + 7); m = en_fachada(por_nombre("Dolphin.Runtime.PrimitiveOps"), c, q, t); }
        if (!m) m = en_fachada(por_nombre("Dolphin.Runtime.PrimitiveOps"), n, q, t); if (!m) { sprintf(c, "Dolphin.Numerics.%s", b + 7); m = en_fachada(por_nombre(c), n, q, t); } }
    return m;
}
Metodo *tok_met(Asm *a, u32 tok, Ctx *c, char *falta) {
    u32 i = tok & 0xffffff; if (falta) *falta = 0;
    switch (tok >> 24) {
    case 6: { u32 d = dueno(a, i, td_met); Tipo *t = tipo_def(a, d); if (a->num > 2 && !strcmp(m_nombre(a, i), "GenerateDynamicMethodsForStatics")) { Sig q = {.ret = prim[E_VOID]}; Metodo *f = otra_clase(t, m_nombre(a, i), &q); if (f) return f; } if (t->nargs && c) t = tipo_inst(t, c->t, t->nargs); return metodo(a, i, t, NULL, 0, 0); }
    case 0x2b: {
        const u8 *r = fila(a, TMSpec, i); u32 v = g_(r, a->cMDR); Metodo *m = tok_met(a, (v & 1 ? 0x0a000000 : 0x06000000) | v >> 1, c, falta); if (!m) return NULL;
        const u8 *p = blob(a, g_(r + a->cMDR, a->hb), NULL); p++; int n = cu(&p); Tipo *w[32]; for (int k = 0; k < n; k++) w[k] = leer_tipo(a, &p, c); return metodo(m->a, m->row, m->t, w, n, 0);
    }
    case 0x0a: {
        const u8 *r = fila(a, TMem, i); u32 pr = g_(r, a->cMRP); const char *n = txt(a, g_(r + a->cMRP, a->hs)); const u8 *s = blob(a, g_(r + a->cMRP + a->hs, a->hb), NULL);
        if ((pr & 7) == 3) return tok_met(a, 0x06000000 | pr >> 3, c, falta);
        Tipo *t = tdr(a, (pr >> 3) << 2 | ((pr & 7) == 4 ? 2 : pr & 7), c); Tipo *orig = t;
        if (t->k == E_ARR) { if (falta) sprintf(falta, "#%s", n); return NULL; } if (t->k == E_SZ) { disponer(t); t = t->base; }
        u32 q = a->mref[i]; if (q && t->a) return metodo(asms[q >> 24], q & 0xffffff, t, NULL, 0, 0);
        Ctx pc = ctx_t(t); Metodo *m = t->a && t->row ? buscar_met(t, n, a, s, &pc, strcmp(n, ".ctor")) : NULL;
        if (m && m->t == t) a->mref[i] = m->a->num << 24 | m->row;
        if (!m && t->a) { Sig k; leer_sig(a, s, &pc, &k); m = otra_clase(t, n, &k); if (!m && t->itf) for (int z = 0; z < t->nifs && !m; z++) m = buscar_met(t->ifs[z], n, a, s, &pc, false); if (!m && t->a->num <= 2 && t->row) { flojo = true; m = buscar_met(t, n, a, s, &pc, false); flojo = false; } }
        if (!m && falta) { nombre_tipo(orig, falta); strcat(falta, "::"); strcat(falta, n); Sig k; leer_sig(a, s, &pc, &k); strcat(falta, "("); for (int z = 0; z < k.n; z++) { if (z) strcat(falta, ","); nombre_tipo(k.par[z], falta + strlen(falta)); if (strlen(falta) > 700) break; } strcat(falta, ")"); }
        return m;
    }
    }
    morir("token de metodo %x", (unsigned)tok);
}
bool tok_campo(Asm *a, u32 tok, Ctx *c, Tipo **t, u32 *fi, Tipo **ft, Asm **fa) {
    u32 i = tok & 0xffffff; if (tok >> 24 == 4) { Tipo *d = tipo_def(a, dueno(a, i, td_fld)); if (d->nargs) d = tipo_inst(d, c->t, d->nargs); disponer(d); *t = d; *fi = i; *ft = tipo_campo(d, i); *fa = a; return true; }
    const u8 *r = fila(a, TMem, i); u32 pr = g_(r, a->cMRP); const char *n = txt(a, g_(r + a->cMRP, a->hs)); Tipo *d = tdr(a, (pr >> 3) << 2 | ((pr & 7) == 4 ? 2 : pr & 7), c); if (d->k == E_STR || d->k == E_I) { Tipo *f = por_nombre(d->k == E_STR ? "Dolphin.Text.StringOps" : "Dolphin.Runtime.IntPtrOps"); if (f) d = f; }
    for (*t = d; d; d = d->base) { disponer(d); if (d->a && d->row) for (u32 k = 0; k < d->nfld; k++) if (!strcmp(f_nombre(d->a, d->fld0 + k), n)) { *t = d; *fi = d->fld0 + k; *ft = tipo_campo(d, *fi); *fa = d->a; return true; } }
    return false;
}
