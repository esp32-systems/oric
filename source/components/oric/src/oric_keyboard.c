// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      oric_keyboard.c
//      Purpose :   The Oric's keyboard and joysticks, from USB ones.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A position is $RB : row R, and B its bit in the AY-3-8912's port A, which chooses columns. With SHIFTED, SHIFT
//      is pressed too. The keys are where they are on a PC, and :
//
//          PC key          Oric key                    PC key          Oric key
//          Backspace       DEL                         Page Down       The reset button underneath (an NMI)
//          Alt (either)    FUNCT                       `               The pound sign (SHIFT and -)
//
//      A joystick was an extra. A gamepad can be the cursor keys and SPACE, which many games can use, or one of two
//      interfaces on the printer's port, IJK's or PASE's. Both have two joysticks.
//

#include <string.h>
#include "common_module.h"
#include "oric_machine.h"
#include "keyboard_module.h"
#include "usb_keycodes.h"

#define SHIFTED         (8)
#define LEFT_SHIFT      (0x44)
#define ROWS            (8)
#define NOTHING         (0xFF)

static const uint8_t keyMap[][2] = {
    { KEY_7,0x00 },{ KEY_N,0x01 },{ KEY_5,0x02 },{ KEY_V,0x03 },{ KEY_1,0x05 },{ KEY_X,0x06 },{ KEY_3,0x07 },
    { KEY_J,0x10 },{ KEY_T,0x11 },{ KEY_R,0x12 },{ KEY_F,0x13 },{ KEY_ESC,0x15 },{ KEY_Q,0x16 },{ KEY_D,0x17 },
    { KEY_M,0x20 },{ KEY_6,0x21 },{ KEY_B,0x22 },{ KEY_4,0x23 },{ KEY_LEFTCTRL,0x24 },{ KEY_RIGHTCTRL,0x24 },
    { KEY_Z,0x25 },{ KEY_2,0x26 },{ KEY_C,0x27 },
    { KEY_K,0x30 },{ KEY_9,0x31 },{ KEY_SEMICOLON,0x32 },{ KEY_MINUS,0x33 },{ KEY_BACKSLASH,0x36 },{ KEY_APOSTROPHE,0x37 },
    { KEY_SPACE,0x40 },{ KEY_COMMA,0x41 },{ KEY_DOT,0x42 },{ KEY_UP,0x43 },{ KEY_LEFTSHIFT,0x44 },{ KEY_LEFT,0x45 },
    { KEY_DOWN,0x46 },{ KEY_RIGHT,0x47 },
    { KEY_U,0x50 },{ KEY_I,0x51 },{ KEY_O,0x52 },{ KEY_P,0x53 },{ KEY_LEFTALT,0x54 },{ KEY_RIGHTALT,0x54 },
    { KEY_BACKSPACE,0x55 },{ KEY_RIGHTBRACE,0x56 },{ KEY_LEFTBRACE,0x57 },
    { KEY_Y,0x60 },{ KEY_H,0x61 },{ KEY_G,0x62 },{ KEY_E,0x63 },{ KEY_A,0x65 },{ KEY_S,0x66 },{ KEY_W,0x67 },
    { KEY_8,0x70 },{ KEY_L,0x71 },{ KEY_0,0x72 },{ KEY_SLASH,0x73 },{ KEY_RIGHTSHIFT,0x74 },{ KEY_ENTER,0x75 },
    { KEY_KPENTER,0x75 },{ KEY_EQUAL,0x77 },{ KEY_GRAVE,0x33|SHIFTED },
};

static uint8_t matrix[ROWS];                                                        // Bit set : pressed
static bool isNMI = false;
static uint8_t pads[2],held[2];                                                     // Gamepads, and what control.py says
static int joystick = JOYSTICK_KEYS;

static void _Press(int at) {
    matrix[at >> 4] |= 1 << (at & 7);
    if (at & SHIFTED) matrix[LEFT_SHIFT >> 4] |= 1 << (LEFT_SHIFT & 7);
}

// *******************************************************************************************
//
//                                          Typing
//
// *******************************************************************************************

//
//      SHIFTED is bit 3, so a position's bit is 0 to 7 and there is room for it.
//
static const char typeChars[] = "7n5v1x3jtrf\x1Bqdm6b4z2ck9;-\\' ,.\x0B\x08\x0C\x09uiop\x7F][yhgeasw8l0/\n=" "&%!#^$@(:_|\"<>}{*)?+";
static const uint8_t typeKeys[] = {
    0x00,0x01,0x02,0x03,0x05,0x06,0x07,                                             // 7n5v1x3
    0x10,0x11,0x12,0x13,0x15,0x16,0x17,                                             // jtrf ESC qd
    0x20,0x21,0x22,0x23,0x25,0x26,0x27,                                             // m6b4z2c
    0x30,0x31,0x32,0x33,0x36,0x37,                                                  // k9;-\'
    0x40,0x41,0x42,0x43,0x45,0x46,0x47,                                             // space , . up left down right
    0x50,0x51,0x52,0x53,0x55,0x56,0x57,                                             // uiop DEL ][
    0x60,0x61,0x62,0x63,0x65,0x66,0x67,                                             // yhgeasw
    0x70,0x71,0x72,0x73,0x75,0x77,                                                  // 8l0/ RETURN =
    0x00|SHIFTED,0x02|SHIFTED,0x05|SHIFTED,0x07|SHIFTED,0x21|SHIFTED,0x23|SHIFTED,0x26|SHIFTED,0x31|SHIFTED, // &%!#^$@(
    0x32|SHIFTED,0x33|SHIFTED,0x36|SHIFTED,0x37|SHIFTED,0x41|SHIFTED,0x42|SHIFTED,0x56|SHIFTED,0x57|SHIFTED, // :_|"<>}{
    0x70|SHIFTED,0x72|SHIFTED,0x73|SHIFTED,0x77|SHIFTED                             // *)?+
};
_Static_assert(sizeof(typeChars) == sizeof(typeKeys) + 1,"Each character has a key");

