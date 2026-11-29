# Full test run results

## 2026-11-29

Ran `bash bsh/tst.sh all` on Windows at commit `7035554a0`, with the working tree's uncommitted changes (since
committed). **521 of 550 tests passed and 29 failed.** System lint and both build checks passed.
The full run took **61 min 42 s**, including the debug build (~45 s).
Tests' own logs add up to **53.1 min** over 548 tests, up from 49 min over 431 on 2026-11-26.

| A test takes | Tests | Minutes |
|---|---:|---:|
| under 1s | 241 | 2.3 |
| 1-3s | 73 | 2.0 |
| 3-5s | 30 | 1.9 |
| 5-10s | 74 | 9.8 |
| 10-20s | 112 | 25.0 |
| over 20s | 18 | 12.1 |

`Seconds` is measured the same way as on 2026-11-26: from the first to the last timestamped line in the test's game
log, game startup included. `Wall` is tst.sh's time for the test (`tst/results.tsv`). It also includes
starting and closing the process, about 0.8 s a test, 7.4 min over the run.

### Failures

- `item_split` (90.02 s), timed out before ready. Log `tst/item_split_failed_172937.log`.
- `resume_no_punch` (90.02 s), timed out before ready. Log `tst/resume_no_punch_failed_173108.log`.
- `end_game_cleanup` (48.88 s), 3 of 15 checks failed. Log `tst/end_game_cleanup_failed_165823.log`.
- `lod_swap` (29.70 s), 1 of 3 checks failed. Log `tst/lod_swap_failed_164525.log`.
- `lod_light_flash` (26.51 s), 1 of 7 checks failed. Log `tst/lod_light_flash_failed_164749.log`.
- `place_hit` (20.49 s), 3 of 5 checks failed. Log `tst/place_hit_failed_170905.log`.
- `navigator` (14.97 s), 1 of 8 checks failed. Log `tst/navigator_failed_170206.log`.
- `walk_bob` (13.40 s), 1 of 3 checks failed. Log `tst/walk_bob_failed_172419.log`.
- `block_vox_hits` (13.13 s), 17 of 37 checks failed. Log `tst/block_vox_hits_failed_172035.log`.
- `xr_body` (11.60 s), 3 of 27 checks failed. Log `tst/xr_body_failed_173302.log`.
- `coop_homes` (11.29 s), 1 of 6 checks failed. Log `tst/coop_homes_failed_165934.log`.
- `physics_turn` (11.23 s), 1 of 7 checks failed. Log `tst/physics_turn_failed_172444.log`.
- `furniture_rotation` (8.93 s), 1 of 27 checks failed. Log `tst/furniture_rotation_failed_172044.log`.
- `xr_lean` (7.40 s), 3 of 15 checks failed. Log `tst/xr_lean_failed_173325.log`.
- `xr_play` (6.78 s), 1 of 19 checks failed. Log `tst/xr_play_failed_173248.log`.
- `block_activate` (4.19 s), 2 of 10 checks failed. Log `tst/block_activate_failed_171430.log`.
- `vox_instances_stress` (3.90 s), 4 of 8 checks failed. Log `tst/vox_instances_stress_failed_171237.log`.
- `water_border_flow` (3.03 s), 1 of 9 checks failed. Log `tst/water_border_flow_failed_164417.log`.
- `glow_view` (2.98 s), 1 of 6 checks failed. Log `tst/glow_view_failed_163941.log`.
- `poly_character` (2.86 s), segfault. Log `tst/poly_character_failed_165658.log`.
- `window_resize_layout` (1.98 s), 1 of 180 checks failed. Log `tst/window_resize_layout_failed_163824.log`.
- `hdr_output` (1.50 s), 2 of 9 checks failed. Log `tst/hdr_output_failed_163841.log`.
- `hdr_output_switch` (1.49 s), 2 of 9 checks failed. Log `tst/hdr_output_switch_failed_163839.log`.
- `gpu_restore` (1.21 s), 1 of 34 checks failed. Log `tst/gpu_restore_failed_163640.log`.
- `options_resize` (1.03 s), 2 of 13 checks failed. Log `tst/options_resize_failed_170058.log`.
- `scroll_wheel` (1.01 s), 1 of 17 checks failed. Log `tst/scroll_wheel_failed_170041.log`.
- `files_move` (0.68 s), 2 of 3 checks failed. Log `tst/files_move_failed_173216.log`.
- `camera_downscale` (0.64 s), crashed in the nvidia gl driver after gl was called off the main thread. Log `tst/camera_downscale_failed_163613.log`.
- `camera_viewport_spawn` (0.61 s), crashed in the nvidia gl driver. Log `tst/camera_viewport_spawn_failed_163609.log`.

### Per-test timings

Sorted by duration, longest first. Lint timings are tst.sh's wall time.

