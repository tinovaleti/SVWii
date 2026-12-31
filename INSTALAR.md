# Cómo instalar SVWii, paso a paso

**Español** · [English](INSTALL.md)

SVWii abre **tu propia copia** de Stardew Valley en la Wii. No trae nada del juego: la primera vez convierte la copia que vos ponés en la tarjeta SD.

Stardew Valley es © ConcernedApe. SVWii no es oficial, no está afiliado a ConcernedApe ni a Nintendo y no cuenta con su aval.

> **Antes de empezar**
>
> - Es una **versión de prueba**. SVWii ya se instaló desde cero en una Wii real, pero no todo está confirmado ahí con esta versión. Donde dice "una versión anterior", son versiones previas del mismo proyecto, que usaban la carpeta `starwii`.
> - Lo que dice **sin probar** puede andar o no: nadie lo comprobó todavía.

## Qué hace falta

- **Una Wii con el Homebrew Channel.** Si no lo tenés, seguí una guía conocida, como [wii.hacks.guide](https://wii.hacks.guide/). Wii U y Wii mini: sin probar.
- **Una tarjeta SD en formato FAT32**, con unos **2 GB libres**. La copia del juego ocupa cerca de 1,1 GB y lo convertido, unos 450 MB. Se probó con una microSD de 64 GB en su adaptador. En las tarjetas de más de 32 GB, Windows suele ofrecer exFAT, y ese formato no sirve.
- **Tu copia de Stardew Valley para computadora, versión 1.6.15 y sin mods.**
- **Un Wiimote**, solo o con Nunchuk, ya emparejado con la Wii. El Classic Controller no funciona.

| Copia del juego | ¿Se probó? |
| --- | --- |
| Windows, de Steam | Sí, en una Wii real |
| Mac | Sí, solo en Dolphin |
| GOG, Linux u otra versión del juego | Sin probar |
| Con mods o SMAPI | Sin probar. Usá una copia limpia |

Formatear la tarjeta borra todo lo que tiene. Si ya la usás en la Wii, guardá antes una copia en la computadora.

## 1. Bajá el programa

1. En la página del proyecto, entrá a la carpeta [descargas](descargas), abrí el archivo que empieza con `SVWii-` y termina en `.zip`, y bajalo con el botón de descarga (**Download raw file**).
2. Descomprimilo en la computadora. Adentro está la carpeta `apps`.

No hace falta compilar nada. Si igual querés hacerlo, está explicado [al final](#compilarlo-vos).

## 2. Buscá la carpeta del juego

**Con Steam, en Windows o en Mac:** en la biblioteca, clic derecho en Stardew Valley > **Administrar** > **Ver archivos locales**. Se abre la carpeta del juego.

Si no la encontrás, suele estar en:

- **Windows:** `C:\Program Files (x86)\Steam\steamapps\common\Stardew Valley`
- **Mac:** `~/Library/Application Support/Steam/steamapps/common/Stardew Valley`. Adentro está `Contents`, y con esa carpeta alcanza.

En Mac, si en vez de una carpeta ves una aplicación, clic derecho > **Mostrar contenido del paquete**, y ahí está `Contents`.

## 3. Prepará la tarjeta

1. Copiá la carpeta `apps` que descomprimiste a la raíz de la tarjeta, es decir, afuera de cualquier carpeta. Si ya tenés una `apps`, sumá las carpetas nuevas adentro, sin borrar las otras.
2. Copiá también a la raíz la **carpeta entera** del juego. Puede tener cualquier nombre, menos `apps` o `svwii`.
3. Expulsá la tarjeta desde la computadora antes de sacarla.

Tiene que quedar así:

```
Tarjeta SD
├── apps
│   ├── svwii             para un jugador
│   └── svwii-varios      pantalla dividida y juego con una PC
└── Stardew Valley        tu copia (en Mac puede ser Contents)
```

## 4. Abrilo por primera vez

1. Poné la tarjeta en la Wii y entrá al Homebrew Channel.
2. Abrí **SVWii (no oficial)** o **SVWii de a varios (no oficial)**.
3. Fijate que muestre tu copia y la versión 1.6.15. Con **1** elegís si querés sonido y música.
4. Apretá **A** y esperá. Son cuatro pasos, y al final se abre el juego.

**Cuánto tarda:** varios minutos, una sola vez. En Dolphin llevó entre 2 y 9 minutos. En una Wii real no se midió el total, y también depende de la tarjeta.

En los primeros pasos podés parar con **HOME**: la próxima vez sigue desde ahí. En el paso 4 no apagues la consola.

Cuando termina, la tarjeta tiene una carpeta nueva, `svwii`, con lo convertido y tus partidas. Ya podés borrar de la tarjeta la copia original del juego. **No borres `svwii`.**

Los dos programas comparten lo convertido y las partidas. Cuando abras el otro, solo repite el paso 4.

## Controles

**Wiimote con Nunchuk**

| Botón | Qué hace |
| --- | --- |
| Palanca | Caminar |
| A | Usar la herramienta. En los menús, aceptar |
| B | Hablar, abrir, levantar |
| C | Abrir el menú o volver |
| Z | Fabricar |
| − y + | Objeto anterior y siguiente |
| Cruz arriba y abajo | Cambiar de fila de objetos |
| Cruz a los costados | Diario |

En los menús también podés apuntar a la pantalla: A es el clic izquierdo y B, el derecho.

**Wiimote solo**, acostado y con la cruz a la izquierda

| Botón | Qué hace |
| --- | --- |
| Cruz | Caminar |
| 2 | Hablar, abrir, levantar, aceptar |
| 1 | Usar la herramienta |
| A | Abrir el menú o volver |
| − y + | Objeto anterior y siguiente |
| B con 2 | Fabricar |
| B con 1 | Diario |
| B con − o + | Cambiar de fila de objetos |

Si conectás o sacás el Nunchuk, los controles cambian solos. Para elegir otros botones, mantené **− y +** juntos un segundo.

El Wiimote se apaga después de unos 5 minutos sin usarlo. Apretá un botón para que vuelva.

## Jugar de a dos en la misma tele

Hacen falta **SVWii de a varios**, dos Wiimotes y una partida que tenga una **cabaña** en la granja. La construye Robin.

1. Cargá la partida con el primer Wiimote y entrá a la granja.
2. En el segundo Wiimote apretá **HOME**. Aparece el cartel para sumarse.
3. Apretá **HOME** otra vez y elegí el granjero con **2**.
4. Para pasar la noche y guardar se tienen que acostar los dos.

Una versión anterior anduvo bien en una Wii real. Con partidas muy avanzadas: sin probar.

## Jugar con alguien que está en una PC o Mac

Hace falta **SVWii de a varios**. La Wii tiene que tener Internet configurado y estar en la **misma red** que la computadora. La computadora necesita Stardew Valley 1.6.15 sin mods.

1. En la computadora: **Cooperativo** > **Anfitrión**, y abrí una granja con una cabaña libre.
2. Buscá la dirección IP de la computadora.
   - **Windows:** abrí `cmd`, escribí `ipconfig` y buscá **Dirección IPv4**.
   - **Mac:** Ajustes del Sistema > Wi-Fi > **Detalles** de tu red.
3. Si Windows pregunta por el firewall, permití Stardew Valley en redes privadas. Usa el puerto UDP 24642.
4. En la Wii: **Cooperativo**, unirse por IP, y escribí esa dirección. La primera vez creás tu personaje.

La partida se guarda **en la computadora**, cuando se acuestan los dos.

Una versión anterior entró desde una Wii real a una granja abierta en una Mac. Sin probar: una PC con Windows como anfitriona, sesiones largas, festivales y dos casas distintas. No sirven los códigos de invitación, y no se puede jugar con Switch, PlayStation ni Xbox.

## Problemas comunes

| Qué pasa | Qué hacer |
| --- | --- |
| Dice que falta tu copia | La carpeta del juego tiene que estar en la raíz de la tarjeta, no dentro de otra |
| Dice que encontró la copia, pero falta algo | Se copió incompleta. Volvé a copiar la carpeta entera |
| Dice que falta `propio` | Volvé a copiar las carpetas `svwii` y `svwii-varios` dentro de `apps` |
| Avisa que la versión es otra | Solo se probó con la 1.6.15. Con otra puede fallar |
| Dice que la tarjeta puede estar llena | Liberá espacio y volvé a abrirlo: sigue desde donde quedó |
| La tele corta los bordes | Mantené **− y +** un segundo y cambiá los márgenes hasta ver entero el borde celeste |
| Parece trabado al cargar una partida avanzada | Esperá unos 3 minutos. En una Wii real se midieron cargas de 130 a 170 segundos |
| Va lento | Es esperable: en una Wii real se midieron entre 13 y 60 cuadros por segundo según el lugar, y menos en pantalla dividida |
| No conecta con la computadora | Revisá que estén en la misma red, la dirección IP, el firewall y que la granja siga abierta |
| Querés preparar todo de nuevo | Borrá `svwii/programa.txt` y `svwii/instalador.txt`, y poné otra vez la copia del juego en la tarjeta. Las partidas no se borran |

Si nada de esto sirve, mirá `svwii/registro.txt`, o `svwii/registro-varios.txt` si usabas el de a varios. Si aparece, también `svwii/error.txt`. Copialos antes de volver a abrir el programa. Pueden tener direcciones IP de tu red: revisalos antes de compartirlos.

## Cuidá tus partidas

Están en `svwii/StardewValley/Saves`. Copiá esa carpeta a la computadora cada tanto.

Para poner una versión nueva de SVWii, reemplazá solo `apps/svwii` y `apps/svwii-varios`. No toques la carpeta `svwii` de la raíz.

## Si ya usabas Starwii

SVWii guarda todo en `svwii` y no mira la carpeta `starwii`. Por eso:

- Los dos pueden estar juntos en la tarjeta. SVWii no toca lo que hay en `starwii`.
- La primera vez vuelve a convertir todo, así que la copia del juego tiene que estar otra vez en la tarjeta. Contá otros 450 MB para `svwii`.
- **Tus partidas de Starwii no aparecen solas.** Cuando SVWii termine de prepararse, copiá en la computadora las carpetas de `starwii/StardewValley/Saves` a `svwii/StardewValley/Saves`. Copialas, no las muevas. Este paso está **sin probar**.
- Desde ahí las partidas van por separado: lo que juegues en uno no aparece en el otro.

## No compartas lo convertido

La carpeta `svwii` de la raíz contiene el juego. Es para tu uso: no la subas ni se la pases a nadie. Lo mismo vale para la copia original. Cada persona tiene que usar la suya.

El programa sin convertir, tal como se baja, no trae nada del juego.

## Compilarlo vos

Hace falta una computadora con Linux, con Docker, .NET SDK 8, Python 3, git, curl y unzip. En la carpeta del código:

```
./compilar.sh
```

Necesita Internet, porque baja herramientas. La carpeta para la tarjeta queda en `sal/svwii-sd`, y se sigue desde el paso 2. Compilar en Windows o en Mac: sin probar.
