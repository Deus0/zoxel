# States and Change Events

How an entity says "this changed, react to it". The goal: few components, few systems, simple to follow. Pick the
first form in the list that fits.

Fewer tags is less upkeep: each is a name to add, remove and keep in sync. Before a new one:

- **No tag at all** when the writer can do the reaction itself: a plain function call, from code that isn't a
  system (a spawn function, an observer, a ui event on the main thread).
- **Reuse one**: the core `Dirty` / `Update` with the component that gives it meaning, not a tag per meaning.

## The forms, simplest first

| Form | Components | Systems | Use when |
|---|---|---|---|
| 1. A tag its reader removes | 1 tag | 0 (the reader's own) | one system reacts |
| 2. The core `Dirty` (event) / `Refresh` (systems) | 0 new | 0 new (shared) | the default for a change |
| 3. An observer on a non fragmenting tag | 1 | 0 | an event with a light reaction, any count (camera attach) |
| 4. A pair, `zoxc_dirty(T)` | 2 tags | 2 | several readers in different phases, and the entity has other changes |
| 5. A byte state, `zoxc_state(T)` | 1 byte | 1 (increment) | a machine with steps, or code reads "still pending" |

### 1. A tag its reader removes

```c
zox_tag(GenerateSound);                 // com
zoxd_tag_event(GenerateSound);
zox_add(e, GenerateSound);              // a writer
zox_system(sound_generate_system, zoxp_update, [in] ..., [none] GenerateSound);
// in the system, per entity:
zox_remove(e, GenerateSound);
```

- `[none]` terms go last: fields are read by position (`zox_sys_in` order).
- Two readers in one phase: the later one removes it (`ActiveStateDirty`: `element_active_system`, then
  `element_active_link_system` removes it). Say so in a comment at the removal.
- Tags set on a prefab are copied to its instances, so a prefab can start one dirty (the editor's inspector).

### 2. The core `Dirty` and `Refresh` / `Update`

Since 2026-11-21 (doc/plans/core_dirty.md): **`Dirty` is an event** (non fragmenting: observers, removed by
`dirty_cleanup_event`, no table moves, so mark anything that changed, uis and modules can react). **`Refresh`
is for systems**: it becomes `Update` the frame after (fragmenting), for systems in any phase (texts, grids, the
settings' save). Add `Dirty`, `Refresh`, or both. What follows is how it was, kept for the timing notes:


- Writers `zox_add(e, Dirty)`. `dirty_system` (zoxp_remove) swaps it for `Update`, `update_system` removes `Update`
  a frame later.
- Readers match the component that gives it meaning plus the tag: `[in] SoundData, [none] Sound, [none] core.Update`.
- **`Dirty`** is on from the writer's merge to the end of that frame: the same frame, as a byte's "active" was.
  **`Update`** is the whole next frame: safe for readers in an earlier phase than the writer (`TriggerSound`: sounds
  generated in zoxp_update, played on `Update`).
- Check nothing else dirties that entity first: ui elements get `Dirty` for their text, so a ui event needs its own
  tag (form 1 or 4).

### 3. An observer on a tag

The coding standards' way for one-off events: a non fragmenting tag (`zoxd_nf_tag`) added when it happens, an
observer acts and removes it (`camera_attach_event`: `zox_on_add(camera_attach_event, [in] core.Target,
[none] cameras.AttachDirty)`, its loop starts `zox_remove(it->entities[i], AttachDirty)`). No system runs while
nothing happens. A perf test (perf_fly, release) couldn't tell 3 such systems from observers (frames vary 25 to 37ms
run to run), so pick by fewer components and systems.


`zox_on_add(fn, [in] core.ZoxName, [none] settings.Setting, [none] core.Dirty)`, run at the merge, on the main
thread. Settings use it (doc/tech/settings.md).

- Observe **`Dirty`**, not `Update`: `Update` stays on while an entity is dirtied again on the next frame, so its
  OnAdd doesn't fire again (a dragged slider applied only its first value, tst settings_drag).
- Keep heavy work in systems (they run on workers, an observer doesn't).
- Add the tag last, after setting what the observer reads, and not on a prefab: an instance fires as it's made,
  before its spawn function set the rest (the editor's hierarchy never listed its rows, its Target wasn't set yet).
- An observer runs the moment the tag lands, a frame sooner than a system on `Update`: check what it reads is ready
  (the grid's sizes weren't).

### 4. A pair, `zoxc_dirty(T)`

`zoxc_dirty(T)` makes `TDirty` and `TUpdate`, `zoxc_system_dirty(T)` / `zoxd_system_dirty(T)` their two systems
(src/_/flecs/mcr/dirty.c). Only when one tag isn't enough: readers in several phases on an entity with other kinds
of change. Each pair costs 2 tags and 2 systems.

### 5. A byte state, `zoxc_state(T)`

A byte: `zox_dirty_trigger` (1) → `active` (2) → `end` (3) → `none` (0), one step a frame by its increment system
(src/_/flecs/comm/state.c). Keep one when the steps are used:

- something waits on `end` (the player state machine moves on at its third frame),
- writers check "nonzero" to wait out a change in flight (the game state's 3 frame guard),
- or code reads it as "still pending" (streaming).

`zoxc_state_remove(T)` removes the byte at `end` instead of resetting it to zero, so its increment and reader queries
skip settled entities. Use it only when the idle-query saving outweighs the table moves from adding and removing the
component. `RenderDepthDirty` uses it; the much more frequent `RenderDistanceDirty` measured worse with it
([experiments](experiments.md)).

## What they cost

`tst flecs_event_costs` (src/_/flecs/tst/event_costs.c) times each in a world of its own, single threaded, 4000
frames (debug build, 2026-11-21):

| | Cost |
|---|---|
| an idle system (matches nothing) | 0.007us a frame |
| an idle observer | 0.001us a frame |
| an idle byte state (its increment system on 20 entities) | 0.44us a frame, more with more entities |
| an event handled by an observer that removes its tag | 1.3us |
| an event handled by a system that removes its tag | 2.7us |
| an event through a pair (TDirty, TUpdate, a reader) | 4.1us |

- Byte states cost while nothing happens: their increment system walks every entity that has one, every frame.
  Tags cost nothing until added.
- An idle system is nearly free (flecs skips an empty query), so a system count matters for reading the pipeline
  (and merges, tst pipeline_syncs) more than for speed.
- For an event, an observer is cheapest, a pair dearest. Rerun the test before deciding on new numbers.

### Many events a frame

`tst flecs_event_scaling`: [n] entities tagged each frame by a system (deferred, as the game does), then handled,
us a frame (debug build, 2026-11-21). Twice: bare entities, then ones with 20 components of 64 bytes (a chunk, a
character), where a tag added or removed moves the entity to another table, copying every component.

Bare entities:

| events a frame | observer | system | system, 4 threads | pair | observer, nf tag |
|---|---|---|---|---|---|
| 1 | 4.7 | 6.4 | 16.7 | 7.6 | 4.6 |
| 100 | 122 | 86 | 106 | 124 | 125 |
| 10000 | 12203 | 8590 | 7704 | 11826 | 12420 |

Entities with 20 components:

| events a frame | observer | system | system, 4 threads | pair | observer, nf tag |
|---|---|---|---|---|---|
| 1 | 5.8 | 6.9 | 18.7 | 8.5 | **4.6** |
| 10 | 24.1 | 22.4 | 37.2 | 28.2 | **15.4** |
| 100 | 218 | 178 | 213 | 222 | **125** |
| 1000 | 2226 | 1857 | 2061 | 2235 | **1234** |
| 10000 | 23446 | 34403 | 33770 | 39631 | **12672** |

- A non fragmenting tag (`zoxd_nf_tag`) doesn't move the entity: its observer stays at ~1.25us an event at any
  count and any size. On real entities it's the cheapest at every count, 1.5 to 2.7 times under a system.
- A normal tag moves the entity (twice: added, removed), so its cost grows with the entity's data: double on these,
  and systems get worse in bulk (3.4us an event at 10000, cache misses on the moved data).
- Systems only win on bare entities (they batch a table at once), or when the handler has heavy work for threads.
- So: events are **a non fragmenting tag and an observer** that removes it, few or many a frame. A system when the
  reaction is heavy work (a mesh, a light) that should run on workers, then a tag on what it should work on.
- Non fragmenting tags stay out of system queries (coding standards), one more reason they pair with observers.

## Timing

- A tag added in a system lands at the next merge: a reader in the same phase, before that merge, misses it this
  frame (and sees it next run, unless it's `Dirty`, gone by then). Match `Update` or remove-it-yourself tags there.
- A byte's "active" was the frame it was set (when its increment ran before the readers). `Dirty` matches that,
  `Update` is a frame later.
- Changing timing changes behaviour: tags in place of `GameStateDirty` let the game clean up (its camera gone)
  before the players saw the end (tst menu_flow, end_game_cleanup). Test the flows a state drives.

## Where things stand (2026-11-21)

- Tags removed by their reader, a system (heavy work, on workers): `GenerateSound`, `ProcessSound`, `CombineVox`
- Core `Dirty` / `Update`: `TriggerSound` (on sounds), every setting's change (observers on `Dirty`), texts
- Observers on a non fragmenting tag they remove: `AttachDirty` (camera_attach_event), `WindowSizeDirty`
  (viewport_resize_event), `ListDirty` (scrollbar_handle_event), `InspectorDirty`, the core `Dirty` on a hierarchy list (the editor's
  spawns), `GlyphSpawnedDirty` (dialogue voices), `AnimateTextEnded`, `ActiveStateDirty` (element_active_event, then
  element_active_link_event removes it); the ui's `Click`, `Deselect`, `Press`, `RightClick` (a cleanup observer
  removes each); settings (on the core `Dirty`)
- Pairs: `Skeleton`, `ListPosition`, `LayoutSize` (readers are bulk work: layouts, meshes, characters streaming)
- Core `Dirty` / `Update` also: grids (grid_system on Update; as an observer it laid icons out before their sizes
  settled, tst navigator_inventory)
- Non fragmenting with observers also: `InsideBlockDirty` (water splash, block step sounds, a cleanup)
- Bytes kept:
  - machines: `PlayerStateDirty`, `GameStateDirty`, `Generate`, `GenerateCharacter`, `PickedUp`
  - action timers: `ActivateBegin`, `WarmupState`, `Activate`, `CooldownState`, `TriggerActionA/B/E`,
    `ActiveActionDirty`
  - pending reads: `StreamDirty`, `StreamDirty2`, `NpcSpawnZoneDirty`, `LightOctreeDirty`. The latter two must remain
    present at zero: the NPC spawn system queries the settled value before spawning, and light queue systems use the
    component as their query anchor while workers mutate it in place. `zoxc_state_remove` would hide settled NPC chunks
    or detach nonempty light queues from their systems.
  - render events: `RenderDepthDirty` (removed when settled), `RenderDistanceDirty` (reset when settled; removal caused
    too much churn). Many writers and readers in lod streaming: a pair would cost 2 systems more each, for no fewer
    components
- Gone: `ItemDirty`, `Bounds3Dirty` (and `bounds3_enable_system`), `SettingDirty`

## Tests

| Test | Covers |
|---|---|
| sound_trigger | a sound generated reaches the mixer (GenerateSound, then Dirty / Update) |
| settings_drag | an observer on Dirty fires every frame a setting changes |
| navigator, options_toggle | ActiveStateDirty: frames and toggles light |
| menu_flow, end_game_cleanup | the game and player state machines |
| pipeline_syncs, lint_systems | merges and systems |

## Refactor log, before and after

How to measure one: `lint_systems` (systems and observers in the source), `pipeline_syncs` (the game's pipeline
systems, observers registered, merges). Count observers with systems: both are code flecs runs, a system turned
into an observer isn't one less thing to keep.
and the tests the change drives, their own time (`[tst] running` to `PASSED` in tst/<name>.log). Those are mostly
waits, so they show nothing got slower; the event costs themselves are in flecs_event_costs / flecs_event_scaling.

- 2026-11-21, ui events Click, Deselect, Press, RightClick: their Trigger tags and 8 swap / remove systems gone, the
  6 readers observers (light ui work), a cleanup observer removes each. Select keeps its pair (tooltip_select_system
  stays a system, a fast flick lost text as an observer); Begin / End / Exit too (model node readers are heavy).

  | | before | after |
  |---|---|---|
  | systems + observers (lint_systems) | 580 + 86 = 666 | 566 + 96 = 662 |
  | the pipeline's systems / merges | 436 / 11 | 434 / 11 |
  | tags | Trigger + event, 8 | 4 |
  | navigator, mouse_click, tooltips (s) | 24.4, 1.35, 17.2 | 21.8, 1.31, 16.7 |
  | scroll_wheel, options_toggle, menu_flow (s) | 1.16, 0.82, 26.6 | 1.13, 0.81, 27.5 |

- The day, 2026-11-21 (a7d8d3ff0 to 97b08de95): systems 606 to 566, observers 66 to 96, together 672 to 662; byte
  states 32 to 19, the pairs' and event tags fewer (see above). Most systems became observers (they cost nothing
  idle), the drop in total is the swap, remover and increment systems gone.

- 2026-11-21, the dirty pairs (doc/plans/dirty_pairs.md): LayoutPosition removed (21 writers, no live reader: each
  add moved a table twice), Grid on the core Dirty / Update (one grid_system, laid out at spawn), InsideBlock one non
  fragmenting tag with 2 observers and a cleanup (it read Update and fired once a walk through grass). Dead copies
  of grid, glyph, layout, inside block sound and icon label systems removed.

  | | before | LayoutPosition | Grid | InsideBlock |
  |---|---|---|---|---|
  | pipeline systems / observers (run time) | 436 / 107 | 434 / 107 | 431 / 107 | 430 / 108 |
  | pairs (tags) | 6 (12) | 5 (10) | 4 (8) | 3 (6), +1 nf tag |
  | perf_fly release, systems ms (2 runs) | 27.2, 21.5 | 22.4, 25.5 | 26.5, 19.4 | 22.0, 22.1 |

  perf_fly varies 19 to 27ms run to run (its world, streaming), the same range after: no cost. lint_systems stays
  566 (it skips systems made by macros, as the pairs' removers).

