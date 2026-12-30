<p align="center"><img src="packaging/icon.svg" width="128" alt="toki-recomp logo"></p>

<h1 align="center">toki-recomp</h1>

<p align="center"><b><i>Toki</i> (Arcade) recompiled to run natively.</b></p>

<p align="center">
  <a href="https://recomplauncher.com/game/toki-recomp"><img src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" alt="Get it on RecompLauncher" height="56"></a>
</p>

<p align="center">
  <b><a href="https://github.com/adriadam10/toki-recomp/releases">Releases</a></b> ·
  <a href="CHANGELOG.md">Changelog</a> ·
  <a href="https://github.com/adriadam10/toki-recomp/issues">Issues</a> ·
  <a href="docs/">Docs</a>
</p>

You need your own copy of the game, dumped from your own board: nothing of the game is in this repository or its
releases. It is a recompilation, not an emulator. Not affiliated with or endorsed by the game's publisher.

## Status

The game runs in its window, with its launcher, its pause menu and its sound. Against MAME, dot by dot and at the same
moment, on 2026-12-27: the demo, a stretch of each of the 66 areas, the fights with the six bosses and the end are the same, every
picture. Two whole games sound as the board does: [docs/sound.md](docs/sound.md).

## Installing

**Easy Setup**: install it from [RecompLauncher](https://recomplauncher.com/game/toki-recomp), pick your copy and press
Play. The launcher brings the updates and keeps your saves.

**On its own**:

1. Have your copy ready: `toki.zip`, the set MAME calls *Toki (World, set 1)*. Another version is refused, and it says why.
2. Download the file for your system from the [releases](https://github.com/adriadam10/toki-recomp/releases). Leave a gigabyte free.
   - **Windows** 10 (version 1809) or newer: unpack the `.zip` and open `toki-recomp.exe`.
   - **Linux** from 2022 or newer: make the `.AppImage` executable and open it, or unpack the `.tar.xz`.
3. Choose your copy or drop it on the window. It builds the game's code and its sounds on your PC, in a minute or two; you install no
   compiler or anything else.

When a new version is out it tells you, and updates itself if you accept.

## Playing

| Arcade | Keyboard | Controller |
|---|---|---|
| Stick | Arrows | D-pad or left stick |
| Shoot, jump | Z, X | West or east, south or north |
| Coin, start | C, Return | Back, Start |
| Menu: settings and quit | Escape | Guide |

Everything it writes goes to `~/.local/share/toki-recomp`, or `%LOCALAPPDATA%\toki-recomp` on Windows.

The table of records is kept from one day to the next, which the board did not do, and the picture can have the lines of a tube. Both
are in the settings, with the board's own options.

Two more, off by default, go past the board: a **wide picture** (16:9), whose sides are drawn from the level's own map (the title, the
map and the records stay as they were), and **more pictures a second**: as many as your screen shows, each on the way between two of
the game's. The game itself goes on at its own pace, and is seen one of its pictures later. [docs/picture.md](docs/picture.md).

**Mods**: a folder for each one in `mods/`, there too. A WAV named as one of the game's sounds (`sounds/10.wav`) is heard in its
place, and a `drawings.bin` is used for the game's drawings ([docs/sound.md](docs/sound.md#mods)).

## Building

With SDL 3, CMake and a C++20 compiler:

```console
$ git submodule update --init
$ cmake -S . -B build && cmake --build build
$ python3 arcade/setup/prepare.py --game=toki.zip --data data
$ build/toki-recomp --data data
```

Arrows, Z to shoot, X to jump, C for a coin and Return to start; or a controller.

## Layout

| Folder | What is in it |
|---|---|
| [runtime/](runtime/) | What replaces the board |
| [arcade/](arcade/) | What any arcade game on a 68000 needs: the translator, the program, the set-up and the tests |
| [tools/](tools/) | What is this game's in the set-up: its chips, its drawing orders, its sound board |
| [tests/](tests/) | The same for the tests, and the picture against the board's |
| [docs/](docs/) | Research and sources |

After cloning: `git config core.hooksPath tools/git`.
