// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      oric_memory.c
//      Purpose :   The Oric's memory, as its 6502 sees it.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Each page of 256 bytes has a pointer to where it is read, and one to where it is written. Page 3 has none, as
//      that is the chips.
//
//          $0000-$BFFF     RAM, with the screen at its top
//          $0300-$03FF     The chips
//          $C000-$FFFF     The ROM. A disk interface can make it RAM, with its own EPROM at the
//                          top ($E000 for the Microdisc, $F800 for the Jasmin) or not.
//
//      A Telestrat has eight banks there, which are RAM and cartridges.
//
//      A trap is a JAM instruction put in the ROM's copy. The debugger and so on are shown the ROM as it was.
//

#include <stdlib.h>
#include <string.h>
#include "common_module.h"
#include "oric_machine.h"
#ifndef RUNTIME
#include "esp_heap_caps.h"
#endif

#define PAGES           (256)
#define CHIPS_PAGE      (0x03)
#define ROM_PAGE        (ORIC_ROM_AT >> 8)
#define MICRODISC_PAGE  (0xE0)
#define JASMIN_PAGE     (0xF8)
#define JAM             (0x02)
#define FILL_BLOCK      (128)                                                       // New RAM is this many $00s, then $FFs

ORICMEMORY oricMemory;
M65STATE cpu6502;

static const uint8_t *readPage[PAGES];                                              // NULL : the chips
static uint8_t *writePage[PAGES];
static uint8_t nowhere[PAGES];                                                      // Where writes to the ROM go
#define BANKS           (8)

static const uint8_t *rom[ORIC_ROMS],*eprom,*romNow;
static uint16_t romMask = ORIC_ROM_SIZE - 1;                                        // TeleMatic's is 8K, so it is there twice
static int epromPage = MICRODISC_PAGE;

bool MEMInitialise(void) {
    #ifdef RUNTIME
    oricMemory.ram = malloc(0x10000);oricMemory.rom = malloc(ORIC_ROM_SIZE);
    #else
    oricMemory.ram = heap_caps_malloc(0x10000,MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    oricMemory.rom = heap_caps_malloc(ORIC_ROM_SIZE,MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    #endif
    return oricMemory.ram != NULL && oricMemory.rom != NULL;
}

void MEMSetROMs(const uint8_t *const *roms) { memcpy(rom,roms,sizeof(rom)); }
bool MEMHasJasmin(void) { return rom[ROM_JASMIN] != NULL; }
void MEMUseEPROM(bool isJasmin) { eprom = rom[isJasmin ? ROM_JASMIN : ROM_MICRODISC];epromPage = isJasmin ? JASMIN_PAGE : MICRODISC_PAGE; }

bool MEMHasTelestrat(void) { return rom[ROM_TELEMON] != NULL; }

void MEMUseROM(int machine) {
    if (machine == MACHINE_TELESTRAT) { MEMUseBank(BANKS - 1);return; }
    romNow = rom[(machine == MACHINE_ORIC1) ? ROM_ORIC1 : ROM_ATMOS];romMask = ORIC_ROM_SIZE - 1;
    memcpy(oricMemory.rom,romNow,ORIC_ROM_SIZE);
}
bool MEMHasROM(void) { return romNow != NULL; }
uint8_t MEMReadROM(uint16_t a) { return romNow[a & romMask]; }
void MEMTrap(uint16_t address) { oricMemory.rom[address - ORIC_ROM_AT] = JAM; }

/**
 * @brief      What is at $C000-$FFFF. The EPROM is only there if the ROM isn't.
 */
void MEMMap(bool isROMOn,bool isEPROMOn) {
    oricMemory.isROMOn = isROMOn;oricMemory.isEPROMOn = isEPROMOn = isEPROMOn && !isROMOn;
    for (int p = 0;p < PAGES;p++) {
        uint8_t *ram = oricMemory.ram + p * 256;
        readPage[p] = writePage[p] = (p == CHIPS_PAGE) ? NULL : ram;
        if (p < ROM_PAGE) continue;
        if (isROMOn) { readPage[p] = oricMemory.rom + (p - ROM_PAGE) * 256;writePage[p] = nowhere; }
        if (isEPROMOn && p >= epromPage) { readPage[p] = eprom + (p - epromPage) * 256;writePage[p] = nowhere; }
    }
}

/**
 * @brief      A Telestrat's cartridges are read from where they were loaded. Where there is none, nothing drives the bus, and
 *             reading it is left to ORIReadChip().
 */
void KEEPINRAM(MEMUseBank)(int bank) {
    static const int8_t inBank[BANKS] = { -1,-1,-1,-1,ROM_TELEMATIC,ROM_TELEASS,ROM_HYPERBASIC,ROM_TELEMON };
    const uint8_t *data = (inBank[bank] < 0) ? NULL : rom[inBank[bank]];
    oricMemory.isROMOn = data != NULL;oricMemory.isEPROMOn = false;oricMemory.bank = bank;
    if (data != NULL) { romNow = data;romMask = (inBank[bank] == ROM_TELEMATIC) ? TELEMATIC_SIZE - 1 : ORIC_ROM_SIZE - 1; }
    for (int p = ROM_PAGE;p < PAGES;p++) {
        writePage[p] = (bank == 0) ? oricMemory.ram + p * 256 : nowhere;
        readPage[p] = (bank == 0) ? writePage[p] : (data == NULL) ? NULL : data + ((p * 256) & romMask);
    }
}

void MEMReset(void) {
    for (int a = 0;a < 0x10000;a++) oricMemory.ram[a] = (a & FILL_BLOCK) ? 0xFF : 0;
}

uint8_t MEMPeek(uint16_t a) {
    if (a >= ORIC_ROM_AT && oricMemory.isROMOn) return MEMReadROM(a);
    const uint8_t *p = readPage[a >> 8];
    return (p == NULL) ? oricMemory.ram[a] : p[a & 0xFF];
}

void MEMPoke(uint16_t a,uint8_t d) {
    if (a >= ORIC_ROM_AT && oricMemory.isROMOn) oricMemory.rom[a - ORIC_ROM_AT] = d; else oricMemory.ram[a] = d;
}

// *******************************************************************************************
//
//                                         The 6502
//
// *******************************************************************************************

static inline __attribute__((always_inline)) uint8_t _Read(uint16_t a,int left) {
    const uint8_t *p = readPage[a >> 8];
    return __builtin_expect(p == NULL,0) ? ORIReadChip(a,left) : p[a & 0xFF];
}

static inline __attribute__((always_inline)) void _Write(uint16_t a,uint8_t d,int left) {
    uint8_t *p = writePage[a >> 8];
    if (__builtin_expect(p == NULL,0)) ORIWriteChip(a,d,left); else p[a & 0xFF] = d;
}

static inline __attribute__((always_inline)) uint8_t _Fetch(uint16_t a) {
    const uint8_t *p = readPage[a >> 8];
    return __builtin_expect(p == NULL,0) ? oricMemory.ram[a] : p[a & 0xFF];
}

#define M65_CPU                     cpu6502
#define M65_NAME(n)                 CPU##n##6502
#define M65_READ(a,left)            _Read(a,left)
#define M65_WRITE(a,d,left)         _Write(a,d,left)
#define M65_FETCH(a)                _Fetch(a)
#define M65_WRITE_RMW(a,o,d,left)   { if (writePage[(a) >> 8] == NULL) _Write(a,o,(left) + 1);_Write(a,d,left); }
#include "m65_execute.h"
