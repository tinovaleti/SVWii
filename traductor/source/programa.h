#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
void programa_lugar(uint8_t *cod, uint32_t ncod, uint8_t *dat, uint32_t ndat);      /* siempre las mismas direcciones */
void programa_borrador(uint8_t *b, uint32_t n);                                     /* antes de traducir: donde escribir el codigo hasta juntar lo repetido */
void programa_traducir(int n, char **rutas, uint32_t sello);                        /* la ultima DLL es el programa */
bool programa_guardar(FILE *f); bool programa_leer(FILE *f, uint32_t sello);        /* sello: cambia con el ejecutable o con las DLL */
void programa_tomar(void);                                                          /* deja listo lo que se tradujo o se leyo */
int programa_correr(void *monton, uint32_t n, void *base);
extern const char *rt_nombres; void traduccion_soltar(void); void nombres_guardar(FILE *f);      /* mundo.c */
