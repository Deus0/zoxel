static int chunk_transition_update_compare(const void* a, const void* b) {
    const ChunkTransitionUpdate* left = a;
    const ChunkTransitionUpdate* right = b;
    return left->score < right->score ? -1 : left->score > right->score ? 1 : 0;
}

// Near chunks first, with one second of queue age counting as one closer distance, as the stream queue does.
static inline void chunk_mesh_queue_fill(ecs* world, entity terrain) {
    ChunkTransitionQueue* queue = zox_get_mut(terrain, ChunkTransitionQueue);
    if (!queue) {
        return;
    }
    queue->length = 0;
    const double now = zox_current_time;
    iter children = zox_children(world, terrain);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            const entity chunk = children.entities[i];
            if (!zox_has(chunk, Chunk3) || !zox_has(chunk, ChunkLodDirty) ||
                zox_getv(chunk, ChunkLodDirty) != zox_chunk_lod_dirty_toggle)
            {
                continue;
            }
            if (zox_chunks3_atomic_transitions && !chunk_transition_owns(world, chunk)) {
                continue;
            }
            double queued = zox_getv(chunk, ChunkTransitionQueued);
            if (queued == 0) {
                queued = now;
                zox_setv(chunk, ChunkTransitionQueued, queued);
            }
            const double distance = zox_has(chunk, RenderDistance) ? zox_getv(chunk, RenderDistance) : 0;
            add_to_ChunkTransitionQueue(queue, (ChunkTransitionUpdate) { chunk, distance + queued });
        }
    }
    if (queue->length > 1) {
        qsort(queue->value, queue->length, sizeof(ChunkTransitionUpdate), chunk_transition_update_compare);
    }
}

void chunk_mesh_queue_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        chunk_mesh_queue_fill(world, it->entities[i]);
    }
    zox_sys_on_end();
} zoxd_system(chunk_mesh_queue_system);
