# Limits, and what was measured

All as of 25th December 2026.

## It hasn't been run on the board

**It builds for it, and that is all.** Its speed there, sound, USB keys and SD card haven't been tried with this program. The parts that do those are the C128's, and work there.

## What it hasn't got

- Other disk interfaces than the Microdisc and the Jasmin. A disk for one of those says "No operating system on disc".
- The Telestrat, and the 16K Oric-1.
- Saving to a tape at the slow speed as it would sound. `CSAVE` is always caught.

## Where it differs from a real one

- **The picture is worked out a line at a time**, from memory as it is when the line starts. A program that changes a line while it is being shown looks wrong.
- 50Hz or 60Hz is decided at the start of each frame.
- Where the picture starts, after the frame does, is not from a measurement. Nothing in the machine can see it without an extra wire.
- Loading is quick : the ROM's routines are caught. A program with its own loader hears the tape's signal, at its real speed.
- A byte that the CPU is slow to take from the disk is waited for, for up to 200us. A real one would lose it.
- With a Jasmin, `-type` types into BASIC before the disk has started. Use `control.py type` later.
- With none of a Jasmin's drives chosen, it uses the last that was.
- Turbo makes only the CPU faster. A program that times itself by counting instructions goes wrong.
- On a 60Hz display one frame in five is shown twice, as the Oric's are 50 a second. "Display" in the board's menu makes it 50Hz, if the monitor can.
- The AY-3-8912's port B isn't on its pins, so it is only a register.
- Which joystick pins are which came from cc65's drivers, and memory. No game that uses IJK's or PASE's was tried.

## A tape that is a byte short

Many `.tap` files end a byte before their header says. The ROM would wait for that byte for ever, so a 0 is given.

## Measured, on the PC

| | |
| --- | --- |
| Flat out, with BASIC waiting and no window | 250 times real speed (120 seconds in 0.48) |
