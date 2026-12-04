# Bugs

## Flaky/Broken Tests
- map_pixel: texels differed after one-block shift (ci run 111)
- xr_sim_eyes: nearly empty screenshots counted as settled
- block_vox_lights: darkened chunk meshes didn't rebuild light colors
- guard_pitch: palm and thumb positions incorrect
- grass_overlap: segfault in zox_tst_overlap_log
- tables_stream: chunk step made 211 tables over 200 limit
- terrain face regression: shared voxel_border tiles now subdivide partial mixed-LOD faces
- gravity_cube_vode: stalled waiting for cube's block vox to spawn

## Game Bugs
- Block voxes never spawn on test level
- Physics on lower lod chunks used to bug
- Alt tab on windows, mouse lock stays locked
- Mouse doesn't go over shared player canvas
- Houses need holes as windows
- Save a bed's respawn point (HomePosition lost on load)
- Door open animation swings through nearby blocks
- Tentacles pierce through terrain
- Arm fix regressed arms - shoulders need to rotate up
- Seams flash where lods meet walking
- Lights at lods cause flickering
- Mirror no longer updating when player mesh does
- Release builds have debug uis in them
- Windowed mode window decor missing on Khadas
- Big terrain disposal bug - causes hanging when deleting large terrain
- Flying in disabled chunk causes player to be disabled
- Top of world bugs - blocks placed on top cause no face to show
- Flickering raycast issue
- Debug label font disappears sometimes
- Lighting inside houses mostly bright (lighting issues)
- Cube mesh doesn't restore on alt tab (gpu restore issue)
- Chunk bounds debug visuals broken
- Scrollbar broken in editor hierarchy
- Text in buttons on inspector going outside layout size

## Performance/Technical Issues
- Memory leak somewhere in realm generation during VoxGenerationSystem
- Heap grows ~22mb per game ended and started again
- 780M runs zoxel at lowest clock (800MHz) - driver doesn't clock up properly
- Steady 120 fps streaming too (vr): performance issues with terrain streaming
- Memory: ~6mb still lost in test runs (AddressSanitizer)
- Loops endless when exiting game
- Web version: npcs missing, dev version stuck on load game
- Android: Touch UI not showing up in game

## UI/UX Issues
- Centralized different uis spread through state events
- Screen fader in 3 events instead of one
- Taskbar window header overlapping scrollbar
- Text in buttons on inspector going outside layout size
- Tooltip flickering issue
- Third person camera buggy - needs rework
- Crosshair flickering size too fast
- UI elements not resizing with text properly

## Refactoring/Code Issues
- 200+ extern declarations that should be moved to proper modules
- Prefab events to observers (17 users of InitializeEvent)
- Gles2 build broken (makefile's run-gles2 needs a build-gles2 that's gone)
- Lit meshes sun using three globals instead of light source entity
- Module organization issues - features in wrong modules
- Multiple systems that should be tags or events
- VoxelNode setters and getters need locks
- Chunk entities using links instead of components

## System/Engine Issues
- Test failures with vulkan vs OpenGL (outline_views, dig_light, block_vox_lights)
- Input handling issues - alt tabbing causes input to stop working
- Save/load system problems with chunk edits and npcs
- Physics turn system needs testing with mouse look by torque option
- Third person camera orbits not naturally (needs Mario Odyssey style)
- Movement inputs separate from move system

## VR/Platform Specific Issues
- XR on vulkan untested in headset - need to check eyes draw upright
- XR lag still present - frame timing log needs checking
- XR lean feels 2-3 times larger than real life
- Android touchscreen touch UI not showing up in game
- SDL window decor missing on Khadas

## Content/Design Issues
- NPC fireballs fly too fast - need tuning
- Towns have too little grass - check spawn density
- Shirts and shorts look too samey - need art pass
- Quest dialogue tracking issues
- Critters don't count for cookie gather quest
- Town population/biome's grass spawn density needs adjustment