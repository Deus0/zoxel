// a module's own packet type: registered as it's imported (so its id is its order, the same in every process of a
//  build), sent and read by the module (it reads a room's or net player's PacketQueue for it)
//  - reliable: acked and resent (a sequence number after its type, packet_writer_reliable)
byte zox_net_register_packet(const char* name, byte reliable) {
    if (zox_net_packets_count >= 256) {
        zox_loge("[net] too many packet types, [%s] not registered", name);
        return 0;
    }
    const byte type = (byte) zox_net_packets_count++;
    zox_net_packet_names[type] = name;
    zox_net_packet_reliables[type] = reliable;
    return type;
}

// the packet types as a number: two builds with other types (or in another order) don't join
uint zox_net_protocol_hash() {
    uint hash = 2166136261u ^ zox_net_version;
    for (int type = zox_packet_registered; type < zox_net_packets_count; type++) {
        for (const char* c = zox_net_packet_names[type]; *c; c++) {
            hash = (hash ^ (byte) *c) * 16777619u;
        }
        hash = (hash ^ zox_net_packet_reliables[type]) * 16777619u;
    }
    return hash;
}
