/* Las instrucciones de trampa del codigo traducido (nulos, indices, division por cero) entran por el vector 0x700 y siguen en rt_falla_en. */
#include "../source/trad.h"
#include <gccore.h>
#include <ogc/machine/processor.h>
void rt_falla_en(int); extern void (*f_falla)(int); void trampa_mala(u32 w, u32 pc);
extern u8 vec_ini[], vec_fin[];
__asm__(".text\n.globl vec_ini\nvec_ini:\n mfspr 12,26\n clrlwi 11,12,2\n lwz 3,0(11)\n mtlr 12\n lis 12,falla_ppc@h\n ori 12,12,falla_ppc@l\n mtspr 26,12\n mfspr 11,27\n clrlwi 11,11,16\n mtspr 27,11\n rfi\n.globl vec_fin\nvec_fin:\n");
__attribute__((used)) void falla_ppc(u32 w) {
    u32 op = w >> 26, to = w >> 21 & 31, lr; __asm__("mflr %0" : "=r"(lr)); if (!f_falla || op != 3 && !(op == 31 && (w >> 1 & 1023) == 4)) trampa_mala(w, lr);
    rt_falla_en(op == 31 ? 1 : to == 4 ? 2 : 0);
}
void trampas_poner(void) { memcpy((void *)0x80000700, vec_ini, vec_fin - vec_ini); DCFlushRange((void *)0x80000700, 256); ICInvalidateRange((void *)0x80000700, 256); }
