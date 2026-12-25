// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      oric_sound.c
//      Purpose :   The AY-3-8912's sound, made on core 1.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Core 0 queues each write to it, with the cycle that it was at. Core 1 makes the sound a little behind the
//      machine, so each is done at its own time. That is what makes speech and samples, played with the volume
//      registers, work. (From atariste's atariste_sound.c.)
//
//      The sound's clock and the machine's are not quite the same, so the cycles in each sample are changed by
//      up to 1 in 200 to stay the same time behind.
//

#include <stdlib.h>
#include "common_module.h"
#include "oric_machine.h"
#ifndef RUNTIME
#include "esp_heap_caps.h"
#endif

#define EVENTS          (8192)                                                      // A power of 2
#define PLAY_BEHIND     (ORIC_CLOCK / 1000 * 36)                                    // Cycles. More than a frame and a block
#define PLAY_MOST       (ORIC_CLOCK / 1000 * 120)                                   // Any more, and miss some out
#define LEVEL           (24000.0f)
#define RESET           (0xFF)                                                      // Not a register

typedef struct { uint32_t time;uint8_t reg,d; } EVENT;

static EVENT *events;
static uint32_t in = 0,out = 0;
static bool lost = false;                                                           // The queue was full
static uint32_t machineTime = 0;                                                    // Which core 1 looks at

static AY8912 ay;                                                                   // Core 1's
static uint32_t cyclesPerSample,playTime = 0,playPart = 0,stepPart = 0;             // cyclesPerSample is x 65536
static float steady = 0.0f;

#define GET(v)          __atomic_load_n(&(v),__ATOMIC_ACQUIRE)
#define SET(v,n)        __atomic_store_n(&(v),n,__ATOMIC_RELEASE)

bool AUDInitialise(int sampleRate) {
    #ifdef RUNTIME
    events = malloc(sizeof(EVENT) * EVENTS);
    #else
    events = heap_caps_malloc(sizeof(EVENT) * EVENTS,MALLOC_CAP_SPIRAM);
    #endif
    cyclesPerSample = (uint32_t)(65536.0 * ORIC_CLOCK / sampleRate + 0.5);
    AYReset(&ay);
    return events != NULL;
}

void KEEPINRAM(AUDWrite)(int reg,uint8_t d,int64_t now) {
    if (events == NULL) return;
    if (in - GET(out) >= EVENTS) { SET(lost,true);return; }
    events[in % EVENTS] = (EVENT){ (uint32_t)now,reg,d };
    SET(in,in + 1);
}

void AUDReset(int64_t now) { AUDWrite(RESET,0,now);SET(machineTime,(uint32_t)now); }
void AUDAdvance(int64_t now) { SET(machineTime,(uint32_t)now); }

// *******************************************************************************************
//
//                                      Core 1 : the sound
//
// *******************************************************************************************

/**
 * @brief      Do the events up to a time.
 */
static inline void _Events(uint32_t until) {
    while (out != GET(in) && (int32_t)(events[out % EVENTS].time - until) <= 0) {
        const EVENT *e = &events[out % EVENTS];
        if (e->reg == RESET) AYReset(&ay); else AYWrite(&ay,e->reg,e->d);
        SET(out,out + 1);
    }
}

static void _Make(int16_t *stereo,int frames,uint32_t step,uint32_t until) {
    for (;frames > 0;frames--) {
        playPart += step;
        const uint32_t cycles = playPart >> 16;
        playPart &= 0xFFFF;
        if ((int32_t)(until - playTime) > (int32_t)cycles) playTime += cycles;      // (Stopped : the same sound goes on.)
        _Events(playTime);
        stepPart += cycles;
        const float y = AYRun(&ay,stepPart / AY_STEP_CLOCKS) * LEVEL;
        stepPart %= AY_STEP_CLOCKS;
        steady += (y - steady) * 0.0005f;                                           // Nothing below about 4Hz
        const float x = y - steady;
        *stereo++ = (int16_t)x;*stereo++ = (int16_t)x;
    }
}

void AUDFill(int16_t *stereo,int frames) {
    static float average = PLAY_BEHIND;
    const uint32_t now = GET(machineTime);
    int32_t behind = (int32_t)(now - playTime);
    if (GET(lost)) {                                                                // Start again, from what was written.
        SET(lost,false);
        SET(out,GET(in));
        for (int r = 0;r < 13;r++) AYWrite(&ay,r,oric.ay.reg[r]);                   // (13 would start its envelope again.)
    }
    if (behind > PLAY_MOST || behind < 0) {                                         // Faster than real, or restarted
        playTime = now - PLAY_BEHIND;
        _Events(playTime);
        behind = PLAY_BEHIND;average = PLAY_BEHIND;
    }
    average += ((float)behind - average) * 0.02f;
    float change = (average - PLAY_BEHIND) * (0.005f / (PLAY_BEHIND / 2));
    change = (change > 0.005f) ? 0.005f : (change < -0.005f) ? -0.005f : change;
    _Make(stereo,frames,(uint32_t)((float)cyclesPerSample * (1.0f + change)),now);
}
