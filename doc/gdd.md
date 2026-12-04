# Game Design

Zoxel blends favourite games together, and tries to elevate the craft of each.

## The Blend

| Game | What Zoxel takes from it |
|---|---|
| **Dwarf Fortress** | a simulated world: regions, populations, towns, npcs with lives, families and grudges |
| **World of Warcraft** | the rpg: quests from npcs, combat, skills, stats, levels, loot |
| **Minecraft** | a voxel world to dig, build and craft in, generated forever |
| **Sonic Chao** | creatures you raise: they grow, change with care, breed, and get attached to you |
| **Pokemon** | catching and summoning creatures (zoxballs), a creature catalogue to fill |

Also inspired by: Warcraft, Cube World, Age of Empires, Slime Rancher, Runescape, Hollow Knight,
Hyperlight Drifter.

## Pillars

- **A living world**: npcs aren't props. They have voices, needs, affection and hostility, clans and
  families. A world that runs without you, that you step into.
- **Everything generated**: terrain, characters, their body parts, voices, songs. Every seed a new world.
- **An alien place**: a world that feels foreign. Npcs babble their own languages (the dialogue is a
  translator), only major cities share a common tongue (see [todo.md](todo.md#future)).
- **Craft in the details**: sound and feel matter, Hollow Knight like instruments, songs composed like
  dungeons, a jingle for a level up, an item that pops when it drops.

## Systems

| System | Status | Docs |
|---|---|---|
| Voxel terrain, digging and placing | playable | [chunks.md](tech/chunks.md), [blocks.md](tech/blocks.md) |
| Characters, body parts, skeletons | playable | [characters.md](tech/characters.md), [bones.md](tech/bones.md) |
| Combat, skills, stats, levels | playable | [stats.md](tech/stats.md) |
| Quests and dialogue | playable | [nodes.md](tech/nodes.md) |
| Npc voices, music, 3D sound | playable | [audio.md](tech/audio.md) |
| Items, inventory, crafting | in progress | [todo.md](todo.md#items-and-placing) |
| Towns and villager jobs | towns playable, jobs planned | [todo.md](todo.md#towns) |
| Genetics, breeding, affection | planned | [todo.md](todo.md#new) |
| Pets and raising creatures | planned | [todo.md](todo.md#new) |
| Catching and summoning | planned | [Goals](#goals) |
| Alien languages | future | [todo.md](todo.md#future) |
| Multiplayer | in progress: lan rooms, shared edits | [engine/networking.md](engine/networking.md), [plans/networking.md](plans/networking.md) |

## The Quest Loop

The first full loop, from [Goals](#goals):

1. An npc shows `!`, it has a quest.
2. Talk to them, the dialogue offers it. The marker turns to a gray `?`.
3. Slay the slimes, loot the cookies.
4. The `?` turns yellow, the quest is done. Return and talk to them.
5. Hand it in: a jingle, particles, xp and money.

Steps 1 to 4 play (tst quest_dialogue). Handing in gives the quest's reward item, with a jingle
(quests/fun/reward.c, quests/eve/action.c).

## Goals
- Less daily goals & game design

- Done: water blocks, outlines on models, the load ui (dates, play time, sorted), the quest play flow
- Item Voxes
- Drop Item (button)
- Save Games (More IO)
- Caves
- Overworld Towers (with monsters)
- Overworld Dungeons
- Combat Log
- Lore (pokedex like hollow knight)
- Catch & Summoning Mechanics (capture monsters using Zoxballs)
- Multiplayer
