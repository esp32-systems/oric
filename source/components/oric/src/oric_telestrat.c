// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      oric_telestrat.c
//      Purpose :   What only the Telestrat has : its second VIA, banks, joysticks and serial port.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      $031C-$031F     A 6551, the serial port : on the board the UEXT connector, and on the PC a TCP port (-uart).
//                      What is joined to it is always ready, and has a carrier, as neither has the wires that
//                      say so. (Without a carrier TeleMon never empties its buffer.) A byte waits until the last
//                      one has been read, so there is never an overrun : TeleMon would have some at 9600, as
//                      other interrupts can take longer than a byte does.
//      $0320-$032F     A VIA. Port A bits 0-2 choose what is at $C000-$FFFF : 0 is RAM, and the others cartridges. They
//                      are pulled up, so it starts in 7, TeleMon. Port B is the two joysticks : bit 6 or 7 as 0 chooses
//                      one, and it pulls down bits 0-4.
//
//      Its disk controller is a Microdisc's, without the ROMs, so that is oric_disk.c.
//

#include "common_module.h"
#include "oric_machine.h"
#include "via_module.h"

#define SERIAL_AT       (0x1C)                                                      // In page 3
#define VIA_AT          (0x20)
#define END_AT          (0x30)
#define BANK_BITS       (0x07)
#define CHOOSE_0        (0x40)                                                      // The joysticks, when 0
#define CHOOSE_1        (0x80)
#define LOOK_TIME       (500)                                                       // Microseconds between looks for a byte
#define MICROSECONDS    (1000000)

enum { SERIAL_DATA,SERIAL_STATUS,SERIAL_COMMAND,SERIAL_CONTROL };
enum { RECEIVED = 0x08,SENT = 0x10,INTERRUPTING = 0x80 };        // Its status
#define IS_ON           (0x01)                                                      // Its command
#define NO_RECEIVE      (0x02)                                                      // No interrupt for one received
#define ECHO_BITS       (0x1C)
#define ECHO            (0x10)
#define HAS_PARITY      (0x20)
#define EVEN_PARITY     (0x40)
#define SEND_BITS       (0x0C)
#define SEND_INTERRUPT  (0x04)

static VIA via;
static uint8_t command,control;
static bool isWanting,hasCome;                                                      // It wants an interrupt : to be sent more, or one was received
static bool isFull;                                                                 // One is there to be read
static uint8_t received;
static int64_t goneAt;                                                              // When the last byte has gone
static int64_t lookAt;                                                              // When it next looks for a byte
static int64_t emptyAt,nextAt;                                                      // When it can take another byte, and when it next interrupts

// *******************************************************************************************
//
//                                     The serial port
//
// *******************************************************************************************

static int _Baud(void) {
    static const int rates[16] = { 115200,50,75,110,135,150,300,600,1200,1800,2400,3600,4800,7200,9600,19200 };
    return rates[control & 15];
}

static int _ByteTime(void) {
    const int bits = 1 + 8 - ((control >> 5) & 3) + ((command & HAS_PARITY) ? 1 : 0) + ((control & 0x80) ? 2 : 1);
    return bits * MICROSECONDS / _Baud();
}

static void _SetupSerial(void) {
    COMUartSetup(_Baud(),8 - ((control >> 5) & 3),(command & HAS_PARITY) ? ((command & EVEN_PARITY) ? 2 : 1) : 0);
}

static void _Send(uint8_t d,int64_t now) {
    COMUartWrite(d);                                                                // Nobody there : it is lost.
    emptyAt = nextAt = (goneAt > now) ? goneAt : now;isWanting = false;             // One can wait while another goes.
    goneAt = emptyAt + _ByteTime();
}

static void _Receive(int64_t now) {
    const int byte = isFull ? -1 : COMUartRead();
    lookAt = now + ((byte < 0) ? LOOK_TIME : _ByteTime());
    if (byte < 0) return;
    received = byte;isFull = true;
    if ((command & ECHO_BITS) == ECHO) _Send(byte,now);
    if (!(command & NO_RECEIVE)) hasCome = true;
}

static bool _CanInterrupt(void) { return (command & IS_ON) && (command & SEND_BITS) == SEND_INTERRUPT; }

