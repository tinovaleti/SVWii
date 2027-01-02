# SVWii

> **Rama experimental, sin probar.** Estos cambios no se probaron en una Wii real. Los archivos de `descargas/` no los incluyen. Para usar SVWii, andá a la [rama principal](https://github.com/tinovaleti/SVWii/tree/main).

[English](README.md) · **Español**

Programa **no oficial y experimental** para la Wii que prepara y abre **tu propia copia** de Stardew Valley 1.6.15 para computadora.

**No trae nada del juego**: ni código, ni imágenes, ni textos, ni sonidos. Sin una copia propia no hace nada. Stardew Valley es © ConcernedApe. SVWii no es oficial, no está afiliado a ConcernedApe ni a Nintendo y no cuenta con su aval. Los nombres se usan solo para decir con qué es compatible. Por favor, comprá el juego.

## Cómo funciona

1. Un instalador lee tu copia desde la SD y convierte imágenes, datos y sonido a formatos de la Wii.
2. Un traductor escrito para este proyecto pasa el programa de tu copia a código de la Wii, dentro de la consola.
3. Todo lo convertido queda en `sd:/svwii`, en tu tarjeta. **No lo compartas**: contiene el juego.

Los pocos cambios que hacen falta para la consola están en `traductor/cambios/`. Son código propio que nombra funciones del juego y las llama desde tu copia.

## Estado

- Son dos programas, que pueden estar juntos en la SD y comparten lo convertido y las partidas:
  - **SVWii**, para un jugador.
  - **SVWii de a varios**, con pantalla dividida para dos y entrada por IP a la granja de una PC en la misma red.
- La preparación tarda varios minutos, una sola vez.
- Versiones anteriores de los dos anduvieron en una Wii real, con una copia de Windows. **Los últimos cambios (puntero más firme, personajes animados al jugar con una PC y monstruos de la mina en pantalla dividida) solo se probaron en el emulador Dolphin.** Falta probar copias de Linux o GOG y otras versiones del juego.
- Se omite el inicio de Steam porque ese servicio no existe en la Wii. No hay logros ni juego por Internet con amigos de Steam o GOG.
- No lee el Classic Controller. Los Wiimotes se emparejan desde el menú de la Wii.

## Compilar

No hace falta para jugar: en la carpeta [descargas](descargas) hay una versión de prueba armada.

Hace falta Linux con Docker, .NET SDK 8, Python 3, git, curl y unzip.

```
./compilar.sh                   # con Wiimote
WIIMOTE=0 ./compilar.sh         # solo controles de GameCube
WIIMOTE=wiiuse ./compilar.sh    # lector de libogc2, para comparar: no se puede repartir
```

La carpeta para la SD queda en `sal/`. `bash paquete/armar-zip.sh` compila y arma el zip para repartir, con las licencias y el código fuente adentro. Antes de repartir un programa compilado, leé [LICENCIAS.md](LICENCIAS.md).

## Usar

**La guía completa, paso a paso, está en [INSTALAR.md](INSTALAR.md).** En resumen:

1. Bajá el zip de la carpeta [descargas](descargas) y copiá su carpeta `apps` a la raíz de la SD.
2. Copiá a la SD la carpeta entera donde está instalado el juego (en Mac alcanza con `Contents`).
3. Abrí uno de los dos programas desde el Homebrew Channel y apretá A. Al terminar podés sacar la carpeta original de la SD.

Para preparar todo de nuevo, borrá `svwii/programa.txt` y `svwii/instalador.txt`.

**Pantalla dividida:** cargá una partida que tenga una cabaña en la granja. Ya en la granja, el segundo Wiimote aprieta HOME, HOME de nuevo, y elige su granjero con 2. Para pasar la noche se acuestan los dos.

**Con una PC:** la PC abre como anfitriona una granja con una cabaña libre, con la misma versión del juego y sin mods. En la Wii: Cooperativo, unirse por IP, y la dirección local de la PC. Usa el puerto UDP 24642. La partida se guarda en la PC.

**Si la tele corta los bordes:** mantené − y + un segundo y elegí el margen en la pantalla de botones.

**Si algo falla:** `svwii/registro.txt` (o `registro-varios.txt`) anota tiempos, mandos y red. Puede tener direcciones IP de tu red: miralo antes de compartirlo.

## Carpetas

| Carpeta | Qué hay |
| --- | --- |
| `traductor` | Traductor, tipos básicos, reemplazos, instalador y pruebas |
| `biblioteca` | Biblioteca de DolphinDotNet modificada y capa gráfica propia |
| `nativo` | Tiempo de ejecución en C: memoria, dibujo, sonido, tarjeta y controles |
| `descargas` | Programa armado para la SD |
| `licencias` | Textos de licencias de terceros |

Pruebas en la PC, sin archivos del juego: `bash traductor/pc/armar.sh && bash traductor/pc/probar.sh` (hacen falta `qemu-user` y `gcc-powerpc-linux-gnu`).

## Colaborar

No subas archivos del juego, código descompilado, partidas ajenas ni nada de `sd:/svwii`, tampoco en los reportes de fallas.

## Licencia

GPL-2.0, sin versiones posteriores. Ver [LICENSE](LICENSE), [CREDITOS.md](CREDITOS.md) y [LICENCIAS.md](LICENCIAS.md).
