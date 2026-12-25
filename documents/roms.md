# ROMs

The Oric needs three. None is in the repository, or built in.

## Where they go

**`/roms/oric/` on the SD card**, each as a file of its own, with the name it has below.

- If any is missing, or is the wrong size, the display lists it. It starts by itself when they are all there.
- They can be sent to a board that is running, even one that is waiting for them : `python3 source/scripts/control.py roms`.
- **On the PC** the "SD card" is the `-storage` directory, so it is `roms/oric/` in that. If they aren't there, `build/roms/oric/`, beside the program, is looked in.

## What is needed

| File | Bytes | What it is | SHA-256 |
| --- | --- | --- | --- |
| `basic11b.rom` | 16384 | BASIC 1.1, the Oric Atmos's | `ed28568574716eef5d7c0fde2568d7a47a6e4b1fbca81daff3be05e45723466d` |
| `basic10.rom` | 16384 | BASIC 1.0, the Oric-1's | `83d341dab126092f7a6d56f6a92bca0643ff3aa6529d896085004f958c9be2ff` |
| `microdis.rom` | 8192 | The Microdisc's | `1b82882eeaddba463e3f89218fd9eb30147345e540bbccf96bf30c14d2e45941` |

The names are MAME's. The sums are of the files that the owner supplied, on 25th December 2026. MAME lists `basic11b.rom` and `microdis.rom` with the same checksums as these have.

## Getting them

- **Your own Oric and Microdisc** : read from the chips.
- No project was found that has the right to give them away. So there is no link here.

If you have them in a zip file or a directory, whatever they are called, this finds them by their sums and puts them in `build/roms/oric` :

```
python3 source/scripts/getroms.py <zip file or directory>
```

## May they be published?

No. The BASIC is Tangerine's and Microsoft's, and the Microdisc's is Oric International's. Nothing was found that allows it.
