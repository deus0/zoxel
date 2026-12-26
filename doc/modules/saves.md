# Saves

How a game is saved and loaded: the folders, each file's layout, and what writes and reads it. Zoxel is in alpha:
save formats change without keeping older saves loading. Every format has an io test.

## Folders

- Saves root: `~/.local/share/zoxel` (Linux), `%USERPROFILE%\AppData\Local\zoxel` (Windows), the app's files dir
  (Android). Tests use `/tmp/zoxel_nosaves_<pid>` (`--nosaves`, src/saves/fun/terminal.c), deleted after the run.
- One folder a realm, named by its seed: `<root>/zoxel/<seed>/`. Its path is the realm's `FolderPath`.
- `~/.config/zoxel/settings.cfg`: the player's settings (src/settings), not part of a realm.

## Asset loading

The app's Saves-owned `FileManager` discovers the registered `FileType` prefabs and parents typed file jobs. Each resource
module owns its file types and importer systems; Saves does not call those modules. A job is also the asset entity, with its
`FolderPath`, a `FileTypeLink`, the module's asset tag and Saves' `Loading` state. Sounds, textures, vox models, shader
sources and font styles pre-create their entities and children, then their threaded importer systems fill the asset data in
the existing pre-physics phase. Workers never create entities or keep `FILE*` handles in components.
Completion swaps `Loading` for `Loaded`; once no job is loading, the manager gains `FilesReady`. Apps and players initialize
immediately, while HUDs observe `FilesReady` before emitting `ScreenReady` and starting the game menu. Thus importers share
one IO/state boundary without a callback registry, and gameplay cannot start with half-loaded assets. `boot_menu` covers this
readiness relationship; file modification watching is planned in next.md.

Shader sources use the same jobs. Rendering records the GPU's UBO limit on the manager from the main thread; workers only
read and transform source text. Modules spawn `ShaderRequest` or `MaterialRequest` entities with their source filenames.
Once files are ready, Rendering's immediate `zoxp_gpu_upload` system compiles and links them, emits `ShaderReady` or
`MaterialReady`, and a later ordered system publishes the initial `ShadersReady` state. The GPU system sleeps while idle and
request observers wake it, so game modules can spawn resources after boot without a recurring pipeline merge. That initial
publication lets HUDs emit `ScreenReady`; render-texture creation still uses its recovery path for missing camera textures.
`shader_requests` covers a material spawned after the initial boot gate.

## A realm's files

| File | What | Written | Read |
|---|---|---|---|
| `realm.txt` | seed, name, seconds played, last played | a new realm, loading it, ending a game | the load menu, loading |
| `blocks.txt` | each block index's persistent ID, a line each | after the realm's blocks generate | the same, to remap chunks |
| `chunk_<x>_<y>_<z>.dat` | a chunk's voxels and block data | edited chunks, on save | the chunk streaming in |
| `player.journal` | the player's character tree: place, seed, bed, stats, skills, quests, items, slots, portals | its changes, each save phase | a continued game |
| `pals/<player>/<ID>.journal` | a pal: the caught character's own tree ([pals.md](pals.md#saves)) | its changes, each save phase, and as it's put away | a continued game |
| `player.dat` | an older realm's character: position, heading, bed | no longer | migrating a realm without a journal |

### realm.txt

Plain text, a `key value` line each (src/saves/fun/realm_info.c, `RealmInfo`):

```
seed 2105344050
name Zokamel
played 3600
last 1763200000
```

- `played` adds the time since entering or loading the realm when a game ends (`realm_info_played`).
- The load menu lists realms by `last`, newest first, its name on the button, its seed and time played in its
  tooltip.
- tst: realm_info, menu_flow (the typed name saved).

### blocks.txt

