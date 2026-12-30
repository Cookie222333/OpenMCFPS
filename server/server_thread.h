// Cross-platform background thread hosting game_server inside the client ("Host Match").
#ifndef SERVER_THREAD_H
#define SERVER_THREAD_H

#include "game_server.h"

int  srv_thread_start(const SrvConfig *cfg);  // 0 on success
void srv_thread_stop(void);
int  srv_thread_running(void);

#endif
