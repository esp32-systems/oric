# Sources

**No code was copied from any source in the first table** : they were read for facts, or run to compare with.

| Source | What was taken from it |
| --- | --- |
| The ROMs, disassembled | The tape's routines and signal, the keyboard, the Microdisc's and Jasmin's addresses, how TeleMon finds banks |
| MAME 0.289 | Run, to compare the picture and ten disks with. Its `jasmin.cpp` was read for the registers |
| CLK, https://github.com/TomHarte/CLK | Its Microdisc and Jasmin were read for the registers |
| cc65's `telestrat.inc`, `telestrat.s`, `atmos-ijk.s` and `atmos-pase.s`, https://github.com/cc65/cc65 | How the joystick interfaces are read |
| SingleStepTests' 6502 | Tests of each instruction. Downloaded by the test |

What the ROMs are is in `../roms.md`. They are not free to publish, and aren't in the repository. Nor are the tapes and disks that it was tried with.

## Code from the owner's other projects

| | From | |
| --- | --- | --- |
| `environment`, `runtime`, `scripts`, `cpu6502`, `via`, `control`, `roms`, `display`, `usb`, `hid`, `keyboard`, `sound`, `storage`, `network`, `common`, the menu and settings | `commodore-128`, `aaca093` | Names changed. The VIA has a correction, and the 6502 an addition |
| `ay8912` | `atariste`'s `ym2149`, `1756fa5` | It and NABU's and Aquarius+'s AY-3-8910 were compared. This has the chip's own way of counting. NABU's levels were used |
| `oric_sound.c` | `atariste`'s `atariste_sound.c` | The queue and its timing |

`wd1793`, `ula`, `tape` and `oric` are new. `atariste`'s WD1772 was looked at, but it moves whole sectors by DMA, and the Oric's CPU moves each byte.

## Code by others

| | |
| --- | --- |
| `cpu6502` (`m65_execute.h`, `m65_state.c`) | Partly from xemu, by LGB. **GPL v2 or later**, so the whole program is GPL |
| `display/src/lt8912b.c`, `esp_lcd_lt8912b.h` | Espressif's HDMI bridge driver, Apache 2.0 |
| `common/src/font.c` | The font, from the Neo6502 firmware, MIT |
| `storage/src/usbkey.c` | By Veselin Sladkov and the owner. It has no licence notice |
| TinyUSB, ESP-IDF, esp_codec_dev | Downloaded when building |

**The licence is GPL version 3** (`LICENSE`), as the C128's is, with the parts by others in `NOTICE`.
