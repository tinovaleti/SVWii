#ifndef INSTALAR_H
#define INSTALAR_H
#define INSTALADO "sd:/svwii/programa.txt"
void ins_memoria(void *p, unsigned long n);      /* memoria que puede usar mientras instala */
void instalar(void);                             /* vuelve cuando la copia quedo preparada; si no, sale del programa */
#endif