A line an index, the block's persistent ID: `block_dirt`, a second dirt `block_dirt_2` (`block_id_of`, src/blocks/fun/_.c).
It is the block's entity name under its realm, the same each load whatever its seed or look. Voxels store their block's index in the realm's `BlockLinks`; when blocks are
added or reordered the indices move, so a realm compares its saved table with its blocks and rewrites its saved
chunks through a remap (src/chunks/chunks3/io/sys/block_table.c). A block gone from the realm loads as air.
A table from before IDs (`<name> <seed>` a line) reads as the first block of each name.
tst: block_gone (3 blocks, one gone), block_shifts (a world saved and loaded as blocks are added, shuffled and removed), block_table_older,
block_table_remap.

### chunk files

Binary (src/chunks/chunks3/io): the octree, then sections.

```
octree    each node, depth first: value (1 byte), has children (1 byte), then its 8 children if it has
sections  zero or more, until the file ends:
          1: id (1 byte), size (2 bytes), then size bytes
          2: id (1 byte), then an octree as above
```

- Section 1, block data: the chunk's `BlockDatas` buffer as it is in memory: entries of position (3 bytes), length
  (1 byte), data (1 to 255 bytes). For the few voxels that need data: a bed's or door's direction (its base), a
  filler's offset back to its base, later a door's state or a sign's text. A larger thing (a chest's items) would
  keep an id here and its own file.
- Section 2, what's switched on: the chunk's `ActiveOctree` (a door open, a gravity cube on), as the voxels' octree.
- A chunk with no block data, or nothing on, writes no section for it: its file is its octree only.
- An unknown section id stops the read (a warning), so new sections can follow.
- Only edited chunks save (`Edited`, chunk3_save_system); unedited ones regenerate from the realm's seed.
- An edited chunk is written when a voxel changes (`ChunkUpdate`), or when only its block data changes (a door
  toggled: `SaveDirty`, chunk3_save_dirty_system, written once).
- Block data is written with its voxel (`VoxelNodeUpdate.data`, voxel_update_queue_system), under the chunk's
  octree lock, and cleared when the voxel changes.
- tst: chunk_io (octrees), block_datas_io (sections, sizes), block_data_queue (in game: set, saved, loaded, cleared),
  doors and door_save (what's on, through a file).

### player.journal

A managed journal (below) of the player's character, `player2.journal`.. in local coop
(players/fun/_.c `get_player_journal_file`). controllers3/game/character_journal.c owns it:

- **Continue**: the game start finds the journal, the save phase loads it (`save_journal_load`). The character
  waits disabled until its chunk streams in, then its runtime parts attach (model, realm, camera) as a new one's.
- **New**: a new character (a new game, a respawn) binds the file at the save phase, replacing an older one.
- Its system is off, with no merge, till one of these is asked for, and what's asked in a frame is done by its end (tst
  character_journal_frame).
- **Leave**: the game's end (and a respawn's dead body) unloads it (`save_journal_unload`). A failed save keeps
  the character alive, tries again each save phase and tells the player (a toast, and another once it saves).
  A saved link to something without an ID fails a save (tried again), the last one leaves it out and logs it.
  A tree with a member still waiting for its ID doesn't unload (it would be lost): it's tried again too.
- **A failed load** leaves the file untouched and no character takes its place: the game ends back to the menu,
  which says so (a toast), and Continue tries again (`CharacterJournalFailed` on the player; tst journal_failed).
- **Migration**: a realm with `player.dat` and no journal spawns its character at the saved place and bed, then
  binds a journal. `player.dat` is read, never written. Older builds can't read journals.

### player.dat

A raw `SaveDataCharacter`: position (3 floats) and euler rotation (3 floats), rounded to 0.01, and the bed
(`has_home`, `home`). Only read now, to migrate (character_io.c, tst character_home_save). Its hash (`SaveHash`)
is gone: the journal compares what changed.

## Gameplay trees

Gameplay modules declare what persists, Saves writes it:

- A module marks its components `Saved` (links also `SavedLink`) after defining them: characters3 (Position3D,
  Rotation3D, Seed), players (HomePosition), stats, skills, quests, items (Quantity), slots (DataLink),
  portals (Size2, Color, PortalLink).
