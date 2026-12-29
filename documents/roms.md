# ROMs

The Oric needs three. The others are only for a Jasmin or a Telestrat. None is in the repository, or built in.

## Where they go

**`/systems/roms/oric/` on the SD card**, each as a file of its own, with the name it has below.

- If any is missing, or is the wrong size, the display lists it. It starts by itself when they are all there.
- They can be sent to a board that is running, even one that is waiting for them : `python3 source/scripts/control.py roms`. One that is already running a machine must be restarted to use new ones.
- **On the PC** the "SD card" is the `-storage` directory, so it is `systems/roms/oric/` in that. If they aren't there, `build/roms/oric/`, beside the program, is looked in.

## What is needed

| File | Bytes | What it is | SHA-256 |
| --- | --- | --- | --- |
| `basic11b.rom` | 16384 | BASIC 1.1, the Oric Atmos's | `ed28568574716eef5d7c0fde2568d7a47a6e4b1fbca81daff3be05e45723466d` |
| `basic10.rom` | 16384 | BASIC 1.0, the Oric-1's | `83d341dab126092f7a6d56f6a92bca0643ff3aa6529d896085004f958c9be2ff` |
| `microdis.rom` | 8192 | The Microdisc's | `1b82882eeaddba463e3f89218fd9eb30147345e540bbccf96bf30c14d2e45941` |
| `jasmin.rom` | 2048 | The Jasmin's. **It can be left out**, and then there is no Jasmin | `60d9aaaa7e787080779acbf8ad7af81fe9b8851af5e395c2f3bf10c114a76a23` |

These four are only for a Telestrat, and any can be left out :

| File | Bytes | What it is | SHA-256 |
| --- | --- | --- | --- |
| `telmon24.rom` | 16384 | TeleMon 2.4. **Without it there is no Telestrat** | `0ed991887342fba9e4b71668ff4c14ed93c2b3a19b4874dd0282404a1c442094` |
| `hyperbas.rom` | 16384 | HyperBasic 2.0b | `08eaf63a55a7659a6da7c91cf4a57bb0e2e21ff856d0957928605aa5feed09c6` |
| `teleass.rom` | 16384 | TeleAss 1.0a, an assembler | `49921a9f932f7ecc2947b9b08f0451a393dc48f55317209c44338dc8bcf227ee` |
| `telmatic.rom` | 8192 | TeleMatic 2.0b, for a Minitel | `f213042b9b166b443b8a5a336a325ba4a2ae9482db369754932a7b3c802ed980` |

The names are MAME's. The sums are of the files that the owner supplied, on 25th December 2026. MAME lists all eight with the same CRC-32s as these have.

## Getting them

- **Your own Oric, Microdisc and Jasmin** : read from the chips.
- No project was found that has the right to give them away. So there is no link here.

If you have them in a zip file or a directory, whatever they are called, this finds them by their sums and puts them in `build/roms/oric` :

```
python3 source/scripts/getroms.py <zip file or directory>
```

## May they be published?

No. The BASIC is Tangerine's and Microsoft's, and the Microdisc's and the Telestrat's are Oric International's. The Jasmin's is Tran's. Nothing was found that allows it.
