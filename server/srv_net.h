// Server ENet packet handling and snapshot broadcasting (internal server module).
#ifndef SRV_NET_H
#define SRV_NET_H

#include "srv_state.h"

void srv_net_broadcast_player(SrvState *s, int id, uint8_t active);
void srv_net_handle_event(SrvState *s, ENetEvent *ev);
void srv_net_send_snapshots(SrvState *s);

#endif