| Test | Seconds | Wall | Result |
| --- | ---: | ---: | --- |
| `item_split` | 90.02 | 90.68 | Fail |
| `resume_no_punch` | 90.02 | 91.03 | Fail |
| `block_break_player` | 70.76 | 71.36 | Pass |
| `npcs_after_load` | 53.57 | 54.70 | Pass |
| `end_game_cleanup` | 48.88 | 49.63 | Fail |
| `stream_npcs` | 48.59 | 49.73 | Pass |
| `grass_overlap` | 37.54 | 38.70 | Pass |
| `coop_respawn_navigator` | 35.81 | 36.39 | Pass |
| `bed_respawn` | 31.65 | 32.63 | Pass |
| `perf_fly` | 31.07 | 32.29 | Pass |
| `lod_swap` | 29.70 | 30.73 | Fail |
| `lint_builds` | 28.62 | 28.62 | Pass |
| `lod_light_flash` | 26.51 | 27.26 | Fail |
| `coop_respawn` | 25.13 | 25.54 | Pass |
| `player_respawn` | 24.56 | 25.66 | Pass |
| `chunk_mesh_flicker` | 22.23 | 23.02 | Pass |
| `quest_dialogue` | 21.83 | 22.87 | Pass |
| `stream_seams` | 20.50 | 21.11 | Pass |
| `place_hit` | 20.49 | 21.34 | Fail |
| `game_log` | 19.56 | 20.25 | Pass |
| `shoot_burn` | 19.40 | 19.89 | Pass |
| `coop_navigator` | 19.25 | 19.86 | Pass |
| `character_light` | 18.79 | 20.04 | Pass |
| `feet_planted` | 18.25 | 18.87 | Pass |
| `swing_motion` | 18.13 | 18.69 | Pass |
| `menu_flow` | 18.01 | 19.44 | Pass |
| `network_pair` | 17.83 | 18.79 | Pass |
| `swim` | 17.79 | 18.76 | Pass |
| `perf_idle` | 17.56 | 18.33 | Pass |
| `town_view` | 17.23 | 18.15 | Pass |
| `navigator_inventory` | 16.92 | 17.53 | Pass |
| `humanoid_leak` | 16.89 | 17.94 | Pass |
| `monster_leak` | 16.87 | 17.99 | Pass |
| `block_crack_textured` | 16.73 | 17.61 | Pass |
| `bed_sleep` | 16.71 | 17.83 | Pass |
| `screenshot` | 16.61 | 18.05 | Pass |
| `tables_stream` | 16.28 | 17.08 | Pass |
| `water_flow` | 16.23 | 17.29 | Pass |
| `gpu_restore_game` | 15.83 | 16.33 | Pass |
| `block_break_streaming` | 15.65 | 16.30 | Pass |
| `gravity_cube_vode` | 15.56 | 16.63 | Pass |
| `coop_map_markers` | 15.54 | 16.59 | Pass |
| `head_camera` | 15.52 | 16.50 | Pass |
| `coop_continue` | 15.35 | 15.73 | Pass |
| `guard_steady` | 15.16 | 16.11 | Pass |
| `navigator` | 14.97 | 15.91 | Fail |
| `split_screen_game` | 14.90 | 16.02 | Pass |
| `coop_join_continue` | 14.76 | 15.81 | Pass |
| `eat_swing` | 14.75 | 15.52 | Pass |
| `third_person_inputs` | 14.70 | 15.41 | Pass |
| `block_health` | 14.64 | 15.22 | Pass |
| `home_glow` | 14.58 | 15.76 | Pass |
| `npc_leash` | 14.55 | 15.56 | Pass |
| `town_furniture` | 14.48 | 15.66 | Pass |
| `statbars_hide` | 14.44 | 15.29 | Pass |
| `move_feel` | 14.40 | 15.20 | Pass |
| `npc_flee_hurt` | 14.09 | 14.74 | Pass |
| `xr_stick` | 14.06 | 15.12 | Pass |
| `music_crossfade` | 13.99 | 14.58 | Pass |
| `continue_game` | 13.84 | 14.67 | Pass |
| `spawn_particles` | 13.77 | 14.60 | Pass |
| `arms_in_step` | 13.69 | 14.59 | Pass |
| `gamepad_reconnect_keyboard` | 13.66 | 14.64 | Pass |
| `dialogue_aim` | 13.61 | 14.23 | Pass |
| `perf_terrain` | 13.51 | 14.27 | Pass |
| `walk_bob` | 13.40 | 13.93 | Fail |
| `castbar` | 13.30 | 14.20 | Pass |
| `lamp_light` | 13.30 | 14.53 | Pass |
| `walk_views` | 13.23 | 13.68 | Pass |
| `block_vox_hits` | 13.13 | 14.05 | Fail |
| `perf_stream` | 13.07 | 13.71 | Pass |
| `town_maps_empty` | 13.07 | 13.95 | Pass |
| `punch_views` | 13.03 | 13.53 | Pass |
| `punch_wind_up` | 12.98 | 13.97 | Pass |
| `bone_rebuild` | 12.80 | 13.47 | Pass |
| `door_sky` | 12.74 | 13.75 | Pass |
| `glow_light` | 12.71 | 13.61 | Pass |
| `highways` | 12.69 | 13.26 | Pass |
| `action_wheel` | 12.52 | 13.36 | Pass |
| `clothes` | 12.51 | 13.13 | Pass |
| `block_vox_lights` | 12.45 | 13.38 | Pass |
| `slime_pounce` | 12.42 | 13.49 | Pass |
| `realm_pause` | 12.37 | 13.11 | Pass |
| `crouch` | 12.35 | 12.92 | Pass |
| `slime_tentacle_wall` | 12.24 | 13.35 | Pass |
| `home_foundations` | 12.21 | 12.84 | Pass |
| `sky_clouds` | 12.15 | 13.12 | Pass |
| `underwater` | 12.11 | 13.14 | Pass |
| `region_zones` | 12.09 | 12.71 | Pass |
| `split_screen_huds` | 12.09 | 12.83 | Pass |
| `map_pixel` | 12.06 | 12.65 | Pass |
| `furniture_place` | 12.05 | 12.94 | Pass |
| `glow_relight` | 12.01 | 12.66 | Pass |
| `network_voxels` | 12.00 | 13.06 | Pass |
| `ui3_overlap` | 11.92 | 12.93 | Pass |
| `npc_attacks` | 11.78 | 12.91 | Pass |
| `auto_jump` | 11.77 | 12.93 | Pass |
| `player_states` | 11.75 | 12.63 | Pass |
| `all_items` | 11.74 | 12.88 | Pass |
| `network_host_game` | 11.67 | 12.55 | Pass |
| `doors` | 11.61 | 12.63 | Pass |
| `xr_body` | 11.60 | 12.43 | Fail |
| `aura_poison` | 11.36 | 12.46 | Pass |
| `coop_homes` | 11.29 | 12.53 | Fail |
| `block_crack_light` | 11.28 | 12.26 | Pass |
| `physics_turn` | 11.23 | 12.07 | Fail |
| `mirror_hat` | 11.22 | 11.75 | Pass |
| `town_enter` | 11.14 | 11.79 | Pass |
| `home_roofs` | 11.05 | 12.15 | Pass |
| `slime_tentacle` | 10.98 | 12.09 | Pass |
| `arm_reach` | 10.97 | 12.10 | Pass |
| `sky_blend` | 10.92 | 11.83 | Pass |
| `held_block` | 10.80 | 11.51 | Pass |
| `pipeline_syncs` | 10.80 | 11.67 | Pass |
| `xr_continue` | 10.69 | 11.64 | Pass |
| `xr_navigator` | 10.69 | 11.52 | Pass |
| `door_light` | 10.68 | 11.38 | Pass |
| `held_item` | 10.64 | 11.13 | Pass |
| `coop_gamepad_reconnect` | 10.62 | 11.47 | Pass |
| `dig_light` | 10.61 | 11.43 | Pass |
| `coop_streamers` | 10.48 | 11.31 | Pass |
| `vegetation_chunks` | 10.47 | 11.33 | Pass |
| `touch_play` | 10.39 | 11.44 | Pass |
| `game_states` | 10.37 | 11.21 | Pass |
| `move_feel_10fps` | 10.33 | 11.01 | Pass |
| `guard_pitch` | 10.25 | 11.40 | Pass |
| `coop_pause` | 10.22 | 10.93 | Pass |
| `oil_flow` | 10.11 | 10.65 | Pass |
| `ui3_occlusion` | 10.11 | 10.93 | Pass |
| `id_window` | 10.07 | 11.14 | Pass |
| `window_toggle` | 10.00 | 10.58 | Pass |
| `coop_billboards` | 9.99 | 10.68 | Pass |
| `tooltip_flick` | 9.98 | 10.52 | Pass |
| `split_screen` | 9.95 | 10.78 | Pass |
| `network_join_game` | 9.86 | 10.48 | Pass |
| `touch_actions` | 9.82 | 10.43 | Pass |
| `block_table` | 9.78 | 10.79 | Pass |
| `xr_reach` | 9.77 | 10.68 | Pass |
| `sky_day` | 9.72 | 10.93 | Pass |
| `find_quest` | 9.71 | 10.31 | Pass |
| `load_lids` | 9.70 | 10.28 | Pass |
| `biome_map` | 9.69 | 10.35 | Pass |
| `quest_marker` | 9.68 | 10.79 | Pass |
| `lod_flyby` | 9.67 | 10.52 | Pass |
| `lod_chunk_lights` | 9.65 | 10.16 | Pass |
| `particles_render` | 9.63 | 10.33 | Pass |
| `terrain_render` | 9.55 | 10.75 | Pass |
| `town_maps` | 9.50 | 10.46 | Pass |
| `two_streamers` | 9.43 | 9.91 | Pass |
| `region_population` | 9.38 | 10.22 | Pass |
| `door_rays` | 9.36 | 10.26 | Pass |
| `quest_log_tracked` | 9.32 | 9.92 | Pass |
| `player_spawn` | 9.30 | 10.26 | Pass |
| `coop_skybox` | 8.93 | 9.38 | Pass |
| `furniture_rotation` | 8.93 | 9.48 | Fail |
| `coop_block_crack` | 8.82 | 9.45 | Pass |
| `npc_skill_switch` | 8.72 | 9.57 | Pass |
| `town_homes` | 8.70 | 9.41 | Pass |
| `block_break` | 8.58 | 9.38 | Pass |
| `coop_saves` | 8.57 | 9.70 | Pass |
| `bed_wake_pad` | 8.54 | 9.41 | Pass |
| `step_gap` | 8.42 | 9.28 | Pass |
| `footsteps` | 8.36 | 9.12 | Pass |
| `navigator_grid` | 8.34 | 9.43 | Pass |
| `monster_sight` | 8.26 | 9.31 | Pass |
| `xr_look_down` | 7.96 | 9.21 | Pass |
| `villager_guard` | 7.94 | 8.31 | Pass |
| `sea_level` | 7.93 | 8.60 | Pass |
| `body_weights` | 7.90 | 8.79 | Pass |
| `body_poses` | 7.89 | 8.80 | Pass |
| `ik_poses` | 7.87 | 8.47 | Pass |
| `punch_motion` | 7.82 | 8.93 | Pass |
| `water_splash` | 7.81 | 8.20 | Pass |
| `gravity_flip` | 7.65 | 8.40 | Pass |
| `held_view` | 7.59 | 8.24 | Pass |
| `ui_leaks` | 7.47 | 8.36 | Pass |
| `place_glance` | 7.46 | 7.99 | Pass |
| `xr_lean` | 7.40 | 8.06 | Fail |
| `parts` | 7.37 | 8.37 | Pass |
| `lakes` | 7.30 | 7.81 | Pass |
| `doorway` | 7.23 | 7.93 | Pass |
| `body_views` | 7.09 | 8.14 | Pass |
| `tooltips` | 7.09 | 7.59 | Pass |
| `xr_actions` | 6.93 | 7.95 | Pass |
| `gravity_cube` | 6.85 | 7.80 | Pass |
| `xr_frustum` | 6.81 | 8.07 | Pass |
| `xr_play` | 6.78 | 7.52 | Fail |
| `free_roam_pose` | 6.76 | 7.39 | Pass |
| `exit_game` | 6.57 | 7.33 | Pass |
| `gpu_light_stress` | 6.49 | 6.96 | Pass |
| `gpu_mesh_views` | 6.49 | 7.73 | Pass |
| `outline_views` | 6.26 | 7.03 | Pass |
| `pickup_pop` | 6.26 | 7.26 | Pass |
| `xr_grip` | 6.17 | 7.14 | Pass |
| `npc_stats` | 5.92 | 7.04 | Pass |
| `tilemap` | 5.88 | 6.44 | Pass |
| `terrain_meshing_view` | 5.76 | 6.36 | Pass |
| `bite_hitch` | 5.72 | 6.42 | Pass |
| `icon_bake` | 5.71 | 6.39 | Pass |
| `lamp_views` | 5.64 | 6.30 | Pass |
| `water_block` | 5.64 | 6.44 | Pass |
| `npc_glance` | 5.32 | 5.93 | Pass |
| `place_mesh` | 5.27 | 6.08 | Pass |
| `quest_tracking` | 5.21 | 5.54 | Pass |
| `vox_instance_render` | 5.09 | 5.81 | Pass |
| `terrain_gpu_mesh` | 4.79 | 5.72 | Pass |
| `poly_views` | 4.60 | 5.51 | Pass |
| `door_glow` | 4.56 | 5.21 | Pass |
| `sealed_dark` | 4.55 | 5.51 | Pass |
| `glow_views` | 4.53 | 5.01 | Pass |
| `stream_unload` | 4.52 | 5.66 | Pass |
| `sealed_dark_top` | 4.44 | 5.08 | Pass |
| `item_sizes` | 4.38 | 5.06 | Pass |
| `water_border_lod` | 4.38 | 4.98 | Pass |
| `door_save` | 4.33 | 4.90 | Pass |
| `ground_removed` | 4.28 | 5.23 | Pass |
| `furniture_fillers` | 4.24 | 5.16 | Pass |
| `block_activate` | 4.19 | 5.20 | Fail |
| `block_data_queue` | 4.19 | 4.54 | Pass |
| `generated_dark` | 4.12 | 4.58 | Pass |
| `slime_view` | 4.06 | 5.27 | Pass |
| `vox_instances_stress` | 3.90 | 4.75 | Fail |
| `chest_weights` | 3.65 | 4.52 | Pass |
| `instance_views` | 3.62 | 4.48 | Pass |
| `model_views` | 3.61 | 4.14 | Pass |
| `npc_quests` | 3.55 | 4.77 | Pass |
| `aura_particles` | 3.52 | 4.53 | Pass |
| `poly_walk` | 3.43 | 4.18 | Pass |
| `water_border_late` | 3.16 | 3.84 | Pass |
| `water_light` | 3.13 | 3.76 | Pass |
| `model_shapes` | 3.07 | 4.19 | Pass |
| `perf_meshing` | 3.07 | 3.72 | Pass |
| `water_border_flow` | 3.03 | 3.95 | Fail |
| `water_border` | 3.01 | 3.63 | Pass |
| `skeleton_render` | 3.00 | 3.94 | Pass |
| `glow_view` | 2.98 | 3.83 | Fail |
| `music_theme` | 2.98 | 3.68 | Pass |
| `chunk_uvs` | 2.96 | 3.84 | Pass |
| `npc_speed` | 2.95 | 3.96 | Pass |
| `body_drops` | 2.91 | 4.02 | Pass |
| `hit_sound_links` | 2.90 | 3.94 | Pass |
| `block_sides` | 2.88 | 3.68 | Pass |
| `poly_character` | 2.86 | 3.82 | Fail |
| `npc_skeletons` | 2.85 | 4.09 | Pass |
| `block_frames` | 2.83 | 3.82 | Pass |
| `water_tile` | 2.80 | 3.72 | Pass |
| `exit_menu` | 2.60 | 3.95 | Pass |
| `sound_balance` | 2.56 | 2.93 | Pass |
| `flecs_event_scaling` | 2.49 | 3.39 | Pass |
| `music_compose` | 2.19 | 2.87 | Pass |
| `physics3_gravity` | 2.18 | 3.45 | Pass |
| `editor_realm` | 2.08 | 3.13 | Pass |
| `zoxel_solar` | 2.01 | 2.59 | Pass |
| `window_resize_layout` | 1.98 | 2.42 | Fail |
| `music_timing` | 1.96 | 2.46 | Pass |
| `poly_walk_30fps` | 1.95 | 2.97 | Pass |
| `xr_options` | 1.93 | 2.57 | Pass |
| `terrain_ledges_x` | 1.68 | 2.06 | Pass |
| `terrain_ledges` | 1.67 | 2.37 | Pass |
| `xr_sim_eyes` | 1.67 | 2.60 | Pass |
| `taskbar_lifecycle` | 1.63 | 2.57 | Pass |
| `particle_lifetime` | 1.59 | 2.70 | Pass |
| `sound_trigger` | 1.52 | 2.41 | Pass |
| `boot_menu` | 1.51 | 1.93 | Pass |
| `hdr_bloom` | 1.51 | 2.52 | Pass |
| `hdr_output` | 1.50 | 2.49 | Fail |
| `hdr_target` | 1.50 | 2.40 | Pass |
| `hdr_viewport_bloom` | 1.50 | 1.90 | Pass |
| `hdr_output_switch` | 1.49 | 1.96 | Fail |
| `terrain_collisions_x` | 1.46 | 2.46 | Pass |
| `physics3_rotation` | 1.45 | 2.38 | Pass |
| `ui_layout` | 1.45 | 1.95 | Pass |
| `eyelids` | 1.44 | 1.97 | Pass |
| `terrain_collisions` | 1.43 | 2.31 | Pass |
| `terrain_collisions_up` | 1.40 | 1.94 | Pass |
| `editor` | 1.39 | 1.97 | Pass |
| `terrain_collisions_z` | 1.39 | 2.49 | Pass |
| `lit_mesh` | 1.38 | 2.37 | Pass |
| `options_tabs` | 1.27 | 1.76 | Pass |
| `physics3_rotation_30fps` | 1.26 | 1.98 | Pass |
| `gravity_cube_model` | 1.25 | 1.81 | Pass |
| `physics3_perf` | 1.23 | 2.34 | Pass |
| `tooltip_blink` | 1.23 | 1.91 | Pass |
| `physics2_perf` | 1.22 | 1.85 | Pass |
| `gpu_restore` | 1.21 | 1.80 | Fail |
| `mouse_click` | 1.18 | 1.84 | Pass |
| `text_order` | 1.17 | 1.86 | Pass |
| `title_icon` | 1.15 | 1.89 | Pass |
| `network_reliable_resend` | 1.14 | 1.95 | Pass |
| `poly_slope` | 1.13 | 1.74 | Pass |
| `ui_scale` | 1.12 | 1.76 | Pass |
| `terrain_ledges_30fps` | 1.11 | 1.74 | Pass |
| `physics2_motion` | 1.10 | 2.08 | Pass |
| `physics3_rolling_gravity` | 1.09 | 1.73 | Pass |
| `sound_instruments` | 1.09 | 2.05 | Pass |
| `lines_spawn` | 1.08 | 1.96 | Pass |
| `options_disabled` | 1.08 | 1.96 | Pass |
| `physics2_rotation` | 1.08 | 2.17 | Pass |
| `physics3_motion` | 1.08 | 1.69 | Pass |
| `xr_menu` | 1.08 | 1.98 | Pass |
| `load_games` | 1.04 | 1.69 | Pass |
| `network_menu_rooms` | 1.04 | 1.95 | Pass |
| `network_discover` | 1.03 | 2.09 | Pass |
| `options_resize` | 1.03 | 1.96 | Fail |
| `particle_glow` | 1.02 | 1.71 | Pass |
| `poly_walk_10fps` | 1.02 | 1.92 | Pass |
| `scroll_wheel` | 1.01 | 1.90 | Fail |
| `window_stack_input` | 1.00 | 2.04 | Pass |
| `network_body_follow` | 0.96 | 1.92 | Pass |
| `terrain_collisions_30fps` | 0.96 | 1.88 | Pass |
| `list_order` | 0.92 | 1.86 | Pass |
| `options_toggle` | 0.92 | 1.92 | Pass |
| `scrollview_overlap` | 0.92 | 1.88 | Pass |
| `window_docks` | 0.91 | 1.86 | Pass |
| `hierarchy_roots` | 0.90 | 1.96 | Pass |
| `inspector_shrink` | 0.90 | 1.94 | Pass |
| `canvas_resize_input` | 0.86 | 1.89 | Pass |
| `font_glyphs_fill` | 0.85 | 1.75 | Pass |
| `physics3_rolling_gravity_30fps` | 0.85 | 2.10 | Pass |
| `realm_name_input` | 0.84 | 1.96 | Pass |
| `physics3_motion_30fps` | 0.83 | 1.80 | Pass |
| `furniture_models` | 0.81 | 2.58 | Pass |
| `physics2_motion_30fps` | 0.81 | 1.72 | Pass |
| `physics2_rotation_30fps` | 0.81 | 1.79 | Pass |
| `hierarchy_spawned` | 0.80 | 1.92 | Pass |
| `physics3_gravity_30fps` | 0.80 | 2.17 | Pass |
| `editor_menubar` | 0.79 | 2.12 | Pass |
| `shared_canvas_input` | 0.78 | 1.70 | Pass |
| `poly_land` | 0.76 | 1.93 | Pass |
| `tween_end` | 0.76 | 1.89 | Pass |
| `hierarchy_search` | 0.75 | 2.20 | Pass |
| `input_focus_lifecycle` | 0.75 | 1.74 | Pass |
| `dialogue_resize` | 0.74 | 1.95 | Pass |
| `inspector_tooltip` | 0.74 | 1.93 | Pass |
| `day_night` | 0.73 | 1.81 | Pass |
| `hierarchy_fold` | 0.73 | 2.18 | Pass |
| `physics3_rotation_10fps` | 0.73 | 1.82 | Pass |
| `terrain_ledges_10fps` | 0.73 | 1.82 | Pass |
| `font_glyphs` | 0.72 | 1.93 | Pass |
| `window_resize` | 0.72 | 1.12 | Pass |
| `mouse_leave` | 0.69 | 1.79 | Pass |
| `sdl_resize` | 0.69 | 1.76 | Pass |
| `window_search` | 0.69 | 1.17 | Pass |
| `camera_filter` | 0.68 | 1.83 | Pass |
| `files_move` | 0.68 | 1.78 | Fail |
| `gpu_mesh` | 0.68 | 1.82 | Pass |
| `hdr_output_screen` | 0.68 | 1.60 | Pass |
| `physics3_rolling_gravity_10fps` | 0.67 | 1.53 | Pass |
| `terrain_collisions_10fps` | 0.67 | 1.99 | Pass |
| `window_past_edge` | 0.67 | 1.60 | Pass |
| `block_table_remap` | 0.66 | 1.23 | Pass |
| `lint_systems` | 0.66 | 0.66 | Pass |
| `node_graphs` | 0.66 | 1.73 | Pass |
| `particle2_motion` | 0.66 | 1.74 | Pass |
| `file_window_resources` | 0.65 | 1.11 | Pass |
| `list_layout` | 0.65 | 1.10 | Pass |
| `tooltip_gone` | 0.65 | 1.51 | Pass |
| `camera_downscale` | 0.64 | 1.77 | Fail |
| `physics3_motion_10fps` | 0.64 | 1.21 | Pass |
| `poly_land_30fps` | 0.64 | 1.10 | Pass |
| `realm_info` | 0.64 | 1.71 | Pass |
| `scroll_mask` | 0.64 | 1.87 | Pass |
| `sdl_touch` | 0.64 | 1.09 | Pass |
| `ui_mask` | 0.64 | 1.11 | Pass |
| `window_grid_resize` | 0.64 | 1.72 | Pass |
| `dropdown` | 0.63 | 1.78 | Pass |
| `files_search` | 0.63 | 1.72 | Pass |
| `hierarchy_prefabs` | 0.63 | 1.63 | Pass |
| `physics3_gravity_10fps` | 0.63 | 1.66 | Pass |
| `scroll_corner` | 0.63 | 1.72 | Pass |
| `scroll_track` | 0.63 | 1.70 | Pass |
| `sdl_window_mode` | 0.63 | 1.71 | Pass |
| `sdl_window_restore` | 0.63 | 1.70 | Pass |
| `settings_apply` | 0.63 | 1.09 | Pass |
| `slider_drag` | 0.63 | 1.62 | Pass |
| `colored_parent_shell` | 0.62 | 1.27 | Pass |
| `hierarchy_big` | 0.62 | 1.84 | Pass |
| `physics2_rotation_10fps` | 0.62 | 1.86 | Pass |
| `window_title_fit` | 0.62 | 1.75 | Pass |
| `biome_heights` | 0.61 | 1.67 | Pass |
| `camera_viewport_spawn` | 0.61 | 1.98 | Fail |
| `file_window` | 0.61 | 1.76 | Pass |
| `fold_arrow` | 0.61 | 1.74 | Pass |
| `gpu_light_views` | 0.61 | 1.12 | Pass |
| `jingles` | 0.61 | 1.74 | Pass |
| `sdl_alt_tab` | 0.61 | 1.59 | Pass |
| `tooltip_back_to_back` | 0.61 | 1.23 | Pass |
| `virtual_list` | 0.61 | 1.68 | Pass |
| `colored_parent` | 0.60 | 1.19 | Pass |
| `input_field` | 0.60 | 1.80 | Pass |
| `inspector_search` | 0.60 | 1.71 | Pass |
| `menu` | 0.60 | 1.59 | Pass |
| `menubar` | 0.60 | 1.64 | Pass |
| `physics2_motion_10fps` | 0.60 | 1.65 | Pass |
| `vox_see_through` | 0.60 | 1.49 | Pass |
| `wfc` | 0.60 | 1.24 | Pass |
| `mass_delete` | 0.59 | 1.20 | Pass |
| `node_reentry` | 0.59 | 1.26 | Pass |
| `particle2_lifetime` | 0.59 | 1.32 | Pass |
| `camera_split_screen` | 0.58 | 1.05 | Pass |
| `flecs_event_costs` | 0.58 | 1.06 | Pass |
| `links_cleanup` | 0.58 | 1.09 | Pass |
| `sdl_text_input` | 0.58 | 1.75 | Pass |
| `settings_drag` | 0.58 | 1.04 | Pass |
| `settings_load` | 0.58 | 1.17 | Pass |
| `sound_formats` | 0.58 | 1.09 | Pass |
| `voice_sounds` | 0.58 | 1.27 | Pass |
| `network_room_reconnect` | 0.57 | 1.07 | Pass |
| `network_transform_relay` | 0.57 | 1.58 | Pass |
| `poly_land_10fps` | 0.57 | 0.98 | Pass |
| `euler_limits` | 0.56 | 1.24 | Pass |
| `mass_spawn` | 0.56 | 1.11 | Pass |
| `network_peer_leave` | 0.56 | 1.66 | Pass |
| `node_parallel` | 0.56 | 1.04 | Pass |
| `node_removed_choice` | 0.56 | 1.11 | Pass |
| `poly_mesh` | 0.56 | 1.30 | Pass |
| `transform_hierarchy` | 0.56 | 1.13 | Pass |
| `ui3_hidden_row_relabel` | 0.56 | 1.04 | Pass |
| `vox_import` | 0.56 | 1.58 | Pass |
| `input_field_boundaries` | 0.55 | 1.10 | Pass |
| `mesh_colors_wait` | 0.55 | 0.93 | Pass |
| `network_room_join` | 0.55 | 1.71 | Pass |
| `sdl_quit` | 0.55 | 1.05 | Pass |
| `sdl_window` | 0.55 | 1.02 | Pass |
| `town_build` | 0.55 | 1.16 | Pass |
| `chunk_sides` | 0.54 | 1.22 | Pass |
| `lines_render` | 0.54 | 0.96 | Pass |
| `network_udp_loopback` | 0.54 | 1.01 | Pass |
| `quest_tracker_text` | 0.54 | 1.16 | Pass |
| `gizmo_owner` | 0.53 | 1.00 | Pass |
| `grass_tufts` | 0.53 | 1.40 | Pass |
| `music_plays` | 0.53 | 1.28 | Pass |
| `vegetation_cover` | 0.53 | 1.15 | Pass |
| `links_api` | 0.52 | 1.23 | Pass |
| `lod_refine_border` | 0.52 | 1.19 | Pass |
| `network_packet_filter` | 0.52 | 0.96 | Pass |
| `network_udp_queue_drain` | 0.52 | 1.09 | Pass |
| `octree_flatten` | 0.52 | 1.17 | Pass |
| `settings_spawn` | 0.52 | 1.34 | Pass |
| `stick_deadzone` | 0.52 | 1.33 | Pass |
| `chunk_io` | 0.51 | 1.17 | Pass |
| `gpu_mesh_lights` | 0.51 | 1.01 | Pass |
| `lod_coarsen` | 0.51 | 1.19 | Pass |
| `region_place_prior` | 0.51 | 1.14 | Pass |
| `gpu_mesh_uvs` | 0.50 | 1.17 | Pass |
| `gpu_vox_colors` | 0.50 | 1.29 | Pass |
| `music_file` | 0.50 | 1.23 | Pass |
| `nf_cascade` | 0.50 | 1.17 | Pass |
| `spawn_queue` | 0.50 | 1.47 | Pass |
| `vox_crack` | 0.50 | 1.17 | Pass |
| `vox_mesh_grid` | 0.50 | 1.37 | Pass |
| `gpu_mesh_grow` | 0.49 | 1.04 | Pass |
| `gpu_mesh_materials` | 0.49 | 1.26 | Pass |
| `gpu_mesh_neighbours` | 0.49 | 0.96 | Pass |
| `octree_clone_move` | 0.49 | 1.13 | Pass |
| `octree_optimize` | 0.49 | 1.13 | Pass |
| `particle_burst` | 0.49 | 1.32 | Pass |
| `physics_steps` | 0.49 | 1.14 | Pass |
| `region_place` | 0.49 | 1.11 | Pass |
| `vegetation_trees` | 0.49 | 1.06 | Pass |
| `block_datas_io` | 0.48 | 1.06 | Pass |
| `camera_viewports` | 0.48 | 1.04 | Pass |
| `capsule_rebuild` | 0.48 | 1.25 | Pass |
| `colors_hsv` | 0.48 | 1.20 | Pass |
| `hashmaps` | 0.48 | 1.20 | Pass |
| `model_nodes` | 0.48 | 1.25 | Pass |
| `nf_all_deferred` | 0.48 | 1.08 | Pass |
| `nf_prefabs_deferred` | 0.48 | 1.05 | Pass |
| `population` | 0.48 | 1.21 | Pass |
| `vegetation_across` | 0.48 | 1.09 | Pass |
| `animation_alpha` | 0.47 | 1.08 | Pass |
| `binary_size` | 0.47 | 0.98 | Pass |
| `camera_projection` | 0.47 | 1.25 | Pass |
| `chunk_order` | 0.47 | 1.12 | Pass |
| `font_fill` | 0.47 | 1.20 | Pass |
| `ik_two_bone` | 0.47 | 0.98 | Pass |
| `network_room_rebind` | 0.47 | 1.03 | Pass |
| `nf_realm` | 0.47 | 1.27 | Pass |
| `octree_links` | 0.47 | 1.04 | Pass |
| `octree_queries` | 0.47 | 1.28 | Pass |
| `octree_set_get` | 0.47 | 1.25 | Pass |
| `particle_emit` | 0.47 | 1.33 | Pass |
| `poly_heights` | 0.47 | 1.00 | Pass |
| `smooth_lights` | 0.47 | 1.22 | Pass |
| `sound_voice_lifecycle` | 0.47 | 1.26 | Pass |
| `texture_lines` | 0.47 | 1.01 | Pass |
| `texture_noise` | 0.47 | 1.03 | Pass |
| `transform2_matrices` | 0.47 | 1.00 | Pass |
| `ui3_deferred_spawn` | 0.47 | 1.21 | Pass |
| `vox_materials` | 0.47 | 1.22 | Pass |
| `animation_shake` | 0.46 | 1.08 | Pass |
| `camera_frustum` | 0.46 | 0.95 | Pass |
| `camera_xr_eyes` | 0.46 | 1.07 | Pass |
| `chunk_positions` | 0.46 | 1.27 | Pass |
| `gpu_links` | 0.46 | 1.19 | Pass |
| `hit_sounds` | 0.46 | 1.06 | Pass |
| `lod_lights` | 0.46 | 1.08 | Pass |
| `maths_bounds` | 0.46 | 1.12 | Pass |
| `maths_vectors` | 0.46 | 1.05 | Pass |
| `nf_cascade_deferred` | 0.46 | 1.27 | Pass |
| `nf_dying_parent_stage` | 0.46 | 1.03 | Pass |
| `nf_realm_full` | 0.46 | 0.98 | Pass |
| `nf_realm_many` | 0.46 | 1.04 | Pass |
| `octree_basics` | 0.46 | 1.11 | Pass |
| `octree_leaks` | 0.46 | 1.06 | Pass |
| `octree_nearby` | 0.46 | 1.08 | Pass |
| `particle2_prefab` | 0.46 | 1.18 | Pass |
| `placement_box` | 0.46 | 1.43 | Pass |
| `sound_wav_decode` | 0.46 | 0.98 | Pass |
| `transform3_scale_hierarchy` | 0.46 | 1.26 | Pass |
| `tween_replace` | 0.46 | 1.07 | Pass |
| `xr_room_scale` | 0.46 | 1.14 | Pass |
| `block_vox_light_sampling` | 0.45 | 1.09 | Pass |
| `camera_free_roam` | 0.45 | 1.05 | Pass |
| `children` | 0.45 | 0.99 | Pass |
| `instance_id_reuse` | 0.45 | 1.29 | Pass |
| `maths_quaternions` | 0.45 | 1.21 | Pass |
| `mountain_vegetation` | 0.45 | 1.32 | Pass |
| `network_ip_endpoints` | 0.45 | 1.07 | Pass |
| `nf_dying_parent` | 0.45 | 1.05 | Pass |
| `nf_mixed_deferred` | 0.45 | 1.00 | Pass |
| `node_graph_cleanup` | 0.45 | 1.04 | Pass |
| `octree_debug` | 0.45 | 1.27 | Pass |
| `particle_stream` | 0.45 | 1.47 | Pass |
| `prefab_variants` | 0.45 | 1.15 | Pass |
| `third_person_moves` | 0.45 | 1.06 | Pass |
| `transform2_hierarchy` | 0.45 | 1.04 | Pass |
| `camera_look_at` | 0.44 | 1.03 | Pass |
| `camera_orthographic` | 0.44 | 0.91 | Pass |
| `capsule_maths` | 0.44 | 1.20 | Pass |
| `capsule_mesh` | 0.44 | 1.13 | Pass |
| `dark_last_step` | 0.44 | 1.03 | Pass |
| `nf_dying_grandparent` | 0.44 | 1.05 | Pass |
| `octree_reduce` | 0.44 | 1.03 | Pass |
| `sound_file_processing` | 0.44 | 1.06 | Pass |
| `sound_mixer` | 0.44 | 0.95 | Pass |
| `taskbar_icons` | 0.44 | 0.98 | Pass |
| `text_data` | 0.44 | 1.23 | Pass |
| `texture_outline` | 0.44 | 1.18 | Pass |
| `transform3_matrices` | 0.44 | 1.06 | Pass |
| `tween_curves` | 0.44 | 1.02 | Pass |
| `arrayd` | 0.43 | 0.94 | Pass |
| `camera_projection_angles` | 0.43 | 1.02 | Pass |
| `dynamic_arrays` | 0.43 | 1.22 | Pass |
| `flecs_wildcard_remove` | 0.43 | 1.00 | Pass |
| `maths_matrices` | 0.43 | 1.03 | Pass |
| `nf_realm_spawn_deferred` | 0.43 | 1.01 | Pass |
| `octree_neighbors` | 0.43 | 1.02 | Pass |
| `sdl_mouse_focus` | 0.43 | 1.05 | Pass |
| `texture_crack` | 0.43 | 1.00 | Pass |

