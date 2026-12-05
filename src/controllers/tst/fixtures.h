#pragma once

// the player fixture, defined in controllers/tst (it spawns the player): tests in lower modules wait on the player the
//  game spawns through these, so they live beside what they check (doc/coding_standards.md Test Placement)
byte zox_tst_player_spawn_ready(ecs* world);    // 1 once the player's character stands in the terrain
entity zox_tst_player_character(ecs* world);    // the player's character, 0 if none
// a world without a player (controllers/tst/world_only.c): a realm of its own and its terrain, 0 until generated
entity zox_tst_world_ready(ecs* world);
void zox_tst_world_setup();
extern entity zox_tst_world_realm;
extern entity zox_tst_world_terrain;
void zox_tst_void_setup(void);
