// tst: network_reliable_resend, a reliable packet sent to nobody is sent again till a room is there to ack it
//  - a net room on port 0 opened then deleted: its port, free; a net player sends it a reliable packet (peer left)
//  - nobody acks it, so it's resent (its tries rise); a second room opens on the port, receives it, acks it, and the
//    player's ReliableQueue empties
//  - run: bash bsh/tst.sh network_reliable_resend
static byte zox_tst_net_resend_stage = 0;
static entity zox_tst_net_resend_room = 0;
static entity zox_tst_net_resend_player = 0;
static ushort zox_tst_net_resend_port = 0;
static byte zox_tst_net_resend_tries = 0;
static byte zox_tst_net_resend_seen = 0;

byte zox_tst_network_reliable_resend_ready(ecs* world) {
    if (zox_tst_net_resend_stage < 3) {
        if (!zox_tst_network_spawn_ready(world, &zox_tst_net_resend_stage, &zox_tst_net_resend_room, &zox_tst_net_resend_player, 1)) {
            return 0;
        }
        // its port freed: the packet goes to nobody
        zox_tst_net_resend_port = zox_tst_network_port(world, zox_tst_net_resend_room);
        zox_delete(zox_tst_net_resend_room);
        zox_tst_net_resend_room = 0;
        PacketWriter w = packet_writer_reliable(zox_packet_peer_left);
        packet_write_byte(&w, 7);
        if (!net_send_reliable_from(world, zox_tst_net_resend_player, zox_tst_network_loopback, zox_tst_net_resend_port, &w)) {
            return 1;
        }
        zox_tst_net_resend_stage = 3;
    }
    const ReliableQueue* queue = zox_get(zox_tst_net_resend_player, ReliableQueue);
    if (zox_tst_net_resend_stage == 3) {
        zox_tst_waiting = "the unacked packet to be resent";
        if (!queue->count) {
            return 1;   // acked by nobody: fails in the check
        }
        zox_tst_net_resend_tries = queue->ptr[0].tries;
        if (zox_tst_net_resend_tries < 3) {
            return 0;
        }
        zox_tst_net_resend_room = spawn_net_room(world, zox_tst_net_resend_port);
        zox_tst_net_resend_stage = 4;
        return 0;
    }
    if (zox_valid(zox_tst_net_resend_room) && zox_has(zox_tst_net_resend_room, PacketQueue)) {
        const PacketQueue* received = zox_get(zox_tst_net_resend_room, PacketQueue);
        for (size_t i = 0; i < received->count; i++) {
            zox_tst_net_resend_seen |= received->ptr[i].type == zox_packet_peer_left;
        }
    }
    zox_tst_waiting = "the second room to ack the resent packet";
    return queue->count == 0;
}

void zox_tst_network_reliable_resend_check(ecs* world) {
    zox_tst_check(zox_tst_net_resend_tries >= 3, "the packet was sent [%i] times before the room opened, expected 3+",
        (int) zox_tst_net_resend_tries);
    zox_tst_check(zox_valid(zox_tst_net_resend_room), "the second room didn't open");
    zox_tst_check(zox_tst_net_resend_seen, "the second room never queued the packet it acked");
    zox_tst_check(zox_get(zox_tst_net_resend_player, ReliableQueue)->count == 0, "the packet is still waiting for an ack");
}
