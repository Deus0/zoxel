/*
 * +------------------------------------------------------------------+
 * | Zox Module: Chunks3 Net                                          |
 * |                                                                  |
 * |  Block edits shared through a room                               |
 * |                                                                  |
 * +------------------------------------------------------------------+
 *
 *  A player's block edits (zox_voxel_origin_player: breaking, placing) on networking's rooms:
 *
 *      - each is put in its realm's room's or net player's outbox (NetVoxelOutbox) as it's made, and sent from there
 *          (zox_packet_voxels, reliable, a few to a packet), world block positions
 *      - the host decides: a client's edit goes to the host, who applies it and sends it to every peer (the client too:
 *          two edits of one block end as the host's)
 *      - an edit from the room goes into its chunk's VoxelNodeQueue (zox_voxel_origin_net: lights, meshes and block
 *          data follow it, it drops nothing, it isn't shared again)
 *      - every edit kept (NetVoxelLog, one a block): sent to a peer joining, reapplied to a chunk as it's made again
 *          (a joined realm isn't saved, a chunk streamed away and back came back unedited)
 *
 *  Not yet: doors opened (ActiveOctree set straight, not queued), a saved realm's edits from before it was hosted.
 *  Off with zox_disable_net.
 */
#define zox_net_voxels_per_packet 3

// a block edit as sent: where (the world block), what's there after
typedef struct {
    int3 block;
    byte value;
    byte data;
    byte active;
} NetVoxelEdit;

zoxc_arrayd(NetVoxelOutbox, NetVoxelEdit);  // a room's or net player's players' edits, till it sends them
zoxc_arrayd(NetVoxelLog, NetVoxelEdit);     // every edit its room made, one a block
zox_tag(NetVoxelsSent);                     // a peer sent the room's edits so far (joining)
byte zox_packet_voxels = 0;                 // reliable [type][seq][count][count x (x 4, y 4, z 4, value, data, active)]

// a realm's room (hosting) or net player (joined), 0 if it's in none
static inline entity net_realm_link(ecs* world, entity realm) {
    entity found = 0;
    iter it = zox_children(world, realm);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (!found && (zox_has(e, NetRoom) || (zox_has(e, NetPlayer) && zox_has(e, NetJoined)))) {
                found = e;
            }
        }
    }
    return found;
}

// a realm's voxel terrain: its child with chunks
static inline entity net_realm_terrain(ecs* world, entity realm) {
    entity found = 0;
    iter it = zox_children(world, realm);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (!found && zox_has(it.entities[i], ChunkLinks)) {
                found = it.entities[i];
            }
        }
    }
    return found;
}

// an edit kept, replacing the block's older one
static inline void net_voxel_log_add(NetVoxelLog* log, NetVoxelEdit edit) {
    for (int i = 0; i < log->length; i++) {
        if (int3_equals(log->value[i].block, edit.block)) {
            log->value[i] = edit;
            return;
        }
    }
    add_to_NetVoxelLog(log, edit);
}

// an edit from the room into its chunk's queue, if its chunk is there (else it's applied as it's made, the log's)
static inline void net_voxel_apply(ecs* world, entity terrain, NetVoxelEdit edit) {
    byte3 local;
    const entity chunk = terrain_chunk_local(world, terrain, edit.block, &local);
    if (!chunk) {
        return;
    }
    zox_muter(chunk, VoxelNodeQueue, queue);
    a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .position = local, .value = edit.value, .data = edit.data,
        .active = edit.active, .origin = zox_voxel_origin_net });
}

static inline void packet_write_voxel_edit(PacketWriter* w, NetVoxelEdit edit) {
    packet_write_uint(w, (uint) edit.block.x);
    packet_write_uint(w, (uint) edit.block.y);
    packet_write_uint(w, (uint) edit.block.z);
    packet_write_byte(w, edit.value);
    packet_write_byte(w, edit.data);
    packet_write_byte(w, edit.active);
}

// sends edits reliably, a few to a packet
static inline void net_send_voxels(int sock, ReliableQueue* reliables, NetSequence* sequence, byte4 ip, int port,
    const NetVoxelEdit* edits, int count)
{
    for (int i = 0; i < count; i += zox_net_voxels_per_packet) {
        const int n = count - i < zox_net_voxels_per_packet ? count - i : zox_net_voxels_per_packet;
        PacketWriter w = packet_writer_reliable(zox_packet_voxels);
        packet_write_byte(&w, (byte) n);
        for (int k = 0; k < n; k++) {
            packet_write_voxel_edit(&w, edits[i + k]);
        }
        net_send_reliable(sock, reliables, sequence, ip, port, &w);
    }
}

