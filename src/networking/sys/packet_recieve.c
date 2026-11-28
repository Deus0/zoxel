// NOTE: Peeks at the next packet's type without reading it, 0 if there's none
static inline byte peek_at_packet(
    int socket,
    struct sockaddr_in *recv_addr,
    byte dbg_log)
{
    (void) dbg_log;
    socklen_t recv_addr_len = sizeof(*recv_addr);
    byte recv_buffer[peek_packet_size];
    int recv_size = recvfrom(
        socket,
        (char *) recv_buffer,
        peek_packet_size,
        MSG_PEEK,
        (struct sockaddr*) recv_addr,
        &recv_addr_len);
    if (recv_size <= 0) {
        if (recv_size < 0) {
            check_socket_error("peek_at_packet");
        }
        return 0;
    }
    return recv_buffer[0];
}

// a datagram bigger than this is read short and dropped: no zox packet is
#define zox_net_read_max 512

// reads every datagram waiting on a socket, whole, one at a time:
//  - unknown types and packets too short for their type's header are dropped
//  - acks clear the reliable packet they answer (ReliableQueue)
//  - reliable packets are acked, and dropped if they came before (NetReceived)
//  - messages are logged, the rest queued (PacketQueue) for the systems that handle them
void packet_recieve_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    const uint zox_max_packet_reads = 256;
    byte buffer[zox_net_read_max];
    zox_sys_begin();
    zox_sys_in(SocketLink);
    zox_sys_out(PacketQueue);
    zox_sys_out(ReliableQueue);
    zox_sys_out(NetReceived);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(SocketLink, socket);
        zox_sys_o(PacketQueue, queue);
        zox_sys_o(ReliableQueue, reliables);
        zox_sys_o(NetReceived, received);
        if (socket->value < 0) {
            continue;
        }
        for (uint j = 0; j < zox_max_packet_reads; j++) {
            struct sockaddr_in from;
            socklen_t from_length = sizeof(from);
            const int size = recvfrom(socket->value, (char*) buffer, zox_net_read_max, 0,
                (struct sockaddr*) &from, &from_length);
            if (size < 0) {
                const int error = check_socket_error("packet_recieve_system");
#ifdef zox_windows
                if (error == WSAEMSGSIZE || error == WSAECONNRESET) {
                    continue;   // too big (dropped), or a closed port's echo: the next one's fine
                }
#endif
                (void) error;
                break;      // none left
            }
            if (size == 0 || size > zox_packet_max) {
                continue;
            }
            const byte type = buffer[0];
            if (!zox_packet_is_known(type)) {
                if (dbg_log) zox_log("[net] dropped an unknown packet [%i]", type);
                continue;
            }
            ushort port;
            const byte4 ip = sockaddr_to_byte4(from, &port);
            if (dbg_log) {
                zox_log("[net] received [%s] from [%i.%i.%i.%i:%u]", zox_get_packet_name(type), ip.x, ip.y, ip.z,
                    ip.w, (uint) port);
            }
            if (type == zox_packet_ack) {
                PacketReader r = packet_reader(buffer, size);
                packet_read_byte(&r);
                const ushort seq = packet_read_ushort(&r);
                if (!r.ok) {
                    continue;
                }
                for (int k = (int) reliables->count - 1; k >= 0; k--) {
                    const ReliablePacket* sent = &reliables->ptr[k];
                    if (sent->seq == seq && sent->port == port && byte4_equals(sent->ip, ip)) {
                        remove_at_ReliableQueue(reliables, k);
                    }
                }
                continue;
            }
            if (zox_packet_is_reliable(type)) {
                if (size < 3) {
                    continue;
                }
                const ushort seq = (ushort) (buffer[1] | (buffer[2] << 8));
                PacketWriter ack = packet_writer(zox_packet_ack);
                packet_write_ushort(&ack, seq);
                net_send_packet(socket->value, ip, port, &ack);     // acked again if it came before: the ack was lost
                if (net_received_before(&received->value, ip, port, seq)) {
                    continue;
                }
            }
            if (type == zox_packet_msg) {
                PacketReader r = packet_reader(buffer, size);
                packet_read_byte(&r);
                packet_read_ushort(&r);
                char text[zox_packet_max];
                packet_read_text(&r, text, sizeof(text));
                if (dbg_log && r.ok) {
                    zox_log("[net] message [%s]", text);
                }
                continue;
            }
            PacketUpdate update = { .type = type, .ip = ip, .port = port, .size = (byte) size };
            memcpy(update.data, buffer, size);
            a_PacketQueue(queue, update);
        }
    }
    zox_sys_on_end();
} zoxd_system(packet_recieve_system);

// sends reliable packets again till they're acked, gives up on them after zox_net_resend_tries
void reliable_resend_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_begin();
    zox_sys_in(SocketLink);
    zox_sys_out(ReliableQueue);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(SocketLink, socket);
        zox_sys_o(ReliableQueue, queue);
        if (socket->value < 0) {
            continue;
        }
        for (int j = (int) queue->count - 1; j >= 0; j--) {
            ReliablePacket* packet = &queue->ptr[j];
            if (zox_current_time < packet->next) {
                continue;
            }
            if (packet->tries >= zox_net_resend_tries) {
                zox_logw("[net] gave up on [%s] to [%i.%i.%i.%i:%u], never acked", zox_get_packet_name(packet->data[0]),
                    packet->ip.x, packet->ip.y, packet->ip.z, packet->ip.w, (uint) packet->port);
                remove_at_ReliableQueue(queue, j);
                continue;
            }
            packet->tries++;
            packet->next = zox_current_time + zox_net_resend_seconds;
            net_send_to(socket->value, packet->ip, packet->port, packet->data, packet->size);
        }
    }
    zox_sys_on_end();
} zoxd_system(reliable_resend_system);
