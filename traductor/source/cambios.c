/* Reemplazos propios de metodos del programa, por nombre. Estan en Cambios.dll (cambios/), que se escribe sin el programa a mano:
   [En("Tipo", "Metodo")]      static: va en lugar de ese metodo. Recibe primero el objeto, si el original no es estatico.
   [De("Tipo", "Metodo")]      extern: llama a ese metodo (si es virtual, al que corresponda al objeto).
   [Antes("Tipo", "Metodo")]   extern: llama al original de un metodo reemplazado.
   [Nuevo("Tipo")]             extern: crea un objeto con el constructor que recibe esos datos.
   [Campo("Tipo", "campo")]    extern ref: el lugar de un campo; recibe el objeto, o nada si es estatico.
   [Como("Tipo")]              extern: el mismo objeto si es de ese tipo, o null.
   [Sin("Tipo", "campo")]      en una clase: ese campo no ocupa lugar en los objetos. Se lee como cero y lo que se le escribe se pierde.
   [Sin("Tipo", "campo", "otro")]  igual, pero lo que se lee es el campo "otro" y lo que se escribe va ahi.
   [Vago("Tipo", "campo")]     en una clase: ese campo nace en null y su objeto se crea recien al pedirlo para algo mas que mirarlo; quien solo
                               mira ve uno vacio, comun a todos. El constructor del tipo tiene que darle un objeto recien hecho, sin datos.
   Con un tipo generico, el metodo propio lleva los mismos parametros de tipo, primero los de la clase. */
