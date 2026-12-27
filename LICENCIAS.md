# Licencias al repartir programas compilados

Este repositorio es GPL-2.0-only porque deriva de DolphinDotNet, que usa esa licencia.

**Las versiones que salen de `./compilar.sh` y de `WIIMOTE=0 ./compilar.sh` no usan wiiuse.** El Wiimote se lee con `nativo/source/svwii_wiimote.c`, escrito para este proyecto desde documentación pública. Debajo usan partes de libogc2 con licencias zlib y BSD, compatibles con la GPL-2.0. Quien reparta un programa compilado tiene que ofrecer también el código fuente completo de esa misma versión e incluir los textos de `LICENSE` y `licencias`. El zip que arma `paquete/armar-zip.sh` ya trae las dos cosas: hay que repartirlo entero.

**No repartas lo que sale de `WIIMOTE=wiiuse ./compilar.sh`.** Une DolphinDotNet (solo GPL versión 2) con wiiuse, la parte de libogc2 que lee el Wiimote, que tiene archivos GPL versión 3 o posterior. Las dos licencias no permiten repartirlos juntos en un mismo programa. Está solo para comparar en tu propia consola.

Esto es un resumen hecho para el proyecto, no asesoramiento legal.
