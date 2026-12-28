# Research

## Sources

| Project | Licence | Commit | What is taken |
|---|---|---|---|
| [recomp-arcade](https://github.com/adriadam10/recomp-arcade) | GPL-3.0 | the submodule's | The translator, the machine, the program, the set-up and the tests, which come from [cps2recomp](https://github.com/tmcleroy/cps2recomp) (GPL-3.0) and [recomp-template](https://github.com/adriadam10/recomp-template) (MIT); with [ymfm](https://github.com/aaronsgiles/ymfm) (BSD-3-Clause) inside, for the set-up only |
| [recomp-menu](https://github.com/adriadam10/recomp-menu) | MIT, the same author | the submodule's | The launcher and the pause menu |
| [MAME](https://github.com/mamedev/mame), `src/mame/seibu/toki.cpp` and its sound devices | BSD-3-Clause | read 2026-12-27 | Facts about the board only, `tools/rom/chips.json` among them: memory map, ROM layout, how the sprite list is read, the sound's levels. No code |

## Where this port cuts

An arcade board has no graphics or sound API: the game writes to the chips' memory. The usual recompilation keeps those
writes and imitates the chips. This one replaces the game's own drawing and sound routines with native ones, so that
nothing in the program reads video memory or registers as a chip would. The sound processor's program is not run at
all: songs, effects and voices are converted to audio files once, when the game is installed.
