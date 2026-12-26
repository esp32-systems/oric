# The machine : `components/oric`

- `oric_memory.c` has a pointer for each page of 256 bytes. Page 3 has none, as that is the chips. The 6502 is built into this file.
- `oric_machine.c` joins the chips. **Time is in cycles, and a cycle is a microsecond.** `_RunTo` runs the CPU up to the next time that anything could happen. A chip that it uses is told the cycle. After a write to a chip the CPU stops, and the next time is worked out again.
- `_Outputs` looks at the VIA's pins after each write that could change them. The AY, printer, joysticks, tape motor and keyboard all hang on those.
- `oric_telestrat.c` has what only that has : a second VIA, which chooses between eight banks at $C000, the joysticks, and a 6551. The rest of it is an Atmos with a Microdisc's registers.
- **An empty bank doesn't read the same twice**, as nothing drives the bus. TeleMon reads each byte twice to find out. If it is steady, it takes it for a cartridge, and jumps into it.
- **TeleMon only sends to the serial port if there is a carrier**, so there always is one. Without it, its buffer never empties, and it does nothing but answer interrupts.
- `oric_run.c` does a frame when it is due. The length of a frame isn't fixed (50 or 60Hz), so when it is due is from the Oric's own clock.
- `oric_video.c` queues each line's cells for core 1, 80 bytes each. A line that hasn't changed isn't even queued : a checksum of each is kept, in memory on the chip.
- `oric_keyboard.c` has the keys' positions. They were checked against the table in the ROM, and by typing every character.
- `oric_sound.c` queues writes to the AY for core 1, with their times. Sound is 36ms behind.
