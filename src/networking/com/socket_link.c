/*ECS_DTOR(SocketLink, ptr, {
    if (ptr->value != -1) {
        if (close(ptr->value) < 0) {
            perror(" ! [SocketLink] failed to close");
        }
        ptr->value = -1;
    }
})*/

// closes a socket with the platform's call: on windows a socket isn't a file, close() leaves it open
static inline int close_socket(int sock) {
#ifdef zox_windows
    return closesocket((SOCKET) sock);
#else
    return close(sock);
#endif
}

void on_destroyed_SocketLink(iter* it) {
    byte dbg_log = 0;
    zox_sys_begin();
    zox_sys_out(SocketLink);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(SocketLink, component);
        if (component->value < 0) {
            continue;
        }
        if (dbg_log) {
            zox_log("[SocketLink] Disposing [%i]", component->value);
        }
        if (close_socket(component->value) < 0) {
            perror("[SocketLink] failed to close");
        }
        component->value = -1;
    }
}
