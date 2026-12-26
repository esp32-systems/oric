# Limits, and what was measured

All as of 25th December 2026.

## What it hasn't got

- Other disk interfaces than the Microdisc and the Jasmin. A disk for one of those says "No operating system on disc".
- The 16K Oric-1.
- A Minitel. The Telestrat's serial port works (see `usage.md`), but it has no wires that say whether the other end is ready, and a byte waits until the last one has been read, so there is never an overrun.
- Other cartridges for the Telestrat than its usual four.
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
- A Telestrat says that it has drives A to D, as all four are always there.
- Which joystick pins are which came from cc65's drivers, and memory. No game that uses IJK's or PASE's was tried.

## A tape that is a byte short

Many `.tap` files end a byte before their header says. The ROM would wait for that byte for ever, so a 0 is given.

## Measured, on the board

By `control.py cores`, on 25th December 2026. Every frame was at the right speed (50 a second) and was drawn.

| | The CPU | Core 0 | Core 1 |
| --- | --- | --- | --- |
| BASIC waiting | 1MHz | 15% | 11% : sound is 9%, the picture 2% |
| Xenon 1 | 1MHz | 16% | |
| Sedoric, after loading | 1MHz | 27% | |
| The Telestrat, HyperBasic waiting | 1MHz | 26% | |
| Turbo, BASIC waiting | **17.35MHz** | 92% | |

## Measured, on the PC

| | |
| --- | --- |
| Flat out, with BASIC waiting and no window | 250 times real speed (120 seconds in 0.48) |
