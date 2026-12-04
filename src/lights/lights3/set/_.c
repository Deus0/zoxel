// NOTE: These 'distances' can be very random, since propogation happens in many ways... so theyre more like algorithm limiters... - can remove if the rules are good to not break
byte zox_lighting = 1;
// #include "lights.c"
byte sunlight = 255;        // full sunlight
byte zox_debug_lights = 0;
byte darklight = 16;        // min light
// NOTE: Hello Darkness my old friend!
byte light_air_decay = 32; // 32;
byte light_water_decay = 24;    // a sunbeam's light lost in each liquid block it passes (doc/tech/water.md)
byte light_propogation_distance = 12;
byte darklight_propogation_distance = 64;  // just keep going?
byte zox_is_log_lighting = 0;
byte zox_is_log_lighting_light = 0;
byte zox_is_log_lighting_remove = 0;
byte zox_is_log_lighting_dark = 0;
byte zox_is_log_lighting_place = 0;
byte zox_disable_low_res_lights = 0;
byte zox_disable_flood_fill = 0;
byte zox_no_emitters = 0;       // emitters (glow stones, lamps) don't light (--noemitters): what their light costs
// light updates done since boot, to compare runs (tst perf_stream): flood steps (a voxel lit and its sides) and dark
//  steps (one dark update), added once a system run
uint light_flood_steps = 0;
uint light_dark_steps = 0;
uint light_emitter_queued = 0;     // emitter light queued (an emitter's sides lit)

// Worker budgets replace fixed per-call counts, which starved queued relights and distant sunlight (chunk_mesh_flicker).
// Flooding and sunbeams differ: a tighter beam cap left far chunks dark for hundreds of frames.
#define zox_light_flood_budget_ms 2.0
#define zox_light_beam_budget_ms 3.0