- A spawn function calls `save_identify_child(world, child, parent)`: a child of an identified (or waiting) parent
  gets `SaveIdentify`, and the frame's end gives it its ID (`save_identify_system`, immediate at `zoxp_writable`:
  an ID needs a writable world, and there no workers wait on it). It's off, with no merge, till one asks
  (`save_identify_asked`), and one asking during a frame has its ID by its end (tst save_identify_frame). Every one waiting
  that frame gets theirs (a growable array, no batch limit; tst save_identify_batch). One
  that fails keeps its tag and is tried again. Npcs' children stay unidentified, unsaved.
- A member names its prefab by path, so saved prefabs keep their keys: `zox_set_persistent_name` (core),
  set after the parent, unique under it (`Sword_2`), a key cut past 55 chars says so. The realm is
  `realm_<seed>`, its stat, skill, item and quest definitions their code names (`health`).
- A key is the definition's role, never a generated name: an ore's name is a seed's, so its block item, coin,
  sword and plate are `ore_<rank>`, `ore_<rank>_coin`, `ore_<rank>_helm` (gam/zoxel/items/sys/items_blocks.c
  `ore_thing_key`, its rank the ore's among the realm's ores). Display text is `ZoxName`, apart from the key.
- **Migration** of a key: a member whose prefab path is gone is matched to its parent's prefab child whose
  `ZoxName`, as a key, is the path's last part (saves/fun/tree/bytes.c `save_tree_lookup_former`): journals from
  before keys find their ore things, and the next snapshot writes the key. Neither found, the tree doesn't load
  (it's kept, not guessed). tst save_tree_former_name.
- A prefab's structural children (the player's actionbar, inventory, skillbook and craftspace slots) are marked
  with `slots_saved`: persistent names, their own `SavePrefabSource`, IDs for instances. A restored character
  reconciles them, none twice.
- The body (its part slots, gear slots, body part items) regenerates from the realm each load, unsaved. Worn
  gear carries a saved `Equipped` (parts/equipment), and a restored body wears it again
  (`character_restored_equips_system`, a player's or a pal), its saved bonus taken off first so it counts once.
  What its wearer took off carries a saved `TakenOff`: a sword on the action bar isn't worn again by itself.
- A restored root carries `Loaded`: one-time gifts (starting items, gear, quests, the punch skill) skip it, systems
  that fill what's missing (base stats) run as for a new one.
- Values written in place are notified (`zox_modified`) when they change meaningfully: the character's place at
  most once a second, once it's 10 cm or a turn from where its journal last heard it was (`SavedPlace`, a dead
  band: physics jitter writes nothing; characters3/sys/saving.c), a stat on its `DataDirty` (a regenerating
one when its whole number changes), an item on its `QuantityDirty`, a quest on its `DataDirty` (stats, items,
quests eve).
- A failed save keeps the character and retries each save phase; its realm waits (games/sys/state.c) while a
  journal in it is open. One that still fails after `character_journal_give_up_time` (30 s, a disk gone) is let
  go: the player's told ("Your character couldn't save, its last save is kept"), its journal on disk as it last
  saved, its realm goes. tst player_save_lost.
- A key is a contract: an ore's (`ore_<n>`) is its index, the same index its seed comes from (`seed_of`), so a
  key and its look move together. Renaming a key is a migration: a journal naming the old one finds it only by
  its former display name (save_tree_lookup_former).
- tst: player_game_saves (play, leave to the menu, continue twice: the same ID, place, bed, stats and their maxes,
  currency, slots, worn gear; its first save fails, the player's told, it recovers; a spare piece of gear without
  a slot taken off, its bonus with it; idle writes nothing), player_game_saves_npcs (the same with npcs about),
  journal_failed (a corrupt journal: back at the menu, untouched; mended, it continues).
- Collections: a system that moves the entities it finds (identify, the journal's load, bind and unload, a restored
  body's gear) collects every one into a Core growable array (`entity_array_d`, `zox_each_collect`) first, no
  fixed size: nothing's left for a later frame or cut.
- Limits: a save that keeps failing holds its
  realm, so a new game waits; renaming a realm definition's key breaks saves naming it (a schema change: its
  former name finds it only while its `ZoxName` is the old key).

