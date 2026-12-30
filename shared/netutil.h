// Tiny ENet helpers shared by client, server and bot.
#ifndef NETUTIL_H
#define NETUTIL_H

#include <stddef.h>
#include <enet/enet.h>
#include "protocol.h"

static inline void net_send(ENetPeer *peer, const void *data, size_t len, int reliable)
{
    ENetPacket *pk = enet_packet_create(data, len, reliable ? ENET_PACKET_FLAG_RELIABLE : 0);
    enet_peer_send(peer, reliable ? CH_RELIABLE : CH_UNRELIABLE, pk);
}

#endif
