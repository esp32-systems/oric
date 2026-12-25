# The picture : `components/ula`

`ULAFetch` works out a line : 40 cells, each 6 pixels, an ink and a paper. The start of `ula.c` lists the attributes.

- The mode (hires, 50Hz) is the only attribute that is kept from line to line, and it works in the middle of one.
- Every line is worked out even if it isn't drawn, as it can change the mode.
- `source/tests/mame/compare.py` compares it with MAME's, for screens of random bytes. Ten were the same, pixel for pixel.
