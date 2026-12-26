// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      oric_tape.c
//      Purpose :   The cassette player : tapes are .tap files.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Loading is quick because the ROM's own routines, that wait for a byte or for the start of a file, are caught.
//      Each is a trap, a JAM instruction at its start. What it would have done is done here, and the CPU goes on from
//      its RTS.
//
//      A program with a loader of its own hears the signal instead, at its real speed. That is always there while
//      the motor is on. It waits for a moment after a trap, and is then at the same place on the tape.
//
//      Saving is always caught, and makes a new file beside the tape that is in, or in the storage's top directory.
//      A tape that is in is never written to.
//

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "common_module.h"
#include "storage_module.h"
#include "oric_machine.h"
#include "tape_module.h"
#ifndef RUNTIME
#include "esp_heap_caps.h"
#endif

#define BYTE_AT         (0x2F)                                                      // Both ROMs keep the byte here,
#define SYNC            (0x16)                                                      // and a file starts with these,
#define HEADER_START    (0x24)                                                      // then this.
#define HEADER_SIZE     (9)
#define SYNCS_KEPT      (4)
#define MOST_SAVED      (0x10000 + 64)                                              // In a file
#define MOST_SIZE       (4 * 1024 * 1024)
#define NAME_SIZE       (17)

typedef struct { uint16_t sync,syncEnd,byte,byteEnd,put,putEnd; } ROUTINES;
static const ROUTINES routines[2] = {
    { 0xE735,0xE759,0xE6C9,0xE6FB,0xE65E,0xE68A },                                  // BASIC 1.1 (Atmos)
    { 0xE696,0xE6B9,0xE630,0xE65D,0xE5C6,0xE5F2 }                                   // BASIC 1.0 (Oric-1)
};
static const ROUTINES *now = &routines[0];

static TAPE tape = { .edge = ORITapeEdge };
static uint8_t *data = NULL;
static char where[FS_MAXFILENAMESIZE+1] = "";
static bool fast = true;
static uint8_t *saved = NULL;
static int savedSize = 0;

const char *TPEWhere(void) { return where; }
void TPERewind(void) { TAPRewind(&tape); }
int TPEPosition(void) { return (tape.size == 0) ? 0 : (int)((int64_t)tape.at * 100 / tape.size); }
int64_t KEEPINRAM(TPENext)(void) { return TAPNext(&tape); }
void KEEPINRAM(TPERun)(int64_t t) { if (TAPNext(&tape) <= t) TAPRun(&tape,t); }
bool TPEGetFast(void) { return fast; }
bool TPEIsMoving(void) { return tape.motor && !TAPIsAtEnd(&tape); }
bool TPEIsTurning(void) { return fast && tape.motor && !TAPIsAtEnd(&tape); }

