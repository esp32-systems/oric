# Status, for whoever picks this up

**Version 1.2 is released**, and its own files were tried on Linux, Windows (Wine) and the board, where it keeps to full speed (26th December 2026).

It stands alone : read this first, then `plans.md`, then the document for the part you are working on.

## What it is

An emulator of the Oric Atmos, Oric-1 and Telestrat : a 6502, a ULA, a VIA, an AY-3-8912, a cassette player, and a Microdisc or a Jasmin. It runs on the Olimex ESP32-P4-PC and, from the same code, on a PC with SDL3. It is C, with Python scripts, in the mould of `/aux/systems/common/reference.md`. `commodore-128` is what it was made from.

## Where it is now

**It works, on the PC and the board.** `../validation.md` is what was tried, `tests.md` what checks it, and `../components/` how each part works.

## What to do next

1. What is left in `../todo.md`.
2. Whatever the owner finds.

## Working rules

- **Keep going, and don't stop to ask.** Questions go in "Put off till later" in `plans.md`. Tick boxes there as things are done.
- **The board isn't yours.** It is `/dev/ttyACM0`, and is shared. Don't upload to it unless the owner says so for that time, and ask the other Claude sessions first. `make compile` is always all right.
- **Never commit ROMs or games.** They are in `build/` and `disks/`, which git ignores. Run `/aux/systems/common/audit.py` before any push.
- Commit at the end of each stage, and push it. It is https://github.com/esp32-systems/oric. GitHub builds each push : `github.md` has that, and how to make a release.
- Other emulators are read for facts, and run to compare with. Their code is never copied.
- Don't change the other projects.
- If something the user can see changes, change its document in the same commit.

## Traps

- **`/tmp` can be full**, from other sessions' work, and then the compiler stops. `TMPDIR` can be a directory in `build/`.
- A Jasmin's DOS takes about 12 seconds to start. What is typed before that is lost.

- **`make compile` needs the repository to have a commit.** ESP-IDF asks git for one, and stops if there is none.
- Check a build's own exit code. In `make ... ; tail log` it is `tail`'s, and that hid a failure once.
- The ROM's copy has JAM instructions in it. `MEMPeek` shows it as it was, but `oricMemory.rom` isn't.
- Two emulators with `-control` need different ports.
- A disk image that is tried is written to. Use a copy.
- "DOS is altered" and "No operating system on disc" are what those disks say in MAME as well.
