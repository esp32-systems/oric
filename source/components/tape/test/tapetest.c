// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      tapetest.c
//      Purpose :   Tests the cassette : its signal, listened to as the ROM does, and its bytes.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tape_module.h"

#define ONE_MOST        (512)                                                       // The ROM : a shorter time between rising edges is a 1
#define SPARE           (400)

static int failed = 0;
static void _Check(const char *what,bool ok) { printf("%-60s %s\n",what,ok ? "ok" : "WRONG");if (!ok) failed++; }

static int64_t lastRise;
static uint8_t heard[8192];
static int heardCount,bitAt,parity,badParity;
static uint8_t now;

static void _Edge(bool level,int64_t at) {
    if (!level) return;
    const int bit = (at - lastRise) < ONE_MOST;
    lastRise = at;
    if (bitAt == 0) { if (!bit) { bitAt = 1;now = 0;parity = 0; }return; }          // Waiting for a start bit
    if (bitAt <= 8) { now |= bit << (bitAt - 1);parity ^= bit;bitAt++;return; }
    if ((parity ^ bit) != 1) badParity++;                                           // Odd
    if (heardCount < (int)sizeof(heard)) heard[heardCount++] = now;
    bitAt = 0;
}

int main(void) {
    uint8_t file[1024] = { 0x16,0x16,0x16,0x24,0,0,0x80,0xC7,0x06,0x2B,0x05,0x00,0,'A',0 }; // $0500-$062B : 300 bytes
    const int headerEnd = 15,size = headerEnd + 300;
    for (int i = headerEnd;i < size;i++) file[i] = i * 7;
    memset(file + headerEnd + 20,0x16,8);                                           // This isn't the start of a file.
    TAPE t = { .edge = _Edge };
    TAPInsert(&t,file,size);
    _Check("No signal with the motor off",TAPNext(&t) > 1000000000);
    TAPSetMotor(&t,true,0);
    for (int64_t at = 0;at < 20000000 && !TAPIsAtEnd(&t);at += 37) TAPRun(&t,at);
    int p = 0;
    while (p < heardCount && heard[p] == 0x16) p++;
    _Check("A leader of over 250 $16s",p > 250);
    _Check("Then exactly the file's bytes",heardCount - p == size - 3 && memcmp(heard + p,file + 3,size - 3) == 0);
    _Check("With the right parity",badParity == 0);
    _Check("At about 2400 baud : 13 bits in 5 to 8ms",lastRise / heardCount > 5000 && lastRise / heardCount < 8000);

    TAPRewind(&t);
    bool same = TAPSync(&t,0);
    for (int i = 0;i < size;i++) same = same && TAPByte(&t,0) == file[i];
    _Check("The same, a byte at a time",same && TAPByte(&t,0) == -1);
    _Check("Nothing more to find",!TAPSync(&t,0));

    memset(file + size - 1,0,SPARE);
    TAPInsert(&t,file,size - 1);
    TAPSync(&t,0);
    int count = 0;
    while (TAPByte(&t,0) >= 0) count++;
    _Check("A file a byte short has one more",count == size);
    printf("Tape %s\n",failed ? "FAILED" : "passed");
    return failed != 0;
}
