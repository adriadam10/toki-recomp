# Sound

The board has a processor of its own for the sound, with an FM chip (YM3812) and a voice chip (OKI6295). None of them is in the
program: `make-sounds` ([tools/sound/](../tools/sound/)) plays every sound once when the game is set up, from the player's copy, and
`runtime/sound/` plays those files.

## What the game asks for

One number a picture, or none (its routine at `1D86A`). `FF` is silence. The table of numbers is in `7.m7`, at the address its
bytes 8 and 9 give, twenty bytes each: kind (its low three bits: 1 music, 2 effect, 7 voice), priority, channels, and where each
channel's score is.

## Who sounds

Read in the sound processor's program, and kept in `runtime/sound/sound.cpp`:

- Music and effects share nine channels and six places. A sound that does not fit takes the place of those with its priority or
  less, one after another until it fits; if that is not enough, it is not heard. Music has 150 and most effects 50, so an effect
  never silences the music: with a song of seven channels, one that needs four is lost.
- Voices have four lines of their own, with the same rule of priority.
- What loses its place is looked for by its number: a second effect with the same number is silenced too, and its place stays taken
  until another sound needs it.
- Six songs start again when they end; the others end.

## The files

`game/sounds/` in the player's data: a WAV for each number, 16 bits at 49,715 samples a second (the FM chip's), and `sounds.txt`, a
line for each: number, the sample it goes on from after the last, or -1, samples until its channels are free (-1: never), 1 for a voice,
priority and channels. A song's loop is exact: the converter stops when the memory of its nine channels is as it was before.

## Mods

A mod is a folder in `mods/`. A WAV in its `sounds/`, of any rate and with the name of the game's (`sounds/10.wav`,
say), is heard in its place; a song that starts again does it whole. Its `drawings.bin` is used for the game's: a byte a dot, as
[arcade/setup/rom.py](../arcade/setup/rom.py) leaves it. Code is not: the game's was translated when it was set up.

## How close it is

`tests/sound/` plays the orders of a recorded game on the board and in the program, and on the board again, switched on a moment
earlier, because no two times are the same there. Two games of 21 and 33 minutes, 2,128 orders (2026-12-27):

| | Program | The board again |
|---|---|---|
| Level of the music and effects | +0.0 dB, 95 % of the time within 3.8 | -0.0 dB, within 1.6 |
| Level of the voices | +0.0 dB, within 1.3 | +0.0 dB, within 1.8 |
| When a voice comes | 0.4 ms from the board's, 95 % within 5 | 2.5 ms, within 7 |
| Heard in only one of the two, of 31,118 stretches of 50 ms | 15 | 31 |

The board's music slows down by 0.05 % while its processor attends to effects; the program's does not. When a song is cut its notes
go out at 100 dB a second, the board's middle: there each instrument has its own.
