// atm using 127.0.0.1 for same machine testing
// later for secure packets, keep sending with udp every x seconds
#define ZOXEL_URL "https://zoxel.duckdns.org"
#define PORT 12345
#define SERVER_PORT 12346
#define BUFFER_SIZE 128 // 1024 // the size of the buffer to use for receiving and sending data
byte zox_is_networking = 0; // NOTE: Disabled until its all working
byte zox_log_network_errors = 0;
byte zox_net_fake_sends = 0; // fake_packet_send_system's random test packets every 3s (--fake-packets), rooms send real ones
#define zox_net_host_ports 8            // hosts bind the first free of zox_net_host_port and the 7 after it, clients ask them all
int zox_net_host_port = SERVER_PORT;   // --net-port: the first host port (paired tests use their own)
#define zox_net_resend_seconds 0.2      // a reliable packet not acked is sent again after this
#define zox_net_resend_tries 25         // and given up on after this many sends (5 seconds)
#define zox_net_transform_rate 10       // transforms sent a second, by each player
#define zox_net_discover_seconds 1.0    // a browsing client asks who's hosting this often
#define zox_net_room_timeout 3.5        // a room not heard from for this long leaves the list
#define zox_net_peer_timeout 15.0       // a peer (or the host) not heard from for this long has left (a client loading
                                        //  can hitch for seconds)
#define zox_net_goodbye_sends 3         // leave and room closed packets are sent this many times, unacked
// Socket Settings
byte sockets_enabled = 0;
#ifdef zox_server
    byte server_mode = 1;
#else
    byte server_mode = 0;
#endif
byte4 server_ip = (byte4) { 194, 195, 251, 84 };  //  "192.0.2.1"
// byte4 local_ip = (byte4) { 127, 0, 0, 1 };
byte4 local_ip = (byte4) { 192, 0, 0, 2 };

#ifndef zox_windows
    #define peek_packet_size 1
    #define socket_error_code -1
    const unsigned long non_blocking = O_NONBLOCK;
    const unsigned long f_getfl = F_GETFL;
    const unsigned long f_setfl = F_SETFL;
#else
    #define peek_packet_size 1024
    #define socket_error_code SOCKET_ERROR
    const unsigned long non_blocking = 1; // O_NONBLOCK
    const unsigned long f_getfl = 3; // F_GETFL
    const unsigned long f_setfl = 4; // F_SETFL
#endif

// the clock a room's timeouts run on: the game's, but a stalled frame (a load, a breakpoint) moves it at most a quarter
//  second, so everyone it hears isn't timed out at once after it; read on the main thread (rooms' systems, menus)
double zox_net_clock_value = 0;
double zox_net_clock_last = -1;

static inline double zox_net_clock() {
    if (zox_current_time != zox_net_clock_last) {
        const double step = zox_net_clock_last < 0 ? 0 : zox_current_time - zox_net_clock_last;
        zox_net_clock_value += step > 0.25 ? 0.25 : (step < 0 ? 0 : step);
        zox_net_clock_last = zox_current_time;
    }
    return zox_net_clock_value;
}
