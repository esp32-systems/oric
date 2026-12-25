# To do

Outstanding work only. A thing is taken out when it is done.

## On the board

- The Telestrat, the Oric-1, `-realtape` and the printer haven't been tried there, only on the PC.

## On the PC

- Play more of the games. Most have only been seen to start.
- Play a game with the Windows version. GitHub only starts it, and sees that it asks for its ROMs.

## Could be added

- A way to make a blank disk, from the menu or `control.py`. Now it needs a `.dsk` file from somewhere else.
- The 16K Oric-1.
- Something on the Telestrat's serial port, and its other cartridges (TeleForth and Stratoric are among the tapes supplied).
- Attributes changed while a line is being shown.
- `.wav` files as tapes.
- Reading joysticks through a real game that uses IJK's or PASE's interface.
- The wire from the ULA's sync to the VIA, that some later demos want.

## For the other systems

- The VIA here has a correction (`components/peripherals.md`) that the C128's hasn't. The C65's and X16's have the same part, and need looking at : after a one shot, turning on free running doesn't set timer 1's flag until the timer is written. The Oric's ROM needs it.
