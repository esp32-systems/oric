// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      ula_module.h
//      Purpose :   The Oric's ULA : its picture, a line at a time.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once
#include <stdint.h>
#include <stdbool.h>

#define ULA_CELLS       (40)                                                        // In a line, each 6 pixels
#define ULA_LINES       (224)
#define ULA_HIRES_LINES (200)                                                       // The rest are always text.

typedef struct {
    uint8_t mode;                                                                   // The last mode attribute : bit 2 hires, bit 1 50Hz. It is kept from line to line.
    uint32_t frames;                                                                // For flashing
} ULA;

typedef struct {                                                                    // What a line looks like
    int16_t line;                                                                   // 0 to 223
    uint8_t pixels[ULA_CELLS];                                                      // 6 bits each, the top one on the left
    uint8_t colours[ULA_CELLS];                                                     // Ink, and paper in the high 4 bits. Bit 0 red, 1 green, 2 blue
} __attribute__((aligned(4))) ULALINE;

void ULAReset(ULA *u);
void ULAFetch(ULA *u,const uint8_t *ram,int line,ULALINE *l);                       // ram is all 64K
bool ULAIs60Hz(const ULA *u);
