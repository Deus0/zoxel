#include "check.c"
// build.sh --memory (AddressSanitizer): lists memory nothing points to any more before a test's _exit (which skips the
//  sanitizer's own check at exit), i.e. a component's array not freed when its entity was deleted
#if defined(__SANITIZE_ADDRESS__)
#include <sanitizer/lsan_interface.h>
static inline void zox_tst_leak_check() {
    __lsan_do_leak_check();
}
#else
static inline void zox_tst_leak_check() { }
#endif

// Automated Tests
//  - run: bash bsh/tst.sh <name>  (or ./zoxel-dev.bin --tst <name> --autostart --background)
//  - a test registers with zox_tst_add(name, ready, check, timeout) in its module
//      ready: returns 1 once the world is in a state to check
//      check: uses zox_tst_check, failures are counted and logged
//  - the app exits once checked (exit code 0 pass, 1 fail), or fails on timeout
//  - list tests: --tst list, run all: bash bsh/tst.sh all (make tests)
//  - fails fast once [zox_tst_errors_max] errors are logged during the test (error spam)
//  - fails fast when its zox_tst_progress value doesn't change for [zox_tst_stall_seconds]
//  - logs "still waiting" every [zox_tst_heartbeat_seconds]

#include "profile.c"

typedef byte (*zox_tst_ready_fun)(ecs* world);
typedef void (*zox_tst_check_fun)(ecs* world);
typedef void (*zox_tst_setup_fun)();

typedef struct {
    const char* name;
    zox_tst_ready_fun ready;
    zox_tst_check_fun check;
    double timeout;
    zox_tst_setup_fun setup;    // optional, runs with the terminal arguments, before boot
    byte menus;                 // runs through the menus, ignoring --autostart
    byte exits;                 // passes when the app closes itself (the main loop ends cleanly)
    byte game;                  // a game test: plays the game as a player would, kept out of tst.sh all (bsh/game_tests)
} zox_tst;

#define zox_tsts_max 1024   // over it, tests were dropped with only a log line (128 was full by 2026-11-13)
zox_tst zox_tsts[zox_tsts_max];
int zox_tsts_count = 0;
const char* zox_tst_name = NULL;   // set by --tst <name>
byte zox_tst_menus = 0;             // the running test wants menus, huds skips --autostart
byte zox_tst_testing = 0;           // a test was selected before boot, unlike the transient zox_tst_name
byte zox_tst_gameplay = 0;          // a game test keeps the normal app's start scene; other tests don't need it
byte zox_tst_void = 0;              // the running test's player character is in the void (controllers/tst/void_player.c)
zox_tst* zox_tst_active = NULL;
int zox_tst_fails = 0;
int zox_tst_checks = 0;
const char* zox_tst_waiting = ""; // set by ready functions, logged on timeout
// the player fixture, defined in controllers/tst (it spawns the player): tests in lower modules wait on the player the
//  game spawns through these, so they live beside what they check (doc/coding_standards.md Test Placement)
byte zox_tst_player_spawn_ready(ecs* world);    // 1 once the player's character stands in the terrain
entity zox_tst_player_character(ecs* world);    // the player's character, 0 if none
// a world without a player (controllers/tst/world_only.c): a realm of its own and its terrain, 0 until generated
entity zox_tst_world_ready(ecs* world);
void zox_tst_world_setup();
extern entity zox_tst_world_realm;
extern entity zox_tst_world_terrain;
// fail fast: errors logged since the test started, over this ends it (--tst-errors <n>)
uint zox_tst_errors_max = 100;
uint zox_tst_errors_start = 0;
// fail fast: a waiting test reports progress with zox_tst_progress, no change for this long fails it
double zox_tst_stall_seconds = 20;
// scales every test's timeout and stall time, i.e. software rendering runs slower (--tst-timescale <f>)
double zox_tst_timescale = 1;
double zox_tst_progress_value = 0;
double zox_tst_progress_time = 0;
byte zox_tst_progress_used = 0;
double zox_tst_progress_longest = 0;   // longest no progress wait, logged at the end to tune the stall
// logs what it's waiting for every few seconds, so a slow test doesn't look hung
double zox_tst_heartbeat_seconds = 5;
double zox_tst_started_time = 0;
double zox_tst_heartbeat_time = 0;

