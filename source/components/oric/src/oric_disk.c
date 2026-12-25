// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      oric_disk.c
//      Purpose :   The Microdisc : its registers, and disks from .dsk files.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      $0310-$0313 are the WD1793's. Then :
//
//          $0314 (write)   0       Allow its interrupt         5,6     Drive
//                          1       The BASIC ROM is on         7       The EPROM is off
//                          4       Side
//          $0314 (read)    7       0 if it wants an interrupt
//          $0318 (read)    7       0 if it wants a byte moved
//
//      A .dsk file has 256 bytes first, then 6400 for each track, all of side 0's then all of side 1's. An older kind
//      has only the sectors, so the rest of each track is made up, and it can't be written to.
//
//      What is written is saved to the file a second after the disk was last used.
//

#include <stdlib.h>
#include <string.h>
#include "common_module.h"
#include "oric_machine.h"
#include "storage_module.h"
#ifndef RUNTIME
#include "esp_heap_caps.h"
#endif

#define TRACK_SIZE      (6400)
#define HEADER_SIZE     (256)
#define SECTOR_SIZE     (256)
#define SECTORS_MOST    (19)                                                        // That fit
#define CONTROL         (4)
#define DATA_WANTED     (8)
#define ALLOW_IRQ       (0x01)
#define ROM_ON          (0x02)
#define SIDE            (0x10)
#define EPROM_OFF       (0x80)
#define NOT_WANTED      (0x80)
#define SAVE_AFTER      (ORIC_CLOCK)

static char where[FDC_DRIVES][FS_MAXFILENAMESIZE+1];
static uint8_t control = 0;
static int64_t lastUsed = 0;

const char *DSKWhere(int drive) { return where[drive]; }

static uint32_t _Word(const uint8_t *p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24); }

// *******************************************************************************************
//
//                                         The files
//
// *******************************************************************************************

static uint16_t _CRC(const uint8_t *p,int count) {
    uint16_t crc = 0xFFFF;
    for (;count > 0;count--) {
        crc ^= *p++ << 8;
        for (int i = 0;i < 8;i++) crc = (crc & 0x8000) ? (crc << 1) ^ 0x1021 : crc << 1;
    }
    return crc;
}

static uint8_t *_Fill(uint8_t *p,uint8_t d,int count) { memset(p,d,count);return p + count; }

/**
 * @brief      End a block, with the CRC of it from its mark.
 */
static uint8_t *_EndBlock(uint8_t *from,uint8_t *p) {
    const uint16_t crc = _CRC(from,p - from);
    *p++ = crc >> 8;*p++ = crc;
    return p;
}

/**
 * @brief      Make a track, from only its sectors.
 */
static void _MakeTrack(uint8_t *to,const uint8_t *sectors,int count,int track,int side) {
    uint8_t *p = _Fill(to,0x4E,40),*from;
    for (int s = 0;s < count;s++) {
        p = _Fill(p,0,12);from = p;p = _Fill(p,0xA1,3);
        *p++ = 0xFE;*p++ = track;*p++ = side;*p++ = s + 1;*p++ = 1;
        p = _EndBlock(from,p);
        p = _Fill(p,0x4E,22);p = _Fill(p,0,12);from = p;p = _Fill(p,0xA1,3);
        *p++ = 0xFB;memcpy(p,sectors + s * SECTOR_SIZE,SECTOR_SIZE);
        p = _EndBlock(from,p + SECTOR_SIZE);
        p = _Fill(p,0x4E,16);
    }
    _Fill(p,0x4E,to + TRACK_SIZE - p);
}

