// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      tape.c
//      Purpose :   A cassette, from a .tap file : its signal, and its bytes.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A .tap file is the bytes that were on the tape : some $16s, $24, a header of 9 bytes, a name that ends with 0,
//      and the data. The header has the data's last address (4,5) and its first (6,7), high bytes first.
//
//      On the tape a byte is 13 bits : 0, its bits from the lowest, odd parity, and three 1s. A bit is a short half,
//      then a short one for a 1, or a long one for a 0. This is the ROM's quick speed, 2400 baud. The ROM measures from
//      each rising edge to the next.
//
//      Many files are a byte shorter than their header says, as whatever made them took the last address to be the one
//      after it. The ROM would wait for that byte for ever, so there is one.
//
//      What isn't in the file is made up : hundreds of $16s where it has a few, and a gap after the header and after
//      the data, as the ROM does other things then.
//

#include <stddef.h>
#include "common_module.h"
#include "tape_module.h"

#define NEVER           (INT64_MAX / 2)
#define SHORT           (210)                                                       // Microseconds, from the ROM's timer
#define LONG            (418)
#define BITS            (13)
#define PARITY_BIT      (9)
#define SYNC            (0x16)
#define HEADER_START    (0x24)
#define HEADER_SIZE     (9)
#define LEADER          (256)                                                       // $16s
#define HEADER_GAP      (120)                                                       // 1s, of 0.4ms
#define DATA_GAP        (1200)
#define WAIT            (100000)                                                    // After the ROM's routines were caught, before there is a signal

static bool _IsSync(const TAPE *t,int at) {
    return at + 3 <= t->size && t->data[at] == SYNC && t->data[at + 1] == SYNC && t->data[at + 2] == SYNC;
}

/**
 * @brief      The tape has come to a byte. If it starts a file, find where its parts end.
 */
static void _LookAt(TAPE *t) {
    t->bit = 0;
    if (t->at == t->headerEnd) { t->ones = HEADER_GAP;t->headerEnd = -1; }
    if (t->at == t->dataEnd) { t->ones = DATA_GAP;t->dataEnd = -1; }
    if (t->at < t->dataEnd || t->leader > 0 || !_IsSync(t,t->at) || (t->at > 0 && t->data[t->at - 1] == SYNC)) return;
    t->leader = LEADER;
    int p = t->at;
    while (p < t->size && t->data[p] == SYNC) p++;
    if (p + 1 + HEADER_SIZE >= t->size || t->data[p] != HEADER_START) return;
    const uint8_t *h = t->data + p + 1;
    p += 1 + HEADER_SIZE;
    while (p < t->size && t->data[p] != 0) p++;
    t->headerEnd = p + 1;
    const int length = ((h[4] << 8) | h[5]) - ((h[6] << 8) | h[7]) + 1;
    t->dataEnd = (length > 0) ? t->headerEnd + length : -1;
    if (t->dataEnd == t->size + 1) t->size++;                                       // (It ends a byte early. There is one more, that is 0.)
}

void TAPRewind(TAPE *t) {
    t->at = t->ones = t->leader = 0;
    t->headerEnd = t->dataEnd = -1;
    if (t->data != NULL) _LookAt(t);
}

void TAPInsert(TAPE *t,const uint8_t *data,int size) {
    t->data = data;t->size = (data == NULL) ? 0 : size;
    TAPRewind(t);
}

bool TAPIsAtEnd(const TAPE *t) { return t->at >= t->size; }

void TAPSetMotor(TAPE *t,bool on,int64_t now) {
    if (on == t->motor) return;
    t->motor = on;
    if (on) t->next = now + LONG; else t->level = false;
}

// *******************************************************************************************
//
//                                          Its signal
//
// *******************************************************************************************

int64_t TAPNext(const TAPE *t) { return (t->motor && !TAPIsAtEnd(t)) ? t->next : NEVER; }

/**
 * @return     The bit that is being played.
 */
static bool _Bit(const TAPE *t) {
    if (t->ones > 0 || t->bit > PARITY_BIT) return true;
    const uint8_t d = t->data[t->at];
    if (t->bit == 0) return false;
    if (t->bit < PARITY_BIT) return (d >> (t->bit - 1)) & 1;
    return !(__builtin_popcount(d) & 1);
}

static void _NextBit(TAPE *t) {
    if (t->ones > 0) { t->ones--;return; }
    if (++t->bit < BITS) return;
    t->bit = 0;
    if (t->leader > 0) { t->leader--;return; }                                      // The same $16 again
    t->at++;
    if (!TAPIsAtEnd(t)) _LookAt(t);
}

void TAPRun(TAPE *t,int64_t now) {
    while (TAPNext(t) <= now) {
        const int64_t at = t->next;
        t->level = !t->level;
        t->next = at + ((t->level || _Bit(t)) ? SHORT : LONG);                      // High is the first half, always short.
        if (!t->level) _NextBit(t);
        t->edge(t->level,at);
    }
}

// *******************************************************************************************
//
//                                          Its bytes
//
// *******************************************************************************************

static void _Caught(TAPE *t,int64_t now) { t->next = now + WAIT;t->bit = 0;t->level = false; }

bool TAPSync(TAPE *t,int64_t now) {
    _Caught(t,now);
    while (!TAPIsAtEnd(t) && !_IsSync(t,t->at)) t->at++;
    t->ones = t->leader = 0;
    if (TAPIsAtEnd(t)) return false;
    _LookAt(t);
    return true;
}

int TAPByte(TAPE *t,int64_t now) {
    _Caught(t,now);
    if (TAPIsAtEnd(t)) return -1;
    const uint8_t d = t->data[t->at++];
    t->ones = t->leader = 0;
    if (!TAPIsAtEnd(t)) _LookAt(t);
    return d;
}