// the folder tests write to (screenshots, wavs, saves) and log to: the repo's tst/ (gitignored)
//  - bsh/tst.sh passes it absolute as zox_tst_dir, else from where the game runs (bin/<build>/)
//  - android uses its writable internal files folder
const char* zox_tst_dir() {
    const char* dir = getenv("zox_tst_dir");
    if (dir && dir[0]) {
        return dir;
    }
#ifdef zox_android
    static char android_dir[512];
    if (data_path) {
        snprintf(android_dir, sizeof(android_dir), "%s/tst", data_path);
        return android_dir;
    }
#endif
    return "../../tst";
}

// a path in the tst folder, i.e. zox_tst_path("screenshot.ppm") or "models/cokie.ppm"
//  - makes the folders on the way (zox_mkdir, _/io), so a test can write to it straight away
//  - copy a file with zox_copy_file (_/io)
//  - from a ring of buffers, a few can be held at once (copy one to keep it longer)
#define zox_tst_paths 8
const char* zox_tst_path(const char* name) {
    static char paths[zox_tst_paths][512];
    static int next = 0;
    char* path = paths[next];
    next = (next + 1) % zox_tst_paths;
    // in its test's folder (tst/held_view/held_view_level.ppm), unless it names one: each test's files together
    if (!strchr(name, '/') && zox_tst_active && zox_tst_active->name) {
        snprintf(path, sizeof(paths[0]), "%s/%s/%s", zox_tst_dir(), zox_tst_active->name, name);
    } else {
        snprintf(path, sizeof(paths[0]), "%s/%s", zox_tst_dir(), name);
    }
    // each folder on the way, the tst folder included
    const size_t start = strlen(zox_tst_dir());
    for (size_t i = start; path[i]; i++) {
        if (path[i] == '/' || i == start) {
            const char kept = path[i];
            path[i] = 0;
            zox_mkdir(path);
            path[i] = kept;
        }
    }
    return path;
}

// loads a binary ppm (zox_gpu_save_screenshot's), returns rgb pixels top row first, free it after
byte* zox_tst_load_ppm(const char* path, int2* size) {
    FILE* file = fopen(path, "rb");
    if (!file) {
        return NULL;
    }
    int max_value = 0;
    if (fscanf(file, "P6 %i %i %i", &size->x, &size->y, &max_value) != 3 || size->x <= 0 || size->y <= 0) {
        fclose(file);
        return NULL;
    }
    fgetc(file);  // the one whitespace after the header
    const size_t length = (size_t) size->x * size->y * 3;
    byte* pixels = malloc(length);
    if (pixels && fread(pixels, 1, length, file) != length) {
        free(pixels);
        pixels = NULL;
    }
    fclose(file);
    return pixels;
}

// saves rgb pixels (top row first) as a binary ppm, the screenshots' format
byte zox_tst_save_ppm(const char* path, const byte* pixels, int2 size) {
    FILE* file = fopen(path, "wb");
    if (!file) {
        return 0;
    }
    fprintf(file, "P6\n%i %i\n255\n", size.x, size.y);
    fwrite(pixels, 1, (size_t) size.x * size.y * 3, file);
    fclose(file);
    return 1;
}

// the rgb pixel at x, y (top row first, as zox_tst_load_ppm loads) of a w wide image
static inline const byte* zox_tst_ppm_pixel(const byte* pixels, int2 size, int x, int y) {
    return &pixels[((size_t) y * size.x + x) * 3];
}

// frees count ids under below's, so the next entities spawned reuse them (flecs takes the last freed first): like a
//  long game's recycled ids, sorted before older entities' in a link's targets (zox_get_link gives the lowest); tests only
static inline int zox_tst_recycle_low_ids(ecs* world, entity below, int count) {
    int freed = 0;
    for (entity id = 1000; id < (uint) below && freed < count; id++) {
        if (!ecs_exists(world, id)) {
            ecs_make_alive(world, id);
            ecs_delete(world, id);
            freed++;
        }
    }
    return freed;
}

// how different two pixels are, 0 to 765
static inline int zox_tst_pixel_difference(const byte* a, const byte* b) {
    return abs(a[0] - b[0]) + abs(a[1] - b[1]) + abs(a[2] - b[2]);
}

// called by ready functions with any number that changes while things progress (counts, states)
void zox_tst_progress(double value) {
    if (!zox_tst_progress_used || value != zox_tst_progress_value) {
        if (zox_tst_progress_used && zox_current_time - zox_tst_progress_time > zox_tst_progress_longest) {
            zox_tst_progress_longest = zox_current_time - zox_tst_progress_time;
        }
        zox_tst_progress_used = 1;
        zox_tst_progress_value = value;
        zox_tst_progress_time = zox_current_time;
    }
}