#define CONTROL         (0x24)
#define CONTROL_LETTERS (0x80)                                                      // $81 is CTRL and A, and so on
#define DOWN_FRAMES     (5)                                                         // The ROM looks 33 times a second, and wants to see it go up.
#define KEY_FRAMES      (8)
#define LINE_FRAMES     (20)                                                        // After RETURN, for BASIC to do it

static char typing[512];
static int typeAt = -1,typeFrame = 0;                                               // -1 : not typing

/**
 * @brief      Type some text : a key every 8 frames.
 */
void KEYType(const char *text) {
    strncpy(typing,text,sizeof(typing) - 1);
    typeAt = typeFrame = 0;
}
bool KEYIsTyping(void) { return typeAt >= 0; }

static void _PressTyped(void) {
    if (typeAt < 0) return;
    const uint8_t c = typing[typeAt];
    if (c == '\0') { typeAt = -1;return; }
    if (typeFrame < DOWN_FRAMES) {
        const bool isControl = c > CONTROL_LETTERS && c <= CONTROL_LETTERS + 26,isCapital = c >= 'A' && c <= 'Z';
        const char *p = strchr(typeChars,isControl ? c - CONTROL_LETTERS + 'a' - 1 : isCapital ? c + 32 : c);
        const int at = (p == NULL) ? NOTHING : typeKeys[p - typeChars] | (isCapital ? SHIFTED : 0);
        if (at != NOTHING && (at & SHIFTED) && typeFrame == 0) _Press(LEFT_SHIFT);  // SHIFT first, as the ROM may look at any time.
        else if (at != NOTHING) _Press(at);
        if (isControl) _Press(CONTROL);
    }
    if (++typeFrame >= ((c == '\n') ? LINE_FRAMES : KEY_FRAMES)) { typeFrame = 0;typeAt++; }
}

// *******************************************************************************************
//
//                                      What is pressed
//
// *******************************************************************************************

void KEYSetPad(int n,uint8_t bits) { pads[n & 1] = bits; }
void KEYHoldPad(int n,uint8_t bits) { held[n & 1] = bits; }
uint8_t KEYGetPad(int n) { return pads[n] | held[n]; }
void KEYSetJoystick(int kind) { joystick = kind; }
int KEYGetJoystick(void) { return joystick; }
bool KEEPINRAM(KEYIsJoystick)(void) { return joystick == JOYSTICK_IJK || joystick == JOYSTICK_PASE; }

void KEYUpdate(void) {
    memset(matrix,0,sizeof(matrix));
    for (unsigned i = 0;i < sizeof(keyMap) / 2;i++) if (KBDIsUSBKeyDown(keyMap[i][0])) _Press(keyMap[i][1]);
    if (!KEYIsJoystick() && oric.machine != MACHINE_TELESTRAT) {                    // (That has its own ports for them.)
        static const uint8_t cursors[] = { 0x43,0x46,0x45,0x47,0x40 };              // In the order of the pad's bits
        static const uint8_t leftDown[] = { 0x43,0x47,0x45,0x46,0x40 };             // Right is DOWN, which is beside LEFT on an Oric (Xenon 1)
        const uint8_t *keys = (joystick == JOYSTICK_KEYS) ? cursors : leftDown;
        for (int i = 0;i < 5;i++) if ((pads[0] | pads[1] | held[0] | held[1]) & (1 << i)) _Press(keys[i]);
    }
    _PressTyped();
    isNMI = KBDIsUSBKeyDown(KEY_PAGEDOWN);
}

bool KEYIsNMI(void) { return isNMI; }
bool KEEPINRAM(KEYIsDown)(int row,uint8_t columns) { return (matrix[row] & (uint8_t)~columns) != 0; }

/**
 * @brief      A joystick interface on port A. Bits 6 and 7 choose the joystick, and it pulls the others down.
 *
 * @param[in]  a       What is on the port
 * @param[in]  ddrA    Which are outputs
 * @param[in]  strobe  The printer's strobe is low : IJK's needs that
 *
 * @return     0 for each that is pulled down
 */
uint8_t KEEPINRAM(KEYReadJoystick)(uint8_t a,uint8_t ddrA,bool strobe) {
    static const uint8_t ijk[5] = { 0x10,0x08,0x02,0x01,0x04 },pase[5] = { 0x10,0x08,0x01,0x02,0x20 }; // Up, down, left, right, fire
    const uint8_t *bits = (joystick == JOYSTICK_IJK) ? ijk : pase;
    if ((ddrA & 0xC0) != 0xC0 || (joystick == JOYSTICK_IJK && !strobe)) return 0xFF;
    uint8_t pins = (joystick == JOYSTICK_IJK) ? 0xFF & ~0x20 : 0xFF;                // (IJK's bit 5 says that it is there.)
    for (int n = 0;n < 2;n++) {
        const int selected = (joystick == JOYSTICK_IJK) ? !(a & (n ? 0x40 : 0x80)) : (a & (n ? 0x40 : 0x80)) != 0;
        for (int i = 0;i < 5 && selected;i++) if ((pads[n] | held[n]) & (1 << i)) pins &= ~bits[i];
    }
    return pins;
}
