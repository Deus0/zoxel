# Tests

Every test under 3 seconds, the whole suite in a few minutes, run from one build without rebooting the binary for
each test. Then CI runs all of it on every push, and a failing test means no release that day
([goals.md](../goals.md), [DevOps](../engine/devops.md)).

The way there is reduction: a test gets only what the logic it checks reads, not the game around it. Most of the time
today goes to game flow (menus, a realm, a player, streaming) and to waiting on the wall clock.

How tests work now: [engine/tests.md](../engine/tests.md). Small fast tests: [howto/tests.md](../howto/tests.md).
What each start costs: [onboarding.md](../onboarding.md) (Small and fast). Timings: [tests.md](../tests.md).

## Now (2026-11-29)

From the 2026-11-26 full run ([tests.md](../tests.md)), 431 tests (lints aside), 49 minutes:

| A test takes | Tests | Minutes |
|---|---:|---:|
| under 1s | 178 | 1.5 |
| 1-3s | 47 | 1.3 |
| 3-5s | 15 | 1.0 |
| 5-10s | 68 | 8.9 |
| 10-20s | 102 | 22.3 |
| over 20s | 21 | 14.1 |

Half the tests are already under 3s and take under 3 minutes together. The other half take 46 minutes.

By what a test starts with (its setup and what its ready function waits on):

| Starts with | Tests | Minutes | Median | Over 3s |
|---|---:|---:|---:|---:|
| a game and its player (`--autostart`, `zox_tst_player_spawn_ready`) | 60 | 16.6 | 12.8s | 60 |
| the test level and a player (`zox_tst_level_setup`) | 38 | 7.1 | 11.0s | 36 |
| nothing it waits for (pure logic, bare entities) | 257 | 13.1 | 0.5s | 43 |
| a world and a streamed chunk (`zox_tst_world_ready`, `zox_tst_streamed_air_chunk`) | 36 | 4.8 | 6.6s | 32 |
| coop (two players, split screen) | 12 | 2.9 | 13.3s | 12 |
| xr's simulated headset | 13 | 1.5 | 7.3s | 10 |
| the void player (`zox_tst_void_setup`) | 5 | 0.6 | 7.7s | 5 |

So most of the time goes to three things:

- **A player.** 117 tests wait for one, 29 of the 49 minutes. A player brings a realm, its terrain, npcs and towns,
  and the test level only takes a few seconds off (11s median).
- **Waiting on the wall clock.** 93 test files wait with `zox_current_time - start`. `held_view` waits 1.5s at each
  of three looks: 9 of its 9.5s. `swim` waits a second for the pool, then for the body to fall in. That's real time
  a computer could run in a fraction of it.
- **A boot per test.** tst.sh starts the game once per test (`bsh/tst.sh:262`): flecs, every module, SDL, the window,
  shaders, about 0.4-0.55s. The 178 fastest tests are almost all boot: ~3 minutes of the suite.

What already works, to build on:

- **Bare entities, a few frames**: `transform_hierarchy` (0.5s) spawns a root, a child and a grandchild, and checks
  them after five frames ([src/transforms/transforms3/tst/hierarchy.c](../../src/transforms/transforms3/tst/hierarchy.c)).
- **A function on data built by hand**: `dark_last_step`, one frame, the same every run, where through the game it
  took 30s and failed 1 run in 3 ([howto/tests.md](../howto/tests.md)).
- **A fixed step**: physics tests run every frame at a fixed dt (`zox_delta_time_override`,
  [src/physics/tst/common.c](../../src/physics/tst/common.c)), `move_feel` counts time in those frames.
- **A body without a player**: `zox_tst_body_ready` (swim) puts a character in a chunk with no controller or camera.
- **Many in one go**: `zox_bulk_spawn`.
- **Game tests apart**: `zox_tst_set_game` keeps a whole-game test out of `tst.sh all` (`bsh/game_tests`).
- **Counters to check leaks**: `zox_gpu_buffers_live`, `zox_gpu_textures_live`, logged in the heartbeat.

## Goal

- Every test in `tst.sh all` under 3s, from its start to its pass.
- A test binary boots once and runs its tests one after another, in groups of tests that need the same start.
- The suite on one machine in under 5 minutes, about 2 in CI, split across a few runners.
- Then the full suite runs in CI on every push, ahead of the builds, and nothing is released while one fails.

