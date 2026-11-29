// Timing Systems

extern double get_time_ms();

#define zoxd_system(T) \
    ECS_SYSTEM_DECLARE(T)

#define zox_max_systems 1024
entity zox_systems[zox_max_systems];
int zox_systems_count = 0;

void zox_system_on_new(ecs* world, entity system) {
    if (zox_systems_count == zox_max_systems) {
        zox_loge("Max Systems hit, increase limit [%i]", zox_systems_count);
        return;
    }
    zox_systems[zox_systems_count++] = system;
    // zox_log_new_system("+ new system [%s]", #id_);
    // zox_statistics_systems++;
}

// Each system's span this frame, for the profiler (_/tst/profile.c, also --profile in release builds, where nothing
//  records them and it falls back to flecs' times); recorded by zox_sys_on_begin / on_end in test builds: its first thread's start to its last
//  thread's end, in microseconds; a multi threaded system's real time in the frame, its threads' imbalance too (flecs'
//  time_spent is its cpu time summed, the profiler divided it by the workers: a frame held by one thread's big item
//  looked like nothing)
//  - workers run a phase's multi threaded systems back to back, no barrier between: spans overlap, the frame's busy
//    time is their union; a system's slice (its longest run on one thread) says which one holds the others up
typedef struct {
    ulong begin;    // the earliest start this frame, (ulong) -1 none
    ulong end;      // the latest end this frame
    ulong slice;    // its longest run on one thread this frame (its biggest piece of work)
} zox_system_span;
zox_system_span zox_system_spans[zox_max_systems];

static inline ulong zox_span_now() {
    return (ulong) (get_time_ms() * 1000.0);
}

// a system's index in zox_systems, -1 if it isn't one (looked up once a system, by its first run)
static inline int zox_system_index(entity system) {
    for (int i = 0; i < zox_systems_count; i++) {
        if (zox_systems[i] == system) {
            return i;
        }
    }
    return -1;
}

static inline void zox_system_span_add(int index, ulong begin, ulong end) {
    zox_system_span* span = &zox_system_spans[index];
    ulong old = __atomic_load_n(&span->begin, __ATOMIC_RELAXED);
    while (begin < old && !__atomic_compare_exchange_n(&span->begin, &old, begin, 1, __ATOMIC_RELAXED, __ATOMIC_RELAXED)) { }
    old = __atomic_load_n(&span->end, __ATOMIC_RELAXED);
    while (end > old && !__atomic_compare_exchange_n(&span->end, &old, end, 1, __ATOMIC_RELAXED, __ATOMIC_RELAXED)) { }
    const ulong slice = end - begin;
    old = __atomic_load_n(&span->slice, __ATOMIC_RELAXED);
    while (slice > old && !__atomic_compare_exchange_n(&span->slice, &old, slice, 1, __ATOMIC_RELAXED, __ATOMIC_RELAXED)) { }
}

#ifdef zox_time_systems

#define zox_sys_on_begin()\
    uint process_count = 0; \
    double system_time_begin = get_time_ms(); \
    byte is_count_process = ecs_has(\
        it->world,\
        it->system,\
        SystemProcessed)\

#define zox_sys_on_end()\
    double system_delta_time = get_time_ms() - system_time_begin;\
    if (ecs_has(it->world, it->system, SystemDelta)) { \
        double current_delta = ecs_get(it->world, it->system, SystemDelta)->value; \
        if (system_delta_time > current_delta) { \
            SystemDelta* system_delta = ecs_get_mut(\
                it->world, it->system, SystemDelta); \
            system_delta->value = system_delta_time; \
        } \
    } \
    \
    if (is_count_process && process_count) { \
        int current = ecs_get(it->world, it->system, SystemProcessed)->value;\
        if (process_count > current) {\
            SystemProcessed* system_processed = ecs_get_mut(\
                it->world, it->system, SystemProcessed); \
            system_processed->value = process_count; \
            /* ecs_set(it->world, it->system, SystemProcessed, { process_count }); */ \
        }\
    }

#elif defined(zox_tests)

#define zox_sys_on_begin(T)\
    uint process_count = 0;\
    static int zox_span_index = -2;\
    if (zox_span_index == -2) {\
        zox_span_index = zox_system_index(it->system);\
    }\
    const ulong zox_span_begin = zox_span_now()

#define zox_sys_on_end(T)\
    (void) process_count;\
    if (zox_span_index >= 0) {\
        zox_system_span_add(zox_span_index, zox_span_begin, zox_span_now());\
    }

#else

#define zox_sys_on_begin(T)\
    uint process_count = 0;

