# Changes, newest first

## 1st January 2027 : version 1.7

- **Ctrl-F11 opens the menu**, and closes it. It was Print Screen, which Windows and Linux use for a picture of the screen. Print Screen is now an ordinary key.
- **The Windows and Linux downloads have `control.py`**, which works the emulator from a script or the command line. It needs Python 3. `control.md` has its commands.
- `install.md` explains the launcher, which keeps several emulators on the board.

## 1st January 2027 : version 1.6

- **On the SD card, everything but the ROMs is in `/software/oric`**, which was `/oric`. Move yours, or it won't find them. That is the games, the disks, and the settings. The ROMs stay in `/systems/roms/oric`.
- **On the PC, a file is started by its name by itself**, as the last thing on the line. `-start` is for one on the storage. `usage.md` has them.
- The parts that the emulators have in common are in one place, https://github.com/esp32-systems/components, as `source/shared`. Nothing is different to use. A `git clone` needs `--recurse-submodules`, or the first `make` fetches it.

## 29th December 2026 : version 1.5

- **On the SD card, the ROMs go in `/systems/roms/oric`**, which were in `/roms`. **Everything else is in `/oric`**. Move yours, or it won't find them.
- **A quick tap of Scroll Lock always stops it for the debugger**, and quick taps of the debugger's own keys work too. One that was let go before the debugger looked was missed.
- **The menu's lists start in `/oric`**, if it is there and nothing has been chosen yet, and not at the top of the card. So is `printer.txt`.
- **The lists of files show everything.** What can't be used here is grey, after the rest.

## 28th December 2026 : version 1.4

- **Shift-Pause goes to the launcher's menu**, and so does Ctrl-Alt-AltGr with Shift, on a board that has the launcher.
- **`control.py` is the same in every one of these emulators.** What is only for this one is in `machine.py`, beside it. All the commands are in `documents/control.md`. Some have changed : `run` takes its frames in decimal. It can `try` a file from the PC, and `shot` takes PNG or PPM.
- **The debugger's keys are the same in every one of these emulators.** Up and Down move its memory, and Escape runs it. They are all in `documents/usage.md`.
- **The debugger's cycles are those since the frame began**, in decimal.

## 26th December 2026 : version 1.3

- **The Telestrat's serial port sends and receives.** On the board it is the UEXT connector, and on a PC TCP port 6511 (`-uart`).

## 26th December 2026 : version 1.2

- **The board's green LED flashes while something loads.**
- **Games' own tape loaders are quick too** : everything goes flat out while they read the tape, unless "Loading" is as a real tape.
- **In a list of files, a letter goes to the first name that starts with it**, and again to the next.

## 26th December 2026

- **Version 1.1.**
- Empty disks can be made from the menu.
- Lines that haven't changed aren't queued on the board.

## 25th December 2026

- The Telestrat, with TeleMon, HyperBasic, TeleAss, TeleMatic and STRATSED disks.
- A gamepad can be LEFT and DOWN, for games whose right is DOWN (Xenon 1).
- Run on the board for the first time : full speed, and nothing had to be changed.
- The Jasmin disk interface, chosen by itself for a disk that needs it.
- Tests for the tape, disk controller and sound chip.
- The first version. An Atmos and an Oric-1, tapes, the Microdisc, sound, a printer, joysticks, the menu, debugger and `control.py`.
