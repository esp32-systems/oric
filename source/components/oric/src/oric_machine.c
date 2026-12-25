// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      oric_machine.c
//      Purpose :   The Oric : its chips, its clock, and running it.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Everything is timed in cycles of its 1MHz clock. The CPU runs up to the next time that something could happen :
//      the end of a line, the VIA's interrupt, the tape's signal changing, or the disk controller. A chip it then uses
//      is told the cycle that it was used in.
//
//      The VIA does everything else. Its port A is the AY-3-8912's data, the printer's, and the joysticks'. CA2 and CB2
//      are the AY's BC1 and BDIR. Port B :
//
//          0-2     The keyboard's row                      6       The tape's motor
//          3       (in) A key is down in it                7       The tape's output
//          4       The printer's strobe                    CB1     The tape's input
//
//      The keyboard's columns are the AY's own port A.
//

#include <string.h>
#include "common_module.h"
#include "oric_machine.h"
#include "via_module.h"
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif

#define TOP_50          (65)                                                        // The first line with a picture
#define TOP_60          (32)
#define AY_PORT         (14)
#define AY_MIXER        (7)
#define AY_PORT_OUT     (0x40)
#define AY_SHAPE        (13)
#define ROW_BITS        (0x07)
#define SENSE_BIT       (0x08)
#define STROBE_BIT      (0x10)
#define MOTOR_BIT       (0x40)
#define STROBE_MOST     (100)                                                       // Cycles. Longer isn't the printer's : CSAVE does that.
#define JASMIN_FRAMES   (150)                                                       // From a reset to its button being pressed
#define TURBO_LEAST     (2)                                                         // Times as fast
#define TURBO_MOST      (64)

ORIC oric;
static VIA via;
static int64_t clock = 0,lineStart = 0,frameStart = 0;
static int budget = 0,over = 0,rate = 1;                                            // CPU cycles asked for, left from last time, and in each cycle
static bool running = false;                                                        // The CPU is
static int wantsMachine = MACHINE_ATMOS;
static int wantsDisk = DISK_NONE,sinceReset = 0;                                    // Frames
static int turboRate = TURBO_LEAST;
static bool turbo = false;
static bool wasStrobe = true;
static int64_t strobeAt = 0;                                                        // When it went low

void ORISetMachine(int m) { wantsMachine = (m >= 0 && m < MACHINES) ? m : MACHINE_ATMOS; }
int ORIGetMachine(void) { return wantsMachine; }
void ORISetDisk(int kind) { wantsDisk = (kind >= 0 && kind < DISK_KINDS) ? kind : DISK_NONE; }
int ORIGetDisk(void) { return wantsDisk; }
int64_t KEEPINRAM(ORIClock)(void) { return clock; }
int ORIFrameCycle(void) { return (int)(clock - frameStart); }
void ORIPressNMI(void) { M65NMI(&cpu6502); }

/**
 * @brief      Turbo : only the CPU is faster, and it has all the time there is. Everything else is as it was.
 */
void ORISetTurbo(bool on) { turbo = on; }
bool ORIGetTurbo(void) { return turbo; }

/**
 * @brief      After a frame : change turbo's speed for what is left of the time.
 *
 * @param[in]  taken  How long it took, in microseconds
 * @param[in]  most   How long it can
 */
void ORIAdjustTurbo(int taken,int most) {
    if (!turbo || taken <= 0) return;
    int better = turboRate * most / taken;
    if (better > turboRate + 1) better = turboRate + 1;                             // Slowly up, but straight down.
    turboRate = (better < TURBO_LEAST) ? TURBO_LEAST : (better > TURBO_MOST) ? TURBO_MOST : better;
}

// *******************************************************************************************
//
//                                         The chips
//
// *******************************************************************************************

/**
 * @return     The time of the last cycle of an instruction, that has left this many of what was asked for.
 */
static inline int64_t _Now(int left) {
    if (!running) return clock;
    const int done = over + budget - left - 1;
    return clock + ((rate == 1) ? done : done / rate);
}

static void KEEPINRAM(_CheckInterrupt)(int64_t now) {
    M65SetIRQ(&cpu6502,VIAInterrupt(&via,now) || (oric.disk != DISK_NONE && DSKIsInterrupting()) ||
                       (oric.machine == MACHINE_TELESTRAT && TELIsInterrupting(now)));
}

/**
 * @brief      The VIA's outputs may have changed : tell what is on them.
 */
