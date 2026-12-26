/* Traduce un metodo de IL a PowerPC, de una pasada. */
#include "trad.h"
enum { N0, I, L, F, D, V };                       /* clases de dato en la pila */
enum { CASA, CTE, VAR };                          /* donde esta: su lugar, constante, variable sin copiar */
typedef struct { Tipo *ty; u8 t, loc; i32 v; } Ent;
typedef struct { Tipo *ty; u8 t, reg, dir, nac; u32 usos; i32 off; } Var;
typedef struct { u8 t, sz, sg; } Mem;
static Mem mem(Tipo *t) {
    t = bajo(t);
    switch (t->k) {
    case E_VOID: return (Mem){N0, 0, 0}; case E_BOOL: case E_U1: return (Mem){I, 1, 0}; case E_I1: return (Mem){I, 1, 1}; case E_CHAR: case E_U2: return (Mem){I, 2, 0}; case E_I2: return (Mem){I, 2, 1};
    case E_I4: case E_I: return (Mem){I, 4, 1}; case E_I8: return (Mem){L, 8, 1}; case E_U8: return (Mem){L, 8, 0}; case E_R4: return (Mem){F, 4, 0}; case E_R8: return (Mem){D, 8, 0}; case E_VT: disponer(t); return (Mem){V, 0, 0};
    default: return (Mem){I, 4, 0};
    }
}
#define TAM(t) (disponer(t), (t)->size)
/* ---- salida ---- */
enum { MAXC = 262144, NR = 6 };
static u32 *c, *cu_; static int nc; typedef struct { u32 at; Metodo *m; u32 dir; } Rel; static Rel *rel, *r2; static int nrel;
static int area, largos, minI, minF, maxsal, grande; static u32 fsz;
static void e(u32 w) { if (nc < MAXC - 64) c[nc++] = w; }
#define DF(op, t, a, i) e((u32)(op) << 26 | (u32)(t) << 21 | (a) << 16 | ((i) & 0xffff))
#define XF(s, a, b, x) e(31u << 26 | (u32)(s) << 21 | (a) << 16 | (b) << 11 | (x) << 1)
#define RLW(d, s, sh, mb, me) e(21u << 26 | (u32)(s) << 21 | (d) << 16 | ((sh) & 31) << 11 | (mb) << 6 | (me) << 1)
enum { TWI = 3, MULLI = 7, CMPLI = 10, CMPI = 11, ADDI = 14, ADDIS = 15, ORI = 24, ANDI = 28, LWZ = 32, LBZ = 34, STW = 36, STB = 38, LHZ = 40, LHA = 42, STH = 44, LMW = 46, STMW = 47, LFS = 48, LFD = 50, STFS = 52, STFD = 54 };
static void li(int r, i32 v) { if (v >= -32768 && v < 32768) DF(ADDI, r, 0, v); else { DF(ADDIS, r, 0, (u32)v >> 16); if (v & 0xffff) DF(ORI, r, r, v); } }
static void lia(int r, u32 v) { DF(ADDIS, r, 0, v >> 16); DF(ORI, r, r, v); }
static void lmem(int op, int r, u32 dir, int tmp) { DF(ADDIS, tmp, 0, (dir + 0x8000) >> 16); DF(op, r, tmp, dir); }
static void mr(int d, int s) { if (d != s) XF(s, d, s, 444); }
static void fmr(int d, int s) { if (d != s) e(63u << 26 | d << 21 | s << 11 | 72 << 1); }
static void frsp(int d, int s) { e(63u << 26 | d << 21 | s << 11 | 12 << 1); }
static void bl_m(Metodo *m) { pedir_met(m); rel[nrel++] = (Rel){nc, m, 0}; e(0x48000001); }
static void bl_c(void *f) { rel[nrel++] = (Rel){nc, NULL, (u32)(uintptr_t)f}; e(0x48000001); }
static void bctrl(void) { e(0x7D8903A6); e(0x4E800421); }
static void nulo(int r) { DF(TWI, 2, r, 1); }      /* tlt sin signo contra 1 */
static void cero(int r) { DF(TWI, 4, r, 0); }      /* division por cero */
/* ---- pila de evaluacion ---- */
static Ent sk[256]; static int sp; static Var var[1200]; static int nvar, narg; static u32 slot[256], sltam[256]; static u32 tmp;
static u32 lugar(u32 n) { fsz = ALIN(fsz, 8); u32 r = fsz; fsz += ALIN(n, 4); if (fsz > 32000) grande = 1; return r; }
static u32 so(int d, u32 n) { if (n < 8) n = 8; if (sltam[d] < n) { slot[d] = lugar(n); sltam[d] = n; } return slot[d]; }
static int R(int d) { int r = 31 - d; if (r < minI) minI = r; return r; } static int FR(int d) { int r = 31 - d; if (r < minF) minF = r; return r; }
static void fm(int op, int r, u32 off) { if (off > 32767) { grande = 1; off = 0; } DF(op, r, 1, off); }
static u32 tam_e(int d) { return sk[d].t == V ? TAM(sk[d].ty) : 8; }
static int gi(int d, int t) { Ent *x = sk + d; if (x->loc == CTE) { li(t, x->v); return t; } if (x->loc == VAR) { Var *v = var + x->v; if (v->reg) return v->reg; fm(LWZ, t, v->off); return t; } if (d < NR) return R(d); fm(LWZ, t, so(d, 8)); return t; }
static int gf(int d, int t) { Ent *x = sk + d; int dbl = x->t == D; if (x->loc == VAR) { Var *v = var + x->v; if (v->reg) return v->reg; fm(dbl ? LFD : LFS, t, v->off); return t; } if (d < NR) return FR(d); fm(dbl ? LFD : LFS, t, so(d, 8)); return t; }
static u32 gm(int d) { Ent *x = sk + d; return x->loc == VAR ? var[x->v].off : so(d, tam_e(d)); }
static int di(int d) { return d < NR ? R(d) : 12; } static int df(int d) { return d < NR ? FR(d) : 0; }
static void pi(int r) { int d = sp; sk[sp++] = (Ent){prim[E_I4], I, CASA, 0}; if (d >= NR) fm(STW, r, so(d, 8)); }
static void pf(int r, int t) { int d = sp; sk[sp++] = (Ent){prim[t == D ? E_R8 : E_R4], t, CASA, 0}; if (d >= NR) fm(t == D ? STFD : STFS, r, so(d, 8)); }
static void pl(void) { so(sp, 8); sk[sp++] = (Ent){prim[E_I8], L, CASA, 0}; }
static void pv(Tipo *t) { so(sp, TAM(t)); sk[sp++] = (Ent){t, V, CASA, 0}; }
/* copia n bytes; al: alineacion segura */
static void cpy(int rd, u32 od, int rs, u32 os, u32 n) {
    if (n <= 32) { u32 k = 0; for (; k + 4 <= n; k += 4) { DF(LWZ, 0, rs, os + k); DF(STW, 0, rd, od + k); } if (k + 2 <= n) { DF(LHZ, 0, rs, os + k); DF(STH, 0, rd, od + k); k += 2; } if (k < n) { DF(LBZ, 0, rs, os + k); DF(STB, 0, rd, od + k); } }
    else { DF(ADDI, 0, rs, os); if (rs == 3) { DF(ADDI, 4, 3, os); DF(ADDI, 3, rd, od); } else { DF(ADDI, 3, rd, od); if (rs == 0) mr(4, 0); else DF(ADDI, 4, rs == rd && 0 ? 0 : rs, os); } li(5, n); bl_c(memmove); }
}
static void casa(int d) {
    Ent *x = sk + d; if (x->loc == CASA) return;
    if (x->t == I) { int r = di(d), s = gi(d, r); mr(r, s); if (d >= NR) fm(STW, r, so(d, 8)); }
    else if (x->t == F || x->t == D) { int r = df(d), s = gf(d, r); fmr(r, s); if (d >= NR) fm(x->t == D ? STFD : STFS, r, so(d, 8)); }
    else { u32 o = gm(d); x->loc = CASA; cpy(1, so(d, tam_e(d)), 1, o, tam_e(d)); }
    x->loc = CASA;
}
static void bajar(void) { for (int i = 0; i < sp; i++) casa(i); }
static void cargar_mem(Tipo *ty, int b, u32 o) {
    Mem y = mem(ty); if (o > 32700) { grande = 1; o = 0; }
    if (y.t == I) { int r = di(sp); if (y.sz == 1) { DF(LBZ, r, b, o); if (y.sg) XF(r, r, 0, 954); } else DF(y.sz == 2 ? (y.sg ? LHA : LHZ) : LWZ, r, b, o); pi(r); }
    else if (y.t == F || y.t == D) { int r = df(sp); DF(y.t == D ? LFD : LFS, r, b, o); pf(r, y.t); }
    else if (y.t == L) { u32 s = so(sp, 8); cpy(1, s, b, o, 8); pl(); }
    else { u32 n = TAM(ty), s = so(sp, n); cpy(1, s, b, o, n); pv(ty); }
}
/* ---- avisos ----
   Mientras el recolector marca de a partes, tiene que enterarse de cada referencia que se pisa. Para que en el metodo no ocupe mas que un stw, se llama
   a un pedacito compartido por todos los que usan los mismos registros y desplazamiento: deja la direccion en r12 y el valor en r11 (o la direccion en
   r11 y el largo en r0, si se pisan varias) y sigue en el final comun. Ese final solo guarda y vuelve; rt_marcando le cambia la primera instruccion
   mientras se marca, asi que el resto del tiempo no hay nada que preguntar. */
