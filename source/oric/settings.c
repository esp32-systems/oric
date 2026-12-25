// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      settings.c
//      Purpose :   The settings, and keeping them in a file on the storage.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The file is oric.cfg : a line for each, its name and value. A line that isn't known, or a value that
//      can't be, is ignored. It is written when the menu closes, if something was changed. The command
//      line's options are used after it is read. (From the Spectrum Next emulator's next_settings.c.)
//

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "menu.h"
#include "input.h"
#include "oric_machine.h"
#include "sound_module.h"
#include "display_module.h"
#include "storage_module.h"

#ifdef RUNTIME
#define FILE_NAME       "/oric.cfg"
#else
#define FILE_NAME       "/oric/oric.cfg"                                            // The rest of the card is for other things.
#endif
#define FILE_SIZE       (1024)                                                      // The most that is read
#define USUAL_VOLUME    (70)

static int volume = USUAL_VOLUME;

int SETGetVolume(void) { return volume; }
void SETSetVolume(int percent) { volume = percent;SNDSetVolume(percent); }

static int _GetTurbo(void) { return ORIGetTurbo(); }
static void _SetTurbo(int n) { ORISetTurbo(n != 0); }
static int _GetOric1(void) { return ORIIsOric1(); }
static void _SetOric1(int n) { ORISetOric1(n != 0); }
static int _GetDisk(void) { return ORIHasDisk(); }
static void _SetDisk(int n) { ORISetDisk(n != 0); }
static int _GetFast(void) { return TPEGetFast(); }
static void _SetFast(int n) { TPESetFast(n != 0); }
static int _GetPrinter(void) { return PRTIsOn(); }
static void _SetPrinter(int n) { PRTSetOn(n != 0); }

//
//      The board's display, 50Hz or 60Hz. It is needed before the rest, and a monitor may not show 50Hz. So that is
//      tried : the file says 60 again as soon as it has started, until someone who can see it says to keep it.
//
static int display = 60;
static bool trying = false,tryNext = false;

int SETGetDisplay(void) { return display; }
void SETSetDisplay(int hertz) { display = hertz; }
bool SETIsTrying(void) { return trying; }
void SETKeepDisplay(void) { trying = false;display = DSPGetRefresh(); }
bool SETTryDisplay(void) {                                                          // From the next start
    display = 110 - DSPGetRefresh();tryNext = display == 50;
    const bool ok = SETSave();
    tryNext = false;
    return ok;
}

static const struct {
    const char *name;
    int low,high;                                                                   // What it can be
    int (*get)(void);
    void (*set)(int value);
} settings[] = {
    { "oric1",0,1,_GetOric1,_SetOric1 },
    { "microdisc",0,1,_GetDisk,_SetDisk },
    { "fasttape",0,1,_GetFast,_SetFast },
    { "display",50,60,SETGetDisplay,SETSetDisplay },
    { "turbo",0,1,_GetTurbo,_SetTurbo },
    { "joystick",0,JOYSTICKS - 1,KEYGetJoystick,KEYSetJoystick },                   // Keys, IJK, or PASE
    { "printer",0,1,_GetPrinter,_SetPrinter },
    { "volume",0,100,SETGetVolume,SETSetVolume }
};

#define SETTINGS        ((int)(sizeof(settings) / sizeof(settings[0])))

/**
 * @brief      Read only what the display is to be, before it is started.
 */
void SETReadDisplay(void) {
    char data[FILE_SIZE+1];
    int32_t h = STGIsAvailable() ? FSOpenMode(FILE_NAME,FSMODE_READ) : -1;
    if (h < 0) return;
    const int32_t size = FSRead(h,data,FILE_SIZE);
    FSClose(h);
    data[size < 0 ? 0 : size] = '\0';
    DSPSetRefresh((strstr(data,"display 50") != NULL) ? 50 : 60);
    trying = strstr(data,"trydisplay 1") != NULL && DSPGetRefresh() == 50;
}

/**
 * @brief      Read the settings, if there are any. The storage must have been started.
 */
void SETLoad(void) {
    char data[FILE_SIZE+1];
    int32_t h = STGIsAvailable() ? FSOpenMode(FILE_NAME,FSMODE_READ) : -1;
    if (h < 0) return;
    int32_t size = FSRead(h,data,FILE_SIZE);
    FSClose(h);
    data[size < 0 ? 0 : size] = '\0';
    for (char *line = strtok(data,"\r\n");line != NULL;line = strtok(NULL,"\r\n")) {
        char *value = strchr(line,' ');
        if (value == NULL) continue;
        *value++ = '\0';
        const int number = atoi(value);
        const int drive = line[5] - 'a';
        if (strncmp(line,"drive",5) == 0 && drive >= 0 && drive < FDC_DRIVES && !DSKInsert(drive,value)) LOG("There is no %s",value);
        if (strcmp(line,"tape") == 0 && !TPEInsert(value)) LOG("There is no %s",value);
        for (int i = 0;i < SETTINGS;i++)
            if (strcmp(line,settings[i].name) == 0 && number >= settings[i].low && number <= settings[i].high) settings[i].set(number);
    }
    if (trying) { display = 60;SETSave(); }
}

/**
 * @brief      Write the settings.
 *
 * @return     false if they can't be.
 */
bool SETSave(void) {
    char data[FILE_SIZE];
    int size = 0;
    for (int i = 0;i < SETTINGS;i++) size += snprintf(data + size,sizeof(data) - size,"%s %d\n",settings[i].name,settings[i].get());
    for (int i = 0;i < FDC_DRIVES;i++)
        if (DSKWhere(i)[0] != '\0') size += snprintf(data + size,sizeof(data) - size,"drive%c %s\n",'a' + i,DSKWhere(i));
    if (TPEWhere()[0] != '\0') size += snprintf(data + size,sizeof(data) - size,"tape %s\n",TPEWhere());
    if (tryNext) size += snprintf(data + size,sizeof(data) - size,"trydisplay 1\n");
    if (size >= (int)sizeof(data)) return false;
    int32_t h = STGIsAvailable() ? FSOpenMode(FILE_NAME,FSMODE_WRITE | FSMODE_CREATE) : -1;
    if (h < 0) return false;
    bool ok = FSWrite(h,data,size) == size;
    return FSClose(h) >= 0 && ok;
}
