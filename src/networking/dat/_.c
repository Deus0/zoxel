// a packet's first byte is its type
//  - reliable ones (zox_packet_is_reliable) carry a sequence number next (2 bytes): the receiver acks it, and
//      the sender resends it until it's acked (ReliableQueue), the receiver drops repeats (NetReceived)
//  - the rest are sent once: a lost transform is replaced by the next one, discovery asks again
#define zox_packet_connect         1    // [type]
#define zox_packet_connect_confirm 2    // [type]
#define zox_packet_reconnect       3    // [type]
#define zox_packet_msg             4    // reliable [type][seq][length][text]: a chat message
#define zox_packet_msg_confirm     5    // [type]
#define zox_packet_ack             6    // [type][seq]: a reliable packet arrived
#define zox_packet_discover        7    // [type][version]: who's hosting? (broadcast)
#define zox_packet_room            8    // [type][version][room id 4][players][name length][name]: a host's reply
#define zox_packet_join            9    // reliable [type][seq][character seed 8]
#define zox_packet_welcome         10   // reliable [type][seq][your peer id][protocol hash 4]: the packet types match
#define zox_packet_peer            11   // reliable [type][seq][peer id][character seed 8][position 12][rotation 16]
#define zox_packet_peer_left       12   // reliable [type][seq][peer id]
#define zox_packet_leave           13   // [type]: a client leaving, sent a few times (its socket closes after)
#define zox_packet_transform       14   // [type][peer id][tick 4][position 12][rotation 16]
#define zox_packet_room_closed     15   // [type]: the host left, sent a few times
#define zox_packet_ping            16   // [type]: a host without a character to stream says it's still there
#define zox_packet_end             17
// types other modules register (zox_net_register_packet), from here: their ids are their order, the same each build
#define zox_packet_registered      32

#define zox_packet_max 64           // the largest packet queued (a room's name is cut to fit)
#define zox_net_version 1           // discover and room packets carry it, other versions are ignored
#define zox_net_room_name_max 32
#define zox_net_host_peer 0         // the host's peer id, clients are 1 and up

const char* packet_type_names[] = {
    "None",
    "Connect",
    "Connect Confirm",
    "Reconnect",
    "Message",
    "Message Confirm",
    "Ack",
    "Discover",
    "Room",
    "Join",
    "Welcome",
    "Peer",
    "Peer Left",
    "Leave",
    "Transform",
    "Room Closed",
    "Ping",
};

// the registered types: names (logs, the protocol hash), and whether each is reliable
const char* zox_net_packet_names[256];
byte zox_net_packet_reliables[256];
int zox_net_packets_count = zox_packet_registered;

static inline byte zox_packet_is_known(byte type) {
    return (type > 0 && type < zox_packet_end) || (type >= zox_packet_registered && type < zox_net_packets_count);
}

static inline const char* zox_get_packet_name(byte type) {
    if (type > 0 && type < zox_packet_end) {
        return packet_type_names[type];
    }
    if (type >= zox_packet_registered && type < zox_net_packets_count) {
        return zox_net_packet_names[type];
    }
    return "Unknown";
}

static inline byte zox_packet_is_reliable(byte type) {
    if (type >= zox_packet_registered) {
        return type < zox_net_packets_count && zox_net_packet_reliables[type];
    }
    return type == zox_packet_msg || type == zox_packet_join || type == zox_packet_welcome || type == zox_packet_peer ||
        type == zox_packet_peer_left;
}

// a packet being written: its bytes and how many
typedef struct {
    byte data[zox_packet_max];
    byte size;
    byte ok;    // 0 once a write didn't fit
} PacketWriter;

// a packet being read: past its end, ok is 0 and reads give 0 (an incomplete packet is dropped by its reader)
typedef struct {
    const byte* data;
    int size;
    int at;
    byte ok;
} PacketReader;
