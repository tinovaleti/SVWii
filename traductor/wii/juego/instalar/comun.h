/* Lo que comparten las piezas del instalador. Codigo propio: no incluye nada del juego. */
#ifndef COMUN_H
#define COMUN_H
#include <setjmp.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
typedef uint8_t u8_; typedef uint16_t u16_; typedef uint32_t u32_;
/* Avance: devuelve 0 si la persona pidio cortar. */
typedef int (*Avance)(const char *que, uint32_t hecho, uint32_t total);
extern Avance avance;
extern char error_texto[256];
void fallo(const char *f, ...) __attribute__((format(printf, 1, 2)));   /* deja el texto en error_texto */
/* Imagenes, mapas y datos. `desde`: cuantos archivos ya estaban hechos. 0 bien, 1 error, 2 cortado. */
typedef struct { uint32_t archivos, imagenes, fuentes, datos, saltados, fallados; uint64_t escrito; } Cuenta;
int convertir_contenido(const char *content, const char *salida, uint32_t desde, void (*anotar)(uint32_t), Cuenta *c);
/* Sonido, de a pedazos. `desde`: cuantas ondas ya estaban hechas. */
int convertir_sonido(const char *xact, const char *salida, uint32_t desde, void (*anotar)(uint32_t));
#endif
