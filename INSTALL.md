# How to install SVWii, step by step

[Español](INSTALAR.md) · **English**

SVWii runs **your own copy** of Stardew Valley on the Wii. It includes nothing from the game: the first time, it converts the copy that you put on the SD card.

Stardew Valley is © ConcernedApe. SVWii is not official, and it is not affiliated with or endorsed by ConcernedApe or Nintendo.

> **Before you start**
>
> - This is a **test version**. SVWii has been installed from scratch on a real Wii, but not everything has been confirmed there with this exact build. Where this guide says "an earlier build", it means earlier versions of the same project.
> - Anything marked **untested** may or may not work: nobody has checked it yet.
> - SVWii's own screens are in Spanish for now. This guide translates the ones you need.

## What you need

- **A Wii with the Homebrew Channel.** If you don't have it, follow a well-known guide such as [wii.hacks.guide](https://wii.hacks.guide/). Wii U and Wii mini: untested.
- **An SD card formatted as FAT32**, with about **2 GB free**. The game copy takes about 1.1 GB and the converted files about 450 MB. It was tested with a 64 GB microSD card in an adapter. For cards over 32 GB, Windows usually offers exFAT, which does not work.
- **Your own copy of Stardew Valley for computer, version 1.6.15, without mods.**
- **A Wii Remote**, alone or with a Nunchuk, already paired with the Wii. The Classic Controller does not work.

| Game copy | Tested? |
| --- | --- |
| Windows, from Steam | Yes, on a real Wii |
| Mac | Yes, only in the Dolphin emulator |
| GOG, Linux or another version of the game | Untested |
| With mods or SMAPI | Untested. Use a clean copy |

Formatting the card erases everything on it. If you already use it in your Wii, back it up to your computer first.

## 1. Download the program

1. On the project page, open the [descargas](descargas) folder (downloads), open the file that starts with `SVWii-` and ends in `.zip`, and download it with the **Download raw file** button.
2. Unzip it on your computer. Inside you'll find the `apps` folder.

You don't need to build anything. If you want to anyway, see [the end of this guide](#building-it-yourself).

## 2. Find the game folder

**With Steam, on Windows or Mac:** in your library, right-click Stardew Valley > **Manage** > **Browse local files**. The game folder opens.

If you can't find it, it is usually here:

- **Windows:** `C:\Program Files (x86)\Steam\steamapps\common\Stardew Valley`
- **Mac:** `~/Library/Application Support/Steam/steamapps/common/Stardew Valley`. Inside it there is a `Contents` folder, and that folder is enough.

On Mac, if you see an application instead of a folder, right-click it > **Show Package Contents**, and you'll find `Contents` there.

## 3. Prepare the card

1. Copy the unzipped `apps` folder to the root of the card, which means outside any other folder. If the card already has an `apps` folder, add the new folders inside it and don't delete the others.
2. Copy the **whole game folder** to the root too. It can have any name except `apps` or `svwii`.
3. Eject the card from your computer before you take it out.

It should look like this:

```
SD card
├── apps
│   ├── svwii             one player
│   └── svwii-varios      split screen and playing with a computer
└── Stardew Valley        your copy (on Mac it can be Contents)
```

## 4. Open it for the first time

1. Put the card in the Wii and open the Homebrew Channel.
2. Open **SVWii (no oficial)** for one player, or **SVWii de a varios (no oficial)** for multiplayer. "No oficial" means unofficial.
3. Check that it shows your copy and version 1.6.15. Press **1** to turn sound and music on or off.
4. Press **A** and wait. There are four steps, and then the game opens.

What the screen says:

| On screen | Meaning |
| --- | --- |
| Copia encontrada | Copy found |
| Espacio libre en la SD | Free space on the SD card |
| Sonido y musica: SI / NO | Sound and music: YES / NO |
| A: empezar / seguir donde quedo | A: start / continue where it stopped |
| HOME: salir / parar | HOME: exit / stop |
| Paso 1 de 4 | Step 1 of 4 |
| No apagues la consola | Do not turn off the console |

**How long it takes:** several minutes, only once. In Dolphin it took between 2 and 9 minutes. The total time on a real Wii was not measured, and it also depends on your card.

During the first steps you can stop with **HOME**, and next time it continues from there. During step 4, do not turn off the console.

When it finishes, the card has a new folder, `svwii`, with the converted files and your saves. You can now delete the original game copy from the card. **Do not delete `svwii`.**

The two programs share the converted files and the saves. When you open the other one, it only repeats step 4.

## Controls

**Wii Remote with Nunchuk**

