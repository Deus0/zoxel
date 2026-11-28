// sends a packet to an address, returns the bytes sent (or socket_error_code)
static inline int net_send_to(int sock, byte4 ip, ushort port, const byte* data, int size) {
    if (sock < 0) {
        return socket_error_code;
    }
    struct sockaddr_in target = byte4_to_ip(ip, port);
    const int sent = sendto(sock, (const char*) data, size, 0, (struct sockaddr*) &target, sizeof(target));
    if (sent == socket_error_code) {
        check_socket_error("net_send_to");
    }
    return sent;
}

static inline int net_send_packet(int sock, byte4 ip, ushort port, const PacketWriter* w) {
    if (!w->ok) {
        zox_logw("[net] packet [%s] too big to send", zox_get_packet_name(w->data[0]));
        return socket_error_code;
    }
    return net_send_to(sock, ip, port, w->data, w->size);
}

// a reliable packet: its sequence number written after its type, sent now and kept until acked (reliable_resend_system)
//  - w was made with packet_writer(type) and a placeholder sequence (packet_writer_reliable)
static inline byte net_send_reliable(int sock, ReliableQueue* queue, NetSequence* sequence, byte4 ip, ushort port,
    PacketWriter* w)
{
    if (!w->ok || w->size < 3) {
        zox_logw("[net] reliable packet [%s] not written", zox_get_packet_name(w->data[0]));
        return 0;
    }
    const ushort seq = sequence->value++;
    if (!sequence->value) {
        sequence->value = 1;    // 0 isn't used, so a zeroed packet never matches
    }
    w->data[1] = seq & 0xff;
    w->data[2] = seq >> 8;
    ReliablePacket packet = { .seq = seq, .ip = ip, .port = port, .size = w->size, .tries = 1,
        .next = zox_current_time + zox_net_resend_seconds };
    memcpy(packet.data, w->data, w->size);
    a_ReliableQueue(queue, packet);
    net_send_to(sock, ip, port, w->data, w->size);
    return 1;
}

// a reliable packet's writer: its type, then room for its sequence number
static inline PacketWriter packet_writer_reliable(byte type) {
    PacketWriter w = packet_writer(type);
    packet_write_ushort(&w, 0);
    return w;
}

// sends a reliable packet from an entity's socket (a room or net player), outside its systems (i.e. a button)
static inline byte net_send_reliable_from(ecs* world, entity e, byte4 ip, ushort port, PacketWriter* w) {
    if (!zox_valid(e) || !zox_has(e, ReliableQueue) || !zox_has(e, NetSequence)) {
        return 0;
    }
    const int sock = zox_getv(e, SocketLink);
    if (sock < 0) {
        return 0;
    }
    zox_muter(e, ReliableQueue, queue);
    zox_muter(e, NetSequence, sequence);
    return net_send_reliable(sock, queue, sequence, ip, port, w);
}

// whether a reliable packet from this sender was had already, records it if not
static inline byte net_received_before(NetReceivedRing* ring, byte4 ip, ushort port, ushort seq) {
    for (byte i = 0; i < ring->count; i++) {
        if (ring->seq[i] == seq && ring->port[i] == port && byte4_equals(ring->ip[i], ip)) {
            return 1;
        }
    }
    ring->ip[ring->next] = ip;
    ring->port[ring->next] = port;
    ring->seq[ring->next] = seq;
    ring->next = (ring->next + 1) % zox_net_received_max;
    if (ring->count < zox_net_received_max) {
        ring->count++;
    }
    return 0;
}

// asks who's hosting: on the lan (broadcast) and this machine, each host port (several can host on one machine)
static inline void net_send_discover(int sock) {
    PacketWriter w = packet_writer(zox_packet_discover);
    packet_write_byte(&w, zox_net_version);
    const byte4 targets[2] = { { 255, 255, 255, 255 }, { 127, 0, 0, 1 } };
    for (byte t = 0; t < 2; t++) {
        for (int port = zox_net_host_port; port < zox_net_host_port + zox_net_host_ports; port++) {
            net_send_packet(sock, targets[t], port, &w);
        }
    }
}

// asks to join a room, reliably: it answers with a welcome (zox_packet_welcome)
static inline byte net_send_join(ecs* world, entity net_player, byte4 ip, ushort port, lint character_seed) {
    PacketWriter w = packet_writer_reliable(zox_packet_join);
    packet_write_lint(&w, character_seed);
    return net_send_reliable_from(world, net_player, ip, port, &w);
}