// a player's edits in a chunk, as they're made (post: once, read before zoxp_octree_write ends them), into its
//  realm's room's or net player's outbox
void net_voxel_collect_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(VoxelNodeQueue);
    zox_sys_in(ChunkPosition);
    zox_sys_in(NodeDepth);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(VoxelNodeQueue, queue);
        zox_sys_i(ChunkPosition, chunk_position);
        zox_sys_i(NodeDepth, depth);
        entity link = 0;
        for (size_t j = 0; j < queue->count; j++) {
            const VoxelNodeUpdate* update = &queue->ptr[j];
            if (update->state != zox_voxel_queue_post || update->origin != zox_voxel_origin_player) {
                continue;
            }
            if (!link) {
                const entity terrain = zox_get_parent(world, e);
                link = zox_valid(terrain) ? net_realm_link(world, zox_get_parent(world, terrain)) : 0;
                if (!zox_valid(link) || !zox_has(link, NetVoxelOutbox)) {
                    break;  // its realm isn't in a room
                }
            }
            const int length = octree_size(depth->value);
            const NetVoxelEdit edit = {
                .block = (int3) { chunk_position->value.x * length + update->position.x,
                    chunk_position->value.y * length + update->position.y,
                    chunk_position->value.z * length + update->position.z },
                .value = update->value,
                .data = update->data,
                .active = update->active,
            };
            add_to_NetVoxelOutbox(zox_get_mut(link, NetVoxelOutbox), edit);
        }
    }
    zox_sys_on_end();
} zoxd_system(net_voxel_collect_system);

// a room's or net player's edits: its players' sent, the room's applied and kept, a host's relayed to every peer and its
//  log sent to each peer joining
//  - main thread: it writes other entities' queues (its realm's chunks')
void net_voxel_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(SocketLink);
    zox_sys_in(PacketQueue);
    zox_sys_out(ReliableQueue);
    zox_sys_out(NetSequence);
    zox_sys_out(NetVoxelOutbox);
    zox_sys_out(NetVoxelLog);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(SocketLink, socket);
        zox_sys_i(PacketQueue, queue);
        zox_sys_o(ReliableQueue, reliables);
        zox_sys_o(NetSequence, sequence);
        zox_sys_o(NetVoxelOutbox, outbox);
        zox_sys_o(NetVoxelLog, log);
        const byte is_host = zox_has(e, NetRoom);
        if (socket->value < 0 || (!is_host && !zox_has(e, NetJoined))) {
            continue;
        }
        const int sock = socket->value;
        const entity realm = zox_get_parent(world, e);
        const entity terrain = zox_valid(realm) ? net_realm_terrain(world, realm) : 0;
        entity peers[zox_net_peers_max];
        const uint count = net_peers(world, e, peers, zox_net_peers_max);
        const entity host = is_host ? 0 : net_host_connection(world, e);
        // the room's edits heard: a host's from its peers, a client's from its host
        for (size_t j = 0; j < queue->count; j++) {
            const PacketUpdate* update = &queue->ptr[j];
            if (update->state != zox_packet_queue_process || update->type != zox_packet_voxels) {
                continue;
            }
            const entity from = is_host ? net_peer_at(world, peers, count, update->ip, (int) update->port) :
                (net_endpoint_is(world, host, update->ip, (int) update->port) ? host : 0);
            if (!from) {
                continue;
            }
            PacketReader r = packet_reader(update->data, update->size);
            packet_read_byte(&r);
            packet_read_ushort(&r);
            const byte n = packet_read_byte(&r);
            NetVoxelEdit edits[zox_net_voxels_per_packet];
            for (byte k = 0; k < n && k < zox_net_voxels_per_packet; k++) {
                edits[k].block.x = (int) packet_read_uint(&r);
                edits[k].block.y = (int) packet_read_uint(&r);
                edits[k].block.z = (int) packet_read_uint(&r);
                edits[k].value = packet_read_byte(&r);
                edits[k].data = packet_read_byte(&r);
                edits[k].active = packet_read_byte(&r);
            }
            if (!r.ok || n > zox_net_voxels_per_packet) {
                continue;
            }
            for (byte k = 0; k < n; k++) {
                net_voxel_log_add(log, edits[k]);
                if (zox_valid(terrain)) {
                    net_voxel_apply(world, terrain, edits[k]);
                }
            }
            // a host's decided: every peer hears it, its maker too
            for (uint p = 0; is_host && p < count; p++) {
                net_send_voxels(sock, reliables, sequence, zox_getv(peers[p], TargetNetAddress),
                    zox_getv(peers[p], TargetNetPort), edits, n);
            }
        }
        // its own players' edits: a host's to every peer (and kept), a client's to its host (kept once it echoes)
        if (outbox->length) {
            spin_lock(&outbox->lock);
            if (is_host) {
                for (int k = 0; k < outbox->length; k++) {
                    net_voxel_log_add(log, outbox->value[k]);
                }
                for (uint p = 0; p < count; p++) {
                    net_send_voxels(sock, reliables, sequence, zox_getv(peers[p], TargetNetAddress),
                        zox_getv(peers[p], TargetNetPort), outbox->value, outbox->length);
                }
            } else if (zox_valid(host)) {
                net_send_voxels(sock, reliables, sequence, zox_getv(host, TargetNetAddress),
                    zox_getv(host, TargetNetPort), outbox->value, outbox->length);
            }
            spin_unlock(&outbox->lock);
            resize_NetVoxelOutbox(outbox, 0);
        }
        // a peer joining: the room's edits so far
        for (uint p = 0; is_host && p < count; p++) {
            if (zox_has(peers[p], NetVoxelsSent)) {
                continue;
            }
            net_send_voxels(sock, reliables, sequence, zox_getv(peers[p], TargetNetAddress),
                zox_getv(peers[p], TargetNetPort), log->value, log->length);
            zox_add(peers[p], NetVoxelsSent);
        }
    }
    zox_sys_on_end();
} zoxd_system(net_voxel_system);

