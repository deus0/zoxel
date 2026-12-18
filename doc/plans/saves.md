# Plan: saving entities (draft 2026-11-28)

Entities save what they are, starting from a root entity, as light records that hold only what differs from what
the realm would generate. Current formats are in [saves.md](../modules/saves.md); this plan covers the next.md items
"characters need io" and "save and load the player: items, stats, skills, quests".

## Today

- `player.dat`: a raw `SaveDataCharacter` (24 bytes: position, euler), written when its hash changes
  (character_save_system, every frame it hashes).
- Chunks: an octree, then sections `id, size, bytes`. An unknown id stops the read. `SaveDirty` writes once
  (chunk3_save_dirty_system).
- Nothing else of a character is saved: items, stats, skills, quests, villagers.
- Tags already in saves/com: `Saver`, `SaveDirty`, `Saving`, `Loading`, `Loaded`, `SaveHash`. save_begin_system is
  generic but unused by characters.
- The generic implementation has portable typed serialization, persistent IDs, initial tree snapshots with
  prefab differences, and framed incremental records for caller-supplied field changes and branch additions
  or removals. Replay handles interrupted tails, and unloaded journals can be compacted explicitly.
  The current records use qualified ECS paths directly. An opt-in `Saver` owns its locked file,
  can resume a recovered journal, and queues field and branch changes for a parallel save phase.
  Managed loads compact journals when a fresh snapshot is at most half their committed size.
  A managed load group reconstructs its trees before resolving links, including cross-journal cycles.
  Before appending, the dirty pipeline compares notified fields against committed records and
  omits values and relationship targets that are already saved.
  Managed unload flushes the live tree before destroying it, and engine shutdown drains the
  remaining managed journals. Replay skips obsolete field definitions and validates each new
  member's persistent identity once before applying its prefab.
  Snapshots record removed prefab defaults and omitted structural slots. Replay reconciles
  keyed prefab children before restoring IDs and resolves persistent links after the tree
  exists. Raising Save LOD queues newly eligible fields.
  The save phase budgets work per worker between journal transactions.
  The planned component dictionary remains a future step.
- Replay creates members in parent order and validates each identity in the live ECS.
  A bulk creation pass would still need to detect collisions with all live entities and
  make parent identities available before linking. Deferred link resolution supports
  targets created later in replay or in another journal in the load group.
- Unchanged-value checks scan the committed history. Managed reopen evaluates the existing
  compaction threshold, and long-lived journals can be compacted after unload. Splitting an
  oversized journal across frame budgets would require changes to transaction boundaries.
- Npcs regenerate: a home chunk spawns its npcs from its seed (npcs/sys/spawn.c, `NpcHome`), they're deleted past the
  spawn distance (npc_despawn_system), and the home spawns the missing ones again when it's back.

## The idea