## Component serialization

After defining a component, opt in with `zox_add(zox_id(Component), Saved)`. `save_component` copies its value
into a caller-owned buffer and returns the byte count, or zero if it cannot write it. `load_component` takes
the component ID and a buffer of exactly that size. It can add the component to an existing entity or update
its value, and returns zero on invalid input.

Supported registrations include the fixed-width numeric types and their vectors, float
rotations and matrices, colors, and fixed strings. The caller-owned buffer APIs use
native representation. Validation covers IDs, eligibility and buffer lengths. Runtime
entity handles are represented by saved relationships. The gameplay save files continue
to use the formats above.

Saves marks Core's 64-bit `ID` for scalar serialization. An unassigned ID is omitted. Loading an ID restores
it only when it is nonzero, the target has no conflicting identity, and no other live entity owns it.
Identity writes require an immediate, writable world so subsequent lookups can see the result.

## Transaction framing

The generic journal foundation uses a 20-byte frame header containing a format marker, the little-endian
payload length and its complement, and a 64-bit payload checksum. The reader verifies a complete frame before
returning any transaction bytes. An interrupted final frame can be discarded at its starting offset while
keeping the committed prefix. A corrupt frame reports an error. Frames are currently limited to 64 MiB.

The frame writer flushes the C stream. `save_tree_write` writes an initial snapshot, and `save_tree_read`
restores it and applies subsequent patch frames. Both use an exclusively owned stream. On reopening an
update stream, `save_journal_resume` verifies the frame boundaries and checksums, truncates an interrupted
tail, and positions the stream for appending.

## Tree eligibility

A persistent branch consists of identified entities joined by ECS parent relationships. Its nearest
identified `Saver` owns the branch. An unidentified parent breaks the branch, and a nested `Saver`
starts its own tree. Prefab definitions are excluded from the live tree.

The owner's `SaveLod` is the detail level available to the save. A `Saved` definition can also carry
`SaveLod` to set its minimum detail. Both default to zero. Definitions above the available level are
omitted from updates so their previous saved values can be preserved. Simulation and rendering levels
are independent.

## Initial tree snapshots

Snapshots write each eligible entity's persistent ID and its parent's ID, with parents first. A
named prefab is referenced by its qualified ECS path. Values equal to copied prefab defaults are
omitted, so they pick up the current prefab defaults on load. Mark value or tag definitions with
`Saved`. Mark relationship definitions with both `Saved` and `SavedLink`. Links store their target's
persistent ID and are restored after the tree has been recreated.

Replay requires a writable world, fresh identities, and the referenced prefab definitions.
Field records identify components by qualified ECS path. Replay skips absent definitions,
definitions that have lost `Saved`, and values with incompatible widths. It still validates
the record encoding. Legacy value records carry a width but cannot distinguish different types
with the same width. External link targets must already exist or be present in the same managed load
group. Failed replay deletes the partially
recreated tree. This snapshot format supports a single prefab base per entity, up to 256 tree
levels and 255 bytes per qualified path. New value records carry a base-type code and
a 32-bit length. Numeric lanes use little-endian encoding, and fixed strings preserve
their registered bytes. Older native scalar records remain readable on a matching ABI.
Builds that predate typed records cannot replay new snapshots.

### Prefab tree reconstruction

Mark persistable structural slots on prefab definitions with a self-targeting
`SavePrefabSource` relationship. The child's scoped ECS path serves as its
durable slot key. Two slots may reuse the same prefab base and carry distinct
paths. Flecs copies the source relationship during instantiation. Saves checks
for exactly one matching child under the restored parent, restores its ID, and
applies its saved differences. The same rules apply through prefab variants and
nested non-fragmenting hierarchies. New records identify dynamic members under
prefabs explicitly. A legacy record is rejected if an unclaimed generated child
under the same parent has the same base, since the record cannot distinguish
that child from a separately created member.
Mark a generated slot before assigning its instance a persistent ID. The writer
rejects identifiable generated slots that lack provenance.

