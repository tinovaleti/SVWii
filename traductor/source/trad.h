#pragma once
#include "md.h"
/* Descripcion de un tipo en memoria: empieza igual que DndType (dnd_managed.h). */
typedef struct Desc Desc;
struct Desc { const char *nombre; const Desc *base; u32 tam; u16 nifs, z0; const Desc *const *ifs; u16 nrefs, al; const u32 *refs; u16 marcas, nvt; void *const *vt; u16 nmapa, clase; const void *mapa; const void *info;
    const u32 *itab; const Desc *el; u32 extra; void *v[]; };
enum { D_ARREGLO = 1, D_VALOR = 2, D_ENUM = 16, D_VARIOSDIM = 32 }; enum { D_ITAB = 48, D_EL = 52, D_EXTRA = 56, D_VT = 60 };
typedef struct { Desc *tipo; u32 gc; } Obj; typedef struct { Obj o; u32 n; u16 c[]; } Texto; typedef struct { Obj o; u32 n, tam; const Desc *el; u8 refs, rango, z[2]; u8 d[] __attribute__((aligned(8))); } Arr;
/* Marco de un metodo que atrapa excepciones. */
typedef struct Marco { struct Marco *ant; u32 sp; const u32 *tab; i32 est; } Marco;
typedef struct { void **v; u32 n, cap; } Lista; void sumar(Lista *l, void *x);
extern Lista cola, descs;                           /* metodos pedidos y tipos con descripcion, en orden */
extern u8 *cod_mas; extern u32 capborr;            /* antes de unir los metodos iguales el codigo puede no entrar en su lugar: lo que sobra va a un borrador aparte, con las direcciones que siguen */
#define CODP(dir) ({ u32 o_ = (dir) - (u32)(uintptr_t)cod; (u32 *)(o_ < capcod ? cod + o_ : cod_mas + (o_ - capcod)); })
extern u8 *cod, *dat; extern u32 ncod, ndat, capcod, capdat; extern u32 *raices; extern u32 nraices;
u32 dato(u32 n, u32 al); static inline void p32(u32 at, u32 v) { *(u32 *)(uintptr_t)at = v; }
void apuntar_dato(u32 at, Metodo *m);               /* cuando se conozca, la direccion de m va en at */
u32 ref_met(Metodo *m);                             /* lugar de datos con la direccion de m */
void pedir_met(Metodo *m); void pedir_virtual(Metodo *m); u32 num_ifc(Metodo *m);
u32 usar_desc(Tipo *t); void construir(Tipo *t); u32 literal(Asm *a, u32 tok); u32 estatico(Tipo *t, u32 campo, Tipo *ft); Metodo *guarda(Tipo *t);
bool traducir(Metodo *m); void *nativo(const char *n, bool *monton);
void traducir_todo(Metodo *entrada); void informe(void);
extern u32 nfaltan; void falta_aviso(const char *que, Metodo *en);
/* apoyo en C que llama el codigo traducido */
Obj *rt_nuevo(Desc *d); Arr *rt_arreglo(Desc *d, i32 n); Obj *rt_castear(Obj *o, Desc *d); Obj *rt_es(Obj *o, Desc *d); void *rt_abrir(Obj *o, Desc *d); void rt_tirar(Obj *o) __attribute__((noreturn)); void rt_seguir(Obj *o, u32 clausula) __attribute__((noreturn));
void rt_falta(const char *n) __attribute__((noreturn)); void *rt_buscar(Desc *d, u32 id); Arr *rt_arreglo_md(Desc *d, u32 rango, const i32 *dim);
i64 rt_div(i64 a, i64 b); i64 rt_mod(i64 a, i64 b); u64 rt_divu(u64 a, u64 b); u64 rt_modu(u64 a, u64 b); i64 rt_shl(i64 a, i32 n); i64 rt_shr(i64 a, i32 n); i64 rt_shru(i64 a, i32 n); double rt_l2d(i64 a); double rt_ul2d(u64 a); float rt_l2f(i64 a); i64 rt_d2l(double d); u64 rt_d2ul(double d); u32 rt_d2u(double d); double rt_fmod(double a, double b);
typedef struct DndTileLayout { const struct DndType *tile, *element; u32 id, properties, layer, sheet, index, blend; } DndTileLayout;
Obj *rt_clonar_caja(Obj *o); void *rt_casilla(Arr *a, i32 i, i32 j); Obj *rt_perezoso(Obj *o);
extern Marco *cadena; extern double k52, k52u; extern float kcero;
void rt_salto_ifc(void);
/* Avisos al recolector de que se va a pisar una referencia: ver "avisos" en gen.c. */
enum { AV_UNA, AV_VARIAS }; Metodo *aviso_fin(int cual); void rt_aviso_una(void); void rt_aviso_varias(void); extern u32 *rt_avisos[2]; void rt_marcando(bool si);
bool es_nativo(Metodo *m); void rt_abstracto(void); u32 texto_fijo(const u16 *c, u32 n); const char *rt_donde(u32 pc, char *b);
void rt_poner(Arr *a, Obj **donde, Obj *o); i64 rt_cuenta_ov(i64 a, i64 b, u32 que); i64 rt_conv_ov(i64 v, u32 que); i64 rt_conv_ovd(double v, u32 k);
extern u8 rt_monton[];      /* DndManagedHeap */
/* reflejo.c: lo que solo se llega a pedir por nombre, por typeof o desde un XML */
void ver_llamada(Metodo *en, Metodo *q); void ver_ficha(Metodo *en, Tipo *t);
bool reflejar(void);                                /* pide lo nuevo que haga falta; false si no aparecio nada */
void reflejar_fin(void);                            /* arma las tablas, con todas las direcciones ya conocidas */
u32 dato_texto(const char *s); u32 unico(const void *p, u32 n, u32 al);
u32 leer_cuerpo(Metodo *m, u8 **il);                /* copia el IL de un metodo; devuelve su largo */
/* cambios.c: metodos propios que van en lugar de otros */
typedef struct { int que; bool hay, est; Tipo *t; Metodo *m; u32 campo; const char *nombre; } Pieza;      /* que: 2 llamar, 3 original, 4 crear, 5 campo, 6 como */
Metodo *cambio_de(Metodo *m); bool pieza_de(Metodo *m, Pieza *z); void informe_cambios(void);
/* Campo que se crea al pedirlo. */
typedef struct { u32 off; void *que, *hace, **comun; } Vago; void vagos_fin(void);
void doblar(void); extern u32 doblados, doblado_bytes;      /* doblar.c: junta los metodos con el mismo codigo */