Saving follows the ecs, not a list of fields. A save is a tree of entities (a root and its children, any depth), each
entity a set of components. Components are entities in flecs, with their name and size already on them: a module
tags the ones that save with `Saved` (one line, on `zox_id(T)`), and the saves module reads any entity's data
through those ids, using what flecs has (`ecs_get_name`, type info), nothing kept beside it. It knows nothing about items, stats or villagers. A new feature
(reputation, memories, a pet's tricks) saves by registering its components: no format change, no code in saves.
Components added, removed or changed in shape between builds still load (the dictionary, below).

Core's `ID` is the unsigned 64-bit persistent alternative to Flecs runtime entity IDs. Zero means unassigned.
Call `assign_entity_id` only for entities that need persistence and `restore_entity_id` when recreating a saved
entity. Prefab instances acquire their own identities. `resolve_entity_id` queries ECS directly. ECS parent and
link relationships describe ownership, and the component dictionary maps component definitions only. ECS
remains the sole registry of live entities and their identities.

Allocation currently checks the loaded world. A future realm loader must also account for IDs belonging to
unloaded entities before accepting newly allocated values. Persistent records remain authoritative for those IDs.

## Pieces

| Piece | What | Where |
|---|---|---|
| `Saver` | the root a file starts at (a player, a villager, a boss, a pet's owner) | saves/com, exists |
| `ID` | persistent identity for roots and children that need to be saved | core/com |
| `Saved` | a tag on a component's entity, `zox_id(T)`: it saves. Name and size come from flecs | saves/com |
| `SaveLod` | persistence detail level that selects which components to write, independent of simulation detail | saves/com |
| `SaveFns` | on a component's entity, rare: write and read fns where raw bytes won't do (transforms) | saves/com |
| `components.txt` | the dictionary: saved component names, a line each, matched at game start | a realm file |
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
   last for an entity ID and component code wins. Compaction rewrites a file with only the live entries when it's over twice their
   size: on load, at despawn or a game's end.
5. **Persistence and simulation select detail independently.** Save LOD selects which components to write.
   Simulation LOD selects which systems run. A root tagged `SaveTransform` writes only its transform. Bosses
   and pets can retain more components according to their persistence policy.

## Entries

```
entry   entity ID (8 bytes), component code (1 byte), size (1 byte), size bytes
```

- Component code: the component's line in the realm's `components.txt`. Flecs ids change between builds and with module
  order; names don't.
- The dictionary holds names only: sizes are already in every entry, and in flecs. It's loaded once, when the game
  starts (the realm loads), and matched by name to this build's `Saved` components: an array from component
  code to component ID (reading), and the code of each saved component (writing).
- Changes between builds, matched and dropped:
  - a new component tagged: appended to the dictionary (the next id); ids never move.
  - a component gone (untagged, renamed): its name maps to nothing, its entries are skipped by their size.
  - a component changed shape (an entry's size isn't the component's size now): that entry is skipped, the value
    comes from its meta; or its `SaveFns` read fn gets the old bytes and size to convert.
  - Warnings: dropped data on the player's character (and its children) or the realm is a warning, in the log and
    on the load (a message: what was lost, so a player knows their save changed). Dropped data on npcs is silent
    (`zox_logv`): they regenerate.

- Reading an entity: walk the saved components (collected once from the `Saved` tag at start), check the entity has
  each and get its bytes (`ecs_get_id`, the size from its type info). Walked, not the entity's type: non fragmenting tags and links (`DontFragment`, most links here)
  aren't in a table's type.
- Values: a component's bytes as they are. Single value components (the project's rule) make this the common case:
  tagging `Quantity` needs no code. A few give `SaveFns`: quantized transforms (3 int16 offset from the
  home chunk, a heading byte, instead of 6 floats).
- The difference from the meta, checked dynamically: a component is written only if the entity owns it
  (`ecs_owns_id`) and its bytes differ from its meta's (memcmp), or the meta lacks it.
- Tags: an entry of size 0 (present).
- Links (flecs pairs, a registered relationship): a link to another saved entity records that entity's persistent
  ID. A link to a realm thing (a meta, a block, an item kind) is its index in a realm
  name table (`items.txt`, `stats.txt`, like blocks.txt), so realm edits remap instead of breaking saves. On load
  links resolve after the whole tree spawns.
- Structure, a few reserved ids:

| component code | Meaning | Data |
|---|---|---|
| 0 | meta and ownership for this entity | realm index (2), parent ID (8) |
| 1 | removed: a component or tag gone | the component code removed (1); removing 0 removes the entity and its children |
| 2.. | registered components and tags, by their `components.txt` line | their bytes |

- Load: each entity ID with a meta entry is recreated as an instance under its parent and restored with its
  original ID. The root's ID identifies the tree. Removing the root's meta entry removes the tree.
- The proposed entry header is 10 bytes. A one-byte scalar such as quantity would take 11 bytes.
- An unknown component code is skipped by its size.

## Dirty

- `SaveDirty` on an entity is the one signal. Where it comes from:
  - Components set with `zox_set`: an OnSet observer for each `Saved` component (made at start) adds it, nothing for
    modules to do.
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
- Persistent NPCs each have a log named by their Core `ID` within the realm. Home ownership is represented in
  ECS when loaded and recorded with the NPC's state for later recreation.

## Flags (engine patterns bent)

- `SaveBuffer` has a lock: children of one root write into it from workers in the same frame. The other way, save
  systems on the main thread, breaks the phase rules.
- Saves read components by id (`ecs_get_id` with `zox_id`) instead of typed `zox_get`: the module stays generic, at
  the cost of no type checks in it.
- Renaming a saved component loses its saved values (alpha: accepted, like
  blocks).

## Steps

1. saves: `Saved`, `SaveLod`, `SaveFns`, `components.txt` and its match, entries, log apply, compaction. tst: save_log
   (round trip, last wins, removals, a component added, gone and resized between two saves, compaction same result,
   byte counts).
2. Trees: Core `ID`, meta entries from `IsA`, spawning a tree on load, links resolved after. tst: save_tree (a root
   with nested children and links between them, saved, deleted, loaded, the same).
3. Dirty: the OnSet observers, the generic save system, `SaveBuffer`, flush. tst: one child of hundreds changed,
   only its bytes appended.
4. The player as the first root: transform, items, stats, quests opt in; player.dat's struct and per frame hash go.
   tst: player_save (change items and stats, continue, match) and the existing continue tests.
5. Npcs: `Saver` on villagers, individual NPC logs, the despawn flush, `SaveTransform` on monsters. tst: villager_save (give an
   item, walk away until it despawns, come back, it has it).
6. `SimulationLod` in core, `SaveLod` on components.
7. A stress test: thousands of villagers with logs, write and read times, bytes on disk (the next.md item).

## Decisions (2026-11-28)

- Children save alone: a character can have hundreds; one item used writes only that item.
- Designed around the ecs: components tagged `Saved` on their own entities (`zox_id`), read with what flecs already
  has (name, size), instances save their difference from their meta (memcmp), no fixed fields, no extra data kept.
- The dictionary (names only) is matched at game start; new components appended, gone or reshaped ones dropped. A
  warning when the player's character or the realm lost data, silent for npcs.
- `SimulationLod` goes in core, later drives headless simulation (outer chunks).
- Monsters save their transform only, bosses and pets everything, critters nothing.
- A villager dying drops its save for now (spawns again as generated); long term undecided.
