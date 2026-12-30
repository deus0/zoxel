# What Zoxel is

Zoxel blends favourite games together, and tries to elevate the craft of each.

At its core is one idea: **infinite seeds, infinite worlds**. A seed is all it takes, and out of it grows a whole world to live in, its lands, people, creatures, history and
songs, that nobody has seen before.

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
- **More alive than a game usually is** (2026-12-29): creatures move and choose as living things do, not by a script everyone can see through. Small brains
  steer them, muscles move them, and they find their own way, so no two do the same thing the same way.
- **Cube worlds**: a world is a six sided cube, or endless as an option of its realm (decided 2026-12-22, not built: worlds
  are flat and endless now).
- **An old world beneath** (2026-12-30): under the bright young world people live in lies an ancient one, and the deeper you dig the older it gets. Ruins, ships and
  machines show through here and there, and nobody explains them ([history.md](https://github.com/deus0/zox/blob/master/doc/design/history.md#the-old-world-beneath)).
- **Everything generated**: terrain, characters, their body parts, voices, songs. The same shape and style run through all of it, so every world is new and still zoxel's.
- **An alien place**: a world that feels foreign. Npcs babble their own languages (the dialogue is a
  translator), only major cities share a common tongue (see [ideas.md](https://github.com/deus0/zox/blob/master/doc/todo/ideas.md#future)).
- **Craft in the details**: sound and feel matter, Hollow Knight like instruments, songs composed like
  dungeons, a jingle for a level up, an item that pops when it drops.

## Systems

| System | Status | Docs |
|---|---|---|
| Voxel terrain, digging and placing | playable | [chunks.md](https://github.com/deus0/zox/blob/master/doc/modules/chunks.md), [blocks.md](https://github.com/deus0/zox/blob/master/doc/modules/blocks.md) |
| Characters, body parts, skeletons | playable | [characters.md](https://github.com/deus0/zox/blob/master/doc/modules/characters.md), [bones.md](https://github.com/deus0/zox/blob/master/doc/modules/bones.md) |
| Combat, skills, stats, levels | playable | [stats.md](https://github.com/deus0/zox/blob/master/doc/modules/stats.md) |
| Quests and dialogue | playable | [nodes.md](https://github.com/deus0/zox/blob/master/doc/modules/nodes.md) |
| Npc voices, music, 3D sound | playable | [audio.md](https://github.com/deus0/zox/blob/master/doc/modules/audio.md) |
| Items, inventory, crafting | in progress | [gameplay.md](https://github.com/deus0/zox/blob/master/doc/todo/gameplay.md#items-and-placing) |
| Towns and villager jobs | towns playable, jobs planned | [world.md](https://github.com/deus0/zox/blob/master/doc/todo/world.md#towns) |
| Genetics, breeding, affection | planned | [ideas.md](https://github.com/deus0/zox/blob/master/doc/todo/ideas.md#new) |
| Raising pals | planned | [ideas.md](https://github.com/deus0/zox/blob/master/doc/todo/ideas.md#new) |
| Catching pals with Zoxballs | playable | [pals.md](https://github.com/deus0/zox/blob/master/doc/modules/pals.md) |
| Alien languages | future | [ideas.md](https://github.com/deus0/zox/blob/master/doc/todo/ideas.md#future) |
| Multiplayer | in progress: lan rooms, shared edits | [engine/networking.md](https://github.com/deus0/zox/blob/master/doc/modules/networking.md), [plans/networking.md](https://github.com/deus0/zox/blob/master/doc/plans/networking.md) |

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

## More ideas

- More natural mountains
- Rivers
