#define zox_packet_queue_trigger 0
#define zox_packet_queue_process 1
#define zox_packet_queue_end 2

// a received packet, queued on its socket's entity: systems read it while it's processed (a frame), then it's removed
typedef struct {
    byte state;
    byte type;
    byte4 ip;
    uint port;
    byte size;
    byte data[zox_packet_max];  // the whole packet, its type first
} PacketUpdate;

zoxc_queue(PacketQueue, PacketUpdate, 1);
zoxc_queue_remove_at(PacketQueue, PacketUpdate);

// a reliable packet sent and not acked yet: resent until it is, or given up on
typedef struct {
    ushort seq;
    byte4 ip;
    ushort port;
    byte size;
    byte tries;
    double next;    // when to send it again (zox_current_time)
    byte data[zox_packet_max];
} ReliablePacket;

zoxc_queue(ReliableQueue, ReliablePacket, 1);
zoxc_queue_remove_at(ReliableQueue, ReliablePacket);

// the last reliable packets received, by sender and sequence: a resent one (its ack was lost) is dropped
#define zox_net_received_max 64
typedef struct {
    byte4 ip[zox_net_received_max];
    ushort port[zox_net_received_max];
    ushort seq[zox_net_received_max];
    byte count;
    byte next;
} NetReceivedRing;
zoxc(NetReceived, NetReceivedRing);
