// a client's net player: browsing it asks who's hosting and lists them (NetRoomsFound), joined it hears of its room's
//  peers and their transforms through the host, and sends its own (NetTransformLink)
//  - main thread: it spawns a peer for each player it hears of
void net_client_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(SocketLink);
    zox_sys_in(PacketQueue);
    zox_sys_out(NetPeerId);
    zox_sys_out(NetTick);
    zox_sys_out(NetSendTime);
    zox_sys_out(NetRoomsFound);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(SocketLink, socket);
        zox_sys_i(PacketQueue, queue);
        zox_sys_o(NetPeerId, own_id);
        zox_sys_o(NetTick, tick);
        zox_sys_o(NetSendTime, send_time);
        zox_sys_o(NetRoomsFound, found);
        if (socket->value < 0) {
            continue;
        }
        const int sock = socket->value;
        const entity host = net_host_connection(world, e);
        const byte4 host_ip = zox_valid(host) ? zox_getv(host, TargetNetAddress) : ((byte4) { 0, 0, 0, 0 });
        const int host_port = zox_valid(host) ? zox_getv(host, TargetNetPort) : 0;
        byte joined = zox_has(e, NetJoined);
        entity peers[zox_net_peers_max];
        const uint count = net_peers(world, e, peers, zox_net_peers_max);
        // spawned this frame (not children till the merge): peers by id
        byte new_peers[zox_net_peers_max];
        uint new_peers_count = 0;
        for (size_t j = 0; j < queue->count; j++) {
            const PacketUpdate* update = &queue->ptr[j];
            if (update->state != zox_packet_queue_process) {
                continue;
            }
            const byte from_host = zox_valid(host) && host_port && update->port == (uint) host_port &&
                byte4_equals(update->ip, host_ip);
            if (from_host && joined) {
                zox_setv(host, NetLastSeen, zox_net_clock());
            }
            PacketReader r = packet_reader(update->data, update->size);
            packet_read_byte(&r);
            if (update->type == zox_packet_room) {
                const byte version = packet_read_byte(&r);
                const uint id = packet_read_uint(&r);
                const byte players = packet_read_byte(&r);
                char name[zox_net_room_name_max + 1];
                packet_read_text(&r, name, sizeof(name));
                if (joined || !r.ok || version != zox_net_version || !id) {
                    continue;
                }
                // a host heard on two addresses (the lan and loopback) is one room: the first address kept
                NetRoomInfo* room = NULL;
                for (int k = 0; k < found->length && !room; k++) {
                    if (found->value[k].id == id) {
                        room = &found->value[k];
                    }
                }
                if (!room) {
                    NetRoomInfo info = { .ip = update->ip, .port = (int) update->port, .id = id };
                    add_to_NetRoomsFound(found, info);
                    room = &found->value[found->length - 1];
                }
                room->seen = zox_net_clock();
                room->players = players;
                snprintf(room->name, sizeof(room->name), "%s", name[0] ? name : "Room");
            } else if (update->type == zox_packet_welcome) {
                packet_read_ushort(&r);
                const byte id = packet_read_byte(&r);
                const uint hash = packet_read_uint(&r);
                if (!from_host || !r.ok || joined) {
                    continue;
                }
                if (hash != zox_net_protocol_hash()) {
                    zox_loge("[net] the host runs another build (its packet types differ), not joining");
                    zox_setv(host, TargetNetPort, 0);
                    continue;
                }
                own_id->value = id;
                zox_add(e, NetJoined);   // modules react (games/net loads the room's realm when it comes)
                zox_setv(host, NetLastSeen, zox_net_clock());
                joined = 1;
                resize_NetRoomsFound(found, 0);   // done browsing
                zox_logv("[net] joined as peer [%i]", id);
            } else if (update->type == zox_packet_peer) {
                packet_read_ushort(&r);
                const byte id = packet_read_byte(&r);
                const lint seed = packet_read_lint(&r);
                const float3 position = packet_read_float3(&r);
                const float4 rotation = packet_read_float4(&r);
                if (!from_host || !joined || !r.ok || id == own_id->value || !packet_float3_valid(position) ||
                    !packet_float4_valid(rotation))
                {
                    continue;
                }
                entity peer = net_peer_by_id(world, peers, count, id);
                byte spawned = 0;
                for (uint k = 0; k < new_peers_count; k++) {
                    spawned |= new_peers[k] == id;
                }
                if (spawned) {
                    continue;
                }
                if (!peer) {
                    peer = spawn_net_peer(world, e, id, seed, host_ip, host_port);
                    if (new_peers_count < zox_net_peers_max) {
                        new_peers[new_peers_count++] = id;
                    }
                }
                zox_setv(peer, Seed, seed);
                zox_setv(peer, NetPosition, position);
                zox_setv(peer, NetRotation, rotation);
                if (dbg_log) {
                    zox_log("[net] heard of peer [%i]", id);
                }
            } else if (update->type == zox_packet_peer_left) {
                packet_read_ushort(&r);
                const byte id = packet_read_byte(&r);
                const entity peer = r.ok && from_host ? net_peer_by_id(world, peers, count, id) : 0;
                if (peer) {
                    zox_delete(peer);
                }
            } else if (update->type == zox_packet_transform) {
                byte id;
                uint peer_tick;
                float3 position;
                float4 rotation;
                if (!from_host || !joined || !net_read_transform(update, &id, &peer_tick, &position, &rotation) ||
                    id == own_id->value)
                {
                    continue;
                }
                const entity peer = net_peer_by_id(world, peers, count, id);
                if (!peer || peer_tick <= zox_getv(peer, NetTick)) {
                    continue;   // not heard of yet (its peer packet comes), or stale
                }
                zox_setv(peer, NetTick, peer_tick);
                zox_setv(peer, NetPosition, position);
                zox_setv(peer, NetRotation, rotation);
            } else if (update->type == zox_packet_room_closed) {
                if (from_host && joined) {
                    zox_log("[net] the host closed the room");
                    for (uint k = 0; k < count; k++) {
                        zox_delete(peers[k]);
                    }
                    zox_setv(host, NetLastSeen, -zox_net_peer_timeout);    // not timed out again
                }
            }
        }
        // asked to join, no welcome came (the reliable join gave up): browsing again
        if (!joined && host_port && zox_has(host, NetLastSeen) &&
            zox_net_clock() - zox_getv(host, NetLastSeen) > zox_net_resend_tries * zox_net_resend_seconds + 1)
        {
            zox_logw("[net] no welcome from [%i.%i.%i.%i:%i]", host_ip.x, host_ip.y, host_ip.z, host_ip.w, host_port);
            zox_setv(host, TargetNetPort, 0);
        }
        if (!joined) {
            // browsing: who's hosting, every second; rooms gone quiet leave the list
            if (zox_current_time - send_time->value >= zox_net_discover_seconds) {
                send_time->value = zox_current_time;
                net_send_discover(sock);
            }
            for (int k = found->length - 1; k >= 0; k--) {
                if (zox_net_clock() - found->value[k].seen > zox_net_room_timeout) {
                    remove_at_NetRoomsFound(found, k);
                }
            }
            continue;
        }
        // the host gone quiet: its peers go (once)
        if (zox_has(host, NetLastSeen)) {
            const double seen = zox_getv(host, NetLastSeen);
            if (seen >= 0 && zox_net_clock() - seen > zox_net_peer_timeout) {
                zox_log("[net] lost the host");
                for (uint k = 0; k < count; k++) {
                    zox_delete(peers[k]);
                }
                zox_setv(host, NetLastSeen, -zox_net_peer_timeout);
            }
        }
        // its transform, what it streams (NetTransformLink, its character in a game), or a ping while it has none
        //  (loading): the host keeps it either way
        const entity streamed = net_transform_of(world, e);
        if (zox_current_time - send_time->value < (streamed ? 1.0 / zox_net_transform_rate : 1.0)) {
            continue;
        }
        send_time->value = zox_current_time;
        if (!streamed) {
            PacketWriter w = packet_writer(zox_packet_ping);
            net_send_packet(sock, host_ip, host_port, &w);
            continue;
        }
        tick->value++;
        PacketWriter w = net_transform_packet(own_id->value, tick->value, zox_getv(streamed, Position3D),
            zox_getv(streamed, Rotation3D));
        net_send_packet(sock, host_ip, host_port, &w);
    }
    zox_sys_on_end();
} zoxd_system(net_client_system);