#define zox_sys_on_end(T)\
    (void) process_count

#endif

#define zox_sys_increment()\
    process_count++

// A time budget per worker thread per frame, for heavy systems (better than counting processed entities,
//  two heavy entities were still a lag spike):
//  - each item adds its time, once a thread spent its budget this frame it leaves the rest for next frame
//  - a thread always does at least one item a frame, so work never stalls
//  - zox_sys_budget(name, ms) at the top, zox_sys_budget_spent(name) to skip, start/end around each item
#define zox_sys_budget(name, ms) \
    static __thread uint name##_budget_frame = UINT32_MAX; \
    static __thread double name##_budget_spent = 0; \
    if (name##_budget_frame != ecs_run_count) { \
        name##_budget_frame = ecs_run_count; \
        name##_budget_spent = 0; \
    } \
    const double name##_budget_ms = (ms); \
    double name##_budget_start = 0

#define zox_sys_budget_spent(name) \
    (name##_budget_spent >= name##_budget_ms)

#define zox_sys_budget_start(name) \
    name##_budget_start = get_time_ms()

#define zox_sys_budget_end(name) \
    name##_budget_spent += get_time_ms() - name##_budget_start

static inline entity zox_system_entity(ecs* world, entity id, const char* name, entity phase) {
    ecs_entity_desc_t edesc = {0};
    edesc.id = id;
    edesc.name = name;
    entity e = ecs_entity_init(world, &edesc);
    if (phase) {
        ecs_add_pair(world, e, EcsDependsOn, phase);
        ecs_add_id(world, e, phase);
    }
    return e;
}

#define zox_system_internal(id_, phase, multi_threaded_, ctx_, ...) { \
    ecs_system_desc_t desc = {0}; \
    desc.entity = zox_system_entity(world, ecs_id(id_), #id_, (phase)); \
    desc.query.expr = #__VA_ARGS__; \
    desc.callback = id_; \
    desc.multi_threaded = multi_threaded_; \
    desc.ctx = ctx_; \
    ecs_id(id_) = ecs_system_init(world, &desc); \
    zox_system_on_new(world, zox_id(id_)); \
};

#define zox_system_cached(id_, phase, ...) { \
    ecs_system_desc_t desc = {0}; \
    desc.entity = zox_system_entity(world, ecs_id(id_), #id_, (phase)); \
    desc.query.expr = #__VA_ARGS__; \
    desc.query.cache_kind = EcsQueryCacheAll; \
    desc.callback = id_; \
    desc.multi_threaded = 1; \
    desc.ctx = 0; \
    ecs_id(id_) = ecs_system_init(world, &desc); \
    zox_system_on_new(world, zox_id(id_)); \
}

#define zox_system(id_, phase, ...)\
    zox_system_internal(id_, phase, 1, 0, __VA_ARGS__)

#define zox_system_1(id_, phase, ...)\
    zox_system_internal(id_, phase, 0, 0, __VA_ARGS__)

// a single threaded system that isn't deferred: its changes happen as it makes them, so it can bulk spawn
//  (zox_bulk_spawn), flecs merges everything before it runs (a sync point)
//  - use zox_sys_world2() in it (the world), zox_sys_world() gives a stage, bulk spawning asserts on it
//  - careful: its sync point changes ordering, one in zoxp_spawn stopped the pause menu opening
#define zox_system_immediate(id_, phase, ...) { \
    ecs_system_desc_t desc = {0}; \
    desc.entity = zox_system_entity(world, ecs_id(id_), #id_, (phase)); \
    desc.query.expr = #__VA_ARGS__; \
    desc.callback = id_; \
    desc.immediate = true; \
    ecs_id(id_) = ecs_system_init(world, &desc); \
    zox_system_on_new(world, zox_id(id_)); \
}

#define zox_system_m(id_, multi_threaded_, ...)\
    zox_system_internal(id_, zoxp_update, multi_threaded_, 0, __VA_ARGS__)

// runs a system now, on the calling thread (i.e. a camera's render systems)
#define zox_run(world, system) ecs_run(world, system, 0, NULL)

// runs part index of count of a system's entities, on a stage of its own (a thread recording draws, vulkan)
#define zox_run_part(stage, system, index, count) ecs_run_worker(stage, system, index, count, 0, NULL)

// a thread's stage of the world (stages are flecs' per thread command queues), and how many the world has
#define zox_stage(world, index) ecs_get_stage(world, index)
#define zox_stage_count(world) ecs_get_stage_count(world)
#define zox_world_of(stage) ((ecs*) ecs_get_world(stage))
