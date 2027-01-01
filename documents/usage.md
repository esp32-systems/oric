# Using the Oric Atmos emulator

It is an Oric Atmos, an Oric-1 or a Telestrat, with a cassette player, a Microdisc or Jasmin disk interface, and a printer. It needs three ROMs : see `roms.md`.

## Building it

```
make -C source/oric emulator        The PC's, as build/oric. It needs SDL3
make -C source/oric compile         The board's. It doesn't upload it
```

## Starting a tape

```
build/oric -load game.tap
```

Or put `.tap` files on the SD card (on the PC, the `-storage` directory), press **Ctrl-F11**, and :

1. Choose "Tape", then the file.
2. Choose "Restart and CLOAD it".

- **If nothing happens after "Ready", type `RUN`.** Some tapes don't start by themselves.
- **If it goes wrong, try the other machine.** Many early programs only work on an Oric-1. "Machine" in the menu changes it, or `-oric1`.
- A game in several files on one tape goes on by itself. If each is a file of its own, choose the next when it asks for it.
- "Loading" can be quick, which is usual, or as a real tape. When it is quick, everything goes flat out while a game's own loader reads the tape.

## Starting a disk

```
build/oric -storage mydisks -a /game.dsk
```

Or choose it for drive A in the menu, then "Restart". A disk interface, a Microdisc or a Jasmin, is fitted when a disk is put in drive A : the disk's first sector says which. Take it out ("Disk interface", "None") to use tapes with no disk. "Restart and CLOAD it" does that by itself.

A Jasmin starts BASIC, and then its disk when its button is pressed. That is done for you after 3 seconds, if there is a disk in drive A. Its DOS's commands start with `!`, as in `!LOAD"NAME"`.

To make an empty disk, choose "(make an empty one here)" for a drive in the menu, then format it : `INIT B` does, with Sedoric 3. It has 82 tracks of 17 sectors on each side.

To format another disk with Sedoric, say how big its file is : `INIT B,17,42,D` for 17 sectors, 42 tracks and two sides. With only `INIT B` it may go past the end, and stop with an error.

What a program writes is saved in the `.dsk` file, a second later.

## The Telestrat

`-telestrat`, or "Machine" in the menu. It has its own disk drives, and wants a STRATSED disk in drive A. Then it asks what to run : 2 (LANGAGE), then 1, is HyperBasic. `DIR`, `SAVE"NAME"` and `LOAD"NAME"` are as on Sedoric.

Gamepads are its own two joysticks. It has no reset button underneath. Tapes are for the other two, so loading one changes it to an Atmos.

**Its serial port** is the board's UEXT connector : pin 3 sends and pin 4 receives, at 3.3V, and nothing else is used. On a PC it is TCP port 6511, with `-uart`. TeleMon starts it at 9600 baud, with 8 bits and no parity. A program that reads with `XRD0` can't keep up with that for more than about 500 bytes, but can with 4800.

## Keys

| Key | |
| --- | --- |
| Ctrl-F11 | The menu |
| Scroll Lock | The debugger, and to go on again |
| Ctrl-F12 | Turbo |
| Ctrl-Escape | Restart |
| Page Down | The reset button underneath, which stops a program and keeps it |
| Alt | FUNCT |
| Backspace | DEL |
| ` | The pound sign |

The others are where they are on a PC. CTRL and T turns capitals on or off, as on a real one. So Caps Lock does nothing.

## The debugger

| | |
| --- | --- |
| Scroll Lock | Stop, and run again |
| F5, Escape | Run |
| F7, F8 | One instruction, or over a call |
| F9 | A breakpoint at the top line, or none |
| F2 | Back to where it is |
| F1 | Restart |
| F3, then F4 and F6 | The memory is a page of the RAM, and the one before or after |
| 0-9, A-F | The code's address. With Shift, the memory's |
| Up, Down | The memory, a screenful back or on |
| Tab, held | The picture |

## Joysticks

A gamepad is the cursor keys and SPACE, unless "Gamepad" says it is an IJK or a PASE joystick interface. Only programs that were written for those can use them, but they can have two joysticks.

**If a game goes left but not right, its key for right is DOWN.** LEFT and DOWN are side by side on an Oric, so some games use those two. Xenon 1 and Zorgon's Revenge do. Press Down on the keyboard, or set "Gamepad" to "Left, Down, SPACE".

## Options, on the PC

| | |
| --- | --- |
| `<file>` | Start this file, from anywhere on the PC. It can be before or after the options |
| `-start <file>` | Start one that is on the storage |
| `-atmos` `-oric1` `-telestrat` | Which machine |
| `-load <file>` | A `.tap` file, from anywhere on the PC : loaded, and run if it says so |
| `-tape <path>` | A `.tap` file on the storage. It isn't loaded until `CLOAD""` |
| `-realtape` | Load at a tape's real speed |
| `-a` `-b` `-c` `-d <path>` | A `.dsk` file on the storage, in that drive |
| `-disk` `-jasmin` `-nodisk` | With a Microdisc, a Jasmin, or neither. `-a` chooses by itself, so put these after it |
| `-joystick <n>` | 0 the cursor keys, 1 IJK's, 2 PASE's, 3 the same keys but right is DOWN |
| `-printer` | What is printed goes to `printer.txt` on the storage (on the board, in `/software/oric`) |
| `-turbo` | The 6502 as fast as it will go |
| `-storage <dir>` | What is used as the SD card. It is the current directory if not given |
| `-speed <n>` | 1 to 16 times real speed. 0 is flat out |
| `-frames <n>` `-screenshot <file>` `-dump <file>` | Stop after so many frames, and save the picture (a PPM file) or the RAM |
| `-type <text>` | Type this once BASIC is ready. `\n` is RETURN |
| `-headless` `-control [port]` `-uart` `-debug` `--help` | No window. The control link. The UART. Start in the debugger. All of these |

Settings are kept in `oric.cfg` on the storage. On the board it is `/software/oric/oric.cfg`.

## Saving

`CSAVE` makes a new `.tap` file, called what the program is, beside the tape that is in. If there is none it is in the top directory. It never changes a file that is there : a second one is `NAME-2.tap`.

## Controlling it from the PC

`source/scripts/control.py` controls the emulator from a PC while it runs : the board, over its USB-C cable, or with `-r` the PC version, if that was started with `-control`. In the Windows and Linux downloads it is beside the emulator, as `control.py`, and needs Python 3. It copies files, starts programs, presses keys, takes pictures, reads and changes memory, and measures the speed. [control.md](control.md) has all its commands, as `-h` does.

```
control.py shot   save the display, as shot.png
```

## The launcher

On a board with the launcher, which keeps several systems in its flash, **Shift-Pause goes to the launcher's menu**, and so does Ctrl-Alt-AltGr with Shift. The machine is stopped at once, as when the board is reset. Without the launcher it does nothing.
