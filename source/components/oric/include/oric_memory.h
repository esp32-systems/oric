// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      oric_memory.h
//      Purpose :   The Oric's memory, as its 6502 sees it.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "cpu6502.h"

#define ORIC_ROM_SIZE   (0x4000)
#define ORIC_EPROM_SIZE (0x2000)                                                    // The Microdisc's
#define ORIC_JASMIN_SIZE (0x0800)                                                   // The Jasmin's
#define TELEMATIC_SIZE  (0x2000)
#define ORIC_ROM_AT     (0xC000)

typedef struct {
    uint8_t *ram;                                                                   // All 64K. The top 16K is under the ROM, and only a disk interface can use it.
    uint8_t *rom;                                                                   // The ROM that is in use, with its traps
    bool isROMOn,isEPROMOn;                                                         // A disk interface changes these. Without one the ROM is always there.
    int bank;                                                                       // The Telestrat's
} ORICMEMORY;

extern ORICMEMORY oricMemory;
extern M65STATE cpu6502;

bool MEMInitialise(void);                                                           // false if there isn't enough
void MEMSetROMs(const uint8_t *const *roms);                                        // In ORICROM's order. These must stay.
bool MEMHasROM(void);
uint8_t MEMReadROM(uint16_t address);                                               // Without its traps
void MEMUseROM(int machine);                                                        // Also puts it back as it was, without traps
void MEMUseBank(int bank);                                                          // The Telestrat's, 0-7
void MEMUseEPROM(bool isJasmin);                                                    // Which is there when MEMMap() says so
bool MEMHasJasmin(void);                                                            // Its ROM was found
bool MEMHasTelestrat(void);                                                         // and TeleMon
void MEMTrap(uint16_t address);                                                     // The 6502 is to stop here, in the ROM
void MEMReset(void);                                                                // As it is when it is turned on
void MEMMap(bool isROMOn,bool isEPROMOn);
uint8_t MEMPeek(uint16_t address);                                                  // As the CPU sees it, but the I/O page is what is in the RAM there
void MEMPoke(uint16_t address,uint8_t d);                                           // ROM too
void CPUReset6502(void);
int CPUExecute6502(int cycles);
