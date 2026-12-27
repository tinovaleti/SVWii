# SVWii

Programa **no oficial y experimental** para la Wii que prepara y abre **tu propia copia** de Stardew Valley 1.6.15 para computadora.

**No trae nada del juego**: ni código, ni imágenes, ni textos, ni sonidos. Sin una copia propia no hace nada. No tiene relación con ConcernedApe ni con Nintendo, y no cuenta con su aprobación. Los nombres se usan solo para decir con qué es compatible. Por favor, comprá el juego.

## Cómo funciona

1. Un instalador lee tu copia desde la SD y convierte imágenes, datos y sonido a formatos de la Wii.
2. Un traductor escrito para este proyecto pasa el programa de tu copia a código de la Wii, dentro de la consola.
3. Todo lo convertido queda en `sd:/svwii`, en tu tarjeta. **No lo compartas**: contiene el juego.

Los pocos cambios que hacen falta para la consola están en `traductor/cambios/`. Son código propio que nombra funciones del juego y las llama desde tu copia.

## Estado

- Probado en el emulador Dolphin, con un jugador y una copia de Mac. La preparación tarda varios minutos, una sola vez.
- **Esta versión no se probó en una Wii real.** Una versión anterior, con casi el mismo código pero otro lector de Wiimote, sí anduvo en una, con una copia de Windows. Falta probar copias de Linux o GOG y otras versiones del juego.
- Se omite el inicio de Steam porque ese servicio no existe en la Wii. No hay logros ni juego en línea.

## Compilar

Hace falta Linux con Docker, .NET SDK 8, Python 3, git, curl y unzip.

```
./compilar.sh                   # con Wiimote
WIIMOTE=0 ./compilar.sh         # solo controles de GameCube
WIIMOTE=wiiuse ./compilar.sh    # lector de libogc2, para comparar: no se puede repartir
```

La carpeta para la SD queda en `sal/`. Antes de repartir un programa compilado, leé [LICENCIAS.md](LICENCIAS.md).

## Usar

1. Copiá la carpeta `apps` a la raíz de la SD.
2. Copiá a la SD la carpeta entera donde está instalado el juego (en Mac alcanza con `Contents`).
3. Abrí SVWii desde el Homebrew Channel y apretá A. Al terminar podés sacar la carpeta original de la SD.

Para preparar todo de nuevo, borrá `svwii/programa.txt` y `svwii/instalador.txt`.

## Carpetas

| Carpeta | Qué hay |
| --- | --- |
| `traductor` | Traductor, tipos básicos, reemplazos, instalador y pruebas |
| `biblioteca` | Biblioteca de DolphinDotNet modificada y capa gráfica propia |
| `nativo` | Tiempo de ejecución en C: memoria, dibujo, sonido, tarjeta y controles |
| `licencias` | Textos de licencias de terceros |

Pruebas en la PC, sin archivos del juego: `bash traductor/pc/armar.sh && bash traductor/pc/probar.sh` (hacen falta `qemu-user` y `gcc-powerpc-linux-gnu`).

## Colaborar

No subas archivos del juego, código descompilado, partidas ajenas ni nada de `sd:/svwii`, tampoco en los reportes de fallas.

## Licencia

GPL-2.0, sin versiones posteriores. Ver [LICENSE](LICENSE), [CREDITOS.md](CREDITOS.md) y [LICENCIAS.md](LICENCIAS.md).
