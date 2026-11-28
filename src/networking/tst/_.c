#include "helpers.c"
#include "ip_endpoints.c"
#include "udp_loopback.c"
#include "udp_queue_drain.c"
#include "room_reconnect.c"
#include "room_rebind.c"
#include "reliable_resend.c"
#include "packet_filter.c"
#include "peers_helpers.c"
#include "discover.c"
#include "join.c"
#include "relay.c"
#include "leave.c"

void zox_tsts_networking() {
    zox_tst_add("network_ip_endpoints", zox_tst_network_ip_endpoints_ready,
        zox_tst_network_ip_endpoints_check, 10);
    zox_tst_add("network_udp_loopback", zox_tst_network_udp_loopback_ready,
        zox_tst_network_udp_loopback_check, 10);
    zox_tst_add("network_udp_queue_drain", zox_tst_network_udp_queue_drain_ready,
        zox_tst_network_udp_queue_drain_check, 10);
    zox_tst_add("network_room_reconnect", zox_tst_network_room_reconnect_ready,
        zox_tst_network_room_reconnect_check, 10);
    zox_tst_add("network_room_rebind", zox_tst_network_room_rebind_ready,
        zox_tst_network_room_rebind_check, 10);
    zox_tst_add("network_reliable_resend", zox_tst_network_reliable_resend_ready,
        zox_tst_network_reliable_resend_check, 10);
    zox_tst_add("network_packet_filter", zox_tst_network_packet_filter_ready,
        zox_tst_network_packet_filter_check, 10);
    zox_tst_add("network_discover", zox_tst_network_discover_ready, zox_tst_network_discover_check, 10);
    zox_tst_add("network_room_join", zox_tst_network_room_join_ready, zox_tst_network_room_join_check, 10);
    zox_tst_add("network_transform_relay", zox_tst_network_transform_relay_ready, zox_tst_network_transform_relay_check, 10);
    zox_tst_add("network_peer_leave", zox_tst_network_peer_leave_ready, zox_tst_network_peer_leave_check, 10);
    zox_tst_set_setup("network_discover", NULL, 1);
    zox_tst_set_setup("network_room_join", NULL, 1);
    zox_tst_set_setup("network_transform_relay", NULL, 1);
    zox_tst_set_setup("network_peer_leave", NULL, 1);
    zox_tst_set_setup("network_reliable_resend", NULL, 1);
    zox_tst_set_setup("network_packet_filter", NULL, 1);
    zox_tst_set_setup("network_ip_endpoints", NULL, 1);
    zox_tst_set_setup("network_udp_loopback", NULL, 1);
    zox_tst_set_setup("network_udp_queue_drain", NULL, 1);
    zox_tst_set_setup("network_room_reconnect", NULL, 1);
    zox_tst_set_setup("network_room_rebind", NULL, 1);
}