static void KEEPINRAM(_Outputs)(int64_t now) {
    const uint8_t a = VIAGetPortOutputs(&via,VIA_PORT_A,now),b = VIAGetPortOutputs(&via,VIA_PORT_B,now);
    const bool bc1 = VIAGetControlLine(&via,VIA_CA2,now),bdir = VIAGetControlLine(&via,VIA_CB2,now);
    static bool wasWriting = false,wasOutput = false;
    const bool isWriting = bdir && !bc1;
    uint8_t in = 0xFF;
    if (bdir && bc1) oric.ayRegister = (a & 0xF0) ? -1 : a;
    else if (isWriting && oric.ayRegister >= 0) {
        const int r = oric.ayRegister;
        const bool isNew = !wasWriting || oric.ay.reg[r] != (a & AYMask(r));
        if (isNew && (r != AY_PORT)) AUDWrite(r,a,now);
        if (isNew) oric.ay.reg[r] = a & AYMask(r);                                  // (Its envelope is only core 1's.)
    } else if (bc1 && !bdir) in = (oric.ayRegister >= 0) ? oric.ay.reg[oric.ayRegister] : 0xFF;
    wasWriting = isWriting;

    const bool isStrobe = (b & STROBE_BIT) != 0;
    if (!isStrobe && KEYIsJoystick()) in &= KEYReadJoystick(a,via.ddrA,true);
    else if (KEYGetJoystick() == JOYSTICK_PASE) in &= KEYReadJoystick(a,via.ddrA,false);
    if (wasStrobe && !isStrobe) strobeAt = wasOutput ? now : now - STROBE_MOST;     // A character for the printer is a short pulse. It says that it has it.
    if (!wasStrobe && isStrobe && via.ddrA == 0xFF && now - strobeAt < STROBE_MOST) {
        PRTSend(a);
        VIASetControlLine(&via,VIA_CA1,false,now);VIASetControlLine(&via,VIA_CA1,true,now);
    }
    wasStrobe = isStrobe;wasOutput = (via.ddrB & STROBE_BIT) != 0;
    VIASetPortInputs(&via,VIA_PORT_A,in,now);
    const uint8_t columns = (oric.ay.reg[AY_MIXER] & AY_PORT_OUT) ? oric.ay.reg[AY_PORT] : 0xFF;
    VIASetPortInputs(&via,VIA_PORT_B,KEYIsDown(b & ROW_BITS,columns) ? 0xFF : 0xFF & ~SENSE_BIT,now);
    TPESetMotor((b & MOTOR_BIT) && (via.ddrB & MOTOR_BIT),now);
}

uint8_t KEEPINRAM(ORIReadChip)(uint16_t a,int left) {
    static uint8_t bus = 0;
    if (a >= ORIC_ROM_AT) return bus += 0x35;                                       // An empty bank. TeleMon knows one as it doesn't read the same twice.
    const int64_t now = _Now(left);
    const bool isTelestrat = oric.machine == MACHINE_TELESTRAT && TELIsAt(a);
    if (isTelestrat || (oric.disk != DISK_NONE && DSKIsAt(a))) {
        const uint8_t d = isTelestrat ? TELRead(a,now) : DSKRead(a,now);
        _CheckInterrupt(now);M65Stop(&cpu6502);
        return d;
    }
    TPERun(now);
    const uint8_t d = VIARead(&via,a & 15,now);
    if ((a & 15) <= VIA_ORA || (a & 15) == VIA_T1CL || (a & 15) == VIA_T2CL || (a & 15) == VIA_SR) _CheckInterrupt(now); // (These clear one.)
    return d;
}

void KEEPINRAM(ORIWriteChip)(uint16_t a,uint8_t d,int left) {
    const int64_t now = _Now(left);
    if (oric.machine == MACHINE_TELESTRAT && TELIsAt(a)) TELWrite(a,d,now);
    else if (oric.disk != DISK_NONE && DSKIsAt(a)) DSKWrite(a,d,now);
    else {
        const int reg = a & 15;
        TPERun(now);
        VIAWrite(&via,reg,d,now);
        if (reg <= VIA_DDRA || reg == VIA_PCR || reg == VIA_ORA_NH) _Outputs(now);
    }
    _CheckInterrupt(now);
    M65Stop(&cpu6502);                                                              // What happens next may have changed.
}

uint8_t ORIReadVIA(int reg) { VIA copy = via;return VIARead(&copy,reg & 15,clock); } // (Reading it changes nothing.)

/**
 * @brief      The tape's signal has changed (from the tape, as time passes).
 */
void KEEPINRAM(ORITapeEdge)(bool level,int64_t at) { VIASetControlLine(&via,VIA_CB1,level,at); }

// *******************************************************************************************
//
//                                          Running
//
// *******************************************************************************************

/**
 * @brief      Run the CPU up to a time. It can go a few cycles past it.
 */
