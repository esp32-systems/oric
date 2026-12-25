# The VIA, the AY-3-8912, and the printer

**The VIA** is the C128's, with one correction. Timer 1 as a one shot sets its flag once. If free running was then turned on, it set it again each time it reached 0. Now it doesn't, until the timer is written.

The Oric's ROM shows that this must be so. After `CLOAD` the timer has 208 in its latch, and the ROM allows interrupts and turns on free running before it writes the timer. With an interrupt each 210 cycles its routine never ends, and the stack fills up. MAME's counts on from $FFFF instead, which would do as well here.

**The AY-3-8912** is from `atariste`'s YM2149. That has an envelope of 32 levels, and this has 16. The CPU has a copy of the registers, and core 1 has the one that makes the sound.

**The printer** gets a character when the strobe is low for a moment. `CSAVE` holds it low for much longer, and that isn't one.
