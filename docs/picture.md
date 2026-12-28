# The picture

## The board's

The game draws with orders (`runtime/picture/orders.cpp`): each of its instructions that wrote to the board's video memory calls one,
found by `arcade/cpu/m68000/drawing.py`. `Picture::Compose` puts together what they leave: 256 x 224 dots, line by line, because some screens
move while they are being shown.

## Its time

The game throws its dice with how many times it goes round while it waits for each picture, so its time has to be the processor's to the
cycle. Nothing here is adjusted by eye; it is what MAME's 68000 does:

| What | How |
|---|---|
| Each instruction | Its own cycles (`arcade/cpu/m68000/m68k.py`) |
| When it looks at the interrupt | Before its last access to memory, and it only sees what had come by the one before (`look`, in `arcade/cpu/m68000/recomp.py`) |
| Going into the interrupt | 10 cycles, until its slow clock comes round (one beat in ten), and 35 more |
| When the picture ends | Every 167,700 cycles from the moment it is switched on; the game's first instruction is at the 34th |
| What is in it | What was drawn before that very cycle: each drawing order knows how far into its instruction it writes (`when`, in `arcade/cpu/m68000/recomp.py`), and a slow picture of the game's, still being drawn, leaves the rest for the next one |

`arcade/tests/mame/times.py` compares when each block of the game starts, here and in MAME.

## The wide one

86 columns more, 43 at each side: 342 dots of the cabinet's shape by 224 are 16:9. The game only draws the squares its own screen needs,
so the sides come from the level itself: a map of 128 x 16 screens for each background, in the program, at the place the cameras say.
That is done when the screen is showing the level, which is known by comparing the two; the title, the map of the stages and the records
stay in 4:3 with black sides. Where the level begins there is nothing further left, so the view stops there and shows more at the right.

The figures were already there: the game keeps its enemies alive a little past its screen. Some come out of nowhere at the very edge of
the old picture, which is now inside the new one.

## The ones between

With more pictures a second, one is made each time the screen shows one, whatever its rate, and the game goes on when it is its time. Each is on the way from the game's last picture to this one: the backgrounds by their
place, line by line, and each figure whole, by its object's (`Picture::Own`). What moves by more than 32 dots has jumped, and does not go
through the middle. Dots are cut in four, so that the slow things move too. The drawings, the colours and the text are the newest.
