# SVWii

> **Experimental, untested branch.** These changes have not been tested on a real Wii. The downloads in `descargas/` do not include them. For normal use, go to the [main branch](https://github.com/tinovaleti/SVWii/tree/main).

**English** · [Español](README.es.md)

An **unofficial, experimental** program for the Wii that prepares and runs **your own copy** of Stardew Valley 1.6.15 for computer.

**It includes nothing from the game**: no code, images, text or sound. Without your own copy it does nothing. Stardew Valley is © ConcernedApe. SVWii is not official, and it is not affiliated with or endorsed by ConcernedApe or Nintendo. Their names are used only to say what it is compatible with. Please buy the game.

**To install it, follow the step by step guide: [INSTALL.md](INSTALL.md).**

> SVWii's own screens, such as the installer and the button settings, are only in Spanish for now. The guide translates the ones you need.

## How it works

1. An installer reads your copy from the SD card and converts images, data and sound to Wii formats.
2. A translator written for this project turns your copy's program into Wii code, on the console itself.
3. Everything it converts stays in `sd:/svwii`, on your card. **Do not share it**: it contains the game.

The few changes the console needs are in `traductor/cambios/`. They are original code that names functions of the game and calls them from your copy.

## Status

- There are two programs. They can be on the same SD card, and they share the converted files and the saves:
  - **SVWii**, for one player.
  - **SVWii de a varios** (multiplayer), with split screen for two and joining a farm hosted on a computer on the same network, by IP.
- Preparing your copy takes several minutes and is done only once.
- SVWii has been installed from scratch on a real Wii. Earlier builds of both programs were also played on a real Wii, with a Windows copy of the game. **The latest changes (steadier pointer, animated characters when playing with a computer, and mine monsters in split screen) have only been confirmed in the Dolphin emulator.** Linux and GOG copies and other versions of the game are untested.
- Steam startup is skipped, because that service does not exist on the Wii. There are no achievements and no online play with Steam or GOG friends.
- The Classic Controller is not supported. Pair your Wii Remotes from the Wii itself.

## Usage in short

1. Download the zip from the [descargas](descargas) folder (downloads) and copy its `apps` folder to the root of the SD card.
2. Copy the whole folder where the game is installed to the SD card. On Mac, `Contents` is enough.
3. Open one of the two programs from the Homebrew Channel and press A. When it finishes, you can remove the original game folder from the SD card.

Controls, split screen, playing with a computer and common problems are in [INSTALL.md](INSTALL.md).

## Building

You don't need this to play. Building needs Linux with Docker, .NET SDK 8, Python 3, git, curl and unzip.

```
./compilar.sh                   # with Wii Remote
WIIMOTE=0 ./compilar.sh         # GameCube controllers only
WIIMOTE=wiiuse ./compilar.sh    # libogc2's reader, for comparison: must not be distributed
```

The SD card folder ends up in `sal/`. `bash paquete/armar-zip.sh VERSION` builds from the last commit and makes the zip to distribute, with the licenses and the source code inside. Before you distribute a build, read [LICENCIAS.md](LICENCIAS.md) (in Spanish). In short: ship the full zip, source code and notices included, and never distribute the `wiiuse` build.

## Folders

| Folder | Contents |
| --- | --- |
| `traductor` | Translator, basic types, replacements, installer and tests |
| `biblioteca` | Modified DolphinDotNet library and our own graphics layer |
| `nativo` | C runtime: memory, drawing, sound, SD card and controls |
| `descargas` | Built program for the SD card |
| `licencias` | Third-party license texts |

Tests on a computer, without game files: `bash traductor/pc/armar.sh && bash traductor/pc/probar.sh` (needs `qemu-user` and `gcc-powerpc-linux-gnu`).

## Contributing

Do not upload game files, decompiled code, other people's saves or anything from `sd:/svwii`, and that includes bug reports.

## License

GPL-2.0 only. See [LICENSE](LICENSE), [CREDITOS.md](CREDITOS.md) (credits) and [LICENCIAS.md](LICENCIAS.md).
