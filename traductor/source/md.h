/* Traductor propio de IL a PowerPC. Metadatos de los .dll (ECMA-335) y tipos. */
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
void *z_malloc(size_t), *z_calloc(size_t, size_t), *z_realloc(void *, size_t); void z_free(void *); void zona(void *, size_t); size_t zona_usada(void);      /* zona.c */
#define malloc z_malloc
#define calloc z_calloc
#define realloc z_realloc
#define free z_free
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64; typedef int32_t i32; typedef int64_t i64;
#define L16(p) ((u32)(p)[0] | (u32)(p)[1] << 8)
#define L32(p) (L16(p) | L16((p) + 2) << 16)
#define ALIN(v, a) (((v) + (a) - 1) & ~((u32)(a) - 1))
void morir(const char *f, ...) __attribute__((noreturn));
void *pedir(size_t n);              /* memoria en cero que vive hasta el final */
extern size_t pedido;

enum { TMod, TRef, TDef, TFldP, TFld, TMetP, TMet, TParP, TPar, TIfc, TMem, TCon, TCus, TMar, TSec, TLay, TFLay, TSig, TEvM, TEvP, TEv, TPrM, TPrP, TPr, TSem, TImp, TModR, TSpec, TIMap, TRva, TNest = 0x29, TGPar, TMSpec, TGCon };
typedef struct Tipo Tipo; typedef struct Metodo Metodo; typedef struct Asm Asm;
struct Asm {
    char nombre[64]; u32 num, entrada; FILE *f; u8 *md; int nsec; struct { u32 va, sz, raw; } sec[16];
    u8 hs, hg, hb; u32 rows[64]; u16 rsz[64]; u8 *tab[64], *strs, *blob, *us;
    u8 cTDR, cRes, cMRP, cHasC, cCusT, cHasA, cMar, cDecl, cSem, cMDR, cFwd, cImpl, cTM;
    Tipo **def; u32 *ref; u32 *padre; u32 *mdueno; u32 *mref; u32 *implde, *ifcde; Metodo **msimple; u32 *cadena;
};
/* k: codigo de elemento de ECMA */
enum { E_VOID = 1, E_BOOL, E_CHAR, E_I1, E_U1, E_I2, E_U2, E_I4, E_U4, E_I8, E_U8, E_R4, E_R8, E_STR, E_PTR, E_REF, E_VT, E_CLASS, E_VAR, E_ARR, E_GI, E_TR, E_I = 0x18, E_U, E_FN = 0x1b, E_OBJ, E_SZ, E_MVAR };
struct Tipo {
    u8 k, rank, vt, en, itf, abierto, deleg, lay, vtl, usado, hecho, bfi, prec; u16 nargs, nifs, nvt;
    u32 row, id, hash; Asm *a; Tipo *el, *sig, *base, *ar; Tipo **args, **ifs; Metodo **vt_;
    u32 size, al; u32 *off, fld0, nfld; u16 *refs; u16 nrefs;       /* refs: lugares con referencias, dentro del valor */
    u32 desc; bool conguarda, constr, blanco; Metodo *mguarda; void *extra; u32 *est; struct Rel_ *rel;
};
typedef struct { Tipo **t, **m; u16 nt, nm; } Ctx;
#define SIN_LUGAR 0xffffffffu   /* off de un campo que no se guarda (ver cambios.c) */
bool con_cambios(Asm *a); int campo_sin(Tipo *t, u32 campo); bool campo_vago(Tipo *t, u32 campo);
/* var: 0 comun; M_CAJA entra con el valor en su caja; M_LIBRE estatico con un primer dato de sobra; otros, armados por el traductor */
enum { M_COMUN, M_CAJA, M_LIBRE, M_GUARDA, M_VARIOS, M_SINT, M_ANTES, M_TOPE };
struct Metodo { Asm *a; u32 row; Tipo *t; Tipo **ma; u8 nma, var, est, llamado; u16 slot, fl; u32 dir, pend, id, ifc, ref, tamcod; Metodo *sig, *cola; };

