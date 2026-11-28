// a room hosting on the first free host port, as net_host opens one, without a game: discovers find it
//  - seed: its realm's, for a room whose clients load it (games/net sends its host player's game's realm), 0 for none
static entity zox_tst_netui_spawn_room(ecs* world, const char* name, uint id, lint seed) {
    zox_tst_network_begin();
    int port = 0;
    const int sock = open_host_socket(&port);
    if (sock < 0) {
        return 0;
    }
    const entity room = spawn_net_room(world, port);
    zox_setv(room, SocketLink, sock);
    zox_setv(room, NetRoomId, id);
    set_ZoxName(world, room, name);
    if (seed) {
        // a host player of its own: its game, its realm with the seed
        const entity realm = zox_new();
        zox_setv(realm, Seed, seed);
        const entity game = zox_new();
        zox_link(world, game, RealmLink, realm);
        const entity host = zox_new();
        zox_link(world, host, GameLink, game);
        zox_link(world, room, NetLink, host);
    }
    return room;
}

// a multiplayer menu row's text, by its index
static entity zox_tst_netui_row_text_in(ecs* world, entity e, int index) {
    if (zox_has(e, NetRoomRow)) {
        const entity row = zox_get_parent(world, e);
        return zox_has(row, ChildIndex) && zox_getv(row, ChildIndex) == index ? e : 0;
    }
    entity found = 0;
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (!found) {
                found = zox_tst_netui_row_text_in(world, it.entities[i], index);
            }
        }
    }
    return found;
}

// whether a text says this
static byte zox_tst_netui_text_is(ecs* world, entity text, const char* expected) {
    if (!zox_valid(text) || !zox_has(text, TextData)) {
        return 0;
    }
    char* value = get_zext_text(zox_get(text, TextData));
    const byte same = value && strcmp(value, expected) == 0;
    free(value);
    return same;
}

static byte zox_tst_netui_text_starts(ecs* world, entity text, const char* start) {
    if (!zox_valid(text) || !zox_has(text, TextData)) {
        return 0;
    }
    char* value = get_zext_text(zox_get(text, TextData));
    const byte same = value && strncmp(value, start, strlen(start)) == 0;
    free(value);
    return same;
}
