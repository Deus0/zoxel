// the rooms a player hosts, browses and joins: its room or net player linked to it both ways (NetLink)
//  - what each streams is set by the game (NetTransformLink, controllers/net), where it lives too (a realm, games/net)

#ifdef zox_windows
void initialize_windows_sockets();
#endif

static inline void net_sockets_begin() {
#ifdef zox_windows
    initialize_windows_sockets();
#endif
}

// opens a room for a player on the first free host port, named; 0 if every host port is taken
entity net_host(ecs* world, entity player, const char* name) {
    net_sockets_begin();
    int port = 0;
    const int sock = open_host_socket(&port);
    if (sock < 0) {
        return 0;
    }
    const entity room = spawn_net_room(world, port);
    zox_setv(room, SocketLink, sock);
    zox_setv(room, NetRoomId, (get_unique_time_seed() ^ (uint) zox_rand()) | 1);
    set_ZoxName(world, room, name);
    zox_link(world, room, NetLink, player);
    zox_link(world, player, NetLink, room);
    zox_log("[net] hosting [%s] on port [%i]", name, port);
    return room;
}

// a player's net player for browsing rooms: its own port, its host connection set when it joins one
entity net_browse(ecs* world, entity player) {
    const entity old = zox_get_link(world, player, NetLink);
    if (zox_valid(old) && zox_has(old, NetPlayer)) {
        return old;
    }
    net_sockets_begin();
    const entity net_player = spawn_net_player(world, 0, ((byte4) { 0, 0, 0, 0 }), 0);
    zox_link(world, net_player, NetLink, player);
    zox_link(world, player, NetLink, net_player);
    return net_player;
}

// stops browsing: its net player deleted, unless it's in a room
void net_browse_end(ecs* world, entity player) {
    const entity net_player = zox_get_link(world, player, NetLink);
    if (zox_valid(net_player) && zox_has(net_player, NetPlayer) && !zox_has(net_player, NetJoined)) {
        zox_delete(net_player);
    }
}

// joins a room a net player found, reliably: its host connection set to it, its seed sent (others make what stands
//  for it from it, a character in a game); 0 if it's joining one already
byte net_join_room(ecs* world, entity net_player, NetRoomInfo room, lint seed) {
    const entity host = net_host_connection(world, net_player);
    if (!zox_valid(host) || zox_getv(host, TargetNetPort)) {
        return 0;
    }
    zox_setv(host, TargetNetAddress, room.ip);
    zox_setv(host, TargetNetPort, room.port);
    zox_setv(host, NetLastSeen, zox_net_clock());  // when it asked: no welcome soon, it browses again
    set_ZoxName(world, net_player, room.name);
    return net_send_join(world, net_player, room.ip, room.port, seed);
}

// a player leaves its room: a host closes it, a client says it's leaving; its room or net player is deleted
void net_leave(ecs* world, entity player) {
    const entity link = zox_get_link(world, player, NetLink);
    if (zox_valid(link)) {
        const int sock = zox_getv(link, SocketLink);
        if (zox_has(link, NetRoom)) {
            entity peers[zox_net_peers_max];
            const uint count = net_peers(world, link, peers, zox_net_peers_max);
            for (uint i = 0; i < count; i++) {
                net_send_goodbye(sock, zox_packet_room_closed, zox_getv(peers[i], TargetNetAddress),
                    zox_getv(peers[i], TargetNetPort));
            }
            zox_log("[net] closed the room");
        } else if (zox_has(link, NetJoined)) {
            const entity host = net_host_connection(world, link);
            if (zox_valid(host)) {
                net_send_goodbye(sock, zox_packet_leave, zox_getv(host, TargetNetAddress), zox_getv(host, TargetNetPort));
            }
        }
        zox_delete(link);
    }
    if (zox_has(player, NetHosting)) {
        zox_remove(player, NetHosting);
    }
}

// the players in a player's room, itself and its peers, 0 if it's in none
uint net_room_players(ecs* world, entity player) {
    const entity link = zox_valid(player) ? zox_get_link(world, player, NetLink) : 0;
    if (!zox_valid(link) || !(zox_has(link, NetRoom) || zox_has(link, NetJoined))) {
        return 0;
    }
    entity peers[zox_net_peers_max];
    return net_peers(world, link, peers, zox_net_peers_max) + 1;
}
