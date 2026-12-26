# The real machine

Facts that the emulator is built on, and how each is known. "Known" means from general knowledge, and not checked any further.

| Fact | How it is known |
| --- | --- |
| A 6502 at 1MHz, 64K of RAM, a ROM at $C000 | It starts |
| 64 cycles in a line, 312 lines (50Hz) or 264 (60Hz) | Known |
| The VIA is at $0300, and again each 16 bytes to $03FF | Known. The ROM uses it there |
| CA2 and CB2 are the AY's BC1 and BDIR | The ROM, and it plays |
| Port B : 0-2 keyboard row, 3 sense, 4 strobe, 6 tape motor, 7 tape out | The ROM |
| CB1 is the tape's input, on its rising edge | The ROM |
| The keyboard's positions | The ROM's table, and typing every character |
| Attributes | MAME's picture, for ten random screens |
| Flashing is 16 frames off, 16 on | MAME's picture |

## The tape

A bit is a short half (about 208us), then 208us for a 1 or 416us for a 0. The ROM times from one rising edge to the next, and anything under 512us is a 1. A byte is a 0, eight bits from the lowest, odd parity, then 1s.

| | BASIC 1.1 | BASIC 1.0 |
| --- | --- | --- |
| Read a byte, and its RTS | $E6C9, $E6FB | $E630, $E65D |
| Find the start | $E735, $E759 | $E696, $E6B9 |
| Write a byte | $E65E, $E68A | $E5C6, $E5F2 |

All were found by disassembling the ROMs.

## The Microdisc

| | |
| --- | --- |
| $0310-$0313 | The WD1793 : status or command, track, sector, data |
| $0314 written | 0 interrupt on, 1 BASIC ROM on, 4 side, 5-6 drive, 7 EPROM off |
| $0314 read | Bit 7 is 0 when it wants an interrupt |
| $0318 read | Bit 7 is 0 when it wants a byte moved |
| $E000-$FFFF | Its EPROM. $C000-$DFFF is then RAM |

The addresses are in its ROM. What the bits do is known, and it starts Sedoric 1, 2 and 3. A file was saved with Sedoric 3 and loaded again.

## The Jasmin

| | |
| --- | --- |
| $03F4-$03F7 | The WD1770 : status or command, track, sector, data. DRQ interrupts the CPU. INTRQ isn't connected |
| $03F8 | Bit 0 : side |
| $03F9 | 0 resets the WD1770 |
| $03FA | 1 : $C000-$FFFF is RAM |
| $03FB | 1 : the BASIC ROM is off, and its own is at $F800 |
| $03FC-$03FF | 1 : choose drive A, B, C, D |

Its ROM uses all of these but the RAM and the side. What those do is from CLK's and MAME's source. The ROM looks at the WD1770's "spun up" bit 2.4 seconds after a restore, when the motor has stopped again, so the bit has to stay. If both $03FA and $03FB are 1, this has RAM, as CLK does ; MAME has the ROM.

## The Telestrat

| | |
| --- | --- |
| $0300-$030F | The VIA, as on an Atmos |
| $0310-$0318 | As the Microdisc's, but $0314 doesn't change the ROMs |
| $031C-$031F | A 6551 : data, status, command, control. TeleMon marks a byte that came with an error as `$B0` and the status bits |
| $0320-$032F | Another VIA. Port A bits 0-2 are the bank at $C000. Port B is the joysticks : bits 4 to 0 are up, down, fire, left, right, and bit 6 or 7 as a 0 chooses one |

Bank 0 is RAM, 4 TeleMatic (8K, twice), 5 TeleAss, 6 HyperBasic and 7 TeleMon, where it starts. The addresses are from cc65's `telestrat.inc`, the banks from MAME, and the rest from TeleMon's own code. MAME's empty banks read as 0, so TeleMon says there is 67K of RAM. Here it says 64K.

## Joysticks

On the printer's port. Bits 6 and 7 are outputs, and choose the joystick.

| | IJK | PASE |
| --- | --- | --- |
| Chosen by | A 0 : bit 7 left, 6 right, with the strobe low | A 1 : bit 7 left, 6 right |
| Up, down, left, right, fire | Bits 4, 3, 1, 0, 2 | Bits 4, 3, 0, 1, 5 |
