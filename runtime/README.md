# runtime

What replaces the board, on the pieces of [arcade/](../arcade/README.md).

- `cpu/`: the game's memory and the names of its drawing orders, as translated code sees them.
- `board/`: its times, its controls and what it asks of the sound.
- `app/`: its names, words, switches and records, for the program.
- `sound/`: who sounds when there is no room for all: the board's rules ([docs/sound.md](../docs/sound.md)).
- `picture/`: the game's picture. The instructions that drew on the board call its orders (`orders.cpp`); the board's memory
  for sprites, maps and colours does not exist.
