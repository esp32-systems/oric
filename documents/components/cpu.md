# The 6502 : `components/cpu6502`

The C128's, with every undocumented instruction. It passes all of SingleStepTests' (186,544 tests).

One thing was added : `jamLeft`. When a JAM instruction stops it, it says how many cycles it had left. The tape's traps are JAMs, so without this each would take up to a whole line's time.

The debugger (Scroll Lock) is the C128's, without its Z80. F3 shows all the RAM, then the ROM with F6.