// Logs and counts a failure when cond is false

void zox_tst_add(
    const char* name,
    zox_tst_ready_fun ready,
    zox_tst_check_fun check,
    double timeout)
{
    if (zox_tsts_count >= zox_tsts_max) {
        zox_loge("[tst] too many tests, raise zox_tsts_max");
        return;
    }
    zox_tsts[zox_tsts_count++] = (zox_tst) { name, ready, check, timeout, NULL, 0, 0, 0 };
}

// Makes a test a game test: it plays as a player would (input, a whole game), slow and broad, so it's listed apart
//  ("[tst] game: <name>") and run by bsh/game_tests/run.sh, not tst.sh all; the logic under it gets its own tests
void zox_tst_set_game(const char* name) {
    for (int i = 0; i < zox_tsts_count; i++) {
        if (strcmp(zox_tsts[i].name, name) == 0) {
            zox_tsts[i].game = 1;
            return;
        }
    }
    zox_loge("[tst] can't make a game test, no test [%s]", name);
}

// Adds a setup step (before boot) to a test, and whether it runs through the menus
void zox_tst_set_setup(
    const char* name,
    zox_tst_setup_fun setup,
    byte menus)
{
    for (int i = 0; i < zox_tsts_count; i++) {
        if (strcmp(zox_tsts[i].name, name) == 0) {
            zox_tsts[i].setup = setup;
            zox_tsts[i].menus = menus;
            return;
        }
    }
    zox_loge("[tst] can't set setup, no test [%s]", name);
}

// the test passes when the app closes itself, its ready function triggers the close
//  - main calls zox_tst_main_ended after the main loop, then returns normally, so a crash
//      or hang while closing fails it (exit code, or bsh/tst.sh's timeout)
void zox_tst_set_exits(const char* name) {
    for (int i = 0; i < zox_tsts_count; i++) {
        if (strcmp(zox_tsts[i].name, name) == 0) {
            zox_tsts[i].exits = 1;
            return;
        }
    }
    zox_loge("[tst] can't set exits, no test [%s]", name);
}

void zox_tst_end(const char* reason) {
    if (zox_tst_progress_used) {
        zox_log("[tst] longest wait without progress [%.1fs] of [%.0fs] allowed",
            zox_tst_progress_longest,
            zox_tst_stall_seconds);
    }
    if (zox_tst_fails) {
        zox_loge("[tst] [%s] FAILED [%i/%i] %s (errors logged [%u])",
            zox_tst_active->name,
            zox_tst_fails,
            zox_tst_checks,
            reason,
            zox_log_errors_count - zox_tst_errors_start);
        zox_exit_code = 1;
    } else {
        zox_log("[tst] [%s] PASSED [%i] checks",
            zox_tst_active->name,
            zox_tst_checks);
    }
    zox_tst_active = NULL;
    // exit now, the result is logged, and app teardown has its own (unrelated) crashes
    fflush(stdout);
    fflush(stderr);
    zox_tst_leak_check();
    zox_sample_write(); // ZOX_SAMPLE, _exit skips atexit
    _exit(zox_exit_code);
}

void zox_tst_start();

// called by main once the main loop has ended
void zox_tst_main_ended() {
    if (!zox_tst_active) {
        return;
    }
    if (!zox_tst_active->exits) {
        zox_loge("[tst] [%s] FAILED, the app closed before the test finished", zox_tst_active->name);
        zox_exit_code = 1;
    } else if (zox_tst_fails) {
        zox_loge("[tst] [%s] FAILED [%i/%i] before closing", zox_tst_active->name, zox_tst_fails, zox_tst_checks);
        zox_exit_code = 1;
    } else {
        zox_log("[tst] [%s] PASSED [%i] checks, the main loop ended, closing", zox_tst_active->name, zox_tst_checks);
    }
    fflush(stdout);
    fflush(stderr);
}