static void *_Allocate(int size) {
    #ifdef RUNTIME
    return malloc(size);
    #else
    return heap_caps_malloc(size,MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    #endif
}

/**
 * @brief      Read an open file as a disk.
 */
static bool _Read(int32_t h,FDCDISK *d) {
    uint8_t header[HEADER_SIZE];
    const int32_t fileSize = FSSize(h);
    if (fileSize < HEADER_SIZE || FSRead(h,header,HEADER_SIZE) != HEADER_SIZE) return false;
    const uint32_t sides = _Word(header + 8),tracks = _Word(header + 12),third = _Word(header + 16);
    const bool isOld = memcmp(header,"ORICDISK",8) == 0;
    if (!isOld && memcmp(header,"MFM_DISK",8) != 0) return false;
    if (sides < 1 || sides > 2 || tracks < 1 || tracks > FDC_MOST_TRACKS || (isOld && (third < 1 || third > SECTORS_MOST))) return false;
    *d = (FDCDISK){ .sides = sides,.tracks = tracks,.trackSize = TRACK_SIZE,.isProtected = isOld };
    const int size = sides * tracks * TRACK_SIZE;
    d->data = _Allocate(size);
    if (d->data == NULL) return false;
    memset(d->data,0x4E,size);
    if (!isOld) return FSRead(h,d->data,size) > 0;                                  // (Some files are short.)
    uint8_t *sectors = _Allocate(SECTORS_MOST * SECTOR_SIZE);
    bool ok = sectors != NULL;
    for (uint32_t t = 0;t < sides * tracks && ok;t++) {
        memset(sectors,0,SECTORS_MOST * SECTOR_SIZE);
        const int32_t got = FSRead(h,sectors,third * SECTOR_SIZE);
        ok = got > 0 || t > 0;
        if (got > 0) _MakeTrack(d->data + t * TRACK_SIZE,sectors,third,t % tracks,t / tracks);
    }
    free(sectors);
    return ok;
}

/**
 * @brief      Save the tracks that have been written to.
 */
static void _Save(int drive) {
    FDCDISK *d = &oric.fdc.disk[drive];
    int32_t h = -1;
    for (int i = 0;i < d->sides * d->tracks && d->data != NULL;i++) {
        bool *changed = &d->isChanged[i / d->tracks][i % d->tracks];
        if (!*changed) continue;
        if (h < 0) h = FSOpenMode(where[drive],FSMODE_READ | FSMODE_WRITE);
        if (h < 0) break;
        if (FSSeek(h,HEADER_SIZE + i * TRACK_SIZE) >= 0 && FSWrite(h,d->data + i * TRACK_SIZE,TRACK_SIZE) == TRACK_SIZE) *changed = false;
        else { LOG("Can't write to %s",where[drive]);d->isProtected = true;memset(d->isChanged,0,sizeof(d->isChanged)); }
    }
    if (h >= 0) FSClose(h);
}

bool DSKInsert(int drive,const char *name) {
    FDCDISK *d = &oric.fdc.disk[drive],new = { NULL };
    if (name[0] != '\0') {
        int32_t h = STGIsAvailable() ? FSOpenMode((char *)name,FSMODE_READ) : -1;
        if (h < 0) return false;
        const bool ok = _Read(h,&new);
        FSClose(h);
        if (!ok) { free(new.data);return false; }
        FSOBJECTINFO info;
        if (FSStatus((char *)name,&info) == 0 && info.isProtected) new.isProtected = true;
    }
    _Save(drive);
    if (FDCIsBusy(&oric.fdc)) FDCWrite(&oric.fdc,0,0xD0,ORIClock());                // (It has a pointer to the old one.)
    free(d->data);
    *d = new;
    snprintf(where[drive],sizeof(where[drive]),"%s",name);
    return true;
}

void DSKUpdate(void) {
    if (FDCIsBusy(&oric.fdc)) lastUsed = ORIClock();
    if (lastUsed == 0 || ORIClock() - lastUsed < SAVE_AFTER) return;
    lastUsed = 0;
    for (int i = 0;i < FDC_DRIVES;i++) _Save(i);
}

// *******************************************************************************************
//
//                                         Registers
//
// *******************************************************************************************

void DSKReset(void) {
    for (int i = 0;i < FDC_DRIVES;i++) _Save(i);
    FDCReset(&oric.fdc);control = 0;
}

bool KEEPINRAM(DSKIsInterrupting)(void) { return oric.fdc.interrupt && (control & ALLOW_IRQ); }

uint8_t KEEPINRAM(DSKRead)(int reg,int64_t now) {
    if (reg < CONTROL) return FDCRead(&oric.fdc,reg,now);
    FDCRun(&oric.fdc,now);
    if (reg < DATA_WANTED) return oric.fdc.interrupt ? 0xFF & ~NOT_WANTED : 0xFF;
    return oric.fdc.request ? 0xFF & ~NOT_WANTED : 0xFF;
}

void KEEPINRAM(DSKWrite)(int reg,uint8_t d,int64_t now) {
    if (reg < CONTROL) { FDCWrite(&oric.fdc,reg,d,now);return; }
    if (reg >= DATA_WANTED) return;
    FDCRun(&oric.fdc,now);
    const uint8_t changed = control ^ d;
    control = d;
    oric.fdc.drive = (d >> 5) & 3;oric.fdc.side = (d & SIDE) != 0;
    if (changed & (ROM_ON | EPROM_OFF)) MEMMap((d & ROM_ON) != 0,!(d & EPROM_OFF));
}
