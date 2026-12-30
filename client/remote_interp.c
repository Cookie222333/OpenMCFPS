#include "remote_interp.h"

#include <string.h>

#define RBUF_CAP 16

typedef struct {
    double   t;
    uint32_t tick;
    float    x, y, z, yaw, pitch;
    int      alive;
} RemoteSample;

typedef struct {
    RemoteSample buf[RBUF_CAP];
    int          count;
    int          head;
} RemoteTrack;

static RemoteTrack tracks[MAX_PLAYERS];

static float lerp_angle(float a, float b, float t)
{
    float d = proto_wrap_angle(b - a);
    return proto_wrap_angle(a + d * t);
}

void rinterp_reset(void)
{
    memset(tracks, 0, sizeof tracks);
}

void rinterp_clear(int id)
{
    if (id >= 0 && id < MAX_PLAYERS) tracks[id].count = 0;
}

void rinterp_push(int id, double now, uint32_t tick, float x, float y, float z,
                  float yaw, float pitch, int alive)
{
    if (id < 0 || id >= MAX_PLAYERS) return;
    RemoteTrack *tr = &tracks[id];
    int idx;
    if (tr->count == RBUF_CAP) {
        tr->head = (tr->head + 1) % RBUF_CAP;
        idx = (tr->head + tr->count - 1) % RBUF_CAP;
    } else {
        idx = (tr->head + tr->count++) % RBUF_CAP;
    }
    tr->buf[idx] = (RemoteSample){ now, tick, x, y, z, yaw, pitch, alive };
}

void rinterp_apply(ClientWorld *w, double now)
{
    double render_t = now - INTERP_DELAY;
    uint32_t est_tick = w->server_tick;
    for (int i = 0; i < MAX_PLAYERS; i++) {
        if (i == w->my_id || !w->players[i].active) continue;
        RemoteTrack *tr = &tracks[i];
        if (tr->count == 0) continue;

        const RemoteSample *a = &tr->buf[tr->head];
        const RemoteSample *b = a;
        for (int k = 0; k < tr->count - 1; k++) {
            const RemoteSample *s0 = &tr->buf[(tr->head + k) % RBUF_CAP];
            const RemoteSample *s1 = &tr->buf[(tr->head + k + 1) % RBUF_CAP];
            a = s0; b = s1;
            if (s0->t <= render_t && render_t <= s1->t) break;
        }
        float alpha = 0.0f;
        if (b->t > a->t) {
            alpha = (float)((render_t - a->t) / (b->t - a->t));
            if (alpha < 0.0f) alpha = 0.0f;
            if (alpha > 1.25f) alpha = 1.25f;
        }
        float jdx = b->x - a->x, jdz = b->z - a->z;
        if (jdx * jdx + jdz * jdz > 16.0f || !a->alive) alpha = 1.0f;

        ViewPlayer *vp = &w->players[i];
        vp->x = a->x + (b->x - a->x) * alpha;
        vp->y = a->y + (b->y - a->y) * alpha;
        vp->z = a->z + (b->z - a->z) * alpha;
        float ca = alpha > 1.0f ? 1.0f : alpha;
        vp->yaw = lerp_angle(a->yaw, b->yaw, ca);
        vp->pitch = a->pitch + (b->pitch - a->pitch) * ca;
        est_tick = a->tick;
    }
    w->render_tick = est_tick;
}
