// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      main.c
//      Purpose :   The Oric Atmos emulator, on the board and on the PC.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      In the runtime, these options can be given (help.txt has them too) :
//
//          -atmos -oric1 -telestrat   Which machine
//          -load <file>        A .tap file (from the PC, not the storage) : loaded, and run if it says so
//          -tape <path>        A .tap file on the storage
//          -realtape           Load at a tape's real speed
//          -a -b -c -d <path>  A .dsk file on the storage, in that drive. -a starts from it
//          -disk -jasmin -nodisk   With a Microdisc, a Jasmin, or neither. -a chooses for itself
//          -joystick <n>       What gamepads are : 0 the cursor keys and SPACE, 1 IJK's, 2 PASE's
//          -printer            What is printed goes to /printer.txt
//          -turbo              The 6502 as fast as it will go
//          -speed <n>          Run at n times the speed, 1-16 ; 0 is flat out
//          -frames <n>         Run for n frames, then close
//          -screenshot <file>  Save the display (a PPM file on the PC) when it closes
//          -dump <file>        Save all 64K of RAM when it closes
//          -debug              Start stopped, in the debugger (Scroll Lock)
//          -type <text>        Type this once BASIC is ready. \n is RETURN
//

#include "oric.h"
#include "oric_machine.h"
#include "control_module.h"
#include "input.h"
#include "menu.h"
#include <string.h>
#include <stdlib.h>
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif
#ifndef RUNTIME
#include "esp_heap_caps.h"
#endif

#define FLAT_OUT_US     (14000)
#define REPORT_FRAMES   (500)
#define MOST_LOADED     (4 * 1024 * 1024)

static ROMFILE roms[ORIC_ROMS + 1] = {                                              // In ORICROM's order
    { "basic11b.rom",ORIC_ROM_SIZE },{ "basic10.rom",ORIC_ROM_SIZE },{ "microdis.rom",ORIC_EPROM_SIZE },
    { "jasmin.rom",ORIC_JASMIN_SIZE,true },
    { "telmon24.rom",ORIC_ROM_SIZE,true },{ "hyperbas.rom",ORIC_ROM_SIZE,true },{ "teleass.rom",ORIC_ROM_SIZE,true },
    { "telmatic.rom",TELEMATIC_SIZE,true },{ NULL }
};

static int speed = -1;
static uint32_t framesWanted = 0;
static const char *pictureFile = NULL,*dumpFile = NULL,*typeText = NULL,*loadFile = NULL;

static void _Options(void) {
    for (int i = 0;i < COMArgumentCount();i++) {
        const char *option = COMArgument(i),*value = COMArgument(i + 1);
        if (strcmp(option,"-atmos") == 0) ORISetMachine(MACHINE_ATMOS);
        if (strcmp(option,"-oric1") == 0) ORISetMachine(MACHINE_ORIC1);
        if (strcmp(option,"-telestrat") == 0) ORISetMachine(MACHINE_TELESTRAT);
        if (strcmp(option,"-disk") == 0) ORISetDisk(DISK_MICRODISC);
        if (strcmp(option,"-jasmin") == 0) ORISetDisk(DISK_JASMIN);
        if (strcmp(option,"-nodisk") == 0) ORISetDisk(DISK_NONE);
        if (strcmp(option,"-realtape") == 0) TPESetFast(false);
        if (strcmp(option,"-printer") == 0) PRTSetOn(true);
        if (strcmp(option,"-turbo") == 0) ORISetTurbo(true);
        #ifdef CPU_DEBUGGER
        if (strcmp(option,"-debug") == 0) DBGStartStopped();
        #endif
        if (value == NULL) continue;
        if (option[0] == '-' && option[1] >= 'a' && option[1] < 'a' + FDC_DRIVES && option[2] == '\0') {
            if (!DSKInsert(option[1] - 'a',value)) LOG("%s can't be used as a disk",value);
            else if (option[1] == 'a') ORISetDisk(DSKKind(0));
        }
        if (strcmp(option,"-tape") == 0 && !TPEInsert(value)) LOG("%s can't be used as a tape",value);
        if (strcmp(option,"-joystick") == 0) KEYSetJoystick(abs(atoi(value)) % JOYSTICKS);
        if (strcmp(option,"-speed") == 0) speed = atoi(value);
        if (strcmp(option,"-frames") == 0) framesWanted = atoi(value);
        if (strcmp(option,"-screenshot") == 0) pictureFile = value;
        if (strcmp(option,"-dump") == 0) dumpFile = value;
        if (strcmp(option,"-type") == 0) typeText = value;
        if (strcmp(option,"-load") == 0) loadFile = value;
    }
}

static bool _SavePicture(void) {
    FILE *f = fopen(pictureFile,"wb");
    if (f == NULL) { LOG("Can't write %s",pictureFile);return false; }
    VIDRedraw();ORIRunFrame(true);
    fprintf(f,"P6\n%d %d\n255\n",DSP_WIDTH,DSP_HEIGHT);
    const uint8_t *p = DSPGetFrameBuffer();
    for (int i = 0;i < DSP_WIDTH * DSP_HEIGHT;i++,p += 3) { fputc(p[2],f);fputc(p[1],f);fputc(p[0],f); }
    return fclose(f) == 0;
}

