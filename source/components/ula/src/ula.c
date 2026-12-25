// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      ula.c
//      Purpose :   The Oric's ULA : its picture, a line at a time.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The picture has no registers, and no colour memory. A byte whose bits 5 and 6 are both 0 is an attribute :
//      it changes something from there to the end of the line, and shows as a cell of paper.
//
//          0-7     Ink                             16-23   Paper
//          8-15    Bit 0 the other characters,     24-31   Bit 2 hires, bit 1 50Hz. This is kept, until
//                  1 double height, 2 flashing             another is found
//
//      Any other byte is 6 pixels (hires), or a character. Bit 7 inverts the colours of its cell, whatever it is.
//      Each line starts as white on black, with ordinary characters.
//
//      Text is at $BB80, with characters at $B400 and $B800. Hires is at $A000. While that is on, the characters are
//      at $9800 and $9C00, and the last three rows are still text. The mode can change in the middle of a line.
//

#include "common_module.h"
#include "ula_module.h"

#define TEXT_AT         (0xBB80)
#define HIRES_AT        (0xA000)
#define TEXT_FONT       (0xB400)
#define HIRES_FONT      (0x9800)
#define FONT_SIZE       (0x400)                                                     // To the other characters
#define MODE_50HZ       (2)
#define MODE_HIRES      (4)
#define FLASH           (16)                                                        // Frames that it is off for, then on for
#define WHITE           (7)

enum { STYLE_OTHER = 1,STYLE_DOUBLE = 2,STYLE_FLASH = 4 };

void ULAReset(ULA *u) { u->mode = MODE_50HZ;u->frames = 0; }
bool ULAIs60Hz(const ULA *u) { return !(u->mode & MODE_50HZ); }

/**
 * @brief      Work out what a line looks like, from memory as it is now.
 */
void KEEPINRAM(ULAFetch)(ULA *u,const uint8_t *ram,int line,ULALINE *l) {
    const uint8_t *text = ram + TEXT_AT + (line >> 3) * ULA_CELLS,*hires = ram + HIRES_AT + line * ULA_CELLS;
    const bool canBeHires = line < ULA_HIRES_LINES,isOff = (u->frames & FLASH) != 0;
    uint8_t ink = WHITE,paper = 0,style = 0,mode = u->mode;
    l->line = line;
    for (int x = 0;x < ULA_CELLS;x++) {
        const bool isHires = (mode & MODE_HIRES) && canBeHires;
        const uint8_t c = isHires ? hires[x] : text[x];
        uint8_t pixels = 0;
        if ((c & 0x60) == 0) {
            switch ((c >> 3) & 3) {
                case 0:     ink = c & 7;break;
                case 1:     style = c & 7;break;
                case 2:     paper = c & 7;break;
                case 3:     mode = c & 7;break;
            }
        } else if (isHires) pixels = c & 0x3F;
        else {
            const int row = ((style & STYLE_DOUBLE) ? line >> 1 : line) & 7;        // (Odd rows of text have the bottom halves.)
            const uint8_t *font = ram + ((mode & MODE_HIRES) ? HIRES_FONT : TEXT_FONT) + ((style & STYLE_OTHER) ? FONT_SIZE : 0);
            pixels = font[(c & 0x7F) * 8 + row] & 0x3F;
        }
        if ((style & STYLE_FLASH) && isOff) pixels = 0;
        const uint8_t colours = ink | (paper << 4);
        l->pixels[x] = pixels;l->colours[x] = (c & 0x80) ? colours ^ 0x77 : colours;
    }
    u->mode = mode;
}
