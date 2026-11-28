#ifndef zox_windows
    int set_non_blocking(int sock) {
        int flags = fcntl(sock, f_getfl, 0);
        if (flags < 0) {
            perror("    open_socket: fcntl ");
            return 1;
        }
        if (fcntl(sock, f_setfl, flags | non_blocking) < 0) {
            perror("    open_socket: fcntl ");
            return 1;
        }
        return 0;
    }
#else

    int set_non_blocking(int sock) {
        // Set the socket to non-blocking mode
        u_long non_blocking = 1;
        if (ioctlsocket(sock, FIONBIO, &non_blocking) != 0) {
            perror(" ! open_socket: ioctlsocket");
            // closesocket(sock);
            return -1;
        }
        return 0;
    }
#endif

// windows reports a datagram sent to a closed port on the next recvfrom (WSAECONNRESET), stopping that frame's reads:
//  turned off, a udp socket only reads datagrams
static inline void socket_ignore_resets(int sock) {
#ifdef zox_windows
    #ifndef SIO_UDP_CONNRESET
        #define SIO_UDP_CONNRESET _WSAIOW(IOC_VENDOR, 12)
    #endif
    BOOL report = FALSE;
    DWORD returned = 0;
    WSAIoctl((SOCKET) sock, SIO_UDP_CONNRESET, &report, sizeof(report), NULL, 0, &returned, NULL, NULL);
#else
    (void) sock;
#endif
}

//! Returns socket integer, -1 if failed to bind socket.
//  - log_errors 0: a taken port is expected (a host trying its ports in turn)
int open_socket_on(int port, byte log_errors) {
    // create the UDP socket
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        perror("    open_socket: socket ");
        return -1;
    }
    if (set_non_blocking(sock)) {
        close_socket(sock);
        return -1;
    }
    socket_ignore_resets(sock);
    // broadcasts: a client asks the lan who's hosting
    int broadcast = 1;
    setsockopt(sock, SOL_SOCKET, SO_BROADCAST, (const char*) &broadcast, sizeof(broadcast));
    // set up the address to bind to
    struct sockaddr_in bind_addr;
    memset(&bind_addr, 0, sizeof(bind_addr));
    bind_addr.sin_family = AF_INET;
    bind_addr.sin_addr.s_addr = INADDR_ANY;
    bind_addr.sin_port = htons(port);
    // bind the socket to the address
    if (bind(sock, (struct sockaddr*) &bind_addr, sizeof(bind_addr)) < 0) {
        if (log_errors) {
            perror("    open_socket: bind");
        }
        close_socket(sock);
        return -1;
    }
    zox_logv(" > success opening socket [%i] port [%i]", sock, port);
    return sock;
}

int open_socket(int port) {
    return open_socket_on(port, 1);
}

// a host's socket: the first free port of zox_net_host_port and the ones after it, -1 if all are taken
int open_host_socket(int* port) {
    for (int p = zox_net_host_port; p < zox_net_host_port + zox_net_host_ports; p++) {
        const int sock = open_socket_on(p, 0);
        if (sock >= 0) {
            *port = p;
            return sock;
        }
    }
    zox_logw("[net] no host port free from [%i]", zox_net_host_port);
    return -1;
}

