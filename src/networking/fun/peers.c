#define zox_net_peers_max 32

// a room's or net player's peers, its NetPeer children
static inline uint net_peers(ecs* world, entity parent, entity* peers, uint max) {
    return zox_get_children_by_id(world, parent, peers, max, zox_id(NetPeer));
}

static inline byte net_endpoint_is(ecs* world, entity e, byte4 ip, int port) {
    return zox_valid(e) && zox_getv(e, TargetNetPort) == port && byte4_equals(zox_getv(e, TargetNetAddress), ip);
}

// a peer of the list by where it sends from, 0 if none
static inline entity net_peer_at(ecs* world, const entity* peers, uint count, byte4 ip, int port) {
    for (uint i = 0; i < count; i++) {
        if (net_endpoint_is(world, peers[i], ip, port)) {
            return peers[i];
        }
    }
    return 0;
}

// a peer of the list by its id, 0 if none
static inline entity net_peer_by_id(ecs* world, const entity* peers, uint count, byte id) {
    for (uint i = 0; i < count; i++) {
        if (zox_valid(peers[i]) && zox_getv(peers[i], NetPeerId) == id) {
            return peers[i];
        }
    }
    return 0;
}

// a client's connection to its host: the net player's connection that isn't a peer (spawn_net_player made it)
static inline entity net_host_connection(ecs* world, entity net_player) {
    entity found = 0;
    iter it = zox_children(world, net_player);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (!found && zox_has(e, NetConnection) && !zox_has(e, NetPeer)) {
                found = e;
            }
        }
    }
    return found;
}

// a peer joined, or is already there: its id, seed and transform
static inline PacketWriter net_peer_packet(byte id, lint seed, float3 position, float4 rotation) {
    PacketWriter w = packet_writer_reliable(zox_packet_peer);
    packet_write_byte(&w, id);
    packet_write_lint(&w, seed);
    packet_write_float3(&w, position);
    packet_write_float4(&w, rotation);
    return w;
}

static inline PacketWriter net_transform_packet(byte id, uint tick, float3 position, float4 rotation) {
    PacketWriter w = packet_writer(zox_packet_transform);
    packet_write_byte(&w, id);
    packet_write_uint(&w, tick);
    packet_write_float3(&w, position);
    packet_write_float4(&w, rotation);
    return w;
}

// a transform packet read: 0 if it's incomplete or its numbers aren't (nan, huge)
static inline byte net_read_transform(const PacketUpdate* update, byte* id, uint* tick, float3* position,
    float4* rotation)
{
    PacketReader r = packet_reader(update->data, update->size);
    packet_read_byte(&r);
    *id = packet_read_byte(&r);
    *tick = packet_read_uint(&r);
    *position = packet_read_float3(&r);
    *rotation = packet_read_float4(&r);
    return r.ok && packet_float3_valid(*position) && packet_float4_valid(*rotation);
}

// what a room or net player streams (NetTransformLink: a player's character, in a game), 0 if nothing yet
static inline entity net_transform_of(ecs* world, entity e) {
    const entity linked = zox_get_link(world, e, NetTransformLink);
    return zox_valid(linked) && zox_has(linked, Position3D) && zox_has(linked, Rotation3D) ? linked : 0;
}

// sent a few times, not acked: the sender's socket closes right after
static inline void net_send_goodbye(int sock, byte type, byte4 ip, int port) {
    PacketWriter w = packet_writer(type);
    for (byte i = 0; i < zox_net_goodbye_sends; i++) {
        net_send_packet(sock, ip, port, &w);
    }
}
