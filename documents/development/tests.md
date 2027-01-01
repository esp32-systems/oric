# The tests

All run on the PC. None needs the board.

| | Against | How long | |
| --- | --- | --- | --- |
| `make -C source/shared/parts/6502/test test` | Tests for each opcode | Under a minute | The 6502. It downloads them the first time |
| `make -C source/components/tape/test test` | Worked out | Seconds | The signal, listened to as the ROM does |
| `make -C source/shared/parts/wd1793/test test` | Itself | Seconds | It formats a disk, writes to it and reads it |
| `make -C source/shared/parts/ay-3-8912/test test` | Worked out | Seconds | Frequencies, levels, envelopes |
| `source/tests/mame/compare.py [first] [count]` | MAME | About 15 seconds for 4 | The picture, for random screens. Its heading says what it needs |

Not a script yet : loading every tape in an archive, and reading what is on the screen (`../validation.md`).

A run that ends by itself, and leaves a picture to look at :

```
build/oric -headless -speed 0 -frames 400 -type 'PRINT 6*7\n' -screenshot out.ppm
```