static void KEEPINRAM(_RunTo)(int64_t to) {
    while (clock < to) {
        TPERun(clock);
        if (oric.disk != DISK_NONE) FDCRun(&oric.fdc,clock);
        _CheckInterrupt(clock);
        int64_t next = to;
        const uint32_t viaNext = VIACyclesToInterrupt(&via,clock);
        if (viaNext != 0 && clock + viaNext < next) next = clock + viaNext;
        if (TPENext() < next) next = TPENext();
        if (oric.disk != DISK_NONE && FDCNext(&oric.fdc) < next) next = FDCNext(&oric.fdc);
        if (oric.machine == MACHINE_TELESTRAT && TELNext(clock) < next) next = TELNext(clock);
        if (next <= clock) next = clock + 1;
        budget = (int)(next - clock) * rate - over;
        running = true;
        #ifdef CPU_DEBUGGER
        int used = DBGExecute(budget);
        #else
        int used = CPUExecute6502(budget);
        #endif
        running = false;
        if (__builtin_expect(cpu6502.jammed,0) && TPETrapped()) used -= cpu6502.jamLeft - 1; // (It is charged for them all.)
        if (used <= 0 && budget > 0 && !COMAppRunning()) return;                    // Closed, in the debugger
        ORIGetStatistics()->cycles += used;
        const int total = over + used;
        if (rate == 1) { clock += total;over = 0; } else { clock += total / rate;over = total % rate; }
    }
}

/**
 * @brief      A Jasmin starts BASIC, and its disk only when its button is pressed. If there is one in drive A, that is
 *             done for you, once BASIC has set up what it does.
 */
static void _PressBoot(void) {
    DSKPressBoot();
    VIAReset(&via,clock);_Outputs(clock);
    CPUReset6502();
}

/**
 * @brief      Run a frame.
 *
 * @param[in]  draw  Show it
 */
void KEEPINRAM(ORIRunFrame)(bool draw) {
    static bool wasNMI = false;
    static ULALINE l;
    const int now = turbo ? turboRate : 1;
    if (now != rate) { rate = now;over = 0; }
    KEYUpdate();
    _Outputs(clock);
    if (KEYIsNMI() && !wasNMI && oric.machine != MACHINE_TELESTRAT) ORIPressNMI();  // (It hasn't got the button.)
    wasNMI = KEYIsNMI();
    frameStart = lineStart;
    const bool is60 = ULAIs60Hz(&oric.ula);
    const int lines = is60 ? ORIC_LINES_60 : ORIC_LINES_50,top = is60 ? TOP_60 : TOP_50;
    for (int line = 0;line < lines;line++) {
        if (line >= top && line < top + ULA_LINES) {
            ULAFetch(&oric.ula,oricMemory.ram,line - top,&l);                       // (Always, as it can change its mode.)
            if (draw) VIDLine(&l);
        }
        lineStart += ORIC_LINE;
        _RunTo(lineStart);
    }
    oric.ula.frames++;
    AUDAdvance(clock);
    DSKUpdate();PRTUpdate();
    if (++sinceReset == JASMIN_FRAMES && oric.disk == DISK_JASMIN && DSKWhere(0)[0] != '\0') _PressBoot();
}

void ORIReset(void) {
    if (wantsMachine == MACHINE_TELESTRAT && !MEMHasTelestrat()) { LOG("There is no telmon24.rom, so no Telestrat");wantsMachine = MACHINE_ATMOS; }
    if (oric.machine != wantsMachine || !MEMHasROM()) { oric.machine = wantsMachine;MEMUseROM(oric.machine);TPESetTraps(); }
    const bool isTelestrat = oric.machine == MACHINE_TELESTRAT;
    if (wantsDisk == DISK_JASMIN && !MEMHasJasmin()) { LOG("There is no jasmin.rom, so no Jasmin");wantsDisk = DISK_NONE; }
    oric.disk = isTelestrat ? DISK_MICRODISC : wantsDisk;                           // (A Telestrat's is built in.)
    sinceReset = 0;
    MEMReset();
    MEMUseEPROM(oric.disk == DISK_JASMIN);
    MEMMap(oric.disk != DISK_MICRODISC,oric.disk == DISK_MICRODISC);
    if (isTelestrat) TELReset(clock);
    VIAReset(&via,clock);
    ULAReset(&oric.ula);
    AYReset(&oric.ay);oric.ayRegister = -1;
    AUDReset(clock);
    DSKReset();
    wasStrobe = false;                                                              // (Its first rise isn't a character.)
    strobeAt = clock - STROBE_MOST;
    CPUReset6502();
    #ifdef CPU_DEBUGGER
    DBGAfterReset();
    #endif
    VIDRedraw();
}

bool ORIInitialise(void) { return MEMInitialise() && VIDInitialise(); }

/**
 * @brief      Give it its ROMs.
 *
 * @param[in]  roms  They are in ORICROM's order, and stay where they are
 */
void ORISetROMs(const ROMFILE *roms) {
    const uint8_t *data[ORIC_ROMS];
    for (int i = 0;i < ORIC_ROMS;i++) data[i] = roms[i].data;
    MEMSetROMs(data);
}
