// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      oric_machine.h
//      Purpose :   The Oric : its chips, its clock, and running it.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "oric_memory.h"
#include "ula_module.h"
#include "ay8912_module.h"
#include "wd1793_module.h"
#include "roms_module.h"

#define ORIC_CLOCK      (1000000)                                                   // So a cycle is a microsecond
#define ORIC_LINE       (64)                                                        // Cycles
#define ORIC_LINES_50   (312)
#define ORIC_LINES_60   (264)
#define ORIC_FRAME      (ORIC_LINE * (ULAIs60Hz(&oric.ula) ? ORIC_LINES_60 : ORIC_LINES_50)) // The next one
#define ORIC_MAX_SPEED  (16)
#define ORIC_NEVER      (INT64_MAX / 2)

//      The ROMs, in the order that ORISetROMs() has them
typedef enum { ROM_ATMOS,ROM_ORIC1,ROM_MICRODISC,ROM_JASMIN,ROM_TELEMON,ROM_HYPERBASIC,ROM_TELEASS,ROM_TELEMATIC,ORIC_ROMS } ORICROM;

enum { MACHINE_ATMOS,MACHINE_ORIC1,MACHINE_TELESTRAT,MACHINES };
enum { DISK_NONE,DISK_MICRODISC,DISK_JASMIN,DISK_KINDS };

typedef struct {
    int machine;
    ULA ula;
    AY8912 ay;                                                                      // Its registers, for the CPU. Core 1 has another, that makes the sound.
    int ayRegister;                                                                 // -1 for none
    FDC fdc;
    int disk;                                                                       // The interface that is fitted : one of these
} ORIC;
extern ORIC oric;

typedef struct {
    uint64_t cycles,busy;                                                           // CPU cycles, and microseconds
    uint32_t frames,drawn;
    int outOfStep;                                                                  // With the display, microseconds. -1 : not kept
} ORICSTATISTICS;

//      oric_machine.c
bool ORIInitialise(void);                                                           // Early, for its memory. false if there isn't enough
void ORISetROMs(const ROMFILE *roms);                                               // Then these, in ORICROM's order, before ORIReset()
void ORIReset(void);                                                                // Turn it off, and on
void ORISetMachine(int machine);                                                    // These two are from the next reset.
int ORIGetMachine(void);
void ORISetDisk(int kind);                                                          // Fit an interface, or DISK_NONE
int ORIGetDisk(void);
void ORIRunFrame(bool draw);
int64_t ORIClock(void);                                                             // Cycles since the start
int ORIFrameCycle(void);                                                            // and since this frame began
void ORIPressNMI(void);                                                             // The button underneath, which stops a program
void ORISetTurbo(bool on);                                                          // The 6502's
bool ORIGetTurbo(void);
void ORIAdjustTurbo(int taken,int most);
uint8_t ORIReadChip(uint16_t a,int left);                                           // $0300-$03FF, for the CPU
void ORIWriteChip(uint16_t a,uint8_t d,int left);
void ORITapeEdge(bool level,int64_t at);                                            // The tape's signal has changed
uint8_t ORIReadVIA(int reg);                                                        // and for control.py
//      oric_run.c
bool ORIUpdate(void);                                                               // Run a frame, if it is time for one
void ORISetSpeed(int times);                                                        // 0 is flat out
int ORIGetSpeed(void);
void ORIPause(bool on);
bool ORIIsPaused(void);
void ORIRunFrames(uint32_t frames);                                                 // Then pause
uint32_t ORIFramesLeft(void);
void ORIDrawNextFrame(void);
ORICSTATISTICS *ORIGetStatistics(void);
//      oric_video.c
bool VIDInitialise(void);
bool VIDReady(void);                                                                // The last frame has all been drawn
void VIDFrame(void);                                                                // One has ended
void VIDFlush(void);                                                                // Wait until it has
void VIDRedraw(void);                                                               // All of the next
void VIDLine(const ULALINE *l);
//      oric_keyboard.c
enum { JOYSTICK_KEYS,JOYSTICK_IJK,JOYSTICK_PASE,JOYSTICK_LEFT_DOWN,JOYSTICKS };          // Interfaces, or two sets of keys
enum { PAD_UP = 1,PAD_DOWN = 2,PAD_LEFT = 4,PAD_RIGHT = 8,PAD_FIRE = 16 };
void KEYUpdate(void);                                                               // Once a frame
bool KEYIsDown(int row,uint8_t columns);                                            // Any of these (a bit is 0 for each)
void KEYType(const char *text);
bool KEYIsTyping(void);
bool KEYIsNMI(void);
uint8_t KEYGetPad(int n);                                                           // Their bits
bool KEYIsJoystick(void);                                                           // One of the interfaces is fitted
void KEYSetPad(int n,uint8_t bits);                                                 // From a gamepad,
void KEYHoldPad(int n,uint8_t bits);                                                // and from control.py
void KEYSetJoystick(int kind);                                                      // What a gamepad is to the Oric
int KEYGetJoystick(void);
uint8_t KEYReadJoystick(uint8_t a,uint8_t ddrA,bool strobe);                        // What it does to port A : 0s where it pulls it down
//      oric_tape.c
bool TPEInsert(const char *name);                                                   // A .tap file on the storage, or "" for none
bool TPEInsertData(const char *name,uint8_t *data,int size);                        // Or one that has been read (freed here, and with a 0 after it)
const char *TPEWhere(void);
void TPERewind(void);
void TPESetFast(bool on);                                                           // Catch the ROM's routines
bool TPEGetFast(void);
void TPESetTraps(void);                                                             // (The ROM has just been changed.)
bool TPETrapped(void);                                                              // The CPU has stopped : false if it wasn't one of these
void TPESetMotor(bool on,int64_t now);
int64_t TPENext(void);
void TPERun(int64_t now);
bool TPEIsMoving(void);
bool TPEIsTurning(void);                                                            // The quick way, with some left
int TPEPosition(void);                                                              // Percent
//      oric_disk.c
bool DSKInsert(int drive,const char *name);                                         // A .dsk file on the storage, or "" for none
bool DSKCreate(const char *name);                                                   // Make an empty one's file
const char *DSKWhere(int drive);
void DSKUpdate(void);                                                               // Save what has been written. Call it each frame
void DSKReset(void);
int DSKKind(int drive);                                                             // The interface that its disk starts with
void DSKPressBoot(void);                                                            // The Jasmin's button
bool DSKIsAt(uint8_t a);                                                            // Is this, in $0300-$03FF, one of its registers ?
uint8_t DSKRead(uint8_t a,int64_t now);
void DSKWrite(uint8_t a,uint8_t d,int64_t now);
bool DSKIsInterrupting(void);
//      oric_telestrat.c
void TELReset(int64_t now);
bool TELIsAt(uint8_t a);                                                            // Is this, in $0300-$03FF, one of these ?
uint8_t TELRead(uint8_t a,int64_t now);
void TELWrite(uint8_t a,uint8_t d,int64_t now);
bool TELIsInterrupting(int64_t now);
int64_t TELNext(int64_t now);                                                       // When it next could
//      oric_printer.c
void PRTSetOn(bool on);
bool PRTIsOn(void);
void PRTSend(uint8_t c);
void PRTUpdate(void);
//      oric_sound.c
bool AUDInitialise(int sampleRate);
void AUDReset(int64_t now);
void AUDWrite(int reg,uint8_t d,int64_t now);
void AUDAdvance(int64_t now);
void AUDFill(int16_t *stereo,int frames);