The snapshot records absent marked slots so initial snapshots and compaction
preserve removals. New prefab children keep their current defaults, and live
children without persistent IDs inherit defaults without writing a member record.
A slot moved away from its prefab owner retains its ID and can reconstruct as
a detached instance. When the slot definition is retired, its member retains
its ID and explicit saved data. A reset against a retired default clears that
field. Missing standalone root prefabs, ambiguous slot matches and identity
collisions fail replay. Renaming or repurposing a published path is a schema
change.

Replay sets `Loading` on the root before applying its prefab. Initialization
observers that create children should check the owning root's `Loading` state
and handle restored trees on `Loaded`. Saves performs reconstruction in a
writable world before the next gameplay update. It resolves persistent links
after identities exist and publishes `Loaded` only after successful replay.

## Incremental tree records

`save_tree_append_fields` records only the changed definitions supplied by the caller. Empty and
LOD-filtered change sets leave the journal untouched. A patch can remove a component, reset a value
to the prefab default, or replace a changed relationship's targets. `save_tree_append_branch` adds
an identified subtree under an already saved parent. `save_tree_append_removal` records a descendant
deletion using its persistent ID.

Replay applies committed frames in order. An interrupted final frame leaves the committed prefix
available, and a malformed complete frame fails the load.

`save_tree_compact` requires exclusive access to an unloaded journal. It replays the committed
state into a temporary ECS tree, includes detail saved at earlier LODs, and synchronizes a
replacement file before renaming it over the journal. A replay or write failure leaves the
original file intact. Managed load also compacts a journal when a fresh snapshot is at most
half the committed file size. It transfers ownership to the locked replacement before
publishing `Loaded`.

## ECS-owned journal writes

`save_journal_bind` exclusively creates a new journal for an identified `Saver`.
`save_journal_load` locks and replays an existing journal, discards an interrupted tail, and
binds the file before publishing `Loaded`. The root owns the file, lock, and pending field
changes. Compaction acquires the same lock. Managed journals use native file locking and are
currently unavailable in Web builds.

`save_journal_load_many` takes a group of journal paths and returns their roots in path order.
It reconstructs all trees before resolving their final relationships, including cycles between
journals. A failed group load removes the new trees and releases their files. `Loaded` observers
run after every root in a successful group owns its file and has its links.
When an uncompacted journal still contains a transferred branch's old identity, replay that
source journal before its destination.

Register `Saved` definitions before binding. Changes made with ECS set, remove, or relationship
operations are observed automatically. A direct component write must also notify ECS that
the component changed.

The save phase stages dirty roots as `Saving`, then independent workers write their journals.
Each worker starts more journal flushes while its elapsed save work for the frame is below
8 ms. Skipped roots retain their pending changes. A transaction already in progress
finishes atomically, so a large journal or slow disk sync can exceed the budget.
Each root packs its eligible dirty fields into one checksummed frame per flush.
The writer compares notified scalar values, tags, and relationship targets against
the committed stream. Restoring a field to its committed state before the flush
needs no record. The journal remains the source of the committed values.
An unchanged frame writes nothing. A failed write keeps its pending changes and `SaveDirty`,
and a retry discards any bytes after the last successful write before trying again. Changes
above the current Save LOD stay pending until the root's detail level allows them.
If a pending queue cannot grow, the initial snapshot can still capture the live tree.
After a snapshot is committed, lost notifications leave the journal dirty and block further
writes and managed unload. The committed prefix stays readable.

Assigning or removing an identity beneath a bound `Saver`, or changing its parent through a
Zoxel hierarchy function, queues a structural change. This covers both `ChildOf` and
non-fragmenting parents. The journal creates new members before resolving their links.
A move within one journal changes the parent while preserving previously committed values.
Changes to structure and fields in the same flush share one checksummed frame. Moving
between journals commits separately in each file.

