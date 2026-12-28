# tests

Most of them are in [arcade/](../arcade/tests/README.md), and run from this repository. Here, what they have to know of this game, and what only
this one has. The game's code goes inside them: `arcade/setup/translate.sh --chips game/toki.zip`, and then the target.

| Test | Needs the game | What it checks |
|---|---|---|
| [board.json](board.json) | | The board, for the ones in `arcade/`: every block against Unicorn, and every picture and its moment against MAME |
| [run/play.h](run/play.h), [explore.h](run/explore.h) | | The keys, and what the explorer goes after: the end of a stage, with its boss |
| [run/area.sh](run/area.sh) | No | Writes the orders that play a stretch of any of the 66 areas, for the tests that take orders |
| [picture/compare.sh](picture/compare.sh) | Yes | The native picture against the board's, every picture of a file of orders, and the game's memory with it |
| [picture/anchor.py](picture/anchor.py) | Yes | The board's picture of that test ([picture/chips.cpp](picture/chips.cpp)) against `reference.py` |
| [picture/reference.py](picture/reference.py) | Yes | The picture the board would show for that memory |
| [sound/player.cpp](sound/player.cpp) | No | Who sounds when there is no room for all |
| [sound/compare.cpp](sound/compare.cpp) | Yes | A game's sound by the board and by the program; `arcade/tests/sound/measure.py` says how far apart they are |