static void _RunSerial(int64_t now) {
    if (_CanInterrupt() && now >= nextAt) { isWanting = true;nextAt = ORIC_NEVER; }
    if ((command & IS_ON) && now >= lookAt) _Receive(now);
}

static uint8_t _ReadSerial(int reg,int64_t now) {
    _RunSerial(now);
    if (reg == SERIAL_COMMAND) return command;
    if (reg == SERIAL_CONTROL) return control;
    if (reg == SERIAL_DATA) { isFull = false;return received; }
    const uint8_t s = (isFull ? RECEIVED : 0) | ((now >= emptyAt) ? SENT : 0) | ((isWanting || hasCome) ? INTERRUPTING : 0);
    hasCome = false;
    if (isWanting) { isWanting = false;nextAt = now + _ByteTime(); }
    return s;
}

static void _WriteSerial(int reg,uint8_t d,int64_t now) {
    switch (reg) {
        case SERIAL_DATA:       _Send(d,now);break;
        case SERIAL_STATUS:     command &= 0xE0;isWanting = hasCome = false;break; // A reset
        case SERIAL_CONTROL:    control = d;_SetupSerial();break;
        case SERIAL_COMMAND:
            if (!_CanInterrupt()) nextAt = emptyAt;                                 // It may just have been allowed.
            if (!(command & IS_ON)) lookAt = now;
            command = d;_SetupSerial();
            if (!_CanInterrupt()) isWanting = false;
            break;
    }
}

// *******************************************************************************************
//
//                                         The VIA
//
// *******************************************************************************************

static void _Joysticks(int64_t now) {
    static const uint8_t bits[5] = { 0x10,0x08,0x02,0x01,0x04 };                    // Up, down, left, right, fire
    const uint8_t b = VIAGetPortOutputs(&via,VIA_PORT_B,now);
    uint8_t pins = 0xFF;
    for (int i = 0;i < 5;i++) {
        if (!(b & CHOOSE_0) && (KEYGetPad(0) & (1 << i))) pins &= ~bits[i];
        if (!(b & CHOOSE_1) && (KEYGetPad(1) & (1 << i))) pins &= ~bits[i];
    }
    VIASetPortInputs(&via,VIA_PORT_B,pins,now);
}

void TELReset(int64_t now) {
    VIAReset(&via,now);
    VIASetPortInputs(&via,VIA_PORT_A,0xFF,now);
    command = control = received = 0;isWanting = hasCome = isFull = false;emptyAt = nextAt = lookAt = goneAt = now;
    MEMUseBank(BANK_BITS);
}

bool KEEPINRAM(TELIsAt)(uint8_t a) { return a >= SERIAL_AT; }

uint8_t KEEPINRAM(TELRead)(uint8_t a,int64_t now) {
    if (a >= END_AT) return 0xFF;
    if (a < VIA_AT) return _ReadSerial(a & 3,now);
    if (a == VIA_AT) _Joysticks(now);
    return VIARead(&via,a & 15,now);
}

void KEEPINRAM(TELWrite)(uint8_t a,uint8_t d,int64_t now) {
    if (a >= END_AT) return;
    if (a < VIA_AT) { _WriteSerial(a & 3,d,now);return; }
    VIAWrite(&via,a & 15,d,now);
    const int reg = a & 15;
    if (reg == VIA_ORA || reg == VIA_ORA_NH || reg == VIA_DDRA) MEMUseBank(VIAGetPortOutputs(&via,VIA_PORT_A,now) & BANK_BITS);
}

bool KEEPINRAM(TELIsInterrupting)(int64_t now) { _RunSerial(now);return VIAInterrupt(&via,now) || isWanting || hasCome; }

int64_t KEEPINRAM(TELNext)(int64_t now) {
    const uint32_t cycles = VIACyclesToInterrupt(&via,now);
    const int64_t next = (cycles == 0) ? ORIC_NEVER : now + cycles;
    const int64_t serial = !(command & IS_ON) ? ORIC_NEVER : (_CanInterrupt() && nextAt < lookAt) ? nextAt : lookAt;
    return (serial < next) ? serial : next;
}
