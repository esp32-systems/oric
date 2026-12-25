// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      oric_video.c
//      Purpose :   The Oric's picture, on the display.
//      Date :      25th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Core 0 works out each line's cells, as a ULALINE, and queues it. Core 1 draws it. The PC draws it at once.
//      A line the same as it was in the last frame isn't drawn.
//
//      The picture is 240 x 224, shown 4 x 3, so 960 x 672 in the middle of 1280 x 720. That is close to the shape
//      it was on a television.
//

#include <string.h>
#include <stdlib.h>
#include "common_module.h"
#include "display_module.h"
#include "oric_machine.h"
#ifndef RUNTIME
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_heap_caps.h"
#endif

#define CELL_PIXELS     (6)
#define ACROSS          (4)
#define DOWN            (3)
#define WIDTH           (ULA_CELLS * CELL_PIXELS * ACROSS)
#define LEFT            ((DSP_WIDTH - WIDTH) / 2 * DSP_BYTES_PER_PIXEL)
#define TOP             ((DSP_HEIGHT - ULA_LINES * DOWN) / 2)

static volatile bool redraw = true;                                                 // The next frame, all of it
static ULALINE *seen;                                                               // The last frame's
static const uint32_t colours[8] = { 0x000000,0xFF0000,0x00FF00,0xFFFF00,0x0000FF,0xFF00FF,0x00FFFF,0xFFFFFF };

static void *_Allocate(int size,bool internal) {
    #ifdef RUNTIME
    return calloc(1,size);
    #else
    return heap_caps_calloc(1,size,MALLOC_CAP_8BIT | (internal ? MALLOC_CAP_INTERNAL : MALLOC_CAP_SPIRAM));
    #endif
}

/**
 * @brief      Draw a line, if it isn't what is there already. A pixel is 4 across, which is 3 words.
 */
static void KEEPINRAM(_Do)(const ULALINE *l) {
    static bool all = false;
    if (l->line == 0) { all = redraw;redraw = false; }
    ULALINE *was = &seen[l->line];
    if (!all && memcmp(was,l,sizeof(*l)) == 0) return;
    *was = *l;
    uint8_t *buffer = DSPRowBuffer();
    uint32_t *to = (uint32_t *)(buffer + LEFT);
    for (int x = 0;x < ULA_CELLS;x++) {
        const uint32_t ink = colours[l->colours[x] & 7],paper = colours[(l->colours[x] >> 4) & 7];
        for (int bit = 1 << (CELL_PIXELS - 1);bit != 0;bit >>= 1,to += 3) {
            const uint32_t c = (l->pixels[x] & bit) ? ink : paper;
            to[0] = c | (c << 24);to[1] = (c >> 8) | (c << 16);to[2] = (c >> 16) | (c << 8);
        }
    }
    DSPRowOutput(buffer,LEFT,WIDTH * DSP_BYTES_PER_PIXEL,TOP + l->line * DOWN,DOWN);
}

// *******************************************************************************************
//
//                                          The queue
//
// *******************************************************************************************

#ifdef RUNTIME

static bool _QueueInitialise(void) { return true; }
void VIDLine(const ULALINE *l) { _Do(l); }
bool VIDReady(void) { return true; }
void VIDFlush(void) { }

#else

#define JOBS            (256)                                                       // More than a frame, and a power of 2
#define WAKE_AT         (8)                                                         // Waking the task costs more than queueing.
#define VIDEO_CORE      (1)
#define VIDEO_PRIORITY  (3)                                                         // Below the sound's and USB's

static ULALINE *jobs;
static uint32_t added = 0,taken = 0;                                                // Ever
static bool sleeping = false;
static TaskHandle_t task = NULL;

#define GET(v)      __atomic_load_n(&(v),__ATOMIC_SEQ_CST)
#define SET(v,n)    __atomic_store_n(&(v),n,__ATOMIC_SEQ_CST)

static void KEEPINRAM(_Task)(void *arg) {
    while (true) {
        while (taken != GET(added)) { _Do(&jobs[taken % JOBS]);SET(taken,taken + 1); }
        SET(sleeping,true);                                                         // None : sleep, unless one came just now
        if (taken == GET(added)) ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
        SET(sleeping,false);
    }
}

static void KEEPINRAM(_Wake)(void) { if (GET(sleeping)) xTaskNotifyGive(task); }

void KEEPINRAM(VIDLine)(const ULALINE *l) {
    if (added - GET(taken) >= JOBS) { _Wake();while (added - GET(taken) >= JOBS) { } }
    jobs[added % JOBS] = *l;
    SET(added,added + 1);
    if (l->line == ULA_LINES - 1 || added - GET(taken) >= WAKE_AT) _Wake();
}

bool KEEPINRAM(VIDReady)(void) { return GET(taken) == GET(added); }

/**
 * @brief      Wait until everything queued is drawn, as the frame buffer is wanted.
 */
void VIDFlush(void) {
    if (xTaskGetCurrentTaskHandle() == task) return;                                // (It is the drawing that wants it.)
    _Wake();
    while (!VIDReady()) vTaskDelay(1);
}

static bool _QueueInitialise(void) {
    jobs = _Allocate(JOBS * sizeof(ULALINE),true);
    if (jobs == NULL) return false;
    xTaskCreatePinnedToCore(_Task,"video",4096,NULL,VIDEO_PRIORITY,&task,VIDEO_CORE);
    DSPSetWait(VIDFlush);
    return true;
}

#endif

bool VIDInitialise(void) {
    seen = _Allocate(ULA_LINES * sizeof(ULALINE),false);
    return seen != NULL && _QueueInitialise();
}

void VIDRedraw(void) { redraw = true; }