## 2026-11-26

Ran `bash bsh/tst.sh all` on Windows at commit `3a5204566`.
**417 of 433 checks passed and 16 failed.** System lint and all four build checks passed.
The full run took about **1 hour**, including the initial debug build.
From test discovery to the last runtime result, the logs span **58 min 31 s**.

### Follow-up timings

| Test | Full-run baseline | Follow-up | Result |
| --- | ---: | ---: | --- |
| `lint_builds` | 319.84 s | ~28 s | Both Windows builds passed |
| `block_break_streaming` | 85.42 s | 14.85 s | 3/3 runs passed, 100 checks each |
| `aesthetic_particles` | 78.77 s | 11.74 s | On-demand tool passed, 35 frames and six bursts |
| `aesthetic_town` | 71.83 s | 78.14 s | On-demand tool passed, all three screenshots saved |

The updated Windows build check compiles and links OpenGL and Vulkan with `build.sh --check`.
The streaming test's follow-up time is the last run including engine startup. Across the three
runs, the time from the test's start to its pass was 17.14 s, 14.26 s, and 14.30 s.
The README captures now run on demand via `bsh/tools/view_particles.sh` and
`bsh/tools/view_town.sh`. Their combined baseline was 150.60 s. The particle tool waits
for the capture camera and terrain to settle. Its opening frames were checked for
terrain popping in.
The table below records the original full run.

