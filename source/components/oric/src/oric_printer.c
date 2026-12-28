// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      oric_printer.c
//      Purpose :   A printer, whose paper is a file.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      What is printed is added to /printer.txt on the storage, a second after the last of it. If the printer is off
//      it is lost, but the Oric is still told that it was printed.
//

#include "common_module.h"
#include "oric_machine.h"
#include "storage_module.h"

#ifdef RUNTIME
#define FILE_NAME       "/printer.txt"
#else
#define FILE_NAME       "/oric/printer.txt"                                         // The rest of the card is for other things.
#endif
#define SIZE            (4096)
#define SAVE_AFTER      (ORIC_CLOCK)

static bool isOn = false;
static uint8_t buffer[SIZE];
static int count = 0;
static int64_t lastPrinted = 0;

void PRTSetOn(bool on) { isOn = on; }
bool PRTIsOn(void) { return isOn; }

static void _Save(void) {
    int32_t h = STGIsAvailable() ? FSOpenMode(FILE_NAME,FSMODE_WRITE | FSMODE_APPEND) : -1;
    if (h < 0 || FSWrite(h,buffer,count) != count) LOG("Can't write %s",FILE_NAME);
    if (h >= 0) FSClose(h);
    count = 0;
}

void PRTSend(uint8_t c) {
    if (!isOn || count == SIZE) return;
    buffer[count++] = c;lastPrinted = ORIClock();
}

void PRTUpdate(void) {
    if (count > SIZE / 2 || (count != 0 && ORIClock() - lastPrinted > SAVE_AFTER)) _Save();
}