void zox_tst_update(ecs* world) {
    if (zox_tst_name) {
        zox_tst_start();
        zox_tst_name = NULL;
    }
    if (!zox_tst_active) {
        return;
    }
    // NOTE: zox_log_errors_count isn't atomic, it's a spam detector, not an exact count
    const uint errors = zox_log_errors_count - zox_tst_errors_start;
    if (errors > zox_tst_errors_max) {
        zox_tst_fails++;
        zox_tst_end("too many errors logged, failing fast (raise with --tst-errors <n>)");
        return;
    }
    if (zox_tst_active->ready(world) && !zox_tst_active->exits) {
        zox_tst_active->check(world);
        zox_tst_end("");
        return;
    }
    if (zox_tst_progress_used && zox_current_time - zox_tst_progress_time > zox_tst_stall_seconds * zox_tst_timescale) {
        zox_tst_fails++;
        zox_loge("[tst] stalled, no progress for [%.0fs] waiting for: %s", zox_tst_stall_seconds * zox_tst_timescale, zox_tst_waiting);
        zox_tst_end("stalled, failing fast");
        return;
    }
    if (zox_current_time - zox_tst_heartbeat_time > zox_tst_heartbeat_seconds) {
        zox_tst_heartbeat_time = zox_current_time;
        zox_log("[tst] still waiting [%.0fs] for: %s (gpu buffers [%i] freed [%i] textures [%i])", zox_current_time - zox_tst_started_time, zox_tst_waiting, zox_gpu_buffers_live, zox_gpu_buffers_freed, zox_gpu_textures_live);
    }
    if (zox_current_time > zox_tst_active->timeout * zox_tst_timescale) {
        zox_tst_fails++;
        zox_loge("[tst] timed out waiting for: %s", zox_tst_waiting);
        zox_tst_end("timed out before ready");
    }
}

// Runs on the first frame, after all modules have added their tests
void zox_tst_start() {
    for (int i = 0; i < zox_tsts_count; i++) {
        if (strcmp(zox_tsts[i].name, zox_tst_name) == 0) {
            zox_tst_active = &zox_tsts[i];
            zox_tst_errors_start = zox_log_errors_count;
            zox_tst_started_time = zox_current_time;
            zox_tst_heartbeat_time = zox_current_time;
            zox_log("[tst] running [%s], timeout [%.0fs]",
                zox_tst_active->name,
                zox_tst_active->timeout * zox_tst_timescale);
            return;
        }
    }
    if (strcmp(zox_tst_name, "list") != 0) {
        zox_loge("[tst] unknown test [%s]", zox_tst_name);
        zox_exit_code = 1;
    }
    // NOTE: bsh/tst.sh parses "[tst] test: <name>", bsh/game_tests/run.sh "[tst] game: <name>"
    for (int i = 0; i < zox_tsts_count; i++) {
        zox_log("[tst] %s: %s", zox_tsts[i].game ? "game" : "test", zox_tsts[i].name);
    }
    fflush(stdout);
    zox_sample_write(); // ZOX_SAMPLE, _exit skips atexit
    _exit(zox_exit_code);
}

// Runs the active test and the frame profiler, at the end of each frame
//  - immediate: a test's checks see their changes straight away
//  - disabled unless --tst or --profile, so games have no merge for it
// the frame's start, for the profiler, main thread in the first op (no merge of its own)
void zox_tst_frame_begin_system(iter* it) {
    zox_sys_on_begin();
    (void) it;
    zox_tst_profile_frame_start = get_time_ms();
    zox_sys_on_end();
} zoxd_system(zox_tst_frame_begin_system);

void zox_tst_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world2();
    zox_tst_update(world);
    zox_profile_update(world);
    zox_sys_on_end();
} zoxd_system(zox_tst_system);

// The test level (doc/coding_standards.md): tiny, flat, empty; tests spawn what they need into it
//  - a module adds how it shrinks (zox_tst_add_level), i.e. terrain makes the land flat and one chunk far, towns,
//      plants, block voxes and streamed npcs switch off
//  - a test asks for it: zox_tst_set_setup(name, zox_tst_level_setup, 0); it's applied at boot, after the terminal
//      arguments (tst.sh's --tiny would set the terrain's size over it)
typedef void (*zox_tst_level_fun)();
#define zox_tst_level_max 32
zox_tst_level_fun zox_tst_level_funs[zox_tst_level_max];
int zox_tst_level_count = 0;
byte zox_tst_level = 0;

void zox_tst_add_level(zox_tst_level_fun fun) {
    if (zox_tst_level_count < zox_tst_level_max) {
        zox_tst_level_funs[zox_tst_level_count++] = fun;
    }
}