extern Asm *asms[32]; extern int nasm; extern Tipo *prim[32]; extern u32 ntipos;
Asm *cargar(const char *ruta);
void leer_il(Asm *a, u32 rva, void *to, u32 n);
static inline u32 g_(const u8 *p, int n) { return n == 2 ? L16(p) : L32(p); }
static inline const u8 *fila(Asm *a, int t, u32 i) { return a->tab[t] + (i - 1) * a->rsz[t]; }
static inline int ix(Asm *a, int t) { return a->rows[t] > 0xffff ? 4 : 2; }
u32 cu(const u8 **p);
const u8 *blob(Asm *a, u32 o, u32 *n);
static inline const char *txt(Asm *a, u32 o) { return (char *)a->strs + o; }
/* columnas usadas */
static inline u32 td_flags(Asm *a, u32 i) { return L32(fila(a, TDef, i)); }
static inline const char *td_nombre(Asm *a, u32 i) { return txt(a, g_(fila(a, TDef, i) + 4, a->hs)); }
static inline const char *td_ns(Asm *a, u32 i) { return txt(a, g_(fila(a, TDef, i) + 4 + a->hs, a->hs)); }
static inline u32 td_ext(Asm *a, u32 i) { return g_(fila(a, TDef, i) + 4 + 2 * a->hs, a->cTDR); }
static inline u32 td_fld(Asm *a, u32 i) { return i > a->rows[TDef] ? a->rows[TFld] + 1 : g_(fila(a, TDef, i) + 4 + 2 * a->hs + a->cTDR, ix(a, TFld)); }
static inline u32 td_met(Asm *a, u32 i) { return i > a->rows[TDef] ? a->rows[TMet] + 1 : g_(fila(a, TDef, i) + 4 + 2 * a->hs + a->cTDR + ix(a, TFld), ix(a, TMet)); }
static inline u32 m_rva(Asm *a, u32 i) { return L32(fila(a, TMet, i)); }
static inline u32 m_impl(Asm *a, u32 i) { return L16(fila(a, TMet, i) + 4); }
static inline u32 m_fl(Asm *a, u32 i) { return L16(fila(a, TMet, i) + 6); }
static inline const char *m_nombre(Asm *a, u32 i) { return txt(a, g_(fila(a, TMet, i) + 8, a->hs)); }
static inline u32 m_sig(Asm *a, u32 i) { return g_(fila(a, TMet, i) + 8 + a->hs, a->hb); }
static inline u32 f_fl(Asm *a, u32 i) { return L16(fila(a, TFld, i)); }
static inline const char *f_nombre(Asm *a, u32 i) { return txt(a, g_(fila(a, TFld, i) + 2, a->hs)); }
static inline u32 f_sig(Asm *a, u32 i) { return g_(fila(a, TFld, i) + 2 + a->hs, a->hb); }
enum { MF_STATIC = 0x10, MF_VIRTUAL = 0x40, MF_NEWSLOT = 0x100, MF_ABSTRACT = 0x400 };

Tipo *tipo_def(Asm *a, u32 row);                      /* abierto si es generico */
Tipo *tipo_inst(Tipo *def, Tipo **args, int n);
Tipo *tipo_de(int k, Tipo *el, int rank);
Tipo *leer_tipo(Asm *a, const u8 **p, Ctx *c);
Tipo *tok_tipo(Asm *a, u32 tok, Ctx *c);
Tipo *cerrar(Tipo *t, Ctx *c);
Tipo *por_nombre(const char *full);                   /* NULL si no esta */
bool ref_nombre(Asm *a, u32 row, char *out);          /* nombre completo de un TypeRef, ya cambiado */
char *nombre_tipo(Tipo *t, char *out);                /* para mensajes */
char *nombre_met(Metodo *m, char *out);
Ctx ctx_t(Tipo *t); Ctx ctx_m(Metodo *m);
void disponer(Tipo *t);                               /* tamano, campos, base e interfaces */
void tabla_virtual(Tipo *t);
bool es_sub(Tipo *t, Tipo *de);                       /* t se puede usar como `de` */
Metodo *metodo(Asm *a, u32 row, Tipo *t, Tipo **ma, int nma, int var);
Metodo *buscar_met(Tipo *t, const char *n, Asm *sa, const u8 *sig, Ctx *sc, bool bases);
bool es_casilla(Tipo *t); bool es_perezoso(Tipo *t, u32 campo);
Metodo *met_nombre(Tipo *t, const char *n, int npar);
Metodo *impl_ifc(Tipo *t, Metodo *im);
Metodo *impl_virtual(Tipo *t, Metodo *m);
typedef struct { Tipo *ret, *par[64]; int n; bool th; int ngen; } Sig;
void leer_sig(Asm *a, const u8 *p, Ctx *c, Sig *s);
void sig_met(Metodo *m, Sig *s);
Metodo *tok_met(Asm *a, u32 tok, Ctx *c, char *falta);
bool tok_campo(Asm *a, u32 tok, Ctx *c, Tipo **t, u32 *i, Tipo **ft, Asm **fa);   /* i: fila en Field */
Tipo *tipo_campo(Tipo *t, u32 i);
static inline bool es_prim(Tipo *t) { return t->k >= E_BOOL && t->k <= E_R8 || t->k == E_I || t->k == E_U; }
static inline bool es_ref(Tipo *t) { return !t->vt && t->k != E_PTR && t->k != E_REF && t->k != E_FN && t->k != E_VOID; }
static inline Tipo *bajo(Tipo *t) { return t->en ? t->el : t; }   /* un enum es su numero */
u32 fila_de(Asm *a, int t, int col, int w, u32 v);       /* primera fila de una tabla ordenada cuya columna vale v */