## Tiers: what a test starts with

A test takes the lowest tier that has what its logic reads. Each tier is a group the runner boots once.

| Tier | Has | For | e.g. |
|---|---|---|---|
| logic | no world: functions on data built by hand | maths, octrees, collections, lighting steps, parsing | `octree_neighbors`, `dark_last_step` |
| ecs | a world with the modules, bare entities, their systems running | transforms, links, hierarchies, events, states | `transform_hierarchy` |
| realm data | an ecs tier plus a realm's data made for the test: blocks, items, one chunk, a body | physics, voxels, light, characters, items, skills | `swim`, rebuilt |
| graphics | the one SDL app, window and gpu context, a camera in a void | rendering, materials, ui, post processing, screenshots | `eyelids`, `camera_filter` |
| game | the whole game as a player plays it | the flow between menus, a realm and play | kept few, out of `all` |

### Logic

- No ready wait: the check runs on the first frame, or without a world at all.
- These need no window. A headless test build (lint_builds already builds `--headless`) runs them without mesa or a
  gpu, the cheapest thing CI can run.

### ECS, a world of its own

Each ecs test gets a clean world, so nothing one test leaves changes the next. Two ways to do it, measured before
picking:

1. **A new flecs world per test**: `zox_ecs`, the modules imported, the test, the world destroyed. It's the cleanest,
   but it costs the modules' import each time, and module globals have to follow the world: component ids
   (`zoxc_*` / `zoxd_*`), prefabs (`prefab_*`), `main_app` and other singletons set at boot. The modular engine goal
   (importing modules at runtime, [modularity.md](modularity.md)) makes it cheaper: a test imports only the modules
   it reads.
2. **A scope in the shared world**: a test root entity, everything the test spawns made its child, the root deleted
   after. It's cheap and needs no change to modules, but a test that changes a global or a prefab still leaks into the
   next one.

First step: time `zox_ecs` plus the module imports without SDL. If a world is a few tens of milliseconds, go with a
world per test, else start with scopes and move to worlds as modules import at runtime.

### Realm data

Helpers make the data a module reads and destroy it after the test. No game, no streaming:

- `zox_tst_realm_new(world)`: a realm with its blocks, items and body parts, no terrain.
- `zox_tst_chunk_new(world, realm, ...)`: one chunk filled by the test (a pool, a wall, a room), meshed and lit if the
  test needs it.
- `zox_tst_body_new(world, realm, position)`: a character's body, no player or controller, as `zox_tst_body_ready`
  does now.
- Each helper has a matching free, run when the test ends, so the next test starts with no realm.

Most of the 117 player tests check a module's logic (a swing, a step, a held item, a camera), not the player. They
move to a body, or to the void player when they need the player's controller or camera.

### Graphics

- SDL, the window, the gpu context and shaders boot once for the group.
- Each test spawns its camera and what it draws (the menus' camera with the skybox `Disabled`, as eyelids does),
  renders, reads back, then deletes what it spawned.
- After each test, the gpu counters are back where they were: a test that leaks buffers fails.
- The group runs on OpenGL, then again on Vulkan (`--vulkan`, lavapipe in CI), since both backends' screenshots should
  match.

### Game

The whole game as a player sees it: menus to a realm to play. Kept as game tests (`zox_tst_set_game`), out of
`all`, each with a fast test of the logic under it ([howto/tests.md](../howto/tests.md), Tools, not tests). They run
nightly, and also block the release.

## Test time, not wall time

In a test, each frame steps a fixed time and frames run as fast as they can, so a test waiting 1.5s of a look
settling runs 90 frames, not 1.5 seconds.

- **A test clock**: in a test run every frame's `zox_delta_time` is 1/60 (the `zox_delta_time_override` the physics
  tests use, for every frame), and `zox_tst_time` is the simulated seconds. No vsync or frame cap.
- **Waits use it**: `zox_tst_time - start` (or a frame count) replaces `zox_current_time - start`, in the 93 files.
  `held_view` goes from 9s to the frames it renders.
