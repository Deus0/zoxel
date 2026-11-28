#include "packet_send.c"
#include "packet_recieve.c"
#include "socket.c"
#include "queue.c"
#include "connect.c"
#include "room.c"
#include "client.c"

void zoxd_systems_networking(ecs* world) {
    zox_system(
        socket_system,
        zoxp_update,
        [in] networking.NetPort,
        [out] networking.SocketLink
    );
    zox_system(
        packet_recieve_system,
        zoxp_update,
        [in] networking.SocketLink,
        [out] networking.PacketQueue,
        [out] networking.ReliableQueue,
        [out] networking.NetReceived,
        [none] networking.PacketReciever,
    );
    zox_system(
        reliable_resend_system,
        zoxp_update,
        [in] networking.SocketLink,
        [out] networking.ReliableQueue
    );
    zox_system(
        packet_queue_system,
        zoxp_update,
        [out] PacketQueue,
    );
    zox_system_1(
        net_connect_system,
        zoxp_spawn, // zoxp_update,
        [in] networking.SocketLink,
        [in] networking.PacketQueue,
        [none] networking.PacketReciever,
    );
    // main thread: they spawn peers (joins, peers heard of)
    zox_system_1(
        net_room_system,
        zoxp_spawn,
        [in] networking.SocketLink,
        [in] networking.PacketQueue,
        [in] networking.NetRoomId,
        [out] networking.ReliableQueue,
        [out] networking.NetSequence,
        [out] networking.NetTick,
        [out] networking.NetSendTime,
        [none] networking.NetRoom
    );
    zox_system_1(
        net_client_system,
        zoxp_spawn,
        [in] networking.SocketLink,
        [in] networking.PacketQueue,
        [out] networking.NetPeerId,
        [out] networking.NetTick,
        [out] networking.NetSendTime,
        [out] networking.NetRoomsFound,
        [none] networking.NetPlayer
    );
    // Testing
    zox_system(
        fake_packet_send_system,
        zoxp_update,
        [in] networking.TargetNetAddress,
        [in] networking.TargetNetPort,
        [none] networking.PacketSender
    );
}