The direct snapshot and append APIs still require the caller to own the stream.

Use `save_journal_unload` to destroy a managed Saver and its descendants. It flushes
the root and any nested managed Savers while the tree is still live, including pending
fields held back by Save LOD. A failed flush leaves the tree available for retry.
`save_journal_shutdown` drains all managed journals before engine teardown, and a
shutdown failure is reported in the process exit status.

### Stress fixture

Goal 4.1 (2026-12-19), 100,000 children, four stages, a busy machine (load 17), Goal 4 (4ab535b84) beside it in
the same minutes: prefab replay 107–136 ms against 128–147 ms, the 10% flush 15–37 ms against 18–29 ms (noise
both); unchanged it writes 0 bytes (no idle writes). Its writable steps moved to the frame's end (identify, the
player's journal), measured in pipeline_syncs (14 merges).


Run `zox_cores=4 zox_save_stress_count=100000 bash bsh/tst.sh stress --module saves`. The
fixture distributes identified children over 32 journals and verifies the final restored value
for each child. Set the count to `1000`, `10000`, `100000`, or `1000000`. Each run records a
snapshot and profile samples for 0%, 1%, 10%, and 100% dirty. Notification time is measured on
the main thread. Flush wall time includes the next pipeline tick, serialization, and file sync.
The fixture also records file bytes, replay time, and Linux peak process RSS.

Local Linux debug measurements after batching, in milliseconds:

| Children | Stages | Snapshot | 0% flush | 1% flush | 10% flush | 100% flush | Replay |
|---:|---:|---:|---:|---:|---:|---:|---:|
| 1,000 | 1 | 207 | 0.24 | 64 | 149 | 169 | 16 |
| 1,000 | 4 | 91 | 0.19 | 19 | 86 | 84 | 17 |
| 10,000 | 1 | 341 | 0.08 | 200 | 207 | 282 | 150 |
| 10,000 | 4 | 136 | 0.18 | 51 | 82 | 111 | 149 |
| 100,000 | 1 | 1,452 | 0.12 | 192 | 240 | 836 | 1,990 |
| 100,000 | 4 | 424 | 0.21 | 78 | 111 | 260 | 2,007 |
| 1,000,000 | 1 | 12,603 | 0.09 | 278 | 829 | 6,659 | 71,915 |
| 1,000,000 | 4 | 3,485 | 0.18 | 96 | 339 | 1,856 | 71,534 |

At 100,000 children, batching reduced the full dirty write from 6,200,000 to 3,300,928 bytes.
The four-stage flush fell from 437 to 260 ms and replay from 2,534 to 2,007 ms. The four-stage
run used about 20.5 MiB peak process RSS. At one million children, the four-stage full dirty
flush wrote 33,000,928 bytes at 17.0 MiB/s. Main-thread edit notifications took 3.04 seconds,
the final journals totaled 78,634,000 bytes, and peak process RSS was about 81.8 MiB. No 0% case
appended bytes. Replay is single-threaded and resolves persistent IDs against live ECS entities.

After adding committed-value comparison, the four-stage debug run verified all one million
values again. The fully dirty flush took 2.55 seconds at 12.35 MiB/s, with 3.16 seconds of
main-thread edit notifications, 83.26 seconds of replay, and 110.2 MiB peak process RSS.
The four-stage, 100,000-child fully dirty flush took 326 ms. Dirty flushes now read the
committed journal before appending, so their cost also depends on journal length.

Resolving each restored identity once reduced replay from 2.38 to 1.79 seconds for
100,000 children and from 83.26 to 51.24 seconds for one million children in subsequent
four-stage debug runs. Both runs verified every restored value. The one-million-child
fully dirty flush took 3.17 seconds and peak process RSS reached 112.4 MiB in that run.
These are individual observations from the local stress fixture.