static void *_Allocate(int size) {
    #ifdef RUNTIME
    return malloc(size);
    #else
    return heap_caps_malloc(size,MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    #endif
}

/**
 * @brief      Put the traps in the ROM, that has just been copied.
 */
void TPESetTraps(void) {
    now = &routines[oric.machine == MACHINE_ORIC1];
    MEMTrap(now->put);
    if (fast) { MEMTrap(now->sync);MEMTrap(now->byte); }
}

void TPESetFast(bool on) {
    if (on == fast) return;
    fast = on;
    if (!MEMHasROM() || oric.machine == MACHINE_TELESTRAT) return;                  // (It may be before the machine has started.)
    MEMUseROM(oric.machine);TPESetTraps();
}

bool TPEInsertData(const char *name,uint8_t *d,int size) {
    TAPInsert(&tape,NULL,0);
    free(data);
    data = d;
    snprintf(where,sizeof(where),"%s",name);
    TAPInsert(&tape,data,size);
    return true;
}

bool TPEInsert(const char *name) {
    if (name[0] == '\0') return TPEInsertData("",NULL,0);
    int32_t h = STGIsAvailable() ? FSOpenMode((char *)name,FSMODE_READ) : -1;
    if (h < 0) return false;
    const int32_t size = FSSize(h);
    uint8_t *d = (size > 0 && size <= MOST_SIZE) ? _Allocate(size + 1) : NULL;      // (See tape_module.h)
    const bool ok = d != NULL && FSRead(h,d,size) == size;
    FSClose(h);
    if (!ok) { free(d);return false; }
    d[size] = 0;
    return TPEInsertData(name,d,size);
}

// *******************************************************************************************
//
//                                           Saving
//
// *******************************************************************************************

static void _Put(uint8_t d) {
    if (saved == NULL) saved = _Allocate(MOST_SAVED);
    if (saved == NULL || savedSize >= MOST_SAVED) return;
    if (d == SYNC && savedSize == SYNCS_KEPT && saved[SYNCS_KEPT - 1] == SYNC) return; // (There are hundreds.)
    saved[savedSize++] = d;
}

/**
 * @brief      Write what was saved, in a new file, named from its header.
 */
static void _Save(void) {
    char name[FS_MAXFILENAMESIZE+1],own[NAME_SIZE];
    const int nameAt = SYNCS_KEPT + 1 + HEADER_SIZE,size = savedSize;
    savedSize = 0;
    if (size <= nameAt || saved[SYNCS_KEPT] != HEADER_START || !STGIsAvailable()) return;
    int n = 0;
    for (int i = nameAt;i < size && saved[i] != 0 && n < NAME_SIZE - 1;i++)
        own[n++] = (isalnum(saved[i]) || saved[i] == '-' || saved[i] == ' ') ? saved[i] : '_';
    own[n] = '\0';
    const char *slash = strrchr(where,'/');
    const int directory = (slash == NULL) ? 0 : (int)(slash - where);
    int32_t h = -1;
    for (int i = 1;i < 100 && h < 0;i++) {                                          // One that isn't there already
        char number[8] = "";
        if (i > 1) snprintf(number,sizeof(number),"-%d",i);
        if (snprintf(name,sizeof(name),"%.*s/%s%s.tap",directory,where,n ? own : "saved",number) >= (int)sizeof(name)) return;
        h = FSOpenMode(name,FSMODE_WRITE | FSMODE_NEW);
        if (h < 0 && h != FSERR_FOUND) break;
    }
    const bool ok = h >= 0 && FSWrite(h,saved,size) == size;
    if (h >= 0) FSClose(h);
    LOG(ok ? "Saved %s" : "Can't save %s",name);
}

void KEEPINRAM(TPESetMotor)(bool on,int64_t t) {
    const bool wasOn = tape.motor;
    if (on == wasOn) return;
    TAPSetMotor(&tape,on,t);
    if (!on && savedSize != 0) _Save();
}

// *******************************************************************************************
//
//                                         The traps
//
// *******************************************************************************************

/**
 * @brief      The CPU has stopped, at a JAM. If it is one of these, do it and go on. With no more tape, the ROM
 *             would wait for ever, so it stays there until there is, or an NMI.
 */
bool TPETrapped(void) {
    const uint16_t pc = cpu6502.pc;
    if (!oricMemory.isROMOn || oric.machine == MACHINE_TELESTRAT) return false;
    if (pc == now->put) {
        _Put(cpu6502.a);
        cpu6502.pc = now->putEnd;cpu6502.a = cpu6502.x;                             // (As it ends, with them both back from the stack.)
    } else if (pc == now->sync && fast) {
        if (TAPSync(&tape,ORIClock())) { cpu6502.x = 0;cpu6502.a = SYNC;cpu6502.pc = now->syncEnd; }
    } else if (pc == now->byte && fast) {
        const int d = TAPByte(&tape,ORIClock());
        if (d >= 0) {
            cpu6502.a = oricMemory.ram[BYTE_AT] = d;cpu6502.pc = now->byteEnd;
            cpu6502.p &= ~(M65_P_C | M65_P_Z | M65_P_N);                            // C : its parity was right
            cpu6502.p |= (d & M65_P_N) | ((d == 0) ? M65_P_Z : 0);
        }
    } else return false;
    cpu6502.jammed = false;
    return true;
}
