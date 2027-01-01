# Disks : `shared/parts/wd1793`, and `oric_disk.c`

**The WD1793 works on whole tracks**, every byte of them, as `.dsk` files have them. It finds a sector by looking for its ID as the disk turns. So formatting, odd sector sizes and reading IDs need nothing special.

- Its times are real : 32us for a byte, 5 turns a second, 6 to 30ms for a step.
- `oric_disk.c` has the Microdisc's own two registers. Where they are was found by disassembling its ROM, which also starts Sedoric.
- `oric_disk.c` has the Jasmin's too. Its controller is a WD1770 : `is1770` is for its status bits, and the few other differences. Its DRQ is the CPU's interrupt.
- `DSKKind` looks for code that uses the Jasmin's registers in a disk's first sector, to know which to fit.
- A `.dsk` file that starts `MFM_DISK` can be written. One that starts `ORICDISK` has only the sectors, so its tracks are made up, and it can't.
- Only the tracks that changed are saved, a second after the disk was last used.
