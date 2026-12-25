# The cassette : `components/tape`, and `oric_tape.c`

There are two ways to load, and both are there at once.

- **Traps.** The ROM's routines that wait for a byte, and for the start of a file, have a JAM instruction put at their start. `TPETrapped` does what they would, and goes on from their RTS. Where they are, in both ROMs, was found by disassembling them.
- **The signal.** While the motor is on, the tape's signal goes to the VIA's CB1. A program with its own loader hears it. After a trap it waits for 100ms, so that it doesn't get ahead of the ROM.

A file has only a few of the $16s that a tape has hundreds of, so 256 are played. There is a gap after the header, and after the data.

- With no more tape, the ROM stays in its routine, as a real one would. The NMI (Page Down) gets out of it.
- Saving is always caught. The file is written when the motor stops.
