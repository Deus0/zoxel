# Plan: saving entities (draft 2026-11-28)

Entities save what they are, starting from a root entity, as light records that hold only what differs from what
the realm would generate. Current formats are in [tech/saves.md](../tech/saves.md); this plan covers the todo.md items
"characters need io" and "save and load the player: items, stats, skills, quests".

## Today

- `player.dat`: a raw `SaveDataCharacter` (24 bytes: position, euler), written when its hash changes
  (character_save_system, every frame it hashes).
- Chunks: an octree, then sections `id, size, bytes`. An unknown id stops the read. `SaveDirty` writes once
  (chunk3_save_dirty_system).
- Nothing else of a character is saved: items, stats, skills, quests, villagers.
- Tags already in saves/com: `Saver`, `SaveDirty`, `Saving`, `Loading`, `Loaded`, `SaveHash`. save_begin_system is
  generic but unused by characters.
- Npcs regenerate: a home chunk spawns its npcs from its seed (npcs/sys/spawn.c, `NpcHome`), they're deleted past the
  spawn distance (npc_despawn_system), and the home spawns the missing ones again when it's back.

## The idea

Saving follows the ecs, not a list of fields. A save is a tree of entities (a root and its children, any depth), each
entity a set of components. Modules opt components in; the saves module knows nothing about items, stats or
villagers. A new feature (reputation, memories, a pet's tricks) saves by tagging its components, no format change.

## Pieces

| Piece | What | Where |
|---|---|---|
| `Saver` | the root a file starts at (a player, a villager, a boss, a pet's owner) | saves/com, exists |
| `SaveKey` | a 2 byte id unique in its root, given once when a child joins the tree, kept for life (0 the root) | saves/com |
| `zox_save(T, id)` | a component or tag opts in, with a save id fixed forever (flecs ids change between builds) | each module |
| `SaveDirty` | an entity with changes to write (nf tag) | saves/com, exists |
| `SaveBuffer` | bytes waiting on a root, with a lock (children write into it from workers) | saves/com |
| `SimulationLod` | a byte, by distance like `TunkLod`, 0 full | core (src/_/com) |

## Rules

1. **A tree saves under its root.** Children at any depth (items in a bag in an inventory) write into the root's
   file, never files of their own. Not under a `Saver`: never saved (critters, particles, ui).
2. **An entity saves alone.** A changed entity writes only its own changed components, not its root or siblings:
   one item used writes that item's few bytes, of a character with hundreds of children.
3. **Instances save their difference.** An entity made from a meta (its `IsA` target: a realm item, stat, character
   meta) saves its meta as a reference and then only the components it changed. Unchanged ones come from the meta
   again on load. An entity untouched since spawning saves nothing; a villager regenerated from its home seed
   with no entries is the villager as generated.
4. **The file is an append log.** Changes append; nothing is rewritten mid play. On load entries apply in order, the
   last for a key and save id wins. Compaction rewrites a file with only the live entries when it's over twice their
   size: on load, at despawn or a game's end.
5. **Lod and kind pick components, not code.** Each `zox_save` has a min `SimulationLod`; a far root writes only
   what it still simulates (its transform). A root tagged `SaveTransform` writes only its transform whatever its lod
   (monsters: the rest regenerates from their seed); bosses and pets don't have it and save everything. Later,
   headless simulation of outer chunks uses the same entries, fewer components written.

## Entries

```
entry   key (2 bytes), save id (1 byte), size (1 byte), size bytes
```

- An npc home file prefixes each entry with the npc's slot in that home (1 byte).
- Values: a component's bytes as they are. Single value components (the project's rule) make this the common case:
  `zox_save(Quantity, 3)` needs no code. A few register a write and read fn: quantized transforms (3 int16 offset
  from the home chunk, a heading byte, instead of 6 floats) and links.
- Tags: an entry of size 0 (present).
- Links: a link to another saved entity is saved as its key (in the same root), or its root's id and key (another
  root: a player, a home's npc). A link to a realm thing (a meta, a block, an item kind) is its index in a realm
  name table (`items.txt`, `stats.txt`, like blocks.txt), so realm edits remap instead of breaking saves. On load
  links resolve after the whole tree spawns.
- Structure, a few reserved ids:

| save id | Meaning | Data |
|---|---|---|
| 0 | meta: this key is an instance of a realm thing, and its parent | realm index (2), parent key (2) |
| 1 | removed: a component or tag gone | the save id removed (1); removing 0 removes the entity and its children |
| 2.. | components and tags that opted in | their bytes |

- Load: entries are read, the tree built: each key with a meta spawns as an instance of it under its parent, then
  its components are set (or removed). Removing 0 on key 0 drops the whole root (a villager dying, for now: its home
  spawns it again as generated).
- Sizes come from the data, not the format: the header is 4 bytes, a byte component 5 (an item's quantity), a new
  item 8 + its changes, a moved villager 11.
- An unknown save id is skipped by its size: older builds read newer saves, losing only what they don't know.

## Dirty

- `SaveDirty` on an entity is the one signal. Where it comes from:
  - Components set with `zox_set`: an OnSet observer for each saved component adds it, nothing for modules to do.
  - Components written in place by systems (most hot data: transforms, stats): the writing system adds it where the
    change is meaningful (an item used, a stat levelled), as chunks do now. Transforms: on settling, not every frame.
  - A child spawned into or removed from a tree: its meta or removal entry, from an observer on its parent link.
- The entity's save system (one, generic, on workers) writes its dirty saved components into its root's
  `SaveBuffer` and flags the root. One flush system appends each flagged root's buffer to its file, one `fwrite` a
  root, a capped number a frame (120fps budget).
- An npc despawning with bytes not flushed: an OnRemove observer flushes first.
- A game ending or the app closing: every buffer flushes.

## Files

- Players: `player.dat`, `player_<n>.dat` as now, as logs.
- Npcs: one log a home chunk, `npcs_<x>_<y>_<z>.dat` next to its chunk file, read when the home spawns its npcs. A
  thousand villagers in a few hundred small files.
- A root's id for links from other roots: a player by its file, an npc by its home and slot.

## Flags (engine patterns bent)

- `SaveBuffer` has a lock: children of one root write into it from workers in the same frame. The other way, save
  systems on the main thread, breaks the phase rules.
- Save ids are a second id space beside flecs ids, fixed forever: the price of saves surviving builds.

## Steps

1. saves/fun: entries, `zox_save` and its table, write and read fns, log apply, compaction. tst: save_log (round
   trip, last wins, removals, unknown ids skipped, compaction same result, byte counts).
2. Trees: `SaveKey`, meta entries from `IsA`, spawning a tree on load, links resolved after. tst: save_tree (a root
   with nested children and links between them, saved, deleted, loaded, the same).
3. Dirty: the OnSet observers, the generic save system, `SaveBuffer`, flush. tst: one child of hundreds changed,
   only its bytes appended.
4. The player as the first root: transform, items, stats, quests opt in; player.dat's struct and per frame hash go.
   tst: player_save (change items and stats, continue, match) and the existing continue tests.
5. Npcs: `Saver` on villagers, home logs, the despawn flush, `SaveTransform` on monsters. tst: villager_save (give an
   item, walk away until it despawns, come back, it has it).
6. `SimulationLod` in core, min lods in `zox_save`.
7. A stress test: thousands of villagers with logs, write and read times, bytes on disk (the todo.md item).

## Decisions (2026-11-28)

- Children save alone: a character can have hundreds; one item used writes only that item.
- Designed around the ecs: components opt in, instances save their difference from their meta, no fixed fields.
- `SimulationLod` goes in core, later drives headless simulation (outer chunks).
- Monsters save their transform only, bosses and pets everything, critters nothing.
- A villager dying drops its save for now (spawns again as generated); long term undecided.