// a test's player character in the void, no game started (zox_tst_set_setup(name, zox_tst_void_setup, 1)): its
//  zox_tst_player_spawn_ready spawns it there
void zox_tst_void_setup() {
    zox_tst_void = 1;
}

void zox_tst_level_setup() {
    zox_tst_level = 1;
}

void zox_tst_level_boot(ecs* world, entity app) {
    (void) world;
    (void) app;
    if (!zox_tst_level) {
        return;
    }
    for (int i = 0; i < zox_tst_level_count; i++) {
        zox_tst_level_funs[i]();
    }
    zox_log("+ [tst] the test level: [%i] modules shrunk", zox_tst_level_count);
}

void process_arguments_tst(ecs* world, char* args[], int count) {
    for (int i = 1; i < count; i++) {
        if (strcmp(args[i], "--profile-ms") == 0 && i + 1 < count) {
            zox_profile_spike_ms = atof(args[i + 1]);
        }
        if (strcmp(args[i], "--profile") == 0) {
            zox_profile_spikes = 1;
            zox_log("+ profiling, frames over [%.0fms] are logged with their slowest systems", zox_profile_spike_ms);
        }
    }
    for (int i = 1; i < count - 1; i++) {
        if (strcmp(args[i], "--tst") == 0) {
            zox_tst_name = args[i + 1];
            zox_tst_testing = 1;
            zox_tst_gameplay = 0;
            // tests are registered by now (module imports), setup runs before boot
            for (int j = 0; j < zox_tsts_count; j++) {
                if (strcmp(zox_tsts[j].name, zox_tst_name) == 0) {
                    zox_tst_menus = zox_tsts[j].menus;
                    zox_tst_gameplay = zox_tsts[j].game;
                    if (zox_tsts[j].setup) {
                        zox_tsts[j].setup();
                    }
                }
            }
            // every log line is flushed (so a crash doesn't lose the end of the log) from main's first line, --tst
        } else if (strcmp(args[i], "--tst-errors") == 0 && i + 1 < count) {
            zox_tst_errors_max = (uint) atoi(args[i + 1]);
        } else if (strcmp(args[i], "--tst-timescale") == 0 && i + 1 < count) {
            zox_tst_timescale = atof(args[i + 1]);
        }
    }
    for (int i = 1; i < count; i++) {
        if (strcmp(args[i], "--nouis") == 0) {
            // no labels or healthbars over characters, to compare (tst perf_fly)
            const char* names[2] = { "character_name_labels_system", "healthbar_spawner_system" };
            for (byte j = 0; j < 2; j++) {
                entity system = 0;
                ecs_iter_t sit = ecs_each_id(world, EcsSystem);
                while (ecs_each_next(&sit)) {
                    for (int k = 0; k < sit.count; k++) {
                        const char* n = ecs_get_name(world, sit.entities[k]);
                        if (n && !strcmp(n, names[j])) system = sit.entities[k];
                    }
                }
                if (system) {
                    ecs_enable(world, system, false);
                }
                zox_log("+ [nouis] [%s] [%s]", names[j], system ? "disabled" : "not found");
            }
        }
    }
    if (zox_tst_name || zox_profile_spikes) {
        ecs_enable(world, ecs_id(zox_tst_system), true);
        ecs_enable(world, ecs_id(zox_tst_frame_begin_system), true);
    }
}

// module tests below core (the "_" module), registered here as they can't see the harness
#ifdef zox_tests
#include "../collections/tst/_.c"
#include "../flecs/tst/_.c"
#include "../maths/tst/_.c"
#include "binary_size.c"  // after zox_tst_check
#endif


void initialize_tst(ecs* world) {
#ifdef zox_tests
    zox_tsts_collections(world);
    zox_tsts_maths();
    zox_tst_add("binary_size", zox_tst_binary_size_ready, zox_tst_binary_size_check, 30);
#endif
    add_hook_terminal_command(process_arguments_tst);
    add_hook_on_boot(zox_tst_level_boot);
    zox_system_immediate(
        zox_tst_system,
        zoxp_dbg_end,
        0
    );
    zox_system_1(
        zox_tst_frame_begin_system,
        zoxp_dbg_begin,
        0
    );
    ecs_enable(world, ecs_id(zox_tst_system), false);
    ecs_enable(world, ecs_id(zox_tst_frame_begin_system), false);
    zox_system_times_ignore = ecs_id(zox_tst_system);
}
