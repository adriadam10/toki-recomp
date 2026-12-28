# Guide for coding agents

Read this before changing toki-recomp with an AI agent.

## What this is

A static recompilation of *Toki* (Arcade) to a native program. What is in each folder:
[README.md](README.md#layout). Sources and their licences: [docs/research.md](docs/research.md).

## Hard rules

- **No emulation.** No CPU interpreter or JIT, not even as a fallback; nothing that emulates the GPU below the game's
  graphics API (command lists, registers, interpreted shaders); no emulator as the runtime. If a fix seems to need one,
  it is the wrong fix. An emulator is only an external reference to compare against.
  On this board: the game's drawing routines are replaced by native ones; no code reads the sprite list, the tile maps,
  the palette or the scroll registers the way the chips do, except the tests that compare. The Z80, YM3812 and OKI6295
  are not in the program: the install-time converter makes audio files.
- **Nothing of the game in git.** No code, assets, keys, dumps, shaders or pictures of the game, nor anything generated
  from them. `game/` is read-only. `tools/git/pre-commit` checks it.
- **Licences first.** Before copying code, name the project, its licence and the commit in
  [docs/research.md](docs/research.md). From projects without a licence, ideas only.
- **A port of our own on an existing base.** The recompiler and the runtime come from an existing project; our work is
  what belongs to this game.
- **No internet.** The game connects to nothing outside; at most, the local play the original has. The one exception is
  the program's own update: it reads this repository's latest release and nothing else, and a setting turns it off.
- **Updates only if the player accepts them.** From the first release on; under RecompLauncher the program does not
  check, the launcher does.
- **One menu and launcher**: [recomp-menu](https://github.com/adriadam10/recomp-menu), with the app's own icon.
- **A compile cache that hits.** ccache (C, C++) or sccache (Rust), here and in CI. The translated code depends only on
  a small part of the runtime that hardly changes (processor and memory), so that work on the rest does not rebuild it.
- **Mods are a basic feature.** A mod's files replace the game's as it runs, in the format that console's players already
  use, and the copy is never changed. A mod's code is never interpreted: translated ahead of time, or reported as not applied.
- **Text is typed on the computer's keyboard.** While the game's own on-screen keyboard is up, letters, Backspace, Return
  and Escape act on it, and are not buttons; the pointer or pad still work.
- **The running game takes orders.** `arcade/setup/live.sh` opens it, presses, points, types and takes a picture; a way through
  the game is found with it, not with presses written blind.

## Conventions

- Everything in English: code, comments, docs, commits (Conventional Commits) and pull requests.
- Every script starts with what it does, why and how to run it. A new tool gets its row in the README of its folder in [arcade/](arcade/README.md) or in [tools/README.md](tools/README.md).
- Fix a feature that causes a bug where it breaks; do not switch it off.