| Button | Action |
| --- | --- |
| Stick | Walk |
| A | Use tool. In menus, accept |
| B | Talk, open, pick up |
| C | Open the menu or go back |
| Z | Crafting |
| − and + | Previous and next item |
| D-pad up and down | Change item row |
| D-pad left and right | Journal |

In menus you can also point at the screen: A is left click and B is right click.

**Wii Remote alone**, held sideways with the D-pad on the left

| Button | Action |
| --- | --- |
| D-pad | Walk |
| 2 | Talk, open, pick up, accept |
| 1 | Use tool |
| A | Open the menu or go back |
| − and + | Previous and next item |
| B with 2 | Crafting |
| B with 1 | Journal |
| B with − or + | Change item row |

If you plug in or unplug the Nunchuk, the controls switch by themselves. To choose other buttons, hold **− and +** together for one second.

The Wii Remote turns off after about 5 minutes without use. Press a button to bring it back.

## Two players on the same TV

You need **SVWii de a varios**, two Wii Remotes and a save with a **cabin** on the farm. Robin builds it.

1. Load the save with the first Wii Remote and go to the farm.
2. On the second Wii Remote, press **HOME**. The prompt to join appears.
3. Press **HOME** again and choose the farmhand with **2**.
4. Both players have to go to bed to end the day and save.

An earlier build worked well on a real Wii. Very advanced saves: untested.

## Playing with someone on a PC or Mac

You need **SVWii de a varios**. The Wii must have its Internet connection set up and be on the **same network** as the computer. The computer needs Stardew Valley 1.6.15 without mods.

1. On the computer: **Co-op** > **Host**, and open a farm with a free cabin.
2. Find the computer's IP address.
   - **Windows:** open `cmd`, type `ipconfig` and look for **IPv4 Address**.
   - **Mac:** System Settings > Wi-Fi > **Details** of your network.
3. If Windows asks about the firewall, allow Stardew Valley on private networks. It uses UDP port 24642.
4. On the Wii: **Co-op**, join by IP, and type that address. The first time, you create your character.

The game is saved **on the computer**, when both players go to bed.

An earlier build joined a farm hosted on a Mac from a real Wii. Untested: a Windows PC as host, long sessions, festivals and two different houses. Invite codes don't work, and you can't play with Switch, PlayStation or Xbox.

## Common problems

| What happens | What to do |
| --- | --- |
| It says your copy is missing ("Falta tu copia") | The game folder must be at the root of the card, not inside another folder |
| It says it found the copy but something is missing ("pero falta") | The copy is incomplete. Copy the whole folder again |
| It says `propio` is missing | Copy the `svwii` and `svwii-varios` folders into `apps` again |
| It warns about the version ("Esto se probo solo con la version 1.6.15") | It was only tested with 1.6.15. Other versions may fail |
| It says the card may be full ("puede estar llena") | Free some space and open it again: it continues where it stopped |
| The TV cuts off the edges | Hold **− and +** for one second and change the margins, "Margen arriba y abajo" (top and bottom) and "Margen a los lados" (sides), until you see the whole light blue border. Then choose "Guardar y salir" (save and exit) |
| It seems stuck loading an advanced save | Wait about 3 minutes. Loads of 130 to 170 seconds were measured on a real Wii |
| It runs slowly | This is expected: between 13 and 60 frames per second were measured on a real Wii depending on the place, and less in split screen |
| It doesn't connect to the computer | Check that both are on the same network, the IP address, the firewall, and that the farm is still open |
| You want to prepare everything again | Delete `svwii/programa.txt` and `svwii/instalador.txt`, and put the game copy back on the card. Your saves are not deleted |

If none of this helps, look at `svwii/registro.txt`, or `svwii/registro-varios.txt` if you were using the multiplayer program. If it exists, look at `svwii/error.txt` too. Copy them before you open the program again. They may contain IP addresses from your network, so check them before you share them.

## Take care of your saves

They are in `svwii/StardewValley/Saves`. Copy that folder to your computer from time to time.

To install a new version of SVWii, replace only `apps/svwii` and `apps/svwii-varios`. Leave the `svwii` folder at the root alone.

## Do not share the converted files

The `svwii` folder at the root contains the game. It is for your own use: do not upload it or give it to anyone. The same goes for the original copy. Everyone has to use their own.

The program as you download it, before it converts anything, contains nothing from the game.

## Building it yourself

You need a Linux computer with Docker, .NET SDK 8, Python 3, git, curl and unzip. In the source folder:

```
./compilar.sh
```

It needs Internet access, because it downloads tools. The folder for the card ends up in `sal/svwii-sd`, and you continue from step 2. Building on Windows or Mac: untested.
