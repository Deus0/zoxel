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
entity a set of components. A module registers the components that save, by `zox_id`, with one line; the saves
module reads any entity's data through those ids. It knows nothing about items, stats or villagers. A new feature
(reputation, memories, a pet's tricks) saves by registering its components: no format change, no code in saves.
Components added, removed or changed in shape between builds still load (the dictionary, below).

## Pieces

| Piece | What | Where |
|---|---|---|
| `Saver` | the root a file starts at (a player, a villager, a boss, a pet's owner) | saves/com, exists |
| `SaveKey` | a 2 byte id unique in its root, given once when a child joins the tree, kept for life (0 the root) | saves/com |
| `zox_saved(T)` | registers a component or tag: its `zox_id`, name, size into the saves list, a line in its module | each module |
| saves list | a plain array in saves: id, name, size, lod (highest `SimulationLod` written at, default 0), and rarely a write and read fn where raw bytes won't do (transforms). No entities | saves/fun |
| `components.txt` | the dictionary: each saved component's name and size, a line each, loaded and matched at game start | a realm file |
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
5. **Lod and kind pick components, not code.** Each saved component has a lod in the saves list; a far root writes only
   what it still simulates (its transform). A root tagged `SaveTransform` writes only its transform whatever its lod
   (monsters: the rest regenerates from their seed); bosses and pets don't have it and save everything. Later,
   headless simulation of outer chunks uses the same entries, fewer components written.

## Entries

```
entry   key (2 bytes), save id (1 byte), size (1 byte), size bytes
```

- Save id: the component's line in the realm's `components.txt`. Flecs ids change between builds and with module
  order; names don't.
- The dictionary is loaded once, when the game starts (the realm loads), and matched by name against the saves list:
  each list entry gets its save id (writing), and an array of save id to list entry is made (reading). After that
  every entry is an array lookup by index, no names, no searching, no flecs id indexed arrays.
- Changes between builds, all handled at that match:
  - a new component registered: appended to the dictionary (the next id), the file rewritten; ids never move.
  - a component gone (unregistered, renamed): its name maps to nothing, its entries are skipped by their size, one
    warning. The rest of the save loads.
  - a component changed shape (its size differs from the dictionary's): its entries are skipped, the value comes from
    its meta, one warning; or, if its module gave a read fn, that fn gets the old bytes and size to convert. The
    dictionary takes the new size once it's written in the new shape.

- An npc home file prefixes each entry with the npc's slot in that home (1 byte).
- Reading an entity: walk the saves list, check the entity has each id and get its bytes (`ecs_get_id`, the list's
  size). The list is walked, not the entity's type: non fragmenting tags and links (`DontFragment`, most links here)
  aren't in a table's type.
- Values: a component's bytes as they are. Single value components (the project's rule) make this the common case:
  `zox_saved(Quantity)` needs no code. A few give a write and read fn: quantized transforms (3 int16 offset from the
  home chunk, a heading byte, instead of 6 floats).
- The difference from the meta, checked dynamically: a component is written only if the entity owns it
  (`ecs_owns_id`) and its bytes differ from its meta's (memcmp), or the meta lacks it.
- Tags: an entry of size 0 (present).
- Links (flecs pairs, a registered relationship): a link to another saved entity is saved as its key (in the same root), or its root's id and key (another
  root: a player, a home's npc). A link to a realm thing (a meta, a block, an item kind) is its index in a realm
  name table (`items.txt`, `stats.txt`, like blocks.txt), so realm edits remap instead of breaking saves. On load
  links resolve after the whole tree spawns.
- Structure, a few reserved ids:

| save id | Meaning | Data |
|---|---|---|
| 0 | meta: this key is an instance of a realm thing, and its parent | realm index (2), parent key (2) |
| 1 | removed: a component or tag gone | the save id removed (1); removing 0 removes the entity and its children |
| 2.. | registered components and tags, by their `components.txt` line | their bytes |

- Load: entries are read, the tree built: each key with a meta spawns as an instance of it under its parent, then
  its components are set (or removed). Removing 0 on key 0 drops the whole root (a villager dying, for now: its home
  spawns it again as generated).
- Sizes come from the data, not the format: the header is 4 bytes, a byte component 5 (an item's quantity), a new
  item 8 + its changes, a moved villager 11.
- An unknown save id is skipped by its size: older builds read newer saves, losing only what they don't know.

## Dirty

- `SaveDirty` on an entity is the one signal. Where it comes from:
  - Components set with `zox_set`: `zox_saved` also makes an OnSet observer for its component that adds it, nothing
    more for modules to do.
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
- Saves read components by id (`ecs_get_id` with `zox_id`) instead of typed `zox_get`: the module stays generic, at
  the cost of no type checks in it.
- Renaming a saved component loses its saved values unless its module gives a read fn (alpha: accepted, like
  blocks).

## Steps

1. saves: `zox_saved`, the saves list, `components.txt` and its match, entries, log apply, compaction. tst: save_log
   (round trip, last wins, removals, a component added, gone and resized between two saves, compaction same result,
   byte counts).
2. Trees: `SaveKey`, meta entries from `IsA`, spawning a tree on load, links resolved after. tst: save_tree (a root
   with nested children and links between them, saved, deleted, loaded, the same).
3. Dirty: the OnSet observers, the generic save system, `SaveBuffer`, flush. tst: one child of hundreds changed,
   only its bytes appended.
4. The player as the first root: transform, items, stats, quests opt in; player.dat's struct and per frame hash go.
   tst: player_save (change items and stats, continue, match) and the existing continue tests.
5. Npcs: `Saver` on villagers, home logs, the despawn flush, `SaveTransform` on monsters. tst: villager_save (give an
   item, walk away until it despawns, come back, it has it).
6. `SimulationLod` in core, lods in the saves list.
7. A stress test: thousands of villagers with logs, write and read times, bytes on disk (the todo.md item).

## Decisions (2026-11-28)

- Children save alone: a character can have hundreds; one item used writes only that item.
- Designed around the ecs: components registered by `zox_id` and read dynamically, instances save their difference
  from their meta (checked by memcmp), no fixed fields, no save id table in code, no entities for components.
- The dictionary (names and sizes) loads at game start and is matched to this build: new, gone and reshaped
  components handled there.
- `SimulationLod` goes in core, later drives headless simulation (outer chunks).
- Monsters save their transform only, bosses and pets everything, critters nothing.
- A villager dying drops its save for now (spawns again as generated); long term undecided.
