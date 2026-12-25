// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      tape_module.h
//      Purpose :   A cassette, from a .tap file : its signal, and its bytes.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    const uint8_t *data;                                                            // The file. NULL for no tape
    int size,at;                                                                    // and where in it the tape is
    bool motor;
    int64_t next;                                                                   // When the signal next changes
    bool level;
    int bit;                                                                        // Of this byte, with its start, parity and stop bits
    int ones;                                                                       // Bits of 1 still to come before it : a gap
    int leader;                                                                     // $16s still to come, that the file has only a few of
    int headerEnd,dataEnd;                                                          // Where these are, or -1. There is a gap after each
    void (*edge)(bool level,int64_t at);                                            // The machine's : the signal has changed
} TAPE;

void TAPInsert(TAPE *t,const uint8_t *data,int size);                               // There must be a 0 after the data.
void TAPRewind(TAPE *t);
bool TAPIsAtEnd(const TAPE *t);
void TAPSetMotor(TAPE *t,bool on,int64_t now);
//
//      Its signal, as time passes (in microseconds, which are the Oric's cycles).
//
int64_t TAPNext(const TAPE *t);                                                     // When something will next happen
void TAPRun(TAPE *t,int64_t now);                                                   // Bring it up to date
//
//      Its bytes, for a ROM's routines that are caught. The signal then waits for a while, and goes on from there.
//
bool TAPSync(TAPE *t,int64_t now);                                                  // Go to the next $16 $16 $16. false if there is none
int TAPByte(TAPE *t,int64_t now);                                                   // The next byte, -1 at the end
