#include "lag_comp.h"

#include <string.h>

void lag_comp_reset(LagHistory *h)
{
    memset(h, 0, sizeof *h);
}

void lag_comp_record(LagHistory *h, uint32_t tick, const LagSlot slots[MAX_PLAYERS])
{
    LagFrame *f = &h->frames[tick % LAG_HIST_LEN];
    f->tick = tick;
    memcpy(f->slots, slots, sizeof f->slots);
    if (h->count < LAG_HIST_LEN) h->count++;
}

int lag_comp_sample(const LagHistory *h, uint32_t want_tick, uint32_t cur_tick,
                    int id, float *x, float *y, float *z)
{
    if (h->count == 0 || id < 0 || id >= MAX_PLAYERS) return 0;
    if (want_tick > cur_tick) want_tick = cur_tick;
    if (cur_tick - want_tick > LAG_MAX_REWIND) want_tick = cur_tick - LAG_MAX_REWIND;

    const LagFrame *f = &h->frames[want_tick % LAG_HIST_LEN];
    if (f->tick != want_tick || !f->slots[id].alive) return 0;
    *x = f->slots[id].x;
    *y = f->slots[id].y;
    *z = f->slots[id].z;
    return 1;
}
