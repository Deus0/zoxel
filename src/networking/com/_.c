zox_tag(Packet);
zox_tag(NetConnection);
zox_tag(NetRoom);
zox_tag(NetPlayer);
zox_tag(PacketReciever);
zox_tag(PacketSender);
zox_tag(NetPeer);           // another player in a room: on the host a client's connection, on a client one it heard of
zox_tag(NetJoined);         // a client's net player, welcomed into a room
zox_tag(NetLink);           // a player and its room (hosting) or net player (browsing, joined), linked both ways
zox_tag(NetTransformLink);  // a room or net player -> what it streams (its player's character, in a game)
zox_tag(NetHosting);        // a player hosting: its room opens once its game plays (games/net)
zoxc_byte4(NetAddress);
zoxc_byte4(TargetNetAddress);
zoxc_int(NetPort);
zoxc_int(TargetNetPort);
zoxc_int(SocketLink);
zoxc_ushort(NetSequence);   // the next reliable packet's sequence number
zoxc_byte(NetPeerId);       // a peer's id in its room (zox_net_host_peer the host), a client's own once welcomed
zoxc_uint(NetRoomId);       // a room's random id, so a host heard on two addresses is listed once
zoxc_uint(NetTick);         // the newest transform's tick: received (older ones are stale), or sent
zoxc_double(NetLastSeen);   // when a peer, room or host was last heard (zox_net_clock)
zoxc_double(NetSendTime);   // when it last sent its transform, or a discover
zoxc_float3(NetPosition);   // a peer's streamed position, its body follows it
zoxc_float4(NetRotation);   // and rotation
zoxc_arrayd(PacketData, byte);
#include "socket_link.c"
#include "packet_queue.c"

// a room a client heard of (zox_packet_room): where it is, its id, how many play in it, when it was last heard
typedef struct {
    byte4 ip;
    int port;
    uint id;
    byte players;
    double seen;
    char name[zox_net_room_name_max + 1];
} NetRoomInfo;
zoxc_arrayd(NetRoomsFound, NetRoomInfo);    // a browsing net player's, till each goes quiet

void zoxd_components_networking(ecs* world) {
    zoxd_tag(Packet);
    zoxd_tag(NetConnection);
    zoxd_tag(NetRoom);
    zoxd_tag(NetPlayer);
    zoxd_tag(PacketReciever);
    zoxd_tag(PacketSender);
    zoxd_tag(NetPeer);
    zoxd_arrayd(NetRoomsFound);
    zoxd_tag(NetJoined);
    zoxd_nf_link(NetLink);
    zoxd_nf_link(NetTransformLink);
    zoxd_tag(NetHosting);
    zoxd(NetAddress);
    zoxd(TargetNetAddress);
    zoxd_int(NetPort);
    zoxd_int(TargetNetPort);
    zoxd_ushort(NetSequence);
    zoxd_byte(NetPeerId);
    zoxd_uint(NetRoomId);
    zoxd_uint(NetTick);
    zoxd_double(NetLastSeen);
    zoxd_double(NetSendTime);
    zoxd_float3(NetPosition);
    zoxd_float4(NetRotation);
    zoxd(NetReceived);
    zoxd_arrayd(PacketData);
    zoxd_dest(SocketLink);
    zoxd_queue(PacketQueue);
    zoxd_queue(ReliableQueue);
}