typedef struct Aviso { struct Aviso *sig; u32 clave, n; Metodo *m; } Aviso; static Aviso *avisos[1024]; static Metodo *finales[2];
static Metodo *met_aviso(u32 clave, u32 n) {
    u32 h = (clave * 2654435761u ^ n * 40503u) >> 22; for (Aviso *a = avisos[h]; a; a = a->sig) if (a->clave == clave && a->n == n) return a->m;
    Aviso *a = pedir(sizeof *a); a->clave = clave; a->n = n; a->sig = avisos[h]; avisos[h] = a; Metodo *m = a->m = pedir(sizeof *m); m->a = asms[0]; m->row = 1; m->t = prim[E_OBJ]; m->var = M_TOPE; m->id = clave; m->ifc = n; return m;
}
Metodo *aviso_fin(int cual) { if (!finales[cual]) { finales[cual] = met_aviso(3u << 30 | cual, 0); pedir_met(finales[cual]); } return finales[cual]; }
static void avisar_una(int s, int b, u32 o) { bl_m(met_aviso(1u << 30 | s << 21 | b << 16 | o, 0)); }
static bool con_refs(Tipo *t) { if (es_ref(t)) return true; if (mem(t).t != V) return false; disponer(t); return t->nrefs; }
static void avisar_varias(int b, u32 o, u32 n) { if (n <= 32700) bl_m(met_aviso(2u << 30 | b << 16 | o, n)); else grande = 1; }
static void guardar_mem_(Tipo *ty, int b, u32 o, int d, bool avisa) {
    Mem y = mem(ty); if (o > 32700) { grande = 1; o = 0; } int t = sk[d].t;
    if (y.t == I) { int s = t == L ? (fm(LWZ, 11, gm(d) + 4), 11) : gi(d, 11); if (avisa && es_ref(ty)) avisar_una(s, b, o); else DF(y.sz == 1 ? STB : y.sz == 2 ? STH : STW, s, b, o); }
    else if (y.t == F || y.t == D) { int s = gf(d, 0); if (y.t == F && t == D) { frsp(0, s); s = 0; } DF(y.t == D ? STFD : STFS, s, b, o); }
    else { if (avisa && con_refs(ty)) avisar_varias(b, o, TAM(ty)); cpy(b, o, 1, gm(d), y.t == L ? 8 : TAM(ty)); }
}
static void guardar_mem(Tipo *ty, int b, u32 o, int d) { guardar_mem_(ty, b, o, d, b != 1); }
/* ---- metodo actual ---- */
static Metodo *yo; static Asm *A; static Ctx cx; static Sig msig; static u8 *il; static u32 ilcap, ilsz; static u32 *at; static u32 *stk; static u8 *atras; typedef struct { int at; u32 il; } Fx; static Fx *fx; static int nfx; static Ent *spool; static int nsp; enum { SPOOL = 16384 };
typedef struct { u8 k; u32 t0, t1, h0, h1, f; Tipo *ty; int sig, esth; u32 exc, ret; } Cl; static Cl cl[256]; static int ncl; static u32 eho; static Tipo *guardados[8]; static int ngu; static u32 retoff;
typedef struct { u32 tabla, il; } Sw; static Sw sws[4096]; static int nsw;
static int est_de(u32 i) { for (int k = 1; k <= ncl; k++) if (i >= cl[k].t0 && i < cl[k].t1) return k; return 0; }
static void poner_est(int s) { li(0, s); fm(STW, 0, eho + 12); }
static void anotar(u32 dst) {      /* deja dicho como llega la pila a dst */
    if (stk[dst]) { Ent *q = spool + stk[dst]; int n = q[-1].v; if (n != sp) return; for (int i = 0; i < sp; i++) if (q[i].t != sk[i].t && (q[i].t == F || q[i].t == D)) { int s = gf(i, 0), r = df(i); if (q[i].t == F) frsp(r, s); else fmr(r, s); sk[i].t = q[i].t; if (i >= NR) fm(q[i].t == D ? STFD : STFS, r, so(i, 8)); } return; }
    if (nsp + sp + 1 >= SPOOL) { grande = 1; return; } spool[nsp].v = sp; stk[dst] = ++nsp; for (int i = 0; i < sp; i++) spool[nsp++] = sk[i];
}
static void salto(u32 op, u32 dst) { anotar(dst); fx[nfx].at = nc; fx[nfx++].il = dst; if (nfx > 29990) grande = 1, nfx = 0; e(op); }
static void bc(int bo, int bi, u32 dst) { if (!largos) salto(16u << 26 | bo << 21 | bi << 16, dst); else { e(16u << 26 | (bo ^ 8) << 21 | bi << 16 | 8); salto(18u << 26, dst); } }
static void i2f(int s, int t, bool sg) { int r = df(sp); if (sg) e(27u << 26 | s << 21 | 0 << 16 | 0x8000); else mr(0, s); fm(STW, 0, tmp + 4); DF(ADDIS, 0, 0, 0x4330); fm(STW, 0, tmp); lmem(LFD, 13, (u32)(uintptr_t)(sg ? &k52 : &k52u), 12); fm(LFD, r, tmp); e((t == F ? 59u : 63u) << 26 | r << 21 | r << 16 | 13 << 11 | 20 << 1); pf(r, t); }
static void asegurar(Tipo *t, bool acceso) {
    if (!t->a || !t->row) return; Metodo *g = guarda(t); if (!g) return; if (t == yo->t && (!t->bfi || !strcmp(m_nombre(yo->a, yo->row), ".cctor"))) return; if (!acceso && t->bfi) return;
    for (int i = 0; i < ngu; i++) if (guardados[i] == t) return; if (ngu < 8) guardados[ngu++] = t; bl_m(g);
}
/* ---- llamadas ---- */
static void resultado(Tipo *t, int base) { Mem y = mem(t); if (y.t == I) { int r = di(sp); mr(r, 3); pi(r); } else if (y.t == F || y.t == D) { int r = df(sp); fmr(r, 1); pf(r, y.t); } else if (y.t == L) { u32 o = so(sp, 8); fm(STW, 3, o); fm(STW, 4, o + 4); pl(); } else if (y.t == V) pv(t); }
static void args(int base, int n, int r, Tipo **par) {      /* r: primer registro; par: tipos pedidos o NULL */
    int f = 1; u32 ov = 8;
    for (int i = 0; i < n; i++) {
        Ent *x = sk + base + i; int t = x->t; Mem y = par && par[i] ? mem(par[i]) : (Mem){t, 8, 0};
        if (y.t == I) { int q = r <= 10 ? r : 0, s = t == L ? (fm(LWZ, q, gm(base + i) + 4), q) : gi(base + i, q); if (r <= 10) { mr(r, s); r++; } else { DF(STW, s, 1, ov); ov += 4; } }
        else if (y.t == F || y.t == D) { int q = f <= 8 ? f : 0, s = gf(base + i, q); if (y.t == F && t == D) { frsp(q, s); s = q; } if (f <= 8) fmr(f++, s); else if (y.t == D) { ov = ALIN(ov, 8); DF(STFD, s, 1, ov); ov += 8; } else { DF(STFS, s, 1, ov); ov += 4; } }
        else if (y.t == L) { u32 o = gm(base + i); if (!(r & 1)) r++; if (r <= 9) { fm(LWZ, r, o); fm(LWZ, r + 1, o + 4); r += 2; } else { r = 11; ov = ALIN(ov, 8); fm(LWZ, 0, o); DF(STW, 0, 1, ov); fm(LWZ, 0, o + 4); DF(STW, 0, 1, ov + 4); ov += 8; } }
        else { u32 o = gm(base + i); if (r <= 10) { fm(ADDI, r, o); r++; } else { fm(ADDI, 0, o); DF(STW, 0, 1, ov); ov += 4; } }
    }
    if ((int)ov > maxsal) maxsal = ov;
}
static void falta(const char *que) { falta_aviso(que, yo); lia(3, dato_texto(que)); bl_c(rt_falta); }
static void nuevo(Tipo *t) { construir(t); lia(3, usar_desc(t)); bl_c(rt_nuevo); }
static void meter_caja(Tipo *t) {      /* el valor de arriba pasa a una caja */
    if (es_ref(t)) return; disponer(t);
    if (t->k == E_VT && t->nargs == 1 && t->row == por_nombre("System.Nullable`1")->row && t->a == asms[0]) {
        Tipo *x = t->args[0]; casa(sp - 1); u32 o = gm(sp - 1); int d = sp - 1; sp--; u32 oc = lugar(4); li(0, 0); fm(STW, 0, oc); fm(LBZ, 0, o + t->off[0]); DF(CMPI, 0, 0, 0); int j = nc; e(16u << 26 | 12 << 21 | 2 << 16);
        nuevo(x); fm(STW, 3, oc); cpy(3, 8, 1, o + t->off[1], TAM(x)); c[j] |= (nc - j) * 4; int r = di(d); fm(LWZ, r, oc); pi(r); return;
    }
    casa(sp - 1); nuevo(t); guardar_mem(t, 3, 8, sp - 1); if (mem(t).t == V && TAM(t) > 32) morir("caja grande sin volver a pedir"); sp--; int r = di(sp); mr(r, 3); pi(r);
}
static void caja(Tipo *t) {
    disponer(t); if (mem(t).t == V && t->size > 32 && !(t->nargs == 1 && t->a == asms[0] && t->row == por_nombre("System.Nullable`1")->row)) { casa(sp - 1); u32 o = gm(sp - 1), oc = lugar(4); nuevo(t); fm(STW, 3, oc); cpy(3, 8, 1, o, t->size); sp--; int r = di(sp); fm(LWZ, r, oc); pi(r); }
    else meter_caja(t);
}
/* Una caja que solo se compara con null ("clave == null" en un generico) nunca lo es: no hace falta crearla. */
static bool caja_mirada(const u8 *il, u32 i, u32 n) {
    if (i >= n) return false; u8 o = il[i]; if (o == 0x2c || o == 0x2d || o == 0x39 || o == 0x3a) return true;
    if (o != 0x14 || i + 2 >= n) return false; o = il[i + 1]; return o == 0x2e || o == 0x33 || o == 0x3b || o == 0x40 || o == 0xfe && (il[i + 2] == 1 || il[i + 2] == 3);
}
static bool interno(Metodo *m, Sig *s);
static void llamar(Metodo *m, int op, Tipo *restr) {
    Sig s; sig_met(m, &s); int n = s.n + s.th, base = sp - n; bool virt = op == 0x6f && (m->fl & MF_VIRTUAL); if (base < 0) morir("pila corta"); Tipo *par[66]; int k = 0;
    if (restr) {
        if (es_ref(restr)) { int r = gi(base, 11), d = di(base); DF(LWZ, d, r, 0); if (base >= NR) fm(STW, d, so(base, 8)); sk[base] = (Ent){prim[E_OBJ], I, CASA, 0}; }
        else { Metodo *q = m->fl & MF_VIRTUAL ? impl_virtual(restr, m) : m; if (q && q->t == restr) { m = q; virt = false; sig_met(m, &s); }
            else { int sp0 = sp; for (int i = base; i < sp; i++) casa(i); if (base >= NR) { fm(LWZ, 11, so(base, 8)); } Ent g = sk[base]; sp = base; (void)g; int r = base < NR ? R(base) : 11; cargar_mem(restr, r, 0); caja(restr); sp = sp0; virt = m->fl & MF_VIRTUAL; } }
    }
    if (interno(m, &s)) return;
    if (m->t->deleg && !strcmp(m_nombre(m->a, m->row), "Invoke")) {
        bool vr = mem(s.ret).t == V; Tipo *z[66]; z[0] = NULL; memcpy(z + 1, s.par, s.n * sizeof *z); int d = gi(base, 12); if (d != 12) mr(12, d); nulo(12); args(base, n, vr ? 4 : 3, z); DF(LWZ, vr ? 4 : 3, 12, 8); DF(LWZ, 12, 12, 12); if (vr) fm(ADDI, 3, so(base, TAM(s.ret))); bctrl(); sp = base; resultado(s.ret, base); return;
    }
    if (s.th) par[k++] = NULL; for (int i = 0; i < s.n; i++) par[k++] = s.par[i];
    bool vr = mem(s.ret).t == V; bool mon = false; int r = 3 + vr; char b[2048];
    if (es_nativo(m)) { nombre_met(m, b); (void)nativo(b, &mon); }
    if (mon) r++;
    if (!s.th && !virt) asegurar(m->t, false);
    args(base, n, r, par); if (mon) lia(3 + vr, (u32)(uintptr_t)rt_monton);
    if (vr) fm(ADDI, 3, so(base, TAM(s.ret)));
    if (op == 0x6f) nulo(r);
    if (virt && !m->t->itf && !m->nma && (tabla_virtual(m->t), m->fl & 0x20 || td_flags(m->t->a, m->t->row) & 0x100)) { Metodo *q = impl_virtual(m->t, m); if (q) { m = q; virt = false; } }
    if (virt) { pedir_virtual(m); if (m->t->itf || m->nma) { li(11, num_ifc(m) * 8); DF(LWZ, 12, r, 0); bl_c(rt_salto_ifc); } else { DF(LWZ, 12, r, 0); DF(LWZ, 12, 12, D_VT + 4 * m->slot); bctrl(); } }
    else bl_m(m);
    sp = base; resultado(s.ret, base);
}
static void valor_en(int d, Tipo *t) {      /* el lugar d tiene una direccion y se necesita el valor */
    int r = gi(d, 11), sp0 = sp; if (r != 11) mr(11, r); sp = d; cargar_mem(t, 11, 0); sp = sp0;
}
static void crear(Metodo *m) {
    Tipo *t = m->t; Sig s; sig_met(m, &s); int n = s.n, base = sp - n; Tipo *z[66];
    if (t->deleg) { nuevo(t); int q = gi(base, 0); DF(STW, q, 3, 8); q = gi(base + 1, 0); DF(STW, q, 3, 12); sp = base; int r = di(sp); mr(r, 3); pi(r); return; }
    if (t->k == E_STR) { Metodo *q = met_nombre(por_nombre("System.Interno"), "NuevoTexto", n); Sig w; for (Asm *a = asms[0]; q; ) { bool ok = false; Tipo *it = q->t; for (u32 i = td_met(a, it->row); i < td_met(a, it->row + 1); i++) if (!strcmp(m_nombre(a, i), "NuevoTexto")) { Metodo *y = metodo(a, i, it, NULL, 0, 0); sig_met(y, &w); if (w.n == n && !memcmp(w.par, s.par, n * sizeof *w.par)) { q = y; ok = true; } } if (!ok) q = NULL; break; } if (!q) { falta("String::.ctor"); sp = base; pi(di(sp)); return; } args(base, n, 3, s.par); bl_m(q); sp = base; int r = di(sp); mr(r, 3); pi(r); return; }
    asegurar(t, false);
    if (!t->vt) { for (int i = base; i < sp; i++) if (sk[i].loc == CASA) ; nuevo(t); u32 o = lugar(4); fm(STW, 3, o); args(base, n, 4, s.par); if (t->k == E_OBJ) ; else bl_m(m); sp = base; int r = di(sp); fm(LWZ, r, o); pi(r); return; }
    (void)z; u32 sz = TAM(t), o = lugar(sz); if (sz <= 32) { li(0, 0); for (u32 k = 0; k < sz; k += 4) fm(STW, 0, o + k); } else { fm(ADDI, 3, o); li(4, 0); li(5, sz); bl_c(memset); }
    args(base, n, 4, s.par); fm(ADDI, 3, o); bl_m(m); sp = base; cargar_mem(t, 1, o);
}
/* ---- direccion de un elemento: queda en r12 ---- */
static void elem(int da, int di_, u32 sz) { int a = gi(da, 11), i = gi(di_, 12); nulo(a); DF(LWZ, 0, a, 8); XF(5, i, 0, 4); if (sz == 1) XF(12, a, i, 266); else if (!(sz & (sz - 1))) { int k = __builtin_ctz(sz); RLW(12, i, k, 0, 31 - k); XF(12, 12, a, 266); } else { DF(MULLI, 12, i, sz); XF(12, 12, a, 266); } }
static void elem_md(int base, int rango, u32 sz) {       /* arreglo de varias dimensiones */
    int a = gi(base, 11); if (a != 11) mr(11, a); nulo(11); for (int k = 0; k < rango; k++) { int i = gi(base + 1 + k, 0); if (i != 0) mr(0, i); fm(STW, 0, tmp); DF(LWZ, 12, 11, 24 + 4 * k); XF(5, 0, 12, 4); if (k) { XF(3, 3, 12, 235); XF(3, 3, 0, 266); } else mr(3, 0); }
    if (sz <= 32767) DF(MULLI, 3, 3, sz); XF(12, 11, 3, 266); DF(ADDI, 12, 12, ALIN(rango * 4, 8));
}
static void llamar_md(Asm *a, u32 tok, const char *n, int op) {
    const u8 *r = fila(a, TMem, tok & 0xffffff); u32 pr = g_(r, a->cMRP); Tipo *t = tok_tipo(a, 0x1b000000 | pr >> 3, &cx); int g = t->rank; u32 sz = bajo(t->el)->k == E_VT ? TAM(t->el) : mem(t->el).t == V ? TAM(t->el) : mem(t->el).sz;
    if (op == 0x73) { Sig s; Ctx pc = {&t->el, NULL, 1, 0}; leer_sig(a, blob(a, g_(r + a->cMRP + a->hs, a->hb), NULL), &pc, &s); u32 o = lugar(4 * g); int base = sp - s.n; for (int k = 0; k < g; k++) { int x = gi(base + (s.n == g ? k : 2 * k + 1), 0); fm(STW, x, o + 4 * k); } construir(t); lia(3, usar_desc(t)); li(4, g); fm(ADDI, 5, o); bl_c(rt_arreglo_md); sp = base; int d = di(sp); mr(d, 3); pi(d); return; }
    int base = sp - g - 1 - (*n == 'S'); if (g == 2 && es_casilla(t->el)) { int x = gi(base, 3); mr(3, x); x = gi(base + 1, 4); mr(4, x); x = gi(base + 2, 5); mr(5, x); bl_c(rt_casilla); DF(ADDI, 12, 3, -24); } else elem_md(base, g, sz); if (*n == 'S') { guardar_mem(t->el, 12, 24, sp - 1); sp = base; } else if (*n == 'G') { sp = base; cargar_mem(t->el, 12, 24); } else { sp = base; int d = di(sp); DF(ADDI, d, 12, 24); pi(d); }
}
/* ---- comparaciones y cuentas ---- */
static bool fl(int d) { return sk[d].t == F || sk[d].t == D; }
static void icmp(int a, int b, bool un) { if (sk[b].loc == CTE && (un ? sk[b].v >= 0 && sk[b].v < 65536 : sk[b].v >= -32768 && sk[b].v < 32768)) { int x = gi(a, 11); DF(un ? CMPLI : CMPI, 0, x, sk[b].v); } else { int x = gi(a, 11), y = gi(b, 12); XF(0, x, y, un ? 32 : 0); } }
static void cmp(bool un) {
    int a = sp - 2, b = sp - 1;
    if (sk[a].t == L || sk[b].t == L) { u32 x = gm(a), y = gm(b); if (sk[a].t != L) { int s = gi(a, 11); u32 q = lugar(8); fm(STW, s, q + 4); if (un) li(0, 0); else XF(s, 0, 31, 824); fm(STW, 0, q); x = q; } if (sk[b].t != L) { int s = gi(b, 11); u32 q = lugar(8); fm(STW, s, q + 4); if (un) li(0, 0); else XF(s, 0, 31, 824); fm(STW, 0, q); y = q; } fm(LWZ, 11, x); fm(LWZ, 12, y); XF(0, 11, 12, un ? 32 : 0); e(16u << 26 | 4 << 21 | 2 << 16 | 16); fm(LWZ, 11, x + 4); fm(LWZ, 12, y + 4); XF(0, 11, 12, 32); }
    else if (fl(a)) { int x = gf(a, 0), y = gf(b, 13); e(63u << 26 | x << 16 | y << 11); } else icmp(a, b, un);
}
static void cror(int d, int x, int y) { e(19u << 26 | d << 21 | x << 16 | y << 11 | 449 << 1); }
static void bin(int op) {
    int a = sp - 2, b = sp - 1, t = sk[a].t;
    if (fl(a)) { if (sk[b].t == D) t = D; int dd = df(a), x = gf(a, 0), y = gf(b, 13), o = t == D ? 63 : 59; if (op == 0x5d || op == 0x5e) { fmr(1, x); fmr(2, y); bl_c(rt_fmod); sp -= 2; if (t == F) frsp(dd, 1); else fmr(dd, 1); pf(dd, t); return; } if (op == 0x5a) e(o << 26 | dd << 21 | x << 16 | y << 6 | 25 << 1); else e(o << 26 | dd << 21 | x << 16 | y << 11 | (op == 0x58 ? 21 : op == 0x59 ? 20 : 18) << 1); sp -= 2; pf(dd, t); return; }
    if (t == L || sk[b].t == L) {
        int q[2] = {a, b}, r = 3; for (int k = 0; k < 2; k++, r += 2) { if (sk[q[k]].t == L) { fm(LWZ, r, gm(q[k])); fm(LWZ, r + 1, gm(q[k]) + 4); } else { int s = gi(q[k], r + 1); mr(r + 1, s); XF(r + 1, r, 31, 824); } }
        if (op == 0x58) { XF(4, 4, 6, 10); XF(3, 3, 5, 138); } else if (op == 0x59) { XF(4, 6, 4, 8); XF(3, 5, 3, 136); } else if (op == 0x5a) { XF(0, 4, 6, 11); XF(3, 3, 6, 235); XF(5, 5, 4, 235); XF(4, 4, 6, 235); XF(3, 3, 5, 266); XF(3, 3, 0, 266); }
        else if (op >= 0x5b && op <= 0x5e) { XF(5, 0, 6, 444); cero(0); bl_c(op == 0x5b ? (void *)rt_div : op == 0x5c ? (void *)rt_divu : op == 0x5d ? (void *)rt_mod : (void *)rt_modu); } else { int k = op == 0x5f ? 28 : op == 0x60 ? 444 : 316; XF(4, 4, 6, k); XF(3, 3, 5, k); }
        sp -= 2; u32 o = so(sp, 8); fm(STW, 3, o); fm(STW, 4, o + 4); pl(); return;
    }
    int k = sk[b].loc == CTE, v = sk[b].v, dd = di(a);
    if (k && sk[a].loc == CTE && op <= 0x5a) { int x = sk[a].v; v = op == 0x58 ? (int)((u32)x + (u32)v) : op == 0x59 ? (int)((u32)x - (u32)v) : (int)((u32)x * (u32)v); sp--; sk[a].v = v; return; }
    if (k && op == 0x58 && v >= -32768 && v < 32768) { int x = gi(a, 11); if (x == 0) mr(11, 0), x = 11; DF(ADDI, dd, x, v); } else if (k && op == 0x59 && v > -32768 && v <= 32768) { int x = gi(a, 11); DF(ADDI, dd, x, -v); }
    else if (k && op == 0x5a && v >= -32768 && v < 32768) { int x = gi(a, 11); if (v > 0 && !(v & (v - 1))) { int s = __builtin_ctz(v); RLW(dd, x, s, 0, 31 - s); } else DF(MULLI, dd, x, v); } else if (k && op == 0x5f && v >= 0 && v < 65536) { int x = gi(a, 11); DF(ANDI, x, dd, v); } else if (k && op == 0x60 && v >= 0 && v < 65536) { int x = gi(a, 11); DF(ORI, x, dd, v); }
    else { int x = gi(a, 11), y = gi(b, 12);
        switch (op) { case 0x58: XF(dd, x, y, 266); break; case 0x59: XF(dd, y, x, 40); break; case 0x5a: XF(dd, x, y, 235); break; case 0x5b: case 0x5c: if (!k || !v) cero(y); XF(dd, x, y, op == 0x5b ? 491 : 459); break; case 0x5d: case 0x5e: if (!k || !v) cero(y); XF(0, x, y, op == 0x5d ? 491 : 459); XF(0, 0, y, 235); XF(dd, 0, x, 40); break; case 0x5f: XF(x, dd, y, 28); break; case 0x60: XF(x, dd, y, 444); break; case 0x61: XF(x, dd, y, 316); break; } }
    sp -= 2; pi(dd);
}
static void correr(int op) {
    int a = sp - 2, b = sp - 1; if (sk[a].t == L) { fm(LWZ, 3, gm(a)); fm(LWZ, 4, gm(a) + 4); mr(5, gi(b, 5)); bl_c(op == 0x62 ? (void *)rt_shl : op == 0x63 ? (void *)rt_shr : (void *)rt_shru); sp -= 2; u32 o = so(sp, 8); fm(STW, 3, o); fm(STW, 4, o + 4); pl(); return; }
    int dd = di(a), x = gi(a, 11); if (sk[b].loc == CTE) { int s = sk[b].v & 31; if (op == 0x62) RLW(dd, x, s, 0, 31 - s); else if (op == 0x63) XF(x, dd, s, 824); else RLW(dd, x, 32 - s, s, 31); } else { int y = gi(b, 12); RLW(0, y, 0, 27, 31); XF(x, dd, 0, op == 0x62 ? 24 : op == 0x63 ? 792 : 536); } sp -= 2; pi(dd);
}
static void convertir(int k) {      /* k: codigo de tipo de destino */
    int d = sp - 1, t = sk[d].t;
    if (k == E_R4 || k == E_R8) { int to = k == E_R4 ? F : D; if (fl(d)) { int s = gf(d, 0), r = df(d); if (to == F && t == D) frsp(r, s); else fmr(r, s); sp--; pf(r, to); } else if (t == I) { int s = gi(d, 11); sp--; i2f(s, to, true); } else { u32 o = gm(d); fm(LWZ, 3, o); fm(LWZ, 4, o + 4); bl_c(to == F ? (void *)rt_l2f : (void *)rt_l2d); sp--; int r = df(sp); fmr(r, 1); pf(r, to); } return; }
    if (k == E_I8 || k == E_U8) { if (t == L) return; if (t == I) { int s = gi(d, 11); u32 o = so(d, 8); fm(STW, s, o + 4); if (k == E_I8) XF(s, 0, 31, 824); else li(0, 0); fm(STW, 0, o); } else { fmr(1, gf(d, 1)); bl_c(k == E_I8 ? (void *)rt_d2l : (void *)rt_d2ul); u32 o = so(d, 8); fm(STW, 3, o); fm(STW, 4, o + 4); } sp--; pl(); return; }
    int r = di(d), s; if (t == L) { fm(LWZ, r, gm(d) + 4); s = r; } else if (fl(d)) { if (k == E_U4 || k == E_U) { fmr(1, gf(d, 1)); bl_c(rt_d2u); s = 3; } else { int f = gf(d, 0); e(63u << 26 | 0 << 21 | f << 11 | 15 << 1); fm(STFD, 0, tmp); fm(LWZ, r, tmp + 4); s = r; } } else { if (k == E_I4 || k == E_U4 || k == E_I || k == E_U) return; if (sk[d].loc == CTE) { int v = sk[d].v; sk[d].v = k == E_I1 ? (signed char)v : k == E_U1 ? (u8)v : k == E_I2 ? (short)v : (u16)v; return; } s = gi(d, 11); }
    if (k == E_I1) XF(s, r, 0, 954); else if (k == E_I2) XF(s, r, 0, 922); else if (k == E_U1) RLW(r, s, 0, 24, 31); else if (k == E_U2) RLW(r, s, 0, 16, 31); else mr(r, s); sp--; pi(r);
}
/* Con control de desborde: se resuelve en C, casi no se usa. */
static void par_l(int d, int r, bool un) { if (sk[d].t == L) { fm(LWZ, r, gm(d)); fm(LWZ, r + 1, gm(d) + 4); } else { int s = gi(d, r + 1); mr(r + 1, s); if (un) li(r, 0); else XF(r + 1, r, 31, 824); } }
static void poner_l(void) { u32 o = so(sp, 8); fm(STW, 3, o); fm(STW, 4, o + 4); pl(); }
static void bin_ov(int op, bool un) { int a = sp - 2, b = sp - 1; bool l = sk[a].t == L || sk[b].t == L; par_l(a, 3, un); par_l(b, 5, un); li(7, op | un << 8 | l << 9); bl_c(rt_cuenta_ov); sp -= 2; if (l) poner_l(); else { int d = di(sp); mr(d, 4); pi(d); } }
static void conv_ov(int k, bool un) {
    int d = sp - 1; bool sg = k == E_I1 || k == E_I2 || k == E_I4 || k == E_I8 || k == E_I; if (fl(d)) { fmr(1, gf(d, 1)); li(3, k); bl_c(rt_conv_ovd); } else { par_l(d, 3, un); li(5, k | un << 8); bl_c(rt_conv_ov); }
    (void)sg; sp--; if (k == E_I8 || k == E_U8) poner_l(); else { int r = di(sp); mr(r, 4); pi(r); }
}
/* Lugar que hace de campo no guardado. Los que llevan referencias (las versiones de red) tienen uno por tipo, que queda como raiz; el resto comparte dos: uno que nadie escribe, para leer, y otro para dar la direccion, que se pone en cero cada vez. */
static u32 lugar_sin(Tipo *t, u32 campo, Tipo *ft, bool limpiar) {
    static u32 cero; disponer(ft); if (!es_ref(ft) && con_refs(ft)) return estatico(t, campo, ft);
    u32 n = es_ref(ft) || !ft->size ? 4 : ALIN(ft->size, 4); if (n > 64) morir("campo sin lugar demasiado grande"); if (!cero) { cero = dato(128, 8); memset((void *)(uintptr_t)cero, 0, 128); }
    if (!limpiar) return cero; lia(12, cero + 64); li(0, 0); for (u32 k = 0; k < n; k += 4) DF(STW, 0, 12, k); return cero + 64;
}
/* ---- campos que se crean al pedirlos ---- */
Obj *rt_vago(Obj *o, const Vago *v, u32 mirar); u32 dir_de(Metodo *m);
static struct { Tipo *t; u32 campo; Metodo *hace; Vago *v; } vagos[512]; static int nvagos;
static Vago *vago(Tipo *t, u32 campo, Tipo *ft) {
    for (int k = 0; k < nvagos; k++) if (vagos[k].t == t && vagos[k].campo == campo) return vagos[k].v;
    if (nvagos == 512) morir("demasiados campos que se crean al pedirlos"); construir(ft); disponer(ft); Metodo *m = NULL;
    for (u32 r = td_met(ft->a, ft->row), e_ = td_met(ft->a, ft->row + 1); r < e_ && !m; r++) if (!strcmp(m_nombre(ft->a, r), ".ctor")) { Metodo *q = metodo(ft->a, r, ft, NULL, 0, 0); Sig s; sig_met(q, &s); if (!s.n) m = q; }
    if (!m) morir("Vago: %s no se puede crear sin datos", f_nombre(t->a, t->fld0 + campo)); pedir_met(m);
    Vago *v = (Vago *)(uintptr_t)dato(sizeof *v, 4); *v = (Vago){t->off[campo], (void *)(uintptr_t)usar_desc(ft), NULL, (void **)(uintptr_t)estatico(t, campo, ft)}; vagos[nvagos].t = t; vagos[nvagos].campo = campo; vagos[nvagos].hace = m; vagos[nvagos++].v = v; return v;
}
void vagos_fin(void) { for (int k = 0; k < nvagos; k++) vagos[k].v->hace = (void *)(uintptr_t)dir_de(vagos[k].hace); }
/* Lo que sigue en i solo mira el objeto que se acaba de pedir: contar, recorrer, buscar o sacar algo de uno vacio da lo mismo en cualquiera. */
static bool solo_mira(const u8 *il, u32 i, u32 n, const u32 *stk, const u8 *atras) {
    char b[4096]; for (int k = 0; i < n && k < 4 && !stk[i] && !atras[i]; k++) {
        int o = il[i]; if (o >= 0x02 && o <= 0x09 || o >= 0x14 && o <= 0x1e) { i++; continue; } if (o == 0x0e || o == 0x0f || o == 0x11 || o == 0x12 || o == 0x1f) { i += 2; continue; } if (o == 0x20) { i += 5; continue; }
        if (o != 0x28 && o != 0x6f) return false; Metodo *q = tok_met(A, L32(il + i + 1), &cx, b); if (!q || !q->row) return false; Sig s; sig_met(q, &s); if (s.n != k) return false; const char *z = m_nombre(q->a, q->row);
        if (k == 0 && (!strcmp(z, "get_Keys") || !strcmp(z, "get_Values"))) { i += 5; if (i >= n || stk[i] || il[i] != 0x28 && il[i] != 0x6f || !(q = tok_met(A, L32(il + i + 1), &cx, b)) || !q->row) return false; return !strcmp(m_nombre(q->a, q->row), "GetEnumerator"); }
        return k == 0 ? !strcmp(z, "get_Count") || !strcmp(z, "GetEnumerator") || !strcmp(z, "Clear") : k == 1 ? !strcmp(z, "ContainsKey") || !strcmp(z, "Contains") || !strcmp(z, "Remove") : k == 2 && !strcmp(z, "TryGetValue");
    }
    return false;
}
static bool en_ctor(Metodo *m, Tipo *t) { return m->t == t && m->row && !strcmp(m_nombre(m->a, m->row), ".ctor"); }
static void ldvar(int i) { Var *v = var + i; if (!v->reg && v->dir) { cargar_mem(v->ty, 1, v->off); return; } if (v->t == I && !v->reg && mem(v->ty).sz < 4) { cargar_mem(v->ty, 1, v->off); return; } sk[sp++] = (Ent){v->ty, v->t, VAR, i}; }
static void stvar(int i) {
    Var *v = var + i; int d = sp - 1; for (int k = 0; k < d; k++) if (sk[k].loc == VAR && sk[k].v == i) casa(k);
    if (!v->reg) { guardar_mem(v->ty, 1, v->off, d); sp--; return; }
    if (v->t == I) { Mem y = mem(v->ty); int s = sk[d].t == L ? (fm(LWZ, 11, gm(d) + 4), 11) : gi(d, v->reg); if (y.sz == 4) mr(v->reg, s); else if (y.sz == 1) { if (y.sg) XF(s, v->reg, 0, 954); else RLW(v->reg, s, 0, 24, 31); } else if (y.sg) XF(s, v->reg, 0, 922); else RLW(v->reg, s, 0, 16, 31); }
    else { int s = gf(d, v->reg); if (v->t == F && sk[d].t == D) frsp(v->reg, s); else fmr(v->reg, s); } sp--;
}
/* Metodos de System.Interno que el traductor resuelve solo. */
static void cte(i32 v) { sk[sp++] = (Ent){prim[E_I4], I, CTE, v}; }
static bool interno(Metodo *m, Sig *s) {
    if (m->a != asms[0] && !m->t->k) return false; const char *n = m->row ? m_nombre(m->a, m->row) : ""; static Tipo *in, *tar, *tx; if (!in) { in = por_nombre("System.Interno"); tar = por_nombre("System.Array"); tx = prim[E_STR]; }
    if (m->t == tx && !strcmp(n, "get_Length")) { int o = gi(sp - 1, 11); sp--; int r = di(sp); nulo(o); DF(LWZ, r, o, 8); pi(r); return true; }
    if (m->t == tx && !strcmp(n, "get_Chars")) { int o = gi(sp - 2, 11), i = gi(sp - 1, 12); nulo(o); DF(LWZ, 0, o, 8); XF(5, i, 0, 4); RLW(12, i, 1, 0, 30); XF(12, 12, o, 266); sp -= 2; int r = di(sp); DF(LHZ, r, 12, 12); pi(r); return true; }
    if (m->t == tar && !strcmp(n, "get_Length")) { int o = gi(sp - 1, 11); sp--; int r = di(sp); nulo(o); DF(LWZ, r, o, 8); pi(r); return true; }
    if (m->t->k == E_OBJ && !strcmp(n, ".ctor")) { sp--; return true; }
    if (m->t != in) { static Tipo *nc_; if (!nc_) nc_ = por_nombre("Dolphin.Collections.NativeComparison"); if (nc_ && m->t == nc_) { Metodo *q = met_nombre(in, n, s->n); if (q) { llamar(metodo(q->a, q->row, q->t, m->ma, m->nma, 0), 0x28, NULL); return true; } } return false; }
    Tipo *T = m->nma ? m->ma[0] : NULL; if (T) disponer(T);
    if (!strcmp(n, "EsRef")) { cte(es_ref(T)); return true; } if (!strcmp(n, "EsNumero")) { cte(es_prim(bajo(T)) && bajo(T)->k != E_R4 && bajo(T)->k != E_R8); return true; }
    if (!strcmp(n, "Bytes")) { Mem y = mem(T); cte(y.t == V ? T->size : y.sz); return true; }
    if (!strcmp(n, "Como")) { if (mem(T).t == I) return true; morir("Como<%d>", T->k); }
    if (!strcmp(n, "Codigo")) { cte(bajo(T)->k); return true; }
    if (T && (!strcmp(n, "Entero") || !strcmp(n, "Largo"))) { if (sk[sp - 1].t == V) morir("Entero"); return true; }      /* el mismo numero, visto como int o long */
    if (!strcmp(n, "TieneIgual") || !strcmp(n, "TieneOrden")) { Tipo *i = tipo_inst(por_nombre(n[5] == 'I' ? "System.IEquatable`1" : "System.IComparable`1"), &T, 1); cte(es_sub(T, i)); return true; }
    if (!strcmp(n, "LlamaIgual") || !strcmp(n, "LlamaOrden")) { Tipo *i = tipo_inst(por_nombre(n[5] == 'I' ? "System.IEquatable`1" : "System.IComparable`1"), &T, 1); llamar(met_nombre(i, n[5] == 'I' ? "Equals" : "CompareTo", 1), 0x6f, T); return true; }
    if (!strcmp(n, "TieneCrear")) { cte(!T->vt && !T->itf && met_nombre(T, ".ctor", 0) != NULL); return true; }
    if (!strcmp(n, "Crear")) { Metodo *k = T->vt ? NULL : met_nombre(T, ".ctor", 0); if (!k || k->t != T) { falta("CreateInstance"); int r = di(sp); pi(r); return true; } crear(k); return true; }
    if (!strcmp(n, "Desc")) { int r = di(sp); lia(r, usar_desc(T)); pi(r); return true; }
    if (!strcmp(n, "Varios")) { int o = gi(sp - 1, 11); sp--; int r = di(sp); DF(LWZ, r, o, 0); DF(LWZ, r, r, D_EXTRA); pi(r); return true; }
    if (!strcmp(n, "Dato")) { int o = gi(sp - 1, 11); sp--; int r = di(sp); DF(ADDI, r, o, 8); pi(r); return true; }
    return false;
}
/* ---- cuerpo ---- */
static const u8 imm[256] = {[0x0e ... 0x13] = 1, [0x1f] = 1, [0x20] = 4, [0x21] = 8, [0x22] = 4, [0x23] = 8, [0x27 ... 0x29] = 4, [0x2b ... 0x37] = 1, [0x38 ... 0x44] = 4, [0x6f ... 0x75] = 4, [0x79] = 4, [0x7b ... 0x81] = 4, [0x8c ... 0x8d] = 4, [0x8f] = 4, [0xa3 ... 0xa5] = 4, [0xc2] = 4, [0xc6] = 4, [0xd0] = 4, [0xdd] = 4, [0xde] = 1};
static int imm2(int o) { return o == 0x06 || o == 0x07 || o == 0x15 || o == 0x16 || o == 0x1c ? 4 : o >= 0x09 && o <= 0x0e ? 2 : o == 0x12 || o == 0x19 ? 1 : 0; }
static Metodo *smet[8]; static Tipo *stip[8];      /* piezas de los metodos armados: tokens 0xF0 */
static Metodo *tmet(u32 tok, char *f) { if (tok >> 24 == 0xF0) return smet[tok & 7]; Metodo *q = tok_met(A, tok, &cx, f); if (q) ver_llamada(yo, q); return q; }
u32 leer_cuerpo(Metodo *m, u8 **p) { u32 r = m_rva(m->a, m->row), a = 1, n; u8 h[12]; leer_il(m->a, r, h, 12); if ((h[0] & 3) == 2) n = h[0] >> 2; else n = L32(h + 4), a = 12; *p = calloc(1, n + 16); leer_il(m->a, r + a, *p, n); return n; }
static Tipo *ttip(u32 tok) { return tok >> 24 == 0xF0 ? stip[tok & 7] : tok_tipo(A, tok, &cx); }
static bool con_este(u32 tok) { if (tok >> 24 == 0x2b) { u32 v = g_(fila(A, TMSpec, tok & 0xffffff), A->cMDR); tok = (v & 1 ? 0x0a000000 : 0x06000000) | v >> 1; } if (tok >> 24 != 0x0a) return false; return *blob(A, g_(fila(A, TMem, tok & 0xffffff) + A->cMRP + A->hs, A->hb), NULL) & 0x20; }
static u32 esp(u32 *q, u32 v) { il[(*q)++] = v; return *q; }
static void armar_varios(void) {      /* invocar un delegado con varios adentro */
    static Tipo *loc[8]; u32 q = 0; Tipo *t = yo->t; Metodo *inv = met_nombre(t, "Invoke", -1); sig_met(inv, &msig); smet[0] = inv; stip[0] = tipo_de(E_SZ, prim[E_OBJ], 0); bool rv = msig.ret->k != E_VOID; int n = 1 + msig.n;
    loc[0] = stip[0]; loc[1] = prim[E_I4]; loc[2] = msig.ret; nvar = 0; var[nvar++].ty = t; for (int i = 0; i < msig.n; i++) var[nvar++].ty = msig.par[i]; narg = nvar; for (int i = 0; i < 2 + rv; i++) var[nvar++].ty = loc[i];
#define B(x) esp(&q, x)
    B(2); B(0xf1); B(0x0a);                          /* lista = this.lista */
    u32 ini = q; B(6); B(7); B(0x9a); for (int i = 0; i < msig.n; i++) { B(0x0e); B(i + 1); } B(0x28); B(0); B(0); B(0); B(0xF0); if (rv) B(0x0c);
    B(7); B(0x17); B(0x58); B(0x0b); B(7); B(6); B(0x8e); B(0x32); u32 p = q; B(0); il[p] = (u8)(ini - q); if (rv) B(8); B(0x2a); ilsz = q; (void)n;
#undef B
}
static void colocar(Metodo *m);
static void ld_metodo(Metodo *m, u32 sig_il) {      /* direccion de un metodo para un delegado */
    if (!(m->fl & MF_STATIC) && m->t->vt) m = metodo(m->a, m->row, m->t, m->ma, m->nma, M_CAJA);
    else if (m->fl & MF_STATIC) { bool cerrado = false; if (il[sig_il] == 0x73) { Metodo *k = tmet(L32(il + sig_il + 1), NULL); if (k && k->t->deleg) { Metodo *v = met_nombre(k->t, "Invoke", -1); Sig x, y; sig_met(v, &x); sig_met(m, &y); cerrado = y.n == x.n + 1; } } if (!cerrado) m = metodo(m->a, m->row, m->t, m->ma, m->nma, M_LIBRE); }
    int d = di(sp); lmem(LWZ, d, ref_met(m), d == 0 ? 11 : d); pi(d);
}
static bool cuerpo(void) {
    Metodo *m = yo; u32 ls = 0, eh = 0; ncl = 0; nsw = 0;
    if (m->var == M_VARIOS) { if (!il) { ilcap = 65536; il = malloc(ilcap); } armar_varios(); }
    else {
        u32 rv = m_rva(A, m->row); u8 h[12]; leer_il(A, rv, h, 12); u32 a0; if ((h[0] & 3) == 2) { ilsz = h[0] >> 2; a0 = 1; } else { ilsz = L32(h + 4); ls = L32(h + 8); eh = h[0] & 8; a0 = 12; }
        if (ilsz + 8 > ilcap) { free(il); ilcap = ilsz * 3 / 2 + 65536; il = malloc(ilcap); free(at); at = NULL; } leer_il(A, rv + a0, il, ilsz);
        if (eh) { u32 q = ALIN(rv + a0 + ilsz, 4); u8 b[24]; leer_il(A, q, b, 4); bool fat = b[0] & 0x40; u32 n = fat ? (L32(b) >> 8) / 24 : b[1] / 12; q += 4; if (n > 250) morir("demasiados try"); for (u32 i = 0; i < n; i++, q += fat ? 24 : 12) { leer_il(A, q, b, fat ? 24 : 12); Cl *x = cl + ++ncl; memset(x, 0, sizeof *x); x->k = fat ? L32(b) : L16(b); x->t0 = fat ? L32(b + 4) : L16(b + 2); x->t1 = x->t0 + (fat ? L32(b + 8) : b[4]); x->h0 = fat ? L32(b + 12) : L16(b + 5); x->h1 = x->h0 + (fat ? L32(b + 16) : b[7]); u32 z = fat ? L32(b + 20) : L32(b + 8); if (x->k == 0) x->ty = tok_tipo(A, z, &cx); else x->f = z; } }
        sig_met(m, &msig); nvar = 0; if (msig.th) var[nvar++].ty = m->t->vt ? tipo_de(E_REF, m->t, 0) : m->t; for (int i = 0; i < msig.n; i++) var[nvar++].ty = msig.par[i]; narg = nvar;
        if (ls) { const u8 *p = blob(A, g_(fila(A, TSig, ls & 0xffffff), A->hb), NULL); cu(&p); u32 n = cu(&p); if (n + narg >= 1200) morir("demasiadas variables"); for (u32 i = 0; i < n; i++) var[nvar++].ty = leer_tipo(A, &p, &cx); }
    }
    if (!at) { free(stk); free(atras); at = malloc(ilcap * 4); stk = malloc(ilcap * 4); atras = malloc(ilcap); } if (!spool) spool = malloc(SPOOL * sizeof *spool);
    memset(stk, 0, (ilsz + 2) * 4); memset(atras, 0, ilsz + 2); memset(sltam, 0, sizeof sltam); nsp = nfx = nc = nrel = sp = 0; minI = minF = 32; fsz = 8 + area; maxsal = 0; ngu = 0; tmp = lugar(8);
    for (int i = 0; i < nvar; i++) { Var *v = var + i; v->t = mem(v->ty).t; v->reg = v->dir = v->nac = 0; v->usos = 0; v->off = 0; }
    /* primera pasada: usos, direcciones tomadas, saltos hacia atras */
    bool recto = true; u32 peso = 1;
    for (u32 i = 0; i < ilsz;) {
        u32 ini = i; int o = il[i++], v = -1, ad = 0, st = 0; i64 dst = -1;
        if (o == 0xfe) { o = il[i++]; if (o >= 9 && o <= 11) v = L16(il + i), ad = o == 10, st = o == 11; if (o >= 12 && o <= 14) v = narg + L16(il + i), ad = o == 13, st = o == 14; i += imm2(o); }
        else if (o == 0x45) { u32 n = L32(il + i); i += 4 + 4 * n; for (u32 k = 0; k < n; k++) { u32 z = i + L32(il + i - 4 * n + 4 * k); if (z <= ini) atras[z] = 1; } recto = false; }
        else { if (o >= 2 && o <= 5) v = o - 2; else if (o >= 6 && o <= 9) v = narg + o - 6; else if (o >= 10 && o <= 13) v = narg + o - 10, st = 1; else if (o >= 14 && o <= 16) v = il[i], ad = o == 15, st = o == 16; else if (o >= 17 && o <= 19) v = narg + il[i], ad = o == 18, st = o == 19;
            if (o >= 0x2b && o <= 0x37 || o == 0xde) dst = i + 1 + (signed char)il[i]; else if (o >= 0x38 && o <= 0x44 || o == 0xdd) dst = (i64)i + 4 + (i32)L32(il + i); i += imm[o]; if (dst >= 0) { recto = false; if (dst <= ini) atras[dst] = 1; } if (o == 0x2a || o == 0x7a) recto = false; }
        if (v >= 0) { if (ad) var[v].dir = 1; var[v].usos += peso; if (v >= narg && !var[v].nac) var[v].nac = st && !ad && recto ? 1 : 2; }
    }
    for (int k = 1; k <= ncl; k++) { recto = false; }
    int ri = 25, rf = 25;
    if (!ncl) for (;;) { int b = -1; for (int i = 0; i < nvar; i++) if (!var[i].reg && !var[i].dir && var[i].usos > 1 && var[i].t != L && var[i].t != V && (var[i].t == I ? ri >= 14 : rf >= 14) && (b < 0 || var[i].usos > var[b].usos)) b = i; if (b < 0) break; if (var[b].t == I) var[b].reg = ri--; else var[b].reg = rf--; }
    for (int i = 0; i < nvar; i++) if (!var[i].reg) var[i].off = lugar(var[i].t == V ? TAM(var[i].ty) : 8);
    if (ri < 25) minI = ri + 1; if (rf < 25) minF = rf + 1; retoff = mem(msig.ret).t == V ? lugar(4) : 0;
    if (ncl) { minI = minF = 14; eho = lugar(16); for (int k = 1; k <= ncl; k++) { cl[k].exc = lugar(4); cl[k].ret = lugar(4); cl[k].esth = est_de(cl[k].h0); cl[k].sig = 0; for (int j = k + 1; j <= ncl && !cl[k].sig; j++) if (cl[j].t0 <= cl[k].t0 && cl[j].t1 >= cl[k].t1 && !(cl[j].h0 <= cl[k].t0 && cl[j].h1 >= cl[k].t1)) cl[k].sig = j; }
        for (int k = 1; k <= ncl; k++) { u32 hs[2] = {cl[k].h0, cl[k].k == 1 ? cl[k].f : cl[k].h0}; for (int z = 0; z < 2; z++) if (!stk[hs[z]]) { int hay = cl[k].k < 2; spool[nsp].v = hay; stk[hs[z]] = ++nsp; if (hay) spool[nsp++] = (Ent){prim[E_OBJ], I, CASA, 0}; } } }
    /* variables en cero */
    for (int i = narg; i < nvar; i++) { Var *v = var + i; if (v->nac == 1 || (!v->usos)) continue; if (v->reg) { if (v->t == I) li(v->reg, 0); else lmem(LFS, v->reg, (u32)(uintptr_t)&kcero, 11); } else { u32 n = v->t == V ? ALIN(TAM(v->ty), 4) : 8; if (n <= 32) { li(0, 0); for (u32 k = 0; k < n; k += 4) fm(STW, 0, v->off + k); } else { fm(ADDI, 3, v->off); li(4, 0); li(5, n); bl_c(memset); } } }
    if (m->var != M_VARIOS && m->t->row && !m->t->bfi && (m->fl & MF_STATIC || !strcmp(m_nombre(A, m->row), ".ctor")) && strcmp(m_nombre(A, m->row), ".cctor")) { Metodo *g = guarda(m->t); if (g) bl_m(g); }
    /* segunda pasada */
    bool muerto = false; u32 i = 0; Tipo *restr = NULL; char b[4096];
    while (i < ilsz) {
        if (stk[i] || atras[i]) { ngu = 0; if (stk[i]) { Ent *q = spool + stk[i]; int n = q[-1].v; if (!muerto) { bajar(); anotar(i); } else { sp = n; for (int k = 0; k < n; k++) { sk[k] = q[k]; sk[k].loc = CASA; so(k, tam_e(k)); } } } else { if (!muerto) { bajar(); anotar(i); } else sp = 0; } muerto = false; }
        at[i] = nc;
        for (int k = 1; k <= ncl; k++) {
            if (i == cl[k].h0 && (cl[k].k & 6)) { muerto = false; sp = 0; ngu = 0; e(0x7C0802A6); fm(STW, 0, cl[k].ret); fm(STW, 3, cl[k].exc); }
            else if (i == cl[k].h0 && cl[k].k == 0 || cl[k].k == 1 && i == cl[k].f) { muerto = false; ngu = 0; fm(STW, 3, cl[k].exc); sp = 0; int r = di(0); mr(r, 3); pi(r); }
            else if (i == cl[k].h0 && cl[k].k == 1) { muerto = false; ngu = 0; sp = 0; int r = di(0); fm(LWZ, r, cl[k].exc); pi(r); }
        }
        if (muerto) { int o = il[i++]; if (o == 0xfe) { o = il[i++]; i += imm2(o); } else if (o == 0x45) i += 4 + 4 * L32(il + i); else i += imm[o]; continue; }
        for (int k = 1; k <= ncl; k++) if (i == cl[k].t0) { bajar(); poner_est(est_de(i)); break; }
        if (sp > 240 || nrel > 65000 || nc > MAXC - 4000) { grande = 1; return false; }
        u32 yo_il = i; int o = il[i++]; const u8 *im = il + i; Tipo *y; u32 f; Tipo *ft; Asm *fa; Metodo *q;
        if (o == 0xfe) {
            o = il[i++]; im = il + i; i += imm2(o); u32 tk = L32(im);
            switch (o) {
            case 1: case 2: case 3: case 4: case 5: {
                bool ff = fl(sp - 2); if (o == 1 && sk[sp - 1].t == I && sk[sp - 2].t == I) { int d = di(sp - 2); if (sk[sp - 1].loc == CTE && sk[sp - 1].v == 0) { int x = gi(sp - 2, 11); XF(x, d, 0, 26); } else { int x = gi(sp - 2, 11), z = gi(sp - 1, 12); XF(x, d, z, 316); XF(d, d, 0, 26); } RLW(d, d, 27, 5, 31); sp -= 2; pi(d); break; }
                cmp(o == 3 || o == 5); int bit = o == 1 ? 2 : o < 4 ? 1 : 0; if (ff && (o == 3 || o == 5)) cror(bit, bit, 3); e(0x7C000026u | 12 << 21); int d = di(sp - 2); RLW(d, 12, bit + 1, 31, 31); sp -= 2; pi(d); break; }
            case 6: q = tmet(tk, b); if (!q) { falta(b); pi(di(sp)); break; } ld_metodo(q, i); break;
            case 7: q = tmet(tk, b); if (!q) { falta(b); sp--; pi(di(sp)); break; } if (!(q->fl & MF_VIRTUAL)) { sp--; ld_metodo(q, i); break; } pedir_virtual(q); { int x = gi(sp - 1, 3); mr(3, x); nulo(3); DF(LWZ, 3, 3, 0); if (q->t->itf || q->nma) { li(4, num_ifc(q) * 8); bl_c(rt_buscar); } else DF(LWZ, 3, 3, D_VT + 4 * q->slot); sp--; int d = di(sp); mr(d, 3); pi(d); } break;
            case 9: ldvar(L16(im)); break; case 12: ldvar(narg + L16(im)); break; case 11: stvar(L16(im)); break; case 14: stvar(narg + L16(im)); break; case 10: case 13: { int v = L16(im) + (o == 13 ? narg : 0), d = di(sp); fm(ADDI, d, var[v].off); pi(d); break; }
            case 0x11: { int x = gi(sp - 1, 11); int k = 1; while (k <= ncl && !(cl[k].k == 1 && yo_il >= cl[k].f && yo_il < cl[k].h0)) k++; DF(CMPI, 0, x, 0); e(16u << 26 | 12 << 21 | 2 << 16 | 16); poner_est(cl[k].esth); fx[nfx].at = nc; fx[nfx++].il = cl[k].h0; e(18u << 26); fm(LWZ, 3, cl[k].exc); li(4, k); bl_c(rt_seguir); sp = 0; muerto = true; break; }
            case 0x15: { y = ttip(tk); int x = gi(sp - 1, 12); Mem z = mem(y); u32 n = z.t == V ? TAM(y) : z.sz; if (con_refs(y)) avisar_varias(x, 0, n); if (n <= 32) { li(0, 0); u32 k = 0; for (; k + 4 <= n; k += 4) DF(STW, 0, x, k); for (; k < n; k++) DF(STB, 0, x, k); } else { mr(3, x); li(4, 0); li(5, n); bl_c(memset); } sp--; break; }
            case 0x16: restr = ttip(tk); break; case 0x1c: { y = ttip(tk); Mem z = mem(y); cte(z.t == V ? TAM(y) : z.sz); break; }
            case 0x1a: { int k = 1; while (k <= ncl && !(yo_il >= cl[k].h0 && yo_il < cl[k].h1 && cl[k].k < 2)) k++; fm(LWZ, 3, cl[k].exc); bl_c(rt_tirar); sp = 0; muerto = true; break; }
            case 0x17: case 0x18: { args(sp - 3, 3, 3, NULL); if (o == 0x18) { mr(0, 4); } bl_c(o == 0x17 ? (void *)memmove : (void *)memset); sp -= 3; break; }
            case 0x0f: falta("localloc"); break; default: break;
            }
            continue;
        }
        if (o != 0x45) i += imm[o]; u32 tk = L32(im);
        switch (o) {
        case 0: case 1: break; case 2 ... 5: ldvar(o - 2); break; case 6 ... 9: ldvar(narg + o - 6); break; case 10 ... 13: stvar(narg + o - 10); break;
        case 0x0e: ldvar(im[0]); break; case 0x11: ldvar(narg + im[0]); break; case 0x10: stvar(im[0]); break; case 0x13: stvar(narg + im[0]); break; case 0x0f: case 0x12: { int d = di(sp); fm(ADDI, d, var[im[0] + (o == 0x12 ? narg : 0)].off); pi(d); break; }
        case 0x14: cte(0); break; case 0x15 ... 0x1e: cte(o - 0x16); break; case 0x1f: cte((signed char)im[0]); break; case 0x20: cte(tk); break;
        case 0x21: { u32 s = so(sp, 8), h = L32(im + 4); li(0, h); fm(STW, 0, s); if (tk != h) li(0, tk); fm(STW, 0, s + 4); pl(); break; }
        case 0x22: { int r = df(sp); if (!tk) lmem(LFS, r, (u32)(uintptr_t)&kcero, 11); else { li(0, tk); fm(STW, 0, tmp); fm(LFS, r, tmp); } pf(r, F); break; } case 0x23: { int r = df(sp); li(0, L32(im + 4)); fm(STW, 0, tmp); li(0, tk); fm(STW, 0, tmp + 4); fm(LFD, r, tmp); pf(r, D); break; }
        case 0x25: { int d = sp - 1; Ent x = sk[d]; if (x.loc != CASA) { sk[sp++] = x; break; } if (x.t == I) { int s = gi(d, 11), z = di(sp); mr(z, s); pi(z); sk[sp - 1].ty = x.ty; } else if (fl(d)) { int s = gf(d, 0), z = df(sp); fmr(z, s); pf(z, x.t); } else { u32 z = so(sp, tam_e(d)); cpy(1, z, 1, gm(d), tam_e(d)); sk[sp++] = x; } break; }
        case 0x26: sp--; break;
        case 0x28: case 0x6f: { Tipo *rs = restr; restr = NULL; q = tmet(tk, b); if (!q) { if (*b == '#') { llamar_md(A, tk, b + 1, o); break; } Sig s; const u8 *r = fila(A, TMem, (tk >> 24 == 0x2b ? g_(fila(A, TMSpec, tk & 0xffffff), A->cMDR) >> 1 : tk & 0xffffff)); Ctx pc = {NULL, NULL, 0, 0}; if ((g_(r, A->cMRP) & 7) == 4) pc = ctx_t(tok_tipo(A, 0x1b000000 | g_(r, A->cMRP) >> 3, &cx)); leer_sig(A, blob(A, g_(r + A->cMRP + A->hs, A->hb), NULL), &pc, &s); falta(b); sp -= s.n + s.th; if (s.ret->k != E_VOID) { y = s.ret->abierto ? prim[E_OBJ] : s.ret; Mem z = mem(y); if (z.t == I) pi(di(sp)); else if (z.t == L) pl(); else if (z.t == V) pv(y); else pf(df(sp), z.t); } break; } if (q->fl & MF_STATIC) { Sig s; sig_met(q, &s); if (s.n && s.par[0]->k != E_REF && s.par[0]->vt && s.par[0]->k != E_PTR && con_este(tk)) valor_en(sp - s.n, s.par[0]); } llamar(q, o, rs); break; }
        case 0x73: if (il[i] == 0x7d && !stk[i] && !atras[i]) {      /* un campo que se crea al pedirlo: no hace falta el objeto del constructor */
                Tipo *t, *ft; u32 f; Asm *fa; Metodo *c = tok_met(A, tk, &cx, b); Sig s; if (c && c->row && (sig_met(c, &s), !s.n) && !c->t->vt && tok_campo(A, L32(il + i + 1), &cx, &t, &f, &ft, &fa) && !(f_fl(fa, f) & 0x10) && en_ctor(yo, t) && campo_vago(t, f - t->fld0)) { cte(0); break; } }
            q = tmet(tk, b); if (!q) { if (*b == '#') { llamar_md(A, tk, b + 1, o); break; } Sig s; const u8 *r = fila(A, TMem, tk & 0xffffff); Ctx pc = {NULL, NULL, 0, 0}; if ((g_(r, A->cMRP) & 7) == 4) pc = ctx_t(tok_tipo(A, 0x1b000000 | g_(r, A->cMRP) >> 3, &cx)); leer_sig(A, blob(A, g_(r + A->cMRP + A->hs, A->hb), NULL), &pc, &s); falta(b); sp -= s.n; pi(di(sp)); break; } crear(q); break;
        case 0x29: falta("calli"); break; case 0x27: falta("jmp"); break;
        case 0x2a: { Mem z = mem(msig.ret); if (z.t) { int d = sp - 1; if (z.t == I) { if (sk[d].t == L) fm(LWZ, 3, gm(d) + 4); else { int s = gi(d, 3); mr(3, s); } } else if (z.t == F || z.t == D) { int s = gf(d, 1); if (z.t == F && sk[d].t == D) frsp(1, s); else fmr(1, s); } else if (z.t == L) { fm(LWZ, 3, gm(d)); fm(LWZ, 4, gm(d) + 4); } else { u32 n = TAM(msig.ret); fm(LWZ, 12, retoff); if (n > 32) { mr(3, 12); fm(ADDI, 4, gm(d)); li(5, n); bl_c(memmove); } else cpy(12, 0, 1, gm(d), n); } } sp = 0; muerto = true; if (i < ilsz) { fx[nfx].at = nc; fx[nfx++].il = ilsz; e(18u << 26); } break; }
        case 0x2b: case 0x38: bajar(); salto(18u << 26, i + (o == 0x2b ? (i32)(signed char)im[0] : (i32)tk)); muerto = true; break;
        case 0xdd: case 0xde: { u32 dst = i + (o == 0xde ? (i32)(signed char)im[0] : (i32)tk); sp = 0; for (int k = 1; k <= ncl; k++) if (cl[k].k == 2 && yo_il >= cl[k].t0 && yo_il < cl[k].t1 && !(dst >= cl[k].t0 && dst < cl[k].t1)) { poner_est(cl[k].esth); fx[nfx].at = nc; fx[nfx++].il = cl[k].h0; e(0x48000001); } poner_est(est_de(dst)); salto(18u << 26, dst); muerto = true; break; }
        case 0xdc: { int k = 1; while (k <= ncl && !(yo_il >= cl[k].h0 && yo_il < cl[k].h1 && cl[k].k & 6)) k++; fm(LWZ, 0, cl[k].ret); DF(CMPI, 0, 0, 0); e(0x7C0803A6); e(19u << 26 | 4 << 21 | 2 << 16 | 16 << 1); fm(LWZ, 3, cl[k].exc); li(4, k); bl_c(rt_seguir); sp = 0; muerto = true; break; }
        case 0x2c: case 0x2d: case 0x39: case 0x3a: {
            u32 dst = i + (o < 0x38 ? (i32)(signed char)im[0] : (i32)tk); int d = sp - 1; bool si = o == 0x2d || o == 0x3a;
            if (sk[d].loc == CTE) { bool va = (sk[d].v != 0) == si; sp--; if (va) { bajar(); salto(18u << 26, dst); muerto = true; } break; }
            for (int k = 0; k < d; k++) casa(k); if (sk[d].t == L) { fm(LWZ, 0, gm(d)); fm(LWZ, 12, gm(d) + 4); XF(0, 0, 12, 444); DF(CMPI, 0, 0, 0); } else { int x = gi(d, 11); DF(CMPI, 0, x, 0); } sp--; bc(si ? 4 : 12, 2, dst); break; }
        case 0x2e ... 0x37: case 0x3b ... 0x44: {
            int k = o < 0x38 ? o - 0x2e : o - 0x3b; u32 dst = i + (o < 0x38 ? (i32)(signed char)im[0] : (i32)tk); bool ff = fl(sp - 2), un = k >= 5; for (int z = 0; z < sp - 2; z++) casa(z); cmp(un); int bo = 12, bi = 2;
            /* beq bge bgt ble blt bne.un bge.un bgt.un ble.un blt.un */
            switch (k) { case 0: break; case 5: bo = 4; break; case 2: bi = 1; break; case 7: bi = 1; if (ff) cror(1, 1, 3); break; case 4: bi = 0; break; case 9: bi = 0; if (ff) cror(0, 0, 3); break;
                case 1: if (ff) { cror(1, 1, 2); bi = 1; } else { bo = 4; bi = 0; } break; case 6: bo = 4; bi = 0; break; case 3: if (ff) { cror(0, 0, 2); bi = 0; } else { bo = 4; bi = 1; } break; case 8: bo = 4; bi = 1; break; }
            sp -= 2; bc(bo, bi, dst); break; }
        case 0x45: { u32 n = L32(im); u32 fin = i + 4 + 4 * n; for (int k = 0; k < sp - 1; k++) casa(k); int x = gi(sp - 1, 11); if (x == 0) { mr(11, 0); x = 11; } sp--; li(0, n); XF(0, x, 0, 32); u32 tb = dato(4 * n, 4); e(16u << 26 | 4 << 21 | 0 << 16 | 24); RLW(11, x, 2, 0, 29); DF(ADDIS, 11, 11, (tb + 0x8000) >> 16); DF(LWZ, 12, 11, tb); e(0x7D8903A6); e(0x4E800420); if (nsw + n > 4090) { grande = 1; return false; } for (u32 k = 0; k < n; k++) { u32 dst = fin + L32(il + i + 4 + 4 * k); anotar(dst); sws[nsw].tabla = tb + 4 * k; sws[nsw++].il = dst; } i = fin; break; }
        case 0x46 ... 0x50: { static const u8 k[] = {E_I1, E_U1, E_I2, E_U2, E_I4, E_U4, E_I8, E_I, E_R4, E_R8, E_OBJ}; int x = gi(sp - 1, 11); sp--; cargar_mem(prim[k[o - 0x46]], x, 0); break; }
        case 0x51 ... 0x57: case 0xdf: { static const u8 k[] = {E_OBJ, E_I1, E_I2, E_I4, E_I8, E_R4, E_R8}; int x = gi(sp - 2, 12); guardar_mem(prim[o == 0xdf ? E_I : k[o - 0x51]], x, 0, sp - 1); sp -= 2; break; }
        case 0x58 ... 0x61: bin(o); break; case 0x62 ... 0x64: correr(o); break; case 0xd6: case 0xd7: bin_ov(0x58, o & 1); break; case 0xd8: case 0xd9: bin_ov(0x5a, o & 1); break; case 0xda: case 0xdb: bin_ov(0x59, o & 1); break;
        case 0x65: { int d = sp - 1; if (sk[d].t == L) { u32 z = gm(d); fm(LWZ, 3, z); fm(LWZ, 4, z + 4); DF(8, 4, 4, 0); XF(3, 3, 0, 200); sp--; z = so(sp, 8); fm(STW, 3, z); fm(STW, 4, z + 4); pl(); } else if (fl(d)) { int t = sk[d].t, s = gf(d, 0), r = df(d); e(63u << 26 | r << 21 | s << 11 | 40 << 1); sp--; pf(r, t); } else { int s = gi(d, 11), r = di(d); XF(r, s, 0, 104); sp--; pi(r); } break; }
        case 0x66: { int d = sp - 1; if (sk[d].t == L) { u32 z = gm(d); fm(LWZ, 3, z); fm(LWZ, 4, z + 4); XF(3, 3, 3, 124); XF(4, 4, 4, 124); sp--; z = so(sp, 8); fm(STW, 3, z); fm(STW, 4, z + 4); pl(); } else { int s = gi(d, 11), r = di(d); XF(s, r, s, 124); sp--; pi(r); } break; }
        case 0x67: convertir(E_I1); break; case 0x68: convertir(E_I2); break; case 0x69: convertir(E_I4); break; case 0x6a: convertir(E_I8); break; case 0x6b: convertir(E_R4); break; case 0x6c: convertir(E_R8); break; case 0x6d: convertir(E_U4); break; case 0x6e: convertir(E_U8); break;
        case 0x76: { int d = sp - 1; if (sk[d].t == I) { int s = gi(d, 11); sp--; i2f(s, D, false); } else if (sk[d].t == L) { u32 z = gm(d); fm(LWZ, 3, z); fm(LWZ, 4, z + 4); bl_c(rt_ul2d); sp--; int r = df(sp); fmr(r, 1); pf(r, D); } break; }
        case 0x82 ... 0x8b: { static const u8 k[] = {E_I1, E_I2, E_I4, E_I8, E_U1, E_U2, E_U4, E_U8, E_I, E_U}; conv_ov(k[o - 0x82], true); break; } case 0xb3 ... 0xba: { static const u8 k[] = {E_I1, E_U1, E_I2, E_U2, E_I4, E_U4, E_I8, E_U8}; conv_ov(k[o - 0xb3], false); break; }
        case 0xd1: convertir(E_U2); break; case 0xd2: convertir(E_U1); break; case 0xd3: convertir(E_I); break; case 0xd4: conv_ov(E_I, false); break; case 0xd5: conv_ov(E_U, false); break; case 0xe0: convertir(E_U); break;
        case 0x70: { y = ttip(tk); Mem z = mem(y); int d = gi(sp - 2, 12); if (con_refs(y)) avisar_varias(d, 0, z.t == V ? TAM(y) : z.sz); int x = gi(sp - 1, 11); if (x == 0) x = 11; cpy(d, 0, x, 0, z.t == V ? TAM(y) : z.sz); sp -= 2; break; }
        case 0x71: { y = ttip(tk); int x = gi(sp - 1, 11); sp--; cargar_mem(y, x, 0); break; } case 0x81: { y = ttip(tk); int x = gi(sp - 2, 12); guardar_mem(y, x, 0, sp - 1); sp -= 2; break; }
        case 0x72: { int d = di(sp); lia(d, literal(A, tk)); pi(d); break; }
        case 0x74: case 0x75: { y = ttip(tk); int x = gi(sp - 1, 3); mr(3, x); if (y->k == E_VT && y->nargs == 1 && y->a == asms[0] && !strcmp(td_nombre(y->a, y->row), "Nullable`1")) y = y->args[0]; lia(4, usar_desc(y)); bl_c(o == 0x74 ? rt_castear : rt_es); sp--; int d = di(sp); mr(d, 3); pi(d); break; }
        case 0x79: { y = ttip(tk); int x = gi(sp - 1, 3); mr(3, x); lia(4, usar_desc(y)); bl_c(rt_abrir); sp--; int d = di(sp); mr(d, 3); pi(d); break; }
        case 0xa5: { y = ttip(tk); disponer(y); if (es_ref(y)) { int x = gi(sp - 1, 3); mr(3, x); lia(4, usar_desc(y)); bl_c(rt_castear); sp--; int d = di(sp); mr(d, 3); pi(d); break; }
            if (y->k == E_VT && y->nargs == 1 && y->a == asms[0] && !strcmp(td_nombre(y->a, y->row), "Nullable`1")) { Tipo *x = y->args[0]; int s = gi(sp - 1, 11); u32 n = y->size, z = lugar(n); mr(3, s); li(0, 0); for (u32 k = 0; k < ALIN(n, 4); k += 4) fm(STW, 0, z + k); DF(CMPI, 0, 3, 0); int j = nc; e(16u << 26 | 12 << 21 | 2 << 16); lia(4, usar_desc(x)); bl_c(rt_abrir); li(0, 1); fm(STB, 0, z + y->off[0]); cpy(1, z + y->off[1], 3, 0, mem(x).t == V ? TAM(x) : mem(x).sz); c[j] |= (nc - j) * 4; sp--; cargar_mem(y, 1, z); break; }
            int x = gi(sp - 1, 3); mr(3, x); lia(4, usar_desc(y)); bl_c(rt_abrir); sp--; cargar_mem(y, 3, 0); break; }
        case 0x7a: { int x = gi(sp - 1, 3); mr(3, x); nulo(3); bl_c(rt_tirar); sp = 0; muerto = true; break; }
        case 0x7b: case 0x7c: {
            Tipo *t; if (!tok_campo(A, tk, &cx, &t, &f, &ft, &fa)) { falta("campo"); sp--; pi(di(sp)); break; }
            if (o == 0x7b && es_perezoso(t, f - t->fld0)) { int x = gi(sp - 1, 3); mr(3, x); bl_c(rt_perezoso); sp--; int d = di(sp); mr(d, 3); pi(d); break; } if (f_fl(fa, f) & 0x10) { sp--; goto est; } u32 of = t->off[f - t->fld0];
            if (campo_vago(t, f - t->fld0)) {
                bool mira = o == 0x7b && solo_mira(il, i, ilsz, stk, atras); Vago *v = vago(t, f - t->fld0, ft); if (getenv("VAGOS")) printf("VAGO %s %s en %s\n", f_nombre(fa, f), mira ? "mira" : "crea", nombre_met(yo, b));
                int x = gi(sp - 1, 3); mr(3, x); if (o == 0x7c) { casa(sp - 1); } lia(4, (u32)(uintptr_t)v); li(5, mira); bl_c(rt_vago); if (o == 0x7b) { sp--; int d = di(sp); mr(d, 3); pi(d); break; } }
            if (of == SIN_LUGAR) { int x = gi(sp - 1, 11); nulo(x); sp--; u32 dir = lugar_sin(t, f - t->fld0, ft, o == 0x7c); if (o == 0x7c) { int d = di(sp); lia(d, dir); pi(d); } else { lia(12, dir); cargar_mem(ft, 12, 0); } break; }
            if (sk[sp - 1].t == V) { u32 z = gm(sp - 1); sp--; if (mem(ft).t == V) { u32 n = TAM(ft); so(sp, n); fm(ADDI, 11, z); cpy(1, so(sp, n), 11, of, n); pv(ft); } else cargar_mem(ft, 1, z + of); break; }
            int x = gi(sp - 1, 11); if (sk[sp - 1].loc != VAR || sk[sp - 1].v != 0 || !msig.th) if (!t->vt) nulo(x); if (x == 0) mr(11, 0), x = 11; sp--; if (o == 0x7c) { int d = di(sp); DF(ADDI, d, x, of); pi(d); } else cargar_mem(ft, x, of); break; }
        case 0x7d: { Tipo *t; if (!tok_campo(A, tk, &cx, &t, &f, &ft, &fa)) { falta("campo"); sp -= 2; break; } if (f_fl(fa, f) & 0x10) { sk[sp - 2] = sk[sp - 1]; casa(sp - 2); sp--; goto est2; } int x = gi(sp - 2, 12); if (!t->vt) nulo(x); if (t->off[f - t->fld0] != SIN_LUGAR && !(en_ctor(yo, t) && campo_vago(t, f - t->fld0))) guardar_mem(ft, x, t->off[f - t->fld0], sp - 1); sp -= 2; break; }
        case 0x7e: case 0x7f: { Tipo *t; if (!tok_campo(A, tk, &cx, &t, &f, &ft, &fa)) { falta("campo estatico"); pi(di(sp)); break; }
            est:; Tipo *te; tok_campo(A, tk, &cx, &te, &f, &ft, &fa); asegurar(te, true); u32 dir = estatico(te, f - te->fld0, ft); if (o == 0x7f || o == 0x7c) { int d = di(sp); lia(d, dir); pi(d); } else { DF(ADDIS, 12, 0, (dir + 0x8000) >> 16); if (mem(ft).t == V || mem(ft).t == L) { DF(ADDI, 12, 12, dir); cargar_mem(ft, 12, 0); } else { Mem z = mem(ft); u32 lo = dir & 0xffff; if (z.t == I) { int r = di(sp); if (z.sz == 1) { DF(LBZ, r, 12, lo); if (z.sg) XF(r, r, 0, 954); } else DF(z.sz == 2 ? (z.sg ? LHA : LHZ) : LWZ, r, 12, lo); pi(r); } else { int r = df(sp); DF(z.t == D ? LFD : LFS, r, 12, lo); pf(r, z.t); } } } break; }
        case 0x80: { est2:; Tipo *t; if (!tok_campo(A, tk, &cx, &t, &f, &ft, &fa)) { falta("campo estatico"); sp--; break; } asegurar(t, true); u32 dir = estatico(t, f - t->fld0, ft); DF(ADDIS, 12, 0, (dir + 0x8000) >> 16); DF(ADDI, 12, 12, dir); guardar_mem_(ft, 12, 0, sp - 1, false); /* los estaticos son raices: se miran enteros al empezar a marcar */ sp--; break; }
        case 0x8c: y = ttip(tk); if (!es_ref(y)) { if (caja_mirada(il, i, ilsz) && !(y->k == E_VT && y->nargs == 1 && y->a == asms[0] && !strcmp(td_nombre(y->a, y->row), "Nullable`1"))) { sp--; cte(1); } else caja(y); } break;
        case 0x8d: { y = tipo_de(E_SZ, ttip(tk), 0); int x = sk[sp - 1].t == L ? (fm(LWZ, 4, gm(sp - 1) + 4), 4) : gi(sp - 1, 4); mr(4, x); construir(y); lia(3, usar_desc(y)); bl_c(rt_arreglo); sp--; int d = di(sp); mr(d, 3); pi(d); break; }
        case 0x8e: { int x = gi(sp - 1, 11); sp--; int d = di(sp); nulo(x); DF(LWZ, d, x, 8); pi(d); break; }
        case 0x8f: { y = ttip(tk); Mem z = mem(y); elem(sp - 2, sp - 1, z.t == V ? TAM(y) : z.sz); sp -= 2; int d = di(sp); DF(ADDI, d, 12, 24); pi(d); break; }
        case 0x90 ... 0x9a: { static const u8 k[] = {E_I1, E_U1, E_I2, E_U2, E_I4, E_U4, E_I8, E_I, E_R4, E_R8, E_OBJ}; y = prim[k[o - 0x90]]; elem(sp - 2, sp - 1, mem(y).sz); sp -= 2; cargar_mem(y, 12, 24); break; }
        case 0xa3: { y = ttip(tk); Mem z = mem(y); elem(sp - 2, sp - 1, z.t == V ? TAM(y) : z.sz); sp -= 2; cargar_mem(y, 12, 24); break; }
        case 0x9b ... 0xa2: { static const u8 k[] = {E_I, E_I1, E_I2, E_I4, E_I8, E_R4, E_R8, E_OBJ}; y = prim[k[o - 0x9b]]; elem(sp - 3, sp - 2, mem(y).sz); if (o == 0xa2 && sk[sp - 1].loc != CTE) { int x = gi(sp - 3, 3); mr(4, 12); mr(3, x); x = gi(sp - 1, 5); mr(5, x); bl_c(rt_poner); } else guardar_mem(y, 12, 24, sp - 1); sp -= 3; break; }
        case 0xa4: { y = ttip(tk); Mem z = mem(y); elem(sp - 3, sp - 2, z.t == V ? TAM(y) : z.sz); guardar_mem(y, 12, 24, sp - 1); sp -= 3; break; }
        case 0xd0: { int d; if (tk >> 24 == 4 || tk >> 24 == 0x0a) { Tipo *t; if (!tok_campo(A, tk, &cx, &t, &f, &ft, &fa)) { falta("ldtoken"); pi(di(sp)); break; } u32 dir = estatico(t, f - t->fld0, ft); (void)d; u32 s = so(sp, 8); lia(0, dir); fm(STW, 0, s); pv(por_nombre("System.RuntimeFieldHandle")); break; } if (tk >> 24 == 6 || tk >> 24 == 0x2b) { falta("ldtoken metodo"); pi(di(sp)); break; } Tipo *ft_ = ttip(tk); ver_ficha(yo, ft_); u32 ds = usar_desc(ft_); u32 s = so(sp, 8); li(0, (i32)ds >> 31); fm(STW, 0, s); lia(12, ds); fm(STW, 12, s + 4); pl(); break; }
        case 0xf1: { int x = gi(sp - 1, 11); sp--; int d = di(sp); DF(LWZ, d, x, 16); pi(d); break; }      /* lista de un delegado */
        case 0xc3: break; default: sprintf(b, "instruccion %02x", o); falta(b); muerto = true; sp = 0; break;
        }
    }
    at[ilsz] = nc; return true;
}
/* ---- entrada y salida del metodo, y su lugar definitivo ---- */
Lista punteros;
static void poner(Metodo *m) {      /* coloca c[0..nc) */
    if (ncod + nc * 4 > capborr) morir("no alcanza el lugar para el codigo"); u32 base = (u32)(uintptr_t)cod + ncod; for (u32 i = 0; i < nc; i++) *CODP(base + i * 4) = c[i]; ncod += nc * 4; m->dir = base; m->est = 2; m->tamcod = nc * 4;
    for (int i = 0; i < nrel; i++) { u32 *w = CODP(base + rel[i].at * 4), yo_ = base + rel[i].at * 4; Metodo *q = rel[i].m; u32 d = q ? q->dir : rel[i].dir; if (d) *w = (*w & 0xFC000003) | ((d - yo_) & 0x3fffffc); else { *w = (*w & 0xFC000003) | (q->pend ? (q->pend - (u32)(uintptr_t)cod) : 0x3fffffc); q->pend = yo_; } }
    for (u32 p = m->pend; p;) { u32 *w = CODP(p), s = *w & 0x3fffffc; *w = (*w & 0xFC000003) | ((base - p) & 0x3fffffc); p = s == 0x3fffffc ? 0 : (u32)(uintptr_t)cod + s; } m->pend = 0;
}
static void ir_a(Metodo *q) { pedir_met(q); rel[nrel++] = (Rel){nc, q, 0}; e(0x48000000); }
static void pieza(Metodo *m, Pieza *z) {      /* cuerpo de un extern de Cambios.dll */
    if (!z->t || z->que < 6 && !z->hay) { falta(z->nombre); poner(m); return; } Tipo *t = z->t;
    if (z->que == 6) { lia(4, usar_desc(t)); rel[nrel++] = (Rel){nc, NULL, (u32)(uintptr_t)rt_es}; e(0x48000000); }
    else if (z->que == 5) { if (z->est) { Metodo *g = guarda(t); if (g) { e(0x7C0802A6); DF(STW, 0, 1, 4); DF(37, 1, 1, -16); bl_m(g); DF(LWZ, 0, 1, 20); DF(ADDI, 1, 1, 16); e(0x7C0803A6); } lia(3, estatico(t, z->campo, tipo_campo(t, t->fld0 + z->campo))); } else { nulo(3); if (t->off[z->campo] == SIN_LUGAR) lia(3, lugar_sin(t, z->campo, tipo_campo(t, t->fld0 + z->campo), true)); else DF(ADDI, 3, 3, t->off[z->campo]); } e(0x4E800020); }
    else if (z->que == 4) { construir(t); e(0x7C0802A6); DF(STW, 0, 1, 4); DF(37, 1, 1, -64); for (int k = 0; k < 7; k++) DF(STW, 3 + k, 1, 16 + 4 * k); lia(3, usar_desc(t)); bl_c(rt_nuevo); DF(STW, 3, 1, 48); for (int k = 0; k < 7; k++) DF(LWZ, 4 + k, 1, 16 + 4 * k); bl_m(z->m); DF(LWZ, 3, 1, 48); DF(LWZ, 0, 1, 68); DF(ADDI, 1, 1, 64); e(0x7C0803A6); e(0x4E800020); }
    else { Metodo *q = z->m; Metodo *g = q->fl & MF_STATIC ? guarda(q->t) : NULL; if (g && !q->t->bfi) { e(0x7C0802A6); DF(STW, 0, 1, 4); DF(37, 1, 1, -80); for (int k = 0; k < 8; k++) DF(STW, 3 + k, 1, 8 + 4 * k); for (int k = 0; k < 4; k++) DF(STFD, 1 + k, 1, 40 + 8 * k); bl_m(g); for (int k = 0; k < 8; k++) DF(LWZ, 3 + k, 1, 8 + 4 * k); for (int k = 0; k < 4; k++) DF(LFD, 1 + k, 1, 40 + 8 * k); DF(LWZ, 0, 1, 84); DF(ADDI, 1, 1, 80); e(0x7C0803A6); }
        if (z->que == 2 && q->fl & MF_VIRTUAL && !q->t->vt) { Sig s; sig_met(q, &s); int r = mem(s.ret).t == V ? 4 : 3; pedir_virtual(q); nulo(r); DF(LWZ, 12, r, 0); if (q->t->itf || q->nma) { li(11, num_ifc(q) * 8); rel[nrel++] = (Rel){nc, NULL, (u32)(uintptr_t)rt_salto_ifc}; e(0x48000000); poner(m); return; } tabla_virtual(q->t); DF(LWZ, 12, 12, D_VT + 4 * q->slot); e(0x7D8903A6); e(0x4E800420); } else ir_a(q); }
    poner(m);
}
bool traducir(Metodo *m) {
    if (!c) { c = pedir(4 * MAXC); cu_ = pedir(4 * MAXC); rel = pedir(65536 * sizeof *rel); r2 = pedir(65536 * sizeof *r2); fx = pedir(30000 * sizeof *fx); }
    char b[4096]; nc = nrel = 0; yo = m;
    if (m->var == M_CAJA) { Metodo *q = metodo(m->a, m->row, m->t, m->ma, m->nma, 0); Sig s; sig_met(q, &s); int r = mem(s.ret).t == V ? 4 : 3; DF(ADDI, r, r, 8); pedir_met(q); rel[nrel++] = (Rel){nc, q, 0}; e(0x48000000); poner(m); return true; }
    if (m->var == M_GUARDA) { Metodo *q = met_nombre(m->t, ".cctor", 0); u32 f = dato(4, 4); lmem(LWZ, 0, f, 12); DF(CMPI, 0, 0, 0); e(0x4C820020); e(0x7C0802A6); DF(STW, 0, 1, 4); DF(37, 1, 1, -16); li(0, 1); DF(STW, 0, 12, f); bl_m(q); DF(LWZ, 0, 1, 20); DF(ADDI, 1, 1, 16); e(0x7C0803A6); e(0x4E800020); poner(m); return true; }
    if (m->var == M_TOPE) {
        u32 k = m->id, q = k >> 30, b = k >> 16 & 31, o = k & 0xffff;
        if (q == 1) { if (b != 12 || o) DF(ADDI, 12, b, o); mr(11, k >> 21 & 31); ir_a(aviso_fin(AV_UNA)); } else if (q == 2) { DF(ADDI, 11, b, o); li(0, m->ifc); ir_a(aviso_fin(AV_VARIAS)); }
        else { if (o == AV_UNA) DF(STW, 11, 12, 0); e(0x4E800020); XF(o, o, o, 444); } /* lo ultimo no se ejecuta: que no se junte con otro metodo igual */
        poner(m); return true;
    }
    Pieza z; if (pieza_de(m, &z)) { pieza(m, &z); return true; }
    if (m->var == M_COMUN || m->var == M_LIBRE) { Metodo *q = cambio_de(m); if (q) { if (m->var == M_LIBRE) { Sig s; sig_met(m, &s); int r = mem(s.ret).t == V ? 4 : 3; for (int k = 0; k < s.n && r < 10; k++, r++) mr(r, r + 1); } ir_a(q); poner(m); return true; } }
    if (m->var != M_VARIOS && es_nativo(m)) {
        bool mon = false; nombre_met(m, b); void *f = nativo(b, &mon); if (f) { if (m->var == M_LIBRE) { Sig s; sig_met(m, &s); int r = mem(s.ret).t == V ? 4 : 3; for (int k = 0; k < s.n && r < 10; k++, r++) mr(r, r + 1); rel[nrel++] = (Rel){nc, NULL, (u32)(uintptr_t)f}; e(0x48000000); poner(m); return true; }
            m->dir = (u32)(uintptr_t)f; m->est = 2; for (u32 p = m->pend; p;) { u32 *w = CODP(p), s = *w & 0x3fffffc; *w = (*w & 0xFC000003) | ((m->dir - p) & 0x3fffffc); p = s == 0x3fffffc ? 0 : (u32)(uintptr_t)cod + s; } m->pend = 0; return true; }
        falta(b); poner(m); return true;
    }
    A = m->a; cx = ctx_m(m); area = 72; largos = 0; u32 dat0 = ndat;
    for (int k = 0;; k++) { grande = 0; bool ok = cuerpo(); if (!ok || grande || k > 4) { nombre_met(m, b); nc = nrel = 0; grande = 0; char *s = malloc(4200); sprintf(s, "metodo demasiado grande: %s", b); falta(s); free(s); poner(m); return false; }
        if (maxsal > area + 8) { area = ALIN(maxsal, 8); continue; } bool lejos = false; for (int i = 0; i < nfx && !lejos; i++) { int d = ((int)at[fx[i].il] - fx[i].at) * 4; if ((c[fx[i].at] >> 26) == 16 && (d > 32000 || d < -32000)) lejos = true; } if (lejos) { largos = 1; continue; } break; }
    (void)dat0;
    for (int i = 0; i < nfx; i++) { int d = ((int)at[fx[i].il] - fx[i].at) * 4; u32 *w = c + fx[i].at; if (*w >> 26 == 16) *w |= d & 0xfffc; else *w |= d & 0x3fffffc; }
    /* entrada */
    int nb = nc, ni = 32 - minI, nf = 32 - minF; memcpy(cu_, c, nb * 4); u32 cuerpo_sz = ALIN(fsz, 8), of = cuerpo_sz, oi = of + 8 * nf, total = ALIN(oi + 4 * ni, 16); nc = 0;
    int nr2 = nrel; memcpy(r2, rel, nrel * sizeof *rel); nrel = 0; if (total > 32700) { falta("marco muy grande"); poner(m); return false; }
    e(0x7C0802A6); DF(37, 1, 1, -(int)total); DF(STW, 0, 1, total + 4); if (ni == 1) DF(STW, 31, 1, oi); else if (ni) DF(STMW, minI, 1, oi); for (int k = 0; k < nf; k++) DF(STFD, minF + k, 1, of + 8 * k);
    { int r = 3, f = 1; u32 ov = total + 8; bool vr = mem(msig.ret).t == V; if (vr) { DF(STW, 3, 1, retoff); r++; } if (m->var == M_LIBRE) r++;
        for (int k = 0; k < narg; k++) { Var *v = var + k; bool uso = v->usos; Mem y = mem(v->ty);
            if (y.t == I) { int q; if (r <= 10) q = r++; else { q = 0; if (uso) DF(LWZ, 0, 1, ov); ov += 4; } if (uso) { if (v->reg) mr(v->reg, q); else DF(y.sz == 1 ? STB : y.sz == 2 ? STH : STW, q, 1, v->off); } }
            else if (y.t == F || y.t == D) { int q; if (f <= 8) q = f++; else { q = 0; if (y.t == D) ov = ALIN(ov, 8); DF(y.t == D ? LFD : LFS, 0, 1, ov); ov += y.t == D ? 8 : 4; } if (uso) { if (v->reg) fmr(v->reg, q); else DF(y.t == D ? STFD : STFS, q, 1, v->off); } }
            else if (y.t == L) { if (!(r & 1)) r++; if (r <= 9) { DF(STW, r, 1, v->off); DF(STW, r + 1, 1, v->off + 4); r += 2; } else { r = 11; ov = ALIN(ov, 8); DF(LWZ, 0, 1, ov); DF(STW, 0, 1, v->off); DF(LWZ, 0, 1, ov + 4); DF(STW, 0, 1, v->off + 4); ov += 8; } }
            else { int q; if (r <= 10) q = r++; else { q = 11; DF(LWZ, 11, 1, ov); ov += 4; } if (uso) { u32 n = ALIN(TAM(v->ty), 1), z = 0; for (; z + 4 <= n; z += 4) { DF(LWZ, 0, q, z); DF(STW, 0, 1, v->off + z); } for (; z < n; z++) { DF(LBZ, 0, q, z); DF(STB, 0, 1, v->off + z); } } } } }
    u32 tab = 0; if (ncl) { tab = dato(4 + 20 * ncl, 4); lmem(LWZ, 0, (u32)(uintptr_t)&cadena, 11); DF(STW, 0, 1, eho); DF(STW, 1, 1, eho + 4); lia(0, 0); nc -= 2; lia(12, tab); DF(STW, 12, 1, eho + 8); li(0, 0); DF(STW, 0, 1, eho + 12); DF(ADDI, 0, 1, eho); DF(STW, 0, 11, (u32)(uintptr_t)&cadena); }
    int pre = nc; if (nc + nb + 80 > MAXC) morir("metodo enorme"); memcpy(c + nc, cu_, nb * 4); nc += nb; for (int i = 0; i < nr2; i++) { r2[i].at += pre; rel[nrel++] = r2[i]; }
    if (ncl) { DF(LWZ, 0, 1, eho); DF(ADDIS, 11, 0, ((u32)(uintptr_t)&cadena + 0x8000) >> 16); DF(STW, 0, 11, (u32)(uintptr_t)&cadena); }
    DF(LWZ, 0, 1, total + 4); for (int k = 0; k < nf; k++) DF(LFD, minF + k, 1, of + 8 * k); if (ni == 1) DF(LWZ, 31, 1, oi); else if (ni) DF(LMW, minI, 1, oi); e(0x7C0803A6); DF(ADDI, 1, 1, total); e(0x4E800020);
    poner(m); u32 b0 = m->dir + pre * 4;
    for (int i = 0; i < nsw; i++) { p32(sws[i].tabla, b0 + at[sws[i].il] * 4); sumar(&punteros, (void *)(uintptr_t)sws[i].tabla); }
    if (ncl) { p32(tab, ncl); for (int k = 1; k <= ncl; k++) { u32 q = tab + 4 + 20 * (k - 1); p32(q, cl[k].k); p32(q + 4, cl[k].k == 0 ? usar_desc(cl[k].ty) : cl[k].k == 1 ? b0 + at[cl[k].f] * 4 : 0); p32(q + 8, b0 + at[cl[k].h0] * 4); sumar(&punteros, (void *)(uintptr_t)(q + 8)); if (cl[k].k == 1) sumar(&punteros, (void *)(uintptr_t)(q + 4)); p32(q + 12, cl[k].sig); p32(q + 16, cl[k].esth); } }
    return true;
}
