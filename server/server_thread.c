#include "server_thread.h"

#include <stdint.h>
#include <string.h>
#include <enet/enet.h>
#include "protocol.h"

#ifdef _WIN32
#include <process.h>
#include <windows.h>
static HANDLE th_handle;
#else
#include <pthread.h>
static pthread_t th_handle;
#endif

static volatile int th_running = 0;
static volatile int th_stop = 0;

static void run_loop(void)
{
    const uint32_t tick_ms = 1000 / TICK_RATE;
    uint32_t next = enet_time_get() + tick_ms;
    while (!th_stop) {
        for (;;) {
            if (th_stop) break;
            int32_t wait = (int32_t)(next - enet_time_get());
            if (wait <= 0) break;
            if (wait > 20) wait = 20;
            srv_poll(wait);
        }
        if (th_stop) break;
        srv_poll(0);
        next += tick_ms;
        uint32_t now = enet_time_get();
        if ((int32_t)(now - next) > 200) next = now + tick_ms;
        srv_tick();
    }
    srv_shutdown();
    th_running = 0;
}

#ifdef _WIN32
static unsigned __stdcall thread_fn(void *arg)
{
    (void)arg;
    run_loop();
    return 0;
}
#else
static void *thread_fn(void *arg)
{
    (void)arg;
    run_loop();
    return NULL;
}
#endif

int srv_thread_start(const SrvConfig *cfg)
{
    if (th_running) srv_thread_stop();
    SrvConfig c = *cfg;
    c.init_enet = 0;
    if (srv_init(&c) != 0) return 1;
    th_stop = 0;
    th_running = 1;
#ifdef _WIN32
    th_handle = (HANDLE)_beginthreadex(NULL, 0, thread_fn, NULL, 0, NULL);
    if (!th_handle) { srv_shutdown(); th_running = 0; return 1; }
#else
    if (pthread_create(&th_handle, NULL, thread_fn, NULL) != 0) {
        srv_shutdown(); th_running = 0; return 1;
    }
#endif
    return 0;
}

void srv_thread_stop(void)
{
    if (!th_running) return;
    th_stop = 1;
#ifdef _WIN32
    if (th_handle) {
        WaitForSingleObject(th_handle, 3000);
        CloseHandle(th_handle);
        th_handle = NULL;
    }
#else
    pthread_join(th_handle, NULL);
#endif
    th_running = 0;
}

int srv_thread_running(void)
{
    return th_running != 0;
}
