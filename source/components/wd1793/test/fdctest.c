// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      fdctest.c
//      Purpose :   Tests the WD1793 : it formats a disk, writes it, and reads it back.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "wd1793_module.h"

#define TRACK_SIZE      (6400)
#define TRACKS          (42)
#define SECTORS         (17)

static int failed = 0;
static void _Check(const char *what,bool ok) { printf("%-60s %s\n",what,ok ? "ok" : "WRONG");if (!ok) failed++; }

static FDC f;
static int64_t now = 0;
static uint8_t buffer[TRACK_SIZE * 2];

/**
 * @brief      Do a command, as a program does : look every few microseconds, and move each byte.
 *
 * @return     Its status
 */
static uint8_t _Do(uint8_t command,int *count) {
    const bool isWrite = (command & 0xE0) == 0xA0 || (command & 0xF0) == 0xF0;
    int n = 0;
    FDCWrite(&f,0,command,now);
    for (int64_t end = now + 5000000;!f.interrupt && now < end;now += 9) {
        FDCRun(&f,now);
        if (!f.request) continue;
        if (isWrite) FDCWrite(&f,3,buffer[n],now); else buffer[n] = FDCRead(&f,3,now);
        if (n < (int)sizeof(buffer) - 1) n++;
    }
    if (count != NULL) *count = n;
    return FDCRead(&f,0,now);
}

static uint8_t *_Fill(uint8_t *p,uint8_t d,int n) { memset(p,d,n);return p + n; }

static void _MakeFormat(int track,int side) {
    uint8_t *p = _Fill(buffer,0x4E,40);
    for (int s = 1;s <= SECTORS;s++) {
        p = _Fill(p,0,12);p = _Fill(p,0xF5,3);*p++ = 0xFE;*p++ = track;*p++ = side;*p++ = s;*p++ = 1;*p++ = 0xF7;
        p = _Fill(p,0x4E,22);p = _Fill(p,0,12);p = _Fill(p,0xF5,3);*p++ = 0xFB;p = _Fill(p,0x40 + s,256);*p++ = 0xF7;
        p = _Fill(p,0x4E,30);
    }
    _Fill(p,0x4E,buffer + sizeof(buffer) - p);
}

int main(void) {
    int count;
    FDCReset(&f);
    _Check("No disk : not ready",_Do(0x80,NULL) & 0x80);
    f.disk[0] = (FDCDISK){ .data = calloc(2 * TRACKS,TRACK_SIZE),.tracks = TRACKS,.sides = 2,.trackSize = TRACK_SIZE };
    f.head[0] = 10;
    _Check("Restore : at track 0",(_Do(0x00,NULL) & 0x04) && f.head[0] == 0 && f.track == 0);
    FDCWrite(&f,3,5,now);
    const int64_t start = now;
    _Do(0x10,NULL);
    _Check("Seek : at track 5, in 5 steps of 6ms",f.head[0] == 5 && f.track == 5 && now - start > 29000 && now - start < 32000);
    f.side = 1;
    f.sector = 1;
    _Check("Not formatted : no sector is found",_Do(0x80,NULL) & 0x10);
    _MakeFormat(5,1);
    _Check("Write a track",(_Do(0xF0,NULL) & 0x7F) == 0 && f.disk[0].isChanged[1][5]);
    f.sector = 7;
    uint8_t s = _Do(0x80,&count);
    _Check("Read a sector of it",s == 0 && count == 256 && buffer[0] == 0x47 && buffer[255] == 0x47);
    for (int i = 0;i < 256;i++) buffer[i] = i ^ 0x5A;
    s = _Do(0xA0,&count);
    _Check("Write a sector",s == 0 && count == 256);
    memset(buffer,0,sizeof(buffer));
    s = _Do(0x80,&count);
    bool same = s == 0 && count == 256;
    for (int i = 0;i < 256;i++) same = same && buffer[i] == (i ^ 0x5A);
    _Check("and read it back",same);
    f.sector = 8;_Do(0x80,NULL);
    _Check("The next sector is as it was",buffer[0] == 0x48);
    f.sector = 1;
    s = _Do(0x90,&count);
    _Check("Read all of them : it ends as there is no 18th",(s & 0x10) && count == SECTORS * 256 && f.sector == SECTORS + 1);
    s = _Do(0xC0,&count);
    _Check("Read an ID",s == 0 && count == 6 && buffer[0] == 5 && buffer[1] == 1 && buffer[3] == 1);
    uint8_t *track = f.disk[0].data + (TRACKS + 5) * TRACK_SIZE;
    for (int i = 0;i < TRACK_SIZE - 1;i++) if (track[i] == 0x49 && track[i + 1] == 0x49) { track[i] = 0;break; } // In sector 9
    f.sector = 9;
    _Check("One byte changed : its CRC is wrong",_Do(0x80,NULL) == 0x08);
    f.disk[0].isProtected = true;f.sector = 7;
    _Check("Protected : it can't be written",_Do(0xA0,NULL) & 0x40);
    f.sector = 30;
    FDCWrite(&f,0,0x80,now);now += 1000;FDCWrite(&f,0,0xD0,now);
    _Check("Stopping a command",!FDCIsBusy(&f) && !(FDCRead(&f,0,now) & 1) && !f.interrupt);
    f.is1770 = true;FDCReset(&f);
    _Check("WD1770 : nothing has turned yet",(FDCRead(&f,0,now) & 0xA0) == 0);
    _Check("After a restore, the motor is on and up to speed",(_Do(0x00,NULL) & 0xA4) == 0xA4);
    now += 3000000;
    _Check("3 seconds later it is off, but says it got there",(FDCRead(&f,0,now) & 0xA0) == 0x20);
    f.disk[0].isProtected = false;f.track = 5;f.head[0] = 5;f.side = 1;f.sector = 7;
    _Check("It doesn't compare the side",_Do(0x82,&count) == 0x80 && count == 256);
    f.drive = 1;
    _Check("No disk : the sector isn't found",_Do(0x80,NULL) & 0x10);
    printf("WD1793 %s\n",failed ? "FAILED" : "passed");
    return failed != 0;
}
