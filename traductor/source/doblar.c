/* Junta los metodos que quedaron con el mismo codigo (sobre todo genericos con distintas clases) y corre el resto para no dejar huecos.
   Dos metodos son iguales si sus instrucciones lo son y si lo que llaman tambien es igual: se parte de suponer que si, y se separan los que no. */
#include "trad.h"
extern Lista punteros;      /* lugares de datos con direcciones de adentro del codigo */
static Metodo **v; static u32 n;
static int por_dir(const void *a, const void *b) { u32 x = (*(Metodo **)a)->dir, y = (*(Metodo **)b)->dir; return x < y ? -1 : x > y; }
static int de_dir(u32 d) { int lo = 0, hi = (int)n - 1; while (lo < hi) { int m = (lo + hi + 1) / 2; if (v[m]->dir <= d) lo = m; else hi = m - 1; } return lo; }
static u32 destino(u32 w, u32 pc) { return pc + ((i32)(w << 6) >> 6 & ~3); }
static u64 mezcla(u64 h, u64 x) { h = (h ^ x) * 0x9E3779B97F4A7C15ull; return h ^ h >> 29; }
static int por_clase(const void *a, const void *b); static u64 *cl;
static int por_clase(const void *a, const void *b) { u32 x = *(u32 *)a, y = *(u32 *)b; return cl[x] < cl[y] ? -1 : cl[x] > cl[y] ? 1 : x < y ? -1 : x > y; }
u32 doblados, doblado_bytes;
void doblar(void) {
    u32 c0 = (u32)(uintptr_t)cod, c1 = c0 + ncod; v = malloc(cola.n * sizeof *v); n = 0; for (u32 i = 0; i < cola.n; i++) { Metodo *m = cola.v[i]; if (m->tamcod && m->dir >= c0 && m->dir < c1) v[n++] = m; } if (n < 2) return; qsort(v, n, sizeof *v, por_dir);
    u64 *base = malloc(n * 8), *otra = malloc(n * 8); cl = malloc(n * 8); u32 *desde = malloc((n + 1) * 4); Lista sal = {0};
    for (u32 i = 0; i < n; i++) {
        desde[i] = sal.n; u32 a = v[i]->dir, z = a + v[i]->tamcod; u64 h = v[i]->tamcod;
        for (u32 p = a; p < z; p += 4) { u32 w = *CODP(p); if (w >> 26 == 18 && !(w & 2)) { u32 d = destino(w, p); if (d < a || d >= z) { h = mezcla(h, w & 0xFC000003); if (d >= c0 && d < c1) { sumar(&sal, (void *)(uintptr_t)de_dir(d)); h = mezcla(h, 1); } else h = mezcla(h, d); continue; } } h = mezcla(h, w); }
        base[i] = cl[i] = h; }
    desde[n] = sal.n; u32 *ord = malloc(n * 4), antes = 0;
    for (int vuelta = 0; vuelta < 60; vuelta++) {
        for (u32 i = 0; i < n; i++) ord[i] = i; qsort(ord, n, 4, por_clase); u32 k = 0; for (u32 i = 0; i < n; i++) if (!i || cl[ord[i]] != cl[ord[i - 1]]) k++; if (k == antes) break; antes = k;
        for (u32 i = 0; i < n; i++) { u64 h = base[i]; for (u32 j = desde[i]; j < desde[i + 1]; j++) h = mezcla(h, cl[(u32)(uintptr_t)sal.v[j]]); otra[i] = h; } u64 *t = cl; cl = otra; otra = t; }
    /* ord quedo por clase y, adentro, por direccion: el primero es el que se queda */
    u32 *rep = malloc(n * 4), *nueva = malloc(n * 4); for (u32 i = 0; i < n; i++) rep[ord[i]] = i && cl[ord[i]] == cl[ord[i - 1]] ? rep[ord[i - 1]] : ord[i];
    u32 at = c0; for (u32 i = 0; i < n; i++) { bool q = rep[i] == i; nueva[i] = at; if (q) at += v[i]->tamcod; else if (v[i]->ref) at += 4; else nueva[i] = nueva[rep[i]]; if (!q) { doblados++; doblado_bytes += v[i]->tamcod; } }
    #define NUEVA(d) ({ u32 d_ = (d), i_ = de_dir(d_), o_ = d_ - v[i_]->dir; (o_ ? nueva[rep[i_]] : nueva[i_]) + o_; })
    for (u32 i = 0; i < punteros.n; i++) { u32 *p = punteros.v[i]; if (*p >= c0 && *p < c1) *p = NUEVA(*p); }
    for (u32 i = 0; i < n; i++) {
        u32 a = v[i]->dir, z = a + v[i]->tamcod, o = nueva[i]; if (rep[i] != i) { if (v[i]->ref) *CODP(o) = 0x48000000 | (nueva[rep[i]] - o & 0x3fffffc); continue; }
        for (u32 p = a; p < z; p += 4, o += 4) { u32 w = *CODP(p); if (w >> 26 == 18 && !(w & 2)) { u32 d = destino(w, p); if (d < a || d >= z) { if (d >= c0 && d < c1) d = nueva[rep[de_dir(d)]]; w = (w & 0xFC000003) | (d - o & 0x3fffffc); } } *CODP(o) = w; } }
    for (u32 i = 0; i < n; i++) cl[i] = nueva[i]; for (u32 i = 0; i < n; i++) { v[i]->dir = (u32)cl[i]; if (rep[i] != i) v[i]->tamcod = 0; } ncod = at - c0;
    free(v); free(base); free(otra); free(cl); free(desde); free(sal.v); free(ord); free(rep); free(nueva);
}