#include "trad.h"
enum { C_EN = 1, C_DE, C_ANTES, C_NUEVO, C_CAMPO, C_COMO };
typedef struct Cambio { struct Cambio *sig; const char *t, *n; u32 row; int npar; u8 que, usado; } Cambio;
static Asm *ca; typedef struct Sobra { struct Sobra *sig; const char *t, *n, *en; bool usado, vago; } Sobra; static Sobra *sobras;
static Cambio *de_fila[4096], *por_nom[256]; static bool leidos;
static u32 hs(const char *s) { u32 h = 2166136261u; for (; *s; s++) h = (h ^ (u8)*s) * 16777619u; return h >> 24 ^ (h & 255); }
static const char *texto(const u8 **p) { u32 n = cu(p); char *s = pedir(n + 1); memcpy(s, *p, n); *p += n; return s; }
static int parametros(Asm *a, u32 row) { const u8 *p = blob(a, m_sig(a, row), NULL); u32 c = cu(&p); if (c & 16) cu(&p); return cu(&p) + (c & 0x20 ? 1 : 0); }
static void leer_cambios(void) {
    leidos = true; for (int i = 1; i < nasm; i++) if (!strcmp(asms[i]->nombre, "Cambios")) ca = asms[i]; if (!ca) return;
    static const struct { const char *n; int q; } k[] = {{"EnAttribute", C_EN}, {"DeAttribute", C_DE}, {"AntesAttribute", C_ANTES}, {"NuevoAttribute", C_NUEVO}, {"CampoAttribute", C_CAMPO}, {"ComoAttribute", C_COMO}};
    for (u32 r = 1; r <= ca->rows[TCus]; r++) {
        const u8 *p = fila(ca, TCus, r); if ((g_(p, ca->cHasA) & 31) != 3) continue; u32 c = g_(p + ca->cHasA, ca->cCusT); if ((c & 7) != 2) continue; const char *n = NULL;
        for (u32 t = 1; t <= ca->rows[TDef]; t++) if (td_met(ca, t) <= c >> 3 && c >> 3 < td_met(ca, t + 1)) n = td_nombre(ca, t);
        bool vago = n && !strcmp(n, "VagoAttribute"); if (!n || !vago && strcmp(n, "SinAttribute")) continue; const u8 *b = blob(ca, g_(p + ca->cHasA + ca->cCusT, ca->hb), NULL) + 2; Sobra *x = pedir(sizeof *x); x->t = texto(&b); x->n = texto(&b); x->vago = vago; x->en = parametros(ca, c >> 3) > 3 ? texto(&b) : NULL; x->sig = sobras; sobras = x;
    }
    for (u32 i = 1; i <= ca->rows[TMet] && i < 4096; i++) for (u32 r = fila_de(ca, TCus, 0, ca->cHasA, i << 5); r && r <= ca->rows[TCus] && g_(fila(ca, TCus, r), ca->cHasA) == i << 5; r++) {
        const u8 *p = fila(ca, TCus, r); u32 c = g_(p + ca->cHasA, ca->cCusT); if ((c & 7) != 2) continue; const u8 *b = blob(ca, g_(p + ca->cHasA + ca->cCusT, ca->hb), NULL) + 2; const char *n = NULL;
        for (u32 t = 1; t <= ca->rows[TDef]; t++) if (td_met(ca, t) <= c >> 3 && c >> 3 < td_met(ca, t + 1)) n = td_nombre(ca, t);
        for (int j = 0; n && j < 6; j++) if (!strcmp(n, k[j].n)) { Cambio *x = pedir(sizeof *x); x->que = k[j].q; x->row = i; x->t = texto(&b); x->n = x->que == C_NUEVO ? ".ctor" : x->que == C_COMO ? "" : texto(&b); x->npar = parametros(ca, i); de_fila[i] = x; if (x->que == C_EN) { u32 h = hs(x->n); x->sig = por_nom[h]; por_nom[h] = x; } } }
}
/* Las bibliotecas propias no se tocan; el programa y las suyas si, esten antes o despues de Cambios.dll. */
static bool del_programa(Asm *a) { static const char *const p[] = {"Nucleo", "DolphinDotNet.Core", "MonoGame.Framework", "Cambios"}; if (a == asms[0] || a == ca) return false; static signed char ya[64]; if (a->num < 64 && ya[a->num]) return ya[a->num] > 0; bool si = true; for (int i = 0; i < 4; i++) si &= strcmp(a->nombre, p[i]) != 0; if (a->num < 64) ya[a->num] = si ? 1 : -1; return si; }
static bool mismo_tipo(Tipo *t, const char *n) { char b[4096]; nombre_tipo(t, b); size_t l = strlen(n); return !strncmp(b, n, l) && (!b[l] || b[l] == '[' && t->nargs); }
/* Si a es parte del programa y hay reemplazos. */
bool con_cambios(Asm *a) { if (!leidos) { bool hay = false; for (int i = 1; i < nasm; i++) hay |= !strcmp(asms[i]->nombre, "Cambios"); if (!hay) return false; leer_cambios(); } return ca && del_programa(a); }
/* 0: el campo ocupa su lugar; -1: no se guarda; otro numero: 1 + el campo que va en su lugar. */
int campo_sin(Tipo *t, u32 campo) {
    const char *n = f_nombre(t->a, t->fld0 + campo);
    for (Sobra *x = sobras; x; x = x->sig) if (!x->vago && !strcmp(x->n, n) && mismo_tipo(t, x->t)) {
        x->usado = true; if (!x->en) return -1; for (u32 i = 0; i < t->nfld; i++) if (!strcmp(f_nombre(t->a, t->fld0 + i), x->en)) return (int)i + 1;
        morir("Sin: no hay campo %s en %s", x->en, x->t); }
    return 0;
}
bool campo_vago(Tipo *t, u32 campo) {
    if (!con_cambios(t->a)) return false; const char *n = f_nombre(t->a, t->fld0 + campo);
    for (Sobra *x = sobras; x; x = x->sig) if (x->vago && !strcmp(x->n, n) && mismo_tipo(t, x->t)) return x->usado = true; return false;
}
/* El metodo propio que va en lugar de m, o NULL. */
Metodo *cambio_de(Metodo *m) {
    if (!leidos) leer_cambios(); if (!ca || !m->row || !del_programa(m->a)) return NULL; const char *n = m_nombre(m->a, m->row);
    for (Cambio *x = por_nom[hs(n)]; x; x = x->sig) if (!strcmp(x->n, n) && x->npar == parametros(m->a, m->row) && mismo_tipo(m->t, x->t)) {
        Tipo *ta[32]; int k = 0; for (int i = 0; i < m->t->nargs; i++) ta[k++] = m->t->args[i]; for (int i = 0; i < m->nma; i++) ta[k++] = m->ma[i];
        const u8 *p = blob(ca, m_sig(ca, x->row), NULL); int ng = cu(&p) & 16 ? (int)cu(&p) : 0; if (ng != k) continue; x->usado = 1; u32 lo = 1; while (td_met(ca, lo + 1) <= x->row) lo++; return metodo(ca, x->row, tipo_def(ca, lo), ta, ng, 0); }
    return NULL;
}
/* Que hay que armar para un extern de Cambios.dll. */
bool pieza_de(Metodo *m, Pieza *z) {
    if (!leidos) leer_cambios(); if (!ca || m->a != ca || !m->row || m->row >= 4096 || m->var) return false; Cambio *x = de_fila[m->row]; if (!x || x->que == C_EN) return false; memset(z, 0, sizeof *z); z->que = x->que; x->usado = 1; char b[4096]; snprintf(b, sizeof b, "%s::%s", x->t, x->n); z->nombre = b; char *s = pedir(strlen(b) + 1); strcpy(s, b); z->nombre = s;
    Tipo *t = por_nombre(x->t); if (!t) return true; int na = t->nargs; if (na) { if (m->nma < na) return true; t = tipo_inst(t, m->ma, na); } z->t = t; disponer(t);
    if (x->que == C_COMO) return true;
    if (x->que == C_CAMPO) { for (Tipo *u = t; u; u = u->base) { disponer(u); if (!u->a || !u->row) break; for (u32 i = 0; i < u->nfld; i++) if (!strcmp(f_nombre(u->a, u->fld0 + i), x->n)) { z->t = u; z->campo = i; z->hay = true; z->est = f_fl(u->a, u->fld0 + i) & 0x10; return true; } } return true; }
    /* metodo: mismo nombre y cantidad; si hay varios, los datos deben coincidir */
    Sig s1; sig_met(m, &s1); int nq = 0; for (Tipo *u = t; u && !z->m; u = u->base) { disponer(u); if (!u->a || !u->row) break; for (int pas = 0; pas < 2 && !z->m; pas++) for (u32 i = td_met(u->a, u->row), e = td_met(u->a, u->row + 1); i < e; i++) {
        if (strcmp(m_nombre(u->a, i), x->n)) continue; bool th = !(m_fl(u->a, i) & MF_STATIC); int np = parametros(u->a, i); if (np != x->npar + (x->que == C_NUEVO)) continue; int d = th && x->que != C_NUEVO; Metodo *q = metodo(u->a, i, u, m->ma + na, m->nma - na, x->que == C_ANTES ? M_ANTES : 0); if (m->nma == na && *blob(u->a, m_sig(u->a, i), NULL) & 16) continue;
        if (!pas) { Sig s2; sig_met(q, &s2); bool ok = true; for (int k = 0; k < s2.n && ok; k++) ok = s2.par[k] == s1.par[k + d]; if (!ok) { nq++; continue; } } else if (nq > 1) continue; z->m = q; z->hay = true; break; } }
    return true;
}
void informe_cambios(void) { if (!ca) return; int n = 0; for (u32 i = 1; i < 4096; i++) if (de_fila[i] && de_fila[i]->que == C_EN) { if (de_fila[i]->usado) n++; else printf("cambio sin usar: %s::%s\n", de_fila[i]->t, de_fila[i]->n); } for (Sobra *x = sobras; x; x = x->sig) if (!x->usado) printf("campo sin usar: %s::%s\n", x->t, x->n); printf("cambios propios puestos: %d\n", n); }
