// tst: network_packet_filter, a room queues each reliable packet once, and no broken or unknown ones
//  - in one frame a net player sends a room: a reliable packet twice (its ack lost, resent), an unknown type, a
//    reliable packet too short for its sequence, then a connect
//  - the connect makes the room a connection (net_connect_system): everything before it was read by then
//  - the room's queue held the reliable packet once, never the unknown or broken ones
//  - run: bash bsh/tst.sh network_packet_filter
static byte zox_tst_net_filter_stage = 0;
static entity zox_tst_net_filter_room = 0;
static entity zox_tst_net_filter_player = 0;
static byte zox_tst_net_filter_sent = 0;
static int zox_tst_net_filter_most = 0;     // the most copies of the reliable packet queued at once
static int zox_tst_net_filter_bad = 0;      // unknown or broken packets queued

byte zox_tst_network_packet_filter_ready(ecs* world) {
    if (zox_tst_net_filter_stage < 3) {
        if (!zox_tst_network_spawn_ready(world, &zox_tst_net_filter_stage, &zox_tst_net_filter_room, &zox_tst_net_filter_player, 1)) {
            return 0;
        }
        const byte reliable[] = { zox_packet_peer_left, 7, 0, 3 };     // sequence 7, peer 3
        const byte unknown[] = { 200, 1, 2, 3 };
        const byte broken[] = { zox_packet_peer_left, 7 };          // half a sequence
        zox_tst_net_filter_sent =
            zox_tst_network_player_send(world, zox_tst_net_filter_player, reliable, (int) sizeof(reliable)) &&
            zox_tst_network_player_send(world, zox_tst_net_filter_player, reliable, (int) sizeof(reliable)) &&
            zox_tst_network_player_send(world, zox_tst_net_filter_player, unknown, (int) sizeof(unknown)) &&
            zox_tst_network_player_send(world, zox_tst_net_filter_player, broken, (int) sizeof(broken)) &&
            zox_tst_network_send_connect(world, zox_tst_net_filter_player);
        zox_tst_net_filter_stage = 3;
        if (!zox_tst_net_filter_sent) {
            return 1;
        }
    }
    const PacketQueue* queue = zox_get(zox_tst_net_filter_room, PacketQueue);
    int copies = 0;
    for (size_t i = 0; i < queue->count; i++) {
        const PacketUpdate* update = &queue->ptr[i];
        if (update->type == zox_packet_peer_left) {
            if (update->size == 4) {
                copies++;
            } else {
                zox_tst_net_filter_bad++;
            }
        } else if (update->type != zox_packet_connect) {
            zox_tst_net_filter_bad++;
        }
    }
    if (copies > zox_tst_net_filter_most) {
        zox_tst_net_filter_most = copies;
    }
    zox_tst_waiting = "the room's connection, made from the packet sent last";
    entity connections[4];
    return zox_get_children_by_id(world, zox_tst_net_filter_room, connections, 4, zox_id(NetConnection)) > 0;
}

void zox_tst_network_packet_filter_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_net_filter_sent, "the packets weren't sent");
    zox_tst_check(zox_tst_net_filter_most == 1, "the reliable packet was queued [%i] times at once, expected once",
        zox_tst_net_filter_most);
    zox_tst_check(zox_tst_net_filter_bad == 0, "[%i] unknown or broken packets were queued", zox_tst_net_filter_bad);
}
