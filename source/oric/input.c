// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      input.c
//      Purpose :   Keys that aren't the Oric's, gamepads, and starting tapes.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Print Screen    The menu
//      Ctrl-Escape     Restart
//      Ctrl-F12        Turbo, on or off
//

#include <stdlib.h>
#include <string.h>
#include "oric.h"
#include "oric_machine.h"
#include "usb_keycodes.h"
#include "input.h"
#include "menu.h"
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif

#define CTRL            (0x11)                                                      // Either
#define SCREEN_AT       (0xBB80)
#define SCREEN_SIZE     (40 * 28)
#define READY_AFTER     (25)                                                        // Frames, from when it says so
#define READY_LATEST    (500)                                                       // Type it by now, whatever it says

static volatile bool resetWanted = false,turboWanted = false;
static char *toType = NULL;
static int readyFrames = 0,waitFrames = 0;

/**
 * @brief      A key has gone down or up. (This is in the keyboard's task.)
 */
static void _KeyChanged(uint8_t code,uint8_t modifiers,bool isDown) {
    if (!isDown || MENKey(code)) return;
    #ifdef CPU_DEBUGGER
    DBGKeyPressed(code);
    if (DBGIsStopped()) return;                                                     // They are the debugger's.
    #endif
    if (code == KEY_ESC && (modifiers & CTRL)) resetWanted = true;
    if (code == KEY_F12 && (modifiers & CTRL)) turboWanted = true;
}

void INPInitialise(void) { KBDSetKeyHandler(_KeyChanged); }

void INPTypeWhenReady(const char *text) {
    free(toType);
    toType = strdup(text);
    readyFrames = waitFrames = 0;
    char *to = toType;
    for (const char *p = text;*p != '\0' && toType != NULL;p++) if (p[0] == '\\' && p[1] == 'n') { *to++ = '\n';p++; } else *to++ = *p;
    if (toType != NULL) *to = '\0';
}

void INPRestart(void) { free(toType);toType = NULL;ORIReset(); }

void INPLoadTape(void) {
    TPERewind();
    ORISetDisk(DISK_NONE);                                                          // With one, it would want a disk.
    if (ORIGetMachine() == MACHINE_TELESTRAT) ORISetMachine(MACHINE_ATMOS);         // (So would that.)
    INPRestart();
    INPTypeWhenReady("CLOAD\"\"\\n");
}

/**
 * @return     true if BASIC has said "Ready"
 */
static bool _IsReady(void) {
    const uint8_t *screen = oricMemory.ram + SCREEN_AT;
    for (int i = 0;i < SCREEN_SIZE - 5;i++) if (memcmp(screen + i,"Ready",5) == 0) return true;
    return false;
}

void INPFrame(void) {
    if (toType == NULL) return;
    if (_IsReady()) readyFrames++;
    if (++waitFrames < READY_LATEST && readyFrames < READY_AFTER) return;
    KEYType(toType);
    free(toType);toType = NULL;
}

static uint8_t _Pad(int n) {
    const HIDGAMEPAD *p = HIDReadGamepad(n);
    if (p == NULL || !p->connected) return 0;
    return (p->dy < 0 ? PAD_UP : 0) | (p->dy > 0 ? PAD_DOWN : 0) | (p->dx < 0 ? PAD_LEFT : 0) | (p->dx > 0 ? PAD_RIGHT : 0) |
           ((p->a || p->b || p->x || p->y) ? PAD_FIRE : 0);
}

void INPUpdate(void) {
    KEYSetPad(0,_Pad(0));KEYSetPad(1,_Pad(1));
    if (turboWanted) { turboWanted = false;ORISetTurbo(!ORIGetTurbo()); }
    if (resetWanted) { resetWanted = false;INPRestart(); }
}