- **Game time follows**: the [realm clock](realm_clock.md) already runs off `zox_delta_time`, so realms, characters
  and physics follow the test clock. Systems still on `zox_current_time` (swings timed by `SwingStart`, animations)
  need moving to it, the same list as the realm clock's Next.
- **What isn't time**: threads, uploads and streaming finish when the work is done, not after some seconds. Wait on
  their condition ("the chunk's mesh is uploaded"), as now.
- **Timeouts stay on the wall clock**: a hang still fails, and stalls (`zox_tst_progress`) are still found.

## One binary, many tests

- **Groups**: `--tst a,b,c` (or a tier's name) runs those tests in order in one process. Each logs its
  `[tst] running` and `PASSED` / `FAILED` lines as now, so tst.sh reads them the same way.
- **State reset**: tests keep their state in file globals now (`zox_tst_th_root`, `zox_tst_swim_stage`). Each test's
  state moves into one struct the harness zeroes before it runs, or the test registers a reset
  (`zox_tst_set_reset(name, fn)`). The harness restores what tests commonly change: settings, the fake keyboard and
  mouse, `zox_delta_time_override`, enabled systems.
- **Crashes**: if a group's process dies, tst.sh fails the test that was running (its last `[tst] running` line),
  and starts a new process from the next test, so one crash doesn't lose the rest of the group.
- **Leaks between tests**: the entity count and gpu counters are compared before and after each test. A difference
  is a failure, and its log says what was left.
- **Order**: `--tst-shuffle <seed>` runs a group in a random order, to find a test that only passes after another.
  CI shuffles with the run's number, and the seed is in the log to repeat it.
- **Splitting for CI**: `tst.sh all --shard 2/4` runs a quarter of each group, so runners split the suite evenly.

## Measuring it

- tst.sh's summary lists each test's time (from `[tst] running` to its result), longest first, and its tier.
- A test over 3s is listed as slow. Once most are under, a slow test fails in CI.
- `bash bsh/tst.sh all --times` rewrites [tests.md](../tests.md)'s table, instead of it being written by hand.
- Timeouts come down as tests get faster: most are 30-120s now. A 3s test gets a 10s timeout, and the stall time
  (20s) comes down with them.

## Order of work

Each step is useful by itself, and measured before the next.

1. **Measure**: the per-test time and tier in tst.sh's summary, and a baseline on CI's runner (Linux, llvmpipe),
   which will be slower than a desktop.
2. **The test clock**: the fixed step for every test frame and `zox_tst_time`, then the wall clock waits moved to it,
   starting with the longest (`held_view` and the rest of the 10-20s band). No test changes what it starts with, so
   this is the cheapest win.
3. **Groups for logic tests**: the runner, state reset and crash recovery, proven on the ~180 tests that are all boot.
   This saves about 3 minutes and makes the runner ready for the rest.
4. **The ecs tier**: the world-per-test or scope measurement, then the bare-entity tests in groups.
5. **Realm data helpers**, then the player tests moved to them a module at a time, the slowest first (the 60
   `--autostart` player tests, 12.8s median). Each one checks its module, and anything the player's game flow did
   becomes a game test or is dropped.
6. **The graphics group**: one SDL boot, the render tests in order, on both backends.
7. **World and streaming tests**: a chunk made by hand instead of a streamed one. The streaming tests themselves stay,
   on the smallest stream that shows the bug.
8. **Game flow tests**: become game tests, out of `all`, each with a fast test of what it found.
9. **CI**: the full suite on every push, ahead of the builds, split across runners ([DevOps](../engine/devops.md)).

## New tests, meanwhile

- Pick the lowest tier that has what the logic reads, and say why if it's above logic or ecs.
- No `zox_current_time` waits: count frames, or wait on a condition.
- Keep the state in one place and undo what you change (settings, systems turned off).
- Over 3s means it's a game test, or it needs reducing.

## Open questions

- A world per test or a scope: decided by the import measurement (ECS, above).
- The 16 tests failing on 2026-11-26: fixed before CI gates on the suite, and CI's Linux run may fail others.
- Running groups in parallel on one machine: each group is its own process, so 2-3 at once could fit in a runner's
  memory (tst.sh caps each at 4G).
- Which game tests stay: each has to catch something no fast test can.
