# Créditos

SVWii está construido sobre [DolphinDotNet](https://github.com/capz/DolphinDotNet), de capz y colaboradores, con licencia GPL-2.0-only. De ahí vienen `biblioteca/DolphinDotNet.Core` y buena parte de `nativo`. No es un proyecto de sus autores.

| Componente | Licencia | Dónde |
| --- | --- | --- |
| DolphinDotNet | GPL-2.0-only | `LICENSE` |
| [Ryu](https://github.com/ulfjack/ryu) | Boost 1.0 | `licencias/ryu-Boost.txt` |
| Tablas de Unicode | Unicode | `licencias/unicode.txt` |
| GC-anim-Wii (adaptado dentro de DolphinDotNet) | MIT | `licencias/GC-anim-Wii-MIT.txt` |
| [libogc2](https://github.com/extremscorner/libogc2) (se enlaza, no se incluye) | zlib y otras | `licencias/libogc2.txt`, `rtems_license.txt`, `lwbt.txt` |
| wiiuse, dentro de libogc2 (solo con `WIIMOTE=wiiuse`) | GPL-3.0 o posterior | ver `LICENCIAS.md` |
| [libfat](https://github.com/extremscorner/libfat) (se enlaza, no se incluye) | BSD | `licencias/libfat.txt` |
| [newlib](https://sourceware.org/newlib/), de devkitPPC (se enlaza) | varias, permisivas | `licencias/newlib.txt` |
| libgcc, de devkitPPC (se enlaza) | GPL-3.0 con la excepción de GCC, que permite repartir el resultado | [GCC](https://www.gnu.org/licenses/gcc-exception-3.1.html) |

La capa `biblioteca/xna` ofrece las mismas llamadas que MonoGame y no contiene su código.

## Archivos de DolphinDotNet modificados

Cambiados en diciembre de 2026. Los demás de esas carpetas que no figuran acá son originales sin cambios o archivos nuevos de SVWii.

- `biblioteca/DolphinDotNet.Core/Dolphin/Collections/ArrayOps.cs`
- `biblioteca/DolphinDotNet.Core/Dolphin/Collections/Dictionary.cs`
- `biblioteca/DolphinDotNet.Core/Dolphin/Collections/List.cs`
- `biblioteca/DolphinDotNet.Core/Dolphin/IO/FileSystem.cs`
- `biblioteca/DolphinDotNet.Core/Dolphin/IO/Stream.cs`
- `biblioteca/DolphinDotNet.Core/Dolphin/IO/Text.cs`
- `biblioteca/DolphinDotNet.Core/Dolphin/Network/Addresses.cs`
- `biblioteca/DolphinDotNet.Core/Dolphin/Network/Dns.cs`
- `biblioteca/DolphinDotNet.Core/Dolphin/Network/NetworkRuntime.cs`
- `biblioteca/DolphinDotNet.Core/Dolphin/Network/Sockets.cs`
- `biblioteca/DolphinDotNet.Core/Dolphin/Numerics/Convert.cs`
- `biblioteca/DolphinDotNet.Core/Dolphin/Text/InvariantCulture.cs`
- `biblioteca/DolphinDotNet.Core/Dolphin/Text/StringOps.cs`
- `biblioteca/DolphinDotNet.Core/Dolphin/Threading/Tasks/Tasks.cs`
- `biblioteca/DolphinDotNet.Core/Dolphin/Timing/Stopwatch.cs`
- `nativo/include/dnd_managed.h`
- `nativo/source/managed_runtime.c`
- `nativo/source/network_gamecube_backend.c`
- `nativo/source/numeric.c`
- `nativo/source/storage.c`
- `nativo/source/storage_mounts.inc`
- `nativo/source/timing.c`

## Archivos nuevos dentro de esas carpetas

- `biblioteca/DolphinDotNet.Core/Dolphin/Collections/Collection.cs`
- `biblioteca/DolphinDotNet.Core/Dolphin/Collections/CollectionExtensions.cs`
- `biblioteca/DolphinDotNet.Core/Dolphin/Collections/Concurrent.cs`
- `biblioteca/DolphinDotNet.Core/Dolphin/Cryptography/Sha256.cs`
- `biblioteca/DolphinDotNet.Core/Dolphin/Extra/Reflexion.cs`
- `biblioteca/DolphinDotNet.Core/Dolphin/Extra/Regex.cs`
- `biblioteca/DolphinDotNet.Core/Dolphin/Extra/Sistema.cs`
- `biblioteca/DolphinDotNet.Core/Dolphin/Extra/Varios.cs`
- `biblioteca/DolphinDotNet.Core/Dolphin/Extra/Xml.cs`
- `biblioteca/DolphinDotNet.Core/Dolphin/IO/Binary.cs`
- `biblioteca/DolphinDotNet.Core/Dolphin/Linq/Enumerable.cs`
- `biblioteca/DolphinDotNet.Core/Dolphin/Network/Loopback.cs`
- `biblioteca/DolphinDotNet.Core/Dolphin/Runtime/Environment.cs`
- `biblioteca/DolphinDotNet.Core/Dolphin/Runtime/Objects.cs`
- `biblioteca/DolphinDotNet.Core/Dolphin/Runtime/Type.cs`
- `biblioteca/DolphinDotNet.Core/Dolphin/Text/CharOps.cs`
- `biblioteca/DolphinDotNet.Core/Dolphin/Timing/DateTime.cs`
- `biblioteca/DolphinDotNet.Core/Dolphin/Timing/TimeSpan.cs`
- `nativo/include/dnd_wii_botones.h`
- `nativo/include/dnd_wii_botones_gx.h`
- `nativo/include/dnd_wii_pad.h`
- `nativo/include/dnd_xna.h`
- `nativo/include/svwii_mandos.h`
- `nativo/include/svwii_puntero.h`
- `nativo/include/svwii_wiimote.h`
- `nativo/include/xna_audio.h`
- `nativo/source/reflection.c`
- `nativo/source/svwii_wiimote.c`
- `nativo/source/wii_screen.c`
- `nativo/source/wii_storage.c`
- `nativo/source/xna_audio.c`
- `nativo/source/xna_wii.c`
