void socket_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_begin();
    zox_sys_in(NetPort);
    zox_sys_out(SocketLink);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(NetPort, port);
        zox_sys_o(SocketLink, socket);
        if (socket->value < 0) {
            if (dbg_log) {
                zox_log("Opening Socket Port [%i]", port->value);
            }
            socket->value = open_socket(port->value);
            if (dbg_log) {
                zox_log("+ Socket Opened [%i]", socket->value);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(socket_system);