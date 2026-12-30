// Lag compensation history ring buffer (server-only).
#ifndef LAG_COMP_H
#define LAG_COMP_H

#include <stdint.h>
#include "protocol.h"

#define LAG_HIST_LEN   32
#define LAG_MAX_REWIND 8   // max ~266 ms rewind at 30 Hz

typedef struct {
    uint8_t alive;
    float   x, y, z;
} LagSlot;

typedef struct {
    uint32_t tick;
    LagSlot  slots[MAX_PLAYERS];
} LagFrame;

typedef struct {
    LagFrame frames[LAG_HIST_LEN];
    int      count;
} LagHistory;

void lag_comp_reset(LagHistory *h);
void lag_comp_record(LagHistory *h, uint32_t tick, const LagSlot slots[MAX_PLAYERS]);
int  lag_comp_sample(const LagHistory *h, uint32_t want_tick, uint32_t cur_tick,
                     int id, float *x, float *y, float *z);

#endif