### Failures

- `editor` (60.01 s). Log `tst/editor_failed_020421.log`.
- `block_break_player` (39.57 s). Log `tst/block_break_player_failed_014119.log`.
- `furniture_place` (29.36 s). Log `tst/furniture_place_failed_014325.log`.
- `lod_light_flash` (23.08 s). Log `tst/lod_light_flash_failed_012339.log`.
- `feet_planted` (15.50 s). Log `tst/feet_planted_failed_013303.log`.
- `navigator` (14.07 s). Log `tst/navigator_failed_013851.log`.
- `navigator_inventory` (13.47 s). Log `tst/navigator_inventory_failed_020007.log`.
- `gpu_restore_game` (13.33 s). Log `tst/gpu_restore_game_failed_011440.log`.
- `realm_pause` (13.02 s). Log `tst/realm_pause_failed_013247.log`.
- `walk_bob` (12.39 s). Log `tst/walk_bob_failed_015905.log`.
- `home_foundations` (12.00 s). Log `tst/home_foundations_failed_012710.log`.
- `resume_no_punch` (7.51 s). Log `tst/resume_no_punch_failed_020238.log`.
- `xr_lean` (7.32 s). Log `tst/xr_lean_failed_020451.log`.
- `xr_play` (6.45 s). Log `tst/xr_play_failed_020431.log`.
- `gpu_restore` (1.17 s). Log `tst/gpu_restore_failed_011425.log`.
- `camera_filter` (0.66 s). Log `tst/camera_filter_failed_011456.log`.

