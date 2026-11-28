/*
 * +------------------------------------------------------------------+
 * | Zox Module: Controllers Net                                      |
 * |                                                                  |
 * |  Players' characters in a room - Their bodies on the others      |
 * |                                                                  |
 * +------------------------------------------------------------------+
 *
 *  Players' characters on networking's rooms:
 *
 *      - a player's room or net player streams its character (NetTransformLink)
 *      - a joined player's character spawns where the host's is (SpawnPosition), from a seed of its own (Seed)
 *      - each peer has a body (NetBody): a skeleton character from its seed, dressed as a player, following its
 *          streamed transform
 *
 *  Off with zox_disable_net.
 */
zox_tag(NetBody);           // a character standing in for a peer: its transform streamed, its body a player's
zox_tag(NetBodyLink);       // a peer -> the character standing in for it
zox_tag(NetPeerLink);       // a character -> the peer it stands in for, deleted with it
entity prefab_net_body;

// a peer's body: a skeleton character, like a player's, that physics moves but doesn't pull down or collide (its
//  velocity follows its streamed position, net_body_follow_system), no controller, ai or saving
entity spawn_prefab_net_body(ecs* world) {
    zox_prefab_child(prefab_character3_skeleton);
    zox_prefab_name("net_body");
    zox_add(e, NetBody);
    zox_add(e, DisableGravity);
    // not stopped by this machine's terrain: it goes where its player is (their worlds can differ, a door, an edit)
    zox_add(e, NoClip);
    return e;
}

void spawn_prefabs_controllers_net(ecs* world) {
    prefab_net_body = spawn_prefab_net_body(world);
}

#include "bodies.c"

// what a player's room or net player streams: its character, as it changes (spawned, respawned)
void net_character_link_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity link = zox_get_link(world, e, NetLink);
        if (!zox_valid(link)) {
            continue;
        }
        const entity character = zox_get_link(world, e, CharacterLink);
        if (zox_get_link(world, link, NetTransformLink) != character) {
            zox_set_link(world, link, NetTransformLink, zox_valid(character) ? character : 0);
        }
        // joined and not spawned yet: it spawns at the host's character (once it's heard of it)
        if (!zox_has(link, NetJoined) || zox_valid(character)) {
            continue;
        }
        entity peers[zox_net_peers_max];
        const uint count = net_peers(world, link, peers, zox_net_peers_max);
        const entity host = net_peer_by_id(world, peers, count, zox_net_host_peer);
        if (zox_valid(host)) {
            zox_setv(e, SpawnPosition, zox_getv(host, NetPosition));
        }
    }
    zox_sys_on_end();
} zoxd_system(net_character_link_system);

// the game's end: a joined player's own seed and spawn go (its next game is its own)
void game_state_controllers_net_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(GameState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(GameState, state);
        if (state->value != zox_game_state_the_end) {
            continue;
        }
        for (int j = 0; j < players_playing; j++) {
            const entity player = zox_players[j];
            if (zox_valid(player) && zox_has(player, SpawnPosition)) {
                zox_remove(player, SpawnPosition);
            }
            if (zox_valid(player) && zox_has(player, Seed)) {
                zox_remove(player, Seed);
            }
        }
    }
}

#ifdef zox_tests
#include "tst/_.c"
#endif

void import_controllersnet(ecs* world) {
    zox_module(controllersnet);
    zoxd_tag(NetBody);
    zoxd_nf_link(NetBodyLink);
    zoxd_nf_link_owned(NetPeerLink);
    add_hook_spawn_prefabs(spawn_prefabs_controllers_net);
    zox_system(
        net_character_link_system,
        zoxp_update,
        [none] players.Player
    );
    // main thread: it spawns characters
    zox_system_1(
        net_body_spawn_system,
        zoxp_spawn,
        [in] core.Seed,
        [in] networking.NetPosition,
        [in] networking.NetRotation,
        [none] networking.NetPeer
    );
    zox_system(
        net_body_follow_system,
        zoxp_update,
        [in] transforms3.Position3D,
        [out] physics3.Velocity3D,
        [out] transforms3.Rotation3D,
        [none] controllersnet.NetBody
    );
    // main thread: it spawns gear items
    zox_system_1(
        net_body_equips_system,
        zoxp_spawn,
        [in] characters.GenerateCharacter,
        [out] parts.BodyDirty,
        [none] controllersnet.NetBody
    );
    zox_on_add(game_state_controllers_net_event, [in] games.GameState, [none] games.Game, [none] core.Dirty);
#ifdef zox_tests
    zox_tsts_controllers_net();
#endif
}
