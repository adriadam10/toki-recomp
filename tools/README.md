# tools

What [arcade/setup/](../arcade/setup/) needs of this game. The programs that use it are there.

| Tool | What it does |
|---|---|
| [rom/chips.json](rom/chips.json) | The chips of the copy, and how the program and the drawings are made from them: `arcade/setup/driver.py` takes it from MAME's driver |
| [rom/own.py](rom/own.py) | The game's names |
| [sound/](sound/) | The sound board, played once at the set-up to make the audio files, and which sounds there are |
| [translate/](translate/) | Which instructions draw, which computed jumps the tables do not show, and where the native picture learns what it is seen from |
| [sheet.py](sheet.py) | Several pictures in one, with their names, and where they differ |
| [git/pre-commit](git/pre-commit) | Refuses anything of the game in a commit |
