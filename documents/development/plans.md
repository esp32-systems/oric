# Plans

**Tick each box the moment that part is done.**

## What the owner asked for

On 25th December 2026 : "create an emulator for the oric atmos here using the reference as a basis. I will find the ROMs and Games for testing". The reference is `/aux/systems/common/reference.md`.

## Decisions

- It is an Oric-1 as well, as the ROMs supplied had both, and many programs need one.
- The Microdisc is the disk interface, as at least 149 of the 221 disks supplied start with it.
- The owner, 25th December 2026 : it goes to `esp32-systems/oric`, has a Jasmin, and may use the board when the other sessions don't need it.
- Tapes load by catching the ROM, but the signal is always there too.
- The whole program is GPL v3, as the 6502 is partly xemu's.

## Phases

- [x] 1. The first documents, and the repository
- [x] 2. The framework, renamed. `testdisplay` builds for the PC, and the emulator for the board
- [x] 3. The CPU, tested
- [x] 3a. Its speed on the board : 15% of core 0
- [x] 4. Memory, interrupts and timers, `control.py`, the debugger
- [x] 5. The picture and the keyboard
- [x] 6. Tapes, then disks
- [x] 7. The menu and settings
- [x] 8. Sound
- [x] 9. Turbo, on the PC
- [x] 10. Real programs, and comparing with MAME
- [x] 11. The rest of the documents
- [x] 12. The Jasmin
- [x] 13. Run it on the board. The owner says that the keyboard, video and sound work
- [x] 14. The Telestrat, which the owner asked for on 25th December 2026. It works on the board too
- [x] 15. A release, v1.0, whose files were tried on Linux, Windows (Wine) and the board. Then the repository was made public, as the owner asked, on 25th December 2026
- [ ] 16. Version 1.1 : empty disks

## Put off till later

| Question | What was done meanwhile |
| --- | --- |
| All three ROMs are needed, even for an Atmos with no disk. Is that right ? | It is, as in the other systems. The Jasmin's can be left out |