### Per-test timings

Sorted by duration, longest first. Runtime timings span the first and last timestamped
lines in each game log and include game startup and readiness waits. They exclude
runner overhead outside the game log. Lint timings are estimates from log modification times.

| Test | Seconds | Result |
| --- | ---: | --- |
| `lint_builds` | 319.84 | Pass |
| `block_break_streaming` | 85.42 | Pass |
| `aesthetic_particles` | 78.77 | Pass |
| `aesthetic_town` | 71.83 | Pass |
| `editor` | 60.01 | Fail |
| `npcs_after_load` | 53.76 | Pass |
| `end_game_cleanup` | 49.98 | Pass |
| `stream_npcs` | 48.05 | Pass |
| `block_break_player` | 39.57 | Fail |
| `grass_overlap` | 38.30 | Pass |
| `coop_respawn_navigator` | 32.94 | Pass |
| `perf_fly` | 32.04 | Pass |
| `bed_respawn` | 31.98 | Pass |
| `lod_swap` | 29.59 | Pass |
| `furniture_place` | 29.36 | Fail |
| `player_respawn` | 24.81 | Pass |
| `stream_sides` | 24.45 | Pass |
| `coop_respawn` | 24.12 | Pass |
| `stream_seams` | 23.60 | Pass |
| `lod_light_flash` | 23.08 | Fail |
| `chunk_mesh_flicker` | 22.32 | Pass |
| `quest_dialogue` | 21.06 | Pass |
| `menu_flow` | 18.47 | Pass |
| `coop_navigator` | 18.30 | Pass |
| `perf_idle` | 18.16 | Pass |
| `bed_sleep` | 17.89 | Pass |
| `perf_stream` | 17.75 | Pass |
| `swim` | 17.54 | Pass |
| `swing_motion` | 17.44 | Pass |
| `game_log` | 17.39 | Pass |
| `coop_map_markers` | 17.09 | Pass |
| `tables_stream` | 17.04 | Pass |
| `monster_leak` | 16.70 | Pass |
| `humanoid_leak` | 16.70 | Pass |
| `screenshot` | 16.63 | Pass |
| `shoot_burn` | 16.44 | Pass |
| `stream_gpu_sides` | 16.07 | Pass |
| `punch_wind_up` | 15.92 | Pass |
| `water_flow` | 15.87 | Pass |
| `feet_planted` | 15.50 | Fail |
| `glow_light` | 15.46 | Pass |
| `lamp_light` | 15.44 | Pass |
| `castbar` | 15.18 | Pass |
| `perf_terrain` | 15.17 | Pass |
| `town_view` | 15.04 | Pass |
| `dialogue_aim` | 14.80 | Pass |
| `sky_clouds` | 14.77 | Pass |
| `npc_leash` | 14.73 | Pass |
| `guard_steady` | 14.53 | Pass |
| `coop_join_continue` | 14.53 | Pass |
| `lod_chunk_lights` | 14.46 | Pass |
| `underwater` | 14.19 | Pass |
| `statbars_hide` | 14.16 | Pass |
| `navigator` | 14.07 | Fail |
| `coop_homes` | 14.01 | Pass |
| `continue_game` | 13.62 | Pass |
| `navigator_inventory` | 13.47 | Fail |
| `gpu_restore_game` | 13.33 | Fail |
| `door_light` | 13.31 | Pass |
| `coop_continue` | 13.30 | Pass |
| `spawn_particles` | 13.30 | Pass |
| `eat_swing` | 13.24 | Pass |
| `arms_in_step` | 13.20 | Pass |
| `walk_views` | 13.04 | Pass |
| `realm_pause` | 13.02 | Fail |
| `ui3_occlusion` | 12.96 | Pass |
| `punch_views` | 12.88 | Pass |
| `water_light` | 12.86 | Pass |
| `head_camera` | 12.83 | Pass |
| `mirror_hat` | 12.81 | Pass |
| `find_quest` | 12.61 | Pass |
| `town_furniture` | 12.58 | Pass |
| `slime_pounce` | 12.52 | Pass |
| `home_glow` | 12.47 | Pass |
| `walk_bob` | 12.39 | Fail |
| `arm_reach` | 12.32 | Pass |
| `slime_tentacle_wall` | 12.24 | Pass |
| `all_items` | 12.21 | Pass |
| `split_screen_game` | 12.21 | Pass |
| `music_crossfade` | 12.19 | Pass |
| `xr_navigator` | 12.17 | Pass |
| `bone_rebuild` | 12.09 | Pass |
| `crouch` | 12.01 | Pass |
| `home_foundations` | 12.00 | Fail |
| `gravity_cube_vode` | 11.96 | Pass |
| `monster_sight` | 11.95 | Pass |
| `npc_skill_switch` | 11.94 | Pass |
| `town_homes` | 11.93 | Pass |
| `highways` | 11.82 | Pass |
| `door_rays` | 11.82 | Pass |
| `quest_marker` | 11.79 | Pass |
| `particles_render` | 11.78 | Pass |
| `touch_actions` | 11.77 | Pass |
| `place_hit` | 11.72 | Pass |
| `region_population` | 11.68 | Pass |
| `doors` | 11.62 | Pass |
| `home_roofs` | 11.61 | Pass |
| `gamepad_reconnect_keyboard` | 11.37 | Pass |
| `action_wheel` | 11.32 | Pass |
| `npc_flee_hurt` | 11.29 | Pass |
| `touch_play` | 11.16 | Pass |
| `split_screen_huds` | 11.16 | Pass |
| `block_vox_hits` | 11.16 | Pass |
| `load_lids` | 11.05 | Pass |
| `map_pixel` | 11.05 | Pass |
| `window_toggle` | 11.02 | Pass |
| `town_enter` | 10.88 | Pass |
| `slime_tentacle` | 10.84 | Pass |
| `town_maps` | 10.83 | Pass |
| `aura_poison` | 10.76 | Pass |
| `tooltip_flick` | 10.64 | Pass |
| `vegetation_chunks` | 10.62 | Pass |
| `ui3_overlap` | 10.55 | Pass |
| `sky_blend` | 10.53 | Pass |
| `xr_continue` | 10.46 | Pass |
| `xr_frustum` | 10.45 | Pass |
| `coop_billboards` | 10.44 | Pass |
| `guard_pitch` | 10.30 | Pass |
| `coop_gamepad_reconnect` | 10.30 | Pass |
| `xr_body` | 10.24 | Pass |
| `region_zones` | 10.13 | Pass |
| `coop_pause` | 10.12 | Pass |
| `coop_streamers` | 10.05 | Pass |
| `door_sky` | 10.02 | Pass |
| `glow_relight` | 9.98 | Pass |
| `held_block` | 9.93 | Pass |
| `lod_flyby` | 9.87 | Pass |
| `oil_flow` | 9.83 | Pass |
| `held_item` | 9.82 | Pass |
| `villager_guard` | 9.77 | Pass |
| `split_screen` | 9.76 | Pass |
| `auto_jump` | 9.63 | Pass |
| `biome_map` | 9.63 | Pass |
| `pipeline_syncs` | 9.58 | Pass |
| `id_window` | 9.56 | Pass |
| `furniture_rotation` | 9.56 | Pass |
| `dig_light` | 9.39 | Pass |
| `npc_attacks` | 9.36 | Pass |
| `block_vox_lights` | 9.22 | Pass |
| `block_table` | 9.14 | Pass |
| `town_maps_empty` | 9.09 | Pass |
| `xr_actions` | 9.04 | Pass |
| `two_streamers` | 9.01 | Pass |
| `player_spawn` | 8.97 | Pass |
| `coop_block_crack` | 8.75 | Pass |
| `coop_skybox` | 8.68 | Pass |
| `block_break` | 8.68 | Pass |
| `navigator_grid` | 8.52 | Pass |
| `quest_log_tracked` | 8.33 | Pass |
| `clothes` | 8.25 | Pass |
| `step_gap` | 8.22 | Pass |
| `sea_level` | 8.21 | Pass |
| `footsteps` | 8.11 | Pass |
| `punch_motion` | 7.89 | Pass |
| `coop_saves` | 7.86 | Pass |
| `bed_wake_pad` | 7.86 | Pass |
| `xr_look_down` | 7.75 | Pass |
| `body_weights` | 7.75 | Pass |
| `body_poses` | 7.74 | Pass |
| `ik_poses` | 7.73 | Pass |
| `held_view` | 7.70 | Pass |
| `npc_stats` | 7.60 | Pass |
| `water_splash` | 7.54 | Pass |
| `resume_no_punch` | 7.51 | Fail |
| `lakes` | 7.46 | Pass |
| `gravity_flip` | 7.44 | Pass |
| `terrain_render` | 7.36 | Pass |
| `xr_lean` | 7.32 | Fail |
| `pickup_pop` | 7.30 | Pass |
| `npc_glance` | 7.27 | Pass |
| `item_split` | 7.26 | Pass |
| `place_glance` | 7.21 | Pass |
| `icon_bake` | 7.13 | Pass |
| `xr_reach` | 7.06 | Pass |
| `tooltips` | 6.98 | Pass |
| `body_views` | 6.93 | Pass |
| `doorway` | 6.79 | Pass |
| `xr_grip` | 6.65 | Pass |
| `gravity_cube` | 6.64 | Pass |
| `exit_game` | 6.54 | Pass |
| `gpu_light_stress` | 6.49 | Pass |
| `xr_play` | 6.45 | Fail |
| `gpu_mesh_views` | 6.43 | Pass |
| `free_roam_pose` | 6.10 | Pass |
| `terrain_meshing_view` | 5.85 | Pass |
| `bite_hitch` | 5.55 | Pass |
| `vox_instances_stress` | 5.43 | Pass |
| `water_block` | 5.32 | Pass |
| `tilemap` | 5.30 | Pass |
| `vox_instance_render` | 5.18 | Pass |
| `block_activate` | 5.15 | Pass |
| `parts` | 5.08 | Pass |
| `quest_tracking` | 4.99 | Pass |
| `place_mesh` | 4.85 | Pass |
| `stream_unload` | 4.66 | Pass |
| `ui_leaks` | 4.56 | Pass |
| `terrain_gpu_mesh` | 4.48 | Pass |
| `item_sizes` | 4.14 | Pass |
| `door_glow` | 4.03 | Pass |
| `furniture_fillers` | 4.03 | Pass |
| `door_save` | 4.02 | Pass |
| `ground_removed` | 3.92 | Pass |
| `block_data_queue` | 3.92 | Pass |
| `chest_weights` | 3.45 | Pass |
| `aura_particles` | 3.18 | Pass |
| `npc_quests` | 3.12 | Pass |
| `skeleton_render` | 3.09 | Pass |
| `instance_views` | 2.97 | Pass |
| `model_views` | 2.96 | Pass |
| `music_theme` | 2.84 | Pass |
| `model_shapes` | 2.78 | Pass |
| `hit_sound_links` | 2.71 | Pass |
| `npc_skeletons` | 2.71 | Pass |
| `water_tile` | 2.69 | Pass |
| `block_frames` | 2.68 | Pass |
| `body_drops` | 2.68 | Pass |
| `npc_speed` | 2.68 | Pass |
| `exit_menu` | 2.57 | Pass |
| `sound_balance` | 2.44 | Pass |
| `flecs_event_scaling` | 2.22 | Pass |
| `music_compose` | 2.06 | Pass |
| `music_timing` | 1.92 | Pass |
| `xr_options` | 1.75 | Pass |
| `xr_sim_eyes` | 1.69 | Pass |
| `terrain_ledges` | 1.65 | Pass |
| `terrain_ledges_x` | 1.64 | Pass |
| `particle_lifetime` | 1.54 | Pass |
| `taskbar_lifecycle` | 1.52 | Pass |
| `sound_trigger` | 1.52 | Pass |
| `terrain_collisions` | 1.39 | Pass |
| `terrain_collisions_x` | 1.36 | Pass |
| `terrain_collisions_up` | 1.36 | Pass |
| `terrain_collisions_z` | 1.35 | Pass |
| `ui_layout` | 1.21 | Pass |
| `lint_systems` | 1.19 | Pass |
| `gpu_restore` | 1.17 | Fail |
| `gravity_cube_model` | 1.16 | Pass |
| `text_order` | 1.16 | Pass |
| `tooltip_blink` | 1.13 | Pass |
| `gpu_mesh` | 1.13 | Pass |
| `options_tabs` | 1.11 | Pass |
| `mouse_click` | 1.11 | Pass |
| `ui_scale` | 1.09 | Pass |
| `terrain_ledges_30fps` | 1.07 | Pass |
| `physics3_gravity` | 1.07 | Pass |
| `physics2_rotation` | 1.07 | Pass |
| `physics3_motion` | 1.07 | Pass |
| `physics3_rotation` | 1.07 | Pass |
| `physics3_rolling_gravity` | 1.07 | Pass |
| `physics2_motion` | 1.07 | Pass |
| `physics3_perf` | 1.05 | Pass |
| `xr_menu` | 1.05 | Pass |
| `sound_instruments` | 1.03 | Pass |
| `physics2_perf` | 1.02 | Pass |
| `lines_spawn` | 1.01 | Pass |
| `terrain_collisions_30fps` | 0.93 | Pass |
| `scroll_wheel` | 0.89 | Pass |
| `load_games` | 0.89 | Pass |
| `window_stack_input` | 0.86 | Pass |
| `list_order` | 0.84 | Pass |
| `sdl_window_mode` | 0.83 | Pass |
| `sdl_window_restore` | 0.81 | Pass |
| `scrollview_overlap` | 0.81 | Pass |
| `font_glyphs_fill` | 0.81 | Pass |
| `physics2_rotation_30fps` | 0.80 | Pass |
| `physics3_rolling_gravity_30fps` | 0.79 | Pass |
| `realm_name_input` | 0.79 | Pass |
| `physics2_motion_30fps` | 0.79 | Pass |
| `physics3_motion_30fps` | 0.79 | Pass |
| `physics3_gravity_30fps` | 0.78 | Pass |
| `physics3_rotation_30fps` | 0.78 | Pass |
| `options_toggle` | 0.77 | Pass |
| `tween_end` | 0.73 | Pass |
| `canvas_resize_input` | 0.73 | Pass |
| `terrain_ledges_10fps` | 0.69 | Pass |
| `eyelids` | 0.67 | Pass |
| `font_glyphs` | 0.67 | Pass |
| `camera_filter` | 0.66 | Fail |
| `sdl_resize` | 0.64 | Pass |
| `terrain_collisions_10fps` | 0.64 | Pass |
| `node_graphs` | 0.63 | Pass |
| `camera_viewport_spawn` | 0.62 | Pass |
| `mouse_leave` | 0.62 | Pass |
| `input_focus_lifecycle` | 0.62 | Pass |
| `realm_info` | 0.61 | Pass |
| `sdl_alt_tab` | 0.61 | Pass |
| `shared_canvas_input` | 0.60 | Pass |
| `settings_apply` | 0.60 | Pass |
| `physics3_motion_10fps` | 0.60 | Pass |
| `input_field` | 0.60 | Pass |
| `physics3_rotation_10fps` | 0.60 | Pass |
| `physics3_gravity_10fps` | 0.59 | Pass |
| `camera_downscale` | 0.59 | Pass |
| `physics2_rotation_10fps` | 0.59 | Pass |
| `physics2_motion_10fps` | 0.59 | Pass |
| `sdl_touch` | 0.59 | Pass |
| `jingles` | 0.58 | Pass |
| `physics3_rolling_gravity_10fps` | 0.58 | Pass |
| `biome_heights` | 0.58 | Pass |
| `sdl_text_input` | 0.57 | Pass |
| `tooltip_gone` | 0.57 | Pass |
| `node_parallel` | 0.56 | Pass |
| `settings_drag` | 0.56 | Pass |
| `mesh_colors_wait` | 0.55 | Pass |
| `node_reentry` | 0.54 | Pass |
| `particle2_lifetime` | 0.54 | Pass |
| `ui3_hidden_row_relabel` | 0.54 | Pass |
| `camera_split_screen` | 0.54 | Pass |
| `sdl_window` | 0.54 | Pass |
| `particle2_motion` | 0.54 | Pass |
| `sdl_quit` | 0.54 | Pass |
| `slider_drag` | 0.54 | Pass |
| `input_field_boundaries` | 0.53 | Pass |
| `sound_formats` | 0.53 | Pass |
| `node_removed_choice` | 0.53 | Pass |
| `lines_render` | 0.53 | Pass |
| `mass_delete` | 0.53 | Pass |
| `settings_load` | 0.53 | Pass |
| `euler_limits` | 0.53 | Pass |
| `transform_hierarchy` | 0.52 | Pass |
| `flecs_event_costs` | 0.52 | Pass |
| `links_cleanup` | 0.51 | Pass |
| `lod_refine_border` | 0.50 | Pass |
| `mass_spawn` | 0.50 | Pass |
| `voice_sounds` | 0.50 | Pass |
| `gpu_mesh_lights` | 0.48 | Pass |
| `gpu_light_views` | 0.48 | Pass |
| `vegetation_cover` | 0.48 | Pass |
| `music_plays` | 0.47 | Pass |
| `furniture_models` | 0.47 | Pass |
| `town_build` | 0.46 | Pass |
| `lod_coarsen` | 0.46 | Pass |
| `wfc` | 0.46 | Pass |
| `gpu_mesh_grow` | 0.46 | Pass |
| `ui3_deferred_spawn` | 0.46 | Pass |
| `links_api` | 0.45 | Pass |
| `octree_flatten` | 0.45 | Pass |
| `octree_basics` | 0.45 | Pass |
| `chunk_io` | 0.45 | Pass |
| `spawn_queue` | 0.45 | Pass |
| `settings_spawn` | 0.44 | Pass |
| `chunk_order` | 0.44 | Pass |
| `vegetation_trees` | 0.44 | Pass |
| `mountain_vegetation` | 0.44 | Pass |
| `physics_steps` | 0.44 | Pass |
| `population` | 0.44 | Pass |
| `gpu_mesh_neighbours` | 0.43 | Pass |
| `model_nodes` | 0.43 | Pass |
| `music_file` | 0.43 | Pass |
| `octree_set_get` | 0.43 | Pass |
| `quest_tracker_text` | 0.43 | Pass |
| `block_vox_light_sampling` | 0.43 | Pass |
| `block_table_remap` | 0.43 | Pass |
| `sdl_mouse_focus` | 0.43 | Pass |
| `stick_deadzone` | 0.43 | Pass |
| `xr_room_scale` | 0.43 | Pass |
| `hashmaps` | 0.42 | Pass |
| `gizmo_owner` | 0.42 | Pass |
| `ik_two_bone` | 0.42 | Pass |
| `hit_sounds` | 0.42 | Pass |
| `octree_links` | 0.42 | Pass |
| `camera_viewports` | 0.42 | Pass |
| `octree_reduce` | 0.42 | Pass |
| `octree_clone_move` | 0.42 | Pass |
| `placement_box` | 0.42 | Pass |
| `transform2_hierarchy` | 0.42 | Pass |
| `vox_mesh_grid` | 0.42 | Pass |
| `camera_projection_angles` | 0.42 | Pass |
| `sound_wav_decode` | 0.41 | Pass |
| `vegetation_across` | 0.41 | Pass |
| `block_datas_io` | 0.41 | Pass |
| `gpu_links` | 0.41 | Pass |
| `transform3_scale_hierarchy` | 0.41 | Pass |
| `chunk_sides` | 0.41 | Pass |
| `particle_burst` | 0.41 | Pass |
| `particle_stream` | 0.41 | Pass |
| `vox_import` | 0.41 | Pass |
| `camera_look_at` | 0.41 | Pass |
| `gpu_mesh_uvs` | 0.41 | Pass |
| `sound_mixer` | 0.41 | Pass |
| `camera_frustum` | 0.41 | Pass |
| `gpu_mesh_materials` | 0.41 | Pass |
| `region_place_prior` | 0.41 | Pass |
| `camera_free_roam` | 0.41 | Pass |
| `camera_projection` | 0.41 | Pass |
| `lod_lights` | 0.41 | Pass |
| `nf_all_deferred` | 0.41 | Pass |
| `nf_prefabs_deferred` | 0.41 | Pass |
| `nf_realm_many` | 0.41 | Pass |
| `node_graph_cleanup` | 0.41 | Pass |
| `octree_debug` | 0.41 | Pass |
| `octree_optimize` | 0.41 | Pass |
| `sound_file_processing` | 0.41 | Pass |
| `text_data` | 0.41 | Pass |
| `transform3_matrices` | 0.41 | Pass |
| `animation_alpha` | 0.41 | Pass |
| `flecs_wildcard_remove` | 0.41 | Pass |
| `nf_realm_full` | 0.41 | Pass |
| `octree_leaks` | 0.41 | Pass |
| `octree_queries` | 0.41 | Pass |
| `particle2_prefab` | 0.41 | Pass |
| `particle_emit` | 0.41 | Pass |
| `region_place` | 0.41 | Pass |
| `smooth_lights` | 0.41 | Pass |
| `sound_voice_lifecycle` | 0.41 | Pass |
| `texture_outline` | 0.41 | Pass |
| `transform2_matrices` | 0.41 | Pass |
| `camera_orthographic` | 0.41 | Pass |
| `colors_hsv` | 0.41 | Pass |
| `font_fill` | 0.41 | Pass |
| `instance_id_reuse` | 0.41 | Pass |
| `maths_bounds` | 0.41 | Pass |
| `maths_matrices` | 0.41 | Pass |
| `nf_cascade_deferred` | 0.41 | Pass |
| `nf_realm_spawn_deferred` | 0.41 | Pass |
| `children` | 0.41 | Pass |
| `dynamic_arrays` | 0.41 | Pass |
| `grass_tufts` | 0.41 | Pass |
| `maths_quaternions` | 0.41 | Pass |
| `nf_mixed_deferred` | 0.41 | Pass |
| `texture_lines` | 0.41 | Pass |
| `animation_shake` | 0.40 | Pass |
| `binary_size` | 0.40 | Pass |
| `octree_neighbors` | 0.40 | Pass |
| `prefab_variants` | 0.40 | Pass |
| `camera_xr_eyes` | 0.40 | Pass |
| `maths_vectors` | 0.40 | Pass |
| `nf_realm` | 0.40 | Pass |
| `nf_cascade` | 0.40 | Pass |
| `texture_noise` | 0.40 | Pass |
| `chunk_positions` | 0.40 | Pass |
| `tween_curves` | 0.40 | Pass |
| `octree_nearby` | 0.40 | Pass |