static bool _SaveMemory(void) {
    FILE *f = fopen(dumpFile,"wb");
    if (f == NULL) { LOG("Can't write %s",dumpFile);return false; }
    fwrite(oricMemory.ram,1,0x10000,f);
    return fclose(f) == 0;
}

/**
 * @brief      -load : put a tape in, from the PC. What it saves goes in the storage's top directory.
 */
static bool _Load(void) {
    FILE *f = fopen(loadFile,"rb");
    uint8_t *data = (f == NULL) ? NULL : malloc(MOST_LOADED + 1);
    const int size = (data == NULL) ? 0 : (int)fread(data,1,MOST_LOADED,f);
    if (f != NULL) fclose(f);
    if (size == 0) { free(data);LOG("%s can't be loaded",loadFile);return false; }
    data[size] = 0;
    const char *name = strrchr(loadFile,'/');
    char where[FS_MAXFILENAMESIZE+1];
    snprintf(where,sizeof(where),"/%s",(name == NULL) ? loadFile : name + 1);
    TPEInsertData(where,data,size);
    return true;
}

#ifdef CPU_DEBUGGER
static uint8_t _ReadPage(int page,uint16_t a) { return (page == 0) ? oricMemory.ram[a] : MEMReadROM(a); }

/**
 * @brief      The machine's own part of the debugger's screen. Cycles are since the frame began.
 */
static void _Information(int item,const char **name,char *value) {
    static const char *names[] = { "LIN","CYC","PA","PB","IFR","IER","T1","AY","ULA" };
    *name = names[item];
    switch (item) {
        case 0:     sprintf(value,"%d",ORIFrameCycle() / ORIC_LINE);break;
        case 1:     sprintf(value,"%d",ORIFrameCycle() % ORIC_LINE);break;
        case 2:     sprintf(value,"%02X",ORIReadVIA(15));break;
        case 3:     sprintf(value,"%02X",ORIReadVIA(0));break;
        case 4:     sprintf(value,"%02X",ORIReadVIA(13));break;
        case 5:     sprintf(value,"%02X",ORIReadVIA(14));break;
        case 6:     sprintf(value,"%02X%02X",ORIReadVIA(5),ORIReadVIA(4));break;
        case 7:     sprintf(value,"%02X",oric.ayRegister & 0xFF);break;
        case 8:     sprintf(value,"%s",(oric.ula.mode & 4) ? "HIR" : "TXT");break;
    }
}
#endif

int MAINPROGRAM(void) {
    STGInitialise();SETReadDisplay();                                               // (It says what the display is.)
    DSPInitialise();
    HIDInitialise();
    SNDInitialise();
    NETInitialise();
    if (!ORIInitialise()) { LOG("Not enough memory");return 1; }
    CTLSetWaiting(true);
    if (!ROMLoad("oric",roms,CTLUpdate)) return 1;
    ORISetROMs(roms);
    CTLSetWaiting(false);
    if (AUDInitialise(SNDGetSampleFrequency())) SNDSetSource(AUDFill);
    INPInitialise();
    SETSetVolume(SETGetVolume());
    SETLoad();
    #ifdef CPU_DEBUGGER
    DBGSetMachine(MEMPeek,_Information,INPRestart);
    DBGSetPages(_ReadPage,2,0);
    DBGSetIdle(CTLUpdate);                                                          // Commands work in it too.
    #endif
    _Options();
    if (loadFile != NULL) { if (!_Load()) return 1;INPLoadTape(); } else INPRestart();
    if (typeText != NULL) INPTypeWhenReady(typeText);
    if (speed >= 0) ORISetSpeed(speed);
    #ifndef RUNTIME
    LOG("Internal memory : %d free, %d of it for DMA",(int)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
        (int)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA));
    #endif
    LOG("Oric started");
    ORICSTATISTICS *s = ORIGetStatistics(),last = *s;
    while (COMAppRunning()) {
        const uint64_t from = COMClockMicroseconds();
        bool enough = false;
        CTLUpdate();
        if (MENUpdate()) { COMUpdate();continue; }
        INPUpdate();
        while (ORIUpdate()) {
            INPFrame();
            enough = framesWanted != 0 && s->frames >= framesWanted;
            if (s->frames % REPORT_FRAMES == 0 && framesWanted == 0) {
                LOG("%d%% busy, %d of %d drawn, %dus out of step",(int)((s->busy - last.busy) / (REPORT_FRAMES * 200)),
                    (int)(s->drawn - last.drawn),REPORT_FRAMES,s->outOfStep);
                last = *s;
            }
            if (enough || ORIGetSpeed() != 0 || COMClockMicroseconds() - from >= FLAT_OUT_US) break;
        }
        if (enough) break;
        COMUpdate();
    }
    DSKReset();                                                                     // (It saves what was written.)
    if (pictureFile != NULL && !_SavePicture()) return 1;
    if (dumpFile != NULL && !_SaveMemory()) return 1;
    return 0;
}
