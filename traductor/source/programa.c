/* Un programa traducido entero: armarlo, guardarlo, volver a leerlo y correrlo.
   Todo lo que hace falta para correr queda en dos bloques seguidos, codigo y datos, que valen solo en la misma direccion y con el mismo ejecutable. */
#include "trad.h"
#include "dnd_managed.h"
#include "programa.h"
typedef struct {
    u32 marca, suma, sello, cod, dat, ncod, ndat; u32 entrada, devuelve, con_datos; u32 falla, fallacon, noatrapada; Desc *texto, *bytes, *letras, *prim_[32]; u32 raices, nraices; const DndType *per_de; u32 per_campo; Desc *per_que; void *per_hace; DndTileLayout casillas; const Desc *const *genericos; u32 ngenericos;
    const DndType *const *tipos; u32 ntipos_; const char *version; const DndXmlPlan *const *xml; u32 nxml; const DndPlan *const *datos; u32 ndatos_;
    DndObject **const *jrefs; const DndPlayerRaw *jraw; void (*const *jini)(void); u32 njrefs, njraw, njini; u32 avisos[2];
} Cab;
#define CAB ((Cab *)dat)
extern DndTileLayout dnd_tile_layout; extern const DndType *dnd_lazy_owner; extern u32 dnd_lazy_field, rt_ngenericos; extern Desc *rt_que_perezoso; extern void *rt_hace_perezoso; extern const Desc *const *rt_genericos;
extern Desc *d_texto, *d_bytes, *d_letras, *d_prim[32]; extern void (*f_falla)(int), (*f_fallacon)(int, Texto *), (*f_noatrapada)(Obj *);
void rt_empezar(void *mem, u32 n, u32 *raices, u32 nr, void *base);
void programa_lugar(u8 *c, u32 nc, u8 *d, u32 nd) { cod = c; capcod = capborr = nc; cod_mas = NULL; dat = d; capdat = nd; }
void programa_borrador(u8 *b, u32 n) { cod_mas = b; capborr = capcod + n; }
void programa_traducir(int n, char **rutas, u32 sello) {
    ncod = ndat = 0; dato(sizeof(Cab), 8); memset(dat, 0, sizeof(Cab)); Asm *a = NULL; for (int i = 0; i < n; i++) a = cargar(rutas[i]);
    Tipo *in = por_nombre("System.Interno"); Metodo *f[3] = {met_nombre(in, "Falla", 1), met_nombre(in, "FallaCon", 2), met_nombre(in, "NoAtrapada", 1)}; for (int i = 0; i < 3; i++) pedir_met(f[i]);
    Tipo *b = tipo_de(E_SZ, prim[E_U1], 0), *l = tipo_de(E_SZ, prim[E_CHAR], 0); construir(prim[E_STR]); construir(b); construir(l); u32 dt = usar_desc(prim[E_STR]), db = usar_desc(b), dl = usar_desc(l);
    aviso_fin(AV_UNA); aviso_fin(AV_VARIAS); Metodo *m = tok_met(a, a->entrada, NULL, NULL); traducir_todo(m); for (int k = E_BOOL; k <= E_R8; k++) usar_desc(prim[k]); Sig s; sig_met(m, &s); u32 r = dato(4 * nraices + 4, 4); memcpy((void *)(uintptr_t)r, raices, 4 * nraices);
    Cab *c = CAB; for (int k = E_BOOL; k <= E_R8; k++) c->prim_[k] = (Desc *)(uintptr_t)prim[k]->desc; c->marca = 0x54524432; c->sello = sello; c->cod = (u32)(uintptr_t)cod; c->dat = (u32)(uintptr_t)dat; c->entrada = m->dir; c->devuelve = s.ret->k != E_VOID; c->con_datos = s.n; c->falla = f[0]->dir; c->fallacon = f[1]->dir; c->noatrapada = f[2]->dir;
    c->texto = (Desc *)(uintptr_t)dt; c->bytes = (Desc *)(uintptr_t)db; c->letras = (Desc *)(uintptr_t)dl; c->raices = r; c->nraices = nraices; c->tipos = dnd_program_types; c->ntipos_ = dnd_program_type_count; c->version = dnd_program_version; c->xml = dnd_xml_plans; c->nxml = dnd_xml_plan_count; c->datos = dnd_plans; c->ndatos_ = dnd_plan_count;
    c->jrefs = dnd_player_refs; c->jraw = dnd_player_raw; c->jini = dnd_player_starts; c->njrefs = dnd_player_ref_count; c->njraw = dnd_player_raw_count; c->njini = dnd_player_start_count; c->per_de = dnd_lazy_owner; c->per_campo = dnd_lazy_field; c->per_que = rt_que_perezoso; c->per_hace = rt_hace_perezoso; c->casillas = dnd_tile_layout; c->genericos = rt_genericos; c->ngenericos = rt_ngenericos;
    for (int k = 0; k < 2; k++) c->avisos[k] = aviso_fin(k)->dir; c->ncod = ncod; c->ndat = ndat;
}
/* En el archivo los datos ocupan un numero entero de sectores, para que el codigo se lea de un tiron. La suma avisa si la tarjeta devolvio otra cosa. */
#define SECTORES(n) (((n) + 511) & ~511u)
static u32 sumar_todo(const u32 *p, u32 n, u32 h) { for (n = (n + 3) / 4; n--;) h = (h << 5 | h >> 27) + *p++; return h; }
static u32 suma_de(void) { CAB->suma = 0; return sumar_todo((u32 *)cod, ncod, sumar_todo((u32 *)dat, ndat, 1)); }
bool programa_guardar(FILE *f) { u32 n = SECTORES(ndat); if (n > capdat) return false; memset(dat + ndat, 0, n - ndat); CAB->suma = suma_de(); return fwrite(dat, 1, n, f) == n && fwrite(cod, 1, ncod, f) == ncod; }
const char *programa_queja = "";
bool programa_leer(FILE *f, u32 sello) {
    Cab c; if (fread(&c, 1, sizeof c, f) != sizeof c || c.marca != 0x54524432 || c.sello != sello || c.cod != (u32)(uintptr_t)cod || c.dat != (u32)(uintptr_t)dat || c.ncod > capcod || SECTORES(c.ndat) > capdat) { programa_queja = "es de otra version"; return false; }
    u32 n = SECTORES(c.ndat); if (fseek(f, 0, SEEK_SET) || fread(dat, 1, n, f) != n || fread(cod, 1, c.ncod, f) != c.ncod) { programa_queja = "esta cortado"; return false; }
    ncod = c.ncod; ndat = c.ndat; bool ok = suma_de() == c.suma; CAB->suma = c.suma; if (!ok) { ncod = ndat = 0; programa_queja = "se leyo distinto de como se guardo"; } return ok;
}
void programa_tomar(void) {
    Cab *c = CAB; f_falla = (void (*)(int))(uintptr_t)c->falla; f_fallacon = (void (*)(int, Texto *))(uintptr_t)c->fallacon; f_noatrapada = (void (*)(Obj *))(uintptr_t)c->noatrapada; d_texto = c->texto; d_bytes = c->bytes; d_letras = c->letras; memcpy(d_prim, c->prim_, sizeof d_prim); d_prim[E_STR] = d_texto;
    dnd_program_types = c->tipos; dnd_program_type_count = c->ntipos_; dnd_program_version = c->version; dnd_xml_plans = c->xml; dnd_xml_plan_count = c->nxml; dnd_plans = c->datos; dnd_plan_count = c->ndatos_;
    dnd_lazy_owner = c->per_de; dnd_lazy_field = c->per_campo; rt_que_perezoso = c->per_que; rt_hace_perezoso = c->per_hace; dnd_tile_layout = c->casillas; rt_genericos = c->genericos; rt_ngenericos = c->ngenericos;
    for (int k = 0; k < 2; k++) rt_avisos[k] = (u32 *)(uintptr_t)c->avisos[k];
    dnd_player_refs = c->jrefs; dnd_player_raw = c->jraw; dnd_player_starts = c->jini; dnd_player_ref_count = c->njrefs; dnd_player_raw_count = c->njraw; dnd_player_start_count = c->njini;
}
int programa_correr(void *monton, u32 n, void *base) {
    Cab *c = CAB; rt_empezar(monton, n, (u32 *)(uintptr_t)c->raices, c->nraices, base);
    void *arg = c->con_datos ? rt_arreglo(d_letras, 0) : NULL; int r = ((int (*)(void *))(uintptr_t)c->entrada)(arg); return c->devuelve ? r : 0;
}