// a chunk made again (generated, or a finer lod): the room's edits in it applied over it
void net_voxel_generated_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity terrain = zox_get_parent(world, e);
        const entity realm = zox_valid(terrain) ? zox_get_parent(world, terrain) : 0;
        const entity link = zox_valid(realm) ? net_realm_link(world, realm) : 0;
        if (!zox_valid(link) || !zox_has(link, NetVoxelLog) || !zox_has(e, VoxelNodeQueue)) {
            continue;
        }
        const NetVoxelLog* log = zox_get(link, NetVoxelLog);
        for (int k = 0; k < log->length; k++) {
            byte3 local;
            if (terrain_chunk_local(world, terrain, log->value[k].block, &local) == e) {
                net_voxel_apply(world, terrain, log->value[k]);
            }
        }
    }
}

void spawn_prefabs_chunks3_net(ecs* world) {
    zox_add(prefab_net_room, NetVoxelOutbox);
    zox_add(prefab_net_room, NetVoxelLog);
    zox_add(prefab_net_player, NetVoxelOutbox);
    zox_add(prefab_net_player, NetVoxelLog);
}

void import_chunks3net(ecs* world) {
    zox_module(chunks3net);
    zoxd_arrayd(NetVoxelOutbox);
    zoxd_arrayd(NetVoxelLog);
    zoxd_tag(NetVoxelsSent);
    zox_packet_voxels = zox_net_register_packet("voxels", 1);
    add_hook_spawn_prefabs(spawn_prefabs_chunks3_net);
    // main thread, in zoxp_spawn: before zoxp_octree_write, so each edit is seen once in post (as drops read them);
    //  a worker system there sat between main thread ones and cost two merges a frame (pipeline_syncs), and it
    //  writes its realm's room's outbox
    zox_system_1(
        net_voxel_collect_system,
        zoxp_spawn,
        [in] chunks3.VoxelNodeQueue,
        [in] chunks3.ChunkPosition,
        [in] chunks.NodeDepth,
        [none] chunks3.Chunk3
    );
    zox_system_1(
        net_voxel_system,
        zoxp_spawn,
        [in] networking.SocketLink,
        [in] networking.PacketQueue,
        [out] networking.ReliableQueue,
        [out] networking.NetSequence,
        [out] chunks3net.NetVoxelOutbox,
        [out] chunks3net.NetVoxelLog,
        [none] networking.PacketReciever
    );
    zox_observer(net_voxel_generated_event, EcsOnRemove, [none] chunks.GenerateChunk, [none] chunks3.Chunk3);
}
