# Programs that were tried

From the archive that the owner supplied. None is in the repository. "Played" means that it was got into play, and answered its keys. "Title" is only that its first screens are right. All on 25th December 2026, and on the PC unless it says so.

| Tape | Result |
| --- | --- |
| Harrier Attack (Durell) | Played |
| Oric Invaders (Arcadia) | Played |
| Xenon 1 (IJK) | Played. On the board too, by the owner |
| Zorgon's Revenge (IJK) | As far as choosing a mission |
| Ghostman (French), Hunchback, Mr Wimpy, Scuba Dive | Played |
| Don't Press 'Q', Galaxion, Invaders (IJK) | Title, and they take answers to their questions |
| Manic Miner | Title, and as far as asking for the code from its card |
| The Hobbit | Title |
| Harrier Attack, The Hobbit, Hunchback, Invaders, Manic Miner, at a tape's real speed (`-realtape`) | Title. On the board too, for Harrier Attack |
| La Crypte, Tea For Two, Basic Francais, Oric Toolkit 4, Screen Kit | Title, on an Oric-1. They don't work on an Atmos |

| Disk | Result |
| --- | --- |
| Linker (an `ORICDISK` image) | Title |
| Pinforic (Sedoric 3) | Starts. A program was saved, and loaded again after a restart. On the board too |
| A blank disk of 42 tracks, two sides, formatted by Sedoric 3 | All 84 tracks have 17 good sectors. A program was saved on it, and loaded |
| Three STRATSED disks, on a Telestrat | Start. HyperBasic ran a program, saved it, and loaded it after a restart. One was compared with MAME : the same, to the end. On the board, HyperBasic ran a program and saved it |
| FT-DOS, and Goog (TDOS), on a Jasmin | Start. A program was saved, and loaded again after a restart. Six commands were typed in MAME too, and the screens were the same. On the board, FT-DOS saved and loaded too. It takes about 12 seconds to start |

## All of them, by a script

Each was started on an Atmos, and what was on the screen at the end was read. **This only finds those that plainly failed.** That the rest are right hasn't been looked at. The first third of the tapes were done before short files were given their last byte, and 11 of the 46 are from that part.

| | |
| --- | --- |
| 964 tapes | 756 started. 152 loaded and went back to "Ready", as they don't start themselves. 10 gave a BASIC error or have the word on their screen. 46 seemed stuck |
| The 46 | Most are dumps that the archive marks as bad, parts of a larger program, for an Oric-1, or were running after all. The others end early |
| 221 disks | 149 found a system. 26 of those then say "DOS is altered". 72 say there is none, or ask for a system disk. Two of the 72 were for a Jasmin, and now start. 30 or more are MS-DOS disks. Four of the 221 files aren't disk images that it knows |

Eight disks, some of which gave those messages, were run in MAME too. Its screens were the same.

## Version 1.1

Sedoric 3 formats an empty disk from the menu, saves to it and lists it. 60 tapes end with the same picture as in version 1.0. On the board, BASIC takes 15% of core 0.

## The Telestrat's serial port

`python3 source/tests/serial.py`, on the PC, 26th December 2026 : right. A program that uses TeleMon's own calls sent back every byte from 0 to 255 at 9600 baud, and 1000 in blocks of 100. Another received 4000 without a pause at 4800. Nothing was joined to the board's connector.