`save_journal_reopen` also performs three cycles of 256 synchronized updates to a single
field, each followed by compaction and a managed reopen. In one local debug run, each
journal grew to 15,934 bytes before compaction. The last 32 flushes averaged 5.24–5.40 ms
across the three cycles, and the slowest individual flush took 22.85 ms.
Using buffered journal streams reduced the mean unchanged flush at 256 updates from
0.56 ms to 0.27 ms across three runs. Unchanged flushes read and compare the journal
without appending or syncing, which isolates scan cost from disk synchronization.

Goal 3.5 Linux debug runs, in milliseconds. Snapshot and replay columns show the
Goal 3 committed-value baseline followed by the portable, budgeted result. The
four-stage million-child row uses a repeat run without concurrent builds.

| Children | Stages | Snapshot | Goal 3 full flush | Goal 3.5 flush at 0% / 1% / 10% / 100% | Replay | Peak RSS (MiB) |
|---:|---:|---:|---:|---:|---:|---:|
| 1,000 | 1 | 174 → 209 | 171 | 0.1 / 62.1 / 182.5 / 200.5 | 19 → 16 | 10.8 |
| 1,000 | 4 | 86 → 73 | 70 | 0.1 / 18.5 / 49.0 / 65.9 | 22 → 16 | 10.7 |
| 10,000 | 1 | 342 → 309 | 294 | 0.1 / 168.3 / 163.6 / 238.9 | 181 → 142 | 12.1 |
| 10,000 | 4 | 141 → 109 | 122 | 0.1 / 41.4 / 47.7 / 73.9 | 178 → 143 | 11.7 |
| 100,000 | 1 | 1,500 → 1,438 | 1,057 | 0.1 / 191.6 / 257.4 / 903.9 | 2,380 → 1,699 | 21.0 |
| 100,000 | 4 | 430 → 638 | 326 | 0.2 / 73.5 / 117.4 / 379.3 | 2,379 → 1,701 | 22.0 |
| 1,000,000 | 1 | 12,560 → 13,125 | 9,189 | 0.1 / 453.6 / 1,147.0 / 7,638.8 | 83,308 → 46,071 | 106.2 |
| 1,000,000 | 4 | 3,492 → 5,509 | 2,548 | 0.2 / 200.5 / 487.3 / 3,197.0 | 83,256 → 44,850 | 114.4 |

In the final four-stage million-child run, fully dirty flushes wrote 37.0 MB at
11.04 MiB/s. Main-thread notifications took 2.81 seconds, total journal size was
87.1 MB, and time spent synchronizing files across workers summed to 303 ms. The
largest observed interval between save ticks was 405 ms. The budget applies between
journals and one large atomic transaction can still dominate a frame. Typed value
records add four bytes per value, and the final journals grew from 78.6 to 87.1 MB.

An opt-out comparison uses `zox_save_stress_unbudgeted=1` with the stress fixture.
At 1,000 children and four stages, one fully dirty run observed a worst tick of
11 ms with the budget and 98 ms with it disabled. Aggregate synchronization time
also differed between those runs. These are filesystem-dependent wall-clock results.

Goal 3.6's prefab stress fixture creates 512 prefab instances with nested slots,
dynamic children, and persistent links. Run it with `bash bsh/tst.sh stress --module saves`.
The baseline below used the same fixture without slot metadata against Goal 3.5
commit `c56ced26b`.
Local headless debug results:

| Mode | Entities before | Entities after | File bytes | Replay (ms) | Peak RSS (MiB) |
|---|---:|---:|---:|---:|---:|
| Legacy reconstruction | 2,049 | 3,585 | 99,338 | 134.0 | 19.1 |
| Slot reconciliation | 2,049 | 2,049 | 101,898 | 45.8 | 17.4 |

The existing eight-case journal matrix also passed. At one million dynamic children
and four stages, replay was 45.10 seconds at baseline and 47.18 seconds in the
final run.

## Sizes

- realm.txt: a few dozen bytes. blocks.txt: a line a block (~50 blocks).
- A chunk: 2 bytes a node; a flat or empty chunk is a few bytes, a busy one a few kb. Block data adds 3 bytes and
  4 + length an entry, only for chunks that have any.
