#ifndef INSTALAR_H
#define INSTALAR_H
#define INSTALADO "sd:/svwii/programa.txt"
/* Hay dos programas con el mismo codigo: el de un jugador y, con -DVARIOS, el de a varios. Pueden estar los dos en la misma SD. */
#ifdef VARIOS
#define CARPETA "svwii-varios"
#define SUFIJO "-varios"
#else
#define CARPETA "svwii"
#define SUFIJO ""
#endif
#define PROPIO "sd:/apps/" CARPETA "/propio"
void ins_memoria(void *p, unsigned long n);      /* memoria que puede usar mientras instala */
void instalar(void);                             /* vuelve cuando la copia quedo preparada; si no, sale del programa */
#endif
