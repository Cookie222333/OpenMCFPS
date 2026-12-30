// Standalone headless authoritative server entry (v4).
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <enet/enet.h>
#include "game_server.h"
#include "protocol.h"

int main(int argc, char **argv)
{
    SrvConfig cfg = { DEFAULT_PORT, NULL, 0, 0, 0, DEFAULT_TIME_LIM, MODE_DEFUSE, 1, "plugins" };
    long max_ticks = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--help") || !strcmp(argv[i], "-h")) {
            puts("OpenMCFPS Dedicated Server (UDP / ENet 1.3.18)\n"
                 "Usage: tinyfps_server [--port 27015] [--bind 0.0.0.0] [--map 0]\n"
                 "       [--mode defuse|ffa|tdm] [--bots 0..9] [--limit 13]\n"
                 "       [--timelimit 300] [--plugins plugins] [--ticks 0]");
            return 0;
        }
        if (i + 1 >= argc) break;
        if (!strcmp(argv[i], "--port")) cfg.port = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--ticks")) max_ticks = atol(argv[++i]);
        else if (!strcmp(argv[i], "--bind")) cfg.bind_addr = argv[++i];
        else if (!strcmp(argv[i], "--map")) cfg.map_index = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--bots")) cfg.bot_count = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--limit") || !strcmp(argv[i], "--fraglimit")) cfg.limit = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--timelimit")) cfg.time_limit = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--plugins")) cfg.plugin_dir = argv[++i];
        else if (!strcmp(argv[i], "--mode")) {
            const char *m = argv[++i];
            if (!strcmp(m, "ffa")) cfg.game_mode = MODE_FFA;
            else if (!strcmp(m, "tdm")) cfg.game_mode = MODE_TDM;
            else cfg.game_mode = MODE_DEFUSE;
        }
    }
    setvbuf(stdout, NULL, _IONBF, 0);
    if (srv_init(&cfg) != 0) return 1;

    const uint32_t tick_ms = 1000 / TICK_RATE;
    uint32_t next = enet_time_get() + tick_ms;
    for (long tick = 1; max_ticks == 0 || tick <= max_ticks; tick++) {
        for (;;) {
            int32_t wait = (int32_t)(next - enet_time_get());
            if (wait <= 0) break;
            srv_poll(wait);
        }
        srv_poll(0); next += tick_ms;
        uint32_t now = enet_time_get();
        if ((int32_t)(now - next) > 200) next = now + tick_ms;
        srv_tick();
        if (tick % (TICK_RATE * 10) == 0)
            printf("[server] tick %ld, %d online, tx=%.1f KB/s\n", tick, srv_player_count(), srv_tx_kbps());
    }
    printf("[server] final tx=%.2f KB/s\n", srv_tx_kbps());
    srv_shutdown();
    puts("[server] stopped");
    return 0;
}
